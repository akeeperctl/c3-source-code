#ifndef __UI_SCOREBOARD_H__
#define __UI_SCOREBOARD_H__

//-----------------------------------------------------------------------------------------------------
#include "HUD/HUDEventDispatcher.h"
#include "GameRulesTypes.h"
#include <CryFixedArray.h>
#include "GameRulesModules/IGameRulesPlayerStatsModule.h"
#include "Network/Lobby/SessionNames.h"

struct IFlashPlayer;

class CUIScoreboard : public IHUDEventListener
{
public:

	CUIScoreboard();
	virtual ~CUIScoreboard();

	void Init(IFlashPlayer *pFlashPlayer);
	void Update(float frameTime, IFlashPlayer *pFlashPlayer);

	// winner is team id, or entity id. if not endGame it's end of a round
	void UpdateEndScoreboard(IFlashPlayer *pFlashPlayer, const bool endGame, const int winner, const EGameOverReason endReason, const bool clientScoreIsTop, const char* messageVictoryDesc=NULL, const char*messageVictory=NULL, const int winRes=ESVC_DrawResolution_invalid);
	void ScoreVisible(IFlashPlayer *pFlashPlayer, const bool endGame);
	void StoreCurrentScoreboard(bool endGame);
	
	int LocalPlayerPosition( EntityId localActorId, int * pTotalPlayers = NULL, const bool allowJointScores = false );

	CryUserID GetUserIDFromScoreboardChannelID(int channelId);

	const bool IsActive() const { return m_active; }
	void SetActive(bool active) { m_active = active; }

	void RegisterForHUDEvents();
	void UnregisterForHUDEvents();

	// IHUDEventListener
	virtual void OnHUDEvent(const SHUDEvent& event);
	// ~IHUDEventListener

	void SelectedPlayer(const int channelId);
	void PressedPlayer(const int channelId);

	void UpdateStoredScoreboard(IFlashPlayer *pFlashPlayer, const bool bEndGame, const bool bHostMigrating);
	

	ILINE bool HasStoredResults() { return m_hasStoredResults; }
	ILINE bool ShowGameLobbyEndGame() { return m_showInGameLobby && m_hasStoredResults; }
	ILINE void RemoveShowInGameLobby() { m_showInGameLobby = false; }
	ILINE void ClearLastMatchResults() { m_hasStoredResults = false; RemoveShowInGameLobby(); }

private:

	enum EWinState
	{
		eWS_draw = 0,
		eWS_win,
		eWS_lose,
	};

	struct SMarinesSurvival
	{
		SMarinesSurvival(EntityId id, float time, bool isLocal)
			: m_time(time)
			, m_id(id)
			, m_bIsLocal(isLocal)
		{}

		static bool CompareFunction(const SMarinesSurvival &lv, const SMarinesSurvival &rv)
		{
			if (lv.m_time == rv.m_time)
			{
				if (lv.m_bIsLocal)
				{
					return true;
				}
			}
			return lv.m_time > rv.m_time;
		}

		EntityId m_id;
		float m_time;
		bool m_bIsLocal;
	};

	struct SPlayerScoreEntry
	{
		SPlayerScoreEntry()
		{
			userId = CryUserInvalidID;
			playerId = 0;
			channelId = 0;
			rank = 0;
			reincarnations = 0;
			score = 0;
			kills = 0;
			deaths = 0;
			assists = 0;
			team = 0;
			gamemodeData1 = 0;
			voiceState = 0;
			squadState = 0;
			ping = CRYLOBBY_INVALID_PING;
			isDead = false;
			isLocal = false;
			hasGamemodeObjective = false;
			isSpectatorOnly = false;
		};

#ifndef _RELEASE
		void SetDebugValues()
		{
			playerId = channelId = cry_rand()%100;
			rank = cry_rand()%50;
			reincarnations = cry_rand()%10;
			score = 100000;
			kills = 200;
			deaths = 30;
			assists = 4;
			gamemodeData1 = 5;
			voiceState = cry_rand()%3;
			squadState = cry_rand()%3;
			ping = cry_rand()%1500;
			isDead = (cry_rand()%2)!=0;
			hasGamemodeObjective = (cry_rand()%2)!=0;
		}
#endif

		EntityId playerId;
		CryUserID userId;
		uint32 channelId;
		int rank;
		int reincarnations;
		int score;
		int kills;
		int deaths;
		int assists;
		int team;
		int gamemodeData1;
		//int gamemodeData2; etc..
		int voiceState; // 0:no voice, 1:voice, 2:voice but muted
		int squadState; // 0:none, 1:member 2:leader
		CryFixedStringT<DISPLAY_NAME_LENGTH> playerName;
		CryPing ping;
		bool isDead;
		bool isLocal;
		bool isSpectatorOnly;
		bool hasGamemodeObjective;
	};

	typedef CryFixedArray<SPlayerScoreEntry, MAX_PLAYER_LIMIT> TFixedArrayScores;
	typedef CryFixedStringT<32> TFixedString32;
	typedef CryFixedStringT<16> TFixedString16;

	void GetPlayerScores(TFixedArrayScores &playerScores, int teamId, bool includeSpectators, bool forceTeam0 = false);
	int GetSquadState(CryUserID userId);

	void UpdateTeamGame(IFlashPlayer *pFlashPlayer);
	void UpdateNonTeamGame(IFlashPlayer *pFlashPlayer, bool bSendTeams);

	bool ShouldShowDeathIcons( CGameRules * pGameRules );

	void GetGamemodeSpecificPlayerData(SPlayerScoreEntry *pScoreEntry, const SGameRulesPlayerStat *pPlayerStats);
	void GetGamemodeSpecificTeamScores(CGameRules *pGameRules, int &team1Score, int &team2Score);
	int		GetGamemodeSpecificScoreLimit(CGameRules *pGameRules);

	SPlayerScoreEntry* GetMVP(EGameMode gamemode, TFixedArrayScores* pScoresArray, string& gamemodeMVPString, int& score);
	void SetDrawResolution(const SDrawResolutionData* drawResData, TFixedString16 &team1, TFixedString16 &team2);
	const bool ShouldSetDrawResolution(const int winResolution, const ESVC_DrawResolution resolution, const  EWinState winState);

	void GetGameRulesTimeString(CGameRules *pGameRules, string &timeString, bool &isSuddenDeath);
	void UpdateGamemodeAndLevelName();

	TFixedString32 m_gamemodeName;
	TFixedString32 m_levelName;
	TFixedString16 m_timeString;

	TFixedArrayScores m_playerScoresTeam[2];

	int m_teamScore[2];
	int m_teamRoundScore[2];
	
	int m_gameModeTeamScoreOverrideA[2];
	int m_gameModeTeamScoreOverrideB[2];

	int m_roundNumber;
	int m_scoreLimit;
	int m_roundLimit;
	
	int m_localTeam;
	int m_storedLocalTeam;
	
	EGameMode m_gamemode;

	float m_timeLimit;
	float m_lastUpdateTime;
	
	bool m_active;
	bool m_showInGameLobby;
	bool m_hasStoredResults;
	bool m_storedVanilla;

	bool m_updateLocalTeam;
	bool m_isSuddenDeath;
	bool m_isTeamGame;	// Used for previous game's scoreboard
	bool m_individualScore; // Used for previous game's scoreboard

	static bool CompareScores(const SPlayerScoreEntry &elem1, const SPlayerScoreEntry &elem2);
};


#endif // ~__UI_SCOREBOARD_H__

