// ===========================================================================
// ===========================================================================
// ===========================================================================
// ====
// ==== Mastermind Husk Shared.
// ====
// ==== Various definitions of the Mastermind Husk entity that are shared 
// ==== with other places in the source code.
// ====
//


#ifndef __MASTERMIND_HUSK_SHARED_H__
#define __MASTERMIND_HUSK_SHARED_H__


namespace MastermindHusk
{


// The various Mastermind Husk forced behavior state Ids.
enum ForcedBehaviorState
{
	ForcedBehaviorState_Spawning = 0,	// The husk is spawned (being formed).
	ForcedBehaviorState_Activate,		// The husk has been formed and now becomes active ('alive').
	ForcedBehaviorState_Kamikaze,		// The husk is sent into a kamikaze attack.
	ForcedBehaviorState_Explode,		// The husk explodes.

	ForcedBehaviorState_Count			// Only used for serialization and error handling.
};


// The various Mastermind Husk orientation modes.
enum OrientationMode
{
	OrientationMode_Undefined = 0,		// Only used for debugging and error handling.
	OrientationMode_LookAtTarget,		// Look at the current attention target (if there is none then 
										// just assume the orientation of the Mastermind joint
										// to which we are attached).
	OrientationMode_MastermindJoint,	// Align with the orientation of the Mastermind joint
										// to which we are attached.
	OrientationMode_KamikazeDirection,	// Aligned with the direction of the Kamikaze attack.

	OrientationMode_Last				// Only used for serialization.
};


// The various Mastermind Husk attack modes.
enum AttackMode
{
	AttackMode_Undefined = 0,		// Only used for debugging and error handling.
	AttackMode_Disabled,			// Don't attack.
	AttackMode_NormalRapidFire,		// Normal: rapid fire.
	AttackMode_NormalHeavyBlast,	// Normal: performing slow but heavy blasts.
	AttackMode_AttackOverWall,

	AttackMode_Last					// Only used for serialization.
};


}	// MastermindHusk



#endif // __MASTERMIND_HUSK_SHARED_H__