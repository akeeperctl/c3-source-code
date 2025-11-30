// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance - Buffing
// ====
// ==== This system is used by the Mastermind to buff reinforcement troops.
// ====
//


#include "StdAfx.h"

#include "MastermindInstanceBuffing.h"

#include "../MastermindConfig.h"

#include "Cry_GeoDistance.h"

#include "../../Agent.h"
#include "../../GameAIEnv.h"
#include "GameCVars.h"

#include "MastermindInstance.h"

#include "MastermindInstanceSupport.h"

#include "../Module/MastermindModule.h"


namespace Mastermind
{


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- Settings -- Settings -- Settings -- Settings -- Settings -- Settings --
//
// ============================================================================
// ============================================================================
// ============================================================================


// DEPRECATED!

// Debug color used during buffing.
static const ColorF g_HuskBuffingDebugColor = Col_Green;

// The duration of the charge-up debug visualization (>= 0.0f) (in seconds).
static const float g_DebugChargeUpDuration = 2.2f;

// The duration of the charge hold debug visualization (>= 0.0f) (in seconds).
static const float g_DebugChargeHoldDuration = 0.5f;

// The radius of the sphere that is used to visualize the charge-up on the 
// Mastermind (>= 0.0f) (in meters).
static const float g_DebugMastermindChargeSphereRadius = 2.0f;

// The speed of the debug visualization of the buff (>= 0.0f) (in meters / seconds).
static const float g_DebugBuffTravelSpeed = 20.0f;

// The duration of the impact debug visualization (>= 0.0f) (in seconds).
static const float g_DebugImpactDuration = 1.5f;

// The radius of the debug sphere we render for debugging (>= 0.0f) (in meters).
static const float g_DebugSphereRadius = 1.0f;


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstanceBuffing -- ModuleInstanceBuffing -- ModuleInstanceBuffing --
//
// ============================================================================
// ============================================================================
// ============================================================================



ModuleInstanceBuffing::ModuleInstanceBuffing() :
	m_OwnerInstance(NULL)	
	, m_BuffingState(BuffingStateUndefined)
	, m_BuffingStateTime(-1.0f)	
	, m_BuffableEntityIDs()
	, m_BuffedEntityIDs()	
	, m_MastermindChargeUpEffect()
	, m_MastermindHandChargeUpEffects()
	, m_BuffLinkedEffects()
	, m_MastermindHandBuffEffects()
	, m_LastRandomBuffableEntityID((EntityId)0)
{
}


ModuleInstanceBuffing::~ModuleInstanceBuffing()
{
	// Safety code.
	RemoveBuffFromAllEntities();	
	PurgeAllEffects();
}


// ============================================================================
//	Setup the buffing controller.
//
//	In,out:		Pointer to the owner instance in which this object is stored
//				(NULL is invalid!)
//
void ModuleInstanceBuffing::Setup(MastermindModuleInstance* ownerInstance)
{
	assert(ownerInstance != NULL);
	m_OwnerInstance = ownerInstance;

	const MastermindModuleInstanceConfig& config = ownerInstance->GetConfig();

	int index;

	m_MastermindChargeUpEffect.SetParticleEffectName(config.m_EffectNameChargingUpBuff);
	for (index = 0 ; index < MastermindHandIndex_TotalAmount ; index++)
	{
		m_MastermindHandChargeUpEffects[index].SetParticleEffectName(config.m_EffectNameChargingUpBuffHands);
		m_MastermindHandBuffEffects[index].SetParticleEffectName(config.m_EffectNameCastingHands);
	}
	for (index = 0 ; index < g_MastermindMaxBuffableTargetsAmount ; index++)
	{
#if !defined(MASTERMIND_USE_LIGHTNING_ARCS_FOR_LINK_EFFECT)
		m_BuffLinkedEffects[index].SetParticleEffectName(config.m_LightningEffectCastingBetweenHandsAndBuffedEntities.m_EffectName);
#else
		m_BuffLinkedEffects[index].SetLightningEffect(&config.m_LightningEffectCastingBetweenHandsAndBuffedEntities);
#endif
	}

	SetBuffingState(BuffingStateIdle);
}


// ============================================================================
//	The module instance in being destroyed.
//
void ModuleInstanceBuffing::Destroy()
{
	RemoveBuffFromAllEntities();
	PurgeAllEffects();
}


void ModuleInstanceBuffing::Serialize(TSerialize ser)
{
	ser.BeginGroup("MastermindModuleInstanceDirectedEMP");
	
	ser.EnumValue("BuffingState", m_BuffingState, BuffingStateUndefined, BuffingStateLast);
	ser.Value("BuffingStateTime", m_BuffingStateTime);
	//<<< spruit
		
	ser.EndGroup();
}


// ============================================================================
//	Progress the buffing module.
//
//	In:		The amount of time that has passed since the last update
//			(>= 0.0f) (in seconds).
//
void ModuleInstanceBuffing::Progress(const float frameTime)
{	
	RefreshBuffableTargetsList();

	ProgressBuffingState(frameTime);
}


// ============================================================================
//	Start the buffing sequence by charging up.
//
void ModuleInstanceBuffing::StartChargingUpBuff()
{	
	SetBuffingState(BuffingStateChargeUp);
}


// ============================================================================
//	Begin applying a charged up buff.
//
void ModuleInstanceBuffing::ApplyChargedUpBuff()
{	
	assert(m_BuffingState == BuffingStateChargeUp);
	if (m_BuffingState == BuffingStateChargeUp)
	{
		SetBuffingState(BuffingStateCasting);
	}
}


// ============================================================================
//	Stop the buffing sequence.
//
void ModuleInstanceBuffing::StopBuffing()
{
	SetBuffingState(BuffingStateIdle);
}


// ============================================================================
//	Query if we are currently in the process of buffing a target.
//
//	Returns:	True if we are anywhere in the buffing animation sequence; 
//				otherwise false.
//
bool ModuleInstanceBuffing::IsBuffing() const
{
	switch (m_BuffingState)
	{
	case BuffingStateUndefined:
	case BuffingStateIdle:
		return false;

	case BuffingStateChargeUp:
	case BuffingStateCasting:
		return true;
	
	default:
		break;
	}

	// We should never get here!
	assert(false);
	return false;
}


// ============================================================================
//	Query if we are currently actually applying the buff on the target.
//
//	Returns:	True if we are applying the buff; otherwise false.
//
bool ModuleInstanceBuffing::IsApplyingBuff() const
{
	switch (m_BuffingState)
	{
	case BuffingStateUndefined:
	case BuffingStateIdle:		
	case BuffingStateChargeUp:
		return false;

	case BuffingStateCasting:
		return true;

	default:
		break;
	}

	// We should never get here!
	assert(false);
	return false;
}


// ============================================================================
//	Query if we are currently charging up the buff.
//
//	Returns:	True if charging up the buff; otherwise false.
//
bool ModuleInstanceBuffing::IsCharging() const
{
	switch (m_BuffingState)
	{
	case BuffingStateUndefined:
	default:
		break;

	case BuffingStateIdle:		
		return false;

	case BuffingStateChargeUp:
		return true;

	case BuffingStateCasting:
		return false;
	}

	// We should never get here!
	assert(false);
	return false;
}


// ============================================================================
//	Query if any buffing candidates are available.
//
//	Returns:	True if there are buffing candidates; otherwise false.
//
bool ModuleInstanceBuffing::AreCandidatesAvailable() const
{
	return !m_BuffableEntityIDs.empty();
}


// ============================================================================
//	Query if an entity is buffable.
//
//	In:		The ID of the target entity (and invalid ID will abort!)
//
//	Returns:	True if the target is buffbale; otherwise false.
//
bool ModuleInstanceBuffing::IsEntityBuffable(const EntityId entityID) const
{
	IEntity* entity = gEnv->pEntitySystem->GetEntity(entityID);
	if (entity == NULL)
	{
		return false;
	}

	Agent agent(entity);
	if (!agent.IsValid())
	{
		return false;
	}
	if (!agent.IsEnabled())
	{
		return false;
	}
	if (agent.IsHidden())
	{
		return false;
	}
	if (agent.IsDead())
	{
		return false;
	}

	if (agent.IsHostile(m_OwnerInstance->GetEntityID()))
	{
		return false;
	}

	if (m_OwnerInstance->GetEntityID() == entityID)
	{	// Never pick the myself!
		return false;
	}

	if (m_OwnerInstance->IsHuskRegisteredAsSlave(entityID))
	{	// Never pick any of the Husks slaves.
		return false;
	}

	//<<< spruit add more checks:
	// - if the target does not already have a buff
	// - if the target is the right type for the current buff.

	return true;
}


// ============================================================================
//	Query if an entity is in within buffing range.
//
//	In:		The entity ID (0 will abort!).
//
//	Returns:	True if the entity is within buffing range; otherwise false.
//
bool ModuleInstanceBuffing::IsEntityInRange(const EntityId entityID) const
{
	IEntity* entity = gEnv->pEntitySystem->GetEntity(entityID);
	if (entity == NULL)
	{
		return false;
	}

	const Vec3& ownerPos = m_OwnerInstance->GetEntity()->GetWorldPos();
	const float distanceSq = Distance::Point_PointSq(ownerPos, entity->GetWorldPos());
	const float maxBuffDistance = m_OwnerInstance->GetConfig().m_BuffDistance;
	if (distanceSq > (maxBuffDistance * maxBuffDistance))
	{
		return false;
	}

	return true;
}


// ============================================================================
//	Is retargeting allowed.
//
//	Returns:	True if retargeting is allowed; otherwise false.
//
bool ModuleInstanceBuffing::IsRetargetingAllowed() const
{
	// Because we now target everything we can always retarget.
	return true;
}


// ============================================================================
//	Get the ID of the closest buffed entity.
//
//	Returns:	The entity ID or 0 if none could be obtained.
//
EntityId ModuleInstanceBuffing::GetClosestBuffedEntityID() const
{
	assert(m_OwnerInstance != NULL);
	const Vec3& ownerPos = m_OwnerInstance->GetEntity()->GetWorldPos();

	float distanceSq;
	float closestDistanceSq = -1.0f;
	EntityId entityID;
	EntityId closestEntityID = (EntityId)0;
	const IEntity* entity;
	BuffableEntities::const_iterator iter;
	BuffableEntities::const_iterator endIter = m_BuffedEntityIDs.end();
	for (iter = m_BuffedEntityIDs.begin() ; iter != endIter ; ++iter)
	{
		entityID = *iter;
		entity = gEnv->pEntitySystem->GetEntity(entityID);
		if (entity != NULL)
		{
			distanceSq = Distance::Point_PointSq(ownerPos, entity->GetWorldPos());
			if ((entityID == (EntityId)0) || (distanceSq < closestDistanceSq))
			{
				closestDistanceSq = distanceSq;
				closestEntityID = entityID;
			}
		}
	}
	return closestEntityID;	
}


// ============================================================================
//	Get random buffing candidate entity ID.
//
//	This function will try to prevent to generate the same entity ID as the 
//	last time.
//
//	Returns:	The entity ID of the candidate entity or 0 if none could be
//				selected.
EntityId ModuleInstanceBuffing::GetRandomBuffingCandidateEntity()
{
	const EntityId entityID = GetRandomBuffingCandidateEntityHelper();
	m_LastRandomBuffableEntityID = entityID;
	return entityID;
}


// ============================================================================
//	Refresh the list of buffable entities.
//
//	Returns:	The amount of entries in the updated list (>= 0).
//
size_t ModuleInstanceBuffing::RefreshBuffableTargetsList()
{
	m_BuffableEntityIDs.clear();

	const BuffableEntityIDs& entityIDs = gGameAIEnv.mastermindModule->GetBuffableCandidates();

	EntityId candidateEntityID;
	BuffableEntityIDs::const_iterator candidateIter;
	BuffableEntityIDs::const_iterator candidateIterEnd = entityIDs.end();
	for (candidateIter = entityIDs.begin() ; candidateIter != candidateIterEnd ; ++candidateIter)
	{
		candidateEntityID = *candidateIter;
		if (IsEntityBuffable(candidateEntityID))
		{
			if (IsEntityInRange(candidateEntityID))
			{
				m_BuffableEntityIDs.push_back(candidateEntityID);
				if (m_BuffableEntityIDs.size() == g_MastermindMaxBuffableTargetsAmount)
				{
					break;
				}
			}
		}
	}

	return m_BuffableEntityIDs.size();
}


// ============================================================================
//	Set the current buffing state.
//
//	In:		The new state ID (BuffingStateUndefined is invalid!0.
//
void ModuleInstanceBuffing::SetBuffingState(const BuffingState newState)
{
	if (m_BuffingState == newState)
	{
		return;
	}

	switch (m_BuffingState)
	{
	case BuffingStateUndefined:
		break;

	case BuffingStateIdle:
		break;

	case BuffingStateChargeUp:
		StopChargeUpEffects();
		break;

	case BuffingStateCasting:
		RemoveBuffFromAllEntities();
		StopBuffingEffects();
		break;

	default:
		// We should never get here!
		assert(false);
		break;
	}

	const float now = gEnv->pTimer->GetCurrTime();

	m_BuffingState = newState;
	switch (newState)
	{
	case BuffingStateIdle:
		// Make sure no effects will be played.
		StopAllEffects();
		break;

	case BuffingStateChargeUp:
	case BuffingStateCasting:
		break;

	case BuffingStateUndefined:
	default:
		// We should never get here!
		assert(false);
		break;
	}
}


// ============================================================================
//	Progress the current buffing state.
//
//	In:		The amount of time that has passed since the last update (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceBuffing::ProgressBuffingState(const float frameTime)
{
	const float now = gEnv->pTimer->GetCurrTime();

	switch (m_BuffingState)
	{
	case BuffingStateUndefined:
	default:
		// We should never get here!
		assert(false);
		break;

	case BuffingStateIdle:
		break;

	case BuffingStateChargeUp:
		ProgressBuffingStateChargeUp(frameTime);
		break;

	case BuffingStateCasting:
		ProgressBuffingStateCasting(frameTime);
		break;
	}
}


// ============================================================================
//	Progress buffing state: Charge Up.
//
//	In:		The amount of time that has passed since the last update (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceBuffing::ProgressBuffingStateChargeUp(const float frameTime)
{
	PlayChargeUpEffects();
}


// ============================================================================
//	Progress buffing state: Casting.
//
//	In:		How much time has passed since the last update (>= 0.0f) (in seconds).
//
void ModuleInstanceBuffing::ProgressBuffingStateCasting(const float frameTime)
{
	EntityId entityID;
	
	// Remove buffs from entities that are no longer candidates.
	BuffableEntities::const_iterator buffedIter;
	BuffableEntities::const_iterator buffedIterEnd = m_BuffedEntityIDs.end();
	for (buffedIter = m_BuffedEntityIDs.begin() ; buffedIter != buffedIterEnd ; ++buffedIter)
	{
		entityID = *buffedIter;
		if (std::find(m_BuffableEntityIDs.begin(), m_BuffableEntityIDs.end(), entityID) == m_BuffableEntityIDs.end())
		{
			RemoveBuffFromEntity(entityID);
		}
	}

	// Apply buffs on new candidates.
	BuffableEntities::const_iterator candidateIter;
	BuffableEntities::const_iterator candidateIterEnd = m_BuffableEntityIDs.end();
	for (candidateIter = m_BuffableEntityIDs.begin() ; candidateIter != candidateIterEnd ; ++candidateIter)
	{
		entityID = *candidateIter;
		if (!IsEntityBuffed(entityID))
		{
			ApplyBuffOntoEntity(entityID);
		}
	}

	PlayBuffingEffects();
}


// ============================================================================
//	Query if a buff has been applied on an entity.
//
//	In:		The entity ID (0 will abort!)
//
//	Returns:	True if a buff has been applied on the entity; otherwise false.
//
bool ModuleInstanceBuffing::IsEntityBuffed(const EntityId entityID) const
{
	return (std::find(m_BuffedEntityIDs.begin(), m_BuffedEntityIDs.end(), entityID) != m_BuffedEntityIDs.end());
}


// ============================================================================
//	Apply a buff on an entity.
//
//	In:	The entity ID (0 is invalid!)
//
void ModuleInstanceBuffing::ApplyBuffOntoEntity(const EntityId entityID)
{
	Agent agent(entityID);
	if (!agent.IsValid())
	{
		assert(false);
		return;
	}

	assert(!IsEntityBuffed(entityID));

	m_BuffedEntityIDs.push_back(entityID);

	agent.SetSignal(AISIGNAL_DEFAULT, "OnBuffReceived");
}


// ============================================================================
//	Remove a buff from an entity.
//
//	In:	The entity ID (0 is invalid!)
//
void ModuleInstanceBuffing::RemoveBuffFromEntity(const EntityId entityID)
{
	Agent agent(entityID);
	if (agent.IsValid())
	{
		agent.SetSignal(AISIGNAL_DEFAULT, "OnBuffRemoved");
	}

	assert(IsEntityBuffed(entityID));

	BuffableEntities::iterator iter = std::find(m_BuffedEntityIDs.begin(), m_BuffedEntityIDs.end(), entityID);
	m_BuffedEntityIDs.removeAt(static_cast<uint32>(iter - m_BuffedEntityIDs.begin())); 
}


// ============================================================================
//	Remove buffs from all entities.
//
void ModuleInstanceBuffing::RemoveBuffFromAllEntities()
{
	// Remove in backwards order to make this safe.
	while (!m_BuffedEntityIDs.empty())
	{
		RemoveBuffFromEntity(m_BuffedEntityIDs.back());
	}
}


// ============================================================================
//	Helper:	Get random buffing candidate entity ID.
//
//	This function will try to prevent to generate the same entity ID as the 
//	last time.
//
//	Returns:	The entity ID of the candidate entity or 0 if none could be
//				selected.
EntityId ModuleInstanceBuffing::GetRandomBuffingCandidateEntityHelper() const
{
	const uint candidatesAmount = (uint)m_BuffableEntityIDs.size();
	if (candidatesAmount == 0)
	{
		return (EntityId)0;
	}

	uint randomIndex = Random(candidatesAmount);
	const EntityId candidateEntityID = m_BuffableEntityIDs[randomIndex];
	if (candidateEntityID != m_LastRandomBuffableEntityID)
	{
		return candidateEntityID;
	}

	// Not completely random but good enough.
	randomIndex++;
	if (randomIndex >= candidatesAmount)
	{
		return m_BuffableEntityIDs[0];
	}
	return m_BuffableEntityIDs[randomIndex];
}


// ============================================================================
//	Play all the charge up effects.
//
void ModuleInstanceBuffing::PlayChargeUpEffects()
{
	assert(m_OwnerInstance != NULL);
	const IEntity* entity = m_OwnerInstance->GetEntity();
	assert(entity != NULL);

	m_MastermindChargeUpEffect.SetPosition(entity->GetWorldPos());

	ModuleInstanceHandsInfo handsInfo;
	m_OwnerInstance->RetrieveMastermindHandsInfo(&handsInfo);	
	for (int handIndex = 0 ; handIndex <= MastermindHandIndex_UpperLeft ; handIndex++)
	{
		m_MastermindHandChargeUpEffects[handIndex].SetPosition(handsInfo.m_HandPos[handIndex]);
	}
}


// ============================================================================
//	Play all the buffing effects.
//
void ModuleInstanceBuffing::PlayBuffingEffects()
{
	ModuleInstanceHandsInfo handsInfo;
	m_OwnerInstance->RetrieveMastermindHandsInfo(&handsInfo);

	for (int handIndex = 0 ; handIndex <= MastermindHandIndex_UpperLeft ; handIndex++)
	{
		m_MastermindHandBuffEffects[handIndex].SetPosition(handsInfo.m_HandPos[handIndex]);
	}

	// Remove effects of entities that no longer exist, or are no longer alive.
	EntityId entityID;
	IEntity* entity;
	bool disableFlag;
	int effectIndex;
	for (effectIndex = 0 ; effectIndex < g_MastermindMaxBuffableTargetsAmount ; effectIndex++)
	{
		MastermindInstanceHandToEntityLinkedEffect& effect = m_BuffLinkedEffects[effectIndex];
		entityID = effect.GetEntityID();
		if (entityID >= 0)
		{
			disableFlag = true;

			Agent agent(entityID);
			if (agent.IsValid())
			{
				if (!agent.IsDead() && !agent.IsHidden())
				{
					disableFlag = false;
				}
			}

			if (disableFlag)
			{
				effect.StopEmitter();
				effect.ResetEntityID();
			}
		}
	}

	// Then distribute the link effects towards the buffed entities in such a way that 
	// all the hands of the Mastermind are in use.
	DistributeBuffLinkedEffEctsAmongMastermindHands(handsInfo);

	// And then play/position all the effects.
	Vec3 buffTargetPos;
	for (effectIndex = 0 ; effectIndex < g_MastermindMaxBuffableTargetsAmount ; effectIndex++)
	{
		MastermindInstanceHandToEntityLinkedEffect& effect = m_BuffLinkedEffects[effectIndex];
		if (effect.IsUsed())
		{
			entityID = effect.GetEntityID();
			if (entityID >= 0)
			{
				entity = gEnv->pEntitySystem->GetEntity(entityID);
				assert(entity != NULL);
				if (RetrieveBuffTargetPos(entity, &buffTargetPos))
				{
					effect.BetweenPoints(handsInfo.m_HandPos[(int)effect.GetHandIndex()], buffTargetPos);
					effect.Update();
				}
			}
		}
	}
}


// ============================================================================
//	Distribute all buffed link effects amongst the Mastermind hands.
//
//	In:		The Mastermind hand information.
//
void ModuleInstanceBuffing::DistributeBuffLinkedEffEctsAmongMastermindHands(
	const ModuleInstanceHandsInfo& handsInfo)
{
	int linkedEntitiesCount;

	// Note: apply a bias to the upper hands because the beams from these will be more visible.
	AssignEntitiesToClosestUpperHands(handsInfo, &linkedEntitiesCount);
	
	// Make sure that both the upper hands are linked to an entity.
	if (linkedEntitiesCount > 1)
	{
		for (int handIndex = 0 ; handIndex <= MastermindHandIndex_UpperLeft ; handIndex++)
		{
			if (CountBuffLinkedEffectsForMastermindHand((MastermindHandIndex)handIndex) <= 0)
			{	// 'Steal' an entity from a hand that has multiple entities linked to it.
				const int reassignEffectIndex = FindStealableBuffLinkEffectForMastermindHand(handsInfo, (MastermindHandIndex)handIndex);
				if (reassignEffectIndex >= 0)
				{
					m_BuffLinkedEffects[reassignEffectIndex].SetHandIndex((MastermindHandIndex)handIndex);
				}
			}
		}
	}
	else if (linkedEntitiesCount == 1)
	{	// If there is only one, then connect it to both upper hands.
		if (CountBuffLinkedEffectsForMastermindHand(MastermindHandIndex_UpperLeft) <= 0)
		{
			const int otherHandEffectIndex = IndexOfLinkedEffectForHand(MastermindHandIndex_UpperRight);
			if (otherHandEffectIndex >= 0)
			{
				const EntityId otherHandEntityID = m_BuffLinkedEffects[otherHandEffectIndex].GetEntityID();

				const int newEffectIndex = IndexOfUnusedBuffLinkedEffect();
				if (newEffectIndex >= 0)
				{
					MastermindInstanceHandToEntityLinkedEffect& newEffect = m_BuffLinkedEffects[newEffectIndex];
					newEffect.SetHandIndex(MastermindHandIndex_UpperLeft);
					newEffect.SetEntityID(otherHandEntityID);
				}
			}
		}

		if (CountBuffLinkedEffectsForMastermindHand(MastermindHandIndex_UpperRight) <= 0)
		{
			const int otherHandEffectIndex = IndexOfLinkedEffectForHand(MastermindHandIndex_UpperLeft);
			if (otherHandEffectIndex >= 0)
			{
				const EntityId otherHandEntityID = m_BuffLinkedEffects[otherHandEffectIndex].GetEntityID();

				const int newEffectIndex = IndexOfUnusedBuffLinkedEffect();
				if (newEffectIndex >= 0)
				{
					MastermindInstanceHandToEntityLinkedEffect& newEffect = m_BuffLinkedEffects[newEffectIndex];
					newEffect.SetHandIndex(MastermindHandIndex_UpperRight);
					newEffect.SetEntityID(otherHandEntityID);
				}
			}
		}
	}
}


// ============================================================================
//	Assign entities to the closest Mastermind upper hands for buffing linked 
//	effects.
//
//	In:		The Mastermind hand information.
//	Out:	The amount of entities that were assigned (>= 0) (NULL is invalid!)
//
void ModuleInstanceBuffing::AssignEntitiesToClosestUpperHands(const ModuleInstanceHandsInfo& handsInfo, int* linkedEntitiesCount)
{
	assert(linkedEntitiesCount != NULL);

	int entityCount = 0;

	const IEntity* entity;
	BuffableEntities::const_iterator iter;
	BuffableEntities::const_iterator iterEnd = m_BuffedEntityIDs.end();
	for (iter = m_BuffedEntityIDs.begin() ; iter != iterEnd ; ++iter)
	{
		const EntityId entityID = *iter;

		entity = gEnv->pEntitySystem->GetEntity(entityID);
		if (entity != NULL)
		{
			entityCount++;

			const MastermindHandIndex closestHandIndex = handsInfo.FindClosestUpperHand(entity->GetWorldPos());

			// Find the effect that was already assigned to this entity or find a new one if needed.
			int effectIndex = IndexOfBuffLinkedEffectForEntityID(entityID);
			if (effectIndex < 0)
			{
				effectIndex = IndexOfUnusedBuffLinkedEffect();
				CRY_ASSERT_MESSAGE((effectIndex >= 0), "Not enough buffing effects available (too many entities!)");
				if (effectIndex >= 0)
				{	// Assign this unused entry to this entity.
					m_BuffLinkedEffects[effectIndex].SetEntityID(entityID);
				}
			}
			
			// Link the effect with the closest hand.
			if (effectIndex >= 0)
			{
				m_BuffLinkedEffects[effectIndex].SetHandIndex(closestHandIndex);
			}
		}		
	}

	*linkedEntitiesCount = entityCount;
}


// ============================================================================
//	Find a buffed linked effect that we could re-assign safely to an other hand
//	without 'stealing' too much from existing hands.
//
//	In:		The Mastermind hands information.
//	In:		The Mastermind hand index to find a link for 
//          (MastermindHandIndex_Invalid is not allowed!)
//
//	Returns:	The buffing linked effect index that we could re-assign
//				to the hand or -1 if none.
//
int ModuleInstanceBuffing::FindStealableBuffLinkEffectForMastermindHand(
	const ModuleInstanceHandsInfo& handsInfo, const MastermindHandIndex stealingHandIndex) const
{
	assert(stealingHandIndex != MastermindHandIndex_Invalid);

	float entityDistanceSq;
	const IEntity* entity;

	const Vec3& stealingHandPos = handsInfo.m_HandPos[stealingHandIndex];

	float closestEntityDistanceSq;
	int closestEffectIndex = -1;

	int effectIndex;	
	for (effectIndex = 0 ; effectIndex < g_MastermindMaxBuffableTargetsAmount; effectIndex++)
	{
		const MastermindInstanceHandToEntityLinkedEffect& effect = m_BuffLinkedEffects[effectIndex];

		const MastermindHandIndex handIndex = effect.GetHandIndex();
		if (effect.IsUsed() && (handIndex != stealingHandIndex))
		{	// Do not steal from this hand if it is only linked to 1 entity.
			if (CountBuffLinkedEffectsForMastermindHand(handIndex) > 1)
			{
				entity = gEnv->pEntitySystem->GetEntity(effect.GetEntityID());
				if (entity != NULL)
				{
					entityDistanceSq = Distance::Point_PointSq(stealingHandPos, entity->GetWorldPos());

					bool acceptFlag = (closestEffectIndex < 0);
					if (!acceptFlag)
					{
						acceptFlag = (entityDistanceSq < closestEntityDistanceSq);
					}
					if (acceptFlag)
					{
						closestEntityDistanceSq = entityDistanceSq;
						closestEffectIndex = effectIndex;
					}
				}				
			}
		}
	}

	return closestEffectIndex;
}


// ============================================================================
//	Get the index of the buffed linked effect that has been assigned to a
//	specific entity ID.
//
//	In:		The entity ID (0 will abort!)
//
//	Returns:	The corresponding buffed linked effect index or -1 if none could
//				be found.
//
int ModuleInstanceBuffing::IndexOfBuffLinkedEffectForEntityID(const EntityId entityID) const
{
	if (entityID == (EntityId)0)
	{
		return -1;
	}

	int effectIndex;

	for (effectIndex = 0 ; effectIndex < g_MastermindMaxBuffableTargetsAmount ; effectIndex++)
	{
		const MastermindInstanceHandToEntityLinkedEffect& effect = m_BuffLinkedEffects[effectIndex];
		if (effect.IsUsed())
		{
			if (effect.GetEntityID() == entityID)
			{
				return effectIndex;
			}
		}
	}

	return -1;	
}


// ============================================================================
//	Get the index of the first unused buffed linked effect.
//
//	Returns:	The index of an unused buffed linked effect or -1 if all
//				are in use.
//
int ModuleInstanceBuffing::IndexOfUnusedBuffLinkedEffect() const
{
	int effectIndex;

	for (effectIndex = 0 ; effectIndex < g_MastermindMaxBuffableTargetsAmount ; effectIndex++)
	{
		if (!m_BuffLinkedEffects[effectIndex].IsUsed())
		{
			return effectIndex;
		}
	}

	return -1;
}


// ============================================================================
//	Count the amount of entities that are linked to a Mastermind's hand with
//	buffing linked effects.
//
//	In:			The Mastermind hand index (MastermindHandIndex_Invalid will
//              abort).
//
//	Return:		The amount of entities that are linked to this hand (>= 0).
//
int ModuleInstanceBuffing::CountBuffLinkedEffectsForMastermindHand(const MastermindHandIndex handIndex) const
{
	IF_UNLIKELY(handIndex == MastermindHandIndex_Invalid)
	{
		return 0;
	}

	int effectIndex;
	int usageCount = 0;

	for (effectIndex = 0 ; effectIndex < g_MastermindMaxBuffableTargetsAmount ; effectIndex++)
	{
		const MastermindInstanceHandToEntityLinkedEffect& effect = m_BuffLinkedEffects[effectIndex];
		if (effect.IsUsed())
		{
			if (effect.GetHandIndex() == handIndex)
			{
				usageCount++;
			}
		}
	}
	
	return usageCount;
}


// ============================================================================
//	Get the first index of the linked effect that has been assigned 
//	to a specific hand.
//
//	In:		The hand index (MastermindHandIndex_Invalid will abort!)
//
//	Returns:	The corresponding linked effect index or -1 if none could be found.
//
int ModuleInstanceBuffing::IndexOfLinkedEffectForHand(const MastermindHandIndex handIndex) const
{
	if (handIndex == MastermindHandIndex_Invalid)
	{
		return -1;
	}

	for (int effectIndex = 0 ; effectIndex < g_MastermindMaxBuffableTargetsAmount ; effectIndex++)
	{
		const MastermindInstanceHandToEntityLinkedEffect& effect = m_BuffLinkedEffects[effectIndex];
		if (effect.IsUsed())
		{
			if (effect.GetHandIndex() == handIndex)
			{
				return effectIndex;
			}
		}
	}

	return -1;	
}

// ============================================================================
//	Stop all effects.
//
void ModuleInstanceBuffing::StopAllEffects()
{
	StopChargeUpEffects();
	StopBuffingEffects();	
}


// ============================================================================
//	Stop the charge up effects.
//
void ModuleInstanceBuffing::StopChargeUpEffects()
{
	m_MastermindChargeUpEffect.StopEmitter();

	int handIndex;
	for (handIndex = 0 ; handIndex < MastermindHandIndex_TotalAmount ; handIndex++)
	{
		m_MastermindHandChargeUpEffects[handIndex].StopEmitter();
	}
}


// ============================================================================
//	Stop the buffing effects.
//
void ModuleInstanceBuffing::StopBuffingEffects()
{
	int index;

	for (index = 0 ; index < g_MastermindMaxBuffableTargetsAmount ; index++)
	{
		m_BuffLinkedEffects[index].StopEmitter();
	}

	for (index = 0 ; index < MastermindHandIndex_TotalAmount ; index++)
	{
		m_MastermindHandBuffEffects[index].StopEmitter();
	}
}


// ============================================================================
//	Purge all the effects (this will also release all resources).
//
void ModuleInstanceBuffing::PurgeAllEffects()
{
	int index;

	m_MastermindChargeUpEffect.ReleaseAll();

	for (index = 0 ; index < MastermindHandIndex_TotalAmount ; index++)
	{
		m_MastermindHandChargeUpEffects[index].ReleaseAll();		
		m_MastermindHandBuffEffects[index].ReleaseAll();
	}	

	for (index = 0 ; index < g_MastermindMaxBuffableTargetsAmount ; index++)
	{
		m_BuffLinkedEffects[index].ReleaseAll();
	}	
}


// ============================================================================
//	Retrieve the buffing target position (where the buff is visually send to).
//
//	In:			The buffing target entity (NULL is invalid!)
//	Out:		The bugging target position (in world-space) (NULL is invalid!)
//
//	Returns:	True if a position was returned; otherwise false.
//
bool ModuleInstanceBuffing::RetrieveBuffTargetPos(IEntity* entity, Vec3* targetWorldPos) const
{
	if (entity == NULL)
	{
		return false;
	}

	*targetWorldPos = entity->GetWorldPos(); // Use the pivot position as a default.

	ICharacterInstance* character = entity->GetCharacter(0);
	if (character == NULL)
	{
		return true;
	}
	ISkeletonPose* skeletonPose = character->GetISkeletonPose();
	IDefaultSkeleton& rIDefaultSkeleton = character->GetIDefaultSkeleton();
	if (skeletonPose == NULL)
	{
		return true;
	}

	const char* jointName = m_OwnerInstance->GetConfig().m_BuffEffectLinkDestinationJointName.c_str();
	const JointID jointID = rIDefaultSkeleton.GetJointIDByName(jointName);
	if (jointID < 0)
	{
		CryLog("ModuleInstanceBuffing::GetJointIDByName(): Entity '%s' is missing joint named '%s'!", entity->GetName(), jointName);
		assert(false);
		return true;
	}

	const QuatT& bonePose = skeletonPose->GetAbsJointByID(jointID);	
	if (!bonePose.IsValid())
	{
		return true;
	}

	*targetWorldPos = entity->GetWorldTM().TransformPoint(bonePose.t);
	return true;
}


} // namespace Mastermind
