#include "StdAfx.h"

#include "ICrySignIn.h"
#include "GameLobbyManager.h"
#include "PersistantStats.h"
#include "GameLobby.h"
#include "FrontEnd/FlashFrontEnd.h"

#include "GameCVars.h"
#include "Network/Squad/SquadManager.h"

#include "IPlayerProfiles.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"
#include "Network/LoginManager/LoginManager.h"

CGameLobbyManager::CGameLobbyManager() : REGISTER_GAME_MECHANISM(CGameLobbyManager)
{
	m_primaryLobby = new CGameLobby(this);

	for (int i=0; i<MAX_LOCAL_USERS; ++i)
	{
		m_onlineState[i] = eOS_SignedOut; // PS3 doesn't initialize with a signed out event so start everything signed out.
	}

	m_multiplayer = false;
	
	m_pendingPrimarySessionDelete = false;
	
	m_isCableConnected = true;
	m_isChatRestricted = false;

	m_signOutTaskID= CryLobbyInvalidTaskID;

	gEnv->pNetwork->GetLobby()->RegisterEventInterest(eCLSE_OnlineState, CGameLobbyManager::OnlineCallback, this);
	gEnv->pNetwork->GetLobby()->RegisterEventInterest(eCLSE_EthernetState, CGameLobbyManager::EthernetStateCallback, this);
	gEnv->pNetwork->GetLobby()->RegisterEventInterest(eCLSE_ChatRestricted, CGameLobbyManager::ChatRestrictedCallback, this);
}

CGameLobbyManager::~CGameLobbyManager()
{
	gEnv->pNetwork->GetLobby()->UnregisterEventInterest(eCLSE_OnlineState, CGameLobbyManager::OnlineCallback, this);
	gEnv->pNetwork->GetLobby()->UnregisterEventInterest(eCLSE_EthernetState, CGameLobbyManager::EthernetStateCallback, this);
	gEnv->pNetwork->GetLobby()->UnregisterEventInterest(eCLSE_ChatRestricted, CGameLobbyManager::ChatRestrictedCallback, this);

	SAFE_DELETE(m_primaryLobby);
}

CGameLobby* CGameLobbyManager::GetGameLobby() const
{
	CRY_ASSERT(m_primaryLobby);
	return m_primaryLobby;
}

//When a game lobby session deletes it tells the manager (this)
void CGameLobbyManager::DeletedSession(CGameLobby* pLobby)
{
	CryLog("CGameLobbyManager::DeletedSession() pLobby:%p, primaryLobby:%p", pLobby, m_primaryLobby);
	CRY_ASSERT(m_primaryLobby);
	CRY_ASSERT(pLobby == m_primaryLobby);

	// Can't delete the lobby now because we're in the middle of updating it, do the delete a bit later!
	if (pLobby == m_primaryLobby)
	{
		m_pendingPrimarySessionDelete = true;
	}
}

void CGameLobbyManager::DoPendingDeleteSession(CGameLobby *pLobby)
{
	CryLog("CGameLobbyManager::DoPendingDeleteSession() pLobby:%p", pLobby);

	if(pLobby == m_primaryLobby)
	{
		CryLog("CGameLobbyManager::DoPendingDeleteSession - No sessions left");
		CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
		if (pFlashMenu && pFlashMenu->IsMenuActive(CFlashFrontEnd::eFlM_Menu))
		{
			// Have to go all the way back to main then forward to play_online because the stack may
			// not include play_online (destroyed when we do a level rotation)
			if (IsMultiplayer() && pFlashMenu->IsScreenInStack("game_lobby"))
			{
				if (CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub())
				{
					pMPMenu->GoToCurrentLobbyServiceScreen(); // go to correct lobby service screen - play_online or play_lan
				}
			}
		}
		CSquadManager *pSquadManager = g_pGame->GetSquadManager();
		if (pSquadManager)
		{
			pSquadManager->GameSessionIdChanged(CSquadManager::eGSC_LeftSession, CrySessionInvalidID);
		}

		SetRankedGame(true);
	}
}

//Handles online state changes - when you sign out it returns you
void CGameLobbyManager::OnlineCallback(UCryLobbyEventData eventData, void *arg)
{
	if (g_pGameCVars->g_ProcessOnlineCallbacks == 0)
		return;

	if(eventData.pOnlineStateData)
	{
		CGameLobbyManager *pLobbyManager = static_cast<CGameLobbyManager*>(arg);

#if defined(DEDICATED_SERVER)
		EOnlineState previousState = pLobbyManager->m_onlineState[eventData.pOnlineStateData->m_user];
#endif

		CRY_ASSERT(eventData.pOnlineStateData->m_user < MAX_LOCAL_USERS);
		pLobbyManager->m_onlineState[eventData.pOnlineStateData->m_user] = eventData.pOnlineStateData->m_curState;

		uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();

#ifndef _RELEASE
		const char *pEventType = "eOS_Unknown";
		if (eventData.pOnlineStateData->m_curState == eOS_SignedOut)
		{
			pEventType = "eOS_SignedOut";
		}
		else if (eventData.pOnlineStateData->m_curState == eOS_SigningIn)
		{
			pEventType = "eOS_SigningIn";
		}
		else if (eventData.pOnlineStateData->m_curState == eOS_SignedIn)
		{
			pEventType = "eOS_SignedIn";
		}
		CryLog("[GameLobbyManager] OnlineCallback: eventType=%s, user=%u, currentUser=%u", pEventType, eventData.pOnlineStateData->m_user, userIndex);

		ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
		if (g_pGameCVars->autotest_enabled && pLobby != NULL && (pLobby->GetLobbyServiceType() == eCLS_LAN))
		{
			// Don't care about signing out if we're in the autotester and in LAN mode
			return;
		}
#endif

#ifdef XENON
		if(eventData.pOnlineStateData->m_user == userIndex) 	// make sure it's actually the user signing out
#endif
		{
			EOnlineState onlineState = eventData.pOnlineStateData->m_curState;
			if(onlineState == eOS_SignedOut)
			{
				if(eventData.pOnlineStateData->m_reason != eCLE_CyclingForInvite)
				{
					CErrorHandling *pErrorHandling = CErrorHandling::GetInstance();
					if (pErrorHandling)
					{
#if defined(PS3)
						if (eventData.pOnlineStateData->m_serviceConnected)
						{
							pErrorHandling->OnFatalError(CErrorHandling::eFE_ServiceSignedOut);
						}
						else
						{
							pErrorHandling->OnFatalError(CErrorHandling::eFE_PlatformServiceSignedOut);
						}
#else
						if (pLobbyManager->m_signOutTaskID == CryLobbyInvalidTaskID)
						{
							pErrorHandling->OnFatalError(CErrorHandling::eFE_ServiceSignedOut);
						}
#endif
					}
					else
					{
						pLobbyManager->LeaveGameSession(eLSR_SignedOut);
					}

#if !defined(XENON) && !defined(PS3)
					IPlayerProfileManager *pPPM = gEnv->pGame->GetIGameFramework()->GetIPlayerProfileManager();
					if(pPPM)
					{
						pPPM->ClearOnlineAttributes();
					}
#endif

					CWarningsManager *pWM = g_pGame->GetWarnings();
					if(pWM)
					{
						pWM->RemoveWarning("ChatRestricted");
					}
				}

#if defined(DEDICATED_SERVER)
				if (previousState != eOS_SignedOut)
				{
					CryLogAlways("We've been signed out!, reason=%u, bailing", eventData.pOnlineStateData->m_reason);
					gEnv->pConsole->ExecuteString("quit", false, true);
				}
#endif
			}					
		}
	}
}

void CGameLobbyManager::EthernetStateCallback(UCryLobbyEventData eventData, void *arg)
{
	if(eventData.pEthernetStateData)
	{
		CryLog("[GameLobbyManager] EthernetStateCallback state %d, frameId=%d", eventData.pEthernetStateData->m_curState, gEnv->pRenderer->GetFrameID());

		CGameLobbyManager *pGameLobbyManager = (CGameLobbyManager*)arg;
		CRY_ASSERT(pGameLobbyManager);

		if(g_pGame->HasExclusiveControllerIndex())
		{
			CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();
			CMPMenuHub *pMPMenuHub = pFlashFrontEnd ? pFlashFrontEnd->GetMPMenu() : NULL;
			ECableState newState = eventData.pEthernetStateData->m_curState;

			// cable has been removed, clear dialog
			if ((newState == eCS_Unplugged) || (newState == eCS_Disconnected))
			{
				CErrorHandling *pErrorHandling = CErrorHandling::GetInstance();
				if (pErrorHandling)
				{
					pErrorHandling->OnFatalError(CErrorHandling::eFE_EthernetCablePulled);
				}

				CWarningsManager *pWM = g_pGame->GetWarnings();
				if(pWM)
				{
					pWM->RemoveWarning("ChatRestricted");
				}
			}
		}

		pGameLobbyManager->m_isCableConnected = (eventData.pEthernetStateData->m_curState == eCS_Connected) ? true : false;
	}
}

void CGameLobbyManager::ChatRestrictedCallback(UCryLobbyEventData eventData, void *arg)
{
	SCryLobbyChatRestrictedData *pChatRestrictedData = eventData.pChatRestrictedData;
	if(pChatRestrictedData)
	{
		CryLog("[GameLobbyManager] ChatRestrictedCallback user %d isChatRestricted %d", pChatRestrictedData->m_user, pChatRestrictedData->m_chatRestricted);

		CGameLobbyManager *pGameLobbyManager = (CGameLobbyManager*)arg;
		CRY_ASSERT(pGameLobbyManager);
	
		uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();

		if(pChatRestrictedData->m_user == userIndex)
		{
			pGameLobbyManager->m_isChatRestricted = pChatRestrictedData->m_chatRestricted;
		}
	}
}

void CGameLobbyManager::Update( float dt )
{
	if (m_primaryLobby)
	{
		m_primaryLobby->Update(dt);
	}

	if (m_pendingPrimarySessionDelete)
	{
		if (m_primaryLobby->GetState() == eLS_None)
		{
			DoPendingDeleteSession(m_primaryLobby);
		}
		else
		{
			CryLog("CGameLobbyManager::Update() primary lobby deletion requested but it's no longer in the eLS_None state, aborting the delete");
		}
		m_pendingPrimarySessionDelete = false;
	}
}

//-------------------------------------------------------------------------
void CGameLobbyManager::LeaveGameSession(ELeavingSessionReason reason)
{
	CryLog("CGameLobbyManager::LeaveGameSession() reason=%i multiplayer %d", (int) reason, gEnv->bMultiplayer);
	// Tell the game lobby that we want to quit
	// Note: If we're leaving in a group (because the squad is quitting) then we need to do special behaviour:
	//					If we're the squad session host then we need to tell the rest of the squad to quit
	//					If we're the game session host then the rest of the squad has to quit before we do

	if(gEnv->bMultiplayer || reason == eLSR_SwitchGameType)
	{
		bool bNeedToLeaveSquadFirst = false;
		if (reason != eLSR_SquadNotInGame)
		{
			const ELobbyState lobbyState = m_primaryLobby->GetState();
			CSquadManager *pSquadManager = g_pGame->GetSquadManager();
			if (lobbyState == eLS_Game)
			{
				if (pSquadManager->HaveSquadMates())
				{
					if (pSquadManager->InCharge())
					{
						if (reason != eLSR_MenuLeaderTakeSquad)
						{
							bNeedToLeaveSquadFirst = true;
							pSquadManager->RequestLeaveSquadThenGame(reason);
						}
					}
					else
					{
						pSquadManager->RequestLeaveSquad();
					}
				}
			}
			else if (pSquadManager->HaveSquadMates() && !pSquadManager->InCharge())
			{
				pSquadManager->RequestLeaveSquad();
			}
		}

		if (!bNeedToLeaveSquadFirst)
		{
			m_primaryLobby->LeaveSession(true, (reason == eLSR_SwitchGameType) || (reason == eLSR_Menu));
		}
	}
}

//-------------------------------------------------------------------------
bool CGameLobbyManager::HaveActiveLobby(bool includeLeaving/*=true*/) const
{
	if (m_primaryLobby)
	{
		if ((includeLeaving) || (m_primaryLobby->GetState() != eLS_Leaving))
		{
			if (m_primaryLobby->GetState() != eLS_None)
			{
				return true;
			}
		}
	}
	return false;
}

//------------------------------------------------------------------------
void CGameLobbyManager::SetMultiplayer(const bool multiplayer)
{
	m_multiplayer = multiplayer;
	if(!multiplayer)
	{
		SetRankedGame(true);	//can't be a private game anymore
	}
}

//------------------------------------------------------------------------
void CGameLobbyManager::AddRankedGameListener(IRankedGameListener* pListener)
{
	CRY_ASSERT(pListener);

	stl::push_back_unique(m_rankedGameListeners, pListener);

	bool rankedGame = m_primaryLobby ? m_primaryLobby->IsRankedGame() : false;
	pListener->SetRankedGame(rankedGame);
}

//------------------------------------------------------------------------
void CGameLobbyManager::RemoveRankedGameListener(IRankedGameListener* pListener)
{
	stl::find_and_erase(m_rankedGameListeners, pListener);
}

//------------------------------------------------------------------------
void CGameLobbyManager::SetRankedGame(const bool rankedGame)
{
	if(m_rankedGameListeners.size())
	{
		TPrivateGameListenerVec::iterator iter = m_rankedGameListeners.begin();
		while (iter != m_rankedGameListeners.end())
		{
			(*iter)->SetRankedGame(rankedGame);
			++iter;
		}
	}
}

ECryLobbyError CGameLobbyManager::DoUserSignOut()
{
	CryLog("CGameLobbyManager::DoUserSignOut");
	ECryLobbyError error = eCLE_Success;

	if(m_signOutTaskID == CryLobbyInvalidTaskID)
	{
		ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
		ICryLobbyService *pLobbyService = pLobby ? pLobby->GetLobbyService() : NULL;

		if(pLobbyService)
		{
#if USE_CRYLOBBY_GAMESPY
			ICrySignIn* pSignIn = pLobbyService->GetSignIn();

			if ( pSignIn )
			{
				error = pSignIn->SignOutUser( g_pGame->GetExclusiveControllerDeviceIndex(), &m_signOutTaskID, UserSignoutCallback, this );

				if(error == eCLE_Success)
				{
					g_pGame->GetWarnings()->AddWarning("MyCrysisSigningOut", NULL);
				}
			}
#elif USE_BLAZE
			ICrysis3Lobby *pC3Lobby = pLobbyService->GetCrysis3Lobby();
			if (pC3Lobby)
			{
				error = pC3Lobby->Logout(g_pGame->GetExclusiveControllerDeviceIndex(), &m_signOutTaskID, UserSignoutCallback, this);
			}
#endif
		}
	}
	else
	{
		CryLog("  not starting signout task as we already have one in progress");
	}

	return error;
}

// static
void CGameLobbyManager::OnUserSignoutCallback( CryLobbyTaskID taskID, ECryLobbyError error, void *pArg )
{
	CryLog("UserSignoutCallback error %d", error);

	CGameLobbyManager *pLobbyMgr =(CGameLobbyManager*)pArg;

	if(pLobbyMgr && pLobbyMgr->m_signOutTaskID == taskID)
	{
		pLobbyMgr->m_signOutTaskID = CryLobbyInvalidTaskID;
		g_pGame->GetWarnings()->RemoveWarning("MyCrysisSigningOut");

		if (gEnv->bMultiplayer)
		{
			CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();
			if (pFlashFrontEnd)
			{
				pFlashFrontEnd->Execute(CFlashFrontEnd::eFECMD_switch_game, "singleplayer");
			}
		}
	}
}

#if USE_CRYLOBBY_GAMESPY
// static
void CGameLobbyManager::UserSignoutCallback(CryLobbyTaskID taskID, ECryLobbyError error, uint32 user, void *pArg)
{
	OnUserSignoutCallback(taskID, error, pArg);
}

#elif USE_BLAZE
// static
void CGameLobbyManager::UserSignoutCallback( CryLobbyTaskID taskID, ECryLobbyError error, void *pArg )
{
	OnUserSignoutCallback(taskID, error, pArg);
}
#endif

