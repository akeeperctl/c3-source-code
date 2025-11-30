// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance - Buffing
// ====
// ==== This system is used by the Mastermind to buff reinforcement troops.
// ====
//


#pragma once

#if !defined(MastermindInstanceBuffing_h)
#define MastermindInstanceBuffing_h

#include "../MastermindConfig.h"

#include "MastermindInstanceShared.h"

#include "Effects/MastermindInstanceSimpleEffect.h"
#include "Effects/MastermindInstanceHandToEntityLinkedEffect.h"


namespace Mastermind
{

// Forward declarations:
class MastermindModuleInstance;
class ModuleInstanceHandsInfo;


// The mastermind buffing controller.
class ModuleInstanceBuffing
{
public:

	ModuleInstanceBuffing();
	~ModuleInstanceBuffing();

	// Life-time:
	void                                Setup(MastermindModuleInstance* ownerInstance);
	void                                Destroy();
	void                                Serialize(TSerialize ser);
	void                                Progress(const float frameTime);

	// Control:
	void                                StartChargingUpBuff();
	void                                ApplyChargedUpBuff();
	void                                StopBuffing();
	bool                                IsBuffing() const;
	bool                                IsApplyingBuff() const;	
	bool                                IsCharging() const;

	// Targeting:
	bool                                AreCandidatesAvailable() const;	
	bool                                IsEntityBuffable(const EntityId entityID) const;
	bool                                IsEntityInRange(const EntityId entityID) const;
	bool                                IsRetargetingAllowed() const;

	// Queries:
	EntityId                            GetClosestBuffedEntityID() const;
	EntityId                            GetRandomBuffingCandidateEntity();

	// Access:
	const BuffableEntities&             GetBuffableEntityIDs() const { return m_BuffableEntityIDs; }
	const BuffableEntities&             GetBuffedEntityIDs() const { return m_BuffedEntityIDs; }


private:

	// The various buffing state IDs	
	enum BuffingState	
	{
		BuffingStateUndefined = 0,            // Only used for debugging and error handling.
		BuffingStateIdle,                     // Not buffing anyone.
		BuffingStateChargeUp,                 // Charging up the buff on the Mastermind.
		BuffingStateCasting,			      // Continuously casting the buff an all available targets.
		BuffingStateLast                      // Only used for serialization.
	};


private:

	// Pointer to the module owner instance (or NULL if not initialized).
	MastermindModuleInstance*           m_OwnerInstance;

	// The current buffing state.
	BuffingState                        m_BuffingState;

	// A generic timer that used in various buffing states.
	float                               m_BuffingStateTime;

	// How much distance the projectile has already traveled so far (>= 0.0f) (in meter / second).
	float                               m_BuffingProjectileTraveledDistance;

	// How long to normally delay after the buff has been applied (>= 0.0f) 
	// (in seconds).
	float                               m_NormalBuffRechargeDelay;	

	// The entity IDs of all buffable candidates.	
	BuffableEntities                    m_BuffableEntityIDs;

	// The entity IDs of all entities that actually are currently buffed.	
	BuffableEntities                    m_BuffedEntityIDs;

	// The effect that is played on the Mastermind while charging up the buff.
	MastermindInstanceSimpleEffect      m_MastermindChargeUpEffect;

	// The effects that will be played on the Mastermind's hands while charging up the buff.
	MastermindInstanceSimpleEffect      m_MastermindHandChargeUpEffects[MastermindHandIndex_TotalAmount];

	// Effects that will be played between the Mastermind's hands and the 
	// buffed entities while casting the buff.
	MastermindInstanceHandToEntityLinkedEffect m_BuffLinkedEffects[g_MastermindMaxBuffableTargetsAmount];

	// The effects that will be played on the Mastermind's hands while casting the buff.
	MastermindInstanceSimpleEffect      m_MastermindHandBuffEffects[MastermindHandIndex_TotalAmount];

	// The entity ID of the buffing candidate that was returned last (or 0 it none).
	EntityId                            m_LastRandomBuffableEntityID;


private:

	// Buffing tracking:	
	size_t                              RefreshBuffableTargetsList();

	// Buffing state control:
	void                                SetBuffingState(const BuffingState newState);
	void                                ProgressBuffingState(const float frameTime);
	void                                ProgressBuffingStateChargeUp(const float frameTime);	
	void                                ProgressBuffingStateCasting(const float frameTime);

	// Buffing appliance:
	bool                                IsEntityBuffed(const EntityId entityID) const;
	void                                ApplyBuffOntoEntity(const EntityId entityID);
	void                                RemoveBuffFromEntity(const EntityId entityID);
	void                                RemoveBuffFromAllEntities();
	inline EntityId                     GetRandomBuffingCandidateEntityHelper() const;
	
	// Effect management:
	void                                PlayChargeUpEffects();
	void                                PlayBuffingEffects();
	void                                DistributeBuffLinkedEffEctsAmongMastermindHands(const ModuleInstanceHandsInfo& handsInfo);
	void                                AssignEntitiesToClosestUpperHands(const ModuleInstanceHandsInfo& handsInfo, int* linkedEntitiesCount);
	int                                 FindStealableBuffLinkEffectForMastermindHand(const ModuleInstanceHandsInfo& handsInfo, const MastermindHandIndex stealingHandIndex) const;	
	int                                 IndexOfBuffLinkedEffectForEntityID(const EntityId entityID) const;
	int                                 IndexOfUnusedBuffLinkedEffect() const;
	int                                 CountBuffLinkedEffectsForMastermindHand(const MastermindHandIndex handIndex) const;
	int                                 IndexOfLinkedEffectForHand(const MastermindHandIndex handIndex) const;
	void                                StopAllEffects();
	void                                StopChargeUpEffects();
	void                                StopBuffingEffects();
	void                                PurgeAllEffects();
	bool                                RetrieveBuffTargetPos(IEntity* entity, Vec3* targetWorldPos) const;
};


}; // namespace Mastermind


#endif // !defined(MastermindInstanceBuffing_h)