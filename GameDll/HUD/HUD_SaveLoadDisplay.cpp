/*
SaveLoad Icon/Text hud object, Jan Mueller, 2010
*/

#include "StdAfx.h"
#include "HUD_SaveLoadDisplay.h"
#include "HUD/HUD.h"
#include "HUD/IHUDAsset.h"
#include "Graphics/2DRenderUtils.h"
#include "GodMode.h"
#include "GameCVars.h"
#include "FrontEnd/FlashFrontEnd.h"

//////////////////////////////////////////////////////////////////////////
CHUD_SaveLoadDisplay::CHUD_SaveLoadDisplay() 
: m_saveLoadDisplay(NULL)
, m_visible(false)
, m_active(true)
{

}

//////////////////////////////////////////////////////////////////////////
CHUD_SaveLoadDisplay::~CHUD_SaveLoadDisplay()
{

}

//////////////////////////////////////////////////////////////////////////
void CHUD_SaveLoadDisplay::Init()
{
	IHUDAsset* pAsset = GetAsset("saveicon");
	if (pAsset && pAsset->IsLoaded())
	{
		HUD_FLASHVAROBJ_REG(pAsset, "SaveProgress", m_saveLoadDisplay);		
		if(m_saveLoadDisplay)
		{
			m_saveLoadDisplay->SetVisible(m_visible && m_active);
		}
	}
	else
	{
		m_saveLoadDisplay = FlashUtils::GetNullFlashVariableObject();
	}
}

//////////////////////////////////////////////////////////////////////////
void CHUD_SaveLoadDisplay::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_saveLoadDisplay);		
}

//////////////////////////////////////////////////////////////////////////
void CHUD_SaveLoadDisplay::OnHUDEvent( const SHUDEvent& event )
{
	switch(event.eventType)
	{
	case eHUDEvent_OnUpdate:
		{
			const float frameTime = event.eventFloatData;
			AlwaysUpdate(frameTime);
		}
		break;
		case eHUDEvent_OnSubtitlesDraw:
		{
			DrawSaveIcon();
			break;
		}
		case eHUDEvent_OnFileIO:
		{
			bool visible = event.GetData(0).GetBool();
			SetIconVisible(visible);
			break;
		}
		case eHUDEvent_OnGameLoad:
		{
			SetIconVisible(false);
			break;
		}
		case eHUDEvent_OnEndActivateNewState:
		{
			SetIconVisible(m_visible && m_active);
			break;
		}
		default :
		{
			HUDWarning( "HUD: UNHANDLED HUDEVENT in CHUD_SaveLoadDisplay" );
			break;
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CHUD_SaveLoadDisplay::StateActivated( const bool active )
{
/*
	inherited::StateActivated(active);

	m_active = active;

	if(m_saveLoadDisplay)
	{
		m_saveLoadDisplay->SetVisible(m_visible && active);
	}
*/
}

//////////////////////////////////////////////////////////////////////////
void CHUD_SaveLoadDisplay::SetIconVisible(const bool visible)
{
	m_visible = visible;

	IHUDAsset* pAsset = GetAsset("saveicon");
	if (pAsset)
	{
		if(visible && !pAsset->IsLoaded())
		{
			pAsset->LoadOnDemand();
			Init();

			if(m_saveLoadDisplay)
			{
				m_saveLoadDisplay->SetVisible(visible && m_active);
			}
		}
		else if(!visible && pAsset->IsLoaded() && pAsset->IsLoadableOnDemand())
		{
			PreDelete();
			pAsset->UnloadOnDemand();
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CHUD_SaveLoadDisplay::AlwaysUpdate(float frameTime)
{
	if(!m_visible || !m_active)
		return;

	IHUDAsset* pAsset = GetAsset("saveicon");
	IF_UNLIKELY(!pAsset || !pAsset->IsLoaded())
		return;

	pAsset->Update(frameTime);
}

//////////////////////////////////////////////////////////////////////////
void CHUD_SaveLoadDisplay::DrawSaveIcon()
{
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	IF_UNLIKELY(!pFlashFrontEnd || (pFlashFrontEnd->IsMenuLoaded() && !pFlashFrontEnd->IsCustomizing()))
		return;

	if(!m_visible || !m_active)
		return;

	IHUDAsset* pAsset = GetAsset("saveicon");
	IF_UNLIKELY(!pAsset || !pAsset->IsLoaded())
		return;

	pAsset->Draw();
}
