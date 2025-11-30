#include "StdAfx.h"
#include "HologramPlayerInput.h"
#include "Player.h"
#include "Game.h"
#include "GameCVars.h"
#include "IAIActor.h"

CHologramPlayerInput::CHologramPlayerInput( CPlayer * pPlayer ) 
: 
	m_pPlayer(pPlayer)
{
	m_lookDir(0.0f, 1.0f, 0.0f);
}

void CHologramPlayerInput::UpdateMoveRequest()
{
	CMovementRequest moveRequest;
	SMovementState moveState;
	m_pPlayer->GetMovementController()->GetMovementState(moveState);
	Quat worldRot = m_pPlayer->GetBaseQuat(); // m_pPlayer->GetEntity()->GetWorldRotation();
	Vec3 deltaMovement = worldRot.GetInverted().GetNormalized() * m_curInput.deltaMovement;
	moveRequest.AddDeltaMovement( deltaMovement );

	{
		m_lookDir.SetSlerp(m_lookDir, m_curInput.lookDirection, g_pGameCVars->pl_netAimLerpFactor);

		Vec3 distantTarget = moveState.eyePosition + 1000.0f * m_lookDir;
		Vec3 lookTarget = distantTarget;

		if (m_curInput.usinglookik)
			moveRequest.SetLookTarget( lookTarget );
		else
			moveRequest.ClearLookTarget();

		if (m_curInput.aiming)
			moveRequest.SetAimTarget( lookTarget );
		else
			moveRequest.ClearAimTarget();

		if (m_curInput.deltaMovement.GetLengthSquared() > sqr(0.02f)) // 0.2f is almost stopped
			moveRequest.SetBodyTarget( distantTarget );
		else
			moveRequest.ClearBodyTarget();
	}

	moveRequest.SetAllowStrafing(m_curInput.allowStrafing);

	moveRequest.SetPseudoSpeed(m_curInput.pseudoSpeed);

	moveRequest.SetStance( (EStance)m_curInput.stance );

	m_pPlayer->GetMovementController()->RequestMovement(moveRequest);

	if (m_curInput.sprint)
		m_pPlayer->m_actions |= ACTION_SPRINT;
	else
		m_pPlayer->m_actions &= ~ACTION_SPRINT;
}

void CHologramPlayerInput::PreUpdate()
{
	if (!m_pPlayer->IsDead())
	{
		UpdateMoveRequest();
	}
}

void CHologramPlayerInput::Update()
{
}

void CHologramPlayerInput::PostUpdate()
{
}

void CHologramPlayerInput::SetState( const SSerializedPlayerInput& input )
{
	m_curInput = input;

	// not having these set seems to stop a remote avatars rotation being reflected
	m_curInput.aiming = true;
	m_curInput.allowStrafing = true;
	m_curInput.usinglookik = true;

	CMovementRequest moveRequest;
	moveRequest.SetStance( (EStance)m_curInput.stance );

	if(IsDemoPlayback())
	{
		Vec3 localVDir(m_pPlayer->GetViewQuatFinal().GetInverted() * m_curInput.lookDirection);
		Ang3 deltaAngles(asinf(localVDir.z),0,atan2_tpl(-localVDir.x,localVDir.y));
		moveRequest.AddDeltaRotation(deltaAngles*gEnv->pTimer->GetFrameTime());
	}

	moveRequest.SetPseudoSpeed(input.pseudoSpeed);
	moveRequest.SetAllowStrafing(input.allowStrafing);

	m_pPlayer->GetMovementController()->RequestMovement(moveRequest);
}

void CHologramPlayerInput::GetState( SSerializedPlayerInput& input )
{
	input = m_curInput;
	if (g_pGameCVars->pl_serialisePhysVel)
	{
		IPhysicalEntity* pEnt = m_pPlayer->GetEntity()->GetPhysics();
		if (pEnt)
		{
			pe_status_dynamics dynStat;
			pEnt->GetStatus(&dynStat);

			input.deltaMovement = dynStat.v / g_pGameCVars->pl_netSerialiseMaxSpeed;
			input.deltaMovement.z = 0.0f;
		}
	}
}

void CHologramPlayerInput::Reset()
{
}

void CHologramPlayerInput::DisableXI(bool disabled)
{
}
