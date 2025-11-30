#include "StdAfx.h"
#include "HUD/Objects/HUD_AmmoLog.h"

#include "HUD/HUDUtils.h"
#include "HUD/HUD_BootSystem.h"

#define AMMOLOG_FADE_TIME 2.0f
#define AMMOLOG_DISPLAY_TIME 5.0f


//////////////////////////////////////////////////////////////////////////


CHUD_AmmoLog::CHUD_AmmoLog()
	: m_dirty(eDF_None)
	, m_root(NULL)
	, m_hasActiveEntries(false)
	, m_weaponInfoVisible(false)
	, m_stateActive(false)
	, m_forceInfiniteInventoryAmmo(false)
	, m_isBooting(false)
{
}



CHUD_AmmoLog::~CHUD_AmmoLog()
{
}



void CHUD_AmmoLog::Init()
{
	HUD_FLASHVAROBJ_REG(GetAsset("log"), "Root_AmmoLog", m_root);
}



void CHUD_AmmoLog::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_root);
}



void CHUD_AmmoLog::OnHUDEvent(const SHUDEvent& event)
{
	switch (event.eventType)
	{
	case eHUDEvent_OnAmmoPickUp:
		{
			const int difference = event.GetData(1).GetInt();
			const IEntityClass* pAmmoType = static_cast<const IEntityClass*>(event.GetData(2).GetPtr());
			if(pAmmoType != NULL)
			{
				OnAmmoPickup(difference, pAmmoType);
			}
		}
		break;
	case eHUDEvent_OnItemPickUp:
		{
			for(int i=0; i<NUM_AVAILABLE_AMMO_LINES; ++i)
			{
				m_entries[i].m_timer = 0.0f;
			}

			m_dirty |= eDF_ItemPickup|eDF_AmmoPickup;
		}
		break;
	case eHUDEvent_OnWeaponInfoChanged:
		{
			const bool weaponInfoVisible = event.GetData(0).GetBool();
			m_weaponInfoVisible = weaponInfoVisible;
			UpdateVisible();
		}
		break;
	case eHUDEvent_ForceInfiniteAmmoIcon:
		{
			const bool force = event.GetData(0).GetBool();
			const bool inventoryAmmo = event.GetData(2).GetBool();

			m_forceInfiniteInventoryAmmo = force && inventoryAmmo;
		}
		break;
	case eHUDEvent_HUDBoot:
		{
			const EBootableSystemAction action = static_cast<EBootableSystemAction>(event.GetData(0).GetInt());
			const char* specificName = NULL;
			if(event.GetDataSize() > 1)
			{
				specificName = (const char*)event.GetData(1).GetPtr();
			}
			m_isBooting = action!=eBootAction_NormalState && (specificName==NULL || stricmp(specificName, "AmmoLog")==0);
			UpdateVisible();
		}
		break;
	case eHUDEvent_OnHUDReload:
		{
			m_isBooting = false;
			UpdateVisible();
		}
		break;
	}
}



void CHUD_AmmoLog::Update(float frameTime)
{
	float maxTimeLeft = 0.0f;

	for(int i=0; i<NUM_AVAILABLE_AMMO_LINES; ++i)
	{
		float timer = m_entries[i].m_timer;
		if(timer > 0.0f)
		{
			timer -= frameTime;
			m_entries[i].m_timer = timer;

			if(timer <= 0.0f)
			{
				m_dirty |= eDF_AmmoPickup;
			}
			else if(timer > maxTimeLeft)
			{
				maxTimeLeft = timer;
			}
		}
	}

	if(m_dirty&eDF_AmmoPickup)
	{
		UpdateLog();
	}

	if(maxTimeLeft>0.0f)
	{
		SetFade(min(maxTimeLeft / AMMOLOG_FADE_TIME, 1.0f));
	}

	m_dirty = eDF_None;
}



void CHUD_AmmoLog::StateActivated(const bool active)
{
	m_stateActive = active;
	UpdateVisible();
}



void CHUD_AmmoLog::UpdateVisible()
{
	SetVisible(m_stateActive && m_hasActiveEntries && !m_weaponInfoVisible && !m_isBooting);
}


void CHUD_AmmoLog::UpdateLog()
{
	CryFixedWStringT<512> resultString(L"");
	for(int i=0; i<NUM_AVAILABLE_AMMO_LINES; ++i)
	{
		float timer = m_entries[i].m_timer;
		if(timer > 0.0f)
		{
			if(!resultString.empty())
			{
				resultString.append(L"\n");
			}
			resultString.append(m_entries[i].m_text.c_str());
		}
	}

	m_root->SetMember("LogContent", resultString.c_str());

	const bool hasActiveEntries = !resultString.empty();
	m_hasActiveEntries = hasActiveEntries;
	UpdateVisible();
}



void CHUD_AmmoLog::OnAmmoPickup(const int increase, const IEntityClass* pAmmoClass)
{
	if(increase<=0)
	{
		return;
	}

	if(m_dirty&eDF_ItemPickup)
	{
		return;
	}

	 IF_UNLIKELY(m_forceInfiniteInventoryAmmo)
	 {
		 return;
	 }

	for(int i=0; i<NUM_AVAILABLE_AMMO_LINES; ++i)
	{
		float timer = m_entries[i].m_timer;
		if(timer <= 0.0f)
		{
			const char* line = "%1x %2";
			CryFixedStringT<8> amount;
			amount.Format("%d", increase);
			CryFixedStringT<64> bullet;
			bullet.Format("@mp_e%s", pAmmoClass->GetName());
			m_entries[i].m_text = CHUDUtils::LocalizeStringW(line, amount.c_str(), bullet.c_str());
			m_entries[i].m_timer = AMMOLOG_DISPLAY_TIME;
			break;
		}
	}

	m_dirty |= eDF_AmmoPickup;
}



void CHUD_AmmoLog::SetFade(const float ratio)
{
	SFlashDisplayInfo info;
	info.SetAlpha(100.0f * ratio);
	m_root->SetDisplayInfo(info);
}


//////////////////////////////////////////////////////////////////////////
