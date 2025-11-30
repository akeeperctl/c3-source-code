#ifndef __HUD_ONSCREENRADAR_H__
#define __HUD_ONSCREENRADAR_H__

#include "HUD/Objects/HUDObject.h"
#include "HUD/Objects/HUD_Style.h"

#define MAX_ONSCREENRADAR_ICONS 14

//-----------------------------------------------------------------------------------------------------

class CHUD_OnScreenRadar : public CHUDObject
{
	DECLARE_TYPE(CHUD_OnScreenRadar, CHUDObject);
public:

private:

	typedef std::vector<Vec2>	TVisorConstraints;

public:

	enum DirtyFlags
	{
		eDF_None							= 0,
		eDF_Rotation					= BIT(0),
		eDF_ResetAnimation		= BIT(1),
		eDF_TargetAcquisition	= BIT(2),
		eDF_StateChange				= BIT(3),
		eDF_All								= 0xFFFF
	};

	enum ELockEvent
	{
		eLockEvent_Aborted,
		eLockEvent_Started,
		eLockEvent_Succeeded
	};

	enum ESatelliteState
	{
		eSS_MovingToTarget = 1,
		eSS_ManualControl = 2,
		eSS_Locking = 3,
		eSS_ReadyToFire = 4,
		eSS_Charging = 5,
		eSS_Firing = 6,
		eSS_Cooldown = 7
	};

	struct SLockTracker
	{
		EntityId m_entityId;
		IFlashVariableObject* m_icon;
	};

	CHUD_OnScreenRadar();
	virtual ~CHUD_OnScreenRadar();

	virtual void Init();
	virtual void PreDelete();

	virtual void OnHUDEvent(const SHUDEvent& event);
	virtual void Update(float frameTime);
	virtual void Draw();
	virtual void StateActivated(const bool active);

private:

	void UpdateResolutionData();
	void UpdateTurretInformation(const int turretMode);
	bool ClampToVisor(Vec2& pos, const bool isInFront);

	void OnLockEvent(const ELockEvent state, const EntityId entityId);

	void AddIcon(IEntity* pEntity, int& inOutRunIcon, const bool addLockable, const int iconFrame, const int borderFrame, const bool ignoreNotActiveFlag);

	IFlashVariableObject* m_icons[MAX_ONSCREENRADAR_ICONS];
	SOFT_ARRAY(m_icons);

	SLockTracker m_trackers[MAX_ONSCREENRADAR_ICONS];

	TVisorConstraints	m_visorData;

	IFlashVariableObject* SOFT(m_compass);
	IFlashVariableObject* SOFT(m_lock);
	IFlashVariableObject* SOFT(m_crosshair);
	IFlashVariableObject* SOFT(m_ammo);
	IFlashVariableObject* SOFT(m_type);
	IFlashVariableObject* SOFT(m_mode);

	IFlashVariableObject* SOFT(m_new);

	IFlashVariableObject* m_root;

	IFlashVariableObject* m_lockingObject;
	IFlashVariableObject* m_chargingObject;
	IFlashVariableObject* m_firingObject;
	IFlashVariableObject* m_cooldownObject;

	IHUDAsset*						SOFT(m_flashAsset);

	Vec3	SOFT(m_currentPos);
	Vec2	SOFT(m_assetSize);
	Vec2	SOFT(m_renderSize);
	float SOFT(m_xOffset);
	float SOFT(m_levelSpecificCompassRotation);
	float SOFT(m_clientRotation);

	int m_state;
	float m_lockingTime;
	float m_chargingTime;
	float m_firingTime;
	float m_cooldownTime;
	float m_timer;

	float SOFT(m_lockTimer);
	EntityId SOFT(m_lockEntity);

	int		SOFT(m_turretMode);

	IFlashVariableObject* SOFT(m_lockIcon);

	EHUDStyle SOFT(m_hudStyle);

	bool	SOFT(m_visible);
	bool	SOFT(m_centerAnimationRunning);
	bool	SOFT(m_bTurretHudAssetLoaded);
	uint8 SOFT(m_dirty);


};

#endif

