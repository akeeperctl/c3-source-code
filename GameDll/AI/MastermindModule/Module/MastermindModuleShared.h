// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Shared
// ====
// ==== Various definitions that are shared between mastermind modules and
// ==== mastermind module instances.
// ====
//


#pragma once

#ifndef MastermindModuleShared_h
#define MastermindModuleShared_h


namespace Mastermind
{


// The various types of resurrectable candidates.
enum ModuleResurrectableCandidateTypeID
{
	mrctidUndefined = 0,
	mrctidActor,                // An actor that has actually died.
	mrctidHuskReplenisher,      // A Husk Replenisher that is part of the level 
	                            // (note: the state of this replenisher can be
	                            // altered on the fly using Flow Graph scripting
	                            // for example).
	mrctidLast					// Only used for serialization.
};


// In this class we store information on entities that are resurrection candidates.
class ModuleResurrectableCandidateEntityInfo
{
public:
	// The entity ID (or 0 if undefined).
	EntityId							m_EntityID;

	// The type of resurrectable (tidUndefined if invalid).
	ModuleResurrectableCandidateTypeID m_TypeID;

	// The amount of Husks that can be retrieved from this entity (>= 0).
	// If -1 then this depends on the Mastermind instance configuration.
	int									m_HusksAmount;

	// If > 0 then this candidated is locked by a Mastermind.
	// Locking is used for example to prevent multiple Masterminds
	// from moving to the same resurrection target or trying to resurrect
	// the same target at the same time. 
	uint32                              m_LockCount;

	// The entity ID of a Mastermind that has locked this candidate.
	// 0 if not locked.
	EntityId                            m_LockedByEntityID;

public:
	ModuleResurrectableCandidateEntityInfo();
	ModuleResurrectableCandidateEntityInfo(const EntityId entityID, const ModuleResurrectableCandidateTypeID typeID, const int husksAmount);
	ModuleResurrectableCandidateEntityInfo(const ModuleResurrectableCandidateEntityInfo& source);

	// Life-time:
	void                                Serialize(TSerialize ser);
};

typedef std::vector<ModuleResurrectableCandidateEntityInfo> ModuleResurrectableCandidateEntityInfos;


}; // namespace Mastermind


#endif // MastermindModuleShared_h