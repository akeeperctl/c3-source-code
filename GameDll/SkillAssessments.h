/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios
-------------------------------------------------------------------------
History:
- 06:05:2010		Created by Ben Parbury
*************************************************************************/

#ifndef __SKILLASSESSMENTS_H__
#define __SKILLASSESSMENTS_H__

#include "PersistantStats.h"
#include <CryFixedArray.h>
#include "GameMechanismManager/GameMechanismBase.h"
#include "Network/Lobby/GameLobbyManager.h"
#include "HUD/HUDUtils.h"

class CMenuMPOSAssessmentsCategories;
class CMenuMPOSAssessmentsDetails;
class CMenuAssessmentSubScreen;


class CSkillAssessments : public CGameMechanismBase, public IPlayerProfileListener, IRankedGameListener
{
	friend class CMenuMPOSAssessmentsCategories;
	friend class CMenuMPOSAssessmentsDetails;
	friend class CMenuAssessmentSubScreen;
	friend class CMenuMPOperativeStats;

public:
	typedef CryFixedStringT<128> TFixedString128;
	typedef CryFixedStringT<32> TFixedString32;
	typedef CryFixedStringT<16> TFixedString16;

	enum ERewardType
	{
		eRT_Invalid = -1,
		eRT_XP,               // you get this much XP as a reward
		eRT_Achievement,      // you unlock this achievement
		eRT_PerkUnlock,       // you get this perk tier
		eRT_Dogtag,           // you get this dogtag-medal
		eRT_Null,					    // null reward, used to mark assessments as complete
		eRT_HUDMessage,				// simple hud message about progress on the assessment/group/set
		eRT_AttachmentToken,	// unlock an attachment token for a specific weapon (Adding another reward type instead of adding another param to every skill assessment)
		eRT_Unlock,						// unlock a specific unlock, specified by XML sub-node
		eRT_Max
	};

	struct SReward
	{
		SReward()
		{
			m_param = 0;
			m_type = eRT_Invalid;
		}

		bool IsValid() const { return m_type != eRT_Invalid; }
		void SetPerkAndTierReward(EPerks perk, int tier);
		void GetPerkAndTierReward(EPerks &perk, int &tier) const;

		union
		{
			int m_param;
			struct
			{
				int16 m_perkId;
				int16 m_tier;
			} SPerkUnlock;
			struct
			{
				int16 m_dtId;
				int16 m_dtStyle;
			} SDogtagUnlock;
		};

		ERewardType m_type;
	};

	struct SRewards
	{
		bool IsValid() const;
		typedef std::vector<SReward> TRewardsArray;
		TRewardsArray m_rewards;
	};

	struct SAssessment
	{
		SAssessment();

		TFixedString32 m_name;
		int m_target;
		SRewards m_reward;
		bool m_completed;
	};

	enum EStatType
	{
		eST_Invalid = -1,
		eST_Int,
		eST_Float,
		eST_StreakInt,
		eST_StreakFloat,
		eST_Map,
		eST_DerivedInt,
		eST_DerivedFloat,
		eST_DerivedIntMap,
		eST_DerivedFloatMap,
		eST_Max
	};

	struct SGroup
	{
		SGroup();
		void UpdateAssessments(bool reward, bool sendToFeed);
		bool IsComplete(const SAssessment* pAssessment) const;
		bool IsComplete() const;	//completed all assessments
		int GetCurrentStat() const;		//Is the current value of the stat (regardless of starting value of the assessment)
		int GetProgress() const;			//Is the current value of the progress towards the target
		int GetStreakProgress() const;	//Is the current value of progress towards streak target
		int GetNonStreakProgress() const;	//Is the current value of progress towards streak target
		int GetLastCompletedAssessment() const;
		const int GetAssessmentCount() const { return m_assessments.size(); }
		const SAssessment* GetAssessment( const int idx ) const { return &m_assessments[idx]; }
		SAssessment* FindAssessment(const char* name);
    void Reincarnate();
		bool IsStreakStat() const { return (m_statType == eST_StreakInt || m_statType == eST_StreakFloat); }
		void UnlockStreak();

		uint32 GetUniqueId() const { return m_uniqueID; }
		uint32 GetSequentialId() const { return m_sequentialID; }

		typedef std::vector<SAssessment> TAssessmentArray;
		TAssessmentArray m_assessments;

		TFixedString32 m_name;
		TFixedString32 m_toCompleteMsg;
		TFixedString32 m_param;
		EStatType m_statType;
		uint32 m_uniqueID;
		uint32 m_sequentialID;
		int m_setIndex;

		union
		{
			int m_stat;
			EIntPersistantStats m_iStat;
			EFloatPersistantStats m_fStat;
			EStreakIntPersistantStats m_siStat;
			EStreakFloatPersistantStats m_sfStat;
			EMapPersistantStats m_miStat;
			EDerivedIntPersistantStats m_diStat;
			EDerivedFloatPersistantStats m_dfStat;
			EDerivedIntMapPersistantStats m_dimStat;
			EDerivedFloatMapPersistantStats m_dfmStat;
		};
		union
		{
			int m_startingValue;	//used if !IsStreakStat()
			int m_maxStreakValue;	//used if IsStreakStat()
		};
		bool m_useStartingValue;
#ifndef _RELEASE
		string m_debugStatName;
#endif
	};

	struct SSet
	{
		SSet();
		void UpdateSet(bool reward);
		void Reward();
		bool IsComplete() const;	//completed all Groups complete

		SGroup* FindGroup(const char* name);
		int FindGroupIdx(const char* name) const;
		const uint32 GetGroupCount() const { return m_groups.size(); }
		const SGroup* GetGroup( const uint32 idx ) const { return &m_groups[idx]; }

    void Reincarnate();

		typedef std::vector<SGroup> TGroupArray;
		TGroupArray m_groups;

		SRewards m_reward;
		TFixedString32 m_name;
		TFixedString32 m_description;
		TFixedString32 m_title;
		TFixedString32 m_uiGroupName;
		TFixedString32 m_unlockWith;
		EUnlockType m_unlockWithType;
		bool m_lockable;
		bool m_locked;
		bool m_newDisplay;
		bool m_completed;
		bool m_uiVisible;
		bool m_reincarnation;
	};

	enum EEarnedAssessSource
	{
		eEAS_Assessment,
		eEAS_Set,
		eEAS_UIGroup,
	};

	struct SEarnedAssessmentMatch
	{
		TFixedString128 m_desc;
		TFixedString32 m_name;
		TFixedString32 m_level;
		TFixedString32 m_icon;
		EEarnedAssessSource	m_source;
		int m_earnedXP;
		SRewards* m_pRewards;

		SEarnedAssessmentMatch();
		SEarnedAssessmentMatch( const TFixedString32 &name, const TFixedString32 &level, const TFixedString32 &icon, const TFixedString32 &desc, const TFixedString32& descParam, EEarnedAssessSource source, SRewards* pRewards )
			: m_name( name )
			, m_level( level )
			, m_icon( icon )
			, m_source( source )
			, m_pRewards( pRewards )
			, m_earnedXP( 0 )
		{
			if( name.compare( level ) == 0 )
			{
				m_level = "";
				m_earnedXP = 0;
			}
			m_desc = CHUDUtils::LocalizeString(desc.c_str(), descParam.c_str());
		}
	};

	enum ERewardInfoType
	{
		eAUT_Invalid = 0,
		eAUT_Set = 0,
		eAUT_UIGroup,
		eAUT_Assessment,
	};

	struct SRewardInfo
	{
		SRewardInfo()
		{
			m_type = eAUT_Invalid;
		}

		ERewardInfoType m_type;
		union
		{
			int m_setIndex;
			int m_uiGroupIndex;
			struct
			{
				int m_setIndex;
				int m_groupIndex;
				int m_assessmentIndex;
			} m_assessmentInfo;
		};
	};

	typedef std::vector<SEarnedAssessmentMatch, stl::STLGlobalAllocator<SEarnedAssessmentMatch> > TEarnedAssessmentMatchVector;

	CSkillAssessments();
	virtual ~CSkillAssessments();

	void Init();

	//IPlayerProfileListener
	virtual void SaveToProfile(IPlayerProfile* pProfile, bool online, unsigned int reason);
	virtual void LoadFromProfile(IPlayerProfile* pProfile, bool online, unsigned int reason);

	//IRankedGameListener
	virtual void SetRankedGame(const bool privateGame);
	//~IRankedGameListener

	void ReadAssessmentStats( SCrysis3AssessmentStats* pStats );
	
	virtual void Update(float dt);

	void UpdateStartingValues();

	void Unlock(const char* name, bool isNew);
	void UnlockedWith(const char* name, const EUnlockType unlockType, bool isNew);

	bool HaveUnlocked( EUnlockType type, const char* name, SPPHaveUnlockedQuery & results );
	const SUnlock* GetRewardUnlock(const uint32 index) const;
	const SRewardInfo* GetRewardUnlockInfo(const uint32 index) const;
	
	const uint32 GetSetCount( void ) const { return m_sets.size(); }
	int FindSetIdx(const char* name) const;
	const SSet* GetSet( const uint32 idx ) const{ return &m_sets[idx]; };
	const SGroup* GetGroupByUniqueID( uint32 id ) const;

	void MarkSetNotNew( const uint32 idx ) { m_sets[idx].m_newDisplay = false; }

	void GetTotalAssessmentCounts(uint32 *outCompleted, uint32 *outTotal);
	void GetAssessmentCountsInSet(const CSkillAssessments::SSet* pAssessmentCategory, uint32 *outCompleted, uint32 *outTotal);

	//unlike GetTotalAssessmentCounts, this only counts each group as one entity
	void GetAssessmentGroupCounts(uint32 *outCompleted, uint32 *outTotal);

	void Reincarnate();

	void RemoveViewedUINewDisplays();
	void RemoveAllSetsNewDisplays();

	void UpdateAllAssessments();
	void GameOverUpdateAssessments();
#ifndef _RELEASE
	void CompleteAll();
	void CompleteRandom(float fraction);
#endif

	void DisableReward(XmlNodeRef node);

	int GetUnlockedTokenCount(EUnlockType type, const char* paramName);

	void ClearEarnedAssessmentsMatch();
	const TEarnedAssessmentMatchVector &GetEarnedAssessmentMatchVector() const;

	bool Ready() { return m_bReady; }

	const SSet* FindSet(const char* name) const;

	const SUnlock * GetUnlockByIndex (int indx) const {return &m_unlocks[indx];}

	SSkillAssessmentReport* GetSkillAssessmentsReport() { return m_pAssessmentReport; }

	void ClearSkillAssessmentReports();

protected:

	//Loading
	void InitSet(XmlNodeRef node);
	void InitGroup(SSet* pSet, XmlNodeRef node, const int setIndex);
	void InitAssessment(SGroup* pGroup, XmlNodeRef node, const int setIndex, const int groupIndex);
	void InitUIGroupRewards(XmlNodeRef node);
	void InitSequentialIdsEnd();

	//Loading stats
	void InitGroupStat(SGroup* pSet, XmlNodeRef node);
	void GetStatInfo(SGroup* pSet, const char* stat);
	EStatType GetStatTypeFromPrefix(const char* prefix);
	void GetPrefixForStat(const char* stat, char* prefix, int len);
	void GetStatFromType(SGroup* pSet, const char* stat);
#if !defined(_RELEASE)
	void SanityCheckGroup(SGroup* pGroup);
#endif

	//Rewards
	void InitRewards(SRewards* pReward, XmlNodeRef node, const SRewardInfo* pRewardInfo);
	void InitReward(SReward* pReward, XmlNodeRef node, const SRewardInfo* pRewardInfo);
	ERewardType GetRewardType(const char* rewardName);
	void Rewards(SRewards* pReward, bool reward, const void* param = NULL, const void* param2 = NULL, const char* description=NULL, const char* descriptionParam=NULL);
	void Reward(SReward* pReward, bool reward, const void* param = NULL, const void* param2 = NULL, const char* description=NULL, const char* descriptionParam=NULL);
	void UpdatePerkAssessment(SReward *pReward);

	int GetUnlockedTokenCountFromRewards(const SRewards::TRewardsArray& rewards, EUnlockType type, const char* paramName);

	SSet* FindSet(const char* name);
	void UnlockInternal(SSet* pSet, bool isNew);
	void ReincarnateNonLockableSet( SSet* pSet );

	void NotifyFeedSkillAssessmentCompleted( const SAssessment& assessment, const CSkillAssessments::SGroup* pGroup, uint8 level );

	void AddAssessmentReport( SGroup* pGroup );

#if !defined(_RELEASE)
	void UpdateDebug();
	static void CmdGiveAchievement(IConsoleCmdArgs* pCmdArgs);
	static void CmdUnlock(IConsoleCmdArgs* pCmdArgs);
#endif

	typedef std::vector<SSet> TSetArray;
	TSetArray m_sets;

	struct SUIGroupRewards
	{
		SUIGroupRewards();

		void Update(TSetArray& sets);
		void BuildSearchList(TSetArray& sets);

		typedef std::vector<int> TSetIndicies;
		TSetIndicies m_setIndicies;
		TFixedString32 m_uiGroupName;
		SRewards m_reward;
		bool m_completed;
		
	};

	typedef std::vector<SUIGroupRewards> TUIGroupRewardsArray;
	TUIGroupRewardsArray m_uiGroupRewards;

	struct SAssessmentIter
	{
		SAssessmentIter();
		void Init(const TSetArray& sets, const TUIGroupRewardsArray &uiGroupRewards);
		void Update(TSetArray& sets, TUIGroupRewardsArray &uiGroupRewards);

		int m_setIndex;
		int m_groupIndex;

		int m_iterChecksPerFrame;
	};

	SAssessmentIter m_assessmentIter;
	bool m_allowIter;
	bool m_bReady;

	TEarnedAssessmentMatchVector m_earnedAssessmentMatchVector;
	int m_earnedXP;
	int m_nextGroupID;

	typedef std::vector<SRewardInfo> TSkillAssessmentUnlockElements;

	TUnlockElements	m_unlocks;	//a vector of any direct unlocks the skill assessments have 
	TSkillAssessmentUnlockElements m_unlocksInfo;	// a vector of unlock info for unlocks in m_unlocks

	SSkillAssessmentReport*	m_pAssessmentReport;
};

#endif
