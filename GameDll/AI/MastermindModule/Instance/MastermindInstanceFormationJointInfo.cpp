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


#include "StdAfx.h"

#include "MastermindInstanceFormationJointInfo.h"


namespace Mastermind
{


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstanceFormationJointInfo -- ModuleInstanceFormationJointInfo --
//
// ============================================================================
// ============================================================================
// ============================================================================


ModuleInstanceFormationJointInfo::ModuleInstanceFormationJointInfo() :
	m_JointID(-1)
	, m_LocalPose(ZERO)
{
}


void ModuleInstanceFormationJointInfo::Serialize(TSerialize ser)
{
	ser.BeginGroup("ModuleInstanceFormationJointInfo");

	ser.Value("JointID",  m_JointID);	
	ser.Value("LocalPoseT", m_LocalPose.t);
	ser.Value("LocalPoseQ", m_LocalPose.q);

	ser.EndGroup();
}


} // namespace Mastermind
