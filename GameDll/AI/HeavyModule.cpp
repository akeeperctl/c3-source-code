// Jonas Johansson

#include "StdAfx.h"
#include "HeavyModule.h"
#include "Agent.h"
#include "../GameCVars.h"

HeavyInstance::HeavyInstance()
: m_currentObstacleIndex(0)
, m_lastPush(-999.9f)
, m_processing(true)
{
}

void HeavyInstance::Update(float frameTime)
{
	const float now = gEnv->pTimer->GetCurrTime();
	const float timeSinceLastPush = now - m_lastPush;

	if (m_processing && !m_obstacles.empty() && timeSinceLastPush > 2.0f )
	{
		Agent heavy(GetEntityID());
		assert(heavy.IsValid());

		if (heavy)
		{
			const Vec3& heavyEntPos = heavy.GetEntityPos();

			primitives::sphere heavySphere;
			heavySphere.center = heavyEntPos + Vec3(0.0f, 0.0f, 1.0f);
			heavySphere.r = 2.5f;

			if (m_currentObstacleIndex >= m_obstacles.size())
				m_currentObstacleIndex = 0;

			Obstacle& obstacle = m_obstacles[m_currentObstacleIndex];

			bool removeObject = true;

			if (IEntity* obstacleEntity = gEnv->pEntitySystem->GetEntity(obstacle.entityID))
			{
 				if (IPhysicalEntity* obstaclePhysicalEntity = obstacleEntity->GetPhysics())
 				{
					const Vec3 obstaclePosition = obstacleEntity->GetWorldPos();
					if (g_pGameCVars->ai_DebugHeavy > 0)
					{
						IPersistantDebug* debug = g_pGame->GetIGameFramework()->GetIPersistantDebug();
						debug->Begin("HeavyModule", false);
						debug->AddSphere(heavySphere.center, heavySphere.r, Col_BlueViolet, 0.5f);
						debug->AddSphere(obstaclePosition, 1.0f, Col_Black, 0.5f);
					}

					
					Vec3 heavyToObstacleDir = (obstaclePosition - heavyEntPos);
					const float distSq = heavyToObstacleDir.GetLengthSquared();
					heavyToObstacleDir.Normalize();

					removeObject = distSq > square(10.0f);

					ray_hit hit;
					const bool isInViewRange = (heavyToObstacleDir.Dot(heavy.GetViewDir()) > cosf(DEG2RAD(60.0f)));
					const bool obstacleInFront = isInViewRange && (gEnv->pPhysicalWorld->CollideEntityWithPrimitive(obstaclePhysicalEntity, primitives::sphere::type, &heavySphere, ZERO, &hit) != 0);

					if (obstacleInFront)
					{
 						const float timeSinceLastTrigger = now - obstacle.timestamp;

 						if (timeSinceLastTrigger > 5.0f)
						{
							obstacle.timestamp = now;

							const Vec3 up(0.0f, 0.0f, 1.0f);
							const Vec3 left = up.Cross(heavyToObstacleDir);
							Vec3 pushDir = heavyToObstacleDir * 0.25f  +  up * 0.5f  +  left * 0.25f;
							pushDir.Normalize();

							IAISignalExtraData* data = gEnv->pAISystem->CreateSignalExtraData();
							data->nID = (ScriptHandle)obstacle.entityID;
							data->point = pushDir;
							heavy.SetSignal(AISIGNAL_DEFAULT, "OnObstacleInFront", data);

							m_lastPush = now;
						}
					}
 				}
			}

			if (removeObject)
			{
				m_obstacles[m_currentObstacleIndex] = m_obstacles.back();
				m_obstacles.pop_back();
			}
			else
				++m_currentObstacleIndex;
		}
	}
}

void HeavyModule::AddObstacle(const EntityId heavyID, const EntityId obstacleID)
{
	if (HeavyInstance* instance = GetRunningInstance(heavyID))
	{
		stl::push_back_unique(instance->m_obstacles, HeavyInstance::Obstacle(obstacleID));
	}
}

void HeavyModule::SetObstacleProcessing(const EntityId heavyID, const bool enabled)
{
	if (HeavyInstance* instance = GetRunningInstance(heavyID))
	{
		instance->m_processing = enabled;
	}
}