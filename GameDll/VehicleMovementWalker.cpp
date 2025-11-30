/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2011.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Implements Pinger movement

-------------------------------------------------------------------------
History:
- 23:08:2011: Created by Richard Semmens

*************************************************************************/
#include "StdAfx.h"
#include "Game.h"
#include "GameActions.h"
#include "GamePhysicsSettings.h"
#include <StlUtils.h>
#include "IVehicleSystem.h"
#include "Vehicle/VehicleUtils.h"
#include "VehicleMovementWalker.h"
#include "GameCVars.h"
#include "IAnimatedCharacter.h"
#include "Utility/CryWatch.h"
#include "BodyManager.h"
#include "HUD/HUDTypes.h"
#include "RecordingSystem.h"
#include "HUD/HUDEventWrapper.h"
#include "ScreenEffects.h"
#include "GameRulesModules/IGameRulesAssistScoringModule.h"
#include "Audio/Announcer.h"
#include "Player.h"

#define PE_ACTION_THREAD_SAFE 0

void SAnimActionWalkerMovementParams::Init( const CVehicleParams& table )
{
	if(table.IsValid())
	{
		table.getAttr("startTime", m_startTime);
		table.getAttr("steppingSpeed", m_steppingSpeed);
		table.getAttr("minMoveSpeed", m_minMoveSpeed);
		table.getAttr("resumeMovementTime", m_resumeMovementTime);
		table.getAttr("cancelStopTime", m_cancelStopTime);
		table.getAttr("maxStopTime", m_maxStopTime);
		if(table.getAttr("angularTurnSpeed", m_angleTurnSpeed)) { m_angleTurnSpeed = DEG2RAD(m_angleTurnSpeed); }
		if(table.getAttr("angularTurnSpeedJuke", m_jukeAngleTurnSpeed)) { m_jukeAngleTurnSpeed = DEG2RAD(m_jukeAngleTurnSpeed); }
		table.getAttr("velAccel", m_velAccelSpeed);
		table.getAttr("finishTurnBeforeMoving", m_finishTurnBeforeMoving);
	}
}

////////////////////////////////////////////////////////////////////////////

CAnimActionWalkerMovement::CAnimActionWalkerMovement( const SMannequinWalkerStateParams& params, IAnimatedCharacter& animatedCharacter, const SAnimActionWalkerMovementParams &movementParams, bool allowAnimDrivenMovement )
	: TBase(1, params.fragmentIDs.Motion_Idle, TAG_STATE_EMPTY, IAction::Interruptable|IAction::NoAutoBlendOut)
	, m_appliedVel(ZERO)
	, m_cachedVel(ZERO)
	, m_params(params)
	, m_movement(movementParams)
	, m_animatedCharacter(animatedCharacter)
	, m_entityId(animatedCharacter.GetEntityId())
	, m_turnTargetDir(0.f,0.f,1.f)
	, m_lastTurnDirection(0.f)
	, m_appliedTravelAngle(0.f)
	, m_targetTravelAngle(0.f)
	, m_lastTravelAngleDelta(0.f)
	, m_stateTimer(0.f)
	, m_cachedAngle(0.f)
	, m_lastFootstepId(InvalidEffectId)
	, m_lastMovementState(eMS_Stopped)
	, m_movementState(eMS_Stopped)
	, m_rotMode(eRM_Normal)
	, m_retriggerAnim(false)
	, m_wasMoving(false)
	, m_allowAnimationDrivenMovement(allowAnimDrivenMovement)
{
	memset(&m_lastFootStepTime[0],0,sizeof(m_lastFootStepTime[0])*eFS_Count);
}

void CAnimActionWalkerMovement::Enter()
{
	TBase::Enter();

	m_lastTurnDirection = 0.0f;
	m_targetTravelAngle = m_appliedTravelAngle = 0.0f;
	m_cachedAngle = 0.f;
	m_cachedVel.zero();
	m_wasMoving = false;
	m_stateTimer = 0.f;
	m_lastMovementState = eMS_Stopped;
	m_movementState = eMS_Stopped;
	m_rotMode = eRM_Normal;
	m_retriggerAnim = false;
	m_turnTargetDir.Set(0.f,0.f,1.f);
}

void CAnimActionWalkerMovement::Exit()
{
	TBase::Exit();

	if(IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_entityId))
	{
		if(!pEntity->IsGarbage() && m_allowAnimationDrivenMovement)
		{
			m_animatedCharacter.SetMovementControlMethods(eMCM_AnimationHCollision, eMCM_Entity);
		}
	}
}

void CAnimActionWalkerMovement::OnAnimationEvent( ICharacterInstance *pCharacter, const AnimEventInstance &event )
{
	const char* eventName = event.m_EventName;
	if (eventName)
	{
		SAnimationContext& context = GetRootScope().GetContext();
		TagID tagID = context.controllerDef.m_tags.Find(eventName);
		if(tagID!=TAG_ID_INVALID)
		{
			context.state.Set(tagID, true);
		}

		if(pCharacter)
		{
			static uint32 footstepSignalId = gEnv->pSystem->GetCrc32Gen()->GetCRC32Lowercase("footstep");
			static uint32 footliftSignalId = gEnv->pSystem->GetCrc32Gen()->GetCRC32Lowercase("footlift");
			if(event.m_EventNameLowercaseCRC32==footstepSignalId)
			{
				OnFootAnimEvent(*pCharacter, event.m_BonePathName, eFS_Down);
			}
			else if(event.m_EventNameLowercaseCRC32==footliftSignalId)
			{
				OnFootAnimEvent(*pCharacter, event.m_BonePathName, eFS_Up);
			}
		}
	}
}

void CAnimActionWalkerMovement::OnTransitionStarted()
{
	if(m_allowAnimationDrivenMovement)
	{
		m_animatedCharacter.SetMovementControlMethods(eMCM_AnimationHCollision, eMCM_Entity);
	}
}

void CAnimActionWalkerMovement::OnFragmentStarted()
{
	// Start Fragment:
	if(m_fragmentID==m_params.fragmentIDs.Motion_Move)
	{
		m_animatedCharacter.SetMovementControlMethods(eMCM_Entity, eMCM_Entity);
	}
	else if(m_fragmentID==m_params.fragmentIDs.Step)
	{
		if(m_allowAnimationDrivenMovement)
		{
			m_animatedCharacter.SetMovementControlMethods(eMCM_AnimationHCollision, eMCM_Entity);
		}
	}
	else if(m_fragmentID==m_params.fragmentIDs.Motion_Idle ||
		m_fragmentID==m_params.fragmentIDs.Motion_IdleTurn )
	{
		// When the Move-to-Idle is complete, change the state to Stopped.
		if(m_movementState==eMS_Stopping)
		{
			m_movementState = eMS_Stopped;
		}
	}
}

void CAnimActionWalkerMovement::OnSequenceFinished( int layer, uint32 scopeID )
{
	TBase::OnSequenceFinished(layer, scopeID);

	if(GetRootScope().GetID() == scopeID && layer == 0)
	{
		// Force a re-trigger on each completion of the turn animation, this ensures that the params are updated
		if(m_fragmentID == m_params.fragmentIDs.Motion_IdleTurn)
		{
			m_retriggerAnim = true;
		}
	}
}

#ifndef _RELEASE
void DrawQuat(const QuatT& quat, float len)
{
	gEnv->pRenderer->GetIRenderAuxGeom()->DrawLine( quat.t, ColorB(0xff,0x00,0x00,0xff), quat.t + quat.GetColumn0()*len, ColorB(0xff,0x00,0x00,0xff));
	gEnv->pRenderer->GetIRenderAuxGeom()->DrawLine( quat.t, ColorB(0x00,0xff,0x00,0xff), quat.t + quat.GetColumn1()*len, ColorB(0x00,0xff,0x00,0xff));
	gEnv->pRenderer->GetIRenderAuxGeom()->DrawLine( quat.t, ColorB(0x00,0x00,0xff,0xff), quat.t + quat.GetColumn2()*len, ColorB(0x00,0x00,0xff,0xff));
}
#endif //_RELEASE

void CAnimActionWalkerMovement::UpdateRequest( SCharacterMoveRequest &request, const Vec3 &lookDirection, float frameTime )
{
	if (GetStatus() == IAction::Installed)
	{
		const bool useSteppingStart = m_movement.m_startTime>FLT_EPSILON;
		const bool isMoving = request.velocity.GetLengthSquared2D()>sqr(m_movement.m_minMoveSpeed);
		const Vec3 &entityDir = GetRootScope().GetEntity().GetForwardDir();

		const EMovementState originalState = m_movementState;
		if(m_movementState!=m_lastMovementState)
		{
			m_stateTimer = 0.f;
		}

		switch(m_movementState)
		{
		case eMS_Stopped:
			{
				m_stateTimer+=frameTime;
				static float bodyCorrectionDelay = 3.0f;
				static float reTurnDelay = 1.6f;
				const bool isTurning = !m_rootScope->IsDifferent(m_params.fragmentIDs.Motion_IdleTurn, m_fragTags) && m_fragmentID==m_params.fragmentIDs.Motion_IdleTurn;
				if(isTurning)
				{
					m_stateTimer = bodyCorrectionDelay-reTurnDelay;
				}
				if( (!m_movement.m_finishTurnBeforeMoving || !isTurning) && isMoving)
				{
					// Begin Movement.
					m_lastTurnDirection = 0.f;
					m_movementState = useSteppingStart ? eMS_Starting : eMS_Moving;
					m_appliedTravelAngle = m_targetTravelAngle = m_cachedAngle = atan2_tpl(-request.velocity.x,request.velocity.y);
					m_cachedVel = request.velocity;
				}
				else
				{
					// Zero the velocity when turning.
					request.velocity.zero();
					m_animatedCharacter.SetMovementControlMethods(eMCM_AnimationHCollision, eMCM_Entity);

					const float signedAngle					= Ang3::CreateRadZ(entityDir, isTurning?m_turnTargetDir:lookDirection);
					const float unsignedAngle				= fabsf(signedAngle);
					static float TRIGGER_TURN_ANGLE	= DEG2RAD(50.f);
					static float END_TURN_ANGLE			= DEG2RAD(5.f);
					static float MIN_TURN_ANGLE			= DEG2RAD(30.f);
					static float MAX_TURN_ANGLE			= DEG2RAD(140.f);

					const bool canStartTurning = !isTurning && m_stateTimer>bodyCorrectionDelay;
					float turnSpeed = 0.0f;
					if(canStartTurning)
					{
						if(unsignedAngle>TRIGGER_TURN_ANGLE)
						{
							// Start Turn.
							turnSpeed = (float) __fsel(signedAngle, 1.f, -1.f);
							m_turnTargetDir = lookDirection;
						}
					}
					else if(isTurning)
					{
						if(unsignedAngle>END_TURN_ANGLE && m_lastTurnDirection!=0.f)
						{
							// Continue turning as long as you aren't pointing the other way to the current turn.
							turnSpeed = (float) __fsel(m_lastTurnDirection*signedAngle, m_lastTurnDirection, 0.f);
						}
						else
						{
							// Finished Turn.
							turnSpeed = 0.f;
						}
					}

					if (unsignedAngle > 0.f)
					{
						const float unsignedAngleAdjusted = clamp_tpl(unsignedAngle, MIN_TURN_ANGLE, MAX_TURN_ANGLE);
						const float signedAngleAdjusted = (signedAngle * unsignedAngleAdjusted) / unsignedAngle;

						//--- Write into prediction
						request.prediction.SetParam(eMotionParamID_TurnAngle, signedAngleAdjusted);
					}

					m_fragmentID = (turnSpeed != 0.0f) ? m_params.fragmentIDs.Motion_IdleTurn : m_params.fragmentIDs.Motion_Idle;
					m_lastTurnDirection = turnSpeed;
				}
			}
			break;
		case eMS_Starting:
			{
				m_stateTimer+=frameTime;
				if(m_stateTimer>m_movement.m_startTime)
				{
					m_movementState = isMoving ? eMS_Moving : eMS_Stopping;
				}
				if(isMoving)
				{
					if(request.velocity.GetLengthSquared2D()<sqr(m_movement.m_minMoveSpeed))
					{
						// Stop from going into full move.
						m_stateTimer = 0.f;
					}
					// Update the Velocity for stepping.
					m_cachedVel = request.velocity.GetNormalized() * m_movement.m_steppingSpeed;
					m_cachedAngle = atan2_tpl(-m_cachedVel.x,m_cachedVel.y);
				}
				if(m_wasMoving!=isMoving)
				{
					// Reset the step timer.
					m_stateTimer = 0.f;
				}

				// Apply the Stepping.
				m_fragmentID = m_params.fragmentIDs.Step;
				request.velocity = m_cachedVel;
				m_targetTravelAngle = m_cachedAngle;
			}
			break;
		case eMS_Moving:
			{
				if(isMoving)
				{
					m_cachedAngle = atan2_tpl(-request.velocity.x,request.velocity.y);
					m_cachedVel = request.velocity;
					m_stateTimer = 0.f;
				}
				else
				{
					m_stateTimer += frameTime;
					if(m_stateTimer>m_movement.m_resumeMovementTime)
					{
						m_movementState = eMS_Stopping;
					}
				}

				// Apply Movement.
				m_fragmentID = m_params.fragmentIDs.Motion_Move;
				m_targetTravelAngle = m_cachedAngle;
				request.velocity = m_cachedVel;
			}
			break;
		case eMS_Stopping:
			{
				// Usually the state is changed via the OnFrgamentStarted virtual, but the max time will reset the mode if that fails to call.
				m_stateTimer+=frameTime;
				if(m_stateTimer<m_movement.m_cancelStopTime && isMoving)
				{
					m_movementState = eMS_Moving;
					m_animatedCharacter.SetMovementControlMethods(eMCM_Entity, eMCM_Entity);
				}
				else
				{
					m_fragmentID = m_params.fragmentIDs.Motion_Idle;
					request.velocity = m_cachedVel;
				}
			}
			break;
		}

		// Wrap the target and cached angles.
		m_targetTravelAngle = AngleWrap_PI(m_targetTravelAngle);
		m_cachedAngle = AngleWrap_PI(m_cachedAngle);

		// Rotate the angle.
		const float targetDeltaAngle = AngleWrap_PI(m_targetTravelAngle-m_appliedTravelAngle);
		const float absTargetDeltaAngle = fabs_tpl(targetDeltaAngle);
		static float JUKE_ANGLE	= DEG2RAD(190.f);
		static float JUKE_ANGLE_END	= DEG2RAD(10.f);
		if( absTargetDeltaAngle > m_lastTravelAngleDelta )
		{
			if( absTargetDeltaAngle > JUKE_ANGLE )
			{
				m_rotMode = eRM_Juke;
			}
		}
		else if( m_rotMode==eRM_Juke && absTargetDeltaAngle<JUKE_ANGLE_END )
		{
			m_rotMode = eRM_Normal;
		}
		m_lastTravelAngleDelta = absTargetDeltaAngle;

		// Turn the angle.
		const float angleSpeedCap = (m_rotMode==eRM_Juke?m_movement.m_jukeAngleTurnSpeed:m_movement.m_angleTurnSpeed)*frameTime;
		const float appliedDelta = clamp_tpl( targetDeltaAngle, -angleSpeedCap, angleSpeedCap );

		if( m_rotMode == eRM_Normal )
		{
			m_appliedTravelAngle += appliedDelta;

			static float slowDownSlowAng = 100.f;
			static float slowDownNormalAng = 30.f;
			float rate = (absTargetDeltaAngle - DEG2RAD(slowDownNormalAng)) / (DEG2RAD(slowDownSlowAng)-DEG2RAD(slowDownNormalAng));
			rate = clamp_tpl( rate, 0.f, 1.f );

			static float slowDownSlowSpeed = 0.3f;
			static float slowDownNormalSpeed = 1.f;
			float speedMulti = LERP( slowDownNormalSpeed, slowDownSlowSpeed, rate );

			// Turn through angle.
			float sin, cos;
			sincos_tpl(m_appliedTravelAngle,&sin,&cos);
			const float outSpeed = request.velocity.GetLength2D() * speedMulti;
			m_appliedVel.Set( -sin*outSpeed, cos*outSpeed, 0.f );
		}
		else if( m_rotMode == eRM_Juke )
		{
			// Just accel towards target vel.
			if( fabs_tpl(request.velocity.x)+fabs_tpl(request.velocity.y) )
			{
				Vec3 deltaVel(request.velocity-m_appliedVel);
				deltaVel.ClampLength(m_movement.m_velAccelSpeed*frameTime);
				m_appliedVel += deltaVel;
			}
			else
			{
				m_appliedVel = request.velocity;
			}

			if(m_appliedVel.Dot(request.velocity) > 0.f)
			{
				m_appliedTravelAngle += appliedDelta;
			}
		}

		// Wrap the applied angle.
		m_appliedTravelAngle = AngleWrap_PI(m_appliedTravelAngle);

		// Re-apply the vel to the the request.
		request.velocity = m_appliedVel;

		//--- Write into prediction
		const float pingerYaw = GetRootScope().GetEntity().GetWorldRotation().GetRotZ();
		const float localTravelYaw = AngleWrap_PI(m_appliedTravelAngle - pingerYaw);
		request.prediction.SetParam(eMotionParamID_TravelAngle, localTravelYaw);

#ifndef _RELEASE
		if(g_pGameCVars->v_walkerInfo&0x1)
		{
			CryWatch("===== %s =====",GetRootScope().GetEntity().GetName());
			CryWatch("State[%s] Time[%.3f] Fragment[%d] RotMode[%s]"
				, m_movementState==eMS_Stopped?"Stopped":m_movementState==eMS_Stopping?"Stopping":m_movementState==eMS_Starting?"Starting":m_movementState==eMS_Moving?"Moving":"NONE"
				, m_stateTimer
				, m_fragmentID
				, m_rotMode==eRM_Juke?"Juke":"Normal");
			CryWatch("Velocity[%.3f] [%.3f, %.3f]", request.velocity.GetLength2D(), request.velocity.x, request.velocity.y);
			CryWatch("TravelAngle[%.3f]", RAD2DEG(m_appliedTravelAngle));
			CryWatch("--------------");

			DrawQuat(QuatT(GetRootScope().GetEntity().GetWorldTM()), 20.f);
		}
#endif // _RELEASE

		// Apply changed fragment.
		if (m_retriggerAnim || m_rootScope->IsDifferent(m_fragmentID, m_fragTags))
		{
			SetFragment(m_fragmentID, m_fragTags, OPTION_IDX_RANDOM, 0, false);
			m_retriggerAnim = false;
		}

		// Last Frame Storage.
		m_lastMovementState = originalState;
		m_wasMoving = isMoving;
	}
}

void CAnimActionWalkerMovement::OnFragmentEvent( const SMannHistoryItem & mannEvent, float animTime )
{
	if(m_rootScope)
	{
		if(m_rootScope->IsDifferent(mannEvent.fragment, mannEvent.tagState))
		{
			SetFragment(mannEvent.fragment, mannEvent.tagState, mannEvent.optionIdx, 0, mannEvent.trumpsPrevious);
		}
	}
	else
	{
		// If the Action has not started yet, force the state straight into eMS_Moving.
		if( mannEvent.fragment == m_params.fragmentIDs.Motion_Move )
		{
			m_movementState = eMS_Moving;
		}
	}
}

void CAnimActionWalkerMovement::OnFootAnimEvent( ICharacterInstance& character, const char* boneName, const EFootStep step )
{
	if(!boneName || !boneName[0])
		return;

	IDefaultSkeleton& rIDefaultSkeleton = character.GetIDefaultSkeleton();
	const int16 jointID = rIDefaultSkeleton.GetJointIDByName(boneName);
	if(jointID!=-1)
	{
		OnFootAnimEvent(character, jointID, step);
	}
}

void CAnimActionWalkerMovement::OnFootAnimEvent( ICharacterInstance& character, const int16 jointID, const EFootStep step )
{
	const float time = gEnv->pTimer->GetFrameStartTime().GetSeconds();
	static const float kMinFootStepRepeatTime = 0.1f;
	if(time-m_lastFootStepTime[step]<kMinFootStepRepeatTime)
		return;

	CRY_ASSERT(step>=0 && step<eFS_Count);

	m_lastFootStepTime[step] = time;

	ISkeletonAnim* pSkeletonAnim = character.GetISkeletonAnim();
	CRY_ASSERT(pSkeletonAnim);
	ISkeletonPose* pSkeletonPose = character.GetISkeletonPose();
	CRY_ASSERT(pSkeletonAnim);

	const IEntity& entity = GetRootScope().GetEntity();
	const QuatT jointLoc(pSkeletonPose->GetAbsJointByID(jointID));
	const QuatT pingerLoc(entity.GetWorldTM());
	const QuatT jointLocWorld(pingerLoc*jointLoc);
	const float speed = m_appliedVel.GetLength();

	// Pick correct effect.
	static const char * const szLibName[eFS_Count] = { "footstep_pinger", "footlift_pinger" };
	static const TMFXEffectId deepWaterEffectId[eFS_Count] = { gEnv->pMaterialEffects->GetEffectIdByName(szLibName[eFS_Down], "water_deep"), gEnv->pMaterialEffects->GetEffectIdByName(szLibName[eFS_Up], "water_deep") };
	static const TMFXEffectId shallowWaterEffectId[eFS_Count] = { gEnv->pMaterialEffects->GetEffectIdByName(szLibName[eFS_Down], "water_shallow"), gEnv->pMaterialEffects->GetEffectIdByName(szLibName[eFS_Up], "water_shallow") };
	static const float deepWaterDepth = 1.f;
	static const float rippleStrength[eFS_Count] = { 30.f, 20.f };

	TMFXEffectId effectId = InvalidEffectId;

	const float feetWaterLevel = gEnv->p3DEngine->GetWaterLevel(&jointLocWorld.t);
	if (feetWaterLevel != WATER_LEVEL_UNKNOWN)
	{
		const float depth = feetWaterLevel - jointLocWorld.t.z;
		if (depth >= 0.0f)
		{
			// Plug water hits directly into water simulation.
			gEnv->pRenderer->EF_AddWaterSimHit(pingerLoc.t, 1.f, rippleStrength[step]);

			// Set the effect ID.
			effectId = depth>deepWaterDepth ? deepWaterEffectId[step] : shallowWaterEffectId[step];

			// Bail if there is no valid water effect.
			if(effectId==InvalidEffectId)
				return;
		}
	}

	if(effectId==InvalidEffectId)
	{
		// Use last footstep effect in case ray fails.
		effectId = m_lastFootstepId;

		//TODO: Get this from the PoseAligner when it is neatened up enough to actually access it.
		ray_hit hit;
		static const float rayLength = 1.0f;
		static const float raiseLength = 0.5f;
		if (gEnv->pPhysicalWorld->RayWorldIntersection(jointLocWorld.t+Vec3(0.f,0.f,raiseLength), Vec3(0.f,0.f,-(rayLength+raiseLength)), ent_static|ent_terrain, rwi_ignore_back_faces, &hit, 1))
		{
			if(hit.pCollider)
			{
				if(step==eFS_Down)
				{
					effectId = gEnv->pMaterialEffects->GetEffectId( szLibName[step], hit.surface_idx );
				}
				else
				{
					const char* matName = gEnv->p3DEngine->GetMaterialManager()->GetSurfaceType(hit.surface_idx)->GetName();
					char buf[64];
					sprintf_s( buf, 64, "%s_lift", matName );
					effectId = gEnv->pMaterialEffects->GetEffectIdByName( szLibName[step], &buf[0] );
				}
				m_lastFootstepId = effectId;
			}
		}
	}

	if(effectId != InvalidEffectId)
	{
		float fZRotation = 0.0f;
		Vec3 vDeltaMovment(ZERO);
		const float dt = gEnv->pTimer->GetFrameTime();
		if (dt>0.0f)
		{
			const float invDt = __fres(dt);
			fZRotation = abs( RAD2DEG( pSkeletonAnim->GetRelMovement().q.GetRotZ() ) ) * invDt;
			Vec3 vRelTrans = pSkeletonAnim->GetRelMovement().t;
			Vec3 vCurrentVel = pSkeletonAnim->GetCurrentVelocity() * dt;
			vDeltaMovment = ( vRelTrans - vCurrentVel) * invDt;
		}

		// Setup FX params
		SMFXRunTimeEffectParams params;
		params.audioProxyEntityId = 0;
		params.angle = entity.GetWorldAngles().z + (gf_PI * 0.5f);
		params.pos = params.decalPos = jointLocWorld.t;

		//params.AddAudioRtpc("speed", speed);
		//params.AddAudioRtpc("turn", fZRotation);
		//params.AddAudioRtpc("acceleration", vDeltaMovment.y); 
		//params.soundSemantic = eSoundSemantic_Physics_Footstep;
		params.audioProxyOffset = pingerLoc.GetInverted() * (params.pos-pingerLoc.t);
		params.playSoundFP = false;

		// Perform Effect.
		gEnv->pMaterialEffects->ExecuteEffect(effectId, params);
	}
}


////////////////////////////////////////////////////////////////////////////
CVehicleMovementWalker::CVehicleMovementWalker()
	: m_physicsVelocity(ZERO)
	, m_pAnimatedCharacter(NULL)
	, m_pActionController(NULL)
	, m_pMannParams(NULL)
	, m_pWalkerMovement(NULL)
	, m_pExplosionEffect(NULL)
	, m_activationTime(1.f)
	, m_timeUntilActivated(0.f)
	, m_colliderHeight(6.f)
	, m_colliderGroundClearance(1.f)
	, m_colliderRadius(2.f)
	, m_explosionDelay(0.01f)
	, m_timeUntilExplosion(0.f)
	, m_legRotationTime(1.f)
	, m_legRotationDelta(0.f)
	, m_explosionSignal(INVALID_AUDIOSIGNAL_ID)
	, m_activateSignal(INVALID_AUDIOSIGNAL_ID)
	, m_activationState(eAS_None)
	, m_stopForCameraView(0)
	, m_isHidden(0)
{
  m_netActionSync.PublishActions( CNetworkMovementWalker(this) );
}

//------------------------------------------------------------------------
CVehicleMovementWalker::~CVehicleMovementWalker()
{
	if (m_pAnimatedCharacter)
	{
		m_pVehicle->GetGameObject()->ReleaseExtension("AnimatedCharacter");
		m_pVehicle->GetGameObject()->DeactivateExtension("AnimatedCharacter");
	}

	if(CGameRules* pGameRules = g_pGame->GetGameRules())
	{
		pGameRules->UnRegisterRevivedListener(this);
		pGameRules->UnRegisterTeamChangedListener(this);

		// Unregister as an assist entity.
		if(IGameRulesAssistScoringModule* pAssistScoringModule = g_pGame->GetGameRules()->GetAssistScoringModule())
		{
			pAssistScoringModule->UnregisterAssistTarget(m_pVehicle->GetEntityId());
		}
	}

	// Unregister with the RecordingSystem.
	if(CRecordingSystem *pRecordingSystem = g_pGame->GetRecordingSystem())
	{
		pRecordingSystem->UnregisterReplayMannListener(m_pVehicle->GetEntityId());
	}
}

//------------------------------------------------------------------------
void CVehicleMovementWalker::Release()
{
	if(m_pWalkerMovement)
	{
		m_pWalkerMovement->ForceFinish();
	}

	SAFE_RELEASE(m_pWalkerMovement);

  CVehicleMovementBase::Release();

	m_pVehicle->UnregisterVehicleEventListener(this);

	SHUDEventWrapper::OnPlayerUnlinkedFromVehicle(0, m_pVehicle->GetEntityId());

	SAFE_RELEASE(m_pExplosionEffect);

  delete this;
}

//------------------------------------------------------------------------
// Note: Called in PostInit / after a Host Migration / on Editor Reset.
void CVehicleMovementWalker::Reset()
{
  CVehicleMovementBase::Reset();

	// Re/Create the Walker Movement Action.
	if(m_pWalkerMovement && m_pWalkerMovement->GetStatus()==IAction::Finished)
	{
		SAFE_RELEASE(m_pWalkerMovement);
	}
	if(!m_pWalkerMovement)
	{
		m_pWalkerMovement = new CAnimActionWalkerMovement(*m_pMannParams, *m_pAnimatedCharacter, m_mannActionMovementParams, true);
		m_pWalkerMovement->AddRef();
		m_pActionController->Queue(*m_pWalkerMovement);
	}
	else if(m_pWalkerMovement->GetStatus()==IAction::None)
	{
		m_pActionController->Queue(*m_pWalkerMovement);
	}

	m_walkerActions.Clear();
	m_netActionSync.CancelReceived();
	m_isHidden = m_pVehicle->GetEntity()->IsHidden();
}

void CVehicleMovementWalker::ResetInput()
{
	m_walkerActions.Clear();
	m_netActionSync.CancelReceived();
}

//------------------------------------------------------------------------
void CVehicleMovementWalker::OnEvent(EVehicleMovementEvent event, const SVehicleMovementEventParams& params)
{
  CVehicleMovementBase::OnEvent(event, params);

	if (eVME_BecomeVisible == event)
	{     
		// need to kick the physics else the client vehicle sinks.
		m_pVehicle->NeedsUpdate(IVehicle::eVUF_AwakePhysics);
	}
	else if(eVME_VehicleDestroyed == event || eVME_PlayerEnterLeaveVehicle == event)
	{
		m_walkerActions.Clear();

		if(eVME_VehicleDestroyed == event)
		{
			if(m_pExplosionEffect)
			{
				if(m_explosionDelay != 0.f)
				{
					m_timeUntilExplosion = m_explosionDelay;
				}
				else
				{
					m_pExplosionEffect->Spawn( true, m_pVehicle->GetEntity()->GetWorldTM() );
					m_pVehicle->GetEntity()->Hide(true);
				}
			}

			
			// Disable Root Offsetting.
			m_pAnimatedCharacter->GetGroundAlignmentParams().SetFlag(eGA_PoseAlignerUseRootOffset, false);
			
			// Play the Death Anim.
			m_pActionController->Queue(*new TAction<SAnimationContext>(3, m_pMannParams->fragmentIDs.Death));
		}

	}
}

//------------------------------------------------------------------------
void CVehicleMovementWalker::ProcessEvent(SEntityEvent& event)
{
	switch( event.event )
	{
	case ENTITY_EVENT_PREPHYSICSUPDATE:
		PrePhysicsUpdate();
		break;
	}
}

//------------------------------------------------------------------------
void CVehicleMovementWalker::Physicalize()
{
	CVehicleMovementBase::Physicalize();

	SEntityPhysicalizeParams physicsParams(m_pVehicle->GetPhysicsParams());	
	physicsParams.type = PE_LIVING;

	//TODO: Read from XML
	pe_player_dimensions playerDimensions;
	pe_player_dynamics   playerDynamics;

	// Living Entity Dimensions
	const float halfHeightIncRadius = m_colliderHeight*0.5f;
	playerDimensions.heightCollider = halfHeightIncRadius+m_colliderGroundClearance;
	playerDimensions.sizeCollider		= Vec3(m_colliderRadius,m_colliderRadius,max(0.f,(halfHeightIncRadius-m_colliderRadius)));
	playerDimensions.bUseCapsule		= 1;
	playerDimensions.heightEye			= 3.2f;
	playerDimensions.heightPivot		= 0.f;
	playerDimensions.maxUnproj			= 20.0f;

	// Living Entity Dynamics
	playerDynamics.mass = 0.f;
	if (ISurfaceType *pSurfaceType=gEnv->p3DEngine->GetMaterialManager()->GetSurfaceTypeByName("mat_nodraw_vehicle"))
	{
		playerDynamics.surface_idx = pSurfaceType->GetId();
	}
	
	physicsParams.pPlayerDimensions = &playerDimensions;
	physicsParams.pPlayerDynamics		= &playerDynamics;

	IEntity* pVehicleEntity = m_pVehicle->GetEntity();
	pVehicleEntity->Physicalize(physicsParams);

	if(IPhysicalEntity* pPhysics = pVehicleEntity->GetPhysics())
	{
		// Make it collide with the Vehicle only physics.
		pe_params_part pp;
		pp.flagsColliderOR = geom_colltype_vehicle;
		pPhysics->SetParams(&pp);

		// Make them not push each other
		pe_params_flags pf;
		pf.flagsAND = ~(pef_pushable_by_players|lef_push_players|lef_push_objects);	
		pPhysics->SetParams(&pf);
	}
}

void CVehicleMovementWalker::PostPhysicalize()
{
	CVehicleMovementBase::PostPhysicalize();

	if(IEntity* pVehicleEntity = m_pVehicle->GetEntity())
	{
		CGamePhysicsSettings* pGPS = g_pGame->GetGamePhysicsSettings();
		if(ICharacterInstance* pCharacter = pVehicleEntity->GetCharacter(0))
		{
			if(ISkeletonPose* pSkeleton = pCharacter->GetISkeletonPose())
			{
				if(IPhysicalEntity* pSkeletonPhysics = pSkeleton->GetCharacterPhysics())
				{
					// Set the body collision to SC_ACTIVE_RIGID to collide with the player etc.
					{
						pe_params_pos ppos;
						ppos.iSimClass = SC_ACTIVE_RIGID;
						ppos.pMtx3x4 = const_cast<Matrix34*>(&pVehicleEntity->GetWorldTM());
						pSkeletonPhysics->SetParams(&ppos);
					}

					// Add the Collision Class flags.
					pGPS->AddCollisionClassFlags(*pSkeletonPhysics, gcc_pinger_body);

				}
			}
		}

		if(IPhysicalEntity* pPhysEnt = pVehicleEntity->GetPhysics())
		{
			pe_player_dynamics dyn;
			dyn.kInertia = 0.f;
			dyn.kInertiaAccel = 0.f;
			dyn.timeImpulseRecover = 0.f;
			pPhysEnt->SetParams(&dyn);
			m_pAnimatedCharacter->ResetInertiaCache();

			// Set the Collision Class flags.
			pGPS->SetCollisionClassFlags(*pPhysEnt, gcc_pinger_capsule);
		}
	}
}


//------------------------------------------------------------------------
bool CVehicleMovementWalker::SetParams(const CVehicleParams& table)
{  
  return true;
}

//------------------------------------------------------------------------
bool CVehicleMovementWalker::Init(IVehicle* pVehicle, const CVehicleParams& table)
{
  if (!CVehicleMovementBase::Init(pVehicle, table))
    return false;

	// Get the ActionController.
	m_pActionController = m_pVehicle->GetAnimationComponent().GetActionController();
	CRY_ASSERT_MESSAGE(m_pActionController, "There is no ActionController for the VehicleMovementWalker class.");
	if(!m_pActionController)
		return false;
		
	// Get the AnimatedCharacter.
	IGameObject * pGameObject = pVehicle->GetGameObject();
	m_pAnimatedCharacter = static_cast<IAnimatedCharacter*>(pGameObject->AcquireExtension("AnimatedCharacter"));
	CRY_ASSERT_MESSAGE(m_pAnimatedCharacter, "There is no AnimatedCharacter for the VehicleMovementWalker class.");
	if(!m_pAnimatedCharacter)
		return false;

	// Load Mannequin Params.
	CMannequinUserParamsManager& mannequinUserParams = g_pGame->GetIGameFramework()->GetMannequinInterface().GetMannequinUserParamsManager();
	m_pMannParams = mannequinUserParams.FindOrCreateParams<SMannequinWalkerStateParams>(m_pActionController->GetContext().controllerDef);
	CRY_ASSERT_MESSAGE(m_pMannParams, "No Mannequin params could be created for the VehicleMovementWalker class.");
	if(!m_pMannParams)
		return false;

	//////////////////////////////////////////////////////////////////////////
	
	// Load Movement Action Params.
	CVehicleParams actionParams(table.findChild("ActionMovementParams"));
	m_mannActionMovementParams.Init(actionParams);

	// Register the physics post step callback - so we get the true physics position for the animation.
	pGameObject->EnablePhysicsEvent( true, eEPE_OnPostStepImmediate );

	// Register as a Vehicle Event Listener.
	pVehicle->RegisterVehicleEventListener(this, "CVehicleMovementWalker");

	// Pre-cache body damage information
	if( IScriptTable* pEntityScriptTable = pVehicle->GetEntity()->GetScriptTable() )
	{
		SmartScriptTable pProperties;
		if( pEntityScriptTable->GetValue("Properties", pProperties) )
		{
			if ( CBodyDamageManager *pBodyDamageManager = g_pGame->GetBodyDamageManager() )
			{
				pBodyDamageManager->CacheBodyDamage(pProperties);
			}
		}
	}

	// Load XML Data.
	{
		// Sounds
		if(table.getAttr("activationTime", m_activationTime))
		{
			m_activationTime = max(m_activationTime,0.1f);
		}
		if(table.haveAttr("activationSound"))
		{
			m_activateSignal = g_pGame->GetGameAudio()->GetSignalID( table.getAttr("activationSound") );
		}
		if(table.haveAttr("explosionSound"))
		{
			m_explosionSignal = g_pGame->GetGameAudio()->GetSignalID( table.getAttr("explosionSound") );
		}

		// Effects and Timings
		const char* explosionEffectName;
		table.getAttr("explosionName", &explosionEffectName);
		m_pExplosionEffect = gEnv->pParticleManager->FindEffect(explosionEffectName, "CVehicleMovementWalker::Init");
		if(m_pExplosionEffect)
		{
			m_pExplosionEffect->AddRef();
		}
		table.getAttr("explosionDelay", m_explosionDelay);

		// Movement
		table.getAttr("maxSpeed", m_maxSpeed);

		// Input
		float dead=0.f, full=1.f, minVal=0.f;
		table.getAttr("inputDeadZone", dead);
		table.getAttr("inputFullZone", full);
		table.getAttr("inputMinValue", minVal);
		m_walkerActions.SetInputZones(dead, full, minVal);

		// Leg Rotation
		table.getAttr("legRotationTime", m_legRotationTime);

		// Collider Setup Params
		table.getAttr("colliderRadius",						m_colliderRadius);
		table.getAttr("colliderGroundClearance",	m_colliderGroundClearance);
		table.getAttr("colliderHeight",						m_colliderHeight);
	}

  return true;
}


void CVehicleMovementWalker::PostInit()
{
	CVehicleMovementBase::PostInit();

	Reset();

	// Reset Animated Character.
	m_pAnimatedCharacter->ResetState();
	m_pAnimatedCharacter->UpdateCharacterPtrs();
	m_pAnimatedCharacter->SetMovementControlMethods(eMCM_AnimationHCollision, eMCM_Entity);

	// Set up Ground Alignment params.
	SGroundAlignmentParams& groundAlignment = m_pAnimatedCharacter->GetGroundAlignmentParams();
	groundAlignment.SetFlag(eGA_Enable, true);
	groundAlignment.SetFlag(eGA_AllowWhenHasGroundCollider, true);
	groundAlignment.SetFlag(eGA_PoseAlignerUseRootOffset, true);
	groundAlignment.ikDisableDistanceSqr = sqr(200.f);

	// Enable PrePhysicsUpdate calls.
	m_pVehicle->GetGameObject()->EnablePrePhysicsUpdate(ePPU_Always);

	// Register for player revives and team changes.
	if (CGameRules* pGameRules = g_pGame->GetGameRules())
	{
		pGameRules->RegisterRevivedListener(this);
		pGameRules->RegisterTeamChangedListener(this);
	}

	// Deactivate the Walker at the start. Server controlled, networked to clients.
	if(gEnv->bServer)
	{
		CVehicleMovementBase::EnableMovementProcessing(false);
		SetActivationState(eAS_Deactivated);
		CHANGED_NETWORK_STATE( m_pVehicle, CVehicleMovementWalker::ASPECT_PINGER_STATE );
	}

	// Set up the recording of Walker Mannequin and movement events.
	CRecordingSystem *pRecordingSystem = g_pGame->GetRecordingSystem();
	if(pRecordingSystem && m_pAnimatedCharacter && m_pActionController)
	{
		CReplayMannListener *pListener = new CReplayMannListener(m_pVehicle->GetEntityId(), *pRecordingSystem);
		m_pActionController->RegisterListener(pListener);
		pRecordingSystem->RegisterReplayMannListener(*pListener);
	}
	m_recordedMovementData.pingerId = m_pVehicle->GetEntityId();

}

//////////////////////////////////////////////////////////////////////////
// NOTE: This function must be thread-safe. Before adding stuff contact MarcoC.
void CVehicleMovementWalker::ProcessMovement(const float deltaTime)
{

}

//------------------------------------------------------------------------
void CVehicleMovementWalker::UpdatePhysicalStats()
{
	if(IEntity* pEntity = m_pVehicle->GetEntity())
	{
		if(IPhysicalEntity* pPhysEnt = pEntity->GetPhysics())
		{
			pe_status_living livStat;
			if( pPhysEnt->GetStatus( &livStat ) )
			{
				m_physicsVelocity = (livStat.vel-livStat.velGround);
			}
			else
			{
				m_physicsVelocity.zero();
			}
		}
	}
}

//------------------------------------------------------------------------
void CVehicleMovementWalker::PrePhysicsUpdate()
{
	const float frameTime = gEnv->pTimer->GetFrameTime();

	//CryWatch("State[%s] Hidden[%d]", m_activationState==eAS_Activating?"Activating":m_activationState==eAS_Activated?"Activated":m_activationState==eAS_Deactivated?"Deactivated":"NONE", m_isHidden);

	UpdatePhysicalStats();

	if(m_pVehicle->IsDestroyed())
	{
		if(m_timeUntilExplosion)
		{
			m_timeUntilExplosion -= frameTime;
			if(m_timeUntilExplosion < 0.f)
			{
				m_timeUntilExplosion = 0.f;
				if(m_pExplosionEffect)
				{
					IEntity* pVehicleEntity = m_pVehicle->GetEntity();

					// Play Explosion Effect
					m_pExplosionEffect->Spawn( true, pVehicleEntity->GetWorldTM() );
					
					// Play Explosion Sound
					CAudioSignalPlayer::JustPlay(m_explosionSignal, m_pVehicle->GetEntityId());

					pVehicleEntity->Hide(true);
				}
			}
		}
	}
	else // Not Destroyed.
	{
		if(IsMovementProcessingEnabled())
		{
			// Force it to always update the skeleton. Without this the animation driven movement will not work when not visible.
			if(IEntity* pVehicleEntity = m_pVehicle->GetEntity())
			{
				if(ICharacterInstance* pCharacter = pVehicleEntity->GetCharacter(0))
				{
					if(ISkeletonPose* pSkeleton = pCharacter->GetISkeletonPose())
					{
						// 0x8000 means it will not decrement the counter. (Permanently updates)
						pSkeleton->SetForceSkeletonUpdate(0x8000);
					}
				}
			}

			// Only for local player.
			if(IActor* pDriver = m_pVehicle->GetDriver())
			{
				if(pDriver->IsClient())
				{
					if(m_walkerActions.UpdateFromActionInputs())
					{
						CHANGED_NETWORK_STATE(m_pVehicle,  CVehicleMovementWalker::ASPECT_PINGER_INPUT_CLIENT);
					}
					if(m_walkerActions.m_outMovePower>0.f)
					{
						m_pVehicle->NeedsUpdate(IVehicle::eVUF_AwakePhysics);
					}

#ifndef _RELEASE
					if(g_pGameCVars->v_walkerInfo&0x1)
					{
						CryWatch("Current Walker Speed from Physics [%.3f] [%.3f, %.3f]", m_pVehicle->GetStatus().speed, m_pVehicle->GetStatus().vel.GetLength2D(), m_pVehicle->GetStatus().vel.z );
					}
#endif // _RELEASE

				}
			}
			else
			{
				m_walkerActions.Clear();
			}

			SCharacterMoveRequest request;
			request.type = eCMT_Normal;

			GenerateMoveVelocity(frameTime, request.velocity);
#ifndef _RELEASE
			if(g_pGameCVars->v_walkerInfo&0x1)
			{
				CryWatch("Input: [%.3f] [%.3f]", m_walkerActions.m_outMovePower, m_walkerActions.m_outMoveYaw );

				gEnv->pRenderer->SetMaterialColor(1, 1, 1, 1);
				IRenderAuxGeom* pAux = gEnv->pRenderer->GetIRenderAuxGeom();
				SAuxGeomRenderFlags flags = pAux->GetRenderFlags();
				flags.SetMode2D3DFlag(e_Mode2D);
				pAux->SetRenderFlags(flags);
				ColorB rgba(255,255,255,255);
				pAux->DrawLine(Vec3(0.5f+(request.velocity.x*0.1f), 0.5f+(request.velocity.y*0.1f), 0), rgba, Vec3(0.5f, 0.5f, 0), rgba, 2.f);
			}
#endif // _RELEASE

			Vec3 lookDirection = GetLookDirection();
			GenerateBodyRotation(frameTime, request.rotation, request.velocity, lookDirection);

			// Update the Walker Movement Action.
			m_pWalkerMovement->UpdateRequest(request, lookDirection, frameTime);

			// Record Data for the replay.
			float travelAngle = 0.f, turnAngle = 0.f;
			request.prediction.GetParam(eMotionParamID_TravelAngle, travelAngle);
			request.prediction.GetParam(eMotionParamID_TurnAngle, turnAngle);
			m_recordedMovementData.SetData(request.velocity, turnAngle, travelAngle, m_pVehicle->GetDriver()!=NULL);

			// Apply the Movement Request.
			m_pAnimatedCharacter->AddMovement( request );

			
			// Record the request.
			if(CRecordingSystem *pRecordingSystem = g_pGame->GetRecordingSystem())
			{
				if(m_recordedMovementData!=m_recordedMovementDataPrev)
				{
					pRecordingSystem->OnPingerMovement(m_recordedMovementData);
					m_recordedMovementDataPrev = m_recordedMovementData;
				}
			}

			SVehicleEventParams eventParams;
			eventParams.fParam = request.rotation.w;
			eventParams.vParam = request.rotation.v;
			m_pVehicle->BroadcastVehicleEvent(eVE_VehicleMovementRotation,eventParams);

			if( gEnv->bServer )
			{
				//work out if vehicle is in any forbidden areas that are dangerous to vehicles
				IEntity* pVehicleEntity = m_pVehicle->GetEntity();
				Vec3 floorPos = pVehicleEntity->GetWorldPos();
				IEntity* pArea;
				CGameRules* pGameRules = g_pGame->GetGameRules();

				if( pGameRules->IsInsideForbiddenArea( floorPos, false, &pArea ) )
				{
					if( IScriptTable* pTable = pArea->GetScriptTable() )
					{
						HSCRIPTFUNCTION punishFunction;
						if( pTable->GetValue( "DamageVehicle", punishFunction ) )
						{
							Script::CallMethod( pTable, punishFunction, ScriptHandle( pVehicleEntity->GetId() ), frameTime );
						}
					}
				}
			}
		}
		else
		{
			m_walkerActions.Clear();
		}

		if(m_timeUntilActivated > 0.f)
		{
			m_timeUntilActivated -= frameTime;
			if(m_timeUntilActivated <= 0.f)
			{
				if(gEnv->bServer)
				{
					SetActivationState(eAS_Activated);
					CHANGED_NETWORK_STATE( m_pVehicle, CVehicleMovementWalker::ASPECT_PINGER_STATE );
				}
			}
		}
	}
}

//------------------------------------------------------------------------
void CVehicleMovementWalker::GenerateMoveVelocity(float fFrameTime, Vec3& rVelocityOut)
{
	if(m_stopForCameraView)
	{
		m_walkerActions.Clear();
	}

	if(m_walkerActions.m_outMovePower>0.0f)
	{
		const float inputPower = m_walkerActions.m_outMovePower*m_maxSpeed;
		float outSin=0.f, outCos=0.f;
		sincos_tpl(m_walkerActions.m_outMoveYaw, &outSin, &outCos);
		rVelocityOut.Set( -outSin*inputPower, outCos*inputPower, 0.f );
	}
	else
	{
		rVelocityOut.zero();
	}
}

//------------------------------------------------------------------------
void CVehicleMovementWalker::GenerateBodyRotation(float fFrameTime, Quat& rRotationOut, const Vec3& requestedVelocity, const Vec3& lookDirection)
{
	static float minSpeed = 1.f;
	static float maxSpeed = 6.f;
	if( m_physicsVelocity.GetLengthSquared2D()>(minSpeed*minSpeed) )
	{
		float speed = m_physicsVelocity.GetLength2D();
		float rate = (speed-minSpeed)/max(maxSpeed-minSpeed,0.001f);

		const float velocityYaw = atan2_tpl(-lookDirection.x,lookDirection.y);
		float pingerYaw = m_pEntity->GetWorldRotation().GetRotZ();
		pingerYaw = (float)__fsel( (velocityYaw-pingerYaw)-gf_PI, pingerYaw+gf_PI2, pingerYaw );
		pingerYaw = (float)__fsel( (pingerYaw-velocityYaw)-gf_PI, pingerYaw-gf_PI2, pingerYaw );
		const float currentYaw = pingerYaw;
		SmoothCD<float>( pingerYaw, m_legRotationDelta, fFrameTime, velocityYaw, m_legRotationTime );
		rRotationOut = Quat::CreateRotationZ((pingerYaw-currentYaw)*rate);
	}
	else
	{
		rRotationOut.SetIdentity();
	}
}

//------------------------------------------------------------------------
void CVehicleMovementWalker::Update(const float deltaTime)
{
  FUNCTION_PROFILER( GetISystem(), PROFILE_GAME );
 
  CVehicleMovementBase::Update(deltaTime);
    
  m_netActionSync.UpdateObject(this);

	if (m_netActionSync.PublishActions( CNetworkMovementWalker(this) ))
		m_pVehicle->GetGameObject()->ChangedNetworkState( eEA_GameClientDynamic );
}

//------------------------------------------------------------------------
bool CVehicleMovementWalker::RequestMovement(CMovementRequest& movementRequest)
{
	// AI control is removed.
	return true;
}

//------------------------------------------------------------------------
void CVehicleMovementWalker::OnAction(const TVehicleActionId actionId, int activationMode, float value)
{
	CryAutoCriticalSection lk(m_lock);

	const float fInputScalar = IsMovementProcessingEnabled() ? 1.f : 0.f;

	if (actionId == eVAI_StrafeRight)
	{
		m_walkerActions.m_actionStrafeRight = -value*fInputScalar;
	}
	else if (actionId == eVAI_StrafeLeft)
	{
		m_walkerActions.m_actionStrafeLeft = value*fInputScalar;
	}
	else if (actionId == eVAI_MoveForward || actionId == eVAI_XIAccelerate)
	{
		m_walkerActions.m_actionForwardBack = value*fInputScalar;
	}
	else if (actionId == eVAI_MoveBack || actionId == eVAI_XIDeccelerate)
	{
		m_walkerActions.m_actionForwardBack = -value*fInputScalar;
	}
	else
	{
		CVehicleMovementBase::OnAction(actionId, activationMode, value);
	}
}

//------------------------------------------------------------------------
EInteractionType CVehicleMovementWalker::GetInteractionType(EntityId interactorId)
{
	return eInteraction_None;
}

//------------------------------------------------------------------------
void CVehicleMovementWalker::GetMemoryUsage(ICrySizer * s) const
{
	s->Add(*this);
}

//------------------------------------------------------------------------
void CVehicleMovementWalker::Serialize(TSerialize ser, EEntityAspects aspects)
{
  CVehicleMovementBase::Serialize(ser, aspects);

  if (ser.GetSerializationTarget() == eST_Network)
  {
    if (aspects & (CNetworkMovementWalker::CONTROLLED_ASPECT | CVehicleMovementWalker::ASPECT_PINGER_INPUT_CLIENT))
		{
			m_netActionSync.Serialize(ser, aspects);
		}
		else if(aspects & ASPECT_PINGER_STATE)
		{
			int oldState = (int)m_activationState;
			int activationState = oldState;
			ser.Value("activationState", activationState, 'ui2');
			ser.Value("m_timeUntilActivated", m_timeUntilActivated, 'pWEn');

			bool wasHidden = m_isHidden;
			bool isHidden = m_isHidden;
			ser.Value("hidden", isHidden);

			if(ser.IsReading())
			{
				SetActivationState((EActivationState)activationState);
				
				if( wasHidden != isHidden )
				{
					m_pVehicle->GetEntity()->Hide(isHidden);
				}
			}
		}
  }
}

void CVehicleMovementWalker::OnVehicleEvent( EVehicleEvent event, const SVehicleEventParams& params )
{
	if(event == eVE_Hide)
	{
		if(params.iParam)
		{
			SHUDEventWrapper::OnPlayerUnlinkedFromVehicle(0, m_pVehicle->GetEntityId());
		}
		m_isHidden = params.iParam;
		if(gEnv->bServer)
		{
			CHANGED_NETWORK_STATE(m_pVehicle, CVehicleMovementWalker::ASPECT_PINGER_STATE );
		}
	}
	else if(event == eVE_LockBoneRotation)
	{
		// Pinger Camera Activated so Lock the movement.
		if(params.bParam && m_stopForCameraView<3)
			m_stopForCameraView++;
		else if(!params.bParam && m_stopForCameraView>0)
			m_stopForCameraView--;
	}
	else if(event==eVE_PassengerEnter)
	{
		const EntityId pingerId = m_pVehicle->GetEntityId();

		if(gEnv->bServer)
		{
			CGameRules* pGameRules = g_pGame->GetGameRules();
			pGameRules->SetTeam(pGameRules->GetTeam(params.entityId), pingerId);
		}

		SHUDEvent hudEvent(eHUDEvent_AddEntity);
		hudEvent.AddData((int)pingerId);
		CHUDEventDispatcher::CallEvent(hudEvent);

		CPlayer* pLocalPlayer = static_cast<CPlayer *>(g_pGame->GetIGameFramework()->GetClientActor());
		if (pLocalPlayer && pLocalPlayer->GetEntityId() == params.entityId)
		{
			CSuitVisorLayer* pVisor = pLocalPlayer->GetSuitVisor();
			if (pVisor)
			{
				pVisor->DisableVisionMode();
			}

			static const IEntityClass* k_pBinocularsClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass("Binoculars");
			if(IItem* pCurrentItem = pLocalPlayer->GetCurrentItem(false))
			{
				if(pCurrentItem->GetEntity()->GetClass()==k_pBinocularsClass)
				{
					pCurrentItem->Select(false);
				}
			}
		}
	}
	else if(event==eVE_PassengerExit)
	{
		const EntityId pingerId = m_pVehicle->GetEntityId();

		if(gEnv->bServer)
		{
			CGameRules* pGameRules = g_pGame->GetGameRules();
			pGameRules->SetTeam(0, pingerId);
		}

		SHUDEvent hudEvent(eHUDEvent_AddEntity);
		hudEvent.AddData((int)pingerId);
		CHUDEventDispatcher::CallEvent(hudEvent);
	}

	CVehicleMovementBase::OnVehicleEvent(event,params);
}

//------------------------------------------------------------------------
void CVehicleMovementWalker::EntityRevived( EntityId entityId )
{
	if( m_activationState == eAS_Activated && !m_isHidden )
	{
		if( g_pGame->GetClientActorId() == entityId )
		{
			// Reapply the HUD on player spawning.
			IActor* pDriver = m_pVehicle->GetDriver();
			SHUDEventWrapper::OnPlayerLinkedToVehicle(pDriver?pDriver->GetEntityId():0, m_pVehicle->GetEntityId(), true);
		}
	}
}

void CVehicleMovementWalker::EnableMovementProcessing( bool enable )
{
	// PURPOSELY NOT CALLING BASE CLASS IMPLEMENTATION HERE; CALLED FROM WITHIN SetActivationState()

	if(gEnv->bServer)
	{
		if( enable && m_activationState == eAS_Deactivated )
		{
			m_timeUntilActivated = m_activationTime;
			SetActivationState(eAS_Activating);
			CHANGED_NETWORK_STATE( m_pVehicle, CVehicleMovementWalker::ASPECT_PINGER_STATE );
		}
		else if( !enable && (m_activationState==eAS_Activating || m_activationState==eAS_Activated) )
		{
			SetActivationState(eAS_Deactivated);
			CHANGED_NETWORK_STATE( m_pVehicle, CVehicleMovementWalker::ASPECT_PINGER_STATE );
		}
	}
}

void CVehicleMovementWalker::OnEnterState()
{
	switch(m_activationState)
	{
	case eAS_None:
		{
			CRY_ASSERT(false);
		}
		break;
	case eAS_Activating:
		{
			// Disable Movement
			CVehicleMovementBase::EnableMovementProcessing(false);

			// Play Activating Sound
			if(m_activateSignal != INVALID_AUDIOSIGNAL_ID)
			{
				CAudioSignalPlayer::JustPlay(m_activateSignal, m_pVehicle->GetEntityId());
			}

			if (CAnnouncer* pAnnouncer = CAnnouncer::GetInstance())
			{
				pAnnouncer->Announce("PingerInbound", CAnnouncer::eAC_inGame);
			}

			// Play the Activate Animation.
			m_pVehicle->GetAnimationComponent().GetTagState()->Set(m_pMannParams->tagIDs.deactivated, false);
			m_pActionController->Queue(*new TAction<SAnimationContext>(2, m_pMannParams->fragmentIDs.Activate));

			ISkeletonAnim* pSkeletonAnim = m_pVehicle->GetEntity()->GetCharacter(0)->GetISkeletonAnim();
			if(pSkeletonAnim)
			{
				pSkeletonAnim->SetLayerNormalizedTime( 0, 1.f - (m_timeUntilActivated / m_activationTime) );
			}

			// Lock Seat
			m_pVehicle->GetSeatById(1)->SetLocked(eVSLS_Locked);

			// Hide Health HUD
			SHUDEventWrapper::OnPlayerUnlinkedFromVehicle(0, m_pVehicle->GetEntityId());

			//Indestructible
			SVehicleEventParams params;
			params.bParam = true;
			m_pVehicle->BroadcastVehicleEvent(eVE_Indestructible, params);
		}
		break;
	case eAS_Activated:
		{
			// Enable Movement
			CVehicleMovementBase::EnableMovementProcessing(true);

			// Activated
			m_timeUntilActivated = 0.f;

			// Unlock Seat
			m_pVehicle->GetSeatById(1)->SetLocked(eVSLS_Unlocked);

			// Show Health HUD
			IActor* pDriver = m_pVehicle->GetDriver();
			SHUDEventWrapper::OnPlayerLinkedToVehicle(pDriver?pDriver->GetEntityId():0, m_pVehicle->GetEntityId(), true);

			// Not Indestructible
			SVehicleEventParams params;
			params.bParam = false;
			m_pVehicle->BroadcastVehicleEvent(eVE_Indestructible, params);

			// Register as an assist entity.
			if(CGameRules* pGameRules = g_pGame->GetGameRules())
			{
				if(IGameRulesAssistScoringModule* pAssistScoringModule = g_pGame->GetGameRules()->GetAssistScoringModule())
				{
					pAssistScoringModule->RegisterAssistTarget(m_pVehicle->GetEntityId());
				}
			}

			// Start the engine.
			StartEngine();
		}
		break;
	case eAS_Deactivated:
		{
			// Disable Movement
			CVehicleMovementBase::EnableMovementProcessing(false);

			// Lock Seat
			m_pVehicle->GetSeatById(1)->SetLocked(eVSLS_Locked);
			
			// Hide Health HUD
			SHUDEventWrapper::OnPlayerUnlinkedFromVehicle(0, m_pVehicle->GetEntityId());

			// Deactivate.
			m_pVehicle->GetAnimationComponent().GetTagState()->Set(m_pMannParams->tagIDs.deactivated, true);

			// Unregister as an assist entity.
			if(CGameRules* pGameRules = g_pGame->GetGameRules())
			{
				if(IGameRulesAssistScoringModule* pAssistScoringModule = g_pGame->GetGameRules()->GetAssistScoringModule())
				{
					pAssistScoringModule->UnregisterAssistTarget(m_pVehicle->GetEntityId());
				}
			}

			// Indestructible
			SVehicleEventParams params;
			params.bParam = true;
			m_pVehicle->BroadcastVehicleEvent(eVE_Indestructible, params);
		}
		break;
	}
}

void CVehicleMovementWalker::OnChangedTeam( EntityId entityId, int oldTeamId, int newTeamId )
{
	if(m_pVehicle && m_pVehicle->GetEntityId()==entityId)
	{
		SHUDEvent hudevent(eHUDEvent_PlayerSwitchTeams);
		hudevent.AddData((int)entityId);
		hudevent.AddData(oldTeamId);
		CHUDEventDispatcher::CallEvent(hudevent);
	}
}

//------------------------------------------------------------------------
CNetworkMovementWalker::CNetworkMovementWalker(CVehicleMovementWalker *pMovement)
	: m_power(pMovement->m_walkerActions.m_outMovePower)
	, m_yaw(pMovement->m_walkerActions.m_outMoveYaw)
{
	m_yaw = (float)__fsel(m_yaw,m_yaw,m_yaw+gf_PI2);
	m_yaw = (float)__fsel(gf_PI2-m_yaw,m_yaw,m_yaw-gf_PI2);
}

//------------------------------------------------------------------------
void CNetworkMovementWalker::UpdateObject(CVehicleMovementWalker *pMovement)
{
	pMovement->m_walkerActions.m_outMovePower = m_power;
	pMovement->m_walkerActions.m_outMoveYaw = m_yaw;

	if(pMovement->m_walkerActions.m_outMovePower>0.f)
	{
		pMovement->m_pVehicle->NeedsUpdate(IVehicle::eVUF_AwakePhysics);
	}
}

//------------------------------------------------------------------------
void CNetworkMovementWalker::Serialize(TSerialize ser, EEntityAspects aspects)
{
  if (ser.GetSerializationTarget()==eST_Network && aspects&(CONTROLLED_ASPECT|CVehicleMovementWalker::ASPECT_PINGER_INPUT_CLIENT))
  {
		NET_PROFILE_SCOPE("NetMovementWalker", ser.IsReading());
		ser.Value("power", m_power, 'vPed');
		ser.Value("yaw", m_yaw, 'hAng');
	}
}

bool SWalkerActions::UpdateFromActionInputs()
{
	const float prevYaw = m_outMoveYaw;
	const float prevPower = m_outMovePower;
	const float strafe = m_actionStrafeLeft+m_actionStrafeRight;

	if( (fabs_tpl(strafe)+fabs_tpl(m_actionForwardBack)) > 0.0f )
	{
		const float powSqr = (strafe*strafe)+(m_actionForwardBack*m_actionForwardBack);
		if(powSqr>=1.0f)
		{
			m_outMovePower = 1.f;
		}
		else
		{
			const float inputVal = sqrt_fast_tpl(powSqr);
			m_outMovePower = (float)__fsel(inputVal-m_inputDeadZone,__fsel(inputVal-m_inputFullZone,1.f,((inputVal-m_inputDeadZone)*m_inputScalar)+m_inputMinValue),0.f);
			if(m_outMovePower==0.f)
			{
				m_outMoveYaw = 0.f;
				return (prevYaw!=m_outMoveYaw || prevPower!=m_outMovePower);
			}
		}
		m_outMoveYaw = gEnv->pRenderer->GetCamera().GetAngles().x + atan2_tpl(strafe,m_actionForwardBack);
	}
	else
	{
		m_outMovePower = m_outMoveYaw = 0.f;
	}

	return (prevYaw!=m_outMoveYaw || prevPower!=m_outMovePower);
}



DEFINE_VEHICLEOBJECT(CVehicleMovementWalker);


