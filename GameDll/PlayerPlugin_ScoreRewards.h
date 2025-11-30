/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2004.
-------------------------------------------------------------------------
Description:
Rewards the player for scoring certain numbers of points without dying
**************************************************************************/

#ifndef __PLAYERPLUGIN_SCOREREWARDS_H__
#define __PLAYERPLUGIN_SCOREREWARDS_H__

#include "PlayerPlugin.h"
#include "PerkManager.h"
#include "FrontEnd/ILoadingMessageProvider.h"

//--------------------------------------------------------------------------------------------
// CScoreRewardTable: singleton class containing list of scores and rewards
//--------------------------------------------------------------------------------------------

struct SScoreRewardTableEntry
{
	int m_dogtagsNeeded;
	EPerks m_givePerk;
  bool rewarded;
  bool used;
};

class CScoreRewardTable : public ILoadingMessageProvider
{
	public:
		CScoreRewardTable();
		virtual ~CScoreRewardTable();
		void Init();
		void CheckPassedThreshold(CPlayer * player, const int totalDogtagsCollected);
    void UpdateActivatedPerkStack(CPlayer * player, const EPerks perkId, const int dogtagCount);
    void ActivatePreviousPerk(CPlayer * player);
    void ResetUsedPerks();
		const bool ShouldPrecache(const char* teamPerkName) const;

    const bool DbgActivateSupportBonus(CPlayer * player, EPerks perkId);

		static ILINE CScoreRewardTable * GetInstance()
		{
			ASSERT_IS_NOT_NULL (s_instance);
			return s_instance;
		}
		
#ifdef SERVER_CHECKS
		void GetDogtagsForScoreReward(EPerks perk, int &dogtags) const;
#endif
		static const int GetScoreRewardTable(const char* pLevelName, SScoreRewardTableEntry *pEntries, const int maxCount, bool* pGunshipAvailable = NULL);
		static const int k_maxEntries = 4;

	private:
		const int DogtagsNeeded(CPlayer* pPlayer, const int rewardIndex) const;
		static CScoreRewardTable * s_instance;
		
		CLoadingMessageProviderListNode m_messageProviderListNode;
		SScoreRewardTableEntry m_entries[k_maxEntries];
    int m_previousPerkActivate;
		bool m_bGunshipAvailable;	//whether the current level has any gunship-call devices in

		int GetNumMessagesProvided() const;
		string GetMessageNum(int n) const;
};

//--------------------------------------------------------------------------------------------
// CPlayerPlugin_ScoreReward: class keeping track of the current score of a single player
//--------------------------------------------------------------------------------------------

class CPlayerPlugin_ScoreRewards : public CPlayerPlugin
{
	public:
		SET_PLAYER_PLUGIN_NAME(CPlayerPlugin_ScoreRewards);

		CPlayerPlugin_ScoreRewards();

		const int GetNumDogTagsCollected() const
		{
			return m_currentDogtagsCollected;
		}
		
		void SetNumDogTagsCollected(int numCollected)
		{
			m_currentDogtagsCollected = numCollected;
		}

		const bool HaveActivatableTeamPerk() const;
    const bool DbgActivateSupportBonus(EPerks perkId) const;

	private:
		virtual void Enter(CPlayerPluginEventDistributor* pEventDist);
		virtual void Update(const float dt);
		virtual void HandleEvent(EPlayerPlugInEvent theEvent, void * data);

		// NB: It would use less memory, but be horribly unpleasant, to store these in the singleton
		// CScoreRewardTable class instead as they're only updated for the local player. But which is
		// more important, using less memory or not being horribly unpleasant? Let's keep 'em here,
		// if only for now. [TF]

		int m_currentDogtagsCollected;
    bool m_dogtagCountChanged;
    bool m_activatedPerkChanged;
};

#endif // __PLAYERPLUGIN_SCOREREWARDS_H__

