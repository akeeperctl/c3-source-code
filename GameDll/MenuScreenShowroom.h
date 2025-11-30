#ifndef __MENU_SCREEN_SHOWROOM__
#define __MENU_SCREEN_SHOWROOM__
#pragma once

#include "FrontEnd/MenuData.h"

struct IFlashVariableObject;

enum EShowroomTriggers
{
	eST_GameModeSP = 0,
	eST_GameModeMP,
	eST_SuitModeVisor,
	eST_SuitModeArmor,
	eST_SuitModeStrength,
	eST_SuitModeStealth,
	eST_SuitModeSpeed,
	eST_SuitModeCore,
};

class CMenuScreenShowroom: public CMenuObject
{

public:

	CMenuScreenShowroom(void);
	virtual ~CMenuScreenShowroom(void);

	virtual void Close();
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Update(float frameTime);
	virtual bool HandleCommand(const char* szCommand, const char* szArgs, void* pUserData);

private:

	IFlashVariableObject* m_object;
};

#endif
