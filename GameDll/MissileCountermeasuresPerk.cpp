#include "StdAfx.h"
#include "MissileCountermeasuresPerk.h"

#include "GameCVars.h"
#include "SShootHelper.h"
#include "Player.h"
#include "PerkManager.h"
#include "Projectile.h"
#include "GameRules.h"
#include "Battlechatter.h"
#include "PlayerPluginEventDistributor.h"

CMissileCountermeasuresPerk::CMissileCountermeasuresPerk()
{
	m_timer = 0.0f;
	m_numTimesFired = 0;
	m_everRead = false;
}


void CMissileCountermeasuresPerk::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	CBasePerk::Enter(pEventDist);

	pEventDist->RegisterEvents(this, EPE_Reset, EPE_Spawn, EPE_SvActivateMissileCountermeasures);
}


void CMissileCountermeasuresPerk::HandleEvent(EPlayerPlugInEvent perkEvent, void* data)
{
	switch(perkEvent)
	{
	case EPE_Reset:
	case EPE_Spawn:
		{
			m_timer = 0.f;
			break;
		}
	case EPE_SvActivateMissileCountermeasures:
		{
			if(m_timer == 0.0f && IsTier(eTierThree))
			{
				ActivateCountermeasures();
				assert(gEnv->bServer);
			}
			
			break;
		}
	default:
		{
			CBasePerk::HandleEvent (perkEvent, data);
			break;
		}
	}
}

void CMissileCountermeasuresPerk::NetSerialize(TSerialize ser, EEntityAspects aspect, uint8 profile, int flags)
{
	if(aspect == CPlayer::ASPECT_PERK_MISSILECOUNTERMEASURES_SERVER)
	{
		NET_PROFILE_SCOPE("MissileCountermeasures", ser.IsReading());

		uint8 newNumTimesFired = m_numTimesFired;

		ser.Value("numTimesFired", newNumTimesFired, 'ui2');

		if (ser.IsReading())
		{
			if (m_everRead == false)
			{
				m_numTimesFired = newNumTimesFired;
				m_everRead = true;
			}
			else
			{
				if (m_numTimesFired != newNumTimesFired)
				{
					ActivateCountermeasures();
					m_numTimesFired = newNumTimesFired;
				}
			}
		}

	}
}

void CMissileCountermeasuresPerk::Update(const float dt)
{
	m_timer = max(m_timer - dt, 0.f);

	//float timeFraction = clamp_tpl(m_timer/CPerk::GetInstance()->GetVars()->perk_chaffRechargeTime, 0.0f, 1.0f);
	//iconData->SetIconDrainAmount(ePerk_DetonationDelay, timeFraction, m_timer == 0.0f);
}

void CMissileCountermeasuresPerk::ActivateCountermeasures()
{
	const float k_spread = CPerkManager::GetInstance()->GetVars()->perk_chaffSpread;
	const float k_spreadD2 = k_spread * 0.5f;

	Vec3 dir((k_spread * cry_frand())-k_spreadD2, (k_spread * cry_frand())-k_spreadD2, 1.0f);
	dir.normalize();
	Vec3 pos = m_ownerPlayer->GetEntity()->GetPos() + dir;

	SShootHelper::Shoot(m_ownerPlayer->GetEntityId(), 0, "chaff", CGameRules::EHitType::Frag, pos, dir, 0);

	CAudioSignalPlayer::JustPlay("Perk_AntiMissile", pos);

	if(gEnv->bServer)
	{
		// Increase m_numTimesFired by 1: m_numTimesFired is net serialized
		// NB: This number wraps around to 0 quite quickly (after only a few strikes) to reduce bandwidth
		m_numTimesFired++;
		m_numTimesFired &= 3;

		CHANGED_NETWORK_STATE(m_ownerPlayer, CPlayer::ASPECT_PERK_MISSILECOUNTERMEASURES_SERVER);
	}

	m_timer = CPerkManager::GetInstance()->GetVars()->perk_chaffRechargeTime;

	BATTLECHATTER(BC_MissileCountermeasures, m_ownerPlayer->GetEntityId());
}

void CMissileCountermeasuresPerk::InformActiveHasChanged()
{
	CPlayerModifiableValues& pModifiableValues = m_ownerPlayer->GetModifiableValues();
	const CPerkManager::SPerkVars * perkVars = CPerkManager::GetInstance()->GetVars();

	pModifiableValues.GetValue(kPMV_FlashBangBlindAmountMultiplier).ChangeModifierStateIfRequired(&perkVars->perk_DetonationDelay_blindAmountMultiplier, InRequiredSuitMode() && IsTier(eTierTwo));
	pModifiableValues.GetValue(kPMV_FlashBangBlindLengthMultiplier).ChangeModifierStateIfRequired(&perkVars->perk_DetonationDelay_blindLengthMultiplier, InRequiredSuitMode() && IsTier(eTierTwo));
	pModifiableValues.GetValue(kPMV_FlashBangStunMultiplier).ChangeModifierStateIfRequired(&perkVars->perk_DetonationDelay_stunSlowdownMultiplier, InRequiredSuitMode() && IsTier(eTierTwo));
}
