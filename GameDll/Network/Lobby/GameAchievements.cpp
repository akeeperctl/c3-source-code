/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios
-------------------------------------------------------------------------
History:
- 14:05:2010		Created by Steve Humphreys
*************************************************************************/

#include "StdAfx.h"

#include "GameAchievements.h"

#include "ICryReward.h"
#include "GameRules.h"
#include "Network/Lobby/GameLobbyData.h"
#include "Network/Lobby/GameLobby.h"
#include "PersistantStats.h"
#include "Projectile.h"
#include "WeaponSystem.h"
#include "HUD/HUDEventDispatcher.h"
#include "Player.h"
#include "LocalPlayerComponent.h"
#include "StampPerk.h"
#include "ItemSharedParams.h"
#include "EnvironmentalWeapon.h"
#include "IVehicleSystem.h"
#include "FrontEnd/DatabaseManager.h"

#include "AI/GameAISystem.h"

#ifndef _RELEASE
#include "HUD/HUDEventWrapper.h"
#endif

#define THROW_TIME_THRESHOLD	5.0f
#define KICK_TIME_THRESHOLD		5.0f

#ifndef _RELEASE
static AUTOENUM_BUILDNAMEARRAY(s_AchievementNames, C3Achievement);
#endif

CGameAchievements::CGameAchievements()
: m_lastPlayerThrownObject(0)
, m_lastPlayerKickedObject(0)
, m_HMGHitType(-1)
, m_gaussBulletHitType(-1)
, m_allowAchievements(true)
, m_KillTypeFlags(0)
, m_superChargeCounter(0)
, m_currentSuperChargeKillCount(0)
, m_lastKillWeaponId(0)
, m_environmentKillStrike(0)
{
	g_pGame->GetIGameFramework()->RegisterListener(this, "CGameAchievements", FRAMEWORKLISTENERPRIORITY_GAME);

	CGameLobbyManager *pGameLobbyManager = g_pGame->GetGameLobbyManager();
	CRY_ASSERT(pGameLobbyManager || gEnv->IsEditor());
	if(pGameLobbyManager)
	{
		pGameLobbyManager->AddRankedGameListener(this);
	}
}

CGameAchievements::~CGameAchievements()
{
	CGameLobbyManager *pGameLobbyManager = g_pGame->GetGameLobbyManager();
	if(pGameLobbyManager)
	{
		pGameLobbyManager->RemoveRankedGameListener(this);
	}

	g_pGame->GetIGameFramework()->UnregisterListener(this);
	RemoveHUDEventListeners();
}

bool CGameAchievements::GiveAchievement(int achievement)
{
	if(AllowAchievement())
	{
		assert(achievement >= 0 && achievement < eC3A_NumAchievements);

#ifndef _RELEASE
		if(g_pGameCVars->g_debugShowGainedAchievementsOnHUD)
		{
			SHUDEventWrapper::SimpleBannerMessage(s_AchievementNames[achievement], SHUDEventWrapper::kMsgAudioNULL);
		}
#endif

		CPersistantStats::GetInstance()->OnGiveAchievement((ECrysis3Achievement)achievement);

		CDatabaseManager* pMgr = g_pGame->GetDatabaseManager();
		if(pMgr)
		{
			pMgr->OnGiveAchievement((ECrysis3Achievement)achievement);
		}

		ICryLobby* pLobby = gEnv->pNetwork->GetLobby();
		IPlatformOS* pOS = gEnv->pSystem->GetPlatformOS();
		if(pLobby != NULL && pOS != NULL)
		{
			ICryReward* pReward = pLobby->GetReward();
			if(pReward)
			{
				unsigned int user = g_pGame->GetExclusiveControllerDeviceIndex();
				if(user != IPlatformOS::Unknown_User)
				{
					uint32 achievementId = achievement + ACHIEVEMENT_STARTINDEX;

					//-- Award() only puts awards into a queue to be awarded.
					//-- This code here only asserts that the award was added to the queue successfully, not if the award was successfully unlocked.
					//-- Function has been modified for a CryLobbyTaskId, callback and callback args parameters, similar to most other lobby functions,
					//-- to allow for callback to trigger when the award is successfully unlocked (eCLE_Success) or failed to unlock (eCLE_InternalError).
					//-- In the case of trying to unlock an award that has already been unlocked, the callback will return eCLE_Success.
					//-- If callback returns eCLE_Success then the bool alreadyAwarded will indicate if the award has already been unlocked.
					//-- Successful return value of the Award function has been changed from incorrect eCRE_Awarded to more sensible eCRE_Queued.
				
					ECryRewardError error = pReward->Award(user, achievementId, NULL, GiveAchievementCb, this);
					CryLog("Award %d - Error Report %d", achievementId, error);
					CRY_ASSERT(error == eCRE_Queued);

					return (error == eCRE_Queued);
				}
			}
		}
	}
	else
	{
		CryLog("Not Awarding achievement - have been disabled");
	}

	return false;
}

void CGameAchievements::GiveAchievementCb( CryLobbyTaskID taskID, uint32 playerID, uint32 awardID, ECryLobbyError error, bool alreadyAwarded, void* pArg )
{
	if( error == eCLE_Success )
	{
		if( alreadyAwarded == false )
		{
			//new achievement, tell partner telemetry
			if( ICrysis3Lobby* pC3Lobby = gEnv->pLobby->GetLobbyService( gEnv->pLobby->GetLobbyServiceType() )->GetCrysis3Lobby() )
			{
				if( ICrysis3PartnerTelemetry* pTelemetry = pC3Lobby->GetPartnerTelemetry() )
				{
					ICrysis3PartnerTelemetry::EGameDifficulty telemDiff = (ICrysis3PartnerTelemetry::EGameDifficulty)g_pGame->GetDifficultyForTelemetry();

					pTelemetry->AchievementEvent( telemDiff, gEnv->bMultiplayer, awardID );
				}
			}

		}
	}
}

bool CGameAchievements::AllowAchievement()
{
	IPlatformOS* pOS = gEnv->pSystem->GetPlatformOS();
	return m_allowAchievements && (g_pGameCVars->g_EPD == 0);
}

void CGameAchievements::OnActionEvent(const SActionEvent& event)
{
	if(event.m_event == eAE_inGame)
	{
		CGameRules* pGR = g_pGame->GetGameRules();
		CGameLobby* pGameLobby = g_pGame->GetGameLobby();
		if(pGR && (!gEnv->bMultiplayer || (pGameLobby && !pGameLobby->IsPrivateGame())))
		{
			pGR->RegisterKillListener(this);
			
			m_HMGHitType = pGR->GetHitTypeId("HMG");
			m_gaussBulletHitType = pGR->GetHitTypeId("gaussBullet");

			if(gEnv->bMultiplayer)
			{
				pGR->AddGameRulesListener(this);
			}
		}

		m_lastPlayerThrownObject = 0;
		m_lastPlayerKickedObject = 0;
		m_KillTypeFlags = 0;
		m_superChargeCounter = 0;
		m_currentSuperChargeKillCount = 0;
		m_lastKillWeaponId = 0;
		m_environmentKillStrike = 0;
		m_nonDetectedKillsQueue.clear();

		m_pDeerAntlerClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass( "DeerAntler" );
		g_pGame->GetIGameFramework()->GetNetworkSafeClassId( m_explosiveArrowClass, "StickyExplosiveArrow" );
		g_pGame->GetIGameFramework()->GetNetworkSafeClassId( m_airburstArrowClass, "AirBurstArrow" );
	}

	// NB: by the time the eAE_unloadlevel event is sent the game
	//	rules is already null: can't unregister.
}

void CGameAchievements::OnHUDEvent(const SHUDEvent& event)
{
	// assuming that we don't want to detect anything in MP.
	if(gEnv->bMultiplayer == false)
	{
		if(event.eventType == eHUDEvent_OnEntityScanned)
		{
			g_pGame->GetPersistantStats()->IncrementClientStats(EIPS_ScanObject, 1);
		}
		else if(event.eventType == eHUDEvent_OnSuitOverChargeChanged)
		{
			m_superChargeCounter = event.GetData(1).GetInt();
			m_currentSuperChargeKillCount = 0;
		}
	}
}

// TODO: Clean up this function and related code, once we start to hook up specific C3 achievements
void CGameAchievements::OnEntityKilled(const HitInfo &hitInfo)
{
	// target must be an AI in SP
	IActor* pTarget = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(hitInfo.targetId);
	if(!pTarget || (pTarget->IsPlayer() && !gEnv->bMultiplayer))
		return;

	if(pTarget->IsClient()) //Going Commando kills must be made in a single life
	{
		m_KillTypeFlags &= ~(eCKT_PrimaryWeapon|eCKT_SecondaryWeapon|eCKT_ExplosiveWeapon);
		return;
	}

	// shooter might be null, if this is a collision, but will be checked otherwise
	IActor* pShooter = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(hitInfo.shooterId);
	
	const bool shooterIsClient = (pShooter != NULL) && (pShooter->IsClient());
	const ECategorisedHitType hitCategory = CategoriseHit(hitInfo.type);
	
	if(gEnv->bMultiplayer == false)
	{	
		CheckObjectThrownCollisionKill( hitCategory, hitInfo );

		if(shooterIsClient)
		{
			CheckSuperChargedKill( pShooter );
			CheckBangForTheBuckKill( pTarget, hitInfo.projectileClassId );
		}

		const bool isObjectThrownByPlayer = WeaponIsObjectThrownByPlayer(hitInfo.weaponId);
		const bool isObjectKickedByPlayer = WeaponIsObjectKickedByPlayer(hitInfo.weaponId);
		const bool specialCollisionKill = isObjectThrownByPlayer || isObjectKickedByPlayer;
		if(shooterIsClient || specialCollisionKill)
		{
			if(isObjectKickedByPlayer)
			{
				IActor* pClientActor = g_pGame->GetIGameFramework()->GetClientActor();
				if((pClientActor != NULL) && static_cast<CPlayer*>(pClientActor)->IsPerkActive(ePerk_Kick))
				{
					g_pGame->GetPersistantStats()->IncrementClientStats( EIPS_BruteForceKickKills );
				}
			}

			CheckEnvironmentKillStrike(hitInfo, specialCollisionKill);
		}
	}
	else if(gEnv->bMultiplayer && shooterIsClient)
	{
		switch(hitCategory)
		{
			case eCHT_Stamp:
				{
					m_KillTypeFlags |= eCKT_Stamp;

					CStampPerk* pStampPerk = static_cast<CStampPerk*>(static_cast<CPlayer*>(pShooter)->GetPerkInstance(ePerk_Stamp));
					if(pStampPerk && pStampPerk->GetStampStartHeight() - hitInfo.pos.z >= CPerkManager::GetInstance()->GetVars()->perk_Stamp_birdOfPreyHeight)
					{
						GiveAchievement(eC3A_MP_Bird_Of_Prey);
					}
				}
				break;

			case eCHT_StealthKill:
				{
					m_KillTypeFlags |= eCKT_StealthKill;
				}
				break;

			case eCHT_PickAndThrow:
				{
					m_KillTypeFlags |= eCKT_PickAndThrow;

					if(CEnvironmentalWeapon *pEnvWeapon = static_cast<CEnvironmentalWeapon*>(g_pGame->GetIGameFramework()->QueryGameObjectExtension(hitInfo.weaponId, "EnvironmentalWeapon")))
					{
						pEnvWeapon->CheckAchievements(pShooter);
					}
				}
				break;

			case eCHT_PingerRipOut:
				{
					GiveAchievement(eC3A_MP_Rudely_Interrupted);
				}
				break;
			
			case eCHT_Bullet:
			case eCHT_Grenade:  //eCHT_Grenade is "Frag" hit type, so also includes C4
				{
					IItemSystem* pItemSystem = g_pGame->GetIGameFramework()->GetIItemSystem();
					if(IItem* pItem = pItemSystem->GetItem(hitInfo.weaponId))
					{
						const EItemCategoryType itemCategoryType = (EItemCategoryType)GetItemCategoryTypeByClass(pItem->GetEntity()->GetClass());
						if(itemCategoryType == eICT_Primary)
						{
							m_KillTypeFlags |= eCKT_PrimaryWeapon;
						}
						else if(itemCategoryType == eICT_Secondary)
						{
							m_KillTypeFlags |= eCKT_SecondaryWeapon;
						}
						else if(itemCategoryType == eICT_Grenade || itemCategoryType == eICT_Explosive)
						{
							m_KillTypeFlags |= eCKT_ExplosiveWeapon;
						}
					}

					const uint8 commandoFlags = eCKT_PrimaryWeapon|eCKT_SecondaryWeapon|eCKT_ExplosiveWeapon;
					if((m_KillTypeFlags & commandoFlags) == commandoFlags)
					{
						GiveAchievement(eC3A_MP_Going_Commando);
					}
				}
				break;
				
			default:
				break;
		}

		const uint8 specialistFlags = eCKT_Stamp|eCKT_StealthKill|eCKT_PickAndThrow;
		if((m_KillTypeFlags & specialistFlags) == specialistFlags)
		{
			GiveAchievement(eC3A_MP_The_Specialist);
		}
	}
}

void CGameAchievements::PlayerThrewObject(const EntityId objectId, const bool ai)
{
	if(gEnv->bMultiplayer)
		return;

	if(ai)
	{
		g_pGame->GetPersistantStats()->IncrementClientStats(EIPS_GrabAndThrow, 1);
	}

	m_lastPlayerThrownObject = objectId;
	m_lastPlayerThrownTime = gEnv->pTimer->GetFrameStartTime();
}

void CGameAchievements::PlayerKickedObject(const EntityId objectId)
{
	m_lastPlayerKickedObject = objectId;
	m_lastPlayerKickTime = gEnv->pTimer->GetFrameStartTime();;
}

void CGameAchievements::AddHUDEventListeners()
{
	CHUDEventDispatcher::AddHUDEventListener(this, "OnEntityScanned");
	CHUDEventDispatcher::AddHUDEventListener(this, "OnSuitOverChargeChanged");
}

void CGameAchievements::RemoveHUDEventListeners()
{
	CHUDEventDispatcher::RemoveHUDEventListener(this);
}

bool CGameAchievements::AttemptQueueNonDetectedKill(const EIntPersistantStats killStat)
{
	CGameAISystem* pGameAISystem = g_pGame->GetGameAISystem();
	if(pGameAISystem == NULL)
		return false;

	// If AI was already alerted, don't even queue the kill
	const bool aiAlerted = (pGameAISystem->GetAIAwarenessToPlayerHelper().GetIntAwareness() == CAIAwarenessToPlayerHelper::AI_Awarness_To_Player_Alerted);
	if(aiAlerted)
		return false;

	if(m_nonDetectedKillsQueue.size() < m_nonDetectedKillsQueue.max_size())
	{
		m_nonDetectedKillsQueue.push_back(SNonDetectedKill(killStat, GetGameConstCVar(g_achievements_aiDetectionDelay)));
		return true;
	}

	GameWarning("Achievements: Could not queue %s 'non detected kill', consider increasing the queue size", CPersistantStats::GetNameFromIntStat(killStat));

	return false;
}

void CGameAchievements::Update(const float frameTime)
{
	if(m_nonDetectedKillsQueue.empty())
		return;

	CGameAISystem* pGameAISystem = g_pGame->GetGameAISystem();
	if(pGameAISystem == NULL)
		return;

	const bool aiNotAlerted = (pGameAISystem->GetAIAwarenessToPlayerHelper().GetIntAwareness() < CAIAwarenessToPlayerHelper::AI_Awarness_To_Player_Alerted);

	size_t i = 0;
	while(i < m_nonDetectedKillsQueue.size())
	{
		SNonDetectedKill& nonDetectedKill = m_nonDetectedKillsQueue[i];

		const float newTimeOut = nonDetectedKill.m_timeOut - frameTime;
		nonDetectedKill.m_timeOut = newTimeOut;
		if(newTimeOut > 0.0f)
		{
			++i;
		}
		else
		{
			if(aiNotAlerted)
			{
				CPersistantStats::GetInstance()->IncrementClientStats( nonDetectedKill.m_killStat );
			}
	
			m_nonDetectedKillsQueue.removeAt(i); //This will swap with the last element if possible (so don't increment)
		}
	}
}

CGameAchievements::ECategorisedHitType CGameAchievements::CategoriseHit(int hitType)
{
	ECategorisedHitType outType;

	if(hitType == CGameRules::EHitType::Collision)
	{
		outType = eCHT_Collision;
	}
	else if(hitType == CGameRules::EHitType::Frag)
	{
		outType = eCHT_Grenade;
	}
	else if(hitType == CGameRules::EHitType::Bullet
				|| hitType == CGameRules::EHitType::HeavyBullet
				|| hitType == m_HMGHitType
				|| hitType == m_gaussBulletHitType)
	{
		outType = eCHT_Bullet;
	}
	else if(hitType == CGameRules::EHitType::Stamp)
	{
		outType = eCHT_Stamp;
	}
	else if(hitType == CGameRules::EHitType::StealthKill || hitType == CGameRules::EHitType::StealthKill_Maximum)
	{
		outType = eCHT_StealthKill;
	}
	else if(hitType == CGameRules::EHitType::EnvironmentalThrow || hitType == CGameRules::EHitType::EnvironmentalMelee)
	{
		outType = eCHT_PickAndThrow;
	}
	else if(hitType == CGameRules::EHitType::PingerRipOut)
	{
		outType = eCHT_PingerRipOut;
	}
	else
	{
		outType = eCHT_Other;
	}

	return outType;
}

void CGameAchievements::SetRankedGame(const bool rankedGame)
{
	m_allowAchievements = rankedGame;
}

void CGameAchievements::GameOver( EGameOverType localWinner, bool isClientSpectator )
{
	CGameLobby* pGameLobby = g_pGame->GetGameLobby();
	if(pGameLobby && !pGameLobby->IsPrivateGame() && !isClientSpectator && !gEnv->IsDedicated())
	{
		CPlayer* pPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
		if(pPlayer && pPlayer->GetLocalPlayerComponent()->CanCompleteTrainingWheelsAchievement())
		{
			const EGameMode mode = g_pGame->GetGameRules()->GetGameMode();
			if(mode != eGM_Gladiator && mode != eGM_Assault)
			{
				GiveAchievement(eC3A_MP_Kicking_Off_The_Training_Wheels);
			}
		}
	}
}

void CGameAchievements::CheckObjectThrownCollisionKill( const ECategorisedHitType hitCategory, const HitInfo& hitInfo )
{
	if(hitCategory != eCHT_Collision)
		return;

	if(WeaponIsObjectThrownByPlayer(hitInfo.weaponId))
	{
		CPersistantStats::GetInstance()->IncrementClientStats( EIPS_ThrownObjectKill );

		// AI was killed by an object the player threw in the last x seconds...
		AttemptQueueNonDetectedKill( EIPS_ThrownObjectKillWithoutAlertingAI );
	}
}

void CGameAchievements::CheckSuperChargedKill( IActor* pShooterActor )
{
	CRY_ASSERT(pShooterActor != NULL);
	CRY_ASSERT(pShooterActor->IsClient());

	if(m_superChargeCounter == 0)
		return;

	const int killsForAchievement = 10; 
	CPlayer* pClientPlayer = static_cast<CPlayer*>(pShooterActor);
	if(pClientPlayer->GetPerkData<int>(EPD_SuperChargesCounter) == m_superChargeCounter)
	{
		m_currentSuperChargeKillCount++;
		if(m_currentSuperChargeKillCount == killsForAchievement)
		{
			GiveAchievement( eC3A_SPSkill_Post_Human );
		}
	}
}

void CGameAchievements::CheckEnvironmentKillStrike(const HitInfo& hitInfo, const bool specialCollisionKill)
{
	//Reject projectile kills and kills from unknown weapon
	if((hitInfo.projectileId != 0) || (hitInfo.weaponId == 0))
		return;

	//Filter non-special collision kills
	if((hitInfo.weaponId == hitInfo.shooterId) && (specialCollisionKill == false))
		return;

	//Reject weapon kills
	IItem* pItem = g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(hitInfo.weaponId);
	if(pItem != NULL)
		return;

	//Reject vehicle kills
	IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(hitInfo.weaponId);
	if(pVehicle != NULL)
		return;

	//If a different object caused the kill reset
	if (m_lastKillWeaponId != hitInfo.weaponId)
	{
		m_lastKillWeaponId = hitInfo.weaponId;
		m_environmentKillStrike = 0;
	}

	const int killStrikeThreshold = 2;

	m_environmentKillStrike++;
	if(m_environmentKillStrike == killStrikeThreshold)
	{
		GiveAchievement( eC3A_SPSkill_Improviser );
	}
}

void CGameAchievements::CheckBangForTheBuckKill(const IActor* pTarget, const uint16 projectileClassId)
{
	CRY_ASSERT(pTarget != NULL);

	if(pTarget->GetEntity()->GetClass() != m_pDeerAntlerClass)
		return;
	
	if((projectileClassId != m_airburstArrowClass) && (projectileClassId != m_explosiveArrowClass))
		return;

	GiveAchievement( eC3A_SPLevel_BangForTheBuck );
}

bool CGameAchievements::WeaponIsObjectThrownByPlayer(const EntityId weaponId) const
{
	const CTimeValue now = gEnv->pTimer->GetFrameStartTime();

	return (weaponId != 0) && (weaponId == m_lastPlayerThrownObject) && ((now-m_lastPlayerThrownTime) < THROW_TIME_THRESHOLD);
}

bool CGameAchievements::WeaponIsObjectKickedByPlayer(const EntityId weaponId) const
{
	const CTimeValue now = gEnv->pTimer->GetFrameStartTime();
	return (weaponId != 0) && (weaponId == m_lastPlayerKickedObject) && ((now-m_lastPlayerKickTime) < KICK_TIME_THRESHOLD);
}


