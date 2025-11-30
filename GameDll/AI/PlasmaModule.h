#pragma once

#ifndef PlasmaModule_h
#define PlasmaModule_h

#include "GameAIHelpers.h"

struct PlasmaParams
{
	PlasmaParams() : distBehindSuspect(2.0f), spacing(0.5f), steps(4) {}

	// Some of these could potentially be read only once when
	// the points are generated. Would save a few bytes.
	float distBehindSuspect;
	float spacing;
	uint32 steps; // Number of potential points = steps * 2 + 1
};

struct PlasmaPoint
{
	PlasmaPoint(const Vec3& _pos) : pos(_pos) {}

	Vec3 pos;
};

class PlasmaInstance : public CGameAIInstanceBase
{
	friend class PlasmaModule;

public:
	enum State
	{
		Ready,
		InProgress,
	};

	PlasmaInstance();

private:

	void ReadParams();

	typedef std::deque<PlasmaPoint> PlasmaPoints;
	PlasmaPoints m_points;
	PlasmaParams m_params;
	Plane m_suspectPlane;
	Vec3 m_shooterPos;
	State m_state;
	QueuedRayID m_rayID;
};

class PlasmaModule : public AIModule<PlasmaModule, PlasmaInstance, 1, 1>
{
public:
	virtual void InitializeInstance(const InstanceInitContext<PlasmaInstance>& context);
	virtual void DeinitializeInstance(InstanceID instanceID);
	virtual const char* GetName() const { return "PlasmaModule"; }

	void QueryPoint(EntityId entityID, const Vec3& suspectPos);

private:
	typedef std::vector<IPhysicalEntity*> SkipList;

	void AddPoint(PlasmaInstance& instance, const Vec3& shooterPos, const Vec3& pointPos);
	void QueueNextPoint(PlasmaInstance& instance);
	void RayComplete(const QueuedRayID& rayID, const RayCastResult& result);
};

#endif // PlasmaModule_h