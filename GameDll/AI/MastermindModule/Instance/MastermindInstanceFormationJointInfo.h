// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance - Formation Joint Info
// ====
// ==== Information and binding with the joints of the Mastermind that are
// ==== used for animation the Husk swarm.
// ====
//


#pragma once

#if !defined(MastermindInstanceFormationJointInfo_h)
#define MastermindInstanceFormationJointInfo_h


#include "MastermindInstanceShared.h"


namespace Mastermind
{


// A simple container in which we store information for a joint in the 
// entity's skeleton pose that is used for the Husk Formation.
class ModuleInstanceFormationJointInfo
{
public:

	// The joint to which we are attached or interpolating towards ID (-1 if it 
	// doesn't exist).
	JointID                                m_JointID;

	// The current pose in the local-space of the Mastermind entity.
	QuatT                                  m_LocalPose;


public:

	ModuleInstanceFormationJointInfo();

	// Life-time:
	void                                   Serialize(TSerialize ser);
};

typedef std::vector<ModuleInstanceFormationJointInfo> ModuleInstanceFormationJointInfos;


}; // namespace Mastermind


#endif // !defined(MastermindInstanceFormationJointInfo_h)