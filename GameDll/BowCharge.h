#pragma once

#ifndef _BOWCHARGE_H_
#define _BOWCHARGE_H_

#include "Single.h"
#include "ProjectileAutoAimHelper.h"



class CBowCharge : public CSingle, public IEntityEventListener
{
private:
	typedef CSingle Parent;

public:
	enum State
	{
		EState_Idle,
		EState_Charging,
		EState_MinCharging,
		EState_Uncharging,
	};

	CRY_DECLARE_GTI(CBowCharge);

	CBowCharge();
	virtual ~CBowCharge();

	// IEntityEventListener
	virtual void OnEntityEvent( IEntity *pEntity,SEntityEvent &event );
	// ~IEntityEventListener

	virtual void Update(float frameTime, uint32 frameId);
	virtual bool CanFire(bool considerAmmo /* = true */) const;
	virtual void StartFire();
	virtual void StopFire();
	virtual void Activate(bool activate);
	void CancelCharge();

#ifdef SERVER_CHECKS
	virtual float GetDamageAmountAtXMeters(float x);
#endif

	virtual bool IsFiring() const;
	virtual bool IsCharging() const {return (m_state == EState_Charging||m_state == EState_MinCharging);}
	float GetChargeSequence() const;
	float GetChargeFinal() const {return m_chargeFinal;}

	State NetGetState() const { return m_state; }
	void NetSetState(State inState);

protected:
	virtual void OnShoot(EntityId shooterId, EntityId ammoId, IEntityClass* pAmmoType, const Vec3 &pos, const Vec3 &dir, const Vec3 &vel);
	void PlayShootAction(int ammoCount);

private:
	void ShootArrow();
	virtual int GetDamage() const;

	void SetupBowPrimeAction();

	State m_state;
	float m_charge;
	float m_chargeFinal;

	float m_damageMult;
	float m_projectileSpeedMult;
	float m_chargeCancelHintTimer;

	bool m_holdingFire;
	bool m_chargeCancelHintShowing;
	bool m_canStickActors;
};


#endif
