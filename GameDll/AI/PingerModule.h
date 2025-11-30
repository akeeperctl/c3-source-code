#pragma once

#ifndef PingerModule_h
#define PingerModule_h

#include "GameAIHelpers.h"
#include <IVisionMap.h>
#include "PingerFootCollisions.h"

class Agent;

struct PingerParams
{
	PingerParams() : radarRange(40.0f), radarFreq(3.0f), radarIgnoresCloak(true) {}
	float radarRange;
	float radarFreq;
	bool radarIgnoresCloak;
};

class PingerInstance : public CGameAIInstanceBase
{
	friend class PingerModule;

public:
	void ReadParams();
	void Update(float dt);
	void SetRadarEnabled(bool enabled) { m_radarEnabled = enabled; }
	void VisionChanged(
		const VisionID& observerID, const ObserverParams& observerParams,
		const VisionID& observableID, const ObservableParams& observableParams,
		bool visible);

private:
	void UpdateRadarEye(Agent& pingerAgent);
	void PerformRadarPing(Agent& pingerAgent);
	EntityId GetClosestTargetID(Agent& pingerAgent) const;
	void UpdateFootCollision(Agent& pingerAgent);
	void CacheFootJointIDs(Agent& pinger);
	void CacheFootPositionsFromCurrentPose(Agent& pinger);

	PingerParams m_params;
	CPingerFootCollisions m_footCollisions;

	typedef std::set<EntityId> Targets;
	Targets m_targets;
	VisionID m_radarVisionID;
	float m_radarTimer;
	bool m_radarEnabled;
};

class PingerModule : public AIModuleWithInstanceUpdate<PingerModule, PingerInstance, 1, 1>
{
public:
	virtual const char* GetName() const { return "PingerModule"; }

	virtual void InitializeInstance(const InstanceInitContext<PingerInstance>& context);

	virtual void DeinitializeInstance(InstanceID instanceID);

	void VisionChanged(
		const VisionID& observerID, const ObserverParams& observerParams,
		const VisionID& observableID, const ObservableParams& observableParams,
		bool visible);

	void MakePingerCollideWithTerrainAndStaticOnly(IEntity& entity);
};

#endif // PingerModule_h
