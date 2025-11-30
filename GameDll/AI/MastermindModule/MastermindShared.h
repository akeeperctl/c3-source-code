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


#pragma once

#ifndef MastermindShared_h
#define MastermindShared_h


namespace Mastermind
{


// Container for attributes for a lightning effect used by the Mastermind.
class MastermindModuleInstanceConfigLightningEffect
{
public:

	// The name of the lightning effect.
	string                              m_EffectName;

	// The material name of the lightning effect.
	string                              m_MaterialName;

	// Minimum time to delay before restarting the effect while it is enabled 
	// (>= 0.0f) (in seconds).
	float                               m_MinRestartDelay;

	// Maximum time to delay before restarting the effect while it is enabled 
	// (>= 0.0f) (in seconds).
	float                               m_MaxRestartDelay;


public:
	MastermindModuleInstanceConfigLightningEffect();
};


// Just a helper container in which to store the configuration for the Mastermind
// module instance.
class MastermindModuleInstanceConfig
{
public:

	// The search radius (from the pivot of the owner agent) (>= 0.0f) 
	// (in meters). This is the area in which the Mastermind will know about
	// potential resurrection targets (should thus be at least the size of 
	float								m_SearchRadius;

	// The resurrection radius (from the pivot of the owner agent) (>= 0.0f)
	// (in meters). So this is actually the area in which the resurrection
	// spell can reach.
	float								m_ResurrectionRadius;

	// The name of the signal that should be send to the owner when resurrectable
	// corpses are within the search range.
	string                              m_CorpseAvailableSignal;

	// The name of the signal that should be send to the owner when resurrectable
	// corpses are not within the search range.
	string                              m_CorpseUnavailableSignal;

	// The name of the signal that should be send to the owner when refill stations
	// are within the search range.
	string                              m_RefillStationAvailableSignal;

	// The name of the signal that should be send to the owner when refill stations
	// are not within the search range.
	string                              m_RefillStationUnavailableSignal;

	// The name of the signal that should be send to the owner when the Mastermind
	// needs to actively search for more husks (if these are available).
	string								m_RefillHusksSignal;

	// The name of the signal that should be send to the owner when the Mastermind 
	// does not need any more Husks.
	string								m_NoRefillHusksSignal;

	// The shield entity forward offset distance (in meters).
	float								m_ShieldForwardOffset;

	// The shield entity upwards offset distance (in meters).
	float								m_ShieldUpwardOffset;

	// The name of the signal that should be send to the owner when husks
	// have been spawned.
	string								m_HusksSpawnedSignal;

	// The name of the signal that should be send to the owner when all
	// spawned husks have been destroyed.
	string								m_HusksAllDestroyedSignal;

	// The name of the signal that should be send to the owner when 
	// the module is locked into a resurrection sequence.
	string								m_ResurrectionSequenceLockSignal;

	// The name of the signal that should be send to the owner when
	// the module is no longer locked into a resurrection sequence.
	string								m_ResurrectionSequenceUnlockSignal;

	// The delay before the Mastermind and the other Husks will be reported
	// of the sighting of an enemy by one of the Husks (>= 0.0f) (in seconds).
	// This setting is mostly relevant for when the Mastermind is in defensive 
	// mode and the player has managed to sneak up behind him.
	float								m_EnemySpottedByHuskNotifyDelay;

	// How long to delay before actually sending the Husks into Kamikaze
	// when the amount of Husks is beneath the threshold (>= 0.0f)
	// (in seconds).
	float                               m_KamikazeDelay;

	// DEPRECATED
	// If the amount of Husk reaches this threshold we will call in the
	// reinforcements (>= 0).
	int                                 m_CallReinforcementsHuskAmountThreshold;

	// The amount of Husks that we can spawn from dead actor corpses (> 0).
	int                                 m_HuskAmountFromActorCorpse;

	// The threshold husks amount in a Husk replenisher that will make
	// us differentiate between 'small' and 'big (> 0).
	int									m_ReplenisherStationHuskThreshold;

	// The name of the signal that should be send to the owner when 
	// the Mastermind should prefer full husk refills.
	string								m_PreferFullHuskRefillSignal;

	// The name of the signal that should be send to the owner when 
	// the Mastermind should no longer prefer full husk refills.
	string								m_UnpreferFullHuskRefillSignal;

	// How long to delay before the mastermind should be allowed to
	// go to Husk refill stations for full refills (>= 0.0f) (in seconds).
	// If 0.0f then there is no prevention.
	float								m_InitialFullRefillPreventionDelay;

	// The initial shield recharge delay (during which the shield is not 
	// available) (>= 0.0f) (in seconds).
	float                               m_ShieldRechargeInitialDelay;

	// How long to delay using the shield after loosing all the Husks
	// (>= 0.0f) (in seconds).
	float                               m_ShieldUsageDelay;

	// The shield recharge delay (during which the shield is not available) 
	// (>= 0.0f) (in seconds) (-1.0f if there is no recharge delay).
	float                               m_ShieldRechargeDelay;

	// True if the shield is collapsable; false if not.
	bool                                m_ShieldCollapsibleFlag;

	// The name of the signal that should be send to the owner when 
	// the Mastermind has enabled his shield.
	string                              m_ShieldEnabledSignal;

	// The name of the signal that should be send to the owner when 
	// the Mastermind has disabled his shield (or when it has collapsed).
	string                              m_ShieldDisabledSignal;

	// The name of the signal that should be send to the owner when 
	// the Mastermind has a shield available.
	string                              m_ShieldAvailableSignal;

	// The name of the signal that should be send to the owner when 
	// the Mastermind has no shield available.
	string                              m_ShieldUnavailableSignal;

	// The name of the signal that should be send to the owner when 
	// when a Husk Replenisher become invalidate.
	string                              m_HuskReplenisherInvalidatedSignal;

	// The angular velocity of the husk offensive formation rotation (in radians / second)
	// (so this is for each individual husk).
	float                               m_HuskFormationOfsAngularVelocity;

	// The angular velocity of the husk defensive formation rotation (in radians / second).	
	float                               m_HuskFormationDefAngularVelocity;

	//<<<< spruit
	// The item name of the rapid fire default Husk weapon.
	string                              m_ThreatResponseDefaultHuskWeaponItem;
	
	// <<< todo: deprecated
	// The item name of the weapon that the Husks should use when in Raised formation
	// (attack over wall).
	string                              m_ThreatResponseRaisedFormationHuskWeaponItem;

	// The name of the weapon firemode for: rapid fire.
	string                              m_HuskFireModeRapidFire;

	// The name of the weapon firemode fir: heavy blast.
	string                              m_HuskFireModeHeavyBlast;

	// The name of the weapon firemode fir: heavy blast.
	string                              m_HuskFireModeAttackOverWall;

	// The name of the signal that should be send to the owner 
	// when it is preferred to send remaining Husks into kamikaze.
	string                              m_PreferHuskKamikazeSignal;

	// The name of the signal that should be send to the owner 
	// when it is not preferred to send remaining Husks into kamikaze.
	string                              m_UnpreferHuskKamikazeSignal;

	// The default delay before the Mastermind is allowed to respond to
	// changes in the threat assessments of the attention target (>= 0.0f) 
	// (in seconds).
	float                               m_DefaultThreatAssessmentResponseDelay;

	// The delay before the Mastermind is allowed to respond to the
	// 'cloaked' threat assessment the attention target (>= 0.0f) 
	// (in seconds).
	float                               m_CloakedThreatAssessmentResponseDelay;

	// The minimum amount of time we should remain in the selected response
	// to a changed threat assessment before being allowed to respond to
	// new changes (>= 0.0f) (in seconds).
	float                               m_MinAssessedThreatResponseDuration;

	// The name of the signal that should be send to the owner when the preferred
	// Husk formation no longer matches the currently selected Husk formation.
	string                              m_FormationPreferenceChangedSignal;

	// The name of the signal that should be send to the owner when the preferred
	// Husk formation matches the currently selected Husk formation.
	string                              m_FormationPreferenceMatchedSignal;

	// The name of the signal that should be send to the owner when the normal
	// husk formation is preferred.
	string                              m_PreferNormalHuskFormationSignal;

	// The name of the signal that should be send to the owner when the normal
	// husk formation is not preferred.
	string                              m_UnpreferNormalHuskFormationSignal;

	// The name of the signal that should be send to the owner when the shield
	// husk formation is preferred.
	string                              m_PreferShieldHuskFormationSignal;

	// The name of the signal that should be send to the owner when the shield
	// husk formation is not preferred.
	string                              m_UnpreferShieldHuskFormationSignal;

	// The name of the signal that should be send to the owner when the guard
	// husk formation is preferred.
	string                              m_PreferGuardHuskFormationSignal;

	// The name of the signal that should be send to the owner when the guard
	// husk formation is not preferred.
	string                              m_UnpreferGuardHuskFormationSignal;

	// The current Husk damage reduction factor in the range of [0.0f .. 1.0f],
	// with 0.0f = full damage reduction.
	float                               m_HuskShieldFormationDamageReductionFactor;

	// Attack over wall prediction: scanning halo Z-offset.
	float                               m_AttackOverWallPredictionHaloOffsetZ;

	// Attack over wall prediction: scanning halo radius (>= 0.0f) (in meters).
	float                               m_AttackOverWallPredictionHaloRadius;

	// Attack over wall prediction: halo scanning intervals (> 0).
	int                                 m_AttackOverWallPredictionHaloIntervals;

	// Attack over wall prediction: halo maximum scanning distance (>= 0.0f) 
	// (in meters).
	float                               m_AttackOverWallPredictionHaloScanDistance;

	// The name of the signal that should be send to the owner when the husk formation
	// should be used to attack over a wall.
	string                              m_AttackOverWallAllowedSignal;

	// The name of the signal that should be send to the owner when the husk formation
	// should not be used to attack over a wall.
	string                              m_AttackOverWallDisallowedSignal;

	// Attack over wall: If the target remains more or less visible during 
	// this delay time, it will actually be counted as 'visible' (>= 0.0f)
	// (in seconds).
	float                               m_AttackOverWallVisibleRampUpDelay;

	// Attack over wall: A buffer time in which we allow the target to be 
	// intermittently hidden before we actually count it as 'hidden'.
	float                               m_AttackOverWallHiddenRampDownDelay;

	// The minimum amount of time we should perform an 'attack over wall'
	// (>= 0.0f) (in seconds).
	float                               m_AttackOverWallMinDuration;

	// How long it takes before the Mastermind can cast another buff (>= 0.0f)
	// (in seconds).
	float                               m_BuffRechargeDelay;

	// The maximum distance at which a target can be located to receive a buff
	// (>= 0.0f) (in meters). Note: if the target moves beyond this range while
	// the buff is being cast then we will allow that.
	float                               m_BuffDistance;

	// How long to delay before we start buffing after loosing all husks 
	// (>= 0.0f) (in seconds).
	float                               m_BuffDelayAfterLoosingAllHusks;

	// True if the husk trails should only be enabled during the flux formation;
	// otherwise false.
	bool                                m_HuskTrailsOnlyDuringFluxFormation;

	// Effect name: Directed EMP charge up.
	string                              m_EffectNameEMPChargeUp;

	// Lightning effect: Directed EMP warning area.
	MastermindModuleInstanceConfigLightningEffect m_LightningEffectEMPWarningArea;

	// Effect name: Directed EMP wave.
	string                              m_EffectNameEMPWave;

	// Effect name: The effect that plays on the Mastermind while charging up the buff.
	string                              m_EffectNameChargingUpBuff;

	// Effect name: The effect that are played on the Mastermind's hands while 
	// charging up the buff.
	string                              m_EffectNameChargingUpBuffHands;

	// The lightning effects that are played between the Mastermind's 
	// hands and the buffed entities.
	MastermindModuleInstanceConfigLightningEffect m_LightningEffectCastingBetweenHandsAndBuffedEntities;

	// Effect name: The effect that is played on the Mastermind's hands while 
	// actually buffing entities.
	string                              m_EffectNameCastingHands;

	// Effect name: The effect that is played to cover the swap from real corpse to
	// fake corpse that will be used during the resurrection sequence.
	string                              m_EffectNameCoverCorpseToHideSwap;

	// Effect name: The effect that is played during resurrection when lifting up a corpse.
	string                              m_EffectNameLiftingCorpse;

	// Effect name: The effect that is played to show the corpse dismemberment.
	string                              m_EffectNameDismemberCorpse;

	// Effect name: The effect that is played when the corpse is gibbed and the husks are extracted.
	string                              m_EffectNameGibCorpseAndExtractHusks;

	// Effect name: The effect that is played after the 'birth' of a Husk.
	string                              m_EffectNameHuskBirth;

	// The lightning effect that is played between the Mastermind's hands and 
	// Husks that are in combat somehow.
	MastermindModuleInstanceConfigLightningEffect m_LightningEffectBetweenHandsAndHusksInCombat;

	// The lightning effect that is played between Husks while charging up the 
	// heavy-blast.
	MastermindModuleInstanceConfigLightningEffect m_LightningEffectHeavyBlastBetweenHusks;

	// Effect-name: The effect that is played when a Husk is charging up to shoot the heavy blast.
	string                              m_EffectNameHeavyBlastHuskChargeUp;

	// Effect-name: The effect that is played when Husk cannot charge up the center husk during the
	// heavy-blast formation.
	string                              m_EffectNameHeavyBlastCannotChargeHusk;

	// Effect-name: The effect that is played at the moment the husks starts the 
	// heavy-blast firing animation
	string                              m_EffectNameHeavyBlastShot;

	// The lightning effect that is linking the Mastermind's hands and a husk during the
	// resurrection sequence.
	MastermindModuleInstanceConfigLightningEffect m_LightningEffectResurrectionLink;

	// The effect name that is played on the Mastermind's hands while doing a resurrection.
	string                              m_EffectNameResurrectionHand;

	// The effect name that is played on the Mastermind's hands while doing a Husk
	// combat attack.
	string                              m_EffectNameHuskCombatHand;

	// Buffable candidates entities need to be this far in front of the Mastermind to count as 
	// 'in front' (in meters).
	float                               m_BuffableCandidatesInFrontOffset;

	// Buffed entities need to be this far in front of the Mastermind to count as 
	// 'in front' (in meters).
	float                               m_BuffedEntitiesInFrontOffset;

	// Percentage of candidates that should be in front of the Mastermind before 
	// he starts buffing them (in the range of [0.0 .. 1.0], with 0.0 = 0%, 100 = 100%).
	float                               m_StartBuffingCandidatesInFrontThreshold;

	// Percentage of buffed targets that should be in front of the Mastermind before 
	// he starts following them (in the range of [0.0 .. 1.0], with 0.0 = 0%, 100 = 100%).
	float                               m_FollowBuffedTargetsInFrontThreshold;

	// The minimum distance to place the reinforcements spot in front of the 
	// Mastermind (>= 0.0) (in meters).
	float                               m_ReinforcementPosMinOffset;

	// The maximum distance to place the reinforcements spot in front of the 
	// Mastermind (>= 0.0) (in meters).
	float                               m_ReinforcementPosMaxOffset;

	// The name of the joint on a buffed entity to which we should link the buffing effect.
	string                              m_BuffEffectLinkDestinationJointName;

	// Husks are not allowed to nearer to the Mastermind than this radius (>= 0.0f)
	// (in meters).
	float                               m_HuskClipPreventionRadius;

	// Husks are not allowed to be lower than this height relative to the 
	// Mastermind's pivot (in meters).
	float                               m_HuskClipPreventionMinHeight;

	// How long it takes for Husk to reach their assigned formation positions
	// when switching back to the normal formation (>= 0.0) (in seconds).
	float                               m_HuskReassignmentDurationNormalFormation;

	// How long it takes for Husk to reach their assigned formation positions
	// when switching to the heavy-blast formation (>= 0.0) (in seconds).
	float                               m_HuskReassignmentDurationHeavyBlastFormation;

	// How long it takes for Husk to reach their assigned formation positions
	// when switching to the guard (anti-stealth) formation (>= 0.0) (in seconds).
	float                               m_HuskReassignmentDurationGuardFormation;

	// How long it takes for Husk to reach their assigned formation positions
	// when switching to the attack-over-wall formation (>= 0.0) (in seconds).
	float                               m_HuskReassignmentDurationAttackOverWallFormation;

	// How long to delay before Husk start moving to their assigned formation positions
	// when switching to the weak-spot guard formation (>= 0.0) (in seconds).
	float                               m_HuskReassignmentDelayWeakSpotGuardFormation;	

	// How long it takes for Husk to reach their assigned formation positioned
	// when switching to the weak-spot guard formation (>= 0.0) (in seconds).
	float                               m_HuskReassignmentDurationWeakSpotGuardFormation;

	// The directed EMP hit type name.
	string                              m_DirectedEMPHitType;

	// The amount of physical damage the directed EMP does on impact (>= 0.0f).
	float                               m_DirectedEMPPhysicalDamage;

	// The Husk weak-spot guard formation will redistribute itself when the Mastermind 
	// has taken this amount of damage or more (>= 0.0f).
	float                               m_HuskGuardWeakSpotRedistributionDamageTreshold;

	// How long to delay before the husk weak-spot guard formation will redistribute
	// themselves again after loosing a husk (>= 0.0f) (in seconds).
	float                               m_HuskGuardWeakSpotRedistributionDelay;


	// ===[ Normal Formation - Rapid Fire ]===

	// How many Husks to 'activate' per batch (>= 0).
	int                                 m_FormationNormalRapidFireHuskBatchSize;

	// How long to delay before the first batch of Husks start their firing 
	// cycle (>= 0.0) (in seconds). -1.0 if there should only be one batch.
	float                               m_FormationNormalRapidFireInitialFireDelay;

	// How long to delay before the next batch of Husks are allowed to start their 
	// firing cycle (>= 0.0) (in seconds).
	float                               m_FormationNormalRapidFireNextBatchDelay;

	// How long each individual Husk is allowed to fire per cycle (>= 0.0) (in seconds) 
	// (-1.0f if indefinitely).
	float                               m_FormationNormalRapidFireHuskCycleFiringDuration;

	// How long each individual Husk will wait before starting the next firing 
	// cycle (>= 0.0) (in seconds) (-1.0f if there will be only one cycle and the 
	// weapon is not allowed to fire afterwards).
	float                               m_FormationNormalRapidFireHuskCycleFiringDelay;
		
	// The maximum number of husk to energize and activate per attack (> 1).
	int                                 m_FormationNormalRapidFireMaxActivatedHusks;

	// How long to delay with energizing the Husks successively (>= 0.0) (in seconds).
	float                               m_FormationNormalRapidFireEnergizeDelayPerHusk;


	// ===[ Normal formation - Heavy Blast] ===

	// DEPRECATED?

	// How many Husks to 'activate' per batch (>= 0).
	int                                 m_FormationNormalHeavyBlastHuskBatchSize;

	// How long to delay before the first batch of Husks start their firing 
	// cycle (>= 0.0) (in seconds).
	float                               m_FormationNormalHeavyBlastInitialFireDelay;

	// How long to delay before the next batch of Husks are allowed to start their 
	// firing cycle (>= 0.0) (in seconds). -1.0 if there should only be one batch.
	float                               m_FormationNormalHeavyBlastNextBatchDelay;

	// How long each individual Husk is allowed to fire per cycle (>= 0.0) (in seconds) 
	// (-1.0f if indefinitely).
	float                               m_FormationNormalHeavyBlastHuskCycleFiringDuration;

	// How long each individual Husk will wait before starting the next firing 
	// cycle (>= 0.0) (in seconds) (-1.0f if there will be only one cycle and the 
	// weapon is not allowed to fire afterwards).
	float                               m_FormationNormalHeavyBlastHuskCycleFiringDelay;

	// How long to delay before reassigning husks when the center one is 
	// destroyed (>= 0.0) (in seconds).
	float                               m_FormationNormalHeavyBlastReassignDelayUponCenterDestroyed;

	// The damage scale on the Husks a the centers of the formation (0.0 = full 
	// damage reduction, 1.0 = no damage reduction).
	float                               m_FormationNormalHeavyBlastCenterHuskDamageReductionScale;


	// ===[ Attack over wall formation: ]===

	// How many Husks to 'activate' per batch (>= 0).
	int                                 m_FormationAttackOverWallHuskBatchSize;

	// How long to delay before the first batch of Husks start their firing 
	// cycle (>= 0.0) (in seconds). -1.0 if there should only be one batch.
	float                               m_FormationAttackOverWallInitialFireDelay;

	// How long to delay before the next batch of Husks are allowed to start their 
	// firing cycle (>= 0.0) (in seconds).
	float                               m_FormationAttackOverWallNextBatchDelay;

	// How long each individual Husk is allowed to fire per cycle (>= 0.0) (in seconds) 
	// (-1.0f if indefinitely).
	float                               m_FormationAttackOverWallHuskCycleFiringDuration;

	// How long each individual Husk will wait before starting the next firing 
	// cycle (>= 0.0) (in seconds) (-1.0f if there will be only one cycle and the 
	// weapon is not allowed to fire afterwards).
	float                               m_FormationAttackOverWallHuskCycleFiringDelay;


public:
	MastermindModuleInstanceConfig();
};


// The various ways of performing a resurrection.
enum ResurrectionMode
{
	ResurrectionMode_Invalid = 0,	// Only used for error handing and debugging.
	ResurrectionMode_Normal,		// Perform the normal and full resurrection sequence.
	ResurrectionMode_Instant,       // Just spawn husks instantly without using any corpses.
	ResurrectionMode_Last           // Only used for serialization.
};


// The IDs of the various combat phases that the Mastermind can take on.
enum CombatPhaseID
{
	cpidUndefined = 0,			// Only used for debugging and error handling.
	cpidHuskSwarm,				// Using Husks to fight the player until Husks are destroyed.
	cpidBuffingReinforcements,	// Buffing reinforcements until they run out.
	cpidResurrecting,			// Performing a resurrection in order to obtain new Husks.
	cpidMindGame,               // Mind-game with button mashing sequence whereby the Mastermind 
	                            // tries to pull the player towards him.
	cpidLast					// Only used for serialization.
};


// The various Husk formation modes.
enum FormationMode
{
	fmUndefined = 0,		// Only used for debugging and error handling.
	fmFlux,                 // The Mastermind is deciding on which formation to use.
	fmNormal,
	fmGuard,
	fmShield,
	fmRaised,				// Raising the formation in the air to try and shoot over walls.
	fmKamikaze,				// Sending one or more Husks into a kamikaze attack.
	fmResurrection,			// A temporary formation state that is used during the resurrection sequence.
	fmLast					// Only used for serialization.
};


// The various formation variations.
enum FormationVariation
{
	fvUndefined = 0,		// Only used for debugging and error handling.
	fvDefault,				// Should normally only be used for formations that have no variations.
	fvNormalRapidFire,
	fvNormalHeavyBlast,
	fvLast					// Only used for serialization.
};


// The various Husk animation join indices.
enum HuskAnimationJoint
{
	HuskAnimationJoint_Upper = 0,
	HuskAnimationJoint_Lower,
	HuskAnimationJoint_Left,
	HuskAnimationJoint_Right,

	HuskAnimationJoint_TotalAmount
};


// In this container we will store the joint poses that will be sent
// to a Husk.
class MasterminInstanceAnimationHuskJointPoses
{
public:

	// The joints poses for the Husk, relative to the pivot joint (this is also 
	// the pivot in the formation).
	QuatT                               m_AniJointRelPoses[HuskAnimationJoint_TotalAmount];


public:

	MasterminInstanceAnimationHuskJointPoses();

	void                                SetIdentity();
};


// How husks are used by the Mastermind (a configuration).
class MastermindInstanceHuskUsageConfig
{
public:

	// The amount of Husks that the Mastermind should have after a 
	// resurrection sequence (if there are not enough corpses then we 
	// will just cheat and spawn new ones anyways) (>= 0).
	int                                 m_HuskResurrectionAmount;

	// If the amount of Husk reaches this threshold then the Mastermind
	// will discard of them by sending them into a kamikaze attack (>= 0).
	int                                 m_FullKamikazeHuskAmountThreshold;


public:

	MastermindInstanceHuskUsageConfig();

	void                                Serialize(TSerialize ser);
};


// The various weapon trigger IDs.
enum WeaponTrigger
{
	WeaponTrigger_HeavyBlastLeft = 0,
	WeaponTrigger_HeavyBlastRight
};


// The IDs of various type of attacks that the Mastermind can execute.
enum AttackID
{
	AttackID_HeavyBlastLeft = 0,
	AttackID_HeavyBlastRight,

	AttackID_TotalAmount
};


// The various ways to select a target for resurrection.
enum ResurrectionFilter
{
	ResurrectionFilter_Any = 0,
	ResurrectionFilter_HuskReplenisherOnly
};



}; // namespace Mastermind


#endif // MastermindShared_h