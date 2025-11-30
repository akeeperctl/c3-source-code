// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance - Weak Spot
// ====
// ==== A simple controller for showing the Mastermind's weak-spot.
// ====
//


#pragma once

#if !defined(MastermindInstanceWeakSpot_h)
#define MastermindInstanceWeakSpot_h


#include "MastermindInstanceShared.h"


namespace Mastermind
{

// Forward declarations:
class MastermindModuleInstance;


// The weak-spot visualization controller.
class ModuleInstanceWeakSpot
{
public:

	ModuleInstanceWeakSpot();

	// Life-cycle:
	void                                Setup(MastermindModuleInstance* ownerInstance);
	void                                Destroy();
	void                                Serialize(TSerialize ser);
	void                                Update(const float frameTime);

	// Control:
	void                                Revealed();
	void                                Hidden();

	// Queries:
	bool                                IsRevealed() const { return m_ShownFlag; }
	float                               GetWeakSpotRevealStartTime() const { return m_WeakSpotRevealStartTimeIndex; }

private:

	// A pointer to the owner Mastermind module instance (NULL if not initialized).
	MastermindModuleInstance*           m_OwnerInstance;

	// The joint ID of the weak-spot (-1 if undefined).
	JointID                             m_JointID;

	// True if the weak-spot is currently shown; otherwise false.
	bool                                m_ShownFlag;

	// The time index at which the weak-spot reveal started (>= 0.0f) (in seconds).
	float                               m_WeakSpotRevealStartTimeIndex;

	// The debug marker rotation angle in the range of [0.0f .. 2 * PI] (in radians).
	float                               m_DebugMarkerRotationAngle;

	// True if we should always show the marker; false if we should only show it from behind.
	bool                                m_AlwaysShowFlag;


private:

	// Life-cycle:
	void                                LinkWithJoints();

	// Control:
	bool                                ShouldWeakSpotBeShown() const;
	void                                Show();
	void                                Hide();

	// Owner interfacing:
	bool                                RetrieveWeakSpotPos(Vec3* worldPos) const;

	// Debug:	
	void                                RenderDebugMarker(const float frameTime);
};


}; // namespace Mastermind


#endif // !defined(MastermindInstanceWeakSpot_h)