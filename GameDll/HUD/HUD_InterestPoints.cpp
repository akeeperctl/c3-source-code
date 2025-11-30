#include "StdAfx.h"
#include "HUD_InterestPoints.h"

#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "GameConstantCVars.h"
#include "HUD/ScreenLayoutManager.h"
#include "HUD/HUDDefines.h"
#include "HUD/HUDUtils.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDMissionObjectiveSystem.h"
#include "HUD/HUDTacticalInformations.h"
#include "HUD/HUDStateManager.h"

#include "IEntitySystem.h"
#include "IGameFramework.h"
#include "IViewSystem.h"
#include "GameCVars.h"
#include "IUIDraw.h"
#include "Single.h"
#include "Spammer.h"

#include "Game.h"
#include "IItemSystem.h"

#include "Graphics/2DRenderUtils.h"

#include "Actor.h"
#include "StringUtils.h"

#include <IAIActorProxy.h>
#include "Utility/CryWatch.h"
#include "PlayerVisTable.h"
#include "HUD/HUDEventWrapper.h"
#include "HackingManager.h"
#include "SPPerkDistribution.h"

#include "AI/GameAIEnv.h"
#include "AI/GameAISystem.h"
#include "AI/AIAwarenessToPlayerHelper.h"

static const float ICON_SIZE = 64.0f;

#define MAX_LAST_SHOOTER_DISPLAY_TIME 1.0f
#define MAX_LAST_SHOOTER_ANIMATION_TIME 0.5f


//////////////////////////////////////////////////////////////////////////

struct compareDistance
{
	bool operator() (const CHUD_InterestPoints::SInterestPoint& left, const CHUD_InterestPoints::SInterestPoint& right ) const
	{
		return (left.m_distance > right.m_distance);
	}
};



CHUD_InterestPoints::SInterestPoint::~SInterestPoint()
{
	if (m_raycastID != 0)
	{
		g_pGame->GetRayCaster().Cancel(m_raycastID);
	}
	m_raycastID = 0;
}



void CHUD_InterestPoints::SInterestPoint::OnRayCastResult(const QueuedRayID& rayID, const RayCastResult& result)
{
	if(rayID != m_raycastID)
		return;

	m_raycastID = 0;

	if(!g_pGame || !g_pGame->GetHUD())
		return;
	
	float depth = 0.f;
	if(result.hitCount > 0)
	{
		depth = min(result->dist, g_pGame->GetHUD()->GetCVars()->hud_stereo_maxDist);
	}
	const Vec3& clientPos = CHUDUtils::GetClientPos();
	const float sqDistance = m_worldPos.GetSquaredDistance(clientPos);
	if(sqDistance < (depth * depth))
	{
		depth = sqrt_tpl(sqDistance);
	}
	SetDepth(max(depth, 0.f));

	// Perform line of sight tests for hackable items here and update icon accordingly
	if (m_hackableVisualState == eHackableVisualState_VisibleIconButNoLineOfSight || m_hackableVisualState == eHackableVisualState_EncryptionLevelTooHigh || m_hackableVisualState == eHackableVisualState_CanHack) // Line of sight can switch between canhack + not line of sight, other states trump line of sight
	{
		CHackingManager* pHackingManager = g_pGame->GetHackingManager();
		CRY_ASSERT(pHackingManager != NULL);
		m_hackableVisualState = pHackingManager->UpdateLineOfSightVisualHackingState(m_entity, m_worldPos, clientPos, result);
	}
}



void CHUD_InterestPoints::SInterestPoint::DoRaycast()
{
	IActor* pClientActor = g_pGame->GetIGameFramework()->GetClientActor();
	if (pClientActor)
	{
		PhysSkipList skipList;

		IItem* pItem = pClientActor->GetCurrentItem();
		if (pItem)
		{

			CWeapon* pWeapon = static_cast<CWeapon*>(pItem->GetIWeapon());
			if(pWeapon)
			{
				CSingle::GetSkipEntities(pWeapon, skipList);
			}
		}

		const Vec3 clientPos = CHUDUtils::GetClientPos();

		CHUDCVars* pCVars = g_pGame->GetHUD()->GetCVars();

		Vec3 dir = (m_worldPos - clientPos).GetNormalizedSafe() * min(pCVars->hud_HackingHackRangeDistance, pCVars->hud_ObjectiveRangeDistance);
		m_raycastID = g_pGame->GetRayCaster().Queue(
			RayCastRequest::MediumPriority,
			RayCastRequest(clientPos, dir,
			ent_all,
			((geom_colltype_ray << rwi_colltype_bit) | rwi_colltype_any | (10 & rwi_pierceability_mask)),
			!skipList.empty() ? &skipList[0] : NULL,
			skipList.size()),
			functor(*this, &CHUD_InterestPoints::SInterestPoint::OnRayCastResult));
	}
}



//////////////////////////////////////////////////////////////////////////


CHUD_InterestPoints::CHUD_InterestPoints()
: m_lastFrameCount(0)
, m_lastFrameNearestToCenter(-1)
, m_xOffset(0.0f)
, m_nearestToCenterTacticalInfo(NULL)
, m_pHackableIcon(NULL)
, m_pNotHackableIcon(NULL)
, m_dirty(CHUD_InterestPoints::eDF_None)
, m_queryTimer(0.0f)
, m_visorActive(false)
, m_nearestScannableEntityToCenter(0)
, m_lookAt(0)
, m_edge(0.0f, 0.0f)
, m_sizeRatio(0.0f, 0.0f)
, m_attentionVisible(false)
, m_attentionObject(NULL)
, m_videoObject(NULL)
, m_hackingObject(NULL)
, m_lastShooterObject(NULL)
, m_bIsObjective(false)
, m_secondaryObjectiveCount(0)
, m_highlightPrimaryObjectives(0.0f)
, m_lastShooterTime(0.0f)
, m_lastShooterAnimationTime(0.0f)
, m_turretSatelliteActive(false)
{
	m_ignoreClasses.push_back(gEnv->pEntitySystem->GetClassRegistry()->FindClass( "GeomEntity" ));
	m_ignoreClasses.push_back(gEnv->pEntitySystem->GetClassRegistry()->FindClass( "DeadBody" ));
	m_ignoreClasses.push_back(gEnv->pEntitySystem->GetClassRegistry()->FindClass( "RigidBodyEx" ));
	m_ignoreClasses.push_back(gEnv->pEntitySystem->GetClassRegistry()->FindClass( "Breakage" ));
	m_ignoreClasses.push_back(gEnv->pEntitySystem->GetClassRegistry()->FindClass( "Default" ));
	m_ignoreClasses.push_back(gEnv->pEntitySystem->GetClassRegistry()->FindClass( "AnimObject" ));
	m_ignoreClasses.push_back(gEnv->pEntitySystem->GetClassRegistry()->FindClass( "DeerAntler" ));

	for(int i=0; i<eIconType_NumIcons; ++i)
	{
		m_pIcons[i] = NULL;
		m_pIconsScanned[i] = NULL;
	}
	for(int i=0; i<k_maxFlashIconsSupported; ++i)
	{
		m_icons[i] = NULL;
		m_arrows[i] = NULL;
		m_innerIcons[i] = NULL;
	}

	m_pIcons[eIconType_Usable]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_usable_objects_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_EnemyGreen] = gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_enemy_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_EnemyOrange] = gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_enemy_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_EnemyRed] = gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_enemy_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Friendly] = gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_friendly_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_AmmoBox]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_ammo_box_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_ArrowBox]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_arrowbox_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_AlienBattery]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_alienbattery_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Collectible]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_collectible_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_SuitUpgrade]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_upgrade_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Arrow]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_arrow_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Hazard]		= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_hazard_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Explosive]		= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_explosive_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_SmartMine_Cell]		= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_mine_not_scanned_nothacked.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_SmartMine_Cell_Hacked]		= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_mine_scanned_hacked.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_MineField_Cell]		= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_mine_group_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Weapons]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_weapons_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	// Weapon icon list -> Maybe look for a way to make this more mem friendly
	m_pIcons[eIconType_AGL]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_AGL_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Ay89]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_ay89_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_C4]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_c4_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Dsg1]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_dsg1_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Feline]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_feline_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Frag_Grenade]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_fraggrenade_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Gauss]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_gauss_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Grendel]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_grendel_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Hammer]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_hammer_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Hmg]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_hmg_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Jackall]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_jackal_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Jaw]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_jaw_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_K_Volt]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_k-volt_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Ltag]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_ltag_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Majestic]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_majestic_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Marshall]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_marshall_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Mk60]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_mk60_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Nova]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_nova_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Scar]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_scar_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Typhoon]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_typhoon_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_Microwave] = gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_microwave_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_AY69] = gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_ay69_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_HeavyMortar]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_heavymortar_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_HeavyMinigun]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_heavyminigun_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_GruntPlasmaRifle]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_gruntplasmarifle_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_LightningGun]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_lightninggun_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIcons[eIconType_PlasmaThrower]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_plasmathrower_not_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);

	m_pIconsScanned[eIconType_Usable]		= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_usable_objects_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_EnemyGreen] = gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_enemy_scanned_1.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_EnemyOrange] = gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_enemy_scanned_2.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_EnemyRed] = gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_enemy_scanned_3.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Friendly] = gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_friendly_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_AmmoBox]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_ammo_box_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_ArrowBox]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_arrowbox_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_AlienBattery]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_alienbattery_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Collectible]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_collectible_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_SuitUpgrade]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_upgrade_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Arrow]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_arrow_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Hazard]		= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_hazard_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Explosive]		= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_explosive_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_SmartMine_Cell]		= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_mine_scanned_nothacked.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_SmartMine_Cell_Hacked]		= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_mine_scanned_hacked.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_MineField_Cell]		= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_mine_group_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Weapons]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_weapons_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	//Weapon icons
	m_pIconsScanned[eIconType_AGL]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_AGL_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Ay89]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_ay89_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_C4]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_c4_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Dsg1]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_dsg1_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Feline]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_feline_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Frag_Grenade]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_fraggrenade_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Gauss]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_gauss_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Grendel]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_grendel_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Hammer]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_hammer_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Hmg]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_hmg_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Jackall]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_jackal_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Jaw]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_jaw_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_K_Volt]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_k-volt_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Ltag]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_ltag_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Majestic]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_majestic_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Marshall]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_marshall_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Mk60]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_mk60_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Nova]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_nova_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Scar]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_scar_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Typhoon]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_typhoon_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_Microwave]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_microwave_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_AY69]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_ay69_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_HeavyMortar]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_heavymortar_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_HeavyMinigun]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_heavyminigun_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_GruntPlasmaRifle]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_gruntplasmarifle_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_LightningGun]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_lightninggun_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pIconsScanned[eIconType_PlasmaThrower]	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_plasmathrower_scanned.tif", FT_DONT_STREAM|FT_DONT_RESIZE);

	m_pHackableIcon	= gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_hackable.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
	m_pNotHackableIcon = gEnv->pRenderer->EF_LoadTexture("Textures/UI2/visor_icon_not_hackable.tif", FT_DONT_STREAM|FT_DONT_RESIZE);
}



CHUD_InterestPoints::~CHUD_InterestPoints()
{
	for(int i=0; i<eIconType_NumIcons; ++i)
	{
		SAFE_RELEASE(m_pIcons[i]);
		SAFE_RELEASE(m_pIconsScanned[i]);
	}

	SAFE_RELEASE(m_pHackableIcon);
	SAFE_RELEASE(m_pNotHackableIcon);
}



void CHUD_InterestPoints::Init()
{
	IHUDAsset* pIcon = GetAsset("interestpoints");

	if(gEnv->pRenderer && !gEnv->bMultiplayer)
	{
		const float assetWidth = (float)pIcon->GetWidth();
		const float assetHeight = (float)pIcon->GetHeight();
		const float renderWidth = (float)gEnv->pRenderer->GetWidth();
		const float renderHeight = (float)gEnv->pRenderer->GetHeight();

		const float visibleAssetWidth = fabs(renderHeight)>FLT_EPSILON ? renderWidth * __fres(renderHeight) * assetHeight : 0.0f;
		m_xOffset = assetWidth - visibleAssetWidth;

		float pixelSize;
		pIcon->GetVariable("m_pixelSize", pixelSize);
		
		m_maxDistanceToCenter.x = fabs(assetWidth)>FLT_EPSILON ? pixelSize * __fres(assetWidth) * 50.0f : 0.0f;
		m_maxDistanceToCenter.y = fabs(assetWidth)>FLT_EPSILON ? pixelSize * __fres(assetHeight) * 50.0f : 0.0f;

		UpdateResolutionDependentData( renderWidth, renderHeight);
	}
	m_contextualInfo.SetAsset(pIcon);

	for(int i=0; i<k_maxFlashIconsSupported; ++i)
	{
		HUD_FLASHVAROBJ_REG(pIcon, string().Format("InterestPoints_Root.I%d", i).c_str(), m_icons[i]);
		HUD_FLASHVAROBJ_REG(pIcon, string().Format("InterestPoints_Root.I%d.Arrow", i).c_str(), m_arrows[i]);
		HUD_FLASHVAROBJ_REG(pIcon, string().Format("InterestPoints_Root.I%d.Icon", i).c_str(), m_innerIcons[i]);
	}
	HUD_FLASHVAROBJ_REG(pIcon, "Attention", m_attentionObject);
	HUD_FLASHVAROBJ_REG(pIcon, "VideoplayerRoot.I0", m_videoObject);
	HUD_FLASHVAROBJ_REG(pIcon, "Hacking_Info", m_hackingObject);
	HUD_FLASHVAROBJ_REG(pIcon, "ShootingIndicator", m_lastShooterObject);

	IFlashPlayer* pFlashPlayer = pIcon->GetFlashPlayer();
	if (pFlashPlayer)
	{
		pFlashPlayer->StereoEnforceFixedProjectionDepth(true);
		pFlashPlayer->EnableMaskedRendering(true);
		pFlashPlayer->StereoSetCustomMaxParallax(MAX_STEREO_PARALAX);
	}

	m_tagSweepSound.SetSignal("HUD_TagSweep");
	m_tagSweepWithSensorSound.SetSignal("HUT_Perk_Sensor_TagSweep");
}



void CHUD_InterestPoints::PreDelete()
{
	for(int i=0; i<k_maxFlashIconsSupported; ++i)
	{
		HUD_FLASHOBJ_SAFERELEASE(m_icons[i]);
		HUD_FLASHOBJ_SAFERELEASE(m_arrows[i]);
		HUD_FLASHOBJ_SAFERELEASE(m_innerIcons[i]);
	}
	HUD_FLASHOBJ_SAFERELEASE(m_attentionObject);
	HUD_FLASHOBJ_SAFERELEASE(m_videoObject);
	HUD_FLASHOBJ_SAFERELEASE(m_hackingObject);
	HUD_FLASHOBJ_SAFERELEASE(m_lastShooterObject);
}



void CHUD_InterestPoints::Reload()
{
}



void CHUD_InterestPoints::OnHUDEvent(const SHUDEvent& event)
{
	switch (event.eventType)
	{
	case eHUDEvent_OnLookAtChanged:
		{
			m_lookAt = (EntityId)event.GetData(0).GetInt();
			m_dirty |= CHUD_InterestPoints::eDF_Info;
		}
		break;
	case eHUDEvent_OnShoot :
		{
			CSPPerkDistribution* pPerkDistribution = CSPPerkDistribution::GetInstance();
			IF_UNLIKELY(!pPerkDistribution)
			{
				return;
			}

			uint32 moduleId = pPerkDistribution->GetModuleIdByName("EODPackage");
			IF_UNLIKELY(moduleId == INVALID_PERKS_MODULE_ID)
			{
				return;
			}

			if(!pPerkDistribution->IsModuleEnabled(moduleId))
			{
				return;
			}

			EntityId shooterId = (EntityId)(event.GetData(0).GetInt());
			if(m_lastShooter != shooterId)
			{
				if(IActor* pClientActor = g_pGame->GetIGameFramework()->GetClientActor())
				{
					CActor* pClientCActor = static_cast<CActor*>(pClientActor);
					if(!pClientCActor->IsFriendlyEntity(shooterId))
					{
						m_lastShooter = shooterId;
						m_lastShooterTime = gEnv->pTimer->GetFrameStartTime(ITimer::ETIMER_GAME);
						m_dirty |= eDF_LastShooter;
					}
				}
			}
		}
		break;
	case eHUDEvent_OnEntityTagged:
		{
			if (!gEnv->bMultiplayer)
			{
				EntityId entity = (EntityId)event.GetData(0).GetInt();
				PlayTaggedAnim();

				// Don't want to wait for query timer, want immediate icon change response
				SInterestPoint* pInterestPoint = GetInterestPoint(entity);
				if (pInterestPoint != NULL)
				{
					pInterestPoint->m_tagged = true;
				}
			}
		}
		break;
	case eHUDEvent_OnSpawn:
		{
			m_queryTimer = 0.0f;
		}
		break;
	case eHUDEvent_OnVisorChanged:
		{
			m_visorActive = event.GetData(0).GetBool();
			m_queryTimer = 0.0f;
		}
		break;
	case eHUDEvent_OnSuitModeChanged:
		{
			SetSuitMode(static_cast<ENanoSuitMode>(event.eventIntData));
		}
		break;
	case eHUDEvent_OnEntityScanned:
		{
			if (gEnv->bMultiplayer) // In SP, showing anim when tagged (spotted)
			{
				PlayScannedAnim();
			}
		}
		break;
	case eHUDEvent_HighlightPrimaryObjective:
		{
			m_highlightPrimaryObjectives = 3.0f;
			m_queryTimer = 0.0f;
		}
		break;
	case eHUDEvent_TurretHUDActivated:
		{
			m_turretSatelliteActive = event.GetData(0).GetBool();
		}
		break;
	default:
		{
			assert(event.eventType == eHUDEvent_OnResolutionChange);
			UpdateResolutionDependentData(event.GetData(0).GetFloat(), event.GetData(1).GetFloat());
		}
	}
}



void CHUD_InterestPoints::Update(float frameTime)
{
	m_queryTimer -= frameTime;
	if(m_queryTimer<=0.0f)
	{
		m_interestPoints.clear();

		QueryMissionObjectives();
		QueryAllInterestPoints();

		std::sort(m_interestPoints.begin(), m_interestPoints.end(), compareDistance());

		m_queryTimer			= g_pGame->GetHUD()->GetCVars()->hud_InterestPointsQueryRate;
	}

	if(m_highlightPrimaryObjectives > 0.0f)
	{
		m_highlightPrimaryObjectives -= frameTime;
	}

	if(m_lastShooter)
	{
		CTimeValue now = gEnv->pTimer->GetFrameStartTime();
		if(now - m_lastShooterTime > MAX_LAST_SHOOTER_DISPLAY_TIME)
		{
			m_lastShooter = 0;
			m_dirty |= eDF_LastShooter;
		}

		if(now - m_lastShooterAnimationTime > MAX_LAST_SHOOTER_ANIMATION_TIME)
		{
			m_lastShooterAnimationTime = now;
			m_lastShooterObject->GotoAndPlay(2);
		}
	}

	if((m_dirty&eDF_LastShooter)!=0)
	{
		m_lastShooterObject->SetVisible(m_lastShooter!=0);
	}

	UpdateAllIcons();
	UpdateWeaponLockonIcons();
	UpdateLastShooterIcon();

	int nearestToCenter = -1;
	bool attentionVisible = m_attentionVisible;

	nearestToCenter = GetNearestToCenter();

	IHUDAsset* pIcon = GetAsset("interestpoints");

	int currentFrameNearestToCenter = m_lastFrameNearestToCenter;


	if(currentFrameNearestToCenter!=-1)
	{
		attentionVisible = false;
	}

	currentFrameNearestToCenter = nearestToCenter;

	IF_UNLIKELY(m_turretSatelliteActive)
	{
		attentionVisible = false;
	}
	else if(currentFrameNearestToCenter!=-1)
	{
		SInterestPoint& point = m_interestPoints[currentFrameNearestToCenter];
		if( (point.m_scanned < CTacticalManager::eScanned_Max) ||
			  (point.m_hackableVisualState != eHackableVisualState_None) )
		{
			attentionVisible = true;
		}
		else // If entity has a movie, it can always be replayed even if already scanned so show attention
		{
			CHUDTacticalInformations* pTacInfo = g_pGame->GetHUD()->GetTacticalInfo();
			const STacticalInformation* pInfo = pTacInfo->GetByEntityID(point.m_entity);
			if(pInfo)
			{
				if (!pInfo->m_videoPath.empty())
				{
					attentionVisible = true;
				}
			}
		}
	}

	if(m_attentionVisible != attentionVisible)
	{
		m_attentionObject->SetVisible(attentionVisible);
		if(attentionVisible)
		{
			m_attentionObject->GotoAndPlay(2);
		}
		m_attentionVisible = attentionVisible;
		m_dirty |= CHUD_InterestPoints::eDF_Info;

		/*if (attentionVisible)
		{
			if (CHUDUtils::IsSensorPackageActive())
			{
				m_tagSweepWithSensorSound.Play();
			}
			else
			{
				m_tagSweepSound.Play();
			}
		}*/
	}

	if(currentFrameNearestToCenter != -1)
	{
		SInterestPoint& point = m_interestPoints[currentFrameNearestToCenter];
		float x = point.m_screenPos.x * 0.01f * ((float)pIcon->GetWidth()-m_xOffset) + m_xOffset*0.5f;
		float y = point.m_screenPos.y * 0.01f * (float)pIcon->GetHeight();
		SFlashDisplayInfo info;
		info.SetX(x);
		info.SetY(y);
		if (point.m_depth > 0.f)
		{
			info.SetZ(CHUDUtils::GetIconDepth(point.m_depth));
		}
		m_attentionObject->SetDisplayInfo(info);
		m_videoObject->SetDisplayInfo(info);
		m_hackingObject->SetDisplayInfo(info);
		if(!gEnv->bMultiplayer)
			m_contextualInfo.Update(x, y);
	}

	if(m_dirty & CHUD_InterestPoints::eDF_Info)
	{
		const char* primary = NULL;
		const char* secondary = NULL;
		const char* tertiary = NULL;
		int health = -1;
		int alertness = -1;

		SHUDEvent tacticalInfoEvent(eHUDEvent_OnTacticalInfoChanged);

		primary = "";
		secondary = "";
		tertiary = "";
		EntityId curTarget = 0;
		if(m_nearestToCenterTacticalInfo)
		{
			primary = m_nearestToCenterTacticalInfo->m_primary.c_str();

			CTacticalManager::TScanningCount scanned = CTacticalManager::eScanned_None;

			if(currentFrameNearestToCenter!=-1)
			{
				curTarget = m_interestPoints[currentFrameNearestToCenter].m_entity;
			}
			else if(m_lookAt)
			{
				curTarget = m_lookAt;
			}
			if(curTarget)
			{
				if(IEntity* pEntity = gEnv->pEntitySystem->GetEntity(curTarget))
				{
					scanned = g_pGame->GetTacticalManager()->GetClassScanned(pEntity->GetClass());
				}

				// Want primary and secondary info shown without scanning
				secondary = m_nearestToCenterTacticalInfo->m_secondary.c_str();

				if(scanned >= CTacticalManager::eScanned_Once)
				{
					tertiary = m_nearestToCenterTacticalInfo->m_tertiary.c_str();
				}
			}
		}

		if(m_lookAt || m_nearestEntityToCenter)
		{
			if(IActor* pActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_nearestEntityToCenter ? m_nearestEntityToCenter : m_lookAt))
			{
				float curhealth = pActor-> GetHealth();
				health = pActor->GetHealthAsRoundedPercentage();

				if(!gEnv->bMultiplayer && curhealth>0.0f)
				{
					if(IEntity* pEntity = pActor->GetEntity())
					{
						if(IAIObject* pAIObject = pEntity->GetAI())
						{
							if(IAIActorProxy* pAIActorProxy = pAIObject->GetProxy())
							{
								alertness = pAIActorProxy->GetAlertnessState();
							}
						}
					}
				}
			}
		}

		tacticalInfoEvent.AddData(SHUDEventData((int)curTarget));
		tacticalInfoEvent.AddData(SHUDEventData((void*)primary));
		tacticalInfoEvent.AddData(SHUDEventData((void*)secondary));
		tacticalInfoEvent.AddData(SHUDEventData((void*)tertiary));
		tacticalInfoEvent.AddData(SHUDEventData(health));
		tacticalInfoEvent.AddData(SHUDEventData(alertness));
		tacticalInfoEvent.AddData(SHUDEventData(m_bIsObjective));

		CHUDEventDispatcher::CallEvent(tacticalInfoEvent);
	}

	m_lastFrameNearestToCenter = currentFrameNearestToCenter;
	m_dirty = CHUD_InterestPoints::eDF_None;
}



void CHUD_InterestPoints::StateActivated(const bool active)
{
	m_attentionObject->SetVisible(active && m_attentionVisible);
	CHUDObject::StateActivated(active);
}



void CHUD_InterestPoints::LoadOnDemandAssetData(const char* szAssetName, IHUDAsset* pAsset)
{
	CHUDObject::LoadOnDemandAssetData(szAssetName, pAsset); // Calls Init

	IHUDAsset* pIcon = GetAsset("interestpoints");
	IFlashPlayer* pFlashPlayer = NULL;
	if (pIcon)
	{
		pFlashPlayer = pIcon->GetFlashPlayer();
	}

	m_lastFrameCount = 0; // Otherwise icons will never be set visible

	Points::iterator it = m_interestPoints.begin();
	Points::iterator end = m_interestPoints.end();

	for(; it!=end; ++it)
	{
		SInterestPoint& point = (*it);
		point.m_dirty = eDF_All;
	}
	Update(0.0f);

	if (pFlashPlayer)
	{
		pFlashPlayer->Advance(0.0f);
	}
}



void CHUD_InterestPoints::UpdateWeaponLockonIcons()
{
	CSpammer* pSpammer = NULL;
	EntityId clientId = g_pGame->GetIGameFramework()->GetClientActorId();
	IActor* pActor = g_pGame->GetIGameFramework()->GetClientActor();
	if(pActor)
	{
		IItem* pItem = pActor->GetCurrentItem(true);
		if(pItem)
		{
			CWeapon* pWeapon = static_cast<CWeapon*>(pItem->GetIWeapon());
			if(pWeapon)
				pSpammer = crygti_cast<CSpammer*>(pWeapon->GetCFireMode(pWeapon->GetCurrentFireMode()));
		}
	}

	if(!pSpammer)
		return;

	C2DRenderUtils* p2DRenderUtils = g_pGame->GetHUD()->Get2DRenderUtils();
	ScreenLayoutManager* pLayoutMgr = g_pGame->GetHUD()->GetLayoutManager();

	ScreenLayoutStates previousState = pLayoutMgr->GetState();
	pLayoutMgr->SetState(eSLO_DoNotAdaptToSafeArea);

	CHUDCVars* pCVars = g_pGame->GetHUD()->GetCVars();

	const CSpammerPotentialTargets& potentialTargets = pSpammer->GetPotentialTargets();
	const CSpammerCloudTargets& lockedOnTargets = pSpammer->GetLockOnTargets();
	const int numPotentialTargets = potentialTargets.m_potentialTargets.size();
	const int numLockedTargets = lockedOnTargets.GetNumTargets();

	ITexture* texture = m_pIcons[eIconType_Usable];

	for(int i=0; i<numPotentialTargets; ++i)
	{
		const CSpammerPotentialTargets::STarget& target = potentialTargets.m_potentialTargets[i];

		IEntity* pEntity = gEnv->pEntitySystem->GetEntity(target.m_target);
		if(!pEntity)
		{
			continue;
		}

		AABB box;
		pEntity->GetWorldBounds(box);
		Vec3 entityPos = box.GetCenter();

		const bool isInFront = CHUDUtils::IsInFront(entityPos);
		if(!isInFront)
		{
			continue;
		}

		Vec3 newScreenPos;
		gEnv->pRenderer->ProjectToScreen(entityPos.x,entityPos.y,entityPos.z,&newScreenPos.x,&newScreenPos.y,&newScreenPos.z);
		newScreenPos.z = 0.0f;


		float x = newScreenPos.x * 0.01f;
		float y = newScreenPos.y * 0.01f;

		const float screenSize = CHUDUtils::GetSizeFromSquaredDistance(entityPos, pCVars->hud_InterestPointsMinDist, pCVars->hud_InterestPointsMaxDist, pCVars->hud_InterestPointsMinDistSize, pCVars->hud_InterestPointsMaxDistSize);

		if(isInFront)
		{
			x *= 800.0f;
			y *= 600.0f;
			p2DRenderUtils->PreRender();
			if(texture)
			{
				Vec2 size = m_sizeRatio * screenSize * 0.85f;

				int numLocks = lockedOnTargets.GetNumLockOns(target.m_target);
				if (numLocks == 0)
				{
					const float multiplier = target.m_probability;
					ColorF color(0.2f, 0.8f, 1.0f, 1.0f);

					const float sizeX = size.x*800.0f * multiplier;
					const float sizeY = -size.y*600.0f * multiplier;

					const float centeredX = x - 0.5f * sizeX;
					const float centeredY = y - 0.5f * sizeY;

					p2DRenderUtils->DrawImageStereo(texture->GetTextureID(), centeredX, centeredY, sizeX, sizeY, 0, color, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f);
				}
			}
			p2DRenderUtils->PostRender();
		}

	}

	for(int i=0; i<numLockedTargets; ++i)
	{
		const CSpammerCloudTargets::STarget& target = lockedOnTargets.GetTarget(i);

		IEntity* pEntity = gEnv->pEntitySystem->GetEntity(target.m_target);
		if(!pEntity)
		{
			continue;
		}

		AABB box;
		pEntity->GetWorldBounds(box);
		Vec3 entityPos = box.GetCenter();

		const bool isInFront = CHUDUtils::IsInFront(entityPos);
		if(!isInFront)
		{
			continue;
		}

		Vec3 newScreenPos;
		gEnv->pRenderer->ProjectToScreen(entityPos.x,entityPos.y,entityPos.z,&newScreenPos.x,&newScreenPos.y,&newScreenPos.z);
		newScreenPos.z = 0.0f;


		float x = newScreenPos.x * 0.01f;
		float y = newScreenPos.y * 0.01f;

		const float screenSize = CHUDUtils::GetSizeFromSquaredDistance(entityPos, pCVars->hud_InterestPointsMinDist, pCVars->hud_InterestPointsMaxDist, pCVars->hud_InterestPointsMinDistSize, pCVars->hud_InterestPointsMaxDistSize);

		if(isInFront)
		{
			x *= 800.0f;
			y *= 600.0f;
			p2DRenderUtils->PreRender();
			if(texture)
			{
				Vec2 size = m_sizeRatio * screenSize * 0.85f;

				int numLocks = lockedOnTargets.GetNumLockOns(target.m_target);
				ColorF color(1.0f, 0.2f, 0.2f, 1.0f);
				for (int j = 0; j < numLocks; ++j)
				{
					const float multiplier = (j*0.2f) + 1.0f;
					const float sizeX = size.x*800.0f * multiplier;
					const float sizeY = -size.y*600.0f * multiplier;

					const float centeredX = x - 0.5f * sizeX;
					const float centeredY = y - 0.5f * sizeY;

					p2DRenderUtils->DrawImageStereo(texture->GetTextureID(), centeredX, centeredY, sizeX, sizeY, 0, color, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f);
				}
			}
			p2DRenderUtils->PostRender();
		}

	}

	p2DRenderUtils->PreRender();
	p2DRenderUtils->Draw2dImageList();
	p2DRenderUtils->PostRender();

	pLayoutMgr->SetState(previousState);
}



void CHUD_InterestPoints::UpdateLastShooterIcon()
{
	if(!m_lastShooter)
		return;

	IEntity* pShooterEntity = gEnv->pEntitySystem->GetEntity(m_lastShooter);
	IF_UNLIKELY(!pShooterEntity)
	{
		return;
	}

	CTacticalManager* pTacticalManager = g_pGame->GetTacticalManager();
	CHUDCVars* pCVars = g_pGame->GetHUD()->GetCVars();
	IF_UNLIKELY(!pTacticalManager || !pCVars)
	{
		return;
	}

	IHUDAsset* pIcon = GetAsset("interestpoints");

	bool isHeadBone = false;

	const Vec3 worldPos = pTacticalManager->GetTacticalIconWorldPos(m_lastShooter, pShooterEntity, isHeadBone);

	if(CHUDUtils::IsInFront(worldPos))
	{

		m_lastShooterIcon.SetWorldPos(worldPos);
		if(m_lastShooterIcon.CanRaycast())
		{
			m_lastShooterIcon.DoRaycast();
		}

		Vec3 newScreenPos;
		gEnv->pRenderer->ProjectToScreen(worldPos.x, worldPos.y, worldPos.z, &newScreenPos.x, &newScreenPos.y, &newScreenPos.z);
		newScreenPos.z = 0.0f;

		m_lastShooterIcon.SetPos(newScreenPos);
		m_lastShooterIcon.SetScreenSize(CHUDUtils::GetSizeFromSquaredDistance(worldPos, pCVars->hud_InterestPointsMinDist, pCVars->hud_InterestPointsMaxDist, pCVars->hud_InterestPointsMinDistSize, pCVars->hud_InterestPointsMaxDistSize));
	
		SFlashDisplayInfo info;
		if(m_lastShooterIcon.m_dirty & CHUD_InterestPoints::SInterestPoint::eDF_PosX)
		{
			info.SetX(newScreenPos.x * 0.01f * ((float)pIcon->GetWidth()-m_xOffset) + m_xOffset*0.5f);
		}

		if(m_lastShooterIcon.m_dirty & CHUD_InterestPoints::SInterestPoint::eDF_PosY)
		{
			info.SetY(newScreenPos.y * 0.01f * (float)pIcon->GetHeight());
		}

		if(m_lastShooterIcon.m_dirty & CHUD_InterestPoints::SInterestPoint::eDF_Depth)
		{
			if(m_lastShooterIcon.m_depth > 0.0f)
			{
				info.SetZ(CHUDUtils::GetIconDepth(m_lastShooterIcon.m_depth));
			}
		}

		if(m_lastShooterIcon.m_dirty & CHUD_InterestPoints::SInterestPoint::eDF_Size)
		{
			info.SetXScale(100.0f * m_lastShooterIcon.m_screenSize);
			info.SetYScale(100.0f * m_lastShooterIcon.m_screenSize);
		}

		if(info.IsAnyFlagSet())
		{
			m_lastShooterObject->SetDisplayInfo(info);
		}

		m_lastShooterIcon.m_dirty = CHUD_InterestPoints::SInterestPoint::eDF_None;
	}
}



void CHUD_InterestPoints::UpdateAllIcons()
{
	IHUDAsset* pIcon = GetAsset("interestpoints");

	Points::iterator it = m_interestPoints.begin();
	Points::iterator end = m_interestPoints.end();

	int count = 0;

	EntityId clientId = g_pGame->GetIGameFramework()->GetClientActorId();

	C2DRenderUtils* p2DRenderUtils = g_pGame->GetHUD()->Get2DRenderUtils();
	ScreenLayoutManager* pLayoutMgr = g_pGame->GetHUD()->GetLayoutManager();

	ScreenLayoutStates previousState = pLayoutMgr->GetState();
	pLayoutMgr->SetState(eSLO_DoNotAdaptToSafeArea);

	CPlayerVisTable* pVisTable = g_pGame->GetPlayerVisTable();
	CHUDCVars* pCVars = g_pGame->GetHUD()->GetCVars();
	CTacticalManager* pTacticalManager = g_pGame->GetTacticalManager();
	CRY_ASSERT(pTacticalManager != NULL);

	for(; it!=end; ++it)
	{
		SInterestPoint& point = (*it);

		if(clientId==point.m_entity)
		{
			continue;
		}

		const EntityId entityId = point.m_entity;
		IEntity* pEntity = gEnv->pEntitySystem->GetEntity(entityId);
		if(!pEntity)
		{
			continue;
		}

		if(point.m_objective != eOT_None)
		{
			if(count >= k_maxFlashIconsSupported)
			{
				continue;
			}

			if(pCVars->hud_objectiveLeadingMode != 1)
			{
				continue;
			}
		}

		bool isHeadBone = false;

		const Vec3& entityPos = pTacticalManager->GetTacticalIconWorldPos(entityId, pEntity, isHeadBone);

		if(point.m_objective==eOT_None)
		{
			if(!CHUDUtils::IsInFront(entityPos))
				continue;
		}

		point.SetWorldPos(entityPos);

		if(point.CanRaycast())
		{
			point.DoRaycast();
		}

		Vec3 newScreenPos;
		gEnv->pRenderer->ProjectToScreen(entityPos.x,entityPos.y,entityPos.z,&newScreenPos.x,&newScreenPos.y,&newScreenPos.z);
		newScreenPos.z = 0.0f;

		const bool isInFront = CHUDUtils::IsInFront(entityPos);

		if(point.m_objective != eOT_None)
		{
			CHUDUtils::ClampToScreen(newScreenPos, isInFront);
		}

		point.SetPos(newScreenPos);

		float x = point.m_screenPos.x * 0.01f;
		float y = point.m_screenPos.y * 0.01f;

		point.SetScreenSize(CHUDUtils::GetSizeFromSquaredDistance(entityPos, pCVars->hud_InterestPointsMinDist, pCVars->hud_InterestPointsMaxDist, pCVars->hud_InterestPointsMinDistSize, pCVars->hud_InterestPointsMaxDistSize));

		if(point.m_objective != eOT_None)
		{
			const float clampedX = clamp_tpl(x, m_edge.x, 1.0f-m_edge.x);
			const float clampedY = clamp_tpl(y, m_edge.y, 1.0f-m_edge.y);

			bool clamped = abs(clampedX-x)>0.001f || abs(clampedY-y)>0.001f;

			float fLerpAlpha = 0.f;
			if (!m_visorActive)
			{
				float fReducedDist = max(pCVars->hud_ObjectiveRangeDistance - point.m_distance , 0.f);
				fLerpAlpha = clamp_tpl((10.f - fReducedDist) * __fres(10.f), 0.f, 1.f);
			}

			SFlashDisplayInfo info;
			if (m_nearestEntityToCenter == point.m_entity)
			{
				info.SetAlpha(LERP(100.f, 0.f, fLerpAlpha));
			}
			else
			{
				info.SetAlpha(LERP(50.f, 0.f, fLerpAlpha));
			}

			if(m_lastFrameCount <= count)
			{
				info.SetVisible(true);
			}

			if(point.m_dirty & CHUD_InterestPoints::SInterestPoint::eDF_PosX)
			{
				info.SetX(clampedX * ((float)pIcon->GetWidth()-m_xOffset) + m_xOffset*0.5f);
			}

			if(point.m_dirty & CHUD_InterestPoints::SInterestPoint::eDF_PosY)
			{
				info.SetY(clampedY * (float)pIcon->GetHeight());
			}

			if(point.m_dirty & CHUD_InterestPoints::SInterestPoint::eDF_Depth)
			{
				if(point.m_depth > 0.0f)
				{
					info.SetZ(CHUDUtils::GetIconDepth(point.m_depth));
				}
			}

			if(info.IsAnyFlagSet() || point.m_dirty & CHUD_InterestPoints::SInterestPoint::eDF_Icon)
			{
				m_icons[count]->SetDisplayInfo(info);
				CRY_TODO(29, 07, 2010, "Create for this an own propper dirty flag");

				m_icons[count]->GotoAndStop(point.m_objective);

				if(point.m_objective == eOT_Primary)
				{
					if(pVisTable && pVisTable->CanLocalPlayerSee(point.m_entity, 1))
					{
						m_innerIcons[count]->GotoAndStop(1);
					}
					else
					{
						m_innerIcons[count]->GotoAndStop(2);
					}
				}
			}


			if(point.m_dirty & CHUD_InterestPoints::SInterestPoint::eDF_Size)
			{
				info.Clear();

				info.SetXScale(100.0f * point.m_screenSize);
				info.SetYScale(100.0f * point.m_screenSize);

				m_arrows[count]->SetDisplayInfo(info);
				m_innerIcons[count]->SetDisplayInfo(info);
			}


			info.Clear();

			if(clamped)
			{
				const Vec2 center(50.0f, 50.0f);
				const Vec2 dir = (point.m_screenPos - center);
				float rot = atan2_tpl(dir.x, dir.y);
				info.SetRotation(180.0f + RAD2DEG(-rot));
			}
			
			info.SetVisible(clamped);
			m_arrows[count]->SetDisplayInfo(info);

			if(point.m_dirty & CHUD_InterestPoints::SInterestPoint::eDF_Distance)
			{
				CryFixedStringT<16> distanceTmp;
				distanceTmp.Format("%.1f", point.m_distance);
				CryFixedWStringT<16> distance = CHUDUtils::LocalizeStringW("@ui_distance_m", distanceTmp.c_str());
				m_icons[count]->SetMember("Distance", SFlashVarValue(distance.c_str()));
			}

			if(point.m_dirty & CHUD_InterestPoints::SInterestPoint::eDF_Index)
			{
				m_icons[count]->SetMember("Secondary_Number", SFlashVarValue(point.m_secondaryIndex + 1));
			}

			if(point.m_dirty & CHUD_InterestPoints::SInterestPoint::eDF_Blinking)
			{
				const bool blinking = m_highlightPrimaryObjectives > 0.0f;
				m_innerIcons[count]->SetMember("isBlinking", blinking);
			}


			point.m_dirty = CHUD_InterestPoints::SInterestPoint::eDF_None;
			++count;
		}
		else if(isInFront)
		{
			x *= 800.0f;
			y *= 600.0f;
			p2DRenderUtils->PreRender();
			ColorF color(1.0f, 1.0f, 1.0f, 0.3f);
			ColorF hackableColor(1.0f, 1.0f, 1.0f, 1.0f);
			ITexture* texture = (point.m_tagged) ? m_pIconsScanned[point.m_iconType] : m_pIcons[point.m_iconType];
			ITexture* additionalTexture = NULL;

			if(point.m_hackableVisualState!=eHackableVisualState_None && m_visorActive)
			{
				additionalTexture = (point.m_hackableVisualState == eHackableVisualState_CanHack) ? m_pHackableIcon : m_pNotHackableIcon;
			}

			if(texture)
			{
				if(point.m_iconType >= eIconType_AmmoBox && point.m_iconType < eIconType_NumIcons)
				{
					y -= ICON_SIZE * 0.25f;
					color.a = 1.0f;
				}
				else if(point.m_iconType == eIconType_EnemyGreen || point.m_iconType == eIconType_EnemyOrange || point.m_iconType == eIconType_EnemyRed)
				{
					color.a = 0.8f;
				}

				Vec2 size = m_sizeRatio * point.m_screenSize * 0.5f;

				if(point.m_depth <= 0.0f)
				{
					TDepths::iterator iter = m_lastValidDepths.find(point.m_entity);
					if(iter != m_lastValidDepths.end())
					{
						point.m_depth = iter->second;
					}
				}
				else
				{
					m_lastValidDepths[point.m_entity] = point.m_depth;
				}

				const float sizeX = size.x*800.0f;
				const float sizeY = -size.y*600.0f;


				float centeredX = x - 0.5f * sizeX;
				float centeredY = y - 0.5f * sizeY;
				if(isHeadBone)
				{
					centeredY = y - 0.25f * sizeY;
				}

				if(!m_turretSatelliteActive)
				{
					p2DRenderUtils->DrawImageStereo(texture->GetTextureID(), centeredX, centeredY, sizeX, sizeY, 0, color, 0.0f, 0.0f, 1.0f, 1.0f, point.m_depth);
					if(additionalTexture)
					{
						centeredX -= sizeX * 0.5f;
						centeredY -= sizeY * 0.5f;
						p2DRenderUtils->DrawImageStereo(additionalTexture->GetTextureID(), centeredX, centeredY, sizeX*2.0f, sizeY*2.0f, 0, hackableColor, 0.0f, 0.0f, 1.0f, 1.0f, point.m_depth);
					}
				}
			}
			else
			{
				p2DRenderUtils->DrawLine(x-5, y-5, x-5, y+5, color);
				p2DRenderUtils->DrawLine(x-5, y+5, x+5, y+5, color);
				p2DRenderUtils->DrawLine(x+5, y+5, x+5, y-5, color);
				p2DRenderUtils->DrawLine(x+5, y-5, x-5, y-5, color);
			}
			p2DRenderUtils->PostRender();
		}

	}

	p2DRenderUtils->PreRender();
	p2DRenderUtils->Draw2dImageList();
	p2DRenderUtils->PostRender();


	pLayoutMgr->SetState(previousState);

	for(int i = count; i<m_lastFrameCount; ++i)
	{
		m_icons[i]->SetVisible(false);
	}

	m_lastFrameCount = count;
}



int CHUD_InterestPoints::GetNearestToCenter()
{
	int count = 0;

	Vec2 center(50.0f, 50.0f);

	int nearestToCenter = -1;
	float nearestSquaredDistanceToCenter = 99999.9f;

	m_nearestToCenterTacticalInfo = NULL;
	EntityId nearestEntity = 0;

	bool objective = false;
	bool lookAtInfo = false;
	m_bIsObjective = false;

	const int size = m_interestPoints.size();
	for(int i=0; i<size; ++i)
	{
		SInterestPoint& point = m_interestPoints[i];
		Vec2 distToCenter = (point.m_screenPos - center);
		if(abs(distToCenter.x) < m_maxDistanceToCenter.x && abs(distToCenter.y) < m_maxDistanceToCenter.y)
		{
			float squaredDistanceToCenter = (point.m_screenPos - center).GetLength2();
			if(squaredDistanceToCenter < nearestSquaredDistanceToCenter)
			{
				nearestSquaredDistanceToCenter = squaredDistanceToCenter;
				nearestToCenter = i;
			}
		}
	}
	
	CHUDTacticalInformations* pTacInfo = g_pGame->GetHUD()->GetTacticalInfo();

	if(nearestToCenter != -1)
	{
		SInterestPoint& point = m_interestPoints[nearestToCenter];

		m_nearestToCenterTacticalInfo = pTacInfo->Get(point.m_tacticalInfoClass, point.m_entity, true);
		if (m_nearestToCenterTacticalInfo)
		{
			lookAtInfo = true;
			m_bIsObjective = point.m_objective != eOT_None;
		}
		nearestEntity = point.m_entity;
		objective = point.m_objective != eOT_None;
	}

	if(!nearestEntity && m_lookAt)
	{
		if(IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_lookAt))
		{
			if(IEntityClass* pClass = pEntity->GetClass())
			{
				if(!stl::find(m_ignoreClasses, pClass))
				{
					m_nearestToCenterTacticalInfo = pTacInfo->GetByEntityID(m_lookAt);
					if(m_nearestToCenterTacticalInfo != NULL)
					{
						nearestEntity = m_lookAt;
						nearestToCenter = -1;
					}
				}
			}
		}
	}

	if(nearestEntity != m_nearestEntityToCenter)
	{
		m_nearestEntityToCenter = nearestEntity;
		SHUDEvent centerIconEvent(eHUDEvent_OnCenterEntityChanged);
		centerIconEvent.AddData(SHUDEventData((int)nearestEntity));
		CHUDEventDispatcher::CallEvent(centerIconEvent);

		m_nearestScannableEntityToCenter = nearestEntity;
		SHUDEvent centerScannableEvent(eHUDEvent_OnCenterEntityScannableChanged);
		centerScannableEvent.AddData(SHUDEventData((int)nearestEntity));
		CHUDEventDispatcher::CallEvent(centerScannableEvent);

		m_contextualInfo.SetTarget(objective ? 0 : nearestEntity);

		// Need to make sure tactical info is updated
		m_dirty |= CHUD_InterestPoints::eDF_Info;
	}
	else if (m_nearestScannableEntityToCenter != nearestEntity && m_lastFrameNearestToCenter == -1 && nearestToCenter != -1) // Case where your ONLY looking at entity then move slightly so your now in the hexxagon
	{
		SHUDEvent event(eHUDEvent_OnCenterEntityScannableChanged);

		event.AddData(SHUDEventData((int)nearestEntity));
		CHUDEventDispatcher::CallEvent(event);
	}
	else if (m_nearestScannableEntityToCenter != nearestEntity && m_lastFrameNearestToCenter != -1 && nearestToCenter == -1) // Reverse case where moving out of the hexxagon but still looking at the entity
	{
		SHUDEvent event(eHUDEvent_OnCenterEntityScannableChanged);
		event.AddData(SHUDEventData(0));
		CHUDEventDispatcher::CallEvent(event);
	}


	return nearestToCenter;
}



void CHUD_InterestPoints::QueryMissionObjectives()
{
	CHUDMissionObjectiveSystem *pMOSystem = g_pGame->GetMOSystem();
	if(!pMOSystem)
		return;

	const Vec3& clientPos = CHUDUtils::GetClientPos();

	m_secondaryObjectiveCount = 0;

	const std::vector<CHUDMissionObjective> &objectives = pMOSystem->GetObjectives();
	int numObjectives = objectives.size();
	for(int o = 0; o < numObjectives; ++o)
	{
		const CHUDMissionObjective &obj = objectives[o];

		if(obj.GetStatus() != CHUDMissionObjective::ACTIVATED)
			continue;

		const EntityId trackedEntity = obj.GetTrackedEntity();
		IEntity *pEntity = gEnv->pEntitySystem->GetEntity(trackedEntity);
		if(!pEntity)
			continue;

		SInterestPoint point;

		const CTacticalManager::TInterestPoints& points = g_pGame->GetTacticalManager()->GetTacticalPoints(CTacticalManager::eTacticalEntity_Objectives);

		bool found = false;
		CTacticalManager::TInterestPoints::const_iterator it = points.begin();
		CTacticalManager::TInterestPoints::const_iterator end = points.end();
		for(; it!=end; ++it)
		{
			const CTacticalManager::STacticalInterestPoint &entry = (*it);
			if(entry.m_entityId == trackedEntity)
			{
				point.m_scanned = entry.m_scanned;
				point.m_tagged = entry.m_tagged;
				found = true;
				break;
			}
		}

		if(!found)
		{
			point.m_scanned = CTacticalManager::eScanned_None;
			point.m_tagged = false;
			g_pGame->GetTacticalManager()->AddEntity(trackedEntity, CTacticalManager::eTacticalEntity_Objectives);
			continue;
		}

		const bool isSecondary = obj.IsSecondary();

		if(isSecondary && !m_visorActive && point.m_tagged==CTacticalManager::eScanned_None)
		{
			continue;
		}

		point.SetBlinking(m_highlightPrimaryObjectives > 0.0f);

		float fDist = (pEntity->GetPos() - CHUDUtils::GetClientPos()).GetLengthSquared();
		bool bInRange = false;
		if( CHUD* pHud = g_pGame->GetHUD() )
		{
			if( CHUDCVars* pCvars = pHud->GetCVars() )
			{
				float cvarDistance = pCvars->hud_ObjectiveRangeDistance + 10.f;
				bInRange = (fDist <= (cvarDistance * cvarDistance));
			}
		}

		if(m_highlightPrimaryObjectives<=0.0f)
		{
			if((point.m_scanned==CTacticalManager::eScanned_None) && !m_visorActive)
			{
				if (!bInRange)
				{
					continue;
				}
			}
		}

		point.m_entity = pEntity->GetId();
		if(isSecondary)
		{
			point.SetIndex(m_secondaryObjectiveCount);
			++m_secondaryObjectiveCount;
			point.m_objective = eOT_Secondary;
		}
		else
		{
			point.m_objective = eOT_Primary;
		}

		AABB box;
		pEntity->GetWorldBounds(box);
		const Vec3 worldPos = box.GetCenter();
		point.SetDistance(clientPos.GetDistance(worldPos));
		point.SetWorldPos(worldPos);

		point.m_tacticalInfoClass = obj.GetID();
		
		CHUDTacticalInformations* pTacInfo = g_pGame->GetHUD()->GetTacticalInfo();
		if(!pTacInfo->Get(point.m_tacticalInfoClass.c_str(), point.m_entity, false))
		{
			pTacInfo->Add(point.m_tacticalInfoClass.c_str(), obj.GetShortDescription(), obj.GetMessage(), "");
		}

		m_interestPoints.push_back(point);
	}
}



void CHUD_InterestPoints::QueryAllInterestPoints()
{
	QueryInterestPointsType(CTacticalManager::eTacticalEntity_Item, GetGameConstCVar(hud_InterestPoints_ScanDistance_Items));
	QueryInterestPointsType(CTacticalManager::eTacticalEntity_Ammo, GetGameConstCVar(hud_InterestPoints_ScanDistance_Ammo));

	bool eodPackageActive = false;

	if(CSPPerkDistribution* pPerkDistribution = CSPPerkDistribution::GetInstance())
	{
		uint32 moduleId = pPerkDistribution->GetModuleIdByName("EODPackage");
		if(moduleId != INVALID_PERKS_MODULE_ID)
		{
			IF_UNLIKELY(pPerkDistribution->IsModuleEnabled(moduleId))
			{
				eodPackageActive = true;
				QueryInterestPointsType(CTacticalManager::eTacticalEntity_Hazard, GetGameConstCVar(hud_InterestPoints_ScanDistance_Hazards), true);
			}
		}
	}
	QueryInterestPointsType(CTacticalManager::eTacticalEntity_Explosive, GetGameConstCVar(hud_InterestPoints_ScanDistance_Explosives), eodPackageActive);
	QueryInterestPointsType(CTacticalManager::eTacticalEntity_AlienBattery, GetGameConstCVar(hud_InterestPoints_ScanDistance_AlienBatteries));

	if(!gEnv->bMultiplayer)
	{
		QueryInterestPointsType(CTacticalManager::eTacticalEntity_Unit, GetGameConstCVar(hud_InterestPoints_ScanDistance_Units));
		QueryInterestPointsType(CTacticalManager::eTacticalEntity_Arrow, GetGameConstCVar(hud_InterestPoints_ScanDistance_Arrows));
	}

	QueryInterestPointsType(CTacticalManager::eTacticalEntity_Vehicle, GetGameConstCVar(hud_InterestPoints_ScanDistance_Vehicles));
	QueryInterestPointsType(CTacticalManager::eTacticalEntity_Story, GetGameConstCVar(hud_InterestPoints_ScanDistance_Story));

	// Custom types can be shown when the visor is off only if they were scanned
	const CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
	CRY_ASSERT(pCvars != NULL);

	QueryInterestPointsType(CTacticalManager::eTacticalEntity_Custom, pCvars->hud_InterestPointsPingDistance);
}

void CHUD_InterestPoints::QueryInterestPointsType(const CTacticalManager::ETacticalEntityType type, const float distance, const bool showOutOfVisor /*= false*/)
{
	const Vec3& clientPos = CHUDUtils::GetClientPos();

	const CTacticalManager::TInterestPoints& points = g_pGame->GetTacticalManager()->GetTacticalPoints(type);

	const float distanceSq = distance*distance;

	CHUDTacticalInformations* pTacInfo = g_pGame->GetHUD()->GetTacticalInfo();

	CTacticalManager::TInterestPoints::const_iterator it = points.begin();
	CTacticalManager::TInterestPoints::const_iterator end = points.end();
	for(; it!=end; ++it)
	{
		const CTacticalManager::STacticalInterestPoint &entry = (*it);

		if( !m_visorActive && 
				!entry.m_tagged && 
				!m_turretSatelliteActive &&
				!showOutOfVisor)
			continue;

		SInterestPoint point;
		if(QueryInterestPoint(point, entry, gEnv->pEntitySystem->GetEntity(entry.m_entityId), clientPos, distanceSq))
		{
			point.m_scanned = entry.m_scanned;
			point.m_tagged = entry.m_tagged;
			point.m_objective = eOT_None;

			const uint8 overrideIconType = entry.m_overrideIconType;
			if (overrideIconType == eIconType_NumIcons) // Not overriding icon type
			{
			switch (type)
			{
			case CTacticalManager::eTacticalEntity_Unit:
				{
					point.m_iconType = eIconType_EnemyRed;

					if (!gEnv->bMultiplayer)
					{
						CActor* pActor = static_cast<CActor*>(gEnv->pGame->GetIGameFramework()->GetClientActor());

						if(pActor->IsFriendlyEntity(point.m_entity))
						{
							point.m_iconType = eIconType_Friendly;
						}
						else if (CGameAISystem* gameAISystem = g_pGame->GetGameAISystem())
						{
							const CAIAwarenessToPlayerHelper::VisorIconColor visorIconColor = gameAISystem->GetAIAwarenessToPlayerHelper().GetMarkerColorForAgent(entry.m_entityId);

							if (visorIconColor == CAIAwarenessToPlayerHelper::Red)
								point.m_iconType = eIconType_EnemyRed;
							else if (visorIconColor == CAIAwarenessToPlayerHelper::Orange)
								point.m_iconType = eIconType_EnemyOrange;
							else
								point.m_iconType = eIconType_EnemyGreen;
						}
					}

					break;
				}
			case CTacticalManager::eTacticalEntity_Hazard:
				{
					const STacticalInformation* pDef = pTacInfo->GetByEntityID(point.m_entity);
					if(!pDef)
					{
						pDef = pTacInfo->GetByClass(point.m_tacticalInfoClass);
					}
					point.m_iconType = pDef ? pDef->m_icon : eIconType_Hazard;
				}
				break;
			case CTacticalManager::eTacticalEntity_Explosive:
				{
					const STacticalInformation* pDef = pTacInfo->GetByEntityID(point.m_entity);
					point.m_iconType = pDef ? pDef->m_icon : eIconType_Explosive;
				}
				break;
			case CTacticalManager::eTacticalEntity_Arrow:
				{
					point.m_iconType = eIconType_Arrow;
				}
				break;
			case CTacticalManager::eTacticalEntity_AlienBattery:
				{
					point.m_iconType = eIconType_AlienBattery;
				}
				break;
			case CTacticalManager::eTacticalEntity_Item:
            {
              const STacticalInformation* pDef = pTacInfo->GetByClass(point.m_tacticalInfoClass);
              point.m_iconType = pDef ? pDef->m_icon : eIconType_Usable;
 
              if (point.m_iconType < eIconType_Weapons && point.m_scanned==CTacticalManager::eScanned_None && !m_visorActive) //This < is bad, try to figure out another way to do this
               {
                 continue;
               }
 
              break;
            }
			case CTacticalManager::eTacticalEntity_Story:
				{
					const STacticalInformation* pDef = pTacInfo->GetByClass(point.m_tacticalInfoClass);
					point.m_iconType = pDef ? pDef->m_icon : eIconType_Usable;
					break;
				}
			case CTacticalManager::eTacticalEntity_Vehicle:
				{
					point.m_iconType = eIconType_Usable;

				}
				break;
			case CTacticalManager::eTacticalEntity_Custom:
				{
					// Must be pinged in order to show
					if (!entry.m_pinged)
						continue;

					// If entry isn't tagged, then only shows when visor active, otherwise shows always
					if (!entry.m_tagged && !m_visorActive)
						continue;

					const STacticalInformation* pDef = pTacInfo->Get(point.m_tacticalInfoClass, point.m_entity, false);
					point.m_iconType = pDef ? pDef->m_icon : eIconType_Usable;
				}
				break;
			default:
				{
					const STacticalInformation* pDef = pTacInfo->GetByEntityID(point.m_entity);
					point.m_iconType = pDef ? pDef->m_icon : eIconType_Usable;
				}
				break;
			}
			}
			else // Overriding icon type
			{
				point.m_iconType = overrideIconType;
			}

			m_interestPoints.push_back(point);
		}
	}
}



bool CHUD_InterestPoints::QueryInterestPoint(SInterestPoint& outPoint, const CTacticalManager::STacticalInterestPoint &inEntry, IEntity* pEntity, const Vec3& clientPos, const float distanceSq)
{
	if(!pEntity)
		return false;

	if(pEntity->IsHidden())
		return false;

	bool bHasLinkedVehicle = false;
	IActor* pActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(pEntity->GetId());
	if (pActor != NULL && pActor->GetLinkedVehicle())
	{
		bHasLinkedVehicle = true;
	}
	if(pEntity->GetParent() && !bHasLinkedVehicle)
		return false;

	IEntityClass* pClass = pEntity->GetClass();
	if(!pClass)
		return false;

	IF_UNLIKELY(stl::find(m_ignoreClasses, pClass))
		return false;

	const EntityId entityId = pEntity->GetId();
	outPoint.m_entity = entityId;

	CTacticalManager* pTacticalManager = g_pGame->GetTacticalManager();
	CRY_ASSERT(pTacticalManager != NULL);

	bool isHeadBone = false;
	const Vec3& entityPos = pTacticalManager->GetTacticalIconWorldPos(entityId, pEntity, isHeadBone);

	const float fDistSqFromClientToObject = clientPos.GetSquaredDistance(entityPos);
	// Different cases need to distinguish for the hacking icons / used for msgs later on
	// 1. Hackable, in visible distance, line of sight, but not in hackable distance (Show visible hacking icon, msg will tell player to move closer)
	// 2. Hackable, in visible distance, no line of sight but scanned (Show visible hacking icon, msg will tell player need line of sight)
	// 3. Hackable, in visible distance, line of sight, and in hackable distance (Show can hack hacking icon, will tell player to press key to hack)
	// 4. Not hackable / not in visible distance / not in line of sight

	// If visual state is needs line of sight, will be checked in OnRayCastResult
	CHackingManager* pHackingManager = g_pGame->GetHackingManager();
	CRY_ASSERT(pHackingManager != NULL);
	EHackableVisualState hackableVisualState = pHackingManager->UpdateGeneralVisualHackingState(entityId, pEntity, fDistSqFromClientToObject, inEntry.m_scanned);
	outPoint.m_hackableVisualState = hackableVisualState;
	if (hackableVisualState == eHackableVisualState_None)
	{
		if(fDistSqFromClientToObject > distanceSq)
			return false;
	}

	outPoint.SetDistance(clientPos.GetDistance(entityPos));

	const char *description = NULL;

	SmartScriptTable properties;
	if(pEntity->GetScriptTable() && pEntity->GetScriptTable()->GetValue("Properties", properties))
	{
		ScriptAnyValue tacticalInfoAny;
		bool bFound = properties->GetValueAny( "TacticalInfo", tacticalInfoAny );
		if (bFound && tacticalInfoAny.type==ANY_TTABLE)
		{
			bFound = tacticalInfoAny.table->GetValue( "LookupName", description );
			if (!bFound) // Backwards compatible, remove after all levels exported
			{
				bFound = tacticalInfoAny.table->GetValue( "ui2_texture", description );
			}
		}
		else // Backwards compatible, remove after all levels exported
		{
			bFound = properties->GetValue("ui2_texture", description);
		}
	}
	
	if(!description)
	{
		description = pClass->GetName();
	}

	if(description)
		outPoint.m_tacticalInfoClass = description;

	return true;
}



void CHUD_InterestPoints::SetSuitMode(const ENanoSuitMode mode)
{
	m_contextualInfo.SetSuitMode(mode);
}



void CHUD_InterestPoints::PlayScannedAnim()
{
	m_dirty |= CHUD_InterestPoints::eDF_Info;

	CRY_TODO(9, 3, 2010, "Add some processing animation to the asset, so that the time until next query is covered.");
	m_attentionObject->GotoAndPlay("scanned");
	//			GetAsset("interestpoints")->SetVariable("Attention._visible", false);
}



void CHUD_InterestPoints::PlayTaggedAnim()
{
	PlayScannedAnim(); // Reuse scanned anim for now
}



CHUD_InterestPoints::SInterestPoint* CHUD_InterestPoints::GetInterestPoint(const EntityId entityId)
{
	Points::iterator iter = m_interestPoints.begin();
	const Points::const_iterator iterEnd = m_interestPoints.end();
	SInterestPoint* pFoundInterestPoint = NULL;

	for (; iter != iterEnd; ++iter)
	{
		SInterestPoint& interestPoint = *iter;
		if (interestPoint.m_entity == entityId)
		{
			pFoundInterestPoint = &interestPoint;
			break;
		}
	}

	return pFoundInterestPoint;
}



void CHUD_InterestPoints::UpdateResolutionDependentData(const float width, const float height)
{
	m_edge.x = (OBJECTIVES_MIN_PIXEL_FROM_EDGE * __fres(width));
	m_edge.y = (OBJECTIVES_MIN_PIXEL_FROM_EDGE * __fres(height));

	m_sizeRatio.x = ICON_SIZE * __fres(width);
	m_sizeRatio.y = ICON_SIZE * __fres(height);
}
