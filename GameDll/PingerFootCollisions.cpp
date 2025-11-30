#include "StdAfx.h"
#include "ICryAnimation.h"
#include "PingerFootCollisions.h"
#include "GameCVars.h"

CPingerFootCollisions::CPingerFootCollisions() : m_footRadius(1.f)
{
}

void CPingerFootCollisions::CacheFootJointIDs(IEntity* pEntity)
{
	uint validJointCount = 0;

	assert(pEntity && pEntity->GetCharacter(0));

	if (pEntity && pEntity->GetCharacter(0))
	{
		IDefaultSkeleton& rIDefaultSkeleton = pEntity->GetCharacter(0)->GetIDefaultSkeleton();
		{
			const char* footJointNames[3] = { "planeAlignerLeft", "planeAlignerRight", "planeAlignerCenter" };

			for (uint footIndex = 0; footIndex < 3; ++footIndex)
			{
				const char* jointName = footJointNames[footIndex];
				const int16 jointID = rIDefaultSkeleton.GetJointIDByName(jointName);
				assert(jointID != -1);
				if (jointID != -1)
				{
					m_footColliderData.footJointIDs[footIndex] = jointID;
					++validJointCount;
				}
				else
				{
					gEnv->pLog->LogError("Could not find Pinger foot joint named %s", jointName);
					break;
				}
			}
		}

		m_footColliderData.jointsAreValid = (validJointCount == 3);
	}
}

void CPingerFootCollisions::CacheFootPositionsFromCurrentPose(IEntity* pEntity)
{
	CRY_ASSERT(pEntity);

	if (ICharacterInstance* characterInstance = pEntity->GetCharacter(0))
	{
		if (ISkeletonPose* skeletonPose = characterInstance->GetISkeletonPose())
		{
			const Matrix34& pingerTransform = pEntity->GetWorldTM();

			for (uint footIndex = 0; footIndex < 3; ++footIndex)
			{
				const int16 jointID = m_footColliderData.footJointIDs[footIndex];
				m_footColliderData.pos[footIndex] = pingerTransform * skeletonPose->GetAbsJointByID(jointID).t;
			}
		}
	}
}

void CPingerFootCollisions::UpdateFootCollision(IEntity* pEntity)
{
	FUNCTION_PROFILER(gEnv->pSystem, PROFILE_GAME);

	const bool debug = (g_pGameCVars->ai_DebugPingerCollision > 0);
	IPersistantDebug* persistentDebug = g_pGame->GetIGameFramework()->GetIPersistantDebug();

#ifndef _RELEASE
	if (!m_footColliderData.jointsAreValid)
	{
		persistentDebug->Add2DText("Pinger foot joint data is invalid! /Jonas", 1.2f, Col_Red, 10.0f);
		return;
	}
#endif

	const Vec3 pingerEntPos = pEntity->GetWorldPos();

	const Vec3 minPoint = pingerEntPos - Vec3(5.0f, 5.0f, 2.0f);
	const Vec3 maxPoint = pingerEntPos + Vec3(5.0f, 5.0f, 2.0f);

	IPhysicalEntity** entityList = NULL;
	const int numEntities = gEnv->pPhysicalWorld->GetEntitiesInBox(minPoint, maxPoint, entityList, ent_rigid | ent_sleeping_rigid | ent_living);
	if (numEntities > 0)
	{
		CacheFootPositionsFromCurrentPose(pEntity);

		pe_status_dynamics dynamicsStatus;

		const EntityId playerEntityID = g_pGame->GetIGameFramework()->GetClientActorId();

		for (int i = 0; i < numEntities; ++i)
		{
			IPhysicalEntity* const physicalEntity = entityList[i];
			IEntity* const objectEntity = static_cast<IEntity*>(physicalEntity->GetForeignData(PHYS_FOREIGN_ID_ENTITY));

			if (!objectEntity)
				continue;

			if (objectEntity == pEntity)
				continue;

			const EntityId objectEntityID = objectEntity->GetId();
			const bool objectIsPlayer = (objectEntityID == playerEntityID);
			const bool objectIsActor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(objectEntityID) != NULL;

			if (objectIsActor && !objectIsPlayer)
				continue;

			if (IEntityPhysicalProxy* physicsProxy = (IEntityPhysicalProxy*)objectEntity->GetProxy(ENTITY_PROXY_PHYSICS))
			{
				for (uint footIndex = 0; footIndex < 3; ++footIndex)
				{
					const Vec3& footPos = m_footColliderData.pos[footIndex];

					const Vec3 objPos = objectEntity->GetWorldPos();
					Vec3 pingerToObjDirXY = objPos - pingerEntPos;
					pingerToObjDirXY.z = 0.0f;
					pingerToObjDirXY.Normalize();

					physicalEntity->GetStatus(&dynamicsStatus);

					const Vec3& objVel = dynamicsStatus.v;
					const bool objectFlyingAwayFromFoot = objVel.GetLengthSquared() > square(2.8f) && (objVel.Dot(pingerToObjDirXY) > 0.0f);
					if (objectFlyingAwayFromFoot)
						continue;

					if (debug)
						persistentDebug->Begin("PingerCollision", false);

					AABB objectBoundingBox;
					objectEntity->GetWorldBounds(objectBoundingBox);

					if (objectBoundingBox.IsOverlapSphereBounds(footPos, m_footRadius))
					{
						if (debug)
							persistentDebug->AddSphere(footPos, m_footRadius, Col_Red, 3.0f);

						Vec3 impulseDir;
						if (objectIsPlayer)
							impulseDir = (pingerToObjDirXY * 0.8f) + (Vec3Constants<float>::fVec3_OneZ * 0.2f);
						else
							impulseDir = (pingerToObjDirXY * 0.5f) + (Vec3Constants<float>::fVec3_OneZ * 0.5f);
						impulseDir.Normalize();

						const float mass = dynamicsStatus.mass;
						const float power = objectIsPlayer ? 3.0f : 7.0f;
						const Vec3 impulse = impulseDir * mass * power;
						physicsProxy->AddImpulse(-1, objPos - pingerToObjDirXY, impulse, true, 1.0f);
					}
					else if (debug)
					{
						persistentDebug->AddSphere(footPos, m_footRadius, Col_Green, 0.1f);
					}
				}
			}
		}
	}
}

void CPingerFootCollisions::SetFootRadius(float footRadius)
{
	m_footRadius = footRadius;
}