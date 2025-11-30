#ifndef ___HUD_PSLSCORELEMENT___
#define ___HUD_PSLSCORELEMENT___

#include "HUD/Objects/HUDObject.h"
#include "HUD/Objects/HUD_PSL_CaptureBar.h"
#include "GameRulesModules/GameRulesObjective_PowerStruggle.h"

class CHUD_PSLScoreElement : public CHUDObject
{
public :
	CHUD_PSLScoreElement();

	void Init( void );
	virtual void PreDelete( void );

	void Draw( void );

	void OnHUDEvent(const SHUDEvent& event);

	void Update( float frameTime );

	void UpdateFlash( void );

private :
	CHUD_PSL_CaptureBarImpl m_impl;
	IHUDAsset* m_pPSLScoreElement;

	IFlashVariableObject *m_root;
	IFlashVariableObject *m_spear1;
	IFlashVariableObject *m_spear2;
	IFlashVariableObject *m_spear3;
	IFlashVariableObject *m_giantSpear;
	IFlashVariableObject *m_playerBar;
	IFlashVariableObject *m_enemyBar;
	IFlashVariableObject *m_gameStateText;
	IFlashVariableObject *m_gameTimer;
	IFlashVariableObject *m_gameTimerText;

	CGameRulesObjective_PowerStruggle::ENodeHUDState m_spear1State;
	CGameRulesObjective_PowerStruggle::ENodeHUDState m_spear2State;
	CGameRulesObjective_PowerStruggle::ENodeHUDState m_spear3State;
	CGameRulesObjective_PowerStruggle::ENodeHUDState m_giantSpearState;

	// score board data.
	int m_ownTeamScore;
	int m_enemyTeamScore;
	int m_ownTeamScoreForBar;
	int m_enemyTeamScoreForBar;
	int m_ownScore;
	int m_ownTeam;
	int m_roundTime;
	int m_scoreLimit;
	int m_staticTimeLimit;

	float m_giantSpearTeam1Charge;
	float m_giantSpearTeam2Charge;
	int m_firstPhaseEndScoreTeam1;
	int m_firstPhaseEndScoreTeam2;
	bool m_giantSpearVisible;
	bool m_giantSpearVisibleBeingUsed;

	bool m_bForceUpdate;

	void DisableSpearIconsForGiantSpearPhase();
};

#endif // ___HUD_PSLSCORELEMENT___