#include "StdAfx.h"
#include "BowArrow.h"
#include "Actor.h"
#include "BodyDestruction.h"
#include "ActorManager.h"
#include "Network/Lobby/GameAchievements.h"
#include "SShootHelper.h"
#include "Player.h"
#include "PlayerStateEvents.h"
#include "PlayerStatePinned.h"
#include "Environment/WaterPuddle.h"

#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "TacticalManager.h"

struct CBowArrow::STarget
{
	IPhysicalEntity* pPhysics;
	EntityId entity;
	CActor* pActor;
	Vec3 hitPosition;
	Vec3 hitDirection;
	Vec3 hitVelocity;
	Vec3 hitNormal;
	int partId;
	int matId;
};


namespace
{




	CBowArrow::STarget GetTargetFromCollision(IPhysicalEntity* pProjectilePhysics, EventPhysCollision* pCollision)
	{
		int source = 0;
		int target = 1;
		IPhysicalEntity* pTarget = pCollision->pEntity[target];
		if (pTarget == pProjectilePhysics)
		{
			source = 1;
			target = 0;
			pTarget = pCollision->pEntity[target];
		}
		IEntity* pEntity = static_cast<IEntity*>(pTarget->GetForeignData(PHYS_FOREIGN_ID_ENTITY));

		CBowArrow::STarget result;
		result.pPhysics = pTarget;
		result.entity = pEntity ? pEntity->GetId() : 0;
		result.pActor = static_cast<CActor*>(gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(result.entity));
		result.partId = pCollision->partid[target];
		result.matId = pCollision->idmat[target];

		result.hitPosition = pCollision->pt;
		result.hitDirection = Vec3(ZERO);
		if (pCollision->vloc[source].GetLengthSquared() > 1e-6f)
			result.hitDirection = pCollision->vloc[0].GetNormalized();
		result.hitVelocity = pCollision->vloc[source];
		result.hitNormal = pCollision->n;

		return result;
	}



	bool CheckKneeAchievement(const CActor* pActor, const HitInfo& hitInfo)
	{
		if((gEnv->bMultiplayer == false) && (pActor != NULL))
		{
			const SAutoaimTarget* pTarget = g_pGame->GetAutoAimManager().GetTargetInfo(pActor->GetEntityId());
			const bool isTargetHostile = (pTarget != NULL) && pTarget->HasFlagSet(eAATF_AIHostile);
			if(isTargetHostile)
			{
				return (pActor->IsKneeShot(hitInfo) && !pActor->IsDead());
			}
		}

		return false;
	}


	const SStickyArrowParams::SStickableEntity* GetStickableEntity(const SStickyArrowParams* pStickyParams, const CBowArrow::STarget& target)
	{
		if (!pStickyParams || !target.pActor || !target.pActor->IsDead())
			return NULL;
		IEntityClass* pClass = target.pActor->GetEntity()->GetClass();
		return pStickyParams->GetStickableEntity(pClass);
	}



	Vec3 RandomSphere()
	{
		Vec3 v;
		v.x = Random(-1.0f, 1.0f);
		v.y = Random(-1.0f, 1.0f);
		v.z = Random(-1.0f, 1.0f);
		v.Normalize();
		return v;
	}


}



CRY_IMPLEMENT_GTI(CBowArrow, CProjectile);



CBowArrow::CBowArrow() 
	: m_stickyProjectile(false, true)
	,	m_pickableEntity(0)
	, m_pickableDelay(0.5f)
	,	m_canStickActors(false)
	, m_arrowErased(false)
	, m_arrowAutoPickable(true)
	,	m_pinnedEntity(0)
{
}



CBowArrow::~CBowArrow()
{
	EraseArrow();
}



void CBowArrow::Update(SEntityUpdateContext &ctx, int updateSlot)
{
	CProjectile::Update(ctx, updateSlot);

	const bool wasPicked = UpdatePickableEntity( ctx.fFrameTime );
	const bool stickInvalidated = m_stickyProjectile.IsStuck() && !m_stickyProjectile.IsValid();
	if (wasPicked || stickInvalidated)
	{
		EraseArrow();
		Destroy();
	}
}



void CBowArrow::ProcessEvent(SEntityEvent &event)
{
	if (event.event == ENTITY_EVENT_TIMER && event.nParam[0] == ePTIMER_LIFETIME)
	{
		EraseArrow();
	}
	else if (event.event == ENTITY_EVENT_XFORM)
	{
		IEntity* pPickableEntity = m_pickableEntity != 0 ? gEnv->pEntitySystem->GetEntity(m_pickableEntity) : 0;
		if (pPickableEntity)
			pPickableEntity->SetWorldTM(Matrix34::CreateTranslationMat(GetEntity()->GetWorldPos()));
	}
	else if(event.event == ENTITY_EVENT_DEACTIVATED)
	{
		if(!gEnv->bMultiplayer)
			g_pGame->GetTacticalManager()->RemoveEntity(GetEntityId(), CTacticalManager::eTacticalEntity_Arrow);
	}
	else if(event.event == ENTITY_EVENT_ACTIVATED)
	{
		if(!gEnv->bMultiplayer)
			g_pGame->GetTacticalManager()->AddEntity(GetEntityId(), CTacticalManager::eTacticalEntity_Arrow);
	}

	CProjectile::ProcessEvent(event);
}



void CBowArrow::HandleEvent(const SGameObjectEvent& event)
{
	switch( event.event )
	{
	case eGFE_OnCollision:
		{
			EventPhysCollision* pCollision = (EventPhysCollision*)event.ptr;

			float bouncy, friction;
			uint32 pierceabilityMat;
			gEnv->pPhysicalWorld->GetSurfaceParameters(pCollision->idmat[1], bouncy, friction, pierceabilityMat);
			pierceabilityMat &= sf_pierceable_mask;

			const uint32 pierceabilityProj = GetAmmoParams().pParticleParams ? GetAmmoParams().pParticleParams->iPierceability : 13;
			const bool collidedWater = s_materialLookup.IsMaterial( pCollision->idmat[1], CProjectile::SMaterialLookUp::eType_Water );
			if ((pierceabilityMat > pierceabilityProj) && !collidedWater)
				return;

			const STarget target = GetTargetFromCollision(GetEntity()->GetPhysics(), pCollision);
			ProcessHit(target, pCollision);
		}

		break;
	}

	CProjectile::HandleEvent(event);
}

bool CBowArrow::UpdatePickableEntity( const float frameTime )
{
	bool pickedUp = false;
	if(m_pickableEntity != 0)
	{
		IEntity* pPickableAmmo = gEnv->pEntitySystem->GetEntity(m_pickableEntity);
		if(m_arrowAutoPickable)
		{
			m_pickableDelay -= frameTime;
			if (m_pickableDelay <= 0.0f) 
			{
				IActor* pClientActor = g_pGame->GetIGameFramework()->GetClientActor();
				if((pClientActor != NULL) && (pPickableAmmo != NULL))
				{
					const float distanceThresholdSqr = 1.5f * 1.5f;

					AABB clientBbox;
					pClientActor->GetEntity()->GetWorldBounds(clientBbox);
					AABB ammoBbox;
					pPickableAmmo->GetWorldBounds(ammoBbox);

					const bool autoPickUp = ((ammoBbox.GetCenter() - clientBbox.GetCenter()).len2() < distanceThresholdSqr);

					if(autoPickUp)
					{
						EntityScripts::CallScriptFunction( pPickableAmmo, pPickableAmmo->GetScriptTable(), "PickAmmo", pClientActor->GetEntity()->GetScriptTable() );
						pickedUp = true;
					}
				}
			}
		}
		else
		{
			pickedUp = (pPickableAmmo == NULL);
		}
	}

	return pickedUp;
}

void CBowArrow::ProcessHit(const STarget& target, EventPhysCollision* pCollision)
{
	const bool doHit = (m_damage > 0.0f) && target.entity;

	m_stickyProjectile.Stick(CStickyProjectile::SStickParams(this, pCollision, CStickyProjectile::eO_AlignToVelocity));
	m_pinnedEntity = m_stickyProjectile.GetStuckEntityId();
	if (m_stickyProjectile.IsStuck() && !gEnv->bMultiplayer)
	{
		CreatePickableArrow( );
	}

	if (m_stickyProjectile.IsStuckToPlayer())
	{
		const float arrowOnPlayerLifeTime = 0.5f;
		SetLifeTime(arrowOnPlayerLifeTime);
	}
	else if(m_stickyProjectile.IsStuckToAI())
	{
		OnPickableArrowAttachedToAI();
	}

	if (doHit)
	{
		HitInfo hitInfo(m_ownerId, target.entity, m_weaponId,
			float(m_damage), 0.0f, target.matId, target.partId,
			m_hitTypeId, target.hitPosition, target.hitDirection,
			target.hitNormal);

		hitInfo.remote = IsRemote();
		hitInfo.projectileId = GetEntityId();
		hitInfo.hitViaProxy = CheckAnyProjectileFlags(ePFlag_firedViaProxy);
		hitInfo.aimed = CheckAnyProjectileFlags(ePFlag_aimedShot);

		g_pGame->GetGameRules()->ClientHit(hitInfo);

		ReportHit(target.entity);

		const SStickyArrowParams::SStickableEntity* pStickableParams = GetStickableEntity(GetAmmoParams().pStickyArrowParams, target);
		if (m_canStickActors && pStickableParams != 0 && target.pActor->GetActorClass() == CPlayer::GetActorClassType())
		{
			CPlayer* pPlayer = static_cast<CPlayer*>(target.pActor);
			SPlayerStatePinParams pinParams;
			pinParams.m_pStickableEntity = pStickableParams;
			pinParams.m_hitPosition = target.hitPosition;
			pinParams.m_hitDirection = target.hitDirection;
			pinParams.m_partId = target.partId;
			pinParams.m_projectile = GetEntityId();
			pPlayer->StateMachineHandleEventMovement(SStateEventPinned(&pinParams));
		}

		// Unlock the achievement ?
		if (CheckKneeAchievement(target.pActor, hitInfo))
		{
			g_pGame->GetGameAchievements()->GiveAchievement(eC3A_SPSkill_Arrow_Knee);
		}
	}
}



void CBowArrow::NotAutoPickable()
{
	IEntity* pPickableArrow = gEnv->pEntitySystem->GetEntity(m_pickableEntity);
	if (!pPickableArrow)
		return;

	IScriptTable* pScriptTable = pPickableArrow->GetScriptTable();
	if(pScriptTable)
	{
		SmartScriptTable pProperties;	 	 
		pScriptTable->GetValue("Properties", pProperties);	 	 
		if (pProperties)	 	 
		{	 	 
			pProperties->SetValue("bAutoPickable", 0);	 	 
		}
		pScriptTable->SetValue("AttachedToPinnedAI", 1);

		m_arrowAutoPickable = false;
	}
}

void CBowArrow::SwapToCorpse( const EntityId corpseId )
{
	m_stickyProjectile.SwapToCorpse( corpseId );
}

void CBowArrow::EraseArrow()
{
	if (m_arrowErased == false)
	{
		RemovePickableArrow();
		UnstickDeadBody();

		m_arrowErased = true;
	}
}



void CBowArrow::UnstickDeadBody()
{
	CActor* pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_pinnedEntity));
	if ((pActor != NULL) && (pActor->GetActorClass() == CPlayer::GetActorClassType()))
	{
		CPlayer* pPlayer = static_cast<CPlayer*>(pActor);
		pPlayer->StateMachineHandleEventMovement(PLAYER_EVENT_UNPINNED);
	}
	else
	{
		IGameObject* pGameObject = g_pGame->GetIGameFramework()->GetGameObject( m_stickyProjectile.GetStuckEntityId() );
		if(pGameObject != NULL)
		{
			EntityId entityId = GetEntityId(); 
			SGameObjectEvent goEvent( (uint32)eCGE_ItemTakenFromCorpse, eGOEF_ToExtensions, IGameObjectSystem::InvalidExtensionID, &entityId );
			pGameObject->SendEvent( goEvent );
		}
	}

}




void CBowArrow::CreatePickableArrow( )
{
	AABB bounds;
	GetEntity()->GetWorldBounds(bounds);
	float radius = bounds.GetRadius();
	Vec3 moveDirection = GetEntity()->GetWorldTM().GetColumn1();

	SEntitySpawnParams pickeableArrowParams;
	pickeableArrowParams.pClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass("PickableAmmo");
	pickeableArrowParams.vPosition = GetEntity()->GetWorldPos() - moveDirection * radius;

	IEntity* pPickableArrow = gEnv->pEntitySystem->SpawnEntity(pickeableArrowParams);
	if (!pPickableArrow)
		return;

	SmartScriptTable pProperties;
	pPickableArrow->GetScriptTable()->SetValue("bDestroyOnUse", 1);
	pPickableArrow->GetScriptTable()->GetValue("Properties", pProperties);
	if (pProperties)
	{
		pProperties->SetValue("bUsable", 1);
		pProperties->SetValue("bAutoPickable", 1);
		pProperties->SetValue("AmmoType", "StickyArrow");
		pProperties->SetValue("UseMessage", "@hud_pickuparrow");
		pProperties->SetValue("SoundSignal", "Player_GrabArrow");
	}

	pPickableArrow->Activate(false);

	m_arrowAutoPickable = true;

	m_pickableEntity = pPickableArrow->GetId();
}

void CBowArrow::OnPickableArrowAttachedToAI()
{
	IEntity* pPickableArrow = gEnv->pEntitySystem->GetEntity(m_pickableEntity);
	IF_UNLIKELY (pPickableArrow == NULL)
		return;

	IScriptTable* pScriptTable = pPickableArrow->GetScriptTable();
	IF_UNLIKELY(pScriptTable == NULL)
		return;

	pScriptTable->SetValue("AttachedToAI", 1);
}

void CBowArrow::RemovePickableArrow()
{
	ApplyUnstickImpulse();

	if (m_pickableEntity != 0)
		gEnv->pEntitySystem->RemoveEntity(m_pickableEntity);
	m_pickableEntity = 0;
}



void CBowArrow::ApplyUnstickImpulse()
{
	const float maxForce = 250.0f;
	const float forceMassMult = 5.0f;

	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_stickyProjectile.GetStuckEntityId());
	IPhysicalEntity* pPhysics = pEntity ? pEntity->GetPhysics() : 0;
	if (!pPhysics)
		return;

	Vec3 impulseDirection = -GetEntity()->GetWorldRotation().GetColumn1();

	float mass = 0.0f;
	pe_params_part part;
	part.ipart = 0;
	while (pPhysics->GetParams(&part))
	{
		mass += part.mass;
		++part.ipart;
	}
	float force = min(mass * forceMassMult, maxForce);

	pe_action_impulse impulse;
	impulse.partid = m_stickyProjectile.GetStuckJoint();
	impulse.impulse = impulseDirection * force;
	impulse.iApplyTime = 2;

	pPhysics->Action(&impulse);
}


//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


void CAirBurstBowArrow::Update( SEntityUpdateContext &ctx, int updateSlot )
{
	Base::Update( ctx, updateSlot );

	if(!gEnv->bMultiplayer)
	{
		const float radius = m_pAmmoParams->pAirBurstArrowParams ? m_pAmmoParams->pAirBurstArrowParams->inAirDetectionRange : 2.0f;

		if (ProximityDetector(radius))
		{
			SExplodeDesc explosionDescriptor(true);
			explosionDescriptor.overrideEffectClassName = "ExplosiveArrow";

			FragmentedExplosion(explosionDescriptor);
		}
	}
}

void CAirBurstBowArrow::ProcessHit( const STarget& target, EventPhysCollision* pCollision )
{
	SExplodeDesc explosionDescriptor(true);
	explosionDescriptor.impact = (target.entity != 0);
	explosionDescriptor.normal = target.hitNormal;
	explosionDescriptor.targetId = target.entity;
	explosionDescriptor.pos = target.hitPosition;
	explosionDescriptor.overrideEffectClassName = "ExplosiveArrow";

	FragmentedExplosion(explosionDescriptor);
}

void CAirBurstBowArrow::FindTargets( TFragmentationTargets& targets, float radius ) const
{
	const TAutoaimTargets& autoAimTargets = g_pGame->GetAutoAimManager().GetAutoAimTargets();

	const float distanceThresholdSqr = radius * radius;

	const int numberOfActors	= autoAimTargets.size();
	const Vec3 referencePosition = GetEntity()->GetWorldPos();

	const CGameRules* pGameRules = gEnv->bMultiplayer ? g_pGame->GetGameRules() : NULL;
	const int ownerTeam = pGameRules ? pGameRules->GetTeam(GetOwnerId()) : 0;

	for(int i = 0; (i < numberOfActors) && (targets.size() < targets.max_size()); i++)
	{
		const SAutoaimTarget& targetInfo = autoAimTargets[i];

		if (targetInfo.HasFlagSet( eAATF_AIHostile ) == false)
			continue;

		if(ownerTeam && GetOwnerId() != targetInfo.entityId && ownerTeam == pGameRules->GetTeam(targetInfo.entityId) && g_pGameCVars->g_friendlyfireratio == 0.f)
		{
			continue;
		}

		float t;
		const Lineseg line(targetInfo.primaryAimPosition + Vec3(0.0f, 0.0f, - 0.5f), targetInfo.secondaryAimPosition + Vec3(0.0f, 0.0f, -3.0f));
		if (Distance::Point_LinesegSq( referencePosition, line, t) > distanceThresholdSqr)
			continue;

		targets.push_back( targetInfo.primaryAimPosition );
	}
}

#define DEBUG_FRAGAMENTED_EXPLOSION 0

void CAirBurstBowArrow::FragmentedExplosion( const SExplodeDesc& explosionDescriptor )
{
	const SAirburstArrowParams* pAirBurstParams = m_pAmmoParams->pAirBurstArrowParams;

	if (pAirBurstParams != NULL)
	{
		//1- Generate an explosion (for environmental effects)
		{
			Explode(explosionDescriptor);
		}

		//2- Spawn fragments in all directions
		TFragmentationTargets targets;
		FindTargets( targets, pAirBurstParams->fragmentationWaveRange );

#if DEBUG_FRAGAMENTED_EXPLOSION
		IPersistantDebug* pDebug = g_pGame->GetIGameFramework()->GetIPersistantDebug();
		pDebug->Begin("AirBurstArrow", true);
#endif

		const float sphereRadius = 0.5f;
		const Vec3 explosionPosition = GetEntity()->GetWorldPos();

		int spawnedFragments = 0;
		for (size_t randomTargetIdx = 0; randomTargetIdx < targets.size(); ++randomTargetIdx)
		{
			const Vec3& target = targets[randomTargetIdx];
			const uint32 randomHits = Random(2) + 1;
			for (uint32 hit = 0; hit < randomHits; ++hit)
			{
				const Vec3 fragmentDirection = ((target + Vec3(Random(-0.002f, 0.002f), Random(-0.0015f, 0.0015f), Random(-0.1f, 0.1f))) - explosionPosition).GetNormalized();
				const Vec3 fragmentPosition = explosionPosition + (sphereRadius * fragmentDirection);

				SShootHelper::Shoot( m_ownerId, m_weaponId, pAirBurstParams->fragmentClass.c_str(), CGameRules::EHitType::Bullet, fragmentPosition, fragmentDirection, pAirBurstParams->fragmentDamage);

#if DEBUG_FRAGAMENTED_EXPLOSION
				pDebug->AddLine(fragmentPosition, fragmentPosition + (fragmentDirection * 5.0f), Col_Red, 5.0f);
#endif

				spawnedFragments++;
			}
		}

		for (int randomTargetIdx = spawnedFragments; randomTargetIdx < pAirBurstParams->maxFragments; ++randomTargetIdx)
		{
			const Vec3 normal = explosionDescriptor.normal;
			Vec3 fragmentDirection = RandomSphere();
			fragmentDirection *= fsgnnz(normal.dot(fragmentDirection));
			const Vec3 fragmentPosition = explosionPosition + (sphereRadius * fragmentDirection);

			SShootHelper::Shoot( m_ownerId, m_weaponId, pAirBurstParams->fragmentClass.c_str(), CGameRules::EHitType::Bullet, fragmentPosition, fragmentDirection, pAirBurstParams->fragmentDamage);

#if DEBUG_FRAGAMENTED_EXPLOSION
			pDebug->AddLine(fragmentPosition, fragmentPosition + (fragmentDirection * 5.0f), Col_SlateBlue, 5.0f);
#endif
		}
	}
}



//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


void CTaggingArrow::ProcessHit( const STarget& target, EventPhysCollision* pCollision )
{
	const bool bWasStuck = m_stickyProjectile.IsStuck();

	Base::ProcessHit(target, pCollision);

	if(gEnv->bServer)
	{
		const bool bIsStuck = m_stickyProjectile.IsStuck();

		if(bIsStuck && bIsStuck != bWasStuck)
		{
			Explode(false);

			ProcessAOETag(m_ownerId, GetEntity()->GetWorldPos());
		}
	}
}

void CTaggingArrow::ProcessAOETag( EntityId shooterId, const Vec3& pos )
{
	CActorManager * pActorManager = CActorManager::GetActorManager();

	pActorManager->PrepareForIteration();

	const float fTagTime = g_pGame->GetHUD()->GetCVars()->hud_tagging_duration;

	CGameRules * pGameRules = g_pGame->GetGameRules();

	const static float kMaxAOETagDistSq = 100.f;
	int nTeam, numActors = pActorManager->GetNumActorsIncludingLocalPlayer();

	if(pGameRules->GetTeamCount() > 0)
	{
		nTeam			= pGameRules->GetTeam(shooterId);
	}
	else
	{		
		nTeam			= -1;
	}

	for( int i = 0; i < numActors; i++)
	{		
		SActorData actorData;
		pActorManager->GetNthActorData(i, actorData);

		if(actorData.teamId != nTeam 
			&& actorData.entityId != shooterId
			&& actorData.health > 0.0f
			&& actorData.position.GetSquaredDistance(pos) < kMaxAOETagDistSq)
		{
			pGameRules->RequestTagEntity(shooterId, actorData.entityId, fTagTime, CGameRules::eRTR_Tagging);
		}
	}
}
