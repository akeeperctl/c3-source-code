#ifndef __SENSOR_PACKAGE_H__
#define __SENSOR_PACKAGE_H__

#include "BasePerk.h"

class CSensorPackagePerk:
	public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(CSensorPackagePerk);

	CSensorPackagePerk(	);
	virtual ~CSensorPackagePerk();

	virtual void HandleEvent(EPlayerPlugInEvent perkEvent, void* data);

protected:
	virtual void Enter(CPlayerPluginEventDistributor* pEventDist);
};

#endif //__SENSOR_PACKAGE_H__