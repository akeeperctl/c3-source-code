// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance - Perception Predictor
// ====
// ==== This is a helper system that tries to predict if a target can be seen 
// ==== from other positions near the Mastermind. It is used for example to
// ==== determine if the Mastermind could raise the Husk formation upwards so
// ==== that they can fire at the attention targets over walls and such.
// ====
//


#include "StdAfx.h"

#include "MastermindInstancePerceptionPredictor.h"

#include "CryAssert.h"

#include <IAIObject.h>
#include "Weapon.h"
#include "../../Agent.h"
#include "../../../Actor.h"
#include "../../../Single.h"

#include "../Module/MastermindModule.h"

#include "../MastermindConfig.h"


// If this label is defined then we will render debug information for the ray-casts.
#if defined(MASTERMIND_EDITOR_ONLY)
#define MASTERMIND_DEBUG_RENDER_RAY_CASTS
#endif


// >> Implementation details:
//
//	This module basically casts rays from regular positions on a circle (or 'halo'),
//	towards the current attention target. Normally, the pivot of the circle is placed
//	above the Mastermind, roughly in the area where the raised formation of Husks will
//	be (hence the term 'halo').
//
//	The advantage of using a circle is that the Mastermind can actually
//	spot targets that are hiding behind a wall because the circle extents
//	outwards (see image below). Also, it allows for some lenience for when the
//	target is moving behind the wall, or for when the wall is rather 
//	irregularly shaped.
//
//   *--*---*------*---*-*  (halo)
//                       :
//             O         :  (ray coming down)
//            \|/    +-+ :
//            /|\    | |  :
//            ###    | |  :
//          /// \\\  | |  A    (attention target)
//	-----------------+ +--------------------------
//   Mastermind (4 arms, 6 legs)
//

// >> Favorable Predictions:
//
//	The perception predictions turned out to be 'too' accurate so I had to add
//	some 'fuzzy logic' to make it more natural. The problem was that initially,
//	with only one positive sighting, the Mastermind would raise the formation
//	when he couldn't spot the target himself. Although this is fine for lower 
//	walls that we can shoot over, it is not fine for large walls where we would 
//	rather have the Mastermind turn a corner so that it comes in full view
//	of the target and can put much more fire onto him (otherwise it would only
//	expose a single Husk to fire at the player, the rest was hidden behind the 
//	large wall. 
//
//	So, to fix this I added a rule that states that a certain amount of the 
//	perception prediction points that had a positive sighting should be on
//	both sides of 2 planes. These planes run vertically through the pivots
//	of both the Mastermind and the attention target. The planes are somewhat
//	to the left and right of the Mastermind's pivot position. Because we
//	want to find positive sightings on both sides of the planes we make sure
//	that the Mastermind will never raise the formation prematurely but instead
//	keep walking towards the attention target until it can actually see it.
//
//	Example of when we don't want the Mastermind (M) to raise the formation 
//	(*) because it cannot see the attention target (A) himself (top view),
//	and one of the perception prediction positions returned a positive
//	sighting:
//
//		  * *
//		*  M  *
//		: * *
//		: +--------------------
//		: |
//		A | Very high building
//	      |
//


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


// How far to offset the planes we use for examining the distribution of 
// positive perception sightings on the 'halo' (>= 0.0f) (in meters).
static const float g_FavourableDistributionPlaneOffset = 1.0f;


#if defined(MASTERMIND_DEBUG_RENDER_RAY_CASTS)

// Debug color used to render the ray-casts.
static const ColorF g_RayCastDebugColor = Col_Yellow;

// Debug rendering time-out duration (>= 0.0f) (in seconds).
static const float g_RayCastDebugTimeout = 0.5f;

// Debug color to signal that the target was seen during a scan.
static const ColorF g_TargetSeenColor = Col_Green;

// How long to show the debug target seen signal (>= 0.0f) (in seconds).
static const float g_TargetSeenDebugTimeout = 0.1f;

#endif


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstancePerceptionPredictorConfig -- 
//
// ============================================================================
// ============================================================================
// ============================================================================


ModuleInstancePerceptionPredictorConfig::ModuleInstancePerceptionPredictorConfig() :
	m_HaloRadius(0.0f)
	, m_ScanIntervalsAmount(1)
	, m_MaxRayCastDistance(0.0f)
	, m_BecommingVisibleRampUpDelay(0.0f)
	, m_BecommingHiddenRampDownDelay(0.0f)
{
}


ModuleInstancePerceptionPredictorConfig::ModuleInstancePerceptionPredictorConfig(
	const float haloRadius, 
	const int scanIntervalsAmount, 
	const float maxRayCastDistance, 
	const float becommingVisibleRampUpDelay, 
	const float becommingHiddenRampDownDelay) :
	m_HaloRadius(haloRadius)
	, m_ScanIntervalsAmount(scanIntervalsAmount)
	, m_MaxRayCastDistance(maxRayCastDistance)
	, m_BecommingVisibleRampUpDelay(becommingVisibleRampUpDelay)
	, m_BecommingHiddenRampDownDelay(becommingHiddenRampDownDelay)
{
}


void ModuleInstancePerceptionPredictorConfig::Serialize(TSerialize ser)
{
	ser.BeginGroup("ModuleInstancePerceptionPredictorConfig");

	ser.Value("HaloRadius", m_HaloRadius);
	ser.Value("ScanIntervalsAmount", m_ScanIntervalsAmount);
	ser.Value("MaxRayCastDistance", m_MaxRayCastDistance);
	ser.Value("BecommingVisibleRampUpDelay", m_BecommingVisibleRampUpDelay);
	ser.Value("BecommingHiddenRampDownDelay", m_BecommingHiddenRampDownDelay);

	ser.EndGroup();
}


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstancePerceptionPredictor -- ModuleInstancePerceptionPredictor --
//
// ============================================================================
// ============================================================================
// ============================================================================


ModuleInstancePerceptionPredictor::ModuleInstancePerceptionPredictor() :
	m_OwnerModuleInstance(NULL)
	, m_Config()
	, m_ScanPivotPos(ZERO)
	, m_ActivatedFlag(false)
	, m_ScanCycleIndex(-1)
	, m_QueuedRayID((QueuedRayID)0)
	, m_ScanResults()
	, m_AttentionTargetEntityID((EntityId)0)
	, m_AttentionTargetSeenFlag(false)
	, m_AttentionTargetLastSeenTime(-1.0f)
	, m_PerceptionState(psidUndefined)
	, m_PerceptionTimeIndex(-1.0f)
	, m_ScanCycleIsFavourable(false)
{
}


ModuleInstancePerceptionPredictor::~ModuleInstancePerceptionPredictor()
{
	CancelPendingRayCast();
}


// ============================================================================
//	Setup the predictor.
//
//	In:		The owner module instance (NULL is invalid!)
//
void ModuleInstancePerceptionPredictor::Setup(MastermindModuleInstance* owner)
{
	assert(owner != NULL);
	m_OwnerModuleInstance = owner;
}


// ============================================================================
//	Select the 'halo' scan range mode.
//
//	In this mode we basically emit ray-cast down onto the attention target,
//  starting at regular intervals on a circular 'halo' that is located
//	somewhere above the Mastermind.
//
void ModuleInstancePerceptionPredictor::SelectHaloScanMode(const ModuleInstancePerceptionPredictorConfig& config)
{
	assert(config.m_HaloRadius >= 0.0f);
	assert(config.m_ScanIntervalsAmount > 0);
	assert(config.m_ScanIntervalsAmount <= MASTERMIND_PERCEPTION_PREDICTOR_MAX_HALO_INTERVALS);
	assert(config.m_MaxRayCastDistance >= 0.0f);
	assert(config.m_BecommingVisibleRampUpDelay >= 0.0f);
	assert(config.m_BecommingHiddenRampDownDelay >= 0.0f);

	m_Config = config;
}


// ============================================================================
//	Set the scan pivot position in world-space.
//
//	In:		The world-space scanning pivot position.
//
void ModuleInstancePerceptionPredictor::SetScanPivot(const Vec3 worldPos)
{
	m_ScanPivotPos = worldPos;
}


void ModuleInstancePerceptionPredictor::Serialize(TSerialize ser)
{
	ser.BeginGroup("ModuleInstancePerceptionPredictor");

	m_Config.Serialize(ser);

	ser.Value("ActivatedFlag", m_ActivatedFlag);
	ser.Value("ScanPivotPos", m_ScanPivotPos);
	
	// The following variables won't be serialized because we will just restart the
	// scan cycle when reloading (ray-casts are not serialized!)
	//	m_ScanCycleIndex
	//	m_QueuedRayID
	//  m_ScanResults

	ser.Value("AttentionTargetEntityID", m_AttentionTargetEntityID);
	ser.Value("AttentionTargetSeenFlag", m_AttentionTargetSeenFlag);
	ser.Value("AttentionTargetLastSeenTime", m_AttentionTargetLastSeenTime);
	ser.EnumValue("PerceptionState", m_PerceptionState, psidUndefined, psidLast);
	ser.Value("PerceptionTimeIndex", m_PerceptionTimeIndex);
	ser.Value("ScanCycleIsFavourable", m_ScanCycleIsFavourable);

	ser.EndGroup();

	if (ser.IsReading())
	{	// Just restart the scan cycle because we cannot serialize
		// ray-cast queries!
		StartScanCycle();
	}
}


// ============================================================================
//	Activate the predictor (if needed).
//
//	Calling this function assumes that we never saw the current attention
//	target before.
//
void ModuleInstancePerceptionPredictor::Activate()
{
	if (m_ActivatedFlag)
	{
		return;
	}

	m_ActivatedFlag = true;

	StartScanCycle();

	// Pretend we never saw the target before.	
	m_AttentionTargetEntityID = (EntityId)0;
	m_AttentionTargetLastSeenTime = -1.0f;
	m_ScanCycleIsFavourable = false;
	SetPerceptionState(psidHidden);
}


// ============================================================================
//	Progress the perception predictor (if needed).
//
void ModuleInstancePerceptionPredictor::Progress()
{
	if (!m_ActivatedFlag)
	{
		return;
	}

	// Progress the scan cycle first so that we always have the latest 
	// perception information before we decide on if the attention target is
	// currently visible or not.
	ProgressScanCycle();
	ProgressPerceptionState();
}


// ============================================================================
//	Deactivate the prediction predictor (if needed).
//
//	This function will also release any resources or pending ray-casts, so
//	that it can be used when the Mastermind module instance is reset.
//
void ModuleInstancePerceptionPredictor::Deactivate()
{
	if (!m_ActivatedFlag)
	{
		return;
	}

	StopScanCycle();

	m_ActivatedFlag = false;
}


// ============================================================================
//	Query if the attention target has been visible.
//
//	Returns:	True if the target has been visible lately; otherwise false.
//
bool ModuleInstancePerceptionPredictor::HasAttentionTargetBeenVisibleLately() const
{
	if (!m_ActivatedFlag)
	{
		return false;
	}

	// If we didn't have enough positive sightings in the previous cycle then
	// we should wait before marking the target as 'visible' (also see
	// 'Favorable Predictions' at the top of this file).
	if (!m_ScanCycleIsFavourable)
	{
		return false;
	}

	switch (m_PerceptionState)
	{
	case psidUndefined:
	default:
		break;

	case psidHidden:
	case psidBecommingVisible:
		return false;

	case psidVisible:
	case psidBecomingHidden:
		return true;
	}

	// We should never get here!
	assert(false);
	return false;
}


// ============================================================================
//	Get the position from which to perform the current scan in the cycle.
//
//	In:			The scan cycle index (>= 0).
//
//	Returns:	The world-space start scan position.
//
Vec3 ModuleInstancePerceptionPredictor::GetScanCyclePos(const int scanCycleIndex) const
{
	assert(m_Config.m_ScanIntervalsAmount > 0);

	// Try to cover all directions regularly (quick and dirty way to do this for now).		
	const float angle = 
		( ( ((float)(scanCycleIndex)) / ((float)m_Config.m_ScanIntervalsAmount) ) * gf_PI * 0.5f) +
		( ((float)(scanCycleIndex & 3)) * gf_PI * 0.5f );

	float sinAngle, cosAngle;
	sincos_tpl(angle, &sinAngle, &cosAngle);
	Vec3 pos = m_ScanPivotPos;
	pos.x += sinAngle * m_Config.m_HaloRadius;
	pos.y += cosAngle * m_Config.m_HaloRadius;
	
	return pos;
}


// ============================================================================
//	Start a scan cycle.
//
//	Warning: this function will also be call from within Serialize()!
//
void ModuleInstancePerceptionPredictor::StartScanCycle()
{
	CancelPendingRayCast(); // (Just in case).
	
	m_AttentionTargetSeenFlag = false;	
	m_ScanCycleIndex = 0;
}


// ============================================================================
//	Progress the scan cycle
//
void ModuleInstancePerceptionPredictor::ProgressScanCycle()
{	
	EntityId attentionTargetEntityID = (EntityId)0;
	IEntity* attentionTargetEntity = m_OwnerModuleInstance->GetLiveTargetEntity();
	if (attentionTargetEntity != NULL)
	{
		attentionTargetEntityID = attentionTargetEntity->GetId();
	}	
	if (attentionTargetEntityID != m_AttentionTargetEntityID)
	{	// If the attention target changed then restart the scan cycle because
		// we assume we have not seen the target before.
		m_AttentionTargetEntityID = attentionTargetEntityID;
		m_AttentionTargetLastSeenTime = -1.0f;
		StartScanCycle();
	}

	if (m_AttentionTargetEntityID == (EntityId)0)
	{
		return;
	}

	if (IsRayCastPending())
	{
		return;
	}	

	const float now = gEnv->pTimer->GetCurrTime();

	if (m_AttentionTargetSeenFlag)
	{
		m_AttentionTargetLastSeenTime = now;
	}

	if (m_ScanCycleIndex >= m_Config.m_ScanIntervalsAmount)
	{	// We completed a scan cycle, now determine if we could see the target from 
		// enough positions to make it worthwhile to respond to it.
		m_ScanCycleIsFavourable = IsPredictionCycleFavourable();

		// Restart the scan cycle.
		StartScanCycle();
	}

	const Vec3 rayStartPos = GetScanCyclePos(m_ScanCycleIndex);
	IAIObject* aiObject = NULL;
	// Note: we are not using the attention target here but the actual entity
	// that it represents. This will basically enable the Mastermind to cheat 
	// a bit, but it is the only way to make him properly 'look behind walls'.
	// Otherwise, the player can have moved and we will never hit him with
	// ray-casts. Anyways, the current approach is better because it will often 
	// look as if the Mastermind raised the formation in order to try and 
	// spot you. We rely on the behavior selection tree to make sure the 
	// Mastermind doesn't cheat too much and thus ignores cloaked targets
	// (for which we have a different Husk formation anyways).
	//IAIObject* aiObject = GetAttentionTarget();	
	if (attentionTargetEntity != NULL)
	{
		aiObject = attentionTargetEntity->GetAI();
	}
	if (aiObject != NULL)
	{
		Vec3 targetPos;		
		if (RetrieveScanTargetPos(aiObject, &targetPos))
		{		
			QueueRayCast(rayStartPos, targetPos);
		}
	}

	m_ScanResults[m_ScanCycleIndex] = false; // Pessimism: assume we cannot see the target from here.
	m_ScanCycleIndex++;

#if defined(MASTERMIND_DEBUG_RENDER_RAY_CASTS)
	if (g_pGameCVars->g_MastermindDebugRaisedFormation != 0)
	{
		IPersistantDebug* debugRenderer = gEnv->pGame->GetIGameFramework()->GetIPersistantDebug();
		assert(debugRenderer != NULL);

		debugRenderer->Begin("MastermindModuleInstanceDebugGraphics", false);

		if (HasAttentionTargetBeenVisibleLately())
		{
			const float debugHeight = 7.0f;
			debugRenderer->AddCylinder(
				m_ScanPivotPos + Vec3(0.0f, 0.0f, debugHeight * 0.5f), 
				Vec3(0.0f, 0.0f, 1.0f), 
				0.8f, debugHeight, 
				g_TargetSeenColor, g_TargetSeenDebugTimeout);
		}
	}
#endif
}


// ============================================================================
//	Stop a scan cycle.
//
//	This function will also release any resources or pending ray-casts, so
//	that it can be used when the Mastermind module instance is reset.
//
void ModuleInstancePerceptionPredictor::StopScanCycle()
{
	CancelPendingRayCast(); // (Just in case).

	m_AttentionTargetSeenFlag = false;
	m_ScanCycleIndex = 0;
}


// ============================================================================
//	Query if the current prediction cycle has been favorable in the sense that
//	a majority of sightings have been positive.
//
//	For a full explanation, see 'Favorable Predictions' at the top of the file.
//
//	Returns:	True of the prediction cycle was favorable for moving the
//				formation to the pivot of the 'halo'; otherwise false.
//
bool ModuleInstancePerceptionPredictor::IsPredictionCycleFavourable() const
{
	assert(m_OwnerModuleInstance != NULL);
	const Vec3& ownerEntityPos = m_OwnerModuleInstance->GetEntity()->GetWorldPos();
	const IEntity* targetEntity = GetAttentionTargetAssociatedEntity();
	if (targetEntity == NULL)
	{
		assert(false);
		return false;
	}
	const Vec3& targetEntityPos = targetEntity->GetWorldPos();
	Vec3 aboveTargetEntityPos = targetEntityPos;
	aboveTargetEntityPos.z += 1.0f; // (Quick and dirty way to align the plane vertically upwards).

	// Construct a plane through the pivot of the Mastermind and the
	// attention target so that we can classify the successful scan 
	// positions into either 'left' or 'right.	
	Plane plane = Plane::CreatePlane(ownerEntityPos, targetEntityPos, aboveTargetEntityPos);
	if (!plane.n.IsZero())
	{	
		Plane adjustedPlane = plane;
		adjustedPlane.d += g_FavourableDistributionPlaneOffset;
		if (!IsPredictionCycleDistributedOnBothSidesOfPlane(adjustedPlane))
		{
			return false;
		}
		adjustedPlane = plane;
		adjustedPlane.d -= g_FavourableDistributionPlaneOffset;
		if (!IsPredictionCycleDistributedOnBothSidesOfPlane(adjustedPlane))
		{
			return false;
		}

	}
	// Else, if both entities are right on top of each other then the perception
	// prediction is always favorable (we should be able to see the
	// target for sure!)
	
	return true;
}


// ============================================================================
//	Query if the distribution of positive sightings of the last cycle is on
//	both sides of a 3D plane.
//
//	For a full explanation, see 'Favorable Predictions' at the top of the file.
//
//	In:			The plane in world-space.
//
//	Returns:	True if there were positive sightings on both sides of the 
//				plane; otherwise false.
//
bool ModuleInstancePerceptionPredictor::IsPredictionCycleDistributedOnBothSidesOfPlane(
	const Plane& plane) const
{
	int index;

	bool frontFlag = false;
	bool backFlag = false;
	Vec3 scanPos;
	float distance;
	for (index = 0 ; index < m_Config.m_ScanIntervalsAmount ; index++)
	{
		if (m_ScanResults[index])
		{
			scanPos = GetScanCyclePos(index);
			distance = plane.DistFromPlane(scanPos);
			if (distance > 0.0f)
			{
				frontFlag = true;
			}
			else if (distance < 0.0f)
			{
				backFlag = true;
			}
			if (frontFlag && backFlag)
			{
				return true;
			}
		}		
	}

	return false;
}


// ============================================================================
//	Retrieve the target position to scan for.
//
//	This function tries to return a position where it is very likely to hit
//	the attention target at, when performing a ray-cast.
//
//	In:		The AI object (NULL will abort!)
//	Out:	Return-value: the position to ray-cast at (in world-space) (NULL is
//			invalid!)
//
//	Returns:	True if we returned a valid position; otherwise false 
//				(return-value is undefined).
//
bool ModuleInstancePerceptionPredictor::RetrieveScanTargetPos(IAIObject* aiObject, Vec3* resultPos) const
{
	assert(resultPos != NULL);
	resultPos->zero();

	Agent agent(aiObject);
	if (!agent.IsValid())
	{
		return false;
	}
	IAIActor* aiActor = agent.GetAIActor();
	if (aiActor == NULL)
	{
		return false;
	}
	IAIActorProxy* proxy = aiActor->GetProxy();
	if (proxy == NULL)
	{
		return false;
	}
	SAIBodyInfo bodyInfo;
	proxy->QueryBodyInfo(bodyInfo);
	*resultPos = bodyInfo.vEyePos; // This closely mimics how the vision map module works.
                                   // Later on we may want to add prediction logic and such
	                               // so that the Mastermind might be able to guess from 
	                               // which end of the wall you might re-appear.
	return true;
}


// ===========================================================================
//	Queue a ray-cast to determine if we can 'see' the attention target.
//
//	Note: this function should alway be called through the entire inheritance 
//	tree.
//
//	In:		The start position of the ray (in world-space).
//	In:		The direction at which to fire the ray (in world-space).
//
void ModuleInstancePerceptionPredictor::QueueRayCast(
	const Vec3& rayStartPos, const Vec3& rayEndPos)
{
	CancelPendingRayCast(); // (Just in case).

	Vec3 rayNormal = rayEndPos - rayStartPos;
	rayNormal.NormalizeSafe();

	static const int objTypes = ent_all;
	static const int flags = (geom_colltype_ray << rwi_colltype_bit) | rwi_colltype_any | (7 & rwi_pierceability_mask) | (geom_colltype14 << rwi_colltype_bit);

	static PhysSkipList skipList;
	skipList.clear();

	AppendRayCastSkipList(&skipList);

	m_QueuedRayID = g_pGame->GetRayCaster().Queue(
		RayCastRequest::HighPriority,
		RayCastRequest(
		rayStartPos, 
		rayNormal * m_Config.m_MaxRayCastDistance,
		objTypes,
		flags,
		!skipList.empty() ? &skipList[0] : NULL,
		skipList.size()),
		functor(*this, &ModuleInstancePerceptionPredictor::OnRayCastDataReceived));

#if defined(MASTERMIND_DEBUG_RENDER_RAY_CASTS)
	if (g_pGameCVars->g_MastermindDebugRaisedFormation != 0)
	{

		IPersistantDebug* debugRenderer = gEnv->pGame->GetIGameFramework()->GetIPersistantDebug();
		assert(debugRenderer != NULL);

		debugRenderer->Begin("MastermindModuleInstanceDebugGraphics", false);

		debugRenderer->AddSphere(
			rayStartPos, 0.5f,
			g_RayCastDebugColor, g_RayCastDebugTimeout);
		debugRenderer->AddLine(
			rayStartPos,
			rayStartPos + (rayNormal * m_Config.m_MaxRayCastDistance),
			g_RayCastDebugColor, g_RayCastDebugTimeout);		
		debugRenderer->AddSphere(rayEndPos, 0.5f, g_RayCastDebugColor, g_RayCastDebugTimeout);

	}
#endif
}


// ============================================================================
//	Cancel a possible pending ray-cast (if needed).
//
//	This function will also request a new ray-cast to be performed as soon
//	as possible.
//
void ModuleInstancePerceptionPredictor::CancelPendingRayCast()
{
	if (!IsRayCastPending())
	{
		return;
	}

	g_pGame->GetRayCaster().Cancel(m_QueuedRayID);
	m_QueuedRayID = (QueuedRayID)0;	
}


// ============================================================================
//	Query if a ray-cast is pending.
//
//	Returns:	True if a ray-cast is pending; otherwise false.
//
bool ModuleInstancePerceptionPredictor::IsRayCastPending() const
{
	return (m_QueuedRayID != (QueuedRayID)0);
}


// ===========================================================================
//	Event: received ray-cast data for constructing the hazard warning area.
//
//	In:		The ray ID.
//	In:		The ray-cast results.
//
void ModuleInstancePerceptionPredictor::OnRayCastDataReceived(
	const QueuedRayID& rayID, const RayCastResult& result)
{
	if (!IsRayCastPending())
	{
		return;
	}

	m_QueuedRayID = 0;
	
	if (result)
	{
		IEntity* collisionEntity = gEnv->pEntitySystem->GetEntityFromPhysics(result->pCollider);
		if (collisionEntity != NULL)
		{
			if ( (m_AttentionTargetEntityID != 0) && (m_AttentionTargetEntityID == collisionEntity->GetId()) )
			{	// We 'saw' the target during this scan cycle!
				m_AttentionTargetSeenFlag = true;
				m_ScanResults[m_ScanCycleIndex - 1] = true;
			}
		}
	}
}


// ===========================================================================
//	Append the list of entities that we should skip while performing the
//	ray-cast towards the attention target.
//
//	In,Out:		The skip list to which to append new entries (NULL is invalid!)
//
void ModuleInstancePerceptionPredictor::AppendRayCastSkipList(PhysSkipList* skipList)
{
	assert(skipList != NULL);
	m_OwnerModuleInstance->AppendPerceptionSkipList(skipList);

	// Make sure we ignore all the weapons the attention target is carrying.
	IEntity* attentionTargetEntity = m_OwnerModuleInstance->GetLiveTargetEntity();
	if (attentionTargetEntity != NULL)
	{
		Agent agent(attentionTargetEntity);
		if (agent.IsValid())
		{
			const CActor* actor = (CActor *)agent.GetActor();
			if (actor != NULL)
			{
				CWeapon* weapon = actor->GetWeapon(actor->GetCurrentItemId());
				if (weapon != NULL)
				{
					CSingle::GetSkipEntities(weapon, *skipList);
				}
			}
		}
	}
}


// ============================================================================
//	Set the perception state.
//
//	In:		The new perception state (psidUndefined is invalid!)
//
void ModuleInstancePerceptionPredictor::SetPerceptionState(const PerceptionStateID newPerceptionState)
{
	if (m_PerceptionState == newPerceptionState)
	{
		return;
	}

	const float now = gEnv->pTimer->GetCurrTime();

	m_PerceptionState = newPerceptionState;
	switch (newPerceptionState)
	{
	case psidUndefined:
	default:
		// We should never get here!
		assert(false);
		return;

	case psidHidden:
		m_PerceptionTimeIndex = -1.0f;
		break;

	case psidBecommingVisible:
		// If the ray-casts keep hitting the attention target for long enough we 
		// will actually accept it as being visible.
		m_PerceptionTimeIndex = now + m_Config.m_BecommingVisibleRampUpDelay;
		break;

	case psidVisible:
		m_PerceptionTimeIndex = -1.0f;
		break;

	case psidBecomingHidden:
		// If we fail to hit the attention target with ray-casts for too long 
		// we will have to discard it at and mark it as hidden.
		m_PerceptionTimeIndex = m_AttentionTargetLastSeenTime + m_Config.m_BecommingHiddenRampDownDelay;		
		break;
	}
}


// ============================================================================
//	Progress the perception state of the current attention target.
//
void ModuleInstancePerceptionPredictor::ProgressPerceptionState()
{
	// Track change in perception target.
	const EntityId currentAttentionEntityID = GetAttentionTargetAssociatedEntityID();
	if (currentAttentionEntityID != m_AttentionTargetEntityID)
	{
		m_AttentionTargetEntityID = currentAttentionEntityID;
		SetPerceptionState(psidHidden);
	}

	if (m_AttentionTargetLastSeenTime < 0.0f)
	{
		SetPerceptionState(psidHidden);		
	}

	const float now = gEnv->pTimer->GetCurrTime();

	switch (m_PerceptionState)
	{
	case psidUndefined:
	default:
		// We should never get here!
		assert(false);
		return;

	case psidHidden:
		if (m_AttentionTargetSeenFlag)
		{
			SetPerceptionState(psidBecommingVisible);
			break;
		}
			
		m_PerceptionTimeIndex = now + m_Config.m_BecommingVisibleRampUpDelay;		
		break;

	case psidBecommingVisible:
		if (m_PerceptionTimeIndex <= now)
		{
			if ( (m_AttentionTargetLastSeenTime - now) < m_Config.m_BecommingVisibleRampUpDelay)
			{
				SetPerceptionState(psidVisible);
				break;
			}
			else
			{	// Try again to see if we can perceive the target multiple times
				// during the buffer time since the last time we saw it.
				m_PerceptionTimeIndex = m_AttentionTargetLastSeenTime + m_Config.m_BecommingVisibleRampUpDelay;				
			}
		}
		break;

	case psidVisible:
		if (!m_AttentionTargetSeenFlag)
		{	// Give the target time to be seen again before we abandon it.			
			SetPerceptionState(psidBecomingHidden);
			break;
		}
		break;

	case psidBecomingHidden:
		if (m_AttentionTargetSeenFlag)
		{
			SetPerceptionState(psidVisible);
			break;
		}

		if (m_PerceptionTimeIndex <= now)
		{
			SetPerceptionState(psidHidden);
			break;
		}
		break;
	}
}


// ============================================================================
//	Get the attention target of the owner Mastermind entity.
//
//	Returns:	The attention target or NULL if none could be obtained.
//
IAIObject* ModuleInstancePerceptionPredictor::GetAttentionTarget() const
{
	return m_OwnerModuleInstance->GetAttentionTarget();
}


// ============================================================================
//	Get the entity ID that is associated with the attention target.
//
//	Returns:	The ID of the entity that has our current attention (or 0
//				if it could not be obtained).
//
EntityId ModuleInstancePerceptionPredictor::GetAttentionTargetAssociatedEntityID() const
{
	Agent agent(m_OwnerModuleInstance->GetEntity());
	const IAIObject* aiObject = agent.GetLiveTarget();
	if (aiObject == NULL)
	{
		return (EntityId)0;
	}
	return aiObject->GetEntityID();
}


// ============================================================================
//	Get the entity that is associated with the attention target.
//
//	Returns:	The entity that has our current attention (or NULL
//				if it could not be obtained).
//
IEntity* ModuleInstancePerceptionPredictor::GetAttentionTargetAssociatedEntity() const
{
	const EntityId entityID = GetAttentionTargetAssociatedEntityID();
	if (entityID == (EntityId)0)
	{
		return NULL;
	}

	return gEnv->pEntitySystem->GetEntity(entityID);
}


} // namespace Mastermind