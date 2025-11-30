#include "StdAfx.h"

#include "GameFriendsMgr.h"

#include <ICryLobbyUI.h>
#include "ICryFriends.h"
#include "ICryFriendsManagement.h"
#include "IPlayerProfiles.h"

#include "Network/Lobby/GameLobby.h"
#include "Network/Lobby/GameBrowser.h"
#include "Network/Squad/SquadManager.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"
#include "FrontEnd/Multiplayer/FriendsOverviewWidget.h"
#include "FrontEnd/Multiplayer/Squads/QuickSquadPopUp.h"
#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDUtils.h"

#if defined(XENON)
#include <xparty.h>
#endif

#if GFM_ENABLE_EXTRA_DEBUG
#include "Utility/CryWatch.h"
#include "Utility/CryDebugLog.h"
#endif // GFM_ENABLE_EXTRA_DEBUG
#include "FrontEnd/Multiplayer/MatchInvitePopupWidget.h"

//---------------------------------------------------------------------------

#define GAME_FRIENDS_LIST_MAX (GAME_MAX_FRIENDS + GAME_MAX_PARTY_FRIENDS + SQUADMGR_MAX_SQUAD_SIZE + GAME_MAX_FRIEND_REQUESTS)	// Max is friends + party members + squaddies + potential invites (theoretically could be infinite)

//---------------------------------------------------------------------------

void FriendsSafeWarning(const char* warningId)
{
	CWarningsManager* pWarnings = g_pGame->GetWarnings();
	CGameFriendsMgr* pGFm = g_pGame->GetGameFriendsMgr();
	if(pWarnings && pGFm)
	{
		pWarnings->AddWarning(warningId, NULL);
	}
}

/*static*/ TGameFriendId SGameFriendData::__s_friend_internal_ids = 0;

#if IMPLEMENT_PC_BLADES
/*static*/ TPotentialGameFriendId SPotentialFriendData::__s_internal_id_count = 0;
#endif // ~IMPLEMENT_PC_BLADES

//.............................................................................................................

#define gfmassert( cond ) assert( cond );

#if GFM_ENABLE_EXTRA_DEBUG
#define GFMDbgLog( ... )                                       \
{                                                              \
	if(g_pGame)                                                  \
	{                                                            \
		if(CHUD* pHUD = g_pGame->GetHUD())                         \
		{                                                          \
			if( pHUD->GetCVars()->menu_friends_manager_debug )       \
			{                                                        \
				string tmp;                                            \
				tmp.Format(__VA_ARGS__);                               \
				CryLogAlways( "[GFM] : %s", tmp.c_str() );             \
			}                                                        \
		}                                                          \
	}                                                            \
}
#define GFMDbgLogAlways(...)                                   \
{                                                              \
	string tmp;                                                  \
	tmp.Format(__VA_ARGS__);                                     \
	CryLogAlways( "[GFM] : %s", tmp.c_str() );                   \
}
#define GFMDbgLogCond( show, ...) if(show){GFMDbgLog(__VA_ARGS__); }
#define GFMDbgLogAlwaysCond( show, ...) if(show){GFMDbgLogAlways(__VA_ARGS__); }
#else // GFM_ENABLE_EXTRA_DEBUG
#define GFMDbgLog(...)
#define GFMDbgLogAlways(...)
#define GFMDbgLogCond( show, ...)
#define GFMDbgLogAlwaysCond( show, ...)
#endif // GFM_ENABLE_EXTRA_DEBUG

//.............................................................................................................


//------------------------------------------------------------------------
// SGameFriendsList
//------------------------------------------------------------------------
SGameFriendsList::SGameFriendsList()
{
	m_friends.reserve( GAME_FRIENDS_LIST_MAX );
}

SGameFriendData* SGameFriendsList::AddFriend( const SGameFriendData& inFriendData )
{
	// put the new data into the vector of mates, note this will increment the internal-Id.
	m_friends.push_back(inFriendData);
	assert( m_friends.size() < GAME_FRIENDS_LIST_MAX );

	// Get the pointer to that new friend info.
	SGameFriendData* pNewFriend = &(m_friends.back());

	return pNewFriend;
}

bool SGameFriendsList::RemoveFriend( const CryUserID& userId )
{
	bool bRemoved = false;

	TFriendsList::iterator it = GetFriendDataIteratorByCryUser( userId );
	if( it != m_friends.end() )
	{
#if GFM_ENABLE_EXTRA_DEBUG
		const SGameFriendData& removingFriend = *it;
		GFMDbgLog( "Removing '%s' from real friends", removingFriend.m_name.c_str() );
#endif // GFM_ENABLE_EXTRA_DEBUG
		m_friends.erase( it );

		GFMDbgLog( "%d friend entries left", m_friends.size() );
		bRemoved = true;
	}

	return bRemoved;
}



bool SGameFriendsList::RemoveFriendByInternalId( const TGameFriendId internalId )
{
	bool bRemoved = false;

	TFriendsList::iterator it = GetFriendDataIteratorByInternalId( internalId );
	if( it != m_friends.end() )
	{
#if GFM_ENABLE_EXTRA_DEBUG
		const SGameFriendData& removingFriend = *it;
		GFMDbgLog( "Removing '%s' from real friends", removingFriend.m_name.c_str() );
#endif // GFM_ENABLE_EXTRA_DEBUG
		m_friends.erase( it );

		GFMDbgLog( "%d friend entries left", m_friends.size() );
		bRemoved = true;
	}

	return bRemoved;
}

SGameFriendData* SGameFriendsList::GetFriendDataByInternalId( const TGameFriendId userId )
{
	TFriendsList::iterator it = m_friends.begin();
	const TFriendsList::const_iterator end = m_friends.end();
	for(; it!=end; it++)
	{
		SGameFriendData* myFriend = &(*it);
		if( myFriend->m_internalId == userId )
		{
			return myFriend;
		}
	}
	return NULL;
}

TFriendsList::iterator SGameFriendsList::GetFriendDataIteratorByInternalId( const TGameFriendId userId )
{
	TFriendsList::iterator it = m_friends.begin();
	const TFriendsList::const_iterator end = m_friends.end();
	for(; it!=end; it++)
	{
		SGameFriendData* myFriend = &(*it);
		if( myFriend->m_internalId == userId )
		{
			return it;
		}
	}
	return m_friends.end();
}

TFriendsList::iterator SGameFriendsList::GetFriendDataIteratorByCryUser( const CryUserID& userId )
{
	TFriendsList::iterator it = m_friends.begin();
	const TFriendsList::const_iterator end = m_friends.end();
	for(; it!=end; it++)
	{
		SGameFriendData* myFriend = &(*it);
		if( myFriend->m_userId == userId )
		{
			return it;
		}
	}
	return m_friends.end();
}

SGameFriendData* SGameFriendsList::GetFriendDataByCryUser( const CryUserID& userId )
{
	TFriendsList::iterator it = GetFriendDataIteratorByCryUser( userId );
	if( it != m_friends.end() )
	{
		SGameFriendData* myFriend = &(*it);
		return myFriend;
	}
	return NULL;
}

TFriendsList::iterator SGameFriendsList::GetFriendDataIteratorByCryUserStr( const char* userIDStr )
{
	if(userIDStr)
	{
		TFriendsList::iterator it = m_friends.begin();
		const TFriendsList::const_iterator end = m_friends.end();
		for(; it!=end; it++)
		{
			SGameFriendData* myFriend = &(*it);
			if( strcmp(myFriend->m_userId.get()->GetGUIDAsString(), userIDStr) == 0)
			{
				return it;
			}
		}
	}
	return m_friends.end();
}

SGameFriendData* SGameFriendsList::GetFriendDataByCryUserStr( const char* userIDStr )
{
	TFriendsList::iterator it = GetFriendDataIteratorByCryUserStr( userIDStr );
	if( it != m_friends.end() )
	{
		SGameFriendData* myFriend = &(*it);
		return myFriend;
	}
	return NULL;
}

//------------------------------------------------------------------------
// CGameFriendsMgr
//------------------------------------------------------------------------
// GameFriendsMgr maintains lists of friends.
// m_friendsList is a list of all friends, squaddies, xbox party members and potential PC friends. Use relevant checks (e.g. IsFriend()) as to what kind of friend they are.
//------------------------------------------------------------------------
CGameFriendsMgr::CGameFriendsMgr()
: m_localUserId(CryUserInvalidID)
, m_localUserControllerIndex(INVALID_CONTROLLER_INDEX)
, m_queryInProgress(false)
, m_signedIn(false)
, m_bEnabled(false)
, m_lastFriendUpdateFailed(false)
, m_scheduleAFriendListUpdate(false)
, m_scheduleAnUpdateAllFriendsEvent(false)
{
#if GFM_ENABLE_EXTRA_DEBUG
	REGISTER_COMMAND("gfm_useDummyFriendData", CGameFriendsMgr::CmdPopulateWithDummyData, VF_CHEAT, "Enable/disable dummy data for the friends menus." );
	REGISTER_COMMAND("gfm_getFriendPlaygroupDetails", CGameFriendsMgr::CmdGetFriendPlaygroupDetails, VF_CHEAT, "Get details about friends playgroups" );
	REGISTER_COMMAND("gfm_sendSquadInvite", CGameFriendsMgr::CmdSendSquadInvite, VF_CHEAT, "Send squad invite to player" );
	REGISTER_COMMAND("gfm_sendSquadRequest", CGameFriendsMgr::CmdSendRequestSquadInvite, VF_CHEAT, "Send squad request to player" );
#endif // ~GFM_ENABLE_EXTRA_DEBUG

	ICryLobby* pLobby = gEnv->pNetwork->GetLobby();

#if IMPLEMENT_PC_BLADES // -------- PC ONLY -----------------------------
	m_searchTaskID = CryLobbyInvalidTaskID;
	m_richPresenceTaskId = CryLobbyInvalidTaskID;
	m_userBeingAdded = NULL;
	m_richPresenceTimeOut = 0.0f;
	m_searchQueryInProgress = false;

	m_potentialFriends.reserve( GFM_NUMBER_OF_FRIENDS_IN_RESULT );

	if( pLobby )
	{
		pLobby->RegisterEventInterest(eCLSE_FriendRequest, ListenerFriendRequest, (void*)this);
		pLobby->RegisterEventInterest(eCLSE_FriendOnlineState, ListenerFriendOnlineStatus, (void*)this);
	}

#if GFM_ENABLE_EXTRA_DEBUG
	REGISTER_COMMAND("gfm_searchForUser", CGameFriendsMgr::CmdSearchForUser, VF_CHEAT, "Searches for a username." );
#endif // ~GFM_ENABLE_EXTRA_DEBUG

#endif // ~IMPLEMENT_PC_BLADES ------------------------------------------
	
	if( pLobby )
	{
		pLobby->RegisterEventInterest(eCLSE_OnlineState, ListenerOnlineState, (void*)this); 
		pLobby->RegisterEventInterest(eCLSE_FriendAuthorised, ListenerFriendAuthorised, (void*)this);
		pLobby->RegisterEventInterest(eCLSE_FriendRevoked, ListenerFriendRevoked, (void*)this);
		pLobby->RegisterEventInterest(eCLSE_FriendsListUpdated, ListenerFriendsChanged, (void*)this);
		pLobby->RegisterEventInterest(eCLSE_PartyMembers, ListenerPartyMembers, (void*)this);
		pLobby->RegisterEventInterest(eCLSE_ReceivedInvite, ListenerMatchInvite, (void*)this);
	}

	if (CSquadManager *pSquadManger = g_pGame->GetSquadManager())
	{
		pSquadManger->RegisterSquadEventListener(this);
	}
}

CGameFriendsMgr::~CGameFriendsMgr()
{
	if( ICryLobby* pLobby = gEnv->pNetwork->GetLobby() )
	{
#if IMPLEMENT_PC_BLADES // -------- PC ONLY -----------------------------
		pLobby->UnregisterEventInterest(eCLSE_FriendRequest, ListenerFriendRequest, (void*)this);
		pLobby->UnregisterEventInterest(eCLSE_FriendOnlineState, ListenerFriendOnlineStatus, (void*)this);
#endif // ~IMPLEMENT_PC_BLADES ------------------------------------------
		pLobby->UnregisterEventInterest(eCLSE_FriendAuthorised, ListenerFriendAuthorised, (void*)this);
		pLobby->UnregisterEventInterest(eCLSE_FriendRevoked, ListenerFriendRevoked, (void*)this);
		pLobby->UnregisterEventInterest(eCLSE_FriendsListUpdated, ListenerFriendsChanged, (void*)this);
		pLobby->UnregisterEventInterest(eCLSE_OnlineState, ListenerOnlineState, (void*)this);
		pLobby->UnregisterEventInterest(eCLSE_PartyMembers, ListenerPartyMembers, (void*)this);
		pLobby->UnregisterEventInterest(eCLSE_ReceivedInvite, ListenerMatchInvite, (void*)this);
	}

	if (CSquadManager *pSquadManger = g_pGame->GetSquadManager())
	{
		pSquadManger->UnregisterSquadEventListener(this);
	}
}

// GameFriendsMgr is enabled when signed in and disabled when they sign out.
void CGameFriendsMgr::Enabled(bool bEnabled)
{
	GFMDbgLog( "CGameFriendsMgr::Enabled(%d) m_enabled=%d", bEnabled, m_bEnabled );

	if (bEnabled)
	{
		if (!m_bEnabled)
		{
			CryUserID localUserId = CryUserInvalidID;
			if (gEnv->pNetwork->GetLobby()->GetLobbyService())
			{
				uint32 currentUserIndex = g_pGame->GetExclusiveControllerDeviceIndex();
				localUserId = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetUserID(currentUserIndex);
				if (localUserId.IsValid())
				{
					m_bEnabled = true;
					m_localUserId = localUserId;
					m_localUserControllerIndex = currentUserIndex;

					// We add ourselves as a friend so we are always shown in our local squad. (If we are in SP this is lying)
					AddLocalUserFriend();

					// Get current friends list straight away
					UpdateFriendsList();

					// Get our starting party members 
					// this is needed to be done now we're properly enabled. The lobby's initial party members request was coming in before we were enabled
					ICrysis3Lobby *pC3Lobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby();
					pC3Lobby->GetPartyMembers();
				}
			}
		}
	}
	else
	{
		if (m_bEnabled)
		{
			Clear();
			m_bEnabled = false;
		}
	}
}

void CGameFriendsMgr::Clear()
{
	GFMDbgLog( "CGameFriendsMgr::Clear()" );

	m_localUserId = CryUserInvalidID;
	m_localUserControllerIndex = INVALID_CONTROLLER_INDEX;

	// Clear friends lists
	m_friendsList.Clear();
}

void CGameFriendsMgr::RegisterGameFriendsEventListener(IGameFriendsEventListener *pListener)
{
	stl::push_back_unique(m_friendsEventListeners, pListener);
}

void CGameFriendsMgr::UnregisterFriendsEventListener(IGameFriendsEventListener *pListener)
{
	stl::find_and_erase(m_friendsEventListeners, pListener);
}


SGameFriendData* CGameFriendsMgr::GetFriendByInternalId( const TGameFriendId userId )
{
	SGameFriendData* pFriend = m_friendsList.GetFriendDataByInternalId(userId);
	return pFriend;
}


SGameFriendData* CGameFriendsMgr::GetFriendByCryUserId( const CryUserID& userId )
{
	SGameFriendData* pFriend = m_friendsList.GetFriendDataByCryUser(userId);
	return pFriend;
}

// Send to IGameFriendsEventListener's
void CGameFriendsMgr::EventListenerFriendsUpdated()
{
		GFMDbgLog( "CGameFriendsMgr::EventListenerFriendsUpdated()" );

		const size_t numListeners = m_friendsEventListeners.size();
		for (size_t i = 0; i < numListeners; ++ i)
		{
			m_friendsEventListeners[i]->UpdatedFriendsList();
		}
}

// Send to IGameFriendsEventListener's
void CGameFriendsMgr::EventFriendsPlaygroupDetailsUpdated()
{
	GFMDbgLog( "CGameFriendsMgr::EventFriendsPlaygroupDetailsUpdated()");

	const size_t numListeners = m_friendsEventListeners.size();
	for (size_t i = 0; i < numListeners; ++ i)
	{
		m_friendsEventListeners[i]->UpdatedFriendsPlaygroupDetails();
	}
}

// Send to IGameFriendsEventListener's
void CGameFriendsMgr::EventListenerStartSearching(const char* pSearchString)
{
	GFMDbgLog( "CGameFriendsMgr::EventListenerStartSearching() %s", pSearchString );

	const size_t numListeners = m_friendsEventListeners.size();
	for (size_t i = 0; i < numListeners; ++ i)
	{
		m_friendsEventListeners[i]->StartSearching(pSearchString);
	}
}

// Send to IGameFriendsEventListener's
void CGameFriendsMgr::EventListenerFinishedSearching()
{
	GFMDbgLog( "CGameFriendsMgr::EventListenerFinishedSearching()" );

	const size_t numListeners = m_friendsEventListeners.size();
	for (size_t i = 0; i < numListeners; ++ i)
	{
		m_friendsEventListeners[i]->FinishedSearching();
	}
}

// Send to IGameFriendsEventListener's
void CGameFriendsMgr::EventListenerFriendEvent(IGameFriendsEventListener::EFriendListenerEvent friendEvent)
{
	GFMDbgLog( "CGameFriendsMgr::EventListenerFriendEvent(%d)", friendEvent);

	const size_t numListeners = m_friendsEventListeners.size();
	for (size_t i = 0; i < numListeners; ++ i)
	{
		m_friendsEventListeners[i]->FriendEvent(friendEvent);
	}
}

// Received ISquadEventListener
void CGameFriendsMgr::SquadEvent(ISquadEventListener::ESquadEventType eventType)
{
	if (eventType == ISquadEventListener::eSET_LeftSquad)
	{
		RemoveAllSquaddies();
	}
}

void CGameFriendsMgr::RemoveAllSquaddies()
{
	bool bSquadListChanged = false;
	TFriendIdList friendsToRemove;

	// Check for squaddies that need removing or updating
	TFriendsList::iterator itF = m_friendsList.m_friends.begin();
	const TFriendsList::const_iterator endF = m_friendsList.m_friends.end();
	for(; itF!=endF; itF++)
	{
		SGameFriendData& friendInfo = (*itF);

		if (!friendInfo.AreAnyFlagsSet(eGFDF_isLocal)) // Never remove the local player
		{
			if (friendInfo.IsOnlySquaddie())
			{
				stl::push_back_unique(friendsToRemove, friendInfo.m_internalId);
				bSquadListChanged =  true;
			}
			else if (friendInfo.IsSquaddie())
			{
				friendInfo.RemoveFlags(eGFDF_isInLocalSquad|eGFDF_localSquadLeader);
				bSquadListChanged =  true;
			}
		}
	}

	// Remove any Squaddies no longer in list (or any other friend state)
	TFriendIdList::const_iterator itId = friendsToRemove.begin();
	const TFriendIdList::const_iterator endId = friendsToRemove.end();
	for(; itId!=endId; itId++)
	{
		const TGameFriendId& exFriendId = (*itId);
		m_friendsList.RemoveFriendByInternalId(exFriendId);
	}

	if (bSquadListChanged)
	{
		ScheduleUpdateAllFriendsEvent();
	}
}

void CGameFriendsMgr::RemovedSquaddie(CryUserID userId)
{
	bool bSquadListChanged = false;
	SGameFriendData *pSquaddieToRemove = m_friendsList.GetFriendDataByCryUser(userId);
	if (pSquaddieToRemove)
	{
		if (!pSquaddieToRemove->AreAnyFlagsSet(eGFDF_isLocal)) // Never remove the local player
		{
			if (pSquaddieToRemove->IsOnlySquaddie())
			{
				m_friendsList.RemoveFriend(userId);
				bSquadListChanged =  true;
			}
			else if (pSquaddieToRemove->IsSquaddie())
			{
				pSquaddieToRemove->RemoveFlags(eGFDF_isInLocalSquad);
				bSquadListChanged =  true;
			}
		}
	}

	if (bSquadListChanged)
	{
		ScheduleUpdateAllFriendsEvent();
	}
}


void CGameFriendsMgr::UpdatedSquaddie(CryUserID userId)
{
	bool bSquadListChanged = false;
	if (CSquadManager *pSquadManager = g_pGame->GetSquadManager())
	{
		const SSessionNames *pSessionNames = pSquadManager->GetSessionNames();
		if(pSessionNames)
		{
			const SSessionNames::SSessionName *pSquaddieName = pSessionNames->GetSessionNameByUserId(userId);
			if (pSquaddieName)
			{
				SGameFriendData* pSquaddie = m_friendsList.GetFriendDataByCryUser(userId);
				if (pSquaddie && pSquaddie->IsSquaddie())
				{
					pSquaddie->m_rank = (uint8)pSquaddieName->m_userData[eLUD_Rank];
					pSquaddie->m_reincarnations = pSquaddieName->GetReincarnations();
					bSquadListChanged = true;
				}
			}
		}
	}

	if (bSquadListChanged)
	{
		ScheduleUpdateAllFriendsEvent();
	}
}

void CGameFriendsMgr::AddedSquaddie(CryUserID userId)
{
	bool bSquadListChanged = false;
	if (CSquadManager *pSquadManager = g_pGame->GetSquadManager())
	{
		const SSessionNames *pSessionNames = pSquadManager->GetSessionNames();
		if(pSessionNames)
		{
			const SSessionNames::SSessionName *pSquaddieName = pSessionNames->GetSessionNameByUserId(userId);
			if (pSquaddieName)
			{
				SGameFriendData* pSquaddie = m_friendsList.GetFriendDataByCryUser(userId);
				if (pSquaddie)
				{
					if (!pSquaddie->IsSquaddie())
					{
						GFMDbgLog("CGameFriendsMgr::AddedSquaddie() existing user '%s' (id:%s) is now a squaddie.", pSquaddieName->m_name, userId.get()->GetGUIDAsString().c_str());
						pSquaddie->AddFlags(eGFDF_isInLocalSquad);
						pSquaddie->m_rank = (uint8)pSquaddieName->m_userData[eLUD_Rank];
						pSquaddie->m_reincarnations = pSquaddieName->GetReincarnations();
						bSquadListChanged =  true;
					}
					else
					{
						GFMDbgLog("CGameFriendsMgr::AddedSquaddie() user '%s' (id:%s) is already a squaddie.", pSquaddieName->m_name, userId.get()->GetGUIDAsString().c_str());
					}
				}
				else 
				{
					// If not already in squad list, create new friend data
					SGameFriendData friendInfo;

					friendInfo.m_name = pSquaddieName->m_name; 
					friendInfo.m_havename = true;
					friendInfo.m_userId = userId; 
					friendInfo.m_onlineState = eLFS_OnlineSameTitle; // Squaddie must always be same title
					friendInfo.AddFlags(eGFDF_isInLocalSquad);
					if (m_localUserId == userId)
					{
						friendInfo.AddFlags(eGFDF_isLocal);
					}
					friendInfo.m_rank = (uint8)pSquaddieName->m_userData[eLUD_Rank];
					friendInfo.m_reincarnations = pSquaddieName->GetReincarnations();

					// put the new data into the vector of mates, note this will increment the internal-Id.
					m_friendsList.AddFriend(friendInfo);
					GFMDbgLog("CGameFriendsMgr::AddedSquaddie() user '%s' (id:%s) added as a squaddie.", pSquaddieName->m_name, userId.get()->GetGUIDAsString().c_str());
					
					bSquadListChanged =  true;
				}
			}
		}
	}

	if (bSquadListChanged)
	{
		ScheduleUpdateAllFriendsEvent();
	}
}


void CGameFriendsMgr::SquadLeaderChanged( CryUserID oldLeaderId, CryUserID newLeaderId )
{
	TFriendsList::iterator it = m_friendsList.m_friends.begin();
	const TFriendsList::iterator end = m_friendsList.m_friends.end();
	for(; it!=end; it++)
	{
		SGameFriendData& fi = *it;
		if( fi.m_userId == newLeaderId )
		{
			fi.AddFlags(eGFDF_localSquadLeader);
		}
		else
		{
			fi.RemoveFlags(eGFDF_localSquadLeader);
		}
	}

	if (!gEnv->IsDedicated())
	{
		CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();
		bool isInFrontend = (!pFlashFrontEnd->IsGameActive() && pFlashFrontEnd->IsMenuActive(CFlashFrontEnd::eFlM_Menu));
	
		CMatchInvitePopupWidget *pPopupWidget = g_pGame->GetWarnings()->GetMatchInvitePopup();
		bool weAreNewSquadLeader = (oldLeaderId != CryUserInvalidID && newLeaderId == m_localUserId);

		if (isInFrontend && weAreNewSquadLeader)
		{
			// we are becoming the new squad leader in the frontend show a warning.
			g_pGame->GetWarnings()->AddWarning("YouAreNowSquadLeader", NULL);
		}
		else if (weAreNewSquadLeader)
		{
			// we are becoming the new squad leader in the game, show a popup
			pPopupWidget->AddPopupMessage(CHUDUtils::LocalizeString("@ui_menu_you_are_now_squad_leader"));
		}
		else if (oldLeaderId != CryUserInvalidID)
		{
			// we are getting a new squad leader, show a popup
			SGameFriendData* pNewSquadLeader = m_friendsList.GetFriendDataByCryUser(newLeaderId);
			if (pNewSquadLeader)
			{
				pPopupWidget->AddPopupMessage("@ui_menu_squad_leader_has_left1", CHUDUtils::LocalizeString("@ui_menu_squad_leader_has_left2", pNewSquadLeader->m_name.c_str()));
			}
		}
	}


	ScheduleUpdateAllFriendsEvent();
}



void CGameFriendsMgr::UpdateAllPartyMembers(const SCryLobbyPartyMembers *partyMembers)
{
	GFMDbgLog("CGameFriendsMgr::UpdateAllPartyMembers()");
	
	bool bPartyListChanged = false;
	TFriendIdList friendsToRemove;

	// Check for party members that need removing or updating
	TFriendsList::iterator itF = m_friendsList.m_friends.begin();
	const TFriendsList::const_iterator endF = m_friendsList.m_friends.end();
	for(; itF!=endF; itF++)
	{
		bool bFound = false;
		SGameFriendData& friendInfo = (*itF);
		if (friendInfo.IsPartyMember())
		{
			for (uint i=0; i<partyMembers->m_numMembers; ++i)
			{
				SCryLobbyPartyMember *pMember = &partyMembers->m_pMembers[i];
				if (pMember->m_userID == friendInfo.m_userId)
				{
					bFound = true;
					break;
				}
			}

			if (!bFound)
			{
				// Never remove the local player
				if (!friendInfo.AreAnyFlagsSet(eGFDF_isLocal) && friendInfo.IsOnlyParty())
				{
					GFMDbgLog("CGameFriendsMgr::UpdateAllPartyMembers() - has found that existing party member %d %s is no longer in our party, removing them", friendInfo.m_internalId, friendInfo.m_name.c_str());
					stl::push_back_unique(friendsToRemove, friendInfo.m_internalId);
					bPartyListChanged = true;
				}
				else
				{
					GFMDbgLog("CGameFriendsMgr::UpdateAllPartyMembers() - has found that existing party member %d %s is no longer in our party, but is still another friend type, un-setting m_isPartyMember", friendInfo.m_internalId, friendInfo.m_name.c_str());
					friendInfo.RemoveFlags(eGFDF_isPartyMember);
					bPartyListChanged = true;
				}
			}
		}
	}

	// Remove any party members that are no longer in your party (or any other friend state)
	TFriendIdList::const_iterator itId = friendsToRemove.begin();
	const TFriendIdList::const_iterator endId = friendsToRemove.end();
	for(; itId!=endId; itId++)
	{
		const TGameFriendId& exFriendId = (*itId);
		m_friendsList.RemoveFriendByInternalId(exFriendId);
	}

	// Add any new party members 
	for (uint i=0; i<partyMembers->m_numMembers; i++)
	{
		SCryLobbyPartyMember *pMember = &partyMembers->m_pMembers[i];

		GFMDbgLog(" - party member %d: name=%s; onlineStatus=%d; id=%s", i, pMember->m_name, pMember->m_status, pMember->m_userID.get());

		// check for whether we already have this party member
		SGameFriendData *pExistingData = m_friendsList.GetFriendDataByCryUser(pMember->m_userID);
		if (pExistingData)
		{
			if (pExistingData->IsPartyMember())
			{
				GFMDbgLog(" party member %d: name=%s already exists no need to add him again", i, pMember->m_name);
			}
			else
			{
				GFMDbgLog(" party member %d: name=%s already exists but isnt in party, so lets add him", i, pMember->m_name);
				pExistingData->AddFlags(eGFDF_isPartyMember);
				bPartyListChanged = true;
			}
			continue;
		}

		// If we are here this is a new party member we don't know about
		SGameFriendData friendInfo;
		friendInfo.m_name = pMember->m_name; 
		friendInfo.m_havename = true;
		friendInfo.m_userId = pMember->m_userID; 
		friendInfo.AddFlags(eGFDF_isPartyMember);
		friendInfo.m_onlineState = pMember->m_status;
		if (m_localUserId == pMember->m_userID)
		{
			friendInfo.AddFlags(eGFDF_isLocal);
		}

		m_friendsList.AddFriend(friendInfo);
		bPartyListChanged = true;
		GFMDbgLog(" Created & added NEW party member %d: name=%s", i, pMember->m_name);
	}

	if (bPartyListChanged)
	{
		// get the updated party reflected in the UI
		ScheduleUpdateAllFriendsEvent();
	}
}

uint32 CGameFriendsMgr::GetNumPartyMembers()
{
	uint32 numPartyMembers=0;

	TFriendsList::iterator itF = m_friendsList.m_friends.begin();
	const TFriendsList::const_iterator endF = m_friendsList.m_friends.end();
	for(; itF!=endF; itF++)
	{
		bool bFound = false;
		SGameFriendData& friendInfo = (*itF);
		if (friendInfo.IsPartyMember())
		{
			numPartyMembers++;
		}
	}

	return numPartyMembers;
}

void CGameFriendsMgr::AddLocalUserFriend()
{
	const uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
	IPlatformOS::TUserName tUserName;
	if (gEnv->pSystem->GetPlatformOS()->UserGetOnlineName(userIndex, tUserName) == false)
	{
		gEnv->pSystem->GetPlatformOS()->UserGetName(userIndex, tUserName);
	}

	SGameFriendData friendInfo;
	friendInfo.m_name = tUserName.c_str(); 
	friendInfo.m_havename = true;
	friendInfo.m_userId = m_localUserId; 
	friendInfo.m_onlineState = eLFS_OnlineSameTitle;
	friendInfo.AddFlags(eGFDF_isInLocalSquad|eGFDF_isLocal); // isInLocalSquad is lying if in SP but that should be handled.
	
	CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance();
	friendInfo.m_xp = (pPlayerProgression ? pPlayerProgression->GetData(EPP_XP) : 0);
	friendInfo.m_rank = (pPlayerProgression ? pPlayerProgression->GetData(EPP_DisplayRank) : 0);
	friendInfo.m_reincarnations = (pPlayerProgression ? pPlayerProgression->GetData(EPP_Reincarnate) : 0);

	m_friendsList.AddFriend(friendInfo);
	GFMDbgLog("CGameFriendsMgr::AddLocalUserFriend() user '%s' (id:%s) added.", tUserName.c_str(), m_localUserId.get()->GetGUIDAsString().c_str());
}

void CGameFriendsMgr::UpdateLocalUserInfo()
{
	if (m_localUserId.IsValid())
	{
		SGameFriendData *pLocalFriendInfo = m_friendsList.GetFriendDataByCryUser(m_localUserId);
		if (pLocalFriendInfo)
		{
			CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance();
			pLocalFriendInfo->m_xp = (pPlayerProgression ? pPlayerProgression->GetData(EPP_XP) : 0);
			pLocalFriendInfo->m_rank = (pPlayerProgression ? pPlayerProgression->GetData(EPP_DisplayRank) : 0);
			pLocalFriendInfo->m_reincarnations = (pPlayerProgression ? pPlayerProgression->GetData(EPP_Reincarnate) : 0);

			GFMDbgLogAlwaysCond(!pLocalFriendInfo->AreAnyFlagsSet(eGFDF_isLocal), "CGameFriendsMgr::UpdateLocalUserInfo() user '%s' (id:%s) is NOT marked as local, something has gone wrong.", pLocalFriendInfo->m_name.c_str(), m_localUserId.get()->GetGUIDAsString().c_str());
		}
	}
}

void CGameFriendsMgr::AddFriends( const SFriendInfo* pFriendInfo, const int numFriends )
{
	GFMDbgLog( "CGameFriendsMgr::AddFriends() %d", numFriends );
	INDENT_LOG_DURING_SCOPE();

	bool bListChanged = false;
	TFriendIdList friendsToRemove;

	// Check for friends that need removing or updating
	TFriendsList::iterator itF = m_friendsList.m_friends.begin();
	const TFriendsList::const_iterator endF = m_friendsList.m_friends.end();
	for(; itF!=endF; itF++)
	{
		bool bFound = false;
		SGameFriendData& friendInfo = (*itF);
		if (friendInfo.IsFriend())
		{
			for(int i=0; i<numFriends; i++)
			{
				const SFriendInfo& inFriendInfo = pFriendInfo[i];

				if (inFriendInfo.userID == friendInfo.m_userId)
				{
					bFound = true;
					break;
				}
			}

			if (!bFound)
			{
				if (friendInfo.IsOnlyFriend())
				{
					GFMDbgLog("CGameFriendsMgr::AddFriends() - has found that existing friend %d %s is no longer a friend, removing them", friendInfo.m_internalId, friendInfo.m_name.c_str());
					stl::push_back_unique(friendsToRemove, friendInfo.m_internalId);
					bListChanged = true;
				}
				else
				{
					GFMDbgLog("CGameFriendsMgr::AddFriends() - has found that existing friend %d %s is no longer a friend, but is still another friend type, un-setting m_isFriend", friendInfo.m_internalId, friendInfo.m_name.c_str());
					friendInfo.RemoveFlags(eGFDF_isFriend);
					bListChanged = true;
				}
			}
		}
	}

	// Remove any friends no longer in list (or any other friend state)
	TFriendIdList::const_iterator itId = friendsToRemove.begin();
	const TFriendIdList::const_iterator endId = friendsToRemove.end();
	for(; itId!=endId; itId++)
	{
		const TGameFriendId& exFriendId = (*itId);
		m_friendsList.RemoveFriendByInternalId(exFriendId);
	}

	// Add or update any new friends 
	for(int i=0; i<numFriends; i++)
	{
		const SFriendInfo& inFriendInfo = pFriendInfo[i];

		GFMDbgLog( "| Adding or Updating User '%s' (%p) - presence=%s; status=%d", inFriendInfo.name, inFriendInfo.userID.get(), inFriendInfo.presence, inFriendInfo.status );

		// check for whether we already have this friend 
		SGameFriendData *pExistingData = m_friendsList.GetFriendDataByCryUser(inFriendInfo.userID);
		if (pExistingData)
		{
			if (pExistingData->IsFriend())
			{
				GFMDbgLog(" Friend %d: name=%s already exists no need to add him again", i, inFriendInfo.name);
			}
			else
			{
				GFMDbgLog(" Friend %d: name=%s already exists but isn't marked as a friend, so lets add him", i, inFriendInfo.name);
				pExistingData->AddFlags(eGFDF_isFriend);
				bListChanged = true;
			}

			// Unset any cached friend data, as they are now actually a friend
			if (pExistingData->AreAnyFlagsSet(eGFDF_isCachedFriend))
			{
				pExistingData->RemoveFlags(eGFDF_isCachedFriend); // is now your friend
				bListChanged = true;
			}

			if(pExistingData->AreAnyFlagsSet(eGFDF_friendDeletePending))
			{
				pExistingData->RemoveFlags(eGFDF_friendDeletePending); // Update friends list callbacks are considered authoritative
				bListChanged = true;
			}

			if(pExistingData->AreAnyFlagsSet(eGFDF_friendRequestPending))
			{
				pExistingData->RemoveFlags(eGFDF_friendRequestPending); // is your friend
				bListChanged = true;
			}

			if(pExistingData->AreAnyFlagsSet(eGFDF_wantsToBeYourFriend))
			{
				pExistingData->RemoveFlags(eGFDF_wantsToBeYourFriend|eGFDF_wantsToBeYourFriendConsumed); // is your friend
				bListChanged = true;
			}

			// Update any data that might of changed
			if( stricmp( pExistingData->m_name.c_str(), inFriendInfo.name )) // NOT the same, list has changed!
			{
				GFMDbgLog( " Already known as '%s' changing to '%s' (%03d | %p)", pExistingData->m_name.c_str(), inFriendInfo.name, pExistingData->m_internalId, inFriendInfo.userID.get() );
				pExistingData->m_name = inFriendInfo.name;
				pExistingData->m_havename = true;
				bListChanged = true;
			}

			if (stricmp(pExistingData->m_richPres, inFriendInfo.presence))
			{
				pExistingData->m_richPres = inFriendInfo.presence;
				bListChanged = true;
			}

			ELobbyFriendStatus newOnlineState = inFriendInfo.status;
#if IMPLEMENT_PC_BLADES
			if (newOnlineState == eLFS_Online)
			{
				newOnlineState = eLFS_OnlineSameTitle;		// we can only be online same title on PC. This was occasionally breaking and leaving some users as online
				// perhaps this should be done lower down in the networking?
			}
#endif

			if (newOnlineState != pExistingData->m_onlineState)
			{
				pExistingData->m_onlineState = newOnlineState;
				bListChanged = true;
			}

			continue;
		}

		// If we are here this is a new friend we don't know about
		SGameFriendData friendInfo;
		friendInfo.m_name = inFriendInfo.name; 
		friendInfo.m_havename = true;
		friendInfo.m_userId = inFriendInfo.userID; 
		friendInfo.AddFlags(eGFDF_isFriend);
		friendInfo.m_onlineState = inFriendInfo.status;
		if (m_localUserId == inFriendInfo.userID)
		{
			friendInfo.AddFlags(eGFDF_isLocal);
		}
		friendInfo.m_richPres = inFriendInfo.presence;

		m_friendsList.AddFriend(friendInfo);
		bListChanged = true;
		GFMDbgLog(" Created & added NEW friend %d: name=%s", i, inFriendInfo.name);
	}

	if( bListChanged )
	{
		ScheduleUpdateAllFriendsEvent();
	}


	GFMDbgLog(" Friendlist now contains %d entries", m_friendsList.m_friends.size());

// TODO: Readd debug player display
//#if GFM_ENABLE_EXTRA_DEBUG
//		// don't remove if they're debug.
//		if( existingFriendInfo.m_isDebug )
//		{
//			GFMDbgLog( "Not removing '%s' because they're a debug user", existingFriendInfo.m_name.c_str() );
//			continue;
//		}
//#endif // GFM_ENABLE_EXTRA_DEBUG
}

void CGameFriendsMgr::UpdateFriendsList( void )
{
	// setup the friends callback
	if( m_queryInProgress )
	{
		return;
	}
	
	m_lastFriendUpdateFailed = true;

	uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
	ICryFriends* pCryFriends = gEnv->pNetwork->GetLobby()->GetFriends();
	if(pCryFriends)
	{
		GFMDbgLog( "CGameFriendsMgr::UpdateFriendsList() : Attempting a FriendsGetFriendsList() call." );
		INDENT_LOG_DURING_SCOPE();
		
		ECryLobbyError error = pCryFriends->FriendsGetFriendsList( userIndex, 0, GAME_MAX_FRIENDS, NULL, GetFriendsListCallback, this );
		switch( error )
		{
		case eCLE_Success :
			m_signedIn = true;
			m_queryInProgress = true;
			m_lastFriendUpdateFailed = false;
			EventListenerFriendEvent(IGameFriendsEventListener::eFLE_StartGettingFriendsList);
			break;

		case eCLE_UserNotSignedIn :
		case eCLE_ConnectionFailed :
		case eCLE_InvalidUser :
		case eCLE_UnhandledNickError :
			GameWarning("CGameFriendsMgr::UpdateFriendsList: Failed error, not signed in:%d", (int)error);
			m_signedIn = false;
			break;

		default :
			GameWarning("CGameFriendsMgr::UpdateFriendsList: Failed error:%d", (int)error);
			break;
		}
	}
}

void CGameFriendsMgr::GetFriendsCounters(int *pOutFriendsOnline, int *pOutInvites, int *pOutSquaddies)
{
	int numFriendsOnline = 0;
	int numSquaddies = 0;
	int numInvites = 0;

	if (m_friendsList.HasFriends())
	{
		TFriendsList::const_iterator it = m_friendsList.m_friends.begin();
		const TFriendsList::const_iterator end = m_friendsList.m_friends.end();
		for(; it!=end; it++)
		{
			const SGameFriendData& fi = *it;
			if (fi.IsFriend() && fi.IsOnline())
			{
				++numFriendsOnline;
			}

			if (fi.IsInvitingToMatch())
			{
				++numInvites;
			}

			if (fi.AreAnyFlagsSet(eGFDF_isInvitingToSquad))
			{
				++numInvites;
			}

			if (fi.AreAnyFlagsSet(eGFDF_wantsToBeYourFriend))
			{
				++numInvites;
			}

			if (fi.IsSquaddie())
			{
				++numSquaddies;
			}
		}
	}

	if (pOutFriendsOnline)
	{
		*pOutFriendsOnline = numFriendsOnline;
	}

	if (pOutInvites)
	{
		*pOutInvites = numInvites;
	}

	if (pOutFriendsOnline)
	{
		*pOutSquaddies = numSquaddies;
	}
}

void CGameFriendsMgr::Update(float fDeltaTime)
{
#if GFM_ENABLE_EXTRA_DEBUG
	if(g_pGame->GetHUD()->GetCVars()->menu_friends_manager_debug>1)
	{
		const SCryUserID *pCryUserId = m_localUserId.get();
		CryWatch( "CGameFriendsMgr: %s (%s)", m_bEnabled?"ENABLED":"DISABLED", pCryUserId?pCryUserId->GetGUIDAsString().c_str():"<NULL>" );
	}
#endif

	if (!m_bEnabled)
	{
		return;
	}

#if IMPLEMENT_PC_BLADES
	if(IsOnValidFriendsScreen())
	{
		UpdateFriendsRichPresence(fDeltaTime);
	}
#endif // ~IMPLEMENT_PC_BLADES

	if( m_scheduleAFriendListUpdate )
	{
		UpdateFriendsList();
		m_scheduleAFriendListUpdate = false;
	}

	if(m_scheduleAnUpdateAllFriendsEvent)
	{
		EventListenerFriendsUpdated();
		m_scheduleAnUpdateAllFriendsEvent = false;
	}
		

#if GFM_ENABLE_EXTRA_DEBUG
	if(g_pGame->GetHUD()->GetCVars()->menu_friends_manager_debug>1)
	{
		CryWatch( "--------------------" );
		//CryWatch( "FriendsIds: %d", SGameFriendData::__s_friend_internal_ids );

		if (m_queryInProgress)
		{
			CryWatch( "GETTING FRIENDS LIST" );
		}

		CryWatch( "Total friends data = %d", m_friendsList.m_friends.size() );

		const uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
		IPlatformOS::TUserName tUserName;
		if (gEnv->pSystem->GetPlatformOS()->UserGetOnlineName(userIndex, tUserName) == false)
		{
			gEnv->pSystem->GetPlatformOS()->UserGetName(userIndex, tUserName);
		}

		CryUserID localUserId = g_pGame->GetGameLobby()->GetLocalUserId();
		CryWatch( "Looking at GS info for %s (%p) current=%s ours=%s", tUserName.c_str(), localUserId.get(), localUserId.get() ? localUserId.get()->GetGUIDAsString().c_str() : "NULL", m_localUserId.get() ? m_localUserId.get()->GetGUIDAsString().c_str() : "NULL" );

		if (m_friendsList.HasFriends())
		{
			TFriendsList::const_iterator it = m_friendsList.m_friends.begin();
			const TFriendsList::const_iterator end = m_friendsList.m_friends.end();
			CryWatch( " | Friend List : " );
			for(; it!=end; it++)
			{
				const SGameFriendData& fi = *it;
				if (fi.IsFriend())
				{
					CryWatch( "  %s (%03d | %p) flags:%x; %s '%s'%s%s%s%s", fi.m_name.c_str(), fi.m_internalId, fi.m_userId.get(), fi.m_flags, ( fi.IsOnline()?"online":"offline"), fi.m_richPres.c_str(), (fi.AreAnyFlagsSet(eGFDF_isInvitingToMatch)?" : inviting" : ""), (fi.AreAnyFlagsSet(eGFDF_wantsToBeYourFriend)?" : WantsToBeFriend":""), (fi.AreAnyFlagsSet(eGFDF_friendDeletePending)?" : Deleting":""), (fi.AreAnyFlagsSet(eGFDF_isInLocalSquad) ?" : InSquad" : "") );
				}
			}

			it = m_friendsList.m_friends.begin();
			CryWatch(" | Squad List : ");
			for(; it!=end; it++)
			{
				const SGameFriendData& fi = *it;
				if (fi.IsSquaddie())
				{
					CryWatch( "  %s (%03d | %p) flags: %x; %s '%s'%s%s%s%s", fi.m_name.c_str(), fi.m_internalId, fi.m_userId.get(), fi.m_flags, ( fi.IsOnline()?"online":"offline"), fi.m_richPres.c_str(), (fi.AreAnyFlagsSet(eGFDF_isInvitingToMatch)?" : inviting" : ""), (fi.AreAnyFlagsSet(eGFDF_wantsToBeYourFriend)?" : WantsToBeFriend":""), (fi.AreAnyFlagsSet(eGFDF_friendDeletePending)?" : Deleting":""), (fi.AreAnyFlagsSet(eGFDF_isInLocalSquad)?" : InSquad" : "") );
				}
			}

			it = m_friendsList.m_friends.begin();
			CryWatch(" | Party List : ");
			for(; it!=end; it++)
			{
				const SGameFriendData& fi = *it;
				if (fi.IsPartyMember())
				{
					CryWatch( "  %s (%03d | %p | %s) flags: %x; %s '%s'%s%s%s%s", fi.m_name.c_str(), fi.m_internalId, fi.m_userId.get(), fi.m_userId.get()->GetGUIDAsString().c_str(), fi.m_flags, (fi.IsOnline()?"online":"offline"), fi.m_richPres.c_str(), (fi.AreAnyFlagsSet(eGFDF_isInvitingToMatch)?" : inviting" : ""), (fi.AreAnyFlagsSet(eGFDF_wantsToBeYourFriend)?" : WantsToBeFriend":""), (fi.AreAnyFlagsSet(eGFDF_friendDeletePending)?" : Deleting":""), (fi.AreAnyFlagsSet(eGFDF_isInLocalSquad)?" : InSquad" : "") );
				}
			}

#if IMPLEMENT_PC_BLADES // -------- PC ONLY -----------------------------
			it = m_friendsList.m_friends.begin();
			CryWatch( " | Cached friend data : " );
			for(; it!=end; it++)
			{
				const SGameFriendData& fi = *it;
				if (fi.IsCachedFriend())
				{
					CryWatch( "  %s (%03d | %p) flags: %x; %s '%s'%s%s", fi.m_name.c_str(), fi.m_internalId, fi.m_userId.get(), fi.m_flags, ( fi.IsOnline()?"online":"offline"), fi.m_richPres.c_str(), (fi.AreAnyFlagsSet(eGFDF_isInvitingToMatch)?" : inviting" : ""), (fi.AreAnyFlagsSet(eGFDF_wantsToBeYourFriend)?" : WantsToBeFriend":"") );
				}
			}

			it = m_friendsList.m_friends.begin();
			CryWatch( " | Friends requests : " );
			for(; it!=end; it++)
			{
				const SGameFriendData& fi = *it;
				if (fi.AreAnyFlagsSet(eGFDF_friendRequestPending))
				{
				CryWatch( "  %s (%03d | %p) flags: %x; %s%s%s", fi.m_name.c_str(), fi.m_internalId, fi.m_userId.get(), fi.m_flags, ( fi.IsOnline()?"online":"offline"), (fi.AreAnyFlagsSet(eGFDF_isInvitingToMatch)?" : inviting" : ""), (fi.AreAnyFlagsSet(eGFDF_wantsToBeYourFriend)?" : WantsToBeFriend":"") );
				}
			}

			if (m_potentialFriends.size())
			{
				CryWatch( " | Potential Friends (search results) : " );
				TPotentialFriendsArray::const_iterator it = m_potentialFriends.begin();
				const TPotentialFriendsArray::const_iterator end = m_potentialFriends.end();
				for(; it!=end; it++)
				{
					const SPotentialFriendData& fi = *it;
					CryWatch( "  %s (%03d | %p)", fi.m_name.c_str(), fi.m_internalId, fi.m_cryUserId.get());
				}
			}
#endif // ~IMPLEMENT_PC_BLADES ------------------------------------------
		}
	}
#endif //GFM_ENABLE_EXTRA_DEBUG
}

#if GFM_ENABLE_EXTRA_DEBUG
void CGameFriendsMgr::DebugDumpFriendInfo()
{
	CryLog("-----------------------------------------------------------------------------------------");
	CryLog("CGameFriendsMgr::DebugDumpFriendInfo()");
	CryLog("-----------------------------------------------------------------------------------------");

	if (CSquadManager *pSquadManager = g_pGame->GetSquadManager())
	{
		const char *pSquadName = pSquadManager->GetSquadName();
		CryLog("My Squad name = %s", pSquadName);
	}

	if (m_friendsList.HasFriends())
	{
		TFriendsList::const_iterator it = m_friendsList.m_friends.begin();
		const TFriendsList::const_iterator end = m_friendsList.m_friends.end();

		it = m_friendsList.m_friends.begin();
		CryLog(" | Entire Friends List : ");
		for(; it!=end; it++)
		{
			const SGameFriendData& fi = *it;
			CryLog( "  %s (%03d | %p) in squad=%s; squadState=%d: %s '%s'%s%s%s%s flags=%x", fi.m_name.c_str(), fi.m_internalId, fi.m_userId.get(), fi.m_squadName.c_str(), fi.m_squadState, ( fi.IsOnline()?"online":"offline"), fi.m_richPres.c_str(), (fi.AreAnyFlagsSet(eGFDF_isInvitingToMatch)?" : inviting" : ""), (fi.AreAnyFlagsSet(eGFDF_wantsToBeYourFriend)?" : WantsToBeFriend":""), (fi.AreAnyFlagsSet(eGFDF_friendDeletePending)?" : Deleting":""), (fi.AreAnyFlagsSet(eGFDF_isInLocalSquad) ?" : InSquad" : ""), fi.m_flags );
		}

		CryLog( " | Friend List : " );
		it = m_friendsList.m_friends.begin();
		for(; it!=end; it++)
		{
			const SGameFriendData& fi = *it;
			if (fi.IsFriend())
			{
				CryLog( "  %s (%03d | %p) in squad=%s; squadState=%d: %s '%s'%s%s%s%s flags=%x", fi.m_name.c_str(), fi.m_internalId, fi.m_userId.get(), fi.m_squadName.c_str(), fi.m_squadState, ( fi.IsOnline()?"online":"offline"), fi.m_richPres.c_str(), (fi.AreAnyFlagsSet(eGFDF_isInvitingToMatch)?" : inviting" : ""), (fi.AreAnyFlagsSet(eGFDF_wantsToBeYourFriend)?" : WantsToBeFriend":""), (fi.AreAnyFlagsSet(eGFDF_friendDeletePending)?" : Deleting":""), (fi.AreAnyFlagsSet(eGFDF_isInLocalSquad) ?" : InSquad" : ""), fi.m_flags );
			}
		}

		it = m_friendsList.m_friends.begin();
		CryLog(" | Squad List : ");
		for(; it!=end; it++)
		{
			const SGameFriendData& fi = *it;
			if (fi.IsSquaddie())
			{
				CryLog( "  %s (%03d | %p) in squad=%s; squadState=%d: %s '%s'%s%s%s%s flags=%x", fi.m_name.c_str(), fi.m_internalId, fi.m_userId.get(), fi.m_squadName.c_str(), fi.m_squadState, ( fi.IsOnline()?"online":"offline"), fi.m_richPres.c_str(), (fi.AreAnyFlagsSet(eGFDF_isInvitingToMatch)?" : inviting" : ""), (fi.AreAnyFlagsSet(eGFDF_wantsToBeYourFriend)?" : WantsToBeFriend":""), (fi.AreAnyFlagsSet(eGFDF_friendDeletePending)?" : Deleting":""), (fi.AreAnyFlagsSet(eGFDF_isInLocalSquad)?" : InSquad" : ""), fi.m_flags );
			}
		}
	}
	
	CryLog("-----------------------------------------------------------------------------------------");
	CryLog("CGameFriendsMgr::DebugDumpFriendInfo() DONE");
	CryLog("-----------------------------------------------------------------------------------------");
}
#endif //GFM_ENABLE_EXTRA_DEBUG

void CGameFriendsMgr::SendMatchInvite( const TGameFriendId userId )
{
	GFMDbgLog( "SendMatchInvite" );
	INDENT_LOG_DURING_SCOPE();

	SGameFriendData* pMate = GetFriendByInternalId( userId );
	if( pMate )
	{
		ICryLobby* pLobby = gEnv->pNetwork->GetLobby();
		assert( pLobby );
		if( pLobby )
		{
			ICryFriends* pFriends = pLobby->GetFriends();
			assert(pFriends);
			if( pFriends )
			{
				uint32 localUserIdx = g_pGame->GetExclusiveControllerDeviceIndex();
				GFMDbgLog( "CGameFriendsMgr: Sending Match Invite (ICryFriends) to %s", pMate->m_name.c_str() );
				INDENT_LOG_DURING_SCOPE();

				CSquadManager *pSquadManager = g_pGame->GetSquadManager();
				if (pSquadManager->InSquad())
				{
					const ECryLobbyError error = pFriends->FriendsSendGameInvite(localUserIdx, CrySessionInvalidHandle, &(pMate->m_userId), 1, NULL, SendMatchInviteCallback, (void*)this);
					gfmassert(error == eCLE_Success); // temp debug assert;
					if( error == eCLE_Success )
					{
						GFMDbgLog( "CGameFriendsMgr: Match Invite sent ok, success" );
						pMate->AddFlags(eGFDF_hasBeenInvitedToMatch);
						ScheduleUpdateAllFriendsEvent();

#if !defined(XENON) && !defined(PS3)
						CMatchInvitePopupWidget *pPopupWidget = g_pGame->GetWarnings()->GetMatchInvitePopup();
						pPopupWidget->AddPopupMessage(CHUDUtils::LocalizeString("@ui_pc_game_invite_sent", pMate->m_name.c_str()));
#endif
					}
					else
					{
						GFMDbgLog( "CGameFriendsMgr: Match Invite failed send, result=%u", error );
					}
				}
				else
				{
					GFMDbgLog( "CGameFriendsMgr: Match Invite failed, not in a valid session" );
				}
			}
		}
	}
}

void CGameFriendsMgr::InvitePartyToSquad()
{
#if defined(XENON)
	GFMDbgLog( "InvitePartyToSquad()" );

	CryUserID partyUserIds[XPARTY_MAX_USERS];
	uint32 numPartyUserIds=0;

	TFriendsList::iterator it = m_friendsList.m_friends.begin();
	const TFriendsList::const_iterator end = m_friendsList.m_friends.end();
	for(; it!=end; it++)
	{
		SGameFriendData& fi = *it;
		if (fi.IsPartyMember())
		{
			partyUserIds[numPartyUserIds++]=fi.m_userId;
		}
	}

	GFMDbgLog("		found %d party members", numPartyUserIds);

	const int userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
	gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby()->GetCrysis3Friends()->FriendsSendSquadInvite(userIndex, partyUserIds, numPartyUserIds, NULL, NULL, NULL);

	CMatchInvitePopupWidget *pPopupWidget = g_pGame->GetWarnings()->GetMatchInvitePopup();
	pPopupWidget->AddPopupMessage(CHUDUtils::LocalizeString("@ui_squad_invite_party_sent"));
#endif
}

//.............................................................................................................
/// Callbacks

/*static*/ void CGameFriendsMgr::GetFriendsListCallback(CryLobbyTaskID taskID, ECryLobbyError error, SFriendInfo* pFriendInfo, uint32 numFriends, void* pArg)
{
	GFMDbgLog( "CGameFriendsMgr::GetFriendsListCallback()" );
	INDENT_LOG_DURING_SCOPE();

	if( CGameFriendsMgr* pGameFriendsMgr = g_pGame ? g_pGame->GetGameFriendsMgr() : NULL )
	{
		pGameFriendsMgr->m_queryInProgress = false;
		pGameFriendsMgr->EventListenerFriendEvent(IGameFriendsEventListener::eFLE_FinishedGettingFriendsList);
		assert(pArg);
		if( error == eCLE_Success )
		{
			GFMDbgLog( "CGameFriendsMgr::GetFriendsListCallback() success" );
			pGameFriendsMgr->AddFriends( pFriendInfo, numFriends );
			return; // ok
		}
		else if (error == eCLE_NothingToEnumerate)
		{
			GFMDbgLog( "CGameFriendsMgr::GetFriendsListCallback() no friends" );
			pGameFriendsMgr->AddFriends( NULL, 0 );
			return; // ok
		}
	}
	GFMDbgLog( "CGameFriendsMgr::GetFriendsListCallback() FAIED!" );
}

/*static*/ void CGameFriendsMgr::SendMatchInviteCallback(CryLobbyTaskID taskID, ECryLobbyError error, void* pCbArg)
{
	GFMDbgLog( "CGameFriendsMgr::SendMatchInviteCallback" );
	INDENT_LOG_DURING_SCOPE();

	gfmassert(error == eCLE_Success);
	switch(error)
	{
	case eCLE_Success:
		//...
		GFMDbgLog( "CGameFriendsMgr::SendMatchInviteCallback(): Match Invite sent ok, sucess" );
		break;
	default :
		GFMDbgLog( "CGameFriendsMgr::SendMatchInviteCallback() : FAILED!" );
		FriendsSafeWarning("FriendsInternalError");
		break;
	}
}

const bool CGameFriendsMgr::GetNewInvite(TLobbyUserNameString &outName, uint32 &outConsumedFlags)
{
	bool newInviteFound=false;

	TFriendsList::iterator it = m_friendsList.m_friends.begin();
	const TFriendsList::const_iterator end = m_friendsList.m_friends.end();
	for(; it!=end; it++)
	{
		SGameFriendData& fi = *it;
		if (fi.IsFriend() && fi.AreAnyFlagsSet(eGFDF_isInvitingToMatch) && !fi.AreAnyFlagsSet(eGFDF_isInvitingToMatchConsumed))
		{
			newInviteFound=true;
			fi.AddFlags(eGFDF_isInvitingToMatchConsumed);
			outName = fi.m_name; // Message as well?
			outConsumedFlags = eGFDF_isInvitingToMatchConsumed;
			break;
		}
		// do we want to check IsFriend() ? you can receive invites from non-friends (party members etc)
		if (fi.AreAnyFlagsSet(eGFDF_isInvitingToSquad) && !fi.AreAnyFlagsSet(eGFDF_isInvitingToSquadConsumed))
		{
			newInviteFound=true;
			fi.AddFlags(eGFDF_isInvitingToSquadConsumed);
			outName = fi.m_name;
			outConsumedFlags = eGFDF_isInvitingToSquadConsumed;
			break;
		}
		if (fi.AreAnyFlagsSet(eGFDF_hasBeenInvitedToSquad) && !fi.AreAnyFlagsSet(eGFDF_hasBeenInvitedToSquadConsumed))
		{
			newInviteFound=true;
			fi.AddFlags(eGFDF_hasBeenInvitedToSquadConsumed);
			outName = fi.m_name;
			outConsumedFlags = eGFDF_hasBeenInvitedToSquadConsumed;
			break;
		}
	}

	return newInviteFound;
}

void CGameFriendsMgr::ScheduleFriendsListUpdate( bool onlyIfRequired/*=false*/ )
{
	GFMDbgLog("CGameFriendsMgr::ScheduleFriendsListUpdate()");

	if (!onlyIfRequired || m_lastFriendUpdateFailed)
	{
		m_scheduleAFriendListUpdate=true;
	}
}

void CGameFriendsMgr::ScheduleUpdateAllFriendsEvent( )
{
	GFMDbgLog("CGameFriendsMgr::ScheduleUpdateAllFriendsEvent()");

	m_scheduleAnUpdateAllFriendsEvent=true;
}

const bool CGameFriendsMgr::IsOnValidFriendsScreen() const
{
	if(CWarningsManager* pWarningsMgr = g_pGame->GetWarnings())
	{
		if (pWarningsMgr->IsCustomWarningActive(CQuickSquadPopUp::GetQuickSquadPopUpName()))
		{
			return true;
		}
	}

	return false;
}

void CGameFriendsMgr::ShowGamercard(const TGameFriendId userId)
{
#if defined(XENON) || defined(PS3)
	SGameFriendData* pMate = GetFriendByInternalId(userId);
	if(pMate && pMate->m_userId.IsValid())
	{
		ICryLobbyUI *pLobbyUI = gEnv->pNetwork->GetLobby()->GetLobbyUI();
		uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
		if (pLobbyUI)
		{
			ECryLobbyError error = pLobbyUI->ShowGamerCard(userIndex, pMate->m_userId, NULL, NULL, NULL);
			if (error != eCLE_Success)
			{
				CryLog("ShowGamerCard CGameFriendsMgr : Id:%d, Error:%d", userId, (int)error);
			}
		}
	}
	else
	{
		CryLog("ShowGamerCard CGameFriendsMgr : Invalid user Id %d", userId);
	}
#endif
}

void CGameFriendsMgr::AcceptSquadInvite( const TGameFriendId userId )
{
	GFMDbgLog( "CGameFriendsMgr::AcceptSquadInvite" );
	
	SGameFriendData* pMate = GetFriendByInternalId( userId );
	if( pMate && pMate->AreAnyFlagsSet(eGFDF_isInvitingToSquad))
	{
		ICrysis3Friends *pFriends = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby()->GetCrysis3Friends();
		if (pFriends)
		{
			pFriends->FriendsAcceptSquadInvite(g_pGame->GetExclusiveControllerDeviceIndex(), pMate->m_userId, NULL, NULL, NULL);
		}

		pMate->RemoveFlags(eGFDF_isInvitingToSquad|eGFDF_isInvitingToSquadConsumed);
		ScheduleUpdateAllFriendsEvent();
	}
}

void CGameFriendsMgr::DeclineSquadInvite( const TGameFriendId userId )
{
	GFMDbgLog( "CGameFriendsMgr::DeclineSquadInvite" );

	SGameFriendData* pMate = GetFriendByInternalId( userId );
	if( pMate && pMate->AreAnyFlagsSet(eGFDF_isInvitingToSquad))
	{
		pMate->RemoveFlags(eGFDF_isInvitingToSquad|eGFDF_isInvitingToSquadConsumed);
		ScheduleUpdateAllFriendsEvent();
	}
}


#if GFM_ENABLE_EXTRA_DEBUG

void CGameFriendsMgr::PopulateWithDummyData()
{
	const int existingNumberOfFriends = m_friendsList.m_friends.size();
	const int numberOfNewFriendsToAdd = GAME_FRIENDS_LIST_MAX - existingNumberOfFriends;

	string name;
	for(int i=0; i<numberOfNewFriendsToAdd; ++i)
	{
		SGameFriendData friendInfo;

		if(i%4==0)
		{
			friendInfo.m_name.Format("WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW");
		}
		else
		{
			friendInfo.m_name.Format("DummyPlayerGamespyFriend%00000d", i);
		}

		friendInfo.AddFlags(eGFDF_isFriend);

		const int whichState = i%8;
		switch( whichState )
		{
		case 0:
			// do nothing.
			break;
		case 1:
			friendInfo.m_onlineState = eLFS_Online;
			break;
		case 2:
			friendInfo.AddFlags(eGFDF_isInvitingToMatch);
			friendInfo.m_onlineState = eLFS_Online;
			break;
		case 3:
			friendInfo.AddFlags(eGFDF_hasBeenInvitedToMatch);
			friendInfo.m_onlineState = eLFS_Online;
			break;
		case 4:
			{
				static bool online = false;
				online = !online;
				if (online)
				{
					friendInfo.AddFlags(eGFDF_friendRequestPending);
				}
			}
			break;
		case 5:
			{
				static bool online = false;
				online = !online;
				if (online)
				{
					friendInfo.AddFlags(eGFDF_wantsToBeYourFriend);
				}
			}
			break;
		case 6:
			{
				static bool online = false;
				online = !online;

				if (online)
				{
					friendInfo.AddFlags(eGFDF_friendDeletePending);
				}
			}
			break;
		case 7:
			//randomise
			friendInfo.m_onlineState = (ELobbyFriendStatus)(rand()%3);
			if (rand()%8==0)
			{
				friendInfo.AddFlags(eGFDF_isCachedFriend);
			}

			if (friendInfo.AreAnyFlagsSet(eGFDF_isCachedFriend))
			{
				if (rand()%2==0)
				{
					friendInfo.AddFlags(eGFDF_friendRequestPending);
				}
				if (rand()%2==0)
				{
					friendInfo.AddFlags(eGFDF_wantsToBeYourFriend);
				}
			}
			else
			{
				if (rand()%2==0)
				{
					friendInfo.AddFlags(eGFDF_isInvitingToMatch);
				}
				if (rand()%2==0)
				{
					friendInfo.AddFlags(eGFDF_hasBeenInvitedToMatch);
				}
				if (rand()%2==0)
				{
					friendInfo.AddFlags(eGFDF_isInLocalSquad);
				}
				if (rand()%2==0)
				{
					friendInfo.AddFlags(eGFDF_isPartyMember);
				}
				if (rand()%2==0)
				{
					friendInfo.AddFlags(eGFDF_friendDeletePending);
				}
			}
			break;
		}

		if( friendInfo.IsOnline() )
		{
			switch((rand()%3))
			{
			case 0: friendInfo.m_richPres = "a dummy player is online"; break;
			case 1: friendInfo.m_richPres = "a dummy player is pretending to be in a lobby"; break;
			case 2: friendInfo.m_richPres = "Not playing TIA on Pier17"; break;
			}
		}
		else
		{
			friendInfo.m_richPres = "a dummy player is offline";
		}

		// Copy in the new data.
		friendInfo.m_userId = 0;
		friendInfo.m_isDebug = true;

		// put the new data into the vector of mates, note this will increment the internal-Id.
		m_friendsList.m_friends.push_back(friendInfo);
	}

	ScheduleUpdateAllFriendsEvent();
}

void CGameFriendsMgr::ClearDummyData()
{
	bool foundDebugUser = false;
	do
	{
		foundDebugUser = false;
		TFriendsList::iterator it = m_friendsList.m_friends.begin();
		const TFriendsList::const_iterator end = m_friendsList.m_friends.end();
		for(; it!=end; it++)
		{
			SGameFriendData* myFriend = &(*it);
			if(myFriend->m_isDebug)
			{
				foundDebugUser = true;
				m_friendsList.m_friends.erase(it);
				break;
			}
		}
	}
	while(foundDebugUser);
	ScheduleUpdateAllFriendsEvent();
}

/*static*/ void CGameFriendsMgr::CmdPopulateWithDummyData(IConsoleCmdArgs *pArgs)
{
	if(CGameFriendsMgr* pGameFriendsMgr = g_pGame->GetGameFriendsMgr() )
	{
		const int numArgs = pArgs->GetArgCount();
		bool on = true;
		if(numArgs >= 2)
		{
			on = (0!=atoi(pArgs->GetArg(1)));
		}

		if( on )
		{
			pGameFriendsMgr->PopulateWithDummyData();
		}
		else
		{
			pGameFriendsMgr->ClearDummyData();
		}
	}
}


#if IMPLEMENT_PC_BLADES
/*static*/ void CGameFriendsMgr::CmdSearchForUser(IConsoleCmdArgs *pArgs)
{
	if(CGameFriendsMgr* pGameFriendsMgr = g_pGame->GetGameFriendsMgr() )
	{
		const int numArgs = pArgs->GetArgCount();
		if(numArgs > 1)
		{
			const char* pSearchName = pArgs->GetArg(1);
			GFMDbgLog("CGameFriendsMgr::CmdSearchForUser %s", pSearchName);
			pGameFriendsMgr->StartFriendSearch( pSearchName );
		}
	}
}
#endif // ~IMPLEMENT_PC_BLADES

#endif // GFM_ENABLE_EXTRA_DEBUG

//.............................................................................................................
//.............................................................................................................

#if IMPLEMENT_PC_BLADES

void CGameFriendsMgr::UpdateFriendsRichPresence(const float dtime)
{
	const float timeout = m_richPresenceTimeOut-dtime;
	const bool timedout = (timeout<0.0f);
	m_richPresenceTimeOut = timedout ? 3.0f : timeout;

	TFriendsList& friends = m_friendsList.m_friends;
	int numFriends = friends.size(); // may change as we don't count dummy 

	if( timedout && (numFriends>0) )
	{
		if((m_richPresenceTaskId==CryLobbyInvalidTaskID))
		{
			CryUserID* newFriendUserIds = new CryUserID[numFriends];

			TFriendsList::iterator itF = friends.begin();
			const TFriendsList::const_iterator endF = friends.end();
			for(int i=0; itF!=endF; itF++, i++)
			{
				const SGameFriendData& existingFriendInfo = (*itF);

				if(!existingFriendInfo.IsFriend())
				{
					numFriends--;
					i--;
					continue;
				}

				if(existingFriendInfo.AreAnyFlagsSet(eGFDF_friendDeletePending))
				{
					numFriends--;
					i--;
					continue;
				}

#if GFM_ENABLE_EXTRA_DEBUG
				if(existingFriendInfo.m_isDebug)
				{
					numFriends--;
					i--;
					continue;
				}
#endif //GFM_ENABLE_EXTRA_DEBUG

				newFriendUserIds[i] = existingFriendInfo.m_userId;
			}

			// Trigger a task to get this new user's rich presence.
			ICryFriendsManagement* pCryFriendsMgmt = gEnv->pNetwork->GetLobby()->GetFriendsManagement();
			uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
			if(pCryFriendsMgmt && numFriends)
			{
				//using the array of user id given above : CryUserID newFriendUserIds[numFriends];
				ECryLobbyError error = pCryFriendsMgmt->FriendsManagementGetStatus( userIndex, newFriendUserIds, numFriends, &m_richPresenceTaskId, FriendRequestRichPresCallback, this);
				if(error!=eCLE_Success)
				{
					m_richPresenceTaskId = CryLobbyInvalidTaskID;
					GFMDbgLog( "Failed to start rich pressence task!" );
				}
			}
			SAFE_DELETE_ARRAY(newFriendUserIds);
		}
		else
		{
			GFMDbgLog( "Not updating richpres, task in progress.");
		}
	}
}

bool CGameFriendsMgr::StartFriendSearch( const char* searchStr )
{
	assert(!m_searchQueryInProgress);

	ICryLobby* pLobby = gEnv->pNetwork->GetLobby();
	assert( pLobby );
	if( pLobby )
	{
		ICryFriendsManagement* pFriendsManager = pLobby->GetFriendsManagement();
		assert(pFriendsManager);
		if( pFriendsManager )
		{
			uint32 localUserIdx = g_pGame->GetExclusiveControllerDeviceIndex();
			SFriendManagementSearchInfo si;
			cry_strncpy( si.name, searchStr, CRYLOBBY_USER_NAME_LENGTH );
			m_searchString = searchStr;
			ECryLobbyError error = pFriendsManager->FriendsManagementFindUser(localUserIdx, &si, GFM_NUMBER_OF_FRIENDS_IN_RESULT, &m_searchTaskID, FriendsSearchCallback, NULL );
			if( error == eCLE_Success )
			{
				m_potentialFriends.clear();
				m_searchQueryInProgress = true;

				EventListenerStartSearching(searchStr);

				return true;
			}
		}
	}	
	return false;
}

void CGameFriendsMgr::SendFriendRequest( const TGameFriendId userId )
{
	SGameFriendData* pMate = GetFriendByInternalId( userId );
	if( pMate && !pMate->IsFriend() )
	{
		SendFriendRequest(pMate->m_userId, pMate->m_name.c_str());
	}
}

void CGameFriendsMgr::SendFriendRequestFromSearch( const TPotentialGameFriendId userId )
{
	SPotentialFriendData* pPotentialFriend = GetSearchFriendDataByInternalId( userId );
	if (pPotentialFriend)
	{
		SendFriendRequest(pPotentialFriend->m_cryUserId, pPotentialFriend->m_name.c_str());
	}
}

void CGameFriendsMgr::SendFriendRequest( const CryUserID& inUserId, const char* name )
{
	GFMDbgLog( "SendFriendRequest" );
	INDENT_LOG_DURING_SCOPE();

	CryUserID userId = inUserId;

	if( userId.IsValid() && name )
	{
		ICryLobby* pLobby = gEnv->pNetwork->GetLobby();
		assert( pLobby );
		if( pLobby )
		{
			ICryFriendsManagement* pFriendsManager = pLobby->GetFriendsManagement();
			assert(pFriendsManager);
			if( pFriendsManager )
			{
				uint32 localUserIdx = g_pGame->GetExclusiveControllerDeviceIndex();
				GFMDbgLog( "Sending friend request (ICryFriendsManagement), requesting %s (%p) to be my friend", name, userId.get() );
				INDENT_LOG_DURING_SCOPE();
				const ECryLobbyError error = pFriendsManager->FriendsManagementSendFriendRequest(localUserIdx, &userId, 1, NULL, SendFriendRequestCallback, (void*)this);
				
				gfmassert(error == eCLE_Success); // temp debug assert;
				if( error == eCLE_Success )
				{
					SGameFriendData* pMate = GetFriendByCryUserId( userId );
					if (!pMate)
					{
						GFMDbgLog( "Friend %s (%p) not in friend lists, creating a new friend cache for them", name, userId.get() );
						pMate = CreateCachedFriend(userId, "<cached send friend request>");
					}

					if (pMate && !pMate->IsFriend())
					{
						pMate->AddFlags(eGFDF_friendRequestPending);
						m_userBeingAdded = userId;

						ICryFriendsManagement* pCryFriendsMgmt = gEnv->pNetwork->GetLobby()->GetFriendsManagement();
						if(pCryFriendsMgmt)
						{
							uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
							GFMDbgLog( "Starting a search for '%s's _real_ name.", name );
							ECryLobbyError error = pCryFriendsMgmt->FriendsManagementGetName( userIndex, &userId, 1, NULL, FriendRequestEventGetNameCallback, this );

							switch(error)
							{
							case eCLE_Success:
							{
								//...
								GFMDbgLog( "Request sent for friend's real name, have '%s'", name );
	
								CMatchInvitePopupWidget *pPopupWidget = g_pGame->GetWarnings()->GetMatchInvitePopup();
								pPopupWidget->AddPopupMessage(CHUDUtils::LocalizeString("@ui_friend_invite_sent"));

								break;
							}
							default :
								GFMDbgLog( "Request failed for friend's real name, have '%s'", name );
								break;
							}
						}
					}
				}
			}
		}
	}
	else
	{
		GFMDbgLog( "Invalid Data!" );
	}
}

void CGameFriendsMgr::AcceptFriendRequest( const TGameFriendId userId )
{
	GFMDbgLog( "AcceptFriendRequest" );
	INDENT_LOG_DURING_SCOPE();

	SGameFriendData* pMate = GetFriendByInternalId( userId );
	if( pMate && !pMate->IsFriend() )
	{
		ICryLobby* pLobby = gEnv->pNetwork->GetLobby();
		assert( pLobby );
		if( pLobby )
		{
			ICryFriendsManagement* pFriendsManager = pLobby->GetFriendsManagement();
			assert(pFriendsManager);
			if( pFriendsManager )
			{
				uint32 localUserIdx = g_pGame->GetExclusiveControllerDeviceIndex();
				GFMDbgLog( "Accepting Friends Request (ICryFriendsManagement), new friend should be %s", pMate->m_name.c_str() );
				INDENT_LOG_DURING_SCOPE();
				CryUserID gsUserId = pMate->m_userId;
				const ECryLobbyError error = pFriendsManager->FriendsManagementAcceptFriendRequest(localUserIdx, &(gsUserId), 1, NULL, AcceptFriendRequestCallback, (void*)this);

				gfmassert(error == eCLE_Success); // temp debug assert;
				if( error == eCLE_Success )
				{
					// OK, wait for call-backs and events.
					// friend should now appear in the list.
					ScheduleFriendsListUpdate();
				}
			}
		}
	}
	else
	{
		GFMDbgLog( "Cannot accept friend request as it is from an unknown user or someone that's already a friend" );
	}
}

void CGameFriendsMgr::DeclineFriendRequest( const TGameFriendId userId )
{
	GFMDbgLog( "DeclineFriendRequest" );
	INDENT_LOG_DURING_SCOPE();

	SGameFriendData* pMate = GetFriendByInternalId( userId );
	if( pMate && !pMate->IsFriend() )
	{
		ICryLobby* pLobby = gEnv->pNetwork->GetLobby();
		assert( pLobby );
		if( pLobby )
		{
			ICryFriendsManagement* pFriendsManager = pLobby->GetFriendsManagement();
			assert(pFriendsManager);
			if( pFriendsManager )
			{
				uint32 localUserIdx = g_pGame->GetExclusiveControllerDeviceIndex();
				GFMDbgLog( "CGameFriendsMgr: Rejecting Friends Request (ICryFriendsManagement) from %s", pMate->m_name.c_str() );
				INDENT_LOG_DURING_SCOPE();
				const ECryLobbyError error = pFriendsManager->FriendsManagementRejectFriendRequest(localUserIdx, &(pMate->m_userId), 1, NULL, DeclineFriendRequestCallback, (void*)this);

				gfmassert(error == eCLE_Success); // temp debug assert;
				if( error == eCLE_Success )
				{
					pMate->RemoveFlags(eGFDF_wantsToBeYourFriend|eGFDF_wantsToBeYourFriendConsumed);
					m_friendsList.RemoveFriendByInternalId(userId);

					ScheduleUpdateAllFriendsEvent();
				}
			}
		}
	}
}

void CGameFriendsMgr::AcceptMatchInvite( const TGameFriendId userId )
{
	GFMDbgLog( "AcceptMatchInvite" );
	INDENT_LOG_DURING_SCOPE();

	SGameFriendData* pMate = GetFriendByInternalId( userId );
	if( pMate )
	{
		ICryLobby* pLobby = gEnv->pNetwork->GetLobby();
		assert( pLobby );
		if( pLobby )
		{
			ICryFriendsManagement* pFriendsManager = pLobby->GetFriendsManagement();
			assert(pFriendsManager);
			if( pFriendsManager )
			{
				uint32 localUserIdx = g_pGame->GetExclusiveControllerDeviceIndex();
				GFMDbgLog( "CGameFriendsMgr: Accepting Match Invite (ICryFriendsManagement) from %s", pMate->m_name.c_str() );
				INDENT_LOG_DURING_SCOPE();
				const ECryLobbyError error = pFriendsManager->FriendsManagementAcceptInvite(localUserIdx, &(pMate->m_userId), NULL, AcceptMatchInviteCallback, (void*)this);

				gfmassert(error == eCLE_Success); // temp debug assert;
				if( error == eCLE_Success )
				{
					GFMDbgLog( "CGameFriendsMgr: Accepting Match Invite, success" );

					pMate->RemoveFlags(eGFDF_isInvitingToMatch|eGFDF_isInvitingToMatchConsumed|eGFDF_hasBeenInvitedToMatch);
					ScheduleFriendsListUpdate();
				}
				else
				{
					GFMDbgLog( "CGameFriendsMgr: Accepting Match Invite, FAILED!" );
				}
			}
		}
	}
	else
	{
		GFMDbgLog( "CGameFriendsMgr: Accepting Match Invite, failed to find friend!" );
	}
}

void CGameFriendsMgr::DeclineMatchInvite( const TGameFriendId userId )
{
	INDENT_LOG_DURING_SCOPE();
	// No ICryFriendsManagement interface
	SGameFriendData* pMate = GetFriendByInternalId( userId );
	
	GFMDbgLog( "CGameFriendsMgr: Declining match invite. userId=%d; pMate=%p; pMate->m_name=%s", userId, pMate, pMate ? pMate->m_name.c_str() : "NULL" );

	if( pMate )
	{
		pMate->RemoveFlags(eGFDF_isInvitingToMatch|eGFDF_isInvitingToMatchConsumed);

		ScheduleUpdateAllFriendsEvent();	// update the quick squad popup to remove this invite
	}
}

void CGameFriendsMgr::RequestRemoveFriend( const TGameFriendId userId )
{
	GFMDbgLog( "RequestRemoveFriend" );
	INDENT_LOG_DURING_SCOPE();

	SGameFriendData* pMate = GetFriendByInternalId( userId );
	if( pMate && pMate->IsFriend() )
	{
		ICryLobby* pLobby = gEnv->pNetwork->GetLobby();
		assert( pLobby );
		if( pLobby )
		{
			ICryFriendsManagement* pFriendsManager = pLobby->GetFriendsManagement();
			assert(pFriendsManager);
			if( pFriendsManager )
			{
				uint32 localUserIdx = g_pGame->GetExclusiveControllerDeviceIndex();
				GFMDbgLog( "Removing Friend %s (%03d | %p)", pMate->m_name.c_str(), pMate->m_internalId, pMate->m_userId.get() );
				INDENT_LOG_DURING_SCOPE();
				const ECryLobbyError error = pFriendsManager->FriendsManagementRevokeFriendStatus(localUserIdx, &(pMate->m_userId), 1, NULL, RemoveFriendCallback, (void*)this);

				gfmassert(error == eCLE_Success); // temp debug assert;
				if( error == eCLE_Success )
				{
					// OK, wait for call-back
					pMate->AddFlags(eGFDF_friendDeletePending);
					ScheduleFriendsListUpdate();
				}
			}
		}
	}
}

//.............................................................................................................
/// Callbacks

/*static*/ void CGameFriendsMgr::SendFriendRequestCallback(CryLobbyTaskID taskID, ECryLobbyError error, void* pCbArg)
{
	GFMDbgLog( "CGameFriendsMgr::SendFriendRequestCallback" );

	gfmassert(error == eCLE_Success);
	assert(pCbArg);
	if( CGameFriendsMgr* pGfm = (CGameFriendsMgr*)pCbArg )
	{
#if GFM_ENABLE_EXTRA_DEBUG
		SGameFriendData* pMate = pGfm->GetFriendByCryUserId(pGfm->m_userBeingAdded);
		assert(pMate);
#endif //GFM_ENABLE_EXTRA_DEBUG
		pGfm->m_userBeingAdded = 0;
	}
}

/*static*/ void CGameFriendsMgr::AcceptFriendRequestCallback(CryLobbyTaskID taskID, ECryLobbyError error, void* pCbArg)
{
	GFMDbgLog( "CGameFriendsMgr::AcceptFriendRequestCallback" );
	INDENT_LOG_DURING_SCOPE();

	gfmassert(error == eCLE_Success);
	assert(pCbArg);
	if( CGameFriendsMgr* pGfm = (CGameFriendsMgr*)pCbArg )
	{
		//...
	}
}

/*static*/ void CGameFriendsMgr::DeclineFriendRequestCallback(CryLobbyTaskID taskID, ECryLobbyError error, void* pCbArg)
{
	GFMDbgLog( "CGameFriendsMgr::DeclineFriendRequestCallback" );
	INDENT_LOG_DURING_SCOPE();

	gfmassert(error == eCLE_Success);
	assert(pCbArg);
	if( CGameFriendsMgr* pGfm = (CGameFriendsMgr*)pCbArg )
	{
		//...
	}

}

/*static*/ void CGameFriendsMgr::AcceptMatchInviteCallback(CryLobbyTaskID taskID, ECryLobbyError error, void* pCbArg)
{
	GFMDbgLog( "CGameFriendsMgr::AcceptMatchInviteCallback" );

	gfmassert(error == eCLE_Success);
	switch(error)
	{
	case eCLE_Success:
		//...
		GFMDbgLog( "CGameFriendsMgr::AcceptMatchInviteCallback(): Match Invite sent ok, sucess" );
		break;
	default :
		GFMDbgLog( "CGameFriendsMgr::AcceptMatchInviteCallback() : FAILED!" );
		FriendsSafeWarning("FriendsInternalError");
		break;
	}
}

/*static*/ void CGameFriendsMgr::RemoveFriendCallback(CryLobbyTaskID taskID, ECryLobbyError error, void* pCbArg)
{
	GFMDbgLog( "CGameFriendsMgr::RemoveFriendCallback" );

	gfmassert(error == eCLE_Success);
	switch(error)
	{
	case eCLE_Success:
		{
			GFMDbgLog( "CGameFriendsMgr::RemoveFriendCallback(): success" );
			CGameFriendsMgr* pGfm = static_cast<CGameFriendsMgr*>(pCbArg);
			if(pGfm)
			{
				pGfm->ScheduleFriendsListUpdate();
			}
		}
		break;
	default :
		GFMDbgLog( "CGameFriendsMgr::RemoveFriendCallback() : FAILED!" );
		FriendsSafeWarning("FriendsInternalError");
		break;
	}
}


/*static*/ void CGameFriendsMgr::FriendRequestEventGetNameCallback(CryLobbyTaskID taskID, ECryLobbyError error, SFriendInfo* pInfo, uint32 numUserIDs, void* pCbArg)
{
	GFMDbgLog( "FriendRequestEventGetNameCallback" );
	INDENT_LOG_DURING_SCOPE();
	switch( error )
	{
	case eCLE_TooManyTasks: 
		{
			FriendsSafeWarning("FriendsInternalError");
		}
		break;
	case eCLE_InvalidRequest:
	case eCLE_NotConnected:
	case eCLE_UserNotSignedIn:
	case eCLE_TimeOut:
		{
		}
		break;
	case eCLE_Success :
		{
			GFMDbgLog( "FriendRequestEventGetNameCallback: Success" );
			if( CGameFriendsMgr* pGfm = static_cast<CGameFriendsMgr*>(pCbArg) )
			{
				for(int i=0; i<numUserIDs; i++ )
				{
					SFriendInfo& friendInfo = pInfo[i];
					CryUserID userId = friendInfo.userID;

					SGameFriendData* pMate = pGfm->GetFriendByCryUserId( userId );
					if (pMate)
					{
						if( stricmp( pMate->m_name.c_str(), friendInfo.name )) // NOT the same, name has changed!
						{
							GFMDbgLog( " Already known as '%s' changing to '%s' (%03d | %p)", pMate->m_name.c_str(), friendInfo.name, pMate->m_internalId, friendInfo.userID.get() );
							pMate->m_name = friendInfo.name;
							pMate->m_havename = true;
							pGfm->ScheduleUpdateAllFriendsEvent();

							if (pMate->AreAnyFlagsSet(eGFDF_wantsToBeYourFriend) && !pMate->AreAnyFlagsSet(eGFDF_wantsToBeYourFriendConsumed))
							{
								if (gEnv->bMultiplayer) // only show the popup in MP. It's the only place you can do anything about it!
								{
									CMatchInvitePopupWidget *pPopupWidget = g_pGame->GetWarnings()->GetMatchInvitePopup();
									pPopupWidget->AddPopupMessage(CHUDUtils::LocalizeString("@ui_friend_invite_received", friendInfo.name));
								}

								pMate->AddFlags(eGFDF_wantsToBeYourFriendConsumed); // consume the flags so no rogue invite popups appear should this user's name change
							}
						}
					}
					else
					{
						GFMDbgLog( "Friend getting name for not found, creating new cached data for %s & requesting friends list", friendInfo.name );
						pMate = pGfm->CreateCachedFriend(userId, friendInfo.name);
						if (pMate)
						{
							pMate->m_havename = true;
							pGfm->ScheduleFriendsListUpdate();
						}
					}
				}
			}
		}
		break;
	default :
		{
			GameWarning( "!Unhandled error type on search (%d)", error );
		}
		break;
	}
}

/*static*/ void CGameFriendsMgr::FriendRequestRichPresCallback(CryLobbyTaskID taskID, ECryLobbyError error, SFriendStatusInfo* pInfo, uint32 numUserIDs, void* pCbArg)
{
	CGameFriendsMgr* pGfm = static_cast<CGameFriendsMgr*>(pCbArg);

	assert(pGfm);
	if(pGfm)
	{
		pGfm->m_richPresenceTaskId = CryLobbyInvalidTaskID;
	}

	switch( error )
	{
	case eCLE_TooManyTasks: 
		{
			FriendsSafeWarning("FriendsInternalError");
		}
		break;
	case eCLE_InvalidRequest:
		{
			FriendsSafeWarning("InvalidFriendRequest");
		}
		break;
	case eCLE_Success :
		{
			assert(pInfo);
			assert(numUserIDs>0);

			GFMDbgLog( "Recieved rich pres information : " );
			SGameFriendData* pMate = NULL;
			if(pGfm)
			{
				for(int i=0; i<numUserIDs; i++)
				{
					const SFriendStatusInfo& info = pInfo[i];
					pMate = pGfm->GetFriendByCryUserId(info.userID);
					if(pMate)
					{
						CryFixedStringT<MAX_PRESENCE_STRING_SIZE> localisedRp;
						if( info.statusString==strstr(info.statusString, "@mp_rp_gameplay") )
						{
#if USE_CRYLOBBY_GAMESPY
							CryFixedStringT<MAX_PRESENCE_STRING_SIZE> toUnPack(info.statusString);
							CGameBrowser::UnpackRecievedInGamePresenceString(localisedRp,toUnPack);
#endif
						}
						else if( 0==stricmp("offline", info.statusString) )
						{
							localisedRp = CHUDUtils::LocalizeString("@menu_rp_offline");
						}
						else
						{
							localisedRp = CHUDUtils::LocalizeString(info.statusString);
						}

						if(0!=pMate->m_richPres.compare(localisedRp.c_str()))
						{
							pMate->m_richPres = localisedRp.c_str();
							pGfm->ScheduleUpdateAllFriendsEvent();
						}

						GFMDbgLog( "FriendRequestRichPresCallback() Updated RichPres for '%s'(%p) : Status'%s'(%d)", pMate->m_name.c_str(), info.userID.get(), info.statusString, info.status );
					}
					else
					{
						GFMDbgLogAlways( "FriendRequestRichPresCallback() Failed to find friend data for a friend (%p) we just got rich presence for. This shouldn't happen!", info.userID.get() );
					}
				}
			}
		}
		break;
	default :
		{
			GameWarning( "!Unhandled error type on search" );
		}
		break;
	}
}

/*static*/ void CGameFriendsMgr::FriendsSearchCallback(CryLobbyTaskID taskID, ECryLobbyError error, SFriendInfo* pInfo, uint32 numUserIDs, void* pCbArg)
{
	CGameFriendsMgr* pGfm = g_pGame->GetGameFriendsMgr();

	bool searchSuccessful = false;
	bool setNoNewFriendsFound = false;

	if(pGfm)
	{
		pGfm->m_searchQueryInProgress = false; // it is now ok to search again
		pGfm->m_searchTaskID = CryLobbyInvalidTaskID; 

		if( error == eCLE_Success )
		{
			if( numUserIDs == 0 )
			{
				if( CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu() )
				{
					searchSuccessful = false;
				}
			}
			else
			{
				assert(pInfo);
				for(int i=0; i<numUserIDs; i++)
				{
					const SFriendInfo& inPotentialMate = pInfo[i];
					SPotentialFriendData potentialMate;

					potentialMate.m_name = inPotentialMate.name;
					potentialMate.m_cryUserId = inPotentialMate.userID;

					const size_t size = pGfm->m_potentialFriends.size();
					const SGameFriendData* pMate = pGfm->GetFriendsList().GetFriendDataByCryUser( inPotentialMate.userID );
					const bool alreadyExists = (pMate ? true : false);
					if( !alreadyExists && size < GFM_NUMBER_OF_FRIENDS_IN_RESULT )
					{
						pGfm->m_potentialFriends.push_back( potentialMate );
					}
				}

				if( (pGfm->m_potentialFriends.size()==0) &&  (numUserIDs>0) )
				{
					setNoNewFriendsFound = true;
					searchSuccessful = false;
				}
				else
				{
					searchSuccessful = true;
				}
			}
		}
	}
	else
	{
		assert(!"Unhandled networking error");
	}

	pGfm->EventListenerFinishedSearching();
}


//.............................................................................................................
/// Event listeners
/*static*/ void CGameFriendsMgr::ListenerFriendRequest(UCryLobbyEventData eventData, void *userParam)
{
	GFMDbgLog( "ListenerFriendRequest" );

	assert(userParam);
	if( CGameFriendsMgr* pGfm = static_cast<CGameFriendsMgr*>(userParam) )
	{
		CryUserID userId = eventData.pFriendIDData->m_user;
		SGameFriendData* pMate = pGfm->GetFriendByCryUserId( userId );
		if (!pMate)
		{
			pMate = pGfm->CreateCachedFriend(userId, "<cached friend request>");
		}

		if (pMate)
		{
			GFMDbgLog( "%s wants to be your friend. isFriend:%d isCached:%d", pMate->m_name.c_str(), pMate->IsFriend(), pMate->IsCachedFriend() );
			if (!pMate->IsFriend())
			{
				pMate->AddFlags(eGFDF_wantsToBeYourFriend);

				ICryFriendsManagement* pCryFriendsMgmt = gEnv->pNetwork->GetLobby()->GetFriendsManagement();
				uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();

				if(pCryFriendsMgmt)
				{
					ECryLobbyError error = pCryFriendsMgmt->FriendsManagementGetName( userIndex, &userId, 1, NULL, FriendRequestEventGetNameCallback, pGfm );
					if( error == eCLE_Success )
					{
						pGfm->ScheduleUpdateAllFriendsEvent();
					}
				}
			}
			else
			{
				GFMDbgLogAlways( "Trying to add a friends request for someone that's already a friend - %s", pMate->m_name.c_str() );
			}
		}
	}
}
#endif // IMPLEMENT_PC_BLADES

/*static*/ void CGameFriendsMgr::ListenerFriendAuthorised(UCryLobbyEventData eventData, void *userParam)
{
	GFMDbgLog( "ListenerFriendAuthorised" );

	assert(userParam);
	if( CGameFriendsMgr* pGfm = static_cast<CGameFriendsMgr*>(userParam) )
	{
#if GFM_ENABLE_EXTRA_DEBUG
		CryUserID userId = eventData.pFriendIDData->m_user;
		SGameFriendData* pMate = pGfm->GetFriendByCryUserId( userId );
		if(pMate)
		{
			GFMDbgLogAlways( "Got a friend-authorisation for %s", pMate->m_name.c_str());
		}
		else
		{
			GFMDbgLogAlways( "Got a friend-authorisation for unknown user - probably accepted our friend request while we were offline");
		}
#endif
		pGfm->ScheduleFriendsListUpdate();
	}
}

/*static*/ void CGameFriendsMgr::ListenerFriendRevoked(UCryLobbyEventData eventData, void *userParam)
{
	GFMDbgLog( "ListenerFriendRevoked" );

	assert(userParam);
	if( CGameFriendsMgr* pGfm = static_cast<CGameFriendsMgr*>(userParam) )
	{
		CryUserID userId = eventData.pFriendIDData->m_user;
		SGameFriendData* pMate = pGfm->GetFriendByCryUserId( userId );
		assert( pMate );
		if(pMate)
		{
			GFMDbgLogAlways( "Got a friend-revoke for %s", pMate->m_name.c_str() );
			bool bUpdateRequired = false;
			
			if (pMate->IsOnlyFriend() || pMate->IsOnlyCachedFriend())
			{
				GFMDbgLogAlways( "Removing friend" );
				pGfm->GetFriendsList().RemoveFriend( userId );
				bUpdateRequired = true;
			}
			else if (pMate->IsFriend())
			{
				GFMDbgLogAlways( "Unsetting m_isFriend" );
				pMate->RemoveFlags(eGFDF_isFriend);
				bUpdateRequired = true;
			}

			if (bUpdateRequired)
			{
				pGfm->ScheduleUpdateAllFriendsEvent();
			}
		}
		else
		{
			GFMDbgLogAlways( "Got a friend-revoke but don't have a friends list, expecting this user to NOT be in the friends list when it arrives!" );
		}
	}
}

/*static*/ void CGameFriendsMgr::ListenerFriendsChanged( UCryLobbyEventData eventData, void *userParam )
{
	GFMDbgLog( "ListenerFriendsChanged" );

	assert(userParam);
	if (CGameFriendsMgr* pGfm = static_cast<CGameFriendsMgr*>(userParam))
	{
		pGfm->ScheduleFriendsListUpdate();
	}
}

#if IMPLEMENT_PC_BLADES
/*static*/ void CGameFriendsMgr::ListenerFriendOnlineStatus(UCryLobbyEventData eventData, void *userParam)
{
	GFMDbgLog( "ListenerFriendOnlineStatus" );
	assert(userParam);
	if( CGameFriendsMgr* pGfm = static_cast<CGameFriendsMgr*>(userParam) )
	{
		CryUserID userId = eventData.pFriendOnlineStateData->m_user;
		EOnlineState onlineState = eventData.pFriendOnlineStateData->m_curState;

		SGameFriendData* pMate = pGfm->GetFriendByCryUserId( userId );

		if (!pMate)
		{
			GFMDbgLogAlways( " Got a online state update from a friend you don't even know about! Creating new cached friend.");
			pMate = pGfm->CreateCachedFriend(userId, "<cached online state>");
		}

		if (pMate)
		{
			if (!pMate->IsFriend())
			{
				pGfm->ScheduleFriendsListUpdate();
			}

			switch( onlineState )
			{
			case eOS_SignedOut:
				pMate->m_onlineState = eLFS_Offline;
				break;
			case eOS_SignedIn:
				pMate->m_onlineState = eLFS_OnlineSameTitle; // You can only be online if you're playing the game on PC, so it's always same title.
				break;
			case eOS_SigningIn:
				// don't care.
				break;
			case eOS_Unknown: // fall through intentional
			default :
				GameWarning("CGameFriendsMgr: Unknown user online status");
				break;
			}

			pGfm->ScheduleUpdateAllFriendsEvent();
		}
	}
}

SPotentialFriendData* CGameFriendsMgr::GetSearchFriendDataByInternalId( const TPotentialGameFriendId internalId )
{
	TPotentialFriendsArray::iterator it = m_potentialFriends.begin();
	const TPotentialFriendsArray::const_iterator end = m_potentialFriends.end();
	for(; it!=end; it++)
	{
		SPotentialFriendData* pFriend = &(*it);
		if( pFriend->m_internalId == internalId )
		{
			return pFriend;
		}
	}
	return NULL;
}


void CGameFriendsMgr::CancelSearchTask()
{
	if (m_searchTaskID != CryLobbyInvalidTaskID)
	{
		ICryLobby* pLobby = gEnv->pNetwork->GetLobby();
		assert( pLobby );
		if( pLobby )
		{
			ICryFriendsManagement* pFriendsManager = pLobby->GetFriendsManagement();
			assert(pFriendsManager);
			if( pFriendsManager )
			{
				pFriendsManager->CancelTask(m_searchTaskID);
			}
		}
	}

	m_searchTaskID = CryLobbyInvalidTaskID;
	m_searchQueryInProgress = false;
}


#endif // IMPLEMENT_PC_BLADES

SGameFriendData* CGameFriendsMgr::CreateCachedFriend(CryUserID userId, const char* pName)
{
	SGameFriendData friendInfo;
	friendInfo.m_name = pName; 
	friendInfo.m_userId = userId; 
	friendInfo.AddFlags(eGFDF_isCachedFriend);

	GFMDbgLog("CreateCachedFriend() Added user '%s' (userId:%s) as a cached friend.", pName, userId.get()->GetGUIDAsString().c_str());
	
	return m_friendsList.AddFriend(friendInfo);
}

/*static*/ void CGameFriendsMgr::ListenerMatchInvite(UCryLobbyEventData eventData, void *userParam)
{
	GFMDbgLog( "ListenerMatchInvite" );

	assert(userParam);
	if( CGameFriendsMgr* pGfm = static_cast<CGameFriendsMgr*>(userParam) )
	{
		CryUserID userId = eventData.pFriendMesssageData->m_user;
		const char *pMessageType = eventData.pFriendMesssageData->m_message;
		if (!strcmp(pMessageType, FRIENDS_MESSAGE_SQUAD_INVITE))
		{
			CryLog("CGameFriendsMgr::ListenerInviteRequested() squad invite received");

			SGameFriendData* pMate = pGfm->GetFriendByCryUserId( userId );
			if (!pMate)
			{
				GFMDbgLogAlways( " Got a squad invite from a friend you don't even know about! Creating new cached friend");
				pMate = pGfm->CreateCachedFriend(userId, "<cached match invite>");
			}

			if (pMate && !pMate->AreFlagsSet(eGFDF_isInvitingToSquad) && gEnv->bMultiplayer)	// Ignore squad invites if we're in SP
			{
				pMate->AddFlags(eGFDF_isInvitingToSquad);
				pGfm->ScheduleUpdateAllFriendsEvent();
			}
#if 0
			ICrysis3Friends *pFriends = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby()->GetCrysis3Friends();
			if (pFriends)
			{
				pFriends->FriendsAcceptSquadInvite(g_pGame->GetExclusiveControllerDeviceIndex(), userId, NULL, NULL, NULL);
			}
#endif
		}
#if IMPLEMENT_PC_BLADES
		else if (!strcmp(pMessageType, FRIENDS_MESSAGE_GAME_INVITE))
		{
			GFMDbgLogAlways( "Got a match-invite" );
			SGameFriendData* pMate = pGfm->GetFriendByCryUserId( userId );
			if (!pMate)
			{
				GFMDbgLogAlways( " Got a match invite from a friend you don't even know about! Creating new cached friend");
				pMate = pGfm->CreateCachedFriend(userId, "<cached match invite>");
			}

			if (pMate && !pMate->AreFlagsSet(eGFDF_isInvitingToMatch))
			{
				GFMDbgLogAlways( " Got a match invite from a friend %s.", pMate->m_name.c_str());
				pMate->AddFlags(eGFDF_isInvitingToMatch);
				pGfm->ScheduleUpdateAllFriendsEvent();
			}
		}
#endif
	}
}

/*static*/ void CGameFriendsMgr::ListenerOnlineState( UCryLobbyEventData eventData, void* pUserParam )
{
	if(eventData.pOnlineStateData)
	{
		CGameFriendsMgr*	pThis = static_cast< CGameFriendsMgr* >( pUserParam );

		uint32 currentUserIndex = g_pGame->GetExclusiveControllerDeviceIndex();
		uint32 currentGameMgrUserIndex = pThis->GetCurrentUserControllerIndex();

		if ( eventData.pOnlineStateData->m_curState == eOS_SignedIn )
		{
			CryLog("CGameFriendsMgr::ListenerOnlineState eOS_SignedIn %u, currentGameMgrUserIndex:%u", eventData.pOnlineStateData->m_user, currentGameMgrUserIndex);

			if (eventData.pOnlineStateData->m_user == currentUserIndex)
			{
				if (currentUserIndex != currentGameMgrUserIndex)
				{
					// User has changed, disable last user
					pThis->Enabled(false);
				}

				if (!pThis->IsEnabled())
				{
					// User has signed in, enable friends mgr
					pThis->Enabled(true);
				}
			}
		}
		else if ( eventData.pOnlineStateData->m_curState == eOS_SignedOut )
		{
			CryLog("CGameFriendsMgr::ListenerOnlineState eOS_SignedOut %u, currentGameMgrUserIndex:%u", eventData.pOnlineStateData->m_user, currentGameMgrUserIndex);
			if (eventData.pOnlineStateData->m_user == currentGameMgrUserIndex)
			{
				pThis->Enabled(false);
			}
		}
	}
}

/*static*/ void CGameFriendsMgr::ListenerPartyMembers( UCryLobbyEventData eventData, void* pUserParam )
{
	CGameFriendsMgr*	pThis = static_cast< CGameFriendsMgr* >( pUserParam );
	if (pThis->IsEnabled())
	{
		const SCryLobbyPartyMembers *partyMembers = eventData.pPartyMembers;

		GFMDbgLog("CGameFriendsMgr::ListenerPartyMembers() numPartyMembers=%d", partyMembers->m_numMembers);
		pThis->UpdateAllPartyMembers(partyMembers);
	}
	else
	{
		GFMDbgLog("CGameFriendsMgr::ListenerPartyMembers() we're not enabled so ignoring this party member update.");
	}
}

void CGameFriendsMgr::RequestFriendsPlaygroupDetails(Crysis3PlaygroupSearchCallback pCb)
{
	int numFriends = m_friendsList.m_friends.size();
	if (numFriends > 0)
	{
		CryUserID userIds[64];
		int numUserIds = 0;
		for (int i = 0; (i < numFriends) && (i < 64); ++ i)
		{
			SGameFriendData *pInfo = &m_friendsList.m_friends[i];
			if (!pInfo->AreAnyFlagsSet(eGFDF_isLocal) && pInfo->m_userId.IsValid())
			{
				userIds[numUserIds ++] = pInfo->m_userId;
			}
		}
		if (numUserIds)
		{
			gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby()->GetPlaygroups()->GetPlaygroupDetailsByUsers(userIds, numUserIds, NULL, pCb, this);
		}
	}
}

void CGameFriendsMgr::RequestUpdateFriendsPlaygroupDetails()
{
	RequestFriendsPlaygroupDetails(&CGameFriendsMgr::UpdateFriendsPlaygroupDetails);
}

/*static*/ void CGameFriendsMgr::UpdateFriendsPlaygroupDetails(CryLobbyTaskID taskID, ECryLobbyError error, SPlaygroupSearchDetails *pResults, int numResults, void *arg)
{
	GFMDbgLog("CGameFriendsMgr::UpdateFriendsPlaygroupDetails()");

	CGameFriendsMgr *pThis = (CGameFriendsMgr *)arg;

	CRY_ASSERT(error == eCLE_Success);
	if (error != eCLE_Success)
	{
		CryLog("CGameFriendsMgr::UpdateFriendsPlaygroupDetails() failed error=%d", error);
		return;
	}

	// search for any of our friends that are currently NOT in playgroups
	int numFriends = pThis->m_friendsList.m_friends.size();
	for (int i=0; i<numFriends; i++ )
	{
		SGameFriendData *pData = &pThis->m_friendsList.m_friends[i];
		pData->RemoveFlags(eGFDF_isInPublicSquad|eGFDF_isInPrivateSquad|eGFDF_isInFriendsSquad|eGFDF_isInPublicGameSession|eGFDF_isInPrivateGameSession);
		bool foundFriend=false;

		for (int j=0; j<numResults; j++)
		{
			if (pData->m_userId == pResults[j].userId)
			{
				foundFriend=true;

				bool isSquadLeader = (pResults[j].userId == pResults[j].leaderId);
				pData->AddFlags(eGFDF_isInSquad);
				if (isSquadLeader)
				{
					pData->AddFlags(eGFDF_squadLeader);
				}
				else
				{
					pData->RemoveFlags(eGFDF_squadLeader);
				}
			
				GFMDbgLog("CGameFriendsMgr::UpdateFriendsPlaygroupDetails()  user %s (%s) in playgroup", pData->m_name.c_str(), isSquadLeader ? "leader" : "member");
				
				const char *pSquadName = "";
				const char *pLeaderName = "";

				for (int k=0; k<pResults[j].attributes.numAttributes; k++)
				{
					if (!strcmp(pResults[j].attributes.attributes[k].strName, PLAYGROUP_STATUS_ATTRIBUTE))
					{
						int status = atoi(pResults[j].attributes.attributes[k].strAttribute);
						pData->m_squadState = status;

						GFMDbgLog("CGameFriendsMgr::UpdateFriendsPlaygroupDetails()  status=%d", status);
					}
					else if (!strcmp(pResults[j].attributes.attributes[k].strName, PLAYGROUP_NAME_ATTRIBUTE))
					{
						pSquadName = pResults[j].attributes.attributes[k].strAttribute;
						GFMDbgLog("CGameFriendsMgr::UpdateFriendsPlaygroupDetails()  name=%s", pSquadName);
					}
					else if (!strcmp(pResults[j].attributes.attributes[k].strName, PLAYGROUP_MEMBERS_ATTRIBUTE))
					{
						int numMembers = atoi(pResults[j].attributes.attributes[k].strAttribute);
						pData->m_numSquadMembers = numMembers;
						GFMDbgLog("CGameFriendsMgr::UpdateFriendsPlaygroupDetails()  numMembers=%d", numMembers);
					}
					else if (!strcmp(pResults[j].attributes.attributes[k].strName, PLAYGROUP_OPEN_STATUS_ATTRIBUTE))
					{
						CSquadManager::ESquadOpenState openStatus = (CSquadManager::ESquadOpenState) atoi(pResults[j].attributes.attributes[k].strAttribute);
						switch (openStatus)
						{
						case CSquadManager::eSOS_Public:
							pData->AddFlags(eGFDF_isInPublicSquad);
							break;
						case CSquadManager::eSOS_Private:
							pData->AddFlags(eGFDF_isInPrivateSquad);
							break;
						case CSquadManager::eSOS_FriendsOnly:
							pData->AddFlags(eGFDF_isInFriendsSquad);
							break;
						}
					}
					else if (!strcmp(pResults[j].attributes.attributes[k].strName, PLAYGROUP_GAME_TYPE_ATTRIBUTE))
					{
						CSquadManager::EGameType gameType = (CSquadManager::EGameType) atoi(pResults[j].attributes.attributes[k].strAttribute);
						if (gameType == CSquadManager::eGT_Public)
						{
							pData->AddFlags(eGFDF_isInPublicGameSession);
						}
						else if (gameType == CSquadManager::eGT_Private)
						{
							pData->AddFlags(eGFDF_isInPrivateGameSession);
						}
					}
					else if (!strcmp(pResults[j].attributes.attributes[k].strName, PLAYGROUP_LEADER_ATTRIBUTE))
					{
						pLeaderName = pResults[j].attributes.attributes[k].strAttribute;
						GFMDbgLog("CGameFriendsMgr::UpdateFriendsPlaygroupDetails()  leaderName=%s", pLeaderName);
					}
				}

				bool bChatRestricted = g_pGame->GetGameLobbyManager()->IsChatRestricted();
				if ((pSquadName[0] == '\0') || bChatRestricted)
				{
					pData->m_squadName = CHUDUtils::LocalizeString("@ui_squad_default_name", pLeaderName);
				}
				else
				{
					pData->m_squadName = pSquadName;
				}

				break;
			}
		}

		if (!foundFriend)
		{
			pData->m_squadName.clear();
			pData->m_squadState=0;
			pData->m_numSquadMembers=0;
			pData->RemoveFlags(eGFDF_isInSquad|eGFDF_squadLeader);
		}
	}

	pThis->EventFriendsPlaygroupDetailsUpdated();
}

#if GFM_ENABLE_EXTRA_DEBUG
/*static*/ void CGameFriendsMgr::CmdGetFriendPlaygroupDetails( IConsoleCmdArgs *pArgs )
{
	CGameFriendsMgr *pThis = g_pGame->GetGameFriendsMgr();
	if (pThis)
	{
		pThis->RequestFriendsPlaygroupDetails(&CGameFriendsMgr::GetPlaygroupDetailsByUsersCb);
	}
}

/*static*/ void CGameFriendsMgr::GetPlaygroupDetailsByUsersCb(CryLobbyTaskID taskID, ECryLobbyError error, SPlaygroupSearchDetails *pResults, int numResults, void *arg)
{
	CGameFriendsMgr *pThis = (CGameFriendsMgr *)arg;

	CryLog("CGameFriendsMgr::GetPlaygroupDetailsByUsersCb, result=%d", error);
	for (int i = 0; i < numResults; ++ i)
	{
		SGameFriendData *pData = pThis->m_friendsList.GetFriendDataByCryUser(pResults[i].userId);
		if (pData)
		{
			CryLog("  user %s (%s) in playgroup", pData->m_name.c_str(), (pResults[i].userId == pResults[i].leaderId) ? "leader" : "member");

			for (int j = 0; j < pResults[i].attributes.numAttributes; ++ j)
			{
				if (!strcmp(pResults[i].attributes.attributes[j].strName, PLAYGROUP_STATUS_ATTRIBUTE))
				{
					int status = atoi(pResults[i].attributes.attributes[j].strAttribute);
					CryLog("  status=%d", status);
				}
				else if (!strcmp(pResults[i].attributes.attributes[j].strName, PLAYGROUP_NAME_ATTRIBUTE))
				{
					CryLog("  name=%s", pResults[i].attributes.attributes[j].strAttribute);
				}
				else if (!strcmp(pResults[i].attributes.attributes[j].strName, PLAYGROUP_MEMBERS_ATTRIBUTE))
				{
					int numMembers = atoi(pResults[i].attributes.attributes[j].strAttribute);
					CryLog("  numMembers=%d", numMembers);
				}
			}
		}
		else
		{
			CryLog("  unknown user in results = %s", pResults[i].userId.get()->GetGUIDAsString().c_str());
		}
	}
}

/*static*/ void CGameFriendsMgr::CmdSendSquadInvite( IConsoleCmdArgs *pArgs )
{
	CGameFriendsMgr *pThis = g_pGame->GetGameFriendsMgr();
	if (pThis && (pArgs->GetArgCount() > 1))
	{
		const char *pRequestedName = pArgs->GetArg(1);
		int numFriends = pThis->m_friendsList.m_friends.size();
		for (int i = 0; (i < numFriends) && (i < 64); ++ i)
		{
			SGameFriendData *pInfo = &pThis->m_friendsList.m_friends[i];
			if (!stricmp(pInfo->m_name.c_str(), pRequestedName))
			{
				gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby()->GetCrysis3Friends()->FriendsSendSquadInvite(0, &pInfo->m_userId, 1, NULL, NULL, NULL);
			}
		}
	}
}

/*static*/ void CGameFriendsMgr::CmdSendRequestSquadInvite( IConsoleCmdArgs *pArgs )
{
	CGameFriendsMgr *pThis = g_pGame->GetGameFriendsMgr();
	if (pThis && (pArgs->GetArgCount() > 1))
	{
		const char *pRequestedName = pArgs->GetArg(1);
		int numFriends = pThis->m_friendsList.m_friends.size();
		for (int i = 0; (i < numFriends) && (i < 64); ++ i)
		{
			SGameFriendData *pInfo = &pThis->m_friendsList.m_friends[i];
			if (!stricmp(pInfo->m_name.c_str(), pRequestedName))
			{
				gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby()->GetCrysis3Friends()->FriendsSendRequestSquadInvite(0, pInfo->m_userId, NULL, NULL, NULL);
			}
		}
	}
}
#endif


// play nice with selotaped compiling
#undef GFMDbgLog
#undef GFMDbgLogAlways
#undef GFMDbgLogCond
#undef GFMDbgLogAlwaysCond

