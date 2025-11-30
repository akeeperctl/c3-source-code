#ifndef ___GAME_LOBBY_H___
#define ___GAME_LOBBY_H___

#include "ICryLobby.h"
#include "ICryMatchMaking.h"
#include "IGameLobbyEventListener.h"
#include "GameLobbyData.h"
#include "GameUserPackets.h"
#include "AutoLockData.h"
#include "SessionNames.h"
#include <CryFixedArray.h>
#include "Dogtag.h"
#include "FrontEnd/MenuData.h"
#include "Network/LobbyTaskQueue.h"
#include "Audio/AudioSignalPlayer.h"
#include "ICrysis3Lobby.h"
#include "TeamBalancing.h"
#include "FrontEnd/ErrorHandling.h"

struct SGameStartParams;
struct IFlashPlayer;
class CGameLobbyManager;
class CCryLobbyPacket;

#define MAX_CHATMESSAGE_LENGTH 128
#define NUM_CHATMESSAGES_STORED 32
#define CHAT_MESSAGE_POSTFIX "> "  // this gets used for the lobby chat and the ingame chat

#define LOBBY_SPECTATE_TEAM 3
#define SPECTATE_MAX_ALLOWED (MAX_PLAYER_LIMIT - 2)

#if (!defined(XENON) && !defined(PS3))
	#define ENABLE_CHAT_MESSAGES 1
#else
	#define ENABLE_CHAT_MESSAGES 0
#endif

#define MAX_USER_DATAS 32

#if !defined(_RELEASE)
#define ENSURE_ON_MAIN_THREAD \
	if (CGameLobby::s_mainThreadHandle != CryGetCurrentThreadId()) \
{ \
	CryLogAlways("*** FIX ME - NOT ON MAIN THREAD *** %s (%s:%d)", __FUNC__, __FILE__, __LINE__); \
	/* *((char*)NULL) = 0; */ \
}
#else
#define ENSURE_ON_MAIN_THREAD
#endif

#if ! defined (DEDICATED_SERVER)
#define TRACK_MATCHMAKING
#endif

//typedef void (*GameLobbyJoinCallback)(ECryLobbyError error, void* arg);

struct SPlayerScores
{
	SCryMatchMakingConnectionUID				m_playerId;
	int																	m_score;
	float																m_fracTimeInGame;
};


enum ELobbyState
{
	eLS_None,
	eLS_Initializing,	//join game for create game callbacks
	eLS_FindGame,
	eLS_JoinSession,
	eLS_WaitingForLobby,
	eLS_Lobby,
	eLS_PreGame,
	eLS_PostGame,
	eLS_Game,
	eLS_EndSession,
	eLS_GameEnded, //server only
	eLS_Leaving,
};


enum ELobbyVOIPState
{
	eLVS_off = 1,			// No voice available
	eLVS_on,					// Have voice and is not muted
	eLVS_muted,				// Has been muted - manually or by filter
	eLVS_mutedWrongTeam,	// Has been muted because they're on the other team
	eLVS_speaking,		// Voice is not muted and is speaking
};

enum ELobbyAutomaticVOIPType		/* Type of automatic voice muting */
{
	eLAVT_start = 0,
	eLAVT_off = 0,					// No automatic muting
	eLAVT_allButParty,			// Mute all but your squad
	eLAVT_all,							// Mute all
	eLAVT_end,
};

enum ELobbyVoteStatus
{
	eLVS_notVoted						= -1,
	eLVS_awaitingCandidates	=  0,
	eLVS_votedLeft					=  1,
	eLVS_votedRight					=  2,
};

enum ELobbyNetworkedVoteStatus
{
	eLNVS_NotVoted,
	eLNVS_VotedLeft,
	eLNVS_VotedRight,
};

enum ELobbyEntryType
{
	eLET_Lobby = 0,
	eLET_Squad,
	eLET_Matchmaking,
};

class CGameLobby : public IHostMigrationEventListener,
                   public IGameWarningsListener,
									 public ISystemEventListener
{
public:
	const static int SESSION_NAME_LENGTH = 32;

	enum EActiveStatus
	{
		eAS_Lobby,
		eAS_Game,
		eAS_EndGame,
		eAS_StartingGame,
	};

protected:

	typedef std::vector<IGameLobbyEventListener*> TGameLobbyEventListenersVec;
	TGameLobbyEventListenersVec m_gameLobbyEventListeners;

	struct SVotingChoiceInfo
	{
		void Reset()
		{
			m_levelName = "";
			m_gameRules = "";
			m_numVotes = 0;
		}

		CryFixedStringT<64> m_levelName;
		CryFixedStringT<32> m_gameRules;
		uint8 m_numVotes;
	};

	SCryLobbyUserData m_userData[eLDI_Num];
	SCrySessionData m_sessionData;

	CryLobbyTaskID m_currentTaskId;

	ELobbyState m_state;
	ELobbyState m_requestedState;

	CrySessionHandle m_currentSession;

	CryUserID m_pendingConnectUserId;
	CrySessionID m_pendingConnectSessionId;
	CryFixedStringT<SESSION_NAME_LENGTH> m_pendingConnectSessionName;

	CryFixedStringT<SESSION_NAME_LENGTH> m_currentSessionName;

#if USE_BLAZE_PC
	SDetailedServerInfo m_detailedServerInfo;
	CrySessionID m_requestedDetailedServerInfoId;
	bool m_bDetailedServerInfoWanted;
#endif

	SSessionNames m_nameList;

	uint32	m_sessionFavouriteKeyId;	// Session's associated user account as an id

	uint32 m_playListSeed;

	float m_leaveGameTimeout;
	float m_timeLobbyCountdownTimerReceived;
	float m_waitForEndGameResponsesTimer;

	SVotingChoiceInfo m_leftVoteChoice;
	SVotingChoiceInfo m_rightVoteChoice;

	uint8 m_highestLeadingVotesSoFar;
	
	bool m_leftHadHighestLeadingVotes;
	bool m_votingEnabled;
	bool m_votingClosed;
	bool m_leftWinsVotes;
	bool m_server;
	bool m_connectedToDedicatedServer;
	bool m_sessionUserDataDirty;
	bool m_squadDirty;
	bool m_isLeaving;
	bool m_stateHasChanged;
	bool m_clientReadyToReturnToLobby;
	bool m_sessionCleanedUp;

public:
	
	CGameLobby(CGameLobbyManager* pMgr);
	virtual ~CGameLobby();
	void Update( float dt );

	bool ReadyToCheckDLC();
	bool CheckDLCRequirements();

	void CancelSessionInit();
	bool IsCreatingOrJoiningSession();
	bool IsCurrentSessionId( CrySessionID id );

	bool JoinServer( CrySessionID sessionId, const char *sessionName, bool bRetryIfPassworded, bool invited = false );
	void JoinServerByUser( CryUserID userId, bool invited );
	void CreateSessionFromSettings( const char *pGameRules, const char *pLevelName );

	void FindGameCreateGame();
	void InitGameMatchmaking();

	bool ShouldCallMapCommand( const char * pLevelName, const char *pGameRules );
	void OnMapCommandIssued();
	void OnStartPlaylistCommandIssued();
	void OnLobbyChallengeChosen(int targetConnectionChannel);
	void OnSquadChallengeChosen(int targetConnectionChannel);
	void OnSquadChallengeProgressGained(int targetConnectionChannel);

	ILINE uint8 GetTotalNumMigrations() const {return m_totalNumMigrations;}
	ILINE float GetLastMigrationTimestamp() const {return m_lastMigrationTimeStamp;}
	
	inline ELobbyState GetState() { return m_state; }

	void SvFinishedGame();
	void ReturnToLobby();

#if ENABLE_CHAT_MESSAGES
	static void CmdChatMessage(IConsoleCmdArgs* pCmdArgs);
	static void CmdChatMessageTeam(IConsoleCmdArgs* pCmdArgs);
	void SendChatMessage(bool team, const char* message);
#endif

	static void CmdStartGame(IConsoleCmdArgs* pCmdArgs);
	static void CmdSetMap(IConsoleCmdArgs* pCmdArgs);
	static void CmdSetGameRules(IConsoleCmdArgs* pCmdArgs);
	static void CmdVote(IConsoleCmdArgs* pCmdArgs);

	static const char* GetValidGameRules(const char* gameRules, bool returnBackup=false);
	static CryFixedStringT<32> GetValidMapForGameRules(const char* inLevel, const char* gameRules, bool returnBackup=false);

	static void SetLocalUserData(uint8 * localUserData);
	int GetNumberOfExpectedClients() const;

	// UI Related
	bool IsGameLobbyScreen(EFlashFrontEndScreens screen);

	void SetChoosingGamemode(const bool bChoosingGamemode) { m_bChoosingGamemode = bChoosingGamemode; }
	void ResetLevelOverride() { m_uiOverrideLevel.clear(); }
	void UpdateStatusMessage(IFlashPlayer *pFlashPlayer);

	void SendChatMessagesToFlash(IFlashPlayer *pFlashPlayer);
	void SendUserListToFlash(IFlashPlayer *pFlashPlayer);
	void SendSessionDetailsToFlash(IFlashPlayer *pFlashPlayer, const char* levelOverride=0);
	void UpdateMatchmakingDetails(IFlashPlayer *pFlashPlayer, const char* status);
	void UpdateVotingInfoFlashInfo();
	void UpdateVotingCandidatesFlashInfo();
	void ResetFlashInfos();
	bool CanShowGamercard(CryUserID userId);
	void ShowGamercardByUserId(CryUserID userId);
	void GetDogtagInfoByChannel(int channelId, CDogtag::STagInfo &dogtagInfo);
	void GetDogtagInfoBySessionName(SSessionNames::SSessionName *pSessionName, CDogtag::STagInfo &dogtagInfo);
	void GetProgressionInfoByChannel(int channelId, uint8 &rank, uint8 &reincarnations);

	void GetPlayerNameFromChannelId(int channelId, CryFixedStringT<CRYLOBBY_USER_NAME_LENGTH> &name);
	void GetClanTagFromChannelId(int channelId, CryFixedStringT<CLAN_TAG_LENGTH> &name);
	void LocalUserDataUpdated();

	bool IsLocalChannelUser(int channelId);
	CryUserID GetLocalUserId();
	void GetLocalUserDisplayName(CryFixedStringT<DISPLAY_NAME_LENGTH> &displayName);
	bool GetPlayerDisplayNameFromEntity(EntityId entityId, CryFixedStringT<DISPLAY_NAME_LENGTH> &displayName);
	bool GetPlayerDisplayNameFromChannelId(int channelId, CryFixedStringT<DISPLAY_NAME_LENGTH> &displayName);
	bool GetPlayerNickNameFromChannelId(int channelId, CryFixedStringT<DISPLAY_NAME_LENGTH> &displayName);

	bool GetSpectatorStatusFromChannelId(int channelId);
	void SetLocalSpectatorStatus(bool spectator);

	ELobbyAutomaticVOIPType GetVOIPAutoMutingType() { return m_autoVOIPMutingType; }

	CryFixedStringT<CRYLOBBY_USER_GUID_STRING_LENGTH> GetGUIDFromActorID(EntityId actorId);
	CryUserID GetUserIDFromChannelID(int channelId);
	bool GetUserIDFromConnectionUID(const SCryMatchMakingConnectionUID conId, CryUserID &result);
	int GetTeamByChannelId(int channelId);
	SCryMatchMakingConnectionUID GetConnectionUIDFromChannelID(int channelId);
	bool GetConnectionUIDFromUserID(const CryUserID userId, SCryMatchMakingConnectionUID &result) const;
	CryPing GetCurrentPingToHost();

	inline void OnSquadChanged() { m_squadDirty = true; }

	void MutePlayerByChannelId(int channelId, bool mute, int reason);
	int GetPlayerMuteReason(CryUserID userId);
	ELobbyVOIPState GetVoiceState(int channelId);
	void CycleAutomaticMuting();
	void SetAutomaticMutingState(ELobbyAutomaticVOIPType newType);

	void ToggleShowSpectators() { m_bShowSpectators = !m_bShowSpectators; }

	void SessionStartFailed(ECryLobbyError error);
	void SessionEndFailed(ECryLobbyError error);

	void SetPrivateGame(bool enable);
	void SetPasswordedGame(bool enable);
	void SetMatchmakingGame(bool bMatchmakingGame);

	inline bool IsServer() { return m_server; }
	inline bool IsPrivateGame() const { return m_privateGame; }
	inline bool IsPasswordedGame() const { return  m_passwordGame; }
	inline bool IsOnlineGame() { return (gEnv->pNetwork->GetLobby()->GetLobbyServiceType() == eCLS_Online); }
	inline bool IsMatchmakingGame() { return m_bMatchmakingSession; }
	bool IsRankedGame() const;

	CryUserID GetHostUserId();
	
	inline bool IsCurrentlyInSession() { return m_currentSession != CrySessionInvalidHandle; }

	void SetCurrentLevelName(const char* pLevelName);
	inline const char* GetCurrentLevelName() { return m_currentLevelName.c_str(); }
	const char* GetCurrentGameModeName(const char* unknownStr="Unknown");

	const char* GetLoadingLevelName() { return m_loadingLevelName.c_str(); }
	const char* GetLoadingGameModeName() { return m_loadingGameRules.c_str(); }

	const SSessionNames &GetSessionNames() const 
	{ 
		return m_nameList; 
	}

	bool IsTaskInQueue(CLobbyTaskQueue::ESessionTask task) const;

	uint8 GetRandomSeed() const { return m_randomSeed; }
	bool IsStartGameDisabled() { return m_startGameDisabled; };

#if USE_BLAZE
	SGameReport_Player *CreatePlayerReport(uint32 channelId);	//will safely return existing report withotu creating if there is one
	SGameReport_Player *GetPlayerReport(int channelId);
	SGameReport_Player *GetLocalPlayerReport();
	SGameReport_PlayerOffline *GetLocalPlayerOfflineReport();
	SGameReport_Weapon *GetWeaponReport(uint16 weaponId);
	SGameReport_Perk *GetPerkReport( uint16 perkId );
	SGameReport_KillsByDamageType *GetKillsByDamageTypeReport(int channelId, uint16 damageTypeId);

	void MakeGameReport();
#endif

	void OnOptionsChanged();

	// IHostMigrationEventListener
	virtual EHostMigrationReturn OnInitiate(SHostMigrationInfo& hostMigrationInfo, HMStateType& state);
	virtual EHostMigrationReturn OnDisconnectClient(SHostMigrationInfo& hostMigrationInfo, HMStateType& state) { return IHostMigrationEventListener::Listener_Done; }
	virtual EHostMigrationReturn OnDemoteToClient(SHostMigrationInfo& hostMigrationInfo, HMStateType& state);
	virtual EHostMigrationReturn OnPromoteToServer(SHostMigrationInfo& hostMigrationInfo, HMStateType& state);
	virtual EHostMigrationReturn OnReconnectClient(SHostMigrationInfo& hostMigrationInfo, HMStateType& state) { return IHostMigrationEventListener::Listener_Done; }
	virtual EHostMigrationReturn OnFinalise(SHostMigrationInfo& hostMigrationInfo, HMStateType& state);
	virtual void OnComplete(SHostMigrationInfo& hostMigrationInfo) {}
	virtual EHostMigrationReturn OnTerminate(SHostMigrationInfo& hostMigrationInfo, HMStateType& state);
	virtual EHostMigrationReturn OnReset(SHostMigrationInfo& hostMigrationInfo, HMStateType& state);
	// ~IHostMigrationEventListener

	// IGameWarningsListener
	virtual bool OnWarningReturn(THUDWarningId id, const char* returnValue);
	virtual void OnWarningRemoved(THUDWarningId id);
	// ~IGameWarningsListener

	// ISystemEventListener
	virtual void OnSystemEvent( ESystemEvent event,UINT_PTR wparam,UINT_PTR lparam );
	// ~ISystemEventListener

	static void SetLobbyService(ECryLobbyService lobbyService);
	static THUDWarningId ShowErrorDialog(const ECryLobbyError error, const char* pDialogName, const char* pDialogParam, IGameWarningsListener* pWarningsListener);
	static bool IsSignInError(ECryLobbyError error);

	void StartFindGame();
	void SetQuickMatchRanked(bool bIsRanked);
	bool IsQuickMatchRanked() const { return m_quickMatchRanked; }
	void SetQuickMatchGameRules(const char *pGameRules);
	void LeaveSession(bool clearPendingTasks, bool bWasUserInitiated);

	void OnHaveLocalPlayer();

	uint16 GetSkillRanking(int channelId);
	
	void DebugAdvancePlaylist();

	void SetQuitting(bool yesNo) { m_bQuitting = yesNo; }

	eHostMigrationState GetMatchMakingHostMigrationState();
	void TerminateHostMigration();

	uint32 GetSessionFavouriteKeyId() const { return m_sessionFavouriteKeyId; }
	const char* GetSessionName();
	void GetSessionIDAsString(char* pOutString, int inBufferSize);
	
#if USE_BLAZE_PC
	void RequestDetailedServerInfo(CrySessionID sessionId);
	SDetailedServerInfo* GetDetailedServerInfo();
	void CancelDetailedServerInfoRequest();
#endif
	
	void UpdateDebugString();

	bool AllowCustomiseEquipment();
	void RefreshCustomiseEquipment();

	void AbortLoading();

	struct SChatMessage
	{
		SChatMessage()
		{
			Clear();
		}

		void Set(SCryMatchMakingConnectionUID inConId, int inTeamId, const char* inMessage)
		{
			if (inMessage)
			{
				if (strlen(inMessage) > MAX_CHATMESSAGE_LENGTH-1)
				{
					message.assign(inMessage, MAX_CHATMESSAGE_LENGTH-1);
				}
				else
				{
					message = inMessage;
				}
			}
			conId = inConId;
			teamId = inTeamId;
		}

		void Clear()
		{
			message.clear();
			conId = CryMatchMakingInvalidConnectionUID;
			teamId = 0;
		}

		CryFixedStringT<MAX_CHATMESSAGE_LENGTH> message;
		SCryMatchMakingConnectionUID conId;
		int teamId;
	};

	ILINE void LocalMessage(const SChatMessage* message) { RecievedChatMessage(message); }

	void QueueSessionUpdate();

	bool CheckRankRestrictions();
	void UpdatePreviousGameScores();

	inline CrySessionHandle GetCurrentSessionHandle() { return m_currentSession; }

	void RequestLeaveFromMenu(bool inTakeSquadWith);
	bool IsMidGameLeaving() const { return m_isMidGameLeaving; }

	void ChangeMap(const char *pMapName);
	void ChangeGameRules(const char *pGameRulesName);

	bool IsGameStarting() const { return (m_countdownStage == eCDS_Started); }

	bool IsBadServer(CrySessionID sessionId);
	EActiveStatus GetActiveStatus(const ELobbyState currentState) const;
	int32 CalculateAverageSkill();
	int32 GetCurrentLanguageId();

	bool UseLobbyTeamBalancing() const { return m_isTeamGame; }
	bool IsGameBalanced() const { return !m_isTeamGame || m_teamBalancing.IsGameBalanced(); }
	void OnPlayerSpawned(int channelId);
	void OnPlayerSwitchedTeam(int channelId, int teamId);
	
	// for Game Lobby Event Listeners
	void RegisterGameLobbyEventListener(IGameLobbyEventListener *pListener);
	void UnregisterGameLobbyEventListener(IGameLobbyEventListener *pListener);
	
	void EventInsertedUser(CryUserID inUserId, const char *inUserName);
	void EventSessionChanged(const CrySessionHandle inOldSession, const CrySessionHandle inNewSession);
	// ~for Game Lobby Event Listeners

	bool IsJoiningPlaygroupGame() const { return m_bJoiningByPlaygroup; }
	void RestartMatchMakingTask();

	void UpdateMuteAfterSquadChange();

#if USE_PC_PREMATCH
	void ForceBalanceTeams();
#endif

	// If adding any modes to this list, also need to add them to the matchmaking config on the blaze servers.
#define AEMultiplayerGameModeList(f) \
	f(eMPGM_TeamInstantAction) \
	f(eMPGM_InstantAction) \
	f(eMPGM_Gladiator) \
	f(eMPGM_CrashSite) \
	f(eMPGM_PowerStruggle) \
	f(eMPGM_CaptureTheFlag) \
	f(eMPGM_Extraction) \
	f(eMPGM_Assault)
	// ~If adding any modes to this list, also need to add them to the matchmaking config on the blaze servers.

	AUTOENUM_BUILDENUMWITHTYPE_WITHNUM(EMPGameMode, AEMultiplayerGameModeList, eMPGM_NUM_GAMEMODES);
	static const char* GetMPGameModeName(int index);

private:
	static const char* s_gameModeNames[];

	struct SFindGameResults
	{
		SFindGameResults(const char* name, CrySessionID sessionId, float score, bool bIsBadServer)
		{
			memcpy(&m_name, name, MAX_SESSION_NAME_LENGTH);
			m_sessionId = sessionId;
			m_score = score;
			m_isBadServer = (bIsBadServer ? 1 : 0);
		};

		char m_name[MAX_SESSION_NAME_LENGTH];
		CrySessionID m_sessionId;
		float m_score;
		uint8 m_isBadServer;
	};

	struct SFlashLobbyPlayerInfo
	{
		SFlashLobbyPlayerInfo()
		{
			m_conId=0;
			m_rank=0;
			m_reincarnations = 0;
			m_voiceState=0;
			m_teamId=0;

			m_entryType=eLET_Lobby;
			m_onLocalTeam=false;
			m_isLocal=false;
			m_isSquadMember=false;
			m_isSquadLeader=false;
		}

		CryFixedStringT<DISPLAY_NAME_LENGTH> m_nameString;
		uint32 m_conId;
		uint8 m_rank;
		uint8 m_reincarnations;
		uint8 m_voiceState;

		int m_teamId;
		ELobbyEntryType m_entryType;
		bool m_onLocalTeam;
		bool m_isLocal;
		bool m_isSquadMember;
		bool m_isSquadLeader;
	};

	struct SVotingFlashInfo
	{
		CryFixedStringT<64> votingStatusMessage;

		int  leftNumVotes;
		int  rightNumVotes;
		bool  votingClosed;
		bool  votingDrawn;
		bool  leftWins;
		bool  localHasCandidates;
		bool  localHasVoted;
		bool  localVotedLeft;
#ifndef _RELEASE
		bool  tmpWatchInfoIsSet;
#endif
		void Reset()
		{
			votingStatusMessage.clear();

			leftNumVotes = 0;
			rightNumVotes = 0;
			votingClosed = false;
			votingDrawn = false;
			leftWins = false;
			localHasCandidates = false;
			localHasVoted = false;
			localVotedLeft = false;
#ifndef _RELEASE
			tmpWatchInfoIsSet = false;
#endif
		}
	};
	
	struct SVotingCandidatesFlashInfo
	{
		CryFixedStringT<64>  leftLevelMapPath;
		CryFixedStringT<64>  leftLevelName;
		CryFixedStringT<32>  leftRulesName;
		CryFixedStringT<128>  leftLevelImage;
		CryFixedStringT<64>  rightLevelMapPath;
		CryFixedStringT<64>  rightLevelName;
		CryFixedStringT<32>  rightRulesName;
		CryFixedStringT<128>  rightLevelImage;

#ifndef _RELEASE
		bool  tmpWatchInfoIsSet;
#endif
		void Reset()
		{
			leftLevelMapPath.clear();
			leftLevelName.clear();
			leftRulesName.clear();
			leftLevelImage.clear();
			rightLevelMapPath.clear();
			rightLevelName.clear();
			rightRulesName.clear();
			rightLevelImage.clear();
#ifndef _RELEASE
			tmpWatchInfoIsSet = false;
#endif
		}
	};

	typedef CryFixedStringT<MAX_CHATMESSAGE_LENGTH> TChatMessageDisplayString;
	struct SFlashChatMessage
	{
		SFlashChatMessage() { Clear(); }

		void Clear()
		{
			m_name.clear();
			m_message.clear();
			m_local = false;
			m_squaddie = false;
		}

		void Set(const char* name, const char* message, bool isLocal, bool isSquaddie)
		{
			Clear();

			m_name = name;
			m_message = message;
			m_local = isLocal;
			m_squaddie = isSquaddie;
		}

		void SendChatMessageToFlash(IFlashPlayer *pFlashPlayer, bool isInit);

		CryFixedStringT<DISPLAY_NAME_LENGTH> m_name;
		CryFixedStringT<MAX_CHATMESSAGE_LENGTH> m_message;
		bool m_local;
		bool m_squaddie;
	};

	SSessionNames::SSessionName * GetSessionNameFromChannelId(uint16 channelId);

	CLobbyTaskQueue m_taskQueue;

#if GAMELOBBY_USE_COUNTRY_FILTERING
	CTimeValue m_timeSearchStarted;
#endif

#if ENABLE_CHAT_MESSAGES
	SFlashChatMessage					m_chatMessagesArray[NUM_CHATMESSAGES_STORED];
	int												m_chatMessagesIndex;
#endif

	SChatMessage m_chatMessageStore;

	const static int k_maxBadServers = 4;
	typedef CryFixedArray<CrySessionID, k_maxBadServers> TBadServersArray;
	TBadServersArray m_badServers;
	int m_badServersHead;

	int m_findGameNumRetries;
	static int s_currentMMSearchID;

	const static int k_maxFoundGames = 20;
	typedef CryFixedArray<SFindGameResults, k_maxFoundGames> TFindGames;
	TFindGames m_findGameResults;

	char m_joinCommand[128];
	THUDWarningId m_DLCServerStartWarningId;

	float m_startTimer;
	float m_lastUserListUpdateTime;
	float m_timeTillCallToEnsureBestHost;
	float m_startTimerLength;
	float m_timeTillUpdateSession;

	EActiveStatus m_lastActiveStatus;
	int32 m_lastUpdatedAverageSkill;
	int m_numPlayerJoinResets;
	uint8 m_matchMakeAttempt;

	bool m_hasReceivedSessionQueryCallback;
	bool m_hasReceivedStartCountdownPacket;
	bool m_hasReceivedPlaylistSync;
	bool m_hasReceivedMapCommand;
	bool m_gameHadStartedWhenPlaylistRotationSynced;
	bool m_initialStartTimerCountdown;
	bool m_isTeamGame;
	bool m_hasValidGameRules;
	bool m_shouldFindGames;
	bool m_privateGame;
	bool m_passwordGame;
	bool m_bMatchmakingSession;
	bool m_bWaitingForGameToFinish;
	bool m_bMigratedSession;
	bool m_bSessionStarted;
	bool m_bCancelling;
	bool m_bQuitting;
	bool m_bNeedToSetAsElegibleForHostMigration;
	bool m_bPlaylistHasBeenAdvancedThroughConsole;
	bool m_bSkipCountdown;			// Set by gl_startGame command
	bool m_bChoosingGamemode;
	bool m_bHasUserList;
	bool m_bHasReceivedVoteOptions;
	bool m_isMidGameLeaving;
	bool m_bRetryIfPassworded;
	bool m_invited;
	bool m_bSpectatorsAllowed;
	bool m_bShowSpectators;
	bool m_bReceivedGameVariant;

	SCryMatchMakingConnectionUID m_serverBounceDestinationUID;
	CCryLobbyPacket* m_pPacketToBounce;

	CrySessionID m_currentSessionId;
	CrySessionID m_nextSessionId;
	CGameLobbyManager* m_gameLobbyMgr;

	ELobbyAutomaticVOIPType m_autoVOIPMutingType;

	ELobbyVoteStatus m_localVoteStatus;
	ELobbyNetworkedVoteStatus m_networkedVoteStatus;

	CryFixedStringT<128> m_uiOverrideLevel;

	SVotingFlashInfo  m_votingFlashInfo;
	SVotingCandidatesFlashInfo  m_votingCandidatesFlashInfo;

	CAudioSignalPlayer m_lobbyCountdown;

	void EnterState(ELobbyState prevState, ELobbyState newState);
	void UpdateState();

	void StartGame();
	void UpdateLevelRotation();

	void ClearChatMessages();
	void RecievedChatMessage(const SChatMessage* message);
	void SendChatMessageToClients();

	void SvInitialiseRotationAdvanceAtFirstLevel();
	void SvResetVotingForNextElection();
	void SvVoteForLevel(const bool voteLeft);
	void SvCloseVotingAndDecideWinner();
	void AdvanceLevelRotationAccordingToVotingResults();

	const char* GetMapDescription(const char* levelFileName, CryFixedStringT<64>* pOutLevelDescription);
	
	void SetCurrentSession(CrySessionHandle h);
	void SetCurrentId(CrySessionID id, bool isCreator, bool isMigratedSession);

	void SendPacket(CCryLobbyPacket *pPacket, GameUserPacketDefinitions packetType, SCryMatchMakingConnectionUID connectionUID = CryMatchMakingInvalidConnectionUID);
	void SendPacket(GameUserPacketDefinitions packetType, SCryMatchMakingConnectionUID connectionUID = CryMatchMakingInvalidConnectionUID);
	void ReadPacket(SCryLobbyUserPacketData** ppPacketData);

	void FindGameEnter();

	void JoinServerFailed(ECryLobbyError error, CrySessionID serverSessionId);
	void InformSquadManagerOfSessionId();

	void InsertUser(SCryUserInfoResult* user);
	void UpdateUser(SCryUserInfoResult* user);
	void RemoveUser(SCryUserInfoResult* user);
	void GameRulesChanged(const char *pGameRules);

	static bool SortPlayersByTeam(const SFlashLobbyPlayerInfo &elem1, const SFlashLobbyPlayerInfo &elem2);
	uint32 GetSessionCreateFlags() const;

#if USE_SERVER_IMAGE_CACHE
	void CheckGetServerImage();
#endif

	void SetLobbyTaskId(CryLobbyTaskID taskId);

	void SendSquadChallengePacket(int targetConnectionChannel, GameUserPacketDefinitions directType, GameUserPacketDefinitions bounceType);

	void RecordReceiptOfSessionQueryCallback() { ENSURE_ON_MAIN_THREAD; m_hasReceivedSessionQueryCallback = true; }
	void SetupSessionData();
	void ClearBadServers();

	void UpdatePasswordedGame();

	// user data management
	int FindWriteUserDataByUserID(CryUserID id);
	void TickWriteUserData(float dt);

	// Callbacks
	static void MatchmakingSessionCreateCallback(CryLobbyTaskID taskID, ECryLobbyError error, CrySessionHandle h, void* arg);
	static void MatchmakingSessionMigrateCallback(CryLobbyTaskID taskID, ECryLobbyError error, CrySessionHandle h, void* arg);
	static void MatchmakingSessionJoinCallback(CryLobbyTaskID taskID, ECryLobbyError error, CrySessionHandle h, uint32 ip, uint16 port, void* arg);
	static void MatchmakingSessionDeleteCallback(CryLobbyTaskID taskID, ECryLobbyError error, void* arg);
	static void MatchmakingSessionQueryCallback(CryLobbyTaskID taskID, ECryLobbyError error, SCrySessionSearchResult* session, void* arg);
	static void MatchmakingSessionUpdateCallback(CryLobbyTaskID taskID, ECryLobbyError error, void* arg);
	static void MatchmakingSessionUserPacketCallback(UCryLobbyEventData eventData, void *userParam);
	static void MatchmakingSessionRoomOwnerChangedCallback(UCryLobbyEventData eventData, void *userParam);
	static void MatchmakingSessionJoinUserCallback(UCryLobbyEventData eventData, void *userParam);
	static void MatchmakingSessionLeaveUserCallback(UCryLobbyEventData eventData, void *userParam);
	static void MatchmakingSessionUpdateUserCallback(UCryLobbyEventData eventData, void *userParam);
	static void MatchmakingSessionClosedCallback(UCryLobbyEventData eventData, void *userParam);
	static void MatchmakingSessionKickedCallback(UCryLobbyEventData eventData, void *userParam);
	static void MatchmakingSessionKickedHighPingCallback(UCryLobbyEventData eventData, void *userParam);
	static void MatchmakingSessionKickedReservedUserCallback(UCryLobbyEventData eventData, void *userParam);
	static void MatchmakingSessionKickedLocalBanUserCallback(UCryLobbyEventData eventData, void *userParam);
	static void MatchmakingSessionKickedGlobalBanUserCallback(UCryLobbyEventData eventData, void *userParam);
	static void MatchmakingSessionKickedGlobalBanStage1UserCallback(UCryLobbyEventData eventData, void *userParam);
	static void MatchmakingSessionKickedGlobalBanStage2UserCallback(UCryLobbyEventData eventData, void *userParam);
	static void MatchmakingLocalUserDataCallback(CryLobbyTaskID taskID, ECryLobbyError error, void* arg);
	static void MatchmakingEnsureBestHostCallback(CryLobbyTaskID taskID, ECryLobbyError error, void* arg);
	static void MatchmakingSessionStartCallback(CryLobbyTaskID taskID, ECryLobbyError error, void* pArg);
	static void MatchmakingSessionEndCallback(CryLobbyTaskID taskID, ECryLobbyError error, void* pArg);
	static void MatchmakingSessionTerminateHostHintingForGroupCallback(CryLobbyTaskID taskID, ECryLobbyError error, void* pArg);
	static void MatchmakingSessionSetLocalFlagsCallback(CryLobbyTaskID taskID, ECryLobbyError error, CrySessionHandle h, uint32 flags, void* pArg);
	static void MatchmakingForcedFromRoomCallback(UCryLobbyEventData eventData, void *pArg);
	static void MatchmakingSessionQueueUpdate(UCryLobbyEventData eventData, void *userParam);

	static void MatchMakeCallback(CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3MatchMakingResult *pResult, void *arg);
#if IMPLEMENT_PC_BLADES
	static void GetPersistentIdCallback(CryLobbyTaskID taskID, ECryLobbyError error, SPersistentGameId persistentId, void *pArg);
#endif
#if USE_BLAZE
	static void StartJoiningGameByPlaygroupCb(UCryLobbyEventData eventData, void *pArg);
	static void JoiningGameByPlaygroupResultCb(UCryLobbyEventData eventData, void *pArg);
	static void LeaveGameByPlaygroupCb(UCryLobbyEventData eventData, void *pArg);
	static void ReportGameCallback(CryLobbyTaskID taskID, ECryLobbyError error, void *arg);
	static void ReplayGameCallback(CryLobbyTaskID taskID, ECryLobbyError error, void *arg);
	static void ReportPlayerOfflineCallback( CryLobbyTaskID taskID, ECryLobbyError, void *arg);
	static void UpdateGameAttributesCb(CryLobbyTaskID taskID, ECryLobbyError error, void *arg);
	static void LookupGameByUserCb(CryLobbyTaskID taskID, ECryLobbyError error, CrySessionID sessionID, SMatchMakeParams* params, void *arg);
#endif
#if USE_BLAZE_PC
	static void SessionSetDetailedInfoCallback(CryLobbyTaskID taskID, ECryLobbyError error, void *pArg);
	static void SessionGetDetailedInfoCallback(CryLobbyTaskID taskID, ECryLobbyError error, SDetailedServerInfo *pInfo, void *pArg);
	static void UpdateGameModesCb(CryLobbyTaskID taskID, ECryLobbyError error, void *arg);
#endif

#if USE_DEDICATED_INPUT
	static void OnlineCallback(UCryLobbyEventData eventData, void *arg);
#endif
	
	static void TaskStartedCallback(CLobbyTaskQueue::ESessionTask task, void *pArg);

	static void SendChatMessageAllCheckProfanityCallback( CryLobbyTaskID taskID, ECryLobbyError error, const char* pString, bool isProfanity, void* pArg );
	static void SendChatMessageTeamCheckProfanityCallback( CryLobbyTaskID taskID, ECryLobbyError error, const char* pString, bool isProfanity, void* pArg );
	void SendChatMessageCheckProfanityCallback( const bool team, CryLobbyTaskID taskID, ECryLobbyError error, const char* pString, bool isProfanity, void* pArg );

	static void MatchmakingSessionClosed(UCryLobbyEventData eventData, void *userParam, CErrorHandling::ENonFatalError error);

private:
	void MutePlayersOnTeam(uint8 teamId, bool mute);
	void MutePlayerBySessionName(SSessionNames::SSessionName *pUser, bool mute, int reason);
	void SetAutomaticMutingStateForPlayer(SSessionNames::SSessionName *pPlayer, ELobbyAutomaticVOIPType newType);

	void OnGameStarting();

	bool ShouldCheckForBestHost();

	void CheckCanLeave();

	void SetState(ELobbyState state);
	void FinishDelete(ECryLobbyError result);

	bool NetworkCallbackReceived( CryLobbyTaskID taskId, ECryLobbyError result );

	void CancelLobbyTask(CLobbyTaskQueue::ESessionTask taskType);
	void CancelAllLobbyTasks();

	void SessionEndCleanup();
	ECryLobbyError DoCreateSession(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId);
	ECryLobbyError DoMigrateSession(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId);
	ECryLobbyError DoJoinServer(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId);
	ECryLobbyError DoDeleteSession(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId);
	ECryLobbyError DoUpdateLocalUserData(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId);
	ECryLobbyError DoStartSession(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId, bool &bTaskStartedOut);
	ECryLobbyError DoEndSession(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId);
	ECryLobbyError DoQuerySession(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId);
	ECryLobbyError DoUpdateSession(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId);
	ECryLobbyError DoEnsureBestHost(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId);
	ECryLobbyError DoTerminateHostHintingForGroup(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId, bool &bTaskStartedOut);
	ECryLobbyError DoSessionSetLocalFlags(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId);
	void DoUnload();
	ECryLobbyError DoMatchMake(CryLobbyTaskID &taskId);
#if USE_BLAZE
	ECryLobbyError DoReportGame(CryLobbyTaskID &taskId);
	ECryLobbyError DoReplayGame(CryLobbyTaskID &taskId);
	ECryLobbyError DoReportGameOffline(CryLobbyTaskID &taskId);
	ECryLobbyError DoUpdateGameAttributes( CryLobbyTaskID &taskId );
	ECryLobbyError DoLookupGameByUser( CryLobbyTaskID &taskId );

	void ClearPlayerReports();
	void ClearPlayerOfflineReport();
	void ChangeTelemetryGameplaySession( CrySessionHandle h );
#endif
#if USE_BLAZE_PC
	ECryLobbyError DoSetSessionDetailedInfo(CryLobbyTaskID &taskId);
	ECryLobbyError DoGetSessionDetailedInfo(CryLobbyTaskID &taskId);
	ECryLobbyError DoUpdateGameModes( CryLobbyTaskID &taskId, bool &bTaskStartedOut );
#endif

	void ConnectionFailed(CErrorHandling::ENonFatalError error);

#ifndef _RELEASE
	static void CmdTestTeamBalancing(IConsoleCmdArgs *pArgs);
	static void CmdTestMuteTeam(IConsoleCmdArgs *pArgs);
	static void CmdCallEnsureBestHost(IConsoleCmdArgs *pArgs);

	float m_timeTillAutoLeaveLobby;
	int m_failedSearchCount;
	bool m_migrationStarted;
#endif

	static void CmdAdvancePlaylist(IConsoleCmdArgs *pArgs);
	static void CmdDumpValidMaps(IConsoleCmdArgs *pArgs);

	void SetLocalVoteStatus(ELobbyVoteStatus state);
	ELobbyNetworkedVoteStatus GetVotingStateForPlayer(SSessionNames::SSessionName *pSessionName) const;
	void CheckForVotingChanges(bool bUpdateFlash);
	bool CalculateVotes();
	void ResetLocalVotingData();

	void CheckForSkillChange();
	int MaxNonSplitSquadSize();

	void UpdateRulesAndMapFromVoting();
	void UpdateRulesAndLevel(const char *pGameRules, const char *pLevelName);
	void UpdateVoteChoices();

	bool IsQuitting() { return m_bQuitting; }

	int GetNumPublicSlots() const		{ return m_sessionData.m_numPublicSlots; }
	int GetNumPrivateSlots() const	{ return m_sessionData.m_numPrivateSlots; }

	void PrecachePaks(const char* pLevelName);
	void PrecachePak(const string& fullPath, IResourceManager& resourceManager, const bool levelLoadOnly);
	void UnloadPrecachedPaks(const char* reason);
	void ClearLoggedPrecachedPaks(const char* reason);

	void UpdateTeams();
	void RemoveBlankNameEntries();
	void InitMatchMakingSession(CrySessionHandle h, CrySessionID id, bool bIsHost);

	//list of level specific pak file names which have been precached
	std::vector<string> m_precachePaks;
	bool m_bAllowPakPrecaching;

	bool ShouldStartOnQuorum();
	void UpdateMuteAfterSquadChangeTick();

	// Some basic info on host migration
	float m_lastMigrationTimeStamp;
	uint8 m_totalNumMigrations;

	CTeamBalancing m_teamBalancing;

	CryFixedStringT<64> m_currentLevelName;
	CryFixedStringT<32> m_currentGameRules;

	CryFixedStringT<64> m_loadingLevelName;
	CryFixedStringT<32> m_loadingGameRules;

	CryFixedStringT<64> m_pendingLevelName;

	CryFixedStringT<64> m_cachedLevelName;

	CryFixedStringT<32> m_quickMatchGameRules;
	uint8 m_randomSeed;
	bool m_quickMatchRanked;
	bool m_bPendingEnable3dFrontEndAssets;
	bool m_bRequestedLeaveQueue;
	bool m_startGameDisabled;
	bool m_bCanAbortLoading;
	bool m_bJoiningByPlaygroup;

	enum ECountdownStage
	{
		eCDS_WaitingForPlayers,
		eCDS_WaitingForBalancedGame,
		eCDS_WaitingForMatchHighlights, //Server player is still in game watching their highlights
		eCDS_Started,
	};

	ECountdownStage m_countdownStage;
	CTimeValue m_timeStartedWaitingForBalancedGame;

	CryLobbyTaskID m_profanityTask;

#if !defined(_RELEASE)
	public:
	static unsigned int s_mainThreadHandle;
#endif

#if defined(DEDICATED_SERVER)
	struct SPlayerPingInfo
	{
		CTimeValue m_timePingExceededLimit;
		int m_channelId;
		bool m_bPingExceedsLimit;
	};

	typedef CryFixedArray<SPlayerPingInfo, MAX_PLAYER_LIMIT> TPlayerPingInfoArray;

	TPlayerPingInfoArray m_playerPingInfo;
	float m_timeSinceLastPingCheck;

	void UpdatePingKicker(float frameTime);
#endif

#if USE_BLAZE
	typedef CryFixedArray<SGameReport_Player, MAX_PLAYER_LIMIT> TPlayerReportsArray;
	typedef CryFixedArray<uint32, MAX_PLAYER_LIMIT> TUIntArray;

	SGameReport_Game m_gameReport;
	TPlayerReportsArray m_playerReports;
	SGameReport_PlayerOffline m_localPlayerOfflineReport;
#endif

#if USE_DEDICATED_INPUT
	enum EDummyPlayerLeaveRejoinEventType
	{
		eDPLRET_Join,
		eDPLRET_Leave
	};
	CTimeValue m_dummyPlayerLeaveRejoinNextTime;
	EDummyPlayerLeaveRejoinEventType m_dummyPlayerLeaveRejoinNextType;
	bool m_dummyPlayerLeaveRejoinActive;
#endif

	bool m_updateMuteAfterSquadChangeNeeded;
};

#endif // ___GAME_LOBBY_H___
