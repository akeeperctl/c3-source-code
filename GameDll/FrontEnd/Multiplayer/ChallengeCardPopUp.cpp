#include "StdAfx.h"
#include "ChallengeCardPopUp.h"

//--------------------------------------------------------------------------------------------------------------

#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndAudio.h"
#include "Flash/Flash.h"
#include "GameActions.h"

#include "Challenges/ChallengeManager.h"
#include "Challenges/PlayerChallengeCard.h"

#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDUtils.h"
#include "HUD/ControllerButtons.h"

#include <IFlashPlayer.h>

//--------------------------------------------------------------------------------------------------------------

#define CCPU_FSCOMMAND_ACCEPT								"accept_button_pressed"

//--------------------------------------------------------------------------------------------------------------

CChallengeCardPopUp::CChallengeCardPopUp()
: m_pFlashPlayer(NULL)
, m_pRoot(NULL)
, m_bUpdateNextFrame(false)
, m_bCloseNextFrame(false)
{
	m_id = CryStringUtils::CalculateHash(GetName());
}

CChallengeCardPopUp::~CChallengeCardPopUp()
{
}

void CChallengeCardPopUp::PreDelete()
{
	FE_FLASHOBJ_SAFERELEASE(m_pRoot);

	m_uiChallengeCard.PreDelete();
}

void CChallengeCardPopUp::Init(IFlashPlayer* pFlashPlayer)
{
	assert(pFlashPlayer);
	if(pFlashPlayer)
	{
		pFlashPlayer->Advance(0.f); // Advance to be sure challenge card loader has been loaded

		FE_FLASHVAROBJ_REG(pFlashPlayer,	"_root", m_pRoot);

		m_uiChallengeCard.Init(pFlashPlayer, "_root.");

		// Pad Btn
		IFlashVariableObject *pPadCaption = NULL;
		FE_FLASHVAROBJ_REG(pFlashPlayer,	"PadButton.Caption", pPadCaption);
		pPadCaption->SetText("@menu_nav_caption_select");
		FE_FLASHOBJ_SAFERELEASE(pPadCaption);

		CControllerButtons button;
		button.SetAsset(m_pFlashPlayer, "PadButton.Icon");
		button.SetMenuButton("confirm");
		button.ClearAsset();

	
		IFlashVariableObject *pPadBackCaption = NULL;
		FE_FLASHVAROBJ_REG(pFlashPlayer,	"PadButtonBack.Caption", pPadBackCaption);
		pPadBackCaption->SetText("@menu_nav_caption_back");
		FE_FLASHOBJ_SAFERELEASE(pPadBackCaption);
		
		CControllerButtons buttonCancel;
		buttonCancel.SetAsset(m_pFlashPlayer, "PadButtonBack.Icon");
		buttonCancel.SetMenuButton("back");
		buttonCancel.ClearAsset();


		m_pRoot->Invoke0("Init");
	}
}


void CChallengeCardPopUp::InitFromXml(const IItemParamsNode* pXMLParams)
{
	m_flashPath = pXMLParams->GetAttribute("flashPath");

	CRY_ASSERT_MESSAGE(!m_flashPath.empty(), "CChallengeCardPopUp is missing flashPath param!");
}

bool CChallengeCardPopUp::AddWarningPopUp()
{
	bool bSuccessful = false;

	CRY_ASSERT(m_pFlashPlayer==NULL);
	if (m_pFlashPlayer)
	{
		RemoveWarningPopUp();
	}

	m_pFlashPlayer = CFlash::CreateSafeFlashPlayerInstance(GetFlashPath(), IFlashPlayer::eCat_Temp_TessHeavy);
	if(m_pFlashPlayer)
	{
		g_pGame->GetWarnings()->InitPopupFlashPlayerInstance(m_pFlashPlayer);

		bSuccessful = true;
	}

	return bSuccessful;
}

void CChallengeCardPopUp::InitWarningPopUp()
{
	Init(m_pFlashPlayer);

	if (CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu())
	{
		if (CFrontEndAudio *pFrontEndAudio = pFlashFrontEnd->GetAudio())
		{
			pFrontEndAudio->PlaySound(CFrontEndAudio::eFES_EnterScreen, true);
		}
	}

	m_bUpdateNextFrame = true;	
}

void CChallengeCardPopUp::RemoveWarningPopUp()
{
	PreDelete();
	SAFE_RELEASE(m_pFlashPlayer);
}

void CChallengeCardPopUp::Update(float frameTime)
{
	if (m_pFlashPlayer)
	{
		m_pFlashPlayer->Advance(frameTime);

		if (m_bUpdateNextFrame)
		{
			m_bUpdateNextFrame = false;
			m_uiChallengeCard.UpdateDisplay(m_pFlashPlayer);
		}

		if (m_bCloseNextFrame)
		{
			m_bCloseNextFrame = false;
			CloseMe();
		}
	}
}

void CChallengeCardPopUp::OnCommand(const char* command, const char* param)
{
	CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();
	CFrontEndAudio *pFrontEndAudio = pFlashFrontEnd ? pFlashFrontEnd->GetAudio() : NULL;
	if(pFrontEndAudio && pFrontEndAudio->HandleCommand(command))
	{
		return;
	}
	else if (m_uiChallengeCard.OnCommand(command, param))
	{
		return;
	}
	else if (stricmp(command, CCPU_FSCOMMAND_ACCEPT)==0)
	{
		m_bCloseNextFrame = true;
	}
	else 
	{
		CRY_ASSERT_MESSAGE( !"UNKNOWN COMMAND!", string().Format("<CChallengeCardPopUp>: '%s' is an unknown command!", command).c_str() );
	}
}

bool CChallengeCardPopUp::OnInputEvent(const SInputEvent &rInputEvent)
{
	bool handled = false;
	
	if (rInputEvent.state==eIS_Pressed)
	{
		const bool cancelInput = (rInputEvent.keyId == eKI_Escape);
		if(cancelInput)
		{
			CloseMe();
			handled = true;
		}
	}

	return handled;
}

bool CChallengeCardPopUp::OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent)
{
	bool handled = true;	// Note: Defaults to true.
	
	const char* forwardCmd = "confirm";
	const char* backCmd = "back";
	const bool forwardBackSwapped = (gEnv->pInput->GetPlatformFlags() & eIPF_SwapFrontEndForwardAndBack);

	const CGameActions& actions = g_pGame->Actions();
	if (action == actions.menu_scrollup)
	{
		m_pFlashPlayer->Invoke1("navigate", "scrollup");
	}
	else if (action == actions.menu_scrolldown)
	{
		m_pFlashPlayer->Invoke1("navigate", "scrolldown");
	}
	else if ( action == actions.menu_confirm || action == actions.menu_confirm2)
	{
		if( forwardBackSwapped )
		{
			CloseMe();
		}
		else
		{
			m_pFlashPlayer->Invoke1("navigate", forwardCmd);
		}
	}
	else if (action == actions.menu_back )
	{
		if( forwardBackSwapped )
		{
			m_pFlashPlayer->Invoke1("navigate", forwardCmd);
		}
		else
		{
			CloseMe();
		}
	}
	else if (action == actions.menu_up)
	{
		m_pFlashPlayer->Invoke1("navigate", "up");
	}
	else if (action == actions.menu_down)
	{
		m_pFlashPlayer->Invoke1("navigate", "down");
	}
	else if (action == actions.menu_left)
	{
		m_pFlashPlayer->Invoke1("navigate", "left");
	}
	else if (action == actions.menu_right)
	{
		m_pFlashPlayer->Invoke1("navigate", "right");
	}
	else if (action == actions.menu_input_1)
	{
		m_pFlashPlayer->Invoke1("navigate", "y");
	}
	else if (action == actions.menu_input_2)
	{
		m_pFlashPlayer->Invoke1("navigate", "x");
	}
	else
	{
		// If none of the above, it hasn't been handled
		handled = false;
	}

	return handled;
}

void CChallengeCardPopUp::OnControlSchemeChanged(const EControlScheme curControlScheme)
{
	if (m_pFlashPlayer)
	{
		m_pFlashPlayer->Invoke1("ControlSchemeChanged", SFlashVarValue(curControlScheme));
	}
}

void CChallengeCardPopUp::CloseMe()
{
	// Refresh challenge bar
	if (CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu())
	{
		pFlashFrontEnd->HandleCurrentScreenCommand("mp_challenge_bar_refresh", "", NULL);

		if (CFrontEndAudio *pFrontEndAudio = pFlashFrontEnd->GetAudio())
		{
			pFrontEndAudio->PlaySound(CFrontEndAudio::eFES_Cancel, true);
		}
	}

	CWarningsManager* pWarnings = g_pGame->GetWarnings();
	if( pWarnings )
	{
		pWarnings->RemoveCustomWarningPopUp(GetChallengeCardPopUpName());
	}
}

//--------------------------------------------------------------------------------------------------------------
