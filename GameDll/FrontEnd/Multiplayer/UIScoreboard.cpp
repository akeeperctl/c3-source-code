#include "StdAfx.h"
#include "UIScoreboard.h"
#include "Flash/Flash.h"
#include "HUD/HUD.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDCVars.h"
#include "IActorSystem.h"
#include "Game.h"
#include "GameRules.h"
#include "GameRulesModules/GameRulesStandardPlayerStats.h"
#include "GameRulesModules/IGameRulesSpawningModule.h"
#include "GameRulesModules/IGameRulesRoundsModule.h"
#include "GameRulesModules/IGameRulesStateModule.h"
#include "GameRulesModules/IGameRulesObjectivesModule.h"
#include "GameRulesModules/IGameRulesVictoryConditionsModule.h"
#include "Player.h"
#include "IPlayerInput.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"
#include "PlayerProgression.h"
#include "PlaylistManager.h"
#include "PersistantStats.h"
#include "Network/Squad/SquadManager.h"
#include "Network/Lobby/GameLobby.h"
#include "Network/FriendManager/GameFriendsMgr.h"
#include "ICryLobby.h"
#include "TypeInfo_impl.h"
#include "StringUtils.h"

#include <ILevelSystem.h>

#define SCOREBOARD_UPDATE_FREQUENCY 0.1f		// Frequency in seconds at which the scoreboard updates.
#define SCOREBOARD_LATENCYBAR_MAX_PING 500.f	// For latency bar 0-100% in flash for 0-MAX_PING.

#if MAX_PLAYER_LIMIT>12
 #define SCOREBOARD_USE_SMALL_ROWS 1			// PC Uses smaller rows version of scoreboard
#endif

//static------------------------------------------------------------------------
bool CUIScoreboard::CompareScores(const SPlayerScoreEntry &elem1, const SPlayerScoreEntry &elem2)
{
	if (elem1.score > elem2.score)
		return true;
	else if (elem1.score < elem2.score)
		return false;

	if (elem1.gamemodeData1 > elem2.gamemodeData1)
		return true;
	else if (elem1.gamemodeData1 < elem2.gamemodeData1)
		return false;

	if (elem1.kills > elem2.kills)
		return true;
	else if (elem1.kills < elem2.kills)
		return false;

	if (elem1.assists > elem2.assists)
		return true;
	else if (elem1.assists < elem2.assists)
		return false;

	return elem1.deaths < elem2.deaths;
}


//------------------------------------------------------------------------
CUIScoreboard::CUIScoreboard()
{
	m_gamemode = eGM_InstantAction;
	m_lastUpdateTime = 0.f;

	m_teamScore[0] = -1;
	m_teamScore[1] = -1;
	m_teamRoundScore[0] = -1;
	m_teamRoundScore[1] = -1;

	m_gameModeTeamScoreOverrideA[0] = -1;
	m_gameModeTeamScoreOverrideA[1] = -1;
	m_gameModeTeamScoreOverrideB[0] = -1;
	m_gameModeTeamScoreOverrideB[1] = -1;

	m_localTeam = 0;
	m_storedLocalTeam = 0;
	m_storedVanilla = 0;
	m_updateLocalTeam = false;

	m_roundNumber = -1;
	m_scoreLimit = -1;
	m_roundLimit = -1;
	m_timeLimit = 0.f;
	m_isSuddenDeath = false;
	m_isTeamGame = false;

	m_active = false;
	m_showInGameLobby = false;
	m_hasStoredResults = false;
	m_individualScore = false;
}

//------------------------------------------------------------------------
CUIScoreboard::~CUIScoreboard()
{
	//...
}

//------------------------------------------------------------------------
void CUIScoreboard::RegisterForHUDEvents()
{
	CHUDEventDispatcher::AddHUDEventListener(this,"PlayerSwitchTeams");
	CHUDEventDispatcher::AddHUDEventListener(this,"OnInitLocalPlayer");
	CHUDEventDispatcher::AddHUDEventListener(this,"OnPowerStruggle_GiantSpearCharge");
}

//------------------------------------------------------------------------
void CUIScoreboard::UnregisterForHUDEvents()
{
	CHUDEventDispatcher::RemoveHUDEventListener(this);
}

void CUIScoreboard::OnHUDEvent(const SHUDEvent& event)
{
	switch (event.eventType)
	{
		case eHUDEvent_PlayerSwitchTeams:
		{
			EntityId eventData = (EntityId)event.GetData(0).GetInt();
			EntityId localActorId = g_pGame->GetIGameFramework()->GetClientActorId();
			if (localActorId == eventData)
			{
				int teamId = g_pGame->GetGameRules()->GetTeam(localActorId);
				m_localTeam = teamId;
				m_updateLocalTeam = true;
			}
			break;
		}
		case eHUDEvent_OnInitLocalPlayer:
		{
			EntityId localActorId = g_pGame->GetIGameFramework()->GetClientActorId();
			if (localActorId)
			{
				int teamId = g_pGame->GetGameRules()->GetTeam(localActorId);
				m_localTeam = teamId;
				m_updateLocalTeam = true;
			}
			break;
		}
		case eHUDEvent_OnPowerStruggle_GiantSpearCharge:
		{
			const float team1Charge = event.GetData(0).GetFloat();
			const float team2Charge = event.GetData(1).GetFloat();
			const int firstPhaseTeam1CaptureAmount = event.GetData(2).GetInt();
			const int firstPhaseTeam2CaptureAmount = event.GetData(3).GetInt();

			m_gameModeTeamScoreOverrideA[0] = firstPhaseTeam1CaptureAmount;
			m_gameModeTeamScoreOverrideA[1] = firstPhaseTeam2CaptureAmount;
			m_gameModeTeamScoreOverrideB[0] = static_cast<int>(team1Charge * 100);
			m_gameModeTeamScoreOverrideB[1] = static_cast<int>(team2Charge * 100);
			break;
		}
	}
}

//------------------------------------------------------------------------
void CUIScoreboard::Init(IFlashPlayer *pFlashPlayer)
{
	if (!pFlashPlayer)
		return;

	CGameRules *pGameRules = g_pGame->GetGameRules();
	if (pGameRules)
	{
		m_gamemode = pGameRules->GetGameMode();

		UpdateGamemodeAndLevelName();

		const bool isTeamGame = pGameRules->IsTeamGame();

		bool bSmallRows = false;
#if defined(SCOREBOARD_USE_SMALL_ROWS)
		bSmallRows = true;
#endif

		// Need to set gamemode and advance to have the correct gamemode frames initialized
		IFlashVariableObject *pScoreboardRoot = NULL;
		FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Root"), pScoreboardRoot);
		pScoreboardRoot->GotoAndStop(m_gamemodeName.c_str());
		pFlashPlayer->Advance(0.f);
		FE_FLASHOBJ_SAFERELEASE(pScoreboardRoot);

		SFlashVarValue pArgs[7] = { m_gamemodeName.c_str(), m_levelName.c_str(), false, false, false, isTeamGame, bSmallRows };
		pFlashPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("Init"), pArgs, ARRAY_COUNT(pArgs));

		int useTeam = m_localTeam;
		if (isTeamGame && m_localTeam==0)
		{
			useTeam = 1;
		}
		SFlashVarValue pArgsSetLocalTeam [] =
		{
			SFlashVarValue(useTeam)
			, SFlashVarValue(!pGameRules->UseNanoSuit())
		};

		pFlashPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("SetLocalTeam"), pArgsSetLocalTeam, 2);
		m_updateLocalTeam = false;
		
		pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("ClearPlayers"));

		bool bPingAsBar = false;
#if defined(XENON) || defined(PS3)
		bPingAsBar = true;
#endif

		IFlashVariableObject *pSubScreenRoot = NULL;
		FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, pSubScreenRoot);
		pSubScreenRoot->SetMember("m_latencyBarMaxPing", SFlashVarValue(SCOREBOARD_LATENCYBAR_MAX_PING));
		pSubScreenRoot->SetMember("m_useLatencyBar", SFlashVarValue(bPingAsBar));
		FE_FLASHOBJ_SAFERELEASE(pSubScreenRoot);

		IGameRulesRoundsModule *pRoundsModule = pGameRules->GetRoundsModule();
		int roundLimit = pRoundsModule ? pGameRules->GetRoundLimit() : 0;
		int roundNumber = pRoundsModule ? CLAMP(pRoundsModule->GetRoundNumber(), 0, roundLimit) : 0;

		m_roundLimit = roundLimit;
		m_roundNumber = roundNumber;
		m_scoreLimit = GetGamemodeSpecificScoreLimit(pGameRules);
		m_timeLimit = pGameRules->GetTimeLimit();
		m_isSuddenDeath = false;

		m_lastUpdateTime = 0.f;

		const bool rankedGame = !((g_pGame->GetGameLobby() && g_pGame->GetGameLobby()->IsPrivateGame()) || (g_pGame->GetPlaylistManager() && g_pGame->GetPlaylistManager()->IsUsingCustomVariant()));
		const char *pRankedString = rankedGame ? "@ui_serverlist_filter_ranked" : "@ui_menu_btn_server_unranked";
		const char * roundsString = CHUDUtils::LocalizeString("@ui_scoreboard_hunter_rounds", string().Format("%d", m_roundNumber+1).c_str(), string().Format("%d", m_roundLimit).c_str());

		SFlashVarValue gameInfoArgs[7] = { m_timeLimit, m_scoreLimit, m_roundNumber, m_roundLimit, false, pRankedString, roundsString };
		pFlashPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("SetGameInfo"), gameInfoArgs, 7);

		// Trigger an update
		m_teamScore[0] = -1;
		m_teamScore[1] = -1;

		pFlashPlayer->Advance(0.f); // Zero time update to make sure correct gamemode hud elements have been loaded.
	}
}

//------------------------------------------------------------------------
void CUIScoreboard::Update(float frameTime, IFlashPlayer *pFlashPlayer)
{
	if (!m_active || !pFlashPlayer)
		return;

	float currFrameTime = gEnv->pTimer->GetAsyncTime().GetSeconds();

#ifndef _RELEASE
	CHUDCVars *pHUDCVars = g_pGame->GetHUD() ? g_pGame->GetHUD()->GetCVars() : NULL;
	if (pHUDCVars != NULL && pHUDCVars->menu_useTestData)
	{
		if (m_lastUpdateTime + 5.f > currFrameTime)	// Update every 5 sec
			return;
	}
	else
#endif
	{
		if (m_lastUpdateTime + SCOREBOARD_UPDATE_FREQUENCY > currFrameTime)
			return;
	}

	frameTime = currFrameTime - m_lastUpdateTime;
	m_lastUpdateTime = currFrameTime;

	CGameRules *pGameRules = g_pGame->GetGameRules();
	if (pGameRules)
	{
		// TODO: Only update stuff that's actually changed! Could do this by caching all the player entries and checking them for updates.

		// Update time remaining
		bool isSuddenDeath = false;
		string timeString = "";

		GetGameRulesTimeString(pGameRules, timeString, isSuddenDeath);

		SFlashVarValue timeArg(timeString.c_str());
		pFlashPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("SetTimeRemaining"), &timeArg, 1);

		IGameRulesRoundsModule *pRoundsModule = pGameRules->GetRoundsModule();
		int roundLimit = pRoundsModule ? pGameRules->GetRoundLimit() : 0;
		int roundNumber = pRoundsModule ? CLAMP(pRoundsModule->GetRoundNumber(), 0, roundLimit) : 0;

		int scoreLimit = GetGamemodeSpecificScoreLimit(pGameRules);
		float timeLimit = pGameRules->GetTimeLimit();

		if (m_scoreLimit != scoreLimit
			|| m_roundLimit != roundLimit
			|| m_timeLimit != timeLimit
			|| m_roundNumber != roundNumber
			|| m_isSuddenDeath != isSuddenDeath)
		{
			const bool rankedGame = !((g_pGame->GetGameLobby() && g_pGame->GetGameLobby()->IsPrivateGame()) || (g_pGame->GetPlaylistManager() && g_pGame->GetPlaylistManager()->IsUsingCustomVariant()));
			const char *pRankedString = rankedGame ? "@ui_serverlist_filter_ranked" : "@ui_menu_btn_server_unranked";

			SFlashVarValue gameInfoArgs[6] = { timeLimit, scoreLimit, (roundLimit>0)?CLAMP(roundNumber, 0, roundLimit):roundNumber, roundLimit, isSuddenDeath, pRankedString };
			pFlashPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("SetGameInfo"), gameInfoArgs, 6);

			m_scoreLimit = scoreLimit;
			m_roundLimit = roundLimit;
			m_timeLimit = timeLimit;
			m_roundNumber = roundNumber;
			m_isSuddenDeath = isSuddenDeath;
		}

		const bool isTeamGame = pGameRules->IsTeamGame();
		const bool isIndividualScore = pGameRules->IndividualScore();

		if (m_updateLocalTeam==true)
		{
			int useTeam = m_localTeam;
			if (isTeamGame && m_localTeam==0)
			{
				useTeam = 1;
			}

			SFlashVarValue pArgs [] =
			{
				SFlashVarValue(useTeam)
				, SFlashVarValue(!pGameRules->UseNanoSuit())
			};

			pFlashPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("SetLocalTeam"), pArgs, 2);
			m_updateLocalTeam = false;
		}

		if (!isIndividualScore)
		{
			UpdateTeamGame(pFlashPlayer);
		}
		else
		{
			UpdateNonTeamGame(pFlashPlayer, isTeamGame);
		}
	}
}

//------------------------------------------------------------------------
void CUIScoreboard::UpdateNonTeamGame(IFlashPlayer *pFlashPlayer, bool bSendTeams)
{
	CGameRules *pGameRules = g_pGame->GetGameRules();

	TFixedArrayScores playerScores;
	GetPlayerScores(playerScores, 0, true);

	std::sort(playerScores.begin(), playerScores.end(), CompareScores);

	const bool bShowDeathIcons = ShouldShowDeathIcons(pGameRules);
	bSendTeams &= bShowDeathIcons; // Same conditions apply (not between rounds, not postmatch)

	const int numPlayerScores = playerScores.size();
	for (int playerIndex = 0; playerIndex < numPlayerScores; ++ playerIndex)
	{
		SPlayerScoreEntry *scoreEntry = &(playerScores[playerIndex]);

		if(scoreEntry->isSpectatorOnly)
		{
			//ToDo add to spectator panel
			continue;
		}

		const bool bRankValid = (scoreEntry->rank > 0);
		SFlashVarValue rankInt(scoreEntry->rank);
		SFlashVarValue rankNull("");

		int team = 0;
		
		if (bSendTeams)
		{
			team = pGameRules->GetTeam(scoreEntry->playerId);
		}

		SFlashVarValue args[] = {	team, 
			playerIndex, 
			scoreEntry->playerName.c_str(), 
			bRankValid ? rankInt : rankNull,
			scoreEntry->reincarnations,
			scoreEntry->score, 
			scoreEntry->kills,
			scoreEntry->assists,
			scoreEntry->deaths, 
			scoreEntry->isDead && bShowDeathIcons,
			scoreEntry->gamemodeData1,
			scoreEntry->isLocal,
			scoreEntry->channelId,
			scoreEntry->squadState,
			scoreEntry->voiceState,
			scoreEntry->hasGamemodeObjective,
			scoreEntry->ping };
		pFlashPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("SetPlayerEntry"), args, ARRAY_COUNT(args));
	}
	pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("ClearPlayers")); // Clear all other rows
}

//------------------------------------------------------------------------
void CUIScoreboard::UpdateTeamGame(IFlashPlayer *pFlashPlayer)
{
	CGameRules *pGameRules = g_pGame->GetGameRules();

	// Update team scores
	int team1Score=0, team2Score=0;
	IGameRulesPlayerStatsModule *pPlayerStatsModule = pGameRules->GetPlayerStatsModule();
	if (pPlayerStatsModule)
	{
		GetGamemodeSpecificTeamScores(pGameRules, team1Score, team2Score);
	}
	else
	{
		CRY_ASSERT_MESSAGE(0, "No player stats module! Player stats won't work!");
	}

	if ((m_teamScore[0] != team1Score) || (m_teamScore[1] != team2Score))
	{
		SFlashVarValue scoreArgs[2] = { team1Score, team2Score };
		pFlashPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("SetTeamScores"), scoreArgs, 2);
		m_teamScore[0] = team1Score;
		m_teamScore[1] = team2Score;
	}

	// Update players

	const bool bShowDeathIcons = ShouldShowDeathIcons(pGameRules);

	for (int teamId = 1; teamId < 3; ++ teamId)
	{
		TFixedArrayScores playerScores;
		GetPlayerScores(playerScores, teamId, false);

		std::sort(playerScores.begin(), playerScores.end(), CompareScores);

		const int numPlayerScores = playerScores.size();
		for (int playerIndex = 0; playerIndex < numPlayerScores; ++ playerIndex)
		{
			SPlayerScoreEntry *scoreEntry = &(playerScores[playerIndex]);

			const bool bRankValid = (scoreEntry->rank > 0);
			SFlashVarValue rankInt(scoreEntry->rank);
			SFlashVarValue rankNull("");

			SFlashVarValue args[] = {	teamId, 
				playerIndex, 
				scoreEntry->playerName.c_str(),
				bRankValid ? rankInt : rankNull,
				scoreEntry->reincarnations,
				scoreEntry->score, 
				scoreEntry->kills,
				scoreEntry->assists,
				scoreEntry->deaths, 
				scoreEntry->isDead && bShowDeathIcons,
				scoreEntry->gamemodeData1,
				scoreEntry->isLocal,
				scoreEntry->channelId,
				scoreEntry->squadState,
				scoreEntry->voiceState,
				scoreEntry->hasGamemodeObjective,
				scoreEntry->ping };
			pFlashPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("SetPlayerEntry"), args, ARRAY_COUNT(args));
		}
	}

	//ToDo add to spectator panel

	pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("ClearPlayers")); // Clear all other rows
}

int CUIScoreboard::GetSquadState(CryUserID userId)
{
	int squadState = 0;

	CSquadManager* pSquadMgr = g_pGame->GetSquadManager();
	if (pSquadMgr != NULL && pSquadMgr->InSquad())
	{
		if (userId == pSquadMgr->GetSquadLeader())
		{
			squadState = 2;
		}
		else if (pSquadMgr->IsSquadMateByUserId(userId))
		{
			squadState = 1;	
		}
	}

	return squadState;
}

void CUIScoreboard::GetPlayerScores( TFixedArrayScores &playerScores, int teamId, bool includeSpectators, bool forceTeam0 /*= false*/ )
{
	CGameRules::TPlayers players;

	CGameRules *pGameRules = g_pGame->GetGameRules();
	IGameRulesPlayerStatsModule *pPlayerStatsModule = pGameRules->GetPlayerStatsModule();
	EntityId localActorId = g_pGame->GetIGameFramework()->GetClientActorId();

	if (teamId!=0) // Team game
	{
		pGameRules->GetTeamPlayers(teamId, players);
		const int numPlayersOnTeam = players.size();
		for (int playerIndex = 0; playerIndex < numPlayersOnTeam; ++ playerIndex)
		{
			EntityId playerId = players[playerIndex];

			if (pPlayerStatsModule)
			{
				const SGameRulesPlayerStat *playerStats = pPlayerStatsModule->GetPlayerStats(playerId);
				if (playerStats)
				{
					SPlayerScoreEntry scoreEntry;

					IActor	*pActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(playerStats->playerId);
					if(pActor && pActor->IsPlayer())
					{
						CPlayer* pPlayer = static_cast<CPlayer*>(pActor);
						pPlayer->GetPlayerProgressions(NULL, &scoreEntry.rank, NULL, NULL, NULL, NULL, NULL, NULL, &scoreEntry.reincarnations);
					}

					//Cap the rank for display purposes
					scoreEntry.rank = min( scoreEntry.rank, CPlayerProgression::GetMaxDisplayableRank() );

					int channelId = pGameRules->GetChannelId(playerId);
					CryUserID userId = CryUserInvalidID;
					int voiceState = (int)eLVS_off;
					
					CryFixedStringT<DISPLAY_NAME_LENGTH> displayName("");
					if (CGameLobby *pGameLobby = g_pGame->GetGameLobby())
					{
						userId = pGameLobby->GetUserIDFromChannelID(channelId);
						SCryMatchMakingConnectionUID mmCxUID = pGameLobby->GetConnectionUIDFromChannelID(channelId);

						bool bValid = userId.IsValid();

#ifndef _RELEASE
						const IEntityClass* sDummyPlayerClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass("DummyPlayer");
						if (pActor && pActor->GetEntity()->GetClass() == sDummyPlayerClass)
						{
							bValid = true;
							channelId = 100 + (cry_rand()%100);	// Give them a fake channel Id as it's used by the scoreboard UI when highlighting players.
							displayName = pActor->GetEntity()->GetName();
						}
						else if (pActor && (gEnv->pNetwork->GetLobby() && gEnv->pNetwork->GetLobby()->GetLobbyServiceType() == eCLS_LAN))
						{
							bValid = true;
							displayName = pActor->GetEntity()->GetName();
						}
#endif
						if (!bValid)
						{
							CryLog("[CUIScoreboard] Player entity:%d is not valid in the lobby (%p). conId=%u sesId=%llu", playerId, pGameLobby, mmCxUID.m_uid, mmCxUID.m_sid);
							continue;
						}

						voiceState = pGameLobby->GetVoiceState(channelId);
						pGameLobby->GetPlayerDisplayNameFromChannelId(channelId, displayName);
						gEnv->pNetwork->GetLobby()->GetMatchMaking()->GetSessionPlayerPing( mmCxUID, &scoreEntry.ping );
						scoreEntry.ping = MIN(scoreEntry.ping, 999);
					}

					scoreEntry.playerName = displayName;
					scoreEntry.userId = userId;
					scoreEntry.playerId = playerId;
					scoreEntry.channelId = channelId;
					scoreEntry.score = playerStats->points;
					scoreEntry.kills = playerStats->kills;
					scoreEntry.assists = playerStats->assists;
					scoreEntry.deaths = playerStats->deaths;
					scoreEntry.isDead = (pActor && pActor->IsDead());
					scoreEntry.team = (forceTeam0)? 0 : teamId;
					scoreEntry.isLocal = (playerId == localActorId);
					scoreEntry.squadState = GetSquadState(userId);
					scoreEntry.voiceState = voiceState;

					if (IGameRulesObjectivesModule *pObjectives = pGameRules->GetObjectivesModule())
					{
						scoreEntry.hasGamemodeObjective = pObjectives->CheckIsPlayerEntityUsingObjective(playerId);
					}

					GetGamemodeSpecificPlayerData(&scoreEntry, playerStats);

#if ENABLE_HUD_EXTRA_DEBUG
					CHUDCVars *pHUDCVars = g_pGame->GetHUD() ? g_pGame->GetHUD()->GetCVars() : NULL;
					if (pHUDCVars != NULL && pHUDCVars->menu_useTestData)
					{
						scoreEntry.SetDebugValues();

						const char* pTestName = pHUDCVars->menu_testdata_string->GetString();
						if (pTestName && pTestName[0] != '\0')
						{
							scoreEntry.playerName = pTestName;
						}
					}
#endif

					playerScores.push_back(scoreEntry);
				}
			}
			// else - No lua equivalent.
		}
	}
	else	// Non-team
	{
		if (pPlayerStatsModule)
		{
			int  numStats = pPlayerStatsModule->GetNumPlayerStats();
			for (int i=0; i<numStats; i++)
			{
				const SGameRulesPlayerStat *playerStats = pPlayerStatsModule->GetNthPlayerStats(i);

				if (playerStats)
				{
					int channelId = pGameRules->GetChannelId(playerStats->playerId);
					CryUserID userId = g_pGame->GetGameLobby() ? g_pGame->GetGameLobby()->GetUserIDFromChannelID(channelId) : CryUserInvalidID;

					SPlayerScoreEntry scoreEntry;
					scoreEntry.userId = userId;
					scoreEntry.playerId = playerStats->playerId;
					scoreEntry.channelId = channelId;

					IActor	*pActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(playerStats->playerId);
					if(pActor != NULL && pActor->IsPlayer())
					{
						CPlayer* pPlayer = static_cast<CPlayer*>(pActor);
						pPlayer->GetPlayerProgressions(NULL, &scoreEntry.rank, NULL, NULL, NULL, NULL, NULL, NULL, &scoreEntry.reincarnations);
						//Cap the rank for display purposes
						scoreEntry.rank = min( scoreEntry.rank, CPlayerProgression::GetMaxDisplayableRank() );
						scoreEntry.isSpectatorOnly = pPlayer->GetSpectatorState() == CActor::eASS_SpectatorMode;
						if(scoreEntry.isSpectatorOnly && !includeSpectators)
						{
							continue;
						}
					}

					int voiceState = (int)eLVS_off;

					CryFixedStringT<DISPLAY_NAME_LENGTH> displayName("");
					if (CGameLobby *pGameLobby = g_pGame->GetGameLobby())
					{
						SCryMatchMakingConnectionUID mmCxUID = pGameLobby->GetConnectionUIDFromChannelID(channelId);

						bool bValid = userId.IsValid();

#ifndef _RELEASE
						const IEntityClass* sDummyPlayerClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass("DummyPlayer");
						if (pActor != NULL && pActor->GetEntity()->GetClass() == sDummyPlayerClass)
						{
							bValid = true;
							channelId = 100 + (cry_rand()%100);	// Give them a fake channel Id as it's used by the scoreboard UI when highlighting players.
							displayName = pActor->GetEntity()->GetName();
						}
						else if (pActor && (gEnv->pNetwork->GetLobby() && gEnv->pNetwork->GetLobby()->GetLobbyServiceType() == eCLS_LAN))
						{
							bValid = true;
							displayName = pActor->GetEntity()->GetName();
						}
#endif
						if (!bValid)
						{
							CryLog("[CUIScoreboard] Player entity:%d is not valid in the lobby (%p). conId=%u sesId=%llu", playerStats->playerId, pGameLobby, mmCxUID.m_uid, mmCxUID.m_sid);
							continue;
						}

						voiceState = pGameLobby->GetVoiceState(channelId);
						pGameLobby->GetPlayerDisplayNameFromChannelId(channelId, displayName);
						gEnv->pNetwork->GetLobby()->GetMatchMaking()->GetSessionPlayerPing( mmCxUID, &scoreEntry.ping );
						scoreEntry.ping = MIN(scoreEntry.ping, 999);
					}

					scoreEntry.playerName = displayName;
					scoreEntry.score = playerStats->points;
					scoreEntry.kills = playerStats->kills;
					scoreEntry.assists = playerStats->assists;
					scoreEntry.deaths = playerStats->deaths;
					scoreEntry.isDead = (pActor && pActor->IsDead());
					scoreEntry.isLocal = (playerStats->playerId == localActorId);
					scoreEntry.squadState = GetSquadState(userId);
					scoreEntry.voiceState = voiceState;

					if (IGameRulesObjectivesModule *pObjectives = pGameRules->GetObjectivesModule())
					{
						scoreEntry.hasGamemodeObjective = pObjectives->CheckIsPlayerEntityUsingObjective(playerStats->playerId);
					}

					GetGamemodeSpecificPlayerData(&scoreEntry, playerStats);

#if ENABLE_HUD_EXTRA_DEBUG
					CHUDCVars *pHUDCVars = g_pGame->GetHUD() ? g_pGame->GetHUD()->GetCVars() : NULL;
					if (pHUDCVars != NULL && pHUDCVars->menu_useTestData)
					{
						scoreEntry.SetDebugValues();

						const char* pTestName = pHUDCVars->menu_testdata_string->GetString();
						if (pTestName && pTestName[0] != '\0')
						{
							scoreEntry.playerName = pTestName;
						}
					}
#endif

					playerScores.push_back(scoreEntry);
				}
			}
		}
		// else - No lua equivalent.
	}
}

//------------------------------------------------------------------------
void CUIScoreboard::GetGamemodeSpecificPlayerData(SPlayerScoreEntry *pScoreEntry, const SGameRulesPlayerStat *pPlayerStats)
{
	if (m_gamemode == eGM_AllOrNothing)
	{
		pScoreEntry->gamemodeData1 = 0;

		CGameRules *pGameRules = g_pGame->GetGameRules();
		if (pGameRules)
		{
			if (IGameRulesSpawningModule *pSpawningModule = pGameRules->GetSpawningModule())
			{
				pScoreEntry->gamemodeData1 = pSpawningModule->GetRemainingLives(pScoreEntry->playerId);
			}
		}
	}
	else if (pPlayerStats)
	{
		pScoreEntry->gamemodeData1 = pPlayerStats->gamemodePoints;
	}
}

//------------------------------------------------------------------------
void CUIScoreboard::GetGamemodeSpecificTeamScores(CGameRules *pGameRules, int &team1Score, int &team2Score)
{
	EGameMode gamemode = pGameRules->GetGameMode();

	switch(gamemode)
	{
		case eGM_PowerStruggle:
			if (m_gameModeTeamScoreOverrideA[0] == -1)
			{
				// we've not received any giant spear charging messages yet, we're still in first phase so normal team scores will suffice
				team1Score = pGameRules->GetTeamsScore(1);
				team2Score = pGameRules->GetTeamsScore(2);
			}
			else
			{
				// we're in the giant spear phase. Show the team score as the first phase score
				team1Score = m_gameModeTeamScoreOverrideA[0];
				team2Score = m_gameModeTeamScoreOverrideA[1];

				CryLog("CUIScoreBoard::GetGamemodeSpecificTeamScores() in powerstruggle with giant spear phase active.. overriding teamscores to first phase capture amounts %d & %d ", team1Score, team2Score);
			}
			break;
		case eGM_Extraction:
		case eGM_Assault:
			team1Score = pGameRules->GetTeamRoundScore(1);
			team2Score = pGameRules->GetTeamRoundScore(2);
			break;
		default:
			team1Score = pGameRules->GetTeamsScore(1);
			team2Score = pGameRules->GetTeamsScore(2);
			break;
	}
}

//------------------------------------------------------------------------
int CUIScoreboard::GetGamemodeSpecificScoreLimit(CGameRules *pGameRules)
{
	EGameMode gamemode = pGameRules->GetGameMode();
	if (gamemode == eGM_Assault)
	{
		return pGameRules->GetRoundLimit();
	}
	else
	{
		return pGameRules->GetScoreLimit();
	}
}

//------------------------------------------------------------------------
void CUIScoreboard::GetGameRulesTimeString(CGameRules *pGameRules, string &timeString, bool &isSuddenDeath)
{
	if (pGameRules->IsTimeLimited())
	{
		if (IGameRulesStateModule* pStateModule=pGameRules->GetStateModule())
		{
			IGameRulesStateModule::EGR_GameState state = pStateModule->GetGameState();
			if (( state== IGameRulesStateModule::EGRS_InGame) || (state == IGameRulesStateModule::EGRS_PostGame))
			{
				const IGameRulesRoundsModule * pRoundsModule = pGameRules->GetRoundsModule();
				if (state == IGameRulesStateModule::EGRS_PostGame || !pRoundsModule || (pRoundsModule->IsInProgress()))
				{
					float  timeRemaining = (g_pGameCVars->g_timelimitextratime > 0.f) ? pGameRules->GetRemainingGameTimeNotZeroCapped() : pGameRules->GetRemainingGameTime();
					if (timeRemaining >= 0.f)
					{
						CHUDUtils::ConvertSecondsToTimerString((int)timeRemaining, &timeString);
					}
					else
					{
						isSuddenDeath = true;
						timeRemaining = CLAMP((g_pGameCVars->g_timelimitextratime*60.f) + timeRemaining, 0.f, (g_pGameCVars->g_timelimitextratime*60.f));
						CHUDUtils::ConvertSecondsToTimerString((int)timeRemaining, &timeString);
					}
				}
				else if (pRoundsModule->IsRestarting())
				{
					CHUDUtils::ConvertSecondsToTimerString((int) ceil(pRoundsModule->GetTimeTillRoundStart()), &timeString);
				}
				else
				{
					CHUDUtils::ConvertSecondsToTimerString(0, &timeString);
				}
			}
			else
			{
				CHUDUtils::ConvertSecondsToTimerString((int)(g_pGameCVars->g_timelimit * 60.f), &timeString);
			}
		}
	}
}


//------------------------------------------------------------------------
void CUIScoreboard::UpdateEndScoreboard(IFlashPlayer *pFlashPlayer, const bool endGame, const int winner, const EGameOverReason endReason, const bool clientScoreIsTop, const char* messageVictoryDesc/*=NULL*/, const char* messageVictory/*=NULL*/, const int winRes/*=ESVC_DrawResolution_invalid*/)
{
	// MatchEndTop3 scoreboard
	CryFixedStringT<64> victoryMessage;
	CryFixedStringT<80> victoryDescriptionMessage;
	CryFixedStringT<64> endMessage;
	CryFixedWStringT<32> gamemodeNameDisplay;

	CGameRules *pGameRules = g_pGame->GetGameRules();
	EntityId localActorId = g_pGame->GetIGameFramework()->GetClientActorId();
	bool isTeamGame = pGameRules->IsTeamGame();
	const bool bShowRoundsAsDraw = (endGame)? false : pGameRules->ShowRoundsAsDraw();
	bool bIndividualScore = pGameRules->IndividualScore();
	int localTeam = (bIndividualScore)? 0 : pGameRules->GetTeam(localActorId);

	// Deal with message first as it's from CHUDUtils::LocalizeString and will likely be blatted over otherwise
	if (messageVictoryDesc && (messageVictoryDesc[0] != '\0'))
	{
		victoryDescriptionMessage = messageVictoryDesc;
	}
	else if (winner!=0)
	{
		if (!bIndividualScore)
		{
			string tmpString;
			tmpString.Format("@ui_hud_team_%d", winner);
			victoryDescriptionMessage = CHUDUtils::LocalizeString(endGame? "@ui_mp_GameWinner_Team" : "@mp_RoundOverWinner_Team", tmpString.c_str());
		}
		else
		{
			IEntity *pPlayer = gEnv->pEntitySystem->GetEntity((EntityId)winner);
			if (!clientScoreIsTop && pPlayer)
			{
				victoryDescriptionMessage = CHUDUtils::LocalizeString(endGame? "@ui_mp_GameWinner" : "@mp_RoundOverWinner", pPlayer->GetName() );
			}
		}
	}

	if (pGameRules->GetGameMode() == eGM_CaptureTheFlag)
	{
		victoryDescriptionMessage="";
	}

	UpdateGamemodeAndLevelName();

	IGameRulesRoundsModule *pRoundsModule = pGameRules->GetRoundsModule();
	int roundLimit = pRoundsModule ? pGameRules->GetRoundLimit() : 0;
	int roundNumber = pRoundsModule ? CLAMP(pRoundsModule->GetRoundNumber(), 0, roundLimit) : 0;
	int scoreLimit = GetGamemodeSpecificScoreLimit(pGameRules);

	EWinState winState = eWS_draw;

	if (!bIndividualScore)
	{
		if (winner == 0)
		{
			victoryMessage = (endGame ? "@mp_GameEndDraw" : "@mp_RoundDrawn");
		}
		else if (localTeam == winner)
		{
			victoryMessage = (endGame ? "@mp_GameEndWin" : "@mp_RoundWon");
			winState = eWS_win;
		}
		else
		{
			victoryMessage = (endGame ? "@mp_GameEndLose" : "@mp_RoundLost");
			winState = eWS_lose;
		}
	}
	else
	{
		if (endGame)
		{
			int localPlayerPositionScoreboard = LocalPlayerPosition(localActorId, NULL, true);
			victoryMessage.Format("@ui_player_end_pos_%d", localPlayerPositionScoreboard);

			if (winner != 0)
			{
				if ((int)localActorId == winner)
				{
					winState = eWS_win;
				}
			}
		} 
		else
		{
			if (bShowRoundsAsDraw || (winner == 0))  // ie. the game is a draw
			{
				if (clientScoreIsTop)
				{
					// the local client is one of the players who have drawn at the top of the scoreboard, so show the "Drawn" message
					victoryMessage = "@mp_RoundDrawn";
				}
				else
				{
					// the local client is NOT one of the players who've drawn for the top score, so show the "Lost" message
					victoryMessage = "@mp_RoundLost";
				}
			}
			else if ((int)localActorId == winner)
			{
				victoryMessage = "@mp_RoundWon";
				winState = eWS_win;
			}
			else
			{
				victoryMessage = "@mp_RoundLost";
				winState = eWS_lose;
			}
		}
	}
	if(messageVictory && (messageVictory[0] != '\0'))
	{
		victoryMessage = messageVictory;
	}

	if (endGame)
	{
		endMessage = CHUDUtils::LocalizeString("@ui_mp_EndOfGame");
	}
	else
	{
		CryFixedStringT<4> roundNumStr;
		CryFixedStringT<4> roundLimitStr;

		roundNumStr.Format("%d", roundNumber + 1);
		roundLimitStr.Format("%d", roundLimit);

		endMessage = CHUDUtils::LocalizeString("@ui_mp_RoundMessage", roundNumStr.c_str(), roundLimitStr.c_str() );
	}

	TFixedString16 drawRes_1_team1 = "";
	TFixedString16 drawRes_1_team2 = "";
	TFixedString16 drawRes_2_team1 = "";
	TFixedString16 drawRes_2_team2 = "";

	//Fill out draw resolution info
	if(endGame && (pGameRules->GetGameMode() != eGM_Extraction || winState != eWS_draw))
	{
		if (IGameRulesVictoryConditionsModule *pVictoryModule = pGameRules->GetVictoryConditionsModule())
		{
			if(ShouldSetDrawResolution(winRes, ESVC_DrawResolution_level_1, winState))
			{
				const SDrawResolutionData* drawRes_1_data = pVictoryModule->GetDrawResolutionData(ESVC_DrawResolution_level_1);
				if(drawRes_1_data->m_active)
				{
					SetDrawResolution(drawRes_1_data, drawRes_1_team1, drawRes_1_team2);
				}
			}
			if(ShouldSetDrawResolution(winRes, ESVC_DrawResolution_level_2, winState))
			{
				const SDrawResolutionData* drawRes_2_data = pVictoryModule->GetDrawResolutionData(ESVC_DrawResolution_level_2);
				if(drawRes_2_data->m_active)
				{
					SetDrawResolution(drawRes_2_data, drawRes_2_team1, drawRes_2_team2);
				}
			}
		}
	}

	CryFixedStringT<32> tempString;
	tempString.Format("@ui_rules_%s", m_gamemodeName.c_str());
	gamemodeNameDisplay = CHUDUtils::LocalizeStringW(tempString.c_str());
	gamemodeNameDisplay.MakeUpper();

	SFlashVarValue gameInfoArgs[] = { m_gamemodeName.c_str()
																		, m_levelName.c_str()
																		, endGame
																		, victoryMessage.c_str()
																		, localTeam
																		, scoreLimit
																		, roundNumber
																		, roundLimit
																		, victoryDescriptionMessage.c_str() 
																		, endMessage.c_str()
																		, winner
																		, winState
																		, endReason
																		, gamemodeNameDisplay.c_str()
																		, drawRes_1_team1.c_str()
																		, drawRes_1_team2.c_str()
																		, drawRes_2_team1.c_str()
																		, drawRes_2_team2.c_str()
																		};
	pFlashPlayer->Invoke("Init", gameInfoArgs, ARRAY_COUNT(gameInfoArgs));

	pFlashPlayer->Advance(0.f);

	TFixedArrayScores playerScores;

	if (!bIndividualScore)
	{
		// Update team scores
		int team1Score=0, team2Score=0;
		IGameRulesPlayerStatsModule *pPlayerStatsModule = pGameRules->GetPlayerStatsModule();
		if (pPlayerStatsModule)
		{
			GetGamemodeSpecificTeamScores(pGameRules, team1Score, team2Score);
		}
		else
		{
			CRY_ASSERT_MESSAGE(0, "No player stats module! Player stats won't work!");
		}

		SFlashVarValue scoreArgs[2] = { team1Score, team2Score };
		pFlashPlayer->Invoke("SetTeamScores", scoreArgs, 2);

		if (endGame)
		{
			// Find top 3 players
			for (int teamId = 1; teamId < 3; ++ teamId)
			{
				GetPlayerScores(playerScores, teamId, false);
			}
		}
	}
	else
	{
		if (endGame)
		{
			GetPlayerScores(playerScores, 0, false);
		}
	}

	if (endGame)
	{
		std::sort(playerScores.begin(), playerScores.end(), CompareScores);

		const int numPlayerScores = MIN(playerScores.size(), 3); // Top 3
		for (int playerIndex = 0; playerIndex < numPlayerScores; ++ playerIndex)
		{
			SPlayerScoreEntry *scoreEntry = &(playerScores[playerIndex]);

			const bool bRankValid = (scoreEntry->rank > 0);
			SFlashVarValue rankInt(scoreEntry->rank);
			SFlashVarValue rankNull("");

			SFlashVarValue args[13] = {	scoreEntry->team, 
				playerIndex, 
				scoreEntry->playerName.c_str(),
				bRankValid ? rankInt : rankNull,
				scoreEntry->score, 
				scoreEntry->kills,
				scoreEntry->assists,
				scoreEntry->deaths, 
				scoreEntry->isDead,
				scoreEntry->gamemodeData1,
				scoreEntry->isLocal,
				scoreEntry->squadState,
				scoreEntry->reincarnations };
			pFlashPlayer->Invoke("SetTop3PlayerEntry", args, ARRAY_COUNT(args));
		}

		int score = 0;
		string gamemodeMVPString;
		SPlayerScoreEntry *pMVP = GetMVP(pGameRules->GetGameMode(), &playerScores, gamemodeMVPString, score);
		if (pMVP)
		{
			const bool bMVPRankValid = (pMVP->rank > 0);
			SFlashVarValue rankMVPInt(pMVP->rank);
			SFlashVarValue rankMVPNull("");

			SFlashVarValue args[] = {	gamemodeMVPString.c_str(),
				pMVP->team, 
				pMVP->playerName.c_str(),
				bMVPRankValid ? rankMVPInt : rankMVPNull,
				score, 
				pMVP->isLocal,
				pMVP->squadState,
				pMVP->reincarnations };
			pFlashPlayer->Invoke("SetMVPPlayerEntry", args, ARRAY_COUNT(args));
		}
	}
}

//------------------------------------------------------------------------
int CUIScoreboard::LocalPlayerPosition( EntityId localActorId, int * pTotalPlayers, const bool allowJointScores ) 
{
	int localPlayerPositionScoreboard = MAX_PLAYER_LIMIT;
	TFixedArrayScores playerScores;
	GetPlayerScores(playerScores, 0, true);
	std::sort(playerScores.begin(), playerScores.end(), CompareScores);

	const int numPlayerScores = playerScores.size();
	if (pTotalPlayers)
	{
		(*pTotalPlayers) = numPlayerScores;
	}
	for (int playerIndex = 0; playerIndex < numPlayerScores; ++ playerIndex)
	{
		SPlayerScoreEntry *scoreEntry = &(playerScores[playerIndex]);
		if (scoreEntry->playerId == localActorId)
		{
			localPlayerPositionScoreboard = playerIndex + 1;
			if(allowJointScores)
			{
				const int playerScore = scoreEntry->score;
				playerIndex--;
				for(; playerIndex>=0; playerIndex--)
				{
					if( playerScore != playerScores[playerIndex].score )
					{
						return (playerIndex+2);
					}
				}
				return 1;
			}
			break;
		}
	}
	return localPlayerPositionScoreboard;
}

void CUIScoreboard::ScoreVisible(IFlashPlayer *pFlashPlayer, const bool endGame)
{
	CGameRules * pGameRules = g_pGame->GetGameRules();
	if (pGameRules)
	{
		// We do the following in this method because the data could not be
		// available when UpdateEndScoreboard is called
		if (pGameRules->GetGameMode() == eGM_Gladiator)
		{
			if (!endGame)
			{
				EntityId localActorId = g_pGame->GetIGameFramework()->GetClientActorId();
				CryFixedArray<SMarinesSurvival, MAX_PLAYER_LIMIT> entries;
				IGameRulesPlayerStatsModule *pPlayerStatsModule = pGameRules->GetPlayerStatsModule();
				int numPlayers = pPlayerStatsModule->GetNumPlayerStats();
				for (int i=0; i < numPlayers; ++i)
				{
					const SGameRulesPlayerStat * pStat = pPlayerStatsModule->GetNthPlayerStats(i);
					SMarinesSurvival entry(pStat->playerId, pStat->timeSurvived, pStat->playerId == localActorId);
					entries.push_back(entry);
				}
	
				std::sort(entries.begin(), entries.end(), SMarinesSurvival::CompareFunction);
	
				const CryFixedStringT<128> entryPath = "Root.VictoryGroup.Top3Score.Top3.Player";

				IFlashVariableObject * pEntriesArr = NULL;
				FE_FLASHVAROBJ_REG(pFlashPlayer, "m_survivors", pEntriesArr);
				pEntriesArr->ClearElements();

				int i=0;
				int numEntriesTop3 = min(3, (int)entries.size());
				if (CGameLobby *pGameLobby = g_pGame->GetGameLobby())
				{
					for ( ; i < numEntriesTop3; ++i)
					{
						SMarinesSurvival &entry = entries[i];
						if (entry.m_time > 1.f)
						{
							IFlashVariableObject * pObject = NULL;
							if (pFlashPlayer->CreateObject("Object", NULL, 0, pObject))
							{
								CryFixedStringT<DISPLAY_NAME_LENGTH> displayName;
								int channelId = pGameRules->GetChannelId(entry.m_id);
								pGameLobby->GetPlayerDisplayNameFromChannelId(channelId, displayName);
								CryUserID userId = CryUserInvalidID;
								userId = pGameLobby->GetUserIDFromChannelID(channelId);
								int squadState = GetSquadState(userId);

								int rank=0;
								int reincarnations = 0;

								IActor	*pActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(entry.m_id);
								if(pActor && pActor->IsPlayer())
								{
									CPlayer* pPlayer = static_cast<CPlayer*>(pActor);
									pPlayer->GetPlayerProgressions(NULL, &rank, NULL, NULL, NULL, NULL, NULL, NULL, &reincarnations);
								}

								//Cap the rank for display purposes
								rank = min( rank, CPlayerProgression::GetMaxDisplayableRank() );

								pObject->SetMember("m_name", displayName.c_str());
								
								pObject->SetMember("m_time", GetTimeString(entry.m_time, true, true, true));
								pObject->SetMember("m_local", entry.m_bIsLocal);
								pObject->SetMember("m_squad", squadState > 0);
								pObject->SetMember("m_leader", squadState == 2);
								pObject->SetMember("m_rank", rank);
								pObject->SetMember("m_reincarnations", reincarnations);

								pEntriesArr->PushBack(pObject);

								SAFE_RELEASE(pObject);
							}
						}
					}
				}

				CryFixedStringT<128> nthEntryPath;
				for ( ; i < 3; ++i)
				{
					nthEntryPath.Format("%s%d", entryPath.c_str(), i+1);
					IFlashVariableObject * pEntry = NULL;
					FE_FLASHVAROBJ_REG(pFlashPlayer, nthEntryPath.c_str(), pEntry);
					pEntry->SetVisible(false);
					FE_FLASHOBJ_SAFERELEASE(pEntry);
				}
	
				int localPlayerPosition = LocalPlayerPosition(localActorId, &numPlayers);
				SFlashVarValue args [] = { localPlayerPosition
					, numPlayers};
				pFlashPlayer->Invoke("SetPredatorScoreBoard", args, 2);

				FE_FLASHOBJ_SAFERELEASE(pEntriesArr);
			}
		}
	}
}

//------------------------------------------------------------------------
const bool CUIScoreboard::ShouldSetDrawResolution(const int winResolution, const ESVC_DrawResolution resolution, const EWinState winState)
{
	return (winResolution >= resolution || (winResolution == ESVC_DrawResolution_invalid && winState == eWS_draw ));
}


//------------------------------------------------------------------------
void CUIScoreboard::SetDrawResolution(const SDrawResolutionData* drawResData, TFixedString16 &team1, TFixedString16 &team2)
{
	if(drawResData->m_dataType == SDrawResolutionData::eDataType_float)
	{
		//Currently Floats are always time
		team1 = GetTimeString(drawResData->m_floatDataForTeams[0], true);
		team2 = GetTimeString(drawResData->m_floatDataForTeams[1], true);
	}
	else //SDrawResolutionData::eDataType_int
	{
		team1.Format("%d", drawResData->m_intDataForTeams[0]);
		team2.Format("%d", drawResData->m_intDataForTeams[1]);
	}
}


//------------------------------------------------------------------------
void CUIScoreboard::StoreCurrentScoreboard(bool endGame)
{
	CryLog("[CUIScoreboard] StoreCurrentScoreboard endGame:%d", endGame);

	m_showInGameLobby = endGame;
	m_hasStoredResults = true;

	bool bHasValidPlayers = false;

	CGameRules *pGameRules = g_pGame->GetGameRules();
	if (pGameRules)
	{
		m_gamemode = pGameRules->GetGameMode();

		UpdateGamemodeAndLevelName();

		m_isTeamGame = pGameRules->IsTeamGame();

		if (m_isTeamGame && m_localTeam==0)
			m_storedLocalTeam = 1;	// If no team is set default to 1
		else
			m_storedLocalTeam = m_localTeam;

		m_storedVanilla = !pGameRules->UseNanoSuit();

		string timeString = "";
		bool isSuddenDeath = false;
		GetGameRulesTimeString(pGameRules, timeString, isSuddenDeath);
		m_timeString = timeString.c_str();

		m_timeLimit = pGameRules->GetTimeLimit();
		m_scoreLimit = GetGamemodeSpecificScoreLimit(pGameRules);

		IGameRulesRoundsModule *pRoundsModule = pGameRules->GetRoundsModule();
		m_roundLimit = pRoundsModule ? pGameRules->GetRoundLimit() : 0;
		m_roundNumber = pRoundsModule ? CLAMP(pRoundsModule->GetRoundNumber(), 0, m_roundLimit) : 0;

		EntityId localActorId = g_pGame->GetIGameFramework()->GetClientActorId();

		if (m_isTeamGame && !m_individualScore)
		{
			// Update team scores
			m_teamScore[0] = 0;
			m_teamScore[1] = 0;

			IGameRulesPlayerStatsModule *pPlayerStatsModule = pGameRules->GetPlayerStatsModule();
			if (pPlayerStatsModule)
			{
				GetGamemodeSpecificTeamScores(pGameRules, m_teamScore[0], m_teamScore[1]);
			}

			for (int teamIdx = 0; teamIdx < 2; ++ teamIdx)
			{
				m_playerScoresTeam[teamIdx].clear();

				GetPlayerScores(m_playerScoresTeam[teamIdx], teamIdx+1, false);
				std::sort(m_playerScoresTeam[teamIdx].begin(), m_playerScoresTeam[teamIdx].end(), CompareScores);

				if (m_playerScoresTeam[teamIdx].size())
				{
					bHasValidPlayers = true;
				}
			}
		}
		else if (m_isTeamGame && m_individualScore)
		{
			m_playerScoresTeam[0].clear();
			m_playerScoresTeam[1].clear();
			for (int i=1; i<3; ++i)
			{
				GetPlayerScores(m_playerScoresTeam[0], i, false, true);
			}
			std::sort(m_playerScoresTeam[0].begin(), m_playerScoresTeam[0].end(), CompareScores);

			if (m_playerScoresTeam[0].size())
			{
				bHasValidPlayers = true;
			}
		}
		else
		{
			m_playerScoresTeam[0].clear();

			GetPlayerScores(m_playerScoresTeam[0], 0, false);
			std::sort(m_playerScoresTeam[0].begin(), m_playerScoresTeam[0].end(), CompareScores);

			if (m_playerScoresTeam[0].size())
			{
				bHasValidPlayers = true;
			}
		}
	}

	if (!bHasValidPlayers)
	{
		// You can receive the end game store scoreboard before players have been created causing an empty scoreboard.
		// Don't show the scoreboard if you're a late joiner and don't have player stats yet.
		CryLog("[UIScoreboard] scoreboard has no valid players, not storing");

		m_showInGameLobby = false;
		m_hasStoredResults = false;
	}
}

//------------------------------------------------------------------------
CryUserID CUIScoreboard::GetUserIDFromScoreboardChannelID(int channelId)
{
	CryUserID userId = CryUserInvalidID;

	CGameLobby* pGameLobby = g_pGame->GetGameLobby();
	if (pGameLobby != NULL && g_pGame->GetIGameFramework()->StartedGameContext() && g_pGame->GetIGameFramework()->GetClientChannel() && !g_pGame->IsGameSessionHostMigrating())
	{
		userId = pGameLobby->GetUserIDFromChannelID(channelId);
	}
	else
	{
		for (int i=0; i < 2; ++i)
		{
			const int numPlayerScores = m_playerScoresTeam[i].size();
			for (int playerIndex = 0; playerIndex < numPlayerScores; ++ playerIndex)
			{
				SPlayerScoreEntry *scoreEntry = &(m_playerScoresTeam[i][playerIndex]);

				if (scoreEntry->channelId == channelId)
				{
					return scoreEntry->userId;
				}
			}
		}
	}
	return userId;
}


void CUIScoreboard::SelectedPlayer(const int channelId)
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();

#if FE_POPUPMENU_ENABLED
	CFrontEndPopUpMenu *pPopUpMenu = pFlashMenu->GetPopUpMenu();
	if (pPopUpMenu)
	{
		pPopUpMenu->ClearEntries();
	}
#endif

	if (CMPMenuHub *pMPMenu = pFlashMenu->GetMPMenu())
	{
		if (CPadButtonsDisplay *pPadButtonDisplay = pFlashMenu->GetPadButtonDisplay())
		{
			if (CGameLobby* pGameLobby = g_pGame->GetGameLobby())
			{
				CryFixedStringT<8> channelIdStr;
				channelIdStr.Format("%u", channelId);
				CryUserID userId = GetUserIDFromScoreboardChannelID(channelId);
				if (userId.IsValid() && pGameLobby->CanShowGamercard(userId))
				{
					pPadButtonDisplay->AddTemporaryButton("x", GAMERCARD_STRING);
				}
				else
				{
					pPadButtonDisplay->RemoveTemporaryButton("x");
				}

				if (pFlashMenu->IsMenuActive(CFlashFrontEnd::eFlM_Scoreboard))
				{
					bool bAddPopUpOptions = false;
#if FE_POPUPMENU_ENABLED
					bAddPopUpOptions = (pPopUpMenu!=NULL);
#endif
					// Mute/Unmute
					pMPMenu->SetupMuteButtons(userId, bAddPopUpOptions, "mp_scoreboard_mute", channelIdStr.c_str());

#if FE_POPUPMENU_ENABLED
					if (pPopUpMenu)
					{
						CryUserID localUserId = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetUserID(g_pGame->GetExclusiveControllerDeviceIndex());
						bool isLocal = (localUserId.IsValid() && (userId == localUserId));
						if (userId.IsValid() && isLocal == false)
						{
							if(g_pGame->GetCVars()->sv_votingEnable)
							{
								// Vote kick
								pPopUpMenu->AddEntry("@menu_nav_caption_kick_vote", "mp_scoreboard_kick", channelIdStr.c_str());
							}


#if IMPLEMENT_PC_BLADES
							if (CGameFriendsMgr *pGameFriendsMgr = g_pGame->GetGameFriendsMgr())
							{
								const SGameFriendData* pMate = pGameFriendsMgr->GetFriendByCryUserId(userId);
								if(!pMate || (!pMate->AreAnyFlagsSet(eGFDF_isLocal|eGFDF_friendRequestPending) && !pMate->IsFriend()))
								{
									// Send friend request
									pPopUpMenu->AddEntry("@menu_popm_send_friend_req", "mp_lobby_add_friend", channelIdStr.c_str());
								}
							}
#endif
						}

#ifndef _RELEASE
						if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_useTestData)
						{
							pPopUpMenu->AddEntry("TEST", "", "");
						}
#endif

						if (pPopUpMenu->HasEntries())
						{
							pPadButtonDisplay->AddTemporaryButton("confirm", "@menu_nav_caption_select");
						}
					}
#endif //~FE_POPUPMENU_ENABLED
				}
			}
		}
	}
}


void CUIScoreboard::PressedPlayer(const int channelId)
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub())
	{
		if (pFlashMenu->IsMenuActive(CFlashFrontEnd::eFlM_Scoreboard))
		{
#if FE_POPUPMENU_ENABLED
			if (CFrontEndPopUpMenu *pPopUpMenu = pFlashMenu->GetPopUpMenu())
			{
				pPopUpMenu->OpenPopUpMenu();
			}
#else
			// If not using pop-up then select is mute
			pMPMenu->MutePlayer(channelId);	
#endif
		}
	}
}

//------------------------------------------------------------------------
void CUIScoreboard::UpdateStoredScoreboard(IFlashPlayer *pFlashPlayer, const bool bEndGame, const bool bHostMigrating)
{
	bool bSmallRows = false;
#if defined(SCOREBOARD_USE_SMALL_ROWS)
	bSmallRows = true;
#endif

	// Need to set gamemode and advance to have the correct gamemode frames initialized
	IFlashVariableObject *pScoreboardRoot = NULL;
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Root"), pScoreboardRoot);
	pScoreboardRoot->GotoAndStop(m_gamemodeName.c_str());
	pFlashPlayer->Advance(0.f);
	FE_FLASHOBJ_SAFERELEASE(pScoreboardRoot);

	SFlashVarValue pArgs[7] = { m_gamemodeName.c_str(), m_levelName.c_str(), bEndGame, bHostMigrating, !m_showInGameLobby, m_isTeamGame, bSmallRows };
	pFlashPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("Init"), pArgs, ARRAY_COUNT(pArgs));

	pFlashPlayer->Advance(0.f);

	SFlashVarValue pArgsSetLocalTeam [] =
	{
		SFlashVarValue(m_storedLocalTeam)
		, SFlashVarValue(m_storedVanilla)
	};
	
	pFlashPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("SetLocalTeam"), pArgsSetLocalTeam, 2);

	SFlashVarValue gameInfoArgs[6] = { m_timeLimit, m_scoreLimit, m_roundNumber, m_roundLimit, false, " " };
	pFlashPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("SetGameInfo"), gameInfoArgs, 6);

	pFlashPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("SetTimeRemaining"), SFlashVarValue(m_timeString.c_str()));

	if (m_isTeamGame)
	{
		SFlashVarValue scoreArgs[2] = { m_teamScore[0], m_teamScore[1] };
		pFlashPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("SetTeamScores"), scoreArgs, 2);
	}

	int teamId = m_isTeamGame ? 1 : 0;
	int numTeams = teamId + (m_isTeamGame ? 2 : 1);

	for (; teamId < numTeams; ++ teamId)
	{
		int index = MAX(0, teamId-1);

		const int numPlayerScores = m_playerScoresTeam[index].size();
		for (int playerIndex = 0; playerIndex < numPlayerScores; ++ playerIndex)
		{
			SPlayerScoreEntry *scoreEntry = &(m_playerScoresTeam[index][playerIndex]);

			const bool bRankValid = (scoreEntry->rank > 0);
			SFlashVarValue rankInt(scoreEntry->rank);
			SFlashVarValue rankNull("");

			SFlashVarValue args[] = {	scoreEntry->team, 
				playerIndex, 
				scoreEntry->playerName.c_str(),
				bRankValid ? rankInt : rankNull,
				scoreEntry->reincarnations,
				scoreEntry->score, 
				scoreEntry->kills,
				scoreEntry->assists,
				scoreEntry->deaths, 
				false,	// Don't show if dead
				scoreEntry->gamemodeData1,
				scoreEntry->isLocal,
				scoreEntry->channelId,
				scoreEntry->squadState,
				0,		// No voice support
				false,	// Has objective
				0		// Ping
			};
			pFlashPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("SetPlayerEntry"), args, ARRAY_COUNT(args));
		}
	}
	
	pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("ClearPlayers")); // Clear all other rows
}

//------------------------------------------------------------------------
void CUIScoreboard::UpdateGamemodeAndLevelName()
{
	m_gamemodeName = "";
	m_levelName = "";
	m_individualScore = false;

	if (CGameRules *pGameRules = g_pGame->GetGameRules())
	{
		m_gamemodeName = pGameRules->GetEntity()->GetClass()->GetName();
		m_individualScore = pGameRules->IndividualScore();
		if (ILevel *pLevel = g_pGame->GetIGameFramework()->GetILevelSystem()->GetCurrentLevel())
		{
			if (ILevelInfo *pLevelInfo = pLevel->GetLevelInfo())
			{
				string displayName = pLevelInfo->GetDisplayName();
				m_levelName = CHUDUtils::LocalizeString(displayName);
			}
		}
	}
}

//------------------------------------------------------------------------
CUIScoreboard::SPlayerScoreEntry* CUIScoreboard::GetMVP(EGameMode gamemode, TFixedArrayScores* pScoresArray, string& gamemodeMVPString, int& score)
{
	SPlayerScoreEntry* pResult = NULL;

	CRY_ASSERT(pScoresArray);

	if (CPersistantStats *pPersistantStats = g_pGame->GetPersistantStats())
	{
		CPersistantStats::SMVPCompare mvpCompare(0, 0, 0, 0, 0);

		TFixedArrayScores::iterator iter = pScoresArray->begin();
		TFixedArrayScores::iterator iterEnd = pScoresArray->end();
		for (;iter!=iterEnd;++iter)
		{
			SPlayerScoreEntry* pEntry = &(*iter);
			CPersistantStats::SMVPCompare currentCompare(pEntry->kills, pEntry->deaths, pEntry->assists, pEntry->score, pEntry->gamemodeData1);
			if (!pResult)
			{
				pResult = pEntry;
				mvpCompare = currentCompare;
				continue;
			}

			if (mvpCompare.CompareForMVP(gamemode, currentCompare)==false)
			{
				pResult = pEntry;
				mvpCompare = currentCompare;
			}
		}

		score = mvpCompare.MVPScore(gamemode);
	}

	switch (gamemode)
	{
	case eGM_InstantAction:
	case eGM_AllOrNothing:
		gamemodeMVPString = "@ui_hud_mvp_InstantAction";
		break;
	case eGM_TeamInstantAction:
		gamemodeMVPString = "@ui_hud_mvp_TeamInstantAction";
		break;
	case eGM_Extraction:
		gamemodeMVPString = "@ui_hud_mvp_Extraction";
		break;
	case eGM_Assault:
		gamemodeMVPString = "@ui_hud_mvp_Assault";
		break;
	case eGM_CaptureTheFlag:
		gamemodeMVPString = "@ui_hud_mvp_CaptureTheFlag";
		break;
	case eGM_CrashSite:
		gamemodeMVPString = "@ui_hud_mvp_CrashSite";
		break;
	default:
		gamemodeMVPString = "";
		break;
	};

	return pResult;
}

bool CUIScoreboard::ShouldShowDeathIcons( CGameRules * pGameRules )
{
	bool bShowDeathIcons = true;

	if (IGameRulesStateModule* pStateModule=pGameRules->GetStateModule())
	{
		IGameRulesStateModule::EGR_GameState state = pStateModule->GetGameState();
		if (state == IGameRulesStateModule::EGRS_PostGame)
		{
			bShowDeathIcons = false;
		}
		else
		{
			IGameRulesRoundsModule * pRoundsModule = pGameRules->GetRoundsModule();
			if (pRoundsModule)
			{
				bShowDeathIcons = !pRoundsModule->IsRestarting();
			}
		}
	}

	return bShowDeathIcons;
}

#undef SCOREBOARD_UPDATE_FREQUENCY
#undef SCOREBOARD_LATENCYBAR_MAX_PING
#undef SCOREBOARD_USE_SMALL_ROWS
