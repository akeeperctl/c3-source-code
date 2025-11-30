/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2004.
-------------------------------------------------------------------------
$Id$
$DateTime$

-------------------------------------------------------------------------
History:
- 18:03:2009   09:50 : Created by Tom Berry
- 23:10:2009	 12:00 : Refactored by Claire Allan

TODO: 
- Needs the network side looking at, ideally the instruction to create the hologram & the start & destination pt could be transmitted once on a fire & forget basis
- Needs integration into the weapon looking at, fire rate should be inherited from the base weapon
- The hologram needs to clone the firing player correctly
- The hologram shouldn't leave footprints, disturb water etc

*************************************************************************/
#include "StdAfx.h"
#include "FM_Hologram.h"
#include "Weapon.h"
#include "Actor.h"
#include "Game.h"
#include "GameRules.h"
#include <IEntitySystem.h>

#include "Player.h"
#include "PlayerHologram.h"


CRY_IMPLEMENT_GTI(CHologram, CSingle);


//------------------------------------------------------------------------
CHologram::CHologram()
:	m_spawnDir(ZERO)
, m_spawnPos(ZERO)
, m_targetPos(ZERO)
, m_lastHoloID(0)
, m_rayID(0)
, m_awaitingRaycastResult(false)
{
	m_attachmentLoop.SetSignal("HologramAttachmentLoop");
}

//------------------------------------------------------------------------
CHologram::~CHologram()
{
	//m_attachmentLoop.Stop(m_pWeapon->GetEntityId());

	if(m_awaitingRaycastResult)
	{
		g_pGame->GetRayCaster().Cancel(m_rayID);
	}
}

void CHologram::CalculateTargetPos(Vec3& targetPos)
{
	const float targetRange = 100.f;
	const float aimUpWalkDist = 3.f;
	static const float aimUpDP = cosf(DEG2RAD(45.f));

	static Vec3 pos,dir; 
	CActor *pActor = m_pWeapon->GetOwnerActor();

	static PhysSkipList skipList;
	skipList.clear();
	GetSkipEntities(m_pWeapon, skipList);

	IMovementController * pMC = pActor ? pActor->GetMovementController() : 0;
	
	assert(pMC);

	if (pMC)
	{ 
		SMovementState info;
		pMC->GetMovementState(info);

		assert(info.fireDirection.IsUnit());

		pos = info.weaponPosition;
		dir = info.fireDirection * targetRange;     

		if(Vec3(0.0f, 0.0f, 1.0f).Dot(info.fireDirection) > aimUpDP)
		{
			dir.z = 0.f;	
			targetPos = (dir.GetNormalized() * aimUpWalkDist) + pos;
		}
		else
		{
			static ray_hit hit;	

			// use the ammo's pierceability
			uint32 flags=(geom_colltype_ray|geom_colltype13)<<rwi_colltype_bit|rwi_colltype_any|rwi_force_pierceable_noncoll|rwi_ignore_solid_back_faces|8;

			if (gEnv->pPhysicalWorld->RayWorldIntersection(pos, dir, ent_all, flags, &hit, 1, !skipList.empty() ? &skipList[0] : NULL, skipList.size()))
			{
				targetPos = hit.pt;
			}
			else
			{
				targetPos = pos + dir;
			}
		}
	}
}

//------------------------------------------------------------------------
void CHologram::Activate(bool activate)
{
	//gpoints.resize(0);
	BaseClass::Activate(activate);

	m_firing = false;

	if(gEnv->bServer)
	{
		IEntityClass* ammo = GetShared()->fireparams.ammo_type_class;

		int ammoCount = m_pWeapon->GetAmmoCount(ammo);

		if(ammoCount <= GetShared()->fireparams.clip_size)
		{
			int inventoryCount = m_pWeapon->GetInventoryAmmoCount(ammo);

			int numAdd = min(GetShared()->fireparams.clip_size - ammoCount, inventoryCount);

			inventoryCount -= numAdd;
			ammoCount += numAdd;
			m_pWeapon->SetInventoryAmmoCount(ammo, inventoryCount);
		}

		m_pWeapon->SetAmmoCount(ammo, ammoCount);
	}

	/*if(activate)
	{
		if(!OutOfAmmo())
			m_attachmentLoop.Play(m_pWeapon->GetEntityId());
	}
	else
	{
		m_attachmentLoop.Stop(m_pWeapon->GetEntityId());
	}*/
}

//------------------------------------------------------------------------
bool CHologram::CanFire(bool considerAmmo) const
{
	return !m_pWeapon->IsBusy() && !(m_next_shot > 0.f) && !OutOfAmmo();
}

//------------------------------------------------------------------------
void CHologram::StartFire()
{
	if (!CanFire(true))
	{
		if(OutOfAmmo())
		{
			m_pWeapon->OnFireWhenOutOfAmmo();
		}

		return;
	}
		
	Vec3 targetPos(0.f,0.f,0.f);
	CalculateTargetPos(targetPos);

	Vec3 scale(1.0f, 1.0f, 1.0f);

	CActor * pOwner = m_pWeapon->GetOwnerActor();

	if(pOwner)
	{
		Vec3 ownerPos = pOwner->GetEntity()->GetPos();
		Vec3 spawnDir = (targetPos - ownerPos);
		spawnDir.z = 0.0f;

		float targetDistSq = spawnDir.GetLengthSquared();
		float spawnDist = g_pGameCVars->g_hologram_spawnOffsetDist;


		if(targetDistSq < sqr(spawnDist))
		{
			spawnDist = max(sqrt_tpl(targetDistSq) -0.6f, -0.2f);
		}

		spawnDir.Normalize();
		Vec3 spawnPos = ownerPos + (spawnDir * spawnDist);

		if (gEnv->bServer)
		{
			LaunchHologram(spawnPos, spawnDir, targetPos);
		}

		SetNextShotTime(m_next_shot_dt);

		SNanoSuitEvent event;
		event.event = eNanoSuitEvent_SHOT;
		pOwner->SendActorSuitEvent(event);

		m_pWeapon->PlayAction(GetFragmentIds().fire, 0,false,CItem::eIPAF_Default);

		m_pWeapon->RequestShoot(NULL, spawnPos, spawnDir, spawnDir, targetPos, m_speed_scale, 0, true);
	}			

	m_firing = true;
	m_fired = true;		

	m_pWeapon->RequireUpdate(eIUS_FireMode);
}

//------------------------------------------------------------------------
void CHologram::StopFire()
{
	m_firing = false;
	m_fired  = false;

	m_pWeapon->EnableUpdate(false, eIUS_FireMode);

	/*if(OutOfAmmo())
		m_attachmentLoop.Stop(m_pWeapon->GetEntityId());*/
}

//------------------------------------------------------------------------
void CHologram::NetStartFire()
{
}

//------------------------------------------------------------------------
void CHologram::NetStopFire()
{
}

//------------------------------------------------------------------------
bool CHologram::Shoot(bool resetAnimation, bool autoreload, bool isRemote ) 
{ 
	return true; 
}

void CHologram::NetShoot(const Vec3 &hit, int predictionHandle)
{
	m_pWeapon->PlayAction(GetFragmentIds().fire);
}

void CHologram::LaunchHologram(const Vec3 &pos, const Vec3 &dir, const Vec3 &targetPos)
{
	assert(gEnv->bServer);
	CActor *pActor = m_pWeapon->GetOwnerActor();

	if (pActor)
	{
		IEntityClass* ammo = GetShared()->fireparams.ammo_type_class;

		int ammoCount = m_pWeapon->GetAmmoCount(ammo);
			
		if(--ammoCount <= 0)
		{
			int inventoryCount = m_pWeapon->GetInventoryAmmoCount(ammo);

			ammoCount = min((int)(GetShared()->fireparams.clip_size), inventoryCount);

			inventoryCount -= ammoCount;
			m_pWeapon->SetInventoryAmmoCount(ammo, inventoryCount);
		}

		m_pWeapon->SetAmmoCount(ammo, ammoCount);
		
		if (m_lastHoloID)
		{
			CPlayerHologram* pHologram = static_cast<CPlayerHologram*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_lastHoloID));
			
			if(pHologram)
			{
				pHologram->Terminate();
			}

			m_lastHoloID = 0;
		}

		IPhysicalEntity* pPhysicalEntity = pActor->GetEntity()->GetPhysics();
		RequestRayCast(pos, dir, targetPos, pPhysicalEntity);
	}
}

void CHologram::NetShootEx(const Vec3 &pos, const Vec3 &dir, const Vec3 &vel, const Vec3 &hit, float extra, int predictionHandle)
{
	if (gEnv->bServer)
	{
		m_pWeapon->PlayAction(GetFragmentIds().fire);
		LaunchHologram(pos, dir, hit);
	}
}

void CHologram::GetMemoryUsage(ICrySizer * s) const
{
	s->AddObject(this, sizeof(*this));	
	CSingle::GetInternalMemoryUsage(s);			// collect memory of parent class
}

void CHologram::OnRayCastDataReceived( const QueuedRayID& rayID, const RayCastResult& result )
{
	assert(m_awaitingRaycastResult);
	assert(m_rayID == rayID);

	EntityId ownerId = m_pWeapon->GetOwnerId();

	m_awaitingRaycastResult = false;

	Vec3 spawnPos = result.hitCount > 0 ? result.hits[0].pt : m_spawnPos;

	Vec3 scale(1.0f, 1.0f, 1.0f);
	Vec3 spawnDir = m_spawnDir;
	spawnDir.z = 0.0f;
	spawnDir.Normalize();
	Quat targetRot(Matrix33::CreateRotationVDir(spawnDir));
	
	CPlayerHologram* pHologram = (CPlayerHologram*)gEnv->pGame->GetIGameFramework()->GetIActorSystem()->CreateActor( 0, "Hologram", "Hologram", spawnPos, targetRot, scale );
	assert(pHologram);
	
	pHologram->SetTarget(m_targetPos);
	pHologram->SetOwner(ownerId);
	g_pGame->GetGameRules()->SetTeam(g_pGame->GetGameRules()->GetTeam(ownerId), pHologram->GetEntityId());

	IGameFramework *pGameFramework = gEnv->pGame->GetIGameFramework();
	IItemSystem		*pItemSystem = pGameFramework->GetIItemSystem();

	// Give hologram same weapon as owner
	const char *itemName = m_pWeapon->GetName();

	//Check item name before giving (it will resolve case sensitive 'issues')
	itemName = (const char*)(pItemSystem->Query(eISQ_Find_Item_By_Name, itemName));

	pItemSystem->GiveItem(pHologram, itemName, true, true, true);

	m_lastHoloID = pHologram->GetEntity()->GetId();

}

void CHologram::RequestRayCast(const Vec3& spawnPos, const Vec3& spawnDir, const Vec3& targetPos, IPhysicalEntity* pSkipEntity)
{
	if(m_awaitingRaycastResult)
	{
		g_pGame->GetRayCaster().Cancel(m_rayID);
	}

	m_awaitingRaycastResult = true;
	m_spawnPos = spawnPos;
	m_spawnDir = spawnDir;
	m_targetPos = targetPos;

	const Vec3 rayPos(spawnPos.x, spawnPos.y, spawnPos.z + (g_pGameCVars->g_hologram_spawnRayHeight * 0.75f));
	const Vec3 rayDir(0.f, 0.f, -g_pGameCVars->g_hologram_spawnRayHeight);

	static const int objectTypes = ent_all & ~ent_living;
	static const int flags = rwi_colltype_any(geom_colltype_ray)|rwi_force_pierceable_noncoll|rwi_ignore_solid_back_faces|rwi_pierceability(12);

	m_rayID = g_pGame->GetRayCaster().Queue(
		RayCastRequest::HighPriority,
		RayCastRequest(rayPos, rayDir, objectTypes, flags, &pSkipEntity, pSkipEntity ? 1 : 0), 
		functor(*this, &CHologram::OnRayCastDataReceived));
}