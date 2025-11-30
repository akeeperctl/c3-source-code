// ===========================================================================
// ===========================================================================
// ===========================================================================
// ====
// ==== Mastermind Husk Entity.
// ====
// ==== The Mastermind can resurrect dead troops and form them into Husks 
// ==== slaves.
// ====
// ==== This implementation is heavily based on the Turret done by Pau N.
// ====
//


#include "StdAfx.h"

#include "MastermindHuskEntity.h"

#include <ICryMannequin.h>
#include <IAttachment.h>
#include <IItemSystem.h>
#include <VisionMapTypes.h>
#include <IAIObject.h>
#include <IAIActor.h>
#include <IWeapon.h>

#if !defined(_RELEASE)
#include "IAIDebugRenderer.h"
#endif

#include "AI/GameAIEnv.h"
#include "State.h"
#include "TacticalManager.h"
#include "GameCache.h"
#include "GameRules.h"

#include "BodyManager.h"
#include "BodyDamage.h"
#include "BodyDestruction.h"
#include "GameObjects/GameObject.h"

#include "../AI/MastermindModule/Module/MastermindModule.h"
#include "../AI/MastermindModule/Instance/MastermindInstance.h"

#include "Support/ScriptBind_MastermindHusk.h"
#include "Support/AnimationActionMastermindHusk.h"
#include "Support/MastermindHuskBehaviorEvents.h"
#include "Support/MastermindHuskHelpers.h"
using namespace MastermindHuskHelpers;

#include <CryExtension/CryCreateClassInstance.h>


// Various fallback parameters for when properties are missing from the Lua scripts:
#define FALLBACK_MASTERMIND_HUSK_MODEL_NAME ""
#define FALLBACK_MASTERMIND_CORPSE_MODEL_NAME ""
#define FALLBACK_MASTERMIND_HUSK_PRIMARY_WEAPON_CLASS_NAME "Husk_gun"
#define FALLBACK_MASTERMIND_HUSK_PRIMARY_WEAPON_JOINT_NAME "weaponjoint"
#define FALLBACK_MASTERMIND_HUSK_MAX_HEALTH 1000
#define FALLBACK_MASTERMIND_HUSK_FACTION_NAME ""
#define FALLBACK_MASTERMIND_HUSK_RADAR_RANGE 10.0f
#define FALLBACK_MASTERMIND_HUSK_RADAR_FOV_DEGREES 180.0f
#define FALLBACK_MASTERMIND_HUSK_RADAR_VERTICAL_OFFSET 2.0f
#define FALLBACK_MASTERMIND_HUSK_EYE_RANGE 20.0f
#define FALLBACK_MASTERMIND_HUSK_EYE_FOV_DEGREES 25.0f
#define FALLBACK_MASTERMIND_HUSK_EYE_JOINT_NAME FALLBACK_MASTERMIND_HUSK_PRIMARY_WEAPON_JOINT_NAME
#define FALLBACK_MASTERMIND_HUSK_CONTROLLER_DEF "Animations/Mannequin/ADB/mastermindHuskControllerDefs.xml"
#define FALLBACK_MASTERMIND_HUSK_ANIMATION_DATABASE "Animations/Mannequin/ADB/mastermindHusk.adb"
#define FALLBACK_MASTERMIND_HUSK_DEATH_EFFECT_NAME ""

// Fallback: the default kamikaze damage reduction factor in the range of
// [0.0f .. 1.0f], with 0.0f = full reduction.
#define FALLBACK_MASTERMIND_HUSK_KAMIKAZE_DAMAGE_REDUCTION_FACTOR (0.1f)

// Fallback: the angular velocity of the Husk (>= 0.0f) (in degrees / second).
#define FALLBACK_MASTERMIND_HUSK_MAX_ANGULAR_VELOCITY (180.0f)

#define DEFAULT_MASTERMIND_HUSK_MODEL_SLOT 0
#define DEFAULT_MASTERMIND_CORPSE_MODEL_SLOT (1)
#define MASTERMIND_HUSK_USED_SLOTS_AMOUNT (2)
#define DEFAULT_MASTERMIND_HUSK_AI_OFFSET Vec3( 0, 0, 1 )

// The various weapon fire modes corresponding with certain attack modes.
#define MASTERMIND_HUSK_FIRE_MODE_FOR_NORMAL_RAPID_FIRE  ("RapidFire")
#define MASTERMIND_HUSK_FIRE_MODE_FOR_NORMAL_HEAVY_BLAST ("HeavyBlast")
#define MASTERMIND_HUSK_FIRE_MODE_FOR_ATTACK_OVER_WALL   ("AttackOverWall")

// The name of the root joint.
static const char g_HuskEntityJointNameRoot[] = "husk_Def_COG_JNT";

// The names of various joints that are used to inject animation from the Mastermind
// rig into the Husks rig.
static const char g_HuskEntityJointNameUpper[] = "husk_Def_Upper_part_JNT";
static const char g_HuskEntityJointNameLower[] = "husk_Def_Lower_part_JNT";
static const char g_HuskEntityJointNameLeft[] = "husk_Def_Left_part_JNT";
static const char g_HuskEntityJointNameRight[]  = "husk_Def_Right_part_JNT";

// The joint name that will be used as a 'pivot' to connect resurrection
// effects to while a Husk is pretending to be a Grunt corpse (and it also serves 
// as the position where a Husk will be spawned in).
static const char g_HuskEntityResurrectionPivotJointName[] = "Spine01";

// Mixing value for the injected animations (in the range of [0.0f .. 1.0f]).
static const float g_HuskEntityInjectedAnimationAlpha = 1.0f;

// How fast to smoothen the husk animations (in the range of [0.0f .. 1.0f], with 1.0f = no smoothing).
static const float g_HuskAnimationSmoothingScale = 0.99f;

// How much time the Husk has to start aiming at a target before
// it is actually allowed to fire (>= 0.0f) (in seconds).
static const float g_HuskRotateTowardsTargetBeforeFiringDuration = 1.5f;

// The sampling time interval to determine if it will fire in the near
/// future (> 0.0f) (in seconds).
static const float g_HuskRotateTowardsTargetBeforeFiringSampleInterval = 0.25f;

// The initial minimum velocity that is applied to Husks when they are extracted
// from a corpse (>= 0.0f) (in meters / second).
static const float g_HuskExtractedFromCorpseMinVelocity = 8.0f;
static const float g_HuskExtractedFromCorpseMaxVelocity = 11.0f;

// The maximum allowed downwards velocity when Husks are extracted from a corpse 
// (<= 0.0f) (in meters / second).
static const float g_HuskExtractedFromCorpseMaxDownwardsVelocity = -(g_HuskExtractedFromCorpseMaxVelocity / 3.0f);

// The deceleration of the velocity with which Husks move away from a corpse
// when they are extracted (>= 0.0f) (in meters / second / second).
static const float g_HuskExtractedFromCorpseDeceleration = 25.0f;

// The minimum velocity of a Husk that just spawn from a corpse, even if it has 
// decelerated (>= 0.0f) (in meter / second).
// If the velocity that is applied when Husks are extracted from a corpse
// is below this threshold, they will just stop moving completely (>= 0.0f)
// (in meters / second).
static const float g_HuskExtractedFromCorpseMinVelocityThreshold = 1.5f;


DEFINE_STATE_MACHINE( MastermindHusk::CMastermindHuskEntity, Behaviour );


namespace MastermindHusk
{

void RegisterEvents( IGameObjectExtension& goExt, IGameObject& gameObject )
{
	const int eventID = eGFE_OnCollision;
	gameObject.UnRegisterExtForEvents( &goExt, NULL, 0 );
	gameObject.RegisterExtForEvents( &goExt, &eventID, 1 );
}

CMastermindHuskEntity::CMastermindHuskEntity()	
	: m_pActionController( NULL )
	, m_pAnimationContext( NULL )
	, m_primaryWeaponId((EntityId)0)	 
	, m_TargetingState(TargetingState_None)
	, m_TargetEntityID((EntityId)0)	
	, m_TargetLastSeenTimeIndex(0.0f)
	, m_LastKnownTargetPos(ZERO)
	, m_visionRadarOffset( 0.0f )
	, m_validVisbleTargetEntityId( 0 )
	, m_eyeJointId( -1 )
	, m_OrientationMode(MastermindHusk::OrientationMode_Undefined)
	, m_OrientationModeDesiredByMastermind(MastermindHusk::OrientationMode_Undefined)
	, m_AttackMode(MastermindHusk::AttackMode_Undefined)
	, m_AttackModeDesiredByMastermind(MastermindHusk::AttackMode_Undefined)
	, m_AttackModeChangeRequestedTimeIndex(0.0f)
	, m_InitialFiringDelay(0.0f)
	, m_CycleFiringDelay(0.0f)
	, m_CycleFiringDuration(-1.0f)
	, m_MastermindEntityID((EntityId)0)
	, m_LastValidLookAtQuat(IDENTITY)
	, m_FormationPos(ZERO)
	, m_FormationOrientation(IDENTITY)
	, m_BodyDestructionInstance()
	, m_MastermindGrantedDamageReductionFactor(1.0f)
	, m_DamageReductionFactor(1.0f)
	, m_KamikazeFlag(false)
	, m_KamikazeDirNormal(ZERO)
	, m_RateOfDeathHelper(NULL)
	, m_MaxAngularVelocity(0.0f)	
	, m_SuggestedAnimationJointPosesValidFlag(false)
	, m_SuggestedAnimationJointPoses()
	, m_InjectAnimationJointPoses()
	, m_AniOperatorQueue()
	, m_AniPivotJointID((JointID)-1)
	, m_ResurrectionRole(ResurrectionRole_Undefined)
	, m_BecameLivingFlag(false)
	, m_AdditionalSpawnedHuskFromCorpseAmount(0)
	, m_SpawnFromCorpseEntityID((EntityId)0)
	, m_SpawningFlag(false)
	, m_PhysicsDrivenFlag(false)
	, m_PlayerAutoAimingEnabledFlag(false)
	, m_PlayerAutoAimingParams()
	, m_RecieveCombatEnergyEffectEnabledFlag(false)
	, m_MoveAwayFromCorpseAllowedFlag(false)
	, m_MoveAwayFromCorpseVelocity(ZERO)	
{
	m_trackedTargets.reserve( 1 );
}


CMastermindHuskEntity::~CMastermindHuskEntity()
{
	// Safety code.
	UnslaveFromMastermind();

	IGameObject* gameObject = GetGameObject();
	if ( gameObject != NULL )
	{
		CScriptBind_MastermindHusk* pScriptBind = GetScriptBind();
		assert( pScriptBind != NULL );
		pScriptBind->DetachFrom(this);

		gameObject->EnablePhysicsEvent(false, eEPE_OnCollisionLogged);

		RemoveFromTacticalManager();
		DisablePlayerAutoAiming();
		RemoveAiRepresentation();
	}

	RemoveVision();

	RemoveBodyDamage();	

	SAFE_DELETE( m_pAnimationContext );
	SAFE_RELEASE( m_pActionController );

	StateMachineReleaseBehaviour();
}


bool CMastermindHuskEntity::Init( IGameObject* pGameObject )
{
	SetGameObject(pGameObject);

	StateMachineInitBehaviour();

	CScriptBind_MastermindHusk* pScriptBind = GetScriptBind();
	assert( pScriptBind != NULL );
	pScriptBind->AttachTo(this);

	m_MaxAngularVelocity = DEG2RAD(GetMaxAngularVelocity());

	m_AttackModeDesiredByMastermind = MastermindHusk::AttackMode_Disabled;
	SetAttackMode(MastermindHusk::AttackMode_Disabled);
	m_OrientationModeDesiredByMastermind = MastermindHusk::OrientationMode_LookAtTarget;
	SetOrientationMode(MastermindHusk::OrientationMode_LookAtTarget);

	return true;
}


void CMastermindHuskEntity::InitClient( int channelId )
{

}


void CMastermindHuskEntity::PostInit( IGameObject* pGameObject )
{
	RegisterEvent( ENTITY_EVENT_PREPHYSICSUPDATE, true );
	const bool runningUnderEditor = gEnv->IsEditor();
	const bool enteringGameMode = ( ! runningUnderEditor );
	Reset( enteringGameMode );
	RegisterEvents( *this, *pGameObject );
}


void CMastermindHuskEntity::PostInitClient( int channelId )
{

}


bool CMastermindHuskEntity::ReloadExtension( IGameObject* pGameObject, const SEntitySpawnParams& params )
{
	ResetGameObject();

	RegisterEvents( *this, *pGameObject );

	return false;
}


void CMastermindHuskEntity::PostReloadExtension( IGameObject* pGameObject, const SEntitySpawnParams& params )
{
	CScriptBind_MastermindHusk* pScriptBind = GetScriptBind();
	assert( pScriptBind != NULL );
	pScriptBind->AttachTo(this);
}


bool CMastermindHuskEntity::GetEntityPoolSignature( TSerialize signature )
{
	signature.BeginGroup( "MastermindHusk" );
	signature.EndGroup();

	return true;
}


void CMastermindHuskEntity::Release()
{
	delete this;
}


void CMastermindHuskEntity::FullSerialize( TSerialize serializer )
{
	// TODO: Write proper serialization code here!
	// serialize:
	//  - target id
	//  - health
	//  - state
	//  - faction
	assert(false);
}


bool CMastermindHuskEntity::NetSerialize( TSerialize serializer, EEntityAspects aspect, uint8 profile, int flags )
{
	return true;
}


void CMastermindHuskEntity::PostSerialize()
{
	const bool enteringGameMode = true;
	Reset( enteringGameMode );
}


void CMastermindHuskEntity::SerializeSpawnInfo( TSerialize serializer )
{

}


ISerializableInfoPtr CMastermindHuskEntity::GetSpawnInfo()
{
	return 0;
}


void CMastermindHuskEntity::Update( SEntityUpdateContext& context, int updateSlot )
{
	const float frameTimeSeconds = context.fFrameTime;
}


void CMastermindHuskEntity::PostUpdate( float frameTimeSeconds )
{
}


void CMastermindHuskEntity::PostRemoteSpawn()
{


}


void CMastermindHuskEntity::HandleEvent( const SGameObjectEvent& event )
{
	if (event.event == eGFE_OnCollision)
	{
		// This event is used to track collisions with static environments when the Husk is sent into kamikaze.
		// All other hit events with entities are tracked through the game extension system.
		const EventPhysCollision *pCollision = reinterpret_cast<EventPhysCollision*>(event.ptr);
		if (ShouldHandlePhysicsCollision(pCollision))
		{
			if (m_KamikazeFlag)
			{
				if (pCollision->pEntity[1] == NULL)
				{
					ForcedBehaviorState(ForcedBehaviorState_Explode);
				}
				else if (pCollision->pEntity[1]->GetType() != PE_LIVING)
				{
					ForcedBehaviorState(ForcedBehaviorState_Explode);
				}
			}
		}
	}
}


void CMastermindHuskEntity::ProcessEvent( SEntityEvent& event )
{
	FUNCTION_PROFILER(GetISystem(), PROFILE_AI);

	switch ( event.event )
	{
	case ENTITY_EVENT_RESET:
		{
			const bool enteringGameMode = ( event.nParam[ 0 ] == 1 );
			Reset( enteringGameMode );
		}
		break;

	case ENTITY_EVENT_PREPHYSICSUPDATE:
		{
			OnPrePhysicsUpdate();
		}
		break;

	case ENTITY_EVENT_XFORM:
		{
			UpdateAiLocation();
			UpdateRadarVisionLocation();
			UpdateEyeVisionLocation();
		}
		break;

	case ENTITY_EVENT_HIDE:
		{
			RemoveFromTacticalManager();
			RemoveVision();
			RemoveAiRepresentation();
			RemoveWeapons();
		}
		break;

	case ENTITY_EVENT_UNHIDE:
		{
			const bool isDead = IsDead();
			if ( ! isDead )
			{
				InitWeapons();
				InitAiRepresentation();
				ResetVision();
				AddToTacticalManager();
			}
		}
		break;

	case ENTITY_EVENT_PRE_SERIALIZE:
		{
			RemoveWeapons();
			RemoveVision();
			RemoveAiRepresentation();
		}
		break;		
	}
}


void CMastermindHuskEntity::SetChannelId( uint16 id )
{


}


void CMastermindHuskEntity::SetAuthority( bool authority )
{

}


void CMastermindHuskEntity::GetMemoryUsage( ICrySizer* pSizer ) const
{
	pSizer->Add( *this );
	pSizer->AddContainer( m_trackedTargets );

// 	pSizer->Add( m_pStateMachine );
// 	pSizer->Add( m_pActionController );
// 	pSizer->Add( m_pAnimationContext );
}


void CMastermindHuskEntity::SetHealth( const float health )
{
	const bool wasDead = m_health.IsDead();

	m_health.SetHealth( health );

	const bool isDead = m_health.IsDead();

	const bool killed = ( ! wasDead && isDead );
	const bool resurrected = ( wasDead && ! isDead );
	if ( killed )
	{
		RemoveAiRepresentation();
	}
	else if ( resurrected )
	{
		InitAiRepresentation();
	}
}


float CMastermindHuskEntity::GetMaxHealth() const
{
	return m_health.GetHealthMax();
}


void CMastermindHuskEntity::SetMaxHealth( const float maxHealth )
{
	m_health.SetHealthMax( maxHealth );
}


// ===========================================================================
//	Fly at the current target.
//
//	In:		The randomization distance (>= 0.0f) (in meters).
//	In:		The flight velocity (> 0.0f) (in meters / second).
//	Out:	The estimated flight duration (>= 0.0f) (in seconds).
//
void CMastermindHuskEntity::FlyAtCurrentTarget(	
	const float velocity,
	const float randomizationDistance, 
	float* flightDuration)
{
	assert(velocity >= 0.0f);

	*flightDuration = 0.0f; // (So if we have to bail out of this function the
	// husk will immediately detonate as well!)

	Vec3 idealPos;
	if (!RetrieveFlyDestinationPos(&idealPos))
	{
		return;
	}
	
	const Vec3 randomizedPos = RandomizeFlyAtPosition(idealPos, 
		randomizationDistance);

	IEntity* entity = GetEntity();
	if (entity == NULL)
	{
		assert(false);
		return;
	}

	Vec3 velocityVector = randomizedPos - entity->GetWorldPos();
	Vec3 flyDirNormal;
	const float travelDistance = velocityVector.len();
	if (travelDistance > 0.0f)
	{
		flyDirNormal = velocityVector / travelDistance;
	}
	else
	{
		flyDirNormal.zero();
	}
	velocityVector = flyDirNormal * velocity;

	if (!flyDirNormal.IsZero())
	{
		const Quat flyDirRotation = Quat::CreateRotationVDir(flyDirNormal);
		if (flyDirRotation.IsValid())
		{
			entity->SetRotation(flyDirRotation);
		}
	}

	m_KamikazeDirNormal = flyDirNormal;

	m_PhysicsDrivenFlag = true;

	// At this point we will give the object a small bit of mass.
	// This will make the physics system generate all the collision
	// events with static geometry and such.
	SetMass(0.0001f);

	SetGravity(0.0f);
	
	SetVelocity(velocityVector);

	if (velocity != 0.0f)
	{
		*flightDuration = travelDistance / velocity;
	}
	else
	{
		assert(false);
		*flightDuration = -1.0f;
	}

	Mastermind::MastermindModuleInstance* mastermindModuleInstance = GetMastermindModuleInstance();
	if (mastermindModuleInstance != NULL)
	{
		mastermindModuleInstance->HuskEntityStartedKamikazeMovement(this);
	}
	return;
}


void CMastermindHuskEntity::EnablePlayerAutoAiming()
{
	if (!m_PlayerAutoAimingEnabledFlag)
	{
		const IEntity* entity = GetEntity();
		assert(entity != NULL);
		g_pGame->GetAutoAimManager().RegisterAutoaimTargetObject(entity->GetId(), m_PlayerAutoAimingParams);

		m_PlayerAutoAimingEnabledFlag = true;
	}
}


void CMastermindHuskEntity::DisablePlayerAutoAiming()
{
	if (m_PlayerAutoAimingEnabledFlag)
	{
		const IEntity* entity = GetEntity();
		assert(entity != NULL);
		g_pGame->GetAutoAimManager().UnregisterAutoaimTarget(entity->GetId());

		m_PlayerAutoAimingEnabledFlag = false;
	}
}


void CMastermindHuskEntity::EnableTrailEffect()
{
	CallScript("EnableTrailEffect");
}


void CMastermindHuskEntity::DisableTrailEffect()
{
	CallScript("DisableTrailEffect");
}


void CMastermindHuskEntity::EnableKamikazeChargeUpEffect()
{
	CallScript("EnableKamikazeChargeUpEffect");
}


void CMastermindHuskEntity::DisableKamikazeChargeUpEffect()
{
	CallScript("DisableKamikazeChargeUpEffect");
}


void CMastermindHuskEntity::EnableKamikazeAttackEffect()
{
	CallScript("EnableKamikazeAttackEffect");
}


void CMastermindHuskEntity::DisableKamikazeAttackEffect()
{
	CallScript("DisableKamikazeAttackEffect");
}


void CMastermindHuskEntity::EnableRecieveCombatEnergyEffect()
{
	if (!m_RecieveCombatEnergyEffectEnabledFlag)
	{
		CallScript("EnableRecieveCombatEnergyEffect");
		m_RecieveCombatEnergyEffectEnabledFlag = true;
	}
}


void CMastermindHuskEntity::DisableRecieveCombatEnergyEffect()
{
	if (m_RecieveCombatEnergyEffectEnabledFlag)
	{
		CallScript("DisableRecieveCombatEnergyEffect");
		m_RecieveCombatEnergyEffectEnabledFlag = false;
	}
}


void CMastermindHuskEntity::EnableCoreEffect()
{
	CallScript("EnableCoreEffect");
}


void CMastermindHuskEntity::DisableCoreEffect()
{
	CallScript("DisableCoreEffect");
}


void CMastermindHuskEntity::OnHit( const HitInfo& hitInfo )
{
	if (CanIgnoreHit(hitInfo))
	{
		return;
	}

	HitInfo correctedDamageInfo(hitInfo);

	correctedDamageInfo.damage *= m_DamageReductionFactor;

	SStateEventHit stateEventHit( &correctedDamageInfo );
	StateMachineHandleEventBehaviour( stateEventHit );
}


// ============================================================================
//	Force a behavior state on the Husk.
//
//	In:		The state ID (must be a eMastermindHuskBehaviorState_XXX value).
//
void CMastermindHuskEntity::ForcedBehaviorState(
	const MastermindHusk::ForcedBehaviorState forcedStateID)
{
	SStateEventForceState stateEventForceState(forcedStateID);

	StateMachineHandleEventBehaviour(stateEventForceState);
}


// ============================================================================
//	Get the current attack mode.
//
//	Returns:	The current attack mode (AttackMode_Undefined if not initialized).
//
AttackMode CMastermindHuskEntity::GetAttackMode() const
{
	return m_AttackMode;
}


// ============================================================================
//	Get the desired attack mode.
//
//	Returns:	The desired attack mode (AttackMode_Undefined if not initialized).
//
AttackMode CMastermindHuskEntity::GetDesiredAttackMode() const
{
	return m_AttackModeDesiredByMastermind;
}


float CMastermindHuskEntity::GetHealth() const
{
	return m_health.GetHealth();
}


bool CMastermindHuskEntity::IsDead() const
{
	return m_health.IsDead();
}


void CMastermindHuskEntity::Reset( const bool enteringGameMode )
{
	IEntity* pEntity = GetEntity();

	UnslaveFromMastermind();	

	UnPhysicalize();

	const char* modelFilename = GetModelName();
	const int loadCharacterStatus = pEntity->LoadCharacter( DEFAULT_MASTERMIND_HUSK_MODEL_SLOT, modelFilename );

	const char* corpseModelFilename = GetCorpseModelName();
	const int corpseLoadCharacterStatus = pEntity->LoadCharacter( DEFAULT_MASTERMIND_CORPSE_MODEL_SLOT, corpseModelFilename );

	InitAnimationInjection();

	Physicalize();

	InitActionController();

	RemoveWeapons();
	InitWeapons();

	ResetTarget();
	m_TargetingState = TargetingState_None;
	m_TargetLastSeenTimeIndex = 0.0f;
	ResetHealth();

	AddToTacticalManager();

	InitAiRepresentation();
	ResetVision();

	CreateBodyDamage();

	ResetBehaviorParams();
	StateMachineResetBehaviour();

	IGameObject* pGameObject = GetGameObject();
	assert( pGameObject );
	pGameObject->EnablePrePhysicsUpdate( ePPU_Always );	

	m_MastermindGrantedDamageReductionFactor = 1.0f;
	m_DamageReductionFactor = 1.0f;

	SetViewDistUnlimited();
}


void CMastermindHuskEntity::OnPrePhysicsUpdate()
{
	FUNCTION_PROFILER(GetISystem(), PROFILE_AI);

	const float frameTimeSeconds = GetFrameTimeSeconds();

	UpdateVision();

	UpdateStateMachine( frameTimeSeconds );

	m_behaviorParams.UpdateTimeNow();
	const SStateEventPrePhysicsUpdate prePhysicsUpdateEvent( frameTimeSeconds );
	StateMachineHandleEventBehaviour( prePhysicsUpdateEvent );

	UpdateRateOfDeathHelper( frameTimeSeconds );

	ProgressPose(frameTimeSeconds);
	UpdateAnimation();

	UpdateActionController( frameTimeSeconds );	

#if !defined(_RELEASE)

	if (g_pGameCVars->g_MastermindDebugHusks != 0)
	{
		DebugRender();
	}	

#endif
}


const char* CMastermindHuskEntity::GetModelName() const
{
	IEntity* pEntity = GetEntity();

	const char* characterModelName = GetEntityProperty< const char* >( pEntity, "fileModel", FALLBACK_MASTERMIND_HUSK_MODEL_NAME );
	return characterModelName;
}


const char* CMastermindHuskEntity::GetCorpseModelName() const
{
	IEntity* pEntity = GetEntity();

	const char* characterModelName = GetEntityProperty< const char* >( pEntity, "fileCorpseModel", FALLBACK_MASTERMIND_CORPSE_MODEL_NAME );
	return characterModelName;
}


const char* CMastermindHuskEntity::GetCorpseResurrectionAnimationName() const
{
	const char* aniName = NULL;

	IEntity* entity = GetEntity();
	if (entity == NULL)
	{
		assert(false);
		return NULL;
	}

	SmartScriptTable propertiesTable = GetBehaviorPropertiesTable(entity);
	SmartScriptTable spawnBehaviorTable = GetSubScriptTable(propertiesTable, "Spawning");
	if (spawnBehaviorTable)
	{
		if (Random() < 0.5f)
		{
			if (!(spawnBehaviorTable->GetValue("CorpseResurrectionAnimationName1", aniName)))
			{
				return NULL;
			}
		}
		else
		{
			if (!(spawnBehaviorTable->GetValue("CorpseResurrectionAnimationName2", aniName)))
			{
				return NULL;
			}
		}
	}

	return aniName;
}


const char* CMastermindHuskEntity::GetPrimaryWeaponClassName() const
{
	IEntity* pEntity = GetEntity();

	const char* primaryWeaponClassName = GetEntityProperty< const char* >( pEntity, "PrimaryWeapon", FALLBACK_MASTERMIND_HUSK_PRIMARY_WEAPON_CLASS_NAME );
	return primaryWeaponClassName;
}


const char* CMastermindHuskEntity::GetWeaponJointName() const
{
	IEntity* pEntity = GetEntity();

	const char* primaryWeaponJointName = GetEntityProperty< const char* >( pEntity, "PrimaryWeaponJointName", FALLBACK_MASTERMIND_HUSK_PRIMARY_WEAPON_JOINT_NAME );
	return primaryWeaponJointName;
}


const char* CMastermindHuskEntity::GetFactionName() const
{
	IEntity* pEntity = GetEntity();

	const char* factionName = GetEntityProperty< const char* >( pEntity, "esFaction", FALLBACK_MASTERMIND_HUSK_FACTION_NAME );
	return factionName;
}


float CMastermindHuskEntity::GetKamikazeDamageReduction() const
{
	IEntity* pEntity = GetEntity();

	return GetEntitySubProperty<float>(pEntity, "Kamikaze", "fDamageReductionFactor", FALLBACK_MASTERMIND_HUSK_KAMIKAZE_DAMAGE_REDUCTION_FACTOR);	
}


const char* CMastermindHuskEntity::GetDeathEffectName() const
{
	IEntity* entity = GetEntity();	

	IScriptTable* rootScriptTable = entity->GetScriptTable();
	IF_UNLIKELY (rootScriptTable == NULL)
	{
		return FALLBACK_MASTERMIND_HUSK_DEATH_EFFECT_NAME;
	}
	SmartScriptTable effectsTable;
	IF_UNLIKELY ( !(rootScriptTable->GetValue("Effects", effectsTable)) )
	{
		return FALLBACK_MASTERMIND_HUSK_DEATH_EFFECT_NAME;
	}

	const char* deathEffectName = NULL;
	IF_UNLIKELY ( !(effectsTable->GetValue("Death", deathEffectName)) )
	{
		return FALLBACK_MASTERMIND_HUSK_DEATH_EFFECT_NAME;
	}

	return deathEffectName;	
}


float CMastermindHuskEntity::GetMaxAngularVelocity() const
{
	IEntity* pEntity = GetEntity();

	return GetEntityProperty<float>(pEntity, "fMaxAngularVelocity", FALLBACK_MASTERMIND_HUSK_MAX_ANGULAR_VELOCITY);	
}


void CMastermindHuskEntity::InitActionController()
{
	IMannequin* pMannequinInterface = GetMannequinInterface();
	assert( pMannequinInterface != NULL );

	IAnimationDatabaseManager& animationDatabaseManager = pMannequinInterface->GetAnimationDatabaseManager();

	IEntity* pEntity = GetEntity();
	SmartScriptTable pScriptTable = pEntity->GetScriptTable();
	const char* controllerDefFilename = GetProperty< const char* >( pScriptTable, "ActionController", FALLBACK_MASTERMIND_HUSK_CONTROLLER_DEF );
	const SControllerDef* pControllerDef = animationDatabaseManager.LoadControllerDef( controllerDefFilename );
	if ( pControllerDef == NULL )
	{
		return;
	}


	SAFE_DELETE( m_pAnimationContext );
	m_pAnimationContext = new SAnimationContext( *pControllerDef );

	SAFE_RELEASE( m_pActionController );
	m_pActionController = pMannequinInterface->CreateActionController( pEntity, *m_pAnimationContext );
	
	const ActionScopes scopeMastermindHusk = m_pAnimationContext->controllerDef.m_scopeContexts.Find( "Char3P" );
	if (scopeMastermindHusk == TAG_ID_INVALID)
	{
		assert(false);
		return;
	}
	ICharacterInstance* pCharacterInstance = pEntity->GetCharacter( DEFAULT_MASTERMIND_HUSK_MODEL_SLOT );
	if ( pCharacterInstance == NULL )
	{
		return;
	}

	const char* animationDatabaseFilename = GetProperty< const char* >( pScriptTable, "AnimDatabase3P", FALLBACK_MASTERMIND_HUSK_ANIMATION_DATABASE );
	const IAnimationDatabase* pAnimationDatabaseMastermindHusk = animationDatabaseManager.Load( animationDatabaseFilename );
	assert( pAnimationDatabaseMastermindHusk != NULL );
	m_pActionController->SetScopeContext( scopeMastermindHusk, *pEntity, pCharacterInstance, pAnimationDatabaseMastermindHusk );

	StartFragmentByName( "Idle" );
}


void CMastermindHuskEntity::UpdateActionController( const float frameTimeSeconds )
{
	FUNCTION_PROFILER(GetISystem(), PROFILE_AI);

	if ( m_pActionController == NULL )
	{
		return;
	}

	m_pActionController->Update( frameTimeSeconds );
}


void CMastermindHuskEntity::StartFragmentByName( const char* fragmentName )
{
	assert( fragmentName != NULL );
	assert( fragmentName[ 0 ] != 0 );
	if ( m_pActionController == NULL )
	{
		return;
	}

	const FragmentID fragmentId = m_pAnimationContext->controllerDef.m_fragmentIDs.Find( fragmentName );
	IAction* pAction = new CAnimationActionMastermindHusk( fragmentId );
	m_pActionController->Queue( *pAction );
}


void CMastermindHuskEntity::InitAiRepresentation()
{
	RemoveAiRepresentation();

	IEntity* pEntity = GetEntity();
	const EntityId entityId = pEntity->GetId();

	AIObjectParams params( AIOBJECT_TARGET, NULL, entityId );
	pEntity->RegisterInAISystem( params );

	IAIObject* pAiObject = pEntity->GetAI();
	if ( pAiObject != NULL )
	{
		IFactionMap& factionMap = gEnv->pAISystem->GetFactionMap();

		const char* factionName = GetFactionName();
		const uint8 factionId = factionMap.GetFactionID( factionName );
		pAiObject->SetFactionID( factionId );
	}

	CreateRateOfDeathHelper();

	if (!RetrievePlayerAutoAimingParams(&m_PlayerAutoAimingParams))
	{
		CryLog("CMastermindHuskEntity::InitAiRepresentation: Unable to obtain player auto-aiming config!");
	}

	UpdateAiLocation();
}


void CMastermindHuskEntity::RemoveAiRepresentation()
{
	IEntity* pEntity = GetEntity();

	RemoveRateOfDeathHelper();

	AIObjectParams nullParams( 0 );
	pEntity->RegisterInAISystem( nullParams );
}


void CMastermindHuskEntity::UpdateAiLocation()
{
	IEntity* pEntity = GetEntity();
	IAIObject* pAiObject = pEntity->GetAI();
	if ( pAiObject == NULL )
	{
		return;
	}

	const Matrix34& worldTM = pEntity->GetWorldTM();

	const Vec3 aiWorldPosition = worldTM.TransformPoint( DEFAULT_MASTERMIND_HUSK_AI_OFFSET );
	const Vec3& aiWorldDirection = pEntity->GetForwardDir();

	pAiObject->SetPos( aiWorldPosition, aiWorldDirection );
}


void CMastermindHuskEntity::OnPropertyChange()
{
	const bool enteringGameMode = false;
	Reset( enteringGameMode );
}


void CMastermindHuskEntity::OnDestroyed()
{
	RemoveAiRepresentation();
}


// ============================================================================
//	Progress the targeting logic.
//
void CMastermindHuskEntity::ProgressTargeting()
{
	IEntity* visibleTarget = GetValidVisibleTarget();

	switch (m_TargetingState)
	{
	case TargetingState_None:
		if (visibleTarget != NULL)
		{
			SawTargetJustNow(visibleTarget);
		}
		break;

	case TargetingState_Visible:
		if (visibleTarget == NULL)
		{	// Target no longer directly visible.
			m_TargetingState = TargetingState_Memory;
		}
		else if (visibleTarget->GetId() != m_TargetEntityID)
		{	// Switching targets.
			SawTargetJustNow(visibleTarget);
		}
		break;

	case TargetingState_Memory:
		if (visibleTarget != NULL)
		{
			SawTargetJustNow(visibleTarget); // (We may switch targets here).			
		}
		else
		{
			const float lastSeenSinceTime = gEnv->pTimer->GetCurrTime() - m_TargetLastSeenTimeIndex;
			if (lastSeenSinceTime >= m_behaviorParams.followTargetParams.targetLostDelay)
			{	// We have lost the target!
				ResetTarget();
				m_TargetingState = TargetingState_None;
			}
		}
		break;
	}	

	if (m_TargetingState == TargetingState_Visible)
	{
		TrackLastKnowInfoOnVisibleTarget(visibleTarget);
	}
}


// ============================================================================
//	The husk just saw a (new) target.
//
//	In:		The entity (NULL is invalid!)
//
void CMastermindHuskEntity::SawTargetJustNow(IEntity* visibleEntity)
{
	assert(visibleEntity != NULL);

	SetTargetEntity(visibleEntity);

	m_TargetingState = TargetingState_Visible;

	TrackLastKnowInfoOnVisibleTarget(visibleEntity);

	// Notify the Mastermind so that he can investigate it as well if needed
	// (the Mastermind will also echo this back to the other Husks).
	Mastermind::MastermindModuleInstance* instance = GetMastermindModuleInstance();
	// Note: it is possible that the Mastermind might have died in the mean-time.
	if (instance != NULL)
	{
		const EntityId huskEntityID = GetEntityId();		
		instance->NotifySlaveHuskTargetSeen(huskEntityID, m_TargetEntityID);
	}
}


// ===========================================================================
//	Progress the pose of the Husk.
//
//	In:		The amount of time that has updated since the last time (>= 0.0f)
//			(in seconds).
//
void CMastermindHuskEntity::ProgressPose(const float frameTime)
{
	if (m_PhysicsDrivenFlag)
	{	// Changing either the position and/or rotation of the entity
		// would cancel out all the physics, so we must not touch it!
		return;
	}

	IEntity* entity = GetEntity();
	assert(entity != NULL);

	const Quat currentOrientation = entity->GetWorldRotation();

	Quat desiredOrientation;
	RetrieveDesiredOrientation(&desiredOrientation);

	Quat resultOrientation;
	RotateOrientationTo(
		m_MaxAngularVelocity, frameTime, 
		currentOrientation, desiredOrientation, &resultOrientation);
	
	if (m_MoveAwayFromCorpseAllowedFlag)
	{
		Vec3 newPos = entity->GetWorldPos() + (m_MoveAwayFromCorpseVelocity * frameTime);

		Matrix34 worldMatrix;
		worldMatrix.Set(Vec3Constants<float>::fVec3_One, resultOrientation, newPos);
		entity->SetWorldTM(worldMatrix);

		float newSpeed = m_MoveAwayFromCorpseVelocity.len() - (g_HuskExtractedFromCorpseDeceleration * frameTime);
		if (newSpeed < g_HuskExtractedFromCorpseMinVelocityThreshold)
		{
			newSpeed = g_HuskExtractedFromCorpseMinVelocityThreshold;
		}
		m_MoveAwayFromCorpseVelocity.SetLength(newSpeed);		
	}
	else
	{
		const bool positionControlledFlag = !m_KamikazeFlag;
		if (positionControlledFlag)
		{
			const Vec3& newPos = m_FormationPos;
	
			Matrix34 worldMatrix;
			worldMatrix.Set(Vec3Constants<float>::fVec3_One, resultOrientation, newPos);
			entity->SetWorldTM(worldMatrix);
		}
		else
		{
			entity->SetRotation(resultOrientation);
		}
	}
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
void CMastermindHuskEntity::RotateOrientationTo(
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
//	Initiate the kamikaze attack.
//
void CMastermindHuskEntity::InitiateKamikaze()
{
	m_KamikazeFlag = true;

	SyncDamageReductionFactor();

	DisableTrailEffect(); // (Just in case the Mastermind had it turned on).
}


MastermindHusk::OrientationMode CMastermindHuskEntity::DetermineOrientationMode() const
{
	const float now = gEnv->pTimer->GetCurrTime();

	// Always make sure that the weapon has enough time to start aiming at the
	// target if needed.
	if (ShouldWeaponLookAtTargetForExpectedFiring())
	{
		return OrientationMode_LookAtTarget;
	}

	return m_OrientationModeDesiredByMastermind;
}


// ===========================================================================
// Event: The Husk is being pulled into the formation around the Mastermind.
//
void CMastermindHuskEntity::BeingPulledIntoMastermindsFormation()
{
	// From now on we have to synchronize with the formation position that
	// the Mastermind dictates.
	m_MoveAwayFromCorpseAllowedFlag = false;
}


void CMastermindHuskEntity::InitWeapons()
{
	IItemSystem* pItemSystem = GetItemSystem();
	if ( pItemSystem == NULL )
	{
		return;
	}	

	assert( m_primaryWeaponId == 0 );

	const char* weaponClassName = NULL;
	IEntity* entity = NULL;

	weaponClassName = GetPrimaryWeaponClassName();
	entity = SpawnWeapon(weaponClassName);
	assert(entity != NULL);
	if (entity != NULL)
	{
		m_primaryWeaponId = entity->GetId();

		/* Hmm for some odd reason the weapon is not physicalized yet.
		IPhysicalEntity* physicalEntity = entity->GetPhysics();
		if (physicalEntity != NULL)
		{
			pe_simulation_params simulation;
			physicalEntity->GetParams(&simulation);
			simulation.mass = -1.0f;
			simulation.density = -1.0f;
			physicalEntity->SetParams(&simulation);

			pe_params_part colltype;
			colltype.flagsOR=geom_no_coll_response;
			colltype.flagsAND=~geom_colltype_explosion;

			physicalEntity->SetParams(&colltype);			
		}
		*/
	}

	CreateItemAttachments();
}


// ===========================================================================
//	Spawn a weapon.
//
//	In:		The weapon class name (NULL is invalid!)
//
//	Returns:	The spawned weapon or NULL if an error occurred.
//
IEntity* CMastermindHuskEntity::SpawnWeapon(const char* weaponClassName)
{
	assert(weaponClassName != NULL);

	IItemSystem* pItemSystem = GetItemSystem();
	if ( pItemSystem == NULL )
	{
		return NULL;
	}

	IEntity* pEntity = GetEntity();
	stack_string itemName = pEntity->GetName();
	itemName += ".";
	itemName += weaponClassName;

	SEntitySpawnParams entitySpawnParams;
	entitySpawnParams.sName = itemName;
	entitySpawnParams.nFlags |= ( ENTITY_FLAG_NO_PROXIMITY | ENTITY_FLAG_NEVER_NETWORK_STATIC | ENTITY_FLAG_NO_SAVE);

	IEntitySystem* pEntitySystem = GetEntitySystem();
	assert( pEntitySystem != NULL );

	IEntityClassRegistry* pEntityClassRegistry = pEntitySystem->GetClassRegistry();
	assert( pEntityClassRegistry != NULL );

	entitySpawnParams.pClass = pEntityClassRegistry->FindClass( weaponClassName );
	if ( entitySpawnParams.pClass == NULL )
	{
		assert(false);
		return NULL;
	}			

	IEntity* pItemEntity = pEntitySystem->SpawnEntity( entitySpawnParams );
	if ( pItemEntity == NULL )
	{
		assert(false);
		return NULL;
	}

	IItem* pItem = pItemSystem->GetItem(pItemEntity->GetId());
	assert( pItem != NULL );

	const EntityId ownerEntityId = pEntity->GetId();
	pItem->SetOwnerId( ownerEntityId );

	return pItemEntity;
}


void CMastermindHuskEntity::CreateItemAttachments()
{
	IEntity* pEntity = GetEntity();
	
	ICharacterInstance* pCharacterInstance = pEntity->GetCharacter(DEFAULT_MASTERMIND_HUSK_MODEL_SLOT);
	if ( pCharacterInstance == NULL )
	{
		return;
	}

	IAttachmentManager* pAttachmentManager = pCharacterInstance->GetIAttachmentManager();
	assert( pAttachmentManager != NULL );

	const char* weaponJointName = GetWeaponJointName();
	IAttachment* pPrimaryWeaponAttachment = pAttachmentManager->CreateAttachment( "PrimaryWeapon", CA_BONE, weaponJointName );
	assert( pPrimaryWeaponAttachment != NULL );

	CEntityAttachment* pPrimaryWeaponAttachmentObject = new CEntityAttachment();

	pPrimaryWeaponAttachmentObject->SetEntityId( m_primaryWeaponId );
	pPrimaryWeaponAttachment->AddBinding( pPrimaryWeaponAttachmentObject );
}


void CMastermindHuskEntity::RemoveItemAttachments()
{
	IEntity* pEntity = GetEntity();
	
	ICharacterInstance* pCharacterInstance = pEntity->GetCharacter(DEFAULT_MASTERMIND_HUSK_MODEL_SLOT);
	if ( pCharacterInstance == NULL )
	{
		return;
	}

	IAttachmentManager* pAttachmentManager = pCharacterInstance->GetIAttachmentManager();
	assert( pAttachmentManager != NULL );

	pAttachmentManager->RemoveAttachmentByName( "PrimaryWeapon" );
}


void CMastermindHuskEntity::RemoveWeapons()
{
	IItemSystem* pItemSystem = GetItemSystem();
	if ( pItemSystem == NULL )
	{
		return;
	}

	StopFirePrimaryWeapon();
	RemoveItemAttachments();

	IEntitySystem* pEntitySystem = GetEntitySystem();
	assert( pEntitySystem != NULL );

	const bool forceRemoveNow = true;
	if (m_primaryWeaponId != (EntityId)0)
	{
		pEntitySystem->RemoveEntity( m_primaryWeaponId, forceRemoveNow );
		m_primaryWeaponId = (EntityId)0;
	}
}


IWeapon* CMastermindHuskEntity::GetPrimaryWeapon() const
{
	IItemSystem* pItemSystem = GetItemSystem();
	if ( pItemSystem == NULL )
	{
		return NULL;
	}

	IItem* pItem = pItemSystem->GetItem( m_primaryWeaponId );
	if ( pItem == NULL )
	{
		return NULL;
	}

	IWeapon* pWeapon = pItem->GetIWeapon();
	return pWeapon;
}


void CMastermindHuskEntity::StartFirePrimaryWeapon()
{
	IWeapon* pWeapon = GetPrimaryWeapon();
	if ( pWeapon == NULL )
	{
		return;
	}
	pWeapon->StartFire();	
}


void CMastermindHuskEntity::StopFirePrimaryWeapon()
{
	IWeapon* pWeapon = GetPrimaryWeapon();
	if ( pWeapon == NULL )
	{
		return;
	}
	pWeapon->StopFire();	
}


void CMastermindHuskEntity::SetPrimaryWeaponFireMode(const char* fireMode)
{
	assert(fireMode != NULL);

	IWeapon* pWeapon = GetPrimaryWeapon();
	if ( pWeapon == NULL )
	{
		return;
	}

	pWeapon->SetCurrentFireMode(fireMode);
}


// ===========================================================================
//	Set the actual attack mode.
//
//	In:		The actual attack mode (AttackMode_Undefined is invalid!)
//
void CMastermindHuskEntity::SetAttackMode(MastermindHusk::AttackMode attackMode)
{
	if (m_AttackMode == attackMode)
	{
		return;
	}

	m_AttackMode = attackMode;
	switch (attackMode)
	{
	case MastermindHusk::AttackMode_Undefined:
	default:
		// We should never get here!
		assert(false);
		return;

	case MastermindHusk::AttackMode_Disabled:
		StopFirePrimaryWeapon();		
		break;

	case MastermindHusk::AttackMode_NormalRapidFire:
		SetPrimaryWeaponFireMode(MASTERMIND_HUSK_FIRE_MODE_FOR_NORMAL_RAPID_FIRE);
		StartFirePrimaryWeapon();
		break;

	case MastermindHusk::AttackMode_NormalHeavyBlast:
		SetPrimaryWeaponFireMode(MASTERMIND_HUSK_FIRE_MODE_FOR_NORMAL_HEAVY_BLAST);
		StartFirePrimaryWeapon();
		break;

	case MastermindHusk::AttackMode_AttackOverWall:
		SetPrimaryWeaponFireMode(MASTERMIND_HUSK_FIRE_MODE_FOR_ATTACK_OVER_WALL);
		StartFirePrimaryWeapon();
		break;
	}
}


// ===========================================================================
//	Query if the weapon should fire at a certain time index.
//
//	Returns:	True if the weapon should fire; otherwise false.
//
bool CMastermindHuskEntity::ShouldWeaponFireAtTime(const float timeIndex) const
{
	if (m_AttackModeDesiredByMastermind == AttackMode_Disabled)
	{
		return false;
	}
	if (m_KamikazeFlag)
	{
		return false;
	}

	const float timePassedSinceRequest = timeIndex - m_AttackModeChangeRequestedTimeIndex.GetSeconds();
	const float timePassedSinceFirstCycle = timePassedSinceRequest - m_InitialFiringDelay;
	if (timePassedSinceFirstCycle < 0.0f)
	{
		return false;
	}

	if (m_CycleFiringDuration < 0.0f)
	{	// The weapon may fire indefinitely.
		return true;
	}
	if (m_CycleFiringDelay < 0.0f)
	{	// The weapon may only fire once for a limited amount of time.
		return (timePassedSinceFirstCycle <= m_CycleFiringDuration);
	}

	const float fullCycleDuration = m_CycleFiringDuration + m_CycleFiringDelay;
	const float timeInCurrentCycle = fmod_tpl(timePassedSinceFirstCycle, fullCycleDuration);
	
	return (timeInCurrentCycle <= m_CycleFiringDuration);
}


// ===========================================================================
//	Query if the weapon will fire somewhere in the near future.
//
//	Returns:	True if the weapon will fire in the near future; otherwise
//				false.
//
bool CMastermindHuskEntity::ShouldWeaponLookAtTargetForExpectedFiring() const
{
	// Ugly way to do this for now.
	const float now = gEnv->pTimer->GetCurrTime();
	float timeOffset;
	for (timeOffset = 0.0f ; 
		 timeOffset < g_HuskRotateTowardsTargetBeforeFiringDuration ; 
		 timeOffset += g_HuskRotateTowardsTargetBeforeFiringSampleInterval)
	{
		if (ShouldWeaponFireAtTime(now + timeOffset))
		{
			return true;
		}
	}

	return false;
}


// ===========================================================================
//	Become enslaved by a Mastermind.
//
//	In:		The entity ID of the Mastermind (0 is invalid!0
//
void CMastermindHuskEntity::BecomeSlavedToMastermind(const EntityId mastermindEntityID)
{
	assert(mastermindEntityID != (EntityId)0);
	assert(!IsMastermindSlave());
	m_MastermindEntityID = mastermindEntityID;
}


// ===========================================================================
//	Resurrection role: pretend to be a corpse.
//
//	In:		The world-space transform of the actual corpse entity.
//
void CMastermindHuskEntity::PretendToBeCorpse(const Matrix34& realCorpseWorldTransform)
{
	assert(m_ResurrectionRole == ResurrectionRole_Undefined);

	m_ResurrectionRole = ResurrectionRole_Corpse;
	m_BecameLivingFlag = false;

	// Immediately inherit the pose of the corpse.
	IEntity* entity = GetEntity();
	assert(entity != NULL);
	entity->SetWorldTM(realCorpseWorldTransform);
	m_FormationPos = realCorpseWorldTransform.GetTranslation();
	m_FormationOrientation = Quat(realCorpseWorldTransform);

	m_AdditionalSpawnedHuskFromCorpseAmount = 0;

	EnableUniqueSlotRendering(DEFAULT_MASTERMIND_CORPSE_MODEL_SLOT);

	// Disable the jelly so that the Mastermind is only 'recycling' the metallic parts.
	ICharacterInstance* characterInstance = entity->GetCharacter(DEFAULT_MASTERMIND_CORPSE_MODEL_SLOT);
	if (characterInstance != NULL)
	{
		IAttachmentManager *attachmentManager = characterInstance->GetIAttachmentManager();
		if (attachmentManager != NULL)
		{
			IAttachment* attachment = attachmentManager->GetInterfaceByName("jelly_alive");
			assert(attachment != NULL);
			if (attachment != NULL)
			{
				attachment->HideAttachment(true);
				attachment->HideInRecursion(true);
				attachment->HideInShadow(true);
			}
		}
	}

	// TODO: Sometimes the first frame will be a bind-pose??!
	PlayCorpseResurrectionAnimation();

	SelectInitialState();
}


// ===========================================================================
//	Resurrection role: be an additional husk spawned from a fake corpse.
//
//	In:		The husk entity extension of the husk that is pretending to be
//			the corpse (NULL is invalid!)
//
void CMastermindHuskEntity::BeAdditionalHuskSpawnedFromCorpse(CMastermindHuskEntity *huskEntityExtension)
{
	assert(huskEntityExtension != NULL);

	assert(m_ResurrectionRole == ResurrectionRole_Undefined);

	m_ResurrectionRole = ResurrectionRole_NormalHusk;
	m_BecameLivingFlag = false;

	IEntity* entity = GetEntity();
	assert(entity != NULL);

	// Inherit the pose from the corpse.
	IEntity* corpseHuskEntity = huskEntityExtension->GetEntity();
	assert(corpseHuskEntity != NULL);
	m_FormationPos = corpseHuskEntity->GetWorldPos();
	m_FormationOrientation = corpseHuskEntity->GetWorldRotation();

	m_SpawnFromCorpseEntityID = corpseHuskEntity->GetId();

	EnableUniqueSlotRendering(DEFAULT_MASTERMIND_HUSK_MODEL_SLOT);

	// Remain hidden until the husks are actually visually spawned from the fake corpses.
	entity->Hide(true);
	
	huskEntityExtension->ReportAdditionalHuskSpawnedFromCorpse(entity->GetId());

	SelectInitialState();
}


// ===========================================================================
//	Resurrection role: an instantly spawned husk.
//
//	This should only be used for cheating or for very special scripted
//	scenarios.
//
void CMastermindHuskEntity::BeInstantlySpawnedHusk()
{
	m_ResurrectionRole = ResurrectionRole_InstantlySpawnedHusk;
	m_BecameLivingFlag = false;

	SelectInitialState();
}


// ===========================================================================
//	Resurrection role: Be a living husk.
//
//	Calling this function will activate this husk and make it behave
//	normally, irregardless of what its role in the resurrection was.
//
void CMastermindHuskEntity::BeLivingHusk()
{
	assert(m_ResurrectionRole != ResurrectionRole_Undefined);
	
	EnableUniqueSlotRendering(DEFAULT_MASTERMIND_HUSK_MODEL_SLOT);

	IEntity* entity = GetEntity();
	assert(entity != NULL);
	entity->Hide(false);

	// Move away from the corpse we were extracted from (until we are pulled
	// into the actual formation around the Mastermind).
	m_MoveAwayFromCorpseAllowedFlag = true;
	m_MoveAwayFromCorpseVelocity.SetRandomDirection();
	m_MoveAwayFromCorpseVelocity.SetLength(Random(g_HuskExtractedFromCorpseMinVelocity, g_HuskExtractedFromCorpseMaxVelocity));	
	if (m_MoveAwayFromCorpseVelocity.y < g_HuskExtractedFromCorpseMaxDownwardsVelocity)
	{
		m_MoveAwayFromCorpseVelocity.y = g_HuskExtractedFromCorpseMaxDownwardsVelocity;
	}

	m_BecameLivingFlag = true;

	ForcedBehaviorState(ForcedBehaviorState_Activate);
}


// ===========================================================================
//	Report that an additional husk will be visually spawned from this fake
//	corpse.
//
//	In:		The ID of the husk entity that will visually spawn from this corpse
//			(0 is invalid!)
//
void CMastermindHuskEntity::ReportAdditionalHuskSpawnedFromCorpse(const EntityId entityID)
{
	assert(entityID != (EntityId)0);

	assert(m_ResurrectionRole == ResurrectionRole_Corpse);

	m_AdditionalSpawnedHuskFromCorpseAmount++;
}


// ===========================================================================
//	Query if this husk is spawned from a corpse.
//
//	In:		The ID of the husk entity that is pretending to be a corpse (0
//			will abort!)
//
//	Returns:	True if this husk will be 'visually' spawned from the corpse;
//				otherwise false.
//
bool CMastermindHuskEntity::IsSpawnedFromCorpseEntity(const EntityId corpseEntityID) const
{
	if (corpseEntityID == (EntityId)0)
	{
		return false;
	}

	return (m_SpawnFromCorpseEntityID == corpseEntityID);
}


// ===========================================================================
//	Enable/disable spawning.
//
//	While the husk is spawning it will be acting out a role in the resurrection
//	sequence and only be 'visible' (it will not participate in any collision).
//
//	In:		True if spawning; otherwise false.
//
void CMastermindHuskEntity::SetSpawning(const bool spawningFlag)
{
	m_SpawningFlag = spawningFlag;
}


// ===========================================================================
//	Set the orientation mode.
//
//	The Mastermind will call this function to tell us what kind of attack mode
//	it desires (depending on the state of the Husk, it might decide to overrule
//	the request).
//
//	In:		The desired orientation mode (OrientationMode_Undefined is invalid!)
//
void CMastermindHuskEntity::SetDesiredOrientationMode(MastermindHusk::OrientationMode orientationMode)
{
	assert(orientationMode != MastermindHusk::OrientationMode_Undefined);
	m_OrientationModeDesiredByMastermind = orientationMode;
}


// ===========================================================================
//	Set the desired attack mode.
//
//	The Mastermind will call this function to tell us what kind of attack mode
//	it desires (depending on the state of the Husk, it might decide to overrule
//	the request).
//
//	In:		The desired attack mode (AttackMode_Undefined is invalid!)
//			AttackMode::AttackMode_Disallowed then subsequent parameters will 
//			be ignored.
//	In:		The initial firing delay (>= 0.0f) (in seconds).
//	In:		The firing duration for each cycle (in seconds) (if -1.0f then 
//			indefinitely).
//	In:		The firing delay before the next cycle (in seconds) (if -1.0f then 
//			the weapon will	only fire once and then remain disabled).
//
void CMastermindHuskEntity::SetDesiredAttackMode(
	MastermindHusk::AttackMode desiredAttackMode,
	const float initialFiringDelay /* = 0.0f */,
	const float cycleFiringDuration /* = -1.0f */,
	const float cycleFiringDelay /* = -1.0f */)
{
	assert(desiredAttackMode != MastermindHusk::AttackMode_Undefined);
	m_AttackModeDesiredByMastermind = desiredAttackMode;

	m_AttackModeChangeRequestedTimeIndex = gEnv->pTimer->GetCurrTime();
	if (desiredAttackMode != MastermindHusk::AttackMode_Disabled)
	{
		m_InitialFiringDelay = initialFiringDelay;		
		m_CycleFiringDuration = cycleFiringDuration;
		m_CycleFiringDelay = cycleFiringDelay;
	}
	else
	{
		m_InitialFiringDelay = 0.0f;
		m_CycleFiringDelay = 0.0f;
		m_CycleFiringDuration = -1.0f;
	}
}


// ===========================================================================
//	Send husk entity into a kamikaze attack.
//
//	The Mastermind orders this Husk to go into a kamikaze attack.
//
void CMastermindHuskEntity::SendIntoKamikaze()
{
	if (!m_KamikazeFlag)
	{
		ForcedBehaviorState(ForcedBehaviorState_Kamikaze);
	}
}


// ===========================================================================
//	Mastermind forced the Husk to self-destruct.
//
void CMastermindHuskEntity::ForcedSelfDestruct()
{
	if (!m_KamikazeFlag && !IsDead())
	{
		ForcedBehaviorState(ForcedBehaviorState_Explode);
	}

	// Make sure we already immediately unregister from the Mastermind
	// because it might be dying for example.
	UnslaveFromMastermind();
}


// ===========================================================================
//	Set the damage reduction factor that is granted by the Mastermind.
//
//	In:		The damage reduction factor (in the range of [0.0f .. 1.0f],
//			with 0.0f = full reduction).
//
void CMastermindHuskEntity::SetDamageReductionFactorFromMastermind(const float damageReductionFactor)
{
	m_MastermindGrantedDamageReductionFactor = damageReductionFactor;
	SyncDamageReductionFactor();
}


// ===========================================================================
//	The Mastermind reports a new formation pose.
//
//	In:		The new position (in world-space).
//	In:		The new orientation (in world-space).
//
void CMastermindHuskEntity::FormationPoseUpdated(const Vec3& newPos, const Quat& newOrientation)
{
	m_FormationPos = newPos;
	m_FormationOrientation = newOrientation;
}


// ===========================================================================
//	The Mastermind reports a new formation position.
//
//	In:		The new position (in world-space).
//
void CMastermindHuskEntity::FormationPosUpdated(const Vec3& newPos)
{
	m_FormationPos = newPos;	
}


void CMastermindHuskEntity::AnimationPosesUpdated(const Mastermind::MasterminInstanceAnimationHuskJointPoses* aniJointPoses)
{
	if (aniJointPoses != NULL)
	{
		m_SuggestedAnimationJointPoses = *aniJointPoses;
		m_SuggestedAnimationJointPosesValidFlag = true;
	}
	else
	{
		m_SuggestedAnimationJointPoses.SetIdentity();
		m_SuggestedAnimationJointPosesValidFlag = false;
	}
}

// ===========================================================================
//	Notification: an other husk saw a target.
//
//	In:		The entity ID of the Husk that spotted the target (0 is invalid!)
//	In:		The entity ID of the target that was spotted (0 is invalid!)
//	In:		The position where the target entity was seen at (in world-space).
//
void CMastermindHuskEntity::OtherHuskSawTarget(
	const EntityId spotterHuskEntityID, const EntityId seenEntityID, 
	const Vec3& seenEntityPos)
{
	if (spotterHuskEntityID == GetEntityId())
	{	// Make sure we can never end up in cascade!
		assert(false);
		return;
	}

	IEntity* seenEntity = gEnv->pEntitySystem->GetEntity(seenEntityID);
	if (seenEntity == NULL)
	{
		assert(false);
		return;
	}

	switch (m_TargetingState)
	{
	case TargetingState_None:
		// Just pretend we also saw the target at the last seen position so
		// that the Husk will turn towards it.
		SetTargetEntity(seenEntity);
		m_LastKnownTargetPos = seenEntityPos;		
		break;

	case TargetingState_Visible:
		// Just stay focused on the target we have.
		break;

	case TargetingState_Memory:
		if (m_TargetEntityID == seenEntityID)
		{
			m_LastKnownTargetPos = seenEntityPos;
		}
		// Else keep on looking at the current target.
		break;

	default:
		// We should never get here!
		assert(false);
		return;
	}
}


// ===========================================================================
//	The Mastermind request that trail effects are displayed.
//
void CMastermindHuskEntity::RequestEnableTrailEffect()
{
	if (!m_KamikazeFlag)
	{
		EnableTrailEffect();
	}
}


// ===========================================================================
//	The Mastermind request that trail effects are not displayed.
//
void CMastermindHuskEntity::RequestDisableTrailEffect()
{
	if (!m_KamikazeFlag)
	{
		DisableTrailEffect();
	}
}


void CMastermindHuskEntity::RequestEnableRecieveCombatEnergyEffect()
{
	if (!m_KamikazeFlag)
	{
		EnableRecieveCombatEnergyEffect();
	}
}


void CMastermindHuskEntity::RequestDisableRecieveCombatEnergyEffect()
{
	if (!m_KamikazeFlag)
	{
		DisableRecieveCombatEnergyEffect();
	}
}


// ===========================================================================
//	Query if the Husk is performing any kind of combat soon.
//
//	Returns:	True if the Husk is performing combat now or is preparing to; 
//				otherwise false.
//
bool CMastermindHuskEntity::IsPerformingCombatActionNowOrSoon() const
{
	if (IsDead())
	{
		return false;
	}

	if (!IsPerformingCombatAction() &&
		!ShouldWeaponLookAtTargetForExpectedFiring())
	{
		return false;
	}

	return true;
}


// ===========================================================================
//	Query if the Husk is performing any kind of combat.
//
//	Returns:	True if the Husk is performing combat; otherwise false.
//
bool CMastermindHuskEntity::IsPerformingCombatAction() const
{
	if (m_SpawningFlag)
	{
		return false;
	}

	if (IsDead())
	{
		return false;
	}

	switch (m_AttackMode)
	{
	case AttackMode_Undefined:
	case AttackMode_Disabled:
		break;

	case AttackMode_NormalRapidFire:
	case AttackMode_NormalHeavyBlast:
	case AttackMode_AttackOverWall:
		return true;

	default:
		// We should not get here!
		assert(false);
		return false;
	}

	if (m_KamikazeFlag)
	{	// Once we are launched into physics, then consider the husk to be not in combat so that 
		// no energizing effects will be rendered towards it.
		if (!m_PhysicsDrivenFlag)
		{
			return true;
		}
	}

	return false;
}


// ============================================================================
//	Retrieve the pivot position where to spawn resurrection related effects
//	on an entity.
//
//	In:		The entity ID (an invalid one will abort!)
//	Out:	Return-value: the pivot position in world-space (NULL is invalid!)
//
//	Returns:	True if  apivot was returned; otherwise false.
//	
bool CMastermindHuskEntity::RetrieveResurrectionEffectPivotOnEntity(Vec3* pivotWorldPos) const
{
	IEntity* entity = GetEntity();
	IF_UNLIKELY (entity == NULL)
	{
		assert(false);
		return false;
	}

	if (m_BecameLivingFlag)
	{
		*pivotWorldPos = entity->GetWorldPos();
	}
	else
	{
		ICharacterInstance* characterInstance = entity->GetCharacter(DEFAULT_MASTERMIND_CORPSE_MODEL_SLOT);
		IF_UNLIKELY (characterInstance == NULL)
		{
			return false;
		}
		IDefaultSkeleton& rIDefaultSkeleton = characterInstance->GetIDefaultSkeleton();
		ISkeletonPose* skeletonPose = characterInstance->GetISkeletonPose();
		IF_UNLIKELY (skeletonPose == NULL)
		{
			return false;
		}

		const Matrix34& worldMatrix = entity->GetWorldTM();
		
		const int16 jointID = rIDefaultSkeleton.GetJointIDByName(g_HuskEntityResurrectionPivotJointName);
		IF_UNLIKELY (jointID < 0)
		{
			CryLog("CMastermindHuskEntity::RetrieveResurrectionEffectPivotOnEntity(): Unable to find joint '%s'.", g_HuskEntityResurrectionPivotJointName);
			return false;
		}
		const QuatT& bonePose = skeletonPose->GetAbsJointByID(jointID);
		IF_UNLIKELY (!bonePose.IsValid())
		{
			return false;
		}

		*pivotWorldPos = worldMatrix.TransformPoint(bonePose.t);
	}
	return true;
}


// ===========================================================================
//	Self-destruct and remove the entity from the world.
//
//	Note: this function will remove the entity immediately so that we can
//	safely unwind the stack.
//
void CMastermindHuskEntity::SelfDestruct()
{
	RemoveFromTacticalManager();
	DisablePlayerAutoAiming();

	UnslaveFromMastermind();

	// Immediately hide the entity and then kill it at a safe moment.
	IEntity* entity = GetEntity();
	assert(entity != NULL);
	if (entity != NULL)
	{
		entity->Hide(true);		
		g_pGame->QueueDeferredKill(entity->GetId());
	}
}


// ============================================================================
//	Create a large kamikaze explosion.
//
void CMastermindHuskEntity::CreateKamikazeExplosion()
{
	CallScript("CreateKamikazeExplosion");
}


// ===========================================================================
//	Progress the attack mode as desired by the Mastermind.
//
void CMastermindHuskEntity::ProgressDesiredAttackMode()
{
	const float now = gEnv->pTimer->GetCurrTime();
	if (ShouldWeaponFireAtTime(now))
	{	
		SetAttackMode(m_AttackModeDesiredByMastermind);
	}
	else
	{
		SetAttackMode(AttackMode_Disabled);	
	}
}


// ===========================================================================
//	Set the actual orientation mode.
//
//	In:		The actual orientation mode (OrientationMode_Undefined is invalid!)
//
void CMastermindHuskEntity::SetOrientationMode(MastermindHusk::OrientationMode orientationMode)
{
	assert(orientationMode != MastermindHusk::OrientationMode_Undefined);
	m_OrientationMode = orientationMode;
}


// ============================================================================
//	Select the desired orientation mode (if needed).
//
void CMastermindHuskEntity::SyncWithDesiredOrientationMode()
{
	const MastermindHusk::OrientationMode newOrientationMode = DetermineOrientationMode();
	if (newOrientationMode != m_OrientationMode)
	{
		SetOrientationMode(newOrientationMode);
	}
}


void CMastermindHuskEntity::HandleHit( const HitInfo* pHit )
{
	CRY_ASSERT( pHit );

	const float damage = pHit->damage;
	const float oldHealth = GetHealth();

	SetHealth( oldHealth - damage );
	const float newHealth = GetHealth();

	UpdateBodyDestructionHit( *pHit, oldHealth, newHealth );

	// Work-around: The body damage system uses attachments to spawn effects. For some reason
	// this will not spawn the death effect (probably because the entity instance is
	// instantly removed afterwards).
	const bool diedFlag = ((oldHealth > 0.0f) && (newHealth <= 0.0f));
	if (diedFlag)
	{
		IEntity* entity = GetEntity();
		if (entity != NULL)
		{
			const char* deathEffectName = GetDeathEffectName();
			if (deathEffectName != NULL)
			{
				EntityEffects::SpawnParticleFX(deathEffectName, EntityEffects::SEffectSpawnParams(entity->GetWorldPos()));
			}
		}
	}
}


// ===========================================================================
//	Set the entity we are targeting (to fire at).
//
//	In:		The target entity (NULL will reset).
//
void CMastermindHuskEntity::SetTargetEntity( IEntity* pTarget )
{
	if (pTarget != NULL)
	{
		m_TargetEntityID = pTarget->GetId();		
	}
	else
	{
		m_TargetEntityID = (EntityId)0;
	}		
}


// ===========================================================================
//	Get the current target entity we are tracking.
//
//	Returns:	The entity or NULL if there is none.
//
IEntity* CMastermindHuskEntity::GetTargetEntity() const
{
	IEntitySystem* pEntitySystem = GetEntitySystem();
	assert( pEntitySystem != NULL );

	IEntity* pEntity = pEntitySystem->GetEntity( m_TargetEntityID );
	return pEntity;
}


// ===========================================================================
//	Query if we have the last known position of a target.
//
//	Returns:	True if we have a position; otherwise false.
//
bool CMastermindHuskEntity::HasLastKnownTargetPos() const
{
	return (m_TargetEntityID != (EntityId)0);
}


// ===========================================================================
//	Get the last known position of the target we are following.
//
//	Returns:	The last known position in world-space.
//
const Vec3& CMastermindHuskEntity::GetLastKnownTargetPos() const
{
	assert(HasLastKnownTargetPos());
	return m_LastKnownTargetPos;
}


// ===========================================================================
//	Track the last known information on our visible target.
//
//	In:		The visible entity (NULL will target the target entity). This
//			parameter is only there for a speed-up so we don't need to
//			convert the entity ID again.
//
void CMastermindHuskEntity::TrackLastKnowInfoOnVisibleTarget(const IEntity* visibleEntity /* = NULL */)
{
	m_TargetLastSeenTimeIndex = gEnv->pTimer->GetCurrTime();

	AABB box;
	if (visibleEntity != NULL)
	{
		visibleEntity->GetWorldBounds(box);
	}
	else
	{
		assert( (visibleEntity != NULL) ? (visibleEntity->GetId() == m_TargetEntityID) : true);

		IEntity* entity = gEnv->pEntitySystem->GetEntity(m_TargetEntityID);
		assert(entity != NULL);
		entity->GetWorldBounds(box);
	}	
	m_LastKnownTargetPos = box.GetCenter();		
}



void CMastermindHuskEntity::ResetTarget()
{
	SetTargetEntity( NULL );	
	m_LastKnownTargetPos = Vec3(ZERO);
}


bool CMastermindHuskEntity::IsEntityCloaked( IEntity* pTargetEntity ) const
{
	if ( pTargetEntity == NULL )
	{
		return false;
	}

	IAIObject* pTargetAiObject = pTargetEntity->GetAI();
	if ( pTargetAiObject == NULL )
	{
		return false;
	}

	IAIActor* pTargetAiActor = pTargetAiObject->CastToIAIActor();
	if ( pTargetAiActor == NULL )
	{
		return false;
	}

	IEntity* pEntity = GetEntity();
	const Vec3 worldPosition = pEntity->GetWorldPos();

	const bool checkCloak = true;
	const bool isCloaked = pTargetAiActor->IsInvisibleFrom( worldPosition, checkCloak );

	return isCloaked;
}


bool CMastermindHuskEntity::ShouldIgnoreAi( IAIObject* pAiObject ) const
{
#ifndef _RELEASE
	assert( gEnv->pConsole != NULL );

	if ( pAiObject == NULL )
		return false;

	static ICVar* s_pIgnorePlayer = gEnv->pConsole->GetCVar( "ai_IgnorePlayer" );
	if ( s_pIgnorePlayer == NULL )
	{
		return false;
	}

	const bool ignorePlayer = ( s_pIgnorePlayer->GetIVal() != 0 );
	const unsigned short aiType = pAiObject->GetAIType();
	const bool isAiPlayer = ( aiType == AIOBJECT_PLAYER );

	const bool shouldIgnoreAi = ( isAiPlayer && ignorePlayer );
	return shouldIgnoreAi;
#else
	return false;
#endif
}


bool CMastermindHuskEntity::IsEntityHostile( IEntity* pTargetEntity ) const
{
	if ( pTargetEntity == NULL )
	{
		return false;
	}

	IEntity* pEntity = GetEntity();

	bool isAlive = true;
	bool isHostileAi = false;
	IAIObject* pAiObject = pEntity->GetAI();
	IAIObject* pTargetAiObject = pTargetEntity->GetAI();
	if ( pAiObject != NULL && pTargetAiObject != NULL )
	{
		const uint8 factionId = pAiObject->GetFactionID();
		const uint8 targetFactionId = pTargetAiObject->GetFactionID();

		const IFactionMap& factionMap = gEnv->pAISystem->GetFactionMap();
		const IFactionMap::ReactionType reactionType = factionMap.GetReaction( factionId, targetFactionId );
		isHostileAi = ( reactionType == IFactionMap::Hostile );
	}

	isHostileAi &= ! ShouldIgnoreAi( pTargetAiObject );

	return isHostileAi;
}


void CMastermindHuskEntity::CreateRateOfDeathHelper()
{
	RemoveRateOfDeathHelper();

	IEntity* pEntity = GetEntity();
	const IAIObject* pAiObject = pEntity->GetAI();
	if ( pAiObject )
	{
		m_RateOfDeathHelper.reset( new CRateOfDeath_MastermindHusk( pAiObject ) );

		SmartScriptTable pRateOfDeathTable = GetRateOfDeathPropertiesTable( pEntity );
		m_RateOfDeathHelper->Init( pRateOfDeathTable );
	}
}


void CMastermindHuskEntity::RemoveRateOfDeathHelper()
{
	m_RateOfDeathHelper.reset();
}


void CMastermindHuskEntity::UpdateRateOfDeathHelper( const float frameTimeSeconds )
{
	if ( m_RateOfDeathHelper.get() )
	{
		IEntity* pTargetEntity = GetValidVisibleTarget();
		m_RateOfDeathHelper->SetTarget( pTargetEntity );

		m_RateOfDeathHelper->Update( frameTimeSeconds );
	}
}


Vec3 CMastermindHuskEntity::GetRateOfDeathTargetOffset() const
{
	if ( m_RateOfDeathHelper.get() )
	{
		return m_RateOfDeathHelper->GetTargetOffset();
	}
	else
	{
		return Vec3( 0, 0, 0 );
	}
}


IEntity* CMastermindHuskEntity::GetValidVisibleTarget() const
{
	IEntitySystem* pEntitySystem = GetEntitySystem();
	assert( pEntitySystem != NULL );

	IEntity* pValidVisibleTarget = pEntitySystem->GetEntity( m_validVisbleTargetEntityId );
	return pValidVisibleTarget;
}


void CMastermindHuskEntity::AddVisibleTarget( const EntityId targetEntityId )
{
	TrackedTargetsList::iterator it = std::find( m_trackedTargets.begin(), m_trackedTargets.end(), targetEntityId );
	const bool entryFound = ( it != m_trackedTargets.end() );
	if ( entryFound )
	{
		STrackedTarget& trackedTarget = *it;
		trackedTarget.referenceCount++;
	}
	else
	{
		m_trackedTargets.push_back( STrackedTarget( targetEntityId ) );
	}
}


void CMastermindHuskEntity::RemoveVisibleTarget( const EntityId targetEntityId )
{
	TrackedTargetsList::iterator it = std::find( m_trackedTargets.begin(), m_trackedTargets.end(), targetEntityId );
	const bool entryFound = ( it != m_trackedTargets.end() );
	if ( ! entryFound )
	{
		return;
	}

	STrackedTarget& trackedTarget = *it;
	trackedTarget.referenceCount--;
	if ( trackedTarget.referenceCount == 0 )
	{
		m_trackedTargets.erase( it );
	}
}


void CMastermindHuskEntity::UpdateVisibleTargets()
{
	IEntitySystem* pEntitySystem = GetEntitySystem();
	assert( pEntitySystem != NULL );

	m_validVisbleTargetEntityId = 0;
	for ( size_t i = 0; i < m_trackedTargets.size(); ++i )
	{
		STrackedTarget& trackedTarget = m_trackedTargets[ i ];

		IEntity* pEntity = pEntitySystem->GetEntity( trackedTarget.entityId );

		const bool isEntityHostile = IsEntityHostile( pEntity );
		const bool isEntityCloaked = IsEntityCloaked( pEntity );

		trackedTarget.valid = ( isEntityHostile && ( ! isEntityCloaked ) );

		if ( m_validVisbleTargetEntityId == 0 && trackedTarget.valid )
		{
			m_validVisbleTargetEntityId = trackedTarget.entityId;
		}
	}
}


void CMastermindHuskEntity::ClearVisibleTargets()
{
	m_trackedTargets.clear();
}


// ===========================================================================
//	Select the initial state.
//
void CMastermindHuskEntity::SelectInitialState()
{
	ForcedBehaviorState(MastermindHusk::ForcedBehaviorState_Spawning);
}


void CMastermindHuskEntity::UpdateStateMachine( const float frameTimeSeconds )
{
	FUNCTION_PROFILER(GetISystem(), PROFILE_AI);

	const bool debugStateMachine = false;
	StateMachineUpdateBehaviour( frameTimeSeconds, debugStateMachine );
}


void CMastermindHuskEntity::ResetVision()
{
	IEntity* pEntity = GetEntity();

	SmartScriptTable pVisionPropertiesTable = GetVisionPropertiesTable( pEntity );

	IVisionMap* pVisionMap = gEnv->pAISystem->GetVisionMap();
	assert( pVisionMap != NULL );

	RemoveVision();

	{
		stack_string radarVisionIdName = pEntity->GetName();
		radarVisionIdName += ".RadarVisionId";
		m_radarVisionId = pVisionMap->CreateVisionID( radarVisionIdName );

		m_visionRadarOffset = GetProperty< float >( pVisionPropertiesTable, "fRadarVerticalOffset", FALLBACK_MASTERMIND_HUSK_RADAR_VERTICAL_OFFSET );

		const float radarFovDegrees = GetProperty< float >( pVisionPropertiesTable, "fRadarFov", FALLBACK_MASTERMIND_HUSK_RADAR_FOV_DEGREES );

		ObserverParams radarObserverParams;
		InitObserverParams( radarObserverParams, radarFovDegrees );
		radarObserverParams.eyePosition = CalculateRadarVisionWorldPosition();
		radarObserverParams.eyeDirection = pEntity->GetForwardDir();
		radarObserverParams.sightRange = GetProperty< float >( pVisionPropertiesTable, "fRadarRange", FALLBACK_MASTERMIND_HUSK_RADAR_RANGE );

		pVisionMap->RegisterObserver( m_radarVisionId, radarObserverParams );
	}

	{
		stack_string eyeVisionIdName = pEntity->GetName();
		eyeVisionIdName += ".EyeVisionId";
		m_eyeVisionId = pVisionMap->CreateVisionID( eyeVisionIdName );

		const char* eyeJointName = GetProperty< const char* >( pVisionPropertiesTable, "EyeJointName", FALLBACK_MASTERMIND_HUSK_EYE_JOINT_NAME );
		m_eyeJointId = GetJointIdByName( eyeJointName );

		const float eyeFovDegrees = GetProperty< float >( pVisionPropertiesTable, "fEyeFov", FALLBACK_MASTERMIND_HUSK_EYE_FOV_DEGREES );
	
		ObserverParams eyeObserverParams;
		InitObserverParams( eyeObserverParams, eyeFovDegrees );
		eyeObserverParams.eyePosition = CalculateEyeVisionWorldPosition();
		eyeObserverParams.eyeDirection = CalculateEyeVisionWorldDirection();
		eyeObserverParams.sightRange =GetProperty< float >( pVisionPropertiesTable, "fEyeRange", FALLBACK_MASTERMIND_HUSK_EYE_RANGE );
		
		pVisionMap->RegisterObserver( m_eyeVisionId, eyeObserverParams );
	}
}


void CMastermindHuskEntity::RemoveVision()
{
	IVisionMap* pVisionMap = gEnv->pAISystem->GetVisionMap();
	assert( pVisionMap != NULL );

	pVisionMap->UnregisterObserver( m_radarVisionId );
	m_radarVisionId = VisionID();

	pVisionMap->UnregisterObserver( m_eyeVisionId );
	m_eyeVisionId = VisionID();

	ClearVisibleTargets();
}


void CMastermindHuskEntity::UpdateVision()
{
	FUNCTION_PROFILER(GetISystem(), PROFILE_AI);

	UpdateVisionFaction();

	if ( 0 <= m_eyeJointId )
	{
		UpdateEyeVisionLocation();
	}

	UpdateVisibleTargets();
}


void CMastermindHuskEntity::UpdateRadarVisionLocation()
{
	IEntity* pEntity = GetEntity();

	ObserverParams observerParams;
	observerParams.eyePosition = CalculateRadarVisionWorldPosition();
	observerParams.eyeDirection = pEntity->GetForwardDir();

	IVisionMap* pVisionMap = gEnv->pAISystem->GetVisionMap();
	assert( pVisionMap != NULL );

	pVisionMap->ObserverChanged( m_radarVisionId, observerParams, eChangedPosition | eChangedOrientation );
}


void CMastermindHuskEntity::UpdateEyeVisionLocation()
{
	ObserverParams observerParams;
	observerParams.eyePosition = CalculateEyeVisionWorldPosition();
	observerParams.eyeDirection = CalculateEyeVisionWorldDirection();

	IVisionMap* pVisionMap = gEnv->pAISystem->GetVisionMap();
	assert( pVisionMap != NULL );

	pVisionMap->ObserverChanged( m_eyeVisionId, observerParams, eChangedPosition | eChangedOrientation );
}


void CMastermindHuskEntity::UpdateVisionFaction()
{
	IEntity* pEntity = GetEntity();

	IAIObject* pAiObject = pEntity->GetAI();
	if ( pAiObject == NULL )
	{
		return;
	}

	ObserverParams observerParams;
	const uint8 factionId = pAiObject->GetFactionID();
	observerParams.factionsToObserveMask = ~0ul ^ ( 1 << factionId );

	IVisionMap* pVisionMap = gEnv->pAISystem->GetVisionMap();
	assert( pVisionMap != NULL );

	{
		const ObserverParams* pEyeObserverParams = pVisionMap->GetObserverParams( m_eyeVisionId );
		if ( pEyeObserverParams != NULL )
		{
			if ( pEyeObserverParams->typesToObserveMask != observerParams.typesToObserveMask )
			{
				pVisionMap->ObserverChanged( m_eyeVisionId, observerParams, eChangedFaction );
			}
		}
	}

	{
		const ObserverParams* pRadarObserverParams = pVisionMap->GetObserverParams( m_radarVisionId );
		if ( pRadarObserverParams != NULL )
		{
			if ( pRadarObserverParams->factionsToObserveMask != observerParams.factionsToObserveMask )
			{
				pVisionMap->ObserverChanged( m_radarVisionId, observerParams, eChangedFaction );
			}
		}
	}
}


void CMastermindHuskEntity::InitObserverParams( ObserverParams& observerParamsOut, const float fovDegrees )
{
	IEntity* pEntity = GetEntity();

	IAIObject* pAiObject = pEntity->GetAI();
	assert( pAiObject!= NULL );

	observerParamsOut.callback = functor( *this, &CMastermindHuskEntity::VisionChanged );

	observerParamsOut.entityId = pEntity->GetId();

	const uint8 factionId = pAiObject->GetFactionID();
	observerParamsOut.factionsToObserveMask = ~0ul ^ ( 1 << factionId );

	const float fovCos = cosf( DEG2RAD( fovDegrees ) );
	observerParamsOut.fovCos = fovCos;
	observerParamsOut.typeMask = Player | AliveAgent | General;
	observerParamsOut.skipList[ 0 ] = pEntity->GetPhysics();
	observerParamsOut.skipListSize = 1;
}


void CMastermindHuskEntity::VisionChanged( const VisionID& observerID, const ObserverParams& observerParams, const VisionID& observableID, const ObservableParams& observableParams, bool visible )
{
	IVisionMap* pVisionMap = gEnv->pAISystem->GetVisionMap();
	assert( pVisionMap != NULL );

	if ( visible )
	{
		AddVisibleTarget( observableParams.entityId );
	}
	else
	{
		RemoveVisibleTarget( observableParams.entityId );
	}
}



Vec3 CMastermindHuskEntity::CalculateRadarVisionWorldPosition() const
{
	const IEntity* pEntity = GetEntity();
	const Matrix34& worldTM = pEntity->GetWorldTM();

	const Vec3 entityWorldUp = worldTM.GetColumn2();
	const Vec3 entityWorldPosition = pEntity->GetWorldPos();

	const Vec3 radarWorldPosition = entityWorldPosition + ( m_visionRadarOffset * entityWorldUp );
	return radarWorldPosition;
}


Vec3 CMastermindHuskEntity::CalculateEyeVisionWorldPosition() const
{
	if ( m_eyeJointId < 0 )
	{
		return CalculateRadarVisionWorldPosition();
	}

	IEntity* pEntity = GetEntity();
	ICharacterInstance* pCharacterInstance = pEntity->GetCharacter( DEFAULT_MASTERMIND_HUSK_MODEL_SLOT );
	assert( pCharacterInstance != NULL );

	ISkeletonPose* pSkeletonPose = pCharacterInstance->GetISkeletonPose();
	assert( pSkeletonPose != NULL );

	const Matrix34& worldTM = pEntity->GetWorldTM();
	const QuatT& eyeJointAbsoluteModelLocation = pSkeletonPose->GetAbsJointByID( m_eyeJointId );

	const Vec3 eyeWorldPosition = worldTM * eyeJointAbsoluteModelLocation.t;
	return eyeWorldPosition;
}


Vec3 CMastermindHuskEntity::CalculateEyeVisionWorldDirection() const
{
	if ( m_eyeJointId < 0 )
	{
		IEntity* pEntity = GetEntity();
		const Vec3& entityWorldDirection = pEntity->GetForwardDir();
		return entityWorldDirection;
	}

	IEntity* pEntity = GetEntity();
	ICharacterInstance* pCharacterInstance = pEntity->GetCharacter( DEFAULT_MASTERMIND_HUSK_MODEL_SLOT );
	assert( pCharacterInstance != NULL );

	ISkeletonPose* pSkeletonPose = pCharacterInstance->GetISkeletonPose();
	assert( pSkeletonPose != NULL );

	const Matrix34& worldTM = pEntity->GetWorldTM();
	const QuatT& eyeJointAbsPos = pSkeletonPose->GetAbsJointByID( m_eyeJointId );

	const Matrix34 eyeWorldOrientation = worldTM * Matrix34( eyeJointAbsPos.q );
	const Vec3 eyeWorldDirection = eyeWorldOrientation.GetColumn1();
	return eyeWorldDirection;
}


void CMastermindHuskEntity::SetObservable( const bool observable )
{
	IEntity* pEntity = GetEntity();
	IAIObject* pAiObject = pEntity->GetAI();
	if ( pAiObject == NULL )
	{
		return;
	}

	pAiObject->SetObservable( observable );
}


// ===========================================================================
//	Retrieve the desired orientation.
//
//	Out:		The desired orientation (NULL is invalid!)
//
void CMastermindHuskEntity::RetrieveDesiredOrientation(Quat* desiredOrientation) const
{
	assert(desiredOrientation != NULL);

	switch (m_OrientationMode)
	{
	case MastermindHusk::OrientationMode_Undefined:
	default:
		break;

	case MastermindHusk::OrientationMode_LookAtTarget:
		if (RetrieveLookAtTargetOrientation(desiredOrientation))
		{
			return;
		}
		if (RetrieveFormationOrientation(desiredOrientation))
		{
			return;
		}
		break;

	case MastermindHusk::OrientationMode_MastermindJoint:
		if (RetrieveFormationOrientation(desiredOrientation))
		{
			return;
		}
		break;

	case MastermindHusk::OrientationMode_KamikazeDirection:
		if (!m_KamikazeDirNormal.IsZero())
		{
			*desiredOrientation = Quat::CreateRotationVDir(m_KamikazeDirNormal);
		}
		else
		{
			*desiredOrientation = GetEntity()->GetWorldRotation();
		}
		return;
	}

	// We should never get here!
	assert(false);
	desiredOrientation->SetIdentity();
}


// ===========================================================================
//	Retrieve the look-at-target orientation.
//
//	Out:		The orientation (NULL is invalid!)
//
//	Returns:	True if an orientation was returned; otherwise false.
//
bool CMastermindHuskEntity::RetrieveLookAtTargetOrientation(Quat* orientation) const
{
	assert(orientation != NULL);

	if (HasLastKnownTargetPos())
	{
		// Our aim will be slightly off due to the rate-of-death system.
		Vec3 lookAtPos = GetLastKnownTargetPos();
		if (m_RateOfDeathHelper.get() != NULL)
		{
			lookAtPos += m_RateOfDeathHelper->GetTargetOffset();
		}		
		CreateLookAtQuaternion(lookAtPos, orientation);
		return true;
	}

	return false;
}


// ===========================================================================
//	Retrieve the formation orientation.
//
//	This function will obtain the world-space orientation of the Mastermind
//	joint to which this Husk is assigned.
//
//	Out:		The orientation (NULL is invalid!)
//
//	Returns:	True if an orientation was returned; otherwise false.
//
bool CMastermindHuskEntity::RetrieveFormationOrientation(Quat* orientation) const
{
	*orientation = m_FormationOrientation;
	return true;
}


// ===========================================================================
//	Create a look-at quaternion.
//
//	In:		The look at position in world-space.
//	Out:	The resulting look-at quaternion.
//
void CMastermindHuskEntity::CreateLookAtQuaternion(const Vec3& lookAtWorldPos, Quat* lookAtQuat) const
{
	assert(lookAtQuat != NULL);

	if (!CreateLookAtQuaternionHelper(lookAtWorldPos, lookAtQuat))
	{
		*lookAtQuat = m_LastValidLookAtQuat;
	}
}


// ===========================================================================
//	Helper: Create a look-at quaternion.
//
//	In:		The look at position in world-space.
//	Out:	The resulting look-at quaternion.
//
//	Returns:	True if a new quaternion could be created; otherwise false.
//
bool CMastermindHuskEntity::CreateLookAtQuaternionHelper(const Vec3& lookAtWorldPos, Quat* lookAtQuat) const
{
	assert(lookAtQuat != NULL);

	const IEntity* entity = GetEntity();
	if (entity == NULL)
	{
		return false;
	}

	const Vec3& entityWorldPos = entity->GetWorldPos();
	Vec3 towardsTargetNormal = lookAtWorldPos - entityWorldPos;
	if (towardsTargetNormal.NormalizeSafe() <= 0.0f)
	{
		return false;
	}
	*lookAtQuat = Quat::CreateRotationVDir(towardsTargetNormal);
	return true;
}


MastermindHuskBehaviorParams::SBehavior& CMastermindHuskEntity::GetBehaviorParams()
{
	return m_behaviorParams;
}


void CMastermindHuskEntity::ResetBehaviorParams()
{
	const IEntity* pEntity = GetEntity();
	SmartScriptTable pBehaviorProperties = GetBehaviorPropertiesTable( pEntity );

	m_behaviorParams.Reset( pBehaviorProperties );
}


void CMastermindHuskEntity::ResetHealth()
{
	IEntity* pEntity = GetEntity();

	SmartScriptTable pDamagePropertiesTable = GetDamagePropertiesTable( pEntity );
	const float maxHealthPropertyValue = GetProperty< float >( pDamagePropertiesTable, "health", FALLBACK_MASTERMIND_HUSK_MAX_HEALTH );	
	const float maxHealth = max( 1.0f, maxHealthPropertyValue );
	m_health.SetHealthMax( maxHealth );
	m_health.SetHealth( maxHealth );
}


void CMastermindHuskEntity::CreateBodyDamage()
{
	RemoveBodyDamage();

	CBodyDamageManager* pBodyDamageManager = g_pGame->GetBodyDamageManager();
	CRY_ASSERT( pBodyDamageManager );

	IEntity* pEntity = GetEntity();
	const TBodyDamageProfileId bodyDamageProfileId = pBodyDamageManager->GetBodyDamage( *pEntity );

	const bool hasValidDamageProfile = ( bodyDamageProfileId != INVALID_BODYDAMAGEPROFILEID );
	const bool hasValidCharacterForBodyDamage = ( pEntity->GetCharacter( DEFAULT_MASTERMIND_HUSK_MODEL_SLOT ) != NULL );
	if ( hasValidDamageProfile && hasValidCharacterForBodyDamage )
	{
		const EntityId entityId = pEntity->GetId();

		pBodyDamageManager->RegisterBodyDamageProfileIdBinding( entityId, bodyDamageProfileId );
		pBodyDamageManager->PhysicalizePlayer( bodyDamageProfileId, *pEntity );
	}

	pBodyDamageManager->GetBodyDestructibility( *pEntity, m_BodyDestructionInstance );
}


void CMastermindHuskEntity::RemoveBodyDamage()
{
	CBodyDamageManager* pBodyDamageManager = g_pGame->GetBodyDamageManager();
	CRY_ASSERT( pBodyDamageManager );

	const EntityId entityId = GetEntityId();
	pBodyDamageManager->UnregisterBodyDamageProfileIdBinding( entityId );

	const TBodyDestructibilityProfileId profileId = m_BodyDestructionInstance.GetProfileId();
	if ( profileId != INVALID_BODYDESTRUCTIBILITYPROFILEID )
	{
		IEntity* pEntity = GetEntity();
		pBodyDamageManager->ResetInstance( *pEntity, m_BodyDestructionInstance );
	}
}


void CMastermindHuskEntity::UpdateBodyDestructionHit( const HitInfo& hitInfo, const float oldHealth, const float newHealth )
{
	const TBodyDestructibilityProfileId profileId = m_BodyDestructionInstance.GetProfileId();
	if ( profileId != INVALID_BODYDESTRUCTIBILITYPROFILEID )
	{
		CBodyDamageManager* pBodyDamageManager = g_pGame->GetBodyDamageManager();
		CRY_ASSERT( pBodyDamageManager );

		IEntity* pEntity = GetEntity();
		pBodyDamageManager->ProcessDestructiblesHit( *pEntity, m_BodyDestructionInstance, hitInfo, oldHealth, newHealth );
	}
}


void CMastermindHuskEntity::UpdateBodyDestruction( const float frameTimeSeconds )
{
	const TBodyDestructibilityProfileId profileId = m_BodyDestructionInstance.GetProfileId();
	if ( profileId != INVALID_BODYDESTRUCTIBILITYPROFILEID )
	{
		m_BodyDestructionInstance.Update( frameTimeSeconds );
	}
}


// ===========================================================================
//	Synchronize the damage reduction with the current state of the entity.
//
void CMastermindHuskEntity::SyncDamageReductionFactor()
{
	if (m_KamikazeFlag)
	{
		m_DamageReductionFactor = GetKamikazeDamageReduction();
		return;
	}

	m_DamageReductionFactor = m_MastermindGrantedDamageReductionFactor;
}


// ===========================================================================
//	Query if we are slaved to a Mastermind.
//
//	Returns:	True if slaved; otherwise false.
//
bool CMastermindHuskEntity::IsMastermindSlave() const
{
	return (m_MastermindEntityID != (EntityId)0);
}


// ===========================================================================
//	Unslave from the Mastermind (if needed).
//
void CMastermindHuskEntity::UnslaveFromMastermind()
{
	if (!IsMastermindSlave())
	{
		return;
	}

	Mastermind::MastermindModuleInstance* moduleInstance = GetMastermindModuleInstance();
	if (moduleInstance == NULL)
	{
		assert(false);
		return;
	}

	const EntityId entityID = GetEntityId();
	moduleInstance->UnregisterSlaveHusk(entityID);

	m_MastermindEntityID = (EntityId)0;
}


// ===========================================================================
//	Get the Mastermind module instance to which we are slaved.
//
//	Returns:	The mastermind module instance or NULL if none could be 
//				obtained.
//
Mastermind::MastermindModuleInstance* CMastermindHuskEntity::GetMastermindModuleInstance() const
{
	if (!IsMastermindSlave())
	{
		return NULL;
	}

	return gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)m_MastermindEntityID);	
}


void CMastermindHuskEntity::Physicalize()
{
	IEntity *pEntity = GetEntity();

	UnPhysicalize();

	SEntityPhysicalizeParams physicsParams;

	// Set the mass of the entity to 0.0f so that it can pass
	// through all other entities.
	physicsParams.nSlot = DEFAULT_MASTERMIND_HUSK_MODEL_SLOT;
	physicsParams.mass = 0.0f;
	physicsParams.density = 0.0f;
	physicsParams.type = PE_RIGID;

	pEntity->Physicalize( physicsParams );

	IPhysicalEntity* physicalEntity = pEntity->GetPhysics();
	assert(physicalEntity != NULL);
	if (physicalEntity != NULL)
	{
		pe_params_flags flags;
		flags.flagsOR  = pef_log_collisions;
		flags.flagsAND = ~(0);
		physicalEntity->SetParams(&flags);

		pe_params_part collType;
		collType.flagsOR  = geom_no_coll_response; // We want to recieve collision events eventhough the mass is 0.0f!
		collType.flagsAND = ~geom_colltype_explosion;		
		physicalEntity->SetParams(&collType);		

		// We want to receive eGFE_OnCollision via the HandlEvent function
		// so that we can detect collisions with static geometry and such.
		assert(GetGameObject() != NULL);
		GetGameObject()->EnablePhysicsEvent(true, eEPE_OnCollisionLogged);
		// We therefor must also manually tell the physics system to report
		// these events to us.
		pe_simulation_params simulation;
		simulation.maxLoggedCollisions = 1;
		physicalEntity->SetParams(&simulation);

		SetGravity(0.0f);
	}
}


void CMastermindHuskEntity::UnPhysicalize()
{
	IEntity* pEntity = GetEntity();

	assert(GetGameObject() != NULL);
	GetGameObject()->EnablePhysicsEvent(false, eEPE_OnCollisionLogged);

	SEntityPhysicalizeParams pp;
	pp.type = PE_NONE;
	pEntity->Physicalize( pp );
}


// ===========================================================================
//	Set the velocity vector of the entity.
//
//	In:		The velocity vector.
//
void CMastermindHuskEntity::SetVelocity(const Vec3& velocity)
{
	IEntity* entity = GetEntity();
	if (entity == NULL)
	{
		assert(false);
		return;
	}
	IPhysicalEntity* physicalEntity = entity->GetPhysics();
	if (physicalEntity == NULL)
	{
		assert(false);
		return;
	}

	pe_action_set_velocity request;
	request.v = velocity;
	physicalEntity->Action(&request);
}


// ===========================================================================
//	Set the gravity constant for this entity.
//
//	In:		The gravity constant.
//
void CMastermindHuskEntity::SetGravity(const float gravity)
{
	IEntity* entity = GetEntity();
	if (entity == NULL)
	{
		assert(false);
		return;
	}
	IPhysicalEntity *physicalEntity = entity->GetPhysics();
	if (physicalEntity == NULL)
	{
		assert(false);
		return;
	}

	pe_params_flags pf;
	pf.flagsOR = pef_ignore_areas;
	physicalEntity->SetParams(&pf);

	pe_simulation_params sim_params;

	physicalEntity->GetParams(&sim_params);

	Vec3 gravityVector(0.0f, 0.0f, gravity);
	sim_params.gravity = gravityVector;
	sim_params.gravityFreefall = gravityVector;
	
	physicalEntity->SetParams(&sim_params);
}



// ===========================================================================
//	Set the mass of this entity.
//
//	In:		The mass (>= 0.0f).
//
void CMastermindHuskEntity::SetMass(const float mass)
{
	IEntity* entity = GetEntity();
	if (entity == NULL)
	{
		assert(false);
		return;
	}
	IPhysicalEntity *physicalEntity = entity->GetPhysics();
	if (physicalEntity == NULL)
	{
		assert(false);
		return;
	}

	pe_simulation_params sim_params;

	physicalEntity->GetParams(&sim_params);

	sim_params.mass = mass;

	physicalEntity->SetParams(&sim_params);
}


// ===========================================================================
//	Can we ignore a hit?
//
//	In:		The hit information.
//
//	Returns:	True if we can ignore the hit; otherwise false.
//
bool CMastermindHuskEntity::CanIgnoreHit(const HitInfo& hitInfo) const
{
	if (m_SpawningFlag)
	{
		return true;
	}

	if (IsDead())
	{
		return true;
	}

	IEntity* huskEntity = GetEntity();
	assert(huskEntity != NULL);
	if (huskEntity->GetId() != hitInfo.targetId)
	{
		return true;
	}
	IAIObject *huskAIObject = huskEntity->GetAI();
	assert(huskAIObject != NULL);

	// Ignore any form of friendly fire.
	IEntity* shooterEntity = gEnv->pEntitySystem->GetEntity(hitInfo.shooterId);
	if (shooterEntity != NULL)
	{	
		IAIObject* shooterAIObject = shooterEntity->GetAI();
		if (shooterAIObject != NULL)
		{						
			if (huskAIObject->IsHostile(shooterAIObject))
			{
				return false;
			}
		}
	}

	return true;
}


// ===========================================================================
//	Query if we should handle a physics collision.
//
//	In:		The collision information (NULL will abort!)
//
//	Returns:	True if we should handle the collision; otherwise false.
//
bool CMastermindHuskEntity::ShouldHandlePhysicsCollision(const EventPhysCollision *collision) const
{
	if (collision == NULL)
	{
		return false;
	}

	if (m_SpawningFlag)
	{
		return false;
	}

	const IEntity *entity0 = NULL;
	if (collision->iForeignData[0] == PHYS_FOREIGN_ID_ENTITY)
	{
		entity0 = (const IEntity*)collision->pForeignData[0];
	}
	if (entity0 != GetEntity())
	{
		return false;
	}

	const IEntity *entity1 = NULL;
	if (collision->iForeignData[1] == PHYS_FOREIGN_ID_ENTITY)
	{
		entity1 = (const IEntity*)collision->pForeignData[0];
	}

	if (entity1 != NULL)
	{
		const EntityId entity1ID = entity1->GetId();
		if (entity1ID == m_primaryWeaponId)
		{
			return false;
		}

		// For some odd reason the weapons of the Husks are always present in the physical world.
		// Ignoring any collision with items (this will also prevent kamikaze explosion
		// when the Husk happens to collide with items that are lying around, which will
		// make the kamikaze attack a bit more robust).
		if (IsItemEntity(entity1ID))
		{
			return false;
		}

		// Husks are not strictly 'living' so we need to filter out these manually.
		CGameObject* gameObject = (CGameObject*)(entity1->GetProxy(ENTITY_PROXY_USER));
		if (gameObject != NULL)
		{
			IGameObjectExtension* gameObjectExtension = gameObject->QueryExtension("MastermindHuskCheap");
			if (gameObjectExtension != NULL)
			{
				return false;
			}
		}
	}

	return true;
}


// ===========================================================================
//	Retrieve the fly destination position.
//
//	Out:		The destination position (in world-space) (NULL is invalid!)
//
//	Returns:	True if a position was returned; otherwise false.
//
bool CMastermindHuskEntity::RetrieveFlyDestinationPos(Vec3* destPos) const
{
	assert(destPos != NULL);

	if (HasLastKnownTargetPos())
	{
		*destPos = m_LastKnownTargetPos;
		return true;
	}

	// Fall-back: Try to use the Mastermind's attention target.
	Mastermind::MastermindModuleInstance* mastermindInstance = GetMastermindModuleInstance();
	if (mastermindInstance != NULL)
	{
		*destPos = mastermindInstance->GetLastKnownAttentionTargetPos();
		return true;
	}

	return false;
}


// ===========================================================================
//	Randomize the fly at target position.
//
//	In:		The ideal position in world-space to fly towards.
//	In:		The randomization distance (>= 0.0f) (in meters).
//
//	Returns:	A partially 'randomized' target position in world-space.
//
Vec3 CMastermindHuskEntity::RandomizeFlyAtPosition(
	const Vec3& oldPos, const float randomizationDistance) const
{
	Vec3 newPos(oldPos);

	// We want to add an offset from the target position in such a way
	// that the player will see more 'depth' when the Husks moves
	// towards him by aiming to the side of him.
	const IEntity* entity = GetEntity();
	assert(entity != NULL);
	Vec3 towardsHuskNormal = entity->GetWorldPos() - oldPos;
	towardsHuskNormal.z = 0.0f;
	if (towardsHuskNormal.NormalizeSafe() <= 0.0f)
	{	
		return oldPos;	
	}

	const Vec3 upNormal(0.0f, 0.0f, 1.0f);
	const Vec3 rightNormal(towardsHuskNormal.Cross(upNormal));	

	// (Never adjust downwards because we may clip with the floor!)
	const float randomAngle = Random(gf_PI);
	float sinAngle, cosAngle;
	sincos_tpl(randomAngle, &sinAngle, &cosAngle);
	const float horAdjust = cosAngle * randomizationDistance;
	newPos.x += (rightNormal.x * horAdjust);
	newPos.y += (rightNormal.y * horAdjust);
	newPos.z += sinAngle * randomizationDistance;

	return newPos;
}


// ===========================================================================
//	Call Lua script function.
//
//	In:		The function name (null is invalid!)
//
void CMastermindHuskEntity::CallScript(const char* functionName)
{
	assert(functionName != NULL);

	IEntity* entity = GetEntity();
	if (entity == NULL)
	{
		assert(false);
		return;
	}

	IScriptTable* scriptTable = entity->GetScriptTable();
	if (scriptTable == NULL)
	{
		assert(false);
		return;
	}

	HSCRIPTFUNCTION scriptFunction;	
	if (scriptTable->GetValue(functionName, scriptFunction))  
	{
		Script::CallMethod(scriptTable, functionName);
	}
}


bool CMastermindHuskEntity::IsEntityInVisionRange( IEntity* pEntity ) const
{
	IAIObject* pAiObject = pEntity->GetAI();
	if ( pAiObject == NULL )
	{
		return false;
	}

	IVisionMap* pVisionMap = gEnv->pAISystem->GetVisionMap();
	assert( pVisionMap != NULL );

	const VisionID& otherVisionId = pAiObject->GetVisionID();
	const bool isVisibleByRadar = pVisionMap->IsVisible( m_radarVisionId, otherVisionId );
	return isVisibleByRadar;
}


bool CMastermindHuskEntity::IsEntityInRange( const IEntity* pEntity, const float range ) const
{
	assert( pEntity != NULL );

	const float rangeSquared = range * range;

	const IEntity* pHuskEntity = GetEntity();
	const Vec3 huskEntityWorldPosition = pHuskEntity->GetWorldPos();
	const Vec3 entityWorldPosition = pEntity->GetWorldPos();

	const float distanceSquared = huskEntityWorldPosition.GetSquaredDistance( entityWorldPosition );

	const bool inRange = ( distanceSquared <= rangeSquared );
	return inRange;
}


void CMastermindHuskEntity::AddToTacticalManager()
{
	CTacticalManager* pTacticalManager = GetTacticalManager();
	if ( pTacticalManager == NULL )
	{
		return;
	}

	const EntityId entityId = GetEntityId();
	pTacticalManager->AddEntity( entityId, CTacticalManager::eTacticalEntity_Unit );
}


void CMastermindHuskEntity::RemoveFromTacticalManager()
{
	CTacticalManager* pTacticalManager = GetTacticalManager();
	if ( pTacticalManager == NULL )
	{
		return;
	}

	const EntityId entityId = GetEntityId();
	pTacticalManager->RemoveEntity( entityId, CTacticalManager::eTacticalEntity_Unit );
}


void CMastermindHuskEntity::InitAnimationInjection()
{
	IEntity* pEntity = GetEntity();
	assert(pEntity != NULL);

	ICharacterInstance *pCharacter = pEntity->GetCharacter(DEFAULT_MASTERMIND_HUSK_MODEL_SLOT);
	if (pCharacter == NULL)
	{
		CryLog("CMastermindHuskEntity::InitAnimationInjection(): Husk is missing a model?");
		return;
	}
	ISkeletonAnim* pSkeletonAnim = pCharacter->GetISkeletonAnim();
	assert(pSkeletonAnim != NULL);

	CryCreateClassInstance("AnimationPoseModifier_OperatorQueue", m_AniOperatorQueue);

	m_AniJointIDs[Mastermind::HuskAnimationJoint_Upper] = GetAnimationJointID(g_HuskEntityJointNameUpper);
	m_AniJointIDs[Mastermind::HuskAnimationJoint_Lower] = GetAnimationJointID(g_HuskEntityJointNameLower);
	m_AniJointIDs[Mastermind::HuskAnimationJoint_Left] = GetAnimationJointID(g_HuskEntityJointNameLeft);
	m_AniJointIDs[Mastermind::HuskAnimationJoint_Right] = GetAnimationJointID(g_HuskEntityJointNameRight);

	pSkeletonAnim->SetLayerBlendWeight( 0, 1.0f - g_HuskEntityInjectedAnimationAlpha);
}


void CMastermindHuskEntity::UpdateAnimation()
{
	if (!m_KamikazeFlag)
	{
		if (m_AniOperatorQueue && m_SuggestedAnimationJointPosesValidFlag)
		{
			SmoothenAnimationTo(m_SuggestedAnimationJointPoses);
			InjectAnimation(m_InjectAnimationJointPoses);
		}		
	}
}


void CMastermindHuskEntity::SmoothenAnimationTo(const Mastermind::MasterminInstanceAnimationHuskJointPoses& destAniPoses)
{
	int index;
	assert(Mastermind::HuskAnimationJoint_Upper == 0);
	for (index = (int)Mastermind::HuskAnimationJoint_Upper ; index < (int)Mastermind::HuskAnimationJoint_TotalAmount ; index++)
	{
		QuatT& pose = m_InjectAnimationJointPoses.m_AniJointRelPoses[index];
		const QuatT& destPose = destAniPoses.m_AniJointRelPoses[index];
		// (A bit ugly to do it like this but it should suffice for now).
		pose.t = Vec3::CreateLerp(pose.t, destPose.t, g_HuskAnimationSmoothingScale);
		pose.q = Quat::CreateSlerp(pose.q, destPose.q, g_HuskAnimationSmoothingScale);
	}
}


void CMastermindHuskEntity::InjectAnimation(const Mastermind::MasterminInstanceAnimationHuskJointPoses& jointPoses)
{
	m_AniOperatorQueue->Clear();

	IEntity* pEntity = GetEntity();
	assert(pEntity != NULL);

	ICharacterInstance *pCharacter = pEntity->GetCharacter(DEFAULT_MASTERMIND_HUSK_MODEL_SLOT);
	if (pCharacter == NULL)
		return;

	ISkeletonAnim* pSkeletonAnim = pCharacter->GetISkeletonAnim();
	assert(pSkeletonAnim != NULL);

	int index;
	assert(Mastermind::HuskAnimationJoint_Upper == 0);
	for (index = (int)Mastermind::HuskAnimationJoint_Upper ; index < (int)Mastermind::HuskAnimationJoint_TotalAmount ; index++)
	{
		const QuatT& pose = m_InjectAnimationJointPoses.m_AniJointRelPoses[index];

		const JointID jointID = m_AniJointIDs[index];
		
		m_AniOperatorQueue->PushOrientation(jointID, IAnimationOperatorQueue::eOp_Override, pose.q );
		m_AniOperatorQueue->PushPosition(jointID, IAnimationOperatorQueue::eOp_Override, pose.t );
	}
	pSkeletonAnim->PushPoseModifier( 1, m_AniOperatorQueue, "MastermindHuskEntity" );
}


JointID CMastermindHuskEntity::GetAnimationJointID(const char* jointName) const
{
	IEntity* pEntity = GetEntity();
	ICharacterInstance* pCharacterInstance = pEntity->GetCharacter( DEFAULT_MASTERMIND_HUSK_MODEL_SLOT );
	assert( pCharacterInstance != NULL );

	IDefaultSkeleton& rIDefaultSkeleton = pCharacterInstance->GetIDefaultSkeleton();
	JointID jointID = rIDefaultSkeleton.GetJointIDByName(jointName);
	if (jointID < 0)
	{
		CryLog("CMastermindHuskEntity::GetAnimationJointID(): Husk entity is missing joint named '%s'!", jointName);		
		assert(false);
	}
	
	return jointID;
}


void CMastermindHuskEntity::PlayCorpseResurrectionAnimation()
{
	const char* animationName = GetCorpseResurrectionAnimationName();
	if (animationName == NULL)
	{
		CryLog("CMastermindHuskEntity::PlayCorpseResurrectionAnimation(): Corpse resurrection animation is missing!");
		assert(false);
		return;
	}

	IEntity* pEntity = GetEntity();
	assert(pEntity != NULL);

	ICharacterInstance *pCharacter = pEntity->GetCharacter(DEFAULT_MASTERMIND_CORPSE_MODEL_SLOT);
	if (pCharacter == NULL)
	{
		CryLog("CMastermindHuskEntity::InitAnimationInjection(): Husk is missing a corpse model?");
		return;
	}
	ISkeletonAnim* pSkeletonAnim = pCharacter->GetISkeletonAnim();
	assert(pSkeletonAnim != NULL);

	CryCharAnimationParams animParams;
	animParams.m_nFlags |= (CA_REPEAT_LAST_KEY | CA_FORCE_SKELETON_UPDATE);	
	animParams.m_fTransTime = 0.0f;
	pSkeletonAnim->StartAnimation(animationName, animParams);	
}


void CMastermindHuskEntity::EnableSlotRendering(const int slotNumber)
{
	IEntity* entity = GetEntity();
	assert(entity != NULL);
	if (entity != NULL)
	{
		int flags = entity->GetSlotFlags(slotNumber);
		flags |= ENTITY_SLOT_RENDER;
		entity->SetSlotFlags(slotNumber, flags);
	}
}


void CMastermindHuskEntity::DisableSlotRendering(const int slotNumber)
{
	IEntity* entity = GetEntity();
	assert(entity != NULL);
	if (entity != NULL)
	{
		int flags = entity->GetSlotFlags(slotNumber);
		flags &= ~(ENTITY_SLOT_RENDER);
		entity->SetSlotFlags(slotNumber, flags);
	}
}


void CMastermindHuskEntity::EnableUniqueSlotRendering(const int enableSlotNumber)
{
	IEntity* entity = GetEntity();
	if (entity == NULL)
	{
		assert(false);
		return;
	}

	int slotNumber;
	int flags;
	for (slotNumber = 0 ; slotNumber < MASTERMIND_HUSK_USED_SLOTS_AMOUNT ; slotNumber++)
	{
		if (slotNumber != enableSlotNumber)
		{
			flags = entity->GetSlotFlags(slotNumber);
			flags &= ~(ENTITY_SLOT_RENDER);
			entity->SetSlotFlags(slotNumber, flags);
		}
	}

	flags = entity->GetSlotFlags(enableSlotNumber);
	flags |= ENTITY_SLOT_RENDER;
	entity->SetSlotFlags(enableSlotNumber, flags);
}


void CMastermindHuskEntity::DisableAllSlotRendering()
{
	IEntity* entity = GetEntity();
	if (entity == NULL)
	{
		assert(false);
		return;
	}

	int slotNumber;
	int flags;
	for (slotNumber = 0 ; slotNumber < MASTERMIND_HUSK_USED_SLOTS_AMOUNT ; slotNumber++)
	{
		flags = entity->GetSlotFlags(slotNumber);
		flags |= ENTITY_SLOT_RENDER;
		entity->SetSlotFlags(slotNumber, flags);
	}
}


void CMastermindHuskEntity::SetViewDistUnlimited()
{
	IEntity* entity = GetEntity();
	if (entity == NULL)
	{
		assert(false);
		return;
	}
	
	IEntityRenderProxy* renderProxy = (IEntityRenderProxy*)entity->GetProxy(ENTITY_PROXY_RENDER);
	if (renderProxy != NULL)
	{
		IRenderNode* renderNode = renderProxy->GetRenderNode();
		if (renderNode != NULL)
		{
			renderNode->SetViewDistUnlimited();
		}
	}
}


bool CMastermindHuskEntity::RetrievePlayerAutoAimingParams(SAutoaimTargetRegisterParams* params) const
{
	const IEntity* entity = GetEntity();
	if (entity == NULL)
	{
		return false;
	}
	IScriptTable* scriptTable = entity->GetScriptTable();
	if (scriptTable == NULL)
	{
		return false;
	}
	SmartScriptTable autoAimTargetParamsTable;
	if (!(scriptTable->GetValue("autoAimTargetParams", autoAimTargetParamsTable)))
	{
		return false;
	}

	JointID rootJointID = GetAnimationJointID(g_HuskEntityJointNameRoot);
	if (rootJointID < 0)
	{
		assert(false);
		return false;
	}

	params->primaryBoneId = rootJointID;
	params->secondaryBoneId = rootJointID;
	params->physicsBoneId = rootJointID;
	params->hasSkeleton = true;

	CScriptSetGetChain chainParams(autoAimTargetParamsTable);
	chainParams.GetValue("fallbackOffset", params->fallbackOffset);
	chainParams.GetValue("innerRadius", params->innerRadius);
	chainParams.GetValue("outerRadius", params->outerRadius);
	chainParams.GetValue("snapRadius", params->snapRadius);
	chainParams.GetValue("snapRadiusTagged", params->snapRadiusTagged);

	return true;
}


bool CMastermindHuskEntity::IsItemEntity(const EntityId entityID) const
{
	if (entityID == (EntityId)0)
	{
		return false;
	}

	IGameFramework* gameFrameWork = g_pGame->GetIGameFramework();
	assert(gameFrameWork != NULL);
	IItemSystem* itemSystem = gameFrameWork->GetIItemSystem();
	assert(itemSystem != NULL);

	return (itemSystem->GetItem(entityID) != NULL);
}


int16 CMastermindHuskEntity::GetJointIdByName( const char* jointName ) const
{
	assert( jointName != NULL );

	IEntity* pEntity = GetEntity();
	ICharacterInstance* pCharacterInstance = pEntity->GetCharacter( DEFAULT_MASTERMIND_HUSK_MODEL_SLOT );
	if ( pCharacterInstance == NULL )
	{
		return -1;
	}

	IDefaultSkeleton& rIDefaultSkeleton = pCharacterInstance->GetIDefaultSkeleton();
	const int16 jointId = rIDefaultSkeleton.GetJointIDByName( jointName );
	return jointId;
}


IComponent::ComponentEventPriority CMastermindHuskEntity::GetEventPriority(const int eventID) const
{
	return ENTITY_PROXY_USER;
}

#if !defined(_RELEASE)

void CMastermindHuskEntity::DebugRender()
{
	IAIDebugRenderer* debugRenderer = gEnv->pAISystem->GetAIDebugRenderer();

	IEntity* entity = GetEntity();

	stack_string text;

	text = "Ori: ";
	switch (m_OrientationMode)
	{
	case OrientationMode_Undefined:	
		text += "???";
		break;

	case OrientationMode_LookAtTarget:
		text += "LookAt";
		break;

	case OrientationMode_MastermindJoint:
		text += "joint";
			break;

	case OrientationMode_KamikazeDirection:
		text += "kamikaze";
		break;

	default:
		assert(false);
		text += "INVALID!";
		break;
	}

	text += "\nAttack: ";
	switch (m_AttackMode)
	{
	case AttackMode_Undefined:
		text += "???";
		break;

	case AttackMode_Disabled:
		text += "disabled";
		break;

	case AttackMode_NormalRapidFire:
		text += "Rapid";
		break;

	case AttackMode_NormalHeavyBlast:
		text += "Heavy";
		break;

	case AttackMode_AttackOverWall:
		text += "Wall";
		break;

	default:
		assert(false);
		text += "INVALID!";
		break;
	}

	debugRenderer->Draw3dLabelEx(
		entity->GetWorldPos(), 1.0f, Col_Green, 
		true, true, false, false, text.c_str());
}


#endif // !defined(_RELEASE)

} // namespace MastermindHusk