// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance - Husk Formation.
// ====
// ==== This system is used by the Mastermind to control the layout and damage
// ==== output of the Husk formation.
// ====
//


#include "StdAfx.h"

#include "MastermindInstanceHuskFormation.h"

#include "../MastermindConfig.h"

#include "Cry_GeoDistance.h"

#include "MastermindInstanceBuffing.h"
#include "MastermindInstance.h"
#include "../Module/MastermindModule.h"

#include "../../../MastermindHusk/MastermindHuskEntity.h"


namespace Mastermind
{


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- Globals -- Globals -- Globals -- Globals -- Globals -- Globals --
//
// ============================================================================
// ============================================================================
// ============================================================================

// How fast we can normally rotate the formation to synchronize with
// rotation of the entity (>= 0.0f) (in radians / second).
// This is basically used to make sure we don't 'snap' the formation immediately
// after leaving the weak-spot reveal formation.
static const float g_RotateWithEntityAngularVelocity = DEG2RAD(180.0f);

// How fast we can rotate towards the attention target (>= 0.0f) (in radians / second).
// We use this as a dampening factor because the attention target doesn't
// always move smoothly because of how fast/slow the AI system is updated.
static const float g_RotateTowardsAttentionTargetAngularVelocity = DEG2RAD(40.0f);

// The maximum allowed offset angle of the husk formation, relative to the forward
// direction of the Mastermind (>= 0.0f) (in radians).
static const float g_MaxHuskFormationOffsetAngleFromMastermindForwardVector = DEG2RAD(80.0f);


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- Globals -- Globals -- Globals -- Globals -- Globals -- Globals --
//
// ============================================================================
// ============================================================================
// ============================================================================


// ===[ Normal formation: (Rapid-Fire): ]===

// Note: this formation is also used to place the husk into their initial
// formation position after the resurrection sequence.


// The joint name numbers for the Husk on the right (in decreasing slot
// priority).
static const HuskJointNameNumber g_JointNumberNormalFormationRight[] =
{
	14, 12, 15, 11, 13,     // Lower group.
	19, 20, 16, 18, 17      // Upper group.
};

// The joint name numbers for the Husk on the left (in decreasing slot
// priority).
static const HuskJointNameNumber g_JointNumberNormalFormationLeft[] =
{
	 2,  4,  5,  3,  1,     // Lower group.
	10,  9,  7,  6,  8      // Upper group.
};


// The amount of joints in the Husk formation on the right (>= 0).
static const int g_JointNumberNormalFormationRightAmount = sizeof(g_JointNumberNormalFormationRight) / sizeof(g_JointNumberNormalFormationRight[0]);

// The amount of joints in the Husk formation on the right (>= 0).
static const int g_JointNumberNormalFormationLeftAmount = sizeof(g_JointNumberNormalFormationLeft) / sizeof(g_JointNumberNormalFormationLeft[0]);


// The formation joint indices for each slot of the formation on the right (in decreasing slot priority).
static FormationJointIndex g_NormalFormationRight_FormationJointIndices[g_JointNumberNormalFormationRightAmount];

// The formation joint indices for each slot of the formation on the left (in decreasing slot priority).
static FormationJointIndex g_NormalFormationLeft_FormationJointIndices[g_JointNumberNormalFormationLeftAmount];


// ===[ Normal formation: Heavy blast: ]===

// The joint name numbers for the Husk on the right (in decreasing slot
// priority).
static const HuskJointNameNumber g_JointNumberHeavyBlastFormationRight[] =
{
	15,						// Center husk! (see GetHeavyBlastFiringFromRightFormationJointIndex()).
	18, 16, 11,
	20, 14, 13,
	19, 12, 17
};

// The joint name numbers for the Husk on the left (in decreasing slot
// priority).
static const HuskJointNameNumber g_JointNumberHeavyBlastFormationLeft[] =
{
	 2,						// Center husk! (see GetHeavyBlastFiringFromLeftFormationJointIndex()).
	 8,  1, 10,
	 9,  4,  7,
	 3,  5,  6
};


// The amount of joints in the Husk formation on the right (>= 0).
static const int g_JointNumberHeavyBlastFormationRightAmount = sizeof(g_JointNumberHeavyBlastFormationRight) / sizeof(g_JointNumberHeavyBlastFormationRight[0]);

// The amount of joints in the Husk formation on the right (>= 0).
static const int g_JointNumberHeavyBlastFormationLeftAmount = sizeof(g_JointNumberHeavyBlastFormationLeft) / sizeof(g_JointNumberHeavyBlastFormationLeft[0]);


// The formation joint indices for each slot of the formation on the right (in decreasing slot priority).
static FormationJointIndex g_HeavyBlastFormationRight_FormationJointIndices[g_JointNumberHeavyBlastFormationRightAmount];

// The formation joint indices for each slot of the formation on the left (in decreasing slot priority).
static FormationJointIndex g_HeavyBlastFormationLeft_FormationJointIndices[g_JointNumberHeavyBlastFormationLeftAmount];


// ===[ Attack-over-wall formation: ]===

// The joint name numbers for the Husk on the right (in decreasing slot
// priority).
static const HuskJointNameNumber g_JointNumberRaisedFormationRight[] =
{
	20, 18, 13, 11, 12, 14, 19, 17, 16, 15
};

// The joint name numbers for the Husk on the left (in decreasing slot
// priority).
static const HuskJointNameNumber g_JointNumberRaisedFormationLeft[] =
{
	6, 7, 8, 5, 3, 4, 2, 10, 9, 1
};


// The amount of joints in the Husk formation on the right (>= 0).
static const int g_JointNumberRaisedFormationRightAmount = sizeof(g_JointNumberRaisedFormationRight) / sizeof(g_JointNumberRaisedFormationRight[0]);

// The amount of joints in the Husk formation on the right (>= 0).
static const int g_JointNumberRaisedFormationLeftAmount = sizeof(g_JointNumberRaisedFormationLeft) / sizeof(g_JointNumberRaisedFormationLeft[0]);


// The formation joint indices for each slot of the formation on the right (in decreasing slot priority).
static FormationJointIndex g_RaisedFormationRight_FormationJointIndices[g_JointNumberRaisedFormationRightAmount];

// The formation joint indices for each slot of the formation on the left (in decreasing slot priority).
static FormationJointIndex g_RaisedFormationLeft_FormationJointIndices[g_JointNumberRaisedFormationLeftAmount];


// ===[ Guard formation: ]===
// (= the anti-stealth formation where we fire EMPs).

// The joint name numbers for the Husk on the right (in decreasing slot
// priority).
static const HuskJointNameNumber g_JointNumberGuardFormationRight[] =
{
	20, 18, 19, 16, 17, 14, 13, 11, 15, 12	
};

// The joint name numbers for the Husk on the left (in decreasing slot
// priority).
static const HuskJointNameNumber g_JointNumberGuardFormationLeft[] =
{
	7, 6, 5, 10, 2, 1, 9, 8, 3, 4	
};


// The amount of joints in the Husk formation on the right (>= 0).
static const int g_JointNumberGuardFormationRightAmount = sizeof(g_JointNumberGuardFormationRight) / sizeof(g_JointNumberGuardFormationRight[0]);

// The amount of joints in the Husk formation on the right (>= 0).
static const int g_JointNumberGuardFormationLeftAmount = sizeof(g_JointNumberGuardFormationLeft) / sizeof(g_JointNumberGuardFormationLeft[0]);


// The formation joint indices for each slot of the formation on the right (in decreasing slot priority).
static FormationJointIndex g_GuardFormationRight_FormationJointIndices[g_JointNumberGuardFormationRightAmount];

// The formation joint indices for each slot of the formation on the left (in decreasing slot priority).
static FormationJointIndex g_GuardFormationLeft_FormationJointIndices[g_JointNumberGuardFormationLeftAmount];


// ===[ Weak-spot guard formation formation: ]===

// The joint name numbers for the Husks when they are covering the weak-spot
// (in decreasing slot priority).
static const HuskJointNameNumber g_JointNumberWeakSpotGuardFormation[] =
{
	14, 
	2, 7, 20, 19, 6, 
	11, 18, 4, 12, 10, 15, 5, 16, 9, 8, 13, 1, 17, 3
};


// The amount of joints in the Husk weak-spot guard formation (>= 0).
static const int g_JointNumberWeakSpotGuardFormationAmount = sizeof(g_JointNumberWeakSpotGuardFormation) / sizeof(g_JointNumberWeakSpotGuardFormation[0]);


// The formation joint indices for each slot of the weak-spot guard formation (in decreasing slot priority).
static FormationJointIndex g_WeakSpotGuardFormation_FormationJointIndices[g_JointNumberWeakSpotGuardFormationAmount];


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstanceHuskFormation -- ModuleInstanceHuskFormation --
//
// ============================================================================
// ============================================================================
// ============================================================================



ModuleInstanceHuskFormation::ModuleInstanceHuskFormation() :
	m_OwnerInstance(NULL)
	, m_FormationMode(fmUndefined)
	, m_FormationVariation(fvUndefined)
	, m_FormationChangeRequestTime(0.0f)
	, m_OpenFireRequestTime(0.0f)
	, m_ActivatedHuskOnRightSideFlag(true)
	, m_AttackOverWallNextCyleStartTime(0.0f)
	, m_HuskCountChangedSinceRedistributionFlag(false)
	, m_HuskCountChangedSinceRedistributionTimeIndex(0.0f)
	, m_LastRedistributionTimeIndex(0.0f)
	, m_DamageTakenSinceLastRedistribution(0.0f)
	, m_FormationWorldTransform(IDENTITY)
	, m_FormationWorldRotation(IDENTITY)
	, m_TowardsTargetWorldRotation(IDENTITY)
	, m_FiringFlag(false)
	, m_HandToHuskCombatLinkedEffect()
	, m_HeavyBlastHuskLinkedEffect()
	, m_HandCombatEffect()
	, m_HeavyBlastHuskCannotChargeEffects()
	, m_HeavyBlastHuskChargeUpEffectLeft()
	, m_HeavyBlastHuskChargeUpEffectRight()
	, m_HeavyBlastRightReassignmentTimeIndex(0.0f)
	, m_HeavyBlastLeftReassignmentTimeIndex(0.0f)
	, m_HeavyBlastHuskShootEffectLeft()
	, m_HeavyBlastHuskShootEffectRight()
	, m_HeavyBlastHuskShotFiredAtleastOnceFlag(false)
	, m_HeavyBlastHuskShotFiredLeftFlag(false)
	, m_HeavyBlastHuskShotFiredRightFlag(false)
	, m_EnergizeState(EnergizeState_Disabled)
	, m_UpperEnergizedHuskEntityIndex(-1)
	, m_EnergizationBeganTimeIndex(0.0f)
	, m_ShowHeavyBlastHuskLinkEffectsFlag(false)
{
	// Some sanity checks on the configuration.
	// Note: we no longer support multiple husk linked to a single bone.
	assert((g_JointNumberNormalFormationRightAmount + g_JointNumberNormalFormationLeftAmount) >= g_MastermindHuskJointAmount);
	assert((g_JointNumberHeavyBlastFormationRightAmount + g_JointNumberHeavyBlastFormationLeftAmount) >= g_MastermindHuskJointAmount);
	assert((g_JointNumberRaisedFormationRightAmount + g_JointNumberRaisedFormationLeftAmount) >= g_MastermindHuskJointAmount);
	assert((g_JointNumberGuardFormationRightAmount + g_JointNumberGuardFormationLeftAmount) >= g_MastermindHuskJointAmount);
	assert(g_MaxHusksAmount <= g_MastermindHuskJointAmount);
	assert(g_JointNumberWeakSpotGuardFormationAmount  >= g_MastermindHuskJointAmount);

	int index;
	for (index = 0 ; index < g_MaxHusksAmount ; index++)
	{
		m_EnergizedHuskEntityIDs[index] = (EntityId)0;
	}
}


ModuleInstanceHuskFormation::~ModuleInstanceHuskFormation()
{
}


// ============================================================================
//	Setup the husk formation controller.
//
//	In,out:		Pointer to the owner instance in which this object is stored
//				(NULL is invalid!)
//
void ModuleInstanceHuskFormation::Setup(MastermindModuleInstance* ownerInstance)
{
	assert(ownerInstance != NULL);
	m_OwnerInstance = ownerInstance;
	const MastermindModuleInstanceConfig& config = ownerInstance->GetConfig();

	m_FormationWorldRotation = ownerInstance->GetEntity()->GetWorldRotation();
	LookUpAllJoints();

	int index;
	for (index = 0 ; index < g_MaxHusksAmount ; index++)
	{
#if !defined(MASTERMIND_USE_LIGHTNING_ARCS_FOR_LINK_EFFECT)
		m_HandToHuskCombatLinkedEffect[index].SetParticleEffectName(config.m_LightningEffectBetweenHandsAndHusksInCombat.m_EffectName);
		m_HeavyBlastHuskLinkedEffect[index].SetParticleEffectName(config.m_LightningEffectHeavyBlastBetweenHusks.m_EffectName);
#else
		m_HandToHuskCombatLinkedEffect[index].SetLightningEffect(&config.m_LightningEffectBetweenHandsAndHusksInCombat);
		m_HeavyBlastHuskLinkedEffect[index].SetLightningEffect(&config.m_LightningEffectHeavyBlastBetweenHusks);
#endif
		m_HeavyBlastHuskCannotChargeEffects[index].SetParticleEffectName(config.m_EffectNameHeavyBlastCannotChargeHusk);
	}

	for (index = 0 ; index < MastermindHandIndex_TotalAmount ; index++)
	{
		m_HandCombatEffect[index].SetParticleEffectName(config.m_EffectNameHuskCombatHand);
	}

	m_HeavyBlastHuskChargeUpEffectRight.SetParticleEffectName(config.m_EffectNameHeavyBlastHuskChargeUp);
	m_HeavyBlastHuskChargeUpEffectLeft.SetParticleEffectName(config.m_EffectNameHeavyBlastHuskChargeUp);

	m_HeavyBlastHuskShootEffectLeft.SetParticleEffectName(config.m_EffectNameHeavyBlastShot);
	m_HeavyBlastHuskShootEffectRight.SetParticleEffectName(config.m_EffectNameHeavyBlastShot);
}


// ============================================================================
//	The module instance in being destroyed.
//
void ModuleInstanceHuskFormation::Destroy()
{
	PurgeAllEffects();
}


void ModuleInstanceHuskFormation::Serialize(TSerialize ser)
{
	ser.BeginGroup("ModuleInstanceHuskFormation");
	
	assert(false); // TODO!
		
	ser.EndGroup();
}


// ============================================================================
//	Progress the husk formation controller.
//
//	In:		The amount of time that has passed since the last update (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceHuskFormation::Update(const float frameTime)
{
	ProgressFormationMode();
	ProgressCombatEffects();
	ProgressHuskRedistribution();
	ProgressHuskFormationRotationAdjust(frameTime);
}


// ============================================================================
//	Apply the default formation distribution after resurrection.
//
void ModuleInstanceHuskFormation::ApplyDefaultFormationDistributionAfterResurrection()
{
	RedistributeHusks(HuskRedistribution_NormalFormation);
}


// ============================================================================
//	Select a husk formation by its ID.
//
//	This function will setup the initial formation 
//
//	In:		The husk formation mode ID (fmUndefined is invalid!)
//	In:		The optional husk formation variation ID (fvUndefined will ignore).
//
void ModuleInstanceHuskFormation::SelectFormationMode(
	const FormationMode formationMode, const FormationVariation formationVariation)
{
	assert(m_OwnerInstance != NULL);

	if ( (m_FormationMode == formationMode) && (m_FormationVariation == formationVariation) )
	{
		return;
	}

	switch (m_FormationMode)
	{
	case fmUndefined:
		break;

	case fmFlux:
		break;

	case fmNormal:
		StopAllHeavyBlastLinkingEffects();
		StopAllHeavyBlastCannotChargeHuskEffects();
		m_HeavyBlastHuskChargeUpEffectRight.StopEmitter();
		m_HeavyBlastHuskChargeUpEffectLeft.StopEmitter();
		m_HeavyBlastHuskShootEffectLeft.StopEmitter();
		m_HeavyBlastHuskShootEffectRight.StopEmitter();
		SetEnergizeState(EnergizeState_Disabled);
		m_ShowHeavyBlastHuskLinkEffectsFlag = false;
		break;

	case fmGuard:
	case fmShield:
	case fmRaised:
	case fmKamikaze:
	case fmResurrection:
		break;
	
	default:
		// We should never get here!
		assert(false);
		break;
	}

	const FormationMode oldFormationMode = m_FormationMode;

	m_FormationMode = formationMode;
	m_FormationVariation = formationVariation;
	m_FormationChangeRequestTime = gEnv->pTimer->GetCurrTime();

	ResetRedistributionTriggers();

	switch (formationMode)
	{	
	case fmFlux:
		SelectFluxFormation();
		break;
	
	case fmNormal:
		SelectNormalFormation(oldFormationMode);
		break;

	case fmGuard:
		SelectGuardFormation();
		break;

	case fmShield:
		SelectShieldFormation();		
		break;

	case fmRaised:
		SelectRaisedFormation();
		break;

	case fmKamikaze:
		SelectKamikazeFormation();		
		break;

	case fmResurrection:
		SelectResurrectionFormation();		
		break;

	case fmUndefined:
	default:
		// We should never get here!
		assert(false);
		DisallowFiring();
		break;
	}	
}


// ============================================================================
//	Energize: Stop all effects.
//
void ModuleInstanceHuskFormation::StopAllEnergizeEffects()
{
	SetEnergizeState(EnergizeState_Disabled);
}


// ============================================================================
//	Energize: Charge up hands.
//
void ModuleInstanceHuskFormation::EnergizeHands()
{
	SetEnergizeState(EnergizeState_Hands);
}


// ============================================================================
//	Energize: Transfer energy from hands to the Husks.
//
void ModuleInstanceHuskFormation::TransferEnergyFromHandsToHusks()
{
	SetEnergizeState(EnergizeState_TransferToHusks);
}


// ============================================================================
//	Energize: Husks are energized.
//
void ModuleInstanceHuskFormation::EnergizeHusks()
{
	SetEnergizeState(EnergizeState_Husks);
}


void ModuleInstanceHuskFormation::EnergizeBetweenHusksForHeavyBlast()
{
	m_ShowHeavyBlastHuskLinkEffectsFlag = true;
}


// ============================================================================
//	Allow the Husks to open fire.
//
void ModuleInstanceHuskFormation::OpenFire()
{
	if (m_FiringFlag)
	{
		assert(false);
		return;
	}

	m_OpenFireRequestTime = gEnv->pTimer->GetCurrTime();

	m_FiringFlag = true;
	switch (m_FormationMode)
	{	
	case fmFlux:
	case fmKamikaze:
	case fmResurrection:
	case fmShield:
	case fmGuard:
		DisallowFiring();
		break;

	case fmNormal:
		NormalFormationOpenFire();
		break;

	case fmRaised:
		RaisedFormationOpenFire();
		break;

	case fmUndefined:
	default:
		// We should never get here!
		assert(false);
		DisallowFiring();
		break;
	}
}


// ============================================================================
//	Disallow the Husks to fire (if needed).
//
void ModuleInstanceHuskFormation::HoldFire()
{
	m_FiringFlag = false;
	DisallowFiring();
}


// ============================================================================
//	Trigger a weapon (signaling that it can fire).
//
//	In:		The weapon trigger ID (an invalid one will be ignored).
//
void ModuleInstanceHuskFormation::TriggerWeapon(const WeaponTrigger weaponTrigger)
{
	switch (weaponTrigger)
	{
	case WeaponTrigger_HeavyBlastLeft:
		if (CanPerformAttack(AttackID_HeavyBlastLeft))
		{
			MastermindHusk::CMastermindHuskEntity* huskExtension = FireHeavyBlastFromFormationJoint(
				GetHeavyBlastFiringFromLeftFormationJointIndex());
			IEntity* huskEntity = NULL;
			if (huskExtension != NULL)
			{
				huskEntity = huskExtension->GetEntity();
			}

			// Restart the particle emitter.
			m_HeavyBlastHuskShootEffectLeft.StopEmitter();
			if (huskEntity != NULL)
			{
				m_HeavyBlastHuskShootEffectLeft.SetPosition(huskEntity->GetWorldPos());
				m_HeavyBlastHuskShotFiredLeftFlag = true;
				m_HeavyBlastHuskShotFiredAtleastOnceFlag = true;
			}			
		}
		break;

	case WeaponTrigger_HeavyBlastRight:
		if (CanPerformAttack(AttackID_HeavyBlastRight))
		{
			MastermindHusk::CMastermindHuskEntity* huskExtension = FireHeavyBlastFromFormationJoint(
				GetHeavyBlastFiringFromRightFormationJointIndex());
			IEntity* huskEntity = NULL;
			if (huskExtension != NULL)
			{
				huskEntity = huskExtension->GetEntity();
			}

			// Restart the particle emitter.
			m_HeavyBlastHuskShootEffectRight.StopEmitter();
			if (huskEntity != NULL)
			{
				m_HeavyBlastHuskShootEffectRight.SetPosition(huskEntity->GetWorldPos());
				m_HeavyBlastHuskShotFiredRightFlag = true;
				m_HeavyBlastHuskShotFiredAtleastOnceFlag = true;
			}			
		}
		break;

	default:
		assert(false);
		break;
	}
}


// ============================================================================
//	Query if the Mastermind can perform a specific attack.
//
//	In:		The attack ID (an invalid ID will abort!)
//
//	Returns:	True if the attack can be performed; otherwise false.
//
bool ModuleInstanceHuskFormation::CanPerformAttack(const Mastermind::AttackID attackID) const
{
	switch (attackID)
	{
	case Mastermind::AttackID_HeavyBlastLeft:
		{
			if ( (m_FormationMode != fmNormal) || (m_FormationVariation != fvNormalHeavyBlast) )
			{
				return false;
			}
			const FormationJointIndex formationJointIndex = GetHeavyBlastFiringFromLeftFormationJointIndex();
			MastermindHusk::CMastermindHuskEntity* huskEntityExtention = GetFirstLivingHuskLinkedToFormationJointIndex(formationJointIndex);
			if (huskEntityExtention == NULL)
			{
				return false;
			}
			// Do not allow the center husk to fire until it has actually reached the center
			// of the formation.
			ModuleInstanceHuskInfos::const_iterator iter = m_OwnerInstance->FindHuskEntityIter(huskEntityExtention->GetEntityId());
			if (iter == m_OwnerInstance->GetHuskEntityEndIter())
			{
				return false;
			}
			if (iter->m_FormationTransitionInfo.m_State != JointTransState_None)
			{
				return false;
			}
		}
		break;

	case Mastermind::AttackID_HeavyBlastRight:
		{
			if ( (m_FormationMode != fmNormal) || (m_FormationVariation != fvNormalHeavyBlast) )
			{
				return false;
			}
			const FormationJointIndex formationJointIndex = GetHeavyBlastFiringFromRightFormationJointIndex();
			MastermindHusk::CMastermindHuskEntity* huskEntityExtention = GetFirstLivingHuskLinkedToFormationJointIndex(formationJointIndex);
			if (huskEntityExtention == NULL)
			{
				return false;
			}
			// Do not allow the center husk to fire until it has actually reached the center
			// of the formation.
			ModuleInstanceHuskInfos::const_iterator iter = m_OwnerInstance->FindHuskEntityIter(huskEntityExtention->GetEntityId());
			if (iter == m_OwnerInstance->GetHuskEntityEndIter())
			{
				return false;
			}
			if (iter->m_FormationTransitionInfo.m_State != JointTransState_None)
			{
				return false;
			}
		}
		break;

	default:
		// We should never get here!
		assert(false);
		return false;
	}

	return true;
}


// ============================================================================
//	Event: The Mastermind has taken damage.
//
//	In:		The amount of damage (>= 0.0f).
//
void ModuleInstanceHuskFormation::OnDamageTaken(const float damage)
{
	assert(damage >= 0.0f);

	m_DamageTakenSinceLastRedistribution += damage;
}


// ============================================================================
//	Event: A husk was removed from the formation.
//
void ModuleInstanceHuskFormation::HuskWasRemovedFromFormation()
{
	if (m_HuskCountChangedSinceRedistributionFlag)
	{
		return;
	}

	m_HuskCountChangedSinceRedistributionFlag = true;
	m_HuskCountChangedSinceRedistributionTimeIndex = gEnv->pTimer->GetFrameStartTime();
}


// ============================================================================
//	Get the formation joint index for the Husk on the right that will fire
//	the heavy blast.
//
//	Returns:	The formation joint index (-1 if invalid!)
//
FormationJointIndex ModuleInstanceHuskFormation::GetHeavyBlastFiringFromRightFormationJointIndex() const
{
	return g_HeavyBlastFormationRight_FormationJointIndices[0];
}


// ============================================================================
//	Get the formation joint index for the Husk on the left that will fire
//	the heavy blast.
//
//	Returns:	The formation joint index (-1 if invalid!)
//
FormationJointIndex ModuleInstanceHuskFormation::GetHeavyBlastFiringFromLeftFormationJointIndex() const
{
	return g_HeavyBlastFormationLeft_FormationJointIndices[0];
}


// ============================================================================
//	Get the formation joint index of the Husk from which we should fire
//	the directed EMP.
//
//	Returns:	The formation joint index (-1 if invalid!)
//
FormationJointIndex ModuleInstanceHuskFormation::GetDirectedEMPFiringFromFormationJointIndex() const
{
	return g_GuardFormationRight_FormationJointIndices[0];
}


// ============================================================================
//	Progress the current formation mode.
//
void ModuleInstanceHuskFormation::ProgressFormationMode()
{
	switch (m_FormationMode)
	{	
	case fmFlux:
	case fmResurrection:
		break;

	case fmNormal:
		ProgressNormalFormation();
		break;

	case fmGuard:
	case fmShield:
		break;

	case fmRaised:
		ProgressRaisedFormation();
		break;

	case fmKamikaze:
		break;

	case fmUndefined:
	default:
		// We should never get here!
		assert(false);
		DisallowFiring();
		break;
	}
}


// ============================================================================
//	Select flux formation mode.
//
void ModuleInstanceHuskFormation::SelectFluxFormation()
{
	DisallowFiring();
	SetAllHuskOrientationModes(MastermindHusk::OrientationMode_MastermindJoint);
}


// ============================================================================
//	Select normal formation mode.
//
//	In:		The previous formation mode (fmUndefined if unknown).
//
void ModuleInstanceHuskFormation::SelectNormalFormation(const FormationMode prevFormationMode)
{
	// Reset all the damage reduction factors first, so that for specific formation
	// variations we can override the damage reduction factors for specific husks.
	assert(m_OwnerInstance != NULL);
	m_OwnerInstance->SetNonDetachedHuskDamageReductionFactors(1.0f);

	switch (m_FormationVariation)
	{
	case fvUndefined:
	default:
		// We should never get here!
		assert(false);
		DisallowFiring();
		break;

	case fvDefault:
		DisallowFiring();
		break;

	case fvNormalRapidFire:
		SelectFormationNormalRapidFire(prevFormationMode);
		break;

	case fvNormalHeavyBlast:		
		SelectFormationNormalHeavyBlast();		
		break;
	}
}


// ============================================================================
//	Select normal formation: rapid fire.
//
//	In:		The previous formation mode (fmUndefined if unknown).
//
void ModuleInstanceHuskFormation::SelectFormationNormalRapidFire(const FormationMode prevFormationMode)
{
	assert(m_OwnerInstance != NULL);
	m_OwnerInstance->IncLockCounter();
	SelectFormationNormalRapidFireHelper(prevFormationMode);
	m_OwnerInstance->DecLockCounter();
}


// ============================================================================
//	Helper: Select normal formation: rapid fire.
//
//	In:		The previous formation mode (fmUndefined if unknown).
//
void ModuleInstanceHuskFormation::SelectFormationNormalRapidFireHelper(const FormationMode prevFormationMode)
{
	// Note: We never know how how many husks were added during a resurrection, so
	// always redistribute afterwards.
	if (m_HuskCountChangedSinceRedistributionFlag || 
		(prevFormationMode == fmResurrection)) 
	{
		RedistributeHusks(HuskRedistribution_NormalFormation);
	}	

	SetAllHuskOrientationModes(MastermindHusk::OrientationMode_LookAtTarget);
}


// ============================================================================
//	Select normal formation: heavy blast.
//
void ModuleInstanceHuskFormation::SelectFormationNormalHeavyBlast()
{
	assert(m_OwnerInstance != NULL);
	m_OwnerInstance->IncLockCounter();
	SelectFormationNormalHeavyBlastHelper();
	m_OwnerInstance->DecLockCounter();
}


// ============================================================================
//	Helper: Select normal formation: heavy blast.
//
void ModuleInstanceHuskFormation::SelectFormationNormalHeavyBlastHelper()
{
	DisallowFiring();

	// (A bit of an ugly way to suppress the shot effect until actually fired).
	m_HeavyBlastHuskShotFiredAtleastOnceFlag = false;
	m_HeavyBlastHuskShotFiredRightFlag = false;
	m_HeavyBlastHuskShotFiredLeftFlag = false;
	
	RedistributeHusks(HuskRedistribution_HeavyBlastFormation);

	SetAllHuskOrientationModes(MastermindHusk::OrientationMode_MastermindJoint);

	ConfigureCenterHuskRightHeavyBlastFormation();
	ConfigureCenterHuskLeftHeavyBlastFormation();
}


// ============================================================================
//	Select the guard formation.
//
void ModuleInstanceHuskFormation::SelectGuardFormation()
{
	DisallowFiring();

	assert(m_OwnerInstance != NULL);
	m_OwnerInstance->SetNonDetachedHuskDamageReductionFactors(1.0f);

	RedistributeHusks(HuskRedistribution_GuardFormation);	

	SetAllHuskOrientationModes(MastermindHusk::OrientationMode_MastermindJoint);
}


// ============================================================================
//	Select the shield formation.
//
void ModuleInstanceHuskFormation::SelectShieldFormation()
{
	DisallowFiring();

	assert(m_OwnerInstance != NULL);
	const MastermindModuleInstanceConfig& config = m_OwnerInstance->GetConfig();
	m_OwnerInstance->SetNonDetachedHuskDamageReductionFactors(config.m_HuskShieldFormationDamageReductionFactor);

	SetAllHuskOrientationModes(MastermindHusk::OrientationMode_MastermindJoint);
}


// ============================================================================
//	Select the raised formation (attack over wall).
//
void ModuleInstanceHuskFormation::SelectRaisedFormation()
{	
	DisallowFiring();

	assert(m_OwnerInstance != NULL);
	m_OwnerInstance->SetNonDetachedHuskDamageReductionFactors(1.0f);

	SetAllHuskOrientationModes(MastermindHusk::OrientationMode_LookAtTarget);

	RedistributeHusks(HuskRedistribution_RaisedFormation);
}


// ============================================================================
//	Select the kamikaze formation.
//
void ModuleInstanceHuskFormation::SelectKamikazeFormation()
{
	DisallowFiring();

	assert(m_OwnerInstance != NULL);
	m_OwnerInstance->SetNonDetachedHuskDamageReductionFactors(1.0f);

	SetAllHuskOrientationModes(MastermindHusk::OrientationMode_LookAtTarget);
}


// ============================================================================
//	Select the resurrection formation.
//
void ModuleInstanceHuskFormation::SelectResurrectionFormation()
{
	DisallowFiring();

	assert(m_OwnerInstance != NULL);
	m_OwnerInstance->SetNonDetachedHuskDamageReductionFactors(1.0f);
}


void ModuleInstanceHuskFormation::ProgressNormalFormation()
{
	switch (m_FormationVariation)
	{
	case fvUndefined:
	default:
		// We should never get here!
		assert(false);
		return;

	case fvDefault:
	case fvNormalRapidFire:
		break;

	case fvNormalHeavyBlast:
		ProgressFormationNormalHeavyBlast();
		break;
	}
}


void ModuleInstanceHuskFormation::ProgressFormationNormalHeavyBlast()
{
	ProgressFormationNormalHeavyBlastReassignment();

	EntityId rightPivotEntityID = (EntityId)0;
	EntityId leftPivotEntityID = (EntityId)0;

	if (m_FiringFlag || m_ShowHeavyBlastHuskLinkEffectsFlag)		
	{
		int nextEffectEntryIndex = 0;

		const FormationJointIndex pivotFormationJointIndexRight = GetHeavyBlastFiringFromRightFormationJointIndex();
		ProgressHeavyBlastHuskLinkingEffectPerGroup(
			Mastermind::AttackID_HeavyBlastRight,
			g_HeavyBlastFormationRight_FormationJointIndices, g_JointNumberHeavyBlastFormationRightAmount, 
			pivotFormationJointIndexRight,
			&nextEffectEntryIndex,
			&rightPivotEntityID);
		const FormationJointIndex pivotFormationJointIndexLeft = GetHeavyBlastFiringFromLeftFormationJointIndex();		
		ProgressHeavyBlastHuskLinkingEffectPerGroup(
			Mastermind::AttackID_HeavyBlastLeft,
			g_HeavyBlastFormationLeft_FormationJointIndices, g_JointNumberHeavyBlastFormationLeftAmount,
			pivotFormationJointIndexLeft,
			&nextEffectEntryIndex,
			&leftPivotEntityID);

		StopUnusedHeavyBlastLinkingEffects(nextEffectEntryIndex);
	}

	if (m_FiringFlag)
	{
		int nextEffectEntryIndex = 0;
		if (m_HeavyBlastHuskShotFiredAtleastOnceFlag)
		{			
			if (rightPivotEntityID == (EntityId)0)
			{
				ProgressHeavyBlastCannotChargeHuskEffectPerGroup(
					g_HeavyBlastFormationRight_FormationJointIndices, g_JointNumberHeavyBlastFormationRightAmount, 
					&nextEffectEntryIndex);
			}
			if (leftPivotEntityID == (EntityId)0)
			{
				ProgressHeavyBlastCannotChargeHuskEffectPerGroup(
					g_HeavyBlastFormationLeft_FormationJointIndices, g_JointNumberHeavyBlastFormationLeftAmount, 
					&nextEffectEntryIndex);
			}
		}
		StopUnusedHeavyBlastCannotChargeHuskEffects(nextEffectEntryIndex);

		IEntity* rightPivotEntity = gEnv->pEntitySystem->GetEntity(rightPivotEntityID);
		IEntity* leftPivotEntity = gEnv->pEntitySystem->GetEntity(leftPivotEntityID);		

		ProgressHeavyBlastChargeUpEffect( 
			rightPivotEntity, &m_HeavyBlastHuskChargeUpEffectRight);
		ProgressHeavyBlastChargeUpEffect( 
			leftPivotEntity,  &m_HeavyBlastHuskChargeUpEffectLeft);

		ProgressHeavyBlastShootEffect(
			rightPivotEntity, m_HeavyBlastHuskShotFiredRightFlag, &m_HeavyBlastHuskShootEffectRight);
		ProgressHeavyBlastShootEffect(
			leftPivotEntity, m_HeavyBlastHuskShotFiredLeftFlag, &m_HeavyBlastHuskShootEffectLeft);
	}
}


void ModuleInstanceHuskFormation::ProgressFormationNormalHeavyBlastReassignment()
{	
	const MastermindModuleInstanceConfig& config = m_OwnerInstance->GetConfig();

	const bool reassigningRightFlag = (m_HeavyBlastRightReassignmentTimeIndex.GetValue() != 0);
	if (reassigningRightFlag)
	{
		if (m_HeavyBlastRightReassignmentTimeIndex <= gEnv->pTimer->GetFrameStartTime())
		{
			m_HeavyBlastHuskShotFiredRightFlag = false;
			RedistributeHusks(HuskRedistribution_HeavyBlastFormation_Right);
			m_HeavyBlastRightReassignmentTimeIndex.SetValue(0);
		}
	}
	if (CanPerformAttack(AttackID_HeavyBlastRight))
	{
		m_HeavyBlastRightReassignmentTimeIndex.SetValue(0);
	}
	else
	{
		if (!reassigningRightFlag)
		{
			m_HeavyBlastRightReassignmentTimeIndex = gEnv->pTimer->GetFrameStartTime() + 
				CTimeValue(config.m_FormationNormalHeavyBlastReassignDelayUponCenterDestroyed);
		}
	}

	const bool reassigningLeftFlag = (m_HeavyBlastLeftReassignmentTimeIndex.GetValue() != 0);
	if (reassigningLeftFlag)
	{
		if (m_HeavyBlastLeftReassignmentTimeIndex <= gEnv->pTimer->GetFrameStartTime())
		{
			m_HeavyBlastHuskShotFiredLeftFlag = false;
			RedistributeHusks(HuskRedistribution_HeavyBlastFormation_Left);
			m_HeavyBlastLeftReassignmentTimeIndex.SetValue(0);
		}
	}
	if (CanPerformAttack(AttackID_HeavyBlastLeft))
	{
		m_HeavyBlastLeftReassignmentTimeIndex.SetValue(0);
	}
	else
	{
		if (!reassigningLeftFlag)
		{
			m_HeavyBlastLeftReassignmentTimeIndex = gEnv->pTimer->GetFrameStartTime() + 
				CTimeValue(config.m_FormationNormalHeavyBlastReassignDelayUponCenterDestroyed);
		}
	}
}


// ============================================================================
//	Progress the raised formation (attack over wall).
//
void ModuleInstanceHuskFormation::ProgressRaisedFormation()
{
	if (!m_FiringFlag)
	{
		return;
	}

	const float now = gEnv->pTimer->GetCurrTime();
	if (now < m_AttackOverWallNextCyleStartTime.GetSeconds())
	{
		return;
	}

	assert(m_OwnerInstance != NULL);
	const MastermindModuleInstanceConfig& config = m_OwnerInstance->GetConfig();

	int batchIndex;
	const int batchSize = config.m_FormationAttackOverWallHuskBatchSize;
	for (batchIndex = 0 ; batchIndex < batchSize ; batchIndex++)
	{
		const EntityId entityID = m_OwnerInstance->PickRandomHuskWithAttackModes(
			MastermindHusk::AttackMode_Disabled,	// Current attack mode.
			MastermindHusk::AttackMode_Disabled);	// Desired attack mode.
		MastermindHusk::CMastermindHuskEntity* huskEntity = m_OwnerInstance->GetHuskEntityExtension(entityID);
		if (huskEntity != NULL)
		{
			huskEntity->SetDesiredAttackMode(
				MastermindHusk::AttackMode_AttackOverWall,
				0.0f,		// Start firing immediately.
				config.m_FormationAttackOverWallHuskCycleFiringDuration,
				config.m_FormationAttackOverWallHuskCycleFiringDelay);
		}
	}

	// Tracking time like this so that even on low frame rates we will enable
	// all Husks that need to fire to actually open file.
	m_AttackOverWallNextCyleStartTime = CTimeValue(now) + 
		CTimeValue(config.m_FormationAttackOverWallInitialFireDelay);
}


bool ModuleInstanceHuskFormation::IsAllowedToRotateTowardsAttentionTarget() const
{
	assert(m_OwnerInstance != NULL);

	FormationMode formationMode = m_OwnerInstance->GetFormationMode();
	switch (formationMode)
	{
	case fmUndefined:
	case fmFlux:
	case fmNormal:
	case fmShield:
	case fmResurrection:
	case fmRaised:
		return true;

	case fmGuard:	
	case fmKamikaze:
		return false;

	default:
		break;
	}	

	// We should never get here!
	assert(false);
	return false;
}


void ModuleInstanceHuskFormation::ResetRedistributionTriggers()
{
	m_LastRedistributionTimeIndex = gEnv->pTimer->GetFrameStartTime();
	m_DamageTakenSinceLastRedistribution = 0.0f;
}


// ============================================================================
//	Allow the normal formation to open fire.
//
void ModuleInstanceHuskFormation::NormalFormationOpenFire()
{
	assert(m_FormationMode == fmNormal);
	switch (m_FormationVariation)
	{
	case fvUndefined:
	case fvDefault:
	default:
		// We should never get here!
		assert(false);
		DisallowFiring();
		break;

	case fvNormalRapidFire:
		FormationNormalRapidFireOpenFire();
		break;

	case fvNormalHeavyBlast:
		FormationNormalHeavyBlastOpenFire();
		break;
	}
}


// ============================================================================
//	Open fire normal formation: rapid fire.
//
void ModuleInstanceHuskFormation::FormationNormalRapidFireOpenFire()
{
	assert(m_OwnerInstance != NULL);
	m_OwnerInstance->IncLockCounter();
	FormationNormalRapidFireOpenFireHelper();
	m_OwnerInstance->DecLockCounter();
}


// ============================================================================
//	Helper: Open fire normal formation: rapid fire.
//
void ModuleInstanceHuskFormation::FormationNormalRapidFireOpenFireHelper()
{
	assert(m_OwnerInstance != NULL);
	const MastermindModuleInstanceConfig& config = m_OwnerInstance->GetConfig();
	assert(m_OwnerInstance->GetMaxHusksAmount() <= 
		(g_JointNumberNormalFormationRightAmount + g_JointNumberNormalFormationLeftAmount));

	DisallowFiring();

	const int batchSize = config.m_FormationNormalRapidFireHuskBatchSize;	
	if (batchSize <= 0)
	{
		assert(false);
		return;
	}
	const float cycleFiringDuration = config.m_FormationNormalRapidFireHuskCycleFiringDuration;
	const float cycleFiringDelay = config.m_FormationNormalRapidFireHuskCycleFiringDelay;
	const float nextBatchActivationDelay = config.m_FormationNormalRapidFireNextBatchDelay;

	float initialFiringDelay = config.m_FormationNormalRapidFireInitialFireDelay;

	int energizeIndex = 0;
	while (energizeIndex < g_MaxHusksAmount)
	{
		for (int batchIndex = 0 ; batchIndex < batchSize ; batchIndex++)
		{
			if (energizeIndex >= g_MaxHusksAmount)
			{
				break;
			}

			const EntityId huskEntityID = m_EnergizedHuskEntityIDs[energizeIndex];
			energizeIndex++;

			const FormationJointIndex formationJointIndex = m_OwnerInstance->GetFormationJointIndexOfHusk(huskEntityID);
			SetFiringDelaysForFormationJointIndex(
				MastermindHusk::AttackMode_NormalRapidFire,
				formationJointIndex,
				initialFiringDelay,	cycleFiringDuration, cycleFiringDelay);
		}
		
		if (nextBatchActivationDelay < 0.0f)
		{
			break;
		}
		else
		{
			initialFiringDelay += nextBatchActivationDelay;
		}
	}
}


// ============================================================================
//	Open fire normal formation: heavy blast.
//
void ModuleInstanceHuskFormation::FormationNormalHeavyBlastOpenFire()
{
	assert(m_OwnerInstance != NULL);
	m_OwnerInstance->IncLockCounter();
	FormationNormalHeavyBlastOpenFireHelper();
	m_OwnerInstance->DecLockCounter();
}


// ============================================================================
//	Helper: Open fire normal formation: heavy blast.
//
void ModuleInstanceHuskFormation::FormationNormalHeavyBlastOpenFireHelper()
{
	DisallowFiring();
}


// ============================================================================
//	Open fire raised formation (attack over wall).
//
void ModuleInstanceHuskFormation::RaisedFormationOpenFire()
{
	DisallowFiring();

	const MastermindModuleInstanceConfig& config = m_OwnerInstance->GetConfig();

	m_AttackOverWallNextCyleStartTime = m_OpenFireRequestTime + 
		CTimeValue(config.m_FormationAttackOverWallInitialFireDelay);
}


// ============================================================================
//	Disallow any Husk to fire.
//
void ModuleInstanceHuskFormation::DisallowFiring()
{
	assert(m_OwnerInstance != NULL);
	m_OwnerInstance->IncLockCounter();
	DisallowFiringHelper();
	m_OwnerInstance->DecLockCounter();
}


// ============================================================================
//	Helper: Disallow any Husk to fire.
//
void ModuleInstanceHuskFormation::DisallowFiringHelper()
{
	assert(m_OwnerInstance != NULL);
	const ModuleInstanceHuskInfos& huskInfos = m_OwnerInstance->GetHuskInfos();

	MastermindHusk::CMastermindHuskEntity *huskEntity = NULL;

	ModuleInstanceHuskInfos::const_iterator iter;
	ModuleInstanceHuskInfos::const_iterator iterEnd = huskInfos.end();
	for (iter = huskInfos.begin() ; iter != iterEnd; ++iter)
	{		
		huskEntity = m_OwnerInstance->GetHuskEntityExtension(iter->m_EntityID);
		if (huskEntity != NULL)
		{
			huskEntity->SetDesiredAttackMode(MastermindHusk::AttackMode_Disabled);
		}
	}
}


// ============================================================================
//	Set the firing delays for all entities that are linked with a certain
//	formation joint index.
//
//	In:		The attack mode (AttackMode_Undefined is invalid!)
//	In:		The formation index (-1 will abort!)
//	In:		The initial firing delay (>= 0.0f) (in seconds).
//	In:		The firing duration for each cycle (in seconds) (if -1.0f then 
//			indefinitely).
//	In:		The firing delay before the next cycle (in seconds) (if -1.0f then 
//			the weapon will	only fire once and then remain disabled).
//
void ModuleInstanceHuskFormation::SetFiringDelaysForFormationJointIndex(
	const MastermindHusk::AttackMode attackMode,
	const FormationJointIndex formationJointIndex,
	const float initialFiringDelay,
	const float cycleFiringDuration,
	const float cycleFiringDelay)
{
	assert(attackMode != MastermindHusk::AttackMode_Undefined);
	assert(m_OwnerInstance != NULL);

	ModuleInstanceHuskEntityIDs huskEntityIDs;

	m_OwnerInstance->RetrieveHuskEntitiesLinkedWithFormationJointIndex(
		formationJointIndex, &huskEntityIDs);
	
	int index;
	int size = huskEntityIDs.GetSize();
	MastermindHusk::CMastermindHuskEntity* huskEntity;
	for (index = 0 ; index < size ; index++)
	{
		huskEntity = m_OwnerInstance->GetHuskEntityExtension(huskEntityIDs[index]);
		if (huskEntity != NULL)
		{
			huskEntity->SetDesiredAttackMode(
				attackMode,
				initialFiringDelay, cycleFiringDuration, cycleFiringDelay);
		}
	}
}


// ============================================================================
//	Fire a heavy blast from a husk on a certain formation joint index.
//
//	In:		The formation joint index where we should find a living husk to
//			fire from (an invalid index will abort!)
//
//	Returns:	The entity extension of the Husks that will fire the shot or
//				NULL if we cannot fire.
//
MastermindHusk::CMastermindHuskEntity* ModuleInstanceHuskFormation::FireHeavyBlastFromFormationJoint(
	const FormationJointIndex formationJointIndex)
{	
	MastermindHusk::CMastermindHuskEntity* huskEntityExtension = GetFirstLivingHuskLinkedToFormationJointIndex(formationJointIndex);
	assert(huskEntityExtension != NULL);
	if (huskEntityExtension != NULL)
	{
		huskEntityExtension->SetDesiredAttackMode(MastermindHusk::AttackMode_NormalHeavyBlast, 
			0.0f,   // Allow firing immediately.
			0.1f);  // Only give a small window of opportunity to fire so that the weapon won't repeat.		
	}

	return huskEntityExtension;
}


// ============================================================================
//	Look-up all the joints for the various formations.
//
void ModuleInstanceHuskFormation::LookUpAllJoints()
{
	LookUpJoints(g_NormalFormationRight_FormationJointIndices, g_JointNumberNormalFormationRight, g_JointNumberNormalFormationRightAmount);
	LookUpJoints(g_NormalFormationLeft_FormationJointIndices,  g_JointNumberNormalFormationLeft,  g_JointNumberNormalFormationLeftAmount);

	LookUpJoints(g_HeavyBlastFormationRight_FormationJointIndices, g_JointNumberHeavyBlastFormationRight, g_JointNumberHeavyBlastFormationRightAmount);
	LookUpJoints(g_HeavyBlastFormationLeft_FormationJointIndices,  g_JointNumberHeavyBlastFormationLeft,  g_JointNumberHeavyBlastFormationLeftAmount);

	LookUpJoints(g_RaisedFormationRight_FormationJointIndices, g_JointNumberRaisedFormationRight, g_JointNumberRaisedFormationRightAmount);
	LookUpJoints(g_RaisedFormationLeft_FormationJointIndices,  g_JointNumberRaisedFormationLeft,  g_JointNumberRaisedFormationLeftAmount);

	LookUpJoints(g_GuardFormationRight_FormationJointIndices, g_JointNumberGuardFormationRight, g_JointNumberGuardFormationRightAmount);
	LookUpJoints(g_GuardFormationLeft_FormationJointIndices,  g_JointNumberGuardFormationLeft,  g_JointNumberGuardFormationLeftAmount);

	LookUpJoints(g_WeakSpotGuardFormation_FormationJointIndices, g_JointNumberWeakSpotGuardFormation, g_JointNumberWeakSpotGuardFormationAmount);
}


// ============================================================================
//	Look-up a group of joints.
//	
//	Out:	The destination joint ID container (NULL is invalid!)
//	In:		The source joint numbers (NULL is invalid!)
//	In:		The amount of joints to convert (> 0).
//
void ModuleInstanceHuskFormation::LookUpJoints(
	FormationJointIndex* formationJointIndices, 
	const HuskJointNameNumber* jointNameNumbers, const int jointsAmount)
{
	assert(formationJointIndices != NULL);
	assert(jointNameNumbers != NULL);
	assert(jointsAmount > 0);

	assert(m_OwnerInstance != NULL);

	stack_string huskJointName;
	
	int jointIndex;
	for (jointIndex = 0 ; jointIndex < jointsAmount ; jointIndex++)
	{
		huskJointName.Format(g_MastermindHuskJointNameTemplatePivot, jointNameNumbers[jointIndex]);
		const JointID jointID = m_OwnerInstance->GetJointIDByName(huskJointName);
		assert(jointID >= 0);
		const FormationJointIndex formationJointIndex = m_OwnerInstance->GetFormationJointIndexByJointID(jointID);
		assert(formationJointIndex >= 0);
		formationJointIndices[jointIndex] = formationJointIndex;
	}
}


// ============================================================================
//	Progress Husk redistribution (if needed).
//
void ModuleInstanceHuskFormation::ProgressHuskRedistribution()
{
	if (!m_HuskCountChangedSinceRedistributionFlag)
	{
		return;
	}

	if (m_FormationMode == fmGuard)
	{
		RedistributeHusks(HuskRedistribution_GuardFormation);
	}
	else if (IsAllowedToRespondToWeakSpotReveal() && 
		     ShouldRedistributeDuringWeakSpotReveal())
	{
		RedistributeHusks(HuskRedistribution_CoverWeakSpot);
	}
}


// ============================================================================
//	Progress Husk redistribution
//
//	In:		How to distribute the Husks,
//
void ModuleInstanceHuskFormation::RedistributeHusks(const HuskRedistribution huskRedistribution)
{
	m_HuskCountChangedSinceRedistributionFlag = false;
	m_HuskCountChangedSinceRedistributionTimeIndex = 0.0f; // (Safety code).

	ResetRedistributionTriggers();

	switch (huskRedistribution)
	{
	case HuskRedistribution_NormalFormation:
		DistributeHusksEvenlyInNormalFormation();
		break;

	case HuskRedistribution_HeavyBlastFormation:
		DistributeHusksEvenlyInHeavyBlastFormation();
		break;

	case HuskRedistribution_HeavyBlastFormation_Right:
		DistributeHusksInRightHeavyBlastFormation();
		break;

	case HuskRedistribution_HeavyBlastFormation_Left:
		DistributeHusksInLeftHeavyBlastFormation();
		break;

	case HuskRedistribution_GuardFormation:
		DistributeHusksEvenlyInGuardFormation();
		break;

	case HuskRedistribution_RaisedFormation:
		DistributeHusksEvenlyInRaisedFormation();
		break;

	case HuskRedistribution_CoverWeakSpot:
		DistributeHusksInWeakSpotGuardFormation();
		break;

	default:
		// We should never get here!
		assert(false);
		break;
	}
}


// ============================================================================
// Distribute the Husks evenly between left and right in the normal formation.
//
void ModuleInstanceHuskFormation::DistributeHusksEvenlyInNormalFormation()
{	
	ModuleInstanceHuskFormationJointAssignments assignments;

	int sideIndex;
	assert(g_JointNumberNormalFormationRightAmount == g_JointNumberNormalFormationLeftAmount);
	for (sideIndex = 0 ; sideIndex < g_JointNumberNormalFormationRightAmount ; sideIndex++)
	{
		AssignClosestHuskToFormationJoint(g_NormalFormationRight_FormationJointIndices[sideIndex], &assignments);
		AssignClosestHuskToFormationJoint(g_NormalFormationLeft_FormationJointIndices[sideIndex], &assignments);
	}

	assert(m_OwnerInstance != NULL);
	const MastermindModuleInstanceConfig& config = m_OwnerInstance->GetConfig();
	ApplyHuskReassignments(&assignments, config.m_HuskReassignmentDurationNormalFormation);
}


// ============================================================================
// Distribute the Husks evenly between left and right in the heavy-blast formation.
//
void ModuleInstanceHuskFormation::DistributeHusksEvenlyInHeavyBlastFormation()
{	
	ModuleInstanceHuskFormationJointAssignments assignments;

	// Make sure we never 'steal' the husks that are linked to the
	// centers of the left/right formation.	
	ModuleInstanceIgnoredFormationJointIndices ignoredJointsRight;
	FormationJointIndex rightPivotFormationJointIndex = GetHeavyBlastFiringFromRightFormationJointIndex();
	if (GetFirstLivingHuskLinkedToFormationJointIndex(rightPivotFormationJointIndex) != NULL)
	{
		ignoredJointsRight.SetFormationJointIndex(rightPivotFormationJointIndex);
	}	
	
	ModuleInstanceIgnoredFormationJointIndices ignoredJointsLeft;
	FormationJointIndex leftPivotFormationJointIndex = GetHeavyBlastFiringFromLeftFormationJointIndex();
	if (GetFirstLivingHuskLinkedToFormationJointIndex(leftPivotFormationJointIndex) != NULL)
	{
		ignoredJointsLeft.SetFormationJointIndex(leftPivotFormationJointIndex);
	}

	int sideIndex;
	assert(g_JointNumberHeavyBlastFormationRightAmount == g_JointNumberHeavyBlastFormationLeftAmount);
	for (sideIndex = 0 ; sideIndex < g_JointNumberNormalFormationRightAmount ; sideIndex++)
	{
		AssignClosestHuskToFormationJoint(g_HeavyBlastFormationRight_FormationJointIndices[sideIndex], &assignments,
			&ignoredJointsRight);
		AssignClosestHuskToFormationJoint(g_HeavyBlastFormationLeft_FormationJointIndices[sideIndex], &assignments,
			&ignoredJointsLeft);
	}

	assert(m_OwnerInstance != NULL);
	const MastermindModuleInstanceConfig& config = m_OwnerInstance->GetConfig();
	ApplyHuskReassignments(&assignments, config.m_HuskReassignmentDurationHeavyBlastFormation);

	ConfigureCenterHuskRightHeavyBlastFormation();
	ConfigureCenterHuskLeftHeavyBlastFormation();
}


// ============================================================================
// Distribute the Husks in the right the heavy-blast formation.
//
void ModuleInstanceHuskFormation::DistributeHusksInRightHeavyBlastFormation()
{	
	ModuleInstanceHuskFormationJointAssignments assignments;

	ModuleInstanceIgnoredFormationJointIndices ignoredFormationJoints;
	ignoredFormationJoints.LinkFormationJointIndices(
		g_HeavyBlastFormationLeft_FormationJointIndices, g_JointNumberHeavyBlastFormationLeftAmount);

	int sideIndex;
	assert(g_JointNumberHeavyBlastFormationRightAmount == g_JointNumberHeavyBlastFormationLeftAmount);
	for (sideIndex = 0 ; sideIndex < g_JointNumberNormalFormationRightAmount ; sideIndex++)
	{
		AssignClosestHuskToFormationJoint(g_HeavyBlastFormationRight_FormationJointIndices[sideIndex], &assignments,
			&ignoredFormationJoints);
	}

	// Only when we couldn't assign anything to even the center position in the formation
	// will we be allowed to 'steal' some husks from the other side.
	if (assignments.GetEntriesAmount() <= 0)
	{
		DistributeHusksEvenlyInHeavyBlastFormation();
		return;
	}

	assert(m_OwnerInstance != NULL);
	const MastermindModuleInstanceConfig& config = m_OwnerInstance->GetConfig();
	ApplyHuskReassignments(&assignments, config.m_HuskReassignmentDurationHeavyBlastFormation);

	ConfigureCenterHuskRightHeavyBlastFormation();
}


// ============================================================================
// Distribute the Husks in the left the heavy-blast formation.
//
void ModuleInstanceHuskFormation::DistributeHusksInLeftHeavyBlastFormation()
{	
	ModuleInstanceHuskFormationJointAssignments assignments;

	ModuleInstanceIgnoredFormationJointIndices ignoredFormationJoints;
	ignoredFormationJoints.LinkFormationJointIndices(
		g_HeavyBlastFormationRight_FormationJointIndices, g_JointNumberHeavyBlastFormationRightAmount);

	int sideIndex;
	assert(g_JointNumberHeavyBlastFormationRightAmount == g_JointNumberHeavyBlastFormationLeftAmount);
	for (sideIndex = 0 ; sideIndex < g_JointNumberNormalFormationLeftAmount ; sideIndex++)
	{
		AssignClosestHuskToFormationJoint(g_HeavyBlastFormationLeft_FormationJointIndices[sideIndex], &assignments,
			&ignoredFormationJoints);
	}

	// Only when we couldn't assign anything to even the center position in the formation
	// will we be allowed to 'steal' some husks from the other side.
	if (assignments.GetEntriesAmount() <= 0)
	{
		DistributeHusksEvenlyInHeavyBlastFormation();
		return;
	}

	assert(m_OwnerInstance != NULL);
	const MastermindModuleInstanceConfig& config = m_OwnerInstance->GetConfig();
	ApplyHuskReassignments(&assignments, config.m_HuskReassignmentDurationHeavyBlastFormation);

	ConfigureCenterHuskLeftHeavyBlastFormation();
}


// ============================================================================
//	Configure center husk for the right heavy-blast formation.
//
void ModuleInstanceHuskFormation::ConfigureCenterHuskRightHeavyBlastFormation()
{
	const MastermindModuleInstanceConfig& config = m_OwnerInstance->GetConfig();

	// But always allow the center husks to aim at the target so that they can fire immediately.
	const FormationJointIndex formationJointIndex = GetHeavyBlastFiringFromRightFormationJointIndex();
	SetHuskOrientationMode(formationJointIndex, MastermindHusk::OrientationMode_LookAtTarget);
	MastermindHusk::CMastermindHuskEntity* huskEntityExtension = GetFirstLivingHuskLinkedToFormationJointIndex(formationJointIndex);
	if (huskEntityExtension != NULL)
	{
		assert(m_OwnerInstance != NULL);
		m_OwnerInstance->SetHuskDamageReductionFactor(huskEntityExtension,
			config.m_FormationNormalHeavyBlastCenterHuskDamageReductionScale);
	}
}


// ============================================================================
//	Configure center husk for the left heavy-blast formation.
//
void ModuleInstanceHuskFormation::ConfigureCenterHuskLeftHeavyBlastFormation()
{
	const MastermindModuleInstanceConfig& config = m_OwnerInstance->GetConfig();

	// But always allow the center husks to aim at the target so that they can fire immediately.
	const FormationJointIndex formationJointIndex = GetHeavyBlastFiringFromLeftFormationJointIndex();
	SetHuskOrientationMode(formationJointIndex, MastermindHusk::OrientationMode_LookAtTarget);
	MastermindHusk::CMastermindHuskEntity* huskEntityExtension = GetFirstLivingHuskLinkedToFormationJointIndex(formationJointIndex);
	if (huskEntityExtension != NULL)
	{
		assert(m_OwnerInstance != NULL);
		m_OwnerInstance->SetHuskDamageReductionFactor(huskEntityExtension,
			config.m_FormationNormalHeavyBlastCenterHuskDamageReductionScale);
	}
}


// ============================================================================
//	Distribute the Husks evenly between left and right in the guard
//	formation.
//
void ModuleInstanceHuskFormation::DistributeHusksEvenlyInGuardFormation()
{	
	ModuleInstanceHuskFormationJointAssignments assignments;

	int sideIndex;
	assert(g_JointNumberGuardFormationRightAmount == g_JointNumberGuardFormationLeftAmount);
	for (sideIndex = 0 ; sideIndex < g_JointNumberGuardFormationRightAmount ; sideIndex++)
	{		
		AssignClosestHuskToFormationJoint(g_GuardFormationRight_FormationJointIndices[sideIndex], &assignments);
		AssignClosestHuskToFormationJoint(g_GuardFormationLeft_FormationJointIndices[sideIndex], &assignments);
	}

	assert(m_OwnerInstance != NULL);
	const MastermindModuleInstanceConfig& config = m_OwnerInstance->GetConfig();
	ApplyHuskReassignments(&assignments, config.m_HuskReassignmentDurationGuardFormation);
}


// ============================================================================
//	Distribute the Husks evenly between left and right in the raised
//	formation.
//
void ModuleInstanceHuskFormation::DistributeHusksEvenlyInRaisedFormation()
{	
	ModuleInstanceHuskFormationJointAssignments assignments;

	int sideIndex;
	assert(g_JointNumberRaisedFormationRightAmount == g_JointNumberRaisedFormationLeftAmount);
	for (sideIndex = 0 ; sideIndex < g_JointNumberRaisedFormationRightAmount ; sideIndex++)
	{
		AssignClosestHuskToFormationJoint(g_RaisedFormationRight_FormationJointIndices[sideIndex], &assignments);
		AssignClosestHuskToFormationJoint(g_RaisedFormationLeft_FormationJointIndices[sideIndex], &assignments);
	}

	assert(m_OwnerInstance != NULL);
	const MastermindModuleInstanceConfig& config = m_OwnerInstance->GetConfig();
	ApplyHuskReassignments(&assignments, config.m_HuskReassignmentDurationAttackOverWallFormation);
}


// ============================================================================
//	Distribute the Husks in the weak-spot guard formation.
//
void ModuleInstanceHuskFormation::DistributeHusksInWeakSpotGuardFormation()
{
	ModuleInstanceHuskFormationJointAssignments assignments;

	int sideIndex;
	for (sideIndex = 0 ; sideIndex < g_JointNumberWeakSpotGuardFormationAmount ; sideIndex++)
	{
		AssignClosestHuskToFormationJoint(g_WeakSpotGuardFormation_FormationJointIndices[sideIndex], &assignments);		
	}

	assert(m_OwnerInstance != NULL);
	const MastermindModuleInstanceConfig& config = m_OwnerInstance->GetConfig();
	ApplyHuskReassignments(&assignments, config.m_HuskReassignmentDurationWeakSpotGuardFormation);
}


// ============================================================================
//	Assign the closest Husk to a formation joint (if needed).
//
//	In:			The index of the formation joint (< 0 will abort!)
//	In,out:		We will keep track of the Husks assignments in this container
//				(NULL is invalid!)
//	In:			Optional pointer formation joint indices that should be 
//				ignored (NULL will ignore).
//
void ModuleInstanceHuskFormation::AssignClosestHuskToFormationJoint(
	const FormationJointIndex formationJointIndex,
	ModuleInstanceHuskFormationJointAssignments* assignments,
	const ModuleInstanceIgnoredFormationJointIndices* ignoredJoints /* = NULL */) const
{
	assert(assignments != NULL);

	assert(m_OwnerInstance != NULL);

	if (formationJointIndex < 0)
	{
		return;
	}

	assert(assignments->GetHuskForFormationJointIndex(formationJointIndex) == (EntityId)0);

	Vec3 formationJointWorldPos;
	if ( !(m_OwnerInstance->RetrieveFormationJointWorldPos(formationJointIndex, &formationJointWorldPos)) )
	{
		assert(false);
		return;
	}

	EntityId closestEntityID = (EntityId)0;
	float closestDistanceSq = -1.0f;

	Vec3 entityWorldPos;
	const ModuleInstanceHuskInfos& huskInfos = m_OwnerInstance->GetHuskInfos();
	ModuleInstanceHuskInfos::const_iterator huskInfoIter;
	ModuleInstanceHuskInfos::const_iterator huskInfoEndIter = huskInfos.end();
	for (huskInfoIter = huskInfos.begin() ; huskInfoIter != huskInfoEndIter ; ++huskInfoIter)
	{	
		// Make sure that the entity ID is valid and that it has not be assigned yet.
		const EntityId entityID = huskInfoIter->m_EntityID;
		IEntity* entity = gEnv->pEntitySystem->GetEntity(entityID);
		if (entity != NULL)
		{
			if (assignments->GetFormationJointIndexForHusk(entityID) < 0)
			{
				bool ignoredFlag = false;
				IF_UNLIKELY(ignoredJoints != NULL)
				{
					ignoredFlag = ignoredJoints->ContainsFormationJointIndex(huskInfoIter->m_FormationJointIndex);
				}
				IF_LIKELY (!ignoredFlag)
				{
					if (m_OwnerInstance->RetrieveVisualFormationPivotOfHuskEntity(entity, &entityWorldPos))
					{
						const float distanceSq = Distance::Point_PointSq(formationJointWorldPos, entityWorldPos);
						if ( (closestEntityID == (EntityId)0) || (distanceSq < closestDistanceSq) )
						{
							closestEntityID = entityID;
							closestDistanceSq = distanceSq;
						}
					}
				}
			}
		}
	}

	if (closestEntityID == (EntityId)0)
	{
		return;
	}

	assignments->AssignHusk(closestEntityID, formationJointIndex);
}


// ============================================================================
//	Apply Husk reassignments to formation joints.
//
//	In:		The Husk assignments (NULL will abort!)
//	In:		How long it should take for the Husks to perform their transitions
//			(>= 0.0f) (in seconds).
//
void ModuleInstanceHuskFormation::ApplyHuskReassignments(
	const ModuleInstanceHuskFormationJointAssignments* assignments,
	const float transitionDuration)
{
	assert(transitionDuration >= 0.0f);

	assert(m_OwnerInstance != NULL);

	if (assignments == NULL)
	{
		return;
	}

	int index;
	const int size = assignments->GetEntriesAmount();
	if (size <= 0)
	{
		return;
	}

	bool reassignedFlag = false; // (Maybe no reassignments are actually needed?)
		
	for (index = 0 ; index < size ; index++)
	{
		const ModuleInstanceHuskFormationJointAssignmentEntry& assignment = assignments->GetEntry(index);
		if (m_OwnerInstance->AssignHuskToFormationJoint(assignment))
		{
			reassignedFlag = true;
		}
	}

	if (reassignedFlag)
	{
		m_OwnerInstance->PerformHuskReassignment(transitionDuration);
	}
}


// ============================================================================
//	Set the desired orientation mode on all husks.
//
//	In:		The entity ID of the husk (0 will abort!)
//	In:		The desired orientation mode (MastermindHusk::OrientationMode_Undefined 
//          is invalid!
//
void ModuleInstanceHuskFormation::SetAllHuskOrientationModes(MastermindHusk::OrientationMode orientationMode)
{
	assert(m_OwnerInstance != NULL);
	m_OwnerInstance->IncLockCounter();	
	SetAllHuskOrientationModesHelper(orientationMode);
	m_OwnerInstance->DecLockCounter();
}


// ============================================================================
//	Helper: Set the desired orientation mode on all husks.
//
//	In:		The entity ID of the husk (0 will abort!)
//	In:		The desired orientation mode (MastermindHusk::OrientationMode_Undefined 
//          is invalid!
//
void ModuleInstanceHuskFormation::SetAllHuskOrientationModesHelper(
	MastermindHusk::OrientationMode desiredOrientationMode)
{
	assert(m_OwnerInstance != NULL);
	const ModuleInstanceHuskInfos& huskInfos = m_OwnerInstance->GetHuskInfos();

	ModuleInstanceHuskInfos::const_iterator huskIter;
	ModuleInstanceHuskInfos::const_iterator huskEndIter = huskInfos.end();
	for (huskIter = huskInfos.begin() ; huskIter != huskEndIter ; ++huskIter)
	{
		SetHuskOrientationMode(huskIter->m_EntityID, desiredOrientationMode);
	}
}


// ============================================================================
//	Set the desired orientation mode on a husk.
//
//	In:		The entity ID of the husk (0 will abort!)
//	In:		The desired orientation mode (MastermindHusk::OrientationMode_Undefined 
//          is invalid!
//
void ModuleInstanceHuskFormation::SetHuskOrientationMode(
	const EntityId entityID, const MastermindHusk::OrientationMode desiredOrientationMode)
{
	if (entityID == (EntityId)0)
	{
		return;
	}

	assert(m_OwnerInstance != NULL);
	MastermindHusk::CMastermindHuskEntity* extension = m_OwnerInstance->GetHuskEntityExtension(entityID);
	assert(extension != NULL);
	if (extension != NULL)
	{
		extension->SetDesiredOrientationMode(desiredOrientationMode);
	}
}


// ============================================================================
//	Set the desired orientation mode for all husks linked to a formation joint.
//
//	In:		The formation joint index (an invalid one will abort!)
//	In:		The desired orientation mode (MastermindHusk::OrientationMode_Undefined 
//          is invalid!)
//
void ModuleInstanceHuskFormation::SetHuskOrientationMode(
	const FormationJointIndex formationJointIndex, 
	const MastermindHusk::OrientationMode desiredOrientationMode)
{
	if (formationJointIndex < 0)
	{
		return;
	}

	assert(m_OwnerInstance != NULL);

	MastermindHusk::CMastermindHuskEntity* huskEntityExtension = NULL;
	ModuleInstanceHuskEntityIDs huskEntityIDs;
	m_OwnerInstance->RetrieveHuskEntitiesLinkedWithFormationJointIndex(formationJointIndex, &huskEntityIDs);
	int entityIndex;
	int entitiesAmount = huskEntityIDs.GetSize();
	for (entityIndex = 0 ; entityIndex < entitiesAmount ; entityIndex++)
	{
		huskEntityExtension = m_OwnerInstance->GetHuskEntityExtension(huskEntityIDs[entityIndex]);
		if (huskEntityExtension != NULL)
		{
			if ( !(huskEntityExtension->IsDead()) )
			{
				huskEntityExtension->SetDesiredOrientationMode(desiredOrientationMode);
			}
		}
	}
}


// ============================================================================
//	Query if we are allowed to respond to a weak-spot reveal.
//
//	Returns:	True if we are allowed to respond; otherwise false (e.g.: 
//				there is no weak-spot reveal).
//
bool ModuleInstanceHuskFormation::IsAllowedToRespondToWeakSpotReveal() const
{
	assert(m_OwnerInstance != NULL);
	if (!m_OwnerInstance->IsWeakSpotRevealed())
	{
		return false;
	}

	const MastermindModuleInstanceConfig& config = m_OwnerInstance->GetConfig();
	const float timePassedSinceStart = gEnv->pTimer->GetCurrTime() - m_OwnerInstance->GetWeakSpotRevealStartTime();
	return (timePassedSinceStart >= config.m_HuskReassignmentDelayWeakSpotGuardFormation);
}


// ============================================================================
//	Query if we are allowed to respond to changes during the weak-spot reveal.
//
//	Returns:	True if we are allowed to respond; otherwise false (e.g.: 
//				there is no weak-spot reveal).
//
bool ModuleInstanceHuskFormation::ShouldRedistributeDuringWeakSpotReveal() const
{
	assert(m_OwnerInstance != NULL);
	assert(m_OwnerInstance->IsWeakSpotRevealed());

	// Handle the 'responsiveness' of the formation.
	const MastermindModuleInstanceConfig& config = m_OwnerInstance->GetConfig();

	if (m_DamageTakenSinceLastRedistribution >= config.m_HuskGuardWeakSpotRedistributionDamageTreshold)
	{
		return true;
	}
	
	const CTimeValue now = gEnv->pTimer->GetFrameStartTime();
	const CTimeValue timePassed = now - m_HuskCountChangedSinceRedistributionTimeIndex;
	if (timePassed.GetSeconds() >= config.m_HuskGuardWeakSpotRedistributionDelay)
	{
		return true;
	}

	return false;
}


// ============================================================================
//	Progress the husk formation rotation adjustment.
//
//	In:		The amount of time that has passed since the last update (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceHuskFormation::ProgressHuskFormationRotationAdjust(const float frameTime)
{
	assert(m_OwnerInstance != NULL);
	IEntity* ownerEntity = m_OwnerInstance->GetEntity();
	assert(ownerEntity != NULL);

	Quat newTowardsTargetRotation;
	if (!RetrieveFormationRotationTowardsAttentionTarget(&newTowardsTargetRotation))
	{
		newTowardsTargetRotation = ownerEntity->GetWorldRotation();
	}

	Quat resultTowardsTargetWorldRotation;
	RotateOrientationTo(
		g_RotateTowardsAttentionTargetAngularVelocity, frameTime, 
		m_TowardsTargetWorldRotation, newTowardsTargetRotation, 
		&resultTowardsTargetWorldRotation);
	m_TowardsTargetWorldRotation = resultTowardsTargetWorldRotation;

	Quat resultFormationRotation;
	if (!IsAllowedToRotateTowardsAttentionTarget())
	{
		RotateOrientationTo(
			g_RotateWithEntityAngularVelocity, frameTime, 
			m_FormationWorldRotation, ownerEntity->GetWorldRotation(), 
			&resultFormationRotation);
	}
	else
	{
		// Don't allow the formation to rotate too far beyond the
		// Mastermind's forward vector.
		Quat maxAllowedTowardsTargetWorldRotation;
		ClampOrientationWithinMaxOffsetAngle(
			resultTowardsTargetWorldRotation, ownerEntity->GetWorldRotation(),
			g_MaxHuskFormationOffsetAngleFromMastermindForwardVector,
			cosf(g_MaxHuskFormationOffsetAngleFromMastermindForwardVector),
			&maxAllowedTowardsTargetWorldRotation);

		RotateOrientationTo(
			g_RotateWithEntityAngularVelocity, frameTime, 
			m_FormationWorldRotation, maxAllowedTowardsTargetWorldRotation,
			&resultFormationRotation);
	}

	m_FormationWorldRotation = resultFormationRotation;
	m_FormationWorldTransform.Set(Vec3Constants<float>::fVec3_One, resultFormationRotation, ownerEntity->GetWorldPos());	
}


// ============================================================================
//	Retrieve the world-space rotation that will rotate the formation to the
//	attention target.
//
//	Out:		The world-space rotation (NULL is invalid!)
//
//	Returns:	True if we were able to obtain a rotation; otherwise false.
//
bool ModuleInstanceHuskFormation::RetrieveFormationRotationTowardsAttentionTarget(
	Quat* resultRotation) const
{
	assert(resultRotation != NULL);

	assert(m_OwnerInstance != NULL);

	Vec3 targetWorldPos = m_OwnerInstance->GetLastKnownAttentionTargetPos();

	IEntity* ownerEntity = m_OwnerInstance->GetEntity();
	if (ownerEntity == NULL)
	{
		return false;
	}

	Vec3 toTargetWorldNormal = targetWorldPos - ownerEntity->GetWorldPos();
	toTargetWorldNormal.z = 0.0f;
	const float distanceToTarget = toTargetWorldNormal.NormalizeSafe();
	if (distanceToTarget <= 0.0f)
	{	// This is very unlikely, in which case the rotation doesn't
		// even matter.
		resultRotation->SetIdentity();
		return true;
	}

	resultRotation->SetRotationVDir(toTargetWorldNormal);
	return true;
}


// ===========================================================================
//	Rotate a quaternion towards a destination orientation.
//
//	In:		The angular rotation velocity (>= 0.0f) (in radians / second).
//	In:		The amount of time that has passed since the last update (>= 0.0f)
//			(in seconds).
//	In:		The start orientation.
//	In:		The end orientation.
//	Out:	The resulting orientation (NULL is invalid!)
//
void ModuleInstanceHuskFormation::RotateOrientationTo(
	const float angularVelocity, const float frameTime, 
	const Quat& startOri, const Quat& endOri, Quat* resultOri)
{
	assert(resultOri != NULL);

	const float maxAngle = angularVelocity * frameTime;
	if (maxAngle <= 0.0f)
	{
		*resultOri = startOri;
		return;
	}

	// This is a rather 'clumsy' implementation but it will be enough,
	// because we are only interested in how the forward normal vector
	// rotates.
	const Vec3& startForwardNormal = startOri.GetColumn1();
	const Vec3& endForwardNormal = endOri.GetColumn1();

	const float cosAngle = startForwardNormal.Dot(endForwardNormal);
	const float angle = acos_tpl(cosAngle);
	if (angle <= maxAngle)
	{
		*resultOri = endOri;
		return;
	}

	const float fullRotationDuration = angle / angularVelocity;
	if (fullRotationDuration <= 0.0f)
	{
		*resultOri = startOri;
		return;
	}
	const float interpol = frameTime / fullRotationDuration;
	resultOri->SetSlerp(startOri, endOri, interpol);
}


// ===========================================================================
//	Clamp an orientation into a limiting orientation range.
//
//	In:		The target orientation that is to be clamped.
//	In:		The base orientation that is used to define the limiting range
//			of allowed orientations.
//	In:		The maximum offset angle from the forward vector of the base
//			orientation (>= 0.0f) (in radians).
//	In:		The cosined maximum offset angle.
//	Out:	The resulting orientation that was clamped, if needed (NULL
//			is invalid!)
//
void ModuleInstanceHuskFormation::ClampOrientationWithinMaxOffsetAngle(
	const Quat& currentRotation, const Quat& baseOrientation,
	const float maxOffsetAngleFromBase,
	const float maxOffsetAngleFromBaseCosined,
	Quat* resultRotation)
{
	assert(resultRotation != NULL);

	// This is a rather 'clumsy' implementation but it will be enough,
	// because we are only interested in how the forward normal vector
	// rotates.
	const Vec3& currentForwardNormal = currentRotation.GetColumn1();
	const Vec3& baseForwardNormal = baseOrientation.GetColumn1();

	const float cosAngleBetweenCurrentAndBase = baseForwardNormal.Dot(currentForwardNormal);
	if (cosAngleBetweenCurrentAndBase >= maxOffsetAngleFromBaseCosined)
	{	// Current rotation is within boundaries.
		*resultRotation = currentRotation;
		return;
	}

	// We need to clamp the current rotation with the boundaries of the
	// base orientation.GetColumn1 For this we need to determine which 
	// is the smallest offset angle from the base: leftwards or rightwards.
	const Quat baseWithMaxPositiveOffsetOrientation = baseOrientation * Quat::CreateRotationZ(+maxOffsetAngleFromBase);
	const Quat baseWithMaxNegativeOffsetOrientation = baseOrientation * Quat::CreateRotationZ(-maxOffsetAngleFromBase);

	const Vec3 maxPositiveOffsetNormal = baseWithMaxPositiveOffsetOrientation.GetColumn1();
	const Vec3 maxNegativeOffsetNormal = baseWithMaxNegativeOffsetOrientation.GetColumn1();

	const float cosAngleWithMaxPositiveOffsetOrientation = currentForwardNormal.Dot(maxPositiveOffsetNormal);
	const float cosAngleWithMaxNegativeOffsetOrientation = currentForwardNormal.Dot(maxNegativeOffsetNormal);

	if (cosAngleWithMaxPositiveOffsetOrientation > cosAngleWithMaxNegativeOffsetOrientation)
	{
		*resultRotation = baseWithMaxPositiveOffsetOrientation;
	}
	else
	{
		*resultRotation = baseWithMaxNegativeOffsetOrientation;
	}
}


// ============================================================================
//	Purge all the effects (this will also release all resources).
//
void ModuleInstanceHuskFormation::PurgeAllEffects()
{
	int index;

	for (index = 0 ; index < g_MaxHusksAmount ; index++)
	{
		m_HandToHuskCombatLinkedEffect[index].ReleaseAll();
		m_HeavyBlastHuskLinkedEffect[index].ReleaseAll();
		m_HeavyBlastHuskCannotChargeEffects[index].ReleaseAll();
	}

	for (index = 0 ; index < MastermindHandIndex_TotalAmount ; index++)
	{
		m_HandCombatEffect[index].ReleaseAll();
	}

	m_HeavyBlastHuskChargeUpEffectRight.ReleaseAll();
	m_HeavyBlastHuskChargeUpEffectLeft.ReleaseAll();

	m_HeavyBlastHuskShootEffectLeft.ReleaseAll();
	m_HeavyBlastHuskShootEffectRight.ReleaseAll();
}


void ModuleInstanceHuskFormation::SetEnergizeState(const EnergizeState newState)
{
	if (m_EnergizeState == newState)
	{
		return;
	}

	const EnergizeState oldState = m_EnergizeState;
	switch (oldState)
	{
	case EnergizeState_Disabled:
		break;

	case EnergizeState_Hands:
		break;

	case EnergizeState_TransferToHusks:
		StopCombatEffectsEnergyOnHands();
		StopCombatEffectsTransferEnergyFromHandsToHusks();
		break;

	case EnergizeState_Husks:
		StopCombatEffectsEnergyOnHusks();
		break;

	default:
		// We should never get here!
		assert(false);
		break;
	}

	m_EnergizeState = newState;
	switch (newState)
	{
	case EnergizeState_Disabled:
		StopAllCombatEffects();
		break;

	case EnergizeState_Hands:
		break;

	case EnergizeState_TransferToHusks:
		m_EnergizationBeganTimeIndex = gEnv->pTimer->GetFrameStartTime();

		switch (m_FormationVariation)
		{
		case fvUndefined:
		case fvDefault:
			ResetHuskEnergizeSelection();
			break;

		case fvNormalRapidFire:
			DecideWhichHusksToEnergizeForRapidFire();
			break;

		case fvNormalHeavyBlast:
			DecideWhichHusksToEnergizeForHeavyBlast();
			break;

		default:
			// We should never get here!
			assert(false);
			ResetHuskEnergizeSelection();
			break;
		}

		// And then incrementally show the energization.
		m_UpperEnergizedHuskEntityIndex = 0;
		break;

	case EnergizeState_Husks:
		break;

	default:
		// We should never get here!
		assert(false);
		break;
	}
}


void ModuleInstanceHuskFormation::ProgressCombatEffects()
{
	if (IsOffensiveFormation())
	{
		PlayCombatEffects();
	}
	else
	{
		ResetHuskEnergizeSelection();
		StopAllCombatEffects();
	}
}


// ============================================================================
//	Query if the current Husk formation has any offensive capabilities.
//
//	Returns:	True if the Husk formation is offensive; otherwise false.
//
bool ModuleInstanceHuskFormation::IsOffensiveFormation() const
{
	switch (m_FormationMode)
	{
	case fmUndefined:
	default:
		// We should never get here!
		assert(false);
		return false;

	case fmFlux:	
	case fmShield:
	case fmResurrection:
	case fmGuard:
		return false;

	case fmNormal:
		switch (m_FormationVariation)
		{
		case fvUndefined:
		default:
			// We should never get here!
			assert(false);
			return false;

		case fvDefault:
			return false;

		case fvNormalRapidFire:
		case fvNormalHeavyBlast:
			break;
		}
		break;

	case fmRaised:
	case fmKamikaze:
		break;
	}

	return true;
}


// ============================================================================
//	Play all the combat effects.
//
void ModuleInstanceHuskFormation::PlayCombatEffects()
{
	if (m_EnergizeState == EnergizeState_Disabled)
	{
		return;
	}

	ModuleInstanceHandsInfo handsInfo;
	assert(m_OwnerInstance != NULL);
	m_OwnerInstance->RetrieveMastermindHandsInfo(&handsInfo);

	switch (m_EnergizeState)
	{
	case EnergizeState_Hands:
		PlayCombatEffectsEnergyOnHands(handsInfo);
		break;

	case EnergizeState_TransferToHusks:
		ProgressEnergizationSequence();
		PlayCombatEffectsEnergyOnHands(handsInfo);
		PlayCombatEffectsTransferEnergyFromHandsToHusks(handsInfo);		
		PlayCombatEffectsEnergyOnHusks();
		break;

	case EnergizeState_Husks:
		PlayCombatEffectsEnergyOnHusks();
		break;

	case EnergizeState_Disabled:
	default:
		// We should never get here!
		assert(false);
		return;
	}
}


// ============================================================================
//	Play combat effects: Energy on hands.
//
//	In:		The hand information.
//
void ModuleInstanceHuskFormation::PlayCombatEffectsEnergyOnHands(
	const ModuleInstanceHandsInfo& handsInfo)
{
	// Play all the effects on the hands themselves.
	int handIndex;
	for (handIndex = 0 ; handIndex < MastermindHandIndex_TotalAmount ; handIndex++)
	{
		MastermindInstanceSimpleEffect& effect = m_HandCombatEffect[handIndex];
		effect.SetPosition(handsInfo.m_HandPos[handIndex]);
		effect.Update();
	}
}


// ============================================================================
//	Play combat effect: Transfer energy from hands to husks.
//
//	In:		The hand information.
//
void ModuleInstanceHuskFormation::PlayCombatEffectsTransferEnergyFromHandsToHusks(
	const ModuleInstanceHandsInfo& handsInfo)
{
	// Remove effects of entities that no longer exist, or are no longer alive.
	EntityId entityID;
	IEntity* entity;
	int effectIndex;
	for (effectIndex = 0 ; effectIndex < g_MaxHusksAmount ; effectIndex++)
	{
		MastermindInstanceHandToEntityLinkedEffect& effect = m_HandToHuskCombatLinkedEffect[effectIndex];
		entityID = effect.GetEntityID();
		if (entityID >= 0)
		{
			if (!IsHuskEntityInCombatNowOrSoon(entityID))
			{
				effect.StopEmitter();
				effect.ResetEntityID();

				MastermindHusk::CMastermindHuskEntity* huskEntity = m_OwnerInstance->GetHuskEntityExtension(entityID);
				IF_UNLIKELY (huskEntity != NULL)
				{
					huskEntity->RequestDisableRecieveCombatEnergyEffect();
				}
			}
		}
	}

	// Then distribute the link effects towards the Husks that are in combat in 
	// such a way that all the hands of the Mastermind are in use.
	DistributeCombatLinkedEffEctsAmongMastermindHands(handsInfo);

	// And then play/position all the linking effects between the hands and Husks.
	Vec3 targetPos;
	for (effectIndex = 0 ; effectIndex < g_MaxHusksAmount ; effectIndex++)
	{
		MastermindInstanceHandToEntityLinkedEffect& effect = m_HandToHuskCombatLinkedEffect[effectIndex];
		if (effect.IsUsed())
		{
			entityID = effect.GetEntityID();
			if (entityID >= 0)
			{
				if (IsHuskEntityInCombatNowOrSoon(entityID))
				{
					entity = gEnv->pEntitySystem->GetEntity(entityID);
					assert(entity != NULL);
					if (RetrieveHuskCombatLinkTargetPos(entity, &targetPos))
					{
						const MastermindHandIndex handIndex = effect.GetHandIndex();
						assert(handIndex != MastermindHandIndex_Invalid);
						effect.BetweenPoints(handsInfo.m_HandPos[(int)handIndex], targetPos);
						effect.Update();
					}
				}
			}
		}
	}
}


// ============================================================================
//	Play combat effect: Energy on husks.
//
void ModuleInstanceHuskFormation::PlayCombatEffectsEnergyOnHusks()
{
	// Remove effects of entities that no longer exist, or are no longer alive.	
	int effectIndex;
	for (effectIndex = 0 ; effectIndex < g_MaxHusksAmount ; effectIndex++)
	{
		MastermindInstanceHandToEntityLinkedEffect& effect = m_HandToHuskCombatLinkedEffect[effectIndex];
		const EntityId entityID = effect.GetEntityID();
		if (entityID >= 0)
		{
			if (!IsHuskEntityInCombatNowOrSoon(entityID))
			{
				MastermindHusk::CMastermindHuskEntity* huskEntity = m_OwnerInstance->GetHuskEntityExtension(entityID);
				IF_UNLIKELY (huskEntity != NULL)
				{
					huskEntity->RequestDisableRecieveCombatEnergyEffect();
				}
			}
		}
	}

	for (effectIndex = 0 ; effectIndex < g_MaxHusksAmount ; effectIndex++)
	{
		MastermindInstanceHandToEntityLinkedEffect& effect = m_HandToHuskCombatLinkedEffect[effectIndex];
		if (effect.IsUsed())
		{
			const EntityId entityID = effect.GetEntityID();
			if (entityID >= 0)
			{
				if (IsHuskEntityInCombatNowOrSoon(entityID))
				{
					MastermindHusk::CMastermindHuskEntity* huskEntity = m_OwnerInstance->GetHuskEntityExtension(entityID);
					IF_UNLIKELY (huskEntity != NULL)
					{
						huskEntity->RequestEnableRecieveCombatEnergyEffect();
					}
				}
			}
		}
	}
}


// ============================================================================
//	Distribute all Husks that are in combat link effects amongst the Mastermind 
//  hands.
//
//	In:		The Mastermind hand information.
//
void ModuleInstanceHuskFormation::DistributeCombatLinkedEffEctsAmongMastermindHands(
	const ModuleInstanceHandsInfo& handsInfo)
{
	int linkedEntitiesCount;

	AssignHusksInCombatToClosestHand(handsInfo, &linkedEntitiesCount);

	// Try to redistribute all links so that all hands are connected.
	for (int handIndex = 0 ; handIndex < MastermindHandIndex_TotalAmount ; handIndex++)
	{
		if (CountHuskCombatLinkedEffectsForMastermindHand((MastermindHandIndex)handIndex) <= 0)
		{
			const int reassignEffectIndex = FindStealableBuffLinkEffectForMastermindHand(handsInfo, (MastermindHandIndex)handIndex);
			if (reassignEffectIndex >= 0)
			{	// 'Steal' an entity from a hand that has multiple entities linked to it.
				m_HandToHuskCombatLinkedEffect[reassignEffectIndex].SetHandIndex((MastermindHandIndex)handIndex);
			}
		}
	}
	
	// Wait until all husks have been energized. If there are still 
	// unconnected hands at that moment, then allow multiple connections to the same 
	// target (try to assign the same entity the pair of hands on the same side if possible.
	if (m_UpperEnergizedHuskEntityIndex >= g_MaxHusksAmount)
	{
		if (CountHuskCombatLinkedEffectsForMastermindHand(MastermindHandIndex_LowerLeft) <= 0)
		{
			LinkHandWithEntityOnOtherSameSideHand(MastermindHandIndex_LowerLeft, MastermindHandIndex_UpperLeft);
		}
		if (CountHuskCombatLinkedEffectsForMastermindHand(MastermindHandIndex_UpperLeft) <= 0)
		{
			LinkHandWithEntityOnOtherSameSideHand(MastermindHandIndex_UpperLeft, MastermindHandIndex_LowerLeft);
		}
		if (CountHuskCombatLinkedEffectsForMastermindHand(MastermindHandIndex_LowerRight) <= 0)
		{
			LinkHandWithEntityOnOtherSameSideHand(MastermindHandIndex_LowerRight, MastermindHandIndex_UpperRight);
		}
		if (CountHuskCombatLinkedEffectsForMastermindHand(MastermindHandIndex_UpperRight) <= 0)
		{
			LinkHandWithEntityOnOtherSameSideHand(MastermindHandIndex_UpperRight, MastermindHandIndex_LowerRight);
		}
	}
}


// ============================================================================
//	Assign Husks in combat to the closest Mastermind hand for buffing linked effects.
//
//	In:		The Mastermind hand information.
//	Out:	The amount of entities that were assigned (>= 0) (NULL is invalid!)
//
void ModuleInstanceHuskFormation::AssignHusksInCombatToClosestHand(
	const ModuleInstanceHandsInfo& handsInfo, int* linkedEntitiesCount)
{
	assert(linkedEntitiesCount != NULL);

	int entityCount = 0;

	assert(m_OwnerInstance != NULL);
	const ModuleInstanceHuskInfos&  huskInfo = m_OwnerInstance->GetHuskInfos();  

	IEntity* entity;
	ModuleInstanceHuskInfos::const_iterator iter;
	ModuleInstanceHuskInfos::const_iterator iterEnd = huskInfo.end();
	for (iter = huskInfo.begin() ; iter != iterEnd ; ++iter)
	{
		const EntityId entityID = iter->m_EntityID;

		entity = gEnv->pEntitySystem->GetEntity(entityID);
		if (IsHuskEntityInCombatNowOrSoon(entity))
		{
			entityCount++;

			const MastermindHandIndex closestHandIndex = handsInfo.FindClosesthand(entity->GetWorldPos());

			// Find the effect that was already assigned to this entity or find a new one if needed.
			int effectIndex = IndexOfHuskCombatLinkedEffectForEntityID(entityID);
			if (effectIndex < 0)
			{
				effectIndex = IndexOfUnusedHuskCombatLinkedEffect();
				CRY_ASSERT_MESSAGE((effectIndex >= 0), "Not enough combat link effects available (too many Husk entities!)");
				if (effectIndex >= 0)
				{	// Assign this unused entry to this entity.
					m_HandToHuskCombatLinkedEffect[effectIndex].SetEntityID(entityID);
				}
			}

			// Link the effect with the closest hand.
			if (effectIndex >= 0)
			{
				m_HandToHuskCombatLinkedEffect[effectIndex].SetHandIndex(closestHandIndex);
			}
		}
	}

	*linkedEntitiesCount = entityCount;
}


// ============================================================================
//	Query if a Husk entity is performing a combat action (now or soon).
//
//	In:		The entity ID (0 will abort!)
//
//	Returns:	True if the entity is a Husks that is currently performing a
//				combat action; otherwise false.
//
bool ModuleInstanceHuskFormation::IsHuskEntityInCombatNowOrSoon(const EntityId entityID) const
{
	return IsHuskEntityInCombatNowOrSoon(gEnv->pEntitySystem->GetEntity(entityID));
}


// ============================================================================
//	Query if a Husk entity is performing a combat action (now or soon).
//
//	In:		The entity (NULL will abort).
//
//	Returns:	True if the entity is a Husks that is currently performing a
//				combat action; otherwise false.
//
bool ModuleInstanceHuskFormation::IsHuskEntityInCombatNowOrSoon(IEntity* entity) const
{
	if (entity == NULL)
	{
		return false;
	}

	assert(m_OwnerInstance != NULL);

	// Special overrides for specific formations (a bit ugly, and should later maybe
	// triggered via animation ).
	switch (m_FormationMode)
	{
	case fmUndefined:
	default:
		// We should never get here!
		assert(false);
		return false;

	case fmFlux:
		break;

	case fmNormal:
		if (m_FormationVariation == fvNormalHeavyBlast)
		{
			const EntityId entityID = entity->GetId();
			if (IsHuskEnergized(entityID))
			{
				return true;
			}

			const FormationJointIndex formationJointIndex = m_OwnerInstance->GetFormationJointIndexOfHusk(entityID);
			assert(formationJointIndex >= (FormationJointIndex)0);
			if ( (formationJointIndex == GetHeavyBlastFiringFromRightFormationJointIndex()) ||
				 (formationJointIndex == GetHeavyBlastFiringFromLeftFormationJointIndex())     )
			{
				//return huskEntityExtension->IsPerformingCombatActionNowOrSoon();
				//<<<< spruit
				//return true;
				break;
			}
		}
		else if (m_FormationVariation == fvNormalRapidFire)
		{
			return IsHuskEnergized(entity->GetId());
		}
		break;

	case fmGuard:
		{
			const FormationJointIndex formationJointIndex = m_OwnerInstance->GetFormationJointIndexOfHusk(entity->GetId());
			assert(formationJointIndex >= (FormationJointIndex)0);
			if (formationJointIndex == GetDirectedEMPFiringFromFormationJointIndex())
			{
				return true;
			}
		}
		break;

	case fmShield:
		break;

	case fmRaised:
	case fmKamikaze:
	case fmResurrection:
		break;
	}

	MastermindHusk::CMastermindHuskEntity* huskEntityExtension = m_OwnerInstance->GetHuskEntityExtension(entity);
	if (huskEntityExtension == NULL)
	{
		assert(false); // This is not a Husk!?
		return false;
	}

	return huskEntityExtension->IsPerformingCombatActionNowOrSoon();
}


// ============================================================================
//	Find a buffed linked effect that we could re-assign safely to an other hand
//	without 'stealing' too much from existing hands.
//
//	In:		The Mastermind hands information.
//	In:		The Mastermind hand index to find a link for
//          (MastermindHandIndex_Invalid is not allowed!)
//
//	Returns:	The buffing linked effect index that we could re-assign
//				to the hand or -1 if none.
//
int ModuleInstanceHuskFormation::FindStealableBuffLinkEffectForMastermindHand(
	const ModuleInstanceHandsInfo& handsInfo, const MastermindHandIndex stealingHandIndex) const
{
	assert(stealingHandIndex != MastermindHandIndex_Invalid);

	float entityDistanceSq;
	const IEntity* entity;

	const Vec3& stealingHandPos = handsInfo.m_HandPos[stealingHandIndex];

	float closestEntityDistanceSq;
	int closestEffectIndex = -1;

	int effectIndex;	
	for (effectIndex = 0 ; effectIndex < g_MaxHusksAmount; effectIndex++)
	{
		const MastermindInstanceHandToEntityLinkedEffect& effect = m_HandToHuskCombatLinkedEffect[effectIndex];

		const MastermindHandIndex handIndex = effect.GetHandIndex();
		if (effect.IsUsed() && (handIndex != stealingHandIndex))
		{	// Do not steal from this hand if it is only linked to 1 entity.
			if (CountHuskCombatLinkedEffectsForMastermindHand(handIndex) > 1)
			{
				entity = gEnv->pEntitySystem->GetEntity(effect.GetEntityID());
				if (entity != NULL)
				{
					entityDistanceSq = Distance::Point_PointSq(stealingHandPos, entity->GetWorldPos());

					bool acceptFlag = (closestEffectIndex < 0);
					if (!acceptFlag)
					{
						acceptFlag = (entityDistanceSq < closestEntityDistanceSq);
					}
					if (acceptFlag)
					{
						closestEntityDistanceSq = entityDistanceSq;
						closestEffectIndex = effectIndex;
					}
				}				
			}
		}
	}

	return closestEffectIndex;
}


// ============================================================================
//	Get the index of the Husk combat linked effect that has been assigned to a
//	specific entity ID.
//
//	In:		The entity ID (0 will abort!)
//
//	Returns:	The corresponding Husk combat linked effect index or -1 if none could
//				be found.
//
int ModuleInstanceHuskFormation::IndexOfHuskCombatLinkedEffectForEntityID(const EntityId entityID) const
{
	if (entityID == (EntityId)0)
	{
		return -1;
	}

	int effectIndex;

	for (effectIndex = 0 ; effectIndex < g_MaxHusksAmount ; effectIndex++)
	{
		const MastermindInstanceHandToEntityLinkedEffect& effect = m_HandToHuskCombatLinkedEffect[effectIndex];
		if (effect.IsUsed())
		{
			if (effect.GetEntityID() == entityID)
			{
				return effectIndex;
			}
		}
	}

	return -1;	
}


// ============================================================================
//	Get the index of the first unused buffed linked effect.
//
//	Returns:	The index of an unused buffed linked effect or -1 if all
//				are in use.
//
int ModuleInstanceHuskFormation::IndexOfUnusedHuskCombatLinkedEffect() const
{
	int effectIndex;

	for (effectIndex = 0 ; effectIndex < g_MaxHusksAmount ; effectIndex++)
	{
		if (!m_HandToHuskCombatLinkedEffect[effectIndex].IsUsed())
		{
			return effectIndex;
		}
	}

	return -1;
}


// ============================================================================
//	Count the amount of Husks in combat that are linked to a Mastermind's hand with
//	buffing linked effects.
//
//	In:			The Mastermind hand index (MastermindHandIndex_Invalid will
//				abort!)
//
//	Return:		The amount of Husks in combat that are linked to this hand (>= 0).
//
int ModuleInstanceHuskFormation::CountHuskCombatLinkedEffectsForMastermindHand(
	const MastermindHandIndex handIndex) const
{
	IF_UNLIKELY (handIndex == MastermindHandIndex_Invalid)
	{
		return 0;
	}

	int effectIndex;
	int usageCount = 0;

	for (effectIndex = 0 ; effectIndex < g_MaxHusksAmount ; effectIndex++)
	{
		const MastermindInstanceHandToEntityLinkedEffect& effect = m_HandToHuskCombatLinkedEffect[effectIndex];
		if (effect.IsUsed())
		{
			if (effect.GetHandIndex() == handIndex)
			{
				usageCount++;
			}
		}
	}

	return usageCount;
}


void ModuleInstanceHuskFormation::LinkHandWithEntityOnOtherSameSideHand(const MastermindHandIndex targetHandIndex, const MastermindHandIndex preferredHandIndex)
{
	int effectIndex = IndexOfHuskCombatLinkedEffectForHand(preferredHandIndex);
	if (effectIndex < 0)
	{	
		effectIndex = IndexOfAnyHuskCombatLinkedEffect();
		if (effectIndex < 0)
		{	// Apparently no hand is connected, so we cannot do anything useful now.
			return;
		}
	}
	const EntityId entityID = m_HandToHuskCombatLinkedEffect[effectIndex].GetEntityID();

	const int newEffectIndex = IndexOfUnusedHuskCombatLinkedEffect();
	CRY_ASSERT_MESSAGE((newEffectIndex >= 0), "Not enough combat link effects available (too many Husk entities!)");
	if (newEffectIndex >= 0)
	{	// Assign this unused entry to this entity.
		MastermindInstanceHandToEntityLinkedEffect& effect = m_HandToHuskCombatLinkedEffect[newEffectIndex];
		effect.SetHandIndex(targetHandIndex);
		effect.SetEntityID(entityID);
	}
}


int ModuleInstanceHuskFormation::IndexOfAnyHuskCombatLinkedEffect()
{
	for (int effectIndex = 0 ; effectIndex < g_MaxHusksAmount ; effectIndex++)
	{
		const MastermindInstanceHandToEntityLinkedEffect& effect = m_HandToHuskCombatLinkedEffect[effectIndex];
		if (effect.IsUsed())
		{
			return effectIndex;
		}
	}

	return -1;
}


// ============================================================================
//	Get the first index of the Husk combat linked effect that has been assigned 
//	to a specific hand.
//
//	In:		The hand index (MastermindHandIndex_Invalid will abort!)
//
//	Returns:	The corresponding Husk combat linked effect index or -1 if none could
//				be found.
//
int ModuleInstanceHuskFormation::IndexOfHuskCombatLinkedEffectForHand(const MastermindHandIndex handIndex) const
{
	if (handIndex == MastermindHandIndex_Invalid)
	{
		return -1;
	}

	for (int effectIndex = 0 ; effectIndex < g_MaxHusksAmount ; effectIndex++)
	{
		const MastermindInstanceHandToEntityLinkedEffect& effect = m_HandToHuskCombatLinkedEffect[effectIndex];
		if (effect.IsUsed())
		{
			if (effect.GetHandIndex() == handIndex)
			{
				return effectIndex;
			}
		}
	}

	return -1;	
}


// ============================================================================
//	Get the world-space position on a Husk to which we should link the combat
//	effect from the Mastermind's hand.
//
//	In:		The husk entity (NULL will abort!)
//	Out:	Return-value: the resulting world-space position (NULL is invalid!)
//
//	Returns:	True if a position was returned; otherwise false.
//
bool ModuleInstanceHuskFormation::RetrieveHuskCombatLinkTargetPos(const IEntity* entity, Vec3* targetWorldPos) const
{
	assert(targetWorldPos != NULL);

	if (entity == NULL)
	{
		return false;
	}
	
	*targetWorldPos = entity->GetWorldPos();
	return true;
}


// ============================================================================
//	Stop all the combat effects.
//
void ModuleInstanceHuskFormation::StopAllCombatEffects()
{
	StopCombatEffectsEnergyOnHands();
	StopCombatEffectsTransferEnergyFromHandsToHusks();
	StopCombatEffectsEnergyOnHusks();
}


// ============================================================================
//	Stop combat effect: Energy on hands.
//
void ModuleInstanceHuskFormation::StopCombatEffectsEnergyOnHands()
{
	int index;
	for (index = 0 ; index < MastermindHandIndex_TotalAmount ; index++)
	{
		m_HandCombatEffect[index].StopEmitter();
	}
}


// ============================================================================
//	Stop combat effect: Transfer energy between hand and husks.
//
void ModuleInstanceHuskFormation::StopCombatEffectsTransferEnergyFromHandsToHusks()
{
	int index;
	for (index = 0 ; index < g_MaxHusksAmount ; index++)
	{
		m_HandToHuskCombatLinkedEffect[index].StopEmitter();
	}
}


// ============================================================================
//	Stop combat effect: Energy on husks.
//
void ModuleInstanceHuskFormation::StopCombatEffectsEnergyOnHusks()
{
	assert(m_OwnerInstance != NULL);
	const ModuleInstanceHuskInfos& huskInfos = m_OwnerInstance->GetHuskInfos();

	MastermindHusk::CMastermindHuskEntity *huskEntity = NULL;

	ModuleInstanceHuskInfos::const_iterator iter;
	ModuleInstanceHuskInfos::const_iterator iterEnd = huskInfos.end();
	for (iter = huskInfos.begin() ; iter != iterEnd; ++iter)
	{		
		huskEntity = m_OwnerInstance->GetHuskEntityExtension(iter->m_EntityID);
		IF_UNLIKELY (huskEntity != NULL)
		{
			huskEntity->RequestDisableRecieveCombatEnergyEffect();
		}
	}
}


void ModuleInstanceHuskFormation::ResetHuskEnergizeSelection()
{
	for (int index = 0 ; index < g_MaxHusksAmount ; index++)
	{
		m_EnergizedHuskEntityIDs[index] = (EntityId)0;
	}
}


// ============================================================================
//	Determine which husks to energize so that they will start to fire:
//  RapidFire formation.
//
void ModuleInstanceHuskFormation::DecideWhichHusksToEnergizeForRapidFire()
{
	const int maxEnergizedHusksAmount = m_OwnerInstance->GetConfig().m_FormationNormalRapidFireMaxActivatedHusks;
	DecideWhichHusksToEnergize(maxEnergizedHusksAmount);
}


// ============================================================================
//	Determine which husks to energize so that they will start to fire:
//  HeavyBlast formation.
//
void ModuleInstanceHuskFormation::DecideWhichHusksToEnergizeForHeavyBlast()
{
	DecideWhichHusksToEnergize(g_MaxHusksAmount);
}


// ============================================================================
//	Decide which husks to energize.
//
//	This function will fill 'm_EnergizedHuskEntityIDs' with a nicely alternating
//	left-right pattern as best as possible.
//
//	In:		The maximum amount of husks we are allowed to energize (>= 0).
//
void ModuleInstanceHuskFormation::DecideWhichHusksToEnergize(const int maxEnergizedHusksAmount)
{
	assert(maxEnergizedHusksAmount >= 0);

	ResetHuskEnergizeSelection();

	assert(m_OwnerInstance != NULL);
	const ModuleInstanceHuskInfos& huskInfos = m_OwnerInstance->GetHuskInfos();	

	// Divide the Husks into a left and right group by using a plane straight through the
	// Mastermind's pivot.
	IEntity* ownerEntity = m_OwnerInstance->GetEntity();
	const Vec3 forwardNormal = ownerEntity->GetForwardDir();
	const Vec3 upNormal(0.0f, 0.0f, 1.0f);
	const Vec3 leftwardsNormal = upNormal.Cross(forwardNormal);
	const Plane divisionPlane = Plane::CreatePlane(leftwardsNormal, ownerEntity->GetWorldPos());

	EntityId leftEntityIDs[g_MaxHusksAmount];
	EntityId rightEntityIDs[g_MaxHusksAmount];
	// (Safety code).
	for (int index = 0 ; index < g_MaxHusksAmount ; index++)
	{
		leftEntityIDs[index] = (EntityId)0;
		rightEntityIDs[index] = (EntityId)0;
	}
	int leftEntitiesAmount = 0;
	int rightEntitiesAmount = 0;

	ModuleInstanceHuskInfos::const_iterator iter;
	ModuleInstanceHuskInfos::const_iterator iterEnd = huskInfos.end();
	for (iter = huskInfos.begin() ; iter != iterEnd; ++iter)
	{		
		const EntityId huskEntityID = iter->m_EntityID;
		IEntity* huskEntity = gEnv->pEntitySystem->GetEntity(huskEntityID);
		if (huskEntity != NULL)
		{
			if (divisionPlane.DistFromPlane(huskEntity->GetWorldPos()) >= 0.0f)
			{
				if (leftEntitiesAmount < g_MaxHusksAmount)
				{
					leftEntityIDs[leftEntitiesAmount] = huskEntityID;
					leftEntitiesAmount++;
				}
			}
			else
			{
				if (rightEntitiesAmount < g_MaxHusksAmount)
				{
					rightEntityIDs[rightEntitiesAmount] = huskEntityID;
					rightEntitiesAmount++;
				}
			}
		}
	}
	const int totalEntitiesAmount = leftEntitiesAmount + rightEntitiesAmount;

	// Try to make a fair distribution between left and right if possible.
	int pickedLeftAmount = 0;
	int pickedRightAmount = 0;	
	const int energizeAmount = min(maxEnergizedHusksAmount, totalEntitiesAmount);
	for (int energizeIndex = 0 ; energizeIndex < energizeAmount ; energizeIndex++)
	{
		bool pickLeftFlag;
		if (leftEntitiesAmount == 0)
		{	// We can only pick on the right side.
			pickLeftFlag = false;
		}
		else if (rightEntitiesAmount == 0)
		{	// We can only pick on the left side.
			pickLeftFlag = true;
		}
		else
		{	// Pick the side which has the least amount picked so far.
			assert(leftEntitiesAmount > 0);
			assert(rightEntitiesAmount > 0);
			pickLeftFlag = (pickedLeftAmount < pickedRightAmount);
		}

		EntityId pickedEntityID = (EntityId)0;
		if (pickLeftFlag)
		{
			int randomIndex = Random(leftEntitiesAmount);
			pickedEntityID = leftEntityIDs[randomIndex];
			leftEntityIDs[randomIndex] = leftEntityIDs[leftEntitiesAmount - 1];
			leftEntityIDs[leftEntitiesAmount - 1] = (EntityId)0; // (Safety code).
			leftEntitiesAmount--;
			pickedLeftAmount++;
		}
		else
		{
			int randomIndex = Random(rightEntitiesAmount);
			pickedEntityID = rightEntityIDs[randomIndex];
			rightEntityIDs[randomIndex] = rightEntityIDs[rightEntitiesAmount - 1];
			rightEntityIDs[rightEntitiesAmount - 1] = (EntityId)0; // (Safety code).
			rightEntitiesAmount--;
			pickedRightAmount++;
		}

		m_EnergizedHuskEntityIDs[energizeIndex] = pickedEntityID;
	}
}


// ============================================================================
//	Query if a husk is or will be energized.
//
//	In:		The entity ID of the husk.
//
//	Returns:	True if energized; otherwise false.
//
bool ModuleInstanceHuskFormation::IsHuskEnergized(const EntityId entityID) const
{
	if (entityID == (EntityId)0)
	{
		return false;
	}

	int index;
	for (index = 0 ; index < m_UpperEnergizedHuskEntityIndex ; index++)
	{
		if (m_EnergizedHuskEntityIDs[index] == entityID)
		{
			return true;
		}
	}

	return false;
}


void ModuleInstanceHuskFormation::ProgressEnergizationSequence()
{
	if (m_UpperEnergizedHuskEntityIndex >= g_MaxHusksAmount)
	{
		return;
	}

	const float elapsedTime = (gEnv->pTimer->GetFrameStartTime() - m_EnergizationBeganTimeIndex).GetSeconds();

	float sequentialHuskEnergizationDelay = 0.1f;
	if (m_FormationVariation == fvNormalRapidFire)
	{
		sequentialHuskEnergizationDelay = m_OwnerInstance->GetConfig().m_FormationNormalRapidFireEnergizeDelayPerHusk;
	}
	else if (m_FormationVariation == fvNormalHeavyBlast)
	{
		sequentialHuskEnergizationDelay = 1.0f / g_MaxHusksAmount; // Energize all husks within a second.
	}
	
	assert(sequentialHuskEnergizationDelay > 0.0f);

	const int newUpperIndex = (int)(elapsedTime / sequentialHuskEnergizationDelay);
	if (newUpperIndex >= g_MaxHusksAmount)
	{
		m_UpperEnergizedHuskEntityIndex = g_MaxHusksAmount;
	}
	else
	{
		m_UpperEnergizedHuskEntityIndex = newUpperIndex;
	}
}


// ============================================================================
//	Progress the heavy-blast Husk linking effect for a group of Husks.
//
//	In:		The ID of the attack that is symbolized by the effects we want
//			to render (an invalid ID will abort!)
//	In:		An array that contains all the formation joint indices of the group 
//			(NULL is invalid!)
//	In:		The amount of formation joint indices (>= 0).
//	In:		The formation joint index of the pivot Husk (where the heavy-blast
//			attack will be fired from).
//	In,out:	The next available linked effect entry index (>= 0) (NULL is invalid).
//	Out:	The entity ID of the pivot husk or 0 if none is available or if the 
//			heavy blast cannot yet be fired from the pivot formation joint 
//			(NULL will ignore).
//
void ModuleInstanceHuskFormation::ProgressHeavyBlastHuskLinkingEffectPerGroup(
	const Mastermind::AttackID attackID,
	const FormationJointIndex* formationJointIndices,
	const int formationJointIndicesAmount,
	const FormationJointIndex pivotFormationJointIndex,
	int* nextEffectEntryIndex,
	EntityId* resultPivotEntityID)
{
	assert(formationJointIndices != NULL);
	assert(formationJointIndicesAmount >= 0);
	assert(nextEffectEntryIndex != NULL);
	assert(m_OwnerInstance != NULL);

	ModuleInstanceHuskEntityIDs huskEntityIDs;

	if (resultPivotEntityID != NULL)
	{
		*resultPivotEntityID = (EntityId)0;
	}

	// Do not render the charge up effects until the Husk is actually at the center of the formation.
	if (!CanPerformAttack(attackID))
	{
		return;
	}

	// Determine where the pivot position is located at.
	m_OwnerInstance->RetrieveHuskEntitiesLinkedWithFormationJointIndex(
		pivotFormationJointIndex, &huskEntityIDs);
	if (huskEntityIDs.GetSize() <= 0)
	{
		return;
	}
	IEntity* pivotHuskEntity = gEnv->pEntitySystem->GetEntity(huskEntityIDs[0]);
	if (pivotHuskEntity == NULL)
	{
		return;
	}
	
	if (resultPivotEntityID != NULL)
	{
		*resultPivotEntityID = pivotHuskEntity->GetId();
	}

	const Vec3& pivotWorldPos = pivotHuskEntity->GetWorldPos();

	int index;	
	for (index = 0 ; index < formationJointIndicesAmount ; index++)
	{
		const FormationJointIndex formationJointIndex = formationJointIndices[index];

		m_OwnerInstance->RetrieveHuskEntitiesLinkedWithFormationJointIndex(
			formationJointIndex, &huskEntityIDs);

		int entityIndex;
		int entitiesAmount = huskEntityIDs.GetSize();
		for (entityIndex = 0 ; entityIndex < entitiesAmount ; entityIndex++)
		{
			const EntityId entityID = huskEntityIDs[entityIndex];
			IEntity* huskEntity = gEnv->pEntitySystem->GetEntity(entityID);
			if (huskEntity != NULL)
			{
				int assignedEffectEntryIndex = *nextEffectEntryIndex;
				if (assignedEffectEntryIndex >= g_MaxHusksAmount)
				{
					assert(false);
					return;
				}

				MastermindInstanceLinkedEffect& effect = m_HeavyBlastHuskLinkedEffect[assignedEffectEntryIndex];
				effect.BetweenPoints(huskEntity->GetWorldPos(), pivotWorldPos);
				effect.Update();

				*nextEffectEntryIndex = assignedEffectEntryIndex + 1;
			}
		}
	}
}


// ============================================================================
//	Stop the remaining unused heavy-blast linking effects.
//
//	In:		The first unused entry index (>= 0).
//
void ModuleInstanceHuskFormation::StopUnusedHeavyBlastLinkingEffects(int nextEffectEntryIndex)
{
	assert(nextEffectEntryIndex >= 0);

	// (This code is not pretty but it will suffice for now).
	while (nextEffectEntryIndex < g_MaxHusksAmount)
	{
		m_HeavyBlastHuskLinkedEffect[nextEffectEntryIndex].StopEmitter();
		nextEffectEntryIndex++;
	}
}


// ============================================================================
//	Stop all heavy-blast linking effects.
//
void ModuleInstanceHuskFormation::StopAllHeavyBlastLinkingEffects()
{
	int index;

	for (index = 0 ; index < g_MaxHusksAmount ; index++)
	{
		m_HeavyBlastHuskLinkedEffect[index].StopEmitter();		
	}
}


// ============================================================================
//	Progress the heavy-blast Husk 'cannot charge' effect for a group of Husks.
//
//	In:		An array that contains all the formation joint indices of the group 
//			(NULL is invalid!)
//	In:		The amount of formation joint indices (>= 0).
//	In,out:	The next available linked effect entry index (>= 0) (NULL is invalid).
//
void ModuleInstanceHuskFormation::ProgressHeavyBlastCannotChargeHuskEffectPerGroup(
	const FormationJointIndex* formationJointIndices,
	const int formationJointIndicesAmount,
	int* nextEffectEntryIndex)
{
	assert(formationJointIndices != NULL);
	assert(formationJointIndicesAmount >= 0);
	assert(nextEffectEntryIndex != NULL);
	assert(m_OwnerInstance != NULL);

	ModuleInstanceHuskEntityIDs huskEntityIDs;

	int index;	
	for (index = 0 ; index < formationJointIndicesAmount ; index++)
	{
		const FormationJointIndex formationJointIndex = formationJointIndices[index];

		m_OwnerInstance->RetrieveHuskEntitiesLinkedWithFormationJointIndex(
			formationJointIndex, &huskEntityIDs);

		int entityIndex;
		int entitiesAmount = huskEntityIDs.GetSize();
		for (entityIndex = 0 ; entityIndex < entitiesAmount ; entityIndex++)
		{
			const EntityId entityID = huskEntityIDs[entityIndex];
			IEntity* huskEntity = gEnv->pEntitySystem->GetEntity(entityID);
			if (huskEntity != NULL)
			{
				int assignedEffectEntryIndex = *nextEffectEntryIndex;
				if (assignedEffectEntryIndex >= g_MaxHusksAmount)
				{
					assert(false);
					return;
				}

				m_HeavyBlastHuskCannotChargeEffects[assignedEffectEntryIndex].SetPosition(huskEntity->GetWorldPos());

				*nextEffectEntryIndex = assignedEffectEntryIndex + 1;
			}
		}
	}
}


// ============================================================================
//	Stop the remaining unused heavy-blast 'cannot charge' husk effects.
//
//	In:		The first unused entry index (>= 0).
//
void ModuleInstanceHuskFormation::StopUnusedHeavyBlastCannotChargeHuskEffects(int nextEffectEntryIndex)
{
	assert(nextEffectEntryIndex >= 0);

	// (This code is not pretty but it will suffice for now).
	while (nextEffectEntryIndex < g_MaxHusksAmount)
	{
		m_HeavyBlastHuskCannotChargeEffects[nextEffectEntryIndex].StopEmitter();
		nextEffectEntryIndex++;
	}
}


// ============================================================================
//	Stop all heavy-blast 'cannot charge' husk effects.
//
void ModuleInstanceHuskFormation::StopAllHeavyBlastCannotChargeHuskEffects()
{
	int index;

	for (index = 0 ; index < g_MaxHusksAmount ; index++)
	{
		m_HeavyBlastHuskCannotChargeEffects[index].StopEmitter();		
	}
}


// ============================================================================
//	Progress a heavy-blast charge-up effect.
//
//	In:		The entity that is is charging up (NULL if none).
//	In,out:		The effect to modify (NULL if invalid!)
//
void ModuleInstanceHuskFormation::ProgressHeavyBlastChargeUpEffect(
	const IEntity* entity, MastermindInstanceSimpleEffect* simpleEffect)
{
	assert(simpleEffect != NULL);
	
	if (entity != NULL)
	{
		simpleEffect->SetPosition(entity->GetWorldPos());
	}
	else
	{
		simpleEffect->StopEmitter();
	}
}


// ============================================================================
//	Progress a heavy-blast shoot effect.
//
//	In:		The entity that is is charging up (NULL if none).
//	In:		True if a heavy-blast has been shot; false if not.
//	In,out:		The effect to modify (NULL if invalid!)
//
void ModuleInstanceHuskFormation::ProgressHeavyBlastShootEffect(
	const IEntity* entity, const bool shotFiredFlag, MastermindInstanceSimpleEffect* simpleEffect)
{
	assert(simpleEffect != NULL);

	if ((entity != NULL) && shotFiredFlag)
	{
		simpleEffect->SetPosition(entity->GetWorldPos());
	}
	else
	{
		simpleEffect->StopEmitter();
	}
}


// ============================================================================
//	Get the first living husk that is linked to formation joint.
//
//	In:		The index of the formation joint (an invalid one will abort).
//
//	Returns:	The husk entity extention; otherwise NULL.
//
MastermindHusk::CMastermindHuskEntity* ModuleInstanceHuskFormation::GetFirstLivingHuskLinkedToFormationJointIndex(
	const FormationJointIndex formationJointIndex) const
{
	assert(m_OwnerInstance != NULL);

	MastermindHusk::CMastermindHuskEntity* huskEntityExtension = NULL;
	ModuleInstanceHuskEntityIDs huskEntityIDs;
	m_OwnerInstance->RetrieveHuskEntitiesLinkedWithFormationJointIndex(formationJointIndex, &huskEntityIDs);
	int entityIndex;
	int entitiesAmount = huskEntityIDs.GetSize();
	for (entityIndex = 0 ; entityIndex < entitiesAmount ; entityIndex++)
	{
		huskEntityExtension = m_OwnerInstance->GetHuskEntityExtension(huskEntityIDs[entityIndex]);
		if (huskEntityExtension != NULL)
		{
			if ( !(huskEntityExtension->IsDead()) )
			{
				return huskEntityExtension;
			}
		}
	}

	return NULL;
}


} // namespace Mastermind
