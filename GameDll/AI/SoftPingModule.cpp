#include "StdAfx.h"
#include "SoftPingModule.h"
#include "Player.h"
#include "Agent.h"
#include "../GameCVars.h"
#include <IAISystem.h>
#include <IAIActorProxy.h>

SoftPingInstance::SoftPingInstance()
: m_agentPos(ZERO)
,	m_playerPos(ZERO)
, m_radius(10.0f)
, m_state(Ready)
, m_rayID(0)
{
}

void SoftPingInstance::Destroy()
{
	if(m_state == SoftPingInstance::InProgress)
	{
		g_pGame->GetRayCaster().Cancel(m_rayID);
	}
}

void SoftPingModule::InitializeInstance(const InstanceInitContext<SoftPingInstance>& context)
{
	SoftPingInstance& instance = context.instance;
	const EntityId entityID = context.entityID;

	instance.Init(entityID);

	instance.m_state = SoftPingInstance::Ready;
	instance.m_rayID = 0;

	if (IEntity* entity = gEnv->pEntitySystem->GetEntity(entityID))
	{
		SmartScriptTable softPingTable;
		IScriptTable* entityTable = entity->GetScriptTable();
		if (entityTable != NULL && entityTable->GetValue("SoftPing", softPingTable))
		{
			softPingTable->GetValue("radius", instance.m_radius);
		}
	}
}

void SoftPingModule::RayComplete(const QueuedRayID& rayID, const RayCastResult& result)
{
// 	struct RayIDMatches
// 	{
// 		RayIDMatches(SoftPingModule& _module, QueuedRayID _rayID)
// 			: rayID(_rayID)
// 			, module(_module)
// 		{}
// 
// 		bool operator () (const Instances::value_type& element)
// 		{
// 			const InstanceID instanceID = element.second;
// 			SoftPingInstance* instance = module.GetInstanceFromID(instanceID);
// 			return instance && (instance->m_rayID == rayID);
// 		}
// 
// 		QueuedRayID rayID;
// 		SoftPingModule& module;
// 	};
// 
// 	typename Instances::iterator iit = std::find_if(m_running->begin(), m_running->end(), RayIDMatches(*this, rayID));

	SoftPingInstance* pInstance = NULL;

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
		pInstance->m_state = SoftPingInstance::Ready;

		const bool pointIsGood = !result;
		if (pointIsGood)
		{
			CPlayer* player = static_cast<CPlayer*>(gEnv->pGame->GetIGameFramework()->GetClientActor());
			assert(player);
			if (player)
			{	
				SNanoSuitEvent nanoEvent;
				nanoEvent.event = eNanoSuitEvent_EMP_DISCHARGE;
				player->SendActorSuitEvent(nanoEvent);

				IAISignalExtraData* data = gEnv->pAISystem->CreateSignalExtraData();
				data->nID = player->GetEntityId();
				pInstance->SendSignal("OnSoftPingEnemyDetected", data);
			}
		}

		if (g_pGameCVars->ai_DebugSoftPing)
		{
			IPersistantDebug* debug = g_pGame->GetIGameFramework()->GetIPersistantDebug();
			debug->Begin("SoftPing", false);

			const Vec3& agentPos = pInstance->m_agentPos;
			const Vec3& playerPos = pInstance->m_playerPos;

			if (pointIsGood)
			{
				debug->AddSphere(agentPos, 0.2f, Col_MidnightBlue, 4.0f);
				debug->AddLine(agentPos, playerPos, Col_MidnightBlue, 4.0f);
				debug->AddSphere(playerPos, 0.2f, Col_MidnightBlue, 4.0f);
			}
			else
			{
				debug->AddSphere(agentPos, 0.2f, Col_Red, 4.0f);
				debug->AddLine(agentPos, result->pt, Col_Red, 4.0f);
				debug->AddSphere(result->pt, 0.2f, Col_Red, 4.0f);
			}
		}
	}
}

void SoftPingModule::CreateSoftPingInterference(EntityId entityID)
{
	SoftPingInstance* instance = GetRunningInstance(entityID);
	assert(instance);

	if (instance && instance->m_state == SoftPingInstance::Ready)
	{
		if(IEntity* entity = gEnv->pEntitySystem->GetEntity(entityID))
		{
			if (IAIObject* ai = entity->GetAI())
			{
				Vec3& agentPos = instance->m_agentPos;
				Vec3& playerPos = instance->m_playerPos;

				// Get agent position
				if (IAIActorProxy* proxy = ai->GetProxy())
				{
					SAIBodyInfo bodyInfo;
					proxy->QueryBodyInfo(bodyInfo);
					agentPos = bodyInfo.vEyePos;
				}
				else
					agentPos = entity->GetWorldPos();

				// Get player position
				IActor* playerActor = gEnv->pGame->GetIGameFramework()->GetClientActor();
				assert(playerActor);
				if (playerActor)
				{
					Agent player(playerActor->GetEntityId());
					if (player.IsValid())
						playerPos = player.GetPos();
				}

				const float radius = instance->m_radius;

				if (g_pGameCVars->ai_DebugSoftPing)
				{
					IPersistantDebug* debug = g_pGame->GetIGameFramework()->GetIPersistantDebug();
					debug->Begin("SoftPing", false);
					debug->AddSphere(agentPos, radius, Col_LimeGreen, 2.0f);
				}

				// Check distance
				Vec3 agentToPlayer = playerPos - agentPos;
				if (agentToPlayer.len2() > sqr(radius))
					return;

				// Queue the ray cast
				instance->m_state = SoftPingInstance::InProgress;

				std::vector<IPhysicalEntity*> skipList;
				skipList.push_back(entity->GetPhysics());

				instance->m_rayID = g_pGame->GetRayCaster().Queue(
					RayCastRequest::HighPriority,
					RayCastRequest(agentPos, agentToPlayer,
					ent_terrain|ent_static|ent_rigid|ent_sleeping_rigid,
					((geom_colltype_ray << rwi_colltype_bit) | rwi_colltype_any | (10 & rwi_pierceability_mask)),
					&skipList[0], skipList.size()),
					functor(*this, &SoftPingModule::RayComplete));
			}
		}
	}
}