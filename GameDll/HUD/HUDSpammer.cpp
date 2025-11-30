#include "StdAfx.h"

#include "HUDSpammer.h"

#if ENABLE_HUD_EXTRA_DEBUG

#include "HUDCVars.h"
#include "HUD/HUDTypes.h"
#include "HUD/HUDObjectManager.h"
#include "HUD/HUD_Radar.h"
#include "HUD/HUD_ObjectiveDisplay.h"
#include "HUD/HUD_Video.h"
#include "HUD/HUD_EnergyAndSuitMode.h"
#include "HUD/Objects/HUD_WeaponInfo.h"
#include "HUD/Objects/HUD_BattleLog.h"
#include "HUD/UI/UIObjectives.h"
#include "HUD/HUDMissionObjectiveSystem.h"
#include "HUDEventWrapper.h"

#include "IActorSystem.h"
#include "Player.h"
#include "StatsRecordingMgr.h"
#include "PlayerPlugin_Interaction.h"

//////////////////////////////////////////////////////////////////////////

CHUDSpammer* CHUDSpammer::s_pInst = NULL;

CHUDSpammer::TFakeEntities CHUDSpammer::m_fakeEntities;
CHUD_Radar* CHUDSpammer::m_pRadarInstance=NULL;
CHUD_ObjectiveDisplay* CHUDSpammer::m_pObjectiveDisplayInstance=NULL;
CHUD_WeaponInfo* CHUDSpammer::m_pWeaponInfoInstance=NULL;

//////////////////////////////////////////////////////////////////////////

CHUDSpammer::CHUDSpammer()
: m_timeCumulator_messages(0.0f)
, m_timeCumulator_crosshair(0.0f)
{
}

CHUDSpammer::~CHUDSpammer()
{
}

void CHUDSpammer::OnPostUpdate(float fDeltaTime)
{
	if (gEnv->bMultiplayer)
	{
		UpdateMPSPecific(fDeltaTime);
	}
	else
	{
		UpdateSPSPecific(fDeltaTime);
	}

	// show SP stuff for MP as well
	{
		UpdateShared(fDeltaTime);
	}
}

void CHUDSpammer::UpdateMPSPecific(const float fDeltaTime)
{
	// Every 5 seconds send some messages to the hud.
	float timeCumulator_messages = m_timeCumulator_messages+fDeltaTime;
	if(timeCumulator_messages>5.0f)
	{
		gEnv->pConsole->ExecuteString( "hud_battlelog_test 16" );
		gEnv->pConsole->ExecuteString( "hud_fakePerks" );
		gEnv->pConsole->ExecuteString( "hud_fakeScores" );
		gEnv->pConsole->ExecuteString( "hud_fakeGameStateNotify" );
		gEnv->pConsole->ExecuteString( "hud_fakedogtagcollected" );

		const int bigMessage = rand()%8;
		switch(bigMessage)
		{
			case 0:
				SHUDEventWrapper::OnBigMessage("i am a subtitle", "I AM A TITLE");
				break;
			case 1:
				SHUDEventWrapper::OnBigMessage("You Are A", "CELL OPERATIVE");
				break;
			case 2:
				SHUDEventWrapper::OnBigMessage("You Are A", "PREDATOR");
				break;
			case 3:
				SHUDEventWrapper::OnBigMessage("You Are A", "PREDATOR");
				break;
			case 4:
				SHUDEventWrapper::OnBigMessage("", "Capture the Spears");
				break;
			case 5:
				SHUDEventWrapper::OnBigMessage("", "Maximum Suit Charged");
				break;
			case 6:
				SHUDEventWrapper::OnBigMessage("", "Maximum Suit Detected");
				break;
			case 7:
				SHUDEventWrapper::OnBigMessage("", "Final Spear Emerging");
				break;
		}

		/*
		static bool done = false;
		done = !done;
		if(done)
		{
			gEnv->pConsole->ExecuteString( "hud_fakebonusawarded" );
		}
		else
		{
			gEnv->pConsole->ExecuteString( "hud_fakebonusused" );
		}
		*/
		timeCumulator_messages = 0.0f;
	}
	m_timeCumulator_messages = timeCumulator_messages;
}

void CHUDSpammer::UpdateSPSPecific(const float fDeltaTime)
{
	UpdateFakeObjectives(fDeltaTime);
	UpdateFakeTransmission(fDeltaTime);
}

void CHUDSpammer::UpdateShared(const float fDeltaTime)
{
	UpdateFakeRadarData(fDeltaTime);
	UpdateFakeLowEnergy(fDeltaTime);
	UpdateFakeWeaponInfo(fDeltaTime);
	UpdateFakeCrosshairInfo(fDeltaTime);
}

void CHUDSpammer::Start()
{
	CRY_ASSERT(!s_pInst);
	if (s_pInst)
		return;

	s_pInst = new CHUDSpammer;
	if(g_pGame)
	{
		g_pGame->GetIGameFramework()->RegisterListener(s_pInst,"CHUDSpammer", FRAMEWORKLISTENERPRIORITY_GAME);
	}

	if (gEnv->bMultiplayer)
	{
		CHUDSpammer::SpawnDummyPlayers();

		gEnv->pConsole->ExecuteString( "hud_fakescores" );
		gEnv->pConsole->ExecuteString( "perk teamsuperradar" );
		gEnv->pConsole->ExecuteString( "perk deflection" );
		gEnv->pConsole->ExecuteString( "g_dummyPlayersCommitSuicide 1" );
		gEnv->pConsole->ExecuteString( "hud_pc_invite_test 1");
	}
	else // SP Specific
	{
		gEnv->pConsole->ExecuteString( "hud_fakeobjectives 1" );
		gEnv->pConsole->ExecuteString( "hud_faketransmission" );
	}

	// Shared
	gEnv->pConsole->ExecuteString( "hud_fakeradardata 1");
	gEnv->pConsole->ExecuteString( "hud_fakeweaponinfo 1" );
	gEnv->pConsole->ExecuteString( "hud_fakelowenergy" );
}

void CHUDSpammer::Stop()
{
	CRY_ASSERT(s_pInst);
	if(g_pGame)
	{
		g_pGame->GetIGameFramework()->UnregisterListener(s_pInst);
	}
	SAFE_DELETE(s_pInst);

	gEnv->pConsole->ExecuteString( "hud_fakeradardata 0");
	gEnv->pConsole->ExecuteString( "hud_fakeobjectives 0");
	gEnv->pConsole->ExecuteString( "hud_fakeweaponinfo 0" );
	gEnv->pConsole->ExecuteString( "hud_pc_invite_test 0");
}

void CHUDSpammer::SpawnDummyPlayers()
{
	const EntityId localPlayerId = g_pGame->GetIGameFramework()->GetClientActorId();
	IActorIteratorPtr pIter = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->CreateActorIterator();
	IActor *pActor = NULL;
	int numPlayersInGame = 1;
	while( (pActor = pIter->Next()) )
	{
		if( pActor->GetEntityId() != localPlayerId )
		{
			numPlayersInGame++;
		}
	}

	string playerSpawnCmd;
	playerSpawnCmd.Format("spawnDummyPlayers %d", MAX_PLAYER_LIMIT-numPlayersInGame);
	gEnv->pConsole->ExecuteString( playerSpawnCmd.c_str() );
}

/*static*/ void CHUDSpammer::CmdThrottleHUD(IConsoleCmdArgs *pArgs)
{
	const int numArgs = pArgs->GetArgCount();
	bool on = true;
	if(numArgs >= 2)
	{
		on = (0!=atoi(pArgs->GetArg(1)));
	}



	if(on)
	{
		CHUDSpammer::Start();	
	}
	else
	{
		CHUDSpammer::Stop();
	}
}

void CHUDSpammer::CmdFakeRadarData( IConsoleCmdArgs *pArgs )
{
	const int numArgs = pArgs->GetArgCount();
	bool on = true;
	if(numArgs >= 2)
	{
		on = (0!=atoi(pArgs->GetArg(1)));
	}

	if (on)
	{
		CHUD* pHUD = g_pGame->GetHUD();
		if (!pHUD)
			return;

		CHUDObjectManager* pHUDObjectManager = pHUD->GetObjectManager();
		if (!pHUDObjectManager)
			return;

		m_pRadarInstance = static_cast<CHUD_Radar*>(pHUDObjectManager->FindObjectByName("Radar"));
		if (!m_pRadarInstance)
			return;

		if (m_fakeEntities.size() != 0)
			return;

		IGameFramework* pGameFramework = gEnv->pGame->GetIGameFramework();
		CRY_ASSERT(pGameFramework != NULL);

		IActor* pClientActor = pGameFramework->GetClientActor();
		CRY_ASSERT(pClientActor != NULL);
		if (!pClientActor || !pClientActor->IsPlayer())
			return;

		CPlayer* pPlayer = static_cast<CPlayer*>(pClientActor);
		IEntity* pPlayerEntity = pPlayer->GetEntity();
		CRY_ASSERT(pPlayerEntity != NULL);

		const Vec3 origPos = pPlayerEntity->GetWorldPos();
		Vec3 offset(-50.0f, 0.0f,0.0f); // Upper left corner
		Vec3 curPos = origPos + offset;
		int intervalAmt = 10;
		int curInterval = 1;
		CryFixedStringT<32> debugName;

		// Need to modify entity pos so icons added in diff pos
		for (int i = 0; i < CHUD_Radar::k_maxRadarDataSupported; i++)
		{
			// Create fake entity so radar update won't delete
			SEntitySpawnParams params;
			params.pClass = gEnv->pEntitySystem->GetClassRegistry()->GetDefaultClass();
			params.nFlags |= ENTITY_FLAG_NO_PROXIMITY|ENTITY_FLAG_UNREMOVABLE | ENTITY_FLAG_UPDATE_HIDDEN;
			debugName.Format("hudfakeentity_%d", (int)i);
			params.sName = debugName.c_str();
			IEntity* pEntity = gEnv->pEntitySystem->SpawnEntity( params );
			CRY_ASSERT(pEntity != NULL);
			if (!pEntity)
				return;
			const EntityId fakeEntityID = pEntity->GetId();
			m_fakeEntities.push_back(fakeEntityID);

			CHUD_RadarIcon* pCorrespondingRadarIcon = m_pRadarInstance->AddRadarData(eRadarDataType_Enemy);
			if (!pCorrespondingRadarIcon) // May be full already
			{
				continue;
			}

			// Set as temp icon
			m_pRadarInstance->SetupEntity(pCorrespondingRadarIcon, fakeEntityID, 0.0f, false, false, false, EGRMO_Unknown, true);
			pCorrespondingRadarIcon->m_icon = CHUD_RadarIcon::eIcon_EnemyArrow;
			pCorrespondingRadarIcon->m_noUpdatingPos = curPos;
			pCorrespondingRadarIcon->m_entityId = fakeEntityID; // Normally is 0 and timer is not 0.0f, did this so here indefinately

			// Since using a fake entity with fake pos, force flash icon showing
			CHUD_RadarIcon::SFlashData* pFlashData = pCorrespondingRadarIcon->GetFlashData();
			if (pFlashData != NULL)
			{
				pFlashData->SetIconVisible(true);
			}

			m_pRadarInstance->ShowSoundWaveFromActivity(fakeEntityID, true);

			// Update pos
			if (curInterval == 10)
			{
				curPos.x = origPos.x + offset.x; // Back to left
				curPos.y += 10.0f;
				curInterval = 1;
			}
			else
			{
				curPos.x += 10.0f;
				curInterval++;
			}
		}
	}
	else
	{
		CRY_ASSERT(m_pRadarInstance != NULL);
		if (!m_pRadarInstance)
			return;

		for (size_t i = 0; i < m_fakeEntities.size(); i++)
		{
			m_pRadarInstance->RemoveEntity(m_fakeEntities[i]);
			gEnv->pEntitySystem->RemoveEntity(m_fakeEntities[i]);
		}
		m_fakeEntities.clear();

		// Will be auto cleaned up by radar

		m_pRadarInstance = NULL;
	}
}

void CHUDSpammer::UpdateFakeRadarData(const float fDeltaTime)
{
	static float repeatTime = 1.0f;
	static float curTime = 0.0f;
	curTime += fDeltaTime;

	if (curTime >= repeatTime)
	{
		curTime = 0.0f;

		for (size_t i = 0; i < m_fakeEntities.size(); i++)
		{
			const EntityId fakeEntityID = m_fakeEntities[i];
			SHUDEvent event(eHUDEvent_OnGrenadeExploded);
			event.AddData(SHUDEventData((int)fakeEntityID));
			CHUDEventDispatcher::CallEvent(event);
		}
	}
}

void CHUDSpammer::CmdFakeObjectives( IConsoleCmdArgs *pArgs )
{
	const int numArgs = pArgs->GetArgCount();
	bool on = true;
	if(numArgs >= 2)
	{
		on = (0!=atoi(pArgs->GetArg(1)));
	}

	CHUDMissionObjectiveSystem* pMOSystem = g_pGame->GetMOSystem();
	CRY_ASSERT(pMOSystem != NULL);
	CHUDMissionObjectiveSystem::TObjectives& objectives = pMOSystem->m_currentMissionObjectives;
	CHUDMissionObjective* pObjective = pMOSystem->GetMissionObjective("huddebug_fakeobjective");

	if (on)
	{
		CHUD* pHUD = g_pGame->GetHUD();
		if (!pHUD)
			return;

		CHUDObjectManager* pHUDObjectManager = pHUD->GetObjectManager();
		if (!pHUDObjectManager)
			return;

		m_pObjectiveDisplayInstance = static_cast<CHUD_ObjectiveDisplay*>(pHUDObjectManager->FindObjectByName("ObjectiveDisplay"));
		if (!m_pObjectiveDisplayInstance)
			return;

		if (!pObjective)
		{
			CHUDMissionObjective objective(pMOSystem, "huddebug_fakeobjective", "Save the princess!", "Save the princess!", false);
			objective.SetSilent(false);
			objective.SetStatus(CHUDMissionObjective::ACTIVATED);
			objectives.push_back(objective);
		}

		UpdateFakeObjectives(10.0f);
	}
	else
	{
		CRY_ASSERT(m_pObjectiveDisplayInstance != NULL);
		if (!m_pObjectiveDisplayInstance)
			return;

		CHUDMissionObjectiveSystem::TObjectives::iterator iter = objectives.begin();
		CHUDMissionObjectiveSystem::TObjectives::iterator iterEnd = objectives.end();
		for (; iter != iterEnd; ++iter)
		{
			CHUDMissionObjective& objective = *iter;
			if (strcmp(objective.GetID(), "huddebug_fakeobjective") == 0)
			{
				objectives.erase(iter);
				m_pObjectiveDisplayInstance->m_objectives.clear();
				m_pObjectiveDisplayInstance->m_dirty |= CHUD_ObjectiveDisplay::eDF_Objective;

				break;
			}
		}

		m_pObjectiveDisplayInstance = NULL;
	}
}

/*static*/ void CHUDSpammer::UpdateFakeObjectives(const float fDeltaTime)
{
	if (!m_pObjectiveDisplayInstance)
		return;

	static float repeatTime = 2.5f;
	static float curTime = 0.0f;
	curTime += fDeltaTime;

	if (curTime >= repeatTime)
	{
		curTime = 0.0f;

		m_pObjectiveDisplayInstance->m_objectives.clear();
		m_pObjectiveDisplayInstance->m_objectives.push_back("huddebug_fakeobjective");
		m_pObjectiveDisplayInstance->m_dirty |= CHUD_ObjectiveDisplay::eDF_Objective|CHUD_ObjectiveDisplay::eDF_New;

		// Record 'NewObjective' telemetry stats.

		CStatsRecordingMgr::TryTrackEvent(gEnv->pGame->GetIGameFramework()->GetClientActor(), eGSE_NewObjective, "unknown objective");
		CAudioSignalPlayer::JustPlay("HUD_ObjectiveUpdated");

		m_pObjectiveDisplayInstance->m_typeWriters[0].Start("Commit suicide!", "@hud_objective_prefix_primary", &m_pObjectiveDisplayInstance->m_dirty, 6.0f, 3.0f, CHUDMissionObjective::FAILED);
	}

	m_pObjectiveDisplayInstance->m_bFromObjectiveChanged = true;
}

void CHUDSpammer::CmdFakeLowEnergy( IConsoleCmdArgs *pArgs )
{
	UpdateFakeLowEnergy(1.0f);
}

/*static*/ void CHUDSpammer::UpdateFakeLowEnergy(const float fDeltaTime)
{
	static float repeatTime = 0.5f;
	static float curTime = 0.0f;
	curTime += fDeltaTime;

	if (curTime >= repeatTime)
	{
		curTime = 0.0f;

		SHUDEvent event(eHUDEvent_OnEnergyChanged);
		event.AddData(SHUDEventData(0.0f));
		event.AddData(SHUDEventData(0));
		CHUDEventDispatcher::CallEvent(event);
		const float displayTime = gEnv->bMultiplayer ? g_pGame->GetHUD()->GetCVars()->hud_warningDisplayTimeMP : g_pGame->GetHUD()->GetCVars()->hud_warningDisplayTimeSP;
		SHUDEventWrapper::DisplayInfo( eInfo_Warning, displayTime, "@hud_low_energy" ); // Forces low energy msg since only called first time
	}
}

void CHUDSpammer::CmdFakeWeaponInfo( IConsoleCmdArgs *pArgs )
{
	const int numArgs = pArgs->GetArgCount();
	bool on = true;
	if(numArgs >= 2)
	{
		on = (0!=atoi(pArgs->GetArg(1)));
	}

	if (on)
	{
		CHUD* pHUD = g_pGame->GetHUD();
		if (!pHUD)
			return;

		CHUDObjectManager* pHUDObjectManager = pHUD->GetObjectManager();
		if (!pHUDObjectManager)
			return;

		m_pWeaponInfoInstance = static_cast<CHUD_WeaponInfo*>(pHUDObjectManager->FindObjectByName("HUD_WeaponInfo"));
		if (!m_pWeaponInfoInstance)
			return;

		UpdateFakeWeaponInfo(1.0f);
	}
	else
	{
		SInteractionInfo fakeInteractionInfo;
		fakeInteractionInfo.interactionCustomMsg = "";
		fakeInteractionInfo.interactionType = eInteraction_None;
		fakeInteractionInfo.interactiveEntityId = 0;
		fakeInteractionInfo.lookAtInfo.lookAtTargetId = 0;

		SHUDEvent event;
		event.eventType = eHUDEvent_OnUsableChanged;
		event.AddData(SHUDEventData((const void*)&fakeInteractionInfo));
		event.AddData(bool(fakeInteractionInfo.lookAtInfo.lookAtTargetId!=0));
		CHUDEventDispatcher::CallEvent(event);

		m_pWeaponInfoInstance = NULL;
	}
}

/*static*/ void CHUDSpammer::UpdateFakeWeaponInfo(const float fDeltaTime)
{
	if (!m_pWeaponInfoInstance)
		return;

	static float repeatTime = 0.5f;
	static float curTime = 0.0f;
	curTime += fDeltaTime;

	if (curTime >= repeatTime)
	{
		curTime = 0.0f;
		
		CPlayer* pPlayer = static_cast<CPlayer*>(gEnv->pGame->GetIGameFramework()->GetClientActor());
		if(!pPlayer)
			return;

		SInteractionInfo fakeInteractionInfo;
		fakeInteractionInfo.interactionCustomMsg = "Press Alt-F4 for a good time";
		fakeInteractionInfo.interactionType = eInteraction_PickupItem;
		fakeInteractionInfo.interactiveEntityId = pPlayer->GetCurrentItemId(); // Show current weapon stats
		fakeInteractionInfo.lookAtInfo.lookAtTargetId = pPlayer->GetCurrentItemId();

		SHUDEvent event;
		event.eventType = eHUDEvent_OnUsableChanged;
		event.AddData(SHUDEventData((const void*)&fakeInteractionInfo));
		event.AddData(bool(fakeInteractionInfo.lookAtInfo.lookAtTargetId!=0));
		CHUDEventDispatcher::CallEvent(event);

		// Force update so nolonger dirty
		m_pWeaponInfoInstance->Update(0.0f);

		// Want all stats to be flashing
		SFlashVarValue statArgs[3] = {0, 0, 0};
		for (int i = 0; i < eWeaponStat_NumStats; i++)
		{
			statArgs[0] = s_weaponStatNames[i];
			const EWeaponStat weaponStatEnumVal = (EWeaponStat)i;
			statArgs[1] = 10;
			statArgs[2] = 1;
			m_pWeaponInfoInstance->m_pObjectRoot->Invoke("setWeaponInfoStat", statArgs, 3);
		}
	}
}

void CHUDSpammer::CmdFakeTransmission( IConsoleCmdArgs *pArgs )
{
	UpdateFakeTransmission(12.0f);
}

/*static*/ void CHUDSpammer::UpdateFakeTransmission(const float fDeltaTime)
{
	static float repeatTime = 11.546f;
	static float curTime = 0.0f;
	curTime += fDeltaTime;

	if (curTime >= repeatTime)
	{
		curTime = 0.0f;

		SHUDEvent radioEvent(eHUDEvent_OnRadioReceived);
		radioEvent.AddData(SHUDEventData((const void*)"GOULIO"));
		radioEvent.AddData(SHUDEventData(repeatTime));
		radioEvent.AddData(SHUDEventData(true));
		CHUDEventDispatcher::CallEvent(radioEvent);
	}
}

/*static*/ void CHUDSpammer::UpdateFakeCrosshairInfo(const float fDeltaTime)
{
	float timeCumulator_crosshair = m_timeCumulator_crosshair+fDeltaTime;
	if(timeCumulator_crosshair>2.0f)
	{
		timeCumulator_crosshair = 0.0f;

		// get a random actor
		const EntityId localPlayerId = g_pGame->GetIGameFramework()->GetClientActorId();
		IActorIteratorPtr pIter = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->CreateActorIterator();
		IActor *pActor = NULL;
		int numPlayersInGame = 1;
		while( (pActor = pIter->Next()) )
		{
			if( pActor->GetEntityId() != localPlayerId )
			{
				numPlayersInGame++;
			}
		}

		const int getPlayerNum = rand()%numPlayersInGame;

		EntityId playerIdToSpam = localPlayerId;
		pIter = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->CreateActorIterator();
		int curIdx = 1;
		while( (pActor = pIter->Next()) )
		{
			if( pActor->GetEntityId() != localPlayerId )
			{
				if(curIdx>=getPlayerNum)
				{
					playerIdToSpam = pActor->GetEntityId();
					break;
				}
			}
		}

		EGameRulesTargetType targetTyep = EGRTT_Hostile;
		EHUDEventHitType hitType = static_cast<EHUDEventHitType>(rand()%3);

		SHUDEventWrapper::HitTarget(targetTyep, hitType, playerIdToSpam);
	}
	m_timeCumulator_crosshair = timeCumulator_crosshair;
}


void CHUDSpammer::CMDTriggerXP( IConsoleCmdArgs *pArgs )
{
	int newScore = 10;
	SHUDEventWrapper::OnSkillKillMessage(EPP_AirDeath, newScore += 10);
	SHUDEventWrapper::OnSupportBonusXPMessage(EPP_AlienGunship, newScore += 10);
	SHUDEventWrapper::OnSkillKillMessage(EPP_Headshot, newScore += 10);
	SHUDEventWrapper::OnSkillKillMessage(EPP_MeleeTakedown, newScore += 10);
	SHUDEventWrapper::OnSkillKillMessage(EPP_BlindKill, newScore += 10);
	SHUDEventWrapper::OnSkillKillMessage(EPP_FirstBlood, newScore += 10);
	SHUDEventWrapper::OnSkillKillMessage(EPP_Rumbled, newScore += 10);
	SHUDEventWrapper::OnSkillKillMessage(EPP_KillJoy, newScore += 10);
	SHUDEventWrapper::OnSupportBonusXPMessage(EPP_SuitBoost, newScore += 10);
}

/*static*/ void CHUDSpammer::DebugNewPerkMessage(const EPerks inPerk)
{
	SHUDEvent perkHudEvent(eHUDEvent_DebugOnPerkIconChanged);
	perkHudEvent.ClearData();
	perkHudEvent.AddData(inPerk);
	CHUDEventDispatcher::CallEvent(perkHudEvent);
}

/*static*/ void CHUDSpammer::CMDTriggerPerks( IConsoleCmdArgs *pArgs )
{
	if( pArgs->GetArgCount()==2 )
	{
		SGameRulesScoreInfo si( EGRST_PlayerKill, 10 );

		const int perkSetToShow = (atoi(pArgs->GetArg(1)));

		switch(perkSetToShow)
		{
		case 1:
			DebugNewPerkMessage(ePerk_ArmorTransfer);                      
			DebugNewPerkMessage(ePerk_Mobility);			                    
			DebugNewPerkMessage(ePerk_WeaponPro);
			DebugNewPerkMessage(ePerk_SilentFeet);                                                
			DebugNewPerkMessage(ePerk_RapidFire);                 
			DebugNewPerkMessage(ePerk_ProximityAlarm);                   
			DebugNewPerkMessage(ePerk_Phantom);                          
			DebugNewPerkMessage(ePerk_EnhancedVisor);                    
			DebugNewPerkMessage(ePerk_Tracker);                          
			break;
		case 2:
			DebugNewPerkMessage(ePerk_ThreatAwareness);                   
			DebugNewPerkMessage(ePerk_CloakAwareness);                   
			DebugNewPerkMessage(ePerk_FragResistant);                    
			DebugNewPerkMessage(ePerk_Deflection);                       
			DebugNewPerkMessage(ePerk_Countermeasures);                  
			DebugNewPerkMessage(ePerk_BlindSpot);                      
			DebugNewPerkMessage(ePerk_PointFireEnhance);												
			DebugNewPerkMessage(ePerk_Regen);														
			DebugNewPerkMessage(ePerk_HeavyArms);												
			break;
		case 3:
			DebugNewPerkMessage(ePerk_DetonationDelay);									
			DebugNewPerkMessage(ePerk_ECM);															
			DebugNewPerkMessage(ePerk_ArmorEfficiency);									
			DebugNewPerkMessage(ePerk_TeamSuperRadar);                                    
			DebugNewPerkMessage(ePerk_TeamSuitBoost);                    
			DebugNewPerkMessage(ePerk_FatalityBonus);										
			DebugNewPerkMessage(ePerk_MicrowaveBeam);										
			DebugNewPerkMessage(ePerk_AlienGunship);											
			break;
		default:
			CryLogAlways("hud_fakePerks() unhandled parameter=%s; expecting an int parameter for the perks to send ie. 1,2,3", pArgs->GetArg(1));
			break;
		}
	}
	else
	{
		CryLogAlways("hud_fakePerks() expects a single int parameter for the perks to send ie. 1,2,3");
	}
}


void CHUDSpammer::CMDTriggerGameStateNotify( IConsoleCmdArgs *pArgs )
{
	SHUDEventWrapper::GameStateNotify( "TESTY MC TEST TEST BOING WADDLE AND PLOP", INVALID_AUDIOSIGNAL_ID );
}

#endif // ENABLE_HUD_EXTRA_DEBUG
