#include "StdAfx.h"

#include "GameLobby.h"
#include "GameLobbyManager.h"
#include "GameBrowser.h"
#include "GameServerLists.h"

#include "ICryLobbyUI.h"
#include "ICryMatchMaking.h"
#include "ICryVoice.h"
#include "IGameFramework.h"
#include "IGameRulesSystem.h"
#include "IGameSessionHandler.h"
#include "ICryStats.h"
#include "IResourceManager.h"
#include "IStreamEngine.h"

#include "Game.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"
#include "FrontEnd/Multiplayer/UIServerList.h"
#include "FrontEnd/Multiplayer/UIScoreboard.h"
#include "FrontEnd/Menu3dModels/FrontEndModelCache.h"
#include "Network/Squad/SquadManager.h"
#include "CryEndian.h"

#include "GameCVars.h"
#include "Utility/StringUtils.h"
#include "Utility/CryWatch.h"
#include "Utility/CryHash.h"
#include "GameCodeCoverage/GameCodeCoverageTracker.h"
#include "PlayerProgression.h"
#include "DogTagProgression.h"
#include "GameRules.h"
#include "GameRulesModules/GameRulesModulesManager.h"
#include "GameRulesModules/IGameRulesStateModule.h"
#include "GameRulesModules/IGameRulesRoundsModule.h"
#include "HUD/HUD.h"
#include "HUD/HUDEventWrapper.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDCVars.h"

#include "PlaylistManager.h"
#include "PlaylistActivityTracker.h"
#include "FrontEnd/ProfileOptions.h"

#include "TypeInfo_impl.h"

#include "Network/GameNetworkUtils.h"
#include "PersistantStats.h"
#include "Player.h"
#include "RecordingSystem.h"
#include "Challenges/ChallengeManager.h"

#include "Network/LoginManager/LoginManager.h"
#include "DLCManager.h"

#include "AntiCheatManager.h"

#include "StatsEntityIdRegistry.h"
#include "DebugUtility/GameConnectionTracker.h"
#include "PatchPakManager.h"

#if defined(XENON) || defined(PS3)
	#define GAME_LOBBY_DO_ENSURE_BEST_HOST			1
	#define GAME_LOBBY_DO_LOBBY_MERGING					1
	#define GAME_LOBBY_IGNORE_BAD_SERVERS_LIST	0
	#define GAME_LOBBY_USE_GAMERULES_SEARCH			0
#else
	#define GAME_LOBBY_DO_ENSURE_BEST_HOST			0
	#define GAME_LOBBY_DO_LOBBY_MERGING					1
	#define GAME_LOBBY_IGNORE_BAD_SERVERS_LIST	0
	#define GAME_LOBBY_USE_GAMERULES_SEARCH			0
#endif

#define GAME_LOBBY_DEDICATED_SERVER_DOES_MERGING 0

#define MAX_WRITEUSERDATA_USERS 6


#define ORIGINAL_MATCHMAKING_DESC "C2 Release Matchmaking"

#define BLAZE_SQUAD_SIZE_RULE_LIMIT_MIN 1
#define BLAZE_SQUAD_SIZE_RULE_LIMIT_MAX 8

#define SERVER_END_GAME_RESPONSE_WAIT_TIME 30 //After a private game, the server will wait up to this long for everyone to return to the lobby before allowing the host to start a new game

AUTOENUM_BUILDNAMEARRAY(CGameLobby::s_gameModeNames, AEMultiplayerGameModeList);
COMPILE_TIME_ASSERT(DETAILED_SESSION_MAX_PLAYERS == MAX_PLAYER_LIMIT);

#if !defined(_RELEASE)
static int gl_debug = 0;
static int gl_voteDebug = 0;
static int gl_voip_debug = 0;
static int gl_dummyUserlistTeam0 = 0;
static int gl_dummyUserlistTeam1 = 0;
static int gl_dummyUserlistTeam2 = 0;
static int gl_debugBadServersList = 0;
static int gl_debugBadServersTestPerc = 50;
static int gl_debugForceLobbyMigrations = 0;
static float gl_debugForceLobbyMigrationsTimer = 12.5f;
static int gl_debugLobbyRejoin = 0;
static float gl_debugLobbyRejoinTimer = 25.f;
static float gl_debugLobbyRejoinRandomTimer = 2.f;

static int gl_debugLobbyBreaksGeneral = 0;
static int gl_debugLobbyHMAttempts = 0;
static int gl_debugLobbyHMTerminations = 0;
static int gl_debugLobbyBreaksHMShard = 0;
static int gl_debugLobbyBreaksHMHints = 0;
static int gl_debugLobbyBreaksHMTasks = 0;
static int gl_lobbyForceShowTeams = 0;

static int gl_searchSimulatorEnabled = 0;
static int gl_precacheLogging = 0;
static int gl_allowDevLevels = 0;
#endif

static int gl_precachePaks = 1;
static float gl_initialTime = 10.0f;
static float gl_findGameTimeoutBase = 3.0f;
static float gl_findGameTimeoutPerPlayer = 5.0f;
static float gl_findGameTimeoutRandomRange = 5.0f;
static float gl_svReturnToLobbyWait = 10.0f;
static float gl_leaveGameTimeout = 10.f;
static int gl_ignoreBadServers = GAME_LOBBY_IGNORE_BAD_SERVERS_LIST;
static int gl_allowLobbyMerging = 1;
static int gl_allowEnsureBestHostCalls = 1;
static float gl_timeTillEndOfGameForNoMatchMaking = 120.f;
static float gl_timeBeforeStartOfGameForNoMatchMaking = 5.f;
static float gl_skillChangeUpdateDelayTime = 3.f;
static float gl_gameTimeRemainingRestrictLoad = 30.0f;
static float gl_startTimerMinTimeAfterPlayerJoined = 10.f;
static int gl_startTimerMaxPlayerJoinResets = 8;

static int gl_findGameNumJoinRetries = 2;
static float gl_findGamePingMultiplyer = 2.f;
static float gl_findGamePlayerMultiplyer = 1.f;
static float gl_findGameLobbyMultiplyer = 0.25f;
static float gl_findGameSkillMultiplyer = 1.f;
static float gl_findGameLanguageMultiplyer = 0.5f;
static float gl_findGameRandomMultiplyer = 0.5f;
static float gl_findGameStandardVariantMultiplyer = 4.f;
static float gl_findGamePingScale = 300.f;
static float gl_findGameIdealPlayerCount = 6.f;

#if GAMELOBBY_USE_COUNTRY_FILTERING
	static float gl_findGameExpandSearchTime = 30.f;
#endif

static float gl_hostMigrationEnsureBestHostDelayTime = 10.f;
static float gl_hostMigrationEnsureBestHostOnStartCountdownDelayTime = 3.f;
static float gl_hostMigrationEnsureBestHostOnReturnToLobbyDelayTime = 5.f;
static float gl_hostMigrationEnsureBestHostGameStartMinimumTime = 4.f;

#ifndef _RELEASE
static int gl_skipPreSearch = 0;
static int gl_resetWrongVersionProfiles = 1;
#endif

#define VOTING_EXTRA_DEBUG_OUTPUT  (0 && !defined(_RELEASE))

#if VOTING_EXTRA_DEBUG_OUTPUT
	#define VOTING_DBG_LOG(...)		CryLog(__VA_ARGS__);
	#define VOTING_DBG_WATCH(...)	CryWatch(__VA_ARGS__);
#else
	#define VOTING_DBG_LOG(...)		{}
	#define VOTING_DBG_WATCH(...)	{}
#endif

#ifndef _RELEASE
//-------------------------------------------------------------------------
void CGameLobby::CmdTestMuteTeam(IConsoleCmdArgs *pArgs)
{
	if (pArgs->GetArgCount() == 3)
	{
		uint8 teamId = uint8(atoi(pArgs->GetArg(1)));
		bool mute = (atoi(pArgs->GetArg(2)) != 0);

		CGameLobby *pLobby = g_pGame->GetGameLobby();

		CryLog("%s all players on team %i", (mute ? "Muting" : "Un-Muting"), teamId);
		pLobby->MutePlayersOnTeam(teamId, mute);
	}
	else
	{
		CryLog("usage: g_testMuteTeam <teamId (1 or 2)> <mute (1 or 0)>");
	}
}

//-------------------------------------------------------------------------
void CGameLobby::CmdCallEnsureBestHost(IConsoleCmdArgs *pArgs)
{
#if GAME_LOBBY_DO_ENSURE_BEST_HOST
	CGameLobby *pLobby = g_pGame->GetGameLobby();
	if (pLobby)
	{
		if (!g_pGameCVars->g_hostMigrationUseAutoLobbyMigrateInPrivateGames)
		{
			// Force set the g_hostMigrationUseAutoLobbyMigrateInPrivateGames cvar so that the command works in private games
			g_pGameCVars->g_hostMigrationUseAutoLobbyMigrateInPrivateGames = 1;
		}

		pLobby->m_taskQueue.AddTask(CLobbyTaskQueue::eST_EnsureBestHost, true);
	}
#endif
}
#endif

//-------------------------------------------------------------------------

namespace GameLobbyUtils
{
	bool IsValidMap(CGameLobby *pGameLobby, ILevelInfo *pLevelInfo, const char *pGameRules, string &outResult)
	{
		outResult = PathUtil::GetFileName(pLevelInfo->GetName());

		CryFixedStringT<32> mapName = pGameLobby->GetValidMapForGameRules(outResult.c_str(), pGameRules, false);

		return (!mapName.empty());
	}
};

/// Used by console auto completion.
struct SGLLevelNameAutoComplete : public IConsoleArgumentAutoComplete
{
	virtual int GetCount() const 
	{ 
		ILevelSystem* pLevelSystem = g_pGame->GetIGameFramework()->GetILevelSystem();

		const int numLevels = pLevelSystem->GetLevelCount();

		int numMPLevels = 0;

		CGameLobby *pGameLobby = g_pGame->GetGameLobby();
		if (pGameLobby)
		{
			const char *pGameRules = pGameLobby->GetCurrentGameModeName(NULL);
			if (pGameRules)
			{
				for (int i = 0; i < numLevels; ++ i)
				{
					ILevelInfo* pLevelInfo = pLevelSystem->GetLevelInfo(i);
					static string strResult;
					if (GameLobbyUtils::IsValidMap(pGameLobby, pLevelInfo, pGameRules, strResult))
					{
						++ numMPLevels;
					}
				}
			}
		}

		return numMPLevels;
	}

	virtual const char* GetValue( int nIndex ) const 
	{
		ILevelSystem* pLevelSystem = g_pGame->GetIGameFramework()->GetILevelSystem();

		const int numLevels = pLevelSystem->GetLevelCount();

		// This is slow but it's only used in response to the user hitting tab while doing a gl_map command on the console
		CGameLobby *pGameLobby = g_pGame->GetGameLobby();
		if (pGameLobby)
		{
			const char *pGameRules = pGameLobby->GetCurrentGameModeName(NULL);
			if (pGameRules)
			{
				int numFoundMPLevels = 0;

				for (int i = 0; i < numLevels; ++ i)
				{
					ILevelInfo* pLevelInfo = pLevelSystem->GetLevelInfo(i);
					static string strResult;

					if (GameLobbyUtils::IsValidMap(pGameLobby, pLevelInfo, pGameRules, strResult))
					{
						++ numFoundMPLevels;
						if (numFoundMPLevels > nIndex)
						{
							return strResult.c_str();
						}
					}
				}
			}
		}
		return "";
	};
};
// definition and declaration must be separated for devirtualization
SGLLevelNameAutoComplete gl_LevelNameAutoComplete;

//-------------------------------------------------------------------------
void CGameLobby::CmdDumpValidMaps(IConsoleCmdArgs *pArgs)
{
	ICVar *pGameRulesCVar = gEnv->pConsole->GetCVar("sv_gamerules");
	if (pGameRulesCVar)
	{
		const char *pGameRules = pGameRulesCVar->GetString();
		IGameRulesSystem *pGameRulesSystem = g_pGame->GetIGameFramework()->GetIGameRulesSystem();

		pGameRules = pGameRulesSystem->GetGameRulesName(pGameRules);
		if (pGameRules)
		{
			CGameLobby *pGameLobby = g_pGame->GetGameLobby();
			if (pGameLobby)
			{
				ILevelSystem* pLevelSystem = g_pGame->GetIGameFramework()->GetILevelSystem();
				const int numLevels = pLevelSystem->GetLevelCount();

				for (int i = 0; i < numLevels; ++ i)
				{
					ILevelInfo* pLevelInfo = pLevelSystem->GetLevelInfo(i);
					static string strResult;

					if (GameLobbyUtils::IsValidMap(pGameLobby, pLevelInfo, pGameRules, strResult))
					{
						// This is a reply to a console command, should be CryLogAlways
						CryLogAlways(strResult.c_str());
					}
				}
			}
		}
	}
}

//-------------------------------------------------------------------------

#define ONLINE_STATS_FRAGMENTED_PACKET_SIZE 1175	// need breathing room, was getting fragmented packets again :(

//-------------------------------------------------------------------------
void CGameLobby::SFlashChatMessage::SendChatMessageToFlash(IFlashPlayer *pFlashPlayer, bool isInit)
{
	if (m_message.empty()==false)
	{
		SFlashVarValue pArgs[] = {
			m_name.c_str(),
			m_message.c_str(),
			CHAT_MESSAGE_POSTFIX,
			m_local,
			m_squaddie,
			isInit };

			pFlashPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("AddChatMessage"), pArgs, ARRAY_COUNT(pArgs));
	}
}
//-------------------------------------------------------------------------


int CGameLobby::s_currentMMSearchID = 0;

#if !defined(_RELEASE)
unsigned int CGameLobby::s_mainThreadHandle;
#endif

//-------------------------------------------------------------------------
CGameLobby::CGameLobby( CGameLobbyManager* pMgr )
{
	CryLog("CGameLobby::CGameLobby()");

#if !defined(_RELEASE)
	s_mainThreadHandle = CryGetCurrentThreadId();
#endif

#ifndef _RELEASE
	REGISTER_COMMAND("g_testMuteTeam", CmdTestMuteTeam, VF_NULL, "");
	REGISTER_COMMAND("g_callEnsureBestHost", CmdCallEnsureBestHost, VF_NULL, "");
#endif
	REGISTER_COMMAND("gl_advancePlaylist", CmdAdvancePlaylist, VF_NULL, "");
	REGISTER_COMMAND("gl_dumpValidMaps", CmdDumpValidMaps, VF_NULL, "");

	m_hasReceivedMapCommand = false;
	
	m_startTimer = gl_initialTime;
	m_lastUserListUpdateTime = 0.f;
	m_timeTillCallToEnsureBestHost = -1.f;
	m_hasReceivedSessionQueryCallback = false;
	m_hasReceivedStartCountdownPacket = false;
	m_hasReceivedPlaylistSync = false;
	m_gameHadStartedWhenPlaylistRotationSynced = false;
	m_initialStartTimerCountdown = false;
	m_joinCommand[0] = '\0';
	m_findGameResults.clear();
	m_currentSessionId = CrySessionInvalidID;
	m_nextSessionId = CrySessionInvalidID;
	m_autoVOIPMutingType = eLAVT_start;
	m_localVoteStatus = eLVS_awaitingCandidates;
	VOTING_DBG_LOG("[tlh] set m_localVoteStatus [1] to eLVS_awaitingCandidates");
	m_privateGame = false;
	m_passwordGame = false;
	CRY_ASSERT(pMgr);
	m_gameLobbyMgr = pMgr;
	m_bMigratedSession = false;
	m_bSessionStarted = false;
	m_bCancelling = false;
	m_bQuitting = false;
	m_bNeedToSetAsElegibleForHostMigration = false;
	m_bPlaylistHasBeenAdvancedThroughConsole = false;
	m_networkedVoteStatus = eLNVS_NotVoted;
	m_lastActiveStatus = eAS_Lobby;
	m_timeTillUpdateSession = 0.f;
	m_bSkipCountdown = false;
	m_bChoosingGamemode = false;
	m_bHasUserList = false;
	m_isMidGameLeaving = false;
	m_findGameNumRetries = 0;
	m_numPlayerJoinResets = 0;
	m_bRetryIfPassworded = false;
	m_quickMatchRanked = false;
	m_bShowSpectators = false;
	m_bSpectatorsAllowed = false;
	m_bAllowPakPrecaching = true;
#if defined(DEDICATED_SERVER)
	m_timeSinceLastPingCheck = 0.f;
#endif

#if USE_BLAZE_PC
	m_bDetailedServerInfoWanted = false;
#endif
	
	m_pPacketToBounce = NULL;
	ClearChatMessages();

	m_votingFlashInfo.Reset();
	m_votingCandidatesFlashInfo.Reset();
	m_bMatchmakingSession = false;
	m_bWaitingForGameToFinish = false;
	m_bHasReceivedVoteOptions = false;

	m_lastMigrationTimeStamp = 0;
	m_totalNumMigrations = 0;

	// SInternalLobbyData
	m_server = false;
	m_state = eLS_None;
	m_requestedState = eLS_None;
	m_currentSession = CrySessionInvalidHandle;
	m_nameList.Clear();
	m_sessionFavouriteKeyId = INVALID_SESSION_FAVOURITE_ID;
	m_sessionUserDataDirty = false;
	m_squadDirty = false;
	m_leftVoteChoice.Reset();
	m_rightVoteChoice.Reset();
	m_highestLeadingVotesSoFar = 0;
	m_leftHadHighestLeadingVotes = false;
	m_votingEnabled = false;
	m_votingClosed = false;
	m_leftWinsVotes = false;
	m_isLeaving = false;
	m_pendingConnectSessionId = CrySessionInvalidID;
	m_leaveGameTimeout = 0.f;
	m_currentTaskId = CryLobbyInvalidTaskID;
	m_stateHasChanged = false;
	m_playListSeed = 0;
	m_bPendingEnable3dFrontEndAssets = false;
	m_randomSeed = 0;
	m_bRequestedLeaveQueue = false;
	m_clientReadyToReturnToLobby = false;
	m_sessionCleanedUp = false;
	m_timeLobbyCountdownTimerReceived = 0.f;
	m_startGameDisabled = false;
	m_waitForEndGameResponsesTimer = 0.f;
	m_bCanAbortLoading = false;
	m_bJoiningByPlaygroup = false;

	m_countdownStage = eCDS_WaitingForPlayers;
	m_teamBalancing.Init(&m_nameList);
	m_teamBalancing.SetLobbyPlayerCounts(MAX_PLAYER_LIMIT, 0);		// Default to max lobby size and 0 spectators

#if USE_DEDICATED_INPUT
	m_dummyPlayerLeaveRejoinActive = false;
	m_dummyPlayerLeaveRejoinNextTime = CTimeValue( 0.0F );
	m_dummyPlayerLeaveRejoinNextType = eDPLRET_Join;
#endif

	memset(&m_sessionData, 0, sizeof(m_sessionData));
	memset(&m_userData, 0, sizeof(m_userData));
#if USE_BLAZE_PC
	memset(&m_detailedServerInfo, 0, sizeof(m_detailedServerInfo));
#endif

	ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
	pLobby->RegisterEventInterest(eCLSE_UserPacket, CGameLobby::MatchmakingSessionUserPacketCallback, this);
	pLobby->RegisterEventInterest(eCLSE_RoomOwnerChanged, CGameLobby::MatchmakingSessionRoomOwnerChangedCallback, this);
	pLobby->RegisterEventInterest(eCLSE_SessionUserJoin, CGameLobby::MatchmakingSessionJoinUserCallback, this);
	pLobby->RegisterEventInterest(eCLSE_SessionUserLeave, CGameLobby::MatchmakingSessionLeaveUserCallback, this);
	pLobby->RegisterEventInterest(eCLSE_SessionUserUpdate, CGameLobby::MatchmakingSessionUpdateUserCallback, this);
	pLobby->RegisterEventInterest(eCLSE_SessionClosed, CGameLobby::MatchmakingSessionClosedCallback, this);
	pLobby->RegisterEventInterest(eCLSE_KickedFromSession, CGameLobby::MatchmakingSessionKickedCallback, this);
	pLobby->RegisterEventInterest(eCLSE_KickedHighPing, CGameLobby::MatchmakingSessionKickedHighPingCallback, this);
	pLobby->RegisterEventInterest(eCLSE_KickedReservedUser, CGameLobby::MatchmakingSessionKickedReservedUserCallback, this);
	pLobby->RegisterEventInterest(eCLSE_KickedLocalBan, CGameLobby::MatchmakingSessionKickedLocalBanUserCallback, this);
	pLobby->RegisterEventInterest(eCLSE_KickedGlobalBan, CGameLobby::MatchmakingSessionKickedGlobalBanUserCallback, this);
	pLobby->RegisterEventInterest(eCLSE_KickedGlobalBanStage1, CGameLobby::MatchmakingSessionKickedGlobalBanStage1UserCallback, this);
	pLobby->RegisterEventInterest(eCLSE_KickedGlobalBanStage2, CGameLobby::MatchmakingSessionKickedGlobalBanStage2UserCallback, this);
	pLobby->RegisterEventInterest(eCLSE_ForcedFromRoom, CGameLobby::MatchmakingForcedFromRoomCallback, this);
	pLobby->RegisterEventInterest(eCLSE_SessionQueueUpdate, CGameLobby::MatchmakingSessionQueueUpdate, this);
#if USE_BLAZE
	pLobby->RegisterEventInterest(eCLSE_StartJoiningGameByPlaygroup, CGameLobby::StartJoiningGameByPlaygroupCb, this);
	pLobby->RegisterEventInterest(eCLSE_JoiningGameByPlaygroupResult, CGameLobby::JoiningGameByPlaygroupResultCb, this);
	pLobby->RegisterEventInterest(eCLSE_LeavingGameByPlaygroup, CGameLobby::LeaveGameByPlaygroupCb, this);
#endif
#if USE_DEDICATED_INPUT
	pLobby->RegisterEventInterest(eCLSE_OnlineState, CGameLobby::OnlineCallback, this);
#endif
	gEnv->pNetwork->AddHostMigrationEventListener(this, "GameLobby", ELPT_PostEngine);

	// Register as System Event Listener.
	GetISystem()->GetISystemEventDispatcher()->RegisterListener(this);

	REGISTER_CVAR(gl_initialTime, gl_initialTime, 0, "How long you spend in the lobby on a newly created lobby");
	REGISTER_CVAR(gl_findGameTimeoutBase, gl_findGameTimeoutBase, 0, "How long to wait for results when finding a game");
	REGISTER_CVAR(gl_findGameTimeoutPerPlayer, gl_findGameTimeoutPerPlayer, 0, "Extension to findGameTimeout for each player in session");
	REGISTER_CVAR(gl_findGameTimeoutRandomRange, gl_findGameTimeoutRandomRange, 0, "Randomization for the findGameTimeout");
	REGISTER_CVAR(gl_leaveGameTimeout, gl_leaveGameTimeout, 0, "Timeout for waiting for other players to leave the game before leaving ourselves");
	REGISTER_CVAR(gl_ignoreBadServers, gl_ignoreBadServers, 0, "Don't ignore bad servers (ones we have failed to connect to before)");
	REGISTER_CVAR(gl_allowLobbyMerging, gl_allowLobbyMerging, 0, "Set to 0 to stop matchmaking games from attempting to merge");
	REGISTER_CVAR(gl_allowEnsureBestHostCalls, gl_allowEnsureBestHostCalls, 0, "Set to 0 to stop the game doing pushed lobby-migrations");
	REGISTER_CVAR(gl_timeTillEndOfGameForNoMatchMaking, gl_timeTillEndOfGameForNoMatchMaking, 0, "Amount of game time remaining in which no matchmaking should occur");
	REGISTER_CVAR(gl_timeBeforeStartOfGameForNoMatchMaking, gl_timeBeforeStartOfGameForNoMatchMaking , 0, "Amount of time at the end of the start countdown before we disable matchmaking (enabled after InGame is hit)");
	REGISTER_CVAR(gl_skillChangeUpdateDelayTime, gl_skillChangeUpdateDelayTime, 0, "Amount of time after detecting a change in skill ranking, before we call SessionUpdate");
	REGISTER_CVAR(gl_gameTimeRemainingRestrictLoad, gl_gameTimeRemainingRestrictLoad, 0, "Don't start loading a level if there's only a limited amount of time remaining");
	REGISTER_CVAR(gl_startTimerMinTimeAfterPlayerJoined , gl_startTimerMinTimeAfterPlayerJoined , 0, "Minimum time before a game can start after a player has joined");
	REGISTER_CVAR(gl_startTimerMaxPlayerJoinResets, gl_startTimerMaxPlayerJoinResets, 0, "Amount of times the start timer can be reset due to players joining before they are ignored");

	REGISTER_CVAR(gl_findGameNumJoinRetries, gl_findGameNumJoinRetries, 0, "Number of times to retry joining before creating our own game");
	REGISTER_CVAR(gl_findGamePingMultiplyer, gl_findGamePingMultiplyer, 0, "Multiplyer for ping submetric");
	REGISTER_CVAR(gl_findGamePlayerMultiplyer, gl_findGamePlayerMultiplyer, 0, "Multiplyer for player submetric");
	REGISTER_CVAR(gl_findGameLobbyMultiplyer, gl_findGameLobbyMultiplyer, 0, "Multiplyer for lobby state submetric");
	REGISTER_CVAR(gl_findGameSkillMultiplyer, gl_findGameSkillMultiplyer, 0, "Multiplyer for skill submetric");
	REGISTER_CVAR(gl_findGameLanguageMultiplyer, gl_findGameLanguageMultiplyer, 0, "Multiplyer for language submetric");
	REGISTER_CVAR(gl_findGameRandomMultiplyer, gl_findGameRandomMultiplyer , 0, "Multiplyer for random submetric");
	REGISTER_CVAR(gl_findGameStandardVariantMultiplyer, gl_findGameStandardVariantMultiplyer, 0, "Multiplyer for variant submetric if standard variant");
	REGISTER_CVAR(gl_findGamePingScale, gl_findGamePingScale, 0, "Amount to divide the ping by before clamping to 0->1");
	REGISTER_CVAR(gl_findGameIdealPlayerCount, gl_findGameIdealPlayerCount, 0, "Minimum number of players required for full score in the player submetric");
#if GAMELOBBY_USE_COUNTRY_FILTERING
	REGISTER_CVAR(gl_findGameExpandSearchTime, gl_findGameExpandSearchTime, 0, "Amount of time to search the local region before expanding the search to all regions");
#endif

	REGISTER_CVAR(gl_hostMigrationEnsureBestHostDelayTime, gl_hostMigrationEnsureBestHostDelayTime, 0, "Time after a player joins before we call ensurebesthost");
	REGISTER_CVAR(gl_hostMigrationEnsureBestHostOnStartCountdownDelayTime, gl_hostMigrationEnsureBestHostOnStartCountdownDelayTime, 0, "Time after the game countdown starts before we call ensurebesthost");
	REGISTER_CVAR(gl_hostMigrationEnsureBestHostOnReturnToLobbyDelayTime, gl_hostMigrationEnsureBestHostOnReturnToLobbyDelayTime, 0, "Time after the game countdown starts before we call ensurebesthost");
	REGISTER_CVAR(gl_hostMigrationEnsureBestHostGameStartMinimumTime, gl_hostMigrationEnsureBestHostGameStartMinimumTime, 0, "Minimum amount of time before the game starts that we're allowed to check for a better host");

	REGISTER_CVAR(gl_precachePaks, gl_precachePaks, 1, "Precache pak files in lobby");

#if !defined(_RELEASE)
	REGISTER_CVAR(gl_precacheLogging, gl_precacheLogging, 0, "Debug logging for the pre-caching of pak files in lobby");
	REGISTER_CVAR(gl_debug, gl_debug, 0, "Turn on some debugging");
	REGISTER_CVAR(gl_voteDebug, gl_voteDebug, 0, "Turn on some map vote debugging");
	REGISTER_CVAR(gl_voip_debug, gl_voip_debug, 0, "Turn on game lobby voice debug");
	REGISTER_CVAR(gl_skipPreSearch, gl_skipPreSearch, 0, "Just create game before start searching");
	REGISTER_CVAR(gl_dummyUserlistTeam0, gl_dummyUserlistTeam0, 0, "Number of debug dummy users to display on team 0.");
	REGISTER_CVAR(gl_dummyUserlistTeam1, gl_dummyUserlistTeam1, 0, "Number of debug dummy users to display on team 1.");
	REGISTER_CVAR(gl_dummyUserlistTeam2, gl_dummyUserlistTeam2, 0, "Number of debug dummy users to display on team 2.");
	REGISTER_CVAR(gl_debugBadServersList, gl_debugBadServersList, 0, "Set alternate servers to be bad");
	REGISTER_CVAR(gl_debugBadServersTestPerc, gl_debugBadServersTestPerc, 0, "Percentage chance of setting a bad server (if gl_debugBadServersList=1)");
	REGISTER_CVAR(gl_debugForceLobbyMigrations, gl_debugForceLobbyMigrations, 0, "1=Force a lobby migration every gl_debugForceLobbyMigrationsTimer seconds");
	REGISTER_CVAR(gl_debugForceLobbyMigrationsTimer, gl_debugForceLobbyMigrationsTimer, 0, "Time between forced lobby migrations, 2=Start the leave lobby timer after a host migration starts");
	REGISTER_CVAR(gl_debugLobbyRejoin, gl_debugLobbyRejoin, 0, "1=Leave the lobby and rejoin after gl_debugLobbyRejoinTimer seconds");
	REGISTER_CVAR(gl_debugLobbyRejoinTimer, gl_debugLobbyRejoinTimer, 0, "Time till auto leaving the session");
	REGISTER_CVAR(gl_debugLobbyRejoinRandomTimer, gl_debugLobbyRejoinRandomTimer, 0, "Random element to leave game timer");
	REGISTER_CVAR(gl_lobbyForceShowTeams, gl_lobbyForceShowTeams, 0, "Force the lobby to display teams all the time");

	REGISTER_CVAR(gl_debugLobbyBreaksGeneral, gl_debugLobbyBreaksGeneral, 0, "Counter: General lobby breaks");
	REGISTER_CVAR(gl_debugLobbyHMAttempts, gl_debugLobbyHMAttempts, 0, "Counter: host migration attempts");
	REGISTER_CVAR(gl_debugLobbyHMTerminations, gl_debugLobbyHMTerminations, 0, "Counter: host migration terminations");
	REGISTER_CVAR(gl_debugLobbyBreaksHMShard, gl_debugLobbyBreaksHMShard, 0, "Counter: Host Migration sharding detected in lobby");
	REGISTER_CVAR(gl_debugLobbyBreaksHMHints, gl_debugLobbyBreaksHMHints, 0, "Counter: Host Migration hinting error detected");
	REGISTER_CVAR(gl_debugLobbyBreaksHMTasks, gl_debugLobbyBreaksHMTasks, 0, "Counter: Host Migration task error detected");

	REGISTER_CVAR(gl_resetWrongVersionProfiles, gl_resetWrongVersionProfiles, 0, "Reset player profiles rather than kicking players if the version doesn't match");
	REGISTER_CVAR(gl_allowDevLevels, gl_allowDevLevels, VF_CHEAT, "Allow levels which aren't on the standard level list or dlc" );

#if defined(USE_SESSION_SEARCH_SIMULATOR)
	REGISTER_CVAR(gl_searchSimulatorEnabled, gl_searchSimulatorEnabled, 0, "Enable/Disable the Session Search Simulator for testing Matchmaking");
	REGISTER_STRING("gl_searchSimulatorFilepath", NULL, 0, "Set the source XML file for the Session Search Simulator" );
#endif //defined(USE_SESSION_SEARCH_SIMULATOR)

	m_timeTillAutoLeaveLobby = 0.f;
	m_failedSearchCount = 0;
#endif //!defined(_RELEASE)

#if ENABLE_CHAT_MESSAGES
	REGISTER_COMMAND("gl_say", CmdChatMessage, 0, CVARHELP("Send a chat message"));
	REGISTER_COMMAND("gl_teamsay", CmdChatMessageTeam, 0, CVARHELP("Send a chat message to team"));
#endif

	REGISTER_COMMAND("gl_StartGame", CmdStartGame, 0, CVARHELP("force start a game"));
	REGISTER_COMMAND("gl_Map", CmdSetMap, 0, CVARHELP("Set map for the lobby"));
	REGISTER_COMMAND("gl_GameRules", CmdSetGameRules, 0, CVARHELP("Set the game rules for the lobby"));
	REGISTER_COMMAND("gl_Vote", CmdVote, 0, CVARHELP("Vote for next map in lobby (left or right)"));
	gEnv->pConsole->RegisterAutoComplete("gl_Map", &gl_LevelNameAutoComplete);

	m_isTeamGame = false;
	m_DLCServerStartWarningId = g_pGame->GetWarnings()->GetWarningId("DLCServerStartWarning");
	m_badServersHead = 0;

	m_taskQueue.Init(CGameLobby::TaskStartedCallback, this);

	m_startTimerLength = gl_initialTime;

	m_profanityTask = CryLobbyInvalidTaskID;

#if !defined(_RELEASE)
	if (gl_debugForceLobbyMigrations)
	{
		gEnv->pConsole->GetCVar("net_hostHintingNATTypeOverride")->Set(1);
		gEnv->pConsole->GetCVar("net_hostHintingActiveConnectionsOverride")->Set(1);
		CryLog("setting net_hostHintingActiveConnectionsOverride to 1");
	}
#endif
}

//-------------------------------------------------------------------------
CGameLobby::~CGameLobby()
{
	CryLog("CGameLobby::~CGameLobby() canceling any pending tasks, Lobby: %p", this);
	CancelAllLobbyTasks();

	ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
	pLobby->UnregisterEventInterest(eCLSE_UserPacket, CGameLobby::MatchmakingSessionUserPacketCallback, this);
	pLobby->UnregisterEventInterest(eCLSE_RoomOwnerChanged, CGameLobby::MatchmakingSessionRoomOwnerChangedCallback, this);
	pLobby->UnregisterEventInterest(eCLSE_SessionUserJoin, CGameLobby::MatchmakingSessionJoinUserCallback, this);
	pLobby->UnregisterEventInterest(eCLSE_SessionUserLeave, CGameLobby::MatchmakingSessionLeaveUserCallback, this);
	pLobby->UnregisterEventInterest(eCLSE_SessionUserUpdate, CGameLobby::MatchmakingSessionUpdateUserCallback, this);
	pLobby->UnregisterEventInterest(eCLSE_SessionClosed, CGameLobby::MatchmakingSessionClosedCallback, this);
	pLobby->UnregisterEventInterest(eCLSE_KickedFromSession, CGameLobby::MatchmakingSessionKickedCallback, this);
	pLobby->UnregisterEventInterest(eCLSE_KickedHighPing, CGameLobby::MatchmakingSessionKickedHighPingCallback, this);
	pLobby->UnregisterEventInterest(eCLSE_KickedReservedUser, CGameLobby::MatchmakingSessionKickedReservedUserCallback, this);
	pLobby->UnregisterEventInterest(eCLSE_ForcedFromRoom, CGameLobby::MatchmakingForcedFromRoomCallback, this);
	gEnv->pNetwork->RemoveHostMigrationEventListener(this);	
	
#if USE_BLAZE
	pLobby->UnregisterEventInterest(eCLSE_StartJoiningGameByPlaygroup, CGameLobby::StartJoiningGameByPlaygroupCb, this);
	pLobby->UnregisterEventInterest(eCLSE_JoiningGameByPlaygroupResult, CGameLobby::JoiningGameByPlaygroupResultCb, this);
	pLobby->UnregisterEventInterest(eCLSE_LeavingGameByPlaygroup, CGameLobby::LeaveGameByPlaygroupCb, this);
#endif
#if USE_DEDICATED_INPUT
	pLobby->UnregisterEventInterest(eCLSE_OnlineState, CGameLobby::OnlineCallback, this);
#endif

	// Unregister as System Event Listener.
	GetISystem()->GetISystemEventDispatcher()->RemoveListener(this);

	m_gameLobbyMgr = NULL;
}

//-------------------------------------------------------------------------
void CGameLobby::SvFinishedGame()
{
	CRY_ASSERT(m_server);
	CRY_ASSERT(m_state == eLS_Game);
	if(m_state == eLS_Game)
	{
		SetState(eLS_EndSession);
		m_startTimer = 0.0f;
	}
}

//-------------------------------------------------------------------------
void CGameLobby::ReturnToLobby()
{
	CryLog("ClReturnToLobby - Server = %s State = %i sessionCleanedUp = %s", m_server ? "TRUE" : "FALSE", m_state, m_sessionCleanedUp ? "TRUE" : "FALSE");
	if(m_server || m_state == eLS_EndSession)
	{
		const IActor* pActor = g_pGame->GetIGameFramework()->GetClientActor();
		if(!pActor || !GetSpectatorStatusFromChannelId(pActor->GetGameObject()->GetChannelId()))
		{
			// regardless of how the game was exited.. tell the challenge manager the game is over and we are returning to the lobby
			CChallengeManager* pChallengeManager = g_pGame->GetChallengeManager();
			if(pChallengeManager)
			{
				pChallengeManager->NotifyGameSessionEnded(); 
			}
		}

		m_clientReadyToReturnToLobby = true;
		if((m_server || m_sessionCleanedUp) && !IsQuitting())
		{
			//-- remove the loading screen.
			CFlashFrontEnd *pFFE = g_pGame->GetFlashMenu();
			if(pFFE != NULL && pFFE->IsFlashRenderingDuringLoad())
			{
				pFFE->StopFlashRenderingDuringLoading();
			}

			//-- enable action mapping again, loading screen will have disabled it
			gEnv->pGame->GetIGameFramework()->GetIActionMapManager()->Enable(true);

			gEnv->pConsole->ExecuteString("unload", false, true);
			SetState(eLS_PostGame);
		}
	}
}

//-------------------------------------------------------------------------
void CGameLobby::SetState(ELobbyState state)
{
	if(state != m_state)
	{
		CryLog("CGameLobby(%p)::SetState %d", this, state);
		INDENT_LOG_DURING_SCOPE();
		EnterState(m_state, state);
		m_stateHasChanged = true;
	}
}

//-------------------------------------------------------------------------
void CGameLobby::Update(float dt)
{
#if !defined(_RELEASE)
	if(gl_debug & 1)
	{
		CryWatch("GameLobby state: %d, StartedGameContext: %d", (int)m_state, g_pGame->GetIGameFramework()->StartedGameContext());
		CryWatch("gameRules=%s, map=%s, private=%s passworded=%s", m_currentGameRules.c_str(), GetCurrentLevelName(), (IsPrivateGame()?"true":"false"), (IsPasswordedGame()?"true":"false"));
		if (CPlaylistManager* pPlaylistMan=g_pGame->GetPlaylistManager())
		{
			CryWatch("playlist set=%s, id=%u", (pPlaylistMan->HavePlaylistSet() ? "true" : "false"), (pPlaylistMan->GetCurrentPlaylist() ? pPlaylistMan->GetCurrentPlaylist()->id : 0));
		}
		else
		{
			CryWatch("playlist [manager=NULL]");
		}
	}

	if (gl_voip_debug)
	{
		switch (m_autoVOIPMutingType)
		{
			case eLAVT_off:					CryWatch("Current mute state eLAVT_off");											break;
			case eLAVT_allButParty:	CryWatch("Current mute state eLAVT_allButParty");							break;
			case eLAVT_all:					CryWatch("Current mute state eLAVT_all");											break;
			default:								CryWatch("Current mute state %d", (int)m_autoVOIPMutingType);	break;
		};
	}

#if USE_BLAZE
	if (gl_debug & 2)
	{
		CryWatch("GameReporting");
		CryWatch("  map:%u, mode:%u", m_gameReport.mapId, m_gameReport.modeId);
		int numPlayers = m_playerReports.size();
		CryWatch("  Num players: %u", numPlayers);
		for (int i = 0; i < numPlayers; ++ i)
		{
			SGameReport_Player *pPlayerReport = &m_playerReports[i];
			CryWatch("    %d: id=%d, kills=%u, deaths=%u, highscore=%u, gamesPlayed=%u, gamesWon=%u, gamesLost=%u, gamesDrawn=%u, mvp=%u", 
				i,
				pPlayerReport->playerId.get()->GetGUIDAsString().c_str(),
				pPlayerReport->kills,
				pPlayerReport->deaths,
				pPlayerReport->highscore,
				pPlayerReport->gamesPlayed,
				pPlayerReport->gamesWon,
				pPlayerReport->gamesLost,
				pPlayerReport->gamesDrawn,
				pPlayerReport->mvp);
		
		}
	}
#endif

	if (gl_debug & 4)
	{
		m_teamBalancing.DebugDraw();
	}
#endif

#ifdef _DEBUG
	static float white[] = {1.0f,1.0f,1.0f,1.0f};
	float ypos = 200.0f;
	if (gEnv->pRenderer)
	{
		if (gl_debugForceLobbyMigrations)
		{
			gEnv->pRenderer->Draw2dLabel(100, ypos, 3.0f, white, false, "HOST MIGRATION:");
			ypos += 30.0f;
			gEnv->pRenderer->Draw2dLabel(125, ypos, 2.0f, white, false, "Attempts (%i) / Terminations (%i)", gl_debugLobbyHMAttempts, gl_debugLobbyHMTerminations);
			ypos += 20.0f;
		}

		if (gl_debugLobbyBreaksGeneral)
		{
			gEnv->pRenderer->Draw2dLabel(125, ypos, 2.0f, white, false, "HOST MIGRATION BREAKS DETECTED (%i)", gl_debugLobbyBreaksGeneral);
			ypos += 20.0f;
		}
		if (gl_debugLobbyBreaksHMShard)
		{
			gEnv->pRenderer->Draw2dLabel(125, ypos, 2.0f, white, false, "HOST MIGRATION SHARD BREAKS DETECTED (%i)", gl_debugLobbyBreaksHMShard);
			ypos += 20.0f;
		}
		if (gl_debugLobbyBreaksHMHints)
		{
			gEnv->pRenderer->Draw2dLabel(125, ypos, 2.0f, white, false, "HOST MIGRATION HINTS BREAKS DETECTED (%i)", gl_debugLobbyBreaksHMHints);
			ypos += 20.0f;
		}
		if (gl_debugLobbyBreaksHMTasks)
		{
			gEnv->pRenderer->Draw2dLabel(125, ypos, 2.0f, white, false, "HOST MIGRATION TASKS BREAKS DETECTED (%i)", gl_debugLobbyBreaksHMTasks);
			ypos += 20.0f;
		}
	}
#endif

	if (m_bPendingEnable3dFrontEndAssets)
	{
		CFrontEndModelCache::Allow3dFrontEndAssets(true, true);
		m_bPendingEnable3dFrontEndAssets = false;
	}

	UpdateState();

	m_taskQueue.Update();

#if USE_DEDICATED_INPUT
	if (m_dummyPlayerLeaveRejoinActive)
	{
		CTimeValue now = gEnv->pSystem->GetITimer()->GetAsyncTime();

		if (now >= m_dummyPlayerLeaveRejoinNextTime)
		{
			switch (m_dummyPlayerLeaveRejoinNextType)
			{
			case eDPLRET_Join:
				CryLogAlways("$7Dummy player joining game");
				StartFindGame();
				m_dummyPlayerLeaveRejoinNextTime = now + CTimeValue(((g_pGameCVars->g_dummyPlayersMaxInTime - g_pGameCVars->g_dummyPlayersMinInTime) * cry_frand()) + g_pGameCVars->g_dummyPlayersMinInTime);
				m_dummyPlayerLeaveRejoinNextType = eDPLRET_Leave;
				break;
			case eDPLRET_Leave:
				CryLogAlways("$7Dummy player leaving game");
				LeaveSession(true, true);
				m_dummyPlayerLeaveRejoinNextTime = now + CTimeValue(((g_pGameCVars->g_dummyPlayersMaxOutTime - g_pGameCVars->g_dummyPlayersMinOutTime) * cry_frand()) + g_pGameCVars->g_dummyPlayersMinOutTime);
				m_dummyPlayerLeaveRejoinNextType = eDPLRET_Join;
				break;
			}
		}
	}
#endif

	m_nameList.Tick(dt);
	UpdateMuteAfterSquadChangeTick();

#if !defined(_RELEASE)
	if(gl_voip_debug)
	{
		const int nameSize = m_nameList.Size();
		for(int i = 0; i < nameSize; i++)
		{
			CryWatch("\t%d - %s [uid:%u] mute:%d", i + 1, m_nameList.m_sessionNames[i].m_name, m_nameList.m_sessionNames[i].m_conId.m_uid, m_nameList.m_sessionNames[i].m_muted);
			CryUserID userId = m_nameList.m_sessionNames[i].m_userId;
			if (userId.IsValid())
			{
				ICryVoice *pCryVoice = gEnv->pNetwork->GetLobby()->GetVoice();
				uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
				if (pCryVoice)
				{
					CryWatch("\t\tIsMuted %d IsExMuted %d", pCryVoice->IsMuted(userIndex, userId)?1:0, pCryVoice->IsMutedExternally(userIndex, userId)?1:0);
				}
			}
		}
	}
#endif

	if (m_isLeaving)
	{
		m_leaveGameTimeout -= dt;
		if (m_leaveGameTimeout <= 0.f)
		{
			CryLog("CGameLobby::Update() leave game timeout has occurred");
			LeaveSession(true, false);
		}
		return;
	}

	if (m_server)
	{
		if (g_pGame->GetHostMigrationState() == CGame::eHMS_NotMigrating)
		{
			const EActiveStatus currentStatus = GetActiveStatus(m_state);
			if (m_lastActiveStatus != currentStatus)
			{
				m_taskQueue.AddTask(CLobbyTaskQueue::eST_Update, true);
				m_lastActiveStatus = currentStatus;
			}
		}

#if defined(DEDICATED_SERVER)
		UpdatePingKicker(dt);
#endif
	}

	if (g_pGame->GetIGameFramework()->StartedGameContext())
	{
		if( g_pGame->GetGameRules() != NULL && g_pGame->GetGameRules()->LevelNameCheckNeeded() && ReadyToCheckDLC())
		{
			CheckDLCRequirements();
			g_pGame->GetGameRules()->LevelNameCheckDone();
		}

		return;
	}

	if(m_state == eLS_PostGame)
	{
		if(m_server)
		{
			m_startGameDisabled = true;
			m_waitForEndGameResponsesTimer = 0.f;
		}
		
		CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();
		if (pFlashFrontEnd)
		{
			pFlashFrontEnd->ScheduleInitialize(CFlashFrontEnd::eFlM_Menu, eFFES_game_lobby, eFFES_game_lobby);
		}

		SetState(eLS_WaitingForLobby);
	}

	if(m_state == eLS_WaitingForLobby)
	{
		CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
		if ((pFlashMenu && pFlashMenu->IsMenuActive(CFlashFrontEnd::eFlM_Menu)) || (gEnv->IsDedicated()))
		{
			SetState(eLS_Lobby);
		}
	}

	if(m_state == eLS_Lobby)
	{
		CRY_ASSERT(m_currentSession != CrySessionInvalidHandle);

		eHostMigrationState hostMigrationState = eHMS_Unknown;
		ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
		if (pLobby)
		{

			ICryMatchMaking *pMatchmaking = pLobby->GetMatchMaking();
			if (pMatchmaking)
			{
				hostMigrationState = pMatchmaking->GetSessionHostMigrationState(m_currentSession);
			}
		}

#if !defined(_RELEASE)
		if(gl_debug & 1)
		{
			CryWatch("Session %d", m_currentSession);
			CryWatch("Server %d, Private %d, Online %d, Password %d", m_server, IsPrivateGame(), IsOnlineGame(), IsPasswordedGame());
			CryWatch("Hash %d", GameLobbyData::ConvertGameRulesToHash("HashTest"));
			if(!m_server)
			{
				CryWatch("JoinCommand %s", m_joinCommand);
			}

			if(m_userData[eLDI_Map].m_int32 != 0)
			{
				CryWatch("%s", GameLobbyData::GetMapFromHash(m_userData[eLDI_Map].m_int32));
			}

			if(m_userData[eLDI_Gamemode].m_int32 != 0)
			{
				CryWatch("%s", GameLobbyData::GetGameRulesFromHash(m_userData[eLDI_Gamemode].m_int32));
			}

			CryWatch("RequiredDLCs %d", m_userData[eLDI_RequiredDLCs].m_int32);
			CryWatch("Playlist %d", m_userData[eLDI_Playlist].m_int32);
			CryWatch("Variant %d", m_userData[eLDI_Variant].m_int32);
			CryWatch("Version %d", m_userData[eLDI_Version].m_int32);

			if(m_userData[eLDI_SpectatorsAllowed].m_int32 != 0)
			{
				CryWatch("Spectators %d/%d", m_userData[eLDI_NumSpectators].m_int32, m_userData[eLDI_SpectatorsAllowed].m_int32);
			}

			const int nameSize = m_nameList.Size();
			for(int i = 0; i < nameSize; i++)
			{
				CryWatch("\t%d - %s [sid:%llu uid:%u]", i + 1, m_nameList.m_sessionNames[i].m_name, m_nameList.m_sessionNames[i].m_conId.m_sid, m_nameList.m_sessionNames[i].m_conId.m_uid);
			}
		}

		if ((gl_debugLobbyRejoin == 1) || ((gl_debugLobbyRejoin == 2) && m_migrationStarted))
		{
			m_timeTillAutoLeaveLobby -= dt;
			if (m_timeTillAutoLeaveLobby <= 0.f)
			{
				LeaveSession(true, false);
			}
		}
#endif

		if (m_squadDirty && (m_nameList.Size() > 0))
		{
			bool bCanUpdateUserData = false;
			uint32 squadLeaderUID = 0;
			CryUserID pSquadLeaderId = g_pGame->GetSquadManager()->GetSquadLeader();
			SCryMatchMakingConnectionUID squadLeaderConID;
			if (pSquadLeaderId == CryUserInvalidID)
			{
				bCanUpdateUserData = true;
			}
			else
			{
				// Need to make sure we know who our squad leader is before updating the user data
				if (GetConnectionUIDFromUserID(pSquadLeaderId, squadLeaderConID))
				{
					bCanUpdateUserData = true;
				}
			}
			if (bCanUpdateUserData)
			{
				m_squadDirty = false;
				m_taskQueue.AddTask(CLobbyTaskQueue::eST_SetLocalUserData, true);
			}
		}
		const float prevStartTimer = m_startTimer;
		if (m_server)
		{
			bool  sendCountdownPacket = false;

			const int players = m_nameList.Size();
			const int playersNeeded = g_pGame->GetCVars()->g_minplayerlimit - players;

			ECountdownStage countdownStage = eCDS_WaitingForPlayers;

			if (!m_startGameDisabled && (g_pGameCVars->gl_skip || m_bSkipCountdown))
			{
				countdownStage = eCDS_Started;
			}
			else
			{
				if ((playersNeeded <= 0) && ShouldStartOnQuorum())
				{
					countdownStage = eCDS_Started;
#if USE_PC_PREMATCH
					if (!IsRankedGame())
#endif
					{
						if (UseLobbyTeamBalancing() && !IsGameBalanced())
						{
							if ((m_timeStartedWaitingForBalancedGame.GetValue() == 0LL) || (gEnv->pTimer->GetFrameStartTime().GetDifferenceInSeconds(m_timeStartedWaitingForBalancedGame) < g_pGameCVars->gl_waitForBalancedGameTime))
							{
								countdownStage = eCDS_WaitingForBalancedGame;
							}
							else
							{
								m_teamBalancing.ForceBalanceTeams();
								UpdateTeams();
							}
						}
					}
				}
			}

			if (countdownStage != m_countdownStage)
			{
				m_countdownStage = countdownStage;
				if (countdownStage == eCDS_Started)
				{
					m_startTimerLength = gl_initialTime;
					m_startTimer = m_startTimerLength;
					m_initialStartTimerCountdown = true;

					if (!CheckDLCRequirements())
					{
						return;
					}
				}
				else if (countdownStage == eCDS_WaitingForBalancedGame)
				{
					m_timeStartedWaitingForBalancedGame = gEnv->pTimer->GetFrameStartTime();
				}

				sendCountdownPacket = true;

				if (m_timeTillCallToEnsureBestHost < gl_hostMigrationEnsureBestHostOnStartCountdownDelayTime)
				{
					m_timeTillCallToEnsureBestHost = gl_hostMigrationEnsureBestHostOnStartCountdownDelayTime;
				}
			}

			if (!m_startGameDisabled && (g_pGameCVars->gl_skip || m_bSkipCountdown))
			{
				m_startTimer = -1.f;
				m_bSkipCountdown = false;

#if USE_PC_PREMATCH
				if (!IsRankedGame())
#endif
				{
					if (UseLobbyTeamBalancing() && !IsGameBalanced())
					{
						m_teamBalancing.ForceBalanceTeams();
						UpdateTeams();
					}
				}
			}

			if (m_votingEnabled)
			{
				if ((countdownStage == eCDS_Started) && !m_votingClosed && ((m_startTimer - dt) <= g_pGameCVars->gl_votingCloseTimeBeforeStart))
				{
					SvCloseVotingAndDecideWinner();
					sendCountdownPacket = true;
				}
			}

			if (sendCountdownPacket)
			{
				SendPacket(eGUPD_LobbyStartCountdownTimer);
			}

			if (countdownStage == eCDS_Started)
			{
				// Detect if the timer cvars have been changed
				const float timerLength = (m_initialStartTimerCountdown ? gl_initialTime : g_pGameCVars->gl_time);
				if (timerLength != m_startTimerLength)
				{
					const float diff = (timerLength - m_startTimerLength);
					m_startTimer += diff;
					m_startTimerLength = timerLength;
					SendPacket(eGUPD_UpdateCountdownTimer);
				}

				if (m_startTimer < 0.0f)
				{
					bool bCanStartSession = true;

					// Don't try to start the session mid-migration (delay call until after the migration has finished)
					if (hostMigrationState != eHMS_Idle)
					{
						bCanStartSession = false;
						CryLog("CGameLobby::Update() trying to start a game mid-migration, delaying (state=%u)", hostMigrationState);
					}

					if (bCanStartSession)
					{
						if (m_votingEnabled)
						{
							AdvanceLevelRotationAccordingToVotingResults();
						}

#if USE_PC_PREMATCH
						if (!IsRankedGame())
#endif
						{
							// Force balance the teams even if they're already balanced - won't actually mess with the teams but we
							// need to set the force balanced flag since we're not going to do it again after this
							m_teamBalancing.ForceBalanceTeams();
							UpdateTeams();
						}

						SetState(eLS_JoinSession);
					}
				}
				else
				{
					m_startTimer -= dt;
				}
			}
		}
		else
		{
			if (m_countdownStage == eCDS_Started)
			{
				m_startTimer -= dt;
			}
		}

		if (m_countdownStage == eCDS_Started)
		{
			if (m_votingEnabled)
			{
				CRY_ASSERT(g_pGameCVars->gl_checkDLCBeforeStartTime < g_pGameCVars->gl_time);
				CRY_ASSERT(g_pGameCVars->gl_checkDLCBeforeStartTime > gl_initialTime);
				const float  checkDLCReqsTime = MAX(MIN(g_pGameCVars->gl_checkDLCBeforeStartTime, g_pGameCVars->gl_time), gl_initialTime);

				if ((m_startTimer < checkDLCReqsTime) && ((m_startTimer + dt) >= checkDLCReqsTime))
				{
					CryLog("CGameLobby::Update() calling CheckDLCRequirements() [2]");
					// 1. when host is between rounds and just waits on the scoreboard when the next rotation has unloaded DLC in the vote
					// 2. when client is between rounds and just waits on the scoreboard when the next rotation has unloaded DLC in the vote
					const bool  leftSessionDueToDLCRequirementsFail = !CheckDLCRequirements();
					if (leftSessionDueToDLCRequirementsFail)
					{
						return;
					}
				}
			}
		}

#ifndef _RELEASE
		if (m_votingEnabled && gl_voteDebug)
		{
			if (m_votingCandidatesFlashInfo.tmpWatchInfoIsSet)
			{
				CryWatch("left candidate: %s (%s), num votes = %d", m_leftVoteChoice.m_levelName.c_str(), m_leftVoteChoice.m_gameRules.c_str(), m_leftVoteChoice.m_numVotes);
				CryWatch("right candidate: %s (%s), num votes = %d", m_rightVoteChoice.m_levelName.c_str(), m_rightVoteChoice.m_gameRules.c_str(), m_rightVoteChoice.m_numVotes);
				CryWatch("most votes so far: %d (%s)", m_highestLeadingVotesSoFar, (m_leftHadHighestLeadingVotes ? "left" : "right"));
			}
			if (m_votingFlashInfo.tmpWatchInfoIsSet)
			{
				if (!m_votingFlashInfo.localHasVoted)
				{
					if (!m_votingFlashInfo.votingClosed)
					{
						if (m_votingFlashInfo.localHasCandidates)
						{
							CryWatch("Cast your vote NOW!");
						}
						else
						{
							CryWatch("Awaiting candidate info...");
						}
					}
				}
				else
				{
					CryWatch("You voted %s", (m_votingFlashInfo.localVotedLeft ? "LEFT" : "RIGHT"));
				}
				if (m_votingFlashInfo.votingClosed)
				{
					if (m_votingFlashInfo.votingDrawn)
					{
						CryWatch("Voting was DRAWN, picking winner at RANDOM...");
					}
					CryWatch("Next map selected... Next: %s", (m_votingFlashInfo.leftWins ? "LEFT" : "RIGHT"));
				}
			}
			VOTING_DBG_WATCH("LOCAL vote status: %d", m_localVoteStatus);
		}
#endif

		/*const static float k_soundOffset = 0.5f;
		if(floorf(prevStartTimer + k_soundOffset) != floorf(m_startTimer + k_soundOffset))
		{
			const float time = m_initialStartTimerCountdown ? gl_initialTime : g_pGameCVars->gl_time;

			if(time > 0.0f)
			{
				m_lobbyCountdown.Play(0, "timeLeft", clamp_tpl(m_startTimer/time, 0.0f, 1.0f));
			}
		}*/

#if !defined(_RELEASE)
		if(gl_debug & 1)
		{
			if (m_countdownStage == eCDS_Started)
			{
				CryWatch("Auto start %.0f", m_startTimer);
			}
			else if (m_countdownStage == eCDS_WaitingForPlayers)
			{
				CryWatch("Waiting for players");
			}
			else if (m_countdownStage == eCDS_WaitingForBalancedGame)
			{
				CryWatch("Waiting for balanced game");
			}
		}
#endif

		if (!m_connectedToDedicatedServer)
		{
			if (m_bHasUserList && (m_nameList.Size() == 1) && (m_server == false) && (gEnv->pNetwork->GetLobby()->GetMatchMaking()->GetSessionHostMigrationState(m_currentSession) == eHMS_Idle))
			{
				CryLog("GAME LOBBY HAS DETECTED A BROKEN STATE, BAILING (we're the only one in the lobby and we're not the host)");
#if !defined(_RELEASE)
				++gl_debugLobbyBreaksGeneral;
#endif

				LeaveSession(true, false);
				if (m_bMatchmakingSession)
				{
					m_taskQueue.AddTask(CLobbyTaskQueue::eST_FindGame, false);
				}
			}
		}

		CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
		if (pFlashMenu && pFlashMenu->IsMenuActive(CFlashFrontEnd::eFlM_Menu))
		{
			IFlashPlayer *pFlashPlayer = pFlashMenu->GetFlash();
			EFlashFrontEndScreens screen = pFlashMenu->GetCurrentMenuScreen();
			if (IsGameLobbyScreen(screen))
			{
				if (m_sessionUserDataDirty)
				{
					m_sessionUserDataDirty = false;

					if (!m_server)
					{
						CMPMenuHub*  pMPMenuHub = pFlashMenu->GetMPMenu();
						CUIScoreboard*  pScoreboard = (pMPMenuHub ? pMPMenuHub->GetScoreboardUI() : NULL);

						if (!pScoreboard || (pScoreboard->ShowGameLobbyEndGame() == false))
						{
							CryLog("CGameLobby::Update() calling CheckDLCRequirements() [5]");
							// 1. when between rounds, client hammers A to get to lobby whilst server is still on victory screen
							// 2. client joining a lobby with unloaded DLC in the vote
							// 3. client accepting invitation to a match using unloaded DLC (either from a host in a lobby or a host in a game)
							// 4. client being in a private lobby when the host changes map to a DLC map the client doesn't have loaded
							const bool  leftSessionDueToDLCRequirementsFail = !CheckDLCRequirements();
							if (leftSessionDueToDLCRequirementsFail)
							{
								return;
							}
						}
					}

					SendSessionDetailsToFlash(pFlashPlayer);
				}

				float currTime  = gEnv->pTimer->GetCurrTime();
				if (m_nameList.m_dirty || (m_lastUserListUpdateTime < currTime - 0.1f))
				{
					m_lastUserListUpdateTime = currTime;

					if (m_nameList.m_dirty)
						m_nameList.m_dirty = false;

					SendUserListToFlash(pFlashPlayer);
				}
			}

			UpdateStatusMessage(pFlashPlayer);
		}

#if GAME_LOBBY_DO_ENSURE_BEST_HOST
		if ((!gEnv->IsDedicated()) && m_server)
		{
			if (m_timeTillCallToEnsureBestHost > 0.f)
			{
				m_timeTillCallToEnsureBestHost -= dt;
				if (m_timeTillCallToEnsureBestHost <= 0.f)
				{
					m_taskQueue.AddTask(CLobbyTaskQueue::eST_EnsureBestHost, true);
				}
			}
		}
#endif

		if (m_server && (hostMigrationState == eHMS_Idle))
		{
			if (m_timeTillUpdateSession > 0.f)
			{
				m_timeTillUpdateSession -= dt;
				if (m_timeTillUpdateSession <= 0.f)
				{
					CryLog("CGameLobby::Update() change in average skill ranking detected");
					m_taskQueue.AddTask(CLobbyTaskQueue::eST_Update, true);
				}
			}
		}

		if(m_server && m_startGameDisabled)
		{
			bool allEndGameResponsesReceived = true;
			const int count = m_nameList.m_sessionNames.size();
			for(int i = 0; i < count; ++i)
			{
				if(m_nameList.m_sessionNames[i].m_waitingForEndGameResponse)
				{
					allEndGameResponsesReceived = false;
					break;
				}
			}

			if(allEndGameResponsesReceived || m_waitForEndGameResponsesTimer > SERVER_END_GAME_RESPONSE_WAIT_TIME)
			{
				m_startGameDisabled = false;
				if (pFlashMenu && IsGameLobbyScreen(pFlashMenu->GetCurrentMenuScreen()))
				{
					pFlashMenu->RefreshCurrentScreen();
				}
			}
			else
			{
				m_waitForEndGameResponsesTimer += dt;
			}
		}
	}
	else if(m_state == eLS_FindGame)
	{
		CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
		if (pFlashMenu && pFlashMenu->IsMenuActive(CFlashFrontEnd::eFlM_Menu))
		{
			IFlashPlayer *pFlashPlayer = pFlashMenu->GetFlash();
			UpdateStatusMessage(pFlashPlayer);

			if (m_sessionUserDataDirty)
			{
				m_sessionUserDataDirty = false;
				SendSessionDetailsToFlash(pFlashPlayer);
			}

			if (m_nameList.m_dirty)
			{
				m_nameList.m_dirty = false;
				SendUserListToFlash(pFlashPlayer);
			}
		}
	}
}

bool CGameLobby::ShouldStartOnQuorum()
{
	bool enableOfflineCountdown = false;
#ifndef _RELEASE 
	enableOfflineCountdown = (g_pGameCVars->gl_enableOfflineCountdown != 0);
#endif
	bool bStart = (m_privateGame==false) && (IsOnlineGame() || enableOfflineCountdown);

//#ifndef _RELEASE
	bStart = (g_pGameCVars->g_startOnQuorum == 2) || ((g_pGameCVars->g_startOnQuorum == 1) && bStart);
//#endif

	return bStart;
}

void CGameLobby::UpdateDebugString()
{
	if (g_pGame->GetIGameFramework()->StartedGameContext())
	{
		g_pGame->AppendCrashDebugMessage(" Game");
		if (m_server)
		{
			g_pGame->AppendCrashDebugMessage(" Server");
		}
		g_pGame->AppendCrashDebugMessage(" ");
		g_pGame->AppendCrashDebugMessage(GetCurrentLevelName());
		g_pGame->AppendCrashDebugMessage(" ");
		g_pGame->AppendCrashDebugMessage(GetCurrentGameModeName());
		return;
	}
	if(m_state == eLS_Lobby)
	{
		g_pGame->AppendCrashDebugMessage(" Lobby");
	}
}

//-------------------------------------------------------------------------
// returns true if we're set up enough to perform the level check
bool CGameLobby::ReadyToCheckDLC()
{
	bool ready = true;

	if( !m_server && !m_hasReceivedSessionQueryCallback )
	{
		ready = false;
	}

	if( !g_pGame->GetIGameFramework()->StartedGameContext() )
	{
		ready = false;
	}

	if( g_pGame->GetIGameFramework()->GetLevelName() == NULL )
	{
		ready = false;
	}

	return ready;
}

//-------------------------------------------------------------------------
// if returns false then the user will have been returned to the main menu and the session will have been left
bool CGameLobby::CheckDLCRequirements()
{
#if !defined( _RELEASE )
	if( gl_allowDevLevels )
	{
		return true;
	}
#endif //!defined( _RELEASE )

	bool  checkOk = true;

	CDLCManager*  pDLCManager = g_pGame->GetDLCManager();
	uint32  dlcRequirements = 0;

	if (m_votingEnabled)
	{
		if (m_hasReceivedStartCountdownPacket || m_server)
		{
			if (!m_votingCandidatesFlashInfo.leftLevelMapPath.empty() && !m_votingCandidatesFlashInfo.rightLevelMapPath.empty())
			{
				dlcRequirements |= pDLCManager->GetRequiredDLCsForLevel(m_votingCandidatesFlashInfo.leftLevelMapPath);
				dlcRequirements |= pDLCManager->GetRequiredDLCsForLevel(m_votingCandidatesFlashInfo.rightLevelMapPath);
			}
		}
	}
	else
	{
		if (!m_server && m_hasReceivedSessionQueryCallback)
		{
			dlcRequirements |= m_userData[eLDI_RequiredDLCs].m_int32 | g_pGame->GetDLCManager()->GetRequiredDLCs();
		}
	}

	if(dlcRequirements > 0)
	{
		if( !CDLCManager::MeetsDLCRequirements(dlcRequirements, pDLCManager->GetLoadedDLCs()) )
		{
			checkOk = false;
		}
	}
	else
	{
		//doesn't require DLC, so lets check it's core
		if (m_votingEnabled)
		{
			if (m_hasReceivedStartCountdownPacket || m_server)
			{
				if (!m_votingCandidatesFlashInfo.leftLevelMapPath.empty() && !m_votingCandidatesFlashInfo.rightLevelMapPath.empty())
				{
					const char* pTrimmedLevelName = strrchr(m_votingCandidatesFlashInfo.leftLevelMapPath, '/');
					if (pTrimmedLevelName)
					{
						pTrimmedLevelName++;
					}
					else
					{
						pTrimmedLevelName = m_votingCandidatesFlashInfo.leftLevelMapPath;
					}

					checkOk &= pDLCManager->IsLevelStandard( pTrimmedLevelName );

					pTrimmedLevelName = strrchr(m_votingCandidatesFlashInfo.rightLevelMapPath, '/');
					if (pTrimmedLevelName)
					{
						pTrimmedLevelName++;
					}
					else
					{
						pTrimmedLevelName = m_votingCandidatesFlashInfo.rightLevelMapPath;
					}

					checkOk &= pDLCManager->IsLevelStandard( pTrimmedLevelName );
				}
			}
		}
		else
		{
			if (!m_server && m_hasReceivedSessionQueryCallback && g_pGame->GetIGameFramework()->StartedGameContext() )
			{
				const char* pLevelName = g_pGame->GetIGameFramework()->GetLevelName();

				if( pLevelName != NULL )
				{
					// Strip off the first part from the level name (e.g. "Wars/")
					const char* pTrimmedLevelName = strrchr(pLevelName, '/');
					if (pTrimmedLevelName)
					{
						pTrimmedLevelName++;
					}
					else
					{
						pTrimmedLevelName = pLevelName;
					}

					checkOk = pDLCManager->IsLevelStandard( pTrimmedLevelName );
				}
			}
		}

	}

	if( checkOk == false )
	{
		if (CMPMenuHub* pMPMenu=CMPMenuHub::GetMPMenuHub())
		{
			pMPMenu->GoToCurrentLobbyServiceScreen();

			if (m_state != eLS_Leaving)
			{
				if (CGameLobbyManager* pGameLobbyManager=g_pGame->GetGameLobbyManager())
				{
					pGameLobbyManager->LeaveGameSession(CGameLobbyManager::eLSR_Menu);
				}
			}
		}

		g_pGame->GetWarnings()->AddWarning("DLCUnavailable", NULL);
	}

	return checkOk;
}

//---------------------------------------
bool CGameLobby::ShouldCheckForBestHost()
{
	bool result = false;

	bool hostMigrationUseAutoLobbyMigrateInPrivateGames = false;
#ifndef _RELEASE
	hostMigrationUseAutoLobbyMigrateInPrivateGames = (g_pGameCVars->g_hostMigrationUseAutoLobbyMigrateInPrivateGames != 0);
#endif
	if ((!gEnv->IsDedicated()) && (IsMatchmakingGame() || hostMigrationUseAutoLobbyMigrateInPrivateGames) && gl_allowEnsureBestHostCalls)
	{
		if ((m_countdownStage != eCDS_Started) || (m_startTimer > gl_hostMigrationEnsureBestHostGameStartMinimumTime))
		{
			ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
			if (pLobby)
			{
				ICryMatchMaking *pMatchmaking = pLobby->GetMatchMaking();
				if (pMatchmaking)
				{
					eHostMigrationState migrationState = pMatchmaking->GetSessionHostMigrationState(m_currentSession);

					if (migrationState == eHMS_Idle)
					{
						result = true;
					}
				}
			}
		}
	}

	return result;
}

//---------------------------------------
// [static]
void CGameLobby::MatchmakingEnsureBestHostCallback( CryLobbyTaskID taskID, ECryLobbyError error, void* arg )
{
	ENSURE_ON_MAIN_THREAD;

	CGameLobby *pLobby = static_cast<CGameLobby *>(arg);

	CryLog("CGameLobby::MatchmakingEnsureBestHostCallback error %d Lobby: %p", (int)error, pLobby);
	// Should call this but we're not currently waiting for the callback
	pLobby->NetworkCallbackReceived(taskID, error);

#ifndef _RELEASE
	if (gl_debugForceLobbyMigrations)
	{
		ICryMatchMaking *pMatchMaking = gEnv->pNetwork->GetLobby()->GetMatchMaking();
		eHostMigrationState migrationState = pMatchMaking->GetSessionHostMigrationState(pLobby->m_currentSession);
		if ((migrationState == eHMS_Idle) && (pLobby->m_server))
		{
			pLobby->m_timeTillCallToEnsureBestHost = gl_debugForceLobbyMigrationsTimer;
		}
	}
#endif
}

//-------------------------------------------------------------------------
bool CGameLobby::IsGameLobbyScreen(EFlashFrontEndScreens screen)
{
	if ( screen == eFFES_game_lobby )
	{
		return true;
	}

	return false;
}

//-------------------------------------------------------------------------
void CGameLobby::UpdateStatusMessage(IFlashPlayer *pFlashPlayer)
{
	if (!pFlashPlayer)
		return;

	CryFixedStringT<64> statusString;

	bool updateMatchmaking = false;
	bool bShowOnPlayOnlineScreen = false;

	const ELobbyState lobbyState = m_state;

	const int players = m_nameList.Size();
	const int playersNeeded = g_pGame->GetCVars()->g_minplayerlimit - players;

	switch (lobbyState)
	{
		case eLS_FindGame:
		{
			statusString = "@ui_menu_gamelobby_searching";
			updateMatchmaking = true;
			break;
		}
		case eLS_Initializing:
		{
			int deleteTask = m_taskQueue.LastInstanceOf(CLobbyTaskQueue::eST_Delete);
			if ((deleteTask == -1) || ((deleteTask < m_taskQueue.LastInstanceOf(CLobbyTaskQueue::eST_Create)) && (deleteTask < m_taskQueue.LastInstanceOf(CLobbyTaskQueue::eST_Join))))
			{
				statusString = "@ui_menu_gamelobby_joining";
				updateMatchmaking = true;
				bShowOnPlayOnlineScreen = true;
			}
			break;
		}
		case eLS_Leaving:
		{
			statusString = "@ui_menu_gamelobby_joining";
			updateMatchmaking = true;
			break;
		}
		case eLS_Lobby:						// Deliberate fall-through
		case eLS_EndSession:
		{
			if (!ShouldStartOnQuorum())
			{
				if (m_server)
				{
					statusString = "@ui_menu_gamelobby_select_start_match";
				}
				else
				{
					statusString = "@ui_menu_gamelobby_waiting_for_server";
				}
			}
			else
			{
				if (m_bWaitingForGameToFinish)
				{
					statusString = CHUDUtils::LocalizeString("@ui_menu_gamelobby_waiting_for_next_round", statusString.c_str());
				}
				else if (m_countdownStage == eCDS_Started)
				{
					float timeToVote = m_startTimer - g_pGameCVars->gl_votingCloseTimeBeforeStart;
					if (m_votingEnabled && m_votingClosed==false && timeToVote>=0.f)
					{
						float timeLeft = MAX(0.f, timeToVote+1.f);	// Round up, don't show 0 sec
						statusString.Format("%0.f", timeLeft);
						if (timeLeft < 2.f)
						{
							statusString = CHUDUtils::LocalizeString("@ui_menu_gamelobby_votecountdown_single", statusString.c_str());
						}
						else
						{
							statusString = CHUDUtils::LocalizeString("@ui_menu_gamelobby_votecountdown", statusString.c_str());
						}
					}
					else
					{
						float timeLeft = MAX(0.f, m_startTimer+1.f);	// Round up, don't show 0 sec
						statusString.Format("%0.f", timeLeft);
						if (timeLeft < 2.f)
						{
							statusString = CHUDUtils::LocalizeString("@ui_menu_gamelobby_autostart_single", statusString.c_str());
						}
						else
						{
							statusString = CHUDUtils::LocalizeString("@ui_menu_gamelobby_autostart", statusString.c_str());
						}
					}
				}
				else if(m_countdownStage == eCDS_WaitingForMatchHighlights)
				{
					statusString = CHUDUtils::LocalizeString("@ui_menu_gamelobby_waitingForMatchHighlights");
				}
				else if (m_countdownStage == eCDS_WaitingForPlayers)
				{
					if (playersNeeded > 1)
					{
						statusString.Format("%d", playersNeeded);
						statusString = CHUDUtils::LocalizeString("@ui_menu_gamelobby_waiting_for_x_players", statusString.c_str());
					}
					else
					{
						statusString = "@ui_menu_gamelobby_waiting_for_player";
					}
				}
				else
				{
#if !USE_PC_PREMATCH
					float timeRemaining = g_pGameCVars->gl_waitForBalancedGameTime - gEnv->pTimer->GetFrameStartTime().GetDifferenceInSeconds(m_timeStartedWaitingForBalancedGame);
					statusString.Format("%.0f", max(0.f, timeRemaining));
					statusString = CHUDUtils::LocalizeString("@ui_menu_gamelobby_waiting_for_opponents", statusString.c_str());
#endif
				}
			}
			break;
		}
		case eLS_JoinSession:			// Deliberate fall-through
		case eLS_Game:						// Deliberate fall-through
		case eLS_PreGame:
		{
			statusString = "@ui_menu_gamelobby_starting_game";
			break;
		}
	}

	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (pFlashMenu != NULL && pFlashMenu->IsMenuActive(CFlashFrontEnd::eFlM_Menu))
	{
		if (IsGameLobbyScreen(pFlashMenu->GetCurrentMenuScreen()))
		{
			if (updateMatchmaking)
			{
				UpdateMatchmakingDetails(pFlashPlayer, statusString.c_str());
				pFlashPlayer->SetVariable("_root.Title", SFlashVarValue(" "));
			}
			else
			{
				pFlashPlayer->SetVariable("_root.Title", SFlashVarValue(statusString.c_str()));
			}
		}
		else
		{
			bool bShowMessage = bShowOnPlayOnlineScreen;
			if (!bShowMessage)
			{
				const EFlashFrontEndScreens currentScreen = pFlashMenu->GetCurrentMenuScreen();
				if ((currentScreen != eFFES_play_online) && (currentScreen != eFFES_play_lan))
				{
					bShowMessage = true;
				}
			}

			pFlashPlayer->Invoke1("_root.setTopRightCaption", bShowMessage ? statusString.c_str() : "");
		}
	}
}

//static------------------------------------------------------------------------
bool CGameLobby::SortPlayersByTeam(const SFlashLobbyPlayerInfo &elem1, const SFlashLobbyPlayerInfo &elem2)
{
	if (elem1.m_teamId!=0 && elem2.m_teamId==0)
	{
		return true;
	}
	else if (elem2.m_teamId!=0 && elem1.m_teamId==0)
	{
		return false;
	}
	else if (elem1.m_onLocalTeam==true && elem2.m_onLocalTeam==false)
	{
		return true;
	}
	else if (elem1.m_onLocalTeam==false && elem2.m_onLocalTeam==true)
	{
		return false;
	}
	else
	{
		if (elem1.m_teamId < elem2.m_teamId)
			return true;
		else
			return false;
	}
}

//-------------------------------------------------------------------------
void CGameLobby::ClearChatMessages()
{
#if ENABLE_CHAT_MESSAGES
	m_chatMessagesIndex = 0;

	for (int i=0; i<NUM_CHATMESSAGES_STORED; ++i)
	{
		m_chatMessagesArray[i].Clear();
	}
#endif
}

//-------------------------------------------------------------------------
void CGameLobby::SendChatMessagesToFlash(IFlashPlayer *pFlashPlayer)
{
#if ENABLE_CHAT_MESSAGES

	IFlashVariableObject *textInputObj = NULL;
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("RightPane.TextChat.ChatElements.TextChatEntry"), textInputObj);

	SFlashVarValue maxChars(MAX_CHATMESSAGE_LENGTH-1);
	textInputObj->SetMember("maxChars", maxChars);

	FE_FLASHOBJ_SAFERELEASE(textInputObj);

	int index = m_chatMessagesIndex+1;
	if (index >= NUM_CHATMESSAGES_STORED)
		index = 0;

	int startIndex = index;

	do
	{
		m_chatMessagesArray[index].SendChatMessageToFlash(pFlashPlayer, true);

		++index;

		if (index >= NUM_CHATMESSAGES_STORED)
			index = 0;
	} while(index != startIndex);
#endif
}

//-------------------------------------------------------------------------
void CGameLobby::SendUserListToFlash(IFlashPlayer *pFlashPlayer)
{
	if (!pFlashPlayer)
		return;

	CSquadManager* pSquadMgr = g_pGame->GetSquadManager();

	const SSessionNames *sessionNames = &m_nameList;
	int size = sessionNames->Size();

	bool useSquadUserlist = false;
	const ELobbyState lobbyState = m_state;

	if (m_bMatchmakingSession)
	{
		switch (lobbyState)
		{
			case eLS_FindGame:		// Deliberate fall-through
			case eLS_Initializing:
			case eLS_Leaving:
				{
					if (size == 0)
					{
						useSquadUserlist = true;
						sessionNames = pSquadMgr->GetSessionNames();
						size = sessionNames->Size();
					}
				}
				break;
		}
	}

	CryUserID pSquadLeaderId = pSquadMgr->GetSquadLeader();

	int localTeam = 0;

	bool useTeams = (g_pGameCVars->g_autoAssignTeams != 0) && (m_isTeamGame == true);
	if (m_privateGame == false)
	{
		if ((m_countdownStage == eCDS_WaitingForPlayers) || (m_votingEnabled && m_votingClosed==false))
		{
			useTeams = false;
		}
	}

#if !defined(_RELEASE)
	useTeams |= (gl_lobbyForceShowTeams != 0);
#endif

	const int MAX_PLAYERS = MAX_PLAYER_LIMIT;
	CryFixedArray<SFlashLobbyPlayerInfo, MAX_PLAYERS> playerInfos;
	int numPushedPlayers = 0;

	for (int nameIdx(0); (nameIdx < size) && (numPushedPlayers < MAX_PLAYERS); ++nameIdx)
	{
		const SSessionNames::SSessionName *pPlayer = &sessionNames->m_sessionNames[nameIdx];

		if (pPlayer->m_isDedicated)
		{
			continue;
		}

		if (pPlayer->m_name[0] == 0)
		{
			continue;
		}

		if(!pPlayer->m_userDataReceived)
		{
			continue;
		}

		const bool isSpectator = pPlayer->m_userData[eLUD_Spectator] > 0;
		if(isSpectator != m_bShowSpectators)
		{
			continue;
		}

		SFlashLobbyPlayerInfo playerInfo;

		if (useSquadUserlist)	// If using the squad list, 
		{
			uint32 channelId = pPlayer->m_conId.m_uid;
			bool isLocal = (nameIdx==0);

			CryUserID userId = pSquadMgr->GetUserIDFromChannelID(channelId);
			bool isSquadLeader = (pSquadLeaderId.IsValid() && (pSquadLeaderId == userId));

			playerInfo.m_rank = (uint8)pPlayer->m_userData[eLUD_Rank];
			playerInfo.m_reincarnations = pPlayer->GetReincarnations();
			pPlayer->GetDisplayName(playerInfo.m_nameString);

			playerInfo.m_teamId = 0;
			playerInfo.m_onLocalTeam = isLocal;
			playerInfo.m_conId = channelId; // Squad channel id, NOT game channel id
			playerInfo.m_isLocal = isLocal;	// Currently local player is always index 0
			playerInfo.m_isSquadMember = pSquadMgr->IsSquadMateByUserId(userId);
			playerInfo.m_isSquadLeader = isSquadLeader;
			playerInfo.m_voiceState = (uint8)eLVS_off;
			playerInfo.m_entryType = eLET_Squad;
		}
		else
		{
			uint32 channelId = pPlayer->m_conId.m_uid;
			bool isLocal = (nameIdx==0);
			if (isLocal)
			{
				localTeam = pPlayer->m_teamId;
			}

			CryUserID userId = GetUserIDFromChannelID(channelId);
			uint8 voiceState = (uint8)GetVoiceState(channelId);
			bool isSquadLeader = (pSquadLeaderId.IsValid() && (pSquadLeaderId == userId));

			playerInfo.m_rank = (uint8)pPlayer->m_userData[eLUD_Rank];
			playerInfo.m_reincarnations = pPlayer->GetReincarnations();
			pPlayer->GetDisplayName(playerInfo.m_nameString);

			if (useTeams)
			{
				playerInfo.m_teamId = pPlayer->m_teamId;
				playerInfo.m_onLocalTeam = (playerInfo.m_teamId == localTeam);
			}
			else
			{
				playerInfo.m_teamId = 0;
				playerInfo.m_onLocalTeam = isLocal;
			}

			playerInfo.m_conId = channelId;
			playerInfo.m_isLocal = isLocal;	// Currently local player is always index 0
			playerInfo.m_isSquadMember = pSquadMgr->IsSquadMateByUserId(userId);
			playerInfo.m_isSquadLeader = isSquadLeader;
			playerInfo.m_voiceState = voiceState;
			playerInfo.m_entryType = eLET_Lobby;
		}

		playerInfos.push_back(playerInfo);
		++ numPushedPlayers;
	}

#ifndef _RELEASE
	if (gl_dummyUserlistTeam0 || gl_dummyUserlistTeam1 || gl_dummyUserlistTeam2)
	{
		const	int dummyUsersSize = (gl_dummyUserlistTeam0 + gl_dummyUserlistTeam1 + gl_dummyUserlistTeam2);

		const int useSize = MIN(size+dummyUsersSize, MAX_PLAYERS);

		int team0Count = gl_dummyUserlistTeam0;
		int team1Count = gl_dummyUserlistTeam1;
		int team2Count = gl_dummyUserlistTeam2;
		
		for (int nameIdx(size); (nameIdx<useSize); nameIdx++)
		{
			SFlashLobbyPlayerInfo playerInfo;

			playerInfo.m_rank = nameIdx;
			playerInfo.m_reincarnations = (nameIdx%5) ? 0 : nameIdx;

			if (nameIdx==5)
			{
				playerInfo.m_nameString = HUD_CVARS_NAMES_AS_WS_WITH_CLAN;
			}
			else
			{
				playerInfo.m_nameString.Format("[WWWW] WWWWWWWWWWWWWW%.2d", nameIdx);
			}

			if (useTeams)
			{
				if (team0Count)
				{
					playerInfo.m_teamId = 0;
					team0Count--;
				}
				else if (team1Count)
				{
					playerInfo.m_teamId = 1;
					team1Count--;
				}
				else if (team2Count)
				{
					playerInfo.m_teamId = 2;
					team2Count--;
				}
			}
			else
			{
				playerInfo.m_teamId = 0;
			}
			playerInfo.m_conId = 100+nameIdx;
			playerInfo.m_isLocal = false;
			playerInfo.m_isSquadMember = (nameIdx%3) ? false : true;
			playerInfo.m_isSquadLeader = ((nameIdx%3) || (nameIdx==3)) ? false : true;
			playerInfo.m_onLocalTeam = (playerInfo.m_teamId == localTeam);
			playerInfo.m_voiceState = nameIdx%6;
			playerInfo.m_entryType = eLET_Lobby;

			playerInfos.push_back(playerInfo);
		}
	}
#endif

	std::sort(playerInfos.begin(), playerInfos.end(), SortPlayersByTeam); // Sort players by team

	size = playerInfos.size();

	IFlashVariableObject *pPushArray = NULL, *pRoot = NULL, *pPlayerCount = NULL;
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("m_namesList"), pPushArray);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("RightPane.PlayerCount"), pPlayerCount);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, pRoot);

#if ENABLE_CHAT_MESSAGES
	bool chatEnabled = (lobbyState==eLS_Lobby); // Only show the chat button if in a lobby
#else
	bool chatEnabled = false;
#endif
	pRoot->SetMember("m_maxPlayers", MAX_PLAYERS);
	pRoot->Invoke1("ChatBtnEnabled", chatEnabled);

	CryFixedStringT<4> playersStr;
	CryFixedStringT<4> maxPlayersStr;

	int numSpectators = m_teamBalancing.GetNumSpectators();
	playersStr.Format("%d", size + numSpectators);
	maxPlayersStr.Format("%d", MAX_PLAYERS);

	if(numSpectators == 0)
	{
		CryFixedStringT<32> playersText = CHUDUtils::LocalizeString("@ui_menu_gamelobby_players", playersStr.c_str(), maxPlayersStr.c_str());
		pPlayerCount->SetText(playersText.c_str());
	}
	else
	{
		CryFixedStringT<4> numSpectatorsStr;
		numSpectatorsStr.Format("%d", numSpectators);

		CryFixedStringT<32> playersText = CHUDUtils::LocalizeString("@ui_menu_gamelobby_players_spect", playersStr.c_str(), numSpectatorsStr.c_str(), maxPlayersStr.c_str());
		pPlayerCount->SetText(playersText.c_str());
	}

	// Flash adds players into teams if they are set.
	// Any players on team 0 on a team game get dumped into which ever team has free slots. You should never be stuck on team 0 in a team game, only perhaps for a frame or 2 when setting it.
	// Players are ordered with team 0 being last so it can put them in a team if they don't have one, purely for display purposes.

	pPushArray->ClearElements();

	for (int playerIdx(0); (playerIdx<size); ++playerIdx)
	{
		IFlashVariableObject *pNewObject = NULL;
		if (pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
		{
			const bool bRankValid = (playerInfos[playerIdx].m_rank > 0);
			SFlashVarValue rankInt(playerInfos[playerIdx].m_rank);
			SFlashVarValue rankNull("");

			pNewObject->SetMember("Name", playerInfos[playerIdx].m_nameString.c_str());
			pNewObject->SetMember("Rank", bRankValid ? rankInt : rankNull);
			pNewObject->SetMember("Reincarnations", playerInfos[playerIdx].m_reincarnations);
			pNewObject->SetMember("TeamId", playerInfos[playerIdx].m_teamId);
			pNewObject->SetMember("ConId", playerInfos[playerIdx].m_conId);
			pNewObject->SetMember("Local", playerInfos[playerIdx].m_isLocal);
			pNewObject->SetMember("SquadMember", playerInfos[playerIdx].m_isSquadMember);
			pNewObject->SetMember("SquadLeader", playerInfos[playerIdx].m_isSquadLeader);
			pNewObject->SetMember("VoiceState", playerInfos[playerIdx].m_voiceState);
			pNewObject->SetMember("EntryType", (int)playerInfos[playerIdx].m_entryType);
			pPushArray->PushBack(pNewObject);

			FE_FLASHOBJ_SAFERELEASE(pNewObject);
		}
	}
	FE_FLASHOBJ_SAFERELEASE(pPushArray);
	FE_FLASHOBJ_SAFERELEASE(pRoot);
	FE_FLASHOBJ_SAFERELEASE(pPlayerCount);

	pFlashPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("UpdatePlayerListNames"), (useTeams ? localTeam : 0));
}

const char* CGameLobby::GetMapDescription(const char* levelFileName, CryFixedStringT<64>* pOutLevelDescription)
{
	CRY_ASSERT(pOutLevelDescription);

	ILevelInfo* pLevelInfo = gEnv->pGame->GetIGameFramework()->GetILevelSystem()->GetLevelInfo(levelFileName);
	if(pLevelInfo)
	{
		CryFixedStringT<32> levelPath;
		string strLevelName(levelFileName);
		levelPath.Format("%s/%s.xml", pLevelInfo->GetPath(), PathUtil::GetFileName(strLevelName).c_str());

		XmlNodeRef mapInfo = GetISystem()->LoadXmlFromFile(levelPath.c_str());
		if(mapInfo)
		{
			XmlNodeRef imageNode = mapInfo->findChild("DescriptionText");
			if(imageNode)
			{
				if (const char* text = imageNode->getAttr("text"))
				{
					*pOutLevelDescription = text;
				}
			}
		}
	}

	return pOutLevelDescription->c_str();
}

//-------------------------------------------------------------------------
void CGameLobby::UpdateMatchmakingDetails(IFlashPlayer *pFlashPlayer, const char* statusMessage)
{
	// Show searching panel.
	pFlashPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("UpdateMatchmakingDetails"), statusMessage);
}

//-------------------------------------------------------------------------
void CGameLobby::SendSessionDetailsToFlash(IFlashPlayer *pFlashPlayer, const char* levelOverride/*=0*/)
{
	if (!pFlashPlayer)
		return;

	const ELobbyState lobbyState = m_state;

	if (m_bMatchmakingSession)
	{
		switch (lobbyState)
		{
			case eLS_FindGame:		// Deliberate fall-through
			case eLS_Leaving:
				{
					UpdateMatchmakingDetails(pFlashPlayer, "@ui_menu_gamelobby_searching");
					return;
				}
				break;
			case eLS_Initializing:
				{
					UpdateMatchmakingDetails(pFlashPlayer, "@ui_menu_gamelobby_joining");
					return;
				}
				break;
		};
	}

	bool votingEnabled = (m_votingEnabled && m_votingFlashInfo.localHasCandidates);
	if (votingEnabled==false)
	{
		// If we don't have any session details, or are matchmaking and don't have playlist details - show fetching info status instead of level details.
		if (!m_server && (!m_hasReceivedSessionQueryCallback || (m_bMatchmakingSession && (!m_hasReceivedPlaylistSync || (!m_hasReceivedStartCountdownPacket && !m_bWaitingForGameToFinish)))))
		{
			UpdateMatchmakingDetails(pFlashPlayer, "@ui_menu_gamelobby_fetching");
		}
		else
		{
			// No voting - display single map image with gamemode and variant.
			CryFixedWStringT<32> variantName;
			CryFixedWStringT<32> gameModeName;

			CryFixedStringT<32> tempString;

			CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
			if (pPlaylistManager)
			{
				const SGameVariant* pVariant = pPlaylistManager->GetVariant(pPlaylistManager->GetActiveVariantIndex());
				if (pVariant)
				{
					tempString = pVariant->m_localName.c_str();
				}
			}
			variantName = CHUDUtils::LocalizeStringW(tempString.c_str());

			if (m_currentGameRules.empty())
			{
				gameModeName.clear();
				CryLog("CGameLobby::SendSessionDetailsToFlash() We're in trouble, our currentGameRules is empty. Hide an invalid string ID, but nothing good is going to be onscreen");
			}
			else
			{
				tempString.Format("@ui_rules_%s", m_currentGameRules.c_str());
				gameModeName = CHUDUtils::LocalizeStringW(tempString.c_str());
			}

			if (levelOverride)
			{
				m_uiOverrideLevel = levelOverride;
			}

			CryFixedWStringT<64> fullModeName;
			CryFixedStringT<128> flashLevelImageName;
			CryFixedStringT<64> flashLevelDescription;
			CryFixedStringT<32> levelFileName = m_uiOverrideLevel.empty() ? GetCurrentLevelName() : m_uiOverrideLevel.c_str();
			CFlashFrontEnd * pFlashFrontEnd = g_pGame->GetFlashMenu();
			if (pFlashFrontEnd)
			{
				pFlashFrontEnd->GetImageName(levelFileName.c_str(), &flashLevelImageName, CFlashFrontEnd::eLSI_Preview);
			}
			

			bool bUsingLevelOverride = m_uiOverrideLevel.empty()==false;
			if (bUsingLevelOverride)
			{
				GetMapDescription(levelFileName.c_str(), &flashLevelDescription);
				fullModeName.Format(L"%ls", gameModeName.c_str());
			}
			else
			{
				fullModeName.Format(L"%ls - %ls", gameModeName.c_str(), variantName.c_str());
			}

			levelFileName = PathUtil::GetFileName(levelFileName.c_str()).c_str();
			levelFileName = g_pGame->GetMappedLevelName(levelFileName.c_str());

			bool allowMapCycling = m_server && m_bMatchmakingSession==false && m_bChoosingGamemode==false && bUsingLevelOverride==false;

			SFlashVarValue pArgs[] = { fullModeName.c_str()
				, levelFileName.c_str()
					,	flashLevelImageName.c_str()
					, allowMapCycling
					, bUsingLevelOverride
					, flashLevelDescription.c_str() };

			pFlashPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("UpdateSessionDetails"), pArgs, ARRAY_COUNT(pArgs));
		}
	}
	else
	{
		// Voting enabled - either show voting options or if voting has finished, the winner.
		SFlashVarValue pArgs[] = { m_votingFlashInfo.votingClosed
			, m_votingFlashInfo.votingDrawn
				,	m_votingFlashInfo.leftWins
				, m_votingFlashInfo.localHasVoted
				, m_votingFlashInfo.localVotedLeft
				, m_votingFlashInfo.leftNumVotes
				, m_votingFlashInfo.rightNumVotes
				, m_votingCandidatesFlashInfo.leftLevelImage.c_str()
				, m_votingCandidatesFlashInfo.leftLevelName.c_str()
				, m_votingCandidatesFlashInfo.leftRulesName.c_str()
				, m_votingCandidatesFlashInfo.rightLevelImage.c_str()
				, m_votingCandidatesFlashInfo.rightLevelName.c_str()
				, m_votingCandidatesFlashInfo.rightRulesName.c_str()
				, m_votingFlashInfo.votingStatusMessage.c_str()
		};
		pFlashPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("UpdateSessionVotingDetails"), pArgs, ARRAY_COUNT(pArgs));
	}
}

//-------------------------------------------------------------------------
ECryLobbyError CGameLobby::DoQuerySession(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId)
{
	CryLog("CGameLobby::DoQuerySession() pLobby=%p", this);
	CRY_ASSERT(m_taskQueue.GetCurrentTask() == CLobbyTaskQueue::eST_Query);

#if !USE_CRYLOBBY_GAMESPY	// on GameSpy servers can call this too, to get thier serverId used for ServerImageCache
	CRY_ASSERT(!m_server);
#endif

	ECryLobbyError result = pMatchMaking->SessionQuery(m_currentSession, &taskId, CGameLobby::MatchmakingSessionQueryCallback, this);

	return result;
}

//-------------------------------------------------------------------------
void CGameLobby::UpdateState()
{
	//done in update to handle callbacks from network thread
	if(m_stateHasChanged)
	{
		if (m_state == eLS_PreGame)
		{
			SetState(eLS_Game);
		}

		m_stateHasChanged = false;
	}
}

//-------------------------------------------------------------------------
bool CGameLobby::CheckRankRestrictions()
{
	bool bAllowedToJoin = true;

	if (!gEnv->IsDedicated())
	{
		CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
		if (pPlaylistManager)
		{
			int activeVariant = pPlaylistManager->GetActiveVariantIndex();
			const SGameVariant *pGameVariant = (activeVariant >= 0) ? pPlaylistManager->GetVariant(activeVariant) : NULL;
			const int localRank = CPlayerProgression::GetInstance()->GetData(EPP_Rank);
			const int reincarnations = CPlayerProgression::GetInstance()->GetData(EPP_Reincarnate);

			const char*  pWarning = NULL;  // a NULL warning means everything's OK and we're allowed to join

			{
				int restrictRank = pGameVariant ? pGameVariant->m_restrictRank : 0;
				if (restrictRank)
				{
					if (localRank > restrictRank || reincarnations > 0)
					{
						pWarning = "RankTooHigh";
					}
				}
			}

			if (!pWarning)
			{
				int requireRank = pGameVariant ? pGameVariant->m_requireRank : 0;
				if (requireRank)
				{
					if (localRank < requireRank)
					{
						pWarning = "RankTooLow";
					}
				}
			}

			// alright, all checks are done... time to see if we're allowed

			bAllowedToJoin = (pWarning == NULL);
			if (!bAllowedToJoin)
			{
				LeaveSession(true, false);
				g_pGame->GetWarnings()->AddWarning(pWarning, NULL);
			}
		}
	}

	return bAllowedToJoin;
}

//-------------------------------------------------------------------------
void CGameLobby::EnterState(ELobbyState prevState, ELobbyState newState)
{
	m_state = newState;

	CryLog("[CG] CGameLobby::EnterState() entering state %i from %i Lobby: %p", int(newState), int(prevState), this);
	INDENT_LOG_DURING_SCOPE();


	switch(newState)
	{
	case eLS_JoinSession:
		{
			bool bAllowedToJoin = CheckRankRestrictions();
			if (bAllowedToJoin)
			{
				if (m_server && (gEnv->pLobby->GetLobbyServiceType() == eCLS_Online))
				{
					m_taskQueue.AddTask(CLobbyTaskQueue::eST_UpdateGameAttributes, false);
				}
				m_taskQueue.AddTask(CLobbyTaskQueue::eST_SessionStart, false);
				SetLocalVoteStatus(eLVS_awaitingCandidates);		// Reset our vote ready for the next round

				if( m_bMatchmakingSession )
				{
					//now 'seems' like a good place to say we're starting a game
					CPlaylistManager* pPlaylists = g_pGame->GetPlaylistManager();

					if( const SPlaylist* pCurrentPlaylist = pPlaylists->GetCurrentPlaylist() )
					{
						int variantIndex = pPlaylists->GetActiveVariantIndex();
						g_pGame->GetPlaylistActivityTracker()->CreatedGame( pCurrentPlaylist->id, variantIndex );
					}
				}
			}
			break;
		}
	case eLS_EndSession:
		{
			if (m_server)
			{
				//Mark all current players in the lobby as waiting to receive an end game response (Other than local client if we are the not dedicated)
				const int count = m_nameList.m_sessionNames.size();
				if(count && gEnv->IsDedicated())
				{
					m_nameList.m_sessionNames[0].m_waitingForEndGameResponse = true;
				}

				for(int i = 1; i < count; ++i)
				{
					m_nameList.m_sessionNames[i].m_waitingForEndGameResponse = true;
				}

				SendPacket(eGUPD_LobbyEndGame);
				m_countdownStage = eCDS_WaitingForMatchHighlights;
			}
			else if (g_pGame->GetIGameFramework()->GetClientActor() == NULL)
			{
				CryLog("  game has finished - we never finished loading, abort");
				ReturnToLobby();
			}

			m_taskQueue.AddTask(CLobbyTaskQueue::eST_SessionEnd, false);
#if USE_BLAZE
			if (gEnv->pLobby->GetLobbyServiceType() == eCLS_Online)
			{
				const bool bIsRankedGame = IsRankedGame();
				if (bIsRankedGame)
				{
					m_taskQueue.AddTask(CLobbyTaskQueue::eST_ReportGame, false);
				}
				m_taskQueue.AddTask(CLobbyTaskQueue::eST_ReplayGame, false);

				if (!gEnv->IsDedicated() && (gEnv->pLobby->GetLobbyServiceType() == eCLS_Online) && bIsRankedGame)
				{
					m_taskQueue.AddTask(CLobbyTaskQueue::eST_ReportGameOffline, false);
				}
			}
#endif
			break;
		}
	case eLS_PreGame:
		{
			
			m_loadingGameRules = m_currentGameRules.c_str();
			m_loadingLevelName = GetCurrentLevelName();

			CFlashFrontEnd *pFFE = g_pGame->GetFlashMenu();
			if (pFFE)
			{
				pFFE->Execute(CFlashFrontEnd::eFECMD_load_with_movie_mp, GetCurrentLevelName()); 
			}

			OnGameStarting();

#if USE_BLAZE
			//start EA telemetry session here
			ChangeTelemetryGameplaySession( m_currentSession );
#endif

			break;
		}
	case eLS_Game:
		{
			// Force godmode to be off!
			ICVar *pCVar = gEnv->pConsole->GetCVar("g_godmode");
			if (pCVar)
			{
				if (pCVar->GetIVal() != 0)
				{
					CryLog("CGameLobby::EnterState(eLS_Game), g_godmode is set! resetting to 0");
					pCVar->Set(0);
				}
			}

			if (m_server)
			{
				m_loadingGameRules = m_currentGameRules;
				m_loadingLevelName = GetCurrentLevelName();
			}

			// Because we are using the lobby, we can set a hint which allows the loading system to queue the client map load a lot sooner
			ICryLobby* pLobby = gEnv->pNetwork->GetLobby();
			if (pLobby)
			{
				pLobby->SetCryEngineLoadHint(GetLoadingLevelName(), GetLoadingGameModeName());
			}

#if USE_BLAZE
			CStatsEntityIdRegistry* pIdRegistry = g_pGame->GetStatsEntityIdRegistry();
			if( pIdRegistry )
			{
				//not necessary, as the Blaze server will get the mode and map from the GameID, but possibly useful
				m_gameReport.modeId = pIdRegistry->GetGameModeId( GetLoadingGameModeName() );

				const char *pLevelName = GetLoadingLevelName();
				const char *pStrippedLevelName = strstr(pLevelName, "/");
				m_gameReport.mapId = pIdRegistry->GetMapId(pStrippedLevelName ? (pStrippedLevelName + 1) : pLevelName );
			}

			ClearPlayerReports();
			ClearPlayerOfflineReport();

#endif

			if(m_server)
			{
				// does this need to check for uninitialised data if dedicated?
				m_taskQueue.AddTask(CLobbyTaskQueue::eST_Update, true);
				m_randomSeed = g_pGame->GetRandomNumber() % 256;
				SendPacket(eGUPD_LobbyGameHasStarted);	//informs clients who are in the lobby straight away
				StartGame();
			}
			else
			{
				ICVar *pCVarMaxPlayers = gEnv->pConsole->GetCVar("sv_maxplayers");
				if (pCVarMaxPlayers)
				{
					uint32 maxPlayers = m_sessionData.m_numPublicSlots + m_sessionData.m_numPrivateSlots;
					pCVarMaxPlayers->Set((int) maxPlayers);
				}

				CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
				if (pPlaylistManager)
				{
					pPlaylistManager->SetModeOptions();
				}
				g_pGame->GetIGameFramework()->ExecuteCommandNextFrame(m_joinCommand);
				m_bCanAbortLoading = true;
			}

			m_clientReadyToReturnToLobby = false;
			m_sessionCleanedUp = false;
		}
		break;

	case eLS_PostGame:
		{
			if( gEnv && gEnv->pCryPak )
			{
				gEnv->pCryPak->DisableRuntimeFileAccess(false);
			}

#if USE_BLAZE
			//End EA telemetry session here 
			ChangeTelemetryGameplaySession( CrySessionInvalidHandle );
#endif

		}
		break;

	case eLS_Lobby:
		{
			CryLog(" entered lobby state (eLS_Lobby), m_server=%s Lobby: %p", m_server ? "true" : "false", this);

			// Re-cache the Paks
			PrecachePaks(GetCurrentLevelName());

			CRY_ASSERT(prevState != eLS_GameEnded);

			ResetLevelOverride();

			if (m_bHasReceivedVoteOptions == false)
			{
				VOTING_DBG_LOG("[tlh] set m_localVoteStatus [2] to eLVS_awaitingCandidates");
				SetLocalVoteStatus(eLVS_awaitingCandidates);
				m_votingFlashInfo.Reset();
				m_votingCandidatesFlashInfo.Reset();
			}

			m_lobbyCountdown.SetSignal("LobbyCountdown");

			ClearChatMessages();
			m_teamBalancing.OnGameFinished();
			UpdateTeams();

			if(prevState == eLS_WaitingForLobby)
			{
				if(m_server)
				{
					if (m_votingEnabled)
					{
						SvResetVotingForNextElection();
					}

					if (m_timeTillCallToEnsureBestHost < gl_hostMigrationEnsureBestHostOnReturnToLobbyDelayTime)
					{
						m_timeTillCallToEnsureBestHost = gl_hostMigrationEnsureBestHostOnReturnToLobbyDelayTime;
					}

					m_countdownStage = eCDS_Started;
				}
				else
				{
					m_startTimer -= (gEnv->pTimer->GetFrameStartTime(ITimer::ETIMER_UI).GetSeconds() - m_timeLobbyCountdownTimerReceived + gEnv->pTimer->GetRealFrameTime());
					SendPacket(eGUPD_LobbyEndGameResponse);
				}
			}

			if(!m_server)
			{
				m_taskQueue.AddTask(CLobbyTaskQueue::eST_Query, true);
			}
			else
			{
				m_initialStartTimerCountdown = (prevState != eLS_WaitingForLobby);
				m_startTimerLength = m_initialStartTimerCountdown ? gl_initialTime : g_pGameCVars->gl_time;
				m_startTimer = (g_pGameCVars->gl_skip == 0) ? m_startTimerLength : 0.f;
				SendPacket(eGUPD_LobbyStartCountdownTimer);
			}

			m_sessionUserDataDirty = true;
			m_nameList.m_dirty = true;

			if (prevState == eLS_Initializing)
			{
				m_hasReceivedSessionQueryCallback = false;
				m_hasReceivedStartCountdownPacket = false;
				m_hasReceivedPlaylistSync = false;
				m_gameHadStartedWhenPlaylistRotationSynced = false;

				CFlashFrontEnd *menu = g_pGame->GetFlashMenu();
				if(menu)
				{
					if (menu->IsScreenInStack("game_lobby") == false)
					{
						menu->Execute(CFlashFrontEnd::eFECMD_goto, "game_lobby");
					}
				}

				if(m_server)
				{
					m_votingEnabled = false;
					CRY_ASSERT_MESSAGE((!g_pGameCVars->gl_enablePlaylistVoting || g_pGameCVars->gl_experimentalPlaylistRotationAdvance), "The gl_enablePlaylistVoting cvar currently requires gl_experimentalPlaylistRotationAdvance to also be set");

					if (g_pGameCVars->gl_experimentalPlaylistRotationAdvance)
					{
						SvInitialiseRotationAdvanceAtFirstLevel();  // (will set data->Get()->m_votingEnabled as required)
					}

					if (m_votingEnabled)
					{
						SvResetVotingForNextElection();
					}

					CryLog("CGameLobby::EnterState() eLS_Lobby: calling CheckDLCRequirements() [4]");
					// 1. when host starts a new playlist which has unloaded DLC on the first vote
					const bool  leftSessionDueToDLCRequirementsFail = !CheckDLCRequirements();
					if (leftSessionDueToDLCRequirementsFail)
					{
						break;  // (early break from eLS_Lobby case)
					}
				}
			}

			if(prevState == eLS_WaitingForLobby)
			{
				if(m_server)
				{
					if (!m_votingEnabled)
					{
						UpdateLevelRotation();
						m_taskQueue.AddTask(CLobbyTaskQueue::eST_Update, true);
					}
				}
			}

			// Un-mute everyone
			MutePlayersOnTeam(0, false);
			MutePlayersOnTeam(1, false);
			MutePlayersOnTeam(2, false);

			// Refresh squad user data incase progression information has updated
			if (CSquadManager *pSquadManager = g_pGame->GetSquadManager())
			{
				pSquadManager->LocalUserDataUpdated();
			}

			m_taskQueue.AddTask(CLobbyTaskQueue::eST_SetLocalUserData, true);

#ifndef _RELEASE
			m_timeTillAutoLeaveLobby = gl_debugLobbyRejoinTimer;
			float randomElement = ((float) (g_pGame->GetRandomNumber() & 0xffff)) / ((float) 0xffff);
			m_timeTillAutoLeaveLobby += (gl_debugLobbyRejoinRandomTimer * randomElement);

			m_migrationStarted = false;
#endif

#if defined(DEDICATED_SERVER)
			CDownloadMgr *pMgr=g_pGame->GetDownloadMgr();
			if (pMgr)
			{
				pMgr->OnReturnToLobby();
			}
#endif
			// Got here by a map command
			if (m_hasReceivedMapCommand)
			{
				CryLog("  entered lobby state - has received map command, starting session");
				SetState(eLS_JoinSession);
			}
			else if (!m_pendingLevelName.empty())
			{
				CryLog("  entered lobby state - already have pending level name");
				SetCurrentLevelName(m_pendingLevelName.c_str());
				m_pendingLevelName.clear();

				ICVar *pCVar = gEnv->pConsole->GetCVar("sv_gamerules");
				if (pCVar)
				{
					pCVar->Set(m_currentGameRules.c_str());
				}

				CryFixedStringT<128> command;
				command.Format("map %s s nb", GetCurrentLevelName());
				gEnv->pConsole->ExecuteString(command.c_str(), false, true);
			}
		}
		break;

	case eLS_None:
		{
			ILevelRotation *pLevelRotation=g_pGame->GetIGameFramework()->GetILevelSystem()->GetLevelRotation();
			if (pLevelRotation->GetLength() > 0)
			{
				pLevelRotation->Reset();
			}

			CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
			if (pPlaylistManager)
			{
				pPlaylistManager->ClearCurrentPlaylist();
			}

			CSquadManager *pSquadManager = g_pGame->GetSquadManager();
			if (pSquadManager)
			{
				pSquadManager->SetGameType(CSquadManager::eGT_None);
			}

			// Task queue should already be empty but it'll get updated once before we are actually deleted so make
			// sure nothing is going to start!
			m_taskQueue.Reset();

			ClearChatMessages();

			m_nameList.Clear();
			m_sessionFavouriteKeyId = INVALID_SESSION_FAVOURITE_ID;
			m_isMidGameLeaving = false;
			SetMatchmakingGame(false);

			m_currentGameRules = "";
			SetCurrentLevelName("");
			UnloadPrecachedPaks("Enter State None");
			SetPrivateGame(false);

			m_gameLobbyMgr->DeletedSession(this);
		}
		break;

	case eLS_FindGame:
		{
			CRY_ASSERT((prevState == eLS_None) || (prevState == eLS_Leaving) || (prevState == eLS_Initializing));
			CRY_ASSERT(m_currentSession == CrySessionInvalidHandle);

#if GAMELOBBY_USE_COUNTRY_FILTERING 
			if (m_timeSearchStarted.GetValue() == 0LL)
			{
				m_timeSearchStarted = gEnv->pTimer->GetFrameStartTime();
			}
#endif

			FindGameEnter();
		}
		break;

	case eLS_GameEnded:
		{
			if (m_hasReceivedMapCommand)
			{
				// If we're ready to start the next game, don't wait to be told to continue
				SetState(eLS_Lobby);
			}
		}
		break;

	case eLS_Initializing:
		{
			ResetLocalVotingData();
		}
		break;

	case eLS_Leaving:
		{
			const char* pNextFrameCommand = g_pGame->GetIGameFramework()->GetNextFrameCommand();
			if(pNextFrameCommand)
			{
				if(!strcmp(pNextFrameCommand, m_joinCommand))
				{
					CryLog("[lobby] clear join command from CryAction");
					g_pGame->GetIGameFramework()->ClearNextFrameCommand();
				}
			}

			ResetLocalVotingData();
			CancelAllLobbyTasks();
#if USE_BLAZE
			if(m_bSessionStarted)
			{
				SessionEndCleanup(); 
				m_bSessionStarted = false;

				//also end EA telemetry session here if we're still in one
				ChangeTelemetryGameplaySession( CrySessionInvalidHandle );
			}
#else
			if (m_bSessionStarted)
			{
				// Need to end the session before deleting it
				m_taskQueue.AddTask(CLobbyTaskQueue::eST_SessionEnd, false);
			}
#endif
			m_taskQueue.AddTask(CLobbyTaskQueue::eST_Delete, false);
		}
		break;

	case eLS_WaitingForLobby:
		// Nothing to do
		break;

	default:
		CRY_ASSERT_MESSAGE(false, "CGameLobby::EnterState Unknown state");
		break;
	}

	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (pFlashMenu != NULL && pFlashMenu->IsMenuActive(CFlashFrontEnd::eFlM_Menu))
	{
		IFlashPlayer *pFlashPlayer = pFlashMenu->GetFlash();
		UpdateStatusMessage(pFlashPlayer);
	}

	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	if (pSquadManager)
	{
		pSquadManager->OnLobbyStateChange(newState);
	}
}

//---------------------------------------
void CGameLobby::OnGameStarting()
{
	CryLog("[CG] CGameLobby::OnGameStarting() Lobby: %p", this);

	// Sort out voice muting
	CryUserID localUser = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetUserID(g_pGame->GetExclusiveControllerDeviceIndex());
	SCryMatchMakingConnectionUID localUID;
	if (localUser.IsValid() && GetConnectionUIDFromUserID(localUser, localUID))
	{
		int userIndex = m_nameList.Find(localUID);
		if (userIndex != SSessionNames::k_unableToFind)
		{
			const uint8 teamId = m_nameList.m_sessionNames[userIndex].m_teamId;
			CryLog("    we're on team %i Lobby: %p", teamId, this);
			if (teamId)
			{
				const uint8 otherTeamId = (3 - teamId);
				if(m_isTeamGame)
				{
					CryLog("    muting players on teams 0 and %i Lobby: %p", otherTeamId, this);
					// Mute players not on a team or on the other team, un-mute those on our team
					MutePlayersOnTeam(0, true);
					MutePlayersOnTeam(teamId, false);
					MutePlayersOnTeam(otherTeamId, true);
				}
				else
				{
					CryLog("    ummuting all players Lobby: %p", this);
					MutePlayersOnTeam(0, false);
					MutePlayersOnTeam(1, false);
					MutePlayersOnTeam(2, false);
				}
			}
			else
			{
				CryLog("    we're not on a team Lobby: %p", this);
				// Not been given a team, either we're a mid-game joiner or this isn't a team game
				if ((!m_hasValidGameRules) || m_isTeamGame)
				{
					CryLog("        this is either a team game or unknown gamemode, muting all players, will unmute when teams have been assigned Lobby: %p", this);
					// Team game, mute all players and unmute our team once we know what that is!
					MutePlayersOnTeam(0, true);
					MutePlayersOnTeam(1, true);
					MutePlayersOnTeam(2, true);
				}
				else
				{
					CryLog("        this is a non-team game Lobby: %p", this);
				}
			}
		}
		else
		{
			CryLog("    not received the users list yet Lobby: %p", this);
		}
	}
}

//-------------------------------------------------------------------------
void CGameLobby::UpdateLevelRotation()
{
	CRY_ASSERT(m_server);
	ILevelRotation*  pLevelRotation = g_pGame->GetPlaylistManager()->GetLevelRotation();
	const int  len = pLevelRotation->GetLength();
	if (len > 0)
	{
		SetCurrentLevelName(pLevelRotation->GetNextLevel());

		// game modes can have aliases, so we get the correct name here
		IGameRulesSystem *pGameRulesSystem = g_pGame->GetIGameFramework()->GetIGameRulesSystem();
		const char *gameRulesName = pGameRulesSystem ? pGameRulesSystem->GetGameRulesName(pLevelRotation->GetNextGameRules()) : pLevelRotation->GetNextGameRules();

		if (stricmp(m_currentGameRules.c_str(), gameRulesName))
		{
			GameRulesChanged(gameRulesName);
		}
	
		pLevelRotation->AdvanceAndLoopIfNeeded();
	}
}

//-------------------------------------------------------------------------
void CGameLobby::SvInitialiseRotationAdvanceAtFirstLevel()
{
	CryLog("CGameLobby::SvInitialiseRotationAdvanceAtFirstLevel()");

	CRY_ASSERT(m_server);

	if (CPlaylistManager* plMgr=g_pGame->GetPlaylistManager())
	{
		if (plMgr->HavePlaylistSet())
		{
			ILevelRotation*  pRot = plMgr->GetLevelRotation();
			CRY_ASSERT(pRot);

			if( pRot )
			{

			bool offlineVotingAllowed = false;
#ifndef _RELEASE
			offlineVotingAllowed = (g_pGameCVars->gl_enableOfflinePlaylistVoting != 0);
#endif

			m_votingEnabled = (g_pGameCVars->gl_enablePlaylistVoting && (IsPrivateGame()==false || IsPasswordedGame()) && (IsOnlineGame() || offlineVotingAllowed) && (pRot->GetLength() >= g_pGameCVars->gl_minPlaylistSizeToEnableVoting));

			{
				pRot->First();

				CryFixedStringT<128>  consoleCmd;

				ChangeGameRules(pRot->GetNextGameRules());
				ChangeMap(pRot->GetNextLevel());

				// this block is a slightly modified version of pRot->ChangeLevel() - so other "settings" from the rotation level info entry are set, and the "next" index is updated. will also set sv_gamerules, etc. but we don't use those anymore
				{
					if (!m_votingEnabled)
					{
						if (!pRot->Advance())
						{
							pRot->First();
						}
					}
				}
			}

			}
			else
			{
				CryLog( "No Rotation in playlist. weird" );
			}
		}
	}
}

//-------------------------------------------------------------------------
void CGameLobby::SvResetVotingForNextElection()
{
	CryLog("CGameLobby::SvResetVotingForNextElection()");

	CRY_ASSERT(m_server);
	CRY_ASSERT(m_votingEnabled);

	CPlaylistManager*  plMgr = g_pGame->GetPlaylistManager();
	CRY_ASSERT(plMgr);
	CRY_ASSERT(plMgr->HavePlaylistSet());
	ILevelRotation*  pLevelRotation = plMgr->GetLevelRotation();
	CRY_ASSERT(pLevelRotation);

	m_votingClosed = false;
	m_leftVoteChoice.Reset();
	m_rightVoteChoice.Reset();
	m_highestLeadingVotesSoFar = 0;
	m_leftHadHighestLeadingVotes = false;

	SetLocalVoteStatus(eLVS_notVoted);
	VOTING_DBG_LOG("[tlh] set m_localVoteStatus [3] to eLVS_notVoted");
	UpdateVoteChoices();
	
	if( pLevelRotation->NextPairMatch() )
	{
		//never actually open voting
		m_leftVoteChoice.m_numVotes = 1;
		SvCloseVotingAndDecideWinner();
	}
	
	
	UpdateVotingCandidatesFlashInfo();
	UpdateVotingInfoFlashInfo();
	
}

//-------------------------------------------------------------------------
void CGameLobby::SvCloseVotingAndDecideWinner()
{
	CryLog("CGameLobby::SvCloseVotingAndDecideWinner()");

	CRY_ASSERT(m_server);
	CRY_ASSERT(m_votingEnabled);
	CRY_ASSERT(!m_votingClosed);

	m_votingClosed = true;

	if (m_leftVoteChoice.m_numVotes != m_rightVoteChoice.m_numVotes)
	{
		m_leftWinsVotes = (m_leftVoteChoice.m_numVotes > m_rightVoteChoice.m_numVotes);
	}
	else
	{
		CryLog(".. voting is drawn at %d a piece", m_leftVoteChoice.m_numVotes);

		if (m_highestLeadingVotesSoFar > 0)
		{
			CryLog(".... the [%s] choice was the first to get to %d, so setting that as the winner!", (m_leftHadHighestLeadingVotes ? "left" : "right"), m_highestLeadingVotesSoFar);
			m_leftWinsVotes = m_leftHadHighestLeadingVotes;
		}
		else
		{
			m_leftWinsVotes = (cry_frand() >= 0.5f);
			CryLog(".... neither choice was ever winning (there were probably no votes), so picking at random... chose [%s]", (m_leftWinsVotes ? "left" : "right"));
		}
	}

	UpdateRulesAndMapFromVoting();
}

//-------------------------------------------------------------------------
void CGameLobby::AdvanceLevelRotationAccordingToVotingResults()
{
	ILevelRotation*  pLevelRotation = g_pGame->GetPlaylistManager()->GetLevelRotation();
	CRY_ASSERT(pLevelRotation);

	if (m_server)
	{
		CRY_ASSERT(m_votingEnabled);
		// If the voting hasn't closed yet, close it now (possible if the start timer length was changed using the console)
		if (!m_votingClosed)
		{
			SvCloseVotingAndDecideWinner();
		}

		if (!m_leftWinsVotes)
		{
			// if right wins we need to advance the rotation BEFORE updating the rotation and session, so we skip over the losing (left) choice
			pLevelRotation->AdvanceAndLoopIfNeeded();
		}

		UpdateLevelRotation();

		if (m_leftWinsVotes)
		{
			// if left wins we need to advance the rotation AFTER updating the rotation, so we skip over the losing (right) choice next time
			pLevelRotation->AdvanceAndLoopIfNeeded();
		}

		m_taskQueue.AddTask(CLobbyTaskQueue::eST_Update, true);
	}
	else
	{
		// Advance the rotation twice for the client so it moves onto the next pair of levels ready for the next vote.
		// Note that the server does actually Advance twice too (above), but one of those times is buried inside its call to UpdateLevelRotation().
		pLevelRotation->AdvanceAndLoopIfNeeded();
		pLevelRotation->AdvanceAndLoopIfNeeded();
	}

	if( pLevelRotation->IsRandom() && pLevelRotation->GetLength() - pLevelRotation->GetNext() < 2 )
	{
		CryLog( "CGameLobby::AdvanceLevelRotationAccordingToVotingResults doing extra advance and loop as only one level left in rotation" );
		pLevelRotation->AdvanceAndLoopIfNeeded();
	}
}

//-------------------------------------------------------------------------
void CGameLobby::StartGame()
{
	CCCPOINT(GameLobby_StartGame);

	ICVar *pCVar = gEnv->pConsole->GetCVar("sv_gamerules");
	if (pCVar)
	{
		pCVar->Set(m_currentGameRules.c_str());
	}

	CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
	if (pPlaylistManager)
	{
		pPlaylistManager->SetModeOptions();

		pPlaylistManager->IgnoreCVarChanges(true);

		pCVar = gEnv->pConsole->GetCVar("sv_maxplayers");
		if (pCVar)
		{
			uint32 maxPlayers = m_sessionData.m_numPublicSlots + m_sessionData.m_numPrivateSlots;
			pCVar->Set((int) maxPlayers);
		}

		pPlaylistManager->IgnoreCVarChanges(false);
	}

	CryFixedStringT<128> command;
	command.Format("map %s s nb", GetCurrentLevelName());
	gEnv->pConsole->ExecuteString(command.c_str());

	m_hasReceivedMapCommand = false;
}

//-------------------------------------------------------------------------
bool CGameLobby::ShouldCallMapCommand( const char * pLevelName, const char *pGameRules )
{
	const bool bIsInSession = (m_currentSession != CrySessionInvalidHandle);
	const bool bIsServer =
#if !defined(PURE_CLIENT)
		(m_server);
#else
		false;
#endif

	if (bIsInSession)
	{
		if (bIsServer)
		{
			if (m_bSessionStarted && (m_state == eLS_Game))
			{
				return true;
			}
			else
			{
				// We're the host of this session, begin starting the game
				if (m_state == eLS_Lobby)
				{
					SetState(eLS_JoinSession);
				}
			}
		}
		else
		{
			// We're in a session and we're not the host, leave this one and create our own
			LeaveSession(true, false);
			SetMatchmakingGame(false);
			m_taskQueue.AddTask(CLobbyTaskQueue::eST_Create, false);
		}
	}
	else
	{
		if(!m_taskQueue.HasTaskInProgress() || m_taskQueue.GetCurrentTask() != CLobbyTaskQueue::eST_Create)
		{
			m_taskQueue.AddTask(CLobbyTaskQueue::eST_Create, true);

			// Show create session dialog whether we can start the create now or not
			CFlashFrontEnd *menu = g_pGame->GetFlashMenu();
			CMPMenuHub *mpMenuHub = menu ? menu->GetMPMenu() : NULL;
			if (mpMenuHub)
			{
				mpMenuHub->ShowLoadingDialog("CreateSession");
			}

			if (gEnv->IsDedicated())
			{
				UpdatePasswordedGame();
			}
		}
		else
		{
			CryLog("create session is already in progress, not adding a new one");
		}
	}

	m_hasReceivedMapCommand = true;
	ChangeGameRules(pGameRules);
	SetCurrentLevelName(pLevelName);

	return false;
}

//-------------------------------------------------------------------------
void CGameLobby::OnMapCommandIssued()
{
	IGameFramework *pFramework = g_pGame->GetIGameFramework();
	if (pFramework->StartedGameContext() || pFramework->StartingGameContext())
	{
		// Already in a started session, need to end it before the next one loads
		gEnv->pConsole->ExecuteString("unload", false, false);
		SetState(eLS_EndSession);
	}
}

//-------------------------------------------------------------------------
void CGameLobby::OnLobbyChallengeChosen(int targetConnectionChannel)
{
	// Convert channel -> connection UID + game session 
	CrySessionHandle hdl = GetCurrentSessionHandle();
	SCryMatchMakingConnectionUID connectionUID = CryMatchMakingInvalidConnectionUID;
	
	// If targetconnectionChannel IS -1, we send to ALL clients. 
	if(targetConnectionChannel != -1)
	{
		connectionUID = gEnv->pLobby->GetMatchMaking()->GetConnectionUIDFromGameSessionHandleAndChannelID(hdl, targetConnectionChannel); 
	}

	SendPacket(eGUPD_LobbyChallengeChosen, connectionUID);
}

//-------------------------------------------------------------------------
void CGameLobby::OnSquadChallengeChosen(int targetConnectionChannel)
{
	SendSquadChallengePacket(targetConnectionChannel, eGUPD_SquadChallengeChosen, eGUPD_ServerBounceSquadChallengeChosenToTarget);
}

//-------------------------------------------------------------------------
void CGameLobby::OnSquadChallengeProgressGained(int targetConnectionChannel)
{
	SendSquadChallengePacket(targetConnectionChannel, eGUPD_NotifyRemoteSquadChallengeProgressGained, eGUPD_ServerBounceSquadChallengeProgressToTarget);
}

//-------------------------------------------------------------------------
void CGameLobby::SendSquadChallengePacket(int targetConnectionChannel, GameUserPacketDefinitions directType, GameUserPacketDefinitions bounceType)
{
	// Convert channel -> connection UID + game session 
	CRY_ASSERT(targetConnectionChannel != -1); 
	CrySessionHandle hdl = GetCurrentSessionHandle();
	SCryMatchMakingConnectionUID connectionUID = gEnv->pLobby->GetMatchMaking()->GetConnectionUIDFromGameSessionHandleAndChannelID(hdl, targetConnectionChannel); 
	SCryMatchMakingConnectionUID hostConnectionUID = gEnv->pLobby->GetMatchMaking()->GetHostConnectionUID(GetCurrentSessionHandle());

	if (m_server || (hostConnectionUID == connectionUID))
	{
		// Send direct to target
		SendPacket(directType, connectionUID);
	}
	else
	{
		// Send to server to bounce to desired client
		m_serverBounceDestinationUID = connectionUID;
		SendPacket(bounceType);
	}
}

//-------------------------------------------------------------------------
void CGameLobby::SetupSessionData()
{
	if (!stricmp(m_currentGameRules.c_str(), "SinglePlayer"))
	{
		ChangeGameRules("TeamInstantAction");		// Default to TIA
	}

	m_sessionData.m_numData = 0;

	m_userData[eLDI_Gamemode].m_id = LID_MATCHDATA_GAMEMODE;
	m_userData[eLDI_Gamemode].m_type = eCLUDT_Int32;
	m_userData[eLDI_Gamemode].m_int32 = GameLobbyData::ConvertGameRulesToHash(m_currentGameRules.c_str());
	++m_sessionData.m_numData;

	m_userData[eLDI_Version].m_id = LID_MATCHDATA_VERSION;
	m_userData[eLDI_Version].m_type = eCLUDT_Int32;
	m_userData[eLDI_Version].m_int32 = GameLobbyData::GetVersion();
	++m_sessionData.m_numData;

	m_userData[eLDI_Playlist].m_id = LID_MATCHDATA_PLAYLIST;
	m_userData[eLDI_Playlist].m_type = eCLUDT_Int32;
	m_userData[eLDI_Playlist].m_int32 = GameLobbyData::GetPlaylistId();
	++m_sessionData.m_numData;

	m_userData[eLDI_Variant].m_id = LID_MATCHDATA_VARIANT;
	m_userData[eLDI_Variant].m_type = eCLUDT_Int32;
	m_userData[eLDI_Variant].m_int32 = GameLobbyData::GetVariantId();
	++m_sessionData.m_numData;

	m_userData[eLDI_RequiredDLCs].m_id = LID_MATCHDATA_REQUIRED_DLCS;
	m_userData[eLDI_RequiredDLCs].m_type = eCLUDT_Int32;
	m_userData[eLDI_RequiredDLCs].m_int32 = g_pGame->GetDLCManager()->GetRequiredDLCs();
	++m_sessionData.m_numData;

#if USE_CRYLOBBY_GAMESPY || USE_BLAZE_PC
	m_userData[eLDI_Official].m_id = LID_MATCHDATA_OFFICIAL;
	m_userData[eLDI_Official].m_type = eCLUDT_Int32;
	m_userData[eLDI_Official].m_int32 = GameLobbyData::GetOfficialServer();
	++m_sessionData.m_numData;
#endif

#if USE_REGION_FILTER
	m_userData[eLDI_Region].m_id = LID_MATCHDATA_REGION;
	m_userData[eLDI_Region].m_type = eCLUDT_Int32;
	m_userData[eLDI_Region].m_int32 = g_pGameCVars->g_server_region;
	++m_sessionData.m_numData;
#endif

#if USE_CRYLOBBY_GAMESPY
	m_userData[eLDI_FavouriteID].m_id = LID_MATCHDATA_FAVOURITE_ID;
	m_userData[eLDI_FavouriteID].m_type = eCLUDT_Int32;
	m_userData[eLDI_FavouriteID].m_int32 = INVALID_SESSION_FAVOURITE_ID;
	++m_sessionData.m_numData;
#elif GAMELOBBY_USE_COUNTRY_FILTERING
	m_userData[eLDI_Country].m_id = LID_MATCHDATA_COUNTRY;
	m_userData[eLDI_Country].m_type = eCLUDT_Int32;
	m_userData[eLDI_Country].m_int32 = g_pGame->GetUserRegion();
	++m_sessionData.m_numData;
#endif

	m_userData[eLDI_Language].m_id = LID_MATCHDATA_LANGUAGE;
	m_userData[eLDI_Language].m_type = eCLUDT_Int32;
	m_userData[eLDI_Language].m_int32 = GetCurrentLanguageId();
	++m_sessionData.m_numData;

	m_userData[eLDI_Map].m_id = LID_MATCHDATA_MAP;
	m_userData[eLDI_Map].m_type = eCLUDT_Int32;
	m_userData[eLDI_Map].m_int32 = GameLobbyData::ConvertMapToHash(GetCurrentLevelName());
	++m_sessionData.m_numData;

	m_userData[eLDI_Skill].m_id = LID_MATCHDATA_SKILL;
	m_userData[eLDI_Skill].m_type = eCLUDT_Int32;
	m_userData[eLDI_Skill].m_int32 = CPlayerProgression::GetInstance()->GetData(EPP_SkillRank);
	++m_sessionData.m_numData;

	m_userData[eLDI_Active].m_id = LID_MATCHDATA_ACTIVE;
	m_userData[eLDI_Active].m_type = eCLUDT_Int32;
	m_userData[eLDI_Active].m_int32 = 0;
	++m_sessionData.m_numData;

	m_userData[eLDI_SpectatorsAllowed].m_id = LID_MATCHDATA_SPECTATORS_ALLOWED;
	m_userData[eLDI_SpectatorsAllowed].m_type = eCLUDT_Int32;
	m_userData[eLDI_SpectatorsAllowed].m_int32 = g_pGameCVars->g_allowSpectators  == 1 ? SPECTATE_MAX_ALLOWED : 0;
	++m_sessionData.m_numData;

	m_userData[eLDI_NumSpectators].m_id = LID_MATCHDATA_SPECTATORS_CURRENT;
	m_userData[eLDI_NumSpectators].m_type = eCLUDT_Int32;
	m_userData[eLDI_NumSpectators].m_int32 = m_teamBalancing.GetNumSpectators();
	++m_sessionData.m_numData;

	m_sessionData.m_data = m_userData;

	ICVar* pMaxPlayers = gEnv->pConsole->GetCVar("sv_maxplayers");

	if(!m_privateGame)
	{
		m_sessionData.m_numPublicSlots = pMaxPlayers ? pMaxPlayers->GetIVal() : MAX_PLAYER_LIMIT;
		m_sessionData.m_numPrivateSlots = 0;
	}
	else
	{
		m_sessionData.m_numPublicSlots = 0; 
		m_sessionData.m_numPrivateSlots = pMaxPlayers ? pMaxPlayers->GetIVal() : MAX_PLAYER_LIMIT;
	}
	
	memset( m_sessionData.m_name, 0, MAX_SESSION_NAME_LENGTH );
	ICVar* pServerNameCVar = gEnv->pConsole->GetCVar("sv_servername");
	if (pServerNameCVar)
	{
		if (pServerNameCVar->GetFlags() & VF_MODIFIED)
		{
			cry_strncpy(m_sessionData.m_name, pServerNameCVar->GetString(), MAX_SESSION_NAME_LENGTH);
		}
		else
		{
			IPlatformOS::TUserName userName;

			IPlayerProfileManager *pProfileManager = g_pGame->GetIGameFramework()->GetIPlayerProfileManager();
			if (pProfileManager)
			{
				const uint32 userIndex = pProfileManager->GetExclusiveControllerDeviceIndex();

				IPlatformOS *pPlatformOS = GetISystem()->GetPlatformOS();
				if (!pPlatformOS->UserGetOnlineName(userIndex, userName))
				{
					pPlatformOS->UserGetName(userIndex, userName);
				}
			}

			cry_strncpy(m_sessionData.m_name, userName.c_str(), MAX_SESSION_NAME_LENGTH);
		}
	}
	else
	{
		cry_strncpy(m_sessionData.m_name, "default servername", MAX_SESSION_NAME_LENGTH);
	}

	m_sessionData.m_ranked = false;
}

//-------------------------------------------------------------------------
ECryLobbyError CGameLobby::DoCreateSession(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId)
{
	ECryLobbyError result = eCLE_ServiceNotSupported;
#if !defined(PURE_CLIENT)
	CryLog("CGameLobby::DoCreateSession() pLobby=%p", this);
	CRY_ASSERT(m_taskQueue.GetCurrentTask() == CLobbyTaskQueue::eST_Create);

	uint32 users = g_pGame->GetExclusiveControllerDeviceIndex();

	SetupSessionData();

	
	m_nameList.Clear();
	m_sessionFavouriteKeyId = INVALID_SESSION_FAVOURITE_ID;

	SetState(eLS_Initializing);
	result = pMatchMaking->SessionCreate(&users, 1, GetSessionCreateFlags(), &m_sessionData, &taskId, CGameLobby::MatchmakingSessionCreateCallback, this);
	CryLog("CGameLobby::CreateSession() error=%i, Lobby: %p", result, this);

	// If the error is too many tasks, we'll try again next frame so don't need to clear the dialog
	if ((result != eCLE_Success) && (result != eCLE_TooManyTasks))
	{
		if (!m_bMatchmakingSession)
		{
			CFlashFrontEnd *menu = g_pGame->GetFlashMenu();
			CMPMenuHub *mpMenuHub = menu ? menu->GetMPMenu() : NULL;
			if (mpMenuHub)
			{
				mpMenuHub->HideLoadingDialog("CreateSession");
			}
		}
	}
#endif
	return result;
}

//-------------------------------------------------------------------------
ECryLobbyError CGameLobby::DoMigrateSession(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId)
{
	CryLog("CGameLobby::DoMigrateSession() pLobby=%p", this);
	CRY_ASSERT(m_taskQueue.GetCurrentTask() == CLobbyTaskQueue::eST_Migrate);

	uint32 users = g_pGame->GetExclusiveControllerDeviceIndex();

	ECryLobbyError result = eCLE_ServiceNotSupported;

	result = pMatchMaking->SessionMigrate(m_currentSession, &users, 1, GetSessionCreateFlags(), &m_sessionData, &taskId, CGameLobby::MatchmakingSessionMigrateCallback, this);

	return result;
}

//-------------------------------------------------------------------------
uint32 CGameLobby::GetSessionCreateFlags() const
{
	uint32 flags = CRYSESSION_CREATE_FLAG_NUB | CRYSESSION_CREATE_FLAG_CAN_SEND_SERVER_PING;

	if (!gEnv->IsDedicated())
	{
		flags |= CRYSESSION_CREATE_FLAG_MIGRATABLE;
	}

	if (!m_privateGame)
	{
		flags |= CRYSESSION_CREATE_FLAG_SEARCHABLE;
	}

	return flags;
}

//-------------------------------------------------------------------------
void CGameLobby::SetPrivateGame( bool enable )
{
	CryLog("CGameLobby::SetPrivateGame(enable=%s)", (enable?"true":"false"));
	if (m_privateGame != enable)
	{
		m_privateGame = enable;
		m_gameLobbyMgr->SetRankedGame(IsRankedGame());
	}
}

//-------------------------------------------------------------------------
CryUserID CGameLobby::GetHostUserId()
{
	CryUserID result = CryUserInvalidID;

	ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
	if (pLobby)
	{
		ICryMatchMaking *pMatchmaking = pLobby->GetMatchMaking();
		if (pMatchmaking)
		{
			SCryMatchMakingConnectionUID hostUID = pMatchmaking->GetHostConnectionUID(m_currentSession);
			GetUserIDFromConnectionUID(hostUID, result);
		}
	}

	return result;
}

//-------------------------------------------------------------------------
const char* CGameLobby::GetCurrentGameModeName(const char* unknownStr/*="Unknown"*/)
{
	if (!m_currentGameRules.empty())
	{
		return m_currentGameRules.c_str();
	}
	return unknownStr;
}

//-------------------------------------------------------------------------
void CGameLobby::CancelLobbyTask(CLobbyTaskQueue::ESessionTask taskType)
{
	CryLog("CancelLobbyTask %d", taskType);

	// If this is the task that's running, might need to cancel the matchmaking task
	if (m_taskQueue.GetCurrentTask() == taskType)
	{
		CRY_ASSERT_MESSAGE(taskType != CLobbyTaskQueue::eST_Create && taskType != CLobbyTaskQueue::eST_Join && taskType != CLobbyTaskQueue::eST_Delete, "Trying to cancel a lobby task that shouldn't be canceled");

		CryLobbyTaskID networkTaskId = m_currentTaskId;
		CryLog("currentTaskId %d", m_currentTaskId);
		if (networkTaskId != CryLobbyInvalidTaskID)
		{
			ICryLobby *lobby = gEnv->pNetwork->GetLobby();
			if (lobby != NULL && lobby->GetLobbyService())
			{
				CryLog("CGameLobby::CancelLobbyTask taskType=%u, networkTaskId=%u Lobby: %p", taskType, networkTaskId, this);

				lobby->GetLobbyService()->GetMatchMaking()->CancelTask(networkTaskId);
				m_currentTaskId = CryLobbyInvalidTaskID;
			}
		}
	}

	// Now remove the task from our queue
	m_taskQueue.CancelTask(taskType);
}

//-------------------------------------------------------------------------
void CGameLobby::CancelAllLobbyTasks()
{
	CryLog("CGameLobby::CancelAllLobbyTasks Lobby: %p", this);

	if (m_taskQueue.HasTaskInProgress())
	{
		CancelLobbyTask(m_taskQueue.GetCurrentTask());
	}

	m_taskQueue.Reset();
}

//-------------------------------------------------------------------------
void CGameLobby::SetCurrentSession(CrySessionHandle h)
{
	CrySessionHandle oldSession=m_currentSession;

	m_currentSession = h;

	if (h == CrySessionInvalidHandle)  // there's no point in holding on to an invalid id if the handle is being made invalid... (in fact not doing this was causing bugs such as a new squad member being dragged into a game that the leader was no longer in when re-joining the squad)
	{
		SetCurrentId(CrySessionInvalidID, false, false);
	}
	else
	{
		if (!m_server)
		{
			m_countdownStage = eCDS_WaitingForPlayers;
			SendPacket(eGUPD_ReservationClientIdentify);	//Always identify (otherwise need to know if we have a reservation)
		}

#if USE_BLAZE
		if (gEnv->pLobby->GetLobbyServiceType() == eCLS_Online)
		{
			ICrysis3MatchMaking *pC3MatchMaking = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby()->GetCrysis3MatchMaking();
			m_connectedToDedicatedServer = (pC3MatchMaking->GetGameTopologyType(h) == ICrysis3MatchMaking::eNHT_DedicatedServer);
		}
#endif
	}

	if (h != oldSession)
	{
		EventSessionChanged(oldSession, h);
	}
}

//-------------------------------------------------------------------------
void CGameLobby::SetLocalUserData(uint8 * localUserData)
{
	CPlayerProgression* pPlayerProgression = CPlayerProgression::GetInstance();
	localUserData[eLUD_Rank] = pPlayerProgression->GetData(EPP_DisplayRank);
	
	localUserData[eLUD_LoadedDLCs] = (uint8)g_pGame->GetDLCManager()->GetLoadedDLCs();
	localUserData[eLUD_Spectator] = g_pGameCVars->g_spectatorOnly;

	//Dogtags
	CDogTagProgression* pDogTagProgression = CDogTagProgression::GetInstance();
	uint8 special = pDogTagProgression->GetCurrentDogTagSpecial();
	uint8 style = pDogTagProgression->GetCurrentDogTagSkinStyle();
	CRY_ASSERT(special < 16);
	CRY_ASSERT(style < 16);
	localUserData[eLUD_DogtagStyle] = style | (special << 4);
	localUserData[eLUD_DogtagId] = pDogTagProgression->GetCurrentDogTagSkinId();

	// Reincarnation is first 4 bits, leave voting bits alone.
	uint8 reincarnationAndVote = localUserData[eLUD_ReincarnationsAndVoteChoice];
	uint8 numReincarnations = (uint8)pPlayerProgression->GetData(EPP_Reincarnate);
	CRY_ASSERT( (numReincarnations & 0xF0)==0 );

	reincarnationAndVote = (reincarnationAndVote & 0xF);
	reincarnationAndVote |= ((numReincarnations << 4) & 0xF0);

	localUserData[eLUD_ReincarnationsAndVoteChoice] = reincarnationAndVote;


	// ClanTag
	CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions();
	if (pProfileOptions)
	{
		CryFixedStringT<32> option("MP/OperativeStatus/ClanTag");
		if(pProfileOptions->IsOption(option.c_str()))
		{
			CryFixedStringT<CLAN_TAG_LENGTH> clanTag(pProfileOptions->GetOptionValue(option.c_str()).c_str() ); // 4 chars + terminator
			char *str = clanTag.begin();
			int length = clanTag.length();

			for(int i = 0, idx = eLUD_ClanTag1; i < length; i++, idx++)
			{
				localUserData[idx] = str[i];
			}
		}
	}

	int skillRank = CPlayerProgression::GetInstance()->GetData(EPP_SkillRank);
	skillRank = CLAMP(skillRank, 0, 0xFFFF);		// Should be impossible to get outside this range, but just to be sure ...
	localUserData[eLUD_SkillRank1] = (skillRank & 0xFF);
	localUserData[eLUD_SkillRank2] = ((skillRank & 0xFF00) >> 8);

	// Get average over last 5 games
	int lastFiveMatchesXPAvg = static_cast<int>(CPersistantStats::GetInstance()->GetAverageDeltaPreviousGameXp(CRYSIS3_NUM_HISTORY_ENTRIES));
	lastFiveMatchesXPAvg = CLAMP(lastFiveMatchesXPAvg, 0, 0xFFFF);
	localUserData[eLUD_LastFiveMatchesXPAvg1] = (lastFiveMatchesXPAvg & 0xFF);
	localUserData[eLUD_LastFiveMatchesXPAvg2] = ((lastFiveMatchesXPAvg & 0xFF00) >> 8);
}

//-------------------------------------------------------------------------
ECryLobbyError CGameLobby::DoUpdateLocalUserData(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId)
{
	CryLog("CGameLobby::DoUpdateLocalUserData() pLobby=%p", this);
	CRY_ASSERT(m_taskQueue.GetCurrentTask() == CLobbyTaskQueue::eST_SetLocalUserData);

	uint8 localUserData[CRYLOBBY_USER_DATA_SIZE_IN_BYTES] = {0};

	SetLocalUserData(localUserData);

	// Voting is the last 4 bits, leave reincarnation bits alone.
	uint8 reincarnationAndVote = localUserData[eLUD_ReincarnationsAndVoteChoice];
	uint8 voteChoice = (uint8)m_networkedVoteStatus;
	CRY_ASSERT( (voteChoice & 0xF0)==0 );

	reincarnationAndVote = (reincarnationAndVote & 0xF0);
	reincarnationAndVote |= (voteChoice & 0xF);

	localUserData[eLUD_ReincarnationsAndVoteChoice] = reincarnationAndVote;

	uint32 squadLeaderUID = 0;
	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	CryUserID pSquadLeaderId = pSquadManager->GetSquadLeader();
	if (pSquadManager->HaveSquadMates() && pSquadLeaderId.IsValid())
	{
		SCryMatchMakingConnectionUID conId;
		if (GetConnectionUIDFromUserID(pSquadLeaderId, conId))
		{
			squadLeaderUID = conId.m_uid;
			m_squadDirty = false;
		}
	}
	else
	{
		m_squadDirty = false;
	}
	localUserData[eLUD_SquadId1] = (squadLeaderUID & 0xFF);
	localUserData[eLUD_SquadId2] = ((squadLeaderUID & 0xFF00) >> 8);

	ICryMatchMaking *pMatchmaking = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetMatchMaking();
	uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
	ECryLobbyError result = pMatchmaking->SessionSetLocalUserData(m_currentSession, &taskId, userIndex, localUserData, sizeof(localUserData), MatchmakingLocalUserDataCallback, this);

	return result;
}

//-------------------------------------------------------------------------
void CGameLobby::SetCurrentId(CrySessionID id, bool isCreator, bool isMigratedSession)
{
	CryLog("[tlh] CGameLobby::SetCurrentId(CrySessionID id = %p)", id.get());

	m_currentSessionId = id;
	m_bMigratedSession = isMigratedSession;
}

//-------------------------------------------------------------------------
bool CGameLobby::IsCurrentSessionId(CrySessionID id)
{
	bool retval = false;
	if( m_currentSessionId != CrySessionInvalidID )
	{
		retval = ( *m_currentSessionId.get() == *id.get() );
	}
	return retval;
}

//-------------------------------------------------------------------------
// Connect to a server
bool CGameLobby::JoinServer(CrySessionID sessionId, const char *sessionName, bool bRetryIfPassworded, bool invited /*=false*/ )
{
	CryLog("CGameLobby::JoinServer(CrySessionID sessionId = %p, sessionName = %s)", sessionId.get(), sessionName);

	if (!sessionId)
	{
		CryLog("  NULL sessionId requested");
		return false;	
	}
	
	if (GameNetworkUtils::CompareCrySessionId(m_currentSessionId, sessionId))
	{
		CryLog("  already in requested session");
		return false;	
	}

	if (GameNetworkUtils::CompareCrySessionId(m_pendingConnectSessionId, sessionId))
	{
		CryLog("  already joining requested session");
		return false;
	}

	m_bRetryIfPassworded = bRetryIfPassworded;
	m_invited = invited;

	if (m_currentSession != CrySessionInvalidHandle)
	{
		LeaveSession(false, false);
	}

	m_pendingConnectSessionId = sessionId;
	m_pendingConnectSessionName = sessionName ? sessionName : " ";

	// Show joining dialog regardless of whether we can join immediately
//	if (!m_bMatchmakingSession)
	{
		CFlashFrontEnd *menu = g_pGame->GetFlashMenu();
		CMPMenuHub *mpMenuHub = menu ? menu->GetMPMenu() : NULL;
		if (mpMenuHub)
		{
			CryLog("JoinServer %s", m_pendingConnectSessionName.c_str());
			mpMenuHub->ShowLoadingDialog("JoinSession");
		}
	}

	CancelLobbyTask(CLobbyTaskQueue::eST_MatchMake);
	SetMatchmakingGame(false);

	m_taskQueue.AddTask(CLobbyTaskQueue::eST_Join, false);

#if !defined(_RELEASE)
	if (gl_debugForceLobbyMigrations)
	{
		gEnv->pConsole->GetCVar("net_hostHintingActiveConnectionsOverride")->Set(2);
		CryLog("  setting net_hostHintingActiveConnectionsOverride to 2");
	}
#endif

	return true;
}

//-------------------------------------------------------------------------
ECryLobbyError CGameLobby::DoJoinServer(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId)
{
	CryLog("CGameLobby::DoJoinServer() pLobby=%p", this);
	CRY_ASSERT(m_taskQueue.GetCurrentTask() == CLobbyTaskQueue::eST_Join);

	ECryLobbyError joinResult = eCLE_ServiceNotSupported;

	// Request a server join on the lobby system.
	CCCPOINT (GameLobby_JoinServer);

	uint32 user = g_pGame->GetExclusiveControllerDeviceIndex();

	SetState(eLS_Initializing);

	m_server = false;
	m_connectedToDedicatedServer = false;
	CryLog("JoinServer - clear the name list Lobby: %p", this);
	m_nameList.Clear();

	int flags = CRYSESSION_CREATE_FLAG_SEARCHABLE | CRYSESSION_CREATE_FLAG_NUB;

	if( m_invited )
	{
		flags |= CRYSESSION_CREATE_FLAG_JOIN_BY_INVITE;
	}

	m_bRequestedLeaveQueue = false;
	joinResult = pMatchMaking->SessionJoin( &user, 1, flags, m_pendingConnectSessionId, &taskId, CGameLobby::MatchmakingSessionJoinCallback, this );

	if( (joinResult != eCLE_Success) && (joinResult != eCLE_TooManyTasks) )
	{
		CryLog("CGameLobby::DoJoinServer() failed to join server, error=%i", joinResult);
		JoinServerFailed(joinResult, m_pendingConnectSessionId);
		m_pendingConnectSessionId = CrySessionInvalidID;
		m_pendingConnectSessionName.clear();
	
		// Hide joining dialog
		if (!m_bMatchmakingSession)
		{
			CFlashFrontEnd *menu = g_pGame->GetFlashMenu();
			CMPMenuHub *mpMenuHub = menu ? menu->GetMPMenu() : NULL;
			if (mpMenuHub)
			{
				mpMenuHub->HideLoadingDialog("JoinSession");
			}
		}
	}

	return joinResult;
}

//-------------------------------------------------------------------------
ECryLobbyError CGameLobby::DoUpdateSession(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId)
{
	CryLog("CGameLobby::DoUpdateSession() pLobby=%p", this);
	CRY_ASSERT(m_taskQueue.GetCurrentTask() == CLobbyTaskQueue::eST_Update);

	CRY_ASSERT(m_currentSession != CrySessionInvalidHandle);
	CRY_ASSERT(m_server);

	const EActiveStatus activeStatus = GetActiveStatus(m_state);
	m_lastActiveStatus = activeStatus;
	const int averageSkill = CalculateAverageSkill();
	m_lastUpdatedAverageSkill = averageSkill;

	uint32	numData = 0;

	m_userData[eLDI_Gamemode].m_int32 = GameLobbyData::ConvertGameRulesToHash(m_currentGameRules.c_str());
	++numData;
	m_userData[eLDI_Map].m_int32 = GameLobbyData::ConvertMapToHash(GetCurrentLevelName());
	++numData;
	m_userData[eLDI_Active].m_int32 = (int32)activeStatus;
	++numData;
	m_userData[eLDI_Version].m_int32 = GameLobbyData::GetVersion();
	++numData;
	m_userData[eLDI_RequiredDLCs].m_int32 = g_pGame->GetDLCManager()->GetRequiredDLCs();
	++numData;
	m_userData[eLDI_Playlist].m_int32 = GameLobbyData::GetPlaylistId();
	++numData;
	m_userData[eLDI_Variant].m_int32 = GameLobbyData::GetVariantId();
	++numData;
	m_userData[eLDI_Skill].m_int32 = averageSkill;
	++numData;
	m_userData[eLDI_Language].m_int32 = GetCurrentLanguageId();
	++numData;
#if USE_CRYLOBBY_GAMESPY || USE_BLAZE_PC
	m_userData[eLDI_Official].m_int32 = GameLobbyData::GetOfficialServer();
	++numData;
#endif
#if USE_REGION_FILTER
	m_userData[eLDI_Region].m_int32 = g_pGameCVars->g_server_region;
	++numData;
#endif
#if USE_CRYLOBBY_GAMESPY
	m_userData[eLDI_FavouriteID].m_int32 = INVALID_SESSION_FAVOURITE_ID;
	++numData;
#elif GAMELOBBY_USE_COUNTRY_FILTERING
	m_userData[eLDI_Country].m_int32 = g_pGame->GetUserRegion();
	++numData;
#endif
	int numSpectatorsAllowed = g_pGameCVars->g_allowSpectators == 1 ? SPECTATE_MAX_ALLOWED : 0;
	m_userData[eLDI_SpectatorsAllowed].m_int32 = numSpectatorsAllowed;
	++numData;
	m_userData[eLDI_NumSpectators].m_int32 = m_teamBalancing.GetNumSpectators();
	++numData;

	int maxPlayers = m_sessionData.m_numPublicSlots + m_sessionData.m_numPrivateSlots;
	m_teamBalancing.SetLobbyPlayerCounts(maxPlayers, numSpectatorsAllowed);

	ECryLobbyError result = pMatchMaking->SessionUpdate(m_currentSession, &m_userData[0], numData, &taskId, CGameLobby::MatchmakingSessionUpdateCallback, this);
	return result;
}

//-------------------------------------------------------------------------
// Delete the current session.
ECryLobbyError CGameLobby::DoDeleteSession(ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId)
{
	CryLog("CGameLobby::DoDeleteSession() pLobby=%p", this);
	CRY_ASSERT(m_taskQueue.GetCurrentTask() == CLobbyTaskQueue::eST_Delete);

	ECryLobbyError result = eCLE_ServiceNotSupported;

	// Request a server delete in the lobby system.
	result = pMatchMaking->SessionDelete(m_currentSession, &taskId, CGameLobby::MatchmakingSessionDeleteCallback, this);

	if ((result != eCLE_Success) && (result != eCLE_TooManyTasks))
	{
		FinishDelete(result);
	}

	return result;
}

//-------------------------------------------------------------------------
// Migrate callback.
void CGameLobby::MatchmakingSessionMigrateCallback(CryLobbyTaskID taskID, ECryLobbyError error, CrySessionHandle h, void* arg)
{
	ENSURE_ON_MAIN_THREAD;

	CGameLobby *pLobby = static_cast<CGameLobby *>(arg);
	if (pLobby)
	{
		if (pLobby->NetworkCallbackReceived(taskID, error))
		{
			CRY_ASSERT(pLobby->m_currentSession == h);

			pLobby->m_server = true;
			pLobby->m_connectedToDedicatedServer = false;
			pLobby->GameRulesChanged(pLobby->m_currentGameRules.c_str());
		}
	}
}

//-------------------------------------------------------------------------
// Create callback.
// Starts the server game.
void CGameLobby::MatchmakingSessionCreateCallback(CryLobbyTaskID taskID, ECryLobbyError error, CrySessionHandle h, void* arg)
{
	ENSURE_ON_MAIN_THREAD;

	CGameLobby *pLobby = static_cast<CGameLobby *>(arg);
	CFlashFrontEnd *menu = g_pGame->GetFlashMenu();
	CMPMenuHub *mpMenuHub = menu ? menu->GetMPMenu() : NULL;

	CryLog("CGameLobby::MatchmakingSessionCreateCallback() result=%i Lobby: %p", error, pLobby);
	if (pLobby->NetworkCallbackReceived(taskID, error))
	{
		ICryMatchMaking *pMatchmaking = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetMatchMaking();
		CryLog("  calling SetCurrentSession() h=%u Lobby: %p", h, pLobby);
		
		pLobby->m_server = true;
		pLobby->m_connectedToDedicatedServer = false;
		pLobby->m_findGameNumRetries = 0;
		
		pLobby->SetCurrentSession(h);
		pLobby->SetCurrentId(pMatchmaking->SessionGetCrySessionIDFromCrySessionHandle(h), true, false);

		if(!pLobby->m_bCancelling)
		{
			pLobby->m_taskQueue.AddTask(CLobbyTaskQueue::eST_SessionSetLocalFlags, false);
			pLobby->m_bNeedToSetAsElegibleForHostMigration = false;

			CSquadManager *pSquadManager = g_pGame->GetSquadManager();
			if (pSquadManager)
			{
				pSquadManager->SetGameType(pLobby->m_privateGame ? CSquadManager::eGT_Private : CSquadManager::eGT_Public);
			}

			{
				CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
				uint32 playListSeed = (uint32)(gEnv->pTimer->GetFrameStartTime(ITimer::ETIMER_UI).GetValue());
				playListSeed &= 0x7FFFFFFF;	// Make sure this doesn't become negative when converted to int32
				if (pPlaylistManager)
				{
					ILevelRotation* pLevelRotation = pPlaylistManager->GetLevelRotation();
					if (pLevelRotation != NULL)
					{
						pLevelRotation->Initialise(playListSeed);
					}
				}
				pLobby->m_playListSeed = playListSeed;

				pLobby->SetState(eLS_Lobby);
				pLobby->GameRulesChanged(pLobby->m_currentGameRules.c_str());

				if (pPlaylistManager)
				{
					if (pPlaylistManager->GetActiveVariantIndex() == -1)
					{
						// Set default variant
						int defaultVariant = pPlaylistManager->GetDefaultVariant();
						if (defaultVariant != -1)
						{
							pPlaylistManager->ChooseVariant(defaultVariant);
						}
					}

					pPlaylistManager->SetModeOptions();
				}

#if USE_BLAZE_PC
				if (gEnv->pLobby->GetLobbyServiceType() == eCLS_Online)
				{
					pLobby->m_taskQueue.AddTask(CLobbyTaskQueue::eST_SessionSetDetailedInfo, true);
				}
#endif
			}

			if (mpMenuHub && !pLobby->m_bMatchmakingSession)
			{
				mpMenuHub->HideLoadingDialog("CreateSession");
			}

			if(menu != NULL && menu->IsScreenInStack("game_lobby")==false)
			{
				menu->Execute(CFlashFrontEnd::eFECMD_goto, "game_lobby");
			}

			pLobby->InformSquadManagerOfSessionId();
			pLobby->RefreshCustomiseEquipment();

#if USE_BLAZE
			if (gEnv->pLobby->GetLobbyServiceType() == eCLS_Online)
			{
				pLobby->m_taskQueue.AddTask(CLobbyTaskQueue::eST_UpdateGameAttributes, false);
#if USE_BLAZE_PC
				pLobby->m_taskQueue.AddTask(CLobbyTaskQueue::eST_UpdateGameModes, false);
#endif
			}
#endif

			int numSpectatorsAllowed = pLobby->m_userData[eLDI_SpectatorsAllowed].m_int32;
			int maxPlayers = pLobby->m_sessionData.m_numPublicSlots + pLobby->m_sessionData.m_numPrivateSlots;
			pLobby->m_teamBalancing.SetLobbyPlayerCounts(maxPlayers, numSpectatorsAllowed);
		}
	}
	else
	{
		if (gEnv->IsDedicated())
		{
			if (error == eCLE_UserNotSignedIn)
			{
				CryFatalError("User not signed in - please check dedicated.cfg credentials, and sv_bind in system.cfg is correct (if needed)");
			}
			else
			{
				CryLogAlways("Failed to create a game, quitting");
				gEnv->pSystem->Quit();
			}
		}
		else if (error != eCLE_TimeOut)
		{
			if (mpMenuHub && !pLobby->m_bMatchmakingSession)
			{
				mpMenuHub->HideLoadingDialog("CreateSession");
			}
		}
	}
}

//-------------------------------------------------------------------------
// Do the actual game-connect on successful find.
// arg is CGameLobby*
void CGameLobby::MatchmakingSessionJoinCallback(CryLobbyTaskID taskID, ECryLobbyError error, CrySessionHandle h, uint32 ip, uint16 port, void* arg)
{
	ENSURE_ON_MAIN_THREAD;

	CGameLobby *pLobby = static_cast<CGameLobby *>(arg);

	CryLog("CGameLobby::MatchmakingSessionJoinCallback() result=%i Lobby: %p", error, pLobby);
	if (pLobby->NetworkCallbackReceived(taskID, error))
	{
		CryLog("CGameLobby::MatchmakingSessionJoinCallback");
		CryLog("  calling SetCurrentSession() h=%u Lobby: %p", h, pLobby);

		ICryMatchMaking *pMatchmaking = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetMatchMaking();
		
		// set session info
		pLobby->SetCurrentSession(h);
		pLobby->SetCurrentId(pMatchmaking->SessionGetCrySessionIDFromCrySessionHandle(h), false, false);

		pLobby->m_bSpectatorsAllowed = false;
		pLobby->m_bShowSpectators = false;
		pLobby->m_bReceivedGameVariant = false;

		if(!pLobby->m_bCancelling)
		{
			// need the name for loading screen
			pLobby->m_currentSessionName = pLobby->m_pendingConnectSessionName;

			// Clear pending join info
			pLobby->m_pendingConnectSessionId = CrySessionInvalidID;
			pLobby->m_pendingConnectSessionName.clear();

			pLobby->m_bNeedToSetAsElegibleForHostMigration = true;

			pLobby->SetState(eLS_Lobby);

			cry_sprintf(pLobby->m_joinCommand, sizeof(pLobby->m_joinCommand), "connect <session>%08X,%d.%d.%d.%d:%d", h, ((uint8*)&ip)[0], ((uint8*)&ip)[1], ((uint8*)&ip)[2], ((uint8*)&ip)[3], port);

			pLobby->InformSquadManagerOfSessionId();
			
#if USE_BLAZE_PC
			pLobby->CancelDetailedServerInfoRequest();	// don't want this anymore
#endif
		}

		pLobby->m_findGameNumRetries = 0;
	}
	else if (error != eCLE_TimeOut)
	{
		bool bJoinFailed = true;
		if (error == eCLE_PasswordIncorrect)
		{
			TFlashFrontEndPtr pFlashFrontEnd = g_pGame->GetFlashFrontEnd();
			if (pFlashFrontEnd)
			{
				CMPMenuHub *pMenuHub = pFlashFrontEnd->GetMPMenu();
				if (pMenuHub)
				{
					pMenuHub->ServerRequiresPassword(pLobby->m_pendingConnectSessionId);
				}
			}

			if (pLobby->m_bRetryIfPassworded)
			{
				bJoinFailed = false;

				CFlashFrontEnd *menu = g_pGame->GetFlashMenu();
				CMPMenuHub *mpMenuHub = menu ? menu->GetMPMenu() : NULL;
				if (mpMenuHub)
				{
					mpMenuHub->HideLoadingDialog("JoinSession");
				}

				g_pGame->GetWarnings()->AddInputFieldWarning("ServerListPassword", pLobby, 24, NULL, NULL, true);
			}
		}

		if (bJoinFailed)
		{
			pLobby->JoinServerFailed(error, pLobby->m_pendingConnectSessionId);
		}
	}
	pLobby->m_bRetryIfPassworded = false;
}

//-------------------------------------------------------------------------
void CGameLobby::JoinServerFailed(ECryLobbyError error, CrySessionID serverSessionId)
{
	CryLog("GameLobby session join error %d", (int)error);

	// don't add full servers to the bad list, they won't be returned
	// if still full the next time we search, it was likely that we just tried to
	// join at the same time as someone else into the remaining slot,
	// if its empty next time, then we might still have a chance
	// of joining
	if(error != eCLE_SessionFull)
	{
		if(serverSessionId != CrySessionInvalidID)
		{
			if((int)m_badServers.size() > m_badServersHead)
			{
				m_badServers[m_badServersHead] = serverSessionId;
			}
			else
			{
				m_badServers.push_back(serverSessionId);
			}
			m_badServersHead = (m_badServersHead + 1) % k_maxBadServers;
		}
	}

	ICVar *pCVar = gEnv->pConsole->GetCVar("sv_password");
	if (pCVar != NULL && ((pCVar->GetFlags() & VF_WASINCONFIG) == 0))
	{
		pCVar->Set("");
	}

	CWarningsManager *pWarningsManager = g_pGame->GetWarnings();
	const THUDWarningId warningId = pWarningsManager->GetWarningId("SessionQueue");
	if (pWarningsManager->IsWarningActive(warningId))
	{
		pWarningsManager->RemoveWarning(warningId);
	}

	if (!m_bCancelling)
	{
		CSquadManager *pSquadManager = g_pGame->GetSquadManager();
		bool isSquadMember = pSquadManager != NULL && pSquadManager->InSquad() && !pSquadManager->InCharge() && !pSquadManager->IsLeavingSquad();

		if(isSquadMember)
		{
			CryLog("Failed to join GAME session our squad is in and we're a squad member, leaving squad...");
			pSquadManager->RequestLeaveSquad();
			if ((error != eCLE_SessionFull) || !m_bRequestedLeaveQueue)
			{
				ShowErrorDialog(error, NULL, NULL, this);	//auto removes Join Session Dialog
			}
			LeaveSession(false, false);
		}
		else
		{
			if( ! m_bMatchmakingSession )
			{
				if ((error != eCLE_SessionFull) || !m_bRequestedLeaveQueue)
				{
					ShowErrorDialog(error, NULL, NULL, this);	//auto removes Join Session Dialog
				}
				LeaveSession(false, false); // don't clear pending tasks, depending on network conditions, it's possible we could have a valid create/join task in the queue to process next
			}
		}

		CFlashFrontEnd *menu = g_pGame->GetFlashMenu();
		if(menu != NULL && menu->IsScreenInStack("game_lobby")==true)
		{
			if (CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub())
			{
				pMPMenu->GoToCurrentLobbyServiceScreen(); // go to correct lobby service screen - play_online or play_lan
			}
		}
	}
}

//-------------------------------------------------------------------------
bool CGameLobby::IsBadServer(CrySessionID sessionId)
{
#ifndef _RELEASE
	if (gl_debugLobbyRejoin)
	{
		// Ignore bad servers if we're doing a rejoin test
		return false;
	}
#endif

	if(!gl_ignoreBadServers)
	{
		const int size = m_badServers.size();
		for(int i = 0; i < size; i++)
		{
			//Compare the CrySessionId (not the smart pointers)
			if((*m_badServers[i].get()) == (*sessionId.get()))
			{
				return true;
			}
		}
	}

	return false;
}

//-------------------------------------------------------------------------
// Callback from deleting session
// arg is CGameLobby*
void CGameLobby::MatchmakingSessionDeleteCallback(CryLobbyTaskID taskID, ECryLobbyError error, void* arg)
{
	ENSURE_ON_MAIN_THREAD;

	CGameLobby *pLobby = static_cast<CGameLobby *>(arg);
	pLobby->NetworkCallbackReceived(taskID, error);

	if (error != eCLE_TimeOut)
	{
		pLobby->FinishDelete(error);
	}
}

//-------------------------------------------------------------------------
void CGameLobby::FinishDelete(ECryLobbyError result)
{
	CryLog("CGameLobby::FinishDelete() lobby:%p result from delete = %d", this, (int) result);

	CrySessionID oldSessionID = m_currentSessionId;
	
	SetCurrentSession(CrySessionInvalidHandle);
	m_server = false;
	m_connectedToDedicatedServer = false;
	m_votingEnabled = false;
	m_bWaitingForGameToFinish = false;
	m_isLeaving = false;
	m_bHasUserList = false;
	m_bHasReceivedVoteOptions = false;
	m_bRequestedLeaveQueue = false;

	const int nameSize = m_nameList.Size();
	for(int i = 0; i < nameSize; i++)
	{
		MutePlayerBySessionName(&m_nameList.m_sessionNames[i], false, SSessionNames::SSessionName::MUTE_REASON_WRONG_TEAM);
	}

	m_nameList.Clear();
	m_sessionFavouriteKeyId = INVALID_SESSION_FAVOURITE_ID;
	m_teamBalancing.Reset();

	if (!m_gameLobbyMgr->IsMultiplayer())
	{
		m_taskQueue.Reset();
	}

	CryLog("Clearing internal m_userData and m_sessionData in CGameLobby::FinishDelete()");
	memset(&m_sessionData, 0, sizeof(m_sessionData));
	memset(&m_userData, 0, sizeof(m_userData));

	ResetFlashInfos();

	m_countdownStage = eCDS_WaitingForPlayers;
	m_initialStartTimerCountdown = false;
	m_bCancelling = false;
	m_bQuitting = false;
	m_bJoiningByPlaygroup = false;
	m_timeStartedWaitingForBalancedGame.SetValue(0LL);

	m_startGameDisabled = false;
	m_waitForEndGameResponsesTimer = 0.f;

	m_findGameNumRetries = 0;
	m_numPlayerJoinResets = 0;
#if GAMELOBBY_USE_COUNTRY_FILTERING
	m_timeSearchStarted.SetValue(0LL);
#endif

	// Remove any tasks that require a valid session handle (since we don't have one any more)
	m_taskQueue.ClearInternalSessionTasks();


	const int numTasks = m_taskQueue.GetCurrentQueueSize();
	if ((numTasks == 0) || ((numTasks == 1) && (m_taskQueue.GetCurrentTask() == CLobbyTaskQueue::eST_Delete)))
	{
#ifndef _RELEASE
		if (gl_debugLobbyRejoin)
		{
			SetState(eLS_FindGame);
		}
		else
#endif
		{
			SetState(eLS_None);
		}
	}

	m_currentSessionName.clear();	// don't need this anymore


	m_hasReceivedMapCommand = false;
	UnloadPrecachedPaks("Leaving Lobby");

	// At this point the user is safely out of the game lobby. 
	CChallengeManager* pChallengeManager = g_pGame->GetChallengeManager();
	if(pChallengeManager)
	{	
		pChallengeManager->NotifyLobbySessionEnded(); 
	}

}

//static-------------------------------------------------------------------------
void CGameLobby::MatchmakingSessionUpdateCallback(CryLobbyTaskID taskID, ECryLobbyError error, void* arg)
{
	ENSURE_ON_MAIN_THREAD;

	CRY_ASSERT(error == eCLE_Success);

	CGameLobby *pLobby = static_cast<CGameLobby *>(arg);
	if (pLobby->NetworkCallbackReceived(taskID, error))
	{
		pLobby->m_sessionUserDataDirty = true;

		// Tell clients that we've updated the session info
		pLobby->SendPacket(eGUPD_LobbyUpdatedSessionInfo);
	}
}

//-------------------------------------------------------------------------
void CGameLobby::InsertUser(SCryUserInfoResult* user)
{
	CryLog("CGameLobby::InsertUser() new player %s, uid=%u, sid=%llX, lobby:%p", user->m_userName, user->m_conID.m_uid, user->m_conID.m_sid, this);

	if (user->m_isDedicated)
	{
		m_connectedToDedicatedServer = true;
		CryLog("  user is dedicated, ignoring");
		return;
	}

	CAudioSignalPlayer::JustPlay("LobbyPlayerJoin", ZERO);

	if (m_state == eLS_Leaving)
	{
		CryLog("CGameLobby::InsertUser() '%s' joining while we're in leaving state, ignoring, lobby=%p", user->m_userName, this);
		return;
	}

	// We might already have a dummy entry for this player (possible if we receive a SetTeam message before the user joined callback)
	bool foundByUserId = false;
	int playerIndex = m_nameList.Find(user->m_conID);
	
	if(playerIndex == SSessionNames::k_unableToFind)
	{
		CryLog("[GameLobby] Could not find user %s by ConnectionID, checking for CryUserID", user->m_userName);
		
		playerIndex = m_nameList.FindByUserId(user->m_userID);
		if(playerIndex != SSessionNames::k_unableToFind)
		{
			CryLog("[GameLobby] Found %s from CryUserID", user->m_userName);
			foundByUserId = true;
		}
	}

	if (playerIndex == SSessionNames::k_unableToFind)
	{
		if(m_nameList.Size() >= MAX_SESSION_NAMES)
		{
			CryLog("[GameLobby] More players than supported, possibly because of a merge, try to remove an invalid entry");
			bool success = m_nameList.RemoveEntryWithInvalidConnection();
			if(!success)
			{
				CRY_ASSERT_MESSAGE(0, string().Format("No players to remove, we have maxed out the session list with %d players", m_nameList.Size()));
			}
		}

		CryLog("    unknown player, adding");
		playerIndex = m_nameList.Insert(user->m_userID, user->m_conID, user->m_userName, user->m_userData, user->m_isDedicated);

		SSessionNames::SSessionName *pPlayer = &m_nameList.m_sessionNames[playerIndex];
		m_teamBalancing.AddPlayer(pPlayer);
		UpdateTeams();
	}
	else
	{
		CryLog("    already had a dummy entry for this player");
		CRY_ASSERT(!m_server);		// Shouldn't be possible to get here on the server
		m_nameList.Update(user->m_userID, user->m_conID, user->m_userName, user->m_userData, user->m_isDedicated, foundByUserId);
	}

	// Sort out voice
	if (user->m_userID.IsValid())
	{
		SSessionNames::SSessionName *pPlayer2 = m_nameList.GetSessionNameByUserId(user->m_userID);
		if (pPlayer2)
		{
			CryUserID localUser = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetUserID(g_pGame->GetExclusiveControllerDeviceIndex());
			const bool bIsLocalUser = localUser.IsValid() && (localUser == user->m_userID);
			if (bIsLocalUser==false)
			{
				SetAutomaticMutingStateForPlayer(pPlayer2, m_autoVOIPMutingType);
			}

			if (m_state == eLS_Game)
			{
				if (m_isTeamGame || !m_hasValidGameRules)
				{
					// If we're a team game, mute the player till we know what team they're on
					MutePlayerBySessionName(pPlayer2, true, SSessionNames::SSessionName::MUTE_REASON_WRONG_TEAM);
				}
			}
		}
	}

	// Sort out squads
	CSquadManager *pSquadMgr = g_pGame->GetSquadManager();
	if(pSquadMgr)
	{
		if(IsPrivateGame() && IsServer())
		{
			if(pSquadMgr->InSquad() && pSquadMgr->InCharge() && pSquadMgr->HaveSquadMates())
			{
				const SSessionNames *pSessionNames = pSquadMgr->GetSessionNames();
				if(pSessionNames)
				{
					const SSessionNames::SSessionName *pSessionName = pSessionNames->GetSessionNameByUserId(user->m_userID);
					if(pSessionName)
					{
						SSessionNames::SSessionName *pPlayer = &m_nameList.m_sessionNames[playerIndex];
						CryLog("  setting user %s game lobby user data from squad data as intrim measure", user->m_userName);
						pPlayer->SetUserData(pSessionName->m_userData);
					}
				}
			}
		}

		CryUserID squadLeader = pSquadMgr->GetSquadLeader();
		if ((m_state == eLS_Lobby) && squadLeader.IsValid() && (squadLeader == user->m_userID))
		{
			// User joining is our squad leader, mark ourselves as in a squad
			m_taskQueue.AddTask(CLobbyTaskQueue::eST_SetLocalUserData, true);
		}
	}

	if (m_server)
	{
		// Reset the "search for better host" timer to give the network a chance to get NAT details
		m_timeTillCallToEnsureBestHost = gl_hostMigrationEnsureBestHostDelayTime;

#if !defined(_RELEASE)
		if (gl_debugForceLobbyMigrations)
		{
			// Make sure the active connections is set to 1
			gEnv->pConsole->GetCVar("net_hostHintingActiveConnectionsOverride")->Set(1);
			CryLog("  setting net_hostHintingActiveConnectionsOverride to 1");
		}
#endif
	}

	CheckForSkillChange();

	// If we're the server then we only need 1 player, clients should have 2
	if (m_server || (m_nameList.Size() > 1))
	{
		m_bHasUserList = true;
	}

	if ((m_countdownStage == eCDS_Started) && (m_numPlayerJoinResets < gl_startTimerMaxPlayerJoinResets))
	{
		m_startTimer = max(m_startTimer, gl_startTimerMinTimeAfterPlayerJoined);
		m_numPlayerJoinResets ++;
	}

#if defined(DEDICATED_SERVER)
	SPlayerPingInfo info;
	info.m_bPingExceedsLimit = false;
	info.m_channelId = (int) user->m_conID.m_uid;
	m_playerPingInfo.push_back(info);
#endif

	if (m_nameList.m_sessionNames[playerIndex].m_userData[eLUD_Rank])
	{
		// If this user has a rank set then tell the challenge manager, if not wait until they do
		CChallengeManager* pChallengeManager = g_pGame->GetChallengeManager();
		if (pChallengeManager)
		{	
			pChallengeManager->NotifyUserJoinSession(user->m_conID); 
		}
	}

	EventInsertedUser(user->m_userID, user->m_userName);
}

//-------------------------------------------------------------------------
void CGameLobby::UpdateUser( SCryUserInfoResult* user )
{
	CryLog("CGameLobby::UpdateUser() player '%s' uid=%u has updated their user data Lobby: %p", user->m_userName, user->m_conID.m_uid, this);

	if (user->m_isDedicated)
	{
		CryLog("  user is dedicated, ignoring");
		return;
	}

	SSessionNames::SSessionName *pPlayer = m_nameList.GetSessionName(user->m_conID, true);
	if(pPlayer)
	{
		const uint16 previousSkill = pPlayer->GetSkillRank();
		const uint8	previousRank = pPlayer->m_userData[eLUD_Rank];

		m_nameList.Update(user->m_userID, user->m_conID, user->m_userName, user->m_userData, user->m_isDedicated, false);

		m_teamBalancing.UpdatePlayer(pPlayer, previousSkill);
		UpdateTeams();

		CheckForVotingChanges(true);

		CheckForSkillChange();

		if ((previousRank == 0) && (pPlayer->m_userData[eLUD_Rank] != 0))
		{
			// If this user has a rank set then tell the challenge manager, if not wait until they do
			CChallengeManager* pChallengeManager = g_pGame->GetChallengeManager();
			if (pChallengeManager)
			{	
				pChallengeManager->NotifyUserJoinSession(user->m_conID); 
			}
		}
	}
}

//-------------------------------------------------------------------------
void CGameLobby::RemoveUser(SCryUserInfoResult* user)
{
	CryLog("CGameLobby::RemoveUser() user=%s, uid=%u, sid=%llX lobby:%p", user->m_userName, user->m_conID.m_uid, user->m_conID.m_sid, this);

	SSessionNames::SSessionName *pSessionName = m_nameList.GetSessionNameByUserId(user->m_userID);
	if (!pSessionName)
	{
		// If a player joins while we're leaving we ignore them so it's possible to receive a remove user event for a user we never added
		CryLog("  ignoring - player never added");
		return;
	}

	MutePlayerBySessionName(pSessionName, false, SSessionNames::SSessionName::MUTE_REASON_WRONG_TEAM);

	CAudioSignalPlayer::JustPlay("LobbyPlayerLeave", ZERO);

	if (m_state == eLS_Game)
	{
		IActor *pActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActorByChannelId(user->m_conID.m_uid);
		if (pActor)
		{
			SHUDEvent hudEvent_lobbyRemoteLeaveGame(eHUDEvent_OnLobbyRemove_RemotePlayer);
			hudEvent_lobbyRemoteLeaveGame.AddData(static_cast<int>(pActor->GetEntityId()));
			CHUDEventDispatcher::CallEvent(hudEvent_lobbyRemoteLeaveGame);
		}
	}

	// Remove from teams before names list but don't update our teams until after we're removed from the session names
	m_teamBalancing.RemovePlayer(user->m_conID);
	m_nameList.Remove(user->m_conID);
	UpdateTeams();

	if (CFlashFrontEnd * pFrontEnd = g_pGame->GetFlashMenu())
	{
		if (CFrontEndPopUpMenu *pPopUpMenu = pFrontEnd->GetPopUpMenu())
		{
			pPopUpMenu->ClosePopUpMenuIfId(user->m_conID.m_uid);
		}
	}
	
	CheckForVotingChanges(true);

	// If we've currently got a pending call to SessionEnsureBestHost, delay it to let the host hints settle
	if (m_timeTillCallToEnsureBestHost > 0.f)
	{
		m_timeTillCallToEnsureBestHost = gl_hostMigrationEnsureBestHostDelayTime;
	}

	CheckForSkillChange();

	if (m_isLeaving)
	{
		CheckCanLeave();
	}
	else if (m_state == eLS_Game)
	{
		CGameRules *pGameRules = g_pGame->GetGameRules();
		if (pGameRules)
		{
			int channelId = (int) user->m_conID.m_uid;
			pGameRules->OnUserLeftLobby(channelId);
		}
	}

#if defined(DEDICATED_SERVER)
	int channelId = (int) user->m_conID.m_uid;
	int numPlayerPings = m_playerPingInfo.size();
	for (int i = 0; i < numPlayerPings; ++ i)
	{
		if (m_playerPingInfo[i].m_channelId == channelId)
		{
			m_playerPingInfo.removeAt(i);
			break;
		}
	}
#endif
}

//-------------------------------------------------------------------------
void CGameLobby::CheckCanLeave()
{
	CryLog("CGameLobby::CheckCanLeave() lobby:%p", this);

	int numPlayersThatNeedToLeaveFirst = 0;
	// Check if we're able to leave yet
	const int numRemainingPlayers = m_nameList.Size();
	// Start from 1 since we don't include ourselves
	for (int i = 1; i < numRemainingPlayers; ++ i)
	{
		SSessionNames::SSessionName &player = m_nameList.m_sessionNames[i];
		if (player.m_bMustLeaveBeforeServer && (player.m_conId != CryMatchMakingInvalidConnectionUID))
		{
			CryLog("    waiting for player %s to leave first", player.m_name);
			++ numPlayersThatNeedToLeaveFirst;
		}
	}
	if (!numPlayersThatNeedToLeaveFirst)
	{
		CryLog("    don't need to wait anymore, leaving next frame");
		m_leaveGameTimeout = 0.f;
	}
}

//static-------------------------------------------------------------------------
void CGameLobby::MatchmakingSessionQueryCallback(CryLobbyTaskID taskID, ECryLobbyError error, SCrySessionSearchResult* session, void* arg)
{
	ENSURE_ON_MAIN_THREAD;

	CGameLobby *pLobby = static_cast<CGameLobby *>(arg);
	CryLog("CGameLobby::MatchmakingSessionQueryCallback() Lobby: %p", pLobby);

	if (pLobby->NetworkCallbackReceived(taskID, error))
	{
#if USE_SERVER_IMAGE_CACHE
		pLobby->CheckGetServerImage();
#endif
#if USE_CRYLOBBY_GAMESPY
		if (session)
		{
			int numData = session->m_data.m_numData;
			for (int i=0; i<numData; ++i)
			{
				SCryLobbyUserData& pUserData = session->m_data.m_data[i];
				if ((pUserData.m_id == LID_MATCHDATA_FAVOURITE_ID) && (eCLUDT_Int32 == pUserData.m_type))
				{
					pLobby->m_sessionFavouriteKeyId = pUserData.m_int32;                                
				}
			}
		}
		if (pLobby->m_server==false)
#endif
		{
			pLobby->RecordReceiptOfSessionQueryCallback();

			CWarningsManager *pWarningsManager = g_pGame->GetWarnings();
			const THUDWarningId warningId = pWarningsManager->GetWarningId("JoinSession");
			if (pWarningsManager->IsWarningActive(warningId))
			{
				bool bNeedToRemove = true;
				CFlashFrontEnd *menu = g_pGame->GetFlashMenu();
				if(menu)
				{
					CMPMenuHub *mpMenuHub = menu->GetMPMenu();
					if (mpMenuHub)
					{
						mpMenuHub->HideLoadingDialog("JoinSession");
						bNeedToRemove = false;
					}
				}
				if (bNeedToRemove)
				{
					pWarningsManager->RemoveWarning(warningId);
				}
			}

			const THUDWarningId warningId2 = pWarningsManager->GetWarningId("SessionQueue");
			if (pWarningsManager->IsWarningActive(warningId2))
			{
				pWarningsManager->RemoveWarning(warningId2);
			}

			if(session)
			{
				memcpy(&pLobby->m_sessionData, &session->m_data, sizeof(pLobby->m_sessionData));
				memcpy(&pLobby->m_userData, session->m_data.m_data, sizeof(pLobby->m_userData));

				CryLog("CGameLobby::MatchmakingSessionQueryCallback() got user data Lobby: %p", pLobby);
				for (int i = 0; i < eLDI_Num; ++ i)
				{
					SCryLobbyUserData &userData = pLobby->m_userData[i];
					CryLog("  i=%i, id=%i, data=%i Lobby: %p", i, userData.m_id, userData.m_int32, pLobby);
				}

				pLobby->m_sessionData.m_data = pLobby->m_userData;
				pLobby->m_sessionUserDataDirty = true;

				const bool bPreviousAllowLoadout = pLobby->AllowCustomiseEquipment();

				const char *pGameRules = GameLobbyData::GetGameRulesFromHash(pLobby->m_userData[eLDI_Gamemode].m_int32);
				pLobby->GameRulesChanged(pGameRules);

				const bool bNewAllowLoadout = pLobby->AllowCustomiseEquipment();

				pLobby->SetCurrentLevelName( GameLobbyData::GetMapFromHash(pLobby->m_userData[eLDI_Map].m_int32, "") );

				if((!pLobby->m_bMatchmakingSession) && (bPreviousAllowLoadout != bNewAllowLoadout))
				{
					pLobby->RefreshCustomiseEquipment();
				}

				int numSpectatorsAllowed = pLobby->m_userData[eLDI_SpectatorsAllowed].m_int32;
				int maxPlayers = pLobby->m_sessionData.m_numPublicSlots + pLobby->m_sessionData.m_numPrivateSlots;
				pLobby->m_teamBalancing.SetLobbyPlayerCounts(maxPlayers, numSpectatorsAllowed);

#if IMPLEMENT_PC_BLADES
				if (gEnv->pLobby->GetLobbyServiceType() == eCLS_Online)
				{
					ICrysis3MatchMaking *pC3MatchMaking = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby()->GetCrysis3MatchMaking();
					pC3MatchMaking->SessionGetPersistentId(pLobby->m_currentSessionId, NULL, &CGameLobby::GetPersistentIdCallback, pLobby);
				}
#endif
			}
		}
	}
}

#if IMPLEMENT_PC_BLADES
//static-------------------------------------------------------------------------
void CGameLobby::GetPersistentIdCallback( CryLobbyTaskID taskID, ECryLobbyError error, SPersistentGameId persistentId, void *pArg )
{
	if (error == eCLE_Success)
	{
		CGameLobby *pThis = (CGameLobby*) pArg;
		if (pThis->m_currentSession != CrySessionInvalidHandle )
		{
			CGameServerLists *pGameServerList = g_pGame->GetGameServerLists();
			if (pGameServerList)
			{
				pGameServerList->Add(CGameServerLists::eGSL_Recent, pThis->m_sessionData.m_name, persistentId, false);
			}
		}
	}
}
#endif

//static-------------------------------------------------------------------------
void CGameLobby::MatchmakingSessionUserPacketCallback(UCryLobbyEventData eventData, void *arg)
{
	ENSURE_ON_MAIN_THREAD;

	if(eventData.pUserPacketData)
	{
		CGameLobby *lobby = static_cast<CGameLobby *>(arg);
	
		if(lobby->m_currentSession == eventData.pUserPacketData->session && eventData.pUserPacketData->session != CrySessionInvalidHandle)
		{
			lobby->ReadPacket(&eventData.pUserPacketData);
		}
	}
}

static int GetCryLobbyUserTypeSize(ECryLobbyUserDataType type)
{
	switch(type)
	{
		case eCLUDT_Int8:
			return CryLobbyPacketUINT8Size;			
		case eCLUDT_Int16:
			return CryLobbyPacketUINT16Size;
		case eCLUDT_Int32:
		case eCLUDT_Float32:
			return CryLobbyPacketUINT32Size;
		default:
			CRY_ASSERT_MESSAGE(0, string().Format("Unknown data type %d", type));
			break;
	}

	return 0;
}

//---------------------------------------
void CGameLobby::SendPacket(GameUserPacketDefinitions packetType, SCryMatchMakingConnectionUID connectionUID /*=CryMatchMakingInvalidConnectionUID*/)
{
#if DEBUG_TEAM_BALANCING
	if (s_testing)	// Used by the test function to make sure we don't try to send packets when we're not in a session!
	{
		return;
	}
#endif

	CCryLobbyPacket packet;

	switch(packetType)
	{
	case eGUPD_LobbyStartCountdownTimer:
		{
			CryLog("[tlh]   sending packet of type 'eGUPD_LobbyStartCountdownTimer'");
			CRY_ASSERT(m_server);

			VOTING_DBG_LOG("[tlh]     whilst vote status = %d", m_localVoteStatus);

			const uint32 MaxBufferSize = CryLobbyPacketHeaderSize +
				(CryLobbyPacketBoolSize * 4) +
				(CryLobbyPacketUINT8Size * 3);
			if (packet.CreateWriteBuffer(MaxBufferSize))
			{
				uint8 secondsRemaining = (uint8)max(0.f, g_pGameCVars->gl_waitForBalancedGameTime - gEnv->pTimer->GetFrameStartTime().GetDifferenceInSeconds(m_timeStartedWaitingForBalancedGame));

				packet.StartWrite(packetType, true);
				packet.WriteUINT8((uint8)m_countdownStage);
				packet.WriteUINT8((uint8)secondsRemaining);
				packet.WriteBool(m_initialStartTimerCountdown);
				packet.WriteUINT8((uint8) m_startTimer);
				packet.WriteBool(m_votingEnabled);
				packet.WriteBool(m_votingClosed);
				packet.WriteBool(m_leftWinsVotes);

				VOTING_DBG_LOG("[tlh]     SENT this data:");
				VOTING_DBG_LOG("[tlh]       m_countdownStage = %d", m_countdownStage);
				VOTING_DBG_LOG("[tlh]       m_startTimer = %d", (uint8) m_startTimer);
				VOTING_DBG_LOG("[tlh]       data->Get()->m_votingEnabled = %d", m_votingEnabled);
				VOTING_DBG_LOG("[tlh]       data->Get()->m_votingClosed = %d", m_votingClosed);
				VOTING_DBG_LOG("[tlh]       data->Get()->m_leftWinsVotes = %d", m_leftWinsVotes);
			}

			if (m_votingEnabled)
			{
				UpdateVotingInfoFlashInfo();
			}
		}
		break;
	case eGUPD_LobbyGameHasStarted:
		{
			CRY_ASSERT(m_server);
			const uint32 MaxBufferSize = CryLobbyPacketHeaderSize + (3 * CryLobbyPacketUINT32Size) + (CryLobbyPacketBoolSize * 2) + CryLobbyPacketUINT8Size;
			if (packet.CreateWriteBuffer(MaxBufferSize))
			{
				packet.StartWrite(packetType, true);
				CDLCManager* pDLCManager = g_pGame->GetDLCManager();
				packet.WriteUINT32(pDLCManager->GetRequiredDLCs());

				bool gameStillInProgress = true;
				CGameRules *pGameRules = g_pGame->GetGameRules();
				if (pGameRules)
				{
					IGameRulesStateModule *pStateModule = pGameRules->GetStateModule();
					if (pStateModule)
					{
						IGameRulesStateModule::EGR_GameState gameState = pStateModule->GetGameState();
						if (gameState == IGameRulesStateModule::EGRS_PostGame)
						{
							gameStillInProgress = false;
						}
						else if (gameState == IGameRulesStateModule::EGRS_InGame)
						{
							if (pGameRules->IsTimeLimited() && (pGameRules->GetRemainingGameTime() < gl_gameTimeRemainingRestrictLoad))
							{
								gameStillInProgress = false;

								IGameRulesRoundsModule *pRoundsModule = pGameRules->GetRoundsModule();
								if (pRoundsModule)
								{
									if (pRoundsModule->GetRoundsRemaining() != 0)
									{
										gameStillInProgress = true;
									}
								}
							}
						}
					}
				}

				packet.WriteBool(gameStillInProgress);
				packet.WriteBool(m_votingEnabled);

				uint32 gameRulesHash = GameLobbyData::ConvertGameRulesToHash(m_currentGameRules.c_str());
				uint32 mapHash = GameLobbyData::ConvertMapToHash(GetCurrentLevelName());

				packet.WriteUINT32(gameRulesHash);
				packet.WriteUINT32(mapHash);
				packet.WriteUINT8(m_randomSeed);
			}
		}
		break;
	case eGUPD_LobbyEndGame:
		{
			CRY_ASSERT(m_server);
			const uint32 MaxBufferSize = CryLobbyPacketHeaderSize;
			if (packet.CreateWriteBuffer(MaxBufferSize))
			{
				packet.StartWrite(packetType, true);
			}
		}
		break;
	case eGUPD_LobbyEndGameResponse:
		{
			CRY_ASSERT(!m_server);
			const uint32 MaxBufferSize = CryLobbyPacketHeaderSize;
			if (packet.CreateWriteBuffer(MaxBufferSize))
			{
				packet.StartWrite(packetType, true);
			}			
		}
		break;
	case eGUPD_LobbyUpdatedSessionInfo:
		{
			CRY_ASSERT(m_server);
			const uint32 MaxBufferSize = CryLobbyPacketHeaderSize;
			if (packet.CreateWriteBuffer(MaxBufferSize))
			{
				packet.StartWrite(packetType, true);
			}
		}
		break;
	case eGUPD_SetTeam:
		{
			CRY_ASSERT(m_server);

			const uint32 numPlayers = uint32(m_nameList.Size());

			const uint32 MaxBufferSize = CryLobbyPacketHeaderSize + CryLobbyPacketUINT8Size + (numPlayers * (CryLobbyPacketUINT8Size + CryLobbyPacketConnectionUIDSize));
			if (packet.CreateWriteBuffer(MaxBufferSize))
			{
				packet.StartWrite(packetType, true);
				packet.WriteUINT8(uint8(numPlayers));
				for (uint32 i = 0; i < numPlayers; ++ i)
				{
					SSessionNames::SSessionName &player = m_nameList.m_sessionNames[i];
					packet.WriteConnectionUID(player.m_conId);
					packet.WriteUINT8(player.m_teamId);
				}
			}
			break;
		}
	case eGUPD_SendChatMessage:
		{
			CRY_ASSERT(!m_server);

#ifndef _RELEASE
			CryLog("CLIENT Send: eGUPD_SendChatMessage channel:%d team:%d, message:%s", m_chatMessageStore.conId.m_uid, m_chatMessageStore.teamId, m_chatMessageStore.message.c_str());
#endif
			
			uint8 messageLength = m_chatMessageStore.message.size();
			if (messageLength>0 && messageLength<MAX_CHATMESSAGE_LENGTH)
			{
				const uint32 MaxBufferSize = CryLobbyPacketHeaderSize + CryLobbyPacketUINT8Size + CryLobbyPacketUINT8Size + messageLength;
				if (packet.CreateWriteBuffer(MaxBufferSize))
				{
					packet.StartWrite(packetType, true);
					packet.WriteUINT8(m_chatMessageStore.teamId);
					packet.WriteUINT8(messageLength + 1);  // +1 is null teminator
					packet.WriteString(m_chatMessageStore.message.c_str(), messageLength + 1);  // +1 is null teminator
				}
			}
			else
			{
				CryLog("Error, Cannot send empty chat message");
			}

			m_chatMessageStore.Clear();

			break;
		}
	case eGUPD_ChatMessage:
		{
			CRY_ASSERT(m_server);

#ifndef _RELEASE
			CryLog("SERVER SEND to %d: eGUPD_ChatMessage channel:%d team:%d, message:%s", connectionUID.m_uid, m_chatMessageStore.conId.m_uid, m_chatMessageStore.teamId, m_chatMessageStore.message.c_str());
#endif

			uint8 messageLength = m_chatMessageStore.message.size();
			if (messageLength>0 && messageLength<MAX_CHATMESSAGE_LENGTH)
			{
				const uint32 MaxBufferSize = CryLobbyPacketHeaderSize + CryLobbyPacketConnectionUIDSize + CryLobbyPacketUINT8Size + CryLobbyPacketUINT8Size + messageLength;
				if (packet.CreateWriteBuffer(MaxBufferSize))
				{
					packet.StartWrite(packetType, true);
					packet.WriteConnectionUID(m_chatMessageStore.conId);
					packet.WriteUINT8(m_chatMessageStore.teamId);
					packet.WriteUINT8(messageLength + 1);  // +1 is null teminator
					packet.WriteString(m_chatMessageStore.message.c_str(), messageLength + 1);  // +1 is null teminator
				}
			}
			else
			{
				CryLog("Error, Cannot send empty chat message");
			}

			break;
		}
	case eGUPD_ReservationClientIdentify:
		{
			CryLog("  sending packet of type 'eGUPD_ReservationClientIdentify'");
			CRY_ASSERT(!m_server);
	
			ICryMatchMaking *pMatchmaking = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetMatchMaking();
			CRY_ASSERT(pMatchmaking);
			
			const int  bufferSz = CryLobbyPacketHeaderSize + CryLobbyPacketBoolSize;

			if (packet.CreateWriteBuffer(bufferSz))
			{
				packet.StartWrite(packetType, true);

				CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
				const bool bHavePlaylist = pPlaylistManager ? pPlaylistManager->HavePlaylistSet() : false;
				packet.WriteBool(bHavePlaylist);
			}

			break;
		}
	case eGUPD_SetGameVariant:
		{
			CRY_ASSERT(m_server);

			CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
			if (pPlaylistManager)
			{
				pPlaylistManager->WriteSetVariantPacket(&packet);
			}
			break;
		}
	case eGUPD_SyncPlaylistRotation:
		{
			CryLog("[tlh]   sending packet of type 'eGUPD_SyncPlaylistRotation'");
			CRY_ASSERT(m_server);

			int curNextIdx = 0;
			int advancesTaken = 0;

			if (CPlaylistManager* pPlaylistManager=g_pGame->GetPlaylistManager())
			{
				CRY_ASSERT(pPlaylistManager->HavePlaylistSet());

				if (ILevelRotation* pRot=pPlaylistManager->GetLevelRotation())
				{
					curNextIdx = pRot->GetNext();
					advancesTaken = pRot->NumAdvancesTaken();
				}
			}

			const bool  gameHasStarted = (m_state == eLS_Game);

			const uint32  bufferSize = (CryLobbyPacketHeaderSize + (2 * CryLobbyPacketUINT32Size ) + CryLobbyPacketUINT8Size + (2 * CryLobbyPacketBoolSize));

			if (packet.CreateWriteBuffer(bufferSize))
			{
				packet.StartWrite(eGUPD_SyncPlaylistRotation, true);
				CryLog("[tlh]     writing next=%d, advances=%d, started=%d, advancedThruConsole=%d seed=%d", curNextIdx, advancesTaken, gameHasStarted, m_bPlaylistHasBeenAdvancedThroughConsole, m_playListSeed);
				packet.WriteUINT32(m_playListSeed);
				packet.WriteUINT32( advancesTaken );
				packet.WriteUINT8((uint8) curNextIdx);
				packet.WriteBool(gameHasStarted);
				packet.WriteBool(m_bPlaylistHasBeenAdvancedThroughConsole);
			}

			break;
		}
	case eGUPD_UpdateCountdownTimer:
		{
			const int bufferSz = (CryLobbyPacketHeaderSize + CryLobbyPacketUINT8Size);
			if (packet.CreateWriteBuffer(bufferSz))
			{
				packet.StartWrite(packetType, true);
				uint8 startTimer = (uint8) MAX(m_startTimer, 0.f);
				packet.WriteUINT8(startTimer);
			}
			break;
		}
	case eGUPD_RequestAdvancePlaylist:
		{
			const int bufferSz = (CryLobbyPacketHeaderSize);
			if (packet.CreateWriteBuffer(bufferSz))
			{
				packet.StartWrite(packetType, true);
			}
			break;
		}
	case eGUPD_SyncPlaylistContents:
		{
			CryLog("[tlh]   sending packet of type 'eGUPD_SyncPlaylistContents'");
		
			const SPlaylist *pPlaylist = g_pGame->GetPlaylistManager()->GetCurrentPlaylist();

			const ILevelRotation::TExtInfoId playlistId = pPlaylist->id;

			ILevelRotation *pRotation = g_pGame->GetIGameFramework()->GetILevelSystem()->FindLevelRotationForExtInfoId(playlistId);
			CRY_ASSERT(pRotation);
			if (pRotation)
			{
				int numLevels = pRotation->GetLength();
				int numLevelGameModes = pRotation->GetTotalGameModeEntries();
				uint8 randomFlags =  pRotation->GetRandomisationFlags();

				CryLog("[tlh]     sending numlevels=%d, randomflags=%d", numLevels, randomFlags);

				const uint32 bufferSize = (CryLobbyPacketHeaderSize + ( 2 * CryLobbyPacketUINT8Size ) + 
																		( CryLobbyPacketUINT8Size + CryLobbyPacketUINT32Size ) * numLevels +
																			(CryLobbyPacketUINT32Size * numLevelGameModes ) );

				if (packet.CreateWriteBuffer(bufferSize))
				{
					packet.StartWrite(packetType, true);
					packet.WriteUINT8((uint8) numLevels);
					packet.WriteUINT8(randomFlags);

					for( int iLevel = 0; iLevel < numLevels; ++iLevel )
					{
						const char* pLevel = pRotation->GetLevel( iLevel, false );
						const uint32 levelHash = GameLobbyData::ConvertMapToHash( pLevel );
						packet.WriteUINT32( levelHash );

						const uint8 nModes = pRotation->GetNGameRulesForEntry( iLevel, false );
						packet.WriteUINT8( nModes );

						for( uint iMode = 0; iMode < nModes; iMode++ )
						{
							const char* pGameRules = pRotation->GetGameRules( iLevel, iMode, false );
							const uint32 gameRulesHash = GameLobbyData::ConvertGameRulesToHash( pGameRules );
							packet.WriteUINT32( gameRulesHash );
						}
					}
				}
			}
			break;
		}
	case eGUPD_SyncExtendedServerDetails:
		{
			CryLog("  writing eGUPD_SyncExtendedServerDetails");

			uint32 bufferSize = (CryLobbyPacketHeaderSize);
#if USE_SERVER_IMAGE_CACHE
			bufferSize += (CryLobbyPacketUINT8Size * DETAILED_SESSION_INFO_MOTD_SIZE) + (CryLobbyPacketUINT8Size * DETAILED_SESSION_INFO_URL_SIZE);
			bufferSize -= 2;	// need to remove null terminators
#endif
			bufferSize += (CryLobbyPacketBoolSize * 2);

			if (packet.CreateWriteBuffer(bufferSize))
			{
				packet.StartWrite(packetType, true);

#if USE_SERVER_IMAGE_CACHE && USE_BLAZE_PC
				char motd[DETAILED_SESSION_INFO_MOTD_SIZE] = {0};
				char url[DETAILED_SESSION_INFO_URL_SIZE] = {0};
				
				strncpy(motd, m_detailedServerInfo.m_motd, DETAILED_SESSION_INFO_MOTD_SIZE);
				strncpy(url, m_detailedServerInfo.m_url, DETAILED_SESSION_INFO_URL_SIZE);

				motd[DETAILED_SESSION_INFO_MOTD_SIZE-1] = 0;
				url[DETAILED_SESSION_INFO_URL_SIZE-1] = 0;

				packet.WriteString(motd, DETAILED_SESSION_INFO_MOTD_SIZE);
				packet.WriteString(url, DETAILED_SESSION_INFO_URL_SIZE);
#endif

				const bool  isPrivate = IsPrivateGame();
				const bool  isPassworded = IsPasswordedGame();
				CryLog("    writing bool isPrivate=%s", (isPrivate?"true":"false"));
				packet.WriteBool(isPrivate);
				CryLog("    writing bool isPassworded=%s", (isPassworded?"true":"false"));
				packet.WriteBool(isPassworded);
			}
			break;
		}
	case eGUPD_LobbyChallengeChosen:
		{
			CryLog("  writing eGUPD_LobbyChallengeChosen");
			CChallengeManager* pChallengeManager = g_pGame->GetChallengeManager();
			if(pChallengeManager)
			{	
				pChallengeManager->WriteLobbyChallengePacket(packet); 
			}
			break; 
		}
	case eGUPD_SquadChallengeChosen:
		{
			if (m_pPacketToBounce)
			{
				CryLog(" bouncing cached eGUPD_ServerBounceSquadChallengeChosenToTarget packet as eGUPD_SquadChallengeChosen packet");

				const uint32 currentPos = m_pPacketToBounce->GetReadBufferPos();
				const uint32 dataSize = m_pPacketToBounce->GetReadBufferSize() - currentPos;

				packet.CreateWriteBuffer(CryLobbyPacketHeaderSize + dataSize);
				packet.StartWrite(eGUPD_SquadChallengeChosen, true);
				packet.WriteData(m_pPacketToBounce->GetReadBuffer() + currentPos, dataSize);
			}
			else
			{
				CChallengeManager* pChallengeManager = g_pGame->GetChallengeManager();
				if (pChallengeManager)
				{
					pChallengeManager->WriteSquadChallengePacket(packet, false, CryMatchMakingInvalidConnectionUID);
				}
			}
			break;
		}
	case eGUPD_ServerBounceSquadChallengeChosenToTarget:
		{
			CChallengeManager* pChallengeManager = g_pGame->GetChallengeManager();
			if (pChallengeManager)
			{
				pChallengeManager->WriteSquadChallengePacket(packet, true, m_serverBounceDestinationUID);
			}
			break;
		}
	case eGUPD_NotifyRemoteSquadChallengeProgressGained:
		{
			CryLog("  writing eGUPD_NotifyRemoteSquadChallengeProgressGained");
			if (m_pPacketToBounce)
			{
				CryLog(" bouncing cached eGUPD_ServerBounceSquadChallengeProgressToTarget  packet as eGUPD_NotifyRemoteSquadChallengeProgressGained packet");

				const uint32 currentPos = m_pPacketToBounce->GetReadBufferPos();
				const uint32 dataSize = m_pPacketToBounce->GetReadBufferSize() - currentPos;

				packet.CreateWriteBuffer(CryLobbyPacketHeaderSize + dataSize);
				packet.StartWrite(eGUPD_NotifyRemoteSquadChallengeProgressGained, true);
				packet.WriteData(m_pPacketToBounce->GetReadBuffer() + currentPos, dataSize);
			}
			else
			{
				CChallengeManager* pChallengeManager = g_pGame->GetChallengeManager();
				if (pChallengeManager)
				{
					pChallengeManager->WriteSquadChallengeProgressPacket(packet, false, CryMatchMakingInvalidConnectionUID);
				}
			}
			break;
		}
	case eGUPD_ServerBounceSquadChallengeProgressToTarget:
		{
			CryLog("  writing eGUPD_ServerBounceSquadChallengeProgressToTarget");
			CChallengeManager* pChallengeManager = g_pGame->GetChallengeManager();
			if (pChallengeManager)
			{
				pChallengeManager->WriteSquadChallengeProgressPacket(packet, true, m_serverBounceDestinationUID);
			}
			break;
		}
	}

	SendPacket(&packet, packetType, connectionUID);
}

void CGameLobby::SendPacket(CCryLobbyPacket *pPacket, GameUserPacketDefinitions packetType, SCryMatchMakingConnectionUID connectionUID)
{
	CRY_ASSERT_TRACE(pPacket->GetWriteBuffer() != NULL, ("Haven't written any data, packetType '%d'", packetType));
	CRY_ASSERT_TRACE(pPacket->GetWriteBufferPos() == pPacket->GetReadBufferSize(), ("Packet size doesn't match data size, packetType '%d'", packetType));
	CRY_ASSERT_TRACE(pPacket->GetReliable(), ("Unreliable packet sent, packetType '%d'", packetType));

	ICryMatchMaking *pMatchmaking = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetMatchMaking();
	const int packetSize = pPacket->GetWriteBufferPos();
	if (packetSize > 0)
	{
		ECryLobbyError result = eCLE_Success;
		if(m_server)
		{
			if(connectionUID != CryMatchMakingInvalidConnectionUID)
			{
				CryLog("Send packet of type to clients(%d) '%d'", connectionUID.m_uid, packetType);
				result = pMatchmaking->SendToClient(pPacket, m_currentSession, connectionUID);
			}
			else
			{
				CryLog("Send packet of type to all clients '%d'", packetType);
				result = GameNetworkUtils::SendToAll(pPacket, m_currentSession, m_nameList, true);
			}
		}
		else
		{
			CryLog("Send packet of type to server '%d'", packetType);
			result = pMatchmaking->SendToServer(pPacket, m_currentSession);
		}
		if (result != eCLE_Success)
		{
			CryLog("GameLobby::SendPacket ERROR sending the packet %d type %d",(int)result,(int)packetType);
		}
	}
	else
	{
		CryLog("GameLobby::SendPacket ERROR trying to send an invalid sized packet %d typed %d",packetSize,(int)packetType);
	}
}

//---------------------------------------
void CGameLobby::ReadPacket(SCryLobbyUserPacketData** ppPacketData)
{
	if (m_bCancelling || (GetState() == eLS_Leaving))
	{
		CryLog("CGameLobby::ReadPacket() Received a packet while cancelling, ignoring");
		return;
	}

	SCryLobbyUserPacketData* pPacketData = (*ppPacketData);
	CCryLobbyPacket* pPacket = pPacketData->pPacket;
	CRY_ASSERT_MESSAGE(pPacket->GetReadBuffer() != NULL, "No packet data");

	uint32 packetType = pPacket->StartRead();
	CryLog("Read packet of type '%d' lobby=%p", packetType, this);

	switch(packetType)
	{
	case eGUPD_LobbyStartCountdownTimer:
		{
			CryLog("[tlh]   reading packet of type 'eGUPD_LobbyStartCountdownTimer'");
			CRY_ASSERT(!m_server);

			VOTING_DBG_LOG("[tlh]     whilst vote status = %d", m_localVoteStatus);

			m_hasReceivedStartCountdownPacket = true;

			ECountdownStage previousStage = m_countdownStage;
			uint8 timeToWaitForOpponents = 0;

			m_countdownStage = (ECountdownStage) pPacket->ReadUINT8();
			timeToWaitForOpponents = pPacket->ReadUINT8();
			m_initialStartTimerCountdown = pPacket->ReadBool();
			m_startTimer = (float) pPacket->ReadUINT8();
			m_votingEnabled = pPacket->ReadBool();
			m_votingClosed = pPacket->ReadBool();
			m_leftWinsVotes = pPacket->ReadBool();

			m_timeStartedWaitingForBalancedGame = gEnv->pTimer->GetFrameStartTime() - CTimeValue(g_pGameCVars->gl_waitForBalancedGameTime - timeToWaitForOpponents);
			m_startTimerLength = m_initialStartTimerCountdown ? gl_initialTime : g_pGameCVars->gl_time;

			m_timeLobbyCountdownTimerReceived = gEnv->pTimer->GetFrameStartTime(ITimer::ETIMER_UI).GetSeconds();

			VOTING_DBG_LOG("[tlh]     READ this data:");
			VOTING_DBG_LOG("[tlh]       m_countdownStage = %d", m_countdownStage);
			VOTING_DBG_LOG("[tlh]       m_startTimer = %d", (uint8) m_startTimer);
			VOTING_DBG_LOG("[tlh]       m_votingEnabled = %d", m_votingEnabled);
			VOTING_DBG_LOG("[tlh]       m_votingClosed = %d", m_votingClosed);
			VOTING_DBG_LOG("[tlh]       m_leftWinsVotes = %d", m_leftWinsVotes);

			if (m_votingEnabled)
			{
				CRY_ASSERT(g_pGameCVars->gl_enablePlaylistVoting);

				if (m_localVoteStatus == eLVS_awaitingCandidates)
				{
					SetLocalVoteStatus(eLVS_notVoted);
					VOTING_DBG_LOG("[tlh] set m_localVoteStatus [4] to eLVS_notVoted");
				}

				UpdateVoteChoices();
				UpdateVotingCandidatesFlashInfo();
				CheckForVotingChanges(false);
				UpdateVotingInfoFlashInfo();

				if (m_votingClosed)
				{
					UpdateRulesAndMapFromVoting();
				}

				m_bHasReceivedVoteOptions = true;
			}

			m_sessionUserDataDirty = true;

			if (m_bNeedToSetAsElegibleForHostMigration)
			{
				m_taskQueue.AddTask(CLobbyTaskQueue::eST_SessionSetLocalFlags, false);
				m_bNeedToSetAsElegibleForHostMigration = false;
			}

			if ((m_countdownStage != previousStage) && ((m_countdownStage == eCDS_WaitingForBalancedGame) || (previousStage == eCDS_WaitingForBalancedGame)))
			{
				// Switching in or out of the waiting for balanced game state will toggle showing the teams, need to refresh flash
				m_nameList.m_dirty = true;
			}
		}
		break;
	case eGUPD_LobbyGameHasStarted:
		{
			CRY_ASSERT(!m_server);
			uint32 requiredDLCs = pPacket->ReadUINT32();
			bool gameStillInProgress = pPacket->ReadBool();
			m_votingEnabled = pPacket->ReadBool();

			uint32 gameRulesHash = pPacket->ReadUINT32();
			uint32 mapHash = pPacket->ReadUINT32();

			m_randomSeed = pPacket->ReadUINT8();

			m_loadingGameRules = m_currentGameRules = GameLobbyData::GetGameRulesFromHash(gameRulesHash, "");
			m_loadingLevelName = GameLobbyData::GetMapFromHash(mapHash, "");
			SetCurrentLevelName(m_loadingLevelName.c_str());

			if(!IsQuitting())
			{
				if ((!m_bSessionStarted) && (GetState() != eLS_JoinSession))
				{
					CDLCManager* pDLCManager = g_pGame->GetDLCManager();
					bool localPlayerMeetsDLCRequirements = CDLCManager::MeetsDLCRequirements(requiredDLCs, pDLCManager->GetLoadedDLCs());
					
					if (!localPlayerMeetsDLCRequirements)
					{
						// Unfortunately the player doesn't meet the DLC requirements so he can't join the game
						if (CMPMenuHub* pMPMenu=CMPMenuHub::GetMPMenuHub())
						{
							pMPMenu->GoToCurrentLobbyServiceScreen();
						}
						LeaveSession(true, false);

						g_pGame->GetWarnings()->AddWarning("DLCUnavailable", NULL);
					}
					else
					{
						if (gameStillInProgress)
						{
							if (m_votingEnabled && !m_gameHadStartedWhenPlaylistRotationSynced)
							{
								AdvanceLevelRotationAccordingToVotingResults();
							}

							if (m_state == eLS_EndSession)
							{
								CryLog("  attempting to start new game but we haven't finished the previous one yet, better end it now!");
								ReturnToLobby();
							}

							SetState(eLS_JoinSession);
						}
						else
						{
							m_bWaitingForGameToFinish = true;
						}
					}
				}
				else
				{
					CryLog("  received duplicate eGUPD_LobbyGameHasStarted packet, probably due to a host migration");
				}
			}
			else
			{
				CryLog("  in the process quitting, ignoring eGUPD_LobbyGameHasStarted");
			}
		}
		break;

	case eGUPD_LobbyEndGame:
		{
			CRY_ASSERT(!m_server);

			if(!IsQuitting())
			{
				if(m_state != eLS_Game) //We arrived late and didn't actually make it into the game - need to send the end game response to the server
				{
					SendPacket(eGUPD_LobbyEndGameResponse);
				}

				if (m_bWaitingForGameToFinish)
				{
					m_bWaitingForGameToFinish = false;
				}
				else
				{
					m_bHasReceivedVoteOptions = false;
					SetState(eLS_EndSession);
				}
				m_countdownStage = eCDS_WaitingForMatchHighlights;
			}
			else
			{
				CryLog("  ignoring lobby end game as in the process of leaving session");
			}
		}
		break;
	case eGUPD_LobbyEndGameResponse:
		{
			CRY_ASSERT(m_server);

			SSessionNames::SSessionName *pPlayer = m_nameList.GetSessionName(pPacketData->connection, true);
			if(pPlayer)
			{
				CRY_ASSERT(pPlayer->m_waitingForEndGameResponse);
				pPlayer->m_waitingForEndGameResponse = false;
			}

			CRY_ASSERT(m_state != eLS_Game);
			CryLog("[tlh] calling SendPacket(eGUPD_SyncPlaylistRotation) [3]");
			SendPacket(eGUPD_SyncPlaylistRotation, pPacketData->connection);
		}
		break;
	case eGUPD_LobbyUpdatedSessionInfo:
		{
			CRY_ASSERT(!m_server);
			m_taskQueue.AddTask(CLobbyTaskQueue::eST_Query, true);
		}
		break;
	case eGUPD_SetTeam:
		{
			CRY_ASSERT(!m_server);

			// Remove any previous placeholder entries
			RemoveBlankNameEntries();

			const uint32 numPlayersInPacket = uint32(pPacket->ReadUINT8());
			for (uint32 i = 0; i < numPlayersInPacket; ++ i)
			{
				SCryMatchMakingConnectionUID conId = pPacket->ReadConnectionUID();
				uint8 teamId = pPacket->ReadUINT8();

				int playerIndex = m_nameList.Find(conId);
				if (playerIndex == SSessionNames::k_unableToFind)
				{
					CryLog("eGUPD_SetTeam Packet telling about player who doesn't exist yet, uid=%u", conId.m_uid);
					playerIndex = m_nameList.Insert(CryUserInvalidID, conId, "", NULL, false);

					SSessionNames::SSessionName *pPlayer = &m_nameList.m_sessionNames[playerIndex];
					m_teamBalancing.AddPlayer(pPlayer);
					UpdateTeams();
				}
				m_nameList.m_sessionNames[playerIndex].m_teamId = teamId;
			}
			m_nameList.m_dirty = true;
			break;
		}
	case eGUPD_SendChatMessage:
		{
			CRY_ASSERT(m_server);

			m_chatMessageStore.Clear();
			m_chatMessageStore.teamId = pPacket->ReadUINT8();

			uint8 messageSize = pPacket->ReadUINT8(); // includes +1 for null terminator
			CRY_ASSERT(messageSize <= MAX_CHATMESSAGE_LENGTH);
			
			if (messageSize <= MAX_CHATMESSAGE_LENGTH)
			{
				char buffer[MAX_CHATMESSAGE_LENGTH];
				pPacket->ReadString(buffer, messageSize);

				m_chatMessageStore.message = buffer;
				m_chatMessageStore.conId = pPacketData->connection;

				SendChatMessageToClients();
			}
			break;
		}
	case eGUPD_ChatMessage:
		{
			CRY_ASSERT(!m_server);

			SChatMessage chatMessage;
			chatMessage.conId = pPacket->ReadConnectionUID();
			chatMessage.teamId = pPacket->ReadUINT8();

			uint8 messageSize = pPacket->ReadUINT8(); // includes +1 for null terminator
			CRY_ASSERT(messageSize <= MAX_CHATMESSAGE_LENGTH);

			if (messageSize <= MAX_CHATMESSAGE_LENGTH)
			{
				char buffer[MAX_CHATMESSAGE_LENGTH];
				pPacket->ReadString(buffer, messageSize);

				chatMessage.message = buffer;

				RecievedChatMessage(&chatMessage);
			}

			break;
		}
	case eGUPD_ReservationClientIdentify:
		{
			CryLog("  reading packet of type 'eGUPD_ReservationClientIdentify'");
			CRY_ASSERT(m_server);
			
			const bool bHasPlaylist = pPacket->ReadBool();

			SSessionNames &names = m_nameList;
			int index = names.Find(pPacketData->connection);
			if (index != SSessionNames::k_unableToFind)
			{
				names.m_sessionNames[index].m_bFullyConnected = true;
			}

			SendPacket(eGUPD_SyncExtendedServerDetails, pPacketData->connection);

			// Check if we need to sync the playlist
			if (g_pGame->GetPlaylistManager()->HavePlaylistSet() && (!bHasPlaylist))
			{
				SendPacket(eGUPD_SyncPlaylistContents, pPacketData->connection);
			}

			// Send variant info before potentially starting the game
			SendPacket(eGUPD_SetGameVariant, pPacketData->connection);

			if (CPlaylistManager* plMgr=g_pGame->GetPlaylistManager())
			{
				if (plMgr->HavePlaylistSet())
				{
					m_bPlaylistHasBeenAdvancedThroughConsole = false;
					CryLog("[tlh] calling SendPacket(eGUPD_SyncPlaylistRotation) [1]");
					SendPacket(eGUPD_SyncPlaylistRotation, pPacketData->connection);
				}
			}

			
			if(m_state == eLS_Game)
			{
				SendPacket(eGUPD_LobbyGameHasStarted, pPacketData->connection);
			}
			else if(m_state == eLS_Lobby)
			{
				SendPacket(eGUPD_LobbyStartCountdownTimer, pPacketData->connection);
				SendPacket(eGUPD_SetTeam, pPacketData->connection);		// Temporary fix for team message being lost due to arriving before session join callback
			}

			break;
		}
	case eGUPD_SetGameVariant:
		{
			CRY_ASSERT(!m_server);

			CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
			if (pPlaylistManager)
			{
				pPlaylistManager->ReadSetVariantPacket(pPacket);

				if(pPlaylistManager->IsUsingCustomVariant())
				{
					m_gameLobbyMgr->SetRankedGame(false);
				}
			}

			// Need to refresh flash
			m_sessionUserDataDirty = true;

			m_bReceivedGameVariant = true;
			m_bSpectatorsAllowed = g_pGameCVars->g_allowSpectators > 0;

			if(g_pGameCVars->g_allowSpectators == 0 && m_nameList.m_sessionNames[0].m_userData[eLUD_Spectator])
			{
				g_pGameCVars->g_spectatorOnly = 0;
				m_taskQueue.AddTask(CLobbyTaskQueue::eST_SetLocalUserData, true);
			}

			break;
		}
	case eGUPD_SyncPlaylistRotation:
		{
			CryLog("[tlh]   reading packet of type 'eGUPD_SyncPlaylistRotation'");
			CRY_ASSERT(!m_server);

			const uint32  seed = pPacket->ReadUINT32();
			uint32	advancesTaken = pPacket->ReadUINT32();
			m_playListSeed = seed;
			const int  curNextIdx = (int) pPacket->ReadUINT8();
			const bool  gameHasStarted = pPacket->ReadBool();
			const bool bAdvancedThroughConsole = pPacket->ReadBool();

			CryLog("[tlh]     reading next=%d, advances=%d, started=%d, advancedThruConsole=%d seed=%d", curNextIdx, advancesTaken, gameHasStarted, bAdvancedThroughConsole, seed);

			if (CPlaylistManager* pPlaylistManager=g_pGame->GetPlaylistManager())
			{
				CRY_ASSERT(pPlaylistManager->HavePlaylistSet());

				ILevelRotation* pRotation = pPlaylistManager->GetLevelRotation();

				pRotation->Initialise( seed );
				
				pRotation->ResetAdvancement();
				while( advancesTaken )
				{
					pRotation->AdvanceAndLoopIfNeeded();
					advancesTaken--;
				}

				CRY_ASSERT_MESSAGE( pRotation->GetNext() == curNextIdx, "eGUPD_SyncPlaylistRotation failed, NextIndex doesn't match after advancing" );
			
				m_gameHadStartedWhenPlaylistRotationSynced = gameHasStarted;
				m_hasReceivedPlaylistSync = true;

				// Need to refresh flash
				m_sessionUserDataDirty = true;

				if (bAdvancedThroughConsole)
				{
					m_votingClosed = false;
					m_leftVoteChoice.Reset();
					m_rightVoteChoice.Reset();
					m_highestLeadingVotesSoFar = 0;
					m_leftHadHighestLeadingVotes = false;

					SetLocalVoteStatus(eLVS_notVoted);
				}

				UpdateVoteChoices();
				UpdateVotingCandidatesFlashInfo();
				UpdateVotingInfoFlashInfo();
				RefreshCustomiseEquipment();
			}

			break;
		}
	case eGUPD_UpdateCountdownTimer:
		{
			m_startTimer = (float) pPacket->ReadUINT8();
			break;
		}
	case eGUPD_RequestAdvancePlaylist:
		{
			DebugAdvancePlaylist();
			break;
		}
	case eGUPD_SyncPlaylistContents:
		{
			CryLog("[tlh]   reading packet of type 'eGUPD_SyncPlaylistContents'");


			CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
			const ILevelRotation::TExtInfoId playlistId = pPlaylistManager->CreateCustomPlaylist(PLAYLIST_MANAGER_CUSTOM_NAME);

			ILevelRotation *pRotation = g_pGame->GetIGameFramework()->GetILevelSystem()->CreateNewRotation(playlistId);

			const int numLevels = (int) pPacket->ReadUINT8();
			const int randomFlags = (int) pPacket->ReadUINT8();

			CryLog("[tlh]     reading numlevels=%d, randomflags=%d", numLevels, randomFlags);

			pRotation->SetRandomisationFlags( randomFlags );

			for( int iLevel = 0; iLevel < numLevels; ++iLevel )
			{
				const uint32 levelHash = pPacket->ReadUINT32();
				const char* pLevel = GameLobbyData::GetMapFromHash(levelHash);
				pRotation->AddLevel(pLevel);

				const uint8 nModes = pPacket->ReadUINT8();

				for( uint iMode = 0; iMode < nModes; iMode++ )
				{
					const uint32 gameRulesHash = pPacket->ReadUINT32();
					const char* pGameRules = GameLobbyData::GetGameRulesFromHash(gameRulesHash);
					pRotation->AddGameMode( iLevel, pGameRules );
				}
			
			}

			pPlaylistManager->ChoosePlaylistById(playlistId);

			break;
		}
	case eGUPD_SyncExtendedServerDetails:
		{
			CryLog("  reading eGUPD_SyncExtendedServerDetails");

#if USE_SERVER_IMAGE_CACHE && USE_BLAZE_PC
			pPacket->ReadString(m_detailedServerInfo.m_motd, DETAILED_SESSION_INFO_MOTD_SIZE);
			pPacket->ReadString(m_detailedServerInfo.m_url, DETAILED_SESSION_INFO_URL_SIZE);

			if (!gEnv->IsDedicated())
			{
				CheckGetServerImage();
			}
#endif

			const bool  isPrivate = pPacket->ReadBool();
			CryLog("    read isPrivate=%s, calling SetPrivateGame()", (isPrivate?"true":"false"));
			SetPrivateGame(isPrivate);

			const bool  isPassworded = pPacket->ReadBool();
			CryLog("    read isPassworded=%s, calling SetPasswordedGame()", (isPassworded?"true":"false"));
			SetPasswordedGame(isPassworded);

			CSquadManager *pSquadManager = g_pGame->GetSquadManager();
			if (pSquadManager)
			{
				pSquadManager->SetGameType(isPrivate ? CSquadManager::eGT_Private : CSquadManager::eGT_Public);
			}

			m_taskQueue.AddTask(CLobbyTaskQueue::eST_Query, true);

			break;
		}
	case eGUPD_LobbyChallengeChosen:
		{
			CryLog("  reading eGUPD_LobbyChallengeChosen");
			CChallengeManager* pChallengeManager = g_pGame->GetChallengeManager();
			if (pChallengeManager)
			{
				pChallengeManager->ReadLobbyChallengePacket(*pPacket);
			}
			break;
		}
	case eGUPD_SquadChallengeChosen:
		{
			CryLog("  reading eGUPD_SquadChallengeChosen");
			CChallengeManager* pChallengeManager = g_pGame->GetChallengeManager();
			if (pChallengeManager)
			{
				pChallengeManager->ReadSquadChallengePacket(*pPacket);
			}
			break;
		}
	case eGUPD_ServerBounceSquadChallengeChosenToTarget:
		{
			CryLog("  reading eGUPD_ServerBounceSquadChallengeChosenToTarget");
			CRY_ASSERT(IsServer()); 

			CCryLobbyPacket& packet = *pPacket;

			SCryMatchMakingConnectionUID bounceUID = packet.ReadConnectionUID();

			m_pPacketToBounce = &packet; 
			SendPacket(eGUPD_SquadChallengeChosen, bounceUID); 
			m_pPacketToBounce = NULL; 

			// Done with incoming packet
			packet.SetReadBufferPos(packet.GetReadBufferSize()); 
			break; 
		}
	case eGUPD_NotifyRemoteSquadChallengeProgressGained:
		{
			CryLog("  reading eGUPD_NotifyRemoteSquadChallengeProgressGained");
			CChallengeManager* pChallengeManager = g_pGame->GetChallengeManager();
			if(pChallengeManager)
			{	
				pChallengeManager->ReadSquadChallengeProgressPacket(*pPacket); 
			}
			break; 
		}
	case eGUPD_ServerBounceSquadChallengeProgressToTarget:
		{
			CryLog("  reading eGUPD_ServerBounceSquadChallengeProgressToTarget");
			CRY_ASSERT(IsServer()); 

			CCryLobbyPacket& packet = *pPacket;

			SCryMatchMakingConnectionUID bounceUID = packet.ReadConnectionUID();

			m_pPacketToBounce = &packet; 
			SendPacket(eGUPD_NotifyRemoteSquadChallengeProgressGained, bounceUID); 
			m_pPacketToBounce = NULL; 

			// Done with incoming packet
			packet.SetReadBufferPos(packet.GetReadBufferSize()); 
			break;
		}
	default:
		{
			CRY_ASSERT_MESSAGE(0, "Got packet another something - just no idea what");
		}
		break;
	}

	CRY_ASSERT_MESSAGE(pPacket->GetReadBufferSize() == pPacket->GetReadBufferPos(), "Haven't read all the data");
}


//static------------------------------------------------------------------------
const char* CGameLobby::GetValidGameRules(const char* gameRules, bool returnBackup/*=false*/)
{
	if (!gameRules)
		return "";

	bool validRules = false;
	const char * fullGameRulesName = gEnv->pGame->GetIGameFramework()->GetIGameRulesSystem()->GetGameRulesName(gameRules);
	const char *backupGameRules = 0;

	CGameRulesModulesManager *pGameRulesModulesManager = CGameRulesModulesManager::GetInstance();
	const int rulesCount = pGameRulesModulesManager->GetRulesCount();
	for(int i = 0; i < rulesCount; i++)
	{
		const char* name = pGameRulesModulesManager->GetRules(i);

		if (!backupGameRules)
			backupGameRules = name;

		if(fullGameRulesName != NULL && (stricmp(name, fullGameRulesName)==0))
		{
			validRules = true;
			break;
		}
	}

	if (validRules)
	{
		return fullGameRulesName;
	}
	else if (returnBackup && backupGameRules)
	{
		CryLog("Failed to find valid gamemode (tried %s), using backup %s", fullGameRulesName?fullGameRulesName:"<null> ", backupGameRules);
		return backupGameRules;
	}

	return "";
}

//static ------------------------------------------------------------------------
CryFixedStringT<32> CGameLobby::GetValidMapForGameRules(const char* inLevel, const char* gameRules, bool returnBackup/*=false*/)
{
	if (!gameRules)
		return "";

	CryFixedStringT<32> levelName = inLevel;

	const char *backupLevelName = 0;
	bool validLevel = false;

	ILevelSystem* pLevelSystem = g_pGame->GetIGameFramework()->GetILevelSystem();
	if (levelName.find("/")==string::npos)
	{
		int j=0;
		const char *loc=0;
		CryFixedStringT<32> tmp;
		IGameRulesSystem *pGameRulesSystem = g_pGame->GetIGameFramework()->GetIGameRulesSystem();
		while(loc=pGameRulesSystem->GetGameRulesLevelLocation(gameRules, j++))
		{
			tmp=loc;
			tmp.append(levelName);

			if (pLevelSystem->GetLevelInfo(tmp.c_str()))
			{
				levelName=tmp;
				break;
			}
		}
	}

	const int levelCount = pLevelSystem->GetLevelCount();
	for(int i = 0; i < levelCount; i++)
	{
		ILevelInfo *pLevelInfo = pLevelSystem->GetLevelInfo(i);
		if (pLevelInfo->SupportsGameType(gameRules))
		{
			const char* name = pLevelInfo->GetName();

			if (!backupLevelName)
				backupLevelName = name;

			if(stricmp(name, levelName.c_str())==0)
			{
				validLevel = true;
				break;
			}
		}
	}

	if (validLevel)
	{
		return levelName;
	}
	else if (returnBackup && backupLevelName)
	{
		CryLog("Failed to find valid level (tried %s) for %s gamemode, using backup %s Lobby: ", levelName.c_str(), gameRules, backupLevelName);
		return backupLevelName;
	}

	return "";
}

void CGameLobby::RecievedChatMessage(const SChatMessage* message)
{
	SSessionNames::SSessionName *player = m_nameList.GetSessionName(message->conId, false);
	if (player)
	{
		CryFixedStringT<DISPLAY_NAME_LENGTH> displayName;
		player->GetDisplayName(displayName);
		if ((m_state == eLS_Game) && g_pGame->GetGameRules())
		{
			CryLog("%s %s%s%s", CHUDUtils::LocalizeString((message->teamId!=0)?"@ui_chattype_team":"@ui_chattype_all"), displayName.c_str(),CHAT_MESSAGE_POSTFIX, message->message.c_str());

			IActor *pActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActorByChannelId(message->conId.m_uid);
			if (pActor)
			{
				SHUDEventWrapper::OnChatMessage( pActor->GetEntityId(), message->teamId, message->message.c_str() );
			}
			else
			{
				CryLog("Failed to find actor for chat message");
			}
		}
		else
		{
#if ENABLE_CHAT_MESSAGES
			CryLog("%s> %s", displayName.c_str(), message->message.c_str());

			++m_chatMessagesIndex;
			if (m_chatMessagesIndex >= NUM_CHATMESSAGES_STORED)
			{
				m_chatMessagesIndex = 0;
			}

			bool bIsSquaddie = false;
			if(CSquadManager* pSM = g_pGame->GetSquadManager())
			{
				bIsSquaddie = pSM->IsSquadMateByUserId( player->m_userId );
			}

			SSessionNames::SSessionName *localPlayer = &m_nameList.m_sessionNames[0];
			m_chatMessagesArray[m_chatMessagesIndex].Set(displayName.c_str(), message->message.c_str(), player == localPlayer, bIsSquaddie);

			CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
			if (pFlashMenu && pFlashMenu->IsMenuActive(CFlashFrontEnd::eFlM_Menu))
			{
				if (IFlashPlayer *pFlashPlayer = pFlashMenu->GetFlash())
				{
					EFlashFrontEndScreens screen = pFlashMenu->GetCurrentMenuScreen();
					if (screen == eFFES_game_lobby)
					{
						m_chatMessagesArray[m_chatMessagesIndex].SendChatMessageToFlash(pFlashPlayer, false);
					}
				}
			}
#endif
		}
	}
	else if(message->conId == CryMatchMakingInvalidConnectionUID)
	{
		if ((m_state == eLS_Game) && g_pGame->GetGameRules())
		{
			SHUDEventWrapper::OnChatMessage( 0, message->teamId, message->message.c_str() );
		}		
	}
	else
	{
		CryLog("[Unknown] %s> %s", (message->teamId==0)?"":"[team] ", message->message.c_str());
	}		
}

void CGameLobby::SendChatMessageToClients()
{
	CRY_ASSERT(m_server);

#ifndef _RELEASE
	CryLog("SERVER SendChatMessageToClients: channel:%d  team:%d, message:%s", m_chatMessageStore.conId.m_uid, m_chatMessageStore.teamId, m_chatMessageStore.message.c_str());
#endif


#if defined(SERVER_CHECKS)
	if(gEnv->bServer)	//Handles the case where we may have ANTI_CHEAT defined in on clients for listen server testing
	{
		if(CAntiCheatManager * pAntiCheatManager = static_cast<CAntiCheatManager*>(g_pGame->GetAntiCheatManager()))
		{
			pAntiCheatManager->ChatMessage(m_chatMessageStore.conId.m_uid, m_chatMessageStore.message.c_str());
		}
	}
#endif

	const int nameSize = m_nameList.Size();
	for (int i=0; i<nameSize; ++i)
	{
		SSessionNames::SSessionName &player = m_nameList.m_sessionNames[i];

		int playerTeam = player.m_teamId;
		if ((m_state == eLS_Game) && g_pGame->GetGameRules())
		{
			IActor *pActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActorByChannelId(player.m_conId.m_uid);
			if (pActor)
			{
				playerTeam = g_pGame->GetGameRules()->GetTeam(pActor->GetEntityId());
			}
		}

		if (m_chatMessageStore.teamId==0 || m_chatMessageStore.teamId==playerTeam)
		{
			if (!gEnv->IsDedicated() && i==0) // Assume the server at this point is 0 - only on non-dedicated
			{
				RecievedChatMessage(&m_chatMessageStore);
			}
			else
			{
				SendPacket(eGUPD_ChatMessage, player.m_conId);
			}
		}
	}
	
	m_chatMessageStore.Clear();
}

#if ENABLE_CHAT_MESSAGES
//static-------------------------------------------------------------------------
void CGameLobby::CmdChatMessage(IConsoleCmdArgs* pCmdArgs)
{
	if (pCmdArgs->GetArg(1))
	{
		CGameLobby* pLobby = g_pGame->GetGameLobby();
		if(pLobby)
		{
			pLobby->SendChatMessage(false, pCmdArgs->GetArg(1));
		}
	}
	else
	{
		CryLog("gl_say : you must provide a message");
	}
}

//static-------------------------------------------------------------------------
void CGameLobby::CmdChatMessageTeam(IConsoleCmdArgs* pCmdArgs)
{
	if (pCmdArgs->GetArg(1))
	{
		CGameLobby* pLobby = g_pGame->GetGameLobby();
		if(pLobby)
		{
			pLobby->SendChatMessage(true, pCmdArgs->GetArg(1));
		}
	}
	else
	{
		CryLog("gl_teamsay : you must provide a message");
	}	
}

//static-------------------------------------------------------------------------
void CGameLobby::SendChatMessageTeamCheckProfanityCallback( CryLobbyTaskID taskID, ECryLobbyError error, const char* pString, bool isProfanity, void* pArg )
{
	CGameLobby* pLobby = g_pGame->GetGameLobby();
	if(pLobby)
	{
		pLobby->SendChatMessageCheckProfanityCallback(true, taskID, error, pString, isProfanity, pArg );
	}
}

//static-------------------------------------------------------------------------
void CGameLobby::SendChatMessageAllCheckProfanityCallback( CryLobbyTaskID taskID, ECryLobbyError error, const char* pString, bool isProfanity, void* pArg )
{
	CGameLobby* pLobby = g_pGame->GetGameLobby();
	if(pLobby)
	{
		pLobby->SendChatMessageCheckProfanityCallback(false, taskID, error, pString, isProfanity, pArg );
	}
}

//-------------------------------------------------------------------------
void CGameLobby::SendChatMessageCheckProfanityCallback( const bool team, CryLobbyTaskID taskID, ECryLobbyError error, const char* pString, bool isProfanity, void* pArg )
{
	CryLog("CGameLobby::SendChatMessageCheckProfanityCallback()");
	INDENT_LOG_DURING_SCOPE();
	m_profanityTask = CryLobbyInvalidTaskID;

	CryLog("Profanity Check returned %s, filtered text: '%s'", isProfanity ? "true" : "false", pString);

	CGameLobby *pGameLobby = g_pGame->GetGameLobby();
	if (pString && pGameLobby)
	{
		if (pGameLobby->IsCurrentlyInSession() && m_nameList.Size()>0)
		{
			SSessionNames::SSessionName &localPlayer = m_nameList.m_sessionNames[0];

#if !defined(DEDICATED_SERVER)
			int teamId = 0;
			if (team)
			{
				teamId = localPlayer.m_teamId;

				if ((m_state == eLS_Game) && g_pGame->GetGameRules())
				{
					IActor *pActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActorByChannelId(localPlayer.m_conId.m_uid);
					if (pActor)
					{
						teamId = g_pGame->GetGameRules()->GetTeam(pActor->GetEntityId());
					}
				}

				if (teamId == 0)
				{
					CryLog("Send team message : not on a team so sending to all");
				}
			}

			pGameLobby->m_chatMessageStore.Set(localPlayer.m_conId, teamId, pString);
#else
			pGameLobby->m_chatMessageStore.Set(CryMatchMakingInvalidConnectionUID, 0, pString);
#endif

			if (pGameLobby->m_chatMessageStore.message.size()>0)
			{
				CryLog("Sending '%s'", pString);
				if (m_server)
				{
					pGameLobby->SendChatMessageToClients();
				}
				else
				{
					pGameLobby->SendPacket(eGUPD_SendChatMessage);
				}
			}
		}
	}
}

//-------------------------------------------------------------------------
void CGameLobby::SendChatMessage(bool team, const char* message)
{
	CryLog("CGameLobby::SendChatMessage()");
	INDENT_LOG_DURING_SCOPE();

	if(m_profanityTask != CryLobbyInvalidTaskID)
	{
		CryLog("CGameLobby::SendChatMessage() :: Can't send chat message still waiting for profanity check to return!");
		return;
	}

	CGameLobby *pGameLobby = g_pGame->GetGameLobby();
	if (message && pGameLobby)
	{
		if (pGameLobby->IsCurrentlyInSession() && m_nameList.Size()>0)
		{
			SSessionNames::SSessionName &localPlayer = m_nameList.m_sessionNames[0];

			const bool isSpectator = m_teamBalancing.IsSpectator(localPlayer.m_conId);

			team = team || isSpectator; //Spectators can only speak to one another.

			int teamId = 0;
			if(isSpectator)
			{
				teamId = LOBBY_SPECTATE_TEAM;
			}
			else if (team)
			{
				teamId = localPlayer.m_teamId;

				if ((m_state == eLS_Game) && g_pGame->GetGameRules())
				{
					IActor *pActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActorByChannelId(localPlayer.m_conId.m_uid);
					if (pActor)
					{
						teamId = g_pGame->GetGameRules()->GetTeam(pActor->GetEntityId());
					}
				}

				if (teamId == 0)
				{
					CryLog("Send team message : not on a team so sending to all");
					team = false;
				}
			}

			CryLobbyCheckProfanityCallback whichFunctor;
			if(team)
			{
				whichFunctor = SendChatMessageTeamCheckProfanityCallback;
			}
			else
			{
				whichFunctor = SendChatMessageAllCheckProfanityCallback;
			}

#if USE_CRYLOBBY_GAMESPY_PROFANITY_FILTER || USE_BLAZE
			// Trigger a task to check the profanity, the callback will actualy send the data is the string isn't profane.
			ICryLobby* pLobby = gEnv->pNetwork->GetLobby();
			ICryLobbyService*	pLobbyService = pLobby->GetLobbyService();
			if ( pLobbyService )
			{
				if( pLobby->GetLobbyServiceType()==eCLS_Online )
				{
					ECryLobbyError	error =	pLobbyService->CheckProfanity( message, &m_profanityTask, whichFunctor, NULL );
					if(error!=eCLE_Success)
					{
						CryLog("Unable to check for profanity in '%s'", message);
					}
				}
				else
				{
					whichFunctor( CryLobbyInvalidTaskID, eCLE_Success, message, false, NULL );
				}
			}
#else
			whichFunctor( CryLobbyInvalidTaskID, eCLE_Success, message, false, NULL );
#endif
		}
	}
}
#endif

//static-------------------------------------------------------------------------
void CGameLobby::CmdStartGame(IConsoleCmdArgs* pCmdArgs)
{
	CGameLobby *pGameLobby = g_pGame->GetGameLobby();
	if (pGameLobby)
	{
		if(pGameLobby->m_server && (pGameLobby->m_state == eLS_Lobby))
		{
			// Check if any players are connected without the required DLC
			const int nameSize = pGameLobby->m_nameList.Size();

			stack_string playersMissingDLC;
			uint32 requiredDLCs = g_pGame->GetDLCManager()->GetRequiredDLCs();
			for (int i=0; i<nameSize; ++i)
			{
				SSessionNames::SSessionName &player = pGameLobby->m_nameList.m_sessionNames[i];
				uint32 loadedDLC = (uint32)player.m_userData[eLUD_LoadedDLCs];
				if (!CDLCManager::MeetsDLCRequirements(requiredDLCs, loadedDLC))
				{
					CryLog("CGameLobby::CmdStartGame: %s does not meet DLC requirements for this game", player.m_name);
					if (!playersMissingDLC.empty())
					{
						playersMissingDLC.append(", ");
					}
					playersMissingDLC.append(player.m_name);
				}
			}
			if (!playersMissingDLC.empty())
			{
				g_pGame->GetWarnings()->AddWarning(pGameLobby->m_DLCServerStartWarningId, pGameLobby, playersMissingDLC.c_str());
			}
			else
			{
				pGameLobby->m_bSkipCountdown = true;
			}
		}
	}
}	

//static-------------------------------------------------------------------------
void CGameLobby::CmdSetMap(IConsoleCmdArgs* pCmdArgs)
{
	CGameLobby *pGameLobby = g_pGame->GetGameLobby();
	if (pGameLobby)
	{
		if(pCmdArgs->GetArgCount() == 2)
		{
			if(!pGameLobby->m_server)
			{
				CryLog("Server only command");
				return;
			}

			const char *gameRules = pGameLobby->GetCurrentGameModeName();

			CryFixedStringT<32> levelName = CGameLobby::GetValidMapForGameRules(pCmdArgs->GetArg(1), gameRules, false);

			if (levelName.empty()==false)
			{
				pGameLobby->SetCurrentLevelName(levelName.c_str());

				if (g_pGame->GetIGameFramework()->StartedGameContext() || g_pGame->GetIGameFramework()->StartingGameContext())
				{
					gEnv->pConsole->ExecuteString("unload", false, true);
					pGameLobby->SetState(eLS_EndSession);

					pGameLobby->m_pendingLevelName = levelName.c_str();
				}
				else
				{
					ICVar *pCVar = gEnv->pConsole->GetCVar("sv_gamerules");
					if (pCVar)
					{
						pCVar->Set(pGameLobby->m_currentGameRules.c_str());
					}

					CryFixedStringT<128> command;
					command.Format("map %s s nb", levelName.c_str());
					gEnv->pConsole->ExecuteString(command.c_str(), false, true);
					pGameLobby->m_taskQueue.AddTask(CLobbyTaskQueue::eST_Update, true);
				}
			}
			else
			{
				//This is a console command, CryLogAlways usage is correct
				CryLogAlways("Failed to find level or level not supported on current gamerules");
			}
		}
		else
		{
			//This is a console command, CryLogAlways usage is correct
			CryLogAlways("Usage: gl_map <mapname>");
		}
	}
}

//-------------------------------------------------------------------------
void CGameLobby::ChangeMap( const char *pMapName )
{
	const char *gameRules = GetCurrentGameModeName();

	CryFixedStringT<32> levelName = CGameLobby::GetValidMapForGameRules(pMapName, gameRules, false);

	if (levelName.empty() == false)
	{
		SetCurrentLevelName(levelName.c_str());
		m_taskQueue.AddTask(CLobbyTaskQueue::eST_Update, true);
	}
}

//static-------------------------------------------------------------------------
void CGameLobby::CmdSetGameRules(IConsoleCmdArgs* pCmdArgs)
{
	CGameLobby *pGameLobby = g_pGame->GetGameLobby();
	if (pGameLobby)
	{
		if(pCmdArgs->GetArgCount() == 2)
		{
			if(!pGameLobby->m_server)
			{
				CryLog("Server only command");
				return;
			}

			CryFixedStringT<32> validGameRules = CGameLobby::GetValidGameRules(pCmdArgs->GetArg(1),false);

			if(validGameRules.empty()==false)
			{
				pGameLobby->m_taskQueue.AddTask(CLobbyTaskQueue::eST_Update, true);
				pGameLobby->GameRulesChanged(validGameRules.c_str());
			}
			else
			{
				//This is a console command, CryLogAlways usage is correct
				CryLogAlways("Failed to find rules");
			}
		}
		else
		{
			//This is a console command, CryLogAlways usage is correct
			CryLogAlways("Usage: gl_GameRules <substr of gamerules>");
		}
	}
}

//-------------------------------------------------------------------------
void CGameLobby::ChangeGameRules( const char *pGameRulesName )
{
	CryFixedStringT<32> validGameRules = CGameLobby::GetValidGameRules(pGameRulesName, false);

	if (validGameRules.empty()==false)
	{
		m_taskQueue.AddTask(CLobbyTaskQueue::eST_Update, true);
		CryLog("Set GameRules '%s'", validGameRules.c_str());
		GameRulesChanged(validGameRules.c_str());
	}
}

//static-------------------------------------------------------------------------
void CGameLobby::CmdVote(IConsoleCmdArgs* pCmdArgs)
{
	CryLog("CGameLobby::CmdVote()");

	if (CGameLobby* gl=g_pGame->GetGameLobby())
	{
		if (gl->m_state == eLS_Lobby)
		{
			if (gl->m_votingEnabled)
			{
				if (gl->m_localVoteStatus == eLVS_notVoted)
				{
					bool  showUsage = true;

					if (pCmdArgs->GetArgCount() == 2)
					{
						if (const char* voteArg=pCmdArgs->GetArg(1))
						{
							if (!stricmp("left", voteArg))
							{
								gl->SetLocalVoteStatus(eLVS_votedLeft);
								CAudioSignalPlayer::JustPlay("Menu_Vote_Left");
								VOTING_DBG_LOG("[tlh] set m_localVoteStatus [5] to eLVS_votedLeft");
							}
							else if (!stricmp("right", voteArg))
							{
								gl->SetLocalVoteStatus(eLVS_votedRight);
								CAudioSignalPlayer::JustPlay("Menu_Vote_Right");
								VOTING_DBG_LOG("[tlh] set m_localVoteStatus [6] to eLVS_votedRight");
							}

							CryLog("gl_Vote: \"%s\" vote cast", voteArg);
						}
					}

					if (showUsage)
					{
						CryLog("Usage: gl_Vote <left/right>");
					}
				}
				else
				{
					CryLog("gl_Vote: can only vote once!");
				}
			}
			else
			{
				CryLog("gl_Vote: voting is not enabled for this lobby session!");
			}
		}
		else
		{
			CryLog("gl_Vote: lobby not in correct state for voting!");
		}
	}
}

//---------------------------------------
void CGameLobby::MatchmakingSessionRoomOwnerChangedCallback( UCryLobbyEventData eventData, void *userParam )
{
	ENSURE_ON_MAIN_THREAD;

	CGameLobby *lobby = static_cast<CGameLobby *>(userParam);
	SCryLobbyRoomOwnerChanged	*pRoomOwnerChangedData = eventData.pRoomOwnerChanged;

	if (lobby->m_currentSession == pRoomOwnerChangedData->m_session)
	{
		uint32 ip = pRoomOwnerChangedData->m_ip;
		uint16 port = pRoomOwnerChangedData->m_port;
		cry_sprintf(lobby->m_joinCommand, sizeof(lobby->m_joinCommand), "connect <session>%08X,%d.%d.%d.%d:%d", pRoomOwnerChangedData->m_session, ((uint8*)&ip)[0], ((uint8*)&ip)[1], ((uint8*)&ip)[2], ((uint8*)&ip)[3], port);
		CryLog("CGameLobby::MatchmakingSessionRoomOwnerChangedCallback() setting join command to %s", lobby->m_joinCommand);
	}
	else
	{
		CryLog("CGameLobby::MatchmakingSessionRoomOwnerChangedCallback() on wrong session, ignoring");
	}
}


//---------------------------------------
void CGameLobby::MatchmakingSessionJoinUserCallback( UCryLobbyEventData eventData, void *userParam )
{
	ENSURE_ON_MAIN_THREAD;

	CGameLobby *lobby = static_cast<CGameLobby *>(userParam);
	if(eventData.pSessionUserData->session == lobby->m_currentSession)
	{
		lobby->InsertUser(&eventData.pSessionUserData->data);
	}
}

//---------------------------------------
void CGameLobby::MatchmakingSessionLeaveUserCallback( UCryLobbyEventData eventData, void *userParam )
{
	ENSURE_ON_MAIN_THREAD;

	CGameLobby *lobby = static_cast<CGameLobby *>(userParam);
	if(eventData.pSessionUserData->session == lobby->m_currentSession)
	{
		lobby->RemoveUser(&eventData.pSessionUserData->data);
	}
}

//---------------------------------------
void CGameLobby::MatchmakingSessionUpdateUserCallback( UCryLobbyEventData eventData, void *userParam )
{
	ENSURE_ON_MAIN_THREAD;

	CGameLobby *lobby = static_cast<CGameLobby *>(userParam);
	if(eventData.pSessionUserData->session == lobby->m_currentSession)
	{
		lobby->UpdateUser(&eventData.pSessionUserData->data);
	}
}

//---------------------------------------
void CGameLobby::MatchmakingLocalUserDataCallback(CryLobbyTaskID taskID, ECryLobbyError error, void* arg)
{
	ENSURE_ON_MAIN_THREAD;

	CGameLobby *pGameLobby = static_cast<CGameLobby*>(arg);
	pGameLobby->NetworkCallbackReceived(taskID, error);
}

//---------------------------------------
void CGameLobby::GameRulesChanged( const char *pGameRules )
{
	CGameRulesModulesManager *pGameRulesModulesManager = CGameRulesModulesManager::GetInstance();

	m_hasValidGameRules = pGameRulesModulesManager->IsValidGameRules(pGameRules);
	if(m_hasValidGameRules)
	{
		bool isTeamGame = pGameRulesModulesManager->UsesLobbyTeamBalancing(pGameRules);
		if (m_isTeamGame != isTeamGame)
		{
			m_isTeamGame = isTeamGame;
			if (!m_isTeamGame)
			{
				CryLog("    GameRulesChanged::ummuting all players Lobby: %p", this);
				MutePlayersOnTeam(0, false);
				MutePlayersOnTeam(1, false);
				MutePlayersOnTeam(2, false);
			}
		}

		ICVar *pCVar = gEnv->pConsole->GetCVar("sv_gamerules");
		if (pCVar)
		{
			pCVar->Set(pGameRules);
		}

		m_currentGameRules = pGameRules;
	}
	CryLog("[CG] CGameLobby::GameRulesChanged() newRules=%s, hasValidRules=%i, isTeamGame=%i Lobby: %p", pGameRules, m_hasValidGameRules?1:0, m_isTeamGame?1:0, this);
}

//------------------------------------------------------------------------
void CGameLobby::GetProgressionInfoByChannel(int channelId, uint8 &rank, uint8 &reincarnations)
{
	CrySessionHandle hdl = m_currentSession;

	if(hdl != CrySessionInvalidHandle)
	{
		SCryMatchMakingConnectionUID temp = gEnv->pNetwork->GetLobby()->GetMatchMaking()->GetConnectionUIDFromGameSessionHandleAndChannelID(hdl, channelId);
		SSessionNames::SSessionName *pPlayer = m_nameList.GetSessionName(temp, true);
		if (pPlayer)
		{
			rank = pPlayer->m_userData[eLUD_Rank];
			reincarnations = pPlayer->GetReincarnations();
		}
	}
}

//------------------------------------------------------------------------
void CGameLobby::GetDogtagInfoByChannel(int channelId, CDogtag::STagInfo &dogtagInfo)
{
	CrySessionHandle hdl = m_currentSession;

	if(hdl != CrySessionInvalidHandle)
	{
		SCryMatchMakingConnectionUID temp = gEnv->pNetwork->GetLobby()->GetMatchMaking()->GetConnectionUIDFromGameSessionHandleAndChannelID(hdl, channelId);
		SSessionNames::SSessionName *pPlayer = m_nameList.GetSessionName(temp, true);
		if (pPlayer)
		{
			GetDogtagInfoBySessionName(pPlayer, dogtagInfo);
		}
		else
		{
			CryLog("CGameLobby::GetDogtagInfoByChannel() failed to find player for channelId %i Lobby: %p", channelId, this);

#ifndef _RELEASE
			if (gl_dummyUserlistTeam0 || gl_dummyUserlistTeam1 || gl_dummyUserlistTeam2)
			{
				sprintf(dogtagInfo.m_ownerName, "Channel%d", channelId);
				CDogtag::SStyle::EEnum style = (CDogtag::SStyle::EEnum)(cry_rand()%(int)CDogtag::SStyle::NUM);
				dogtagInfo.m_currentSkin = cry_rand()%10;
				dogtagInfo.m_currentSkinStyle = style;
			}
#endif
		}
	}
}

//---------------------------------------
void CGameLobby::GetDogtagInfoBySessionName(SSessionNames::SSessionName *pSessionName, CDogtag::STagInfo &dogtagInfo)
{
	if (pSessionName)
	{
		dogtagInfo.m_rank = pSessionName->m_userData[eLUD_Rank];
		uint8 styleAndSpecial = pSessionName->m_userData[eLUD_DogtagStyle];
		dogtagInfo.m_currentSkinStyle = (styleAndSpecial & 0x0F);
		dogtagInfo.m_special = styleAndSpecial >> 4;
		dogtagInfo.m_currentSkin = pSessionName->m_userData[eLUD_DogtagId];
		dogtagInfo.m_reincarnations = pSessionName->GetReincarnations();

		int userIndex = g_pGame->GetExclusiveControllerDeviceIndex();

		CryUserID localUser = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetUserID(userIndex);
		if (localUser.IsValid())
		{
			if (localUser == pSessionName->m_userId)
			{
				dogtagInfo.m_localPlayer = true;
			}
		}

		CryFixedStringT<CLAN_TAG_LENGTH> clanTag;

		pSessionName->GetClanTagName(clanTag);

		cry_strncpy(dogtagInfo.m_ownerName, pSessionName->m_name, sizeof(dogtagInfo.m_ownerName));
		cry_strncpy(dogtagInfo.m_clanName, clanTag.c_str(), sizeof(dogtagInfo.m_clanName));
	}
}

void CGameLobby::GetPlayerNameFromChannelId(int channelId, CryFixedStringT<CRYLOBBY_USER_NAME_LENGTH> &name)
{
	SCryMatchMakingConnectionUID temp = gEnv->pNetwork->GetLobby()->GetMatchMaking()->GetConnectionUIDFromGameSessionHandleAndChannelID(m_currentSession, channelId);
	SSessionNames::SSessionName *pPlayer = m_nameList.GetSessionName(temp, true);
	
	if (pPlayer)
	{
		name = pPlayer->m_name;
	}
}

void CGameLobby::GetClanTagFromChannelId(int channelId, CryFixedStringT<CLAN_TAG_LENGTH> &name)
{
	SCryMatchMakingConnectionUID temp = gEnv->pNetwork->GetLobby()->GetMatchMaking()->GetConnectionUIDFromGameSessionHandleAndChannelID(m_currentSession, channelId);
	SSessionNames::SSessionName *pPlayer = m_nameList.GetSessionName(temp, true);
	if (pPlayer)
	{
		pPlayer->GetClanTagName(name);
	}
}

void CGameLobby::LocalUserDataUpdated()
{
	if (IsCurrentlyInSession())
	{
		m_taskQueue.AddTask(CLobbyTaskQueue::eST_SetLocalUserData, true);
	}
}

//---------------------------------------
bool CGameLobby::IsLocalChannelUser(int channelId)
{
	SSessionNames& snames = m_nameList;
	if( snames.Size() )
	{
		SCryMatchMakingConnectionUID temp = gEnv->pNetwork->GetLobby()->GetMatchMaking()->GetConnectionUIDFromGameSessionHandleAndChannelID(m_currentSession, channelId);
		SSessionNames::SSessionName *pPlayer = snames.GetSessionName(temp, true);
		// Assume local player is sessionName 0, compare the channel id
		if (pPlayer && (pPlayer->m_conId.m_uid == snames.m_sessionNames[0].m_conId.m_uid))
		{
			return true;
		}
	}

	return false;
}

//---------------------------------------
CryUserID CGameLobby::GetLocalUserId( void )
{
	SSessionNames& snames = m_nameList;
	if( snames.Size() )
	{
		return snames.m_sessionNames[0].m_userId;
	}

	return NULL;
}


//---------------------------------------
void CGameLobby::GetLocalUserDisplayName(CryFixedStringT<DISPLAY_NAME_LENGTH> &displayName)
{
#if !defined(_RELEASE)
	if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_namesAsWs)
	{
		displayName = HUD_CVARS_NAMES_AS_WS_WITH_CLAN;
		return;
	}
#endif

	SSessionNames& snames = m_nameList;
	if( snames.Size() )
	{
		SSessionNames::SSessionName& sessionName = snames.m_sessionNames[0];
		sessionName.GetDisplayName(displayName);
	}
}

//---------------------------------------
bool CGameLobby::GetPlayerDisplayNameFromEntity(EntityId entityId, CryFixedStringT<DISPLAY_NAME_LENGTH> &displayName)
{
#if !defined(_RELEASE)
	if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_namesAsWs)
	{
		displayName = HUD_CVARS_NAMES_AS_WS_WITH_CLAN;
		return true;
	}
#endif

	bool bFound = false;

	IGameObject	*pGameObject = gEnv->pGame->GetIGameFramework()->GetGameObject(entityId);
	const int channelId = pGameObject ? pGameObject->GetChannelId() : 0;
	if (channelId)
	{
		bFound = GetPlayerDisplayNameFromChannelId(channelId, displayName);
	}

#if !defined(_RELEASE)
	if (!bFound)
	{
		if (IEntity * pWho = gEnv->pEntitySystem->GetEntity(entityId))
		{
			static IEntityClass* sDummyPlayerClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass("DummyPlayer");
			IEntityClass* pEntityClass = pWho->GetClass();

			if (pEntityClass == sDummyPlayerClass)
			{
				displayName = pWho->GetName();
				return true;
			}
		}
		
		displayName = "ERROR: FAILED NAME LOOK-UP";
	}
#endif
	return bFound;
}


//---------------------------------------
SSessionNames::SSessionName * CGameLobby::GetSessionNameFromChannelId(uint16 channelId)
{
	SSessionNames::SSessionName *pSessionName = NULL;

	CrySessionHandle mySession = m_currentSession;

	ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
	if (pLobby != NULL && mySession != CrySessionInvalidHandle)
	{
		ICryMatchMaking *pMatchmaking = pLobby->GetMatchMaking();
		if (pMatchmaking != NULL)
		{
			SCryMatchMakingConnectionUID conID = pMatchmaking->GetConnectionUIDFromGameSessionHandleAndChannelID(mySession, channelId);

			pSessionName = m_nameList.GetSessionName(conID, false);
		}
	}

	return pSessionName;
}

//---------------------------------------
bool CGameLobby::GetPlayerNickNameFromChannelId(int channelId, CryFixedStringT<DISPLAY_NAME_LENGTH> &displayName)
{
#if !defined(_RELEASE)
	if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_namesAsWs)
	{
		displayName = HUD_CVARS_NAMES_AS_WS;
		return true;
	}
#endif

	displayName = "";

	if(SSessionNames::SSessionName *pSessionName = GetSessionNameFromChannelId(channelId))
	{
		displayName = pSessionName->m_name;
		return true;
	}

	return false;
}

//---------------------------------------
bool CGameLobby::GetPlayerDisplayNameFromChannelId(int channelId, CryFixedStringT<DISPLAY_NAME_LENGTH> &displayName)
{
#if !defined(_RELEASE)
	if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_namesAsWs)
	{
		displayName = HUD_CVARS_NAMES_AS_WS_WITH_CLAN;
		return true;
	}
#endif

	displayName = "";

	if(SSessionNames::SSessionName *pSessionName = GetSessionNameFromChannelId(channelId))
	{
		pSessionName->GetDisplayName(displayName);
		return true;
	}

	return false;
}

//---------------------------------------
bool CGameLobby::CanShowGamercard(CryUserID userId)
{
#if defined(XENON) || defined(PS3)
	if (userId.IsValid())
	{
		ICryLobbyUI *pLobbyUI = gEnv->pNetwork->GetLobby()->GetLobbyUI();
		if (pLobbyUI)
		{
			return true;
		}
	}
#endif

	return false;
}

//---------------------------------------
void CGameLobby::ShowGamercardByUserId(CryUserID userId) 
{
#if defined(XENON) || defined(PS3)
	if (userId.IsValid())
	{
		ICryLobbyUI *pLobbyUI = gEnv->pNetwork->GetLobby()->GetLobbyUI();
		uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
		if (pLobbyUI)
		{
			ECryLobbyError error = pLobbyUI->ShowGamerCard(userIndex, userId, NULL, NULL, NULL);

			if (error != eCLE_Success)
			{
				CryLog("ShowGamerCard : userId %s error %d Lobby: %p", userId.get()->GetGUIDAsString().c_str(), (int)error, this);
			}
		}
	}
	else
	{
		CryLog("ShowGamerCard : Invalid user Id Lobby: %p", this);
	}
#endif
}

//---------------------------------------
int CGameLobby::GetTeamByChannelId( int channelId )
{
	int teamId = 0;

	CrySessionHandle mySession = m_currentSession;

	if ((g_pGameCVars->g_autoAssignTeams != 0) && (m_isTeamGame == true) && (mySession != CrySessionInvalidHandle))
	{
		// For now just assign teams alternately
		ICryMatchMaking* pMatchMaking = NULL;
		if (gEnv->pNetwork)
		{
			ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
			if (pLobby)
			{
				pMatchMaking = pLobby->GetMatchMaking();
				if (pMatchMaking)
				{
					SCryMatchMakingConnectionUID temp = pMatchMaking->GetConnectionUIDFromGameSessionHandleAndChannelID(mySession, channelId);
					int playerIndex = m_nameList.Find(temp);
					if (playerIndex != SSessionNames::k_unableToFind)
					{
						teamId = m_teamBalancing.GetTeamId(m_nameList.m_sessionNames[playerIndex].m_conId);
					}
				}
			}
		}
	}

	return teamId;
}

//---------------------------------------
SCryMatchMakingConnectionUID CGameLobby::GetConnectionUIDFromChannelID(int channelId)
{
	SCryMatchMakingConnectionUID temp;

	CrySessionHandle mySession = m_currentSession;

	ICryMatchMaking* pMatchMaking = NULL;
	if (gEnv->pNetwork && mySession != CrySessionInvalidHandle)
	{
		ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
		if (pLobby)
		{
			pMatchMaking = pLobby->GetMatchMaking();
			if (pMatchMaking)
			{
				temp = pMatchMaking->GetConnectionUIDFromGameSessionHandleAndChannelID(mySession, channelId);
			}
		}
	}

	return temp;
}

//---------------------------------------
CryPing CGameLobby::GetCurrentPingToHost()
{
	if( ICryMatchMaking *pMatchMaking = gEnv->pNetwork->GetLobby()->GetMatchMaking() )
	{
		CryPing ping;
		SCryMatchMakingConnectionUID localUID = m_nameList.m_sessionNames[0].m_conId;
		ECryLobbyError result = pMatchMaking->GetSessionPlayerPing( localUID, &ping );

		if( result == eCLE_Success )
		{
			return ping;
		}	
	}
	return 0;
}

//---------------------------------------
void CGameLobby::UpdatePasswordedGame()
{
	assert(gEnv->IsDedicated());

	bool passworded = false;
	ICVar *pCVar = gEnv->pConsole->GetCVar("sv_password");
	if (pCVar)
	{
		const char* password = pCVar->GetString();
		if(strcmp(password, "") != 0)
		{
			passworded = true;
		}
	}

	SetPasswordedGame(passworded);
}

//---------------------------------------
void CGameLobby::FindGameEnter()
{
	SetMatchmakingGame(true);

	if (gEnv->IsDedicated())
	{
		UpdatePasswordedGame();
	}
	else
	{
		SetPrivateGame(false); // Can't matchmake private games.
	}

	if (gEnv->IsDedicated() && !gEnv->IsClient())
	{
		FindGameCreateGame();
	}
	else
	{
		if (gEnv->IsDedicated() && gEnv->IsClient())
		{
			m_quickMatchGameRules = g_pGameCVars->g_dummyPlayersGameRules->GetString();
			m_quickMatchRanked = g_pGameCVars->g_dummyPlayersRanked != 0;
		}
		m_matchMakeAttempt = 0;
		m_taskQueue.AddTask(CLobbyTaskQueue::eST_MatchMake, true);

		m_sessionUserDataDirty = true;
		m_nameList.m_dirty = true;
	}
}

//---------------------------------------
void CGameLobby::InitGameMatchmaking()
{
	if( m_bMatchmakingSession)
	{
		m_matchMakeAttempt = 0;
	}
}

//---------------------------------------
void CGameLobby::FindGameCreateGame()
{
	//not sure if this remains responsibility of lobby
#ifndef _RELEASE
	if (gl_debugLobbyRejoin)
	{
		++ m_failedSearchCount;
		CryLog("CGameLobby::FindGameCreateGame() didn't find a game, counter = %i", m_failedSearchCount);
		FindGameEnter();
		return;
	}
#endif

	m_taskQueue.AddTask(CLobbyTaskQueue::eST_Create, true);
}

//---------------------------------------
bool CGameLobby::GetConnectionUIDFromUserID( const CryUserID userId, SCryMatchMakingConnectionUID &result ) const
{
	CRY_ASSERT(userId.IsValid());
	if (userId.IsValid())
	{
		const SSessionNames::SSessionName *pPlayer = m_nameList.GetSessionNameByUserId(userId);
		if (pPlayer)
		{
			result = pPlayer->m_conId;
			return true;
		}
	}
	return false;
}

//---------------------------------------
bool CGameLobby::GetUserIDFromConnectionUID( const SCryMatchMakingConnectionUID conId, CryUserID &result )
{
	if (conId != CryMatchMakingInvalidConnectionUID)
	{
		SSessionNames::SSessionName *pPlayer = m_nameList.GetSessionName(conId, true);
		if (pPlayer)
		{
			result = pPlayer->m_userId;
			return true;
		}
	}
	return false;
}

//---------------------------------------
CryFixedStringT<CRYLOBBY_USER_GUID_STRING_LENGTH> CGameLobby::GetGUIDFromActorID(EntityId actorId)
{
	IActor* pActor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(actorId);
	if(pActor)
	{
		CryUserID userId = GetUserIDFromChannelID(pActor->GetChannelId());
		if(userId.IsValid())
		{
			return userId.get()->GetGUIDAsString();
		}
#if defined(_WIN32) && !defined(_RELEASE)
		if(gEnv->pNetwork->GetLobby()->GetLobbyServiceType() == eCLS_LAN)
		{
			if (actorId==gEnv->pGame->GetIGameFramework()->GetClientActorId())
			{
				// HACK - if lobby doesn't know who you are, but you're the local player, return the logged in user name
				// shuold only be needed on lan to allow telemetry to work
				static CryFixedStringT<CRYLOBBY_USER_GUID_STRING_LENGTH> s_nameBuffer;
				const char		*pLocalUser=gEnv->pGame->GetIGameFramework()->GetISystem()->GetUserName();	
				s_nameBuffer.Format("pc_lan_%s", pLocalUser);
				return s_nameBuffer;
			}
		}
#endif
	}

	return "";
}

//---------------------------------------
CryUserID CGameLobby::GetUserIDFromChannelID(int channelId)
{
	CryUserID userId = CryUserInvalidID;

	if (gEnv->pNetwork && gEnv->pNetwork->GetLobby())
	{
		if (ICryMatchMaking* pMatchMaking = gEnv->pNetwork->GetLobby()->GetMatchMaking())
		{
			CrySessionHandle sessionHandle = m_currentSession;
			if (sessionHandle != CrySessionInvalidHandle)
			{
				SCryMatchMakingConnectionUID conId = pMatchMaking->GetConnectionUIDFromGameSessionHandleAndChannelID(sessionHandle, channelId);
				GetUserIDFromConnectionUID(conId, userId);
			}
		}
	}

	return userId;
}

//---------------------------------------
void CGameLobby::MutePlayerByChannelId( int channelId, bool mute, int reason )
{
	CryUserID playerId = GetUserIDFromChannelID(channelId);
	SSessionNames::SSessionName *pPlayer = m_nameList.GetSessionNameByUserId(playerId);
	if (pPlayer)
	{
		MutePlayerBySessionName(pPlayer, mute, reason);
	}
	else
	{
		CryLog("[CG] CGameLobby::MutePlayerByChannelId() failed to find player for channelId %i Lobby: %p", channelId, this);
	}
}

//---------------------------------------
void CGameLobby::MutePlayerBySessionName( SSessionNames::SSessionName *pUser, bool mute, int reason )
{
	if (pUser && pUser->m_userId.IsValid())
	{
		ICryVoice *pCryVoice = gEnv->pNetwork->GetLobby()->GetVoice();
		uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
		if (pCryVoice)
		{
			if (reason & SSessionNames::SSessionName::MUTE_REASON_MANUAL)
			{
				pCryVoice->MuteExternally(userIndex, pUser->m_userId, mute);
			}

			if (mute)
			{
				pUser->m_muted |= reason;
			}
			else
			{
				pUser->m_muted &= ~reason;
			}
			bool shouldBeMuted = (pUser->m_muted != 0);
			//if (isMuted != shouldBeMuted)
			{
				CryLog("[CG] CGameLobby::MutePlayerBySessionName() Setting player '%s' to %s Lobby: %p", pUser->m_name, (shouldBeMuted ? "muted" : "un-muted"), this);
				pCryVoice->Mute(userIndex, pUser->m_userId, shouldBeMuted);
			}
		}
	}
}

//---------------------------------------
void CGameLobby::MutePlayersOnTeam( uint8 teamId, bool mute )
{
	const int numPlayers = m_nameList.Size();
	for (int i = 0; i < numPlayers; ++ i)
	{
		SSessionNames::SSessionName *pPlayer = &m_nameList.m_sessionNames[i];
		if (pPlayer->m_teamId == teamId)
		{
			MutePlayerBySessionName(pPlayer, mute, SSessionNames::SSessionName::MUTE_REASON_WRONG_TEAM);
		}
	}
}

//---------------------------------------
int CGameLobby::GetPlayerMuteReason(CryUserID userId)
{
	int result = 0;

	if (userId.IsValid())
	{
		SSessionNames::SSessionName *pPlayer = m_nameList.GetSessionNameByUserId(userId);
		if (pPlayer)
		{
			result = pPlayer->m_muted;

			ICryVoice *pCryVoice = gEnv->pNetwork->GetLobby()->GetVoice();
			uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
			if (pCryVoice != NULL && pCryVoice->IsMutedExternally(userIndex, userId))
			{
				result |= SSessionNames::SSessionName::MUTE_REASON_MANUAL;
			}
		}
	}

	return result;
}

//---------------------------------------
ELobbyVOIPState CGameLobby::GetVoiceState(int channelId)
{
	ELobbyVOIPState voiceState = eLVS_off;

	CryUserID playerId = GetUserIDFromChannelID(channelId);
	if (playerId.IsValid())
	{
		uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();

		int muteReason = GetPlayerMuteReason(playerId);
		if (muteReason & SSessionNames::SSessionName::MUTE_REASON_WRONG_TEAM)
		{
			voiceState = eLVS_mutedWrongTeam;
		}
		else if (muteReason != 0)
		{
			voiceState = eLVS_muted;
		}
		else
		{
			ICryVoice *pCryVoice = gEnv->pNetwork->GetLobby()->GetVoice();
			if (pCryVoice != NULL && pCryVoice->IsMicrophoneConnected(playerId))
			{
				voiceState = eLVS_on;

				if (pCryVoice->IsSpeaking(userIndex, playerId))
				{
					voiceState = eLVS_speaking;
				}
			}
		}
	}

	return voiceState;
}

//---------------------------------------
void CGameLobby::CycleAutomaticMuting()
{
	int newType = m_autoVOIPMutingType + 1;
	if (newType == (int)eLAVT_end)
	{
		newType = (int)eLAVT_start;
	}

	SetAutomaticMutingState((ELobbyAutomaticVOIPType)newType);
}

void CGameLobby::SetAutomaticMutingStateForPlayer(SSessionNames::SSessionName *pPlayer, ELobbyAutomaticVOIPType newType)
{
	if (!pPlayer)
		return;

	switch (newType)
	{
	case eLAVT_off:
		{
			MutePlayerBySessionName(pPlayer, false, (SSessionNames::SSessionName::MUTE_PLAYER_AUTOMUTE_REASONS));
#if !defined(_RELEASE)
			if(gl_voip_debug)
			{
				CryLog("Trying to un-mute %s Lobby: %p", pPlayer->m_name, this);
			}
#endif
		}
		break;
	case eLAVT_allButParty:
		{
			if (g_pGame->GetSquadManager() && g_pGame->GetSquadManager()->IsSquadMateByUserId(pPlayer->m_userId) == false)
			{
				MutePlayerBySessionName(pPlayer, true, SSessionNames::SSessionName::MUTE_REASON_NOT_IN_SQUAD);
#if !defined(_RELEASE)
				if(gl_voip_debug)
				{
					CryLog("Trying to mute %s Lobby: %p", pPlayer->m_name, this);
				}
#endif
			}
			MutePlayerBySessionName(pPlayer, false, SSessionNames::SSessionName::MUTE_REASON_MUTE_ALL);
		}
		break;
	case eLAVT_all:
		{
			MutePlayerBySessionName(pPlayer, true, SSessionNames::SSessionName::MUTE_REASON_MUTE_ALL);
			MutePlayerBySessionName(pPlayer, false, SSessionNames::SSessionName::MUTE_REASON_NOT_IN_SQUAD);
#if !defined(_RELEASE)
			if(gl_voip_debug)
			{
				CryLog("Trying to mute %s Lobby: %p", pPlayer->m_name, this);
			}
#endif
		}
		break;
	default:
		CRY_ASSERT_MESSAGE(0, "Unknown automatic voice muting type");
		break;
	}

}

void CGameLobby::SetAutomaticMutingState(ELobbyAutomaticVOIPType newType)
{
#if !defined(_RELEASE)
	if(gl_voip_debug)
	{
		CryLog("SetAutomaticMutingState %d -> %d Lobby: %p", (int)m_autoVOIPMutingType, (int)newType, this);

		switch (newType)
		{
		case eLAVT_off:					CryLog("Automatic muting off Lobby: %p", this);												break;
		case eLAVT_allButParty:	CryLog("Automatic muting all but party Lobby: %p", this);							break;
		case eLAVT_all:					CryLog("Automatic muting all Lobby: %p", this);												break;
		default:								CryLog("Unknown automatic muting %d Lobby: %p", (int)newType, this);	break;
		};
	}
#endif
	
	m_autoVOIPMutingType = (ELobbyAutomaticVOIPType)newType;

	const int numPlayers = m_nameList.Size();

	for (int i = 0; i < numPlayers; ++ i)
	{
		SSessionNames::SSessionName *pPlayer = &m_nameList.m_sessionNames[i];
		CryUserID localUser = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetUserID(g_pGame->GetExclusiveControllerDeviceIndex());
		const bool bIsLocalUser =  localUser.IsValid() && pPlayer && (pPlayer->m_userId == localUser);
		if (pPlayer && bIsLocalUser==false)
		{
			SetAutomaticMutingStateForPlayer(pPlayer, m_autoVOIPMutingType);
		}
	}
}

//---------------------------------------
void CGameLobby::MatchmakingSessionStartCallback( CryLobbyTaskID taskID, ECryLobbyError error, void* pArg )
{
	ENSURE_ON_MAIN_THREAD;

	CryLog("[GameLobby] MatchmakingSessionStartCallback %s %d Lobby: %p", error == eCLE_Success ? "succeeded with error" : "failed with error", error, pArg);

	CGameLobby *pGameLobby = static_cast<CGameLobby*>(pArg);
	if (pGameLobby->NetworkCallbackReceived(taskID, error))
	{
		pGameLobby->m_bSessionStarted = true;

		// Tell the IGameSessionHandler
		g_pGame->GetIGameFramework()->GetIGameSessionHandler()->StartSession();

		pGameLobby->SetState(eLS_PreGame);

		CSquadManager *pSquadManager = g_pGame->GetSquadManager();
		if (pSquadManager)
		{
			pSquadManager->OnGameSessionStarted();
		}

#if USE_BLAZE
		pGameLobby->ClearPlayerReports();
#endif
	}
	else if (error != eCLE_TimeOut)
	{
		pGameLobby->SessionStartFailed(error);
	}
}

void CGameLobby::SessionEndCleanup()
{
	m_bSessionStarted = false;

	// Tell the IGameSessionHandler
	IGameFramework* pGameFramework =  g_pGame->GetIGameFramework();
	pGameFramework->GetIGameSessionHandler()->EndSession();

	if (m_state != eLS_Leaving)
	{
		if(m_server)
		{
			SetState(eLS_GameEnded);
		}
		else
		{
			if(!IsQuitting())
			{
				m_sessionCleanedUp = true;
				if(m_clientReadyToReturnToLobby)
				{
					//-- remove the loading screen.
					CFlashFrontEnd *pFFE = g_pGame->GetFlashMenu();
					if(pFFE != NULL && pFFE->IsFlashRenderingDuringLoad())
					{
						pFFE->StopFlashRenderingDuringLoading();
					}

					//-- enable action mapping again, loading screen will have disabled it
					gEnv->pGame->GetIGameFramework()->GetIActionMapManager()->Enable(true);

					gEnv->pConsole->ExecuteString("unload", false, true);
					SetState(eLS_PostGame);
				}
			}
			else
			{
				CryLog("  delaying unload as we are quitting");
			}
		}
	}

	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	if (pSquadManager)
	{
		pSquadManager->OnGameSessionEnded();
	}

#if USE_BLAZE
	//Want to prop our misc stats online after a game session ends
	CPersistantStats::GetInstance()->QueueMiscStatsSave();
#endif
}

//---------------------------------------
void CGameLobby::MatchmakingSessionEndCallback(CryLobbyTaskID taskID, ECryLobbyError error, void* pArg)
{
	ENSURE_ON_MAIN_THREAD;

	CryLog("[GameLobby] MatchmakingSessionEndCallback %s %d Lobby: %p", error == eCLE_Success ? "succeeded with error" : "failed with error", error, pArg);

	CGameLobby *pGameLobby = static_cast<CGameLobby*>(pArg);
	if (pGameLobby->NetworkCallbackReceived(taskID, error))
	{
		pGameLobby->SessionEndCleanup();
	}
	else if (error != eCLE_TimeOut)
	{
		pGameLobby->SessionEndFailed(error);
	}
}

//---------------------------------------
void CGameLobby::SessionStartFailed(ECryLobbyError error)
{
	CryLog ("Session start failed (error=%d)", error);
	INDENT_LOG_DURING_SCOPE();

	LeaveSession(true,false);

	m_bPendingEnable3dFrontEndAssets = true;
}

//---------------------------------------
void CGameLobby::SessionEndFailed(ECryLobbyError error)
{
	CErrorHandling *pErrorHandling = CErrorHandling::GetInstance();
	if (pErrorHandling)
	{
		pErrorHandling->OnNonFatalError(CErrorHandling::eNFE_SessionEndFailed, true);
	}

	// Failed to do a session end - this is a disconnect case so we need to reset the flags (and do the same for the squad)
	m_bSessionStarted = false;
	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	if (pSquadManager)
	{
		pSquadManager->OnGameSessionEnded();
	}
}

//-------------------------------------------------------------------------
IHostMigrationEventListener::EHostMigrationReturn CGameLobby::OnInitiate( SHostMigrationInfo& hostMigrationInfo, HMStateType& state )
{
	if (hostMigrationInfo.m_session == m_currentSession)
	{
#ifndef _RELEASE
		m_migrationStarted = true;
#endif

		// Track last migration with timestamp
		m_lastMigrationTimeStamp = gEnv->pTimer->GetFrameStartTime().GetSeconds();
		++m_totalNumMigrations;
	}

	if (!hostMigrationInfo.ShouldMigrateNub())
	{
		return IHostMigrationEventListener::Listener_Done;
	}

	if (GetState()!=eLS_Game)
	{
		CryLogAlways("[Host Migration][GameLobby]Not in game state - unable to proceed with host migration!");
		return IHostMigrationEventListener::Listener_Terminate;
	}

	return IHostMigrationEventListener::Listener_Done;
}

//---------------------------------------
IHostMigrationEventListener::EHostMigrationReturn CGameLobby::OnDemoteToClient(SHostMigrationInfo& hostMigrationInfo, HMStateType& state)
{
	if (hostMigrationInfo.m_session == m_currentSession)
	{

		m_server = false;
		m_connectedToDedicatedServer = false;
		CryLog("CGameLobby::OnDemoteToClient() isNewServer=false Lobby: %p", this);
	}

	return IHostMigrationEventListener::Listener_Done;
}

//---------------------------------------
IHostMigrationEventListener::EHostMigrationReturn CGameLobby::OnPromoteToServer(SHostMigrationInfo& hostMigrationInfo, HMStateType& state)
{
	if (hostMigrationInfo.m_session == m_currentSession)
	{
		m_server = true;
		m_connectedToDedicatedServer = false;
		CryLog("CGameLobby::OnPromoteToServer() isNewServer=true Lobby: %p", this);

		// Mark all connections as fully connected
		SSessionNames &names = m_nameList;
		// Remove all placeholder entries, if we don't know about the player at this point, they aren't
		// going to manage the migration
		RemoveBlankNameEntries();
		const int numNames = names.Size();
		for (int i = 0; i < numNames; ++ i)
		{
			names.m_sessionNames[i].m_bFullyConnected = true;
		}

		CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
		if (pPlaylistManager)
		{
			pPlaylistManager->OnPromoteToServer();
		}

		m_bHasReceivedVoteOptions = false;
	}

	return IHostMigrationEventListener::Listener_Done;
}

//---------------------------------------
IHostMigrationEventListener::EHostMigrationReturn CGameLobby::OnFinalise( SHostMigrationInfo& hostMigrationInfo, HMStateType& state )
{
	if (hostMigrationInfo.m_session != m_currentSession)
	{
		return IHostMigrationEventListener::Listener_Done;
	}

	const bool isNewServer = hostMigrationInfo.IsNewHost();
	CryLog("CGameLobby::OnFinalise() isNewServer=%s Lobby: %p", isNewServer ? "true" : "false", this);
	CryLog("  numPlayers=%i", m_nameList.Size());

	ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
	if (pLobby)
	{
		ICryMatchMaking *pMatchmaking = pLobby->GetMatchMaking();
		if (pMatchmaking)
		{
			CrySessionID sessionId = pMatchmaking->SessionGetCrySessionIDFromCrySessionHandle(m_currentSession);
			SetCurrentId(sessionId, true, true);
			InformSquadManagerOfSessionId();
		}
	}

	if (isNewServer)
	{
		if (m_bSessionStarted)
		{
			SendPacket(eGUPD_LobbyGameHasStarted);
		}

		m_lastActiveStatus = GetActiveStatus(m_state);
		m_taskQueue.AddTask(CLobbyTaskQueue::eST_Migrate, false);
		m_taskQueue.AddTask(CLobbyTaskQueue::eST_Update, true);

#if !defined(_RELEASE)
		if (gl_debugForceLobbyMigrations)
		{
			gEnv->pConsole->GetCVar("net_hostHintingActiveConnectionsOverride")->Set(1);
			CryLog("  setting net_hostHintingActiveConnectionsOverride to 1");
			m_timeTillCallToEnsureBestHost = gl_debugForceLobbyMigrationsTimer;
		}
#endif
	}
#if !defined(_RELEASE)
	else
	{
		if (gl_debugForceLobbyMigrations)
		{
			int numConnections = (int) (gEnv->pTimer->GetAsyncTime().GetMilliSecondsAsInt64() % 127);
			numConnections = numConnections + 2;
			CryLog("  setting net_hostHintingActiveConnectionsOverride to %i", numConnections);
			gEnv->pConsole->GetCVar("net_hostHintingActiveConnectionsOverride")->Set(numConnections);
		}
	}
#endif

	if (m_state == eLS_Lobby)
	{
		if (!m_bMatchmakingSession)
		{
			CFlashFrontEnd *pFrontEnd = g_pGame->GetFlashMenu();
			if (pFrontEnd)
			{
				if (pFrontEnd->GetCurrentMenuScreen() == eFFES_game_lobby)
				{
					pFrontEnd->RefreshCurrentScreen();
				}
			}
		}
	}

	return IHostMigrationEventListener::Listener_Done;
}

//---------------------------------------
bool CGameLobby::OnWarningReturn(THUDWarningId id, const char* returnValue)
{
	if (id == m_DLCServerStartWarningId)
	{
		if(stricmp(returnValue, "yes")==0)
		{
			// Start the server
			m_bSkipCountdown = true;
		}
	}
	else if(id == g_pGame->GetWarnings()->GetWarningId("ServerListPassword"))
	{
		if (returnValue && returnValue[0] && strcmp(returnValue, "*cancel*"))
		{
			ICVar *pCVar = gEnv->pConsole->GetCVar("sv_password");
			if (pCVar)
			{
				pCVar->Set(returnValue);
			}

			JoinServer(m_pendingConnectSessionId, NULL, true);
		}
	}
	else if (id == g_pGame->GetWarnings()->GetWarningId("NoServersFound"))
	{
		if (returnValue)
		{
			if (!stricmp(returnValue, "retry"))
			{
				CryLog("retrying");
				StartFindGame();
			}
			else if (!stricmp(returnValue, "cancel"))
			{
				CMPMenuHub *pMPMenuHub = CMPMenuHub::GetMPMenuHub();
				if (pMPMenuHub)
				{
					pMPMenuHub->GoToCurrentLobbyServiceScreen();
				}
			}
		}
	}
	else if (id == g_pGame->GetWarnings()->GetWarningId("SessionQueue"))
	{
		if (returnValue && !stricmp(returnValue, "cancel"))
		{
			ICrysis3MatchMaking *pC3MatchMaking = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby()->GetCrysis3MatchMaking();
			m_bRequestedLeaveQueue = true;
			m_bJoiningByPlaygroup = false;
			pC3MatchMaking->LeaveGameQueue();

			CSquadManager *pSquadManager = g_pGame->GetSquadManager();
			CryLog("CGameLobby::OnWarningReturn() leaving game queue, haveSquadMates=%s, inCharge=%s", pSquadManager && pSquadManager->HaveSquadMates() ? "true": "false", pSquadManager && pSquadManager->InCharge() ? "true" : "false");

			if (pSquadManager && pSquadManager->HaveSquadMates() && !pSquadManager->InCharge())
			{
				pSquadManager->RequestLeaveSquad();
			}
		}
	}
	return true;
}

//---------------------------------------
void CGameLobby::OnWarningRemoved(THUDWarningId id)
{
}

//---------------------------------------
void CGameLobby::OnOptionsChanged()
{
	if (m_server && (m_state != eLS_Leaving))
	{
		SendPacket(eGUPD_SetGameVariant);
		m_nameList.m_dirty = true;		// Options may have changed the names list, need to update it
		m_bReceivedGameVariant = true;
		const bool spectatorsAllowed = g_pGameCVars->g_allowSpectators == 1;
		if(m_bSpectatorsAllowed != spectatorsAllowed)
		{
			m_bSpectatorsAllowed = spectatorsAllowed;
			m_taskQueue.AddTask(CLobbyTaskQueue::eST_Update, true);

			if(!gEnv->IsDedicated() && !spectatorsAllowed && m_nameList.m_sessionNames[0].m_userData[eLUD_Spectator])
			{
				g_pGameCVars->g_spectatorOnly = 0;
				m_taskQueue.AddTask(CLobbyTaskQueue::eST_SetLocalUserData, true);
			}
		}
	}
}

//---------------------------------------
void CGameLobby::SetLobbyService(ECryLobbyService lobbyService)
{
	if ((lobbyService != eCLS_Online) && (lobbyService != eCLS_LAN))
	{
		GameWarning("Unknown lobby service %d expecting eCLS_Online or eCLS_LAN", (int)(lobbyService));
		return;
	}
#if USE_BLAZE
		//with blaze squads don't need multiple sessions to be supported
	const bool enableSquads = (lobbyService == eCLS_Online );
#else
	const bool enableSquads = gEnv->pNetwork->GetLobby()->GetLobbyServiceFlag( lobbyService, eCLSF_AllowMultipleSessions );
#endif

	g_pGame->GetSquadManager()->Enable( enableSquads, true );

	gEnv->pNetwork->GetLobby()->SetLobbyService(lobbyService);
}

//---------------------------------------
void CGameLobby::UpdateVotingInfoFlashInfo()
{
	CryLog("CGameLobby::UpdateVotingInfoFlashInfo()");

#ifndef _RELEASE
	m_votingFlashInfo.tmpWatchInfoIsSet = false;
#endif

	if (m_votingEnabled)
	{
		m_votingFlashInfo.leftNumVotes = m_leftVoteChoice.m_numVotes;
		m_votingFlashInfo.rightNumVotes = m_rightVoteChoice.m_numVotes;

		m_votingFlashInfo.votingClosed = m_votingClosed;
		m_votingFlashInfo.votingDrawn = (m_leftVoteChoice.m_numVotes == m_rightVoteChoice.m_numVotes);
		m_votingFlashInfo.leftWins = m_leftWinsVotes;

		m_votingFlashInfo.localHasCandidates = (m_localVoteStatus != eLVS_awaitingCandidates);
		m_votingFlashInfo.localHasVoted = ((m_localVoteStatus == eLVS_votedLeft) || (m_localVoteStatus == eLVS_votedRight));
		m_votingFlashInfo.localVotedLeft = (m_localVoteStatus == eLVS_votedLeft);


		// Vote status message
		m_votingFlashInfo.votingStatusMessage.clear();
		if (m_votingFlashInfo.localHasCandidates)
		{
			if (m_votingFlashInfo.votingClosed)
			{
				const char* winningMapName = m_votingFlashInfo.leftWins ? m_votingCandidatesFlashInfo.leftLevelName.c_str() : m_votingCandidatesFlashInfo.rightLevelName.c_str();
				if (m_votingFlashInfo.votingDrawn)
				{
					m_votingFlashInfo.votingStatusMessage = CHUDUtils::LocalizeString("@ui_menu_gamelobby_vote_draw_winner", winningMapName);
				}
				else
				{
					m_votingFlashInfo.votingStatusMessage = CHUDUtils::LocalizeString("@ui_menu_gamelobby_vote_winner", winningMapName);
				}
			}
			else
			{
				if (m_votingFlashInfo.localHasVoted)
				{
					const char* votedMapName = m_votingFlashInfo.localVotedLeft ? m_votingCandidatesFlashInfo.leftLevelName.c_str() : m_votingCandidatesFlashInfo.rightLevelName.c_str();
					m_votingFlashInfo.votingStatusMessage = CHUDUtils::LocalizeString("@ui_menu_gamelobby_voted", votedMapName);
				}
				else
				{
					m_votingFlashInfo.votingStatusMessage = CHUDUtils::LocalizeString("@ui_menu_gamelobby_vote_now");
				}
			}
		}

		m_sessionUserDataDirty = true;

#ifndef _RELEASE
		m_votingFlashInfo.tmpWatchInfoIsSet = true;
#endif
	}
}

//---------------------------------------
void CGameLobby::UpdateVotingCandidatesFlashInfo()
{
	CryLog("CGameLobby::UpdateVotingCandidatesFlashInfo()");

#ifndef _RELEASE
	m_votingCandidatesFlashInfo.tmpWatchInfoIsSet = false;
#endif

	// Collect left choice info
	m_votingCandidatesFlashInfo.leftLevelMapPath = m_leftVoteChoice.m_levelName.c_str();
	m_votingCandidatesFlashInfo.leftRulesName.Format("@ui_rules_%s", m_leftVoteChoice.m_gameRules.c_str());

	m_votingCandidatesFlashInfo.leftLevelName = PathUtil::GetFileName(m_votingCandidatesFlashInfo.leftLevelMapPath.c_str()).c_str();
	m_votingCandidatesFlashInfo.leftLevelName = g_pGame->GetMappedLevelName(m_votingCandidatesFlashInfo.leftLevelName.c_str());

	// Collect right choice info
	m_votingCandidatesFlashInfo.rightLevelMapPath = m_rightVoteChoice.m_levelName.c_str();
	m_votingCandidatesFlashInfo.rightRulesName.Format("@ui_rules_%s", m_rightVoteChoice.m_gameRules.c_str());

	m_votingCandidatesFlashInfo.rightLevelName = PathUtil::GetFileName(m_votingCandidatesFlashInfo.rightLevelMapPath.c_str()).c_str();
	m_votingCandidatesFlashInfo.rightLevelName = g_pGame->GetMappedLevelName(m_votingCandidatesFlashInfo.rightLevelName.c_str());

	CFlashFrontEnd * pFrontEnd = g_pGame->GetFlashMenu();
	if (pFrontEnd)
	{
		pFrontEnd->GetImageName(m_votingCandidatesFlashInfo.leftLevelMapPath, &m_votingCandidatesFlashInfo.leftLevelImage, CFlashFrontEnd::eLSI_Preview);
		pFrontEnd->GetImageName(m_votingCandidatesFlashInfo.rightLevelMapPath, &m_votingCandidatesFlashInfo.rightLevelImage, CFlashFrontEnd::eLSI_Preview);
	}

	m_sessionUserDataDirty = true;

#ifndef _RELEASE
	m_votingCandidatesFlashInfo.tmpWatchInfoIsSet = true;
#endif
}

//---------------------------------------
void CGameLobby::SetLobbyTaskId( CryLobbyTaskID taskId )
{
	CryLog("CGameLobby::SetLobbyTaskId() this=%p, taskId=%u", this, taskId);
	m_currentTaskId = taskId;
}

//---------------------------------------
void CGameLobby::SetMatchmakingGame( bool bMatchmakingGame )
{
	CryLog("CGameLobby::SetMatchmakingGame() this=%p, bMatchmakingGame=%s", this, bMatchmakingGame ? "TRUE" : "FALSE");
	m_bMatchmakingSession = bMatchmakingGame;
}

//---------------------------------------
void CGameLobby::InformSquadManagerOfSessionId()
{
	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	if (m_currentSessionId == CrySessionInvalidID)
	{
		pSquadManager->GameSessionIdChanged(CSquadManager::eGSC_LeftSession, m_currentSessionId);
	}
	else
	{
		if (m_bMigratedSession)
		{
			pSquadManager->GameSessionIdChanged(CSquadManager::eGSC_LobbyMigrated, m_currentSessionId);
		}
		else
		{
			pSquadManager->GameSessionIdChanged(CSquadManager::eGSC_JoinedNewSession, m_currentSessionId);
		}
	}
}

//---------------------------------------
// [static]
THUDWarningId CGameLobby::ShowErrorDialog(const ECryLobbyError error, const char* pDialogName, const char* pDialogParam, IGameWarningsListener* pWarningsListener)
{
	CryLog("CGameLobby::ShowErrorDialog(), error=%d, pDialogName='%s', pDialogParam='%s' pWarningsListener=0x%p", error, pDialogName, pDialogParam, pWarningsListener);
	if (!gEnv->bMultiplayer)
	{
		CryLog("  in SP, ignoring error");
		return 0;
	}

	CRY_ASSERT_MESSAGE((!pDialogParam || pDialogName), "A custom dialog param should only be provided if a custom dialog name is also provided.");

	CryFixedStringT<32>  name;
	CryFixedStringT<32>  param;

	CErrorHandling *pErrorHandling = CErrorHandling::GetInstance();
	bool handled = false;

	switch (error)
	{
	case eCLE_InternalError:
		{
			if (pDialogName)
			{
				name = pDialogName;

				if (pDialogParam)
				{
					param = pDialogParam;
				}
				else
				{
					param.Format("@ui_menu_lobby_internal_error");
				}
			}
			else
			{
				name = "LobbyInternalError";
			}

			break;
		}
	case eCLE_WrongVersion:
		if (CPatchPakManager *pPatchPakManager = g_pGame->GetPatchPakManager())
		{
			CryLog("CGameLobby::ShowErrorDialog() error=eCLE_WrongVersion. Letting the patchpakmanager deal with this so we can issue the correct warning");
			pPatchPakManager->VersionMismatchErrorOccurred();
			return 0; // currently the returned warningId isn't even used by any callers
		}
		else
		{
			name = "WrongVersion";
		}
		break;
	case eCLE_SessionFull:
		name = "LobbyError";
		param = "@ui_menu_disconnect_error_4";
		break;
	case eCLE_RequiresInvite:
		name = "LobbyError";
		param = "@ui_menu_invite_required";
		break;
	case eCLE_Banned:
		name = "LobbyError";
		param = "@ui_server_kicked_localban_msg";
		break;
	case eCLE_GlobalBan:
		name = "LobbyError";
		param = "@ui_server_kicked_globalban_msg";
		break;
#ifdef _RELEASE	
	case eCLE_InvalidRequest:
		// DT-20156 Do not want to show any invalid request warning dialogue's in release
		return 0;
		break;
#endif
	default:
		{
			bool  generateParam = false;

			if (pDialogName)
			{
				name = pDialogName;

				if (pDialogParam)
				{
					param = pDialogParam;
				}
				else
				{
					generateParam = true;
				}
			}
			else
			{
				name = "LobbyError";
				generateParam = true;
			}

			if (generateParam)
			{
				param.Format("@ui_menu_lobby_error_%d", (int)error);
			}

			break;
		}
	}

	if (handled)
		CryLog(" > handled warning (name='%s', param='%s'), no need to show now.", name.c_str(), param.c_str());
	else
		CryLog(" > trying to show warning (name='%s', param='%s')", name.c_str(), param.c_str());

	bool showError = !handled;

	if(!CGameLobby::IsSignInError(error))
	{
		CGameLobbyManager *pGameLobbyManager = g_pGame->GetGameLobbyManager();
		showError = !pGameLobbyManager || pGameLobbyManager->IsCableConnected(); // if cable is not connected, far worse has happened
		CryLog(" > isn't a sign in error so setting showError to %d", showError);
	}

#ifndef _RELEASE
	// Ignore errors when doing autotesting
	ICVar* pAutoTest = gEnv->pConsole->GetCVar("autotest_enabled");
	if(pAutoTest != NULL && pAutoTest->GetIVal())
	{
		showError = false;
	}
#endif

	if(showError)
	{
		CryLog("   > showing warning directly though Warning Manager");
		g_pGame->GetWarnings()->AddWarning(name, param, pWarningsListener);
	}

	return g_pGame->GetWarnings()->GetWarningId(name.c_str());
}

bool CGameLobby::IsSignInError(ECryLobbyError error)
{
	bool isSignInError = false;

	switch(error)
	{
		case eCLE_UserNotSignedIn:
		case eCLE_NoOnlineAccount:
		case eCLE_InsufficientPrivileges:
		case eCLE_AgeRestricted:
			isSignInError = true;
			break;

		default:
			break;
	}

	return isSignInError;
}

//----------------------------------------------------------------------
void CGameLobby::LeaveSession(bool clearPendingTasks, bool bWasUserInitiated)
{
  CryLog("CGameLobby::LeaveSession() lobby:%p cancelling %d clearPendingTasks %d, wasUserInitiated %d", this, m_bCancelling, clearPendingTasks, bWasUserInitiated);
  INDENT_LOG_DURING_SCOPE();

	if(m_bCancelling)
	{
	  // need to make sure that any tasks added to the list since entering
	  // the new session are removed, the only ones we want left are the task in progress
	  // and the session delete
	  CancelSessionInit();
		return;
	}

	ICVar *pCVar = gEnv->pConsole->GetCVar("sv_password");
	if (pCVar != NULL && ((pCVar->GetFlags() & VF_WASINCONFIG) == 0))
	{
		pCVar->Set("");
	}

	IGameFramework *pFramework = g_pGame->GetIGameFramework();
	if (pFramework->StartedGameContext() || pFramework->StartingGameContext())
	{
		gEnv->pConsole->ExecuteString("unload", false, true);
		gEnv->pConsole->ExecuteString("disconnectchannel", false, true);

		if (!gEnv->IsDedicated())
		{
			AbortLoading();
		}

		TerminateHostMigration();
	}

	// Clear stored challenge display
	CChallengeManager* pChallengeMgr = g_pGame->GetChallengeManager(); 
	if(pChallengeMgr)
	{
		pChallengeMgr->UIClearShownChallenges();
	}

	if ((m_currentSession != CrySessionInvalidHandle) && (m_state != eLS_Leaving))
	{
		if (clearPendingTasks)
		{
			CancelAllLobbyTasks();
		}

#if ENABLE_CHAT_MESSAGES
		ClearChatMessages();

		CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
		if (pFlashMenu && pFlashMenu->IsMenuActive(CFlashFrontEnd::eFlM_Menu))
		{
			if (IFlashPlayer *pFlashPlayer = pFlashMenu->GetFlash())
			{
				EFlashFrontEndScreens screen = pFlashMenu->GetCurrentMenuScreen();
				if (screen == eFFES_game_lobby)
				{
					pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("ClearChatMessages"));
				}
			}
		}
#endif

		// Clear last match results display
		CFlashFrontEnd *flashMenu = g_pGame->GetFlashMenu();
		CMPMenuHub *mpMenuHub = flashMenu ? flashMenu->GetMPMenu() : NULL;
		CUIScoreboard *scoreboard = mpMenuHub ? mpMenuHub->GetScoreboardUI() : NULL;
		if (scoreboard)
		{
			scoreboard->ClearLastMatchResults();
		}

		CryLog("  setting state eLS_Leaving");
		SetState(eLS_Leaving);
	}
	else if (m_state == eLS_Leaving)
	{
		CryLog("  already in eLS_Leaving state");
		m_taskQueue.ClearNonVitalTasks();
	}
	else if (m_state == eLS_None)
	{
		CryLog("  already in eLS_None state");
	}
	else if (m_state == eLS_Initializing)
	{
		CryLog("  currently initializing, cancel session init");
		CancelSessionInit();
	}
	else
	{
		CRY_ASSERT(m_state == eLS_FindGame);
		CryLog("  not in a session but we're not in eLS_Leaving or eLS_None states, state=%u", m_state);
		CancelAllLobbyTasks();
		SetState(eLS_None);
	}

	CFlashFrontEnd *menu = g_pGame->GetFlashMenu();
	CMPMenuHub *mpMenuHub = menu ? menu->GetMPMenu() : NULL;
	if (mpMenuHub != NULL && mpMenuHub->IsLoadingDialogVisible())
	{
		mpMenuHub->HideLoadingDialog("JoinSession");
	}

#if defined(DEDICATED_SERVER)
	if (!bWasUserInitiated)
	{
		CryLogAlways("We've lost our session, bailing");
		gEnv->pConsole->ExecuteString("quit", false, true);
	}
#endif
}

//----------------------------------------------------------------------
void CGameLobby::StartFindGame()
{
	if (m_state != eLS_None)
	{
		LeaveSession(false, true);
	}
	else
	{
		if( m_bMatchmakingSession )
		{
			// Tell the playlist activity tracker we've joined the playlist
			if( CPlaylistActivityTracker* pTracker = g_pGame->GetPlaylistActivityTracker() )
			{
				pTracker->SetState( CPlaylistActivityTracker::eATS_OnPlaylist );
			}
		}
	}
	m_taskQueue.AddTask(CLobbyTaskQueue::eST_FindGame, true);

	// new quick match, starting from a clean slate
	// so clear the bad servers list too
	ClearBadServers();

	CPersistantStats *pStats = g_pGame->GetPersistantStats();
	if (pStats)
	{
		pStats->OnEnterFindGame();
	}
}

//----------------------------------------------------------------------
void CGameLobby::TaskStartedCallback( CLobbyTaskQueue::ESessionTask task, void *pArg )
{
	ENSURE_ON_MAIN_THREAD;

	CryLog("CGameLobby::TaskStartedCallback() task=%u, lobby=%p", task, pArg);
	INDENT_LOG_DURING_SCOPE();

	CGameLobby *pGameLobby = static_cast<CGameLobby*>(pArg);
	CRY_ASSERT(pGameLobby);
	if (pGameLobby)
	{
		CRY_ASSERT(pGameLobby->m_currentTaskId == CryLobbyInvalidTaskID);

		ECryLobbyError result = eCLE_ServiceNotSupported;
		CryLobbyTaskID taskId = CryLobbyInvalidTaskID;
		bool bMatchMakingTaskStarted = false;
		bool bRestartTask = false;

		ICryLobby *pCryLobby = gEnv->pNetwork->GetLobby();
		if (pCryLobby)
		{
			ICryMatchMaking *pMatchMaking = pCryLobby->GetMatchMaking();
			if (pMatchMaking)
			{
				switch (task)
				{
				case CLobbyTaskQueue::eST_Create:
					{
#if !defined(PURE_CLIENT)
						result = pGameLobby->DoCreateSession(pMatchMaking, taskId);
						bMatchMakingTaskStarted = true;
#endif
					}
					break;
				case CLobbyTaskQueue::eST_Migrate:
					{
						if(pGameLobby->m_currentSession != CrySessionInvalidHandle)
						{
							result = pGameLobby->DoMigrateSession(pMatchMaking, taskId);
							bMatchMakingTaskStarted = true;
						}
					}
					break;
				case CLobbyTaskQueue::eST_Join:
					{
						if (pGameLobby->m_pendingConnectSessionId != CrySessionInvalidID)
						{
							bool bAlreadyInSession = GameNetworkUtils::CompareCrySessionId(pGameLobby->m_currentSessionId, pGameLobby->m_pendingConnectSessionId);
							if (bAlreadyInSession == false)
							{
								result = pGameLobby->DoJoinServer(pMatchMaking, taskId);
								bMatchMakingTaskStarted = true;
							}
							else
							{
								CryLog("  task not started, already in correct session");
							}
						}
						else
						{
							CryLog("  task not started, invalid target sessionId");
						}
					}
					break;
				case CLobbyTaskQueue::eST_Delete:
					{
						if(pGameLobby->m_currentSession != CrySessionInvalidHandle)
						{
							result = pGameLobby->DoDeleteSession(pMatchMaking, taskId);
							bMatchMakingTaskStarted = true;
						}
						else
						{
							if (pGameLobby->m_bCancelling)
							{
								CryLog("CGameLobby::eST_Delete no session, resetting m_bCancelling");
								pGameLobby->m_bCancelling = false;
							}
						}
					}
					break;
				case CLobbyTaskQueue::eST_SetLocalUserData:
					{
						if(pGameLobby->m_currentSession != CrySessionInvalidHandle)
						{
							if (!gEnv->IsDedicated() || !pGameLobby->m_server)
							{
								result = pGameLobby->DoUpdateLocalUserData(pMatchMaking, taskId);
								bMatchMakingTaskStarted = true;
							}
						}
					}
					break;
				case CLobbyTaskQueue::eST_SessionStart:
					{
						if(pGameLobby->m_currentSession != CrySessionInvalidHandle)
						{
							result = pGameLobby->DoStartSession(pMatchMaking, taskId, bMatchMakingTaskStarted);
						}
					}
					break;
				case CLobbyTaskQueue::eST_SessionEnd:
					{
						if(pGameLobby->m_currentSession != CrySessionInvalidHandle)
						{
							result = pGameLobby->DoEndSession(pMatchMaking, taskId);
							bMatchMakingTaskStarted = true;
						}
					}
					break;
				case CLobbyTaskQueue::eST_Query:
					{
						if(pGameLobby->m_currentSession != CrySessionInvalidHandle)
						{
							result = pGameLobby->DoQuerySession(pMatchMaking, taskId);
							bMatchMakingTaskStarted = true;
						}
					}
					break;
				case CLobbyTaskQueue::eST_Update:
					{
						if (pGameLobby->m_server && (pGameLobby->m_currentSession != CrySessionInvalidHandle))
						{
							eHostMigrationState hostMigrationState = eHMS_Unknown;
							ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
							if (pLobby)
							{
								ICryMatchMaking *pMatchmaking = pLobby->GetMatchMaking();
								if (pMatchmaking)
								{
									hostMigrationState = pMatchmaking->GetSessionHostMigrationState(pGameLobby->m_currentSession);
								}
							}

							if (hostMigrationState == eHMS_Idle)
							{
								result = pGameLobby->DoUpdateSession(pMatchMaking, taskId);
								bMatchMakingTaskStarted = true;
							}
							else if (hostMigrationState == eHMS_Finalise)
							{
								// We add an Update task during OnFinalise callback but we can't run it until the migration has
								// fully completed, delay the start until we're ready
								CryLog("  can't do eST_Update yet as we're mid-migration");
								bRestartTask = true;
							}
						}
					}
					break;
				case CLobbyTaskQueue::eST_EnsureBestHost:
					{
						if(pGameLobby->m_currentSession != CrySessionInvalidHandle)
						{
							if (pGameLobby->ShouldCheckForBestHost())
							{
								result = pGameLobby->DoEnsureBestHost(pMatchMaking, taskId);
								bMatchMakingTaskStarted = true;
							}
#if !defined(_RELEASE)
							else
							{
								if (gl_debugForceLobbyMigrations)
								{
									pGameLobby->m_timeTillCallToEnsureBestHost = gl_debugForceLobbyMigrationsTimer;
								}
							}
#endif
						}
					}
					break;
				case CLobbyTaskQueue::eST_FindGame:
					{
						if (gEnv->IsDedicated() && (gEnv->pLobby->GetLobbyServiceType() == eCLS_Online) && (g_pGame->GetLoginManager()->GetOnlineState(g_pGame->GetExclusiveControllerDeviceIndex()) != eOS_SignedIn))
						{
							bRestartTask = true;
						}
						else
						{
							pGameLobby->SetState(eLS_FindGame);
						}
					}
					break;
				case CLobbyTaskQueue::eST_TerminateHostHinting:
					{
						if(pGameLobby->m_currentSession != CrySessionInvalidHandle)
						{
							result = pGameLobby->DoTerminateHostHintingForGroup(pMatchMaking, taskId, bMatchMakingTaskStarted);
						}
					}
					break;
				case CLobbyTaskQueue::eST_SessionSetLocalFlags:
					{
						if(pGameLobby->m_currentSession != CrySessionInvalidHandle)
						{
							result = pGameLobby->DoSessionSetLocalFlags(pMatchMaking, taskId);
							bMatchMakingTaskStarted = true;
						}
					}
					break;
				case CLobbyTaskQueue::eST_StartGameContext:
					{
						pGameLobby->StartGame();
					}
					break;
#if USE_BLAZE_PC
				case CLobbyTaskQueue::eST_SessionRequestDetailedInfo:
					{
						result = pGameLobby->DoGetSessionDetailedInfo(taskId);
						bMatchMakingTaskStarted = true;
					}
					break;
				case CLobbyTaskQueue::eST_SessionSetDetailedInfo:
					{
						result = pGameLobby->DoSetSessionDetailedInfo(taskId);
						bMatchMakingTaskStarted = true;
					}
					break;
#endif
				case CLobbyTaskQueue::eST_Unload:
					{
						pGameLobby->DoUnload();
					}
					break;
				case CLobbyTaskQueue::eST_MatchMake:
					{
						result = pGameLobby->DoMatchMake(taskId);
						bMatchMakingTaskStarted = true;
					}
					break;
				case CLobbyTaskQueue::eST_ReportGame:
					{
#if USE_BLAZE
						result = pGameLobby->DoReportGame(taskId);
						bMatchMakingTaskStarted = true;				
#endif
					}
					break;
				case CLobbyTaskQueue::eST_ReplayGame:
					{
#if USE_BLAZE
						result = pGameLobby->DoReplayGame(taskId);
						bMatchMakingTaskStarted = true;
#endif
					}
					break;
				case CLobbyTaskQueue::eST_ReportGameOffline:
					{
#if USE_BLAZE
						result = pGameLobby->DoReportGameOffline(taskId);
						bMatchMakingTaskStarted = true;				
#endif
					}
					break;
				case CLobbyTaskQueue::eST_UpdateGameAttributes:
					{
#if USE_BLAZE
						if ((pGameLobby->m_currentSession != CrySessionInvalidHandle) && (gEnv->pLobby->GetLobbyServiceType() == eCLS_Online))
						{
							result = pGameLobby->DoUpdateGameAttributes(taskId);
							bMatchMakingTaskStarted = true;
						}
#endif
					}
					break;
				case CLobbyTaskQueue::eST_UpdateGameModes:
					{
#if USE_BLAZE_PC
						if ((pGameLobby->m_currentSession != CrySessionInvalidHandle) && (gEnv->pLobby->GetLobbyServiceType() == eCLS_Online))
						{
							result = pGameLobby->DoUpdateGameModes(taskId, bMatchMakingTaskStarted);
						}
#endif
					}
					break;
				case CLobbyTaskQueue::eST_LookupGameByUser:
					{
#if USE_BLAZE
						TFlashFrontEndPtr pFlashFrontEnd = g_pGame->GetFlashFrontEnd();
						if (!pFlashFrontEnd || pFlashFrontEnd->IsMenuActive(CFlashFrontEnd::eFlM_Menu))
						{
							result = pGameLobby->DoLookupGameByUser(taskId);
							bMatchMakingTaskStarted = true;

							if (result == eCLE_Success)
							{
								CFlashFrontEnd *menu = g_pGame->GetFlashMenu();
								CMPMenuHub *mpMenuHub = menu ? menu->GetMPMenu() : NULL;
								if (mpMenuHub)
								{
									mpMenuHub->ShowLoadingDialog("JoinSession");
								}
							}
						}
						else
						{
							bRestartTask = true;
						}
#endif
					}
					break;
				}
			}
		}

		if (bMatchMakingTaskStarted)
		{
			if (result == eCLE_Success)
			{
				pGameLobby->SetLobbyTaskId(taskId);
			}
			else if(result == eCLE_SuccessInvalidSession)
			{
				pGameLobby->m_taskQueue.TaskFinished();
			}
			else if (result == eCLE_TooManyTasks)
			{
				CryLog("  too many tasks, restarting next frame");
				pGameLobby->m_taskQueue.RestartTask();
			}
			else
			{
				ShowErrorDialog(result, NULL, NULL, NULL);
				pGameLobby->m_taskQueue.TaskFinished();
			}
		}
		else
		{
			if (bRestartTask)
			{
				pGameLobby->m_taskQueue.RestartTask();
			}
			else
			{
				// Either the task wasn't started (no longer valid given the lobby state) or we're not expecting a callback
				pGameLobby->m_taskQueue.TaskFinished();
			}
		}
	}
}

int CGameLobby::GetNumberOfExpectedClients() const
{
	const int numPlayers = m_nameList.Size();

	return numPlayers;
}

//-------------------------------------------------------------------------
bool CGameLobby::NetworkCallbackReceived( CryLobbyTaskID taskId, ECryLobbyError result )
{
	ENSURE_ON_MAIN_THREAD;

	if (result == eCLE_SuccessContinue)
	{
		// Network task has not finished yet but we need to process the results received so far
		return true;
	}
	CRY_ASSERT(m_currentTaskId == taskId);
	if (m_currentTaskId == taskId)
	{
		m_currentTaskId = CryLobbyInvalidTaskID;
	}
	else
	{
		CryLog("CGameLobby::NetworkCallbackReceived() received callback with an unexpected taskId=%d, expected=%d", taskId, m_currentTaskId);
	}

	if (result == eCLE_TimeOut)
	{
		if(!m_bCancelling || m_taskQueue.GetCurrentTask() == CLobbyTaskQueue::eST_Delete)
		{
			CryLog("CGameLobby::NetworkCallbackReceived() task timed out, restarting");
			m_taskQueue.RestartTask();
		}
		else
		{
			CryLog("CGameLobby::NetworkCallbackReceived() task timed out, finishing because of user initiated cancel");
			m_taskQueue.TaskFinished();
		}
	}
	else
	{
		if (result != eCLE_Success)
		{
			CryLog("CGameLobby::NetworkCallbackReceived() task unsuccessful, result=%u", result);
			if (!m_bMatchmakingSession)
			{
				if(!m_bCancelling)
				{
					if (!(m_bRetryIfPassworded && (result == eCLE_PasswordIncorrect)) && !(m_bRequestedLeaveQueue && (result == eCLE_SessionFull)))
					{
						ShowErrorDialog(result, NULL, NULL, NULL);
					}
				}
			}
		}

		m_taskQueue.TaskFinished();
	}

	
	return (result == eCLE_Success);
}

//-------------------------------------------------------------------------
ECryLobbyError CGameLobby::DoStartSession( ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId, bool &bTaskStartedOut )
{
	CryLog("CGameLobby::DoStartSession() pLobby=%p", this);
	INDENT_LOG_DURING_SCOPE();

	CRY_ASSERT(m_taskQueue.GetCurrentTask() == CLobbyTaskQueue::eST_SessionStart);

	ECryLobbyError result = eCLE_Success;

	result = pMatchMaking->SessionStart(m_currentSession, &taskId, MatchmakingSessionStartCallback, this);

	if(result == eCLE_Success)
	{
		CFrontEndModelCache::Allow3dFrontEndAssets(false, true);
	}
	else if (result != eCLE_TooManyTasks)
	{
		CryLog("[GameLobby] Failed to start StartSession lobby task");
		SessionStartFailed(result);
	}

	bTaskStartedOut = true;
	m_numPlayerJoinResets  = 0;

	CryLog("[GameLobby] DoStartSession returning %d (%s)", result, (result == eCLE_Success) ? "success" : "fail");

	return result;
}

//-------------------------------------------------------------------------
ECryLobbyError CGameLobby::DoEndSession( ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId )
{
	CryLog("CGameLobby::DoEndSession() pLobby=%p", this);
	CRY_ASSERT(m_taskQueue.GetCurrentTask() == CLobbyTaskQueue::eST_SessionEnd);

	ECryLobbyError result = pMatchMaking->SessionEnd(m_currentSession, &taskId, MatchmakingSessionEndCallback, this);

	if (result == eCLE_SuccessInvalidSession)
	{
		SessionEndCleanup();
	}
	else if ((result != eCLE_Success) && (result != eCLE_TooManyTasks))
	{
		CryLog("[GameLobby] Failed to start StartSession lobby task");
		SessionEndFailed(result);
	}
		
	return result;
}

//-------------------------------------------------------------------------
ECryLobbyError CGameLobby::DoEnsureBestHost( ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId )
{
	CryLog("CGameLobby::DoEnsureBestHost() pLobby=%p", this);
	CRY_ASSERT(m_taskQueue.GetCurrentTask() == CLobbyTaskQueue::eST_EnsureBestHost);

	ECryLobbyError result = pMatchMaking->SessionEnsureBestHost(m_currentSession, &taskId, MatchmakingEnsureBestHostCallback, this);

	return result;
}

//-------------------------------------------------------------------------
void CGameLobby::CancelSessionInit()
{
	m_taskQueue.ClearNotStartedTasks();	// always clear not started tasks
	m_pendingConnectSessionId = CrySessionInvalidID;

	if(m_taskQueue.HasTaskInProgress())
	{
		CLobbyTaskQueue::ESessionTask currentTask = m_taskQueue.GetCurrentTask();

		CryLog("CancelSessionInit currentTask %d", currentTask);

		if(currentTask != CLobbyTaskQueue::eST_Create && currentTask != CLobbyTaskQueue::eST_Join && currentTask != CLobbyTaskQueue::eST_Delete)
		{
			CancelLobbyTask(currentTask);
		}
	
		if(currentTask != CLobbyTaskQueue::eST_Delete)
		{	
			m_taskQueue.AddTask(CLobbyTaskQueue::eST_Delete, false);
		}

		m_bCancelling = true;
	}
	else
	{
		CryLog("CancelSessionInit currentSession %d", m_currentSession);

		if(m_currentSession != CrySessionInvalidHandle) // we have a session, get ready to delete it
		{
			m_taskQueue.AddTask(CLobbyTaskQueue::eST_Delete, false);
			m_bCancelling = true;
		}
		else // no session, go to null state
		{
			SetPrivateGame(false); 
			SetState(eLS_None);
			m_bCancelling = false;
		}
	}

	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (pFlashMenu)
	{
		IFlashPlayer *pFlashPlayer = pFlashMenu->GetFlash();
		UpdateStatusMessage(pFlashPlayer);
	}
}

//-------------------------------------------------------------------------
bool CGameLobby::IsCreatingOrJoiningSession()
{
	return (m_taskQueue.HasTaskInProgress()) && (m_taskQueue.GetCurrentTask() == CLobbyTaskQueue::eST_Create || m_taskQueue.GetCurrentTask() == CLobbyTaskQueue::eST_Join);
}

//-------------------------------------------------------------------------
ECryLobbyError CGameLobby::DoTerminateHostHintingForGroup( ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId, bool &bTaskStartedOut )
{
	CRY_ASSERT(m_taskQueue.GetCurrentTask() == CLobbyTaskQueue::eST_TerminateHostHinting);

	// Find the players we need to disable hinting for
	int numPlayersThatNeedToLeaveFirst = 0;
	SCryMatchMakingConnectionUID users[MAX_PLAYER_LIMIT];

	const int numRemainingPlayers = m_nameList.Size();
	for (int i = 1; i < numRemainingPlayers; ++ i)
	{
		SSessionNames::SSessionName &player = m_nameList.m_sessionNames[i];
		if (player.m_bMustLeaveBeforeServer)
		{
			users[numPlayersThatNeedToLeaveFirst] = player.m_conId;
			++ numPlayersThatNeedToLeaveFirst;
		}
	}

	if (numPlayersThatNeedToLeaveFirst)
	{
		ECryLobbyError result = pMatchMaking->SessionTerminateHostHintingForGroup(m_currentSession, &users[0], numPlayersThatNeedToLeaveFirst, &taskId, MatchmakingSessionTerminateHostHintingForGroupCallback, this);
		bTaskStartedOut = true;
		return result;
	}
	else
	{
		// No need to do the task, mark it as finished
		taskId = CryLobbyInvalidTaskID;
		bTaskStartedOut = false;
		return eCLE_Success;
	}
}

//-------------------------------------------------------------------------
void CGameLobby::MatchmakingSessionTerminateHostHintingForGroupCallback( CryLobbyTaskID taskID, ECryLobbyError error, void* pArg )
{
	ENSURE_ON_MAIN_THREAD;

	CryLog("CGameLobby::MatchmakingSessionTerminateHostHintingForGroupCallback()");

	CGameLobby *pGameLobby = static_cast<CGameLobby *>(pArg);
	if (pGameLobby->NetworkCallbackReceived(taskID, error))
	{
		pGameLobby->m_isLeaving = true;
		pGameLobby->m_leaveGameTimeout = gl_leaveGameTimeout;

		pGameLobby->CheckCanLeave();
	}
	else if (error != eCLE_TimeOut)
	{
		pGameLobby->LeaveSession(true, false);
	}
}

//-------------------------------------------------------------------------
void CGameLobby::MatchmakingSessionClosedCallback( UCryLobbyEventData eventData, void *userParam )
{
	MatchmakingSessionClosed(eventData, userParam, CErrorHandling::eNFE_HostMigrationFailed);
}

//-------------------------------------------------------------------------
void CGameLobby::MatchmakingSessionKickedCallback( UCryLobbyEventData eventData, void *userParam )
{
	MatchmakingSessionClosed(eventData, userParam, CErrorHandling::eNFE_Kicked);
}

//-------------------------------------------------------------------------
void CGameLobby::MatchmakingSessionKickedHighPingCallback( UCryLobbyEventData eventData, void *userParam )
{
	MatchmakingSessionClosed(eventData, userParam, CErrorHandling::eNFE_KickedHighPing);
}

//-------------------------------------------------------------------------
void CGameLobby::MatchmakingSessionKickedReservedUserCallback( UCryLobbyEventData eventData, void *userParam )
{
	MatchmakingSessionClosed(eventData, userParam, CErrorHandling::eNFE_KickedReservedUser);
}

//-------------------------------------------------------------------------
void CGameLobby::MatchmakingSessionKickedLocalBanUserCallback( UCryLobbyEventData eventData, void *userParam )
{
	MatchmakingSessionClosed(eventData, userParam, CErrorHandling::eNFE_KickedBanLocal);
}

//-------------------------------------------------------------------------
void CGameLobby::MatchmakingSessionKickedGlobalBanUserCallback( UCryLobbyEventData eventData, void *userParam )
{
	MatchmakingSessionClosed(eventData, userParam, CErrorHandling::eNFE_KickedBanGlobal);
}

//-------------------------------------------------------------------------
void CGameLobby::MatchmakingSessionKickedGlobalBanStage1UserCallback( UCryLobbyEventData eventData, void *userParam )
{
	MatchmakingSessionClosed(eventData, userParam, CErrorHandling::eNFE_KickedBanGlobalStage1);
}

//-------------------------------------------------------------------------
void CGameLobby::MatchmakingSessionKickedGlobalBanStage2UserCallback( UCryLobbyEventData eventData, void *userParam )
{
	MatchmakingSessionClosed(eventData, userParam, CErrorHandling::eNFE_KickedBanGlobalStage2);
}

//-------------------------------------------------------------------------
void CGameLobby::MatchmakingSessionClosed(UCryLobbyEventData eventData, void *userParam, CErrorHandling::ENonFatalError error)
{
	ENSURE_ON_MAIN_THREAD;

	CGameLobby *pGameLobby = static_cast<CGameLobby*>(userParam);
	CRY_ASSERT(pGameLobby);
	if (pGameLobby)
	{
		SCryLobbySessionEventData *pEventData = eventData.pSessionEventData;

		if ((pGameLobby->m_currentSession == pEventData->session) && (pEventData->session != CrySessionInvalidHandle))
		{
			if (gEnv->IsDedicated())
			{
				CryLogAlways("CGameLobby::MatchmakingSessionClosed() received SessionClosed event, leaving session");
			}
			else
			{
				CryLog("CGameLobby::MatchmakingSessionClosed() received SessionClosed event, leaving session");
			}

			pGameLobby->ConnectionFailed(error);
		}
	}
}

//-------------------------------------------------------------------------
void CGameLobby::MatchmakingForcedFromRoomCallback(UCryLobbyEventData eventData, void *pArg)
{
	ENSURE_ON_MAIN_THREAD;

	CGameLobby *pGameLobby = static_cast<CGameLobby*>(pArg);
	if (pGameLobby)
	{
		SCryLobbyForcedFromRoomData *pEventData = eventData.pForcedFromRoomData;

		CryLog("CGameLobby::ForcedFromRoomCallback session %d reason %d", (int)pEventData->m_session, pEventData->m_why);

		if (pEventData->m_session != CrySessionInvalidHandle && pGameLobby->m_currentSession == pEventData->m_session)
		{
			CryLog("[game] received eCLSE_ForcedFromRoom event with reason %d, leaving session", pEventData->m_why);

			// if in game, then this will effectively tell the user that the connection to
			// their game has been lost, if in the lobby, then it will try and find a new session
			pGameLobby->ConnectionFailed(CErrorHandling::eNFE_HostMigrationFailed);
		}
	}
}

#if USE_DEDICATED_INPUT
void CGameLobby::OnlineCallback( UCryLobbyEventData eventData, void *arg )
{
	if (gEnv->IsDedicated() && gEnv->IsClient())
	{
		if (eventData.pOnlineStateData && arg)
		{
			CGameLobby* pThis = static_cast<CGameLobby*>(arg);

			switch (eventData.pOnlineStateData->m_curState)
			{
			case eOS_SignedIn:
				if ((g_pGameCVars->g_dummyPlayersMinInTime >= 0.0F) &&
						(g_pGameCVars->g_dummyPlayersMaxInTime >= 0.0F) &&
						(g_pGameCVars->g_dummyPlayersMinOutTime >= 0.0F) &&
						(g_pGameCVars->g_dummyPlayersMaxOutTime >= 0.0F))
				{
					pThis->m_dummyPlayerLeaveRejoinActive = true;
					pThis->m_dummyPlayerLeaveRejoinNextTime = gEnv->pSystem->GetITimer()->GetAsyncTime();
					pThis->m_dummyPlayerLeaveRejoinNextType = eDPLRET_Join;
				}
				else
				{
					pThis->StartFindGame();
				}
				break;
			default:
				pThis->m_dummyPlayerLeaveRejoinActive = false;
				break;
			}
		}
	}
}
#endif

#if USE_SERVER_IMAGE_CACHE
//-------------------------------------------------------------------------
// Checks for server image display, starts download if out of date or not found
void CGameLobby::CheckGetServerImage()
{
#if USE_BLAZE_PC
	SDetailedServerInfo* pDetails = &m_detailedServerInfo;

	// Needs a valid server id & url
	if (pDetails->m_url && pDetails->m_url[0]!=0)
	{
		CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub();
		CServerImageCache *pServerImageCache = pMPMenu ? pMPMenu->GetServerImageCache() : NULL;
		if (pServerImageCache)
		{
			CryHashStringId urlHash = pDetails->m_url;
			pServerImageCache->GetServerImageFromCache(urlHash, pDetails->m_url, true, NULL); // Downloads image if not found
		}
	}
#endif
}
#endif

//-------------------------------------------------------------------------
IHostMigrationEventListener::EHostMigrationReturn CGameLobby::OnTerminate( SHostMigrationInfo& hostMigrationInfo, uint32& state )
{
	if (hostMigrationInfo.m_session == m_currentSession)
	{
		CryLog("CGameLobby::OnTerminate() host migration failed, leaving session");
		ConnectionFailed(CErrorHandling::eNFE_HostMigrationFailed);
	}

	return IHostMigrationEventListener::Listener_Done;
}

//-------------------------------------------------------------------------
IHostMigrationEventListener::EHostMigrationReturn CGameLobby::OnReset(SHostMigrationInfo& hostMigrationInfo, uint32& state)
{
	return IHostMigrationEventListener::Listener_Done;
}

//-------------------------------------------------------------------------
void CGameLobby::ConnectionFailed(CErrorHandling::ENonFatalError error)
{
	const ELobbyState currentState = m_state;

	if (currentState == eLS_Leaving)
	{
		CryLog("CGameLobby::ConnectionFailed() already in leaving state, ignoring");
		return;
	}

	CryLog("CGameLobby::ConnectionFailed() reason=%d, m_bMatchmakingSession=%s, isQuitting=%s", (int) error, m_bMatchmakingSession ? "true" : "false", IsQuitting() ? "true" : "false");

	bool bRestartMatchMaking = false;
	if ((error != CErrorHandling::eNFE_None) && !IsQuitting())
	{
		if (m_bMatchmakingSession && (m_state != eLS_Game))
		{
			bRestartMatchMaking = true;
		}
		else
		{
			CErrorHandling *pErrorHandling = CErrorHandling::GetInstance();
			if (pErrorHandling)
			{
				pErrorHandling->OnNonFatalError(error, true);
			}
		}
	}

	LeaveSession(true, false);

	if (bRestartMatchMaking)
	{
		m_taskQueue.AddTask(CLobbyTaskQueue::eST_FindGame, true);
	}
}

//-------------------------------------------------------------------------
void CGameLobby::ResetFlashInfos()
{
	m_votingFlashInfo.Reset();
	m_votingCandidatesFlashInfo.Reset();
}

//-------------------------------------------------------------------------
ECryLobbyError CGameLobby::DoSessionSetLocalFlags( ICryMatchMaking *pMatchMaking, CryLobbyTaskID &taskId )
{
	CRY_ASSERT(m_taskQueue.GetCurrentTask() == CLobbyTaskQueue::eST_SessionSetLocalFlags);

	ECryLobbyError result = pMatchMaking->SessionSetLocalFlags(m_currentSession, CRYSESSION_LOCAL_FLAG_HOST_MIGRATION_CAN_BE_HOST, &taskId, MatchmakingSessionSetLocalFlagsCallback, this);
	return result;
}

//-------------------------------------------------------------------------
void CGameLobby::MatchmakingSessionSetLocalFlagsCallback( CryLobbyTaskID taskID, ECryLobbyError error, CrySessionHandle h, uint32 flags, void* pArg )
{
	ENSURE_ON_MAIN_THREAD;

	CGameLobby *pGameLobby = static_cast<CGameLobby*>(pArg);

	CryLog("CGameLobby::MatchmakingSessionSetLocalFlagsCallback() error=%u, pGameLobby=%p", error, pGameLobby);
	
	pGameLobby->NetworkCallbackReceived(taskID, error);
}

//-------------------------------------------------------------------------
void CGameLobby::OnHaveLocalPlayer()
{
	CryLog("CGameLobby::OnHaveLocalPlayer() m_bNeedToSetAsElegibleForHostMigration=%s", m_bNeedToSetAsElegibleForHostMigration ? "true" : "false");
	if (m_bNeedToSetAsElegibleForHostMigration)
	{
		m_taskQueue.AddTask(CLobbyTaskQueue::eST_SessionSetLocalFlags, false);
		m_bNeedToSetAsElegibleForHostMigration = false;
	}
}

//-------------------------------------------------------------------------
void CGameLobby::CmdAdvancePlaylist( IConsoleCmdArgs *pArgs )
{
	CGameLobby *pGameLobby = g_pGame->GetGameLobby();
	if (pGameLobby)
	{
		pGameLobby->DebugAdvancePlaylist();
	}
}

//-------------------------------------------------------------------------
void CGameLobby::DebugAdvancePlaylist()
{
	if ((m_currentSession != CrySessionInvalidHandle) && (m_bMatchmakingSession))
	{
		if (m_server)
		{
			CryLog("CGameLobby::DebugAdvancePlaylist()");
			if (m_votingEnabled)
			{
				ILevelRotation*  pLevelRotation = g_pGame->GetPlaylistManager()->GetLevelRotation();
				pLevelRotation->AdvanceAndLoopIfNeeded();
			}
			UpdateLevelRotation();
			SvResetVotingForNextElection();
			m_bPlaylistHasBeenAdvancedThroughConsole = true;		// This is nasty but we can't pass arguments into the SendPacket function :-(
			CryLog("[tlh] calling SendPacket(eGUPD_SyncPlaylistRotation) [2]");
			SendPacket(eGUPD_SyncPlaylistRotation);
			m_bPlaylistHasBeenAdvancedThroughConsole = false;
		}
		else
		{
			SendPacket(eGUPD_RequestAdvancePlaylist);
		}
	}
}

//-------------------------------------------------------------------------
void CGameLobby::SetLocalVoteStatus( ELobbyVoteStatus state )
{
	if (m_localVoteStatus != state)
	{
		m_localVoteStatus = state;

		// Distinguish between networked vote status and local vote status so we don't send multiple updates
		// without actually changing anything ("waiting for candidates" to "not voted" for instance)
		ELobbyNetworkedVoteStatus networkedVoteState = eLNVS_NotVoted;
		if (state == eLVS_votedLeft)
		{
			networkedVoteState = eLNVS_VotedLeft;
		}
		else if (state == eLVS_votedRight)
		{
			networkedVoteState = eLNVS_VotedRight;
		}

		if (m_networkedVoteStatus != networkedVoteState)
		{
			m_networkedVoteStatus = networkedVoteState;
			if (m_currentSession != CrySessionInvalidHandle)
			{
				if (!m_bCancelling)
				{
					m_taskQueue.AddTask(CLobbyTaskQueue::eST_SetLocalUserData, true);
				}
			}
		}
	}
}

//-------------------------------------------------------------------------
ELobbyNetworkedVoteStatus CGameLobby::GetVotingStateForPlayer(SSessionNames::SSessionName *pSessionName) const
{
	ELobbyNetworkedVoteStatus result = eLNVS_NotVoted;
	if (pSessionName)
	{
		uint8 reincarnationAndVote = pSessionName->m_userData[eLUD_ReincarnationsAndVoteChoice];
		uint8 voteStatus = (reincarnationAndVote & 0xF);

		result = (ELobbyNetworkedVoteStatus) voteStatus;
	}
	return result;
}

//-------------------------------------------------------------------------
bool CGameLobby::CalculateVotes()
{
	if (m_votingEnabled)
	{
		if (!m_votingClosed)
		{
			int numVotesForLeft = 0;
			int numVotesForRight = 0;

			const unsigned int numPlayers = m_nameList.Size();
			for (unsigned int i = 0; i < numPlayers; ++ i)
			{
				SSessionNames::SSessionName *pPlayer = &m_nameList.m_sessionNames[i];
				const ELobbyNetworkedVoteStatus votingStatus = GetVotingStateForPlayer(pPlayer);
				if (votingStatus == eLNVS_VotedLeft)
				{
					++ numVotesForLeft;
				}
				else if (votingStatus == eLNVS_VotedRight)
				{
					++ numVotesForRight;
				}
			}

			if ((numVotesForLeft > m_highestLeadingVotesSoFar) && (numVotesForLeft > numVotesForRight))
			{
				m_highestLeadingVotesSoFar = numVotesForLeft;
				m_leftHadHighestLeadingVotes = true;
			}
			else if ((numVotesForRight > m_highestLeadingVotesSoFar) && (numVotesForRight > numVotesForLeft))
			{
				m_highestLeadingVotesSoFar = numVotesForRight;
				m_leftHadHighestLeadingVotes = false;
			}

			if ((m_leftVoteChoice.m_numVotes != numVotesForLeft) || (m_rightVoteChoice.m_numVotes != numVotesForRight))
			{
				m_leftVoteChoice.m_numVotes = numVotesForLeft;
				m_rightVoteChoice.m_numVotes = numVotesForRight;
				return true;
			}
		}
	}
	return false;
}

//-------------------------------------------------------------------------
void CGameLobby::CheckForVotingChanges(bool bUpdateFlash)
{
	if (CalculateVotes() && bUpdateFlash)
	{
		if (m_state == eLS_Lobby)
		{
			UpdateVotingInfoFlashInfo();
		}
	}
}

//-------------------------------------------------------------------------
void CGameLobby::ResetLocalVotingData()
{
	SetLocalVoteStatus(eLVS_awaitingCandidates);		// Reset our vote so that our initial user data update will not have a vote in it
	m_leftVoteChoice.Reset();
	m_rightVoteChoice.Reset();
	m_highestLeadingVotesSoFar = 0;
	m_leftHadHighestLeadingVotes = false;
	UpdateVotingInfoFlashInfo();
}

//-------------------------------------------------------------------------
void CGameLobby::ClearBadServers()
{
	CryLog("[GameLobby] %p ClearBadServers", this);

	m_badServers.clear();
}

//-------------------------------------------------------------------------
uint16 CGameLobby::GetSkillRanking( int channelId )
{
	uint16 skillRanking = 1500;		// Default

	if (gEnv->pNetwork && gEnv->pNetwork->GetLobby())
	{
		if (ICryMatchMaking* pMatchMaking = gEnv->pNetwork->GetLobby()->GetMatchMaking())
		{
			const CrySessionHandle sessionHandle = m_currentSession;
			const SCryMatchMakingConnectionUID conId = pMatchMaking->GetConnectionUIDFromGameSessionHandleAndChannelID(sessionHandle, channelId);

			int playerIndex = m_nameList.Find(conId);
			if (playerIndex != SSessionNames::k_unableToFind)
			{
				SSessionNames::SSessionName &player = m_nameList.m_sessionNames[playerIndex];
				skillRanking = player.GetSkillRank();
			}
		}
	}

	return skillRanking;
}

//-------------------------------------------------------------------------
CGameLobby::EActiveStatus CGameLobby::GetActiveStatus(const ELobbyState currentState) const
{
	EActiveStatus activeStatus = eAS_Lobby;
	if (currentState == eLS_Game)
	{
		activeStatus = eAS_StartingGame;
		CGameRules *pGameRules = g_pGame->GetGameRules();
		if (pGameRules)
		{
#if defined(XENON) || defined(PS3)
			IGameRulesStateModule *pStateModule = pGameRules->GetStateModule();
			if (pStateModule != NULL && (pStateModule->GetGameState() == IGameRulesStateModule::EGRS_InGame))
#endif
			{
				activeStatus = eAS_Game;
			}
			if (pGameRules->IsTimeLimited())
			{
				const float remainingGameTime = pGameRules->GetRemainingGameTime();
				if (remainingGameTime < gl_timeTillEndOfGameForNoMatchMaking)
				{
					activeStatus = eAS_EndGame;
				}
			}
		}
	}
	else if (m_countdownStage == eCDS_Started)
	{
		if (m_startTimer < gl_timeBeforeStartOfGameForNoMatchMaking)
		{
			activeStatus = eAS_StartingGame;
		}
	}

	return activeStatus;
}

//-------------------------------------------------------------------------
int32 CGameLobby::CalculateAverageSkill()
{
	// Note: This won't be an exact average since we're returning an int, however the value
	// is going to be used as an int in the session details and we're not too worried about
	// being absolutely correct on it (it's used as an approximate measure for matchmaking)

	int32 totalSkill = 0;

	const unsigned int numPlayers = m_nameList.Size();
	if (numPlayers > 1)
	{
		for (unsigned int i = 0; i < numPlayers; ++ i)
		{
			uint16 skillRank = m_nameList.m_sessionNames[i].GetSkillRank();
			totalSkill += (int32) skillRank;
		}
		totalSkill /= numPlayers;
	}
	else
	{
		totalSkill = CPlayerProgression::GetInstance()->GetData(EPP_SkillRank);
	}

	return totalSkill;
}

//-------------------------------------------------------------------------
void CGameLobby::CheckForSkillChange()
{
	if (m_server && (m_state != eLS_Leaving))
	{
		uint32 newAverage = CalculateAverageSkill();
		if (newAverage != m_lastUpdatedAverageSkill)
		{
			m_timeTillUpdateSession = gl_skillChangeUpdateDelayTime;
		}
	}
}

//-------------------------------------------------------------------------
int32 CGameLobby::GetCurrentLanguageId()
{
	int32 languageId = 0;
	ILocalizationManager* pLocalizationManager = gEnv->pSystem->GetLocalizationManager();
	if (pLocalizationManager)
	{
		CryHashStringId hash(	pLocalizationManager->GetLanguage() );
		languageId = (int32) hash.id;
	}
	return languageId;
}

//-------------------------------------------------------------------------
void CGameLobby::CreateSessionFromSettings(const char *pGameRules, const char *pLevelName)
{
	CryLog("CreateSessionFromSettings");

	// do this first, otherwise we could overwrite any options we set below
	if (m_state != eLS_None)
	{
		CryLog("  has been called but lobby state is %d, calling LeaveSession", m_state);
		LeaveSession(true, false);
	}

	CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
	if (pPlaylistManager)
	{
		int defaultPlaylistId = pPlaylistManager->GetDefaultVariant();
		pPlaylistManager->ChooseVariant(defaultPlaylistId);
	}

	SetMatchmakingGame(false);
	ChangeGameRules(pGameRules);
	SetCurrentLevelName(pLevelName);

	m_taskQueue.AddTask(CLobbyTaskQueue::eST_Create, false);

	// Show create session dialog whether we can start the create now or not
	CFlashFrontEnd *menu = g_pGame->GetFlashMenu();
	CMPMenuHub *mpMenuHub = menu ? menu->GetMPMenu() : NULL;
	if (mpMenuHub)
	{
		mpMenuHub->ShowLoadingDialog("CreateSession");
	}

#if GAME_CONNECTION_TRACKER_ENABLED
	CGameConnectionTracker* pConnectionTracker = g_pGame->GetGameConnectionTracker();
	if(pConnectionTracker)
	{
		pConnectionTracker->SetCurrentConnectionMethod(eCM_CreatePrivateGame);
	}
#endif
	//PrecachePaks(pLevelName);
}

//-------------------------------------------------------------------------
void CGameLobby::UpdateRulesAndMapFromVoting()
{
	if (m_leftWinsVotes)
	{
		UpdateRulesAndLevel(m_leftVoteChoice.m_gameRules.c_str(), m_leftVoteChoice.m_levelName.c_str());
	}
	else
	{
		UpdateRulesAndLevel(m_rightVoteChoice.m_gameRules.c_str(), m_rightVoteChoice.m_levelName.c_str());
	}

#if USE_BLAZE
	//Create Voting Closed Telem Event
	if( ICrysis3Lobby* pC3Lobby = gEnv->pLobby->GetLobbyService( gEnv->pLobby->GetLobbyServiceType() )->GetCrysis3Lobby() )
	{
		if( ICrysis3PartnerTelemetry* pTelemetry = pC3Lobby->GetPartnerTelemetry() )
		{
			pTelemetry->VotingClosedEvent( m_leftVoteChoice.m_levelName.c_str(), m_leftVoteChoice.m_gameRules.c_str(), m_leftVoteChoice.m_numVotes,
											m_rightVoteChoice.m_levelName.c_str(), m_rightVoteChoice.m_gameRules.c_str(), m_rightVoteChoice.m_numVotes,
												m_nameList.Size(), m_server, IsRankedGame() );
		}
	}

#endif //USE_BLAZE
}

//-------------------------------------------------------------------------
void CGameLobby::UpdateRulesAndLevel(const char *pGameRules, const char *pLevelName)
{
	ChangeGameRules(pGameRules);
	SetCurrentLevelName(pLevelName);
}

void CGameLobby::SetCurrentLevelName( const char* pLevelName )
{
	m_currentLevelName = pLevelName;
	PrecachePaks(pLevelName);
}

//-------------------------------------------------------------------------
void CGameLobby::PrecachePaks(const char *pLevelName)
{
	if(gl_precachePaks==0)
	{
		return;
	}

	if(!m_bAllowPakPrecaching)
	{
#ifndef _RELEASE
		if(gl_precacheLogging)
			CryLog("[PRECACHE] Trying to pre-cache level[%s]. Cannot pre-cache level now.", pLevelName );
#endif //_RELEASE
		return;
	}

	// Empty string means we don't change anything with the cached files.
	if(!pLevelName || pLevelName[0]==0)
	{
#ifndef _RELEASE
		if(gl_precacheLogging)
			CryLog("[PRECACHE] Empty string. Current cached level[%s]", m_cachedLevelName.c_str());
#endif //_RELEASE
		return;
	}

	if(m_cachedLevelName.length()!=0)
	{
		if(m_cachedLevelName.compare(pLevelName)==0)
		{
			// Level is already precached
#ifndef _RELEASE
			if(gl_precacheLogging)
				CryLog("[PRECACHE] Level[%s] already precached.", pLevelName);
#endif //_RELEASE
			return;
		}
	}
	
	UnloadPrecachedPaks("New Level");

	uint32 pauseMask = gEnv->pSystem->GetStreamEngine()->GetPauseMask();

	if(pauseMask & (1<<eStreamTaskTypePak))
	{
		CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "[CGameLobby] Trying to precache pak files when stream engine is paused, ignoring...");
		return;
	}

	//////////////////////////////////////////////////////////////////////////
	// Begin Precaching.

#ifndef _RELEASE
	if(gl_precacheLogging)
		CryLog("[PRECACHE] Precaching new level[%s]", pLevelName);
#endif //_RELEASE

	m_cachedLevelName = pLevelName;

	IResourceManager *pResourceManager = gEnv->pSystem->GetIResourceManager();

	//
	// _levelcache paks
	//

	ICVar *pStreamCGFVar = gEnv->pConsole->GetCVar("e_StreamCgf");
	string pathBase = PathUtil::GetGameFolder() + "/_levelcache/";
	string fullPath;
	pathBase += pLevelName;
	pathBase += "/";

	ICVar *pStreamCacheVar = gEnv->pConsole->GetCVar("sys_PakStreamCache");
	bool bStreamCache = pStreamCacheVar && pStreamCacheVar->GetIVal()!=0;

	if(pStreamCGFVar && pStreamCGFVar->GetIVal() != 0)
	{
		fullPath = pathBase + "cga.pak";
		PrecachePak(fullPath,*pResourceManager,true);

		fullPath = pathBase + "cgf.pak";
		PrecachePak(fullPath,*pResourceManager,true);

		if(bStreamCache)
		{
			fullPath = pathBase + "cgf_cache.pak";
			PrecachePak(fullPath,*pResourceManager,false);
		}
	}

	fullPath = pathBase + "chr.pak";
	PrecachePak(fullPath,*pResourceManager,true);

	if(bStreamCache)
	{
		fullPath = pathBase + "chr_cache.pak";
		PrecachePak(fullPath,*pResourceManager,false);
	}

	fullPath = pathBase + "dds0.pak";
	PrecachePak(fullPath,*pResourceManager,true);

	if(bStreamCache)
	{
		fullPath = pathBase + "dds_cache.pak";
		PrecachePak(fullPath,*pResourceManager,false);
	}

	fullPath = pathBase + "skin.pak";
	PrecachePak(fullPath,*pResourceManager,true);
	
	if(bStreamCache)
	{
		fullPath = pathBase + "skin_cache.pak";
		PrecachePak(fullPath,*pResourceManager,false);
	}

	fullPath = pathBase + "xml.pak";
	PrecachePak(fullPath,*pResourceManager,true);

	//
	// levels paks
	//
	pathBase = PathUtil::GetGameFolder() + "/levels/";
	pathBase += pLevelName;
	pathBase += "/";

	fullPath = pathBase + "level.pak";
	PrecachePak(fullPath,*pResourceManager,true);

	fullPath = pathBase + "levelshadercache.pak";
	PrecachePak(fullPath,*pResourceManager,true);

	//
	// Engine pak, does not get added to m_precachePaks because it is not level specific
	// Don't add to list or log this because we should never close it.
	fullPath = "engine/engine.pak";
	pResourceManager->LoadPakToMemAsync(fullPath.c_str(), true);
}

void CGameLobby::PrecachePak( const string& fullPath, IResourceManager& resourceManager, const bool levelLoadOnly )
{
	resourceManager.LoadPakToMemAsync(fullPath.c_str(), levelLoadOnly);
	m_precachePaks.push_back(fullPath);
#ifndef _RELEASE
	if(gl_precacheLogging)
		CryLog("[PRECACHE] PrecachePak [%s]", fullPath.c_str());
#endif //_RELEASE
}

void CGameLobby::UnloadPrecachedPaks(const char* reason)
{
#ifndef _RELEASE
	if(gl_precacheLogging)
		CryLog("[PRECACHE] Reason[%s] Unloading pre-cached level[%s]",reason , m_cachedLevelName.c_str());
#endif //_RELEASE

	gEnv->pSystem->GetIResourceManager()->UnloadAllAsyncPaks();
	const uint32 nPrecachePaks = m_precachePaks.size();
	for(uint32 i=0; i<nPrecachePaks; i++)
	{
		gEnv->pCryPak->ClosePack(m_precachePaks[i].c_str());
	}
	ClearLoggedPrecachedPaks("Unloaded Paks");
}

void CGameLobby::ClearLoggedPrecachedPaks( const char* reason )
{
#ifndef _RELEASE
	if(gl_precacheLogging)
		CryLog("[PRECACHE] Reason[%s] Clearing list of logged pre-cached files.", reason);
#endif //_RELEASE

	m_cachedLevelName.clear();
	m_precachePaks.clear();
}

//-------------------------------------------------------------------------
void CGameLobby::UpdateVoteChoices()
{
	if (ILevelRotation* pLevelRotation=g_pGame->GetPlaylistManager()->GetLevelRotation())
	{
		int curNext = pLevelRotation->GetNext();

		m_leftVoteChoice.m_levelName = pLevelRotation->GetLevel(curNext);
		m_leftVoteChoice.m_gameRules = pLevelRotation->GetNextGameRulesForEntry( curNext );

		curNext++;

		if( curNext >= pLevelRotation->GetLength() )
		{
			curNext = 0;
		}

		m_rightVoteChoice.m_levelName = pLevelRotation->GetLevel( curNext );
		m_rightVoteChoice.m_gameRules = pLevelRotation->GetNextGameRulesForEntry( curNext );

	}
}

//-------------------------------------------------------------------------
void CGameLobby::OnStartPlaylistCommandIssued()
{
	CryLog("CGameLobby::OnStartPlaylistCommandIssued()");
	SetMatchmakingGame(true);
	
	if (m_state != eLS_None)
	{
		if (m_server)
		{
			CryLog("  currently server, switching playlist");

			if (g_pGame->GetIGameFramework()->StartedGameContext())
			{
				// Already in a started session, need to end it so we can change playlist
				gEnv->pConsole->ExecuteString("unload", false, false);
				SetState(eLS_EndSession);
			}

			uint32 playListSeed = (uint32)(gEnv->pTimer->GetFrameStartTime(ITimer::ETIMER_UI).GetValue());
			m_playListSeed = playListSeed;
			CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
			ILevelRotation*  pLevelRotation = pPlaylistManager ? pPlaylistManager->GetLevelRotation() : NULL;
			if (pLevelRotation != NULL)
			{
				pLevelRotation->Initialise(playListSeed);
			}

			if (m_votingEnabled)
			{
				SvResetVotingForNextElection();
			}
			SendPacket(eGUPD_SyncPlaylistContents);
			SendPacket(eGUPD_SyncPlaylistRotation);

			if (pLevelRotation)
			{
				const int  len = pLevelRotation->GetLength();
				if (len > 0)
				{
					SetCurrentLevelName(pLevelRotation->GetNextLevel());

					// game modes can have aliases, so we get the correct name here
					IGameRulesSystem *pGameRulesSystem = g_pGame->GetIGameFramework()->GetIGameRulesSystem();
					const char *pGameRulesName = pGameRulesSystem->GetGameRulesName(pLevelRotation->GetNextGameRules());

					if (stricmp(m_currentGameRules.c_str(), pGameRulesName))
					{
						GameRulesChanged(pGameRulesName);
					}

					pPlaylistManager->SetModeOptions();
				}
			}

			m_taskQueue.AddTask(CLobbyTaskQueue::eST_Update, true);
		}
		else
		{
			CryLog("  not server, leaving and starting a new game");
			StartFindGame();
		}
	}
	else
	{
		CryLog("  not in a game currently, starting FindGame");
		StartFindGame();
	}
}

//-------------------------------------------------------------------------
eHostMigrationState CGameLobby::GetMatchMakingHostMigrationState()
{
	eHostMigrationState hostMigrationState = eHMS_Unknown;

	if (m_currentSession != CrySessionInvalidHandle)
	{
		ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
		if (pLobby)
		{
			ICryMatchMaking *pMatchmaking = pLobby->GetMatchMaking();
			if (pMatchmaking)
			{
				hostMigrationState = pMatchmaking->GetSessionHostMigrationState(m_currentSession);
			}
		}
	}

	return hostMigrationState;
}

//-------------------------------------------------------------------------
void CGameLobby::TerminateHostMigration()
{
	CryLog("CGameLobby::TerminateHostMigration()");

	if (m_currentSession != CrySessionInvalidHandle)
	{
		ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
		if (pLobby)
		{
			ICryMatchMaking *pMatchmaking = pLobby->GetMatchMaking();
			if (pMatchmaking)
			{
				pMatchmaking->TerminateHostMigration(m_currentSession);
			}
		}
	}
}

const char* CGameLobby::GetSessionName()
{
 	return (m_sessionData.m_name[0] != '\0') ? m_sessionData.m_name : m_currentSessionName.c_str();
}

void CGameLobby::GetSessionIDAsString(char* pOutString, int inBufferSize)
{
	if(m_currentSessionId!=CrySessionInvalidID)
	{
		m_currentSessionId->AsCStr(pOutString, inBufferSize);
	}
}

bool CGameLobby::AllowCustomiseEquipment()
{
	CFlashFrontEnd *pFFE = g_pGame->GetFlashMenu();
	EFlashFrontEndScreens screen = pFFE ? pFFE->GetCurrentMenuScreen() : eFFES_unknown;
	
	EActiveStatus activeStatus = GetActiveStatus(m_state);
	
	bool allow = true;

	if(screen == eFFES_game_lobby)
	{
		if(g_pGameCVars->g_allowCustomLoadouts==0)
		{
			allow = false;
		}

		CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
		const SPlaylist* myPlaylist = pPlaylistManager ? pPlaylistManager->GetCurrentPlaylist() : NULL;

		if(myPlaylist)
		{
			// assault playlist
			if(!strcmp(myPlaylist->rotExtInfo.uniqueName, "ASSAULT"))
			{
				allow = false;
			}
		}

		if(allow)
		{
			if (m_votingEnabled)
			{
				// this, as far as I'm aware, is really only a problem on pc at the moment where people could setup
				// their own custom playlists, which might include assault and another gamemode, in that instance
				// we'd like to keep the  customise equipment option available if unlocked
				if(!strcmp(m_leftVoteChoice.m_gameRules.c_str(), "Assault") && !strcmp(m_rightVoteChoice.m_gameRules.c_str(), "Assault"))
				{
					allow = false;
				}
			}
			else
			{
				const char *currentGameRules = GetCurrentGameModeName();
				if(!strcmp(currentGameRules, "Assault"))
				{
					allow = false;
				}
			}
		}
	}

	return allow;
}

void CGameLobby::RefreshCustomiseEquipment()
{
	CryLog("CGameLobby::RefreshCustomiseEquipment");

	// if it's not a matchmaking session, then we have all the details we need,
	// we need to refresh the screen so as to update the customise loadout button
	// as it may need disabling, matchmaing sessions will refresh the screen when they 
	// receive the playlist, not we also do not want to do this if we're not the game lobby screen
	CFlashFrontEnd *pFFE = g_pGame->GetFlashMenu();
	EFlashFrontEndScreens screen = pFFE ? pFFE->GetCurrentMenuScreen() : eFFES_unknown;

	if(screen == eFFES_game_lobby)
	{
		pFFE->RefreshCurrentScreen();
	}
}

//-------------------------------------------------------------------------
void CGameLobby::QueueSessionUpdate()
{
	if (m_server && (m_currentSession != CrySessionInvalidHandle))
	{
		m_taskQueue.AddTask(CLobbyTaskQueue::eST_Update, true);
	}
}

//-------------------------------------------------------------------------
void CGameLobby::UpdatePreviousGameScores()
{
	CGameRules *pGameRules = g_pGame->GetGameRules();
	if (pGameRules)
	{
		IGameRulesPlayerStatsModule *pPlayerStatsModule = pGameRules->GetPlayerStatsModule();
		if (pPlayerStatsModule)
		{
			SPlayerScores playerScores[MAX_PLAYER_LIMIT];
			int numPreviousScores = 0;

			const float fGameStartTime = pGameRules->GetGameStartTime();
			const float fGameLength = (pGameRules->GetCurrentGameTime() * 1000.f);		// Spawn time is in milliseconds, length is in seconds
			const int numStats = pPlayerStatsModule->GetNumPlayerStats();
			for (int i=0; i<numStats; i++)
			{
				const SGameRulesPlayerStat* pPlayerStats = pPlayerStatsModule->GetNthPlayerStats(i);
				CPlayer *pPlayer = static_cast<CPlayer *>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(pPlayerStats->playerId));
				if (pPlayer)
				{
					float fFracTimeInGame = 0.f;

					const float fTimeSpawned = pPlayer->GetTimeFirstSpawned();
					const float fTimeInGame = (fGameLength + fGameStartTime) - fTimeSpawned;
					if (fGameLength > 0.f)
					{
						fFracTimeInGame = (fTimeInGame / fGameLength);
						fFracTimeInGame = CLAMP(fFracTimeInGame, 0.f, 1.f);
					}

					SPlayerScores *pScore = &playerScores[numPreviousScores ++];
					pScore->m_playerId = GetConnectionUIDFromChannelID(pPlayer->GetChannelId());
					pScore->m_score = pPlayerStats->points;
					pScore->m_fracTimeInGame = fFracTimeInGame;
				}
			}
			
			m_teamBalancing.UpdatePlayerScores(playerScores, numPreviousScores);
			UpdateTeams();
		}
	}
}

//-------------------------------------------------------------------------
void CGameLobby::RequestLeaveFromMenu(bool inTakeSquadWith)
{
	m_taskQueue.AddTask(CLobbyTaskQueue::eST_Unload, false);

	m_isMidGameLeaving = true;
	m_gameLobbyMgr->LeaveGameSession(inTakeSquadWith ? CGameLobbyManager::eLSR_MenuLeaderTakeSquad : CGameLobbyManager::eLSR_Menu);
}

//-------------------------------------------------------------------------
void CGameLobby::DoUnload()
{
	CRY_ASSERT(m_taskQueue.GetCurrentTask() == CLobbyTaskQueue::eST_Unload);

	SetState(eLS_None);

	IGameFramework *pFramework = g_pGame->GetIGameFramework();
	if (pFramework->StartedGameContext() || pFramework->StartingGameContext())
	{
		gEnv->pGame->GetIGameFramework()->ExecuteCommandNextFrame("disconnect");
	}

	TFlashFrontEndPtr pFlashFrontEnd = g_pGame->GetFlashFrontEnd();
	if (pFlashFrontEnd)
	{
		CMPMenuHub *pMPMenuHub = pFlashFrontEnd->GetMPMenu();
		if (pMPMenuHub)
		{
			CUIScoreboard *pScoreboard = pMPMenuHub->GetScoreboardUI();
			if (pScoreboard)
			{
				pScoreboard->ClearLastMatchResults();
			}
		}
	}

	m_isMidGameLeaving = false;
}

//-------------------------------------------------------------------------
void CGameLobby::SetQuickMatchRanked( bool bIsRanked )
{
	CryLog("CGameLobby::SetQuickMatchRanked() bIsRanked=%s", bIsRanked ? "true" : "false");
	m_quickMatchRanked = bIsRanked;
}

//-------------------------------------------------------------------------
void CGameLobby::SetQuickMatchGameRules( const char *pGameRules )
{
	CryLog("CGameLobby::SetQuickMatchGameRules() pGameRules=%s", pGameRules);
	m_quickMatchGameRules = pGameRules;
}

bool CGameLobby::GetSpectatorStatusFromChannelId( int channelId )
{
	CrySessionHandle mySession = m_currentSession;

	ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
	if (pLobby && mySession != CrySessionInvalidHandle)
	{
		if(ICryMatchMaking *pMatchmaking = pLobby->GetMatchMaking())
		{
			const SCryMatchMakingConnectionUID conID = pMatchmaking->GetConnectionUIDFromGameSessionHandleAndChannelID(mySession, channelId);
			const SSessionNames::SSessionName *pSessionName = m_nameList.GetSessionName(conID, false);
			if (pSessionName)
			{
				return pSessionName->GetSpectatorStatus();
			}
		}
	}

	return false;
}


void CGameLobby::SetLocalSpectatorStatus( bool spectator )
{
	g_pGameCVars->g_spectatorOnly = spectator;
	m_taskQueue.AddTask(CLobbyTaskQueue::eST_SetLocalUserData, true);
}

#if defined(DEDICATED_SERVER)
void CGameLobby::UpdatePingKicker(float frameTime)
{
	int pingLimit = g_pGameCVars->g_pingLimit;
	if (pingLimit)
	{
		m_timeSinceLastPingCheck += frameTime;
		if (m_timeSinceLastPingCheck > 1.f)
		{
			ICryMatchMaking *pMatchMaking = gEnv->pNetwork->GetLobby()->GetMatchMaking();

			if (pMatchMaking)
			{
				CTimeValue now = gEnv->pTimer->GetFrameStartTime();

				CGameRules *pGameRules = g_pGame->GetGameRules();

				int numPlayerPings = m_playerPingInfo.size();
				for (int i = 0; i < numPlayerPings; ++ i)
				{
					SPlayerPingInfo &info = m_playerPingInfo[i];

					bool bCanCheck = true;
					if (pGameRules)
					{
						if (pGameRules->GetActorByChannelId(info.m_channelId) == NULL)
						{
							// Don't check ping while the client is loading
							bCanCheck = false;
						}
					}

					if (bCanCheck)
					{
						SCryMatchMakingConnectionUID conUID = GetConnectionUIDFromChannelID(info.m_channelId);
						CryPing ping = CRYLOBBY_INVALID_PING;

						ECryLobbyError result = pMatchMaking->GetSessionPlayerPing( conUID, &ping );
						if (result == eCLE_Success)
						{
							CryFixedStringT<CRYLOBBY_USER_NAME_LENGTH> playerName;
							GetPlayerNameFromChannelId(info.m_channelId, playerName);
							if (ping > pingLimit)
							{
								if (info.m_bPingExceedsLimit)
								{
									if (now.GetDifferenceInSeconds(info.m_timePingExceededLimit) > g_pGameCVars->g_pingLimitTimer)
									{
										CryLogAlways("Kicking player '%s' as their ping is too high (ping=%u)", playerName.c_str(), ping);

										CryUserID userId = GetUserIDFromChannelID(info.m_channelId);
										if (userId != CryUserInvalidID)
										{
											pMatchMaking->Kick(&userId, eDC_KickedHighPing);
										}
									}
								}
								else
								{
									CryLogAlways("Player '%s' exceeding ping limit (ping=%u)", playerName.c_str(), ping);

									info.m_bPingExceedsLimit = true;
									info.m_timePingExceededLimit = now;
								}
							}
							else
							{
								if (info.m_bPingExceedsLimit)
								{
									CryLogAlways("Player '%s' no longer exceeding ping limit (ping=%u)", playerName.c_str(), ping);

									info.m_bPingExceedsLimit = false;
								}
							}
						}
					}
				}
			}

			m_timeSinceLastPingCheck = 0.f;
		}
	}
}
#endif

//-------------------------------------------------------------------------
ECryLobbyError CGameLobby::DoMatchMake( CryLobbyTaskID &taskId )
{
	ICrysis3Lobby *pLobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby();
	ICrysis3MatchMaking *pC3MatchMaking = pLobby->GetCrysis3MatchMaking();

	//create param structure
	SMatchMakeParams params;

	params.numSlots = MAX_PLAYER_LIMIT;
#if defined(XENON) || defined(PS3)
	params.mode = SMatchMakeParams::eMMM_FindOrCreateGame;
#else
	params.mode = SMatchMakeParams::eMMM_FindGame;
#endif

	//get XML that describes what params we set
	XmlNodeRef matchmakingXML = GetISystem()->LoadXmlFromFile( "Scripts/Matchmaking/Matchmaking.xml" );

	bool bUseProfileGameModes = false;

	if( matchmakingXML != NULL )
	{
		//cap matchmaking attempt to no. of pages
		int page = min( m_matchMakeAttempt, (uint8)(matchmakingXML->getChildCount()-1) );
		XmlNodeRef paramsNode = matchmakingXML->getChild( page );

		//get duration if it exists
		paramsNode->getAttr( "duration", params.duration );
		
		int childCount = paramsNode->getChildCount();
		for( int iParam = 0; iParam < childCount; iParam++ )
		{
			XmlNodeRef node = paramsNode->getChild( iParam );

			const char *pPlatform = node->getAttr("platform");
			if (pPlatform && pPlatform[0])
			{
#if defined(XENON)
				const char *pRequiredPlatform = "xbox";
#elif defined(PS3)
				const char *pRequiredPlatform = "ps3";
#else
				const char *pRequiredPlatform = "pc";
#endif
				if (!strstr(pPlatform, pRequiredPlatform))
				{
					continue;
				}
			}

			const char* paramName = NULL;

			if( paramName = node->getAttr( "paramName" ) )
			{
				char* pThresholdName = NULL;
				if( !stricmp( paramName, "GameSizeRule") )
				{
					//enable game size rule and set desired and min from XML
					params.gameSizeRule.bEnabled = true;
					node->getAttr( "min", params.gameSizeRule.min );
					node->getAttr( "desired", params.gameSizeRule.desired );
					pThresholdName = params.gameSizeRule.pThreshold;
				}
				else if( !stricmp( paramName, "DNFRule" ) )
				{
					//enable did not finish % rule and set max percent from XML
					params.DNFRule.bEnabled = true;
					node->getAttr( "maxPercent", params.DNFRule.maxPercent );
					pThresholdName = params.DNFRule.pThreshold;
				}
				//other predefined rules not needing attributes
				else if( !stricmp( paramName, "HostBalancingRule" ) )
				{
					params.predefinedRules[ SMatchMakeParams::eMMPR_HostBalancing ].bEnabled = true;
					pThresholdName = params.predefinedRules[ SMatchMakeParams::eMMPR_HostBalancing ].pThreshold;
				}
				else if( !stricmp( paramName, "HostViabilityRule" ) )
				{
					params.predefinedRules[ SMatchMakeParams::eMMPR_HostViability ].bEnabled = true;
					pThresholdName = params.predefinedRules[ SMatchMakeParams::eMMPR_HostViability ].pThreshold;
				}
				else if( !stricmp( paramName, "PingSiteRule" ) )
				{
					params.predefinedRules[ SMatchMakeParams::eMMPR_PingSite ].bEnabled = true;
					pThresholdName = params.predefinedRules[ SMatchMakeParams::eMMPR_PingSite ].pThreshold;
				}
				else if( !stricmp( paramName, "GeoLocationRule" ) )
				{
					params.predefinedRules[ SMatchMakeParams::eMMPR_GeoLocation ].bEnabled = true;
					pThresholdName = params.predefinedRules[ SMatchMakeParams::eMMPR_GeoLocation ].pThreshold;
				}
				else if( !stricmp( paramName, "SkillRule" ) )
				{
					params.predefinedRules[ SMatchMakeParams::eMMPR_SkillRule ].bEnabled = true;
					pThresholdName = params.predefinedRules[ SMatchMakeParams::eMMPR_SkillRule ].pThreshold;
				}
				//generic rules, attributes for these always set below
				else if( !stricmp( paramName, "playlist" ) )
				{
					params.rules[ SMatchMakeParams::eMMR_Playlist ].bEnabled = true;
					pThresholdName = params.rules[ SMatchMakeParams::eMMR_Playlist ].pThreshold;
				}
				else if( !stricmp( paramName, "variant" ) )
				{
					params.rules[ SMatchMakeParams::eMMR_Variant ].bEnabled = true;
					pThresholdName = params.rules[SMatchMakeParams::eMMR_Variant].pThreshold;
				}
				else if( !stricmp( paramName, "mode" ) )
				{
					params.rules[ SMatchMakeParams::eMMR_Mode ].bEnabled = true;
					pThresholdName = params.rules[SMatchMakeParams::eMMR_Mode].pThreshold;
				}
				else if( !stricmp( paramName, "ranked" ) )
				{
					params.rules[ SMatchMakeParams::eMMR_Ranked ].bEnabled = true;
					pThresholdName = params.rules[SMatchMakeParams::eMMR_Ranked].pThreshold;
				}
				else if( !stricmp( paramName, "squad" ) )
				{
					params.rules[ SMatchMakeParams::eMMR_Squad ].bEnabled = true;
					pThresholdName = params.rules[SMatchMakeParams::eMMR_Squad].pThreshold;
				}
				else if (!stricmp( paramName, "ProfileGameModes" ))
				{
					bUseProfileGameModes = true;
				}
				
				//set the threshold name for all rules in the same way
				if( pThresholdName )
				{
					const char* sourceThreshold = NULL;
					if( sourceThreshold = node->getAttr( "ThresholdName" ) )
					{
						cry_strncpy( pThresholdName, sourceThreshold, IC3_MATCHMAKING_RULE_MAX_THRESHOLD_LENGTH );
					}
				}
			}
		}
	}

	//always set the 'generic' attributes, so other clients can find this info on us if they are interested
	CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
	const SPlaylist *pPlaylist = pPlaylistManager->GetCurrentPlaylist();
	if( pPlaylist )
	{
		strcpy_s( params.rules[SMatchMakeParams::eMMR_Playlist].pAttribute, IC3_MATCHMAKING_RULE_MAX_ATTRIBUTE_LENGTH, pPlaylist->GetUniqueName() );
		cry_sprintf(params.rules[SMatchMakeParams::eMMR_Variant].pAttribute, IC3_MATCHMAKING_RULE_MAX_ATTRIBUTE_LENGTH, "%u", pPlaylistManager->GetActiveVariantIndex());
	
		//extra parameter for useful census information
		int activeVariantIndex = pPlaylistManager->GetActiveVariantIndex();
		if( activeVariantIndex >= PAT_MAX_VARIANTS )
		{
			CryFatalError( "CGameLobby::DoMatchMake  Error, setting variant index %d which we can't deal with as PAT_MAX_VARIANTS is %d. Should be increased", activeVariantIndex, PAT_MAX_VARIANTS );
		}
		else
		{
			int playlistVariantID = pPlaylistManager->GetPlaylistIndex( pPlaylist->id ) * PAT_MAX_VARIANTS + activeVariantIndex;
			cry_sprintf(params.rules[SMatchMakeParams::eMMR_Playlist_Variant_Id].pAttribute, IC3_MATCHMAKING_RULE_MAX_ATTRIBUTE_LENGTH, "%d", playlistVariantID );
		}
	}
	CStatsEntityIdRegistry *pIdRegistry = g_pGame->GetStatsEntityIdRegistry();
	if (pIdRegistry)
	{
		if (!m_quickMatchGameRules.empty())
		{
			uint16 modeId = pIdRegistry->GetGameModeId(m_quickMatchGameRules.c_str());
			cry_sprintf(params.rules[SMatchMakeParams::eMMR_Mode].pAttribute, IC3_MATCHMAKING_RULE_MAX_ATTRIBUTE_LENGTH, "%u", modeId);
		}
		else
		{
			params.rules[SMatchMakeParams::eMMR_Mode].pAttribute[0] = '\0';
		}

		const char *pRanked = m_quickMatchRanked ? "1" : "0";
		cry_strncpy(params.rules[SMatchMakeParams::eMMR_Ranked].pAttribute, pRanked, IC3_MATCHMAKING_RULE_MAX_ATTRIBUTE_LENGTH);
	}
	int numMembersInSquad = g_pGame->GetSquadManager()->GetSessionNames()->Size();
	numMembersInSquad = CLAMP(numMembersInSquad, BLAZE_SQUAD_SIZE_RULE_LIMIT_MIN, BLAZE_SQUAD_SIZE_RULE_LIMIT_MAX);
	cry_sprintf(params.rules[SMatchMakeParams::eMMR_Squad].pAttribute, IC3_MATCHMAKING_RULE_MAX_ATTRIBUTE_LENGTH, "%u", numMembersInSquad);

	SGameModeDetails *pDisallowedGameModes = NULL;
	int numGameModes = 0;

	SGameModeDetails gameModes[eMPGM_NUM_GAMEMODES];
	if (bUseProfileGameModes)
	{
		CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions();
		int disallowedIndex = 0;
		for (int i = 0; i < (int) CGameLobby::eMPGM_NUM_GAMEMODES; ++ i)
		{
			const char *pGameModeName = CGameLobby::GetMPGameModeName(i);
			char optionName[64];
			cry_sprintf(optionName, sizeof(optionName), "MP/%s", pGameModeName);
			COption *pOption = pProfileOptions->GetOption(optionName);
			if (pOption && !stricmp(pOption->Get().c_str(), "0"))
			{
				gameModes[numGameModes].pName = pGameModeName;
				gameModes[numGameModes].activeType = m_quickMatchRanked ? SGameModeDetails::eAT_Ranked : SGameModeDetails::eAT_UnRanked;
				++ numGameModes;
			}
		}
		if (numGameModes)
		{
			pDisallowedGameModes = &gameModes[0];
		}
	}

#if GAME_CONNECTION_TRACKER_ENABLED
	CGameConnectionTracker* pConnectionTracker = g_pGame->GetGameConnectionTracker();
	if(pConnectionTracker)
	{
		pConnectionTracker->SetCurrentConnectionMethod(eCM_MatchMake);
	}
#endif

	return pC3MatchMaking->MatchMake(params, pDisallowedGameModes, numGameModes, &taskId, CGameLobby::MatchMakeCallback, this);
}

//-------------------------------------------------------------------------
/*static*/ void CGameLobby::MatchMakeCallback( CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3MatchMakingResult *pResult, void *arg )
{
	CGameLobby *pThis = (CGameLobby*)arg;

	bool successfulMatchMake = false;

	

	CryLog("CGameLobby::MatchMakeCallback() result=%u", error);
	if (pThis->NetworkCallbackReceived(taskID, error))
	{
		CryLog("  matchMaking result=%u", pResult->result);

		if (pResult->result != eMR_Failed)
		{
			pThis->SetState(eLS_Initializing);		// Need to go through the initialising state before we reach the lobby state

			bool bServer = 
#if !defined(PURE_CLIENT)
				(pResult->result == eMR_CreatedGame);
#else
				false;
#endif

			pThis->InitMatchMakingSession(pResult->h, pResult->sessionId, bServer);

			successfulMatchMake = true;

#if GAME_CONNECTION_TRACKER_ENABLED
			CGameConnectionTracker* pConnectionTracker = g_pGame->GetGameConnectionTracker();
			if(pConnectionTracker)
			{
				pConnectionTracker->Event_MatchMakingSuccess();
			}
#endif
		}
	}

	if( !successfulMatchMake )
	{
#if GAME_CONNECTION_TRACKER_ENABLED
		CGameConnectionTracker* pConnectionTracker = g_pGame->GetGameConnectionTracker();
		if(pConnectionTracker)
		{
			pConnectionTracker->Event_MatchMakingFailed();
		}
#endif
		pThis->m_matchMakeAttempt++;
		pThis->m_taskQueue.AddTask(CLobbyTaskQueue::eST_MatchMake, true);
	}
}

//-------------------------------------------------------------------------
void CGameLobby::InitMatchMakingSession( CrySessionHandle h, CrySessionID id, bool bIsHost )
{
	m_server = bIsHost;

	SetCurrentSession(h);
	SetCurrentId(id, true, false);

	if (bIsHost)
	{
		CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
		uint32 playListSeed = (uint32)(gEnv->pTimer->GetFrameStartTime(ITimer::ETIMER_UI).GetValue());
		playListSeed &= 0x7FFFFFFF;	// Make sure this doesn't become negative when converted to int32
		if( pPlaylistManager )
		{
			ILevelRotation* pLevelRotation = pPlaylistManager->GetLevelRotation();
			if( pLevelRotation != NULL )
			{
				pLevelRotation->Initialise( playListSeed );
			}
		}
		m_playListSeed = playListSeed;
		

		CryLog("  we're the server");
		SetupSessionData();
		m_taskQueue.AddTask(CLobbyTaskQueue::eST_SessionSetLocalFlags, false);

		CSquadManager *pSquadManager = g_pGame->GetSquadManager();
		if (pSquadManager)
		{
			pSquadManager->SetGameType(CSquadManager::eGT_Public);
		}
	}
	else
	{
		cry_sprintf(m_joinCommand, sizeof(m_joinCommand), "connect <session>%08X,0.0.0.0:0", h);
		m_bNeedToSetAsElegibleForHostMigration = true;
	}

	SetState(eLS_Lobby);
}

#if USE_BLAZE
/*static*/  void CGameLobby::StartJoiningGameByPlaygroupCb( UCryLobbyEventData eventData, void *pArg )
{
	CFlashFrontEnd *menu = g_pGame->GetFlashMenu();
	CMPMenuHub *mpMenuHub = menu ? menu->GetMPMenu() : NULL;
	if (mpMenuHub)
	{
		mpMenuHub->ShowLoadingDialog("JoinSession");
	}

	CGameLobby *pThis = (CGameLobby*)pArg;
	pThis->m_bJoiningByPlaygroup = true;
}

//-------------------------------------------------------------------------
/*static*/  void CGameLobby::JoiningGameByPlaygroupResultCb( UCryLobbyEventData eventData, void *pArg )
{
	CryLog( "CGameLobby::JoiningGameByPlaygroupResultCb, result %d isHost=%s", eventData.pJoinedByPlaygroupData->m_error, eventData.pJoinedByPlaygroupData->m_bIsHost ? "true" : "false" );

	CFlashFrontEnd *menu = g_pGame->GetFlashMenu();
	CMPMenuHub *mpMenuHub = menu ? menu->GetMPMenu() : NULL;
	if (mpMenuHub)
	{
		mpMenuHub->HideLoadingDialog("JoinSession");
	}

	CGameLobby *pThis = (CGameLobby*)pArg;

	if (eventData.pJoinedByPlaygroupData->m_error == eCLE_Success)
	{
		ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
		ICryMatchMaking* pMatchmaking = pLobby->GetMatchMaking();

		if (pThis->m_currentSession != CrySessionInvalidHandle)
		{
			// Need to start tracking a new session, get rid of the old one.
			CryLog("  deleting existing session");
			pMatchmaking->SessionDelete(pThis->m_currentSession, NULL, NULL, NULL);
		}

		CSquadManager *pSquadManager = g_pGame->GetSquadManager();
		if (!gEnv->bMultiplayer || !pSquadManager || !pSquadManager->InSquad() || !pSquadManager->HaveSquadMates() || pSquadManager->IsLeavingSquad())
		{
			CryLog("  shouldn't be in session");
			pMatchmaking->SessionDelete(eventData.pJoinedByPlaygroupData->m_session, NULL, NULL, NULL);
			return;
		}

		CrySessionHandle session = eventData.pJoinedByPlaygroupData->m_session;
		CrySessionID sessionID = pMatchmaking->SessionGetCrySessionIDFromCrySessionHandle( session );

		pThis->SetState( eLS_Initializing );		// Need to go through the initialising state before we reach the lobby state

		CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
		for (int i = 0; i < eventData.pJoinedByPlaygroupData->m_numAttributes; ++ i)
		{
			if (!stricmp(eventData.pJoinedByPlaygroupData->m_attributes[i].strName, "playlist"))
			{
				const SPlaylist *pPlaylist = pPlaylistManager->GetPlaylistByUniqueName(eventData.pJoinedByPlaygroupData->m_attributes[i].strAttribute);
				CryLog("  playlist=%s (found=%s)", eventData.pJoinedByPlaygroupData->m_attributes[i].strAttribute, pPlaylist ? "true" : "false");
				if (pPlaylist)
				{
					pPlaylistManager->ChoosePlaylistById(pPlaylist->id);
				}
			}
			else if (!stricmp(eventData.pJoinedByPlaygroupData->m_attributes[i].strName, "variant"))
			{
				CryLog("  variant=%s", eventData.pJoinedByPlaygroupData->m_attributes[i].strAttribute);
				int variantIndex = atoi(eventData.pJoinedByPlaygroupData->m_attributes[i].strAttribute);
				pPlaylistManager->ChooseVariant(variantIndex);
			}
		}

		pThis->InitMatchMakingSession(session, sessionID, eventData.pJoinedByPlaygroupData->m_bIsHost);

#if GAME_CONNECTION_TRACKER_ENABLED
		CGameConnectionTracker* pConnectionTracker = g_pGame->GetGameConnectionTracker();
		if(pConnectionTracker)
		{
			pConnectionTracker->SetCurrentConnectionMethod(eCM_SquadJoinedGame);
		}
#endif
	}
	else
	{
		pThis->JoinServerFailed(eventData.pJoinedByPlaygroupData->m_error, CrySessionInvalidID);
	}

	pThis->m_bJoiningByPlaygroup = false;
}

//-------------------------------------------------------------------------
/*static*/  void CGameLobby::LeaveGameByPlaygroupCb( UCryLobbyEventData eventData, void *pArg )
{
	CryLog("CGameLobby::LeaveGameByPlaygroupCb()");
	g_pGame->GetSquadManager()->LeavingSessionWithSquad();
	MatchmakingSessionClosed(eventData, pArg, CErrorHandling::eNFE_TakenSquadOutOfSession);
}

//-------------------------------------------------------------------------
void CGameLobby::MakeGameReport()
{
	if( CGameRules *pGameRules = g_pGame->GetGameRules() )
	{
		if( IGameRulesPlayerStatsModule *pStatsModule = pGameRules->GetPlayerStatsModule() )
		{
			CPersistantStats::SMVPCompare mvpCompare( 0, 0, 0, 0, 0 );
			EGameMode gamemode = pGameRules->GetGameMode();
			SGameReport_Player* pMVPsReport = NULL;

			int numPlayers = pStatsModule->GetNumPlayerStats();
			for( int iStats = 0; iStats < numPlayers; ++iStats )
			{
				const SGameRulesPlayerStat *pPlayerStats = pStatsModule->GetNthPlayerStats( iStats );
				if( pPlayerStats )
				{
					IActor* pActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor( pPlayerStats->playerId );
					int chanId = pActor->GetChannelId();
					//0 channel Id is invalid, possible a dummy player
					if( chanId )
					{
						if(SGameReport_Player* pReport = CreatePlayerReport( chanId ))
						{
							pReport->kills = pPlayerStats->kills;
							pReport->deaths = pPlayerStats->deaths;

							//NB these points might not be "highest ever score for mode/map" which i think is what highscore should be set to.
							if (pPlayerStats->points <= 0xFFFF)
							{
								pReport->highscore = (uint16)pPlayerStats->points;
							}
							else
							{
								pReport->highscore = 0xFFFF;
							}

							CPersistantStats::SMVPCompare currentCompare( pPlayerStats->kills, pPlayerStats->deaths, pPlayerStats->assists, pPlayerStats->points, pPlayerStats->gamemodePoints );
							if( mvpCompare.CompareForMVP( gamemode, currentCompare ) == false )
							{
								mvpCompare = currentCompare;
								pMVPsReport = pReport;
							}
						}
					}		
				}
			}

			if( pMVPsReport )
			{
				pMVPsReport->mvp = 1;
			}
		}
	}
}

//-------------------------------------------------------------------------
ECryLobbyError CGameLobby::DoReportGame( CryLobbyTaskID &taskId )
{
	ICrysis3Lobby *pLobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby();
	ICrysis3MatchMaking *pC3MatchMaking = pLobby->GetCrysis3MatchMaking();

	int numPlayerReports = m_playerReports.size();
	SGameReport_Player *pPlayerReports = (numPlayerReports > 0) ? &m_playerReports[0] : NULL;
	SGameReport_Game *pGameReport = &m_gameReport;

#ifndef _RELEASE
	CryLog("CGameLobby::DoReportGame()");
	CryLog("  game stats:");
	CryLog("    map=%d, mode=%d", pGameReport->mapId, pGameReport->modeId);
	CryLog("  player stats:");
	for (int i = 0; i < numPlayerReports; ++ i)
	{
		CryLog("    player %d ('%s')", i, pPlayerReports[i].playerId.get()->GetGUIDAsString().c_str());
		CryLog("      kills=%u, deaths=%u, highscore=%u, gamesPlayed=%u, gamesWon=%u, gamesLost=%u, gamesDrawn=%u, mvp=%u", 
				 pPlayerReports[i].kills, pPlayerReports[i].deaths,
				pPlayerReports[i].highscore, pPlayerReports[i].gamesPlayed, pPlayerReports[i].gamesWon, 
				pPlayerReports[i].gamesLost, pPlayerReports[i].gamesDrawn, pPlayerReports[i].mvp);
	}
#endif

	ECryLobbyError retVal = pC3MatchMaking->ReportGame(m_currentSession, pGameReport, pPlayerReports, numPlayerReports, &taskId, CGameLobby::ReportGameCallback, this);

	return retVal;
}

//-------------------------------------------------------------------------
ECryLobbyError CGameLobby::DoReportGameOffline( CryLobbyTaskID &taskId )
{
	assert( !gEnv->IsDedicated() );	

	ECryLobbyError retVal = eCLE_Success;
	
	m_localPlayerOfflineReport.playerId = GetLocalUserId();
		
	CryLog(" local player offline report ('%s')", m_localPlayerOfflineReport.playerId.get()->GetGUIDAsString().c_str());
	CryLog("      xp=%u, timePlayed=%u, skillRank=%u", 
		m_localPlayerOfflineReport.xp, m_localPlayerOfflineReport.timePlayed, m_localPlayerOfflineReport.skillrank);
	CryLog("      weapons:");
	SGameReport_Weapon *pWeaponReport = m_localPlayerOfflineReport.pWeaponReports;
	while (pWeaponReport)
	{
		CryLog("        id=%u, headshotKills=%u, headshots=%u, kills=%u, deaths=%u, hits=%u, shots=%u, silencedShots=%u, timeUsed=%u, usageCount=%u",
			pWeaponReport->weaponId, pWeaponReport->headshotKills, 
			pWeaponReport->headshots, pWeaponReport->kills, pWeaponReport->deaths,
			pWeaponReport->hits, pWeaponReport->shots,
			pWeaponReport->silencedShots, pWeaponReport->timeUsed,
			pWeaponReport->usageCount);
		pWeaponReport = pWeaponReport->pNext;
	}

	CStatsEntityIdRegistry *pIdRegistry = g_pGame->GetStatsEntityIdRegistry();

	m_localPlayerOfflineReport.modeId = pIdRegistry->GetGameModeId(GetCurrentGameModeName());
	const char *pLevelName = GetCurrentLevelName();
	const char *pStrippedLevelName = strstr(pLevelName, "/");
	m_localPlayerOfflineReport.mapId = pIdRegistry->GetMapId(pStrippedLevelName ? (pStrippedLevelName + 1) : pLevelName);

	retVal = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby()->GetCrysis3Stats()->SavePlayerOfflineStats( g_pGame->GetExclusiveControllerDeviceIndex(), &m_localPlayerOfflineReport, &taskId, CGameLobby::ReportPlayerOfflineCallback, this );

	return retVal;
}

//-------------------------------------------------------------------------
/*static*/ void CGameLobby::ReportGameCallback( CryLobbyTaskID taskID, ECryLobbyError error, void *arg )
{
	CGameLobby *pThis = (CGameLobby*)arg;

	CryLog("CGameLobby::ReportGameCallback() result=%u", error);
	if (!pThis->NetworkCallbackReceived(taskID, error))
	{
		pThis->LeaveSession(true, false);
		g_pGame->GetWarnings()->AddWarning("SessionNotAvailable", NULL);		// Wants a real warning box
	}
	pThis->ClearPlayerReports();
}

//static-------------------------------------------------------------------------
void CGameLobby::ReportPlayerOfflineCallback( CryLobbyTaskID taskID, ECryLobbyError error, void *arg )
{
	CGameLobby *pThis = (CGameLobby*)arg;

	CryLog("CGameLobby::ReportPlayerOfflineCallback() result=%u", error);
	if (!pThis->NetworkCallbackReceived(taskID, error))
	{
		pThis->LeaveSession(true, false);
		g_pGame->GetWarnings()->AddWarning("SessionNotAvailable", NULL);		// Wants a real warning box
	}

	pThis->ClearPlayerOfflineReport();
}

//-------------------------------------------------------------------------
SGameReport_Player * CGameLobby::CreatePlayerReport( uint32 channelId )
{
	SGameReport_Player *pResult = GetPlayerReport(channelId);
	if (!pResult)
	{
		CryUserID userId = GetUserIDFromChannelID(channelId);
		if ((userId != CryUserInvalidID) && (m_playerReports.size() < m_playerReports.max_size()))
		{
			m_playerReports.push_back();

			pResult = &m_playerReports[m_playerReports.size() - 1];
			pResult->playerId = userId;
		}
	}
	return pResult;
}

//-------------------------------------------------------------------------
SGameReport_Player * CGameLobby::GetPlayerReport( int channelId )
{
	CryUserID userId = GetUserIDFromChannelID(channelId);
	int numUsers = m_playerReports.size();
	for (int i = 0; i < numUsers; ++ i)
	{
		if (m_playerReports[i].playerId == userId)
		{
			return &m_playerReports[i];
		}
	}
	return NULL;
}

//-------------------------------------------------------------------------
SGameReport_Player * CGameLobby::GetLocalPlayerReport()
{
	SCryMatchMakingConnectionUID conId = m_nameList.m_sessionNames[0].m_conId;
	SGameReport_Player *pReport = GetPlayerReport(conId.m_uid);
	return pReport;
}

//-------------------------------------------------------------------------
SGameReport_PlayerOffline * CGameLobby::GetLocalPlayerOfflineReport()
{
	return &m_localPlayerOfflineReport;
}


//-------------------------------------------------------------------------
SGameReport_Weapon * CGameLobby::GetWeaponReport( uint16 weaponId )
{
	SGameReport_Weapon *pWeaponReport = NULL;
	SGameReport_PlayerOffline *pPlayerReport = GetLocalPlayerOfflineReport();
	if (pPlayerReport)
	{
		pWeaponReport = pPlayerReport->pWeaponReports;

		while (pWeaponReport)
		{
			if (pWeaponReport->weaponId == weaponId)
			{
				return pWeaponReport;
			}
			pWeaponReport = pWeaponReport->pNext;
		}

		ScopedSwitchToGlobalHeap useGlobalHeap;
		pWeaponReport = new SGameReport_Weapon();
		pWeaponReport->weaponId = weaponId;
		pWeaponReport->pNext = pPlayerReport->pWeaponReports;
		pPlayerReport->pWeaponReports = pWeaponReport;
	}
	return pWeaponReport;
}

//-------------------------------------------------------------------------
SGameReport_Perk * CGameLobby::GetPerkReport( uint16 perkId )
{
	SGameReport_Perk *pPerkReport = NULL;
	SGameReport_PlayerOffline *pPlayerReport = GetLocalPlayerOfflineReport();
	if (pPlayerReport)
	{
		pPerkReport = pPlayerReport->pPerkReports;
		while (pPerkReport)
		{
			if (pPerkReport->perkId == perkId)
			{
				return pPerkReport;
			}
			pPerkReport = pPerkReport->pNext;
		}

		ScopedSwitchToGlobalHeap useGlobalHeap;
		pPerkReport = new SGameReport_Perk();
		pPerkReport->perkId = perkId;
		pPerkReport->pNext = pPlayerReport->pPerkReports;
		pPlayerReport->pPerkReports = pPerkReport;
	}
	return pPerkReport;
}

//-------------------------------------------------------------------------
SGameReport_KillsByDamageType* CGameLobby::GetKillsByDamageTypeReport( int channelId, uint16 damageTypeId )
{
	SGameReport_KillsByDamageType *pReport = NULL;
	SGameReport_PlayerOffline *pPlayerReport = GetLocalPlayerOfflineReport();
	if (pPlayerReport)
	{
		pReport = pPlayerReport->pKillsByDamageTypeReports;
		while (pReport)
		{
			if (pReport->damageTypeId == damageTypeId)
			{
				return pReport;
			}
			pReport = pReport->pNext;
		}

		ScopedSwitchToGlobalHeap useGlobalHeap;
		pReport = new SGameReport_KillsByDamageType();
		pReport->damageTypeId = damageTypeId;
		pReport->pNext = pPlayerReport->pKillsByDamageTypeReports;
		pPlayerReport->pKillsByDamageTypeReports = pReport;
	}
	return pReport;
}

//-------------------------------------------------------------------------
void CGameLobby::ClearPlayerReports()
{
	m_playerReports.clear();
}

//-------------------------------------------------------------------------
void CGameLobby::ClearPlayerOfflineReport()
{
	SGameReport_Weapon *pWeaponReport = m_localPlayerOfflineReport.pWeaponReports;
	while (pWeaponReport)
	{
		SGameReport_Weapon *pPrev = pWeaponReport;
		pWeaponReport = pWeaponReport->pNext;
		delete pPrev;
	}

	SGameReport_Perk *pPerkReport = m_localPlayerOfflineReport.pPerkReports;
	while (pPerkReport)
	{
		SGameReport_Perk *pPrev = pPerkReport;
		pPerkReport = pPerkReport->pNext;
		delete pPrev;
	}

	SGameReport_KillsByDamageType *pKillsByDamageTypeReport = m_localPlayerOfflineReport.pKillsByDamageTypeReports;
	while (pKillsByDamageTypeReport)
	{
		SGameReport_KillsByDamageType *pPrev = pKillsByDamageTypeReport;
		pKillsByDamageTypeReport = pKillsByDamageTypeReport->pNext;
		delete pPrev;
	}

	m_localPlayerOfflineReport.pWeaponReports = NULL;
	m_localPlayerOfflineReport.pPerkReports = NULL;
	m_localPlayerOfflineReport.pKillsByDamageTypeReports = NULL; 
	m_localPlayerOfflineReport.timePlayed = 0;
	m_localPlayerOfflineReport.xp = 0;
}

//-------------------------------------------------------------------------
ECryLobbyError CGameLobby::DoUpdateGameAttributes( CryLobbyTaskID &taskId )
{
	CStatsEntityIdRegistry *pIdRegistry = g_pGame->GetStatsEntityIdRegistry();
	
	uint16 modeId = pIdRegistry->GetGameModeId(GetCurrentGameModeName());
	const char *pLevelName = GetCurrentLevelName();
	const char *pStrippedLevelName = strstr(pLevelName, "/");
	uint16 mapId = pIdRegistry->GetMapId(pStrippedLevelName ? (pStrippedLevelName + 1) : pLevelName);
	CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
	uint16 variantId = (uint16) pPlaylistManager->GetActiveVariantIndex();
	bool bRanked = IsRankedGame();

	int maxNewSquadSize = BLAZE_SQUAD_SIZE_RULE_LIMIT_MAX;
	if (m_isTeamGame)
	{
		maxNewSquadSize = m_teamBalancing.GetMaxNewSquadSize();
	}
	maxNewSquadSize = CLAMP(maxNewSquadSize, BLAZE_SQUAD_SIZE_RULE_LIMIT_MIN, BLAZE_SQUAD_SIZE_RULE_LIMIT_MAX);		// limits imposed by blaze server config

	ICrysis3Lobby *pLobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby();
	ICrysis3MatchMaking *pC3MatchMaking = pLobby->GetCrysis3MatchMaking();
	
	CryLog("CGameLobby::DoUpdateGameAttributes() setting modeId=%u, mapId=%u, ranked=%s, maxNewSquadSize=%d", modeId, mapId, bRanked ? "true" : "false", maxNewSquadSize);
	return pC3MatchMaking->SetupGameAttributes(m_currentSession, modeId, mapId, variantId, bRanked, maxNewSquadSize, &taskId, UpdateGameAttributesCb, this);
}

//-------------------------------------------------------------------------
void CGameLobby::UpdateGameAttributesCb( CryLobbyTaskID taskID, ECryLobbyError error, void *arg )
{
	CryLog("CGameLobby::UpdateGameAttributesCb() result=%u", error);
	CGameLobby *pThis = (CGameLobby*)arg;
	pThis->NetworkCallbackReceived(taskID, error);
}

//-------------------------------------------------------------------------
void CGameLobby::ChangeTelemetryGameplaySession( CrySessionHandle h )
{
	if( gEnv->IsEditor() == false )
	{
		if( ICrysis3Lobby* pC3Lobby = gEnv->pLobby->GetLobbyService( gEnv->pLobby->GetLobbyServiceType() )->GetCrysis3Lobby() )
		{
			if( ICrysis3PartnerTelemetry* pTelemetry = pC3Lobby->GetPartnerTelemetry() )
			{
				const char* pLevelName = GetCurrentLevelName();
				const char* pStrippedLevelName = strstr(pLevelName, "/");

				const char* pModeName = GetCurrentGameModeName();

				if( pStrippedLevelName )
				{
					//we want to start the string after the / we searched for
					pStrippedLevelName++;
				}
				else
				{
					pStrippedLevelName = pLevelName;
				}

				if( h != CrySessionInvalidHandle )
				{
					pTelemetry->StartGameSessionEvent( ICrysis3PartnerTelemetry::eGD_None, true, pStrippedLevelName, pModeName, h );
				}
				else
				{
					pTelemetry->EndGameSessionEvent();
				}
			}
		}
	}
}

//-------------------------------------------------------------------------
ECryLobbyError CGameLobby::DoReplayGame( CryLobbyTaskID &taskId )
{
	ICrysis3Lobby *pLobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby();
	ICrysis3MatchMaking *pC3MatchMaking = pLobby->GetCrysis3MatchMaking();

	return pC3MatchMaking->ReplayGame(m_currentSession, &taskId, CGameLobby::ReplayGameCallback, this);
}

//-------------------------------------------------------------------------
/* static */ void CGameLobby::ReplayGameCallback( CryLobbyTaskID taskID, ECryLobbyError error, void *arg )
{
	CryLog("CGameLobby::ReplayGameCallback() result=%u", error);
	CGameLobby *pThis = (CGameLobby*)arg;
	pThis->NetworkCallbackReceived(taskID, error);
}
#endif

//-------------------------------------------------------------------------
bool CGameLobby::IsTaskInQueue( CLobbyTaskQueue::ESessionTask task ) const
{
	return m_taskQueue.HasTask(task);
}

//-------------------------------------------------------------------------
void CGameLobby::SetPasswordedGame( bool enable )
{
	if (m_passwordGame != enable)
	{
		m_passwordGame = enable;
		m_gameLobbyMgr->SetRankedGame(IsRankedGame());
	}
}

//-------------------------------------------------------------------------
bool CGameLobby::IsRankedGame() const
{
	CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
	return !IsPrivateGame() && !IsPasswordedGame() && (!pPlaylistManager || !pPlaylistManager->IsUsingCustomVariant());
}

//-------------------------------------------------------------------------
void CGameLobby::OnSystemEvent( ESystemEvent event,UINT_PTR wparam,UINT_PTR lparam )
{
	switch (event)
	{
	case ESYSTEM_EVENT_LEVEL_LOAD_ERROR:
		{
			m_bAllowPakPrecaching = true;
			ClearLoggedPrecachedPaks("Loading Error");
		}
	case ESYSTEM_EVENT_LEVEL_LOAD_END:
		{
			m_bAllowPakPrecaching = false;
			ClearLoggedPrecachedPaks("Loading Error");
		}
		break;
	case ESYSTEM_EVENT_LEVEL_UNLOAD:
		{
			m_bAllowPakPrecaching = true;
		}
		break;
	case ESYSTEM_EVENT_LEVEL_LOAD_START_LOADINGSCREEN:
		{
			m_bCanAbortLoading = false;
		}
		break;
	}
}

//-------------------------------------------------------------------------
void CGameLobby::JoinServerByUser( CryUserID userId, bool invited )
{
	if (m_currentSession != CrySessionInvalidHandle)
	{
		int numPlayers = m_nameList.Size();
		for (int i = 0; i < numPlayers; ++ i)
		{
			if (m_nameList.m_sessionNames[i].m_userId == userId)
			{
				CryLog("CGameLobby::JoinServerByUser() already in the right game");
				g_pGame->GetWarnings()->AddWarning("InviteFailedAlreadyInSession", NULL);
				return;
			}
		}

		LeaveSession(false, false);
	}

	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	if (pSquadManager && pSquadManager->HaveSquadMates() && !pSquadManager->InCharge())
	{
		pSquadManager->RequestLeaveSquad();
	}

	CancelLobbyTask(CLobbyTaskQueue::eST_MatchMake);
	SetMatchmakingGame(false);

	m_pendingConnectUserId = userId;
	m_invited = invited;

	m_taskQueue.AddTask(CLobbyTaskQueue::eST_LookupGameByUser, false);

	CryLog("CGameLobby::JoinServerByUser %s", userId.get()->GetGUIDAsString().c_str());

#if GAME_CONNECTION_TRACKER_ENABLED
	CGameConnectionTracker* pConnectionTracker = g_pGame->GetGameConnectionTracker();
	if(pConnectionTracker)
	{
		pConnectionTracker->SetCurrentConnectionMethod(invited ? eCM_AcceptFriendInvite : eCM_JoinFriendsGame);
	}
#endif
}

//-------------------------------------------------------------------------
void CGameLobby::UpdateTeams()
{
	if (m_server)
	{
		bool bChanged = false;
		int numPlayers = m_nameList.Size();
		for (int i = 0; i < numPlayers; ++ i)
		{
			SSessionNames::SSessionName *pPlayer = &m_nameList.m_sessionNames[i];
			uint8 teamId = m_teamBalancing.GetTeamId(pPlayer->m_conId);
			if (teamId != pPlayer->m_teamId)
			{
				pPlayer->m_teamId = teamId;
				bChanged = true;
			}
		}
		if (bChanged)
		{
			SendPacket(eGUPD_SetTeam);
			m_nameList.m_dirty = true;
		}
		m_taskQueue.AddTask(CLobbyTaskQueue::eST_UpdateGameAttributes, true);
	}
}

//-------------------------------------------------------------------------
void CGameLobby::RemoveBlankNameEntries()
{
	uint32 numPlayers = m_nameList.m_sessionNames.size();
	for (uint32 i = 0; i < numPlayers; ++ i)
	{
		if (m_nameList.m_sessionNames[i].m_name[0] == 0)
		{
			m_teamBalancing.RemovePlayer(m_nameList.m_sessionNames[i].m_conId);
			m_nameList.m_sessionNames.removeAt(i);
			-- i;
			-- numPlayers;
		}
	}
}

//-------------------------------------------------------------------------
void CGameLobby::OnPlayerSpawned( int channelId )
{
	SCryMatchMakingConnectionUID uid = GetConnectionUIDFromChannelID(channelId);
	if (uid != CryMatchMakingInvalidConnectionUID)
	{
		if (m_nameList.Find(uid) != SSessionNames::k_unableToFind)
		{
			m_teamBalancing.OnPlayerSpawned(uid);
			if (m_server)
			{
				m_taskQueue.AddTask(CLobbyTaskQueue::eST_UpdateGameAttributes, true);
			}
		}
	}
}

//-------------------------------------------------------------------------
void CGameLobby::OnPlayerSwitchedTeam( int channelId, int teamId )
{
	SCryMatchMakingConnectionUID uid = GetConnectionUIDFromChannelID(channelId);
	if (uid != CryMatchMakingInvalidConnectionUID)
	{
		m_teamBalancing.OnPlayerSwitchedTeam(uid, (uint8) teamId);
	}
}

//-------------------------------------------------------------------------
void CGameLobby::RegisterGameLobbyEventListener(IGameLobbyEventListener *pListener)
{
	stl::push_back_unique(m_gameLobbyEventListeners, pListener);
}

//-------------------------------------------------------------------------
void CGameLobby::UnregisterGameLobbyEventListener(IGameLobbyEventListener *pListener)
{
	stl::find_and_erase(m_gameLobbyEventListeners, pListener);
}

// Sent out Game Lobby Event Listeners
void CGameLobby::EventInsertedUser(CryUserID inUserId, const char *inUserName)
{
	const size_t numListeners = m_gameLobbyEventListeners.size();
	for (size_t i = 0; i < numListeners; ++ i)
	{
		m_gameLobbyEventListeners[i]->InsertedUser(inUserId, inUserName);
	}
}

// Sent out Game Lobby Event Listeners
void CGameLobby::EventSessionChanged(const CrySessionHandle inOldSession, const CrySessionHandle inNewSession)
{
	const size_t numListeners = m_gameLobbyEventListeners.size();
	for (size_t i = 0; i < numListeners; ++ i)
	{
		m_gameLobbyEventListeners[i]->SessionChanged(inOldSession, inNewSession);
	}
}

#if USE_PC_PREMATCH
//-------------------------------------------------------------------------
void CGameLobby::ForceBalanceTeams()
{
	m_teamBalancing.ForceBalanceTeams();
	UpdateTeams();
}
#endif


#if USE_BLAZE
//-------------------------------------------------------------------------
ECryLobbyError CGameLobby::DoLookupGameByUser( CryLobbyTaskID &taskId )
{
	ICrysis3Lobby *pLobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby();
	ICrysis3MatchMaking *pC3MatchMaking = pLobby->GetCrysis3MatchMaking();
	
	CryLog("CGameLobby::DoLookupGameByUser()");
	return pC3MatchMaking->FindSessionByUserID(m_pendingConnectUserId, &taskId, LookupGameByUserCb, this);
}

//-------------------------------------------------------------------------
void CGameLobby::LookupGameByUserCb( CryLobbyTaskID taskID, ECryLobbyError error, CrySessionID sessionID, SMatchMakeParams* params, void *arg )
{
	CGameLobby *pThis = (CGameLobby*)arg;
	if (pThis->NetworkCallbackReceived(taskID, error))
	{
		pThis->m_pendingConnectSessionId = sessionID;
		pThis->m_taskQueue.AddTask(CLobbyTaskQueue::eST_Join, false);
	}
	else
	{
		if (error == eCLE_InvalidUser)
		{
			// Failed to find the user - they can't be in a session if they don't have a blaze account!
			error = eCLE_UserNotInSession;
		}

		pThis->JoinServerFailed(error, CrySessionInvalidID);
	}

	pThis->m_pendingConnectUserId = CryUserInvalidID;
}
#endif

//-------------------------------------------------------------------------
void CGameLobby::MatchmakingSessionQueueUpdate( UCryLobbyEventData eventData, void *userParam )
{
	CryLog("CGameLobby::MatchmakingSessionQueueUpdate() placeInQueue=%d", eventData.pSessionQueueData->m_placeInQueue);

	CGameLobby *pThis = (CGameLobby*) userParam;

	if (((pThis->m_taskQueue.GetCurrentTask() == CLobbyTaskQueue::eST_Join) || pThis->m_bJoiningByPlaygroup) && !pThis->m_bCancelling )
	{
		CFlashFrontEnd *pFFE = g_pGame->GetFlashMenu();
		if (pFFE)
		{
			CMPMenuHub *pMPMenu = pFFE->GetMPMenu();
			if (pMPMenu && pMPMenu->IsLoadingDialogVisible())
			{
				pMPMenu->HideLoadingDialog("JoinSession");
			}

			CryFixedStringT<16> placeInQueue;
			placeInQueue.Format("%u", eventData.pSessionQueueData->m_placeInQueue);

			CWarningsManager *pWarningsManager = g_pGame->GetWarnings();
			const THUDWarningId warningId = pWarningsManager->GetWarningId("SessionQueue");
			if (!pWarningsManager->IsWarningActive(warningId))
			{
				pWarningsManager->AddWarning(warningId, pThis, placeInQueue.c_str());
			}
			else
			{
				pWarningsManager->UpdateWarningParam(warningId, placeInQueue.c_str());
			}
		}
	}
	else
	{
		ICrysis3MatchMaking *pC3MatchMaking = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby()->GetCrysis3MatchMaking();
		pThis->m_bRequestedLeaveQueue = true;
		pThis->m_bJoiningByPlaygroup = false;
		pC3MatchMaking->LeaveGameQueue();
	}
}

#if USE_BLAZE_PC
//-------------------------------------------------------------------------
ECryLobbyError CGameLobby::DoUpdateGameModes( CryLobbyTaskID &taskId, bool &bTaskStartedOut )
{
	const SPlaylist *pPlaylist = g_pGame->GetPlaylistManager()->GetCurrentPlaylist();
	if (pPlaylist)
	{
		const ILevelRotation::TExtInfoId playlistId = pPlaylist->id;
		ILevelRotation *pRotation = g_pGame->GetIGameFramework()->GetILevelSystem()->FindLevelRotationForExtInfoId(playlistId);
		if (pRotation)
		{
			int numLevels = pRotation->GetLength();
			if (numLevels)
			{
				SGameModeDetails details[eMPGM_NUM_GAMEMODES];

				// Setup modes
				for (int i = 0; i < (int)eMPGM_NUM_GAMEMODES; ++ i)
				{
					details[i].pName = CGameLobby::GetMPGameModeName(i);
					details[i].activeType = SGameModeDetails::eAT_Disabled;
				}

				IGameRulesSystem *pGameRulesSystem = g_pGame->GetIGameFramework()->GetIGameRulesSystem();

				const bool bRanked = IsRankedGame();
				for( int iLevel = 0; iLevel < numLevels; ++iLevel )
				{
					int nModes = pRotation->GetNGameRulesForEntry( iLevel, false );
					for( int iSoureMode = 0; iSoureMode < nModes; ++iSoureMode )
					{
						const char *pGameRulesAlias = pRotation->GetGameRules( iLevel, iSoureMode, false );
						const char *pGameRulesName = pGameRulesSystem->GetGameRulesName( pGameRulesAlias );
						
						for( int jDestMode = 0; jDestMode < (int) eMPGM_NUM_GAMEMODES; ++jDestMode )
						{
							if( ! stricmp( details[ jDestMode ].pName, pGameRulesName ) )
							{
								details[ jDestMode ].activeType = bRanked ? SGameModeDetails::eAT_Ranked : SGameModeDetails::eAT_UnRanked;
								break;
							}
						}
					}
				
				}
				bTaskStartedOut = true;

				ICrysis3Lobby *pLobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby();
				ICrysis3MatchMaking *pC3MatchMaking = pLobby->GetCrysis3MatchMaking();
				return pC3MatchMaking->SessionSetGameModes(m_currentSession, details, (int)eMPGM_NUM_GAMEMODES, &taskId, UpdateGameModesCb, this);
			}
		}
	}

	bTaskStartedOut = false;
	return eCLE_Success;
}

//-------------------------------------------------------------------------
void CGameLobby::UpdateGameModesCb( CryLobbyTaskID taskID, ECryLobbyError error, void *arg )
{
	CryLog("CGameLobby::UpdateGameModesCb() result=%u", error);
	CGameLobby *pThis = (CGameLobby*)arg;
	pThis->NetworkCallbackReceived(taskID, error);
}

#endif

//-------------------------------------------------------------------------
const char* CGameLobby::GetMPGameModeName( int index )
{
	return &s_gameModeNames[index][6];		// Strip the eMPGM_ part
}

#if USE_BLAZE_PC
//-------------------------------------------------------------------------
SDetailedServerInfo* CGameLobby::GetDetailedServerInfo()
{
	return &m_detailedServerInfo; 
}

//-------------------------------------------------------------------------
void CGameLobby::RequestDetailedServerInfo(CrySessionID sessionId)
{
	m_requestedDetailedServerInfoId = sessionId;

	m_taskQueue.AddTask(CLobbyTaskQueue::eST_SessionRequestDetailedInfo, true);
}

//-------------------------------------------------------------------------
void CGameLobby::CancelDetailedServerInfoRequest()
{
	if (!m_taskQueue.HasTaskInProgress() || (m_taskQueue.GetCurrentTask() != CLobbyTaskQueue::eST_SessionRequestDetailedInfo))
	{
		// cancel any versions of this task we have in the queue
		m_taskQueue.CancelTask(CLobbyTaskQueue::eST_SessionRequestDetailedInfo);
	}
	m_requestedDetailedServerInfoId = CrySessionInvalidID;
	m_bDetailedServerInfoWanted = false;
}

//-------------------------------------------------------------------------
ECryLobbyError CGameLobby::DoSetSessionDetailedInfo( CryLobbyTaskID &taskId )
{
	cry_strncpy(m_detailedServerInfo.m_motd, g_pGameCVars->g_messageOfTheDay->GetString(), DETAILED_SESSION_INFO_MOTD_SIZE);
	cry_strncpy(m_detailedServerInfo.m_url, g_pGameCVars->g_serverImageUrl->GetString(), DETAILED_SESSION_INFO_URL_SIZE);

	m_detailedServerInfo.m_customsCount = 0;
	CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
	if (pPlaylistManager)
	{
		CRY_ASSERT(pPlaylistManager->GetGameModeOptionCount() <= DETAILED_SESSION_MAX_CUSTOMS);
		uint32 numCustoms = min((uint32)DETAILED_SESSION_MAX_CUSTOMS, pPlaylistManager->GetGameModeOptionCount());

		m_detailedServerInfo.m_customsCount = (uint16) numCustoms;
		for (uint32 i = 0; i < numCustoms; ++ i)
		{
			uint16 customValue = pPlaylistManager->PackCustomVariantOption(i);
			m_detailedServerInfo.m_customs[i] = customValue;
		}
	}

	ICrysis3MatchMaking *pC3MatchMaking = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby()->GetCrysis3MatchMaking();
	return pC3MatchMaking->SessionSetDetailedInfo(m_currentSession, &m_detailedServerInfo, &taskId, CGameLobby::SessionSetDetailedInfoCallback, this);
}

//-------------------------------------------------------------------------
void CGameLobby::SessionSetDetailedInfoCallback( CryLobbyTaskID taskID, ECryLobbyError error, void *pArg )
{
	CGameLobby* pThis = (CGameLobby*)pArg;
	pThis->NetworkCallbackReceived(taskID, error);
}

//-------------------------------------------------------------------------
ECryLobbyError CGameLobby::DoGetSessionDetailedInfo( CryLobbyTaskID &taskId )
{
	m_bDetailedServerInfoWanted = true;

	ICrysis3MatchMaking *pC3MatchMaking = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby()->GetCrysis3MatchMaking();
	return pC3MatchMaking->SessionGetDetailedInfo(m_requestedDetailedServerInfoId, &taskId, CGameLobby::SessionGetDetailedInfoCallback, this);
}

//-------------------------------------------------------------------------
void CGameLobby::SessionGetDetailedInfoCallback( CryLobbyTaskID taskID, ECryLobbyError error, SDetailedServerInfo *pInfo, void *pArg )
{
	CGameLobby* pThis = (CGameLobby*)pArg;
	if (pThis->NetworkCallbackReceived(taskID, error))
	{
		if (pThis->m_bDetailedServerInfoWanted)
		{
			CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
			if (pPlaylistManager)
			{
				pPlaylistManager->ReadDetailedServerInfo(&pInfo->m_customs[0], pInfo->m_customsCount);
			}

			CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
			if (pFlashMenu != NULL && pFlashMenu->GetCurrentMenuScreen()==eFFES_lobby_browser)
			{
				CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub();
				CUIServerList *pServerList = pMPMenu ? pMPMenu->GetServerListUI() : NULL;
				if (pServerList)
				{
					pServerList->UpdateExtendedInfoPopUp(pFlashMenu->GetFlash(), pInfo);
				}
			}
			pThis->m_detailedServerInfo = *pInfo;
			pThis->m_bDetailedServerInfoWanted = false;
		}
	}
	else if (error != eCLE_TimeOut)
	{
		if (pThis->m_bDetailedServerInfoWanted)
		{
			CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
			if (pFlashMenu != NULL && pFlashMenu->GetCurrentMenuScreen()==eFFES_lobby_browser)
			{
				CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub();
				CUIServerList *pServerList = pMPMenu ? pMPMenu->GetServerListUI() : NULL;
				if (pServerList)
				{
					pServerList->FailedGettingExtendedDetails(pFlashMenu->GetFlash());
				}
			}
			pThis->m_bDetailedServerInfoWanted = false;
		}
	}
}
#endif

//-------------------------------------------------------------------------
void CGameLobby::AbortLoading()
{
	if (m_bCanAbortLoading)
	{
		CFlashFrontEnd *pFFE = g_pGame->GetFlashMenu();
		if (pFFE)
		{
			pFFE->OnLoadingAborted();
		}
		m_bCanAbortLoading = false;
	}
}

//-------------------------------------------------------------------------
void CGameLobby::RestartMatchMakingTask()
{
	if (m_taskQueue.HasTaskInProgress() && (m_taskQueue.GetCurrentTask() == CLobbyTaskQueue::eST_MatchMake))
	{
		if (m_currentTaskId != CryLobbyInvalidTaskID)
		{
			ICryLobbyService *pOnlineService = gEnv->pLobby->GetLobbyService(eCLS_Online);
			if (pOnlineService)
			{
				CryLog("CGameLobby::RestartMatchMakingTask()");

				pOnlineService->GetMatchMaking()->CancelTask(m_currentTaskId );
				m_currentTaskId = CryLobbyInvalidTaskID;
			}
		}
		m_taskQueue.RestartTask();
	}
}

void CGameLobby::UpdateMuteAfterSquadChangeTick()
{
	if (m_updateMuteAfterSquadChangeNeeded)
	{
		const int nameSize = m_nameList.Size();
		for(int i = 0; i < nameSize; i++)
		{
			MutePlayerBySessionName(&m_nameList.m_sessionNames[i], false, 0);
		}

		m_updateMuteAfterSquadChangeNeeded = false;
	}
}

void CGameLobby::UpdateMuteAfterSquadChange()
{
	m_updateMuteAfterSquadChangeNeeded = true;
}

//-------------------------------------------------------------------------
// Be friendly with uber files
#undef GAME_LOBBY_DO_ENSURE_BEST_HOST
#undef GAME_LOBBY_DO_LOBBY_MERGING
#undef GAME_LOBBY_IGNORE_BAD_SERVERS_LIST
