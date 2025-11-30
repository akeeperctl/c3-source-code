/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2009.
-------------------------------------------------------------------------
$Id:$
$DateTime$
Description:  Energy management for suit
-------------------------------------------------------------------------
History:
- 18-9-2008: Created by Benito G.R.
-21-10-2009: Updated for new suit design energy management

*************************************************************************/

#include "StdAfx.h"
#include "NanoSuitDefs.h"
#include "GameCodeCoverage/GameCodeCoverageTracker.h"
#include "Utility/CryWatch.h"
#include "GameCVars.h"

#if !defined(_RELEASE)
	#define DEBUG_NANOSUIT_ENERGY
#endif

#ifdef DEBUG_NANOSUIT_ENERGY
	#include "GameConstantCVars.h"
#endif

void SNanoSuitEnergy::Update(const SUpdateContext& updateContext)
{
	if ((updateContext.suitState == eNanoSuitState_Normal) && (m_disabledTimeOut <= 0.f))
	{
		UpdateNormal(updateContext);
	}
	else
	{
		UpdateDisabled(updateContext);
	}

	ClearFrameValues();

	m_lastSuitState = updateContext.suitState;
}

//////////////////////////////////////////////////////////////////////////
void SNanoSuitEnergy::UpdateNormal(const SUpdateContext& updateContext)
{
#ifdef DEBUG_NANOSUIT_ENERGY
	if(g_pGameCVars->pl_debug_energyConsumption)
	{
		CryWatch("Consumption Rate: %.4f", GetFrameConsumption(updateContext) / max(FLT_EPSILON, updateContext.frameTime));
	}
#endif 

	const float frameEnergyConsumption = (m_dynamicEnergyImmediate + GetFrameConsumption(updateContext)) * m_dynamicScaleEnergy;
	float energyRecharge = 0.0f;
	m_recharging = false;

	CTimeValue now = gEnv->pTimer->GetFrameStartTime();

	if(frameEnergyConsumption > 0.0f)
	{
		CCCPOINT_IF(frameEnergyConsumption > 0.0f, Nanosuit_EnergyReduced);
		m_lastConsumptionTime = gEnv->pTimer->GetFrameStartTime();
	}
	else
	{
		float fTimeDiff = (now.GetSeconds() - m_lastConsumptionTime.GetSeconds());
		if(fTimeDiff > m_currentRegenerationDelay)
		{
			m_currentRegenerationDelay = min(m_desiredRegenerationDelay, fTimeDiff);

			energyRecharge = GetEnergyRecharge(updateContext);
			m_recharging = m_currentEnergy < m_baseParams.maximumEnergy;
			CCCPOINT_IF(m_recharging, Nanosuit_EnergyRecharging);
		}
	}

	m_currentEnergy = clamp_tpl( m_currentEnergy - frameEnergyConsumption + energyRecharge , 0.0f , m_baseParams.maximumEnergy);

#ifdef DEBUG_NANOSUIT_ENERGY
	if (GetGameConstCVar(g_infiniteSuitEnergy))
	{
		m_currentEnergy = m_baseParams.maximumEnergy;
	}
#endif
	//const float white[4] = {1.0f, 1.0f, 1.0f, 1.0f};
	//gEnv->pRenderer->Draw2dLabel(50.0f, 150.0f, 2.0f, white, false, "Energy Normal: %.2f", m_currentEnergy);
}

//////////////////////////////////////////////////////////////////////////
void SNanoSuitEnergy::ForceApplyEnergyDrain()
{
	float energyDrain = (m_dynamicEnergyImmediate * m_dynamicScaleEnergy);
	m_currentEnergy = clamp_tpl(m_currentEnergy - energyDrain, 0.f, m_baseParams.maximumEnergy);
	m_dynamicEnergyImmediate = 0.f;
	m_dynamicEnergyImmediateNoNetSync = 0.f;
}

//////////////////////////////////////////////////////////////////////////
void SNanoSuitEnergy::UpdateDisabled(const SUpdateContext& updateContext)
{
	if (!m_isPermanentlyDisabled)
	{
		m_disabledTimeOut = max(m_disabledTimeOut - updateContext.frameTime, 0.0f);
		if (m_disabledTimeOut <= 0)
		{
			m_recharging = true;
			float energyRecharge = GetEnergyRecharge(updateContext);
			m_currentEnergy = clamp_tpl( m_currentEnergy + energyRecharge , 0.0f , m_baseParams.maximumEnergy);
		}
		else
		{
			m_currentEnergy = 0.0f;
		}
	}
	else
	{
		m_currentEnergy = 0.0f;
	}

	m_lastConsumptionTime = 0.0f;
	//const float white[4] = {1.0f, 1.0f, 1.0f, 1.0f};
	//gEnv->pRenderer->Draw2dLabel(50.0f, 150.0f, 2.0f, white, false, "Disabled timeout: %.2f", m_disabledTimeOut);
}

//////////////////////////////////////////////////////////////////////////
float SNanoSuitEnergy::GetEnergyRecharge(const SUpdateContext& updateContext)
{
	return m_baseParams.regenerationRate * updateContext.frameTime * updateContext.rechargeRateScale;
}

//////////////////////////////////////////////////////////////////////////
float SNanoSuitEnergy::GetFrameConsumption(const SUpdateContext& updateContext) const
{
	//This ones allows for consumption in default mode only sprinting (or sliding) (so we don't need special stuff for it, and all works unified in the same way)
	//Note [Benito]: If we go for no energy consumption for sprinting at all in SP and MP, we could remove the extra check here
	const float frameConsumptionModeFactor = ((updateContext.suitMode != eNanoSuitMode_Default) || (updateContext.sprinting || updateContext.sliding)) ? 1.0f : 0.0f;
	
	if(g_pGameCVars->g_infiniteCloak == 1 && updateContext.suitMode == eNanoSuitMode_Stealth)
	{
		return 0.f;
	}

	const bool shouldScaleToSpeed = (m_maxSpeedReferenceForConsumption > 0.0f);
	float frameConsumption = 0.0f;

	if (shouldScaleToSpeed)
	{
		assert(m_consumptionRateMin <= m_consumptionRateMax);
		assert(m_speedToConsumptionRateCurve > 0.0f);

		float speedFactor = min(1.f, powf(updateContext.movementSpeed / m_maxSpeedReferenceForConsumption, m_speedToConsumptionRateCurve));

		frameConsumption = (m_consumptionRateMin + (speedFactor * (m_consumptionRateMax - m_consumptionRateMin))) * updateContext.frameTime;
	}
	else
	{
		frameConsumption = m_consumptionRateMax * updateContext.frameTime;
	}

	frameConsumption *= frameConsumptionModeFactor;

	if (updateContext.isIronSightStable)
	{
		frameConsumption += m_baseParams.ironsightStabilizationRate * updateContext.holdBreathConsumptionScale * updateContext.frameTime;
	}

	if (updateContext.inNanoVision)
	{
		frameConsumption += m_baseParams.nanoVisionRate * updateContext.nanoVisionCostScale * updateContext.frameTime;
	}

	return frameConsumption;
}

//////////////////////////////////////////////////////////////////////////
void SNanoSuitEnergy::PatchModeModifiers(const SNanoSuitEnergyParams& mods)
{
	m_consumptionRateMin = mods.consumptionRateMin;
	m_consumptionRateMax = mods.consumptionRateMax;
	m_maxSpeedReferenceForConsumption = mods.maxSpeedReferenceForConsumption;
	m_speedToConsumptionRateCurve = mods.speedToConsumptionRateCurve;
	m_desiredRegenerationDelay = mods.regenerationDelay;

	//Remains to highest delay, until it starts to regenerate
	m_currentRegenerationDelay = max(m_currentRegenerationDelay, m_desiredRegenerationDelay);
}

//////////////////////////////////////////////////////////////////////////
void SNanoSuitEnergy::RestoreToDefaultModifiers()
{
	m_consumptionRateMin = m_baseParams.consumptionRateMin;
	m_consumptionRateMax = m_baseParams.consumptionRateMax;
	m_maxSpeedReferenceForConsumption = m_baseParams.maxSpeedReferenceForConsumption;
	m_speedToConsumptionRateCurve = m_baseParams.speedToConsumptionRateCurve;
	m_desiredRegenerationDelay = m_baseParams.regenerationDelay;

	//Remains to highest delay, until it starts to regenerate
	m_currentRegenerationDelay = max(m_currentRegenerationDelay, m_desiredRegenerationDelay);
}

//////////////////////////////////////////////////////////////////////////
void SNanoSuitEnergy::ForceRechargeTime( float fTime )
{
	m_currentRegenerationDelay = fTime;
}

//////////////////////////////////////////////////////////////////////////
void SNanoSuitEnergy::OnDisabled( bool isPermanent, bool isDefaultTime, float time )
{
	m_isPermanentlyDisabled = isPermanent;
	m_disabledTimeOut = isDefaultTime ? m_baseParams.disableTime : time;
}

//////////////////////////////////////////////////////////////////////////
void SNanoSuitEnergy::OnRebooted()
{
	m_isPermanentlyDisabled = false;
	m_disabledTimeOut = 0;
}


//////////////////////////////////////////////////////////////////////////
void SNanoSuitGameParameters::ApplyGameParametersMods(const SNanoSuitProperties& mod)
{
	int currentModIndex = -1;
	int currentBaseIndex = -1;


	int numProjectileAbsMods = mod.projectileEnergyCostPerHit.size();
	int numBaseProjectileAbs = m_propsBase.projectileEnergyCostPerHit.size();

	currentModIndex = 0;
	currentBaseIndex = 0;

	m_props.projectileEnergyCostPerHit.clear();
	m_props.projectileEnergyCostPerHit.reserve(numProjectileAbsMods + numBaseProjectileAbs); //reserve worse case scenario

	while(currentModIndex < numProjectileAbsMods && currentBaseIndex < numBaseProjectileAbs)
	{
		const SNanoSuitProperties::SProjectileEnergyCostPerHit& currentMod = mod.projectileEnergyCostPerHit[currentModIndex];
		const SNanoSuitProperties::SProjectileEnergyCostPerHit& currentBase = m_propsBase.projectileEnergyCostPerHit[currentBaseIndex];
		if(currentMod.projectileClassId < currentBase.projectileClassId)
		{
			m_props.projectileEnergyCostPerHit.push_back(currentMod);
			currentModIndex++;
		}
		else if(currentMod.projectileClassId == currentBase.projectileClassId)
		{
			float cost = currentMod.value + currentBase.value;
			m_props.projectileEnergyCostPerHit.push_back(SNanoSuitProperties::SProjectileEnergyCostPerHit(currentMod.projectileClassId, cost));
			currentModIndex++;
			currentBaseIndex++;
		}
		else
		{
			m_props.projectileEnergyCostPerHit.push_back(currentBase);
			currentBaseIndex++;
		}
	}

	for(; currentModIndex < numProjectileAbsMods; currentModIndex++)
	{
		m_props.projectileEnergyCostPerHit.push_back(mod.projectileEnergyCostPerHit[currentModIndex]);
	}

	for(; currentBaseIndex < numBaseProjectileAbs; currentBaseIndex++)
	{
		m_props.projectileEnergyCostPerHit.push_back(m_propsBase.projectileEnergyCostPerHit[currentBaseIndex]);
	}
	
	m_props.speedScale = m_propsBase.speedScale + mod.speedScale;
	m_props.sprintSpeedScale = m_propsBase.sprintSpeedScale + mod.sprintSpeedScale;
	m_props.strafeSpeedScale = m_propsBase.strafeSpeedScale + mod.strafeSpeedScale;
	m_props.crouchSpeedScale = m_propsBase.crouchSpeedScale + mod.crouchSpeedScale;
	m_props.rotationSpeedScale = m_propsBase.rotationSpeedScale + mod.rotationSpeedScale;
	m_props.superJumpScale = m_propsBase.superJumpScale + mod.superJumpScale;
	m_props.meleeStrengthScale = m_propsBase.meleeStrengthScale + mod.meleeStrengthScale;
	m_props.meleeStrengthVehicleScale = m_propsBase.meleeStrengthVehicleScale + mod.meleeStrengthVehicleScale;
	m_props.meleeDamageScale = m_propsBase.meleeDamageScale + mod.meleeDamageScale;
	m_props.throwStrengthScale = m_propsBase.throwStrengthScale + mod.throwStrengthScale;
	m_props.damageAbsorptionBase = m_propsBase.damageAbsorptionBase + mod.damageAbsorptionBase;
	m_props.damageAbsorptionMelee = m_propsBase.damageAbsorptionMelee + mod.damageAbsorptionMelee;
	m_props.hitReactionAbsorption = m_propsBase.hitReactionAbsorption + mod.hitReactionAbsorption;
	m_props.camouflage = m_propsBase.camouflage + mod.camouflage;
	m_props.noiseSupression = m_propsBase.noiseSupression + mod.noiseSupression;
	m_props.aiClassThreat = m_propsBase.aiClassThreat + mod.aiClassThreat;
}


//////////////////////////////////////////////////////////////////////////
const char* SNanoSuitGameParameters::ModeToAnimStringParam(ENanoSuitMode in_mode)
{
	static const char modeParamTable[eNanoSuitMode_Last][4] = {"tac", "pow", "sth"};

	assert((in_mode >= 0) && (in_mode < eNanoSuitMode_Last));
	return modeParamTable[in_mode];
}
