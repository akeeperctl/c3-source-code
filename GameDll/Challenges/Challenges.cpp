/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios
-------------------------------------------------------------------------
History:
- 09:12:2011		Created by Jonathan Bunner
*************************************************************************/

#include "StdAfx.h"
#include "Challenges.h"
#include "HUD/HUDUtils.h"
#include "Utility/CryWatch.h"
#include "Challenges/ChallengeHelpers.h"

#define CONDITIONAL_LOGWATCH(log, watch, ...) \
{ \
	if (log) { CryLogAlways(__VA_ARGS__); } \
	if (watch) { CryWatch(__VA_ARGS__); } \
}

using namespace Challenge; 

//---------------------------------------
CChallenge::CChallenge():
m_name("invalid")
,m_param("invalid")
,m_statType(eST_Invalid)
,m_stat(-1)
,m_startingValue( 0)
,m_challengeType(eCT_Invalid)
,m_numMatchesRemainingTillFailure(0) 
,m_status(ECS_InProgress)
,m_initialMatchAllowance(1)
,m_bFinishEventProcessed(false)
,m_worthyThreshold(0)
,m_target(0)
,m_hasUnlockRequirements(false)
,m_unlockWith("invalid")
,m_unlockWithType(eUT_Invalid)
,m_numCompletions(0)
,m_senderUID(CryUserInvalidID)
,m_uniqueCRC(0)
,m_subCategory(0)
,m_baseTarget(0)
,m_xpMultiplier(1)
,m_remoteProgressTowardsTarget(0)
,m_prevFrameLocalProgress(0)
,m_localProgressGainedThisFrame(0)
,m_perTargetUnitIncrement(0)
,m_bEnabled(true)
{
#ifndef _RELEASE
	m_debugStatName = "invalidDebug";
	m_subCategoryName = "Unknown";
#endif //#ifndef _RELEASE
}

//---------------------------------------
int CChallenge::GetCurrentStat() const
{
	CPersistantStats* pPersistantStats = CPersistantStats::GetInstance();
	CRY_ASSERT(pPersistantStats);
	if(m_stat != -1)	//stat index is valid
	{
		switch(m_statType)
		{
		case eST_Int:
			return pPersistantStats->GetStat(m_iStat);
		case eST_Float:
			return (int) pPersistantStats->GetStat(m_fStat);
		case eST_StreakInt:
			return pPersistantStats->GetStatThisSession(m_siStat);	//Streaks use current session (as they have to start at zero)
		case eST_StreakFloat:
			return (int) pPersistantStats->GetStatThisSession(m_sfStat);	//Streaks use current session (as they have to start at zero)
		case eST_Map:
			return pPersistantStats->GetStat(m_param.c_str(), m_miStat);
		case eST_DerivedInt:
			return pPersistantStats->GetDerivedStat(m_diStat);
		case eST_DerivedFloat:
			return (int) pPersistantStats->GetDerivedStat(m_dfStat);
		case eST_DerivedIntMap:
			return pPersistantStats->GetDerivedStat(m_param.c_str(), m_dimStat);
		case eST_DerivedFloatMap:
			return (int) pPersistantStats->GetDerivedStat(m_param.c_str(), m_dfmStat);

		default:
			CRY_ASSERT_MESSAGE(false, "Unable to get current stat from Type");
			break;
		}
	}

	return 0;
}

//---------------------------------------
int CChallenge::GetCurrentStat(const SSessionStats& sessionStats) const
{
	if(m_stat != -1)	//stat index is valid
	{
		switch(m_statType)
		{
		case eST_Int:
			return sessionStats.GetStat(m_iStat);
		case eST_Float:
			return (int) sessionStats.GetStat(m_fStat);
		case eST_StreakInt:
			return sessionStats.GetMaxThisSessionStat(m_siStat);	//Streaks use current session (as they have to start at zero)
		case eST_StreakFloat:
			return (int) sessionStats.GetMaxThisSessionStat(m_sfStat);	//Streaks use current session (as they have to start at zero)
		case eST_Map:
			return sessionStats.GetStat(m_param.c_str(), m_miStat);
		case eST_DerivedInt:
			return sessionStats.GetDerivedStat(m_diStat);
		case eST_DerivedFloat:
			return (int) sessionStats.GetDerivedStat(m_dfStat);
		case eST_DerivedIntMap:
			return sessionStats.GetDerivedStat(m_param.c_str(), m_dimStat);
		case eST_DerivedFloatMap:
			return (int) sessionStats.GetDerivedStat(m_param.c_str(), m_dfmStat);

		default:
			CRY_ASSERT_MESSAGE(false, "Unable to get current stat from Type");
			break;
		}
	}

	return 0;
}


//---------------------------------------
int CChallenge::GetProgress(bool bCapAtTarget) const
{
	int progress = 0; 
	if(Enabled())
	{
		// Factor remote progress into account (e.g. that made by squadmates)
		CRY_ASSERT(m_remoteProgressTowardsTarget == 0 || m_challengeType == eCT_Squad); 

		if(bCapAtTarget)
		{
			progress = (!IsStreakStat() ? GetNonStreakProgress() : GetStreakProgress());
		}
		else
		{
			progress = (!IsStreakStat() ? GetCurrentStat() - m_startingValue : GetStreakProgress());
		}
	}
	return progress; 
}

//---------------------------------------
int CChallenge::GetNonStreakProgress() const
{
	CRY_ASSERT(!IsStreakStat());

	return min((GetCurrentStat() + m_remoteProgressTowardsTarget) - m_startingValue, static_cast<int>(m_target));
}

//---------------------------------------
int CChallenge::GetStreakProgress() const
{
	CRY_ASSERT(IsStreakStat());
	return m_maxStreakValue + m_remoteProgressTowardsTarget;	// updated in ::Update()
}

//---------------------------------------

// NOTE: If we come to do friend/social challenges + find they are suitably different, we could aways 
// implement something vaguely policy-based e.g. passing in an update object etc in CChallenge constructor (not
// necessarily templated but always an option etc) 
// If not much different then we could always just branch within existing logic. would be a nicer option
// to compose a challenge from simple sub-objects rather than lots of messy inheritance though.  
void CChallenge::UpdateProgress()
{
	if(!IsComplete() && Enabled())
	{
		const int currentStat = GetCurrentStat();
		if(!IsStreakStat())	
		{
			// Quick check to prevent negatives ever getting introduced
			if(currentStat < m_startingValue)
			{
				CryLog("Updating starting value for %s from %d to %d", m_name.c_str(), m_startingValue, currentStat);
				m_startingValue = currentStat;
			}
		}
		else
		{
			// Only set streak stat when current better than old
			if(currentStat > m_maxStreakValue)
			{
				m_maxStreakValue = currentStat;
			}
		}

		if(GetProgress() >= m_target)
		{
			m_status = ECS_Complete;
		}

		// Detect when we have locally gained progress
		int currentFrameLocalProgress = GetProgress() - m_remoteProgressTowardsTarget; 

		// Store any xp gain so that it can be reported
		m_localProgressGainedThisFrame = currentFrameLocalProgress - m_prevFrameLocalProgress;
		CRY_ASSERT(m_localProgressGainedThisFrame >= 0);

		// Store for next frame comparisons
		m_prevFrameLocalProgress = currentFrameLocalProgress; 
	}
}


void CChallenge::DecrementNumMatchesRemainingTillFailure()
{
	// Decrement time if this challenge is timed (starting time allowance of <= 0.0f indicates no time so not a timed challenge -e.g. lobby)
	if(m_status == ECS_InProgress && m_numMatchesRemainingTillFailure > 0)
	{
		--m_numMatchesRemainingTillFailure;
		if(m_numMatchesRemainingTillFailure <= 0)
		{
			m_status = ECS_Failed; 
		}
	}
}


void CChallenge::ResetProgress(const bool bResetTimer)
{
	if(bResetTimer)
	{
		// Reset time
		m_numMatchesRemainingTillFailure = m_initialMatchAllowance; 
		m_status	    = ECS_InProgress; 
	}

	// Reset value/target
	m_maxStreakValue = 0; 
	m_startingValue  = GetCurrentStat(); 
	m_bFinishEventProcessed = false; 
	m_remoteProgressTowardsTarget = 0; 
	m_prevFrameLocalProgress = 0;
	m_localProgressGainedThisFrame = 0; 
}

#ifndef _RELEASE
void CChallenge::DumpInfo(const bool bLog /*= true*/, const bool bWatch /*= false*/) const
{
	// multiple crylog calls for now for clarity (could build one large uberstring if becomes problem)
	CONDITIONAL_LOGWATCH(bLog, bWatch,"[Name] : <%s>", CHUDUtils::LocalizeString(m_name) ? CHUDUtils::LocalizeString(m_name) : "INVALID" )
	
	CryFixedStringT<32> targetStr;
	targetStr.Format("%d", m_target);
	CONDITIONAL_LOGWATCH(bLog, bWatch,"[Description] : <%s>", CHUDUtils::LocalizeString(m_descriptionMsg,targetStr) ?  CHUDUtils::LocalizeString(m_descriptionMsg, targetStr) :"INVALID");
	CONDITIONAL_LOGWATCH(bLog, bWatch,"[SubCategory] : <%u - %s>", m_subCategory, m_subCategoryName.c_str());
	CONDITIONAL_LOGWATCH(bLog, bWatch,"[Type] : <%s>", m_challengeType != Challenge::eCT_Invalid ? Challenge::s_challengeTypeNames[m_challengeType] : "INVALID");
	CONDITIONAL_LOGWATCH(bLog, bWatch,"[Param] : <%s>", !m_param.empty() ? m_param.c_str(): "NONE");
	CONDITIONAL_LOGWATCH(bLog, bWatch,"[StatName] : <%s>, [CurrentStat] : <%d>", m_debugStatName.c_str(), GetCurrentStat());
	CONDITIONAL_LOGWATCH(bLog, bWatch,"[StatType] : <%s>", m_statType != Challenge::eST_Invalid ? Challenge::s_challengeStatTypeNames[m_statType] : "INVALID"); 
	CONDITIONAL_LOGWATCH(bLog, bWatch,"[Status] : <%s>", m_status == ECS_Complete ? "COMPLETE": m_status == ECS_Failed ? "Failed" : m_status == ECS_InProgress ? "IN PROGRESS" : "FAILED"); 
	CONDITIONAL_LOGWATCH(bLog, bWatch,"[Progress/Target] : <%d/%d>", GetProgress(), m_target); 
	CONDITIONAL_LOGWATCH(bLog, bWatch,"[Progress Breakdown] : <Local Progress %d, RemoteProgress %u>", GetCurrentStat() - m_startingValue, m_remoteProgressTowardsTarget);
	CONDITIONAL_LOGWATCH(bLog, bWatch,"[numCompletions] : <%d>", m_numCompletions);
	CONDITIONAL_LOGWATCH(bLog, bWatch,"[XP MULTIPLIER] : <%u>", m_xpMultiplier); 

	if(!m_unlockWith.empty())
	{
		CONDITIONAL_LOGWATCH(bLog, bWatch,"[Locked: %s] <U_With: %s> <U_WithType: %d>", m_hasUnlockRequirements ? "TRUE":"FALSE", m_unlockWith.c_str(), m_unlockWithType); 
	}
	else
	{
		CONDITIONAL_LOGWATCH(bLog, bWatch,"[Locked: FALSE]"); 
	}

	CONDITIONAL_LOGWATCH(bLog, bWatch,"[Matches Remaining] : <%d/%d>", m_numMatchesRemainingTillFailure, m_initialMatchAllowance); 

	m_rewards.DumpInfo(bLog, bWatch); 

	if(!IsFriendChallenge(*this))
	{
		CONDITIONAL_LOGWATCH(bLog, bWatch,"[Is.F.Challenge] : <FALSE>");
	}
	else
	{
		CONDITIONAL_LOGWATCH(bLog, bWatch,"[Is.F.Challenge] : <TRUE>, <Sender: %s %s> <numcompletions: %d>", m_senderUID.get()->GetGUIDAsString().c_str(), m_issuedByPlayerName.c_str(), m_numCompletions);
	}

	if(m_challengeType != eCT_Chance && m_challengeType != eCT_Squad)
	{
		CONDITIONAL_LOGWATCH(bLog, bWatch,"[Worthy threshold] : <%d>",m_worthyThreshold); 
	}
}
#endif // #ifndef _RELEASE


void CChallenge::ForceComplete()
{
	m_status = ECS_Complete; 
}

void CChallenge::ForceFail()
{
	m_status = ECS_Failed; 
}

#undef CONDITIONAL_LOGWATCH
