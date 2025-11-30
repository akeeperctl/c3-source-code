#ifndef __BLINDSPOTPERK_H__
#define __BLINDSPOTPERK_H__

#include "BasePerk.h"

class CBlindSpotPerk : public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(CBlindSpotPerk);

	CBlindSpotPerk() {}
	virtual ~CBlindSpotPerk() {}

	virtual void HandleEvent(EPlayerPlugInEvent perkEvent, void* data);

protected:
	virtual void Enter(CPlayerPluginEventDistributor* pEventDist);
	virtual void Leave();

private:
	void UpdateActive(bool perkActive);
	void InformActiveHasChanged();
	void SetItemIgnoreHeat(EntityId itemId, bool ignoreHeat);
};

#endif //__BLINDSPOTPERK_H__