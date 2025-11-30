#ifndef ___HUD_IASCOREELEMENT___
#define ___HUD_IASCOREELEMENT___

#include "HUD/Objects/HUDObject.h"

class CGameRules;

class CHUD_IAScoreElement : public CHUDObject
{
public:

	CHUD_IAScoreElement();
	virtual ~CHUD_IAScoreElement();

	//CHUDObject
	virtual void Init( void );
	virtual void PreDelete( void );
	virtual void Update(float frameTime);
	virtual void Draw( void );
	virtual void OnHUDEvent(const SHUDEvent& event);
	//~CHUDObject

private:

	void UpdateData();
	void UpdateFlash(int roundTime, int ownScore, int ownRank);

private:

	IHUDAsset*            m_pPlayer;


	IFlashVariableObject* m_ownScoreText;
	IFlashVariableObject* m_ownRankText;
	IFlashVariableObject* m_ownRankSuffixText;
	IFlashVariableObject* m_ownTimerText;
	IFlashVariableObject* m_scoreBar;
	IFlashVariableObject* m_gameStateText;

	int                   m_roundTimeLimit;
	int                   m_roundScoreLimit;
	int                   m_roundTime;
	int                   m_ownScore;
	int                   m_ownDeaths;
	int                   m_ownRank;
	int                   m_numberOfPlayers;

	bool                  m_firstUpdate;
};


#endif // ___HUD_IASCOREELEMENT___
