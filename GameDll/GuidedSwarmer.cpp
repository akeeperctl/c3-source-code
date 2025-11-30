#include "StdAfx.h"
#include "GuidedSwarmer.h"

#include "ItemSharedParams.h"
#include "HUD/HUDEventDispatcher.h"
#include "Actor.h"

CGuidedSwarmer::CGuidedSwarmer()
{
}



CGuidedSwarmer::~CGuidedSwarmer()
{
}



bool CGuidedSwarmer::Init(IGameObject * pGameObject)
{
	if(!Parent::Init(pGameObject))
		return false;

	eGeometrySlot geometrySlot = IsOwnerFP() ? eIGS_FirstPerson : eIGS_ThirdPerson;
	m_laserGuider.Initialize(GetEntityId(), &CItemSharedParams::GetDefaultLaserParameters(), geometrySlot);

	return true;
}



void CGuidedSwarmer::Update(SEntityUpdateContext& ctx, int slot)
{
	Parent::Update(ctx, slot);

	if (slot != eIUS_General)
		return;

	const bool bHideLaser = GetEntity()->IsHidden();

	CLaserBeam::SLaserUpdateDesc laserUpdateDesc(
		GetSlotHelperPos(0, "laser_term", true),
		GetSlotHelperRotation(0, "laser_term", true).GetColumn1(),
		ctx.fFrameTime,
		bHideLaser);

	if(gEnv->bMultiplayer)
	{
		CActor* pOwnerActor(NULL);
		laserUpdateDesc.m_bOwnerHidden = bHideLaser || ((pOwnerActor = GetOwnerActor()) && pOwnerActor->GetActorSuitGameParameters().GetMode()==eNanoSuitMode_Stealth);
		laserUpdateDesc.m_weaponZoomed = IsZoomed() || IsZoomingInOrOut();
	}

	m_laserGuider.UpdateLaser(laserUpdateDesc);
}



void CGuidedSwarmer::OnReset()
{
	Parent::OnReset();
	m_laserGuider.TurnOffLaser();
}



void CGuidedSwarmer::StartUse(EntityId userId)
{
	Parent::StartUse(userId);
	m_stats.detached = false;
	m_laserGuider.TurnOnLaser();
}



void CGuidedSwarmer::StopUse(EntityId userId)
{
	Parent::StopUse(userId);
	m_laserGuider.TurnOffLaser();
}

//--------------------------------------------
void CGuidedSwarmer::OnEnterFirstPerson()
{
	Parent::OnEnterFirstPerson();

	m_laserGuider.SetGeometrySlot(eIGS_FirstPerson);
}

//---------------------------------------------
void CGuidedSwarmer::OnEnterThirdPerson()
{
	Parent::OnEnterThirdPerson();

	if (m_laserGuider.IsLaserActivated())
	{
		m_laserGuider.SetGeometrySlot(eIGS_ThirdPerson);
	}
}

//---------------------------------------------
void CGuidedSwarmer::OnShoot(EntityId shooterId, EntityId ammoId, IEntityClass* pAmmoType, const Vec3 &pos, const Vec3 &dir, const Vec3 &vel)
{
	const CActor* pOwnerActor(NULL);
	if(!gEnv->bMultiplayer || (pOwnerActor = GetOwnerActor()) && pOwnerActor->IsClient())
	{
		SHUDEvent event(eHUDEvent_InfoSystemsEvent);
		event.AddData(SHUDEventData(1));
		event.AddData(SHUDEventData(2.f));
		event.AddData(SHUDEventData("@hud_guided"));
		CHUDEventDispatcher::CallEvent(event);
	}

	CWeapon::OnShoot(shooterId, ammoId, pAmmoType, pos, dir, vel);
}

void CGuidedSwarmer::Select( bool select )
{
	CHeavyWeapon::Select(select);

	if(select)
	{
		m_laserGuider.TurnOnLaser();
	}
	else
	{
		m_laserGuider.TurnOffLaser();
	}
}