#ifndef __ANIMATION_ACTION_PINGER_MOUTH__H__
#define __ANIMATION_ACTION_PINGER_MOUTH__H__

#include <ICryMannequin.h>


class CAnimationActionPingerMouth
	: public TAction< SAnimationContext >
{
public:
	typedef TAction< SAnimationContext > TBase;

	DEFINE_ACTION( "AnimationActionPingerMouth" );


	CAnimationActionPingerMouth()
	: TAction< SAnimationContext >( 1, FRAGMENT_ID_INVALID, TAG_STATE_EMPTY, IAction::NoAutoBlendOut | IAction::Interruptable )
	{
	}

	~CAnimationActionPingerMouth()
	{
	}

	virtual void OnInitialise()
	{
		static const uint32 s_fragmentCrc = gEnv->pSystem->GetCrc32Gen()->GetCRC32Lowercase( fragmentName );
		const FragmentID fragmentId = m_context->controllerDef.m_fragmentIDs.Find( s_fragmentCrc );

		SetFragment( fragmentId );
	}

	virtual EStatus Update( float elapsedSeconds )
	{
		TBase::Update( elapsedSeconds );

		const IScope& rootScope = GetRootScope();
		const bool foundBetterMatchingFragment = rootScope.IsDifferent( m_fragmentID, m_fragTags );
		if ( foundBetterMatchingFragment )
		{
			SetFragment( m_fragmentID, m_fragTags );
		}

		return m_eStatus;
	}

	static bool IsSupported( const SAnimationContext& context )
	{
		return (context.controllerDef.m_fragmentIDs.Find(fragmentName) != FRAGMENT_ID_INVALID);
	}


private:

	static const char fragmentName[];
};


const char CAnimationActionPingerMouth::fragmentName[] = "PingerMouth";


#endif // __ANIMATION_ACTION_PINGER_MOUTH__H__