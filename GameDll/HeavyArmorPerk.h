#ifndef __HEAVYARMORPERK_H__
#define __HEAVYARMORPERK_H__

#include "BasePerk.h"

class CHeavyArmorPerk:
	public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(CHeavyArmorPerk);

	CHeavyArmorPerk(float burnArbsoption, float burnArbsoptionMaximum);
	virtual ~CHeavyArmorPerk();

	virtual void HandleEvent(EPlayerPlugInEvent perkEvent, void* data);

private:
	float m_burnAbsorption;
	float m_burnAbsorptionMaximum;
};

#endif
