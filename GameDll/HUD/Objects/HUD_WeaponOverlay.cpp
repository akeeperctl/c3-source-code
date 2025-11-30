#include "StdAfx.h"
#include "HUD/Objects/HUD_WeaponOverlay.h"
#include "HUD/HUDDefines.h"
#include "HUD/IHUDAsset.h"

//////////////////////////////////////////////////////////////////////////

CHUD_WeaponOverlay::CHUD_WeaponOverlay()
: m_pObjectRoot(NULL)
, m_fCurrentEffectTime(0.0f)
, m_fEffectDuration(0.0f)
, m_effectState(eES_None)
{
}

CHUD_WeaponOverlay::~CHUD_WeaponOverlay()
{
}

void CHUD_WeaponOverlay::Init()
{
	IHUDAsset* pAsset = GetAsset("weaponoverlay");

	HUD_FLASHVAROBJ_REG( pAsset, "WeaponOverlay", m_pObjectRoot);
}

void CHUD_WeaponOverlay::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_pObjectRoot);
}

void CHUD_WeaponOverlay::OnHUDEvent(const SHUDEvent& event)
{
	switch (event.eventType)
	{
	case eHUDEvent_OnSetWeaponOverlay:
		{
			const bool bActivate = event.GetData(0).GetBool();
			const char* szOverlayType = static_cast<const char*>(event.GetData(1).GetPtr());
			const float fDuration = event.GetData(2).GetFloat();

			if (bActivate)
			{
				// Handle each specific type differently
				if (stricmp(szOverlayType, "alienscope") == 0) // Currently don't need to do anything different since only 1 type in use
				{
					SetEffectState(eES_FadingIn, fDuration);
				}
			}
			else
			{
				if (m_effectState == eES_None)
				{
					return;
				}

				SetEffectState(eES_FadingOut, fDuration);
			}
		}
		break;
	case eHUDEvent_OnEndActivateNewState	:
		Clear();
		break;
	default:
		HUDWarning( "CHUD_WeaponOverlay::OnHUDEvent --> Unknown HUD event received");
		break;
	}
}

void CHUD_WeaponOverlay::StateActivated(const bool active)
{
}

void CHUD_WeaponOverlay::Update(float frameTime)
{
	UpdateEffect(frameTime);
}

void CHUD_WeaponOverlay::Clear()
{
	if (m_effectState == eES_None)
		return;

	m_fEffectDuration = 0.0f;
	m_effectState = eES_None;
	m_pObjectRoot->SetVisible(false);
}

void CHUD_WeaponOverlay::SetEffectState(const EEffectState effectState, const float fEffectTime)
{
	if (effectState == m_effectState)
		return;

	if (effectState == eES_FadingIn)
	{
		if (m_effectState == eES_FadingOut) // Need to maintain current alpha for smooth transition
		{
			SFlashDisplayInfo info;
			m_pObjectRoot->GetDisplayInfo(info);
			const float fCurAlphaRatio = info.GetAlpha() / 100.0f;
			m_fCurrentEffectTime = fCurAlphaRatio*(fEffectTime);
		}
		else
		{
			m_fCurrentEffectTime = 0.0f;
			m_pObjectRoot->SetVisible(true);
			SFlashDisplayInfo info;
			info.SetAlpha(0.0f);
			m_pObjectRoot->SetDisplayInfo(info);
		}
	}
	else if (effectState == eES_FadingOut)
	{
		if (m_effectState == eES_None) // Doesn't make sense to fade out if already hidden
		{
			return;
		}
		else if (m_effectState == eES_FadingIn) // Need to maintain current alpha for smooth transition
		{
			SFlashDisplayInfo info;
			m_pObjectRoot->GetDisplayInfo(info);
			const float fCurAlphaRatio = info.GetAlpha() / 100.0f;
			m_fCurrentEffectTime = (1.0f - fCurAlphaRatio)*(fEffectTime);
		}
		else
		{
			m_fCurrentEffectTime = 0.0f;
		}
	}

	m_effectState = effectState;
	m_fEffectDuration = fEffectTime;
}



void CHUD_WeaponOverlay::UpdateEffect(const float frameTime)
{
	if (m_effectState == eES_None)
		return;

	if (m_effectState & eES_FadingIn)
	{
		const float alpha = LERP(0.f, 100.f, m_fCurrentEffectTime * __fres(m_fEffectDuration));
		SFlashDisplayInfo info;
		info.SetAlpha(alpha);
		m_pObjectRoot->SetDisplayInfo(info);

		if (m_fCurrentEffectTime >= m_fEffectDuration)
		{
			m_effectState = eES_Showing;
		}
		else
		{
			m_fCurrentEffectTime += frameTime;
		}
	}
	else if (m_effectState & eES_FadingOut)
	{
		const float alpha = LERP(100.f, 0.f, m_fCurrentEffectTime * __fres(m_fEffectDuration));
		SFlashDisplayInfo info;
		info.SetAlpha(alpha);
		m_pObjectRoot->SetDisplayInfo(info);

		if (m_fCurrentEffectTime >= m_fEffectDuration)
		{
			Clear();
		}
		else
		{
			m_fCurrentEffectTime += frameTime;
		}
	}
}

//////////////////////////////////////////////////////////////////////////
