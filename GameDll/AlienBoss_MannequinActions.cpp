#include "StdAfx.h"
#include "AlienBoss_MannequinActions.h"

#include <IRenderAuxGeom.h>
#include <ICryAnimation.h>

#include "GameConstantCVars.h"

#define MOVEMENT_IDLE_VARIATION_TIMEOUT	12.0f
#define MOVEMENT_IDLE_LOOPBREAK_CYCLES_MIN 3
#define MOVEMENT_IDLE_LOOPBREAK_CYCLES_MAX 5

namespace
{
	void FilterCollisionWithPlayers( IEntity& entity, const bool enableFilter )
	{
		IPhysicalEntity* pPhysicalEntity = entity.GetPhysics();
		if (pPhysicalEntity != NULL)
		{
			pe_params_part partParams;
			if(enableFilter)
			{
				partParams.flagsAND = ~geom_colltype_player;
			}
			else
			{
				partParams.flagsOR = geom_colltype_player;
			}

			pPhysicalEntity->SetParams( &partParams );
		}
	}

};

CAlienBossMovementAction::CAlienBossMovementAction( const SAlienBossMovementConfig& configSettings, const CAlienBossMovementAction::SFollowTarget& targetInfo )
	: TBase(ABP_Movement, FRAGMENT_ID_INVALID, TAG_STATE_EMPTY, IAction::NoAutoBlendOut|IAction::Interruptable)
	, m_configSettings(configSettings)
	, m_lookAtHelper(targetInfo.m_targetLocation)
	, m_targetInfo(targetInfo)
	, m_currentTurnSpeed(0.0f)
	, m_idleVariationTimeOut(MOVEMENT_IDLE_VARIATION_TIMEOUT)
{
	m_cyclesToIdleBreak = Random(MOVEMENT_IDLE_LOOPBREAK_CYCLES_MIN) + (MOVEMENT_IDLE_LOOPBREAK_CYCLES_MAX - MOVEMENT_IDLE_LOOPBREAK_CYCLES_MIN);
}

void CAlienBossMovementAction::OnInitialise()
{
	Crc32Gen* pCrcGen = gEnv->pSystem->GetCrc32Gen();

	m_paramTurnSpeedCrc = pCrcGen->GetCRC32Lowercase( "rotationSpeed" );
	m_paramTiltFwdCrc   = pCrcGen->GetCRC32Lowercase( "tiltSpeedForward" );
	m_paramTiltBwdCrc   = pCrcGen->GetCRC32Lowercase( "tiltSpeedBackward" );

	CMannequinUserParamsManager& mannequinUserParams = g_pGame->GetIGameFramework()->GetMannequinInterface().GetMannequinUserParamsManager();

	m_pMannequinParams = mannequinUserParams.FindOrCreateParams<SMannequinAlienBossParams>(m_context->controllerDef);
	CRY_ASSERT(m_pMannequinParams);

	const SMannequinAlienBossParams::FragmentIDs& fragmentIDs = m_pMannequinParams->fragmentIDs;

	m_movementFragmentIDs[Combat] = fragmentIDs.Motion_Combat;
	CRY_ASSERT(m_movementFragmentIDs[Combat] != FRAGMENT_ID_INVALID);

	m_moveState = Combat;
	m_fragmentID = m_movementFragmentIDs[m_moveState];
}

void CAlienBossMovementAction::Enter()
{
	TBase::Enter();

	m_lookAtHelper.UpdateLookAtTargetParam( *this );
}

void CAlienBossMovementAction::Exit()
{
	TBase::Exit();

	GetContext().state.Set(m_pMannequinParams->tagIDs.IdleBreak, false);
}

IAction::EStatus CAlienBossMovementAction::Update(float frameTime)
{
	const EStatus retValue = TBase::Update(frameTime);

	UpdateOrientation( frameTime );

	m_lookAtHelper.UpdateLookAtTargetParam( *this );

	const CAnimation *pRootAnim = GetRootScope().GetTopAnim(0);
	if (pRootAnim)
	{
		if(pRootAnim->GetCurrentSegmentNormalizedTime() > 0.95f)
		{
			assert(m_cyclesToIdleBreak > 0);

			const uint32 cyclesToBreak = m_cyclesToIdleBreak - 1;

			// Push and clear the 'break' tag after a few loop cycles
			const bool pushIdleBreak = ((cyclesToBreak == 0) && (m_idleBreaksEnabled));
			GetContext().state.Set(m_pMannequinParams->tagIDs.IdleBreak, pushIdleBreak);
			UpdateFragmentVariation( true );

			m_cyclesToIdleBreak = (cyclesToBreak > 0) ? cyclesToBreak : 
				                                          Random(MOVEMENT_IDLE_LOOPBREAK_CYCLES_MIN) + (MOVEMENT_IDLE_LOOPBREAK_CYCLES_MAX - MOVEMENT_IDLE_LOOPBREAK_CYCLES_MIN);
		}
	}

#if ALIEN_BOSS_DEBUG_ENABLED
	DebugDraw();
#endif

	return retValue;
}

void CAlienBossMovementAction::OnSequenceFinished(int layer, uint32 scopeID)
{
	TBase::OnSequenceFinished(layer, scopeID);

	if (GetRootScope().GetID() == scopeID && layer == 0)
	{
		m_fragmentVariationHelper.OnFragmentEnd();
	}
}

void CAlienBossMovementAction::UpdateOrientation( const float frameTime )
{
	const float TURN_SPEED_MAX = m_configSettings.m_turnSpeed;
	const float TURN_ACCEL = m_configSettings.m_turnAcceleration;
	const float TURN_DECEL = m_configSettings.m_turnDeceleration;
	
	const float deviationAngle = m_configSettings.m_minDeviationAngle;

	const float signedAngle = m_targetInfo.m_targetDeviation;
	const float unsignedAngle = fabsf(signedAngle);

	// Angle deviation thresholding
	const float minAngle = (m_currentTurnSpeed > FLT_EPSILON) ?  deviationAngle * 0.65f : deviationAngle;
	if (unsignedAngle < minAngle)
	{
		m_deviatedOrientationTime.SetValue(0); 
	}
	else if (m_deviatedOrientationTime.GetValue() == 0)
	{
		m_deviatedOrientationTime = gEnv->pTimer->GetFrameStartTime();
	}

	const CTimeValue deviatedOrientationDuration = (m_deviatedOrientationTime.GetValue() != 0) ? (gEnv->pTimer->GetFrameStartTime() - m_deviatedOrientationTime) : 0.0f;

	const bool doTurn = (deviatedOrientationDuration.GetSeconds() >= m_configSettings.m_deviationTimeThreshold);
	const float turnSpeed = doTurn ? min( m_currentTurnSpeed + (TURN_ACCEL * frameTime), TURN_SPEED_MAX ) : max( m_currentTurnSpeed + (TURN_DECEL * frameTime * 0.75f), 0.0f);
	
	m_currentTurnSpeed = turnSpeed;

	const float movementSign = (signedAngle < 0.0f) ? -1.0f : 1.0f;

	if (turnSpeed > FLT_EPSILON)
	{
		QuatT relativeMovement( Quat::CreateRotationZ( m_currentTurnSpeed * frameTime * movementSign ), ZERO );

		QuatT newWorldLocation = QuatT(GetRootScope().GetEntity().GetWorldTM()) * relativeMovement;
		newWorldLocation.q.Normalize();

		GetRootScope().GetEntity().SetWorldTM( Matrix34(newWorldLocation) );
	}

	SetParam( m_paramTurnSpeedCrc, max( 0.0f, m_currentTurnSpeed / TURN_SPEED_MAX ) );
	SetParam( m_paramTiltFwdCrc, max( 0.0f, (-movementSign * m_currentTurnSpeed) / TURN_SPEED_MAX ) );
	SetParam( m_paramTiltBwdCrc, max( 0.0f, (movementSign * m_currentTurnSpeed) / TURN_SPEED_MAX ) );
}

void CAlienBossMovementAction::UpdateFragmentVariation( const bool forceUpdate )
{
	mannequin::UpdateFragmentVariation(this, &m_fragmentVariationHelper, m_movementFragmentIDs[m_moveState], GetFragTagState(), forceUpdate);
}

#if ALIEN_BOSS_DEBUG_ENABLED

#include "GameConstantCVars.h"

void CAlienBossMovementAction::DebugDraw()
{
	if (GetGameConstCVar(g_SystemXDebug_Movement) == 0)
		return;

	const Vec3 debugLocation = m_targetInfo.m_targetLocation.t + (Vec3Constants<float>::fVec3_OneZ * 2.25f) + (m_targetInfo.m_targetLocation.q.GetColumn1() * 2.5f);
	
	gEnv->pRenderer->GetIRenderAuxGeom()->DrawSphere( debugLocation , 0.2f, Col_SlateBlue );
	
	gEnv->pRenderer->DrawLabel( debugLocation, 2.0f, "Deviation %.2f - [%.2f , %.2f]", 
		RAD2DEG(m_targetInfo.m_targetDeviation), RAD2DEG(-m_configSettings.m_minDeviationAngle), RAD2DEG(m_configSettings.m_minDeviationAngle));

}

#endif

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

#define DRILLHEAD_SPIN_TIMEOUT_MIN	4.0f
#define DRILLHEAD_SPIN_TIMEOUT_MAX	6.0f

#define DRILLHEAD_SPIN_TIMEOUT_PROBABILITY_THRESHOLD 0.7f

CAlienBossDrillHeadAction::CAlienBossDrillHeadAction( const EAlienBossDrillHead headID, const EAlienBossDrillHeadMannequinState initialState )
	: TBase(ABP_StandardAction, FRAGMENT_ID_INVALID, TAG_STATE_EMPTY, IAction::NoAutoBlendOut|IAction::Interruptable)
	, m_drillHeadID(headID)
	, m_drillHeadTagID(TAG_ID_INVALID)
	, m_firemodeTagID(TAG_ID_INVALID)
	, m_state(initialState)
	, m_spinProbability(0.0f)
	, m_spinTimeout(DRILLHEAD_SPIN_TIMEOUT_MIN)
	, m_weakSpotWeight(0.0f)
	, m_weakSpotTargetWeight(0.0f)
	, m_currentFireMode(0)
	, m_paramDrillHeadWeakspotWeight(0)
{

}

void CAlienBossDrillHeadAction::OnInitialise()
{
	m_paramDrillHeadWeakspotWeight  = gEnv->pSystem->GetCrc32Gen()->GetCRC32Lowercase( "drillHeadWeakspotWeight" );

	CMannequinUserParamsManager& mannequinUserParams = g_pGame->GetIGameFramework()->GetMannequinInterface().GetMannequinUserParamsManager();

	m_pMannequinParams = mannequinUserParams.FindOrCreateParams<SMannequinAlienBossParams>(m_context->controllerDef);

	Goto( m_state, false );

	const CTagDefinition* pTagDefinition = m_context->controllerDef.GetFragmentTagDef( m_fragmentID );
	if (pTagDefinition != NULL)
	{
		pTagDefinition->Set(m_fragTags, m_drillHeadTagID, true);
		pTagDefinition->Set(m_fragTags, m_firemodeTagID, true);
	}
}

IAction::EStatus CAlienBossDrillHeadAction::Update( float frameTime )
{
	if ((m_state == eDrillHeadState_Idle) || (m_state == eDrillHeadState_IdleDamaged))
	{
		const float newTimeOut = m_spinTimeout - frameTime;
		m_spinTimeout = newTimeOut;
		if (newTimeOut <= 0.0f)
		{
			TryToSpin();
		}
	}

	UpdateWeakSpotWeight( frameTime );

	return TBase::Update( frameTime );
}

IAction::EStatus CAlienBossDrillHeadAction::UpdatePending( float frameTime )
{
	UpdateWeakSpotWeight( frameTime );

	return TBase::UpdatePending( frameTime );
}

void CAlienBossDrillHeadAction::Exit()
{
	TopDrillHeadCoolingDown( false );

	TBase::Exit();
}

#define  SET_DRILLHEAD_FRAGMENTANDTAGIDs( ) \
	const TagID drillHeadLookUpTable[eDrillHead_Count] = { fragment.fragmentTagIDs.left, fragment.fragmentTagIDs.right, fragment.fragmentTagIDs.up }; \
	const TagID firemodeLookUpTable[SAlienBossWeaponConfig::MaxFireModes] = { fragment.fragmentTagIDs.machinegun, fragment.fragmentTagIDs.lightningbolt, fragment.fragmentTagIDs.plasma }; \
	assert( m_drillHeadID < eDrillHead_Count ); \
	m_fragmentID = fragment.fragmentID; \
	m_drillHeadTagID = drillHeadLookUpTable[m_drillHeadID]; \
  m_firemodeTagID = firemodeLookUpTable[m_currentFireMode];

void CAlienBossDrillHeadAction::Goto( const EAlienBossDrillHeadMannequinState state, const bool refreshFragment )
{
	m_state = state;

	switch( state )
	{
	case eDrillHeadState_Idle:
	case eDrillHeadState_IdleDamaged:
		{
			const SMannequinAlienBossParams::Fragments::SDrillHead_Idle& fragment = m_pMannequinParams->fragments.DrillHead_Idle;
			SET_DRILLHEAD_FRAGMENTANDTAGIDs( );

			if(refreshFragment)
			{
				m_spinTimeout = Random(DRILLHEAD_SPIN_TIMEOUT_MIN, DRILLHEAD_SPIN_TIMEOUT_MAX);
			}
		}
		break;

	case eDrillHeadState_Fire:
		{
			const SMannequinAlienBossParams::Fragments::SDrillHead_Fire& fragment = m_pMannequinParams->fragments.DrillHead_Fire;
			SET_DRILLHEAD_FRAGMENTANDTAGIDs( );

		}
		break;
	}

	if (refreshFragment)
	{
		const CTagDefinition *pFragTagDef = GetRootScope().GetContext().controllerDef.GetFragmentTagDef(m_fragmentID);
		if (pFragTagDef != NULL)
		{
			pFragTagDef->Set(m_fragTags, m_drillHeadTagID, true);
			pFragTagDef->Set(m_fragTags, m_firemodeTagID, true);
		}

		SetFragment( m_fragmentID, m_fragTags );
	}
}

void CAlienBossDrillHeadAction::RequestCoolDownWeight( const float weight )
{
	m_weakSpotTargetWeight = clamp_tpl(weight, 0.0f, 1.0f);

	const bool topDrillCoolingDown = (m_weakSpotTargetWeight > 0.001f);
	TopDrillHeadCoolingDown( topDrillCoolingDown );
}

void CAlienBossDrillHeadAction::SetFiremode( const uint32 fireMode )
{
	m_currentFireMode = CLAMP(fireMode, 0, (SAlienBossWeaponConfig::MaxFireModes - 1));
}

void CAlienBossDrillHeadAction::TryToSpin()
{
	const float spinProbability = Random(m_spinProbability, 1.0f);
	const bool spinNow = (spinProbability > DRILLHEAD_SPIN_TIMEOUT_PROBABILITY_THRESHOLD);
	if (spinNow)
	{
		m_spinProbability = 0.0f;
		m_spinTimeout = Random(DRILLHEAD_SPIN_TIMEOUT_MIN, DRILLHEAD_SPIN_TIMEOUT_MAX);
		
		bool updateFragment = false;
		if(m_state == eDrillHeadState_Idle)
		{
			const SMannequinAlienBossParams::Fragments::SDrillHead_SpinIdle& fragment = m_pMannequinParams->fragments.DrillHead_SpinIdle;
			SET_DRILLHEAD_FRAGMENTANDTAGIDs( );

			updateFragment = true;
		}
		else if (m_state == eDrillHeadState_IdleDamaged)
		{
			const SMannequinAlienBossParams::Fragments::SDrillHead_SpinDamaged& fragment = m_pMannequinParams->fragments.DrillHead_SpinDamaged;
			SET_DRILLHEAD_FRAGMENTANDTAGIDs( );

			updateFragment = true;
		}

		if(updateFragment)
		{
			const CTagDefinition *pFragTagDef = GetRootScope().GetContext().controllerDef.GetFragmentTagDef(m_fragmentID);
			if (pFragTagDef != NULL)
			{
				pFragTagDef->Set(m_fragTags, m_drillHeadTagID, true);
				pFragTagDef->Set(m_fragTags, m_firemodeTagID, true);
			}

			SetFragment( m_fragmentID, m_fragTags );
		}
	}
	else
	{
		m_spinProbability = spinProbability;
		m_spinTimeout = Random(DRILLHEAD_SPIN_TIMEOUT_MIN, DRILLHEAD_SPIN_TIMEOUT_MAX);
	}
}

void CAlienBossDrillHeadAction::TopDrillHeadCoolingDown( const bool enable )
{
	if(m_drillHeadID == eDrillHead_Upper)
	{
		GetContext().state.Set( m_pMannequinParams->tagIDs.TopDrillCoolingDown, enable );
	}
}

void CAlienBossDrillHeadAction::UpdateWeakSpotWeight( const float frameTime )
{
	const float newWeakSpotWeight = (float)__fsel(m_weakSpotWeight - m_weakSpotTargetWeight, 
		max(m_weakSpotWeight - (2.75f * frameTime), m_weakSpotTargetWeight),
		min(m_weakSpotWeight + (2.75f * frameTime), m_weakSpotTargetWeight));

	m_weakSpotWeight = newWeakSpotWeight;

	SetParam( m_paramDrillHeadWeakspotWeight, newWeakSpotWeight );
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

CAlienBossDrillHeadDamaged::CAlienBossDrillHeadDamaged( const EAlienBossDrillHead headID )
	: TBase(ABP_HitReaction, FRAGMENT_ID_INVALID, TAG_STATE_EMPTY)
	, m_drillHeadID(headID)
{

}

void CAlienBossDrillHeadDamaged::OnInitialise()
{
	CMannequinUserParamsManager& mannequinUserParams = g_pGame->GetIGameFramework()->GetMannequinInterface().GetMannequinUserParamsManager();

	const SMannequinAlienBossParams* pMannequinParams = mannequinUserParams.FindOrCreateParams<SMannequinAlienBossParams>(m_context->controllerDef);
	const SMannequinAlienBossParams::Fragments::SDrillHead_WeakspotDamaged& damageReaction = pMannequinParams->fragments.DrillHead_WeakspotDamaged;

	m_fragmentID = pMannequinParams->fragmentIDs.DrillHead_WeakspotDamaged;

	const TagID lookUpTable[eDrillHead_Count] = { damageReaction.fragmentTagIDs.left, damageReaction.fragmentTagIDs.right, damageReaction.fragmentTagIDs.up };
	const CTagDefinition* pTagDefinition = m_context->controllerDef.GetFragmentTagDef( m_fragmentID );
	if (pTagDefinition != NULL)
	{
		pTagDefinition->Set(m_fragTags, lookUpTable[m_drillHeadID], true);
	}
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

CAlienBossHitReaction::CAlienBossHitReaction( const FinishCallback& finishCallback )
	: TBase(ABP_HitReaction, FRAGMENT_ID_INVALID, TAG_STATE_EMPTY)
	, m_finishCallback(finishCallback)
{
	
}

void CAlienBossHitReaction::OnInitialise()
{
	CMannequinUserParamsManager& mannequinUserParams = g_pGame->GetIGameFramework()->GetMannequinInterface().GetMannequinUserParamsManager();

	const SMannequinAlienBossParams* pMannequinParams = mannequinUserParams.FindOrCreateParams<SMannequinAlienBossParams>(m_context->controllerDef);

	m_fragmentID = pMannequinParams->fragmentIDs.Damage_Reaction;
}

void CAlienBossHitReaction::Exit()
{
	assert(m_finishCallback != (Functor0)NULL);
	m_finishCallback();

	TBase::Exit();
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

CAlienBossPingAction::CAlienBossPingAction( const PingCallback& pingCallback )
	: TBase(ABP_UrgentAction, FRAGMENT_ID_INVALID, TAG_STATE_EMPTY)
	, m_pingCallback(pingCallback)
	, m_actionDone(false)
{

}

void CAlienBossPingAction::OnInitialise()
{
	CMannequinUserParamsManager& mannequinUserParams = g_pGame->GetIGameFramework()->GetMannequinInterface().GetMannequinUserParamsManager();

	const SMannequinAlienBossParams* pParams = mannequinUserParams.FindOrCreateParams<SMannequinAlienBossParams>(m_context->controllerDef);
	CRY_ASSERT(pParams != NULL);

	m_fragmentID = pParams->fragmentIDs.Ping;
}

void CAlienBossPingAction::Exit()
{
	TBase::Exit();

	m_actionDone = true;
}

void CAlienBossPingAction::OnAnimationEvent( ICharacterInstance *pCharacter, const AnimEventInstance &event )
{
	assert(pCharacter != NULL);

	if (strcmp(event.m_EventName, "ping") == 0)
	{
		Vec3 localOffset(ZERO);
		if ((event.m_BonePathName != NULL) && (event.m_BonePathName[0]))
		{
			const int16 jointID = pCharacter->GetIDefaultSkeleton().GetJointIDByName( event.m_BonePathName );
			localOffset = (jointID >= 0) ? pCharacter->GetISkeletonPose()->GetAbsJointByID( jointID ).t : ZERO;
		}

		assert(m_pingCallback != (PingCallback)NULL);

		m_pingCallback( GetRootScope().GetEntity().GetWorldTM().TransformPoint( localOffset ) );
	}
}

void CAlienBossPingAction::OnSequenceFinished( int layer, uint32 scopeID )
{
	TBase::OnSequenceFinished( layer, scopeID );
	if (GetRootScope().GetID() == scopeID)
	{
		m_actionDone = true;
	}
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

void CAlienBossScriptedAction::OnInitialise()
{
	CMannequinUserParamsManager& mannequinUserParams = g_pGame->GetIGameFramework()->GetMannequinInterface().GetMannequinUserParamsManager();

	const SMannequinAlienBossParams* pParams = mannequinUserParams.FindOrCreateParams<SMannequinAlienBossParams>(m_context->controllerDef);
	CRY_ASSERT(pParams != NULL);

	if (m_scriptedAction == eSA_WaitingForPlayer)
	{
		m_fragmentID = pParams->fragmentIDs.PreCombat_Waiting;
	}
	else if (m_scriptedAction == eSA_CombatStarts)
	{
		m_fragmentID = pParams->fragmentIDs.PreCombat_Start;
	}
	else if(m_scriptedAction == eSA_ReturnToCombat)
	{
		m_fragmentID = pParams->fragmentIDs.PreCombat_Return;
	}
	else if(m_scriptedAction == eSA_Taunt)
	{
		m_fragmentID = pParams->fragmentIDs.Taunt;
	}
}

void CAlienBossScriptedAction::Enter()
{
	TBase::Enter();

	FilterCollisionWithPlayers( GetRootScope().GetEntity(), true );

	if(NeedsLookAtTargetUpdate())
	{
		m_lookAtHelper.UpdateLookAtTargetParam( *this );
	}
}

void CAlienBossScriptedAction::Exit()
{
	TBase::Exit();

	FilterCollisionWithPlayers( GetRootScope().GetEntity(), false );

	if (m_actionEndCallback)
	{
		m_actionEndCallback();
	}
}

IAction::EStatus CAlienBossScriptedAction::Update( float frameTime )
{
	if(NeedsLookAtTargetUpdate())
	{
		m_lookAtHelper.UpdateLookAtTargetParam( *this );
	}

	return TBase::Update( frameTime );
}

void CAlienBossScriptedAction::OnSequenceFinished( int layer, uint32 scopeID )
{
	if ( GetRootScope().GetID() == scopeID && layer == 0 )
	{
		if (m_actionEndCallback)
		{
			m_actionEndCallback();
			m_actionEndCallback = NULL;
		}
	}
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

void CAlienBossHeadDetailAction::OnInitialise()
{
	CMannequinUserParamsManager& mannequinUserParams = g_pGame->GetIGameFramework()->GetMannequinInterface().GetMannequinUserParamsManager();

	const SMannequinAlienBossParams* pMannequinParams = mannequinUserParams.FindOrCreateParams<SMannequinAlienBossParams>(m_context->controllerDef);

	if (m_type == Breathing)
	{
		m_fragmentID = pMannequinParams->fragmentIDs.Detail_Breathing;
	}
	else if (m_type == Mouth)
	{
		m_fragmentID = pMannequinParams->fragmentIDs.Detail_Mouth;
	}
	else
	{
		CRY_ASSERT(0);
	}
}

IAction::EStatus CAlienBossHeadDetailAction::Update( float frameTime )
{
	if ((m_detailActive == false) && (m_paused == false))
	{
		const float newDetailTimeOut = m_nextDetailTimeOut - frameTime;
		m_nextDetailTimeOut = newDetailTimeOut;
		if (newDetailTimeOut <= 0.0f)
		{
			mannequin::UpdateFragmentVariation( this, &m_fragmentVariationHelper, m_fragmentID, GetFragTagState(), true );

			m_detailActive = true;
		}
	}

	return TBase::Update( frameTime );
}

void CAlienBossHeadDetailAction::OnSequenceFinished( int layer, uint32 scopeID )
{
	if (GetRootScope().GetID() == scopeID)
	{
		m_detailActive = false;
		m_nextDetailTimeOut = Random(m_minDelay, m_maxDelay);
	}
}

//////////////////////////////////////////////////////////////////////////

void CAlienBossPlayerFightAction::OnInitialise()
{
	CMannequinUserParamsManager& mannequinUserParams = g_pGame->GetIGameFramework()->GetMannequinInterface().GetMannequinUserParamsManager();
	m_pMannequinParams = mannequinUserParams.FindOrCreateParams<SMannequinAlienBossParams>(m_context->controllerDef);

	m_fragmentID = m_pMannequinParams->fragmentIDs.PlayerFight_Start;
}

void CAlienBossPlayerFightAction::Enter()
{
	TBase::Enter();

	FilterCollisionWithPlayers( GetRootScope().GetEntity(), true );

	m_lookAtHelper.UpdateLookAtTargetParam( *this );
}

void CAlienBossPlayerFightAction::Exit()
{
	FilterCollisionWithPlayers( GetRootScope().GetEntity(), false );

	TBase::Exit();
}

IAction::EStatus CAlienBossPlayerFightAction::Update( float frameTime )
{	
	float currentFightProgress, currentFightProgressInv;
	m_fightProgression.UpdateAnimationParams( frameTime, &currentFightProgress, &currentFightProgressInv );
	SetParam( "fightProgress", currentFightProgress );
	SetParam( "fightProgressInv", currentFightProgressInv );

	if (m_playerSucceeded)
	{
		m_fragmentDurationTimeOut -= min(frameTime, m_fragmentDurationTimeOut);
		m_slaveExitTimeOut -= min(frameTime, m_slaveExitTimeOut);
		m_waitingToReturn = (m_fragmentDurationTimeOut <= 0.0f);
	}

	const Vec3 customOffset = Vec3(0.0f, -5.0f, 0.0f);
	m_lookAtHelper.UpdateLookAtTargetParam( *this, customOffset );

	return TBase::Update( frameTime );
}

void CAlienBossPlayerFightAction::OnFragmentStarted()
{
	TBase::OnFragmentStarted();

	m_fragmentDurationTimeOut = GetRootScope().GetFragmentDuration();
}

void CAlienBossPlayerFightAction::OnFightStarted()
{
	//m_fragmentID = m_pMannequinParams->fragmentIDs.PlayerFight_Start;

	//SetFragment(m_fragmentID, m_fragTags);
}

void CAlienBossPlayerFightAction::OnPlayerSucceeded()
{
 	m_fragmentID = m_pMannequinParams->fragmentIDs.PlayerFight_Succeeded;

	SetFragment(m_fragmentID, m_fragTags);

	m_playerSucceeded = true;
	m_slaveExitTimeOut = 1.35f;

	if(m_playerSucceededCallback)
	{
		m_playerSucceededCallback();
	}
}

void CAlienBossPlayerFightAction::OnPlayerFailed()
{
	//m_fragmentID = m_pMannequinParams->fragmentIDs.PlayerFight_Failed;

	//SetFragment(m_fragmentID, m_fragTags);

	m_playerFailed = true;
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

namespace 
{
	void DebugAttackArea( IEntity& entity, ICharacterInstance* pCharacterInstance, const char* referenceBone, const Vec3& offset, const float areaRadius )
	{
		const int16 jointID = pCharacterInstance->GetIDefaultSkeleton().GetJointIDByName( referenceBone );
		const Vec3 localOffset = (jointID >= 0) ? pCharacterInstance->GetISkeletonPose()->GetAbsJointByID( jointID ).t : ZERO;

		const Vec3 worldPosition = entity.GetWorldTM().TransformPoint( localOffset ) + offset;
		const Vec3 radius(areaRadius);
		const Vec3 minPos = worldPosition - radius;
		const Vec3 maxPos = worldPosition + radius;

		AABB box(minPos, maxPos);

		gEnv->pRenderer->GetIRenderAuxGeom()->DrawAABB( box, false, Col_Red, eBBD_Faceted );
	}
}

CAlienBossStompAction::CAlienBossStompAction( const QuatT& targetLocation, const StompCallback& stompCallback, const bool outerRing )
	: TBase(ABP_UrgentAction, FRAGMENT_ID_INVALID, TAG_STATE_EMPTY)
	, m_stompCallback(stompCallback)
	, m_lookAtHelper(targetLocation)
	, m_targetDeviationCompensation(DEG2RAD(-16.0f))
	, m_outerRingStomp(outerRing)
	, m_followTarget(true)
	, m_actionDone(false)
{

}

void CAlienBossStompAction::OnInitialise()
{
	CMannequinUserParamsManager& mannequinUserParams = g_pGame->GetIGameFramework()->GetMannequinInterface().GetMannequinUserParamsManager();

	const SMannequinAlienBossParams* pParams = mannequinUserParams.FindOrCreateParams<SMannequinAlienBossParams>(m_context->controllerDef);
	CRY_ASSERT(pParams != NULL);

	m_fragmentID = m_outerRingStomp ? pParams->fragmentIDs.Melee_Stomp_Outerring : pParams->fragmentIDs.Melee_Stomp;
}

void CAlienBossStompAction::Enter()
{
	TBase::Enter();

	FilterCollisionWithPlayers( GetRootScope().GetEntity(), true );

	m_lookAtHelper.UpdateLookAtTargetParam( *this );
}

void CAlienBossStompAction::Exit()
{
	TBase::Exit();

	FilterCollisionWithPlayers( GetRootScope().GetEntity(), false );

	m_actionDone = true;
}

IAction::EStatus CAlienBossStompAction::Update( float frameTime )
{
	m_lookAtHelper.UpdateLookAtTargetParam( *this );

	if(GetGameConstCVar(g_SystemXDebug_MeleeAttacks))
	{
		DebugAttackArea( GetRootScope().GetEntity(), GetRootScope().GetCharInst(), "Def_faceplate_Lower03_JNT", ZERO, GetGameConstCVar(g_SystemX_Stomp_Radius) );
	}

	return TBase::Update( frameTime );
}

void CAlienBossStompAction::OnAnimationEvent( ICharacterInstance *pCharacter, const AnimEventInstance &event )
{
	assert(pCharacter != NULL);

	if (strcmp(event.m_EventName, "stopfollow") == 0)
	{
		m_followTarget = false;
	}
	if (strcmp(event.m_EventName, "startfollow") == 0)
	{
		m_followTarget = true;
		m_targetDeviationCompensation = DEG2RAD(6.0f);
	}
	else if (strcmp(event.m_EventName, "stomp") == 0)
	{
		Vec3 localOffset(ZERO);
		if ((event.m_BonePathName != NULL) && (event.m_BonePathName[0]))
		{
			const int16 jointID = pCharacter->GetIDefaultSkeleton().GetJointIDByName( event.m_BonePathName );
			localOffset = (jointID >= 0) ? pCharacter->GetISkeletonPose()->GetAbsJointByID( jointID ).t : ZERO;
		}

		assert (m_stompCallback != (StompCallback)NULL);

		m_stompCallback( GetRootScope().GetEntity().GetWorldTM().TransformPoint( localOffset ) );
	}
}

void CAlienBossStompAction::OnSequenceFinished( int layer, uint32 scopeID )
{
	TBase::OnSequenceFinished( layer, scopeID );

	if (GetRootScope().GetID() == scopeID)
	{
		m_actionDone = true;
	}
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

CAlienBossSweepAction::CAlienBossSweepAction( const QuatT& targetLocation, const ESide& sweepSide, const SweepCallback& sweepCallback, const SweepTickCallback& sweepTickCallback )
	: TBase(ABP_UrgentAction, FRAGMENT_ID_INVALID, TAG_STATE_EMPTY)
	, m_lookAtHelper(targetLocation)
	, m_sweepSide(sweepSide)
	, m_sweepCallback(sweepCallback)
	, m_sweepTickCallback(sweepTickCallback)
	, m_actionDone(false)
{

}

void CAlienBossSweepAction::OnInitialise()
{
	CMannequinUserParamsManager& mannequinUserParams = g_pGame->GetIGameFramework()->GetMannequinInterface().GetMannequinUserParamsManager();

	const SMannequinAlienBossParams* pParams = mannequinUserParams.FindOrCreateParams<SMannequinAlienBossParams>(m_context->controllerDef);
	CRY_ASSERT(pParams != NULL);

	m_fragmentID = pParams->fragmentIDs.Melee_Sweep;

	SetOptionIdx((uint32)m_sweepSide);
}

void CAlienBossSweepAction::Enter()
{
	TBase::Enter();

	FilterCollisionWithPlayers( GetRootScope().GetEntity(), true );

	m_lookAtHelper.UpdateLookAtTargetParam( *this );
}

void CAlienBossSweepAction::Exit()
{
	TBase::Exit();

	FilterCollisionWithPlayers( GetRootScope().GetEntity(), false );

	m_actionDone = true;
}

IAction::EStatus CAlienBossSweepAction::Update( float frameTime )
{
	m_lookAtHelper.UpdateLookAtTargetParam( *this );

	IEntity& alienBossEntity = GetRootScope().GetEntity();
	ICharacterInstance* pAlienBossCharacter = GetRootScope().GetCharInst();
	QuatT relativeAnimationMovement(ZERO, IDENTITY);
	if (pAlienBossCharacter)
	{
		relativeAnimationMovement = pAlienBossCharacter->GetISkeletonAnim()->GetRelMovement();
	}

	QuatT newWorldLocation = QuatT(alienBossEntity.GetWorldTM()) * relativeAnimationMovement;
	newWorldLocation.q.Normalize();

	alienBossEntity.SetWorldTM( Matrix34(newWorldLocation) );

	if(GetGameConstCVar(g_SystemXDebug_MeleeAttacks))
	{
		DebugAttackArea( GetRootScope().GetEntity(), GetRootScope().GetCharInst(), "Def_faceplate_Lower03_JNT", (Vec3Constants<float>::fVec3_OneZ * GetGameConstCVar(g_SystemX_Sweep_ZOffset)), GetGameConstCVar(g_SystemX_Sweep_Radius) );
	}

	return TBase::Update( frameTime );
}

void CAlienBossSweepAction::OnAnimationEvent( ICharacterInstance *pCharacter, const AnimEventInstance &event )
{
	assert(pCharacter != NULL);

	if (strcmp(event.m_EventName, "sweep") == 0)
	{
		// Only once
		if(m_sweepDone == false)
		{
			assert(m_sweepCallback != (SweepCallback)NULL);
			m_sweepCallback();

			m_sweepDone = true;
		}
	}
	else if(strcmp(event.m_EventName, "sweepTick") == 0)
	{
		Vec3 localOffset(ZERO);
		if ((event.m_BonePathName != NULL) && (event.m_BonePathName[0]))
		{
			const int16 jointID = pCharacter->GetIDefaultSkeleton().GetJointIDByName( event.m_BonePathName );
			localOffset = (jointID >= 0) ? pCharacter->GetISkeletonPose()->GetAbsJointByID( jointID ).t : ZERO;
		}

		assert(m_sweepTickCallback != (SweepTickCallback)NULL);
		m_sweepTickCallback( GetRootScope().GetEntity().GetWorldTM().TransformPoint( localOffset ) );
	}
}

void CAlienBossSweepAction::OnSequenceFinished( int layer, uint32 scopeID )
{
	TBase::OnSequenceFinished( layer, scopeID );

	if (GetRootScope().GetID() == scopeID)
	{
		m_actionDone = true;
	}
}