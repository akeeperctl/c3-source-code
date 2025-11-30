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
#ifndef ___SQUAD_H___
#define ___SQUAD_H___

#include "ICryLobby.h"
#include "GameMechanismManager/GameMechanismBase.h"
#include "Network/Squad/ISquadEventListener.h"
#include "Network/Lobby/AutoLockData.h"
#include "Network/Lobby/SessionNames.h"
#include "Network/Lobby/GameUserPackets.h"
#include "Network/Lobby/GameLobby.h"
#include "Network/LobbyTaskQueue.h"
#include "Network/Lobby/GameLobbyManager.h"

#define SQUADMGR_MAX_SQUAD_SIZE			(MAX_PLAYER_LIMIT / 2)

#define SQUADMGR_NUM_STORED_KICKED_SESSION 8

#define PLAYGROUP_STATUS_ATTRIBUTE "status"
#define PLAYGROUP_NAME_ATTRIBUTE "name"
#define PLAYGROUP_MEMBERS_ATTRIBUTE "members"
#define PLAYGROUP_INVITES_ATTRIBUTE "invited"
#define PLAYGROUP_OPEN_STATUS_ATTRIBUTE "open"
#define PLAYGROUP_GAME_TYPE_ATTRIBUTE "game"
#define PLAYGROUP_LEADER_ATTRIBUTE "leader"

class CSquadManager : public CGameMechanismBase,
											public IGameWarningsListener
{
private:
	typedef std::vector<ISquadEventListener*> TSquadEventListenersVec;

public:
	enum EGameSessionChange
	{
		eGSC_JoinedNewSession,
		eGSC_LeftSession,
		eGSC_LobbyMerged,
		eGSC_LobbyMigrated,
	};

	enum ESquadStatus
	{
		eSS_Unknown,
		eSS_Idle,
		eSS_InLobby,
		eSS_InGame,
		eSS_MatchMaking,
	};

	enum ESquadOpenState
	{
		eSOS_Public,
		eSOS_FriendsOnly,
		eSOS_Private,

		eSOS_Last
	};

	enum EGameType
	{
		eGT_None,
		eGT_Public,
		eGT_Private,
	};

	CSquadManager();
	virtual ~CSquadManager();

	// Squad Event Listeners
	void RegisterSquadEventListener(ISquadEventListener *pListener);
	void UnregisterSquadEventListener(ISquadEventListener *pListener);

	void EventListenerSquaddieAdded(CryUserID userId);
	void EventListenerSquaddieRemoved(CryUserID userId);
	void EventListenerSquaddieUpdated(CryUserID userId);
	void EventListenerSquadLeaderChanged(CryUserID oldLeaderId, CryUserID newLeaderId);
	void EventListenerSquadEvent(ISquadEventListener::ESquadEventType eventType);
	void EventListenerSquadNameChanged();
	// ~Squad Event Listeners

	virtual void Update(float dt);

	inline bool HaveSquadMates() const { return m_nameList.Size() > 1; }
	inline bool InCharge() const { return m_squadLeader; }
	inline bool InSquad() const { return (m_squadPlaygroupHandle != CryPlaygroupInvalidHandle); }
	inline bool SquadCreateFailed() const { return m_bSquadCreateFailed; }

	inline bool IsLeavingSquad() const { return m_leavingSession; }
	inline int GetSquadSize() const { return m_nameList.Size(); }
	inline CryPlaygroupHandle GetSquadPlaygroupHandle() { return m_squadPlaygroupHandle; }
	inline CryUserID GetSquadLeader() { return m_squadLeaderId; }
	inline ESquadStatus GetSquadStatus() { return m_squadStatus; }

	bool IsSquadMateByUserId(CryUserID userId);
	
	void GameSessionIdChanged(EGameSessionChange eventType, CrySessionID gameSessionId);
	void LeavingSessionWithSquad();

	bool JoinGameSession(CrySessionID gameSessionId, bool bIsMatchmakingSession);
	void TellMembersToLeaveGameSession();
	void RequestLeaveSquad();
	void RequestLeaveSquadThenGame(CGameLobbyManager::ELeavingSessionReason reason);

	void Enable(bool enable, bool allowCreate);
	CryUserID GetUserIDFromChannelID(int channelId);

	void LocalUserDataUpdated();

#if !defined(_RELEASE)
	static void CmdCreate(IConsoleCmdArgs* pCmdArgs);
	static void CmdLeave(IConsoleCmdArgs* pCmdArgs);
	static void CmdKick(IConsoleCmdArgs* pCmdArgs);
	static void CmdJoin(IConsoleCmdArgs* pCmdArgs);
	static void CmdSetName(IConsoleCmdArgs* pCmdArgs);
	static void CmdSetOpenState(IConsoleCmdArgs* pCmdArgs);
#endif

	// IGameWarningsListener
	virtual bool OnWarningReturn(THUDWarningId id, const char* returnValue);
	virtual void OnWarningRemoved(THUDWarningId id) {}
	// ~IGameWarningsListener

	void SetMultiplayer(bool multiplayer);
	bool GetSquadCommonDLCs(uint32 &commonDLCs);

	void JoinUsersSquad(CryUserID userId);
	void InviteAccepted(CryInviteID id);
	void JoinInvite();
	inline void SetInvitePending(bool yesNo) { m_pendingInvite = yesNo; }

	void OnGameSessionStarted();
	void OnGameSessionEnded();
	void OnLobbyStateChange(ELobbyState newState);

	bool SquadsSupported();

	void KickPlayer(CryUserID userId);
	bool AllowedToJoinPlaygroup(CryUserID leaderId);
	void RemoveFromBannedList(CryUserID userId);
	void SetSquadName(const char *pName);
	const char *GetSquadName(); 
	bool SquadNameIsDefault() const { return m_squadName.empty(); }

	bool IsEnabled();

	const SSessionNames *GetSessionNames() const
	{
		return &m_nameList;
	}


	ICrysis3Playgroups* GetPlaygroupsComponent();

	const bool IsSquadSplitAcrossTeams() const; 

	ESquadOpenState GetSquadOpenState() const { return (m_gameType == eGT_Private) ? eSOS_Private : m_squadOpenState; }
	void SetSquadOpenState(ESquadOpenState newState);

	EGameType GetGameType() const { return m_gameType; }
	void SetGameType(EGameType gameType);

//////////////////////////////////////////////////////////////////////////
private:

	struct SKickedPlaygroup
	{
		CryUserID		m_leaderId;
		CTimeValue	m_timeKicked;
	};

	typedef CryFixedArray<SKickedPlaygroup, SQUADMGR_NUM_STORED_KICKED_SESSION> TKickedPlaygroupsArray;

	struct SPendingGameJoin
	{
		CrySessionID	m_sessionID;
		uint32				m_playlistID;
		int						m_restrictRank;
		int						m_requireRank;
		bool					m_isMatchmakingGame;
		bool					m_isValid;

		SPendingGameJoin()
		{
			Invalidate();
		}

		void Set(CrySessionID sessionID, bool isMatchmaking, uint32 playlistID, int restrictRank, int requireRank, bool isValid)
		{
			m_sessionID = sessionID;
			m_playlistID = playlistID;
			m_restrictRank = restrictRank;
			m_isMatchmakingGame = isMatchmaking;
			m_requireRank = requireRank;
			m_isValid = isValid;
		}

		void Invalidate()
		{
			Set(CrySessionInvalidID, false, 0, 0, 0, false);
		}

		bool IsValid()
		{
			return m_isValid;
		}
	};

	TSquadEventListenersVec   m_squadEventListeners;

	SSessionNames m_nameList;

	TKickedPlaygroupsArray m_kickedPlaygroups;
	string m_kickedUsername;

	CryPlaygroupHandle	m_squadPlaygroupHandle;

	CrySessionID m_currentGameSessionId;
	CrySessionID m_requestedGameSessionId;
	CrySessionID m_inviteSessionId;

	CryUserID m_squadLeaderId;
	CryUserID m_pendingKickUserId;

	CryUserID m_inviteOrJoinUserId;

	CryLobbyTaskID m_currentTaskId;
	CryLobbyTaskID m_profanityTaskId;

	ELobbyState	m_leaderLobbyState;
	CGameLobbyManager::ELeavingSessionReason m_leaveGameReason;

	SPendingGameJoin m_pendingGameJoin;

	float m_inviteJoiningTime;
	float m_joinSquadGameTime;

	ESquadStatus m_squadStatus;
	ESquadOpenState m_squadOpenState;
	EGameType m_gameType;

	bool m_squadLeader;
	bool m_isNewSquad;
	bool m_isNewSquadThisFrame;
	bool m_bMultiplayerGame;
	bool m_pendingInvite;
	bool m_bSessionStarted;
	bool m_bGameSessionStarted;
	bool m_sessionIsInvalid;
	bool m_leavingSession;
	bool m_bLeaveGameAfterSquad;
	bool m_bSquadCreateFailed;
	bool m_bJoinFromInvite;

	bool m_inPlaygroup;

	CLobbyTaskQueue m_taskQueue;

	CryFixedStringT<CRYLOBBY_USER_NAME_LENGTH> m_joinByNameStr;
	CryFixedStringT<IC3_PLAYGROUP_MAX_ATTRIBUTE_LENGTH> m_squadName;
	CryFixedStringT<IC3_PLAYGROUP_MAX_ATTRIBUTE_LENGTH> m_requestedSquadName;
	CryFixedStringT<IC3_PLAYGROUP_MAX_ATTRIBUTE_LENGTH> m_displaySquadName;

	struct SFlashSquadPlayerInfo
	{
		SFlashSquadPlayerInfo()
		{
			m_conId = 0;
			m_rank = 0;
			m_reincarnations = 0;
			m_isLocal = false;
			m_isSquadLeader = false;
		}
		
		CryFixedStringT<DISPLAY_NAME_LENGTH> m_nameString;
		uint32 m_conId;
		uint8 m_rank;
		uint8 m_reincarnations;
		bool m_isLocal;
		bool m_isSquadLeader;
	};

	static void ReportError(ECryLobbyError);

	void OnSquadLeaderChanged();
	void JoinUser(SCryUserInfoResult* user);
	void UpdateUser(SCryUserInfoResult* user);
	void LeaveUser(SCryUserInfoResult* user);

	void TaskFinished();
	bool CallbackReceived(CryLobbyTaskID taskId, ECryLobbyError result);

	void DeleteSession();
	void CleanUpSession();

	void RequestQueueJoinTask();
	
	ECryLobbyError DoCreateSquad(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId);
	ECryLobbyError DoJoinSquad(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId);
	ECryLobbyError DoLeaveSquad(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId);
	ECryLobbyError DoUpdateLocalUserData(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId);


	void JoinSessionFinished(CryLobbyTaskID taskID, ECryLobbyError error);
	void SquadSessionDeleted(ECryLobbyError error);

	void SquadJoinGame(CrySessionID sessionID, bool isMatchmakingGame, uint32 playlistID, int restrictRank, int requireRank);

	static void CreateCallbackX(CryLobbyTaskID taskID, ECryLobbyError error, CryPlaygroupHandle h, void* arg);
	static void JoinCallbackX(CryLobbyTaskID taskID, ECryLobbyError error, CryPlaygroupHandle h, void* arg);
	static void DeleteCallbackX(CryLobbyTaskID taskID, ECryLobbyError error, void* arg);
	static void GetPlaygroupActiveGameCallback( CryLobbyTaskID taskID, ECryLobbyError error, CrySessionID sessID, SMatchMakeParams* params, void* arg );
	static void SetAttributesCallback( CryLobbyTaskID taskID, ECryLobbyError error, void* arg );
	static void GetAttributesCallback( CryLobbyTaskID taskID, ECryLobbyError error, CryPlaygroupHandle h, SPlaygroupAttributes *pAttributes, void* arg );
	static void FriendsGetNameCallback(CryLobbyTaskID taskID, ECryLobbyError error, SFriendInfo* pInfo, uint32 numUserIDs, void* pCbArg);
	static void LookupPlaygroupByUserCallback(CryLobbyTaskID taskID, ECryLobbyError error, SPlaygroupSearchDetails *pResults, int numResults, void *arg);
	static void SquadNameProfanityCheckCallback( CryLobbyTaskID taskID, ECryLobbyError error, const char* pString, bool isProfanity, void* pArg );

	static void OnlineCallback(UCryLobbyEventData eventData, void *userParam);
	static void JoinUserCallbackX(UCryLobbyEventData eventData, void *userParam);
	static void LeaveUserCallbackX(UCryLobbyEventData eventData, void *userParam);
	static void UpdateOfflineState(CSquadManager* pSquadManager);
	static void SessionClosedCallbackX(UCryLobbyEventData eventData, void *userParam);
	static void KickedFromPlaygroupCallback(UCryLobbyEventData eventData, void *userParam);
	static void SessionSetLocalFlagsCallback(CryLobbyTaskID taskID, ECryLobbyError error, CrySessionHandle h, uint32 flags, void* pArg);
	static void LeaderChangedCallback(UCryLobbyEventData, void* pArg );
	static void PlaygroupUpdatedCallback(UCryLobbyEventData, void* pArg );

	static void TaskStartedCallback(CLobbyTaskQueue::ESessionTask task, void *pArg);

	void WriteAttributes(SPlaygroupAttributes &outAttributes) const;
	void ReadAttributes(const SPlaygroupAttributes &attributes);

	void UpdateSquadDisplayName();
};

#endif
