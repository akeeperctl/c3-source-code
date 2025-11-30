#include "StdAfx.h"
#include "PlasmaModule.h"
#include "../GameCVars.h"
#include <IAISystem.h>
#include <IAgent.h>
#include <IAIActorProxy.h>
#include "EntityUtility/EntityScriptCalls.h"

PlasmaInstance::PlasmaInstance()
{
	// Workaround: Without this initialization the plane members will, through the default ctor,
	// be constructed as a bunch of NANs, and will fail an assert when using the copy ctor.
	// (Copying with RHS members all set to NAN is not allowed by Plane).
	m_suspectPlane.Set(Vec3(0,0,1), 0.0f);
}

template<typename R, typename T>
IAIActorProxy* ai_cast(IEntity* entity)
{
	if (IAIObject* ai = entity->GetAI())
		if (IAIActorProxy* proxy = ai->GetProxy())
			return proxy;

	return 0;
}

void PlasmaInstance::ReadParams()
{
	m_params = PlasmaParams();

	if (IEntity* entity = gEnv->pEntitySystem->GetEntity(m_entityID))
	{
		SmartScriptTable plasmaTable;
		IScriptTable* entityTable = entity->GetScriptTable();
		if (entityTable != NULL && entityTable->GetValue("Plasma", plasmaTable))
		{
			plasmaTable->GetValue("distBehindSuspect", m_params.distBehindSuspect);
			plasmaTable->GetValue("spacing", m_params.spacing);
			plasmaTable->GetValue("steps", m_params.steps);
		}
	}
}

void PlasmaModule::InitializeInstance(const InstanceInitContext<PlasmaInstance>& context)
{
	PlasmaInstance& instance = context.instance;

	instance.Init(context.entityID);
	instance.ReadParams();

	instance.m_state = PlasmaInstance::Ready;
	instance.m_rayID = 0;
}

void PlasmaModule::DeinitializeInstance(InstanceID instanceID)
{
	if (PlasmaInstance* instance = GetInstanceFromID(instanceID))
	{
		if (instance->m_rayID)
			g_pGame->GetRayCaster().Cancel(instance->m_rayID);
	}
}

void PlasmaModule::QueryPoint(EntityId entityID, const Vec3& suspectPos)
{
	IEntity* entity = gEnv->pEntitySystem->GetEntity(entityID);
	assert(entity);
	if (entity)
	{
		PlasmaInstance* instance = GetRunningInstance(entityID);

		if (!instance)
		{
			gEnv->pLog->Log("PlasmaModule: Could not find running instance for entity '%s'", entity->GetName());
			return;
		}

		if (instance->m_state == PlasmaInstance::Ready)
		{
			instance->m_points.clear();

			Vec3& shooterPos = instance->m_shooterPos;

			if (IAIActorProxy* proxy = ai_cast<IAIActorProxy*, IEntity*>(entity))
			{
				SAIBodyInfo bodyInfo;
				proxy->QueryBodyInfo(bodyInfo);
				shooterPos = bodyInfo.vFirePos;
			}
			else
			{
				shooterPos = entity->GetWorldPos();
			}

			if (g_pGameCVars->ai_DebugPlasma)
			{
				IPersistantDebug* debug = g_pGame->GetIGameFramework()->GetIPersistantDebug();
				debug->Begin("Plasma", false);
				debug->AddLine(shooterPos, suspectPos, Col_Khaki, 2.0f);
				debug->AddSphere(shooterPos, 0.8f, Col_Khaki, 2.0f);
				debug->AddSphere(suspectPos, 0.8f, Col_Khaki, 2.0f);
			}

			Vec3 shooterToSusp = suspectPos - shooterPos;
			shooterToSusp.z = 0.0f;
			shooterToSusp.Normalize();
			instance->m_suspectPlane = Plane::CreatePlane(shooterToSusp, suspectPos);
			const Vec3 axis(shooterToSusp.y, -shooterToSusp.x, 0.0f);			

			const float& distBehind = instance->m_params.distBehindSuspect;
			const float& spacing = instance->m_params.spacing;

			const Vec3 basePoint = suspectPos + shooterToSusp * distBehind;

			AddPoint(*instance, shooterPos, basePoint);
			for (uint32 i = 1, n = instance->m_params.steps + 1; i < n; ++i)
			{
				AddPoint(*instance, shooterPos, basePoint + axis * float(i) * spacing);
				AddPoint(*instance, shooterPos, basePoint - axis * float(i) * spacing);
			}
		}
		else
		{
			gEnv->pLog->LogWarning("Query for plasma point skipped, already in progress");
		}
	}
}

void PlasmaModule::AddPoint(PlasmaInstance& instance, const Vec3& shooterPos, const Vec3& pointPos)
{
	if (g_pGameCVars->ai_DebugPlasma)
	{
		IPersistantDebug* debug = g_pGame->GetIGameFramework()->GetIPersistantDebug();
		debug->Begin("Plasma", false);
		debug->AddSphere(pointPos, 0.3f, Col_White, 6.0f);
	}

	instance.m_points.push_back(PlasmaPoint(pointPos));

	if (instance.m_state == PlasmaInstance::Ready)
		QueueNextPoint(instance);
}

void PlasmaModule::QueueNextPoint(PlasmaInstance& instance)
{
	assert(instance.m_state == PlasmaInstance::Ready);
	instance.m_state = PlasmaInstance::InProgress;

	PlasmaPoint& point = instance.m_points.front();
	const Vec3& shooterPos = instance.m_shooterPos;

	if (g_pGameCVars->ai_DebugPlasma)
	{
		IPersistantDebug* debug = g_pGame->GetIGameFramework()->GetIPersistantDebug();
		debug->Begin("Plasma", false);
		debug->AddLine(shooterPos, point.pos, Col_White, 6.0f);
	}

	SkipList skipList;
	if (IEntity* entity = gEnv->pEntitySystem->GetEntity(instance.GetEntityID()))
		skipList.push_back(entity->GetPhysics());

	// TODO: Make readable to humans! (...and find a way to store/share the flags)
	instance.m_rayID = g_pGame->GetRayCaster().Queue(
		RayCastRequest::HighPriority,
		RayCastRequest(shooterPos, point.pos - shooterPos,
		ent_terrain|ent_static|ent_rigid|ent_sleeping_rigid,
		((geom_colltype_ray << rwi_colltype_bit) | rwi_colltype_any | (10 & rwi_pierceability_mask)),
		&skipList[0], skipList.size()),
		functor(*this, &PlasmaModule::RayComplete));
}

void PlasmaModule::RayComplete(const QueuedRayID& rayID, const RayCastResult& result)
{
// 	struct RayIDMatches
// 	{
// 		RayIDMatches(PlasmaModule& _plasmaModule, QueuedRayID _rayID)
// 			: rayID(_rayID)
// 			, plasmaModule(_plasmaModule)
// 		{}
// 
// 		bool operator () (const std::pair<EntityId, InstanceID>& entry)
// 		{
// 			InstanceID instanceID = entry.second;
// 			PlasmaInstance* instance = plasmaModule.GetInstanceFromID(instanceID);
// 			return instance && (instance->m_rayID == rayID);
// 		}
// 
// 		QueuedRayID rayID;
// 		PlasmaModule& plasmaModule;
// 	};
// 	
// 	typename Instances::iterator iit = std::find_if(m_running->begin(), m_running->end(), RayIDMatches(*this, rayID));

	PlasmaInstance* pInstance = NULL;

	Instances::iterator it = m_running->begin();
	Instances::iterator end = m_running->end();

	for ( ; it != end; ++it)
	{
		InstanceID instanceID = it->second;
		pInstance = GetInstanceFromID(instanceID);
		if (pInstance != NULL && (pInstance->m_rayID == rayID))
			break;
	}

	assert(it != end);

	if (it != end)
	{
		assert(pInstance);
		pInstance->m_state = PlasmaInstance::Ready;
		pInstance->m_rayID = 0;

		const bool pointIsGood = !result ||
			pInstance->m_suspectPlane.DistFromPlane(result[0].pt) >= 0.0f;

		PlasmaInstance::PlasmaPoints& points = pInstance->m_points;
		assert(!points.empty());
		PlasmaPoint& plasmaPoint = points.front();

		if (pointIsGood)
		{
			const Vec3 fireTarget = result ? result[0].pt : plasmaPoint.pos;

			if (g_pGameCVars->ai_DebugPlasma)
			{
				IPersistantDebug* debug = g_pGame->GetIGameFramework()->GetIPersistantDebug();
				debug->Begin("Plasma", false);
				debug->AddSphere(plasmaPoint.pos, 0.5f, Col_Yellow, 6.0f);
			}

			EntityScripts::CallScriptFunction(pInstance->GetEntity(), pInstance->GetEntity()->GetScriptTable(), "StorePlasmaTargetPosition", fireTarget);

			IAISignalExtraData* data = gEnv->pAISystem->CreateSignalExtraData();
			data->point = fireTarget;
			pInstance->SendSignal("OnPlasmaPointFound", data);
			points.clear();
		}
		else
		{
			if (g_pGameCVars->ai_DebugPlasma)
			{
				IPersistantDebug* debug = g_pGame->GetIGameFramework()->GetIPersistantDebug();
				debug->Begin("Plasma", false);
				debug->AddSphere(plasmaPoint.pos, 0.5f, Col_Red, 6.0f);
				debug->AddSphere(result.hits[0].pt, 0.1f, Col_Red, 6.0f);
			}

			points.pop_front();

			if (points.empty())
				pInstance->SendSignal("OnNoPlasmaPointFound");
			else
				QueueNextPoint(*pInstance);
		}
	}
}
