#ifndef __VEHICLEVIEWPINGER_H__
#define __VEHICLEVIEWPINGER_H__

#include "VehicleViewGameBase.h"

class CVehicleViewPinger : public CVehicleViewGameBase
{
	IMPLEMENT_VEHICLEOBJECT;

private:

	struct SBlender
	{
		SBlender ( float initial ) : actual(initial), action(initial), target(initial), reset(initial) {}

		ILINE void Update( float speed, float frametime ) { UpdateTarget(speed,frametime); UpdateActual(speed,frametime); ResetAction(); }

		ILINE void UpdateTarget( float speed, float frametime ) { Interpolate(target,action,speed,frametime); }
		ILINE void UpdateActual( float speed, float frametime ) { Interpolate(actual,target,speed,frametime); }
		ILINE void ResetAction ( ) { action=reset; }

		float actual;
		float target;
		float action;
		float reset;
	};

public:
	CVehicleViewPinger();
	~CVehicleViewPinger();

	// IVehicleView
	virtual bool Init(IVehicleSeat* pSeat, const CVehicleParams& table);

	virtual const char* GetName() { return m_name; }
	virtual bool IsThirdPerson() { return true; }
	virtual bool IsPassengerHidden() { return false; }

	virtual void OnAction(const TVehicleActionId actionId, int activationMode, float value);
	virtual void UpdateView(SViewParams &viewParams, EntityId playerId);

	virtual void OnStartUsing(EntityId passengerId);
	virtual void OnStopUsing();

	virtual void Update(const float frameTime);

	virtual bool ShootToCrosshair() { return true; }
	// ~IVehicleView

	virtual void OnVehicleEvent(EVehicleEvent event, const SVehicleEventParams& params);


	void GetMemoryUsage(ICrySizer * s) const { s->Add(*this); }

	virtual void OffsetPosition(const Vec3 &delta);

private:

	float PhysicsTestWorld( const Vec3& start, const Vec3& offset, IVehicle& pinger ) const;
	float PhysicsTestPinger( const Vec3& start, const Vec3& offset, IVehicle& pinger ) const;
	void UpdatePulseCamActive( const bool active );

protected:
	static const char* m_name;

	IAttachment* m_pSafePos;
	int m_directionBoneId;

	QuatT m_initialCamTransform;
	float m_blendInTime;
	float m_invTotalBlendInTime;

	Ang3 m_headLocalAng;
	Ang3 m_headLocalAngTarget;
	Ang3 m_headLocalAngRate;
	float m_headLocalAngSmoothTime;

	Vec3 m_offset;

	Vec3 m_pitchingOffset;
	float m_pitchingAngleStart;
	float m_invPitchingAngleRange;

	QuatT m_pulseOffsetRot;
	Vec3 m_pulseOffset;
	float m_pulseSpeed;
	float m_pulseTime;
	float m_pulseDuration;
	float m_pulsePitchLock;

	Vec3 m_position;
	Quat m_rotation;
	Quat m_additionalRotation;
	Quat m_currentMovementRotation;

	SBlender m_pulse;
	SBlender m_strafe;

	float m_tiltAngle;
	float m_tiltSpeed;

	float m_collRad;
	float m_collMoveDist;
	float m_collHit;
	float m_collHitRate;
	float m_collSmoothTime;

	uint8 m_updatePulseRot:1;
	uint8 m_pulseCamActive:1;
	uint8 m_prevPulseCamActive:1;
};

#endif // __VEHICLEVIEWPINGER_H__
