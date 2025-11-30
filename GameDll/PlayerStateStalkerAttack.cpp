/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2010.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Implements the StalkerAttack state

This is largely empty but removes the test required for stalker attack
as it's driven by StalkerJumpInstance instead (event driven).

-------------------------------------------------------------------------
History:
- 27.10.10: Created by Stephen M. North

*************************************************************************/
#include "StdAfx.h"

#include "PlayerStateStalkerAttack.h"

#include "Player.h"

#include "AI/StalkerJump.h"
#include "AI/GameAIEnv.h"

#include "IAnimatedCharacter.h"
#include "GameCVars.h"

#include "EntityUtility/EntityScriptCalls.h"

CPlayerStateStalkerAttack::CPlayerStateStalkerAttack()
	: m_canBeGrabbedByPlayer(true)
{
}

void CPlayerStateStalkerAttack::OnEnter( CPlayer& player )
{
	if (IPhysicalEntity* physicalEntity = player.GetEntity()->GetPhysics())
	{
		pe_player_dynamics pd;

		pd.kAirControl = 0.0f;
		pd.kAirResistance = 0.0f;

		physicalEntity->SetParams(&pd);
	}

	// Inertia must be set via animated character
	SAnimatedCharacterParams params = player.m_pAnimatedCharacter->GetParams();
	params.inertia = player.GetInertia() * g_pGameCVars->pl_jump_control.air_inertia_scale;
	player.m_pAnimatedCharacter->SetParams(params);

	CAutoAimManager& autoAimManger = g_pGame->GetAutoAimManager();
	const SAutoaimTarget* pTargetInfo = autoAimManger.GetTargetInfo( player.GetEntityId() );
	if(pTargetInfo)
	{
		m_canBeGrabbedByPlayer = pTargetInfo->HasFlagsSet(eAATF_CanBeGrabbed);
		autoAimManger.SetTargetAsCanBeGrabbed(player.GetEntityId(), false);
	}
}

void CPlayerStateStalkerAttack::OnExit( CPlayer& player )
{
	if (IPhysicalEntity* physicalEntity = player.GetEntity()->GetPhysics())
	{
		pe_player_dynamics pd;

		pd.kAirControl = player.GetAirControl();
		pd.kAirResistance = player.GetAirResistance();

		physicalEntity->SetParams(&pd);
	}

	// Inertia must be restored via the player in order to correctly set it for AI.
	SAnimatedCharacterParams params = player.m_pAnimatedCharacter->GetParams();
	params.inertia = player.GetInertia();
	player.SetAnimatedCharacterParams(params);

	g_pGame->GetAutoAimManager().SetTargetAsCanBeGrabbed(player.GetEntityId(), m_canBeGrabbedByPlayer);
}

bool CPlayerStateStalkerAttack::OnPrePhysicsUpdate( CPlayer& player, const SActorFrameMovementParams &movement, float frameTime )
{
	StalkerJumpInstance* jumpInst = gGameAIEnv.stalkerJumpModule->GetRunningInstance(player.GetEntityId());

	if( jumpInst )
	{
		StalkerJumpInstance::State jumpAttackState = jumpInst->GetState();

		if( jumpAttackState > StalkerJumpInstance::Anticipation && jumpAttackState < StalkerJumpInstance::Tail )
		{
			SCharacterMoveRequest& moveRequest = player.GetMoveRequest();

			if (jumpInst && jumpInst->ShouldTriggerJumpImpulse())
			{
				jumpInst->ResetTriggerJumpImpulse();
				moveRequest.type = eCMT_JumpInstant;
				Vec3 velocityXY = player.GetActorPhysics().velocity;
				velocityXY.z = 0.0f;
				moveRequest.velocity = jumpInst->GetJumpVel() - velocityXY;
				moveRequest.jumping = true;
			}
			else
			{
				moveRequest.jumping = false;
				moveRequest.type = eCMT_None;
				moveRequest.velocity.zero();
			}

			return true;
		}
	}

	return false;
}

