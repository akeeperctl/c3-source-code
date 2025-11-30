#ifndef __ANIMATION_ACTION_HUSK_FORMATION__H__
#define __ANIMATION_ACTION_HUSK_FORMATION__H__

#include <ICryMannequin.h>

class CAnimationActionHuskFormation
	: public TAction< SAnimationContext >
{
public:
	typedef TAction< SAnimationContext > TBase;

	DEFINE_ACTION( "AnimationActionHuskFormation" );

	CAnimationActionHuskFormation()
	: TAction< SAnimationContext >( 1, FRAGMENT_ID_INVALID, TAG_STATE_EMPTY, IAction::NoAutoBlendOut | IAction::Interruptable )
	{
	}

	~CAnimationActionHuskFormation()
	{
	}

	virtual void OnInitialise()
	{
		static const uint32 s_fragmentCrc = gEnv->pSystem->GetCrc32Gen()->GetCRC32Lowercase( "HuskFormation" );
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
		return (context.controllerDef.m_fragmentIDs.Find("HuskFormation") != FRAGMENT_ID_INVALID);
	}
};

#endif // __ANIMATION_ACTION_HUSK_FORMATION__H__