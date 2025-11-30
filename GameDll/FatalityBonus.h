#ifndef __FATALITYBONUS_H__
#define __FATALITYBONUS_H__

#include "BasePerk.h"
#include "GameRulesModules/IGameRulesKillListener.h"

class CFatalityBonus:
	public CBasePerk, public IGameRulesKillListener
{
public:
	SET_PLAYER_PLUGIN_NAME(CFatalityBonus);

	CFatalityBonus();
	virtual ~CFatalityBonus() {}

	virtual void HandleEvent(EPlayerPlugInEvent perkEvent, void* data);

	virtual void Enter(CPlayerPluginEventDistributor* pEventDist);
	virtual void Leave();

	virtual void Update(const float dt);

	//IGameRulesKillListener
	virtual void OnEntityKilledEarly(const HitInfo& hitInfo) {};
	virtual void OnEntityKilled(const HitInfo& hitInfo);
	//~IGameRulesKillListener

	bool HasBonus() { return !m_rewardedPerks.empty(); }

protected:
	typedef std::vector<EPerks> TRewardedPerkVector;

	void BonusFeedback();
	void RemoveRewardedPerks();
	void RewardPerks();
	void RewardPerk(EPerks perkId);

	TRewardedPerkVector m_rewardedPerks;
	float m_timeToRemove;
	bool m_shouldRewardPerks;
	bool m_bCanRewardPerks;
	int m_killStreak;
	int m_deathStreak;
};

#endif
