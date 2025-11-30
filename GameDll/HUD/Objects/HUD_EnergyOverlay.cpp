#include "StdAfx.h"
#include "HUD_EnergyOverlay.h"

#include "HUD/IHUDAsset.h"
#include "Utility/CryDebugLog.h"

CHUD_EnergyOverlay::CHUD_EnergyOverlay()
	: m_pCurrentHUDStyleItems(NULL)
	, m_hudStyle(eHUDStyle_Normal)
	, m_energy(100)
	, m_lastEnergy(100)
	, m_overlayType(eEOT_None)
	, m_frameAdvanceRemainder(0.f)
	, m_rippleFrame(1)
	, m_energyLeechTimer(0.f)

	, m_pAsset(NULL)
	, m_pAssetAlien(NULL)
{
	CRY_ASSERT(eHUDStyle_NUMSTYLES > 0); // m_pCurrentHUDStyleItems should never be NULL
	m_hudStyleItems.resize(eHUDStyle_NUMSTYLES);
	m_pCurrentHUDStyleItems = &m_hudStyleItems[eHUDStyle_Normal];
}

CHUD_EnergyOverlay::~CHUD_EnergyOverlay()
{
}

void CHUD_EnergyOverlay::Update(float frameTime)
{
	static const int kFlashFrameRate = 30;
	static const float kFlashFrameDuration = 1.0f / kFlashFrameRate;

	CHUDCVars* pVars = g_pGame->GetHUD()->GetCVars();
	const float timeToIncrementAnim = m_frameAdvanceRemainder + (frameTime); //  * pVars->hud_perk_speedMuliplier);
	const int framesToIncrementAnim = static_cast<int>(floor(timeToIncrementAnim * kFlashFrameRate)); // == timeToIncrementAnim / kFlashFrameDuration;
	const float frameIncrementDuration = framesToIncrementAnim * kFlashFrameDuration;
	m_frameAdvanceRemainder = timeToIncrementAnim - frameIncrementDuration;

	if ( ((m_overlayType & (eEOT_EnergyLeech|eEOT_Boosted)) == (eEOT_EnergyLeech|eEOT_Boosted)) ||
			 (m_overlayType & eEOT_EnergyLeech) )
	{
		UpdateEnergyLeech(framesToIncrementAnim, frameTime);
	}
	else if (m_overlayType & eEOT_Boosted)
	{
		UpdateBoosted(framesToIncrementAnim);	
	}
	else
	{
		// do this better and perhaps implement a standard SetVisible for hudstate visibility changes
		m_pCurrentHUDStyleItems->m_voRippleClip->SetVisible(false);
		m_pCurrentHUDStyleItems->m_voBarClip->SetVisible(false);
		m_pAsset->SetVisible(false);
		m_pAssetAlien->SetVisible(false);
	}
}

void CHUD_EnergyOverlay::Init()
{
	m_pAsset = GetAsset("energyoverlay");
	m_pAssetAlien = GetAsset("energyoverlay_alien");

	CRY_ASSERT(m_pAsset);
	CRY_ASSERT(m_pAssetAlien);

	SHudStyleEnergyOverlayItems* pHUDStyleItems = &m_hudStyleItems[eHUDStyle_Normal];
	HUD_FLASHVAROBJ_REG( m_pAsset, "Root_Ammo.HUD_Loader.energyoverlay", pHUDStyleItems->m_voRootClip );
	HUD_FLASHVAROBJ_REG( m_pAsset, "Root_Ammo.HUD_Loader.energyoverlay.bar", pHUDStyleItems->m_voBarClip );
	HUD_FLASHVAROBJ_REG( m_pAsset, "Root_Ammo.HUD_Loader.energyoverlay.ripple", pHUDStyleItems->m_voRippleClip );

	SFlashVarValue flashVarValue = SFlashVarValue::CreateUndefined();
	if (pHUDStyleItems->m_voRippleClip->GetMember("_totalframes", flashVarValue))
	{
		pHUDStyleItems->m_rippleTotalFrames = static_cast<int>(flashVarValue.GetDouble());
		CRY_DEBUG_LOG(jim, "CHUD_EnergyOverlay::Init() -NORMAL STYLE- has found  totalFrames=%d", pHUDStyleItems->m_rippleTotalFrames);
	}
	else
	{
		HUDWarning( "CHUD_EnergyOverlay::Init() -NORMAL STYLE- has failed to find totalFrames. This should not happen!");
		CRY_DEBUG_LOG(jim, "CHUD_EnergyOverlay::Init() -NORMAL STYLE- has failed to find totalFrames. This should not happen!");
	}

	pHUDStyleItems = &m_hudStyleItems[eHUDStyle_Alien];
	HUD_FLASHVAROBJ_REG( m_pAssetAlien, "Root_Ammo.AlienRoot_Ammo.energyoverlay", pHUDStyleItems->m_voRootClip );
	HUD_FLASHVAROBJ_REG( m_pAssetAlien, "Root_Ammo.AlienRoot_Ammo.energyoverlay.bar", pHUDStyleItems->m_voBarClip );
	HUD_FLASHVAROBJ_REG( m_pAssetAlien, "Root_Ammo.AlienRoot_Ammo.energyoverlay.ripple", pHUDStyleItems->m_voRippleClip );

	flashVarValue = SFlashVarValue::CreateUndefined();
	if (pHUDStyleItems->m_voRippleClip->GetMember("_totalframes", flashVarValue))
	{
		pHUDStyleItems->m_rippleTotalFrames = static_cast<int>(flashVarValue.GetDouble());
		CRY_DEBUG_LOG(jim, "CHUD_EnergyOverlay::Init() -ALIEN STYLE- has found  totalFrames=%d", pHUDStyleItems->m_rippleTotalFrames);
	}
	else
	{
		HUDWarning( "CHUD_EnergyOverlay::Init() -ALIEN STYLE- has failed to find totalFrames. This should not happen!");
		CRY_DEBUG_LOG(jim, "CHUD_EnergyOverlay::Init() -ALIEN STYLE- has failed to find totalFrames. This should not happen!");
	}
}

void CHUD_EnergyOverlay::PreDelete()
{
	THUDStyleEnergyOverlayItems::iterator iter = m_hudStyleItems.begin();
	THUDStyleEnergyOverlayItems::const_iterator iterEnd = m_hudStyleItems.end();

	while (iter != iterEnd)
	{
		SHudStyleEnergyOverlayItems& hudStyleItems = *iter;

		HUD_FLASHOBJ_SAFERELEASE(hudStyleItems.m_voRootClip);
		HUD_FLASHOBJ_SAFERELEASE(hudStyleItems.m_voBarClip);
		HUD_FLASHOBJ_SAFERELEASE(hudStyleItems.m_voRippleClip);

		++iter;
	}
}

void CHUD_EnergyOverlay::OnHUDEvent( const SHUDEvent& event )
{
	switch(event.eventType)
	{
		case eHUDEvent_OnEnergyChanged:
			SetEnergy(event.GetData(0).GetFloat());
			break;

		case eHUDEvent_ActivateOverlay:
			ActivateOverlay((EEnergyOverlayType)event.GetData(0).GetInt());
			break;

		case eHUDEvent_DeactivateOverlay:
			DeactivateOverlay((EEnergyOverlayType)event.GetData(0).GetInt());
			break;

		case eHUDEvent_OnHUDStyleChangeWeaponArea:
			{
				EHUDStyle newStyle = (EHUDStyle)event.GetData(0).GetInt();
				SetHUDStyle(newStyle);
			}
			break;

		default:
			HUDWarning("Unhandled eventType=%d", event.eventType);
			break;
	}
}

void CHUD_EnergyOverlay::SetEnergy(const float energy)
{
	int energyRounded = (int)(min(energy, 100.0f)+0.5f);
	if(m_energy != energyRounded)
	{
		m_energy = energyRounded;
	}
}

void CHUD_EnergyOverlay::ActivateOverlay(const EEnergyOverlayType type)
{
	CRY_ASSERT(type == eEOT_Boosted || type == eEOT_EnergyLeech);
	m_overlayType |= type;

	if (type == eEOT_EnergyLeech)
	{
		m_energyLeechTimer = 2.0f;	// TODO - add cvar
	}
}

void CHUD_EnergyOverlay::DeactivateOverlay(const EEnergyOverlayType type)
{
	CRY_ASSERT(type == eEOT_Boosted || type == eEOT_EnergyLeech);
	// TODO - if deactivating energy leech go through new ripple state to alpha out before hiding overlay
	m_overlayType &= ~type;
}

void CHUD_EnergyOverlay::UpdateEnergyLeech(const int framesToIncrementAnim, const float frameTime)
{
	m_pAsset->SetVisible(true);
	m_pAssetAlien->SetVisible(true);
	m_pCurrentHUDStyleItems->m_voRippleClip->SetVisible(true);
	m_pCurrentHUDStyleItems->m_voBarClip->SetVisible(false);

	float energyLeechTimer = m_energyLeechTimer = m_energyLeechTimer - frameTime;
	if (energyLeechTimer <= 0.f)
	{
		DeactivateOverlay(eEOT_EnergyLeech);
	}

	// TODO - alpha in and out the root clip when activating and deactivating the energy leech effect
	// use a new ripple state
	if (framesToIncrementAnim > 0)
	{
		int frameToUse = m_rippleFrame + framesToIncrementAnim;

		if (frameToUse > m_pCurrentHUDStyleItems->m_rippleTotalFrames)
		{
			frameToUse = 1;
		}

		m_pCurrentHUDStyleItems->m_voRippleClip->GotoAndStop(frameToUse);

		m_rippleFrame = frameToUse;
	}
}

void CHUD_EnergyOverlay::UpdateBoosted(const int framesToIncrementAnim)
{
	m_pAsset->SetVisible(true);
	m_pAssetAlien->SetVisible(true);
	m_pCurrentHUDStyleItems->m_voRippleClip->SetVisible(false);
	m_pCurrentHUDStyleItems->m_voBarClip->SetVisible(true);

	if (m_energy != m_lastEnergy)
	{
		m_pCurrentHUDStyleItems->m_voBarClip->GotoAndStop(m_energy);

		// update flash to match current energy
		m_lastEnergy = m_energy;
	}
}

void CHUD_EnergyOverlay::SetHUDStyle(const EHUDStyle hudStyle)
{
	CRY_ASSERT(hudStyle < eHUDStyle_NUMSTYLES);
	CRY_ASSERT(m_pCurrentHUDStyleItems != NULL);

	if (m_hudStyle != hudStyle)
	{
		m_hudStyle = hudStyle;
		m_pCurrentHUDStyleItems = &m_hudStyleItems[hudStyle];
		CRY_ASSERT(m_pCurrentHUDStyleItems != NULL);
	}
}
