#ifndef __ENHANCEDVISOR_H__
#define __ENHANCEDVISOR_H__

#include "BasePerk.h"

class EnhancedVisorPerk:
	public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(EnhancedVisorPerk);

	EnhancedVisorPerk();
	virtual ~EnhancedVisorPerk() {}

	virtual void Update(const float dt);
	virtual void HandleEvent(EPlayerPlugInEvent perkEvent, void* data = NULL);

protected:
	virtual void Enter(CPlayerPluginEventDistributor* pEventDist);
	bool ShouldHighlight();

	float m_retagTime;
	EntityId m_taggedEntityId;
	uint16 m_flashbangProjectileClassId;
	bool m_seenTarget;
};

#endif
