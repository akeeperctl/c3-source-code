// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance - Threat Assessment
// ====
// ==== This system is used by the Mastermind to assess the kind of threat 
// ==== from its current attention target so that it can apply counter-measures.
// ====
//


#include "StdAfx.h"

#include "MastermindInstanceThreatAssessment.h"


namespace Mastermind
{	


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstanceThreatAssessment -- ModuleInstanceThreatAssessment --
//
// ============================================================================
// ============================================================================
// ============================================================================


ModuleInstanceThreatAssessment::ModuleInstanceThreatAssessment()
{
	Invalidate();
}


bool ModuleInstanceThreatAssessment::operator!=(const ModuleInstanceThreatAssessment& rhs) const
{
	return ( 
		(m_DefensiveMode != rhs.m_DefensiveMode) ||
		(m_OffensiveMode != rhs.m_OffensiveMode)    );
}


// ============================================================================
//	Invalidate the entire assessment.
//
void ModuleInstanceThreatAssessment::Invalidate()
{
	m_DefensiveMode = dmInvalid;
	m_OffensiveMode = omInvalid;
}


// ============================================================================
//	Query if the assessment is somehow invalid.
//
//	Returns:	True if invalid; otherwise false.
//
bool ModuleInstanceThreatAssessment::IsInvalid() const
{
	return ( (m_DefensiveMode == dmInvalid) || (m_OffensiveMode == omInvalid) );
}


// ============================================================================
//	Select a minimal amount of 'threat'.
//
void ModuleInstanceThreatAssessment::SelectMinimal()
{
	m_DefensiveMode = dmNone;
	m_OffensiveMode = omNone;
}


void ModuleInstanceThreatAssessment::Serialize(TSerialize ser)
{
	ser.BeginGroup("ModuleInstanceThreatAssessment");

	ser.EnumValue("DefensiveMode", m_DefensiveMode, dmInvalid, dmLast);
	ser.EnumValue("OffensiveMode", m_OffensiveMode, omInvalid, omLast);

	ser.EndGroup();
}


} // namespace Mastermind
