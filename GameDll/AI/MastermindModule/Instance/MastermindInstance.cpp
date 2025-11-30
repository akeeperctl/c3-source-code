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


// YET2DO
// - Lock-outs on resurrection targets in case there are multiple masterminds.
// - Serialize!:
//		- serialization is not yet supported yet in the base class of the module.
//		- the deflector shield also needs serialization!?
//		- weapon selection on the husks should be re-activated also.
// - Weapons:
//		- Solve the problem with the grunts' weapons that are not completely detached
//		  from the dead bodies.
//		- We need to make sure that the weapons that buffed entities are using are never
//		  going to be able to be picked up by the player (maybe they should just
//	      also explode?)
// - Take care of other nasty possibilities: what happens if the corpse is grabbed or
//   moved or whatever during the resurrection sequence? (now you can also break
//   the sequence while shooting down husks during resurrection)
// - Handle this with an notification event from the entity system! See:
//	 gEnv->pEntitySystem->AddSink(this, IEntitySystem::OnEvent, 1 << ENTITY_EVENT_XFORM);
// - Reset the PerceptionPredictors when the attention target changes?
// - Lots of minor stuff that is marked with the magic word: 'spruit'!
// - Directed EMP timing is now hard-coded to quickly demo it, but it should be linked
//   to animation events.


#include "StdAfx.h"

#include "MastermindInstance.h"

#include "../MastermindConfig.h"

#include <algorithm>

#include "CryAssert.h"

#include "Cry_Math.h"
#include "Cry_GeoDistance.h"

#include <IAIObject.h>
#include <IAIObjectManager.h>
#include <ISystem.h>

#include "Player.h"
#include "GameObjects/GameObject.h"
#include "Throw.h"

#include "../../GameAIEnv.h"
#include "../../Agent.h"
#include "../../../Actor.h"
#include "../../../Environment/DeflectorShield.h"

#include "GameCVars.h"

#include "Weapon.h"
#include "WeaponSystem.h"

#include "../Module/MastermindModule.h"

#include "../MastermindConfig.h"

#include "../../../MastermindHusk/MastermindHuskShared.h"
#include "../../../MastermindHusk/MastermindHuskEntity.h"

#include "Animation/MastermindInstanceAnimationAction.h"


namespace Mastermind
{	

using namespace primitives;


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- MastermindModuleInstance -- MastermindModuleInstance --
//
// ============================================================================
// ============================================================================
// ============================================================================


MastermindModuleInstance::MastermindModuleInstance() :	
	m_Config()
	, m_HuskEntities()
	, m_LockCounter(0)
	, m_FormationAngularVelocity(0.0f)	
	, m_HuskFormationRadius(0.0f)
	, m_HuskFormationPivotOffset(ZERO)
	, m_HuskFormationRotationAngle(0.0f)	
	, m_ShieldedFlag(false)
	, m_ShieldEntityID((EntityId)0)
	, m_EnemySeenNotiftyTime(-1.0f)
	, m_EnemySpotterEntityID((EntityId)0)
	, m_SpottedEntityID((EntityId)0)
	, m_SpottedEnemyPos(ZERO)	
	, m_EnemySeenSuppressTime(-1.0f)	
	, m_NeedHuskRefillFlag(false)
	, m_PreferFullHuskRefillFlag(false)
	, m_SpawnedTimeIndex(-1.0f)
	, m_ShieldRechargedTimeIndex(-1.0f)
	, m_PrevShieldAvailableFlag(false)
	, m_FormationOriAngle(0.0f)
	, m_FormationOriAngularVelocity(0.0f)
	, m_PreventBodyRotationLockCount(0)
	, m_BodyRotationLockForwardNormal(ZERO)
	, m_AlignBodyToTargetLockCount(0)	
#if !defined(MASTERMIND_USE_NEW_HUSKS)
	, m_HuskPrimaryWeaponItemName()	
	, m_HuskPrimaryWeaponFireModeName()
#endif
	, m_CombatPhaseID(cpidUndefined)
	, m_ReinforcementRequestID(rridUndefined)
	, m_HuskKamikazeRequestedFlag(false)
	, m_KamikazeAllowedTimeIndex(-1.0f)
	, m_VisualThreatAssessmentFlag(true)
	, m_ThreatAssessment()
	, m_ThreatAssessedTime(-1.0f)
	, m_ThreatAssessmentResponseTimeDelay(-1.0f)
	, m_PreferredFormationMode(fmUndefined)
	, m_FormationModeLockedFlag(false)		
	, m_AttackOverWallAllowedFlag(false)
	, m_AttackOverWallPerceptionPredictor()		
	, m_AttackOverWallSignaledFlag(false)
	, m_AttackOverWallEnforcedFlag(false)
	, m_RaisedFormationDeactivationAllowedTimeIndex(-1.0f)
#if defined(MASTERMIND_USE_NEW_HUSKS)
	, m_HuskOrientationMode(MastermindHusk::OrientationMode_Undefined)
#else
	, m_HuskPrimaryWeaponItem()
	, m_HuskPrimaryWeaponFireMode()
#endif	
	, m_HuskTrailsEffectFlag(false)
	, m_DirectedEMP()
	, m_DirectedEMPGuessOffset(0.0f)
	, m_DirectedEMPStartTimeIndex(-1.0f)	
	, m_LastKnownAttentionTargetPosChangedFlag(false)
	, m_LastKnownAttentionTargetPos(ZERO)	
	, m_BuffingController()
	, m_BuffingAvailableSignaledFlag(false)
	, m_ResurrectionController()	
	, m_WeakSpotController()
	, m_ReinforcementGuardingController()
	, m_HuskClipPreventionRadiusSq(0.0f)
	, m_HuskFormationController()
	, m_JointController()
	, m_HuskUsageConfig()
	, m_MindGame()
	, m_HealthBar()
{
	m_HuskEntities.reserve(g_MaxHusksAmount);
}


MastermindModuleInstance::~MastermindModuleInstance()
{
	m_AttackOverWallPerceptionPredictor.Deactivate();	
}


// ===========================================================================
//	Setup the mastermind instance.
//
//	In:		The configuration.
//
void MastermindModuleInstance::SetupMastermind(
	const MastermindModuleInstanceConfig& config)
{
	CRY_ASSERT_MESSAGE(config.m_SearchRadius >= 0.0f, "Invalid search radius!");
	CRY_ASSERT_MESSAGE(config.m_ResurrectionRadius >= 0.0f, "Invalid resurrection radius!");
	//<<< spruit verify all the other stuff!

	m_Config = config;	

	m_JointController.Setup(this);
	
	m_AttackOverWallAllowedFlag = false;
	m_AttackOverWallEnforcedFlag = false;
	m_RaisedFormationDeactivationAllowedTimeIndex = -1.0f;
	m_AttackOverWallPerceptionPredictor.Setup(this);	
	m_AttackOverWallPerceptionPredictor.SelectHaloScanMode(
		// TODO: we could just query these settings from the config
		// directly!
		ModuleInstancePerceptionPredictorConfig(
			m_Config.m_AttackOverWallPredictionHaloRadius,
			m_Config.m_AttackOverWallPredictionHaloIntervals,
			m_Config.m_AttackOverWallPredictionHaloScanDistance,
			m_Config.m_AttackOverWallVisibleRampUpDelay,
			m_Config.m_AttackOverWallHiddenRampDownDelay));	

	DisableShield();
	
	m_KamikazeAllowedTimeIndex = -1.0f;

	m_HuskClipPreventionRadiusSq = m_Config.m_HuskClipPreventionRadius * m_Config.m_HuskClipPreventionRadius;

	m_ResurrectionController.Setup(this);

	m_BuffingController.Setup(this);
	m_BuffingAvailableSignaledFlag = false;

	m_WeakSpotController.Setup(this);

	m_ReinforcementGuardingController.Setup(this);

	m_HuskFormationController.Setup(this);
	
	ProgressBarParams progressBarParams;
	progressBarParams.m_normalisedScreenPosition.x = 0.5f;
	progressBarParams.m_normalisedScreenPosition.y = 0.92f;
	progressBarParams.m_emptyBarColor = Col_Black;
	progressBarParams.m_filledBarColor = ColorF(0.5f, 0.6f, 0.97f);
	progressBarParams.m_height = 0.05f;
	progressBarParams.m_backerColor = Col_Black;
	progressBarParams.m_text = "Mastermind";
	progressBarParams.m_textColor = Col_White;
	progressBarParams.m_width = 0.5f;
	m_HealthBar.Init(progressBarParams);

	m_DirectedEMP.Setup(this);

	m_MindGame.Setup(this);

	// Make sure we select an initial formation mode, or else the Mastermind may
	// try to select one after the initial resurrection it may perform, which
	// is just silly.
	const FormationMode initialFormationMode = fmNormal;
	const FormationVariation initialFormationVariation = fvNormalRapidFire;
	SignalPreferredFormationMode(initialFormationMode);
	SelectFormationMode(initialFormationMode, initialFormationVariation);
}


void MastermindModuleInstance::Update(float frameTime)
{
	BaseClass::Update(frameTime);

	const float now = gEnv->pTimer->GetCurrTime();
	const bool firstUpdateFlag = !HasInstanceRecievedUpdate();
	if (firstUpdateFlag)
	{
		HandleFirstUpdate(now);
	}	

	// Must be called first so that other functions can reliably check
	// if the attention target position has changed enough!
	TrackLastKnownAttentionTargetPos();

	// Do this first so that all the Husk will get formation position and animation
	// updates that are as up-to-date as possible!
	m_JointController.Update(frameTime);

	m_ResurrectionController.Update(frameTime);
	
	UpdateAllHuskFormationPositions(frameTime);
	UpdateAllHuskAnimations(frameTime);
	
	ProgressEnemySpottingNotifications(now);

	ProgressHuskRefilling(now);

	ProgressShield(now);

	ProgressBodyAlignment();

	ProgressThreatAssessment(now);

	ProgressBuffing(frameTime);

	ProgressAttackOverWallTracking(now);
	
	ProgressDirectedEMP(now);

	ProgressHealthBar();

	m_WeakSpotController.Update(frameTime);

	m_ReinforcementGuardingController.Update();

	m_HuskFormationController.Update(frameTime);

	m_MindGame.Update(frameTime);
}


void MastermindModuleInstance::Destroy()
{
	m_BuffingController.Destroy();
	m_WeakSpotController.Destroy();
	m_HuskFormationController.Destroy();

	KillAllSlaveHusks();

	PurgeShieldEntity();

	m_ResurrectionController.Destroy();

	m_DirectedEMP.Destroy();

	m_JointController.Destroy();

	int index;
	for (index = 0 ; index < AttackID_TotalAmount ; index++)
	{
		m_FormationAttackAnimActions[index].reset();
	}

	m_MindGame.Destroy();

	BaseClass::Destroy();
}


void MastermindModuleInstance::Serialize(TSerialize ser)
{
	ser.BeginGroup("MastermindModuleInstance");

	// m_Config does not need to be serialized because it is only
	// used to pass on information from the Lua scripts.

	ser.Value("LockCounter", m_LockCounter);
	ser.Value("FormationAngularVelocity", m_FormationAngularVelocity);
	ser.Value("HuskFormationRadius", m_HuskFormationRadius);
	ser.Value("HuskFormationPivotOffset", m_HuskFormationPivotOffset);
	ser.Value("HuskFormationRotationAngle", m_HuskFormationRotationAngle);	
	ser.Value("ShieldedFlag", m_ShieldedFlag);
	ser.Value("ShieldEntityID", m_ShieldEntityID);
	ser.Value("EnemySeenNotiftyTime", m_EnemySeenNotiftyTime);
	ser.Value("EnemySpotterEntityID", m_EnemySpotterEntityID);
	ser.Value("SpottedEntityID", m_SpottedEntityID);
	ser.Value("SpottedEnemyPos", m_SpottedEnemyPos);
	ser.Value("EnemySeenSuppressTime", m_EnemySeenSuppressTime);
	ser.Value("NeedHuskRefillFlag", m_NeedHuskRefillFlag);
	ser.Value("PreferFullHuskRefillFlag", m_PreferFullHuskRefillFlag);
	ser.Value("SpawnedTimeIndex", m_SpawnedTimeIndex);
	ser.Value("ShieldRechargedTimeIndex", m_ShieldRechargedTimeIndex);
	ser.Value("PrevShieldAvailableFlag", m_PrevShieldAvailableFlag);
	ser.Value("FormationOriAngle", m_FormationOriAngle);
	ser.Value("FormationOriAngularVelocity", m_FormationOriAngularVelocity);
	ser.Value("PreventBodyRotationLockCount", m_PreventBodyRotationLockCount);
	ser.Value("BodyRotationLockForwardNormal", m_BodyRotationLockForwardNormal);
	ser.Value("AlignBodyToTargetLockCount", m_AlignBodyToTargetLockCount);	
#if !defined(MASTERMIND_USE_NEW_HUSKS)
	ser.Value("HuskPrimaryWeaponItemName", m_HuskPrimaryWeaponItemName);
	ser.Value("HuskPrimaryWeaponFireModeName", m_HuskPrimaryWeaponFireModeName);	
#endif
	ser.EnumValue("CombatPhaseID", m_CombatPhaseID, cpidUndefined, cpidLast);
	ser.EnumValue("ReinforcementRequestID", m_ReinforcementRequestID, rridUndefined, rridLast);
	ser.Value("HuskKamikazeRequestedFlag", m_HuskKamikazeRequestedFlag);
	ser.Value("KamikazeAllowedTimeIndex", m_KamikazeAllowedTimeIndex);
	ser.Value("VisualThreatAssessmentFlag", m_VisualThreatAssessmentFlag);

	m_ThreatAssessment.Serialize(ser);
	
	ser.Value("ThreatAssessedTime", m_ThreatAssessedTime);
	ser.Value("ThreatAssessmentResponseTimeDelay", m_ThreatAssessmentResponseTimeDelay);	
	ser.EnumValue("PreferredFormationMode", m_PreferredFormationMode, fmUndefined, fmLast);
	ser.Value("FormationModeLockedFlag", m_FormationModeLockedFlag);

	ser.Value("AttackOverWallAllowedFlag", m_AttackOverWallAllowedFlag);

	m_AttackOverWallPerceptionPredictor.Serialize(ser);
		
	ser.Value("AttackOverWallSignaledFlag", m_AttackOverWallSignaledFlag);
	ser.Value("AttackOverWallEnforcedFlag", m_AttackOverWallEnforcedFlag);
	ser.Value("RaisedFormationDeactivationAllowedTimeIndex", m_RaisedFormationDeactivationAllowedTimeIndex);	
#if defined(MASTERMIND_USE_NEW_HUSKS)
	ser.EnumValue("HuskOrientationMode", m_HuskOrientationMode, MastermindHusk::OrientationMode_Undefined, MastermindHusk::OrientationMode_Last);
#else
	ser.Value("HuskPrimaryWeaponItem", m_HuskPrimaryWeaponItem);
	ser.Value("HuskPrimaryWeaponFireMode", m_HuskPrimaryWeaponFireMode);
#endif
	ser.Value("HuskTrailsEffectFlag", m_HuskTrailsEffectFlag);		

	m_DirectedEMP.Serialize(ser);

	ser.Value("DirectedEMPGuessOffset", m_DirectedEMPGuessOffset);
	ser.Value("DirectedEMPStartTimeIndex", m_DirectedEMPStartTimeIndex);
	ser.Value("LastKnowAttentionTargetPosChangedFlag", m_LastKnownAttentionTargetPosChangedFlag);
	ser.Value("LastKnownAttentionTargetPos", m_LastKnownAttentionTargetPos);

	m_BuffingController.Serialize(ser);
	
	ser.Value("BuffingAvailableSignaledFlag", m_BuffingAvailableSignaledFlag);

	ser.Value("ResurrectionController", m_ResurrectionController);

	m_WeakSpotController.Serialize(ser);

	m_ReinforcementGuardingController.Serialize(ser);

	m_HuskFormationController.Serialize(ser);

	m_JointController.Serialize(ser);

	m_HuskUsageConfig.Serialize(ser);

	ser.EndGroup();
}


// ============================================================================
//	Set the combat phase (if needed).
//
//	In:		The new combat phase ID (cpidUndefined is invalid!)
//
void MastermindModuleInstance::SetCombatPhase(const CombatPhaseID newPhaseID)
{
	if (m_CombatPhaseID == newPhaseID)
	{
		return;
	}

	const float now = gEnv->pTimer->GetCurrTime();

	// Deactivate the current state.
	switch (m_CombatPhaseID)
	{	
	default:
		// We should never get here!
		assert(false);
		return;

	case cpidUndefined:
		break;

	case cpidHuskSwarm:
		StopAllEnergizeEffects(); // Safety code.
		break;

	case cpidBuffingReinforcements:		
		RequestReinforcements(false);
		break;

	case cpidResurrecting:
		break;

	case cpidMindGame:
		break;
	}	

	// And then activate the new phase.
	m_CombatPhaseID = newPhaseID;
	switch (m_CombatPhaseID)
	{
	case cpidUndefined:
	default:
		// We should never get here!
		assert(false);
		return;

	case cpidHuskSwarm:
		break;

	case cpidBuffingReinforcements:		
		RequestReinforcements(true); // (Safety code).

		if (m_Config.m_ShieldUsageDelay > 0.0f)
		{
			ApplyShieldRechargeDelay(m_Config.m_ShieldUsageDelay);
		}
		break;

	case cpidResurrecting:
		break;

	case cpidMindGame:
		break;
	}	
}


// ============================================================================
//	Register a slave husk.
//
//	In:		Pointer to the target slave entity (NULL will abort!)
//
void MastermindModuleInstance::RegisterSlaveHusk(IEntity* slaveEntity)
{
	assert(m_LockCounter <= 0);

	if (slaveEntity == NULL)
	{
		return;
	}

	assert(!IsHuskRegisteredAsSlave(slaveEntity->GetId()));
	
	// Report the entity ID of the mastermind in the husk entity as well
	// so that it can properly unregister itself when it dies for example.	
#if defined(MASTERMIND_USE_NEW_HUSKS)
	MastermindHusk::CMastermindHuskEntity *husk = GetHuskEntityExtension(slaveEntity);
	assert(husk != NULL);
	if (husk != NULL)
	{
		husk->BecomeSlavedToMastermind(GetEntityID());
	}
#else
	IScriptTable* scriptTable = slaveEntity->GetScriptTable();
	assert(scriptTable != NULL);	
	HSCRIPTFUNCTION scriptFunction;
	const char luaFuncName[] = "OnRegisteredToMastermind";
	if (scriptTable->GetValue(luaFuncName, scriptFunction))  
	{
		Script::CallMethod(scriptTable, luaFuncName, GetEntityID());
	}
#endif
	
	FormationJointIndex formationJointIndex = m_JointController.FindUnusedFormationJoint();
	if (formationJointIndex < 0)
	{
		formationJointIndex = m_JointController.FindLeastUsedFormationJoint();
	}

	// Compute the position of the Husk in the local-space of the Mastermind.
	// This is needed in case the Husks are redistributed right after having been spawned.
	const Matrix34 slaveWorldTransform = slaveEntity->GetWorldTM();
	IEntity* mastermindEntity = GetEntity();
	assert(mastermindEntity != NULL);
	const Matrix34 slaveLocalTransform = mastermindEntity->GetWorldTM().GetInvertedFast() * slaveWorldTransform;
	const QuatT slaveLocalPose = QuatT(slaveLocalTransform);

	// Create a new entry for this new Husk (and generate some random attributes 
	// for it).
	const ModuleInstanceHuskOffensiveInfo offensiveHuskInfo(
		cry_frand() * gf_PI2,		
		Random(g_HuskFormationOfsWobbleAngularVelocityMin, g_HuskFormationOfsWobbleAngularVelocityMax));
	assert(m_HuskEntities.size() < g_MaxHusksAmount);
	m_HuskEntities.push_back(
		ModuleInstanceHuskInfo(
			slaveEntity->GetId(),
			ModuleInstanceHuskInfo::sidSpawned,			
			slaveEntity->GetWorldPos(),
			1.0f,	// No smoothing by default.
			offensiveHuskInfo,
			formationJointIndex,
			slaveLocalPose)
		);

	// Signal to the mastermind that he is being protected now.
	if (m_HuskEntities.size() == 1)
	{
		SendSignalForced(m_Config.m_HusksSpawnedSignal.c_str());
	}	
}


// ============================================================================
//	Unregister a slave husk.
//
//	In:		The entity ID of the target slave husk (0 or an invalid ID will 
//			abort).
//
void MastermindModuleInstance::UnregisterSlaveHusk(EntityId slaveEntityID)
{
	assert(m_LockCounter <= 0);

	ModuleInstanceHuskInfos::iterator entityIter = FindHuskEntityIter(slaveEntityID);
	if (entityIter == m_HuskEntities.end())
	{
		return;
	}

	m_HuskEntities.erase(entityIter);
	
	// Start the delay counter when we just reached the Kamikaze threshold.
	if (m_HuskEntities.size() == (size_t)m_HuskUsageConfig.m_FullKamikazeHuskAmountThreshold)
	{
		const float now = gEnv->pTimer->GetCurrTime();
		m_KamikazeAllowedTimeIndex = now + m_Config.m_KamikazeDelay;
	}

	// Signal to the mastermind that he might not be protected anymore.
	if (m_HuskEntities.empty())
	{
		AllHusksDestroyed();
		SendSignalForced(m_Config.m_HusksAllDestroyedSignal.c_str());
	}	

	m_HuskFormationController.HuskWasRemovedFromFormation();
}


// ============================================================================
//	Query if a slave husk has been registered.
//
//	In:		The entity ID of the slave husk (0 will abort!)
//
//	Returns:	True if the hask has been registered as a slave; otherwise false.
//
bool MastermindModuleInstance::IsHuskRegisteredAsSlave(const EntityId entityID)
{
	return (FindHuskEntityIter(entityID) != m_HuskEntities.end());
}


// ============================================================================
//	Kill all slave husks.
//
void MastermindModuleInstance::KillAllSlaveHusks()
{
	// Killing a husk will trigger an unregister event! So we need to work on 
	// copy of the entity ID list, just to make everything safe.
	ModuleInstanceHuskInfos copyModuleInstanceHuskInfos(m_HuskEntities);

	ModuleInstanceHuskInfos::const_iterator entityIter;
	ModuleInstanceHuskInfos::const_iterator entityIterEnd = copyModuleInstanceHuskInfos.end();
	for (entityIter = copyModuleInstanceHuskInfos.begin() ; entityIter != entityIterEnd ; ++entityIter)
	{
		ForcedKillHuskEntity(entityIter->m_EntityID);		

		// We want to empty the m_HuskEntities immediately so that 
		// the state of the Mastermind is logically sound (and we don't
		// need to wait for possible buffered calls to the Destructor()
		// Lua function).
		UnregisterSlaveHusk(entityIter->m_EntityID);
	}

	// And just to be sure, clear the actual entity IDs container.
	m_HuskEntities.resize(0);
}


// ============================================================================
//	Notification: A slave Husk has just seen a target.
//
//	In:		The entity ID of the target slave husk (0 or an invalid ID will 
//			abort).
//	In:		The entity ID of the seen target (0 or an invalid ID will 
//			abort).
//
void MastermindModuleInstance::NotifySlaveHuskTargetSeen(
	EntityId slaveEntityID, EntityId seenEntityID)
{	
	// Should we ignore this notification to suppress possible cascading?
	if (m_EnemySeenSuppressTime >= 0.0f)
	{
		return;
	}

	ModuleInstanceHuskInfos::iterator entityIter = FindHuskEntityIter(slaveEntityID);
	if (entityIter == m_HuskEntities.end())
	{
		assert(false);
		return;
	}	
	IEntity* seenEntity = gEnv->pEntitySystem->GetEntity(seenEntityID);
	if (seenEntity == NULL)
	{	// Apparently this entity died already or something, so it is
		// safe to ignore it.
		return;
	}

	// If a notification was already pending then don't overwrite it
	// but just update it with the latest coordinate.
	if (m_EnemySeenNotiftyTime < 0.0f)
	{
		const float now = gEnv->pTimer->GetCurrTime();
		m_EnemySeenNotiftyTime = now + m_Config.m_EnemySpottedByHuskNotifyDelay;
	}
	m_EnemySpotterEntityID = slaveEntityID;	
	m_SpottedEntityID = seenEntityID;
	m_SpottedEnemyPos = seenEntity->GetWorldPos();
}


// ============================================================================
//	Send Husk(s) into a kamikaze attack on the attack target.
//
//	In:		The amount of Husks to randomly send into kamikaze (or -1 if we
//			should send them all).
//
void MastermindModuleInstance::SendHusksIntoKamikaze(const int husksAmount)
{
	if (husksAmount < 0)
	{
		SendAllHusksIntoKamikaze();
		return;
	}

	int remainingCount = husksAmount;
	while (remainingCount > 0)
	{
		const int huskIndex = SelectRandomKamikazeHusk();
		if (huskIndex < 0)
		{
			break;
		}

		SendHuskIntoKamikaze(m_HuskEntities[huskIndex].m_EntityID);

		remainingCount--;
	}
}


// ============================================================================
//	Get the amount of husk that are in the formation (so not 'detached').
//
//	Returns:	The amount of Husk (>= 0).
//
int MastermindModuleInstance::GetHusksInFormationAmount() const
{
	int counter = 0;

	ModuleInstanceHuskInfos::const_iterator iter;
	ModuleInstanceHuskInfos::const_iterator endIter = m_HuskEntities.end();
	for (iter = m_HuskEntities.begin() ; iter != endIter ; ++iter)
	{
		switch (iter->m_StateID)
		{
		case ModuleInstanceHuskInfo::sidUndefined:
			break;

		case ModuleInstanceHuskInfo::sidSpawned:
		case ModuleInstanceHuskInfo::sidMovingIntoFormation:
		case ModuleInstanceHuskInfo::sidInFormation:
			counter++;
			break;

		case ModuleInstanceHuskInfo::sidDetached:			
			break;

		default:
			// We should not get here!
			assert(false);
			break;
		}
	}

	return counter;
}


// ============================================================================
//	Send a single Husk into kamikaze.
//
//	In:		The entity ID of the target Husk.
//
void MastermindModuleInstance::SendHuskIntoKamikaze(const EntityId entityID)
{
	ModuleInstanceHuskInfos::iterator huskIter = FindHuskEntityIter(entityID);
	if (huskIter == m_HuskEntities.end())
	{
		assert(false);
		return;
	}

#if defined(MASTERMIND_USE_NEW_HUSKS)
	MastermindHusk::CMastermindHuskEntity *entityExtension = GetHuskEntityExtension(entityID);
	if (entityExtension != NULL)
	{
		if ( !(entityExtension->IsDead()) )
		{
			entityExtension->SendIntoKamikaze();
		}		
	}
#else
	Agent agent(entityID);
	if (!agent.IsValid())
	{
		assert(false);
		return;
	}

	if (agent.IsDead())
	{
		return;
	}

	IAISignalExtraData* data = gEnv->pAISystem->CreateSignalExtraData();
	const IAIObject* attentionTarget = GetAttentionTarget();
	if (attentionTarget != NULL)
	{
		data->nID = attentionTarget->GetEntityID();
	}
	else
	{
		data->nID = 0;
	}	
	agent.SetSignal(AISIGNAL_DEFAULT, "OnSendIntoKamikaze", data);
#endif

	huskIter->m_StateID = ModuleInstanceHuskInfo::sidDetached;
}


// ===========================================================================
//	Husk energizing: Stop all effects.
//
void MastermindModuleInstance::StopAllEnergizeEffects()
{
	m_HuskFormationController.StopAllEnergizeEffects();
}


// ===========================================================================
//	Husk energizing: Start charging up the Mastermind's hands.
//
void MastermindModuleInstance::EnergizeHands()
{
	m_HuskFormationController.EnergizeHands();
}


// ===========================================================================
//	Husk energizing: Transfer energy from the hands to the Husks.
//
void MastermindModuleInstance::TransferEnergyFromHandsIntoHusks()
{	
	m_HuskFormationController.TransferEnergyFromHandsToHusks();
}


// ===========================================================================
//	Mastermind Husk energizing: Energize the Husks.
//
void MastermindModuleInstance::EnergizeHusks()
{	
	m_HuskFormationController.EnergizeHusks();
}


void MastermindModuleInstance::EnergizeBetweenHuskHeavyBlast()
{
	m_HuskFormationController.EnergizeBetweenHusksForHeavyBlast();
}


// ============================================================================
//	Select a husk formation by its ID.
//
//	In:		The husk formation mode ID (fmUndefined is invalid!)
//	In:		The optional husk formation variation ID (fvUndefined will ignore).
//
void MastermindModuleInstance::SelectFormationMode(
	const FormationMode formationMode, const FormationVariation formationVariation)
{
	const float now = gEnv->pTimer->GetCurrTime();

	m_HuskTrailsEffectFlag = !m_Config.m_HuskTrailsOnlyDuringFluxFormation;

	const float scale = GetUniformEntityScale();

	switch (formationMode)
	{
	case fmUndefined:
	default:
		// We should never get here!
		CryLog("MastermindModuleInstance::SelectFormationMode(): Invalid formation mode ID: %i!", formationMode);
		assert(false);
		return;
	
	case fmFlux:
		m_FormationAngularVelocity = g_HuskFormationFluxAngularVelocity;
		m_HuskFormationPivotOffset = g_HuskFormationFLuxPivotOffset * scale;
		m_HuskFormationRadius      = g_HuskFormationFluxRadius * scale;
		m_FormationOriAngularVelocity = g_HuskFormationOriOfsAngularVelocity;

#if defined(MASTERMIND_USE_NEW_HUSKS)

#else
		m_HuskPrimaryWeaponItem = ""; // Don't use any weapons while in flux mode.
		m_HuskPrimaryWeaponFireMode = "";
#endif		

		m_HuskTrailsEffectFlag = true;
		break;

	case fmGuard:
		m_FormationAngularVelocity = DEG2RAD(m_Config.m_HuskFormationDefAngularVelocity);
		m_HuskFormationPivotOffset = g_HuskFormationDefPivotOffset;
		m_HuskFormationRadius      = g_HuskFormationDefRadius;	
		m_FormationOriAngularVelocity = 0.0f;		

#if defined(MASTERMIND_USE_NEW_HUSKS)

#else
		m_HuskPrimaryWeaponItem = ""; // Don't use any weapons while in shield mode.
		m_HuskPrimaryWeaponFireMode = "";
#endif
		break;

	case fmShield:
		m_FormationAngularVelocity = DEG2RAD(m_Config.m_HuskFormationDefAngularVelocity);
		m_HuskFormationPivotOffset = g_HuskFormationDefPivotOffset;
		m_HuskFormationRadius      = g_HuskFormationDefRadius;	
		m_FormationOriAngularVelocity = 0.0f;

#if defined(MASTERMIND_USE_NEW_HUSKS)

#else
		m_HuskPrimaryWeaponItem = ""; // Don't use any weapons while in shield mode.
		m_HuskPrimaryWeaponFireMode = "";
#endif
		break;

	case fmNormal:
		m_FormationAngularVelocity = DEG2RAD(m_Config.m_HuskFormationOfsAngularVelocity);
		m_HuskFormationPivotOffset = g_HuskFormationOfsPivotOffset;
		m_HuskFormationRadius      = g_HuskFormationDefRadius;	
		m_FormationOriAngularVelocity = g_HuskFormationOriOfsAngularVelocity;	

#if defined(MASTERMIND_USE_NEW_HUSKS)

#else

		switch (formationVariation)
		{
		case fvUndefined:		
		default:
			// We should not get here!
			assert(false);
			m_HuskPrimaryWeaponItem = m_Config.m_HuskFireModeRapidFire;
			break;

		case fvDefault:
		case fvNormalRapidFire:
			m_HuskPrimaryWeaponItem = m_Config.m_HuskFireModeRapidFire;
			break;

		case fvNormalHeavyBlast:
			m_HuskPrimaryWeaponItem = m_Config.m_HuskFireModeHeavyBlast;
			break;
		}		
#endif
		break;

	case fmRaised:
		m_FormationAngularVelocity = DEG2RAD(m_Config.m_HuskFormationOfsAngularVelocity);
		m_HuskFormationPivotOffset = g_HuskFormationOfsPivotOffset;
		m_HuskFormationRadius      = g_HuskFormationDefRadius;	
		m_FormationOriAngularVelocity = g_HuskFormationOriOfsAngularVelocity;

#if defined(MASTERMIND_USE_NEW_HUSKS)

#else
		m_HuskPrimaryWeaponItem = m_Config.m_ThreatResponseRaisedFormationHuskWeaponItem;
		m_HuskPrimaryWeaponFireMode = m_Config.m_HuskFireModeAttackOverWall;
#endif
		
		m_RaisedFormationDeactivationAllowedTimeIndex = now + m_Config.m_AttackOverWallMinDuration;
		m_AttackOverWallEnforcedFlag = true;
		SendSignalForced("OnAttackOverWallEnforced"); // (To suppress oscillations).
		break;

	case fmKamikaze:
		m_FormationAngularVelocity = DEG2RAD(m_Config.m_HuskFormationOfsAngularVelocity);
		m_HuskFormationPivotOffset = g_HuskFormationOfsPivotOffset;
		m_HuskFormationRadius      = g_HuskFormationDefRadius;	
		m_FormationOriAngularVelocity = g_HuskFormationOriOfsAngularVelocity;

#if defined(MASTERMIND_USE_NEW_HUSKS)

#else
		m_HuskPrimaryWeaponItem = ""; // Don't use any weapons while in kamikaze mode.		
		m_HuskPrimaryWeaponFireMode = "";
#endif
		break;

	case fmResurrection:
		m_FormationAngularVelocity = DEG2RAD(m_Config.m_HuskFormationOfsAngularVelocity);
		m_HuskFormationPivotOffset = g_HuskFormationOfsPivotOffset;
		m_HuskFormationRadius      = g_HuskFormationDefRadius;	
		m_FormationOriAngularVelocity = g_HuskFormationOriOfsAngularVelocity;	
#if defined(MASTERMIND_USE_NEW_HUSKS)

#else
		m_HuskPrimaryWeaponItem = ""; // Don't use any weapons while in kamikaze mode.		
		m_HuskPrimaryWeaponFireMode = "";
#endif
		break;
	}

#if defined(MASTERMIND_USE_NEW_HUSKS)

	m_HuskFormationController.SelectFormationMode(formationMode, formationVariation);

#endif	

	SyncFormationHuskConfiguration();

	TrackFormationModeMismatch();
}


// ============================================================================
//	Attack over walls is allowed (if needed).
//
//	If we actually start scanning for attack possibilities then we assume that
//	the attention target has not been tested for attack over wall before.
//	This will make it safe to use, even when we lost track of the target 
//	visually because it cloaked.
//
void MastermindModuleInstance::AllowAttackOverWall()
{	
	m_AttackOverWallAllowedFlag = true;	
}


// ============================================================================
//	Attacking over walls is not allowed (if needed).
//
void MastermindModuleInstance::DisallowAttackOverWall()
{
	m_AttackOverWallAllowedFlag = false;
}


// ============================================================================
//	Lock the current formation mode.
//
//	So we are not allowed to change the formation mode now.
//
void MastermindModuleInstance::FormationModeLocked()
{
	m_FormationModeLockedFlag = true;
}


// ============================================================================
//	Unlock the current formation mode.
//
//	We are again allowed to change the formation mode.
//
void MastermindModuleInstance::FormationModeUnlocked()
{
	m_FormationModeLockedFlag = false;
}


// ============================================================================
//	Order the Husk formation to open fire.
//
void MastermindModuleInstance::HuskFormationOpenFire()
{
	m_HuskFormationController.OpenFire();
}


// ============================================================================
//	Tell the Husk formation to hold their fire.
//
void MastermindModuleInstance::HuskFormationHoldFire()
{	
	m_HuskFormationController.HoldFire();
}


// ============================================================================
//	Enable the shield (if needed).
//
void MastermindModuleInstance::EnableShield()
{
	if (m_ShieldedFlag)
	{
		return;
	}

	// Create the shield entity if it doesn't already exists yet.
	// Note: we are depending on this function being called from outside the
	// module update loop (so from a behavior for example), so that the module
	// will not complain that entities are making changes to the modules
	// because of spawning.
	IEntity* shieldEntity = GetShieldEntity();
	if (shieldEntity == NULL)
	{		
		shieldEntity = SpawnShieldEntity();
		if (shieldEntity != NULL)
		{
			m_ShieldEntityID = shieldEntity->GetId();
		}
	}	
	if (shieldEntity == NULL)
	{
		CryLog("Mastermind: Failed to spawn shield entity!");
		return;
	}

	// Make sure the shield is visible and fully recharged.
	CDeflectorShield* deflectorShield = GetDeflectorShield();
	assert(deflectorShield != NULL);
	deflectorShield->Recharged();

	AlignShieldWithOwner();

	IncBodyAlignedToTargetLock();

	m_ShieldedFlag = true;

	SendSignalForced(m_Config.m_ShieldEnabledSignal);
}


// ============================================================================
//	Disable the shield (if needed).
//
void MastermindModuleInstance::DisableShield()
{
	if (!m_ShieldedFlag)
	{
		return;
	}

	CDeflectorShield* deflectorShield = GetDeflectorShield();	
	if (deflectorShield != NULL)
	{		
		deflectorShield->Depleted();
	}

	DecBodyAlignedToTargetLock();

	m_ShieldedFlag = false;

	// The shield needs to recharge now and should not be enabled
	// before we reach this point in the future.
	ApplyShieldRechargeDelay(max(m_Config.m_ShieldRechargeDelay, 0.0f));
}


// ===========================================================================
//	Increase the 'prevent body rotation' lock counter on a	Mastermind.
//
//	As long as the lock counter >0 then we will forcefully prevent the 
//  Mastermind's body from rotating.
//
void MastermindModuleInstance::IncBodyRotationLock()
{
	if (m_PreventBodyRotationLockCount == 0)
	{
		m_BodyRotationLockForwardNormal = GetEntity()->GetWorldTM().GetColumn1();
	}
	m_PreventBodyRotationLockCount++;
}


// ===========================================================================
//	Decrease the 'prevent body rotation' lock counter on a	Mastermind.
//
//	As long as the lock counter >0 then we will forcefully prevent the 
//  Mastermind's body from rotating.
//
void MastermindModuleInstance::DecBodyRotationLock()
{
	m_PreventBodyRotationLockCount--;
}


// ============================================================================
//	Increment the 'keep body aligned to target' lock counter.
//
//	As long as the lock counter >0 then we will forcefully keep the Mastermind's
//	body aligned to its attack target.
//
void MastermindModuleInstance::IncBodyAlignedToTargetLock()
{
	m_AlignBodyToTargetLockCount++;
}


// ============================================================================
//	Decrement the 'keep body aligned to target' lock counter.
//
//	As long as the lock counter >0 then we will forcefully keep the Mastermind's
//	body aligned to its attack target.
//
void MastermindModuleInstance::DecBodyAlignedToTargetLock()
{
	m_AlignBodyToTargetLockCount--;
}


// ============================================================================
//	Configure how husks are used.
//
//	In:		The configuration.
//
void MastermindModuleInstance::SetHuskUsageConfig(const MastermindInstanceHuskUsageConfig& huskUsageConfig)
{
	m_HuskUsageConfig = huskUsageConfig;
}


// ============================================================================
//	Start the resurrection sequence.
//
//	In:		The resurrection mode.
//
void MastermindModuleInstance::StartResurrection(const ResurrectionMode resurrectionMode)
{	
	// Don't allow weapon usage until we are done with the resurrection.
#if defined(MASTERMIND_USE_NEW_HUSKS)
	SelectFormationMode(fmResurrection, fvDefault);
#else
	SetHuskPrimaryWeapons("", ""); 
#endif
	m_ResurrectionController.StartResurrection(resurrectionMode);
}


// ============================================================================
//	Finalize the resurrection process (and spawn the actually husks).
//
void MastermindModuleInstance::FinalizeResurrection()
{
	m_ResurrectionController.FinalizeResurrection();
}


// ============================================================================
//	Abort the resurrection sequence.
//
void MastermindModuleInstance::AbortResurrection()
{
	KillAllSlaveHusks();
	m_ResurrectionController.AbortResurrection();
}


// ============================================================================
//	Get the preferred resurrection target entity.
//
//  Note: We mention 'preferred' here because the Mastermind might still
//  resurrect other corpses in the mean time to send them towards the player
//  as part of a 'kamikaze' when he find some on the way.
//
//	In:		The selection filter.
//
//	Returns:	A pointer to the ressurectable candidate entity; 
//				NULL if none is available.
//
IEntity* MastermindModuleInstance::GetPreferredResurrectTargetEntity(const ResurrectionFilter resurrectionFilter)
{
	return m_ResurrectionController.GetPreferredResurrectTargetEntity(resurrectionFilter);
}


// ============================================================================
//	Get the current resurrection target.
//
//	Returns:	The entity ID of the current resurrection target; or 0 if there 
//				is none.
//
EntityId MastermindModuleInstance::GetResurrectionTargetEntityID() const
{
	return m_ResurrectionController.GetResurrectionTargetEntityID();
}


// ============================================================================
//	Set the current resurrection target.
//
//	In:		The ID of the entity that is currently targeted for resurrection
//			(0 is invalid!)
//
void MastermindModuleInstance::SetResurrectionTargetEntityID(const EntityId entityID)
{
	m_ResurrectionController.SetResurrectionTargetEntityID(entityID);
}


// ============================================================================
//	Reset the current resurrection target.
//
void MastermindModuleInstance::ResetResurrectionTargetEntityID()
{
	m_ResurrectionController.ResetResurrectionTargetEntityID();
}


// ============================================================================
//	Query if an entity is within range of the resurrection spell.
//
//	In:		The ID of the target entity (0 will abort!)
//
//	Returns:	True if the entity is within range; otherwise false.
//
bool MastermindModuleInstance::IsEntityWithinResurrectSpellRange(const EntityId entityID) const
{
	return m_ResurrectionController.IsEntityWithinResurrectSpellRange(entityID);
}


// ============================================================================
//	Event: A Husk Replenisher unregistered itself from the module.
//
//	This event is a signal that the entity is no longer available for supplying
//	husks!
//
//	In:		The ID of the Husk Replenisher entity.
//
void MastermindModuleInstance::NotifyHuskReplenisherUnregistered(const EntityId replenisherEntityID)
{
	IAISignalExtraData* extraData = gEnv->pAISystem->CreateSignalExtraData();	
	extraData->nID = replenisherEntityID;	
	SendSignalForced(m_Config.m_HuskReplenisherInvalidatedSignal, extraData);
}


// ============================================================================
//	Notification: All the reinforcements have been depleted.
//
void MastermindModuleInstance::NotifyReinforcementsDepleted()
{
	// Always disable the reinforcement request so that it is possible to restart
	// the reinforcements in panic situations (e.g.: for whatever reason the
	// Mastermind is unable to find/reach corpses to resurrect).
	RequestReinforcements(false);
}


// ============================================================================
// Stop calling in reinforcements.
//
void MastermindModuleInstance::StopRequestingReinforcements()
{
	RequestReinforcements(false);
}


// ============================================================================
//	Enable visual threat assessment.
//
//	This function should be called when we can actually see the attention 
//	target and thus assess its threat visually.
//
void MastermindModuleInstance::EnableVisualThreatAssessment()
{
	m_VisualThreatAssessmentFlag = true;
}


// ============================================================================
//	Disable visual threat assessment.
//
//	This function should be called when we can no longer see the attention 
//	target and thus NOT assess its threat visually.
//
void MastermindModuleInstance::DisableVisualThreatAssessment()
{
	m_VisualThreatAssessmentFlag = false;
}


// ============================================================================
//	Get the attention target of the owner Mastermind entity.
//
//	Returns:	The attention target or NULL if none could be obtained.
//
IAIObject* MastermindModuleInstance::GetAttentionTarget() const
{
	IEntity* ownerEntity = GetEntity();
	if (ownerEntity == NULL)
	{
		return NULL;
	}

	IAIObject* aiObject = ownerEntity->GetAI();
	if (aiObject == NULL)
	{
		return NULL;
	}
	IAIActor* aiActor = aiObject->CastToIAIActor();
	if (aiActor == NULL)
	{
		return NULL;
	}
	
	return aiActor->GetAttentionTarget();
}


// ============================================================================
//	Get the live attention target entity of the owner Mastermind entity.
//
//	This function returns a pointer to the actual entity and no just its
//	last known position in the perception system.
//
//	Returns:	The live attention target entity or NULL if none could be 
//				obtained.
//
IEntity* MastermindModuleInstance::GetLiveTargetEntity() const
{
	Agent agent(GetEntity());
	if (!agent.IsValid())
	{
		return NULL;
	}
	IAIObject* attentionAIObject = agent.GetLiveTarget();
	if (attentionAIObject == NULL)
	{
		return NULL;
	}

	return attentionAIObject->GetEntity();
}


// ============================================================================
//	Get the list of entities that should be skipped for perception testing.
//
//	In,Out:		The skip list to which to append new entries (NULL is invalid!)
//
void MastermindModuleInstance::AppendPerceptionSkipList(PhysSkipList* skipList)
{
	assert(skipList != NULL);

	IEntity* entity = NULL;
	IPhysicalEntity* physicalEntity = NULL;
	ModuleInstanceHuskInfos::const_iterator iter;
	ModuleInstanceHuskInfos::const_iterator iterEnd = m_HuskEntities.end();
	for (iter = m_HuskEntities.begin() ; iter != iterEnd ; ++iter)
	{
		entity = gEnv->pEntitySystem->GetEntity(iter->m_EntityID);
		if (entity != NULL)
		{
			physicalEntity = entity->GetPhysics();
			if (physicalEntity != NULL)
			{
				stl::push_back_unique(*skipList, physicalEntity);
			}
		}	
	}	

	// TODO: perhaps in the future we should add the weapons the Husks are wielding
	// as well?
}


// ============================================================================
//	Start charging up buffing for a target (if possible).
//
void MastermindModuleInstance::StartChargingUpBuff()
{	
	StopBuffing(); // (Just in case).

	if (!m_BuffingController.AreCandidatesAvailable())
	{
		return;
	}

	m_BuffingController.StartChargingUpBuff();
}


// ============================================================================
//	Begin applying a charged up buff.
//
void MastermindModuleInstance::ApplyChargedUpBuff()
{
	m_BuffingController.ApplyChargedUpBuff();
}


// ============================================================================
//	Stop buffing a target (if needed).
//
void MastermindModuleInstance::StopBuffing()
{
	m_BuffingController.StopBuffing();
}


EntityId MastermindModuleInstance::GetRandomBuffingCandidateEntity()
{
	return m_BuffingController.GetRandomBuffingCandidateEntity();
}


// ============================================================================
//	Notify: the weak-spot is shown by intent.
//
void MastermindModuleInstance::WeakSpotRevealed()
{
	m_WeakSpotController.Revealed();
}


// ============================================================================
//	Notify: the weak-spot is not shown by intent.
//
void MastermindModuleInstance::WeakSpotHidden()
{
	m_WeakSpotController.Hidden();
}


// ============================================================================
//	Trigger a weapon (signaling that it can fire).
//
//	In:		The weapon trigger ID (an invalid one will be ignored).
//
void MastermindModuleInstance::TriggerWeapon(const WeaponTrigger weaponTrigger)
{
	m_HuskFormationController.TriggerWeapon(weaponTrigger);
}


// ============================================================================
//	Query if the Mastermind can perform a specific attack.
//
//	In:		The attack ID (an invalid ID will abort!)
//
//	Returns:	True if the attack can be performed; otherwise false.
//
bool MastermindModuleInstance::CanPerformAttack(const Mastermind::AttackID attackID) const
{
	return m_HuskFormationController.CanPerformAttack(attackID);
}


// ============================================================================
//	Start or restart a formation attack animation.
//
//	In:		The attack ID (an invalid ID will abort!)
//
void MastermindModuleInstance::StartFormationAttackAnimation(const Mastermind::AttackID attackID)
{
	IF_UNLIKELY ( (attackID < 0) || (attackID >= Mastermind::AttackID_TotalAmount) )
	{	// We should not get here!
		assert(false);
		return;
	}

	StopFormationAttackAnimation(attackID);

	IActionController* actionController = GetActionController();
	assert(actionController != NULL);
	IF_LIKELY (actionController != NULL)
	{
		const FragmentID fragmentID = FindAttackFragmentID(actionController->GetContext(), attackID);
		IF_LIKELY (fragmentID != FRAGMENT_ID_INVALID)
		{
			CAnimationActionMastermind* animationAction = new CAnimationActionMastermind(fragmentID); 
			IF_LIKELY (animationAction != NULL)
			{
				m_FormationAttackAnimActions[attackID] = animationAction;
				actionController->Queue(*animationAction);
			}
		}
	}
}


// ============================================================================
//	Stop a formation attack animation (if needed).
//
//	In:		The attack ID (an invalid ID will abort!)
//
void MastermindModuleInstance::StopFormationAttackAnimation(const Mastermind::AttackID attackID)
{
	IF_UNLIKELY ( (attackID < 0) || (attackID >= Mastermind::AttackID_TotalAmount) )
	{	// We should not get here!
		assert(false);
		return;
	}

	IAction* animationAction = m_FormationAttackAnimActions[attackID].get();
	if (animationAction != NULL)
	{
		animationAction->ForceFinish();
		m_FormationAttackAnimActions[attackID].reset();
	}
}


// ============================================================================
//	Start charging the directed EMP.
//
void MastermindModuleInstance::StartChargingDirectedEMP()
{
	m_DirectedEMP.StartCharging();
}


// ============================================================================
//	Cancel charging the directed EMP (if needed).
//
void MastermindModuleInstance::CancelChargingDirectedEMP()
{
	m_DirectedEMP.CancelCharging();
}


// ============================================================================
//	Fire the charged directed EMP (if possible).
//
void MastermindModuleInstance::FireChargedDirectedEMP()
{
	m_DirectedEMP.FireCharged();
}


// ===========================================================================
//	Set the Mastermind's directed EMP guess offset (where to fire at).
//
//	In:		The 'guessed' direction offset (< 0.0f = left, 0.0f = dead center, > 0.0f = right).
//
void MastermindModuleInstance::SetDirectedEMPGuessOffset(const float guessOffset)
{
	m_DirectedEMPGuessOffset = guessOffset;
}


// ============================================================================
//	Query if an entity has taken up a valid position to 'guard' the Mastermind.
//
//	In:		The entity ID (0 will abort!)
//
//	Returns:	True if a valid position; otherwise false.
//
bool MastermindModuleInstance::IsValidReinforcementEntityGuardPosition(const EntityId entityID) const
{
	return m_ReinforcementGuardingController.IsValidReinforcementEntityGuardPosition(entityID);
}


// ============================================================================
//	Retrieve the position for a reinforcement entity to guard the Mastermind at.
//
//	In:		The ID of the guarding entity (0 will abort!)
//	Out:	Return-value: the guarding position in world-space (NULL is invalid!)
//
//	Returns:	True if a guarding position was returned; otherwise false.
//
bool MastermindModuleInstance::RetrieveGuardPositionForEntity(
	const EntityId guardingEntityID, Vec3* guardingWorldPos) const
{	
	return m_ReinforcementGuardingController.RetrieveGuardPositionForEntity(guardingEntityID, guardingWorldPos);
}


// ============================================================================
//	Event: The Mastermind has taken damage.
//
//	In:		The amount of damage (>= 0.0f).
//
void MastermindModuleInstance::OnDamageTaken(const float damage)
{
	assert(damage >= 0.0f);

	m_HuskFormationController.OnDamageTaken(damage);
}


void MastermindModuleInstance::StartMindGame()
{
	m_MindGame.StartMindGame();
}


void  MastermindModuleInstance::StopMindGameHandLinkEffect()
{
	// This was an animation driven event. Now everything is converted
	// into FlowGraph. Just keeping this here in case we still do need it.
}


void MastermindModuleInstance::EndMindGame()
{
	m_MindGame.EndMindGame();
}


void MastermindModuleInstance::EnablePlayerHandsDischargeBeamEffect(const bool enableFlag)
{
	m_MindGame.EnablePlayerHandsDischargeBeamEffect(enableFlag);
}


void MastermindModuleInstance::EnablePlayerHandsSappingEnergyEffect(const bool enableFlag)
{
	m_MindGame.EnablePlayerHandsSappingEnergyEffect(enableFlag);
}


void MastermindModuleInstance::EnablePlayerTractorBeamEffect(const bool enableFlag)
{
	m_MindGame.EnablePlayerTractorBeamEffect(enableFlag);
}


// ============================================================================
//	Get the owner entity's skeleton pose.
//
//	Returns:	The skeleton pose or NULL if it could not be obtained.
//
ISkeletonPose* MastermindModuleInstance::GetSkeletonPose() const
{
	return GetSkeletonPose(GetEntity());
}
IDefaultSkeleton* MastermindModuleInstance::GetCharacterModelSkeleton() const
{
	return GetCharacterModelSkeleton(GetEntity());
}


// ============================================================================
//	Get an entity's skeleton pose.
//
//	In:		The entity (NULL will abort!)
//
//	Returns:	The skeleton pose or NULL if it could not be obtained.
//
ISkeletonPose* MastermindModuleInstance::GetSkeletonPose(IEntity* entity) const
{
	if (entity == NULL)
	{
		return NULL;
	}
	ICharacterInstance* character = entity->GetCharacter(0);
	if (character == NULL)
	{
		return NULL;
	}
	return character->GetISkeletonPose();
}

IDefaultSkeleton* MastermindModuleInstance::GetCharacterModelSkeleton(IEntity* entity) const
{
	if (entity == NULL)
	{
		return NULL;
	}
	ICharacterInstance* character = entity->GetCharacter(0);
	if (character == NULL)
	{
		return NULL;
	}
	return &character->GetIDefaultSkeleton();
}


// ============================================================================
//	Notify the Mastermind we 'sensed' a hostile entity with the Directed EMP.
//
//	In:		The entity we sensed (NULL is invalid!)
//
void MastermindModuleInstance::EnemySensedByDirectedEMP(const IEntity* entity)
{
	assert(entity != NULL);

	IEntity* liveTargetEntity = GetLiveTargetEntity();
	if (liveTargetEntity != NULL)
	{
		if (liveTargetEntity == entity)
		{	// Update the last know position just in case the Mastermind can 
			// still not see it (this will make him make better guesses as
			// where the player is now). Yes this is basically cheating, but
			// then again, the Mastermind is evil and doesn't like to play
			// fair.
			TrackLastKnownAttentionTargetPos();
		}
	}	

	IAISignalExtraData* extraData = gEnv->pAISystem->CreateSignalExtraData();	
	extraData->nID = entity->GetId();
	extraData->point = entity->GetWorldPos();
	SendSignalForced("OnEnemySensedByDirectedEMP", extraData);
}


// ============================================================================
//	Get the Husk entity extension.
//
//	In:			The entity ID of the husk (0 will abort!)
//
//	Returns:	A pointer to the Husk entity extension or NULL if it could
//				not be obtained.
//
MastermindHusk::CMastermindHuskEntity *MastermindModuleInstance::GetHuskEntityExtension(
	const EntityId entityID) const
{
	if (entityID == (EntityId)0)
	{
		return NULL;
	}

	const IEntity* entity = gEnv->pEntitySystem->GetEntity(entityID);
	return GetHuskEntityExtension(entity);
}


// ============================================================================
//	Get the Husk entity extension.
//
//	In:			A pointer to the Mastermind Husk entity (NULL will abort!)
//
//	Returns:	A pointer to the Husk entity extension or NULL if it could
//				not be obtained.
//
MastermindHusk::CMastermindHuskEntity *MastermindModuleInstance::GetHuskEntityExtension(
	const IEntity* entity) const
{
	if (entity == NULL)
	{
		return NULL;
	}

	CGameObject* gameObject = (CGameObject*)(entity->GetProxy(ENTITY_PROXY_USER));
	if (gameObject == NULL)
	{
		return NULL;
	}

	IGameObjectExtension* gameObjectExtension = gameObject->QueryExtension("MastermindHuskCheap");
	if (gameObjectExtension == NULL)
	{
		assert(false);
		return NULL;
	}

	return (MastermindHusk::CMastermindHuskEntity*)gameObjectExtension;
}


// ============================================================================
//	Get the player entity.
//
//	Returns:	The player entity or NULL if it could not be obtained.
//
IEntity* MastermindModuleInstance::GetPlayerEntity() const
{
	IEntity* entity = gEnv->pEntitySystem->GetEntity(g_pGame->GetIGameFramework()->GetClientActorId());
	assert(entity != NULL);
	return entity;
}


// ============================================================================
//	Query if the instance has already recieved an Update().
//
//	Returns:	True if an Update() was already recieved; otherwise false.
//
bool MastermindModuleInstance::HasInstanceRecievedUpdate() const
{
	return (m_SpawnedTimeIndex >= 0.0f);
}


// ============================================================================
//	'Forcefully' send a signal (even if the AI actor has not been
//	enabled/activated yet.
//
//	Sometimes, the Mastermind entity is not activated yet during its first 
//	update. That can for example occur when it is not yet visible. Thus, we
//	need to make sure that the signals we send will actually arrive at the 
//	behavior system.
//
//	In:		The signal name (NULL is invalid!)
//	In:		Pointer to optional signal context data that will be send to the
//			Lua scripting (NULL will ignore).
//
void MastermindModuleInstance::SendSignalForced(
	const char* signalName, IAISignalExtraData* signalExtraData /* = NULL */)
{
	SendSignal(signalName, signalExtraData, AISIGNAL_INCLUDE_DISABLED);
}


// ============================================================================
//	Event: The resurrection sequence has been completed.
//
void MastermindModuleInstance::ResurrectionSequenceCompleted()
{	
}


// ============================================================================
//	Spawn a husk entity.
//
//	In:		The source entity (from which the husk is 'created' so to speak)
//			(NULL if unknown).
//	In:		The start position (in world-space).
//	In:		The start orientation (in world-space).
//
//	Returns:	The entity ID of the spawned husk or 0 if we could not
//				spawn any.
//
EntityId MastermindModuleInstance::SpawnHusk(
	IEntity* sourceEntity, const Vec3& startPos, const Quat& startRotation)
{
	CryFixedStringT<20> newEntityName;
	newEntityName.Format("Husk%u", gGameAIEnv.mastermindModule->GenerateHuskNameID());

	SEntitySpawnParams spawnParams;		
	spawnParams.bStaticEntityId = false;		
#if defined(MASTERMIND_USE_NEW_HUSKS)
	spawnParams.pArchetype = gEnv->pEntitySystem->LoadEntityArchetype("Characters.Ceph\\Husk.MastermindHuskCheap");
#else
	spawnParams.pArchetype = gEnv->pEntitySystem->LoadEntityArchetype("Characters.Ceph\\Husk.HuskSlave");
#endif
	CRY_ASSERT_MESSAGE(spawnParams.pArchetype != NULL, "Unable to load Husk entity archetype!");
	spawnParams.vPosition = startPos;
	spawnParams.qRotation = startRotation;
	spawnParams.sName = newEntityName.c_str();
	spawnParams.pUserData = 0;

	IEntity	*newEntity = gEnv->pEntitySystem->SpawnEntity(spawnParams);
	if (newEntity == NULL)
	{
		CRY_ASSERT_MESSAGE(false, "Failed to spawn Husk!");
		return (EntityId)0;
	}	

#if !defined(MASTERMIND_USE_NEW_HUSKS)

	m_JointController.SyncHuskJointTranslation(newEntity);

#endif

	// Let the new husk join the group of the mastermind so that they 
	// share perception information and such.
	IEntity* instanceOwnerEntity = GetEntity();
	assert(instanceOwnerEntity != NULL);
	int ownerEntityGroupID = instanceOwnerEntity->GetAI()->GetGroupId();
#if defined(MASTERMIND_EDITOR_ONLY)
	if (ownerEntityGroupID == 0)
	{
		CryLog("Mastermind %s has group ID 0 and thus its Husks cannot join it for shared perception!",
			instanceOwnerEntity->GetName());
	}
#endif	
	newEntity->GetAI()->SetGroupId(ownerEntityGroupID);

	RegisterSlaveHusk(newEntity);

#if defined(MASTERMIND_USE_NEW_HUSKS)

	MastermindHusk::CMastermindHuskEntity* huskExtention = GetHuskEntityExtension(newEntity);
	assert(huskExtention != NULL);
	if (huskExtention != NULL)
	{
		huskExtention->FormationPoseUpdated(startPos, startRotation);
		huskExtention->SetAttackMode(MastermindHusk::AttackMode_Disabled);
	}
	
#else

	IActorSystem *actorSystem = g_pGame->GetIGameFramework()->GetIActorSystem();
	CActor* actor = (CActor *)(actorSystem->GetActor(newEntity->GetId()));
	actor->SelectItemByName("", // No weapon selected.
		false,	// Don't keep item history.
		true);	// Fast item selection.

#endif

#if defined(MASTERMIND_EDITOR_ONLY)	
	gGameAIEnv.mastermindModule->EditorOnlyReportSpawnedEntity(newEntity->GetId());
#endif

	return newEntity->GetId();
}


//<<< spruit: deprecated!
// ============================================================================
//	Fixate the Husk entities at their spawn positions.
//
void MastermindModuleInstance::FixateHuskEntityAtSpawnPositionsIfNotInFormation()
{
	IEntity* entity;
	ModuleInstanceHuskInfos::const_iterator entityIter;
	ModuleInstanceHuskInfos::const_iterator entityIterEnd = m_HuskEntities.end();
	for (entityIter = m_HuskEntities.begin() ; entityIter != entityIterEnd ; ++entityIter)
	{
		if (entityIter->m_StateID != ModuleInstanceHuskInfo::sidInFormation)
		{
			entity = gEnv->pEntitySystem->GetEntity(entityIter->m_EntityID);
			if (entity != NULL)
			{
				assert(entityIter->m_SpawnedWorldPos.IsValid());
				entity->SetPos(entityIter->m_SpawnedWorldPos);
			}
		}
	}
}


// ============================================================================
//	Set the Husk movement smoothing factor.
//
//	In:		The movement smoothing factor (within the range of [0.0f .. 1.0f]).
//			Also see ModuleInstanceHuskInfo::m_MovementSmoothingFactor.
//	In:		The smoothing factor will only be modified for Husks that are in the
//			the specified mode (if sidUndefined is specified then all Husks
//			will be affected).
//
void MastermindModuleInstance::SetHuskMovementSmoothingFactor(
	const float smoothingFactor, 
	ModuleInstanceHuskInfo::StateID formationStateFilter /* = ModuleInstanceHuskInfo::sidUndefined */)
{
	assert(NumberValid(smoothingFactor));

	ModuleInstanceHuskInfos::iterator huskIter;
	ModuleInstanceHuskInfos::iterator huskIterEnd = m_HuskEntities.end();
	for (huskIter = m_HuskEntities.begin() ; huskIter != huskIterEnd ; ++huskIter)
	{
		if ( (formationStateFilter == ModuleInstanceHuskInfo::sidUndefined) || 
			(huskIter->m_StateID == formationStateFilter) )
		{
			huskIter->m_MovementSmoothingFactor = smoothingFactor;
		}
	}
}


// ============================================================================
//	Apply the default formation distribution after resurrection.
//
void MastermindModuleInstance::ApplyDefaultFormationDistributionAfterResurrection()
{
	m_HuskFormationController.ApplyDefaultFormationDistributionAfterResurrection();
}


// ============================================================================
//  Notify all Husks that they are being pulled into the Mastermind's
//  formation.
//
void MastermindModuleInstance::AllHusksAreBeingPulledIntoFormation()
{	
	ModuleInstanceHuskInfos::const_iterator huskIter;
	ModuleInstanceHuskInfos::const_iterator huskEndIter = m_HuskEntities.end();
	for (huskIter = m_HuskEntities.begin() ; huskIter != huskEndIter ; ++huskIter)
	{
		const EntityId huskEntityID = huskIter->m_EntityID;

		MastermindHusk::CMastermindHuskEntity *huskEntityExtention = GetHuskEntityExtension(huskEntityID);
		if (huskEntityExtention != NULL)
		{
			if ( !(huskEntityExtention->IsDead()) )
			{				
				huskEntityExtention->BeingPulledIntoMastermindsFormation();
			}
		}
	}
}


// ============================================================================
//	Get the formation joint index of a Husk.
//
//	In:		The entity ID of the Husk (0 will abort!)
//
//	Returns:	The Husk's formation joint index or -1 if it could not be found.
//
FormationJointIndex MastermindModuleInstance::GetFormationJointIndexOfHusk(const EntityId entityID) const
{
	if (entityID == (EntityId)0)
	{
		return (FormationJointIndex)-1;
	}

	ModuleInstanceHuskInfos::const_iterator huskInfoIter = FindHuskEntityIter(entityID);
	if (huskInfoIter == m_HuskEntities.end())
	{
		return (FormationJointIndex)-1;
	}

	return huskInfoIter->m_FormationJointIndex;
}


// ============================================================================
//	Retrieve the world-space position of a Husk entity as is seen visually
//  as its 'pivot' in the formation.
//
//	Basically this function is used to counter any offsets of the root bone in the
//	animation.
//
//	In:		The Husk entity (NULL will abort!)
//	Out:	The corresponding position in world-space (NULL is invalid!)
//
//	Returns:	True if a valid position was returned; otherwise false.
//
bool MastermindModuleInstance::RetrieveVisualFormationPivotOfHuskEntity(
	const IEntity* entity, Vec3* worldPos) const
{
	assert(worldPos != NULL);

	if (entity == NULL)
	{
		return false;
	}

	*worldPos = entity->GetWorldPos() - m_JointController.GetInverseHuskRootJointTranslation();
	return true;
}


// ============================================================================
//	Pick a random husk that has specified attack modes.
//
//	In:		The current attack mode to look for (AttackMode_Undefined will abort!)
//	In:		The desired attack mode to look for (AttackMode_Undefined will abort!)
//
//	Returns:	The entity ID of the husk that was picked or 0 if none could be found.
//
EntityId MastermindModuleInstance::PickRandomHuskWithAttackModes(
	const MastermindHusk::AttackMode currentAttackMode, 
	const MastermindHusk::AttackMode desiredAttackMode)
{	
	IncLockCounter();
	const EntityId entityID = PickRandomHuskWithAttackModesHelper(
		currentAttackMode, desiredAttackMode);
	DecLockCounter();
	return entityID;
}


// ============================================================================
//	Set the damage reduction factor for all Husks that are in the formation
//	and not in kamikaze.
//
//	In:		The damage reduction factor (must be a value in the range of
//			[0.0f .. 1.0f], with 0.0f = full damage reduction).
//
void MastermindModuleInstance::SetNonDetachedHuskDamageReductionFactors(const float damageReductionFactor) const
{
	ModuleInstanceHuskInfos::const_iterator entityIter;
	ModuleInstanceHuskInfos::const_iterator entityIterEnd = m_HuskEntities.end();
	for (entityIter = m_HuskEntities.begin() ; entityIter != entityIterEnd ; ++entityIter)
	{
		if (entityIter->m_StateID != ModuleInstanceHuskInfo::sidDetached)
		{
			SetHuskDamageReductionFactor(entityIter->m_EntityID, damageReductionFactor);
		}
	}
}


void MastermindModuleInstance::ButtonMashingPrepare()
{
	m_MindGame.ButtonMashingPrepare();	
}


void MastermindModuleInstance::ButtonMashingBegin()
{
	m_MindGame.ButtonMashingBegin();
}


void MastermindModuleInstance::ButtonMashingProgress(const float progress)
{
	m_MindGame.ButtonMashingProgress(progress);
}


void MastermindModuleInstance::ButtonMashingEnd(const bool playerWonFlag)
{
	m_MindGame.ButtonMashingEnd(playerWonFlag);
}


void MastermindModuleInstance::HuskEntityStartedKamikazeMovement(MastermindHusk::CMastermindHuskEntity* huskEntity)
{
	SendSignalForced("OnHuskStartedKamikazeMovement");
}


// ============================================================================
//	Track mismatches between the currently selected Husk formation and the
//  preferred Husk formation.
//
void MastermindModuleInstance::TrackFormationModeMismatch()
{
	if (GetFormationMode() != m_PreferredFormationMode)
	{
		SendSignalForced(m_Config.m_FormationPreferenceChangedSignal);
	}
	else
	{
		SendSignalForced(m_Config.m_FormationPreferenceMatchedSignal);
	}
}


// ============================================================================
//	Synchronize the configuration of all Husks with the current formation.
//
//	The reason we have a separate function for this is so that we can
//	call it when the formation changes or when new Husks have been spawned
//	and they need to also adopt the latest formation related settings.
//
void MastermindModuleInstance::SyncFormationHuskConfiguration()
{	
#if defined(MASTERMIND_USE_NEW_HUSKS)
	
#else
	SetHuskPrimaryWeapons(m_HuskPrimaryWeaponItem, m_HuskPrimaryWeaponFireMode);
#endif	
	if (m_HuskTrailsEffectFlag)
	{
		EnableHuskTrails();
	}
	else
	{
		DisableHuskTrails();
	}
}


// ============================================================================
//	Query if the formation mode is currently locked.
//
//	Returns:	True if we are currently not allowed to change the formation
//				mode; false if allowed.
//
bool MastermindModuleInstance::IsFormationModeChangeAllowed() const
{
	if (m_FormationModeLockedFlag)
	{
		return false;
	}

	if (m_DirectedEMP.IsRunning())
	{
		return false;
	}
	
	return true;
}


// ============================================================================
//	Update all the husk formation positions.
//
//	In:		The amount of time that has elapsed since the last frame (>= 0.0f)
//			(in seconds).
//
void MastermindModuleInstance::UpdateAllHuskFormationPositions(float frameTime)
{
	FUNCTION_PROFILER(GetISystem(), PROFILE_AI);

	m_LockCounter++;
	UpdateAllHuskFormationPositionsHelper(frameTime);
	m_LockCounter--;
}


// ============================================================================
//	Helper: Update all the husk formation positions.
//
//	In:		The amount of time that has elapsed since the last frame (>= 0.0f)
//			(in seconds).
//
void MastermindModuleInstance::UpdateAllHuskFormationPositionsHelper(float frameTime)
{
	IEntity* ownerEntity = GetEntity();
	assert(ownerEntity != NULL);

	// For now the formation will just slowly rotate around the Mastermind.
	m_HuskFormationRotationAngle =
		AngleModRad(m_HuskFormationRotationAngle + (m_FormationAngularVelocity * frameTime));

	Vec3 formationPivotPos = ownerEntity->GetWorldPos() + m_HuskFormationPivotOffset;
	
	m_FormationOriAngle = AngleModRad(m_FormationOriAngle + (m_FormationOriAngularVelocity * frameTime));

	const FormationMode formationMode = GetFormationMode();

	Quat formationOri;
	if (formationMode != fmFlux)
	{	
		formationOri = Quat::CreateRotationZ(m_FormationOriAngle);
	}
	else
	{	// The 'flux' formation should always align with the mastermind.
		formationOri = GetEntity()->GetWorldRotation();
	}
	
	const ModuleInstanceFormationInfo formationInfo(
		m_HuskEntities.size(),
		frameTime,		
		formationPivotPos,
		formationOri.GetColumn0(), 
		formationOri.GetColumn1(),
		formationOri.GetColumn2());

	size_t formationIndex = (size_t)0;
	ModuleInstanceHuskInfos::iterator huskIter;
	ModuleInstanceHuskInfos::iterator huskEndIter = m_HuskEntities.end();
	for (huskIter = m_HuskEntities.begin() ; huskIter != huskEndIter ; ++huskIter)
	{		
		if (huskIter->m_StateID != ModuleInstanceHuskInfo::sidDetached)
		{
			UpdateHuskFormationPose(
				*huskIter,
				frameTime,
				formationInfo,
				formationIndex);
		}
		formationIndex++;
	}
}


// ============================================================================
//	Update the formation pose of a husk.
//
//	In,out:	The husk information.
//	In:		The amount of time that has passed since the last update (>= 0.0f)
//			(in seconds).
//	In:		The formation information.
//	In:		The index of the husk in the formation (>= 0).
//
void MastermindModuleInstance::UpdateHuskFormationPose(
	ModuleInstanceHuskInfo& huskInfo,
	const float frameTime,
	const ModuleInstanceFormationInfo& formationInfo,
	const size_t formationIndex)
{
	IEntity* entity = gEnv->pEntitySystem->GetEntity(huskInfo.m_EntityID);
	IF_UNLIKELY (entity == NULL)
	{
		return;
	}	

#if defined(MASTERMIND_USE_NEW_HUSKS)

	MastermindHusk::CMastermindHuskEntity* entityExtension = GetHuskEntityExtension(entity);
	IF_UNLIKELY (entityExtension == NULL)
	{
		assert(false);
		return;
	}

#endif
	Vec3 forcedLookAtDir(ZERO);
	Vec3 newPos;
	Quat newOrientation;

	// Allow the resurrection controller to control the positions of the husks during the resurrection.
	bool useResurrectionPoseFlag = false;
	ModuleInstanceResurrection::FormationPoseControl resurrectionPoseControl = 
		m_ResurrectionController.RetrieveHuskFormationPose(entity, entityExtension, &newPos, &newOrientation);
	switch (resurrectionPoseControl)
	{
	case ModuleInstanceResurrection::FormationPoseControl_NoMovementAllowed:
		return;

	case ModuleInstanceResurrection::FormationPoseControl_ResurrectionControlledStrict:
		return;

	case ModuleInstanceResurrection::FormationPoseControl_ResurrectionControlledLoose:
		useResurrectionPoseFlag = true;
		break;

	case ModuleInstanceResurrection::FormationPoseControl_NotInControl:
		break;

	default:
		// We should never get here!
		assert(false);
		useResurrectionPoseFlag = false;
		break;
	}
	if (useResurrectionPoseFlag)
	{
		newPos += m_JointController.GetInverseHuskRootJointTranslation();
	}
	else
	{
		const FormationMode formationMode = GetFormationMode();
		switch (formationMode)
		{
		default:
			// We should never get here!
			assert(false);
			return;

		case fmUndefined:
			return;

		case fmFlux:
		case fmGuard:
		case fmShield:
			if (!m_JointController.RetrieveHuskFormationPoseFromJoint(
				entity, huskInfo, formationInfo, formationIndex, &newPos, &newOrientation))
			{	// (Back-up system, used for prototyping).
				RetrieveDefensiveHuskFormationPose(
					entity, huskInfo, formationInfo, formationIndex, &newPos, &newOrientation);
			}
		
			// Force the entity to face the look direction (regardless of what the AI system may want).
			forcedLookAtDir = newOrientation.GetColumn1();
			break;

		case fmResurrection:
		case fmNormal:
		case fmRaised:
		case fmKamikaze:
			huskInfo.m_Offensive.Progress(frameTime);
			if (!m_JointController.RetrieveHuskFormationPoseFromJoint(
				entity, huskInfo, formationInfo, formationIndex, &newPos, &newOrientation))
			{	// (Back-up system, used for prototyping).
				RetrieveOffensiveHuskFormationPose(
					entity, huskInfo, formationInfo, formationIndex, &newPos, &newOrientation);
			}
			break;
		}
	}

	// Make sure the Husks keep a minimal distance from the Mastermind to
	// prevent clipping.
	if (!useResurrectionPoseFlag)
	{
		AdjustHuskPivotToPreventClipping(&newPos);	
	}

#if defined(MASTERMIND_USE_NEW_HUSKS)
	
	IF_UNLIKELY (entityExtension != NULL)
	{
		entityExtension->FormationPoseUpdated(newPos, newOrientation);
	}

#else

	//Matrix34 worldMatrix;
	//worldMatrix.Set(Vec3Constants<float>::fVec3_One, newOrientation, newPos);	
	//entity->SetWorldTM(worldMatrix);	
	// For now we'll do it like this because the AI system will turn the Husk
	// (in the XY plane only), and the gun IK will not go all haywire.	
	if (newPos.IsValid())
	{
		entity->SetPos(newPos);	
	}
	else
	{
		CryLogAlways("Unable to obtain valid position for Husk '%s'", entity->GetName());
	}


	// NOTE: The look at direction will actually be stored as a look at position,
	// relative to the current entity position, so that is way we have to apply
	// it _after_ we have updated the entity's position.
	if (!forcedLookAtDir.IsZero())
	{
		entity->GetAI()->CastToIAIActor()->SetLookAtDir(forcedLookAtDir); 
	}
	else
	{	// We must reset the look-at position or otherwise the targeting
		// module will not fire at its aim target because it thinks it
		// needs to look at a different 'attention target' (which
		// may have been specified by a previous look at command).
		entity->GetAI()->CastToIAIActor()->ResetLookAt();
	}

#endif
}


// ============================================================================
//	Adjust a Husk pivot position so that it doesn't clip with the Mastermind.
//
//	In,out:		The husk pivot world-space position that may need adjustment
//				(NULL is invalid!)
void MastermindModuleInstance::AdjustHuskPivotToPreventClipping(Vec3* huskPivotPos) const
{
	assert(huskPivotPos != NULL);	

	const Vec3& mastermindPivotPos = GetEntity()->GetWorldPos();

	const float minWorldZ = mastermindPivotPos.z + m_Config.m_HuskClipPreventionMinHeight;

	// TODO:
	// For now we just push the Husks outside a sphere at the Mastermind's pivot.
	// When we have all the final animations in we can make it better if needed.
	Vec3 adjustedHuskPivotPos = *huskPivotPos;
	Vec3 towardsHuskVector = adjustedHuskPivotPos - mastermindPivotPos;
	const float distanceToHuskSq = towardsHuskVector.GetLengthSquaredFloat();
	if (distanceToHuskSq < m_HuskClipPreventionRadiusSq)
	{
		const float distanceToHusk = sqrt_tpl(distanceToHuskSq);
		if (distanceToHusk == 0.0f)
		{
			adjustedHuskPivotPos.z = minWorldZ;
		}
		else
		{
			towardsHuskVector *= (m_Config.m_HuskClipPreventionRadius / distanceToHusk);
			if (towardsHuskVector.IsZero())
			{
				adjustedHuskPivotPos.z = minWorldZ;
			}
			else
			{
				adjustedHuskPivotPos = *huskPivotPos + towardsHuskVector;
			}
		}
	}
	
	if (adjustedHuskPivotPos.z < minWorldZ)
	{
		adjustedHuskPivotPos.z = minWorldZ;
	}
	*huskPivotPos = adjustedHuskPivotPos;
}


//<<<< deprecated?
// ============================================================================
//	Retrieve the defensive formation pose for a Husk.
//
//	In:		The Husk entity (NULL is invalid!)
//	In:		The formation information.
//	In:		The index of the husk in the formation (>= 0).
//	Out:	The resulting position (in world-space) (NULL is invalid!)
//	Out:	The resulting orientation (in world-space) (NULL is invalid!)
//	
void MastermindModuleInstance::RetrieveDefensiveHuskFormationPose(
	IEntity* entity,
	const ModuleInstanceHuskInfo& huskInfo,
	const ModuleInstanceFormationInfo& formationInfo,
	const size_t formationIndex,
	Vec3* resultPos, Quat* resultOrientation) const
{
	assert(resultPos != NULL);
	assert(resultOrientation != NULL);

	// The target position is basically circling around the formation pivot position.
	const float angle = AngleModRad(
		m_HuskFormationRotationAngle + (gf_PI2 * ((float)formationIndex)/((float)formationInfo.m_HusksAmount)));
	const Vec3 formationOffset(cos_tpl(angle) * m_HuskFormationRadius, sin_tpl(angle) * m_HuskFormationRadius, 0.0f);
	const Vec3 destPos = formationInfo.m_PivotPos + formationOffset + m_JointController.GetInverseHuskRootJointTranslation();
	const Vec3 oldPos = entity->GetPos();
	const Vec3 towardsDestDir = destPos - oldPos;
	const Vec3 newPos = oldPos + (towardsDestDir * huskInfo.m_MovementSmoothingFactor);
	*resultPos = newPos;

	// Construct an outwards aimed vector in the XY plane.
	*resultOrientation = entity->GetRotation();
	Vec3 bodyDir =  newPos - formationInfo.m_PivotPos;
	bodyDir.z = 0.0f;
	if (bodyDir.NormalizeSafe() > 0.0f)
	{	// Do not rotate when the Husk is accidentally at the exact same position
		// as the formation pivot (or above/below it).
		resultOrientation->SetRotationVDir(bodyDir);	
	}	
}


//<<<< deprecated?
// ============================================================================
//	Retrieve the defensive formation pose for a Husk.
//
//	In:		The Husk entity (NULL is invalid!)
//	In:		The formation information.
//	In:		The index of the husk in the formation (>= 0).
//	Out:	The resulting position (in world-space).
//	Out:	The resulting orientation (in world-space).
//	
void MastermindModuleInstance::RetrieveOffensiveHuskFormationPose(
	IEntity* entity,
	const ModuleInstanceHuskInfo& huskInfo,
	const ModuleInstanceFormationInfo& formationInfo,
	const size_t formationIndex,
	Vec3* resultPos, Quat* resultOrientation) const
{
	assert(resultPos != NULL);
	assert(resultOrientation != NULL);

	IEntity* ownerEntity = GetEntity();
	assert(ownerEntity != NULL);

	// The target position is basically circling around the formation pivot position
	// like an atom.

	// 'Odd' indices will rotate in the opposite direction and have their planes tilted
	// in the opposite direction.
	const bool evenFormationIndexFlag = ((formationIndex & 1) == 0);
	float baseAngle = 0.0f;
	if (evenFormationIndexFlag)
	{
		baseAngle = +m_HuskFormationRotationAngle;
	}
	else
	{
		baseAngle = -(m_HuskFormationRotationAngle + gf_PI);
	}	
	const int formationIndexDiv2 = formationIndex >> 1;
	const int husksAmountDiv2 = formationInfo.m_HusksAmount >> 1;
	float halfCircleOffsetParametric = 0.0f;
	if (husksAmountDiv2 > 0)
	{
		halfCircleOffsetParametric = ((float)formationIndexDiv2)/((float)husksAmountDiv2);
	}
	const float orbitalAngle = AngleModRad(
		baseAngle + (gf_PI2 * halfCircleOffsetParametric));

	// Determine how many 'orbits' we will have (upwards rounding).
	const size_t orbitsAmount = ((formationInfo.m_HusksAmount + (formationInfo.m_HusksAmount & 1)) >> 1);
	size_t orbitsAmountMinus1 = orbitsAmount - 1u;
	if (orbitsAmountMinus1 <= 0u)
	{
		orbitsAmountMinus1 = 1u;
	}
	const int orbitIndex = (formationIndex >> 1);
	
	float planeOffsetAngle = g_HuskFormationOfsPlaneMaxAngle * ((float)orbitIndex) / ((float)orbitsAmountMinus1);
	if (evenFormationIndexFlag)
	{
		planeOffsetAngle = -planeOffsetAngle;
	}
	planeOffsetAngle = AngleModRad(planeOffsetAngle);

	Vec3 orbitPlaneU = (formationInfo.m_OriUpwardNormal * sin_tpl(planeOffsetAngle)) + (formationInfo.m_OriRightNormal * cos_tpl(planeOffsetAngle));
	orbitPlaneU.NormalizeSafe();
	const Vec3& orbitPlaneV = formationInfo.m_OriForwardNormal;

	// And construct the resulting position inside the plane.	
	const float interpol = (sin_tpl(huskInfo.m_Offensive.m_RadiusWobbleAngle) + 1.0f) / 2.0f;
	const float radius = g_HuskFormationOfsRadiusMin + ((g_HuskFormationOfsRadiusMax - g_HuskFormationOfsRadiusMin) * interpol);

	const Vec3 destPos = 
		formationInfo.m_PivotPos + 
		(orbitPlaneU * cos_tpl(orbitalAngle) * radius) +
		(orbitPlaneV * sin_tpl(orbitalAngle) * radius) +
		m_JointController.GetInverseHuskRootJointTranslation();
	const Vec3 oldPos = entity->GetPos();
	const Vec3 towardsDestDir = destPos - oldPos;
	const Vec3 newPos = oldPos + (towardsDestDir * huskInfo.m_MovementSmoothingFactor);
	*resultPos = newPos;

	// And then construct the rotation.
	ConstructHuskAimAtAttentionTargetOrientation(entity, resultOrientation, &newPos);
}


// <<< spruit: deprecated
// ============================================================================
//	Retrieve the flux formation pose for a Husk.
//
//	In:		The Husk entity (NULL is invalid!)
//	In:		The formation information.
//	In:		The index of the husk in the formation (>= 0).
//	Out:	The resulting position (in world-space).
//	Out:	The resulting orientation (in world-space).
//	
void MastermindModuleInstance::RetrieveFluxHuskFormationPose(
	IEntity* entity,
	const ModuleInstanceHuskInfo& huskInfo,
	const ModuleInstanceFormationInfo& formationInfo,
	const size_t formationIndex,
	Vec3* resultPos, Quat* resultOrientation) const
{
	assert(resultPos != NULL);
	assert(resultOrientation != NULL);

	IEntity* ownerEntity = GetEntity();
	assert(ownerEntity != NULL);

	// The target position is basically circling around the formation pivot position
	// like an atom.

	// 'Odd' indices will rotate in the opposite direction and have their planes tilted
	// in the opposite direction.
	const bool evenFormationIndexFlag = ((formationIndex & 1) == 0);
	float baseAngle = 0.0f;
	if (evenFormationIndexFlag)
	{
		baseAngle = +m_HuskFormationRotationAngle;
	}
	else
	{
		baseAngle = -(m_HuskFormationRotationAngle + gf_PI);
	}	
	const int formationIndexDiv2 = formationIndex >> 1;
	const int husksAmountDiv2 = formationInfo.m_HusksAmount >> 1;
	float halfCircleOffsetParametric = 0.0f;
	if (husksAmountDiv2 > 0)
	{
		halfCircleOffsetParametric = ((float)formationIndexDiv2)/((float)husksAmountDiv2);
	}
	const float orbitalAngle = AngleModRad(
		baseAngle + (gf_PI2 * halfCircleOffsetParametric));

	float planeOffsetAngle = g_HuskFormationFluxPlaneMaxAngle;
	if (evenFormationIndexFlag)
	{
		planeOffsetAngle = -planeOffsetAngle;
	}
	planeOffsetAngle = AngleModRad(planeOffsetAngle);

	Vec3 orbitPlaneU = (formationInfo.m_OriUpwardNormal * sin_tpl(planeOffsetAngle)) + (formationInfo.m_OriRightNormal * cos_tpl(planeOffsetAngle));
	orbitPlaneU.NormalizeSafe();
	const Vec3& orbitPlaneV = formationInfo.m_OriForwardNormal;

	// And construct the resulting position inside the plane.		
	const float radius = m_HuskFormationRadius;

	const Vec3 destPos = 
		formationInfo.m_PivotPos + 
		(orbitPlaneU * cos_tpl(orbitalAngle) * radius) +
		(orbitPlaneV * sin_tpl(orbitalAngle) * radius) +
		m_JointController.GetInverseHuskRootJointTranslation();
	const Vec3 oldPos = entity->GetPos();
	const Vec3 towardsDestDir = destPos - oldPos;
	const Vec3 newPos = oldPos + (towardsDestDir * huskInfo.m_MovementSmoothingFactor);
	*resultPos = newPos;

	// And then construct the rotation.
	ConstructHuskAimAtAttentionTargetOrientation(entity, resultOrientation, &newPos);
}


// ============================================================================
//	Construct an 'aim at attention target' orientation for a Husk entity.
//
//	In:		The Husk entity (NULL is invalid!)
//	Out:	The resulting world-space orientation (if there was no attention
//			target then the orientation of the entity is simply returned).
//	In:		An entity world-space position override (or NULL if we should just
//			take the world-space position from the entity directly).
//
void MastermindModuleInstance::ConstructHuskAimAtAttentionTargetOrientation(
	IEntity* entity, Quat* resultWorldOrientation, const Vec3* overrideEntityWorldPos /* = NULL */) const
{	
	assert(resultWorldOrientation != NULL);

	*resultWorldOrientation = entity->GetRotation();

	IAIObject* aiObject = entity->GetAI();
	assert(aiObject != NULL);	
	IAIActor* aiActor = aiObject->CastToIAIActor();
	if (aiActor == NULL)
	{
		return;
	}

	// Determine where the entity is/(will be) located.
	Vec3 entityWorlPos;
	if (overrideEntityWorldPos == NULL)
	{
		entityWorlPos = entity->GetWorldPos();
	}
	else
	{
		entityWorlPos = *overrideEntityWorldPos;
	}
	
	// Always aim for the current attention target.
	IAIObject* attentationTarget = aiActor->GetAttentionTarget();
	if (attentationTarget == NULL)
	{	// If there is no target then just don't rotate.
		return;
	}
	Vec3 bodyDir = attentationTarget->GetPos() - entityWorlPos;
	if (bodyDir.NormalizeSafe() <= 0.0f)
	{	// Do not rotate when the Husk is accidentally at the exact same position
		// as the target.
		return;	
	}

	resultWorldOrientation->SetRotationVDir(bodyDir);
}


// ============================================================================
//	Forcefully kill an Husk entity.
//
//	In:		The ID of the target entity (0 will abort).
//
void MastermindModuleInstance::ForcedKillHuskEntity(const EntityId entityID)
{
#if defined(MASTERMIND_USE_NEW_HUSKS)
	MastermindHusk::CMastermindHuskEntity *entityExtension = GetHuskEntityExtension(entityID);
	if (entityExtension != NULL)
	{
		entityExtension->ForcedSelfDestruct();
	}	
#else
	Agent agent(entityID);
	if (!agent.IsValid())
	{
		return;
	}
	if (agent.IsDead())
	{
		return;
	}

	agent.SetSignal(AISIGNAL_DEFAULT, "OnSelfDestruct");
#endif
}


// ============================================================================
//	Change the states of certain husks into an other state.
//
//	In:		The source state ID (all husks that have this state will be modified).
//	In:		The destination state ID.
//
void MastermindModuleInstance::ChangeHusksStatesInto(
	ModuleInstanceHuskInfo::StateID sourceStateID,
	ModuleInstanceHuskInfo::StateID destStateID)
{
	ModuleInstanceHuskInfos::iterator huskIter;
	ModuleInstanceHuskInfos::iterator huskIterEnd = m_HuskEntities.end();
	for (huskIter = m_HuskEntities.begin() ; huskIter != huskIterEnd ; ++huskIter)
	{
		if (huskIter->m_StateID == sourceStateID)
		{
			huskIter->m_StateID = destStateID;
		}
	}
}


// ============================================================================
//	Force the states of all husks.
//
//	In:		The destination state ID.
//
void MastermindModuleInstance::ForceHusksStatesInto(	
	ModuleInstanceHuskInfo::StateID destStateID)
{
	ModuleInstanceHuskInfos::iterator huskIter;
	ModuleInstanceHuskInfos::iterator huskIterEnd = m_HuskEntities.end();
	for (huskIter = m_HuskEntities.begin() ; huskIter != huskIterEnd ; ++huskIter)
	{
		huskIter->m_StateID = destStateID;		
	}
}


// ============================================================================
//	Set the damage reduction factor for a single Husk.
//
//	In:		The entity ID of the target Husk (an invalid ID will abort!)
//	In:		The damage reduction factor (must be a value in the range of
//			[0.0f .. 1.0f], with 0.0f = full damage reduction).
//
void MastermindModuleInstance::SetHuskDamageReductionFactor(
	const EntityId entityID, const float damageReductionFactor) const
{
	IEntity* entity = gEnv->pEntitySystem->GetEntity(entityID);
	if (entity == NULL)
	{
		assert(false);
		return;
	}

#if defined(MASTERMIND_USE_NEW_HUSKS)	
	MastermindHusk::CMastermindHuskEntity *huskEntityExtension = GetHuskEntityExtension(entity);
	SetHuskDamageReductionFactor(huskEntityExtension, damageReductionFactor);
#else
	EntityScripts::CallScriptFunction(entity, entity->GetScriptTable(), 
		"SetDamageReductionFactor", damageReductionFactor);
#endif
}


// ============================================================================
//	Set the damage reduction factor for a single Husk.
//
//	In:		The entity husk extension of the target Husk (NULL will abort!)
//	In:		The damage reduction factor (must be a value in the range of
//			[0.0f .. 1.0f], with 0.0f = full damage reduction).
//
void MastermindModuleInstance::SetHuskDamageReductionFactor(
	MastermindHusk::CMastermindHuskEntity* entityExtension, 
	const float damageReductionFactor) const
{	
	if (entityExtension == NULL)
	{
		assert(false);
		return;
	}

	entityExtension->SetDamageReductionFactorFromMastermind(damageReductionFactor);
}


// ============================================================================
//	All the Husks were destroyed!
//
void MastermindModuleInstance::AllHusksDestroyed()
{
	SendSignalForced(m_Config.m_HusksAllDestroyedSignal.c_str());
}


// ============================================================================
//	Get the iterator to a registered slave husk.
//
//	In:		The entity ID of the slave husk (0 will abort!)
//
//	Returns:	Iterator to the corresponding entry in m_HuskEntities or
//				HuskEntityEndIter() if it could not be found.
//
ModuleInstanceHuskInfos::iterator MastermindModuleInstance::FindHuskEntityIter(
	const EntityId entityID)
{
	if (entityID == (EntityId)0)
	{
		return m_HuskEntities.end();
	}

	ModuleInstanceHuskInfos::iterator iter = m_HuskEntities.begin();
	ModuleInstanceHuskInfos::iterator iterEnd = m_HuskEntities.end();
	for (iter = m_HuskEntities.begin() ; iter != iterEnd; ++iter)
	{
		if (iter->m_EntityID == entityID)
		{
			return iter;
		}
	}

	return m_HuskEntities.end();
}


// ============================================================================
//	Get the iterator to a registered slave husk.
//
//	In:		The entity ID of the slave husk (0 will abort!)
//
//	Returns:	Iterator to the corresponding entry in m_HuskEntities or
//				HuskEntityEndIter() if it could not be found.
//
ModuleInstanceHuskInfos::const_iterator MastermindModuleInstance::FindHuskEntityIter(
	const EntityId entityID) const
{
	if (entityID == (EntityId)0)
	{
		return m_HuskEntities.end();
	}

	ModuleInstanceHuskInfos::const_iterator iter = m_HuskEntities.begin();
	ModuleInstanceHuskInfos::const_iterator iterEnd = m_HuskEntities.end();
	for (iter = m_HuskEntities.begin() ; iter != iterEnd; ++iter)
	{
		if (iter->m_EntityID == entityID)
		{
			return iter;
		}
	}

	return m_HuskEntities.end();
}


// ============================================================================
//	Helper: Pick a random husk that has specified attack modes.
//
//	In:		The current attack mode to look for (AttackMode_Undefined will abort!)
//	In:		The desired attack mode to look for (AttackMode_Undefined will abort!)
//
//	Returns:	The entity ID of the husk that was picked or 0 if none could be found.
//
EntityId MastermindModuleInstance::PickRandomHuskWithAttackModesHelper(
	const MastermindHusk::AttackMode currentAttackMode,
	const MastermindHusk::AttackMode desiredAttackMode) const
{
	if ( (currentAttackMode == MastermindHusk::AttackMode_Undefined) ||
		 (desiredAttackMode == MastermindHusk::AttackMode_Undefined)    )
	{
		return (EntityId)0;
	}

	ModuleInstanceHuskInfos::const_iterator huskIter;
	ModuleInstanceHuskInfos::const_iterator huskEndIter = m_HuskEntities.end();

	MastermindHusk::CMastermindHuskEntity *huskEntity = NULL;

	// First pass: count how many husk match the criteria.
	int matchingHuskCount = 0;	
	for (huskIter = m_HuskEntities.begin() ; huskIter != huskEndIter ; ++huskIter)
	{
		huskEntity = GetHuskEntityExtension(huskIter->m_EntityID);
		if (huskEntity != NULL)
		{
			if (!(huskEntity->IsDead()) && (huskEntity->GetAttackMode() == currentAttackMode) &&
				(huskEntity->GetDesiredAttackMode() == desiredAttackMode))				
			{
				matchingHuskCount++;
			}
		}
	}

	// Pick a random husk.
	if (matchingHuskCount <= 0)
	{
		return (EntityId)0;
	}
	int skipCount = Random(matchingHuskCount);

	// Second pass: find the select husk.
	for (huskIter = m_HuskEntities.begin() ; huskIter != huskEndIter ; ++huskIter)
	{
		huskEntity = GetHuskEntityExtension(huskIter->m_EntityID);
		if (huskEntity != NULL)
		{
			if (!(huskEntity->IsDead()) && (huskEntity->GetAttackMode() == currentAttackMode) &&
				(huskEntity->GetDesiredAttackMode() == desiredAttackMode))
			{
				if (skipCount <= 0)
				{
					return huskEntity->GetEntityId();
				}

				skipCount--;
			}
		}
	}

	// We should never get here!
	assert(false);
	return (EntityId)0;
}


// ============================================================================
//	Update all Husk animations.
//
//	In:		The amount of time that has passed since the last update (>= 0.0f)
//			(in seconds).
//
void MastermindModuleInstance::UpdateAllHuskAnimations(const float frameTime)
{
	FUNCTION_PROFILER(GetISystem(), PROFILE_AI);

	m_LockCounter++;
	UpdateAllHuskAnimationsHelper(frameTime);
	m_LockCounter--;
}


// ============================================================================
//	Helper: Update all Husk animations.
//
//	In:		The amount of time that has passed since the last update (>= 0.0f)
//			(in seconds).
//
void MastermindModuleInstance::UpdateAllHuskAnimationsHelper(const float frameTime)
{
	ModuleInstanceHuskInfos::iterator huskIter;
	ModuleInstanceHuskInfos::iterator huskEndIter = m_HuskEntities.end();
	for (huskIter = m_HuskEntities.begin() ; huskIter != huskEndIter ; ++huskIter)
	{		
		if (huskIter->m_StateID != ModuleInstanceHuskInfo::sidDetached)
		{
			UpdateHuskAnimation(*huskIter, frameTime);
		}
	}
}


// ============================================================================
//	Update the animation for a single husk.
//
//	In:		The husk entity information.
//	In:		The amount of time that has passed since the last update (>= 0.0f)
//			(in seconds).
//
void MastermindModuleInstance::UpdateHuskAnimation(
	const ModuleInstanceHuskInfo& huskInfo, const float frameTime)
{
	MastermindHusk::CMastermindHuskEntity *huskEntityExtension = GetHuskEntityExtension(huskInfo.m_EntityID);
	if (huskEntityExtension == NULL)
	{
		return;
	}

	MasterminInstanceAnimationHuskJointPoses aniJointPoses;
	if (RetrieveHuskAnimation(huskInfo, &aniJointPoses))
	{
		huskEntityExtension->AnimationPosesUpdated(&aniJointPoses);
	}
	else
	{
		huskEntityExtension->AnimationPosesUpdated(NULL);
	}
}


// ============================================================================
//	Retrieve animations for a Husk.
//
//	In:		The husk entity information.
//	Out:	Return-value: the animation joint poses (NULL is invalid!)
//
//	Returns:	True if valid animation joint poses were returned; otherwise
//				false.
//
bool MastermindModuleInstance::RetrieveHuskAnimation(
	const ModuleInstanceHuskInfo& huskInfo, 
	MasterminInstanceAnimationHuskJointPoses* aniJointPoses) const
{
	assert(aniJointPoses != NULL);

	// Note: ideally we would want to interpolate between 2 sets of animations
	// if the Husk is being transitioned from one formation joint to another
	// (as is done with the pivot position).
	// To keep computation times low we will just apply a simple smoothing algorithm
	// for the animations on the Husks themselves.
	const MasterminInstanceAnimationHuskJoints* aniInfo = m_JointController.GetAnimationJointsForFormationJoint(
		huskInfo.m_FormationJointIndex);
	IF_UNLIKELY (aniInfo == NULL)
	{	// This should never occur!
		assert(false);
		return false;
	}
	
	*aniJointPoses = aniInfo->m_AniJointPoses;

	return true;
}


// ============================================================================
//	Progress the shield.
//
//	In:		The current time index (>= 0.0f) (in seconds).
//
void MastermindModuleInstance::ProgressShield(const float now)
{
	// Make sure the shield has not collided in the mean-time.
	if (m_ShieldedFlag)
	{
		if (!IsDeflectorShieldCharged())
		{	// (Just so that all related signals are sent).
			DisableShield();
		}
	}

	if (!m_ShieldedFlag)
	{
		const bool shieldAvailableFlag = IsShieldAvailable();
		
		if (m_PrevShieldAvailableFlag != shieldAvailableFlag)
		{
			m_PrevShieldAvailableFlag = shieldAvailableFlag;
			if (shieldAvailableFlag)
			{
				SendSignalForced(m_Config.m_ShieldAvailableSignal);
			}
			else
			{
				SendSignalForced(m_Config.m_ShieldUnavailableSignal);
			}
		}
	}

	// Keep the pose of the shield entity synchronized with that of
	// the owner (note: we do this even if the shield is invisible just as a 
	// safety precaution (so it can never end up at some random place by 
	// accident, which may introduce really hard to find bugs)).
	if (m_ShieldEntityID != (EntityId)0)
	{
		AlignShieldWithOwner();
	}
}


// ============================================================================
//	Query if we the shield is available for usage.
//
//	Returns:	True if the shield is available; otherwise false.
//
bool MastermindModuleInstance::IsShieldAvailable() const
{	
	switch (m_CombatPhaseID)
	{	
	default:
		// We should never get here!
		assert(false);
		return false;

	case cpidUndefined:
	case cpidHuskSwarm:
	case cpidMindGame:
		return false;
			
	case cpidBuffingReinforcements:
		break;

	case cpidResurrecting:
		return false;
	}

	const float now = gEnv->pTimer->GetCurrTime();

	if (m_ShieldRechargedTimeIndex >= 0.0f)
	{
		if (now < m_ShieldRechargedTimeIndex)
		{
			return false;
		}		
	}

	return true;
}


// ============================================================================
//	Get the shield entity.
//
//	Returns:	The shield entity or NULL if none exists yet.
//
IEntity* MastermindModuleInstance::GetShieldEntity() const
{
	if (m_ShieldEntityID == (EntityId)0)
	{
		return NULL;
	}
	return gEnv->pEntitySystem->GetEntity(m_ShieldEntityID);	
}


// ============================================================================
//	Get the deflector shield.
//
//	Returns:	The deflect shield or NULL if it could not be obtained.
//
CDeflectorShield *MastermindModuleInstance::GetDeflectorShield() const
{
	return GetDeflectorShieldFromEntity(GetShieldEntity());
}


// ============================================================================
//	Get the deflector shield from an entity.
//
//	In:			The entity (NULL will abort).
//
//	Returns:	The deflect shield or NULL if it could not be obtained.
//
CDeflectorShield *MastermindModuleInstance::GetDeflectorShieldFromEntity(const IEntity *entity) const
{
	if (entity == NULL)
	{
		return NULL;
	}

	CGameObject* gameObject = (CGameObject*)(entity->GetProxy(ENTITY_PROXY_USER));
	if (gameObject == NULL)
	{
		return NULL;
	}
	CDeflectorShield* deflectorShield = (CDeflectorShield*)
		(gameObject->QueryExtension(g_DeflectorShieldGameObjectExtensionName));
	return deflectorShield;
}


// DEPRECATED!
// ============================================================================
//	Spawn a shield entity.
//
//	Returns:	The shield entity or NULL if none could be spawned.
//
IEntity* MastermindModuleInstance::SpawnShieldEntity()
{
	return NULL;
}


// ============================================================================
//	Purge the shield entity (if needed).
//
void MastermindModuleInstance::PurgeShieldEntity()
{
	if (m_ShieldEntityID == (EntityId)0)
	{
		return;
	}

	gEnv->pEntitySystem->RemoveEntity(m_ShieldEntityID);
	m_ShieldEntityID = (EntityId)0;
}


// ============================================================================
//	Align the shield entity with the owner mastermind entity.
//
void MastermindModuleInstance::AlignShieldWithOwner()
{
	IEntity* shieldEntity = GetShieldEntity();
	if (shieldEntity == NULL)
	{
		return;
	}
	const IEntity* ownerEntity = GetEntity();

	Matrix34 worldTransform = ownerEntity->GetWorldTM();

	const Vec3& ownerForwardNormal = worldTransform.GetColumn1();
	const Vec3& ownerUpNormal = worldTransform.GetColumn2();
	worldTransform.SetTranslation(
		worldTransform.GetTranslation() + 
		(ownerForwardNormal * m_Config.m_ShieldForwardOffset) + 
		(ownerUpNormal      * m_Config.m_ShieldUpwardOffset)      );

	shieldEntity->SetWorldTM(worldTransform);
}


// ============================================================================
//	Query if the deflector shield entity exists and charged up.
//
//	Returns:	True if the shield entity is alive; otherwise false (which means
//				that the entity does not exist or the shield is depleted).
//
bool MastermindModuleInstance::IsDeflectorShieldCharged() const
{
	CDeflectorShield* deflectorShield = GetDeflectorShield();
	if (deflectorShield == NULL)
	{
		return false;
	}
	return !(deflectorShield->IsDepleted());
}


// ============================================================================
//	Force the field to recharge for a while.
//
//	Note: this function will not overwrite an existing delay, unless the new
//	delay is longer.
//
//	In:		How long it takes to recharge (>= 0.0f) (in seconds).
//
void MastermindModuleInstance::ApplyShieldRechargeDelay(const float delay)
{
	assert(delay >= 0.0f);

	const float now = gEnv->pTimer->GetCurrTime();

	const float rechargedTimeIndex = now + delay;

	if (rechargedTimeIndex > m_ShieldRechargedTimeIndex)
	{
		m_ShieldRechargedTimeIndex = rechargedTimeIndex;
	}

	// And immediately send the signal to make sure that the behavior
	// tree selection mechanism will not 'glitch' by selecting
	// shield mode for 1 frame.
	SendSignalForced(m_Config.m_ShieldDisabledSignal);
}


// ============================================================================
//	Progress enemy spotting notifications.
//
//	In:		The current time-stamp (>= 0.0f) (in seconds).
//
void MastermindModuleInstance::ProgressEnemySpottingNotifications(const float now)
{
	if (m_EnemySeenSuppressTime >= 0.0f)
	{
		if (m_EnemySeenSuppressTime < now)
		{
			m_EnemySeenSuppressTime = -1.0f;
		}
	}

	if (m_EnemySeenNotiftyTime < 0.0f)
	{
		return;
	}

	// Make sure the entity IDs remain valid (in case it died in the mean
	// time or something).	
	if (m_EnemySpotterEntityID != (EntityId)0)
	{
		if (gEnv->pEntitySystem->GetEntity(m_EnemySpotterEntityID) == NULL)
		{	// Note: we will not suppress the notification itself because 
			// this might be exploitable (e.g.: player repeatedly killing
			// a drone that spotted him without the mastermind ever noticing).
			// The notification will just be 'anonymous' now.
			m_EnemySpotterEntityID = (EntityId)0;
		}
	}
	if (gEnv->pEntitySystem->GetEntity(m_SpottedEntityID) == NULL)
	{	// If the spotted enemy died then just abort the notification
		// (passing in an invalid ID will cause Lua script errors later on!)
		ResetEnemySpottedNotification();
		return;
	}
	
	if (m_EnemySeenNotiftyTime > now)
	{
		return;
	}

	// Deliver the actual notification.
	NotifyMastermindSlaveHuskSawTarget(m_SpottedEntityID, m_SpottedEnemyPos);
	NotifyAllSlaveHuskSawTarget(m_EnemySpotterEntityID, m_SpottedEntityID, m_SpottedEnemyPos);
	ResetEnemySpottedNotification();

	// And impose a delay, just to make sure we don't cascade when other Husks
	// suddenly spot the target as well.
	m_EnemySeenSuppressTime = now + g_HuskPerceptionNotifyCascadeDelay;
}


// ============================================================================
//	Reset the enemy spotted notification.
//
void MastermindModuleInstance::ResetEnemySpottedNotification()
{
	m_EnemySeenNotiftyTime = -1.0f;
	m_EnemySpotterEntityID = (EntityId)0;
	m_SpottedEntityID = (EntityId)0;
	m_SpottedEnemyPos.zero();
}


// ============================================================================
//	Notify the Mastermind that a target has been seen by one of the Husk slaves.
//
//	In:		The ID of the spotted entity (must be valid!)
//	In:		The position where the target was spotted at (in world-space).
//
void MastermindModuleInstance::NotifyMastermindSlaveHuskSawTarget(
	EntityId seenEntityID, const Vec3& seenEntityPos)
{
	IAISignalExtraData* extraData = gEnv->pAISystem->CreateSignalExtraData();	
	extraData->nID = seenEntityID;
	extraData->point = seenEntityPos;
	SendSignalForced("OnHuskSawTarget", extraData);
}


// ============================================================================
//	Notify all the slave Husks that a target has been seen by one of the Husk slaves.
//
//	In:		The ID of the spotted entity (must be valid!)
//	In:		The ID of the husk entity that spotted the target (must be valid!)
//	In:		The position where the target was spotted at (in world-space).
//
void MastermindModuleInstance::NotifyAllSlaveHuskSawTarget(
	EntityId spotterHuskEntityID, EntityId seenEntityID, const Vec3& seenEntityPos)
{
	m_LockCounter++;
	NotifyAllSlaveHuskSawTargetHelper(spotterHuskEntityID, seenEntityID, seenEntityPos);
	m_LockCounter--;
}


// ============================================================================
//	Helper: Notify all the slave Husks that a target has been seen by one of 
//	the Husk slaves.
//
//	In:		The ID of the spotted entity (must be valid!)
//	In:		The ID of the husk entity that spotted the target (must be valid!)
//	In:		The position where the target was spotted at (in world-space).
//
void MastermindModuleInstance::NotifyAllSlaveHuskSawTargetHelper(
	EntityId spotterHuskEntityID, EntityId seenEntityID, const Vec3& seenEntityPos)
{
	EntityId huskEntityID;
	ModuleInstanceHuskInfos::const_iterator huskIter;
	ModuleInstanceHuskInfos::const_iterator huskEndIter = m_HuskEntities.end();
	for (huskIter = m_HuskEntities.begin() ; huskIter != huskEndIter ; ++huskIter)
	{
		huskEntityID = huskIter->m_EntityID;
		if (huskEntityID != spotterHuskEntityID)
		{

#if defined(MASTERMIND_USE_NEW_HUSKS)
			MastermindHusk::CMastermindHuskEntity *huskEntityExtention = GetHuskEntityExtension(huskEntityID);
			if (huskEntityExtention != NULL)
			{
				if ( !(huskEntityExtention->IsDead()) )
				{				
					huskEntityExtention->OtherHuskSawTarget(spotterHuskEntityID, seenEntityID, seenEntityPos);
				}
			}
#else
			Agent huskAgent(huskEntityID);
			if (huskAgent.IsValid())
			{
				//<<<< spruit husk conversion!
				IAISignalExtraData* extraData = gEnv->pAISystem->CreateSignalExtraData();	
				extraData->nID = seenEntityID;
				extraData->point = seenEntityPos;
				huskAgent.SetSignal(AISIGNAL_DEFAULT, "OnOtherHuskSawTarget", extraData);
			}
#endif
		}
	}
}


// ============================================================================
//	Track the last known position of the attention target.
//
//	This is useful for weapons that have a long duration of fire and might
//  otherwise not know in which direction to keep firing when the attention
//  target is suddenly lost.
//
void MastermindModuleInstance::TrackLastKnownAttentionTargetPos()
{	
	Agent agent(GetEntity());
	if (!agent.IsValid())
	{
		return;
	}
	IAIObject* attentionAIObject = agent.GetAttentionTarget();
	if (attentionAIObject == NULL)
	{
		return;
	}	
	if (attentionAIObject != NULL)
	{
		const Vec3& latestPos = attentionAIObject->GetPos();
		const bool changedFlag = (Distance::Point_PointSq(m_LastKnownAttentionTargetPos, latestPos) >
			(g_MastermindAttentionTargetLastKnowPosChangedThresholdDistance * g_MastermindAttentionTargetLastKnowPosChangedThresholdDistance));
		m_LastKnownAttentionTargetPosChangedFlag = changedFlag;
		if (changedFlag)
		{
			m_LastKnownAttentionTargetPos = latestPos;
		}		
	}
}


// ============================================================================
//	Track and anticipate on enemy threats.
//
//	In:		The current time index (>= 0.0f) (in seconds).
//
void MastermindModuleInstance::ProgressThreatAssessment(const float now)
{
	if (!ShouldRespondToThreatAssessmentsNow(now))
	{
		return;
	}

	const ModuleInstanceThreatAssessment lastThreatAssessment = m_ThreatAssessment;

	ModuleInstanceThreatAssessment threatAssessment = AssessLiveTargetThreat();;

	if (m_VisualThreatAssessmentFlag)
	{		
		if (!threatAssessment.IsInvalid())
		{	
			m_ThreatAssessment = threatAssessment;
			m_ThreatAssessedTime = now;
		}		
		else
		{	// If we cannot get a decent 'reading' on the target then just revert to
			// all defaults (but don't set the time index so that we will try to
			// obtain new assessments as soon as possible).
			m_ThreatAssessment.SelectMinimal();
		}
	}
	else
	{	// We will allow the Mastermind to cheat a bit here so that it will always do its
		// cool 'looking for the player' reaction. If we don't allow this cheat the Mastermind
		// will keep on walking towards the last known position of the player and be way to late
		// with doing the EMP scan. This is mostly problematic for when the player cloaks
		// behind a wall.
		if (threatAssessment.m_DefensiveMode == ModuleInstanceThreatAssessment::dmCloaked)
		{
			m_ThreatAssessment.m_DefensiveMode = threatAssessment.m_DefensiveMode;
			m_ThreatAssessedTime = now;
		}
	}

	if (m_ThreatAssessment != lastThreatAssessment)
	{	// Changes detected, start the delay count-down if needed.
		FormationMode formationMode = DeducePreferredFormationModeForThreatAssessment(m_ThreatAssessment);
		const float responseDelay = GetFormationModeResponseDelay(formationMode);
		if (responseDelay > 0.0f)
		{
			m_ThreatAssessmentResponseTimeDelay = now + responseDelay;
			return;
		}
	}

	if (m_ThreatAssessmentResponseTimeDelay >= 0.0f)
	{
		if (now < m_ThreatAssessmentResponseTimeDelay)
		{	// We are not yet allowed to respond to the most recent assessment.
			return;
		}

		m_ThreatAssessmentResponseTimeDelay = now + 
			max(0.0f, m_Config.m_MinAssessedThreatResponseDuration);
	}
	RespondToThreatAssessment(m_ThreatAssessment);	
}


// ============================================================================
//	Respond to a threat assessment.
//
//	In:		The threat assessment.
//
void MastermindModuleInstance::RespondToThreatAssessment(const ModuleInstanceThreatAssessment& assessment)
{
	const FormationMode preferredFormationMode = 
		DeducePreferredFormationModeForThreatAssessment(assessment);
	SignalPreferredFormationMode(preferredFormationMode);
}


// ============================================================================
//	Deduce a preferred formation mode to counter an assessed threat.
//
//	In:		The threat assessment.
//
//	Returns:	The preferred formation mode (should never be fmUndefined).
//
FormationMode MastermindModuleInstance::DeducePreferredFormationModeForThreatAssessment(
	const ModuleInstanceThreatAssessment& assessment)
{
	if (assessment.IsInvalid())
	{
		return fmNormal;
	}

	switch (assessment.m_DefensiveMode)
	{
	case ModuleInstanceThreatAssessment::dmInvalid:
	default:
		// This should not occur!
		assert(false);
		return fmNormal;

	case ModuleInstanceThreatAssessment::dmNone:		
		break;

	case ModuleInstanceThreatAssessment::dmArmored:		
		break;

	case ModuleInstanceThreatAssessment::dmCloaked:
		return fmGuard;
	}
		
	switch (assessment.m_OffensiveMode)
	{
	case ModuleInstanceThreatAssessment::omInvalid:
	default:
		// This should not occur!
		assert(false);
		return fmNormal;

	case ModuleInstanceThreatAssessment::omNone:
		break;

	case ModuleInstanceThreatAssessment::omThrowableGrenade:
		break;

	case ModuleInstanceThreatAssessment::omRocketLauncher:
		return fmShield;

	case ModuleInstanceThreatAssessment::omOther:
		break;
	}	

	return fmNormal;
}


// ============================================================================
//	Signal the preferred formation mode.
//
//	In:		The preferred formation mode (if this the same as the current one
//			than nothing will change).
//
void MastermindModuleInstance::SignalPreferredFormationMode(const FormationMode formationMode)
{
	if (formationMode == m_PreferredFormationMode)
	{
		return;
	}

	// Revoke the current signal.
	switch (m_PreferredFormationMode)
	{
	case fmUndefined:
		break;

	case fmNormal:
		SendSignalForced(m_Config.m_UnpreferNormalHuskFormationSignal.c_str());
		break;

	case fmGuard:
		SendSignalForced(m_Config.m_UnpreferGuardHuskFormationSignal.c_str());
		break;

	case fmShield:
		SendSignalForced(m_Config.m_UnpreferShieldHuskFormationSignal.c_str());
		break;

	case fmRaised:
	case fmKamikaze:
		// This is handled in the behavior tree itself.
		break;

	case fmResurrection:
		// This state is only triggered from within the resurrection controller.
		assert(false);
		break;

	default:
		// This should never occur!
		assert(false);
		return;
	}
	
	m_PreferredFormationMode = formationMode;
	switch (formationMode)
	{
	case fmFlux:
		// We should never 'prefer' to be in flux, only while we are deciding are we in 'flux'.
		assert(false);
		break;

	case fmNormal:
		SendSignalForced(m_Config.m_PreferNormalHuskFormationSignal.c_str());
		break;

	case fmGuard:
		SendSignalForced(m_Config.m_PreferGuardHuskFormationSignal.c_str());
		break;

	case fmShield:
		SendSignalForced(m_Config.m_PreferShieldHuskFormationSignal.c_str());
		break;

	case fmRaised:
	case fmKamikaze:
		// This is handled in the behavior tree itself.
		break;

	case fmResurrection:
		// This state is only triggered from within the resurrection controller.
		assert(false);
		break;

	case fmUndefined:
	default:
		// This should never occur!
		assert(false);
		return;
	}

	TrackFormationModeMismatch();
}


// ============================================================================
//	Query if we can respond to threat assessments right now.
//
//	In:		The current time index (>= 0.0f) (in seconds).
//
//	Returns:	True if we should respond; otherwise false.
//
bool MastermindModuleInstance::ShouldRespondToThreatAssessmentsNow(const float now) const
{
	// Will the current formation mode actually allow us to change?
	if (!IsFormationModeChangeAllowed())
	{
		return false;
	}

	if (m_ThreatAssessmentResponseTimeDelay >= 0.0f)
	{	// We have detected a change in threat assessments previously, but have to 
		// delay before we are allowed to respond to it.
		if (now < m_ThreatAssessmentResponseTimeDelay)
		{
			return false;
		}
	}

	// Do not change formations when we are resurrecting because that will just 
	// make it look very messy.
	if (m_ResurrectionController.IsResurrecting())
	{
		return false;
	}

	return true;
}


// ============================================================================
//	Get the response delay for a specific formation mode.
//
//	In:		The threat assessment.
//
//	Returns:	The corresponding response delay (>= 0.0f) (in seconds).
//
float MastermindModuleInstance::GetFormationModeResponseDelay(
	const FormationMode formationMode) const
{
	switch (formationMode)
	{
	case fmUndefined:
	case fmFlux:
	case fmKamikaze:
	case fmResurrection:
	default:
		break;

	case fmNormal:
	case fmShield:
	case fmRaised:
		return m_Config.m_DefaultThreatAssessmentResponseDelay;
	
	case fmGuard:
		return m_Config.m_CloakedThreatAssessmentResponseDelay;
	}

	// We should never get here!
	assert(false);
	return 0.0f;
}


// ============================================================================
//	Assess the threat of the current live attention target.
//
//	Returns:	The threat assessment (will be invalid if no threat could be
//              assessed).
//
ModuleInstanceThreatAssessment MastermindModuleInstance::AssessLiveTargetThreat() const
{
	IEntity* entity = GetLiveTargetEntity();
	if (entity == NULL)
	{
		return ModuleInstanceThreatAssessment(); // Return an invalid assessment.
	}

	return AssessEntityThreat(entity);
}


// ============================================================================
//	Assess the threat of an entity.
//
//	In:		A pointer to the entity (NULL will abort!)
//
//	Returns:	The threat assessment (will be invalid if no threat could be
//              assessed).
//
ModuleInstanceThreatAssessment MastermindModuleInstance::AssessEntityThreat(IEntity *entity) const
{
	const ModuleInstanceThreatAssessment invalidAssessment;	

	if (entity == NULL)
	{
		return invalidAssessment;
	}

	Agent agent(entity);
	if (!agent.IsValid())
	{
		return invalidAssessment;
	}
	const CActor* actor = (CActor *)agent.GetActor();
	if (actor == NULL)
	{
		return invalidAssessment;
	}
	
	ModuleInstanceThreatAssessment assessment;
	assessment.m_DefensiveMode = AssessActorDefensiveThreat(actor);
	assessment.m_OffensiveMode = AssessActorOffensiveThreat(actor);
	return assessment;
}


// ============================================================================
//	Assess the defensive threat of an actor.
//
//	In:		The actor (NULL will abort!)
//
//	Returns:	The defensive threat assessment.
//
ModuleInstanceThreatAssessment::DefensiveMode 
MastermindModuleInstance::AssessActorDefensiveThreat(const CActor* actor) const
{
	const CNanoSuit* nanoSuit = actor->GetNanoSuit();
	if (nanoSuit == NULL)
	{
		return ModuleInstanceThreatAssessment::dmNone;
	}
	const SNanoSuitGameParameters& nanoSuitGameParams = nanoSuit->GetGameParams();	
	ENanoSuitMode nanoSuitMode = nanoSuitGameParams.GetMode();
	switch (nanoSuitMode)
	{
	case eNanoSuitMode_Invalid:
	default:
		// This should never occur!
		assert(false);
		return ModuleInstanceThreatAssessment::dmInvalid;

	case eNanoSuitMode_Default:
		break;

	case eNanoSuitMode_Armor:
		return ModuleInstanceThreatAssessment::dmArmored;

	case eNanoSuitMode_Stealth:
		return ModuleInstanceThreatAssessment::dmCloaked;
	}

	return ModuleInstanceThreatAssessment::dmNone;
}


// ============================================================================
//	Assess the offensive threat of an actor.
//
//	In:		The actor (NULL will abort!)
//
//	Returns:	The offensive/weapon threat assessment.
//
ModuleInstanceThreatAssessment::OffensiveMode 
MastermindModuleInstance::AssessActorOffensiveThreat(const CActor* actor) const
{
	if (actor == NULL)
	{
		return ModuleInstanceThreatAssessment::omNone;
	}
	CWeapon* weapon = actor->GetWeapon(actor->GetCurrentItemId());
	if (weapon == NULL)
	{
		return ModuleInstanceThreatAssessment::omNone;
	}

	const char* weaponName = weapon->GetName();
	if (strcmp(weaponName, "JAW") == 0)
	{
		return ModuleInstanceThreatAssessment::omRocketLauncher;
	}
	if (strcmp(weaponName, "LTag") == 0)
	{
		return ModuleInstanceThreatAssessment::omRocketLauncher;
	}

	CFireMode* fireMode = weapon->GetCFireMode(weapon->GetCurrentFireMode());
	if (fireMode == NULL)
	{
		return ModuleInstanceThreatAssessment::omNone;
	}

	if (crygti_isof<CThrow>(fireMode))
	{
		return ModuleInstanceThreatAssessment::omThrowableGrenade;
	}

	return ModuleInstanceThreatAssessment::omOther;
}


// ============================================================================
//	Progress the need for Husk refilling.
//
//	In:		The current time index (>= 0.0f).
//
void MastermindModuleInstance::ProgressHuskRefilling(float now)
{
	const bool currentHuskKamikazeFlag = IsFullHuskKamikazePreferred();
	if (m_HuskKamikazeRequestedFlag != currentHuskKamikazeFlag)
	{
		m_HuskKamikazeRequestedFlag = currentHuskKamikazeFlag;
		if (currentHuskKamikazeFlag)
		{
			SendSignalForced(m_Config.m_PreferHuskKamikazeSignal);
		}
		else
		{
			SendSignalForced(m_Config.m_UnpreferHuskKamikazeSignal);
		}
	}

	// TODO: Deprecated because the Mastermind will now always go for a full refill.
	/*
	const bool currentPreferFullHuskRefillFlag = IsFullHuskRefillPreferred();
	if (m_PreferFullHuskRefillFlag != currentPreferFullHuskRefillFlag)
	{
		if (currentPreferFullHuskRefillFlag)
		{	// This signal can only be 'undone' by actually performing a full
			// refill. This will allow the Mastermind to still temporarily
			// resurrect Husks that it can send to the target in kamikaze style.
			m_PreferFullHuskRefillFlag = true;			
			SendSignalForced(m_Config.m_PreferFullHuskRefillSignal);	
		}
	}
	else
	{	// Perhaps the player destroyed the last full refill station!
		if (!currentPreferFullHuskRefillFlag)
		{
			RevokeFullHuskRefillPreference();
		}
	}
	*/
}


// ============================================================================
//	Query if we prefer to send all remaining Husks into a kamikaze attack.
//
//	Returns:	True if the kamikaze attack is preferred; otherwise false.
//
bool MastermindModuleInstance::IsFullHuskKamikazePreferred() const
{
#if defined(MASTERMIND_FORCED_SPAWN_JUST_1_HUSK)

	return false;

#else

	const int husksAmount = m_HuskEntities.size();

	if (husksAmount <= 0)
	{
		return false;
	}
	if (husksAmount > m_HuskUsageConfig.m_FullKamikazeHuskAmountThreshold)
	{
		return false;
	}

	if (m_ResurrectionController.IsResurrecting())
	{
		return false;
	}

	const float now = gEnv->pTimer->GetCurrTime();
	if (now < m_KamikazeAllowedTimeIndex)
	{
		return false;
	}

	return true;

#endif
}


// TODO: DEPRECATED!
// ============================================================================
//	Query if we prefer a full husk refill.
//
//	Returns:	True if we need a full husk refill; otherwise false
//
/*
bool MastermindModuleInstance::IsFullHuskRefillPreferred() const
{
	const int husksAmount = m_HuskEntities.size();

	if (husksAmount > m_Config.m_KamikazeHuskAmountThreshold)
	{
		return false;
	}

#if defined(MASTERMIND_USE_REFILL_STATIONS)
	if (m_CandidateRefillStationsAmount <= 0)
	{
		return false;
	}

	// Okay there are a couple of restrictions for wanting a complete refill:
	//	- Initially we let the Mastermind perform some resurrections so that
	//    when he is spawned he won't immediately run for a refill station.
	//  - Only when there is currently no resurrection in progress will the
	//    Mastermind decide for complete refills (this is needed in case the 
	//    player kills some Husks during resurrection, the amount of Husks
	//    might then temporarily drop below the threshold).	
	if (m_SpawnedTimeIndex < 0.0f)
	{
		return false;
	}	
	const float now = gEnv->pTimer->GetCurrTime();
	if (m_Config.m_InitialFullRefillPreventionDelay > 0.0)
	{
		if (now <= (m_SpawnedTimeIndex + m_Config.m_InitialFullRefillPreventionDelay))
		{
			return false;
		}
	}
#endif

	if (m_ResurrectionController.IsResurrecting())
	{
		return false;
	}
	
	return true;
}
*/


// ============================================================================
//	Revoke the full husk refill preference (if needed).
//
void MastermindModuleInstance::RevokeFullHuskRefillPreference()
{
	if (!m_PreferFullHuskRefillFlag)
	{
		return;
	}

	m_PreferFullHuskRefillFlag = false;
	SendSignalForced(m_Config.m_UnpreferFullHuskRefillSignal);
}


#if !defined(MASTERMIND_USE_NEW_HUSKS)


// ============================================================================
//	Set the primary weapon that all slaved Husks should use.
//
//	In:		The weapon item name ("" will deselect the current one).
//	In:		The firemode name ("" will deselect the current one).
//
void MastermindModuleInstance::SetHuskPrimaryWeapons(
	const char* itemName, const char* fireModeName)
{
	if ( (m_HuskPrimaryWeaponItemName.compare(itemName) == 0) && 
		 (m_HuskPrimaryWeaponFireModeName.compare(itemName) == 0) )
	{
		return;
	}

	m_HuskPrimaryWeaponItemName = itemName;
	m_HuskPrimaryWeaponFireModeName = fireModeName;

	SelectPrimaryWeaponItemForAllHusks();
}


// ============================================================================
//	Select the primary weapon item name for all slaved Husks.
//
//	This will basically make them select the new weapon.
//
void MastermindModuleInstance::SelectPrimaryWeaponItemForAllHusks()
{
	m_LockCounter++;
	SelectPrimaryWeaponItemForAllHusksHelper();
	m_LockCounter--;
}


// ============================================================================
//	Helper: Select the primary weapon item name for all slaved Husks.
//
//	This will basically make them select the new weapon.
//
void MastermindModuleInstance::SelectPrimaryWeaponItemForAllHusksHelper()
{
	const bool allowFiringFlag = (strcmp(m_HuskPrimaryWeaponItemName, "") != 0);
	const char* scriptFuncName;
	if (allowFiringFlag)
	{
		scriptFuncName = "ForceFiring";
	}
	else
	{
		scriptFuncName = "DisallowFiring";
	}

	CActor* actor;
	CWeapon* weapon;

	ModuleInstanceHuskInfos::const_iterator iter = m_HuskEntities.begin();
	ModuleInstanceHuskInfos::const_iterator iterEnd = m_HuskEntities.end();
	for (iter = m_HuskEntities.begin() ; iter != iterEnd; ++iter)
	{
		Agent agent(iter->m_EntityID);

		actor = (CActor *)agent.GetActor();		
		actor->SelectItemByName(m_HuskPrimaryWeaponItemName, 
			false,	// Don't keep item history.
			true);	// Fast item selection.

		weapon = actor->GetWeapon(actor->GetCurrentItemId());
		if (weapon != NULL)
		{
			weapon->SetCurrentFireMode(m_HuskPrimaryWeaponFireModeName);
		}

		// In the future we could make this a call-back or something?
		IScriptTable* scriptTable = agent.GetEntity()->GetScriptTable();
		if (scriptTable != NULL)
		{
			HSCRIPTFUNCTION scriptFunc(NULL);	
			if (!(scriptTable->GetValue(scriptFuncName, scriptFunc)))
			{
				assert(false);				
			}
			else
			{
				Script::Call(gEnv->pScriptSystem, scriptFunc, scriptTable);
				gEnv->pScriptSystem->ReleaseFunc(scriptFunc);
			}
		}
	}
}


#endif //!defined(MASTERMIND_USE_NEW_HUSKS)


// ============================================================================
//	Progress the alignment of the Mastermind's body.
//
void MastermindModuleInstance::ProgressBodyAlignment()
{
	// Handle according to priorities.
	if (m_PreventBodyRotationLockCount > 0)
	{
		PreventBodyRotation();
		return;
	}
	if (m_AlignBodyToTargetLockCount > 0)
	{
		KeepBodyAlignedToAttackTarget();
		return;
	}
}


// ============================================================================
//	Prevent any rotation on the owner's body.
//
void MastermindModuleInstance::PreventBodyRotation()
{
	Agent agent(GetEntityID());
	if (!agent.IsValid())
	{
		return;
	}

	// Note: the aiming system and such will have come up with its body target 
	// direction already at this point in time. So we just override it forcefully.
	// By not setting a look-at position the actor will simply not turn in any 
	// direction.
	agent.GetAIActor()->ResetLookAt(); // (Note: this is not always enough to prevent rotation!)
	agent.GetAIActor()->SetBodyTargetDir(m_BodyRotationLockForwardNormal);			
}


// ============================================================================
//	Keep the body of the owner aligned to the attack target (if any).
//
void MastermindModuleInstance::KeepBodyAlignedToAttackTarget()
{
	Agent agent(GetEntityID());
	if (!agent.IsValid())
	{
		return;
	}

	Vec3 bodyDir = m_LastKnownAttentionTargetPos - agent.GetEntityPos();
	bodyDir.z = 0.0f;
	if (bodyDir.NormalizeSafe() <= 0.0f)
	{
		return;
	}

	// Note: the aiming system and such will have come up with its body target 
	// direction already at this point in time. So we just override it forcefully.	
	agent.GetAIActor()->SetBodyTargetDir(bodyDir);	
}


// ============================================================================
//	Enable/disable reinforcements.
//
//	This function will not change/send any new Flow Graph signals if not needed.
//
//	In:		True if reinforcements should be requested; otherwise false.
//
void MastermindModuleInstance::RequestReinforcements(const bool requestFlag)
{
	ReinforcementRequestID newRequestID;

	if (requestFlag)
	{
		newRequestID = rridEnabled;
	}
	else
	{
		newRequestID = rridDisabled;
	}

	if (m_ReinforcementRequestID == newRequestID)
	{
		return;
	}

	if (requestFlag)
	{
		SendSignalForced("OnReinforcementsRequested");
	}
	else
	{
		SendSignalForced("OnReinforcementsNotRequested");
	}
	
	m_ReinforcementRequestID = newRequestID;
	IEntity* entity = GetEntity();
	assert(entity != NULL);
	SEntityEvent event(ENTITY_EVENT_SCRIPT_EVENT);
	switch (m_ReinforcementRequestID)
	{
	case rridUndefined:
	default:
		// We should never get here!
		assert(false);
		return;

	case rridEnabled:
		event.nParam[0] = (INT_PTR)"StartReinforcements";		
		break;
		
	case rridDisabled:				
		event.nParam[0] = (INT_PTR)"StopReinforcements";		
		break;
	}
	event.nParam[1] = IEntityClass::EVT_BOOL;
	bool bValue = true;
	event.nParam[2] = (INT_PTR)&bValue;
	entity->SendEvent( event );
}


// ============================================================================
//	Progress buffing of friendlies.
//
//	In:		The amount of time that has passed since the last update (>= 0.0f)
//			(in seconds).
//
void MastermindModuleInstance::ProgressBuffing(const float frameTime)
{
	TrackBuffingCandidates();

	m_BuffingController.Progress(frameTime);
}


// ============================================================================
//	Keep track of a candidates entity for buffing.
//
void MastermindModuleInstance::TrackBuffingCandidates()
{
	const bool buffingCandidatesAvailableFlag = m_BuffingController.AreCandidatesAvailable();
	if (m_BuffingAvailableSignaledFlag == buffingCandidatesAvailableFlag)
	{
		return;
	}

	m_BuffingAvailableSignaledFlag = buffingCandidatesAvailableFlag;
	if (buffingCandidatesAvailableFlag)
	{
		SendSignalForced("OnBuffTargetAcquired");
	}
	else
	{
		SendSignalForced("OnBuffTargetLost");
	}	
}


// ============================================================================
//	Progress attack over wall tracking.
//
//	In:		The current time index (>= 0.0f) (in seconds).
//
void MastermindModuleInstance::ProgressAttackOverWallTracking(const float now)
{
	// If we are actually performing an attack over wall then we
	// will delay the deactivation request. This is needed to dampen perception
	// impulses. The problem this solves is: the Mastermind's head moves upwards
	// quite a lot when he does his 'raise formation' animation. This will often 
	// trigger the perception code to actually see the target and thus abort the
	// raising sequence.
	if (m_AttackOverWallEnforcedFlag)
	{
		if (now >= m_RaisedFormationDeactivationAllowedTimeIndex)
		{
			m_AttackOverWallEnforcedFlag = false;
			SendSignalForced("OnAttackOverWallNotEnforced");
		}		
	}
	if (m_AttackOverWallAllowedFlag != m_AttackOverWallPerceptionPredictor.IsActivated())
	{
		if (m_AttackOverWallAllowedFlag)
		{
			m_AttackOverWallPerceptionPredictor.Activate();
		}
		else
		{
			if (!m_AttackOverWallEnforcedFlag)
			{
				m_AttackOverWallPerceptionPredictor.Deactivate();
			}
		}		
	}

	bool attackOverWallFeasableFlag = m_AttackOverWallPerceptionPredictor.IsActivated();
	if (attackOverWallFeasableFlag)
	{		
		Vec3 scanPivotPos = GetEntity()->GetWorldPos();
		scanPivotPos.z += m_Config.m_AttackOverWallPredictionHaloOffsetZ;
		m_AttackOverWallPerceptionPredictor.SetScanPivot(scanPivotPos);
		m_AttackOverWallPerceptionPredictor.Progress();

		attackOverWallFeasableFlag = m_AttackOverWallPerceptionPredictor.HasAttentionTargetBeenVisibleLately();
	}

	if (m_AttackOverWallSignaledFlag != attackOverWallFeasableFlag)
	{
		if (attackOverWallFeasableFlag)
		{
			SendSignalForced(m_Config.m_AttackOverWallAllowedSignal.c_str());				
		}
		else
		{
			SendSignalForced(m_Config.m_AttackOverWallDisallowedSignal.c_str());
		}
		m_AttackOverWallSignaledFlag = attackOverWallFeasableFlag;
	}
}


// ============================================================================
//	Enable all the Husk trails.
//
void MastermindModuleInstance::EnableHuskTrails()
{
	ModuleInstanceHuskInfos::const_iterator iter = m_HuskEntities.begin();
	ModuleInstanceHuskInfos::const_iterator iterEnd = m_HuskEntities.end();
	for (iter = m_HuskEntities.begin() ; iter != iterEnd; ++iter)
	{
#if defined(MASTERMIND_USE_NEW_HUSKS)
		MastermindHusk::CMastermindHuskEntity * huskExtention = GetHuskEntityExtension(iter->m_EntityID);
		if (huskExtention != NULL)
		{
			if ( !(huskExtention->IsDead()) )
			{
				huskExtention->RequestEnableTrailEffect();
			}
		}
#else
		IEntity* entity;
		entity = gEnv->pEntitySystem->GetEntity(iter->m_EntityID);
		if (entity != NULL)
		{
			EntityScripts::CallScriptFunction(entity, entity->GetScriptTable(), 
				"EnableTrailEffect");
		}
#endif
	}
}


// ============================================================================
//	Disable all the Husk trails.
//
void MastermindModuleInstance::DisableHuskTrails()
{
	ModuleInstanceHuskInfos::const_iterator iter = m_HuskEntities.begin();
	ModuleInstanceHuskInfos::const_iterator iterEnd = m_HuskEntities.end();
	for (iter = m_HuskEntities.begin() ; iter != iterEnd; ++iter)
	{
#if defined(MASTERMIND_USE_NEW_HUSKS)
		MastermindHusk::CMastermindHuskEntity * huskExtention = GetHuskEntityExtension(iter->m_EntityID);
		if (huskExtention != NULL)
		{
			if (!(huskExtention->IsDead()))
			{
				huskExtention->RequestDisableTrailEffect();
			}			
		}
#else
		IEntity* entity;
		entity = gEnv->pEntitySystem->GetEntity(iter->m_EntityID);
		if (entity != NULL)
		{
			EntityScripts::CallScriptFunction(entity, entity->GetScriptTable(), 
				"DisableTrailEffect");
		}
#endif
	}
}


// ============================================================================
//	Progress the directed EMP weapon.
//
//	In:		The current time index (>= 0.0f) (in seconds).
//
void MastermindModuleInstance::ProgressDirectedEMP(const float now)
{
	if (!m_DirectedEMP.IsRunning())
	{
		return;
	}

	Vec3 firingAtPos;
	if (!RetrieveDirectedEMPTargetPos(&firingAtPos))
	{	// This should normally never occur!
		assert(false);
		m_DirectedEMP.CancelCharging();
		return;
	}

	Vec3 firingFromPos;
	if (!RetrieveDirectedEMPFiringFromPos(&firingFromPos))
	{	// This should normally never occur!
		assert(false);
		m_DirectedEMP.CancelCharging();
		return;
	}

	Vec3 firingDir = firingAtPos - firingFromPos;	
	if (firingDir.NormalizeSafe() == 0.0f)
	{	// We can fire in any direction really, because the target is exactly on the start position
		// (should normally never happen!)
		firingDir.Set(1.0f, 0.0f, 0.0f);
	}
				
	m_DirectedEMP.Progress(firingFromPos, firingDir);
}


// ============================================================================
//	Retrieve the position where to fire the Directed EMP at.
//
//	Out:	The world-space position where to fire at (NULL is invalid!)
//
//	Returns:	True if a position was returned; otherwise false.
//
bool MastermindModuleInstance::RetrieveDirectedEMPTargetPos(Vec3* worldPos) const
{
	assert(worldPos != NULL);

	const float adjust = m_DirectedEMPGuessOffset * g_MastermindDirectedEMPGuessAdjustInterval;
	*worldPos = m_LastKnownAttentionTargetPos + (GetEntity()->GetWorldRotation().GetColumn0() * adjust);
	return true;
}


// ============================================================================
//	Retrieve the position where to fire the Directed EMP from.
//
//	Out:	The world-space position where to fire from (NULL is invalid!)
//
//	Returns:	True if a position was returned; otherwise false.
//
bool MastermindModuleInstance::RetrieveDirectedEMPFiringFromPos(Vec3* worldPos) const
{
	assert(worldPos != NULL);
	IEntity* entity = GetEntity();
	assert(entity != NULL);

	const FormationJointIndex formationJointIndex = m_HuskFormationController.GetDirectedEMPFiringFromFormationJointIndex();
	if (formationJointIndex >= 0)
	{	// Just take the world-space position of the first available entity that is linked to
		// this formation joint index.
		ModuleInstanceHuskEntityIDs huskEntityIDs;
		RetrieveHuskEntitiesLinkedWithFormationJointIndex(
			formationJointIndex, &huskEntityIDs);
		int entityIndex;
		int entitiesAmount = huskEntityIDs.GetSize();
		for (entityIndex = 0 ; entityIndex < entitiesAmount ; entityIndex++)
		{
			const IEntity* huskEntity = gEnv->pEntitySystem->GetEntity(huskEntityIDs[0]);
			if (huskEntity != NULL)
			{
				*worldPos = huskEntity->GetWorldPos();
				return true;
			}
		}		
	}

	JointID jointID;
	Vec3 localPos = m_JointController.RetrieveEntityJointTranslation(
		entity, g_MastermindFallBackDirectedEMPLaunchJointName, &jointID);
	if (jointID >= 0)
	{
		*worldPos = entity->GetWorldTM().TransformPoint(localPos);
		return true;
	}
	
	*worldPos = Vec3(ZERO);
	return false;
}


// ============================================================================
//	Progress the health-bar.
//
void MastermindModuleInstance::ProgressHealthBar()
{	
	if (g_pGameCVars->g_MastermindHealth != 0)
	{
		m_HealthBar.SetProgressValue(GetActor()->GetHealthAsRoundedPercentage() * 0.01f);
		m_HealthBar.Render();
	}
}


// ============================================================================
//	Send all remaining Husks into a kamikaze attack on the attack target.
//
void MastermindModuleInstance::SendAllHusksIntoKamikaze()
{
	ModuleInstanceHuskInfos::const_iterator iter;
	ModuleInstanceHuskInfos::const_iterator endIter = m_HuskEntities.end();
	for (iter = m_HuskEntities.begin() ; iter != endIter ; ++iter)
	{
		SendHuskIntoKamikaze(iter->m_EntityID);
	}
}


// ============================================================================
//	Select a random Husk to be send into a kamikaze attack.
//
//	Returns:	The index of the selected Husk (into m_HuskEntities) or -1
//				if none could be selected.
//
int MastermindModuleInstance::SelectRandomKamikazeHusk() const
{
	int huskIndex;
	int husksAmount = m_HuskEntities.size();
	
	const int candidateCount = (int)std::count_if(m_HuskEntities.begin(), m_HuskEntities.end(), CanHuskBeSendIntoKamikaze);
	if (candidateCount <= 0)
	{
		return -1;
	}

	int candidateSkipCount = Random(candidateCount);

	for (huskIndex = 0 ; huskIndex < husksAmount ; huskIndex++)
	{
		if (CanHuskBeSendIntoKamikaze(m_HuskEntities[huskIndex]))
		{
			if (candidateSkipCount <= 0)
			{
				return huskIndex;
			}

			candidateSkipCount--;
		}
	}

	// We should never get here!
	assert(false);
	return -1;
}


// ============================================================================
//	Query of a Husk can be send into kamikaze.
//
//	In:		The husk information.
//
//	Returns:	True if the Husk can be send into kamikaze; otherwise false.
//
bool MastermindModuleInstance::CanHuskBeSendIntoKamikaze(const ModuleInstanceHuskInfo& huskInfo)
{
	return (huskInfo.m_StateID == ModuleInstanceHuskInfo::sidInFormation);
}


// ============================================================================
//	Find the fragment ID that corresponds with an attack ID.
//
//	In:		The animation context.
//	In:		The attack ID (an invalid one will abort!)
//
//	Returns:	The corresponding fragment ID (FRAGMENT_ID_INVALID if it could
//				not be found!)
//
FragmentID MastermindModuleInstance::FindAttackFragmentID( 
	const SAnimationContext& context, const Mastermind::AttackID attackID)
{
	FragmentID fragmentID = FRAGMENT_ID_INVALID;

	switch (attackID)
	{
	case Mastermind::AttackID_HeavyBlastLeft:
		fragmentID = context.controllerDef.m_fragmentIDs.Find("HuskFormationHeavyBlastRight");
		break;

	case Mastermind::AttackID_HeavyBlastRight:
		fragmentID = context.controllerDef.m_fragmentIDs.Find("HuskFormationHeavyBlastLeft");
		break;

	default:
		// We should never get here!
		assert(false);
		break;
	}

	if (fragmentID == FRAGMENT_ID_INVALID)
	{
		CryLog("MastermindModuleInstance::FindAttackFragmentID(): Unable to find animation fragment for attack ID %i!", (int)attackID);
	}

	return fragmentID;
}


// ============================================================================
//	Perform specific initializations in the very first update.
//
//	In:		The current time index (in seconds).
//
void MastermindModuleInstance::HandleFirstUpdate(const float now)
{
	m_SpawnedTimeIndex = now;

	m_ShieldRechargedTimeIndex = now + m_Config.m_ShieldRechargeInitialDelay;

	RequestReinforcements(false);
}


// ============================================================================
//	Get the actor that corresponds with the owning entity.
//
//	Returns:	The actor or NULL if it could not be obtained.
//
const CActor* MastermindModuleInstance::GetActor() const
{
	Agent agent(GetEntity());
	if (!agent.IsValid())
	{
		return NULL;
	}
	return (const CActor*)agent.GetActor();
}


IAnimatedCharacter* MastermindModuleInstance::GetAnimatedCharacter()
{
	CActor* actor = GetActor();
	IF_LIKELY (actor != NULL)
	{
		return actor->GetAnimatedCharacter();
	}
	return NULL;
}


IActionController* MastermindModuleInstance::GetActionController()
{
	IAnimatedCharacter* animatedCharacter = GetAnimatedCharacter();
	IF_LIKELY (animatedCharacter != NULL)
	{
		return animatedCharacter->GetActionController();
	}
	return NULL;
}


// ============================================================================
//	Get the uniform scaling of the entity.
//
//	Returns:	The scale value.
//
float MastermindModuleInstance::GetUniformEntityScale() const
{
	const Vec3& scale = GetEntity()->GetScale();

	return max(max(scale.x, scale.y), scale.z);
}


// ============================================================================
//	Get the maximum amount of Husks we are allowed to spawn.
//
//	Using this function so that we can easily apply debug modifiers.
//
//	Returns:	The maximum amount of Husks (>= 0).
//
int MastermindModuleInstance::GetMaxHusksAmount() const
{
	return m_HuskUsageConfig.m_HuskResurrectionAmount;
}


// ============================================================================
//	Get the amount of husks as a uniform scaling value.
//
//	Returns:	The amount of husks in the range of [0.0f .. 1.0f] (with 0.0f
//				= empty, 1.0f = full).
//
float MastermindModuleInstance::GetHuskAmountScale() const
{	
	const int maxHusksAmount = GetMaxHusksAmount();
	if (maxHusksAmount > 0.0f)
	{
		return (float)m_HuskEntities.size() / (float)maxHusksAmount;
	}
	return 0.0f;
}


} // namespace Mastermind