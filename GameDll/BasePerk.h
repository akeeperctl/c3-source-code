#ifndef __IPERK_H__
#define __IPERK_H__

#include "PlayerPlugin.h"
#include "PerkManager.h"

class CBasePerk : public CPlayerPlugin
{
public:
	SET_PLAYER_PLUGIN_NAME(CBasePerk);

	CBasePerk();

	void SetPerkID(EPerks perkId);

	enum EPerkTier
	{
		eTierInvalid = 0,
		eTierOne,
		eTierTwo,
		eTierThree,
		eTierMax,
		eTierSPDefault = eTierThree,
		eTierSPMaximum = eTierMax
	};

	void SetTier(EPerkTier tier);
	void SetForcedTiers(uint8 forcedTiers);
	ILINE EPerkTier GetTier() const { return m_tier; }
	bool IsTier(EPerkTier tier) const;

	void UpdateTier();

	//This is used to determine if the perk is actively doing anything. The score rewards system uses
	//	it to determine if it should deactivate a perk or not, to avoid stopping the progress of currently
	//	running perks; see ...TeamPerkWithTimeout.cpp
	virtual bool IsRunning() const { return false; }

protected:
	float			m_timeTillAnnounceAvailable;
	EPerks    m_perkId;
	EPerkTier	m_tier;
	uint8			m_forcedTiers; //Allows specific tiers to be enabled/disabled (E.g. Only 1 and 3 without 2).
	bool			m_announceAvailablePending;

	virtual void Enter(CPlayerPluginEventDistributor* pEventDist);
	void QueueUpAvailableAnnouncement();
	void CancelQueuedAvailableAnnouncement();
	bool UpdateQueuedAvailableAnnouncement(float dt);

#if PLAYER_PLUGIN_DEBUGGING
	const char * DbgGetPerkName() const;
	virtual string DbgGetClassDetails() const { return string().Format("%s:%s", DbgGetPluginName(), DbgGetPerkName()); }
	virtual void Leave();
#endif
};

#endif // __IPERK_H__
