#pragma once

#ifndef ScorcherFriendlyFireWarningModule_h
#define ScorcherFriendlyFireWarningModule_h

#include "GameAIHelpers.h"
#include "Agent.h"
#include <primitives.h>

struct ScorcherFriendlyFireWarningInstance : public CGameAIInstanceBase
{
public:
	ScorcherFriendlyFireWarningInstance()
		: m_MaxFiringDelay(0.0f)
		, m_WarningSphereOffset(0.0f)
		, m_WarningSphereRadius(0.0f)
		, m_FireDelayRemaining(0.0f)
		, m_LastWarningTime(0.0f)
	{
	}

	void SetupWarning(const float maxFiringDelay, const float sphereOffset, const float sphereRadius);


public:

	// ===[ Config: ]===

	//! How long to delay firing at the most (>= 0.0) (in seconds).	
	float m_MaxFiringDelay;
	
	//! The forward offset from the pivot of the owner entity where
	//! the warning area will be located (in meters).
	float m_WarningSphereOffset;

	//! The radius of the sphere area in which we will send out
	//! warning signals to friendlies (>= 0.0) (in meters).
	float m_WarningSphereRadius;


	// ===[ Control: ]===

	//! The amount of time remaining before we should actually start firing (>= 0.0f)
	//! (in seconds).
	float m_FireDelayRemaining;

	// The time index at which we gave warning last time (>= 0) (in seconds).
	float m_LastWarningTime;
};


class ScorcherFriendlyFireWarningModule : public AIModuleWithInstanceUpdate<ScorcherFriendlyFireWarningModule, ScorcherFriendlyFireWarningInstance, 4, 4>
{
private:
	virtual void InitializeInstance(const InstanceInitContext<ScorcherFriendlyFireWarningInstance>& context);
	virtual void DeinitializeInstance(InstanceID instanceID);
	virtual const char* GetName() const { return "ScorcherFriendlyFireWarningModule"; }
	virtual void UpdateInstance(ScorcherFriendlyFireWarningInstance& instance, float frameTime);

	void SendWarningToFriendlyEntitiesInArea(const primitives::sphere& sphereArea, Agent& scorcherAgent, ScorcherFriendlyFireWarningInstance& instance, bool* const agentsFoundInArea);
	void RetrieveWarningArea(const ScorcherFriendlyFireWarningInstance& instance, Agent& ownerAgent, primitives::sphere& sphereArea) const;
	void SendScorchWarningToAgent(const ScorcherFriendlyFireWarningInstance& instance,Agent& targetAgent, const Vec3& estimatedScorchAreaCenter);
	bool ShouldAgentBeWarned(const Agent& scorcherAgent, const Agent& otherAgent, const Vec3& sphereCenter, const float sphereAreaRadiusSq) const;
};

#endif // ScorcherFriendlyFireWarningModule_h