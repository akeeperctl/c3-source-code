/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios
-------------------------------------------------------------------------
History:
- 09:12:2011		Created by Jonathan Bunner
*************************************************************************/

#ifndef __CHALLENGEREWARDS_H__
#define __CHALLENGEREWARDS_H__

#include "ChallengeEnums.h"

/////////////
// REWARDS // 
/////////////

// For now we only want to hand out XP as rewards.. 
// (but lets make it easy to change in future)
struct SReward
{
	SReward()
	{
		m_pParam = NULL;
		m_type   = Challenge::eRT_Invalid;
		m_optionalParam = 0; 
		m_optionalParam2 = 0; 
	}

	SReward(Challenge::ERewardType type, uint16* pParam, int optionalParam = 0, int optionalParam2 = 0)
	{
		m_pParam = pParam;
		m_type  = type;
		m_optionalParam = optionalParam; 
		m_optionalParam2 = optionalParam2;
	}

	bool IsValid() const { return m_type != Challenge::eRT_Invalid; }

	uint16*				 m_pParam;											// e.g. 150 base XP (read from xml/blaze, never changed following that init) - points to entry in xpConfig
	int						 m_optionalParam;									// e.g. 100 random xp (written to each time challenge reset)
	int						 m_optionalParam2;								// e.g. 100 random xp (written to each time challenge reset)
	Challenge::ERewardType m_type;									// e.g. ERT_XP - pretty redundant since we only have xp.. will refactor and remove. 

#ifndef _RELEASE
	void DumpInfo(const bool bLog = true, const bool bWatch = false) const; 
#endif //#ifndef _RELEASE

};

// We can technically support handing out multiple rewards for completing a single challenge
struct SRewards
{

	bool IsValid() const;
	typedef std::vector<SReward> TRewardsArray;
	TRewardsArray m_rewards;

#ifndef _RELEASE
	void DumpInfo(const bool bLog = true, const bool bWatch = false) const; 
#endif //#ifndef _RELEASE
};

#endif //#ifndef __CHALLENGEREWARDS_H__
