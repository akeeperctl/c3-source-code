/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2011.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Implements a pulse attack for the C3MP Pinger vehicle

*************************************************************************/

#ifndef __VEHICLEPINGERPULSE_H__
#define __VEHICLEPINGERPULSE_H__

#include "IVehicleSystem.h"

class CVehiclePingerPulse
	: public IVehicleSeatAction
{
	IMPLEMENT_VEHICLEOBJECT;

public:
	CVehiclePingerPulse();
	virtual ~CVehiclePingerPulse();

	virtual bool Init(IVehicle* pVehicle, IVehicleSeat* pSeat, const CVehicleParams& table);
	virtual void Reset();
	virtual void Release();

	virtual void StartUsing(EntityId passengerId) {};
	virtual void ForceUsage() {};
	virtual void StopUsing() {};

	virtual void OnAction(const TVehicleActionId actionId, int activationMode, float value);
	virtual void OnVehicleEvent(EVehicleEvent event, const SVehicleEventParams& params) {};

	// IVehicleObject
	virtual void Serialize(TSerialize ser, EEntityAspects aspects);
	virtual void PostSerialize() {};
	virtual void Update(const float deltaTime);
	virtual void GetMemoryUsage(ICrySizer * s) const;
	// ~IVehicleObject

	ILINE float GetRecharge ( ) const { return min(m_cooldownTime,m_currentCooldownTime)*m_invCooldownTime; }

protected:
	void PreparePing();
	void ActivatePing();

	IVehicle* m_pVehicle;
	IVehicleSeat* m_pSeat;
	IEntityAudioProxy* m_pIEntityAudioProxy;
	IAttachment* m_pPulseAttachment;

	float m_cooldownTime;
	float m_invCooldownTime;
	float m_currentCooldownTime;

	float m_blastRadius;
	float m_killRadiusSquared;
	float m_blastHeight;

	float m_tagTime;
	int m_drainBar;
	float m_Damage;

	float m_blastDelay;
	float m_timeUntilBlast;

	int m_pulseHitType;

	uint8 m_pingCount;

	IActionController* m_pActionController;
	TagID m_pingFragTagID;

	IParticleEffect* m_pBlastEffect;

	string m_blastSound;

private:
	static const char * m_name;
};

#endif //__VEHICLEPINGERPULSE_H__
