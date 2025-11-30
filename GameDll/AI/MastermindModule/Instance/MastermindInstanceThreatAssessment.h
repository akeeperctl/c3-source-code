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


#pragma once

#if !defined(MastermindInstanceThreatAssessment_h)
#define MastermindInstanceThreatAssessment_h


namespace Mastermind
{


// The threat assessment for a target.
class ModuleInstanceThreatAssessment
{
public:
	// The various defensive modes of the target.
	enum DefensiveMode
	{
		dmInvalid = 0,		// Only used for debugging and error handling.
		dmNone,
		dmArmored,
		dmCloaked,
		dmLast				// Only used for serialization.
	};


	// The various offensive modes of the target.
	enum OffensiveMode
	{
		omInvalid = 0,          // Only used for debugging and error handling.
		omNone,		
		omThrowableGrenade,     // Class: CThrow.
		omRocketLauncher,
		omOther,                // 'Normal' weapons such as pistols, SMG, machine guns...
		omLast					// Only used for serialization.
	};


public:
	// The defensive mode (dmUnknown if undefined).
	DefensiveMode                       m_DefensiveMode;

	// The offensive mode (omUnknown if undefined).
	OffensiveMode                       m_OffensiveMode;


public:
	ModuleInstanceThreatAssessment();

	// Operator overloading:
	bool                                operator!=(const ModuleInstanceThreatAssessment& rhs) const;

	// Validation:
	void                                Invalidate();
	bool                                IsInvalid() const;

	// Configuration:
	void                                SelectMinimal();

	// Life-time:
	void                                Serialize(TSerialize ser);
};


}; // namespace Mastermind


#endif // !defined(MastermindInstanceThreatAssessment_h)