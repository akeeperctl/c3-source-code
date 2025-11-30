#include "StdAfx.h"
#include "FrontEnd/MenuDataServiceRecord.h"

#include "RemoteStats.h"
#include "GameParameters.h"
#include "ItemSharedParams.h"
#include "EquipmentLoadout.h"

#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"

#include "HUD/HUD.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDUtils.h"

#include "Network/FriendManager/GameFriendsMgr.h"

#include "Network/Lobby/GameLobby.h"


template <typename T>
void CMenuServiceRecord::AddStatsStrings ( T stat )
{
	SPersistantStatsStrings statsStrings;
	statsStrings.m_highestWins = true; 
	m_pPersistantStats->GetStatStrings(stat, &statsStrings); 
	m_fixedArrayStatsLocal.push_back(statsStrings); 
	if (m_showComparisonData) 
	{ 
		statsStrings.m_numericValue = m_remoteSessionsStats.GetStatStrings(stat, statsStrings.m_value); 
		m_fixedArrayStatsRemote.push_back(statsStrings); 
	}
}

template <typename T>
void CMenuServiceRecord::AddStatsStringsNonNumeric ( T stat, const char* title /*NULL*/ )
{
	SPersistantStatsStrings statsStrings;
	m_pPersistantStats->GetStatStrings(stat, &statsStrings); 

	if( title )
	{
		statsStrings.m_title = CHUDUtils::LocalizeString( title );
	}
	m_fixedArrayStatsLocal.push_back(statsStrings); 
	if (m_showComparisonData) 
	{ 
		m_remoteSessionsStats.GetStatStrings(stat, statsStrings.m_value); 
		m_fixedArrayStatsRemote.push_back(statsStrings); 
	}
}

template<typename T>
void CMenuServiceRecord::AddStatsStringsLowest (T stat)
{
	SPersistantStatsStrings statsStrings;
	statsStrings.m_highestWins = false; 
	m_pPersistantStats->GetStatStrings(stat, &statsStrings); 
	m_fixedArrayStatsLocal.push_back(statsStrings); 
	if (m_showComparisonData) 
	{ 
		statsStrings.m_numericValue = m_remoteSessionsStats.GetStatStrings(stat, statsStrings.m_value); 
		m_fixedArrayStatsRemote.push_back(statsStrings); 
	}
}

template<typename T>
void CMenuServiceRecord::AddStatsStringsUseString (T stat, const char * str)
{
	SPersistantStatsStrings statsStrings;
	statsStrings.m_highestWins = true; 
	m_pPersistantStats->GetStatStrings(stat, &statsStrings); 
	statsStrings.m_title = str; 
	m_fixedArrayStatsLocal.push_back(statsStrings); 
	if (m_showComparisonData) 
	{ 
		statsStrings.m_numericValue = m_remoteSessionsStats.GetStatStrings(stat, statsStrings.m_value); 
		m_fixedArrayStatsRemote.push_back(statsStrings); 
	}
}

template<typename T>
void CMenuServiceRecord::AddMapStatsStrings(T stat, const char * name, const char * paramString)
{
	SPersistantStatsStrings statsStrings;
	statsStrings.m_highestWins = true;
	m_pPersistantStats->GetStatStrings(name, stat, paramString, &statsStrings);
	m_fixedArrayStatsLocal.push_back(statsStrings);
	if (m_showComparisonData)
	{
		statsStrings.m_numericValue = m_remoteSessionsStats.GetStatStrings(name, stat, statsStrings.m_value);
		m_fixedArrayStatsRemote.push_back(statsStrings);
	}
}

template<typename T>
void CMenuServiceRecord::AddMapStatsStringsUseString(T stat, const char * name, const char * str)
{
	SPersistantStatsStrings statsStrings;
	statsStrings.m_highestWins = true;
	m_pPersistantStats->GetStatStrings(name, stat, "", &statsStrings);
	statsStrings.m_title = str;
	m_fixedArrayStatsLocal.push_back(statsStrings);
	if (m_showComparisonData)
	{
		statsStrings.m_numericValue = m_remoteSessionsStats.GetStatStrings(name, stat, statsStrings.m_value);
		m_fixedArrayStatsRemote.push_back(statsStrings);
	}
}

template<typename T>
void CMenuServiceRecord::AddMapStatsStringsNoParam(T stat, const char * name)
{
	SPersistantStatsStrings statsStrings;
	statsStrings.m_highestWins = true;
	m_pPersistantStats->GetStatStrings(name, stat, "", &statsStrings);
	m_fixedArrayStatsLocal.push_back(statsStrings);
	if (m_showComparisonData)
	{
		statsStrings.m_numericValue = m_remoteSessionsStats.GetStatStrings(name, stat, statsStrings.m_value);
		m_fixedArrayStatsRemote.push_back(statsStrings);
	}
}

template<typename T>
void CMenuServiceRecord::AddMapStatsStringsNoParamLowest( T stat, const char * name )
{
	SPersistantStatsStrings statsStrings;
	statsStrings.m_highestWins = false;
	m_pPersistantStats->GetStatStrings(name, stat, "", &statsStrings);
	m_fixedArrayStatsLocal.push_back(statsStrings);
	if (m_showComparisonData)
	{
		statsStrings.m_numericValue = m_remoteSessionsStats.GetStatStrings(name, stat, statsStrings.m_value);
		m_fixedArrayStatsRemote.push_back(statsStrings);
	}
}


//////////////////////////////////////////////////////////////////////////

CMenuServiceRecord::CMenuServiceRecord()
	: m_pFlashPlayer(NULL)
	, m_pRoot(NULL)
	, m_pItemList(NULL)
	, m_pItemListArray(NULL)
	, m_pPersistantStats(NULL)
	, m_showComparisonData(false)
	, m_pPadButtonsDisplay(NULL)
	, m_currentState(eSRSS_alone)
	, m_waitingRemoteStats(false)
	, m_currentWeaponIndex(0)
	, m_currentGameModeIndex(0)
	, m_currentPerkIndex(0)
	, m_hasFriends(false)
	, m_onlyCompare(false)
{
	memset(m_weaponItem3DModelIds, CMenuRender3DModelMgr::kAddedModelIndex_Invalid, sizeof(m_weaponItem3DModelIds));
}

CMenuServiceRecord::~CMenuServiceRecord()
{
}

void CMenuServiceRecord::Announce(IFlashPlayer* pPlayer)
{
	FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, m_pRoot);

	m_pFlashPlayer = pPlayer;

	FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("Anim"), m_pItemList);
	FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("m_itemList"), m_pItemListArray);

	m_pPadButtonsDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay();

	if (CMenuRender3DModelMgr *pModelMgr = CMenuRender3DModelMgr::GetInstance())
	{
		// Only inits once the model mgr has been created
		pPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("Load3DModelTextures"), SFlashVarValue("img://$BackBuffer"));
		pPlayer->Advance(0.f); // Advance to load the textures
		pPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("SetTexturePositions"));

		// Get 3d Model indexes
		CryFixedStringT<32> weaponItemSlotName;
		for (int i=0; i<MENU_SERVICE_RECORD_NUM_ITEMS; ++i)
		{
			weaponItemSlotName.Format("WeaponItem%d", i);
			pModelMgr->GetModelIndexFromName(weaponItemSlotName.c_str(), m_weaponItem3DModelIds[i]);
		}
	}

	m_pItemList->SetVisible(false);

	m_pPersistantStats = g_pGame->GetPersistantStats();

	m_onlyCompare = false;
#if USE_BLAZE
	if (CFlashFrontEnd * pFlashMenu = g_pGame->GetFlashMenu())
	{
		if (CMPMenuHub * pMPMenu = pFlashMenu->GetMPMenu())
		{
			if (pMPMenu->GetServiceRecordStartComparing())
			{
				m_onlyCompare = true;
				pMPMenu->SetServiceRecordStartComparing(false);

				const CDogtag::STagInfo & remotePlayerDogtag =  pMPMenu->GetPlayerProfileDogtag();
				SetRankAndIconHeader(remotePlayerDogtag.m_rank, remotePlayerDogtag.m_reincarnations, false);

				StartComparing(pMPMenu->GetPlayerProfileUserID(), pMPMenu->GetPlayerProfileDisplayName());
				pPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("OnlyCompare"));
			}
		}
	}
#endif

	UpdateDisplay();
}

void CMenuServiceRecord::UpdateWeaponItems()
{
	m_pItemListArray->ClearElements();

	CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance();

	const CPersistantStats::TMapParams *pWeaponParams = m_pPersistantStats->GetMapParamsExt( m_pPersistantStats->GetWeaponMapParamName() );
	const size_t weaponMapCount = pWeaponParams->size();
	for (size_t i = 0; i < weaponMapCount; i++)
	{
		const string& weaponName = pWeaponParams->at(i);

		const bool bMelee = (weaponName.compare("Melee")==0);
		if (!bMelee)
		{
			// Add the weapon
			IFlashVariableObject *pNewObject = NULL;
			if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
			{
				CryFixedStringT<32> displayName;
				if (const CItemSharedParams* pItemShared = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(weaponName.c_str(), false))
				{
					displayName = pItemShared->params.display_name.c_str();
				}
				else
				{
					// Fallback for melee name
					displayName.Format("@mp_e%s", weaponName.c_str());
				}

				bool bLocked = false;
				if (pPlayerProgression)
				{
					SPPHaveUnlockedQuery results;
					pPlayerProgression->HaveUnlocked(eUT_Weapon, weaponName.c_str(), results);

					if (results.exists && results.unlocked == false)
					{
						bLocked = true;
					}
				}

				pNewObject->SetMember("m_index", (int)i);
				pNewObject->SetMember("m_name", weaponName.c_str());
				pNewObject->SetMember("m_displayName", displayName.c_str());
				pNewObject->SetMember("m_bWeapon", SFlashVarValue(true));
				pNewObject->SetMember("m_bGamemode", SFlashVarValue(false));
				pNewObject->SetMember("m_bPerk", SFlashVarValue(false));
				pNewObject->SetMember("m_bUseIcon", bMelee);
				pNewObject->SetMember("m_bLocked", bLocked);

				m_pItemListArray->PushBack(pNewObject);
				SAFE_RELEASE( pNewObject );
			}
		}
	}

	m_pRoot->Invoke0("UpdateItemList");
}

void CMenuServiceRecord::UpdateSuitModulesItems()
{
	bool bUpdateVector = m_perks.empty();

	m_pItemListArray->ClearElements();

	CEquipmentLoadout * pLoadouts = g_pGame->GetEquipmentLoadout();
	if (pLoadouts)
	{
		CEquipmentLoadout::EEquipmentPackageGroup currentPackageGroup = pLoadouts->GetPackageGroup();
		uint8 currentGroupBit = BIT(currentPackageGroup);

		CEquipmentLoadout::TEquipmentItems allItems = pLoadouts->GetAllItems();

		const size_t numItems = allItems.size();
		int currentPerk = 0;
		for(size_t i=0; i<numItems; ++i)
		{
			const CEquipmentLoadout::SEquipmentItem& item = allItems[i];
			if (item.m_category == CEquipmentLoadout::eELC_PERK && ((item.m_allowedPackageGroups & currentGroupBit) != 0))
			{
				IFlashVariableObject *pNewObject = NULL;
				if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
				{
					pNewObject->SetMember("m_index", currentPerk);
					pNewObject->SetMember("m_name", item.m_name.c_str());
					pNewObject->SetMember("m_displayName", item.m_displayName.c_str());
					pNewObject->SetMember("m_bWeapon", SFlashVarValue(false));
					pNewObject->SetMember("m_bGamemode", SFlashVarValue(false));
					pNewObject->SetMember("m_bPerk", SFlashVarValue(true));
					pNewObject->SetMember("m_perkTier", 1);
					pNewObject->SetMember("m_bUseIcon", SFlashVarValue(false));
					pNewObject->SetMember("m_bLocked", SFlashVarValue(false));

					m_pItemListArray->PushBack(pNewObject);
					SAFE_RELEASE( pNewObject );

					if (bUpdateVector)
					{
						m_perks.push_back(string(item.m_name));
					}

					++currentPerk;
				}
			}
		}
	}

	m_pRoot->Invoke0("UpdateItemList");
}

void CMenuServiceRecord::UpdateGamemodeItems()
{
	m_pItemListArray->ClearElements();

	const CPersistantStats::TMapParams *pGameRulesParams = m_pPersistantStats->GetMapParamsExt("GameRules");
	const size_t gamerulesMapCount = pGameRulesParams->size();
	for (size_t i = 0; i < gamerulesMapCount; i++)
	{
		const string& gamerulesName = pGameRulesParams->at(i);

		if (gamerulesName.compare("SinglePlayer")==0)
			continue;

		// Add the gamemode
		IFlashVariableObject *pNewObject = NULL;
		if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
		{
			CryFixedStringT<32> displayName;
			displayName.Format("@ui_%s",gamerulesName.c_str());
			pNewObject->SetMember("m_index", (int)i);
			pNewObject->SetMember("m_name", gamerulesName.c_str());
			pNewObject->SetMember("m_displayName", displayName.c_str());
			pNewObject->SetMember("m_bWeapon", SFlashVarValue(false));
			pNewObject->SetMember("m_bGamemode", SFlashVarValue(true));
			pNewObject->SetMember("m_bPerk", SFlashVarValue(false));
			pNewObject->SetMember("m_bUseIcon", SFlashVarValue(false));
			pNewObject->SetMember("m_bLocked", SFlashVarValue(false));

			m_pItemListArray->PushBack(pNewObject);
			SAFE_RELEASE( pNewObject );
		}
	}

	m_pRoot->Invoke0("UpdateItemList");
}

void CMenuServiceRecord::UpdateDisplay()
{
	if (m_pPersistantStats)
	{
		SendPersistantStats();
	}

	const uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
	IPlatformOS::TUserName tUserName;
	IPlatformOS * pPlatformOS = gEnv->pSystem->GetPlatformOS();
	if (pPlatformOS->UserGetOnlineName(userIndex, tUserName) == false)
	{
		pPlatformOS->UserGetName(userIndex, tUserName);
	}

	IFlashVariableObject *pPlayerNameHeading = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Pane.PlayerNameRankLeft.Bars.PlayerName"), pPlayerNameHeading);
	pPlayerNameHeading->SetText(tUserName.c_str());
	FE_FLASHOBJ_SAFERELEASE(pPlayerNameHeading);

	int displayRank = 0, reincarnations = 0;
	if (CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance())
	{
		displayRank = pPlayerProgression->GetData(EPP_DisplayRank);
		reincarnations = pPlayerProgression->GetData(EPP_Reincarnate);
	}

	SetRankAndIconHeader(displayRank, reincarnations);

	if (m_pPadButtonsDisplay)
	{
		if (m_currentState == eSRSS_alone)
		{
			m_pPadButtonsDisplay->AddTemporaryButton("confirm", "", true);

			if (m_hasFriends)
			{
				m_pPadButtonsDisplay->AddTemporaryButton("x", "@menu_nav_caption_select_friend", true);
			}
		}
	}
}

void CMenuServiceRecord::SendGeneralTab()
{
	SPersistantStatsStrings statsStrings;

	SetupSendStatsGroup("@ui_menu_stats_group_general", eFSGT_Strings);

	AddHeadingString("@ui_menu_stats_combat");

	AddStatsStrings(EDIPS_Kills);
	AddStatsStringsLowest(EDIPS_Deaths);
	AddStatsStrings(EDFPS_KillDeathRatio);
	AddStatsStrings(EDFPS_LifeExpectancy);
	AddStatsStrings(EIPS_KillAssists);
	AddStatsStrings(EDIPS_HeadshotKills);
	AddStatsStrings(EIPS_SkillKills);
	AddStatsStrings(EIPS_WinningKill);
	AddMapStatsStrings(EMPS_WeaponKills, MELEE_WEAPON_NAME, "@mp_eMelee_lower");
	AddMapStatsStrings(EMPS_WeaponKills, POLE_WEAPON_NAME, "@mp_pole_melee");
	AddMapStatsStrings(EMPS_WeaponKills, POLE_WEAPON_NAME ENV_WEAPON_THROWN, "@mp_pole_throw");
	AddMapStatsStrings(EMPS_WeaponKills, PANEL_WEAPON_NAME, "@mp_panel_melee");
	AddMapStatsStrings(EMPS_WeaponKills, PANEL_WEAPON_NAME ENV_WEAPON_THROWN, "@mp_panel_throw");
	AddStatsStrings(EIPS_DogtagsCollected);
	AddStatsStrings(EDFPS_Accuracy);
	AddStatsStringsLowest(EIPS_Suicides);


	AddHeadingString("@ui_menu_stats_results");
	AddStatsStrings(EDIPS_GamesPlayed);
	AddStatsStrings(EDIPS_GamesWon);
	AddStatsStringsLowest(EDIPS_GamesLost);
	AddStatsStringsLowest(EDIPS_GamesDrawn);
	AddStatsStrings(EDFPS_WinLoseRatio);
	AddStatsStrings(EIPS_Overall);

	AddHeadingString("@ui_menu_stats_streaks");
	AddStatsStrings(ESIPS_Win);
	AddStatsStringsLowest(ESIPS_Lose);
	AddStatsStrings(ESIPS_Kills);
	AddStatsStringsLowest(ESIPS_Deaths);
	AddStatsStrings(ESIPS_HeadshotKillsPerLife);
	AddStatsStrings(ESIPS_KillsNoReloadWeapChange);

	AddHeadingString("@ui_menu_stats_extras");
	AddStatsStrings(ESIPS_TimeAlive);
	AddStatsStrings(EFPS_DistanceRan);
	AddStatsStrings(EFPS_DistanceSprint);
	AddStatsStrings(ESFPS_DistanceAir);
	AddStatsStrings(EFPS_DistanceSlid);
	AddStatsStrings(EFPS_EnergyUsed);
	AddStatsStrings(EDIPS_Reincarnation);
	AddStatsStringsNonNumeric(EDSPS_FavouriteSuitMode);
	AddStatsStringsNonNumeric(EDSMPS_FavouritePrimaryWeaponLocalized, "@ui_menu_stats_EDSMPS_FavouritePrimaryWeapon" );
	AddStatsStringsNonNumeric(EDSMPS_FavouriteGamemode);


	AddHeadingString("@ui_menu_stats_group_gamemode");
	AddStatsStrings(EFPS_CrashSiteHeldTime);
	AddStatsStrings(EIPS_AlienTicksExtracted);
	AddStatsStrings(EIPS_FlagCaptures);
	AddStatsStrings(EIPS_FlagCarrierKills);
	AddStatsStrings(EIPS_HunterKillsAsMarine);
	AddStatsStrings(EIPS_MarineKillsAsHunter);
	AddStatsStrings(EFPS_IntelCollectedTime);

	FinishGroup();
}

void CMenuServiceRecord::SendNanosuitTab()
{
	//SetupSendStatsGroup("@ui_menu_stats_group_nano", eFSGT_Strings);
	SetupSendStatsGroup("NANOSUIT", eFSGT_Strings);

	AddHeadingString("@ui_menu_stats_group_armour");
	AddStatsStrings(EIPS_SuitArmorTime);
	AddStatsStrings(EIPS_KillsSuitArmor);
	AddStatsStringsLowest(EIPS_DeathsSuitArmor);

	AddHeadingString("@ui_menu_stats_group_stealth");
	AddStatsStrings(EIPS_SuitStealthTime);
	AddStatsStrings(EIPS_KillsSuitStealth);
	AddStatsStringsLowest(EIPS_DeathsSuitStealth);

	AddHeadingString("@ui_menu_stats_group_power");
	AddStatsStrings(EIPS_SuitDefaultTime);
	AddStatsStrings(EIPS_KillsSuitDefault);
	AddStatsStringsLowest(EIPS_DeathsSuitDefault);

	FinishGroup();
}

void CMenuServiceRecord::SendSupportBonusesTab()
{
	//SetupSendStatsGroup("@ui_menu_stats_group_support", eFSGT_Strings);
	SetupSendStatsGroup("SUPPORT", eFSGT_Strings);

	AddHeadingString("@perk_TeamSuperRadar_name");
	AddStatsStringsUseString(EIPS_TeamRadar, "@ui_menu_stats_activations_radar");

	AddStatsStringsUseString(EIPS_SwarmerActivations, "@ui_menu_stats_activations_swarmer");
	AddMapStatsStrings(EMPS_WeaponKills, "@mp_weapon_kills_swarmername", "@mp_weapon_kills_swarmername"); // Can't use mp_eSwarmer since its all upper case and isn't consistent

	AddStatsStringsUseString(EIPS_MicrowaveBeam, "@ui_menu_stats_activations_microwave");
	AddStatsStringsUseString(EIPS_MicrowaveBeamKills, "@ui_menu_stats_kills_microwave");
	AddStatsStringsUseString(EDFPS_MicrowaveBeamEfficiency, "@ui_menu_stats_efficiency_microwave");

	AddStatsStringsUseString(EIPS_AlienGunship, "@ui_menu_stats_activations_gunship");
	AddStatsStringsUseString(EIPS_AlienGunshipKills, "@ui_menu_stats_kills_gunship");
	AddStatsStringsUseString(EDFPS_AlienGunshipEfficiency, "@ui_menu_stats_efficiency_gunship");

	AddStatsStringsUseString(EIPS_EMPBlastActivations, "@ui_menu_stats_activations_emp");

	AddStatsStringsUseString(EIPS_SuitBoost, "@ui_menu_stats_activations_maxsuit");
	AddStatsStringsUseString(EIPS_SuitBoostKills, "@ui_menu_stats_kills_maxsuit");

	FinishGroup();
}

void CMenuServiceRecord::SendVehiclesTab()
{
	//SetupSendStatsGroup("@ui_menu_stats_group_vehicles", eFSGT_Strings);
	SetupSendStatsGroup("VEHICLES", eFSGT_Strings);

	AddStatsStrings(EIPS_PingersKilled);
	AddStatsStringsUseString(EIPS_PingerKills, "@ui_menu_stats_EIPS_KillsAsPinger");
	AddStatsStrings(EIPS_MountedVTOLKills);
	AddStatsStrings(EIPS_VTOLsDestroyed);
	AddStatsStrings(EIPS_TimeInVTOLs);

	FinishGroup();
}

void CMenuServiceRecord::SendWeaponsTab()
{
	SPersistantStatsStrings statsStrings;

	CryFixedStringT<128> weaponName = m_pPersistantStats->GetMapParamAt( m_pPersistantStats->GetWeaponMapParamName(), m_currentWeaponIndex );

	SetupSendStatsGroup("@ui_menu_stats_group_weapon", eFSGT_Weapons);

	const bool nonLethal = (weaponName.compare("FlashBangGrenades")==0 || weaponName.compare("EMPGrenades")==0 || weaponName.compare("SmokeGrenades")==0 || weaponName.compare("EMPOverTimeGrenades")==0 );

	if( !nonLethal )
	{
		AddMapStatsStringsNoParam(EDFMPS_Accuracy, weaponName.c_str());
		AddMapStatsStringsNoParam(EMPS_WeaponKills, weaponName.c_str());
		AddMapStatsStringsNoParam(EDFMPS_WeaponKDRatio, weaponName.c_str());
		AddMapStatsStringsNoParam(EMPS_WeaponHeadshotKills, weaponName.c_str());
	}

	AddMapStatsStringsNoParam(EMPS_WeaponTime, weaponName.c_str());

	bool bLocked = false;
	SPPHaveUnlockedQuery results;
	if (CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance())
	{
		pPlayerProgression->HaveUnlocked(eUT_Weapon, weaponName.c_str(), results);

		if (results.exists && results.unlocked == false)
		{
			bLocked = true;
		}
	}
	m_pFlashPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("SetLockedMessage"), bLocked?results.unlockString.c_str():"");

	FinishGroup();
}

void CMenuServiceRecord::SendModulesTab()
{
	//SetupSendStatsGroup("@ui_menu_stats_group_gamemode", eFSGT_Gamemodes);
	SetupSendStatsGroup("MODULES", eFSGT_Suitmodes);

	if (!m_perks.empty())
	{
		const char * pName = m_perks.at(m_currentPerkIndex);
		AddMapStatsStringsNoParam(EMPS_PerkKills, pName);
		AddMapStatsStringsNoParam(EMPS_PerkDeaths, pName);
		AddMapStatsStringsNoParam(EDFMPS_PerkKDRatio, pName);
		AddMapStatsStringsNoParam(EMPS_PerkTime, pName);
		AddMapStatsStringsNoParam(EMPS_PerkXpGain, pName);
	}
	
	FinishGroup();
}

void CMenuServiceRecord::SendGameModesTab()
{
	CryFixedStringT<128> gameModeName = m_pPersistantStats->GetMapParamAt("GameRules", m_currentGameModeIndex);

	SetupSendStatsGroup("@ui_menu_stats_group_gamemode", eFSGT_Gamemodes);

	AddMapStatsStringsNoParam(EMPS_GamesWon, gameModeName.c_str());
	AddMapStatsStringsNoParamLowest(EMPS_GamesLost, gameModeName.c_str());
	AddMapStatsStringsNoParam(EMPS_GamemodesMVP, gameModeName.c_str());
	AddMapStatsStringsNoParam(EMPS_GamemodesHighscore, gameModeName.c_str());
	AddMapStatsStringsNoParam(EDIMPS_GamesPlayed, gameModeName.c_str());
	AddMapStatsStringsNoParam(EMPS_GamemodesTime, gameModeName.c_str());

	FinishGroup();
}

void CMenuServiceRecord::SendSkillKillsTab()
{
	SPersistantStatsStrings statsStrings;

	// Skill Kills -----------------------
	SetupSendStatsGroup("@ui_menu_leaderboard_heading_skillkills", eFSGT_Strings);

	AddHeadingString("@ui_menu_leaderboard_heading_skillkills");
	AddStatsStrings(EIPS_FirstBlood);
	AddMapStatsStringsUseString(EMPS_KillsByDamageType, "Stamp", "@ui_menu_stats_IncomingKills");
	AddStatsStrings(EIPS_KillJoyKills);
	AddStatsStrings(EIPS_BlindKills);
	AddStatsStrings(EIPS_RumbledKills);
	AddStatsStrings(EIPS_AirDeathKills);
	AddStatsStrings(EIPS_NearDeathExperienceKills);
	AddStatsStrings(EIPS_StealthKills);
	AddStatsStrings(EIPS_MeleeTakeDownKills);
	AddStatsStrings(EIPS_HeadShotKills);
	AddStatsStrings(EIPS_DoubleKills); 
	AddStatsStrings(EIPS_TripleKills); 
	AddStatsStrings(EIPS_QuadKills); 
	AddStatsStrings(EIPS_QuinKills);
	AddStatsStrings(EIPS_RecoveryKills);
	AddStatsStrings(EIPS_RetaliationKills);
	AddStatsStrings(EIPS_GotYourBackKills);
	AddStatsStrings(EIPS_PiercingKills);
	AddStatsStrings(EIPS_GuardianKills);
	AddStatsStrings(EIPS_BlindingKills);
	AddStatsStrings(EIPS_FlushedKills);
	AddStatsStrings(EIPS_DualWeaponKills);
	AddStatsStrings(EIPS_InterventionKills);
	AddStatsStrings(EIPS_KickedCarKills);
	AddStatsStrings(EIPS_PingerKills);
	AddStatsStrings(EDIPS_EnvironmentalWeaponKills);

	FinishGroup();
}

void CMenuServiceRecord::SendPersistantStats()
{
	SendGeneralTab();

	SendSkillKillsTab();

	SendSupportBonusesTab();

	SendNanosuitTab();

	SendVehiclesTab();

	SendWeaponsTab();

	SendGameModesTab();

	SendModulesTab();

	SendFriendsList();
}

void CMenuServiceRecord::FinishGroup()
{
	SendStatsGroup(true);

	if (m_showComparisonData)
	{
		SendStatsGroup(false);
	}

	m_pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("UpdateStatsGroupDone"));
}

void CMenuServiceRecord::SendStatsGroup(bool bLeftStats)
{
	TPersistantStatsStringsArray * pFixedArrayStats = NULL;
	CryFixedStringT<64> varName;
	if (bLeftStats)
	{
		varName = FRONTEND_SUBSCREEN_PATH_SET("m_allValuesLeft");
		pFixedArrayStats = &m_fixedArrayStatsLocal;
	}
	else
	{
		varName = FRONTEND_SUBSCREEN_PATH_SET("m_allValuesRight");
		pFixedArrayStats = &m_fixedArrayStatsRemote;
	}


	IFlashVariableObject * pEntriesArr = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, varName.c_str(), pEntriesArr);

	if (pEntriesArr)
	{
		pEntriesArr->ClearElements();

		int size = pFixedArrayStats->size();
		for (int i=0; i<size; ++i)
		{
			IFlashVariableObject *pNewObject = NULL;
			if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
			{
				pNewObject->SetMember("m_title", (*pFixedArrayStats)[i].m_title.c_str());
				pNewObject->SetMember("m_value", (*pFixedArrayStats)[i].m_value.c_str());
				pNewObject->SetMember("m_numericValue", (*pFixedArrayStats)[i].m_numericValue);
				pNewObject->SetMember("m_highestWins", (*pFixedArrayStats)[i].m_highestWins);

				pEntriesArr->PushBack(pNewObject);

				FE_FLASHOBJ_SAFERELEASE(pNewObject);
			}
		}
	}

	FE_FLASHOBJ_SAFERELEASE(pEntriesArr);
}




void CMenuServiceRecord::AddHeadingString(const char * name)
{
	SPersistantStatsStrings statsStrings;
	statsStrings.m_title = "_HEADING";
	statsStrings.m_value = name;
	m_fixedArrayStatsLocal.push_back(statsStrings);
	if (m_showComparisonData)
	{
		m_fixedArrayStatsRemote.push_back(statsStrings);
	}
}


void CMenuServiceRecord::SetupSendStatsGroup(const char *name, EFlashStatsGroupType groupType)
{
	m_fixedArrayStatsLocal.clear();
	m_fixedArrayStatsRemote.clear();
	SFlashVarValue pArgs[] = { name, groupType };
	m_pFlashPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("UpdateStatsGroup"), pArgs, ARRAY_COUNT(pArgs));
}

void CMenuServiceRecord::Close()
{
	m_currentState = eSRSS_alone;
	m_showComparisonData = false;
	if (m_waitingRemoteStats)
	{
#if USE_BLAZE
		CRemoteStats * pRemoteStats = m_pPersistantStats->GetRemoteStats();
		pRemoteStats->Cancel();
#endif
		m_waitingRemoteStats = false;
	}
	FE_FLASHOBJ_SAFERELEASE(m_pRoot);
	FE_FLASHOBJ_SAFERELEASE(m_pItemList);
	FE_FLASHOBJ_SAFERELEASE(m_pItemListArray);
}

void CMenuServiceRecord::SendFriendsList()
{
	m_hasFriends = false;

	IFlashVariableObject * pEntriesArr = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("m_friendsList"), pEntriesArr);
	
	if (pEntriesArr)
	{
		pEntriesArr->ClearElements();

		CGameFriendsMgr *pGameFriendsMgr    = g_pGame->GetGameFriendsMgr();
		if (pGameFriendsMgr)
		{
			ICryLobbyService *pOnlineService = gEnv->pLobby->GetLobbyService(eCLS_Online);
			ICrysis3Lobby *pC3Lobby = pOnlineService ? pOnlineService->GetCrysis3Lobby() : NULL;

			if (pC3Lobby)
			{
				const SGameFriendsList &friendsList = pGameFriendsMgr->GetFriendsList();
				const TFriendsList & friendsListVector = friendsList.m_friends;

				TFriendsList::const_iterator friendIter = friendsListVector.begin();
				TFriendsList::const_iterator friendEndIter = friendsListVector.end();

				while (friendIter != friendEndIter)
				{
					if (!friendIter->AreAnyFlagsSet(eGFDF_isLocal) && friendIter->IsFriend() && pC3Lobby->HasGameAccount(friendIter->m_userId))
					{
						IFlashVariableObject *pNewObject = NULL;
						if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
						{
							pNewObject->SetMember("m_name", friendIter->m_name.c_str());
							pNewObject->SetMember("m_id", friendIter->m_internalId);

							pEntriesArr->PushBack(pNewObject);

							m_hasFriends = true;

							FE_FLASHOBJ_SAFERELEASE(pNewObject);
						}
					}

					++friendIter;
				}
			}
		}

#ifndef _RELEASE
		if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_useTestData)
		{
			for (int i=0; i < 15; ++i)
			{
				string name;
				name.Format("TestFriend %d", i);
				IFlashVariableObject *pNewObject = NULL;
				if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
				{
					pNewObject->SetMember("m_name", name.c_str());
					pNewObject->SetMember("m_id", 0);

					pEntriesArr->PushBack(pNewObject);

					m_hasFriends = true;

					FE_FLASHOBJ_SAFERELEASE(pNewObject);
				}
			}
		}
#endif
	}

	FE_FLASHOBJ_SAFERELEASE(pEntriesArr);

	m_pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("InitFriendsList"));
}

bool CMenuServiceRecord::HandleCommand(const char* szCommand, const char* szArgs, void* pUserData)
{
	if (!strcmp(szCommand, "mp_selected_friend"))
	{
#if USE_BLAZE
		int internalID = atoi(szArgs);
		SelectFriend(internalID);
#else
		m_pFlashPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("changeState"), eSRSS_alone);
#endif
	}
	else if (!strcmp(szCommand, "change_state"))
	{
		int iState = atoi(szArgs);
		if ((iState >= eSRSS_minimumValue) && (iState <= eSRSS_maximumValue))
		{
			EServiceRecordSceenState newState = (EServiceRecordSceenState)iState;
			ChangeState(newState);
		}
	}
	else if (!strcmp(szCommand, "select_gamemode"))
	{
		const int gamemodeIndex = atoi(szArgs);
		m_currentGameModeIndex = gamemodeIndex;

		if (m_pPersistantStats)
		{
			SendGameModesTab();
		}
	}
	else if (!strcmp(szCommand, "select_weapon"))
	{
		const int weaponIndex = atoi(szArgs);
		m_currentWeaponIndex = weaponIndex;

		if (m_pPersistantStats)
		{
			SendWeaponsTab();
		}
	}
	else if (!strcmp(szCommand, "select_perk"))
	{
		const int perkIndex = atoi(szArgs);
		m_currentPerkIndex = perkIndex;

		if (m_pPersistantStats)
		{
			SendModulesTab();
		}
	}
	else if (stricmp(szCommand, "mp_update_weapon_item_model")==0)
	{
		// In the format "slotId|itemId"
		int slotId = 0;

		char parsedText[16];
		size_t sizeRead = cry_copyStringUntilFindChar(parsedText, szArgs, sizeof(parsedText), '|');
		if (sizeRead>0)
		{
			slotId = atoi(parsedText);
			const char *weaponName = szArgs+sizeRead;

			UpdateItemList3DModel(slotId, weaponName);
		}
		return true;
	}
	else if (!strcmp(szCommand, "change_group"))
	{
		EFlashStatsGroupType group = (EFlashStatsGroupType)atoi(szArgs);
		if (group == eFSGT_Gamemodes)
		{
			UpdateGamemodeItems();
			m_pItemList->SetVisible(true);
		}
		else if (group == eFSGT_Weapons)
		{
			UpdateWeaponItems();
			m_pItemList->SetVisible(true);
		}
		else if (group == eFSGT_Suitmodes)
		{
			UpdateSuitModulesItems();
			m_pItemList->SetVisible(true);
		}
		else
		{
			m_pItemList->SetVisible(false);
		}
	}
#if (defined(XENON) || defined(PS3))
	else if (stricmp(szCommand, "show_gamer_card")==0)
	{
		ICryLobbyUI *pLobbyUI = gEnv->pNetwork->GetLobby()->GetLobbyUI();
		if (pLobbyUI)
		{
			CGameFriendsMgr *pGameFriendsMgr    = g_pGame->GetGameFriendsMgr();
			if (pGameFriendsMgr)
			{
				TGameFriendId friendId = (TGameFriendId)atoi(szArgs);
				SGameFriendData * pFriendData = pGameFriendsMgr->GetFriendByInternalId(friendId);
				if (pFriendData)
				{
					uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
					ECryLobbyError error = pLobbyUI->ShowGamerCard(userIndex, pFriendData->m_userId, NULL, NULL, NULL);
				}
			}
		}
	}
#endif

	return false;
}

void CMenuServiceRecord::UpdateItemList3DModel(const int slotId, const char* weaponName)
{
	if (strcmp(weaponName, "Nanobow")==0)
	{
		weaponName = "NanoBowMP";
	}

	if (slotId >= 0 && slotId < MENU_SERVICE_RECORD_NUM_ITEMS)
	{
		if (m_weaponItem3DModelIds[slotId] != CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
		{
			if (CMenuRender3DModelMgr *pModelMgr = CMenuRender3DModelMgr::GetInstance())
			{
				const char* pModelPath = NULL;
				const char* pMaterialPath = NULL;

				CItemSharedParams * pItemSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(weaponName, false);
				if (pItemSharedParams)
				{
					if (const SGeometryDef* pGeomDef = pItemSharedParams->GetGeometryForSlot(eIGS_ThirdPerson))
					{
						pModelPath = pGeomDef->modelPath.c_str();
						pMaterialPath = pGeomDef->material.c_str();
					}
				}

				pModelMgr->UpdateModel(m_weaponItem3DModelIds[slotId], pModelPath, pMaterialPath, true);
			}
		}
	}
}

void CMenuServiceRecord::ChangeState(EServiceRecordSceenState newState)
{
	if (newState == eSRSS_alone)
	{
		if (m_pPadButtonsDisplay)
		{
			m_pPadButtonsDisplay->AddTemporaryButton("confirm", "", true);
			if (m_hasFriends)
			{
				m_pPadButtonsDisplay->AddTemporaryButton("x", "@menu_nav_caption_select_friend", true);
				m_pPadButtonsDisplay->AddTemporaryButton("y", "", true);
			}
		}

		if (m_currentState == eSRSS_comparing)
		{
			m_showComparisonData = false;
			UpdateDisplay();
		}
	}
	else if (newState == eSRSS_friendsList)
	{
		if (m_pPadButtonsDisplay)
		{
			m_pPadButtonsDisplay->AddTemporaryButton("x", "@menu_nav_caption_select_friend", true);
			m_pPadButtonsDisplay->AddTemporaryButton("confirm", "@menu_nav_caption_select", true);
#if (defined(XENON) || defined(PS3))
			m_pPadButtonsDisplay->AddTemporaryButton("y", GAMERCARD_STRING, true);
#endif
		}
	}
	else if (newState == eSRSS_spinner)
	{
		if (m_pPadButtonsDisplay)
		{
			m_pPadButtonsDisplay->AddTemporaryButton("x", "", true);
			m_pPadButtonsDisplay->AddTemporaryButton("confirm", "", true);
			m_pPadButtonsDisplay->AddTemporaryButton("y", "", true);
		}
	}
	else if (newState == eSRSS_comparing)
	{
		if (m_pPadButtonsDisplay)
		{
			if (m_onlyCompare)
			{
				m_pPadButtonsDisplay->AddTemporaryButton("x", "", true);
			}
			else
			{
				m_pPadButtonsDisplay->AddTemporaryButton("x", "@menu_nav_caption_stop_compare", true);
			}
			m_pPadButtonsDisplay->AddTemporaryButton("y", "", true);
		}
	}

	m_currentState = newState;
}

#if USE_BLAZE

void CMenuServiceRecord::FriendDataAvailable(CRemoteStats* pStats)
{
	m_showComparisonData = true;

	pStats->CopyStatsToSessionStats(&m_remoteSessionsStats);

	m_pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("compareStats"));

	UpdateDisplay();
}

void CMenuServiceRecord::FinishedDownloadingStats(bool success, CRemoteStats* pStats, void *arg)
{
	CMenuServiceRecord * pThis = (CMenuServiceRecord * )arg;
	if (pThis->m_waitingRemoteStats)
	{
		pThis->m_waitingRemoteStats = false;
		if (success)
		{
			pThis->FriendDataAvailable(pStats);
		}
		else
		{
			pThis->ErrorDownloadingStats();
		}
	}	
}

void CMenuServiceRecord::ErrorDownloadingStats()
{
	IFlashVariableObject * pSpinner = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Spinner.Searching"), pSpinner);
	pSpinner->SetVisible(false);
	FE_FLASHOBJ_SAFERELEASE(pSpinner);

	IFlashVariableObject * pErrorMsg = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Spinner.ErrorMsg"), pErrorMsg);
	pErrorMsg->SetVisible(true);
	FE_FLASHOBJ_SAFERELEASE(pErrorMsg);
}

void CMenuServiceRecord::StartComparing(const CryUserID & userId, const CryFixedStringT<CRYLOBBY_USER_NAME_LENGTH> & name)
{
	IFlashVariableObject * pPlayerNameHeading = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Pane.PlayerNameRankRight.Bars.PlayerName"), pPlayerNameHeading);

	pPlayerNameHeading->SetText(name.c_str());

	FE_FLASHOBJ_SAFERELEASE(pPlayerNameHeading);

	if (m_pPersistantStats)
	{
		CRemoteStats * pRemoteStats = m_pPersistantStats->GetRemoteStats();
		if (pRemoteStats)
		{
			if ((pRemoteStats->GetUserID() != userId) || (pRemoteStats->GetOnlineStatsState() != CRemoteStats::eSDS_Done))
			{
				if (m_waitingRemoteStats)
				{
					pRemoteStats->Cancel();
				}
				else
				{
					m_waitingRemoteStats = true;
				}

				pRemoteStats->LoadOnlineStats(userId, FinishedDownloadingStats, this, false);
				m_pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("showSpinner"));
			}
			else
			{
				FriendDataAvailable(pRemoteStats);
			}
		}
	}
}

void CMenuServiceRecord::SelectFriend(int internalID)
{
	CGameFriendsMgr *pGameFriendsMgr    = g_pGame->GetGameFriendsMgr();
	if (pGameFriendsMgr)
	{
		SGameFriendData * pFriendData = pGameFriendsMgr->GetFriendByInternalId(internalID);

		if (pFriendData)
		{
			IFlashVariableObject * pPlayerNameHeading = NULL;
			FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Pane.PlayerNameRankRight.Bars.PlayerName"), pPlayerNameHeading);

			pPlayerNameHeading->SetText(pFriendData->m_name.c_str());

			SetRankAndIconHeader(pFriendData->m_rank, pFriendData->m_reincarnations, false);

			FE_FLASHOBJ_SAFERELEASE(pPlayerNameHeading);

			if (m_pPersistantStats)
			{
				CRemoteStats * pRemoteStats = m_pPersistantStats->GetRemoteStats();
				if (pRemoteStats)
				{
					m_waitingRemoteStats = true;
					pRemoteStats->LoadOnlineStats(pFriendData->m_userId, FinishedDownloadingStats, this, false);
				}
			}
		}

		m_pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("showSpinner"));
	}
}

#endif

void CMenuServiceRecord::SetRankAndIconHeader(int displayRank, int reincarnations, bool bLeftSide)
{
	CryFixedStringT<128> path, rankTextPath, rankIconPath, rankIconLoaderPath;
	if (bLeftSide)
	{
		path = FRONTEND_SUBSCREEN_PATH_SET("Pane.PlayerNameRankLeft.RankCurrent.");
	}
	else
	{
		path = FRONTEND_SUBSCREEN_PATH_SET("Pane.PlayerNameRankRight.RankCurrent.");
	}

	rankTextPath = path + "Text_Level.Text";
	rankIconPath = path + "RankIcon";
	rankIconLoaderPath = rankIconPath + ".IconLoader";

	IFlashVariableObject * pRankHeader = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, rankTextPath.c_str(), pRankHeader);
	pRankHeader->SetText(string().Format("%d", displayRank));
	FE_FLASHOBJ_SAFERELEASE(pRankHeader);

	IFlashVariableObject * pRankIcon = NULL;
	IFlashVariableObject * pRankIconLoader = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, rankIconPath.c_str(), pRankIcon);
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, rankIconLoaderPath.c_str(), pRankIconLoader);
	pRankIcon->SetMember("m_rank", SFlashVarValue(displayRank));
	pRankIcon->SetMember("m_reincarnations", SFlashVarValue(reincarnations));
	pRankIconLoader->Invoke0("Update");
	FE_FLASHOBJ_SAFERELEASE(pRankIcon);
	FE_FLASHOBJ_SAFERELEASE(pRankIconLoader);
}









