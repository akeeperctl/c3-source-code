#pragma once

#ifndef SoftPingModule_h
#define SoftPingModule_h

#include "GameAIHelpers.h"

class SoftPingInstance : public CGameAIInstanceBase
{
	friend class SoftPingModule;

public:
	SoftPingInstance();
	void Destroy();

private:
	enum State
	{
		Ready,
		InProgress,
	};

	Vec3 m_agentPos;
	Vec3 m_playerPos;
	float m_radius;
	State m_state;
	QueuedRayID m_rayID;
};

class SoftPingModule : public AIModule<SoftPingModule, SoftPingInstance, 8>
{
public:
	virtual const char* GetName() const { return "SoftPing"; }

	virtual void InitializeInstance(const InstanceInitContext<SoftPingInstance>& context);
	void CreateSoftPingInterference(EntityId entityID);

private:
	void RayComplete(const QueuedRayID& rayID, const RayCastResult& result);
};

#endif // SoftPingModule_h