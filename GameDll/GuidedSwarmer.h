#pragma once

#ifndef _GUIDED_SWARMER_H_
#define _GUIDED_SWARMER_H_

#include "HeavyWeapon.h"
#include "Laser.h"



class CGuidedSwarmer : public CHeavyWeapon
{
public:
	CGuidedSwarmer();
	virtual ~CGuidedSwarmer();

	virtual bool Init(IGameObject * pGameObject);
	virtual void Update(SEntityUpdateContext& ctx, int slot);
	virtual void OnReset();
	virtual void StartUse(EntityId userId);
	virtual void StopUse(EntityId  userId);
	virtual void OnEnterFirstPerson();
	virtual void OnEnterThirdPerson();
	virtual void OnShoot(EntityId shooterId, EntityId ammoId, IEntityClass* pAmmoType, const Vec3 &pos, const Vec3 &dir, const Vec3 &vel);
	virtual void Select(bool select);
	virtual void FadeCrosshair(float to, float time, float delay = 0.0f) {};

private:
	typedef CHeavyWeapon Parent;
	CLaserBeam m_laserGuider;
};



#endif
