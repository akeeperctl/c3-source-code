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


#pragma once

#if !defined(MastermindInstanceHuskFormation_h)
#define MastermindInstanceHuskFormation_h

#include "../MastermindConfig.h"

#include "MastermindInstanceShared.h"
#include "MastermindInstanceSupport.h"
#include "Effects/MastermindInstanceSimpleEffect.h"
#include "Effects/MastermindInstanceHandToEntityLinkedEffect.h"
#include "../MastermindShared.h"

#include "../../../MastermindHusk/MastermindHuskShared.h"


namespace MastermindHusk
{
	class CMastermindHuskEntity;
}


namespace Mastermind
{

// Forward declarations:
class MastermindModuleInstance;
class ModuleInstanceHuskFormationJointAssignments;


// A number that is part of a Husk joint name.
typedef char HuskJointNameNumber;


// The Mastermind Husk formation controller.
class ModuleInstanceHuskFormation
{
public:

	ModuleInstanceHuskFormation();
	~ModuleInstanceHuskFormation();

	// Life-time:
	void                                Setup(MastermindModuleInstance* ownerInstance);
	void                                Destroy();
	void                                Serialize(TSerialize ser);
	void                                Update(const float frameTime);

	// Formation control:
	void                                ApplyDefaultFormationDistributionAfterResurrection();
	void                                SelectFormationMode(const FormationMode formationMode, const FormationVariation formationVariation);
	const Matrix34&                     GetFormationWorldTransform() const { return m_FormationWorldTransform; }
	const Quat&                         GetFormationWorldRotation() const { return m_FormationWorldRotation; }

	// Energize control:
	void                                StopAllEnergizeEffects();
	void                                EnergizeHands();
	void                                TransferEnergyFromHandsToHusks();
	void                                EnergizeHusks();

	// Special energize control:
	void                                EnergizeBetweenHusksForHeavyBlast();

	// Fire control:
	void                                OpenFire();
	void                                HoldFire();
	void                                TriggerWeapon(const WeaponTrigger weaponTrigger);
	bool                                CanPerformAttack(const Mastermind::AttackID attackID) const;

	// Health:
	void                                OnDamageTaken(const float damage);

	// Event handling:
	void                                HuskWasRemovedFromFormation();

	// Queries:
	FormationMode                       GetFormationMode() const { return m_FormationMode; }
	FormationJointIndex                 GetHeavyBlastFiringFromRightFormationJointIndex() const;
	FormationJointIndex                 GetHeavyBlastFiringFromLeftFormationJointIndex() const;
	FormationJointIndex                 GetDirectedEMPFiringFromFormationJointIndex() const;


private:

	// The various ways we can redistribute Husk entities.
	enum HuskRedistribution
	{
		HuskRedistribution_NormalFormation = 0,     // (Also known as 'rapid fire' formation).
		HuskRedistribution_HeavyBlastFormation,     // (Also known as 'death star' formation).
		HuskRedistribution_HeavyBlastFormation_Right,
		HuskRedistribution_HeavyBlastFormation_Left,
		HuskRedistribution_GuardFormation,          // Anti-stealth with EMP attack.
		HuskRedistribution_RaisedFormation,         // Attack over a wall.
		HuskRedistribution_CoverWeakSpot		
	};


	// The various states in the Husk energizing process.
	enum EnergizeState
	{
		EnergizeState_Disabled = 0,
		EnergizeState_Hands,
		EnergizeState_TransferToHusks,
		EnergizeState_Husks
	};


private:

	// Pointer to the module owner instance (or NULL if not initialized).
	MastermindModuleInstance*           m_OwnerInstance;

	// The current formation mode.
	FormationMode                       m_FormationMode;

	// The current formation variation.
	FormationVariation                  m_FormationVariation;

	// The time index at which the formation mode change was requested.
	CTimeValue                          m_FormationChangeRequestTime;

	// The time index at which the formation was ordered to open fire.
	CTimeValue                          m_OpenFireRequestTime;

	// True if the next Husk to be 'activated' should be on the right side; false if on the left.
	bool                                m_ActivatedHuskOnRightSideFlag;

	// The time index when the next attack cycle of the 'attack over wall' formation
	// should start (>= 0.0f) (in seconds).
	CTimeValue                          m_AttackOverWallNextCyleStartTime;

	// True if the number of Husks in the formation has been changed since the last time
	// we redistributed the formation; otherwise false.
	bool                                m_HuskCountChangedSinceRedistributionFlag;

	// The time index at which the number of husks was first changed (is only
	// valid when m_HuskCountChangedSinceRedistributionFlag has been set).
	CTimeValue                          m_HuskCountChangedSinceRedistributionTimeIndex;

	// The time index at which we performed the last redistribution (0 if we never
	// performed one yet).
	CTimeValue                          m_LastRedistributionTimeIndex;
	
	// The amount of damage the Mastermind has taken since the last redistribution (>= 0.0f).
	float                               m_DamageTakenSinceLastRedistribution;

	// The current formation world-space transformation.
	Matrix34                            m_FormationWorldTransform;

	// The current world-space rotation of the formation (is used for smoothing it).
	Quat                                m_FormationWorldRotation;

	// The current rotation of the formation towards the attention target (in world-space).
	Quat                                m_TowardsTargetWorldRotation;

	// True if the Husks are allowed to fire; otherwise false.
	bool                                m_FiringFlag;

	// Effect between the Mastermind's hands and Husks that are firing or taking part of
	// some attack.
	MastermindInstanceHandToEntityLinkedEffect m_HandToHuskCombatLinkedEffect[g_MaxHusksAmount];

	// Effect between the Husks during the heavy blast attack.
	MastermindInstanceLinkedEffect      m_HeavyBlastHuskLinkedEffect[g_MaxHusksAmount];

	// Effect on the hands while having the Husks perform a combat attack.
	MastermindInstanceSimpleEffect      m_HandCombatEffect[MastermindHandIndex_TotalAmount];

	// Effect when a husk is unable to charge up the center husk during the 
	// heavy blast formation.
	MastermindInstanceSimpleEffect      m_HeavyBlastHuskCannotChargeEffects[g_MaxHusksAmount];
	
	// The charge-up effects on the Husk for the heavy-blast formation on the 
	// left and right.
	MastermindInstanceSimpleEffect      m_HeavyBlastHuskChargeUpEffectLeft;	
	MastermindInstanceSimpleEffect      m_HeavyBlastHuskChargeUpEffectRight;

	// The time index at which the heavy blast right formation can be reassigned (0 if not).
	CTimeValue                          m_HeavyBlastRightReassignmentTimeIndex;

	// The time index at which the heavy blast left formation can be reassigned (0 if not).
	CTimeValue                          m_HeavyBlastLeftReassignmentTimeIndex;

	// The firing effects on the Husk for the heavy-blast formation on the 
	// left and right.
	MastermindInstanceSimpleEffect      m_HeavyBlastHuskShootEffectLeft;	
	MastermindInstanceSimpleEffect      m_HeavyBlastHuskShootEffectRight;

	// True if a heavy-blast was fired at least once since the start of the heavy 
	// blast formation; false if not.
	bool                                m_HeavyBlastHuskShotFiredAtleastOnceFlag;

	// True if a heavy-blast was fired at least once from the center husk of
	// thea heavy blast formation; false if not.
	bool                                m_HeavyBlastHuskShotFiredLeftFlag;
	bool                                m_HeavyBlastHuskShotFiredRightFlag;

	// The current energization state.
	EnergizeState                       m_EnergizeState;

	// The entity IDs of the Husks entities that will be energized (0 if the entry is not used).
	EntityId                            m_EnergizedHuskEntityIDs[g_MaxHusksAmount];

	// The Husks will be energized one by one; this variable is the maximum index 
	// into 'm_EnergizedHuskEntityIDs' of the Husks that have been energized so far
	// (in the range of [-1 .. g_MaxHusksAmount], with -1 if none are energized).
	int                                 m_UpperEnergizedHuskEntityIndex;

	// The time index at which we started to energize the Husks.
	CTimeValue                          m_EnergizationBeganTimeIndex;

	// True if we should show the linking effects between the Husks during the 
	// Heavy-Blast intro sequence; false if not.
	bool                                m_ShowHeavyBlastHuskLinkEffectsFlag;

private:

	// Formation control:
	void                                ProgressFormationMode();
	void                                SelectFluxFormation();
	void                                SelectNormalFormation(const FormationMode prevFormationMode);
	void                                SelectFormationNormalRapidFire(const FormationMode prevFormationMode);
	inline void                         SelectFormationNormalRapidFireHelper(const FormationMode prevFormationMode);
	void                                SelectFormationNormalHeavyBlast();
	inline void                         SelectFormationNormalHeavyBlastHelper();
	void                                SelectGuardFormation();
	void                                SelectShieldFormation();
	void                                SelectRaisedFormation();
	void                                SelectKamikazeFormation();
	void                                SelectResurrectionFormation();
	void                                ProgressNormalFormation();
	void                                ProgressFormationNormalHeavyBlast();
	void                                ProgressFormationNormalHeavyBlastReassignment();
	void                                ProgressRaisedFormation();
	bool                                IsAllowedToRotateTowardsAttentionTarget() const;
	void                                ResetRedistributionTriggers();

	// Fire control:
	void                                NormalFormationOpenFire();
	void                                FormationNormalRapidFireOpenFire();
	inline void                         FormationNormalRapidFireOpenFireHelper();
	void                                FormationNormalHeavyBlastOpenFire();
	inline void                         FormationNormalHeavyBlastOpenFireHelper();
	void                                RaisedFormationOpenFire();
	void                                DisallowFiring();
	inline void                         DisallowFiringHelper();
	void                                SetFiringDelaysForFormationJointIndex(const MastermindHusk::AttackMode attackMode, const FormationJointIndex formationJointIndex, const float initialFiringDelay, const float cycleFiringDuration, const float cycleFiringDelay);
	MastermindHusk::CMastermindHuskEntity* FireHeavyBlastFromFormationJoint(const FormationJointIndex formationJointIndex);

	// Joint management:
	void                                LookUpAllJoints();
	void                                LookUpJoints(FormationJointIndex* formationJointIndices, const HuskJointNameNumber* jointNameNumbers, const int jointsAmount);

	// Distribution control:
	void                                ProgressHuskRedistribution();
	void                                RedistributeHusks(const HuskRedistribution huskRedistribution);
	void                                DistributeHusksEvenlyInNormalFormation();
	void                                DistributeHusksEvenlyInHeavyBlastFormation();
	void                                DistributeHusksInRightHeavyBlastFormation();
	void                                DistributeHusksInLeftHeavyBlastFormation();
	void                                ConfigureCenterHuskRightHeavyBlastFormation();
	void                                ConfigureCenterHuskLeftHeavyBlastFormation();
	void                                DistributeHusksEvenlyInGuardFormation();
	void                                DistributeHusksEvenlyInRaisedFormation();
	void                                DistributeHusksInWeakSpotGuardFormation();

	// Transitions and assignments:	
	void                                AssignClosestHuskToFormationJoint(const FormationJointIndex formationJointIndex, ModuleInstanceHuskFormationJointAssignments* assignments, const ModuleInstanceIgnoredFormationJointIndices* ignoredJoints = NULL) const;
	void                                ApplyHuskReassignments(const ModuleInstanceHuskFormationJointAssignments* assignments, const float transitionDuration);

	// Husk orientation control:
	void                                SetAllHuskOrientationModes(MastermindHusk::OrientationMode orientationMode);
	void                                SetAllHuskOrientationModesHelper(MastermindHusk::OrientationMode desiredOrientationMode);
	void                                SetHuskOrientationMode(const EntityId entityID, const MastermindHusk::OrientationMode desiredOrientationMode);
	void                                SetHuskOrientationMode(const FormationJointIndex, const MastermindHusk::OrientationMode desiredOrientationMode);

	// Weak-spot reveal support:
	bool                                IsAllowedToRespondToWeakSpotReveal() const;
	bool                                ShouldRedistributeDuringWeakSpotReveal() const;

	// Formation rotation adjustment:
	void                                ProgressHuskFormationRotationAdjust(const float frameTime);
	bool                                RetrieveFormationRotationTowardsAttentionTarget(Quat* resultRotation) const;
	static void                         RotateOrientationTo(const float angularVelocity, const float frameTime, const Quat& startOri, const Quat& endOri, Quat* resultOri);	
	static void                         ClampOrientationWithinMaxOffsetAngle(const Quat& currentRotation, const Quat& baseOrientation, const float maxOffsetAngleFromBase, const float maxOffsetAngleFromBaseCosined, Quat* resultRotation);

	// Effects:
	void                                PurgeAllEffects();

	// Combat effects:
	void                                SetEnergizeState(const EnergizeState newState);
	void                                ProgressCombatEffects();
	bool                                IsOffensiveFormation() const;
	void                                PlayCombatEffects();
	void                                PlayCombatEffectsEnergyOnHands(const ModuleInstanceHandsInfo& handsInfo);
	void                                PlayCombatEffectsTransferEnergyFromHandsToHusks(const ModuleInstanceHandsInfo& handsInfo);
	void                                PlayCombatEffectsEnergyOnHusks();
	void                                DistributeCombatLinkedEffEctsAmongMastermindHands(const ModuleInstanceHandsInfo& handsInfo);
	void                                AssignHusksInCombatToClosestHand(const ModuleInstanceHandsInfo& handsInfo, int* linkedEntitiesCount);
	bool                                IsHuskEntityInCombatNowOrSoon(const EntityId entityID) const;
	bool                                IsHuskEntityInCombatNowOrSoon(IEntity* entity) const;
	int                                 FindStealableBuffLinkEffectForMastermindHand(const ModuleInstanceHandsInfo& handsInfo, const MastermindHandIndex stealingHandIndex) const;
	int                                 IndexOfHuskCombatLinkedEffectForEntityID(const EntityId entityID) const;
	int                                 IndexOfUnusedHuskCombatLinkedEffect() const;
	int                                 CountHuskCombatLinkedEffectsForMastermindHand(const MastermindHandIndex handIndex) const;
	void                                LinkHandWithEntityOnOtherSameSideHand(const MastermindHandIndex targetHandIndex, const MastermindHandIndex preferredHandIndex);
	int                                 IndexOfAnyHuskCombatLinkedEffect();
	int                                 IndexOfHuskCombatLinkedEffectForHand(const MastermindHandIndex handIndex) const;
	inline bool                         RetrieveHuskCombatLinkTargetPos(const IEntity* entity, Vec3* targetWorldPos) const;
	void                                StopAllCombatEffects();
	void                                StopCombatEffectsEnergyOnHands();
	void                                StopCombatEffectsTransferEnergyFromHandsToHusks();
	void                                StopCombatEffectsEnergyOnHusks();

	// Energizing effects:
	void                                ResetHuskEnergizeSelection();
	void                                DecideWhichHusksToEnergizeForRapidFire();
	void                                DecideWhichHusksToEnergizeForHeavyBlast();
	void                                DecideWhichHusksToEnergize(const int maxEnergizedHusksAmount);
	bool                                IsHuskEnergized(const EntityId entityID) const;
	void                                ProgressEnergizationSequence();

	// Heavy-blast effects:
	void                                ProgressHeavyBlastHuskLinkingEffectPerGroup(const Mastermind::AttackID attackID, const FormationJointIndex* formationJointIndicies, const int formationJointIndiciesAmount, const FormationJointIndex pivotFormationJointIndex, int* nextEffectEntryIndex, EntityId* pivotEntityID);
	void                                StopUnusedHeavyBlastLinkingEffects(int nextEffectEntryIndex);
	void                                StopAllHeavyBlastLinkingEffects();
	void                                ProgressHeavyBlastCannotChargeHuskEffectPerGroup(const FormationJointIndex* formationJointIndices, const int formationJointIndicesAmount, int* nextEffectEntryIndex);
	void                                StopUnusedHeavyBlastCannotChargeHuskEffects(int nextEffectEntryIndex);
	void                                StopAllHeavyBlastCannotChargeHuskEffects();
	void                                ProgressHeavyBlastChargeUpEffect(const IEntity* entity, MastermindInstanceSimpleEffect* simpleEffect);
	void                                ProgressHeavyBlastShootEffect(const IEntity* entity, const bool shotFiredFlag, MastermindInstanceSimpleEffect* simpleEffect);
	MastermindHusk::CMastermindHuskEntity* GetFirstLivingHuskLinkedToFormationJointIndex(const FormationJointIndex formationJointIndex) const;
};


}; // namespace Mastermind


#endif // !defined(MastermindInstanceHuskFormation_h)