#ifndef __PHANTOMPERK_H__
#define __PHANTOMPERK_H__

#include "BasePerk.h"

class PhantomPerk:
	public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(PhantomPerk);

	PhantomPerk();
	virtual ~PhantomPerk() {}

	virtual void HandleEvent(EPlayerPlugInEvent perkEvent, void* data);
	
	virtual void Enter(CPlayerPluginEventDistributor* pEventDist); 
	virtual void Leave();
	virtual void Update(const float dt);

	const void* GetData(EPlayerPlugInData dataType);

protected:
	void SetPhantomAudio(bool enable);
	void UpdateCloakBlend(bool enable);

private:
	bool m_bShotFromCloak;
};

#endif
