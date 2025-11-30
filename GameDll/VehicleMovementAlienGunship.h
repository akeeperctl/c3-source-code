#if !defined(__VEHICLEMOVEMENTALIENGUNSHIP_H__)
#define __VEHICLEMOVEMENTALIENGUNSHIP_H__

#include "VehicleMovementHelicopterCrysis2.h"

class CVehicleMovementAlienGunship : public CVehicleMovementHelicopterCrysis2
{
	typedef CVehicleMovementHelicopterCrysis2 Base;

	IVehicleAnimation	*m_LeftEngineThrottle;
	IVehicleAnimation	*m_RightEngineThrottle;
	IVehicleAnimation	*m_LeftEngineRotation;
	IVehicleAnimation	*m_RightEngineRotation;
	IVehicleAnimation	*m_HoverAnim;

	IVehicleAnimation	*m_Rockets;

	IVehicleAnimation*	m_LeftWingAnim;
	IVehicleAnimation*	m_RightWingAnim;

	float				m_lastSoundParamRollUpdate;

	int					m_ExplosionSlot;
	int         m_LEngineSlot;
	int         m_REngineSlot;

	float m_actionRollSmooth;
	float m_actionRollSmoothRate;

	float m_engineBaseSmooth;
	float m_engineBaseSmoothRate;

	TVehicleAnimStateId		m_intoRocketStateId;

	void        DisableAI   ();

public:

	CVehicleMovementAlienGunship();
	virtual ~CVehicleMovementAlienGunship();

	virtual bool Init			(IVehicle* pVehicle, const CVehicleParams& table);
	virtual void PostInit		();
	virtual void Reset			();

	virtual float GetAdditionalSlopePitch(const Vec3 &desiredMoveDir) const;

	virtual void Update			(const float deltaTime);
	virtual void UpdateEngine	(float deltaTime);

	virtual void Boost			(bool enable);

	virtual void OnEvent		(EVehicleMovementEvent event, const SVehicleMovementEventParams& params);
	virtual void OnVehicleEvent(EVehicleEvent event, const SVehicleEventParams& params);

protected:

	void		SetAnimTime		(IVehicleAnimation *animation, float time);
	void		CalcTM			(IVehicleHelper *helper, Matrix34 &vehicleTM);
};

class CVehicleMovementTeamPerkGunship
	: public CVehicleMovementAlienGunship
{
private:
	typedef CVehicleMovementAlienGunship BaseClass;

public:

	CVehicleMovementTeamPerkGunship() {}
	virtual ~CVehicleMovementTeamPerkGunship() {}

	virtual pe_type GetPhysicalizationType() const { return PE_NONE; };
};

#endif // #if !defined(__VEHICLEMOVEMENTALIENGUNSHIP_H__)
