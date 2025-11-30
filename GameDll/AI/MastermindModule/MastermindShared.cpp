// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Shared
// ====
// ==== Various definitions that are shared between the mastermind 
// ==== module/instance and other game systems.
// ====
//


#include "StdAfx.h"

#include "Module/MastermindModule.h"



namespace Mastermind
{


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- MastermindModuleInstanceConfigLightningEffect --
//
// ============================================================================
// ============================================================================
// ============================================================================


MastermindModuleInstanceConfigLightningEffect::MastermindModuleInstanceConfigLightningEffect() :
	m_EffectName()
	, m_MaterialName()
	, m_MinRestartDelay(0.0f)
	, m_MaxRestartDelay(0.0f)
{
}


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- MastermindModuleInstanceConfig -- MastermindModuleInstanceConfig --
//
// ============================================================================
// ============================================================================
// ============================================================================


MastermindModuleInstanceConfig::MastermindModuleInstanceConfig() :
	m_SearchRadius(0.0f)
	, m_ResurrectionRadius(0.0f)
	, m_CorpseAvailableSignal()
	, m_CorpseUnavailableSignal()
	, m_RefillStationAvailableSignal()
	, m_RefillStationUnavailableSignal()
	, m_RefillHusksSignal()
	, m_NoRefillHusksSignal()
	, m_ShieldForwardOffset(0.0f)
	, m_ShieldUpwardOffset(0.0f)
	, m_HusksSpawnedSignal()
	, m_HusksAllDestroyedSignal()
	, m_ResurrectionSequenceLockSignal()
	, m_ResurrectionSequenceUnlockSignal()
	, m_EnemySpottedByHuskNotifyDelay(0.0f)	
	, m_KamikazeDelay(0.0f)
	, m_CallReinforcementsHuskAmountThreshold(0)	
	, m_HuskAmountFromActorCorpse(1)
	, m_ReplenisherStationHuskThreshold(10)
	, m_PreferFullHuskRefillSignal()
	, m_UnpreferFullHuskRefillSignal()
	, m_InitialFullRefillPreventionDelay(0.0f)
	, m_ShieldRechargeInitialDelay(0.0f)
	, m_ShieldUsageDelay(0.0f)
	, m_ShieldRechargeDelay(0.0f)
	, m_ShieldCollapsibleFlag(false)
	, m_ShieldEnabledSignal()
	, m_ShieldDisabledSignal()
	, m_ShieldAvailableSignal()
	, m_ShieldUnavailableSignal()
	, m_HuskReplenisherInvalidatedSignal()
	, m_HuskFormationOfsAngularVelocity(100.0f)
	, m_HuskFormationDefAngularVelocity(100.0f)
	, m_ThreatResponseDefaultHuskWeaponItem()
	, m_ThreatResponseRaisedFormationHuskWeaponItem()
	, m_HuskFireModeRapidFire()
	, m_HuskFireModeHeavyBlast()
	, m_HuskFireModeAttackOverWall()
	, m_PreferHuskKamikazeSignal()
	, m_UnpreferHuskKamikazeSignal()
	, m_DefaultThreatAssessmentResponseDelay(0.0f)
	, m_CloakedThreatAssessmentResponseDelay(0.0f)
	, m_MinAssessedThreatResponseDuration(0.0f)
	, m_FormationPreferenceChangedSignal()
	, m_FormationPreferenceMatchedSignal()
	, m_PreferNormalHuskFormationSignal()
	, m_UnpreferNormalHuskFormationSignal()
	, m_PreferShieldHuskFormationSignal()
	, m_UnpreferShieldHuskFormationSignal()
	, m_PreferGuardHuskFormationSignal()
	, m_UnpreferGuardHuskFormationSignal()
	, m_HuskShieldFormationDamageReductionFactor()
	, m_AttackOverWallPredictionHaloOffsetZ(0.0f)
	, m_AttackOverWallPredictionHaloRadius(0.0f)
	, m_AttackOverWallPredictionHaloIntervals(1)
	, m_AttackOverWallPredictionHaloScanDistance(0.0f)
	, m_AttackOverWallAllowedSignal()
	, m_AttackOverWallDisallowedSignal()
	, m_AttackOverWallVisibleRampUpDelay(0.0f)
	, m_AttackOverWallHiddenRampDownDelay(0.0f)	
	, m_AttackOverWallMinDuration(0.0f)
	, m_BuffRechargeDelay(0.0f)
	, m_BuffDistance(100.0f)
	, m_BuffDelayAfterLoosingAllHusks(0.0f)	
	, m_HuskTrailsOnlyDuringFluxFormation(false)
	, m_EffectNameEMPChargeUp()
	, m_LightningEffectEMPWarningArea()
	, m_EffectNameEMPWave()
	, m_EffectNameChargingUpBuff()
	, m_EffectNameChargingUpBuffHands()
	, m_LightningEffectCastingBetweenHandsAndBuffedEntities()
	, m_EffectNameCastingHands()
	, m_EffectNameCoverCorpseToHideSwap()
	, m_EffectNameLiftingCorpse()
	, m_EffectNameDismemberCorpse()	
	, m_EffectNameGibCorpseAndExtractHusks()	
	, m_EffectNameHuskBirth()
	, m_LightningEffectBetweenHandsAndHusksInCombat()
	, m_LightningEffectHeavyBlastBetweenHusks()
	, m_EffectNameHeavyBlastHuskChargeUp()
	, m_EffectNameHeavyBlastCannotChargeHusk()
	, m_EffectNameHeavyBlastShot()
	, m_LightningEffectResurrectionLink()
	, m_EffectNameResurrectionHand()
	, m_EffectNameHuskCombatHand()
	, m_BuffableCandidatesInFrontOffset(0.0f)
	, m_BuffedEntitiesInFrontOffset(0.0f)
	, m_StartBuffingCandidatesInFrontThreshold(0.75f)
	, m_FollowBuffedTargetsInFrontThreshold(0.75f)
	, m_ReinforcementPosMinOffset(0.0f)
	, m_ReinforcementPosMaxOffset(1.0f)
	, m_BuffEffectLinkDestinationJointName()
	, m_HuskClipPreventionRadius(1.0f)
	, m_HuskClipPreventionMinHeight(0.0f)
	, m_HuskReassignmentDurationNormalFormation(0.0f)
	, m_HuskReassignmentDurationHeavyBlastFormation(0.0f)
	, m_HuskReassignmentDurationGuardFormation(0.0f)
	, m_HuskReassignmentDurationAttackOverWallFormation(0.0f)
	, m_HuskReassignmentDelayWeakSpotGuardFormation(0.0f)
	, m_HuskReassignmentDurationWeakSpotGuardFormation(0.0f)
	, m_DirectedEMPHitType()
	, m_DirectedEMPPhysicalDamage(0.0f)
	, m_HuskGuardWeakSpotRedistributionDamageTreshold(0.0f)
	, m_HuskGuardWeakSpotRedistributionDelay(0.0f)
	, m_FormationNormalRapidFireHuskBatchSize(0)
	, m_FormationNormalRapidFireInitialFireDelay(0.0f)
	, m_FormationNormalRapidFireNextBatchDelay(0.0f)
	, m_FormationNormalRapidFireHuskCycleFiringDuration(0.0f)
	, m_FormationNormalRapidFireHuskCycleFiringDelay(0.0f)
	, m_FormationNormalRapidFireMaxActivatedHusks(1)
	, m_FormationNormalRapidFireEnergizeDelayPerHusk(0.1f)
	, m_FormationNormalHeavyBlastHuskBatchSize(0)
	, m_FormationNormalHeavyBlastInitialFireDelay(0.0f)
	, m_FormationNormalHeavyBlastNextBatchDelay(0.0f)
	, m_FormationNormalHeavyBlastHuskCycleFiringDuration(0.0f)
	, m_FormationNormalHeavyBlastHuskCycleFiringDelay(0.0f)
	, m_FormationNormalHeavyBlastReassignDelayUponCenterDestroyed(0.0f)
	, m_FormationNormalHeavyBlastCenterHuskDamageReductionScale(1.0f)
	, m_FormationAttackOverWallHuskBatchSize(0)
	, m_FormationAttackOverWallInitialFireDelay(0.0f)
	, m_FormationAttackOverWallNextBatchDelay(0.0f)
	, m_FormationAttackOverWallHuskCycleFiringDuration(0.0f)
	, m_FormationAttackOverWallHuskCycleFiringDelay(0.0f)
{
}


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- MasterminInstanceAnimationHuskJointPoses -- 
//
// ============================================================================
// ============================================================================
// ============================================================================


MasterminInstanceAnimationHuskJointPoses::MasterminInstanceAnimationHuskJointPoses()
{
	SetIdentity();	
}


void MasterminInstanceAnimationHuskJointPoses::SetIdentity()
{
	int index;
	for (index = 0 ; index < HuskAnimationJoint_TotalAmount ; index++)
	{	
		m_AniJointRelPoses[index].SetIdentity();
	}
}


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- MastermindInstanceHuskUsageConfig -- MastermindInstanceHuskUsageConfig --
//
// ============================================================================
// ============================================================================
// ============================================================================


MastermindInstanceHuskUsageConfig::MastermindInstanceHuskUsageConfig() :
	m_HuskResurrectionAmount(1)
	, m_FullKamikazeHuskAmountThreshold(0)
{
}


void MastermindInstanceHuskUsageConfig::Serialize(TSerialize ser)
{
	ser.BeginGroup("MastermindInstanceHuskUsageConfig");

	assert(false); // TODO!

	ser.EndGroup();
}


} // namespace Mastermind