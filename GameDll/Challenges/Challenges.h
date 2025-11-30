/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios
-------------------------------------------------------------------------
History:
- 09:12:2011		Created by Jonathan Bunner
*************************************************************************/

#ifndef __CHALLENGES_H__
#define __CHALLENGES_H__

////////////////
// CHALLENGES // 
////////////////

#include "ChallengeRewards.h"
#include "PersistantStats.h"
#include "ChallengeEnums.h"

struct SChallengeProgressionTier
{
	SChallengeProgressionTier()
	{
		minTimeRemainingToQualify = 0.0f;
		targetTierMultiplier = 0.0f; 
		m_prevTarget = 0; 
	}
	float minTimeRemainingToQualify;	// [0.0, 1.0] e.g. if 0.5, this tier is only selected if player completed prev challenge with at least 0.5 * time allowance remaining.
	float targetTierMultiplier;				// [0.0, N.0] e.g. 0.5 == target should be incremented by 50% of current. 
	uint8 m_prevTarget; 
};

class CChallenge // Could be specific chance challenge class / friend-lobby challenge classes
{
public:

	// Internal Decls
	typedef CryFixedStringT<32> TFixedString32;
	typedef uint32 TChallengeCRC; 

	// Public enum
	enum EStatus
	{
		ECS_None = -1,
		ECS_InProgress,
		ECS_Complete,
		ECS_Failed,
	};

	friend class CChallengeManager; 

	// Logic
	CChallenge();

	void  DecrementNumMatchesRemainingTillFailure();	
	
	void  UpdateProgress();										// Allows the challenge to poll stats etc + possibly be completed
	int   GetProgress(const bool bCapAtTarget = true) const;	// Is the current value of the progress towards the target (if false passed, gives live progress e.g. 10 headshots, regardless of target being say capped at 3)
	void  ResetProgress(const bool bResetTimer);				// Reset the progress of this challenge (soft reset) or reset progress + timer (hard reset)

	void ForceComplete(); 
	void ForceFail(); 

	// Completed Challenge Goal?
	ILINE bool  IsComplete()				  const	{return m_status == ECS_Complete;}
	ILINE bool  IsFailed()					  const {return m_status == ECS_Failed;}				
	ILINE bool  IsInProgress()				const {return m_status == ECS_InProgress;}
	ILINE EStatus GetStatus()					const {return m_status;}
	ILINE bool  HasMatchAllowanceRemaining()  const	{return m_numMatchesRemainingTillFailure > 0;}
	ILINE bool  HasFinishEventBeenProcessed() const {return m_bFinishEventProcessed;} // If true, this finished challenge(either completed OR failed) has been processed (i.e. xp + hud notification)
	ILINE bool  IsNew() const {return m_numMatchesRemainingTillFailure == m_initialMatchAllowance;}
	ILINE uint8 GetLocalProgressThisFrame() {return m_localProgressGainedThisFrame;}

	// Data Accessors (Read only access)
	ILINE uint8					GetTarget()			const {return m_target; } 
	ILINE uint8					GetBaseTarget()			const {return m_baseTarget; } 
	ILINE uint8					GetMatchAllowanceRemaining()  const {return m_numMatchesRemainingTillFailure;}
	ILINE Challenge::EType		GetType()			const {return m_challengeType;}
	ILINE const TFixedString32& GetName()			const {return m_name;}
	ILINE const TFixedString32& GetDescriptionMsg() const {return m_descriptionMsg;}
	ILINE const SRewards&		GetRewards()		const {return m_rewards;}
	ILINE const CryUserID&		GetSenderUID()		const {return m_senderUID;}
	ILINE const char*			GetIssuerName()		const {return m_issuedByPlayerName.empty() ? NULL: m_issuedByPlayerName.c_str();}
	ILINE uint8						GetXPMultiplier() const {return m_xpMultiplier;}
	ILINE uint8						GetNumCompletions() const {return m_numCompletions;}
	ILINE uint8 GetPerTargetUnitIncrement() {return m_perTargetUnitIncrement;}
	ILINE bool  Enabled() const {return m_bEnabled;}
	ILINE void  SetEnabled(const bool enabled){m_bEnabled = enabled;}

#ifndef _RELEASE
	void DumpInfo(const bool bLog = true, const bool bWatch = false) const; 
#endif // #ifndef _RELEASE

private:
	
	bool IsStreakStat() const { return (m_statType == Challenge::eST_StreakInt || m_statType == Challenge::eST_StreakFloat); }
	int  GetNonStreakProgress() const; 
	int  GetStreakProgress() const; 
	int  GetCurrentStat() const;		//Is the current value of the stat (regardless of starting value of the assessment)
	int	 GetCurrentStat(const SSessionStats& sessionStats) const; 
	ILINE float GetWorthiness(const int queryValue) const {return (float)queryValue/(float)m_worthyThreshold;}  // returns true if the query value meets or exceeds this challenges 'worthyness' threshold (used for selecting from competing challenges)
	// Data

	// Basic properties
#ifndef _RELEASE
	TFixedString32 m_subCategoryName; 
#endif 

	TFixedString32 m_name;
	TFixedString32 m_descriptionMsg;
	TFixedString32 m_unlockWith;		
	TFixedString32 m_param;									   // Optional parameter + Stat to be examined
	TChallengeCRC  m_uniqueCRC;								 // Challenges may be assigned a Unique identifier 
	CryFixedStringT<DISPLAY_NAME_LENGTH> m_issuedByPlayerName; // Storing name directly (for now) so deals with players who no longer exist (quit etc) // Note may have to refresh this.. TRC fail if user changes their name etc?
	CryUserID m_senderUID;									   // used by *some* challenges e.g. those assigned by server to record who send them. 

	// Target stat to be achieved, and rewards
	SRewards	   m_rewards;

	EUnlockType          m_unlockWithType;
	Challenge::EType     m_challengeType; 
	Challenge::EStatType m_statType;


	EStatus m_status; 

	union
	{
		int									m_stat;
		EIntPersistantStats					m_iStat;
		EFloatPersistantStats				m_fStat;
		EStreakIntPersistantStats			m_siStat;
		EStreakFloatPersistantStats			m_sfStat;
		EMapPersistantStats					m_miStat;
		EDerivedIntPersistantStats			m_diStat;
		EDerivedFloatPersistantStats		m_dfStat;
		EDerivedIntMapPersistantStats		m_dimStat;
		EDerivedFloatMapPersistantStats		m_dfmStat;
	};

	union
	{
		int m_startingValue;	//used if !IsStreakStat()
		int m_maxStreakValue;	//used if IsStreakStat()
	};

	SChallengeProgressionTier m_currentProgressionTier; 

	bool m_bFinishEventProcessed; 
	bool m_hasUnlockRequirements;					// A locked challenge has some restrictions that must be satisfied before it can be handed out
	bool m_bEnabled;

	uint8  m_numCompletions;						// keep track of bounces for friend challenges etc (> 1 means rechallenge!)
	uint8  m_target;
	uint8  m_baseTarget;
	uint8  m_initialMatchAllowance;
	uint8  m_numMatchesRemainingTillFailure; 
	uint8  m_worthyThreshold;
	uint8  m_subCategory; 
	uint8  m_xpMultiplier; // 1 by default, used by squad challenges to set to num squad members (uint) to scale xp accordingly
	uint8  m_remoteProgressTowardsTarget;  // Progress toward challenge completions now == current local player's stat (e.g. 3 headhots) + this value. (with squad challenges, squadmates progress is stored here) 
	uint8  m_prevFrameLocalProgress;
	uint8  m_localProgressGainedThisFrame;
	uint8  m_perTargetUnitIncrement;

#ifndef _RELEASE
	string m_debugStatName;
#endif

};


#endif //#ifndef __CHALLENGES_H__
