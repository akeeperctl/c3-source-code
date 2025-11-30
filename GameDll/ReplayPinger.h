/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2011.
-------------------------------------------------------------------------
$Id: ReplayPinger.h$
$DateTime$
Description: A replay pinger spawned during KillCam replay

-------------------------------------------------------------------------
History:
- 09/08/2011 : Created by Colin Gulliver

*************************************************************************/

#ifndef __REPLAYPINGER_H__
#define __REPLAYPINGER_H__

#include "ReplayObject.h"
#include "GameObjects/GameObject.h"
#include "DualCharacterProxy.h"
#include "ICryAnimation.h"
#include "IWeapon.h"
#include "VehicleMovementWalker.h"

class CReplayPinger : public CReplayObject, public IWeaponFiringLocator
{
public:

	CReplayPinger();
	virtual ~CReplayPinger();

	virtual bool Init(IGameObject *pGameObject);
	virtual void PostInit(IGameObject *pGameObject);
	virtual void Release();

	virtual void ProcessEvent(SEntityEvent &);
	virtual ComponentEventPriority GetEventPriority(const int eventID) const;

	void UpdateAimTarget(const float dt); //Called every frame to keep push modifier onto skeleton
	void UpdateAimTarget(const Vec3& aimTarget); //Called when aim target packet is received
	void UpdateWeaponDirection(const Vec3& weaponDirection);
	void InitCharacterParams();

	void SetBoneIds(int headBone, int weaponBone);
	void SetWeaponIds(EntityId primaryWeaponId, EntityId secondaryWeaponId);
	bool IsOwnedWeapon(EntityId weaponId) const;

	static CReplayPinger *GetReplayPinger(IEntity* pEntity);

	void SetFiringLocator(EntityId weaponId);

	// IWeaponFiringLocator  
	virtual bool GetProbableHit(EntityId weaponId, const IFireMode* pFireMode, Vec3& hit);
	virtual bool GetFiringPos(EntityId weaponId, const IFireMode* pFireMode, Vec3& pos);  
	virtual bool GetFiringDir(EntityId weaponId, const IFireMode* pFireMode, Vec3& dir, const Vec3& probableHit, const Vec3& firingPos);  
	virtual bool GetActualWeaponDir(EntityId weaponId, const IFireMode* pFireMode, Vec3& dir, const Vec3& probableHit, const Vec3& firingPos);  
	virtual bool GetFiringVelocity(EntityId weaponId, const IFireMode* pFireMode, Vec3& vel, const Vec3& firingDir);  
	virtual void WeaponReleased() {}
	// ~IWeaponFiringLocator

	void SetupActionController(const char *controllerDef, const char *animDB);
	void ApplyMannequinEvent(const struct SMannHistoryItem &mannEvent, float animTime);
	ILINE class IActionController* GetActionController() const { return m_pActionController; }

	void UpdateMovementParams( const SRecording_PingerMovement::Data& movementData );
	void UpdateLocation(IEntity& entity, const QuatT& location);

private:
	void DeleteActionController();

	IAnimationOperatorQueuePtr m_poseModifierHead;
	IAnimationOperatorQueuePtr m_poseModifierWeapon;

	int m_headRotationJointId;
	int m_weaponJointId;
	EntityId m_primaryWeaponId;
	EntityId m_secondaryWeaponId;

	Ang3 m_headRotation;
	Ang3 m_headRotationRate;
	Ang3 m_headRotationTarget;

	Ang3 m_weaponRotation;
	Ang3 m_weaponRotationRate;
	Ang3 m_weaponRotationTarget;

	bool m_headRotationValid;
	bool m_weaponRotationValid;

	EntityId m_ReplayWeaponIds[2];

	SRecording_PingerMovement::Data m_playbackData;

	FragmentID m_fragmentIdMouth;

	ISkeletonPose* m_pSkeletonPose;
	IAnimatedCharacter* m_pAnimatedCharacter;
	struct SAnimationContext* m_pAnimContext;
	class IActionController* m_pActionController;
	IAction* m_pMouthAction;
};

#endif // !__REPLAYPINGER_H__
