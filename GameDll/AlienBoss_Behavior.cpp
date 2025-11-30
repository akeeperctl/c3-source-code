/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2012.
-------------------------------------------------------------------------

Description: Crysis3 Alien final boss implementation

-------------------------------------------------------------------------
History:
- 29:06:2012: Created by Benito G.R.

*************************************************************************/

#include "StdAfx.h"
#include "AlienBoss.h"

#include "AlienBoss_MannequinActions.h"
#include "AlienBoss_DrillHead.h"

#include "EntityUtility/EntityScriptCalls.h"

#include "Player.h"
#include "PlayerStateEvents.h"

#include "PlayerVisTable.h"

#define IF_ALIENBOSS_ACTION_INSTALLED( action ) if( (action != NULL) && (action->GetStatus() == IAction::Installed) ) 

class CAlienBossBehavior
	: public CStateHierarchy< CAlienBoss >
{
	DECLARE_STATE_CLASS_BEGIN( CAlienBoss, CAlienBossBehavior )
	DECLARE_STATE_CLASS_ADD( CAlienBoss, Enabled )
	DECLARE_STATE_CLASS_ADD( CAlienBoss, Disabled )
	DECLARE_STATE_CLASS_ADD( CAlienBoss, WaitingForPlayerToEnterCombatArena )
	DECLARE_STATE_CLASS_ADD( CAlienBoss, Combat )
	DECLARE_STATE_CLASS_ADD( CAlienBoss, Ping )
	DECLARE_STATE_CLASS_ADD( CAlienBoss, Taunt )
	DECLARE_STATE_CLASS_ADD( CAlienBoss, InHitReaction )
	DECLARE_STATE_CLASS_ADD( CAlienBoss, StompAttack )
	DECLARE_STATE_CLASS_ADD( CAlienBoss, SweepAttack )
	DECLARE_STATE_CLASS_ADD( CAlienBoss, ButtonMashingSequence )
	DECLARE_STATE_CLASS_ADD( CAlienBoss, WaitingToReturnForNextStage )
	DECLARE_STATE_CLASS_END( CAlienBoss )

private:

	void InitInternalVariables();
	void ClearTurnVariables();

	void OrientateToTarget( CAlienBoss& alienBoss, const float frameTime, const float angleCompensation );
	
	CTimeValue m_deviatedOrientationTime;
	float      m_currentTurnSpeed;	

	// Combat actions
	_smart_ptr<CAlienBossMovementAction>	m_pMovementAction;
	_smart_ptr<CAlienBossHeadDetailAction>			m_pBreathDetailAction;
	_smart_ptr<CAlienBossHeadDetailAction>			m_pMouthDetailAction;

	// Ping
	_smart_ptr<CAlienBossPingAction>			m_pPingAction;

	// Player fight (Button mashing sequence)
	_smart_ptr<CAlienBossPlayerFightAction>			m_pPlayerFightAction;

	// Melee attacks
	_smart_ptr<CAlienBossStompAction>			m_pStompAction;
	_smart_ptr<CAlienBossSweepAction>			m_pSweepAction;
};

DEFINE_STATE_CLASS_BEGIN( CAlienBoss, CAlienBossBehavior, eAlienBossState_Behavior, Combat )
	DEFINE_STATE_CLASS_ADD( CAlienBoss, CAlienBossBehavior, Enabled, Root )
		DEFINE_STATE_CLASS_ADD( CAlienBoss, CAlienBossBehavior, Combat, Enabled )
		DEFINE_STATE_CLASS_ADD( CAlienBoss, CAlienBossBehavior, Ping, Enabled )
		DEFINE_STATE_CLASS_ADD( CAlienBoss, CAlienBossBehavior, Taunt, Enabled )
		DEFINE_STATE_CLASS_ADD( CAlienBoss, CAlienBossBehavior, InHitReaction, Enabled )
		DEFINE_STATE_CLASS_ADD( CAlienBoss, CAlienBossBehavior, StompAttack, Enabled )
		DEFINE_STATE_CLASS_ADD( CAlienBoss, CAlienBossBehavior, SweepAttack, Enabled )
		DEFINE_STATE_CLASS_ADD( CAlienBoss, CAlienBossBehavior, ButtonMashingSequence, Enabled )
	DEFINE_STATE_CLASS_ADD( CAlienBoss, CAlienBossBehavior, WaitingToReturnForNextStage, Root )
	DEFINE_STATE_CLASS_ADD( CAlienBoss, CAlienBossBehavior, WaitingForPlayerToEnterCombatArena, Root )
	DEFINE_STATE_CLASS_ADD( CAlienBoss, CAlienBossBehavior, Disabled, Root )
	DEFINE_STATE_CLASS_END( CAlienBoss, CAlienBossBehavior )

void CAlienBossBehavior::InitInternalVariables()
{
	m_pMovementAction.reset();
	m_pBreathDetailAction.reset();
	m_pMouthDetailAction.reset();
	m_pPingAction.reset();
	m_pPlayerFightAction.reset();
	m_pStompAction.reset();
	m_pSweepAction.reset();

	ClearTurnVariables();
}

void CAlienBossBehavior::ClearTurnVariables()
{
	m_deviatedOrientationTime.SetValue(0);
	m_currentTurnSpeed = 0.0f;
}

void CAlienBossBehavior::OrientateToTarget( CAlienBoss& alienBoss, const float frameTime, const float angleCompensation )
{
	const CAlienBoss::SParams& alienBossParams = alienBoss.GetParams();

	const float TURN_SPEED_MAX = alienBossParams.m_movement.m_turnSpeed;
	const float TURN_ACCEL = alienBossParams.m_movement.m_turnAcceleration;
	const float TURN_DECEL = alienBossParams.m_movement.m_turnDeceleration;

	const float signedAngle = alienBoss.GetTargetInfo().m_angleDeviation + angleCompensation;
	const float unsignedAngle = fabsf(signedAngle);

	// Angle deviation thresholding
	const float minAngle = (m_currentTurnSpeed > FLT_EPSILON) ?  alienBossParams.m_movement.m_minDeviationAngle * 0.65f : alienBossParams.m_movement.m_minDeviationAngle;
	if (unsignedAngle < minAngle)
	{
		m_deviatedOrientationTime.SetValue(0); 
	}
	else if (m_deviatedOrientationTime.GetValue() == 0)
	{
		m_deviatedOrientationTime = gEnv->pTimer->GetFrameStartTime();
	}

	const CTimeValue deviatedOrientationDuration = (m_deviatedOrientationTime.GetValue() != 0) ? (gEnv->pTimer->GetFrameStartTime() - m_deviatedOrientationTime) : 0.0f;

	const bool doTurn = (deviatedOrientationDuration.GetSeconds() >= alienBossParams.m_movement.m_deviationTimeThreshold);
	const float turnSpeed = doTurn ? min( m_currentTurnSpeed + (TURN_ACCEL * frameTime), TURN_SPEED_MAX ) : max( m_currentTurnSpeed + (TURN_DECEL * frameTime * 0.75f), 0.0f);

	m_currentTurnSpeed = turnSpeed;

	if (turnSpeed > FLT_EPSILON)
	{
		const float movementSign = (signedAngle < 0.0f) ? -1.0f : 1.0f;
		QuatT relativeMovement( Quat::CreateRotationZ( m_currentTurnSpeed * frameTime * movementSign ), ZERO );

		QuatT newWorldLocation = QuatT(alienBoss.GetEntity()->GetWorldTM()) * relativeMovement;
		newWorldLocation.q.Normalize();

		alienBoss.GetEntity()->SetWorldTM( Matrix34(newWorldLocation) );
	}
}

const CAlienBossBehavior::TStateIndex CAlienBossBehavior::Root( CAlienBoss& alienBoss, const SStateEvent& event )
{
	switch(event.GetEventId())
	{

	case STATE_EVENT_INIT:
		{
			InitInternalVariables();
		}
		break;

	}

	return State_Done;
}

const CAlienBossBehavior::TStateIndex CAlienBossBehavior::Enabled( CAlienBoss& alienBoss, const SStateEvent& event )
{
	switch(event.GetEventId())
	{
	case STATE_EVENT_ENTER:
		{
			assert (m_pMovementAction == NULL);
			assert (m_pBreathDetailAction == NULL);
			assert (m_pMouthDetailAction == NULL);

			IActionController* pAlienBossController = alienBoss.GetActionController();
			if (pAlienBossController != NULL)
			{
				const CAlienBoss::SParams& alienBossParams = alienBoss.GetParams();
				const CAlienBoss::SLocalPlayerInfo& alienBossTarget = alienBoss.GetTargetInfo();

				const CAlienBossMovementAction::SFollowTarget followTarget( alienBossTarget.m_location, alienBossTarget.m_angleDeviation );

				m_pMovementAction.reset( new CAlienBossMovementAction( alienBossParams.m_movement, followTarget ) );
				pAlienBossController->Queue( *m_pMovementAction );

				m_pBreathDetailAction.reset( new CAlienBossHeadDetailAction( CAlienBossHeadDetailAction::Breathing, 1.25f, 1.75f ) );
				pAlienBossController->Queue( *m_pBreathDetailAction );

				m_pMouthDetailAction.reset( new CAlienBossHeadDetailAction( CAlienBossHeadDetailAction::Mouth, 6.0f, 9.0f ) );
				pAlienBossController->Queue( *m_pMouthDetailAction );

				for(int i = 0; i < eDrillHead_Count; ++i)
				{
					alienBoss.GetDrillHead( EAlienBossDrillHead(i) ).StartMannequinActions();
				}
			}

			ICharacterInstance* pAlienCharacter = alienBoss.GetCharacterInstance();
			alienBoss.GetMaterialControl().PrepareResources( pAlienCharacter );

			alienBoss.SetFlag( CAlienBoss::eFlag_CanBeDamaged );
		}
		break;

	case STATE_EVENT_EXIT:
		{
			if (m_pMovementAction != NULL)
			{
				m_pMovementAction->ForceFinish();
				m_pMovementAction.reset();
			}

			if (m_pBreathDetailAction != NULL)
			{
				m_pBreathDetailAction->ForceFinish();
				m_pBreathDetailAction.reset();
			}

			if (m_pMouthDetailAction != NULL)
			{
				m_pMouthDetailAction->ForceFinish();
				m_pMouthDetailAction.reset();
			}

			for(int i = 0; i < eDrillHead_Count; ++i)
			{
				alienBoss.GetDrillHead( EAlienBossDrillHead(i) ).StopMannequinActions();
			}

			alienBoss.GetMaterialControl().FlushResources( alienBoss.GetCharacterInstance());
			alienBoss.ClearFlag( CAlienBoss::eFlag_CanBeDamaged );
			alienBoss.ClearFlag( CAlienBoss::eFlag_CoolingDown );
			alienBoss.ClearFlag( CAlienBoss::eFlag_WaitingForPlayerFight );
		}
		break;

	case STATE_EVENT_ALIENBOSS_DISABLE:
		{
			return State_Disabled;
		}
		break;

	case STATE_EVENT_ALIENBOSS_UPDATE:
		{
#if ALIEN_BOSS_DEBUG_ENABLED
			alienBoss.DebugDraw();

			for(int i = 0; i < eDrillHead_Count; ++i)
			{
				alienBoss.GetDrillHead( EAlienBossDrillHead(i) ).DebugDraw();
			}
#endif
			const bool canToggleIdleBreaks = !alienBoss.IsFlagSet( CAlienBoss::eFlag_WaitingForPlayerFight );
			if(canToggleIdleBreaks && (m_pMovementAction != NULL))
			{
				int drillHeadsFiring = 0;
				for(int i = 0; i < eDrillHead_Count; ++i)
				{
					drillHeadsFiring += alienBoss.GetDrillHead( EAlienBossDrillHead(i) ).IsFiring();
				}

				const int maxDrillHeadsFiringThreshold = 2;
				if(drillHeadsFiring >= maxDrillHeadsFiringThreshold)
				{
					m_pMovementAction->PauseIdleBreaks();
				}
				else
				{
					m_pMovementAction->ResumeIdleBreaks();
				}
			}
		}
		break;

	case  STATE_EVENT_ALIENBOSS_COOLDOWN:
		{
			const SAlienBossStateEventCoolDown& stateEventCoolDown = static_cast<const SAlienBossStateEventCoolDown&>(event);
			if(stateEventCoolDown.Enable())
			{
				alienBoss.GetMaterialControl().OnCoolDownStart();

				for(int i = 0; i < eDrillHead_Count; ++i)
				{
					alienBoss.GetDrillHead( EAlienBossDrillHead(i) ).OnCoolDownStart();
				}

				if(m_pBreathDetailAction != NULL)
				{
					m_pBreathDetailAction->PauseHeadDetail();
				}

				alienBoss.SetFlag( CAlienBoss::eFlag_CoolingDown );
			}
			else
			{
				alienBoss.GetMaterialControl().OnCoolDownEnd();

				for(int i = 0; i < eDrillHead_Count; ++i)
				{
					alienBoss.GetDrillHead( EAlienBossDrillHead(i) ).OnCoolDownEnd();
				}

				if(m_pBreathDetailAction != NULL)
				{
					m_pBreathDetailAction->ResumeHeadDetail();
				}

				alienBoss.ClearFlag( CAlienBoss::eFlag_CoolingDown );
			}
		}
		break;

	case STATE_EVENT_ALIENBOSS_DRILLHEAD_DAMAGED:
		{
			for(int i = 0; i < eDrillHead_Count; ++i)
			{
				alienBoss.GetDrillHead( EAlienBossDrillHead(i) ).OnCoolDownEnd();
			}
			alienBoss.ClearFlag( CAlienBoss::eFlag_CoolingDown );

			if(m_pBreathDetailAction != NULL)
			{
				m_pBreathDetailAction->ResumeHeadDetail();
			}

			if(m_pMovementAction != NULL)
			{
				m_pMovementAction->PauseIdleBreaks();
			}

			alienBoss.SetFlag( CAlienBoss::eFlag_WaitingForPlayerFight );
		}
		break;

	case STATE_EVENT_ALIENBOSS_PLAYERFIGHT_PREPARE:
		{
			if(m_pMovementAction != NULL)
			{
				m_pMovementAction->ResumeIdleBreaks();
			}

			alienBoss.ClearFlag( CAlienBoss::eFlag_WaitingForPlayerFight );

			return State_ButtonMashingSequence;
		}
		break;
	}
	
	return State_Continue;
}

const CAlienBossBehavior::TStateIndex CAlienBossBehavior::Disabled( CAlienBoss& alienBoss, const SStateEvent& event )
{
	switch(event.GetEventId())
	{
	
	case STATE_EVENT_ENTER:
		{
			alienBoss.GetEntity()->Hide( true );
		}
		break;

	case STATE_EVENT_EXIT:
		{
			alienBoss.GetEntity()->Hide( false );
		}
		break;

	case STATE_EVENT_ALIENBOSS_ENABLE:
		{
			return State_WaitingForPlayerToEnterCombatArena;
		}
		break;
	
	}

	return State_Continue;
}

const CAlienBossBehavior::TStateIndex CAlienBossBehavior::WaitingForPlayerToEnterCombatArena( CAlienBoss& alienBoss, const SStateEvent& event )
{
	switch(event.GetEventId())
	{
	case STATE_EVENT_ENTER:
		{
			IActionController* pActionController = alienBoss.GetActionController();
			if (pActionController != NULL)
			{
				CAlienBossScriptedAction*	pScriptedAction = new CAlienBossScriptedAction( CAlienBossScriptedAction::eSA_WaitingForPlayer, alienBoss.GetTargetInfo().m_location );
				pActionController->Queue( *pScriptedAction );
			}
		}
		break;

	case STATE_EVENT_EXIT:
		{
			ClearTurnVariables();
		}
		break;

	case STATE_EVENT_ALIENBOSS_SEQUENCE_TO_COMBAT:
		{
			const SAlienBossStateEventIntroSequence& introSequenceEvent = static_cast<const SAlienBossStateEventIntroSequence&>(event);

			if (introSequenceEvent.SkipIntro())
			{
				CRY_ASSERT(gEnv->IsEditor());

				IActionController* pActionController = alienBoss.GetActionController();
				if (pActionController != NULL)
				{
					pActionController->Reset();
				}

				EntityScripts::CallScriptFunction( alienBoss.GetEntity(), alienBoss.GetEntity()->GetScriptTable(), "OnIntroSequenceFinished" );

				return State_Combat;
			}
			else
			{
				IActionController* pActionController = alienBoss.GetActionController();
				if (pActionController != NULL)
				{
					CAlienBossScriptedAction*	pScriptedAction = new CAlienBossScriptedAction( CAlienBossScriptedAction::eSA_CombatStarts, alienBoss.GetTargetInfo().m_location, functor(alienBoss, &CAlienBoss::OnStartCombatSequenceDone) );
					pActionController->Queue( *pScriptedAction );
				}
			}
		}
		break;

	case  STATE_EVENT_ALIENBOSS_START_COMBAT:
		{
			EntityScripts::CallScriptFunction( alienBoss.GetEntity(), alienBoss.GetEntity()->GetScriptTable(), "OnIntroSequenceFinished" );

			return State_Combat;
		}
		break;

	case STATE_EVENT_ALIENBOSS_UPDATE:
		{
			const SAlienBossStateEventUpdate& stateEventUpdate = static_cast< const SAlienBossStateEventUpdate& >( event );

			OrientateToTarget( alienBoss, stateEventUpdate.GetFrameTime(), alienBoss.GetParams().m_movement.m_angleCompensationDisabled );
		}
		break;
	}

	return State_Continue;
}

const CAlienBossBehavior::TStateIndex CAlienBossBehavior::Combat( CAlienBoss& alienBoss, const SStateEvent& event )
{
	switch( event.GetEventId() )
	{

	case STATE_EVENT_ENTER:
		{
			alienBoss.SetFlag( CAlienBoss::eFlag_InCombat );

			// Make sure to re-trigger cool-down if we left it running
			if(alienBoss.IsFlagSet( CAlienBoss::eFlag_CoolingDown ))
			{
				alienBoss.GetMaterialControl().OnCoolDownStart();
				for(int i = 0; i < eDrillHead_Count; ++i)
				{
					alienBoss.GetDrillHead( EAlienBossDrillHead(i) ).OnCoolDownStart();
				}

				if(m_pBreathDetailAction != NULL)
				{
					m_pBreathDetailAction->PauseHeadDetail();
				}
			}
			else
			{
				if(m_pBreathDetailAction != NULL)
				{
					m_pBreathDetailAction->ResumeHeadDetail();
				}
			}

			g_pGame->GetPlayerVisTable()->AddGlobalIgnoreEntity( alienBoss.GetEntityId(), "AlienBoss_InCombat" );
		}
		break;

	case STATE_EVENT_EXIT:
		{
			for (int i = 0; i < eDrillHead_Count; ++i)
			{
				alienBoss.GetDrillHead( EAlienBossDrillHead(i) ).ForceStop( );
			}
			alienBoss.ClearFlag( CAlienBoss::eFlag_InCombat );

			if(g_pGame)
			{
				g_pGame->GetPlayerVisTable()->RemoveGlobalIgnoreEntity( alienBoss.GetEntityId() );
			}
		}
		break;

	case STATE_EVENT_ALIENBOSS_HIT:
		{
			const SAlienBossStateEventHit& stateEventHit = static_cast< const SAlienBossStateEventHit& >( event );
			const HitInfo& hitInfo = *stateEventHit.GetHit();

			bool drillHeadDamaged = false;
			for (int i = 0; (i < eDrillHead_Count) && (drillHeadDamaged == false); ++i)
			{
				drillHeadDamaged = alienBoss.GetDrillHead( EAlienBossDrillHead(i) ).OnHit( hitInfo );
			}
		}
		break;


	case STATE_EVENT_ALIENBOSS_UPDATE:
		{
			const SAlienBossStateEventUpdate& stateEventUpdate = static_cast< const SAlienBossStateEventUpdate& >( event );
			const float frameTime = stateEventUpdate.GetFrameTime();

			for (int i = 0; i < eDrillHead_Count; ++i)
			{
				alienBoss.GetDrillHead( EAlienBossDrillHead(i) ).Update( frameTime );
			}
		}
		break;

	case STATE_EVENT_ALIENBOSS_DRILLHEAD_FIRE:
		{
			const SAlienBossStateEventDrillHeadFire& stateEventFire = static_cast< const SAlienBossStateEventDrillHeadFire& >( event );
			const EAlienBossDrillHead drillHeadID = stateEventFire.GetDrillHeadID();

			if ((drillHeadID >= 0) && (drillHeadID < eDrillHead_Count))
			{
				alienBoss.GetDrillHead( drillHeadID ).Fire( stateEventFire.GetFireCommand() );
			}
		}
		break;

	case STATE_EVENT_ALIENBOSS_DRILLHEAD_DAMAGED:
		{
			const SAlienBossStateEventDrillHead& stateEventDamaged = static_cast< const SAlienBossStateEventDrillHead& >( event );
			const EAlienBossDrillHead drillHeadID = stateEventDamaged.GetDrillHeadID();

			int disabledCount = 0;
			for (int i = 0; i < eDrillHead_Count; ++i)
			{
				CAlienBossDrillHead& drillHead = alienBoss.GetDrillHead( EAlienBossDrillHead(i) );
				disabledCount += (drillHead.IsDamaged()) ? 1 : 0;
				
				if (i != drillHeadID)
				{
					drillHead.ForceStop();
				}
			}

			IActionController* pActionController = alienBoss.GetActionController();
			if (pActionController != NULL)
			{
				CAlienBossDrillHeadDamaged* pDamageReaction = new CAlienBossDrillHeadDamaged( drillHeadID );
				pActionController->Queue( *pDamageReaction );
			}

			EntityScripts::CallScriptFunction( alienBoss.GetEntity(), alienBoss.GetEntity()->GetScriptTable(), "OnDrillHeadDamaged", drillHeadID );

			if (disabledCount == eDrillHead_Count)
			{
				EntityScripts::CallScriptFunction( alienBoss.GetEntity(), alienBoss.GetEntity()->GetScriptTable(), "OnAllDrillHeadsDamaged" );
			}
		}
		break;

	case STATE_EVENT_ALIENBOSS_PING:
		{
			return State_Ping;
		}
		break;

	case STATE_EVENT_ALIENBOSS_STOMP:
		{
			return State_StompAttack;
		}
		break;

	case STATE_EVENT_ALIENBOSS_SWEEP:
		{
			return State_SweepAttack;
		}
		break;

	case STATE_EVENT_ALIENBOSS_TAUNT:
		{
			return State_Taunt;
		}
		break;

	case STATE_EVENT_ALIENBOSS_DAMAGE_REACTION:
		{
			return State_InHitReaction;
		}
		break;

	}
	return State_Continue;
}

const CAlienBossBehavior::TStateIndex CAlienBossBehavior::Ping( CAlienBoss& alienBoss, const SStateEvent& event )
{
	switch( event.GetEventId() )
	{
	case STATE_EVENT_ENTER:
		{
			IActionController* pAlienBossController = alienBoss.GetActionController();
			if (pAlienBossController != NULL)
			{
				m_pPingAction.reset( new CAlienBossPingAction( functor(alienBoss, &CAlienBoss::OnPing) ) );
				pAlienBossController->Queue( *m_pPingAction );
			}
		}
		break;

	case STATE_EVENT_EXIT:
		{
			m_pPingAction.reset();
		}
		break;

	case STATE_EVENT_ALIENBOSS_UPDATE:
		{
			if ((m_pPingAction == NULL) || (m_pPingAction->ActionDone()))
			{
				return State_Combat;
			}
		}
		break;
	}

	return State_Continue;
}

const CAlienBossBehavior::TStateIndex CAlienBossBehavior::Taunt( CAlienBoss& alienBoss, const SStateEvent& event )
{
	switch( event.GetEventId() )
	{
	case STATE_EVENT_ENTER:
		{
			IActionController* pAlienBossController = alienBoss.GetActionController();
			if (pAlienBossController != NULL)
			{
				CAlienBossScriptedAction* pTauntAction = new CAlienBossScriptedAction( CAlienBossScriptedAction::eSA_Taunt, alienBoss.GetTargetInfo().m_location, functor(alienBoss, &CAlienBoss::OnTauntDone) );
				pAlienBossController->Queue( *pTauntAction );
			}
		}
		break;

	case STATE_EVENT_ALIENBOSS_TAUNT_DONE:
		{
			return State_Combat;
		}
		break;
	}

	return State_Continue;
}

const CAlienBossBehavior::TStateIndex CAlienBossBehavior::InHitReaction( CAlienBoss& alienBoss, const SStateEvent& event )
{
	switch( event.GetEventId() )
	{
	case STATE_EVENT_ENTER:
		{
			IActionController* pAlienBossController = alienBoss.GetActionController();
			if (pAlienBossController != NULL)
			{
				CAlienBossHitReaction* pTauntAction = new CAlienBossHitReaction( functor(alienBoss, &CAlienBoss::OnHitReactionDone) );
				pAlienBossController->Queue( *pTauntAction );
			}
		}
		break;

	case STATE_EVENT_ALIENBOSS_DAMAGE_REACTION_DONE:
		{
			return State_Combat;
		}
		break;
	}

	return State_Continue;
}

const CAlienBossBehavior::TStateIndex CAlienBossBehavior::StompAttack( CAlienBoss& alienBoss, const SStateEvent& event )
{
	switch( event.GetEventId() )
	{

	case STATE_EVENT_ALIENBOSS_STOMP:
		{
			IActionController* pAlienBossController = alienBoss.GetActionController();
			if (pAlienBossController != NULL)
			{
				// Only start the first time the event is received (ignore successive events while running)
				if(m_pStompAction == NULL)
				{
					const SAlienBossStateEventStomp& stompEvent = static_cast<const SAlienBossStateEventStomp&>(event);
					m_pStompAction = new CAlienBossStompAction( alienBoss.GetTargetInfo().m_location, functor(alienBoss, &CAlienBoss::OnStomp), stompEvent.OuterRing() );
					pAlienBossController->Queue( *m_pStompAction );
				}
			}
		}
		break;

	case STATE_EVENT_EXIT:
		{
			m_pStompAction.reset();
		}
		break;

	case STATE_EVENT_ALIENBOSS_UPDATE:
		{
			if ((m_pStompAction != NULL) && m_pStompAction->FollowTarget())
			{
				const SAlienBossStateEventUpdate& stateEventUpdate = static_cast< const SAlienBossStateEventUpdate& >( event );

				OrientateToTarget( alienBoss, stateEventUpdate.GetFrameTime(), m_pStompAction->GetFollowTargetDeviation() );
			}

			if ((m_pStompAction == NULL) || (m_pStompAction->ActionDone()))
			{
				return State_Combat;
			}
		}
		break;

	}

	return State_Continue;
}

const CAlienBossBehavior::TStateIndex CAlienBossBehavior::SweepAttack( CAlienBoss& alienBoss, const SStateEvent& event )
{
	switch( event.GetEventId() )
	{
	case STATE_EVENT_ENTER:
		{
			IActionController* pAlienBossController = alienBoss.GetActionController();
			if (pAlienBossController != NULL)
			{
				const float flatDistanceSqrThreshold = GetGameConstCVar(g_SystemX_Sweep_SideSelectionThreshold) * GetGameConstCVar(g_SystemX_Sweep_SideSelectionThreshold);
				const Vec3 distanceVector = (alienBoss.GetTargetInfo().m_location.t - alienBoss.GetEntity()->GetWorldPos());
				const Vec2 flatDistanceVector(distanceVector.x, distanceVector.y);
				
				const CAlienBossSweepAction::ESide sweepSide = ((flatDistanceVector.GetLength2() > (flatDistanceSqrThreshold))) ? CAlienBossSweepAction::eSweep_Left : CAlienBossSweepAction::eSweep_Right;
				
				m_pSweepAction = new CAlienBossSweepAction( alienBoss.GetTargetInfo().m_location, sweepSide, functor(alienBoss, &CAlienBoss::OnSweep), functor(alienBoss, &CAlienBoss::OnSweepTick) );
				pAlienBossController->Queue( *m_pSweepAction );
			}
		}
		break;

	case STATE_EVENT_EXIT:
		{
			m_pSweepAction.reset();
		}
		break;

	case STATE_EVENT_ALIENBOSS_UPDATE:
		{
			if ((m_pSweepAction == NULL) || (m_pSweepAction->ActionDone()))
			{
				return State_Combat;
			}
		}
		break;

	}

	return State_Continue;
}

const CAlienBossBehavior::TStateIndex CAlienBossBehavior::ButtonMashingSequence( CAlienBoss& alienBoss, const SStateEvent& event )
{
	switch( event.GetEventId() )
	{
	case STATE_EVENT_ENTER:
		{
			alienBoss.EnslavePlayer( true );

			IActionController* pAlienBossController = alienBoss.GetActionController();
			if (pAlienBossController != NULL)
			{
				m_pPlayerFightAction.reset( new CAlienBossPlayerFightAction( functor(alienBoss, &CAlienBoss::OnPlayerWinsFight), alienBoss.GetTargetInfo().m_location ) );
				pAlienBossController->Queue( *m_pPlayerFightAction );
			}
		}
		break;

	case STATE_EVENT_EXIT:
		{
			// Safety-code.
			alienBoss.EnslavePlayer( false );
			alienBoss.EnablePlayerHandsSappingEnergyLinkEffect( false );
			alienBoss.EnablePlayerHandsDischargeEnergyLinkEffect( false );
			alienBoss.EnablePlayerTractorBeamLinkEffect( false );

			m_pPlayerFightAction.reset();
		}
		break;

	case STATE_EVENT_ALIENBOSS_UPDATE:
		{
			const SAlienBossStateEventUpdate& stateEventUpdate = static_cast< const SAlienBossStateEventUpdate& >( event );

			if (m_pPlayerFightAction != NULL)
			{
				if (m_pPlayerFightAction->WaitingToReturn())
				{
					m_pPlayerFightAction->ForceFinish();

					return State_WaitingToReturnForNextStage;
				}
				else if (m_pPlayerFightAction->PlayerFailed())
				{
					m_pPlayerFightAction->ForceFinish();

					return State_Combat;
				}
				else if(m_pPlayerFightAction->FreeEnslavedTarget())
				{
					alienBoss.EnslavePlayer( false );
				}
			}
			else
			{
				return State_Combat;
			}
		}
		break;

	case STATE_EVENT_ALIENBOSS_PLAYERFIGHT_STARTS:
		{
			IF_ALIENBOSS_ACTION_INSTALLED(m_pPlayerFightAction)
			{
				m_pPlayerFightAction->OnFightStarted();
			}
		}
		break;

	case STATE_EVENT_ALIENBOSS_PLAYERFIGHT_PROGRESS_UPDATE:
		{
			const SAlienBossStateEventPlayerFightUpdate& fightUpdate = static_cast<const SAlienBossStateEventPlayerFightUpdate&>(event);

			m_pPlayerFightAction->SetFightProgress( fightUpdate.GetProgress() );
		}
		break;

	case STATE_EVENT_ALIENBOSS_PLAYERFIGHT_SUCCEEDED:
		{
			IF_ALIENBOSS_ACTION_INSTALLED(m_pPlayerFightAction)
			{
				m_pPlayerFightAction->OnPlayerSucceeded();
			}
		}
		break;

	case STATE_EVENT_ALIENBOSS_PLAYERFIGHT_FAILED:
		{
			IF_ALIENBOSS_ACTION_INSTALLED(m_pPlayerFightAction)
			{
				m_pPlayerFightAction->OnPlayerFailed();
			}
		}
		break;

	}

	return State_Continue;
}

const CAlienBossBehavior::TStateIndex CAlienBossBehavior::WaitingToReturnForNextStage( CAlienBoss& alienBoss, const SStateEvent& event )
{
	switch(event.GetEventId())
	{

	case STATE_EVENT_ENTER:
		{
			alienBoss.GetEntity()->Hide(true);

			EntityScripts::CallScriptFunction( alienBoss.GetEntity(), alienBoss.GetEntity()->GetScriptTable(), "OnHideAfterFight" );
		}
		break;

	case STATE_EVENT_EXIT:
		{
			ClearTurnVariables();
			alienBoss.GetEntity()->Hide(false);
		}
		break;

	case STATE_EVENT_ALIENBOSS_RETURN_TO_COMBAT:
		{
			
			alienBoss.GetEntity()->Hide(false);

			IActionController* pActionController = alienBoss.GetActionController();
			if (pActionController != NULL)
			{
				CAlienBossScriptedAction*	pScriptedAction = new CAlienBossScriptedAction( CAlienBossScriptedAction::eSA_ReturnToCombat, alienBoss.GetTargetInfo().m_location, functor(alienBoss, &CAlienBoss::OnStartCombatSequenceDone) );
				pActionController->Queue( *pScriptedAction );
			}

			alienBoss.OnNextStageBegins();
		}
		break;

	case  STATE_EVENT_ALIENBOSS_START_COMBAT:
		{
			EntityScripts::CallScriptFunction( alienBoss.GetEntity(), alienBoss.GetEntity()->GetScriptTable(), "OnIntroSequenceFinished" );

			return State_Combat;
		}
		break;

	case STATE_EVENT_ALIENBOSS_UPDATE:
		{
			const SAlienBossStateEventUpdate& stateEventUpdate = static_cast< const SAlienBossStateEventUpdate& >( event );

			OrientateToTarget( alienBoss, stateEventUpdate.GetFrameTime(), alienBoss.GetParams().m_movement.m_angleCompensationDisabled );
		}
		break;
	}

	return State_Continue;
}



