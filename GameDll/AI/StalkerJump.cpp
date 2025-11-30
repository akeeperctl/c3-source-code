#include "StdAfx.h"
#include "StalkerJump.h"
#include <IAIObject.h>
#include <IAIActor.h>
#include "Agent.h"
#include "GameAIEnv.h"
#include "Actor.h"
#include "GameCVars.h"
#include "GameRules.h"
#include "PlayerStateEvents.h"
#include "Player.h"
#include "ICryMannequin.h"

const char* FRAGMENT_NAME_JUMPLOOP = "JumpAttack_Loop";
const char* FRAGMENT_NAME_JUMPFALL = "JumpAttack_Land";

class CAnimActionStalkerJump : public TPlayerAction
{
public:
	typedef TPlayerAction TBase;

	DEFINE_ACTION("StalkerJump");

	CAnimActionStalkerJump()
		:TBase(PP_PlayerActionUrgent, FRAGMENT_ID_INVALID, TAG_STATE_EMPTY)
		,m_fixedOption(OPTION_IDX_INVALID)
	{
	}

	// IAction
	virtual void OnInitialise()
	{
		PickFixedRandomOption();

		const static uint32 FRAGMENT_CRC_JUMPLOOP = gEnv->pSystem->GetCrc32Gen()->GetCRC32Lowercase( FRAGMENT_NAME_JUMPLOOP );
		const FragmentID fragID = m_context->controllerDef.m_fragmentIDs.Find(FRAGMENT_CRC_JUMPLOOP);
		SetFragment(fragID, TAG_STATE_EMPTY, m_fixedOption);
	}
	// ~IAction

	void RequestFall()
	{
		const static uint32 FRAGMENT_CRC_JUMPFALL = gEnv->pSystem->GetCrc32Gen()->GetCRC32Lowercase( FRAGMENT_NAME_JUMPFALL );
		const FragmentID fragID = m_context->controllerDef.m_fragmentIDs.Find(FRAGMENT_CRC_JUMPFALL);
		SetFragment(fragID, TAG_STATE_EMPTY, m_fixedOption);
	}

private:
	void PickFixedRandomOption()
	{
		m_fixedOption = Random(min(OPTION_IDX_INVALID, OPTION_IDX_RANDOM));
	}

	uint32 m_fixedOption;
};



IAIActor* GetIAIActor(EntityId entityID)
{
	if (IEntity* entity = gEnv->pEntitySystem->GetEntity(entityID))
		if (IAIObject* ai = entity->GetAI())
			return ai->CastToIAIActor();

	return 0;
}

StalkerJumpInstance::StalkerJumpInstance()
	: m_startPos(ZERO)
	, m_targetPos(ZERO)
	, m_jumpVel(ZERO)
	, m_bodyDir(ZERO)
	, m_predictedAirTime(0.0f)
	, m_timer(0.0f)
	, m_state(Idle)
	, m_triggerJumpImpulse(false)
	, m_pAnimActionStalkerJump(NULL)
{
	m_queuedRayIDs[0] = 0;
	m_queuedRayIDs[1] = 0;
}

void StalkerJumpInstance::Init(EntityId entityID)
{
	CGameAIInstanceBase::Init(entityID);
	ReadParams();

	Agent stalker(entityID);

	Vec3 apex(ZERO);
	if (CalculateJumpParabola(stalker, apex))
		QueueSweepTest(stalker, apex);
	else
		SendSignal("OnCalculateJumpParabolaFailed");

	m_pAnimActionStalkerJump = NULL;
}

void StalkerJumpInstance::Destroy()
{
	CancelPendingRays();

	SAFE_RELEASE(m_pAnimActionStalkerJump);
}

void StalkerJumpInstance::ReadParams()
{
	m_params = StalkerJumpParams();

	if (IEntity* entity = gEnv->pEntitySystem->GetEntity(m_entityID))
	{
		SmartScriptTable jumpTable;
		IScriptTable* entityTable = entity->GetScriptTable();

		if (entityTable != NULL && entityTable->GetValue("Jump", jumpTable))
		{
			jumpTable->GetValue("anticipationTime", m_params.anticipationTime);
			jumpTable->GetValue("preLandTime", m_params.preLandTime);
			jumpTable->GetValue("hitTime", m_params.hitTime);
			jumpTable->GetValue("tailTime", m_params.tailTime);
			jumpTable->GetValue("apexAdd", m_params.apexAdd);
			jumpTable->GetValue("hitDamage", m_params.hitDamage);
			jumpTable->GetValue("hitRadius", m_params.hitRadius);
			jumpTable->GetValue("targetImpulse", m_params.targetImpulse);
			jumpTable->GetValue("gravity", m_params.gravity);
			jumpTable->GetValue("predictionTime", m_params.predictionTime);
			jumpTable->GetValue("targetOffset", m_params.targetOffset);
		}
	}
}

void StalkerJumpInstance::Update(float frameTime)
{
	m_timer += frameTime;

	if (m_state >= Anticipation && m_state < Finished)
		AlignBodyToJumpDir();

	UpdateCurrentState();

	SetCustomGravityDuringJump();

#ifndef _RELEASE
	if (g_pGameCVars->ai_DebugStalkerJump)
		DebugDraw();
#endif
}

void StalkerJumpInstance::OnAnimEventJump()
{
	// For some reason we get several events from the animation.
	// Filter and make sure we're in the right state.

	if (m_state == Anticipation)
	{
		// Queue take off for next update
		//TakeOff();
		m_timer = m_params.anticipationTime;
	}
}

bool StalkerJumpInstance::CalculateJumpParabola(Agent& stalker, Vec3& apex)
{
	IAIObject* target = stalker ? stalker.GetAttentionTarget() : 0;
	assert(target);

	if (target)
	{
		if (IEntity* targetEntity = target->GetEntity())
		{
			const Vec3 start = stalker.GetEntityPos();
			const Vec3 end = CalculateTargetPosition(start, targetEntity);

			m_startPos = start;
			m_targetPos = end;

			CalculateJumpVelocity(start, end, m_jumpVel, m_predictedAirTime, apex);

			return true;
		}
	}

	return false;
}

void StalkerJumpInstance::Anticipate()
{
	m_triggerJumpImpulse = false;

	Agent stalker(GetEntityID());
	IAIObject* target = stalker ? stalker.GetAttentionTarget() : 0;
	assert(target);

	if (target)
	{
		SendSignal("OnAnticipate");

		Vec3 bodyDir = m_targetPos - m_startPos;
		bodyDir.z = 0.0f;
		bodyDir.Normalize();

		m_state = Anticipation;
		m_timer = 0.0f;
		m_bodyDir = bodyDir;

		IAnimatedCharacter* pAnimatedCharacter = stalker.GetActor()->GetAnimatedCharacter();
		IActionController* pActionController = pAnimatedCharacter ? pAnimatedCharacter->GetActionController() : NULL;
		if (pActionController)
		{
			m_pAnimActionStalkerJump = new CAnimActionStalkerJump();
			m_pAnimActionStalkerJump->AddRef();
			pActionController->Queue(*m_pAnimActionStalkerJump);
		}
		else
			stalker.SetAnimationGraphInput(AIAG_ACTION, "jumpAttack");
	}
}

void StalkerJumpInstance::TakeOff()
{
	Agent stalker(GetEntityID());
	assert(stalker.IsValid());

	if (stalker)
	{
		SendSignal("OnTakeOff");
		SetPlayerStateToStalkerAttack();
		PrepareActorStateForJump(stalker);
		SetCustomGravityDuringJump();

		ForceDisableGroundAlign(true);

		m_state = AirborneWaitForPreLand;
		m_timer = 0.0f;
		m_triggerJumpImpulse = true;
	}
}

void StalkerJumpInstance::PreLand()
{
	SendSignal("OnPreLand");

	Agent stalker(GetEntityID());
	assert(stalker.IsValid());

 	if (stalker)
	{
		IAnimatedCharacter* pAnimatedCharacter = stalker.GetActor()->GetAnimatedCharacter();
		IActionController* pActionController = pAnimatedCharacter ? pAnimatedCharacter->GetActionController() : NULL;
		if (pActionController)
		{
			CRY_ASSERT(m_pAnimActionStalkerJump != NULL);
			m_pAnimActionStalkerJump->RequestFall();
		}
		else
			stalker.ResetAnimationGraphInput(AIAG_ACTION);
	}

	m_state = AirborneWaitForHit;
}

void StalkerJumpInstance::TryHit()
{
	Agent stalker(GetEntityID());
	assert(stalker.IsValid());

	if (stalker)
	{
		m_state = AirborneWaitForLand;

		IAIObject* target = stalker.GetLiveTarget();
		CActor* targetActor = target ? static_cast<CActor*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(target->GetEntityID())) : 0;

		bool hitTarget = false;

		if (targetActor)
		{
			Vec3 stalkerPos = stalker.GetEntityPos();

			hitTarget = stalkerPos.GetSquaredDistance(targetActor->GetEntity()->GetWorldPos()) < sqr(m_params.hitRadius);
			if (hitTarget)
			{
				InflictDamageOnTarget(stalkerPos, targetActor);

				if (targetActor->IsClient() && targetActor->IsPlayer())
				{
					CPlayer* targetPlayer = static_cast<CPlayer*>(targetActor);
					const bool inArmorMode = targetPlayer->GetNanoSuit()->GetActiveMode() == eNanoSuitMode_Armor;
					const bool supercharged = targetPlayer->IsPerkActive(ePerk_TeamSuitBoost);
					if (!inArmorMode && !supercharged)
					{
						KnockDownClient(targetActor);
					}
				}

				// 'OnHit' must be sent after the damage infliction
				// to make sure the health has been lowered.
				SendSignal("OnHit");
			}
		}

		if (!hitTarget)
			SendSignal("OnMiss");
	}
}

void StalkerJumpInstance::Land()
{
	SendSignal("OnLand");
	m_state = Tail;
	m_timer = 0.0f;

	ForceDisableGroundAlign(false);
}

void StalkerJumpInstance::Finish()
{
	if (IAIActor* pAIActor = GetIAIActor(m_entityID))
		pAIActor->ResetBodyTargetDir();
	SendSignal("OnFinish");
	m_state = Finished;
}

void StalkerJumpInstance::CalculateJumpVelocity(const Vec3& startPos3D, const Vec3& endPos3D, Vec3& jumpVel3D, float& airTime, Vec3& apex3D)
{
	// Transform the start, end positions from 3D space into 2D space where start is at [0, 0].
	// X in this 2D coordinate system corresponds to the length along the floor plane,
	// and Y is straight off the Z value.
	Vec3 startToEnd3D = endPos3D - startPos3D;
	Vec3 xAxis(startToEnd3D.x, startToEnd3D.y, 0);
	float xAxisLength = xAxis.NormalizeSafe();
	Vec2 start2D(0, 0);
	Vec2 end2D(xAxisLength, startToEnd3D.z);
	Vec2 gravity2D(0, m_params.gravity);
	Vec2 jumpVel2D;

	// Find jump apex (highest point on parabola, with a user specified offset)
	float highestY = max(start2D.y, end2D.y);
	float apexY = highestY + m_params.apexAdd;

	// Calculate time from start to apex (y-axis)
	float s1 = apexY - start2D.y;
	float t1 = sqrt((2.f * s1) / -gravity2D.y);

	// Calculate velocity needed to reach apex (y-axis)
	jumpVel2D.y = -gravity2D.y * t1;

	// Calculate time from apex to end (y-axis)
	float s2 = apexY - end2D.y;
	float t2 = sqrt((2.f * s2) / -gravity2D.y);

	// Time for entire jump
	airTime = t1 + t2;

	// And last, but not least, calculate velocity in x-axis
	float s3 = (end2D.x - start2D.x);
	jumpVel2D.x = s3 / airTime;

	// Transform the velocity back from 2D space into 3D space
	jumpVel3D = (jumpVel2D.x * xAxis) + (jumpVel2D.y * Vec3(0,0,1));

	// Store apex point
	const Vec3 gravity3D(0, 0, gravity2D.y);
	apex3D = gravity3D*0.5f*sqr(t1) + jumpVel3D*t1 + startPos3D;

	// Debug: Plot the parabola
	if (g_pGameCVars->ai_DebugStalkerJump)
	{
		const float stepSize = 0.04f;
		for (float time = 0.0f; time <= airTime; time += stepSize)
		{
			Vec3 plotPos(gravity3D*0.5f*sqr(time) + jumpVel3D*time + startPos3D);

			IPersistantDebug* debug = g_pGame->GetIGameFramework()->GetIPersistantDebug();
			debug->Begin("StalkerJump", false);
			debug->AddSphere(plotPos, 0.1f, Col_Salmon, 15.0f);
		}
	}
}

void StalkerJumpInstance::AlignBodyToJumpDir()
{
	if (IAIActor* pAIActor = GetIAIActor(m_entityID))
		pAIActor->SetBodyTargetDir(m_bodyDir);
}

void StalkerJumpInstance::UpdateCurrentState()
{
	switch (m_state)
	{
	case Anticipation:
		if (m_timer > m_params.anticipationTime)
			TakeOff();
		break;

	case AirborneWaitForPreLand:
		if (g_pGameCVars->ai_DebugStalkerJump)
			DrawExpectedPos();
		if (m_timer > m_predictedAirTime - m_params.preLandTime)
			PreLand();
		break;

	case AirborneWaitForHit:
		if (g_pGameCVars->ai_DebugStalkerJump)
			DrawExpectedPos();
		if (m_timer > m_predictedAirTime - m_params.hitTime)
			TryHit();
		break;

	case AirborneWaitForLand:
		if (g_pGameCVars->ai_DebugStalkerJump)
			DrawExpectedPos();
		if (m_timer > m_predictedAirTime)
			Land();
		break;

	case Tail:
		if (m_timer > m_params.tailTime)
			Finish();
		break;

	default:
		break;
	}
}

void StalkerJumpInstance::DrawExpectedPos()
{
	const float time = m_timer;
	const Vec3 gravity(0, 0, m_params.gravity);
	const Vec3 plotPos(gravity*0.5*sqr(time) + m_jumpVel*time + m_startPos);
	IPersistantDebug* debug = g_pGame->GetIGameFramework()->GetIPersistantDebug();
	debug->Begin("StalkerJump", false);
	debug->AddSphere(plotPos, 0.3f, Col_DarkOrchid, 15.0f);
}

void StalkerJumpInstance::InflictDamageOnTarget(const Vec3& stalkerPos, CActor* targetPlayer)
{
	HitInfo hit;
	hit.type = CGameRules::EHitType::Melee;
	hit.damage = m_params.hitDamage;
	hit.pos = stalkerPos;
	hit.dir = targetPlayer->GetEntity()->GetWorldPos() - stalkerPos;
	hit.shooterId = m_entityID;
	hit.targetId = targetPlayer->GetEntityId();
	g_pGame->GetGameRules()->ServerHit(hit);
}

void StalkerJumpInstance::KnockDownClient(CActor* targetPlayer)
{
	// Screen effect (dirt, blur and whatnot)
	SNanoSuitEvent suitEvent;
	suitEvent.event = eNanoSuitEvent_ACTION;
	suitEvent.sParam = "JumpedByStalker";
	targetPlayer->SendActorSuitEvent(suitEvent);

	targetPlayer->KnockDown(m_params.targetImpulse);

	SendSignal("TargetWasKnockedDown");
}

void StalkerJumpInstance::QueueSweepTest(Agent& stalker, const Vec3& apex)
{
	m_state = WaitForSweepTest;

	Vec3 start = m_startPos;
	Vec3 end = m_targetPos;

	// Avoid hitting the floor
	start.z += 0.3f;
	end.z += 0.3f;

	Vec3 startToApex = apex - start;
	Vec3 apexToEnd = end - apex;

	// Skip stalker physics
 	std::vector<IPhysicalEntity*> skipList;
 	if (IEntity* stalkerEntity = gEnv->pEntitySystem->GetEntity(GetEntityID()))
 		skipList.push_back(stalkerEntity->GetPhysics());

	// Skip target physics
	IAIObject* targetAiObj = stalker ? stalker.GetAttentionTarget() : 0;
	assert(targetAiObj);
	if (targetAiObj)
	{
		if (IEntity* targetEntity = targetAiObj->GetEntity())
			skipList.push_back(targetEntity->GetPhysics());
	}


	//
	// Cylinder test
	//

// 	// TODO: offset start/end
// 
// 	// UNDONE: Start -> Apex
// 	primitives::cylinder cylinderPrim;
// 	cylinderPrim.center = 0.5f * (start + end);
// 	cylinderPrim.axis = startToEnd; // Normalize? (Not normalized in AICollision for the cylinder test)
// 	cylinderPrim.hh = 0.5f * cylinderPrim.axis.NormalizeSafe(Vec3Constants<float>::fVec3_OneZ);
// 	cylinderPrim.r = 0.5f; // radius
// 
// 
// 	IntersectionTestRequest request(
// 		primitives::cylinder::type, cylinderPrim,
// 		startToEnd,
// 		ent_terrain|ent_static|ent_rigid|ent_sleeping_rigid,
// 		0,
// 		((geom_colltype_ray << rwi_colltype_bit) | rwi_colltype_any | (10 & rwi_pierceability_mask)),
// 		skipList.empty() ? (void**)0 : (void**)&skipList[0],
// 		skipList.size());
// 
// 	m_queuedIntersectionID = g_pGame->GetIntersectionTester().Queue(IntersectionTestRequest::HighestPriority, request, functor(*gGameAIEnv.stalkerJumpModule, &StalkerJumpModule::SweepComplete));

	// TODO: Apex -> End



	//
	// Queue the rays
	//

	m_queuedRayIDs[0] = g_pGame->GetRayCaster().Queue(
		RayCastRequest::HighPriority,
		RayCastRequest(start, startToApex,
		ent_terrain|ent_static|ent_rigid|ent_sleeping_rigid,
		((geom_colltype_ray << rwi_colltype_bit) | rwi_colltype_any | (10 & rwi_pierceability_mask)),
		skipList.empty() ? 0 : &skipList[0],
		skipList.size()),
		functor(*gGameAIEnv.stalkerJumpModule, &StalkerJumpModule::RayComplete));

	m_queuedRayIDs[1] = g_pGame->GetRayCaster().Queue(
		RayCastRequest::HighPriority,
		RayCastRequest(apex, apexToEnd,
		ent_terrain|ent_static|ent_rigid|ent_sleeping_rigid,
		((geom_colltype_ray << rwi_colltype_bit) | rwi_colltype_any | (10 & rwi_pierceability_mask)),
		skipList.empty() ? 0 : &skipList[0],
		skipList.size()),
		functor(*gGameAIEnv.stalkerJumpModule, &StalkerJumpModule::RayComplete));
}

void StalkerJumpInstance::CancelPendingRays()
{
	for (uint32 i = 0; i < 2; ++i)
	{
		if (m_queuedRayIDs[i])
		{
			g_pGame->GetRayCaster().Cancel(m_queuedRayIDs[i]);
			m_queuedRayIDs[i] = 0;
		}
	}
}

Vec3 StalkerJumpInstance::CalculateTargetPosition(const Vec3& start, IEntity* targetEntity)
{
	Vec3 targetPos(targetEntity->GetWorldPos());

	if (IAIObject* ai = targetEntity->GetAI())
	{
		const Vec3 approxJumpDir = (targetPos - start).GetNormalizedSafe();
		const Vec3 targetVel = ai->GetVelocity();
		const bool targetRunningAwayFromStalker = approxJumpDir.Dot(targetVel) > 0.5f;

		if (targetRunningAwayFromStalker)
		{
			targetPos += targetVel * m_params.predictionTime;
		}
	}

	Vec3 dir = (targetPos - start).GetNormalized();

	return targetPos + dir * m_params.targetOffset;
}

void StalkerJumpModule::RayComplete(const QueuedRayID& rayID, const RayCastResult& result)
{
	// Find the right instance for this ray
	StalkerJumpInstance* pInstance = NULL;

	Instances::iterator it = m_running->begin();
	Instances::iterator end = m_running->end();

	for ( ; it != end; ++it)
	{
		InstanceID instanceID = it->second;
		pInstance = GetInstanceFromID(instanceID);
		if (pInstance)
		{
			if (pInstance->m_queuedRayIDs[0] == rayID)
			{
				pInstance->m_queuedRayIDs[0] = 0;
				break;
			}

			if (pInstance->m_queuedRayIDs[1] == rayID)
			{
				pInstance->m_queuedRayIDs[1] = 0;
				break;
			}
		}
	}

	assert(it != end);

	if (it != end)
	{
		assert(pInstance);

		bool cancelJump = false;

		if (result)
		{
			// Collision
			cancelJump = true;
		}
		else
		{
			// Have we checked both start-apex and apex-end?
			if ((pInstance->m_queuedRayIDs[0] + pInstance->m_queuedRayIDs[1]) == 0)
			{
				Agent stalker(pInstance->GetEntityID());
				if (stalker.IsValid())
				{
					// Is the target within a navigable triangle?
					if (gEnv->pAISystem->GetNavigationSystem()->IsLocationContainedWithinTriangleInNavigationMesh(stalker.GetAIActor()->GetNavigationTypeID(), pInstance->GetTargetPosition(), 5.0f, 0.5f))
					{
						// Yes? Well what are you waiting for? Go ahead and jump then! :)
						pInstance->Anticipate();
					}
					else
					{
						cancelJump = true;
					}
				}
			}
		}

		if (cancelJump)
		{
			pInstance->CancelPendingRays();
			pInstance->SendSignal("OnJumpBlockedByPhysics");
			pInstance->m_state = StalkerJumpInstance::Idle;
		}
	}
}

void StalkerJumpInstance::SetCustomGravityDuringJump()
{
	IEntity* stalkerEnt = gEnv->pEntitySystem->GetEntity(GetEntityID());
	assert(stalkerEnt);
	if (stalkerEnt)
	{
		IPhysicalEntity* stalkerPhysEnt = stalkerEnt->GetPhysics();
		pe_player_dynamics pd;
		if (stalkerPhysEnt->GetParams(&pd) != 0)
		{
			pd.gravity = Vec3(0, 0, m_params.gravity);
			stalkerPhysEnt->SetParams(&pd);
		}
	}
}

void StalkerJumpInstance::SetPlayerStateToStalkerAttack()
{
	CActor* stalkerActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(GetEntityID()));

	CRY_ASSERT(stalkerActor);
	CRY_ASSERT(stalkerActor->GetActorClass() == CPlayer::GetActorClassType());

	CPlayer* stalkerPlayer = static_cast<CPlayer*>(stalkerActor);

	stalkerPlayer->StateMachineHandleEventMovement( PLAYER_EVENT_STALKERATTACK );
}

void StalkerJumpInstance::PrepareActorStateForJump(Agent& stalker)
{
	Vec3 moveDir = m_jumpVel;
	moveDir.y = 0.0f;
	moveDir.NormalizeSafe();

	SOBJECTSTATE& state = stalker.GetAIActor()->GetState();
	state.fDesiredSpeed = moveDir.GetLength();
	state.vMoveTarget.zero();
	state.vMoveDir.zero();
}

void StalkerJumpInstance::ForceDisableGroundAlign(bool disable)
{
	CActor* stalkerActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(GetEntityID()));

	CRY_ASSERT(stalkerActor);
	CRY_ASSERT(stalkerActor->GetActorClass() == CPlayer::GetActorClassType());

	CPlayer* stalkerPlayer = static_cast<CPlayer*>(stalkerActor);

	if(IAnimatedCharacter* animChar = stalkerPlayer->GetAnimatedCharacter())
	{
		animChar->GetGroundAlignmentParams().SetFlag(eGA_Enable, !disable);
	}
}

#ifndef _RELEASE
void StalkerJumpInstance::DebugDraw() const
{
	const char* StateNames[] = {
		"Idle",
		"WaitForSweepTest",
		"Anticipation",
		"AirborneWaitForPreLand",
		"AirborneWaitForHit",
		"AirborneWaitForLand",
		"Tail",
		"Finished"
	};

	IPersistantDebug* debug = g_pGame->GetIGameFramework()->GetIPersistantDebug();

	debug->Begin("StalkerJumpDebugDraw", true);

	stack_string text;
	text.Format("Stalker Jump State = %s", StateNames[m_state]);
	debug->Add2DText(text.c_str(), 1.0f, Col_CadetBlue, 5.0f);
}

#endif
