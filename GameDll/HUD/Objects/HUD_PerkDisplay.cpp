#include "StdAfx.h"
#include "HUD_PerkDisplay.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDCVars.h"

#include "Player.h"
#include "SPPerkDistribution.h"

IMPLEMENT_TYPE(CHUD_PerkDisplay);


//////////////////////////////////////////////////////////////////////////


void CHUD_PerkDisplay::SPerkIcon::Init(IHUDAsset* pAsset, const char* category, const char* path)
{
	m_category = category;
	HUD_FLASHVAROBJ_REG(pAsset, path, m_object);
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Radar", m_parent);

	CryFixedStringT<64> tmp;
	tmp.Format("%s.PerkIcon", path);
	HUD_FLASHVAROBJ_REG(pAsset, tmp.c_str(), m_icon);
	m_valueMemberName.Format("%sValue", category);
	m_alphaMemberName.Format("%sAlpha", category);
	m_maximumMemberName.Format("%sMax", category);

	m_icon->SetVisible(false);
}



void CHUD_PerkDisplay::SPerkIcon::UpdateFromName()
{
	IF_UNLIKELY(!m_icon || !m_parent)
		return;

	if(!m_name.empty())
	{
		const char* name = m_name.c_str();
		m_parent->SetMember(m_valueMemberName.c_str(), name);
		m_icon->GotoAndStop(name);

		m_parent->SetMember(m_maximumMemberName.c_str(), m_maximum);

		SFlashDisplayInfo info;
		info.SetAlpha(100.0f);
		m_object->SetDisplayInfo(info);
		m_parent->SetMember(m_alphaMemberName.c_str(), 100.0f);
		m_object->SetVisible(true);

		m_object->Invoke0("updateIcon");
	}
	else
	{
		m_object->SetVisible(false);
		m_parent->SetMember(m_valueMemberName.c_str(), SFlashVarValue::CreateUndefined());
	}
}



void CHUD_PerkDisplay::SPerkIcon::UpdateAlpha(const float alpha)
{
	if(!m_name.empty())
	{
		SFlashDisplayInfo info;
		info.SetAlpha(alpha);
		m_object->SetDisplayInfo(info);
		m_parent->SetMember(m_alphaMemberName.c_str(), alpha);
	}
}



void CHUD_PerkDisplay::SPerkIcon::ClearAll()
{
	m_category.clear();
	m_name.clear();
	HUD_FLASHOBJ_SAFERELEASE(m_object);
	HUD_FLASHOBJ_SAFERELEASE(m_icon);
	HUD_FLASHOBJ_SAFERELEASE(m_parent);
}



void CHUD_PerkDisplay::SPerkIcon::ClearData()
{
	m_name.clear();
}


//////////////////////////////////////////////////////////////////////////


CHUD_PerkDisplay::CHUD_PerkDisplay()
: m_dirty(eDF_None)
, m_timer(0.0f)
, m_delayTime(0.0f)
, m_fadeTime(0.0f)
{
	for(int i=0; i<HUD_PERKDISPLAY_MAXPERKICONS; ++i)
	{
		SPerkIcon icon;
		m_icons.push_back(icon);
	}
}



CHUD_PerkDisplay::~CHUD_PerkDisplay()
{
	stl::free_container(m_icons);
}



void CHUD_PerkDisplay::Init()
{
	IHUDAsset* pAsset = GetAsset("perk0");
	CryFixedStringT<64> tmpPath;

	CSPPerkDistribution* pPerkDistribution = CSPPerkDistribution::GetInstance();
	if(pPerkDistribution)
	{
		const size_t count = pPerkDistribution->GetNumModules();
		size_t currentIcon = 0;

		for(uint32 index = 0; index < count; ++index)
		{
			const CSPPerkDistribution::SModuleDefinition* pModule = pPerkDistribution->GetModuleDefinition(index);

			CryFixedStringT<16> category	= pModule->m_category;

			bool categoryFound = false;

			for(int i=0; i<HUD_PERKDISPLAY_MAXPERKICONS; ++i)
			{
				if(m_icons[i].m_category==category)
				{
					categoryFound = true;
					break;
				}
			}

			if(categoryFound)
			{
				continue;
			}

			if(currentIcon<HUD_PERKDISPLAY_MAXPERKICONS)
			{
				tmpPath.Format("Root_Radar.%s.Slot", category.c_str());
				m_icons[currentIcon].Init(pAsset, category.c_str(), tmpPath.c_str());

				++currentIcon;
			}
		}
	}


}



void CHUD_PerkDisplay::PreDelete()
{
	for(int i=0; i<HUD_PERKDISPLAY_MAXPERKICONS; ++i)
	{
		m_icons[i].ClearAll();
	}
}



void CHUD_PerkDisplay::Update(float frameTime)
{
	if((m_dirty&eDF_Perks) != 0)
	{
		for(int i=0; i<HUD_PERKDISPLAY_MAXPERKICONS; ++i)
		{
			m_icons[i].UpdateFromName();
		}
	}

	if(m_delayTime > 0.0f)
	{
		float timer = m_timer + frameTime;
		if(timer >= m_delayTime)
		{
			m_delayTime = 0.0f;
			timer = 0.0f;
		}
		m_timer = timer;
	}
	else if(m_fadeTime > 0.0f)
	{
		float timer = min(m_timer + frameTime, m_fadeTime);
		const float alpha = 30.0f + (1.0f - (timer *__fres(m_fadeTime))) * 70.0f;

		for(int i=0; i<HUD_PERKDISPLAY_MAXPERKICONS; ++i)
		{
			m_icons[i].UpdateAlpha(alpha);
		}

		if(timer >= m_fadeTime)
		{
			m_fadeTime = 0.0f;
			timer = 0.0f;
		}
		m_timer = timer;
	}

	m_dirty = eDF_None;
}



void CHUD_PerkDisplay::OnHUDEvent(const SHUDEvent& event)
{
	switch(event.eventType)
	{
	case eHUDEvent_OnPerkIconChanged:
		{
			UpdatePerkIcons();
		}
		break;
	case eHUDEvent_OnInitLocalPlayer:
		{
			UpdatePerkIcons();
		}
		break;
	}
}



void CHUD_PerkDisplay::UpdatePerkIcons()
{
	CSPPerkDistribution* pPerkDistribution = CSPPerkDistribution::GetInstance();
	if(!pPerkDistribution)
		return;

	CPlayer* pPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
	if(!pPlayer)
		return;

	CryLog("HUD_PerkDisplay: PerkIcons changed!");

	const size_t count = pPerkDistribution->GetNumModules();

	for(int i=0; i<HUD_PERKDISPLAY_MAXPERKICONS; ++i)
	{
		m_icons[i].ClearData();
	}


	for(uint32 index = 0; index < count; ++index)
	{
		const CSPPerkDistribution::SModuleDefinition* pModule = pPerkDistribution->GetModuleDefinition(index);

		if(pPlayer->IsPerkSet(pModule->m_perkIds[0]))
		{
			for(int i=0; i<HUD_PERKDISPLAY_MAXPERKICONS; ++i)
			{
				SPerkIcon& icon = m_icons[i];
				if(icon.m_category == pModule->m_category)
				{
					icon.m_name = pModule->m_class.c_str();
					icon.m_maximum = (bool)pModule->m_maximumTier;
				}
			}
		}
	}

	CHUDCVars* pCVars = g_pGame->GetHUD()->GetCVars();
	if(pCVars)
	{
		m_delayTime = pCVars->hud_perk_iconFadeDelay;
		m_fadeTime = pCVars->hud_perk_iconFadeTime;
		m_timer = 0.0f;
	}

	m_dirty |= eDF_Perks;
}


//////////////////////////////////////////////////////////////////////////

