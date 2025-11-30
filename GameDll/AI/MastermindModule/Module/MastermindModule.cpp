// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module
// ====
// ==== This module provides a number of services for the Mastermind agent:
// ====		- Resurrection
// ====
//


#include "StdAfx.h"

#include "MastermindModule.h"

#include "CryAssert.h"

#include "../MastermindConfig.h"


namespace Mastermind
{	

using namespace primitives;


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- MastermindModule -- MastermindModule -- MastermindModule --
//
// ============================================================================
// ============================================================================
// ============================================================================


MastermindModule::MastermindModule() :
	m_HuskNameIDGen(0u)
	, m_ShieldNameIDGen(0u)
	, m_ResurrectEntities()
	, m_BuffableEntityIDs()
{	
	m_DeathListener.Init(this);
	m_ResurrectEntities.reserve(16);
	m_BuffableEntityIDs.reserve(8);
}


MastermindModule::~MastermindModule()
{
	// Nothing to do here.
}


void MastermindModule::Reset(bool bUnload)
{
	BaseClass::Reset(bUnload);

#if defined(MASTERMIND_EDITOR_ONLY)
	// We have to manually remove all the husks that were spawned while running 
	// the game in the editor, or else they will automatically become part of 
	// the map data!
	if (gEnv->IsEditor())
	{
		EditorOnlyRemoveAllSpawnedEntities();
	}
#endif

	m_HuskNameIDGen = 0u;
	m_ShieldNameIDGen = 0u;

	if (bUnload)
	{	// We should only clear this array when completely unloading the 
		// level and not when it is just being reset. Otherwise all the
		// HuskReplenishers that registered themselves in their OnSpawn()
		// script functions will suddenly be forgotten in the editor.
		stl::free_container(m_ResurrectEntities);	
	}	
}


void MastermindModule::Serialize(TSerialize ser)
{		
	BaseClass::Serialize(ser);

	ser.BeginGroup("MastermindModule");

	ser.Value("HuskNameIDGen", m_HuskNameIDGen);
	ser.Value("ShieldNameIDGen", m_ShieldNameIDGen);

	uint32 resurrectEntitiesAmount = (uint32)m_ResurrectEntities.size();
	ser.Value("ResurrectEntitiesAmount", resurrectEntitiesAmount);
	m_ResurrectEntities.resize(resurrectEntitiesAmount);	
	ModuleResurrectableCandidateEntityInfos::iterator resurrectEntityIter;
	ModuleResurrectableCandidateEntityInfos::iterator resurrectEntityEndIter = m_ResurrectEntities.end();
	for (resurrectEntityIter = m_ResurrectEntities.begin() ; resurrectEntityIter != resurrectEntityEndIter ; 
		++resurrectEntityIter)
	{
		resurrectEntityIter->Serialize(ser);
	}

	SerializeInstances(ser);

	ser.EndGroup();
}


// ============================================================================
//	Find the mastermind module instance to which a husk entity is registered
//	as a slave.
//
//	In:		The entity ID of the husk (0 will abort).
//
//	Returns:	A pointer to the corresponding module instance or NULL if
//				none could be found.
//
MastermindModuleInstance* MastermindModule::FindInstanceToWhichHuskIsSlaved(const EntityId huskEntityID)
{
	if (huskEntityID == (EntityId)0)
	{
		return NULL;
	}
	
	Instances::iterator instanceIter;
	Instances::iterator instanceIterEnd = m_running->end();
	for (instanceIter = m_running->begin() ; instanceIter != instanceIterEnd ; ++instanceIter)
	{
		InstanceID instanceID = instanceIter->second;
		MastermindModuleInstance* instance = GetInstanceFromID(instanceID);		
		if (instance->IsHuskRegisteredAsSlave(huskEntityID))
		{
			return instance;
		}
	}

	return NULL;
}


// ============================================================================
//	Generate a new unique husk name ID.
//
//	Returns:	The new name ID (>= 0).
//
unsigned int MastermindModule::GenerateHuskNameID()
{
	unsigned int newID = m_HuskNameIDGen;
	m_HuskNameIDGen++;
	assert(m_HuskNameIDGen != (0u));	// Too many IDs generated?!
	return newID;
}


// ============================================================================
//	Generate a new unique husk name ID.
//
//	Returns:	The new name ID (>= 0).
//
unsigned int MastermindModule::GenerateShieldNameID()
{
	unsigned int newID = m_ShieldNameIDGen;
	m_ShieldNameIDGen++;
	assert(m_ShieldNameIDGen != (0u));	// Too many IDs generated?!
	return newID;
}


// ============================================================================
//	Get the resurrection candidates.
//
//	Returns:	The resurrection candidates.
//
ModuleResurrectableCandidateEntityInfos& MastermindModule::GetResurrectionCandidates()
{
	return m_ResurrectEntities;
}


// ============================================================================
//	Unregister a resurrection candidate.
//
//	In:		The entity ID of the candidate that should be unregistered.
//
void MastermindModule::UnregisterResurrectionCandidate(EntityId entityID)
{
	ModuleResurrectableCandidateEntityInfos::iterator iter = FindResurrectEntity(entityID);
	if (iter == m_ResurrectEntities.end())
	{
		return;
	}

	m_ResurrectEntities.erase(iter);
}


// ============================================================================
//	Lock a resurrection candidate so that no-one else will try to resurrect it.
//
//	In:		The ID of the entity that we want to lock (0 will abort!)
//	In:		The ID of the entity that is the owner of the lock (0 is invalid!)
//
void MastermindModule::LockResurrectionCandidate(
	const EntityId resurrectionEntityID, const EntityId lockedByEntityID)
{
	assert(lockedByEntityID != (EntityId)0);

	ModuleResurrectableCandidateEntityInfos::iterator iter = FindResurrectEntity(resurrectionEntityID);
	if (iter == m_ResurrectEntities.end())
	{
		assert(false);
		return;
	}

	if (iter->m_LockedByEntityID != (EntityId)0)
	{
		if (iter->m_LockedByEntityID != lockedByEntityID)
		{
			assert(false);
			return;
		}
	}

	iter->m_LockedByEntityID = lockedByEntityID;
	iter->m_LockCount++;
}


// ============================================================================
//	Unlock a resurrection candidate so that someone else can try to resurrect 
//	it (if needed).
//
//	In:		The ID of the entity that we want to unlock (0 will abort!)
//	In:		The ID of the entity that is the owner of the lock (0 is invalid!)
//
void MastermindModule::UnlockResurrectionCandidate(
	const EntityId resurrectionEntityID, const EntityId lockedByEntityID)
{
	assert(lockedByEntityID != (EntityId)0);

	ModuleResurrectableCandidateEntityInfos::iterator iter = FindResurrectEntity(resurrectionEntityID);
	if (iter == m_ResurrectEntities.end())
	{
		assert(false);
		return;
	}

	if (iter->m_LockedByEntityID != (EntityId)0)
	{
		if (iter->m_LockedByEntityID != lockedByEntityID)
		{
			assert(false);
			return;
		}

		iter->m_LockedByEntityID = lockedByEntityID;
	}

	assert(iter->m_LockCount > 0u);
	const uint32 newLockCount = iter->m_LockCount - 1;
	iter->m_LockCount = newLockCount;
	if (newLockCount == 0u)
	{
		iter->m_LockedByEntityID = (EntityId)0;
	}
}


// ============================================================================
//	Query if a resurrection candidate has been locked by an other entity.
//
//	In:		The ID of the entity for which we want to know if it is locked
//			(0 will abort!)
//
//	Returns:	True if locked; otherwise false.
//
bool MastermindModule::IsResurrectionCandidateLocked(const EntityId resurrectionEntityID) const
{
	ModuleResurrectableCandidateEntityInfos::const_iterator iter = FindResurrectEntity(resurrectionEntityID);
	if (iter != m_ResurrectEntities.end())
	{
		return (iter->m_LockCount > 0u);
	}

	return false;
}


// ============================================================================
//	Query if a resurrection candidate has been locked by an other entity.
//
//	In:		The ID of the entity for which we want to know if it is locked
//			(0 will abort!)
//	In:		The ID of the entity that is supposed to have the lock.
//
//	Returns:	True if locked by the locking entity; otherwise false.
//
bool MastermindModule::IsResurrectionCandidateLockedBy(const EntityId resurrectionEntityID, const EntityId lockedByEntityID) const
{
	ModuleResurrectableCandidateEntityInfos::const_iterator iter = FindResurrectEntity(resurrectionEntityID);
	if (iter != m_ResurrectEntities.end())
	{
		if ( (iter->m_LockCount > 0u) && (iter->m_LockedByEntityID == lockedByEntityID) )
		{
			return true;
		}
	}

	return false;
}


// ============================================================================
//	Register a Husk replenisher (if needed).
//
//	In:		The ID of the entity (0 will abort!)
//
void MastermindModule::RegisterHuskReplenisher(const EntityId entityID)
{	
	ModuleResurrectableCandidateEntityInfos::iterator iter = FindResurrectEntity(entityID);
	if (iter != m_ResurrectEntities.end())
	{
		return;
	}
	IEntity* entity = gEnv->pEntitySystem->GetEntity(entityID);
	if (entity == NULL)
	{
		return;
	}
	
	// Cache some information so that we don't need to do expensive queries all the time.
	const int storedHusksAmount = GetHuskReplenisherCount(entity);

	m_ResurrectEntities.push_back(
		ModuleResurrectableCandidateEntityInfo(
			entityID, mrctidHuskReplenisher,
			storedHusksAmount));
}


// ============================================================================
//	Unregister a Husk replenisher (if needed).
//
//	In:		The ID of the entity (0 will abort!)
//
void MastermindModule::UnregisterHuskReplenisher(const EntityId entityID)
{
	ModuleResurrectableCandidateEntityInfos::iterator iter = FindResurrectEntity(entityID);
	if (iter == m_ResurrectEntities.end())
	{	// Can also happen when (EntityId)0 ws specified.
		return;
	}

	m_ResurrectEntities.erase(iter);

	// Notify all instances of this event so that they pass it on onto their
	// behaviors (this is needed for example for when the player manages to blow up
	// a Husk Replenisher before a Mastermind got to it).	
	MastermindModuleInstance* instance = NULL;
	Instances::iterator instanceIter;
	Instances::iterator instanceIterEnd = m_running->end();
	for (instanceIter = m_running->begin() ; instanceIter != instanceIterEnd ; ++instanceIter)
	{		
		instance = GetInstanceFromID(instanceIter->second);
		instance->NotifyHuskReplenisherUnregistered(entityID);
	}
}


// ============================================================================
//	Register an entity so that it can be buffed by any Mastermind (if needed).
//
//	In:		The entity ID (0 will abort!)
//
void MastermindModule::RegisterBuffableEntity(const EntityId entityID)
{
	if (entityID == (EntityId)0)
	{
		return;
	}

	stl::push_back_unique(m_BuffableEntityIDs, entityID);
}


// ===========================================================================
//	Unregister an entity that could be buffed by any Mastermind (if needed).
//
//	In:		The entity ID (0 will abort!)
//
void MastermindModule::UnregisterBuffableEntity(const EntityId entityID)
{
	if (entityID == (EntityId)0)
	{
		return;
	}

	stl::find_and_erase(m_BuffableEntityIDs, entityID);
}


// ============================================================================
//	Query if an entity is currently registered for buffing.
//
//	In:		The entity ID (0 will abort!)
//
//	Returns:	True if registered for buffing; otherwise false.
//
bool MastermindModule::IsEntityRegisteredForBuffing(const EntityId entityID) const
{
	if (entityID == (EntityId)0)
	{
		return false;
	}

	return stl::find(m_BuffableEntityIDs, entityID);
}



// ============================================================================
//	Get the buffable candidates.
//
//	Returns:	The entity IDs of all the buffable candidates.
//
const BuffableEntityIDs& MastermindModule::GetBuffableCandidates() const
{
	return m_BuffableEntityIDs;
}


#if defined(MASTERMIND_EDITOR_ONLY)


// ============================================================================
//	Report that an item that has been spawned and should be removed in the editor
//	when the game is aborted.
//
//	In:		The ID of the entity that was spawned in editor mode and should
//			be de-spawned (0 will abort!)
//
void MastermindModule::EditorOnlyReportSpawnedEntity(const EntityId entityID)
{
	if (entityID != (EntityId)0)
	{
		stl::push_back_unique(m_EditorOnlySpawnedEntityIDs, entityID);
	}	
}


// ============================================================================
//	Remove all spawned entities.
//
void MastermindModule::EditorOnlyRemoveAllSpawnedEntities()
{	
	EntityId entityID;
	IInventory* inventoryInterface;
	EditorOnlySpawnedEntityIDs::const_iterator entityIter;
	EditorOnlySpawnedEntityIDs::const_iterator entityIterEnd = m_EditorOnlySpawnedEntityIDs.end();	
	for (entityIter = m_EditorOnlySpawnedEntityIDs.begin() ; entityIter != entityIterEnd ; ++entityIter)
	{
		entityID = *entityIter;

		IActor* actorInterface = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(entityID);
		if (actorInterface != NULL)
		{
			inventoryInterface = actorInterface->GetInventory();
			if (inventoryInterface != NULL)
			{
				inventoryInterface->Destroy();
			}
		}

		gEnv->pEntitySystem->RemoveEntity(entityID);
	}

	m_EditorOnlySpawnedEntityIDs.resize(0);
}


#endif // defined(MASTERMIND_EDITOR_ONLY)


// ============================================================================
//	Report an actor that can potentially be resurrected.
//
//	In:		The entity ID (0 is invalid!)
//
void MastermindModule::ReportResurrectableActor(EntityId deadEntityID)
{
	assert(deadEntityID != (EntityId)0);
	assert(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(deadEntityID) != NULL);

	if (FindResurrectEntity(deadEntityID) != m_ResurrectEntities.end())
	{
		return;
	}

	m_ResurrectEntities.push_back(
		ModuleResurrectableCandidateEntityInfo(
			deadEntityID, mrctidActor, 
			-1)); // The amount of husks is configurable per Mastermind instance.
}


// ============================================================================
//	Serialize all the module instances.
//
//	In,out:		The serialization interface.
//
void MastermindModule::SerializeInstances(TSerialize ser)
{
	if (BaseClass::m_running.get() == NULL)
	{
		return;
	}

	Instances::iterator iter = BaseClass::m_running->begin();
	Instances::iterator iterEnd = BaseClass::m_running->end();

	for (iter = BaseClass::m_running->begin(); iter != iterEnd; ++iter)
	{
		InstanceID instanceID = iter->second;

		MastermindModuleInstance* instance = BaseClass::GetInstanceFromID(instanceID);

		assert(instance != NULL);

		if (instance != NULL)
		{
			instance->Serialize(ser);
		}
	}	
}


// ============================================================================
//	Find a resurrectable candidate entity.
//
//	In:		The ID of the target entity (0 will abort!)
//
//	Returns:	The iterator of the found entity in m_ResurrectEntities; or
//				m_ResurrectEntities.end() if it could not be found.
//
ModuleResurrectableCandidateEntityInfos::iterator MastermindModule::FindResurrectEntity(const EntityId entityId)
{	
	if (entityId == (EntityId)0)
	{
		return m_ResurrectEntities.end();
	}

	ModuleResurrectableCandidateEntityInfos::iterator iter;
	ModuleResurrectableCandidateEntityInfos::iterator iterEnd = m_ResurrectEntities.end();

	for (iter = m_ResurrectEntities.begin() ; iter != iterEnd ; ++iter)
	{
		if (iter->m_EntityID == entityId)
		{
			return iter;
		}
	}

	return m_ResurrectEntities.end();
}


// ============================================================================
//	Find a resurrectable candidate entity.
//
//	In:		The ID of the target entity (0 will abort!)
//
//	Returns:	The iterator of the found entity in m_ResurrectEntities; or
//				m_ResurrectEntities.end() if it could not be found.
//
ModuleResurrectableCandidateEntityInfos::const_iterator MastermindModule::FindResurrectEntity(const EntityId entityId) const
{
	return (ModuleResurrectableCandidateEntityInfos::const_iterator)((const_cast<MastermindModule *>(this))->FindResurrectEntity(entityId));
}


// ============================================================================
//	Get the amount of husks we can spawn from a Husk Replenisher entity.
//
//	In:		The ID of the target entity (0 is invalid!)
//
//	Returns:	The amount of husks that can spawn from the entity (>= 0).
//
int MastermindModule::GetHuskReplenisherCount(IEntity* entity) const
{	
	const int defaultCount = 0;		// By returning 0 we assure that this entity will
									// never be targeted for resurrection.

	if (entity == NULL)
	{
		assert(false);
		return defaultCount;
	}

	IScriptTable* scriptTable = entity->GetScriptTable();
	if (scriptTable == NULL)
	{
		return defaultCount;
	}
	SmartScriptTable props;	
	if (!(scriptTable->GetValue("Properties", props)))
	{
		return defaultCount;
	}
	SmartScriptTable propsHusking;
	if (!(props->GetValue("MastermindHusking", propsHusking)))
	{
		return defaultCount;
	}	
	int husksAmount = 0;
	if (!(propsHusking->GetValue("nHusksAmount", husksAmount)))
	{
		return husksAmount;
	}

	return husksAmount;
}


} // namespace Mastermind