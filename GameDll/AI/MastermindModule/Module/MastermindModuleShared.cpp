// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Shared
// ====
// ==== Various definitions that are shared between mastermind modules and
// ==== mastermind module instances.
// ====
//


#include "StdAfx.h"

#include "MastermindModuleShared.h"


namespace Mastermind
{	


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleResurrectableCandidateEntityInfo --
//
// ============================================================================
// ============================================================================
// ============================================================================


ModuleResurrectableCandidateEntityInfo::ModuleResurrectableCandidateEntityInfo() :
	m_EntityID((EntityId)0)
	, m_TypeID(mrctidUndefined)
	, m_HusksAmount(0)
	, m_LockCount(0u)
	, m_LockedByEntityID((EntityId)0)
{
}


ModuleResurrectableCandidateEntityInfo::ModuleResurrectableCandidateEntityInfo(
	const EntityId entityID, 
	const ModuleResurrectableCandidateTypeID typeID,
	const int husksAmount) :
	m_EntityID(entityID)
	, m_TypeID(typeID)
	, m_HusksAmount(husksAmount)
	, m_LockCount(0u)
	, m_LockedByEntityID((EntityId)0)
{
	assert(entityID != ((EntityId)0));
	assert(typeID != mrctidUndefined);
	assert((husksAmount >= 0) || (husksAmount == -1));
}


ModuleResurrectableCandidateEntityInfo::ModuleResurrectableCandidateEntityInfo(const ModuleResurrectableCandidateEntityInfo& source) :
	m_EntityID(source.m_EntityID)
	, m_TypeID(source.m_TypeID)
	, m_HusksAmount(source.m_HusksAmount)
	, m_LockCount(source.m_LockCount)
	, m_LockedByEntityID(source.m_LockedByEntityID)
{
}


void ModuleResurrectableCandidateEntityInfo::Serialize(TSerialize ser)
{
	ser.BeginGroup("ModuleResurrectableCandidateEntityInfo");

	ser.Value("EntityID", m_EntityID);
	ser.EnumValue("TypeID", m_TypeID, mrctidUndefined, mrctidLast);
	ser.Value("HusksAmount", m_HusksAmount);
	ser.Value("LockCount", m_LockCount);
	ser.Value("LockedByEntityID", m_LockedByEntityID);

	ser.EndGroup();
}


} // namespace Mastermind
