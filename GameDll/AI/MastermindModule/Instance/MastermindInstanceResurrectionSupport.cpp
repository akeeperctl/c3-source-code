// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance -- Resurrection Support.
// ====
// ==== Support classes for the resurrection component of the Mastermind 
// ==== module instance.
// ====
//


#include "StdAfx.h"

#include "MastermindInstanceResurrection.h"


#include "CryAssert.h"
#include "primitives.h"


namespace Mastermind
{	


using namespace primitives;


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstanceEntityInfo -- ModuleInstanceEntityInfo -- 
//
// ============================================================================
// ============================================================================
// ============================================================================


ModuleInstanceEntityInfo::ModuleInstanceEntityInfo():	
m_EntityID((EntityId)0)
	, m_TypeID(mrctidUndefined)
	, m_HusksAmount(0)
	, m_WorldPos(ZERO)	
{
}


ModuleInstanceEntityInfo::ModuleInstanceEntityInfo(	
	const EntityId entityID, 
	const ModuleResurrectableCandidateTypeID typeID,
	const int husksAmount,
	const Vec3& worldPos) :	
m_EntityID(entityID)
	, m_TypeID(typeID)
	, m_HusksAmount(husksAmount)
	, m_WorldPos(worldPos)	
{	
	assert(entityID != ((EntityId)0));
	assert(typeID != mrctidUndefined);
}


void ModuleInstanceEntityInfo::Serialize(TSerialize ser)
{
	ser.BeginGroup("ModuleInstanceEntityInfo");

	ser.Value("EntityID", m_EntityID);
	ser.EnumValue("TypeID", m_TypeID, mrctidUndefined, mrctidLast);
	ser.Value("HusksAmount", m_HusksAmount);
	ser.Value("WorldPos", m_WorldPos);

	ser.EndGroup();
}


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstanceResurrectionSpinFormationInfo --
//
// ============================================================================
// ============================================================================
// ============================================================================

ModuleInstanceResurrectionSpinFormationInfo::ModuleInstanceResurrectionSpinFormationInfo() :
	m_EntityID((EntityId)0)
	, m_StartTimeIndex(0.0f)
	, m_MaxHeightOffset(0.0f)
	, m_InitialHeightOffset(0.0f)
	, m_CurrentHeightOffset(0.0f)
	, m_RotationAngle(0.0f)
	, m_MaxAngularVelocity(0.0f)
	, m_RadiusChangeStartTimeIndex(-1.0f)
	, m_InitialRadiusXY(0.0f)
	, m_CurrentRadiusXY(0.0f)
	, m_DestinationRadiusXY(0.0f)
{
}


} // namespace Mastermind Settings --