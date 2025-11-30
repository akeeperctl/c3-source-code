#ifndef __CHALLENGES_BAR_POPULATOR_H__
#define __CHALLENGES_BAR_POPULATOR_H__


#include "Challenges/ChallengeEnums.h"

struct IFlashPlayer;
struct IFlashVariableObject;

class CChallengesBarPopulator
{
public:
	CChallengesBarPopulator();
	~CChallengesBarPopulator();

	void SetFlashObjects(IFlashPlayer * pPlayer, IFlashVariableObject * pRoot, IFlashVariableObject * pChallengesArr);
	bool UpdateChallengesBar(bool bCompactVersion=false, bool bShowNullTasks = true, bool bShowProgress=false);
	void Clear();

private:
	void CreateFlashObjectFromSelectedChallenge(CChallengeManager* pChallengeManager, const Challenge::EType challengeType, bool bShowNullTasks, bool bShowProgress) const;

	IFlashPlayer * m_pFlashPlayer;
	IFlashVariableObject * m_pRoot;
	IFlashVariableObject * m_pChallengesArr;

};

#endif