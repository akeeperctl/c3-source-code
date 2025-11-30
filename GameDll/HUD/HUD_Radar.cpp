#include "StdAfx.h"

#include "HUD_Radar.h"
#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDDefines.h"
#include "HUD/MinimapHandler.h"
#include "HUD/UI/UIObjectives.h"
#include "HUD/HUDMissionObjectiveSystem.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDAsset_CGF.h"
#include "HUD/HUDUtils.h"

#include "IActorSystem.h"
#include "Player.h"

#include "GameRules.h"
#include "GameCVars.h"
#include "GameRulesModules/IGameRulesStateModule.h"
#include "TacticalManager.h"

#include "Utility/CryWatch.h"
#include "Utility/StringUtils.h"

#include "Audio/AudioSignalPlayer.h"
#include "TeamPerks.h"
#include "IWorldQuery.h"
#include "AlienGunshipManager.h"
#include "Flash/Flash.h"
#include "Network/Squad/SquadManager.h"
#include "IVehicleSystem.h"
#include "VehicleMovementWalker.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "VTOLVehicleManager/VTOLVehicleManager.h"

#include <GameXmlParamReader.h>

#include "AI/GameAIEnv.h"
#include "AI/GameAISystem.h"
#include "AI/AIAwarenessToPlayerHelper.h"

#include "Turret/Turret/Turret.h"
#include "Turret/Turret/TurretHelpers.h"

static IEntityClass* sPlayerClass = NULL;
static IEntityClass* sDummyPlayerClass = NULL;
static IEntityClass* sHologramClass = NULL;
static IEntityClass* sAmmoCrateClass = NULL;
static IEntityClass* sAmmoCrateMPClass = NULL;
static IEntityClass* sAlienGunshipClass = NULL;
static IEntityClass* sControllablePingerClass = NULL;
static IEntityClass* sDroneClass = NULL;
static IEntityClass* sVTOLClass = NULL;
static IEntityClass* sStalkerClass = NULL;
static IEntityClass* sTurretClass = NULL;

#define RADAR_PATH "_root"
#define RADAR_SOUNDICON_ANIMLENGTH 1.0f
#define RADAR_HIGHPRIORITY_START eRadarDataType_Friendly
#define RADAR_FOVLINE_ANGLE 53.0f
#define RADAR_ZOOM_ANIMATION_TIME 0.5f

// Compass texture pixel range
#define RADAR_COMPASS_LOWPIXELRANGE 17.0f
#define RADAR_COMPASS_HIGHPIXELRANGE 512.0f

// Clamping radar icon to texture bounds distance
#define RADAR_CLAMP_LEFT 97.0f
#define RADAR_CLAMP_RIGHT 97.0f
#define RADAR_CLAMP_TOP 78.0f
#define RADAR_CLAMP_BOTTOM 37.0f
#define RADAR_CLAMP_BOTTOMRIGHTUPPERCORNERPOINTY 20.0f
#define RADAR_CLAMP_BOTTOMRIGHTLOWERCORNERPOINTX 78.0f
#define RADAR_CLAMP_NUMSIDES 5

#define RADAR_SWEEP_LEFT_EDGE 5.0f
#define RADAR_SWEEP_RIGHT_EDGE 180.0f

//////////////////////////////////////////////////////////////////////////


CHUD_Radar::CHUD_Radar() :
m_radar(NULL),
m_globalDirty(CHUD_Radar::eGDF_None),
m_clientRotation(0.0f),
m_clientHeight(0.0f),
m_levelSpecificCompassRotation(0.0f),
m_useMenuMap(false),
m_showMenuMapNextFrame(false),
m_transitioningBetweenMaps(false),
m_player(NULL),
m_root(NULL),
m_compass(NULL),
m_clearStage(0),
m_fovLineLeft(0),
m_fovLineRight(0),
m_rings(0),
m_mapHandler(NULL),
m_currentRadarFeedback(eRFB_AllEnemysGone),
m_currentFOV(0.0f),
m_mapRotation(0.0f),
m_mapScale(1.0f),
m_radarSweep(-1.0f),
m_radarIsSweeping(false),
m_mapDeploymentActive(false),
m_pClientEntry(NULL),
m_visorEnabled(false),
m_currentVisorZoomState(eZS_ZoomedOut),
m_visorTimer(0.0f),
m_radarRange(1.0f),
m_radarSweepSignal(INVALID_AUDIOSIGNAL_ID),
m_isMenuRadar(false),
m_hudStyle(eHUDStyle_Normal),
m_forceZoomedInRadar(false),
m_bIsTeamRadarActive(false),
m_bIsMaxSuitRadarActive(false)
{
	IEntityClassRegistry* pEntityClassRegistry = gEnv->pEntitySystem->GetClassRegistry();
	CRY_ASSERT(pEntityClassRegistry != NULL);
	sPlayerClass = pEntityClassRegistry->FindClass("Player");
	sDummyPlayerClass = pEntityClassRegistry->FindClass("DummyPlayer");
	sHologramClass = pEntityClassRegistry->FindClass("Hologram");
	sAmmoCrateClass = pEntityClassRegistry->FindClass("AmmoCrate");
	sAmmoCrateMPClass = pEntityClassRegistry->FindClass("AmmoCrateMP");
	sAlienGunshipClass = pEntityClassRegistry->FindClass("MP_PerkAlienGunship");
	sControllablePingerClass = pEntityClassRegistry->FindClass("PingerMP");
	sDroneClass = pEntityClassRegistry->FindClass("Drone");
	sVTOLClass = pEntityClassRegistry->FindClass(CVTOLVehicleManager::s_VTOLClassName);
	sStalkerClass = pEntityClassRegistry->FindClass("AlienStalker");
	sTurretClass = pEntityClassRegistry->FindClass("Turret");

	m_enemyStateSound.SetSignal("HUD_RadarEnemyState");
	m_enemyAddedSound.SetSignal("HUD_RadarEnemyDetected");

	CGameAudio* pGameAudio = g_pGame->GetGameAudio();
	CRY_ASSERT(pGameAudio != NULL);
	m_radarSweepSignal = pGameAudio->GetSignalID("RadarSweep");
	
	// Currently from game data setup, low chance for having any stored data or multiple scheduled removes
	m_activeData.reserve(32);
	m_storedData.reserve(10);
	m_allData.reserve(42);
	m_edgeData.reserve(6);
	m_scheduledRemoveData.reserve(2);
}

void CHUD_Radar::Init()
{
	m_useMenuMap = m_isMenuRadar;

	if(!m_isMenuRadar)
	{
		m_radar = GetAsset("radar");
		m_radar->Update(0.0f);

		HUD_FLASHVAROBJ_REG(m_radar, "Root_Radar.radarCompass.Compass", m_compass);
		HUD_FLASHVAROBJ_REG(m_radar, "Root_Radar.ClearStage", m_clearStage);
		HUD_FLASHVAROBJ_REG(m_radar, "Root_Radar.Green.FOV.FOV_Left", m_fovLineLeft);
		HUD_FLASHVAROBJ_REG(m_radar, "Root_Radar.Green.FOV.FOV_Right", m_fovLineRight);
		HUD_FLASHVAROBJ_REG(m_radar, "Root_Radar.Player", m_player);
		HUD_FLASHVAROBJ_REG(m_radar, "Root_Radar", m_root);
	}

	IEntity* pEntity = gEnv->pEntitySystem->FindEntityByName("ThisIsNorth");
	if(pEntity)
	{
		const Vec3&	dir  = pEntity->GetForwardDir();
		m_levelSpecificCompassRotation = atan2f( -dir.x, dir.y );
	}

	SetVisible((!m_isMenuRadar /*&& m_hudStyle!=eHUDStyle_Alien*/), false);

	if(!m_isMenuRadar)
	{
		IFlashPlayer* pPlayer = m_radar->GetFlashPlayer();

		m_root->GotoAndStop(1);
		IFlashVariableObject* pMask = NULL;
		HUD_FLASHVAROBJ_REG(m_radar, "Root_Radar.MaskAnim", pMask);
		pMask->GotoAndStop(1);
		HUD_FLASHOBJ_SAFERELEASE(pMask);

		const char* pPath = m_isMenuRadar ? FRONTEND_SUBSCREEN_PATH_NO_POSTFIX ".MapExternal" : RADAR_PATH;
		InitRadarData(m_isMenuRadar, pPlayer, pPath);
		UpdateRadarOffset(m_isMenuRadar);
		UpdateEdgeOffset();
	}

	if (gEnv->bMultiplayer && !m_isMenuRadar)
	{
		HUD_FLASHVAROBJ_REG(m_radar, "Root_Radar.Rings", m_rings);
		

		bool visible = true;
		// PRO MODE :
		if (g_pGame->GetHUD()->GetCVars()->hud_radarTypeMP == (int) eRT_Off)
		{
			visible = false;
		}
		m_root->SetVisible(visible);
	}

	SetToIgnoreECMFilter();
}

void CHUD_Radar::PreDelete()
{
	RemoveAllRadarData();

	PreDeleteRadarData(false);
}

void CHUD_Radar::Initialize(const XmlNodeRef object, const char* whichAssetType)
{
	CHUDObject::Initialize(object, whichAssetType);

	if( stricmp("Gfx", whichAssetType) )
	{
		// only do this once.
		return;
	}

	CGameXmlParamReader objectReader(object);

	const XmlNodeRef data = objectReader.FindFilteredChild("Data");
	if(data)
	{
		CGameXmlParamReader dataReader(data);

		const XmlNodeRef mapSettings = dataReader.FindFilteredChild("FullscreenMapSettings");
		if(mapSettings)
		{
			m_mapInfo.Read(mapSettings);
		}

		int isRadar;
		data->getAttr("IsMenuRadar", isRadar);
		m_isMenuRadar = (isRadar == 1) ? true : false;
	}

	const XmlNodeRef assets = objectReader.FindFilteredChild("Assets");
	if(assets)
	{
		CGameXmlParamReader assetsReader(assets);
		const XmlNodeRef gfx = assetsReader.FindFilteredChild("Gfx");
		if(gfx)
		{
			m_radarInfo.Read(gfx);
		}
	}

}

void CHUD_Radar::SHUDLocalInfo::Read(const XmlNodeRef node)
{
	CGameXmlParamReader nodeReader(node);

	const XmlNodeRef pos = nodeReader.FindFilteredChild("Position");
	if(pos)
	{
		pos->getAttr("x", m_relPos.x);
		pos->getAttr("y", m_relPos.y);
	}

	const XmlNodeRef size = nodeReader.FindFilteredChild("Size");
	if(size)
	{
		size->getAttr("x", m_size.x);
		size->getAttr("y", m_size.y);
	}
}

CHUD_Radar::~CHUD_Radar()
{
}

void CHUD_Radar::ClearRadarData()
{
	for(int i=0; i<k_maxFlashIconsSupported; ++i)
	{
		m_flashData[i].PreDelete(true);
	}

}

void CHUD_Radar::SetToIgnoreECMFilter()
{
	if(m_radar)
	{
		CHUDAsset_CgfFlash* pRadar = static_cast<CHUDAsset_CgfFlash*>(m_radar);

		IEntity* pEntity = gEnv->pEntitySystem->GetEntity(pRadar->GetEntityId());
		if(pEntity)
		{
			IEntityRenderProxy* pRenderProxy = static_cast<IEntityRenderProxy*>(pEntity->GetProxy(ENTITY_PROXY_RENDER));
			if(pRenderProxy)
			{
				pRenderProxy->SetIgnoreHudInterferenceFilter(true);
			}
		}
	}	
}

void CHUD_Radar::ToggleMap(bool isMenu, IFlashPlayer* pPlayer, const char* pPath)
{
	if(isMenu && m_isMenuRadar)
	{
		InitRadarData(isMenu, pPlayer, pPath);

		// Update entities
		TRadarData::iterator iter = m_allData.begin();
		TRadarData::iterator iterEnd = m_allData.end();
		for(; iter != iterEnd; ++iter)
		{
			CHUD_RadarIcon* pEntry = *iter;
			CRY_ASSERT(pEntry != NULL);

			pEntry->m_dirty = CHUD_RadarIcon::eDF_All;
		}
	}
	// Update BG UI-Texture
	else if( !isMenu && !m_isMenuRadar )
	{
		m_globalDirty |= CHUD_Radar::eGDF_Rotation;
	}

	m_transitioningBetweenMaps = true;
}


void CHUD_Radar::Update(float frameTime)
{
	IGameFramework* pGameFramework = gEnv->pGame->GetIGameFramework();
	IActor* pClientActor = pGameFramework->GetClientActor();
	if (!pClientActor || !pClientActor->IsPlayer())
		return;

	UpdateClientStats(pClientActor);

	if(m_visorTimer>0.0f && !m_isMenuRadar)
	{
		const float timer = m_visorTimer - frameTime;
		if(timer<0.0f)
		{
			if(m_currentVisorZoomState == eZS_ZoomingIn)
			{
				m_currentVisorZoomState = eZS_ZoomedIn;
			}
			else if(m_currentVisorZoomState == eZS_ZoomingOut)
			{
				m_currentVisorZoomState = eZS_ZoomedOut;
			}
			m_globalDirty |= eGDF_Visor;
		}

		m_visorTimer = timer;
	}

	const bool isZooming = (m_currentVisorZoomState == eZS_ZoomingIn || m_currentVisorZoomState == eZS_ZoomingOut);
	if(isZooming || m_globalDirty & CHUD_Radar::eGDF_Visor)
	{
		m_globalDirty |= eGDF_FOV|eGDF_Rotation;
		UpdateRadarOffset();
		UpdateEdgeOffset();
		for(int i=0; i<k_maxRadarDataSupported; ++i)
		{
			m_entries[i].m_dirty = eDF_All;
		}
		for(int i=0; i<k_maxFlashIconsSupported; ++i)
		{
			m_flashData[i].SetIconVisible(false, true);
		}
		CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_OnUpdateMinimap));
	}

	if(m_globalDirty & CHUD_Radar::eGDF_Rotation)
	{
		const CHUDCVars* pHUDCvars = g_pGame->GetHUD()->GetCVars();
		const float extraRotation = gEnv->bMultiplayer ? pHUDCvars->hud_radarNorthRotationMP : pHUDCvars->hud_radarNorthRotationSP;
		const float compassRotation = m_clientRotation - m_levelSpecificCompassRotation + extraRotation;

		// Angle goes right from 0 to -180 degrees, then 180 to 0
		const float fInterpolatedPercent = (float)__fsel(compassRotation, (gf_PI2 - compassRotation) / gf_PI2, compassRotation*(-1.0f)/gf_PI2);
		const float fPixelRange = RADAR_COMPASS_HIGHPIXELRANGE - RADAR_COMPASS_LOWPIXELRANGE;

		float newXPos = (1.0f - fInterpolatedPercent)*fPixelRange + RADAR_COMPASS_LOWPIXELRANGE; // 1.0f - percent since wamt to move opposite way of texture layout

		// Now update actual position
		SFlashDisplayInfo info;
		m_compass->GetDisplayInfo(info);
		info.SetX(newXPos);
		m_compass->SetDisplayInfo(info);

		const float mapRotation = RAD2DEG(m_clientRotation);
		SHUDEvent globalRadarRotateEvent(eHUDEvent_RadarRotation);
		globalRadarRotateEvent.AddData(mapRotation);
		CHUDEventDispatcher::CallEvent(globalRadarRotateEvent);
	}

	if(!m_isMenuRadar)
	{
		if(m_globalDirty & CHUD_Radar::eGDF_FOV)
		{
			// Need to adjust 2 lines separately (They initially are pointing around 45 degrees from forward)
			float fAdjustAngle = RAD2DEG(m_currentFOV) * 0.5f;
			float fLeftAngle = RADAR_FOVLINE_ANGLE - fAdjustAngle;
			float fRightAngle = fAdjustAngle - RADAR_FOVLINE_ANGLE;

			SFlashDisplayInfo leftDisplayInfo;
			leftDisplayInfo.SetRotation(fLeftAngle);
			m_fovLineLeft->SetDisplayInfo(leftDisplayInfo);
			m_root->SetMember("m_currentRotLeft", fLeftAngle);

			SFlashDisplayInfo rightDisplayInfo;
			rightDisplayInfo.SetRotation(fRightAngle);
			m_fovLineRight->SetDisplayInfo(rightDisplayInfo);
			m_root->SetMember("m_currentRotRight", fRightAngle);
		}

		if(m_globalDirty & CHUD_Radar::eGDF_Visor)
		{
			const bool shouldZoomOut = m_visorTimer>0.0f;

			const bool showLargeAsset = m_currentVisorZoomState!=eZS_ZoomedOut;

			bool showMe=true;
			ERadarType radarType = (ERadarType) g_pGame->GetHUD()->GetCVars()->hud_radarTypeMP;
			if (radarType == eRT_Off)
			{
				showMe=false;
			}

			SetVisible( showMe, showLargeAsset );

			if(m_currentVisorZoomState == eZS_ZoomingIn)
			{
				m_root->GotoAndPlay("ZoomIn");
			}
			else if(m_currentVisorZoomState == eZS_ZoomingOut)
			{
				m_root->GotoAndPlay("ZoomOut");
			}
		}
	}

	IActorSystem* pActorSystem = pGameFramework->GetIActorSystem();

	TRadarData::iterator iter = m_allData.begin();
	TRadarData::iterator iterEnd = m_allData.end();
	for(; iter != iterEnd; ++iter)
	{
		CHUD_RadarIcon* pEntry = *iter;
		CRY_ASSERT(pEntry != NULL);

		IEntity* pEntity = NULL;
		if (pEntry->m_bUsesEntity)
		{
			pEntity = gEnv->pEntitySystem->GetEntity(pEntry->m_entityId);
			if(!pEntity)
			{
				m_scheduledRemoveData.push_back(pEntry);
				continue;
			}
		}

#if ENABLE_HUD_EXTRA_DEBUG
		if(!m_isMenuRadar)
		{
			debugRadar(pEntry, pEntity, pClientActor);
		}
#endif

		const bool visible = SetRadarIconVisiblity(pEntry, pEntity, pClientActor, pActorSystem);
		if(!visible)
		{
			continue;
		}

		UpdateEntityStats(pEntry, pEntity);
		pEntry->Update();
		if(!gEnv->bMultiplayer)
		{
			if(pEntry->m_timeVisible <= 0.0f && !pEntry->m_permanent)
			{
				m_scheduledRemoveData.push_back(pEntry);
			}
		}
	}

	RemoveScheduledEntities();

	m_globalDirty = CHUD_Radar::eGDF_None;
}

bool CHUD_Radar::SetRadarIconVisiblity(CHUD_RadarIcon* pEntry, IEntity* pEntity, IActor* pClientActor, IActorSystem* pActorSystem)
{
	if(gEnv->bMultiplayer)
	{
		return SetRadarIconVisiblityMP(pEntry, pEntity, pClientActor, pActorSystem);
	}
	else
	{
		return SetRadarIconVisiblitySP(pEntry, pEntity, pClientActor, pActorSystem);
	}
}

bool CHUD_Radar::SetRadarIconVisiblitySP(CHUD_RadarIcon* pEntry, IEntity* pEntity, IActor* pClientActor, IActorSystem* pActorSystem)
{
	bool visible = true;
	
	CRY_TODO(29,7,2010,"Redesign whole class when have time to avoid SP/MP, and has/doesnt have entity checks");
	if (!pEntry->m_bUsesEntity)
	{
		return visible;
	}

	if(		(pEntry->m_icon != CHUD_RadarIcon::eIcon_Objective &&
				 pEntry->m_icon != CHUD_RadarIcon::eIcon_SecObjective &&
				 pEntry->m_icon != CHUD_RadarIcon::eIcon_Weapon &&
				 pEntry->m_icon != CHUD_RadarIcon::eIcon_Ammo)
				&& !pEntity->IsActive())
	{
		visible = false;
	}


	if(visible && pEntry->m_icon == CHUD_RadarIcon::eIcon_SecObjective)
	{
		const CTacticalManager::TInterestPoints& points = g_pGame->GetTacticalManager()->GetTacticalPoints(CTacticalManager::eTacticalEntity_Objectives);

		bool found = false;
		CTacticalManager::TInterestPoints::const_iterator it = points.begin();
		CTacticalManager::TInterestPoints::const_iterator end = points.end();
		for(; it!=end; ++it)
		{
			const CTacticalManager::STacticalInterestPoint &entry = (*it);
			if(entry.m_entityId == pEntry->m_entityId)
			{
				found = true;
				break;
			}
		}

		if(!found)
		{
			g_pGame->GetTacticalManager()->AddEntity(pEntry->m_entityId, CTacticalManager::eTacticalEntity_Objectives);
		}
	}



	IActor* pActor = pActorSystem->GetActor(pEntry->m_entityId);

	if (visible)
	{
		if( (pEntry->m_icon == CHUD_RadarIcon::eIcon_Weapon) || (pEntry->m_icon == CHUD_RadarIcon::eIcon_Ammo) )
		{
			pEntry->m_flags |= CHUD_RadarIcon::eRF_NoRot;
			visible = true;
		}
		else	//singleplayer
		{
			if (pActor != NULL && pActor->IsDead())
			{
				pEntry->m_timeVisible = 0.0f;	//Stop dead actors being visible when they respawn
				pEntry->m_permanent = false;
				visible = false;
			}

			if (pClientActor && pEntry->m_icon != CHUD_RadarIcon::eIcon_Objective)
			{
				IEntity* pClientEntity = pClientActor->GetEntity();
				if(pClientEntity)
				{
					IAIObject* pClientAI = pClientEntity->GetAI();
					if(pClientAI)
					{
						IAIObject* pAI = pEntity->GetAI();
						if(!pAI || !pAI->IsHostile(pClientAI, false))
						{
							visible = true;
						}
					}
				}
			}
		}
	}

	CHUD_RadarIcon::SFlashData* pFlashData = pEntry->GetFlashData();
	if (pFlashData != NULL)
	{
		pFlashData->SetIconVisible(visible);
		}
	else
	{
		visible = false;
	}

	return visible;
}

bool CHUD_Radar::SetRadarIconVisiblityMP(CHUD_RadarIcon* pEntry, IEntity* pEntity, IActor * pClientActor, IActorSystem* pActorSystem)
{
	bool visible = false;

	if(pEntry->m_objectiveType!=EGRMO_Unknown)
	{
		const SMissionObjectiveType& iconData = CUIMissionObjectives::GetIconInfo( pEntry->m_objectiveType );
		if (!iconData.m_doRadarRotation)
		{
			pEntry->m_flags |= CHUD_RadarIcon::eRF_NoRot;
		}
		visible = true;
	}
	else if ((pEntry->m_icon == CHUD_RadarIcon::eIcon_FriendlyAlienGunship) || (pEntry->m_icon == CHUD_RadarIcon::eIcon_EnemyAlienGunship) || (pEntry->m_icon == CHUD_RadarIcon::eIcon_Ammo)
		|| (pEntry->m_icon == CHUD_RadarIcon::eIcon_VTOL) || (pEntry->m_icon == CHUD_RadarIcon::eIcon_PingerFriendly) || (pEntry->m_icon == CHUD_RadarIcon::eIcon_PingerEnemy))
	{
		visible = true;
	}
	else
	{
		IActor* pActor = pActorSystem->GetActor(pEntry->m_entityId);

		if (pActor)
		{
			if(pEntry->m_bFriendlyToClient)
			{
				visible = true;
				CRY_ASSERT(!(pEntry->m_flags & CHUD_RadarIcon::eRF_HasAlpha));	//friendly player should never have alpha
				CRY_ASSERT(!(pEntry->m_flags & CHUD_RadarIcon::eRF_NoUpdatingPos));	//friendly player should update position
			}
			else
			{
				CHUDCVars* pHudCVars = g_pGame->GetHUD()->GetCVars();
				const bool bShowAll = ((ERadarType)pHudCVars->hud_radarTypeMP) == eRT_ShowAll;
				if(bShowAll)
				{
					pEntry->m_timeVisible = pHudCVars->hud_radarOnShootTimeOnRadar;
					pEntry->m_permanent = false;
					pEntry->m_noUpdatingPos = pActor->GetEntity()->GetPos();
				}
				else if(m_mapDeploymentActive)
				{
					SetRadarIconVisiblityMapDeployment(pEntry, pActor);
				}
				else if(m_radarIsSweeping)
				{
					SetRadarIconVisiblityTeamRadar(pEntry, pActor);
				}

				visible = (pEntry->m_timeVisible > 0.0f || pEntry->m_permanent || g_pGameCVars->g_mpAllSeeingRadar || g_pGameCVars->g_mpAllSeeingRadarSv) && !g_pGameCVars->g_mpNoEnemiesOnRadar;
			}

			if(visible)
			{
				//only alive/active players on the radar
				visible = ShouldAppearOnRadar(pEntry, pActor);
			}
		}
	}
	
	CHUD_RadarIcon::SFlashData* pFlashData = pEntry->GetFlashData();
	if (pFlashData != NULL)
	{
		pFlashData->SetIconVisible(visible);
	}
	else
	{
		visible = false;
	}

	return visible;
}

void CHUD_Radar::SetRadarIconVisiblityMapDeployment(CHUD_RadarIcon* pEntry, IActor* pActor)
{
	if(AllowOnTeamRadar(pActor))	//this also applies to map deployment
	{
		pEntry->m_timeVisible = g_pGame->GetHUD()->GetCVars()->hud_radarOnShootTimeOnRadar;
		pEntry->m_permanent = false;
		pEntry->m_noUpdatingPos = pActor->GetEntity()->GetPos();
	}
}


void CHUD_Radar::SetRadarIconVisiblityTeamRadar(CHUD_RadarIcon* pEntry, IActor* pActor)
{
#if defined(__clang__)
	assert(RADAR_CLAMP_LEFT == RADAR_CLAMP_RIGHT);
#else
    STATIC_CHECK( (RADAR_CLAMP_LEFT == RADAR_CLAMP_RIGHT), HUD_WRONG_RADAR_ENUM_WRONGLY_CONFIGURATED);
#endif
	if(AllowOnTeamRadar(pActor))
	{
		pEntry->m_flags |= CHUD_RadarIcon::eRF_HasAlpha;		

		const float distanceVisible = g_pGame->GetHUD()->GetCVars()->hud_radarSweepVisibleDistance;

		float distanceToSweep = GetDistanceToSweep(pEntry->m_posX);
		if(distanceToSweep > 0.0f && distanceToSweep < distanceVisible)
		{
			float visibleFraction = (distanceVisible - distanceToSweep) / distanceVisible;
			CRY_ASSERT(visibleFraction >= 0.0f && visibleFraction <= 1.0f);

			//Multiply by shootTime as this is used to decide the alpha
			pEntry->m_timeVisible = max(visibleFraction * g_pGame->GetHUD()->GetCVars()->hud_radarOnShootTimeOnRadar, 0.01f);

			CHUD_RadarIcon::SFlashData* pFlashData = pEntry->GetFlashData(); 
      if ( visibleFraction  > 0.9f  || (pFlashData && !pFlashData->IsVisible()))
      {
        pEntry->m_noUpdatingPos = pActor->GetEntity()->GetPos();
      }
		}
		else
		{
			//NB m_timeVisible should always be greater than zero - just to keep the position updated
			pEntry->m_timeVisible = 0.01f;
		}
	}
}

const float CHUD_Radar::GetDistanceToSweep(const float posX) const
{
	float radarSweepPosX = m_radarSweep * RADAR_CLAMP_LEFT; //from -1.0f to 1.0f scaled by radar size;

	if(radarSweepPosX < posX)	//Add extra here to account for wrapping
	{
		const float radarSweepDistance = RADAR_CLAMP_LEFT + RADAR_CLAMP_RIGHT;
		radarSweepPosX += radarSweepDistance;
	}

	return radarSweepPosX - posX;
}

bool CHUD_Radar::IsTeamRadarActive(EntityId clientId) const
{
	CGameRules *pGameRules=g_pGame->GetGameRules();
	if (pGameRules)
	{
		int teamId=pGameRules->GetTeam(clientId);
		const CTeamPerks *pTeamPerks=pGameRules->GetTeamPerks(teamId);
		if (pTeamPerks != NULL && pTeamPerks->IsTeamPerkActive(eTeamPerk_Radar))
		{
			return true;
		}
	}

	return false;
}

bool CHUD_Radar::AllowOnTeamRadar(IActor* pActor) const
{
	CPlayer* pPlayer = static_cast<CPlayer*>(pActor);
	if(pPlayer->IsPerkActive(ePerk_BlindSpot))
	{
		return false;
	}

	return true;
}

void CHUD_Radar::OnMapDeploymentChanged(const bool isActive)
{
	//On disabling we clear all the enemy icons (as they have all been visible)
	//Given more time you'd want to build a history of events that happen to icons so you could set it to the correct state
	if(!isActive && m_mapDeploymentActive)
	{
		IActorSystem *pActorSystem = gEnv->pGame->GetIGameFramework()->GetIActorSystem();
		TRadarData::iterator iter = m_allData.begin();
		const TRadarData::const_iterator iterEnd = m_allData.end();
		for(; iter != iterEnd; ++iter)
		{
			CHUD_RadarIcon* pEntry = *iter;
			CRY_ASSERT(pEntry != NULL);

			if(!pEntry->m_bFriendlyToClient && (pEntry->m_flags & CHUD_RadarIcon::eRF_NoUpdatingPos))
			{
				IActor* pActor = pActorSystem->GetActor(pEntry->m_entityId);
				if(pActor)
				{
					pEntry->m_timeVisible = 0.0f;
					pEntry->m_permanent = false;
				}
			}
		}

	}

	m_mapDeploymentActive = isActive;
	
}

void CHUD_Radar::OnActivateRadarSweepCount(const int count)
{
	m_radarSweepCount = count;
	if(!m_radarIsSweeping)
	{
		UpdateRadarActivation();
	}
}

void CHUD_Radar::OnTeamRadarChanged(const bool isActive)
{
	m_bIsTeamRadarActive = isActive;
	m_radarSweepCount = 0;

	UpdateRadarActivation();
}

void CHUD_Radar::OnMaxSuitRadarChanged(const bool isActive)
{
	m_bIsMaxSuitRadarActive = isActive;
	m_radarSweepCount = 0;

	UpdateRadarActivation();
}

void CHUD_Radar::UpdateRadarActivation()
{
	const bool isActive = m_bIsMaxSuitRadarActive || m_bIsTeamRadarActive || m_radarSweepCount>0;
	// Variant Support :
	ERadarType radarType = (ERadarType) g_pGame->GetHUD()->GetCVars()->hud_radarTypeMP;
	if (radarType == eRT_Off && m_root)
	{
		m_root->SetVisible(isActive);
	}

	//When activating team radar, update positions of enemies
	if(isActive && !m_radarIsSweeping)
	{
		IActorSystem *pActorSystem = gEnv->pGame->GetIGameFramework()->GetIActorSystem();
		TRadarData::iterator iter = m_allData.begin();
		const TRadarData::const_iterator iterEnd = m_allData.end();
		for(; iter != iterEnd; ++iter)
		{
			CHUD_RadarIcon* pEntry = *iter;
			CRY_ASSERT(pEntry != NULL);

			if(!pEntry->m_bFriendlyToClient && (pEntry->m_flags & CHUD_RadarIcon::eRF_NoUpdatingPos))
			{
				IActor* pActor = pActorSystem->GetActor(pEntry->m_entityId);
				if(pActor != NULL && AllowOnTeamRadar(pActor)) //excluding players that shouldn't be shown (e.g with radar jammer perk)
				{
					pEntry->m_noUpdatingPos = pActor->GetEntity()->GetPos();
				}
			}
		}
	}

	SetRadarSweeping(isActive);
}

bool CHUD_Radar::IsFriendlyToClient(const EntityId id, CPlayer* pLocalPlayer/*= NULL*/) const
{
	CHUDMissionObjectiveSystem *hmos = g_pGame->GetMOSystem();
  if (hmos != NULL && hmos->GetMissionObjectiveByEntityId(id)) //Mission objectives should always be considered friendly
  {
    return true;
  }

	IGameFramework* pGameFramework = g_pGame->GetIGameFramework();
  if (pGameFramework->GetIItemSystem()->GetItem(id)) // items are considered friendly 
  {
    return true;
  }

	if( !pLocalPlayer )
	{
		IActor* pClientActor = pGameFramework->GetClientActor();
		if (!pClientActor || !pClientActor->IsPlayer())
			return true;

		pLocalPlayer = static_cast<CPlayer*>(pClientActor);
	}

	if (gEnv->bMultiplayer)
	{
		if(CGameRules *pGameRules = g_pGame->GetGameRules())
		{
			return (pGameRules->GetThreatRating(g_pGame->GetClientActorId(), id)==CGameRules::eFriendly);
		}
	}

	return pLocalPlayer->IsFriendlyEntity(id)!=0;
}

void CHUD_Radar::Draw()
{
	if ( (gEnv->bMultiplayer && g_pGameCVars->g_mpDisableRadar) )
	{
		return;
	}

	// Don't draw when transitioning between states
	if( m_transitioningBetweenMaps )
	{
		m_transitioningBetweenMaps = false;
		return;
	}
}

void CHUD_Radar::UpdateClientStats(const IActor* pClientActor)
{
	CRY_ASSERT(pClientActor);
	CRY_ASSERT(pClientActor->IsClient());

	const CHUDCVars* pHUDCvars = g_pGame->GetHUD()->GetCVars();

	const CCamera& camera = gEnv->pRenderer->GetCamera();

	const Vec3&	clientDir  = camera.GetViewdir();
	float rotation = 0.0f;

	if(!m_useMenuMap)
	{
		rotation = atan2f( -clientDir.x, clientDir.y );
	}
	else
	{
#if ENABLE_HUD_EXTRA_DEBUG
		if(pHUDCvars->hud_radarOverrideMapRotation > 0.0f)
		{
			m_mapRotation = DEG2RAD(pHUDCvars->hud_radarOverrideMapRotation);
		}
#endif
		rotation = m_mapRotation;
	}

	if(fabs(rotation - m_clientRotation) >= FLT_EPSILON)
	{
		m_clientRotation = rotation;
		m_globalDirty |= CHUD_Radar::eGDF_Rotation;
	}

	m_clientHeight = pClientActor->GetEntity()->GetPos().z;

	float mapRange = m_radarRange;

#if ENABLE_HUD_EXTRA_DEBUG
	if(pHUDCvars->hud_minimapOverrideRadarRange > 0)
	{
		mapRange = pHUDCvars->hud_minimapOverrideRadarRange;
	}
#endif

	Vec3 worldPos(0.0f, 0.0f, 0.0f);

	if(m_useMenuMap)
	{
		mapRange *= m_mapScale;
	}
	else
	{
		worldPos = camera.GetPosition();
	}
	UpdateClientMatrices(m_clientRotation, worldPos, Vec3(0,0,0), mapRange);
}



void CHUD_Radar::UpdateClientMatrices( float worldAngle, Vec3 worldPos, const Vec3& mapCenter, float mapRange )
{
	float	fMapScrSize				= 80.0f;

	// calculate matrix: m_worldRotationMat;
	{
		Matrix33 MirrorMat;
		MirrorMat.SetIdentity();
		MirrorMat.m11 = -1;  // this actually converts it into an y-mirror matrix. This is needed because orientation in xy world is oposite than screen xy

		Matrix33 RotMat;
		RotMat.SetRotationZ( - worldAngle );  // we want things to rotate in oposite direction than the player
		m_worldRotationMat = MirrorMat * RotMat;
	}


	// calculate matrix: m_screenPointMat
	{
		Matrix33 CenterMat;
		CenterMat.SetIdentity();
		CenterMat.m02 = - mapCenter.x;  
		CenterMat.m12 = - mapCenter.y;  

		Matrix33 RotMat;
		RotMat.SetRotationZ( worldAngle );  // no need to invert angle because in screen it is already inverted

		Matrix33 MoveBackMat;
		MoveBackMat.SetIdentity();
		MoveBackMat.m02 = mapCenter.x; 
		MoveBackMat.m12 = mapCenter.y; 

		m_screenPointMat = MoveBackMat * ( RotMat * CenterMat );
	}


	// calculate matrix: m_worldTranslationMat
	{	
		Matrix33 CenterIntoPlayerMat;
		CenterIntoPlayerMat.SetIdentity();
		CenterIntoPlayerMat.m02 = - worldPos.x;
		CenterIntoPlayerMat.m12 = - worldPos.y;

		float fScale = fMapScrSize / ( mapRange * 2 );
		Matrix33 ScaleMat;
		ScaleMat.SetIdentity();
		ScaleMat.m00 = fScale;
		ScaleMat.m11 = -fScale;  // scale and mirror matrix in one

		Matrix33 RotMat;
		RotMat.SetRotationZ( worldAngle );  // no need to invert angle because in screen it is already inverted

		Matrix33 MoveToScreenMat;
		MoveToScreenMat.SetIdentity();
		MoveToScreenMat.m02 = mapCenter.x;
		MoveToScreenMat.m12 = mapCenter.y;

		m_worldTranslationMat = MoveToScreenMat * ( RotMat * ( ScaleMat * CenterIntoPlayerMat ) );
	}
}

void CHUD_Radar::OnHUDEvent(const SHUDEvent& event)
{
	switch( event.eventType )
	{
	case eHUDEvent_OnViewUpdate :
		{
			const CCamera *pCamera = static_cast<const CCamera *>(event.GetData(0).GetPtr());
			const SViewParams* pViewParams = static_cast<const SViewParams*>(event.GetData(1).GetPtr());
			if(pCamera)
			{
				UpdateFOV(pCamera->GetFov());
			}
			else if(pViewParams)
			{
				UpdateFOV(pViewParams->fov);
			}
		}
		break;
	case eHUDEvent_AddEntity :
		{
			EntityId id = (EntityId)event.GetData(0).GetInt();
			if(gEnv->bMultiplayer)
			{
				if(ShouldBeAddedOnRadar(id, true))
				{
					AddEntity(eRadarDataType_None, id, 0.0f, false);
				}
			}
			else
			{
				CHUDMissionObjectiveSystem* pMOSystem = g_pGame->GetMOSystem();
				CHUDMissionObjective* pMO = NULL;
				if(pMOSystem)
				{
					pMO = pMOSystem->GetMissionObjectiveByEntityId(id);
				}

				if(pMO)
				{
					AddEntity(eRadarDataType_Objective, id, 0.0f, false, false, pMO->IsSecondary() ? EGRMO_Sec_Mission_Objective : EGRMO_Mission_Objective);
				}
				else if(id==g_pGame->GetIGameFramework()->GetClientActorId())
				{
					AddEntity(eRadarDataType_LocalPlayer, id, 0.0f, false);
				}
				else if(ShouldBeAddedOnRadar(id, true))
				{
					AddEntity(GetRadarDataType(id), id, 0.0f, false);
				}
			}
		}
		break;
	case eHUDEvent_OnRemotePlayerDeath:
		{
			const EntityId playerId = (EntityId)event.GetData(0).GetInt();
			CHUD_RadarIcon* pRadarIcon = GetCorrespondingRadarIcon(playerId);
			if(pRadarIcon)
			{
				pRadarIcon->m_timeVisible = 0.0f;
				pRadarIcon->m_permanent = false;
			}
			break;
		}
	case eHUDEvent_RemoveEntity :
		{
			const EntityId playerId = (EntityId)event.GetData(0).GetInt();
			RemoveEntity(playerId);
			break;
		}
	case eHUDEvent_OnEntityScanned :
		{
			// In MP this will be handled via the tagging which is networked.
			assert(!gEnv->bMultiplayer);
			const EntityId id = (EntityId)(event.GetData(0).GetInt());

			if(ShouldBeAddedOnRadar(id, false, true))
			{
				AddEntity(eRadarDataType_ScannedItem, id, 0.0f, false);
			}
			break;
		}
	case eHUDEvent_OnEntityTagged :
		{
			// In MP this will be handled via the tagging which is networked
			assert(!gEnv->bMultiplayer);
			const EntityId id = (EntityId)(event.GetData(0).GetInt());

			if(ShouldBeAddedOnRadar(id, false, true, true, false, false, true))
			{

				AddEntity(GetRadarDataType(id), id, 0.0f, false);
			}
			break;
		}
	case eHUDEvent_RescanActors :
		{
			RescanActors();
			break;
		}
	case eHUDEvent_OnBlind :
		//don't want to alpha out the map screen]
		if(m_radar)
		{
			m_radar->SetVariable("_alpha", m_useMenuMap ? 100.0f : event.GetData(0).GetFloat() * 100.0f);
		}
		break;
	case eHUDEvent_OnEndBlind :
	case eHUDEvent_OnSpawn :
		if(m_radar)
		{
			m_radar->SetVariable("_alpha", 100.0f);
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

			if(!m_isMenuRadar)
			{
				GetFirstAsset()->Invoke("initHUD");
			}

			CPlayer* pPlayer = static_cast<CPlayer*>(gEnv->pGame->GetIGameFramework()->GetClientActor());
			if(pPlayer)
			{
				UpdateRadarPerks((int)ePerk_SensorPackage, pPlayer->IsPerkActive(ePerk_SensorPackage));
			}

			SetVisible((!m_isMenuRadar), m_forceZoomedInRadar); // Need to refresh to avoid visor's radar being shown when respawning
		}
		break;
	case eHUDEvent_LoadMinimap:
		{
			//this event means the level xml data is ready
			const CHUDCVars* pHUDCvars = g_pGame->GetHUD()->GetCVars();
			m_radarRange = gEnv->bMultiplayer ? pHUDCvars->hud_radarScaleMP : pHUDCvars->hud_radarScaleSP;
			const XmlNodeRef levelData = g_pGame->GetFlashFrontEnd()->GetLevelXMLData();
			if(levelData)
			{
				CGameXmlParamReader levelDataReader(levelData);
				const XmlNodeRef node = levelDataReader.FindFilteredChild("Minimap");
				if(node)
				{
					node->getAttr("radarRange", m_radarRange);
				}
			}
		}
		break;
	case eHUDEvent_OnRadarJammingChanged:
		{
			if(!m_isMenuRadar)
			{
				const float fJammingValue = event.GetData(0).GetFloat();
				m_root->Invoke1("setNoiseValue", SFlashVarValue(fJammingValue));
			}
		}
		break;
	case eHUDEvent_OnShoot :
		{
			EntityId shooterId = (EntityId)(event.GetData(0).GetInt());
			if(gEnv->bMultiplayer)
			{
				CHUD_RadarIcon* pRadarIcon = GetCorrespondingRadarIcon(shooterId);
				if(pRadarIcon)
				{
					IEntity* pEntity = gEnv->pEntitySystem->GetEntity(shooterId);
					if(pEntity)
					{
						pRadarIcon->m_dirty |= CHUD_RadarIcon::eDF_Firing;
						pRadarIcon->m_timeVisible = g_pGame->GetHUD()->GetCVars()->hud_radarOnShootTimeOnRadar;
						pRadarIcon->m_permanent = false;
						if(!pRadarIcon->m_bFriendlyToClient)
						{
							pRadarIcon->m_flags |= CHUD_RadarIcon::eRF_NoUpdatingPos;
							pRadarIcon->m_noUpdatingPos = pEntity->GetWorldPos();
						}
						return;
					}
				}
			}

			if(ShouldBeAddedOnRadar(shooterId, false, false, false, true))
			{
				AddEntity(GetRadarDataType(shooterId), shooterId, gEnv->bMultiplayer ? g_pGame->GetHUD()->GetCVars()->hud_radarOnShootTimeOnRadar : 0.0f, true);
				// Show sound wave activity
				ShowSoundWaveFromActivity(shooterId, false);
			}
		}
		break;
	case eHUDEvent_OnGrenadeExploded :
		{
			EntityId grenadeId = (EntityId)(event.GetData(0).GetInt());
			if(ShouldBeAddedOnRadar(grenadeId, false, false, false, false, true))
			{
				// Show sound wave activity
				ShowSoundWaveFromActivity(grenadeId, true);
			}
		}
		break;
	case eHUDEvent_OnHUDLoadDone :
		{
				SHUDEvent relaignRadarTextureEvent(eHUDEvent_AlignToRadarAsset);
				relaignRadarTextureEvent.AddData(m_radar);
				CHUDEventDispatcher::CallEvent(relaignRadarTextureEvent);
		}
		break;
	case eHUDEvent_OnVisorChanged :
		{
			if(!gEnv->bMultiplayer && !m_isMenuRadar)
			{
				const bool visorEnabled = event.GetData(0).GetBool();

				if(visorEnabled != m_visorEnabled)
				{
					if(m_forceZoomedInRadar==false)
					{
						if(visorEnabled)
						{
							m_currentVisorZoomState = eZS_ZoomingIn;
						}
						else
						{
							m_currentVisorZoomState = eZS_ZoomingOut;
						}

						m_visorTimer = RADAR_ZOOM_ANIMATION_TIME;
					}

					m_visorEnabled = visorEnabled;
					m_globalDirty |= eGDF_All;
				}
			}
		}
		break;
	case eHUDEvent_OnInitLocalPlayer :
		{
			const EntityId localPlayerId = (EntityId)event.GetData(0).GetInt();
			AddEntity(eRadarDataType_LocalPlayer, localPlayerId, 0.0f, false);
		}
		break;
	case eHUDEvent_OnHUDStyleChanged :
		{
			EHUDStyle newStyle = (EHUDStyle)event.GetData(0).GetInt();
			if(newStyle != m_hudStyle)
			{
				m_hudStyle = newStyle;
				//SetVisible(newStyle!=eHUDStyle_Alien);
			}
		}
		break;
	case eHUDEvent_OnPerkIconChanged :
		{
			const int perkId = event.GetData(0).GetInt();
			const bool bActive = event.GetData(1).GetBool();
			UpdateRadarPerks(perkId, bActive);
		}
		break;
	case eHUDEvent_OnUpdate:
		{
			const float dt = event.eventFloatData;
			for( TRadarData::iterator it=m_allData.begin(), end=m_allData.end(); it!=end; ++it )
			{
				(*it)->TickTime(dt);
			}
			UpdateRadarSweeping(dt);
		}
		break;
	default :
		if(gEnv->bMultiplayer)
		{
			switch( event.eventType )
			{
			case eHUDEvent_TemporarilyTrackEntity :
				{
					EntityId id = (EntityId)event.GetData(0).GetInt();
					float time = event.GetData(1).GetFloat();
					bool forceNoUpdatingPos = event.GetData(3).GetBool();

					if(!ShouldBeAddedOnRadar(id, false))
						return;

					AddEntity(GetRadarDataType(id), id, time, false, false, EGRMO_Unknown, forceNoUpdatingPos);
				}
				break;
			case eHUDEvent_PlayerSwitchTeams :
				{
					EntityId playerId = (EntityId)event.GetData(0).GetInt();
					const EntityId clientId = gEnv->pGame->GetIGameFramework()->GetClientActorId();
					if(playerId == clientId)
					{
						SwitchTeam(playerId);	//should switch all the icons around
					}
					else
					{
						AddEntity(GetRadarDataType(playerId), playerId, 0.0f, false);	//just switch the person that changed
					}
					break;
				}
			case eHUDEvent_OnTeamRadarChanged :
				{
					OnTeamRadarChanged(event.GetData(0).GetBool());
					break;
				}
			case eHUDEvent_OnMaxSuitRadarChanged :
				{
					OnMaxSuitRadarChanged(event.GetData(0).GetBool());
					break;
				}
			case eHUDEvent_SetRadarSweepCount :
				{
					OnActivateRadarSweepCount(event.GetData(0).GetInt());
					break;
				}
			case eHUDEvent_OnMapDeploymentChanged :
				{
					OnMapDeploymentChanged(event.GetData(0).GetBool());
					break;
				}
			case eHUDEvent_ProximityPerk :
				{
					if (m_rings)
					{
						if(event.GetData(0).GetBool())
						{
							m_rings->GotoAndPlay(2);
						}
						else
						{
							m_rings->GotoAndPlay(3);
						}
					}
					break;
				}
			case eHUDEvent_OnNewObjective :
				{
					int entityIdDataIndex = 0;
					if(event.GetDataSize() == 7)
					{
						entityIdDataIndex = 6;
					}
					const EntityId objectiveEntityId = static_cast<EntityId>( event.GetData(entityIdDataIndex).GetInt() );
					const EGameRulesMissionObjectives objectiveType = static_cast<EGameRulesMissionObjectives>( event.GetData(1).GetInt() );
					//no c4 or grenades on the radar
					if((objectiveType == EGRMO_ExplosiveThreat_blue) || (objectiveType == EGRMO_ExplosiveThreat_red))
					{
						return;
					}

#ifndef _RELEASE
					IActor* pActor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(objectiveEntityId);
					CRY_ASSERT(pActor == NULL || (pActor && pActor->GetEntity()->GetClass() == sHologramClass));	//Adding a player as an objective - this will break the radar
#endif

					if(ShouldBeAddedOnRadar(objectiveEntityId, true))
					{
						AddEntity(eRadarDataType_Objective, objectiveEntityId, 0.0f, false, false, objectiveType);
					}
				}
				break;
			case eHUDEvent_OnRemoveObjective :
				{
					int entityIdDataIndex = 0;
					if(event.GetDataSize() == 3)
					{
						entityIdDataIndex = 2;
					}

					const EntityId targetId = static_cast<EntityId>( event.GetData(entityIdDataIndex).GetInt() );

#ifndef _RELEASE
					IActor* pActor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(targetId);
					CRY_ASSERT(pActor == NULL || (pActor && pActor->GetEntity()->GetClass() == sHologramClass)); //Removing a player as an objective - this will break the radar
#endif

					RemoveEntity( targetId );
				}
				break;
			case eHUDEvent_ToggleMap:
				{
					bool goingIntoMenu = event.GetData(0).GetBool();
					IFlashPlayer* pPlayer = NULL;
					if(goingIntoMenu)
					{
						pPlayer = (IFlashPlayer*) event.GetData(1).GetPtr();
					}
					else if(m_radar)
					{
						pPlayer = m_radar->GetFlashPlayer();
					}
					const char* pPath = goingIntoMenu ? (const char*) event.GetData(2).GetPtr() : RADAR_PATH;

					ToggleMap(goingIntoMenu, pPlayer, pPath);

					m_mapHandler = (CMinimapHandler*) event.GetData(3).GetPtr();

					m_useMenuMap = m_isMenuRadar;

					// PRO MODE :
					if(!m_isMenuRadar)
					{
						ERadarType radarType = (ERadarType) g_pGame->GetHUD()->GetCVars()->hud_radarTypeMP;
						CPlayer* pLocalPlayer = (CPlayer*)gEnv->pGame->GetIGameFramework()->GetClientActor();
						const bool teamSuperRadarActive = pLocalPlayer ? 
								pLocalPlayer->IsPerkActive(ePerk_TeamSuperRadar) || pLocalPlayer->IsPerkActive(ePerk_TeamSuitBoost) 
								: false;
						const bool showThisRader = goingIntoMenu ? m_isMenuRadar == true : m_isMenuRadar == false;
						const bool showRadar = showThisRader && ((teamSuperRadarActive && (radarType == eRT_Off)) || (radarType != eRT_Off));
						m_root->SetVisible(showRadar);
					}
				}
				break;
			case eHUDEvent_ClearRadarData:
				if(m_isMenuRadar)
				{
					ClearRadarData();
				}
			break;
			case eHUDEvent_OnRadarSweep:
				{
					const int targetTeam = event.GetData(0).GetInt();
					const float showDuration = event.GetData(1).GetFloat();

					CGameRules* pGameRules = g_pGame->GetGameRules();
					CGameRules::TPlayers targets;

					if(targetTeam)
					{
						pGameRules->GetTeamPlayers(targetTeam, targets);
					}
					else
					{
						pGameRules->GetPlayers(targets);
					}

					CGameRules::TPlayers::const_iterator iter = targets.begin();
					CGameRules::TPlayers::const_iterator end = targets.end();
					while(iter != end)
					{
						AddEntity(eRadarDataType_Enemy, *iter, showDuration, false);

						++iter;
					}
				}
				break;
			case eHUDEvent_OnRefreshSquadInfo:
				{
					RescanActors();
				}
				break;
			}
		}// end if multiplayer
		break;
	}// end switch
}

void CHUD_Radar::SetVisible( const bool show )
{
	bool showMe=show;
	ERadarType radarType = (ERadarType) g_pGame->GetHUD()->GetCVars()->hud_radarTypeMP;
	if (radarType == eRT_Off)
	{
		showMe=false;
	}

// 	if(m_hudStyle==eHUDStyle_Alien)
// 	{
// 		showMe=false;
// 	}

	// will need to add this back in when other assets are added
	//inherited::SetVisible(showMe);

	SetVisible( showMe, m_visorEnabled || m_forceZoomedInRadar);
}

void CHUD_Radar::SetVisible( const bool show, const bool isTacticalMode )
{
	if(!m_isMenuRadar)
	{
		GetAsset("radar")->SetVisible(show && !isTacticalMode);
		GetAsset("radar_tac")->SetVisible(show && isTacticalMode);
		GetAsset("radar_flash")->SetVisible(show);
	}
}

void CHUD_Radar::LoadOnDemandAssetData(const char* szAssetName, IHUDAsset* pAsset)
{
	CHUDObject::LoadOnDemandAssetData(szAssetName, pAsset); // Calls Init

	// Reassign flash data to active elements
	const size_t numActiveDataToSet = MIN(m_activeData.size(), k_maxFlashIconsSupported);
	for (size_t i = 0; i < numActiveDataToSet; i++)
	{
		CHUD_RadarIcon* pEntry = m_activeData[i];
		CRY_ASSERT(pEntry != NULL);

		CHUD_RadarIcon::SFlashData* pFlashData = GetNextFreeFlashData();
		CRY_ASSERT(pFlashData != NULL);
		bool bResult = pEntry->SetFlashData(pFlashData);
		if (!bResult)
		{
			return;
		}
	}
}

void CHUD_Radar::UnloadOnDemandAssetData(const char* szAssetName, IHUDAsset* pAsset)
{
	// Free flash data from active element
	TRadarData::iterator iter = m_activeData.begin();
	const TRadarData::const_iterator iterEnd = m_activeData.end();
	for(; iter != iterEnd; ++iter)
	{
		CHUD_RadarIcon* pEntry = *iter;
		CRY_ASSERT(pEntry != NULL);
		if (pEntry->GetFlashData() != NULL)
		{
			pEntry->SetFlashData(NULL);
		}
	}

	PreDeleteRadarData(false);
}

bool CHUD_Radar::ShouldBeAddedOnRadar(const EntityId entity, const bool noEnemies, const bool onlyHuman /*= false*/, const bool spotted /*= false*/, const bool shooting /*= false*/, const bool exploding /*= false*/, const bool allowVehicles /*false*/)
{
	if(gEnv->bMultiplayer)
	{
		return true;
	}
	else
	{
		IGameFramework* pGameFramework = gEnv->pGame->GetIGameFramework();
		IActor* pActor = pGameFramework->GetIActorSystem()->GetActor(entity);
		if(!pActor)
		{
			if(spotted)
			{
				IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(entity);
				if (pVehicle != NULL && allowVehicles)
				{
					return pVehicle->GetEntity()->HasAI();
				}
				return !onlyHuman;
			}

			if(IEntity* pEntity = gEnv->pEntitySystem->GetEntity(entity))
			{
				if(pEntity->GetClass() == sAmmoCrateClass)
					return true;
			}
			if(IItem* pItem = pGameFramework->GetIItemSystem()->GetItem(entity))
			{
				if(IWeapon *pWeapon = pItem->GetIWeapon())
				{
					return true;
				}
			}
			return !onlyHuman;
		}
		else if (pActor->IsDead())
		{
			return false;
		}

		if(pActor->GetEntity()->GetClass()==sStalkerClass)
		{
			return false;
		}



		if(IsFriendlyToClient(entity))
		{
			return true;
		}

		if(noEnemies)
		{
			return false;
		}

		return true;
	}
}



void CHUD_Radar::AddEntity(const ERadarDataType dataType, const EntityId id, const float temporary, const bool firing, const bool teamRadar, const EGameRulesMissionObjectives objectiveType/*=EGRMO_Unknown*/, const bool forceNoUpdatingPos /*=false*/)
{
  PrefetchLine(&m_entries[0], 0);

  IGameFramework* pGameFramework = gEnv->pGame->GetIGameFramework();

	// Reached here so successful adding or changing data
	IActor* pClientActor = pGameFramework->GetClientActor();
	CPlayer* pClientPlayer = static_cast<CPlayer* >(pClientActor);
	if(!pClientPlayer)
	{
		// trying to add the entity too early, wait for the rescan actors hud event (eHUDEvent_RescanActors)
		return;
	}

	const bool friendly = IsFriendlyToClient(id,pClientPlayer);
	if (!friendly && firing)
	{
		ChangeHudFeedback(eRFB_EnemyShooting);
	}
	else if (!friendly)
	{
		ChangeHudFeedback(eRFB_EnemyAdded);
	}

	// Check to see if the entity is already being tracked.
	CHUD_RadarIcon* pAssociatedData = NULL;
	TRadarData::iterator iter = m_allData.begin();
	const TRadarData::const_iterator iterEnd = m_allData.end();
	for(; iter != iterEnd; ++iter)
	{
		CHUD_RadarIcon* pEntry = *iter;
		CRY_ASSERT(pEntry != NULL);

		if(pEntry->m_entityId == id)
		{
			pAssociatedData = pEntry;
			break;
		}
	}

	if (pAssociatedData != NULL)
	{
		//if we are re-adding the same entity just make sure it's got the correct icon
		//(eg re-adding for change teams for local client wasn't initialized yet so rescanning all actors)

		EGameRulesMissionObjectives newObjectiveType = objectiveType;
		if( objectiveType==EGRMO_Unknown )
		{
			newObjectiveType = pAssociatedData->m_objectiveType;
		}

		SetupEntity(pAssociatedData, id, temporary, firing, friendly, teamRadar, newObjectiveType, false, forceNoUpdatingPos);

		return;
	}

	bool bLogError = false;
	pAssociatedData = AddRadarData(dataType);
	if (pAssociatedData == NULL)
	{
		if (dataType <= RADAR_HIGHPRIORITY_START) // Only need a warning for high priority items, as this should never happen
		{
			CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CHUD_Radar::AddEntity: Radar data full, failed to add high priority item");
		}	
		return;
	}
	else
	{
		if (dataType <= RADAR_HIGHPRIORITY_START && !pAssociatedData->GetFlashData())
		{
			CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CHUD_Radar::AddEntity: Added radar data, but won't see high priority item until other items disappear, # icons must be increased if see this");
		}
	}

	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(id);
	if(pEntity != NULL && pEntity->GetClass() != sHologramClass)
	{
		SetupEntity(pAssociatedData, id, temporary, firing, friendly, teamRadar, objectiveType);
		if(pClientActor && pClientActor->IsPlayer())
		{
			IActorSystem* pActorSystem = pGameFramework->GetIActorSystem();
			SetRadarIconVisiblity(pAssociatedData, pEntity, pClientActor, pActorSystem);
		}				

		bool playSound=true;
		if (dataType == eRadarDataType_LocalPlayer)
		{
			playSound=false; //don't notify the player of it's own appearance
		}
		if (dataType == eRadarDataType_Objective)
		{
			playSound=false; // mp modes change objective icons a lot, don't play annoying noises when we do so
		}

		//if(playSound)	
		//{
		//	m_enemyAddedSound.Play();	//play this only when added for the first time.
		//}
	}

	CRY_ASSERT_MESSAGE(pEntity, "[HUD]HUD_Radar; Failed to add a null entity to the radar.");
}	



void CHUD_Radar::RemoveEntity(EntityId id)
{
	EntityId clientActorId = gEnv->pGame->GetIGameFramework()->GetClientActorId();

	CHUD_RadarIcon* pFoundEntry = NULL;
	bool bActualEnemyRemoved = false;

	TRadarData::iterator iter = m_allData.begin();
	TRadarData::iterator iterEnd = m_allData.end();
	for(; iter != iterEnd; ++iter)
		{
		CHUD_RadarIcon* pEntry = *iter;
		CRY_ASSERT(pEntry != NULL);

		if (pEntry->m_entityId == id)
		{
			if (!pEntry->m_bFriendlyToClient)
			{
				bActualEnemyRemoved = true;
				}
			RemoveRadarData(pEntry);
			break;
		}
	}

	if(bActualEnemyRemoved)
	{
		// Check if any enemies remain
		if (GetNumEnemiesData() == 0)
		{
		// No known enemies on radar, reset.
		ChangeHudFeedback(eRFB_AllEnemysGone);
	}
}
}



CHUD_RadarIcon* CHUD_Radar::AddRadarData(ERadarDataType dataType)
{
	CHUD_RadarIcon* pAddedRadarData = NULL;

	size_t numAllData = m_allData.size();
	if (numAllData < k_maxFlashIconsSupported) // Have free data and icon
	{
		pAddedRadarData = GetNextFreeRadarData();
		CRY_ASSERT(pAddedRadarData != NULL);

		CHUD_RadarIcon::SFlashData* pFlashData = GetNextFreeFlashData();
		CRY_ASSERT(pFlashData != NULL);
		bool bResult = pAddedRadarData->SetFlashData(pFlashData);
		if (!bResult)
		{
			return NULL;
	}

		m_activeData.push_back(pAddedRadarData);
		m_allData.push_back(pAddedRadarData);
}
	else if (numAllData < k_maxRadarDataSupported) // Free data but no free icons, this newer icon must try to substitute another icon
	{
		pAddedRadarData = GetNextFreeRadarData();
		CRY_ASSERT(pAddedRadarData != NULL);

		CHUD_RadarIcon* pSubstituteRadarData = GetLowestPriorityDataWithIcon();
		CRY_ASSERT(pSubstituteRadarData != NULL);
		if (pSubstituteRadarData == NULL)
		{
			CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CHUD_Radar::AddRadarData: Somehow no data has icons");
			return NULL;
		}

		ERadarDataType substituteDataType = pSubstituteRadarData->GetDataType();
		if (substituteDataType <= RADAR_HIGHPRIORITY_START || substituteDataType < dataType) // Allow substituting only if not high priority and not greater priority
{
			m_storedData.push_back(pAddedRadarData);
		}
		else
		{

			CHUD_RadarIcon::SFlashData* pFlashData = pSubstituteRadarData->GetFlashData();
			CRY_ASSERT(pFlashData != NULL);
			TRadarData::iterator iter = std::find(m_activeData.begin(), m_activeData.end(), pSubstituteRadarData);
			CRY_ASSERT(iter != m_activeData.end());
			if (iter == m_activeData.end())
				return NULL;
			m_activeData.erase(iter);
			m_storedData.push_back(pSubstituteRadarData);
			pSubstituteRadarData->SetFlashData(NULL);

			pAddedRadarData->SetFlashData(pFlashData);
			m_activeData.push_back(pAddedRadarData);
		}

		m_allData.push_back(pAddedRadarData);
	}
	else // Data is maxxed out too, substitute if have lower priority items can get rid of
	{
		CHUD_RadarIcon* pSubstituteRadarData = GetLowestPriorityDataWithIcon(); // Getting with icon is ideal, but not neccessary
		CRY_ASSERT(pSubstituteRadarData != NULL);
		if (pSubstituteRadarData == NULL)
		{
				return NULL;
		}

		ERadarDataType substituteDataType = pSubstituteRadarData->GetDataType();
		if (substituteDataType <= RADAR_HIGHPRIORITY_START || substituteDataType < dataType) // Don't want to eliminate high priority items
		{
			pSubstituteRadarData = GetLowestPriorityData(); // Try without icon
			if (pSubstituteRadarData == NULL)
	{
				return NULL;
			}
		}

		if (substituteDataType <= RADAR_HIGHPRIORITY_START || substituteDataType < dataType) // Can't substitute
		{
			return NULL;
		}
    
		CHUD_RadarIcon::SFlashData* pFlashData = pSubstituteRadarData->GetFlashData();
		pSubstituteRadarData->Clear();
		if (pFlashData != NULL)
    {
			pSubstituteRadarData->SetFlashData(pFlashData);
		}

		pAddedRadarData = pSubstituteRadarData;
	}

	pAddedRadarData->SetCurrentlyUtilized(true);
	pAddedRadarData->SetDataType(dataType);
	return pAddedRadarData;
		}



void CHUD_Radar::RemoveAllRadarData()
		{
	TRadarData::iterator iter = m_allData.begin();
	TRadarData::iterator iterEnd = m_allData.end();
	for(; iter != iterEnd; ++iter)
			{
		CHUD_RadarIcon* pEntry = *iter;
		CRY_ASSERT(pEntry != NULL);
				
		pEntry->Clear();
				}
	m_allData.clear();
	m_activeData.clear();
	m_storedData.clear();

	m_pClientEntry = NULL;
			}


void CHUD_Radar::RemoveScheduledEntities()
{
	if(m_scheduledRemoveData.size() > 0)
	{
		EntityId clientActorId = gEnv->pGame->GetIGameFramework()->GetClientActorId();

		bool bActualEnemyRemoved = false;

		TRadarData::iterator iter = m_scheduledRemoveData.begin();
		TRadarData::iterator iterEnd = m_scheduledRemoveData.end();
		for(; iter != iterEnd; ++iter)
		{
			CHUD_RadarIcon* pEntry = *iter;
			const bool friendly = pEntry->m_bFriendlyToClient;

			if(!friendly)
			{
				bActualEnemyRemoved = true;
			}

			const bool bResult = RemoveRadarData(pEntry);
			if (!bResult)
			{
				CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CHUD_Radar::RemoveScheduledEntities: Failed to remove radar data");
			}
		}
		m_scheduledRemoveData.clear();

		if(bActualEnemyRemoved)
		{
			// Check if any enemies remain
			if (GetNumEnemiesData() == 0)
			{
				// No known enemies on radar, reset.
				ChangeHudFeedback(eRFB_AllEnemysGone);
			}
		}
	}
}

void CHUD_Radar::SwitchTeam(EntityId id)
{
	CRY_ASSERT(id == gEnv->pGame->GetIGameFramework()->GetClientActorId());

	TRadarData::iterator iter = m_allData.begin();
	TRadarData::iterator iterEnd = m_allData.end();
	for(; iter != iterEnd; ++iter)
	{
		CHUD_RadarIcon* pEntry = *iter;
		if( pEntry->m_objectiveType == EGRMO_Unknown ) // we don't need to update for mp-objective entities, the mp objective system should handle this - if it doesn't then a lot of other things will be broken.
		{
			IEntity* pEntity = gEnv->pEntitySystem->GetEntity(pEntry->m_entityId);
			if(pEntity)
			{
				SetupEntity(pEntry, pEntry->m_entityId, 0.0f, false, IsFriendlyToClient(pEntry->m_entityId), false, pEntry->m_objectiveType);
			}	
		}
	}
}



void CHUD_Radar::SetupEntity(CHUD_RadarIcon* pEntry, const EntityId entityId, const float time, const bool firing, const bool friendly, const bool teamRadar, const EGameRulesMissionObjectives objectiveType, const bool exploding, const bool forceNoUpdatingPos /*=false*/)
{
	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(entityId);
	if(!pEntity)
	{
		CRY_ASSERT_MESSAGE(false, "[HUD]HUD_Radar: SetupEntity failed because of invalid Entity.");
		return;
	}

	//Clear any old flags from a previously use entry
	pEntry->m_flags = CHUD_RadarIcon::eRF_None;
	pEntry->m_tempIcon = CHUD_RadarIcon::eIcon_None;
	pEntry->m_objectiveType = objectiveType;
	pEntry->m_alpha = 100.0f;
	pEntry->m_bUsesEntity = true;
	pEntry->m_bFriendlyToClient = friendly;
	pEntry->m_entityId = entityId;
	pEntry->m_initialTimeVisible = -1.f;

	if(entityId == gEnv->pGame->GetIGameFramework()->GetClientActorId())
	{
		m_pClientEntry = pEntry;
		pEntry->m_icon = CHUD_RadarIcon::eIcon_LocalPlayer;
	}
	else
	{
		pEntry->m_icon = GetIconFromEntity(entityId, friendly, objectiveType);
	}
	
	if(ShouldHaveEdgeIcon(pEntry->m_icon, exploding))
	{
		pEntry->m_flags |= CHUD_RadarIcon::eRF_HasEdge;
	}


	if(ShouldHaveNoUpdatingPos(entityId, friendly, exploding, m_radarIsSweeping, objectiveType) || forceNoUpdatingPos)
	{
		pEntry->m_flags |= CHUD_RadarIcon::eRF_NoUpdatingPos;
		pEntry->m_noUpdatingPos = pEntity->GetWorldPos();
	}
	else
	{
		pEntry->m_flags &= ~CHUD_RadarIcon::eRF_NoUpdatingPos;
	}

	pEntry->m_dirty = CHUD_RadarIcon::eDF_All;
	
	if(!gEnv->bMultiplayer)
	{
		pEntry->m_flags |= CHUD_RadarIcon::eRF_HasAlertness;
	}

	if(!friendly)
	{
		if(!m_radarIsSweeping)
		{
			pEntry->m_timeVisible = time;
			pEntry->m_permanent = (time==0.0f) && !gEnv->bMultiplayer; //if we add entities with zero visible time, they should be always visible
			pEntry->m_initialTimeVisible = (time != 0.f) ? time : -1.f;
			pEntry->m_flags |= CHUD_RadarIcon::eRF_HasAlpha;
			pEntry->m_dirty |= CHUD_RadarIcon::eDF_Alpha;
		}
	}
	else if(!gEnv->bMultiplayer)
	{
		pEntry->m_permanent = true;
	}

	if(firing)
	{
		pEntry->m_dirty |= CHUD_RadarIcon::eDF_Firing;
	}	

	// Handle exploding items
	if (exploding)
	{
		pEntry->m_icon = CHUD_RadarIcon::eIcon_EMPTY1;
		pEntry->m_flags |= CHUD_RadarIcon::eRF_NoRot;
		pEntry->m_dirty = CHUD_RadarIcon::eDF_All;
		pEntry->m_bUsesEntity = false;
		pEntry->m_entityId = 0;
	}
}



CHUD_RadarIcon::EIcon CHUD_Radar::GetIconFromEntity(EntityId id, const bool friendly, const EGameRulesMissionObjectives objectiveType )
{
	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(id);
	if(!pEntity)
		return CHUD_RadarIcon::eIcon_None;

	if( objectiveType != EGRMO_Unknown )
	{
		const SMissionObjectiveType& iconData = CUIMissionObjectives::GetIconInfo( objectiveType );
		const int iconFrame = iconData.m_flashFrameForRadarIcon;
		const CHUD_RadarIcon::EIcon retIcon = static_cast<CHUD_RadarIcon::EIcon>( iconFrame );

		return retIcon;
	}
	else
	{
		IEntityClass* pEntityClass = pEntity->GetClass();
		if ((pEntityClass == sAmmoCrateClass) || (pEntityClass == sAmmoCrateMPClass))
		{
			return CHUD_RadarIcon::eIcon_Ammo;
		}
		else if(IItem* pItem = g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(id))
		{
			if(pItem->GetIWeapon())
			{
				return CHUD_RadarIcon::eIcon_Weapon;
			}
		}
		else if(pEntityClass == sPlayerClass || pEntityClass == sDummyPlayerClass || !gEnv->bMultiplayer)
		{
			if(friendly)
			{
				bool isSquadMember = false;
				CGameLobby* pLobby = g_pGame->GetGameLobby();
				if(pLobby)
				{
					CSquadManager* pSM = g_pGame->GetSquadManager();
					if(pSM)
					{
						IActor* pActor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(id);
						if(pActor)
						{
							uint16 channelId = pActor->GetChannelId();
							CryUserID userId = pLobby->GetUserIDFromChannelID(channelId);
							isSquadMember = pSM->IsSquadMateByUserId( userId );
						}
					}
				}

				if(!isSquadMember || !gEnv->bMultiplayer)
				{
					return CHUD_RadarIcon::eIcon_FriendlyArrow;
				}
				else
				{
					return CHUD_RadarIcon::eIcon_FriendlySquadArrow;
				}
			}
			else
			{
				if(gEnv->bMultiplayer)
				{
					const IActor* pClientActor = g_pGame->GetIGameFramework()->GetClientActor();
					if(pClientActor && static_cast<const CPlayer*>(pClientActor)->IsPerkActive(ePerk_Scout))
					{
						return CHUD_RadarIcon::eIcon_EnemyArrow;
					}

					return CHUD_RadarIcon::eIcon_EnemyNoArrow;
				}
				else
				{
          ChangeHudFeedback(eRFB_EnemyAdded);

					if (pEntityClass != sDroneClass)
					{
						return CHUD_RadarIcon::eIcon_EnemyArrow;
					}
					else
					{
						return CHUD_RadarIcon::eIcon_Drone;
					}
					
				}
			}
		}
		else if(pEntityClass == sAlienGunshipClass)
		{
			CGameRules* pGameRules = g_pGame->GetGameRules();
			CAlienGunshipManager* pGunshipManager = pGameRules->GetAlienGunshipManager();

			if(pGunshipManager)
			{
				EntityId gunshipOwnerId = pGunshipManager->GetGunshipOwner();
				CRY_ASSERT(gunshipOwnerId != 0);
				if(IsFriendlyToClient(gunshipOwnerId))
				{
					return CHUD_RadarIcon::eIcon_FriendlyAlienGunship;
				}
				else
				{
					return CHUD_RadarIcon::eIcon_EnemyAlienGunship;
				}
			}
		}
		else if(pEntityClass == sControllablePingerClass)
		{
			if(friendly)
			{
				return CHUD_RadarIcon::eIcon_PingerFriendly;
			}
			else
			{
				return CHUD_RadarIcon::eIcon_PingerEnemy;
			}
		}
		else if(pEntityClass == sVTOLClass)
		{
			return CHUD_RadarIcon::eIcon_VTOL;
		}

		GameWarning("[HUD]HUD_Radar: Failed to find suitable radar Icon for %s of class %s",pEntity->GetName(),  pEntityClass->GetName());
	}

	return CHUD_RadarIcon::eIcon_None;
}



bool CHUD_Radar::ShouldAppearOnRadar(CHUD_RadarIcon* pEntry, IActor* pActor)
{
	const bool notSpectating = pActor->GetSpectatorMode() == CPlayer::eASM_None;
	if(notSpectating)
	{
		return !pActor->IsDead();
	}

	return false;
}

void CHUD_Radar::UpdateEntityStats(CHUD_RadarIcon* pEntry, IEntity* pEntity)
{
	Vec3 vPos( pEntry->m_posX, pEntry->m_posY, 0.0f );
	Vec3 vDir;
	float height;

	CRY_TODO(29,7,2010,"Redesign whole class when have time to avoid SP/MP, and has/doesnt have entity checks");
	if (pEntry->m_bUsesEntity)
	{

		const bool isObjective = (pEntry->m_objectiveType!=EGRMO_Unknown);
		if( !isObjective )
		{
				vPos = pEntity->GetWorldPos();
		}
		else
		{
			// is objective, do staggered update if needed.
			const SMissionObjectiveType& iconData = CUIMissionObjectives::GetIconInfo( pEntry->m_objectiveType );

			const bool staggeredUpdates = (iconData.m_staggerTime>0.0f);

			// this will always be 0 if doing staggered updates.
			if( !staggeredUpdates )
			{
				vPos = pEntity->GetWorldPos();
			}
			else if(pEntry->m_timeUntilPosUpdate <= 0.0f)
			{
				pEntry->m_timeUntilPosUpdate = iconData.m_staggerTime;
				pEntry->m_noUpdatingPos = pEntity->GetWorldPos();
			}
			else if( staggeredUpdates )
			{
				pEntry->m_alpha = pEntry->m_timeUntilPosUpdate * __fres(iconData.m_staggerTime) * 100.0f;
			}
		}

		if(pEntry->m_flags & CHUD_RadarIcon::eRF_NoUpdatingPos)
		{
			if (!g_pGameCVars->g_mpAllSeeingRadar && !g_pGameCVars->g_mpAllSeeingRadarSv)
			{
				vPos = pEntry->m_noUpdatingPos;
			}
		}

		height = vPos.z;

		const bool isWalkerVehicle = pEntry->m_icon >= CHUD_RadarIcon::eIcon_PingerFriendly && pEntry->m_icon <= CHUD_RadarIcon::eIcon_PingerEnemy1;

		if (m_useMenuMap && m_mapHandler)
		{
			Vec2 outPos(0.f, 0.f);
			m_mapHandler->ConvertToRelativePosition(vPos, outPos);

			vPos.x = outPos.x;
			vPos.y = outPos.y;
			vPos.z = 1.f;

			vPos *= m_mapHandler->GetMapScale();

			if(!isWalkerVehicle)
			{
				vDir = pEntity->GetForwardDir();
				if (pEntity->GetClass() == sTurretClass)
				{
					CTurret* pTurret = TurretHelpers::FindTurret( pEntity->GetId() );
					if (pTurret)
					{
						vDir = pTurret->CalculateRadarForwardWorldDirection();
					}
				}
			}
			else if(IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(pEntry->m_entityId))
			{
				CRY_ASSERT(pVehicle->GetMovement()->GetMovementType() == IVehicleMovement::eVMT_Walker);
				vDir = static_cast<CVehicleMovementWalker*>(pVehicle->GetMovement())->GetLookDirection();
			}
		}
		else
		{
			vPos.z		= 1.f; // to be able to use the trick of 3x3 matrix as 2d
			vPos			= m_worldTranslationMat.TransformVector( vPos );

			if(!isWalkerVehicle)
			{
				vDir = m_worldRotationMat.TransformVector( pEntity->GetForwardDir() );
				if (pEntity->GetClass() == sTurretClass)
				{
					CTurret* pTurret = TurretHelpers::FindTurret( pEntity->GetId() );
					if (pTurret)
					{
						vDir = m_worldRotationMat.TransformVector( pTurret->CalculateRadarForwardWorldDirection() );
					}
				}
			}
			else if(IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(pEntry->m_entityId))
			{
				CRY_ASSERT(pVehicle->GetMovement()->GetMovementType() == IVehicleMovement::eVMT_Walker);
				vDir = m_worldRotationMat.TransformVector( static_cast<CVehicleMovementWalker*>(pVehicle->GetMovement())->GetLookDirection() );
			}
		}

		if(!gEnv->bMultiplayer)
		{
			if (CGameAISystem* gameAISystem = g_pGame->GetGameAISystem())
			{
				const CAIAwarenessToPlayerHelper::VisorIconColor visorIconColor = gameAISystem->GetAIAwarenessToPlayerHelper().GetMarkerColorForAgent(pEntry->m_entityId);

				if (visorIconColor == CAIAwarenessToPlayerHelper::Red && pEntry->m_alertnessValue!=2)
				{
					pEntry->m_alertnessValue = 2;
					pEntry->m_dirty |= CHUD_RadarIcon::eDF_Alertness;
				}
				else if (visorIconColor == CAIAwarenessToPlayerHelper::Orange && pEntry->m_alertnessValue!=1)
				{
					pEntry->m_alertnessValue = 1;
					pEntry->m_dirty |= CHUD_RadarIcon::eDF_Alertness;
				}
				else if (visorIconColor == CAIAwarenessToPlayerHelper::Green && pEntry->m_alertnessValue!=0)
				{
					pEntry->m_alertnessValue = 0;
					pEntry->m_dirty |= CHUD_RadarIcon::eDF_Alertness;
				}
			}
		}
	}
	else // Doesnt use entity
	{
		vPos = pEntry->m_noUpdatingPos;
		height = vPos.z;

		vPos.z		= 1.f; // to be able to use the trick of 3x3 matrix as 2d
		vPos			= m_worldTranslationMat.TransformVector( vPos );

		vDir = m_worldRotationMat.TransformVector(Vec3(0.0f,1.0f,0.0f));
	}

	vDir.z = 0;
	vDir.normalize();

	const float posX = vPos.x;
	if (fabs(pEntry->m_posX - posX) >= FLT_EPSILON)
	{
		pEntry->m_posX = posX;
		pEntry->m_dirty |= CHUD_RadarIcon::eDF_PosX;
	}

	const float posY = vPos.y;
	if(fabs(pEntry->m_posY - posY) >= FLT_EPSILON)
	{
		pEntry->m_posY = posY;
		pEntry->m_dirty |= CHUD_RadarIcon::eDF_PosY;
	}

	if(pEntry->m_flags & CHUD_RadarIcon::eRF_HasAlpha)
	{
		float alpha=100.0f;

		if (!g_pGameCVars->g_mpAllSeeingRadarSv && !g_pGameCVars->g_mpAllSeeingRadar)
		{
			if (pEntry->m_initialTimeVisible == -1.0f)
			{
				// Do nothing, full opacity
			}
			else if (pEntry->m_timeVisible > 0.0f)
			{
				float totalTime = (float)__fsel(pEntry->m_initialTimeVisible, pEntry->m_initialTimeVisible, g_pGame->GetHUD()->GetCVars()->hud_radarOnShootTimeOnRadar);
				alpha = clamp_tpl((pEntry->m_timeVisible * __fres(totalTime)), 0.0f, 1.0f) * 100.0f;
			}
			else if(pEntry->m_permanent)
			{
				alpha = 100.0f;
			}
			else
			{
				alpha = 0.f;
			}
		}


		if(alpha != pEntry->m_alpha)
		{
			pEntry->m_alpha = alpha;
			pEntry->m_dirty |= CHUD_RadarIcon::eDF_Alpha;
		}
	}

	CHUD_RadarIcon::EHeightDisplay heightDisplay = CHUD_RadarIcon::eHD_Even;
	const float diff = height - m_clientHeight;
	if(diff > 2.0f)
	{
		heightDisplay = CHUD_RadarIcon::eHD_Above;
	}
	else if(diff < -2.0f)
	{
		heightDisplay = CHUD_RadarIcon::eHD_Below;
	}
	
	if(heightDisplay != pEntry->m_heightDisplay)
	{
		pEntry->m_heightDisplay = heightDisplay;
		pEntry->m_dirty |= CHUD_RadarIcon::eDF_Height;
	}

	if(!(pEntry->m_flags & CHUD_RadarIcon::eRF_NoRot))
	{
		float rot = 180.0f + RAD2DEG(atan2f( -vDir.x, vDir.y ));

		if (m_useMenuMap)
			rot = RAD2DEG(atan2f( vDir.x, vDir.y ));

		if(pEntry->m_rotation != rot)
		{
			pEntry->m_rotation = rot;
			pEntry->m_dirty |= CHUD_RadarIcon::eDF_Rot;
		}
	}
	
	UpdateEdgeEntity(pEntry);
}

//if an entity is off the radar they show up as an edge entity (changed into an arrow and clamped to edge)
void CHUD_Radar::UpdateEdgeEntity(CHUD_RadarIcon* pEntry)
{
	//currently only enemies have edge entities (grunt_mp <-> grunt)
	if (m_useMenuMap)
	{
		if(pEntry->m_flags & CHUD_RadarIcon::eRF_Edge)
		{
			//change back to a circle icon
			pEntry->m_tempIcon = CHUD_RadarIcon::eIcon_None;
			pEntry->m_dirty |= CHUD_RadarIcon::eDF_Icon;
			pEntry->m_flags &= ~CHUD_RadarIcon::eRF_Edge;
		}
	}
	else if(m_pClientEntry && (pEntry->m_flags & CHUD_RadarIcon::eRF_HasEdge))	//don't do this in the map mode as not centered to player
	{
		Vec2 entryPos(pEntry->m_posX, pEntry->m_posY);
		Vec2 mapCenter(0,0);
	
		//need to check all side intersections to determine projected intersected position
		bool sideIntersectionDetected = false;
		Vec2 intersectedPos;
		int pointA, pointB;
		const int numSides = (m_edgeData.size() - 1);
		for (pointA = 0, pointB = 1; pointB <= numSides; ++pointA, ++pointB)
		{
			sideIntersectionDetected = CHUDUtils::IsLineIntersectsFromOutside(m_edgeData[pointA], m_edgeData[pointB], entryPos, mapCenter, intersectedPos);
			if (sideIntersectionDetected == true)
			{
				if(fabs(pEntry->m_posX - intersectedPos.x) >= FLT_EPSILON) //dont update if already updated
				{
					pEntry->m_posX = intersectedPos.x;
					pEntry->m_dirty |= CHUD_RadarIcon::eDF_PosX;
				}

				if(fabs(pEntry->m_posY - intersectedPos.y) >= FLT_EPSILON) //dont update if already updated
				{
					pEntry->m_posY = intersectedPos.y;
					pEntry->m_dirty |= CHUD_RadarIcon::eDF_PosY;
				}

				//change the icon to an arrow
				if(!(pEntry->m_flags & CHUD_RadarIcon::eRF_Edge))
				{
					assert( (CHUD_RadarIcon::eIcon_None < pEntry->m_icon) && (pEntry->m_icon < CHUD_RadarIcon::eIcon_End) );
					assert( (CHUD_RadarIcon::eIcon_None < (pEntry->m_icon+1) ) && ( (pEntry->m_tempIcon+1) < CHUD_RadarIcon::eIcon_End) );
					pEntry->m_tempIcon = ( pEntry->m_icon+1 < CHUD_RadarIcon::eIcon_End ) ? (CHUD_RadarIcon::EIcon)((int)pEntry->m_icon + 1) : pEntry->m_icon; //following frame should always be the "edged" frame
					pEntry->m_dirty |= CHUD_RadarIcon::eDF_Icon;
					pEntry->m_flags |= CHUD_RadarIcon::eRF_Edge;
				}

				if(!gEnv->bMultiplayer || !(pEntry->m_flags & CHUD_RadarIcon::eRF_NoRot))
				{
					//set direction to pointing away from player
					const float rotation = RAD2DEG(atan2(pEntry->m_posX - m_pClientEntry->m_posX, m_pClientEntry->m_posY - pEntry->m_posY));
					if(fabs(pEntry->m_rotation - rotation) >= FLT_EPSILON)
					{
						pEntry->m_rotation = rotation;
						pEntry->m_dirty |= CHUD_RadarIcon::eDF_Rot;
					}
				}
				break;
			}
		}

		if (sideIntersectionDetected == false)
		{
			if(pEntry->m_flags & CHUD_RadarIcon::eRF_Edge)
			{
				//change back to a circle icon
				pEntry->m_tempIcon = CHUD_RadarIcon::eIcon_None;
				pEntry->m_dirty |= CHUD_RadarIcon::eDF_Icon | CHUD_RadarIcon::eDF_ResetObjRot;
				pEntry->m_flags &= ~CHUD_RadarIcon::eRF_Edge;
				if(pEntry->m_flags & CHUD_RadarIcon::eRF_NoRot)
				{
					pEntry->m_rotation = 0.0f;
					pEntry->m_dirty |= CHUD_RadarIcon::eDF_Rot;
				}
			}
		}
	}
}


void CHUD_Radar::RescanActors(const bool updatingTeamRadar)
{
	if(!g_pGame->GetClientActorId())
		return;

	if(gEnv->bMultiplayer)
	{

		IActorIteratorPtr pIter = g_pGame->GetIGameFramework()->GetIActorSystem()->CreateActorIterator();
		while (IActor *pActor = pIter->Next())
		{
			EntityId id = pActor->GetEntityId();

			if(!ShouldBeAddedOnRadar(id, true))
				continue;

			AddEntity(GetRadarDataType(id), id, 0.0f, false, updatingTeamRadar);
		}
	}

	CHUDMissionObjectiveSystem* pMOSystem = g_pGame->GetMOSystem();
	if (pMOSystem)
	{
		const std::vector<CHUDMissionObjective> &objectives = pMOSystem->GetObjectives();
		const int size = objectives.size();
		for(int i = 0; i < size; ++i)
		{
			const CHUDMissionObjective &obj = objectives[i];

			if(obj.GetStatus() != CHUDMissionObjective::ACTIVATED)
				continue;

			AddEntity(eRadarDataType_Objective, obj.GetTrackedEntity(), 0.0f, false);
		}
	}
}
//////////////////////////////////////////////////////////////////////////
void CHUD_Radar::ChangeHudFeedback(ERadarFeedback feedback)
{
	if (gEnv->bMultiplayer)
	{
		return;
	}

	switch (feedback)
	{
		case eRFB_EnemyAdded:
		{
			/*if(m_currentRadarFeedback!=feedback)
			{
				m_enemyStateSound.Play();
			}*/
			m_currentRadarFeedback = feedback;
		}
		break;
		case eRFB_EnemyShooting:
		{
		}
		break;
		case eRFB_AllEnemysGone:
		{
			if(m_clearStage)
			{
				m_clearStage->GotoAndPlay(2);
			}
			m_currentRadarFeedback = feedback;
		}
		break;
	}

}

//////////////////////////////////////////////////////////////////////////
void CHUD_Radar::SetRadarSweeping(const bool isActive)
{
	m_radarIsSweeping = isActive;
	if (m_radar)
	{
		if(isActive)
		{
			m_radarSweep = -1.0f;
			m_radar->SetVariable("Root_Radar.Radar_Sweep._alpha", 100.0f);
		}
		else
		{
			m_radar->SetVariable("Root_Radar.Radar_Sweep._alpha", 0.0f);
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CHUD_Radar::UpdateRadarSweeping(const float frameTime)
{
	if(m_radarIsSweeping)
	{
		if(m_radar)
		{
			m_radar->SetVariable("Root_Radar.Radar_Sweep._x", GetRadarSweepPosition());
		}

		m_radarSweep += frameTime * g_pGame->GetHUD()->GetCVars()->hud_radarSweepSpeed;
		if(m_radarSweep > 1.0f)
		{
			m_radarSweep= -1.0f;
			if(m_radar)
			{
				CAudioSignalPlayer::JustPlay(m_radarSweepSignal);
			}
			if(m_radarSweepCount>0 && --m_radarSweepCount==0)
			{
				UpdateRadarActivation();
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
const float CHUD_Radar::GetRadarSweepPosition() const
{
	CRY_ASSERT(m_radarSweep >= -1.0f && m_radarSweep <= 1.0f);
	const float sweepRange = RADAR_SWEEP_RIGHT_EDGE - RADAR_SWEEP_LEFT_EDGE;
	const float sweepFraction = ((m_radarSweep + 1.0f) * 0.5f);
	CRY_ASSERT(sweepFraction >= 0.0f && sweepFraction <= 1.0f);
	return RADAR_SWEEP_LEFT_EDGE + (sweepRange * sweepFraction);
}

//////////////////////////////////////////////////////////////////////////
void CHUD_Radar::ShowSoundWaveFromActivity(const EntityId id, const bool bExploding)
{
	if (gEnv->bMultiplayer || m_isMenuRadar)
		return;

	CHUD_RadarIcon* pCorrespondingRadarIcon = GetCorrespondingRadarIcon(id);
	if (bExploding == false)
	{
		// It is assumed this is called after entity is added so a radar icon should exist unless adding was rejected
		if (pCorrespondingRadarIcon == NULL)
			return;
	}
	else if (pCorrespondingRadarIcon == NULL)
		{
		// Need to set up a temporary icon at the position since used for grenades where entity is gone shortly after
		pCorrespondingRadarIcon = AddRadarData(eRadarDataType_GrenadeExplosion);
		if (!pCorrespondingRadarIcon) // Grenade explosion has a low priority so is ok if can't be added (But should rarely ever happen
			return;

		SetupEntity(pCorrespondingRadarIcon, id, RADAR_SOUNDICON_ANIMLENGTH, false, false, false, EGRMO_Unknown, true); // Using RADAR_SOUNDICON_ANIMLENGTH so will disappear after anim
	}
	
	// It's possible don't have flash data if have too many items showing, just ignore since doesn't make sense to show brief soundwave delayed
	CHUD_RadarIcon::SFlashData* pFlashData = pCorrespondingRadarIcon->GetFlashData();
	if (!pFlashData)
		return;

	IFlashVariableObject* pSoundIcon = pFlashData->m_soundIcon; // Can't be NULL
	CRY_ASSERT(pSoundIcon != NULL);

	// Shooting can happen really fast, so dont want to keep restarting animation from same enemy
	// Current frame set to 1 means animation isn't playing
	SFlashVarValue val = SFlashVarValue::CreateUndefined();
	pSoundIcon->GetMember("_currentframe", val);

	if ((int)val.GetDouble() != 1)
		return;

	pSoundIcon->GotoAndPlay(2);
}



void CHUD_Radar::InitRadarData(const bool isMenu, IFlashPlayer* pPlayer, const char* pPath)
{
	// Init actual flash data
	for(int i=0; i<k_maxFlashIconsSupported; ++i)
	{
		m_flashData[i].Init(isMenu, pPlayer, pPath, i);
	}
}



void CHUD_Radar::UpdateRadarOffset(const bool isMenu)
{
	if(!m_radar)
	{
		return;
	}

	Vec2 innerOffset(0.0f, 0.0f);

	if(!isMenu)
	{
		IFlashVariableObject* pPlayer = NULL;
		HUD_FLASHVAROBJ_REG(m_radar, "Root_Radar.Player", pPlayer);

		SFlashDisplayInfo rdi;
		pPlayer->GetDisplayInfo(rdi);
		innerOffset.x = rdi.GetX();
		innerOffset.y = rdi.GetY();
		pPlayer->SetVisible(false);

		HUD_FLASHOBJ_SAFERELEASE(pPlayer);
	}

	for(int i=0; i<k_maxRadarDataSupported; ++i)
	{
		m_entries[i].m_offset = innerOffset;
	}
}



void CHUD_Radar::UpdateEdgeOffset()
{
	if(!m_radar)
	{
		return;
	}

	m_edgeData.clear();

	Vec2 maskPos(0,0);
	Vec2 playerPos(0,0);
	Vec2 mapCenter(0,0);

	IFlashVariableObject* pPlayer = NULL;
	HUD_FLASHVAROBJ_REG(m_radar, "Root_Radar.Player", pPlayer);
	IFlashVariableObject* pMask = NULL;
	HUD_FLASHVAROBJ_REG(m_radar, "Root_Radar.MaskAnim", pMask);

	SFlashDisplayInfo info;

	pPlayer->GetDisplayInfo(info);
	playerPos.set(info.GetX(), info.GetY());

	pMask->GetDisplayInfo(info);
	maskPos.set(info.GetX(), info.GetY());

	mapCenter = maskPos - playerPos;

	CryFixedStringT<16> helper;
	int index = 0;
	helper.Format("MaskHelper%d", index);
	IFlashVariableObject* pHelper = NULL;
	pMask->GetMember(helper.c_str(), pHelper);

	while(pHelper!=NULL && pHelper->IsDisplayObject())
	{
		SFlashDisplayInfo helperInfo;
		pHelper->GetDisplayInfo(helperInfo);
		m_edgeData.push_back(Vec2(mapCenter + Vec2(helperInfo.GetX(), helperInfo.GetY())));

		++index;
		helper.Format("MaskHelper%d", index);
		SAFE_RELEASE(pHelper);
		pMask->GetMember(helper.c_str(), pHelper);
	}

	if(m_edgeData.size())
	{
		m_edgeData.push_back(m_edgeData.front());
	}

	HUD_FLASHOBJ_SAFERELEASE(pPlayer);
	HUD_FLASHOBJ_SAFERELEASE(pMask);
}


void CHUD_Radar::PreDeleteRadarData(const bool isMenu)
{
	if(!m_isMenuRadar)
	{
		HUD_FLASHOBJ_SAFERELEASE(m_compass);
		HUD_FLASHOBJ_SAFERELEASE(m_root);
		HUD_FLASHOBJ_SAFERELEASE(m_player);
		HUD_FLASHOBJ_SAFERELEASE(m_clearStage);
		HUD_FLASHOBJ_SAFERELEASE(m_fovLineLeft);
		HUD_FLASHOBJ_SAFERELEASE(m_fovLineRight);

		HUD_FLASHOBJ_SAFERELEASE(m_rings);
	}

	// Init actual flash data
	for(int i=0; i<k_maxFlashIconsSupported; ++i)
	{
		m_flashData[i].PreDelete(isMenu);
	}
}


CHUD_RadarIcon* CHUD_Radar::GetCorrespondingRadarIcon(const EntityId id)
{
	CHUD_RadarIcon* pFoundEntry = NULL;

	TRadarData::iterator iter = m_allData.begin();
	TRadarData::iterator iterEnd = m_allData.end();
	for(; iter != iterEnd; ++iter)
	{
		CHUD_RadarIcon* pEntry = *iter;
		CRY_ASSERT(pEntry != NULL);

		if (pEntry->m_entityId == id)
		{
			pFoundEntry = pEntry;
			break;
		}
	}

	return pFoundEntry;
}



void CHUD_Radar::UpdateFOV(const float fFov)
{
	if (fabs(fFov - m_currentFOV) < FLT_EPSILON)
		return;
	m_currentFOV = fFov;
	m_globalDirty |= eGDF_FOV;
}



int CHUD_Radar::GetNumEnemiesData()
{
	int numEnemies = 0;

	TRadarData::iterator iter = m_allData.begin();
	TRadarData::iterator iterEnd = m_allData.end();
	for(; iter != iterEnd; ++iter)
	{
		CHUD_RadarIcon* pEntry = *iter;
		CRY_ASSERT(pEntry != NULL);

		if (!pEntry->m_bFriendlyToClient)
		{
			numEnemies++;
		}
	}

	return numEnemies;
}



ERadarDataType CHUD_Radar::GetRadarDataType(EntityId id)
{
	IGameFramework* pGameFramework = g_pGame->GetIGameFramework();
	IActor* pClientActor = pGameFramework->GetClientActor();
	if (!pClientActor || !pClientActor->IsPlayer())
		return eRadarDataType_None;

	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(id);
	if(!pEntity)
		return eRadarDataType_None;

	CPlayer* pPlayer = static_cast<CPlayer*>(pClientActor);
	IEntityClass* pEntityClass = pEntity->GetClass();

	CHUDMissionObjectiveSystem *hmos = g_pGame->GetMOSystem();

	if (id == pClientActor->GetEntityId())
	{
		return eRadarDataType_LocalPlayer;
	}
	else if (hmos && hmos->GetMissionObjectiveByEntityId(id))
	{
		return eRadarDataType_Objective;
	}
	else if(pEntityClass == sAmmoCrateClass)
	{
		return eRadarDataType_ScannedItem;
	}
	else if(IItem* pItem = g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(id))
	{
		if(pItem->GetIWeapon())
		{
			return eRadarDataType_ScannedItem;
}
	}
	else if (pPlayer != NULL)
	{
		if (pPlayer->IsFriendlyEntity(id))
		{
			return eRadarDataType_Friendly;
		}
		else
		{
			return eRadarDataType_Enemy;
		}
	}

	return eRadarDataType_None;
}



CHUD_RadarIcon* CHUD_Radar::GetNextFreeRadarData()
{
	CHUD_RadarIcon* pFoundRadarData = NULL;
	for (int i = 0; i < k_maxRadarDataSupported; i++)
	{
		CHUD_RadarIcon& radarData = m_entries[i];
		if (!radarData.IsCurrentlyUtilized())
		{
			pFoundRadarData = &radarData;
			break;
		}
	}

	return pFoundRadarData;
}



CHUD_RadarIcon::SFlashData* CHUD_Radar::GetNextFreeFlashData()
{
	CHUD_RadarIcon::SFlashData* pFoundFlashData = NULL;
	for (int i = 0; i < k_maxFlashIconsSupported; i++)
	{
		CHUD_RadarIcon::SFlashData& flashData = m_flashData[i];
		if (!flashData.IsCurrentlyUtilized())
		{
			pFoundFlashData = &flashData;
			break;
		}
	}

	return pFoundFlashData;
}



CHUD_RadarIcon* CHUD_Radar::GetLowestPriorityData()
{
	TRadarData::iterator iter = m_allData.begin();
	TRadarData::iterator iterEnd = m_allData.end();

	if (iter == iterEnd)
		return NULL;

	CHUD_RadarIcon* pCurrentLowest = *iter;
	CRY_ASSERT(pCurrentLowest != NULL);
	++iter;

	for(; iter != iterEnd; ++iter)
	{
		CHUD_RadarIcon* pEntry = *iter;
		CRY_ASSERT(pEntry != NULL);
		
		ERadarDataType entryDataType = pEntry->GetDataType();
		if (entryDataType > pCurrentLowest->GetDataType())
		{
			pCurrentLowest = pEntry;
			if (entryDataType == eRadarDataType_GrenadeExplosion) // Found the lowest, so can return now
			{
				break;
			}
		}
	}

	return pCurrentLowest;
}



CHUD_RadarIcon* CHUD_Radar::GetLowestPriorityDataWithIcon()
{
	TRadarData::iterator iter = m_activeData.begin();
	TRadarData::iterator iterEnd = m_activeData.end();

	if (iter == iterEnd)
		return NULL;

	CHUD_RadarIcon* pCurrentLowest = *iter;
	CRY_ASSERT(pCurrentLowest != NULL);
	++iter;

	for(; iter != iterEnd; ++iter)
	{
		CHUD_RadarIcon* pEntry = *iter;
		CRY_ASSERT(pEntry != NULL);

		ERadarDataType entryDataType = pEntry->GetDataType();
		if (entryDataType > pCurrentLowest->GetDataType())
		{
			pCurrentLowest = pEntry;
			if (entryDataType == eRadarDataType_GrenadeExplosion) // Found the lowest, so can return now
			{
				break;
			}
		}
	}

	return pCurrentLowest;
}



void CHUD_Radar::UpdateRadarPerks(const int perkId, const bool bActive)
{
	if(!gEnv->bMultiplayer)
	{
		if(!m_isMenuRadar)
		{
			CPlayer* pPlayer = static_cast<CPlayer*>(gEnv->pGame->GetIGameFramework()->GetClientActor());
			if(pPlayer)
			{
				const bool wasActive = m_forceZoomedInRadar;
				const bool isActive = pPlayer->IsPerkActive(ePerk_SensorPackage);


				if(wasActive!=isActive)
				{
					if(isActive)
					{
						if(m_currentVisorZoomState == eZS_ZoomedOut || m_currentVisorZoomState == eZS_ZoomingOut)
						{
							m_currentVisorZoomState = eZS_ZoomingIn;
							m_visorTimer = RADAR_ZOOM_ANIMATION_TIME;
							m_globalDirty |= eGDF_All;
						}
					}
					else if(!m_visorEnabled)
					{
						if(m_currentVisorZoomState == eZS_ZoomedIn || m_currentVisorZoomState == eZS_ZoomingIn)
						{
							m_currentVisorZoomState = eZS_ZoomingOut;
							m_visorTimer = RADAR_ZOOM_ANIMATION_TIME;
							m_globalDirty |= eGDF_All;
						}
					}
				}

				m_forceZoomedInRadar = isActive;
			}
		}
	}
	else
	{
		// Multiplayer
		if(perkId==ePerk_Scout)
		{
			// Refresh arrow / circle radar icons.
			for( TRadarData::iterator it=m_allData.begin(), end=m_allData.end(); it!=end; ++it )
			{
				CHUD_RadarIcon* pIcon = *it;

				if( pIcon->m_icon==CHUD_RadarIcon::eIcon_EnemyArrow ||
						pIcon->m_icon==CHUD_RadarIcon::eIcon_EnemyNoArrow )
				{
					pIcon->m_icon = GetIconFromEntity(pIcon->m_entityId, pIcon->m_bFriendlyToClient, pIcon->m_objectiveType );
					pIcon->m_dirty |= CHUD_RadarIcon::eDF_Icon;
				}
			}
		}
	}
}



bool CHUD_Radar::RemoveRadarData(CHUD_RadarIcon* pData)
{
	if (m_pClientEntry == pData)
	{
		m_pClientEntry = NULL;
	}

	CHUD_RadarIcon::SFlashData* pFlashData = pData->GetFlashData();
	if (pFlashData != NULL)
	{
		TRadarData::iterator activeIter = std::find(m_activeData.begin(), m_activeData.end(), pData);
		CRY_ASSERT(activeIter != m_activeData.end());
		if (activeIter == m_activeData.end())
			return false;
		m_activeData.erase(activeIter);

		// Since this entry had an icon, and have data without icons, make sure this icon gets used
		if (m_storedData.size() > 0)
		{
			pData->SetFlashData(NULL);

			TRadarData::iterator storedIter = m_storedData.begin();
			CHUD_RadarIcon* pStoredData = *storedIter;
			CRY_ASSERT(pStoredData != NULL);
			m_storedData.erase(storedIter);
			pStoredData->SetFlashData(pFlashData);
			m_activeData.push_back(pStoredData);
		}
	}
	else
	{
		TRadarData::iterator iter = std::find(m_storedData.begin(), m_storedData.end(), pData);
		CRY_ASSERT(iter != m_storedData.end());
		if (iter == m_storedData.end())
			return false;
		m_storedData.erase(iter);
	}

	TRadarData::iterator iter = std::find(m_allData.begin(), m_allData.end(), pData);
	CRY_ASSERT(iter != m_allData.end());
	if (iter == m_allData.end())
		return false;

	m_allData.erase(iter);
	pData->Clear();

	return true;
}



#if ENABLE_HUD_EXTRA_DEBUG
void CHUD_Radar::debugRadar(CHUD_RadarIcon* pEntry, IEntity* pEntity, IActor* pClientActor)
{
	CRY_TODO(29,7,2010,"Redesign whole class when have time to avoid SP/MP, and has/doesnt have entity checks");
	if (!pEntry->m_bUsesEntity)
	{
		return;
	}

	CHUD_RadarIcon::SFlashData* pFlashData = pEntry->GetFlashData();
	if (!pFlashData) // Need an icon
		return;

	int iIconIndex = -1;
	for (int i = 0; i < k_maxFlashIconsSupported; i++)
	{
		if (&m_flashData[i] == pFlashData)
		{
			iIconIndex = i;
			break;
		}
	}
	CRY_ASSERT(iIconIndex != -1);

	if(g_pGame->GetHUD()->GetCVars()->hud_radarDebug > 0)
	{
		if(g_pGame->GetHUD()->GetCVars()->hud_radarDebug == 1)	//icons
		{
			CPlayer* pPlayer = static_cast<CPlayer*>(pClientActor);
			CryWatch("%s - Class %s, %s - Icon %d", pEntity->GetName(), pEntity->GetClass()->GetName(), pPlayer->IsFriendlyEntity(pEntry->m_entityId) ? "Friendly" : "Enemy", pEntry->m_icon);
		}
		else if(g_pGame->GetHUD()->GetCVars()->hud_radarDebug == 2)	//visible
		{
			SFlashVarValue currentlyVisible(false);
			m_radar->GetVariable(string().Format("Root_Radar.M%d._visible", iIconIndex), currentlyVisible);
			CRY_ASSERT(currentlyVisible.GetBool() == pFlashData->IsVisible());

			string alpha = "";
			if(pEntry->m_flags & CHUD_RadarIcon::eRF_HasAlpha)
			{
				alpha.Format("Alpha %.2f", pEntry->m_alpha);
			}
			CryWatch("%s - Time %.2f - %s %s", pEntity->GetName(), pEntry->m_timeVisible, currentlyVisible.GetBool() ? "Visible" : "Hidden", alpha.c_str());
		}
		else if(g_pGame->GetHUD()->GetCVars()->hud_radarDebug == 3)	//pos/rot
		{
			SFlashVarValue currentlyVisible(false);
			m_radar->GetVariable(string().Format("Root_Radar.M%d._visible", iIconIndex), currentlyVisible);
			string noUpdatingPos = "";
			if(pEntry->m_flags & CHUD_RadarIcon::eRF_NoUpdatingPos)
			{
				noUpdatingPos.Format(" - no updating pos %.2f,  %.2f, %.2f", pEntry->m_noUpdatingPos.x, pEntry->m_noUpdatingPos.y, pEntry->m_noUpdatingPos.z);
			}
			CryWatch("%s - Pos %.2f.,%2.f Rot %f %s", pEntity->GetName(), pEntry->m_posX, pEntry->m_posY, pEntry->m_rotation, noUpdatingPos.c_str());
		}
		else if(g_pGame->GetHUD()->GetCVars()->hud_radarDebug == 4)	//player
		{
			if(pClientActor->GetEntityId() == pEntry->m_entityId)
			{
				SFlashVarValue currentlyVisible(false);
				m_radar->GetVariable(string().Format("Root_Radar.Player._visible"), currentlyVisible);
				CryWatch("Local Player %s - %s%s", pEntity->GetName(), currentlyVisible.GetBool() ? "Visible" : "Hidden", ShouldBeAddedOnRadar(pEntry->m_entityId, false) ? " - BlindSpot" : "");
				m_radar->GetVariable(string().Format("Root_Radar.M%d._visible", iIconIndex), currentlyVisible);
				CryWatch("Representation Player %s - %s", pEntity->GetName(), currentlyVisible.GetBool() ? "Visible" : "Hidden");
			}
		}
	}
}

#endif // ENABLE_HUD_EXTRA_DEBUG


const bool CHUD_Radar::ShouldHaveEdgeIcon(const CHUD_RadarIcon::EIcon icon, const bool exploding)
{
	return (/*icon != CHUD_RadarIcon::eIcon_FriendlyAlienGunship && icon != CHUD_RadarIcon::eIcon_EnemyAlienGunship &&*/ !exploding);
}

const bool CHUD_Radar::ShouldHaveNoUpdatingPos(const EntityId entityId, const bool friendly, const bool exploding, const bool alreadyOnTeamRadar, const EGameRulesMissionObjectives objectiveType)
{
	if(gEnv->bMultiplayer)
	{
		if(objectiveType != EGRMO_Unknown)
		{
			const SMissionObjectiveType& iconData = CUIMissionObjectives::GetIconInfo( objectiveType );

			const bool staggeredUpdates = (iconData.m_staggerTime>0.0f);
			return staggeredUpdates;
		}
		else
		{
			return (!friendly && !alreadyOnTeamRadar && !IsAlwaysUpdateEntityClass(entityId));
		}
	}
	else
	{
		return exploding;
	}

	return false;
}

bool CHUD_Radar::IsAlwaysUpdateEntityClass( const EntityId entityId ) const
{
	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(entityId);
	if (pEntity)
	{
		IEntityClass * pEntityClass = pEntity->GetClass();
		return (pEntityClass == sControllablePingerClass) || (pEntityClass == sAlienGunshipClass) || (pEntityClass == sVTOLClass);
	}
	return false;
}

