#include "StdAfx.h"
#include "SilentFeetPerk.h"

#include "Player.h"
#include "PerkManager.h"
#include "PlayerPluginEventDistributor.h"
#include "NanoSuitDefs.h"

#include "GameCodeCoverage/GameCodeCoverageTracker.h"


//Single Player only perk
//Tiers
//One - No sound when running or walking, sprinting or jumping
//Two - Design TBD (Possibly not being attacked by alien gunships)
//Three - Louder enemy footsteps

CSilentFeetPerk::CSilentFeetPerk(const float * killRange, const float * cloakConsumptionScale, const float * cloakConsumptionScaleMaximum)
{
	m_muteFootsteps = false;
	m_muteJumping = false;
	m_killRange = killRange;
	m_cloakConsumptionScale = cloakConsumptionScale;
	m_cloakConsumptionScaleMaximum = cloakConsumptionScaleMaximum;
}

void CSilentFeetPerk::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	CBasePerk::Enter(pEventDist);

	pEventDist->RegisterEvents(this, EPE_OverrideFootstepSoundScale, EPE_OverrideStealthEnergyParams);
}

void CSilentFeetPerk::HandleEvent(EPlayerPlugInEvent perkEvent, void* data)
{
	switch(perkEvent)
	{
	case EPE_OverrideFootstepSoundScale:
		{
			float* pSoundScale = static_cast<float*>(data);
			const CPerkManager::SPerkVars * perkVars = CPerkManager::GetInstance()->GetVars();
			(*pSoundScale) *= perkVars->perk_silentFeet_scaleFootstepSounds;

			CCCPOINT(Perk_SilentFeet_AdjustFootstep);
			break;
		}
	case EPE_OverrideStealthEnergyParams:
		{
			SNanoSuitEnergyParams *pEnergyParams = static_cast<SNanoSuitEnergyParams*>(data);

			const float suitEnergyScale = IsTier(eTierSPMaximum) ? clamp_tpl( 1.0f - (*m_cloakConsumptionScaleMaximum), 0.0f, 1.0f) : clamp_tpl( 1.0f - (*m_cloakConsumptionScale), 0.0f, 1.0f);
			pEnergyParams->consumptionRateMin *= suitEnergyScale;
			pEnergyParams->consumptionRateMax *= suitEnergyScale;
			break;
		}
	default:
		{
			CBasePerk::HandleEvent (perkEvent, data);
			break;
		}
	}
}


const void* CSilentFeetPerk::GetData(EPlayerPlugInData dataType)
{
	switch(dataType)
	{
	case EPD_MuteFootsteps:
		{
			m_muteFootsteps = IsTier(eTierOne);
			return &m_muteFootsteps;
		}
	case EPD_MuteJumping:
		{
			if( gEnv->bMultiplayer )
			{
				m_muteJumping = IsTier(eTierOne);
			}
			return &m_muteJumping;
		}
	case EPD_SilentFeetRange:
		{
			return m_killRange;
		}
	}

	return NULL;
}
