/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2011.
-------------------------------------------------------------------------

Description: 

-------------------------------------------------------------------------
History:
- 2.9.11: Created by Stephen M. North.

*************************************************************************/
#include "StdAfx.h"

#include "PlayerStateLedge.h"
#include "Player.h"
#include "ICameraMode.h"
#include "PlayerCamera.h"

#include "InteractiveActionController.h"
#include "State.h"

#include "PlayerStateTrainRide.h"

#include "MovementAction.h"
#include "PlayerStateUtil.h"

#include "EntityUtility/EntityScriptCalls.h"
#include "Utility/Splines.h"

#include "GameActions.h"
#include "GameConstantCVars.h"

#include "PlayerPlugin_Interaction.h"

struct SButtonMashingProgressStatus
{
	SButtonMashingProgressStatus()
		: m_progress(0.0f)
		, m_fightTime(0.0f)
	{

	}

	void  Reset( const float initialProgress ) 
	{ 
		m_progress = clamp_tpl(initialProgress, 0.0f, 1.0f); 
		m_fightTime = 0.0f;
	}

	void Add( const float add ) { m_progress = clamp_tpl(m_progress + add, 0.0f, 1.0f); }
	float Get( ) const { return m_progress; }

	void  Tick( const float frameTime ) { m_fightTime += frameTime; }
	float GetTime() const { return m_fightTime; };

private:

	float m_progress;
	float m_fightTime;
};

struct SButtonMashingBeamingStatus
{
	SButtonMashingBeamingStatus()
		: m_beamingDestination( ZERO, IDENTITY )
		, m_startBeamTimeOut(0.3f)
		, m_holsterItemTimeOut(0.3f)
		, m_beamTimeOut(0.0f)
		, m_done(false)
		, m_movePlayerDuringFight(false)
	{

	}

	void SetUpPathAndSpeed( const Vec3& start, const Vec3& end, const float pathTime )
	{
		Vec3 pathDirection = (end - start);
		const float pathLength = pathDirection.NormalizeSafe();

		Vec3 midPoint = start + (pathDirection * pathLength * 0.05f);
		midPoint.z = start.z + (end.z - start.z) * 0.9f;

		const int SAMPLE_POINT_COUNT = 3;
		const Vec3 SAMPLE_POINTS[SAMPLE_POINT_COUNT] = { start, midPoint , end  };
		const float SAMPLE_TIMES[SAMPLE_POINT_COUNT] = { 0.0f, 0.4f, 1.0f };

		m_path.clear();
		m_path.reserve_keys(SAMPLE_POINT_COUNT);

		for (int i = 0; i < SAMPLE_POINT_COUNT; ++i)
		{
			ISplineInterpolator::ValueType vals = {SAMPLE_POINTS[i].x, SAMPLE_POINTS[i].y, SAMPLE_POINTS[i].z};
			m_path.InsertKey(SAMPLE_TIMES[i], vals);
		}

		m_followPathSpeed = ((midPoint - start).len() + (end - midPoint).len()) / pathTime;
	}

	QuatT m_beamingDestination;

	CBSplineVec3	m_path;
	float					m_followPathSpeed;
	
	float m_startBeamTimeOut;
	float m_holsterItemTimeOut;
	float m_beamTimeOut;
	
	bool  m_movePlayerDuringFight;
	bool  m_done;
};

struct SButtonMashingData
{
	SStateEventButtonMashingSequence::Params    m_params;
	SStateEventButtonMashingSequence::CallBacks m_callbacks;

	QuatT CalculateBeamingTarget( const QuatT& refLocation ) const
	{
		IEntity* pEntity = gEnv->pEntitySystem->GetEntity( m_params.targetLocationId );
		if (pEntity != NULL)
		{
			return QuatT( pEntity->GetWorldTM() );
		}

		return (refLocation * QuatT(Vec3Constants<float>::fVec3_One * 5.0f, IDENTITY));
	}

	void Reset()
	{
		m_callbacks.onSequenceStart = NULL;
		m_callbacks.onSequenceUpdate = NULL;
		m_callbacks.onSequenceEnd = NULL;
	}
};

class CPlayerStateAnimationControlled : public CStateHierarchy<CPlayer>
{
	DECLARE_STATE_CLASS_BEGIN( CPlayer, CPlayerStateAnimationControlled )
		DECLARE_STATE_CLASS_ADD( CPlayer, EntryChoice )
		DECLARE_STATE_CLASS_ADD( CPlayer, InteractiveAction )
		DECLARE_STATE_CLASS_ADD( CPlayer, ZipLine )
		DECLARE_STATE_CLASS_ADD( CPlayer, StealthKill )
		DECLARE_STATE_CLASS_ADD( CPlayer, CutScene )
		DECLARE_STATE_CLASS_ADD( CPlayer, CutSceneTrainRide );
		DECLARE_STATE_CLASS_ADD( CPlayer, ButtonMashingSequence )
		DECLARE_STATE_CLASS_ADD( CPlayer, ButtonMashingSequenceSystemX )
		DECLARE_STATE_CLASS_ADD( CPlayer, ButtonMashingSequenceMasterMind )
	DECLARE_STATE_CLASS_END( CPlayer )

private:

	void EnterZipLine( CPlayer& player, const EntityId zipLineId, const CZipLineSpline& zipLineSpline, const bool manualExit, const bool stopAtEnd );

	void UpdateButtonMashingBeamingIntoPositionMovement( CPlayer& player, SCharacterMoveRequest& movementRequest, const QuatT& currentLocation, const float lastSequenceTime, const float sequenceTime, const bool followingTarget );
	void UpdateButtonMashingMovement( CPlayer& player, SCharacterMoveRequest& movementRequest, const QuatT& currentLocation, const QuatT& initialStartLocation, const float strugglingMovementDistance, const float strugglingMovementSpeed, const float progressStatus);
	void SnapPlayerIntoButtonMashingPositionIfNeeded(CPlayer& player);

	CInteractiveActionController m_interactiveActionController;
	
	CPlayerStateTrainRide m_stateTrainRide;
	bool									m_exitFromTrainToCutScene;

	CPlayerZipLineAction*        m_pPlayerActionZipLine;
	CPlayerZipLineAction::SerializeData m_zipLineSerializeData;

	SButtonMashingData m_buttonMashingData;
	SButtonMashingProgressStatus m_buttonMashingProgressStatus;
	SButtonMashingBeamingStatus  m_buttonMashingBeamingStatus;
};

DEFINE_STATE_CLASS_BEGIN( CPlayer, CPlayerStateAnimationControlled, PLAYER_STATE_ANIMATION, EntryChoice )
	DEFINE_STATE_CLASS_ADD( CPlayer, CPlayerStateAnimationControlled, EntryChoice, Root )
	DEFINE_STATE_CLASS_ADD( CPlayer, CPlayerStateAnimationControlled, InteractiveAction, Root )
	DEFINE_STATE_CLASS_ADD( CPlayer, CPlayerStateAnimationControlled, ZipLine, Root )
	DEFINE_STATE_CLASS_ADD( CPlayer, CPlayerStateAnimationControlled, StealthKill, Root )
	DEFINE_STATE_CLASS_ADD( CPlayer, CPlayerStateAnimationControlled, CutScene, Root )
	DEFINE_STATE_CLASS_ADD( CPlayer, CPlayerStateAnimationControlled, CutSceneTrainRide, CutScene )
	DEFINE_STATE_CLASS_ADD( CPlayer, CPlayerStateAnimationControlled, ButtonMashingSequence, Root )
		DEFINE_STATE_CLASS_ADD( CPlayer, CPlayerStateAnimationControlled, ButtonMashingSequenceSystemX, ButtonMashingSequence )
		DEFINE_STATE_CLASS_ADD( CPlayer, CPlayerStateAnimationControlled, ButtonMashingSequenceMasterMind, ButtonMashingSequence )
DEFINE_STATE_CLASS_END( CPlayer, CPlayerStateAnimationControlled )

const CPlayerStateAnimationControlled::TStateIndex CPlayerStateAnimationControlled::EntryChoice( CPlayer& player, const SStateEvent& event )
{
	switch( event.GetEventId() )
	{
	case PLAYER_EVENT_INTERACTIVE_ACTION:
		return State_InteractiveAction;
	case PLAYER_EVENT_ZIP_LINE:
		return State_ZipLine;
	case PLAYER_EVENT_STEALTHKILL:
		return State_StealthKill;
	case PLAYER_EVENT_CUTSCENE:
		if( static_cast<const SStateEventCutScene&> (event).IsEnabling() )
		{
			return State_CutScene;
		}
		else
		{
			CRY_ASSERT(false);
		}
		break;
	case PLAYER_EVENT_BUTTONMASHING_SEQUENCE:
		{
			const SStateEventButtonMashingSequence& buttonMashingEvent = static_cast<const SStateEventButtonMashingSequence&>(event);
			if(buttonMashingEvent.GetEnemyType() == SStateEventButtonMashingSequence::SystemX)
			{
				return State_ButtonMashingSequenceSystemX;
			}
			else if(buttonMashingEvent.GetEnemyType() == SStateEventButtonMashingSequence::MasterMind)
			{
				return State_ButtonMashingSequenceMasterMind;
			}
			else
			{
				CRY_ASSERT(false);
			}
		}
		break;

	}

	return State_Continue;
}

const CPlayerStateAnimationControlled::TStateIndex CPlayerStateAnimationControlled::Root( CPlayer& player, const SStateEvent& event )
{
	switch ( event.GetEventId() )
	{
	case STATE_EVENT_INIT:
		{
			m_pPlayerActionZipLine = NULL;
			m_exitFromTrainToCutScene = false;
		}
		break;
	}
	return State_Continue;
}

const CPlayerStateAnimationControlled::TStateIndex CPlayerStateAnimationControlled::StealthKill( CPlayer& player, const SStateEvent& event )
{
	switch( event.GetEventId() )
	{
	case STATE_EVENT_ENTER:
		m_flags.AddFlags(EPlayerStateFlags_Ground);
		if(player.IsPlayer())
		{
			gEnv->pGame->GetIGameFramework()->AllowSave( false );
		}
		break;
	case STATE_EVENT_EXIT:
		m_flags.ClearFlags(EPlayerStateFlags_Ground);
		if(player.IsPlayer())
		{
			gEnv->pGame->GetIGameFramework()->AllowSave( true );
		}
		break;
	case PLAYER_EVENT_COOP_ANIMATION_FINISHED:
		{
			EntityId targetEntityID = static_cast<const SStateEventCoopAnim&> (event).GetTargetEntityId();
			CActor* pTarget = static_cast<CActor*> (g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor( targetEntityID ));
			player.m_stealthKill.Leave( pTarget );
			if ( pTarget )
			{
				pTarget->HandleEvent( SGameObjectEvent( eCGE_ReactionEnd, eGOEF_ToExtensions ) );
			}
			RequestTransitionState( player, PLAYER_STATE_MOVEMENT );
		}
		break;
	}

	return State_Continue;
}


const CPlayerStateAnimationControlled::TStateIndex CPlayerStateAnimationControlled::InteractiveAction( CPlayer& player, const SStateEvent& event )
{
	switch( event.GetEventId() )
	{

	case STATE_EVENT_EXIT:
		m_flags.ClearFlags( EPlayerStateFlags_InteractiveAction );

		player.GetActorStats()->animationControlledID = 0;
		player.AnimationControlled( false );

		m_interactiveActionController.OnLeave( player );

		break;
	case PLAYER_EVENT_PREPHYSICSUPDATE:
		{
			const SPlayerPrePhysicsData& prePhysicsEvent = static_cast<const SStateEventPlayerMovementPrePhysics&> (event).GetPrePhysicsData();
			m_interactiveActionController.Update( player, prePhysicsEvent.m_frameTime, prePhysicsEvent.m_movement );

			if( !m_interactiveActionController.IsInInteractiveAction() )
			{
				RequestTransitionState( player, PLAYER_STATE_MOVEMENT );
			}
		}
		break;
	case PLAYER_EVENT_INTERACTIVE_ACTION:
		{
			m_flags.AddFlags( EPlayerStateFlags_InteractiveAction );

			const SStateEventInteractiveAction& action = static_cast<const SStateEventInteractiveAction&> (event);
			if( action.GetObjectEntityID() != 0 )
			{
				m_interactiveActionController.OnEnter( player, action.GetObjectEntityID(), action.GetInteractionIndex() );
			}
			else if( action.GetObjectInteractionName() != NULL )
			{
				m_interactiveActionController.OnEnterByName( player, action.GetObjectInteractionName(), action.GetActionSpeed() );
			}
			else
			{
				// no valid data! Abort!
				RequestTransitionState( player, PLAYER_STATE_MOVEMENT );
			}

			player.GetActorStats()->animationControlledID = m_interactiveActionController.GetInteractiveObjectId();
			player.AnimationControlled( true, action.GetShouldUpdateVisibility() );
		}
		break;
	case PLAYER_EVENT_DEAD:
		if( m_interactiveActionController.IsInInteractiveAction() )
		{
			m_interactiveActionController.Abort( player );
		}

		RequestTransitionState( player, PLAYER_STATE_MOVEMENT, PLAYER_EVENT_DEAD );
		break;
	}

	return State_Continue;
}

const CPlayerStateAnimationControlled::TStateIndex CPlayerStateAnimationControlled::CutScene( CPlayer& player, const SStateEvent& event )
{
	switch( event.GetEventId() )
	{
	case STATE_EVENT_ENTER:
		player.OnBeginCutScene();
		break;
	case STATE_EVENT_EXIT:
		player.OnEndCutScene();
		break;
	case PLAYER_EVENT_CUTSCENE:
		if( !static_cast<const SStateEventCutScene&> (event).IsEnabling() )
		{
			RequestTransitionState( player, PLAYER_STATE_MOVEMENT );
		}
		break;
	case PLAYER_EVENT_TRAIN_RIDE_SEQUENCE:
		{
			const bool isEnableEvent = static_cast<const SStateEventTrainRideSequence&>(event).IsEnableEvent();
			if ( isEnableEvent )
			{
				return State_CutSceneTrainRide;
			}
		}
		break;
	}
	return State_Continue;
}

const CPlayerStateAnimationControlled::TStateIndex CPlayerStateAnimationControlled::CutSceneTrainRide( CPlayer& player, const SStateEvent& event )
{
	const EPlayerStateEvent eventID = static_cast<EPlayerStateEvent>(event.GetEventId());
	switch( eventID )
	{
	case STATE_EVENT_ENTER:
		{
			//This restores the player out of the disabled state within the cut-scene and removes filters
			player.OnEndCutScene(); 
			g_pGameActions->FilterCutsceneNoPlayer()->Enable(false);
			g_pGame->GetIGameFramework()->GetIActionMapManager()->EnableActionMap( "player_cine" , false );

			m_flags.AddFlags( EPlayerStateFlags_Ground );
			m_stateTrainRide.OnEnter( player );

			m_exitFromTrainToCutScene = false;
		}
		break;

	case STATE_EVENT_EXIT:
		{
			m_stateTrainRide.OnExit( player );
			m_flags.ClearFlags( EPlayerStateFlags_Ground );

			if(m_exitFromTrainToCutScene)
			{
				player.OnBeginCutScene(); 
				g_pGameActions->FilterCutsceneNoPlayer()->Enable(true);
				g_pGame->GetIGameFramework()->GetIActionMapManager()->EnableActionMap( "player_cine" , true );
			}
		}
		break;

	case PLAYER_EVENT_PREPHYSICSUPDATE:
		{
			const SPlayerPrePhysicsData& prePhysicsEvent = static_cast<const SStateEventPlayerMovementPrePhysics&>(event).GetPrePhysicsData();
			m_stateTrainRide.OnPrePhysicsUpdate( player, prePhysicsEvent.m_movement, prePhysicsEvent.m_frameTime );
		}
		break;

	case PLAYER_EVENT_TRAIN_RIDE_SEQUENCE:
		{
			//If the train state ends before the parent 'Cut-scene' state, restore to initial parent state
			const bool isEnableEvent = static_cast<const SStateEventTrainRideSequence&>(event).IsEnableEvent();
			if ( !isEnableEvent )
			{
				m_exitFromTrainToCutScene = true;

				return State_CutScene;
			}
		}
		break;
	}

	return State_Continue;
}

const CPlayerStateAnimationControlled::TStateIndex CPlayerStateAnimationControlled::ZipLine( CPlayer& player, const SStateEvent& event )
{
	switch( event.GetEventId() )
	{

	case STATE_EVENT_RELEASE:
		{
			SAFE_RELEASE(m_pPlayerActionZipLine);
		}
		break;

	case STATE_EVENT_EXIT:
		{
			if(player.IsClient())
			{
				g_pGameActions->FilterZipLine()->Enable( false );
			}

		}
		break;

	case STATE_EVENT_SERIALIZE:
		{
			TSerialize& serializer = static_cast<const SStateEventSerialize&> (event).GetSerializer();

			serializer.BeginGroup("PlayerState_ZipLine");
			{	
				if (serializer.IsWriting())
				{
					m_zipLineSerializeData = m_pPlayerActionZipLine->GetSerializationData();
				}
					
				serializer.Value("id", m_zipLineSerializeData.zipLineId);
				serializer.Value("start", m_zipLineSerializeData.startPosition);
				serializer.Value("control", m_zipLineSerializeData.controlPosition);
				serializer.Value("end", m_zipLineSerializeData.endPosition);
				serializer.Value("startOffset", m_zipLineSerializeData.startOffset);
				serializer.Value("endOffset", m_zipLineSerializeData.endOffset);
				serializer.Value("manualExit", m_zipLineSerializeData.manualExit);
				serializer.Value("stopAtEnd", m_zipLineSerializeData.stopAtEnd);
			}
			serializer.EndGroup();
		}
		break;

	case STATE_EVENT_POST_SERIALIZE:
		{
			CRY_ASSERT( m_zipLineSerializeData.zipLineId != 0 );

			// Re-create zipline spline from serialized data
			Vec3 samplePoints[CZipLineSpline::SAMPLE_POINT_COUNT];
			samplePoints[0] = m_zipLineSerializeData.startPosition;
			samplePoints[1] = m_zipLineSerializeData.controlPosition;
			samplePoints[2] = m_zipLineSerializeData.endPosition;

			CZipLineSpline zipLineSpline;
			zipLineSpline.SetupSpline( samplePoints, m_zipLineSerializeData.startOffset, m_zipLineSerializeData.endOffset );

			EnterZipLine( player, m_zipLineSerializeData.zipLineId, zipLineSpline, m_zipLineSerializeData.manualExit, m_zipLineSerializeData.stopAtEnd );
		}
		break;

	case PLAYER_EVENT_ZIP_LINE:
		{
			const SStateEventZipLine& zipLineEvent = static_cast<const SStateEventZipLine&>(event);

			EnterZipLine( player, zipLineEvent.GetZipLineId(), zipLineEvent.GetZipLineSpline(), zipLineEvent.IsManualExitEnabled(), zipLineEvent.IsStopAtEndEnabled() );
		}
		break;

	case PLAYER_EVENT_ZIP_LINE_EXIT:
		{
			if (m_pPlayerActionZipLine)
			{
				m_pPlayerActionZipLine->RequestManualLeave();
			}
		}
		break;

	case PLAYER_EVENT_PREPHYSICSUPDATE:
		{
			CRY_ASSERT( m_pPlayerActionZipLine != NULL );

			const SPlayerPrePhysicsData& prePhysicsEvent = static_cast<const SStateEventPlayerMovementPrePhysics&> (event).GetPrePhysicsData();

			if ( m_pPlayerActionZipLine->OnZipLine() )
			{
				const bool doRequest = m_pPlayerActionZipLine->UpdateMovementRequest( prePhysicsEvent.m_frameTime, prePhysicsEvent.m_movement, player.GetMoveRequest() );
				if (doRequest)
				{
					CPlayerStateUtil::FinalizeMovementRequest( player, prePhysicsEvent.m_movement, player.GetMoveRequest() );
				}
			}
			else
			{
				RequestTransitionState( player, PLAYER_STATE_MOVEMENT );
			}
		}
		break;
	}

	return State_Continue;
}

const CPlayerStateAnimationControlled::TStateIndex CPlayerStateAnimationControlled::ButtonMashingSequence( CPlayer& player, const SStateEvent& event )
{
	switch(event.GetEventId())
	{
	case STATE_EVENT_ENTER:
		{
			g_pGame->GetIGameFramework()->GetIActionMapManager()->EnableActionMap( "boss_duell" , true );
		}
		break;

	case STATE_EVENT_EXIT:
		{
			m_buttonMashingProgressStatus.Reset(0.0f);
			m_buttonMashingData.Reset();

			player.EnableSwitchingItems( true );
			player.HolsterItem( false );

			IAnimatedCharacter* pAnimatedCharacter = player.GetAnimatedCharacter();
			if( pAnimatedCharacter )
			{				
				pAnimatedCharacter->RequestPhysicalColliderMode(eColliderMode_Undefined, eColliderModeLayer_Game, "CPlayerStateAnimationControlled::ButtonMashingSequence( exit )");
			}

			IActionFilter* pSequenceFilter = g_pGameActions->FilterButtonMashingSequence();
			if(pSequenceFilter != NULL)
			{
				pSequenceFilter->Enable( false );
			}

			player.GetActorStats()->forceSTAP = SPlayerStats::eFS_None;
			player.SetLookAtTargetId( 0 );

			g_pGame->GetIGameFramework()->GetIActionMapManager()->EnableActionMap( "boss_duell" , false );

			IPlayerInput* pPlayerInput = player.GetPlayerInput();
			if(pPlayerInput)
			{
				pPlayerInput->Reset();
			}
		}
		break;

	case PLAYER_EVENT_INPUT:
		{
			if (m_buttonMashingBeamingStatus.m_done)
			{
				const SInputEventData& inputEvent = static_cast<const SStateEventPlayerInput&> (event).GetInputEventData();
				if ((inputEvent.m_inputEvent == SInputEventData::EInputEvent_ButtonMashingSequence) && (inputEvent.m_activationMode == eAAM_OnPress))
				{
					m_buttonMashingProgressStatus.Add( GetGameConstCVar(g_SystemX_buttonMashing_attack) );
				}
			}
		}
		break;
	case PLAYER_EVENT_BUTTONMASHING_SEQUENCE:
		{
			const SStateEventButtonMashingSequence& buttonMashingEvent = static_cast<const SStateEventButtonMashingSequence&>(event);
			m_buttonMashingData.m_params = buttonMashingEvent.GetParams();
			m_buttonMashingData.m_callbacks = buttonMashingEvent.GetCallBacks();

			const QuatT playerLocation(player.GetEntity()->GetWorldTM());

			const bool systemXSequence = (buttonMashingEvent.GetEnemyType() == SStateEventButtonMashingSequence::SystemX);
			m_buttonMashingBeamingStatus.m_startBeamTimeOut  = systemXSequence ? 1.3f : 0.31f;
			m_buttonMashingBeamingStatus.m_holsterItemTimeOut = 0.3f; //Note: make sure this value is always less than 'beamTimeOut'
			m_buttonMashingBeamingStatus.m_beamTimeOut = m_buttonMashingData.m_params.beamingTime;
			m_buttonMashingBeamingStatus.m_beamingDestination = m_buttonMashingData.CalculateBeamingTarget( playerLocation );
			m_buttonMashingBeamingStatus.SetUpPathAndSpeed( playerLocation.t, m_buttonMashingBeamingStatus.m_beamingDestination.t, m_buttonMashingData.m_params.beamingTime );
			m_buttonMashingBeamingStatus.m_done = false;
			m_buttonMashingBeamingStatus.m_movePlayerDuringFight = false;

			player.EnableSwitchingItems( false );

			IAnimatedCharacter* pAnimatedCharacter = player.GetAnimatedCharacter();
			if( pAnimatedCharacter )
			{
				pAnimatedCharacter->RequestPhysicalColliderMode(eColliderMode_Disabled, eColliderModeLayer_Game, "CPlayerStateAnimationControlled::ButtonMashingSequence( enter )");
			}

			// Reset input for any left 'delta'
			IPlayerInput* pPlayerInput = player.GetPlayerInput();
			if(pPlayerInput)
			{
				pPlayerInput->Reset();
			}

			IActionFilter* pSequenceFilter = g_pGameActions->FilterButtonMashingSequence();
			if(pSequenceFilter != NULL)
			{
				pSequenceFilter->Enable( true );
			}

			player.GetActorStats()->forceSTAP = SPlayerStats::eFS_On;

			player.SetForceLookAtTargetId( m_buttonMashingData.m_params.lookAtTargetId, 0.5f );
		}
		break;

	case PLAYER_EVENT_PREPHYSICSUPDATE:
		{
			const bool followingTarget = (player.GetCurrentInteractionInfo().lookAtInfo.lookAtTargetId != 0);

			const SPlayerPrePhysicsData& prePhysicsEvent = static_cast<const SStateEventPlayerMovementPrePhysics&> (event).GetPrePhysicsData();
			const QuatT playerLocation(player.GetEntity()->GetWorldTM());

			SCharacterMoveRequest& movementRequest = player.GetMoveRequest();
			movementRequest.type = eCMT_Fly;
			movementRequest.jumping = false;
			movementRequest.allowStrafe = false;
			movementRequest.prediction.Reset();
			movementRequest.velocity.zero();

			if(followingTarget == false)
			{
				movementRequest.rotation.SetIdentity();
			}
			else
			{	
				const Quat deltaRotation(prePhysicsEvent.m_movement.deltaAngles);			
				const Quat newViewRotation = player.GetViewQuatFinal() * deltaRotation;
				player.SetViewRotation(newViewRotation);

				movementRequest.rotation = (playerLocation.q.GetInverted() * player.GetBaseQuat());
				movementRequest.rotation.Normalize();				
			}
			

			if (m_buttonMashingBeamingStatus.m_done)
			{
				m_buttonMashingProgressStatus.Tick( prePhysicsEvent.m_frameTime );

				if(m_buttonMashingData.m_callbacks.onSequenceUpdate)
				{
					m_buttonMashingData.m_callbacks.onSequenceUpdate( m_buttonMashingProgressStatus.Get() );
				}

				if(m_buttonMashingBeamingStatus.m_movePlayerDuringFight)
				{
					UpdateButtonMashingMovement( 
						player, movementRequest, playerLocation, 
						m_buttonMashingBeamingStatus.m_beamingDestination, 
						m_buttonMashingData.m_params.strugglingMovementDistance,
						m_buttonMashingData.m_params.strugglingMovementSpeed,
						m_buttonMashingProgressStatus.Get());
					CPlayerStateUtil::FinalizeMovementRequest( player, prePhysicsEvent.m_movement, movementRequest );
				}

				float frameDecay = 0.0f;
				
				const float timeOverThreshold = (m_buttonMashingProgressStatus.GetTime() - GetGameConstCVar(g_SystemX_buttonMashing_decayTimeOutToIncrease));
				if(timeOverThreshold < 0.0f)
				{
					frameDecay = -GetGameConstCVar(g_SystemX_buttonMashing_decayStart);
				}
				else
				{
					const float timeToReachMaxDecay = max(GetGameConstCVar(g_SystemX_buttonMashing_decayRampUpTime), 1.0f);
					const float decayIncreaseFactor = clamp_tpl( timeOverThreshold / timeToReachMaxDecay, 0.0f, 1.0f);
					frameDecay = -LERP( GetGameConstCVar(g_SystemX_buttonMashing_decayStart), GetGameConstCVar(g_SystemX_buttonMashing_decayMax), decayIncreaseFactor );
				}

				m_buttonMashingProgressStatus.Add( frameDecay * prePhysicsEvent.m_frameTime );
			}
			else
			{
				if (m_buttonMashingBeamingStatus.m_startBeamTimeOut > 0.0f)
				{
					const bool itemHolstered = (m_buttonMashingBeamingStatus.m_holsterItemTimeOut <= 0.0f);

					const float timeStepBeaming = min(m_buttonMashingBeamingStatus.m_startBeamTimeOut, prePhysicsEvent.m_frameTime);
					const float timeStepHolster = min(m_buttonMashingBeamingStatus.m_holsterItemTimeOut, prePhysicsEvent.m_frameTime);
					m_buttonMashingBeamingStatus.m_startBeamTimeOut -= timeStepBeaming;
					m_buttonMashingBeamingStatus.m_holsterItemTimeOut -= timeStepHolster;

					if((itemHolstered == false) && (m_buttonMashingBeamingStatus.m_holsterItemTimeOut <= 0.0f))
					{
						player.HolsterItem( true );
					}
				}
				else if (m_buttonMashingBeamingStatus.m_beamTimeOut > 0.0f)
				{
					const float timeStep = min(m_buttonMashingBeamingStatus.m_beamTimeOut, prePhysicsEvent.m_frameTime);
					
					const float lastSequenceTime = (m_buttonMashingData.m_params.beamingTime - m_buttonMashingBeamingStatus.m_beamTimeOut) / m_buttonMashingData.m_params.beamingTime;
					m_buttonMashingBeamingStatus.m_beamTimeOut -= timeStep;
					const float sequenceTime = (m_buttonMashingData.m_params.beamingTime - m_buttonMashingBeamingStatus.m_beamTimeOut) / m_buttonMashingData.m_params.beamingTime;

					UpdateButtonMashingBeamingIntoPositionMovement( player, movementRequest, playerLocation, lastSequenceTime, sequenceTime, followingTarget );
				}
				else
				{
					SnapPlayerIntoButtonMashingPositionIfNeeded(player);

					m_buttonMashingProgressStatus.Reset( GetGameConstCVar(g_SystemX_buttonMashing_initial) );
					if(m_buttonMashingData.m_callbacks.onSequenceStart)
					{
						m_buttonMashingData.m_callbacks.onSequenceStart( m_buttonMashingProgressStatus.Get() );
					}
					m_buttonMashingBeamingStatus.m_done = true;
				}

				CPlayerStateUtil::FinalizeMovementRequest( player, prePhysicsEvent.m_movement, movementRequest );
			}
		}
		break;

		case PLAYER_EVENT_DEAD:
		{
			RequestTransitionState( player, PLAYER_STATE_MOVEMENT, PLAYER_EVENT_DEAD );
		}		
		break;
	}

	return State_Continue;
}

const CPlayerStateAnimationControlled::TStateIndex CPlayerStateAnimationControlled::ButtonMashingSequenceSystemX( CPlayer& player, const SStateEvent& event )
{
	switch(event.GetEventId())
	{

	case STATE_EVENT_ENTER:
		break;

	case STATE_EVENT_EXIT:
		{
			// Call in case it did not trigger during the update
			if (m_buttonMashingData.m_callbacks.onSequenceEnd)
			{
				const bool succeeded = (m_buttonMashingProgressStatus.Get() > 0.0f);
				m_buttonMashingData.m_callbacks.onSequenceEnd( succeeded );
			}
		}
		break;

	case PLAYER_EVENT_PREPHYSICSUPDATE:
		{
			if (m_buttonMashingBeamingStatus.m_done)
			{
				m_buttonMashingBeamingStatus.m_movePlayerDuringFight = true;

				if((m_buttonMashingProgressStatus.Get() > 0.999f) || (m_buttonMashingProgressStatus.Get() < 0.001f))
				{
					if (m_buttonMashingData.m_callbacks.onSequenceEnd)
					{
						const bool succeeded = (m_buttonMashingProgressStatus.Get() > 0.5f);
						m_buttonMashingData.m_callbacks.onSequenceEnd( succeeded );
					}
				}
			}
		}
		break;

	case PLAYER_EVENT_BUTTONMASHING_SEQUENCE_END:
		{
			RequestTransitionState( player, PLAYER_STATE_MOVEMENT );
		}
		break;
	}

	return State_Continue;
}

const CPlayerStateAnimationControlled::TStateIndex CPlayerStateAnimationControlled::ButtonMashingSequenceMasterMind( CPlayer& player, const SStateEvent& event )
{
	switch(event.GetEventId())
	{

	case STATE_EVENT_EXIT:
		{
			if (m_buttonMashingData.m_callbacks.onSequenceEnd)
			{
				const bool succeeded = (m_buttonMashingProgressStatus.Get() > 0.0f);
				m_buttonMashingData.m_callbacks.onSequenceEnd( succeeded );
			}
		}
		break;

	case PLAYER_EVENT_PREPHYSICSUPDATE:
		{
			if (m_buttonMashingBeamingStatus.m_done)
			{
				m_buttonMashingBeamingStatus.m_movePlayerDuringFight = true;

				if((m_buttonMashingProgressStatus.Get() > 0.999f) || (m_buttonMashingProgressStatus.Get() < 0.001f))
				{
					if (m_buttonMashingData.m_callbacks.onSequenceEnd)
					{
						const bool succeeded = (m_buttonMashingProgressStatus.Get() > 0.5f);
						m_buttonMashingData.m_callbacks.onSequenceEnd( succeeded );
					}
				}
			}
		}
		break;

	case PLAYER_EVENT_BUTTONMASHING_SEQUENCE_END:
		{
			RequestTransitionState( player, PLAYER_STATE_MOVEMENT );
		}
		break;
	}
	return State_Continue;
}

void CPlayerStateAnimationControlled::EnterZipLine(CPlayer& player, const EntityId zipLineId, const CZipLineSpline& zipLineSpline, const bool manualExit, const bool stopAtEnd )
{
	CRY_ASSERT (m_pPlayerActionZipLine == NULL);

	m_pPlayerActionZipLine = new CPlayerZipLineAction( PlayerMannequin.fragmentIDs.zipLine, player, zipLineId, zipLineSpline, manualExit, stopAtEnd );
	m_pPlayerActionZipLine->AddRef();

	IAnimatedCharacter* pAnimatedCharacter = player.GetAnimatedCharacter();
	if (pAnimatedCharacter != NULL)
	{
		pAnimatedCharacter->GetActionController()->Queue(*m_pPlayerActionZipLine);
	}

	// Notify object of being used
	IEntity* pZipLineEntity = gEnv->pEntitySystem->GetEntity( zipLineId );

	if (pZipLineEntity != NULL)
	{
		EntityScripts::CallScriptFunction( pZipLineEntity, pZipLineEntity->GetScriptTable(), "OnUsed" );
	}

	if (player.IsClient())
	{
		g_pGameActions->FilterZipLine()->Enable( true );
	}
}

void CPlayerStateAnimationControlled::UpdateButtonMashingBeamingIntoPositionMovement( CPlayer& player, SCharacterMoveRequest& movementRequest, const QuatT& currentLocation, const float lastSequenceTime, const float sequenceTime, const bool followingTarget )
{
	const QuatT playerLocation(player.GetEntity()->GetWorldTM());
	const QuatT currentBeamingTarget = m_buttonMashingData.CalculateBeamingTarget( playerLocation );
	m_buttonMashingBeamingStatus.m_beamingDestination.t = currentBeamingTarget.t;

	ISplineInterpolator::ValueType firstKey;
	m_buttonMashingBeamingStatus.m_path.GetKeyValue(0, firstKey);
	const Vec3 firstKeyPos(firstKey[0], firstKey[1], firstKey[2]);
	if (Distance::Point_PointSq(m_buttonMashingBeamingStatus.m_beamingDestination.t, firstKeyPos) > 0.1f)
	{
		m_buttonMashingBeamingStatus.SetUpPathAndSpeed(firstKeyPos, m_buttonMashingBeamingStatus.m_beamingDestination.t, m_buttonMashingData.m_params.beamingTime);
	}

	const float correctionFactor  = sequenceTime * sequenceTime;

	if(followingTarget == false)
	{
		Quat currentTargetRot = Quat::CreateSlerp(currentLocation.q, m_buttonMashingBeamingStatus.m_beamingDestination.q, correctionFactor); 
		currentTargetRot.Normalize();
		movementRequest.rotation = (currentLocation.q.GetInverted() * currentTargetRot);
		movementRequest.rotation.Normalize();
	}
	
	ISplineInterpolator::ValueType lastValues;
	m_buttonMashingBeamingStatus.m_path.Interpolate( lastSequenceTime, lastValues );
	ISplineInterpolator::ValueType currentValues;
	m_buttonMashingBeamingStatus.m_path.Interpolate( sequenceTime, currentValues );

	const Vec3 lastTargetLocation( lastValues[0], lastValues[1], lastValues[2] );
	const Vec3 nextTargetLocation( currentValues[0], currentValues[1], currentValues[2] );

	const Vec3 playerWorldPos = player.GetEntity()->GetWorldPos();
	const float elapsedTime = gEnv->pTimer->GetFrameTime();
	IF_LIKELY (elapsedTime > 0.0f)
	{
		movementRequest.velocity = (nextTargetLocation - playerWorldPos) * (1.0f / elapsedTime);
	}
	else
	{
		movementRequest.velocity.zero();
	}
}

void CPlayerStateAnimationControlled::UpdateButtonMashingMovement(
	CPlayer& player, SCharacterMoveRequest& movementRequest, 
	const QuatT& currentLocation, const QuatT& initialStartLocation, 
	const float strugglingMovementDistance, const float strugglingMovementSpeed,
	const float progressStatus)
{
	const float initialProgress = GetGameConstCVar(g_SystemX_buttonMashing_initial); // NOTE: it's okay to share this with the Mastermind, 
	                                                                                 // it will make the button mashing sequences feel the same.
	const Vec3 movementLineDirection = initialStartLocation.q.GetColumn1();

	const Vec3 targetEndPosition = initialStartLocation.t - (movementLineDirection * (1.0f - initialProgress) * strugglingMovementDistance);
	const Vec3 targetPositionNow = (targetEndPosition + (movementLineDirection * strugglingMovementDistance * (1.0f - progressStatus)));

	movementRequest.velocity = (targetPositionNow - currentLocation.t) * strugglingMovementSpeed;
}


void CPlayerStateAnimationControlled::SnapPlayerIntoButtonMashingPositionIfNeeded(CPlayer& player)
{
	const float snapThresholdDistance = 0.4f;
	const float snapThresholdDistanceSq = snapThresholdDistance * snapThresholdDistance;

	ISplineInterpolator::ValueType splineValues;
	m_buttonMashingBeamingStatus.m_path.Interpolate(1.0f, splineValues);
	const Vec3 targetLocation(splineValues[0], splineValues[1], splineValues[2]);
	const float actualDistanceSq = Distance::Point_PointSq(player.GetEntity()->GetWorldPos(), targetLocation);
	if (actualDistanceSq <= snapThresholdDistanceSq)
	{
		return;
	}

	IEntity* entity = player.GetEntity();
	assert(entity != NULL);
	Matrix34 worldTransform = entity->GetWorldTM();
	worldTransform.SetTranslation(targetLocation);
	entity->SetWorldTM(worldTransform);

	CryLog("CPlayerStateAnimationControlled::SnapPlayerIntoButtonMashingPositionIfNeeded(): Player snapped into button mash position!");
}
