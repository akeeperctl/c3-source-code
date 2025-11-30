/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2004.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description:

-------------------------------------------------------------------------
History:

*************************************************************************/
#include "StdAfx.h"
#include "Plasma.h"



CPlasma::CPlasma()
	:	m_chargeCountDown(0.0f)
	,	m_stuck(false)
	,	m_normal(ZERO)
{
}



CPlasma::~CPlasma()
{
}



void CPlasma::HandleEvent(const SGameObjectEvent& event)
{
	if (CheckAnyProjectileFlags(ePFlag_destroying))
		return;

	CProjectile::HandleEvent(event);

	if (IsDemoPlayback())
		return;

	if (event.event == eGFE_OnCollision && !m_stuck)
	{
		EventPhysCollision* pCollision = (EventPhysCollision*)event.ptr;
		m_normal = -pCollision->n;
		DisableTrail();
		StartCharge();
	}
}



void CPlasma::Update(SEntityUpdateContext &ctx, int updateSlot)
{
	if (!m_stuck)
		return;

	m_chargeCountDown -= ctx.fFrameTime;
	if (m_chargeCountDown < 0.0f)
	{
		CProjectile::SExplodeDesc explodeDesc(true);
		explodeDesc.impact = false;
		explodeDesc.normal = m_normal;
		Explode(explodeDesc);
	}
}



void CPlasma::DisableTrail()
{
	TrailEffect(false);
	TrailSound(false);

	pe_params_particle params;
	params.accThrust = 0.0;
	GetEntity()->GetPhysics()->SetParams(&params);
}



void CPlasma::StartCharge()
{
	SPlasmaParams* pPlasmaParams = GetAmmoParams().pPlasmaParams;
	if (pPlasmaParams)
	{
		pe_action_set_velocity velocityAction;
		velocityAction.v.zero();
		GetEntity()->GetPhysics()->Action(&velocityAction);

		m_stuck = true;
		m_chargeCountDown = pPlasmaParams->chargeTime;

		EntityEffects::SEffectAttachParams effectAttachParams(ZERO, -m_normal, 1.0f, true, 1);
		m_projectileEffects.AttachParticleEffect(GetCachedEffect(pPlasmaParams->chargeEffect), effectAttachParams);
	}
}
