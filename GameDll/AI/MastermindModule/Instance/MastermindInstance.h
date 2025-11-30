// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance.
// ====
// ==== This is a single instance of a Mastermind module 
// ==== (see MastermindModule.h/.cpp for more info).
// ====
//


#pragma once

#ifndef MastermindInstance_h
#define MastermindInstance_h

#include "primitives.h"
#include "ICryMannequin.h"

#include "../../GameAIHelpers.h"
#include <IAISystem.h>
#include "ProgressBar.h"

#include "../MastermindShared.h"

#include "../Module/MastermindModuleShared.h"

#include "MastermindInstanceSupport.h"
#include "MastermindInstancePerceptionPredictor.h"
#include "MastermindInstanceThreatAssessment.h"
#include "MastermindInstanceHuskInfo.h"
#include "MastermindInstanceFormationJointInfo.h"
#include "MastermindInstanceDirectedEMP.h"
#include "MastermindInstanceBuffing.h"
#include "MastermindInstanceResurrection.h"
#include "MastermindInstanceWeakSpot.h"
#include "MastermindInstanceReinforcementGuarding.h"
#include "MastermindInstanceHuskFormation.h"
#include "MastermindInstanceJoints.h"
#include "MastermindInstanceMindGame.h"


#include "../../../MastermindHusk/MastermindHuskShared.h"


// Used for transitioning into the new Husk implementation.
#define MASTERMIND_USE_NEW_HUSKS


// Forward declarations:
class Agent;
class CActor;
class CDeflectorShield;
struct ISkeletonPose;
class CFlowNode_ButtonMashingSequence;
namespace MastermindHusk
{
	class CMastermindHuskEntity;
}


namespace Mastermind
{

using namespace primitives;

// Forward declarations:
class MastermindModuleInstanceConfig;
class ModuleInstanceFormationInfo;
class ModuleInstanceReinforcementGuarding;
class ModuleInstanceHuskFormation;
class ModuleInstanceJoints;
class ModuleInstanceMindGame;


// Interfacing between actors and the Resurrection module they are registered to.
class MastermindModuleInstance : public CGameAIInstanceBase
{
public:
	typedef CGameAIInstanceBase BaseClass;

public:
	MastermindModuleInstance();
	virtual ~MastermindModuleInstance();

	// Life-cycle:
	void								SetupMastermind(const MastermindModuleInstanceConfig& config);
	virtual void                        Update(float frameTime);
	virtual void						Destroy();
	virtual void                        Serialize(TSerialize ser);

	// Combat control:
	void								SetCombatPhase(const CombatPhaseID newPhaseID);

	// Slave management:
	void								RegisterSlaveHusk(IEntity* slaveEntity);
	void								UnregisterSlaveHusk(EntityId slaveEntityID);
	bool								IsHuskRegisteredAsSlave(const EntityId entityID);
	void								KillAllSlaveHusks();
	bool								IsResurrecting() const;
	void								NotifySlaveHuskTargetSeen(EntityId slaveEntityID, EntityId seenEntityID);
	void								SendHusksIntoKamikaze(const int husksAmount);
	int                                 GetHusksAmount() const { return (int)m_HuskEntities.size(); }
	int                                 GetHusksInFormationAmount() const;

	// Husk energizing:
	void                                StopAllEnergizeEffects();
	void                                EnergizeHands();
	void                                TransferEnergyFromHandsIntoHusks();
	void                                EnergizeHusks();
	void                                EnergizeBetweenHuskHeavyBlast();

	// Formation management:
	void								SelectFormationMode(FormationMode formationMode, FormationVariation formationVariation);
	void                                AllowAttackOverWall();
	void                                DisallowAttackOverWall();
	void                                FormationModeLocked();
	void                                FormationModeUnlocked();
	void                                HuskFormationOpenFire();
	void                                HuskFormationHoldFire();

	// Shield control:
	void								EnableShield();
	void								DisableShield();

	// Body alignment control:
	void                                IncBodyRotationLock();
	void                                DecBodyRotationLock();
	void								IncBodyAlignedToTargetLock();
	void								DecBodyAlignedToTargetLock();

	// Husk usage:
	void                                SetHuskUsageConfig(const MastermindInstanceHuskUsageConfig& huskUsageConfig);

	// Resurrection:
	void								StartResurrection(const ResurrectionMode resurrectionMode);
	void								FinalizeResurrection();
	void								AbortResurrection();	
	IEntity*                            GetPreferredResurrectTargetEntity(const ResurrectionFilter resurrectionFilter);
	EntityId                            GetResurrectionTargetEntityID() const;
	void                                SetResurrectionTargetEntityID(const EntityId entityID);
	void                                ResetResurrectionTargetEntityID();
	bool                                IsEntityWithinResurrectSpellRange(const EntityId entityID) const;

	// Husk replenisher management:
	void                                NotifyHuskReplenisherUnregistered(const EntityId replenisherEntityID);

	// Combat phases:
	void                                NotifyReinforcementsDepleted();
	void                                StopRequestingReinforcements();

	// Threat assessment:
	void                                EnableVisualThreatAssessment();
	void                                DisableVisualThreatAssessment();

	// Targeting:
	IAIObject*                          GetAttentionTarget() const;
	IEntity*                            GetLiveTargetEntity() const;	
	Vec3                                GetLastKnownAttentionTargetPos() const { return m_LastKnownAttentionTargetPos; }

	// Perception:
	void                                AppendPerceptionSkipList(PhysSkipList* skipList);

	// Buffing control:
	void                                StartChargingUpBuff();
	void                                ApplyChargedUpBuff();
	void                                StopBuffing();
	EntityId                            GetRandomBuffingCandidateEntity();

	// Weak-spot revealing:
	void                                WeakSpotRevealed();
	void                                WeakSpotHidden();
	bool                                IsWeakSpotRevealed() const { return m_WeakSpotController.IsRevealed(); }
	float                               GetWeakSpotRevealStartTime() const { return m_WeakSpotController.GetWeakSpotRevealStartTime(); }

	// Weapon control:
	void                                TriggerWeapon(const WeaponTrigger weaponTrigger);
	bool                                CanPerformAttack(const Mastermind::AttackID attackID) const;	
	void                                StartFormationAttackAnimation(const Mastermind::AttackID attackID);
	void                                StopFormationAttackAnimation(const Mastermind::AttackID attackID);

	// Directed EMP attack:
	void                                StartChargingDirectedEMP();
	void                                CancelChargingDirectedEMP();
	void                                FireChargedDirectedEMP();
	void                                SetDirectedEMPGuessOffset(const float guessOffset);

	// Reinforcements:
	bool                                IsValidReinforcementEntityGuardPosition(const EntityId entityID) const;
	bool                                RetrieveGuardPositionForEntity(const EntityId guardingEntityID, Vec3* guardingWorldPos) const;

	// Health:
	void                                OnDamageTaken(const float damage);

	// Mind-game:
	void                                StartMindGame();
	void                                StopMindGameHandLinkEffect();
	void                                EndMindGame();
	void                                EnablePlayerHandsDischargeBeamEffect(const bool enableFlag);
	void                                EnablePlayerHandsSappingEnergyEffect(const bool enableFlag);
	void                                EnablePlayerTractorBeamEffect(const bool enableFlag);

	// Various:
    float                               GetUniformEntityScale() const;
	int                                 GetMaxHusksAmount() const;
	float                               GetHuskAmountScale() const;


protected:

	friend class ModuleInstanceBuffing;
	friend class ModuleInstanceResurrection;
	friend class ModuleInstanceDirectedEMP;
	friend class ModuleInstanceWeakSpot;
	friend class ModuleInstanceReinforcementGuarding;
	friend class ModuleInstanceHuskFormation;
	friend class ModuleInstanceJoints;
	friend class ModuleInstanceMindGame;
	friend class ::CFlowNode_ButtonMashingSequence;
	friend class MastermindHusk::CMastermindHuskEntity;


	// Access:
	const MastermindModuleInstanceConfig& GetConfig() const { return m_Config; }
	const MastermindInstanceHuskUsageConfig& GetHuskUsageConfig() const { return m_HuskUsageConfig; }
	const ModuleInstanceHuskInfos&      GetHuskInfos() const { return m_HuskEntities; }	
	const ModuleInstanceBuffing&        GetBuffingController() const { return m_BuffingController; }	

	IDefaultSkeleton* GetCharacterModelSkeleton() const;
	ISkeletonPose*    GetSkeletonPose() const;

	IDefaultSkeleton* GetCharacterModelSkeleton(IEntity* entity) const;
	ISkeletonPose*    GetSkeletonPose(IEntity* entity) const;

	FormationMode			GetFormationMode() const { return m_HuskFormationController.GetFormationMode(); }

	// Services:
	MastermindHusk::CMastermindHuskEntity* GetHuskEntityExtension(const EntityId entityID) const;
	MastermindHusk::CMastermindHuskEntity* GetHuskEntityExtension(const IEntity* entity) const;
	IEntity*                            GetPlayerEntity() const;

	// Various:
	void                                IncLockCounter() { m_LockCounter++; }
	void                                DecLockCounter() { m_LockCounter--; }
	int                                 GetLockCounter() const { return m_LockCounter; }


	// friend class ModuleInstanceDirectedEMP;

	// Directed EMP weapon:
	void                                EnemySensedByDirectedEMP(const IEntity* entity);


	// friend class ModuleInstanceResurrection;

	// Various:
	bool								HasInstanceRecievedUpdate() const;
	void                                SendSignalForced(const char* signalName, IAISignalExtraData* signalExtraData = NULL);

	// Slaved husk management:
	void                                ResurrectionSequenceCompleted();
	EntityId                            SpawnHusk(IEntity* sourceEntity, const Vec3& startPos, const Quat& startRotation);
	void                                FixateHuskEntityAtSpawnPositionsIfNotInFormation();
	void                                SetHuskMovementSmoothingFactor(const float smoothingFactor, ModuleInstanceHuskInfo::StateID formationStateFilter = ModuleInstanceHuskInfo::sidUndefined);	
	void                                ApplyDefaultFormationDistributionAfterResurrection();
	void                                AllHusksAreBeingPulledIntoFormation();

	// Joint management:
	void                                RetrieveMastermindHandsInfo(ModuleInstanceHandsInfo* handInfo) const { m_JointController.RetrieveMastermindHandsInfo(handInfo); }
	static bool                         IsLowerHandIndex(const MastermindHandIndex handIndex);


	// friend class: ModuleInstanceWeakSpot;	
	// friend class: ModuleInstanceHuskFormation;

	// Joint management:
	JointID                             GetJointIDByName(const char* jointName) const { return m_JointController.GetJointIDByName(jointName); }
	bool                                RetrieveJointWorlPos(JointID jointID, Vec3* worldPos) const { return m_JointController.RetrieveJointWorlPos(jointID, worldPos); }
	FormationJointIndex                 GetFormationJointIndexByJointID(const JointID jointID) const { return m_JointController.GetFormationJointIndexByJointID(jointID); }
	FormationJointIndex                 GetFormationJointIndexOfHusk(const EntityId entityID) const;


	// friend class: ModuleInstanceHuskFormation;

	// Joint management:
	void                                RetrieveHuskEntitiesLinkedWithFormationJointIndex(const FormationJointIndex formationJointIndex, ModuleInstanceHuskEntityIDs* huskEntityIDs) const { m_JointController.RetrieveHuskEntitiesLinkedWithFormationJointIndex(formationJointIndex, huskEntityIDs); }
	const Vec3*                         GetFormationJointLocalPos(const FormationJointIndex formationJointIndex) const { return m_JointController.GetFormationJointLocalPos(formationJointIndex); }
	bool                                RetrieveFormationJointWorldPos(const FormationJointIndex formationJointIndex, Vec3* resultWorldPos) const { return m_JointController.RetrieveFormationJointWorldPos(formationJointIndex, resultWorldPos); }
	bool                                RetrieveVisualFormationPivotOfHuskEntity(const IEntity* entity, Vec3* worldPos) const;

	// Husk management:
	EntityId                            PickRandomHuskWithAttackModes(const MastermindHusk::AttackMode currentAttackMode, const MastermindHusk::AttackMode desiredAttackMode);
	bool                                AssignHuskToFormationJoint(const ModuleInstanceHuskFormationJointAssignmentEntry& assignment) { return m_JointController.AssignHuskToFormationJoint(assignment); }
	void                                PerformHuskReassignment(const float duration) { m_JointController.PerformHuskReassignment(duration); }
	void                                SetNonDetachedHuskDamageReductionFactors(const float damageReductionFactor) const;

	
	// friend class: ModuleInstanceJoints;

	// Joint management:
	const Vec3&                         GetInverseHuskRootJointTranslation() const { return m_JointController.GetInverseHuskRootJointTranslation(); }

	// Husk formation:
	const Matrix34&                     GetFormationWorldTransform() const { return m_HuskFormationController.GetFormationWorldTransform(); }
	const Quat&                         GetFormationWorldRotation() const { return m_HuskFormationController.GetFormationWorldRotation(); }


	// friend class: CFlowNode_ButtonMashingSequence;

	// Button-mashing (part of the mind-game):
	void                                ButtonMashingPrepare();
	void                                ButtonMashingBegin();
	void                                ButtonMashingProgress(const float progress);
	void                                ButtonMashingEnd(const bool playerWonFlag);

	// friend class: CMastermindHuskEntity

	// Husk entity communication:
	void                                HuskEntityStartedKamikazeMovement(MastermindHusk::CMastermindHuskEntity* huskEntity);


private:	
	
	// The various reinforcements request state IDs.
	enum ReinforcementRequestID
	{
		rridUndefined = 0,
		rridEnabled,
		rridDisabled,
		rridLast					// Only used for serialization.
	};


private:
	// The instance configuration.
	MastermindModuleInstanceConfig		m_Config;	

	// All the entity IDs of husks that are slaved to the mastermind.	
	ModuleInstanceHuskInfos				m_HuskEntities;

	// We are not allowed to modify the module while this lock counter is > 0.
	// (Is used to make sure that iterators remain valid!)
	int									m_LockCounter;

	// The formation angular velocity (in radians / second) (the sign defines
	// the rotation direction).
	float								m_FormationAngularVelocity;

	// The formation radius (>= 0.0f) (in meters).
	float								m_HuskFormationRadius;
	
	// The formation pivot offset (in world-space) (in meters).
	Vec3								m_HuskFormationPivotOffset;

	// The current husk formation rotation angle (in the range of [0.0f .. gf_PI2])
	// (in radians).
	float								m_HuskFormationRotationAngle;

	// True if the shield is enabled; otherwise false.
	bool								m_ShieldedFlag;

	// The entity ID of the shield (or 0 if none exists).
	EntityId							m_ShieldEntityID;

	// The 'enemy seen by Husk' notification time (>= 0.0f).
	// If -1.0f then no notification is currently pending.
	// This will be used to impede a small delay so that the player has
	// time to attack the Mastermind in the back before it will
	// actually turn to face him again.
	float								m_EnemySeenNotiftyTime;

	// The entity ID of the slave Husk that saw the enemy (0 if none).
	EntityId							m_EnemySpotterEntityID;

	// The entity ID of the spotted enemy (0 if none).
	EntityId							m_SpottedEntityID;

	// The position at which the enemy was spotted by a slave Husk
	// (in world-space).
	Vec3								m_SpottedEnemyPos;

	// The time index at which we are allowed to respond to new 
	// 'enemy spotted' events (-1.0f if there is no suppression
	// should be applied).
	float								m_EnemySeenSuppressTime;

	// True if we need to refill on husks; otherwise false.	
	bool                                m_NeedHuskRefillFlag;

	// True if we would like to have a full husk refill; otherwise false.
	bool                                m_PreferFullHuskRefillFlag;

	// The time index at we spawned (or -1.0f if we haven't received an update
	// yet).
	float                               m_SpawnedTimeIndex;

	// The time index at which the shield will be available again (>= 0.0f)
	// (in seconds). If there is no recharge pending then -1.0f.
	float								m_ShieldRechargedTimeIndex;

	// True if the shield was available during the previous updated; otherwise false.
	bool								m_PrevShieldAvailableFlag;

	// The rotation angle of the entire formation (in radians).
	float								m_FormationOriAngle;

	// The angular velocity of the entire formation (in radians / second).
	float								m_FormationOriAngularVelocity;

	// If this counter is >0 then we will forcefully prevent the Mastermind's
	// body from rotating (takes precedence over m_AlignBodyToTargetLockCount).
	// It is mainly used during certain animations whereby we don't want
	// to automatically rotate towards the player.
	int                                 m_PreventBodyRotationLockCount;

	// The forward direction normal of the entity body when the rotation
	// is locked (in world-space).
	Vec3                                m_BodyRotationLockForwardNormal;

	// If this counter is >0 then we will forcefully keep the Mastermind's 
	// body aligned to its attack target (this way it can walk backwards while
	// shooting).
	int                                 m_AlignBodyToTargetLockCount;

#if !defined(MASTERMIND_USE_NEW_HUSKS)
	// The item name of the Husk's primary weapon (empty if unknown).
	string								m_HuskPrimaryWeaponItemName;

	// The fire mode name of the Husk's primary weapon (empty if unknown).
	string                              m_HuskPrimaryWeaponFireModeName;
#endif

	// The current combat phase ID (cpidUndefined if no combat is running).
	CombatPhaseID                       m_CombatPhaseID;

	// The current reinforcement request state ID (rridUndefined if no
	// signal to the Flow Graph has been sent yet).
	ReinforcementRequestID              m_ReinforcementRequestID;

	// True if we requested that remaining Husks should be send
	// into a kamikaze; otherwise false.
	bool                                m_HuskKamikazeRequestedFlag;

	// The time index after which we are allowed to send Husks into 
	// kamikaze (>= 0.0f) (in seconds). If -1.0f then there is no 
	// time restriction.
	float                               m_KamikazeAllowedTimeIndex;

	// True if we can actually see the attention target and visually
	// assess its threat; otherwise false.
	bool                                m_VisualThreatAssessmentFlag;

	// The most recent threat assessment on the attention target.
	ModuleInstanceThreatAssessment      m_ThreatAssessment;

	// The time index at which m_ThreatAssessment was
	// update (in seconds) (>= 0.0f) (-1.0f if no assessment was
	// made yet).
	float                               m_ThreatAssessedTime;

	// The time index at which we are allowed to respond to new threat
	// assessments again (>= 0.0f) (-1.0f if we are allowed to
	// respond immediately). This is used to introduce a delay before
	// the Mastermind actually responds to changes in the threat
	// assessments, which in turn will suppress oscillations if the
	// player is doing something crazy/rapidly.
	float                               m_ThreatAssessmentResponseTimeDelay;

	// The preferred formation mode (fmUndefined if not defined yet).
	// This is used as a buffer between the threat assessment system and
	// the behavior system to which we send signals to give 'hints' which
	// formation would be most desired.	
	FormationMode                       m_PreferredFormationMode;

	// If true then we are not allowed to change the current formation mode;
	// otherwise false.
	bool                                m_FormationModeLockedFlag;

	// True if attacks over walls are allowed; otherwise false.
	bool                                m_AttackOverWallAllowedFlag;

	// A perception predictor that is used to determine if we could 
	// lift the husk formation upwards in an attempt to attack over a
	// wall behind which the attention target is hiding.
	ModuleInstancePerceptionPredictor   m_AttackOverWallPerceptionPredictor;

	// True if the 'attack over wall' signal has been raised; otherwise false.
	bool                                m_AttackOverWallSignaledFlag;

	// True if we are forced to perform an 'attack over wall'; otherwise
	// false (this mechanism is used to suppress oscillations).
	bool                                m_AttackOverWallEnforcedFlag;

	// We are not allowed to deactivate a raised formation before this time 
	// index (>= 0.0f) (in seconds). If -1.0f then there is no restriction.
	float                               m_RaisedFormationDeactivationAllowedTimeIndex;

#if defined(MASTERMIND_USE_NEW_HUSKS)

	// The currently selected husk orientation mode (MastermindHusk::OrientationMode_Invalid
	// if not initialized). Note: individual husks might choose to ignore this.
	MastermindHusk::OrientationMode     m_HuskOrientationMode;

#else

	// The current Husk primary weapon item name ("" if none should be selected).
	string                              m_HuskPrimaryWeaponItem;

	// The current Husk primary weapon firemode name ("" if none should be selected).
	string                              m_HuskPrimaryWeaponFireMode;

#endif

	// True if the Husk trail effect should be enabled; otherwise false.
	bool                                m_HuskTrailsEffectFlag;

	// Weapon: a directed EMP that can penetrate walls.
	ModuleInstanceDirectedEMP           m_DirectedEMP;
		
	// The guess offset where to fire the EMP at (< 0.0f = left, 0.0f = dead 
	// center, > 0.0f = right).
	float                               m_DirectedEMPGuessOffset;

	// At what time index to start the directed EMP (-1.0f if it should not 
	// start) (in seconds).
	float                               m_DirectedEMPStartTimeIndex;

	// The target position to aim at for the current directed EMP wave.
	Vec3                                m_DirectedEMPTargetPos;

	// How many directed EMP waves we have fired so far (is used to 
	// restart some of the aim adjustments).
	int                                 m_DirectedEMPShotCounter;

	// True if the last known position of the attention target has changed (enough),
	// otherwise false.
	bool                                m_LastKnownAttentionTargetPosChangedFlag;

	// The last known position of the attention target (even when there is currently
	// no attention target anymore).
	Vec3                                m_LastKnownAttentionTargetPos;	

	// The buffing controller.
	ModuleInstanceBuffing               m_BuffingController;

	// True if we have signaled that buffing is possible; otherwise false.
	bool                                m_BuffingAvailableSignaledFlag;

	// The resurrection controller.
	ModuleInstanceResurrection          m_ResurrectionController;

	// The weak-spot (visualization_ controller.
	ModuleInstanceWeakSpot              m_WeakSpotController;

	// The reinforcement guarding controller.
	ModuleInstanceReinforcementGuarding m_ReinforcementGuardingController;

	// The squared radius in which Husk should stay away from the the
	// Mastermind's pivot (>= 0.0f).
	float                               m_HuskClipPreventionRadiusSq;

	// The husk formation controller.
	ModuleInstanceHuskFormation         m_HuskFormationController;

	// Controller of all the skeleton joints (and formation joints).
	ModuleInstanceJoints                m_JointController;

	// The Mastermind instance husk usage configuration.
	MastermindInstanceHuskUsageConfig   m_HuskUsageConfig;

	// The animation actions for the heavy-blast formations.
	// 0 = AttackID_HeavyBlastLeft,
	// 1 = AttackID_HeavyBlastRight.
	_smart_ptr<IAction>                 m_FormationAttackAnimActions[AttackID_TotalAmount];

	// The mind-game controller (also handles the button-mashing sequence).
	ModuleInstanceMindGame              m_MindGame;

	// TODO: Temporary debug health-bar.
	CProgressBar                        m_HealthBar;


private:
	
	// Resurrectable entity management:		
	void                                RemoveInvalidResurrectEntities();
	inline void                         RemoveInvalidResurrectEntitiesHelper();
	void                                UnregisterResurrectionCandidate(EntityId entityID);


	// Formation management:	
	void                                TrackFormationModeMismatch();
	void                                SyncFormationHuskConfiguration();
	bool                                IsFormationModeChangeAllowed() const;

	// Slaved husk management:	
	void								UpdateAllHuskFormationPositions(float frameTime);
	inline void							UpdateAllHuskFormationPositionsHelper(float frameTime);
	void                                UpdateHuskFormationPose(ModuleInstanceHuskInfo& huskInfo, const float frameTime, const ModuleInstanceFormationInfo& formationInfo, const size_t formationIndex);
	void                                AdjustHuskPivotToPreventClipping(Vec3* huskPivotPos) const;
	bool                                RetrieveHuskFormationPoseFromJoint(IEntity* entity,	ModuleInstanceHuskInfo& huskInfo,	const ModuleInstanceFormationInfo& formationInfo, const size_t formationIndex, Vec3* resultPos, Quat* resultOrientation) const;
	inline void                         RetrieveDefensiveHuskFormationPose(IEntity* entity, const ModuleInstanceHuskInfo& huskInfo, const ModuleInstanceFormationInfo& formationInfo, const size_t formationIndex, Vec3* resultPos, Quat* resultOrientation) const;
	inline void                         RetrieveOffensiveHuskFormationPose(IEntity* entity, const ModuleInstanceHuskInfo& huskInfo, const ModuleInstanceFormationInfo& formationInfo,	const size_t formationIndex, Vec3* resultPos, Quat* resultOrientation) const;
	void                                RetrieveFluxHuskFormationPose(IEntity* entity, const ModuleInstanceHuskInfo& huskInfo, const ModuleInstanceFormationInfo& formationInfo, const size_t formationIndex, Vec3* resultPos, Quat* resultOrientation) const;
	void                                ConstructHuskAimAtAttentionTargetOrientation(IEntity* entity, Quat* resultWorldOrientation, const Vec3* overrideEntityWorldPos = NULL) const;
	void								ForcedKillHuskEntity(const EntityId entityID);
	void                                ChangeHusksStatesInto(ModuleInstanceHuskInfo::StateID sourceStateID, ModuleInstanceHuskInfo::StateID destStateID);	
	void                                ForceHusksStatesInto(ModuleInstanceHuskInfo::StateID destStateID);	
	void                                SetHuskDamageReductionFactor(const EntityId entityID, const float damageReductionFactor) const;
	void                                SetHuskDamageReductionFactor(MastermindHusk::CMastermindHuskEntity* entityExtension, const float damageReductionFactor) const;
	void                                AllHusksDestroyed();
	ModuleInstanceHuskInfos::iterator   FindHuskEntityIter(const EntityId entityID);
	ModuleInstanceHuskInfos::const_iterator FindHuskEntityIter(const EntityId entityID) const;
	ModuleInstanceHuskInfos::iterator   GetHuskEntityEndIter() { return m_HuskEntities.end(); }
	ModuleInstanceHuskInfos::const_iterator GetHuskEntityEndIter() const { return m_HuskEntities.end(); }
	inline EntityId                     PickRandomHuskWithAttackModesHelper(const MastermindHusk::AttackMode currentAttackMode, const MastermindHusk::AttackMode desiredAttackMode) const;
	void                                UpdateAllHuskAnimations(const float frameTime);
	inline void                         UpdateAllHuskAnimationsHelper(const float frameTime);
	void                                UpdateHuskAnimation(const ModuleInstanceHuskInfo& huskInfo, const float frameTime);
	bool                                RetrieveHuskAnimation(const ModuleInstanceHuskInfo& huskInfo, MasterminInstanceAnimationHuskJointPoses* aniJointPoses) const;	

	// Shield control:
	void							    ProgressShield(const float now);
	bool                                IsShieldAvailable() const;
	IEntity*							GetShieldEntity() const;
	CDeflectorShield*                   GetDeflectorShield() const;
	CDeflectorShield*                   GetDeflectorShieldFromEntity(const IEntity *entity) const;
	IEntity*							SpawnShieldEntity();
	void								PurgeShieldEntity();
	void								AlignShieldWithOwner();
	bool                                IsDeflectorShieldCharged() const;	
	void                                ApplyShieldRechargeDelay(const float delay);

	// Target tracking:
	void								ProgressEnemySpottingNotifications(const float now);
	void								ResetEnemySpottedNotification();
	void								NotifyMastermindSlaveHuskSawTarget(EntityId seenEntityID, const Vec3& seenEntityPos);
	void								NotifyAllSlaveHuskSawTarget(EntityId spotterHuskEntityID, EntityId seenEntityID, const Vec3& seenEntityPos);
	inline void							NotifyAllSlaveHuskSawTargetHelper(EntityId spotterHuskEntityID, EntityId seenEntityID, const Vec3& seenEntityPos);
	void                                TrackLastKnownAttentionTargetPos();

	// Threat assessment:
	void                                ProgressThreatAssessment(const float now);
	void                                RespondToThreatAssessment(const ModuleInstanceThreatAssessment& assessment);
	FormationMode                       DeducePreferredFormationModeForThreatAssessment(const ModuleInstanceThreatAssessment& assessment);
	void                                SignalPreferredFormationMode(const FormationMode formationMode);
	bool                                ShouldRespondToThreatAssessmentsNow(const float now) const;
	float                               GetFormationModeResponseDelay(const FormationMode formationMode) const;
	ModuleInstanceThreatAssessment      AssessLiveTargetThreat() const;
	ModuleInstanceThreatAssessment      AssessEntityThreat(IEntity *entity) const;
	ModuleInstanceThreatAssessment::DefensiveMode AssessActorDefensiveThreat(const CActor* actor) const;
	ModuleInstanceThreatAssessment::OffensiveMode AssessActorOffensiveThreat(const CActor* actor) const;

	// Husk refill tracking:
	void                                ProgressHuskRefilling(float now);
	void                                SignalHuskRefillNeeded(const bool needRefillFlag);
	//bool                                IsFullHuskRefillPreferred() const; // TODO: deprecated
	bool                                IsFullHuskKamikazePreferred() const;
	void                                RevokeFullHuskRefillPreference();

	// Husk primary weapon selection:
#if defined(MASTERMIND_USE_NEW_HUSKS)
#else
	void                                SetHuskPrimaryWeapons(const char* itemName, const char* fireModeName);
	void                                SelectPrimaryWeaponItemForAllHusks();
	inline void                         SelectPrimaryWeaponItemForAllHusksHelper();
#endif

	// Body alignment:
	void                                ProgressBodyAlignment();
	void                                PreventBodyRotation();
	void								KeepBodyAlignedToAttackTarget();

	// Combat phases:
	void                                RequestReinforcements(const bool requestFlag);

	// Buffing control:
	void                                ProgressBuffing(const float now);
	void                                TrackBuffingCandidates();

	// Attacking over wall:
	void                                ProgressAttackOverWallTracking(const float now);

	// Effects:
	void                                EnableHuskTrails();
	void                                DisableHuskTrails();

	// Directed EMP weapon:
	void                                ProgressDirectedEMP(const float now);	
	bool                                RetrieveDirectedEMPTargetPos(Vec3* worldPos) const;
	bool                                RetrieveDirectedEMPFiringFromPos(Vec3* worldPos) const;

	// Health-bar:
	void                                ProgressHealthBar();	

	// Husk kamikaze attack:
	void                                SendAllHusksIntoKamikaze();
	void                                SendHuskIntoKamikaze(const EntityId entityID);
	int                                 SelectRandomKamikazeHusk() const;
	static bool                         CanHuskBeSendIntoKamikaze(const ModuleInstanceHuskInfo& huskInfo);

	// Animation:
	static FragmentID                   FindAttackFragmentID(const SAnimationContext& context, const Mastermind::AttackID attackID);

	// Various:	
	void                                HandleFirstUpdate(const float now);
	CActor*                             GetActor() { return const_cast<CActor*>( ((const MastermindModuleInstance*)this)->GetActor() ); }
	const CActor*                       GetActor() const;
	IAnimatedCharacter*                 GetAnimatedCharacter();
	IActionController*                  GetActionController();
};


}; // namespace Mastermind


#endif // MastermindInstance_h
