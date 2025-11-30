/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2009.
-------------------------------------------------------------------------
Description: Perk icon data
-------------------------------------------------------------------------
History:
- 2:10:2009: Created by Tim Furnish (split out of Perk.cpp)

*************************************************************************/

#include "StdAfx.h"
#include "PerkIconData.h"
#include "PerkDbgDisplay.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUD.h"

#if 0
CPerkIconData * CPerkIconData::s_localPlayerIconData = NULL;
EntityId CPerkIconData::s_localPlayerEntityId = 0;

void CPerkIconData::AddIcon(EPerks perk)
{
	for (int i = 0; i < k_numberOfPerkIcons; ++ i)
	{
		if (m_icons[i].m_perkID == ePerk_Null)
		{
			m_icons[i].m_perkID = perk;

			// This structure should already have been cleared, so there's no need to set these again... let's just sanity check 'em. [TF]
			CRY_ASSERT(m_icons[i].m_drainAmount == 0.f);
			CRY_ASSERT(m_icons[i].m_pulse == 0.f);
			CRY_ASSERT(m_icons[i].m_alpha == 100.f);
			CRY_ASSERT((m_icons[i].m_flags & SSinglePerkIconInfo::eSSPIIF_Usable));
			CRY_ASSERT(m_icons[i].m_promptInfo.GetType() == kCITV_none);
			return;
		}
	}

#ifndef _RELEASE
	CPerk * perkInstance = CPerk::GetInstance();
	CRY_ASSERT_MESSAGE(0, string().Format("Too many active perks, can't add icon for perk %d!", perk));
#endif
}

CPerkIconData::SSinglePerkIconInfo * CPerkIconData::Find(EPerks perk)
{
	for (int i = 0; i < k_numberOfPerkIcons; ++ i)
	{
		if (m_icons[i].m_perkID == perk)
		{
			return & m_icons[i];
		}
	}

	CRY_ASSERT_MESSAGE(0, string().Format("Perk %d not in icon set!", perk));
	return NULL;
}

void CPerkIconData::RemoveIcon(EPerks perk)
{
	SSinglePerkIconInfo * icon = Find(perk);
	if(icon)
	{
		icon->Clear();
	}
	
}

void CPerkIconData::SetIconDrainAmount(EPerks perk, float drainAmount, bool usable)
{
	SSinglePerkIconInfo * icon = Find(perk);

	if(icon)
	{
		if ( usable != ((icon->m_flags & SSinglePerkIconInfo::eSSPIIF_Usable)>0) )
		{
			if(usable)
			{
				icon->m_pulse = 1.0f;
				icon->m_flags |= SSinglePerkIconInfo::eSSPIIF_Usable;
			}
			else
			{
				icon->m_flags ^= SSinglePerkIconInfo::eSSPIIF_Usable;
			}
		}

		icon->m_drainAmount = drainAmount;
	}
}

void CPerkIconData::SetIconFlashing(EPerks perk, float time)
{
	SSinglePerkIconInfo * icon = Find(perk);

	if(icon)
	{
		icon->m_flashTimer = time;
		icon->m_alphaTarget = 0.f;
	}
}

void CPerkIconData::Tick(float frameTime)
{
	CPerkManager * perkInstance = CPerkManager::GetInstance();

	for(int i = 0 ; i < k_numberOfPerkIcons; i++)
	{
		CPerkIconData::SSinglePerkIconInfo * iconInfo = & m_icons[i];
		if (iconInfo->m_perkID != ePerk_Null)
		{
			const SPerkData * perkData = perkInstance->GetPerkData(iconInfo->m_perkID);
			PerkDbgDisplay("Perk icon %d = %s (alpha=%.2f)", i, perkData->GetIDName(), iconInfo->m_alpha);
			if(iconInfo->m_pulse > 0.0f)
			{
				iconInfo->m_pulse -= (frameTime / perkInstance->GetVars()->perk_icon_pulse_time);
			}

			if(iconInfo->m_flashTimer > 0.f)
			{
				iconInfo->m_flashTimer -= frameTime;

				float deltaAlpha = frameTime * 200.f * g_pGame->GetHUD()->GetCVars()->hud_perk_iconFlashRate; //times 200 to accommodate alpha changing from 100 -> 0 -> 100
				iconInfo->m_alpha += iconInfo->m_alpha > iconInfo->m_alphaTarget ? -deltaAlpha : deltaAlpha;

				if(iconInfo->m_alpha > 100.f)
				{
					iconInfo->m_alpha = 100.f - (iconInfo->m_alpha - 100.f); //wrapping value round
					iconInfo->m_alphaTarget = 0.f;
				}
				else if(iconInfo->m_alpha < 0.f)
				{
					iconInfo->m_alpha = -iconInfo->m_alpha; //wrapping value round
					iconInfo->m_alphaTarget = 100.f;
				}
			}
			else if(iconInfo->m_alpha < 100.f)
			{
				float newAlpha = iconInfo->m_alpha + frameTime * 200.f * g_pGame->GetHUD()->GetCVars()->hud_perk_iconFlashRate; //times 200 to accommodate alpha changing from 100 -> 0 -> 100
				iconInfo->m_alpha = min(100.f, newAlpha);
			}
		}
	}
}

CControllerInputRenderInfo * CPerkIconData::GetIconInputPrompt(EPerks perk)
{
	SSinglePerkIconInfo * icon = Find(perk);
	if(icon)
	{
		return &icon->m_promptInfo;
	}

	return NULL;
}

void CPerkIconData::Reset()
{
	for (int i = 0; i < k_numberOfPerkIcons; ++ i)
	{
		m_icons[i].Clear();
	}
}

void CPerkIconData::SSinglePerkIconInfo::Clear()
{
	m_perkID = ePerk_Null;
	m_pulse = 0.f;
	m_promptInfo.Clear();
	m_drainAmount = 0.f;
	m_alpha = 100.f;
	m_alphaTarget = 0.f;
	m_flashTimer = 0.f;

	// Flags
	m_flags = eSSPIIF_Usable;
}

//---------------------------------------------------------------------
CPerkIconData::CPerkIconData()
{
	assert (s_localPlayerIconData == NULL);
	s_localPlayerIconData = this;

	Reset();
}

CPerkIconData::~CPerkIconData()
{
	assert (s_localPlayerIconData == this);
	s_localPlayerIconData = NULL;
}

/*static*/ void CPerkIconData::SetLocalPlayerEntityId(EntityId who)
{
	if (who == 0)
	{
		CRY_ASSERT_MESSAGE (s_localPlayerEntityId != 0, "CPerkIconData already knows there's no local player!");
		s_localPlayerIconData->Reset();
	}
	else
	{
		CRY_ASSERT_MESSAGE (s_localPlayerEntityId == 0, string().Format("CPerkIconData thinks entity %d is local player, now overwriting this with entity %d", s_localPlayerEntityId, who));
	}

	s_localPlayerEntityId = who;
}

/*static*/ CPerkIconData * CPerkIconData::GetForEntity(EntityId who)
{
	assert (who);
	return (who == s_localPlayerEntityId) ? s_localPlayerIconData : NULL;
}
#endif