/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2012.
-------------------------------------------------------------------------

Description: 3D msg which can handle input parsing HSM

-------------------------------------------------------------------------
History:
- 09:07:2012: Created by Dean Claassen

*************************************************************************/

#include "StdAfx.h"
#include "Msg3D.h"

#include "../Game.h"

#include "../SShootHelper.h"
#include "../WeaponSystem.h"

class CMsg3DBehavior : public CStateHierarchy< CMsg3D >
{
	DECLARE_STATE_CLASS_BEGIN( CMsg3D, CMsg3DBehavior )
		DECLARE_STATE_CLASS_ADD( CMsg3D, Showing )
		DECLARE_STATE_CLASS_ADD( CMsg3D, NotShowing )
		DECLARE_STATE_CLASS_ADD( CMsg3D, Displaying )
		DECLARE_STATE_CLASS_ADD( CMsg3D, FadingIn )
		DECLARE_STATE_CLASS_ADD( CMsg3D, FadingOut )
		DECLARE_STATE_CLASS_ADD( CMsg3D, Hidden )
	DECLARE_STATE_CLASS_END( CMsg3D )

private:
	TInteractiveMsgLocalizedStr m_origMsg; // Used for typing effect
	float		m_fElapsedShowTime;
	float		m_fElapsedFadeTime;
	float		m_fElapsedTypingTime;
	size_t	m_prevTypingRatio;
	bool		m_bShowOnly; // Used for editor mode so can see the localized hint
	bool		m_bTypingInProgress;
};

DEFINE_STATE_CLASS_BEGIN( CMsg3D, CMsg3DBehavior, eMsg3DState_Behavior, Hidden )
	DEFINE_STATE_CLASS_ADD( CMsg3D, CMsg3DBehavior, Showing, Root )
		DEFINE_STATE_CLASS_ADD( CMsg3D, CMsg3DBehavior, Displaying, Showing )
		DEFINE_STATE_CLASS_ADD( CMsg3D, CMsg3DBehavior, FadingIn, Showing )
		DEFINE_STATE_CLASS_ADD( CMsg3D, CMsg3DBehavior, FadingOut, Showing )
	DEFINE_STATE_CLASS_ADD( CMsg3D, CMsg3DBehavior, NotShowing, Root )
	DEFINE_STATE_CLASS_ADD( CMsg3D, CMsg3DBehavior, Hidden, Root )
DEFINE_STATE_CLASS_END( CMsg3D, CMsg3DBehavior )

const CMsg3DBehavior::TStateIndex CMsg3DBehavior::Root( CMsg3D& msg3D, const SStateEvent& event )
{
	switch ( event.GetEventId() )
	{
	case STATE_EVENT_INIT:
		{
			m_fElapsedShowTime = 0.0f;
			m_fElapsedFadeTime = 0.0f;
			m_fElapsedTypingTime = 0.0f;
			m_origMsg = L"";
			m_prevTypingRatio = 0;
			m_bShowOnly = false;
			m_bTypingInProgress = false;
		}
		break;
	case STATE_EVENT_RELEASE:
		{
		}
		break;
	case STATE_EVENT_MSG3D_RESET:
		{
			const SMsg3DResetEvent& eventCasted = static_cast< const SMsg3DResetEvent& >( event );
			const bool bEnteringGameMode = eventCasted.IsEnteringGameMode();
			if ( bEnteringGameMode )
			{
				m_bShowOnly = false;

				if ( !msg3D.m_bStartShowing ) // Don't want to show immediately
				{
					return State_NotShowing;
				}
			}
			else
			{
				m_bShowOnly = true;
			}

			return State_Showing;
		}
		break;
	}

	return State_Done;
}

const CMsg3DBehavior::TStateIndex CMsg3DBehavior::Showing( CMsg3D& msg3D, const SStateEvent& event )
{
	switch ( event.GetEventId() )
	{
	case STATE_EVENT_ENTER:
		{
			msg3D.UpdateFlashVisibility( true );
			msg3D.ActivateOutputPortBool( "OnShow" );
			m_fElapsedTypingTime = 0.0f;
			m_bTypingInProgress = false;

			if ( msg3D.m_bAlwaysFacing )
			{
				msg3D.EnableUpdate( true );
			}

			if ( !m_bShowOnly )
			{
				if ( msg3D.m_bUseTypeWriterEffect )
				{
					msg3D.EnableUpdate( true );
					m_origMsg = msg3D.m_msgLocalized;
					m_prevTypingRatio = 0;
					m_bTypingInProgress = true;

					// Currently only support plain text
					IFlashVariableObject* pTextObject = msg3D.m_msgObjects.m_pObjectRoot2DKeyboardMouseText;
					if ( pTextObject )
					{
						pTextObject->SetMember( "htmlText", SFlashVarValue( L"" ) );
					}
				}

				if ( msg3D.m_fFadeInTime > 0.0f )
				{
					return State_FadingIn;
				}
				else
				{
					return State_Displaying;
				}
			}
		}
		break;
	case STATE_EVENT_EXIT:
		{
			msg3D.UpdateFlashVisibility( false );
			msg3D.EnableUpdate( false );
			msg3D.ActivateOutputPortBool( "OnStopShow" );
		}
		break;
	case STATE_EVENT_MSG3D_STOPSHOWING:
		{
			return State_FadingOut;
		}
		break;
	case STATE_EVENT_MSG3D_HIDE:
		{
			return State_Hidden;
		}
		break;
	case STATE_EVENT_MSG3D_UPDATEMSG:
		{
			if ( !m_bTypingInProgress ) // Doesn't make sense to change text when typing in progress (Could happen oncontrolscheme change or changemsg port)
			{
				msg3D.UpdateMsg( msg3D.m_msg );
			}
		}
		break;
	case STATE_EVENT_MSG3D_UPDATE:
		{
			const SMsg3DUpdateEvent& eventCasted = static_cast< const SMsg3DUpdateEvent& >( event );
			const SEntityUpdateContext& ctx = eventCasted.GetUpdateContext();

			if ( !m_bShowOnly )
			{
				// Update typing
				if ( msg3D.m_bUseTypeWriterEffect && m_bTypingInProgress )
				{
					const float fElapsedTypingTime = m_fElapsedTypingTime += ctx.fFrameTime;
					m_fElapsedTypingTime = fElapsedTypingTime;

					const size_t length = m_origMsg.length();
					size_t ratio = int_round( ( fElapsedTypingTime * __fres( msg3D.m_fTypeWriterTime ) ) );
					if( m_prevTypingRatio != ratio )
					{
						if ( ratio >= length )
						{
							ratio = length;
						}

						TInteractiveMsgLocalizedStr msgLocalized = m_origMsg.substr( 0, ratio ).c_str();
						m_prevTypingRatio = ratio;

						IFlashVariableObject* pTextObject = msg3D.m_msgObjects.m_pObjectRoot2DKeyboardMouseText;
						if ( pTextObject )
						{
							pTextObject->SetMember( "htmlText", SFlashVarValue( msgLocalized.c_str() ) );
						}
					}

					if ( ratio == length )
					{
						m_bTypingInProgress = false;
						msg3D.ActivateOutputPortBool( "OnTypingDone" );
					}
				}
			}
		}
		break;
	}


	return State_Continue;
}

const CMsg3DBehavior::TStateIndex CMsg3DBehavior::NotShowing( CMsg3D& msg3D, const SStateEvent& event )
{
	switch ( event.GetEventId() )
	{
	case STATE_EVENT_MSG3D_STARTSHOWING:
		{
			return State_Showing;
		}
		break;
	case STATE_EVENT_MSG3D_HIDE:
		{
			return State_Hidden;
		}
		break;
	}

	return State_Continue;
}

const CMsg3DBehavior::TStateIndex CMsg3DBehavior::Displaying( CMsg3D& msg3D, const SStateEvent& event )
{
	switch ( event.GetEventId() )
	{
	case STATE_EVENT_ENTER:
		{
			m_fElapsedShowTime = 0.0f;

			if ( !m_bShowOnly )
			{
				if ( msg3D.m_fShowDuration > 0.0f )
				{
					msg3D.EnableUpdate( true );
				}
			}
		}
		break;
	case STATE_EVENT_EXIT:
		{
			msg3D.EnableUpdate( false );
		}
		break;
	case STATE_EVENT_MSG3D_UPDATE:
		{
			const SMsg3DUpdateEvent& eventCasted = static_cast< const SMsg3DUpdateEvent& >( event );
			const SEntityUpdateContext& ctx = eventCasted.GetUpdateContext();

			if ( !m_bShowOnly )
			{
				// Update show timer
				const float fShowDuration = msg3D.m_fShowDuration;
				if ( fShowDuration > 0.0f )
				{
					const float fElapsedShowTime = m_fElapsedShowTime += ctx.fFrameTime;
					m_fElapsedShowTime = fElapsedShowTime;

					if ( fElapsedShowTime >= fShowDuration )
					{
						msg3D.ActivateOutputPortBool( "OnShowTimerDone" );
						return State_FadingOut;
					}
				}
			}
		}
		break;
	}


	return State_Continue;
}

const CMsg3DBehavior::TStateIndex CMsg3DBehavior::FadingIn( CMsg3D& msg3D, const SStateEvent& event )
{
	switch ( event.GetEventId() )
	{
	case STATE_EVENT_ENTER:
		{
			if ( !msg3D.m_bAlwaysFacing ) // Otherwise always enabled
			{
				msg3D.EnableUpdate( true );
			}

			m_fElapsedFadeTime = 0.0f;

			// Set initially now to avoid delay before update
			IFlashVariableObject* pRootObject = msg3D.m_msgObjects.m_pObjectRoot;
			if ( pRootObject )
			{
				SFlashDisplayInfo info;
				info.SetAlpha( 0.f );
				pRootObject->SetDisplayInfo( info );
			}

			if ( msg3D.m_fFadeInTime <= 0.0f )
			{
				return State_Showing;
			}
		}
		break;
	case STATE_EVENT_EXIT:
		{
			if ( !msg3D.m_bAlwaysFacing ) // Otherwise always enabled
			{
				msg3D.EnableUpdate( false );
			}

			IFlashVariableObject* pRootObject = msg3D.m_msgObjects.m_pObjectRoot;
			if ( pRootObject )
			{
				SFlashDisplayInfo info;
				info.SetAlpha( 100.f );
				pRootObject->SetDisplayInfo( info );
			}
		}
		break;
	case STATE_EVENT_MSG3D_UPDATE:
		{
			const SMsg3DUpdateEvent& eventCasted = static_cast< const SMsg3DUpdateEvent& >( event );
			const SEntityUpdateContext& ctx = eventCasted.GetUpdateContext();

			const float fFadeInTime = msg3D.m_fFadeInTime;
			const float fElapsedTime = m_fElapsedFadeTime += ctx.fFrameTime;
			m_fElapsedFadeTime = fElapsedTime;

			IFlashVariableObject* pRootObject = msg3D.m_msgObjects.m_pObjectRoot;
			if ( pRootObject )
			{
				const float fAlpha = LERP(0.f, 100.f, fElapsedTime * __fres( fFadeInTime ));
				SFlashDisplayInfo info;
				info.SetAlpha( fAlpha );
				pRootObject->SetDisplayInfo( info );
			}

			if ( fElapsedTime >= fFadeInTime )
			{
				msg3D.ActivateOutputPortBool( "OnFadedIn" );
				return State_Displaying;
			}
		}
		break;
	}

	return State_Continue;
}

const CMsg3DBehavior::TStateIndex CMsg3DBehavior::FadingOut( CMsg3D& msg3D, const SStateEvent& event )
{
	switch ( event.GetEventId() )
	{
	case STATE_EVENT_ENTER:
		{
			if ( !msg3D.m_bAlwaysFacing ) // Otherwise always enabled
			{
				msg3D.EnableUpdate( true );
			}

			m_fElapsedFadeTime = 0.0f;

			if ( msg3D.m_fFadeOutTime <= 0.0f )
			{
				return State_NotShowing;
			}
		}
		break;
	case STATE_EVENT_EXIT:
		{
			if ( !msg3D.m_bAlwaysFacing ) // Otherwise always enabled
			{
				msg3D.EnableUpdate( false );
			}

			IFlashVariableObject* pRootObject = msg3D.m_msgObjects.m_pObjectRoot;
			if ( pRootObject )
			{
				SFlashDisplayInfo info;
				info.SetAlpha( 100.f );
				pRootObject->SetDisplayInfo( info );
			}
		}
		break;
	case STATE_EVENT_MSG3D_UPDATE:
		{
			const SMsg3DUpdateEvent& eventCasted = static_cast< const SMsg3DUpdateEvent& >( event );
			const SEntityUpdateContext& ctx = eventCasted.GetUpdateContext();

			const float fFadeOutTime = msg3D.m_fFadeOutTime;
			const float fElapsedTime = m_fElapsedFadeTime += ctx.fFrameTime;
			m_fElapsedFadeTime = fElapsedTime;

			const float fAlpha = LERP( 100.f, 0.f, fElapsedTime * __fres( fFadeOutTime ) );

			IFlashVariableObject* pRootObject = msg3D.m_msgObjects.m_pObjectRoot;
			if ( pRootObject )
			{
				SFlashDisplayInfo info;
				info.SetAlpha( fAlpha );
				pRootObject->SetDisplayInfo( info );
			}

			if ( fElapsedTime >= fFadeOutTime )
			{
				msg3D.ActivateOutputPortBool( "OnFadedOut" );
				return State_NotShowing;
			}
		}
		break;
	}

	return State_Continue;
}

const CMsg3DBehavior::TStateIndex CMsg3DBehavior::Hidden( CMsg3D& msg3D, const SStateEvent& event )
{
	switch ( event.GetEventId() )
	{
	case STATE_EVENT_ENTER:
		{
			msg3D.ActivateOutputPortBool( "OnHide" );
		}
		break;
	case STATE_EVENT_EXIT:
		{
			msg3D.ActivateOutputPortBool( "OnUnhide" );
		}
		break;
	case STATE_EVENT_MSG3D_UNHIDE:
		{
			if ( msg3D.m_bStartShowing )
			{
				return State_Showing;
			}
			else
			{
				return State_NotShowing;
			}
		}
		break;
	}

	return State_Continue;
}

//////////////////////////////////////////////////////////////////////////
