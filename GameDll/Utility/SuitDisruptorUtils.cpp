/*************************************************************************
  Crytek Source File.
  Copyright (C), Crytek Studios, 2011.
 -------------------------------------------------------------------------
  $Id$
  $DateTime$
  Description: Util function for suit disruptor
  
 -------------------------------------------------------------------------
  History:
  - 10:10:2011: Created by Colin Gulliver

*************************************************************************/

#include "StdAfx.h"
#include "SuitDisruptorUtils.h"
#include "Player.h"
#include "NanoSuit_v2.h"
#include "Effects/GameEffects/HudInterferenceGameEffect.h"

//------------------------------------------------------------------------
bool SuitDisruptorUtils::UpdatePulse( SSuitDisruptorParams &params, const float fFrameTime, const Matrix34 &disruptorTM )
{
	params.m_fEffectTimer += fFrameTime;
	if (params.m_pRadiusEffect && (params.m_fEffectTimer > params.m_fEffectTimerLength))
	{
		params.m_pRadiusEffect->Spawn(true, disruptorTM);
		params.m_fEffectTimer = 0.f;

		return true;
	}

	return false;
}

//------------------------------------------------------------------------
void SuitDisruptorUtils::UpdateSuitDisruptor( SSuitDisruptorParams &params, CPlayer *pPlayer, const float fFrameTime, const Vec3 &disruptorPos )
{
	CNanoSuit *pNanosuit = pPlayer->GetNanoSuit();
	if (!pNanosuit)
	{
		return;
	}

	bool suitDrained = false;
	if (!pPlayer->IsDead())
	{
		if ((params.m_teamId == 0) || (params.m_teamId != g_pGame->GetGameRules()->GetTeam(pPlayer->GetEntityId())))
		{
			const Vec3 playerPos = pPlayer->GetEntity()->GetWorldPos();

			const float distSquared = playerPos.GetSquaredDistance(disruptorPos);
			if (distSquared < params.m_fRangeSqr)
			{
				float fracDrain = distSquared / params.m_fRangeSqr;
				fracDrain = 1.f - clamp_tpl(fracDrain, 0.f, 1.f);

				if ((pNanosuit->GetGameParams().GetState() != eNanoSuitState_Disabled) && (pNanosuit->GetGameParams().GetEnergy().Get() <= 0.f))
				{
					SNanoSuitEvent suitEvent;
					suitEvent.event = eNanoSuitEvent_DISABLE_SUIT;
					suitEvent.fParam = -1.f;
					pPlayer->SendActorSuitEvent(suitEvent);
				}

				const float drainAmount = fracDrain * fFrameTime * params.m_fMaxDrainAmount;
				pNanosuit->SetSuitDisruptorState(true, drainAmount, fracDrain);

				suitDrained = true;

				const float speedMult = (1.f - (fracDrain * (1.f - params.m_fMaxSpeedMultiplier)));
				pPlayer->SetSpeedMultipler(SActorParams::eSMR_SuitDisruptor, speedMult);

				if (pPlayer->IsClient())
				{
					float hudInterference = fracDrain * params.m_fMaxInterferenceMultiplier;
					hudInterference = clamp_tpl(hudInterference, 0.f, 1.f);

					CHudInterferenceGameEffect* pHudInterferenceGameEffect = g_pGame->GetHudInterferenceGameEffect();
					if (pHudInterferenceGameEffect)
					{
						pHudInterferenceGameEffect->SetInterference(hudInterference, false);
					}

					if(CSuitVisorLayer * pVisor = pPlayer->GetSuitVisor())
					{
						pVisor->DrainEnergy();
						pVisor->AllowRecharge(false);
					}
				}
			}
		}
	}

	if (!suitDrained)
	{
		if (pNanosuit->IsDisrupted())
		{
			ResetSuitDisruptor(params, pPlayer);
		}

		if(pPlayer->IsClient())
		{
			if(CSuitVisorLayer * pVisor = pPlayer->GetSuitVisor())
			{
				pVisor->AllowRecharge(true);
			}
		}
	}
}

//------------------------------------------------------------------------
void SuitDisruptorUtils::ResetSuitDisruptor( SSuitDisruptorParams &params, CPlayer *pPlayer )
{
	CNanoSuit *pNanosuit = pPlayer->GetNanoSuit();
	if (pNanosuit)
	{
		if (pNanosuit->GetGameParams().GetState() == eNanoSuitState_Disabled)
		{
			SNanoSuitEvent suitEvent;
			suitEvent.event = eNanoSuitEvent_REBOOT_SUIT;
			pPlayer->SendActorSuitEvent(suitEvent);
		}

		pNanosuit->SetSuitDisruptorState(false, 0.f, 0.f);
	}

	pPlayer->SetSpeedMultipler(SActorParams::eSMR_SuitDisruptor, 1.f);
}
