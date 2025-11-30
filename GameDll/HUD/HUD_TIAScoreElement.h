#ifndef ___CHUD_TIASCOREELEMENT___
#define ___CHUD_TIASCOREELEMENT___

#include "HUD/Objects/HUDObject.h"

class CHUD_TiaScoreElement : public CHUDObject
{
private :
	enum ETIASE_Flags{
		eTSEF_None          = 0,
		eTSEF_progressEnemy = BIT(0),
		eTSEF_progressTeam  = BIT(1),
		eTSEF_teamScore     = BIT(2),
		eTSEF_enemyScore    = BIT(3),
		eTSEF_roundTime     = BIT(4),
		eTSEF_all = (eTSEF_progressEnemy|eTSEF_progressTeam|eTSEF_teamScore|eTSEF_enemyScore|eTSEF_roundTime)
	};

public:

	CHUD_TiaScoreElement();

	//CHUDObject
	virtual void Update( float frameTime );
	virtual void Draw( void );
	virtual void Init( void );
	virtual void PreDelete( void );
	virtual void OnHUDEvent(const SHUDEvent& event);
	//~CHUDObject

private:

	void UpdateData( void );
	void UpdateFlash( void );

	IFlashVariableObject* m_ownScoreText;
	IFlashVariableObject* m_enemyScoreText;
	IFlashVariableObject* m_timerText;
	IFlashVariableObject* m_voOwnTeamProgBar;
	IFlashVariableObject* m_voEnemyTeamProgBar;
	IFlashVariableObject* m_voGameStatusText;

	// score board data.
	int m_ownTeamScore;
	int m_enemyTeamScore;
	int m_ownScore;
	int m_ownTeam;
	int m_roundTime;
	int m_scoreLimit;

	int8 m_flags;
	bool m_gamestatusVisible;
};

#endif //___CHUD_TIASCOREELEMENT___
