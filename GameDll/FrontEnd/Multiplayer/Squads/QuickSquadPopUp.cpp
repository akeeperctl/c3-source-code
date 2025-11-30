#include "StdAfx.h"
#include "QuickSquadPopUp.h"

//--------------------------------------------------------------------------------------------------------------

#include "Network/GameNetworkDefines.h"
#include "Network/Squad/SquadManager.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndAudio.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"
#include "Flash/Flash.h"
#include "GameActions.h"

#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDUtils.h"

#include <ICryFriends.h>
#include <ICryLobbyUI.h>
#include <IFlashPlayer.h>

//--------------------------------------------------------------------------------------------------------------

#define QS_NAVIGATION_INPUT_A                 "NAVIGATION_A_ACTION"
#define QS_NAVIGATION_INPUT_X                 "NAVIGATION_X_ACTION"
#define QS_NAVIGATION_INPUT_Y                 "NAVIGATION_Y_ACTION"

#define QS_SQUADNAME													"m_squadName"
#define QS_ISSQUADLEADER											"m_bIsLocalSquadLeader"

#define QS_FSCOMMAND_SELECT_FRIEND						"selected_friend"
#define QS_FSCOMMAND_SELECT_FRIEND_GROUP			"selected_friend_group"
#define QS_FSCOMMAND_PRESS_FRIEND						  "press_friend"
#define QS_FSCOMMAND_SELECT_BUTTON						"selected_button"
#define QS_FSCOMMAND_SWITCH_TAB								"switch_tab"
#define QS_FSCOMMAND_BACK											"back"

#define QS_FSCOMMAND_VIEW_PROFILE							   "view_profile"
#define QS_FSCOMMAND_VIEW_PROFILE_RECENT				 "view_profile_recent"

#if (defined(XENON) || defined(PS3))
	#define QS_FSCOMMAND_VIEW_GAMERCARD							 "view_gamercard" 
	#define QS_FSCOMMAND_VIEW_GAMERCARD_RECENT			 "view_gamercard_recent" 
#endif
#define QS_FSCOMMAND_INVITE_TO_SQUAD						 "invite_to_squad"
#define QS_FSCOMMAND_INVITE_TO_GAME						   "invite_to_game"
#define QS_FSCOMMAND_INVITE_PARTY_TO_SQUAD			 "invite_party_to_squad"
#define QS_FSCOMMAND_JOIN_SQUAD									 "join_squad"
#define QS_FSCOMMAND_JOIN_FRIEND							   "join_friend"
#define QS_FSCOMMAND_KICK_FROM_SQUAD						 "kick_from_squad"
#define QS_FSCOMMAND_LEAVE_SQUAD                 "leave_squad"
#define QS_FSCOMMAND_RENAME_SQUAD								 "rename_squad" 

#define QS_FSCOMMAND_SQUAD_INVITE_ACCEPT					"accept_squad_invite"
#define QS_FSCOMMAND_SQUAD_INVITE_DECLINE					"decline_squad_invite"

#define QS_FSCOMMAND_SHOW_FRIEND_REQUEST_RECENT		"send_friend_request_recent"

#define QS_FSCOMMAND_TOGGLE_SQUAD_TYPE					 "toggle_squad_type"

#define QS_FSCOMMAND_PC_START_SEARCH             "pc_start_search"

#define QS_FSCOMMAND_PC_SEND_FRIEND_REQUEST_SEARCH	"pc_send_friend_request_search"
#define QS_FSCOMMAND_PC_SEND_FRIEND_REQUEST      "pc_send_friend_request"
#define QS_FSCOMMAND_PC_SEND_FRIEND_REQUEST_RECENT "pc_send_friend_request_recent"
#define QS_FSCOMMAND_PC_ACCEPT_FRIEND_REQUEST    "pc_accept_friend_request"
#define QS_FSCOMMAND_PC_DECLINE_FRIEND_REQUEST   "pc_decline_friend_request"
#define QS_FSCOMMAND_PC_ACCEPT_INVITE            "pc_accept_invite"
#define QS_FSCOMMAND_PC_DECLINE_INVITE					 "pc_decline_invite"
#define QS_FSCOMMAND_PC_REMOVE_FRIEND            "pc_remove_friend"
#define QS_FSCOMMAND_PC_BACK                     "pc_back"

#define QS_FRIENDS_TAB					0
#define QS_INVITES_TAB					1
#define QS_RECENTPLAYERS_TAB		2


#define MAX_SQUADNAME_LENGTH 31

//--------------------------------------------------------------------------------------------------------------

CQuickSquadPopUp::CQuickSquadPopUp()
	: m_pFlashPlayer(NULL)
	, m_pSearchResultsArr(NULL)
	, m_pSpinner(NULL)
	, m_pRoot(NULL)
	, m_lastNumInvites(0)
	, m_timeTillNextRequestSquadDetails(0.f)
	, m_bUpdateNextFrame(false)
	, m_bCloseNextFrame(false)
	, m_bFriendMgrEnabled(false)
	, m_bButtonSelected(false)
	, m_displayState(eQSDS_Friends)
	, m_currentSelectedFriendId(-1)
	, m_currentSelectedGroup(eQSFG_Unknown)
	, m_playgroupStatusTaskId(CryLobbyInvalidTaskID)
{
	memset(m_pFriendsArrays, 0, sizeof(m_pFriendsArrays));

	m_id = CryStringUtils::CalculateHash(GetName());
}

CQuickSquadPopUp::~CQuickSquadPopUp()
{
	CRY_ASSERT(m_pFriendsArrays[0]==NULL);
}

void CQuickSquadPopUp::PreDelete()
{
	FE_FLASHOBJ_SAFERELEASE(m_pRoot);
	FE_FLASHOBJ_SAFERELEASE(m_pSearchResultsArr);
	FE_FLASHOBJ_SAFERELEASE(m_pSpinner);

	for(int i=0; i<eQSFG_Num; ++i)
	{
		SAFE_RELEASE(m_pFriendsArrays[i]);
	}

	m_iconTabPrev.Close();
	m_iconTabNext.Close();

#if FE_POPUPMENU_ENABLED
	m_popUpMenu.Close();
#endif
}

void CQuickSquadPopUp::RequestUpdateNextFrame()
{
	m_bUpdateNextFrame=true;
}

void CQuickSquadPopUp::Init(IFlashPlayer* pFlashPlayer)
{
	assert(pFlashPlayer);
	if(pFlashPlayer)
	{
		pFlashPlayer->Advance(0.f); // Advance to make sure everything is loaded

		FE_FLASHVAROBJ_REG(pFlashPlayer,	"_root", m_pRoot);
		FE_FLASHVAROBJ_REG(pFlashPlayer,	"Root.Spinner", m_pSpinner);

		FE_FLASHVAROBJ_REG(pFlashPlayer,	"m_searchResults", m_pSearchResultsArr);

		m_pSpinner->SetVisible(false);

		IFlashVariableObject *pFriendsGroupArray = NULL;
		if (pFlashPlayer->GetVariable("m_friendsGroupList", pFriendsGroupArray))
		{
			for(int i=0; i<eQSFG_Num; ++i)
			{
				const bool bSuccess = pFriendsGroupArray->GetElement(i, m_pFriendsArrays[i]);
				CRY_ASSERT(bSuccess);
			}
			SAFE_RELEASE(pFriendsGroupArray);
		}

		m_iconTabPrev.SetAsset(pFlashPlayer, "_root.Root.TabPrev");
		m_iconTabNext.SetAsset(pFlashPlayer, "_root.Root.TabNext");
		m_iconTabPrev.SetActionButton("menu_switchtab_left", "menu");
		m_iconTabNext.SetActionButton("menu_switchtab_right", "menu");

		EControlScheme curControlScheme = g_pGame->GetFlashFrontEnd()->GetCurControlScheme();
		OnControlSchemeChanged(curControlScheme);

		pFlashPlayer->Invoke1("Root.TabBar.AddNewTab", "Friends");
		pFlashPlayer->Invoke1("Root.TabBar.AddNewTab", "Invites");
		pFlashPlayer->Invoke1("Root.TabBar.AddNewTab", "Recent Players");

		pFlashPlayer->Invoke0("Init");

#if FE_POPUPMENU_ENABLED
		m_popUpMenu.Init(pFlashPlayer);
#endif
	}
}


void CQuickSquadPopUp::InitFromXml(const IItemParamsNode* pXMLParams)
{
	m_flashPath = pXMLParams->GetAttribute("flashPath");

	CRY_ASSERT_MESSAGE(!m_flashPath.empty(), "CQuickSquadPopUp is missing flashPath param!");
}

bool CQuickSquadPopUp::AddWarningPopUp()
{
	bool bSuccessful = false;

	// We need a friends manager if we wanna open the quick squad pop-up
	CGameFriendsMgr *pGameFriendsMgr = g_pGame->GetGameFriendsMgr();
	if(pGameFriendsMgr)
	{
		CRY_ASSERT(m_pFlashPlayer==NULL);
		if (m_pFlashPlayer)
		{
			RemoveWarningPopUp();
		}

		m_pFlashPlayer = CFlash::CreateSafeFlashPlayerInstance(GetFlashPath(), IFlashPlayer::eCat_Temp_TessHeavy);
		if(m_pFlashPlayer)
		{
			g_pGame->GetWarnings()->InitPopupFlashPlayerInstance(m_pFlashPlayer);

			pGameFriendsMgr->RegisterGameFriendsEventListener(this);
			pGameFriendsMgr->RequestUpdateFriendsPlaygroupDetails();

			if (CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu())
			{
				if (CPadButtonsDisplay* pPadButtonsDisplay = pFlashFrontEnd->GetPadButtonDisplay())
				{
					CPadButtonsDisplay::SPadButtonGroup &padButtonGroup = pPadButtonsDisplay->GetPadButtonGroup(CPadButtonsDisplay::ePBG_PopUp);
					padButtonGroup.Init(m_pFlashPlayer);
				}
			}

			CSquadManager *pSquadManager = g_pGame->GetSquadManager();
			if (pSquadManager)
			{
				pSquadManager->RegisterSquadEventListener(this);
				bSuccessful = true;
			}

			CRecentPlayersMgr *pRecentPlayersMgr = g_pGame->GetRecentPlayersMgr();
			if (pRecentPlayersMgr)
			{
				pRecentPlayersMgr->RegisterRecentPlayersMgrEventListener(this);
			}

			m_pFlashPlayer->ExtendCanvasToViewport(true);

#if GFM_ENABLE_EXTRA_DEBUG
			pGameFriendsMgr->DebugDumpFriendInfo();
#endif
		}
	}

	return bSuccessful;
}

void CQuickSquadPopUp::InitWarningPopUp()
{
	Init(m_pFlashPlayer);

	m_displayState = eQSDS_Friends;
	//UpdateDisplay(); // For some reason fscommands arent being called when inited here. Update next frame to be sure the fscommand handler is working
	RequestUpdateNextFrame();

	if(CGameFriendsMgr *pGameFriendsMgr = g_pGame->GetGameFriendsMgr())
	{
		bool bOnlyIfRequired = true; // true - Update friends list if it has previously failed
#if (defined(XENON) || defined(PS3))
		bOnlyIfRequired = false;	// Refresh the friends list each time you open the pop-up for now, as console isn't receiving online state updates yet. TODO: Remove when it updates online states.
#endif

		pGameFriendsMgr->UpdateLocalUserInfo();
		pGameFriendsMgr->ScheduleFriendsListUpdate(bOnlyIfRequired);
	}

	if (CSquadManager *pSquadManager = g_pGame->GetSquadManager())
	{
		const char *pSquadName = pSquadManager->GetSquadName();
		UpdateSquadNameInFlash(pSquadName);
		UpdateSquadOpenStateInFlash();
	}
}

void CQuickSquadPopUp::RemoveWarningPopUp()
{
	if(CGameFriendsMgr *pGameFriendsMgr = g_pGame->GetGameFriendsMgr())
	{
		pGameFriendsMgr->UnregisterFriendsEventListener(this);
	}

	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	if (pSquadManager)
	{
		pSquadManager->UnregisterSquadEventListener(this);
	}
	
	CRecentPlayersMgr *pRecentPlayersMgr = g_pGame->GetRecentPlayersMgr();
	if (pRecentPlayersMgr)
	{
		pRecentPlayersMgr->UnregisterRecentPlayersMgrEventListener(this);
	}

#if IMPLEMENT_PC_BLADES
	g_pGame->GetWarnings()->RemoveWarning("FindFriends");
#endif

	if (CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu())
	{
		if (CPadButtonsDisplay* pPadButtonsDisplay = pFlashFrontEnd->GetPadButtonDisplay())
		{
			CPadButtonsDisplay::SPadButtonGroup &padButtonGroup = pPadButtonsDisplay->GetPadButtonGroup(CPadButtonsDisplay::ePBG_PopUp);
			padButtonGroup.Release();
		}
	}

	PreDelete();
	SAFE_RELEASE(m_pFlashPlayer);
}

void CQuickSquadPopUp::Update(float frameTime)
{
	if (m_displayState == eQSDS_Friends && m_timeTillNextRequestSquadDetails > 0.f)
	{
		m_timeTillNextRequestSquadDetails -= frameTime;

		if (m_timeTillNextRequestSquadDetails <= 0.f)
		{
			CGameFriendsMgr *pGameFriendsMgr = g_pGame->GetGameFriendsMgr();
			if (pGameFriendsMgr)
			{
				pGameFriendsMgr->RequestUpdateFriendsPlaygroupDetails();
			}
		}
	}

	if (m_pFlashPlayer)
	{
		m_pFlashPlayer->Advance(frameTime);

		if (m_bCloseNextFrame)
		{
			m_bCloseNextFrame = false;
			CloseMe();
		}
		else
		{
			if (m_bUpdateNextFrame)
			{
				m_bUpdateNextFrame = false;
				UpdateDisplay();
			}

			if (CPadButtonsDisplay* pPadButtonsDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
			{
				CPadButtonsDisplay::SPadButtonGroup &padButtonGroup = pPadButtonsDisplay->GetPadButtonGroup(CPadButtonsDisplay::ePBG_PopUp);
				padButtonGroup.Update(frameTime);
			}
		}
	}
}

void CQuickSquadPopUp::OnCommand(const char* command, const char* param)
{
	CryLog("CQuickSquadPopUp::OnCommand : %s - %s", command, param);

	CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();
	CFrontEndAudio *pFrontEndAudio = pFlashFrontEnd ? pFlashFrontEnd->GetAudio() : NULL;
	if(pFrontEndAudio && pFrontEndAudio->HandleCommand(command))
	{
		return;
	}
	else
	{
		CGameFriendsMgr* pGfm = g_pGame->GetGameFriendsMgr();
		const TGameFriendId friendIndex = (TGameFriendId)atoi(param);

		const bool bSquadActionSupported = gEnv->bMultiplayer;	// TODO: We need to spoof single player support by switching to MP and then do the squad operation. e.g. invites. Until we have this, lets disable the buttons.

		if (stricmp(command, QS_FSCOMMAND_SELECT_FRIEND)==0)
		{
			m_currentSelectedFriendId = friendIndex;
			m_bButtonSelected = false;

			UpdatePopUpMenu();
			UpdatePadButtonsDisplay();
		}
		else if (stricmp(command, QS_FSCOMMAND_SELECT_FRIEND_GROUP)==0)
		{
			m_currentSelectedGroup=static_cast<EQSFriendGroup>(atoi(param));
		}
		else if (stricmp(command, QS_FSCOMMAND_PRESS_FRIEND)==0)
		{
			OpenPopUpMenu();
		}
		else if (stricmp(command, QS_FSCOMMAND_SELECT_BUTTON)==0)
		{
			// Button e.g. Add friend or leave squad
			m_currentSelectedFriendId = -1;
			m_bButtonSelected = true;


			UpdatePopUpMenu();
			UpdatePadButtonsDisplay();
		}
		else if (stricmp(command, QS_FSCOMMAND_SWITCH_TAB)==0)
		{
			const int tabIndex = atoi(param);
			if (tabIndex == QS_FRIENDS_TAB)
			{
				if (m_displayState != eQSDS_Friends)
				{
					m_displayState = eQSDS_Friends;
					RequestUpdateNextFrame();
				}
			}
			else if (tabIndex == QS_INVITES_TAB)
			{
				if (m_displayState != eQSDS_Invites)
				{
					m_displayState = eQSDS_Invites;
					RequestUpdateNextFrame();
				}
			}
			else if (tabIndex == QS_RECENTPLAYERS_TAB)
			{
				if (m_displayState != eQSDS_RecentPlayers)
				{
					m_displayState = eQSDS_RecentPlayers;
					RequestUpdateNextFrame();
				}
			}
		}
		else if (stricmp(command, QS_FSCOMMAND_VIEW_PROFILE)==0)
		{
			CMPMenuHub *mpMenuHub = pFlashFrontEnd->GetMPMenu();
			if (mpMenuHub)
			{
				SGameFriendData * pFriendData = pGfm->GetFriendByInternalId(friendIndex);
				if (pFriendData)
				{
					mpMenuHub->SetFriendsPopUpProfileTriggered(true);
					CDogtag::STagInfo dogtagInfo = CDogTagProgression::GetDogtagInfoFromInt64(pFriendData->m_dogtag);
					cry_strncpy(dogtagInfo.m_ownerName, pFriendData->m_name.c_str(), sizeof(dogtagInfo.m_ownerName));
					mpMenuHub->GoToPlayerProfileScreen(pFriendData->m_userId, pFriendData->m_name, dogtagInfo);
					CloseMe();
				}
			}
		}
		else if (stricmp(command, QS_FSCOMMAND_VIEW_PROFILE_RECENT) ==0)
		{
			CMPMenuHub *mpMenuHub = pFlashFrontEnd->GetMPMenu();
			if (mpMenuHub)
			{
				CRecentPlayersMgr *pRecentPlayersMgr = g_pGame->GetRecentPlayersMgr();
				if (pRecentPlayersMgr)
				{
					const CRecentPlayersMgr::SRecentPlayerData *pRecentPlayerData = pRecentPlayersMgr->FindRecentPlayerDataFromInternalId(friendIndex);
					if (pRecentPlayerData)
					{
						mpMenuHub->SetFriendsPopUpProfileTriggered(true);
						CDogtag::STagInfo dogtagInfo;	// the player profile screen itself needs to collect the dogtag info from the stats for this player. We don't know what they are
						mpMenuHub->GoToPlayerProfileScreen(pRecentPlayerData->m_userId, pRecentPlayerData->m_name, dogtagInfo);
						CloseMe();
					}
				}
			}
		}
#if (defined(XENON) || defined(PS3))
		else if (stricmp(command, QS_FSCOMMAND_VIEW_GAMERCARD) == 0)
		{
			pGfm->ShowGamercard(friendIndex);
		}
		else if (stricmp(command, QS_FSCOMMAND_VIEW_GAMERCARD_RECENT) == 0)
		{
			CRecentPlayersMgr *pRecentPlayersMgr = g_pGame->GetRecentPlayersMgr();
			if (pRecentPlayersMgr)
			{
				const CRecentPlayersMgr::SRecentPlayerData *pRecentPlayerData = pRecentPlayersMgr->FindRecentPlayerDataFromInternalId(friendIndex);
				if (pRecentPlayerData && pRecentPlayerData->m_userId.IsValid())
				{
					ICryLobbyUI *pLobbyUI = gEnv->pNetwork->GetLobby()->GetLobbyUI();
					uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
					if (pLobbyUI)
					{
						ECryLobbyError error = pLobbyUI->ShowGamerCard(userIndex, pRecentPlayerData->m_userId, NULL, NULL, NULL);
						if (error != eCLE_Success)
						{
							CryLog("QuickSquadPopup ShowGamercard : Id:%d, Name:%s, Error:%d", friendIndex, pRecentPlayerData->m_name.c_str(), (int)error);
						}
					}
				}
				else
				{
					CryLog("QuickSquadPopup ShowGamercard : Invalid user Id %d", friendIndex);
				}
			}
		}
#endif
		else if (stricmp(command, QS_FSCOMMAND_INVITE_TO_SQUAD) == 0)
		{
			if (bSquadActionSupported)
			{
				SGameFriendData * pFriendData = pGfm->GetFriendByInternalId(friendIndex);
				if (pFriendData)
				{
					CryUserID friendUserId = pFriendData->m_userId;
		
					const int userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
					ECryLobbyError error = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby()->GetCrysis3Friends()->FriendsSendSquadInvite(userIndex, &friendUserId, 1, NULL, NULL, NULL);
					if (error == eCLE_Success)
					{
						pFriendData->AddFlags(eGFDF_hasBeenInvitedToSquad);
						pFriendData->RemoveFlags(eGFDF_hasBeenInvitedToSquadConsumed);
					}
				}
				else
				{
					CryLog("QuickSquadPopup InviteToSquad : failed to find friendData with Id=%d", friendIndex);
				}
			}
			else
			{
				CryLog("Cannot send match invite in SP yet. Unsupported.");
			}
		}
		else if (stricmp(command, QS_FSCOMMAND_INVITE_TO_GAME) == 0)
		{
			pGfm->SendMatchInvite(friendIndex);
		}
		else if (stricmp(command, QS_FSCOMMAND_INVITE_PARTY_TO_SQUAD) == 0)
		{
			pGfm->InvitePartyToSquad();
		}
		else if (stricmp(command, QS_FSCOMMAND_JOIN_SQUAD) == 0)
		{
			if (bSquadActionSupported)
			{
				CryUserID friendUserId = GetCurrentlySelectedPlayerId();
				if (friendUserId.IsValid())
				{
					g_pGame->GetSquadManager()->JoinUsersSquad(friendUserId);
					m_displayState = eQSDS_Friends;
					RequestUpdateNextFrame();
				}
			}
		}
		else if (stricmp(command, QS_FSCOMMAND_RENAME_SQUAD) == 0)
		{
			CSquadManager *pSquadManager = g_pGame->GetSquadManager();
			if (pSquadManager && pSquadManager->InCharge())
			{
#if defined(XENON) || defined(PS3)
				wstring squadRenameTitle = CHUDUtils::LocalizeStringW("@ui_warning_squad_rename_title"); 
				g_pGame->GetFlashMenu()->KeyboardStart(CFlashFrontEnd::eVKT_RenameSquad, IPlatformOS::KbdFlag_GamerTag, squadRenameTitle.c_str(), MAX_SQUADNAME_LENGTH);
#else
				const char *pCurrentName = pSquadManager->SquadNameIsDefault() ? "" : pSquadManager->GetSquadName();
				g_pGame->GetWarnings()->AddInputFieldWarning("SquadRename", this, MAX_SQUADNAME_LENGTH, pCurrentName, "a-zA-Z 0-9");
#endif
			}
		}
		else if (stricmp(command, QS_FSCOMMAND_JOIN_FRIEND)==0)
		{
			CryUserID userId = GetCurrentlySelectedPlayerId();

			if (userId.IsValid())
			{
				if (CGameLobby *pGameLobby = g_pGame->GetGameLobby())
				{
					pGameLobby->JoinServerByUser(userId, false);
					m_bCloseNextFrame = true;
				}
			}
			else
			{
				CWarningsManager *pWM = g_pGame->GetWarnings();
				if(pWM)
				{
					pWM->AddWarning("SessionNotAvailable", NULL);
				}
			}
		}
		else if (stricmp(command, QS_FSCOMMAND_KICK_FROM_SQUAD)==0)
		{
			CSquadManager *pSquadManager = g_pGame->GetSquadManager();
			if (pSquadManager && pSquadManager->InCharge())
			{
				CGameFriendsMgr* pGameFriendsMgr = g_pGame->GetGameFriendsMgr();
				SGameFriendData* pMate = (friendIndex >= 0) ? pGameFriendsMgr->GetFriendByInternalId(friendIndex) : NULL;
				if (pMate && pMate->IsSquaddie() && pMate->m_userId.IsValid())
				{
					pSquadManager->KickPlayer(pMate->m_userId);
				}
			}
		}
		else if (stricmp(command, QS_FSCOMMAND_LEAVE_SQUAD)==0)
		{
			if (CSquadManager *pSquadManager = g_pGame->GetSquadManager())
			{
				pSquadManager->RequestLeaveSquad();
			}
		}
		else if ((stricmp(command, QS_FSCOMMAND_BACK)==0) || (stricmp(command, QS_FSCOMMAND_PC_BACK)==0))
		{
			if (m_displayState==eQSDS_Searching ||m_displayState==eQSDS_SearchResults)
			{
				// When searching or showing search results, back goes back to the friends list
				m_displayState = eQSDS_Friends;
				RequestUpdateNextFrame();
			}
			else
			{
				m_bCloseNextFrame = true;	
			}
		}
		else if (stricmp(command, QS_FSCOMMAND_SQUAD_INVITE_ACCEPT)==0)
		{
			pGfm->AcceptSquadInvite(friendIndex);
		}
		else if (stricmp(command, QS_FSCOMMAND_SQUAD_INVITE_DECLINE)==0)
		{
			pGfm->DeclineSquadInvite(friendIndex);
		}
		else if (stricmp(command, QS_FSCOMMAND_SHOW_FRIEND_REQUEST_RECENT)==0)
		{
			ICryLobbyUI *pLobbyUI = gEnv->pNetwork->GetLobby()->GetLobbyUI();
			if (pLobbyUI)
			{
				CRecentPlayersMgr *pRecentPlayersMgr = g_pGame->GetRecentPlayersMgr();
				if (pRecentPlayersMgr)
				{
					const CRecentPlayersMgr::SRecentPlayerData *pRecentPlayerData = pRecentPlayersMgr->FindRecentPlayerDataFromInternalId(friendIndex);
					if (pRecentPlayerData)
					{
						uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
						pLobbyUI->ShowFriendRequest(userIndex, pRecentPlayerData->m_userId, NULL, NULL, NULL);
					}
				}
			}
		}
		else if (stricmp(command, QS_FSCOMMAND_TOGGLE_SQUAD_TYPE) ==0)
		{
			CSquadManager *pSM = g_pGame->GetSquadManager();
			if (pSM)
			{
				CSquadManager::ESquadOpenState currentSquadOpenState = pSM->GetSquadOpenState();
				CSquadManager::ESquadOpenState newSquadOpenState = (CSquadManager::ESquadOpenState)((currentSquadOpenState + 1) % CSquadManager::eSOS_Last);
				pSM->SetSquadOpenState(newSquadOpenState);
			}
		}
#if IMPLEMENT_PC_BLADES
		else if (stricmp(command, QS_FSCOMMAND_PC_ACCEPT_INVITE)==0)
		{
			pGfm->AcceptMatchInvite(friendIndex);

			if (m_displayState != eQSDS_Friends)
			{
				m_displayState = eQSDS_Friends;
				RequestUpdateNextFrame();
			}
		}
		else if (stricmp(command, QS_FSCOMMAND_PC_START_SEARCH)==0)
		{
			g_pGame->GetWarnings()->AddInputFieldWarning("FindFriends", this, 20, "", ONLINE_NAME_RESTRICT_CHARS, false);
		}
		else if (stricmp(command, QS_FSCOMMAND_PC_SEND_FRIEND_REQUEST_SEARCH)==0)
		{
			// Trying to add a friend from a search result
			pGfm->SendFriendRequestFromSearch(friendIndex);

			m_displayState = eQSDS_Friends;
			RequestUpdateNextFrame();
		}
		else if (stricmp(command, QS_FSCOMMAND_PC_SEND_FRIEND_REQUEST)==0)
		{
			// Trying to add a friend who is known but not a friend, e.g. a squaddie. Index used is different to if found via search.
			pGfm->SendFriendRequest(friendIndex);
		}
		else if (stricmp(command, QS_FSCOMMAND_PC_SEND_FRIEND_REQUEST_RECENT)==0)
		{
			CRecentPlayersMgr *pRecentPlayersMgr = g_pGame->GetRecentPlayersMgr();
			if (pRecentPlayersMgr)
			{
				const CRecentPlayersMgr::SRecentPlayerData *pRecentPlayerData = pRecentPlayersMgr->FindRecentPlayerDataFromInternalId(friendIndex);
				if (pRecentPlayerData)
				{
					pGfm->SendFriendRequest(pRecentPlayerData->m_userId, pRecentPlayerData->m_name);
				}
				// TODO - perhaps remove this friend from the recent player mgr now he SHOULD be present in the friends mgr since requesting to be his friend
			}
		}
		else if (stricmp(command, QS_FSCOMMAND_PC_ACCEPT_FRIEND_REQUEST)==0)
		{
			pGfm->AcceptFriendRequest(friendIndex);
		}
		else if (stricmp(command, QS_FSCOMMAND_PC_DECLINE_FRIEND_REQUEST)==0)
		{
			pGfm->DeclineFriendRequest(friendIndex);
		}
		else if (stricmp(command, QS_FSCOMMAND_PC_DECLINE_INVITE)==0)
		{
			pGfm->DeclineMatchInvite(friendIndex);
		}
		else if (stricmp(command, QS_FSCOMMAND_PC_REMOVE_FRIEND)==0)
		{
			pGfm->RequestRemoveFriend(friendIndex);
		}
#endif
		else 
		{
			CRY_ASSERT_MESSAGE( !"UNKNOWN COMMAND!", string().Format("<QuickSquadPopUp>: '%s' is an unknown command!", command).c_str() );
		}
	}
}

bool CQuickSquadPopUp::OnInputEvent(const SInputEvent &rInputEvent)
{
	bool handled = false;

	if (rInputEvent.state==eIS_Pressed)
	{
		const bool cancelInput = (rInputEvent.keyId == eKI_Escape);

		// QuickSquad pop-up only handles a cancel input.
		if(cancelInput)
		{
			CloseMe();
			handled = true;
		}
	}

	return handled;
}

bool CQuickSquadPopUp::OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent)
{
	bool handled = true;	// Note: Defaults to true.

	const char* forwardCmd = "confirm";
	const char* backCmd = "back";
	const bool forwardBackSwapped = (gEnv->pInput->GetPlatformFlags() & eIPF_SwapFrontEndForwardAndBack);
	if(forwardBackSwapped)
	{
		forwardCmd = "back";
		backCmd = "confirm";
	}

	const CGameActions& actions = g_pGame->Actions();
	if (action == actions.menu_scrollup)
	{
		m_pFlashPlayer->Invoke1("navigate", "scrollup");
	}
	else if (action == actions.menu_scrolldown)
	{
		m_pFlashPlayer->Invoke1("navigate", "scrolldown");
	}
	else if (action == actions.menu_confirm || action == actions.menu_confirm2)
	{
		m_pFlashPlayer->Invoke1("navigate", forwardCmd);
	}
	else if (action == actions.menu_back)
	{
		m_pFlashPlayer->Invoke1("navigate", backCmd);
	}
	else if (action == actions.menu_up)
	{
		m_pFlashPlayer->Invoke1("navigate", "up");
	}
	else if (action == actions.menu_down)
	{
		m_pFlashPlayer->Invoke1("navigate", "down");
	}
	else if (action == actions.menu_left)
	{
		m_pFlashPlayer->Invoke1("navigate", "left");
	}
	else if (action == actions.menu_right)
	{
		m_pFlashPlayer->Invoke1("navigate", "right");
	}
	else if (action == actions.menu_input_1)
	{
		m_pFlashPlayer->Invoke1("navigate", "y");
	}
	else if (action == actions.menu_input_2)
	{
		m_pFlashPlayer->Invoke1("navigate", "x");
	}
	else if (action == actions.menu_switchtab_left)
	{
		m_pFlashPlayer->Invoke1("navigate", "leftbutton");
	}
	else if (action == actions.menu_switchtab_right)
	{
		m_pFlashPlayer->Invoke1("navigate", "rightbutton");
	}
	else if (action == actions.menu_friends_open)
	{
		m_bCloseNextFrame=true;
	}
	else
	{
		// If none of the above, it hasn't been handled
		handled = false;
	}

	return handled;
}

void CQuickSquadPopUp::OnControlSchemeChanged(const EControlScheme curControlScheme)
{
	if (m_pFlashPlayer)
	{
		m_pFlashPlayer->Invoke1("ControlSchemeChanged", SFlashVarValue(curControlScheme));

		m_iconTabPrev.OnControlSchemeChanged(curControlScheme);
		m_iconTabNext.OnControlSchemeChanged(curControlScheme);
	}
}

void CQuickSquadPopUp::CloseMe()
{
	CWarningsManager* pWarnings = g_pGame->GetWarnings();
	if( pWarnings )
	{
		pWarnings->RemoveCustomWarningPopUp(GetQuickSquadPopUpName());
	}
}

bool CQuickSquadPopUp::OnWarningReturn(THUDWarningId id, const char* returnValue)
{
	if(returnValue && returnValue[0] && strcmp(returnValue, "*cancel*"))
	{
#if IMPLEMENT_PC_BLADES
		if(id == g_pGame->GetWarnings()->GetWarningId("FindFriends"))
		{
			if( CGameFriendsMgr* pGfm = g_pGame->GetGameFriendsMgr() )
			{
				const int userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
				IPlatformOS::TUserName tUserName;
				if (gEnv->pSystem->GetPlatformOS()->UserGetOnlineName(userIndex, tUserName) == false)
				{
					gEnv->pSystem->GetPlatformOS()->UserGetName(userIndex, tUserName);
				}

				if( tUserName.compare( returnValue ) == 0 )
				{
					g_pGame->GetWarnings()->AddWarning("SearchingForSelf", this);
					return true;
				}
				else
				{
					if ( pGfm->StartFriendSearch( returnValue ))
					{
						return true;
					}

					g_pGame->GetWarnings()->AddWarning("FriendsInternalError", NULL);
					return false;
				}
			}
		}
		else
#endif // ~IMPLEMENT_PC_BLADES
		if (id == g_pGame->GetWarnings()->GetWarningId("SquadRename"))
		{
			UpdateSquadName(returnValue);
		}
	}
	return true;
}


// IGameFriendsEventListener
void CQuickSquadPopUp::UpdatedFriendsList()
{
	RequestUpdateNextFrame();
}

// IGameFriendsEventListener
void CQuickSquadPopUp::UpdatedFriendsPlaygroupDetails()
{
	RequestUpdateNextFrame(); 
	m_timeTillNextRequestSquadDetails = g_pGame->GetCVars()->g_gameFriendsMgrSquadDetailsPollingDelay; // reset our polling timer on receipt of playgroup details
}

// IGameFriendsEventListener
void CQuickSquadPopUp::FriendEvent(EFriendListenerEvent friendEvent)
{
	if (m_pSpinner)
	{
		switch (friendEvent)
		{
		case eFLE_StartGettingFriendsList:
			if (m_displayState==eQSDS_Friends)
			{
				m_pSpinner->SetVisible(true);
			}
			break;
		case eFLE_FinishedGettingFriendsList:
			m_pSpinner->SetVisible(false);
			break;
		};
	}
}

// IGameFriendsEventListener
void CQuickSquadPopUp::StartSearching(const char *pSearchString)
{
	m_displayState = eQSDS_Searching;
	m_searchString = pSearchString;
	RequestUpdateNextFrame();
}

// IGameFriendsEventListener
void CQuickSquadPopUp::FinishedSearching()
{
	if (m_displayState == eQSDS_Searching)
	{
		m_displayState = eQSDS_SearchResults;
		RequestUpdateNextFrame();
	}
	else
	{
		CryLog("Ignoring search results as we're no longer in a searching state");
	}
}

// IRecentPlayersMgrEventListener
void CQuickSquadPopUp::UpdatedRecentPlayers()
{
	RequestUpdateNextFrame();
}

// ISquadEventListener
void CQuickSquadPopUp::SquadNameChanged(const char *pInNewName)
{
	UpdateSquadNameInFlash(pInNewName);
}

void CQuickSquadPopUp::SquadEvent(ISquadEventListener::ESquadEventType eventType)
{
	switch (eventType)
	{
		case ISquadEventListener::eSET_SquadOpenStateChanged:
			UpdateSquadOpenStateInFlash();
			break;
	}
}

void CQuickSquadPopUp::UpdateDisplay()
{
	CGameFriendsMgr* pGfm = g_pGame->GetGameFriendsMgr();
	m_bFriendMgrEnabled = (pGfm && pGfm->IsEnabled());

	m_currentSelectedFriendId = -1;
	m_bButtonSelected = false;

	int tabIndex=QS_FRIENDS_TAB;
	switch (m_displayState)
	{
	case eQSDS_Friends:
		UpdateFriendsDisplay();
		tabIndex=QS_FRIENDS_TAB;
		break;
	case eQSDS_Searching:
		UpdateSearching();
		tabIndex=QS_FRIENDS_TAB;
		break;
	case eQSDS_Invites:
		UpdateInvites();
		tabIndex=QS_INVITES_TAB;
		break;
	case eQSDS_SearchResults:
		UpdateSearchResults();
		tabIndex=QS_FRIENDS_TAB;
		break;
	case eQSDS_RecentPlayers:
		UpdateRecentPlayers();
		tabIndex=QS_RECENTPLAYERS_TAB;
		break;
	}

	UpdatePopUpMenu();
	UpdatePadButtonsDisplay();

	int numFriends = 0, numInvites = 0, numSquaddies = 0;
	if (pGfm)
	{
		pGfm->GetFriendsCounters(&numFriends, &numInvites, &numSquaddies);
	}

	// Update Tab display names
	CryFixedStringT<32> friendsTabName, invitesTabName;
	CryFixedStringT<8> numStr;
	numStr.Format("%d", numFriends);
	friendsTabName = CHUDUtils::LocalizeString("@menu_quicksquad_tab_friends", numStr.c_str());

	SFlashVarValue pArgs[2] = { QS_FRIENDS_TAB, friendsTabName.c_str() };
	m_pFlashPlayer->Invoke("Root.TabBar.UpdateTabName", pArgs, 2);

	numStr.Format("%d", numInvites);
	invitesTabName = CHUDUtils::LocalizeString("@menu_quicksquad_tab_messages", numStr.c_str());

	pArgs[0] = QS_INVITES_TAB;
	pArgs[1] = invitesTabName.c_str();
	m_pFlashPlayer->Invoke("Root.TabBar.UpdateTabName", pArgs, 2);
	if (numInvites!=m_lastNumInvites && m_displayState!=eQSDS_Invites)
	{
		pArgs[1] = (numInvites>m_lastNumInvites);
		m_pFlashPlayer->Invoke("Root.TabBar.SetNewGlow", pArgs, 2);
	}
	m_lastNumInvites = numInvites;

	pArgs[0] = QS_RECENTPLAYERS_TAB;
	pArgs[1] = CHUDUtils::LocalizeString("@menu_quicksquad_tab_recent_players"); 
	m_pFlashPlayer->Invoke("Root.TabBar.UpdateTabName", pArgs, 2);

	// Select correct tab
	m_pFlashPlayer->Invoke1("Root.TabBar.SelectTab", tabIndex);
}



void CQuickSquadPopUp::UpdateSearching()
{
	CryLog("CQuickSquadPopUp::UpdateSearching");

	CRY_ASSERT(m_bFriendMgrEnabled);

	m_pRoot->SetMember("m_searchText", CHUDUtils::LocalizeString("@menu_mp_subtitle_friend_search_in_progress", m_searchString.c_str() ));

	SFlashVarValue pArgs[3] = { eQSDS_Searching, false, "" };
	m_pFlashPlayer->Invoke("UpdateFriendsList", pArgs, 3);
}

void CQuickSquadPopUp::UpdateSearchResults()
{
	CryLog("CQuickSquadPopUp::UpdateSearchResults");
	INDENT_LOG_DURING_SCOPE();

	m_pSearchResultsArr->ClearElements();

	bool bError = false;
	CryFixedStringT<64> errorMsg;
	if (m_bFriendMgrEnabled)
	{
#if IMPLEMENT_PC_BLADES
		if (CGameFriendsMgr* pGfm = g_pGame->GetGameFriendsMgr())
		{
			const CGameFriendsMgr::TPotentialFriendsArray &searchResults = pGfm->GetFriendSearchResults();

			const int numFriends = searchResults.size();
			if (numFriends)
			{
				for(int i=0; i<numFriends; ++i)
				{
					const SPotentialFriendData& pResult = searchResults[i];

					IFlashVariableObject *pNewObject = NULL;
					if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
					{
						CryFixedStringT<8> internalId;
						internalId.Format("%d", pResult.m_internalId);

						pNewObject->SetMember("m_name", pResult.m_name.c_str());
						pNewObject->SetMember("m_state", eQSFS_Unknown);
						pNewObject->SetMember("m_friendId", internalId.c_str());

						CryLog("%d. %s friendId:%s", i, pResult.m_name.c_str(), internalId.c_str());

						m_pSearchResultsArr->PushBack(pNewObject);

						SAFE_RELEASE(pNewObject);
					}
				}
			}
			else
			{
				bError = true;
				errorMsg = CHUDUtils::LocalizeString("@qs_no_friends");
			}
		}
#endif
	}
	else
	{
		bError = true;
		errorMsg = CHUDUtils::LocalizeString("@qs_not_online_friends");
	}

	SFlashVarValue pArgs[3] = { eQSDS_SearchResults, bError, errorMsg.c_str() };
	m_pFlashPlayer->Invoke("UpdateFriendsList", pArgs, 3);
}

void CQuickSquadPopUp::UpdateInvites()
{
	CryLog("CQuickSquadPopUp::UpdateInvites");
	INDENT_LOG_DURING_SCOPE();

	for(int i=0; i<eQSFG_Num; ++i)
	{
		if (m_pFriendsArrays[i])
		{
			m_pFriendsArrays[i]->ClearElements();
		}
	}

	bool bError = false;
	CryFixedStringT<64> errorMsg;
	if (m_bFriendMgrEnabled)
	{
		if (CGameFriendsMgr* pGfm = g_pGame->GetGameFriendsMgr())
		{
			const TFriendsList &friendsList = pGfm->GetFriendsList().m_friends;

			int numMessages = 0;
			const int numFriends = friendsList.size();
			for(int i=0; i<numFriends; ++i)
			{
				const SGameFriendData& pMate = friendsList[i];

				if (pMate.AreAnyFlagsSet(eGFDF_isInvitingToSquad))
				{
					AddFriendObject(pMate, eQSFG_SquadInvites);
					++numMessages;
				}
#if IMPLEMENT_PC_BLADES
				if (pMate.IsInvitingToMatch())
				{
					AddFriendObject(pMate, eQSFG_GameInvites);
					++numMessages;
				}
				if (pMate.AreAnyFlagsSet(eGFDF_wantsToBeYourFriend/*|eGFDF_friendRequestPending*/))
				{
					AddFriendObject(pMate, eQSFG_FriendRequests);
					++numMessages;
				}
#endif
			}

				
			if (numMessages<=0)
			{
				bError = true;
				errorMsg = CHUDUtils::LocalizeString("@qs_no_messages");
			}
		}
	}
	else
	{
		bError = true;
		errorMsg = CHUDUtils::LocalizeString("@qs_not_online_invites");
	}

	SFlashVarValue pArgs[3] = { eQSDS_Invites, bError, errorMsg.c_str() };
	m_pFlashPlayer->Invoke("UpdateFriendsList", pArgs, 3);
}

void CQuickSquadPopUp::UpdateRecentPlayers()
{
	for(int i=0; i<eQSFG_Num; ++i)
	{
		if (m_pFriendsArrays[i])
		{
			m_pFriendsArrays[i]->ClearElements();
		}
	}

	CRecentPlayersMgr *pRecentPlayersMgr = g_pGame->GetRecentPlayersMgr();
	CGameFriendsMgr *pGameFriendsMgr = g_pGame->GetGameFriendsMgr();
	if (pRecentPlayersMgr)
	{
		const CRecentPlayersMgr::TRecentPlayersArray *pRecentPlayers = pRecentPlayersMgr->GetRecentPlayers();
		if (pRecentPlayers)
		{
			const int numRecentPlayers = pRecentPlayers->size();
			for (int i=0; i<numRecentPlayers; i++)
			{
				const CRecentPlayersMgr::SRecentPlayerData* pRecentPlayerData = &pRecentPlayers->at(i);
	
				bool addPlayer = true;
				if( SGameFriendData* pMate = pGameFriendsMgr->GetFriendByCryUserId(	pRecentPlayerData->m_userId ) )
				{
					if( pMate->m_onlineState != eLFS_Pending )
					{
						addPlayer = false;
					}
				}
			
				if( addPlayer )
				{
					AddRecentPlayer( pRecentPlayerData );
				}
			}
		}
	}

	SFlashVarValue pArgs[3] = { eQSDS_RecentPlayers, false, ""};
	m_pFlashPlayer->Invoke("UpdateFriendsList", pArgs, 3);
}

CQuickSquadPopUp::EQSFriendState CQuickSquadPopUp::GetFriendState(const SGameFriendData &pMate)
{
	EQSFriendState state = eQSFS_Unknown;
	if (pMate.AreAnyFlagsSet(eGFDF_isLocal))
	{
		state = eQSFS_Self;
	}
	else if (pMate.AreAnyFlagsSet(eGFDF_isInLocalSquad))
	{
		state = eQSFS_InSquad;
	}
	else if (pMate.IsFriend())
	{
		if (pMate.IsOnline())
		{
			state = eQSFS_Online;
		}
		else
		{
			state = eQSFS_Offline;
		}
	}

	return state;
}

void CQuickSquadPopUp::AddFriendObject(const SGameFriendData &pMate, CQuickSquadPopUp::EQSFriendGroup defaultGroup)
{
	IFlashVariableObject *pNewObject = NULL;
	if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
	{
		wstring descriptionString;
		CryFixedStringT<8> internalId;
		internalId.Format("%d", pMate.m_internalId);

		CSquadManager *pSM = g_pGame->GetSquadManager();
		CQuickSquadPopUp::EQSFriendState state = eQSFS_Offline;
		CQuickSquadPopUp::EQSFriendGroup group = eQSFG_Offline;

		CRY_TODO(11,11,2011, "Add rich presence and remove temporary debug strings");

		if (defaultGroup == eQSFG_FriendRequestsOld || defaultGroup == eQSFG_FriendRequests)
		{
			state = eQSFS_Unknown;
		}
		else
		{
			state = GetFriendState(pMate);
		}

		if (defaultGroup == eQSFG_Online)
		{
			if (pMate.IsOnline())
			{
				group = (pMate.m_onlineState==eLFS_OnlineSameTitle) ? eQSFG_OnlineTitle : eQSFG_Online;
			}
			else
			{
				group = eQSFG_Offline;
			}
		}
		else
		{
			group = defaultGroup;
		}

		SetRichPresence(&pMate, descriptionString); // TODO - different rich presence for message tab groups

		TLobbyUserNameString displayName = pMate.m_name;
#if !defined(_RELEASE)
		if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_namesAsWs)
		{
			displayName = HUD_CVARS_NAMES_AS_WS;
		}
#endif

		// could re-introduce eGFDF_friendRequestPending with a new icon, for message sent
		bool hasMessage = pMate.IsInvitingToMatch() || pMate.AreAnyFlagsSet(eGFDF_isInvitingToSquad|eGFDF_wantsToBeYourFriend/*|eGFDF_friendRequestPending*/);

		pNewObject->SetMember("m_name", displayName.c_str());
		pNewObject->SetMember("m_state", state);
		pNewObject->SetMember("m_sentInvite", pMate.AreAnyFlagsSet(eGFDF_hasBeenInvitedToMatch));
		pNewObject->SetMember("m_hasInvite", hasMessage);
		pNewObject->SetMember("m_description", descriptionString.c_str());
		pNewObject->SetMember("m_friendId", internalId.c_str());
		pNewObject->SetMember("m_group", group);
		pNewObject->SetMember("m_rank", pMate.m_rank);
		pNewObject->SetMember("m_reincarnations", pMate.m_reincarnations);

		CryLog("%s state:%d description:%ls friendId:%s", pMate.m_name.c_str(), state, descriptionString.c_str(), internalId.c_str());

		assert(group < eQSFG_Num);
		if (m_pFriendsArrays[group])
		{
			m_pFriendsArrays[group]->PushBack(pNewObject);
		}

		SAFE_RELEASE(pNewObject);
	}
}

void CQuickSquadPopUp::AddRecentPlayer(const CRecentPlayersMgr::SRecentPlayerData *pInRecentPlayerData)
{
	IFlashVariableObject *pNewObject=NULL;
	
	if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
	{
		pNewObject->SetMember("m_name", pInRecentPlayerData->m_name.c_str());
		pNewObject->SetMember("m_friendId", pInRecentPlayerData->m_internalId);
		//pNewObject->SetMember("m_state", state);
		//pNewObject->SetMember("m_sentInvite", pMate.AreAnyFlagsSet(eGFDF_hasBeenInvitedToMatch));
		//pNewObject->SetMember("m_hasInvite", hasMessage);
		pNewObject->SetMember("m_description", " "); // TODO - can use this for some sub-heading, if required

		m_pFriendsArrays[eQSFG_RecentPlayers]->PushBack(pNewObject);

		SAFE_RELEASE(pNewObject);
	}
}


void CQuickSquadPopUp::UpdateFriendsDisplay()
{
	CryLog("CQuickSquadPopUp::UpdateFriendsDisplay");
	INDENT_LOG_DURING_SCOPE();

	for(int i=0; i<eQSFG_Num; ++i)
	{
		if (m_pFriendsArrays[i])
		{
			m_pFriendsArrays[i]->ClearElements();
		}
	}

	bool bError = false;
	CryFixedStringT<64> errorMsg;
	if (m_bFriendMgrEnabled)
	{
#ifndef _RELEASE
		if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_useTestData)
		{
			// DEBUG ONLY
			for(int i=0; i<12; ++i)
			{
				IFlashVariableObject *pNewObject = NULL;
				if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
				{
					CryFixedStringT<32> descriptionString;
					CryFixedStringT<8> internalId;
					internalId.Format("%d", i);

					CSquadManager *pSM = g_pGame->GetSquadManager();
					CQuickSquadPopUp::EQSFriendState state = eQSFS_Offline;
					CQuickSquadPopUp::EQSFriendGroup group = eQSFG_Offline;

					const int randomState = cry_rand()%8;
					const bool bSentInvite = (cry_rand()%2==0);
					const bool bHasInvite = (cry_rand()%2==0);

					switch(randomState)
					{
					case eQSFS_InSquad:
						state = eQSFS_InSquad;
						group = eQSFG_Squad;
						descriptionString = "IN SQUAD";
						break;
					case eQSFS_Online:
						state = eQSFS_Online;
						group = eQSFG_Online;
						descriptionString = "ONLINE";
						break;
					case eQSFS_Self:
						state = eQSFS_Self;
						group = eQSFG_Squad;
						descriptionString = "SENT INVITE";
						break;
					default:
						const int bInParty = (cry_rand()%2!=0);
						state = bInParty ? eQSFS_Online : eQSFS_Offline;
						group = bInParty ? eQSFG_Party : eQSFG_Offline;
						descriptionString = "";
						break;
					}

					CryFixedStringT<32> nameStr;
					nameStr.Format("Friend %d", i);
					pNewObject->SetMember("m_name", nameStr.c_str());
					pNewObject->SetMember("m_state", state);
					pNewObject->SetMember("m_sentInvite", bSentInvite);
					pNewObject->SetMember("m_hasInvite", bHasInvite);
					pNewObject->SetMember("m_description", descriptionString.c_str());
					pNewObject->SetMember("m_friendId", internalId.c_str());
					pNewObject->SetMember("m_group", group);
					CryLog("%d. %s state:%d description:%s friendId:%s", i, nameStr.c_str(), state, descriptionString.c_str(), internalId.c_str());

					if (m_pFriendsArrays[group])
					{
						m_pFriendsArrays[group]->PushBack(pNewObject);
					}

					SAFE_RELEASE(pNewObject);
				}
			}
			// ~DEBUG ONLY
		}
		else
#endif
		{
			if (CGameFriendsMgr* pGfm = g_pGame->GetGameFriendsMgr())
			{
				SGameFriendsList &friendsList = pGfm->GetFriendsList();

				const int numFriends = friendsList.m_friends.size();
				for(int i=0; i<numFriends; ++i)
				{
					const SGameFriendData& mate = friendsList.m_friends[i];

					if (mate.IsPartyMember())
					{
						AddFriendObject(mate, eQSFG_Party);
					}

					if (mate.IsSquaddie())
					{
						AddFriendObject(mate, eQSFG_Squad);
					}
					else if (mate.IsFriend() && mate.m_onlineState != eLFS_Pending )
					{
						AddFriendObject(mate, eQSFG_Online);
					}
#if IMPLEMENT_PC_BLADES
					else if (mate.m_havename && (mate.AreAnyFlagsSet(eGFDF_friendRequestPending|eGFDF_wantsToBeYourFriend)))   
					{
						AddFriendObject(mate, eQSFG_FriendRequestsOld);
					}
#endif
				}
			}
		}
	}
	else
	{
		bError = true;
		errorMsg = CHUDUtils::LocalizeString("@qs_not_online_friends");
	}

	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	bool bSquadLeader = pSquadManager ? pSquadManager->InCharge() : true;

	m_pRoot->SetMember(QS_ISSQUADLEADER, bSquadLeader);

	SFlashVarValue pArgs[3] = { eQSDS_Friends, bError, errorMsg.c_str() };
	m_pFlashPlayer->Invoke("UpdateFriendsList", pArgs, 3);
}

void CQuickSquadPopUp::SetRichPresence(const SGameFriendData *pMate, wstring& outDescription)
{
	CryFixedWStringT<LOBBY_MESSAGE_SIZE> richPresentString = CryStringUtils::UTF8ToWStr(pMate->m_richPres.c_str()).c_str();
	if (pMate->AreAnyFlagsSet(eGFDF_isInLocalSquad))
	{
		if( pMate->AreAnyFlagsSet(eGFDF_localSquadLeader))
		{
			if (pMate->m_richPres.empty())
			{
				if (pMate->AreAnyFlagsSet(eGFDF_isInPublicGameSession|eGFDF_isInPrivateGameSession))
				{
					outDescription = CHUDUtils::LocalizeStringW("@menu_nav_caption_friends_squad_leader_rich_presence_ingame", "" );
				}
				else
				{
					outDescription = CHUDUtils::LocalizeStringW("@menu_nav_caption_friends_squad_leader");
				}
			}
			else
			{
				if (pMate->AreAnyFlagsSet(eGFDF_isInPublicGameSession|eGFDF_isInPrivateGameSession))
				{
					outDescription = CHUDUtils::LocalizeStringWWStr("@menu_nav_caption_friends_squad_leader_rich_presence_ingame", richPresentString.c_str());
				}
				else
				{
					outDescription = CHUDUtils::LocalizeStringWWStr("@menu_nav_caption_friends_squad_leader_rich_presence", richPresentString.c_str());
				}
			}
		}
		else
		{
			outDescription = richPresentString.c_str();
		}
	}
	else if(m_displayState==eQSDS_Invites && pMate->AreAnyFlagsSet(eGFDF_hasBeenInvitedToMatch))
	{
		outDescription = L"@menu_nav_caption_friends_squad_invite_sent"; // "@menu_qs_friend_has_been_invited";
	}
#if 0
	// currently disabled 
	else if(m_displayState==eQSDS_Invites && pMate->IsInvitingToMatch())
	{
		outDescription = L"@menu_qs_friend_is_inviting"; 
	}
#endif
	else if(pMate->AreAnyFlagsSet(eGFDF_wantsToBeYourFriend))
	{
		outDescription = L"@menu_qs_new_friend";
	}
	else if(pMate->AreAnyFlagsSet(eGFDF_friendRequestPending))
	{
		outDescription = L"@menu_qs_sent_a_friend_request";
	}
	else if (pMate->AreAnyFlagsSet(eGFDF_isInSquad))
	{
		CryFixedStringT<8> numStr;
		CRY_ASSERT(pMate->m_numSquadMembers > 0);
		CryFixedWStringT<IC3_PLAYGROUP_MAX_ATTRIBUTE_LENGTH> defaultSquadName;
		CryFixedWStringT<CRYLOBBY_USER_NAME_LENGTH> mateName = CryStringUtils::UTF8ToWStr(pMate->m_name.c_str()).c_str();
		defaultSquadName = CHUDUtils::LocalizeStringWWStr("@ui_squad_default_name", mateName.c_str());

		CryFixedWStringT<IC3_PLAYGROUP_MAX_ATTRIBUTE_LENGTH> squadNameString = CryStringUtils::UTF8ToWStr(pMate->m_squadName.c_str()).c_str();
		if (g_pGame->GetGameLobbyManager()->IsChatRestricted())
		{
			squadNameString = defaultSquadName.c_str();
		}

		if (pMate->AreAnyFlagsSet(eGFDF_squadLeader))
		{
			if (pMate->m_numSquadMembers == 1)
			{
				if (pMate->AreAnyFlagsSet(eGFDF_isInPublicGameSession|eGFDF_isInPrivateGameSession))
				{
					outDescription = CHUDUtils::LocalizeStringW("@menu_nav_caption_friends_squad_leader_details_single_ingame");
				}
				else
				{
					outDescription = CHUDUtils::LocalizeStringW("@menu_nav_caption_friends_squad_leader_details_single");
				}
			}
			else
			{
				numStr.Format("%d", pMate->m_numSquadMembers);

				if (pMate->AreAnyFlagsSet(eGFDF_isInPublicGameSession|eGFDF_isInPrivateGameSession))
				{
					outDescription = CHUDUtils::LocalizeStringW("@menu_nav_caption_friends_squad_leader_details_multiple_ingame", "%1", numStr.c_str());
				}
				else
				{
					outDescription = CHUDUtils::LocalizeStringW("@menu_nav_caption_friends_squad_leader_details_multiple", "%1", numStr.c_str());
				}
			}
		}
		else
		{
			if (pMate->m_numSquadMembers == 1)
			{
				if (pMate->AreAnyFlagsSet(eGFDF_isInPublicGameSession|eGFDF_isInPrivateGameSession))
				{
					outDescription = CHUDUtils::LocalizeStringW("@menu_nav_caption_friends_squad_details_single_ingame");
				}
				else
				{
					outDescription = CHUDUtils::LocalizeStringW("@menu_nav_caption_friends_squad_details_single");
				}
			}
			else
			{
				numStr.Format("%d", pMate->m_numSquadMembers);
				if (pMate->AreAnyFlagsSet(eGFDF_isInPublicGameSession|eGFDF_isInPrivateGameSession))
				{
					outDescription = CHUDUtils::LocalizeStringW("@menu_nav_caption_friends_squad_details_multiple_ingame", "%1", numStr.c_str());
				}
				else
				{
					outDescription = CHUDUtils::LocalizeStringW("@menu_nav_caption_friends_squad_details_multiple", "%1", numStr.c_str());
				}
			}
		}
		outDescription.replace(L"%1", squadNameString.c_str());
	}
	else if (pMate->m_onlineState == eLFS_OnlineSameTitle)
	{
		outDescription = richPresentString.c_str();	// only show rich presence if we're in Crysis 3. Stop showing details of what other players are playing in other titles
	}
}

void CQuickSquadPopUp::UpdateSquadNameInFlash(const char *inSquadName)
{
	CryLog("CQuickSquadPopup::UpdateSquadNameInFlash() inSquadName=%s", inSquadName);

	m_pRoot->SetMember(QS_SQUADNAME, inSquadName);
	RequestUpdateNextFrame();
}

void CQuickSquadPopUp::UpdateSquadOpenStateInFlash()
{
	CSquadManager *pSM = g_pGame->GetSquadManager();
	if (pSM)
	{
		CSquadManager::ESquadOpenState squadOpenState = pSM->GetSquadOpenState();

		CryLog("CQuickSquadPopup::UpdateSquadOpenStateInFlash() squadOpenState=%d", squadOpenState);

		const char *pSquadOpenStateStr = NULL;
		switch (squadOpenState)
		{
			case CSquadManager::eSOS_Public:
				pSquadOpenStateStr = CHUDUtils::LocalizeString("@menu_nav_caption_squad_open_state_public");
				break;
			case CSquadManager::eSOS_FriendsOnly:
				pSquadOpenStateStr = CHUDUtils::LocalizeString("@menu_nav_caption_squad_open_state_friends");
				break;
			case CSquadManager::eSOS_Private:
				pSquadOpenStateStr = CHUDUtils::LocalizeString("@menu_nav_caption_squad_open_state_private");
				break;
			default:
				CryLog("CQuickSquadPopUp::UpdateSquadOpenStateInFlash() unhandled squadOpenState=%d", squadOpenState);
				break;
		}

		if (pSquadOpenStateStr)
		{
			m_pFlashPlayer->Invoke1("UpdateSquadType", pSquadOpenStateStr);
		}
	}
}

void CQuickSquadPopUp::UpdateSquadName(const char *inSquadName)
{
	CryLog("CQuickSquadPopUp::SetSquadName() performing squad rename to %s", inSquadName);

	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	if (pSquadManager)
	{
		pSquadManager->SetSquadName(inSquadName);
	}
}



void CQuickSquadPopUp::UpdatePadButtonsDisplay()
{
	if (CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu())
	{
		if (CPadButtonsDisplay* pPadButtonsDisplay = pFlashFrontEnd->GetPadButtonDisplay())
		{
			CPadButtonsDisplay::SPadButtonGroup &padButtonGroup = pPadButtonsDisplay->GetPadButtonGroup(CPadButtonsDisplay::ePBG_PopUp);
			padButtonGroup.SetShouldShow(true);
			padButtonGroup.Clear();
			padButtonGroup.UpdateButtonsDisplay();

			// Only show pad button display if not using keyboard scheme
			if ( (pFlashFrontEnd->GetCurControlScheme() != eControlScheme_Keyboard) && 
				(pFlashFrontEnd->GetCurControlScheme() != eControlScheme_KeyboardMouse) )
			{
				padButtonGroup.SetVisible(true);
			}

			m_pRoot->SetMember(QS_NAVIGATION_INPUT_A, "");
			m_pRoot->SetMember(QS_NAVIGATION_INPUT_X, "");
			m_pRoot->SetMember(QS_NAVIGATION_INPUT_Y, "");

			bool bHasPopUpOptions = false;
 #if FE_POPUPMENU_ENABLED
			bHasPopUpOptions = m_popUpMenu.HasEntries();
 #endif //~FE_POPUPMENU_ENABLED

#if IMPLEMENT_PC_BLADES
			// Update PC pad buttons which are just select & back

			//Back
			padButtonGroup.AddTemporaryButton("back", "@menu_nav_caption_back");

			if (bHasPopUpOptions || m_bButtonSelected)
			{
				//Select
				padButtonGroup.AddTemporaryButton("confirm", "@menu_nav_caption_select");
			}

			if (m_displayState == eQSDS_Friends)
			{
				CSquadManager *pSquadManager = g_pGame->GetSquadManager();
				bool bSquadLeader = pSquadManager ? pSquadManager->InCharge() : true;
				if (bSquadLeader)
				{
					// toggle squad type
					if (pSquadManager->GetGameType() != CSquadManager::eGT_Private)
					{
						padButtonGroup.AddTemporaryButton("y", "@menu_nav_toggle_party_open_state");
						m_pRoot->SetMember(QS_NAVIGATION_INPUT_Y, QS_FSCOMMAND_TOGGLE_SQUAD_TYPE);
					}

					// Rename squad
					if (!g_pGame->GetGameLobbyManager()->IsChatRestricted())
					{
						padButtonGroup.AddTemporaryButton("x", "@menu_popm_rename_squad");
						m_pRoot->SetMember(QS_NAVIGATION_INPUT_X, QS_FSCOMMAND_RENAME_SQUAD);
					}
				}
			}

#elif (defined(XENON) || defined(PS3))
			// Console buttons - remember to keep the PC menu version (UpdatePopUpMenu) in sync with this too

			if(CGameFriendsMgr *pGameFriendsMgr = g_pGame->GetGameFriendsMgr())
			{
				// Possible pad displays
				// A - Select ("confirm")
				// B - Back ("back")
				// Y - Rename Squad (if squad leader)
				// X - Invite party to squad (if in a party and a squad)

				if (bHasPopUpOptions || m_bButtonSelected)
				{
					// Select
					padButtonGroup.AddTemporaryButton("confirm", "@menu_nav_caption_dt_select");
				}

				// Back
				padButtonGroup.AddTemporaryButton("back", "@menu_nav_caption_back");

				if (m_displayState == eQSDS_Friends)
				{
					CSquadManager *pSquadManager = g_pGame->GetSquadManager();
					bool bSquadLeader = pSquadManager ? pSquadManager->InCharge() : true;
					if (bSquadLeader)
					{
						// toggle squad type
						if (pSquadManager->GetGameType() != CSquadManager::eGT_Private)
						{
							padButtonGroup.AddTemporaryButton("y", "@menu_nav_toggle_party_open_state");
							m_pRoot->SetMember(QS_NAVIGATION_INPUT_Y, QS_FSCOMMAND_TOGGLE_SQUAD_TYPE);
						}
					}

					// Invite party to squad
					if (m_bFriendMgrEnabled)
					{
						uint32 numPartyMembers=pGameFriendsMgr->GetNumPartyMembers();
						if (numPartyMembers > 1)	// require at least one other member in your party 
						{
							// TODO - could check that there are any party members NOT already in your squad
							padButtonGroup.AddTemporaryButton("x", "@menu_nav_invite_party_to_squad");
							m_pRoot->SetMember(QS_NAVIGATION_INPUT_X, QS_FSCOMMAND_INVITE_PARTY_TO_SQUAD);
						}
#if defined(PS3) // PS3 only for now, so the button doesn't change meaning depending on whether you're in a party or not on XBOX
						else if (!g_pGame->GetGameLobbyManager()->IsChatRestricted())
						{
							if (bSquadLeader)
							{
								// Rename squad
								padButtonGroup.AddTemporaryButton("x", "@menu_popm_rename_squad");
								m_pRoot->SetMember(QS_NAVIGATION_INPUT_X, QS_FSCOMMAND_RENAME_SQUAD);
							}
						}
#endif
					}
				}
			}
#endif
		}
	}
}

void CQuickSquadPopUp::CreatePopUpEntry(const char* pCaption, const char* pAction, const char* pParam, bool bDisabled /*=false*/, bool bSpinner /*=false*/)
{
#if FE_POPUPMENU_ENABLED
	m_popUpMenu.AddEntry(pCaption, pAction, pParam, bDisabled, bSpinner);
#endif
}

void CQuickSquadPopUp::UpdatePopUpMenu()
{
	// Remember to keep the console pad button version (UpdatePadButtonsDisplay) in sync with this too

#if FE_POPUPMENU_ENABLED
	m_popUpMenu.ClearEntries();
#endif

	if (m_bFriendMgrEnabled && (m_currentSelectedFriendId >= 0))
	{
		if(CGameFriendsMgr *pGameFriendsMgr = g_pGame->GetGameFriendsMgr())
		{
			CSquadManager *pSquadManager = g_pGame->GetSquadManager();
			bool bSquadLeader = pSquadManager ? pSquadManager->InCharge() : true;

#if IMPLEMENT_PC_BLADES
			if (m_displayState == eQSDS_SearchResults)
			{
				SPotentialFriendData* pPotentialFriend = (m_currentSelectedFriendId >= 0) ? pGameFriendsMgr->GetSearchFriendDataByInternalId( m_currentSelectedFriendId ) : NULL;
				if (pPotentialFriend)
				{
					string potentialMateIdParam;
					potentialMateIdParam.Format("%d", pPotentialFriend->m_internalId);

					// Send friend request
					CreatePopUpEntry("@menu_popm_send_friend_req", QS_FSCOMMAND_PC_SEND_FRIEND_REQUEST_SEARCH, potentialMateIdParam.c_str());
				}
			}
			else 
#endif // IMPLEMENT_PC_BLADES
			if (m_displayState == eQSDS_Invites)
			{
				SGameFriendData* pMate = pGameFriendsMgr->GetFriendByInternalId( m_currentSelectedFriendId );
				if (pMate)
				{
					string mateIdParam;
					mateIdParam.Format("%d", pMate->m_internalId);

					switch(m_currentSelectedGroup)
					{
						case eQSFG_SquadInvites:
							CreatePopUpEntry("@menu_popm_accept_invite", QS_FSCOMMAND_SQUAD_INVITE_ACCEPT, mateIdParam.c_str());
							CreatePopUpEntry("@menu_popm_decline_invite", QS_FSCOMMAND_SQUAD_INVITE_DECLINE, mateIdParam.c_str());
							break;

#if IMPLEMENT_PC_BLADES
						case eQSFG_FriendRequests:
							CreatePopUpEntry("@menu_popup_accept_request", QS_FSCOMMAND_PC_ACCEPT_FRIEND_REQUEST, mateIdParam.c_str());
							CreatePopUpEntry("@menu_popup_decline_request", QS_FSCOMMAND_PC_DECLINE_FRIEND_REQUEST, mateIdParam.c_str());
							break;
						case eQSFG_GameInvites:
							CreatePopUpEntry("@menu_popm_accept_invite", QS_FSCOMMAND_PC_ACCEPT_INVITE, mateIdParam.c_str());
							CreatePopUpEntry("@menu_popm_decline_invite", QS_FSCOMMAND_PC_DECLINE_INVITE, mateIdParam.c_str());
							break;
#endif
					}
				}
			}
			else if (m_displayState == eQSDS_Friends)
			{
				SGameFriendData* pMate = pGameFriendsMgr->GetFriendByInternalId( m_currentSelectedFriendId );
				if(pMate)
				{
					string mateIdParam;
					mateIdParam.Format("%d", pMate->m_internalId);

					if (!pMate->AreAnyFlagsSet(eGFDF_isLocal))
					{
						if(pMate->IsOnline())
						{
							if (!pMate->IsSquaddie())
							{
								if(pMate->IsFriend() || pMate->IsPartyMember())
								{
									if (pMate->AreAnyFlagsSet(eGFDF_isInvitingToSquad))
									{
										CreatePopUpEntry("@menu_popm_accept_squad_invite", QS_FSCOMMAND_SQUAD_INVITE_ACCEPT, mateIdParam.c_str());
										CreatePopUpEntry("@menu_popm_decline_squad_invite", QS_FSCOMMAND_SQUAD_INVITE_DECLINE, mateIdParam.c_str());
									}

									if (pMate->AreAnyFlagsSet(eGFDF_isInSquad))		// Limit sending squad invites to people who are in MP themselves
									{
										CreatePopUpEntry("@menu_popm_invite_to_squad", QS_FSCOMMAND_INVITE_TO_SQUAD, mateIdParam.c_str());
									}

									CGameLobby *pGameLobby = g_pGame->GetGameLobby();
									if (pGameLobby && pGameLobby->IsCurrentlyInSession() && (pGameLobby->GetSessionNames().FindByUserId(pMate->m_userId) == SSessionNames::k_unableToFind))
									{
										CreatePopUpEntry("@menu_popm_invite_to_game", QS_FSCOMMAND_INVITE_TO_GAME, mateIdParam.c_str());
									}

									if (pMate->AreAnyFlagsSet(eGFDF_isInPublicSquad) || (pMate->IsFriend() && pMate->AreAnyFlagsSet(eGFDF_isInFriendsSquad)))
									{
										CreatePopUpEntry("@menu_popm_join_squad", QS_FSCOMMAND_JOIN_SQUAD, mateIdParam.c_str());
									}

									// Join friends session (squad)
									if (pMate->m_userId.IsValid() && pMate->AreAnyFlagsSet(eGFDF_isInPublicGameSession) && !g_pGame->IsInviteInProgress() && (!pGameLobby || (pGameLobby->GetSessionNames().FindByUserId(pMate->m_userId) == SSessionNames::k_unableToFind)))
									{
										CreatePopUpEntry("@menu_popm_join_game", QS_FSCOMMAND_JOIN_FRIEND, mateIdParam.c_str());
									}

									if (pMate->IsInvitingToMatch()) // perhaps not needed anymore?
									{
										// Accept invite
										CreatePopUpEntry("@menu_popm_accept_match_invite", QS_FSCOMMAND_PC_ACCEPT_INVITE, mateIdParam.c_str());
									}
								}
							}
							else
							{
								if (bSquadLeader)
								{
									// Kick from squad
									CreatePopUpEntry("@menu_popm_kick_squad", QS_FSCOMMAND_KICK_FROM_SQUAD, mateIdParam.c_str());
								}
							}
						}

						// View profile
						CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();
						if (pFlashFrontEnd)
						{
#if IMPLEMENT_PC_BLADES
							if (!pFlashFrontEnd->IsGameActive())
							{
								CreatePopUpEntry("@menu_popm_player_profile", QS_FSCOMMAND_VIEW_PROFILE, mateIdParam.c_str());
							}
#else
							ICryLobbyService *pOnlineService = gEnv->pLobby->GetLobbyService(eCLS_Online);
							ICrysis3Lobby *pC3Lobby = pOnlineService ? pOnlineService->GetCrysis3Lobby() : NULL;

							if (pFlashFrontEnd->IsGameActive()
								|| !pC3Lobby || !pC3Lobby->HasGameAccount(pMate->m_userId))
							{
								CreatePopUpEntry(GAMERCARD_STRING, QS_FSCOMMAND_VIEW_GAMERCARD, mateIdParam.c_str());
							}
							else
							{
								CreatePopUpEntry("@menu_popm_player_profile", QS_FSCOMMAND_VIEW_PROFILE, mateIdParam.c_str());
							}
#endif
						}

						if (pMate->IsFriend())
						{
#if IMPLEMENT_PC_BLADES
							if(!pMate->AreAnyFlagsSet(eGFDF_friendDeletePending))
							{
								// Remove friend
								CreatePopUpEntry("@menu_popm_remove_friend", QS_FSCOMMAND_PC_REMOVE_FRIEND, mateIdParam.c_str());
							}
#endif
						}
						else
						{
#if IMPLEMENT_PC_BLADES
							if (pMate->AreAnyFlagsSet(eGFDF_wantsToBeYourFriend))
							{
								// Accept friend request
								CreatePopUpEntry("@menu_popm_accept_friend_req", QS_FSCOMMAND_PC_ACCEPT_FRIEND_REQUEST, mateIdParam.c_str());
								// Decline friend request
								CreatePopUpEntry("@menu_popm_decline_friend_req", QS_FSCOMMAND_PC_DECLINE_FRIEND_REQUEST, mateIdParam.c_str());
							}
							else if (!pMate->AreAnyFlagsSet(eGFDF_friendRequestPending))
							{
								// Send friend request
								CreatePopUpEntry("@menu_popm_send_friend_req", QS_FSCOMMAND_PC_SEND_FRIEND_REQUEST, mateIdParam.c_str());
							}
#endif
						}
					}

					if (bSquadLeader)
					{
						if (!g_pGame->GetGameLobbyManager()->IsChatRestricted())
						{
							// rename squad - temporary until we've got an alternative capability to do this renaming elsewhere on all platforms
							CreatePopUpEntry("@menu_popm_rename_squad", QS_FSCOMMAND_RENAME_SQUAD, mateIdParam.c_str());
						}
					}
				}
			}
			else if (m_displayState == eQSDS_RecentPlayers)
			{
				CRecentPlayersMgr *pRecentPlayersMgr = g_pGame->GetRecentPlayersMgr();
				if (pRecentPlayersMgr)
				{
					const CRecentPlayersMgr::SRecentPlayerData *pRecentPlayerData = pRecentPlayersMgr->FindRecentPlayerDataFromInternalId(m_currentSelectedFriendId);
					if (pRecentPlayerData)
					{
						string internalIdParam;
						internalIdParam.Format("%d", m_currentSelectedFriendId );
						CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();

#if IMPLEMENT_PC_BLADES
						CreatePopUpEntry("@menu_popm_send_friend_req", QS_FSCOMMAND_PC_SEND_FRIEND_REQUEST_RECENT, internalIdParam.c_str());
	
						if (pFlashFrontEnd && !pFlashFrontEnd->IsGameActive())
						{
							CreatePopUpEntry("@menu_popm_player_profile", QS_FSCOMMAND_VIEW_PROFILE_RECENT, internalIdParam.c_str());
						}
#else

						// Not using eGFDF_friendRequestPending yet for consoles. 
						// Wondering if there are any TRCs saying that friend request menu options HAVE to bring up the XMB

						bool disableRequestFriend = false;

						if( SGameFriendData* pMate = pGameFriendsMgr->GetFriendByCryUserId(	pRecentPlayerData->m_userId ) )
						{
							disableRequestFriend = true;
						}


						CreatePopUpEntry("@menu_popm_send_friend_req", QS_FSCOMMAND_SHOW_FRIEND_REQUEST_RECENT, internalIdParam.c_str(), disableRequestFriend );

						ICryLobbyService *pOnlineService = gEnv->pLobby->GetLobbyService(eCLS_Online);
						ICrysis3Lobby *pC3Lobby = pOnlineService ? pOnlineService->GetCrysis3Lobby() : NULL;

						if ((pFlashFrontEnd && pFlashFrontEnd->IsGameActive())
							|| !pC3Lobby || !pC3Lobby->HasGameAccount(pRecentPlayerData->m_userId))
						{
							CreatePopUpEntry(GAMERCARD_STRING, QS_FSCOMMAND_VIEW_GAMERCARD_RECENT, internalIdParam.c_str());
						}
						else
						{
							CreatePopUpEntry("@menu_popm_player_profile", QS_FSCOMMAND_VIEW_PROFILE_RECENT, internalIdParam.c_str());
						}
#endif
						CreatePopUpEntry("@menu_popm_join_squad", QS_FSCOMMAND_JOIN_SQUAD, internalIdParam.c_str(), true, true);
						CGameLobby *pGameLobby = g_pGame->GetGameLobby();
						if (!pGameLobby || (pGameLobby->GetSessionNames().FindByUserId(pRecentPlayerData->m_userId) == SSessionNames::k_unableToFind))
						{
							CreatePopUpEntry("@menu_popm_join_game", QS_FSCOMMAND_JOIN_FRIEND, internalIdParam.c_str(), true, true);
						}

						RequestPlaygroupStatus();
					}
				}
			}
		}

#ifndef _RELEASE
		if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_useTestData)
		{
			CreatePopUpEntry("TEST", "", "");
		}
#endif
	}
}

void CQuickSquadPopUp::OpenPopUpMenu()
{
#if FE_POPUPMENU_ENABLED
	if (m_popUpMenu.HasEntries())
	{
		m_popUpMenu.OpenPopUpMenu();
	}
#endif
}

void CQuickSquadPopUp::RequestPlaygroupStatus()
{
	if (m_playgroupStatusTaskId == CryLobbyInvalidTaskID)
	{
		CryUserID userId = GetCurrentlySelectedPlayerId();
		if (userId.IsValid())
		{
			ECryLobbyError result = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby()->GetPlaygroups()->GetPlaygroupDetailsByUsers(&userId, 1, &m_playgroupStatusTaskId, &CQuickSquadPopUp::PlaygroupStatusCallback, this);
			if (result == eCLE_Success)
			{
				m_playgroupStatusRequestedId = userId;
			}
			else
			{
				m_playgroupStatusTaskId = CryLobbyInvalidTaskID;
			}
		}
	}
}

CryUserID CQuickSquadPopUp::GetCurrentlySelectedPlayerId()
{
	if ((m_displayState == eQSDS_Friends) || (m_displayState == eQSDS_Invites))
	{
		CGameFriendsMgr* pGfm = g_pGame->GetGameFriendsMgr();
		if (pGfm)
		{
			SGameFriendData * pFriendData = pGfm->GetFriendByInternalId(m_currentSelectedFriendId);
			if (pFriendData)
			{
				return pFriendData->m_userId;
			}
		}
	}
	else if (m_displayState == eQSDS_RecentPlayers)
	{
		CRecentPlayersMgr *pRecentPlayersMgr = g_pGame->GetRecentPlayersMgr();
		if (pRecentPlayersMgr)
		{
			const CRecentPlayersMgr::SRecentPlayerData *pRecentPlayerData = pRecentPlayersMgr->FindRecentPlayerDataFromInternalId(m_currentSelectedFriendId);
			if (pRecentPlayerData)
			{
				return pRecentPlayerData->m_userId;
			}
		}
	}
	return CryUserInvalidID;
}

void CQuickSquadPopUp::PlaygroupStatusCallback( CryLobbyTaskID taskID, ECryLobbyError error, SPlaygroupSearchDetails *pResults, int numResults, void *pArg )
{
	CQuickSquadPopUp *pThis = (CQuickSquadPopUp*) pArg;

	if (pThis->m_playgroupStatusTaskId == taskID)
	{
		pThis->m_playgroupStatusTaskId = CryLobbyInvalidTaskID;

		CryUserID userId = pThis->GetCurrentlySelectedPlayerId();
		if (userId == pThis->m_playgroupStatusRequestedId)
		{
			if ((error == eCLE_Success) && (numResults == 1))
			{
				bool bUpdatedJoinSquad = false;
				bool bUpdatedJoinFriend = false;

				for (int i = 0; i < pResults->attributes.numAttributes; ++ i)
				{
					if (!strcmp(pResults->attributes.attributes[i].strName, PLAYGROUP_OPEN_STATUS_ATTRIBUTE))
					{
						CSquadManager::ESquadOpenState openStatus = (CSquadManager::ESquadOpenState) atoi(pResults->attributes.attributes[i].strAttribute);
						switch (openStatus)
						{
						case CSquadManager::eSOS_Public:
							pThis->m_popUpMenu.UpdateEntryByAction(QS_FSCOMMAND_JOIN_SQUAD, false, false);
							break;
						case CSquadManager::eSOS_Private:
						case CSquadManager::eSOS_FriendsOnly:
							pThis->m_popUpMenu.UpdateEntryByAction(QS_FSCOMMAND_JOIN_SQUAD, true, false);
							break;
						}
						bUpdatedJoinSquad = true;
					}
					else if (!strcmp(pResults->attributes.attributes[i].strName, PLAYGROUP_GAME_TYPE_ATTRIBUTE))
					{
						int status = atoi(pResults->attributes.attributes[i].strAttribute);
						if (status == CSquadManager::eGT_Public)
						{
							pThis->m_popUpMenu.UpdateEntryByAction(QS_FSCOMMAND_JOIN_FRIEND, false, false);
						}
						else
						{
							pThis->m_popUpMenu.UpdateEntryByAction(QS_FSCOMMAND_JOIN_FRIEND, true, false);
						}
						bUpdatedJoinFriend = true;
					}
				}

				if (!bUpdatedJoinSquad)
				{
					pThis->m_popUpMenu.UpdateEntryByAction(QS_FSCOMMAND_JOIN_SQUAD, true, false);
				}
				if (!bUpdatedJoinFriend)
				{
					pThis->m_popUpMenu.UpdateEntryByAction(QS_FSCOMMAND_JOIN_FRIEND, true, false);
				}
			}
			else
			{
				pThis->m_popUpMenu.UpdateEntryByAction(QS_FSCOMMAND_JOIN_SQUAD, true, false);
				pThis->m_popUpMenu.UpdateEntryByAction(QS_FSCOMMAND_JOIN_FRIEND, true, false);
			}
		}
		else if (userId.IsValid())
		{
			pThis->RequestPlaygroupStatus();
		}
	}
}

//--------------------------------------------------------------------------------------------------------------
