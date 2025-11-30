#ifndef ___HUD_CTFSCOREELEMENT___
#define ___HUD_CTFSCOREELEMENT___

#include "HUD/Objects/HUDObject.h"

class CGameRules;

class CHUD_CtfScoreElement : public CHUDObject
{
private:

	enum EFlagStatesFrames
	{
		eCTFFS_InBase=1,
		eCTFFS_NotInBase = 2,
		eCTFFS_CarriedType1 = 3,
		eCTFFS_CarriedType2 = 4,
		eCTFFS_Dropped = 5,
	};

	enum EMessageStates
	{
		ECTFHud_Neutral = 0,
		ECTFHud_Friendly,
		ECTFHud_Enemy,
		ECTFHud_Off,
	};

	enum EDirtyFlags
	{
		eNone				= 0,
		eOwnFlag		= BIT(0),
		eEnemyFlag	= BIT(1),
		eOwnScore		= BIT(2),
		eEnemyScore = BIT(3),
		eTime				= BIT(4),
		eAll				= 0xFF
	};

public:

	CHUD_CtfScoreElement();
	virtual ~CHUD_CtfScoreElement();

	//CHUDObject
	virtual void Init( void );
	virtual void PreDelete( void );
	virtual void Update(float frameTime);
	virtual void Draw( void );
	virtual void OnHUDEvent(const SHUDEvent& event);
	//~CHUDObject

private:

	void UpdateData( void );
	bool UpdateFlashForFlagState(const ESpawnEntityState inEntityState, IFlashVariableObject *inVoFlagClip, IFlashVariableObject *inVoFlagStateText);
	void UpdateFlash( const int ownTeam, const int enemyTeam );
	void UpdateGameStatePrompt(CGameRules* pGameRules, int iTeam, bool bFlagCarrier);

	void UpdateDirtyData( const int newi, int& oldi, const int flag );
	void UpdateDirtyData( const ESpawnEntityState inNewState, ESpawnEntityState& ioOldState, const int flag );
	void UpdateDirtyData( const float newf, float& oldf, const int flag );

	void UpdateScoreFlash( const int ifdirty, const int newi, IFlashVariableObject* pFlashObjText, IFlashVariableObject* pFlashObjbar);

private:

	ESpawnEntityState m_flagEntityState[3];	// to allow team 1,2 usage
	ESpawnEntityState m_lastFlagEntityState[3];
	EntityId m_flagEntityId[3];

	IHUDAsset* m_pPlayer;

	IFlashVariableObject* m_ownFlag;
	IFlashVariableObject* m_enemyFlag;
	IFlashVariableObject* m_ownFlagStateText;
	IFlashVariableObject* m_enemyFlagStateText;
	IFlashVariableObject* m_ownScoreText;
	IFlashVariableObject* m_enemyScoreText;
	IFlashVariableObject* m_ownScoreProgbar;
	IFlashVariableObject* m_enemyScoreProgbar;
	IFlashVariableObject* m_time;
	IFlashVariableObject* m_gameState;

	// score board data.
	int m_ownTeamScore;
	int m_enemyTeamScore;
	int m_ownTeam;
	int m_roundTime;
	int m_scoreLimit;

	bool m_carryingEnemyFlag;

	int8 m_flags;
};


#endif // ___HUD_CTFSCOREELEMENT___
