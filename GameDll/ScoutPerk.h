#ifndef __SCOUTPERK_H__
#define __SCOUTPERK_H__

#include "BasePerk.h"
#include "GameRulesModules/IGameRulesRevivedListener.h"

class CScoutPerk:
	public CBasePerk,
	public IGameRulesRevivedListener
{
public:
	SET_PLAYER_PLUGIN_NAME(CScoutPerk);

	CScoutPerk();
	virtual ~CScoutPerk() {};

	// IGameRulesRevivedListener
	virtual void EntityRevived(EntityId entityId);
	//~IGameRulesRevivedListener

protected:
	virtual void Enter(CPlayerPluginEventDistributor* pEventDist);
	virtual void Leave();

	void InformActiveHasChanged();

private:
	void TriggerSingleRadarSweep() const;
};

#endif
