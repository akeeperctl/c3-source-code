#pragma once

#ifndef _ALIEN_HEAVY_WEAPON_H_
#define _ALIEN_HEAVY_WEAPON_H_

#include "HeavyWeapon.h"


class CAlienHeavyWeapon : public CHeavyWeapon
{
private:
	typedef CHeavyWeapon BaseClass;

public:
	CAlienHeavyWeapon();

	virtual void Update(SEntityUpdateContext& ctx, int slot);
	virtual void Drop(float impulseScale=1.0f, bool selectNext=true, bool byDeath=false);
	virtual void Use(EntityId userId);
	virtual void Select(bool select);
	virtual bool CanPickUp(EntityId playerId) const;
	virtual bool CheckAmmoRestrictions(IInventory * pInventory);
	virtual void PickUpAmmo(EntityId pickerId);
	virtual void Reset();

	virtual void OnFireModeChanged(int currentFireMode);

protected:
	virtual void OnDropped(EntityId actorId, bool ownerWasAI);

private:
	void ReAttachToHand(CActor* pDeadActor);
	void DetatchFromDeadHand();
	bool ShouldDetatchFromHand(CActor* pCurrentActor, bool byDeath) const;
	bool IsOwnerAlien(CActor* pCurrentActor) const;
	bool IsOwnerPlayer(CActor* pCurrentActor) const;
	bool IsOwnerDeadBody() const;
	
	bool m_ownerWasDead;
};


#endif
