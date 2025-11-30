#ifndef __SWARMER_PERK_H__
#define __SWARMER_PERK_H__

#include "BasePerk.h"

class CSwarmerPerk : public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(CSwarmerPerk);

	CSwarmerPerk();
	virtual ~CSwarmerPerk();

	virtual void Enter(CPlayerPluginEventDistributor* pEventDist);
	virtual void Update(const float dt);

	virtual void HandleEvent(EPlayerPlugInEvent perkEvent, void* data);
	virtual void NetSerialize(TSerialize ser, EEntityAspects aspect, uint8 profile, int flags);

	void ClOnComplete(const EntityId swarmerId);
protected:
	void SvOnComplete(const EntityId swarmerId);
	bool CanRequest() const;
	void SvActivate();
	void CommonOnComplete(const EntityId swarmerId);

private:
	bool m_requested;
	bool m_activated;
};

#endif	// __SWARMER_PERK_H__