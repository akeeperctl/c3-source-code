/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2009.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Session handler for squads (similar to parties from other popular online shooters)

-------------------------------------------------------------------------
History:
- 05:03:2010 : Created By Ben Parbury

*************************************************************************/

#include "StdAfx.h"
#include "SquadManager.h"

#include "TypeInfo_impl.h"

#include "Utility/CryWatch.h"
#include "Utility/StringUtils.h"
#include "Network/Lobby/GameLobby.h"
#include "Network/Lobby/GameLobbyManager.h"
#include "Network/GameNetworkUtils.h"
#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDUtils.h"
#include "HUD/ControllerButtons.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"
#include "FrontEnd/PadButtonsDisplay.h"
#include <IPlayerProfiles.h>
#include "PlayerProgression.h"
#include "DogTagProgression.h"
#include "PlaylistManager.h"
#include "Network/Lobby/GameBrowser.h"
#include "Network/FriendManager/GameFriendsMgr.h"
#include "DebugUtility/GameConnectionTracker.h"
#include "FrontEnd/Multiplayer/MatchInvitePopupWidget.h"

#define SQUADMGR_CREATE_SQUAD_RETRY_TIMER		10.f

#if USE_BLAZE
#include "ICrysis3Lobby.h"
#endif

static int sm_enable = 1;
static int sm_debug = 0;
static float sm_inviteJoinTimeout = 2.f;

//---------------------------------------
CSquadManager::CSquadManager() : REGISTER_GAME_MECHANISM(CSquadManager)
{
	m_squadPlaygroupHandle = CryPlaygroupInvalidHandle;
	m_currentGameSessionId = CrySessionInvalidID;
	m_requestedGameSessionId = CrySessionInvalidID;
	m_inviteSessionId = CrySessionInvalidID;
	m_nameList.Clear();
	m_squadLeader = false;
	m_isNewSquad = false;
	m_isNewSquadThisFrame = false;
	m_squadLeaderId = CryUserInvalidID;
	m_pendingKickUserId = CryUserInvalidID;
	m_leaderLobbyState = eLS_None;
	m_currentTaskId = CryLobbyInvalidTaskID;
	m_profanityTaskId = CryLobbyInvalidTaskID;
	m_bMultiplayerGame = false;
	m_pendingInvite = false;
	m_bSessionStarted = false;
	m_bGameSessionStarted = false;
	m_sessionIsInvalid = false;
	m_leavingSession = false;
	m_inviteJoiningTime = 0.f;
	m_joinSquadGameTime = 0.f;
	m_inPlaygroup = false;
	m_bLeaveGameAfterSquad = false;
	m_bSquadCreateFailed = false;
	m_bJoinFromInvite = false;
	m_squadStatus = eSS_Unknown;
	m_squadOpenState = eSOS_Public;
	m_gameType = eGT_None;
	EventListenerSquadEvent(ISquadEventListener::eSET_SquadStatusChanged);	// redundant

	m_joinByNameStr.clear();

	ICryLobby *pLobby = gEnv->pNetwork->GetLobby();

	pLobby->RegisterEventInterest(eCLSE_OnlineState, CSquadManager::OnlineCallback, this);

	// register for playgroup event interest
	pLobby->RegisterEventInterest( eCLSE_PlaygroupUserJoin, CSquadManager::JoinUserCallbackX, this); 
	pLobby->RegisterEventInterest( eCLSE_PlaygroupUserLeave, CSquadManager::LeaveUserCallbackX, this); 
	//pLobby->RegisterEventInterest( eCLSE_PlaygroupUserUpdate, CSquadManager::UpdateUserCallback, this);
	pLobby->RegisterEventInterest( eCLSE_PlaygroupClosed, CSquadManager::SessionClosedCallbackX, this);
	pLobby->RegisterEventInterest( eCLSE_KickedFromPlaygroup, CSquadManager::KickedFromPlaygroupCallback, this);
	pLobby->RegisterEventInterest( eCLSE_PlaygroupLeaderChanged, CSquadManager::LeaderChangedCallback, this );
	pLobby->RegisterEventInterest( eCLSE_PlaygroupUpdated, CSquadManager::PlaygroupUpdatedCallback, this );

#if !defined(_RELEASE)
	if (gEnv->pConsole)
	{
		REGISTER_CVAR(sm_enable, sm_enable, VF_CHEAT|VF_CHEAT_NOCHECK, CVARHELP("Enables and disables squad"));
		REGISTER_CVAR(sm_debug, 0, VF_CHEAT, CVARHELP("Enable squad manager debug watches and logs"));
		REGISTER_CVAR(sm_inviteJoinTimeout, sm_inviteJoinTimeout, VF_CHEAT, CVARHELP("Time to wait for squadmates to leave before following an invite"));
		REGISTER_COMMAND("sm_create", CmdCreate, VF_CHEAT, CVARHELP("Create a squad session"));
		REGISTER_COMMAND("sm_leave", CmdLeave, VF_CHEAT, CVARHELP("Leave a squad session"));
		REGISTER_COMMAND("sm_kick", CmdKick, VF_CHEAT, CVARHELP("Kick a player from the squad"));
		REGISTER_COMMAND("sm_joinuser", CmdJoin, VF_CHEAT, CVARHELP("Join a user's playgroup by supplied user name" ) );
		REGISTER_COMMAND("sm_setname", CmdSetName, VF_CHEAT, CVARHELP("Set a squad name"));
		REGISTER_COMMAND("sm_setopenstate", CmdSetOpenState, VF_CHEAT, CVARHELP("Set a squad name"));
	}
#endif
	if(gEnv->IsDedicated())
	{
		sm_enable = 0;
	}

	m_taskQueue.Init(TaskStartedCallback, this);
}

//---------------------------------------
void CSquadManager::RegisterSquadEventListener(ISquadEventListener *pListener)
{
	stl::push_back_unique(m_squadEventListeners, pListener);
}

//---------------------------------------
void CSquadManager::UnregisterSquadEventListener(ISquadEventListener *pListener)
{
	stl::find_and_erase(m_squadEventListeners, pListener);
}

//---------------------------------------
void CSquadManager::EventListenerSquaddieAdded(CryUserID userId)
{
	const size_t numListeners = m_squadEventListeners.size();
	for (size_t i = 0; i < numListeners; ++ i)
	{
		m_squadEventListeners[i]->AddedSquaddie(userId);
	}
}

//---------------------------------------
void CSquadManager::EventListenerSquaddieRemoved(CryUserID userId)
{
	const size_t numListeners = m_squadEventListeners.size();
	for (size_t i = 0; i < numListeners; ++ i)
	{
		m_squadEventListeners[i]->RemovedSquaddie(userId);
	}
}

//---------------------------------------
void CSquadManager::EventListenerSquaddieUpdated(CryUserID userId)
{
	const size_t numListeners = m_squadEventListeners.size();
	for (size_t i = 0; i < numListeners; ++ i)
	{
		m_squadEventListeners[i]->UpdatedSquaddie(userId);
	}
}

//---------------------------------------
void CSquadManager::EventListenerSquadLeaderChanged(CryUserID oldLeaderId, CryUserID newLeaderId)
{
	g_pGame->GetGameLobby()->OnSquadChanged();

	const size_t numListeners = m_squadEventListeners.size();
	for (size_t i = 0; i < numListeners; ++ i)
	{
		m_squadEventListeners[i]->SquadLeaderChanged(oldLeaderId, newLeaderId);
	}
}

//---------------------------------------
void CSquadManager::EventListenerSquadEvent(ISquadEventListener::ESquadEventType eventType)
{
	const size_t numListeners = m_squadEventListeners.size();
	for (size_t i = 0; i < numListeners; ++ i)
	{
		m_squadEventListeners[i]->SquadEvent(eventType);
	}
}

//---------------------------------------
void CSquadManager::EventListenerSquadNameChanged()
{
	// Have to call GetSquadName rather than passing it in because of PS3 chat restricted users
	const char *pSquadName = GetSquadName();
	const size_t numListeners = m_squadEventListeners.size();
	for (size_t i = 0; i < numListeners; ++ i)
	{
		m_squadEventListeners[i]->SquadNameChanged(pSquadName);
	}
}

//---------------------------------------
void CSquadManager::Enable(bool enable, bool allowCreate)
{
	if ( enable != ( !sm_enable ) )
	{
		return;
	}

	sm_enable = enable;

	CryLog("CSquadManager::Enable() enable='%s'", enable ? "true" : "false");
	if (enable)
	{
		if(!m_pendingInvite)
		{
			if(allowCreate)
			{
				if (m_bMultiplayerGame)
				{
					if(m_taskQueue.GetCurrentTask() != CLobbyTaskQueue::eST_Create)	
					{
						ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
						if (pLobby)
						{
							//with blaze squads don't need multiple sessions to be supported
							m_bSquadCreateFailed = false;
							m_taskQueue.AddTask(CLobbyTaskQueue::eST_Create, false);
						}
					} // task is not create squad
					else
					{
						CryLog("   squad create already in progress");
					}
				} // m_bMultiplayerGame
			} // allowCreate
		} // pendingInvite
	}
	else
	{
		DeleteSession();
	}
}

//---------------------------------------
CSquadManager::~CSquadManager()
{
	if (gEnv->pConsole)
	{
#if !defined(_RELEASE)
		gEnv->pConsole->UnregisterVariable("sm_enable", true);
		gEnv->pConsole->UnregisterVariable("sm_debug", true);
		gEnv->pConsole->UnregisterVariable("sm_inviteJoinTimeout", true);

		gEnv->pConsole->RemoveCommand("sm_leave");
		gEnv->pConsole->RemoveCommand("sm_kick");
		gEnv->pConsole->RemoveCommand("sm_joinuser");
		gEnv->pConsole->RemoveCommand("sm_setname");
#endif
	}

	ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
	pLobby->UnregisterEventInterest(eCLSE_OnlineState, CSquadManager::OnlineCallback, this);

	pLobby->UnregisterEventInterest(eCLSE_PlaygroupUserJoin, CSquadManager::JoinUserCallbackX, this);
	pLobby->UnregisterEventInterest(eCLSE_PlaygroupUserLeave, CSquadManager::LeaveUserCallbackX, this);
	//pLobby->UnregisterEventInterest(eCLSE_PlaygroupUserUpdate, CSquadManager::UpdateUserCallback, this);
	pLobby->UnregisterEventInterest(eCLSE_PlaygroupClosed, CSquadManager::SessionClosedCallbackX, this);
	pLobby->UnregisterEventInterest(eCLSE_KickedFromPlaygroup, CSquadManager::KickedFromPlaygroupCallback, this);
	pLobby->UnregisterEventInterest(eCLSE_PlaygroupLeaderChanged, CSquadManager::LeaderChangedCallback, this);
	pLobby->UnregisterEventInterest(eCLSE_PlaygroupUpdated, CSquadManager::PlaygroupUpdatedCallback, this );
}

//---------------------------------------
void CSquadManager::Update(float dt)
{
	if (sm_enable)
	{
#ifndef _RELEASE
		if (sm_debug > 0)
		{
			if (InSquad())
			{
				CryWatch("Squad");
				const int nameSize = m_nameList.Size();
				for(int i = 0; i < nameSize; i++)
				{
					CryWatch("\t%d - %s", i + 1, m_nameList.m_sessionNames[i].m_name);
				}
				CryWatch("Name = %s", m_squadName.c_str());
				const char *ppStatuses[] = { "eSS_Unknown", "eSS_Idle", "eSS_InLobby", "eSS_InGame", "eSS_MatchMaking" };
				CryWatch("Status = %d (%s)", (int)m_squadStatus, (int)m_squadStatus < ARRAY_COUNT(ppStatuses) ? ppStatuses[(int)m_squadStatus] : "INVALID");
			}
		}
#endif

		SPendingGameJoin *pPendingGameJoin = &m_pendingGameJoin;
		if(pPendingGameJoin->IsValid())
		{
			IGameFramework *pFramework = gEnv->pGame->GetIGameFramework();
			CFlashFrontEnd *pFFE = g_pGame->GetFlashMenu();
			if(!pFFE || (!pFramework->StartingGameContext() && !pFFE->IsFlashRenderingDuringLoad()))
			{
				CryLog("[squad]  calling delayed SquadJoinGame");
				SquadJoinGame(pPendingGameJoin->m_sessionID, pPendingGameJoin->m_isMatchmakingGame, pPendingGameJoin->m_playlistID, pPendingGameJoin->m_restrictRank, pPendingGameJoin->m_requireRank);
				pPendingGameJoin->Invalidate();
			}
		}

		if (m_inviteOrJoinUserId.IsValid() && (m_inviteJoiningTime > 0.f))
		{
			m_inviteJoiningTime -= dt;
			if (m_inviteJoiningTime <= 0.f)
			{
				JoinInvite();
			}
		}

		if (m_joinSquadGameTime > 0.f)
		{
			m_joinSquadGameTime -= dt;
			if (m_joinSquadGameTime <= 0.f)
			{
				if (HaveSquadMates() && !InCharge())
				{
					m_taskQueue.AddTask(CLobbyTaskQueue::eST_LookupGameByUser, true);
				}
			}
		}
	}

	// Have to do this block regardless of sm_enable since we could be trying to delete the squad as a result
	// of being disabled
	m_taskQueue.Update();

	// we will leave this set to true for a frame whenever we create or join a new squad.
	// this way all the users who JOIN can check that the join event is for a newSquad
	if (m_isNewSquadThisFrame)
	{
		CryLog("CSquadManager::Update() is setting m_isNewSquadThisFrame to false");
	}
	m_isNewSquadThisFrame=false;
}

//---------------------------------------
bool CSquadManager::IsSquadMateByUserId(CryUserID userId)
{
	bool result = false;

	if (InSquad() && userId.IsValid() && gEnv->pNetwork && gEnv->pNetwork->GetLobby())
	{
		SSessionNames *pNamesList = &m_nameList;
		const int numPlayers = pNamesList->Size();
		for (int i = 0; i < numPlayers; ++ i)
		{
			SSessionNames::SSessionName *pPlayer = &pNamesList->m_sessionNames[i];
			if (pPlayer->m_userId == userId)
			{
				result = true;
				break;
			}
		}
	}

	return result;
}

//---------------------------------------
void CSquadManager::GameSessionIdChanged(EGameSessionChange eventType, CrySessionID gameSessionId)
{
	CryLog("CSquadManager::GameSessionIdChanged() eventType=%i", (int) eventType);

	m_currentGameSessionId = gameSessionId;

	switch (eventType)
	{
	case eGSC_JoinedNewSession:
		{
			EventListenerSquadEvent(ISquadEventListener::eSET_JoinedNewSession);
		}
		break;
	case eGSC_LeftSession:
		{
			if (HaveSquadMates() && (!InCharge()) && (GameNetworkUtils::CompareCrySessionId(m_requestedGameSessionId, gameSessionId) == false))
			{
				CryLog("  left game session when we weren't expecting to, leaving the squad");
				DeleteSession();
				m_requestedGameSessionId = CrySessionInvalidID;
			}
		}
		break;
	}
}

//---------------------------------------
void CSquadManager::LocalUserDataUpdated()
{
	if (InSquad())
	{
		m_taskQueue.AddTask(CLobbyTaskQueue::eST_SetLocalUserData, false);
	}
}

//---------------------------------------
ECryLobbyError CSquadManager::DoUpdateLocalUserData(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId)
{
	//TODO use crysis3 lobby/playgroups to update data
	return eCLE_SuccessInvalidSession;
}

//---------------------------------------
bool CSquadManager::JoinGameSession(CrySessionID gameSessionId, bool bIsMatchmakingSession)
{
	bool bJoined = false;
	CryLog("CSquadManager::JoinGameSession(CrySessionID gameSessionId = %p)", gameSessionId.get());
	SSessionNames &playerList = m_nameList;
	if (playerList.Size() > 0)
	{
		SSessionNames::SSessionName &localPlayer = playerList.m_sessionNames[0];
		CGameLobby *pGameLobby = g_pGame->GetGameLobby();
		if (!pGameLobby->IsJoiningPlaygroupGame())
		{
			pGameLobby->SetMatchmakingGame(bIsMatchmakingSession);
			bJoined = pGameLobby->JoinServer( gameSessionId, "Squad Leader", false, true );

#if GAME_CONNECTION_TRACKER_ENABLED
			CGameConnectionTracker* pGameConnectionTracker = g_pGame->GetGameConnectionTracker();
			if(pGameConnectionTracker)
			{
				pGameConnectionTracker->SetCurrentConnectionMethod(eCM_SquadAlreadyInGame);
			}
#endif 

			if( bIsMatchmakingSession )
			{
				pGameLobby->InitGameMatchmaking();
			}
		}
	}
	return bJoined;
}

//---------------------------------------
ECryLobbyError CSquadManager::DoCreateSquad(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId)
{
	CryLog("CSquadManager::CreateSquad()");
	ECryLobbyError result = eCLE_ServiceNotSupported;

#if USE_BLAZE
	//use crysis3 lobby to create squad

	result = eCLE_NotInitialised;

	if( ICrysis3Playgroups* pPlaygroups = GetPlaygroupsComponent() )
	{
		result = pPlaygroups->CreatePlaygroup( "MyPlaygroup", SQUADMGR_MAX_SQUAD_SIZE, true, false, &taskId, &CSquadManager::CreateCallbackX, this );
	}
#endif //USE_BLAZE

	m_bSquadCreateFailed = (result != eCLE_Success);

	return result;
}

//static---------------------------------------
void CSquadManager::CreateCallbackX(CryLobbyTaskID taskID, ECryLobbyError error, CryPlaygroupHandle h, void* arg)
{
	CryLog("CSquadManager::CreateCallback(CryLobbyTaskID taskID, ECryLobbyError error = %d, void* arg)", (int)error);

	CSquadManager* pSquadManager = (CSquadManager*)arg;
	CRY_ASSERT(pSquadManager);

	if (pSquadManager->CallbackReceived(taskID, error))
	{
		pSquadManager->m_inPlaygroup = true;
		pSquadManager->m_squadPlaygroupHandle = h;
	
		pSquadManager->m_squadLeader = true;
		pSquadManager->m_isNewSquad = true;
		pSquadManager->m_isNewSquadThisFrame = true;

		IPlatformOS::TUserName name;
		if (!gEnv->pSystem->GetPlatformOS()->UserGetOnlineName(g_pGame->GetExclusiveControllerDeviceIndex(), name))
		{
			name = "UNKNOWN";
		}
		pSquadManager->m_squadName.clear();
		pSquadManager->UpdateSquadDisplayName();

		pSquadManager->EventListenerSquadNameChanged();

		pSquadManager->m_squadStatus = eSS_Unknown;
		pSquadManager->EventListenerSquadEvent(ISquadEventListener::eSET_SquadStatusChanged);

		ELobbyState lobbyState = g_pGame->GetGameLobby()->GetState();
		pSquadManager->OnLobbyStateChange(lobbyState);

		pSquadManager->OnSquadLeaderChanged();
		pSquadManager->EventListenerSquadEvent(ISquadEventListener::eSET_CreatedSquad);

		if (pSquadManager->m_bGameSessionStarted)
		{
			CryLog("  game session has already started, starting a SessionStart task");
			pSquadManager->m_taskQueue.AddTask(CLobbyTaskQueue::eST_SessionStart, false);
		}

		g_pGame->RefreshRichPresence();

		// we no longer delete sessions if they are in the process of being created
		// joined, so we need to clean up after them when the task has completed
		if(!sm_enable)
		{
			CryLog("   deleting created session. squad manager is no longer enabled");

			// this will clear out the task queue for us
			pSquadManager->DeleteSession();
		}

	}
	else if(error != eCLE_TimeOut)
	{
		if(gEnv->bMultiplayer)
		{
			pSquadManager->m_bSquadCreateFailed = true;
			CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
			EFlashFrontEndScreens screen = pFlashMenu != NULL && pFlashMenu->IsMenuActive(CFlashFrontEnd::eFlM_Menu) ? pFlashMenu->GetCurrentMenuScreen() : eFFES_unknown;
			if(screen != eFFES_main)	// main is the mp loader, anywhere else, we need to disconnect and return the game back to singleplayer
			{
				CErrorHandling *pErrorHandling = CErrorHandling::GetInstance();
				if (pErrorHandling)
				{
					pErrorHandling->OnFatalError(CErrorHandling::eFE_CannotCreateSquad);
				}
			}
		}
	}
}

//---------------------------------------
ECryLobbyError CSquadManager::DoJoinSquad(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId)
{
	ECryLobbyError result = eCLE_NotInitialised;
#if USE_BLAZE

	//use crysis3 lobby to join squad

	//standard join to an invite
	if( m_inviteOrJoinUserId != CryUserInvalidID )
	{
		CryLog("CSquadManager::JoinSquad(CryUserID inviteOrJoinUserId = %d)", (int)m_inviteOrJoinUserId.get() );
	
		uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex(); //pad number
	
		if( ICrysis3Playgroups* pPlaygroups = GetPlaygroupsComponent() )
		{
			result = pPlaygroups->JoinPlaygroup( &userIndex, m_inviteOrJoinUserId, &taskId, CSquadManager::JoinCallbackX, this );
		}
	}
	else
	{
		//check for join to a username
		if( ! m_joinByNameStr.empty() )
		{
			uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex(); //pad number

			if( ICrysis3Playgroups* pPlaygroups = GetPlaygroupsComponent() )
			{
				result = pPlaygroups->JoinPlaygroupByUsername( &userIndex, m_joinByNameStr.c_str(), &taskId, CSquadManager::JoinCallbackX, this );
			}
		}
	}

	if ((result != eCLE_Success) && (result != eCLE_TooManyTasks))
	{
		JoinSessionFinished(taskId, result);
	}

#endif //USE_BLAZE
	return result;
}

//---------------------------------------
void CSquadManager::JoinSessionFinished(CryLobbyTaskID taskID, ECryLobbyError error)
{
	if (CallbackReceived(taskID, error))
	{
		m_squadLeader = false;
		m_isNewSquad = true;
		m_isNewSquadThisFrame = true;

		CryLog("CSquadManager::JoinSessionFinished() setting m_isNewSquadThisFrame to true");

		CryLog("CSquadManager session joined");

		EventListenerSquadEvent(ISquadEventListener::eSET_JoinedSquad);

		m_inviteSessionId = CrySessionInvalidID;
		m_joinByNameStr.clear();
		m_squadStatus = eSS_Unknown;
		EventListenerSquadEvent(ISquadEventListener::eSET_SquadStatusChanged);
	
		g_pGame->RefreshRichPresence();

		if(!sm_enable || m_sessionIsInvalid)
		{
			CryLog("   deleting joined session sm_enable %d sessionIsInvalid %d", sm_enable, m_sessionIsInvalid);
			m_sessionIsInvalid = false;
			DeleteSession();
		}
		else
		{
			m_taskQueue.AddTask(CLobbyTaskQueue::eST_LookupGameByUser, false);
			m_taskQueue.AddTask(CLobbyTaskQueue::eST_Query, false);
		}
	}
	else if (error != eCLE_TimeOut)
	{
		// If we timed out then the task will be restarted, if we failed for any other reason we need to go back
		// to our own squad
		m_inviteSessionId = CrySessionInvalidID;
		m_taskQueue.AddTask(CLobbyTaskQueue::eST_Create, false);
		ReportError(error);
	}
	m_inviteOrJoinUserId = CryUserInvalidID;
}

//-------------------------------------------------------------------------
void CSquadManager::GetPlaygroupActiveGameCallback( CryLobbyTaskID taskID, ECryLobbyError error, CrySessionID sessID, SMatchMakeParams* params, void* arg )
{
	bool bInGame = false;

	CSquadManager* pThis = (CSquadManager*)arg;

	if (pThis->CallbackReceived(taskID, error))
	{
		if( sessID != CrySessionInvalidID )
		{
			ICryLobbyService *pLobbyService = gEnv->pNetwork->GetLobby()->GetLobbyService(eCLS_Online);
			if( pLobbyService )
			{
				bool matchmadeGame = false;
				int playlistID = 0; 
				int restrictRank = 0;
				int requireRank = 0;

				CPlaylistManager* pPlaylistManager = g_pGame->GetPlaylistManager();

				if( params->rules[ SMatchMakeParams::eMMR_Playlist ].bEnabled )
				{
					matchmadeGame = true;
					const SPlaylist* pPlaylist = pPlaylistManager->GetPlaylistByUniqueName( params->rules[ SMatchMakeParams::eMMR_Playlist ].pAttribute );
					if( pPlaylist )
					{
						playlistID = pPlaylist->id;
					}
				}

				if( params->rules[ SMatchMakeParams::eMMR_Variant].bEnabled )
				{
					int iVariant = atoi(params->rules[ SMatchMakeParams::eMMR_Variant ].pAttribute);
					const SGameVariant* pVariant = pPlaylistManager->GetVariant( iVariant );
					restrictRank = pVariant->m_restrictRank;
					requireRank = pVariant->m_requireRank;
				}

				CryLog( "Squad:: joining game w/params matchmade %d, playlist %d, minRk %d, maxRk %d", matchmadeGame, playlistID, requireRank, restrictRank );

				IGameFramework *pFramework = gEnv->pGame->GetIGameFramework();
				CFlashFrontEnd *pFFE = g_pGame->GetFlashMenu();
				if(!pFFE || (!pFramework->StartingGameContext() && !pFFE->IsFlashRenderingDuringLoad()))
				{	
					CryLog("[squad]  calling squad join game straight away");
					pThis->SquadJoinGame( sessID, matchmadeGame, playlistID, restrictRank, requireRank);
				}
				else
				{
					CryLog("[squad]  delaying squad join game call");
					pThis->m_pendingGameJoin.Set( sessID, matchmadeGame, playlistID, restrictRank, requireRank, true);
				}

				bInGame = true;
			}
		}
	}

	if (!bInGame)
	{
		CGameLobby *pGameLobby = g_pGame->GetGameLobby();
		if (pGameLobby->IsCurrentlyInSession())
		{
			pThis->m_requestedGameSessionId = CrySessionInvalidID;
			g_pGame->GetGameLobbyManager()->LeaveGameSession(CGameLobbyManager::eLSR_SquadNotInGame);
		}
	}
}

//static---------------------------------------
void CSquadManager::JoinCallbackX(CryLobbyTaskID taskID, ECryLobbyError error, CryPlaygroupHandle h, void* arg)
{
	CSquadManager* pSquadManager = (CSquadManager*)arg;
	CRY_ASSERT(pSquadManager);

	if (error == eCLE_Success)
	{
		pSquadManager->m_inPlaygroup = true;
		pSquadManager->m_squadPlaygroupHandle = h;
	}

	pSquadManager->JoinSessionFinished(taskID, error);
}

//---------------------------------------
ECryLobbyError CSquadManager::DoLeaveSquad(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId)
{
	CryLog("CSquadManager::LeaveSquad()");
	//use crysis3 lobby to leave squad
	ECryLobbyError result = eCLE_NotInitialised;

	if( ICrysis3Playgroups* pPlaygroups = GetPlaygroupsComponent() )
	{
		result = pPlaygroups->LeavePlaygroup( m_squadPlaygroupHandle, &taskId, CSquadManager::DeleteCallbackX, this);
	}

	if ((result != eCLE_Success) && (result != eCLE_TooManyTasks))
	{
		SquadSessionDeleted(result);
	}

	return result;
}

//---------------------------------------
void CSquadManager::CleanUpSession()
{
	EventListenerSquadEvent(ISquadEventListener::eSET_LeftSquad);

	// finish off the deletion...
	m_squadPlaygroupHandle = CryPlaygroupInvalidHandle;

	m_squadLeaderId = CryUserInvalidID;
	m_squadLeader = false;

	m_requestedGameSessionId = CrySessionInvalidID;
	m_bSessionStarted = false;

	CRY_ASSERT_MESSAGE(m_nameList.Size() <= 1, "[tlh] SANITY FAIL! i thought all remote connections should've been removed by the LeaveUserCallback by this point, so it should only be me in this list...? need rethink.");
	m_nameList.Clear();

	// Make sure we tell the GameLobby that we've left our current squad (need to do this after ensuring that the names list is empty
	OnSquadLeaderChanged();

	if (m_bLeaveGameAfterSquad)
	{
		g_pGame->GetGameLobbyManager()->LeaveGameSession(m_leaveGameReason);
		m_bLeaveGameAfterSquad = false;
	}
}

//----------------------------------------
void CSquadManager::SquadSessionDeleted(ECryLobbyError error)
{
	CryLog( "CSquadManager::SquadSessionDeleted error 0x%x", error );

	if (error != eCLE_TimeOut)
	{
		m_leavingSession = false;

		CleanUpSession();		// If we didn't timeout, cleanup (if something went wrong then we need to start from scratch)

		g_pGame->RefreshRichPresence();

		if (sm_enable)
		{
			if(!m_pendingInvite)
			{
				// ...now join the next session (if there's one set)
				if( m_inviteSessionId != CrySessionInvalidID || ( m_inviteOrJoinUserId != CryUserInvalidID ) || ( !m_joinByNameStr.empty() ) )
				{
					if (m_bJoinFromInvite)
					{
						m_taskQueue.AddTask(CLobbyTaskQueue::eST_Join, true);
					}
					else
					{
						m_taskQueue.AddTask(CLobbyTaskQueue::eST_LookupPlaygroupByUser, true);
					}
				}
				else
				{
					// ...else need to recreate our own squad session - shouldn't ever be not in a squad
					m_taskQueue.AddTask(CLobbyTaskQueue::eST_Create, false);
				}
			}
		}

	}
}

//static---------------------------------------
void CSquadManager::DeleteCallbackX(CryLobbyTaskID taskID, ECryLobbyError error, void* arg)
{

	CryLog("CSquadManager::DeleteCallback(CryLobbyTaskID taskID, ECryLobbyError error = %d, void* arg)", error);

	CSquadManager*  pSquadManager = (CSquadManager*) arg;
	CRY_ASSERT(pSquadManager);

	pSquadManager->m_squadPlaygroupHandle = CryPlaygroupInvalidHandle;
	pSquadManager->m_inPlaygroup = false;

	pSquadManager->CallbackReceived(taskID, error);
	pSquadManager->SquadSessionDeleted(error);
}

//---------------------------------------
void CSquadManager::JoinUsersSquad(CryUserID userId)
{
	CryLog("[Invite/Join] SquadManager::JoinUsersSquad (%s)", userId.get()->GetGUIDAsString().c_str());

#if USE_BLAZE
	if (!m_pendingInvite && !g_pGame->IsInviteInProgress() && (m_inviteOrJoinUserId != userId) && !IsSquadMateByUserId(userId)) // Don't join if an invite is pending
	{
		CryLog("  queuing");
		m_bJoinFromInvite = false;
		m_inviteOrJoinUserId = userId;
		RequestQueueJoinTask();
	}
#elif !defined(_RELEASE)
	CryLog("Function unsupported, requires BLAZE.");
#endif

}

//---------------------------------------
void CSquadManager::InviteAccepted(CryInviteID id)
{
	CryLog("[Invite] SquadManager::InviteAccepted");

	m_pendingInvite = false;
	m_bJoinFromInvite = true;
#if USE_BLAZE
	m_inviteOrJoinUserId = id;
#else
	m_inviteSessionId = id;
#endif

	RequestQueueJoinTask();
}

void CSquadManager::RequestQueueJoinTask()
{
	CLobbyTaskQueue::ESessionTask currentTask = m_taskQueue.GetCurrentTask();

	const CLobbyTaskQueue::ESessionTask taskType = (m_bJoinFromInvite ? CLobbyTaskQueue::eST_Join : CLobbyTaskQueue::eST_LookupPlaygroupByUser);

	if( ( m_squadPlaygroupHandle == CryPlaygroupInvalidHandle ) && (!m_taskQueue.HasTaskInProgress()))
	{
		m_taskQueue.Reset();
		m_taskQueue.AddTask(taskType, false);
	}
	else if (	(currentTask == CLobbyTaskQueue::eST_Create) || 
						(currentTask == CLobbyTaskQueue::eST_LookupPlaygroupByUser) || 
						(currentTask == CLobbyTaskQueue::eST_Join))
	{
		CryLog("[invite] currently %s a session , adding delete task for when done", (currentTask == CLobbyTaskQueue::eST_Create) ? "creating" : "joining");
		m_taskQueue.AddTask(CLobbyTaskQueue::eST_Delete, false);
		m_taskQueue.AddTask(taskType, false);
	}
	else
	{
		const int numMembers = m_nameList.Size();
		if (m_squadLeader && (numMembers > 1))
		{
			m_taskQueue.AddTask(CLobbyTaskQueue::eST_LookupUser, false);
			m_inviteJoiningTime = sm_inviteJoinTimeout;
		}
		else
		{
			JoinInvite();
		}
	}
}

//---------------------------------------
void CSquadManager::JoinInvite()
{
	m_inviteJoiningTime = 0.f;
	DeleteSession();
	if (m_bJoinFromInvite)
	{
		m_taskQueue.AddTask(CLobbyTaskQueue::eST_Join, true);
	}
	else
	{
		m_taskQueue.AddTask(CLobbyTaskQueue::eST_LookupPlaygroupByUser, true);
	}
}


//static---------------------------------------
void CSquadManager::JoinUserCallbackX(UCryLobbyEventData eventData, void* arg)
{
	CSquadManager* pSquadManager = (CSquadManager*)arg;
	CRY_ASSERT(pSquadManager);
	if(eventData.pPlaygroupUserData->playgroup == pSquadManager->m_squadPlaygroupHandle )
	{
		pSquadManager->JoinUser(&eventData.pPlaygroupUserData->data);
	}
}

//static---------------------------------------
void CSquadManager::LeaveUserCallbackX(UCryLobbyEventData eventData, void* arg)
{
	CSquadManager* pSquadManager = (CSquadManager*)arg;
	CRY_ASSERT(pSquadManager);
	if( eventData.pPlaygroupUserData->playgroup == pSquadManager->m_squadPlaygroupHandle )
	{
		pSquadManager->LeaveUser( &eventData.pPlaygroupUserData->data );
	}
}

//static---------------------------------------
void CSquadManager::OnlineCallback(UCryLobbyEventData eventData, void *arg)
{
	CryLog("CSquadManager::OnlineCallback(UCryLobbyEventData eventData, void *arg)");

	if(eventData.pOnlineStateData)
	{
		CSquadManager* pSquadManager = (CSquadManager*)arg;
		CRY_ASSERT(pSquadManager);

		const EOnlineState onlineState = eventData.pOnlineStateData->m_curState;
		uint32 user = eventData.pOnlineStateData->m_user;

		CryLog("    onlineState=%i, currentTask=%i", int(onlineState), int(pSquadManager->m_taskQueue.GetCurrentTask()));

		if(user == g_pGame->GetExclusiveControllerDeviceIndex())	// only do this for the game user
		{
			if (onlineState == eOS_SignedIn)
			{
				ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
				bool allowSquadCreate = (pSquadManager->m_bMultiplayerGame) && (sm_enable) && (pSquadManager->m_squadPlaygroupHandle == CryPlaygroupInvalidHandle);

				// ensure we can actually create a squad at this point in time
				if (allowSquadCreate)
				{
					CryLog("    finished signing in, calling CreateSquad()");
					pSquadManager->m_taskQueue.AddTask(CLobbyTaskQueue::eST_Create, false);
				}
			}
			else if (onlineState == eOS_SignedOut)
			{
				pSquadManager->DeleteSession();
				pSquadManager->Enable(false, false);
			}
		}
	}
}

//static--------------------------------------------
void CSquadManager::UpdateOfflineState(CSquadManager *pSquadManager)
{
	CryLog("[SquadManager] UpdateOflineState");

	if( pSquadManager->m_squadPlaygroupHandle != CryPlaygroupInvalidHandle )
	{
			CryLog("    signed out and not currently in a task");
			pSquadManager->CleanUpSession();
	}
}

//---------------------------------------
void CSquadManager::OnSquadLeaderChanged()
{
	//find the squad leader and remember them
	if( ICrysis3Playgroups* pPlaygroups = GetPlaygroupsComponent() )
	{
		if( m_squadPlaygroupHandle != CryPlaygroupInvalidHandle )
		{
			SCryMatchMakingConnectionUID leaderUID = pPlaygroups->GetLeaderConnectionUID( m_squadPlaygroupHandle );

			int leaderIdx = m_nameList.Find( leaderUID );
			if( leaderIdx != SSessionNames::k_unableToFind )
			{
				CryUserID leaderUserId = m_nameList.m_sessionNames[ leaderIdx ].m_userId;
				CRY_ASSERT_MESSAGE( leaderUserId.IsValid(), "Failed to find a valid hostUserId, probably attempting to use squads on a LAN!" );
				if( leaderUserId.IsValid() )
				{
					CryUserID squadLeaderIdWas=m_squadLeaderId;
					m_squadLeaderId = leaderUserId;
					ICrysis3Lobby *pC3Lobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby();
					if (pC3Lobby)
					{
						m_squadLeader = (pC3Lobby->GetCurrentUser() == leaderUserId);
						if (m_squadLeader)
						{
							m_taskQueue.AddTask(CLobbyTaskQueue::eST_Update, false);
						}
					}
					EventListenerSquadLeaderChanged( squadLeaderIdWas, leaderUserId  );
					m_isNewSquad = false;

					// We've entered a squad we were banned from, must have been invited.  Can remove the ban
					RemoveFromBannedList(leaderUserId);

					bool bChatRestricted = g_pGame->GetGameLobbyManager()->IsChatRestricted();

					if (bChatRestricted)
					{
						if (InCharge() && !m_squadName.empty())
						{
							SetSquadName("");		// Reset to default
						}

						UpdateSquadDisplayName();
					}
					else if (m_squadName.empty())
					{
						UpdateSquadDisplayName();
					}
				}
			}
			else
			{
				CryUserID squadLeaderWas=m_squadLeaderId;
				m_squadLeaderId = CryUserInvalidID;
				EventListenerSquadLeaderChanged( squadLeaderWas, CryUserInvalidID );
			}
		}
	}
}

//---------------------------------------
void CSquadManager::JoinUser(SCryUserInfoResult* user)
{
	CryLog("CSquadManager::JoinUser() user='%s'; m_isNewSquad=%d; m_isNewSquadThisFrame=%d", user->m_userName, m_isNewSquad, m_isNewSquadThisFrame);

	m_nameList.Insert(user->m_userID, user->m_conID, user->m_userName, user->m_userData, user->m_isDedicated);
	EventListenerSquaddieAdded(user->m_userID);

	if (!gEnv->IsDedicated() && !m_isNewSquadThisFrame)
	{
		CryUserID localUserId = CryUserInvalidID;
		if (gEnv->pNetwork->GetLobby()->GetLobbyService())
		{
			uint32 currentUserIndex = g_pGame->GetExclusiveControllerDeviceIndex();
			localUserId = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetUserID(currentUserIndex);
			if (localUserId.IsValid())
			{
				if (user->m_userID != localUserId)
				{
					CMatchInvitePopupWidget *pPopupWidget = g_pGame->GetWarnings()->GetMatchInvitePopup();
					pPopupWidget->AddPopupMessage(CHUDUtils::LocalizeString("@ui_squad_someone_joined_squad", user->m_userName));
				}
			}
		}
	}

	if(m_isNewSquad)
	{
		OnSquadLeaderChanged();
	}

	if(m_squadLeader)
	{
		// if we're the leader and we're on the variant screen, then refresh so
		// options are updated, (e.g. solo gets disabled if necessary)
		CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();
		if(pFlashFrontEnd != NULL && pFlashFrontEnd->GetCurrentMenuScreen() == eFFES_choose_variant)
		{
			pFlashFrontEnd->RefreshCurrentScreen();
		}

		m_taskQueue.AddTask(CLobbyTaskQueue::eST_Update, true);
		
		if (m_nameList.Size() == 2)
		{
			// If we've gained our first squad mate then we need to update the user data in the lobby so we can be team balanced together
			g_pGame->GetGameLobby()->OnSquadChanged();
		}
	}

	CGameLobby *pGameLobby = g_pGame->GetGameLobby();
	if (pGameLobby)
	{
		pGameLobby->RestartMatchMakingTask();
		pGameLobby->UpdateMuteAfterSquadChange();
	}
}

//---------------------------------------
void CSquadManager::UpdateUser(SCryUserInfoResult* user)
{
	CryLog("CSquadManager::UpdateUser(SCryUserInfoResult* user)");
	m_nameList.Update(user->m_userID, user->m_conID, user->m_userName, user->m_userData, user->m_isDedicated, false);

	EventListenerSquaddieUpdated(user->m_userID);
}

//---------------------------------------
void CSquadManager::LeaveUser(SCryUserInfoResult* user)
{
	CryLog("CSquadManager::LeaveUser(), user='%s'", user->m_userName);
	m_nameList.Remove(user->m_conID);
	EventListenerSquaddieRemoved(user->m_userID);

	if (!gEnv->IsDedicated())
	{
		CryUserID localUserId = CryUserInvalidID;
		if (gEnv->pNetwork->GetLobby()->GetLobbyService())
		{
			uint32 currentUserIndex = g_pGame->GetExclusiveControllerDeviceIndex();
			localUserId = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetUserID(currentUserIndex);
			if (localUserId.IsValid())
			{
				if (user->m_userID != localUserId)
				{
					CMatchInvitePopupWidget *pPopupWidget = g_pGame->GetWarnings()->GetMatchInvitePopup();
					pPopupWidget->AddPopupMessage(CHUDUtils::LocalizeString("@ui_squad_someone_left_squad", user->m_userName));
				}
			}
		}
	}

	if ((m_inviteSessionId != NULL) && (m_nameList.Size() == 1))
	{
		JoinInvite();
	}
	else if (m_squadLeader)
	{
		m_taskQueue.AddTask(CLobbyTaskQueue::eST_Update, true);

		if (m_nameList.Size() == 1)
		{
			// If we've lost our last squad mate then we need to update the user data in the lobby so we can be team balanced as an individual or clan member
			g_pGame->GetGameLobby()->OnSquadChanged();
		}
	}

	CGameLobby *pGameLobby = g_pGame->GetGameLobby();
	if (pGameLobby)
	{
		pGameLobby->UpdateMuteAfterSquadChange();
	}
}

//---------------------------------------
CryUserID CSquadManager::GetUserIDFromChannelID(int channelId)
{
	CryUserID userId = CryUserInvalidID;

	if (gEnv->pNetwork && gEnv->pNetwork->GetLobby())
	{
		if (ICryMatchMaking* pMatchMaking = gEnv->pNetwork->GetLobby()->GetMatchMaking())
		{
			SCryMatchMakingConnectionUID uid;
			uid.m_uid = channelId;
			SSessionNames::SSessionName *pSessionName = m_nameList.GetSessionName(uid, true);
			if (pSessionName)
			{
				userId = pSessionName->m_userId;
			}
		}
	}

#if !defined(_RELEASE)
	if (userId == CryUserInvalidID)
	{
		CryLog("Failed to get CryUserID for squad channel %d", channelId);
	}
#endif

	return userId;
}

//-------------------------------------------------------------------------
bool CSquadManager::GetSquadCommonDLCs(uint32 &commonDLCs)
{
	if(InSquad())
	{
		int numPlayers = m_nameList.Size();
		if(numPlayers)
		{
			commonDLCs = ~0;
			for (int i=0; i<numPlayers; ++i)
			{
				SSessionNames::SSessionName &player = m_nameList.m_sessionNames[i];
				commonDLCs &= player.m_userData[eLUD_LoadedDLCs];
			}
			return true;
		}
	}
	commonDLCs = 0;
	return false;
}

//-------------------------------------------------------------------------
void CSquadManager::TaskStartedCallback( CLobbyTaskQueue::ESessionTask task, void *pArg )
{
	CryLog("CSquadManager::TaskStartedCallback(task=%u)", task);
	INDENT_LOG_DURING_SCOPE();

	CSquadManager *pSquadManager = static_cast<CSquadManager*>(pArg);

	ECryLobbyError result = eCLE_ServiceNotSupported;
	bool bMatchMakingTaskStarted = false;
	CryLobbyTaskID taskId = CryLobbyInvalidTaskID;

	ICryLobby *pCryLobby = gEnv->pNetwork->GetLobby();
	if (pCryLobby != NULL && pCryLobby->GetLobbyService(eCLS_Online))
	{
		ICryMatchMaking *pMatchMaking = pCryLobby->GetLobbyService(eCLS_Online)->GetMatchMaking();
		if (pMatchMaking)
		{
			switch (task)
			{
			case CLobbyTaskQueue::eST_Create:
				if (sm_enable && (pSquadManager->m_squadPlaygroupHandle == CryPlaygroupInvalidHandle))
				{
					CryLog("    creating a squad");
					bMatchMakingTaskStarted = true;
					result = pSquadManager->DoCreateSquad(pMatchMaking, taskId);
					pSquadManager->m_inviteOrJoinUserId = CryUserInvalidID;
				}
				break;

			case CLobbyTaskQueue::eST_Join:
				if (sm_enable && (pSquadManager->m_inviteSessionId != CrySessionInvalidID || pSquadManager->m_inviteOrJoinUserId != CryUserInvalidID || !pSquadManager->m_joinByNameStr.empty() ) && (pSquadManager->m_squadPlaygroupHandle == CryPlaygroupInvalidHandle ))
				{
					CryLog("    joining a squad");
					bMatchMakingTaskStarted = true;
					result = pSquadManager->DoJoinSquad(pMatchMaking, taskId);
				}
				break;

			case CLobbyTaskQueue::eST_Delete:
				if (pSquadManager->m_inPlaygroup)
				{
					CryLog("    deleting current squad");
					bMatchMakingTaskStarted = true;
					result = pSquadManager->DoLeaveSquad(pMatchMaking, taskId);
				}
				else
				{
					pSquadManager->m_leavingSession = false;
				}
				break;

			case CLobbyTaskQueue::eST_SetLocalUserData:
				{
					if (sm_enable && (pSquadManager->m_squadPlaygroupHandle != CryPlaygroupInvalidHandle))
					{
						CryLog("    setting local user data");
						bMatchMakingTaskStarted = true;
						result = pSquadManager->DoUpdateLocalUserData(pMatchMaking, taskId);
					}
				}
				break;

			case CLobbyTaskQueue::eST_LookupGameByUser:
				{
					if (sm_enable && (pSquadManager->m_squadPlaygroupHandle != CryPlaygroupInvalidHandle))
					{
						if (ICryLobbyService *pLobbyService = gEnv->pLobby->GetLobbyService(eCLS_Online))
						{
							if (ICrysis3Lobby *pC3Lobby = pLobbyService->GetCrysis3Lobby())
							{
								if (ICrysis3MatchMaking *pC3MatchMaking = pC3Lobby->GetCrysis3MatchMaking())
								{
									CryLog("    checking for active game");
									bMatchMakingTaskStarted = true;
									result = pC3MatchMaking->FindSessionByUserID( pSquadManager->m_squadLeaderId, &taskId, &CSquadManager::GetPlaygroupActiveGameCallback, pSquadManager );
								}
							}
						}
					}
				}
				break;
			case CLobbyTaskQueue::eST_Update:
				{
					if (sm_enable && (pSquadManager->m_squadPlaygroupHandle != CryPlaygroupInvalidHandle) && pSquadManager->m_squadLeader)
					{
						if( ICrysis3Playgroups* pPlaygroup = pSquadManager->GetPlaygroupsComponent() )
						{
							CryLog("    setting squad attributes");
							bMatchMakingTaskStarted = true;
							SPlaygroupAttributes attributes;
							pSquadManager->WriteAttributes(attributes);
							result = pPlaygroup->SetAttributes(pSquadManager->m_squadPlaygroupHandle, &attributes, &taskId, &CSquadManager::SetAttributesCallback, pSquadManager);
						}
					}
				}
				break;
			case CLobbyTaskQueue::eST_Query:
				{
					if (sm_enable && (pSquadManager->m_squadPlaygroupHandle != CryPlaygroupInvalidHandle) && !pSquadManager->m_squadLeader)
					{
						if( ICrysis3Playgroups* pPlaygroup = pSquadManager->GetPlaygroupsComponent() )
						{
							CryLog("    getting squad attributes");
							bMatchMakingTaskStarted = true;
							result = pPlaygroup->GetAttributes(pSquadManager->m_squadPlaygroupHandle, &taskId, &CSquadManager::GetAttributesCallback, pSquadManager);
						}
					}
				}
				break;
			case CLobbyTaskQueue::eST_LookupUser:
				{
					if (sm_enable && pSquadManager->m_inviteOrJoinUserId.IsValid())
					{
						ICrysis3Lobby *pLobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby();
						if (pLobby)
						{
							ICrysis3Friends *pFriends = pLobby->GetCrysis3Friends();
							if (pFriends)
							{
								CryLog("    looking up user");
								bMatchMakingTaskStarted = true;
								result = pFriends->FriendsGetName(pSquadManager->m_inviteOrJoinUserId, &taskId, &CSquadManager::FriendsGetNameCallback, pSquadManager);
							}
						}
					}
				}
				break;
			case CLobbyTaskQueue::eST_LookupPlaygroupByUser:
				{
					if (sm_enable && (pSquadManager->m_squadPlaygroupHandle == CryPlaygroupInvalidHandle) && pSquadManager->m_inviteOrJoinUserId.IsValid())
					{
						if (ICrysis3Playgroups* pPlaygroup = pSquadManager->GetPlaygroupsComponent())
						{
#if USE_BLAZE
							bMatchMakingTaskStarted = true;
							result = pPlaygroup->GetPlaygroupDetailsByUsers(&pSquadManager->m_inviteOrJoinUserId, 1, &taskId, &CSquadManager::LookupPlaygroupByUserCallback, pSquadManager);
#endif
						}
					}
				}
				break;
			}
		}
	}

	if (bMatchMakingTaskStarted)
	{
		if (result == eCLE_Success)
		{
			pSquadManager->m_currentTaskId = taskId;
		}
		else if(result == eCLE_SuccessInvalidSession)
		{
			pSquadManager->m_taskQueue.TaskFinished();
		}
		else if (result == eCLE_TooManyTasks)
		{
			CryLog("  too many tasks, restarting next frame");
			pSquadManager->m_taskQueue.RestartTask();
		}
		else
		{
			ReportError(result);
			pSquadManager->m_taskQueue.TaskFinished();
		}
	}
	else
	{
		// Task failed to start
		CryLog("  ERROR: task failed to start, we're in an incorrect state sm_enable=%i, sessionStarted=%s",
			sm_enable, pSquadManager->m_bGameSessionStarted ? "true" : "false");

		pSquadManager->m_taskQueue.TaskFinished();
	}
}

//-------------------------------------------------------------------------
void CSquadManager::TaskFinished()
{
	CryLog("CSquadManager::TaskFinished() task=%u", m_taskQueue.GetCurrentTask());

	m_taskQueue.TaskFinished();
}

//static---------------------------------------
void CSquadManager::ReportError(ECryLobbyError error)
{
	CryLogAlways("CSquadManager::ReportError(ECryLobbyError error = %d)", error);

	if(error != eCLE_Success)
	{
		CFlashFrontEnd *menu = g_pGame->GetFlashMenu();
		if(menu)
		{
			if ((error != eCLE_UserNotSignedIn) &&
					(error != eCLE_InsufficientPrivileges) &&
					(error != eCLE_CableNotConnected) &&
					(error != eCLE_InternetDisabled))
			{
				CGameLobbyManager *pGameLobbyManager = g_pGame->GetGameLobbyManager();
				if (!pGameLobbyManager || pGameLobbyManager->IsCableConnected())
				{
					if (error == eCLE_UserNotInSession)
					{
						g_pGame->GetWarnings()->AddWarning("LobbyError", "@ui_menu_error_squad_not_found", NULL);
					}
					else if (error == eCLE_SessionFull)
					{
						g_pGame->GetWarnings()->AddWarning("LobbyError", "@ui_menu_error_squad_full", NULL);
					}
					else
					{
						CGameLobby::ShowErrorDialog(error, NULL, NULL, NULL);
					}
				}
			}
		}
	}
}

//-------------------------------------------------------------------------
bool CSquadManager::CallbackReceived( CryLobbyTaskID taskId, ECryLobbyError result )
{
	if (m_currentTaskId == taskId)
	{
		m_currentTaskId = CryLobbyInvalidTaskID;
	}
	else
	{
		CryLog("CSquadManager::CallbackReceived() received callback with an unexpected taskId=%d, expected=%d", taskId, m_currentTaskId);
	}

	if (result == eCLE_TimeOut)
	{
		if(sm_enable || m_taskQueue.GetCurrentTask() == CLobbyTaskQueue::eST_Delete)
		{
			CryLog("CSquadManager::CallbackReceived() task timed out, restarting");
			m_taskQueue.RestartTask();
		}
		else
		{
			CryLog("CSquadManager::CallbackReceived() task timed out, finishing as squad manager is disabled");
			m_taskQueue.TaskFinished();
		}
	}
	else
	{
		CLobbyTaskQueue::ESessionTask currentTask = m_taskQueue.GetCurrentTask();

		m_taskQueue.TaskFinished();

		// Don't show error messages on delete - the squad is always destroyed regardless
		if ((result != eCLE_Success) && (result != eCLE_SuccessInvalidSession) && (currentTask != CLobbyTaskQueue::eST_Delete) && ((result != eCLE_UserNotInSession) || (currentTask != CLobbyTaskQueue::eST_LookupGameByUser)))
		{
			CryLog("CSquadManager::CallbackReceived() task unsuccessful, result=%u", result);
			ReportError(result);
		}
	}

	return (result == eCLE_Success) || (result == eCLE_SuccessInvalidSession);
}

//-------------------------------------------------------------------------
void CSquadManager::SetMultiplayer( bool multiplayer )
{
	bool shouldBeEnabled = false;

	if (m_bMultiplayerGame != multiplayer)
	{
		m_bMultiplayerGame = multiplayer;
		if (multiplayer)
		{
			// Only enable if we're using online service
			ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
			if (pLobby)
			{
#if USE_BLAZE
				shouldBeEnabled = true;
#else
				const bool allowJoinMultipleSessions = pLobby->GetLobbyServiceFlag(eCLS_Online, eCLSF_AllowMultipleSessions);
				if (allowJoinMultipleSessions)
				{
					shouldBeEnabled = true;
				}
#endif //USE_BLAZE
			}
		}
	}

	Enable(shouldBeEnabled, false);
}

//-------------------------------------------------------------------------
void CSquadManager::TellMembersToLeaveGameSession()
{
	CryLog("CSquadManager::TellMembersToLeaveGameSession()");
	//SendSquadPacket(eGUPD_SquadLeaveGame);
}

//-------------------------------------------------------------------------
void CSquadManager::RequestLeaveSquad()
{
	CryLog("CSquadManager::RequestLeaveSquad()");
	DeleteSession();
}

#if !defined(_RELEASE)
//static---------------------------------------
void CSquadManager::CmdCreate(IConsoleCmdArgs* pCmdArgs)
{
	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	pSquadManager->m_taskQueue.AddTask(CLobbyTaskQueue::eST_Create, false);
}

//static---------------------------------------
void CSquadManager::CmdLeave(IConsoleCmdArgs* pCmdArgs)
{
	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	pSquadManager->DeleteSession();
}

//static---------------------------------------
void CSquadManager::CmdKick(IConsoleCmdArgs* pCmdArgs)
{
	if (pCmdArgs->GetArgCount() == 2)
	{
		const char *pPlayerName = pCmdArgs->GetArg(1);
		CSquadManager *pSquadManager = g_pGame->GetSquadManager();

		if (pSquadManager->m_squadLeader)
		{
			SSessionNames *pSessionNames = &pSquadManager->m_nameList;
			const int numMembers = pSessionNames->Size();
			for (int i = 0; i < numMembers; ++ i)
			{
				SSessionNames::SSessionName &player = pSessionNames->m_sessionNames[i];
				if (!stricmp(player.m_name, pPlayerName))
				{
					pSquadManager->KickPlayer(player.m_userId);
				}
			}
		}
		else
		{
			CryLog("Only the squad leader can kick players");
		}
	}
	else
	{
		CryLog("Invalid format, use 'sm_kick <playername>'");
	}
}

//static---------------------------------------
void CSquadManager::CmdJoin(IConsoleCmdArgs* pCmdArgs)
{
	if (pCmdArgs->GetArgCount() == 2)
	{
		const char *pPlayerName = pCmdArgs->GetArg(1);
		
		CSquadManager *pSquadManager = g_pGame->GetSquadManager();

		pSquadManager->m_joinByNameStr.Format( pPlayerName );
		pSquadManager->m_bJoinFromInvite = true;
		pSquadManager->RequestQueueJoinTask();
	}
	else
	{
		CryLog("Invalid format, use 'sm_join <playername>'");
	}
}

//static---------------------------------------
void CSquadManager::CmdSetName( IConsoleCmdArgs* pCmdArgs )
{
	int numArgs = pCmdArgs->GetArgCount();
	if (numArgs > 1)
	{
		CSquadManager *pSquadManager = g_pGame->GetSquadManager();
		if (pSquadManager)
		{
			string strName;
			for (int i = 1; i < numArgs; ++ i)
			{
				if (i != 1)
				{
					strName += " ";
				}
				strName += pCmdArgs->GetArg(i);
			}
			pSquadManager->SetSquadName(strName.c_str());
		}
	}
}

//static---------------------------------------
void CSquadManager::CmdSetOpenState( IConsoleCmdArgs* pCmdArgs )
{
	int numArgs = pCmdArgs->GetArgCount();
	if (numArgs > 1)
	{
		CSquadManager *pSquadManager = g_pGame->GetSquadManager();
		if (pSquadManager)
		{
			int iState = atoi(pCmdArgs->GetArg(1));
			if ((iState >= 0) && (iState < (int)eSOS_Last))
			{
				pSquadManager->SetSquadOpenState((ESquadOpenState)iState);
			}
		}
	}
}
#endif

//-------------------------------------------------------------------------
void CSquadManager::OnGameSessionStarted()
{
	m_bGameSessionStarted = true;
	m_taskQueue.AddTask(CLobbyTaskQueue::eST_SessionStart, false);
}

//-------------------------------------------------------------------------
void CSquadManager::OnGameSessionEnded()
{
	m_bGameSessionStarted = false;
	m_taskQueue.AddTask(CLobbyTaskQueue::eST_SessionEnd, false);
}

//-------------------------------------------------------------------------
void CSquadManager::DeleteSession()
{
	//TODO: not a session per-se with crysis3 lobby
	//want to instead leave our current playgroup (engine code should deal with releasing it if it is empty)
	//may not need to call this function at all with crysis3 loobyy

	CryLog("CSquadManager::DeleteSession()");

	// We want to leave the current session, clear/cancel any pending tasks that aren't related
	// to deleting the session

	CLobbyTaskQueue::ESessionTask currentTask = m_taskQueue.GetCurrentTask();

	// need to let create/join finish their tasks before deleting, or we can get the session
	// in a bad state, they will initiate delete session on completion if need be
	if(currentTask == CLobbyTaskQueue::eST_Create)
	{
		CryLog(" cannot delete session, currently creating");
		return;
	}

	// join session is marked as invalid so we don't stay with it 
	// upon completion
	if(currentTask == CLobbyTaskQueue::eST_Join)	
	{
		CryLog(" cannot delete session, currently joining");
		m_sessionIsInvalid = true;
		return;
	}

	m_pendingGameJoin.Invalidate();

	if( m_squadPlaygroupHandle != CryPlaygroupInvalidHandle )	// don't bother trying to add a delete if we're not already in a session
	{	
		m_leavingSession = true;

		CLobbyTaskQueue::ESessionTask firstRequiredTask = CLobbyTaskQueue::eST_Delete;
		if (m_bSessionStarted)
		{
			firstRequiredTask = CLobbyTaskQueue::eST_SessionEnd;
		}

		if (currentTask != firstRequiredTask)
		{
			if (m_currentTaskId != CryLobbyInvalidTaskID)
			{
				ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
				if (pLobby)
				{
					ICryLobbyService *pLobbyService = pLobby->GetLobbyService(eCLS_Online);
					if (pLobbyService)
					{
						ICryMatchMaking *pMatchMaking = pLobbyService->GetMatchMaking();
						if (pMatchMaking)
						{
							pMatchMaking->CancelTask(m_currentTaskId);
							m_currentTaskId = CryLobbyInvalidTaskID;
						}
					}
				}
			}
			m_taskQueue.Reset();

			if (m_bSessionStarted)
			{
				m_taskQueue.AddTask(CLobbyTaskQueue::eST_SessionEnd, false);
			}
			m_taskQueue.AddTask(CLobbyTaskQueue::eST_Delete, false);
		}
		else
		{
			m_taskQueue.ClearNotStartedTasks();
			// We're already doing the first required task, if this task is a eST_SessionEnd then we need
			// to follow it with a eST_Delete
			if (firstRequiredTask == CLobbyTaskQueue::eST_SessionEnd)
			{
				m_taskQueue.AddTask(CLobbyTaskQueue::eST_Delete, false);
			}
		}
	}
}

//-------------------------------------------------------------------------
void CSquadManager::SessionClosedCallbackX( UCryLobbyEventData eventData, void *userParam )
{
	CSquadManager *pSquadManager = static_cast<CSquadManager*>(userParam);
	CRY_ASSERT(pSquadManager);
	if (pSquadManager)
	{
		SCryLobbyPlaygroupEventData *pEventData = eventData.pPlaygroupEventData;

		if( (pSquadManager->m_squadPlaygroupHandle == pEventData->playgroup) && (pEventData->playgroup != CryPlaygroupInvalidHandle) )
		{
			CryLog("CSquadManager::SessionClosedCallback() received SessionClosed event, leaving session");
			pSquadManager->SquadSessionDeleted(eCLE_Success);
		}
	}	
}

//-------------------------------------------------------------------------
void CSquadManager::KickedFromPlaygroupCallback( UCryLobbyEventData eventData, void *userParam )
{
	CSquadManager *pSquadManager = static_cast<CSquadManager*>(userParam);
	CRY_ASSERT(pSquadManager);
	if (pSquadManager)
	{
		SCryLobbyPlaygroupEventData *pEventData = eventData.pPlaygroupEventData;

		if( (pSquadManager->m_squadPlaygroupHandle == pEventData->playgroup) && (pEventData->playgroup != CryPlaygroupInvalidHandle) )
		{
			CryLog("CSquadManager::KickedFromPlaygroupCallback() received KickedFromPlaygroup event, leaving session");

			IPlayerProfileManager *pPlayerProfileManager = g_pGame->GetIGameFramework()->GetIPlayerProfileManager();
			if (pPlayerProfileManager)
			{
				const char *pCurrentUser = pPlayerProfileManager->GetCurrentUser();
				if (strcmp(pSquadManager->m_kickedUsername.c_str(), pCurrentUser))
				{
					pSquadManager->m_kickedPlaygroups.clear();
					pSquadManager->m_kickedUsername = pCurrentUser;
				}
			}

			CTimeValue now = gEnv->pTimer->GetFrameStartTime();
			SKickedPlaygroup playgroup;
			playgroup.m_leaderId = pSquadManager->m_squadLeaderId;
			playgroup.m_timeKicked = now;

			const int numKickedSessions = pSquadManager->m_kickedPlaygroups.size();
			if (numKickedSessions < SQUADMGR_NUM_STORED_KICKED_SESSION)
			{
				pSquadManager->m_kickedPlaygroups.push_back(playgroup);
			}
			else
			{
				int slotToUse = 0;
				CTimeValue oldestTime = now;
				for (int i = 0; i < numKickedSessions; ++ i)
				{
					if (pSquadManager->m_kickedPlaygroups[i].m_timeKicked < oldestTime)
					{
						oldestTime = pSquadManager->m_kickedPlaygroups[i].m_timeKicked;
						slotToUse = i;
					}
				}

				pSquadManager->m_kickedPlaygroups[slotToUse] = playgroup;
			}

			if (!pSquadManager->m_leavingSession)
			{
				if (!gEnv->IsDedicated())
				{
					CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();
					bool isInFrontend = (!pFlashFrontEnd->IsGameActive() && pFlashFrontEnd->IsMenuActive(CFlashFrontEnd::eFlM_Menu));

					if (isInFrontend)
					{
						g_pGame->GetWarnings()->AddWarning("KickedFromSquad", NULL);
					}
					else
					{
						CMatchInvitePopupWidget *pPopupWidget = g_pGame->GetWarnings()->GetMatchInvitePopup();
						pPopupWidget->AddPopupMessage(CHUDUtils::LocalizeString("@ui_kicked_from_squad"));
					}
				}
			}
			pSquadManager->SquadSessionDeleted(eCLE_Success);

			CGameLobby *pGameLobby = g_pGame->GetGameLobby();
			if (pGameLobby != NULL && pGameLobby->IsPrivateGame())
			{
				g_pGame->GetGameLobbyManager()->LeaveGameSession(CGameLobbyManager::eLSR_KickedFromSquad);
			}
		}
	}	
}

//-------------------------------------------------------------------------
void CSquadManager::LeaderChangedCallback( UCryLobbyEventData, void* pArg )
{
	CSquadManager *pSquadManager = static_cast<CSquadManager*>(pArg);
	if (pSquadManager)
	{
		pSquadManager->OnSquadLeaderChanged();
	}
}

//-------------------------------------------------------------------------
bool CSquadManager::SquadsSupported()
{
	CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
	bool result = true;

	if(pPlaylistManager)
	{
		int activeVariant = pPlaylistManager->GetActiveVariantIndex();
		if(activeVariant >= 0)
		{
			const SGameVariant *pGameVariant = pPlaylistManager->GetVariant(activeVariant);
			if(pGameVariant)
			{
				result = pGameVariant->m_allowSquads;
			}
		}
	}

	return result;
}

//-------------------------------------------------------------------------
void CSquadManager::KickPlayer( CryUserID userId )
{
	if (m_squadLeader)
	{
		if (!(m_squadLeaderId == userId))		// CryUserID doesn't support !=  :-(
		{
			int index = m_nameList.FindByUserId(userId);
			if (index != SSessionNames::k_unableToFind)
			{
				SSessionNames::SSessionName &player = m_nameList.m_sessionNames[index];
				m_pendingKickUserId = player.m_userId;
				CryLog("CSquadManager::KickPlayer() requested kick '%s' uid=%u", player.m_name, player.m_conId.m_uid);
				g_pGame->GetWarnings()->AddWarning("KickPlayerFromSquad", player.m_name, this);
			}
		}
	}
}

//-------------------------------------------------------------------------
bool CSquadManager::AllowedToJoinPlaygroup(CryUserID leaderId)
{
	IPlayerProfileManager *pPlayerProfileManager = g_pGame->GetIGameFramework()->GetIPlayerProfileManager();
	if (pPlayerProfileManager)
	{
		const char *pCurrentUser = pPlayerProfileManager->GetCurrentUser();
		if (strcmp(pCurrentUser, m_kickedUsername.c_str()))
		{
			// If the user has changed since our banned list was created, allow the join
			// Note: The list will be reset when we're next kicked, by resetting it here we stop the user
			// just logging out and back in again to bypass the ban
			return true;
		}
	}
	
	const int numKickedSessions = m_kickedPlaygroups.size();
	for (int i = 0; i < numKickedSessions; ++ i)
	{
		if (m_kickedPlaygroups[i].m_leaderId == leaderId)
		{
			CTimeValue now = gEnv->pTimer->GetFrameStartTime();
			float timeDiff = (now - m_kickedPlaygroups[i].m_timeKicked).GetSeconds();

			if (timeDiff < 1800.f)		// 30 mins
			{
				return false;
			}
		}
	}

	return true;
}

//-------------------------------------------------------------------------
void CSquadManager::RemoveFromBannedList(CryUserID leaderId)
{
	const int numKickedSessions = m_kickedPlaygroups.size();
	for (int i = 0; i < numKickedSessions; ++ i)
	{
		if (m_kickedPlaygroups[i].m_leaderId == leaderId)
		{
			m_kickedPlaygroups.removeAt(i);
			break;
		}
	}
}

//-------------------------------------------------------------------------
bool CSquadManager::OnWarningReturn( THUDWarningId id, const char* returnValue )
{
	if (id == g_pGame->GetWarnings()->GetWarningId("KickPlayerFromSquad"))
	{
		if (!stricmp(returnValue, "yes"))
		{
			int index = m_nameList.FindByUserId(m_pendingKickUserId);
			if (index != SSessionNames::k_unableToFind)
			{
				SSessionNames::SSessionName &player = m_nameList.m_sessionNames[index];
				CryLog("CSquadManager::KickPlayer() kick confirmed for '%s' uid=%u", player.m_name, player.m_conId.m_uid);
				ICrysis3Playgroups *pPlaygroups = GetPlaygroupsComponent();
				pPlaygroups->KickMemberFromPlaygroup(m_squadPlaygroupHandle, player.m_userId, NULL, NULL, NULL);

				if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
				{
					pPadButtonDisplay->RemoveTemporaryButton("y");
				}
			}
		}
		m_pendingKickUserId = CryUserInvalidID;
	}

	return true;
}

//-------------------------------------------------------------------------
bool CSquadManager::IsEnabled()
{
	return sm_enable != 0;
}

//-------------------------------------------------------------------------
void CSquadManager::SquadJoinGame(CrySessionID sessionID, bool isMatchmakingGame, uint32 playlistID, int restrictRank, int requireRank)
{
	CryLog("SquadJoinGame isMatchmakingGame %d, playlistID %d, restrictRank %d requireRank %d", isMatchmakingGame, playlistID, restrictRank, requireRank);
	
	m_requestedGameSessionId = sessionID;

	CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance();

	const int  displayRank = (pPlayerProgression ? pPlayerProgression->GetData(EPP_DisplayRank) : 0);
	const int  reincarnations = (pPlayerProgression ? pPlayerProgression->GetData(EPP_Reincarnate) : 0);
	const char*  pWarning = NULL;  // a NULL warning means allowed to join
	if (displayRank)
	{
	 	pWarning = ((!pWarning && restrictRank && ((displayRank > restrictRank) || (reincarnations > 0))) ? "RankTooHigh" : pWarning);
	 	pWarning = ((!pWarning && requireRank && ((displayRank < requireRank) && (reincarnations == 0))) ? "RankTooLow" : pWarning);
	}

	if (!pWarning)	
	{
		if (JoinGameSession(m_requestedGameSessionId, isMatchmakingGame))
		{
			if (isMatchmakingGame)
			{
				g_pGame->GetPlaylistManager()->ChoosePlaylistById(playlistID);
			}

			CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();
			if (pFlashFrontEnd)
			{
				pFlashFrontEnd->ClearPendingChangedSettings();
			}
		}
	}
	else
	{
		CRY_ASSERT(pWarning);
		CryLog("  my rank (%d) out of variant rank range (%d to %d), leaving squad with warning \"%s\"", displayRank, requireRank, restrictRank, pWarning);
		RequestLeaveSquad();
		g_pGame->GetWarnings()->AddWarning(pWarning, NULL);		
	}
}

ICrysis3Playgroups* CSquadManager::GetPlaygroupsComponent()
{
	if( ICryLobbyService* pLobbyService = gEnv->pLobby->GetLobbyService( eCLS_Online ) )
	{
		if( ICrysis3Lobby* pC3Lobby = pLobbyService->GetCrysis3Lobby() )
		{
			return pC3Lobby->GetPlaygroups();
		}
	}

	return NULL;
}

void CSquadManager::RequestLeaveSquadThenGame(CGameLobbyManager::ELeavingSessionReason reason)
{
	m_bLeaveGameAfterSquad = true;
	m_leaveGameReason = reason;
	RequestLeaveSquad();
}

void CSquadManager::LeavingSessionWithSquad()
{
	m_requestedGameSessionId = CrySessionInvalidID;
}

void CSquadManager::PlaygroupUpdatedCallback( UCryLobbyEventData, void* pArg )
{
	CSquadManager* pThis = (CSquadManager*) pArg;
	if (!pThis->m_squadLeader)
	{
		pThis->m_taskQueue.AddTask(CLobbyTaskQueue::eST_Query, false);
	}
}

void CSquadManager::OnLobbyStateChange( ELobbyState newState )
{
	if (m_squadLeader)
	{
		ESquadStatus status = m_squadStatus;

		if (newState == eLS_FindGame)
		{
			status = eSS_MatchMaking;
		}
		else if (newState == eLS_None)
		{
			status = eSS_Idle;
		}
		else if (newState == eLS_Game)
		{
			status = eSS_InGame;
		}
		else
		{
			status = eSS_InLobby;
		}

		if (status != m_squadStatus)
		{
			m_squadStatus = status;
			EventListenerSquadEvent(ISquadEventListener::eSET_SquadStatusChanged);
			m_taskQueue.AddTask(CLobbyTaskQueue::eST_Update, false);
		}
	}
}

void CSquadManager::SetAttributesCallback( CryLobbyTaskID taskID, ECryLobbyError error, void* arg )
{
	CSquadManager* pThis = (CSquadManager*)arg;
	pThis->CallbackReceived(taskID, error);
}

void CSquadManager::GetAttributesCallback( CryLobbyTaskID taskID, ECryLobbyError error, CryPlaygroupHandle h, SPlaygroupAttributes *pAttributes, void* arg )
{
	CSquadManager *pThis = (CSquadManager*)arg;
	if (pThis->CallbackReceived(taskID, error))
	{
		pThis->ReadAttributes(*pAttributes);
	}
}

void CSquadManager::WriteAttributes( SPlaygroupAttributes &outAttributes ) const
{
	outAttributes.numAttributes = 7;
	strcpy(outAttributes.attributes[0].strName, PLAYGROUP_STATUS_ATTRIBUTE);
	cry_sprintf(outAttributes.attributes[0].strAttribute, IC3_PLAYGROUP_MAX_ATTRIBUTE_LENGTH, "%d", (int) m_squadStatus);

	strcpy(outAttributes.attributes[1].strName, PLAYGROUP_NAME_ATTRIBUTE);
	cry_sprintf(outAttributes.attributes[1].strAttribute, IC3_PLAYGROUP_MAX_ATTRIBUTE_LENGTH, "%s", m_squadName.c_str());

	strcpy(outAttributes.attributes[2].strName, PLAYGROUP_MEMBERS_ATTRIBUTE);
	cry_sprintf(outAttributes.attributes[2].strAttribute, IC3_PLAYGROUP_MAX_ATTRIBUTE_LENGTH, "%d", m_nameList.Size());

	strcpy(outAttributes.attributes[3].strName, PLAYGROUP_INVITES_ATTRIBUTE);
	strcpy(outAttributes.attributes[3].strAttribute, m_joinByNameStr.c_str());
	outAttributes.attributes[3].strAttribute[IC3_PLAYGROUP_MAX_ATTRIBUTE_LENGTH - 1] = '\0';

	strcpy(outAttributes.attributes[4].strName, PLAYGROUP_OPEN_STATUS_ATTRIBUTE);
	cry_sprintf(outAttributes.attributes[4].strAttribute, IC3_PLAYGROUP_MAX_ATTRIBUTE_LENGTH, "%d", (int) GetSquadOpenState());

	strcpy(outAttributes.attributes[5].strName, PLAYGROUP_GAME_TYPE_ATTRIBUTE);
	cry_sprintf(outAttributes.attributes[5].strAttribute, IC3_PLAYGROUP_MAX_ATTRIBUTE_LENGTH, "%d", (int) GetGameType());

	const char *pLeaderName = "";
	int leaderIdx = m_nameList.FindByUserId(m_squadLeaderId);
	if (leaderIdx != SSessionNames::k_unableToFind)
	{
		pLeaderName = m_nameList.m_sessionNames[leaderIdx].m_name;
	}

	strcpy(outAttributes.attributes[6].strName, PLAYGROUP_LEADER_ATTRIBUTE);
	cry_sprintf(outAttributes.attributes[6].strAttribute, IC3_PLAYGROUP_MAX_ATTRIBUTE_LENGTH, "%s", pLeaderName);
}

void CSquadManager::ReadAttributes( const SPlaygroupAttributes &attributes )
{
	CryLog("CSquadManager::ReadAttributes()");
	for (int i = 0; i < attributes.numAttributes; ++ i)
	{
		if (!strcmp(attributes.attributes[i].strName, PLAYGROUP_STATUS_ATTRIBUTE))
		{
			ESquadStatus status = (ESquadStatus) atoi(attributes.attributes[i].strAttribute);
			if (m_squadStatus != status)
			{
				m_squadStatus = status;
				EventListenerSquadEvent(ISquadEventListener::eSET_SquadStatusChanged);

				if ((status == eSS_InGame) || (status == eSS_InLobby))
				{
					// Wait 2 seconds for a notification that we're already following before attempting to do it ourselves
					m_joinSquadGameTime = 2.f;
				}
			}
			CryLog("  status=%d", status);
		}
		else if (!strcmp(attributes.attributes[i].strName, PLAYGROUP_NAME_ATTRIBUTE))
		{
			if (strcmp(m_squadName.c_str(), attributes.attributes[i].strAttribute))
			{
				m_squadName = attributes.attributes[i].strAttribute;
				UpdateSquadDisplayName();
			}
			CryLog("  name=%s", m_squadName.c_str());
		}
		else if (!strcmp(attributes.attributes[i].strName, PLAYGROUP_INVITES_ATTRIBUTE))
		{
			CryLog("  invited=%s", attributes.attributes[i].strAttribute);
			if ((attributes.attributes[i].strAttribute[0] != '\0') && m_joinByNameStr.empty())
			{
				m_joinByNameStr = attributes.attributes[i].strAttribute;
				m_bJoinFromInvite = true;
				JoinInvite();
			}
		}
		else if (!strcmp(attributes.attributes[i].strName, PLAYGROUP_OPEN_STATUS_ATTRIBUTE))
		{
			int status = atoi(attributes.attributes[i].strAttribute);
			m_squadOpenState = (ESquadOpenState) status;
			EventListenerSquadEvent(ISquadEventListener::eSET_SquadOpenStateChanged);
			CryLog("  open status=%d", status);
		}
		else if (!strcmp(attributes.attributes[i].strName, PLAYGROUP_GAME_TYPE_ATTRIBUTE))
		{
			int status = atoi(attributes.attributes[i].strAttribute);
			m_gameType = (EGameType) status;
			CryLog("  game type=%d", status);
		}
	}
}

void CSquadManager::SetSquadName( const char *pName )
{
	if (InCharge() && (m_squadPlaygroupHandle != CryPlaygroupInvalidHandle))
	{
		CryLog("CSquadManager::SetSquadName() pName=%s", pName);
		
#if USE_CRYLOBBY_GAMESPY_PROFANITY_FILTER || USE_BLAZE
		if (m_profanityTaskId == CryLobbyInvalidTaskID)
		{
			ICryLobby* pLobby = gEnv->pNetwork->GetLobby();
			ICryLobbyService*	pLobbyService = pLobby->GetLobbyService(eCLS_Online);
			ECryLobbyError error = pLobbyService->CheckProfanity(pName, &m_profanityTaskId, &CSquadManager::SquadNameProfanityCheckCallback, this);
			if (error != eCLE_Success)
			{
				m_profanityTaskId = CryLobbyInvalidTaskID;
			}
		}
		else
		{
			m_requestedSquadName = pName;
		}
#else
		SquadNameProfanityCheckCallback(CryLobbyInvalidTaskID, eCLE_Success, pName, false, this);
#endif
	}
}

void CSquadManager::SquadNameProfanityCheckCallback( CryLobbyTaskID taskID, ECryLobbyError error, const char* pString, bool isProfanity, void* pArg )
{
	CSquadManager *pThis = (CSquadManager*) pArg;
	pThis->m_profanityTaskId = CryLobbyInvalidTaskID;
	if (pThis->m_requestedSquadName.empty())
	{
		if (error == eCLE_Success)
		{
			pThis->m_squadName = pString;
			pThis->m_taskQueue.AddTask(CLobbyTaskQueue::eST_Update, true);

			pThis->UpdateSquadDisplayName();
		}
	}
	else
	{
		pThis->SetSquadName(pThis->m_requestedSquadName.c_str());
		pThis->m_requestedSquadName.clear();
	}
}

const char *CSquadManager::GetSquadName()
{
	return m_displaySquadName.c_str();
}

const bool CSquadManager::IsSquadSplitAcrossTeams() const
{
	int team = -1; 
	if(m_nameList.Size() > 0)
	{
		CGameRules* pGameRules = g_pGame->GetGameRules();
		if(pGameRules)
		{
			uint8 numSquaddies = static_cast<uint8>(m_nameList.m_sessionNames.size()); 
			for (unsigned int i = 0; i < numSquaddies; ++i)
			{
				const SSessionNames::SSessionName &squadSessionName = m_nameList.m_sessionNames[i];
				if(squadSessionName.m_bFullyConnected)
				{
					if(team == -1)
					{
						// first member, set team
						team = squadSessionName.m_teamId;
					}
					else if(squadSessionName.m_teamId != team)
					{
						return true;
					}
				}
			}
		}
	}
	return false;
}

void CSquadManager::FriendsGetNameCallback( CryLobbyTaskID taskID, ECryLobbyError error, SFriendInfo* pInfo, uint32 numUserIDs, void* pCbArg )
{
	CSquadManager *pThis = (CSquadManager*) pCbArg;
	if (pThis->CallbackReceived(taskID, error) && (numUserIDs == 1))
	{
		pThis->m_joinByNameStr = pInfo->name;
		pThis->m_taskQueue.AddTask(CLobbyTaskQueue::eST_Update, false);
	}
	else
	{
		pThis->JoinInvite();
	}
}

void CSquadManager::SetSquadOpenState( ESquadOpenState newState )
{
	if (InCharge() && (m_squadPlaygroupHandle != CryPlaygroupInvalidHandle) && (newState != m_squadOpenState) && (m_gameType != eGT_Private))
	{
		CryLog("CSquadManager::SetSquadOpenState() oldState=%d; newState=%d", m_squadOpenState, newState);

		m_squadOpenState = newState;
		m_taskQueue.AddTask(CLobbyTaskQueue::eST_Update, true);

		EventListenerSquadEvent(ISquadEventListener::eSET_SquadOpenStateChanged);
	}
}

void CSquadManager::SetGameType(EGameType gameType)
{
	CryLog("CSquadManager::SetGameType() gameType=%d", gameType);
	if (m_gameType != gameType)
	{
		bool bOpenStateChanged = (m_gameType == eGT_Private) || (gameType == eGT_Private);

		m_gameType = gameType;
		if (InCharge() && (m_squadPlaygroupHandle != CryPlaygroupInvalidHandle))
		{
			m_taskQueue.AddTask(CLobbyTaskQueue::eST_Update, true);

			if (bOpenStateChanged)
			{
				EventListenerSquadEvent(ISquadEventListener::eSET_SquadOpenStateChanged);
			}
		}
	}
}

void CSquadManager::LookupPlaygroupByUserCallback( CryLobbyTaskID taskID, ECryLobbyError error, SPlaygroupSearchDetails *pResults, int numResults, void *arg )
{
	bool bGenericError = true;

	CSquadManager *pThis = (CSquadManager*) arg;
	if (pThis->CallbackReceived(taskID, error))
	{
		if (pResults && (numResults == 1))
		{
			bGenericError = false;

			if (pThis->AllowedToJoinPlaygroup(pResults->leaderId))
			{
				for (int i = 0; i < pResults->attributes.numAttributes; ++ i)
				{
					if (!strcmp(pResults->attributes.attributes[i].strName, PLAYGROUP_OPEN_STATUS_ATTRIBUTE))
					{
						bool bOkToJoin;
						ESquadOpenState status = (ESquadOpenState) atoi(pResults->attributes.attributes[i].strAttribute);
						if (status == eSOS_Public)
						{
							bOkToJoin = true;
						}
						else if (status == eSOS_FriendsOnly)
						{
							CGameFriendsMgr *pFriends = g_pGame->GetGameFriendsMgr();
							SGameFriendData *pFriendData = NULL;
							if (pFriends && (pFriendData = pFriends->GetFriendByCryUserId(pThis->m_inviteOrJoinUserId)) && pFriendData->IsFriend())
							{
								bOkToJoin = true;
							}
							else
							{
								bOkToJoin = false;
							}
						}
						else
						{
							bOkToJoin = false;
						}

						if (bOkToJoin)
						{
							pThis->m_taskQueue.AddTask(CLobbyTaskQueue::eST_Join, true);
						}
						else
						{
							pThis->m_taskQueue.AddTask(CLobbyTaskQueue::eST_Create, false);
							pThis->ReportError(eCLE_RequiresInvite);
							pThis->m_inviteOrJoinUserId = CryUserInvalidID;
						}
						break;
					}
				}
			}
			else
			{
				pThis->m_taskQueue.AddTask(CLobbyTaskQueue::eST_Create, false);
				g_pGame->GetWarnings()->AddWarning("BannedFromSquad", g_pGame->GetFlashMenu());
				pThis->m_inviteOrJoinUserId = CryUserInvalidID;
			}
		}
		else
		{
			error = eCLE_UserNotInSession;
			bGenericError = true;
		}
	}

	if (bGenericError)
	{
		pThis->m_inviteSessionId = CrySessionInvalidID;
		pThis->m_taskQueue.AddTask(CLobbyTaskQueue::eST_Create, false);
		pThis->ReportError(error);
		pThis->m_inviteOrJoinUserId = CryUserInvalidID;
	}
}

void CSquadManager::UpdateSquadDisplayName()
{
	bool bChatRestricted = g_pGame->GetGameLobbyManager()->IsChatRestricted();

	const char *pNewSquadName = "";

	if (bChatRestricted || m_squadName.empty())
	{
		int leaderIdx = m_nameList.FindByUserId(m_squadLeaderId);
		if (leaderIdx != SSessionNames::k_unableToFind)
		{
			pNewSquadName = CHUDUtils::LocalizeString("@ui_squad_default_name", m_nameList.m_sessionNames[leaderIdx].m_name);
		}
	}
	else
	{
		pNewSquadName = m_squadName.c_str();
	}

	if (strcmp(pNewSquadName, m_displaySquadName.c_str()))
	{
		m_displaySquadName = pNewSquadName;
		EventListenerSquadNameChanged();
	}
}
