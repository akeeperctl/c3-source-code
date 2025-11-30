#ifndef ___HUD_ASSCOREELEMENT___
#define ___HUD_ASSCOREELEMENT___

#include "HUD/Objects/HUDObject.h"

#include "GameRulesModules/GameRulesCombiCaptureObjective.h"

class CGameRules;

#define HUD_ASSE_NUMBER_OF_TERMINALS 6
#define PLAYER_ICONS_IN_ASSET 16
#define PLAYER_ICONS_TEAM (PLAYER_ICONS_IN_ASSET/2)
#define MAX_PLAYERS_TEAM (MAX_PLAYER_LIMIT/2)
#define UNUSED_ICONS (PLAYER_ICONS_IN_ASSET - MAX_PLAYER_LIMIT)

class CHUD_AsScoreElement : public CHUDObject
{
private:

	enum EDirtyFlags
	{
		ECTFDF_none           = 0,
		ECTFDF_ownTeamScore   = BIT(0),
		ECTFDF_enemyTeamScore = BIT(1),
		ECTFDF_roundTime      = BIT(2),
		ECTFDF_gameState      = BIT(3),
		//ECTFDF_roundTimeLimit = BIT(3),
		//ECTFDF_team           = BIT(4),
		ECTFDF_all            = 0xFF
	};

	struct STerminalInfo
	{
		uint8  beingCaptured : 1;
	};

	struct SFlashTerminalInfo
	{
		enum EState
		{
			ETFIS_Invalid,
			ETFIS_AttackingAndTeamOwned,
			ETFIS_AttackingAndEnemyOwned,
			ETFIS_DefendingAndTeamOwned,
			ETFIS_DefendingAndEnemyOwned,
		};

		SFlashTerminalInfo();
		void Init( IHUDAsset* pAsset, const char* path );
		void PreDelete( void );
		void UpdateState( const bool attacking, const bool showAttackedState);


		IFlashVariableObject* m_pIcon;
		int8 m_state;
	};

	enum EMessageStates
	{
		ECTFHud_Neutral = 0,
		ECTFHud_Friendly,
		ECTFHud_Enemy,
		ECTFHud_Off,
	};

public:

	CHUD_AsScoreElement();
	virtual ~CHUD_AsScoreElement();

	//CHUDObject
	virtual void Init( void );
	virtual void PreDelete( void );
	virtual void Update(float frameTime);
	virtual void OnHUDEvent(const SHUDEvent& event);
	//~CHUDObject

private:

	void Reset(const bool isInitialising);

	void UpdateData( void );
	void UpdateFlash( void );
	void BooleanFlashUpdates( void );
	void UpdateGameStatePrompt( void );

	void SetGameStateMessage( const char* msg, const EMessageStates state );

	void InsertNewTerminalIntoOrderedStatusIdxs(int newTerminalIdx);

	void UpdateDirtyData( const int newi, int& oldi, const EDirtyFlags flag );
	void UpdateDirtyData( const float newf, float& oldf, const EDirtyFlags flag );

	void UpdateTeamsData();
	void UpdatePlayerIcons();

	void UpdateIconsTeam( int team, uint8 alivePlayersTeam, uint8 totalPlayersTeam, IFlashVariableObject ** pPlayerIconsArray );

private:

	SFlashTerminalInfo m_flashTerminalInfos[HUD_ASSE_NUMBER_OF_TERMINALS];
	int  m_flashTerminalOrderedStatusIdxs[HUD_ASSE_NUMBER_OF_TERMINALS];
	STerminalInfo  m_terminalInfos[HUD_ASSE_NUMBER_OF_TERMINALS];
	STerminalInfo  m_terminalInfosLastFrame[HUD_ASSE_NUMBER_OF_TERMINALS];
	EntityId  m_terminalEids[HUD_ASSE_NUMBER_OF_TERMINALS];

	IFlashVariableObject* m_pDownloadProgress;
	IFlashVariableObject* m_pOwnScoreText;
	IFlashVariableObject* m_pEnemyScoreText;
	IFlashVariableObject* m_pTimeText;
	IFlashVariableObject* m_pGameStateText;
	IFlashVariableObject* m_pPercent;
	IFlashVariableObject* m_playerIconsTeam1Array[MAX_PLAYERS_TEAM];
	IFlashVariableObject* m_playerIconsTeam2Array[MAX_PLAYERS_TEAM];

	int m_ownTeamScore;
	int m_enemyTeamScore;
	int m_ownScore;
	int m_ownTeam;
	int m_roundTime;
	int m_roundTimeLimit;

	int m_numTerminalIdxs;
	int m_numFlashTerminals;

	float m_overallProgress;

	bool m_isAttacking;

	uint8 m_numRounds;
	uint8 m_alivePlayersTeam1;
	uint8 m_alivePlayersTeam2;
	uint8 m_deadPlayersTeam1;
	uint8 m_deadPlayersTeam2;
	uint8 m_localTeam;
	uint8 m_attackerTeam;

	uint8 m_overallProgressUpdated : 1;
	uint8 m_localDownloading : 1;
	uint8 m_localDownloadingLast : 1;
	uint8 m_localDownloadedLastFrame : 1;
	uint8 m_localDownloadedLastFrameLast : 1;

	uint8 m_dirtyFlags;
};


#endif // ___HUD_ASSCOREELEMENT___
