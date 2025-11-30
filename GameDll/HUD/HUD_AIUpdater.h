#ifndef __HUDAIUPDATER_H__
#define __HUDAIUPDATER_H__

#include "HUD/Objects/HUDObject.h"


//////////////////////////////////////////////////////////////////////////


class CHUD_AIUpdater : public CHUDObject
{

public:

	CHUD_AIUpdater();
	virtual ~CHUD_AIUpdater();

	virtual void Update	(float frameTime);
	virtual void OnHUDEvent(const SHUDEvent& event);

private:
	void OnAwarenessChanged(int awareness);

	int m_awarenessSent;
};


//////////////////////////////////////////////////////////////////////////

#endif

