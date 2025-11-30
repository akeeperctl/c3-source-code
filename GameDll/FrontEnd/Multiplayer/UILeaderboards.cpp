/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2010.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: UI Leaderboards

-------------------------------------------------------------------------
History:
- 03/2010: Created by Ben Johnson

*************************************************************************/

#include "StdAfx.h"
#include "UILeaderboards.h"

#include <ICryLobbyUI.h>

#include "Flash/Flash.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"
#include "FrontEnd/FrontEndDefines.h"
#include "HUD/HUD.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDCVars.h"
#include "StringUtils.h"
#include "IPlayerProfiles.h"
#include "DogTagProgression.h"
#include "Network/Lobby/GameLobby.h"
#include "TypeInfo_impl.h"

#include "Network/FriendManager/GameFriendData.h"
#include "Network/FriendManager/GameFriendsMgr.h"

#ifndef _RELEASE
	#include "Utility/CryWatch.h"
	static int menu_debugLeaderboardsUI = 0;

	#define LEADERBOARD_UI_DEBUG_LOG(...) \
		if(menu_debugLeaderboardsUI) \
	{ \
		CryLogAlways((string().Format("<LeaderboardUI> " __VA_ARGS__)).c_str()); \
	}
#else
	#define LEADERBOARD_UI_DEBUG_LOG(...) (void)0
#endif

#define STATS_LEADERBOARD_ID eLB_XP


const char *g_pLeaderboardNames[] = { "XP", "Kills", "Accuracy", "WinsLB", "SkillKills" };

//------------------------------------------------------------------------
CUILeaderboards::CUILeaderboards()
{
	m_numEntries = 0;

	Reset();
	
	m_currentTask = CryLobbyInvalidTaskID;
	m_statsTask = CryLobbyInvalidTaskID;

	m_statsWorldRank = -1; // -1 uninited
	m_statsFriendsPlace = 0;
	m_statsFriendsTotal = 0;
	m_requestStatsLeaderboard = false;

#ifndef _RELEASE
	if (gEnv->pConsole)
	{
		REGISTER_CVAR(menu_debugLeaderboardsUI, 0, VF_NULL, "Debugging for UI online leaderboards");
	}
#endif
}

//------------------------------------------------------------------------
CUILeaderboards::~CUILeaderboards()
{
#ifndef _RELEASE
	if (gEnv->pConsole)
	{
		gEnv->pConsole->UnregisterVariable("menu_debugLeaderboardsUI", true);
	}
#endif
}

void CUILeaderboards::Reset()
{
	m_pFlashPlayer = NULL;

	m_currentUserId = CryUserInvalidID;
	m_highlightUserId = CryUserInvalidID;
	m_currentUserIdx = -1;

	m_startIndex = 0;
	m_localRank = 0;

	m_atLeaderboardEnd = false;
	m_friendsFilterEnabled = false;

	m_currentLeaderboardRequestType = eLRT_None;
	m_nextLeaderboardRequestType = eLRT_None;
	m_currentLeaderboardIdx = 0;
	m_requestedLeaderboardIdx = 0;

	m_resultsTotalLeaderboardRows = 0;
	m_resultsLeaderboardId = 0;

	m_leaderboardResults.clear();
	m_friendsList.clear();

	m_initLeaderboards = false;
	m_localRankedYet = false;
	m_showNotRankedWarning = false;
	m_bHasReadCurrentLeaderboard = false;
	m_bShowingShowMeButton = false;
	m_bLastMovedUp = false;
	m_bShowingProfileButton = false;
}

//------------------------------------------------------------------------
void CUILeaderboards::EnterLeaderboard( bool goingForward )
{
	if (goingForward)
	{
		Reset();
	}
	CFlashFrontEnd *flashMenu = g_pGame->GetFlashMenu();
	if (flashMenu)
		m_pFlashPlayer = flashMenu->GetFlash();

#if LEADERBOARD_PLATFORM
	for (int i=0; i<eLB_Num; ++i)
	{
		TFixedString64 LeaderboardName;
		switch (i)
		{
		case eLB_XP:
			LeaderboardName = "@ui_menu_leaderboard_title_xp";
			break;
		case eLB_Kills:
			LeaderboardName = "@ui_menu_leaderboard_title_kills";
			break;
		case eLB_Accuracy:
			LeaderboardName = "@ui_menu_leaderboard_title_accuracy";
			break;
		case eLB_Wins:
			LeaderboardName = "@ui_menu_leaderboard_title_wins";
			break;
		case eLB_SkillKills:
			LeaderboardName = "@ui_menu_leaderboard_title_skillkills";
			break;
		default:
			break;
		};

		if (!LeaderboardName.empty() && m_pFlashPlayer != NULL)
		{
			m_pFlashPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("TabBar.AddNewTab"), LeaderboardName.c_str());
		}
	}
#endif

#if LEADERBOARD_PLATFORM
	SendLeaderboardChangedToFlash(m_pFlashPlayer, m_currentLeaderboardIdx);
#endif

	if (gEnv->pNetwork->GetLobby()->GetLobbyService())
	{
		m_currentUserId = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetUserID(g_pGame->GetExclusiveControllerDeviceIndex());
	}

	if (!goingForward)
	{
		const char *pLeaderboardName = g_pLeaderboardNames[m_currentLeaderboardIdx];
		if (m_friendsFilterEnabled)
		{
			GetFriendsLeaderboard(pLeaderboardName, &m_currentTask);
		} 
		else
		{
			int startRank = m_leaderboardResults[m_startIndex].resultsRow.rank;
	
			m_currentLeaderboardRequestType = eLRT_RangeUp;
			m_requestedLeaderboardIdx = m_currentLeaderboardIdx;
			ICrysis3Lobby *pC3Lobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby();
			ICrysis3Stats *pC3Stats = pC3Lobby->GetCrysis3Stats();
	
			
			ECryLobbyError error = pC3Stats->ReadLeaderBoardByRankForRange(pLeaderboardName, startRank, kNumLeaderboardRequestResults, &m_currentTask, ReadLeaderboardCallback, this);
			if (error != eCLE_Success)
			{
				CGameLobby::ShowErrorDialog(error, "LeaderboardError", NULL, NULL);
				GameWarning("Leaderboard read failed error:%d", (int)error);
				m_currentLeaderboardRequestType = eLRT_None;
			}

			bool atTop = IsAtTop();
			UpdateShowButtons(atTop);

			UpdateStatusFlash();
		}
	}
	else
	{
		AddToggleFriendsButton();
		RemoveShowMeButton();
		m_initLeaderboards = true;
	}
}

//------------------------------------------------------------------------
void CUILeaderboards::LeaveLeaderboard()
{
}

//------------------------------------------------------------------------
void CUILeaderboards::RetrieveFriendsList()
{
	ICryFriends* pCryFriends = gEnv->pNetwork->GetLobby()->GetFriends();
	uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();

	if(pCryFriends)
	{
		ECryLobbyError error = pCryFriends->FriendsGetFriendsList(userIndex, 0, kMaxFriendResults, NULL, RetrieveFriendsListCallback, NULL);

		if (error != eCLE_Success)
		{
			GameWarning("RetrieveFriendsList failed error:%d", (int)error);
		}
	}
}


//static---------------------------------------
void CUILeaderboards::RetrieveFriendsListCallback(CryLobbyTaskID taskID, ECryLobbyError error, SFriendInfo* pFriendInfo, uint32 numFriends, void* pArg)
{
	CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();
	CMPMenuHub *pMPMenuHub = pFlashFrontEnd ? pFlashFrontEnd->GetMPMenu() : NULL;
	CUILeaderboards *pUILeaderboards = pMPMenuHub ? pMPMenuHub->GetLeaderboardUI() : NULL;
	if (pUILeaderboards)
	{
		LEADERBOARD_UI_DEBUG_LOG("RetrieveFriendsListCallback: task returned: %d error: %d", (int)taskID, (int)error);
		LEADERBOARD_UI_DEBUG_LOG("%d friends returned", numFriends);
		
		if (error == eCLE_Success)
		{
			pUILeaderboards->m_friendsList.clear();

			for (uint32 i = 0; i < numFriends; i++)
			{
				pUILeaderboards->m_friendsList.push_back(pFriendInfo[i]);
			}
		}
	}
}

//------------------------------------------------------------------------
void CUILeaderboards::RequestStatsLeaderboard()
{
	if (m_statsWorldRank<0 && m_requestStatsLeaderboard==false && (m_statsTask == CryLobbyInvalidTaskID))	// Haven't got stats already
	{
		m_requestStatsLeaderboard = true;

		// Get UserId if not already
		if (m_currentUserId==CryUserInvalidID && gEnv->pNetwork->GetLobby()->GetLobbyService())
		{
			m_currentUserId = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetUserID(g_pGame->GetExclusiveControllerDeviceIndex());
		}

		// Get friends if not already
		if (m_friendsList.size() <= 0)
		{
			RetrieveFriendsList();
		}
	}
}

//------------------------------------------------------------------------
ECryLobbyError CUILeaderboards::GetFriendsLeaderboard( const char *pLeaderboard, CryLobbyTaskID* outTaskId )
{
	ICrysis3Lobby *pC3Lobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby();
	ICrysis3Stats *pC3Stats = pC3Lobby->GetCrysis3Stats();
	
	size_t numFriends = m_friendsList.size();
	CryUserID userIds[kMaxFriendResults+1]; // Plus yourself

	size_t i = 0;
	for (i = 0; i < numFriends; i++)
	{
		userIds[i] = m_friendsList[i].userID;
	}

	if (m_currentUserId.IsValid())
	{
		userIds[i++] = m_currentUserId;
	}

	ECryLobbyError error = pC3Stats->ReadLeaderBoardByUserID(pLeaderboard, userIds, i, outTaskId, ReadLeaderboardCallback, this);
	return error;
}

//------------------------------------------------------------------------
void CUILeaderboards::GetLocalUserLeaderboard()
{
	if (m_currentTask != CryLobbyInvalidTaskID)
	{
		SetNextLeaderboardRequestType(eLRT_LocalUser);
		return;
	}

#if LEADERBOARD_PLATFORM
	ECryLobbyError error = eCLE_Success;
	m_currentLeaderboardRequestType = eLRT_LocalUser;
	m_requestedLeaderboardIdx = m_currentLeaderboardIdx;

	ICrysis3Lobby *pC3Lobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby();
	ICrysis3Stats *pC3Stats = pC3Lobby->GetCrysis3Stats();

	const char *pLeaderboardName = g_pLeaderboardNames[m_currentLeaderboardIdx];
	if (m_friendsFilterEnabled)
	{
		m_currentLeaderboardRequestType = eLRT_Users;
		GetFriendsLeaderboard(pLeaderboardName, &m_currentTask);
	}
	else
	{
		error = pC3Stats->ReadLeaderBoardByRankForUser(pLeaderboardName, g_pGame->GetExclusiveControllerDeviceIndex(), kNumLeaderboardRequestResults, &m_currentTask, ReadLeaderboardCallback, this);
	}

	if (error != eCLE_Success)
	{
		CGameLobby::ShowErrorDialog(error, "LeaderboardError", NULL, NULL);
		GameWarning("Leaderboard read failed error:%d", (int)error);

		m_currentLeaderboardRequestType = eLRT_None;
	}

	UpdateStatusFlash();
#endif
}

//------------------------------------------------------------------------
void CUILeaderboards::ToggleFriendsFilter()
{
	m_friendsFilterEnabled = !m_friendsFilterEnabled;

	m_leaderboardResults.clear();
	
	m_pFlashPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("ToggleFriendsLeaderboard"), SFlashVarValue(m_friendsFilterEnabled));
	m_pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("SelectLocalPlayer"));

	AddToggleFriendsButton();

	GetLocalUserLeaderboard();
}

void CUILeaderboards::SetNextLeaderboardRequestType(ELeaderboardRequestType type)
{
	LEADERBOARD_UI_DEBUG_LOG("SetNextLeaderboardRequestType from:%d to:%d current:%d", m_nextLeaderboardRequestType, type, m_currentLeaderboardRequestType);

	m_nextLeaderboardRequestType = type;
}

//------------------------------------------------------------------------
CryUserID CUILeaderboards::GetUserIdFromLeaderboardIndex(int index)
{
	CryUserID result = CryUserInvalidID;

	if (index >= 0 && index < (int)m_leaderboardResults.size())
	{
		result = m_leaderboardResults[index].resultsRow.userID;
	}
	else
	{
		CryLog("CUILeaderboards::GetUserIdFromLeaderboardIndex invalid index:%d results size:%d", index, m_leaderboardResults.size());
	}

	return result;
}

//------------------------------------------------------------------------
const char * CUILeaderboards::GetUserNameFromLeaderboardIndex(int index) const
{
	const char * result = "";

	if (index >= 0 && index < (int)m_leaderboardResults.size())
	{
		result = m_leaderboardResults[index].resultsRow.name;
	}
	else
	{
		CryLog("CUILeaderboards::GetUserNameFromLeaderboardIndex invalid index:%d results size:%d", index, m_leaderboardResults.size());
	}

	return result;
}

#if FE_POPUPMENU_ENABLED
//------------------------------------------------------------------------
void CUILeaderboards::CreatePCPopup(int index)
{
	CryUserID localUserId = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetUserID(g_pGame->GetExclusiveControllerDeviceIndex());
	CryUserID playerId = GetUserIdFromLeaderboardIndex(index);
	const bool isLocal = playerId.IsValid() && (playerId == localUserId);

	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (pFlashMenu)
	{
		CFrontEndPopUpMenu *pPopUpMenu = pFlashMenu->GetPopUpMenu();
		if (pPopUpMenu)
		{
			pPopUpMenu->ClearEntries();
			if (!isLocal)
			{
				CryFixedStringT<16> param;
				param.Format("%d", index);
				pPopUpMenu->AddEntry("@menu_popm_player_profile", "mp_leaderboard_gamercard", param.c_str());
			}
		}
	}
}

//------------------------------------------------------------------------
void CUILeaderboards::ShowPCPopup()
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (pFlashMenu)
	{
		CFrontEndPopUpMenu *pPopUpMenu = pFlashMenu->GetPopUpMenu();
		if (pPopUpMenu && pPopUpMenu->HasEntries())
		{
			pPopUpMenu->OpenPopUpMenu();
		}
	}
}
#endif

//------------------------------------------------------------------------
void CUILeaderboards::GetDogtagInfo(int index, CDogtag::STagInfo &dogtagInfo)
{
#if LEADERBOARD_PLATFORM
	if (index >= 0 && index < (int)m_leaderboardResults.size())
	{
		SLeaderboardResultsRow &rowResult = m_leaderboardResults[index];

		int dogTagColumn = -1;

		switch(m_resultsLeaderboardId)
		{
		case eLB_XP:
			dogTagColumn = eXPCL_Dogtag;
			break;
		case eLB_Kills:
			dogTagColumn = eKCL_Dogtag;
			break;
		case eLB_Accuracy:
			dogTagColumn = eACL_Dogtag;
			break;
		case eLB_Wins:
			dogTagColumn = eWCL_Dogtag;
			break;
		case eLB_SkillKills:
			dogTagColumn = eSKCL_Dogtag;
			break;
		default:
			CryLog("Unknown leaderboard id, unable to get dogtag data");
			break;
		};

		int numCols = rowResult.resultsRow.data.numColumns;
		for (int i=0; i < numCols; ++i)
		{
			if (rowResult.userColumns[i].columnID == dogTagColumn)
			{
				int64 dogtagData = 0;
				SCryLobbyUserData* userData = &rowResult.userColumns[i].data;

				if (userData && (userData->m_type == eCLUDT_Int64))
				{
					dogtagData = userData->m_int64;

					dogtagInfo = CDogTagProgression::GetDogtagInfoFromInt64(userData->m_int64);

					if (m_currentUserId.IsValid())
					{
						if (m_currentUserId == rowResult.resultsRow.userID)
						{
							dogtagInfo.m_localPlayer = true;
						}
					}

					cry_strncpy(dogtagInfo.m_ownerName, rowResult.resultsRow.name, sizeof(dogtagInfo.m_ownerName));
					cry_strncpy(dogtagInfo.m_clanName, "", sizeof(dogtagInfo.m_clanName));
				}
				else
				{
					CryLog("Dogtag data incorrect type. is type %d", userData?userData->m_type:-999);
				}

				break;
			}
		}
	}
#endif
}

//------------------------------------------------------------------------
void CUILeaderboards::ShowGamercard(int index)
{
#if defined(XENON) || defined(PS3)
		CryUserID userId = GetUserIdFromLeaderboardIndex(index);
		if (userId.IsValid())
		{
			ICryLobbyUI *pLobbyUI = gEnv->pNetwork->GetLobby()->GetLobbyUI();
			uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
			if (pLobbyUI)
			{
				ECryLobbyError error = pLobbyUI->ShowGamerCard(userIndex, userId, NULL, NULL, NULL);

				if (error != eCLE_Success)
				{
					CryLog("ShowGamerCard leaderboard : index %d error %d", index, (int)error);
				}
			}
		}
		else
		{
			CryLog("ShowGamerCard leaderboard : Invalid user Id index %d", index);
		}
#endif
}

//------------------------------------------------------------------------
void CUILeaderboards::MoveToLocalUser()
{
	if (m_friendsFilterEnabled && !m_leaderboardResults.empty())
	{
		if (m_currentUserIdx >= 0)
		{
			m_startIndex = MAX(m_currentUserIdx - (m_numEntries/2), 0);

			m_atLeaderboardEnd = (unsigned int)(m_startIndex + m_numEntries) >= m_leaderboardResults.size();

			m_pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("SelectLocalPlayer"));
			SendLeaderboardToFlash();
		}
	}
	else
	{
		m_pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("SelectLocalPlayer"));
		GetLocalUserLeaderboard();
	}
}

//------------------------------------------------------------------------
void CUILeaderboards::MoveTopLeaderboard()
{
	if (m_bShowingShowMeButton)
	{
		if (m_localRankedYet)
		{
			MoveToLocalUser();
			return;
		}
		else
		{
			RemoveShowMeButton();
			// No return. Move to top.
		}
	}

	if (m_currentTask != CryLobbyInvalidTaskID)
	{
		SetNextLeaderboardRequestType(eLRT_RangeTop);
		return;
	}

#if LEADERBOARD_PLATFORM
	bool atTop = false;
	if (m_friendsFilterEnabled)
		atTop = (m_startIndex == 0);
	else
		atTop = ((m_leaderboardResults.size() <= 0) || ((m_startIndex == 0) && m_leaderboardResults[0].resultsRow.rank <= 1));

	if ((m_leaderboardResults.size() <= 0) || (m_numEntries>0) && (atTop==false))
	{
		if (m_friendsFilterEnabled)
		{
			m_startIndex = 0;
			m_atLeaderboardEnd = (m_startIndex + m_numEntries >= (int)m_leaderboardResults.size());

			SendLeaderboardToFlash();
		}
		else
		{
			m_currentLeaderboardRequestType = eLRT_RangeTop;
			m_requestedLeaderboardIdx = m_currentLeaderboardIdx;
			ECryLobbyError error = eCLE_Success;

			ICrysis3Lobby *pC3Lobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby();
			ICrysis3Stats *pC3Stats = pC3Lobby->GetCrysis3Stats();

			const char *pLeaderboardName = g_pLeaderboardNames[m_currentLeaderboardIdx];
			error = pC3Stats->ReadLeaderBoardByRankForRange(pLeaderboardName, 1, kNumLeaderboardRequestResults, &m_currentTask, ReadLeaderboardCallback, this);
			if (error != eCLE_Success)
			{
				CGameLobby::ShowErrorDialog(error, "LeaderboardError", NULL, NULL);
				GameWarning("Leaderboard read failed error:%d", (int)error);
				m_currentLeaderboardRequestType = eLRT_None;
			}
			UpdateStatusFlash();
		}
	}
#endif
}

//------------------------------------------------------------------------
void CUILeaderboards::MoveLeaderboard(bool up)
{
	if (m_currentTask != CryLobbyInvalidTaskID)
	{
		SetNextLeaderboardRequestType(up ? eLRT_RangeUp : eLRT_RangeDown);
		return;
	}

#if LEADERBOARD_PLATFORM
	const int numResults = m_leaderboardResults.size();
	if (numResults <= 0)
		return;

	bool atTop = false;
	if (m_friendsFilterEnabled)
		atTop = (m_startIndex == 0);
	else
		atTop = ((m_startIndex == 0) && m_leaderboardResults[0].resultsRow.rank <= 1);
	
	if ((m_numEntries>0) && ((up && atTop==false) || (!up && (m_atLeaderboardEnd==false)) ))
	{
		if (m_friendsFilterEnabled)
		{
			m_startIndex = up ? MAX(m_startIndex - m_numEntries + 1, 0) : MAX(m_startIndex + m_numEntries - 1, 0); // Index at 0
			m_atLeaderboardEnd = m_startIndex + m_numEntries >= numResults;

			SendLeaderboardToFlash();
		}
		else
		{
			int newStartIndex = up ? (m_startIndex - m_numEntries + 1) : (m_startIndex + m_numEntries - 1);

			const bool bHasFirst = (m_leaderboardResults[0].resultsRow.rank <= 1);
			const bool bHasLast = (m_leaderboardResults[numResults-1].resultsRow.rank >= (uint32)m_resultsTotalLeaderboardRows);

			bool bUpdateLeaderboards = false;

			if (bHasFirst && newStartIndex<0) // Start, has results
			{
				m_startIndex = 0;
				bUpdateLeaderboards = true;
			}
			else if (bHasLast && (newStartIndex > numResults - m_numEntries) && (newStartIndex < numResults)) // End, has results
			{
				m_startIndex = newStartIndex;
				bUpdateLeaderboards = true;
			}
			else if ((newStartIndex >= 0) && (newStartIndex < numResults - m_numEntries)) // Has results
			{
				m_startIndex = newStartIndex;
				bUpdateLeaderboards = true;
			}
			else	// Need to download new results
			{
				uint32 startRank = m_leaderboardResults[m_startIndex].resultsRow.rank;
				const uint32 maximumMoveSize = (kNumLeaderboardRequestResults - 1);
				if (up)
				{
					m_highlightUserId = m_leaderboardResults[m_startIndex].resultsRow.userID;
					m_bLastMovedUp = true;

					if (startRank > maximumMoveSize)
					{
						startRank -= maximumMoveSize;
					}
					else
					{
						startRank = 1;
					}
				}
				else
				{
					newStartIndex = MAX(MIN(newStartIndex, numResults - 1), 0);

					m_highlightUserId = m_leaderboardResults[newStartIndex].resultsRow.userID;
					m_bLastMovedUp = false;

					startRank = m_leaderboardResults[newStartIndex].resultsRow.rank;
				}

				m_currentLeaderboardRequestType = up ? eLRT_RangeUp : eLRT_RangeDown;
				m_requestedLeaderboardIdx = m_currentLeaderboardIdx;
				ECryLobbyError error = eCLE_Success;
				ICrysis3Lobby *pC3Lobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby();
				ICrysis3Stats *pC3Stats = pC3Lobby->GetCrysis3Stats();

				const char *pLeaderboardName = g_pLeaderboardNames[m_currentLeaderboardIdx];
				error = pC3Stats->ReadLeaderBoardByRankForRange(pLeaderboardName, startRank, kNumLeaderboardRequestResults, &m_currentTask, ReadLeaderboardCallback, this);
				if (error != eCLE_Success)
				{
					CGameLobby::ShowErrorDialog(error, "LeaderboardError", NULL, NULL);
					GameWarning("Leaderboard read failed error:%d", (int)error);
					m_currentLeaderboardRequestType = eLRT_None;
				}

				UpdateStatusFlash();

				CRY_ASSERT(error == eCLE_Success);
			}

			if (bUpdateLeaderboards)
			{
				const int currentEndIndex = MIN(m_startIndex + m_numEntries - 1, (int)numResults-1);
				m_atLeaderboardEnd = (m_leaderboardResults[currentEndIndex].resultsRow.rank >= (uint32)m_resultsTotalLeaderboardRows);

				SendLeaderboardToFlash();
			}
		}
	}
#endif
}

//------------------------------------------------------------------------
void CUILeaderboards::GetNextLeaderboardType(bool previous)
{
#if LEADERBOARD_PLATFORM
	ICryStats* stats = gEnv->pNetwork->GetLobby()->GetStats();

	int leaderboardIdx = m_currentLeaderboardIdx;

	if (previous)
		leaderboardIdx--;
	else
		leaderboardIdx++;

	SetLeaderboardType(leaderboardIdx);
#endif
}

void CUILeaderboards::SetLeaderboardType(int leaderboardIdx)
{
#if LEADERBOARD_PLATFORM
	if (leaderboardIdx >= eLB_Num)
		leaderboardIdx = 0;
	else if (leaderboardIdx < 0)
		leaderboardIdx = eLB_Num - 1;

	if (leaderboardIdx != m_currentLeaderboardIdx)
	{
		m_leaderboardResults.clear();
		m_localRankedYet = false;
		m_localRank = 0;
		m_bHasReadCurrentLeaderboard = false;

		m_currentLeaderboardIdx = leaderboardIdx;
		SendLeaderboardChangedToFlash(m_pFlashPlayer, m_currentLeaderboardIdx);

		GetLocalUserLeaderboard();



		RemoveShowMeAndTopButtons();
	}
#endif
}

//------------------------------------------------------------------------
void CUILeaderboards::UpdateStatusFlash()
{
	if (!m_pFlashPlayer)
		return;

	const char* status = NULL;
	bool busy = false;

	if (m_currentTask!=CryLobbyInvalidTaskID)
	{
		status = "@ui_menu_leaderboard_status_gathering_data";
		busy = true;
	}
	else if (m_leaderboardResults.size() <= 0)
	{
		status = "@ui_menu_leaderboard_status_done_no_results";
	}
	else
	{
		int totalNum = m_friendsFilterEnabled ? m_leaderboardResults.size() : m_resultsTotalLeaderboardRows;

		CryFixedStringT<32> totalRowsStr;
		totalRowsStr.Format("%d", totalNum);

		if (m_localRankedYet==false)
		{
			status = CHUDUtils::LocalizeString("@ui_menu_leaderboard_total_no_player", totalRowsStr.c_str());
		}
		else
		{
			CRY_ASSERT_MESSAGE(m_localRank!=0, "Local rank should be set, we don't want to display 0.");

			CryFixedStringT<32> localRankStr;
			localRankStr.Format("%d", m_localRank);

			status = CHUDUtils::LocalizeString("@ui_menu_leaderboard_total", totalRowsStr.c_str(), localRankStr.c_str());
		}
	}

	SFlashVarValue args[2] = { busy, status };

	m_pFlashPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("UpdateStatus"), args, 2 );
}

//------------------------------------------------------------------------
void CUILeaderboards::SendLeaderboardToFlash()
{
	if (!m_pFlashPlayer)
		return;

	CRY_ASSERT(m_pFlashPlayer);

	int totalNum = m_friendsFilterEnabled ? m_leaderboardResults.size() : m_resultsTotalLeaderboardRows;
#if LEADERBOARD_PLATFORM
	int size = m_leaderboardResults.size();
	if (size > 0)
	{
		m_flashPushArray.clear();

		int num = m_startIndex + m_numEntries;

		for (int i = m_startIndex; ((i < num) && (i < size)); i++)
		{
			SLeaderboardResultsRow &row = m_leaderboardResults[i];

			SLeaderboardEntry entry;
			entry.m_name = row.resultsRow.name;
			entry.m_rank = (row.resultsRow.rank)? row.resultsRow.rank : 1;
			entry.m_score = GetScoreString(m_resultsLeaderboardId, row.resultsRow.data.score.score);
			entry.m_index = i;

			CDogtag::STagInfo dogtagInfo;
			GetDogtagInfo(i, dogtagInfo);
			entry.m_iconRank = (dogtagInfo.m_rank)? dogtagInfo.m_rank: 1;
			entry.m_reincarnations = dogtagInfo.m_reincarnations;

			if (m_currentUserId.IsValid())
			{
				entry.m_isLocal = (m_currentUserId == row.resultsRow.userID);
			}
			else 
			{
				entry.m_isLocal = false;
			}

			const int colNum = min((row.resultsRow.data.numColumns - 1), SLeaderboardEntry::k_maxColumns);
			for (int j=0; j<colNum; ++j)
			{
				entry.m_column[j] = GetScoreString(m_resultsLeaderboardId, j, row.userColumns[j].data);
			}

			m_flashPushArray.push_back(entry);
		}

		int pushSize = m_flashPushArray.size();
		if(pushSize)
		{
			IFlashVariableObject *pPushArray = NULL;
			FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("m_allValues"), pPushArray);

			pPushArray->ClearElements();

			size = m_flashPushArray.size();
			for (int playerIdx(0); (playerIdx<size); ++playerIdx)
			{
				IFlashVariableObject *pNewObject = NULL;
				if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
				{
					pNewObject->SetMember("m_name", m_flashPushArray[playerIdx].m_name);
					pNewObject->SetMember("m_rank", m_flashPushArray[playerIdx].m_rank);
					pNewObject->SetMember("m_iconRank", m_flashPushArray[playerIdx].m_iconRank);
					pNewObject->SetMember("m_reincarnations", m_flashPushArray[playerIdx].m_reincarnations);
					pNewObject->SetMember("m_leaderboardIndex", m_flashPushArray[playerIdx].m_index);
					pNewObject->SetMember("m_isLocal", m_flashPushArray[playerIdx].m_isLocal);
					pNewObject->SetMember("m_score", m_flashPushArray[playerIdx].m_score.c_str());
					pNewObject->SetMember("m_column0", m_flashPushArray[playerIdx].m_column[0].c_str());
					pNewObject->SetMember("m_column1", m_flashPushArray[playerIdx].m_column[1].c_str());
					pNewObject->SetMember("m_column2", m_flashPushArray[playerIdx].m_column[2].c_str());
					pNewObject->SetMember("m_column3", m_flashPushArray[playerIdx].m_column[3].c_str());
					pPushArray->PushBack(pNewObject);

					FE_FLASHOBJ_SAFERELEASE(pNewObject);
				}
			}
			FE_FLASHOBJ_SAFERELEASE(pPushArray);
		}

		bool atTop = IsAtTop();
		UpdateShowButtons(atTop);
	}
#endif
	// Set total rows
	IFlashVariableObject *pSubScreen = NULL;
	CRY_ASSERT(m_pFlashPlayer);
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, pSubScreen);
	pSubScreen->SetMember("m_totalRows", totalNum);
	FE_FLASHOBJ_SAFERELEASE(pSubScreen);
	
	CRY_ASSERT(m_pFlashPlayer);
	m_pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("UpdateLeaderboard"));
}

//------------------------------------------------------------------------
const char * CUILeaderboards::GetScoreString(const CryStatsLeaderBoardID leaderboardId, const SCryLobbyUserData &score)
{
	static TFixedString16 result;
	result.clear();

#if LEADERBOARD_PLATFORM
	if (score.m_type == eCLUDT_Int64)
	{
		result.Format("%lld", score.m_int64);
	}
	else if (score.m_type == eCLUDT_Float32)
	{
		result.Format("%.2f %%", score.m_f32 * 100.f);
	}
#endif	// LEADERBOARD_PLATFORM

	return result.c_str();
}

//------------------------------------------------------------------------
const char * CUILeaderboards::GetScoreString(const CryStatsLeaderBoardID leaderboardId, const int column, const SCryLobbyUserData &score)
{
	static TFixedString16 result;
	result.clear();

#if LEADERBOARD_PLATFORM
	
	if(leaderboardId == eLB_XP)
	{
		if(column == eXPCL_TimePlayed)
		{
			result.Format("%s", GetTimeString((int)score.m_int64, true, false));
			return result.c_str();
		}
	}
	else if (score.m_type == eCLUDT_Float32)
	{
		result.Format("%.2f", score.m_f32);
		return result.c_str();
	}

#endif

	result.Format("%lld", score.m_int64);
	return result.c_str();	
}

#if LEADERBOARD_PLATFORM
//------------------------------------------------------------------------
void CUILeaderboards::SendLeaderboardChangedToFlash(IFlashPlayer *pFlashPlayer, int leaderboardIndex)
{
	TFixedString64 ScoreName, Column0Name, Column1Name, Column2Name, Column3Name;
	TFixedString8	NumColumns = "0";

	switch (leaderboardIndex)
	{
	case eLB_XP:
		ScoreName = "@ui_menu_leaderboard_heading_xp";
		NumColumns = "2";

		Column0Name = "@ui_menu_leaderboard_heading_timeplayed";
		Column1Name = "@ui_menu_leaderboard_heading_gamesplayed";
		break;
	case eLB_Kills:
		ScoreName = "@ui_menu_leaderboard_heading_kills";
		NumColumns = "4";

		Column0Name = "@ui_menu_leaderboard_heading_deaths";
		Column1Name = "@ui_menu_leaderboard_heading_assists";
		Column2Name = "@ui_menu_leaderboard_heading_kdratio";
		Column3Name = "@ui_menu_leaderboard_heading_killstreak";
		break;
	case eLB_Accuracy:
		ScoreName = "@ui_menu_leaderboard_heading_accuracy";
		NumColumns = "4";

		Column0Name = "@ui_menu_leaderboard_heading_shotsfired";
		Column1Name = "@ui_menu_leaderboard_heading_shotshit";
		Column2Name = "@ui_menu_leaderboard_heading_shotsmissed";
		Column3Name = "@ui_menu_leaderboard_heading_headshots";
		break;
	case eLB_Wins:
		ScoreName = "@ui_menu_leaderboard_heading_wins";
		NumColumns = "4";

		Column0Name = "@ui_menu_leaderboard_heading_losses";
		Column1Name = "@ui_menu_leaderboard_heading_topscore";
		Column2Name = "@ui_menu_leaderboard_heading_wlratio";
		Column3Name = "@ui_menu_leaderboard_heading_winstreak";

		break;
	case eLB_SkillKills:
		ScoreName = "@ui_menu_leaderboard_heading_skillkills";
		NumColumns = "3";

		Column0Name = "@ui_menu_leaderboard_heading_kills";
		Column1Name = "@ui_menu_leaderboard_heading_dogtags";
		Column2Name = "@ui_menu_leaderboard_heading_skkratio";
		break;
	default:
		break;
	};

	SFlashVarValue pArgs[] = { leaderboardIndex, NumColumns.c_str(), ScoreName.c_str(), Column0Name.c_str(), Column1Name.c_str(), Column2Name.c_str(), Column3Name.c_str() };
	pFlashPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("SwitchLeaderboard"), pArgs, ARRAY_COUNT(pArgs));
	pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("SelectLocalPlayer"));
}
#endif

//static------------------------------------------------------------------------
bool CUILeaderboards::CompareRanks(const SLeaderboardResultsRow &elem1, const SLeaderboardResultsRow &elem2)
{
	return (elem1.resultsRow.rank < elem2.resultsRow.rank);
}

//------------------------------------------------------------------------
void CUILeaderboards::ProcessLeaderboardRead(SCryStatsLeaderBoardReadResult* pResult, ELeaderboardRequestType requestType)
{
#if LEADERBOARD_PLATFORM
	if (!m_pFlashPlayer)
		return;

	m_currentUserIdx = -1;

	if (pResult)
	{
		LEADERBOARD_UI_DEBUG_LOG("ProcessLeaderboardRead %d rows, total board rows %d, id %d", pResult->numRows, pResult->totalNumBoardRows, pResult->id);

		bool bFoundLocalUser = false;

		m_resultsTotalLeaderboardRows = pResult->totalNumBoardRows;
		m_resultsLeaderboardId = m_currentLeaderboardIdx;
		m_leaderboardResults.clear();

		int highlightIndex = -1;

		for (uint32 i = 0; i < pResult->numRows; i++)
		{
			if (pResult->pRows[i].rank <= 0)
				continue;

			SLeaderboardResultsRow resultsRow;
			resultsRow.resultsRow = pResult->pRows[i];
			CRY_ASSERT(resultsRow.resultsRow.data.numColumns <= kMaxLeaderboardColumns);
			resultsRow.resultsRow.data.numColumns = MIN(kMaxLeaderboardColumns, resultsRow.resultsRow.data.numColumns);

#if !defined(_RELEASE)
			if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_namesAsWs)
			{
				cry_strncpy(resultsRow.resultsRow.name, HUD_CVARS_NAMES_AS_WS, CRYLOBBY_USER_NAME_LENGTH);
			}
#endif

			for(uint32 j=0; j<resultsRow.resultsRow.data.numColumns ; ++j)
			{
				resultsRow.userColumns[j] = resultsRow.resultsRow.data.pColumns[j];
			}
			resultsRow.resultsRow.data.pColumns = NULL;
			m_leaderboardResults.push_back(resultsRow);

			if (m_currentUserId.IsValid())
			{
				if (pResult->pRows[i].userID == m_currentUserId)
				{
					m_localRank = pResult->pRows[i].rank;
					bFoundLocalUser = true;
				}
			}

#ifndef _RELEASE
			LEADERBOARD_UI_DEBUG_LOG("Rank %d Name %s score %llu", pResult->pRows[i].rank, pResult->pRows[i].name, pResult->pRows[i].data.score.score.m_int64);
			if(pResult->pRows[i].data.numColumns > 0)
			{
				for(uint32 j = 0; j < pResult->pRows[i].data.numColumns; j++)
				{
					LEADERBOARD_UI_DEBUG_LOG("\tColumn Data %d - %llu", pResult->pRows[i].data.pColumns[j].columnID, pResult->pRows[i].data.pColumns[j].data.m_int64);
				}
			}
#endif
		}

		std::sort(m_leaderboardResults.begin(), m_leaderboardResults.end(), CompareRanks);

		const uint32 numRows = m_leaderboardResults.size();
		for (uint32 i = 0; i < numRows; i++)
		{
			if (bFoundLocalUser && m_currentUserId.IsValid() && (m_leaderboardResults[i].resultsRow.userID == m_currentUserId))
			{
				m_currentUserIdx = i;
			}
			else if (m_highlightUserId.IsValid() && (m_leaderboardResults[i].resultsRow.userID == m_highlightUserId))
			{
				m_highlightUserId = CryUserInvalidID;
				highlightIndex = i;
			}
		}

		m_bHasReadCurrentLeaderboard = true;

		m_startIndex = 0;
		if (m_friendsFilterEnabled)
		{
			if (bFoundLocalUser)
			{
				m_localRankedYet = true;
				m_startIndex = MAX(m_currentUserIdx - (m_numEntries/2), 0);
			}
			else
			{
				m_localRankedYet = false;
			}

			m_atLeaderboardEnd = (m_startIndex + m_numEntries >= (int)numRows);
		}
		else
		{
			if (bFoundLocalUser && (requestType == eLRT_LocalUser))
			{
				m_startIndex = MAX(m_currentUserIdx - (m_numEntries/2), 0);
			}
			else if (highlightIndex != -1)
			{
				if (m_bLastMovedUp)
				{
					m_startIndex = MAX((highlightIndex - m_numEntries + 1), 0);
				}
				else
				{
					m_startIndex = highlightIndex;
				}
			}

			if (numRows > 0)
			{
				const int currentEndIndex = MIN(m_startIndex + m_numEntries - 1, (int)numRows-1);
				m_atLeaderboardEnd = (m_leaderboardResults[currentEndIndex].resultsRow.rank >= (uint32)m_resultsTotalLeaderboardRows);
			}
			else
			{
				m_atLeaderboardEnd = true;
			}
		}

		if ((requestType == eLRT_Users) && (numRows > 0) && (m_resultsLeaderboardId == STATS_LEADERBOARD_ID))
		{
			// Update Stats
			GetStatsFromResults(m_leaderboardResults);
		}

		SendLeaderboardToFlash();

		if (requestType == eLRT_LocalUser)
		{
			if (numRows > 0)
			{
				if (m_currentUserIdx >= 0)
				{
					m_localRankedYet = true;
				}
			}
			else
			{
				m_localRankedYet = false;

				if (m_showNotRankedWarning==false)
				{
					CWarningsManager *pWarnings = g_pGame->GetWarnings();
					if (pWarnings)
					{
						pWarnings->AddWarning("LeaderboardNotRanked", NULL);
					}
					m_showNotRankedWarning = true;	// Only show dialog once.
				}

				if (m_nextLeaderboardRequestType==eLRT_None)	// Waiting to do something else
				{
					LEADERBOARD_UI_DEBUG_LOG("Local user not found, request top of leaderboard");
					MoveTopLeaderboard();	// Just display the top10
				}
			}
		}
	}
#endif
}

//------------------------------------------------------------------------
void CUILeaderboards::GetLocalRank(SCryStatsLeaderBoardReadResult* pResult)
{
	if (pResult)
	{
		LEADERBOARD_UI_DEBUG_LOG("GetLocalRank %d rows, total board rows %d, id %d", pResult->numRows, pResult->totalNumBoardRows, pResult->id);

		if (m_currentUserId.IsValid())
		{
			for (uint32 i = 0; i < pResult->numRows; i++)
			{
				if (pResult->pRows[i].userID == m_currentUserId)
				{
					m_localRank = pResult->pRows[i].rank;
					m_localRankedYet = true;
					LEADERBOARD_UI_DEBUG_LOG("  local user is ranked %d", m_localRank);
				}
			}
		}
	}
}


//------------------------------------------------------------------------
void CUILeaderboards::GetLeaderboardStats(SCryStatsLeaderBoardReadResult* pResult) PREFAST_SUPPRESS_WARNING(6262)
{
	if (pResult)
	{
		LEADERBOARD_UI_DEBUG_LOG("GetLeaderboardStats %d rows, total board rows %d, id %d", pResult->numRows, pResult->totalNumBoardRows, pResult->id);

		m_statsWorldRank = 0; // Has got stats, may be unranked
		m_statsFriendsPlace = 0;
		m_statsFriendsTotal = 0;

		if (m_currentUserId.IsValid())
		{
			// Store leaderboard results
			m_statsReadResults.clear();
			for (uint32 i = 0; i < pResult->numRows; i++)
			{
				if (pResult->pRows[i].rank <= 0)
					continue;

				SLeaderboardResultsRow resultsRow;
				resultsRow.resultsRow = pResult->pRows[i];
				CRY_ASSERT(resultsRow.resultsRow.data.numColumns <= kMaxLeaderboardColumns);
				resultsRow.resultsRow.data.numColumns = MIN(kMaxLeaderboardColumns, resultsRow.resultsRow.data.numColumns);

				for(uint32 j=0; j<resultsRow.resultsRow.data.numColumns ; ++j)
				{
					resultsRow.userColumns[j] = resultsRow.resultsRow.data.pColumns[j];
				}
				resultsRow.resultsRow.data.pColumns = NULL;
				m_statsReadResults.push_back(resultsRow);
			}

			// Sort results
			std::sort(m_statsReadResults.begin(), m_statsReadResults.end(), CompareRanks);

			// Find local users place
			GetStatsFromResults(m_statsReadResults);
		}
	}
}

//------------------------------------------------------------------------
void CUILeaderboards::GetStatsFromResults(TLeaderboardResultsArray &pResultsArray)
{
#if LEADERBOARD_PLATFORM
	m_statsWorldRank = 0;
	
	//this should always use XP leaderboard, but seems there is no way to check.
	//score is the xp in this leaderboard

	CGameFriendsMgr* pGameFriendsMgr = g_pGame->GetGameFriendsMgr();
		
	uint32 leaderboardSize = pResultsArray.size();
	for( uint32 i = 0; i < leaderboardSize; i++ )
	{
		if( pResultsArray[i].resultsRow.userID == m_currentUserId )
		{
			m_statsWorldRank = pResultsArray[i].resultsRow.rank;
			m_statsFriendsPlace = i + 1;
		}
		else
		{
			//not us so a friend, fill in friend data
			if( pGameFriendsMgr )
			{
				SGameFriendData* pFriend = pGameFriendsMgr->GetFriendByCryUserId( pResultsArray[i].resultsRow.userID );

				if (pFriend)
				{
					SLeaderboardResultsRow& friendRow = pResultsArray[i];

					if( friendRow.resultsRow.data.score.score.m_type == eCLUDT_Int64 )
					{
						pFriend->m_xp = (uint32)friendRow.resultsRow.data.score.score.m_int64;
					}

					uint32 numCols = friendRow.resultsRow.data.numColumns;
					for( uint32 j = 0; j < numCols; ++j )
					{
						//dogtag includes encoding of rank and reincarnations so we get that
						if( friendRow.userColumns[j].columnID == eXPCL_Dogtag )
						{
							int64 dogtagData = 0;
							SCryLobbyUserData* userData = & friendRow.userColumns[j].data;

							if( userData && (userData->m_type == eCLUDT_Int64) )
							{
								dogtagData = userData->m_int64;

								uint8 rank = 0;
								uint8 defaultMode = 0;
								uint8 armour = 0;
								uint8 stealth = 0;
								uint8 style = 0;
								uint8 id = 0;
								uint8 special = 0;
								uint8 reincarnations = 0;

								CDogTagProgression::GetDogtagInfoFromInt64( dogtagData
									, rank
									, defaultMode
									, armour
									, stealth
									, style
									, id
									, special
									, reincarnations );

								pFriend->m_rank = rank;
								pFriend->m_reincarnations = reincarnations;
								pFriend->m_dogtag = dogtagData;
							}
						}
					}
				}
			}
		}
	}
	m_statsFriendsTotal = (int)leaderboardSize;
#endif
}

//static---------------------------------------
void CUILeaderboards::ReadLeaderboardCallback(CryLobbyTaskID taskID, ECryLobbyError error, SCryStatsLeaderBoardReadResult* pResult, void* pArg)
{
#if LEADERBOARD_PLATFORM
	CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();
	CMPMenuHub *pMPMenuHub = pFlashFrontEnd ? pFlashFrontEnd->GetMPMenu() : NULL;
	CUILeaderboards *pUILeaderboards = pMPMenuHub ? pMPMenuHub->GetLeaderboardUI() : NULL;
	if (pUILeaderboards)
	{
		if (pUILeaderboards->m_statsTask == taskID)
		{
			// Stats task (used on operative status)
			if (error==eCLE_Success && pResult)
			{
				CRY_ASSERT_MESSAGE(STATS_LEADERBOARD_ID == pResult->id, "Leaderboard stats task returned a leaderboard that wasn't XP");

				pUILeaderboards->GetLeaderboardStats(pResult);

			}
			else
			{
				CryLog("Leaderboard failed to read stats task, error %d", error);
			}

			pUILeaderboards->m_statsTask = CryLobbyInvalidTaskID;
		}
		else if (pFlashFrontEnd->GetCurrentMenuScreen() == eFFES_leaderboards) // only process if on the right screen
		{
			if (pUILeaderboards->GetCurrentTask() == taskID)
			{
				ELeaderboardRequestType requestType = pUILeaderboards->m_currentLeaderboardRequestType;
				pUILeaderboards->m_currentLeaderboardRequestType = eLRT_None;
				pUILeaderboards->SetCurrentTask(CryLobbyInvalidTaskID);

				LEADERBOARD_UI_DEBUG_LOG("ReadLeaderboardCallback: task returned: %d error: %d", (int)taskID, (int)error);

				if (error!=eCLE_Success || !pResult)
				{
					CGameLobby::ShowErrorDialog(error, "LeaderboardError", NULL, NULL);
					GameWarning("Leaderboard read failed error:%d", (int)error);
				}
				else
				{
					if (pUILeaderboards->m_requestedLeaderboardIdx == pUILeaderboards->m_currentLeaderboardIdx)
					{
						if ((pUILeaderboards->m_nextLeaderboardRequestType == eLRT_None) ||
								((pUILeaderboards->m_nextLeaderboardRequestType == eLRT_RangeTop) && pUILeaderboards->m_friendsFilterEnabled))
						{
							pUILeaderboards->ProcessLeaderboardRead(pResult, requestType);
						}
						else
						{
							LEADERBOARD_UI_DEBUG_LOG("Has a next request, only collect local rank");

							pUILeaderboards->GetLocalRank(pResult);

							// Next request handle on next Update tick
						}
					}
				}
			}
			else
			{
				pUILeaderboards->SetCurrentTask(CryLobbyInvalidTaskID);
				pUILeaderboards->m_currentLeaderboardRequestType = eLRT_None;

				LEADERBOARD_UI_DEBUG_LOG("ReadLeaderboardCallback: invalid task returned: %d error: %d", (int)taskID, (int)error);
			}

			pUILeaderboards->UpdateStatusFlash();
		}
		else
		{
			pUILeaderboards->SetCurrentTask(CryLobbyInvalidTaskID);
			pUILeaderboards->m_currentLeaderboardRequestType = eLRT_None;

			LEADERBOARD_UI_DEBUG_LOG("ReadLeaderboardCallback: not on a valid leaderboard screen. task returned: %d error: %d", (int)taskID, (int)error);
		}
	}
#endif
}

//------------------------------------------------------------------------
void CUILeaderboards::ProcessNextLeaderboardRequest()
{
	CryLog("ProcessNextLeaderboardRequest %d", m_nextLeaderboardRequestType);

	ELeaderboardRequestType nextLeaderboardRequest = m_nextLeaderboardRequestType;
	m_nextLeaderboardRequestType = eLRT_None;
	m_currentLeaderboardRequestType = eLRT_None;

	switch (nextLeaderboardRequest)
	{
		case eLRT_LocalUser:
		case eLRT_Users:	// Deliberate fall through
			{
				GetLocalUserLeaderboard();
			}
			break;
		case eLRT_RangeTop:
			{
				// If the friends filter is active, moving to the top won't trigger a new read, make sure we have the
				// required data before doing the move to top command
				if (m_friendsFilterEnabled && (m_bHasReadCurrentLeaderboard == false))
				{
					GetLocalUserLeaderboard();
				}
				MoveTopLeaderboard();
			}
			break;
		case eLRT_RangeUp:
		case eLRT_RangeDown:	// Deliberate fall through
			{
				CRY_ASSERT_MESSAGE(0, "Shouldn't be possible to request range up/down");
			}
			break;
		default:
			{
				CRY_ASSERT_MESSAGE(0, "Unknown next leaderboard request");
			}
			break;
	};
}


//------------------------------------------------------------------------
void CUILeaderboards::Update(float dt)
{
#if LEADERBOARD_PLATFORM
	if(m_initLeaderboards)
	{
		if(m_currentTask == CryLobbyInvalidTaskID)
		{
			LEADERBOARD_UI_DEBUG_LOG("Initialising leaderboards");
			GetLocalUserLeaderboard();
			RetrieveFriendsList();
			m_initLeaderboards = false;
		}
	}
	else
	{
		if ((m_currentTask == CryLobbyInvalidTaskID) && (m_nextLeaderboardRequestType != eLRT_None))
		{
			ProcessNextLeaderboardRequest();
		}
	}

	if (m_requestStatsLeaderboard && m_statsWorldRank<0 && m_friendsList.size()>0 && (m_statsTask == CryLobbyInvalidTaskID))
	{
		GetFriendsLeaderboard(g_pLeaderboardNames[STATS_LEADERBOARD_ID], &m_statsTask);
		m_requestStatsLeaderboard = false;
	}

#ifndef _RELEASE
	if (menu_debugLeaderboardsUI>0)
	{
		bool atTop = false;
		if (m_friendsFilterEnabled)
			atTop = (m_startIndex == 0);
		else
			atTop = ((m_leaderboardResults.size() <= 0) || ((m_startIndex == 0) && m_leaderboardResults[0].resultsRow.rank <= 1));

		CryWatch("Leaderboard: %d, friends: %d, init: %s", m_currentLeaderboardIdx, (int)m_friendsFilterEnabled, m_initLeaderboards ? "TRUE" : "FALSE");

		if (m_currentTask == CryLobbyInvalidTaskID)
			CryWatch("CurrentTask: (None)");
		else
			CryWatch("CurrentTask: %d, Request Type: %d, Leaderboard: %d", (int)m_currentTask, (int)m_currentLeaderboardRequestType, m_requestedLeaderboardIdx);

		if (m_nextLeaderboardRequestType==eLRT_None)
			CryWatch("RequestedTask: (None)");
		else
			CryWatch("RequestedTask: %d", (int)m_nextLeaderboardRequestType);

		CryWatch("----------------");
		CryWatch("StartIdx: %d, NumEntries: %d", m_startIndex, m_numEntries);
		CryWatch("Results: %d, total: %d", m_leaderboardResults.size(), m_resultsTotalLeaderboardRows);
		CryWatch("At Top: %d, At End: %d", atTop, (int)m_atLeaderboardEnd);
		CryWatch("    current task: %d ", (int)m_currentTask);

		if (m_leaderboardResults.size()>0)
		{
			for (uint32 i = 0; i < m_leaderboardResults.size(); i++)
			{
				CryWatch("  %s%d : %s - %llu", (i==m_startIndex)?"*":"", m_leaderboardResults[i].resultsRow.rank, m_leaderboardResults[i].resultsRow.name, m_leaderboardResults[i].resultsRow.data.score.score.m_int64);
			}
		}
	}
#endif
#endif // LEADERBOARD_PLATFORM
}

//------------------------------------------------------------------------
void CUILeaderboards::AddToggleFriendsButton()
{
	const char* pDescription = m_friendsFilterEnabled ? "@menu_nav_caption_toggle_friends_all" : "@menu_nav_caption_toggle_friends";

	TFlashFrontEndPtr pFlashFrontEnd = g_pGame->GetFlashFrontEnd();
	if (pFlashFrontEnd)
	{
		CPadButtonsDisplay* pPadButtonsDisplay = pFlashFrontEnd->GetPadButtonDisplay();
		if (pPadButtonsDisplay)
		{
			pPadButtonsDisplay->AddTemporaryButton("confirm", pDescription);
		}
	}

#if !defined(XENON) && !defined(PS3)
	// Update PC button text
	if (m_pFlashPlayer)
	{
		IFlashVariableObject *pButton = NULL;
		FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("PCButtons.PCToggleFriendsBtn"), pButton);
		pButton->Invoke1("SetDescription", pDescription);
		FE_FLASHOBJ_SAFERELEASE(pButton);
	}
#endif
}

//------------------------------------------------------------------------
void CUILeaderboards::AddShowMeButton()
{
	TFlashFrontEndPtr pFlashFrontEnd = g_pGame->GetFlashFrontEnd();
	if (pFlashFrontEnd)
	{
		CPadButtonsDisplay* pPadButtonsDisplay = pFlashFrontEnd->GetPadButtonDisplay();
		if (pPadButtonsDisplay)
		{
			pPadButtonsDisplay->AddTemporaryButton("y", "@menu_nav_caption_show_me");
			m_bShowingShowMeButton = true;
		}
	}

#if !defined(XENON) && !defined(PS3)
	// Update PC button text
	if (m_pFlashPlayer)
	{
		IFlashVariableObject *pButton = NULL;
		FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("PCButtons.PCTopBtn"), pButton);
		pButton->SetVisible(true);
		pButton->Invoke1("SetDescription", "@menu_nav_caption_show_me");
		FE_FLASHOBJ_SAFERELEASE(pButton);
	}
#endif
}

//------------------------------------------------------------------------
void CUILeaderboards::RemoveShowMeButton()
{
	TFlashFrontEndPtr pFlashFrontEnd = g_pGame->GetFlashFrontEnd();
	if (pFlashFrontEnd)
	{
		CPadButtonsDisplay* pPadButtonsDisplay = pFlashFrontEnd->GetPadButtonDisplay();
		if (pPadButtonsDisplay)
		{
			pPadButtonsDisplay->AddTemporaryButton("y", "@menu_nav_caption_show_top");
			m_bShowingShowMeButton = false;
		}
	}

#if !defined(XENON) && !defined(PS3)
	// Update PC button text
	if (m_pFlashPlayer)
	{
		IFlashVariableObject *pButton = NULL;
		FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("PCButtons.PCTopBtn"), pButton);
		pButton->SetVisible(true);
		pButton->Invoke1("SetDescription", "@menu_nav_caption_show_top");
		FE_FLASHOBJ_SAFERELEASE(pButton);
	}
#endif
}

//------------------------------------------------------------------------
void CUILeaderboards::RemoveShowMeAndTopButtons()
{
	TFlashFrontEndPtr pFlashFrontEnd = g_pGame->GetFlashFrontEnd();
	if (pFlashFrontEnd)
	{
		CPadButtonsDisplay* pPadButtonsDisplay = pFlashFrontEnd->GetPadButtonDisplay();
		if (pPadButtonsDisplay)
		{
			pPadButtonsDisplay->AddTemporaryButton("y", "");
			m_bShowingShowMeButton = false;
		}
	}

#if !defined(XENON) && !defined(PS3)
	if (m_pFlashPlayer)
	{
		IFlashVariableObject *pButton = NULL;
		FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("PCButtons.PCTopBtn"), pButton);
		pButton->SetVisible(false);
		FE_FLASHOBJ_SAFERELEASE(pButton);
	}
#endif
}

#ifndef _RELEASE
//------------------------------------------------------------------------
void CUILeaderboards::ReadFromLeaderboards()
{
	LEADERBOARD_UI_DEBUG_LOG("ReadFromLeaderboards");

#if LEADERBOARD_PLATFORM
	ICryStats* stats = gEnv->pNetwork->GetLobby()->GetStats();
	if(stats)
	{
		for (uint32 i = 0; i < eLB_Num; i++)
		{
			uint32 leaderboardId = i;
			ECryLobbyError error = stats->StatsReadLeaderBoardByRankForUser(leaderboardId, g_pGame->GetExclusiveControllerDeviceIndex(), 10, NULL, ReadLeaderboardCallback, this);
			CRY_ASSERT(error == eCLE_Success);
		}
	}
#endif
}
#endif

//------------------------------------------------------------------------
void CUILeaderboards::ShowProfileButton()
{
	if (!m_bShowingProfileButton)
	{
		TFlashFrontEndPtr pFlashFrontEnd = g_pGame->GetFlashFrontEnd();
		if (pFlashFrontEnd)
		{
			CPadButtonsDisplay* pPadButtonsDisplay = pFlashFrontEnd->GetPadButtonDisplay();
			if (pPadButtonsDisplay)
			{
				pPadButtonsDisplay->AddTemporaryButton("x", "@menu_popm_player_profile");
			}
		}

		m_bShowingProfileButton = true;
	}
}

//------------------------------------------------------------------------
void CUILeaderboards::HideProfileButton()
{
	if (m_bShowingProfileButton)
	{
		const char* pDescription = "@menu_popm_player_profile";

		TFlashFrontEndPtr pFlashFrontEnd = g_pGame->GetFlashFrontEnd();
		if (pFlashFrontEnd)
		{
			CPadButtonsDisplay* pPadButtonsDisplay = pFlashFrontEnd->GetPadButtonDisplay();
			if (pPadButtonsDisplay)
			{
				pPadButtonsDisplay->RemoveTemporaryButton(ePBDPI_x);
			}
		}

		m_bShowingProfileButton = false;
	}
}

//------------------------------------------------------------------------
void CUILeaderboards::PlayerHighlighted( int leaderboardIdx )
{
	CryUserID userId = GetUserIdFromLeaderboardIndex(leaderboardIdx);
	CryUserID localUserId = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetUserID(g_pGame->GetExclusiveControllerDeviceIndex());
	if (userId == localUserId)
	{
		HideProfileButton();
	}
	else
	{
		ShowProfileButton();
	}
}

//------------------------------------------------------------------------
bool CUILeaderboards::IsAtTop () const
{
	bool atTop = false;
	if (m_friendsFilterEnabled)
	{
		atTop = (m_startIndex == 0);
	}
	else
	{
		atTop = ((m_leaderboardResults.empty()) || ((m_startIndex == 0) && m_leaderboardResults[0].resultsRow.rank <= 1));
	}

	return atTop;
}

//------------------------------------------------------------------------
void CUILeaderboards::UpdateShowButtons( bool atTop )
{
	bool bLocalAtTop = (m_currentUserIdx < m_numEntries);
	if (atTop && !bLocalAtTop)
	{
		AddShowMeButton();
	}
	else if (!atTop)
	{
		RemoveShowMeButton();
	}
	else
	{
		RemoveShowMeAndTopButtons();
	}
}
