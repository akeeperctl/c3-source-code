/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios
-------------------------------------------------------------------------
History:
- 09:12:2011		Created by Jonathan Bunner
*************************************************************************/

#include "StdAfx.h"
#include "ChallengeRewards.h"
#include "Utility/CryWatch.h"

#define CONDITIONAL_LOGWATCH(log, watch, ...) \
{ \
	if (log) { CryLogAlways(__VA_ARGS__); } \
	if (watch) { CryWatch(__VA_ARGS__); } \
}

//---------------------------------------
bool SRewards::IsValid() const
{
	const int rewardsCount = m_rewards.size();
	for(int i = 0; i < rewardsCount; i++)
	{
		if(!m_rewards[i].IsValid())
		{
			return false;
		}
	}

	return rewardsCount > 0;
}

#ifndef _RELEASE
void SRewards::DumpInfo(const bool bLog /*= true*/, const bool bWatch /*= false*/) const
{
	const int rewardsCount = m_rewards.size();
	for(int i = 0; i < rewardsCount; i++)
	{
		m_rewards[i].DumpInfo(bLog, bWatch); 
	}
}
#endif //#ifndef _RELEASE

#ifndef _RELEASE
void SReward::DumpInfo(const bool bLog /*= true*/, const bool bWatch /*= false*/) const
{
	CONDITIONAL_LOGWATCH(bLog, bWatch,"[RewardType] : <%s>", m_type != Challenge::eRT_Invalid ? Challenge::s_challengeRewardTypeNames[m_type] : "Invalid");
	CONDITIONAL_LOGWATCH(bLog, bWatch,"[RewardParam] : <%d>", (m_pParam ? *m_pParam : 0));
	CONDITIONAL_LOGWATCH(bLog, bWatch,"[OptionalParam] : <%d>", m_optionalParam);
}
#endif //#ifndef _RELEASE

#undef CONDITIONAL_LOGWATCH