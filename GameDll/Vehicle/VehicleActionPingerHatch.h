/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2011.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: A physical hatch for the pinger

*************************************************************************/
#ifndef __VEHICLEACTIONPINGERHATCH_H__
#define __VEHICLEACTIONPINGERHATCH_H__

#include "IVehicleSystem.h"
#include "HUD/HUDTypes.h"
#include "ActionMultiCoopAnim.h"

class CPingerRipOutAction : public CActionMultiCoopAnimation
{
public:
	CPingerRipOutAction( const QuatT& animSceneRoot, FragmentID fragId, TagState tagState, CPlayer& player, const ParamFlags masterParams,
		const EntityId killerId, const EntityId victimId )
		: CActionMultiCoopAnimation(animSceneRoot, fragId, tagState, player, masterParams)
		, m_killerId(killerId)
		, m_victimId(victimId)
	{}
	virtual ~CPingerRipOutAction(){}
	virtual void OnActionEvent(const uint32 eventCRC);

private:
	const EntityId m_killerId;
	const EntityId m_victimId;
};

//////////////////////////////////////////////////////////////////////////

class CVehicleActionPingerHatch
	: public IVehicleAction
{
	IMPLEMENT_VEHICLEOBJECT;

private:
	enum EHatchState
	{
		eHS_None = -1,
		eHS_Closed = 0,
		eHS_RipOpen,
	};

public:
	CVehicleActionPingerHatch();
	virtual ~CVehicleActionPingerHatch();

	virtual bool Init(IVehicle* pVehicle, const CVehicleParams& table);
	virtual void Reset();
	virtual void Release();

	virtual int OnEvent(int eventType, SVehicleEventParams& eventParams);
	virtual void OnVehicleEvent(EVehicleEvent event, const SVehicleEventParams& params);

	// IVehicleObject
	virtual void Serialize(TSerialize ser, EEntityAspects aspects){}
	virtual void Update(const float deltaTime);
	// ~IVehicleObject

	EInteractionType GetInteractionType(EntityId interactorId);
	void SvVehicleHijack(CPlayer& player);
	void ClStartRipOut(CPlayer& attacker, EntityId victimId);

private:
	void StartRipOut(CPlayer& attacker, CPlayer& victim);
	void FinishRipout();
	void UpdateHatchQuat();

	static void SetEntityId(EntityId& currentId, EntityId newId);
	void SetHatchStateAndIDs ( const EHatchState newState, EntityId attackerId, EntityId victimId );

private:
	IVehicle* m_pVehicle;
	IAnimatedCharacter* m_pAnimatedCharacter;
	IAttachment* m_pHatchAttachment;
	ICharacterInstance* m_pHatchCharacterInstance;
	const IAnimationDatabase* m_pHumanAnimDb;
	const IAnimationDatabase* m_pPingerAnimDb;
	CPingerRipOutAction* m_pCoopAnimAction;

	QuatT m_hatchWorldTransform;

	EHatchState m_hatchState;
	EntityId m_victimId;
	EntityId m_attackerId;

	float	m_minHijackDistSqr;
	float	m_hatchRadius;
};

#endif // __VEHICLEACTIONPINGERHATCH_H__
