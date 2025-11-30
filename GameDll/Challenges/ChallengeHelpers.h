/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios
-------------------------------------------------------------------------
History:
- 15:12:2011		Created by Jonathan Bunner
*************************************************************************/

#ifndef __CHALLENGEHELPERS_H__
#define __CHALLENGEHELPERS_H__

#include "Challenges/ChallengeEnums.h"

// Turn this on for sensible default cvar settings for debugging
#define CHALLENGE_DEBUG 0

struct SReward; 
class CChallenge;
struct SSelectableArray; 
struct IFlashVariableObject; 

// typedefs 
typedef std::vector<CChallenge*> TChallengeArray; 

namespace Challenge
{
	// Funcs
	Challenge::EStatType GetStatTypeFromPrefix(const char* prefix);

	void GetPrefixForStat(const char* stat, char* prefix, int len);

	Challenge::ERewardType GetRewardType(const char* rewardName);

	const char* GetNameFromChallengeType(const Challenge::EType challengeType); //localized
	const char* GetChallengeTypeName(const Challenge::EType challengeType);			//not localized

	int GetXPReward( const CChallenge* pChallenge );

	int CalculateXPReward(const uint8 xpMultiplier, const SReward& reward); 

	bool IsFriendChallenge(const CChallenge& challenge);

	// UI related
	const char* GetChallengeDisplayName(const CChallenge* pChallenge, string &outString, bool bShowCategory = true);
	const char* GetChallengeDisplayDescription(const CChallenge* pChallenge, string &outString);
	void CreateFlashObjectFromChallenge( const CChallenge* pChallenge, IFlashVariableObject * pNewObject, bool bShowCategory = true );

	const char* GetProgressString( const CChallenge* pChallenge );

	void CreateFlashObjectFromDisabledChallenge( const CChallenge* pChallenge, IFlashVariableObject* pNewObject ); 
	void CreateFlashObjectFromNULLChallenge( const SSelectableArray* pSelectableArray, IFlashVariableObject * pNewObject, Challenge::EType challengeType=eCT_Lobby );

}//namespace Challenge

#endif //#ifndef __CHALLENGEHELPERS_H__
