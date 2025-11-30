/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios
-------------------------------------------------------------------------
History:
- 09:12:2011		Created by Jonathan Bunner
 
Desc:
	Class that manages the subset of all challenges that the player can
	currently particpate in. (e.g. 3 Chance, 3 Social, 1 Lobby challenge). 
	The player can set one active challenge of each type (where there is 
	a choice). This class is responsible for
	- Updating Active Challenges
	- Allowing the selection of an 'active' challenge from each category
	- Handling Completion + Failure of challenges

*************************************************************************/

#ifndef __PLAYERCHALLENGECARD_H__
#define __PLAYERCHALLENGECARD_H__

// includes
#include "ChallengeEnums.h"
#include "ChallengeHelpers.h"

// forward decls
class CChallengeManager;
class CChallenge; 

// Helper class
struct SSelectableArray
{
	SSelectableArray()
	{
		m_selectedIndex = 0; 
		m_type = Challenge::eCT_Invalid; 
	}

	CChallenge* GetSelected() const; 

	TChallengeArray m_array; 
	TChallengeArray m_arrayOld; 
	uint m_selectedIndex; 
	Challenge::EType m_type;
};

// main class decl
class CPlayerChallengeCard 
{
public:

	CPlayerChallengeCard();
	~CPlayerChallengeCard(); 

	void Init(CChallengeManager* pChallengeManager); 

	void Update(const float dt);

	// Challenge selection
	void SelectNext(const Challenge::EType type); 
	void SelectPrev(const Challenge::EType type); 
	void SelectIndex(const Challenge::EType type, uint index);

	// Allow read only access to external systems
	const SSelectableArray* GetChallengeArray(const Challenge::EType challengeType) const;

	// Only systems with non const access(e.g. challenge manager) can call these
	void ResetAllChallengeProgress(const bool bResetSquadChallengeProgress);			// resets any accrued progress on failed/completed challenges
	void ReplaceAllFinishedChallengesWithNew(); // failed/completed challenges will be replaced by new challenges
	void ReplaceFinishedSquadChallengesWithNew(); 

	void NotifyNewMatchStarted(); 
	void NotifyMatchCompleted(); 
	void ForceLobbyChallengeRefresh();
	void SetCategoryEnabled(const Challenge::EType challengeType, bool bEnabled);

	CChallenge* RefreshSquadChallengeTargetAndXP();
	void				RemoveSquadChallenges(); 

	void ForceSetSquadChallenge(CChallenge* pChallenge); 

	CChallenge* GetActiveSquadChallenge();
	const CChallenge* GetActiveSquadChallenge() const; 

#ifndef _RELEASE
	// Cvar reg
	void RegisterCVars() const;
	void UnregisterCVars() const; 
#endif //#ifndef _RELEASE

private:

	void FillAllSlotsWithChallenges(TChallengeArray& array, const Challenge::EType challengeType);

	// Handy function to allow generic logic
	SSelectableArray* SelectArrayByType(const Challenge::EType type);
	const SSelectableArray* SelectArrayByType(const Challenge::EType type) const;

	// Generic update functions
	void UpdateChallengeArray(const SSelectableArray& challengeContainer, const float dt);

	void ProcessCompletedChallenges(SSelectableArray& challengeContainer);
	void ProcessCompletedChallenge(SSelectableArray& challengeContainer, const uint index); 

	void ReplaceFinishedChallengesWithNew(SSelectableArray& challengeContainer);
	void ReplaceChallengeWithNew(SSelectableArray& challengeContainer, const uint index);

	void ResetAllChallengeProgress(SSelectableArray& challengeContainer); 
	CChallenge* GetSelectedChallenge(const Challenge::EType challengeType) const;

	void DecrementNumMatchesRemainingForAllOfType(Challenge::EType challengeType); 
	void StoreCurrentChallenges();

	void UpgradeSquadChallengeToNextProgressionTier(CChallenge& challenge); 

	// Challenge Type specific functions //
	// TODO - lots of friend/social stuff
	// In game prompts for chance challenges etc

	// Debug //
#ifndef _RELEASE
	void DebugUpdate(const float dt); 
	void DumpAllChallengeData(const SSelectableArray& challengeContainer, const bool bLog = true, const bool bWatch = false) const;
	void DumpSelectedChallengeData(const SSelectableArray& challengeContainer, const bool bLog = true, const bool bWatch = false) const;
#endif //#ifndef _RELEASE

	typedef std::vector<CChallenge>  TStoredChallengeContainer; 

	// NOTE: Wanted to use CryFixedArrayReally, but cant make generic algorithms that take a CFA ref,  as requires size as 
	// a specified template param in the func argument.. so wouldnt work for all.  
	// we *COULD* always have ONE single array of challenges e.g. 7 challenges - first 3 are Change, second 3 social etc.. but
	// for NOW.. I've decided to promote clarity at least until things are up and running. 
	SSelectableArray m_chanceChallenges; 
	SSelectableArray m_socialChallenges; 
	SSelectableArray m_lobbyChallenges; 
	SSelectableArray m_squadChallenges;

	TStoredChallengeContainer m_storedChallenges; // Stores duplicated challenges so there is valid pointers to get previous challenge data. Required as we can't rely on the storing pointers to previous challenges incase they are reused again.

	bool m_bChallengeLifeDecrementedThisMatch;

	// External systems
	CChallengeManager* m_pChallengeManager; 
};



#endif //#ifndef __PLAYERCHALLENGECARD_H__
