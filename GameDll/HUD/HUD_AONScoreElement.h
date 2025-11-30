#include "GameRulesModules/GameRulesSurvivorOneVictoryConditions.h"

#if SURVIVOR_ONE_ENABLED

#ifndef ___HUD_AONSCOREELEMENT___
#define ___HUD_AONSCOREELEMENT___

#include "HUD/Objects/HUDObject.h"

#include "HUD/HUDUtils.h"
#include "GameRulesModules/IGameRulesKillListener.h"

class CGameRules;

class CHUD_AONScoreElement :	public CHUDObject,
															public IGameRulesKillListener
{
private:

public:

	CHUD_AONScoreElement();
	virtual ~CHUD_AONScoreElement();

	//CHUDObject
	virtual void Init( void );
	virtual void PreDelete( void );
	virtual void Update(float frameTime);
	virtual void Draw( void );
	//virtual void OnHUDEvent(const SHUDEvent& event);
	//~CHUDObject

	void OnHUDEvent(const SHUDEvent& event);

	// IGameRulesKillListener
	virtual void OnEntityKilledEarly(const HitInfo &hitInfo) {};
	virtual void OnEntityKilled(const HitInfo &hitInfo);
	// ~IGameRulesKillListener

private:

	void UpdateData();
	void UpdateFlash(int roundTime, int ownScore, int ownRank, bool suddenDeath, int numStats, int numAlive, int numEliminated, int lives);

	void SetRemainingText(const int slot, IFlashVariableObject* text, const EntityId list[], const int count);

private:

	IHUDAsset*            m_pPlayer;

	IFlashVariableObject* m_pPlayersLives;
	IFlashVariableObject* m_pPlayersLivesCount;
	IFlashVariableObject* m_playerLivesText;

	IFlashVariableObject* m_ownScoreText;
	IFlashVariableObject* m_rankText;
	IFlashVariableObject* m_rankSuffixText;

	IFlashVariableObject* m_timeText;

	IFlashVariableObject* m_remainingText;
	IFlashVariableObject* m_enemyList1;
	IFlashVariableObject* m_enemyList2;
	IFlashVariableObject* m_enemyList3;
	IFlashVariableObject* m_enemyList4;
	IFlashVariableObject* m_enemyList5;

	IFlashVariableObject* m_gameStateText;

	int m_roundTime;
	int m_ownScore;
	int m_ownRank;
	bool m_suddenDeath;
	int m_numStats;
	int m_numAlive;
	int m_numEliminated;
	int m_lives;

	bool m_firstUpdate;
	bool m_newEntityDeath;
};


#endif // ___HUD_AONSCOREELEMENT___

#endif // SURVIVOR_ONE_ENABLED