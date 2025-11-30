#ifndef __MISSILECOUNTERMEASURESPERK_H__
#define __MISSILECOUNTERMEASURESPERK_H__

#include "BasePerk.h"

class CMissileCountermeasuresPerk:
	public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(CMissileCountermeasuresPerk);

	CMissileCountermeasuresPerk();
	virtual ~CMissileCountermeasuresPerk() {}

	virtual void HandleEvent(EPlayerPlugInEvent perkEvent, void* data);
	virtual void Update(const float dt);
	virtual void NetSerialize(TSerialize ser, EEntityAspects aspect, uint8 profile, int flags);

protected:
	virtual void Enter(CPlayerPluginEventDistributor* pEventDist);
	void ActivateCountermeasures();
	float m_timer;
	uint8 m_numTimesFired;
	bool m_everRead;

private:
	void InformActiveHasChanged();
};

#endif
