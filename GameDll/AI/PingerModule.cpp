#include "StdAfx.h"
#include "PingerModule.h"
#include <IAIObject.h>
#include <IAISystem.h>
#include <ICryAnimation.h>
#include <IMovementController.h>
#include <ITargetTrackManager.h>
#include <VisionMapTypes.h>
#include "Agent.h"
#include "GameAIEnv.h"
#include "../Actor.h"
#include "WeaponSystem.h"
#include "Projectile.h"

#include "EntityUtility/EntityScriptCalls.h"

void PingerInstance::ReadParams()
{
	m_params = PingerParams();

	if (IEntity* entity = gEnv->pEntitySystem->GetEntity(m_entityID))
	{
		SmartScriptTable radarTable;
		IScriptTable* entityTable = entity->GetScriptTable();
		if (entityTable != NULL && entityTable->GetValue("Radar", radarTable))
		{
			radarTable->GetValue("range", m_params.radarRange);
			radarTable->GetValue("frequency", m_params.radarFreq);
			radarTable->GetValue("ignoreCloak", m_params.radarIgnoresCloak);
		}
	}
}

void PingerInstance::Update(float frameTime)
{
	Agent pinger(GetEntityID());
	assert(pinger.IsValid());

	if (pinger)
	{
		// Workaround: Set pinger collision types every frame.
		// Something in the initialization order has changed so the
		// animated character will set the collision types AFTER
		// they are set up in the pinger module. As a quick fix
		// I set the collision types every frame. The first frame
		// after the Pinger has spawned the entity will collide with
		// rigid objects, actors etc. The succeeding frames will be
		// updated via the call below. Without this workaround the
		// Pinger entity will float on top of objects and maybe even
		// be thrown up in the air (as seen in Terminal by Mathias Otto)
		// - Jonas Johansson
		if (IEntity* entity = pinger.GetEntity())
			gGameAIEnv.pingerModule->MakePingerCollideWithTerrainAndStaticOnly(*entity);

		UpdateRadarEye(pinger);
		UpdateFootCollision(pinger);

		m_radarTimer += frameTime;

		if (m_radarEnabled && m_radarTimer > m_params.radarFreq)
		{
			m_radarTimer = 0.0f;
			PerformRadarPing(pinger);
		}
	}
}

void PingerInstance::UpdateRadarEye(Agent& pinger)
{
	ObserverParams observerParams;
	observerParams.eyePosition = pinger.GetPos();

	IVisionMap& visionMap = *gEnv->pAISystem->GetVisionMap();
	visionMap.ObserverChanged(m_radarVisionID, observerParams, eChangedPosition);
}

void PingerInstance::PerformRadarPing(Agent& pinger)
{
	EntityId bestTargetID = GetClosestTargetID(pinger);
	bool detected = false;

	if (bestTargetID)
	{
		if (m_params.radarIgnoresCloak)
		{
			detected = true;
		}
		else
		{
			bool cloaked = false;

			if (CActor* actor = (CActor*)gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(bestTargetID))
				cloaked = actor->GetActorSuitGameParameters().IsCloakEnabled();

			detected = !cloaked;
		}
	}

	if (detected)
	{
		Agent target(bestTargetID);
		IF_UNLIKELY (!target)
			return;

		const Vec3 targetPosition = target.GetEntityPos();

		// Send signal (Crysis 2)
		IAISignalExtraData* data = gEnv->pAISystem->CreateSignalExtraData();
		data->nID = bestTargetID;
		data->point = targetPosition;
		pinger.SetSignal(1, "OnRadarHit", data);

		// Call entity function (Crysis 3)
		EntityScripts::CallScriptFunction(pinger.GetEntity(), pinger.GetScriptTable(), "OnRadarHit");

		// Stimulate Pinger's sensors
		TargetTrackHelpers::SStimulusEvent eventInfo;
		eventInfo.vPos = targetPosition;
		eventInfo.eStimulusType = TargetTrackHelpers::eEST_Sound;
		eventInfo.eTargetThreat = AITHREAT_AGGRESSIVE;
		gEnv->pAISystem->GetTargetTrackManager()->HandleStimulusEventForAgent(pinger.GetAIObjectID(), target.GetAIObjectID(), "EchoFromThreatOnRadar", eventInfo);
	}
	else
	{
		// Send signal (Crysis 2)
		pinger.SetSignal(1, "OnRadarMiss");

		// Call entity function (Crysis 3)
		EntityScripts::CallScriptFunction(pinger.GetEntity(), pinger.GetScriptTable(), "OnRadarMiss");
	}
}

EntityId PingerInstance::GetClosestTargetID(Agent& pinger) const
{
	Targets::const_iterator it = m_targets.begin();
	Targets::const_iterator end = m_targets.end();

	EntityId closestTargetID = 0;
	float closestDistSq = FLT_MAX;

	if (IEntity* hostEnt = gEnv->pEntitySystem->GetEntity(GetEntityID()))
	{
		Vec3 hostPos = hostEnt->GetWorldPos();
		for ( ; it != end; ++it)
		{
			EntityId targetID = *it;
			if (IEntity* targetEnt = gEnv->pEntitySystem->GetEntity(targetID))
			{
				float distSq = hostPos.GetSquaredDistance(targetEnt->GetWorldPos());
				if (distSq < closestDistSq)
				{
					if (pinger.IsHostile(targetID))
					{
						closestDistSq = distSq;
						closestTargetID = targetID;
					}
				}
			}
		}
	}

	return closestTargetID;
}

void PingerInstance::UpdateFootCollision(Agent& pinger)
{
	FUNCTION_PROFILER(gEnv->pSystem, PROFILE_GAME);

	m_footCollisions.UpdateFootCollision( pinger.GetEntity() );
}

void PingerInstance::VisionChanged(const VisionID& observerID, const ObserverParams& observerParams, const VisionID& observableID, const ObservableParams& observableParams, bool visible)
{
	const EntityId targetID = observableParams.entityId;
	if (targetID == GetEntityID())
		return;

	if (visible)
	{
		if (targetID)
		{
			bool projectile = false;

			if (IEntity* entity = gEnv->pEntitySystem->GetEntity(observableParams.entityId))
			{
				if (IAIObject* aiObject = entity->GetAI())
				{
					uint16 aiObjectType = aiObject->GetAIType();
					if ((aiObjectType == AIOBJECT_GRENADE) || (aiObjectType == AIOBJECT_RPG))
						projectile = true;
				}
			}

			//(projectile ? m_projectiles : m_targets).insert(targetID);
			// E3
			if (!projectile)
				m_targets.insert(targetID);
		}
	}
	else
		stl::find_and_erase(m_targets, targetID);
}

void PingerModule::InitializeInstance(const InstanceInitContext<PingerInstance>& context)
{
	PingerInstance& instance = context.instance;

	instance.Init(context.entityID);
	instance.ReadParams();

	instance.m_radarTimer = 0.0f;
	instance.m_radarEnabled = true;
	instance.m_targets.clear();

	IEntity& entity = context.entity;

	Agent agent(context.entityID);
	assert(agent.IsValid());

	ObserverParams observerParams;
	observerParams.eyePosition = agent.GetPos();
	observerParams.eyeDirection = agent.GetViewDir();
	observerParams.callback = functor(*this, &PingerModule::VisionChanged);
	observerParams.entityId = context.entityID;
	observerParams.factionsToObserveMask = ~0ul^(1 << agent.GetFactionID());
	observerParams.fovCos = cosf(DEG2RAD(180.0f));
	observerParams.typeMask = Player | AliveAgent | General;
	observerParams.sightRange = instance.m_params.radarRange;

	// Skip capsule
	CRY_ASSERT(entity.GetPhysics());
	if (IPhysicalEntity* physEnt = entity.GetPhysics())
	{
		observerParams.skipListSize = 1;
		observerParams.skipList[0] = physEnt;
	}
	else
	{
		observerParams.skipListSize = 0;
	}

	// Skip skeleton
	if (ICharacterInstance* character = entity.GetCharacter(0))
		if (ISkeletonPose* skeleton = character->GetISkeletonPose())
			if (IPhysicalEntity* physEnt = skeleton->GetCharacterPhysics())
				observerParams.skipList[observerParams.skipListSize++] = physEnt;

	const char* name = "";

#ifndef _RELEASE
	stack_string radarName;
	radarName.Format("%s_RadarEye", entity.GetName());
	name = radarName.c_str();
#endif

	IVisionMap& visionMap = *gEnv->pAISystem->GetVisionMap();
	instance.m_radarVisionID = visionMap.CreateVisionID(name);
	visionMap.RegisterObserver(instance.m_radarVisionID, observerParams);

	instance.CacheFootJointIDs(agent);

	MakePingerCollideWithTerrainAndStaticOnly(entity);
}

void PingerInstance::CacheFootJointIDs(Agent& pinger)
{
	m_footCollisions.CacheFootJointIDs( pinger.GetEntity() );
}

void PingerInstance::CacheFootPositionsFromCurrentPose(Agent& pinger)
{
	m_footCollisions.CacheFootPositionsFromCurrentPose( pinger.GetEntity() );
}

void PingerModule::DeinitializeInstance(InstanceID instanceID)
{
	PingerInstance* instance = GetInstanceFromID(instanceID);

	if (instance->m_radarVisionID)
	{
		IVisionMap& visionMap = *gEnv->pAISystem->GetVisionMap();
		visionMap.UnregisterObserver(instance->m_radarVisionID);
		instance->m_radarVisionID = VisionID();
	}
}

void PingerModule::VisionChanged(const VisionID& observerID, const ObserverParams& observerParams, const VisionID& observableID, const ObservableParams& observableParams, bool visible)
{
	if (PingerInstance* instance = GetRunningInstance(observerParams.entityId))
		instance->VisionChanged(observerID, observerParams, observableID, observableParams, visible);
}

void PingerModule::MakePingerCollideWithTerrainAndStaticOnly(IEntity& entity)
{
	if (IPhysicalEntity* physicalEntity = entity.GetPhysics())
	{
		pe_player_dynamics pd;
		pd.collTypes = ent_static | ent_terrain;
		physicalEntity->SetParams(&pd);
	}
}