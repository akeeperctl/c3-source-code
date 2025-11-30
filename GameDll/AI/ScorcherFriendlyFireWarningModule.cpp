// This module is used by the Scorcher to signal to nearby friendlies it is about
// to do its area attack in front of it so that the friendlies have time to
// get out of the way.


#include "StdAfx.h"

#include "ScorcherFriendlyFireWarningModule.h"

#include "CryAssert.h"

#include <IAIObject.h>
#include <IAIObjectManager.h>

#include "Agent.h"

using namespace primitives;


// ===========================================================================
// ===========================================================================
// ===========================================================================
//
// -- ScorcherFriendlyFireWarningInstance -- ScorcherFriendlyFireWarningInstance --
//
// ===========================================================================
// ===========================================================================
// ===========================================================================


// ===========================================================================
/*	Setup the warning.

	Use this function to configure the scorcher friendly-fire warning instance.

	@param[in]	maxFiringDelay		
				How long to delay firing at the most (>= 0.0) (in seconds).
	@param[in]	sphereOffset	
				The distance in front of the scorcher entity where the sphere 
				will be located (>= 0.0) (in meters).
	@param[in]	sphereRadius	
				The radius of the sphere in which we should	search for friendly 
				entities to send warning signal to (>= 0.0) (in meters).
*/
void ScorcherFriendlyFireWarningInstance::SetupWarning(	
	const float maxFiringDelay,
	const float sphereOffset, const float sphereRadius)
{
	m_MaxFiringDelay = max(maxFiringDelay, 0.0f);
	m_WarningSphereOffset = max(sphereOffset, 0.0f);
	m_WarningSphereRadius = max(sphereRadius, 0.0f);

	m_FireDelayRemaining = m_MaxFiringDelay;
	m_LastWarningTime = 0.0f;
}


// ===========================================================================
// ===========================================================================
// ===========================================================================
//
// -- ScorcherFriendlyFireWarningModule -- ScorcherFriendlyFireWarningModule --
// 
// ===========================================================================
// ===========================================================================
// ===========================================================================



void ScorcherFriendlyFireWarningModule::InitializeInstance(const InstanceInitContext<ScorcherFriendlyFireWarningInstance>& context)
{
	ScorcherFriendlyFireWarningInstance& instance = context.instance;
	EntityId entityID = context.entityID;

	instance = ScorcherFriendlyFireWarningInstance();
	instance.Init(entityID);
}

void ScorcherFriendlyFireWarningModule::DeinitializeInstance(InstanceID instanceID)
{
	ScorcherFriendlyFireWarningInstance* instance = GetInstanceFromID(instanceID);
}


// ===========================================================================
//	Update an instance.
//
//	In:		The instance that is updated.
//	In:		The amount of time that has elapsed since the last game loop update
//			(>= 0.0) (in seconds).
//
void ScorcherFriendlyFireWarningModule::UpdateInstance(
	ScorcherFriendlyFireWarningInstance& instance, float frameTime)
{
	// Sanity checks.
	Agent scorcherAgent(instance.GetEntityID());
	assert(scorcherAgent.IsValid());

	const float now = gEnv->pTimer->GetCurrTime();
	const float warningSendingInterval = 0.5f;
	const bool shouldScanForAgentsInArea = (instance.m_LastWarningTime + warningSendingInterval) < now;

	if (shouldScanForAgentsInArea)
	{
		instance.m_LastWarningTime = now;

		// Construct the world-space sphere in which we are going to look for entities.
		sphere sphereArea;
		RetrieveWarningArea(instance, scorcherAgent, sphereArea);

		// Debug rendering:
		//gEnv->pGame->GetIGameFramework()->GetIPersistantDebug()->Begin("ScorcherDebugGraphics", false);
		//gEnv->pGame->GetIGameFramework()->GetIPersistantDebug()->AddSphere(sphereArea.center, sphereArea.r, Col_Cyan, 1.0f);	

		bool agentsFoundInArea = false;

		SendWarningToFriendlyEntitiesInArea(sphereArea, scorcherAgent, instance, &agentsFoundInArea);

		if (!agentsFoundInArea)
			instance.SendSignal("OnScorchAreaClear");
	}

	// Have we delayed long enough?
	float fireDelayRemaining = instance.m_FireDelayRemaining - frameTime;	
	const bool areaDidNotClearInTime = (fireDelayRemaining <= 0.0f);

	if (areaDidNotClearInTime)
	{	
		fireDelayRemaining = 0.0f;

		// We have delayed long enough so start scorching even though 
		// this might inflict friendly fire.
		instance.SendSignal("OnScorchAreaNotClearTimeOut");
	}	

	instance.m_FireDelayRemaining = fireDelayRemaining;
}


// ===========================================================================
//	Retrieve the area in which to look for entities to warn.
//
//	In:		The instance.
//	In:		The owner agent of the instance.
//	Out:	The sphere area.
//
void ScorcherFriendlyFireWarningModule::RetrieveWarningArea(
	const ScorcherFriendlyFireWarningInstance& instance,
	Agent& scorcher,
	sphere& sphereArea) const
{
	sphereArea.center = scorcher.GetEntityPos() + (scorcher.GetEntityForwardDir() * instance.m_WarningSphereOffset);
	sphereArea.r = instance.m_WarningSphereRadius;
}


// ===========================================================================
//	Send scorch warning to an agent.
//
//	In:		The instance.
//	In,out:	The warning will be send to this agent (NULL is invalid!)
//	In:		The scorch area (approximation).
//
void ScorcherFriendlyFireWarningModule::SendScorchWarningToAgent(
	const ScorcherFriendlyFireWarningInstance& instance,
	Agent& targetAgent, const Vec3& estimatedScorchAreaCenter)
{
	IAISignalExtraData* extraData = gEnv->pAISystem->CreateSignalExtraData();
	extraData->point = estimatedScorchAreaCenter;
	extraData->nID = instance.GetEntityID();

	targetAgent.SetSignal(AISIGNAL_DEFAULT, "OnScorchDanger", extraData);
}


// ===========================================================================
//	Send a warning to all friendly entities in the area.
//
//	In:		The sphere area so search in.
//	In:		The scorcher agent.
//	In,out:	The instance.
//	Out:	True if friendly agents were found in the area; otherwise false
//			(NULL will ignore).
//			
void ScorcherFriendlyFireWarningModule::SendWarningToFriendlyEntitiesInArea(
	const sphere& sphereArea, Agent& scorcherAgent, 
	ScorcherFriendlyFireWarningInstance& instance, bool* const agentsFoundInArea)
{
	if (agentsFoundInArea)
		*agentsFoundInArea = false;

	IAIObjectManager& aiObjectManager = *gEnv->pAISystem->GetAIObjectManager();

	IAIObjectIter* aiObjectIter = aiObjectManager.GetFirstAIObject(OBJFILTER_TYPE, AIOBJECT_ACTOR);

	if (aiObjectIter != NULL)
	{
		const float sphereAreaRadiusSq = sphereArea.r * sphereArea.r;

		while (IAIObject* aiObject = aiObjectIter->GetObject())
		{
			Agent otherAgent(aiObject);
			assert(otherAgent.IsValid());

			if (ShouldAgentBeWarned(scorcherAgent, otherAgent, sphereArea.center, sphereAreaRadiusSq))
			{
				SendScorchWarningToAgent(instance, otherAgent, sphereArea.center);

				if (agentsFoundInArea)
					*agentsFoundInArea = true;
			}

			aiObjectIter->Next();
		}

		aiObjectIter->Release();
	}
}


// ===========================================================================
//	Query if an agent should be warned for incoming scorching.
//
//	In:		The scorcher agent.
//	In:		The other agent we want to investigate.
//	In:		The center of the scorching area sphere.
//	In:		The squared radius of the scorching area sphere.
//
//	Returns:	True if the agent should be warned; otherwise false.
//
bool ScorcherFriendlyFireWarningModule::ShouldAgentBeWarned(
	const Agent& scorcherAgent, const Agent& otherAgent, const Vec3& sphereCenter, const float sphereAreaRadiusSq) const
{
	if (!otherAgent.IsEnabled())
		return false;

	if (otherAgent.GetEntityID() == scorcherAgent.GetEntityID())
		return false;

	if (scorcherAgent.IsHostile(otherAgent.GetEntityID()))
		return false;

	if (Distance::Point_PointSq(otherAgent.GetPos(), sphereCenter) > sphereAreaRadiusSq)
		return false;

	const bool otherAgentIsScorcher = scorcherAgent.GetEntity()->GetClass() == otherAgent.GetEntity()->GetClass();
	if (otherAgentIsScorcher)
		return false;

	return true;
}
