/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2010.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: UI Server List

-------------------------------------------------------------------------
History:
- 02/2010: Created by Ben Johnson

*************************************************************************/
#include "StdAfx.h"
#include "UIServerList.h"
#include "Flash/Flash.h"
#include "GameCVars.h"
#include "GameCodeCoverage/GameCodeCoverageTracker.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"
#include "FrontEnd/Multiplayer/ServerImageCache.h"
#include "FrontEnd/MenuDataMultiplayer.h"
#include "FrontEnd/ProfileOptions.h"
#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDUtils.h"
#include "PlaylistManager.h"
#include "Network/Lobby/GameServerLists.h"
#include "Network/Lobby/GameBrowser.h"
#include "Network/Lobby/GameLobby.h"
#include "Network/GameNetworkUtils.h"

#define MENU_UPDATE_SERVER_DISPLAY_INTERVAL_MIN 1.f
#define MENU_UPDATE_SERVER_DISPLAY_SERV_MIN 100					// The number of servers and below to use minimum interval update timer.
#define MENU_UPDATE_SERVER_DISPLAY_INTERVAL_MAX 10.f
#define MENU_UPDATE_SERVER_DISPLAY_SERV_MAX 20000				// The number of servers and above to use maximum interval update timer.
// Update timer value is a tween between MENU_UPDATE_SERVER_DISPLAY_SERV_MIN and MENU_UPDATE_SERVER_DISPLAY_SERV_MAX.

#define MENU_TEST_RANDOM_SERVER_ADD_TIME 1.f	// Debug

#define INFO_POPUP_FLASHPATH "InfoPopUp.Text"

//////////////////////////////////////////////////////////////////////////
/*static*/ TKeyValuePair<CUIServerList::EServerListSortType,const char*> CUIServerList::s_serverListSortTypeStrings[] = {
	{	CUIServerList::eSLST_None,				"None"					},
	{	CUIServerList::eSLST_Official,		"Official"			},
	{	CUIServerList::eSLST_Ranked,			"Ranked"				},
	{	CUIServerList::eSLST_Friends,			"Friends"				},
	{	CUIServerList::eSLST_Passworded,	"Passworded"		},
	{	CUIServerList::eSLST_Name,				"Name"					},
	{	CUIServerList::eSLST_GameType,		"GameType"			},
	{	CUIServerList::eSLST_GameVariant,	"GameVariant"		},
	{	CUIServerList::eSLST_Map,					"Map"						},
	{	CUIServerList::eSLST_Players,			"Players"				},
	{	CUIServerList::eSLST_Ping,				"Ping"					}
};

/*static*/ TKeyValuePair<CUIServerList::EServerListFilterType,const char*> CUIServerList::s_serverListFilterTypeStrings[] = {
	{	CUIServerList::eSLFT_Invalid,			"invalid"				},
	{	CUIServerList::eSLFT_HostName,		"hostname"			},
	{	CUIServerList::eSLFT_GameType,		"gametype"			},
	{	CUIServerList::eSLFT_Variant,			"variant"				},
	{	CUIServerList::eSLFT_Map,					"map"						},
	{	CUIServerList::eSLFT_Region,			"region"				},
	{	CUIServerList::eSLFT_Passworded,	"password"			},
	{	CUIServerList::eSLFT_Full,				"full"					},
	{	CUIServerList::eSLFT_Empty,				"empty"					},
	{	CUIServerList::eSLFT_Friends,			"friends"				},
	{	CUIServerList::eSLFT_Official,		"official"			},
	{	CUIServerList::eSLFT_Ranked,			"ranked"				},
	{	CUIServerList::eSLFT_Ping,				"ping"					}
};

/*static*/ TKeyValuePair<CUIServerList::EServerListDisplayType,const char*> CUIServerList::s_serverListDisplayTypeStrings[] = {
	{	CUIServerList::eSLDT_All,					"all"						},
	{	CUIServerList::eSLDT_Favorites,		"favorites"			},
	{	CUIServerList::eSLDT_Recent,			"recent"				}
};

static const char *hostNameOptionKeyId			= "MP/SeverFilter/HostName";
static const char *mapNameOptionKeyId				= "MP/SeverFilter/MapName";
static const char *gameTypeNameOptionKeyId	= "MP/SeverFilter/GameTypeName";
static const char *gameVariantOptionKeyId		= "MP/SeverFilter/GameVariant";
static const char *regionOptionKeyId				= "MP/SeverFilter/Region";
static const char *pingOptionKeyId					= "MP/SeverFilter/Ping";
static const char *regionBitOptionKeyId			= "MP/SeverFilter/RegionBit";
static const char *emptyOptionKeyId					= "MP/SeverFilter/Empty";
static const char *fullOptionKeyId					= "MP/SeverFilter/Full";
static const char *officialOptionKeyId			= "MP/SeverFilter/Official";
static const char *rankedOptionKeyId				= "MP/SeverFilter/Ranked";
static const char *reqPasswordOptionKeyId		= "MP/SeverFilter/ReqPassword";
static const char *friendsOptionKeyId				= "MP/SeverFilter/Friends";

//------------------------------------------------------------------------
void CUIServerList::SServerFilter::LoadFromProfile()
{
	CProfileOptions *pOptions = g_pGame->GetProfileOptions();
	if (pOptions)
	{
		// need to check option for backwards compatability, ensure we don't overwrite
		// defaults with something dodgy
		if(pOptions->IsOption(hostNameOptionKeyId))
		{
			m_hostName = pOptions->GetOptionValue(hostNameOptionKeyId).c_str();
		}

		if(pOptions->IsOption(mapNameOptionKeyId))
		{
			m_mapName = pOptions->GetOptionValue(mapNameOptionKeyId).c_str();
		}

		if(pOptions->IsOption(gameTypeNameOptionKeyId))
		{
			m_gameTypeName = pOptions->GetOptionValue(gameTypeNameOptionKeyId).c_str();
		}

		if(pOptions->IsOption(gameVariantOptionKeyId))
		{
			m_gameVariant = pOptions->GetOptionValue(gameVariantOptionKeyId).c_str();
		}

		if(pOptions->IsOption(regionOptionKeyId))
		{
			m_region = pOptions->GetOptionValue(regionOptionKeyId).c_str();
		}

		if(pOptions->IsOption(pingOptionKeyId))
		{
			m_ping = pOptions->GetOptionValue(pingOptionKeyId).c_str();
		}

		if(pOptions->IsOption(regionBitOptionKeyId))
		{
			m_regionBit = pOptions->GetOptionValueAsInt(regionBitOptionKeyId);
		}

		if(pOptions->IsOption(emptyOptionKeyId))
		{
			m_empty = (CUIServerList::SServerFilter::EServerCheckType)(pOptions->GetOptionValueAsInt(emptyOptionKeyId));
		}

		if(pOptions->IsOption(fullOptionKeyId))
		{
			m_full = (CUIServerList::SServerFilter::EServerCheckType)(pOptions->GetOptionValueAsInt(fullOptionKeyId));
		}

		if(pOptions->IsOption(officialOptionKeyId))
		{
			m_official = (CUIServerList::SServerFilter::EServerCheckType)(pOptions->GetOptionValueAsInt(officialOptionKeyId));
		}

		if(pOptions->IsOption(rankedOptionKeyId))
		{
			m_ranked = (CUIServerList::SServerFilter::EServerCheckType)pOptions->GetOptionValueAsInt(rankedOptionKeyId);
		}

		if(pOptions->IsOption(reqPasswordOptionKeyId))
		{
			m_reqPassword = (CUIServerList::SServerFilter::EServerCheckType)(pOptions->GetOptionValueAsInt(reqPasswordOptionKeyId));
		}

		if(pOptions->IsOption(friendsOptionKeyId))
		{
			m_friends = (CUIServerList::SServerFilter::EServerCheckType)(pOptions->GetOptionValueAsInt(friendsOptionKeyId));
		}
	}
}

//------------------------------------------------------------------------
void CUIServerList::SServerFilter::SaveToProfile()
{
	CProfileOptions *pOptions = g_pGame->GetProfileOptions();
	if (pOptions)
	{
		pOptions->SetOptionValue(hostNameOptionKeyId, m_hostName.c_str());
		pOptions->SetOptionValue(mapNameOptionKeyId, m_mapName.c_str());
		pOptions->SetOptionValue(gameTypeNameOptionKeyId, m_gameTypeName.c_str());
		pOptions->SetOptionValue(gameVariantOptionKeyId, m_gameVariant.c_str());
		pOptions->SetOptionValue(regionOptionKeyId, m_region.c_str());
		pOptions->SetOptionValue(pingOptionKeyId, m_ping.c_str());
		pOptions->SetOptionValue(regionBitOptionKeyId, m_regionBit);
		pOptions->SetOptionValue(emptyOptionKeyId, m_empty);
		pOptions->SetOptionValue(fullOptionKeyId, m_full);
		pOptions->SetOptionValue(officialOptionKeyId, m_official);
		pOptions->SetOptionValue(rankedOptionKeyId, m_ranked);
		pOptions->SetOptionValue(reqPasswordOptionKeyId, m_reqPassword);
		pOptions->SetOptionValue(friendsOptionKeyId, m_friends);

		pOptions->SaveProfile();
	}	
}

//------------------------------------------------------------------------
CUIServerList::CUIServerList()
{
	m_currentSelectedServerIndex = -1;
	m_currentConnectToServerIdx = -1;
	m_startIndex = 0;

	m_sortType = eSLST_None;
	m_previousSortType = eSLST_None;
	m_displayType = eSLDT_All;

	m_lastUpdateTime = 0.f;
	m_displayUpdate = false;
	m_sortAscending = true;
	m_previousSortAscending = true;
	m_currentSelectedServerValid = false;
	m_bInfoPopUpOpen = false;
	m_bHasRequestedFullList = false;
	for (int i = 0; i < eSLDT_Count; ++ i)
	{
		m_bSearchInProgressOrQueued[i] = false;
	}
	m_bSearchSpinnerActive = false;

	m_taskId = CryLobbyInvalidTaskID;

	for (int i=0; i<MAX_DISPLAY_SERVER_ROWS; ++i)
	{
		m_displayRows[i] = NULL;
	}
	m_scrollObject = NULL;

#ifndef _RELEASE
	m_updateTimer = 0.f;
#endif
}

//------------------------------------------------------------------------
CUIServerList::~CUIServerList()
{
	for (int i=0; i<MAX_DISPLAY_SERVER_ROWS; ++i)
	{
		FE_FLASHOBJ_SAFERELEASE(m_displayRows[i]);
	}
	FE_FLASHOBJ_SAFERELEASE(m_scrollObject);

#if USE_SERVER_IMAGE_CACHE
	CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub();
	CServerImageCache *pServerImageCache = pMPMenu ? pMPMenu->GetServerImageCache() : NULL;
	if (pServerImageCache)
	{
		pServerImageCache->CancelAllDownloads(); // Clears all listeners
	}
#endif
}

//------------------------------------------------------------------------
const CUIServerList::SServerInfo* CUIServerList::GetServerInfo(const int index) const
{
	if (index >= 0 && index < (int)m_allServers[m_displayType].size())
	{
		return &m_allServers[m_displayType][index];
	}
	else
	{
		return NULL;
	}
}

//------------------------------------------------------------------------
void CUIServerList::ClearServerList(IFlashPlayer *pFlashPlayer, bool bVisualOnly)
{
	if (!bVisualOnly)
	{
		m_allServers[m_displayType].clear();
	}

	m_displayedServers.clear();

	m_currentConnectToServerIdx = -1;
	m_currentSelectedServerIndex = -1;
	m_currentSelectedServerValid = false;

	m_startIndex = 0;

	pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("ClearServerList"));

	SetTotalNumServers(pFlashPlayer);

	m_displayUpdate = true;
}

//------------------------------------------------------------------------
void CUIServerList::AddServer(EServerListDisplayType serverType, const CUIServerList::SServerInfo &serverInfo, IFlashPlayer *pFlashPlayer)
{
	m_allServers[serverType].push_back(serverInfo);

#ifndef _RELEASE
	const char * mustContainString = g_pGameCVars->net_onlyListGameServersContainingText->GetString();

	if (mustContainString != NULL && mustContainString[0])
	{
		bool ignoreIt = strstr (serverInfo.m_hostName, mustContainString) == NULL;
		CryLogAlways ("Will only list a server called '%s' if it contains '%s'... and it %s", serverInfo.m_hostName.c_str(), mustContainString, ignoreIt ? "doesn't! Ignoring it!": "does! Adding it to the list.");
		if (ignoreIt)
		{
			return;
		}
	}
#endif

	CCCPOINT(GameLobby_ShowJoinableGame);

	if (m_displayType == serverType)
	{
		m_displayUpdate = true;
	}
}

//------------------------------------------------------------------------
void CUIServerList::FailedGettingExtendedDetails(IFlashPlayer *pFlashPlayer)
{
	if (m_currentSelectedServerValid)
	{
		SServerInfo &serverInfo = m_allServers[m_displayType][m_currentSelectedServerIndex];
		if (pFlashPlayer && m_bInfoPopUpOpen)
		{
			IFlashVariableObject *pWaitingSpinner = NULL;
			IFlashVariableObject *pDescription = NULL;
			IFlashVariableObject *pError = NULL;
			IFlashVariableObject *pErrorMessage = NULL;

			FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".Description"), pDescription);
			FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".WaitingSpinner"), pWaitingSpinner);
			FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".Error"), pError);
			FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".Error.Message"), pErrorMessage);

			pWaitingSpinner->SetVisible(false);
			pError->SetVisible(true);
			pErrorMessage->SetText("@ui_serverlist_info_error_no_details");

			FE_FLASHOBJ_SAFERELEASE(pError);
			FE_FLASHOBJ_SAFERELEASE(pErrorMessage);
			FE_FLASHOBJ_SAFERELEASE(pDescription);
			FE_FLASHOBJ_SAFERELEASE(pWaitingSpinner);
		}
	}
}

//------------------------------------------------------------------------
void CUIServerList::StartSearching(EServerListDisplayType searchType, IFlashPlayer *pFlashPlayer)
{
	if (m_displayType == searchType)
	{
		if (pFlashPlayer)
		{
			pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("StartSearching"));
			m_bSearchSpinnerActive = true;

	#if !defined(_RELEASE)
			CHUDCVars *pHUDCVars = g_pGame->GetHUD() ? g_pGame->GetHUD()->GetCVars() : NULL;
			if (pHUDCVars != NULL && pHUDCVars->menu_useTestData && pHUDCVars->menu_serverListTest_addAllServers==1 && m_displayType==eSLDT_All)
			{
				AddDummyServers_Debug((uint32)pHUDCVars->menu_serverListTest_numServers, pFlashPlayer);
			}
	#endif

			IFlashVariableObject *pRefreshButton = NULL;
			FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("PCButtons.RefreshBtn"), pRefreshButton);
			pRefreshButton->SetVisible(false);
			FE_FLASHOBJ_SAFERELEASE(pRefreshButton);

			CryLog("[UI] StartSearching (spinner)");
			m_bHasRequestedFullList = true;
		}
	}

	CRY_ASSERT(searchType < eSLDT_Count);
	m_bSearchInProgressOrQueued[searchType] = true;
}

//------------------------------------------------------------------------
void CUIServerList::SearchComplete(EServerListDisplayType searchType, IFlashPlayer *pFlashPlayer)
{
	if (m_displayType == searchType)
	{
		if (pFlashPlayer)
		{
			CryLog("[UI] SearchComplete (spinner)");
			m_displayUpdate = true;
		}
	}

	CRY_ASSERT(searchType < eSLDT_Count);
	m_bSearchInProgressOrQueued[searchType] = false;
}
//------------------------------------------------------------------------
void CUIServerList::SetStartIndex(const uint32 startIndex)
{
	const uint32 serverListSize = m_displayedServers.size();
	m_startIndex = MIN(startIndex, ((serverListSize>MAX_DISPLAY_SERVER_ROWS) ? serverListSize-MAX_DISPLAY_SERVER_ROWS : 0));
}

//------------------------------------------------------------------------
void CUIServerList::SetFilterString(const char* filterString)
{
	m_serverFilter.m_hostName = filterString;
	m_serverFilter.m_hostName.MakeLower();

	UpdateDisplayServers();
}

//------------------------------------------------------------------------
void CUIServerList::ResetFilters(bool bComplete/*=true*/)
{
	m_serverFilter.Reset(bComplete);

	g_pGame->GetFlashMenu()->CurrentScreenCommand("mp_serverlist_filters_updated", "");

	UpdateDisplayServers();
}

//------------------------------------------------------------------------
void CUIServerList::RefreshServers(bool bForce)
{
	IFlashPlayer *pFlashPlayer = g_pGame->GetFlashFrontEnd()->GetFlash();
	CGameBrowser *pGameBrowser = g_pGame->GetGameBrowser();
	if (pFlashPlayer != NULL && pGameBrowser != NULL)
	{
		switch(m_displayType)
		{
		case eSLDT_All:
			{
				ClearServerList(pFlashPlayer, !bForce);
				if (!m_bHasRequestedFullList || bForce)
				{
					pGameBrowser->StartSearchingForServers();
				}
			}
			break;
		case eSLDT_Favorites:
			{
				ClearServerList(pFlashPlayer, false);
#if IMPLEMENT_PC_BLADES
				g_pGame->GetGameServerLists()->PopulateMenu(CGameServerLists::eGSL_Favourite);
#endif
			}
			break;
		case eSLDT_Recent:
			{
				ClearServerList(pFlashPlayer, false);
#if IMPLEMENT_PC_BLADES
				g_pGame->GetGameServerLists()->PopulateMenu(CGameServerLists::eGSL_Recent);
#endif
			}
			break;
		default:
			{
				FrontendWarning("Unhandled server display type");
			}
			break;
		};
	}

	if (m_bSearchInProgressOrQueued[m_displayType])
	{
		StartSearching(m_displayType, pFlashPlayer);
	}
	else
	{
		if (pFlashPlayer)
		{
			pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("StartSearching"));
			m_bSearchSpinnerActive = true;
		}

		SearchComplete(m_displayType, pFlashPlayer);
	}
}

//------------------------------------------------------------------------
void CUIServerList::SetDisplayType(const char *displayTypeName)
{
	m_displayType = KEY_BY_VALUE(displayTypeName, CUIServerList::s_serverListDisplayTypeStrings);

	RefreshServers(false);
}

//------------------------------------------------------------------------
const char* CUIServerList::GetDisplayTypeByName() const
{
	return VALUE_BY_KEY(m_displayType, CUIServerList::s_serverListDisplayTypeStrings);
}

//------------------------------------------------------------------------
void CUIServerList::EnterScreen(IFlashPlayer *pFlashPlayer)
{
	CryFixedStringT<32> path;
	for (int i=0; i<MAX_DISPLAY_SERVER_ROWS; ++i)
	{
		path.Format("%sServerList.Entry%d", FRONTEND_SUBSCREEN_PATH, i);
		FE_FLASHVAROBJ_REG(pFlashPlayer, path.c_str(), m_displayRows[i]);
	}
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("m_scrollObject"), m_scrollObject);
	
	m_sortType = eSLST_Official;
	m_previousSortType = eSLST_Ping;
	m_displayType = eSLDT_All;
	m_sortAscending = true;
	m_previousSortAscending = true;

	m_displayedServers.clear();

	IFlashVariableObject *pSubScreen = NULL;
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, pSubScreen);
	pSubScreen->Invoke1("SetCurrentSortType", SFlashVarValue(VALUE_BY_KEY(m_sortType, CUIServerList::s_serverListSortTypeStrings)));
	FE_FLASHOBJ_SAFERELEASE(pSubScreen);

	IFlashVariableObject *pRefreshButton = NULL;
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("PCButtons.RefreshBtn"), pRefreshButton);
	pRefreshButton->Invoke1("SetDescription", SFlashVarValue("@ui_serverlist_btn_refresh"));
	pRefreshButton->SetMember("Action", SFlashVarValue("mp_serverlist_refresh"));
	FE_FLASHOBJ_SAFERELEASE(pRefreshButton);

	RefreshServers(false);

	m_serverFilter.LoadFromProfile();
	//ResetFilters(true);
}

//------------------------------------------------------------------------
void CUIServerList::LeaveScreen(IFlashPlayer *pFlashPlayer)
{
	for (int i=0; i<MAX_DISPLAY_SERVER_ROWS; ++i)
	{
		FE_FLASHOBJ_SAFERELEASE(m_displayRows[i]);
	}
	FE_FLASHOBJ_SAFERELEASE(m_scrollObject);

#if USE_BLAZE_PC
	CGameLobby *pGameLobby = g_pGame->GetGameLobby();
	if(pGameLobby)
	{
		// not worried about this info anymore
		pGameLobby->CancelDetailedServerInfoRequest();
	}
#endif

#if USE_SERVER_IMAGE_CACHE
	CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub();
	CServerImageCache *pServerImageCache = pMPMenu ? pMPMenu->GetServerImageCache() : NULL;
	if (pServerImageCache)
	{
		pServerImageCache->CancelAllDownloads();
	}
#endif

	m_bInfoPopUpOpen = false;

	m_serverFilter.SaveToProfile();
}


#if IMPLEMENT_PC_BLADES
//------------------------------------------------------------------------
void CUIServerList::AddToFavourites(IFlashPlayer *pFlashPlayer)
{
	CRY_ASSERT(pFlashPlayer);
	bool successful = false;

	const uint32 numServers = m_allServers[m_displayType].size();
	if (m_currentSelectedServerValid && m_currentSelectedServerIndex>=0 && m_currentSelectedServerIndex<numServers)
	{
		if (CGameServerLists *pGameServerLists = g_pGame->GetGameServerLists())
		{
			const CUIServerList::SServerInfo &serverInfo = m_allServers[m_displayType][m_currentSelectedServerIndex];
			if (serverInfo.m_sessionFavouriteKeyId.IsValid())
			{
				if (pGameServerLists->GetTotal(CGameServerLists::eGSL_Favourite) < CGameServerLists::k_maxServersStoredInList)
				{
					successful = pGameServerLists->Add(CGameServerLists::eGSL_Favourite, serverInfo.m_hostName.c_str(), serverInfo.m_sessionFavouriteKeyId, false);

					if (!successful)	
					{
						FrontendWarning("Failed to add server to favourites");
					}
				}
				else
				{
					CryLog("[UI] Max favourite servers reached %d", CGameServerLists::k_maxServersStoredInList);
					g_pGame->GetWarnings()->AddWarning("MaxNumFavouritesReached", NULL);
				}
			}
		}
	}

	if (successful)
	{
		IFlashVariableObject *pInfoPopUpFavouriteBtn = NULL;
		IFlashVariableObject *pFavDisplay = NULL;
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".PCButtons.FavouriteBtn"), pInfoPopUpFavouriteBtn);
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".FaveDisplay"), pFavDisplay);

		pInfoPopUpFavouriteBtn->Invoke1("UpdateState", SFlashVarValue(true));
		pFavDisplay->SetVisible(true);

		FE_FLASHOBJ_SAFERELEASE(pInfoPopUpFavouriteBtn);
		FE_FLASHOBJ_SAFERELEASE(pFavDisplay);
	}
}

// still within #if IMPLEMENT_PC_BLADES

//------------------------------------------------------------------------
void CUIServerList::RemoveFromFavourites(IFlashPlayer *pFlashPlayer)
{
	CRY_ASSERT(pFlashPlayer);
	bool successful = false;

	const uint32 numServers = m_allServers[m_displayType].size();
	if (m_currentSelectedServerValid && m_currentSelectedServerIndex>=0 && m_currentSelectedServerIndex<numServers)
	{
		if (CGameServerLists *pGameServerLists = g_pGame->GetGameServerLists())
		{
			const CUIServerList::SServerInfo &serverInfo = m_allServers[m_displayType][m_currentSelectedServerIndex];
			successful = pGameServerLists->Remove(CGameServerLists::eGSL_Favourite, serverInfo.m_sessionFavouriteKeyId);
		}
	}

	if (successful)
	{
		IFlashVariableObject *pInfoPopUpFavouriteBtn = NULL;
		IFlashVariableObject *pFavDisplay = NULL;
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".PCButtons.FavouriteBtn"), pInfoPopUpFavouriteBtn);
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".FaveDisplay"), pFavDisplay);

		pInfoPopUpFavouriteBtn->Invoke1("UpdateState", SFlashVarValue(false));
		pFavDisplay->SetVisible(false);

		FE_FLASHOBJ_SAFERELEASE(pInfoPopUpFavouriteBtn);
		FE_FLASHOBJ_SAFERELEASE(pFavDisplay);
	}
	else
	{
		FrontendWarning("Failed to remove server to favourites");
	}
}
#endif

//------------------------------------------------------------------------
void CUIServerList::OpenExtendedInfoPopUp(IFlashPlayer *pFlashPlayer)
{
	CRY_ASSERT(pFlashPlayer);
	const uint32 numServers = m_allServers[m_displayType].size();
	if (m_currentSelectedServerValid && m_currentSelectedServerIndex>=0 && m_currentSelectedServerIndex<(int)numServers)
	{
		const CUIServerList::SServerInfo &serverInfo = m_allServers[m_displayType][m_currentSelectedServerIndex];

		const bool bValidServer = (serverInfo.m_sessionId != CrySessionInvalidID);
		if (bValidServer)
		{
#if USE_BLAZE_PC
			if (CGameLobby *pGameLobby = g_pGame->GetGameLobby())
			{
				pGameLobby->RequestDetailedServerInfo(serverInfo.m_sessionId);
			}
#endif
		}

		IFlashVariableObject *pSubScreen = NULL;
		IFlashVariableObject *pInfoPopUp = NULL;
		IFlashVariableObject *pWaitingSpinner = NULL;
		IFlashVariableObject *pError = NULL;
		IFlashVariableObject *pErrorMessage = NULL;

		IFlashVariableObject *pInfoPopUpServerName = NULL;
		IFlashVariableObject *pInfoPopUpDescription = NULL;
		IFlashVariableObject *pInfoPopUpMapName = NULL;
		IFlashVariableObject *pInfoPopUpGameType = NULL;
		IFlashVariableObject *pInfoPopUpPlayerCount = NULL;
		IFlashVariableObject *pInfoPopUpMapImage = NULL;
		IFlashVariableObject *pNames1 = NULL;
		IFlashVariableObject *pOptions = NULL;
		IFlashVariableObject *pFavDisplay = NULL;
		
		IFlashVariableObject *pInfoPopUpFavouriteBtn = NULL;
		IFlashVariableObject *pInfoPopUpJoinBtn = NULL;

		FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, pSubScreen);
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH), pInfoPopUp);

		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".WaitingSpinner"), pWaitingSpinner);
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".Error"), pError);
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".Error.Message"), pErrorMessage);

		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".ServerName"), pInfoPopUpServerName);
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".Description"), pInfoPopUpDescription);
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".MapName"), pInfoPopUpMapName);
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".GameType"), pInfoPopUpGameType);
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".PlayerCount"), pInfoPopUpPlayerCount);
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".MapImage"), pInfoPopUpMapImage);
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".Names1"), pNames1);
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".Options"), pOptions);
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".FaveDisplay"), pFavDisplay);
		
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".PCButtons.FavouriteBtn"), pInfoPopUpFavouriteBtn);
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".PCButtons.JoinBtn"), pInfoPopUpJoinBtn);
		
		pSubScreen->Invoke0("OpenInfoPopUp");
		m_bInfoPopUpOpen = true;

		pWaitingSpinner->SetVisible(bValidServer);

		pInfoPopUp->SetMember("m_serverIndex", SFlashVarValue(m_currentSelectedServerIndex));

		pInfoPopUpServerName->SetText(serverInfo.m_hostName.c_str());
		pInfoPopUpDescription->SetText("");
		pInfoPopUpMapName->SetText(serverInfo.m_mapDisplayName.c_str());
		if (serverInfo.m_gameTypeDisplayName.empty() || serverInfo.m_gameVariantDisplayName.empty())
		{
			pInfoPopUpGameType->SetText(string().Format("%s", serverInfo.m_gameTypeDisplayName.c_str()).c_str());
		}
		else
		{
			pInfoPopUpGameType->SetText(string().Format("%s - %s", serverInfo.m_gameTypeDisplayName.c_str(), serverInfo.m_gameVariantDisplayName.c_str()).c_str());
		}

		const char* pPlayersString = "@ui_serverlist_info_players_unknown";
		if (serverInfo.m_maxPlayers>0)
		{
			CryFixedStringT<8> playersString, maxPlayersString;
			playersString.Format("%d", serverInfo.m_numPlayers);
			maxPlayersString.Format("%d", serverInfo.m_maxPlayers);
			pPlayersString = CHUDUtils::LocalizeString("@ui_serverlist_info_players", playersString.c_str(), maxPlayersString.c_str());
		}
		pInfoPopUpPlayerCount->SetText(pPlayersString);

		pNames1->SetText("");

		if (CGameLobby *pGameLobby = g_pGame->GetGameLobby())
		{
			CryFixedStringT<128> mapImagePath;
			CFlashFrontEnd * pFlashFrontEnd = g_pGame->GetFlashMenu();
			if (pFlashFrontEnd)
			{
				pFlashFrontEnd->GetImageName(serverInfo.m_mapName.c_str(), &mapImagePath, CFlashFrontEnd::eLSI_Preview);
			}

			if (!mapImagePath.empty())
			{
				CryFixedStringT<134> loadImagePath;
				loadImagePath.Format("img://%s", mapImagePath.c_str());
				pInfoPopUpMapImage->Invoke1("loadMovie", SFlashVarValue(loadImagePath.c_str()));
			}
		}

#if IMPLEMENT_PC_BLADES
		if (CGameServerLists *pGameServerLists = g_pGame->GetGameServerLists())
		{
			bool isFavourite = false;
			bool bShowFavourites = false;
			if (serverInfo.m_sessionFavouriteKeyId.IsValid())
			{
				isFavourite = pGameServerLists->InList(CGameServerLists::eGSL_Favourite, serverInfo.m_sessionFavouriteKeyId);
				bShowFavourites = true;
			}
			else
			{
				if ((gEnv->pLobby->GetLobbyServiceType() == eCLS_Online) && (m_taskId == CryLobbyInvalidTaskID))
				{
					m_pendingRequestedSessionId.reset();

					ICrysis3MatchMaking *pC3MatchMaking = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby()->GetCrysis3MatchMaking();
					if (pC3MatchMaking->SessionGetPersistentId(serverInfo.m_sessionId, &m_taskId, CUIServerList::GetPersistentIdCallback, this))
					{
						m_taskId = CryLobbyInvalidTaskID;
					}
				}
				else
				{
					m_pendingRequestedSessionId = serverInfo.m_sessionId;
				}
			}
			pInfoPopUpFavouriteBtn->Invoke1("UpdateState", SFlashVarValue(isFavourite));
			pInfoPopUpFavouriteBtn->SetVisible(bShowFavourites);
			pFavDisplay->SetVisible(bShowFavourites && isFavourite);
		}
#endif

		pInfoPopUpJoinBtn->SetVisible(bValidServer);

		pOptions->SetVisible(false);

		pError->SetVisible(!bValidServer);
		if (!bValidServer)
		{
			pErrorMessage->SetText("@ui_serverlist_info_error_unavailable");
		}

		FE_FLASHOBJ_SAFERELEASE(pWaitingSpinner);
		FE_FLASHOBJ_SAFERELEASE(pError);
		FE_FLASHOBJ_SAFERELEASE(pErrorMessage);
		FE_FLASHOBJ_SAFERELEASE(pSubScreen);
		FE_FLASHOBJ_SAFERELEASE(pInfoPopUp);
		FE_FLASHOBJ_SAFERELEASE(pInfoPopUpServerName);
		FE_FLASHOBJ_SAFERELEASE(pInfoPopUpDescription);
		FE_FLASHOBJ_SAFERELEASE(pInfoPopUpMapName);
		FE_FLASHOBJ_SAFERELEASE(pInfoPopUpGameType);
		FE_FLASHOBJ_SAFERELEASE(pInfoPopUpPlayerCount);
		FE_FLASHOBJ_SAFERELEASE(pInfoPopUpMapImage);
		FE_FLASHOBJ_SAFERELEASE(pInfoPopUpFavouriteBtn);
		FE_FLASHOBJ_SAFERELEASE(pInfoPopUpJoinBtn);
		FE_FLASHOBJ_SAFERELEASE(pNames1);
		FE_FLASHOBJ_SAFERELEASE(pOptions);
		FE_FLASHOBJ_SAFERELEASE(pFavDisplay);

		IFlashVariableObject *pImageLoader = NULL;
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".ServerImage.ImageLoader"), pImageLoader);
		pImageLoader->SetVisible(false);
		FE_FLASHOBJ_SAFERELEASE(pImageLoader);


#if !defined(_RELEASE)
		CHUDCVars *pHUDCVars = g_pGame->GetHUD() ? g_pGame->GetHUD()->GetCVars() : NULL;
		if (pHUDCVars && pHUDCVars->menu_useTestData)
		{
			SDetailedServerInfo serverDetails;
			strncpy(serverDetails.m_motd, "This is an example MOTD string because you are using menu_useTestData :)", DETAILED_SESSION_INFO_MOTD_SIZE);
			strncpy(serverDetails.m_url, "http://www.google.com", DETAILED_SESSION_INFO_URL_SIZE);

			for (int i=0; i< MAX_PLAYER_LIMIT; ++i)
			{
				strncpy(serverDetails.m_names[i], string().Format("Player_%d",i).c_str(), CRYLOBBY_USER_NAME_LENGTH);
			}
			serverDetails.m_namesCount = MAX_PLAYER_LIMIT;
			memset(serverDetails.m_customs, 50, sizeof(serverDetails.m_customs[0])*DETAILED_SESSION_MAX_CUSTOMS);

			int numCustoms = 0;
			if (CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager())
			{
				numCustoms = (int)pPlaylistManager->GetGameModeOptionCount();
			}
			serverDetails.m_customsCount = numCustoms;

			UpdateExtendedInfoPopUp(pFlashPlayer, &serverDetails);
		}
#endif
	}
	else
	{
		FrontendWarning("Requested extended info pop-up without a valid server");
	}
}

#if USE_SERVER_IMAGE_CACHE
//------------------------------------------------------------------------
// Called when a server image finishes downloading, if it's still being displayed then show it.
void CUIServerList::ServerImageDownloaded(CryHashStringId urlHash, CryFixedStringT<DETAILED_SESSION_INFO_URL_SIZE> URLString)
{
#if USE_BLAZE_PC
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	IFlashPlayer *pFlashPlayer = pFlashMenu ? pFlashMenu->GetFlash() : NULL;

	const uint32 numServers = m_allServers[m_displayType].size();
	if (!URLString.empty() && pFlashPlayer && m_bInfoPopUpOpen && m_currentSelectedServerValid && m_currentSelectedServerIndex>=0 && m_currentSelectedServerIndex<(int)numServers)
	{
		const CUIServerList::SServerInfo &serverInfo = m_allServers[m_displayType][m_currentSelectedServerIndex];

		if (serverInfo.m_sessionId != CrySessionInvalidID)
		{
			if (CGameLobby *pGameLobby = g_pGame->GetGameLobby())
			{
				const SDetailedServerInfo* pDetailedServerInfo = pGameLobby->GetDetailedServerInfo();
				if (pDetailedServerInfo->m_url && pDetailedServerInfo->m_url[0]!='\0')
				{
					CryHashStringId serverUrlHash = pDetailedServerInfo->m_url;
					if (urlHash==serverUrlHash)
					{
						IFlashVariableObject *pImageLoader = NULL;
						FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".ServerImage.ImageLoader"), pImageLoader);

						pImageLoader->SetVisible(true);

						CryFixedStringT<134> loadImagePath;
						loadImagePath.Format("img://%s", URLString.c_str());
						pImageLoader->Invoke1("loadMovie", SFlashVarValue(loadImagePath.c_str()));

						FE_FLASHOBJ_SAFERELEASE(pImageLoader);
					}
				}
			}
		}
	}
#endif
}
#endif


//------------------------------------------------------------------------
void CUIServerList::UpdateExtendedInfoPopUp(IFlashPlayer *pFlashPlayer, SDetailedServerInfo* pDetails)
{
	CRY_ASSERT(pDetails);
	const uint32 numServers = m_allServers[m_displayType].size();
	if (pDetails && pFlashPlayer && m_bInfoPopUpOpen && m_currentSelectedServerValid && m_currentSelectedServerIndex>=0 && m_currentSelectedServerIndex<(int)numServers)
	{
		const CUIServerList::SServerInfo &serverInfo = m_allServers[m_displayType][m_currentSelectedServerIndex];
		IFlashVariableObject *pDescription = NULL, *pWaitingSpinner = NULL, *pPlayers = NULL, *pNames1 = NULL, *pOptions = NULL, *pOptions1 = NULL, *pOptions2 = NULL, *pScrollBar = NULL;

		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".Description"), pDescription);
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".WaitingSpinner"), pWaitingSpinner);
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".PlayerCount"), pPlayers);
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".Names1"), pNames1);
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".Options"), pOptions);
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".Options.Options1"), pOptions1);
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".Options.Options2"), pOptions2);
		FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".Options.Scrollbar"), pScrollBar);

		pWaitingSpinner->SetVisible(false);

		// MOTD
		const bool bHasMOTD = (pDetails->m_motd && pDetails->m_motd[0] != '\0');
		pDescription->SetText(bHasMOTD ? pDetails->m_motd : "@ui_serverlist_info_default_message");

		// Players
		const char* pPlayersString = "@ui_serverlist_info_players_unknown";
		if (serverInfo.m_maxPlayers>0)
		{
			CryFixedStringT<8> playersString, maxPlayersString;
			playersString.Format("%d", pDetails->m_namesCount);
			maxPlayersString.Format("%d", serverInfo.m_maxPlayers);
			pPlayersString = CHUDUtils::LocalizeString("@ui_serverlist_info_players", playersString.c_str(), maxPlayersString.c_str());
		}
		pPlayers->SetText(pPlayersString);

		string playerNames1;
		string tempString;

		uint32 count = pDetails->m_namesCount;
		for (uint32 i = 0; i < count; i++)
		{
			tempString.Format("%s\n", pDetails->m_names[i]);
			playerNames1 += tempString.c_str();
		}

		pNames1->SetText(playerNames1.c_str());

		int numOptionStrings = 0;
		string customOptionStrings1, customOptionStrings2;

		if (CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager())
		{
			const char *pGameModeName = serverInfo.m_gameTypeName.c_str();
			int numCustoms = MIN(pDetails->m_customsCount, DETAILED_SESSION_MAX_CUSTOMS);
			for (int i=0; i<numCustoms; ++i)
			{
				CryFixedStringT<32> profileOptionName;
				pPlaylistManager->GetGameModeProfileOptionName(i, profileOptionName);

				// Search for option switch
				CCustomVariantOption::TSwitchGamemodeOptionArray::iterator it = CCustomVariantOption::s_gamemodeSwitchesArray.begin();
				CCustomVariantOption::TSwitchGamemodeOptionArray::const_iterator itEnd = CCustomVariantOption::s_gamemodeSwitchesArray.end();
				for (;it!=itEnd;++it)
				{
					CMenuSwitch *pGameModeSwitch = (*it);
					if (pGameModeSwitch->IsProfileOptionName(profileOptionName.c_str()))
					{
						int intValue = 0;
						float floatValue = 0.f;
						int floatPrecision = 0;
						CryFixedStringT<32> strValue;

						int type = pPlaylistManager->UnpackCustomVariantOptionProfileValues(pDetails->m_customs[i], i, &intValue, &floatValue, &floatPrecision);

						if (type == CVAR_INT)
						{
							strValue.Format("%d", intValue);
						}
						else if (type == CVAR_FLOAT)
						{
							strValue.Format("%%.%df", floatPrecision);
							strValue.Format(strValue.c_str(), floatValue);
						}

						const char *pOptionCaption = pGameModeSwitch->GetCaptionName();
						const char *pOptionString = pGameModeSwitch->GetOptionString(intValue, floatValue, strValue.c_str());

						CryFixedStringT<128> optionDisplayValue;
						if (pOptionString)
						{
							optionDisplayValue = pOptionString;
						}
						else
						{
							optionDisplayValue = strValue.c_str();

							if (!optionDisplayValue.empty())
							{
								pOptionString = pGameModeSwitch->GetDefaultOptionCaption();
								if (pOptionString)
								{
									optionDisplayValue = CHUDUtils::LocalizeString(pOptionString, optionDisplayValue.c_str());
								}
							}
						}

						bool bFound = false;
						bool bValid = false;

						CMenuGamemodesFilter::TMenuGamemodeFiltersArray::iterator itFilter = CMenuGamemodesFilter::s_gamemodeFiltersArray.begin();
						CMenuGamemodesFilter::TMenuGamemodeFiltersArray::const_iterator itFilterEnd = CMenuGamemodesFilter::s_gamemodeFiltersArray.end();
						for (;itFilter!=itFilterEnd && bFound==false;++itFilter)
						{
							bValid = (*itFilter)->HasObjectAndIsGamemode(pGameModeSwitch, pGameModeName, bFound);
						}

						if (!bFound || bValid)
						{
							if (!optionDisplayValue.empty() && optionDisplayValue.at(0) == '@')
							{
								optionDisplayValue = CHUDUtils::LocalizeString(optionDisplayValue.c_str());
							}

							string tmpString;
							tmpString = CHUDUtils::LocalizeString(pOptionCaption);
							tmpString.Format("%s: %s\n", tmpString.c_str(), optionDisplayValue.c_str());

							++numOptionStrings;
							if ((numOptionStrings%2) == 0)
							{
								customOptionStrings2 += tmpString;
							}
							else
							{
								customOptionStrings1 += tmpString;
							}

							break;
						}

						// Some options have the same switch but different values per gamemode. So we can't break here :(
					}
				}
			}
		}

		// Both options text must have the same number of lines to scroll together
		if ((numOptionStrings%2) != 0)
		{
			customOptionStrings2 += "\n";
		}

		pOptions->SetVisible(true);
		pOptions1->SetText(customOptionStrings1.c_str());
		pOptions2->SetText(customOptionStrings2.c_str());

		pScrollBar->Invoke0("Refresh");

		FE_FLASHOBJ_SAFERELEASE(pDescription);
		FE_FLASHOBJ_SAFERELEASE(pWaitingSpinner);
		FE_FLASHOBJ_SAFERELEASE(pPlayers);
		FE_FLASHOBJ_SAFERELEASE(pNames1);
		FE_FLASHOBJ_SAFERELEASE(pOptions);
		FE_FLASHOBJ_SAFERELEASE(pOptions1);
		FE_FLASHOBJ_SAFERELEASE(pOptions2);
		FE_FLASHOBJ_SAFERELEASE(pScrollBar);

#if USE_SERVER_IMAGE_CACHE
		CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub();
		CServerImageCache *pServerImageCache = pMPMenu ? pMPMenu->GetServerImageCache() : NULL;
		if (pServerImageCache)
		{
			CryHashStringId urlHash = pDetails->m_url;
			CryFixedStringT<DETAILED_SESSION_INFO_URL_SIZE> imagePath;
			pServerImageCache->GetServerImageFromCache(urlHash, pDetails->m_url, true, &imagePath, this);
			if (!imagePath.empty())
			{
				ServerImageDownloaded(urlHash, imagePath.c_str());
			}
		}
#endif
	}
	else
	{
		FrontendWarning("Updating extended info pop-up without a valid server");
	}
}

//------------------------------------------------------------------------
void CUIServerList::ClosedExtendedInfoPopUp(IFlashPlayer *pFlashPlayer)
{
#if USE_SERVER_IMAGE_CACHE
	CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub();
	CServerImageCache *pServerImageCache = pMPMenu ? pMPMenu->GetServerImageCache() : NULL;
	if (pServerImageCache)
	{
		const uint32 numServers = m_allServers[m_displayType].size();
		if (m_currentSelectedServerValid && m_currentSelectedServerIndex>=0 && m_currentSelectedServerIndex<(int)numServers)
		{
			const CUIServerList::SServerInfo &serverInfo = m_allServers[m_displayType][m_currentSelectedServerIndex];
			//pServerImageCache->CancelDownload(serverInfo.m_sessionFavouriteKeyId);
		}
	}
#endif

#if IMPLEMENT_PC_BLADES
	if (m_displayType == eSLDT_Favorites)
	{
		TAllServers::iterator it = m_allServers[m_displayType].begin();		
		while(it != m_allServers[m_displayType].end())
		{
			const SPersistentGameId &sessionFavouriteKeyId = it->m_sessionFavouriteKeyId;
			if (!g_pGame->GetGameServerLists()->InList(CGameServerLists::eGSL_Favourite, sessionFavouriteKeyId))
			{
				CryLog("[UI] Removed %s", sessionFavouriteKeyId.ToString());
				it = m_allServers[m_displayType].erase(it);
				m_displayUpdate = true;
			}
			else
			{
				++it;
			}
		}
	}
#endif

	m_bInfoPopUpOpen = false;

#if USE_BLAZE_PC
	CGameLobby *pGameLobby = g_pGame->GetGameLobby();
	if(pGameLobby)
	{
		pGameLobby->CancelDetailedServerInfoRequest();
	}
#endif
}

//------------------------------------------------------------------------
void CUIServerList::UpdateServerList(IFlashPlayer *pFlashPlayer)
{
	CRY_ASSERT(m_displayRows[0]);
	CRY_ASSERT(pFlashPlayer);

	IFlashVariableObject *pSubScreen = NULL;
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, pSubScreen);

	bool bValidSession = false;
	if (m_currentSelectedServerValid && (m_currentSelectedServerIndex >= 0) && (m_currentSelectedServerIndex < (int)m_allServers[m_displayType].size()))
	{
		SServerInfo &serverInfo = m_allServers[m_displayType][m_currentSelectedServerIndex];
		bValidSession = (serverInfo.m_sessionId != CrySessionInvalidID);
	}

	const int selectedServer = (m_currentSelectedServerValid ? m_currentSelectedServerIndex : -1);
	SFlashVarValue pArgs[] = { selectedServer, bValidSession };
	pSubScreen->Invoke("SetCurrentSelectIndex", pArgs, 2);

	uint32 rowIndex = 0;
	const uint32 serverListSize = m_displayedServers.size();

	for (uint32 i = 0; i < MAX_DISPLAY_SERVER_ROWS; ++i)
	{
		m_displayRows[i]->SetMember("m_serverInfo", SFlashVarValue::CreateNull());
		m_displayRows[i]->SetVisible(false);
	}

	for (uint32 i = m_startIndex; ((rowIndex < MAX_DISPLAY_SERVER_ROWS) && (i < (m_startIndex + MAX_DISPLAY_SERVER_ROWS)) && (i < serverListSize)); ++i)
	{
		const uint32 serverIndex = m_displayedServers[i];
		const CUIServerList::SServerInfo &serverInfo = m_allServers[m_displayType][serverIndex];

		IFlashVariableObject *pNewObject = NULL;
		if (pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
		{
			string playersString;
			if (serverInfo.m_maxPlayers > 0)
			{
				if(serverInfo.m_numSpectators == 0)
				{
					playersString.Format("%d / %d", serverInfo.m_numPlayers, serverInfo.m_maxPlayers);
				}
				else
				{
					playersString.Format("%d (%d) / %d", serverInfo.m_numPlayers, serverInfo.m_numSpectators, serverInfo.m_maxPlayers);
				}
			}

			pNewObject->SetMember("m_index", serverIndex);
			pNewObject->SetMember("m_id", serverInfo.m_serverId);
			pNewObject->SetMember("m_name", serverInfo.m_hostName.c_str());
			pNewObject->SetMember("m_ping", serverInfo.m_ping);
			pNewObject->SetMember("m_players", playersString.c_str());
			pNewObject->SetMember("m_map", serverInfo.m_mapDisplayName.c_str());
			pNewObject->SetMember("m_gamemode", serverInfo.m_gameTypeDisplayName.c_str());
			pNewObject->SetMember("m_gamevariant", serverInfo.m_gameVariantDisplayName.c_str());
			pNewObject->SetMember("m_official", serverInfo.m_official);
			pNewObject->SetMember("m_ranked", serverInfo.m_ranked);
			pNewObject->SetMember("m_reqPassword", serverInfo.m_reqPassword);
			pNewObject->SetMember("m_friends", serverInfo.m_friends);
			pNewObject->SetMember("m_valid", (serverInfo.m_sessionId!=CrySessionInvalidID));
			pNewObject->SetMember("m_spectatable", (serverInfo.m_maxSpectators>0));
			m_displayRows[rowIndex]->SetMember("m_serverInfo", pNewObject);
			m_displayRows[rowIndex]->SetVisible(true);

			FE_FLASHOBJ_SAFERELEASE(pNewObject);
		}

		pSubScreen->Invoke1("UpdateServerInfoIndex", rowIndex);
		++rowIndex;
	}
	
	pSubScreen->SetMember("m_entriesFilled", rowIndex);

	FE_FLASHOBJ_SAFERELEASE(pSubScreen);

	SetTotalNumServers(pFlashPlayer);
}

void CUIServerList::SetTotalNumServers(IFlashPlayer *pFlashPlayer)
{
	CRY_ASSERT(pFlashPlayer);

	uint32 serverListSize = m_displayedServers.size();
	uint32 totalServers = m_allServers[m_displayType].size();

	IFlashVariableObject *pDisplayedServers = NULL, *pTotalServers = NULL, *pFiltered = NULL;
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("ServerList.NumServers"), pDisplayedServers);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("ServerList.TotalNumServers"), pTotalServers);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("ServerList.Filtered"), pFiltered);

	CryFixedStringT<128> tmpString;
	tmpString.Format("%d", serverListSize);
	pDisplayedServers->SetText( CHUDUtils::LocalizeString("@ui_serverlist_total_found", tmpString.c_str()) );

	tmpString.Format("%d", totalServers);
	pTotalServers->SetText(tmpString.c_str());

	const bool serverListActive = m_serverFilter.IsActive();
	pFiltered->SetVisible(serverListActive);

	if (serverListActive)
	{
		tmpString.Format("%d", totalServers-serverListSize);
		pFiltered->SetText( CHUDUtils::LocalizeString("@ui_serverlist_filtered", tmpString.c_str()) );
	}

	FE_FLASHOBJ_SAFERELEASE(pDisplayedServers);
	FE_FLASHOBJ_SAFERELEASE(pTotalServers);
	FE_FLASHOBJ_SAFERELEASE(pFiltered);

	if (m_scrollObject)
	{
		m_scrollObject->SetMember("maxscroll", serverListSize-MAX_DISPLAY_SERVER_ROWS);
		pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("ServerList.Scrollbar.Refresh"));
	}
}

//------------------------------------------------------------------------
void CUIServerList::UpdateDisplayServers()
{
	m_displayedServers.clear();
	m_currentSelectedServerValid = false;

	const int pingFilter = m_serverFilter.m_ping.empty() ? 0 : atoi(m_serverFilter.m_ping.c_str());

	const uint32 serverListSize = m_allServers[m_displayType].size();
	for (uint32 i=0; i<serverListSize; ++i)
	{
		// Filter servers
		const CUIServerList::SServerInfo &serverInfo = m_allServers[m_displayType][i];

		if (pingFilter>0 && serverInfo.m_ping>=pingFilter)
			continue;

		if ((m_serverFilter.m_ranked==SServerFilter::eSCT_OnlyShow && !serverInfo.m_ranked) || (m_serverFilter.m_ranked==SServerFilter::eSCT_OnlyDontShow && serverInfo.m_ranked))
			continue;

		if ((m_serverFilter.m_reqPassword==SServerFilter::eSCT_OnlyShow && !serverInfo.m_reqPassword) || (m_serverFilter.m_reqPassword==SServerFilter::eSCT_OnlyDontShow && serverInfo.m_reqPassword))
			continue;

		if ((m_serverFilter.m_full==SServerFilter::eSCT_OnlyShow && !serverInfo.IsFull()) || (m_serverFilter.m_full==SServerFilter::eSCT_OnlyDontShow && serverInfo.IsFull()))
			continue;

		if ((m_serverFilter.m_empty==SServerFilter::eSCT_OnlyShow && !serverInfo.IsEmpty()) || (m_serverFilter.m_empty==SServerFilter::eSCT_OnlyDontShow && serverInfo.IsEmpty()))
			continue;

		if ((m_serverFilter.m_friends==SServerFilter::eSCT_OnlyShow && !serverInfo.m_friends) || (m_serverFilter.m_friends==SServerFilter::eSCT_OnlyDontShow && serverInfo.m_friends))
			continue;

		if ((m_serverFilter.m_official==SServerFilter::eSCT_OnlyShow && !serverInfo.m_official) || (m_serverFilter.m_official==SServerFilter::eSCT_OnlyDontShow && serverInfo.m_official))
			continue;

		if ((m_serverFilter.m_regionBit != eSR_All) && !(m_serverFilter.m_regionBit & serverInfo.m_region))
			continue;

		if (!m_serverFilter.m_gameTypeName.empty() && m_serverFilter.m_gameTypeName.compare(serverInfo.m_gameTypeName.c_str())!=0)
			continue;

		if (!m_serverFilter.m_gameVariant.empty() && m_serverFilter.m_gameVariant.compare(serverInfo.m_gameVariantName.c_str())!=0)
			continue;

		TFixedString32 tempString = serverInfo.m_hostName.c_str();
		tempString.MakeLower();
		if (!tempString.empty() && tempString.find(m_serverFilter.m_hostName.c_str()) == string::npos)
			continue;

		if (!tempString.empty())
		{
			TFixedString32 tempFilterString = m_serverFilter.m_mapName.c_str();
			tempString = serverInfo.m_mapName.c_str();
			tempString.MakeLower();
			tempFilterString.MakeLower();
			if (tempString.find(tempFilterString.c_str()) == string::npos)
				continue;
		}

		if (m_currentSelectedServerIndex>=0 && m_currentSelectedServerIndex==(int)i)
		{
			m_currentSelectedServerValid = true;
		}

		m_displayedServers.push_back(i);
	}

	SortServers();
	SetStartIndex(m_startIndex);

	/*
	// Highlights currently selected server in the middle
	if (m_currentSelectedServerValid && m_currentSelectedServerIndex>=0)
	{
		uint32 numDisplayedServers = m_displayedServers.size();
		for(uint32 i=0;i<numDisplayedServers;++i)
		{
			if ((int)m_displayedServers[i] == m_currentSelectedServerIndex)
			{
				uint32 middle = MAX((int)i - (int)((MAX_DISPLAY_SERVER_ROWS-1) / 2), 0);
				SetStartIndex(middle);
				break;
			}
		}
	}
	*/

	IFlashPlayer *pFlashPlayer = g_pGame->GetFlashFrontEnd()->GetFlash();
	if (m_scrollObject != NULL && pFlashPlayer != NULL)
	{
		m_scrollObject->SetMember("scroll", m_startIndex);
		pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("ServerList.Scrollbar.Refresh"));
	}

	UpdateServerList(g_pGame->GetFlashFrontEnd()->GetFlash());
}

//------------------------------------------------------------------------
void CUIServerList::Update(float frameTime)
{
	float curTime = gEnv->pTimer->GetAsyncCurTime();
	
	int serverListSize = (int)m_allServers[m_displayType].size();
	float serverLerp = MAX((float)(serverListSize-MENU_UPDATE_SERVER_DISPLAY_SERV_MIN),0.f) / (float)(MENU_UPDATE_SERVER_DISPLAY_SERV_MAX - MENU_UPDATE_SERVER_DISPLAY_SERV_MIN);
	serverLerp = MIN(serverLerp, 1.f);

	float updateInterval = MENU_UPDATE_SERVER_DISPLAY_INTERVAL_MIN;
	updateInterval += serverLerp * (MENU_UPDATE_SERVER_DISPLAY_INTERVAL_MAX - MENU_UPDATE_SERVER_DISPLAY_INTERVAL_MIN);

	if (m_displayUpdate && (m_lastUpdateTime < (curTime - updateInterval)))
	{
		//CryLog("NumServers:%d, updateInterval:%f", serverListSize, updateInterval);

		UpdateDisplayServers();

		m_lastUpdateTime = gEnv->pTimer->GetAsyncCurTime();
		m_displayUpdate = false;

		if (m_bSearchSpinnerActive && !m_bSearchInProgressOrQueued[m_displayType])
		{
			IFlashPlayer *pFlashPlayer = g_pGame->GetFlashFrontEnd()->GetFlash();
			if (pFlashPlayer)
			{
				pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("SearchComplete"));
			}

			IFlashVariableObject *pRefreshButton = NULL;
			FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("PCButtons.RefreshBtn"), pRefreshButton);
			pRefreshButton->SetVisible(true);
			FE_FLASHOBJ_SAFERELEASE(pRefreshButton);

			m_bSearchSpinnerActive = false;
		}
	}

#ifndef _RELEASE
	IFlashPlayer *pFlashPlayer = g_pGame->GetFlashFrontEnd()->GetFlash();
	CHUDCVars *pHUDCVars = g_pGame->GetHUD() ? g_pGame->GetHUD()->GetCVars() : NULL;
	if (pHUDCVars != NULL && pHUDCVars->menu_useTestData && pHUDCVars->menu_serverListTest_addAllServers==0 && m_displayType==eSLDT_All)
	{
		if (m_allServers[m_displayType].size() < (uint32)pHUDCVars->menu_serverListTest_numServers)
		{
			m_updateTimer += frameTime;
			if (m_updateTimer >= MENU_TEST_RANDOM_SERVER_ADD_TIME)
			{
				uint32 numRand = cry_rand() % (uint32)pHUDCVars->menu_serverListTest_serversIncrements;
				numRand = MIN((uint32)pHUDCVars->menu_serverListTest_numServers - m_allServers[m_displayType].size(), numRand);

				AddDummyServers_Debug(numRand, pFlashPlayer);

				m_updateTimer = 0.f;
			}
		}
	}
#endif
}

#ifndef _RELEASE
//------------------------------------------------------------------------
void CUIServerList::AddDummyServers_Debug(const uint32 numServers, IFlashPlayer *pFlashPlayer)
{
	SServerInfo dummyServerInfo;
	dummyServerInfo.m_gameVersion = "1.3.3.7";
	dummyServerInfo.m_maxPlayers = MAX_PLAYER_LIMIT;

	for (uint32 i=0; i<numServers; ++i)
	{
		dummyServerInfo.m_gameTypeName = (i%3) ? "TeamInstantAction" : "CaptureTheFlag";
		dummyServerInfo.m_gameTypeDisplayName = (i%3) ? "TEAM INSTANT ACTION" : "CAPTURE THE RELAY";
		dummyServerInfo.m_gameVariantName = (i%10) ? "Standard" : "Pro";
		dummyServerInfo.m_gameVariantDisplayName = (i%10) ? "STANDARD" : "PRO";
		dummyServerInfo.m_mapName = (i%2) ? "Wars/cw2_pier" : "Wars/cw2_rooftop_gardens";
		dummyServerInfo.m_mapDisplayName = (i%2) ? "PIER 17" : "ROOFTOP GARDENS";
		dummyServerInfo.m_hostName = string().Format("%s %s #%d", (i%3)?"Awesome":"Super", (i%2)?"Server":"Session", i).c_str();
		dummyServerInfo.m_numPlayers = cry_rand()%(MAX_PLAYER_LIMIT+1);
		dummyServerInfo.m_ping = cry_rand()%999;
		dummyServerInfo.m_serverId = i;
		dummyServerInfo.m_official = (cry_rand()%2)==0;
		dummyServerInfo.m_ranked = (cry_rand()%2)==0;
		dummyServerInfo.m_reqPassword = (cry_rand()%2)==0;
		dummyServerInfo.m_friends = (cry_rand()%2)==0;
		dummyServerInfo.m_region = BIT(cry_rand()%22);

		AddServer(eSLDT_All, dummyServerInfo, pFlashPlayer);	
	}
}
#endif

//------------------------------------------------------------------------
void CUIServerList::SortServers()
{
	std::sort(m_displayedServers.begin(), m_displayedServers.end(), SSortServers(&m_allServers[m_displayType], m_sortAscending, m_sortType, m_previousSortAscending, m_previousSortType));
}

//------------------------------------------------------------------------
void CUIServerList::SetSortType(const char* sortType, bool sortAscending)
{
	EServerListSortType newSortType = KEY_BY_VALUE(sortType, CUIServerList::s_serverListSortTypeStrings);
	if (m_sortType != newSortType)
	{
		m_previousSortType = m_sortType;
		m_previousSortAscending = m_sortAscending;
	}
	else if (m_sortAscending != sortAscending)
	{
		m_previousSortAscending = m_sortAscending;
	}

	m_sortType = newSortType;
	m_sortAscending = sortAscending;

	SortServers();
	UpdateServerList(g_pGame->GetFlashFrontEnd()->GetFlash());
}

//------------------------------------------------------------------------
// CUIServerList::SSortServers
//------------------------------------------------------------------------
CUIServerList::SSortServers::ESortResult CUIServerList::SSortServers::StringCompare(const char* string1, const char* string2, const bool sortAscending) const
{
	CRY_ASSERT(string1 && string2);

	int length1 = strlen(string1);
	int length2 = strlen(string2);

	ESortResult result = StringCompare(string1, string2, sortAscending, length1, length2, true);
	if (result == eSR_Same)
	{
		result = StringCompare(string1, string2, sortAscending, length1, length2, false);
	}

	return result;
}

bool char_isnumber(char c)
{
	return (c >= '0') && (c <= '9');
}

CUIServerList::SSortServers::ESortResult CUIServerList::SSortServers::StringCompare( const char* string1, const char* string2, const bool sortAscending, int length1, int length2, bool bIgnoreCase ) const
{
	for(int i=0; i<length1 && i<length2; ++i)
	{
		int char1 = string1[i];
		int char2 = string2[i];

		if (char_isnumber(char1) && char_isnumber(char2))
		{
			int num1 = atoi(string1 + i);
			int num2 = atoi(string2 + i);
			if (num1 < num2)
			{
				return sortAscending ? eSR_Less : eSR_Greater;
			}
			else if (num1 > num2)
			{
				return !sortAscending ? eSR_Less : eSR_Greater;
			}
		}
		else
		{
			if (bIgnoreCase)
			{
				char1 = tolower(char1);
				char2 = tolower(char2);
			}

			if (char1 < char2)
				return sortAscending ? eSR_Less : eSR_Greater;
			else if (char1 > char2)
				return !sortAscending ? eSR_Less : eSR_Greater;
		}
	}

	if (length1 > length2)
	{
		return sortAscending ? eSR_Less : eSR_Greater;
	}
	else if (length1 < length2)
	{
		return !sortAscending ? eSR_Less : eSR_Greater;
	}
	else
	{
		return eSR_Same;
	}
}

bool CUIServerList::SSortServers::operator()(uint32 lhs, uint32 rhs) const
{
	const uint32 serverListSize = m_allServers->size();

	CRY_ASSERT((lhs < serverListSize) && (rhs < serverListSize));

	const CUIServerList::SServerInfo& elem1 = m_allServers->at(lhs);
	const CUIServerList::SServerInfo& elem2 = m_allServers->at(rhs);

	ESortResult result = GetSortResult(m_sortType, m_sortAscending, elem1, elem2);
	if (result == eSR_Less)
	{
		return true;
	}
	else if (result == eSR_Greater)
	{
		return false;
	}

	// Same by first sort

	if (m_sortType != m_previousSortType)
	{
		result = GetSortResult(m_previousSortType, m_previousSortAscending, elem1, elem2);
		if (result == eSR_Less)
		{
			return true;
		}
		else if (result == eSR_Greater)
		{
			return false;
		}
	}

	// Same by second sort

	return false;
}

CUIServerList::SSortServers::ESortResult CUIServerList::SSortServers::GetSortResult(const EServerListSortType sortType, const bool sortAscending,  const CUIServerList::SServerInfo& elem1, const CUIServerList::SServerInfo& elem2) const
{
	switch (sortType)
	{
	case eSLST_None:
		{
			return eSR_Same;
		}
		break;
	case eSLST_Official:
		{
			// Opposite so that ascending had true at top.
			if (elem1.m_official == elem2.m_official)
			{
				return eSR_Same;
			}
			else if (sortAscending)
			{
				return elem1.m_official > elem2.m_official ? eSR_Less : eSR_Greater;
			}
			else
			{
				return elem1.m_official < elem2.m_official ? eSR_Less : eSR_Greater;
			}
		}
		break;
	case eSLST_Ranked:
		{
			// Opposite so that ascending had true at top.
			if (elem1.m_ranked == elem2.m_ranked)
			{
				return eSR_Same;
			}
			else if (sortAscending)
			{
				return elem1.m_ranked > elem2.m_ranked ? eSR_Less : eSR_Greater;
			}
			else
			{
				return elem1.m_ranked < elem2.m_ranked ? eSR_Less : eSR_Greater;
			}
		}
		break;
	case eSLST_Friends:
		{
			// Opposite so that ascending had true at top.
			if (elem1.m_friends == elem2.m_friends)
			{
				return eSR_Same;
			}
			else if (sortAscending)
			{
				return elem1.m_friends > elem2.m_friends ? eSR_Less : eSR_Greater;
			}
			else
			{
				return elem1.m_friends < elem2.m_friends ? eSR_Less : eSR_Greater;
			}
		}
		break;
	case eSLST_Passworded:
		{
			// Opposite so that ascending had true at top.
			if (elem1.m_reqPassword == elem2.m_reqPassword)
			{
				return eSR_Same;
			}
			else if (sortAscending)
			{
				return elem1.m_reqPassword > elem2.m_reqPassword ? eSR_Less : eSR_Greater;
			}
			else
			{
				return elem1.m_reqPassword < elem2.m_reqPassword ? eSR_Less : eSR_Greater;
			}
		}
		break;
	case eSLST_Name:
		{
			return StringCompare(elem1.m_hostName.c_str(), elem2.m_hostName.c_str(), sortAscending);
		}
		break;
	case eSLST_GameType:
		{
			return StringCompare(elem1.m_gameTypeName.c_str(), elem2.m_gameTypeName.c_str(), sortAscending);
		}
		break;
	case eSLST_GameVariant:
		{
			return StringCompare(elem1.m_gameVariantName.c_str(), elem2.m_gameVariantName.c_str(), sortAscending);
		}
		break;
	case eSLST_Map:
		{
			return StringCompare(elem1.m_mapName.c_str(), elem2.m_mapName.c_str(), sortAscending);
		}
		break;
	case eSLST_Players:
		{
			if (elem1.m_numPlayers == elem2.m_numPlayers)
			{
				return eSR_Same;
			}
			else if (sortAscending)
			{
				return (elem1.m_numPlayers < elem2.m_numPlayers) ? eSR_Less : eSR_Greater;
			}
			else
			{
				return (elem1.m_numPlayers > elem2.m_numPlayers) ? eSR_Less : eSR_Greater;
			}
		}
		break;
	case eSLST_Ping:
		{
			if (elem1.m_ping == elem2.m_ping)
			{
				return eSR_Same;
			}
			else if (sortAscending)
			{
				return (elem1.m_ping < elem2.m_ping) ? eSR_Less : eSR_Greater;
			}
			else
			{
				return (elem1.m_ping > elem2.m_ping) ? eSR_Less : eSR_Greater;
			}
		}
		break;
	default:
		{
			CRY_ASSERT_MESSAGE(0, "Unknown Server sort type");
			return eSR_Same;
		}
		break;
	};

	return eSR_Same;
}

bool CUIServerList::SetServerFilterData(EServerListFilterType type, const char* stringData)
{
	bool doUpdate = false;

	switch(type)
	{
	case eSLFT_HostName:
		{
			m_serverFilter.m_hostName = stringData;
			m_serverFilter.m_hostName.MakeLower();
		}
		break;
	case eSLFT_GameType:
		{
			m_serverFilter.m_gameTypeName = stringData;

			// Check variant
			bool bSupportedVariant = (stringData && stringData[0]==0);	// all is true
			CPlaylistManager *pPlaylistMgr = g_pGame->GetPlaylistManager();
			if (pPlaylistMgr != NULL && stringData && stringData[0]!=0 && !m_serverFilter.m_gameVariant.empty())
			{
				CPlaylistManager::TVariantsPtrVec supportedVariants;
				pPlaylistMgr->GetVariantsForGameMode(stringData, supportedVariants);

				const int numVariants = supportedVariants.size();
				for (int i = 0; i < numVariants; ++i)
				{
					const SGameVariant *pVariant = supportedVariants[i];

					if (stricmp(pVariant->m_name.c_str(), m_serverFilter.m_gameVariant.c_str()) == 0)
					{
						bSupportedVariant = true;
						break;
					}
				}
			}
			if (!bSupportedVariant)
			{
				m_serverFilter.m_gameVariant = "";
				doUpdate = true;
			}
		}
		break;
	case eSLFT_Variant:
		{
			m_serverFilter.m_gameVariant = stringData;
		}
		break;
	case eSLFT_Map:
		{
			m_serverFilter.m_mapName = stringData;
		}
		break;
	case eSLFT_Region:
		{
			int bitValue = 0;
			if (stricmp(stringData, "europe")==0)
			{
				bitValue = eSR_Europe;
			}
			else if (stricmp(stringData, "northamerica")==0)
			{
				bitValue = eSR_NorthAmerica;
			}
			else if (stricmp(stringData, "southamerica")==0)
			{
				bitValue = (eSR_Carribean|eSR_CentralAmerica|eSR_SouthAmerica);
			}
			else if (stricmp(stringData, "asia")==0)
			{
				bitValue = (eSR_EastAsia|eSR_SouthAsia|eSR_SouthEastAsia);
			}
			else if (stricmp(stringData, "oceania")==0)
			{
				bitValue = eSR_Pacific;
			}
			else if (stricmp(stringData, "other")==0)
			{
				bitValue = eSR_Africa;
			}
			else
			{
				m_serverFilter.m_region.clear();
				m_serverFilter.m_regionBit = eSR_All;
				break;
			}

			m_serverFilter.m_region = stringData;
			m_serverFilter.m_regionBit = bitValue;
		}
		break;
	case eSLFT_Ping:
		{
			m_serverFilter.m_ping = stringData;
		}
		break;
	default:
		{
			CRY_ASSERT_MESSAGE(0, "Invalid string data filter type");
			return false;
		}
		break;
	};
	
	if (doUpdate)
	{
		g_pGame->GetFlashMenu()->CurrentScreenCommand("mp_serverlist_filters_updated", "");
	}
	UpdateDisplayServers();

	return true;
}


bool CUIServerList::SetServerFilterData(EServerListFilterType type, int intData)
{
	bool doUpdate = false;

	SServerFilter::EServerCheckType newData = (SServerFilter::EServerCheckType)intData;

	switch(type)
	{
	case eSLFT_Ranked:
		{
			m_serverFilter.m_ranked = newData;

			if (newData == SServerFilter::eSCT_OnlyShow)
			{
				m_serverFilter.m_reqPassword = SServerFilter::eSCT_OnlyDontShow;

				doUpdate = true;
			}
		}
		break;
	case eSLFT_Passworded:
		{
			m_serverFilter.m_reqPassword = newData;

			if (newData == SServerFilter::eSCT_OnlyShow)
			{
				m_serverFilter.m_ranked = SServerFilter::eSCT_OnlyDontShow;

				doUpdate = true;
			}
		}
		break;
	case eSLFT_Full:
		{
			m_serverFilter.m_full = newData;

			if (newData == SServerFilter::eSCT_OnlyShow)
			{
				m_serverFilter.m_empty = SServerFilter::eSCT_OnlyDontShow;

				doUpdate = true;
			}
		}
		break;
	case eSLFT_Empty:
		{
			m_serverFilter.m_empty = newData;

			if (newData == SServerFilter::eSCT_OnlyShow)
			{
				m_serverFilter.m_full = SServerFilter::eSCT_OnlyDontShow;

				doUpdate = true;
			}
		}
		break;
	case eSLFT_Friends:
		{
			m_serverFilter.m_friends = newData;
		}
		break;
	case eSLFT_Official:
		{
			m_serverFilter.m_official = newData;
		}
		break;
	default:
		{
			CRY_ASSERT_MESSAGE(0, "Invalid int data filter type");
			return false;
		}
		break;
	};

	if (doUpdate)
	{
		g_pGame->GetFlashMenu()->CurrentScreenCommand("mp_serverlist_filters_updated", "");
	}
	UpdateDisplayServers();

	return true;
}

const char* CUIServerList::GetServerFilterDataString(EServerListFilterType type) const
{
	switch(type)
	{
	case eSLFT_HostName:
		{
			return m_serverFilter.m_hostName.c_str();
		}
		break;
	case eSLFT_GameType:
		{
			return m_serverFilter.m_gameTypeName.c_str();
		}
		break;
	case eSLFT_Variant:
		{
			return m_serverFilter.m_gameVariant.c_str();
		}
		break;
	case eSLFT_Map:
		{
			return m_serverFilter.m_mapName.c_str();
		}
		break;
	case eSLFT_Region:
		{
			return m_serverFilter.m_region.c_str();
		}
		break;
	case eSLFT_Ping:
		{
			return m_serverFilter.m_ping.c_str();
		}
		break;
	default:
		{
			CRY_ASSERT_MESSAGE(0, "Invalid string data filter type");
		}
		break;
	};

	return NULL;
}

int CUIServerList::GetServerFilterDataInt(EServerListFilterType type) const
{
	switch(type)
	{
	case eSLFT_Ranked:
		{
			return (int)m_serverFilter.m_ranked;
		}
		break;
	case eSLFT_Passworded:
		{
			return (int)m_serverFilter.m_reqPassword;
		}
		break;
	case eSLFT_Full:
		{
			return (int)m_serverFilter.m_full;
		}
		break;
	case eSLFT_Empty:
		{
			return (int)m_serverFilter.m_empty;
		}
		break;
	case eSLFT_Friends:
		{
			return (int)m_serverFilter.m_friends;
		}
		break;
	case eSLFT_Official:
		{
			return (int)m_serverFilter.m_official;
		}
		break;
	default:
		{
			CRY_ASSERT_MESSAGE(0, "Invalid int data filter type");
		}
		break;
	};

	return NULL;
}

CUIServerList::EServerListFilterType CUIServerList::GetFilterTypeByName(const char* name)
{
	return KEY_BY_VALUE(name, s_serverListFilterTypeStrings);
}

void CUIServerList::ServerRequiresPassword( CrySessionID sessionId, IFlashPlayer *pFlashPlayer )
{
	const int numServers = m_allServers[m_displayType].size();
	for (int i = 0; i < numServers; ++ i)
	{
		CUIServerList::SServerInfo &server = m_allServers[m_displayType][i];
		if (GameNetworkUtils::CompareCrySessionId(server.m_sessionId, sessionId))
		{
			server.m_reqPassword = true;
			UpdateServerList(pFlashPlayer);
			break;
		}
	}
}

#if IMPLEMENT_PC_BLADES
void CUIServerList::GetPersistentIdCallback( CryLobbyTaskID taskID, ECryLobbyError error, SPersistentGameId persistentId, void *pArg )
{
	CUIServerList* pThis = (CUIServerList*) pArg;
	pThis->OnGetPersistentIdCallback(taskID, error, persistentId);
}

void CUIServerList::OnGetPersistentIdCallback( CryLobbyTaskID taskID, ECryLobbyError error, SPersistentGameId persistentId)
{
	if (m_taskId == taskID)
	{
		m_taskId = CryLobbyInvalidTaskID;

		if (m_pendingRequestedSessionId.get())
		{
			ICrysis3MatchMaking *pC3MatchMaking = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby()->GetCrysis3MatchMaking();
			if (pC3MatchMaking->SessionGetPersistentId(m_pendingRequestedSessionId, &m_taskId, CUIServerList::GetPersistentIdCallback, this))
			{
				m_taskId = CryLobbyInvalidTaskID;
			}
			m_pendingRequestedSessionId.reset();
		}
		else
		{
			if ((error == eCLE_Success) && (persistentId.IsValid()))
			{
				if (m_bInfoPopUpOpen)
				{
					const int numServers = m_allServers[m_displayType].size();
					if (m_currentSelectedServerValid && (m_currentSelectedServerIndex >= 0) && (m_currentSelectedServerIndex < numServers))
					{
						CUIServerList::SServerInfo &serverInfo = m_allServers[m_displayType][m_currentSelectedServerIndex];
						if (!serverInfo.m_sessionFavouriteKeyId.IsValid())
						{
							serverInfo.m_sessionFavouriteKeyId = persistentId;

							if (CGameServerLists *pGameServerLists = g_pGame->GetGameServerLists())
							{
								CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
								if (pFlashMenu)
								{
									if (IFlashPlayer *pFlashPlayer = pFlashMenu->GetFlash())
									{
										IFlashVariableObject *pInfoPopUpFavouriteBtn = NULL;
										IFlashVariableObject *pFavDisplay = NULL;

										FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".PCButtons.FavouriteBtn"), pInfoPopUpFavouriteBtn);
										FE_FLASHVAROBJ_REG(pFlashPlayer, (FRONTEND_SUBSCREEN_PATH INFO_POPUP_FLASHPATH ".FaveDisplay"), pFavDisplay);

										const bool bShowFavourites = true;
										const bool isFavourite = pGameServerLists->InList(CGameServerLists::eGSL_Favourite, serverInfo.m_sessionFavouriteKeyId);
										pInfoPopUpFavouriteBtn->Invoke1("UpdateState", SFlashVarValue(isFavourite));
										pInfoPopUpFavouriteBtn->SetVisible(bShowFavourites);
										pFavDisplay->SetVisible(bShowFavourites && isFavourite);

										FE_FLASHOBJ_SAFERELEASE(pInfoPopUpFavouriteBtn);
										FE_FLASHOBJ_SAFERELEASE(pFavDisplay);
									}
								}
							}
						}
					}
				}
			}
		}
	}
}
#endif
