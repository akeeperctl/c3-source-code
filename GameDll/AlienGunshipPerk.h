#ifndef __ALIENGUNSHIPPERK_H__
#define __ALIENGUNSHIPPERK_H__

#include "BasePerk.h"

class CAlienGunshipPerk : public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(CAlienGunshipPerk);

	CAlienGunshipPerk();
	virtual ~CAlienGunshipPerk();

	virtual void HandleEvent(EPlayerPlugInEvent perkEvent, void* data = NULL);

	virtual void Enter(CPlayerPluginEventDistributor* pEventDist);

	virtual void Update(const float dt);

protected:
	bool m_deactivatePerk;
};

#endif //__ALIENGUNSHIPPERK_H__