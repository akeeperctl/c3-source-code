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


#include "StdAfx.h"

#include "MastermindInstanceHuskInfo.h"


namespace Mastermind
{	


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstanceHuskOffensiveInfo -- ModuleInstanceHuskOffensiveInfo --
//
// ============================================================================
// ============================================================================
// ============================================================================


ModuleInstanceHuskOffensiveInfo::ModuleInstanceHuskOffensiveInfo() :
	m_RadiusWobbleAngle(0.0f)
	, m_RadiusWobbleAngularVelocity(0.0f)
{
}


ModuleInstanceHuskOffensiveInfo::ModuleInstanceHuskOffensiveInfo(
	const float radiudWobbleAngle, const float radiusWobbleAngularVelocity) :
	m_RadiusWobbleAngle(radiudWobbleAngle)
	, m_RadiusWobbleAngularVelocity(radiusWobbleAngularVelocity)
{
}


void ModuleInstanceHuskOffensiveInfo::Serialize(TSerialize ser)
{
	ser.BeginGroup("ModuleInstanceHuskOffensiveInfo");

	ser.Value("RadiusWobbleAngle", m_RadiusWobbleAngle);
	ser.Value("RadiusWobbleAngularVelocity", m_RadiusWobbleAngularVelocity);

	ser.EndGroup();
}


// ============================================================================
//	Progress the offensive state.
//
//	In:		The amount of time that has passed since the last frame (>= 0.0f)
//	
void ModuleInstanceHuskOffensiveInfo::Progress(const float frameTime)
{
	m_RadiusWobbleAngle = AngleModRad(m_RadiusWobbleAngle + (frameTime * m_RadiusWobbleAngularVelocity));
}


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstanceFormationJointTransitionInfo --
//
// ============================================================================
// ============================================================================
// ============================================================================


ModuleInstanceFormationJointTransitionInfo::ModuleInstanceFormationJointTransitionInfo() :
	m_State(JointTransState_None)
	, m_FromFormationJointIndex(-1)
	, m_FromLocalPose(ZERO)
	, m_FromLocalPosStartInterpol(0.0f)
{
}


void ModuleInstanceFormationJointTransitionInfo::Serialize(TSerialize ser)
{
	ser.BeginGroup("ModuleInstanceFormationJointInfo");

	ser.EnumValue("State", m_State, JointTransState_None, JointInterpolState_Last);	
	ser.Value("FromFormationJointIndex", m_FromFormationJointIndex);
	ser.Value("FromLocalPoseT", m_FromLocalPose.t);
	ser.Value("FromLocalPoseQ", m_FromLocalPose.q);
	ser.Value("FromLocalPosStartInterpol", m_FromLocalPosStartInterpol);

	ser.EndGroup();
}


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstanceHuskInfo -- ModuleInstanceHuskInfo -- ModuleInstanceHuskInfo --
//
// ============================================================================
// ============================================================================
// ============================================================================


ModuleInstanceHuskInfo::ModuleInstanceHuskInfo() :
	m_EntityID((EntityId)0)
	, m_StateID(sidUndefined)
	, m_SpawnedWorldPos(ZERO)
	, m_MovementSmoothingFactor(0.0f)
	, m_Offensive()	
	, m_FormationJointIndex()
	, m_FormationLocalPose()
	, m_FormationTransitionInfo()
	, m_AllowFiringTimeIndex(-1.0f)
	, m_AllowFiringDuration(-1.0f)
{
}


ModuleInstanceHuskInfo::ModuleInstanceHuskInfo(
	const EntityId entityId,
	const StateID stateID,
	const Vec3& spawnedWorldPos,
	const float movementSmoothingFactor,
	const ModuleInstanceHuskOffensiveInfo& offensive,
	const FormationJointIndex formationJointIndex,
	const QuatT& formationLocalPose) :
	m_EntityID(entityId)
	, m_StateID(stateID)
	, m_SpawnedWorldPos(spawnedWorldPos)
	, m_MovementSmoothingFactor(movementSmoothingFactor)
	, m_Offensive(offensive)	
	, m_FormationJointIndex(formationJointIndex)
	, m_FormationLocalPose(formationLocalPose)
	, m_FormationTransitionInfo()
	, m_AllowFiringTimeIndex(-1.0f)
	, m_AllowFiringDuration(-1.0f)	
{
	assert(m_EntityID != (EntityId)0);
	assert(m_StateID != sidUndefined);
	assert((m_MovementSmoothingFactor >= 0.0f) && (m_MovementSmoothingFactor <= 1.0f));
}


void ModuleInstanceHuskInfo::Serialize(TSerialize ser)
{
	ser.BeginGroup("ModuleInstanceHuskInfo");

	ser.Value("EntityID", m_EntityID);
	ser.EnumValue("StateID", m_StateID, sidUndefined, sidLast);
	ser.Value("SpawnedWorldPos", m_SpawnedWorldPos);
	ser.Value("MovementSmoothingFactor", m_MovementSmoothingFactor);
	m_Offensive.Serialize(ser);
	ser.Value("FormationJointIndex", m_FormationJointIndex);
	ser.Value("FormationLocalPoseT", m_FormationLocalPose.t);
	ser.Value("FormationLocalPoseQ", m_FormationLocalPose.q);
	ser.Value("AllowFiringTimeIndex", m_AllowFiringTimeIndex);
	ser.Value("AllowFiringDuration", m_AllowFiringDuration);

	m_FormationTransitionInfo.Serialize(ser);

	ser.EndGroup();
}


} // namespace Mastermind
