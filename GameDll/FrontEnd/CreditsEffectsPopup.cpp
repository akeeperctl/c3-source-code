#include "StdAfx.h"
#include "CreditsEffectsPopup.h"

#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/DatabaseManager.h"
#include "Flash/Flash.h"
#include "IItemSystem.h"
#include "ItemSharedParams.h"
#include "WeaponStats.h"
#include "Game.h"
#include "HUD/HUD.h"
#include "HUD/HUDTacticalInformations.h"
#include "HUD/HUDUtils.h"
#include "GameActions.h"
#include <IFlashPlayer.h>

//////////////////////////////////////////////////////////////////////////

CCreditsEffectsPopup::CCreditsEffectsPopup()
	: m_pPlayer(NULL)
	, m_bCloseOnNextUpdate(false)
	, m_flashPath("/libs/ui/general/credits_effects.gfx")
{
	m_id = CryStringUtils::CalculateHash(GetName());
	m_signals[eShot1].SetSignal("credits_shot_loop");
	m_signals[eShot2].SetSignal("credits_shot2_loop");
	m_signals[eEngine].SetSignal("credits_engine_loop");
}



CCreditsEffectsPopup::~CCreditsEffectsPopup()
{
}



/*static*/ void CCreditsEffectsPopup::Show()
{
	g_pGame->GetWarnings()->AddCustomWarningPopUp(GetCreditsEffectsPopupName());
}



void CCreditsEffectsPopup::Init(IFlashPlayer* pPlayer)
{
}



void CCreditsEffectsPopup::PreDelete()
{
}



void CCreditsEffectsPopup::InitFromXml(const IItemParamsNode* pXMLParams)
{
	m_flashPath = pXMLParams->GetAttribute("flashPath");
}



bool CCreditsEffectsPopup::AddWarningPopUp()
{
	bool bSuccessful = false;

	CRY_ASSERT(m_pPlayer==NULL);
	if (m_pPlayer)
	{
		RemoveWarningPopUp();
	}

	m_pPlayer = CFlash::CreateSafeFlashPlayerInstance(GetFlashPath(), IFlashPlayer::eCat_Temp_TessHeavy);
	if(m_pPlayer)
	{
		g_pGame->GetWarnings()->InitPopupFlashPlayerInstance(m_pPlayer);
		Init(m_pPlayer);

		m_bCloseOnNextUpdate = false;
		bSuccessful = true;
	}

	return bSuccessful;
}



void CCreditsEffectsPopup::RemoveWarningPopUp()
{
	PreDelete();
	SAFE_RELEASE(m_pPlayer);
}



void CCreditsEffectsPopup::Update(float frameTime)
{
	if(m_bCloseOnNextUpdate)
	{
		Close();
		return;
	}
	if (m_pPlayer)
	{
		m_pPlayer->Advance(frameTime);
	}
}



void CCreditsEffectsPopup::OnCommand(const char* command, const char* param)
{
	if(stricmp(command, "close")==0)
	{
		m_bCloseOnNextUpdate = true;
	}
	/*else if(stricmp(command, "start_loop")==0)
	{
		if(param!=NULL && param[0]!= '\0')
		{
			int loopsound = atoi(param);
			if(loopsound>=0 && loopsound<eNumLoopSounds)
			{
				m_signals[loopsound].Play();
			}
		}
	}
	else if(stricmp(command, "stop_loop")==0)
	{
		if(param!=NULL && param[0]!='\0')
		{
			int loopsound = atoi(param);
			if(loopsound>=0 && loopsound<eNumLoopSounds)
			{
				m_signals[loopsound].Play();
			}
		}
	}*/
	else
	{
		CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashMenu();
		if(pFrontEnd!=NULL)
		{
			pFrontEnd->HandleFSCommand(command, param);
		}
	}
}




bool CCreditsEffectsPopup::OnInputEvent(const SInputEvent &rInputEvent)
{
	if(m_pPlayer)
	{
		const bool isAnalogInput = IsAnalogInput(rInputEvent);
		if(rInputEvent.state == eIS_Pressed || rInputEvent.state == eIS_Released || isAnalogInput)
		{

			bool forwardBackSwapped = (gEnv->pInput->GetPlatformFlags() & eIPF_SwapFrontEndForwardAndBack);
			EKeyId ePS3KeyIdConfirm = forwardBackSwapped? eKI_PS3_Circle : eKI_PS3_Cross;
			EKeyId ePS3KeyIdDecline = forwardBackSwapped? eKI_PS3_Cross : eKI_PS3_Circle;
			EKeyId eXIKeyIdDecline = eKI_XI_B;

			const bool confirmInput = (rInputEvent.keyId == eKI_Enter || rInputEvent.keyId == eKI_NP_Enter);
			const bool cancelInput = rInputEvent.keyId == eKI_Escape;

			if(rInputEvent.keyId == ePS3KeyIdDecline || rInputEvent.keyId == eXIKeyIdDecline || cancelInput)
			{
				Close();
			}
			else
			{
				SFlashVarValue args[3] = {rInputEvent.keyName.c_str(), (rInputEvent.state == eIS_Pressed ? 1 : 0), 0};
				if(isAnalogInput)
				{
					args[2] = rInputEvent.value;
				}
				m_pPlayer->Invoke("navigateShip", args, 3);
			}
		}
	}
	return true;
}



bool CCreditsEffectsPopup::IsAnalogInput(const SInputEvent &rInputEvent)
{
	if(rInputEvent.state == eIS_Changed)
	{
		if(	rInputEvent.keyId == eKI_XI_ThumbLX ||
			rInputEvent.keyId == eKI_XI_ThumbLY ||
			rInputEvent.keyId == eKI_XI_ThumbRX ||
			rInputEvent.keyId == eKI_XI_ThumbRY)
		{
			return true;
		}
	}
	return false;
}



bool CCreditsEffectsPopup::OnInputEventUI(const SInputEvent &rInputEvent)
{
	return false;
}



void CCreditsEffectsPopup::OnControlSchemeChanged(const EControlScheme curControlScheme)
{
	if(m_pPlayer)
	{
		m_pPlayer->Invoke1("ControlSchemeChanged", SFlashVarValue((int)curControlScheme));
	}
}



void CCreditsEffectsPopup::Close()
{
	CWarningsManager* pWarnings = g_pGame->GetWarnings();
	if( pWarnings )
	{
		pWarnings->RemoveCustomWarningPopUp(GetCreditsEffectsPopupName());
	}
}
