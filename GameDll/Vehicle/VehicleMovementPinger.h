////////////////////////////////////////////////////////////////////////////
//
//  Crytek Engine Source File.
//  Copyright (C), Crytek Studios, 2002.
// -------------------------------------------------------------------------
//  File name:   VTOLVehicleManager.h
//  Version:     v1.00
//  Created:     02/09/2011
//  Compilers:   Visual Studio.NET
//  Description: Handles details of the Pinger vehicle
// -------------------------------------------------------------------------
//  History:
//
////////////////////////////////////////////////////////////////////////////
#ifndef __VEHICLEMOVEMENTPINGER_H__
#define __VEHICLEMOVEMENTPINGER_H__

#include "VehicleMovementWalker.h"
#include "ICryAnimation.h"


class CVehicleActionPingerHatch;

class CVehicleMovementPinger : public CVehicleMovementWalker
{
	IMPLEMENT_VEHICLEOBJECT

public:
	CVehicleMovementPinger();
	virtual ~CVehicleMovementPinger();

	virtual bool Init(IVehicle* pVehicle, const CVehicleParams& table);
	virtual void PostInit();
	virtual void Serialize(TSerialize ser, EEntityAspects aspects);

	//Players outside the vehicle interacting with it
	virtual EInteractionType GetInteractionType(EntityId interactorId);
	virtual void SvVehicleHijack(CPlayer& player);
	virtual void ClStartHijack(CPlayer& player, EntityId victimId);

	virtual bool StartDriving(EntityId driverId);
	virtual void ProcessEvent(SEntityEvent& event);

	virtual void OnVehicleEvent(EVehicleEvent event, const SVehicleEventParams& params);
	virtual void OnEvent( EVehicleMovementEvent event, const SVehicleMovementEventParams& params );

	virtual Vec3 GetLookDirection() const;
	virtual void PrePhysicsUpdate();
	
private:
	void UpdateWeaponOrientation();
	void AttachLedgesToHead();

	CVehicleActionPingerHatch* m_pHatch;
	IAnimationOperatorQueuePtr m_poseModifier;

	IAttachment* m_pLedgeAttachment;
	EntityId m_ledgeEntityId;

	Vec3 m_lastReplayAimAng;
	Vec3 m_weaponAng;

	int m_weaponJointId;
	int m_headJointId;
	
	float m_invTanWeaponBoneAngleLimit;

	float m_pingAttackDisableRipTime;
};

#endif //#ifndef __VEHICLEMOVEMENTPINGER_H__