#include "StdAfx.h"
#include "HUD/Objects/HUD_OnScreenRadar.h"
#include "HUD/HUD.h"
#include "HUD/HUDAsset.h"
#include "HUD/HUDDefines.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDStateManager.h"
#include "Graphics/2DRenderUtils.h"
#include "AutoAimManager.h"
#include "TacticalManager.h"

#include "Player.h"
#include "CellUseableTurret.h"
#include "IVehicleSystem.h"

// Compass texture pixel range
//#define RADAR_COMPASS_LOWPIXELRANGE 17.0f
//#define RADAR_COMPASS_HIGHPIXELRANGE 512.0f
#define INFANTRY_HOSTILE_FRAME 106
#define INFANTRY_FRIENDLY_FRAME 107
#define INFANTRY_HOSTILE_BORDER_FRAME 108
#define INFANTRY_FRIENDLY_BORDER_FRAME 109
#define GUNSHIP_FRAME 1
#define GUNSHIP_BORDER_FRAME 105

IMPLEMENT_TYPE(CHUD_OnScreenRadar);



namespace
{



	CCellUseableTurret* GetCurrentCellUseableTurret()
	{
		CPlayer* pLocalPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
		if (!pLocalPlayer)
			return 0;

		CItem* pItem = static_cast<CItem*>(pLocalPlayer->GetCurrentItem());
		if (!pItem)
			return 0;

		static const IEntityClass* pCellUseableTurretClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass("CellUseableTurret");
		if (pItem->GetEntity()->GetClass() != pCellUseableTurretClass)
			return 0;

		return static_cast<CCellUseableTurret*>(pItem);
	}



}


//////////////////////////////////////////////////////////////////////////


CHUD_OnScreenRadar::CHUD_OnScreenRadar()
: m_flashAsset(NULL)
, m_compass(NULL)
, m_lock(NULL)
, m_crosshair(NULL)
, m_new(NULL)
, m_ammo(NULL)
, m_type(NULL)
, m_mode(NULL)
, m_xOffset(0.0f)
, m_assetSize(0.0f, 0.0f)
, m_renderSize(0.0f, 0.0f)
, m_currentPos(0.0f, 0.0f, 0.0f)
, m_visible(true)
, m_hudStyle(eHUDStyle_Normal)
, m_levelSpecificCompassRotation(0.0f)
, m_clientRotation(0.0f)
, m_dirty(eDF_None)
, m_lockIcon(NULL)
, m_lockTimer(0.0f)
, m_lockEntity(0)
, m_bTurretHudAssetLoaded(false)
, m_turretMode(-1)
, m_state(0)
, m_lockingTime(3.0f)
, m_chargingTime(3.0f)
, m_firingTime(3.0f)
, m_cooldownTime(3.0f)
, m_timer(0.0f)
, m_lockingObject(NULL)
, m_chargingObject(NULL)
, m_firingObject(NULL)
, m_cooldownObject(NULL)
, m_root(NULL)
{
	for(int i=0; i<MAX_ONSCREENRADAR_ICONS; ++i)
	{
		m_icons[i] = NULL;
	}

	m_visorData.reserve(15);
	m_visorData.push_back(Vec2(-282.0f, -236.0f));
	m_visorData.push_back(Vec2(-123.0f, -236.0f));
	m_visorData.push_back(Vec2(-104.0f, -201.0f));
	m_visorData.push_back(Vec2(104.0f, -201.0f));
	m_visorData.push_back(Vec2(123.0f, -236.0f));
	m_visorData.push_back(Vec2(283.0f, -236.0f));
	m_visorData.push_back(Vec2(419.0f, 0.0f));
	m_visorData.push_back(Vec2(283.0f, 235.0f));
	m_visorData.push_back(Vec2(139.0f, 235.0f));
	m_visorData.push_back(Vec2(111.0f, 186.0f));
	m_visorData.push_back(Vec2(-111.0f, 186.0f));
	m_visorData.push_back(Vec2(-139.0f, 235.0f));
	m_visorData.push_back(Vec2(-283.0f, 235.0f ));
	m_visorData.push_back(Vec2(-419.0f, 0.0f));
	m_visorData.push_back(Vec2(-282.0f, -236.0f));
 }



CHUD_OnScreenRadar::~CHUD_OnScreenRadar()
{
	m_flashAsset = NULL;
}



void CHUD_OnScreenRadar::Init()
{
	IHUDAsset* pAsset = GetAsset("turret_hud");

	if(pAsset->IsLoaded())
	{
		m_flashAsset = pAsset;

		IHUDAsset* pRadar = GetAsset("radar2d");

		CryFixedStringT<32> temp;
		for(int i=0; i<MAX_ONSCREENRADAR_ICONS; ++i)
		{
			temp.Format("Enemies.i%d", i);
			IFlashVariableObject* pIcon = NULL;
			HUD_FLASHVAROBJ_REG(pRadar, temp.c_str(), pIcon);
			m_icons[i] = pIcon;
		}

		HUD_FLASHVAROBJ_REG(pRadar, "Enemies.Lock", m_lock);
		m_lock->SetVisible(false);

		HUD_FLASHVAROBJ_REG(pRadar, "Radar", m_crosshair);
		m_crosshair->SetVisible(true);

//		HUD_FLASHVAROBJ_REG(pRadar, "Panels_Turret.WeaponInfo.Ammo", m_ammo);
		HUD_FLASHVAROBJ_REG(pRadar, "Panels_Turret.WeaponInfo.Type", m_type);
		HUD_FLASHVAROBJ_REG(pRadar, "Panels_Turret.WeaponInfo.Mode", m_mode);


		m_bTurretHudAssetLoaded = true;
		//HUD_FLASHVAROBJ_REG(pRadar, "Radar.Compass", m_compass);
		HUD_FLASHVAROBJ_REG(pRadar, "LockingProgressBar", m_lockingObject);
		HUD_FLASHVAROBJ_REG(pRadar, "ChargingProgressBar", m_chargingObject);
		HUD_FLASHVAROBJ_REG(pRadar, "FiringProgressBar", m_firingObject);
		HUD_FLASHVAROBJ_REG(pRadar, "CoolDownProgressBar", m_cooldownObject);

		HUD_FLASHVAROBJ_REG(pRadar, "_root", m_root);
	}

	IEntity* pEntity = gEnv->pEntitySystem->FindEntityByName("ThisIsNorth");
	if(pEntity)
	{
		const Vec3&	dir  = pEntity->GetForwardDir();
		m_levelSpecificCompassRotation = atan2f( -dir.x, dir.y );
	}

	UpdateResolutionData();
}



void CHUD_OnScreenRadar::PreDelete()
{
	for(int i=0; i<MAX_ONSCREENRADAR_ICONS; ++i)
	{
		HUD_FLASHOBJ_SAFERELEASE(m_icons[i]);
	}
	HUD_FLASHOBJ_SAFERELEASE(m_lock);
	HUD_FLASHOBJ_SAFERELEASE(m_crosshair);

//	HUD_FLASHOBJ_SAFERELEASE(m_ammo);
	HUD_FLASHOBJ_SAFERELEASE(m_type);
	HUD_FLASHOBJ_SAFERELEASE(m_mode);

	HUD_FLASHOBJ_SAFERELEASE(m_lockingObject);
	HUD_FLASHOBJ_SAFERELEASE(m_chargingObject);
	HUD_FLASHOBJ_SAFERELEASE(m_firingObject);
	HUD_FLASHOBJ_SAFERELEASE(m_cooldownObject);
	HUD_FLASHOBJ_SAFERELEASE(m_root);

	m_bTurretHudAssetLoaded = false;
	//HUD_FLASHOBJ_SAFERELEASE(m_compass);

	m_flashAsset = NULL;
	m_lockIcon = NULL;
}



void CHUD_OnScreenRadar::OnHUDEvent(const SHUDEvent& event)
{
	switch(event.eventType)
	{
	case eHUDEvent_OnViewUpdate:
		{
			const CCamera *pCamera = static_cast<const CCamera *>(event.GetData(0).GetPtr());
			if(pCamera)
			{
				m_currentPos = pCamera->GetPosition();
				const Vec3&	clientDir = pCamera->GetViewdir();
				const float rotation = atan2f( -clientDir.x, clientDir.y );
				if(fabs(rotation-m_clientRotation)>FLT_EPSILON)
				{
					m_clientRotation = rotation;
					m_dirty |= eDF_Rotation;
				}
			}
		}
		break;
	case eHUDEvent_OnHUDStyleChanged :
		{
			EHUDStyle newStyle = (EHUDStyle)event.GetData(0).GetInt();
			if(newStyle != m_hudStyle)
			{
				m_hudStyle = newStyle;
			}
			//SetVisible(newStyle==eHUDStyle_Alien);
		}
		break;
	case eHUDEvent_OnResolutionChange:
		{
			UpdateResolutionData();
		}
		break;
	case eHUDEvent_OnHUDReload :
		{
			IEntity* pEntity = gEnv->pEntitySystem->FindEntityByName("ThisIsNorth");
			if(pEntity)
			{
				const Vec3&	dir  = pEntity->GetForwardDir();
				m_levelSpecificCompassRotation = atan2f( -dir.x, dir.y );
			}
		}
		break;
	case eHUDEvent_CinematicTurretUpdate:
		{
			m_state = event.GetData(0).GetInt();
			const float lockingTime = event.GetData(1).GetFloat();
			if(lockingTime>0.0f)
			{
				m_lockingTime = lockingTime;
			}
			const float chargingTime = event.GetData(2).GetFloat();
			if(chargingTime>0.0f)
			{
				m_chargingTime = chargingTime;
			}
			const float firingTime = event.GetData(3).GetFloat();
			if(firingTime>0.0f)
			{
				m_firingTime = firingTime;
			}
			const float cooldownTime = event.GetData(4).GetFloat();
			if(cooldownTime>0.0f)
			{
				m_cooldownTime = cooldownTime;
			}
			m_dirty |= eDF_StateChange;
		}
		break;
	}
}
 


void CHUD_OnScreenRadar::Update(float frameTime)
{
	if (!m_bTurretHudAssetLoaded)
		return;

	if(m_dirty & eDF_ResetAnimation)
	{
		for(int i=0; i<MAX_ONSCREENRADAR_ICONS; ++i)
		{
			IFlashVariableObject* pIcon = m_icons[i];
			if(pIcon)
			{
				pIcon->GotoAndStop(1);
			}
		}
		m_lock->SetVisible(false);
	}

	if(m_dirty & eDF_StateChange)
	{
		m_root->Invoke1("setState", SFlashVarValue(m_state));
		switch(m_state)
		{
		case eSS_Locking:
			{
				m_timer = m_lockingTime;
			}
			break;
		case eSS_Charging:
			{
				m_timer = m_chargingTime;
			}
			break;
		case eSS_Firing:
			{
				m_timer = m_firingTime;
			}
			break;
		case eSS_Cooldown:
			{
				m_timer = m_cooldownTime;
			}
			break;
		}
	}

	if(m_timer > 0.0f)
	{
		const float timer = m_timer - frameTime;
		if(timer > 0.0f)
		{
			float percent = 1.0f;
			IFlashVariableObject* pProgressObject = NULL;
			switch(m_state)
			{
			case eSS_Locking:
				{
					percent = timer * __fres(m_lockingTime);
					pProgressObject = m_lockingObject;
				}
				break;
			case eSS_Charging:
				{
					percent = timer * __fres(m_chargingTime);
					pProgressObject = m_chargingObject;
				}
				break;
			case eSS_Firing:
				{
					percent = timer * __fres(m_firingTime);
					pProgressObject = m_firingObject;
				}
				break;
			case eSS_Cooldown:
				{
					percent = timer * __fres(m_cooldownTime);
					pProgressObject = m_cooldownObject;
				}
				break;
			}

			percent = 1.0f - percent;
			const int gotoFrame = int_round(clamp_tpl((percent * 100.0f)+1.0f, 1.0f, 100.0f));
			if(pProgressObject)
			{
				pProgressObject->GotoAndStop(gotoFrame);
			}
		}
		m_timer = timer;
	}

	int runIcon = 0;

	CHUDUtils::GetCenterSortHelper().clear();

	CActor* pClientActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
	if(!pClientActor)
		return;

	EntityId clientActorId = pClientActor->GetEntityId();


	const TAutoaimTargets& actors = g_pGame->GetAutoAimManager().GetAutoAimTargets();
	int targetCount = actors.size();
	for (int i = 0; i < targetCount; ++i)
	{
		const SAutoaimTarget& target = actors[i];

		EntityId actorId = target.entityId;

		if(actorId == clientActorId)
			continue;

		IEntity* pEntity = gEnv->pEntitySystem->GetEntity(actorId);
		if(pEntity)
		{
			const bool isFriendly = pClientActor->IsFriendlyEntity(actorId);

			const int iconFrame = isFriendly ? INFANTRY_FRIENDLY_FRAME : INFANTRY_HOSTILE_FRAME;
			const int borderFrame = isFriendly ? INFANTRY_FRIENDLY_BORDER_FRAME : INFANTRY_HOSTILE_BORDER_FRAME;
			AddIcon(pEntity, runIcon, false, iconFrame, borderFrame, false);
		}
	}

	IVehicleIteratorPtr pVIter = g_pGame->GetIGameFramework()->GetIVehicleSystem()->CreateVehicleIterator();
	while (IVehicle *pVehicle = pVIter->Next())
	{
		if(pVehicle->IsDestroyed())
			continue;

		IEntity* pEntity = pVehicle->GetEntity();
		if(pEntity)
		{
			AddIcon(pEntity, runIcon, true, GUNSHIP_FRAME, GUNSHIP_BORDER_FRAME, false);
		}
	}

	const CTacticalManager::TInterestPoints& tacticalTargets = g_pGame->GetTacticalManager()->GetTacticalPoints(CTacticalManager::eTacticalEntity_Custom);
	targetCount = tacticalTargets.size();
	for(int i=0; i<targetCount; ++i)
	{
		const CTacticalManager::STacticalInterestPoint& point = tacticalTargets[i];
		IEntity* pEntity = gEnv->pEntitySystem->GetEntity(point.m_entityId);
		if(pEntity)
		{
			AddIcon(pEntity, runIcon, true, GUNSHIP_FRAME, GUNSHIP_BORDER_FRAME, true);
		}
	}


	bool shouldLock = true;

	int turretMode = CCellUseableTurret::ECUTFM_Rockets;
	CCellUseableTurret* pCellUseableTurret = GetCurrentCellUseableTurret();
	if(pCellUseableTurret)
	{
		if(pCellUseableTurret->GetCurrentMode()==CCellUseableTurret::ECUTFM_Rapid)
		{
			shouldLock = false;
			turretMode = CCellUseableTurret::ECUTFM_Rapid;
		}
	}

	if(m_turretMode != turretMode)
	{
		UpdateTurretInformation(turretMode);
		m_turretMode = turretMode;
	}

	SLockTracker* pTracker = shouldLock ? static_cast<SLockTracker*>(CHUDUtils::GetNearestToCenter(g_pGame->GetHUD()->GetCVars()->hud_turrethud_lockRadius)) : NULL;
	IFlashVariableObject* pCenterIcon = NULL;
	EntityId lockEntity = 0;
	if(pTracker)
	{
		pCenterIcon = pTracker->m_icon;
		lockEntity = pTracker->m_entityId;
	}

	if(pCenterIcon!=m_lockIcon)
	{
		if(m_lockIcon)
		{
			m_lockIcon->GotoAndStop(1);
			m_lock->GotoAndStop(1);
			m_lock->SetVisible(false);
			m_lockIcon = NULL;

			OnLockEvent(eLockEvent_Aborted, 0);
			m_lockTimer = 0.0f;
		}

		if(pCenterIcon)
		{
			m_lock->GotoAndPlay(2);
			m_lock->SetVisible(true);
			m_lockIcon = pCenterIcon;

			OnLockEvent(eLockEvent_Started, lockEntity);
			m_lockTimer = g_pGame->GetHUD()->GetCVars()->hud_turrethud_lockTime;
		}
	}

	if(m_lockIcon && m_lockTimer>0.0f)
	{
		const int lockFrame = 100 - int_round(100.0f * (m_lockTimer / g_pGame->GetHUD()->GetCVars()->hud_turrethud_lockTime));
		m_lockIcon->GotoAndStop(lockFrame);

		SFlashDisplayInfo info;
		m_lockIcon->GetDisplayInfo(info);
		m_lock->SetDisplayInfo(info);
	}

	if(m_lockTimer>0.0f)
	{
		const float lockTimer = m_lockTimer - frameTime;
		if(lockTimer>0.0f)
		{
			m_lockTimer = lockTimer;
		}
		else
		{
			OnLockEvent(eLockEvent_Succeeded, lockEntity);
			m_lock->GotoAndStop(1);
			m_lock->SetVisible(false);
			m_lockTimer = 0.0f;
		}
	}

	for(int i=runIcon; i<MAX_ONSCREENRADAR_ICONS; ++i)
	{
		IFlashVariableObject* pIcon = m_icons[i];
		if(pIcon)
		{
			pIcon->SetVisible(false);
		}
	}

	if(m_dirty & eDF_Rotation)
	{

		const float RADAR_COMPASS_HIGHPIXELRANGE = -494.4f;
		const float RADAR_COMPASS_LOWPIXELRANGE = 0.0f;

		const CHUDCVars* pHUDCvars = g_pGame->GetHUD()->GetCVars();
		const float extraRotation = gEnv->bMultiplayer ? pHUDCvars->hud_radarNorthRotationMP : pHUDCvars->hud_radarNorthRotationSP;
		const float compassRotation = m_clientRotation - m_levelSpecificCompassRotation + extraRotation;

		// Angle goes right from 0 to -180 degrees, then 180 to 0
		const float fInterpolatedPercent = (float)__fsel(compassRotation, (gf_PI2 - compassRotation) / gf_PI2, compassRotation*(-1.0f)/gf_PI2);
		const float fPixelRange = RADAR_COMPASS_HIGHPIXELRANGE - RADAR_COMPASS_LOWPIXELRANGE;

		float newXPos = (1.0f - fInterpolatedPercent)*fPixelRange + RADAR_COMPASS_LOWPIXELRANGE; // 1.0f - percent since wamt to move opposite way of texture layout

		// Now update actual position
		SFlashDisplayInfo info;
		info.SetX(newXPos);
//		m_compass->SetDisplayInfo(info);

		const float mapRotation = RAD2DEG(m_clientRotation);
		SHUDEvent globalRadarRotateEvent(eHUDEvent_RadarRotation);
		globalRadarRotateEvent.AddData(mapRotation);
		CHUDEventDispatcher::CallEvent(globalRadarRotateEvent);
	}

	if(m_flashAsset)
	{
		m_flashAsset->Update(frameTime);
	}

	m_dirty = eDF_None;
}



void CHUD_OnScreenRadar::Draw()
{
	if(m_flashAsset)
	{
		m_flashAsset->Draw();
	}
}



void CHUD_OnScreenRadar::StateActivated(const bool active)
{
	if(!m_bTurretHudAssetLoaded && active)
	{
		gEnv->pLog->LogError("turret_hud state activated, but it's not supported in the current level.");
		return;
	}

	if(active)
	{
		CHUDStateManager* pMgr = g_pGame->GetHUD()->GetStateManager();
		if(pMgr)
		{
			const char* state = pMgr->GetActiveStateName();
			if(!stricmp("turret_hud", state))
			{
				m_flashAsset->Invoke("setTurret");
			}
			else if(!stricmp("satellite_hud", state))
			{
				m_flashAsset->Invoke("setSatellite");
			}
		}
	}

	SetVisible(active);

	SHUDEvent event(eHUDEvent_TurretHUDActivated);
	event.AddData(SHUDEventData(active));
	CHUDEventDispatcher::CallEvent(event);
}



void CHUD_OnScreenRadar::UpdateResolutionData()
{
	if(gEnv->pRenderer)
	{
		IHUDAsset* pRadar = GetAsset("radar2d");
		if(pRadar)
		{
			const float assetWidth = (float)pRadar->GetWidth();
			const float assetHeight = (float)pRadar->GetHeight();
			const float renderWidth = (float)gEnv->pRenderer->GetWidth();
			const float renderHeight = (float)gEnv->pRenderer->GetHeight();

			const float visibleAssetWidth = fabs(renderHeight)>FLT_EPSILON ? renderWidth * __fres(renderHeight) * assetHeight : 0.0f;
			m_xOffset = assetWidth - visibleAssetWidth;

			m_assetSize.x = assetWidth;
			m_assetSize.y = assetHeight;
			m_renderSize.x = renderWidth;
			m_renderSize.y = renderHeight;

		}
	}
}



void CHUD_OnScreenRadar::UpdateTurretInformation(const int turretMode)
{
	CCellUseableTurret::ECUTFiringMode mode = (CCellUseableTurret::ECUTFiringMode)turretMode;
	if(mode == CCellUseableTurret::ECUTFM_Rapid)
	{
		m_mode->SetText("@ui_turretmode_rapid");
		m_type->SetText("@ui_turrettype_rapid");
	}
	else
	{
		m_mode->SetText("@ui_turretmode_rockets");
		m_type->SetText("@ui_turrettype_rockets");
	}
}



bool CHUD_OnScreenRadar::ClampToVisor(Vec2& pos, const bool isInFront)
{
	Vec2 mapCenter(0,0);

	if(!isInFront)
	{
		pos.NormalizeSafe();
		pos *= -1000.0f;
	}

	//need to check all side intersections to determine projected intersected position
	bool sideIntersectionDetected = false;
	Vec2 intersectedPos;
	int pointA, pointB;
	const int numSides = (m_visorData.size() - 1);
	for (pointA = 0, pointB = 1; pointB <= numSides; ++pointA, ++pointB)
	{
		sideIntersectionDetected = CHUDUtils::IsLineIntersectsFromOutside(m_visorData[pointA], m_visorData[pointB], pos, mapCenter, intersectedPos);
		if (sideIntersectionDetected == true)
		{
			pos = intersectedPos;
			break;
		}
	}
	return sideIntersectionDetected;
}


void CHUD_OnScreenRadar::OnLockEvent(const ELockEvent state, const EntityId entityId)
{
	CCellUseableTurret* pCellUseableTurret = GetCurrentCellUseableTurret();
	if (!pCellUseableTurret)
		return;

	if (state == eLockEvent_Succeeded)
		pCellUseableTurret->SetLockedEntity(entityId);
	else
		pCellUseableTurret->SetLockedEntity(0);
}



void CHUD_OnScreenRadar::AddIcon(IEntity* pEntity, int& inOutRunIcon, const bool addLockable, const int iconFrame, const int borderFrame, const bool ignoreNotActiveFlag)
{
	assert(pEntity);

	IF_UNLIKELY(!pEntity->IsActive() && !ignoreNotActiveFlag)
		return;

	IF_UNLIKELY(!stricmp(pEntity->GetName(), "PoolEntity"))
		return;

	Vec3 entityPos = pEntity->GetPos();

	IEntity* pParent = pEntity->GetParent();
	while(pParent)
	{
		const Vec3& scale = pParent->GetScale();
		entityPos.x *= scale.x;
		entityPos.y *= scale.y;
		entityPos.z *= scale.z;
		entityPos = pParent->GetRotation() * entityPos;

		entityPos += pParent->GetPos();
		pParent = pParent->GetParent();
	}


	entityPos += Vec3(0.0f, 0.0f, 1.2f);
	Vec3 newScreenPos;
	gEnv->pRenderer->ProjectToScreen(entityPos.x,entityPos.y,entityPos.z,&newScreenPos.x,&newScreenPos.y,&newScreenPos.z);
	newScreenPos.z = 0.0f;

	const bool isInFront = CHUDUtils::IsInFront(entityPos);

	Vec2 convertedCoords(((newScreenPos.x-50.0f) * 0.01f) * (m_assetSize.x-m_xOffset), ((newScreenPos.y-50.0f) * 0.01f) * m_assetSize.y);

	const bool wasClamped = ClampToVisor(convertedCoords, isInFront);

	if(inOutRunIcon<MAX_ONSCREENRADAR_ICONS)
	{
		SFlashDisplayInfo info;

		info.SetX(convertedCoords.x);
		info.SetY(convertedCoords.y);

		const Vec2 center(50.0f, 50.0f);
		float rot = atan2_tpl(convertedCoords.x, convertedCoords.y);

		if(wasClamped)
		{
			info.SetRotation(180.0f + RAD2DEG(-rot));
		}
		else
		{
			info.SetRotation(0);
		}

		IFlashVariableObject* pIcon = m_icons[inOutRunIcon];
		if(pIcon)
		{
			if(isInFront && addLockable)
			{
				m_trackers[inOutRunIcon].m_entityId = pEntity->GetId();
				m_trackers[inOutRunIcon].m_icon = pIcon;
				CHUDUtils::GetCenterSortHelper().push_back(CHUDUtils::SCenterSortPoint(Vec2(newScreenPos.x, newScreenPos.y), (void*)&m_trackers[inOutRunIcon]));
			}

			if(pIcon!=m_lockIcon)
			{
				SFlashVarValue val(1);
				pIcon->GetMember("_currentframe", val);
				int currentFrame = (int)val.GetDouble();

				int expectedFrame = wasClamped ? borderFrame : iconFrame;

				if(currentFrame != expectedFrame)
				{
					pIcon->GotoAndStop(expectedFrame);
				}
			}

			pIcon->SetVisible(true);
			pIcon->SetDisplayInfo(info);
		}

		SFlashDisplayInfo rangeInfo;
		rangeInfo.SetRotation(-(180.0f + RAD2DEG(-rot)));

		++inOutRunIcon;
	}
}

//////////////////////////////////////////////////////////////////////////
