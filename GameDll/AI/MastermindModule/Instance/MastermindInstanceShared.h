// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance - Shared.
// ====
// ==== Various definitions that are shared between various parts of the
// ==== Mastermind module instance components.
// ====
//


#pragma once

#if !defined(MastermindInstanceShared_h)
#define MastermindInstanceShared_h


#include "../MastermindConfig.h"

#include "../MastermindShared.h"


namespace Mastermind
{


// A joint ID (so this is an ID that is used to extract joint information
// from an ISkeletonPose), -1 if invalid.
typedef int16 JointID;

// The ID of buffable entities.
typedef CryFixedArray<EntityId, g_MastermindMaxBuffableTargetsAmount> BuffableEntities;

// The index of a formation joint (this is an index into m_FormationJoints),
// -1 if invalid.
typedef int FormationJointIndex;


// A helper class in which we store the current joints for each Husk.
// (these are extracted from the animation that is running on the Mastermind).
class MasterminInstanceAnimationHuskJoints
{
public:

	// The joint ID for the pivot  (-1 if not initialized).
	// This is the joint where the Husk will be located at in the formation.
	JointID                             m_PivotJointID;

	// The animation joint IDs (-1 if not initialized).
	JointID                             m_AniJointIDs[HuskAnimationJoint_TotalAmount];

	// The joints poses for the Husk, relative to the pivot joint (this is also 
	// the pivot in the formation).
	MasterminInstanceAnimationHuskJointPoses m_AniJointPoses;


public:

	MasterminInstanceAnimationHuskJoints();
};


}; // namespace Mastermind


#endif // MastermindInstanceShared_h