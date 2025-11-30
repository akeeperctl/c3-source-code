// ===========================================================================
// ===========================================================================
// ===========================================================================
// ====
// ==== Animation Action Mastermind Husk.
// ====
// ==== Interface with the CryMannequin system to play animations.
// ====
//


#ifndef __ANIMATION_ACTION_MASTERMIND_HUSK__H__
#define __ANIMATION_ACTION_MASTERMIND_HUSK__H__

#include <ICryMannequin.h>

class CAnimationActionMastermindHusk
	: public TAction< SAnimationContext >
{
public:
	typedef TAction< SAnimationContext > BaseClass;

	DEFINE_ACTION( "AnimationActionMastermindHusk" );

	CAnimationActionMastermindHusk( FragmentID fragmentId )
	 : TAction< SAnimationContext >( 0, fragmentId, TAG_STATE_EMPTY )
	{
	}

	virtual EPriorityComparison ComparePriority( const IAction& currentAction ) const
	{
		assert( &currentAction != this );
		return Higher;
	}
};

#endif // __ANIMATION_ACTION_MASTERMIND_HUSK__H__