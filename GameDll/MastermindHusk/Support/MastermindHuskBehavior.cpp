// ===========================================================================
// ===========================================================================
// ===========================================================================
// ====
// ==== Mastermind Husk Behavior.
// ====
// ==== The state machine that controls the behavior of a Mastermind Husk.
// ====
//

#include "StdAfx.h"

#include "MastermindHuskBehavior.h"

#include "Utility/CryHash.h"
#include "AI/Agent.h"


#include "MastermindHuskHelpers.h"



namespace MastermindHusk
{

// The amount of husk models there are (> 0).
static const int g_HuskModelsAmount = 6;


//////////////////////////////////////////////////////////////////////////
const CMastermindHuskBehavior::TStateIndex CMastermindHuskBehavior::Root( CMastermindHuskEntity& huskEntity, const SStateEvent& event )
{
	const EMastermindHuskBehaviorEvent eventId = static_cast< EMastermindHuskBehaviorEvent >( event.GetEventId() );

	switch ( eventId )
	{
	case STATE_EVENT_INIT:
		m_pParams = &huskEntity.GetBehaviorParams();
		break;

	case STATE_EVENT_MASTERMIND_HUSK_FORCE_STATE:
		{
			const TStateIndex currentStateIndex = m_currentState;			
			const SStateEventForceState& stateEventForceState = static_cast< const SStateEventForceState& >( event );
			const MastermindHusk::ForcedBehaviorState forcedStateId = stateEventForceState.GetForcedState();
			switch (forcedStateId)
			{
			case MastermindHusk::ForcedBehaviorState_Spawning:
				return State_Spawning;

			case MastermindHusk::ForcedBehaviorState_Activate:
				return State_Alive;

			case MastermindHusk::ForcedBehaviorState_Explode:
				if ( (currentStateIndex != State_Dead) && (currentStateIndex != State_Explode) )
				{				
					return State_Explode;
				}
				return State_Continue;

			case MastermindHusk::ForcedBehaviorState_Kamikaze:
				return State_ChargeUp;

			default:
				break;
			}
			
			// We should never get here!
			assert(false);
		}
		break;
	}

	return State_Done;
}


//////////////////////////////////////////////////////////////////////////
const CMastermindHuskBehavior::TStateIndex CMastermindHuskBehavior::Spawning( CMastermindHuskEntity& huskEntity, const SStateEvent& event )
{
	const EMastermindHuskBehaviorEvent eventId = static_cast< EMastermindHuskBehaviorEvent >( event.GetEventId() );
	switch ( eventId )
	{
	case STATE_EVENT_ENTER:
		huskEntity.SetSpawning(true);

		{
			// Randomize the appearance of the Husk.
			IEntity* entity = huskEntity.GetEntity();
			ICharacterInstance* characterInstance = entity->GetCharacter(0);
			if (characterInstance != NULL)
			{
				IAttachmentManager *attachmentManager = characterInstance->GetIAttachmentManager();
				if (attachmentManager != NULL)
				{
					
					int randomIndex = 
						Random(g_HuskModelsAmount - 1) // We want to pick a random one, without selecting the previous one.
						+ 1;                           // The husk models are stored in attachments that are postfixed in the range of [1 .. g_HuskModelsAmount].
					static int prevIndex = -1;
					if (prevIndex == randomIndex) // (The very first index is not perfectly randomly selected, but that's fine).
					{
						randomIndex++; 
					}					
					prevIndex = randomIndex; // Result: postfix in the range of [1 .. g_HuskModelsAmount].

					// The first attachment is enabled by default, so no need to change anything if this one is selected.
					if (randomIndex != 1)
					{
						IAttachment* attachment = attachmentManager->GetInterfaceByName("husk1");
						assert(attachment != NULL);
						if (attachment != NULL)
						{
							attachment->HideAttachment(true);
							attachment->HideInRecursion(true);
							attachment->HideInShadow(true);
						}

						CryFixedStringT<16> attachmentName;
						attachmentName = "husk";
						attachmentName += ('0' + randomIndex);
						attachment = attachmentManager->GetInterfaceByName(attachmentName);
						assert(attachment != NULL);
						if (attachment != NULL)
						{
							attachment->HideAttachment(false);
							attachment->HideInRecursion(false);
							attachment->HideInShadow(false);
						}
					}
				}
			}
		}

		return State_Done;

	case STATE_EVENT_MASTERMIND_HUSK_PRE_PHYSICS_UPDATE:
		return State_Continue;

	case STATE_EVENT_EXIT:
		huskEntity.SetSpawning(false);
		return State_Done;
	}

	return State_Continue;
}



//////////////////////////////////////////////////////////////////////////
const CMastermindHuskBehavior::TStateIndex CMastermindHuskBehavior::Alive( CMastermindHuskEntity& huskEntity, const SStateEvent& event )
{
	const EMastermindHuskBehaviorEvent eventId = static_cast< EMastermindHuskBehaviorEvent >( event.GetEventId() );
	switch ( eventId )
	{
	case STATE_EVENT_ENTER:
		{
			huskEntity.AddToTacticalManager();
			huskEntity.ProgressDesiredAttackMode();
			huskEntity.SyncWithDesiredOrientationMode();
			huskEntity.SetObservable(true);
			huskEntity.EnablePlayerAutoAiming();
			huskEntity.EnableCoreEffect();
		}
		return State_Done;
		

	case STATE_EVENT_MASTERMIND_HUSK_PRE_PHYSICS_UPDATE:
		{
			huskEntity.ProgressTargeting();

			// As soon as we are alive, switch to the idle state.
			if (m_currentState == State_Alive)
			{
				return State_Idle;
			}
		}
		break;		

	case STATE_EVENT_MASTERMIND_HUSK_HIT:
		{
			const SStateEventHit& stateEventHit = static_cast< const SStateEventHit& >( event );
			const HitInfo* pHit = stateEventHit.GetHit();
			huskEntity.HandleHit( pHit );
		}
		break;
	}

	const bool isDead = huskEntity.IsDead();
	if ( isDead )
	{
		return State_Explode;
	}

	return State_Continue;
}


//////////////////////////////////////////////////////////////////////////
const CMastermindHuskBehavior::TStateIndex CMastermindHuskBehavior::Idle( CMastermindHuskEntity& huskEntity, const SStateEvent& event )
{
	const EMastermindHuskBehaviorEvent eventId = static_cast< EMastermindHuskBehaviorEvent >( event.GetEventId() );
	switch ( eventId )
	{
	case STATE_EVENT_ENTER:		
		return State_Done;

	case STATE_EVENT_MASTERMIND_HUSK_PRE_PHYSICS_UPDATE:
		{			
			huskEntity.SetOrientationMode(OrientationMode_MastermindJoint);
			huskEntity.SyncWithDesiredOrientationMode();
			huskEntity.ProgressDesiredAttackMode();

			IEntity* pTargetEntity = huskEntity.GetTargetEntity();
			if ( pTargetEntity != NULL )
			{				
				return State_FollowTarget;
			}

			return State_Continue;
		}
	}

	return State_Continue;
}


//////////////////////////////////////////////////////////////////////////
const CMastermindHuskBehavior::TStateIndex CMastermindHuskBehavior::FollowTarget( CMastermindHuskEntity& huskEntity, const SStateEvent& event )
{
	const EMastermindHuskBehaviorEvent eventId = static_cast< EMastermindHuskBehaviorEvent >( event.GetEventId() );
	switch ( eventId )
	{
	case STATE_EVENT_ENTER:
		return State_Done;

	case STATE_EVENT_MASTERMIND_HUSK_PRE_PHYSICS_UPDATE:
		{
			huskEntity.ProgressDesiredAttackMode();
			huskEntity.SyncWithDesiredOrientationMode();
			
			IEntity* targetEntity = huskEntity.GetTargetEntity();
			if ( targetEntity == NULL )
			{
				return State_Idle;
			}
			return State_Continue;
		}
	}

	return State_Continue;
}


//////////////////////////////////////////////////////////////////////////
const CMastermindHuskBehavior::TStateIndex CMastermindHuskBehavior::Kamikaze( CMastermindHuskEntity& huskEntity, const SStateEvent& event )
{
	const EMastermindHuskBehaviorEvent eventId = static_cast< EMastermindHuskBehaviorEvent >( event.GetEventId() );
	switch ( eventId )
	{
	case STATE_EVENT_ENTER:		
		return State_Done;

	case STATE_EVENT_MASTERMIND_HUSK_PRE_PHYSICS_UPDATE:
		return State_Continue;
	}

	return State_Continue;
}


//////////////////////////////////////////////////////////////////////////
const CMastermindHuskBehavior::TStateIndex CMastermindHuskBehavior::ChargeUp( CMastermindHuskEntity& huskEntity, const SStateEvent& event )
{
	const EMastermindHuskBehaviorEvent eventId = static_cast< EMastermindHuskBehaviorEvent >( event.GetEventId() );
	switch ( eventId )
	{
	case STATE_EVENT_ENTER:
		huskEntity.InitiateKamikaze();
		huskEntity.SetOrientationMode(MastermindHusk::OrientationMode_LookAtTarget);
		huskEntity.DisableCoreEffect();
		huskEntity.EnableKamikazeChargeUpEffect();
		m_pParams->chargeUpRuntime.stopChargeUpTime = GetTimeNow() + m_pParams->chargeUpParams.chargeUpDuration;
		return State_Done;

	case STATE_EVENT_EXIT:
		huskEntity.DisableKamikazeChargeUpEffect();
		return State_Done;

	case STATE_EVENT_MASTERMIND_HUSK_PRE_PHYSICS_UPDATE:
		huskEntity.ProgressDesiredAttackMode();

		if (GetTimeNow() >= m_pParams->chargeUpRuntime.stopChargeUpTime)
		{
			return State_FlyTowardsTarget;
		}
		return State_Continue;
	}

	return State_Continue;
}


//////////////////////////////////////////////////////////////////////////
const CMastermindHuskBehavior::TStateIndex CMastermindHuskBehavior::FlyTowardsTarget( CMastermindHuskEntity& huskEntity, const SStateEvent& event )
{
	const EMastermindHuskBehaviorEvent eventId = static_cast< EMastermindHuskBehaviorEvent >( event.GetEventId() );
	switch ( eventId )
	{
	case STATE_EVENT_ENTER:
		{
			huskEntity.EnableKamikazeAttackEffect();

			huskEntity.SetOrientationMode(MastermindHusk::OrientationMode_KamikazeDirection);
		
			float flightDuration;
			huskEntity.FlyAtCurrentTarget(
				m_pParams->flyTowardsTargetParams.velocity, 
				m_pParams->flyTowardsTargetParams.randomizationDistance,
				&flightDuration);

			const float detonationDelay = min(flightDuration, m_pParams->flyTowardsTargetParams.maxFlightDuration);
			m_pParams->flyTowardsTargetRuntime.detonationTime = GetTimeNow() + detonationDelay;
		}
		return State_Done;

	case STATE_EVENT_EXIT:
		huskEntity.DisableKamikazeAttackEffect();
		return State_Done;

	case STATE_EVENT_MASTERMIND_HUSK_PRE_PHYSICS_UPDATE:
		if (GetTimeNow() >= m_pParams->flyTowardsTargetRuntime.detonationTime)
		{
			return State_Explode;
		}
		return State_Continue;
	}

	return State_Continue;
}


//////////////////////////////////////////////////////////////////////////
const CMastermindHuskBehavior::TStateIndex CMastermindHuskBehavior::Explode( CMastermindHuskEntity& huskEntity, const SStateEvent& event )
{
	const EMastermindHuskBehaviorEvent eventId = static_cast< EMastermindHuskBehaviorEvent >( event.GetEventId() );
	switch ( eventId )
	{
	case STATE_EVENT_ENTER:		
		huskEntity.SetAttackMode(MastermindHusk::AttackMode_Disabled);		

		// We cannot immediately self-destruct but have to wait for the next update,
		// or otherwise the body damage system won't get a change to play the
		// gibbing/death effect.
		//huskEntity.SelfDestruct();
		return State_Done;

	case STATE_EVENT_MASTERMIND_HUSK_PRE_PHYSICS_UPDATE:
		if (huskEntity.IsKamikaze())
		{
			huskEntity.CreateKamikazeExplosion();
		}
		huskEntity.SelfDestruct();
		return State_Dead;
	}

	return State_Continue;
}


//////////////////////////////////////////////////////////////////////////
const CMastermindHuskBehavior::TStateIndex CMastermindHuskBehavior::Dead( CMastermindHuskEntity& huskEntity, const SStateEvent& event )
{
	const EMastermindHuskBehaviorEvent eventId = static_cast< EMastermindHuskBehaviorEvent >( event.GetEventId() );
	switch ( eventId )
	{
	case STATE_EVENT_ENTER:
		huskEntity.SetHealth(0.0f); // (In case we exploded).

		gEnv->pEntitySystem->RemoveEntity(huskEntity.GetEntityId());
		return State_Done;

	case STATE_EVENT_MASTERMIND_HUSK_FORCE_STATE:
		return State_Done;
	}

	return State_Done;
}



} // namespace MastermindHusk
