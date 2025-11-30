// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance - Husk Info
// ====
// ==== All the information that defines the current state of a Husk that is
// ==== controlled by a Mastermind.
// ====
//


#pragma once

#if !defined(MastermindInstanceHuskInfo_h)
#define MastermindInstanceHuskInfo_h


#include "MastermindInstanceFormationJointInfo.h"


namespace Mastermind
{


// Some specific information for the offensive formation pose of a Husk while
// it is in formation.
// Note: this was used for the hard-coded swarm positioning so it is basically
// deprecated now.
class ModuleInstanceHuskOffensiveInfo
{
public:

	// The current radius 'wobble' wave angle (in the range of [0.0f .. gf_PI2]).
	float                               m_RadiusWobbleAngle;

	// The radius 'wobble' wave angular velocity (>= 0.0f) (in radians / second).
	float                               m_RadiusWobbleAngularVelocity;


public:

	ModuleInstanceHuskOffensiveInfo();
	ModuleInstanceHuskOffensiveInfo(const float radiudWobbleAngle, const float radiusWobbleAngularVelocity);

	// Life-time:
	void                                Serialize(TSerialize ser);
	void                                Progress(const float frameTime);
};


// The various joint transition states.
enum JointTransState
{	
	JointTransState_None = 0,               // There is no interpolation needed because we are
		                                    // directly attached to the skeleton joint.
	JointTransState_FromJoint,              // We are interpolating between 2 formation joints.
	JointTransState_FromLocalPos,           // We are interpolating between a position in the
		                                    // local-space of the entity and a skeleton joint
		                                    // (this state is used if the Husk was re-assigned to
		                                    // a different joint, while already performing a
		                                    // transition).
	JointInterpolState_Last                 // Only used for serialization.
};


// Data that is used to interpolate between skeleton joints when a Husk is 
// transitioned to a different skeleton joint.
class ModuleInstanceFormationJointTransitionInfo
{
public:

	// The current transition state (JointTransState_None if there is currently
	// no transition running).
	JointTransState                        m_State;

	// If JointInterpolState_FromJoint: the joint ID where we are moving away from 
	// during an interpolation (-1 if invalid).
	FormationJointIndex                    m_FromFormationJointIndex;	

	// If JointInterpolState_FromLocalPos: the pose in the local-space of the
	// Mastermind where we are moving away from.
	QuatT                                  m_FromLocalPose;

	// If JointInterpolState_FromLocalPos: the interpolation value when we switched
	// to the local-space position to move away from (in the range of [0.0f .. 1.0f] ).
	float                                  m_FromLocalPosStartInterpol;


public:

	ModuleInstanceFormationJointTransitionInfo();

	// Life-time:
	void                                   Serialize(TSerialize ser);
};


// Information on a husk entity.
class ModuleInstanceHuskInfo
{
public:

	// The various states of a resurrected entity.
	enum StateID
	{
		sidUndefined = 0,
		sidSpawned,                     // The Husk has just been spawned.
		sidMovingIntoFormation,         // The husk is moving into formation.
		sidInFormation,                 // The husk is on its formation position.
		sidDetached,					// The husk is detached from the formation, moving on its own accord.
		sidLast                         // Only used for serialization
	};


public:
	// The entity ID (or 0 if undefined).
	EntityId							m_EntityID;

	// The state of the husk (sidUndefined if undefined).
	StateID                             m_StateID;

	// The world-space position at which the Husk was originally spawned.
	Vec3                                m_SpawnedWorldPos;

	// The movement smoothing factor (in the range of [0.0f .. 1.0f]). With 0.0f
	// = no movement and 1.0f = exactly at the formation positions.
	float								m_MovementSmoothingFactor;

	// Specific information used when the formation is in 'offensive' mode.
	ModuleInstanceHuskOffensiveInfo     m_Offensive;

	// The formation joint index to which the Husk is linked (or -1 if
	// it is not linked).
	FormationJointIndex                 m_FormationJointIndex;

	// The current pose of the Husk in the formation (in the local-space
	// of the entity). Note: this can be an interpolated position and doesn't
	// necessarily be the same as any of the formation joints.
	QuatT                               m_FormationLocalPose;

	// Information on how the Husks is transitioning between joints (if needed).
	ModuleInstanceFormationJointTransitionInfo m_FormationTransitionInfo;

	// At what time index we are allowed to start firing (< 0.0f if we are not 
	// allowed to open fire) (in seconds).
	float                               m_AllowFiringTimeIndex;

	// How long we are allowed to fire once we are firing (< 0.0f if we
	// are allowed to fire indefinitely) (in seconds).
	float                               m_AllowFiringDuration;


public:
	ModuleInstanceHuskInfo();
	ModuleInstanceHuskInfo(const EntityId entityID, const StateID stateID, const Vec3& spawnedWorldPos, 
		const float movementSmoothingFactor, const ModuleInstanceHuskOffensiveInfo& offensive, 
		const FormationJointIndex formationJointIndex, const QuatT& formationLocalPose);

	// Life-time:
	void                                Serialize(TSerialize ser);
};

typedef std::vector<ModuleInstanceHuskInfo> ModuleInstanceHuskInfos;


}; // namespace Mastermind


#endif // !defined(MastermindInstanceHuskInfo_h)