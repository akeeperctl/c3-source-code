#pragma once

#ifndef DRONEMODULE_H
#define DRONEMODULE_H

#include "GameAIHelpers.h"

struct ScanSpot
{
	enum Status
	{
		Available,
		Assigned,
		Unreachable,
	};

	ScanSpot(Vec3 _position)
		: position(_position)
		, status(Available)
		, assignedEntityId(0)
		, lastScanTime(0.0f)
	{
	};

	Vec3 position;
	Status status;
	EntityId assignedEntityId;
	CTimeValue lastScanTime;
};

class DroneModule;

typedef AIModule<DroneModule, CGameAIInstanceBase, 8, 4> DroneModuleBaseClass;
class DroneModule : public DroneModuleBaseClass
{
public:
	void Reset(bool bUnload);
	const char* GetName() const { return "DroneModule"; }

	#ifndef _RELEASE
	void Update(float dt);
	void DebugDraw();
	#endif

	void RegisterScanSpot(EntityId entityId);
	EntityId GetTheBestAvailableScanSpot(EntityId entityId);
	bool AssignScanSpot(EntityId droneEntityId, EntityId scanSpotEntityId);
	void ScanSpotHasBeenScanned( EntityId scanSpotEntityId );
	void UnassignScanSpot(EntityId entityId);
	void ScanSpotUnreachable(EntityId entityId);

private:
	typedef std::map<EntityId, ScanSpot> ScanSpots;
	typedef std::map<EntityId, ScanSpot>::iterator ScanSpotsIterator;
	ScanSpots m_scanSpots;
};

#endif //DRONEMODULE_H