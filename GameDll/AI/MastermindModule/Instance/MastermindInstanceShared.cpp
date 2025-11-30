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


#include "StdAfx.h"

#include "MastermindInstanceShared.h"


namespace Mastermind
{


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- MasterminInstanceAnimationHuskJoints -- MasterminInstanceAnimationHuskJoints --
//
// ============================================================================
// ============================================================================
// ============================================================================


MasterminInstanceAnimationHuskJoints::MasterminInstanceAnimationHuskJoints() :
	m_PivotJointID((JointID)-1)
	, m_AniJointPoses()
{
	int index;
	for (index = 0 ; index < HuskAnimationJoint_TotalAmount ; index++)
	{
		m_AniJointIDs[index] = (JointID)-1;	
	}
}


}; // namespace Mastermind
