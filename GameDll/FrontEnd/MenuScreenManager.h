#ifndef __MENU_SCREEEN_MANAGER__
#define __MENU_SCREEEN_MANAGER__
#pragma once

#include "FrontEnd/MenuData.h"

class CMenuScreenManager
{
public:
	CMenuScreenManager();
	~CMenuScreenManager();

	void GetMenuData(int menu, CMenuData& out);
	void GetInvalidMenuData(CMenuData& out) const { out = m_invalidData; }

	void LoadFrontEndData(bool multiplayer);
	void LoadInGameMenuData(bool multiplayer);

	void UnloadFrontEndData();
	void UnloadIngameData();
	
private:
	void CacheMenuScreens();

	// FrontEnd
	CMenuData m_spMenu;
	CMenuData m_mpMenu;
	CMenuData m_attract;
	CMenuData m_languageSelect;

	CMenuData m_loading; // empty list so incorrect menu isn't loaded

	// Ingame
	CMenuData m_spIngameMenu;
	CMenuData m_simplePause;
	CMenuData m_tutorialMenu;
	CMenuData m_mpIngameMenu;
	CMenuData m_Infiction;
	CMenuData m_showRoom;
	CMenuData m_tutorialbox;
	
	const CMenuData m_invalidData;
};

#endif
