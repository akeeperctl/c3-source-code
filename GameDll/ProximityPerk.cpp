#include "StdAfx.h"
#include "ProximityPerk.h"

#include "Player.h"
#include "HUD/HUDEventDispatcher.h"
#include "GameCVars.h"
#include "Utility/CryWatch.h"
#include "RecordingSystem.h"
#include "Battlechatter.h"
#include "GameRules.h"
#include "GameCodeCoverage/GameCodeCoverageTracker.h"
#include "ActorManager.h"
#include "PlayerPluginEventDistributor.h"

ProximityPerk::ProximityPerk()
	: m_bSuppressBeep(false)
{
	m_range = 0.0f;
	m_lastDetectedRange = 0.0f;

	m_beep.SetSignal("Perk_ProximityAlarm");

	m_detected = false;
	m_bCutoutBeepOnTargetLoss = gEnv->bMultiplayer; // For now...
}


void ProximityPerk::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	CBasePerk::Enter(pEventDist);
	pEventDist->RegisterEvents(this, EPE_Reset, EPE_Spawn, EPE_RoundEnd);
}


void ProximityPerk::HandleEvent(EPlayerPlugInEvent perkEvent, void* data)
{
	switch(perkEvent)
	{
	case EPE_Reset:
	case EPE_Spawn:
		{
			m_range = 0.0f;
			m_lastDetectedRange = 0.0f;
			m_bSuppressBeep = false;
			setDetected(false);
			break;
		}
	case EPE_RoundEnd:
		{
			m_bSuppressBeep = true;
			setDetected(false);
			break;
		}
	default:
		{	
			CBasePerk::HandleEvent (perkEvent, data);
			break;
		}
	}
}

void ProximityPerk::Update(const float dt)
{
	bool inKillCam = g_pGame->GetRecordingSystem() && g_pGame->GetRecordingSystem()->IsPlayingBack();
	if (m_ownerPlayer->IsClient() && InRequiredSuitMode() && m_ownerPlayer->GetSpectatorMode() == CActor::eASM_None && !inKillCam && !m_bSuppressBeep)
	{
		const CPerkManager::SPerkVars * perkVars = CPerkManager::GetInstance()->GetVars();

		float alarmRange, alarmHeight;

		const bool isHunterMode = gEnv->bMultiplayer && g_pGame->GetGameRules()->GetGameMode() == eGM_Gladiator;
		if(!isHunterMode)
		{
			alarmRange = perkVars->perk_proximityAlarm_range;
			alarmHeight = perkVars->perk_proximityAlarm_height;
		}
		else
		{
			alarmRange = perkVars->perk_proximityAlarm_range_hunter;
			alarmHeight = perkVars->perk_proximityAlarm_height_hunter;
		}

		const float normalizedRange = m_range/alarmRange;
		float detectedDistance = 0.0f;

		// Stop beep sound as soon as last target is dead
		if(m_bCutoutBeepOnTargetLoss && m_lastDetectedRange > 0.0f && 
			 m_beep.IsPlaying() && !findClosestTarget(perkVars, &detectedDistance, alarmHeight))
		{
			m_beep.Stop(m_ownerPlayer->GetEntityId()); 
		}

		if(m_range > alarmRange)
		{
			if(m_lastDetectedRange == 0.0f)
			{
				setDetected(false);
			}
			m_range = 0.0f;
			m_lastDetectedRange = 0.0f;
		}
		else if (m_lastDetectedRange == 0.0f && (detectedDistance > 0.0f || findClosestTarget(perkVars, &detectedDistance, alarmHeight))) // Check for new targets in range (if haven't already!)
		{
			CCCPOINT(Perk_ProximityAlarm_DetectedNearbyPlayer);
			NET_BATTLECHATTER(BC_NearbyEnemyDetected, m_ownerPlayer);
			m_lastDetectedRange = detectedDistance;
			audioFeedback(normalizedRange, true);
			if(m_detected == false)
			{
				setDetected(true);
			}
		}
		else
		{
			m_range += dt * (*m_scanSpeed);
		}

		PlayerPluginWatch("Range %.2f Detected %s", m_range, m_lastDetectedRange > 0.0f ? "true" : "false");
	}
}

bool ProximityPerk::findClosestTarget(const CPerkManager::SPerkVars * perkVars, float* detectedDist, const float alarmHeight)
{
	float rangeSq = m_range * m_range;

	const Vec3 playerPos = m_ownerPlayer->GetEntity()->GetWorldPos();

	const EntityId playerId = m_ownerPlayer->GetEntityId();
	const int teamNum = g_pGame->GetGameRules()->GetTeam(playerId);

	const bool	isMultiplayer = gEnv->bMultiplayer;

	float minDistSq = FLT_MAX;

	CActorManager* pActorManager = CActorManager::GetActorManager();
	if(pActorManager)
	{
		pActorManager->PrepareForIteration();
		const int numActors	= pActorManager->GetNumActors();

		for(int i=0; i<numActors; i++)
		{
			SActorData actorData;
			pActorManager->GetNthActorData(i,actorData);

			bool	isEnemy;

			if(isMultiplayer)
			{
				isEnemy = (actorData.teamId != teamNum) || (teamNum == 0);
			}
			else
			{
				isEnemy = actorData.teamId != teamNum;
			}

			if(isEnemy)
			{
				if(actorData.health > 0.0f)
				{
					float distSq = actorData.position.GetSquaredDistance(playerPos);
					if(distSq < rangeSq)
					{
						if(fabsf(playerPos.z - actorData.position.z) < alarmHeight)
						{
							minDistSq = distSq;
							rangeSq = minDistSq;
						}
					}
				}
			}
		}
	}

	if(minDistSq < FLT_MAX)
	{
		float minDist = sqrt_tpl(minDistSq);
		(*detectedDist) = minDist;
		return true;
	}

	return false;
}

void ProximityPerk::InformActiveHasChanged()
{
	const CPerkManager::SPerkVars * perkVars = CPerkManager::GetInstance()->GetVars();

	if(gEnv->bMultiplayer)
	{
		CGameRules* pGameRules = g_pGame->GetGameRules();
		if(pGameRules && pGameRules->GetGameMode() == eGM_Gladiator)
		{
			m_scanSpeed = &perkVars->perk_proximityAlarm_scanSpeed_hunter;
			return;
		}
	}

	switch(GetTier())
	{
	case eTierOne:
		m_scanSpeed = &perkVars->perk_proximityAlarm_scanSpeedTierOne;
		break;
	case eTierTwo:
		m_scanSpeed = &perkVars->perk_proximityAlarm_scanSpeedTierTwo;
		break;
	case eTierThree:
		m_scanSpeed = &perkVars->perk_proximityAlarm_scanSpeedTierThree;
		break;
	default:
		CRY_ASSERT(0);
	}
}

void ProximityPerk::Leave()
{
	setDetected(false);
	CBasePerk::Leave();
}

void ProximityPerk::setDetected(const bool detected)
{
	if(m_detected != detected)
	{
		m_detected = detected;
		SHUDEvent detectedEvent(eHUDEvent_ProximityPerk);
		detectedEvent.AddData(SHUDEventData(m_detected));
		CHUDEventDispatcher::CallEvent(detectedEvent);
	}
}

const void* ProximityPerk::GetData(EPlayerPlugInData dataType)
{
	switch(dataType)
	{
		case EPD_ProximityDistance : return &m_range;
			break;
	}
	return NULL;
}

void ProximityPerk::audioFeedback(float noramlizedRange, bool detected)
{
	if(detected)
	{
		if(m_beep.IsPlaying())
		{
			m_beep.Stop(m_ownerPlayer->GetEntityId());
		}

		CAudioSignalPlayer::SPlaybackParams playbackParams;
		//playbackParams.AddRtpc("proximity", 1.0f - noramlizedRange);
		m_beep.Play(m_ownerPlayer->GetEntityId(), playbackParams);
		
	}
}
