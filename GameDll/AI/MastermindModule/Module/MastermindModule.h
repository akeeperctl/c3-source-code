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


#pragma once

#ifndef MastermindModule_h
#define MastermindModule_h

#include "primitives.h"

#include "../../GameAIHelpers.h"
#include <IAISystem.h>
#include "IItemSystem.h"

#include "MastermindModuleShared.h"
#include "MastermindModuleDeathListener.h"

#include "../Instance/MastermindInstance.h"



namespace Mastermind
{

using namespace primitives;

// A container for all entities that are buffable by a Mastermind.
typedef std::vector<EntityId, stl::STLGlobalAllocator<EntityId> > BuffableEntityIDs;


// The mastermind modules provides various services for the Mastermind agents.
class MastermindModule : public AIModuleWithInstanceUpdate<MastermindModule, MastermindModuleInstance, 16>
{
public:
	typedef AIModuleWithInstanceUpdate<MastermindModule, MastermindModuleInstance, 16> BaseClass;


public:
	MastermindModule();
	virtual ~MastermindModule();
		
	virtual const char*                 GetName() const { return "MastermindModule"; }		

	// Life-cycle:
	virtual void						Reset(bool bUnload);
	virtual void                        Serialize(TSerialize ser);

	// Husk management:
	MastermindModuleInstance*			FindInstanceToWhichHuskIsSlaved(const EntityId huskEntityID);
	unsigned int					    GenerateHuskNameID();

	// Shield management:
	unsigned int						GenerateShieldNameID();

	// Resurrection candidate management:
	ModuleResurrectableCandidateEntityInfos& GetResurrectionCandidates();
	void								UnregisterResurrectionCandidate(const EntityId entityID);
	void								LockResurrectionCandidate(const EntityId resurrectionEntityID, const EntityId lockedByEntityID);
	void								UnlockResurrectionCandidate(const EntityId resurrectionEntityID, const EntityId lockedByEntityID);
	bool                                IsResurrectionCandidateLocked(const EntityId resurrectionEntityID) const;
	bool                                IsResurrectionCandidateLockedBy(const EntityId resurrectionEntityID, const EntityId lockedByEntityID) const;

	// Husk replenisher management:
	void								RegisterHuskReplenisher(const EntityId entityID);
	void								UnregisterHuskReplenisher(const EntityId entityID);

	// Buffable candidate management:
	void                                RegisterBuffableEntity(const EntityId entityID);
	void                                UnregisterBuffableEntity(const EntityId entityID);
	bool                                IsEntityRegisteredForBuffing(const EntityId entityID) const;
	const BuffableEntityIDs&            GetBuffableCandidates() const;

#if defined(MASTERMIND_EDITOR_ONLY)

	// Editor only husk management:
	void								EditorOnlyReportSpawnedEntity(const EntityId huskEntityID);
	void								EditorOnlyRemoveAllSpawnedEntities();

#endif // defined(MASTERMIND_EDITOR_ONLY)


protected:

	friend class MastermindModuleDeathListener;

	// Death reporting:
	void								ReportResurrectableActor(EntityId deadEntityID);


private:

	// A unique husk entity name ID generator.
	unsigned int						m_HuskNameIDGen;

	// A unique mastermind shield entity name ID generator.
	unsigned int						m_ShieldNameIDGen;

	// The death listener module.
	MastermindModuleDeathListener		m_DeathListener;

	// The info on all the entities that are potentially resurrectable.	
	ModuleResurrectableCandidateEntityInfos m_ResurrectEntities;

	//<<<< serialize and protect!
	// The entity IDs of all entities that are buffable by a Mastermind.	
	BuffableEntityIDs                   m_BuffableEntityIDs;


#if defined(MASTERMIND_EDITOR_ONLY)

	// All the entities that should be removed in the editor when we exit the game mode.
	typedef std::vector<EntityId> EditorOnlySpawnedEntityIDs;
	EditorOnlySpawnedEntityIDs			m_EditorOnlySpawnedEntityIDs;

#endif // defined(MASTERMIND_EDITOR_ONLY)


private:

	// Life-time:
	void                                SerializeInstances(TSerialize ser);

	// Resurrection candidate management:
	ModuleResurrectableCandidateEntityInfos::iterator FindResurrectEntity(const EntityId entityId);
	ModuleResurrectableCandidateEntityInfos::const_iterator FindResurrectEntity(const EntityId entityId) const;

	// Husk replenisher management:
	int                                 GetHuskReplenisherCount(IEntity* entity) const;
};


}; // namespace Mastermind


#endif // MastermindModule_h