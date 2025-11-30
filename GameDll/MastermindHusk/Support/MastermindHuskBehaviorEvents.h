// ===========================================================================
// ===========================================================================
// ===========================================================================
// ====
// ==== Mastermind Husk Entity.
// ====
// ==== The Mastermind can resurrect dead troops and form them into Husks 
// ==== slaves 
// ====
//

//<<<<< SPRUIT


#ifndef __MASTERMIND_HUSK_BEHAVIOR_EVENTS__H__
#define __MASTERMIND_HUSK_BEHAVIOR_EVENTS__H__

#include "State.h"

enum EMastermindHuskStates
{
	eMastermindHuskState_Behavior = STATE_FIRST,
};


enum EMastermindHuskBehaviorEvent
{
	STATE_EVENT_MASTERMIND_HUSK_PRE_PHYSICS_UPDATE = STATE_EVENT_CUSTOM,
	STATE_EVENT_MASTERMIND_HUSK_HIT,
	STATE_EVENT_MASTERMIND_HUSK_FORCE_STATE,
};



struct SStateEventPrePhysicsUpdate
	: public SStateEvent
{
	SStateEventPrePhysicsUpdate( const float frameTimeSeconds )
		: SStateEvent( STATE_EVENT_MASTERMIND_HUSK_PRE_PHYSICS_UPDATE )
	{
		AddData( frameTimeSeconds );
	}

	float GetFrameTimeSeconds() const { return GetData( 0 ).GetFloat(); }
};


struct SStateEventHit
	: public SStateEvent
{
	SStateEventHit( const HitInfo* pHit )
		: SStateEvent( STATE_EVENT_MASTERMIND_HUSK_HIT )
	{
		CRY_ASSERT( pHit );
		AddData( pHit );
	}

	const HitInfo* GetHit() const { return static_cast< const HitInfo* >( GetData( 0 ).GetPtr() ); }
};



struct SStateEventForceState
	: public SStateEvent
{
	SStateEventForceState(MastermindHusk::ForcedBehaviorState forcedState )
		: SStateEvent( STATE_EVENT_MASTERMIND_HUSK_FORCE_STATE )
	{
		AddData( forcedState );
	}

	MastermindHusk::ForcedBehaviorState GetForcedState() const { return static_cast< MastermindHusk::ForcedBehaviorState >( GetData( 0 ).GetInt() ); }
};


#endif // __MASTERMIND_HUSK_BEHAVIOR_EVENTS__H__
