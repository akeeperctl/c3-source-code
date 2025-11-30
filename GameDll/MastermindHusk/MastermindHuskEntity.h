// ===========================================================================
// ===========================================================================
// ===========================================================================
// ====
// ==== Mastermind Husk Entity.
// ====
// ==== The Mastermind can resurrect dead troops and form them into Husks 
// ==== slaves 
// ====
// ==== This implementation is heavily based on the Turret done by Pau N.
// ====
//


#ifndef __MASTERMIND_HUSK_ENTITY_H__
#define __MASTERMIND_HUSK_ENTITY_H__


#include <IVisionMap.h>

#include "IGameRulesSystem.h"
#include "State.h"
#include "Health.h"
#include "BodyDefinitions.h"
#include "../AI/RateOfDeath/RateOfDeathSimple.h"

#include "MastermindHuskShared.h"

#include "Support/MastermindHuskBehaviorParams.h"

#include "../AI/MastermindModule/MastermindShared.h"
#include "../AI/MastermindModule/Instance/MastermindInstance.h"

#include "ICryAnimation.h"

#include "AutoAimManager.h"

// Forward declarations:
class IActionController;
struct SAnimationContext;
struct HitInfo;

namespace Mastermind
{
	class MastermindModuleInstance;
	class ModuleInstanceHuskFormation;
	class ModuleInstanceResurrection;
}
namespace MastermindHusk
{
	class CMastermindHuskBehavior;
}


namespace MastermindHusk
{


// The states of a target.
enum TargetingState
{
	TargetingState_None = 0,        // There is no target.
	TargetingState_Visible,         // Having a visible target.
	TargetingState_Memory           // No target visible current, but remembering its last known position.
};


// A joint ID (so this is an ID that is used to extract joint information
// from an ISkeletonPose), -1 if invalid.
typedef int16 JointID;


typedef CRateOfDeathSimple CRateOfDeath_MastermindHusk;


class CMastermindHuskEntity : 
	public CGameObjectExtensionHelper< CMastermindHuskEntity, IGameObjectExtension >
{
public:

	CMastermindHuskEntity();
	virtual ~CMastermindHuskEntity();

	// IEntityEvent
	virtual	void ProcessEvent( SEntityEvent &event );
	virtual ComponentEventPriority GetEventPriority(const int eventID) const;
	// ~IEntityEvent

	// IGameObjectExtensionHelper
	virtual bool                        Init( IGameObject* pGameObject );
	virtual void                        InitClient( int channelId );
	virtual void                        PostInit( IGameObject* pGameObject );
	virtual void                        PostInitClient( int channelId );
	virtual bool                        ReloadExtension( IGameObject* pGameObject, const SEntitySpawnParams& params );
	virtual void                        PostReloadExtension( IGameObject* pGameObject, const SEntitySpawnParams& params );
	virtual bool                        GetEntityPoolSignature( TSerialize signature );
	virtual void                        Release();
	virtual void                        FullSerialize( TSerialize serializer );
	virtual bool                        NetSerialize( TSerialize serializer, EEntityAspects aspect, uint8 profile, int flags );
	virtual void                        PostSerialize();
	virtual void                        SerializeSpawnInfo( TSerialize serializer );
	virtual ISerializableInfoPtr        GetSpawnInfo();
	virtual void                        Update( SEntityUpdateContext& context, int updateSlot );
	virtual void                        PostUpdate( float frameTimeSeconds );
	virtual void                        PostRemoteSpawn();
	virtual void                        HandleEvent( const SGameObjectEvent& event );
	virtual void                        SetChannelId( uint16 id );
	virtual void                        SetAuthority( bool authority );
	virtual void                        GetMemoryUsage( ICrySizer* pSizer ) const;
	// ~IGameObjectExtensionHelper
	
	void                                OnPropertyChange();
	void                                OnDestroyed();

	// Targeting:
	void                                ProgressTargeting();
	void                                SawTargetJustNow(IEntity* visibleEntity);	

	// Scripting interfacing:
	void                                OnHit(const HitInfo& hitInfo);
	void                                ForcedBehaviorState(const MastermindHusk::ForcedBehaviorState forcedStateID);

	// Queries:
	AttackMode                          GetAttackMode() const;
	AttackMode                          GetDesiredAttackMode() const;

	// Life:
	float                               GetHealth() const;
	bool                                BecameLiving() const { return m_BecameLivingFlag; }
	bool                                IsDead() const;


protected:

	friend class Mastermind::MastermindModuleInstance;
	friend class MastermindHusk::CMastermindHuskBehavior;
	friend class Mastermind::ModuleInstanceHuskFormation;
	friend class Mastermind::ModuleInstanceResurrection;

	// Mastermind interfacing:
	//friend class Mastermind::MastermindModuleInstance;
	//friend class Mastermind::ModuleInstanceHuskFormation;
	//friend class Mastermind::ModuleInstanceResurrection;
	
	void                                BecomeSlavedToMastermind(const EntityId mastermindEntityID);

	// Role control (by Mastermind):
	void                                PretendToBeCorpse(const Matrix34& realCorpseWorldTransform);
	void                                BeAdditionalHuskSpawnedFromCorpse(CMastermindHuskEntity *huskEntityExtension);
	void                                BeInstantlySpawnedHusk();
	void                                BeLivingHusk();

	// Role additional data:
	void                                ReportAdditionalHuskSpawnedFromCorpse(const EntityId entityID);

	// Role queries:
	bool                                IsSpawnedFromCorpseEntity(const EntityId corpseEntityID) const;
	int                                 GetAdditionalHusksSpawnedFromCorpseAmount() const { return m_AdditionalSpawnedHuskFromCorpseAmount; }

	// State control:
	void                                SetSpawning(const bool spawningFlag);
	bool                                IsSpawning() const { return m_SpawningFlag; }

	// Orientation control:
	void                                SetDesiredOrientationMode(MastermindHusk::OrientationMode orientationMode);

	// Attack mode control:
	void                                SetDesiredAttackMode(MastermindHusk::AttackMode desiredAttackMode, const float initialFiringDelay = 0.0f, const float cycleFiringDuration = -1.0f, const float cycleFiringDelay = -1.0f);
	void                                SendIntoKamikaze();
	void                                ForcedSelfDestruct();

	// Defense control:
	void                                SetDamageReductionFactorFromMastermind(const float damageReductionFactor);
	void                                SetInvulnerable(const bool invulnerableFlag);

	// Pose control:
	void                                FormationPoseUpdated(const Vec3& newPos, const Quat& newOrientation);
	void                                FormationPosUpdated(const Vec3& newPos);
	const Vec3&                         GetFormationPos() const { return m_FormationPos; }
	void                                AnimationPosesUpdated(const Mastermind::MasterminInstanceAnimationHuskJointPoses* aniJointPoses);

	// Perception:
	void                                OtherHuskSawTarget(const EntityId spotterHuskEntityID, const EntityId seenEntityID, const Vec3& seenEntityPos);

	// Effects:
	void                                RequestEnableTrailEffect();
	void                                RequestDisableTrailEffect();
	void                                RequestEnableRecieveCombatEnergyEffect();
	void                                RequestDisableRecieveCombatEnergyEffect();

	// Queries:
	bool                                IsPerformingCombatActionNowOrSoon() const;
	bool                                IsPerformingCombatAction() const;
	bool                                RetrieveResurrectionEffectPivotOnEntity(Vec3* pivotWorldPos) const;

	// Behavior interfacing:
	//friend class MastermindHusk::CMastermindHuskBehavior;
		
	// Various:
	void                                SelfDestruct();
	void                                CreateKamikazeExplosion();	
	void                                ProgressDesiredAttackMode();

	// Pose control:
	void                                SetOrientationMode(MastermindHusk::OrientationMode orientationMode);
	void                                SyncWithDesiredOrientationMode();

	// Collision handling:	
	void                                HandleHit( const HitInfo* pHit );	
	void                                SetHealth( const float health );
	float                               GetMaxHealth() const;
	void                                SetMaxHealth( const float maxHealth );

	// Kamikaze:
	bool                                IsKamikaze() const { return m_KamikazeFlag; }
	void                                FlyAtCurrentTarget(const float velocity, const float randomizationDistance, float* flightDuration);

	// Auto aiming:
	void                                EnablePlayerAutoAiming();
	void                                DisablePlayerAutoAiming();

	// Effects:
	void                                EnableTrailEffect();
	void                                DisableTrailEffect();
	void                                EnableKamikazeChargeUpEffect();
	void                                DisableKamikazeChargeUpEffect();
	void                                EnableKamikazeAttackEffect();
	void                                DisableKamikazeAttackEffect();
	void                                EnableRecieveCombatEnergyEffect();
	void                                DisableRecieveCombatEnergyEffect();
	void                                EnableCoreEffect();
	void                                DisableCoreEffect();


private:

	// Life-time/updating:
	void                                Reset( const bool enteringGameMode );
	void                                OnPrePhysicsUpdate();

	// Configuration:
	const char*                         GetModelName() const;
	const char*                         GetCorpseResurrectionAnimationName() const;
	const char*                         GetCorpseModelName() const;
	const char*                         GetPrimaryWeaponClassName() const;
	const char*                         GetWeaponJointName() const;
	const char*                         GetFactionName() const;
	float                               GetKamikazeDamageReduction() const;	
	float                               GetMaxAngularVelocity() const;
	const char*                         GetDeathEffectName() const;

	// Action controller:
	void                                InitActionController();
	void                                UpdateActionController( const float frameTimeSeconds );
	void                                PurgeActionController();
	void                                StartFragmentByName( const char* fragmentName );

	// Motion control:
	void                                ProgressPose(const float frameTime);
	static void                         RotateOrientationTo(const float angularVelocity, const float frameTime, const Quat& startOri, const Quat& endOri, Quat* resultOri);
	void                                InitiateKamikaze();
	MastermindHusk::OrientationMode     DetermineOrientationMode() const;
	void                                BeingPulledIntoMastermindsFormation();

	// Weapon control:
	void                                InitWeapons();
	IEntity*                            SpawnWeapon(const char* weaponClassName);
	void                                RemoveWeapons();
	void                                RemoveItemAttachments();
	void                                CreateItemAttachments();
	IWeapon*                            GetPrimaryWeapon() const;
	void                                StartFirePrimaryWeapon();
	void                                StopFirePrimaryWeapon();
	void                                SetPrimaryWeaponFireMode(const char* fireMode);
	void                                SetAttackMode(MastermindHusk::AttackMode attackMode);	
	bool                                ShouldWeaponFireAtTime(const float timeIndex) const;
	bool                                ShouldWeaponLookAtTargetForExpectedFiring() const;

	// Targeting:	
	void                                SetTargetEntity( IEntity* pTarget );
	IEntity*                            GetTargetEntity() const;
	bool                                HasLastKnownTargetPos() const;
	const Vec3&                         GetLastKnownTargetPos() const;
	void                                TrackLastKnowInfoOnVisibleTarget(const IEntity* visibleEntity = NULL);
	void                                ResetTarget();
	bool                                IsEntityCloaked( IEntity* pEntity ) const;
	bool                                ShouldIgnoreAi( IAIObject* pAiObject ) const;
	bool                                IsEntityHostile( IEntity* pEntity ) const;

	// Targeting forgiveness:
	void                                CreateRateOfDeathHelper();
	void                                RemoveRateOfDeathHelper();
	void                                UpdateRateOfDeathHelper( const float frameTimeSeconds );
	Vec3                                GetRateOfDeathTargetOffset() const;

	// Perception:
	IEntity*                            GetValidVisibleTarget() const;
	void                                AddVisibleTarget( const EntityId targetEntityId );
	void                                RemoveVisibleTarget( const EntityId targetEntityId );
	void                                UpdateVisibleTargets();
	void                                ClearVisibleTargets();

	// State machine:
	void                                SelectInitialState();
	void                                UpdateStateMachine( const float frameTimeSeconds );
	
	// Vision:
	void                                ResetVision();
	void                                RemoveVision();
	void                                UpdateVision();
	void                                UpdateRadarVisionLocation();
	void                                UpdateEyeVisionLocation();
	void                                UpdateVisionFaction();
	void                                InitObserverParams( ObserverParams& observerParamsOut, const float fovDegrees );
	void                                VisionChanged( const VisionID& observerID, const ObserverParams& observerParams, const VisionID& observableID, const ObservableParams& observableParams, bool visible );

	// AI representation:
	void                                InitAiRepresentation();
	void                                RemoveAiRepresentation();
	void                                UpdateAiLocation();
	Vec3                                CalculateRadarVisionWorldPosition() const;
	Vec3                                CalculateEyeVisionWorldPosition() const;
	Vec3                                CalculateEyeVisionWorldDirection() const;
	void                                SetObservable( const bool observable );

	// Target tracking:		
	void                                RetrieveDesiredOrientation(Quat* desiredOrientation) const;
	inline bool                         RetrieveLookAtTargetOrientation(Quat* orientation) const;
	inline bool                         RetrieveFormationOrientation(Quat* orientation) const;
	void                                CreateLookAtQuaternion(const Vec3& lookAtWorldPos, Quat* lookAtQuat) const;
	inline bool                         CreateLookAtQuaternionHelper(const Vec3& lookAtWorldPos, Quat* lookAtQuat) const;

	float                               ExtractRotationAngle(const Quat& orientation) const;

	// Behaviors/states:
	MastermindHuskBehaviorParams::SBehavior& GetBehaviorParams();
	void                                ResetBehaviorParams();	

	// Health:
	void                                ResetHealth();

	// Damage handling:
	void                                CreateBodyDamage();
	void                                RemoveBodyDamage();
	void                                UpdateBodyDestructionHit( const HitInfo& hitInfo, const float oldHealth, const float newHealth );
	void                                UpdateBodyDestruction( const float frameTimeSeconds );
	void                                SyncDamageReductionFactor();
	
	// Mastermind interfacing:
	bool                                IsMastermindSlave() const;
	void                                UnslaveFromMastermind();
	Mastermind::MastermindModuleInstance* GetMastermindModuleInstance() const;

	// Physics:
	void                                Physicalize();
	void                                UnPhysicalize();	
	void                                SetVelocity(const Vec3& velocityVector);
	void                                SetGravity(const float gravity);
	void                                SetMass(const float mass);

	// Collision handling:
	bool                                CanIgnoreHit(const HitInfo& hitInfo) const;
	bool                                ShouldHandlePhysicsCollision(const EventPhysCollision *collision) const;

	// Kamikaze attack:
	bool                                RetrieveFlyDestinationPos(Vec3* destPos) const;
	Vec3                                RandomizeFlyAtPosition(const Vec3& oldPos, const float randomizationDistance) const;
	void                                StartKamikazeMovement();

	// Scripting:
	void                                CallScript(const char* functionName);

	// Perception:
	bool                                IsEntityInVisionRange( IEntity* pEntity ) const;
	bool                                IsEntityInRange( const IEntity* pEntity, const float range ) const;

	// Tactical manager:
	void                                AddToTacticalManager();
	void                                RemoveFromTacticalManager();

	// Animation:
	void                                InitAnimationInjection();
	void                                UpdateAnimation();
	void                                SmoothenAnimationTo(const Mastermind::MasterminInstanceAnimationHuskJointPoses& destAniPoses);
	void                                InjectAnimation(const Mastermind::MasterminInstanceAnimationHuskJointPoses& jointPoses);
	JointID                             GetAnimationJointID(const char* jointName) const;
	void                                PlayCorpseResurrectionAnimation();

	// Rendering:
	void                                EnableSlotRendering(const int slotNumber);
	void                                DisableSlotRendering(const int slotNumber);
	void                                EnableUniqueSlotRendering(const int enableSlotNumber);
	void                                DisableAllSlotRendering();
	void                                SetViewDistUnlimited();

	// Auto aiming:	
	bool                                RetrievePlayerAutoAimingParams(SAutoaimTargetRegisterParams* params) const;

	// Various:
	bool                                IsItemEntity(const EntityId entityID) const;	
	JointID                             GetJointIdByName( const char* jointName ) const;	

	// Debugging:
#if !defined(_RELEASE)

	void                                DebugRender();

#endif


private:

	// We are 'abusing' the Husks to render a dead corpse in the resurrection
	// sequence, so the husks need to be able to switch roles.
	enum ResurrectionRole
	{
		ResurrectionRole_Undefined = 0,		// None has been assigned yet.
		ResurrectionRole_Corpse,
		ResurrectionRole_NormalHusk,		// Husk that is spawned as part of the normal resurrection sequence.
		ResurrectionRole_InstantlySpawnedHusk	// Husk that is spawned instantly when we are skipping the resurrection sequence.
	};


private:	

	IActionController*                  m_pActionController;
	SAnimationContext*                  m_pAnimationContext;

	// The entity ID of the primary weapon (0 if none).
	EntityId                            m_primaryWeaponId;

	// The current state of the target we are following.
	TargetingState                      m_TargetingState;

	// The ID of the entity we are currently targeting (0 if there is no target).
	EntityId                            m_TargetEntityID;

	// The time index at which we last saw the target with a direct line of sight (>= 0.0f)
	// (in seconds).
	float                               m_TargetLastSeenTimeIndex;
	
	Vec3                                m_LastKnownTargetPos;

	CHealth                             m_health;

	VisionID                            m_radarVisionId;
	float                               m_visionRadarOffset;

	VisionID                            m_eyeVisionId;
	JointID                             m_eyeJointId;

	// The current orientation mode (OrientationMode_Invalid if not initialized yet).
	MastermindHusk::OrientationMode     m_OrientationMode;

	// The orientation mode that is desired by the Mastermind (OrientationMode_Invalid if 
	// not initialized yet). In some cases we will be allowed to ignore the desired
	// orientation mode (e.g.: the Husk will always be oriented in the direction
	// of its kamikaze attack).
	MastermindHusk::OrientationMode     m_OrientationModeDesiredByMastermind;

	// The current attack mode (AttackMode_Invalid if not initialized yet).
	MastermindHusk::AttackMode          m_AttackMode;

	// The attack mode that is desired by the Mastermind (AttackMode_Invalid if 
	// not initialized yet). In some cases we will be allowed to ignore the desired
	// attack mode (e.g.: the Husk will never fire its weapon while doing a kamikaze
	// attack).
	MastermindHusk::AttackMode          m_AttackModeDesiredByMastermind;

	// The time index at which the attack mode change was requested.
	CTimeValue                          m_AttackModeChangeRequestedTimeIndex;

	// The initial firing delay (>= 0.0f) (in seconds).
	// So this is the delay before we start the firing cycle.
	float                               m_InitialFiringDelay;

	// How long we are allowed to fire during each cycle (>= 0.0f) (in seconds).
	// If -1.0f then indefinitely.
	float                               m_CycleFiringDuration;

	// How long to delay before starting the next firing cycle (>= 0.0f) (in seconds).
	// If -1.0f then there will be no new cycle.
	float                               m_CycleFiringDelay;

	// The entity ID of the Mastermind we are slaved to (0 if none).
	EntityId                            m_MastermindEntityID;

	// The last known valid look-at quaternion for the entity.
	Quat                                m_LastValidLookAtQuat;

	// The position of this Husk in the Mastermind's formation (in world-space).
	Vec3                                m_FormationPos;

	// The orientation of this Husk in the Mastermind's formation (in world-space).
	Quat                                m_FormationOrientation;

	// Body destructibility instance interface (null if none).
	CBodyDestrutibilityInstance         m_BodyDestructionInstance;

	// The damage reduction factor that has been granted by the Mastermind
	// in the range of [0.0f .. 1.0f], with 0.0f = full reduction.
	float                               m_MastermindGrantedDamageReductionFactor;

	// The actual damage reduction factor that is currently active in 
	// the range of  [0.0f .. 1.0f], with 0.0f = full reduction.
	float                               m_DamageReductionFactor;

	// True if the husk is launching itself into a kamikaze attack; otherwise false.
	bool                                m_KamikazeFlag;

	// The normalized kamikaze direction (in world-space).
	Vec3                                m_KamikazeDirNormal;

	// Rate-of-death interface (NULL if none).
	std::auto_ptr< CRateOfDeath_MastermindHusk > m_RateOfDeathHelper;

	// The maximum angular velocity of the Husk (>= 0.0f) (in radians / second).
	float                               m_MaxAngularVelocity;

	// True if we have recieved a valid animation suggestion from the Mastermind;
	// otherwise false.
	bool                                m_SuggestedAnimationJointPosesValidFlag;

	// The animation joint poses that were suggested to us by the Mastermind.
	Mastermind::MasterminInstanceAnimationHuskJointPoses m_SuggestedAnimationJointPoses;

	// The actual animation joint poses that will be injected into the animation
	// system.
	Mastermind::MasterminInstanceAnimationHuskJointPoses m_InjectAnimationJointPoses;

	// We will use this animation operator queue to inject animation data that
	// was extracted from the Mastermind's skeleton.
	IAnimationOperatorQueuePtr          m_AniOperatorQueue;

	// The joint ID for the pivot into which animation will be injected (-1 if it could
	// not be found).
	JointID                             m_AniPivotJointID;

	// The joint IDs into which animation will be injected (-1 if it could not be found).
	JointID                             m_AniJointIDs[Mastermind::HuskAnimationJoint_TotalAmount];

	// The current 'role' that the Husk should be playing.
	ResurrectionRole                    m_ResurrectionRole;

	// True if the Husk became living at some point; false if this is still pending.
	bool                                m_BecameLivingFlag;

	// If ResurrectionRole_Corpse: The amount of additional Husks that will 
	// spawn from this fake corpse (if any).
	int                                 m_AdditionalSpawnedHuskFromCorpseAmount;

	// The ID of the the Husk entity that is the corpse from which we should
	// 'visually' spawn (0 if none).
	EntityId                            m_SpawnFromCorpseEntityID;

	// True if the Husk is in the processes of being spawned; otherwise false.
	// 'Spawning' means that the husk is either pretending to be a corpse or is hidden and waiting
	// to be allowed to be seen.
	bool                                m_SpawningFlag;

	// True if the movement is driven completely by physics; otherwise false.
	bool                                m_PhysicsDrivenFlag;

	// True if player auto aiming is enabled; otherwise false.
	bool                                m_PlayerAutoAimingEnabledFlag;

	// The auto aiming parameters (there is load-balancing in place for the 
	// actual spawning of Husks, so if we load these parameters there then 
	// we don't have to worry about CPU spikes).
	SAutoaimTargetRegisterParams        m_PlayerAutoAimingParams;

	// True if the 'recieving combat energy' effect is currently running; otherwise false.
	bool                                m_RecieveCombatEnergyEffectEnabledFlag;

	// True if the Husk entity is allowed to 'move away' from the corpse it was
	// extracted from; false if not.
	bool                                m_MoveAwayFromCorpseAllowedFlag;

	// A velocity vector that is used to move away from a corpse from which
	// this has was spawned (is only used if ResurrectionRole_NormalHusk).
	Vec3                                m_MoveAwayFromCorpseVelocity;


	struct STrackedTarget
	{
		EntityId entityId;
		bool valid;
		int referenceCount;

		STrackedTarget( EntityId entityId_ )
			: entityId( entityId_ )
			, valid( false )
			, referenceCount( 1 )
		{
		}

		bool operator == ( const EntityId otherEntityId ) const
		{
			return ( entityId == otherEntityId );
		}
	};

	typedef std::vector< STrackedTarget > TrackedTargetsList;
	TrackedTargetsList                  m_trackedTargets;
	EntityId                            m_validVisbleTargetEntityId;

	MastermindHuskBehaviorParams::SBehavior m_behaviorParams;

	DECLARE_STATE_MACHINE(CMastermindHuskEntity, Behaviour);
};


} // namespace MastermindHusk


// Ugly I know, but some of the macros in the game factory automatically pre-fix class names with "C" :/
typedef MastermindHusk::CMastermindHuskEntity CMastermindHuskEntity;


#endif // __MASTERMIND_HUSK_ENTITY_H__