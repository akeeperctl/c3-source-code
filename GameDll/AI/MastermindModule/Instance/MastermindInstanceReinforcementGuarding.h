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


#pragma once

#if !defined(MastermindInstanceReinforcementGuarding_h)
#define MastermindInstanceReinforcementGuarding_h


// Forward declarations:
class Agent;


namespace Mastermind
{

// Forward declarations:
class MastermindModuleInstance;


// A helper class that controls how reinforcements guard the Mastermind.
class ModuleInstanceReinforcementGuarding
{
public:
	ModuleInstanceReinforcementGuarding();

	// Life-time:
	void                                Setup(MastermindModuleInstance* ownerInstance);
	void                                Serialize(TSerialize ser);
	void                                Update();	

	// Positioning:
	bool                                IsValidReinforcementEntityGuardPosition(const EntityId entityID) const;
	bool                                RetrieveGuardPositionForEntity(const EntityId guardingEntityID, Vec3* guardingWorldPos) const;
	bool                                IsMastermindObscuredByBuffedEntities() const;

private:

	// Pointer to the module owner instance (or NULL if not initialized).
	MastermindModuleInstance*           m_OwnerInstance;

	// True if we signalled to the Mastermind that there are enough buffable
	// candidates in front of him; otherwise false.
	bool                                m_BuffableCandidatesInFrontSignalledFlag;

	// True if we signalled to the Mastermind that there are enough buffed 
	// entities in front of him; otherwise false.
	bool                                m_BuffedEntitiesInFrontSignalledFlag;

	// The ID of the buffed entity that is forced into a position that
	// guards the Mastermind.
	EntityId                            m_ForcedIntoFormationEntityID;
	


private:
	
	// Attention target:
	IAIObject*                          GetReinforcementAttentionTarget(Agent& agent) const;

	// Formation positioning:
	void                                TrackBuffableCandidatesInFrontOfMastermind();
	int                                 CountBuffableCandidatesInFrontOfMastermind() const;
	void                                TrackBuffedEntitiesInFrontOfMastermind();
	int                                 CountBuffedEntitiesInFrontOfMastermind() const;
	void                                TrackBuffedEntityOccludingMastermind();
	void                                ReleaseForcedIntoGuardPosEntity();
	int                                 GetBuffableEntityIndex(const EntityId entityID) const;
};


}; // namespace Mastermind


#endif // MastermindInstanceReinforcementGuarding_h