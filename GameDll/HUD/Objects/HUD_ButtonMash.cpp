#include "StdAfx.h"
#include "HUD_ButtonMash.h"
#include "HUD/IHUDAsset.h"

#include "HUD/ControllerButtons.h"

#include "FrontEnd/FlashFrontEnd.h"

//////////////////////////////////////////////////////////////////////////

IMPLEMENT_TYPE(CHUD_ButtonMash);


CHUD_ButtonMash::CHUD_ButtonMash()
: m_bar(NULL)
, m_barShadow(NULL)
, m_pc(NULL)
, m_console(NULL)
, m_dirty(eDF_None)
, m_active(false)
{
}



CHUD_ButtonMash::~CHUD_ButtonMash()
{
}



void CHUD_ButtonMash::Init()
{
	IHUDAsset* pAsset = GetAsset("asset");
	if (pAsset->IsLoaded())
	{
		m_button.SetAsset(pAsset, "Console.ConsoleButton.Icon");
		HUD_FLASHVAROBJ_REG( pAsset, "Bar", m_bar);
		HUD_FLASHVAROBJ_REG( pAsset, "BarShadow", m_barShadow);
		HUD_FLASHVAROBJ_REG( pAsset, "PC", m_pc);
		HUD_FLASHVAROBJ_REG( pAsset, "Console", m_console);

		CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashMenu();
		if(pFrontEnd)
		{
			OnControlSchemeChanged(pFrontEnd->GetCurControlScheme());
		}
	}
}



void CHUD_ButtonMash::PreDelete()
{
	m_button.ClearAsset();
	HUD_FLASHOBJ_SAFERELEASE(m_bar);
	HUD_FLASHOBJ_SAFERELEASE(m_barShadow);
	HUD_FLASHOBJ_SAFERELEASE(m_pc);
	HUD_FLASHOBJ_SAFERELEASE(m_console);
	m_barValue = 1.0f;
	m_buttonPC.clear();
	m_buttonConsole.clear();
}



void CHUD_ButtonMash::OnHUDEvent(const SHUDEvent& event)
{
	switch (event.eventType)
	{
	case eHUDEvent_OnButtonMashSequence:
		{
			const bool active = event.GetData(0).GetBool();
			const float barValue = event.GetData(1).GetFloat();
			const char* buttonPC = static_cast<const char*>(event.GetData(2).GetPtr());
			const char* buttonConsole = static_cast<const char*>(event.GetData(3).GetPtr());

			if(m_active != active)
			{
				m_active = active;
				m_dirty |= eDF_BarValue;
				m_dirty |= (active ? eDF_Start : eDF_Stop);
			}

			if(m_barValue != barValue)
			{
				m_barValue = barValue;
				m_dirty |= eDF_BarValue;
			}

			if(m_buttonConsole.compareNoCase(buttonConsole))
			{
				m_buttonConsole = buttonConsole;
				m_dirty |= eDF_ButtonFace;
			}

			if(m_buttonPC.compareNoCase(buttonPC))
			{
				m_buttonPC = buttonPC;
				m_dirty |= eDF_ButtonFace;
			}
		}
		break;
	case eHUDEvent_OnControlSchemeSwitch:
		{
			EControlScheme controlScheme = (EControlScheme)event.GetData(0).GetInt();
			OnControlSchemeChanged(controlScheme);
		}
		break;
	}
}



void CHUD_ButtonMash::OnControlSchemeChanged(const EControlScheme controlScheme)
{
	const bool isConsole = controlScheme==eControlScheme_PS3Controller || controlScheme==eControlScheme_XBoxController;
	if(m_pc)
	{
		m_pc->SetVisible(!isConsole);
	}
	if(m_console)
	{
		m_console->SetVisible(isConsole);
	}
}



void CHUD_ButtonMash::Update(float frameTime)
{
	IHUDAsset* pAsset = GetAsset("asset");

	if((m_dirty&eDF_Start)!=0)
	{
		if (!pAsset->IsLoaded())
		{
			pAsset->LoadOnDemand();
			Init();
		}
	}

	
	if((m_dirty&eDF_BarValue)!=0 && m_bar && m_barShadow)
	{
		SFlashDisplayInfo info;
		info.SetXScale(m_barValue * 100.0f);
		m_bar->SetDisplayInfo(info);
		m_barShadow->SetDisplayInfo(info);
	}

	
	if((m_dirty&eDF_ButtonFace)!=0 && m_pc)
	{
		CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashMenu();
		if(pFrontEnd)
		{
			CryFixedStringT<32> keyName("");
			keyName.Format("@cc_%s", m_buttonPC.c_str());
			m_pc->SetMember("PCText", keyName.c_str());
		}

		m_button.SetIcon(CControllerButtons::GetButtonFrame(m_buttonConsole, false));
		IFlashVariableObject* pInnerButton = NULL;
		HUD_FLASHVAROBJ_REG( pAsset, "Console.ConsoleButton.Icon.Icons.Icon", pInnerButton);
		pInnerButton->GotoAndPlay(2);
		HUD_FLASHOBJ_SAFERELEASE(pInnerButton);
	}

	
	if((m_dirty&eDF_Stop)!=0)
	{
		if (pAsset->IsLoaded() && pAsset->IsLoadableOnDemand())
		{
			PreDelete();
			pAsset->UnloadOnDemand();
		}
	}

	if(m_active)
	{
		pAsset->Update(frameTime);
	}

	m_dirty = eDF_None;
}



void CHUD_ButtonMash::Draw()
{
	if(m_active)
	{
		GetAsset("asset")->Draw();
	}
}

//////////////////////////////////////////////////////////////////////////