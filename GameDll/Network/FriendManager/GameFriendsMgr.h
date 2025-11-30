#ifndef __CGAMEFRIENDSMGR_H__
#define __CGAMEFRIENDSMGR_H__

//---------------------------------------------------------------------------

#include "Network/GameNetworkDefines.h"
#include "Network/FriendManager/GameFriendDefines.h"

//---------------------------------------------------------------------------

#include "Network/FriendManager/GameFriendData.h"
#include "Network/FriendManager/IGameFriendsEventListener.h"
#include "Network/Squad/ISquadEventListener.h"

#include <ICryFriends.h>
#include <ICryFriendsManagement.h>
#include <ICrysis3Lobby.h>

//---------------------------------------------------------------------------

#define GFM_NUMBER_OF_FRIENDS_IN_RESULT 10

//---------------------------------------------------------------------------

class CFriendsOverviewWidget;
typedef std::vector<SGameFriendData>     TFriendsList;
typedef std::vector<TGameFriendId>       TFriendIdList;
struct SPlaygroupSearchDetails;


//---------------------------------------------------------------------------
// SGameFriendsList
//     Storage for Game Friends
//---------------------------------------------------------------------------
struct SGameFriendsList
{
	SGameFriendsList();

	SGameFriendData*       AddFriend( const SGameFriendData& inFriendInfo );
	bool                   RemoveFriend( const CryUserID& userId );
	bool                   RemoveFriendByInternalId( const TGameFriendId internalId );
	void                   Clear() { m_friends.clear(); }

	SGameFriendData*       GetFriendDataByInternalId( const TGameFriendId userId );
	TFriendsList::iterator GetFriendDataIteratorByInternalId( const TGameFriendId userId );
	SGameFriendData*       GetFriendDataByCryUser( const CryUserID& userId );
	TFriendsList::iterator GetFriendDataIteratorByCryUser( const CryUserID& userId );

	const bool             HasFriends() const { return (m_friends.size() > 0); }

	SGameFriendData*       GetFriendDataByCryUserStr( const char* userIDStr );
	TFriendsList::iterator GetFriendDataIteratorByCryUserStr(  const char* userIDStr );

	TFriendsList           m_friends;
};
//---------------------------------------------------------------------------




//---------------------------------------------------------------------------
// CGameFriendsMgr
//     A class to manage and store friends & invites game side
//---------------------------------------------------------------------------
class CGameFriendsMgr : public ISquadEventListener
{
private:
	typedef std::vector<IGameFriendsEventListener*> TFriendsEventListenersVec;

public:
#if IMPLEMENT_PC_BLADES // -------- PC ONLY -----------------------------
	typedef std::vector<SPotentialFriendData> TPotentialFriendsArray;
	typedef CryFixedStringT<CRYLOBBY_USER_NAME_LENGTH> TFriendSearchString;
#endif // ~IMPLEMENT_PC_BLADES ------------------------------------------

public :

	// ctor/dtor
	CGameFriendsMgr();
	virtual ~CGameFriendsMgr();
	//~ctor/dtor

public :
	void Enabled(bool bEnabled);
	void Clear();

	ILINE	bool IsEnabled() const { return m_bEnabled; }
	ILINE uint32 GetCurrentUserControllerIndex() const { return m_localUserControllerIndex; }

	// Game Friend Event Listeners
	void RegisterGameFriendsEventListener(IGameFriendsEventListener *pListener);
	void UnregisterFriendsEventListener(IGameFriendsEventListener *pListener);
	// ~Game Friend Event Listeners

	// ISquadEventListener
	virtual void AddedSquaddie(CryUserID userId);
	virtual void RemovedSquaddie(CryUserID userId);
	virtual void UpdatedSquaddie(CryUserID userId);
	virtual void SquadLeaderChanged(CryUserID oldLeaderId, CryUserID newLeaderId);
	virtual void SquadNameChanged(const char *pInNewName) { }
	virtual void SquadEvent(ISquadEventListener::ESquadEventType eventType);
	// ~ISquadEventListener

	// Action Triggers
	void UpdateFriendsList();
	void SendMatchInvite(const TGameFriendId userId);
	void InvitePartyToSquad();
	void ShowGamercard(const TGameFriendId userId);
	void AcceptSquadInvite( const TGameFriendId userId );
	void DeclineSquadInvite( const TGameFriendId userId );
	// ~Action Trigger

	void       Update(float fDeltaTime);
#if GFM_ENABLE_EXTRA_DEBUG
	void			 DebugDumpFriendInfo();
#endif
	const bool GetNewInvite(TLobbyUserNameString &outName, uint32 &outConsumedFlags);
	void       ScheduleFriendsListUpdate(bool onlyIfRequired=false);
	void       ScheduleUpdateAllFriendsEvent();

	void       GetFriendsCounters(int *pOutFriendsOnline, int *pOutInvites, int *pOutSquaddies);
	void       UpdateLocalUserInfo();

	// friend-info
	SGameFriendData*          GetFriendByInternalId( const TGameFriendId userId );
	SGameFriendData*          GetFriendByCryUserId( const CryUserID& userId );
	SGameFriendsList&         GetFriendsList() { return m_friendsList; }
	//~friend-info
	
	uint32 GetNumPartyMembers();

#if IMPLEMENT_PC_BLADES // -------- PC ONLY -----------------------------
	// Action Triggers
	void UpdateFriendsRichPresence(const float dtime);
	bool StartFriendSearch( const char* searchStr );
	void SendFriendRequest( const TGameFriendId userId );
	void SendFriendRequestFromSearch( const TPotentialGameFriendId userId );
	void SendFriendRequest( const CryUserID& userId, const char* name );
	void AcceptFriendRequest( const TGameFriendId userId );
	void DeclineFriendRequest( const TGameFriendId userId );
	void AcceptMatchInvite( const TGameFriendId userId );
	void DeclineMatchInvite( const TGameFriendId userId );
	void RequestRemoveFriend( const TGameFriendId userId );
	// ~Action Trigger

	// searching
	SPotentialFriendData*					GetSearchFriendDataByInternalId( const TPotentialGameFriendId internalId );
	const TFriendSearchString&    GetFriendSearchString( ) const { return m_searchString; }
	const TPotentialFriendsArray& GetFriendSearchResults( ) const { return m_potentialFriends; }
	TPotentialFriendsArray&       GetFriendSearchResults( ){ return m_potentialFriends; }
	const bool                    IsSearchTaskActive() const { return m_searchQueryInProgress; }
	void													CancelSearchTask();
	//~searching
#endif // ~IMPLEMENT_PC_BLADES ------------------------------------------

	void RequestUpdateFriendsPlaygroupDetails();

private :
	void                            AddLocalUserFriend();
	void                            AddFriends( const SFriendInfo* pFriendInfo, const int size );

	SGameFriendData*                CreateCachedFriend(CryUserID userId, const char* pName);

	void														RemoveAllSquaddies();
	void														UpdateAllPartyMembers(const SCryLobbyPartyMembers *partyMembers);

	// Sent out Game Friend Event Listeners
	void														EventListenerFriendsUpdated();
	void														EventFriendsPlaygroupDetailsUpdated();
	void														EventListenerStartSearching(const char* pSearchString);
	void														EventListenerFinishedSearching();
	void														EventListenerFriendEvent(IGameFriendsEventListener::EFriendListenerEvent friendEvent);
	// ~Sent out Game Friend Event Listeners

	// Callbacks
	static void GetFriendsListCallback(CryLobbyTaskID taskID, ECryLobbyError error, SFriendInfo* pFriendInfo, uint32 numFriends, void* pArg);
	static void SendMatchInviteCallback(CryLobbyTaskID taskID, ECryLobbyError error, void* pCbArg);
	//~Callbacks
	
	// Utils
	const bool IsOnValidFriendsScreen() const;

#if GFM_ENABLE_EXTRA_DEBUG
	void PopulateWithDummyData();
	void ClearDummyData();
	static void CmdPopulateWithDummyData(IConsoleCmdArgs *pArgs);
	static void CmdGetFriendPlaygroupDetails(IConsoleCmdArgs *pArgs);
	static void GetPlaygroupDetailsByUsersCb(CryLobbyTaskID taskID, ECryLobbyError error, SPlaygroupSearchDetails *pResults, int numResults, void *arg);
	static void CmdSendSquadInvite(IConsoleCmdArgs *pArgs);
	static void CmdSendRequestSquadInvite(IConsoleCmdArgs *pArgs);
#if IMPLEMENT_PC_BLADES
	static void CmdSearchForUser(IConsoleCmdArgs *pArgs);
#endif // ~IMPLEMENT_PC_BLADES
#endif // ~GFM_ENABLE_EXTRA_DEBUG

#if IMPLEMENT_PC_BLADES // -------- PC ONLY -----------------------------
	// Callbacks
	static void SendFriendRequestCallback(CryLobbyTaskID taskID, ECryLobbyError error, void* pCbArg);
	static void AcceptFriendRequestCallback(CryLobbyTaskID taskID, ECryLobbyError error, void* pCbArg);
	static void DeclineFriendRequestCallback(CryLobbyTaskID taskID, ECryLobbyError error, void* pCbArg);
	static void AcceptMatchInviteCallback(CryLobbyTaskID taskID, ECryLobbyError error, void* pCbArg);
	static void RemoveFriendCallback(CryLobbyTaskID taskID, ECryLobbyError error, void* pCbArg);
	static void FriendRequestEventGetNameCallback(CryLobbyTaskID taskID, ECryLobbyError error, SFriendInfo* pInfo, uint32 numUserIDs, void* pCbArg);
	static void FriendRequestRichPresCallback(CryLobbyTaskID taskID, ECryLobbyError error, SFriendStatusInfo* pInfo, uint32 numUserIDs, void* pCbArg);
	static void FriendsSearchCallback(CryLobbyTaskID taskID, ECryLobbyError error, SFriendInfo* pInfo, uint32 numUserIDs, void* pCbArg);
	//tmplt void Callback(CryLobbyTaskID taskID, ECryLobbyError error, void* pCbArg);
	//~Callbacks

	// Event listeners
	static void ListenerFriendRequest(UCryLobbyEventData eventData, void *userParam);
	static void ListenerFriendOnlineStatus(UCryLobbyEventData eventData, void *userParam);
	//~Event listeners
#endif // ~IMPLEMENT_PC_BLADES ------------------------------------------
	static void ListenerFriendAuthorised(UCryLobbyEventData eventData, void *userParam);
	static void ListenerFriendRevoked(UCryLobbyEventData eventData, void *userParam);
	static void ListenerFriendsChanged(UCryLobbyEventData eventData, void *userParam);
	static void ListenerOnlineState(UCryLobbyEventData eventData, void *pUserParam);

	// Event listeners
	static void ListenerMatchInvite(UCryLobbyEventData eventData, void *userParam);
	static void ListenerPartyMembers( UCryLobbyEventData eventData, void* pUserParam );
	// ~Event listeners

	void RequestFriendsPlaygroupDetails(Crysis3PlaygroupSearchCallback pCb);
	static void UpdateFriendsPlaygroupDetails(CryLobbyTaskID taskID, ECryLobbyError error, SPlaygroupSearchDetails *pResults, int numResults, void *arg);

private :

	TFriendsEventListenersVec   m_friendsEventListeners; // Listener to send out FriendsManager events. e.g. Update display, started searching

	SGameFriendsList       m_friendsList;		// Uber list of all friends and possible friends - squaddies, xbox party members, friends, friend requests

	CryUserID              m_localUserId;
	uint32                 m_localUserControllerIndex;
	bool                   m_queryInProgress;
	bool                   m_bEnabled;
	bool                   m_signedIn;
	bool                   m_lastFriendUpdateFailed;
	bool                   m_scheduleAFriendListUpdate;
	bool                   m_scheduleAnUpdateAllFriendsEvent;

#if IMPLEMENT_PC_BLADES // -------- PC ONLY -----------------------------
	TPotentialFriendsArray m_potentialFriends;     // List of potential friends returned from the search results.
	TFriendSearchString    m_searchString;         // String for name searching for.
	CryLobbyTaskID         m_searchTaskID;         // Only 1 search at a time. Required to clear task if early exiting search
	CryLobbyTaskID         m_richPresenceTaskId;
	CryUserID              m_userBeingAdded;
	float                  m_richPresenceTimeOut;
	bool                   m_searchQueryInProgress;
#endif // ~IMPLEMENT_PC_BLADES ------------------------------------------
};
//---------------------------------------------------------------------------

#endif //__CGAMEFRIENDSMGR_H__
