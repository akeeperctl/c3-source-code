#ifndef ___CHUD_EXTSCOREELEMENT___
#define ___CHUD_EXTSCOREELEMENT___

#include "HUD/Objects/HUDObject.h"

class CHUD_ExtScoreElement : public CHUDObject
{
private :
	enum EEXTSE_Flags{
		eTSEF_None            = 0,
		eTSEF_progressEnemy   = BIT(0),
		eTSEF_progressTeam    = BIT(1),
		eTSEF_teamId          = BIT(2),
		eTSEF_roundTime       = BIT(3),
		eTSEF_attacking       = BIT(4),
		eTSEF_extractionsLeft = BIT(5),
		eTSEF_roundsWonFriendly = BIT(6),
		eTSEF_roundsWonEnemy = BIT(7),
		eTSEF_all = (eTSEF_progressEnemy|eTSEF_progressTeam|eTSEF_teamId|eTSEF_roundTime|eTSEF_attacking|eTSEF_extractionsLeft|eTSEF_roundsWonFriendly|eTSEF_roundsWonEnemy)
	};

public:

	CHUD_ExtScoreElement();

	//CHUDObject
	virtual void Init( void );
	virtual void PreDelete( void );
	virtual void Update(float frameTime);
	virtual void Draw( void );
	virtual void OnHUDEvent(const SHUDEvent& event);
	//~CHUDObject

private:

	void UpdateData( void );
	void UpdateFlash( void );

	IFlashVariableObject* m_playerScoreAndProg;
	IFlashVariableObject* m_playerScoreText;
	IFlashVariableObject* m_playerTeamProgBar;

	IFlashVariableObject* m_enemyScoreAndProg;
	IFlashVariableObject* m_enemyScoreText;
	IFlashVariableObject* m_enemyTeamProgBar;

	IFlashVariableObject* m_timeText;
	IFlashVariableObject* m_gameStateText;

	// score board data.
	int m_extractionsLeft;
	int m_roundTime;
	int m_scoreLimit;
	int m_roundsWonFriendly;
	int m_roundsWonEnemy;

	bool m_isAttacking;
	bool m_suddenDeath;
	int8 m_flags;
};

#endif //___CHUD_EXTSCOREELEMENT___
