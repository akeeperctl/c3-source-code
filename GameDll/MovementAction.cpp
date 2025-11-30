#include "StdAfx.h"

#include "Player.h"

#include "MovementAction.h"
//#include "Utility/CryWatch.h"

#include "GameConstantCVars.h"

//--- TODO! Move these somewhere more sensible!

class CProceduralClipSwapHand : public TProceduralClip<SNoProceduralParams>
{
public:
	virtual void OnEnter(float blendTime, float duration, const SNoProceduralParams &params)
	{
		IAttachment *oldAttachment = m_charInstance->GetIAttachmentManager()->GetInterfaceByName("weapon");
		IAttachment *newAttachment = m_charInstance->GetIAttachmentManager()->GetInterfaceByName("left_weapon");

		if (oldAttachment && newAttachment)
		{
			IAttachmentObject *attachObject = oldAttachment->GetIAttachmentObject();
			if (attachObject)
			{
				ICharacterInstance *charInst = attachObject->GetICharacterInstance();
				if (charInst)
				{
					oldAttachment->ClearBinding();

					CSKELAttachment *pChrAttachment = new CSKELAttachment();
					pChrAttachment->m_pCharInstance = charInst;
					newAttachment->AddBinding(pChrAttachment);
				}
			}
		}
	}

	virtual void OnExit(float blendTime)
	{
		IAttachment *oldAttachment = m_charInstance->GetIAttachmentManager()->GetInterfaceByName("left_weapon");
		IAttachment *newAttachment = m_charInstance->GetIAttachmentManager()->GetInterfaceByName("weapon");

		if (oldAttachment && newAttachment)
		{
			IAttachmentObject *attachObject = oldAttachment->GetIAttachmentObject();
			if (attachObject)
			{
				oldAttachment->ClearBinding();

				ICharacterInstance *charInst = m_scope->GetActionController().GetScope(PlayerMannequin.scopeIDs.Weapon)->GetCharInst();
				if (charInst)
				{
					CSKELAttachment *pChrAttachment = new CSKELAttachment();
					pChrAttachment->m_pCharInstance = charInst;
					newAttachment->AddBinding(pChrAttachment);
				}
			}
		}
	}

	virtual void Update(float timePassed)
	{
	}
};

REGISTER_PROCEDURAL_CLIP(CProceduralClipSwapHand, "SwapHand");



CPlayerBackgroundAction::CPlayerBackgroundAction(int priority, FragmentID fragID)
	:
	TPlayerAction(priority, fragID, TAG_STATE_EMPTY, IAction::NoAutoBlendOut|IAction::Interruptable)
{
}

IAction::EStatus CPlayerBackgroundAction::Update(float timePassed)
{
	if (GetRootScope().IsDifferent(m_fragmentID, m_fragTags))
	{
		SetFragment(m_fragmentID, m_fragTags);
	}

	return TPlayerAction::Update(timePassed);
}

CPlayerMovementAction::CPlayerMovementAction(int priority)
	:
	TPlayerAction(priority, FRAGMENT_ID_INVALID, TAG_STATE_EMPTY, IAction::NoAutoBlendOut|IAction::Interruptable),
	m_lastAimDir(ZERO),
	m_moveState(Stand),
	m_installedMoveState(Total),
	m_lastTurnDirection(0.0f),
	m_lastTravelAngle(0.0f),
	m_lastMoveSpeed(0.0f),
	m_FPTurnSpeed(0.0f),
	m_travelAngleSmoothRateQTX(0.0f),
	m_moveSpeedSmoothRateQTX(0.0f),
	m_FPTurnSpeedSmoothRateQTX(0.0f),
	m_spinning(false),
	m_smoothMovement(false)
{
}

void CPlayerMovementAction::OnInitialise()
{
	m_AAID[Stand] = PlayerMannequin.fragmentIDs.MotionIdle;
	m_AAID[Turn]	= PlayerMannequin.fragmentIDs.MotionTurn;
	m_AAID[Move]	= PlayerMannequin.fragmentIDs.MotionMovement;
	m_AAID[InAir]	= PlayerMannequin.fragmentIDs.MotionInAir;

	m_moveState		= Stand;
	SetFragment(m_AAID[m_moveState], m_fragTags);
}

void CPlayerMovementAction::Enter()
{
	TPlayerAction::Enter();

	//--- Reset movement params
	m_lastAimDir.zero();
	m_lastTurnDirection				 = 0.0f;
	m_lastTravelAngle					 = 0.0f;
	m_lastMoveSpeed						 = 0.0f;
	m_moveSpeedSmoothRateQTX   = 0.0f;
	m_travelAngleSmoothRateQTX = 0.0f;
	m_smoothMovement					 = false;
	m_spinning								 = false;
	m_installedMoveState			 = Total;

	SetState(m_moveState);
}

void CPlayerMovementAction::Exit() 
{
	const EntityId rootEntityId = GetRootScope().GetEntityId();
	CPlayer &player = *static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(rootEntityId));
	IAnimatedCharacter *animatedCharacter = player.GetAnimatedCharacter();
	if (animatedCharacter)
	{
		animatedCharacter->SetMovementControlMethods(eMCM_Entity, eMCM_Entity);
	}
	player.SetCanTurnBody(true);

	TPlayerAction::Exit();
}

const float MAX_AIM_ANGLE	  = gf_PI*0.9f;

const bool SPIN_WITH_ENTITY					= false;
const float TRAVEL_ANGLE_BLEND_RATE	= 0.1f;
const float MOVE_SPEED_BLEND_RATE		= 0.04f;
const float SPIN_FACTOR							= 0.1f;

const float TURNBIAS_MIN_SPEED = 1.0f;
const float TURNBIAS_MAX_SPEED = 2.5f;
const float TURNBIAS_MIN_ANGLE = gf_PI/4.0f;
const float TURNBIAS_MAX_ANGLE = gf_PI;

void CPlayerMovementAction::SetState(EMoveState newMoveState)
{
	m_moveState		= newMoveState;
}

IAction::EStatus CPlayerMovementAction::UpdatePending(float timePassed)
{
	TPlayerAction::UpdatePending(timePassed);

	m_moveState  = CalculateState();
	SetFragment(m_AAID[m_moveState]);

	return m_eStatus;
}

void CPlayerMovementAction::OnFragmentStarted()
{
	if (m_installedMoveState != m_moveState)
	{
		EntityId rootEntityId = GetRootScope().GetActionController().GetEntityId();
		CPlayer &player = *static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(rootEntityId));
		IAnimatedCharacter *animatedCharacter = player.GetAnimatedCharacter();
		m_installedMoveState = m_moveState;

		if (player.IsThirdPerson())
		{
			switch (m_installedMoveState)
			{
			case Turn:
				player.SetAimLimit(m_lastTurnDirection * MAX_AIM_ANGLE);
				player.SetCanTurnBody(false);
				if (m_spinning && SPIN_WITH_ENTITY)
				{
					animatedCharacter->SetMovementControlMethods(eMCM_Entity, eMCM_Entity);
				}
				else
				{
					animatedCharacter->SetMovementControlMethods(eMCM_AnimationHCollision, eMCM_Entity);
				}
				SetSpeedBias(TURNBIAS_MIN_SPEED);
				break;
			case Stand:
				m_spinning		= false;
				player.SetCanTurnBody(false);
				player.ClearAimLimit();
				animatedCharacter->SetMovementControlMethods(eMCM_AnimationHCollision, eMCM_Entity);
				SetSpeedBias(1.0f);
				break;
			case Move:
			case InAir:
				m_spinning		= false;
				player.SetCanTurnBody(true);
				player.ClearAimLimit();
				animatedCharacter->SetMovementControlMethods(eMCM_Entity, eMCM_Entity);
				SetSpeedBias(1.0f);
				break;
			}
		}
	}
}

ILINE void SmoothAngleCD(
	float &val,                 ///< in/out: value to be smoothed
	float &valRate,             ///< in/out: rate of change of the value
	const float timeDelta,			///< in: time interval
	const float &to,            ///< in: the target value
	const float smoothTime)			///< in: timescale for smoothing
{
	float change = AngleWrap_PI(val - to);

	if (smoothTime > 0.0f)
	{
		const float omega = 2.0f / smoothTime;
		const float x = omega * timeDelta;
		const float exp = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);

		const float temp = ((valRate + change * omega) * timeDelta);
		valRate = ((valRate - temp * omega) * exp);
		val = (to + (change + temp) * exp);

		val = AngleWrap_PI(val);
	}
	else if (timeDelta > 0.0f)
	{
		valRate = (change / timeDelta);
		val = to;
	}
	else
	{
		val = to;
		valRate -= valRate; // zero it...
	}
}

IAction::EStatus CPlayerMovementAction::Update(float timePassed)
{
	const EntityId rootEntityId = GetRootScope().GetEntityId();
	CPlayer &player = *static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(rootEntityId));

	if (!player.IsThirdPerson())
	{
		const float fpStrafeFactor = -0.3f;
		float horizontalSpeed	= player.m_weaponParams.inputRot.z * fpStrafeFactor; 
		SmoothCD(m_FPTurnSpeed,		m_FPTurnSpeedSmoothRateQTX,		timePassed, horizontalSpeed,	 MOVE_SPEED_BLEND_RATE);
	}

	float turnAngle, travelAngle, moveSpeed;
	EStatus ret = TPlayerAction::Update(timePassed);
	EMoveState newMoveState = CalculateState(&turnAngle, &travelAngle, &moveSpeed);

	bool changedState = (newMoveState != m_moveState);
	if (changedState)
	{
		SetState(newMoveState);
	}

	if ((newMoveState == Turn) && (m_installedMoveState == Turn))
	{
		//--- If the turn anim is already half-way through then allow a retrigger
		changedState = changedState || (GetRootScope().GetFragmentTime() > (GetRootScope().GetFragmentDuration() * 0.5f));
	}

	assert(newMoveState < Total);
	if (changedState || IsDifferent(m_AAID[newMoveState], m_fragTags))
	{
		m_moveState = newMoveState;
		SetFragment(m_AAID[m_moveState], m_fragTags, OPTION_IDX_RANDOM, 0, false);
	}

	//--- Hold last movement params to ensure that movement VEGs blend out without resetting direction
	if (newMoveState == Move)
	{
		if (m_smoothMovement)
		{
			SmoothAngleCD(m_lastTravelAngle, m_travelAngleSmoothRateQTX, timePassed, travelAngle, TRAVEL_ANGLE_BLEND_RATE);
			SmoothCD(m_lastMoveSpeed,		m_moveSpeedSmoothRateQTX,		timePassed, moveSpeed,	 MOVE_SPEED_BLEND_RATE);
		}
		else
		{
			m_lastTravelAngle						= travelAngle;
			m_lastMoveSpeed							= moveSpeed;
			m_travelAngleSmoothRateQTX	= 0.0f;
			m_moveSpeedSmoothRateQTX		= 0.0f;
		}

		m_smoothMovement  = true;
	}
	else
	{
		m_smoothMovement  = false;
	}

	//--- Send our motion params off for VEG processing
	CMovementRequest moveReq;
	SPredictedCharacterStates prediction;

	prediction.SetParam(eMotionParamID_TurnAngle, turnAngle);
	prediction.SetParam(eMotionParamID_TravelAngle, m_lastTravelAngle);
	prediction.SetParam(eMotionParamID_TravelSpeed, m_lastMoveSpeed);
	moveReq.SetPrediction(prediction);
	if (m_spinning)
	{
		QuatT adjustment;
		adjustment.t.zero();
		adjustment.q.SetRotationZ(turnAngle * SPIN_FACTOR);
		player.GetAnimatedCharacter()->ForceMovement(adjustment);
	}

	player.GetMovementController()->RequestMovement(moveReq);

	return ret;
}

CPlayerMovementAction::EMoveState CPlayerMovementAction::CalculateState(float *pTurnAngle, float *pTravelAngle, float *pMoveSpeed)
{
	const EntityId rootEntityId = GetRootScope().GetEntityId();
	const CPlayer &player = *static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(rootEntityId));

	EMoveState ret				= Stand;
	float retTurnAngle		= 0.0f;
	float retTravelAngle	= 0.0f;
	float retMoveSpeed		= 0.0f;

	const bool notInAir = player.IsOnGround() || player.IsSwimming() || player.IsOnLedge() || player.IsSliding();
	if (notInAir)
	{
		if (player.IsMoving())
		{
			m_lastTurnDirection = 0.0f;

			Vec3 moveDir = player.GetLastRequestedVelocity();

			if (moveDir.GetLengthSquared2D() > FLT_EPSILON)
			{
				moveDir.z = 0.0f;
				float moveSpeed = moveDir.GetLength2D();
				moveDir = moveDir /= moveSpeed;

				const Quat &animLoc			= player.GetAnimatedCharacter()->GetAnimLocation().q;
				const float signedAngle	= Ang3::CreateRadZ(animLoc.GetColumn1(), moveDir);
				retTravelAngle = signedAngle;
				retMoveSpeed = moveSpeed;

				ret = Move;
			}

			m_lastAimDir.zero();
		}
		else
		{
			if (!player.IsThirdPerson())
			{
				const float MIN_STRAFE_SPEED = 0.15f;
				const float MIN_STRAFE_SPEED_MOVING = 0.05f;
				const float strafeSpeed = (m_moveState == Move) ? MIN_STRAFE_SPEED_MOVING : MIN_STRAFE_SPEED;
				const float absHorizontalSpeed = fabs_tpl(m_FPTurnSpeed);

				if (absHorizontalSpeed > strafeSpeed)
				{
					const float halfPI = gf_PI * 0.5f;
					retTravelAngle = (float)__fsel(m_FPTurnSpeed, halfPI, -halfPI);
					retMoveSpeed = absHorizontalSpeed;
					ret = Move;
				}
			}
			else
			{
				const Quat &animLoc  = player.GetAnimatedCharacter()->GetAnimLocation().q;
				const Quat &viewQuat = player.GetViewQuat();
				const Vec3 viewDir = viewQuat.GetColumn1();

				const float TARGET_MOVING_DP			= 0.9f;
				float lastDP = m_lastAimDir.dot(viewDir);
				bool targetMoving = (lastDP < TARGET_MOVING_DP);
				m_lastAimDir = viewDir;

				const float signedAngle		= Ang3::CreateRadZ(animLoc.GetColumn1(), viewDir);
				const float unsignedAngle = fabsf(signedAngle);
				const float TRIGGER_TURN_ANGLE		= DEG2RAD(35.0f);
				const float MIN_TURN_ANGLE				= DEG2RAD(65.0f);
				const float MAX_TURN_ANGLE				= DEG2RAD(130.0f);
				const float MIN_SPIN_ANGLE				= DEG2RAD(20.0f);

				if (unsignedAngle > 0.0f)
				{
					const bool doTurn = (unsignedAngle > TRIGGER_TURN_ANGLE);

					float unsignedAngleAdjusted = clamp_tpl(unsignedAngle, MIN_TURN_ANGLE, MAX_TURN_ANGLE);
					float signedAngleAdjusted		= (signedAngle * unsignedAngleAdjusted) / unsignedAngle;

					float turnDir = fsgnnz(signedAngle);

					if (m_spinning)
					{
						m_spinning = (unsignedAngle > MIN_SPIN_ANGLE) || targetMoving;
					}
					else
					{
						m_spinning = (m_installedMoveState == Turn) && (turnDir != m_lastTurnDirection) && doTurn && (m_lastTurnDirection != 0.0f);
					}

					if (m_spinning)
					{
						retTurnAngle = (float)__fsel(unsignedAngle - MIN_SPIN_ANGLE, unsignedAngle*m_lastTurnDirection, 0.0f);
					}
					else
					{
						m_lastTurnDirection = turnDir;
						retTurnAngle = signedAngleAdjusted;
					}

					if (doTurn)
					{
						ret = Turn;

						if (m_installedMoveState == Turn)
						{
							float turnDeltaT = (unsignedAngle - TURNBIAS_MIN_ANGLE) / (TURNBIAS_MAX_ANGLE - TURNBIAS_MIN_ANGLE);
							turnDeltaT = clamp_tpl(turnDeltaT, 0.0f, 1.0f);
							float playSpeedBias = TURNBIAS_MIN_SPEED + (turnDeltaT * (TURNBIAS_MAX_SPEED - TURNBIAS_MIN_SPEED));
							SetSpeedBias(playSpeedBias);
						}
					}
				}

				//				const float aimAngle = Ang3::CreateRadZ(Vec3Constants<float>::fVec3_OneY, viewDir);
				//				CryWatch("Turn Angle %.4f %.4f %.1f %s", aimAngle, signedAngle, m_lastTurnDirection, m_spinning ? "SPINNING" : "");
			}
		}
	}
	else
	{
		m_lastTurnDirection = 0.0f;

		ret = InAir;
	}

	if (pTurnAngle)
	{
		*pTurnAngle = retTurnAngle;
	}
	if (pTravelAngle)
	{
		*pTravelAngle = retTravelAngle;
	}
	if (pMoveSpeed)
	{
		*pMoveSpeed = retMoveSpeed;
	}

	return ret;
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

CPlayerZipLineAction::CPlayerZipLineAction( FragmentID fragID, CPlayer& player, const EntityId zipLineId, const CZipLineSpline& zipLineSpline, const bool manualExit, const bool stopAtEnd ) 
	:	TPlayerAction( PP_PlayerActionUrgent, fragID, TAG_STATE_EMPTY, IAction::NoAutoBlendOut )
	, m_player( player )
	, m_zipLineId( zipLineId )
	, m_zipLineSpline( zipLineSpline )
	, m_currentSpeed( 0.0f )
	, m_distanceTravelled ( 0.0f )
	, m_maxDistanceToTravel ( 0.0f )
	, m_lastUpdatePosition ( ZERO )
	, m_zipLineDirection ( FORWARD_DIRECTION )
	, m_subState( eSubState_Enter )
	, m_manualExitEnabled( manualExit )
	, m_stopAtEndEnabled( stopAtEnd )
	, m_autoDecelerate( false )
	, m_colliderEnabled( false )
{

	memset(&m_subStateTags[0], TAG_ID_INVALID, sizeof(TagID) * eTag_Count);

	m_failureTimeout =  1.0f ;

	m_screenEffects.Initialise();

	SetUpTargetEnterPosition();
}


void CPlayerZipLineAction::OnInitialise()
{
	const CTagDefinition *pFragTagDef = m_context->controllerDef.GetFragmentTagDef(m_fragmentID);
	if (pFragTagDef != NULL)
	{
		m_subStateTags[eTag_Enter] = pFragTagDef->Find("enter");
		m_subStateTags[eTag_Loop]  = pFragTagDef->Find("loop");
		m_subStateTags[eTag_Exit]  = pFragTagDef->Find("exit");
		m_subStateTags[eTag_ExitEnd] = pFragTagDef->Find("exitEnd");

		pFragTagDef->Set(m_fragTags, m_subStateTags[eTag_Enter], true);
	}
}


void CPlayerZipLineAction::LeaveZipLine( bool reachedEnd )
{
	CRY_ASSERT( m_subState == eSubState_Loop );

	if (reachedEnd)
	{
		RefreshFragmentWithTag( m_subStateTags[eTag_ExitEnd] );
		m_subState = eSubState_AutoExit;
	}
	else
	{
		RefreshFragmentWithTag( m_subStateTags[eTag_Exit] );
		SetPhysicsControlled( true );

		m_subState = eSubState_ManualExit;
	}

}

bool CPlayerZipLineAction::UpdateMovementRequest( float frameTime, const SActorFrameMovementParams& frameMovementParams, SCharacterMoveRequest& movementRequest )
{
	const bool onZipLine = (m_subState == eSubState_Loop) || ((m_subState == eSubState_AutoExit) && (m_colliderEnabled == false));
	const bool fallingFromZipLine = (m_subState == eSubState_ManualExit)|| ((m_subState == eSubState_AutoExit) && (m_colliderEnabled == true));

	if (onZipLine)
	{
		return UpdateMovementRequest_OnZipLine( frameTime, frameMovementParams, movementRequest );
	}
	else if (fallingFromZipLine)
	{
		return UpdateMovementRequest_FallingFromZipLine( frameTime, frameMovementParams, movementRequest );
	}
	else if (GetStatus() == IAction::Pending)
	{
		m_failureTimeout -= frameTime;

		if (m_failureTimeout < 0.0f)
		{
			Abort( "PlayerZipLineAction: Zipline action not installed!" );
		}
	}

	return false;
}

bool CPlayerZipLineAction::UpdateMovementRequest_OnZipLine( float frameTime, const SActorFrameMovementParams& frameMovementParams, SCharacterMoveRequest& movementRequest )
{
	IEntity* pZipLineEntity = gEnv->pEntitySystem->GetEntity( m_zipLineId );

	if (pZipLineEntity != NULL)
	{
		const Matrix34& zipLineTM = pZipLineEntity->GetWorldTM();

		movementRequest.type = eCMT_Fly;
		movementRequest.jumping = false;
		movementRequest.allowStrafe = false;
		movementRequest.prediction.Reset();
		movementRequest.velocity = ZERO;

		const float verticalDistanceToZipLine = GetGameConstCVar(pl_stateZipLine_verticalOffset);
		const float inputScaleReference = (float)__fsel(-frameMovementParams.desiredVelocity.y, GetGameConstCVar(pl_stateZipLine_inputScaleBackward), GetGameConstCVar(pl_stateZipLine_inputScaleForward) );
		const float topSpeed = (m_autoDecelerate == false) ? GetGameConstCVar(pl_stateZipLine_speed) : GetGameConstCVar(pl_stateZipLine_speed) * 0.5f;
		const float targetMovementSpeed = LERP(topSpeed, inputScaleReference * topSpeed, (float)fabs_tpl(frameMovementParams.desiredVelocity.y));
		const float acceleration = GetGameConstCVar(pl_stateZipLine_acceleration);

		const float newSpeed = (float)__fsel((m_currentSpeed - targetMovementSpeed),
			max(m_currentSpeed - (acceleration * frameTime), targetMovementSpeed),
			min(m_currentSpeed + (acceleration * frameTime), targetMovementSpeed));

		// Update direction/velocity
		const float stimatedTravelledDistance = m_distanceTravelled + (newSpeed * frameTime);

		const Vec3 currentZipLinePosition = zipLineTM.TransformPoint( m_zipLineSpline.GetUsablePositionAtLenght( m_distanceTravelled ) );
		const Vec3 stimatedZipLinePosition = zipLineTM.TransformPoint( m_zipLineSpline.GetUsablePositionAtLenght( min(stimatedTravelledDistance, m_maxDistanceToTravel) ) );

		movementRequest.velocity = (stimatedZipLinePosition - currentZipLinePosition).GetNormalized() * newSpeed;

		m_currentSpeed = newSpeed;

		// Update travelled distance
		const Vec3 currentWorldPosition = m_player.GetEntity()->GetWorldPos();
		const float frameTravelledDistance = (currentWorldPosition - m_lastUpdatePosition).len();
		m_distanceTravelled += frameTravelledDistance;
		m_lastUpdatePosition = currentWorldPosition;

		// Apply vertical correction if needed
		const float verticalError = min((currentZipLinePosition.z - currentWorldPosition.z) - verticalDistanceToZipLine, 0.0f);

		movementRequest.velocity += Vec3Constants<float>::fVec3_OneZ * verticalError;

		if (m_stopAtEndEnabled)
		{
			if (m_subState == eSubState_Loop)
			{
				const bool triggerExit = ((m_maxDistanceToTravel - GetGameConstCVar(pl_stateZipLine_triggerStopOffset)) < m_distanceTravelled);

				if (triggerExit)
				{
					LeaveZipLine( true );
				}
			}
			else if (m_subState == eSubState_AutoExit)
			{
				//Stop movement at the end of the zip line (eventually the event to 'fall' will come)
				if(m_maxDistanceToTravel <= m_distanceTravelled)
				{
					movementRequest.velocity = ZERO; 
					m_currentSpeed = 0.0f;
				}
			}
		}
		else
		{
			const bool triggerExit = (m_maxDistanceToTravel < m_distanceTravelled);

			if (triggerExit)
			{
				LeaveZipLine( false );
			}
		}
	}
	else
	{
		Abort( "PlayerZipLineAction: Leaving zipline, because entity does not exist!" );
	}

	return true;
}

bool CPlayerZipLineAction::UpdateMovementRequest_FallingFromZipLine( float frameTime, const SActorFrameMovementParams& frameMovementParams, SCharacterMoveRequest& movementRequest )
{
	movementRequest.type = eCMT_Normal;
	movementRequest.jumping = false;
	movementRequest.allowStrafe = false;
	movementRequest.prediction.Reset();

	const float newSpeed = max(m_currentSpeed - (GetGameConstCVar(pl_stateZipLine_acceleration) * frameTime), 0.0f );

	movementRequest.velocity = m_player.GetEntity()->GetWorldTM().GetColumn1() * newSpeed;
	m_currentSpeed = newSpeed;

	return true;
}

void CPlayerZipLineAction::RequestManualLeave()
{
	if ((m_subState == eSubState_Loop) && (m_manualExitEnabled))
	{
		LeaveZipLine( false );
	}
}

void CPlayerZipLineAction::OnSequenceFinished(int layer, uint32 scopeID)
{
	if (GetRootScope().GetID() == scopeID)
	{
		if (m_subState == eSubState_Enter)
		{
			RefreshFragmentWithTag( m_subStateTags[eSubState_Loop] );

			SetPhysicsControlled( false );

			m_player.SetCanTurnBody(false);

			m_subState = eSubState_Loop;

			m_lastUpdatePosition = m_player.GetEntity()->GetWorldPos();
		}
		else if ((m_subState == eSubState_AutoExit) || (m_subState == eSubState_ManualExit))
		{
			m_eStatus = IAction::Finished;
		}
	}
}

void CPlayerZipLineAction::Enter()
{
	TPlayerAction::Enter();

	SetAnimationControlled();

	if (GetGameConstCVar(pl_stateZipLine_holsterWeapon))
	{
		m_player.ResetFPView();
		m_player.HolsterItem( true, false );
	}

	PlayerCameraAnimationSettings cameraAnimationSettings;
	cameraAnimationSettings.positionFactor = 1.0f;
	cameraAnimationSettings.rotationFactor = GetGameConstCVar(pl_stateZipLine_animCameraFactor);
	cameraAnimationSettings.stableBlendOff = true;
	m_player.PartialAnimationControlled( true, cameraAnimationSettings  );

	m_player.GetActorParams().viewLimits.SetViewLimit( m_zipLineDirection, 
		DEG2RAD(GetGameConstCVar(pl_stateZipLine_viewRangeHorizontal)), 0.0f, 
		DEG2RAD(GetGameConstCVar(pl_stateZipLine_viewRangeUp)), DEG2RAD(GetGameConstCVar(pl_stateZipLine_viewRangeDown)), 
		SViewLimitParams::eVLS_ZipLine );

	m_screenEffects.SetFocusDistance( m_maxDistanceToTravel, m_maxDistanceToTravel );
	m_screenEffects.SetActive(true);
}

void CPlayerZipLineAction::Exit()
{
	CRY_ASSERT((m_subState == eSubState_AutoExit) || (m_subState == eSubState_ManualExit));

	TPlayerAction::Exit();

	SetPhysicsControlled( true );

	if(GetGameConstCVar(pl_stateZipLine_holsterWeapon))
	{
		m_player.HolsterItem( false, true );
	}

	m_player.GetActorParams().viewLimits.ClearViewLimit( SViewLimitParams::eVLS_ZipLine );
	
	m_player.SetViewRotation( Quat::CreateRotationVDir( gEnv->pSystem->GetViewCamera().GetViewdir() ) );


	m_player.PartialAnimationControlled( false, PlayerCameraAnimationSettings());

	m_subState = eSubState_Done;

	m_screenEffects.SetActive(false);
}

IAction::EStatus CPlayerZipLineAction::Update( float timePassed )
{
	m_screenEffects.SetFocusDistance( m_maxDistanceToTravel, m_maxDistanceToTravel - m_distanceTravelled );

	return TPlayerAction::Update(timePassed);
}

void CPlayerZipLineAction::OnAnimationEvent( ICharacterInstance *pCharacter, const AnimEventInstance &event )
{
	if (event.m_EventNameLowercaseCRC32 == m_player.GetAnimationEventsTable().m_zipLineStartStop)
	{
		m_autoDecelerate = true;
	}
	else if (event.m_EventNameLowercaseCRC32 == m_player.GetAnimationEventsTable().m_zipLineFall)
	{
		SetPhysicsControlled( true );
	}	
}

void CPlayerZipLineAction::SetAnimationControlled()
{
	IAnimatedCharacter* pAnimatedCharacter = m_player.GetAnimatedCharacter();

	if( pAnimatedCharacter )
	{
		pAnimatedCharacter->SetMovementControlMethods(eMCM_Animation, eMCM_Animation);
		pAnimatedCharacter->RequestPhysicalColliderMode(eColliderMode_Disabled, eColliderModeLayer_Game, "CPlayerZipLineAction::SetAnimationControlled()");

		m_colliderEnabled = false;
	}
}

void CPlayerZipLineAction::SetPhysicsControlled( bool enableCollider )
{
	IAnimatedCharacter* pAnimatedCharacter = m_player.GetAnimatedCharacter();

	if( pAnimatedCharacter )
	{
		pAnimatedCharacter->SetMovementControlMethods(eMCM_Entity, eMCM_Entity);

		if (enableCollider)
		{
			pAnimatedCharacter->ForceRefreshPhysicalColliderMode();
			pAnimatedCharacter->RequestPhysicalColliderMode(eColliderMode_Undefined, eColliderModeLayer_Game, "CPlayerZipLineAction::SetPhysicsControlled()");

			m_colliderEnabled = true;
		}
	}
}

void CPlayerZipLineAction::SetUpTargetEnterPosition()
{
	Matrix34 playerTM = m_player.GetEntity()->GetWorldTM();
	
	Vec3 eyePosition = playerTM.GetTranslation() + Vec3(0.0f, 0.2f, 1.75f);

	if (IMovementController* pMovementController = m_player.GetMovementController())
	{
		SMovementState movementState;
		pMovementController->GetMovementState( movementState );

		eyePosition = movementState.eyePosition;
	}

	IEntity* pZipLineEntity = gEnv->pEntitySystem->GetEntity( m_zipLineId );
	if (pZipLineEntity != NULL)
	{
		const Matrix34& zipLineWorldTM = pZipLineEntity->GetWorldTM();
		const Vec3 zipLineStart = zipLineWorldTM.TransformPoint( m_zipLineSpline.GetUsableSplineStart() );
		const Vec3 zipLineEnd = zipLineWorldTM.TransformPoint( m_zipLineSpline.GetUsableSplineEnd() );

		const Vec3 zipLine = zipLineEnd - zipLineStart;
		const Vec3 startToPoint = eyePosition - zipLineStart;
		const float zipLineLenSqr = zipLine.len2();
		const float zipLineLenght = sqrt_fast_tpl(zipLineLenSqr);
		const float t = clamp_tpl(startToPoint.Dot(zipLine) * (float)__fres( zipLineLenSqr ), 0.0f, 1.0f );

		const float travelledDistance = zipLineLenght * t;
		const Vec3 zipLineDirection = zipLine.GetNormalized();
		
		m_distanceTravelled = travelledDistance;
		m_maxDistanceToTravel = zipLineLenght;
		m_zipLineDirection = zipLineDirection;
		
		const Vec3 closestPointInZipLine = zipLineWorldTM.TransformPoint( m_zipLineSpline.GetUsablePositionAtLenght(travelledDistance) ) + Vec3(0.0f, 0.0f, -GetGameConstCVar(pl_stateZipLine_verticalOffset));
		const QuatT location( Quat::CreateRotationVDir( Vec3(zipLineDirection.x, zipLineDirection.y, 0.0f).GetNormalized() ), closestPointInZipLine );

		SetParam( "TargetPos", location );
	}

}

void CPlayerZipLineAction::RefreshFragmentWithTag( TagID newTag )
{
	const CTagDefinition *pFragTagDef = GetRootScope().GetContext().controllerDef.GetFragmentTagDef(m_fragmentID);
	if (pFragTagDef != NULL)
	{
		pFragTagDef->Set(m_fragTags, newTag, true);
	}

	SetFragment( PlayerMannequin.fragmentIDs.zipLine, m_fragTags );
}

void CPlayerZipLineAction::Abort( const char* abortMessage )
{
	if (abortMessage != NULL)
	{
		GameWarning( "%s", abortMessage );
	}

	SetPhysicsControlled( true );

	m_subState = eSubState_Done;
	
	m_eStatus = IAction::Finished;
}
