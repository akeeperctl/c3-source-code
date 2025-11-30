#ifndef __FRONTENDINPUT_H__
#define __FRONTENDINPUT_H__

#include "GameMechanismManager/GameMechanismBase.h"

#include <IFlashPlayer.h>

//////////////////////////////////////////////////////////////////////////


class CFrontEndInput
{
public:

	CFrontEndInput();
	virtual ~CFrontEndInput();

	void Input(IFlashPlayer* pPlayer, const SInputEvent &rInputEvent);

private:

	SFlashKeyEvent MapToFlashKeyEvent(const SInputEvent &inputEvent);
	bool IsForbiddenCharacter(const EKeyId id);

};


class CFrontEndControllerMouseInput : public CGameMechanismBase
{
public:
	CFrontEndControllerMouseInput();
	virtual ~CFrontEndControllerMouseInput();

	bool IsActive() const;
	void Activate(int startX, int startY, int width, int height);
	void Deactivate();

	void Update(float dt);

	void Input(const SInputEvent &rInputEvent);

	void SetRealMouse(bool enable);

	void SendMouseEvent(SFlashCursorEvent::ECursorState state);
protected:
	int m_mouseX, m_mouseY;
	int m_startX, m_startY;
	int m_width, m_height;

	bool m_realMouseActive;
	bool m_active;
};

//////////////////////////////////////////////////////////////////////////

#endif //__FRONTENDINPUT_H__
