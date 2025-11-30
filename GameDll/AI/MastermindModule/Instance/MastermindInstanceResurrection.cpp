// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance -- Resurrection
// ====
// ==== All the resurrection related functionality for the Mastermind module
// ==== instance.
// ====
//


#include "StdAfx.h"

#include "MastermindInstanceResurrection.h"

#include "../MastermindConfig.h"

#include "CryAssert.h"

#include "Tarray.h"
#include "Cry_Math.h"
#include "Cry_GeoDistance.h"

#include "../../Agent.h"
#include "../../GameAIEnv.h"
#include "../../../Actor.h"
#include "../../../EntityUtility/EntityScriptCalls.h"

#include "GameCVars.h"

#include "MastermindInstance.h"

#include "../MastermindConfig.h"
#include "../Module/MastermindModule.h"
#include "../../../MastermindHusk/MastermindHuskEntity.h"


namespace Mastermind
{	

using namespace primitives;


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- Globals -- Globals -- Globals -- Globals -- Globals -- Globals --
//
// ============================================================================
// ============================================================================
// ============================================================================


struct ModuleInstanceSortEntityInfoAscendingDistance
{
	Vec3 m_PivotPos;

	bool operator() (ModuleInstanceEntityInfo lhs, ModuleInstanceEntityInfo rhs) 
	{
		const float lhsDistanceSq = Distance::Point_PointSq(m_PivotPos, lhs.m_WorldPos);
		const float rhsDistanceSq = Distance::Point_PointSq(m_PivotPos, rhs.m_WorldPos);
		return (lhsDistanceSq < rhsDistanceSq);
	}
};


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstanceResurrection -- ModuleInstanceResurrection --
//
// ============================================================================
// ============================================================================
// ============================================================================


ModuleInstanceResurrection::ModuleInstanceResurrection() :
	m_OwnerInstance(NULL)
	, m_ResurrectCandidateEntities()
	, m_CandidateCorpsesAmount(0)
	, m_CandidateRefillStationsAmount(0)
	, m_CheatCorpsesRemaining(0)
	, m_ResurrectTargetEntities()
	, m_FakeCorpseEntityIDs()
	, m_CorpsesAvailableSignaledFlag(false)
	, m_RefillStationsAvailableSignaledFlag(false)
	, m_ResurrectionState(rsIdle)
	, m_NextResurrectTrackingTime(-1.0f)	
	, m_ResurrectionTimer(0.0f)
	, m_ResurrectionTargetEntityID((EntityId)0)
	, m_ResurrectionLinkEffects()
	, m_ResurrectionHandEffects()
	, m_ResurrectionLiftingEffects()
	, m_ResurrectionCoverCorpseEffects()
	, m_ResurrectionDismemberCorpseEffects()
	, m_ResurrectionGibCorpseEffects()
	, m_ResurrectionHuskBirthEffects()
	, m_HuskSpawnRemaining(0)
	, m_FirstConvertCorpseEntityID((EntityId)0)
	, m_HuskSpawnMastermindAnimationsSynchedFlag(false)
	, m_ResurrectionMode(ResurrectionMode_Invalid)
	, m_LiftingBaseVelocity(0.0f)
{
	m_ResurrectCandidateEntities.reserve(g_MaxHusksAmount);
	m_ResurrectTargetEntities.reserve(g_MaxHusksAmount);	
	m_FakeCorpseEntityIDs.reserve(g_MaxHusksAmount);
}


ModuleInstanceResurrection::~ModuleInstanceResurrection()
{
	 // Safety code.
	PurgeAllEffects();
}


// ============================================================================
//	Setup the resurrection controller.
//
//	In,out:		Pointer to the owner instance in which this object is stored
//				(NULL is invalid!)
//
void ModuleInstanceResurrection::Setup(MastermindModuleInstance* ownerInstance)
{
	int index;

	assert(ownerInstance != NULL);
	m_OwnerInstance = ownerInstance;
	const MastermindModuleInstanceConfig& config = m_OwnerInstance->GetConfig();

	for (index = 0 ; index < g_MaxHusksAmount ; index++)
	{
#if !defined(MASTERMIND_USE_LIGHTNING_ARCS_FOR_LINK_EFFECT)
		m_ResurrectionLinkEffects[index].SetParticleEffectName(config.m_LightningEffectResurrectionLink.m_EffectName);
#else
		m_ResurrectionLinkEffects[index].SetLightningEffect(&config.m_LightningEffectResurrectionLink);
#endif

		m_ResurrectionCoverCorpseEffects[index].SetParticleEffectName(config.m_EffectNameCoverCorpseToHideSwap);
		m_ResurrectionDismemberCorpseEffects[index].SetParticleEffectName(config.m_EffectNameDismemberCorpse);
		m_ResurrectionGibCorpseEffects[index].SetParticleEffectName(config.m_EffectNameGibCorpseAndExtractHusks);
		m_ResurrectionLiftingEffects[index].SetParticleEffectName(config.m_EffectNameLiftingCorpse);
		m_ResurrectionHuskBirthEffects[index].SetParticleEffectName(config.m_EffectNameHuskBirth);
	}

	for (index = 0 ; index < MastermindHandIndex_TotalAmount ; index++)
	{
		m_ResurrectionHandEffects[index].SetParticleEffectName(config.m_EffectNameResurrectionHand);
	}
	
	SetResurrectionState(rsIdle);
}


// ============================================================================
//	Destroy the controller and release all resources.
//
void ModuleInstanceResurrection::Destroy()
{
	PurgeAllEffects();
}


void ModuleInstanceResurrection::Update(float frameTime)
{
	const float now = gEnv->pTimer->GetCurrTime();

	// Applying some load-balancing here because the resurrectable queries
	// might be a bit 'costly'.
	if (m_NextResurrectTrackingTime <= now)
	{
		TrackNearbyResurrectableCandidateEntities(now);		
	}	
	
	// Always send signals as soon as possible.
	if (!IsResurrecting())
	{
		SignalOwnerAboutResurrectionOpportunities();
	}
	else
	{
		ProgressResurrection(frameTime);

		if (IsResurrecting())
		{
			ModuleInstanceHandsInfo handInfo;
			assert(m_OwnerInstance != NULL);
			m_OwnerInstance->RetrieveMastermindHandsInfo(&handInfo);

			StartOrProgressAllResurrectionHandEffects(handInfo);
			ProgressAllResurrectionLinkEffects(handInfo);
		}
	}
}


void ModuleInstanceResurrection::Serialize(TSerialize ser)
{
	ser.BeginGroup("ModuleInstanceResurrection");

	uint32 resurrectCandidateEntitiesAmount = (uint32)m_ResurrectCandidateEntities.size();
	ser.Value("ResurrectCandidateEntitiesAmount", resurrectCandidateEntitiesAmount);
	m_ResurrectCandidateEntities.resize(resurrectCandidateEntitiesAmount);	
	ModuleInstanceEntityInfos::iterator resurrectCandidateEntityIter;
	ModuleInstanceEntityInfos::iterator resurrectCandidateEntityEndIter = m_ResurrectCandidateEntities.end();
	for (resurrectCandidateEntityIter = m_ResurrectCandidateEntities.begin() ; 
		resurrectCandidateEntityIter != resurrectCandidateEntityEndIter ; 
		++resurrectCandidateEntityIter)
	{
		resurrectCandidateEntityIter->Serialize(ser);
	}
	
	ser.Value("CandidateCorpsesAmount", m_CandidateCorpsesAmount);
	ser.Value("CandidateRefillStationsAmount", m_CandidateRefillStationsAmount);

	uint32 resurrectTargetEntitiesAmount = (uint32)m_ResurrectTargetEntities.size();
	ser.Value("ResurrectTargetEntities", resurrectTargetEntitiesAmount);
	m_ResurrectTargetEntities.resize(resurrectTargetEntitiesAmount);
	ModuleInstanceEntityInfos::iterator resurrectTargetEntityIter;
	ModuleInstanceEntityInfos::iterator resurrectTargetEntityEndIter = m_ResurrectTargetEntities.end();
	for (resurrectTargetEntityIter = m_ResurrectTargetEntities.begin() ; 
		resurrectTargetEntityIter != resurrectTargetEntityEndIter ; 
		++resurrectTargetEntityIter)
	{
		resurrectTargetEntityIter->Serialize(ser);
	}
	ser.Value("CheatCorpsesRemaining", m_CheatCorpsesRemaining);

	// TODO: We need to use a dummy container class to serialize all the entity IDs.
	// however: we are probably not going to have a save-state during the Mastermind 
	// fight, so just disabling this code for now.
	/*
	uint32 fakeCorpseEntitiesAmount = (uint32)m_FakeCorpseEntityIDs.size();
	ser.Value("FakeCorpseEntityIDsAmount", fakeCorpseEntitiesAmount);
	m_FakeCorpseEntityIDs.resize(fakeCorpseEntitiesAmount);
	ser.BeginGroup("FakeCorpseEntityIDs");
	FakeCorpseEntityIDs::iterator fakeCorpseEntityIter;
	FakeCorpseEntityIDs::iterator fakeCorpseEntityEndIter = m_FakeCorpseEntityIDs.end();
	for (fakeCorpseEntityIter = m_FakeCorpseEntityIDs.begin() ; 
		fakeCorpseEntityIter != fakeCorpseEntityEndIter ; 
		++fakeCorpseEntityIter)
	{
		ser.Value("EntityID", *fakeCorpseEntityIter);		
	}
	ser.EndGroup();
	*/

	ser.Value("CorpsesAvailableSignaledFlag", m_CorpsesAvailableSignaledFlag);
	ser.Value("RefillStationsAvailableSignaledFlag", m_RefillStationsAvailableSignaledFlag);
	ser.EnumValue("ResurrectionState", m_ResurrectionState, rsIdle, rsLast);
	ser.Value("NextResurrectTrackingTime", m_NextResurrectTrackingTime);
	ser.Value("ResurrectionTimer", m_ResurrectionTimer);
	ser.Value("ResurrectionTargetEntityID", m_ResurrectionTargetEntityID);

	ser.Value("FirstConvertCorpseEntityID", m_FirstConvertCorpseEntityID);
	ser.Value("HuskSpawnMastermindAnimationsSynchedFlag", m_HuskSpawnMastermindAnimationsSynchedFlag);
	ser.EnumValue("ResurrectionMode", m_ResurrectionMode, ResurrectionMode_Invalid, ResurrectionMode_Last);

	// The effects are not serialized.
	if (ser.IsReading())
	{
		StopAllEffects();
	}

	ser.EndGroup();
}


// ============================================================================
//	Get the preferred resurrection target entity.
//
//  Note: We mention 'preferred' here because the Mastermind might still
//  resurrect other corpses in the mean time to send them towards the player
//  as part of a 'kamikaze' when he find some on the way.
//
//	In:		The selection filter.
//
//	Returns:	A pointer to the ressurectable candidate entity; 
//				NULL if none is available.
//
IEntity* ModuleInstanceResurrection::GetPreferredResurrectTargetEntity(
	const ResurrectionFilter resurrectionFilter)
{
	// If we haven't received an update yet then force an update on the
	// resurrection targets (this is mostly handy for debugging really).
	assert(m_OwnerInstance != NULL);
	if (!(m_OwnerInstance->HasInstanceRecievedUpdate()))
	{
		TrackNearbyResurrectableCandidateEntities(gEnv->pTimer->GetCurrTime());
	}

	if (m_ResurrectCandidateEntities.empty())
	{
		return NULL;
	}

	EntityId closestEntityID = (EntityId)0;
	ModuleInstanceEntityInfos::const_iterator entityIter;
	ModuleInstanceEntityInfos::const_iterator entityIterEnd = m_ResurrectCandidateEntities.end();
	for (entityIter = m_ResurrectCandidateEntities.begin() ; entityIter != entityIterEnd ; ++entityIter)
	{
		if (IsEntityAllowedAsPreferredTargetEntity(*entityIter, resurrectionFilter))
		{
			closestEntityID = entityIter->m_EntityID;
			break;
		}
	}

	return gEnv->pEntitySystem->GetEntity(closestEntityID);
}


// ============================================================================
//	Start the resurrection sequence.
//
//	In:		The resurrection mode (ResurrectionMode_Invalid is invalid!)
//
void ModuleInstanceResurrection::StartResurrection(const ResurrectionMode resurrectionMode)
{
	if (m_ResurrectionState != rsIdle)
	{	// This can happen when the mastermind looses track of the target
		// (and the behavior tree 'resets'?)
		// TODO: Need to look at this later.
		assert(false);
		return;
	}

	m_CheatCorpsesRemaining = 0;

	m_ResurrectionMode = resurrectionMode;
	switch (resurrectionMode)
	{
	case ResurrectionMode_Normal:		
		SelectResurrectionTargetsFromCandidates();
		IF_UNLIKELY (m_ResurrectTargetEntities.empty())
		{	// This should normally never occur, unless the level is setup wrong!
			CryLog("Mastermind '%s': could not reach any of the resurrection candidates!", GetEntity()->GetName());			
			m_CheatCorpsesRemaining = 5;
		}
		SetResurrectionState(rsLeadInDelay);
		break;

	case ResurrectionMode_Instant:
		SetResurrectionState(rsSpawnInstantly);
		break;

	case ResurrectionMode_Invalid:
	default:
		// We should never get here!
		assert(false);
		FinalizeResurrection();
		return;
	}
}


// ============================================================================
//	Finalize the resurrection process (and visually spawn the husks).
//
//	We can use this function for synchronizing the animations of the Mastermind
//	with the resurrection.
//
void ModuleInstanceResurrection::FinalizeResurrection()
{	
	if (m_ResurrectionState != rsIdle)
	{
		m_HuskSpawnMastermindAnimationsSynchedFlag = true;
	}	
	// Else a time-out must have forced the resurrection to complete.
}


// ============================================================================
//	Abort the resurrection sequence.
//
void ModuleInstanceResurrection::AbortResurrection()
{
	assert(m_OwnerInstance != NULL);
	m_OwnerInstance->KillAllSlaveHusks();
	SetResurrectionState(rsIdle);
}


// ============================================================================
//	Get the current resurrection target.
//
//	Returns:	The entity ID of the current resurrection target; or 0 if there 
//				is none.
//
EntityId ModuleInstanceResurrection::GetResurrectionTargetEntityID() const
{
	return m_ResurrectionTargetEntityID;
}


// ============================================================================
//	Set the current resurrection target.
//
//	In:		The ID of the entity that is currently targeted for resurrection
//			(0 is invalid!)
//
void ModuleInstanceResurrection::SetResurrectionTargetEntityID(const EntityId entityID)
{
	assert(entityID != (EntityId)0);
	m_ResurrectionTargetEntityID = entityID;
}


// ============================================================================
//	Reset the current resurrection target.
//
void ModuleInstanceResurrection::ResetResurrectionTargetEntityID()
{
	m_ResurrectionTargetEntityID = (EntityId)0;
}


// ============================================================================
//	Query if an entity is within range of the resurrection spell.
//
//	In:		The ID of the target entity (0 will abort!)
//
//	Returns:	True if the entity is within range; otherwise false.
//
bool ModuleInstanceResurrection::IsEntityWithinResurrectSpellRange(const EntityId entityID) const
{
	const IEntity* entity = gEnv->pEntitySystem->GetEntity(entityID);
	if (entity == NULL)
	{
		return false;
	}

	sphere spellArea;
	RetrieveSpellArea(&spellArea);
	const float spellRadiusSq = spellArea.r * spellArea.r;
	if (Distance::Point_PointSq(spellArea.center, entity->GetWorldPos()) > spellRadiusSq)
	{	
		return false;
	}

	return true;
}


// ============================================================================
//	Query if the mastermind is/has resurrected any husks.
//
//	Returns:	True if the mastermind is resurrecting; otherwise false.
//
bool ModuleInstanceResurrection::IsResurrecting() const
{
	return (m_ResurrectionState != rsIdle);
}


// ============================================================================
//	Event: A Husk Replenisher unregistered itself from the module.
//
//	This event is a signal that the entity is no longer available for supplying
//	husks!
//
//	In:		The ID of the Husk Replenisher entity.
//
void ModuleInstanceResurrection::NotifyHuskReplenisherUnregistered(const EntityId replenisherEntityID)
{
	assert(m_OwnerInstance != NULL);
	IAISignalExtraData* extraData = gEnv->pAISystem->CreateSignalExtraData();	
	extraData->nID = replenisherEntityID;	
	m_OwnerInstance->SendSignalForced(GetConfig().m_HuskReplenisherInvalidatedSignal, extraData);
}


// ============================================================================
//	Retrieve the husk formation pose.
//
//	In:		The entity (NULL is invalid!)
//	Out:	The formation position in world-space (NULL is invalid!)
//	Out:	The formation orientation in world-space (NULL is invalid!)
//
//	Returns:	How the formation pose should be controlled.
//
ModuleInstanceResurrection::FormationPoseControl ModuleInstanceResurrection::RetrieveHuskFormationPose(
	IEntity* entity, MastermindHusk::CMastermindHuskEntity* huskExtension, 
	Vec3* worldPos, Quat* worldOrientation)
{
	// Sanity checks.
	assert(entity != NULL);
	assert(huskExtension != NULL);
	assert(worldPos != NULL);
	assert(worldOrientation != NULL);

	// Always return some defaults.
	worldPos->zero();
	worldOrientation->SetIdentity();

	if (!IsResurrecting())
	{
		return FormationPoseControl_NotInControl;
	}
	switch (m_ResurrectionState)
	{
	default:
		break;

	case rsIdle:
	case rsLeadInDelay:
	case rsCoverCorpsesWithParticles:
	case rsReplaceCorpsesWithFakes:
		return FormationPoseControl_NoMovementAllowed;

	case rsAnimatedLifting:
	case rsLifting:
	case rcWaitForConversionVisible:
		// This is a bit ugly. We have basically set the formation pose ourselves.
		return FormationPoseControl_ResurrectionControlledStrict;

	case rsExtractHuskFromFakeCorpses:
	case rsWaitBeforePull:
		if (huskExtension->BecameLiving())
		{	// We give Husk an initial velocity right after they are spawned from
			// the corpse, at that moment we should no longer control their
			// position anymore.
			return FormationPoseControl_NotInControl;
		}
		return FormationPoseControl_ResurrectionControlledStrict;
	
	case rsPullIntoFormation:
	case rsSyncIntoFormation:
	case rsInFormation:
	case rsSpawnInstantly:
		return FormationPoseControl_NotInControl;
	}

	// We should never get here!
	assert(false);
	return FormationPoseControl_NotInControl;
}


// ============================================================================
//	Track all nearby resurrectable candidate entities.
//
//	In:		The current time index (>= 0.0f) (in seconds).
//
void ModuleInstanceResurrection::TrackNearbyResurrectableCandidateEntities(const float now)
{
	m_NextResurrectTrackingTime = now;

	m_ResurrectCandidateEntities.resize(0);
	m_CandidateCorpsesAmount = 0;
	m_CandidateRefillStationsAmount = 0;

	// For now we will search in a sphere around the instance owner agent's pivot
	// position.
	sphere searchArea;
	RetrieveSearchArea(&searchArea);
	const float searchAreaRadiusSq = searchArea.r * searchArea.r;

	const ModuleResurrectableCandidateEntityInfos& candidateEntities = gGameAIEnv.mastermindModule->GetResurrectionCandidates();
	
	ModuleResurrectableCandidateEntityInfos::const_iterator candidateIter;
	ModuleResurrectableCandidateEntityInfos::const_iterator candidateIterEnd = candidateEntities.end();

	IEntity* entity = NULL;
	for (candidateIter = candidateEntities.begin() ; candidateIter != candidateIterEnd ; ++candidateIter)
	{
		// (note: just make sure the agent still exists, in case the level designers disable parts of the map).
		// TODO: handle this with an notification events from the entity system!
		entity = gEnv->pEntitySystem->GetEntity(candidateIter->m_EntityID);
		if (entity != NULL)
		{

			/* This piece of debug code will render all the resurrection targets.
			IPersistantDebug* debugRenderer = gEnv->pGame->GetIGameFramework()->GetIPersistantDebug();
			assert(debugRenderer != NULL);

			debugRenderer->Begin("ModuleInstanceResurrectionDebugGraphics", false);

			ColorF col = Col_Yellow;
			if (entity->IsHidden())
			{
				col = Col_Red;
			}
			
			debugRenderer->AddSphere(entity->GetWorldPos(), 1.5f, col, 0.1);	
			debugRenderer->AddLine(entity->GetWorldPos(), GetEntity()->GetWorldPos() + Vec3(0.0f, 0.0f, 1.5f), col, 0.1f);
			*/

			if (CanCandidateBeResurrectedNow(*candidateIter, entity, searchArea, searchAreaRadiusSq))
			{				
				ModuleInstanceEntityInfo newEntityInfo(
					candidateIter->m_EntityID,
					candidateIter->m_TypeID,
					candidateIter->m_HusksAmount,
					entity->GetPos());
				if (candidateIter->m_HusksAmount < 0)
				{	// A bit ugly but we need to patch up some information 
					// because it could potentially be specific per Mastermind
					// instance.
					switch (candidateIter->m_TypeID)
					{
					case mrctidUndefined:
					case mrctidHuskReplenisher:
					default:
						// We should never get here!
						CryLog("Mastermind doesn't know how many husks to spawn from type ID %i!", (int)(candidateIter->m_TypeID));
						assert(false);
						newEntityInfo.m_HusksAmount = 1;
						break;

					case mrctidActor:
						newEntityInfo.m_HusksAmount = GetConfig().m_HuskAmountFromActorCorpse;
						break;
					}
				}

				m_ResurrectCandidateEntities.push_back(newEntityInfo);

				if (newEntityInfo.m_HusksAmount >= GetConfig().m_ReplenisherStationHuskThreshold)
				{
					m_CandidateRefillStationsAmount++;
				}
				else
				{
					m_CandidateCorpsesAmount++;
				}
			}
		}
	}

	SortCandidateEntitiesByDistance();	
}


// ============================================================================
//	Query if a candidate entity can be resurrected now.
//
//	In:		The entity information (if the entity no longer exists then this
//			function will return false).
//	In:		The entity (NULL will abort!)
//	In:		The search area.
//	In:		The squared search area radius (>= 0.0f).
//
//	Returns:	True if the candidate can be resurrected now; otherwise false.
//
bool ModuleInstanceResurrection::CanCandidateBeResurrectedNow(
	const ModuleResurrectableCandidateEntityInfo& entityInfo, IEntity* entity,
	const sphere& searchArea, const float searchAreaRadiusSq) const
{
	if (entity == NULL)
	{
		return false;
	}

	if (entity->IsHidden())
	{
		return false;
	}

	if (Distance::Point_PointSq(searchArea.center, entity->GetWorldPos()) > searchAreaRadiusSq)
	{
		return false;
	}

	switch (entityInfo.m_TypeID)
	{
	case mrctidUndefined:
	default:
		// We should never get here!
		assert(false);
		return false;

	case mrctidActor:
		{
			Agent agent(entity);
#if defined( _DEBUG)
			if (!agent.IsValid())
			{
				CryLog("ModuleInstanceResurrection::CanCandidateBeResurrectedNow(): Entity '%s' was reported as resurrectable agent, but it is no longer is a valid agent!",
					entity->GetName());
			}
#endif
			if (!CanAgentBeResurrectedNow(agent))
			{				
				return false;
			}
		}
		break;

	case mrctidHuskReplenisher:
		if (!CanHuskReplenisherBeUtilizedNow(entity))
		{
			return false;
		}
		break;
	}

	return true;
}


// ============================================================================
//	Query if an agent can be resurrected now.
//
//	In:		The agent.
//
//	Returns:	True if the agent is resurrectable now; otherwise false.
//	
bool ModuleInstanceResurrection::CanAgentBeResurrectedNow(
	const Agent& agent) const
{
	if (!agent.IsValid())
	{
		return false;
	}

	const IActor* actorInterface = agent.GetActor();
	if (actorInterface == NULL)
	{
		return false;
	}
	const CActor* actor = (CActor*)actorInterface;

	const SActorStats* actorStats = actor->GetActorStats();
	if (actorStats == NULL)
	{	// There might be something wrong with the internal state of this actor,
		// so leave it alone just to be sure.
		return false;
	}
	if (actorStats->isGrabbed)
	{	// Safety code.
		return false;
	}	
	if (!(actorStats->isRagDoll))
	{	// We should wait for the entity to be a rag-doll so that we know that it completed
		// its death animation (otherwise we run the risk that a Mastermind starts a 
		// resurrection just immediately after the actor start dieing).
		return false;
	}

	return true;
}


// ============================================================================
//	Query if a Husk Replenisher can be utilized right now.
//
//	In:		Pointer to the entity (NULL will abort!0
//
//	Returns:	True if we can utilize the replenish; otherwise false.
//
bool ModuleInstanceResurrection::CanHuskReplenisherBeUtilizedNow(const IEntity* entity) const
{
	if (entity == NULL)
	{
		return false;
	}

	return true;
}


// ============================================================================
//	Signal the owner agent if resurrectable targets are nearby or not.
//
void ModuleInstanceResurrection::SignalOwnerAboutResurrectionOpportunities()
{
	const bool corpsesAvailableFlag = (m_CandidateCorpsesAmount > 0);

	if (m_CorpsesAvailableSignaledFlag != corpsesAvailableFlag)
	{
		m_CorpsesAvailableSignaledFlag = corpsesAvailableFlag;

		if (corpsesAvailableFlag)
		{
			m_OwnerInstance->SendSignalForced(GetConfig().m_CorpseAvailableSignal.c_str());
		}
		else
		{
			m_OwnerInstance->SendSignalForced(GetConfig().m_CorpseUnavailableSignal.c_str());
		}		
	}

	const bool refillStationsAvailableFlag = (m_CandidateRefillStationsAmount > 0);

	if (m_RefillStationsAvailableSignaledFlag != refillStationsAvailableFlag)
	{
		m_RefillStationsAvailableSignaledFlag = refillStationsAvailableFlag;

		if (refillStationsAvailableFlag)
		{
			m_OwnerInstance->SendSignalForced(GetConfig().m_RefillStationAvailableSignal.c_str());
		}
		else
		{
			m_OwnerInstance->SendSignalForced(GetConfig().m_RefillStationUnavailableSignal.c_str());
		}
	}
}


// ============================================================================
//	Retrieve the area in which to search for resurrection targets.
//
//	Out:	The search sphere (NULL is invalid!)
//
void ModuleInstanceResurrection::RetrieveSearchArea(sphere *searchSphere) const
{
	Agent ownerAgent(GetEntityID());
	CRY_ASSERT_MESSAGE(ownerAgent.IsValid(), "Only agents can be registered to the resurrection module!");

	searchSphere->center = ownerAgent.GetPos();
	searchSphere->r = GetConfig().m_SearchRadius;
}


// ============================================================================
//	Retrieve the area in which the resurrection spell can reach.
//
//	Out:	The spell sphere (NULL is invalid!)
//
void ModuleInstanceResurrection::RetrieveSpellArea(sphere *spellSphere) const
{
	Agent ownerAgent(GetEntityID());
	CRY_ASSERT_MESSAGE(ownerAgent.IsValid(), "Only agents can be registered to the resurrection module!");

	spellSphere->center = ownerAgent.GetPos();
	spellSphere->r = GetConfig().m_ResurrectionRadius;
}


// ============================================================================
// Sort all the resurrection candidates in ascending distance from the
// Mastermind's pivot.
//
void ModuleInstanceResurrection::SortCandidateEntitiesByDistance()
{
	ModuleInstanceSortEntityInfoAscendingDistance sorter;

	sorter.m_PivotPos = GetEntity()->GetWorldPos();
	
	std::sort(m_ResurrectCandidateEntities.begin(), m_ResurrectCandidateEntities.end(), sorter);
}


// ============================================================================
// Find a resurrection candidate via its entity ID.
//
//	In:		The entity ID (0 will abort!)
//
//	Returns:	The iterator of the found entity or m_ResurrectCandidateEntities.end()
//				If it could not be found.
//
ModuleInstanceEntityInfos::iterator ModuleInstanceResurrection::FindResurrectionCandidate(EntityId entityID)
{
	if (entityID == (EntityId)0)
	{
		return m_ResurrectCandidateEntities.end();
	}

	ModuleInstanceEntityInfos::iterator iter;
	ModuleInstanceEntityInfos::iterator iterEnd = m_ResurrectCandidateEntities.end();
	for (iter = m_ResurrectCandidateEntities.begin() ; iter != iterEnd ; ++iter)
	{
		if (iter->m_EntityID == entityID)
		{
			return iter;
		}
	}
	return iterEnd;
}


// ============================================================================
// Select which candidate entities we will actually target for resurrection.
//
void ModuleInstanceResurrection::SelectResurrectionTargetsFromCandidates()
{
	sphere spellArea;
	RetrieveSpellArea(&spellArea);
	const float spellRadiusSq = spellArea.r * spellArea.r;
	
	// Note: we will only lock the actual targets of a resurrection and not
	// the candidates because multiple Masterminds are allowed to obtain
	// Husks from refill stations and such that are shared among them.
	ClearAllResurrectTargets();

	// We need to filter any unwanted candidates (e.g.:: do not resurrect
	// corpses when targeting a full refill station).
	bool wantLargeRefillFlag = false;
	ModuleInstanceEntityInfos::iterator targetCandidateIter = FindResurrectionCandidate(m_ResurrectionTargetEntityID);
	if (targetCandidateIter != m_ResurrectCandidateEntities.end())
	{	// TODO: Most of this is deprecated, and it should be phased out properly.
		wantLargeRefillFlag = (targetCandidateIter->m_HusksAmount >= GetConfig().m_ReplenisherStationHuskThreshold);		
	}

	// For now we will just take all targets that are within the resurrection
	// spell's range, starting from the closest one. But in the future we may 
	// need to make this 'clever' so that only a minimal of resurrections are
	// performed to fill up the supply of Husks.
	int candidatesUsedCounter = 0;
	const Mastermind::MastermindModule* mastermindModule = gGameAIEnv.mastermindModule;
	assert(mastermindModule != NULL);
	int husksNeededAmount = m_OwnerInstance->GetMaxHusksAmount() - m_OwnerInstance->GetHusksAmount();	
	ModuleInstanceEntityInfos::const_iterator candidateIter = m_ResurrectCandidateEntities.begin();
	ModuleInstanceEntityInfos::const_iterator candidateIterEnd = m_ResurrectCandidateEntities.end();
	while (candidateIter != candidateIterEnd)	
	{	
		if (Distance::Point_PointSq(spellArea.center, candidateIter->m_WorldPos) > spellRadiusSq)
		{	// Cannot resurrect beyond this range (note that m_ResurrectCandidateEntities
			// is sorted by distance).
			break;
		}

		const EntityId candidateEntityID = candidateIter->m_EntityID;
		if (!(mastermindModule->IsResurrectionCandidateLocked(candidateEntityID)))
		{
			const bool provideLargeRefillFlag = (candidateIter->m_HusksAmount >= GetConfig().m_ReplenisherStationHuskThreshold);
			if (provideLargeRefillFlag == wantLargeRefillFlag)
			{
				AddResurrectTarget(*candidateIter);
		
				husksNeededAmount -= candidateIter->m_HusksAmount;
				if (husksNeededAmount <= 0)
				{	// Don't use up any more husks than strictly needed.
					break;
				}

				candidatesUsedCounter++;
				if (candidatesUsedCounter >= g_MaxResurrectionTargetsAllowed)
				{	// Don't allow any more candidates to be targeted.
					break;
				}
			}
		}
		
		++candidateIter;
	}
}


// ============================================================================
//	Determine how many husks we should have after resurrecting all the entities.
//
//	Returns:	The amount of husks (>= 0).
//
int ModuleInstanceResurrection::GetHuskAfterResurrectionAmount() const
{
#if defined(MASTERMIND_FORCED_SPAWN_JUST_1_HUSK)
	return 1;
#else
	int huskCount = 0;

	ModuleInstanceEntityInfos::const_iterator entityIter;
	ModuleInstanceEntityInfos::const_iterator entityIterEnd = m_ResurrectTargetEntities.end();
	for (entityIter = m_ResurrectTargetEntities.begin() ; entityIter != entityIterEnd ; 
		++entityIter)
	{		
		huskCount += entityIter->m_HusksAmount;
	}

	const int minRequiredHusksAmount = m_OwnerInstance->GetMaxHusksAmount();
	if (huskCount < minRequiredHusksAmount)
	{
		huskCount = minRequiredHusksAmount;
	}
	if (huskCount > g_MaxHusksAmount)
	{
		huskCount = g_MaxHusksAmount;
	}

	return huskCount;
#endif
}


// ============================================================================
//	Resurrect the next target entity.
//
void ModuleInstanceResurrection::ResurrectNextTargetEntity()
{
	if (!m_ResurrectTargetEntities.empty())
	{
		ModuleInstanceEntityInfos::iterator entityIter = m_ResurrectTargetEntities.begin();
		const EntityId entityID = entityIter->m_EntityID;
		const ModuleResurrectableCandidateTypeID typeID = entityIter->m_TypeID;
		RemoveResurrectTarget(entityIter);
		ResurrectEntity(gEnv->pEntitySystem->GetEntity(entityID), typeID);		
		return;
	}

	if (m_CheatCorpsesRemaining > 0)
	{
		ResurrectEntity(NULL, mrctidUndefined);
		m_CheatCorpsesRemaining--;
		return;
	}

	SpawnAdditionalHuskFromCorpse();
}


// ============================================================================
//	Resurrect an entity.
//
//	In,out:		Pointer to the entity (NULL will spawn a Husk at a random location).
//	In:			The type of entity (this will tell us how to 'deactivate'
//				it for example) (mrctidUndefined if not known).
//
void ModuleInstanceResurrection::ResurrectEntity(
	IEntity* sourceEntity, const ModuleResurrectableCandidateTypeID typeID)
{
	EntityId huskEntityID = (EntityId)0;

	// No-one else should try to resurrect this entity anymore.
	IF_LIKELY (sourceEntity != NULL)
	{
		UnregisterResurrectionCandidate(sourceEntity->GetId(), typeID);	
	}

	assert((m_OwnerInstance->GetMaxHusksAmount() - m_OwnerInstance->GetHusksAmount()) > 0);

	EntityId corpseEntityID = (EntityId)0;

	Matrix34 corpseWorldMatrix;

	Quat initialRotation = Quat::CreateIdentity();
	initialRotation.SetRotationZ(Random() * gf_PI2);

	EntityId newEntityID;
	IF_LIKELY (sourceEntity != NULL)
	{
		
		newEntityID = SpawnHusk(
			sourceEntity, sourceEntity->GetPos(), initialRotation,
			true    // Try to relink effects and such from the old entity to the new entity.
			);
		corpseWorldMatrix = Matrix34(Vec3(1.0f, 1.0f, 1.0f), initialRotation, sourceEntity->GetPos());	//sourceEntity->GetWorldTM();
	}
	else
	{	// Just generate a fake corpse at a random spot around the Mastermind.
		static const float minOffsetDistance = 2.0f;
		static const float maxOffsetDistance = 5.0;
		Vec3 randomOffset;
		randomOffset.x = Random(minOffsetDistance, maxOffsetDistance);
		randomOffset.y = Random(minOffsetDistance, maxOffsetDistance);
		randomOffset.z = 0.0f;
		unsigned int randomOffsetSigns = cry_rand();
		if ( (randomOffsetSigns & 1) != 0)
		{
			randomOffset.x = -randomOffset.x;
		}
		if ( (randomOffsetSigns & 2) != 0)
		{
			randomOffset.y = -randomOffset.y;
		}

		IEntity* ownerEntity = GetEntity();
		assert(ownerEntity != NULL);

		const Vec3 startPos = ownerEntity->GetWorldPos() + randomOffset;
		const Quat startRotation = initialRotation;

		newEntityID = SpawnHusk(
			NULL, 
			startPos, startRotation,
			false    // No need to relink effects and stuff with an existing entity.
			);

		corpseWorldMatrix = Matrix34(Vec3(1.0f, 1.0f, 1.0f), startRotation, startPos);
	}
		
	// We only need one husk to pretend to be the corpse as we are resurrecting it.
	// The other husks will only become visible later during the 'conversion visualization'.
	assert(m_OwnerInstance != NULL);
	MastermindHusk::CMastermindHuskEntity *entityExtension = m_OwnerInstance->GetHuskEntityExtension(newEntityID);
	if (entityExtension != NULL)
	{
		corpseEntityID = newEntityID;

		entityExtension->PretendToBeCorpse(corpseWorldMatrix);

		m_FakeCorpseEntityIDs.push_back(newEntityID);
	}

	
	/* (Keeping this code around just for now because I still need to resolve the issue with the weapons
	   that dead grunts have in their hand won't despawn)
	IActor* actorInterface = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(sourceEntity->GetId());
	if (actorInterface != NULL)
	{	
		IInventory* inventoryInterface = actorInterface->GetInventory();
		if (inventoryInterface != NULL)
		{
			// Note: destroying the inventory does not appear to work instantaneously,
			// so just hide the weapon that the entity was holding.
			EntityId currentItemEntityID = inventoryInterface->GetCurrentItem();
			IEntity* currentItemEntity = gEnv->pEntitySystem->GetEntity(currentItemEntityID);
			if (currentItemEntity != NULL)
			{
				currentItemEntity->Hide(true);
			}

			inventoryInterface->Destroy();
		}		
	}
	*/
	
	// Note: actually removing the entity causes all sorts of glitches in the editor,
	// so it is better to just hide the entity.
	//gEnv->pEntitySystem->RemoveEntity(sourceEntity->GetId());
	switch (typeID)
	{
	case mrctidUndefined:
		break;

	case mrctidActor:
		sourceEntity->Hide(true);
		break;

	case mrctidHuskReplenisher:
		if (!g_MastermindHuskReplenisherHasInfiniteSupply)
		{
			sourceEntity->Hide(true);
		}
		break;

	default:
		// We should never get here!
		assert(false);
		break;
	}
	
	return;
}


// ============================================================================
//	Spawn additional Husk.
//
//	Use this function when we spawn more than 1 husk from a single corpse.
//
//	In:		The entity ID of the husk that is pretending to be a corpse (0 will
//			pick a random one).
//
//	Returns:	The entity ID of the spawned husk.
//
EntityId ModuleInstanceResurrection::SpawnAdditionalHuskFromCorpse(
	const EntityId preferredCorpseEntityID /* = (EntityId)0 */)
{
	EntityId corpseEntityID;
	if (preferredCorpseEntityID != (EntityId)0)
	{
		corpseEntityID = preferredCorpseEntityID;
	}
	else
	{
		corpseEntityID = PickFakeCorpseWithLeastAmountOfAdditionalHusks();
	}

	Vec3 spawnWorldPos;
	IEntity* entity = gEnv->pEntitySystem->GetEntity(corpseEntityID);
	if (entity == NULL)
	{	// Safety code!
		CryLog("Mastermind '%s': No corpses available to resurrection, spawning Husk by cheating!", GetEntity()->GetName());			
		entity = GetEntity();
		if (entity == NULL)
		{	// This should never occur!
			assert(false);
			return (EntityId)0;
		}

		spawnWorldPos = entity->GetWorldPos() + Vec3(0.0f, 0.0f, g_CheatHuskSpawnZOffset);
	}
	else
	{
		spawnWorldPos = entity->GetWorldPos();
	}

	const Quat spawnOrientation = entity->GetWorldRotation();

	const EntityId newEntityID = SpawnHusk(entity, spawnWorldPos, spawnOrientation, 
		false); // No previous entity exists so no need to relink.

	MastermindHusk::CMastermindHuskEntity *entityExtension = m_OwnerInstance->GetHuskEntityExtension(newEntityID);
	if (entityExtension != NULL)
	{
		MastermindHusk::CMastermindHuskEntity *corpseEntityExtension = m_OwnerInstance->GetHuskEntityExtension(corpseEntityID);
		entityExtension->BeAdditionalHuskSpawnedFromCorpse(corpseEntityExtension);		
	}

	return newEntityID;
}


// ============================================================================
//	Pick the corpse with the least amount of additional husks that will be
//	spawned from it.
//
//	Returns:	The entity ID of selected corpse husk or 0 if none could be found!
//
EntityId ModuleInstanceResurrection::PickFakeCorpseWithLeastAmountOfAdditionalHusks() const
{
	assert(m_OwnerInstance != NULL);

	EntityId leastAdditionalEntityID = (EntityId)0;
	int leastAdditionalHuskAmount = INT_MAX;

	int additionalHusksAmount;
	EntityId entityID;
	MastermindHusk::CMastermindHuskEntity* corpseEntityExtension;
	FakeCorpseEntityIDs::const_iterator corpseIter = m_FakeCorpseEntityIDs.begin();
	FakeCorpseEntityIDs::const_iterator corpseEndIter = m_FakeCorpseEntityIDs.end();
	for (corpseIter = m_FakeCorpseEntityIDs.begin() ; corpseIter != corpseEndIter ; ++corpseIter)
	{
		entityID = *corpseIter;

		corpseEntityExtension = m_OwnerInstance->GetHuskEntityExtension(entityID);
		if (corpseEntityExtension != NULL)
		{
			additionalHusksAmount = corpseEntityExtension->GetAdditionalHusksSpawnedFromCorpseAmount();

			if (additionalHusksAmount < leastAdditionalHuskAmount)
			{
				leastAdditionalHuskAmount = additionalHusksAmount;
				leastAdditionalEntityID = entityID;
			}
		}
	}

	return leastAdditionalEntityID;
}



//<<< spruit: deprecated?
// ============================================================================
//	Fixate the resurrect target entities' positions.
//
void ModuleInstanceResurrection::FixateResurrectEntityPositions()
{
	assert(m_OwnerInstance != NULL);
	
	MastermindHusk::CMastermindHuskEntity* entityExtention;
	ModuleInstanceEntityInfos::const_iterator entityIter;
	ModuleInstanceEntityInfos::const_iterator entityIterEnd = m_ResurrectTargetEntities.end();
	for (entityIter = m_ResurrectTargetEntities.begin() ; entityIter != entityIterEnd ; ++entityIter)
	{
		entityExtention = m_OwnerInstance->GetHuskEntityExtension(entityIter->m_EntityID);
		if (entityExtention != NULL)
		{
			assert(entityIter->m_WorldPos.IsValid());
			entityExtention->FormationPosUpdated(entityIter->m_WorldPos);
		}
	}
}


// ============================================================================
//	Remove any invalid entities from the resurrect candidate list.
//
//	This function will basically prune all entities that no longer exist on the
//	world.
//
void ModuleInstanceResurrection::RemoveInvalidResurrectEntities()
{	
	assert(m_OwnerInstance->GetLockCounter() == 0);

	m_OwnerInstance->IncLockCounter();
	RemoveInvalidResurrectEntitiesHelper();
	m_OwnerInstance->DecLockCounter();
}


// ============================================================================
//	Helper: Remove any invalid entities from the resurrect candidate list.
//
//	This function will basically prune all entities that no longer exist on the
//	world.
//
void ModuleInstanceResurrection::RemoveInvalidResurrectEntitiesHelper()
{
	ModuleInstanceEntityInfos::iterator entityIter = m_ResurrectCandidateEntities.begin();
	while (entityIter != m_ResurrectCandidateEntities.end())
	{
		if (gEnv->pEntitySystem->GetEntity(entityIter->m_EntityID) == NULL)
		{
			entityIter = m_ResurrectCandidateEntities.erase(entityIter);
		}
		else
		{
			++entityIter;
		}
	}
}


// ============================================================================
//	Remove an entity from the list of the candidate entities.
//
//	In:		The ID of the target entity (0 will abort).
//	In:		The type (mrctidUndefined if unknown).
//
void ModuleInstanceResurrection::UnregisterResurrectionCandidate(
	const EntityId entityID,
	const ModuleResurrectableCandidateTypeID typeID)
{
	if (entityID == (EntityId)0)
	{
		return;
	}

	ModuleInstanceEntityInfos::iterator candidateIter;
	ModuleInstanceEntityInfos::iterator candidateIterEnd = m_ResurrectCandidateEntities.end();
	for (candidateIter = m_ResurrectCandidateEntities.begin() ; candidateIter != candidateIterEnd ; ++candidateIter)
	{
		if (candidateIter->m_EntityID == entityID)
		{
			m_ResurrectCandidateEntities.erase(candidateIter);
			break;
		}		
	}

	if (IsResurrectionCandidateDepleted(entityID, typeID))
	{
		gGameAIEnv.mastermindModule->UnregisterResurrectionCandidate(entityID);
	}
}


// ============================================================================
//	Query if the resurrection candidate has been depleted after taking part
//	of a resurrection sequence.
//
//	In:		The entity ID of the candidate (0 will abort!)
//	In:		The type (mrctidUndefined if unknown).
//
//	Returns:	True if the candidate has been depleted; false if we can
//				obtain more husks from it.
//
bool ModuleInstanceResurrection::IsResurrectionCandidateDepleted(
	const EntityId entityID, const ModuleResurrectableCandidateTypeID typeID) const
{
	if (entityID == (EntityId)0)
	{
		return false;
	}

	switch (typeID)
	{
	case mrctidUndefined:
	case mrctidActor:
		return true;
	
	case mrctidHuskReplenisher:
		return !g_MastermindHuskReplenisherHasInfiniteSupply;

	default:
		break;
	}

	// We should never get here!
	assert(false);
	return false;
}


// ============================================================================
//	Spawn a husk entity.
//
//	In:		The source entity (from which the husk is 'created' so to speak)
//			(NULL if unknown).
//	In:		The start position (in world-space).
//	In:		The start orientation (in world-space).
//	In:		True if we should try to relink effects and such from the old
//			source entity with the new husk entity; false if we should
//			create new ones.
//
//	Returns:	The entity ID of the spawned husk or 0 if we could not
//				spawn any.
//
EntityId ModuleInstanceResurrection::SpawnHusk(
	IEntity* sourceEntity, const Vec3& startPos, const Quat& startRotation,
	bool relinkFlag)
{
	assert(m_OwnerInstance != NULL);

	const EntityId newHuskEntityID = m_OwnerInstance->SpawnHusk(
		sourceEntity, startPos, startRotation);
	if (newHuskEntityID == (EntityId)0)
	{
		return newHuskEntityID;
	}

	// Relink the resurrection effect with this new entity, or create 
	// a new one in case we spawn multiple husks from a single corpse.
	int resurrectionLinkEffectIndex = -1;
	if (relinkFlag)
	{
		resurrectionLinkEffectIndex = FindResurrectionLinkEffectViaEntityID(sourceEntity->GetId());
	}
	else
	{
		resurrectionLinkEffectIndex = FindUnusedResurrectionLinkEffect();
	}
	if (resurrectionLinkEffectIndex >= 0)
	{
		m_ResurrectionLinkEffects[resurrectionLinkEffectIndex].SetEntityID(newHuskEntityID);
	}			

	return newHuskEntityID;
}


// ============================================================================
//	Get the index of a fake corpse entity via its ID.
//
//	In:		The entity ID of the Husk that is a fake corpse (0 will abort!)
//
//	Returns:	The index of the entity ID in m_FakeCorpseEntityIDs; or -1 if
//				it could not be found.
//
int ModuleInstanceResurrection::IndexOfFakeCorpseEntity(const EntityId entityID) const
{
	if (entityID == (EntityId)0)
	{
		return -1;
	}

	int index;
	int size = (int)m_FakeCorpseEntityIDs.size();
	for (index = 0 ; index < size ; index++)
	{
		if (m_FakeCorpseEntityIDs[index] == entityID)
		{
			return index;
		}
	}

	return -1;
}


// ============================================================================
//	Try to visually spawn a husk from a fake corpse if needed.
//
//	In:		The entity ID of the husk that is to be visually spawned (0 will
//			abort!)
//  In:		The entity of the corpse from which to spawn (NULL is invalid!)
//
void ModuleInstanceResurrection::TryVisuallySpawnHusksFromFakeCorpse(
	const EntityId huskEntityID,  IEntity* corpseEntity)
{
	assert(corpseEntity != NULL);

	IEntity* huskEntity = gEnv->pEntitySystem->GetEntity(huskEntityID);
	if (huskEntity == NULL)
	{
		return;
	}

	MastermindHusk::CMastermindHuskEntity *huskEntityExtension = m_OwnerInstance->GetHuskEntityExtension(huskEntity);
	if (huskEntityExtension == NULL)
	{
		return;
	}

	const EntityId corpseEntityID = corpseEntity->GetId();
	if (! (huskEntityExtension->IsSpawnedFromCorpseEntity(corpseEntityID)) )
	{
		return;
	}

	// Husk must spawn visually from the corpse!		
	const Vec3& corpseEntityPos = corpseEntity->GetWorldPos();
	const Quat initialOrientation = corpseEntity->GetWorldRotation();
	Matrix34 worldMatrix;
	worldMatrix.Set(Vec3Constants<float>::fVec3_One, initialOrientation, corpseEntity->GetWorldPos());
	huskEntity->SetWorldTM(worldMatrix);
	huskEntityExtension->FormationPosUpdated(corpseEntityPos);

	huskEntityExtension->BeLivingHusk();
	
	const int resurrectionLinkEffectIndex = FindUnusedResurrectionLinkEffect();
	if (resurrectionLinkEffectIndex >= 0)
	{
		m_ResurrectionLinkEffects[resurrectionLinkEffectIndex].SetEntityID(huskEntityID);
	}	
}


// ============================================================================
//	Remove all resurrection targets and unlock them so that other Masterminds 
//	may potentially try to resurrect them as well.
//
void ModuleInstanceResurrection::ClearAllResurrectTargets()
{
	assert(m_OwnerInstance != NULL);
	const EntityId ownerEntityID = m_OwnerInstance->GetEntityID();

	ModuleInstanceEntityInfos::const_iterator iter;
	ModuleInstanceEntityInfos::const_iterator endIter = m_ResurrectTargetEntities.end();
	for (iter = m_ResurrectTargetEntities.begin() ; iter != endIter; ++iter)
	{
		if (ShouldApplyResurrectionLockCandidateType(iter->m_TypeID))
		{
			gGameAIEnv.mastermindModule->UnlockResurrectionCandidate(iter->m_EntityID, ownerEntityID);
		}
	}

	m_ResurrectTargetEntities.resize(0);
}


// ============================================================================
//	Add a resurrection target and lock it so that other Masterminds will not
//	try to resurrect it as well.
//
//	In:		The information of the entity that is a resurrection target.
//
void ModuleInstanceResurrection::AddResurrectTarget(const ModuleInstanceEntityInfo& entityInfo)
{
	if (ShouldApplyResurrectionLockCandidateType(entityInfo.m_TypeID))
	{
		assert(m_OwnerInstance != NULL);
		const EntityId ownerEntityID = m_OwnerInstance->GetEntityID();

		gGameAIEnv.mastermindModule->LockResurrectionCandidate(entityInfo.m_EntityID, ownerEntityID);	
	}

	m_ResurrectTargetEntities.push_back(entityInfo);
}


// ============================================================================
//	Remove a resurrection target and unlock it so that other Masterminds may
//	potentially try to resurrect it as well.
//
//	In:		The iterator to the information of the entity that is a resurrection target.
//
void ModuleInstanceResurrection::RemoveResurrectTarget(ModuleInstanceEntityInfos::iterator& iter)
{
	if (ShouldApplyResurrectionLockCandidateType(iter->m_TypeID))
	{
		assert(m_OwnerInstance != NULL);
		const EntityId ownerEntityID = m_OwnerInstance->GetEntityID();
		gGameAIEnv.mastermindModule->UnlockResurrectionCandidate(iter->m_EntityID, ownerEntityID);
	}

	m_ResurrectTargetEntities.erase(iter);
}


// ============================================================================
//	Query if we should lock specific types of resurrection candidates.
//
//	In:		The resurrection candidate type ID (mrctidUndefined will abort!)
//
//	Returns:	True if we should apply a resurrection lock; otherwise false.
//
bool ModuleInstanceResurrection::ShouldApplyResurrectionLockCandidateType(
	const ModuleResurrectableCandidateTypeID typeID) const
{
	switch (typeID)
	{
	case mrctidUndefined:
		return false;

	case mrctidActor:
		return true;
		
	case mrctidHuskReplenisher:
		return !g_MastermindHuskReplenisherHasInfiniteSupply;
	}

	// We should never get here!
	assert(false);
	return false;
}


// Deprecated?
// ============================================================================
//	Get the closest 'refill station' entity.
//
//	Returns:	A pointer to the closest 'refill station' candidate entity; 
//				NULL if none is available.
//
IEntity* ModuleInstanceResurrection::GetClosestRefillStationEntity() const
{
	if (m_ResurrectCandidateEntities.empty())
	{
		return NULL;
	}

	const MastermindModule* mastermindModule = gGameAIEnv.mastermindModule;
	assert(mastermindModule != NULL);

	const EntityId masterminEntityID = GetEntityID();

	EntityId closestEntityID = (EntityId)0;
	ModuleInstanceEntityInfos::const_iterator entityIter;
	ModuleInstanceEntityInfos::const_iterator entityIterEnd = m_ResurrectCandidateEntities.end();
	for (entityIter = m_ResurrectCandidateEntities.begin() ; entityIter != entityIterEnd ; ++entityIter)
	{		
		if (!(mastermindModule->IsResurrectionCandidateLockedBy(entityIter->m_EntityID, masterminEntityID)))
		{
			if (CanCandidateProvideFullRefill(*entityIter))
			{
				closestEntityID = entityIter->m_EntityID;
				break;
			}
		}
	}

	return gEnv->pEntitySystem->GetEntity(closestEntityID);
}


// Deprecated?
// ============================================================================
//	Get the closest resurrectable candidate entity.
//
//	Returns:	A pointer to the closest ressurectable candidate entity; 
//				NULL if none is available.
//
IEntity* ModuleInstanceResurrection::GetClosestResurrectCandidateEntity() const
{
	if (m_ResurrectCandidateEntities.empty())
	{
		return NULL;
	}

	const MastermindModule* mastermindModule = gGameAIEnv.mastermindModule;
	assert(mastermindModule != NULL);

	const EntityId masterminEntityID = GetEntityID();

	EntityId closestEntityID = (EntityId)0;
	ModuleInstanceEntityInfos::const_iterator entityIter;
	ModuleInstanceEntityInfos::const_iterator entityIterEnd = m_ResurrectCandidateEntities.end();
	for (entityIter = m_ResurrectCandidateEntities.begin() ; entityIter != entityIterEnd ; ++entityIter)
	{
		if (!(mastermindModule->IsResurrectionCandidateLockedBy(entityIter->m_EntityID, masterminEntityID)))
		{
			if (!CanCandidateProvideFullRefill(*entityIter))
			{
				closestEntityID = entityIter->m_EntityID;
				break;
			}
		}
	}

	return gEnv->pEntitySystem->GetEntity(closestEntityID);
}


// ============================================================================
//	Query if a candidate entity can provide a full refill.
//
//	In:			The candidate entity information.
//
//	Returns:	True if the candidate entity can serve as a 'refill station';
//				Otherwise false.
//
bool ModuleInstanceResurrection::CanCandidateProvideFullRefill(const ModuleInstanceEntityInfo& entityInfo) const
{
	return (entityInfo.m_HusksAmount >= GetConfig().m_ReplenisherStationHuskThreshold);
}


// ============================================================================
//	Query if a resurrection candidate entity is allowed as preferred target
//	for an actual resurrection.
//
//	In:		The entity info.
//	In:		The resurrection filter.
//
//	Returns:	True if allowed; otherwise false.
//
bool ModuleInstanceResurrection::IsEntityAllowedAsPreferredTargetEntity(
	const ModuleInstanceEntityInfo& entityInfo, 
	const ResurrectionFilter resurrectionFilter)
{
	switch (resurrectionFilter)
	{
	case ResurrectionFilter_Any:
		break;

	case ResurrectionFilter_HuskReplenisherOnly:
		if (entityInfo.m_TypeID != mrctidHuskReplenisher)
		{
			return false;
		}
		break;

	default:
		// We should never get here!
		assert(false);
		return false;
	}

	if (gGameAIEnv.mastermindModule->IsResurrectionCandidateLocked(entityInfo.m_EntityID))
	{
		return false;
	}

	return true;
}


// ============================================================================
//	Set the resurrection state.
//
//	In:		The resurrection state.
//
void ModuleInstanceResurrection::SetResurrectionState(ResurrectionState newState)
{
	if (m_ResurrectionState == newState)
	{
		return;
	}

	const bool prevSequenceLockFlag = (m_ResurrectionState != rsIdle);
	const bool newSequenceLockFlag = (newState != rsIdle);
	if (prevSequenceLockFlag != newSequenceLockFlag)
	{
		if (newSequenceLockFlag)
		{
			m_OwnerInstance->SendSignalForced(GetConfig().m_ResurrectionSequenceLockSignal);
		}
		else
		{
			m_OwnerInstance->SendSignalForced(GetConfig().m_ResurrectionSequenceUnlockSignal);
		}
	}

	switch (m_ResurrectionState)
	{
	case rsIdle:
	case rsLeadInDelay:
	case rsCoverCorpsesWithParticles:
		break;

	case rsReplaceCorpsesWithFakes:
		StopAllCoverCorpseEffects();
		break;

	case rsAnimatedLifting:
	case rsLifting:
		StopAllResurrectionLiftingEffects();		
		break;

	case rcWaitForConversionVisible:		
		break;

	case rsExtractHuskFromFakeCorpses:		
		break;

	case rsWaitBeforePull:		
	case rsPullIntoFormation:
	case rsSyncIntoFormation:
		break;

	case rsInFormation:
		ClearAllResurrectTargets();
		SignalOwnerAboutResurrectionOpportunities();
		break;

	case rsSpawnInstantly:
		break;

	default:
		// We should never get here!
		assert(false);
		break;
	}

	m_ResurrectionState = newState;
	switch (newState)
	{
	case rsIdle:		
		StopAllEffects(); // Safety code.
		ClearAllResurrectTargets(); // (In case the resurrection got aborted!)
		m_HuskSpawnMastermindAnimationsSynchedFlag = false;
		break;

	case rsLeadInDelay:
		for (int index = 0 ; index < g_MaxHusksAmount ; index++)
		{
			m_ResurrectionLinkEffects[index].SetLightningEffect(
				&(m_OwnerInstance->GetConfig().m_LightningEffectResurrectionLink));
		}

		m_OwnerInstance->KillAllSlaveHusks(); // (Safety code).
		m_HuskSpawnMastermindAnimationsSynchedFlag = false;
		m_ResurrectionTimer = g_HuskResurrectionLeadInDelay;		
		break;

	case rsCoverCorpsesWithParticles:
		ShowAllCoverCorpseEffects();
		m_ResurrectionTimer = g_HuskResurrectionStartCoverCorpsesWithParticlesDelay;
		break;

	case rsReplaceCorpsesWithFakes:
		m_HuskSpawnRemaining = GetHuskAfterResurrectionAmount();
		m_FakeCorpseEntityIDs.resize(0);
		m_ResurrectionTimer = g_HuskResurrectionMinReplaceCorpsesWithFakesDuration;
		break;

	case rsAnimatedLifting:
		AssignResurrectionLinkEffectsToFakeCorpses();
		m_ResurrectionTimer = g_HuskResurrectionAnimationLiftingDuration;
		break;

	case rsLifting:
		m_LiftingBaseVelocity = 0.0f;		
		m_ResurrectionTimer = g_HuskResurrectionLiftingDuration;
		break;

	case rcWaitForConversionVisible:
		m_FirstConvertCorpseEntityID = (EntityId)0;
		m_ResurrectionTimer = g_HuskResurrectionMaxDelayForConversionVisible;
		break;

	case rsExtractHuskFromFakeCorpses:
		{
			// Switch to the normal lightning effects because these are a bit more subtle,
			// and will look better if we have 20 or so.
			for (int index = 0 ; index < g_MaxHusksAmount ; index++)
			{
				m_ResurrectionLinkEffects[index].SetLightningEffect(
					&(m_OwnerInstance->GetConfig().m_LightningEffectBetweenHandsAndHusksInCombat));
			}

			IEntity* entity = GetEntity();
			assert(entity != NULL);
			EntityScripts::CallScriptFunction(entity, entity->GetScriptTable(), 
				"ResurrectionAniHusksForming");
		}
		m_ResurrectionTimer = 0.0f;
		break;

	case rsWaitBeforePull:
		m_OwnerInstance->SetHuskMovementSmoothingFactor(0.0f, ModuleInstanceHuskInfo::sidSpawned); // (Ugly way to keep them floating in mid-air for now).
		m_ResurrectionTimer = g_HuskResurrectionPullIntoFormationDelay;		
		break;

	case rsPullIntoFormation:
		m_OwnerInstance->ChangeHusksStatesInto(ModuleInstanceHuskInfo::sidSpawned, ModuleInstanceHuskInfo::sidMovingIntoFormation);		
		m_OwnerInstance->AllHusksAreBeingPulledIntoFormation();
		m_ResurrectionTimer = g_HuskResurrectionPullIntoFormationDuration;
		m_OwnerInstance->ApplyDefaultFormationDistributionAfterResurrection();		
	break;

	case rsSyncIntoFormation:
		m_ResurrectionTimer = g_HuskResurrectionSyncIntoFormationDuration;
		break;

	case rsInFormation:
		StopAllResurrectionHuskBirthEffects();
		m_OwnerInstance->ChangeHusksStatesInto(ModuleInstanceHuskInfo::sidMovingIntoFormation, ModuleInstanceHuskInfo::sidInFormation);		
		m_OwnerInstance->SetHuskMovementSmoothingFactor(g_HuskFormationNormalSmoothingFactor);

		StopAllResurrectionHandEffects();
		StopAllResurrectionLinkEffects();

		// We have now reached the end of the resurrection state, so just return to 
		// idle again and progress to the next combat phase.
		SetResurrectionState(rsIdle);
		m_OwnerInstance->ResurrectionSequenceCompleted();
		break;

	case rsSpawnInstantly:
		m_HuskSpawnRemaining = GetHuskAfterResurrectionAmount();
		m_FakeCorpseEntityIDs.resize(0);
		break;

	default:
		// We should never get here!
		assert(false);
		break;
	}
}


// ============================================================================
//	Progress the resurrection sequence.
//
//	In:		The amount of time that has elapsed since the last frame (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceResurrection::ProgressResurrection(const float frameTime)
{
	RemoveInvalidResurrectEntities();

	ProgressResurrectionHelper(frameTime);
}


// ============================================================================
//	Helper: Progress the resurrection sequence.
//
//	In:		The amount of time that has elapsed since the last frame (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceResurrection::ProgressResurrectionHelper(const float frameTime)
{
	ProgressResurrectionState(frameTime);
}


// ============================================================================
//	Progress the resurrection state.
//
//	In:		The amount of time that has elapsed since the last frame (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceResurrection::ProgressResurrectionState(const float frameTime)
{
	switch (m_ResurrectionState)
	{
	case rsIdle:		
		break;

	case rsLeadInDelay:
		ProgressResurrectionLeadInDelay(frameTime);
		break;

	case rsCoverCorpsesWithParticles:
		ProgressCoverCorpsesWithParticles(frameTime);
		break;

	case rsReplaceCorpsesWithFakes:
		ProgressReplaceCorpsesWithFakes(frameTime);
		break;

	case rsAnimatedLifting:
		ProgressResurrectionAnimatedLifting(frameTime);
		break;
	
	case rsLifting:
		ProgressResurrectionLifting(frameTime);
		break;

	case rcWaitForConversionVisible:
		ProgressResurrectionWaitForConversionVisible(frameTime);
		break;

	case rsExtractHuskFromFakeCorpses:
		ProgressResurrectionExtractHuskFromFakeCorpses(frameTime);
		break;

	case rsWaitBeforePull:
		ProgressResurrectionWaitBeforePull(frameTime);
		break;

	case rsPullIntoFormation:
		ProgressResurrectionPullIntoFormation(frameTime);
		break;

	case rsSyncIntoFormation:
		ProgressResurrectionSyncIntoFormation(frameTime);
		break;

	case rsInFormation:
		ProgressResurrectionInFormation(frameTime);
		break;

	case rsSpawnInstantly:
		ProgressSpawnInstantly(frameTime);
		break;

	default:
		// We should never get here!
		assert(false);
		break;
	}
}


// ============================================================================
//	Progress resurrection: Lead-in delay before doing anything.
//
//	In:		The amount of time that has elapsed since the last frame (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceResurrection::ProgressResurrectionLeadInDelay(const float frameTime)
{
	if (frameTime >= m_ResurrectionTimer)
	{
		SetResurrectionState(rsCoverCorpsesWithParticles);
		return;
	}
		
	m_ResurrectionTimer -= frameTime;	
}


// ============================================================================
//	Progress resurrection: Start covering corpses with particles.
//
//	In:		The amount of time that has elapsed since the last frame (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceResurrection::ProgressCoverCorpsesWithParticles(const float frameTime)
{
	if (frameTime >= m_ResurrectionTimer)
	{
		SetResurrectionState(rsReplaceCorpsesWithFakes);
		return;
	}

	m_ResurrectionTimer -= frameTime;	
}


// ============================================================================
//	Progress resurrection: Replace corpses with fakes.
//
//	In:		The amount of time that has elapsed since the last frame (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceResurrection::ProgressReplaceCorpsesWithFakes(const float frameTime)
{
	const float timeRemaining = m_ResurrectionTimer - frameTime;
	m_ResurrectionTimer = timeRemaining;

	if (m_HuskSpawnRemaining > 0)
	{
		ResurrectNextTargetEntity();
		m_HuskSpawnRemaining--;
	}
	else
	{
		if (timeRemaining <= 0.0f)
		{
			SetResurrectionState(rsAnimatedLifting);
		}
	}
}


// ============================================================================
//	Progress resurrection: Animated lifting the bodies from the floor.
//
//	In:		The amount of time that has elapsed since the last frame (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceResurrection::ProgressResurrectionAnimatedLifting(const float frameTime)
{	
	ShowAllResurrrectionHuskLiftingEffects();
	
	const bool lastFrameFlag = (frameTime >= m_ResurrectionTimer);
	float timeRemaining;
	if (lastFrameFlag)
	{
		timeRemaining = m_ResurrectionTimer;
		m_ResurrectionTimer = 0.0f;
	}
	else
	{
		timeRemaining = frameTime;
		m_ResurrectionTimer -= frameTime;
	}

	if (lastFrameFlag)
	{
		SetResurrectionState(rsLifting);
		return;
	}
}


// ============================================================================
//	Progress resurrection: Lifting the bodies from the floor.
//
//	In:		The amount of time that has elapsed since the last frame (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceResurrection::ProgressResurrectionLifting(const float frameTime)
{	
 	ShowAllResurrrectionHuskLiftingEffects();

	ShowAllDismemberCorpseEffects();

	const bool lastFrameFlag = (frameTime >= m_ResurrectionTimer);
	float timeRemaining;
	if (lastFrameFlag)
	{
		timeRemaining = m_ResurrectionTimer;
		m_ResurrectionTimer = 0.0f;
	}
	else
	{
		timeRemaining = frameTime;
		m_ResurrectionTimer -= frameTime;
	}

	ProgressFormationLifting(frameTime);

	if (lastFrameFlag)
	{
		SetResurrectionState(rcWaitForConversionVisible);
		return;
	}
}


// ============================================================================
//	Progress resurrection: Wait for that perfect 'kodak moment' where the player
//	can see a corpse being converted to a Husk.
//
//	In:		The amount of time that has elapsed since the last frame (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceResurrection::ProgressResurrectionWaitForConversionVisible(const float frameTime)
{
	ProgressFormationLifting(frameTime);

	const bool timeOutFlag = (m_ResurrectionTimer <= frameTime);
	const EntityId corpseEntityID = GetCorpseEntityIDThatIsVisibleByPlayer();
	const bool canSpawnHusksVisuallyFlag = ( (corpseEntityID != (EntityId)0) && m_HuskSpawnMastermindAnimationsSynchedFlag);
	if (canSpawnHusksVisuallyFlag || timeOutFlag)
	{
		m_FirstConvertCorpseEntityID = corpseEntityID;
		SetResurrectionState(rsExtractHuskFromFakeCorpses);			
		return;
	}
	
	m_ResurrectionTimer -= frameTime;
}


// ============================================================================
//	Progress resurrection: Extract Husks from fake corpses.
//
//	In:		The amount of time that has elapsed since the last frame (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceResurrection::ProgressResurrectionExtractHuskFromFakeCorpses(const float frameTime)
{
	ProgressFormationLifting(frameTime);

	if (m_ResurrectionTimer > frameTime)
	{
		m_ResurrectionTimer -= frameTime;
		return;
	}

	// Gibbing one per frame (or slower) (just to be sure we don't cause massive CPU
	// usage spikes).
	m_ResurrectionTimer = Random(g_HuskResurrectionNextHuskConversionMinDelay, g_HuskResurrectionNextHuskConversionMaxDelay);

	const EntityId corpseEntityID = SelectCorpseEntityToConvertToHusks();
	if (corpseEntityID == (EntityId)0)
	{
		SetResurrectionState(rsWaitBeforePull);			
		return;
	}

	// Let the husk switch rendering from 'corpse' to 'normal'.
	MastermindHusk::CMastermindHuskEntity *huskEntityExtension = m_OwnerInstance->GetHuskEntityExtension(corpseEntityID);	
	if (huskEntityExtension != NULL)
	{
		// The animations might have shifted the pivot of the the corpse, so be sure to spawn
		// where the body is visually seen in world-space
		Vec3 pivotWorldPos;
		if (huskEntityExtension->RetrieveResurrectionEffectPivotOnEntity(&pivotWorldPos))
		{
			IEntity* huskEntity = huskEntityExtension->GetEntity();
			Matrix34 worldMatrix = huskEntity->GetWorldTM();
			worldMatrix.SetTranslation(pivotWorldPos);
			huskEntity->SetWorldTM(worldMatrix);
		}
		huskEntityExtension->BeLivingHusk();
	}

	IEntity* corpseHuskEntity = huskEntityExtension->GetEntity();
	
	// And do the same for all the Husks that should be spawned from the same corpse.		
	const ModuleInstanceHuskInfos& huskEntities = m_OwnerInstance->GetHuskInfos();
	ModuleInstanceHuskInfos::const_iterator huskEntityIter;
	ModuleInstanceHuskInfos::const_iterator huskEntityEndIter = huskEntities.end();
	for (huskEntityIter = huskEntities.begin() ; huskEntityIter != huskEntityEndIter ; ++huskEntityIter)
	{
		TryVisuallySpawnHusksFromFakeCorpse(huskEntityIter->m_EntityID, corpseHuskEntity);
	}
	
	ShowAllGibCorpseEffects();
}


// ============================================================================
//	Progress resurrection: Wait before pulling the Husks into formation.
//
//	In:		The amount of time that has elapsed since the last frame (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceResurrection::ProgressResurrectionWaitBeforePull(const float frameTime)
{
	ShowAllResurrrectionHuskBirthEffects();

	m_ResurrectionTimer -= frameTime;	
	if (m_ResurrectionTimer <= 0.0f)
	{
		SetResurrectionState(rsPullIntoFormation);		
		return;
	}
}


// ============================================================================
//	Progress resurrection: Pulling the husks into formation.
//
//	In:		The amount of time that has elapsed since the last frame (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceResurrection::ProgressResurrectionPullIntoFormation(const float frameTime)
{
	const float maxSmoothingFactor = g_HuskFormationIntoFormationmoothingFactor;

	// Slowly move the husk movement smoothing factor to its maximum so that the
	// new husks are pulled into position.
	m_ResurrectionTimer -= frameTime;
	float timePassed = g_HuskResurrectionPullIntoFormationDuration - m_ResurrectionTimer;
	const bool lastFrameFlag = (timePassed >= g_HuskResurrectionPullIntoFormationDuration);
	if (lastFrameFlag)
	{
		timePassed = g_HuskResurrectionPullIntoFormationDuration;
	}

	float interpol;
	if (g_HuskResurrectionPullIntoFormationDuration > 0.0f)
	{
		interpol = timePassed / g_HuskResurrectionPullIntoFormationDuration;
	}
	else
	{
		interpol = 1.0f;
	}

	const float huskMoveSmoothingFactor = interpol * maxSmoothingFactor;

	m_OwnerInstance->SetHuskMovementSmoothingFactor(huskMoveSmoothingFactor, ModuleInstanceHuskInfo::sidMovingIntoFormation);

	if (lastFrameFlag)
	{
		SetResurrectionState(rsSyncIntoFormation);
		return;
	}
}


// ============================================================================
//	Progress resurrection: Synchronizing the husks with their actual formation position.
//
//	In:		The amount of time that has elapsed since the last frame (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceResurrection::ProgressResurrectionSyncIntoFormation(const float frameTime)
{
	const float minSmoothingFactor = g_HuskFormationIntoFormationmoothingFactor;
	const float maxSmoothingFactor = g_HuskFormationSyncFormationmoothingFactor;

	// Slowly move the husk movement smoothing factor to its maximum so that the
	// new husks are pulled into position.
	m_ResurrectionTimer -= frameTime;
	float timePassed = g_HuskResurrectionSyncIntoFormationDuration - m_ResurrectionTimer;
	const bool lastFrameFlag = (timePassed >= g_HuskResurrectionSyncIntoFormationDuration);
	if (lastFrameFlag)
	{
		timePassed = g_HuskResurrectionSyncIntoFormationDuration;
	}
	float interpol;
	if (g_HuskResurrectionSyncIntoFormationDuration > 0.0f)
	{
		interpol = timePassed / g_HuskResurrectionSyncIntoFormationDuration;
	}
	else
	{
		interpol = 1.0f;
	}

	const float huskMoveSmoothingFactor = minSmoothingFactor + (interpol * (maxSmoothingFactor - minSmoothingFactor));

	m_OwnerInstance->SetHuskMovementSmoothingFactor(huskMoveSmoothingFactor, ModuleInstanceHuskInfo::sidMovingIntoFormation);

	if (lastFrameFlag)
	{
		SetResurrectionState(rsInFormation);
		return;
	}
}


// ============================================================================
//	Progress resurrection: Husks are in formation.
//
//	In:		The amount of time that has elapsed since the last frame (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceResurrection::ProgressResurrectionInFormation(const float frameTime)
{
	if (m_OwnerInstance->GetHusksAmount() <= 0)
	{
		SetResurrectionState(rsIdle);		
	}
}


// ============================================================================
//	Progress resurrection: Spawn husks instantly.
//
//	In:		The amount of time that has elapsed since the last frame (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceResurrection::ProgressSpawnInstantly(const float frameTime)
{
	IEntity* ownerEntity = m_OwnerInstance->GetEntity();
	assert(ownerEntity != NULL);
	Vec3 spawnWorldPos = ownerEntity->GetWorldPos() + Vec3(0.0f, 0.0f, g_CheatHuskSpawnZOffset);
	Quat spawnWorldRotation = ownerEntity->GetWorldRotation();

	// Spawn one husk per frame to avoid drop in frame-rate.
	if (m_HuskSpawnRemaining > 0)
	{
		// We are going to bypass the normal spawning logic because the Husks doesn't
		// need to be part of the spinning sequence or anything else.
		const EntityId newHuskEntityID = m_OwnerInstance->SpawnHusk(
			NULL, // 'Anonymous' source entity.
			spawnWorldPos, spawnWorldRotation);
		if (newHuskEntityID != (EntityId)0)
		{
			// We only need one husk to pretend to be the corpse as we are resurrecting it.
			// The other husks will only become visible later during the 'conversion visualization'.
			assert(m_OwnerInstance != NULL);
			MastermindHusk::CMastermindHuskEntity *entityExtension = m_OwnerInstance->GetHuskEntityExtension(newHuskEntityID);
			if (entityExtension != NULL)
			{	
				entityExtension->BeInstantlySpawnedHusk(); // Just to mimic the normal spawning procedure.
				entityExtension->BeLivingHusk();
				entityExtension->BeingPulledIntoMastermindsFormation();
			}
		}

		m_HuskSpawnRemaining--;
	}
	else
	{
		// We have to fake certain husk states in order to finalize the resurrection sequence.
		m_OwnerInstance->ForceHusksStatesInto(ModuleInstanceHuskInfo::sidInFormation);		
		m_OwnerInstance->ApplyDefaultFormationDistributionAfterResurrection();
		SetResurrectionState(rsInFormation);	
	}
}


// ============================================================================
//	Stop all effects.
//
void ModuleInstanceResurrection::StopAllEffects()
{
	StopAllResurrectionLinkEffects();
	StopAllResurrectionHandEffects();
	StopAllCoverCorpseEffects();
	StopAllDismemberCorpseEffects();
	StopAllGibCorpseEffects();
	StopAllResurrectionLiftingEffects();
	StopAllResurrectionHuskBirthEffects();
}


// ============================================================================
//	Purge all the effects (this will also release all resources).
//
void ModuleInstanceResurrection::PurgeAllEffects()
{
	PurgeAllResurrectionLinkEffects();
	PurgeAllResurrectionHandEffects();
	PurgeAllCoverCorpseEffects();
	PurgeAllDismemberCorpseEffects();
	PurgeAllGibCorpseEffects();
	PurgeAllResurrectionLiftingEffects();
	PurgeAllResurrectionHuskBirthEffects();
}


// ============================================================================
//	Purge all resurrection link effects.
//
//	This function will release all resources also!
//
void ModuleInstanceResurrection::PurgeAllResurrectionLinkEffects()
{
	int index;

	for (index = 0 ; index < g_MaxHusksAmount ; index++)
	{
		MastermindInstanceHandToEntityLinkedEffect& linkEffect = m_ResurrectionLinkEffects[index];
		linkEffect.ReleaseAll();
		linkEffect.SetEntityID((EntityId)0);
	}	
}


// ============================================================================
//	Stop all resurrection link effects and mark them as 'unused'.
//
void ModuleInstanceResurrection::StopAllResurrectionLinkEffects()
{
	int index;

	for (index = 0 ; index < g_MaxHusksAmount ; index++)
	{
		MastermindInstanceHandToEntityLinkedEffect& linkEffect = m_ResurrectionLinkEffects[index];
		linkEffect.StopEmitter();
		linkEffect.SetEntityID((EntityId)0);
	}	
}


// ============================================================================
//	Start or progress all resurrection hand effects.
//
//  In:   The hands information.
//
void ModuleInstanceResurrection::StartOrProgressAllResurrectionHandEffects(
	const ModuleInstanceHandsInfo& handsInfo)
{
	int index;

	for (index = 0 ; index < MastermindHandIndex_TotalAmount ; index++)
	{
		MastermindInstanceSimpleEffect& effect = m_ResurrectionHandEffects[index];
		effect.SetPosition(handsInfo.m_HandPos[index]);
		effect.Update();
	}
}


// ============================================================================
//	Purge all resurrection hand effects.
//
//	This function will release all resources also!
//
void ModuleInstanceResurrection::PurgeAllResurrectionHandEffects()
{
	int index;

	for (index = 0 ; index < MastermindHandIndex_TotalAmount ; index++)
	{
		m_ResurrectionHandEffects[index].ReleaseAll();
	}	
}


// ============================================================================
//	Stop all resurrection hand effects.
//
void ModuleInstanceResurrection::StopAllResurrectionHandEffects()
{
	int index;

	for (index = 0 ; index < MastermindHandIndex_TotalAmount ; index++)
	{
		m_ResurrectionHandEffects[index].StopEmitter();
	}
}


// ============================================================================
//	Assign resurrection link effects to all the fake corpse entities.
//
void ModuleInstanceResurrection::AssignResurrectionLinkEffectsToFakeCorpses()
{
	StopAllResurrectionLinkEffects();

	ModuleInstanceHandsInfo handInfo;
	assert(m_OwnerInstance != NULL);
	m_OwnerInstance->RetrieveMastermindHandsInfo(&handInfo);

	int linkIndex;
	IEntity* targetEntity = NULL;
	EntityId targetEntityID;
	FakeCorpseEntityIDs::const_iterator targetIter;
	FakeCorpseEntityIDs::const_iterator targetIterEnd = m_FakeCorpseEntityIDs.end();
	for (targetIter = m_FakeCorpseEntityIDs.begin() ; targetIter != targetIterEnd ; ++targetIter)
	{	
		targetEntityID = *targetIter;
		targetEntity = gEnv->pEntitySystem->GetEntity(targetEntityID);
		if (targetEntity != NULL)
		{
			linkIndex = FindUnusedResurrectionLinkEffect();
			if (linkIndex >= 0)
			{
				MastermindInstanceHandToEntityLinkedEffect& linkEffect = m_ResurrectionLinkEffects[linkIndex];
				linkEffect.SetEntityID(targetEntityID);
				linkEffect.SetHandIndex(handInfo.FindClosesthand(targetEntity->GetWorldPos()));
			}		
		}
	}

	// Make sure all hands are connected.
	for (int handIndex = 0 ; handIndex < MastermindHandIndex_TotalAmount ; handIndex++)
	{
		const int assignedLinkIndex = IndexOfHuskCombatLinkedEffectForHand((MastermindHandIndex)handIndex);
		if (assignedLinkIndex < 0)
		{
			const EntityId closestCorpseEntityID = GetFakeCorpseEntityClosestToPos(handInfo.m_HandPos[handIndex]);
			if (closestCorpseEntityID != (EntityId)0)
			{
				const int freeLinkIndex = FindUnusedResurrectionLinkEffect();
				if (freeLinkIndex >= 0)
				{
					MastermindInstanceHandToEntityLinkedEffect& linkEffect = m_ResurrectionLinkEffects[freeLinkIndex];
					linkEffect.SetEntityID(closestCorpseEntityID);
					linkEffect.SetHandIndex((MastermindHandIndex)handIndex);
				}
			}
		}
	}
}


// ============================================================================
//	Find a resurrection linked effect via an entity ID.
//
//	In:		The entity ID (0 will abort!)
//
//	Returns:	The index of the corresponding resurrection linked effect entry\
//				or -1 if none could be found.
//
int ModuleInstanceResurrection::FindResurrectionLinkEffectViaEntityID(const EntityId entityID) const
{
	int index;
	for (index = 0 ; index < g_MaxHusksAmount ; index++)
	{
		if (m_ResurrectionLinkEffects[index].GetEntityID() == entityID)
		{
			return index;
		}
	}

	return -1;
}


// ============================================================================
//	Find an unused resurrection linked effect.
//
//	Returns:	The index of an an unused resurrection linked effect entry or
//				-1 if none could be obtained.
//
int ModuleInstanceResurrection::FindUnusedResurrectionLinkEffect() const
{
	int index;
	for (index = 0 ; index < g_MaxHusksAmount ; index++)
	{
		if (!m_ResurrectionLinkEffects[index].IsUsed())
		{
			return index;
		}
	}

	return -1;
}


// ============================================================================
//	Get the first index of the Husk combat linked effect that has been assigned 
//	to a specific hand.
//
//	In:		The hand index (MastermindHandIndex_Invalid will abort!)
//
//	Returns:	The corresponding Husk combat linked effect index or -1 if none could
//				be found.
//
int ModuleInstanceResurrection::IndexOfHuskCombatLinkedEffectForHand(const MastermindHandIndex handIndex) const
{
	if (handIndex == MastermindHandIndex_Invalid)
	{
		return -1;
	}

	for (int effectIndex = 0 ; effectIndex < g_MaxHusksAmount ; effectIndex++)
	{
		const MastermindInstanceHandToEntityLinkedEffect& effect = m_ResurrectionLinkEffects[effectIndex];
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
//	Get the fake corpse entity ID that is closes to a world-space position.
//
//	In:		The world-space position.
//
//	Returns:	The entity ID or 0 it none could be found.
//
EntityId ModuleInstanceResurrection::GetFakeCorpseEntityClosestToPos(const Vec3& worldPos) const
{
	float closestDistanceSq = FLT_MAX;
	EntityId closestEntityID = (EntityId)0;

	FakeCorpseEntityIDs::const_iterator corpseIter;
	FakeCorpseEntityIDs::const_iterator corpseIterEnd = m_FakeCorpseEntityIDs.end();
	for (corpseIter = m_FakeCorpseEntityIDs.begin() ; corpseIter != corpseIterEnd ; ++corpseIter)
	{	
		const EntityId corpseEntityID = *corpseIter;
		IEntity* corpseEntity = gEnv->pEntitySystem->GetEntity(corpseEntityID);
		if (corpseEntity != NULL)
		{
			const float distanceSq = Distance::Point_PointSq(worldPos, corpseEntity->GetWorldPos());
			if (distanceSq < closestDistanceSq)
			{
				closestEntityID = corpseEntityID;
			}
		}
	}

	return closestEntityID;
}


// ============================================================================
//	Progress all resurrection linked effects (if needed).
//
//  In:		The hand information.
//
void ModuleInstanceResurrection::ProgressAllResurrectionLinkEffects(
	const ModuleInstanceHandsInfo& handInfo)
{
	int index;
	for (index = 0 ; index < g_MaxHusksAmount ; index++)
	{
		ProgressResurrectionLinkEffect(m_ResurrectionLinkEffects[index], handInfo);
	}
}


// ============================================================================
//	Progress a resurrection link effect (if needed).
//
//	In,out:     The linked effect.
//	In:         The Mastermind hand information.
//
void ModuleInstanceResurrection::ProgressResurrectionLinkEffect(
	MastermindInstanceHandToEntityLinkedEffect& effect,
	const ModuleInstanceHandsInfo& handInfo)
{
	if (!effect.IsUsed())
	{
		return;
	}

	Vec3 effectWorldPos;
	if (!RetrieveResurrectionEffectPivotOnEntity(effect.GetEntityID(), &effectWorldPos))
	{
		effect.StopEmitter();
		return;
	}

	MastermindHandIndex handIndex = effect.GetHandIndex();
	if (handIndex == MastermindHandIndex_Invalid)
	{
		handIndex = handInfo.FindClosesthand(effectWorldPos);
		effect.SetHandIndex(handIndex);
	}
	effect.BetweenPoints(handInfo.m_HandPos[handIndex], effectWorldPos);
	effect.Update();
}


// ============================================================================
//	Purge all resurrection lifting effects.
//
//	This function will release all resources also!
//
void ModuleInstanceResurrection::PurgeAllResurrectionLiftingEffects()
{
	int index;

	for (index = 0 ; index < g_MaxHusksAmount ; index++)
	{
		m_ResurrectionLiftingEffects[index].ReleaseAll();
	}	
}


// ============================================================================
//	Stop all resurrection lifting effects.
//
void ModuleInstanceResurrection::StopAllResurrectionLiftingEffects()
{
	int index;

	for (index = 0 ; index < g_MaxHusksAmount ; index++)
	{
		m_ResurrectionLiftingEffects[index].StopEmitter();
	}	
}


// ============================================================================
//	Show all resurrection husk lifting effects.
//
void ModuleInstanceResurrection::ShowAllResurrrectionHuskLiftingEffects()
{
	int effectIndex = 0;
	FakeCorpseEntityIDs::iterator iter;
	FakeCorpseEntityIDs::iterator iterEnd = m_FakeCorpseEntityIDs.end();
	for (iter = m_FakeCorpseEntityIDs.begin() ; iter != iterEnd ; ++iter)
	{
		IEntity* entity = gEnv->pEntitySystem->GetEntity(*iter);
		if (entity != NULL)
		{
			// A bit ugly because we don't specifically assign an emitter per target,
			// but these should never change during this phase anyways.		
			MastermindInstanceSimpleEffect& simpleEffect = m_ResurrectionLiftingEffects[effectIndex];

			Vec3 effectWorldPos;
			if (!RetrieveResurrectionEffectPivotOnEntity(entity->GetId(), &effectWorldPos))
			{
				simpleEffect.StopEmitter();
			}
			else
			{
				simpleEffect.SetPosition(effectWorldPos);
				simpleEffect.Update();
			}
			effectIndex++;
		}
	}
}


// ============================================================================
//	Purge all cover corpse effects.
//
//	This function will release all resources also!
//
void ModuleInstanceResurrection::PurgeAllCoverCorpseEffects()
{
	int index;

	for (index = 0 ; index < g_MaxHusksAmount ; index++)
	{
		m_ResurrectionCoverCorpseEffects[index].ReleaseAll();
	}	
}


// ============================================================================
//	Stop all cover corpse effects.
//
void ModuleInstanceResurrection::StopAllCoverCorpseEffects()
{
	int index;

	for (index = 0 ; index < g_MaxHusksAmount ; index++)
	{
		m_ResurrectionCoverCorpseEffects[index].StopEmitter();
	}	
}


// ============================================================================
//	Show all cover corpse effects.
//
void ModuleInstanceResurrection::ShowAllCoverCorpseEffects()
{
	int effectIndex = 0;

	// Processing the arrays in this order will keep the effects in the same order
	// (see how ResurrectEntities() manipulates these arrays).
	FakeCorpseEntityIDs::const_iterator iterFakeCorpse;
	FakeCorpseEntityIDs::const_iterator iterEndFakeCorpse = m_FakeCorpseEntityIDs.end();
	for (iterFakeCorpse = m_FakeCorpseEntityIDs.begin() ; iterFakeCorpse != iterEndFakeCorpse ; ++iterFakeCorpse)
	{
		IEntity* entity = gEnv->pEntitySystem->GetEntity(*iterFakeCorpse);
		if (entity != NULL)
		{	// A bit ugly because we don't specifically assign an emitter per target,
			// but these should never change during this phase anyways.		
			MastermindInstanceSimpleEffect& simpleEffect = m_ResurrectionCoverCorpseEffects[effectIndex];
			simpleEffect.SetPosition(entity->GetWorldPos());
			simpleEffect.Update();
			effectIndex++;
		}
	}

	ModuleInstanceEntityInfos::const_iterator iterResurrectionTarget;
	ModuleInstanceEntityInfos::const_iterator iterEndResurrectionTarget = m_ResurrectTargetEntities.end();
	for (iterResurrectionTarget = m_ResurrectTargetEntities.begin() ; iterResurrectionTarget != iterEndResurrectionTarget ; ++iterResurrectionTarget)
	{
		// A bit ugly because we don't specifically assign an emitter per target,
		// but these should never change during this phase anyways.		
		MastermindInstanceSimpleEffect& simpleEffect = m_ResurrectionCoverCorpseEffects[effectIndex];
		simpleEffect.SetPosition(iterResurrectionTarget->m_WorldPos);
		simpleEffect.Update();
		effectIndex++;
	}
}


// ============================================================================
//	Purge all dismember corpse effects.
//
//	This function will release all resources also!
//
void ModuleInstanceResurrection::PurgeAllDismemberCorpseEffects()
{
	int index;

	for (index = 0 ; index < g_MaxHusksAmount ; index++)
	{
		m_ResurrectionDismemberCorpseEffects[index].ReleaseAll();
	}	
}


// ============================================================================
//	Stop all dismember corpse effects.
//
void ModuleInstanceResurrection::StopAllDismemberCorpseEffects()
{
	int index;

	for (index = 0 ; index < g_MaxHusksAmount ; index++)
	{
		m_ResurrectionDismemberCorpseEffects[index].StopEmitter();
	}	
}


// ============================================================================
//	Show all dismember corpse effects.
//
void ModuleInstanceResurrection::ShowAllDismemberCorpseEffects()
{
	int effectIndex = 0;

	// Processing the arrays in this order will keep the effects in the same order
	// (see how ResurrectEntities() manipulates these arrays).
	FakeCorpseEntityIDs::const_iterator iterFakeCorpse;
	FakeCorpseEntityIDs::const_iterator iterEndFakeCorpse = m_FakeCorpseEntityIDs.end();
	for (iterFakeCorpse = m_FakeCorpseEntityIDs.begin() ; iterFakeCorpse != iterEndFakeCorpse ; ++iterFakeCorpse)
	{
		IEntity* entity = gEnv->pEntitySystem->GetEntity(*iterFakeCorpse);
		if (entity != NULL)
		{	// A bit ugly because we don't specifically assign an emitter per target,
			// but these should never change during this phase anyways.		
			MastermindInstanceSimpleEffect& simpleEffect = m_ResurrectionDismemberCorpseEffects[effectIndex];
			simpleEffect.SetPosition(entity->GetWorldPos());
			simpleEffect.Update();
			effectIndex++;
		}
	}
}


// ============================================================================
//	Purge all corpse gib corpse effects.
//
//	This function will release all resources also!
//
void ModuleInstanceResurrection::PurgeAllGibCorpseEffects()
{
	int index;

	for (index = 0 ; index < g_MaxHusksAmount ; index++)
	{
		m_ResurrectionGibCorpseEffects[index].ReleaseAll();
	}	
}


// ============================================================================
//	Stop all gib corpse effects.
//
void ModuleInstanceResurrection::StopAllGibCorpseEffects()
{
	int index;

	for (index = 0 ; index < g_MaxHusksAmount ; index++)
	{
		m_ResurrectionGibCorpseEffects[index].StopEmitter();
	}	
}


// ============================================================================
//	Show all gib corpse effects.
//
void ModuleInstanceResurrection::ShowAllGibCorpseEffects()
{
	int effectIndex = 0;

	// Processing the arrays in this order will keep the effects in the same order
	// (see how ResurrectEntities() manipulates these arrays).	
	FakeCorpseEntityIDs::const_iterator corpseIter;
	FakeCorpseEntityIDs::const_iterator corpseEndIter = m_FakeCorpseEntityIDs.end();
	for (corpseIter = m_FakeCorpseEntityIDs.begin() ; corpseIter != corpseEndIter ; ++corpseIter)
	{
		const EntityId entityID = *corpseIter;		
		IEntity* entity = gEnv->pEntitySystem->GetEntity(entityID);
		if (entity != NULL)
		{	// A bit ugly because we don't specifically assign an emitter per target,
			// but these should never change during this phase anyways.
			MastermindHusk::CMastermindHuskEntity*huskEntityExtension = m_OwnerInstance->GetHuskEntityExtension(entity);
			if (huskEntityExtension != NULL)
			{
				if ( !(huskEntityExtension->IsSpawning()) )
				{
					MastermindInstanceSimpleEffect& simpleEffect = m_ResurrectionGibCorpseEffects[effectIndex];
					simpleEffect.SetPosition(entity->GetWorldPos());
					simpleEffect.Update();
				}
			}
		}

		effectIndex++;
	}
}


// ============================================================================
//	Purge all resurrection husk birth effects.
//
//	This function will release all resources also!
//
void ModuleInstanceResurrection::PurgeAllResurrectionHuskBirthEffects()
{
	int index;

	for (index = 0 ; index < g_MaxHusksAmount ; index++)
	{
		m_ResurrectionHuskBirthEffects[index].ReleaseAll();
	}	
}


// ============================================================================
//	Stop all resurrection husk birth effects.
//
void ModuleInstanceResurrection::StopAllResurrectionHuskBirthEffects()
{
	int index;

	for (index = 0 ; index < g_MaxHusksAmount ; index++)
	{
		m_ResurrectionHuskBirthEffects[index].StopEmitter();
	}	
}


// ============================================================================
//	Show all resurrection husk birth effects.
//
void ModuleInstanceResurrection::ShowAllResurrrectionHuskBirthEffects()
{
	int effectIndex = 0;
	Vec3 effectPos;

	FakeCorpseEntityIDs::iterator iter;
	FakeCorpseEntityIDs::iterator iterEnd = m_FakeCorpseEntityIDs.end();
	for (iter = m_FakeCorpseEntityIDs.begin() ; iter != iterEnd ; ++iter)
	{
		if (RetrieveResurrectionEffectPivotOnEntity(*iter, &effectPos))
		{
			m_ResurrectionHuskBirthEffects[effectIndex].SetPosition(effectPos);
			effectIndex++;
		}			
	}

	while (effectIndex < g_MaxHusksAmount)
	{
		m_ResurrectionHuskBirthEffects[effectIndex].StopEmitter();
		effectIndex++;
	}
}


// ============================================================================
//	Retrieve the pivot position where to spawn resurrection related effects
//	on an entity.
//
//	In:		The entity ID (an invalid one will abort!)
//	Out:	Return-value: the pivot position in world-space (NULL is invalid!)
//
//	Returns:	True if  apivot was returned; otherwise false.
//	
bool ModuleInstanceResurrection::RetrieveResurrectionEffectPivotOnEntity(
	const EntityId entityID, Vec3* pivotWorldPos) const
{
	assert(pivotWorldPos != NULL);

	MastermindHusk::CMastermindHuskEntity* huskEntityExtension = m_OwnerInstance->GetHuskEntityExtension(entityID);
	IF_UNLIKELY (huskEntityExtension == NULL)
	{
		assert(false);
		return false;
	}
	return huskEntityExtension->RetrieveResurrectionEffectPivotOnEntity(pivotWorldPos);
}


// ============================================================================
//	Progress the lifting of the formation.
//
//	In:		The amount of time that has passed since the last update (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceResurrection::ProgressFormationLifting(const float frameTime)
{
	assert(frameTime >= 0.0f);

	assert(m_OwnerInstance != NULL);
	const IEntity* mastermindEntity = m_OwnerInstance->GetEntity();
	assert(mastermindEntity != NULL);
	const float mastermindEntityWorldZ = mastermindEntity->GetWorldPos().z;
	const float maxWorldZ = mastermindEntityWorldZ + g_HuskMaxHeightOffsetRelativeToMastermind;

	float baseVelocity = m_LiftingBaseVelocity + (g_HuskFormationLiftingAccel * frameTime);
	if (baseVelocity > g_HuskResurrectionMaxLiftingBaseSpeed)
	{
		baseVelocity = g_HuskResurrectionMaxLiftingBaseSpeed;
	}
	m_LiftingBaseVelocity = baseVelocity;

	size_t corpseIndex;
	size_t corpsesAmount = m_FakeCorpseEntityIDs.size();
	if (corpsesAmount == 0)
	{
		return;
	}
	size_t corpsesAmountMinus1 = corpsesAmount - 1;
	float liftingVelocity;
	float liftingDistance;
	float interpol;
	IEntity* entity;
	MastermindHusk::CMastermindHuskEntity* entityExtention;
	Vec3 entityPos;
	for (corpseIndex = 0 ; corpseIndex < corpsesAmount ; corpseIndex++)
	{
		entity = gEnv->pEntitySystem->GetEntity(m_FakeCorpseEntityIDs[corpseIndex]);
		if (entity != NULL)
		{
			entityExtention = m_OwnerInstance->GetHuskEntityExtension(entity);
			if (entityExtention != NULL)
			{	
				// Adding a bit of 'noise' to the lifting so that it looks a bit more
				// 'natural'.
				if (corpsesAmountMinus1 != 0)
				{
					interpol = (float)corpseIndex / (float)corpsesAmountMinus1;
				}
				else
				{
					interpol = 1.0f;
				}
				liftingVelocity = LERP(
					g_HuskResurrectionMinLifingSpeed, g_HuskResurrectionMaxLifingSpeed,
					interpol);
				liftingDistance = (liftingVelocity + baseVelocity) * frameTime;

				entityPos = entityExtention->GetFormationPos() + Vec3(0.0f, 0.0f, liftingDistance);
				assert(entityPos.IsValid());
				if (entityPos.z > maxWorldZ)
				{	// Just for safety!
					entityPos.z = maxWorldZ;
				}				
				entityExtention->FormationPosUpdated(entityPos);
			}
		}
	}
}


// ============================================================================
//	Select a fake-corpse entity ID that want to convert to a Husk.
//
//	Returns:	The entity ID or 0 if no candidates are available.
//
EntityId ModuleInstanceResurrection::SelectCorpseEntityToConvertToHusks()
{
	assert(m_OwnerInstance != NULL);

	if (m_FirstConvertCorpseEntityID != (EntityId)0)
	{
		const EntityId firstEntityID = m_FirstConvertCorpseEntityID;
		m_FirstConvertCorpseEntityID = (EntityId)0;
		return firstEntityID;
	}
		
	MastermindHusk::CMastermindHuskEntity* huskEntityExtension = NULL;
	FakeCorpseEntityIDs::const_iterator corpseIter;
	FakeCorpseEntityIDs::const_iterator corpseEndIter = m_FakeCorpseEntityIDs.end();

	// First count how many corpses there are to be converted still.
	int convertableCount = 0;
	for (corpseIter = m_FakeCorpseEntityIDs.begin() ; corpseIter != corpseEndIter ; ++corpseIter)
	{
		huskEntityExtension = m_OwnerInstance->GetHuskEntityExtension(*corpseIter);
		if (huskEntityExtension != NULL)
		{
			if (huskEntityExtension->IsSpawning())
			{
				convertableCount++;
			}
		}
	}
	if (convertableCount <= 0)
	{
		return (EntityId)0;
	}

	// Then pick one at random.
	int skipCount = Random(convertableCount);
	for (corpseIter = m_FakeCorpseEntityIDs.begin() ; corpseIter != corpseEndIter ; ++corpseIter)
	{
		huskEntityExtension = m_OwnerInstance->GetHuskEntityExtension(*corpseIter);
		if (huskEntityExtension != NULL)
		{
			if (huskEntityExtension->IsSpawning())
			{
				if (skipCount <= 0)
				{
					return *corpseIter;
				}

				skipCount--;
			}
		}
	}

	// We should never get here!
	assert(false);
	return (EntityId)0;
}


// ============================================================================
//	Get the corpse entity ID that is currently 'visible' by the player.
//
//	Returns:	The entity ID of the corpse or 0 if none is currently
//				visible.
//
EntityId ModuleInstanceResurrection::GetCorpseEntityIDThatIsVisibleByPlayer() const
{
	assert(m_OwnerInstance != NULL);
	IEntity* playerEntity = m_OwnerInstance->GetPlayerEntity();
	if (playerEntity == NULL)
	{
		assert(false);
		return (EntityId)0;
	}

	IEntity* mastermindEntity = m_OwnerInstance->GetEntity();
	if (mastermindEntity == NULL)
	{
		assert(false);
		return (EntityId)0;
	}

	// We will take a look-at cone towards the Mastermind and
	// split it in half vertically. If the corpse is in the half
	// that is first passed by a corpse on its rotation around
	// the Mastermind then we assume it to be visible.
	// Doing it in the XY plane because we don't know what the player is exactly 
	// looking at, and we only need a rough approximation so that a player 
	// cannot prolong the resurrection sequence for too long by not looking
	// at it.
	ModuleInstanceCorpsePerceptionByPlayer perceptionByPlayer;
	const Vec3& playerPos = playerEntity->GetWorldPos();
	perceptionByPlayer.m_PlayerPosXY = Vec2(playerPos.x, playerPos.y);
	const Vec3& mastermindPos = mastermindEntity->GetWorldPos();
	perceptionByPlayer.m_MastermindPosXY = Vec2(mastermindPos.x, mastermindPos.y);
	perceptionByPlayer.m_LookNormalXY = perceptionByPlayer.m_MastermindPosXY - perceptionByPlayer.m_PlayerPosXY;
	const float distanceToMastermind = perceptionByPlayer.m_LookNormalXY.GetLength();
	if (distanceToMastermind >= 0.0f)
	{
		perceptionByPlayer.m_LookNormalXY *= 1.0f / distanceToMastermind;
	}
	else
	{
		perceptionByPlayer.m_LookNormalXY.zero();
	}
	perceptionByPlayer.m_DistanceToMastermind = distanceToMastermind;	
	if (g_HuskResurrectionSpinAngleSign > 0.0f)
	{
		perceptionByPlayer.m_VisionConeHalfNormalXY = perceptionByPlayer.m_LookNormalXY.rot90ccw();
	}
	else
	{
		perceptionByPlayer.m_VisionConeHalfNormalXY = perceptionByPlayer.m_LookNormalXY.rot90cw();
	}
	perceptionByPlayer.m_CosinedHalfViewAngle = g_PlayerPerceptionOfCorpseHalfCosinedVOF;

	FakeCorpseEntityIDs::const_iterator corpseIter;
	FakeCorpseEntityIDs::const_iterator corpseEndIter = m_FakeCorpseEntityIDs.end();
	EntityId corpseEntityID;
	for (corpseIter = m_FakeCorpseEntityIDs.begin() ; corpseIter != corpseEndIter ; ++corpseIter)
	{
		corpseEntityID = *corpseIter;
		if (CanPlayerSeeCorpseConversion(gEnv->pEntitySystem->GetEntity(corpseEntityID), perceptionByPlayer))
		{
			return corpseEntityID;
		}
	}

	return (EntityId)0;
}


// ============================================================================
//	'Guess' is a player could see a the conversion of a corpse.
//
//	In:		The corpse entity (NULL will abort!)
//
//	Returns:	True if the corpse conversion could be seen; otherwise false.
//
bool ModuleInstanceResurrection::CanPlayerSeeCorpseConversion(
	const IEntity* corpseEntity, 
	const ModuleInstanceCorpsePerceptionByPlayer& perceptionByPlayer) const
{
	if (corpseEntity == NULL)
	{
		return false;
	}

	const Vec3& corpseEntityPos = corpseEntity->GetWorldPos();
	const Vec2 corpseEntityPosXY = Vec2(corpseEntityPos.x, corpseEntityPos.y);
	Vec2 towardsCorpseNormalXY = corpseEntityPosXY - perceptionByPlayer.m_PlayerPosXY;
	const float distanceToCorpse = towardsCorpseNormalXY.GetLength();
	if (distanceToCorpse > perceptionByPlayer.m_DistanceToMastermind)
	{
		return false;
	}
	if (distanceToCorpse > 0.0f)
	{
		towardsCorpseNormalXY *= 1.0f / distanceToCorpse;
	}
	else
	{
		towardsCorpseNormalXY.zero();
	}

	// Make sure that the corpse is in front of the player and within the field of view.
	const float cosAngle = perceptionByPlayer.m_LookNormalXY.Dot(towardsCorpseNormalXY);
	if (cosAngle < 0.0f)
	{
		return false;
	}
	if (cosAngle < perceptionByPlayer.m_CosinedHalfViewAngle)
	{
		return false;
	}

	// Make sure the corpse is 'on the right side'.
	if (perceptionByPlayer.m_VisionConeHalfNormalXY.Dot(towardsCorpseNormalXY) < 0.0f)
	{
		return false;
	}

	return true;
}


// ============================================================================
//	Get the module instance configuration.
//
//	Returns:	The configuration.
//
const MastermindModuleInstanceConfig& ModuleInstanceResurrection::GetConfig() const
{
	assert(m_OwnerInstance != NULL);
	return m_OwnerInstance->GetConfig();
}


// ============================================================================
//	Get the owner entity.
//
//	Returns:	A pointer to the owner entity or NULL if none could be obtained.
//
IEntity* ModuleInstanceResurrection::GetEntity() const
{
	if (m_OwnerInstance == NULL)
	{
		assert(false);
		return NULL;
	}
	return m_OwnerInstance->GetEntity();
}


// ============================================================================
//	Get the owner entity ID.
//
//	Returns:	The owner entity ID or 0 it could not be obtained.
//
EntityId ModuleInstanceResurrection::GetEntityID() const
{
	if (m_OwnerInstance == NULL)
	{
		assert(false);
		return (EntityId)0;
	}
	return m_OwnerInstance->GetEntityID();
}


// ============================================================================
//	Get the angle in the XY plane with the X axis and a 2D vector.
//
//	In:		The 2D vector in the XY plane.
//
//	Returns:	The angle in the range of [0.0f .. 2*g_PI] (in radians).
//
float ModuleInstanceResurrection::GetAngleXY(const Vec2& vec) const
{
	float angle;

	if (vec.x == 0.0f)
	{
		angle = gf_PI * 0.5f;
	}
	else
	{
		if (vec.x > 0.0f)
		{			
			angle = atan_tpl(fabs_tpl(vec.y) / vec.x);
		}
		else
		{
			angle = gf_PI - atan_tpl(fabs_tpl(vec.y) / -vec.x);
		}
	}

	if (vec.y < 0.0f)
	{
		return AngleModRad(-angle);
	}

	return angle;
}


#if defined(MASTERMIND_EDITOR_ONLY)


// ============================================================================
//	Debug rendering: Render all the Husk formation positions in world-space.
//
void ModuleInstanceResurrection::DebugRenderAllResurrectTargets()
{
	ModuleInstanceEntityInfos::const_iterator iter;
	ModuleInstanceEntityInfos::const_iterator endIter = m_ResurrectTargetEntities.end();

	IPersistantDebug* debugRenderer = gEnv->pGame->GetIGameFramework()->GetIPersistantDebug();
	assert(debugRenderer != NULL);

	debugRenderer->Begin("DebugRenderAllResurrectTargets", false);


	const ColorF col = Col_Red;

	IEntity* entity;
	for (iter = m_ResurrectTargetEntities.begin() ; iter != endIter ; ++iter)
	{
		entity = gEnv->pEntitySystem->GetEntity(iter->m_EntityID);
		if (entity != NULL)
		{			
			debugRenderer->AddSphere(entity->GetWorldPos(), 2.5f, col, 0.1f);
			debugRenderer->AddLine(entity->GetWorldPos(), GetEntity()->GetWorldPos() + Vec3(0.0f, 0.0f, 1.5f), col, 0.1f);

		}
	}
}


#endif // defined(MASTERMIND_EDITOR_ONLY)

} // namespace Mastermind Settings --
