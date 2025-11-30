// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance - Directed EMP.
// ====
// ==== Mastermind weapon: A direct EMP that is used to drain nano-suit energy
// ==== from the player (can be fired through walls).
// ====
//


#include "StdAfx.h"

#include "MastermindInstanceDirectedEMP.h"

#include "../MastermindConfig.h"

#include <IAIObject.h>
#include <IAIObjectManager.h>
#include "IGameRulesSystem.h"
#include "GameRules.h"
#include "../../Agent.h"

#include "MastermindInstance.h"


namespace Mastermind
{	


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- Settings -- Settings -- Settings -- Settings -- Settings -- Settings --
//
// ============================================================================
// ============================================================================
// ============================================================================

// The range of the EMP (this is not the length of the cone because we will
// start 'half-way' depending on the start radius of the blast) (>= 0.0f)
// (in meters). So this it the travel distance of the shock-wave.
static const float g_DirectedEMPRange = 30.0f;

// The start radius of the directed EMP cone (>= 0.0f) (in meters).
static const float g_DirectedEMPStartRadius = 2.0f;

// The end radius of the directed EMP cone (>= 0.0f) (in meters).
static const float g_DirectedEMPEndRadius = 8.0f;

// How long it takes to charge the EMP (>= 0.0f) (in seconds).
static const float g_DirectedEMPChargeDuration = 1.0f;

// How long it takes for the EMP shock-wave to travel from start to
// end of the cone (>= 0.0f) (in seconds).
static const float g_DirectedEMPShockWaveTravelDuration = 1.2f;

// The distance between the start of the cone and the actual start of the 
// shock-wave (>= 0.0f) (in meters).
static const float g_DirectedEMPShockWaveStartOffset = (g_DirectedEMPStartRadius * g_DirectedEMPRange) / (g_DirectedEMPEndRadius - g_DirectedEMPStartRadius);

// Effect names:
static const char g_DirectedEMPEffectNameChargeUp[] = "mastermind_proto.buff.cloud";
static const char g_DirectedEMPEffectNameAreaWarning[] = "Crysis3_weapon_mastermind.general.reviving_hands";
static const char g_DirectedEMPEffectNameEMP[] = "mastermind_proto.buff.cloud";


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstanceDirectedEMP -- ModuleInstanceDirectedEMP --
//
// ============================================================================
// ============================================================================
// ============================================================================


ModuleInstanceDirectedEMP::ModuleInstanceDirectedEMP() :
	m_OwnerInstance(NULL)
	, m_StateID(StateUndefined)
	, m_ChargingStartTimeIndex(-1.0f)
	, m_DischargeStartTimeIndex(-1.0f)
	, m_DischargeEndTimeIndex(-1.0f)
	, m_ConeStartPos(ZERO)
	, m_ConeForwardNormal(ZERO)
	, m_ConeUpNormal(ZERO)
	, m_ConeRightNormal(ZERO)
	, m_EMPSphere(Vec3(ZERO), 0.0f)	
	, m_EMPHitTypeID(0)
{
	assert( (g_DirectedEMPEndRadius - g_DirectedEMPStartRadius) != 0.0f);
}


ModuleInstanceDirectedEMP::~ModuleInstanceDirectedEMP()
{
	PurgeAllEffects(); // Safety code.
}


// ============================================================================
//	Setup the directed EMP controller.
//
//	In,out:		Pointer to the owner module instance (NULL is invalid!)
//
void ModuleInstanceDirectedEMP::Setup(MastermindModuleInstance* ownerInstance)
{
	assert(ownerInstance != NULL);
	m_OwnerInstance = ownerInstance;

	const MastermindModuleInstanceConfig& config = m_OwnerInstance->GetConfig();

	m_ChargeUpEffect.SetParticleEffectName(config.m_EffectNameEMPChargeUp);
#if !defined(MASTERMIND_USE_LIGHTNING_ARCS_FOR_LINK_EFFECT)
	m_WarningAreaEffect.SetParticleEffectName(config.m_LightningEffectEMPWarningArea.m_EffectName);
#else
	m_WarningAreaEffect.SetLightningEffect(&config.m_LightningEffectEMPWarningArea);
#endif
	m_DirectedEMPEffect.SetParticleEffectName(config.m_EffectNameEMPWave);
	
	CGameRules* gameRules = g_pGame->GetGameRules();
	assert(gameRules != NULL);
	m_EMPHitTypeID = gameRules->GetHitTypeId(config.m_DirectedEMPHitType);
	if (m_EMPHitTypeID == 0)
	{
		CryLog("Mastermind::ModuleInstanceDirectedEMP::Setup(): Invalid hit type '%s'!", config.m_DirectedEMPHitType.c_str());
	}
	
	SetState(StateIdle);
}


// ============================================================================
//	Destroy the controller and release all resources.
//
void ModuleInstanceDirectedEMP::Destroy()
{
	PurgeAllEffects();
}


void ModuleInstanceDirectedEMP::Serialize(TSerialize ser)
{
	ser.BeginGroup("MastermindModuleInstanceDirectedEMP");

	ser.EnumValue("StateID", m_StateID, StateUndefined, StateLast);
	ser.Value("ChargingStartTimeIndex", m_ChargingStartTimeIndex);
	ser.Value("DischargeStartTimeIndex", m_DischargeStartTimeIndex);
	ser.Value("DischargeEndTimeIndex", m_DischargeEndTimeIndex);
	ser.Value("ConeStartPos", m_ConeStartPos);
	ser.Value("ConeForwardNormal", m_ConeForwardNormal);
	ser.Value("ConeUpNormal", m_ConeUpNormal);
	ser.Value("ConeRightNormal", m_ConeRightNormal);
	ser.Value("EMPSphereCenter", m_EMPSphere.center);
	ser.Value("EMPSphereRadius", m_EMPSphere.radius);

	// Effects don't need to be serialized.

	ser.EndGroup();
}


// ============================================================================
//	Progress the directed EMP.
//
//	In:		The world-space pivot position of the directed EMP cone.
//	In:		The world-space forward normal vector of the directed EMP cone.
//
void ModuleInstanceDirectedEMP::Progress(const Vec3& pivotWorldPos, const Vec3& forwardNormal)
{
	ProgressState(pivotWorldPos, forwardNormal);

	ProgressEffects();

#if defined(MASTERMIND_EDITOR_ONLY)
	if (g_pGameCVars->g_MastermindDebugEMP != 0)
	{
		DebugRender();
	}
#endif
}


// ============================================================================
//	Start charging the directed EMP.
//
void ModuleInstanceDirectedEMP::StartCharging()
{
	SetState(StateCharging);
}


// ============================================================================
//	Cancel charging the directed EMP.
//
void ModuleInstanceDirectedEMP::CancelCharging()
{
	SetState(StateIdle);
}


// ============================================================================
//	Fire the charged directed EMP (if possible).
//
void ModuleInstanceDirectedEMP::FireCharged()
{
	if ((m_StateID == StateCharging) && !m_ConeForwardNormal.IsZero())
	{
		SetState(StateWaveDischarge);
	}
	else
	{
		SetState(StateIdle);
	}
}


// ============================================================================
//	Query if the weapon is running.
//
//	Returns:	True if running; otherwise false.
//
bool ModuleInstanceDirectedEMP::IsRunning() const
{
	switch (m_StateID)
	{
	case StateUndefined:
	case StateIdle:
		return false;

	case StateCharging:
	case StateWaveDischarge:
		return true;

	default:
		break;
	}

	// We should never get here!
	assert(false);
	return false;
}


// ============================================================================
//	Set the state.
//
//	In:		The new state ID (StateUndefined is invalid!)
//
void ModuleInstanceDirectedEMP::SetState(const StateID newStateID)
{
	switch (m_StateID)
	{
	case StateUndefined:
		break;

	case StateIdle:
		// We don't know a firing direction yet.
		m_ConeForwardNormal.zero();
		break;

	case StateCharging:		
		m_ChargingStartTimeIndex = -1.0f;
		m_ChargeUpEffect.StopEmitter();
		m_WarningAreaEffect.StopEmitter();
		break;

	case StateWaveDischarge:
		m_DirectedEMPEffect.StopEmitter();
		break;

	default:
		// This should not occur!
		assert(false);
		break;
	}

	m_StateID = newStateID;

	switch (newStateID)
	{
	case StateUndefined:
	default:
		// This should not occur!
		assert(false);
		break;

	case StateIdle:
		break;

	case StateCharging:
		m_ChargingStartTimeIndex = gEnv->pTimer->GetCurrTime();
		break;

	case StateWaveDischarge:
		m_DischargeStartTimeIndex = gEnv->pTimer->GetCurrTime();
		m_DischargeEndTimeIndex = m_DischargeStartTimeIndex + g_DirectedEMPShockWaveTravelDuration;
		break;
	}
}


// ============================================================================
//	Progress the state of the directed EMP.
//
//	In:		The world-space pivot position of the directed EMP cone.
//	In:		The world-space forward normal vector of the directed EMP cone.
//
void ModuleInstanceDirectedEMP::ProgressState(const Vec3& pivotWorldPos, const Vec3& forwardNormal)
{
	const float now = gEnv->pTimer->GetCurrTime();

	switch (m_StateID)
	{
	case StateUndefined:
	default:
		break;

	case StateIdle:
		return;

	case StateCharging:		
		{
			// Reconstruct the latest cone position and orientation, so that we know how to
			// fire the directed EMP when the Mastermind decides to do so
			m_ConeStartPos = pivotWorldPos - (forwardNormal * g_DirectedEMPShockWaveStartOffset);
			m_ConeForwardNormal = forwardNormal;
			m_ConeRightNormal = forwardNormal.Cross(Vec3(0.0f, 0.0f, 1.0f));
			CRY_ASSERT_MESSAGE(!m_ConeRightNormal.IsZero(), "ModuleInstanceDirectedEMP::Progress(): Cannot fire directed EMP straight up or down!");
			m_ConeUpNormal = m_ConeRightNormal.Cross(m_ConeForwardNormal);

			// Use pivotWorldPos and not m_ConeStartPos because m_ConeStartPos is only used
			// to 'shape' the EMP wave so to speak.
			m_ChargeUpEffect.SetPosition(pivotWorldPos);
			Vec3 endPos = pivotWorldPos + (m_ConeForwardNormal * g_DirectedEMPRange);				
			m_WarningAreaEffect.BetweenPoints(pivotWorldPos, endPos);

			// We will wait until the behavior decides to fire the directed EMP.
		}
		return;

	case StateWaveDischarge:
		{			
			assert(g_DirectedEMPShockWaveTravelDuration > 0.0f);
			float interpol = (gEnv->pTimer->GetCurrTime() - m_DischargeStartTimeIndex) / g_DirectedEMPShockWaveTravelDuration;
			const bool finalFlag = (interpol >= 1.0f);
			if (finalFlag)
			{
				interpol = 1.0f;
			}

			m_EMPSphere.center = m_ConeStartPos + (m_ConeForwardNormal * (g_DirectedEMPShockWaveStartOffset + (g_DirectedEMPRange * interpol)));
			m_EMPSphere.radius = g_DirectedEMPStartRadius + ((g_DirectedEMPEndRadius - g_DirectedEMPStartRadius) * interpol);

			m_DirectedEMPEffect.SetPosition(m_EMPSphere.center);

			ApplyEMPDamageOnHostileAgents(&m_EMPSphere);

			if (finalFlag)
			{
				SetState(StateIdle);
				return;
			}
		}
		return;
	}

	// We should never get here!
	assert(false);
}


// ============================================================================
//	Apply EMP damage on hostile enemies in an area.
//
//	In:		The sphere search area (null will abort!)
//
void ModuleInstanceDirectedEMP::ApplyEMPDamageOnHostileAgents(const Sphere* searchArea) const
{
	ApplyEMPDamageOnNearbyHostilesFiltered(searchArea, AIOBJECT_PLAYER);
	ApplyEMPDamageOnNearbyHostilesFiltered(searchArea, AIOBJECT_ACTOR);
}


// ============================================================================
//	Apply EMP damage on hostile enemies in an area.
//
//	In:		The sphere search area (null will abort!)
//	In:		The object filter (must be an AIOBJECT_xxx value).
//
void ModuleInstanceDirectedEMP::ApplyEMPDamageOnNearbyHostilesFiltered(
	const Sphere* searchArea, short filter) const
{
	IAIObjectManager& aiObjectManager = *gEnv->pAISystem->GetAIObjectManager();
	
	IAIObjectIter* aiObjectIter = aiObjectManager.GetFirstAIObjectInRange(
		OBJFILTER_TYPE, filter,
		searchArea->center, searchArea->radius,
		false);	// (3D range test)

	if (aiObjectIter != NULL)
	{
		const float sphereAreaRadiusSq = searchArea->radius * searchArea->radius;

		IEntity* otherEntity = NULL;
		while (IAIObject* aiObject = aiObjectIter->GetObject())
		{
			Agent otherAgent(aiObject);
			assert(otherAgent.IsValid());

			if (ShouldAgentBeDamaged(otherAgent, searchArea->center, sphereAreaRadiusSq))
			{
				otherEntity = otherAgent.GetEntity();
				ApplyEMPDamageOnEntity(otherEntity);

				// We pretend that the EMP is also some sort of 'echo location' technology,
				// so notify the Mastermind that we 'sensed' something.
				NotifyMastermindEnemySensed(otherEntity);
			}

			aiObjectIter->Next();
		}

		aiObjectIter->Release();
	}
}


// ============================================================================
//	Query if we should apply EMP damage on an agent.
//
//	In:		The agent.
//	In:		The center of the EMP sphere (in world-space).
//	In:		The squared radius of the EMP sphere (in world-space).
//
//	Returns:	True if the agent should receive EMP damage; otherwise false.
//
bool ModuleInstanceDirectedEMP::ShouldAgentBeDamaged(
	Agent& targetAgent, const Vec3& sphereCenterPos, const float sphereRadiusSq) const
{
	if (!targetAgent.IsEnabled())
	{
		return false;
	}

	const EntityId ownerEntityId = m_OwnerInstance->GetEntityID();
	if (targetAgent.GetEntityID() == ownerEntityId)
	{
		return false;
	}

	IEntity* entity = targetAgent.GetEntity();
	if (!targetAgent.IsHostile(ownerEntityId))
	{
		return false;
	}

	if (Distance::Point_PointSq(targetAgent.GetPos(), sphereCenterPos) > sphereRadiusSq)
	{
		return false;
	}

	return true;
}


// ============================================================================
//	Apply EMP damage on an entity.
//
//	In,out:		The target entity (NULL will abort!)
//
void ModuleInstanceDirectedEMP::ApplyEMPDamageOnEntity(IEntity* entity) const
{
	if (entity == NULL)
	{
		return;
	}

	assert(m_OwnerInstance != NULL);
	const MastermindModuleInstanceConfig& config = m_OwnerInstance->GetConfig();

	Vec3 fakeImpactPos = entity->GetWorldPos();
	fakeImpactPos.z += 2.0f;
	Vec3 fakeImpactDir = m_ConeForwardNormal;
	HitInfo hitInfo(m_OwnerInstance->GetEntityID(), entity->GetId(), (EntityId)0, 
		config.m_DirectedEMPPhysicalDamage,
		0.0f, 0, 0, 
		m_EMPHitTypeID,
		fakeImpactPos,
		fakeImpactDir, 
		-fakeImpactDir);

	hitInfo.remote = false;
	hitInfo.projectileId = (EntityId)0;

	CGameRules *gameRules = g_pGame->GetGameRules();
	assert(gameRules != NULL);
	gameRules->ClientHit(hitInfo);		
}


// ============================================================================
//	Notify the Mastermind we 'sensed' a hostile entity.
//
//	In:		The entity (NULL is invalid!)
//
void ModuleInstanceDirectedEMP::NotifyMastermindEnemySensed(const IEntity* entity) const
{
	assert(entity != NULL);
	assert(m_OwnerInstance != NULL);
	m_OwnerInstance->EnemySensedByDirectedEMP(entity);
}


// ============================================================================
//	Progress all effects.
//
void ModuleInstanceDirectedEMP::ProgressEffects()
{
	m_ChargeUpEffect.Update();
	m_WarningAreaEffect.Update();
}


// ============================================================================
//	Purge all the effects (this will also release all resources).
//
void ModuleInstanceDirectedEMP::PurgeAllEffects()
{
	m_ChargeUpEffect.ReleaseAll();
	m_WarningAreaEffect.ReleaseAll();
}


#if defined(MASTERMIND_EDITOR_ONLY)

// ============================================================================
//	Render the directed EMP in its current state.
//
void ModuleInstanceDirectedEMP::DebugRender()
{
	const ColorF color = Col_Green;
	const float fadeDelay = 0.5f;
	const float thickness = 0.25f;

	const float now = gEnv->pTimer->GetCurrTime();

	IPersistantDebug* debugRenderer = gEnv->pGame->GetIGameFramework()->GetIPersistantDebug();
	assert(debugRenderer != NULL);

	debugRenderer->Begin("MastermindModuleInstanceDebugGraphics", false);

	switch (m_StateID)
	{
	case StateUndefined:
	default:
		break;

	case StateIdle:
		return;

	case StateCharging:
		{
			float interpol = (now - m_ChargingStartTimeIndex) / g_DirectedEMPChargeDuration;
			if (interpol > 1.0f)
			{
				interpol = 1.0f;
			}
			DebugRenderLineConeSection(
				debugRenderer,
				m_ConeStartPos, m_ConeForwardNormal, m_ConeUpNormal, m_ConeRightNormal,
				g_DirectedEMPShockWaveStartOffset, 
				g_DirectedEMPStartRadius * interpol,
				g_DirectedEMPShockWaveStartOffset + g_DirectedEMPRange, 
				g_DirectedEMPEndRadius * interpol,
				color, fadeDelay);
		}
		return;

	case StateWaveDischarge:
		DebugRenderEMPWave(m_EMPSphere.center, m_ConeForwardNormal, m_ConeUpNormal, m_ConeRightNormal, m_EMPSphere.radius);
		return;
	}

	// We should never get here!
	assert(false);
}


void ModuleInstanceDirectedEMP::DebugRenderLineConeSection(
	IPersistantDebug* debugRenderer,
	const Vec3& coneStartPos, 
	const Vec3& forwardNormal, const Vec3& upNormal, const Vec3& rightNormal,
	const float startOffset, const float startRadius,
	const float endOffset, const float endRadius,
	const ColorF color, const float timeOut)
{
	const float spacingDistance = 0.5f;

	int index;
	int stepsAmount = (int)((endRadius * gf_PI2) / spacingDistance);
	if (stepsAmount <= 0)
	{
		stepsAmount = 1;
	}
	float angle;
	float sinAngle, cosAngle;	
	Vec3 startPos, endPos;
	for (index = 0 ; index < stepsAmount ; index++)
	{
		angle = gf_PI2 * (((float)index) / ((float)stepsAmount));

		sincos_tpl(angle, &sinAngle, &cosAngle);

		startPos = coneStartPos + (forwardNormal * startOffset) + (upNormal * cosAngle) + (rightNormal * sinAngle);
		endPos = coneStartPos + (forwardNormal * endOffset) + (upNormal * cosAngle) + (rightNormal * sinAngle);
		
		debugRenderer->AddLine(startPos, endPos, color, timeOut);
	}
}


void ModuleInstanceDirectedEMP::DebugRenderEMPWave(
	const Vec3& centerPos, const Vec3& forwardNormal, const Vec3& upNormal, const Vec3& rightNormal, const float radius)
{
	const ColorF color = Col_Green;
	const float fadeDelay = 0.5f;
	const float thickness = 0.25f;

	IPersistantDebug* debugRenderer = gEnv->pGame->GetIGameFramework()->GetIPersistantDebug();
	assert(debugRenderer != NULL);

	debugRenderer->Begin("MastermindModuleInstanceDebugGraphics", false);

	debugRenderer->AddCylinder(centerPos, forwardNormal, radius, thickness, color, fadeDelay);

	const float circum = radius * gf_PI2;
	int stepsAmount = ((int)(circum / 0.3f)) / 2;
	if (stepsAmount <= 0)
	{
		stepsAmount = 1;
	}
	int index;
	float angle;
	float sinAngle, cosAngle;
	Vec3 endPos;
	Vec3 dir;
	for (index = 0 ; index < stepsAmount ; index++)
	{
		angle = gf_PI2 * (((float)index) / ((float)stepsAmount));

		sincos_tpl(angle, &sinAngle, &cosAngle);
		dir = (rightNormal * sinAngle) + (upNormal * cosAngle);
		debugRenderer->AddCylinder(centerPos, dir, thickness, radius, color, fadeDelay);
	}
}


#endif // defined(MASTERMIND_EDITOR_ONLY)

} // namespace Mastermind
