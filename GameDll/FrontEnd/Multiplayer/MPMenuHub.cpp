/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2010.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Multiplayer UI Handling

-------------------------------------------------------------------------
History:
- 02/2010: Created by Ben Johnson

*************************************************************************/
#include "StdAfx.h"
#include "MPMenuHub.h"

#include "Flash/Flash.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/ProfileOptions.h"
#include "FrontEnd/PadButtonsDisplay.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/Multiplayer/ChallengeCardPopUp.h"
#include "FrontEnd/Menu3dModels/FrontEndModelCache.h"
#include "FrontEnd/Multiplayer/Squads/QuickSquadPopUp.h"
#include "Network/FriendManager/GameFriendsMgr.h"
#include "Network/Lobby/GameLobby.h"
#include "Network/Lobby/GameLobbyManager.h"
#include "Network/Lobby/GameBrowser.h"
#include "Network/Squad/SquadManager.h"
#include "IPlayerProfiles.h"
#include "ICryVoice.h"
#include "ICryLobby.h"
#include "ICryLobbyUI.h"

#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "HUD/ControllerButtons.h"
#include "HUD/HUDUtils.h"
#include "PersistantStats.h"
#include "PlayerProgression.h"
#include "GameCodeCoverage/GameCodeCoverageTracker.h"
#include "UILeaderboards.h"
#include "UIScoreboard.h"
#include "DogTagProgression.h"
#include "SkillAssessments.h"
#include "TypeInfo_impl.h"
#include "Utility/CryWatch.h"
#include "Utility/StringUtils.h"
#include "FrontEnd/Menu3dModels/MenuRender3DModelMgr.h"
#include "Challenges/ChallengeManager.h"

#include "GameRulesModules/GameRulesModulesManager.h"
#include "GameRulesModules/IGameRulesPlayerStatsModule.h"
#include "GameRulesModules/IGameRulesStateModule.h"
#include "GameRulesModules/IGameRulesTeamsModule.h"
#include "GameRulesModules/IGameRulesRoundsModule.h"
#include "GameRulesModules/IGameRulesSpawningModule.h"

#include "EquipmentLoadout.h"

#include "PlaylistManager.h"

#include "DLCManager.h"
#include "Player.h"
#include "RecordingSystem.h"
#include "FrontEnd/Multiplayer/PersistantStatsDebugScreen.h"
#include "Network/NYFeed/NYFeedMgr.h" 
#include "PatchPakManager.h"
#include "DebugUtility/GameConnectionTracker.h"
#include "FrontEnd/MenuDataPlaylists.h"
#include "FrontEnd/MenuDataMultiplayer.h"

#if defined(XENON) || defined(PS3)
 #define INVITES_PLATFORM 1
#else
 #define INVITES_PLATFORM 0
#endif

/*static */CMPMenuHub* CMPMenuHub::GetMPMenuHub()
{
	if (CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu())
	{
		return pFlashFrontEnd->GetMPMenu();
	}

	return NULL;
}

//------------------------------------------------------------------------
CMPMenuHub::CMPMenuHub() : m_pServerList(0), m_pLeaderboards(0), m_pScoreboard(0), m_pFlashUI(0)
{
	CryLog("CMPMenuHub::CMPMenuHub()");

	m_currentScreen = eFFES_unknown;
	m_preGameState = ePGS_Done;

	m_lobbyChangeMapName.clear();
#if defined(XENON) || defined(PS3)
	m_equipmentRenameTitle = L"";
#endif
	m_shouldShowDogtag = false;
	m_showingLocalDogtag = false;

	m_bHostMigrating = false;

	m_bShowHostMigrationFailWarningWhenCan = false;

	m_doDefferedHostMigrationInit = false;
	m_doDefferedHostMigrationFinish = false;

	m_bLoadingDialog = false;
	m_bUnlockedLoadoutItem = false;

	m_bMustRefreshChallenges = false;
	m_bShowingInviteFriendsButton = false;

	RegisterCommand( eMPFEC_set_lobby_type,					"mp_set_lobby_type"				);
	RegisterCommand( eMPFEC_mp_load_default,				"mp_load_default"					);

	//Serverlist
	RegisterCommand( eMPFEC_serverlist_updateScroll,			"mp_serverlist_updateScroll"	);
	RegisterCommand( eMPFEC_serverlist_refresh,						"mp_serverlist_refresh"				);
	RegisterCommand( eMPFEC_serverlist_cancel,						"mp_serverlist_cancel"				);
	RegisterCommand( eMPFEC_serverlist_join,							"mp_serverlist_join"					);
	RegisterCommand( eMPFEC_serverlist_spectate,					"mp_serverlist_spectate"			);
	RegisterCommand( eMPFEC_serverlist_sort,							"mp_serverlist_sort"					);
	RegisterCommand( eMPFEC_serverlist_filter,						"mp_serverlist_filter"				);
	RegisterCommand( eMPFEC_serverlist_filter_reset,			"mp_serverlist_filter_reset"	);
	RegisterCommand( eMPFEC_serverlist_set_display_type,	"mp_serverlist_set_display_type" );
	RegisterCommand( eMPFEC_serverlist_select,						"mp_serverlist_select"				);
	RegisterCommand( eMPFEC_serverlist_info,							"mp_serverlist_info"					);
	RegisterCommand( eMPFEC_serverlist_info_close,				"mp_serverlist_info_close"		);
	RegisterCommand( eMPFEC_serverlist_add_favourite,			"mp_serverlist_add_favourite"	);
	RegisterCommand( eMPFEC_serverlist_remove_favourite,	"mp_serverlist_remove_favourite" );

	//Leaderboards
	RegisterCommand( eMPFEC_leaderboard_move,							"mp_leaderboard_move"						);
	RegisterCommand( eMPFEC_leaderboard_change,						"mp_leaderboard_change"					);
	RegisterCommand( eMPFEC_leaderboard_set_size,					"mp_leaderboard_set_size"				);
	RegisterCommand( eMPFEC_leaderboard_move_to_user,			"mp_leaderboard_move_to_user"		);
	RegisterCommand( eMPFEC_leaderboard_move_to_top,			"mp_leaderboard_move_to_top"		);
	RegisterCommand( eMPFEC_leaderboard_toggle_friends,		"mp_leaderboard_toggle_friends"	);
	RegisterCommand( eMPFEC_leaderboard_gamercard,				"mp_leaderboard_gamercard"			);
	RegisterCommand( eMPFEC_leaderboard_highlighted_row,	"mp_leaderboard_highlighted_row");
#if FE_POPUPMENU_ENABLED
	RegisterCommand( eMPFEC_leaderboard_popup,						"mp_leaderboard_popup");
#endif
	
	//Scoreboard
	RegisterCommand( eMPFEC_scoreboard_pressed_player,		"mp_scoreboard_pressed_player"	);
	RegisterCommand( eMPFEC_scoreboard_selected_player,		"mp_scoreboard_selected_player"	);
	RegisterCommand( eMPFEC_scoreboard_gamercard,					"mp_scoreboard_gamercard"				);
	RegisterCommand( eMPFEC_scoreboard_mute,							"mp_scoreboard_mute"						);
	RegisterCommand( eMPFEC_scoreboard_kick,							"mp_scoreboard_kick"						);
	RegisterCommand( eMPFEC_scoreboard_automute_toggle,		"mp_scoreboard_automute_toggle"	);

	//Loadouts
	RegisterCommand( eMPFEC_equipment_popup_opened,						"mp_equipment_popup_opened"						);
	RegisterCommand( eMPFEC_equipment_popup_closed,						"mp_equipment_popup_closed"						);
	RegisterCommand( eMPFEC_equipment_heavy_arms_select,			"mp_equipment_heavy_arms_select"			);
	RegisterCommand( eMPFEC_equipment_clear_category_new,			"mp_equipment_clear_category_new"			);
	RegisterCommand( eMPFEC_equipment_clear_item_new,					"mp_equipment_clear_item_new"					);
	RegisterCommand( eMPFEC_equipment_highlighted_pack,				"mp_equipment_highlighted_pack"				);
	RegisterCommand( eMPFEC_equipment_unlock_pack,						"mp_equipment_unlock_pack"						);
	RegisterCommand( eMPFEC_equipment_highlighted_list_item,	"mp_equipment_highlighted_list_item"	);
	RegisterCommand( eMPFEC_equipment_highlighted_item,				"mp_equipment_highlighted_item"				);
	RegisterCommand( eMPFEC_equipment_unlock_item,						"mp_equipment_unlock_item"						);
	RegisterCommand( eMPFEC_equipment_rename_pack,						"mp_equipment_rename_pack"						);
	RegisterCommand( eMPFEC_equipment_set_pack_default,				"mp_equipment_set_pack_default"				);
	RegisterCommand( eMPFEC_equipment_set_pack,								"mp_equipment_set_pack"								);
	RegisterCommand( eMPFEC_equipment_set_customize_category,	"mp_equipment_set_customize_category"	);
	RegisterCommand( eMPFEC_equipment_set_customize_Nth,			"mp_equipment_set_customize_nth"			);
	RegisterCommand( eMPFEC_equipment_save_customize,					"mp_equipment_save_customize"					);
	RegisterCommand( eMPFEC_equipment_save_customize_attachments,	"mp_equipment_save_customize_attachments"	);
	RegisterCommand( eMPFEC_equipment_customize_accept,				"mp_equipment_cutsomize_accept"				);
	RegisterCommand( eMPFEC_equipment_get_attachments,				"mp_equipment_get_attachments"				);
	RegisterCommand( eMPFEC_equipment_customise,							"mp_equipment_customize"							);

	//Dogtags
	RegisterCommand( eMPFEC_dogtag_menu_dogtag_loaded,	"mp_dogtag_menu_dogtag_loaded"	);
	//Dogtags selection
	RegisterCommand( eMPFEC_dogtag_highlighted,					"mp_dogtag_highlighted"					);
	RegisterCommand( eMPFEC_dogtag_selected,						"mp_dogtag_selected"						);
	RegisterCommand( eMPFEC_dogtag_special_toggle,			"mp_dogtag_special_toggle"			);

	//Lobby
	RegisterCommand( eMPFEC_lobby_vote,									"mp_lobby_vote"								);
	RegisterCommand( eMPFEC_lobby_unselected_playerlist,		"mp_lobby_unselected_playerlist"	);
	RegisterCommand( eMPFEC_lobby_selected_player,			"mp_lobby_selected_player"		);
	RegisterCommand( eMPFEC_lobby_pressed_player,				"mp_lobby_pressed_player"			);
	RegisterCommand( eMPFEC_lobby_gamercard,						"mp_lobby_gamercard"					);
	RegisterCommand( eMPFEC_lobby_mute,									"mp_lobby_mute"								);
	RegisterCommand( eMPFEC_lobby_automute_toggle,			"mp_lobby_automute_toggle"		);
	RegisterCommand( eMPFEC_lobby_invite,								"mp_lobby_invite"							);
	RegisterCommand( eMPFEC_lobby_private_game,					"mp_lobby_private_game"				);
	RegisterCommand( eMPFEC_find_game,									"find_game"										);
	RegisterCommand( eMPFEC_lobby_changemap,						"mp_lobby_changemap"					);
	RegisterCommand( eMPFEC_lobby_changegamemode,				"mp_lobby_changegamemode"			);
	RegisterCommand( eMPFEC_lobby_changevariant,				"mp_lobby_changevariant"			);
	RegisterCommand( eMPFEC_lobby_startgame,						"mp_lobby_startgame"					);
	RegisterCommand( eMPFEC_lobby_gamemode_option,			"mp_lobby_gamemode_option"		);
	RegisterCommand( eMPFEC_lobby_chat_message,					"mp_lobby_chat_message"				);
	RegisterCommand( eMPFEC_lobby_cycle_map,						"mp_lobby_map_cycle"					);
	RegisterCommand( eMPFEC_lobby_kick,									"mp_lobby_kick"								);
	RegisterCommand( eMPFEC_lobby_add_friend,						"mp_lobby_add_friend"					);
	RegisterCommand( eMPFEC_lobby_toggle_spectators,		"mp_lobby_toggle_spectators"	);

	RegisterCommand( eMPFEC_squadlist_invite,						"mp_squadlist_invite"						);
	RegisterCommand( eMPFEC_invite,											"mp_invite"											);
	RegisterCommand( eMPFEC_online_show_party_games,		"mp_online_show_party_games"		);
	RegisterCommand( eMPFEC_challenge_popup_open,				"mp_challenge_popup_open"				);

	// Misc
	RegisterCommand(eMPFEC_mp_load_epd,									"mp_load_epd"										);
	RegisterCommand(eMPFEC_mp_reincarnate,							"reincarnate"										);

	RegisterCommand(eMPFEC_mp_highlight_map,						"mp_highlight_map"							);
	
	RegisterCommand(eMPFEC_mp_set_team,									"mp_set_team"										);
	RegisterCommand(eMPFEC_mp_switch_team,							"mp_switch_team"								);
	
	RegisterCommand(eMPFEC_mp_download_dlc,							"mp_download_dlc"								);
	RegisterCommand(eMPFEC_mp_presale,									"mp_presale"										);

	RegisterCommand(eMPFEC_endgame_start,								"endgame_start"									);
	RegisterCommand(eMPFEC_endgame_progress,						"endgame_progress"							);
	RegisterCommand(eMPFEC_endgame_stop,								"endgame_stop"									);
	RegisterCommand(eMPFEC_endgame_level,								"endgame_level"									);
	
	RegisterCommand(eMPFEC_mp_gamelobby_open_buttons,		"mp_gamelobby_open_buttons"			);
	RegisterCommand(eMPFEC_mp_gamelobby_close_buttons,	"mp_gamelobby_close_buttons"		);
	RegisterCommand(eMPFEC_mp_level_list_open,					"mp_level_list_open"						);
	RegisterCommand(eMPFEC_mp_level_list_close,					"mp_level_list_close"						);
	RegisterCommand(eMPFEC_mp_gamemode_list_open,				"mp_gamemode_list_open"					);
	RegisterCommand(eMPFEC_mp_gamemode_list_close,			"mp_gamemode_list_close"				);
	RegisterCommand(eMPFEC_mp_variant_list_open,				"mp_variant_list_open"					);
	RegisterCommand(eMPFEC_mp_variant_list_close,				"mp_variant_list_close"					);

	RegisterCommand(eMPFEC_continue_next_screen,				"continue_next_screen"					);

	RegisterCommand(eMPFEC_mp_switchuser,									"mp_switchuser"								);
	RegisterCommand(eMPFEC_mp_gotomycrysis,								"mp_gotomycrysis"							);
	RegisterCommand(eMPFEC_mp_mysignup,										"mp_mysignup"									);
	RegisterCommand(eMPFEC_mp_enter_spectator,						"mp_enter_spectator"					);
	RegisterCommand(eMPFEC_mp_leave_spectator,						"mp_leave_spectator"					);

	RegisterCommand(eMPFEC_unlock_sound,									"mp_unlock_sound"							);

	RegisterCommand(eMPFEC_goto_player_profile,									"player_profile"							);
	RegisterCommand(eMPFEC_goto_player_profile_local_player,		"goto_player_profile_local_player");
	RegisterCommand(eMPFEC_goto_service_record_compare,					"goto_service_record_compare");

	RegisterCommand(eMPFEC_mp_quickmatch_start,						"mp_quickmatch_start"					);

	RegisterCommand(eMPFEC_pii_accept_tooltip,						"pii_accept_tooltip");
	RegisterCommand(eMPFEC_pii_decline_tooltip,						"pii_decline_tooltip");
	RegisterCommand(eMPFEC_pii_no_tooltip,						"pii_no_tooltip");

	m_onLoadingComplete = eMPMOLC_uninitialised;
	m_connectionFailed = false;

	m_showStrictNatWarning = true;

	m_hasSetBetweenRoundsEquipment = false;

	m_pScoreboard = new CUIScoreboard();

#if USE_SERVER_IMAGE_CACHE
	m_pServerImageCache = new CServerImageCache();
#endif

	m_cachedMPLoadingInfo.m_currentSessionName = "";
	m_cachedMPLoadingInfo.m_playerNameString = "";
	m_cachedMPLoadingInfo.m_motd[0] = '\0';
	m_cachedMPLoadingInfo.m_url[0] = '\0';

	m_cachedCycleDir = 0;

	if (CSquadManager *pSquadManger = g_pGame->GetSquadManager())
	{
		pSquadManger->RegisterSquadEventListener(this);
	}

	if (CGameLobby *pLobby = g_pGame->GetGameLobby())
	{
		pLobby->RegisterGameLobbyEventListener(this);
	}

	m_bFriendsPopUpProfileTriggered = false;
	m_localPlayerProfile = true;
	m_bServiceRecordStartComparing = false;

}

//------------------------------------------------------------------------
CMPMenuHub::~CMPMenuHub()
{
	CryLog("CMPMenuHub::~CMPMenuHub()");
	if (CSquadManager *pSquadManger = g_pGame->GetSquadManager())
	{
		pSquadManger->UnregisterSquadEventListener(this);
	}

	if (CGameLobby *pLobby = g_pGame->GetGameLobby())
	{
		pLobby->UnregisterGameLobbyEventListener(this);
	}

	UnregisterForHUDEvents();

	if (CWarningsManager *pWarnings = g_pGame->GetWarnings())
	{
		pWarnings->CancelCallbacks(this);
	}

	SAFE_DELETE(m_pServerList);
	SAFE_DELETE(m_pLeaderboards);
	SAFE_DELETE(m_pScoreboard);
#if USE_SERVER_IMAGE_CACHE
	SAFE_DELETE(m_pServerImageCache);
#endif
}

//------------------------------------------------------------------------
void CMPMenuHub::SetFlashPlayer(IFlashPlayer *player)
{
	m_dogTagFlash.Clear(true);

	m_pFlashUI = player;
}

//------------------------------------------------------------------------
void CMPMenuHub::RegisterCommand(EMPMenuCommand command, const char *name)
{
	m_commands.insert(TMPCommandMap::value_type(CryStringUtils::CalculateHash(name), command));
}

//------------------------------------------------------------------------
const CMPMenuHub::EMPMenuCommand CMPMenuHub::GetCommand(const char *name) const
{
	char command[64];
	cry_copyStringUntilFindChar(command, name, sizeof(command), '|');

	uint32 hash = CryStringUtils::CalculateHash(command);
	TMPCommandMap::const_iterator it = m_commands.find(hash);
	if (it != m_commands.end())
		return it->second;
	else
		return eMPFEC_none;
}

void CMPMenuHub::InitIngameMenu()
{
	InitMenuShared();
}

void CMPMenuHub::DestroyIngameMenu()
{
	// DestroyMenuShared();  // this function's now empty, so it's been removed

	if (m_bHostMigrating)
	{
		FinishHostMigration();
	}
	m_dogTagFlash.Clear(true);
	m_shouldShowDogtag = false;
}

void CMPMenuHub::InitFrontEndMenu()
{
#if FRONTEND_ENABLE_EXTRA_DEBUG
	FE_LOG("InitFrontEndMenu()");
	INDENT_LOG_DURING_SCOPE();
#endif

	CRY_ASSERT(!m_pServerList);
	m_pServerList = new CUIServerList();

#if LEADERBOARD_PLATFORM
	m_pLeaderboards = new CUILeaderboards();
#endif

	m_preGameState = ePGS_Done;

	CFrontEndModelCache::UpdateNeed3dFrontEndAssets();

	// we need to start precaching the mp lobby's audio here ready to be used once back in the frontend
	CAudioSignalPlayer::JustPlay("Multiplayer_Cache_Music_Lobby");

	if (m_pFlashUI)
	{
		// Only load dogtag on frontend - not ingame
		if (g_pGame->GetHUD()->GetCVars()->menu_dogtagsMenuEnable!=0)
		{
			IFlashVariableObject* pDogTagFlashRoot = NULL;
			FE_FLASHVAROBJ_REG(m_pFlashUI, "_root.Root.DogTagLoader", pDogTagFlashRoot);
			pDogTagFlashRoot->Invoke1("loadMovie", SFlashVarValue("cw2_dog_tags.gfx"));
			FE_FLASHOBJ_SAFERELEASE(pDogTagFlashRoot);
		}

		IFlashVariableObject*  pDogTagCallback = NULL;
		IFlashVariableObject*  pFlashRoot = NULL;
		m_pFlashUI->GetVariable("_root.DogtagLoadedCallback", pDogTagCallback);
		m_pFlashUI->GetVariable("_root.Root", pFlashRoot);
		if (pFlashRoot && pDogTagCallback)
		{
			pFlashRoot->SetMember("DogtagLoadedCallback", pDogTagCallback);
		}

		if (pDogTagCallback)
		{
			pDogTagCallback->Release();
		}

		if (pFlashRoot)
		{
			pFlashRoot->Release();
		}
	}

	InitMenuShared();

	// Subscribe to feed update notifications
	if (CNYFeedMgr *pNYFeed = g_pGame->GetNYFeedMgr())
	{
		pNYFeed->Subscribe(true); 
	}
}

void CMPMenuHub::InitMenuShared() // Init shared by ingame and frontend
{
	RegisterForHUDEvents();
}

void CMPMenuHub::DestroyFrontEndMenu()
{
	//DestroyMenuShared();  // this function's now empty, so it's been removed
	UnregisterForHUDEvents();

	SAFE_DELETE(m_pServerList);
	SAFE_DELETE(m_pLeaderboards);  

	m_dogTagFlash.Clear(true);
	m_shouldShowDogtag = false;

	// Unsubscribe to feed update notifications
	if (CNYFeedMgr *pNYFeed = g_pGame->GetNYFeedMgr())
	{
		pNYFeed->Subscribe(false); 
	}
}

//------------------------------------------------------------------------
bool CMPMenuHub::HandleScreenBack(const EFlashFrontEndScreens currentScreen)
{
	switch(currentScreen)
	{
	case eFFES_game_lobby:
		{
			bool isValidSquadLeader=false;

			CSquadManager *pSquadManager = g_pGame->GetSquadManager();
			if (pSquadManager)
			{
				if (pSquadManager->InCharge() && pSquadManager->HaveSquadMates())
				{
					isValidSquadLeader=true;
				}
			}

			g_pGame->GetWarnings()->AddWarning(isValidSquadLeader ? "LeaveGameLobbySquadLeader" : "LeaveGameLobby", this);

			return false;
			break;
		}
	case eFFES_play_online:
		{
			CSquadManager* pSquadManager = g_pGame->GetSquadManager();
			if (pSquadManager != NULL && pSquadManager->InSquad() && pSquadManager->HaveSquadMates())
			{
				g_pGame->GetWarnings()->AddWarning("LeaveOnlineSquad", this);
				return false;
			}
			else if (g_pGameCVars->g_multiplayerModeOnly==0)
			{
				g_pGame->GetWarnings()->AddWarning("LeaveMultiplayer", this);
				return false;
			}
			else
			{
				g_pGame->GetFlashMenu()->Execute(CFlashFrontEnd::eFECMD_gotoPageClearStack, "splashscreen");
				return false;
			}
		}
		break;
	case eFFES_play_lan:
		{
			if (g_pGameCVars->g_multiplayerModeOnly==0)
			{
				g_pGame->GetWarnings()->AddWarning("LeaveMultiplayer", this);
				return false;
			}
			else
			{
				g_pGame->GetFlashMenu()->Execute(CFlashFrontEnd::eFECMD_gotoPageClearStack, "splashscreen");
				return false;
			}
		}
		break;
	case eFFES_choose_team:
		{
			if (m_preGameState == ePGS_PickingTeam)
			{
				return false;
			}
		}
		break;
	case eFFES_equipment_selectOLD:
	case eFFES_equipment_select:
		{
			if (!ShouldShowBackOnEquipmentScreen())
			{
				return false;
			}

			if (m_preGameState == ePGS_Done)
			{
				CFlashFrontEnd *flashMenu = g_pGame->GetFlashMenu();
				if (flashMenu != NULL && flashMenu->IsGameActive())
				{
					if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
					{
						bool close = pEquipmentLoadout->LoadoutMenuClosed();
						if (close)
						{
							flashMenu->Schedule(eSchedule_Clear);
							return false;
						}
					}
				}
			}
			else if (m_preGameState == ePGS_SentLoadout)
			{
				CFlashFrontEnd *flashMenu = g_pGame->GetFlashMenu();
				if (flashMenu)
				{
					flashMenu->Schedule(eSchedule_Clear);
					m_preGameState = ePGS_Done;
				}
			}
		}
		break;
	case eFFES_endgame_breakdown:
		{
			if (m_pScoreboard && m_pScoreboard->ShowGameLobbyEndGame())
			{
				return false; // Don't allow back on endmatch stats screen - force through to the lobby
			}
		}
		break;
	case eFFES_main:
		{
			if (gEnv->bMultiplayer && g_pGame->GetFlashMenu()->IsMenuActive(CFlashFrontEnd::eFlM_Menu)) // mp loader, so block back
			{
				return false;
			}
		}
		break;
	case eFFES_options:
		{
			CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
			const bool hasPendingChanges = g_pGame->GetProfileOptions()->HasPendingOptionValues() || pFlashFrontEnd->GetKeyBindings()->HasChangedActions();
			if(hasPendingChanges)
			{
				g_pGame->GetWarnings()->AddWarning("PendingApply", this);
				return false;
			}
		}
		break;
	case eFFES_map:
		{
			return false;
		}
		break;
	case eFFES_scoreboard:
		{
			// If the scoreboard is open, and it's post match, don't allow pressing back to close it.
			CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
			if (pFlashFrontEnd && pFlashFrontEnd->IsMenuActive(CFlashFrontEnd::eFlM_Scoreboard))
			{
				CGameRules *pGameRules = g_pGame->GetGameRules();
				IGameRulesStateModule *pStateModule = pGameRules ? pGameRules->GetStateModule() : NULL;
				if (pStateModule && pStateModule->GetGameState() == IGameRulesStateModule::EGRS_PostGame)
				{
					return false;
				}
			}
		}
	}

	return true;
}

//------------------------------------------------------------------------
bool CMPMenuHub::ShouldShowBackOnEquipmentScreen() const
{
	if (m_preGameState == ePGS_ShowingEquipmentScreen)
	{
		return false;
	}
	else if(CGameRules * pGameRules = g_pGame->GetGameRules())
	{
		if (IGameRulesRoundsModule *pRoundsModule = pGameRules->GetRoundsModule())
		{
			return (!pRoundsModule->IsRestarting());
		}
	}

	return true;
}

//------------------------------------------------------------------------
void CMPMenuHub::EnterScreen(const CFlashFrontEnd::EFlashMenus menu, const EFlashFrontEndScreens screen, bool goingForward)
{
	m_currentScreen = screen;

	switch(screen)
	{
	case eFFES_main:
		{
			if (menu==CFlashFrontEnd::eFlM_IngameMenu)
			{
				SetupInviteButton();
			}
		}
		break;
	case eFFES_choose_rank:
	case eFFES_choose_gametype:	// deliberate fall through
		{
			IFlashVariableObject *pPlaylistStatus = NULL, *pPlaylistStatusText = NULL;
			FE_FLASHVAROBJ_REG(m_pFlashUI, FRONTEND_SUBSCREEN_PATH_SET("PlaylistStatus"), pPlaylistStatus);
			pPlaylistStatus->SetVisible(false);
			FE_FLASHOBJ_SAFERELEASE(pPlaylistStatus);

			if (CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu())
			{
				pFlashMenu->RefreshHighlight();
			}

			break;
		}
	case eFFES_choose_playlist:
	case eFFES_choose_variant: // deliberate fall though
		{	
			IFlashVariableObject *pPlaylistStatus = NULL, *pPlaylistStatusText = NULL;
			FE_FLASHVAROBJ_REG(m_pFlashUI, FRONTEND_SUBSCREEN_PATH_SET("PlaylistStatus"), pPlaylistStatus);
			FE_FLASHVAROBJ_REG(m_pFlashUI, FRONTEND_SUBSCREEN_PATH_SET("PlaylistStatus.Status.Text"), pPlaylistStatusText);
			CPatchPakManager *pPatchManager = g_pGame->GetPatchPakManager();
			if ( pPatchManager && (!pPatchManager->HasPatchingSucceeded() || pPatchManager->AreUpdatedPermissionsAvailable()) )
			{
				pPlaylistStatus->SetVisible(true);
				pPlaylistStatusText->SetText("@ui_menu_playlist_rssfailed");
			}
			else
			{
				pPlaylistStatus->SetVisible(false);
			}
			FE_FLASHOBJ_SAFERELEASE(pPlaylistStatusText);
			FE_FLASHOBJ_SAFERELEASE(pPlaylistStatus);

			if (CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu())
			{
				pFlashMenu->RefreshHighlight();
			}
		}
		break;
	case eFFES_play_online:
		{
			if (CPlaylistManager* pPlaylistManager=g_pGame->GetPlaylistManager())
			{
				pPlaylistManager->ClearCurrentPlaylist();
			}

			UpdateOnlineScreen(screen);

			if (m_pLeaderboards)
			{
				m_pLeaderboards->RequestStatsLeaderboard();
			}

			CSquadManager *pSquadManager = g_pGame->GetSquadManager();
			bool isSquadLeader = pSquadManager ? pSquadManager->InCharge() : true;

			// really, we should queue these
			if(m_showStrictNatWarning)
			{
				// if we're not the squad leader, then we shouldn't show this
				// as it will not end well, clients can potentially be dragged through
				// the menus to get into game, showing all manner of dialog boxes in the process
				if(isSquadLeader)
				{
					CGameBrowser *pGameBrowser = g_pGame->GetGameBrowser();
					if(pGameBrowser != NULL && pGameBrowser->GetNatType() == eNT_Strict)
					{
						g_pGame->GetWarnings()->AddWarning("StrictNAT", NULL);
					}
				}

				m_showStrictNatWarning = false;
			}

			g_pGame->GetDLCManager()->ProcessDelayedWarnings();

			// needs to be done before the rich presence
			CGameLobby *pGameLobby = g_pGame->GetGameLobby();
			if(pGameLobby)
			{
				pGameLobby->SetPrivateGame(false);
			}

			// if quitting back to the main menu, we need to set
			// the rich presence back to frontend, unfortunately, 
			// we don't go back to eFFES_main anymore, so we need 
			// to set it here
			g_pGame->SetRichPresence(CGame::eRPS_frontend);
		}
		break;
	case eFFES_play_lan:
		{
			if (CPlaylistManager* pPlaylistManager=g_pGame->GetPlaylistManager())
			{
				pPlaylistManager->ClearCurrentPlaylist();
			}

			UpdateOnlineScreen(screen);
		}
		break;
	case eFFES_leaderboards:
		{
			if (m_pLeaderboards)
			{
				m_pLeaderboards->EnterLeaderboard(goingForward);
			}
		}
		break;
	case eFFES_lobby_browser:
		{
			if (CPlaylistManager* pPlaylistManager=g_pGame->GetPlaylistManager())
			{
				pPlaylistManager->ClearCurrentPlaylist();
			}

			if (m_pServerList)
			{
				m_pServerList->EnterScreen(m_pFlashUI);
			}

			OnGameSessionAction();
		}
		break;
	case eFFES_create_game:
		{
			OnGameSessionAction();

		}
		break;
	case eFFES_choose_team:
		{
			if (m_preGameState == ePGS_PickingTeam)
			{
				if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
				{
					pPadButtonDisplay->AddTemporaryButton("back","", true);
				}
			}
		}
		break;
	case eFFES_equipment_select:
		{
			bool  isPreRound = false;
			if (m_preGameState == ePGS_ShowingEquipmentScreen)
			{
				isPreRound = true;
			}
			else
			{
				if (CPlayer* pPlayer=static_cast<CPlayer*>(gEnv->pGame->GetIGameFramework()->GetClientActor()))
				{
					if (pPlayer->GetSpectatorState() == CActor::eASS_ForcedEquipmentChange)
					{
						isPreRound = true;
						if(CGameRules* pGameRules = g_pGame->GetGameRules())
						{
							if(IGameRulesSpawningModule* pSpawning = pGameRules->GetSpawningModule())
							{
								pSpawning->OnNewRoundEquipmentScreenShown();
							}
						}
					}
				}
			}

			if (isPreRound)  // ie. the equipment screen is either the one at the very beginning of a game or the one between rounds in a round-based game
			{
				// hide back button, because there's nowhere to go back to
				if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
				{
					pPadButtonDisplay->AddTemporaryButton("back","", true);
				}

				// set appropriate sound mood for equipment screen and spawn countdown
				if (CPlayer* pPlayer=static_cast<CPlayer*>(gEnv->pGame->GetIGameFramework()->GetClientActor()))
				{
					pPlayer->SetClientSoundmood(CPlayer::ESoundmood_PreGame);
				}
			}

			m_hasSetBetweenRoundsEquipment = false;

			if (CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu())
			{
				if (goingForward && !pFlashMenu->IsGameActive())
				{
					if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
					{
						pEquipmentLoadout->SetHighlightedPackage(pEquipmentLoadout->GetCurrentSelectedPackageIndex());
					}
				}
			}
		}
		break;
	case eFFES_equipment_selectOLD:
		{
			// OLD Equipment select still required for customizing, TODO: remove when new customize version is done
			if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
			{
				pEquipmentLoadout->InitializeLoadoutPage(m_pFlashUI, (m_preGameState != ePGS_ShowingEquipmentScreen));
			}

			bool  isPreRound = false;
			if (m_preGameState == ePGS_ShowingEquipmentScreen)
			{
				isPreRound = true;
			}
			else
			{
				if (CPlayer* pPlayer=static_cast<CPlayer*>(gEnv->pGame->GetIGameFramework()->GetClientActor()))
				{
					if (pPlayer->GetSpectatorState() == CActor::eASS_ForcedEquipmentChange)
					{
						isPreRound = true;
					}
				}
			}

			if (isPreRound)  // ie. the equipment screen is either the one at the very beginning of a game or the one between rounds in a round-based game
			{
				// hide back button, because there's nowhere to go back to
				if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
				{
					pPadButtonDisplay->AddTemporaryButton("back","", true);
				}

				// set appropriate sound mood for equipment screen and spawn countdown
				if (CPlayer* pPlayer=static_cast<CPlayer*>(gEnv->pGame->GetIGameFramework()->GetClientActor()))
				{
					pPlayer->SetClientSoundmood(CPlayer::ESoundmood_PreGame);
				}
			}

			m_hasSetBetweenRoundsEquipment = false;

			if (g_pGameCVars->g_EPD==1||g_pGameCVars->g_EPD==2)
			{
				// Hide token unlock display for EPD
				IFlashVariableObject *pUnlockTokens = NULL;
				FE_FLASHVAROBJ_REG(m_pFlashUI, FRONTEND_SUBSCREEN_PATH_SET("UnlockTokens"), pUnlockTokens);
				pUnlockTokens->SetVisible(false);
				FE_FLASHOBJ_SAFERELEASE(pUnlockTokens);
			}
		}
		break;
	case eFFES_equipment_customize:
		{
			if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
			{
				pEquipmentLoadout->UpdateCurrentCustomizePackage(m_pFlashUI);

				if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
				{
					if (pEquipmentLoadout->CanCustomizePackage(pEquipmentLoadout->GetSelectedPackage()))
					{
						pPadButtonDisplay->AddTemporaryButton("confirm","@menu_nav_caption_change", true);
						pPadButtonDisplay->AddTemporaryButton("x","@menu_nav_caption_set_default", true);
					}
					else
					{
						pPadButtonDisplay->AddTemporaryButton("confirm","", true);
					}
				}

				if (g_pGameCVars->g_EPD==1||g_pGameCVars->g_EPD==2)
				{
					// Hide token unlock display for EPD
					IFlashVariableObject *pUnlockTokens = NULL;
					FE_FLASHVAROBJ_REG(m_pFlashUI, FRONTEND_SUBSCREEN_PATH_SET("UnlockTokens"), pUnlockTokens);
					SFlashDisplayInfo info;
					info.SetAlpha(0.f);
					pUnlockTokens->SetDisplayInfo(info);
					pUnlockTokens->SetVisible(false);
					FE_FLASHOBJ_SAFERELEASE(pUnlockTokens);
				}
			}
		}
		break;
	case eFFES_game_lobby:
		{
			if (m_pLeaderboards)
			{
				// Get latests stats for operative status, if not there already.
				m_pLeaderboards->RequestStatsLeaderboard();
			}

			if (CGameBrowser *pGameBrowser = g_pGame->GetGameBrowser())
			{
				UpdateNatType(pGameBrowser->GetNatTypeString());
			}

			if (CFlashFrontEnd *flashMenu = g_pGame->GetFlashMenu())
			{
				flashMenu->StoreCurrentScreenStack();
			}

			g_pGame->SetRichPresence(CGame::eRPS_lobby);

			CGameLobby*  pGameLobby = g_pGame->GetGameLobby();
			if (pGameLobby)
			{
				if (m_pScoreboard->ShowGameLobbyEndGame()) // When going back to the lobby from a game, show the scoreboard / stats
				{
					g_pGame->GetFlashMenu()->Execute(CFlashFrontEnd::eFECMD_goto, "endgame_breakdown");
				}
				else
				{
					bool bLeftSession = false;

					if (pGameLobby->GetState() == eLS_Lobby)
					{
						FE_LOG("CMPMenuHub::EnterScreen() eFFES_game_lobby: calling CheckDLCRequirements() [1]");
						// 1. when host is between rounds and manually cycles to vote screen which has unloaded DLC on it
						// 2. when client is between rounds and hammers A to get to lobby whilst server is on scoreboard but timer is not <20 yet
						bLeftSession = !pGameLobby->CheckDLCRequirements();

						if (!bLeftSession)
						{
							bLeftSession = !pGameLobby->CheckRankRestrictions();
						}
					}

					if (!bLeftSession)
					{
						SetupInviteButton();
						SetupAutoMuteButton();
						UpdateAutoMute();

						if (pGameLobby)
						{
							pGameLobby->SendSessionDetailsToFlash(m_pFlashUI);
							pGameLobby->SendUserListToFlash(m_pFlashUI);
							pGameLobby->SendChatMessagesToFlash(m_pFlashUI);
						}

						CChallengeManager* pChallengeMgr = g_pGame->GetChallengeManager(); 
						if(pChallengeMgr && pChallengeMgr->CanDoChallenges())
						{
							if (pChallengeMgr->UIShouldShowChallenges())
							{
								if(CWarningsManager* pWarnings = g_pGame->GetWarnings())
								{
									pWarnings->AddCustomWarningPopUp(CChallengeCardPopUp::GetChallengeCardPopUpName());
								}
							}
						}
					}
				}
			}
		}
		break;
	case eFFES_scoreboard:
		{
			if (m_pScoreboard)
			{
				if (menu==CFlashFrontEnd::eFlM_Scoreboard)
				{
					if (m_bHostMigrating)
					{
						if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
						{
							pPadButtonDisplay->AddTemporaryButton("back","@menu_nav_caption_leave_session", true);
						}

						CRY_ASSERT(m_pScoreboard->HasStoredResults());
						m_pScoreboard->UpdateStoredScoreboard(m_pFlashUI, false, true);
					}
					else
					{
						SetupAutoMuteButton();

						m_pScoreboard->SetActive(true);
						m_pScoreboard->Init(m_pFlashUI);

						UpdateAutoMute();

						// If we're showing the endgame scoreboard, there shouldn't be a back button
						CGameRules *pGameRules = g_pGame->GetGameRules();
						if (pGameRules)
						{
							IGameRulesStateModule *pStateModule = pGameRules->GetStateModule();
							if (pStateModule && (pStateModule->GetPostGameState() == IGameRulesStateModule::ePGS_Scoreboard))
							{
								if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
								{
									pPadButtonDisplay->AddTemporaryButton("back","", true);
								}
							}
						}
					}
				}
				else if (menu==CFlashFrontEnd::eFlM_Menu)
				{
					m_pScoreboard->UpdateStoredScoreboard(m_pFlashUI, true, false);

					if (m_pScoreboard->ShowGameLobbyEndGame()) // Back blocked
					{
						if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
						{
							pPadButtonDisplay->AddTemporaryButton("back","", true);
						}
					}
				}
			}
		}
		break;
	case eFFES_endgame_breakdown:
		{
			CAudioSignalPlayer::JustPlay("EndGameEnterScreen", ZERO);

			if (m_pScoreboard->ShowGameLobbyEndGame()) // When going back to the lobby from a game, show the scoreboard / stats
			{
				// Remove back buttons
				if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
				{
					pPadButtonDisplay->AddTemporaryButton("back","", true);
					pPadButtonDisplay->AddTemporaryButton("x","@menu_nav_caption_skip", true);
				}
				m_pFlashUI->SetVariable(FRONTEND_SUBSCREEN_PATH_SET("PCButtons.PCBackBtn._visible"), SFlashVarValue(false));
			}
			else
			{
				m_pFlashUI->SetVariable(FRONTEND_SUBSCREEN_PATH_SET("PCButtons.PCReturnBtn._visible"), SFlashVarValue(false));
			}
		}
		break;
	case eFFES_matchsettings:
	case eFFES_matchsettings_change_gametype: // deliberate fall through
	case eFFES_matchsettings_change_map: // deliberate fall through
		{
			SetupInviteButton();
			SetupAutoMuteButton();

			if (CGameLobby* pGameLobby = g_pGame->GetGameLobby())
			{
				pGameLobby->SendSessionDetailsToFlash(m_pFlashUI);
				pGameLobby->SendUserListToFlash(m_pFlashUI);
			}

			if (CFlashFrontEnd *flashMenu = g_pGame->GetFlashMenu())
			{
				flashMenu->RefreshHighlight();
			}
		}
		break;
	case eFFES_pii_optin:
		{
			CDogTagFlashObject dogtagFlash;
			dogtagFlash.InitWithPath(m_pFlashUI, FRONTEND_SUBSCREEN_PATH_SET("DogTagLoader1."), false);
			CDogtag::STagInfo tagInfo;
			tagInfo.m_currentSkin = 15;
			tagInfo.m_currentSkinStyle = 7;
			dogtagFlash.ShowDogtag(tagInfo, false);

			IFlashVariableObject * pText = NULL;
			FE_FLASHVAROBJ_REG(m_pFlashUI,  FRONTEND_SUBSCREEN_PATH_SET("BodyText1"), pText);
			pText->SetTextHTML(CHUDUtils::LocalizeString("@mp_pii_subtitle"));
			FE_FLASHOBJ_SAFERELEASE(pText);


			IFlashVariableObject * pLegalText = NULL;
			FE_FLASHVAROBJ_REG(m_pFlashUI,  FRONTEND_SUBSCREEN_PATH_SET("LegalText"), pLegalText);
			CryFixedStringT<32> url1 = CHUDUtils::LocalizeString("@privacy_policy_url");
			CryFixedStringT<32> url2 = CHUDUtils::LocalizeString("@terms_service_url");
			const char * textLoc = CHUDUtils::LocalizeString("@ui_signup_mycrysis", url1.c_str(), url2.c_str());
			pLegalText->SetTextHTML(textLoc);
			FE_FLASHOBJ_SAFERELEASE(pLegalText);

			if (CMenuRender3DModelMgr *pModelMgr = CMenuRender3DModelMgr::GetInstance())
			{
				// Only inits once the model mgr has been created
				m_pFlashUI->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("Load3DModelTextures"), SFlashVarValue("img://$BackBuffer"));
				m_pFlashUI->Advance(0.f); // Advance to load the textures
				m_pFlashUI->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("SetTexturePositions"));

				// Get 3d Model indexes
				CMenuRender3DModelMgr::TAddedModelIndex modelIndex = CMenuRender3DModelMgr::kAddedModelIndex_Invalid;
				pModelMgr->GetModelIndexFromName("WeaponItem0", modelIndex);
				pModelMgr->UpdateModel(modelIndex, "Objects/weapons/us/jackal/jackal_mp_tp.cgf", "Objects/weapons/us/jackal/jackal_jak_tp.mtl", true);
			}
		}
		break;
	case eFFES_dogtags:
		{
#ifndef _RELEASE
			ICVar *pCVar = gEnv->pConsole->GetCVar("pp_defaultUnlockAll");
			if(pCVar && pCVar->GetIVal() > 0)
			{
				CDogTagProgression::GetInstance()->UnlockAll();
			}
#endif
		}
		break;
	}

	m_shouldShowDogtag = ShowDogtagForScreen(g_pGame->GetFlashMenu()->GetCurrentMenu(), m_currentScreen);
}

//------------------------------------------------------------------------
void CMPMenuHub::LeaveScreen(const CFlashFrontEnd::EFlashMenus menu, const EFlashFrontEndScreens screen, const EFlashFrontEndScreens nextScreen, bool goingBack, bool closing)
{
	switch(screen)
	{
	case eFFES_lobby_browser:
		{
			if(goingBack)
			{
				CGameLobby* pGameLobby = g_pGame->GetGameLobby();
				if (pGameLobby != NULL && pGameLobby->IsCreatingOrJoiningSession())
				{
					pGameLobby->CancelSessionInit();
				}
			}

			if (m_pServerList)
			{
				m_pServerList->LeaveScreen(m_pFlashUI);
			}

#if IMPLEMENT_PC_BLADES
			if (CGameServerLists *pGameServerLists = g_pGame->GetGameServerLists())
			{
				pGameServerLists->SaveChanges();
			}
#endif
		}
		break;
	case eFFES_leaderboards:
		{
			if (m_pLeaderboards)
			{
				m_pLeaderboards->LeaveLeaderboard();
			}
		}
		break;
	case eFFES_equipment_select:
	case eFFES_equipment_selectOLD: // intentional fall through
		{
			CMenuRender3DModelMgr::Release();

			if (CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance())
			{
				pPlayerProgression->RemoveUINewDisplayFlags(eFMBNF_LoadoutToken|eFMBNF_CustomLoadout);
			}
			
			if (goingBack || closing)
			{
				if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
				{
					if (pEquipmentLoadout->HasLastSavedPackageChanged())
					{
						g_pGame->GetProfileOptions()->SaveProfile(ePR_All);
					}
				}

				if (closing && m_hasSetBetweenRoundsEquipment)
				{
					if (CGameRules* pGameRules=g_pGame->GetGameRules())
					{
						if (CPlayer* pPlayer=static_cast<CPlayer*>(gEnv->pGame->GetIGameFramework()->GetClientActor()))
						{
							if (pPlayer->GetSpectatorState() == CActor::eASS_ForcedEquipmentChange)
							{
								if (IGameRulesSpawningModule* pSpawningModule=pGameRules->GetSpawningModule())
								{
									IGameRulesStateModule*  stateModule = pGameRules->GetStateModule();
									if (!stateModule || (stateModule->GetGameState() != IGameRulesStateModule::EGRS_PostGame))
									{
										pPlayer->SetSpectatorState(CActor::eASS_Ingame);
										pSpawningModule->ClRequestRevive(pPlayer->GetEntityId());
									}			
								}			
							}			
						}			
					}			
				}
			}

			IPlatformOS *pPlatformOS = gEnv->pSystem->GetPlatformOS();
			if(pPlatformOS != NULL && pPlatformOS->KeyboardIsRunning())	
			{
				pPlatformOS->KeyboardCancel();
			}
		}
		break;
	case eFFES_equipment_customize:
		{
			CMenuRender3DModelMgr::Release();

			if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
			{
				bool bHasCustomized = pEquipmentLoadout->HasCurrentCustomizePackageChanged();

				if (bHasCustomized)
				{
					pEquipmentLoadout->SetCurrentCustomizePackage();
				}

				if(m_bUnlockedLoadoutItem || bHasCustomized)
				{
#if LOADOUT_USES_ONLINE_PROFILE
					pEquipmentLoadout->SaveToOnlineProfile();
#else
					g_pGame->GetProfileOptions()->SaveProfile(ePR_All);
#endif
				}

				m_bUnlockedLoadoutItem = false;
			}
		}
		break;
	case eFFES_game_lobby:
		{
			g_pGame->GetWarnings()->RemoveWarning("LeaveGameLobby");

			if(goingBack)
			{
				g_pGame->SetRichPresence(CGame::eRPS_frontend);
				FE_LOG("Backing out of Lobby from Menu - next screen %d", nextScreen);
			}
		}
		break;
	case eFFES_play_online:
		{
			g_pGame->GetWarnings()->RemoveWarning("LeaveOnlineSquad");
			g_pGame->GetWarnings()->RemoveWarning("LeaveMultiplayer");
		}
		break;

	case eFFES_scoreboard:
		{
			if (m_pScoreboard && menu==CFlashFrontEnd::eFlM_Scoreboard)
			{
				m_pScoreboard->SetActive(false);
			}
		}
		break;
	case eFFES_endgame_breakdown:
		{
			const EntityId clientEntityId = g_pGame->GetClientActorId();
			m_endgameLoopSignal.Stop(clientEntityId);
			if (m_pScoreboard)
			{
				if (nextScreen==eFFES_game_lobby)
				{
					m_pScoreboard->RemoveShowInGameLobby();
				}
			}
		}
		break;

#if PERSISTANTS_STATS_DEBUG_SCREEN
	case eFFES_endgame_debugstats:
		{
			if (m_pScoreboard)
			{
				if (nextScreen==eFFES_game_lobby)
				{
					m_pScoreboard->RemoveShowInGameLobby();
				}
			}
		}
		break;
#endif //PERSISTANTS_STATS_DEBUG_SCREEN

	case eFFES_matchsettings_change_gametype:
	case eFFES_matchsettings_options:
		{
			CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
			if (pPlaylistManager)
			{
				pPlaylistManager->SetModeOptions();
			}
		}
		break;

	case eFFES_choose_playlist:
		{
			if (goingBack)
			{
				if (CPlaylistManager* pPlaylistManager=g_pGame->GetPlaylistManager())
				{
					pPlaylistManager->ClearCurrentPlaylist();
				}
			}
		}
		break;
	case eFFES_choose_variant:
		{
			if (goingBack)
			{
				if (CPlaylistManager* pPlaylistManager=g_pGame->GetPlaylistManager())
				{
					pPlaylistManager->ClearCurrentPlaylist();
				}
			}
		}
		break;

	case eFFES_dogtags:
		{
			CDogTagProgression *pDogTagProgression = CDogTagProgression::GetInstance();
			CRY_ASSERT(pDogTagProgression);
			if(pDogTagProgression)
			{
				pDogTagProgression->RemoveViewedUINewDisplays();

				if (pDogTagProgression->HasPendingChanges())
				{
					pDogTagProgression->ClearPendingChanges();

					CPlayerProgression::UpdateLocalUserData();

					g_pGame->GetProfileOptions()->SaveProfile(ePR_All);

#if USE_BLAZE
					CPersistantStats::GetInstance()->QueueMiscStatsSave();
#endif
				}
			}
		}
		break;
	case eFFES_assessment_categories:
		{

			if (CSkillAssessments *pAssesments = g_pGame->GetSkillAssessments() )
			{
				pAssesments->RemoveViewedUINewDisplays();
			}

		}
		break;
	case eFFES_player_profile:
		{
			IPlatformOS *pPlatformOS = gEnv->pSystem->GetPlatformOS();

			if(pPlatformOS && pPlatformOS->KeyboardIsRunning())	
			{
				pPlatformOS->KeyboardCancel();
			}

			if(goingBack && m_bFriendsPopUpProfileTriggered)
			{
				m_bFriendsPopUpProfileTriggered = false;
				CWarningsManager* pWarnings = g_pGame->GetWarnings();
				if(pWarnings)
				{
					pWarnings->AddCustomWarningPopUp(CQuickSquadPopUp::GetQuickSquadPopUpName());
				}
			}
			else if (goingBack && (nextScreen == eFFES_leaderboards))
			{
				// If the user is going BACK to the player profile screen from leaderboards,
				// he could have opened another player's profile from the leaderboards.
				// This makes sure that he returns to their own profile screen.
				m_localPlayerProfile = true;

				const uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
				IPlatformOS::TUserName tUserName;
				if (pPlatformOS && pPlatformOS->UserGetOnlineName(userIndex, tUserName) == false)
				{
					pPlatformOS->UserGetName(userIndex, tUserName);
				}
				m_playerProfileName = tUserName.c_str();
			}
		}
		break;
	};

	m_currentScreen = eFFES_unknown;

	if (m_shouldShowDogtag && m_dogTagFlash.HasInited())
	{
		if (m_dogTagFlash.IsHidden()==false && m_showingLocalDogtag==false)
		{
			m_dogTagFlash.HideDogtag();
		}
	}
}

//------------------------------------------------------------------------
void CMPMenuHub::Update(float frameTime)
{
#if LIST_LOADOUT_CONTENTS_ON_SCREEN
	{
		CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout();
		if (pEquipmentLoadout)
		{
			pEquipmentLoadout->ListLoadoutContentsOnScreen();
		}
	}
#endif

	if(m_doDefferedHostMigrationInit)
	{
		InitHostMigration();
		m_doDefferedHostMigrationInit = false;
	}

	if(m_doDefferedHostMigrationFinish)
	{
		FinishHostMigration();
		m_doDefferedHostMigrationFinish = false;
	}

	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	const bool bIsGameActive = pFlashMenu->IsGameActive();
	if (!pFlashMenu->IsMenuLoaded() && bIsGameActive)
	{
		if (m_preGameState == ePGS_PickingTeam)
		{
			pFlashMenu->Initialize(CFlashFrontEnd::eFlM_IngameMenu, eFFES_choose_team);
			pFlashMenu->SetBlockClose(true);
		}
		else if (m_preGameState == ePGS_ShowingEquipmentScreen)
		{
			pFlashMenu->Initialize(CFlashFrontEnd::eFlM_IngameMenu, eFFES_equipment_select);
			pFlashMenu->SetBlockClose(true);
		}
	}

	if (m_pLeaderboards)
	{
		m_pLeaderboards->Update(frameTime);
	}

	if (m_pScoreboard && m_pScoreboard->IsActive())
	{
		m_pScoreboard->Update(frameTime, m_pFlashUI);
	}

	if (m_pServerList && m_currentScreen==eFFES_lobby_browser)
	{
		m_pServerList->Update(frameTime);
	}

#if USE_SERVER_IMAGE_CACHE
	if (m_pServerImageCache)
	{
		m_pServerImageCache->Update(frameTime);
	}
#endif

	if (m_dogTagFlash.HasInited())
	{
		if (m_shouldShowDogtag)
		{
			if (m_dogTagFlash.IsHidden())
			{
				ShowLocalDogtag();
			}
		}
		else if (m_dogTagFlash.IsHidden()==false)
		{
			m_dogTagFlash.HideDogtag();
		}
	}

	if (m_bHostMigrating)
	{
		UpdateHostMigrationState();
	}

	if ((m_currentScreen == eFFES_equipment_selectOLD) && bIsGameActive)
	{
		CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout();
		if (pEquipmentLoadout)
		{
			pEquipmentLoadout->UpdateSpawnStatusMessage();
		}
	}


}

//------------------------------------------------------------------------
bool CMPMenuHub::HandleCommand(const char* pCommand, const char* pArgs, void* pUserData)
{
	CMPMenuHub::EMPMenuCommand command = GetCommand(pCommand);
	if (command == eMPFEC_none)
		return false;

	if (command != eMPFEC_lobby_gamemode_option)
	{
		return HandleCommand(command, pArgs, pUserData);
	}
	else
	{
		// Need to handle eMPFEC_lobby_gamemode_option here so we have access to the full pCommand
		CRY_ASSERT(pArgs && pArgs[0]);
		if (pArgs)
		{
			char profileOption[64];
			const char *pStartAt = strchr(pCommand, '|');
			if (pStartAt)
			{
				strcpy_s(profileOption, sizeof(profileOption), pStartAt + 1);

				CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
				if (pPlaylistManager)
				{
					pPlaylistManager->SetGameModeOption(profileOption, pArgs);

					int numOptions = CCustomVariantOption::s_gamemodeSwitchesArray.size();
					for (int i = 0; i < numOptions; ++ i)
					{
						CCustomVariantOption::s_gamemodeSwitchesArray[i]->CheckForValueChange(m_pFlashUI);
					}
				}
			}
		}
		return true;
	}
}

//------------------------------------------------------------------------
void CMPMenuHub::CommonSelectItem(int itemId, CEquipmentLoadout *pEquipmentLoadout, CPadButtonsDisplay *pPadButtonDisplay)
{
	if (itemId > 0 && pEquipmentLoadout->CanViewItemAssessments(itemId))
	{
		pPadButtonDisplay->AddTemporaryButton("y","@menu_nav_caption_toggle_assessments");
	}
	else
	{
		pPadButtonDisplay->RemoveTemporaryButton("y");
	}

	if (! pEquipmentLoadout->IsCustomizingWeapon())
	{
		pEquipmentLoadout->Display3DItem(itemId);
	}
}

#ifndef _RELEASE
static AUTOENUM_BUILDNAMEARRAY(s_commandNames, MPMenuCommandList);
#endif

//------------------------------------------------------------------------
bool CMPMenuHub::HandleCommand(EMPMenuCommand command, const char* pArgs, void* pUserData)
{
	if (command == eMPFEC_none)
		return false;

#if FRONTEND_ENABLE_EXTRA_DEBUG
	FE_LOG("CMPMenuHub::HandlingCommand #%u %s (args='%s' data=%p)", command, s_commandNames[command], pArgs, pUserData);
	INDENT_LOG_DURING_SCOPE();
#endif

	switch (command)
	{
	case eMPFEC_mp_load_default:
		{
			if (CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager())
			{
				pPlaylistManager->ClearCurrentPlaylist();
			}


			CryFixedStringT<32> gameRules = CGameLobby::GetValidGameRules(pArgs, true);
			CryFixedStringT<32> levelName = "";

			if (gameRules.empty()==false)
			{
				const char *defaultLevelName = GetDefaultLevelName(gameRules.c_str());
				if (defaultLevelName)
				{
					levelName = defaultLevelName;
				}
				else
				{
					CryLog("Failed to find default map for gamerules %s", gameRules.c_str());
				}

				levelName = CGameLobby::GetValidMapForGameRules(levelName.c_str(), gameRules.c_str(), true);

				if (levelName.empty()==false)
				{
					if(ICVar *pGameRulesCVar = gEnv->pConsole->GetCVar("sv_gamerules"))
					{
						pGameRulesCVar->Set(gameRules.c_str());
					}

					CGameLobby *pGameLobby = g_pGame->GetGameLobby();
					if (pGameLobby)
					{
						pGameLobby->CreateSessionFromSettings(gameRules.c_str(), levelName.c_str());
					}
				}
				else
				{
					CRY_ASSERT_MESSAGE(0,"Failed to find valid level for gamerules");
					CryLog("Failed to find level for %s", gameRules.c_str());
				}
			}
			else
			{
				CRY_ASSERT_MESSAGE(0,"Failed to load gamerules");
				CryLog("Failed to find valid game rules");
			}
		}
		break;
	case eMPFEC_set_lobby_type:
		{
			if (pArgs && pArgs[0])
			{
				if (!stricmp(pArgs, "lan"))
				{
					CGameLobby::SetLobbyService(eCLS_LAN);
				}
				else if (!stricmp(pArgs, "online"))
				{
					CGameLobby::SetLobbyService(eCLS_Online);
				}
				else
				{
					CryLog("eFECMD_mp_set_lobby_type unknown lobby type %s", pArgs);
				}
			}
		}
		break;
	// Server List -------------------------------
	case eMPFEC_serverlist_updateScroll:
		{
			if (m_pServerList)
			{
				m_pServerList->SetStartIndex(atoi(pArgs));
				m_pServerList->UpdateServerList(m_pFlashUI);
			}
		}
		break;
	case eMPFEC_serverlist_refresh:
		{
			if (m_pServerList)
			{
				m_pServerList->RefreshServers(true);
			}
		}
		break;
#if 0
	case eMPFEC_serverlist_cancel:
		{
			g_pGame->GetGameBrowser()->CancelSearching();
		}
		break;
#endif
	case eMPFEC_serverlist_join:
		{
			if (pArgs && pArgs[0])
			{
				//g_pGameCVars->g_spectatorOnly = 0; //ToDo uncomment when we get a UI spectate button
				g_pGame->GetGameLobby()->SetMatchmakingGame(false);
				JoinServer(atoi(pArgs), false);
				
#if GAME_CONNECTION_TRACKER_ENABLED
				CGameConnectionTracker* pGameConnectionTracker = g_pGame->GetGameConnectionTracker();
				if(pGameConnectionTracker)
				{
					pGameConnectionTracker->SetCurrentConnectionMethod(eCM_ServerBrowser); 
				}
#endif //GAME_CONNECTION_TRACKER_ENABLED
			}
		}
		break;
	case eMPFEC_serverlist_spectate:
		{
			if (pArgs && pArgs[0])
			{
				g_pGameCVars->g_spectatorOnly = 1;
				g_pGame->GetGameLobby()->SetMatchmakingGame(false);
				JoinServer(atoi(pArgs), true);
			}
		}
		break;
	case eMPFEC_serverlist_sort:
		{
			if (m_pServerList)
			{
				char sortType[16];
				size_t sizeRead = cry_copyStringUntilFindChar(sortType, pArgs, sizeof(sortType), '|');
				if (sizeRead>0)
				{
					int sortDirection = atoi(pArgs+sizeRead);
					m_pServerList->SetSortType(sortType, (sortDirection<=0));
				}
				else
				{
					CRY_ASSERT_MESSAGE(0, "Invalid Server List Sort Params");
				}
			}
		}
		break;
	case eMPFEC_serverlist_filter:
		{
			if (m_pServerList)
			{
				m_pServerList->SetFilterString(pArgs);
			}
		}
		break;
	case eMPFEC_serverlist_filter_reset:
		{
			if (m_pServerList)
			{
				m_pServerList->ResetFilters(false);
			}
		}
		break;
	case eMPFEC_serverlist_set_display_type:
		{
			if (m_pServerList)
			{
				m_pServerList->SetDisplayType(pArgs);
			}
		}
		break;
	case eMPFEC_serverlist_select:
		{
			if (m_pServerList)
			{
				m_pServerList->ServerSelected(atoi(pArgs));
			}
		}
		break;
	case eMPFEC_serverlist_info:
		{
			if (m_pServerList)
			{
				m_pServerList->OpenExtendedInfoPopUp(m_pFlashUI);
			}
		}
		break;
	case eMPFEC_serverlist_info_close:
		{
			if (m_pServerList)
			{
				m_pServerList->ClosedExtendedInfoPopUp(m_pFlashUI);
			}
		}
		break;
	case eMPFEC_serverlist_add_favourite:
		{
#if IMPLEMENT_PC_BLADES
			if (m_pServerList)
			{
				m_pServerList->AddToFavourites(m_pFlashUI);
			}
#endif
		}
		break;
	case eMPFEC_serverlist_remove_favourite:
		{
#if IMPLEMENT_PC_BLADES
			if (m_pServerList)
			{
				m_pServerList->RemoveFromFavourites(m_pFlashUI);
			}
#endif
		}
		break;
		
	// Leaderboards -------------------------------
	case eMPFEC_leaderboard_move:
		{
			if (m_pLeaderboards)
			{
				int direction = atoi(pArgs);
				if (direction>0)
					m_pLeaderboards->MoveLeaderboard(true);
				else
					m_pLeaderboards->MoveLeaderboard(false);
			}
		}
		break;
	case eMPFEC_leaderboard_change:
		{
			if (m_pLeaderboards)
			{
				m_pLeaderboards->SetLeaderboardType(atoi(pArgs));
			}
		}
		break;
	case eMPFEC_leaderboard_set_size:
		{
			if (m_pLeaderboards)
			{
				int entires = atoi(pArgs);
				m_pLeaderboards->SetEntriesSize(entires);
			}
		}
		break;
	case eMPFEC_leaderboard_move_to_user:
		{
			if (m_pLeaderboards)
			{
				m_pLeaderboards->MoveToLocalUser();
			}
		}
		break;
	case eMPFEC_leaderboard_move_to_top:
		{
			if (m_pLeaderboards)
			{
				m_pLeaderboards->MoveTopLeaderboard();
			}
		}
		break;
	case eMPFEC_leaderboard_toggle_friends:
		{
			if (m_pLeaderboards)
			{
				m_pLeaderboards->ToggleFriendsFilter();
			}
		}
		break;
	case eMPFEC_leaderboard_gamercard:
		{
			if (m_pLeaderboards)
			{
				const int index = atoi(pArgs);
				CryUserID userID = m_pLeaderboards->GetUserIdFromLeaderboardIndex(index);
				CryFixedStringT<CRYLOBBY_USER_NAME_LENGTH> name = m_pLeaderboards->GetUserNameFromLeaderboardIndex(index);
				CDogtag::STagInfo dogtagInfo;
				m_pLeaderboards->GetDogtagInfo(index, dogtagInfo);
				GoToPlayerProfileScreen(userID, name, dogtagInfo);
			}
		}
		break;
#if FE_POPUPMENU_ENABLED
	case eMPFEC_leaderboard_popup:
		{
			if (m_pLeaderboards)
			{
				m_pLeaderboards->ShowPCPopup();
			}
		}
		break;
#endif
	case eMPFEC_leaderboard_highlighted_row:
		{
			if (m_pLeaderboards)
			{
				CDogtag::STagInfo dogtagInfo;
				const int index = atoi(pArgs);
				m_pLeaderboards->GetDogtagInfo(index, dogtagInfo);

				if (dogtagInfo.m_localPlayer==false)
				{
					m_dogTagFlash.ShowDogtag(dogtagInfo);
					m_showingLocalDogtag = dogtagInfo.m_localPlayer;
				}
				else if (m_showingLocalDogtag==false)
				{
					ShowLocalDogtag(); 
				}

				m_pLeaderboards->PlayerHighlighted(index);

#if FE_POPUPMENU_ENABLED
				m_pLeaderboards->CreatePCPopup(index);
#endif
			}
		}
		break;
	// Online Game Lobby -------------------------------
	case eMPFEC_lobby_vote:
		{
			CryFixedStringT<32> voteCmd;
			voteCmd.Format("gl_Vote %s", pArgs);
			gEnv->pConsole->ExecuteString(voteCmd.c_str());
		}
		break;
	case eMPFEC_lobby_unselected_playerlist:
		{
			if (m_currentScreen == eFFES_game_lobby)
			{
				if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
				{
					pPadButtonDisplay->RemoveTemporaryButton("confirm");
					pPadButtonDisplay->RemoveTemporaryButton("x");

					SetupInviteButton();
				}

				if (m_showingLocalDogtag==false)
				{
					ShowLocalDogtag();
				}

				SetupAutoMuteButton();
			}
		}
		break;

	case eMPFEC_lobby_pressed_player:
		{
			// pArgs should be "channelId|entryType"
			if (CGameLobby* pGameLobby = g_pGame->GetGameLobby())
			{
				int channelId = 0;
				ELobbyEntryType entryType = eLET_Lobby;
				ParseLobbyChannelAndId(pArgs, channelId, entryType);

#if FE_POPUPMENU_ENABLED
				if (CFrontEndPopUpMenu *pPopUpMenu = g_pGame->GetFlashMenu()->GetPopUpMenu())
				{
					if (pPopUpMenu->HasEntries())
					{
						pPopUpMenu->OpenPopUpMenu(channelId);
					}
				}
				else
#endif
				{
					if (entryType==eLET_Lobby)
					{
						MutePlayer(channelId);
						GameLobbySelectPlayer(pArgs); // Refresh selection
					}
				}
			}
		}
		break;

	case eMPFEC_lobby_selected_player:
		{
			GameLobbySelectPlayer(pArgs);
		}
		break;

	// Scoreboard -------------------------------
	case eMPFEC_scoreboard_pressed_player:
		{
			if (m_pScoreboard)
			{
				const int channelId = atoi(pArgs);
				m_pScoreboard->PressedPlayer(channelId);
			}
		}
		break;
	case eMPFEC_scoreboard_kick:
		{
			if (CGameRules *pGameRules = g_pGame->GetGameRules())
			{
				if (!pGameRules->IsKickVoteActive())
				{
					if(pGameRules->GetPlayerCountClient() > pGameRules->KickVotesTotalRequired())
					{
						float timeLeft = 0.f;
						if(pGameRules->HasVotingCooldownEnded(timeLeft))
						{
							int channelId = atoi(pArgs);
							IActor *pChannelActor = pGameRules->GetActorByChannelId(channelId);
							IActor *pClientActor = g_pGame->GetIGameFramework()->GetClientActor();

							if (pClientActor && pChannelActor && pChannelActor->IsPlayer())
							{
								pGameRules->StartVoting(pClientActor, eVS_kick, pChannelActor->GetEntityId(), "");
							}
						}
						else
						{
							if(CGameLobby * pGameLobby = g_pGame->GetGameLobby())
							{
								string voteTimeStr = GetTimeString( timeLeft, true );

								CGameLobby::SChatMessage message;
								message.Set(CryMatchMakingInvalidConnectionUID, -2, CHUDUtils::LocalizeString("@mp_vote_cannotvote_cooldown", voteTimeStr.c_str()));
								pGameLobby->LocalMessage(&message);
							}
						}
					}
					else
					{
						if(CGameLobby * pGameLobby = g_pGame->GetGameLobby())
						{
							CGameLobby::SChatMessage message;
							message.Set(CryMatchMakingInvalidConnectionUID, -2, CHUDUtils::LocalizeString("@mp_vote_cannotvote_enoughplayers"));
							pGameLobby->LocalMessage(&message);
						}
					}
				}
				else
				{
					if(CGameLobby * pGameLobby = g_pGame->GetGameLobby())
					{
						CGameLobby::SChatMessage message;
						message.Set(CryMatchMakingInvalidConnectionUID, -2, CHUDUtils::LocalizeString("@mp_vote_cannotvote_alreadyactive"));
						pGameLobby->LocalMessage(&message);
					}
				}
			}
		}
		break;
	case eMPFEC_scoreboard_selected_player:
		{
			if (m_pScoreboard)
			{
				const int channelId = atoi(pArgs);
				m_pScoreboard->SelectedPlayer(channelId);
			}
		}
		break;
	case eMPFEC_lobby_gamercard:
		{
			if (CGameLobby *pGameLobby = g_pGame->GetGameLobby())
			{
				const int channelId = atoi(pArgs);
				CryFixedStringT<CRYLOBBY_USER_NAME_LENGTH> name;
				pGameLobby->GetPlayerNameFromChannelId(channelId, name);
				if (pGameLobby->IsLocalChannelUser(channelId))
				{
					GoToPlayerProfileScreenLocalPlayer(name);
				}
				else
				{
					CryUserID userId = pGameLobby->GetUserIDFromChannelID(channelId);
					CDogtag::STagInfo dogtagInfo;
					pGameLobby->GetDogtagInfoByChannel(channelId, dogtagInfo);
					GoToPlayerProfileScreen(userId, name, dogtagInfo);
				}
			}
		}
		break;
	case eMPFEC_scoreboard_gamercard:
		{
			if (CGameLobby* pGameLobby = g_pGame->GetGameLobby())
			{
				if (m_pScoreboard)
				{
					CryUserID userId = m_pScoreboard->GetUserIDFromScoreboardChannelID(atoi(pArgs));
					pGameLobby->ShowGamercardByUserId(userId);
				}
			}
		}
		break;
	case eMPFEC_lobby_mute:
		{
			int channelId = 0;
			ELobbyEntryType entryType = eLET_Lobby;
			ParseLobbyChannelAndId(pArgs, channelId, entryType);

			if (entryType==eLET_Lobby)
			{
				MutePlayer(channelId);	
				GameLobbySelectPlayer(pArgs); // Refresh selection
			}
		}
		break;
	case eMPFEC_scoreboard_mute:
		{
			if (g_pGame->GetFlashMenu()->IsMenuActive(CFlashFrontEnd::eFlM_Scoreboard))
			{
				int channelId = atoi(pArgs);
				MutePlayer(channelId);
				m_pScoreboard->SelectedPlayer(channelId); // Refresh selection
			}
		}
		break;
	case eMPFEC_lobby_automute_toggle:			// deliberate fall through
	case eMPFEC_scoreboard_automute_toggle:
		{
			if ((command == eMPFEC_scoreboard_automute_toggle) && (g_pGame->GetFlashMenu()->IsMenuActive(CFlashFrontEnd::eFlM_Scoreboard)==false))
				break;

			if (g_pGameCVars->g_EPD != 2) // no voice in mp rev
			{
				if (CGameLobby* pGameLobby = g_pGame->GetGameLobby())
				{
					pGameLobby->CycleAutomaticMuting();
					SetupAutoMuteButton();
					UpdateAutoMute();
				}
			}
		}
		break;

	case eMPFEC_lobby_kick:
		{
			if (CSquadManager *pSquadManager = g_pGame->GetSquadManager())
			{
				if (CGameLobby *pGameLobby = g_pGame->GetGameLobby())
				{
					const int channelId = atoi(pArgs);
					CryUserID playerId = pGameLobby->GetUserIDFromChannelID(channelId);
					if (playerId.IsValid())
					{
						pSquadManager->KickPlayer(playerId);
					}
				}
			}
		}
		break;

	case eMPFEC_lobby_add_friend:
		{
#if IMPLEMENT_PC_BLADES
			if (CGameLobby *pGameLobby = g_pGame->GetGameLobby())
			{
				if (CGameFriendsMgr *pGameFriendsMgr = g_pGame->GetGameFriendsMgr())
				{
					const int channelId = atoi(pArgs);
					CryUserID userId = pGameLobby->GetUserIDFromChannelID(channelId);
					const SGameFriendData* pMate = pGameFriendsMgr->GetFriendByCryUserId(userId);
					if(!pMate || (!pMate->AreAnyFlagsSet(eGFDF_isLocal|eGFDF_friendRequestPending) && !pMate->IsFriend()))
					{
						pGameFriendsMgr->SendFriendRequest(userId, pMate?pMate->m_name.c_str():"");
					}
				}
			}
#endif
		}
		break;
	case eMPFEC_goto_player_profile_local_player:
		{
			const uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
			IPlatformOS::TUserName tUserName;
			IPlatformOS * pPlatformOS = gEnv->pSystem->GetPlatformOS();
			if (pPlatformOS->UserGetOnlineName(userIndex, tUserName) == false)
			{
				pPlatformOS->UserGetName(userIndex, tUserName);
			}
			GoToPlayerProfileScreenLocalPlayer(tUserName.c_str());
		}
		break;
	case eMPFEC_goto_service_record_compare:
		{
			m_bServiceRecordStartComparing = true;
			CFlashFrontEnd *pFFE = g_pGame->GetFlashMenu();
			pFFE->Execute(CFlashFrontEnd::eFECMD_goto, CMenuScreen::GetScreenNameByType(eFFES_reputation));
		}
		break;

	case eMPFEC_lobby_toggle_spectators:
		{
			if(CGameLobby *pGameLobby = g_pGame->GetGameLobby())
			{
				pGameLobby->ToggleShowSpectators();
			}
		}
		break;

	// Invites -------------------------------
	case eMPFEC_lobby_invite:	// deliberate fall throughs
	case eMPFEC_squadlist_invite:
	case eMPFEC_invite:
		{
#if INVITES_PLATFORM
			if (m_bShowingInviteFriendsButton)
			{
			if (g_pGameCVars->g_EPD != 2) // no invites in mp rev
			{
			if (gEnv->pNetwork->GetLobby() && gEnv->pNetwork->GetLobby()->GetLobbyUI())
			{
				uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
#if defined(XENON)
				if (g_pGame->GetCurrentXboxLivePartySize() > 1) // Satisfies Xbox TCR 138
				{
					gEnv->pNetwork->GetLobby()->GetLobbyUI()->ShowParty(userIndex, NULL, NULL, NULL);
				}
				else
#endif
				{
					gEnv->pNetwork->GetLobby()->GetLobbyUI()->ShowFriends(userIndex, NULL, NULL, NULL);
				}
			}
			}
			}
			else
			{
				CryLog("CMPMenuHub::HandleCommand() invite commands received and being ignored as we're not showing the invite friends button!");
			}
#endif
		}
		break;
	case eMPFEC_online_show_party_games:
		{
#if INVITES_PLATFORM
			if (g_pGameCVars->g_EPD != 2) // no invites in mp rev
			{
				ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
				ICryLobbyUI *pLobbyUI = pLobby ? pLobby->GetLobbyUI() : NULL;
				if (pLobbyUI)
				{
					uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
#if defined(XENON)
					if (g_pGame->GetCurrentXboxLivePartySize() > 1)
					{
						pLobbyUI->ShowCommunitySessions(userIndex, NULL, NULL, NULL); // Satisfies Xbox TCR 139
					}
#endif
#if defined(PS3)
					pLobbyUI->ShowMessageList(userIndex, NULL, NULL, NULL);
#endif
				}
			}
#endif
		}
		break;

	case eMPFEC_challenge_popup_open:
		{
			CChallengeManager* pChallengeMgr = g_pGame->GetChallengeManager(); 
			if(pChallengeMgr && pChallengeMgr->CanDoChallenges())
			{
				if(CWarningsManager* pWarnings = g_pGame->GetWarnings())
				{
					if (!pWarnings->IsCustomWarningActive(CChallengeCardPopUp::GetChallengeCardPopUpName()))
					{
						pWarnings->AddCustomWarningPopUp(CChallengeCardPopUp::GetChallengeCardPopUpName());
					}
					else
					{
						pWarnings->RemoveCustomWarningPopUp(CChallengeCardPopUp::GetChallengeCardPopUpName());
					}
				}
			}
		}
		break;

	// Equipment Loadouts -------------------------------
	case eMPFEC_equipment_popup_opened:
		{
			CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout();
			if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
			{
				if (pEquipmentLoadout)
				{
					assert (pArgs);
					if (pArgs[0] == '1' && pArgs[1] == '|')
					{
						if (! g_pGame->GetWarnings()->IsActive())
						{
							pEquipmentLoadout->InformNoLongerCustomizingWeapon();
						}
					}
					pPadButtonDisplay->RemoveTemporaryButton("x");
				}
			}
		}
		break;
	case eMPFEC_equipment_popup_closed:
		{
			if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
			{
				if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
				{
					if (pEquipmentLoadout->CanCustomizePackage(pEquipmentLoadout->GetSelectedPackage()))
					{
						pPadButtonDisplay->AddTemporaryButton("confirm","@menu_nav_caption_change", false);
						pPadButtonDisplay->AddTemporaryButton("x","@menu_nav_caption_set_default", false);
					}
					else
					{
						pPadButtonDisplay->AddTemporaryButton("confirm","", false);
					}
				}
			}
		}
		break;
	case eMPFEC_equipment_heavy_arms_select:
		{
			m_pFlashUI->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("HeavyArmsSelectCategory"), SFlashVarValue(pArgs));
		}
		break;
	case eMPFEC_equipment_clear_category_new:
		{
			if (pArgs && pArgs[0]!='\0')
			{
				CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout();
				CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance();
				if (pEquipmentLoadout && pPlayerProgression)
				{
					uint32 flags = eFMBNF_None;
					if (stricmp(pArgs, "pri_weapons") == 0)
					{
						flags = (eFMBNF_WeaponToken|eFMBNF_Weapon);
					}
					else if (stricmp(pArgs, "sec_weapons") == 0)
					{
						flags = (eFMBNF_WeaponToken|eFMBNF_SecondaryWeapon);
					}
					else if (stricmp(pArgs, "explosive_weapons") == 0)
					{
						flags = (eFMBNF_WeaponToken|eFMBNF_ExplosiveWeapon);
					}
					else if (stricmp(pArgs, "armor_perk") == 0)
					{
						flags = (eFMBNF_ArmorPerkToken|eFMBNF_ArmorPerk);
					}
					else if (stricmp(pArgs, "stealth_perk") == 0)
					{
						flags = (eFMBNF_StealthPerkToken|eFMBNF_StealthPerk);
					}
					else if (stricmp(pArgs, "weapon_perk") == 0)
					{
						flags = (eFMBNF_PerkToken|eFMBNF_WeaponPerk);
					}

					if (flags!=eFMBNF_None)
					{
						pPlayerProgression->RemoveUINewDisplayFlags(flags);
					}
				}
			}
		}
		break;
	case eMPFEC_equipment_clear_item_new:
		{
			if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
			{
				const int itemId = atoi(pArgs);
				pEquipmentLoadout->ClearItemNewFlags(itemId);
			}
		}
		break;
	case eMPFEC_equipment_highlighted_pack:
		{
			int packIndex = atoi(pArgs);
			
			m_pFlashUI->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("UpdateInfoPane"), packIndex);

			if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
			{
				const bool bGameActive = g_pGame->GetFlashMenu()->IsGameActive();

				pEquipmentLoadout->SetHighlightedPackage(packIndex);

				if (!bGameActive)
				{
					pEquipmentLoadout->UpdateSpawnStatusMessage();	// Update using name as status message when out of game.
				}

				if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
				{
					const bool bLocked = pEquipmentLoadout->IsPackageLocked(packIndex);
					if (bGameActive==false && bLocked==false && pEquipmentLoadout->CanCustomizePackage(packIndex))
					{
						pPadButtonDisplay->AddTemporaryButton("x","@menu_nav_caption_rename_class", false);
					}
					else
					{
						pPadButtonDisplay->RemoveTemporaryButton("x");
					}

					if (bLocked)
					{
						pPadButtonDisplay->AddTemporaryButton("confirm","");
					}
					else
					{
						pPadButtonDisplay->RemoveTemporaryButton("confirm");
					}
				}
			}
		}
		break;
	case eMPFEC_equipment_highlighted_list_item:
		{
			if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
			{
				pEquipmentLoadout->InformNoLongerCustomizingWeapon();

				if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
				{
					CommonSelectItem(atoi(pArgs), pEquipmentLoadout, pPadButtonDisplay);
					}
				}
			}
		break;
	case eMPFEC_equipment_highlighted_item:
		{
			if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
			{
				if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
				{
					int itemId = atoi(pArgs);
					CommonSelectItem(itemId, pEquipmentLoadout, pPadButtonDisplay);

					SPPHaveUnlockedQuery pUnlockResults;
					if (itemId > 0 && pEquipmentLoadout->IsItemLocked(itemId, true, &pUnlockResults))
					{
						bool bUsingToken = (pUnlockResults.reason == eUR_Token);
						EUnlockType uType = pEquipmentLoadout->GetUnlockTypeForItem(itemId);
						const char* paramName = NULL;
						if( uType == eUT_Attachment )
						{
							paramName = pEquipmentLoadout->GetLastSelectedWeaponName();
						}

						pPadButtonDisplay->AddTemporaryButton("confirm","");
					}
					else
					{
						pPadButtonDisplay->RemoveTemporaryButton("confirm");
					}
				}
			}
		}
		break;

	case eMPFEC_equipment_rename_pack:
		{
			if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
			{
				CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
				int highlighedPackIndex = pEquipmentLoadout->GetCurrentHighlightPackageIndex();
				if (pFlashMenu && pFlashMenu->IsGameActive()==false && pEquipmentLoadout->IsPackageLocked(highlighedPackIndex)==false && pEquipmentLoadout->CanCustomizePackage(highlighedPackIndex))
				{
#if defined(XENON) || defined(PS3)
					m_equipmentRenameTitle = CHUDUtils::LocalizeStringW("@ui_warning_loadout_rename_title");
					g_pGame->GetFlashMenu()->KeyboardStart(CFlashFrontEnd::eVKT_LoadoutRename, IPlatformOS::KbdFlag_GamerTag, m_equipmentRenameTitle.c_str(), MAX_DISPLAYNAME_LENGTH);
#else
					g_pGame->GetWarnings()->AddInputFieldWarning("EquipmentLoadoutRename", this, MAX_DISPLAYNAME_LENGTH, pEquipmentLoadout->GetCurrentHighlightPackageName(), "a-zA-Z 0-9");
#endif
				}
			}
		}
		break;

	case eMPFEC_equipment_set_pack_default:
		{
			if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
			{
				g_pGame->GetWarnings()->AddWarning("EquipmentLoadoutResetDefault", this);
			}
		}
		break;

	case eMPFEC_equipment_set_pack:
		{
			CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
			CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout();
			CGameRules *pGameRules = g_pGame->GetGameRules();

			if (pEquipmentLoadout)
			{
				int packIndex = atoi(pArgs);
				pEquipmentLoadout->SetSelectedPackage(packIndex);

				// Clear geometry streamed in when we died, because this is now the only one we will need.
				pEquipmentLoadout->ReleaseStreamedFPGeometry(CEquipmentLoadout::ePGE_OnDeath);

				if (pFlashMenu->IsGameActive() && pGameRules)
				{
					if (m_preGameState == ePGS_ShowingEquipmentScreen)
					{
						m_preGameState = ePGS_SentLoadout;
						pGameRules->SetPendingLoadoutChange();
					}
				}
			}

			if (pFlashMenu->IsGameActive())
			{
				if (m_preGameState == ePGS_SentLoadout)
				{
					m_preGameState = ePGS_Done;
				}

				if (m_preGameState == ePGS_Done)
				{
					if (pEquipmentLoadout)
					{
						pEquipmentLoadout->LoadoutMenuClosed();
						pFlashMenu->Schedule(eSchedule_Clear);

						if (CPlayer* pPlayer=static_cast<CPlayer*>(gEnv->pGame->GetIGameFramework()->GetClientActor()))
						{
							if (pGameRules && (pPlayer->GetSpectatorState() == CActor::eASS_ForcedEquipmentChange))
							{
								m_hasSetBetweenRoundsEquipment = true;
							}			
						}			
					}
				}
			}
			else
			{
				if (m_currentScreen==eFFES_equipment_selectOLD)
				{
					pFlashMenu->Execute(CFlashFrontEnd::eFECMD_goto, CMenuScreen::GetScreenNameByType(eFFES_equipment_customize));
				}
			}
		}
		break;
	case eMPFEC_equipment_set_customize_category:
		{
			if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
				pEquipmentLoadout->SetCurrentCategory(atoi(pArgs));
		}
		break;
	case eMPFEC_equipment_set_customize_Nth:
		{
			if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
				pEquipmentLoadout->SetCurrentNth(atoi(pArgs));
		}
		break;
	case eMPFEC_equipment_save_customize:
		{
			if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
				pEquipmentLoadout->SetCurrentCustomizeItem(atoi(pArgs));
		}
		break;
	case eMPFEC_equipment_save_customize_attachments:
		{
			if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
				pEquipmentLoadout->SetCurrentCustomizeAttachments(m_pFlashUI);
		}
		break;
	case eMPFEC_equipment_customize_accept:
		{
			if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
			{
				if (pEquipmentLoadout->HasCurrentCustomizePackageChanged())
				{
					pEquipmentLoadout->SetCurrentCustomizePackage();
					g_pGame->GetProfileOptions()->SaveProfile(ePR_All);
				}
			}

			g_pGame->GetFlashMenu()->Execute(CFlashFrontEnd::eFECMD_back, "force");
		}
		break;
	case eMPFEC_equipment_get_attachments:
		{
			if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
				pEquipmentLoadout->SendAvailableAttachmentsForWeaponToFlash(atoi(pArgs));
		}
		break;
	case eMPFEC_equipment_customise:
		{
			CEquipmentLoadout::EEquipmentPackageGroup loadoutSet = CEquipmentLoadout::Nanosuit;
			if (!stricmp(pArgs, "soldier"))
			{
				loadoutSet = CEquipmentLoadout::Soldier;
			}

			CEquipmentLoadout *pEquipmentLoadut = g_pGame->GetEquipmentLoadout();
			if (pEquipmentLoadut)
			{
				pEquipmentLoadut->SetPackageGroup(loadoutSet);
			}

			g_pGame->GetFlashMenu()->Execute(CFlashFrontEnd::eFECMD_goto, CMenuScreen::GetScreenNameByType(eFFES_equipment_selectOLD));
		}
		break;

		// Dogtags -------------------------------
	case eMPFEC_dogtag_menu_dogtag_loaded:
		{
			CryFixedStringT<32> path;
			path.Format("%s.",pArgs);

			m_dogTagFlash.InitWithPath(m_pFlashUI, path.c_str(), false);
		}
		break;
	case eMPFEC_dogtag_highlighted:
		{
			if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
			{
				bool handled = false;

				const char *pToolTip = "";

				if (CDogTagProgression *pDogTagProgression = CDogTagProgression::GetInstance())
				{
					const char *result = pArgs;
					char index[4];
					size_t sizeRead = cry_copyStringUntilFindChar(index, result, sizeof(index), '|');
					if (sizeRead>0)
					{
						CDogtag::SStyle::EEnum style = (CDogtag::SStyle::EEnum)atoi(index);
						int id = atoi(result+sizeRead);

						if (pDogTagProgression->GetData(style, id, eDTPD_Valid)>0)
						{
							bool isUnlocked = pDogTagProgression->GetData(style, id, eDTPD_Unlocked)>0;
						
							if (isUnlocked)
							{
								pToolTip = "@ui_dogtags_tooltip_select";
								pPadButtonDisplay->AddTemporaryButton("confirm", "@menu_nav_caption_dt_select");
								handled = true;
							}
							else
							{
								switch( style )
								{
								case CDogtag::SStyle::nanosuit:
									pToolTip = "@ui_dogtags_tooltip_nanosuit";
									break;

								case CDogtag::SStyle::weapons:
									pToolTip = "@ui_dogtags_tooltip_weapons";
									break;

								case CDogtag::SStyle::challenges:
									pToolTip = "@ui_dogtags_tooltip_challenges";
									break;

								case CDogtag::SStyle::social1:
								case CDogtag::SStyle::social2:
									pToolTip = "@ui_dogtags_tooltip_awards";
									break;

								case CDogtag::SStyle::levels:
									pToolTip = "@ui_dogtags_tooltip_levels";
									break;

								case CDogtag::SStyle::special:
									pToolTip = "@ui_dogtags_tooltip_special";
									break;
						
								}
							}
						}
					}
				}

				if (!handled)
				{
					pPadButtonDisplay->AddTemporaryButton("confirm", "");
				}

				m_pFlashUI->Invoke1("_root.setTooltip", pToolTip);
			}

			return false; // Return false so the CMenuDogtagGrid can handle the event too..
		}
		break;
	case eMPFEC_dogtag_selected:
		{
			if (CDogTagProgression *pDogTagProgression = CDogTagProgression::GetInstance())
			{
				const char *result = pArgs;
				char index[4];
				size_t sizeRead = cry_copyStringUntilFindChar(index, result, sizeof(index), '|');
				if (sizeRead>0)
				{
					CDogtag::SStyle::EEnum style = (CDogtag::SStyle::EEnum)atoi(index);
					int id = atoi(result+sizeRead);

					if (pDogTagProgression->GetData(style, id, eDTPD_Valid)>0) // Is valid
					{
						if (pDogTagProgression->GetData(style, id, eDTPD_Unlocked)>0) // Is unlocked
						{
							pDogTagProgression->SetCurrentDogTag((int)style, id);
							pDogTagProgression->SetPendingUpdate(true);
						}
					}
				}
			}		
		}
		break;
	case eMPFEC_dogtag_special_toggle:
		{
			if (CDogTagProgression *pDogTagProgression = CDogTagProgression::GetInstance())
			{
				if(pDogTagProgression->HasSpecialDogtags())
				{
					pDogTagProgression->SetNextSpecialDogTag();
					pDogTagProgression->SetPendingUpdate(true);
					CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
					pFlashMenu->CurrentScreenCommand("mp_dogtag_set_next_special", NULL);
				}
			}
		}
		break;
	case eMPFEC_mp_load_epd:
		{
			if (CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager())
			{
				// MP Reveal and EPD have only 1 playlist, so pick the first
				pPlaylistManager->ChoosePlaylist(0);
				pPlaylistManager->ChooseVariant(0);

				CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
				pFlashMenu->HandleFSCommand("find_game", "");
				pFlashMenu->Execute(CFlashFrontEnd::eFECMD_goto, "game_lobby");	
			}
		}
		break;
	case eMPFEC_find_game:
		{
			OnGameSessionAction();

			g_pGame->GetGameLobby()->StartFindGame();
		}
		break;
	case eMPFEC_mp_reincarnate:
		{
			CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance();
			if( pPlayerProgression )
			{
				if( pPlayerProgression->GetData(EPP_CanReincarnate) )
				{
					CryFixedStringT<32> rebootStrName;
					
					int nextReboot = pPlayerProgression->GetData( EPP_Reincarnate ) + 1;
					rebootStrName.Format( "@ui_reboot_award_%d", nextReboot );

					g_pGame->GetWarnings()->AddWarning( "Reincarnate", rebootStrName.c_str(), this );
				}
			}
		}
		break;
	case eMPFEC_lobby_private_game:
		{
			if(strcmp(pArgs, "private") == 0)
			{
				g_pGame->GetGameLobby()->SetPrivateGame(true);
			}
			else
			{
				g_pGame->GetGameLobby()->SetPrivateGame(false);
			}
			// Making a new game, select the default variant
			CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
			if (pPlaylistManager)
			{
				pPlaylistManager->ChooseVariant(pPlaylistManager->GetDefaultVariant());
			}
		}
		break;
	case eMPFEC_lobby_changemap:
		{
			CRY_ASSERT(m_lobbyChangeMapName.empty());
			m_lobbyChangeMapName = pArgs;
			
			stack_string  playersMissingDLC = 0;
			CDLCManager*  pDLCManager = g_pGame->GetDLCManager();

			pDLCManager->GetNamesStringOfPlayersMissingDLCsForLevel(pArgs, &playersMissingDLC);

			if (playersMissingDLC.empty())
			{
				CGameLobby *pGameLobby = g_pGame->GetGameLobby();
				if (pGameLobby)
				{
					pGameLobby->ChangeMap(m_lobbyChangeMapName.c_str());
				}
				m_lobbyChangeMapName.clear();

				CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
				pFlashMenu->HandleFSCommand("close_all_groups", "");
			}
			else
			{
				g_pGame->GetWarnings()->AddWarning("DLCServerChangeMapWarning", playersMissingDLC.c_str(), this);
			}
		}
		break;
	case eMPFEC_lobby_changegamemode:
		{
			CryFixedStringT<32> gameRules = "";
			gameRules = CGameLobby::GetValidGameRules(pArgs, false);

			if (!gameRules.empty())
			{
				CGameLobby *pGameLobby = g_pGame->GetGameLobby();
				if (pGameLobby)
				{
					CryFixedStringT<32> levelName = "";
					levelName = CGameLobby::GetValidMapForGameRules(pGameLobby->GetCurrentLevelName(), gameRules, false);
					if (levelName.empty())
					{
						const char *defaultLevelName = GetDefaultLevelName(gameRules.c_str());
						if (defaultLevelName)
						{
							levelName = defaultLevelName;
						}

						levelName = CGameLobby::GetValidMapForGameRules(levelName.c_str(), gameRules, true);
					}

					if (!levelName.empty())
					{
						pGameLobby->ChangeGameRules(gameRules.c_str());
						pGameLobby->ChangeMap(levelName.c_str());

						CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
						if (pPlaylistManager)
						{
							int variantIndex = pPlaylistManager->GetActiveVariantIndex();

							CPlaylistManager::TVariantsPtrVec possibleVariants;
							pPlaylistManager->GetVariantsForGameMode(gameRules.c_str(), possibleVariants);

							bool bCurrentOk = false;
							int numPossibleVariants = possibleVariants.size();
							for (int i = 0; i < numPossibleVariants; ++ i)
							{
								if (possibleVariants[i]->m_id == variantIndex)
								{
									bCurrentOk = true;
									break;
								}
							}
							if (!bCurrentOk)
							{
								variantIndex = pPlaylistManager->GetDefaultVariant();
								pPlaylistManager->ChooseVariant(variantIndex);
							}
						}
					}
				}

				CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
				pFlashMenu->HandleFSCommand("open_group", "game_variant");
			}
			else
			{
				CryLogAlways("Failed to change gamemode gameRules:%s", gameRules.c_str());
			}
		}
		break;
	case eMPFEC_lobby_changevariant:
		{
			int variantType = atoi(pArgs);

			CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
			if (pPlaylistManager && (variantType < pPlaylistManager->GetNumVariants()))
			{
				pPlaylistManager->ChooseVariant(variantType);
			}

			CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
			pFlashMenu->HandleFSCommand("open_group", "game_map");
		}
		break;
	case eMPFEC_lobby_startgame:
		{
			gEnv->pConsole->ExecuteString("gl_StartGame");
		}
		break;
	case eMPFEC_lobby_cycle_map:
		{
			m_cachedCycleDir = atoi(pArgs);
			SkipToAvailableLevel( m_cachedCycleDir, false );
		}
		break;
	case eMPFEC_lobby_chat_message:
		{
#if ENABLE_CHAT_MESSAGES
			if (CGameLobby* pGameLobby = g_pGame->GetGameLobby())
			{
				pGameLobby->SendChatMessage(0, pArgs);
			}
#endif
		}
		break;
	case eMPFEC_mp_highlight_map:
		{
			if (CGameLobby* pGameLobby = g_pGame->GetGameLobby())
			{
				pGameLobby->SendSessionDetailsToFlash(m_pFlashUI, pArgs);
			}
		}
		break;
	case eMPFEC_mp_set_team:
		{
			if (CGameRules *pGameRules = g_pGame->GetGameRules())
			{
				EntityId localActorId = g_pGame->GetIGameFramework()->GetClientActorId();
				int localTeamId = pGameRules->GetTeam(localActorId);

				int teamId = atoi(pArgs);
				if (teamId==0 || teamId!=localTeamId)
				{
					IActor *pClientActor=g_pGame->GetIGameFramework()->GetClientActor();
					if (pClientActor)
					{
						pGameRules->ChangeTeam(pClientActor, teamId, true);
					}
				}
				else
				{
					OnLocalPlayerChangedTeam(teamId); // Call change team in case we're already on correct team and the menus need to progress
				}
			}
		}
		break;
	case eMPFEC_mp_switch_team:
		{
			g_pGame->GetWarnings()->AddWarning("SwitchTeam", this);
		}
		break;
	case eMPFEC_mp_download_dlc:
		{
#if defined(PS3)
			//ask if we're sure to quit the game
			g_pGame->GetWarnings()->AddWarning("DLCCrysisQuitStore", this);
#else
			ShowDownloadDLCScreen();
#endif
		}
		break;
	case eMPFEC_mp_presale:
		{
			g_pGame->GetWarnings()->AddWarning("PresaleWarning", this);
		}
		break;
	case eMPFEC_mp_gotomycrysis:
		{
			g_pGame->GetWarnings()->AddWarning("GotoMyCrysisWarning", this);
		}
		break;
	case eMPFEC_mp_switchuser:
		{
			g_pGame->GetWarnings()->AddWarning("MyCrysisSignout", this);
		}
		break;
	case eMPFEC_mp_mysignup:
		{
			CryLog("Signup here");
		}
		break;
	case eMPFEC_mp_enter_spectator:
		{
			RequestChangeSpectateMode(true);
		}
		break;
	case eMPFEC_mp_leave_spectator:
		{
			RequestChangeSpectateMode(false);
		}
		break;
	case eMPFEC_endgame_start:
		{
			const EntityId clientEntityId = g_pGame->GetClientActorId();
			m_endgameLevelUpSignal.SetSignal(string().Format("PostmatchLevelUp%d", atoi(pArgs)).c_str());
			m_endgameLoopSignal.Stop(clientEntityId);
			m_endgameLoopSignal.SetSignal("Menu_ProgressionBar");
		}
		break;
	case eMPFEC_endgame_progress:
		{
			const EntityId clientEntityId = g_pGame->GetClientActorId();
			if(!m_endgameLoopSignal.IsPlaying())
			{
				m_endgameLoopSignal.Play(clientEntityId);
			}
			
			const float progress =  ((float) atoi(pArgs) / 100.0f);
			m_endgameLoopSignal.SetRtpc(clientEntityId, CAudioSignalPlayer::SRtpcParam::Create("rank" , progress));
		}
		break;
	case eMPFEC_endgame_level:
		{
			const EntityId clientEntityId = g_pGame->GetClientActorId();
			
			m_endgameLevelUpSignal.Stop(clientEntityId);

			CAudioSignalPlayer::SPlaybackParams playbackParams;
			playbackParams.AddRtpc("xprank", (float) atoi(pArgs));
			m_endgameLevelUpSignal.Play(clientEntityId, playbackParams);
		}
		//intentionally missing break
	case eMPFEC_endgame_stop:
		{
			const EntityId clientEntityId = g_pGame->GetClientActorId();
			m_endgameLoopSignal.Stop(clientEntityId);
		}
		break;
		
	case eMPFEC_mp_gamelobby_open_buttons:
		{
			if (m_pFlashUI)
			{
				IFlashVariableObject *pBackButton = NULL;
				FE_FLASHVAROBJ_REG(m_pFlashUI, FRONTEND_SUBSCREEN_PATH_SET("PCButtons.PCBackBtn"), pBackButton);
				pBackButton->SetVisible(false);
				FE_FLASHOBJ_SAFERELEASE(pBackButton);
			}
		}
		break;
	case eMPFEC_mp_gamelobby_close_buttons:
		{
			if (m_pFlashUI)
			{
				IFlashVariableObject *pBackButton = NULL;
				FE_FLASHVAROBJ_REG(m_pFlashUI, FRONTEND_SUBSCREEN_PATH_SET("PCButtons.PCBackBtn"), pBackButton);
				pBackButton->SetVisible(true);
				FE_FLASHOBJ_SAFERELEASE(pBackButton);
			}
		}
		break;

	case eMPFEC_mp_level_list_close:
		{
			if (CGameLobby* pGameLobby = g_pGame->GetGameLobby())
			{
				pGameLobby->ResetLevelOverride();
				pGameLobby->SendSessionDetailsToFlash(m_pFlashUI);
			}
		}
		break;

	case eMPFEC_mp_gamemode_list_open:
		{
			if (CGameLobby* pGameLobby = g_pGame->GetGameLobby())
			{
				pGameLobby->SetChoosingGamemode(true);
				pGameLobby->SendSessionDetailsToFlash(m_pFlashUI);

				if (CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu())
				{
					if ((pFlashMenu->GetCurControlScheme() == eControlScheme_Keyboard) || !pFlashMenu->IsMouseShowing())
					{
						const char *pGameModeName = pGameLobby->GetCurrentGameModeName();

						for (int i = 0; i < (int)CGameLobby::eMPGM_NUM_GAMEMODES; ++ i)
						{
							const char *pName = CGameLobby::GetMPGameModeName(i);
							if (!stricmp(pName, pGameModeName))
							{
								SFlashVarValue args[2] = { 0, i };
								m_pFlashUI->Invoke("highlightButton", args, 2);
								break;
							}
						}
					}
				}
			}
		}
		break;

	case eMPFEC_mp_gamemode_list_close:
	case eMPFEC_mp_variant_list_close:
		{
			if (CGameLobby* pGameLobby = g_pGame->GetGameLobby())
			{
				pGameLobby->SetChoosingGamemode(false);
				pGameLobby->SendSessionDetailsToFlash(m_pFlashUI);
			}
		}
		break;

	case eMPFEC_mp_variant_list_open:
		{
			if (CGameLobby* pGameLobby = g_pGame->GetGameLobby())
			{
				pGameLobby->SetChoosingGamemode(true);
				pGameLobby->SendSessionDetailsToFlash(m_pFlashUI);

				if (CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu())
				{
					if ((pFlashMenu->GetCurControlScheme() == eControlScheme_Keyboard) || !pFlashMenu->IsMouseShowing())
					{
						CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
						if (pPlaylistManager)
						{
							int activeIndex = pPlaylistManager->GetActiveVariantIndex();

							CPlaylistManager::TVariantsPtrVec possibleVariants;
							pPlaylistManager->GetVariantsForGameMode(pGameLobby->GetCurrentGameModeName(), possibleVariants);

							int numPossibleVariants = possibleVariants.size();
							for (int i = 0; i < numPossibleVariants; ++ i)
							{
								if (possibleVariants[i]->m_id == activeIndex)
								{
									SFlashVarValue args[2] = { 0, i };
									m_pFlashUI->Invoke("highlightButton", args, 2);
									break;
								}
							}
						}
					}
				}
			}
		}
		break;

	case eMPFEC_mp_level_list_open:
		{
			if (CGameLobby* pGameLobby = g_pGame->GetGameLobby())
			{
				if (CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu())
				{
					if ((pFlashMenu->GetCurControlScheme() == eControlScheme_Keyboard) || !pFlashMenu->IsMouseShowing())
					{
						int index = CMenuMPLevelList::GetLevelIndex(pGameLobby->GetCurrentLevelName());

						SFlashVarValue args[2] = { 0, index };
						m_pFlashUI->Invoke("highlightButton", args, 2);
					}
				}
			}
		}
		break;

	case eMPFEC_continue_next_screen:
		{
			if (CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu())
			{
				switch (m_currentScreen)
				{
				case eFFES_scoreboard:
					{
						const bool privateGame = ((g_pGame->GetGameLobby() && g_pGame->GetGameLobby()->IsPrivateGame()) || (g_pGame->GetPlaylistManager() && g_pGame->GetPlaylistManager()->IsUsingCustomVariant()));
						if(privateGame)
						{
							pFlashMenu->Execute(CFlashFrontEnd::eFECMD_goto, "endgame_breakdown");	//skip past xp and show aftermatch awards
						}
						else
						{
							pFlashMenu->Execute(CFlashFrontEnd::eFECMD_goto, "endgame_breakdown");	
						}
					}
					break;
				case eFFES_endgame_breakdown:
					{
						if (!strcmp(pArgs, "no_challenges"))
						{
							if (CChallengeManager * pChallengeMgr = g_pGame->GetChallengeManager())
							{
								pChallengeMgr->UIClearShownChallenges();
							}
						}
#if PERSISTANTS_STATS_DEBUG_SCREEN
						if(g_pGameCVars->g_EnablePersistantStatsDebugScreen)
						{
							pFlashMenu->Execute(CFlashFrontEnd::eFECMD_goto, "endgame_debugstats");	
						}
						else
#endif //PERSISTANTS_STATS_DEBUG_SCREEN
						{
							pFlashMenu->Execute(CFlashFrontEnd::eFECMD_gotoPageClearStack, "game_lobby");	
						}	
					}
					break;
#if PERSISTANTS_STATS_DEBUG_SCREEN
				case eFFES_endgame_debugstats:
					{
						pFlashMenu->Execute(CFlashFrontEnd::eFECMD_gotoPageClearStack, "game_lobby");	
					}
					break;
#endif //#if PERSISTANTS_STATS_DEBUG_SCREEN
				};
			}
		}
		break;
	case eMPFEC_unlock_sound:
		{
			string unlockSignal;
			unlockSignal.Format("%sUnlocked", pArgs);
			CAudioSignalPlayer::JustPlay(unlockSignal.c_str(), ZERO);
		}
		break;
	case eMPFEC_mp_quickmatch_start:
		{
			if (CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu())
			{
				CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions();
				if (pProfileOptions && pProfileOptions->HasPendingOptionValues())
				{
					pProfileOptions->FlushPendingOptionValues();
					pProfileOptions->SaveProfile();
				}

				bool bOk = false;

				
				int numGameModes = CGameLobby::eMPGM_NUM_GAMEMODES;
				for (int i = 0; i < numGameModes; ++ i)
				{
					const char *pGameMode = CGameLobby::GetMPGameModeName(i);
					char optionName[64];
					cry_sprintf(optionName, sizeof(optionName), "MP/%s", pGameMode);
					COption *pOption = pProfileOptions->GetOption(optionName);
					if (pOption && !stricmp(pOption->Get().c_str(), "1"))
					{
						bOk = true;
						break;
					}
				}

				if (bOk)
				{
					CGameLobby *pGameLobby = g_pGame->GetGameLobby();
					OnGameSessionAction();
					pGameLobby->StartFindGame();

					pFlashMenu->Execute(CFlashFrontEnd::eFECMD_goto, "game_lobby");	
				}
				else
				{
					g_pGame->GetWarnings()->AddWarning("NoGameModeSelected", NULL);
				}
			}
		}
		break;
	case eMPFEC_pii_accept_tooltip:
		{
			m_pFlashUI->Invoke1("_root.setTooltip", "@mp_pii_accept_tooltip");
		}
		break;
	case eMPFEC_pii_decline_tooltip:
		{
			m_pFlashUI->Invoke1("_root.setTooltip", "@mp_pii_decline_tooltip");
		}
		break;
	case eMPFEC_pii_no_tooltip:
		{
			m_pFlashUI->Invoke1("_root.setTooltip", "");
		}
		break;
	};

	return true;
}

//------------------------------------------------------------------------
void CMPMenuHub::GoToCurrentLobbyServiceScreen()
{
	if (CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu())
	{
		if (const char* screen = GetCurrentLobbyServiceScreen())
		{
			pFlashMenu->Execute(CFlashFrontEnd::eFECMD_gotoPageClearStack, screen);
		}
		else
		{
			CRY_ASSERT_MESSAGE(0, "Calling GoToCurrentLobbyServiceScreen with an invalid service screen");
		}
	}
	else
	{
		CRY_ASSERT_MESSAGE(0, "Calling GoToCurrentLobbyServiceScreen with no menu loaded");
	}
}

//------------------------------------------------------------------------
const char* CMPMenuHub::GetCurrentLobbyServiceScreen() const
{
	const ECryLobbyService lobbyService = gEnv->pNetwork->GetLobby()->GetLobbyServiceType();
	if (lobbyService == eCLS_Online)
	{
		return "play_online";
	}
	else if (lobbyService == eCLS_LAN)
	{
		return "play_lan";
	}
	else
	{
		assert(0);
		return NULL;
	}
}


//------------------------------------------------------------------------
void CMPMenuHub::MutePlayer(int channelId)
{
	if (g_pGameCVars->g_EPD == 2) // no voice in mp rev
	{
		return;
	}

	if (CGameLobby* pGameLobby = g_pGame->GetGameLobby())
	{
		CryUserID playerId = pGameLobby->GetUserIDFromChannelID(channelId);
		if (playerId.IsValid())
		{
			CryUserID localUserId = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetUserID(g_pGame->GetExclusiveControllerDeviceIndex());
			bool isLocal = (playerId == localUserId);
			if (isLocal == false)
			{
				//-- If other player is in the external mute list, always show muted state
				int muteReason = pGameLobby->GetPlayerMuteReason(playerId);
				if ((muteReason & SSessionNames::SSessionName::MUTE_REASON_WRONG_TEAM) == 0)
				{
					if (muteReason & SSessionNames::SSessionName::MUTE_REASON_MANUAL)
					{
						pGameLobby->MutePlayerByChannelId(channelId, false, SSessionNames::SSessionName::MUTE_REASON_MANUAL);
					}
					else
					{
						pGameLobby->MutePlayerByChannelId(channelId, true, SSessionNames::SSessionName::MUTE_REASON_MANUAL);
					}
				}
			}
		}
	}
}

//------------------------------------------------------------------------
void CMPMenuHub::SetupMuteButtons(CryUserID userId, bool bAddPopUpEntry/*=false*/, const char* szAction/*=""*/, const char* szParam/*=""*/)
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	const char* pNavCaption = NULL;
	const char* pPopUpCaption = NULL;
	bool bFailedToAdd = true;

	if (g_pGameCVars->g_EPD != 2) // no voice in mp rev
	{
		CryUserID localUserId = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetUserID(g_pGame->GetExclusiveControllerDeviceIndex());
		bool isLocal = (localUserId.IsValid() && (userId == localUserId));

		if (userId.IsValid() && (isLocal==false))
		{
			if (CGameLobby* pGameLobby = g_pGame->GetGameLobby())
			{
				//-- If other player is in the external mute list, always show muted state
				int muteReason = pGameLobby->GetPlayerMuteReason(userId);
				if ((muteReason & SSessionNames::SSessionName::MUTE_REASON_WRONG_TEAM) == 0)
				{
					if (muteReason & SSessionNames::SSessionName::MUTE_REASON_MANUAL)
					{
						pNavCaption = "@menu_nav_caption_unmute";
						pPopUpCaption = "@menu_popm_unmute";
					}
					else
					{
						pNavCaption = "@menu_nav_caption_mute";
						pPopUpCaption = "@menu_popm_mute";
					}

					bFailedToAdd = false;
				}
			}
		}
	}

	// Add pad button
	if (CPadButtonsDisplay *pPadButtonDisplay = pFlashMenu->GetPadButtonDisplay())
	{
		if (bFailedToAdd)	
		{
			pPadButtonDisplay->AddTemporaryButton("confirm","");
		}
		else if (pNavCaption)
		{
			pPadButtonDisplay->AddTemporaryButton("confirm", pNavCaption);
		}
	}

	// Add menu option
#if FE_POPUPMENU_ENABLED
	if (bAddPopUpEntry && !bFailedToAdd && pPopUpCaption)
	{
		if (CFrontEndPopUpMenu *pPopUpMenu = pFlashMenu->GetPopUpMenu())
		{
			pPopUpMenu->AddEntry(pPopUpCaption, szAction, szParam);
		}
	}
#endif
}

//------------------------------------------------------------------------
void CMPMenuHub::SetupJoinPartyGameButton() // TCR 139
{
#if INVITES_PLATFORM
	if (g_pGameCVars->g_EPD != 2) // no invites in mp rev
	{
	if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
	{
		ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
		ICryLobbyUI *pLobbyUI = pLobby ? gEnv->pNetwork->GetLobby()->GetLobbyUI() : NULL;

		if (pLobbyUI)
		{
#if defined(XENON)
			if (g_pGame->GetCurrentXboxLivePartySize() > 1)
			{
				CryLog("CMPMenuHub::SetupJoinPartyGameButton() adding join party button");
				pPadButtonDisplay->AddTemporaryButton("y", "@menu_nav_caption_join_party_games");
			}
			else
			{
				CryLog("CMPMenuHub::SetupJoinPartyGameButton() removing join party button");
				pPadButtonDisplay->RemoveTemporaryButton("y", true);
			}
#endif
#if defined(PS3)
			pPadButtonDisplay->AddTemporaryButton("y", "@menu_nav_caption_confirm_invites");
#endif
		}
	}
	}
#endif
}

//------------------------------------------------------------------------
void CMPMenuHub::SquadLeaderChanged(CryUserID oldLeaderId, CryUserID newLeaderId)
{
	// If the squad leader has changed, and local player is now in charge then update the main menu to update the buttons
	if ((m_currentScreen==eFFES_play_online) || (m_currentScreen==eFFES_game_lobby))
	{
		if (CSquadManager *pSquadManager = g_pGame->GetSquadManager())
		{
			if (pSquadManager->InSquad() && pSquadManager->InCharge())
			{

				SetupInviteButton();

				if (CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu())
				{
					pFlashMenu->RefreshCurrentScreen();
				}
			}
		}
	}
}

//------------------------------------------------------------------------
void CMPMenuHub::SquadEvent(ISquadEventListener::ESquadEventType eventType)
{
	if ((m_currentScreen==eFFES_play_online) || (m_currentScreen==eFFES_game_lobby))
	{
		bool bRefreshScreen = false;
		if (eventType == ISquadEventListener::eSET_JoinedSquad)
		{
			// If we join a squad we need to update to get restricted buttons
			bRefreshScreen = true;
		}
		else if (eventType == ISquadEventListener::eSET_LeftSquad)
		{
			CSquadManager *pSquadManager = g_pGame->GetSquadManager();
			if (pSquadManager && !pSquadManager->InCharge())
			{
				// If we leave a squad we weren't in charge of, we need to update to get full buttons again
				bRefreshScreen = true;
			}
		}
		else if (eventType == ISquadEventListener::eSET_JoinedNewSession)
		{
			bRefreshScreen = true;
		}

		if (bRefreshScreen)
		{
			SetupInviteButton();

			if (CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu())
			{
				pFlashMenu->RefreshCurrentScreen();
			}
		}
	}
}

//------------------------------------------------------------------------
void CMPMenuHub::PartyUpdate(int members)
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (pFlashMenu->IsMenuActive(CFlashFrontEnd::eFlM_Menu))
	{
		switch (m_currentScreen)
		{
			case eFFES_play_online:
				SetupJoinPartyGameButton();
				// deliberate missing break
			case eFFES_game_lobby: // deliberate fall through
			case eFFES_matchsettings:
			case eFFES_matchsettings_change_gametype:
			case eFFES_matchsettings_change_map:
			{
				SetupInviteButton();
			}
			break;
		};
	}
	else if (pFlashMenu->IsMenuActive(CFlashFrontEnd::eFlM_IngameMenu) && (m_currentScreen == eFFES_main))
	{
		SetupInviteButton();
	}
}

//------------------------------------------------------------------------
void CMPMenuHub::SetupInviteButton()
{
	bool addedButton=false;
#if INVITES_PLATFORM
	if (g_pGameCVars->g_EPD != 2) // no invites in mp rev
	{
	if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
	{
		if (gEnv->pNetwork->GetLobby() && gEnv->pNetwork->GetLobby()->GetLobbyUI())
		{
			if (CGameLobby* pGameLobby = g_pGame->GetGameLobby())
			{
				if (pGameLobby->IsCurrentlyInSession())
				{
					CryLog("CMPMenuHub::SetupInviteButton() is adding the invite friends/party button as we are currently in a session");
					addedButton=true;
					m_bShowingInviteFriendsButton=true;
#if defined(XENON)
					if (g_pGame->GetCurrentXboxLivePartySize() > 1) // Satisfies Xbox TCR 138
					{
						pPadButtonDisplay->AddTemporaryButton("x", "@menu_nav_caption_invite_party");
					}
					else
#endif
					{
						pPadButtonDisplay->AddTemporaryButton("x", "@menu_nav_caption_invite_friends");
					}
				}
			}
		}
		if (!addedButton)			
		{
			CryLog("CMPMenuHub::SetupInviteButton() is removing the invite friends/party button");
			pPadButtonDisplay->RemoveTemporaryButton("x");
			m_bShowingInviteFriendsButton=false;
		}
	}
	}

#endif
}


//------------------------------------------------------------------------
void CMPMenuHub::SetupKickTooltip(const CryUserID userId)
{
	bool bAddKickToolTip = false;
	if (userId.IsValid())
	{
		CryUserID localUserId = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetUserID(g_pGame->GetExclusiveControllerDeviceIndex());
		bool bIsLocalPlayer = (userId == localUserId);

		if (bIsLocalPlayer == false)
		{
			CSquadManager *pSquadManager = g_pGame->GetSquadManager();
			if (pSquadManager != NULL && pSquadManager->InCharge() && pSquadManager->IsSquadMateByUserId(userId))
			{
				bAddKickToolTip = true;
			}
		}
	}

	m_pFlashUI->Invoke1("_root.setTooltip", bAddKickToolTip ? "@menu_nav_caption_kick" : "");
}

//------------------------------------------------------------------------
void CMPMenuHub::SetupAutoMuteButton()
{
	if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
	{
		if (CGameLobby* pGameLobby = g_pGame->GetGameLobby())
		{
			if (g_pGameCVars->g_EPD != 2) // no voice in mp rev
			{
				ICryVoice *pCryVoice = gEnv->pNetwork->GetLobby()->GetVoice();
				if (pCryVoice)
				{
					// No longer shows mute state, only toggle
					pPadButtonDisplay->AddTemporaryButton("y","@menu_nav_caption_automute_toggle");

					return;
				}
			}
		}

		pPadButtonDisplay->AddTemporaryButton("y","");
	}
}

//------------------------------------------------------------------------
void CMPMenuHub::OnHUDEvent(const SHUDEvent& event)
{
	CFlashFrontEnd *flashMenu = g_pGame->GetFlashMenu();
	if (!flashMenu)
		return;

	if (event.eventType == eHUDEvent_ShowHostMigrationScreen)
	{
		m_doDefferedHostMigrationInit = true;
	}
	else if (event.eventType == eHUDEvent_HideHostMigrationScreen)
	{
		m_doDefferedHostMigrationFinish = true;
	}
	//else if (event.eventType == eHUDEvent_HostMigrationOnNewPlayer)
}

	// IGameLobbyEventListener
void CMPMenuHub::SessionChanged(const CrySessionHandle inOldSession, const CrySessionHandle inNewSession)
{
	CryLog("CMPMenuHub::SessionChanged() so we need to refresh our invite buttons");
	SetupInviteButton();
}

//------------------------------------------------------------------------
bool CMPMenuHub::OnWarningReturn(THUDWarningId id, const char* returnValue)
{
	if(id == g_pGame->GetWarnings()->GetWarningId("JoinSession"))
	{
		// Only 1 return value - cancel
		//if(!stricmp(returnValue, "cancel"))
		{
			gEnv->pGame->GetIGameFramework()->ExecuteCommandNextFrame("disconnect");

			if (CGameLobby *pGameLobby = g_pGame->GetGameLobby())
			{
				pGameLobby->CancelSessionInit();
			}
		}
	}
	else if (id == g_pGame->GetWarnings()->GetWarningId("CreateSession"))
	{
		// Only 1 return value - cancel
		gEnv->pGame->GetIGameFramework()->ExecuteCommandNextFrame("disconnect");

		if (CGameLobby *pGameLobby = g_pGame->GetGameLobby())
		{
			pGameLobby->CancelSessionInit();
		}
	}
	else if (id == g_pGame->GetWarnings()->GetWarningId("LeaveGameLobby"))
	{
		if(stricmp(returnValue, "yes")==0)
		{
			CGameLobby *pGameLobby = g_pGame->GetGameLobby();

			if (m_currentScreen == eFFES_game_lobby)
			{
				//Leave the session
				g_pGame->GetProfileOptions()->SaveProfile(ePR_All);

				GoToCurrentLobbyServiceScreen();

				CGameLobbyManager* pGameLobbyManager = g_pGame->GetGameLobbyManager();
				if (pGameLobbyManager)
				{
					pGameLobbyManager->LeaveGameSession(CGameLobbyManager::eLSR_Menu);
				}
			}
		}
	}
	else if (id == g_pGame->GetWarnings()->GetWarningId("LeaveGameLobbySquadLeader"))
	{
		if (stricmp(returnValue, "take_squad")==0)
		{
			CGameLobby *pGameLobby = g_pGame->GetGameLobby();

			if (m_currentScreen == eFFES_game_lobby)
			{
				//Leave the session
				g_pGame->GetProfileOptions()->SaveProfile(ePR_All);

				GoToCurrentLobbyServiceScreen();

				CGameLobbyManager* pGameLobbyManager = g_pGame->GetGameLobbyManager();
				if (pGameLobbyManager)
				{
					pGameLobbyManager->LeaveGameSession(CGameLobbyManager::eLSR_Menu);
				}
			}
		}
		else if (stricmp(returnValue, "leave_squad")==0)
		{
			if (m_currentScreen == eFFES_game_lobby)
			{
				// Leave the squad, then the game to leave the squad behind
				CSquadManager *pSquadManager = g_pGame->GetSquadManager();
				if (pSquadManager)
				{
					pSquadManager->RequestLeaveSquadThenGame(CGameLobbyManager::eLSR_Menu);
				}
			}
		}
	}
	else if ((id == g_pGame->GetWarnings()->GetWarningId("LeaveOnlineSquad")) || (id == g_pGame->GetWarnings()->GetWarningId("LeaveMultiplayer")))
	{
		if(stricmp(returnValue, "yes")==0)
		{
			if ((m_currentScreen == eFFES_play_online)||(m_currentScreen == eFFES_play_lan))
			{
				if (g_pGameCVars->g_multiplayerModeOnly)
				{
					g_pGame->GetFlashMenu()->Execute(CFlashFrontEnd::eFECMD_gotoPageClearStack, "splashscreen");
				}
				else
				{
					CErrorHandling *pErrorHandling = CErrorHandling::GetInstance();
					if (pErrorHandling)
					{
						pErrorHandling->OnLeaveMultiplayer(CErrorHandling::eEMR_Menu);
					}
					g_pGame->GetFlashMenu()->Execute(CFlashFrontEnd::eFECMD_switch_game, "singleplayer");
				}
			}
		}
	}
	else if(id == g_pGame->GetWarnings()->GetWarningId("EquipmentLoadoutRename"))
	{
		if(returnValue && returnValue[0] && strcmp(returnValue, "*cancel*"))
		{
			if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
			{
				if (m_currentScreen==eFFES_equipment_select)
				{
					if (pEquipmentLoadout->RenameCurrentHighlightPackage(m_pFlashUI, returnValue))
					{
#if LOADOUT_USES_ONLINE_PROFILE
						pEquipmentLoadout->SaveToOnlineProfile();
#endif
						if (CFlashFrontEnd *flashMenu = g_pGame->GetFlashMenu())
						{
							flashMenu->RefreshCurrentScreen();
						}
					}
				}
				else if (m_currentScreen==eFFES_equipment_customize)
				{
					pEquipmentLoadout->RenameCurrentCustomizePackage(m_pFlashUI, returnValue);
				}
			}
		}
	}
	else if(id == g_pGame->GetWarnings()->GetWarningId("EquipmentLoadoutResetDefault"))
	{
		if(returnValue && returnValue[0] && strcmp(returnValue, "reset")==0 && m_currentScreen==eFFES_equipment_customize)
		{
			if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
			{
				pEquipmentLoadout->SetDefaultLoadout(m_pFlashUI);
			}
		}
	}
	else if(id == g_pGame->GetWarnings()->GetWarningId("ServerListPassword"))
	{
		if(returnValue && returnValue[0] && strcmp(returnValue, "*cancel*") && m_currentScreen==eFFES_lobby_browser)
		{
			ICVar *pCVar = gEnv->pConsole->GetCVar("sv_password");
			if (pCVar)
			{
				pCVar->Set(returnValue);
			}
			
			int currentServerIdx = m_pServerList->GetCurrentConnectToServer();
			const CUIServerList::SServerInfo *serverInfo = m_pServerList->GetServerInfo(currentServerIdx);
			if (serverInfo && (serverInfo->m_sessionId!=CrySessionInvalidID) && g_pGame->GetGameLobby())
			{
				OnGameSessionAction();
				g_pGame->GetGameLobby()->JoinServer(serverInfo->m_sessionId, serverInfo->m_hostName.c_str(), false);
			}
		}
	}
	else if(id == g_pGame->GetWarnings()->GetWarningId("ConnectionFailed") ||
					id == g_pGame->GetWarnings()->GetWarningId("Disconnect") ||
					id == g_pGame->GetWarnings()->GetWarningId("LobbyError")	)
	{
		ClearLoadingScreen();
	}
	else if(id == g_pGame->GetWarnings()->GetWarningId("Reincarnate"))
	{
		if(stricmp(returnValue, "yes")==0)
		{
			g_pGame->GetWarnings()->AddWarning("Reincarnate2", this);
		}
	}
	else if(id == g_pGame->GetWarnings()->GetWarningId("Reincarnate2"))
	{
		if(stricmp(returnValue, "yes")==0)
		{
			if (CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance())
			{
				pPlayerProgression->Reincarnate();
				
				if (CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu())
				{
					pFlashMenu->Execute(CFlashFrontEnd::eFECMD_goto, "reincarnate");	
				}
			}
		}
	}
	else if(id == g_pGame->GetWarnings()->GetWarningId("EquipmentLoadoutUnlockLoadout"))
	{
		bool bUnlockEquip = stricmp(returnValue, "yesAndEquip")==0;
		bool bUnlock = stricmp(returnValue, "yes")==0;
		if(bUnlockEquip || bUnlock)
		{
			if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
			{
				int unlockPack = pEquipmentLoadout->GetPackageToBeUnlocked();
				if (pEquipmentLoadout->TokenUnlockPackage())
				{
					pEquipmentLoadout->InitializeLoadoutPage(m_pFlashUI, (m_preGameState != ePGS_ShowingEquipmentScreen)); // Re-init

					if (bUnlockEquip)
					{
						CryFixedStringT<8> packId;
						packId.Format("%d", unlockPack);
						HandleCommand(eMPFEC_equipment_set_pack, packId.c_str(), NULL);
					}
				}
			}
		}
	}
	else if(id == g_pGame->GetWarnings()->GetWarningId("EquipmentLoadoutUnlockItem"))
	{
		bool bUnlockEquip = stricmp(returnValue, "yesAndEquip")==0;
		bool bUnlock = stricmp(returnValue, "yes")==0;
		if(bUnlockEquip || bUnlock)
		{
			if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
			{
				int itemId = pEquipmentLoadout->GetTokenUnlockItem();
				if (pEquipmentLoadout->TokenUnlockItem())
				{
					m_bUnlockedLoadoutItem = true;

					SFlashVarValue pArgs[] = { itemId, bUnlockEquip };
					m_pFlashUI->Invoke(FRONTEND_SUBSCREEN_PATH_SET("UnlockItemAndRefreshItemSelectDialog"), pArgs, 2);
				}
			}
		}
	}
	else if(id == g_pGame->GetWarnings()->GetWarningId("SwitchTeam"))
	{
		if(stricmp(returnValue, "yes")==0)
		{
			if (CGameRules *pGameRules = g_pGame->GetGameRules())
			{
				EntityId localActorId = g_pGame->GetIGameFramework()->GetClientActorId();
				int localTeamId = pGameRules->GetTeam(localActorId);

				if (localTeamId)
				{
					int otherTeamId = pGameRules->GetEnemyTeamId(localTeamId);

					IActor *pClientActor=g_pGame->GetIGameFramework()->GetClientActor();
					if (pClientActor)
					{
						pGameRules->ChangeTeam(pClientActor, otherTeamId, false);
					}
				}
			}
		}

		CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
		if(pFlashMenu != NULL && pFlashMenu->IsMenuActive())
		{
			pFlashMenu->Schedule(eSchedule_Clear);
		}
	}
	else if(id == g_pGame->GetWarnings()->GetWarningId("DLCServerChangeMapWarning"))
	{
		if(stricmp(returnValue, "yes")==0)
		{
			CRY_ASSERT(!m_lobbyChangeMapName.empty());
			CGameLobby *pGameLobby = g_pGame->GetGameLobby();
			if (pGameLobby)
			{
				pGameLobby->ChangeMap(m_lobbyChangeMapName.c_str());
			}
			m_lobbyChangeMapName.clear();

			CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
			pFlashMenu->HandleFSCommand("close_all_groups", "");
		}
		else
		{
			SkipToAvailableLevel( m_cachedCycleDir, true );
		}
	}
	else if(id == g_pGame->GetWarnings()->GetWarningId("PendingApply"))
	{
		const bool apply = (stricmp(returnValue, "apply")==0);
		const bool cancel = (stricmp(returnValue, "cancel")==0);
		if(!cancel)
		{
			CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
			pFlashFrontEnd->GetKeyBindings()->FlushChanges(apply);
			if(apply)
			{
				g_pGame->GetProfileOptions()->FlushPendingOptionValues();
			}
			else
			{
				g_pGame->GetProfileOptions()->ClearPendingOptionValues();
			}

#ifndef _RELEASE
			IPlayerProfileManager *pProfileMan = gEnv->pGame->GetIGameFramework()->GetIPlayerProfileManager();
			if (gEnv->bMultiplayer && pProfileMan != NULL && !pFlashFrontEnd->IsGameActive() && !pProfileMan->CanProcessOnlineAttributes())
			{
				CRY_ASSERT_MESSAGE(0, "Set to not process online stats by we're not in a game.. it has not correctly allowed it after leaving a game. See SetCanProcessOnlineAttributes()");
			}
#endif

			g_pGame->GetProfileOptions()->SaveProfile(ePR_All);
		}
		g_pGame->GetFlashMenu()->ScreenBack();
	}
	else if(id == g_pGame->GetWarnings()->GetWarningId("PresaleWarning"))
	{
		if(stricmp(returnValue, "exit")==0)
		{
			IGameFramework *pFramework = g_pGame->GetIGameFramework();
			if(pFramework)
			{
				pFramework->ShowPageInBrowser(g_pGameCVars->g_presaleURL->GetString());
				gEnv->pSystem->Quit();
			}
		}
	}
	else if(id == g_pGame->GetWarnings()->GetWarningId("GotoMyCrysisWarning"))
	{
		if(stricmp(returnValue, "yes")==0)
		{
			IGameFramework *pFramework = g_pGame->GetIGameFramework();
			if(pFramework)
			{
				pFramework->ShowPageInBrowser("http://www.mycrysis.com/");
			}
		}
	}
	else if(id == g_pGame->GetWarnings()->GetWarningId("MyCrysisSignout"))
	{
		if(stricmp(returnValue, "yes")==0)
		{
			CGameLobbyManager *pLobbyManager = g_pGame->GetGameLobbyManager();
			if(pLobbyManager)
			{
				pLobbyManager->DoUserSignOut();
			}
		}
	}
#if defined(PS3)
	else 	if(id == g_pGame->GetWarnings()->GetWarningId("DLCCrysisQuitStore"))
	{
		if(returnValue && returnValue[0] && strcmpi(returnValue, "yes") == 0)
		{
			ShowDownloadDLCScreen();
		}
	}
#endif
	else if(id == g_pGame->GetWarnings()->GetWarningId("SignInFailedCouldNotConnect"))
	{
		g_pGame->GetFlashMenu()->Execute(CFlashFrontEnd::eFECMD_switch_game, (g_pGameCVars->g_multiplayerModeOnly==0)?"singleplayer":"multiplayer");
	}
	return true;
}

//------------------------------------------------------------------------
void CMPMenuHub::OnLocalPlayerChangedTeam(int newTeamId)
{
	CGameRules *pGameRules = g_pGame->GetGameRules();
	IGameRulesTeamsModule *teamModule = pGameRules ? pGameRules->GetTeamsModule() : NULL;
	
	if (newTeamId!=0 || !teamModule)
	{
		CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
		if(pFlashMenu != NULL && pFlashMenu->IsMenuActive())
		{
			if (m_preGameState == ePGS_PickingTeam)
			{
				if (g_pGameCVars->g_enableInitialLoadoutScreen)
				{
					m_preGameState = ePGS_ShowingEquipmentScreen;

					pFlashMenu->Execute(CFlashFrontEnd::eFECMD_goto, CMenuScreen::GetScreenNameByType(eFFES_equipment_select));
				}
				else
				{
					if (pGameRules)
					{
						m_preGameState = ePGS_SentLoadout;

						pGameRules->SetPendingLoadoutChange();
						pFlashMenu->Schedule(eSchedule_Clear);
					}
				}
			}
			else if (m_currentScreen == eFFES_choose_team)
			{
				pFlashMenu->Schedule(eSchedule_Clear);
			}
		}
	}
}

//------------------------------------------------------------------------
void CMPMenuHub::UpdateOnlineScreen(const EFlashFrontEndScreens screen)
{
	SetupJoinPartyGameButton();
	SetupInviteButton();

	CFlashFrontEnd *flashMenu = g_pGame->GetFlashMenu();
	if (flashMenu != NULL && !flashMenu->IsGameActive())
	{
		if (CGameBrowser *pGameBrowser = g_pGame->GetGameBrowser())
		{
			UpdateNatType(pGameBrowser->GetNatTypeString());
		}
	}

	m_shouldShowDogtag = true;
}


//------------------------------------------------------------------------
const char* CMPMenuHub::GetDefaultLevelName(const char *gamemode)
{
	if (gamemode)
	{
		if (CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions())
		{
			CryFixedStringT<32> profilePath;
			profilePath.Format("MP/Options/%s/DefaultMap", gamemode);
			if (pProfileOptions->IsOption(profilePath.c_str()))
			{
				return pProfileOptions->GetOptionValue(profilePath.c_str()).c_str();
			}
		}
	}

	return 0;
}

//------------------------------------------------------------------------
void CMPMenuHub::OnWarningRemoved(THUDWarningId id)
{
	if((id == g_pGame->GetWarnings()->GetWarningId("JoinSession")) || (id == g_pGame->GetWarnings()->GetWarningId("CreateSession")))
	{
		m_bLoadingDialog = false;
	}
}

//------------------------------------------------------------------------
void CMPMenuHub::UpdateAutoMute()
{
	if ((m_currentScreen == eFFES_game_lobby) || (m_currentScreen == eFFES_scoreboard))
	{
		CFlashFrontEnd *flashMenu = g_pGame->GetFlashMenu();
		if (flashMenu)
		{
			const char* pAutoMuteString = "";

			if (CGameLobby* pGameLobby = g_pGame->GetGameLobby())
			{
					ICryVoice *pCryVoice = gEnv->pNetwork->GetLobby()->GetVoice();
					if (pCryVoice)
					{
						ELobbyAutomaticVOIPType autoMuteType = pGameLobby->GetVOIPAutoMutingType();

						switch (autoMuteType)
						{
						case (int)eLAVT_off:
							pAutoMuteString = "@menu_nav_caption_automute_off";
							break;
						case (int)eLAVT_allButParty:
							pAutoMuteString = "@menu_nav_caption_automute_squad";
							break;
						case (int)eLAVT_all:
							pAutoMuteString = "@menu_nav_caption_automute_all";
							break;
						};
					}
				}

			m_pFlashUI->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("UpdateAutoMute"), pAutoMuteString);
		}
	}
}

//------------------------------------------------------------------------
void CMPMenuHub::UpdateNatType(const char* natType)
{
	if ((m_currentScreen == eFFES_play_online) || (m_currentScreen == eFFES_play_lan) || (m_currentScreen == eFFES_game_lobby))
	{
		CFlashFrontEnd *flashMenu = g_pGame->GetFlashMenu();
		if (flashMenu != NULL && !flashMenu->IsGameActive())
		{
			m_pFlashUI->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("setNatType"),natType);
		}
	}
}

//------------------------------------------------------------------------
// Trigger a join search.
void CMPMenuHub::JoinServer(int serverIdx, bool joinAsSpectator)
{
	if (m_pServerList)
	{
		const CUIServerList::SServerInfo *serverInfo = m_pServerList->GetServerInfo(serverIdx);
		if (serverInfo != NULL && (serverInfo->m_sessionId!=CrySessionInvalidID) && g_pGame->GetGameLobby())
		{
#ifndef _RELEASE
			if(joinAsSpectator && serverInfo->m_maxSpectators <= serverInfo->m_numSpectators)
			{
				CRY_ASSERT_MESSAGE(false, "CMPMenuHub::JoinServer - trying to join as spectator but no spectate spots available. Probably shouldn't have gotten this far.");
			}
#endif //_RELEASE

			OnGameSessionAction();

			if (serverInfo->m_reqPassword)
			{
				m_pServerList->SetCurrentConnectToServer(serverIdx);
				g_pGame->GetWarnings()->AddInputFieldWarning("ServerListPassword", this, 24, NULL, NULL, true);
			}
			else
			{
				g_pGame->GetGameLobby()->JoinServer(serverInfo->m_sessionId, serverInfo->m_hostName.c_str(), false);
			}
		}
	}
}

//------------------------------------------------------------------------
void CMPMenuHub::AddServer(CUIServerList::EServerListDisplayType serverType, const CUIServerList::SServerInfo &serverInfo)
{
	if (m_pServerList)
	{
		m_pServerList->AddServer(serverType, serverInfo, m_pFlashUI);	
	}
}

//------------------------------------------------------------------------
void CMPMenuHub::ServerRequiresPassword( CrySessionID sessionId )
{
	if (m_pServerList)
	{
		m_pServerList->ServerRequiresPassword(sessionId, m_pFlashUI);	
	}
}

//------------------------------------------------------------------------
void CMPMenuHub::StartSearching(CUIServerList::EServerListDisplayType searchType)
{
	if (m_pFlashUI && m_pServerList && m_currentScreen == eFFES_lobby_browser)
	{
		m_pServerList->StartSearching(searchType, m_pFlashUI);
	}
}

//------------------------------------------------------------------------
void CMPMenuHub::SearchComplete(CUIServerList::EServerListDisplayType searchType)
{
	if (m_pFlashUI && m_pServerList && m_currentScreen == eFFES_lobby_browser)
	{
		m_pServerList->SearchComplete(searchType, m_pFlashUI);
	}
	CCCPOINT(GameLobby_UpdateComplete);
}

//------------------------------------------------------------------------
void CMPMenuHub::StopServerListUpdate()
{
}

//------------------------------------------------------------------------
void CMPMenuHub::ShowLoadingDialog(const char *dialogName, const char *param/* = NULL*/)
{
	g_pGame->GetWarnings()->AddWarning(dialogName, param, this);
	m_bLoadingDialog = true;
}

//------------------------------------------------------------------------
void CMPMenuHub::HideLoadingDialog(const char *dialogName)
{
	g_pGame->GetWarnings()->RemoveWarning(dialogName);
	m_bLoadingDialog = false;
}

//------------------------------------------------------------------------
void CMPMenuHub::Disconnected(int value)
{
	FE_LOG("MPMenuHub::Disconnected %d", value);
	
	CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();
	if(pFlashFrontEnd->IsLoading())
	{
		if(!gEnv->bServer)
		{
			ClearLoadingScreen();
			OnLoadingError(NULL, NULL);

			CErrorHandling::GetInstance()->OnNubDisconnect((EDisconnectionCause) value);
		}

		return;
	}
}

//------------------------------------------------------------------------
void CMPMenuHub::ConnectionFailed()
{
	CGameLobbyManager* pGameLobbyManager=g_pGame->GetGameLobbyManager();
	bool bShowErrorDialog = !pGameLobbyManager || pGameLobbyManager->HaveActiveLobby();

	FE_LOG("CMPMenuHub::ConnectionFailed() showErrorDialog %d", bShowErrorDialog);

	CErrorHandling *pErrorHandling = CErrorHandling::GetInstance();
	if (pErrorHandling)
	{
		pErrorHandling->OnNonFatalError(CErrorHandling::eNFE_HostMigrationFailed, bShowErrorDialog);
	}
	SetConnectionFailed(true);
}

//------------------------------------------------------------------------
void CMPMenuHub::InitHostMigration()
{
	if (m_pScoreboard)
	{
		m_pScoreboard->StoreCurrentScoreboard(false);
	}

	CFlashFrontEnd *flashMenu = g_pGame->GetFlashMenu();
	if (flashMenu->IsMenuLoaded()) // If menu is already open, clear it
	{
		flashMenu->Clear();
	}

	m_bHostMigrating = true;
	flashMenu->SetBlockClose(true);
	flashMenu->Initialize(CFlashFrontEnd::eFlM_Scoreboard, eFFES_scoreboard);
}

//------------------------------------------------------------------------
void CMPMenuHub::UpdateHostMigrationState()
{
	if (m_pFlashUI && m_currentScreen == eFFES_scoreboard)
	{
		int secs = int(floor(g_pGame->GetRemainingHostMigrationTimeoutTime()));

		IFlashVariableObject* pMigrationTimer = NULL;
		FE_FLASHVAROBJ_REG(m_pFlashUI, FRONTEND_SUBSCREEN_PATH_SET("Root.HostMigration.MigrationTimer"), pMigrationTimer);
		pMigrationTimer->SetText(GetTimeString((float)secs, false));
		FE_FLASHOBJ_SAFERELEASE(pMigrationTimer);
	}
}

//------------------------------------------------------------------------
void CMPMenuHub::FinishHostMigration()
{
	m_bHostMigrating = false;

	if (m_pScoreboard && m_pScoreboard->ShowGameLobbyEndGame()==false)
	{
		m_pScoreboard->ClearLastMatchResults();
	}

	CFlashFrontEnd *flashMenu = g_pGame->GetFlashMenu();
	if (flashMenu->IsMenuLoaded())
	{
#if defined(PS3)
		const THUDWarningId  exceptions[] = { g_pGame->GetWarnings()->GetWarningId("ControllerDisconnect") };
		flashMenu->ScheduleClearWithWarningExceptions(exceptions, ARRAY_COUNT(exceptions));
#else
		flashMenu->Schedule(eSchedule_Clear);
#endif
	}

	flashMenu->SetBlockClose(false);
}

//------------------------------------------------------------------------
void CMPMenuHub::OnLoadingStart()
{
	m_preGameState = ePGS_Done;

	if(g_pGameCVars->g_spectatorOnly)
	{
		m_onLoadingComplete = g_pGameCVars->g_enableInitialLoadoutScreen ? eMPMOLC_delay_loadout : eMPMOLC_skip_loadout;
	}
	else if ((g_pGameCVars->g_autoAssignTeams == 0) && g_pGame->GetGameLobby()->UseLobbyTeamBalancing())
	{
		m_onLoadingComplete = eMPMOLC_initial_team;
	}
	else if (g_pGameCVars->g_enableInitialLoadoutScreen)
	{
		m_onLoadingComplete = eMPMOLC_initial_loadout;
	}
	else
	{
		m_onLoadingComplete = eMPMOLC_skip_loadout;
	}

	if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
	{
		pEquipmentLoadout->SetHasPreGameLoadoutSent(false);
	}
	
	if(!g_pGameCVars->g_flashrenderingduringloading)
	{
		bool firstLoad = (!g_pGame->GetGameLobby() || (g_pGame->GetGameLobby()->GetState() == eLS_PreGame));
		if (firstLoad)
		{
			CGameLobby *pGameLobby = g_pGame->GetGameLobby();
			if(pGameLobby)
			{
				const char *hintStr=GetLoadingHintForGameMode();
				const char *localisedHintStr=CHUDUtils::LocalizeString(hintStr);
				IFlashVariableObject *pHintText = NULL;

				FE_FLASHVAROBJ_REG(m_pFlashUI, "_root.MPHintText", pHintText);
				pHintText->SetText(hintStr);
				FE_FLASHOBJ_SAFERELEASE(pHintText);
			}
		}
	}
}

//------------------------------------------------------------------------
void CMPMenuHub::OnLoadingFinished(const bool intoGame)
{
	FE_LOG("CMPMenuHub::OnLoadingFinished");

	if(intoGame)
	{
		CGameRules *pGameRules = g_pGame->GetGameRules();
		if (m_onLoadingComplete == eMPMOLC_initial_team) // Don't show team select screen if not a team game
		{
			if (pGameRules != NULL && (pGameRules->GetTeamCount()<2))
			{
				m_onLoadingComplete = g_pGameCVars->g_enableInitialLoadoutScreen ? eMPMOLC_initial_loadout : eMPMOLC_skip_loadout;
			}
		}

		CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
		if (pFlashMenu)
		{
			switch(m_onLoadingComplete)
			{
			case eMPMOLC_initial_team:
				{
					FE_LOG("[MPMenuHub] initial team select");

					m_preGameState = ePGS_PickingTeam;

					pFlashMenu->Initialize(CFlashFrontEnd::eFlM_IngameMenu, eFFES_choose_team);
					pFlashMenu->ScheduleDrawBlackQuad();
					pFlashMenu->SetBlockClose(true);
					break;
				}

			case eMPMOLC_initial_loadout:
				{
					// If we are in the intro state, the intro will take care of triggering 'EnterPreGameStateShowingEquipmentScreen()' itself at the correct time when the intro.
					if(pGameRules)
					{
						IGameRulesStateModule *pStateModule = pGameRules->GetStateModule();
						if (!pGameRules->IsIntroSequenceRegistered() || pStateModule && pStateModule->GetGameState() != IGameRulesStateModule::EGRS_Intro)
						{
							EnterPreGameStateShowingEquipmentScreen();
						}
						else
						{
							// Delay the loadout for now
							FE_LOG("[MPMenuHub] delay loadout - Intro pending");
							pFlashMenu->Schedule(eSchedule_Clear);
							break;
						}
					}
					break;
				}

			case eMPMOLC_skip_loadout:
				{
					FE_LOG("[MPMenuHub] skip loadout");

					if (pGameRules)
					{
						m_preGameState = ePGS_SentLoadout;
						pGameRules->SetPendingLoadoutChange();
						pFlashMenu->Schedule(eSchedule_Clear);
					}
					break;
				}

			case eMPMOLC_delay_loadout:
				{
					FE_LOG("[MPMenuHub] delay loadout");
					pFlashMenu->Schedule(eSchedule_Clear);
					break;
				}

			default:
				{
					CRY_ASSERT_MESSAGE(0, "[MPMenuHub] unknown on loading complete state");
					break;
				}
			} // m_onLoadingComplete

			if(g_pGameCVars->g_flashrenderingduringloading)
			{
				// need to clear the video away, we're done now
				CFrontEndVideo *pVideo = pFlashMenu->GetVideo();
				if(pVideo != NULL && pVideo->IsPlaying())
				{
					pVideo->SkipVideo();
				}
			}

		}	// pFlashMenu
	}

	m_onLoadingComplete = eMPMOLC_uninitialised;
}

void CMPMenuHub::ClearEquipmentScreen()
{
	m_preGameState = ePGS_Done;
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	pFlashMenu->Schedule(eSchedule_Clear);
}

void CMPMenuHub::OnLoadingError(ILevelInfo *pLevel, const char *error)
{
	m_onLoadingComplete = eMPMOLC_uninitialised;

	// OnLoadingError does not always fire on the client, the disconnect however will call this,
	// so set loading to false here
	CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();
	pFlashFrontEnd->SetLoading(false);
}

void CMPMenuHub::ClearLoadingScreen()
{
	FE_LOG("CMPMenuHub::ClearLoadingScreen");

	// get rid of the loading screen if its up when disconnecting
	CFlashFrontEnd *pFFE = g_pGame->GetFlashMenu();
	if(pFFE != NULL && pFFE->IsMenuActive(CFlashFrontEnd::eFlM_LoadingScreen))
	{
		FE_LOG("Clearing loading screen");
		pFFE->Schedule(eSchedule_Clear);
	}
}

void CMPMenuHub::OnGameSessionAction()
{
	CSquadManager* pSquadManager = g_pGame->GetSquadManager();
	if(pSquadManager != NULL && pSquadManager->HaveSquadMates() && !pSquadManager->InCharge())
	{
		FE_LOG("CMPMenuHub::OnGameSessionAction() - we're a client in a squad but we're trying to change game session, leave the squad");
		g_pGame->GetWarnings()->AddWarning("LeaveSquad", this);
		pSquadManager->RequestLeaveSquad();
	}
}

void CMPMenuHub::GoToPlayerProfileScreen(const CryUserID & userID, const CryFixedStringT<CRYLOBBY_USER_NAME_LENGTH> & name, const CDogtag::STagInfo &dogtagInfo)
{
	CFlashFrontEnd *pFFE = g_pGame->GetFlashMenu();
	m_localPlayerProfile = false;
	m_playerProfileUserID = userID;
	m_playerProfileName = name;
	m_playerProfileDogtagInfo = dogtagInfo;
	pFFE->Execute(CFlashFrontEnd::eFECMD_goto, CMenuScreen::GetScreenNameByType(eFFES_player_profile));
}

void CMPMenuHub::GoToPlayerProfileScreenLocalPlayer(const CryFixedStringT<CRYLOBBY_USER_NAME_LENGTH> & name)
{
	CFlashFrontEnd *pFFE = g_pGame->GetFlashMenu();
	m_localPlayerProfile = true;
	m_playerProfileName = name;
	pFFE->Execute(CFlashFrontEnd::eFECMD_goto, CMenuScreen::GetScreenNameByType(eFFES_player_profile_local));
}

//------------------------------------------------------------------------
void CMPMenuHub::ShowLocalDogtag()
{
	if (m_shouldShowDogtag && m_dogTagFlash.HasInited())
	{
		CDogTagProgression::GetInstance()->GetClientDogtagInfo(m_localDogTagInfo);
		m_dogTagFlash.ShowDogtag(m_localDogTagInfo);
		m_showingLocalDogtag = true;
	}
}

//------------------------------------------------------------------------
bool CMPMenuHub::ShowDogtagForScreen(const CFlashFrontEnd::EFlashMenus menu, const EFlashFrontEndScreens screen) const
{
	if (menu == CFlashFrontEnd::eFlM_Menu)
	{
		switch(screen)
		{
			case eFFES_play_online:	// deliberate fall throughs
			case eFFES_game_lobby:
			case eFFES_leaderboards:
				return true;
			default:
				return false;
		};
	}

	return false;
}


const char* CMPMenuHub::GetBackgroundLoadingImage(CryFixedStringT<128> *outBgLoadImg)
{
#if defined(XENON) || defined(PS3)
	outBgLoadImg->Format("Textures/FrontEnd/MP_BG_720.dds");
#else
	outBgLoadImg->Format("Textures/FrontEnd/MP_BG.dds"); // 1080p versions for pc
#endif

	return outBgLoadImg->c_str();
}

void CMPMenuHub::RegisterForHUDEvents()
{
	CHUDEventDispatcher::AddHUDEventListener(this,"ShowHostMigrationScreen");
	CHUDEventDispatcher::AddHUDEventListener(this,"HideHostMigrationScreen");
	m_pScoreboard->RegisterForHUDEvents();
	//CHUDEventDispatcher::AddHUDEventListener(this,"HostMigrationOnNewPlayer");
};

void CMPMenuHub::UnregisterForHUDEvents()
{
	CHUDEventDispatcher::RemoveHUDEventListener(this);
	m_pScoreboard->UnregisterForHUDEvents();
}

const char* CMPMenuHub::GetLoadingHintForGameMode()
{
	CGameLobby *pGameLobby = g_pGame->GetGameLobby();
	if(pGameLobby)
	{
		const char *gameModeName = pGameLobby->GetCurrentGameModeName();

#if !defined(_RELEASE)
		if(gameModeName != NULL && gameModeName[0] != '\0' && !strcmp(gameModeName, "Unknown"))
		{
			gameModeName = "TeamInstantAction"; // HACK so we don't show invalid hint, need a proper transition screen for init game type
		}
#endif

		return m_loadingHints.GetLoadingHintForGameMode(gameModeName);
	}

#ifdef _RELEASE
	return "No valid hint string";
#else
	return "";
#endif
}

const char* CMPMenuHub::GetBGImageForGameMode() const
{
	CGameLobby *pGameLobby = g_pGame->GetGameLobby();
	if(pGameLobby)
	{
		const char *gameModeName = pGameLobby->GetCurrentGameModeName();
		return m_loadingHints.GetBGImgForGameMode(gameModeName);
	}
	return "";
}

void CMPMenuHub::GetGeneralLoadingHint(CryFixedStringT<64> &hintStr)
{
	m_loadingHints.GetGeneralLoadingHint(hintStr);
}

void CMPMenuHub::ShowDownloadDLCScreen()
{
	ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
	ICryLobbyService *pLobbyService = pLobby ? pLobby->GetLobbyService(eCLS_Online) : NULL;
	ICryLobbyUI *pLobbyUI = pLobbyService ? pLobbyService->GetLobbyUI() : NULL;
	if(pLobbyUI)
	{
		uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
		CryLobbyTaskID Tid = CryLobbyInvalidTaskID;
		ECryLobbyError error = pLobbyUI->ShowOnlineRetailBrowser(userIndex, &Tid, NULL, NULL);
		if (error!=eCLE_Success)
		{
			FE_LOG("ShowOnlineRetailBrowser Error:%d", (int)error);
		}
	}
}

void CMPMenuHub::GetGameModeRules(const char* inGameModeName, CMPLoadingHints::TGameModeRules &gameModeRules)
{
	m_loadingHints.GetRulesForGameMode(inGameModeName, gameModeRules);
}

void CMPMenuHub::CacheLoadingInfo()
{
	if( CGameLobby *pGameLobby = g_pGame->GetGameLobby() )
	{
		pGameLobby->GetLocalUserDisplayName(m_cachedMPLoadingInfo.m_playerNameString);
		m_cachedMPLoadingInfo.m_currentSessionName = pGameLobby->GetSessionName();
#if USE_BLAZE_PC
		if( SDetailedServerInfo *pServerInfo = pGameLobby->GetDetailedServerInfo() )
		{
			cry_strncpy(m_cachedMPLoadingInfo.m_motd, pServerInfo->m_motd, DETAILED_SESSION_INFO_MOTD_SIZE);
			cry_strncpy(m_cachedMPLoadingInfo.m_url, pServerInfo->m_url, DETAILED_SESSION_INFO_URL_SIZE);
		}
#endif
	}
}

void CMPMenuHub::SkipToAvailableLevel( int direction, bool checkAllPlayers )
{
	if (CGameLobby* pGameLobby = g_pGame->GetGameLobby())
	{
		ILevelSystem *pLevelSystem = gEnv->pGame->GetIGameFramework()->GetILevelSystem();
		IGameRulesSystem *pGameRulesSystem = g_pGame->GetIGameFramework()->GetIGameRulesSystem();
		if(pLevelSystem != NULL && pGameRulesSystem != NULL)
		{
			const char *gameRules = pGameLobby->GetCurrentGameModeName();
			const char *currentLevel = pGameLobby->GetCurrentLevelName();

			ILevelInfo *pNextLevelFound = NULL;
			bool bCurrentLevelFound = false;

			int levelCount = pLevelSystem->GetLevelCount();

			CRY_ASSERT_MESSAGE(levelCount>0, string().Format("No Levels Found for Gamemode: %s", gameRules));

			if (levelCount > 0)
			{
				int currentIndex = 0;
				int l = 0;
				do 
				{
					if (ILevelInfo *pLevelInfo = pLevelSystem->GetLevelInfo(l))
					{
						// Find the current level first
						if (stricmp(pLevelInfo->GetName(), currentLevel)==0)
						{
							bCurrentLevelFound = true;
							currentIndex = l;
						}
						else if (bCurrentLevelFound)
						{
							if(pLevelInfo->SupportsGameType(gameRules))
							{
								// Select the next supported level
								int j=0;
								const char *loc=0;
								while(loc=pGameRulesSystem->GetGameRulesLevelLocation(gameRules, j++))
								{
									// Check the level is in a valid gamemode directory
									if (strnicmp(loc, pLevelInfo->GetName(), strlen(loc))==0)
									{
										CDLCManager* pDLCManager = g_pGame->GetDLCManager();

										if( checkAllPlayers )
										{
											stack_string  playersMissingDLC = 0;

											//also need to check everyone has DLC for level
											int numMissingLevel = pDLCManager ? pDLCManager->GetNamesStringOfPlayersMissingDLCsForLevel( pLevelInfo->GetName(), &playersMissingDLC ): 0;

											if( numMissingLevel == 0 )
											{
												pNextLevelFound = pLevelInfo;
											}
											break;
										}
										else
										{
											//also need to check we have DLC for level
											int requiredDlCs = pDLCManager ? pDLCManager->GetRequiredDLCsForLevel( pLevelInfo->GetName() ) : 0;

											if( requiredDlCs == 0 || pDLCManager->MeetsDLCRequirements( requiredDlCs, pDLCManager->GetLoadedDLCs() ) )
											{
												pNextLevelFound = pLevelInfo;
											}
											break;
										}
									}
								}
							}
						}
					}

					if (direction>0)
					{
						++l;
					}
					else
					{
						--l;
					}

					if (l<0)
					{
						l=levelCount-1;
					}
					else if (l>=levelCount)
					{
						l=0;
					}
				} while ((l != currentIndex) && (pNextLevelFound==NULL));
			}

			if (pNextLevelFound)
			{
				HandleCommand(eMPFEC_lobby_changemap, pNextLevelFound->GetName(), NULL);
			}
			else
			{
				CryLog("No Valid Levels Found for Gamemode: %s", gameRules);
				CRY_ASSERT_MESSAGE(0, string().Format("No Valid Levels Found for Gamemode: %s", gameRules));
			}
		}
	}
}

void CMPMenuHub::ParseLobbyChannelAndId(const char* szParseString, int &outChannelId, ELobbyEntryType &outEntryType) const
{
	char channel[16];
	size_t sizeRead = cry_copyStringUntilFindChar(channel, szParseString, sizeof(channel), '|');
	if (sizeRead>0)
	{
		outChannelId = atoi(channel);
		outEntryType = (ELobbyEntryType)atoi(szParseString+sizeRead);
	}
	else
	{
		outChannelId = atoi(szParseString);
	}
}


void CMPMenuHub::GameLobbySelectPlayer(const char* szArgs)
{
	if (CGameLobby *pGameLobby = g_pGame->GetGameLobby())
	{
		CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();

		// szArgs should be "channelId|entryType"
		int channelId = 0;
		ELobbyEntryType entryType = eLET_Lobby;
		ParseLobbyChannelAndId(szArgs, channelId, entryType);
		CryUserID userId = (entryType==eLET_Lobby) ? pGameLobby->GetUserIDFromChannelID(channelId) : CryUserInvalidID;

#if FE_POPUPMENU_ENABLED
		CFrontEndPopUpMenu *pPopUpMenu = pFlashFrontEnd->GetPopUpMenu();
		if (pPopUpMenu)
		{
			pPopUpMenu->ClearEntries();
		}
#endif

		// dogtag
		bool bIsLocalPlayer = false;
		if (entryType==0)
		{
			CDogtag::STagInfo dogtagInfo;
			pGameLobby->GetDogtagInfoByChannel(channelId, dogtagInfo);

			bIsLocalPlayer = dogtagInfo.m_localPlayer;

			if (dogtagInfo.m_localPlayer==false || m_showingLocalDogtag==false)
			{
				m_dogTagFlash.ShowDogtag(dogtagInfo);
				m_showingLocalDogtag = false;
			}
		}

		CPadButtonsDisplay *pPadButtonDisplay = pFlashFrontEnd->GetPadButtonDisplay();
		if (pPadButtonDisplay)
		{
#if (defined(XENON) || defined(PS3))
			pPadButtonDisplay->AddTemporaryButton("x", "@menu_popm_player_profile");
#endif

			// Mute
			bool bAddPopUpOptions = false;
#if FE_POPUPMENU_ENABLED
			bAddPopUpOptions = (pPopUpMenu!=NULL);
#endif
			SetupMuteButtons(userId, bAddPopUpOptions, "mp_lobby_mute", szArgs);

			// Kick
			bool bAddedKickOption = false;
			if (bIsLocalPlayer == false)
			{
				CSquadManager *pSquadManager = g_pGame->GetSquadManager();
				if (pSquadManager && pSquadManager->InCharge() && pSquadManager->IsSquadMateByUserId(userId))
				{
					pPadButtonDisplay->AddTemporaryButton("y", "@menu_nav_caption_kick");
					bAddedKickOption = true;
				}
			}
			if (bAddedKickOption == false)
			{
				pPadButtonDisplay->RemoveTemporaryButton("y");
			}
#if FE_POPUPMENU_ENABLED
			else if (pPopUpMenu)
			{
				pPopUpMenu->AddEntry("@menu_popm_kick_squad", "mp_lobby_kick", CryStringUtils::toString(channelId).c_str());
			}
#endif
		}

#if FE_POPUPMENU_ENABLED
		if (pPopUpMenu)
		{
			if (CGameFriendsMgr *pGameFriendsMgr = g_pGame->GetGameFriendsMgr())
			{
				const SGameFriendData* pMate = pGameFriendsMgr->GetFriendByCryUserId(userId);
				const string& channelIdStr = CryStringUtils::toString(channelId);

#if IMPLEMENT_PC_BLADES
				if(!pMate || (!pMate->AreAnyFlagsSet(eGFDF_isLocal|eGFDF_friendRequestPending) && !pMate->IsFriend()))
				{
					// Send friend request
					pPopUpMenu->AddEntry("@menu_popm_send_friend_req", "mp_lobby_add_friend", channelIdStr.c_str());
				}
#endif
			
				pPopUpMenu->AddEntry("@menu_popm_player_profile", "mp_lobby_gamercard", channelIdStr.c_str());
			}


			if (pPadButtonDisplay && pPopUpMenu->HasEntries())
			{
				pPadButtonDisplay->AddTemporaryButton("confirm", "@menu_nav_caption_select");
			}
		}
#endif
	}
}

void CMPMenuHub::RequestChangeSpectateMode( bool spectate )
{
	if(CActor* pClientActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor()))
	{
		pClientActor->RequestChangeSpectatorStatus(spectate);
	}
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if(pFlashMenu != NULL && pFlashMenu->IsMenuActive())
	{
		pFlashMenu->Schedule(eSchedule_Clear);
	}
}

void CMPMenuHub::EnterPreGameStateShowingEquipmentScreen()
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (pFlashMenu)
	{
		FE_LOG("[MPMenuHub] initial loadout");

		m_preGameState = ePGS_ShowingEquipmentScreen;

		pFlashMenu->Initialize(CFlashFrontEnd::eFlM_IngameMenu, eFFES_equipment_select);
		pFlashMenu->ScheduleDrawBlackQuad();
		pFlashMenu->SetBlockClose(true);

		CGameRules *pGameRules = g_pGame->GetGameRules();
		if (pGameRules)
		{
			pGameRules->GetSpawningModule()->OnInitialEquipmentScreenShown();
		}
	}
}

void CMPMenuHub::ClearLoadingDialogs()
{
	CryLog("CMPMenuHub::ClearLoadingDialogs() m_bLoadingDialog=%s", m_bLoadingDialog ? "true" : "false");
	if (m_bLoadingDialog)
	{
		CWarningsManager *pWarnings = g_pGame->GetWarnings();
		pWarnings->RemoveWarningImmediate("JoinSession");
		pWarnings->RemoveWarningImmediate("CreateSession");
		m_bLoadingDialog = false;
	}
}

// If we joined a new squad/ left old squad/ need to refresh *ALL* squad member details (e.g. Radar + Tagnames) 
// In SOME Cases we are using a huge truck sized hammer to crack a nut here... (could just be 1 new squaddie joining 
// - TODO - could implement an individual member refresh if user id not local user id)
void CMPMenuHub::AddedSquaddie( CryUserID userId )
{
	const SHUDEvent hudEvent(eHUDEvent_OnRefreshSquadInfo);
	CHUDEventDispatcher::CallEvent(hudEvent);
}

void CMPMenuHub::RemovedSquaddie( CryUserID userId )
{
	const SHUDEvent hudEvent(eHUDEvent_OnRefreshSquadInfo);
	CHUDEventDispatcher::CallEvent(hudEvent);
}
