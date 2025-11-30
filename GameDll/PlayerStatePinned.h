#ifndef __PlayerStatePinned_h__
#define __PlayerStatePinned_h__

#pragma once

#include "AmmoParams.h"


class CPlayer;


struct SPlayerStatePinParams
{
	SPlayerStatePinParams()
		: m_projectile(0)
	{

	}

	Vec3 m_hitPosition;
	Vec3 m_hitDirection;
	const SStickyArrowParams::SStickableEntity* m_pStickableEntity;
	EntityId m_projectile;
	int m_partId;
};



class CPlayerStatePinned
{
private:
	struct SDeferredStickDeadBody
	{
		SDeferredStickDeadBody();
		SDeferredStickDeadBody(EntityId playerEntity, Vec3 hitPosition, Vec3 hitDirection, int partId);

		QueuedRayID rayId;
		EntityId entity;
		Vec3 hitPosition;
		Vec3 hitDirection;
		int stickyPartId;
	};

public:
	CPlayerStatePinned();
	~CPlayerStatePinned();

	void SetParams(CPlayer& player, const SPlayerStatePinParams& params);
	void OnPrePhysicsUpdate(CPlayer& player, float frameTime);
	void RagDollPhysicalized(CPlayer& player);
	void UnPinActor(CPlayer& player);
	void Serialize(CPlayer& player, TSerialize& serializer);

	const int GetPinnedConstraintId() const { return m_contraintId; }
	const EntityId GetPinnedByArrowId() const { return m_params.m_projectile; }

private:
	void DeferedStickDeadBody(const QueuedRayID& rayID, const RayCastResult& result);
	void ApplyRagdollImpulse(CPlayer& player, float impulse);
	void UpdateStickingActor(CPlayer& player);
	void PermanentStick(CPlayer& player);

	SDeferredStickDeadBody m_deferedStickDeadBody;
	SPlayerStatePinParams m_params;
	Vec3	m_stickTarget;
	float m_applyforceTimer;
	int		m_contraintId;
	bool	m_stickingActor;
};


#endif
