#include "StdAfx.h"
#include "HUD/Objects/HUD_Style.h"

#include "HUD/HUDCVars.h"
#include "HUD/HUDObjectManager.h"
#include "HUD/HUDAsset.h"

#include "IItemSystem.h"
#include "Weapon.h"
#include "ScreenEffects.h"
#include "ItemSharedParams.h"

#include "Effects/GameEffects/AlienHudGameEffect.h"
#include "RecordingSystem.h"

//////////////////////////////////////////////////////////////////////////


CHUD_Style::CHUD_Style()
: m_currentStyle(eHUDStyle_Normal)
, m_dirty(eDF_All)
, m_bVisible(true)
, m_bOvercharged(false)
, m_bUsingAlienWeapon(false)
, m_bShowEntryVideoNextStyleChange(true)
{
	m_switchOn.SetSignal("HUD_SwitchAlien_on");
	m_switchOff.SetSignal("HUD_SwitchAlien_off");
	m_distortion.SetSignal("HUD_Distortion");
}



CHUD_Style::~CHUD_Style()
{
}


void CHUD_Style::OnHUDEvent(const SHUDEvent& event)
{
	switch (event.eventType)
	{
	case eHUDEvent_OnPrepareItemSelected:
		{
			OnPrepareItemSelected((EntityId)event.GetData(0).GetInt());
		}
		break;
	case eHUDEvent_OnItemSelected:
		{
			OnItemSelected((EntityId)event.eventIntData);
		}
		break;
	case eHUDEvent_OnLocalPlayerDeath:
		{
			if(m_currentStyle!=eHUDStyle_Normal)
			{
				m_dirty |= eDF_Style;
			m_currentStyle = eHUDStyle_Normal;
			}
		}
		break;
	case eHUDEvent_OnChangeHUDStyle:
		{
			const EHUDStyle hudStyle = (EHUDStyle)event.GetData(0).GetInt();
			bool hideAmmoArea = false;
			bool showEntryVideo = true;
			if(event.GetDataSize() > 1)
			{
				hideAmmoArea = event.GetData(1).GetBool();
			}
			if(event.GetDataSize() > 2)
			{
				showEntryVideo = event.GetData(2).GetBool();
			}

			m_bVisible = !hideAmmoArea;

			if(m_currentStyle!=hudStyle)
			{
				m_dirty |= eDF_Style;
				m_currentStyle = hudStyle;
				m_bShowEntryVideoNextStyleChange = showEntryVideo;
			}
		}
		break;
	case eHUDEvent_ResetHUDStyle:
		{
			m_bShowEntryVideoNextStyleChange = true;
			m_currentStyle = eHUDStyle_Normal;
			m_dirty |= eDF_Style;
			Update(0.01f); //Force to update same frame (In case the component is not currently being updated)
		}
		break;
	case eHUDEvent_OnSuitOverChargeChanged:
		{
			SetOvercharge(event.GetData(0).GetFloat());
		}
		break;
	}
}



void CHUD_Style::Update(float frameTime)
{
	if((m_dirty&eDF_Style) != 0)
	{
		CHUD* pHUD = g_pGame->GetHUD();
		if(pHUD)
		{
			IHUDAsset* pAsset = GetAsset("radar3d_style");

			SHUDEvent preEvent(eHUDEvent_OnPreHUDStyleChanged);
			preEvent.AddData(SHUDEventData((int)m_currentStyle));
			CHUDEventDispatcher::CallEvent(preEvent);

			const bool bSwitchToAlienHud = m_currentStyle==eHUDStyle_Alien;

			IFlashVariableObject* pPlugin = NULL;
			HUD_FLASHVAROBJ_REG(pAsset, "AlienHUDPlugin", pPlugin);
			pPlugin->SetVisible(bSwitchToAlienHud);
			HUD_FLASHOBJ_SAFERELEASE(pPlugin);

			SetAmmoArea(bSwitchToAlienHud);

			CAlienHudGameEffect* pAlienHudGameEffect = pHUD->GetAlienHudGameEffect();
			CRY_ASSERT(pAlienHudGameEffect != NULL);
			if (bSwitchToAlienHud)
			{
				CAlienHudGameEffect::EAlienHudEffectType effectType;
				if (m_bOvercharged)
				{
					effectType = CAlienHudGameEffect::eAlienHudEffectType_Overcharge;
				}
				else
				{
					if (m_bShowEntryVideoNextStyleChange)
					{
						effectType = CAlienHudGameEffect::eAlienHudEffectType_Normal;
					}
					else
					{
						effectType = CAlienHudGameEffect::eAlienHudEffectType_Normal_NoVideo;
					}
				}

				m_bShowEntryVideoNextStyleChange = true; // Only affects 1 style change
				pAlienHudGameEffect->SetEffectType(effectType);
				pAlienHudGameEffect->SetActive(true);
			}
			else
			{
				pAlienHudGameEffect->SetActive(false);
			}

			// eHUDEvent_OnHUDStyleChanged fired from AlienHudGameEffect after transition complete
		}
	}

	m_dirty = eDF_None;
}



void CHUD_Style::OnPrepareItemSelected(const EntityId item)
{
	/*if(IItem * pItem = g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(item))
	{
		if(IWeapon *pWeapon = pItem->GetIWeapon())
		{
			CWeapon* pCWeapon = static_cast<CWeapon*>(pWeapon);
			const EHUDStyle hudStyle = (EHUDStyle)pCWeapon->GetSharedItemParams()->params.hud_style;
			if(hudStyle != m_currentStyle)
			{
				EntityId player = gEnv->pGame->GetIGameFramework()->GetClientActorId();
				if(hudStyle==eHUDStyle_Alien)
				{
					m_switchOn.Play();
				}
				else if(m_currentStyle==eHUDStyle_Alien)
				{
					m_switchOff.Play();
				}
			}
		}
	}*/
}



void CHUD_Style::OnItemSelected(const EntityId item)
{
	CRecordingSystem* pRecordingSystem = g_pGame->GetRecordingSystem();
	if(pRecordingSystem && pRecordingSystem->IsPlayingHighlightsReel())
	{
		return;
	}

	if(IItem * pItem = g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(item))
	{
		if(IWeapon *pWeapon = pItem->GetIWeapon())
		{
			CWeapon* pCWeapon = static_cast<CWeapon*>(pWeapon);
			const EHUDStyle hudStyle = (EHUDStyle)pCWeapon->GetSharedItemParams()->params.hud_style;

			if (!m_bOvercharged)
			{
				if(hudStyle != m_currentStyle)
				{
					if (hudStyle == eHUDStyle_Normal)
					{
						m_bUsingAlienWeapon = false;

						m_currentStyle = hudStyle;
						m_dirty |= eDF_Style;
					}
					else
					{
						m_bUsingAlienWeapon = true;

						m_currentStyle = hudStyle;
						m_dirty |= eDF_Style;
					}
				}
			}
			else
			{
				// While overcharged, already in alienhud but need to update ammo area since could be switching btw alien and human weapons
				m_bUsingAlienWeapon = hudStyle == eHUDStyle_Alien;
				SetAmmoArea(m_bUsingAlienWeapon);
			}
		}
	}
	else if(!gEnv->bMultiplayer)
	{
		m_bUsingAlienWeapon = false;
		SetAmmoArea(m_bUsingAlienWeapon);
	}
}



void CHUD_Style::SetOvercharge(const float fOvercharge)
{
	const bool bOvercharged = fOvercharge >= FLT_EPSILON;
	if (bOvercharged != m_bOvercharged)
	{
		m_bOvercharged = bOvercharged;

		IHUDAsset* pAsset = GetAsset("radar3d_style");
		IFlashVariableObject* pPluginMsg = NULL;
		HUD_FLASHVAROBJ_REG(pAsset, "Root_Plugin_Informations", pPluginMsg);

		if (bOvercharged)
		{
			pPluginMsg->SetMember("AlienHudPluginText1", SFlashVarValue("@ui_hud_alien_overcharge1"));
			pPluginMsg->SetMember("AlienHudPluginText2", SFlashVarValue("@ui_hud_alien_overcharge2"));

			if((m_currentStyle!=eHUDStyle_Alien) && !gEnv->bMultiplayer)
			{
				m_dirty |= eDF_Style;
				m_currentStyle = eHUDStyle_Alien;
			}
		}
		else
		{
			pPluginMsg->SetMember("AlienHudPluginText1", SFlashVarValue("@ui_hud_alien_hardware1"));
			pPluginMsg->SetMember("AlienHudPluginText2", SFlashVarValue("@ui_hud_alien_hardware2"));

			// Only switch out of alien style if not wielding an alien weapon
			if (!m_bUsingAlienWeapon)
			{
				m_dirty |= eDF_Style;
				m_currentStyle = eHUDStyle_Normal;
			}
		}

		HUD_FLASHOBJ_SAFERELEASE(pPluginMsg);
	}
}



void CHUD_Style::SetAmmoArea(const bool bUseAlienHudVersion)
{
	IHUDAsset* pAsset = GetAsset("radar3d_style");
	IFlashVariableObject* pNormalAmmoArea = NULL;
	IFlashVariableObject* pAlienAmmoArea = NULL;

	// Don't switch the ammo area to alien style if its not using an alien weapon (Overcharge case)
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Ammo.HUD_Loader", pNormalAmmoArea);
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Ammo.AlienRoot_Ammo", pAlienAmmoArea);
	pNormalAmmoArea->SetVisible(m_bVisible && !bUseAlienHudVersion);
	pAlienAmmoArea->SetVisible(m_bVisible && bUseAlienHudVersion);
	HUD_FLASHOBJ_SAFERELEASE(pNormalAmmoArea);
	HUD_FLASHOBJ_SAFERELEASE(pAlienAmmoArea);

	const EHUDStyle weaponAreaStyle = bUseAlienHudVersion ? eHUDStyle_Alien : eHUDStyle_Normal;
	SHUDEvent changeEvent(eHUDEvent_OnHUDStyleChangeWeaponArea);
	changeEvent.AddData(SHUDEventData((int)weaponAreaStyle));
	CHUDEventDispatcher::CallEvent(changeEvent);
}

//////////////////////////////////////////////////////////////////////////
