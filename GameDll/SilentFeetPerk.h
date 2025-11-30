#ifndef __SILENTFEETPERK_H__
#define __SILENTFEETPERK_H__

#include "BasePerk.h"

class CSilentFeetPerk:
	public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(CSilentFeetPerk);

	CSilentFeetPerk(const float * killRange, const float * cloakConsumptionScale, const float * cloakConsumptionScaleMaximum);
	virtual ~CSilentFeetPerk() {}

	virtual void HandleEvent(EPlayerPlugInEvent perkEvent, void* data);
	virtual const void* GetData(EPlayerPlugInData dataType);

protected:
	virtual void Enter(CPlayerPluginEventDistributor* pEventDist);

	bool m_muteFootsteps;
	bool m_muteJumping;

	const float * m_killRange;
	const float * m_cloakConsumptionScale;
	const float * m_cloakConsumptionScaleMaximum;
};

#endif
