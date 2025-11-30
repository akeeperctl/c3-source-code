#ifndef __HUDLOOKATUPDATER_H__
#define __HUDLOOKATUPDATER_H__

#include "PlayerPlugin_Interaction.h"
#include "HUD/Objects/HUDObject.h"


//////////////////////////////////////////////////////////////////////////


class CHUD_LookAtUpdater : public CHUDObject
{

public:

	CHUD_LookAtUpdater();
	virtual ~CHUD_LookAtUpdater();

	virtual void Update	(float frameTime);
	virtual void OnHUDEvent(const SHUDEvent& event);

	void OnLookAtRayCastResultReceived(const QueuedRayID& rayID, const RayCastResult& result);

private:

	void CancelLookAtRay();
	ILINE bool CanQueueLookAtRay() const { return (m_lookAtRayID == 0);}

	QueuedRayID m_lookAtRayID;
	float m_lastLookAtDistance;

	EntityId			m_lookAtEntity;
	EntityId			m_lookAtTargetEntity;
	EntityId			m_usableEntity;
	EntityId			m_lookatEntityWhileIgnoringEntity;
	int					m_viewDistance;

	EInteractionType m_interactionType;

	bool					m_bForceUpdate;
};


//////////////////////////////////////////////////////////////////////////

#endif

