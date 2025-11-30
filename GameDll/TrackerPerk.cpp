#include "StdAfx.h"
#include "TrackerPerk.h"

#include "PerkManager.h"
#include "Player.h"
#include "GameRules.h"
#include "ParticleParams.h"
#include "ActorManager.h"
#include "PlayerPluginEventDistributor.h"
#ifndef _LIB
#include "ParticleParams_TypeInfo.h"
#include "Common_TypeInfo.h"
#endif

#include "GameCodeCoverage/GameCodeCoverageTracker.h"

CTrackerPerk::CTrackerPerk()
: m_updateTimer(0.f)
,	m_muteFootsteps(false)
{
	const char* tier1Effect = "perk_fx.tracker.teir1";
	const char* tier2Effect = "perk_fx.tracker.teir2";
	const char* tier3Effect = NULL;

	m_effect[0] = gEnv->pParticleManager->FindEffect(tier1Effect, "CTrackerPerk::CTrackerPerk");
	m_effect[1] = gEnv->pParticleManager->FindEffect(tier2Effect, "CTrackerPerk::CTrackerPerk");

	if (gEnv->bMultiplayer)
	{
		tier3Effect = "perk_fx.tracker.teir3";
		m_effect[2] = gEnv->pParticleManager->FindEffect(tier3Effect, "CTrackerPerk::CTrackerPerk");
	}
	else
	{
		tier3Effect = "perk_fx.tracker.teir3_sp";
		m_effect[2] = gEnv->pParticleManager->FindEffect(tier3Effect, "CTrackerPerk::CTrackerPerk");
		if (m_effect[2] == NULL)
		{
			//Default to MP one, while we don't have this specific asset
			tier3Effect = "perk_fx.tracker.teir3";
			m_effect[2] = gEnv->pParticleManager->FindEffect(tier3Effect, "CTrackerPerk::CTrackerPerk");
		}
	}

#if !defined(_RELEASE)
	if (!gEnv->IsDedicated())
	{
		if(!m_effect[0])
		{
			GameWarning("Unable to find particleEffect %s", tier1Effect);
		}
		
		if(!m_effect[1])
		{
			GameWarning("Unable to find particleEffect %s", tier2Effect);
		}

		if(!m_effect[2])
		{
			GameWarning("Unable to find particleEffect %s", tier3Effect);
		}
	}
#endif
}

void CTrackerPerk::Update(float dt)
{
	if(m_ownerPlayer->IsClient() && (!gEnv->bMultiplayer || IsTier(eTierTwo)))
	{
		// [JB] Locked to tier 1 in Hunter game mode, so never need to update track list
		if(gEnv->bMultiplayer && g_pGame->GetGameRules()->GetGameMode() == eGM_Gladiator)
		{
			return;
		}

		m_updateTimer -= dt;

		PreProcessTrackedList(dt);
		
		if(m_updateTimer <= 0.f)
		{
			ProcessTrackedActors();

			PostProcessTrackedList();
		}	
	}
}

const int CTrackerPerk::FindInfoIndex(EntityId entityId)
{
	const int numInfos = m_trackedList.size();

	for(int i = 0; i < numInfos; i++)
	{
		if(m_trackedList[i].actorId == entityId)
		{
			return i;
		}
	}

	return -1;
}

void CTrackerPerk::PreProcessTrackedList(float dt)
{
	const int numInfos = m_trackedList.size();

	for(int i = 0; i < numInfos; i++)
	{
		m_trackedList[i].updateTimer = max(m_trackedList[i].updateTimer - dt, 0.f);
		m_trackedList[i].remove = true;
	}
}

void CTrackerPerk::ProcessTrackedActors()
{
	const CPerkManager::SPerkVars* pPerkVars = CPerkManager::GetInstance()->GetVars();
	m_updateTimer += pPerkVars->perk_tracker_updateRate;

	const float minSlopeCos = (float)__fsel(pPerkVars->perk_tracker_steepestSurfaceAngle-180.f,-1.f,cos_tpl(DEG2RAD(pPerkVars->perk_tracker_steepestSurfaceAngle)));
	float maxDistSqrd = sqr(pPerkVars->perk_tracker_maxDistanceToSpawn);
	float individualUpdateRate = pPerkVars->perk_tracker_individualUpdateRateTier1;
	float individualMinMovementSqrd = sqr(pPerkVars->perk_tracker_individualMinDistMovedTier1);
	IParticleEffect* pEffect = m_effect[0];

	if(IsTier(eTierThree) || (!gEnv->bMultiplayer && IsTier(eTierTwo)))
	{
		pEffect = m_effect[1];

		if(m_tier >= eTierThree)
		{
			individualUpdateRate = pPerkVars->perk_tracker_individualUpdateRateTier3;
			individualMinMovementSqrd = sqr(pPerkVars->perk_tracker_individualMinDistMovedTier3);
			pEffect = m_effect[2];

			if(gEnv->bMultiplayer)
			{
				maxDistSqrd = sqr(pPerkVars->perk_tracker_maxDistanceToSpawnExtended);
			}
		}
	}

	if(pEffect)
	{
		CActorManager* pActorManager = CActorManager::GetActorManager();
		pActorManager->PrepareForIteration();

		const int numActors	= pActorManager->GetNumActors();
		const int ownerTeamId = g_pGame->GetGameRules()->GetTeam(m_ownerPlayer->GetEntityId());
		const Vec3 ownerPos = m_ownerPlayer->GetEntity()->GetWorldPos();

		for(int i = 0; i < numActors; i++)
		{
			SActorData actorData;
			pActorManager->GetNthActorData(i, actorData);

			if(ownerTeamId != actorData.teamId && actorData.health > 0 && actorData.position.GetSquaredDistance(ownerPos) < maxDistSqrd)
			{
				CActor* pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(actorData.entityId));

				if(pActor != NULL && !pActor->IsCloaked())
				{
					const int infoIndex = FindInfoIndex(actorData.entityId);

					if(infoIndex >= 0)
					{
						STrackerInfo& info = m_trackedList[infoIndex];

						info.remove = false;

						ProcessIndividualInfo(info, pActor, actorData.position, pEffect, individualUpdateRate, individualMinMovementSqrd, minSlopeCos);
					}
					else
					{
						m_trackedList.push_back(STrackerInfo(actorData.position, 0.f, actorData.entityId));
					}
				}
			}
		}
	}
}

void CTrackerPerk::PostProcessTrackedList()
{
	int numInfos = m_trackedList.size();
	int i = 0;

	while(i < numInfos)
	{
		if(m_trackedList[i].remove)
		{
			m_trackedList.removeAt(i);
			numInfos--;
		}
		else
		{	
			i++;
		}
	}
}

void CTrackerPerk::ProcessIndividualInfo(STrackerInfo& info, CActor* pActor, Vec3 currentPosition, IParticleEffect* pEffect, float individualUpdateRate, float individualMinMovementSqrd, const float minSlopeCos)
{
	if(info.updateTimer <= 0.f && info.lastPosition.GetSquaredDistance(currentPosition) > individualMinMovementSqrd)
	{
		const SActorPhysics& actorPhysics = pActor->GetActorPhysics();

		const Vec3 upDirection(actorPhysics.groundNormal);
		if( upDirection.z < minSlopeCos )
			return;

		const CPerkManager::SPerkVars* pPerkVars = CPerkManager::GetInstance()->GetVars();
		if( (currentPosition.z-actorPhysics.groundHeight) > pPerkVars->perk_tracker_maxGroundHeight )
			return;

		const Vec3 forwardDirection = actorPhysics.velocity.GetNormalized();	

		info.updateTimer += individualUpdateRate;
		info.lastPosition = currentPosition;

		const Quat rotation = Quat::CreateRotationVDir(-forwardDirection) * Quat::CreateRotationX(gf_PI / 2.f);
		Matrix34 mat(rotation);
		mat.SetTranslation(currentPosition);

		IParticleEmitter * pEmitter = pEffect->Spawn(true, mat);
		if(pEmitter)
		{
			SpawnParams params;
			params.fStrength = pPerkVars->perk_tracker_lifetimeStrength;

			pEmitter->SetSpawnParams(params);
		}
		CCCPOINT(Perk_Tracker_PlacedTrackerParticle);
	}
}

void CTrackerPerk::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	CBasePerk::Enter(pEventDist);
	if(gEnv->bMultiplayer)
	{
		pEventDist->RegisterEvent(this, EPE_OverrideFootstepSoundScale);
		m_muteFootsteps = true;
	}
}

void CTrackerPerk::HandleEvent( EPlayerPlugInEvent perkEvent, void* data )
{
	if(perkEvent == EPE_OverrideFootstepSoundScale)
	{
		float* pSoundScale = static_cast<float*>(data);
		(*pSoundScale) = 0.f;
	}
}

const void* CTrackerPerk::GetData( EPlayerPlugInData dataType )
{
	switch(dataType)
	{
	case EPD_MuteFootsteps:
		{
			return &m_muteFootsteps;
		}
	}
	return NULL;
}
