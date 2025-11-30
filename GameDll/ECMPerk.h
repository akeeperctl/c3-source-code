#ifndef __ECMPERK_H__
#define __ECMPERK_H__

#include "BasePerk.h"

class CECMPerk:
	public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(CECMPerk);

	CECMPerk();
	virtual ~CECMPerk();

	virtual const void* GetData(EPlayerPlugInData dataType);

	virtual void InformActiveHasChanged();

protected:
	float m_returnInterferenceAmount;
	const float* m_interferenceRange;
	const float* m_interferenceBlendDistance;
	bool	m_ignoreRadarJammed;
};

#endif
