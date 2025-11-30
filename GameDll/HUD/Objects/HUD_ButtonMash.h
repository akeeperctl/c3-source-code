//////////////////////////////////  CRYTEK  ///////////////////////////////////
//
//  Crytek Engine Source File.
//  Copyright (C), Crytek Studios, 2001.
// -------------------------------------------------------------------------
//  File Name        : HUD_ButtonMash.h
//  Author           : Jan Neugebauer
//  Description      : Shows an action button mash sequence
//
///////////////////////////////////////////////////////////////////////////////

#ifndef __HUDBUTTONMASH_H__
#define __HUDBUTTONMASH_H__

#include "HUD/Objects/HUDObject.h"
#include "HUD/ControllerButtons.h"

//////////////////////////////////////////////////////////////////////////

class CHUD_ButtonMash : public CHUDObject
{
	DECLARE_TYPE(CHUD_ButtonMash, CHUDObject);
	enum EDirtyFlags
	{
		eDF_None					= 0,
		eDF_Start					= BIT(0),
		eDF_BarValue			= BIT(1),
		eDF_ButtonFace		= BIT(2),
		eDF_Stop					= BIT(3),
		eDF_All						= 0xFFFF
	};

public:

	CHUD_ButtonMash();
	virtual ~CHUD_ButtonMash();

	//CHUDObject
	virtual void		Init();
	virtual void		PreDelete();
	virtual void		Update(float frameTime);
	virtual void		Draw();
	virtual void		OnHUDEvent(const SHUDEvent& event);
	//~CHUDObject

private:

	void OnControlSchemeChanged(const EControlScheme controlScheme);

	CControllerButtons m_button;

	CryFixedStringT<32> m_buttonConsole;
	CryFixedStringT<32> m_buttonPC;

	IFlashVariableObject* m_bar;
	IFlashVariableObject* m_barShadow;
	IFlashVariableObject* m_pc;
	IFlashVariableObject* m_console;

	float m_barValue;

	uint8 m_dirty;
	bool m_active;

};


//////////////////////////////////////////////////////////////////////////

#endif //__HUDBUTTONMASH_H__

