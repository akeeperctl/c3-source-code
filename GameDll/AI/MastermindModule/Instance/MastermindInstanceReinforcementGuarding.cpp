// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance - Reinforcement Guarding.
// ====
// ==== A support class that is used to make reinforcements guard the 
// ==== Mastermind (protect him that evil player dude!)
// ====
//


#include "StdAfx.h"

#include "MastermindInstanceReinforcementGuarding.h"

#include "../../Agent.h"

#include "MastermindInstance.h"


namespace Mastermind
{	


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstanceReinforcementGuarding -- ModuleInstanceReinforcementGuarding --
//
// ============================================================================
// ============================================================================
// ============================================================================


ModuleInstanceReinforcementGuarding::ModuleInstanceReinforcementGuarding() :
	m_OwnerInstance(NULL)
	, m_BuffableCandidatesInFrontSignalledFlag(false)
	, m_BuffedEntitiesInFrontSignalledFlag(false)
	, m_ForcedIntoFormationEntityID((EntityId)0)
{
}


// ============================================================================
//	Setup the reinforcement guarding controller.
//
//	In,out:		Pointer to the owner instance in which this object is stored
//				(NULL is invalid!)
//
void ModuleInstanceReinforcementGuarding::Setup(MastermindModuleInstance* ownerInstance)
{
	assert(ownerInstance != NULL);
	m_OwnerInstance = ownerInstance;
}


void ModuleInstanceReinforcementGuarding::Serialize(TSerialize ser)
{
	ser.BeginGroup("ModuleInstanceBuffing");

	ser.Value("BuffableCandidatesInFrontSignalledFlag", m_BuffableCandidatesInFrontSignalledFlag);
	ser.Value("BuffedEntitiesInFrontSignalledFlag", m_BuffedEntitiesInFrontSignalledFlag);
	ser.Value("ForcedIntoFormationEntityID", m_ForcedIntoFormationEntityID);
	//<<< spruit

	ser.EndGroup();
}


// ============================================================================
//	Update the controller.
//
void ModuleInstanceReinforcementGuarding::Update()
{
	TrackBuffableCandidatesInFrontOfMastermind();
	TrackBuffedEntitiesInFrontOfMastermind();
	TrackBuffedEntityOccludingMastermind();
}


// ============================================================================
//	Query if an entity has taken up a valid position to 'guard' the Mastermind.
//
//	In:		The entity ID (0 will abort!)
//
//	Returns:	True if a valid position; otherwise false.
//
bool ModuleInstanceReinforcementGuarding::IsValidReinforcementEntityGuardPosition(
	const EntityId entityID) const
{
	Agent agent(entityID);
	if (!agent.IsValid())
	{
		assert(false);
		return false;
	}

	IAIObject* attentionTarget = GetReinforcementAttentionTarget(agent);
	if (attentionTarget == NULL)
	{	// Return false here so that entity keeps looking for the best
		// guarding position as soon as the player is revealed again.
		return false;
	}

	// Keep the entity positioned between him and his attention target.
	const IEntity* mastermindEntity = m_OwnerInstance->GetEntity();
	if (mastermindEntity == NULL)
	{
		assert(false);
		return false;
	}

	// Make sure the angle is not too big.
	const Vec3& mastermindWorldPos = mastermindEntity->GetWorldPos();
	Vec3 mastermindToEntityVec = agent.GetPos() - mastermindWorldPos;
	mastermindToEntityVec.z = 0.0f; // (Project into XZ plane).
	Vec3 mastermindToAttentionTargetVec = attentionTarget->GetPos() - mastermindWorldPos;
	mastermindToAttentionTargetVec.z = 0.0f; // (Project into XZ plane).
	const float cosAngle = mastermindToEntityVec.Dot(mastermindToAttentionTargetVec);
	//<<< spruit
	if (cosAngle < 0.0f)
	{
		return false;
	}

	// And make sure the agent is not too close to the Mastermind (keep him
	// out of the way a bit so that the Mastermind can move around more
	// easily).
	const float distanceSq = mastermindToEntityVec.GetLengthSquared2D();
	if (distanceSq > (3.0f * 3.0f))
	{
		return false;
	}

	return true;
}


// ============================================================================
//	Retrieve the position for a reinforcement entity to guard the Mastermind at.
//
//	In:		The ID of the guarding entity (0 will abort!)
//	Out:	Return-value: the guarding position in world-space (NULL is invalid!)
//
//	Returns:	True if a guarding position was returned; otherwise false.
//
bool ModuleInstanceReinforcementGuarding::RetrieveGuardPositionForEntity(
	const EntityId guardingEntityID, Vec3* guardingWorldPos) const
{
	if (guardingWorldPos == NULL)
	{
		assert(false);
		return false;
	}

	Agent agent(guardingEntityID);
	if (!agent.IsValid())
	{
		assert(false);
		return false;
	}

	assert(m_OwnerInstance != NULL);
	const IEntity* entity = m_OwnerInstance->GetEntity();
	assert(entity != NULL);

	const float minOffsetDistance = m_OwnerInstance->GetConfig().m_ReinforcementPosMinOffset;
	const float maxOffsetDistance = m_OwnerInstance->GetConfig().m_ReinforcementPosMaxOffset;

	const Vec3& forwardNormal = entity->GetForwardDir();

	const Vec3 vectorFromMastermindToGuardian = agent.GetEntityPos() - entity->GetWorldPos();
	float offset = forwardNormal.Dot(vectorFromMastermindToGuardian);
	if (offset < minOffsetDistance)
	{
		offset = minOffsetDistance;
	}
	else if (offset > maxOffsetDistance)
	{
		offset = maxOffsetDistance;
	}

	const Vec3 formationPivotWorldPos = entity->GetWorldPos() + (forwardNormal * offset);

	// Ugly way to do this, but it should suffice for now because the guarding will only
	// be performed while there is no buffing (which is rare).
	// Basically we use the index of an entity into the array of buffable entity IDs as a 
	// 'slot index' in a simple wall formation.
	const int slotIndex = GetBuffableEntityIndex(guardingEntityID);
	if (slotIndex < 0)
	{
		return false;
	}

	if (slotIndex == 0)
	{
		*guardingWorldPos = formationPivotWorldPos;
	}
	else
	{
		const Vec3 upNormal(0.0f, 0.0f, 1.0f);
		Vec3 rightNormal = forwardNormal.Cross(upNormal);
		if (rightNormal.NormalizeSafe() <= 0.0f)
		{
			return false;
		}

		const int offCenterSlotIndex = slotIndex - 1;
		const int sideSlotIndex = offCenterSlotIndex >> 1;
		const float sideFactor = ((offCenterSlotIndex & 1) != 0) ? +1.0f : -1.0f;

		*guardingWorldPos = formationPivotWorldPos + (rightNormal * sideFactor * g_MastermindGuardingSpacing);
	}

	// IPersistantDebug* debugRenderer = gEnv->pGame->GetIGameFramework()->GetIPersistantDebug();
	// assert(debugRenderer != NULL);
	// debugRenderer->Begin("MastermindModuleInstanceDebugGraphics", false);
	// debugRenderer->AddSphere(*guardingWorldPos, 1.0f, Col_Red, 1.0f);
	
	return true;
}


// ============================================================================
//	Get the attention target for a reinforcement agent.
//
//	In:		The reinforcement agent.
//
//	Returns:	The attention target (or NULL if none could be obtained).
//
IAIObject* ModuleInstanceReinforcementGuarding::GetReinforcementAttentionTarget(Agent& agent) const
{
	IAIObject* attentionTarget = agent.GetAttentionTarget();
	if (attentionTarget != NULL)
	{
		return attentionTarget;
	}

	// This can happen when the reinforcement got spawned at some position where he could
	// not immediately see the player for example. Just rely on the Mastermind itself
	// to provide an attention target.
	Agent ownerAgent(m_OwnerInstance->GetEntity());
	return ownerAgent.GetAttentionTarget();
}


// ============================================================================
//	Signal to the Mastermind behavior tree if enough buffable candidatea are
//	in front of him.
//
void ModuleInstanceReinforcementGuarding::TrackBuffableCandidatesInFrontOfMastermind()
{	
	assert(m_OwnerInstance != NULL);
	const int maxCount = (int)m_OwnerInstance->GetBuffingController().GetBuffableEntityIDs().size();

	bool enoughInFrontFlag = false;
	if (maxCount > 0)
	{
		const int inFrontCount = CountBuffableCandidatesInFrontOfMastermind();

		assert(m_OwnerInstance != NULL);
		// (Round upwards so that a non 0 threshold will remain none 0!)
		const int threshold = (int)ceil_tpl((float)maxCount * m_OwnerInstance->GetConfig().m_StartBuffingCandidatesInFrontThreshold);
		enoughInFrontFlag = (inFrontCount >= threshold);
	}

	if (m_BuffableCandidatesInFrontSignalledFlag != enoughInFrontFlag)
	{
		if (enoughInFrontFlag)
		{
			m_OwnerInstance->SendSignalForced(g_MastermindBuffingEnoughCandidatesInFrontSignal);
		}
		else
		{
			m_OwnerInstance->SendSignalForced(g_MastermindBuffingNotEnoughCandidatesInFrontSignal);
		}
		m_BuffableCandidatesInFrontSignalledFlag = enoughInFrontFlag;
	}
}


// ============================================================================
//	Count the number of buffable candidate entities in front of the Mastermind.
//
//	Returns:	The number of buffable candidate entities in front of the 
//              Mastermind (>= 0).
//
int ModuleInstanceReinforcementGuarding::CountBuffableCandidatesInFrontOfMastermind() const
{
	assert(m_OwnerInstance != NULL);
	const IEntity* ownerEntity = m_OwnerInstance->GetEntity();
	assert(ownerEntity != NULL);	
	const Vec3& forwardNormal = ownerEntity->GetWorldTM().GetColumn1();
	const Vec3 planePos = ownerEntity->GetWorldPos() + (forwardNormal * m_OwnerInstance->GetConfig().m_BuffableCandidatesInFrontOffset);
	Plane plane = Plane::CreatePlane(forwardNormal, planePos);

	int count = 0;
	IEntity* entity;
	const BuffableEntities& buffableEntityIDs = m_OwnerInstance->GetBuffingController().GetBuffableEntityIDs();
	BuffableEntities::const_iterator iter;
	BuffableEntities::const_iterator endIter = buffableEntityIDs.end();
	for (iter = buffableEntityIDs.begin() ; iter != endIter ; ++iter)
	{
		entity = gEnv->pEntitySystem->GetEntity(*iter);
		if (entity != NULL)
		{
			if (plane.DistFromPlane(entity->GetWorldPos()) >= 0.0f)
			{
				count++;
			}
		}
	}

	return count;
}


// ============================================================================
//	Signal to the Mastermind behavior tree if enough buffed entities are
//	in front of him.
//
void ModuleInstanceReinforcementGuarding::TrackBuffedEntitiesInFrontOfMastermind()
{
	assert(m_OwnerInstance != NULL);
	const int maxCount = (int)m_OwnerInstance->GetBuffingController().GetBuffedEntityIDs().size();

	bool enoughInFrontFlag = false;
	if (maxCount > 0)
	{
		const int inFrontCount = CountBuffedEntitiesInFrontOfMastermind();

		assert(m_OwnerInstance != NULL);
		// (Round upwards so that a non 0 threshold will remain none 0!)
		const int threshold = (int)ceil_tpl((float)maxCount * m_OwnerInstance->GetConfig().m_FollowBuffedTargetsInFrontThreshold);
		enoughInFrontFlag = (inFrontCount >= threshold);
	}

	if (m_BuffedEntitiesInFrontSignalledFlag != enoughInFrontFlag)
	{
		if (enoughInFrontFlag)
		{
			m_OwnerInstance->SendSignalForced(g_MastermindBuffingEnoughEntitiesInFrontSignal);
		}
		else
		{
			m_OwnerInstance->SendSignalForced(g_MastermindBuffingNotEnoughEntitiesInFrontSignal);
		}
		m_BuffedEntitiesInFrontSignalledFlag = enoughInFrontFlag;
	}
}


// ============================================================================
//	Count the number of buffed entities in front of the Mastermind.
//
//	Returns:	The number of buffed entities in front of the Mastermind (>= 0).
//
int ModuleInstanceReinforcementGuarding::CountBuffedEntitiesInFrontOfMastermind() const
{
	assert(m_OwnerInstance != NULL);
	const IEntity* ownerEntity = m_OwnerInstance->GetEntity();
	assert(ownerEntity != NULL);	
	const Vec3& forwardNormal = ownerEntity->GetWorldTM().GetColumn1();
	const Vec3 planePos = ownerEntity->GetWorldPos() + (forwardNormal * m_OwnerInstance->GetConfig().m_BuffedEntitiesInFrontOffset);	
	Plane plane = Plane::CreatePlane(forwardNormal, planePos);

	int count = 0;
	IEntity* entity;
	const BuffableEntities& buffableEntityIDs = m_OwnerInstance->GetBuffingController().GetBuffedEntityIDs();
	BuffableEntities::const_iterator iter;
	BuffableEntities::const_iterator endIter = buffableEntityIDs.end();
	for (iter = buffableEntityIDs.begin() ; iter != endIter ; ++iter)
	{
		entity = gEnv->pEntitySystem->GetEntity(*iter);
		if (entity != NULL)
		{
			if (plane.DistFromPlane(entity->GetWorldPos()) >= 0.0f)
			{
				count++;
			}
		}
	}

	return count;
}


// ============================================================================
//	Query if the Mastermind covered by any of the buffed entities.
//
//	With 'covered' we mean: if there are any buffed entities blocking a
//	direct line of sight from his attention target to him.
//
//	Returns:	True if the Mastermind is covered; otherwise false.
//
bool ModuleInstanceReinforcementGuarding::IsMastermindObscuredByBuffedEntities() const
{
	assert(m_OwnerInstance != NULL);
	const IAIObject* attentionTarget = m_OwnerInstance->GetAttentionTarget();
	if (attentionTarget == NULL)
	{	// If there is no attention target then the Mastermind is automatically
		// obscured because there is nobody to look at him.
		return true;
	}

	Vec3 towardsAttTargetNormal = attentionTarget->GetPos() - m_OwnerInstance->GetEntity()->GetWorldPos();
	towardsAttTargetNormal.z = 0.0f;
	if (towardsAttTargetNormal.NormalizeSafe() > 0.0f)
	{	
		// Check if the angle with any buffed entity is close enough to that of the normal
		// vector towards the attention target.
		const Vec3& mastermindPos = m_OwnerInstance->GetEntity()->GetWorldPos();
		float cosAngle;
		IEntity* entity;
		Vec3 towardsEntityNormal;
		const BuffableEntities& buffedEntityIDs = m_OwnerInstance->GetBuffingController().GetBuffedEntityIDs();
		BuffableEntities::const_iterator iter;
		BuffableEntities::const_iterator endIter = buffedEntityIDs.end();
		for (iter = buffedEntityIDs.begin() ; iter != endIter ; ++iter)
		{
			const EntityId entityID = *iter;
			entity = gEnv->pEntitySystem->GetEntity(entityID);
			if (entity != NULL)
			{
				towardsEntityNormal = entity->GetWorldPos() - mastermindPos;
				towardsEntityNormal.z = 0.0f;
				towardsEntityNormal.NormalizeSafe();
			
				cosAngle = towardsAttTargetNormal.Dot(towardsEntityNormal);

				//<<<< spruit
				if (cosAngle >= 0.5f)
				{
					return true;
				}
			}
		}
	}
	// Else if the attention target is right on top of the Mastermind then nothing 
	// can be obscuring it.

	return false;
}



//<<< spruit
void ModuleInstanceReinforcementGuarding::TrackBuffedEntityOccludingMastermind()
{		
	if (m_ForcedIntoFormationEntityID != (EntityId)0)
	{
		Agent agent(m_ForcedIntoFormationEntityID);
		bool releaseFlag = false;
		if (!agent.IsValid() || agent.IsDead())
		{
			releaseFlag = true;
		}
		//<<< spruit check if buffed
		if (releaseFlag)
		{
			ReleaseForcedIntoGuardPosEntity();
		}		
	}

	const bool hasEntityTryingToObscureFlag = (m_ForcedIntoFormationEntityID != (EntityId)0);
	const bool isObscuredFlag = IsMastermindObscuredByBuffedEntities();
	if (hasEntityTryingToObscureFlag != isObscuredFlag)
	{
		IEntity* entity = NULL;

		if (isObscuredFlag)
		{
			const EntityId entityID = m_OwnerInstance->GetBuffingController().GetClosestBuffedEntityID();
			if (entityID != (EntityId)0)
			{
				m_ForcedIntoFormationEntityID = entityID;
				Agent agent(entityID);
				//<<< spruit
				agent.SetSignal(AISIGNAL_DEFAULT, "OnForcedIntoMastermindGuardPos");
			}
		}
		else
		{
			ReleaseForcedIntoGuardPosEntity();
		}
	}
}


void ModuleInstanceReinforcementGuarding::ReleaseForcedIntoGuardPosEntity()
{
	if (m_ForcedIntoFormationEntityID != (EntityId)0)
	{
		return;
	}

	Agent agent(m_ForcedIntoFormationEntityID);
	if (agent.IsValid())
	{
		//<<<< spruit
		agent.SetSignal(AISIGNAL_DEFAULT, "OnReleaseFromMastermindGuardPos");
	}

	m_ForcedIntoFormationEntityID = (EntityId)0;
}


// ============================================================================
//	Get the index of a buffable entity.
//
//	In:		The entity ID (0 will abort!)
//
//	Returns:	The index of the entity ID in the array of buffable entities or
//				-1 if it could not be found.
//
int ModuleInstanceReinforcementGuarding::GetBuffableEntityIndex(const EntityId entityID) const
{
	IF_UNLIKELY (entityID == (EntityId)0)
	{
		return -1;
	}

	assert(m_OwnerInstance != NULL);
	const BuffableEntities& buffableEntities = m_OwnerInstance->GetBuffingController().GetBuffableEntityIDs();
	const int maxCount = (int)m_OwnerInstance->GetBuffingController().GetBuffableEntityIDs().size();
	for (int index = 0 ; index < maxCount ; index++)
	{
		if (buffableEntities[index] == entityID)
		{
			return index;
		}
	}

	return -1;
}


} // namespace Mastermind