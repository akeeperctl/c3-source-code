// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance - Directed EMP.
// ====
// ==== Mastermind weapon: A direct EMP that is used to drain nano-suit energy
// ==== from the player (can be fired through walls).
// ====
//


#pragma once

#if !defined(MastermindInstanceDirectedEMP_h)
#define MastermindInstanceDirectedEMP_h


#include "../MastermindConfig.h"

#include "Effects/MastermindInstanceSimpleEffect.h"
#include "Effects/MastermindInstanceLinkedEffect.h"

// Forward declarations:
class Agent;


namespace Mastermind
{

// Forward declarations:
class MastermindModuleInstance;


// Mastermind weapon: an directed EMP pulse (in the shape of a cone)
// that can penetrate through walls.
class ModuleInstanceDirectedEMP
{
public:

	ModuleInstanceDirectedEMP();
	~ModuleInstanceDirectedEMP();

	// Life-time:
	void                                   Setup(MastermindModuleInstance* ownerInstance);
	void                                   Destroy();
	void                                   Serialize(TSerialize ser);
	void                                   Progress(const Vec3& pivotWorldPos, const Vec3& forwardNormal);

	// Control:
	void                                   StartCharging();
	void                                   CancelCharging();
	void                                   FireCharged();
	bool                                   IsRunning() const;
	void                                   SetDirectedEMPGuessOffset(const float guessOffset);


private:

	// The various states of the EMP.
	enum StateID
	{
		StateUndefined = 0,             // Only used for debugging and error handling.
		StateIdle,                      // The weapon is idle.
		StateCharging,
		StateWaveDischarge,
		StateLast                       // Only used for serialization.
	};


private:

	// Pointer to the module owner instance (or NULL if not initialized).
	MastermindModuleInstance*              m_OwnerInstance;

	// The current state ID (sidUndefined if undefined).
	StateID                                m_StateID;

	// The time index at which the charge-up started (>= 0.0f) (in second).
	// -1.0f if not running.
	float                                  m_ChargingStartTimeIndex;

	// The time index at which the wave discharge started (>= 0.0f) (in seconds).
	float                                  m_DischargeStartTimeIndex;

	// The time index at which the wave discharge will end (>= 0.0f) (in seconds).
	float                                  m_DischargeEndTimeIndex;

	// The world-space start position of the entire shock-wave cone.
	Vec3                                   m_ConeStartPos;

	// The forward normal vector of the cone in world-space.
	Vec3                                   m_ConeForwardNormal;

	// The up normal vector of the cone in world-space.
	Vec3                                   m_ConeUpNormal;

	// The rightwards normal vector of the cone in world-space.
	Vec3                                   m_ConeRightNormal;

	// The sphere that represents the EMP wave (in world-space).
	Sphere                                 m_EMPSphere;

	// This effect will be rendered at the place where the directed EMP 
	// is being charged up.
	MastermindInstanceSimpleEffect         m_ChargeUpEffect;

	// This is the 'warning area' between the place where the directed EMP
	// is being charged, and the target to fire at.
	MastermindInstanceLinkedEffect         m_WarningAreaEffect;

	// This effect will be rendered as part of the directed EMP.
	MastermindInstanceSimpleEffect         m_DirectedEMPEffect;

	// The hit type ID of the damage that we should inflict on entities
	// that are hit by the Directed EMP (0 if invalid!)
	int                                    m_EMPHitTypeID;


private:

	// State control:
	void                                   SetState(const StateID newStateID);
	void                                   ProgressState(const Vec3& pivotWorldPos, const Vec3& forwardNormal);

	// EMP wave control:	
	void                                   ApplyEMPDamageOnHostileAgents(const Sphere* searchArea) const;
	void                                   ApplyEMPDamageOnNearbyHostilesFiltered(const Sphere* searchArea, short filter) const;
	bool                                   ShouldAgentBeDamaged(Agent& targetAgent, const Vec3& sphereCenterPos, const float sphereRadiusSq) const;
	void                                   ApplyEMPDamageOnEntity(IEntity* entity) const;
	void                                   NotifyMastermindEnemySensed(const IEntity* entity) const;

	// Effects control:
	void                                   ProgressEffects();
	void                                   PurgeAllEffects();

#if defined(MASTERMIND_EDITOR_ONLY)

	// Debug rendering:
	void                                   DebugRender();
	void                                   DebugRenderLineConeSection(IPersistantDebug* debugRenderer, const Vec3& coneStartPos, const Vec3& forwardNormal, const Vec3& upNormal, const Vec3& rightNormal, const float startOffset, const float startRadius,	const float endOffset, const float endRadius, const ColorF color, const float timeOut);
	void                                   DebugRenderEMPWave(const Vec3& centerPos, const Vec3& forwardNormal, const Vec3& upNormal, const Vec3& rightNormal, const float radius);

#endif // defined(MASTERMIND_EDITOR_ONLY)
};


}; // namespace Mastermind


#endif // !defined(MastermindInstanceDirectedEMP_h)