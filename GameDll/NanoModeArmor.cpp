/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2008.
-------------------------------------------------------------------------
$Id:$
$DateTime$
Description: Armor mode implementation
-------------------------------------------------------------------------
History:
- 10-3-2008: Created by Benito G.R.
- 20-10-2009: Renamed to armor mode

*************************************************************************/

#include "StdAfx.h"
#include "NanoSuit_v2.h"
#include "NanoModeArmor.h"
#include "Player.h"
#include "GameCodeCoverage/GameCodeCoverageTracker.h"
#include "GameRules.h"
#include "Battlechatter.h"
#include "Effects/GameEffects/NanoGlassGameEffect.h"
#include "AI/GameAIRecorder.h"
#include "LocalPlayerComponent.h"

CNanoModeArmor::CNanoModeArmor(CNanoSuit& nanoSuit)
: m_nanoSuit(nanoSuit)
, m_suitVoiceCounter(0)
, m_armorWasDisabledByHit(false)
, m_heavyArmorHitAbsorption(0.0f)
, m_lightArmorMeleeAbsorption(1.0f)
{
	// Initialise armour game effect
	SArmourGameEffectParams armourGameEffectParams;
	armourGameEffectParams.entityId = m_nanoSuit.GetOwner().GetEntityId();
	m_armourGameEffect.Initialise(&armourGameEffectParams);
}

CNanoModeArmor::~CNanoModeArmor()
{
	m_armourGameEffect.Release();
}

//-----------------------------------
void CNanoModeArmor::Release()
{
	delete this;
}

//-------------------------------------
void CNanoModeArmor::Reset()
{
	m_suitVoiceCounter = 0;
}

//-------------------------------------
void CNanoModeArmor::Activate(bool activate)
{
	if(activate)
	{
		CCCPOINT(Nanosuit_ArmorMode_On);

		const SNanoSuitProperties& properties = m_nanoSuit.m_nanoSuitParams.GetModePropertiesMod(GetType());

		SNanoSuitProperties modifiedProperties(properties);
		ModifiedNanoSuitProperties(modifiedProperties);

		m_nanoSuit.m_suitGameParams.ApplyGameParametersMods(modifiedProperties);

		const SNanoSuitEnergyParams& energyParams = m_nanoSuit.m_nanoSuitParams.GetModeEnergyMod(GetType());

		SNanoSuitEnergyParams modifiedEnergyParams(energyParams);
		ModifiedNanoSuitEnergyParams(modifiedEnergyParams);

		m_nanoSuit.m_suitGameParams.GetEnergy().PatchModeModifiers(modifiedEnergyParams);

		ApplySuitModulesArmorModifiers();

		RecordAIComment(m_nanoSuit.GetOwner().GetEntityId(), "Suit Change: Armor");

		BATTLECHATTER(BC_ArmorMode, m_nanoSuit.GetOwner().GetEntityId());

		m_armorWasDisabledByHit = false;
	}
	else
	{
		CCCPOINT(Nanosuit_ArmorMode_Off);

		m_nanoSuit.CancelSuitActionSoundsByName("AfterActivate_Armor");

		m_nanoSuit.m_suitGameParams.GetEnergy().RestoreToDefaultModifiers();
		m_nanoSuit.m_suitGameParams.RestoreDefaultParameters();

		m_heavyArmorHitAbsorption = 0.0f;
		m_lightArmorMeleeAbsorption = 1.0f;
	}

	// Set active status of armour mode in nano glass game effect
	if(m_nanoSuit.GetOwner().IsClient())
	{
		CNanoGlassGameEffect* pNanoGlassGameEffect = g_pGame->GetNanoGlassGameEffect();
		if(pNanoGlassGameEffect)
		{
			pNanoGlassGameEffect->SetArmourMode(activate);
		}
	}

	m_nanoSuit.ActivateSuitStateByName("ArmorModeON", activate);
}

//---------------------------------
void CNanoModeArmor::ModifiedNanoSuitProperties(SNanoSuitProperties& modifiedProperties) const
{
	if(m_nanoSuit.m_suitOwner.IsPerkActive(ePerk_ArmorEfficiency))
	{
		CBasePerk * pPerkInstance = m_nanoSuit.m_suitOwner.GetPerkInstance(ePerk_ArmorEfficiency);

		const CPerkManager::SPerkVars* perkVars = CPerkManager::GetInstance()->GetVars();
		if(pPerkInstance->IsTier(CBasePerk::eTierTwo))
		{
			modifiedProperties.speedScale *= perkVars->perk_ArmorEfficiency_scaleMovementSpeed;
		}
		else if ((gEnv->bMultiplayer == false) && pPerkInstance->IsTier(CBasePerk::eTierSPMaximum))
		{
			modifiedProperties.speedScale *= perkVars->perk_ArmorEfficiency_scaleMovementSpeed_Maximum;
		}
	}
	else if (m_nanoSuit.m_suitOwner.IsPerkActive(ePerk_HeavyArmor))
	{
		CBasePerk * pPerkInstance = m_nanoSuit.m_suitOwner.GetPerkInstance(ePerk_HeavyArmor);

		const CPerkManager::SPerkVars* perkVars = CPerkManager::GetInstance()->GetVars();
		if((gEnv->bMultiplayer == false) && pPerkInstance->IsTier(CBasePerk::eTierSPMaximum))
		{
			modifiedProperties.speedScale *= perkVars->perk_HeavyArmor_scaleMovementSpeed_Maximum;
		}
		else
		{
			modifiedProperties.speedScale *= perkVars->perk_HeavyArmor_scaleMovementSpeed;
		}
	}

	if(m_nanoSuit.m_suitOwner.GetPerkData<bool>(EPD_SuitBoostActive))
	{
		if(gEnv->bMultiplayer)
		{
			modifiedProperties = m_nanoSuit.m_nanoSuitParams.GetModePropertiesMod(eNanoSuitMode_Default);
		}
		else
		{
			// Remove any speed penalty when supercharged
			modifiedProperties.speedScale = 0.0f;
			modifiedProperties.sprintSpeedScale = 0.0f;
			modifiedProperties.crouchSpeedScale = 0.0f;
			modifiedProperties.rotationSpeedScale = 0.0f;
			modifiedProperties.strafeSpeedScale = 0.0f;
		}
	}
}

//---------------------------------
void CNanoModeArmor::ModifiedNanoSuitEnergyParams(SNanoSuitEnergyParams& modifiedEnergyParams) const
{
	if(m_nanoSuit.GetOwner().IsPerkActive(ePerk_ArmorEfficiency))
	{
		const CPerkManager::SPerkVars* perkVars = CPerkManager::GetInstance()->GetVars();

		if (gEnv->bMultiplayer)
		{
			modifiedEnergyParams.consumptionRateMin *= perkVars->perk_ArmorEfficiency_scaleEnergyDrain;
			modifiedEnergyParams.consumptionRateMax *= perkVars->perk_ArmorEfficiency_scaleEnergyDrain;
		}
		else
		{
			CBasePerk* pPerk = m_nanoSuit.GetOwner().GetPerkInstance(ePerk_ArmorEfficiency);
			CRY_ASSERT(pPerk != NULL);

			if (pPerk->IsTier(CBasePerk::eTierSPMaximum))
			{
				modifiedEnergyParams.consumptionRateMin *= perkVars->perk_ArmorEfficiency_scaleEnergyDrain_Maximum;
				modifiedEnergyParams.consumptionRateMax *= perkVars->perk_ArmorEfficiency_scaleEnergyDrain_Maximum;
			}
			else
			{
				modifiedEnergyParams.consumptionRateMin *= perkVars->perk_ArmorEfficiency_scaleEnergyDrain;
				modifiedEnergyParams.consumptionRateMax *= perkVars->perk_ArmorEfficiency_scaleEnergyDrain;
			}
		}
	}
}

//---------------------------------
void CNanoModeArmor::ApplySuitModulesArmorModifiers()
{
	if (gEnv->bMultiplayer == false)
	{
		if(m_nanoSuit.GetOwner().IsPerkActive(ePerk_HeavyArmor))
		{
			CBasePerk* pPerk = m_nanoSuit.GetOwner().GetPerkInstance(ePerk_HeavyArmor);
			if (pPerk != NULL)
			{
				m_heavyArmorHitAbsorption = pPerk->IsTier(CBasePerk::eTierSPMaximum) ? CPerkManager::GetInstance()->GetVars()->perk_HeavyArmor_energyHitAbsorption_Maximum : 
					CPerkManager::GetInstance()->GetVars()->perk_HeavyArmor_energyHitAbsorption;
			}
		}

		if(m_nanoSuit.GetOwner().IsPerkActive(ePerk_ArmorEfficiency))
		{
			CBasePerk* pPerk = m_nanoSuit.GetOwner().GetPerkInstance(ePerk_ArmorEfficiency);
			if (pPerk != NULL)
			{
				m_lightArmorMeleeAbsorption = pPerk->IsTier(CBasePerk::eTierSPMaximum) ? CPerkManager::GetInstance()->GetVars()->perk_ArmorEfficiency_scaleMeleeAbsorption_Maximum : 
					CPerkManager::GetInstance()->GetVars()->perk_ArmorEfficiency_scaleMeleeAbsorption;
			}
		}
	}
}

//---------------------------------
void CNanoModeArmor::Update(float frameTime)
{

}

//-------------------------------------
void CNanoModeArmor::ProcessEvent(const SNanoSuitEvent& event)
{

	switch(event.event)
	{
		case eNanoSuitEvent_ONAFTER_MODE_ACTIVATION:
			{
				if (m_nanoSuit.GetGameParams().IsSuitFlagSet(eNanoSuitFlag_AutoArmour))
				{
					m_nanoSuit.ProcessSuitActionByName("AfterActivate_AutoArmor");
				}
				else
				{
					const CNanoSuitParams::SSuitVoiceParams& voiceParams = m_nanoSuit.GetNanoSuitParams().GetVoiceParams();
					const bool playSuitVoice = voiceParams.IsUnlimited() || (m_suitVoiceCounter < voiceParams.maxRepetitions);
					if(playSuitVoice)
					{
						m_nanoSuit.ProcessSuitActionByName("AfterActivate_Armor");
						m_suitVoiceCounter++;
					}
					
				}
			}			
			break;

		case eNanoSuitEvent_MELEE:
			if( event.sParam )
			{
				m_nanoSuit.ProcessSuitActionByName(event.sParam);
			}
			else
			{
				m_nanoSuit.ProcessSuitActionByName( (event.bParam || gEnv->bMultiplayer) ? "Melee_Boosted" : "Melee");
			}
			break;

		case eNanoSuitEvent_KICK:
			{
				m_nanoSuit.ProcessSuitActionByName( (event.bParam || gEnv->bMultiplayer) ? "Kick_Boosted" : "Melee");
			}
			break;

		case eNanoSuitEvent_PERK_STAMP:
			{
				m_nanoSuit.ProcessSuitActionByName("Perk_Stamp");
			}
			break;

		case eNanoSuitEvent_EXPLOSION:
		case eNanoSuitEvent_HIT:
			{
				// energy-consumption on hit moved Server-side for MP -- see CGameRulesMPDamageHandling::SvOnHit(), CPlayer::GetNanoSuitDamageMultiplierAndEnergyDrain(), CNanoSuit::GetDamageAbsorptionAndEnergyReductionEx(), etc.
				if (!gEnv->bMultiplayer)
				{
					const bool superCharged = m_nanoSuit.GetOwner().IsPerkActive(ePerk_TeamSuitBoost);
					if(!superCharged)
					{
						const CNanoSuitParams::SArmorParams& armorParams = m_nanoSuit.m_nanoSuitParams.GetArmorModeParams();
						SNanoSuitEnergy& suitEnergy = m_nanoSuit.m_suitGameParams.GetEnergy();
						const SNanoSuitProperties& suitModeProperties = m_nanoSuit.m_suitGameParams.GetProps();

						const float lightArmorMeleeScale = (event.bParam) ? m_lightArmorMeleeAbsorption : 1.0f;
						const float heavyArmorScale = clamp_tpl( 1.0f - m_heavyArmorHitAbsorption, 0.0f, 1.0f);
						const float energyConsumedByHit = clamp_tpl(event.fParam * armorParams.energyCostPerHitPoint * heavyArmorScale * lightArmorMeleeScale, armorParams.minEnergyCostPerHit, armorParams.maxEnergyCostPerHit);
						const float currentEnergy = suitEnergy.Get();

						if (currentEnergy > energyConsumedByHit)
						{
							suitEnergy.AddImmediateConsumption(energyConsumedByHit);
						}
						else
						{
							m_armorWasDisabledByHit = true;
							suitEnergy.AddImmediateConsumption(energyConsumedByHit);
						}
					}

					// player's squadmates mimicking nanosuit modifications
					IEntity *pOwner = m_nanoSuit.GetOwner().GetEntity();
					IAIObject *pOwnerAI = pOwner ? pOwner->GetAI() : NULL;
					//Send event randomly to restrict how often AI is notified of armored player being hit
					if (pOwnerAI)
					{
						float randomNum = (float)cry_rand()/(float)RAND_MAX;
						if(randomNum < 0.15)
							pOwnerAI->Event(AIEVENT_PLAYER_STUNT_ARMORED, 0);
					}

					m_armourGameEffect.ApplyHit();
				}

				// Show hit effect in armour mode nano glass post effect
				if(m_nanoSuit.GetOwner().IsClient())
				{
					CNanoGlassGameEffect* pNanoGlassGameEffect = g_pGame->GetNanoGlassGameEffect();
					if(pNanoGlassGameEffect)
					{
						pNanoGlassGameEffect->ApplyDamageToArmourMode();
					}

					if(CLocalPlayerComponent* pLocalPlayerComponent = m_nanoSuit.GetOwner().GetLocalPlayerComponent())
					{
						pLocalPlayerComponent->SetHasTakenDamageWithArmour();
					}
				}
			}
			break;
		case eNanoSuitEvent_ARMOR_DRAINED:
			{
				m_armourGameEffect.ApplyArmourDrained();
				break;
			}
		case eNanoSuitEvent_ARMOR_TAKE_DAMAGE:
			{
				m_armourGameEffect.ApplyHit();
				break;
			}
		default:
			break;
	}

}

//------------------------------------------
ENanoSuitDisableState CNanoModeArmor::GetDesiredDisableState() const
{
	return (m_armorWasDisabledByHit == false) ? eNanoSuitDisableState_Default : eNanoSuitDisableState_ArmorDamaged;
}

//-------------------------------------
ENanoSuitMode CNanoModeArmor::GetType() const
{
	return eNanoSuitMode_Armor;
}

//--------------------------------------------
void CNanoModeArmor::GetMemoryUsage(ICrySizer* s) const
{
	s->Add(*this);

}