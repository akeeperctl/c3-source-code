#include "StdAfx.h"
#include "EMPGrenade.h"
#include "Player.h"

CEMPGrenade::CEMPGrenade() : m_bActive(false), m_pulsePos(ZERO)
{
	m_postExplosionLifetime = g_pGameCVars->g_empOverTimeGrenadeLife;

	m_disruptorParams.m_fEffectTimerLength = 2.f;
	m_disruptorParams.m_fMaxDrainAmount = 100.f;
	m_disruptorParams.m_fMaxSpeedMultiplier = 0.7f;
	m_disruptorParams.m_fMaxInterferenceMultiplier = 1.f;
	m_disruptorParams.m_pRadiusEffect = NULL;
}

CEMPGrenade::~CEMPGrenade()
{
	CPlayer *pLocalActor = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
	if (pLocalActor)
	{
		SuitDisruptorUtils::ResetSuitDisruptor(m_disruptorParams, pLocalActor);
	}

	SAFE_RELEASE(m_disruptorParams.m_pRadiusEffect);
}

void CEMPGrenade::Update( SEntityUpdateContext &ctx, int updateSlot )
{
	if (m_bActive)
	{
		const Matrix34& worldMat = GetEntity()->GetWorldTM();

		if(SuitDisruptorUtils::UpdatePulse(m_disruptorParams, ctx.fFrameTime, worldMat))
		{
			m_pulsePos = worldMat.GetColumn3();
		}

		if(CPlayer* pLocalActor = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor()))
		{
			SuitDisruptorUtils::UpdateSuitDisruptor(m_disruptorParams, pLocalActor, ctx.fFrameTime, m_pulsePos);
		}

		if(gEnv->bServer && m_postExplosionLifetime > 0.f)
		{
			m_postExplosionLifetime -= ctx.fFrameTime;
			if(m_postExplosionLifetime <= 0.f)
			{
				Destroy();
			}
		}
	}

	BaseClass::Update(ctx, updateSlot);
}

void CEMPGrenade::HandleEvent( const SGameObjectEvent &event )
{
	CGrenade::HandleEvent(event);

	if (event.event == eGFE_OnCollision)
	{
		if(!m_bActive)
		{
			m_disruptorParams.m_fRangeSqr = m_pAmmoParams->pExplosion->maxRadius * m_pAmmoParams->pExplosion->maxRadius;
			m_disruptorParams.m_pRadiusEffect = gEnv->pParticleManager->FindEffect(m_pAmmoParams->pExplosion->effectName, "CEMPGrenade::ProcessEvent");
			if (m_disruptorParams.m_pRadiusEffect)
			{
				m_disruptorParams.m_pRadiusEffect->AddRef();
			}

			m_bActive = true;

			const Matrix34& worldMat = GetEntity()->GetWorldTM();
			SuitDisruptorUtils::UpdatePulse(m_disruptorParams, m_disruptorParams.m_fEffectTimerLength * 2.f, worldMat);
			m_pulsePos = worldMat.GetColumn3();

		}
	}
}
