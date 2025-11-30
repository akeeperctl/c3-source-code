#include "StdAfx.h"
#include "HUD_Crosshair.h"

#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUD_BootSystem.h"

#include "IActorSystem.h"
#include "IItemSystem.h"
#include "GameCVars.h"
#include "IGameFramework.h"
#include "GameRules.h"
#include "PerkDbgDisplay.h"
#include "IAIObject.h"
#include "GameCodeCoverage/GameCodeCoverageTracker.h"
#include "Single.h"
#include "FireMode.h"
#include "FireModeParams.h"
#include "Cry_Math.h"
#include "AlienGunshipManager.h"
#include "HUD/HUDUtils.h"
#include "HUDEventWrapper.h"
#include "Player.h"
#include "Nodes/HUDNodes.h"
#include "IVehicleSystem.h"

//////////////////////////////////////////////////////////////////////////

#if ENABLE_HUD_EXTRA_DEBUG
#include "HUD/HUDEventWrapper.h"
#define CrossHairDebug(...) { if( g_pGame->GetHUD()->GetCVars()->hud_Crosshair_debug ) { CryWatch( string().Format("<HUD:Crosshair> " __VA_ARGS__).c_str() ); } }
#else
#define CrossHairDebug(...) {}
#endif // ENABLE_HUD_EXTRA_DEBUG

//////////////////////////////////////////////////////////////////////////

#define GRENADE_EXPLODETIME 4.0f
#define GRENADE_EXPLODEWARNINGTIME 2.0f

CHUD_Crosshair::CHUD_Crosshair()
: m_rootObj(NULL)
, m_hitObj(NULL)
, m_friendlyFireObj(NULL)
, m_nanobow(NULL)
, m_fadeReasons(eFadeCrosshair_None)
, m_spread(0.0f)
, m_opacity(0.0f)
, m_targetHitTimerLength(0.0f)
, m_targetHitTime(0.0f)
, m_fBlinkTimer(0.0f)
, m_fTotalBlinkDuration(0.0f)
, m_fStartBlinkOutRate(0.0f)
, m_fEndBlinkOutRate(0.0f)
, m_fStartBlinkInRate(0.0f)
, m_fEndBlinkInRate(0.0f)
, m_fLastBlinkTime(0.0f)
, m_hitIndicatorShouldFadeOut(1)
, m_cantShoot_t(0.0f)
, m_cantShoot_fmult(0.0f)
, m_crosshair(eHCH_None)
, m_targetType(eTT_None)
, m_enemyToLockOnTo(0)
, m_weaponEntity(0)
, m_timeLockedOnEnemy(0.0f)
, m_previousBowCharge(-1.f)
#if ENABLE_HUD_EXTRA_DEBUG
, m_weaponSpread(0.0f)
#endif
, m_dirty(eDF_All)
, m_hideReasons(eHCR_None)
, m_queuedRayID(0)
, m_forcedOff(false)
, m_bCurrentlyBlinkedOut(false)
, m_bGrenadeThrowInProgress(false)
, m_bAlreadyShownGrenadeExplodeWarning(false)
, m_bShowingNeutralVehicleHit(false)
, m_bShowingShieldHit(false)
// rest of member are Reset()
{

	Reset();

	for(int i = 0; i < eHUDEventHT_numTypes; i++)
	{
		m_hitIndicatorTime[i] = 0.5f;
	}

	REGISTER_CVAR2("hud_CrosshairHitIndicatorTime", &m_hitIndicatorTime[eHUDEventHT_Bullet], (gEnv->bMultiplayer?0.15f:0.5f), 0, "time that the 'you hit a target' indicator is shown for a bullet hit");
	REGISTER_CVAR2("hud_CrosshairExplosionHitIndicatorTime", &m_hitIndicatorTime[eHUDEventHT_Explosive], 0.5f, 0, "time that the 'you hit a target' indicator is shown for an explosion");
	REGISTER_CVAR2("hud_CrosshairHitIndicatorFade", &m_hitIndicatorShouldFadeOut, 1, 0, "Should the 'you hit a target' indicator fade out over time.");

	for( int i=0; i<k_numberCrosshairs; i++ )
	{
		m_crosshairObj[i] = NULL;
		m_crosshairDI[i].Clear();
	}
}



CHUD_Crosshair::~CHUD_Crosshair()
{
	if (m_queuedRayID != 0)
	{
		g_pGame->GetRayCaster().Cancel(m_queuedRayID);
	}
	m_queuedRayID = 0;

	IConsole *pConsole = gEnv->pConsole;
	if (pConsole)
	{
		pConsole->UnregisterVariable("hud_CrosshairHitIndicatorTime");
		pConsole->UnregisterVariable("hud_CrosshairExplosionHitIndicatorTime");
		pConsole->UnregisterVariable("hud_CrosshairHitIndicatorFade");
	}
}

void CHUD_Crosshair::Reset( void )
{
	const bool proMode = gEnv->bMultiplayer && g_pGameCVars->g_modevarivar_proHud;

	m_crosshairstats.Reset();

	m_dirty = CHUD_Crosshair::eDF_All;
	m_spread = 0.0f;
	m_opacity = 1.0f;
	// Keep the c-h hidden for pro-mode.
	m_crosshair = (proMode) ? eHCH_None : eHCH_Normal;
	m_targetType = CHUD_Crosshair::eTT_None;
	m_targetHitTimerLength = 0.f;
	m_targetHitTime = 0.f;
	m_hitIndicatorShouldFadeOut = 1;
	m_cantShoot_t = 0.0f;
	m_cantShoot_fmult = 0.0f;
	m_hideReasons = eHCR_None;
	m_enemyToLockOnTo = 0;
	m_weaponEntity = 0;
	m_timeLockedOnEnemy = -1.0f;
	m_crosshairDepth = 10.0f;
	m_crosshairTargetDepth = 10.0f;
	m_targetHitTimeMultiplier = 1.0f;

	m_rootDI.Clear();
	m_rootDI.SetAlpha(100.0f);

	for( int i=0; i<k_numberCrosshairs; i++ )
	{
		m_crosshairDI[i].SetAlpha(100.0f);
	}
}

void CHUD_Crosshair::Init( void )
{
	IHUDAsset* pAsset = GetAsset("crosshair");	

	HUD_FLASHVAROBJ_REG( pAsset, "Crosshair_Root",              m_rootObj);
	HUD_FLASHVAROBJ_REG( pAsset, "Crosshair_Root.Hit",          m_hitObj );
	HUD_FLASHVAROBJ_REG( pAsset, "Crosshair_Root.FriendlyFire", m_friendlyFireObj );

	if( !g_pGameCVars->g_modevarivar_proHud )
	{
		for( int i=0; i<k_numberCrosshairs; i++ )
		{
			const int crosshairType = i+1; // types are 1 based
			const int crosshairsFrameNumber = (int)crosshairType + 1; // crosshair frames start at 2 but next to each other on frame 3 & 4.
																																// will need to update if frames shift around in flash
			m_rootObj->GotoAndStop( crosshairsFrameNumber );
			pAsset->Update(1.0f);
			HUD_FLASHVAROBJ_REG( pAsset, "Crosshair_Root.Crosshair", m_crosshairObj[i] );

			if(crosshairType == eHCH_Nanobow)
			{
				HUD_FLASHVAROBJ_REG( pAsset, "Crosshair_Root.Crosshair.CrosshairLines.Nanobow", m_nanobow );
			}
		}
	}

	m_friendlyFireObj->SetVisible(false);
	m_rootObj->GotoAndStop(1);
	m_rootObj->Invoke1("setEnemyHit", false);
}

void CHUD_Crosshair::PreDelete( void )
{
	HUD_FLASHOBJ_SAFERELEASE( m_rootObj );
	HUD_FLASHOBJ_SAFERELEASE( m_friendlyFireObj );
	HUD_FLASHOBJ_SAFERELEASE( m_hitObj );

	for( int i=0; i<k_numberCrosshairs; i++ )
	{
		HUD_FLASHOBJ_SAFERELEASE( m_crosshairObj[i] );
	}

	HUD_FLASHOBJ_SAFERELEASE( m_nanobow );
}

void CHUD_Crosshair::OnHUDEvent(const SHUDEvent& event)
{
	switch(event.eventType)
	{
	case eHUDEvent_FadeCrosshair:
		{
			assert(!g_pGameCVars->g_modevarivar_proHud);
			const float to    = event.GetData(0).GetFloat();
			const float time  = event.GetData(1).GetFloat();
			const float delay = event.GetData(2).GetFloat();
			const EFadeCrosshairFlags eFadeReason = (EFadeCrosshairFlags)event.GetData(3).GetInt();
			FadeCrosshair( to, time, delay, eFadeReason );
		}
		break;
	case eHUDEvent_OnFireModeChanged:
		{
			assert(!g_pGameCVars->g_modevarivar_proHud);
			IWeapon* pWeapon = (IWeapon*)event.GetData(0).GetPtr();
			const int currentFireMode = event.GetData(1).GetInt();
			SetWeapon(pWeapon, currentFireMode);
			break;
		}
	case eHUDEvent_OnLookAtChanged :
		{
			assert(!g_pGameCVars->g_modevarivar_proHud);
			const EntityId newLookAt = (EntityId)event.GetData(0).GetInt();
			SetLookAtTarget(newLookAt);
		}
		break;
	case eHUDEvent_OnHitTarget :
		{
			const EGameRulesTargetType targetType = static_cast<EGameRulesTargetType>( event.GetData(0).GetInt() );
			const EHUDEventHitType hitType = static_cast<EHUDEventHitType>( event.GetData(1).GetInt() );
			OnHitTarget(targetType, hitType);
		}
		break;
	case eHUDEvent_OnCrosshairModeChanged:
		{
			CWeapon::EWeaponCrosshair mode = (CWeapon::EWeaponCrosshair)event.GetData(0).GetInt();
			OnCrosshairModeChanged(mode);
		}
		break;
	case eHUDEvent_ForceCrosshairType:
		{
			IWeapon* pWeapon					= (IWeapon*)event.GetData(0).GetPtr();
			ECrosshairTypes crossType = (ECrosshairTypes)event.GetData(1).GetInt();
			SetWeapon(pWeapon,0,true,crossType);
		}
		break;
	case eHUDEvent_CantFire :
		{
			assert(!g_pGameCVars->g_modevarivar_proHud);
			// set up a pulsing time
			// currently this is for the `under the radar` tier 2 perk only, 
			// but the in params _can_ be move to the hud event caller (should all be in SHUDEventWrapper.h).
			const bool bMultiplayer = gEnv->bMultiplayer;
			CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
			const float time = pCvars->hud_Crosshair_underradar_flashtime;
			if (m_cantShoot_t <= 0.0f) // Event could be fired multiple times
			{
				const float invfreq = (time==0.0f) ? 0.0f : __fres(time) * pCvars->hud_Crosshair_underradar_flashcount;			
				m_cantShoot_t = time;
				m_cantShoot_fmult = (float)g_PI2 * invfreq;

				bool bCrosshairEnabled = true;
				CHUD* pHUD = g_pGame->GetHUD();
				if (pHUD)
				{
					if (!bMultiplayer)
					{
						bCrosshairEnabled = (pHUD->GetCVars()->hud_Crosshair != 0) && (pHUD->GetCVars()->hud_CrosshairDifficulty != 0);
					}
					else // Don't want crosshair disabled after playing sp difficulty which hides crosshair
					{
						bCrosshairEnabled = pHUD->GetCVars()->hud_Crosshair != 0;
					}
				}

				m_friendlyFireObj->SetVisible( bCrosshairEnabled );
			}
			else
			{
				if (!bMultiplayer) // Want SP one to be continuous without blinking
				{
					m_cantShoot_t = time;
				}
			}
		}
		break;
	case eHUDEvent_HUDBoot:
		{
			const EBootableSystemAction state = static_cast<EBootableSystemAction>(event.GetData(0).GetInt());
			if(state==eBootAction_Malfunction)
			{
				const CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
				assert(pCvars);
				m_targetHitTimeMultiplier = pCvars->hud_CrosshairHitIndicator_AfterSuitFailFadeoutMultiplier;
			}
			else 
			{
				//eBootAction_NormalState,
				//eBootAction_Boot,
				//eBootAction_Destroy,
				//eBootAction_Malfunction,
				//eBootAction_Logoff,
				//eBootAction_Hidden,
				m_targetHitTimeMultiplier = 1.0f;
			}
		}
		break;
	case eHUDEvent_OnSuitMenuOpened :
		assert(!g_pGameCVars->g_modevarivar_proHud);
		UpdateCrosshairVisibilityBecause(eHCR_SuitMenuOpened,eCV_CrosshairHide);
		break;
	case eHUDEvent_OnSuitMenuClosed :
		assert(!g_pGameCVars->g_modevarivar_proHud);
		UpdateCrosshairVisibilityBecause(eHCR_SuitMenuOpened,eCV_CrosshairShow);
		break;
	case eHUDEvent_OnPrepareItemSelected :
	case eHUDEvent_OnItemSelected :
	case eHUDEvent_OnReloaded :
		assert(!g_pGameCVars->g_modevarivar_proHud);
		CRY_TODO(4, 2, 2010, "Fix the missing EndReload (or ReloadInterrupted) event in Weapon directly.");
		UpdateCrosshairVisibilityBecause(eHCR_Reloading,eCV_CrosshairShow);
		break;
	case eHUDEvent_OnStartReload :
		assert(!g_pGameCVars->g_modevarivar_proHud);
		if( g_pGame->GetHUD()->GetCVars()->hud_CrosshairHideOnReload )
		{
			UpdateCrosshairVisibilityBecause(eHCR_Reloading,eCV_CrosshairHide);
		}
		break;
	case eHUDEvent_OnUseLedge:
		{
			assert(!g_pGameCVars->g_modevarivar_proHud);
			UpdateCrosshairVisibilityBecause(eHCR_UsingLedge, event.GetData(0).GetBool()?eCV_CrosshairHide:eCV_CrosshairShow);
		}
		break;
	case eHUDEvent_OnBlind :
		assert(!g_pGameCVars->g_modevarivar_proHud);
		m_rootDI.SetAlpha( event.GetData(0).GetFloat()*100.0f );
		m_dirty |= eDF_SetDisplayInfo;
		break;
	case eHUDEvent_OnEndBlind :
		assert(!g_pGameCVars->g_modevarivar_proHud);
		m_rootDI.SetAlpha( 100.0f );
		m_dirty |= eDF_SetDisplayInfo;
		break;
	case eHUDEvent_OnSpawn :
		assert(!g_pGameCVars->g_modevarivar_proHud);
		Reset();
		break;
	case eHUDEvent_OnKillCamStopPlay:
		{
			assert(!g_pGameCVars->g_modevarivar_proHud);
			IActor* pActor = g_pGame->GetIGameFramework()->GetClientActor();
			IItem* pItem = pActor ? pActor->GetCurrentItem() : NULL;
			IWeapon* pWeapon = pItem ? pItem->GetIWeapon() : NULL;
			const int curFireModeId = pWeapon ? pWeapon->GetCurrentFireMode() : -1;
			SetWeapon(pWeapon, curFireModeId);
		}
		break;
	case eHUDEvent_OnCrosshairVisibilityChanged:
		{
			m_dirty |= eDF_Visibility;
		}
		break;
	case eHUDEvent_OnGrenadeThrow:
		{
			const bool bThrowStart = event.GetData(0).GetBool();
			m_bGrenadeThrowInProgress = bThrowStart;
			if (bThrowStart)
			{
				CHUD* pHUD = g_pGame->GetHUD();
				CRY_ASSERT(pHUD != NULL);
				CHUDCVars* pHUDCVars = pHUD->GetCVars();
				CRY_ASSERT(pHUDCVars != NULL);

				SetCrosshairBlinking(GRENADE_EXPLODETIME,
														 pHUDCVars->hud_Crosshair_blinkout_startrate,
														 pHUDCVars->hud_Crosshair_blinkout_endrate,
														 pHUDCVars->hud_Crosshair_blinkin_startrate,
														 pHUDCVars->hud_Crosshair_blinkin_endrate);
				
				m_bAlreadyShownGrenadeExplodeWarning = false;
			}
			else
			{
				EndCrosshairBlinking();
			}
		}
		break;
	case eHUDEvent_OnLocalPlayerDeath:
		{
			CHUDFaderObject* pObj = g_pGame->GetHUD()->GetFader();
			if (pObj != NULL && pObj->HasFaderActive())
			{
				UpdateCrosshairVisibilityBecause(eHCR_Dead,eCV_CrosshairHide);	// Cleared by Reset() on player respawn.
				m_crosshairstats.visible = false;
				SetVisible(false);
			}
		}
		break;
	case eHUDEvent_OnBowChargeValueChanged:
		{
			float chargeValue = event.GetData(0).GetFloat();
			if(m_previousBowCharge != chargeValue)
			{
				if(chargeValue > 0.f && chargeValue < 1.f)
				{				
					int newFrame = (int)(100.f * chargeValue) + 2; //Charge anim starts from frame 2 and goes to 102.
					m_nanobow->GotoAndStop(newFrame);
				}
				else if(chargeValue == 0.f)
				{
					m_nanobow->GotoAndStop("Idle");
				}
				else if(chargeValue == 1.f)
				{
					m_nanobow->GotoAndStop("Lock");
				}

				m_previousBowCharge = chargeValue;
			}
		}
		break;
	case eHUDEvent_OnBowFired:
		{
			m_nanobow->GotoAndPlay("Release");
			m_previousBowCharge = 0.f;
		}
		break;
	case eHUDEvent_OnVehiclePlayerEnter:
		{
			if(!gEnv->bMultiplayer)
			{
				UpdateCrosshairVisibilityBecause(eHCR_SinglePlayerVehicle, eCV_CrosshairHide);
			}

			IGameFramework* pGameFramework = g_pGame->GetIGameFramework();
			const EntityId vehicleId = (EntityId)event.GetData(0).GetInt();
			const EntityId playerId = pGameFramework->GetClientActorId();
			if(IVehicle* pVehicle = pGameFramework->GetIVehicleSystem()->GetVehicle(vehicleId))
			{
				const EntityId weaponId = pVehicle->GetWeaponId(0);
				if(IItem* pItem = pGameFramework->GetIItemSystem()->GetItem(weaponId))
				{
					if(IWeapon* pWeapon = pItem->GetIWeapon())
					{
						const int curFireModeId = pWeapon ? pWeapon->GetCurrentFireMode() : -1;
						SetWeapon(pWeapon,curFireModeId);
					}
				}
			}
		}
		break;
	case eHUDEvent_OnVehiclePlayerLeave:
		{
			if(!gEnv->bMultiplayer)
			{
				const IActor* pClientActor = g_pGame->GetIGameFramework()->GetClientActor();
				if(pClientActor)
				{
					IItem* pItem = pClientActor->GetCurrentItem();
					if(pItem)
					{
						IWeapon* pWeapon = pItem->GetIWeapon();
						if(pWeapon)
						{
 							SetWeapon(pWeapon, pWeapon->GetCurrentFireMode());
						}
					}
				}
				UpdateCrosshairVisibilityBecause(eHCR_SinglePlayerVehicle, eCV_CrosshairShow);
			}
		}
		break;
	case eHUDEvent_OnHUDReload:
		{
			m_crosshairstats.Reset();
			m_hideReasons = eHCR_None;
			m_dirty = eDF_All;
		}
		break;
	default :
		HUDWarning( "HUD: Unhandled event for crosshair!" );
	}
}

void CHUD_Crosshair::Update(float frameTime)
{

	uint16 nextDirtyFlags = CHUD_Crosshair::eDF_None;

	if( !g_pGameCVars->g_modevarivar_proHud )
	{
		// most common branch
	}
	else
	{
		// pro mode specific code.
		assert(m_crosshair==eHCH_None);

		UpdateHitState(frameTime); // the only part of the Weapon 'Environment' we need to udpate.
		UpdateEnemyHit(frameTime);
		return;
	}

	UpdateCrosshair(frameTime);
	const bool bMultiplayer = gEnv->bMultiplayer;
	if (!bMultiplayer && m_bGrenadeThrowInProgress && !m_bAlreadyShownGrenadeExplodeWarning)
	{
		if (m_fBlinkTimer - GRENADE_EXPLODEWARNINGTIME >= FLT_EPSILON)
		{
			CHUD* pHUD = g_pGame->GetHUD();
			CRY_ASSERT(pHUD != NULL);
			CHUDCVars* pHUDCVars = pHUD->GetCVars();
			CRY_ASSERT(pHUDCVars != NULL);
			const float displayTime = gEnv->bMultiplayer ? pHUDCVars->hud_warningDisplayTimeMP : pHUDCVars->hud_warningDisplayTimeSP;
			SHUDEventWrapper::DisplayInfo(eInfo_Warning, displayTime, "@hud_warning_grenadeexplodehand");
			m_bAlreadyShownGrenadeExplodeWarning = true;
		}
	}

	UpdateWeaponEnvironment(frameTime);

	if( m_timeLockedOnEnemy > 0.f )
	{
		m_timeLockedOnEnemy -= frameTime;
	}
	else if( m_enemyToLockOnTo && m_targetType != eTT_Enemy )
	{
		m_targetType = eTT_Enemy;
		m_dirty |= CHUD_Crosshair::eDF_Target|CHUD_Crosshair::eDF_Spread;

    CRY_TODO(4, 2, 2010, "Try to rework the way this is implemented");
    SFlashVarValue varOver("over");
    m_rootObj->Invoke("setCrosshairState", &varOver, 1);

		m_enemyToLockOnTo = 0;
	}

	if( m_cantShoot_t > 0.0f )
	{
		const float t = m_cantShoot_t - frameTime;
		m_cantShoot_t = t;
		if( t>0.0f )
		{
			if (bMultiplayer)
			{
				const float ct = 1.0f - cosf( t * m_cantShoot_fmult ); // want this to start at alpha == 100.f, start is not at Zero but at 3s or what ever it is initialy set to.
				const float flashAlpha = CLAMP(ct * 100.0f/2.0f, 1.0f, 100.0f); // alpha is range [1.. 100], ct expected to be in range [0.. 2.0]
				SFlashDisplayInfo friendlyFireDI;
				friendlyFireDI.SetAlpha( flashAlpha );
				m_friendlyFireObj->SetDisplayInfo( friendlyFireDI );
			}
			else // No flashing for SP now
			{
				SFlashDisplayInfo friendlyFireDI;
				friendlyFireDI.SetAlpha( 100.0f );
				m_friendlyFireObj->SetDisplayInfo( friendlyFireDI );
			}
			//m_friendlyFireObj.SetVisible( true ); // should be done by event.
		}
		else
		{
			m_friendlyFireObj->SetVisible( false );
		}
	}

	if (m_dirty != CHUD_Crosshair::eDF_None)
	{

		if(m_dirty & eDF_Raycast || m_queuedRayID == 0)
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

				m_queuedRayID = g_pGame->GetRayCaster().Queue(
					RayCastRequest::HighestPriority,
					RayCastRequest(CHUDUtils::GetClientPos(), CHUDUtils::GetClientDir() * g_pGame->GetHUD()->GetCVars()->hud_stereo_maxDist,
					ent_all,
					rwi_stop_at_pierceable|rwi_ignore_back_faces,
					!skipList.empty() ? &skipList[0] : NULL,
					skipList.size()),
					functor(*this, &CHUD_Crosshair::OnRayCastResult));
				m_dirty ^= CHUD_Crosshair::eDF_Raycast;
			}
		}

		if(m_dirty & eDF_Visibility)
		{
			bool bCrosshairEnabled = true;
			CHUD* pHUD = g_pGame->GetHUD();
			if (pHUD)
			{
				if (!gEnv->bMultiplayer)
				{
					bCrosshairEnabled = (pHUD->GetCVars()->hud_Crosshair != 0) && (pHUD->GetCVars()->hud_CrosshairDifficulty != 0);
				}
				else // Don't want crosshair disabled after playing sp difficulty which hides crosshair
				{
					bCrosshairEnabled = (pHUD->GetCVars()->hud_Crosshair != 0);
				}
			}
			m_rootObj->SetVisible(bCrosshairEnabled && CanShowCrosshair());
		}

		if(m_dirty & eDF_Depth)
		{
			float vel = m_crosshairTargetDepth < m_crosshairDepth ? 0.9f : 0.05f;  // Adapt faster when there is a depth conflict
			float newDepth = m_crosshairDepth * (1 - vel) + m_crosshairTargetDepth * vel;
			
			if(abs(newDepth-m_crosshairTargetDepth) < 0.01f)
			{
				newDepth = m_crosshairTargetDepth;
			}
			else
			{
				nextDirtyFlags |= CHUD_Crosshair::eDF_Depth;
			}

			m_crosshairDepth = newDepth;

			SFlashDisplayInfo zDepthDisplayInfo;
			zDepthDisplayInfo.SetZ(newDepth * g_pGame->GetHUD()->GetCVars()->hud_stereo_multiplier);
			m_rootObj->SetDisplayInfo(zDepthDisplayInfo);
			m_hitObj->SetDisplayInfo(zDepthDisplayInfo);

			m_dirty ^= CHUD_Crosshair::eDF_Depth;
		}

		if(m_dirty & CHUD_Crosshair::eDF_Crosshair)
		{
			m_rootObj->GotoAndStop( (m_crosshair+1) );
			m_dirty ^= CHUD_Crosshair::eDF_Crosshair;
		}
		else
		{
			if(m_dirty & CHUD_Crosshair::eDF_Target)
			{
			}

			if(m_dirty & CHUD_Crosshair::eDF_Opacity)
			{
				if( m_crosshair>eHCH_None && m_crosshair<eHCH_END_DONOTUSE )
				{
					m_crosshairDI[m_crosshair-1].SetAlpha(m_opacity*100.0f);
					m_dirty |= eDF_SetDisplayInfo;
				}
			}

			if(m_dirty & CHUD_Crosshair::eDF_Spread)
			{
				m_rootObj->Invoke1("setSpread", GetScaledSpread(m_spread));
			}

			UpdateEnemyHit(frameTime);

			// Please keep last
			if( m_dirty & eDF_SetDisplayInfo )
			{
				if( m_crosshair>eHCH_None && m_crosshair<eHCH_END_DONOTUSE )
				{
					m_rootObj->SetDisplayInfo(m_rootDI);
					m_crosshairObj[m_crosshair-1]->SetDisplayInfo( (m_crosshairDI[m_crosshair-1]) );
				}
			}

			m_dirty = nextDirtyFlags;
		}
	}
	GetAsset("crosshair")->Update(frameTime);
}

void CHUD_Crosshair::SetVisible( const bool show )
{
	CHUD* pHUD = g_pGame->GetHUD();
	if (pHUD)
	{
		CHUDCVars* pHUDCvars = pHUD->GetCVars();
		CRY_ASSERT(pHUDCvars);
		bool bHide = false;
		if (!gEnv->bMultiplayer)
		{
			bHide = !pHUDCvars->hud_Crosshair || !pHUDCvars->hud_CrosshairDifficulty;
		}
		else // Don't want crosshair disabled after playing sp difficulty which hides crosshair
		{
			bHide = !pHUDCvars->hud_Crosshair;
		}

		if (bHide)
		{
			CHUDObject::SetVisible(false);
			return;
		}
	}

	CHUDObject::SetVisible(show);

	if(show)
	{
		m_dirty |= eDF_Visibility;
	}
}

void CHUD_Crosshair::LoadOnDemandAssetData(const char* szAssetName, IHUDAsset* pAsset)
{
	CHUDObject::LoadOnDemandAssetData(szAssetName, pAsset); // Calls Init

	m_dirty |= CHUD_Crosshair::eDF_All;
}

void CHUD_Crosshair::Draw()
{
	const bool proMode = gEnv->bMultiplayer && g_pGameCVars->g_modevarivar_proHud;
	if(!CanShowCrosshair() || (m_crosshair==eHCH_None && !proMode))
		return;

	GetAsset("crosshair")->Draw();

	CrossHairDebug( "Crosshair :");
	CrossHairDebug( "\t m_crosshair = %d ", m_crosshair );
	CrossHairDebug( "\t m_hideReasons = %d ", m_hideReasons );
	CrossHairDebug( "\t m_opacity = %.2f ", m_opacity );
	CrossHairDebug( "\t m_targetHitTimerLength = %.2f ", m_targetHitTimerLength );
	CrossHairDebug( "\t m_targetHitTime = %.2f ", m_targetHitTime );
	CrossHairDebug( "\t m_hitIndicatorFade = %d ", m_hitIndicatorShouldFadeOut );
	CrossHairDebug( "\t m_targetType = %d ", m_targetType );
	CrossHairDebug( "\t m_enemyToLockOnTo = %d ", m_enemyToLockOnTo );
	CrossHairDebug( "\t m_timeLockedOnEnemy = %.2f ", m_timeLockedOnEnemy );
	CrossHairDebug( "\t m_weaponEntity = %d ", m_weaponEntity );
	CrossHairDebug( "\t m_spread = %.2f ", m_spread );
	CrossHairDebug( "\t m_weaponSpread (orig) = %.2f ", m_weaponSpread );
	CrossHairDebug( "\t hud_CrosshairSpreadMultiplier = %.2f", g_pGame->GetHUD()->GetCVars()->hud_CrosshairSpreadMultiplier );
	CrossHairDebug( "\t hud_CrosshairMinSpread = %.2f", g_pGame->GetHUD()->GetCVars()->hud_CrosshairMinSpread );
	CrossHairDebug( "\t hud_CrosshairUseSmoothSpread = %d", g_pGame->GetHUD()->GetCVars()->hud_CrosshairUseSmoothSpread );
	CrossHairDebug( "\t invoke.setSpread = %.2f", GetScaledSpread(m_spread) );
}

void CHUD_Crosshair::UpdateHitState(const float frameTime)
{
	if(m_targetHitTimerLength > 0.f && m_targetHitTime > 0.0f)
	{
		const float newHitTimer = m_targetHitTime - frameTime;
		m_targetHitTime = newHitTimer;

		const bool stillShowing = (newHitTimer>0.0f);
		if(!stillShowing)
		{
			m_dirty |= eDF_HitIndicatorHide;
		}
	}
}

void CHUD_Crosshair::UpdateWeaponEnvironment(const float frameTime)
{
	// Function changed 14/10/09 so that it doesn't return early. We want to tick all of this even if we have no weapon (which should make the crosshair vanish).
	// Otherwise, dying leaves the crosshair, 'don't shoot' cross etc. frozen in their most recent states... [TF]

	IItem* pItem = g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(m_weaponEntity);
	CWeapon* pWeapon = static_cast<CWeapon*>(pItem ? pItem->GetIWeapon() : NULL);

	float opacity = pWeapon ? m_crosshairstats.opacity : 0.f;
	if(opacity != m_opacity)
	{
		m_opacity = opacity;
		m_dirty |= CHUD_Crosshair::eDF_Opacity;
	}

	bool visible = pWeapon ? m_crosshairstats.visible : false;
	UpdateCrosshairVisibilityBecause(eHCR_Weapon,visible?eCV_CrosshairShow:eCV_CrosshairHide);

	CFireMode* pFireMode = pWeapon ? pWeapon->GetCFireMode(pWeapon->GetCurrentFireMode()) : NULL;

	float spread = 0.f;

	if (pFireMode)
	{
		spread = pFireMode->GetSpreadForHUD();

#if ENABLE_HUD_EXTRA_DEBUG
		m_weaponSpread = spread;
#endif
	}

	CrossHairDebug("fireMode=%s opacity=%f visible=%d don'tFire=%s (%f)", pFireMode ? pFireMode->GetRunTimeType()->GetName() : "NULL", opacity, visible, (m_cantShoot_t>0)?"shown":"hidden", m_cantShoot_t);

	if(fabs(spread-m_spread) > FLT_EPSILON)
	{
		float rate = 0.0f;
		float newSpread = m_spread;
		if( g_pGame->GetHUD()->GetCVars()->hud_CrosshairUseSmoothSpread )
		{
			SmoothCD(newSpread, rate, frameTime, spread, 0.035f);
		}
		else
		{
			newSpread = spread;
		}

		m_spread = newSpread;
		m_dirty |= CHUD_Crosshair::eDF_Spread;
	}

	UpdateHitState(frameTime);
}

void CHUD_Crosshair::UpdateCrosshair(float frameTime)
{
	if (m_crosshairstats.blinking)
	{
		UpdateCrosshairBlinking(frameTime);
	}
	else
	{
		if (m_crosshairstats.fading)
		{
			UpdateCrosshairFading(frameTime);
		}
		else
		{
			UpdateFadeDelay(frameTime);
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CHUD_Crosshair::UpdateCrosshairBlinking(float frameTime)
{
	const float fBlinkTimer = m_fBlinkTimer + frameTime;
	m_fBlinkTimer = fBlinkTimer;

	if (fBlinkTimer - m_fTotalBlinkDuration >= FLT_EPSILON)
	{
		m_crosshairstats.blinking = false;
		m_crosshairstats.opacity = 1.0f;
		m_dirty |= CHUD_Crosshair::eDF_Opacity;
	}

	const float percentDone = fBlinkTimer * __fres(m_fTotalBlinkDuration);
	if (m_bCurrentlyBlinkedOut)
	{
		const float blinkInTime = (m_fEndBlinkInRate - m_fStartBlinkInRate)*percentDone + m_fStartBlinkInRate;

		if (fBlinkTimer - m_fLastBlinkTime >= blinkInTime) // Time to blink back in
		{
			m_bCurrentlyBlinkedOut = false;
			m_fLastBlinkTime = fBlinkTimer;
			m_crosshairstats.opacity = 1.0f;
			m_dirty |= CHUD_Crosshair::eDF_Opacity;
		}
	}
	else
	{
		const float blinkOutTime = (m_fEndBlinkOutRate - m_fStartBlinkOutRate)*percentDone + m_fStartBlinkOutRate;

		if (fBlinkTimer - m_fLastBlinkTime >= blinkOutTime) // Time to blink out
		{
			m_bCurrentlyBlinkedOut = true;
			m_fLastBlinkTime = fBlinkTimer;
			m_crosshairstats.opacity = 0.0f;
			m_dirty |= CHUD_Crosshair::eDF_Opacity;
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CHUD_Crosshair::SetCrosshairBlinking(const float fTotalBlinkTime, 
																					const float startBlinkOutRate, 
																					const float endBlinkOutRate,
																					const float startBlinkInRate, 
																					const float endBlinkInRate)
{
	m_crosshairstats.blinking = true;
	m_crosshairstats.opacity = 1.0f;
	m_fBlinkTimer = 0.0f;
	m_fLastBlinkTime = 0.0f;
	m_fTotalBlinkDuration = fTotalBlinkTime;
	m_fStartBlinkOutRate = startBlinkOutRate;
	m_fEndBlinkOutRate = endBlinkOutRate;
	m_fStartBlinkInRate = startBlinkInRate;
	m_fEndBlinkInRate = endBlinkInRate;
	m_bCurrentlyBlinkedOut = false;
}

//////////////////////////////////////////////////////////////////////////
void CHUD_Crosshair::EndCrosshairBlinking()
{
	m_crosshairstats.blinking = false;
	m_crosshairstats.opacity = 1.0f;
}

//////////////////////////////////////////////////////////////////////////
void CHUD_Crosshair::UpdateCrosshairFading(const float frameTime)
{
	if (m_crosshairstats.fadetimer>0.0f)
	{
		m_crosshairstats.fadetimer = max(0.0f, m_crosshairstats.fadetimer - frameTime);

		float t = (m_crosshairstats.fadetime-m_crosshairstats.fadetimer)/m_crosshairstats.fadetime;
		float d = (m_crosshairstats.fadeto-m_crosshairstats.fadefrom);

		//if we have any reason to be faded out, stay faded out
		if(m_fadeReasons)
		{
			d = min(d, 0.0f);
		}

		if (t >= 1.0f)
			m_crosshairstats.fading = false;

		t = (float)__fsel(d, t, 1.0f - t);

		if(m_crosshairstats.fadefrom == m_crosshairstats.fadeto)
		{
			m_crosshairstats.opacity = m_crosshairstats.fadeto;
			m_crosshairstats.fading = false; // no need to execute the fading if the start and end values are the same
		}
		else
		{
			float baseOpacity = (float)__fsel(d, m_crosshairstats.fadefrom, m_crosshairstats.fadeto);
			m_crosshairstats.opacity = baseOpacity + fabsf(t*d);
		}
	}
	else
	{
		m_crosshairstats.opacity = m_crosshairstats.fadeto;
		m_crosshairstats.fading = false;
	}
}

//////////////////////////////////////////////////////////////////////////

void CHUD_Crosshair::UpdateFadeDelay(const float frameTime)
{
	if(m_crosshairstats.fadedelay > m_crosshairstats.fadedelaytimer)
	{
		m_crosshairstats.fadedelaytimer += frameTime;
		if(m_crosshairstats.fadedelay <= m_crosshairstats.fadedelaytimer)
		{
			m_crosshairstats.fadedelay = 0.0f;
			m_crosshairstats.fadedelaytimer = 0.0f;
			m_crosshairstats.fading = true;
		}
	}
}

void CHUD_Crosshair::FadeCrosshair(float to, float time, float delay, EFadeCrosshairFlags eFadeReason)
{
	//We need to cope with multiple different systems all trying to fade us in / out at the same time
	//	Always favour the crosshair not being visible.
	bool bFadeOut = (to == 0.0f);

	if(bFadeOut)
	{
		m_fadeReasons = (EFadeCrosshairFlags)((uint32)eFadeReason | (uint32)m_fadeReasons);
	}
	else
	{
		//We're fading in
		m_fadeReasons = (EFadeCrosshairFlags)(~((uint32)eFadeReason) & (uint32)m_fadeReasons);
	}


	m_crosshairstats.fading = delay == 0.0f;
	m_crosshairstats.fadefrom = m_opacity;
	m_crosshairstats.fadeto = to;
	m_crosshairstats.fadetime = MAX(0, time);
	m_crosshairstats.fadetimer = m_crosshairstats.fadetime;
	m_crosshairstats.fadedelay = delay;
	m_crosshairstats.fadedelaytimer = 0.0f;

	m_crosshairstats.opacity = m_crosshairstats.fadefrom;
}


void CHUD_Crosshair::UpdateEnemyHit(const float frameTime)
{
	const bool stillShowingHitTarget = (m_targetHitTime > 0.0f);
	const bool initHitIndicator = 0!=(m_dirty&eDF_HitIndicatorInit);
	const bool hideHitIndicator = 0!=(m_dirty&eDF_HitIndicatorHide);

	const bool shouTickingHit = (stillShowingHitTarget) && (!initHitIndicator) && (!hideHitIndicator);
	if( shouTickingHit ) 
	{
		// most common branch
		// currently fading out the hit indicator 
		CrossHairDebug(  "Hit indicator should be shown, %.2f, %.2f", m_targetHitTime, m_targetHitTimerLength );
		if (m_targetHitTimerLength > 0.f /* DIV/0 check*/)
		{// hit indicator _should_ fade out

			if(m_hitIndicatorShouldFadeOut)
			{
				// fade out linearly
				const float fractionOfTimeLeft = CLAMP(m_targetHitTime * __fres(m_targetHitTimerLength), 0, 1.0f);
				CrossHairDebug(  "Fraction:%.2f", fractionOfTimeLeft);
				SFlashDisplayInfo di;
				di.SetAlpha(100.0f*fractionOfTimeLeft);
				m_hitObj->SetDisplayInfo(di);
			}
		}

		const bool changeHitIndicatorType = 0!=(m_dirty&eDF_HitIndicatorType);
		if(changeHitIndicatorType)
		{
			SFlashDisplayInfo di;

			if(!m_bShowingNeutralVehicleHit || !m_bShowingShieldHit)
			{
				m_hitObj->GotoAndStop(1); //White
				di.SetRotation(0.f);
			}
			else
			{
				m_hitObj->GotoAndStop(3); //Blue
				di.SetRotation(180.f);
			}

			m_hitObj->SetDisplayInfo(di);
			m_dirty = (m_dirty&~CHUD_Crosshair::eDF_HitIndicatorType); // Remove the type bit.
		}
	}
	else if(hideHitIndicator)
	{
		// hit indicator now needs to be hidden
		m_rootObj->Invoke1("setEnemyHit", false);
		m_dirty = (m_dirty&~CHUD_Crosshair::eDF_HitIndicatorHide); // Remove the hide bit.
	}
	else if(initHitIndicator)
	{
		bool bCrosshairEnabled = true;
		CHUD* pHUD = g_pGame->GetHUD();
		if (pHUD)
		{
			if (!gEnv->bMultiplayer)
			{
				bCrosshairEnabled = (pHUD->GetCVars()->hud_Crosshair != 0) && (pHUD->GetCVars()->hud_CrosshairDifficulty != 0);
			}
			else // Don't want crosshair disabled after playing sp difficulty which hides crosshair
			{
				bCrosshairEnabled = pHUD->GetCVars()->hud_Crosshair != 0;
			}
		}

		// start showing
		m_rootObj->Invoke1("setEnemyHit", true);

		SFlashDisplayInfo di, diHit;
		di.SetAlpha(100.0f);
		diHit.SetAlpha(100.0f);

		if(m_bShowingNeutralVehicleHit || m_bShowingShieldHit)
		{
			m_hitObj->GotoAndStop(3); //Blue
			diHit.SetRotation(180.f);
		}

		m_rootObj->SetVisible(bCrosshairEnabled && CanShowCrosshair());

		m_hitObj->SetDisplayInfo(diHit);
		m_rootObj->SetDisplayInfo(di);

		m_dirty = (m_dirty&~CHUD_Crosshair::eDF_HitIndicatorInit); // Remove the init bit.
	}
}

void CHUD_Crosshair::SetWeapon(IWeapon* pWeapon, const int currentFireMode, const bool bForceCrosshairUpdate, const ECrosshairTypes forcedCrosshairType)
{
	const bool proMode = gEnv->bMultiplayer && g_pGameCVars->g_modevarivar_proHud;
	if( proMode )
	{
		// the crosshair need to stay the same as it is initialized, hidden, for pro-mode
		return;
	}

	EntityId weaponId = pWeapon ? static_cast<CWeapon*>(pWeapon)->GetEntityId() : 0;
	const bool weaponChanged = m_weaponEntity != weaponId;
	if( weaponChanged || bForceCrosshairUpdate)
	{
		m_weaponEntity = weaponId;
		m_dirty |= CHUD_Crosshair::eDF_All;
	}

	ECrosshairTypes crosshair = eHCH_None;
	if(forcedCrosshairType != eHCH_None)
	{
		crosshair = forcedCrosshairType; 
	}
	else if(pWeapon)
	{ 
		CFireMode* pFireMode = (CFireMode*)pWeapon->GetFireMode(currentFireMode);
		if (pFireMode)
		{
			crosshair = pFireMode->GetShared()->fireparams.crosshair;
		}
	}
	

	if(m_forcedOff)
	{
		crosshair = eHCH_None;
	}

	if(crosshair != m_crosshair)
	{
		m_crosshair = (ECrosshairTypes)CLAMP((int)crosshair, 0, (int)k_numberCrosshairs -1);
		m_dirty |= CHUD_Crosshair::eDF_All;
	}

#if ENABLE_HUD_EXTRA_DEBUG
	if (crosshair == eHCH_END_DONOTUSE)
	{
		HUDWarning( string().Format("HUD: Setting cross hair to unkown type! '%d'", crosshair).c_str() )
	}
#endif
}



void CHUD_Crosshair::OnRayCastResult(const QueuedRayID& rayID, const RayCastResult& result)
{
	if(rayID != m_queuedRayID)
		return;

	m_queuedRayID = 0;

	if(!g_pGame || !g_pGame->GetHUD())
		return;

	CHUDCVars* pCVars = g_pGame->GetHUD()->GetCVars();
	if(!pCVars)
		return;

	float distance = pCVars->hud_stereo_maxDist;
	if(result.hitCount > 0)
	{
		distance = clamp_tpl(result->dist - 0.25f, pCVars->hud_stereo_minDist, pCVars->hud_stereo_maxDist);
	}
	if(abs(m_crosshairTargetDepth - distance) > FLT_EPSILON )
	{
		m_crosshairTargetDepth = distance;
		m_dirty |= eDF_Depth;
	}
	m_dirty |= eDF_Raycast;
}



void CHUD_Crosshair::SetLookAtTarget(EntityId target)
{
	CHUD_Crosshair::TargetType targetType = GetLookAtType(target);
	if(    targetType == eTT_Enemy 
	    && m_enemyToLockOnTo != target
	    && m_timeLockedOnEnemy <= 0.f )
	{
		CCCPOINT(HUD_CrosshairMovesOverEnemy);
		m_enemyToLockOnTo = target;
		m_timeLockedOnEnemy = g_pGame->GetHUD()->GetCVars()->hud_tagnames_EnemyTimeUntilLockObtained;
	}
	else 
	{
		if(targetType != m_targetType)
		{
			CCCPOINT_IF(targetType == eTT_Friend, HUD_CrosshairMovesOverFriend);
			CCCPOINT_IF(targetType == eTT_None,   HUD_CrosshairMovesOverNone);
			m_targetType = targetType;
			m_dirty |= CHUD_Crosshair::eDF_Target|CHUD_Crosshair::eDF_Spread;

      SFlashVarValue varOver("normal");
      m_rootObj->Invoke("setCrosshairState", &varOver, 1);
		}
		m_enemyToLockOnTo = 0;
		m_timeLockedOnEnemy = -1.0f;
	}
}



CHUD_Crosshair::TargetType CHUD_Crosshair::GetLookAtType(EntityId targetId)
{
	if(targetId != 0)
	{
		IActor *pActor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(targetId);
		CRY_FIXME(02,10,09,"We need a single unified and accurate function where we can do friend or foe testing for all game code (like in the C2MP CXP codebase)");
		if (gEnv->bMultiplayer)
		{
			IActor* const clientActor = gEnv->pGame->GetIGameFramework()->GetClientActor();
			if (clientActor != NULL && !clientActor->IsDead() )
			{
				EntityId clientActorId = clientActor->GetEntityId();

				if(pActor != NULL && pActor->IsPlayer() && pActor != clientActor && !pActor->IsDead())
				{
					return GetTargetTypeFromTeam(clientActorId, targetId);
				}
				else 
				{
					CAlienGunshipManager* pGunshipManager = g_pGame->GetGameRules()->GetAlienGunshipManager();
					if(pGunshipManager != NULL && pGunshipManager->GetGunshipId() == targetId)
					{
						if(clientActorId == pGunshipManager->GetGunshipOwner())
						{
							return eTT_Friend;
						}
						else
						{
							return GetTargetTypeFromTeam(clientActorId, targetId);
						}
					}
				}
			}
			return CHUD_Crosshair::eTT_None;
		}
		else
		{
			IEntity* pEntity = NULL;
			IF_LIKELY (pActor != NULL)
			{
				if (pActor->GetChannelId())
				{	// Do not render cross hairs for the player itself?
					return CHUD_Crosshair::eTT_None;
				}
				pEntity = pActor->GetEntity();
				assert(pEntity != NULL);

				if (pEntity)
				{
					if (!pEntity->GetPhysics() || pEntity->GetPhysics()->GetType()!=PE_LIVING)
					{
						return CHUD_Crosshair::eTT_None;
					}
				}
			}
			else
			{
				pEntity = gEnv->pEntitySystem->GetEntity(targetId);
				if(pEntity)
				{
					CGameRules* pGameRules = g_pGame->GetGameRules();
					if ( (!pGameRules->ShouldGiveLocalPlayerHitableFeedbackOnCrosshairHoverForEntityClass(pEntity->GetClass())) )
					{
						return CHUD_Crosshair::eTT_None;
					}
				}
			}

			if (pEntity)
			{
				if (IAIObject* pAIObject = pEntity->GetAI())
				{
					IActor* pPlayer = gEnv->pGame->GetIGameFramework()->GetClientActor();
					IAIObject* pPlayerAI = pPlayer ? pPlayer->GetEntity()->GetAI() : 0;
					if (pPlayerAI)
					{
						IAIObject* pAI = pEntity->GetAI();
						if (pAI != NULL && !pAI->IsHostile(pPlayerAI, false))
							return CHUD_Crosshair::eTT_None;
					}
				}
			}

			return CHUD_Crosshair::eTT_Enemy;
		}
	}

	return CHUD_Crosshair::eTT_None;
}

//static
CHUD_Crosshair::TargetType CHUD_Crosshair::GetTargetTypeFromTeam(EntityId clientId, EntityId targetId)
{
	CGameRules* const pGameRules = g_pGame->GetGameRules();
	const int ownTeam          = pGameRules->GetTeam(clientId);
	const int targetTeam = pGameRules->GetTeam(targetId);

	if((ownTeam != targetTeam) || ownTeam == 0)
	{
		return CHUD_Crosshair::eTT_Enemy;
	}
	else
	{
		return CHUD_Crosshair::eTT_Friend;
	}

}



float CHUD_Crosshair::GetScaledSpread(float base)
{
	return g_pGame->GetHUD()->GetCVars()->hud_CrosshairSpreadMultiplier * ( max(g_pGame->GetHUD()->GetCVars()->hud_CrosshairMinSpread, base) );
}



void CHUD_Crosshair::OnHitTarget(const EGameRulesTargetType targetType, const EHUDEventHitType hitType)
{
	switch (targetType)
	{
	case EGRTT_Hostile:
	case EGRTT_NeutralVehicle: //Deliberate fallthrough
	case EGRTT_ShieldedEntity: //Deliberate fallthrough
		{
			if (!gEnv->bMultiplayer)
			{
				IActor* pClientActor = g_pGame->GetIGameFramework()->GetClientActor();
				if (pClientActor)
				{
					IItem* pItem = pClientActor->GetCurrentItem();
					if (pItem)
					{

						CWeapon* pWeapon = static_cast<CWeapon*>(pItem->GetIWeapon());
						if(pWeapon->GetAccessory("LaserSight"))
						{
							return; 
						}
					}
				}
			}

			const bool stillShowingHitTarget = (m_targetHitTime > 0.0f);
			if(!stillShowingHitTarget)
			{
				m_dirty |= eDF_HitIndicatorInit;
			}

			CRY_ASSERT_MESSAGE( hitType >= 0 && hitType < eHUDEventHT_numTypes, "Invalid Hit Type for hit indicator");

			m_targetHitTimerLength = m_hitIndicatorTime[hitType]*m_targetHitTimeMultiplier;
			m_targetHitTime = m_targetHitTimerLength;

			if((targetType == EGRTT_NeutralVehicle) != m_bShowingNeutralVehicleHit)
			{
				m_bShowingNeutralVehicleHit = !m_bShowingNeutralVehicleHit;
				if(stillShowingHitTarget)
				{
					m_dirty |= eDF_HitIndicatorType;
				}
			}

			if((targetType == EGRTT_ShieldedEntity) != m_bShowingShieldHit)
			{
				m_bShowingShieldHit = !m_bShowingShieldHit;
				if(stillShowingHitTarget)
				{
					m_dirty |= eDF_HitIndicatorType;
				}
			}
		}
		break;

		// No feedback for injuring neutral objects yet...
		// No feedback for injuring friendly objects yet...
	}
}



void CHUD_Crosshair::OnCrosshairModeChanged(const CWeapon::EWeaponCrosshair mode)
{
	const bool forcedOff = (mode == CWeapon::eWeaponCrossHair_ForceOff);

	if(m_forcedOff != forcedOff)
	{
		m_forcedOff = forcedOff;

		IActor* pActor = g_pGame->GetIGameFramework()->GetClientActor();
		IItem* pItem = pActor ? pActor->GetCurrentItem() : NULL;
		IWeapon* pWeapon = pItem ? pItem->GetIWeapon() : NULL;
		const int curFireModeId = pWeapon ? pWeapon->GetCurrentFireMode() : -1;
		SetWeapon(pWeapon, curFireModeId, true);
	}
}

//////////////////////////////////////////////////////////////////////////

#if ENABLE_HUD_EXTRA_DEBUG

/*static*/ void CHUD_Crosshair::CmdTestCantShoot(IConsoleCmdArgs *pArgs)
{
	SHUDEventWrapper::CantFire();
}

#endif // ENABLE_HUD_EXTRA_DEBUG
