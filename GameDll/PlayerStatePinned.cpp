#include "StdAfx.h"
#include "PlayerStatePinned.h"
#include "Player.h"
#include "BowArrow.h"
#include "BodyDestruction.h"
#include "WeaponSystem.h"

#include "PersistantStats.h"

namespace
{


	int GetStickyPartId(EntityId entity, int partId)
	{
		int currentPartId = partId;

		if (currentPartId <= CBodyDestructibilityProfile::PHYSICS_ATTACHMENT_BASE_ID)
			return currentPartId;

		IEntity* pEntity = gEnv->pEntitySystem->GetEntity(entity);
		ICharacterInstance* pCharacterInstance = pEntity->GetCharacter(0);
		if (!pCharacterInstance)
			return currentPartId;

		IAttachmentManager* pAttachmentManager = pCharacterInstance->GetIAttachmentManager();
		IAttachment* pAttachment = pAttachmentManager->GetInterfaceByIndex(
			currentPartId - CBodyDestructibilityProfile::PHYSICS_ATTACHMENT_BASE_ID);
		if (!pAttachment)
			return currentPartId;

		currentPartId = pAttachment->GetJointID();

		return currentPartId;
	}



}



CPlayerStatePinned::SDeferredStickDeadBody::SDeferredStickDeadBody()
	:	rayId(0)
	,	entity(0)
	,	hitPosition(ZERO)
	,	hitDirection(ZERO)
	,	stickyPartId(0)
{
}



CPlayerStatePinned::SDeferredStickDeadBody::SDeferredStickDeadBody(EntityId playerEntity, Vec3 hitPosition, Vec3 hitDirection, int partId)
	:	rayId(0)
	,	entity(playerEntity)
	,	hitPosition(hitPosition)
	,	hitDirection(hitDirection)
	,	stickyPartId(GetStickyPartId(playerEntity, partId))
{
}



CPlayerStatePinned::CPlayerStatePinned()
	:	m_applyforceTimer(0.0f)
	,	m_contraintId(0)
	,	m_stickingActor(false)
	,	m_stickTarget(ZERO)
{
}



CPlayerStatePinned::~CPlayerStatePinned()
{
	if (m_deferedStickDeadBody.rayId != 0)
		g_pGame->GetRayCaster().Cancel(m_deferedStickDeadBody.rayId);
}



void CPlayerStatePinned::SetParams(CPlayer& player, const SPlayerStatePinParams& params)
{
	m_params = params;

	player.RagDollize(false);
	m_applyforceTimer = m_params.m_pStickableEntity->m_impulseTime;

	const float maxDistance = m_params.m_pStickableEntity->m_stickDistance;

	const int rayFlags = geom_colltype_player<<rwi_colltype_bit | rwi_stop_at_pierceable;
	const int geomFlags = ent_terrain|ent_static;

	m_deferedStickDeadBody = SDeferredStickDeadBody(
		player.GetEntity()->GetId(), m_params.m_hitPosition,
		m_params.m_hitDirection, m_params.m_partId);
	m_deferedStickDeadBody.rayId = g_pGame->GetRayCaster().Queue(
		RayCastRequest::LowPriority,
		RayCastRequest(m_params.m_hitPosition, m_params.m_hitDirection*maxDistance, geomFlags, rayFlags),
		functor(*this, &CPlayerStatePinned::DeferedStickDeadBody));
}



void CPlayerStatePinned::OnPrePhysicsUpdate(CPlayer& player, float frameTime)
{
	IPhysicalEntity* pPhysics = player.GetEntity()->GetPhysics();
	if (!pPhysics)
		return;

	if (m_stickingActor)
	{
		UpdateStickingActor(player);
	}
	if (m_applyforceTimer > 0.0f)
	{
		m_applyforceTimer -= frameTime;
		ApplyRagdollImpulse(player, m_params.m_pStickableEntity->m_impulseForce*frameTime);
	}
}



void CPlayerStatePinned::DeferedStickDeadBody(const QueuedRayID& rayID, const RayCastResult& result)
{
	m_deferedStickDeadBody.rayId = 0;

	IEntity* pTarget = gEnv->pEntitySystem->GetEntity(m_deferedStickDeadBody.entity);
	IPhysicalEntity* pPhysics = pTarget ? pTarget->GetPhysics() : 0;
	if (!pPhysics)
		return;

	if (result.hitCount)
	{
		m_stickTarget = result.hits[0].pt;

		pe_action_add_constraint constraint;
		constraint.pBuddy = WORLD_ENTITY;
		constraint.pt[0] = m_deferedStickDeadBody.hitPosition;
		constraint.pt[1] = m_stickTarget;
		constraint.partid[0] = m_deferedStickDeadBody.stickyPartId;
		constraint.maxPullForce = m_params.m_pStickableEntity->m_impulseForce * 2.0f;
		constraint.flags = world_frames | constraint_no_tears;
		pPhysics->Action(&constraint);
		m_contraintId = constraint.id;
		m_stickingActor = true;

		const float maxtimeStep = 1.0f / 30.0f;
		static volatile float damping = 0.9f;
		pe_simulation_params stabilize;
		stabilize.maxTimeStep = maxtimeStep;
		stabilize.damping = damping;
		pPhysics->SetParams(&stabilize);

		m_applyforceTimer = 0.0f;

		g_pGame->GetPersistantStats()->IncrementClientStats( eIPS_AIsPinnedByArrow );

		CProjectile* pProjectile = g_pGame->GetWeaponSystem()->GetProjectile(m_params.m_projectile);
		CBowArrow* pArrow = crygti_cast<CBowArrow*>(pProjectile);
		if (pArrow)
		{
			pArrow->NotAutoPickable();
		}
	}
}



void CPlayerStatePinned::RagDollPhysicalized(CPlayer& player)
{
	if (m_params.m_pStickableEntity)
		ApplyRagdollImpulse(player, m_params.m_pStickableEntity->m_impactImpulse);
}



void CPlayerStatePinned::UnPinActor(CPlayer& player)
{
	if (!m_contraintId)
		return;

	IPhysicalEntity* pPhysics = player.GetEntity()->GetPhysics();

	if (!pPhysics)
		return;

	pe_action_update_constraint breakConstraint;
	breakConstraint.idConstraint = m_contraintId;
	breakConstraint.bRemove = true;
	pPhysics->Action(&breakConstraint);

	m_contraintId = 0;

	pe_action_awake awake;
	awake.bAwake = true;
	pPhysics->Action(&awake);
}



void CPlayerStatePinned::Serialize(CPlayer& player, TSerialize& serializer)
{
	serializer.Value("PinHitPosition", m_params.m_hitPosition);
	serializer.Value("PinHitDirection", m_params.m_hitDirection);
	serializer.Value("PinHitProjectileId", m_params.m_projectile);
	serializer.Value("PinHitPartId", m_params.m_partId);
	serializer.Value("PinTarget", m_stickTarget);
	bool stuck = (m_contraintId != 0);
	serializer.Value("PinStuck", stuck);
	if (serializer.IsReading())
	{
		m_params.m_pStickableEntity = 0;
		m_applyforceTimer = 0.0f;
		if (stuck)
			PermanentStick(player);
	}
}



void CPlayerStatePinned::ApplyRagdollImpulse(CPlayer& player, float impulse)
{
	IPhysicalEntity* pPhysics = player.GetEntity()->GetPhysics();
	IEntity* pProjectile = gEnv->pEntitySystem->GetEntity(m_params.m_projectile);
	if (!pPhysics || !pProjectile)
		return;

	pe_action_impulse globalImpulse;
	globalImpulse.impulse = m_params.m_hitDirection * impulse * 0.5f;
	globalImpulse.point = pProjectile->GetWorldPos();
	globalImpulse.iApplyTime = 2;
	pPhysics->Action(&globalImpulse);

	pe_action_impulse localImpulse;
	localImpulse.impulse = m_params.m_hitDirection * impulse;
	localImpulse.partid = m_params.m_partId;
	pPhysics->Action(&localImpulse);
}



void CPlayerStatePinned::UpdateStickingActor(CPlayer& player)
{
	CProjectile* pArrow = g_pGame->GetWeaponSystem()->GetProjectile(m_params.m_projectile);
	if (!pArrow)
		return;

	const float distanceThreshold = 0.4f;
	const Vec3 currentPosition = pArrow->GetEntity()->GetWorldPos();
	const float currentDistance = currentPosition.GetDistance(m_stickTarget);

	if (currentDistance > distanceThreshold)
		return;

	PermanentStick(player);
}



void CPlayerStatePinned::PermanentStick(CPlayer& player)
{
	CProjectile* pProjectile = g_pGame->GetWeaponSystem()->GetProjectile(m_params.m_projectile);
	CBowArrow* pArrow = crygti_cast<CBowArrow*>(pProjectile);
	if (!pArrow)
		return;

	const Vec3 currentPosition = pArrow->GetEntity()->GetWorldPos();
	m_stickingActor = false;

	IPhysicalEntity* pPhysics = player.GetEntity()->GetPhysics();

	if (!pPhysics)
		return;

	pe_action_update_constraint breakConstraint;
	breakConstraint.idConstraint = m_contraintId;
	breakConstraint.bRemove = true;
	pPhysics->Action(&breakConstraint);

	pe_action_add_constraint constraint;
	constraint.pBuddy = WORLD_ENTITY;
	constraint.pt[0] = currentPosition;
	constraint.pt[1] = currentPosition;
	constraint.partid[0] = m_deferedStickDeadBody.stickyPartId;
	constraint.flags = world_frames | constraint_no_tears;
	pPhysics->Action(&constraint);

	pArrow->Unstick();
	const Vec3 frontVec = Vec3(0.0f, 1.0f, 0.0f);
	Matrix34 arrowTM = Matrix34::CreateRotationAA(
		acos_tpl(frontVec.Dot(m_deferedStickDeadBody.hitDirection)),
		frontVec.Cross(m_deferedStickDeadBody.hitDirection).GetNormalized(),
		currentPosition);
	pArrow->GetEntity()->SetWorldTM(arrowTM);
}
