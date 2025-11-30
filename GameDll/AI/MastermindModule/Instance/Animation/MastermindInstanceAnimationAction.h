#ifndef __ANIMATION_ACTION_MASTERMIND__H__
#define __ANIMATION_ACTION_MASTERMIND__H__

#include <ICryMannequin.h>
#include "PlayerAnimation.h"

class CAnimationActionMastermind
	: public TAction< SAnimationContext >
{
public:
	typedef TAction< SAnimationContext > BaseClass;

	DEFINE_ACTION( "AnimationActionMastermind" );

	CAnimationActionMastermind( FragmentID fragmentId )
	 : TAction< SAnimationContext >( PP_PlayerAction, fragmentId )
	{
	}

	~CAnimationActionMastermind()
	{
	}
};


#endif