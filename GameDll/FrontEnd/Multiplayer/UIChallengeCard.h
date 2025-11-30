#ifndef __UI_CHALLENGE_CARD_H__
#define __UI_CHALLENGE_CARD_H__

//--------------------------------------------------------------------------------------------------------------

#include "Challenges/ChallengeEnums.h"

//--------------------------------------------------------------------------------------------------------------

class CPlayerChallengeCard;
class CChallengeManager; 
struct IFlashVariableObject;
struct IFlashPlayer;

//---------------------------------------------------------------------------

class CUIChallengeCard
{
public:
	CUIChallengeCard();
	~CUIChallengeCard();

	void Init(IFlashPlayer* pFlashPlayer, const char* pRootPath);
	void PreDelete();
	void UpdateDisplay(IFlashPlayer* pFlashPlayer);
	bool OnCommand(const char* pCommand, const char* pArgs);

private:
	void SelectCurrentChallenge(const CPlayerChallengeCard& challengeCard, const Challenge::EType challengeType) const;
	void CreateFlashObjectFromSelectedChallenge(IFlashPlayer* pPlayer, CChallengeManager *pChallengeMgr, const Challenge::EType challengeType) const;

	int										m_currentGroup;
	int										m_currentIndex;

	IFlashVariableObject*	m_pChallengeRoot;
	IFlashVariableObject* m_pLobbyStatusText;
	IFlashVariableObject*	m_pSquadStatusText;
	IFlashVariableObject* m_pChallengesArrays[Challenge::eCT_Max];
};

//--------------------------------------------------------------------------------------------------------------

#endif //__UI_CHALLENGE_CARD_H__
