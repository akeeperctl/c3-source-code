#include "StdAfx.h"

#include "FrontEndInput.h"

#include "FrontEnd/FlashFrontEnd.h"
#include "GameCVars.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUD.h"

//////////////////////////////////////////////////////////////////////////


CFrontEndInput::CFrontEndInput()
{
}



CFrontEndInput::~CFrontEndInput()
{
}

extern uint64 g_uFrameNum;

void CFrontEndInput::Input(IFlashPlayer* pPlayer, const SInputEvent &rInputEvent)
{
	if (rInputEvent.state!=eIS_Pressed && rInputEvent.state!=eIS_Released && (rInputEvent.state!=eIS_UI || (g_uFrameNum != 0 && g_uFrameNum == gEnv->pRenderer->GetFrameID(false))))
		return;

	if (rInputEvent.deviceType!=eIDT_Keyboard)
		return;

	if (!pPlayer)
		return;

	if(gEnv->pConsole->GetStatus())
		return;

	if(IsForbiddenCharacter(rInputEvent.keyId))
		return;

	SFlashKeyEvent keyEvent(MapToFlashKeyEvent(rInputEvent));

	if(rInputEvent.state==eIS_UI)
	{
		keyEvent.m_state = SFlashKeyEvent::eKeyDown;
		pPlayer->SendKeyEvent(keyEvent);
		keyEvent.m_state = SFlashKeyEvent::eKeyUp;
		pPlayer->SendKeyEvent(keyEvent);
	}
	else
	{
		pPlayer->SendKeyEvent(keyEvent);
	}
}



SFlashKeyEvent CFrontEndInput::MapToFlashKeyEvent(const SInputEvent &inputEvent)
{
	SFlashKeyEvent::EKeyCode keyCode(SFlashKeyEvent::VoidSymbol);

	if (inputEvent.state != eIS_UI)
	{
		EKeyId keyId(inputEvent.keyId);
		switch (keyId)
		{
		case eKI_Backspace: keyCode = SFlashKeyEvent::Backspace; break;
		case eKI_Tab:				keyCode = SFlashKeyEvent::Tab;			break;
		case eKI_Enter:			keyCode = SFlashKeyEvent::Return;		break;
		case eKI_LShift:
		case eKI_RShift:		keyCode = SFlashKeyEvent::Shift;		break;
		case eKI_LCtrl:
		case eKI_RCtrl:			keyCode = SFlashKeyEvent::Control;	break;
		case eKI_LAlt:
		case eKI_RAlt:			keyCode = SFlashKeyEvent::Alt;			break;
		case eKI_Escape:		keyCode = SFlashKeyEvent::Escape;		break;
		case eKI_PgUp:			keyCode = SFlashKeyEvent::PageUp;		break;
		case eKI_PgDn:			keyCode = SFlashKeyEvent::PageDown; break;
		case eKI_End:				keyCode = SFlashKeyEvent::End;			break;
		case eKI_Home:			keyCode = SFlashKeyEvent::Home;			break;
		case eKI_Left:			keyCode = SFlashKeyEvent::Left;			break;
		case eKI_Up:				keyCode = SFlashKeyEvent::Up;				break;
		case eKI_Right:			keyCode = SFlashKeyEvent::Right;		break;
		case eKI_Down:			keyCode = SFlashKeyEvent::Down;			break;
		case eKI_Insert:		keyCode = SFlashKeyEvent::Insert;		break;
		case eKI_Delete:		keyCode = SFlashKeyEvent::Delete;		break;
		}
	}

	unsigned char specialKeyState(0);
	specialKeyState |= ((inputEvent.modifiers & (eMM_LShift | eMM_RShift)) != 0) ? SFlashKeyEvent::eShiftPressed : 0;
	specialKeyState |= ((inputEvent.modifiers & (eMM_LCtrl | eMM_RCtrl)) != 0) ? SFlashKeyEvent::eCtrlPressed : 0;
	specialKeyState |= ((inputEvent.modifiers & (eMM_LAlt | eMM_RAlt)) != 0) ? SFlashKeyEvent::eAltPressed : 0;
	specialKeyState |= ((inputEvent.modifiers & eMM_CapsLock) != 0) ? SFlashKeyEvent::eCapsToggled : 0;
	specialKeyState |= ((inputEvent.modifiers & eMM_NumLock) != 0) ? SFlashKeyEvent::eNumToggled : 0;
	specialKeyState |= ((inputEvent.modifiers & eMM_ScrollLock) != 0) ? SFlashKeyEvent::eScrollToggled : 0;

	if (inputEvent.state != eIS_UI)
	{
		return SFlashKeyEvent(inputEvent.state == eIS_Pressed ? SFlashKeyEvent::eKeyDown : SFlashKeyEvent::eKeyUp, keyCode, specialKeyState, 0, 0);
	}
	else
	{
		return SFlashKeyEvent(inputEvent.state == eIS_Pressed ? SFlashKeyEvent::eKeyDown : SFlashKeyEvent::eKeyUp, keyCode, specialKeyState, inputEvent.keyName.c_str()[0], inputEvent.inputChar);
	}
}


bool CFrontEndInput::IsForbiddenCharacter(const EKeyId id)
{
	switch (id)
	{
	case eKI_Tab:	//causes the flash internal tabstop highlight to appear
		return true;
	case eKI_Insert:	// causes a bug with maxChars in scaleform textfields, just disable it for now - Benjo.
		return true;
	default:
		return false;
	}

}


//////////////////////////////////////////////////////////////////////////


CFrontEndControllerMouseInput::CFrontEndControllerMouseInput() : REGISTER_GAME_MECHANISM(CFrontEndControllerMouseInput)
{
	m_mouseX = 0;
	m_mouseY = 0;
	m_startX = 0;
	m_startY = 0;
	m_width = 0;
	m_height = 0;
	m_active = false;
	m_realMouseActive = false;
}

CFrontEndControllerMouseInput::~CFrontEndControllerMouseInput()
{

}

bool CFrontEndControllerMouseInput::IsActive() const
{
	return m_active;
}

void CFrontEndControllerMouseInput::Activate(int startX, int startY, int width, int height)
{
	CRY_ASSERT(startX >= 0 && startY >= 0 && width > 0 && height > 0);

	m_active = true;

	m_startX = startX;
	m_startY = startY;

	m_width = width;
	m_height = height;

	//default to center of mouse input area
	m_mouseX = startX + width/2;
	m_mouseY = startY + height/2;

	SendMouseEvent(SFlashCursorEvent::eCursorMoved);
}

void CFrontEndControllerMouseInput::Deactivate()
{
	m_active = false;
}

void CFrontEndControllerMouseInput::Input(const SInputEvent &rInputEvent)
{
	SetRealMouse(false);

	CRY_ASSERT(rInputEvent.deviceType == eIDT_Gamepad);	//only want to use controller inputs to faking a mouse

#if defined(PS3)
	EKeyId clickKey = eKI_PS3_Cross;
#else
	EKeyId clickKey = eKI_XI_A;
#endif
	if(rInputEvent.keyId == clickKey)
	{
		if(rInputEvent.state == eIS_Pressed || rInputEvent.state == eIS_Changed)
		{
			SendMouseEvent(SFlashCursorEvent::eCursorPressed);
		}
	}
}

void CFrontEndControllerMouseInput::Update(float dt)
{
	if(IsActive() && !m_realMouseActive)	//only when the real mouse isn't active (otherwise it's overridden))
	{
#if defined(PS3)
		EKeyId leftThumbX = eKI_PS3_StickLX;
		EKeyId leftThumbY = eKI_PS3_StickLY;
#else
		EKeyId leftThumbX = eKI_XI_ThumbLX;
		EKeyId leftThumbY = eKI_XI_ThumbLY;
#endif

		SInputSymbol* x = gEnv->pInput->LookupSymbol(eIDT_Gamepad, 0, leftThumbX);
		SInputSymbol* y = gEnv->pInput->LookupSymbol(eIDT_Gamepad, 0, leftThumbY);
		if(x != NULL && y != NULL)
		{
			const float speed = g_pGame->GetHUD()->GetCVars()->hud_controllerMouse_speed;
			int mouseX = m_mouseX + (int) (x->value * speed * dt);
			int mouseY = m_mouseY + (int) (y->value * -speed * dt);

			mouseX = CLAMP(mouseX, m_startX, m_startX + m_width);
			mouseY = CLAMP(mouseY, m_startY, m_startY + m_height);

			if(m_mouseX != mouseX || m_mouseY != mouseY)
			{
				m_mouseX = mouseX;
				m_mouseY = mouseY;
				SendMouseEvent(SFlashCursorEvent::eCursorMoved);
			}
		}
	}
}

void CFrontEndControllerMouseInput::SendMouseEvent(SFlashCursorEvent::ECursorState state)
{
	int x(m_mouseX), y(m_mouseY);
	IFlashPlayer* pFlashUI = g_pGame->GetFlashMenu()->GetFlash();
	pFlashUI->ScreenToClient(x,y);
	pFlashUI->SendCursorEvent(SFlashCursorEvent(state,x,y));
}

void CFrontEndControllerMouseInput::SetRealMouse(bool enable)
{
	m_realMouseActive = enable;
}
