#include "StdAfx.h"

#include "MenuData.h"
#include "IFlashPlayer.h"
#include "ProfileOptions.h"
#include "GameCVars.h"
#include "GameActions.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDUtils.h"
#include "Item.h"
#include "ItemSharedParams.h"
#include "PersistantStats.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/PadButtonsDisplay.h"
#include "FrontEnd/MenuDataInfiction.h"
#include "FrontEnd/MenuDataMultiplayer.h"
#include "FrontEnd/MenuDataMPLoader.h"
#include "FrontEnd/MenuDataBlazeLogin.h"
#include "FrontEnd/MenuDataBlazeCreate.h"
#include "FrontEnd/MenuDataMPAssessments.h"
#include "FrontEnd/MenuDataMPServerList.h"
#include "FrontEnd/MenuDataMPChallenges.h"
#include "FrontEnd/MenuDataMPNewYorkFeed.h"
#include "FrontEnd/MenuDataMPEquipmentLoadouts.h"
#include "FrontEnd/MenuDataMPXPProgression.h"
#include "FrontEnd/MenuDataProfile.h"
#include "FrontEnd/MenuDataLoadSave.h"
#include "FrontEnd/MenuDataKeyBind.h"
#include "FrontEnd/MenuDataCredits.h"
#include "FrontEnd/MenuDataManual.h"
#include "FrontEnd/MenuDataStats.h"
#include "FrontEnd/MenuDataPlaylists.h"
#include "FrontEnd/MenuDataModScreen.h"
#include "FrontEnd/MenuDataOptions.h"
#include "FrontEnd/MenuDataServiceRecord.h"
#include "FrontEnd/MenuDataPlayerProfile.h"
#include "FrontEnd/MenuDataMPProgressionUnlocks.h"
#include "FrontEnd/MenuDataTutorial.h"
#include "FrontEnd/MenuDataMPNetworkDebug.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"
#include "FrontEnd/Multiplayer/UIScoreboard.h"
#include "FrontEnd/Multiplayer/ToSDownloader.h"
#include "FrontEnd/Multiplayer/PersistantStatsDebugScreen.h"
#include "FrontEnd/FrontEndAudio.h"
#include "FrontEnd/FrontendUtils.h"
#include "FrontEnd/FrontEndDefines.h"
#include "MenuScreenShowroom.h"
#include "FrontEnd/MenuDataTutorialBox.h"
#include "FrontEnd/FrontendUtils.h"
#include "FrontEnd/MenuDataCollectables.h"
#include "FrontEnd/DatabaseManager.h"
#include "FrontEnd/PlayInfo.h"
#include "FrontEnd/StoryInfoPopup.h"
#include "FrontEnd/Menu3dModels/MenuRender3DModelMgrMenuObject.h"
#include "HUD/HUD.h"


#include "Network/Lobby/GameLobby.h"
#include "Network/Squad/SquadManager.h"
#include "Utility/StringUtils.h"
#include "Utility/CryWatch.h"
#include "ScreenResolution.h"
#include "TypeInfo_impl.h"
#include "Player.h"
#include "ILocalizationManager.h"
#include "IStereoRenderer.h"

#include <GameXmlParamReader.h>
#include <ItemParams.h>
#include "GameRulesModules/IGameRulesStateModule.h"

#define MENU_REMOVE_DEV_ATTRIBUTES 1

#if defined(_RELEASE)
#define MENU_SUPPORT_DEVLEVEL_ATTRIBUTE 0
#else // #if defined(_RELEASE)
#define MENU_SUPPORT_DEVLEVEL_ATTRIBUTE 1
#endif // #if defined(_RELEASE)

//////////////////////////////////////////////////////////////////////////
static TKeyValuePair<EFlashFrontEndScreens,const char*>
gFrontEndScreens[] = {
	{	eFFES_unknown,				"unknown"						},
	{	eFFES_main,						"main"							},
	{	eFFES_tosscreen,			"tosscreen"					},
	{	eFFES_saveicon,			"saveicon"					},
	{	eFFES_map,						"map"								},
	{	eFFES_splashscreen,		"splashscreen"			},
	{	eFFES_game_select,		"game_select"				},
	{	eFFES_options,				"options"						},
	{	eFFES_credits,				"credits"						},
	{	eFFES_attachments,		"attachments_standalone"				},
	{	eFFES_perks,					"perks"				},
	{	eFFES_profile_login,	"profile_login"			},
	{	eFFES_play_online,		"play_online"				},
	{	eFFES_play_lan,				"play_lan"					},
	{	eFFES_create_game,		"create_game"				},
	{	eFFES_lobby_browser,	"join_game"					},
	{	eFFES_reputation,			"reputation"				},
	{	eFFES_game_lobby,			"game_lobby"				},
	{	eFFES_invalid,				"invalid"						},
	{	eFFES_leaderboards,		"leaderboards"			},
	{ eFFES_equipment_select, "loadout_select_tabbed"	},
	{ eFFES_equipment_selectOLD, "loadout_select"	},
	{ eFFES_equipment_customize, "loadout_customize"	}, // TO BE REMOVED
	{ eFFES_equipment_customiseC3, "loadout_customise"	},
	{ eFFES_scoreboard,			"scoreboard"				},
	{ eFFES_endgame_breakdown, "endgame_breakdown" },
#if PERSISTANTS_STATS_DEBUG_SCREEN
	{ eFFES_endgame_debugstats, "endgame_debugstats" },
#endif //#if PERSISTANTS_STATS_DEBUG_SCREEN
	{ eFFES_dogtags,				"dogtags"						},
	{ eFFES_imagegallery,				"imagegallery"	},
	{ eFFES_vehiclekeys,				"vehiclekeys"	},
	{ eFFES_musicscore,					"musicscore"	},
	{ eFFES_videos,							"videos"	},
	{ eFFES_flashbacks,					"flashbacks"	},
	{ eFFES_emailconversation,	"emailconversation"	},
	{ eFFES_matchsettings, "match_settings"			},
	{ eFFES_matchsettings_options, "gamemode_options" },
	{ eFFES_matchsettings_change_gametype, "change_gamemode" },
	{ eFFES_matchsettings_change_map, "change_map" },
	{ eFFES_choose_playlist,	"choose_playlist"	},
	{ eFFES_choose_variant,		"choose_variant"	},
	{ eFFES_choose_team,			"choose_team"			},
	{ eFFES_my_crysis,					"my_crysis"				},
	{ eFFES_mycrysis_tosscreen,			"mycrysis_tosscreen" },
	{ eFFES_mycrysis_tosscreen_console,			"mycrysis_tosscreen_console" },
	{ eFFES_mycrysis_signup,			"mycrysis_signup" },
	{	eFFES_options_stereo,			"options_stereo" },
	{	eFFES_graphicoptions,		"options_graphics" },
	{	eFFES_advgraphicoptions,"options_graphics_adv" },
	{ eFFES_assessment_categories,		"assessment_categories"	},
	{ eFFES_choose_rank,			"choose_rank" },
	{ eFFES_choose_gametype,		"choose_gametype"	},
	{ eFFES_blaze_wait,				"blaze_wait" },
	{ eFFES_blaze_login,			"blaze_login" },
	{ eFFES_blaze_console_login,			"blaze_console_login" },
	{ eFFES_blaze_console_create,			"blaze_console_create" },
	{ eFFES_blaze_console_password,			"blaze_console_password" },
	{ eFFES_blaze_console_forgot_password,			"blaze_console_forgot_password" },
	{ eFFES_player_profile,			"player_profile" },
	{ eFFES_player_profile_local, "player_profile_local"},
	{ eFFES_pii_optin,						"pii_optin" }
};



//////////////////////////////////////////////////////////////////////////

CMenuObject::CMenuObject()
{
}



CMenuObject::~CMenuObject()
{
	TObjects::const_iterator it = m_objects.begin();
	TObjects::const_iterator end = m_objects.end();
	for(; it!=end; ++it)
	{
		CMenuObject* pObject = (*it);
		delete pObject;
	}
}

void CMenuObject::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		CGameXmlParamReader paramReader(paramNode);

		const int numChildren = paramReader.GetUnfilteredChildCount();
		m_objects.reserve( paramReader.GetFilteredChildCount() );
		for(int i = 0; i < numChildren; ++i)
		{
			const XmlNodeRef childNode = paramReader.GetFilteredChildAt(i);
			if(childNode != NULL && stricmp("CustomData", childNode->getTag()))
			{
				CMenuObject* pCreatedChild = InitializeChild(childNode);
				if (!pCreatedChild)
				{
					CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CMenuObject::CMenuObject::Initialize: Failed to initialize child: '%s'", childNode->getTag());
				}
			}
		}
	}
}



CMenuObject* CMenuObject::InitializeChild(const XmlNodeRef paramNode)
{
	CRY_ASSERT(paramNode != NULL);
	if (paramNode == NULL)
		return NULL;

	const char* childName = paramNode->getTag();

	CMenuObject* pCreatedObject = NULL;

	if (!stricmp( childName, "ControllerButtons"))
	{
		pCreatedObject = new CControllerButtons();
		CRY_ASSERT(pCreatedObject != NULL);
	}

	if (pCreatedObject)
	{
		pCreatedObject->Initialize(paramNode);
		m_objects.push_back(pCreatedObject);
	}

	return pCreatedObject;
}



void CMenuObject::Announce(IFlashPlayer* pPlayer)
{
	TObjects::iterator it = m_objects.begin();
	TObjects::const_iterator end = m_objects.end();
	for(; it!=end; ++it)
	{
		CMenuObject* pObject = (*it);
		pObject->Announce(pPlayer);
	}
}



void CMenuObject::OnCommand(const char* command, const char* param)
{
	TObjects::iterator it = m_objects.begin();
	TObjects::const_iterator end = m_objects.end();
	for(; it!=end; ++it)
	{
		CMenuObject* pObject = (*it);
		pObject->OnCommand(command, param);
	}
}



bool CMenuObject::HandleCommand(const char* szCommand, const char* szArgs, void* pUserData)
{
	TObjects::iterator it = m_objects.begin();
	TObjects::const_iterator end = m_objects.end();
	for(; it!=end; ++it)
	{
		CMenuObject* pObject = (*it);
		if (pObject->HandleCommand(szCommand, szArgs, pUserData))
		{
			return true;
		}
	}

	return false;
}



void CMenuObject::Close()
{
	TObjects::iterator it = m_objects.begin();
	TObjects::const_iterator end = m_objects.end();
	for(; it!=end; ++it)
	{
		CMenuObject* pObject = (*it);
		pObject->Close();
	}
}



bool CMenuObject::OnInputEvent(const SInputEvent &rInputEvent)
{
	bool bHandled = false;

	TObjects::iterator iter = m_objects.begin();
	TObjects::iterator iterEnd = m_objects.end();
	for (; iter != iterEnd; ++iter)
	{
		CMenuObject* pObject = *iter;
		CRY_ASSERT(pObject != NULL);

		if (pObject != NULL)
		{
			bHandled = pObject->OnInputEvent(rInputEvent);
			if (bHandled)
			{
				break;
			}
		}
	}

	return bHandled;
}



bool CMenuObject::OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent)
{
	bool bHandled = false;

	TObjects::iterator iter = m_objects.begin();
	TObjects::iterator iterEnd = m_objects.end();
	for (; iter != iterEnd; ++iter)
	{
		CMenuObject* pObject = *iter;
		CRY_ASSERT(pObject != NULL);

		if (pObject != NULL)
		{
			bHandled = pObject->OnAction(action, activationMode, value, inputEvent);
			if (bHandled)
			{
				break;
			}
		}
	}

	return bHandled;
}



void CMenuObject::OnControlSchemeChanged(const EControlScheme controlScheme)
{
	TObjects::iterator iter = m_objects.begin();
	TObjects::iterator iterEnd = m_objects.end();
	for (; iter != iterEnd; ++iter)
	{
		CMenuObject* pObject = *iter;
		CRY_ASSERT(pObject != NULL);

		if (pObject != NULL)
		{
			pObject->OnControlSchemeChanged(controlScheme);
		}
	}
}

//////////////////////////////////////////////////////////////////////////



CMenuButton::CMenuButton() : m_checkTrueFlags(eFMBCF_None), m_checkFalseFlags(eFMBCF_None)
{
}



CMenuButton::~CMenuButton()
{
}

void CMenuButton::HandleCheckFlags(const XmlNodeRef paramNode, const char* flagName, EFlashMenuButtonCheckFlags flagValue)
{
	int val = 0;
	if (paramNode->getAttr(flagName, val))
	{
		if (val)
			m_checkTrueFlags |= flagValue;
		else
			m_checkFalseFlags |= flagValue;
	}
}

void CMenuButton::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		m_caption = paramNode->getAttr("caption");
		m_tooltip = paramNode->getAttr("tooltip");
	
		m_highlightAction = paramNode->getAttr("highlightAction");
		m_highlightParam = paramNode->getAttr("highlightParam");

		HandleCheckFlags( paramNode, "isLobbyServer",					eFMBCF_isLobbyServer			);
		HandleCheckFlags( paramNode, "isLobbyPublicOnline",		eFMBCF_isPublicOnlineGame	);
		HandleCheckFlags( paramNode, "isOnline",							eFMBCF_isOnline						);
		HandleCheckFlags( paramNode, "hasPlaylist",						eFMBCF_hasPlaylist				);
		HandleCheckFlags( paramNode, "canSwitchTeam",					eFMBCF_canSwitchTeam			);
		HandleCheckFlags( paramNode, "isPostGame",						eFMBCF_isPostGame					);
		HandleCheckFlags( paramNode, "isHunterMode",					eFMBCF_isHunterMode				);
		HandleCheckFlags( paramNode, "isSquadLeader",					eFMBCF_isSquadLeader			);
		HandleCheckFlags( paramNode, "hasPreviousResults",		eFMBCF_hasPreviousResults	);
		HandleCheckFlags( paramNode, "canReincarnate",				eFMBCF_canReincarnate			);
		HandleCheckFlags( paramNode, "mycrysisIsSkippable",		eFMBCF_mycrysisIsSkippable);
		HandleCheckFlags( paramNode, "spectatingEnabled",			eFMBCF_spectatingEnabled);
		HandleCheckFlags( paramNode, "isSpectating",					eFMBCF_isSpectating);
		HandleCheckFlags( paramNode, "isSpectating",					eFMBCF_isSpectating);

		CGameXmlParamReader paramReader(paramNode);

		const int numChildren = paramReader.GetUnfilteredChildCount();
		const int finalNumChildren = paramReader.GetFilteredChildCount();

		CMenuButton::SAction action;
		action.m_action = paramNode->getAttr("action");
		if (!action.m_action.empty())
		{
			m_actions.reserve(finalNumChildren + 1);

			action.m_param = paramNode->getAttr("param");
			m_actions.push_back(action);
		}
		else
		{
			m_actions.reserve(finalNumChildren);
		}

		for(int i = 0; i < numChildren; ++i)
		{
			const XmlNodeRef childNode = paramReader.GetFilteredChildAt(i);

			if (childNode)
			{
				const char *name = childNode->getTag();
				if (name != NULL && !stricmp(name,"Action"))
				{
					CMenuButton::SAction subAction;
					subAction.m_action = childNode->getAttr("action");
					subAction.m_param = childNode->getAttr("param");

					m_actions.push_back(subAction);
				}
			}

		}

		int disabled = 0;
		paramNode->getAttr("disabled", disabled);
		m_disabled = (disabled == 1);
		m_disabledByXML = (disabled == 1);

#if !defined(XENON) || !defined (PS3)
		int disableIf3D = 0;
		paramNode->getAttr("disableif3D", disableIf3D);
		m_disableIf3D = disableIf3D == 1;
#endif
	}
}


void CMenuButton::InitializeFromValues( const char *pCaption, const char *pToolTip, TActions &actions )
{
	m_caption = pCaption;
	m_tooltip = pToolTip;

	m_actions = actions;

	m_disabled = false;
}

#if !defined(XENON) || !defined (PS3)
bool CMenuButton::Disabled3D ()
{
	if (IRenderer * pRenderer = gEnv->pRenderer)
	{
		if (IStereoRenderer * pStereoRenderer = pRenderer->GetIStereoRenderer())
		{
			return pStereoRenderer->GetStereoEnabled();
		}
	}

	return false;
}
#endif
void CMenuButton::Announce(IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		if (!ShouldAnnounce())
			return;

		bool bDisabledNotLeader;
		bool bDisabledLeader;
		CryFixedStringT<64> tooltipToShow;
		DisabledBySquadFlags(bDisabledNotLeader, bDisabledLeader, tooltipToShow);

		bool bButtonDisabled = m_disabledByXML || m_disabled || bDisabledNotLeader || bDisabledLeader;

#if !defined(XENON) || !defined (PS3)
		if (!bButtonDisabled && m_disableIf3D)
		{
			bButtonDisabled = Disabled3D();
		}
#endif

		FrontEndUtils::AddButton(pPlayer
														, m_caption.c_str()
														, tooltipToShow.c_str()
														, (m_actions.size()>0)?m_actions[0].m_action.c_str():""
														, (m_actions.size()>0)?m_actions[0].m_param.c_str():""
														, bButtonDisabled
														, m_highlightAction.c_str()
														, m_highlightParam.c_str() );

		AnnounceButtonActions(pPlayer);
	}
}

void CMenuButton::AnnounceButtonActions(IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		SFlashVarValue argsButtonAction[3] = {"", "", ""};
		CMenuButton::TActions::const_iterator it = m_actions.begin();
		CMenuButton::TActions::const_iterator end = m_actions.end();
		if (it!=end)
		{
			++it;	// Ignore the first;
			for(; it!=end; ++it)
			{
				FrontEndUtils::AddButtonAction(pPlayer, m_caption.c_str(), it->m_action.c_str(), it->m_param.c_str());
			}
		}
	}
}


bool CMenuButton::ShouldAnnounce()
{
	if (m_checkTrueFlags || m_checkFalseFlags)
	{
		if (CGameLobby *pGameLobby = g_pGame->GetGameLobby())
		{
			// isLobbyServer
			if (m_checkTrueFlags&eFMBCF_isLobbyServer)
			{
				if (pGameLobby->IsServer()==false)
				{
					return false;
				}
			}
			if (m_checkFalseFlags&eFMBCF_isLobbyServer)
			{
				if (pGameLobby->IsServer()==true)
				{
					return false;
				}
			}

			//isLiveOnlineGame
			if (m_checkTrueFlags&eFMBCF_isPublicOnlineGame)
			{
				if (pGameLobby->IsOnlineGame()==false || pGameLobby->IsPrivateGame()==true)
				{
					return false;
				}
			}
			if (m_checkFalseFlags&eFMBCF_isPublicOnlineGame)
			{
				if (pGameLobby->IsOnlineGame()==true && pGameLobby->IsPrivateGame()==false)
				{
					return false;
				}
			}

			//isOnline
			if (m_checkTrueFlags&eFMBCF_isOnline)
			{
				if (pGameLobby->IsOnlineGame()==false)
				{
					return false;
				}
			}
			if (m_checkFalseFlags&eFMBCF_isOnline)
			{
				if (pGameLobby->IsOnlineGame()==true)
				{
					return false;
				}
			}

			//canSwitchTeam
			CGameRules *pGameRules = g_pGame->GetGameRules();
			if (m_checkTrueFlags&eFMBCF_canSwitchTeam)
			{
				if ((pGameRules && (pGameRules->GetTeamCount() <= 1)) || (!pGameLobby->UseLobbyTeamBalancing()))
				{
					return false;
				}
				else if (g_pGameCVars->g_autoAssignTeams != 0)
				{
					bool bCanSwitch = false;
					if (pGameRules && g_pGameCVars->g_switchTeamAllowed)
					{
						int currentTeamId = pGameRules->GetTeam(g_pGame->GetClientActorId());
						if ((currentTeamId == 1) || (currentTeamId == 2))
						{
							const int playersSameTeam = pGameRules->GetTeamPlayerCount(currentTeamId, false);
							const int playersDifferentTeam = pGameRules->GetTeamPlayerCount(3 - currentTeamId, false);
							if ((playersSameTeam - playersDifferentTeam) >= g_pGameCVars->g_switchTeamRequiredPlayerDifference)
							{
								bCanSwitch = true;
							}
						}
					}
					return bCanSwitch;
				}
			}
			if (m_checkFalseFlags&eFMBCF_canSwitchTeam)
			{
				if ((g_pGameCVars->g_autoAssignTeams==0) && (pGameRules != NULL && pGameRules->GetTeamCount()>1) && (pGameLobby->UseLobbyTeamBalancing()))
				{
					return false;
				}
			}

			if(pGameRules)
			{
				//isInPostGame
				IGameRulesStateModule* pStateModule = pGameRules->GetStateModule();
				const bool bIsPostGame = (pStateModule && (pStateModule->GetGameState()==IGameRulesStateModule::EGRS_PostGame));
				if((m_checkTrueFlags&eFMBCF_isPostGame) && !bIsPostGame)
				{
					return false;
				}
				if((m_checkFalseFlags&eFMBCF_isPostGame) && bIsPostGame)
				{
					return false;
				}


				//isHunterMode
				if((m_checkTrueFlags&eFMBCF_isHunterMode) && (pGameRules->GetGameMode()!=eGM_Gladiator))
				{
					return false;
				}
				if((m_checkFalseFlags&eFMBCF_isHunterMode) && (pGameRules->GetGameMode()==eGM_Gladiator))
				{
					return false;
				}
			}
		}

		//hasPreviousResults
		if (CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub())
		{
			if (CUIScoreboard *pUIScoreboard = pMPMenu->GetScoreboardUI())
			{
				if ((m_checkTrueFlags&eFMBCF_hasPreviousResults) && (pUIScoreboard->HasStoredResults()==false))
				{
					return false;
				}
			}
		}

		//hasPlaylist
		if (m_checkTrueFlags&eFMBCF_hasPlaylist)
		{
			CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
			if (pPlaylistManager && pPlaylistManager->HavePlaylistSet()==false)
			{
				return false;
			}
		}
		if (m_checkFalseFlags&eFMBCF_hasPlaylist)
		{
			CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
			if (pPlaylistManager != NULL && pPlaylistManager->HavePlaylistSet())
			{
				return false;
			}
		}

		//canReincarnate
		if (CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance())
		{
			if ((m_checkTrueFlags&eFMBCF_canReincarnate) && (pPlayerProgression->GetData(EPP_CanReincarnate)==0))
			{
				return false;
			}
			if ((m_checkFalseFlags&eFMBCF_canReincarnate) && (pPlayerProgression->GetData(EPP_CanReincarnate)!=0))
			{
				return false;
			}
		}

		//isSkippable
		if (m_checkTrueFlags&eFMBCF_mycrysisIsSkippable)
		{
			TFlashFrontEndPtr pFlashFrontEnd = g_pGame->GetFlashFrontEnd();
			CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub();
			if (pFlashFrontEnd != NULL && pMPMenu != NULL)
			{
				if (pFlashFrontEnd->IsScreenInStack(pMPMenu->GetCurrentLobbyServiceScreen()) == true)
				{
					return false;
				}
			}
		}
		if (m_checkFalseFlags&eFMBCF_mycrysisIsSkippable)
		{
			TFlashFrontEndPtr pFlashFrontEnd = g_pGame->GetFlashFrontEnd();
			CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub();
			if (pFlashFrontEnd != NULL && pMPMenu != NULL)
			{
				if (pFlashFrontEnd->IsScreenInStack(pMPMenu->GetCurrentLobbyServiceScreen()) == false)
				{
					return false;
				}
			}
		}
	}

	//Spectating
	if (m_checkTrueFlags & eFMBCF_spectatingEnabled)
	{
		if(g_pGameCVars->g_allowSpectators == 0)
		{
			return false;
		}

		const CActor* pActor = static_cast<CActor*>(gEnv->pGame->GetIGameFramework()->GetClientActor());

		const bool isSpectator = pActor->GetSpectatorState() == CActor::eASS_SpectatorMode;
		const bool showIfSpectating = (m_checkTrueFlags & eFMBCF_isSpectating) > 0;
		if(isSpectator != showIfSpectating)
		{
			return false;
		}

		if(!pActor->CanSwitchSpectatorStatus())
		{
			return false;
		}
	}

	return true;
}

void CMenuButton::DisabledBySquadFlags( bool &bDisabledNotLeader, bool &bDisabledLeader, CryFixedStringT<64> &tooltipToShow )
{
	bDisabledNotLeader = false;
	bDisabledLeader = false;

	if (CSquadManager *pSquadManager = g_pGame->GetSquadManager())
	{
		// isSquadLeader (ignore if not in a squad)
		if (m_checkTrueFlags&eFMBCF_isSquadLeader)
		{
			if (pSquadManager->InSquad()==true && pSquadManager->InCharge()==false)
			{
				bDisabledNotLeader = true;
			}
		}
		if (m_checkFalseFlags&eFMBCF_isSquadLeader)
		{
			if (pSquadManager->InSquad()==true && pSquadManager->InCharge()==true)
			{
				bDisabledLeader = true;
			}
		}
	}


	if (bDisabledNotLeader)
	{
		tooltipToShow = "@ui_squadleaderonly_locked";
	}
	else if (bDisabledLeader)
	{
		tooltipToShow = "@ui_squadnotleaderonly_locked";
	}
	else
	{
		tooltipToShow = m_tooltip;
	}
}


//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


CMenuReplayMenuButton::CMenuReplayMenuButton()
{
}



CMenuReplayMenuButton::~CMenuReplayMenuButton()
{
}



void CMenuReplayMenuButton::Announce(IFlashPlayer* pPlayer)
{
	CPersistantStats* pStats = g_pGame->GetPersistantStats();
	if(!pStats)
		return;

	const int numLevelsCompleted =

		FrontEndUtils::CountLevelsPerDifficulty(pStats, eDifficulty_Easy)
		+ FrontEndUtils::CountLevelsPerDifficulty(pStats, eDifficulty_Normal)
		+ FrontEndUtils::CountLevelsPerDifficulty(pStats, eDifficulty_Hard)
		+ FrontEndUtils::CountLevelsPerDifficulty(pStats, eDifficulty_Delta)
		+ FrontEndUtils::CountLevelsPerDifficulty(pStats, eDifficulty_PostHuman);
	SetDisabled(numLevelsCompleted==0);
	CMenuButton::Announce(pPlayer);
}


//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


CMenuS3DMenuButton::CMenuS3DMenuButton()
{
}



CMenuS3DMenuButton::~CMenuS3DMenuButton()
{
}



void CMenuS3DMenuButton::Announce(IFlashPlayer* pPlayer)
{
	if (!m_disabled) //If already disabled, don't change it.
	{
		const EStereoDeviceState state = gEnv->pRenderer->GetIStereoRenderer()->GetDeviceState();
	
		bool generalOk = (state == STEREO_DEVSTATE_OK);
#if defined(XENON)
		const bool specialExeption = (state == STEREO_DEVSTATE_REQ_1080P);
#elif defined(PS3)
		const bool specialExeption = (state == STEREO_DEVSTATE_REQ_FRAMEPACKED);
#else
		// Never block access to the 3d menu on PC since need to be able to change config + restart with different setup
		// Prevents enabling Nvision -> running game -> quitting game -> disabling nvision -> entering game -> Now can't use 3d cuz menu is disabled due to state == STEREO_DEVSTATE_BAD_DRIVER
		generalOk = true;
		const bool specialExeption = false;
#endif
		SetDisabled(!generalOk && !specialExeption);
	}
	CMenuButton::Announce(pPlayer);
}


//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


CMenuStereoOptionsSwitch::CMenuStereoOptionsSwitch()
{
}



CMenuStereoOptionsSwitch::~CMenuStereoOptionsSwitch()
{
}



void CMenuStereoOptionsSwitch::Announce(IFlashPlayer* pPlayer)
{
#if !defined(PS3) && !defined(XENON)
	const bool isNVidiaDriverMode = (gEnv->pRenderer->GetIStereoRenderer()->GetDevice() == STEREO_DEVICE_DRIVER);
	if(isNVidiaDriverMode)
	{
		m_disabled = isNVidiaDriverMode;
		if(pPlayer)
		{
			SFlashVarValue args[5] = {
				m_caption.c_str()
				, m_tooltip.c_str()
				, m_action.c_str()
				, (m_disabled)
				, 0
			};

			pPlayer->Invoke("addSwitch", args, 5);

			SFlashVarValue args2[3] = {
				m_action.c_str()
				, "@menu_btn_stereo_driver"
				, 0
			};
			pPlayer->Invoke("addSwitchOption", args2, 3);
		}
	}
	else
	{
		m_disabled = false;
		CMenuSwitch::Announce(pPlayer);
	}
#else // !defined(PS3) && !defined(XENON)
	CMenuSwitch::Announce(pPlayer);
#endif // !defined(PS3) && !defined(XENON)
}


//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


CMenuSysSpecSwitch::CMenuSysSpecSwitch()
{
}



CMenuSysSpecSwitch::~CMenuSysSpecSwitch()
{
}



void CMenuSysSpecSwitch::Announce(IFlashPlayer* pPlayer)
{
	CMenuSwitch::Announce(pPlayer);

	COption* pOption = g_pGame->GetProfileOptions()->GetOption(m_action.c_str());
	if(pOption && pOption->GetType()==ePOT_SysSpec)
	{
		CSysSpecOption* pSysSpecOption = static_cast<CSysSpecOption*>(pOption);
		if(!pSysSpecOption->IsValid())
		{
			SFlashVarValue argsSysSpec[3] = {
				m_action.c_str()
				, "@menu_btn_custom"
				, "-1"
			};
			pPlayer->Invoke("addSwitchOption", argsSysSpec, 3);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


CMenuDropdownBox::CMenuDropdownBox()
{
}



CMenuDropdownBox::~CMenuDropdownBox()
{
}



void CMenuDropdownBox::Announce(IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		AnnounceDropDownBox(pPlayer);

		COption* pOption = g_pGame->GetProfileOptions()->GetOption(m_action.c_str());
		if(pOption && pOption->GetType()==ePOT_SysSpec)
		{
			CSysSpecOption* pSysSpecOption = static_cast<CSysSpecOption*>(pOption);
			if(!pSysSpecOption->IsValid())
			{
				SFlashVarValue argsSysSpec[3] = {
					m_action.c_str()
					, "@menu_btn_custom"
					, "-1"
				};
				pPlayer->Invoke("addDropdownOption", argsSysSpec, 3);
			}
		}

		CMenuSwitch::TOptions::const_iterator it = m_options.begin();
		CMenuSwitch::TOptions::const_iterator end = m_options.end();
		for(; it!=end; ++it)
		{
			const CMenuSwitch::SOption& option = *it;
			AnnounceOption(pPlayer, option);
		}
	}
}



void CMenuDropdownBox::AnnounceOption(IFlashPlayer* pPlayer, const SOption& option)
{
	SFlashVarValue args2[4] = {
		m_action.c_str()
		, option.m_caption.c_str()
		, option.m_value.c_str()
		, false
	};
	pPlayer->Invoke("addDropdownOption", args2, 4);
}



void CMenuDropdownBox::AnnounceDropDownBox(IFlashPlayer* pPlayer)
{
	string optionValue;
	CProfileOptions* pProfileOptions = g_pGame->GetProfileOptions();
	CRY_ASSERT(pProfileOptions != NULL);
	if (pProfileOptions)
	{
		optionValue = pProfileOptions->GetOptionValue(m_action.c_str()).c_str();
	}

	SFlashVarValue args[5] = {
		m_caption.c_str()
		, m_tooltip.c_str()
		, m_action.c_str()
		, m_disabled
		, optionValue.c_str()
	};

	pPlayer->Invoke("addDropdownBox", args, 5);

	pPlayer->Advance(0.0f);
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

CMSAASelector::CMSAASelector()
{
}



CMSAASelector::~CMSAASelector()
{
}



void CMSAASelector::Announce(IFlashPlayer* pPlayer)
{
	AnnounceDropDownBox(pPlayer);

	// Need to test against available modes and only add the supported modes
	// They will appear in the added order
	GetAndAnnounceOptionByKey(pPlayer, "disabled");

	// Add modes supported by all hardware
	GetAndAnnounceOptionByKey(pPlayer, "fxaa_1x");
	GetAndAnnounceOptionByKey(pPlayer, "smaa_1x");

	bool bIsMultiGPUEnabled = false;
	if(gEnv->pRenderer)
		gEnv->pRenderer->EF_Query(EFQ_MultiGPUEnabled, bIsMultiGPUEnabled);

	if (!bIsMultiGPUEnabled)	
	GetAndAnnounceOptionByKey(pPlayer, "smaa_2tx");

	// Query hardware to determine the other choices available
	bool bMsaa2XPossible = false; // Need MSAA2X to use SMAA 2X,4X, and TXAA modes
	bool bMsaa4XPossible = false;
	bool bMsaa8XPossible = false;

	IRenderer* pRenderer = gEnv->pRenderer;

	int iNumFormats = pRenderer->EnumAAFormats(NULL);
	if (iNumFormats > 0)
	{
		SAAFormat *pFormatArray = new SAAFormat[iNumFormats];
		pRenderer->EnumAAFormats(pFormatArray);

		for(int i = 0; i < iNumFormats; ++i)
		{
			const SAAFormat& format = pFormatArray[i];
			if (format.nSamples == 2)
			{
				if (!bMsaa2XPossible)
				{
					bMsaa2XPossible = true;
				}
			}
			else if (format.nSamples == 4)
			{
				if (!bMsaa4XPossible)
				{
					bMsaa4XPossible = true;
				}
			}
			else if (format.nSamples == 8)
			{
				if (!bMsaa8XPossible)
				{
					bMsaa8XPossible = true;
				}
			}
		}
		delete [] pFormatArray;

		// Add in order SMAA 2X,4X -> TXAA -> MSAA
		if (bMsaa2XPossible)
		{			
			if (!bIsMultiGPUEnabled)	
			GetAndAnnounceOptionByKey(pPlayer, "smaa_4x");			
			else
				GetAndAnnounceOptionByKey(pPlayer, "smaa_mgpu");

			if( gEnv->pRenderer && (gEnv->pRenderer->GetFeatures() & RFT_HW_TXAA) )
			{				
				GetAndAnnounceOptionByKey(pPlayer, "txaa_2x");
				GetAndAnnounceOptionByKey(pPlayer, "txaa_4x");
			}
			
			GetAndAnnounceOptionByKey(pPlayer, "msaa_2x");

			if (bMsaa4XPossible)
			{
				GetAndAnnounceOptionByKey(pPlayer, "msaa_4x");
			}

			if (bMsaa8XPossible)
			{
				GetAndAnnounceOptionByKey(pPlayer, "msaa_8x");
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


CResumeCampaignButton::CResumeCampaignButton()
{
}



CResumeCampaignButton::~CResumeCampaignButton()
{
}



void CResumeCampaignButton::Announce(IFlashPlayer* pPlayer)
{
	const string& lastGame = g_pGame->GetLastSaveGame();
	SetDisabled(lastGame.length()==0);
	CMenuButton::Announce(pPlayer);
}


//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


CSaveGameButton::CSaveGameButton()
{
}



CSaveGameButton::~CSaveGameButton()
{
}



void CSaveGameButton::Announce(IFlashPlayer* pPlayer)
{
	bool bDisable = false;
	IGameFramework* pFramework = gEnv->pGame->GetIGameFramework();

	// If dead, don't want this button to be enabled
	CPlayer* pLocalPlayer = static_cast<CPlayer*>(pFramework->GetClientActor());
	if(pLocalPlayer != NULL && pLocalPlayer->IsDead())
	{
		bDisable = true;
	}

	// If not able to save, don't want this button to be enabled
	bDisable |= (!pFramework->CanSave());

	SetDisabled(bDisable);
	CMenuButton::Announce(pPlayer);
}
//////////////////////////////////////////////////////////////////////////
CLoadGameButton::CLoadGameButton()
{

}
CLoadGameButton::~CLoadGameButton()
{

}

void CLoadGameButton::Announce(IFlashPlayer* pPlayer)
{
	// if the game is loading, we want this button to be disabled
	SetDisabled( gEnv->pSystem->IsSerializingFile() ||  g_pGame->GetIGameFramework()->GetLoadSaveDelay() || g_pGame->GetHUD()->IsCutScenePlaying() );
	CMenuButton::Announce(pPlayer);
}


//////////////////////////////////////////////////////////////////////////


void CStorageButton::Announce(IFlashPlayer* pPlayer)
{
	bool notSignedIn = GetISystem()->GetPlatformOS()->GetFirstSignedInUser() == IPlatformOS::Unknown_User;
	SetDisabled(notSignedIn);
	CMenuButton::Announce(pPlayer);
}


//////////////////////////////////////////////////////////////////////////


CMenuButtonNewDisplay::CMenuButtonNewDisplay()
: m_newFlags(eFMBNF_None)
{
}



CMenuButtonNewDisplay::~CMenuButtonNewDisplay()
{
}



void CMenuButtonNewDisplay::Initialize(const XmlNodeRef paramNode)
{
	CMenuButton::Initialize(paramNode);
	if(paramNode)
	{
		InitializeFlag(paramNode, "newLoadoutToken",					eFMBNF_LoadoutToken);
		InitializeFlag(paramNode, "newWeapon",								eFMBNF_Weapon);
		InitializeFlag(paramNode, "newSecondaryWeapon",				eFMBNF_SecondaryWeapon);
		InitializeFlag(paramNode, "newWeaponToken",						eFMBNF_WeaponToken);
		InitializeFlag(paramNode, "newExplosiveWeapon",				eFMBNF_ExplosiveWeapon);
		InitializeFlag(paramNode, "newAttachmentToken",				eFMBNF_AttachmentToken);
		InitializeFlag(paramNode, "newPerkToken",							eFMBNF_PerkToken);
		InitializeFlag(paramNode, "newWeaponPerk",						eFMBNF_WeaponPerk);
		InitializeFlag(paramNode, "newArmorPerkToken",				eFMBNF_ArmorPerkToken);
		InitializeFlag(paramNode, "newArmorPerk",							eFMBNF_ArmorPerk);
		InitializeFlag(paramNode, "newStealthPerkToken",			eFMBNF_StealthPerkToken);
		InitializeFlag(paramNode, "newStealthPerk",						eFMBNF_StealthPerk);
		InitializeFlag(paramNode, "newDogtagToken",						eFMBNF_DogtagToken);
		InitializeFlag(paramNode, "newDogtag",								eFMBNF_Dogtag);
		InitializeFlag(paramNode, "newCustomLoadout",					eFMBNF_CustomLoadout);
		InitializeFlag(paramNode, "newAssessment",						eFMBNF_SkillAssesment);
	}
}

void CMenuButtonNewDisplay::InitializeFlag(const XmlNodeRef paramNode, const char* flagName, uint32 flagValue)
{
	int val = 0;
	if (paramNode->getAttr(flagName, val))
	{
		if (val)
		{
			m_newFlags |= flagValue;
		}
	}
}



void CMenuButtonNewDisplay::Announce(IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		if (!ShouldAnnounce())
			return;

		bool bShowNew = CheckDisplayNew();

		bool bDisabledNotLeader;
		bool bDisabledLeader;
		CryFixedStringT<64> tooltipToShow;
		DisabledBySquadFlags(bDisabledNotLeader, bDisabledLeader, tooltipToShow);

		SFlashVarValue argsButton[8] = {
			m_caption.c_str()
			, tooltipToShow.c_str()
			, (m_actions.size()>0)?m_actions[0].m_action.c_str():""
			, (m_actions.size()>0)?m_actions[0].m_param.c_str():""
			, m_disabled || bDisabledNotLeader || bDisabledLeader
			, m_highlightAction.c_str()
			, m_highlightParam.c_str()
			, bShowNew
		};

		pPlayer->Invoke("addNewDisplayButton", argsButton, 8);

		AnnounceButtonActions(pPlayer);
	}
}



bool CMenuButtonNewDisplay::CheckDisplayNew()
{
	uint32 flags = eFMBNF_None;
	if (CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance())
	{
		flags = pPlayerProgression->GetUINewDisplayFlags();
	}

	return ((m_newFlags&flags) != 0);
}



//////////////////////////////////////////////////////////////////////////


CMenuSlider::CMenuSlider()
{
}



CMenuSlider::~CMenuSlider()
{
}



void CMenuSlider::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		m_caption = paramNode->getAttr("caption");
		m_tooltip = paramNode->getAttr("tooltip");
		m_action = paramNode->getAttr("action");
		paramNode->getAttr("min", m_min);
		paramNode->getAttr("max", m_max);
		paramNode->getAttr("step", m_step);

		int zeroBased = 1;
		paramNode->getAttr("zeroBased", zeroBased);
		m_zeroBased = zeroBased==1;

		int disabled = 0;
		paramNode->getAttr("disabled", disabled);
		m_disabled = disabled==1;
	}
}



void CMenuSlider::Announce(IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		SFlashVarValue args[9] = {
			m_caption.c_str()
			, m_tooltip.c_str()
			, m_action.c_str()
			, m_min
			, m_max
			, m_step
			, m_disabled
			, g_pGame->GetProfileOptions()->GetOptionValue(m_action.c_str()).c_str()
			, m_zeroBased
		};

		pPlayer->Invoke("addSlider", args, 9);
	}
}


//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


CMenuSwitch::CMenuSwitch()
{
}



CMenuSwitch::~CMenuSwitch()
{
}

void CMenuSwitch::SetOptionValue(const XmlNodeRef optionNode, CryFixedStringT<64>& value, int& outType, int& outPrecision)const
{
	const char* optionValue = optionNode->getAttr("value");
	TItemParamValue paramValue(string(optionValue ? optionValue : ""));

	outType = paramValue.GetType();

	switch (outType)
	{
	case eIPT_Float:
		{
			CryFixedStringT<8> formatString("%f");

			int floatPrecision = 0;
			if (optionNode->getAttr("floatPrecision", floatPrecision))
			{
				outPrecision = floatPrecision;
				formatString.Format("%%.%df", floatPrecision);
			}

			float val = 0.0f;
			optionNode->getAttr("value", val);
			value.Format(formatString.c_str(),val);
		}
		break;
	case eIPT_Int:
		{
			int val = 0;
			optionNode->getAttr("value", val);
			value.Format("%d",val);
		}
		break;
	default:
		value = optionNode->getAttr("value");
		break;
	}
}
void CMenuSwitch::AddAllSubOptionActionsToOption(const XmlNodeRef optionNode, SOption& option)const
{
	CGameXmlParamReader optionReader(optionNode);

	const int nSubActionNodes = optionReader.GetUnfilteredChildCount();
	for (int j = 0; j != nSubActionNodes; ++j)
	{
		const XmlNodeRef childActionNode = optionReader.GetFilteredChildAt(j);
		if (childActionNode)
		{
			SOptionAction optionAction;
			optionAction.m_action = childActionNode->getAttr("action");

			int type = 0;
			int precision = 0;

			SetOptionValue(childActionNode, optionAction.m_value, type, precision);
			option.m_optionalActions.push_back(optionAction);
		}
	}
}
void CMenuSwitch::LocalizeWithParam(const XmlNodeRef optionNode, CMenuSwitch::SOption& option)const
{
	int localizeCaptionWithParam = 0;
	optionNode->getAttr("localizeWithParam", localizeCaptionWithParam);
	if(localizeCaptionWithParam)
	{
		option.m_caption = CHUDUtils::LocalizeString(option.m_caption.c_str(), option.m_value.c_str() );
	}
}

void CMenuSwitch::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		m_defaultOptionCaption = paramNode->getAttr("defaultCaption");
		m_caption = paramNode->getAttr("caption");
		m_tooltip = paramNode->getAttr("tooltip");
		m_action = paramNode->getAttr("action");

		CGameXmlParamReader paramReader(paramNode);

		const int numChildren = paramReader.GetUnfilteredChildCount();
		m_options.reserve( paramReader.GetFilteredChildCount() );
		for(int i = 0; i < numChildren; ++i)
		{
			const XmlNodeRef childNode = paramReader.GetFilteredChildAt(i);

			if ((childNode == NULL) || stricmp(childNode->getTag(),"Option"))
				continue;

			CMenuSwitch::SOption option;
			const char* pCaption = childNode->getAttr("caption");
			if (pCaption)
			{
				option.m_caption = pCaption;
			}
			else
			{
				option.m_caption = m_defaultOptionCaption.c_str();
			}

			const char* szKey = childNode->getAttr("key");
			if (szKey != NULL && szKey[0] != '\0')
			{
				option.m_key = szKey;
			}
			else
			{
				option.m_key = "";
			}

			SetOptionValue(childNode, option.m_value, option.m_type, option.m_floatPrecision);
			AddAllSubOptionActionsToOption(childNode, option);
			LocalizeWithParam(childNode, option);

			if (option.m_caption.empty())
			{
				option.m_caption = option.m_value;
			}

			m_options.push_back(option);
		}
		int disabled = 0;
		paramNode->getAttr("disabled", disabled);
		m_disabled = disabled==1;
	}
}



void CMenuSwitch::Announce(IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		AnnounceSwitch(pPlayer);

		CMenuSwitch::TOptions::const_iterator it = m_options.begin();
		CMenuSwitch::TOptions::const_iterator end = m_options.end();
		for(; it!=end; ++it)
		{
			const CMenuSwitch::SOption& switchOption = *it;
			AnnounceOption(pPlayer, switchOption);
		}
	}
}

bool CMenuSwitch::IsProfileOptionName(const char *pOptionName)
{
	return (pOptionName && stricmp(m_action.c_str(), pOptionName)==0);
}

void CMenuSwitch::AnnounceSwitch(IFlashPlayer* pPlayer)
{
	SFlashVarValue args[5] = {
		m_caption.c_str()
		, m_tooltip.c_str()
		, m_action.c_str()
		, m_disabled
		, g_pGame->GetProfileOptions()->GetOptionValue(m_action.c_str()).c_str()
	};

	pPlayer->Invoke("addSwitch", args, 5);
}

void CMenuSwitch::AnnounceOption(IFlashPlayer* pPlayer, const SOption& option)
{
	SFlashVarValue args2[3] = {
		m_action.c_str()
		, option.m_caption.c_str()
		, option.m_value.c_str()
	};
	pPlayer->Invoke("addSwitchOption", args2, 3);

	TOptionalActions::const_iterator optIt = option.m_optionalActions.begin();
	TOptionalActions::const_iterator optItEnd = option.m_optionalActions.end();
	for (; optIt != optItEnd; ++optIt)
	{
		SFlashVarValue args3[4] = {
			m_action.c_str(),
			option.m_caption.c_str(),
			optIt->m_action.c_str(),
			optIt->m_value.c_str(),
		};
		pPlayer->Invoke("addSwitchAction", args3, 4);
	}
}

const CMenuSwitch::SOption* CMenuSwitch::GetOptionByValue(const char* szValue) const
{
	const SOption* pOption = NULL;
	CMenuSwitch::TOptions::const_iterator it = m_options.begin();
	CMenuSwitch::TOptions::const_iterator end = m_options.end();
	for(; it!=end; ++it)
	{
		const CMenuSwitch::SOption& switchOption = *it;
		if (strcmp(switchOption.m_value, szValue) == 0)
		{
			pOption = &switchOption;
			break;
		}
	}

	return pOption;
}

const CMenuSwitch::SOption* CMenuSwitch::GetOptionByKey(const char* szKey) const
{
	const SOption* pOption = NULL;
	CMenuSwitch::TOptions::const_iterator it = m_options.begin();
	CMenuSwitch::TOptions::const_iterator end = m_options.end();
	for(; it!=end; ++it)
	{
		const CMenuSwitch::SOption& switchOption = *it;
		if (strcmp(switchOption.m_key, szKey) == 0)
		{
			pOption = &switchOption;
			break;
		}
	}

	return pOption;
}

bool CMenuSwitch::GetAndAnnounceOptionByValue(IFlashPlayer* pPlayer, const char* szValue)
{
	const SOption* pOption = GetOptionByValue(szValue);
	CRY_ASSERT(pOption);
	if (pOption)
	{
		AnnounceOption(pPlayer, *pOption);
		return true;
	}
	else
	{
		GameWarning("CMenuSwitch::GetAndAnnounceOptionByValue: Failed to find option: %s", szValue);
	}

	return false;
}

bool CMenuSwitch::GetAndAnnounceOptionByKey(IFlashPlayer* pPlayer, const char* szKey)
{
	const SOption* pOption = GetOptionByKey(szKey);
	CRY_ASSERT(pOption);
	if (pOption)
	{
		AnnounceOption(pPlayer, *pOption);
		return true;
	}
	else
	{
		GameWarning("CMenuSwitch::GetAndAnnounceOptionByKey: Failed to find option key: %s", szKey);
	}

	return false;
}

const char* CMenuSwitch::GetOptionString(int intValue, float floatValue, const char *pStringValue)
{
	CryFixedStringT<32> optionValue;

	CMenuSwitch::TOptions::const_iterator it = m_options.begin();
	CMenuSwitch::TOptions::const_iterator end = m_options.end();
	for(; it!=end; ++it)
	{
		optionValue.clear();

		if (it->m_type == eIPT_Float)
		{
			optionValue.Format("%%.%df", it->m_floatPrecision);
			optionValue.Format(optionValue.c_str(), floatValue);
		}
		else if (it->m_type == eIPT_Int)
		{
			// If the intValue does not equal the floatValue then rounding has been applied and we can't assume this int matches the right option.
			// e.g. g_timelimit of 0.5f comes through as 0.5 float but 5 int, which makes it think it's 5min.
			if (fabsf(floatValue - (float)intValue) < 0.001f)
			{
				optionValue.Format("%d", intValue);
			}
		}
		else if (it->m_type == eIPT_String)
		{
			optionValue = pStringValue;
		}

		if (!optionValue.empty() && stricmp(it->m_value.c_str(), optionValue.c_str())==0)
		{
			return it->m_caption.c_str();
		}
	}

	return NULL;
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////
CMenuResolutionSwitch::CMenuResolutionSwitch()
{
}



CMenuResolutionSwitch::~CMenuResolutionSwitch()
{
}

void CMenuResolutionSwitch::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		m_caption = paramNode->getAttr("caption");
		m_tooltip = paramNode->getAttr("tooltip");
		m_action = paramNode->getAttr("action");

		unsigned int nResolutions = ScreenResolution::GetNumScreenResolutions();
		unsigned int nCurrentIndex = 0;
		for (; nCurrentIndex != nResolutions; ++nCurrentIndex)
		{
			ScreenResolution::SScreenResolution resolution;
			if (ScreenResolution::GetScreenResolutionAtIndex(nCurrentIndex, resolution))
			{
				if(resolution.iWidth>=1024)
				{
					CMenuSwitch::SOption addOption;
					addOption.m_caption = resolution.sResolution.c_str();
					addOption.m_value.Format("%i", nCurrentIndex);
					m_options.push_back(addOption);
				}
			}
		}

		int disabled = 0;
		paramNode->getAttr("disabled", disabled);
		m_disabled = disabled==1;
	}
}
//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


CQuitButton::CQuitButton()
{
}



CQuitButton::~CQuitButton()
{
}



void CQuitButton::Announce(IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		FrontEndUtils::AddPCButton(pPlayer
			, "QuitButton"
			, "LEFT"
			, m_caption.c_str()
			, m_tooltip.c_str()
			, (m_actions.size()>0)?m_actions[0].m_action.c_str():""
			, (m_actions.size()>0)?m_actions[0].m_param.c_str():""
			, m_disabled
			, m_highlightAction.c_str()
			, m_highlightParam.c_str() );
	}
}


//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


CBackButton::CBackButton()
{
}



CBackButton::~CBackButton()
{
}



void CBackButton::Announce(IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		pPlayer->Invoke0("addBackButton");
		CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
		if (pFlashMenu)
		{
			const EControlScheme controlScheme = pFlashMenu->GetCurControlScheme();
			pPlayer->SetVariable("Root.PCButtonContainer.PCBackBtn._visible", (controlScheme==eControlScheme_KeyboardMouse || controlScheme==eControlScheme_Keyboard));
		}
	}
}



void CBackButton::OnControlSchemeChanged(const EControlScheme controlScheme)
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (!pFlashMenu)
		return;

	IFlashPlayer* pFlashPlayer = pFlashMenu->GetFlash();
	if (!pFlashPlayer)
		return;

	pFlashPlayer->SetVariable("Root.PCButtonContainer.PCBackBtn._visible", (controlScheme==eControlScheme_KeyboardMouse || controlScheme==eControlScheme_Keyboard));
}


//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


CApplyButton::CApplyButton()
{
}



CApplyButton::~CApplyButton()
{
}



void CApplyButton::Announce(IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		pPlayer->Invoke0("addApplyButton");
		CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
		if (pFlashMenu)
		{
			const EControlScheme controlScheme = pFlashMenu->GetCurControlScheme();
			pPlayer->SetVariable("Root.PCButtonContainer.PCApplyBtn._visible", (controlScheme==eControlScheme_KeyboardMouse || controlScheme==eControlScheme_Keyboard));
		}
	}
}



void CApplyButton::OnControlSchemeChanged(const EControlScheme controlScheme)
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (!pFlashMenu)
		return;

	IFlashPlayer* pFlashPlayer = pFlashMenu->GetFlash();
	if (!pFlashPlayer)
		return;

	pFlashPlayer->SetVariable("Root.PCButtonContainer.PCApplyBtn._visible", (controlScheme==eControlScheme_KeyboardMouse || controlScheme==eControlScheme_Keyboard));
}


//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


CApplyNoCmdButton::CApplyNoCmdButton()
{
}



CApplyNoCmdButton::~CApplyNoCmdButton()
{
}



void CApplyNoCmdButton::Announce(IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		pPlayer->Invoke0("addApplyNoCmdButton");
		CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
		if (pFlashMenu)
		{
			const EControlScheme controlScheme = pFlashMenu->GetCurControlScheme();
			pPlayer->SetVariable("Root.PCButtonContainer.PCApplyBtn._visible", (controlScheme==eControlScheme_KeyboardMouse || controlScheme==eControlScheme_Keyboard));
		}
	}
}



void CApplyNoCmdButton::OnControlSchemeChanged(const EControlScheme controlScheme)
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (!pFlashMenu)
		return;

	IFlashPlayer* pFlashPlayer = pFlashMenu->GetFlash();
	if (!pFlashPlayer)
		return;

	pFlashPlayer->SetVariable("Root.PCButtonContainer.PCApplyBtn._visible", (controlScheme==eControlScheme_KeyboardMouse || controlScheme==eControlScheme_Keyboard));
}


//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


CDefaultButton::CDefaultButton()
{
}



CDefaultButton::~CDefaultButton()
{
}



void CDefaultButton::Announce(IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		pPlayer->Invoke0("addDefaultButton");
		CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
		if (pFlashMenu)
		{
			const EControlScheme controlScheme = pFlashMenu->GetCurControlScheme();
			pPlayer->SetVariable("Root.PCButtonContainer.PCDefaultBtn._visible", (controlScheme==eControlScheme_KeyboardMouse || controlScheme==eControlScheme_Keyboard));
		}
	}
}



void CDefaultButton::OnControlSchemeChanged(const EControlScheme controlScheme)
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (!pFlashMenu)
		return;

	IFlashPlayer* pFlashPlayer = pFlashMenu->GetFlash();
	if (!pFlashPlayer)
		return;

	pFlashPlayer->SetVariable("Root.PCButtonContainer.PCDefaultBtn._visible", (controlScheme==eControlScheme_KeyboardMouse || controlScheme==eControlScheme_Keyboard));
}



//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////



CMenuLanguageSelection::CMenuLanguageSelection()
{
}



CMenuLanguageSelection::~CMenuLanguageSelection()
{
}



void CMenuLanguageSelection::Announce(IFlashPlayer* pPlayer)
{
	if(!pPlayer)
		return;

	const bool confirmSwapped = (gEnv->pInput->GetPlatformFlags() & eIPF_SwapFrontEndForwardAndBack)!=0;
	EControllerButtonFrame buttonImage = confirmSwapped ? eButton_B_Circle : eButton_A_Cross;

	int max = ILocalizationManager::ePILID_MAX_OR_INVALID;
	bool foundAny = false;
	for(int i=0; i<max; ++i)
	{
		ILocalizationManager::EPlatformIndependentLanguageID id = (ILocalizationManager::EPlatformIndependentLanguageID)i;
		ILocalizationManager::TLocalizatonBitfield isLanguageSupportedBitField = gEnv->pSystem->GetLocalizationManager()->IsLanguageSupported(id);
		if(isLanguageSupportedBitField==0)
			continue;

		const char *languageName = gEnv->pSystem->GetLocalizationManager()->LangNameFromPILID(id);
		assert(languageName);
		CryFixedStringT<64> caption;
		caption.Format("@menu_lansel_%s", languageName);

		SFlashVarValue buttonData[9] = {
			caption.c_str()
			, ""
			, "set_language"
			, languageName
			, false
			, ""
			, ""
			, (int)buttonImage
			, (int)id
		};

		pPlayer->Invoke("addSelectLanguageButton", buttonData, ARRAY_COUNT(buttonData) );
		foundAny = true;
	}

	if(!foundAny)
	{
		FrontEndUtils::AddButton( pPlayer, "@menu_lansel_english", "@menu_lansel_english_tooltip", "set_language", "english", false, "", "");
	}
}


//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


CMenuE3Switch::CMenuE3Switch()
{
}



CMenuE3Switch::~CMenuE3Switch()
{
}



void CMenuE3Switch::Announce(IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		int val = 0;
		if(ICVar* pCVar = gEnv->pConsole->GetCVar("r_StereoMode"))
		{
			val = (pCVar->GetIVal()==2) ? 1 : 0;
		}
		SFlashVarValue args[5] = {
			m_caption.c_str()
			, m_tooltip.c_str()
			, m_action.c_str()
			, m_disabled
			, val
		};

		pPlayer->Invoke("addSwitch", args, 5);

		CMenuSwitch::TOptions::const_iterator it = m_options.begin();
		CMenuSwitch::TOptions::const_iterator end = m_options.end();
		for(; it!=end; ++it)
		{
			SFlashVarValue args2[3] = {
				m_action.c_str()
				, it->m_caption.c_str()
				, it->m_value.c_str()
			};

			pPlayer->Invoke("addSwitchOption", args2, 3);
		}
	}
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


CMenuNavigationInput::CMenuNavigationInput()
{
}



CMenuNavigationInput::~CMenuNavigationInput()
{
}



void CMenuNavigationInput::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		m_navigation = paramNode->getAttr("navigation");
		m_action = paramNode->getAttr("action");
		m_param = paramNode->getAttr("param");
	}
}



void CMenuNavigationInput::Announce(IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		SFlashVarValue args[3] = {
			m_navigation.c_str()
			, m_action.c_str()
			, m_param.c_str()
		};

		pPlayer->Invoke("addNavigationInput", args, 3);
	}
}


//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


CMenuVideo::CMenuVideo()
: m_path("")
, m_overlay("")
, m_flags(eVideoFlag_Default)
, m_skippable(-1)
{
}



CMenuVideo::~CMenuVideo()
{
}



void CMenuVideo::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		uint16 flags = m_flags;
		int var = flags&eVideoFlag_Background;
		paramNode->getAttr("background", var);
		if(var!=0)
		{
			flags |= eVideoFlag_Background;
		}
		else
		{
			flags &= ~eVideoFlag_Background;
		}

		var = flags&eVideoFlag_MusicFadeInsteadPause;
		paramNode->getAttr("fademusic", var);
		if(var!=0)
		{
			flags |= eVideoFlag_MusicFadeInsteadPause;
		}
		else
		{
			flags &= ~eVideoFlag_MusicFadeInsteadPause;
		}

		var = flags&eVideoFlag_CoverFullScreen;
		paramNode->getAttr("coverfullscreen", var);
		if(var!=0)
		{
			flags |= eVideoFlag_CoverFullScreen;
		}
		else
		{
			flags &= ~eVideoFlag_CoverFullScreen;
		}

		var = flags&eVideoFlag_KeepAspectRatio;
		paramNode->getAttr("keepaspectratio", var);
		if(var!=0)
		{
			flags |= eVideoFlag_KeepAspectRatio;
		}
		else
		{
			flags &= ~eVideoFlag_KeepAspectRatio;
		}

		paramNode->getAttr("skippable", m_skippable);

		var = flags&eVideoFlag_ForceSubtitles;
		paramNode->getAttr("forceSubtitles", var);
		if(var!=0)
		{
			flags |= eVideoFlag_ForceSubtitles;
		}
		else
		{
			flags &= ~eVideoFlag_ForceSubtitles;
		}

		var = flags&eVideoFlag_BlackBackground;
		paramNode->getAttr("blackbackground", var);
		if(var!=0)
		{
			flags |= eVideoFlag_BlackBackground;
		}
		else
		{
			flags &= ~eVideoFlag_BlackBackground;
		}

		m_flags = flags;
		m_path = paramNode->getAttr("path");
		const char* overlay = paramNode->getAttr("overlay");
		if(overlay!=NULL && overlay[0]!='\0')
		{
			m_overlay = overlay;
		}
	}
}



void CMenuVideo::Announce(IFlashPlayer* pPlayer)
{
	uint16 flags = m_flags;

	if(m_skippable==0)
	{
		flags &= ~eVideoFlag_Skippable;
	}
	else if(m_skippable==1)
	{
		flags |= eVideoFlag_Skippable;
	}
	else if(m_skippable==2)
	{
		string hashString("");
		hashString.Format("%d", CryStringUtils::CalculateHash(m_path.c_str()));
		string legalScreensDone = g_pGame->GetProfileOptions()->GetOptionValue("SkippableVideoHashs");

		size_t found = legalScreensDone.find(hashString);
		if(found!=string::npos)
		{
			flags |= eVideoFlag_Skippable;
		}
		else
		{
			flags &= ~eVideoFlag_Skippable;
			legalScreensDone.append("|");
			legalScreensDone.append(hashString);
			g_pGame->GetProfileOptions()->SetOptionValue("SkippableVideoHashs", legalScreensDone.c_str());
			g_pGame->GetProfileOptions()->SaveProfile(ePR_Options);
		}
	}

	CFlashFrontEnd* menu = g_pGame->GetFlashMenu();
	if(menu)
	{
		menu->GetVideo()->PlayVideo(m_path.c_str(), flags, g_pGame->GetFlashMenu(), m_overlay.empty() ? "" : m_overlay.c_str());
	}
}


//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


CMenuCampaignIntroVideo::CMenuCampaignIntroVideo()
: CMenuVideo()
{
}



CMenuCampaignIntroVideo::~CMenuCampaignIntroVideo()
{
}



void CMenuCampaignIntroVideo::Initialize(const XmlNodeRef paramNode)
{
	CMenuVideo::Initialize(paramNode);
}



void CMenuCampaignIntroVideo::Announce(IFlashPlayer* pPlayer)
{
	CFlashFrontEnd* pFlash = g_pGame->GetFlashMenu();
	if(pFlash)
	{
		uint16 flags = m_flags;
		
		CPersistantStats* pStats = g_pGame->GetPersistantStats();
		CRY_ASSERT(pStats != NULL);

		int iFound = pStats->GetStat("intro", EMPS_SPVideoByName);
		if ((iFound & eDatabaseStatValueFlag_Available))
		{
			flags |= eVideoFlag_Skippable;
		}
		else
		{
			flags &= ~eVideoFlag_Skippable;
		}

		pFlash->GetVideo()->PlayVideo(m_path.c_str(), flags, this, m_overlay.empty() ? "" : m_overlay.c_str());
	}
}



void CMenuCampaignIntroVideo::OnVideoFinished(const bool finishedCorrectly)
{
	CFlashFrontEnd* pFlash = g_pGame->GetFlashMenu();
	if (pFlash)
	{
		pFlash->VideoUnlocked("intro");
		pFlash->StartLevel();
	}
}



//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


CMenuSubScreen::CMenuSubScreen()
{
}



CMenuSubScreen::~CMenuSubScreen()
{
}



void CMenuSubScreen::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		m_path = paramNode->getAttr("path");
	}
}



void CMenuSubScreen::Announce(IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		pPlayer->Invoke1("addSubScreen", m_path.c_str());
	}
}

#ifndef _RELEASE
void CMenuSubScreen::Update(float frameTime)
{
	if(g_pGame->GetHUD()->GetCVars()->menu_debugScreenStack)
	{
		CryWatch("SubScreen: %s", m_path.c_str());
	}
}
#endif

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


CMenuScreen::CMenuScreen() 
: CMenuObject()
, m_screenClassType(eMSCT_Screen)
, m_screen(eFFES_unknown)
, m_returnTo("")
, m_currentHighlight(0)
, m_buttonsXPos(-540) // default button x pos
, m_buttonsYPos(0)
, m_maxButtons(0)
, m_buttonsChange(40)
, m_buttonAlignment(eBA_center)
, m_audioIndex(0)
{
	m_flags = (gEnv->bMultiplayer ? DEFAULT_MENUSCREEN_FLAGS_MP : DEFAULT_MENUSCREEN_FLAGS_SP);
}



CMenuScreen::~CMenuScreen()
{
	int i = 0;
	i = i + 1;
	if (i != 0)
	{
		int j = 0;
		j = j + 1;
	}
}

void CMenuScreen::ReadFlag(const XmlNodeRef paramNode, const char* name, EFlashMenuScreenFlags flag)
{
	int flagValue = 0;
	if (paramNode->getAttr(name, flagValue))
	{
		if (flagValue)
			m_flags |= flag;
		else
			m_flags &= ~flag;
	}
}

void CMenuScreen::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		m_name = paramNode->getAttr("name");
		m_title = paramNode->getAttr("title");
		m_screen = KEY_BY_VALUE(m_name.c_str(), gFrontEndScreens);

		const char* audioName = paramNode->getAttr("audio");
		CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
		CRY_ASSERT(pFlashFrontEnd);
		if (pFlashFrontEnd)
		{
			m_audioIndex = pFlashFrontEnd->GetAudio()->GetAudioIndex(audioName);
		}

		ReadFlag(paramNode, "keepHighlight", eFMSF_RememberHighlight);
		ReadFlag(paramNode, "keepInStack", eFMSF_KeepInStack);
		ReadFlag(paramNode, "noProfileDisplay", eFMSF_NoProfileDisplay);
		ReadFlag(paramNode, "tabSwitchPrevious", eFMSF_AllowTabSwitchingPrevious);
		ReadFlag(paramNode, "tabSwitchNext", eFMSF_AllowTabSwitchingNext);
		ReadFlag(paramNode, "verticalLine", eFMSF_ShowLine);
		ReadFlag(paramNode, "returnImmediately", eFMSF_ReturnImmediately);
		ReadFlag(paramNode, "noIngameBackground", eFMSF_NoIngameBackground);
		ReadFlag(paramNode, "dimBackground", eFMSF_DimBackground);
		
		
		paramNode->getAttr("buttonsXPos", m_buttonsXPos);
		paramNode->getAttr("buttonsYPos", m_buttonsYPos);
		paramNode->getAttr("maxButtons", m_maxButtons);
		paramNode->getAttr("buttonChange", m_buttonsChange);
		m_returnTo = paramNode->getAttr("returnTo");

		if (const char* alignment = paramNode->getAttr("buttonAlignment"))
		{
			if (stricmp(alignment,"center")==0)
				m_buttonAlignment = eBA_center;
			else if (stricmp(alignment,"below")==0)
				m_buttonAlignment = eBA_below;
			else if (stricmp(alignment,"above")==0)
				m_buttonAlignment = eBA_above;
		}

		g_pGame->GetFlashMenu()->GetPadButtonDisplay()->FindButtonSet("standard", m_padButtons); // Always show default buttons

		CGameXmlParamReader paramReader(paramNode);

		const int numChildren = paramReader.GetUnfilteredChildCount();
		m_objects.reserve( paramReader.GetFilteredChildCount() );
		for(int i = 0; i < numChildren; ++i)
		{
			const XmlNodeRef childNode = paramReader.GetFilteredChildAt(i);
			if((childNode != NULL) && ShouldInitialize(childNode))
			{
				const char* childName = childNode->getTag();

				if (!stricmp( childName, "PadIconSet"))
				{
					CPadButtonsDisplay::SPadButtonSet padButtonSet;
					const char *buttonSetName = childNode->getAttr("name");
					if (!buttonSetName || buttonSetName[0] == '\0')
					{
						m_padButtons.Clear();
					}
					else if (g_pGame->GetFlashMenu()->GetPadButtonDisplay()->FindButtonSet(buttonSetName, padButtonSet) == false)
					{
						CryLog("Failed to find pad button set, make sure it's defined in PadButtonsDisplay");
					}
					else
					{
						m_padButtons = padButtonSet;
					}
				}
				else if (!stricmp(childName, "PadIcon"))
				{
					CPadButtonsDisplay::SPadButton button;
					button.Initialize(childNode);

					m_padButtons.AddOrInsert(button);
				}
				else
				{
					CMenuObject* pCreatedChild = InitializeChild(childNode);
					if (!pCreatedChild)
					{
						CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CMenuScreen::Initialize: Failed to initialize child: '%s'", childNode->getTag());
					}
				}
			}
		}
	}
}


/*static*/ CMenuObject* CMenuScreen::CreateCommonMenuObject(const char* childName)
{
	CMenuObject* pCreatedObject = NULL;

	if(!stricmp(childName, "Button"))
	{
		pCreatedObject = new CMenuButton();
	}
	else if(!stricmp(childName, "Slider"))
	{
		pCreatedObject = new CMenuSlider();
	}
	else if(!stricmp(childName, "OverscanBordersSizer"))
	{
		pCreatedObject = new CMenuOverscanBordersSizer();
	}
	else if(!stricmp(childName, "Switch"))
	{
		pCreatedObject = new CMenuSwitch();
	}
	else if(!stricmp(childName, "QuitButton"))
	{
		pCreatedObject = new CQuitButton();
	}
	else if(!stricmp(childName, "BackButton"))
	{
		pCreatedObject = new CBackButton();
	}
	else if(!stricmp(childName, "ApplyButton"))
	{
		pCreatedObject = new CApplyButton();
	}
	else if(!stricmp(childName, "ApplyNoCmdButton"))
	{
		pCreatedObject = new CApplyNoCmdButton();
	}
	else if(!stricmp(childName, "DefaultButton"))
	{
		pCreatedObject = new CDefaultButton();
	}
	else if (!stricmp(childName, "SwitchResolution"))
	{
		pCreatedObject = new CMenuResolutionSwitch();
	}
	else if (!stricmp(childName, "LanguageSelection"))
	{
		pCreatedObject = new CMenuLanguageSelection();
	}
	else if(!stricmp(childName, "TextField"))
	{
		pCreatedObject = new CMenuTextField();
	}
	else if(!strcmp(childName, "TextField_MyCrysisEmail"))
	{
		pCreatedObject = new CMenuTextField_MyCrysisEmail();
	}
	else if(!strcmp(childName, "TextField_MyCrysisPassword"))
	{
		pCreatedObject = new CMenuTextField_MyCrysisPassword();
	}
	else if(!strcmp(childName, "TextField_ClanTag"))
	{
		pCreatedObject = new CMenuTextField_ClanTag();
	}
	else if(!stricmp(childName, "SwitchGamemodeOption"))
	{
		pCreatedObject = new CMenuSwitchGamemodeOption();
	}
	else if(!stricmp(childName, "NavigationInput"))
	{
		pCreatedObject = new CMenuNavigationInput();
	}
	else if(!stricmp(childName, "ExpandableButton"))
	{
		pCreatedObject = new CMenuExpandableButton();
	}
	else if(!stricmp(childName, "GamemodesFilter"))
	{
		pCreatedObject = new CMenuGamemodesFilter();
	}
	else if(!stricmp(childName, "MPPlaylists"))
	{
		pCreatedObject = new CMenuMPPlaylists();
	}
	else if(!stricmp(childName, "MPRankList"))
	{
		pCreatedObject = new CMenuMPRankList();
	}
	else if(!stricmp(childName, "MPGameModeButton"))
	{
		pCreatedObject = new CMenuMPGameModeButton();
	}
	else if(!stricmp(childName, "MPVariantList"))
	{
		pCreatedObject = new CMenuMPVariantList();
	}
	else if(!stricmp(childName, "PerkCustomization"))
	{
		pCreatedObject = new CMenuPerkCustomization();
	}
	else if(!stricmp(childName, "ResumeCampaignButton"))
	{
		pCreatedObject = new CResumeCampaignButton();
	}
	else if(!stricmp(childName, "SaveGameButton"))
	{
		pCreatedObject = new CSaveGameButton();
	}
	else if(!stricmp(childName, "LoadMenu"))
	{
		pCreatedObject = new CMenuLoad();
	}
	else if(!stricmp(childName, "Stats"))
	{
		pCreatedObject = new CMenuStats();
	}
	else if(!stricmp(childName, "CampaignStats"))
	{
		pCreatedObject = new CMenuCampaignStats();
	}
	else if(!stricmp(childName, "LevelStats"))
	{
		pCreatedObject = new CMenuLevelStats();
	}
	else if(!stricmp(childName, "ReplayMissionButton"))
	{
		pCreatedObject = new CMenuReplayMissionButton();
	}
	else if(!stricmp(childName, "TutorialButton"))
	{
		pCreatedObject = new CMenuTutorialButton();
	}
	else if(!stricmp(childName, "ReplayMenuButton"))
	{
		pCreatedObject = new CMenuReplayMenuButton();
	}
	else if(!stricmp(childName, "S3DMenuButton"))
	{
		pCreatedObject = new CMenuS3DMenuButton();
	}
	else if(!stricmp(childName, "StereoOptionsSwitch"))
	{
		pCreatedObject = new CMenuStereoOptionsSwitch();
	}
	else if(!stricmp(childName, "DropdownBox"))
	{
		pCreatedObject = new CMenuDropdownBox();
	}
	else if(!stricmp(childName, "SysSpecSwitch"))
	{
		pCreatedObject = new CMenuSysSpecSwitch();
	}
	else if(!stricmp(childName, "StereoOptionsSwitch"))
	{
		pCreatedObject = new CMenuStereoOptionsSwitch();
	}
	else if(!stricmp(childName, "MSAASelector"))
	{
		pCreatedObject = new CMSAASelector();
	}
	else if(!stricmp(childName, "MPPrivateMatchGamemodeList"))
	{
		pCreatedObject = new CMenuMPPrivateMatchGamemodeList();
	}
	else if(!stricmp(childName, "MPPrivateMatchVariantList"))
	{
		pCreatedObject = new CMenuMPPrivateMatchVariantList();
	}
	else if(!stricmp(childName, "SwitchWeapon"))
	{
		pCreatedObject = new CMenuSwitchWeaponOption();
	}
	else if(!stricmp(childName, "ButtonGroup"))
	{
		pCreatedObject = new CMenuButtonGroup();
	}
	else if(!stricmp(childName, "MPLevelList"))
	{
		pCreatedObject = new CMenuMPLevelList();
	}
	else if(!stricmp(childName, "MPReincarnation"))
	{
		pCreatedObject = new CMenuReincarnation();
	}
	else if (!stricmp(childName, "ServiceRecord"))
	{
		pCreatedObject = new CMenuServiceRecord();
	}
	else if (!stricmp(childName, "PlayerProfile"))
	{
		pCreatedObject = new CMenuPlayerProfile();
	}
	else if (!stricmp(childName, "LoadGameButton"))
	{
		pCreatedObject = new CLoadGameButton();
	}
	else if (!stricmp(childName, "StorageButton"))
	{
		pCreatedObject = new CStorageButton();
	}
	else if (!stricmp(childName, "NewDisplayButton"))
	{
		pCreatedObject = new CMenuButtonNewDisplay();
	}
	else if (!stricmp(childName, "CustomEquipmentButton"))
	{
		pCreatedObject = new CMenuButtonCustomEquipment();
	}
	else if (!stricmp(childName, "PiiButton"))
	{
		pCreatedObject = new CMenuButtonPii();
	}
	else if (!stricmp(childName, "ServerFilterDropDown"))
	{
		pCreatedObject = new CMenuServerlistFilterDropDown();
	}
	else if (!stricmp(childName, "ServerFilterDropDownVariant"))
	{
		pCreatedObject = new CMenuVariantServerlistFilterDropDown();
	}
	else if (!stricmp(childName, "ServerFilterDropDownMapList"))
	{
		pCreatedObject = new CMenuMapListServerlistFilterDropDown();
	}
	else if (!stricmp(childName, "ServerFilterCheckBox"))
	{
		pCreatedObject = new CMenuServerlistFilterCheckBox();
	}
	else if (!stricmp(childName, "ServerFilterTextField"))
	{
		pCreatedObject = new CMenuServerlistFilterTextField();
	}
	else if (!stricmp(childName, "ModCampaignButton"))
	{
		pCreatedObject = new CMenuModCampaignButton();
	}
	else if (!stricmp(childName, "ModsScreenButton"))
	{
		pCreatedObject = new CMenuModsScreenButton();
	}
	else if (!stricmp(childName, "TutorialSectionButton"))
	{
		pCreatedObject = new CMenuDataTutorial();
	}
	else if (!stricmp(childName, "StartGameButton"))
	{
		pCreatedObject = new CMenuButtonStartGame();
	}
	else if (!stricmp(childName, "SwitchGameMode"))
	{
		pCreatedObject = new CMenuSwitchGameMode();
	}

	return pCreatedObject;
}

CMenuObject* CMenuScreen::InitializeChild(const XmlNodeRef paramNode)
{
	CRY_ASSERT(paramNode != NULL);
	if (paramNode == NULL)
		return NULL;

	CMenuObject* pCreatedObject = CMenuObject::InitializeChild(paramNode);
	if (pCreatedObject)
		return pCreatedObject;

	const char* childName = paramNode->getTag();

	if (pCreatedObject = CreateCommonMenuObject(childName)) // Created common menu object. Can be used as subobjects.
	{
		// ..
	}
	else if(!stricmp(childName, "SubScreen")) // MenuScreen specific menu objects..
	{
		pCreatedObject = new CMenuSubScreen();
	}
	else if(!stricmp(childName, "WeaponCustomization"))
	{
		pCreatedObject = new CMenuWeaponCustomization();
	}
	else if(!stricmp(childName, "ObjectivesMap"))
	{
		pCreatedObject = new CMenuObjectivesMap();
	}
	else if(!stricmp(childName, "Credits"))
	{
		pCreatedObject = new CMenuCredits();
	}
	else if(!stricmp(childName, "DigitalManual"))
	{
		pCreatedObject = new CMenuDigitalManual();
	}
	else if(!stricmp(childName, "RadarMap"))
	{
		pCreatedObject = static_cast<CMenuObject*>(new CMenuRadarMap());
	}
	else if(!stricmp(childName, "MPOSAssessmentCategories"))
	{
		pCreatedObject = new CMenuMPOSAssessmentsCategories();
	}
	else if(!stricmp(childName, "MPOSAssessments"))
	{
		pCreatedObject = new CMenuMPOSAssessmentsDetails();
	}
	else if(!stricmp(childName, "AssessmentSubScreen"))
	{
		pCreatedObject = new CMenuAssessmentSubScreen();
	}
	else if(!stricmp(childName, "MPOSAssessmentDisplayUpdater"))
	{
		pCreatedObject = new CMenuAssessmentDisplayUpdater();
	}
	else if(!stricmp(childName, "MPChallengeBar"))
	{
		pCreatedObject =  new CMenuMPChallengeBar();
	}
	else if(!stricmp(childName, "MPNewYorkFeed"))
	{
		pCreatedObject =  new CMenuMPNewYorkFeed();
	}
	else if(!stricmp(childName, "MPNewYorkFeedBar"))
	{
		pCreatedObject =  new CMenuMPNewYorkFeedBar();
	}
	else if(!stricmp(childName, "MPEquipmentSelect"))
	{
		pCreatedObject =  new CMenuMPEquipmentSelect();
	}
	else if(!stricmp(childName, "MPEquipmentCustomise"))
	{
		pCreatedObject =  new CMenuMPEquipmentCustomise();
	}
	else if(!stricmp(childName, "MPNetworkDebug"))
	{
		pCreatedObject =  new CMenuMPNetworkDebug();
	}
	else if(!stricmp(childName, "MPXPProgression"))
	{
		pCreatedObject =  new CMenuMPXPProgression();
	}
	else if(!stricmp(childName, "MPProgressionUnlocks"))
	{
		pCreatedObject =  new CMenuMPProgresionUnlocks();
	}
	else if (!stricmp(childName, "ToSDownloader"))
	{
		pCreatedObject = new CMenuToSDownloader();
	}
	else if(!stricmp(childName, "Video"))
	{
		pCreatedObject = new CMenuVideo();
	}
	else if(!stricmp(childName, "CampaignIntroVideo"))
	{
		pCreatedObject = new CMenuCampaignIntroVideo();
	}
	else if(!stricmp(childName, "DogtagGrid"))
	{
		pCreatedObject = new CMenuDogtagGrid();
	}
	else if(!stricmp(childName, "Showroom"))
	{
		pCreatedObject = new CMenuScreenShowroom();
	}
	else if (!stricmp(childName, "tutorialbox"))
	{
		pCreatedObject = new CMenuDataTutorialBox(paramNode);
	}
	else if (!stricmp(childName, "menu3dModels"))
	{
		pCreatedObject = new CMenuRender3DModelMgrMenuObject();
	}
	else if(!stricmp(childName, "MultiplayerLoader"))
	{
		pCreatedObject = new CMenuMultiplayerLoader();
	}
	else if (!stricmp(childName, "BlazeLogin"))
	{
		pCreatedObject = new CMenuBlazeLogin();
	}
	else if (!stricmp(childName, "BlazeCreate"))
	{
		pCreatedObject = new CMenuBlazeCreate();
	}
	else if (!stricmp(childName, "BlazeCreateCountryDoB"))
	{
		pCreatedObject = new CMenuBlazeSelectCountryDoB();
	}
	else if (!stricmp(childName, "BlazePersona"))
	{
		pCreatedObject = new CMenuBlazePersona();
	}
	else if (!stricmp(childName, "BlazeToS"))
	{
		pCreatedObject = new CMenuBlazeToS();
	}
#if PERSISTANTS_STATS_DEBUG_SCREEN
	else if(!stricmp(childName, "PersistantStatsDebugScreen"))
	{
		pCreatedObject = new CPersistantStatsDebugScreen();
	}
#endif //#if PERSISTANTS_STATS_DEBUG_SCREEN

	else
	{
		CRY_ASSERT_MESSAGE( 0, string().Format( "Unhandled node name '%s'", childName ).c_str() );
		return NULL;
	}

	CRY_ASSERT(pCreatedObject != NULL);

	if (pCreatedObject)
	{
		pCreatedObject->Initialize(paramNode);
		m_objects.push_back(pCreatedObject);
	}

	return pCreatedObject;
}



bool CMenuScreen::SetPadButtonDisplay(const char* szName)
{
	CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();
	CRY_ASSERT(pFlashFrontEnd != NULL);

	CPadButtonsDisplay::SPadButtonSet padButtonSet;
	bool bResult = pFlashFrontEnd->GetPadButtonDisplay()->FindButtonSet(szName, padButtonSet);
	if (!bResult)
	{
		GameWarning("CMenuModScreen::UpdatePadButtonDisplay: Failed to get pad button set: %s", szName);
		return false;
	}
	CPadButtonsDisplay* pPadButtonsDisplay = pFlashFrontEnd->GetPadButtonDisplay();
	CRY_ASSERT(pPadButtonsDisplay != NULL);
	CPadButtonsDisplay::SPadButtonGroup &padButtonGroup = pPadButtonsDisplay->GetPadButtonGroup(CPadButtonsDisplay::ePBG_Menu);

	padButtonGroup.SetCurrentButtonSet(padButtonSet);
	padButtonGroup.UpdateButtonsDisplay();

	m_padButtons = padButtonSet;

	if ( (pFlashFrontEnd->GetCurControlScheme() != eControlScheme_Keyboard) && 
			 (pFlashFrontEnd->GetCurControlScheme() != eControlScheme_KeyboardMouse) )
	{
		padButtonGroup.SetVisible(true); // Must be called since pad buttons changed here
	}

	return true;
}



/*static*/ bool CMenuScreen::ShouldInitialize(const XmlNodeRef paramNode)
{
	if(!paramNode)
		return false;

	bool result = true;

	const char *platforms = paramNode->getAttr("platform");
	if((platforms != NULL) && (platforms[0]))
	{
#if defined(XENON)
		result = (strstr(platforms, "xbox")!=0);
#elif defined(PS3)
		result = (strstr(platforms, "ps3")!=0);
#else
		result = (strstr(platforms, "pc")!=0);
#endif
	}

	if (result)
	{
		int attr = 0;

		bool EPD = (g_pGameCVars->g_EPD == g_pGameCVars->g_frontEndRequiredEPD);
		if(paramNode->getAttr("EPD", attr))						// EPD Build
		{
			result = (attr == 1) == EPD;
		}
	}


#if MENU_REMOVE_DEV_ATTRIBUTES
	if (result)
	{
		int devAttr = 0;

		bool bShowDev = (g_pGameCVars->g_EnableDevMenuOptions!=0);
#if defined(_RELEASE)
		bShowDev = false;
#endif

		if(paramNode->getAttr("DEV", devAttr) && !bShowDev)
		{
			if (devAttr == 1)
			{
				result = false;
			}
		}
	}
#endif

	//Get the devlevel attribute
	int devLevel = 0;
	if (paramNode->getAttr("DEVLEVEL", devLevel))
	{
#if MENU_SUPPORT_DEVLEVEL_ATTRIBUTE 
		if (devLevel > g_pGameCVars->g_craigNetworkDebugLevel)
		{
			result = false;
		}
#else // #if MENU_SUPPORT_DEVLEVEL_ATTRIBUTE 
		return false;
#endif // #if MENU_SUPPORT_DEVLEVEL_ATTRIBUTE 
	}



	return result;
}

void CMenuScreen::AnnounceScreen(IFlashPlayer* pPlayer, bool announcePadbuttons)
{
	if(pPlayer)
	{
		CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
		assert(pFlashFrontEnd != NULL);
		if (pFlashFrontEnd)
		{
			if (!pFlashFrontEnd->IsCustomizing())
			{
				pFlashFrontEnd->GetAudio()->SetAudioFromScreen(m_audioIndex, m_screen);
				pFlashFrontEnd->GetAudio()->PlaySound(CFrontEndAudio::eFES_EnterScreen, true);
				pFlashFrontEnd->GetAudio()->PlaySound(CFrontEndAudio::eFES_Ambient, true);
			}
			CPadButtonsDisplay* pPadButtonsDisplay = pFlashFrontEnd->GetPadButtonDisplay();
			CRY_ASSERT(pPadButtonsDisplay != NULL);
			if (pPadButtonsDisplay)
			{
				CPadButtonsDisplay::SPadButtonGroup &padButtonGroup = pPadButtonsDisplay->GetPadButtonGroup(CPadButtonsDisplay::ePBG_Menu);
				padButtonGroup.SetShouldShow(announcePadbuttons);

				if(announcePadbuttons)
				{
					padButtonGroup.SetCurrentButtonSet(m_padButtons);
					padButtonGroup.UpdateButtonsDisplay();

					// Only show pad button display if not using keyboard scheme
					if (pPadButtonsDisplay->IsControlSchemeThatShouldBeVisible(pFlashFrontEnd->GetCurControlScheme()))
					{
						padButtonGroup.SetVisible(true);
					}
				}
			}
		}

		SFlashVarValue pArgs[] = {
			m_buttonsXPos
			, m_buttonsYPos
			, ((m_flags & eFMSF_ShowLine)!=0)
			, m_maxButtons
			, m_title.c_str()
			, (int)m_buttonAlignment
			, m_buttonsChange
			, ((m_flags & eFMSF_DimBackground)!=0)
		};

		pPlayer->Invoke("addScreen", pArgs, ARRAY_COUNT(pArgs));

#if defined(XENON) || defined(PS3)
		pPlayer->SetVariable("Root.ProfileDisplay._visible", false);
#else
		pPlayer->SetVariable("Root.ProfileDisplay._visible", ShouldDisplayProfile());
#endif

		Announce(pPlayer); // Calls inherited one which calls for all children
	}
	if(m_flags&eFMSF_ReturnImmediately)
		g_pGame->GetFlashMenu()->Execute(CFlashFrontEnd::eFECMD_gotoPageInStack, m_returnTo.c_str());
}


void CMenuScreen::Close()
{
	CMenuObject::Close();

	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	if (pFlashFrontEnd)
	{
		CFrontEndAudio *pFrontEndAudio = pFlashFrontEnd->GetAudio();
		CRY_ASSERT(pFrontEndAudio);
		pFrontEndAudio->PlaySound(CFrontEndAudio::eFES_Ambient, false);
		pFrontEndAudio->PlaySound(CFrontEndAudio::eFES_LeaveScreen, true);
		if (pFrontEndAudio->ShouldStopEnterScreenSignalOnLeave())
		{
			CryLog("CMenuScreen::Close() stopping EnterScreen signal as ShouldStopEnterScreenOnLeave");
			pFrontEndAudio->PlaySound(CFrontEndAudio::eFES_EnterScreen, false);
		}
	}
}



void CMenuScreen::Update(float frameTime)
{
	TObjects::iterator it = m_objects.begin();
	TObjects::const_iterator end = m_objects.end();
	for(; it!=end; ++it)
	{
		CMenuObject* pObject = (*it);
		pObject->Update(frameTime);
	}
}


void CMenuScreen::OnControlSchemeChanged( const EControlScheme curControlScheme )
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	IFlashPlayer* pFlashPlayer = pFlashMenu ? pFlashMenu->GetFlash() : NULL;
	if (pFlashPlayer)
	{
		pFlashPlayer->Invoke1("ControlSchemeChanged", SFlashVarValue(curControlScheme));
	}

	CMenuObject::OnControlSchemeChanged(curControlScheme);
}


//////////////////////////////////////////////////////////////////////////


CMenuButtonGroup::CMenuButtonGroup()
{
}



CMenuButtonGroup::~CMenuButtonGroup()
{
	TSubMenuObjects::const_iterator it = m_subMenuObjects.begin();
	TSubMenuObjects::const_iterator end = m_subMenuObjects.end();
	for(; it!=end; ++it)
	{
		CMenuSubButtonGroup* pObject = (*it);
		delete pObject;
	}
}



void CMenuButtonGroup::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		CryFixedStringT<32> defaultName = paramNode->getAttr("default");

		CGameXmlParamReader paramReader(paramNode);

		const int numChildren = paramReader.GetUnfilteredChildCount();
		m_subMenuObjects.reserve( paramReader.GetFilteredChildCount() );

		for(int i = 0; i < numChildren; ++i)
		{
			const XmlNodeRef childNode = paramReader.GetFilteredChildAt(i);

			const char *name = childNode ? childNode->getTag() : NULL;
			if (name != NULL && !stricmp(name,"Group"))
			{
				CMenuSubButtonGroup* pMenuButtonGroup = new CMenuSubButtonGroup();
				pMenuButtonGroup->Initialize(childNode);

				if (m_stack.size()==0 && pMenuButtonGroup->m_name.compare(defaultName.c_str())==0)
				{
					pMenuButtonGroup->m_default = true;
					m_stack.push_back(m_subMenuObjects.size());
				}
				
				m_subMenuObjects.push_back(pMenuButtonGroup);
			}
			else
			{
				CryLog("Unknown Button Group xml tag '%s'", name?name:"<null>");
			}
		}

		// If no default found, use the first group
		if (numChildren>0 && m_stack.size()==0)
		{
			if (m_subMenuObjects.size()>0)
			{
				CMenuSubButtonGroup* pMenuButtonGroup = m_subMenuObjects[0];
				pMenuButtonGroup->m_default = true;
				m_stack.push_back(0);
			}
		}
	}
}


void CMenuButtonGroup::Announce(IFlashPlayer* pPlayer)
{
	int count = m_stack.size();
	if (count > 0)
	{
		int index = m_stack[count-1];
		CMenuSubButtonGroup* pMenuButton = m_subMenuObjects[index];
		if (pMenuButton)
		{
			pMenuButton->OpenGroup(pPlayer, false);
		}
	}
}

void CMenuButtonGroup::Close()
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	IFlashPlayer* pFlashPlayer = pFlashMenu ? pFlashMenu->GetFlash() : NULL;

	if (pFlashPlayer)
	{
		int size = m_stack.size();
		if(size>0)
		{
			// Close current group
			int lastIndex = m_stack[size-1];
			CMenuSubButtonGroup* pLastGroup = m_subMenuObjects[lastIndex];
			pLastGroup->CloseGroup(pFlashPlayer, false);

			while (m_stack.size()>1) 
			{
				m_stack.pop_back();
			}

			// Leave default/last in stack
		}
	}
}


void CMenuButtonGroup::OnCommand(const char* command, const char* param)
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	IFlashPlayer* pFlashPlayer = pFlashMenu ? pFlashMenu->GetFlash() : NULL;

	if (pFlashMenu && pFlashPlayer)
	{
		if (stricmp(command, "menu_set_highlight_buttongroup")==0)
		{
			const int size = m_stack.size();
			if(size>0)
			{
				int currentHighlight = atoi(param);

				// Current group
				int currentIndex = m_stack[size-1];
				CMenuSubButtonGroup* pCurrentGroup = m_subMenuObjects[currentIndex];

				if (pCurrentGroup->m_default)
				{
					pCurrentGroup->m_currentSelect = currentHighlight;

					if (CMenuScreen *pCurrentMenuScreen = pFlashMenu->GetCurrentMenuScreenPtr())
					{
						pCurrentMenuScreen->SetCurrentHighlight(currentHighlight);
					}
				}
				else
				{
					pCurrentGroup->m_currentSelect = currentHighlight;
				}
			}
		}
		else if (stricmp(command, "open_group")==0)
		{
			bool bFound = false;
			int count = m_subMenuObjects.size();
			for (int i=0; i<count; ++i)
			{
				CMenuSubButtonGroup* pNextGroup = m_subMenuObjects[i];
				if (pNextGroup->m_name.compare(param)==0)
				{
					bFound = true;

					int size = m_stack.size();
					if(size>0)
					{
						// Close current group
						int lastIndex = m_stack[size-1];
						CMenuSubButtonGroup* pLastGroup = m_subMenuObjects[lastIndex];
						pLastGroup->CloseGroup(pFlashPlayer, true);
					}

					// Open new group
					m_stack.push_back(i);
					pNextGroup->OpenGroup(pFlashPlayer, true);
					break;
				}
			}

			if (!bFound)
				CryLog("open_group failed to find group named '%s'", param);
		}
		else if (stricmp(command, "back_group")==0)
		{
			int size = m_stack.size();
			if(size>1)
			{
				// Close current group
				int lastIndex = m_stack[size-1];
				CMenuSubButtonGroup* pLastGroup = m_subMenuObjects[lastIndex];
				pLastGroup->CloseGroup(pFlashPlayer, false);
				m_stack.pop_back();

				// Open previous group
				int nextIndex = m_stack.size()-1;
				CMenuSubButtonGroup* pNextGroup = m_subMenuObjects[nextIndex];
				pNextGroup->OpenGroup(pFlashPlayer, true);
			}
			else
			{
				// If on the last group, use the screen's back handling
				pFlashMenu->HandleFSCommand("back", "");
			}
		}
		else if (stricmp(command, "close_all_groups")==0)
		{
			int size = m_stack.size();
			if(size>1)
			{
				// Close current group
				int lastIndex = m_stack[size-1];
				CMenuSubButtonGroup* pLastGroup = m_subMenuObjects[lastIndex];
				pLastGroup->CloseGroup(pFlashPlayer, false);

				while (m_stack.size()>1)
				{
					int index = m_stack[m_stack.size()-1];
					CMenuSubButtonGroup* pCurrentGroup = m_subMenuObjects[index];
					pCurrentGroup->m_currentSelect = 0;

					m_stack.pop_back();
				}

				// Open default/first group
				CMenuSubButtonGroup* pNextGroup = m_subMenuObjects[0];
				pNextGroup->OpenGroup(pFlashPlayer, true);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////

CMenuSubButtonGroup::CMenuSubButtonGroup()
{
	m_currentSelect = 0;
	m_default = false;
}


CMenuSubButtonGroup::~CMenuSubButtonGroup()
{
}

void CMenuSubButtonGroup::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		m_name = paramNode->getAttr("name");

		m_openAction.m_action = paramNode->getAttr("openAction");
		m_openAction.m_param = paramNode->getAttr("openParam");
		m_closeAction.m_action = paramNode->getAttr("closeAction");
		m_closeAction.m_param = paramNode->getAttr("closeParam");

		CGameXmlParamReader paramReader(paramNode);

		const int numChildren = paramReader.GetUnfilteredChildCount();
		m_objects.reserve( paramReader.GetFilteredChildCount() );
		for(int i = 0; i < numChildren; ++i)
		{
			const XmlNodeRef childNode = paramReader.GetFilteredChildAt(i);
			
			if (childNode != NULL)
			{
				CMenuObject* pCreatedChild = InitializeChild(childNode);
				if (!pCreatedChild)
				{
					CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CMenuSubButtonGroup::Initialize: Failed to initialize child: '%s'", childNode->getTag());
				}
			}
		}
	}
}


CMenuObject* CMenuSubButtonGroup::InitializeChild(const XmlNodeRef paramNode)
{
	CRY_ASSERT(paramNode != NULL);
	if (paramNode == NULL)
		return NULL;

	if(!CMenuScreen::ShouldInitialize(paramNode))
		return NULL;

	const char* childName = paramNode->getTag();
	CMenuObject* pCreatedObject = CMenuScreen::CreateCommonMenuObject(childName);

	if (pCreatedObject)
	{
		pCreatedObject->Initialize(paramNode);
		m_objects.push_back(pCreatedObject);
	}

	return pCreatedObject;
}


void CMenuSubButtonGroup::OpenGroup(IFlashPlayer *pFlashPlayer, bool doHighlight)
{
	pFlashPlayer->Invoke0("addButtonGroup");

	Announce(pFlashPlayer);

	if (CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu())
	{
		// Highlight item in screen if mouse isn't visible, but also in keyboard control scheme, since using keyboard to navigate
		if(doHighlight && (pFlashMenu->GetCurControlScheme() == eControlScheme_Keyboard || !pFlashMenu->IsMouseShowing()))
		{
			SFlashVarValue args[2] = { -1, m_currentSelect };
			pFlashPlayer->Invoke("highlightButton", args, 2);
		}

		if (!m_openAction.m_action.empty())
		{
			pFlashMenu->HandleFSCommand(m_openAction.m_action.c_str(), m_openAction.m_param.c_str());
		}
	}
}


void CMenuSubButtonGroup::CloseGroup(IFlashPlayer *pFlashPlayer, bool goingForwards)
{
	pFlashPlayer->Invoke0("closeButtonGroup");

	if (goingForwards==false)
	{
		m_currentSelect = 0;
	}

	if (CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu())
	{
		if (!m_closeAction.m_action.empty())
		{
			pFlashMenu->HandleFSCommand(m_closeAction.m_action.c_str(), m_closeAction.m_param.c_str());
		}
	}
}


//////////////////////////////////////////////////////////////////////////


CMenuExpandableButton::CMenuExpandableButton() : m_posX(-500), m_posY(10), m_height(500)
{
}



CMenuExpandableButton::~CMenuExpandableButton()
{
	TSubButtons::const_iterator it = m_subButtons.begin();
	TSubButtons::const_iterator end = m_subButtons.end();
	for(; it!=end; ++it)
	{
		CMenuExpandableSubButton* pObject = (*it);
		delete pObject;
	}
	m_subButtons.clear();
}



void CMenuExpandableButton::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		m_caption = paramNode->getAttr("caption");
		m_tooltip = paramNode->getAttr("tooltip");

		paramNode->getAttr("x", m_posX);
		paramNode->getAttr("y", m_posY);
		paramNode->getAttr("height", m_height);

		CGameXmlParamReader paramReader(paramNode);

		const int numChildren = paramReader.GetUnfilteredChildCount();
		m_subButtons.reserve( paramReader.GetFilteredChildCount() );

		for(int i = 0; i < numChildren; ++i)
		{
			const XmlNodeRef childNode = paramReader.GetFilteredChildAt(i);
			const char *name = childNode ? childNode->getTag() : NULL;
			if (name != NULL && !stricmp(name,"SubButton"))
			{
				CMenuExpandableSubButton* pMenuButton = new CMenuExpandableSubButton();
				pMenuButton->Initialize(childNode);
				m_subButtons.push_back(pMenuButton);
			}
		}
		
		int disabled = 0;
		paramNode->getAttr("disabled", disabled);
		m_disabled = disabled==1;
	}
}



void CMenuExpandableButton::Announce(IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		SFlashVarValue argsButton[6] = {
			m_caption.c_str()
			, m_tooltip.c_str()
			, m_disabled
			, m_posX
			, m_posY
			, m_height
		};

		pPlayer->Invoke("addExpandingButton", argsButton, 6);

		CMenuExpandableButton::TSubButtons::const_iterator it = m_subButtons.begin();
		CMenuExpandableButton::TSubButtons::const_iterator end = m_subButtons.end();
		for(; it!=end; ++it)
		{
			CMenuExpandableSubButton *pMenuButton = (*it);
			pMenuButton->AnnounceExpandable(m_caption.c_str(), pPlayer);
		}
	}
}

//////////////////////////////////////////////////////////////////////////

CMenuExpandableSubButton::CMenuExpandableSubButton()
{
}


CMenuExpandableSubButton::~CMenuExpandableSubButton()
{
}


void CMenuExpandableSubButton::AnnounceExpandable(const char* parentCaption, IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		if (!ShouldAnnounce())
			return;

		SFlashVarValue argsButton[6] = {
			parentCaption
			, m_caption.c_str()
			, m_tooltip.c_str()
			, (m_actions.size()>0)?m_actions[0].m_action.c_str():""
			, (m_actions.size()>0)?m_actions[0].m_param.c_str():""
			, m_disabled
		};

		pPlayer->Invoke("addExpandingSubButtonDefinition", argsButton, 6);

		SFlashVarValue argsButtonAction[4] = {"", "", "", ""};
		CMenuButton::TActions::const_iterator it = m_actions.begin();
		CMenuButton::TActions::const_iterator end = m_actions.end();
		if (it!=end)
		{
			++it;	// Ignore the first;
			for(; it!=end; ++it)
			{
				argsButtonAction[0] = parentCaption;
				argsButtonAction[1] = m_caption.c_str();
				argsButtonAction[2] = it->m_action.c_str();
				argsButtonAction[3] = it->m_param.c_str();

				pPlayer->Invoke("addExpandingSubButtonAction", argsButtonAction, 4);
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////

CMenuTextField::CMenuTextField()
{
	m_inputLength = 0;
	m_fieldWidth = 150.f;
	m_keyboardFlags = IPlatformOS::KbdFlag_Default;
}



CMenuTextField::~CMenuTextField()
{
}

void CMenuTextField::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		string strDefault;
		string strTitle;

		const char* pCaption = paramNode->getAttr("caption");
		const char* pTooltip = paramNode->getAttr("tooltip");
		strDefault = paramNode->getAttr("default");
		strTitle = paramNode->getAttr("title");
	
		m_highlightAction = paramNode->getAttr("highlightAction");
		m_highlightParam = paramNode->getAttr("highlightParam");

		paramNode->getAttr("maxlength", m_inputLength);	// include terminating character
		paramNode->getAttr("fieldWidth", m_fieldWidth);	// actual width in flash

		m_caption = pCaption;
		m_captionLocalizedW = CHUDUtils::LocalizeStringW(pCaption);
		m_tooltip = CHUDUtils::LocalizeStringW(pTooltip);
		m_title = CHUDUtils::LocalizeStringW(strTitle.c_str());
		m_defaultEntry = CHUDUtils::LocalizeStringW(strDefault.c_str());

		m_action = paramNode->getAttr("action");
		m_param = paramNode->getAttr("param");
		
		m_restrictCharacters = paramNode->getAttr("restrictChars");

		int disabled = 0;
		paramNode->getAttr("disabled", disabled);
		m_disabled = disabled==1;
	}
}

const char *CMenuTextField::GetAddFieldMethod()
{
	return "addTextField";
}

void CMenuTextField::Announce(IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		SFlashVarValue argsTextField[] = {
				m_caption.c_str()	// used as unique id
			, m_captionLocalizedW.c_str()
			, m_tooltip.c_str()
			, m_action.c_str()
			, m_param.c_str()
			, m_disabled
			, m_highlightAction.c_str()
			, m_highlightParam.c_str()
			, m_defaultEntry.c_str()
			, m_inputLength
			, m_restrictCharacters.c_str()
			, m_fieldWidth
		};

		pPlayer->Invoke(GetAddFieldMethod(), argsTextField, ARRAY_COUNT(argsTextField));
	
		UpdateText(pPlayer);	
	}
}

void CMenuTextField::UpdateTextEntry(const char* entry)
{
	CFlashFrontEnd *pFlashFrontend = g_pGame->GetFlashMenu();
	IFlashPlayer *pFlashPlayer = pFlashFrontend ? pFlashFrontend->GetFlash() : NULL;

	if(pFlashPlayer)
	{
		SFlashVarValue args[2] = { m_captionLocalizedW.c_str(), entry };
		pFlashPlayer->Invoke("addTextFieldEntryText", args, 2);
	}
}

const bool CMenuTextField::IsCmdForThisInstance(const char* command, char outCmdBuffer[], const uint32 bufferSize)
{
	const char* pInstanceId = NULL;
	size_t sizeRead = cry_copyStringUntilFindChar(outCmdBuffer, command, bufferSize, '|');
	if (sizeRead>0)
	{
		pInstanceId = (command+sizeRead);
	}

	if (!pInstanceId || strcmp(pInstanceId, m_caption.c_str())==0)	// If there is no pInstanceId param, cmd will apply to all text fields
	{
		return true;
	}

	return false;
}

void	CMenuTextField::OnCommand(const char* command, const char* param)
{
	char cmdBuffer[64] = {0};
	if (!IsCmdForThisInstance(command, cmdBuffer, sizeof(cmdBuffer)))
	{
		return;
	}

	if(!strcmp(cmdBuffer, "update_text_field"))
	{
		UpdateText(g_pGame->GetFlashMenu()->GetFlash());
	}
}

//////////////////////////////////////////////////////////////////////////

CMenuTextField_ClanTag::CMenuTextField_ClanTag()
{
	m_keyboardFlags = IPlatformOS::KbdFlag_GamerTag;
#if USE_PC_PROFANITY_FILTER
	m_checkProfanityTask = CryLobbyInvalidTaskID;
#endif
}

CMenuTextField_ClanTag::~CMenuTextField_ClanTag()
{
#if USE_PC_PROFANITY_FILTER
	if ( m_checkProfanityTask != CryLobbyInvalidTaskID )
	{
		ICryLobby*			pLobby = gEnv->pNetwork->GetLobby();

		if ( pLobby )
		{
			ICryLobbyService*	pLobbyService = pLobby->GetLobbyService();

			if ( pLobbyService )
			{
				pLobbyService->CancelTask( m_checkProfanityTask );
			}
		}
	}
#endif
}

void CMenuTextField_ClanTag::UpdateText(IFlashPlayer* pPlayer)
{
	CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions();
	if (pProfileOptions)
	{
		CryFixedStringT<32> option("MP/OperativeStatus/ClanTag");
		if(pProfileOptions->IsOption(option.c_str()))
		{
			string entry = pProfileOptions->GetOptionValue(option.c_str()).c_str();
			UpdateTextEntry(entry.c_str());
		}
	}
}

void	CMenuTextField_ClanTag::OnCommand(const char* command, const char* param)
{
	char cmdBuffer[64] = {0};
	if (!IsCmdForThisInstance(command, cmdBuffer, sizeof(cmdBuffer)))
	{
		return;
	}

	if(!strcmp(cmdBuffer, "show_keyboard"))
	{
		CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
		if(pFlashFrontEnd)
		{
			pFlashFrontEnd->KeyboardStart(CFlashFrontEnd::eVKT_ClanTag, m_keyboardFlags, m_title.c_str(), m_inputLength);
		}
	}
	else if(!strcmp(cmdBuffer, "textfield_changed"))
	{
#if USE_PC_PROFANITY_FILTER
		if ( m_checkProfanityTask == CryLobbyInvalidTaskID )
		{
			ICryLobby*			pLobby = gEnv->pNetwork->GetLobby();

			if ( pLobby )
			{
				ICryLobbyService*	pLobbyService = pLobby->GetLobbyService();

				if ( pLobbyService )
				{
					ECryLobbyError	error =	pLobbyService->CheckProfanity( param, &m_checkProfanityTask, &CMenuTextField_ClanTag::CheckProfanityCallback, this );

					if ( error != eCLE_Success )
					{
						OnProfanityCheckComplete( error, param, false );
					}
				}
			}
		}
#else
		CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
		if(pFlashFrontEnd)
		{
			pFlashFrontEnd->SetClanTag(param);
		}
#endif
	}

	CMenuTextField::OnCommand(command, param);
}

#if USE_PC_PROFANITY_FILTER
void CMenuTextField_ClanTag::CheckProfanityCallback( CryLobbyTaskID taskID, ECryLobbyError error, const char* pString, bool isProfanity, void* pArg )
{
	CMenuTextField_ClanTag*	pThis = static_cast< CMenuTextField_ClanTag* >( pArg );

	if ( taskID == pThis->m_checkProfanityTask )
	{
		pThis->m_checkProfanityTask = CryLobbyInvalidTaskID;
		pThis->OnProfanityCheckComplete( error, pString, isProfanity );
	}
}

void CMenuTextField_ClanTag::OnProfanityCheckComplete( ECryLobbyError error, const char* pString, bool isProfanity )
{
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();

	if ( pFlashFrontEnd )
	{
		if ( ( error == eCLE_Success ) && isProfanity )
		{
			pFlashFrontEnd->SetClanTag( "****" );
		}
		else
		{
			pFlashFrontEnd->SetClanTag( pString );
		}
	}
}
#endif


//////////////////////////////////////////////////////////////////////////

CMenuTextField_MyCrysisEmail::CMenuTextField_MyCrysisEmail()
{
	m_keyboardFlags = IPlatformOS::KbdFlag_Email;
}

CMenuTextField_MyCrysisEmail::~CMenuTextField_MyCrysisEmail()
{
}

void CMenuTextField_MyCrysisEmail::Initialize(const XmlNodeRef paramNode)
{
	CMenuTextField::Initialize(paramNode);

	if(paramNode)
	{
		m_option = paramNode->getAttr("option");
	}
}

void CMenuTextField_MyCrysisEmail::Announce(IFlashPlayer* pPlayer)
{
	if (CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions())
	{
		m_email = pProfileOptions->GetOptionValue(m_option.c_str()).c_str();

		if (m_email.length()==0)
		{
			IPlatformOS			*pOS=GetISystem()->GetPlatformOS();
			SUserPII				pii;
			EUserPIIStatus	stat;

			stat=pOS->GetUserPII(g_pGame->GetExclusiveControllerDeviceIndex(),&pii);

			if (stat==k_pii_available)
			{
				if (m_email!=pii.email.c_str())
				{
					m_email=pii.email.c_str();
					pProfileOptions->SetOptionValue(m_option.c_str(), m_email.c_str(), true);
				}
			}
		}
	}

	CMenuTextField::Announce(pPlayer);
}

void CMenuTextField_MyCrysisEmail::UpdateText(IFlashPlayer* pPlayer)
{
	UpdateTextEntry(m_email.c_str());
}

void	CMenuTextField_MyCrysisEmail::OnCommand(const char* command, const char* param)
{
	char cmdBuffer[64] = {0};
	if (!IsCmdForThisInstance(command, cmdBuffer, sizeof(cmdBuffer)))
	{
		return;
	}

	if(!strcmp(cmdBuffer, "show_email_keyboard"))
	{
		CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
		if(pFlashFrontEnd)
		{
			pFlashFrontEnd->KeyboardStart(CFlashFrontEnd::eVKT_MyCrysisEmail, m_keyboardFlags, m_title.c_str(), m_inputLength, m_caption.c_str());
		}
	}
	else if ((!strcmp(cmdBuffer, "textfield_changed")) || (!strcmp(cmdBuffer, "mycrysis_email_changed")))
	{
		CryFixedStringT<64> contents = "";
		if (CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions())
		{
			pProfileOptions->SetOptionValue(m_option.c_str(), param, true);
		}
		m_email = param;

		if (!strcmp(cmdBuffer, "mycrysis_email_changed"))
		{
			UpdateText(g_pGame->GetFlashMenu()->GetFlash());
		}
	}

	CMenuTextField::OnCommand(command, param);
}

//////////////////////////////////////////////////////////////////////////

CMenuTextField_MyCrysisPassword::CMenuTextField_MyCrysisPassword()
{
	m_keyboardFlags = IPlatformOS::KbdFlag_Password;
}

CMenuTextField_MyCrysisPassword::~CMenuTextField_MyCrysisPassword()
{
}

void CMenuTextField_MyCrysisPassword::Initialize(const XmlNodeRef paramNode)
{
	CMenuTextField::Initialize(paramNode);

	if(paramNode)
	{
		m_option = paramNode->getAttr("option");
	}
}

const char *CMenuTextField_MyCrysisPassword::GetAddFieldMethod()
{
	return "addPasswordField";
}

void CMenuTextField_MyCrysisPassword::Announce(IFlashPlayer* pPlayer)
{
	if (CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions())
	{
		m_password = pProfileOptions->GetOptionValue(m_option.c_str()).c_str();
	}

	CMenuTextField::Announce(pPlayer);
}

void CMenuTextField_MyCrysisPassword::UpdateText(IFlashPlayer* pPlayer)
{
	UpdateTextEntry(m_password.c_str());
}

void	CMenuTextField_MyCrysisPassword::OnCommand(const char* command, const char* param)
{
	char cmdBuffer[64] = {0};
	if (!IsCmdForThisInstance(command, cmdBuffer, sizeof(cmdBuffer)))
	{
		return;
	}

	if(!strcmp(cmdBuffer, "show_password_keyboard"))
	{
		CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
		if(pFlashFrontEnd)
		{
			pFlashFrontEnd->KeyboardStart(CFlashFrontEnd::eVKT_MyCrysisPassword, m_keyboardFlags, m_title.c_str(), m_inputLength, m_caption.c_str());
		}
	}
	else if ((!strcmp(cmdBuffer, "textfield_changed")) || (!strcmp(cmdBuffer, "mycrysis_password_changed")))
	{
		CryFixedStringT<64> contents = "";
		if (CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions())
		{
			pProfileOptions->SetOptionValue(m_option.c_str(), param, true);
		}
		m_password = param;

		if ((!strcmp(cmdBuffer, "mycrysis_password_changed")))
		{
			UpdateText(g_pGame->GetFlashMenu()->GetFlash());
		}
	}

	CMenuTextField::OnCommand(command, param);
}

//////////////////////////////////////////////////////////////////////////

CMenuDropDown::CMenuDropDown()
{
	m_object = NULL;
	m_announced = false;
}


CMenuDropDown::~CMenuDropDown()
{
	FE_FLASHOBJ_SAFERELEASE(m_object);
}

void CMenuDropDown::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		m_path = paramNode->getAttr("path");
		m_dropDownId = paramNode->getAttr("id");
		m_caption = paramNode->getAttr("caption");

		CGameXmlParamReader paramReader(paramNode);

		const int numChildren = paramReader.GetUnfilteredChildCount();
		m_options.reserve( paramReader.GetFilteredChildCount() );
		for(int i = 0; i < numChildren; ++i)
		{
			const XmlNodeRef childNode = paramReader.GetFilteredChildAt(i);

			if ((childNode == NULL) || stricmp(childNode->getTag(),"Option"))
				continue;

			const char* value = childNode->getAttr("value");
			TItemParamValue paramValue(string(value ? value : ""));

			SOption option;
			option.m_caption = childNode->getAttr("caption");

			const int type = paramValue.GetType();
			if (type == (int)eIPT_String)
			{
				option.m_value = childNode->getAttr("value");
			}
			else if (type == (int)eIPT_Int)
			{
				int intValue = 0;
				if (childNode->getAttr("value", intValue))
				{
					option.m_value.Format("%d", intValue);
				}
			}

			if (option.m_caption.empty())
			{
				option.m_caption = option.m_value;
			}

			m_options.push_back(option);
		}
	}
}

void CMenuDropDown::AnnounceDropDown()
{
	IFlashPlayer *pFlashPlayer = g_pGame->GetFlashMenu()->GetFlash();
	FE_FLASHVAROBJ_REG(pFlashPlayer, string().Format(FRONTEND_SUBSCREEN_PATH_SET("%s"),m_path.c_str()).c_str(), m_object);

	m_object->Invoke0("ClearOptions");

	m_object->SetMember("CaptionText", SFlashVarValue(m_caption.c_str()));
	m_object->SetMember("DropDownId", SFlashVarValue(m_dropDownId.c_str()));

	AnnounceDropDownOptions();
	AnnounceDropDownCurrentValue();

	m_announced = true;
}

void CMenuDropDown::AnnounceDropDownOptions()
{
	TOptions::const_iterator it = m_options.begin();
	TOptions::const_iterator end = m_options.end();
	for(; it!=end; ++it)
	{
		SFlashVarValue pArgs[] = { it->m_caption.c_str(), it->m_value.c_str() };
		m_object->Invoke("AddOption", pArgs, ARRAY_COUNT(pArgs));
	}
}


void CMenuDropDown::Close()
{
	inherited::Close();

	m_announced = false;

	FE_FLASHOBJ_SAFERELEASE(m_object);
}

void CMenuDropDown::OnCommand(const char* command, const char* param)
{
	if (stricmp("mp_subscreen_loaded", command) == 0)
	{
		AnnounceDropDown();
	}
	else if (stricmp("mp_dropdown_select", command) == 0)
	{
		if (m_announced)
		{
			char dropDownId[32];
			size_t sizeRead = cry_copyStringUntilFindChar(dropDownId, param, sizeof(dropDownId), '|');
			if (sizeRead>0 && stricmp(dropDownId, m_dropDownId.c_str())==0)
			{
				const char* option = (param+sizeRead);
				SelectedOption(option);
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////

CMenuOperativeStats::CMenuOperativeStats()
{
}

CMenuOperativeStats::~CMenuOperativeStats()
{
}

void CMenuOperativeStats::Announce(IFlashPlayer* pPlayer)
{
	CMenuScreen::Announce(pPlayer);
	pPlayer->Advance(0.0f);

	CPersistantStats* pStats = g_pGame->GetPersistantStats();
	CRY_ASSERT(pStats != NULL);
	pStats->SendSPStatsToFlash(pPlayer);
}

//////////////////////////////////////////////////////////////////////////

CMenuStoryStats::CMenuStoryStats()
{
}

CMenuStoryStats::~CMenuStoryStats()
{
}

void CMenuStoryStats::Announce(IFlashPlayer* pPlayer)
{
	CMenuScreen::Announce(pPlayer);
	pPlayer->Advance(0.0f);

	CPersistantStats* pStats = g_pGame->GetPersistantStats();
	CRY_ASSERT(pStats != NULL);
	pStats->SendStoryStatsToFlash(pPlayer);
}

void CMenuStoryStats::Close()
{
	const size_t num = m_playInfos.size();
	for(size_t i=0; i<num; ++i)
	{
		CPlayInfo* pInfo = m_playInfos[i];
		pInfo->Clear();
		SAFE_DELETE(pInfo);
	}
	m_playInfos.clear();
	CMenuScreen::Close();
}

void CMenuStoryStats::OnCommand(const char* command, const char* param)
{
	TFlashFrontEndPtr frontEnd = g_pGame->GetFlashFrontEnd();

	CDatabaseManager* pMgr = g_pGame->GetDatabaseManager();
	if(pMgr)
	{
		if(stricmp("storyinfo_changeentry", command) == 0)
		{
			bool bResult;
			CryFixedStringT<32> padButtonDisplayName;
			if(stricmp("encrypted", param) != 0)
			{
				padButtonDisplayName = "select_navigate";
				CStoryInfoPopup::SetEncryptedData(false);
			}
			else
			{
				padButtonDisplayName = "storyinfo_decrypt";
				CStoryInfoPopup::SetEncryptedData(true);
			}

			bResult = SetPadButtonDisplay(padButtonDisplayName);
			if (!bResult)
			{
				GameWarning("CMenuStoryStats::OnCommand: Failed to set pad button display: %s", padButtonDisplayName.c_str());
			}
		}
		else if(stricmp("storyinfo_changecuritemindex", command) == 0)
		{
			if (param != NULL && !CStoryInfoPopup::IsReloadMenuOnClose()) // Don't want setting index while menu being loaded back in
			{
				const int iCurItemIndex = atoi(param);
				CStoryInfoPopup::SetCurItemIndex(iCurItemIndex);
			}
		}
		else if(stricmp("storyinfo_changecurscrollpos", command) == 0)
		{
			if (param != NULL && !CStoryInfoPopup::IsReloadMenuOnClose()) // Don't want setting index while menu being loaded back in
			{
				const int iCurScrollPos = atoi(param);
				CStoryInfoPopup::SetCurScrollPos(iCurScrollPos);
			}
		}
		else if(stricmp("storyinfo_changecurgroupindex", command) == 0)
		{
			if (param != NULL && !CStoryInfoPopup::IsReloadMenuOnClose()) // Don't want setting index while menu being loaded back in
			{
				const int iGroupIndex = atoi(param);
				CStoryInfoPopup::SetCurGroupIndex(iGroupIndex);
			}
		}
		else if(stricmp("play_audio_register", command) == 0)
		{
			CryFixedStringT<128> temp(param);
			const size_t separatorPos = temp.find("|");
			if(separatorPos!=CryFixedStringT<128>::npos)
			{
				const char* contentId = temp.substr(0, separatorPos);
				const char* flashPath = temp.substr(separatorPos+1);

				const SDatabaseEntry* pEntry = pMgr->Get(contentId);
				if(pEntry)
				{
					CPlayInfo* pInfo = new CPlayInfo();
					pInfo->Init(contentId, pEntry->m_resource.c_str(), frontEnd->GetFlash(), flashPath);
					m_playInfos.push_back(pInfo);
				}
			}
		}
		else if(stricmp("play_audio_start", command) == 0)
		{
			bool soundFound = false;

			const size_t num = m_playInfos.size();
			for(size_t i=0; i<num; ++i)
			{
				CPlayInfo* pInfo = m_playInfos[i];
				if(pInfo->IsEqual(param))
				{
					pInfo->Continue();
				}
				else if(pInfo->IsPlaying())
				{
					pInfo->Pause();
				}
			}

			if(!soundFound)
			{
			}
		}
		else if(stricmp("play_audio_stop", command) == 0)
		{
			const size_t num = m_playInfos.size();
			for(size_t i=0; i<num; ++i)
			{
				CPlayInfo* pInfo = m_playInfos[i];
				if(pInfo->IsEqual(param))
				{
					pInfo->Stop();
				}
			}
		}
		else if(stricmp("play_audio_pause", command) == 0)
		{
			const size_t num = m_playInfos.size();
			for(size_t i=0; i<num; ++i)
			{
				CPlayInfo* pInfo = m_playInfos[i];
				if(pInfo->IsEqual(param))
				{
					pInfo->Pause();
				}
			}
		}
		else if(stricmp("play_audio_scrap", command) == 0)
		{
			CryFixedStringT<128> temp(param);
			const size_t separatorPos = temp.find("|");
			if(separatorPos!=CryFixedStringT<128>::npos)
			{
				const char* contentId = temp.substr(0, separatorPos);
				const char* valstr = temp.substr(separatorPos+1);

				const float newPosition = (float)atof(valstr);

				const size_t num = m_playInfos.size();
				for(size_t i=0; i<num; ++i)
				{
					CPlayInfo* pInfo = m_playInfos[i];
					if(pInfo->IsEqual(contentId))
					{
						pInfo->Scrap(newPosition);
					}
				}
			}
		}

	}
}

void CMenuStoryStats::Update(float frameTime)
{
	const size_t num = m_playInfos.size();
	for(size_t i=0; i<num; ++i)
	{
		m_playInfos[i]->Update(frameTime);
	}
}


//////////////////////////////////////////////////////////////////////////

CMenuApplyScreen::CMenuApplyScreen()
{
}

CMenuApplyScreen::~CMenuApplyScreen()
{
}

bool CMenuApplyScreen::OnInputEvent(const SInputEvent &rInputEvent)
{
	// Need to hardcode handling of menu_apply since need to handle swapping
	// Later swapping code should be done in CryAction
	if (rInputEvent.state == eIS_Pressed)
	{
		bool bApplyActivated = false;
		const bool forwardBackSwapped = (gEnv->pInput->GetPlatformFlags() & eIPF_SwapFrontEndForwardAndBack);
		if ( (!forwardBackSwapped) && 
			(rInputEvent.keyId == eKI_XI_A || rInputEvent.keyId == eKI_PS3_Cross) )
		{
			bApplyActivated = true;
		}
		else if ( (forwardBackSwapped) && 
			(rInputEvent.keyId == eKI_XI_B || rInputEvent.keyId == eKI_PS3_Circle) )
		{
			bApplyActivated = true;
		}

		if (bApplyActivated)
		{
			g_pGame->GetFlashFrontEnd()->Execute(CFlashFrontEnd::eFECMD_apply, "");
			return true;
		}
		else
		{
			return CMenuScreen::OnInputEvent(rInputEvent);
		}
	}

	return CMenuScreen::OnInputEvent(rInputEvent);
}

//////////////////////////////////////////////////////////////////////////

CMenuSimplePauseScreen::CMenuSimplePauseScreen()
	: m_showButtonHints(false)
{
}

CMenuSimplePauseScreen::~CMenuSimplePauseScreen()
{
}

void CMenuSimplePauseScreen::AnnounceScreen(IFlashPlayer* pPlayer, bool announcePadbuttons)
{
	CMenuScreen::AnnounceScreen(pPlayer, announcePadbuttons);
	pPlayer->Advance(0.0f);

	// Need to localize and set string since its htmltext
	CryFixedWStringT<64> parsedString;
	parsedString = CHUDUtils::LocalizeStringW("@ui_prompt_resumegame_pc");
	pPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("setPromptResumeGamePCText"), SFlashVarValue(parsedString.c_str()));
}

void CMenuSimplePauseScreen::Close()
{
	m_showButtonHints = false;
}

void CMenuSimplePauseScreen::Update(float frameTime)
{
	CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashMenu();
	if(pFrontEnd)
	{
		IFlashPlayer* pFlashPlayer = pFrontEnd->GetFlash();
		if(pFlashPlayer)
		{
			if ( (!g_pGame->HasExclusiveControllerIndex()) || // If don't have exclusive controller, should show
				(g_pGame->IsExclusiveControllerConnected()) ) // If have exclusive controller, and its connected, should show
			{
				if(!m_showButtonHints)
				{
					SFlashVarValue val(true);
					pFlashPlayer->SetVariable("_root.m_showConsoleButtonHints", val);
					m_showButtonHints = true;
				}
			}
			else // Not connected and showing platform reconnect msg so don't show controller buttons
			{
				if(m_showButtonHints)
				{
					SFlashVarValue val(false);
					pFlashPlayer->SetVariable("_root.m_showConsoleButtonHints", val);
					m_showButtonHints = false;
				}
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////

/*static*/ const char * CMenuScreen::GetScreenNameByType(EFlashFrontEndScreens screen)
{
	return VALUE_BY_KEY(screen, gFrontEndScreens);
}

/*static*/ EFlashFrontEndScreens CMenuScreen::GetScreenTypeByName(const char * name)
{
	return KEY_BY_VALUE(name, gFrontEndScreens);
}

//////////////////////////////////////////////////////////////////////////

void CMenuChangeDifficultyButton::Initialize(const XmlNodeRef paramNode)
{
	CMenuButton::Initialize(paramNode);
	if(paramNode)
	{
		m_difficulty = paramNode->getAttr("difficulty");
	}
}

void CMenuChangeDifficultyButton::Announce(IFlashPlayer* pPlayer)
{
	EDifficulty curDifficulty = (EDifficulty)g_pGameCVars->g_difficultyLevel;
	EDifficulty buttonDifficulty = GetDifficultyFromStr(GetDifficulty());

	if (!(buttonDifficulty < curDifficulty))
	{
		SetDisabled(true);
	}
	else
	{
		SetDisabled(false);
	}

  if (!(buttonDifficulty > curDifficulty))
  {
    CMenuButton::Announce(pPlayer);
  }
}

EDifficulty CMenuChangeDifficultyButton::GetDifficultyFromStr(const char* szDifficulty)
{
	if (strcmp(szDifficulty, "easy") == 0)
	{
		return eDifficulty_Easy;
	}
	else if (strcmp(szDifficulty, "medium") == 0)
	{
		return eDifficulty_Normal;
	}
	else if (strcmp(szDifficulty, "hard") == 0)
	{
		return eDifficulty_Hard;
	}
	else if (strcmp(szDifficulty, "delta") == 0)
	{
		return eDifficulty_Delta;
	}
	else if (strcmp(szDifficulty, "posthuman") == 0)
	{
		return eDifficulty_PostHuman;
	}
	else
	{
		GameWarning("CMenuChangeDifficultyButton::GetDifficultyFromStr: Unrecognized difficulty str: %s, using easy", szDifficulty);
		return eDifficulty_Easy;
	}
}

//////////////////////////////////////////////////////////////////////////

void CMenuChangeDifficultyScreen::Announce(IFlashPlayer* pPlayer)
{
	CMenuScreen::Announce(pPlayer);
	HighlightCurrent();
}

CMenuObject* CMenuChangeDifficultyScreen::InitializeChild(const XmlNodeRef paramNode)
{
	CRY_ASSERT(paramNode != NULL);
	if (paramNode == NULL)
		return NULL;

	CMenuObject* pCreatedObject = NULL;
	const char* childName = paramNode->getTag();

	if (!stricmp(childName, "ChangeDifficultyButton"))
	{
		CMenuChangeDifficultyButton* pButton = new CMenuChangeDifficultyButton();
		pCreatedObject = pButton;
		CRY_ASSERT(pCreatedObject != NULL);
	}

	if (pCreatedObject)
	{
		pCreatedObject->Initialize(paramNode);
		m_objects.push_back(pCreatedObject);
		return pCreatedObject;
	}

	return CMenuScreen::InitializeChild(paramNode);
}

void CMenuChangeDifficultyScreen::OnCommand(const char* command, const char* param)
{
	if (stricmp(command, "change_difficulty")==0)
	{
		CryFixedStringT<32> difficultyName;
		if(!stricmp(param, "easy"))
		{
			difficultyName = "@menu_difficulty_Recruit";
			m_difficultyChangeTo = eDifficulty_Easy;
		}
		else if(!stricmp(param, "medium"))
		{
			difficultyName = "@menu_difficulty_Soldier";
			m_difficultyChangeTo = eDifficulty_Normal;
		}
		else if(!stricmp(param, "hard"))
		{
			difficultyName = "@menu_difficulty_Veteran";
			m_difficultyChangeTo = eDifficulty_Hard;
		}
		else if(!stricmp(param, "delta"))
		{
			difficultyName = "@menu_difficulty_Supersoldier";
			m_difficultyChangeTo = eDifficulty_Delta;
		}
		else if(!stricmp(param, "delta"))
		{
			difficultyName = "@menu_difficulty_PostHuman";
			m_difficultyChangeTo = eDifficulty_PostHuman;
		}
		else
		{
			GameWarning("CMenuChangeDifficultyScreen::OnCommand: Invalid difficulty type: %s", param);
			return;
		}

		g_pGame->GetWarnings()->AddWarning(g_pGame->GetWarnings()->GetWarningId("ChangeDifficulty"), this, difficultyName);
	}
}

bool CMenuChangeDifficultyScreen::OnWarningReturn( THUDWarningId id, const char* pReturnValue )
{
	if (strcmp(pReturnValue, "yes") == 0)
	{
		ChangeLevelDifficulty(m_difficultyChangeTo);
	}

	return true;
}

void CMenuChangeDifficultyScreen::ChangeLevelDifficulty(const EDifficulty difficulty)
{
	g_pGame->SetDifficultyLevel(difficulty);

	// Now close the menu
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	CRY_ASSERT(pFlashFrontEnd != NULL);
	pFlashFrontEnd->Execute(CFlashFrontEnd::eFECMD_back, "");
}

void CMenuChangeDifficultyScreen::HighlightCurrent()
{
	EDifficulty curDifficulty = (EDifficulty)g_pGameCVars->g_difficultyLevel;
	int buttonIndex = curDifficulty - 1;

	SFlashVarValue args[2] = { -1, buttonIndex };
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	CRY_ASSERT(pFlashFrontEnd != NULL);
	IFlashPlayer* pFlashPlayer = pFlashFrontEnd->GetFlash();
	CRY_ASSERT(pFlashPlayer != NULL);
	pFlashPlayer->Invoke("highlightButton", args, 2);
}

//////////////////////////////////////////////////////////////////////////

void CMenuInitialScreen::AnnounceScreen(IFlashPlayer* pPlayer, bool announcePadbuttons )
{
	CMenuApplyScreen::AnnounceScreen(pPlayer, announcePadbuttons);

	// Now that have seen the screen, mark in profile
	IPlayerProfileManager* const pProfileManager = g_pGame->GetIGameFramework()->GetIPlayerProfileManager();
	if(pProfileManager)
	{
		IPlayerProfile* const pPlayerProfile = pProfileManager->GetCurrentProfile(pProfileManager->GetCurrentUser());
		if (pPlayerProfile)
		{
			string viewed = "YES";
			pPlayerProfile->SetAttribute(GetAttributeName(),viewed);
		}
	}
}

void CMenuInitialScreen::OnCommand(const char* command, const char* param)
{
	if(!strcmp(command, "applynocmd"))
	{
		ConfirmSettings();
		return;
	}

	CMenuApplyScreen::OnCommand(command, param);
}

bool CMenuInitialScreen::OnInputEvent(const SInputEvent &rInputEvent)
{
	if (rInputEvent.keyId == eKI_Escape) // Don't allow to go back in this screen
	{
		return true;
	}

	return false; // Override MenuApplyScreen::OnInputEvent, to allow CMenuInitialScreen::OnAction 
}

bool CMenuInitialScreen::OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent)
{
	bool forwardBackSwapped = (gEnv->pInput->GetPlatformFlags() & eIPF_SwapFrontEndForwardAndBack);
	const CGameActions& actions = g_pGame->Actions();

	if (!forwardBackSwapped && (action == actions.menu_confirm || action == actions.menu_confirm2))
	{
		ConfirmSettings();
		return true;
	}
	else if (forwardBackSwapped && action == actions.menu_back)
	{
		ConfirmSettings();
		return true;
	}
	else if (!forwardBackSwapped && action == actions.menu_back)
	{
		return true; // Don't allow to go back in this screen 
	}
	else if (forwardBackSwapped && (action == actions.menu_confirm || action == actions.menu_confirm2))
	{
		return true; // Don't allow to go back in this screen 
	}

	return CMenuApplyScreen::OnAction(action, activationMode, value, inputEvent);
}

bool CMenuInitialScreen::IsScreenAlreadyShown(const char* pAttributeName)
{
	bool bAlreadyShown = false;
	IPlayerProfileManager* const pProfileManager = g_pGame->GetIGameFramework()->GetIPlayerProfileManager();
	if(pProfileManager)
	{
		IPlayerProfile* const pPlayerProfile = pProfileManager->GetCurrentProfile(pProfileManager->GetCurrentUser());
		if (pPlayerProfile)
		{
			string viewed;
			bool bHasAttribute = pPlayerProfile->GetAttribute(pAttributeName, viewed);
			if (bHasAttribute && (strcmp(viewed.c_str(), "YES") == 0))
			{
				bAlreadyShown = true;
			}
		}					
	}

	return bAlreadyShown;
}

void CMenuButtonStartGame::Announce(IFlashPlayer* pPlayer)
{
	SetDisabled(g_pGame->GetGameLobby()->IsStartGameDisabled());
	CMenuButton::Announce(pPlayer);
}
