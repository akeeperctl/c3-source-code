#include "StdAfx.h"

#include "ControllerButtons.h"

#include "ActionMap.h"
#include "HUD/IHUDAsset.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "IItemSystem.h"

#include "IFlashPlayer.h"

#define ActionButton_Str "ActionButton"
#define MenuButton_Str "MenuButton"

#define ControlScheme_Keyboard_Hide_Str "Keyboard_Hide"
#define ControlScheme_KeyboardMouse_Hide_Str "KeyboardMouse_Hide"
#define ControlScheme_XBoxController_Hide_Str "XBoxController_Hide"
#define ControlScheme_PS3Controller_Hide_Str "PS3Controller_Hide"
//////////////////////////////////////////////////////////////////////////


CControllerButtons::CControllerButtons()
: m_name("")
, m_assetRootPath("")
, m_actionName("")
, m_actionMapName("")
, m_pObject(NULL)
, m_pHoldProgress(NULL)
, m_controlFlags((int)(eCF_ControlScheme_Keyboard_Hide|eCF_ControlScheme_KeyboardMouse_Hide)) // Default want to hide for keyboard,keyboardmouse
, m_lastHoldFrame(-1)
, m_bHoldTriggered(false)
, m_bDisplayButtonHolds(false)
, m_setType(eUT_None)
, m_bVisible(false)
, m_bClickable(false)
, m_icon(eButton_A_Cross)
{
}



CControllerButtons::~CControllerButtons()
{
	SAFE_RELEASE(m_pObject);
	SAFE_RELEASE(m_pHoldProgress);
}



void CControllerButtons::Initialize(const XmlNodeRef paramNode)
{
	CMenuObject::Initialize(paramNode);

	if(paramNode)
	{
		CryFixedStringT<16> readStr;

		const char* name = paramNode->getAttr("name");
		if (name)
		{
			m_name = name;
		}

		const char* assetRootPath = paramNode->getAttr("assetRootPath");
		if (assetRootPath)
		{
			m_assetRootPath = assetRootPath;
		}

		int clickable;
		bool found = paramNode->getAttr("clickable", clickable);
		if (found)
		{
			m_bClickable = (clickable != 0);
		}

		// Read in type specific data
		const char* setType = paramNode->getAttr("setType");
		if (setType)
		{
			if(!stricmp(setType, ActionButton_Str))
			{
				m_setType = eUT_ActionButton;

				const char* actionName = paramNode->getAttr("actionName");
				if (actionName)
				{
					m_actionName = actionName;
				}

				const char* actionMapName = paramNode->getAttr("actionMapName");
				if (actionMapName)
				{
					m_actionMapName = actionMapName;
				}
			}
			else if(!stricmp(setType, MenuButton_Str))
			{
				m_setType = eUT_MenuButton;
				const char* actionName = paramNode->getAttr("actionName");
				if (actionName)
				{
					m_actionName = actionName;
				}
			}
		}

		// Read in control flags
		const char* controlFlags = paramNode->getAttr("controlFlags");
		if (controlFlags && controlFlags[0]) // If not found, uses defaults in constructor
		{
			m_controlFlags = 0; // No flags set
			if(strstr(readStr, ControlScheme_Keyboard_Hide_Str))
			{
				m_controlFlags &= ~eCF_ControlScheme_Keyboard_Hide;
			}

			if(strstr(readStr, ControlScheme_KeyboardMouse_Hide_Str))
			{
				m_controlFlags &= ~eCF_ControlScheme_KeyboardMouse_Hide;
			}

			if(strstr(readStr, ControlScheme_XBoxController_Hide_Str))
			{
				m_controlFlags &= ~eCF_ControlScheme_XBoxController_Hide;
			}

			if(strstr(readStr, ControlScheme_PS3Controller_Hide_Str))
			{
				m_controlFlags &= ~eCF_ControlScheme_PS3Controller_Hide;
			}
		}
	}
}



void CControllerButtons::Announce(IFlashPlayer* pPlayer)
{
	if (m_setType == eUT_ActionButton)
	{
		SetAsset(pPlayer);
		UpdateActionButton();
	}
	else if (m_setType == eUT_MenuButton)
	{
		SetAsset(pPlayer);
		UpdateMenuButton();
	}

	UpdateVisibility();
}



void CControllerButtons::Close()
{
	ClearAsset();
}



void CControllerButtons::OnControlSchemeChanged( const EControlScheme curControlScheme )
{
	if (m_pObject == NULL)
		return;

	if (m_setType == eUT_ActionButton)
	{
		UpdateActionButton();
	}
	else if (m_setType == eUT_MenuButton)
	{
		UpdateMenuButton();
	}

	UpdateVisibility();
}



void CControllerButtons::SetAsset(IHUDAsset* pAsset, const char* path)
{
	if(!pAsset)
		return;

	SetAsset(pAsset->GetFlashPlayer(), path);
}



void CControllerButtons::SetAsset(IFlashPlayer* pPlayer, const char* path)
{
	if(!pPlayer)
		return;

#if IS_HUD_DEV
	pPlayer->SetVariable("_root.debug", true);
#endif

	m_assetRootPath = path;

	SetAsset(pPlayer);
}



void CControllerButtons::SetAsset(IFlashPlayer* pPlayer)
{
	SAFE_RELEASE(m_pObject);

	pPlayer->Advance(0.0f);

	CryFixedStringT<128> iconpath;
	iconpath.Format("%s.Icons", m_assetRootPath.c_str());
	pPlayer->GetVariable(iconpath.c_str(), m_pObject);

	if (!m_pObject)
		return;

	SFlashDisplayInfo iconDisplayInfo;
	m_pObject->GetDisplayInfo(iconDisplayInfo);
	m_bVisible = iconDisplayInfo.GetVisible();
}



void CControllerButtons::ClearAsset()
{
	SAFE_RELEASE(m_pObject);
	SAFE_RELEASE(m_pHoldProgress);
	m_lastHoldFrame = -1;
	m_bVisible = false;
}


void CControllerButtons::SetVisible(bool visible)
{
	if (m_bVisible == visible)
		return;

	m_bVisible = visible;

	if (m_pObject)
	{
		m_pObject->SetVisible(visible);
	}
}


void CControllerButtons::SetActionButton(const char* actionName, const char* actionMapName)
{
	if (m_pObject == NULL)
		return;

	// Remember state
	m_setType = eUT_ActionButton;
	m_actionName = actionName;
	m_actionMapName = actionMapName;

	UpdateActionButton();
}



void CControllerButtons::SetMenuButton(const char* actionName)
{
	if(!actionName || !actionName[0])
		return;

	// Remember state
	m_setType = eUT_MenuButton;
	m_actionName = actionName;
	m_actionMapName = "";

	UpdateMenuButton();
}

   

void CControllerButtons::UpdateActionButton(const EControlScheme overrideControlScheme/* = eControlScheme_NotSpecified*/)
{
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	if (pFlashFrontEnd == NULL)
		return;

	EControlScheme curControlScheme = (overrideControlScheme!=eControlScheme_NotSpecified) ? overrideControlScheme : pFlashFrontEnd->GetCurControlScheme();
	const SActionInput* pInputData = pFlashFrontEnd->GetInputDataFromAction(m_actionName, m_actionMapName, curControlScheme);
	if (pInputData == NULL)
	{
		CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CControllerButtons::UpdateActionButton: Failed to find input data data for action %s, in actionmap: %s", m_actionName.c_str(), m_actionMapName.c_str());
		return;
	}

	const bool bHasHoldState = (pInputData->activationMode & eAAM_OnHold) != 0;
	SAFE_RELEASE(m_pHoldProgress);
	m_lastHoldFrame = -1;

	const char* inputName = pInputData->input.c_str();

	if (curControlScheme == eControlScheme_Keyboard || curControlScheme == eControlScheme_KeyboardMouse)
	{
		if (0 == strcmp(inputName, "1"))
		{
			SetIcon(eButton_Key_1);
		}
		else if (0 == strcmp(inputName, "2"))
		{
			SetIcon(eButton_Key_2);
		}
		else if (0 == strcmp(inputName, "3"))
		{
			SetIcon(eButton_Key_3);
		}
		else if(0 == strcmp(inputName, "4"))
		{
			SetIcon(eButton_Key_4);
		}
	}
	else if (curControlScheme == eControlScheme_XBoxController || curControlScheme == eControlScheme_PS3Controller)
	{
		bool confirmBackSwap = false;
		if (gEnv->pInput && gEnv->pInput->GetPlatformFlags() & eIPF_SwapFrontEndForwardAndBack)
		{
			if ( (strcmp(m_actionName, "menu_confirm") == 0) ||
					 (strcmp(m_actionName, "menu_apply") == 0) || // Used as confirm in options menus
					 (strcmp(m_actionName, "menu_back") == 0) )
			{
				confirmBackSwap = true;
			}
		}
		SetIcon(CControllerButtons::GetButtonFrame(inputName, confirmBackSwap));
	}
	else
	{
		CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CControllerButtons::UpdateActionButton: Can't handle control scheme");
	}

	if (bHasHoldState)
	{
		m_bHoldTriggered = false;

		IFlashVariableObject *pIcon = NULL;
		if (m_pObject!=NULL && m_pObject->GetMember("Icon", pIcon))
		{
			if (pIcon->GetMember("HoldBar", m_pHoldProgress))
			{
				m_pHoldProgress->GotoAndStop(1); // reset

				UpdateHoldProgress();
			}

			pIcon->Release();
		}
	}
}



/*static*/ EControllerButtonFrame CControllerButtons::GetButtonFrame(const char* inputName, const bool confirmBackSwap)
{
	if ( (confirmBackSwap == false && (0 == strcmp(inputName, "pad_cross") || 0 == strcmp(inputName, "xi_a"))) ||
		(confirmBackSwap == true && (0 == strcmp(inputName, "pad_circle") || 0 == strcmp(inputName, "xi_b"))) )
	{
		return eButton_A_Cross;
	}
	else if ( (confirmBackSwap == false && 0 == strcmp(inputName, "pad_circle") || 0 == strcmp(inputName, "xi_b")) ||
		(confirmBackSwap == true && 0 == strcmp(inputName, "pad_cross") || 0 == strcmp(inputName, "xi_a")) )
	{
		return eButton_B_Circle;
	}
	else if (0 == strcmp(inputName, "pad_square") || 0 == strcmp(inputName, "xi_x"))
	{
		return eButton_X_Square;
	}
	else if (0 == strcmp(inputName, "pad_triangle") || 0 == strcmp(inputName, "xi_y"))
	{
		return eButton_Y_Triangle;
	}
	else if (0 == strcmp(inputName, "pad_r1") || 0 == strcmp(inputName, "xi_shoulderr"))
	{
		return eButton_RShoulder_R1;
	}
	else if (0 == strcmp(inputName, "pad_l1") || 0 == strcmp(inputName, "xi_shoulderl"))
	{
		return eButton_LShoulder_L1;
	}
	else if (0 == strcmp(inputName, "pad_r2") || 0 == strcmp(inputName, "xi_triggerr_btn"))
	{
		return eButton_RTrigger_R2;
	}
	else if (0 == strcmp(inputName, "pad_l2") || 0 == strcmp(inputName, "xi_triggerl_btn"))
	{
		return eButton_LTrigger_L2;
	}
	else if (0 == strcmp(inputName, "pad_r3") || 0 == strcmp(inputName, "xi_thumbr"))
	{
		return eButton_RAnalogBtn_R3;
	}
	else if (0 == strcmp(inputName, "pad_l3") || 0 == strcmp(inputName, "xi_thumbl"))
	{
		return eButton_LAnalogBtn_L3;
	}
	else if (0 == strcmp(inputName, "xi_thumblx") || 0 == strcmp(inputName, "xi_thumbly") || 0 == strcmp(inputName, "pad_sticklx") || 0 == strcmp(inputName, "pad_stickly"))
	{
		return eButton_LAnalog;
	}
	else if (0 == strcmp(inputName, "xi_thumbrx") || 0 == strcmp(inputName, "xi_thumbry") || 0 == strcmp(inputName, "pad_stickrx") || 0 == strcmp(inputName, "pad_stickry"))
	{
		return eButton_RAnalog;
	}
	else if (0 == strcmp(inputName, "pad_up") || 0 == strcmp(inputName, "xi_dpad_up"))
	{
		return eButton_DPad_Up;
	}
	else if (0 == strcmp(inputName, "pad_down") || 0 == strcmp(inputName, "xi_dpad_down"))
	{
		return eButton_DPad_Down;
	}
	else if (0 == strcmp(inputName, "pad_left") || 0 == strcmp(inputName, "xi_dpad_left"))
	{
		return eButton_DPad_Left;
	}
	else if (0 == strcmp(inputName, "pad_right") || 0 == strcmp(inputName, "xi_dpad_right"))
	{
		return eButton_DPad_Right;
	}
	else if (0 == strcmp(inputName, "pad_select") || 0 == strcmp(inputName, "xi_back"))
	{
		return eButton_Back_Select;
	}
	else if (0 == strcmp(inputName, "pad_start") || 0 == strcmp(inputName, "xi_start"))
	{
		return eButton_Start;
	}
	else
	{
		return eButton_A_Cross;
	}
}



void CControllerButtons::UpdateMenuButton()
{
	if (m_pObject == NULL)
		return;

	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	EControlScheme curControlScheme = pFlashFrontEnd->GetCurControlScheme();

	if (m_bClickable && ((curControlScheme == eControlScheme_Keyboard || curControlScheme == eControlScheme_KeyboardMouse)))
	{
		return SetIcon(eButton_Clickable);
	} 
	else
	{
		const bool swapCrossAndCircle = (gEnv->pInput && gEnv->pInput->GetPlatformFlags() & eIPF_SwapFrontEndForwardAndBack);
	
		if ((swapCrossAndCircle==false && 0==strcmp(m_actionName, "confirm")) || (swapCrossAndCircle==true && 0==strcmp(m_actionName, "back")) || (0==strcmp(m_actionName, "a")))
		{
			return SetIcon(eButton_A_Cross);
		}
		else if ((swapCrossAndCircle==false && 0==strcmp(m_actionName, "back")) || (swapCrossAndCircle==true && 0==strcmp(m_actionName, "confirm"))|| (0==strcmp(m_actionName, "b")))
		{
			return SetIcon(eButton_B_Circle);
		}
		else if (0 == strcmp(m_actionName, "x"))
		{
			return SetIcon(eButton_X_Square);
		}
		else if (0 == strcmp(m_actionName, "y"))
		{
			return SetIcon(eButton_Y_Triangle);
		}
		else if (0 == strcmp(m_actionName, "dpad_vertical"))
		{
			return SetIcon(eButton_DPad_Vertical);
		}
		else if (0 == strcmp(m_actionName, "dpad_horizontal"))
		{
			return SetIcon(eButton_DPad_Horizontal);
		}
		else if (0 == strcmp(m_actionName, "dpad_right"))
		{
			return SetIcon(eButton_DPad_Right);
		}
		else if (0 == strcmp(m_actionName, "dpad_left"))
		{
			return SetIcon(eButton_DPad_Left);
		}
		else if (0 == strcmp(m_actionName, "dpad"))
		{
			return SetIcon(eButton_DPad_4Ways);
		}
		else if (0 == strcmp(m_actionName, "tab_forward"))
		{
			return SetIcon(eButton_RShoulder_R1);
		}
		else if (0 == strcmp(m_actionName, "tab_backward"))
		{
			return SetIcon(eButton_LShoulder_L1);
		}
		else if (0 == strcmp(m_actionName, "trigger_right"))
		{
			return SetIcon(eButton_RTrigger_R2);
		}
		else if (0 == strcmp(m_actionName, "trigger_left"))
		{
			return SetIcon(eButton_LTrigger_L2);
		}
		else if (0 == strcmp(m_actionName, "back_btn"))
		{
			return SetIcon(eButton_Back_Select);
		}
		else if (0 == strcmp(m_actionName, "1"))
		{
			return SetIcon(eButton_Key_1);
		}
		else if (0 == strcmp(m_actionName, "2"))
		{
			return SetIcon(eButton_Key_2);
		}
		else if (0 == strcmp(m_actionName, "3"))
		{
			return SetIcon(eButton_Key_3);
		}
		else if (0 == strcmp(m_actionName, "start"))
		{
			return SetIcon(eButton_Start);
		}
		else if (0 == strcmp(m_actionName, "select"))
		{
			return SetIcon(eButton_Back_Select);
		}
		else if (0 == strcmp(m_actionName, "clickable"))
		{
			return SetIcon(eButton_Clickable);
		}
	}
}

void CControllerButtons::SetDisplayButtonHolds(const bool bDisplay)
{
	m_bDisplayButtonHolds = bDisplay;

	if (m_pHoldProgress && !m_bHoldTriggered)
	{
		// Reset the progress - unless it's been triggered which may be mid anim.
		m_pHoldProgress->GotoAndStop(1);
	}

	m_bHoldTriggered = false;
}

void CControllerButtons::HoldTriggered(const bool bSuccessful)
{
	if (m_pHoldProgress && !m_bHoldTriggered)
	{
		if (bSuccessful)
		{
			m_pHoldProgress->GotoAndPlay("hold_done");
		}
	}
	
	m_bHoldTriggered = true;
}

void CControllerButtons::UpdateHoldProgress()
{
	if (!m_pHoldProgress || !m_bDisplayButtonHolds)
		return;

	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	if (pFlashFrontEnd == NULL)
		return;

	if (m_setType == eUT_ActionButton) // Only action buttons supported. Menu buttons aren't
	{
		EControlScheme curControlScheme = pFlashFrontEnd->GetCurControlScheme();
		const SActionInput* pInputData = pFlashFrontEnd->GetInputDataFromAction(m_actionName, m_actionMapName, curControlScheme);
		if (pInputData)
		{
			const bool bCheckHoldState = (!m_bHoldTriggered && (pInputData->activationMode & eAAM_OnHold) != 0);
			if (bCheckHoldState)
			{
				const int frame = int_round(CLAMP(pInputData->fCurrentHoldValue*100.f, 0.f, 100.f)) + 2; // Plus 2 as frames are 2-102 (1 is off)
				if (frame != m_lastHoldFrame)
				{
					m_lastHoldFrame = frame;
					m_pHoldProgress->GotoAndStop(frame);
				}
			}
		}
		else
		{
			CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CControllerButtons::UpdateHoldProgress: Can't find current action to update");
		}
	}
}


void CControllerButtons::UpdateVisibility()
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (!pFlashMenu)
		return;

	// Handle hiding / showing depending on control scheme
	bool bVisible = true;
	switch(pFlashMenu->GetCurControlScheme())
	{
	case eControlScheme_Keyboard:
		{
			if (m_controlFlags & eCF_ControlScheme_Keyboard_Hide)
			{
				bVisible = false;
			}
		}
		break;
	case eControlScheme_KeyboardMouse:
		{
			if (m_controlFlags & eCF_ControlScheme_KeyboardMouse_Hide)
			{
				bVisible = false;
			}
		}
		break;
	case eControlScheme_XBoxController:
		{
			if (m_controlFlags & eCF_ControlScheme_XBoxController_Hide)
			{
				bVisible = false;
			}
		}
		break;
	case eControlScheme_PS3Controller:
		{
			if (m_controlFlags & eCF_ControlScheme_PS3Controller_Hide)
			{
				bVisible = false;
			}
		}
		break;
	}

	SetVisible(bVisible);
}



void CControllerButtons::SetIcon(const EControllerButtonFrame frame)
{
	if (m_pObject == NULL)
		return;

	m_icon = frame;

	m_pObject->GotoAndStop(frame);
}


//////////////////////////////////////////////////////////////////////////
