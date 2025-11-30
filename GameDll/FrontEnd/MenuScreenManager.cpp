#include "StdAfx.h"
#include "MenuScreenManager.h"
#include "FrontEnd/FrontEndParser.h"
#include "HUD/HUDCVars.h"
#include "GameCVars.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"

CMenuScreenManager::CMenuScreenManager()
{
	CacheMenuScreens();
}
CMenuScreenManager::~CMenuScreenManager()
{
	m_attract.Clear();
	m_languageSelect.Clear();
	m_spMenu.Clear();
	m_mpMenu.Clear();
	m_spIngameMenu.Clear();
	m_tutorialMenu.Clear();
	m_mpIngameMenu.Clear();
	m_Infiction.Clear();
	m_showRoom.Clear();
	m_tutorialbox.Clear();
	m_simplePause.Clear();
}
//////////////////////////////////////////////////////////////////////////
void CMenuScreenManager::GetMenuData(int menu, CMenuData& out)
{
	FE_LOG("GetMenuData %d", menu);

	switch(menu)
	{
	case CFlashFrontEnd::eFlM_Menu:
		{
			if (g_pGameCVars->g_multiplayerDefault || gEnv->bMultiplayer)
			{
				if (!m_mpMenu.IsDataLoaded())
				{
					//FrontendWarning("Attempting to get menu data which isn't loaded!"); // No longer loaded as part of the level unload, so this is fine.
					FrontEndParser::Read(m_mpMenu, "Libs/UI/config/navigation_multiplayer.xml", FrontEndParser::eFST_FrontEnd);
				}

				out = m_mpMenu;
			}
			else
			{
				if (!m_spMenu.IsDataLoaded())
				{
					FrontendWarning("Attempting to get menu data which isn't loaded!");
					FrontEndParser::Read(m_spMenu, "Libs/UI/config/navigation_singleplayer.xml", FrontEndParser::eFST_FrontEnd);
				}

				out = m_spMenu;
			}
		}
	break;
	case CFlashFrontEnd::eFlM_IngameMenu:
		{
			out = m_spIngameMenu;
			if (g_pGameCVars->g_multiplayerDefault || gEnv->bMultiplayer)
			{
				out = m_mpIngameMenu;
			}
			else
			{
				const char* levelName = g_pGame->GetFlashFrontEnd()->GetLevelName();
				if(levelName!=NULL && stricmp("Tutorial", levelName)==0)
				{
					out = m_tutorialMenu;
				}
			}
		}
	break;
	case CFlashFrontEnd::eFlM_WeaponCustomization:
	case CFlashFrontEnd::eFlM_SuitCustomization:
			out = m_Infiction;
	break;
	case CFlashFrontEnd::eFlM_LanguageSelection:
		out = m_languageSelect;
	break;
	case CFlashFrontEnd::eFlM_AttractMode:
		out = m_attract;
	break;
	case CFlashFrontEnd::eFlM_LoadingScreen:
		out = m_loading;
		break;
	case CFlashFrontEnd::eFlM_Showroom:
		out = m_showRoom;
	break;
	case CFlashFrontEnd::eFlM_TutorialBox:
		out = m_tutorialbox;
	break;
	case CFlashFrontEnd::eFlM_Scoreboard:
		out = m_mpIngameMenu;
		break;
	case CFlashFrontEnd::eFlM_SimplePause:
		out = m_simplePause;
		break;
	default:
		assert(false && "invalid or unknown front end menu");
	}
}
//////////////////////////////////////////////////////////////////////////
void CMenuScreenManager::CacheMenuScreens()
{
	FE_LOG("CacheMenuScreens");

	FrontEndParser::Read(m_attract, "Libs/UI/config/attractmode.xml", FrontEndParser::eFST_Other);
	FrontEndParser::Read(m_languageSelect, "Libs/UI/config/language_select.xml", FrontEndParser::eFST_Other);
}
//////////////////////////////////////////////////////////////////////////
void CMenuScreenManager::LoadFrontEndData(bool multiplayer)
{
	FE_LOG("Load FrontEnd Data (%s)", multiplayer?"multiplayer":"singleplayer");

	if (multiplayer)
	{
		m_spMenu.Clear();
		if (!m_mpMenu.IsDataLoaded())
		{
			FrontEndParser::Read(m_mpMenu, "Libs/UI/config/navigation_multiplayer.xml", FrontEndParser::eFST_FrontEnd);
		}
		else
		{
			FrontendWarning("Trying to load frontend data that's already loaded!");
		}
	}
	else	// singleplayer
	{
		m_mpMenu.Clear();
		if (!m_spMenu.IsDataLoaded())
		{
			FrontEndParser::Read(m_spMenu, "Libs/UI/config/navigation_singleplayer.xml", FrontEndParser::eFST_FrontEnd);
		}
		else
		{
			FrontendWarning("Trying to load frontend data that's already loaded!");
		}
	}
}

void CMenuScreenManager::UnloadFrontEndData()
{
	FE_LOG("Unload FrontEnd Data");

	m_spMenu.Clear();
	m_mpMenu.Clear();
}

void CMenuScreenManager::LoadInGameMenuData(bool multiplayer)
{
	FE_LOG("Load Ingame Data (%s)", multiplayer?"multiplayer":"singleplayer");

	FrontEndParser::Read(m_showRoom, "Libs/UI/config/navigation_showroom.xml", FrontEndParser::eFST_Ingame);
	FrontEndParser::Read(m_Infiction, "Libs/UI/config/navigation_infiction.xml", FrontEndParser::eFST_Ingame);
	if (multiplayer)
	{
		FrontEndParser::Read(m_mpIngameMenu, "Libs/UI/config/navigation_multiplayer_ingame.xml", FrontEndParser::eFST_Ingame);
	}
	else
	{
		FrontEndParser::Read(m_spIngameMenu, "Libs/UI/config/navigation_singleplayer_ingame.xml", FrontEndParser::eFST_Ingame);
		FrontEndParser::Read(m_tutorialbox, "Libs/UI/config/navigation_tutorialbox.xml", FrontEndParser::eFST_Ingame);
		FrontEndParser::Read(m_tutorialMenu, "Libs/UI/config/navigation_tutorial_ingame.xml", FrontEndParser::eFST_Ingame);
		FrontEndParser::Read(m_simplePause, "Libs/UI/config/navigation_simplepause.xml", FrontEndParser::eFST_Ingame);
	}
}

void CMenuScreenManager::UnloadIngameData()
{
	FE_LOG("Unload Ingame Data");

	// Singleplayer
	m_showRoom.Clear();
	m_Infiction.Clear();
	m_spIngameMenu.Clear();
	m_tutorialMenu.Clear();
	m_tutorialbox.Clear();
	m_simplePause.Clear();

	// Multiplayer
	m_mpIngameMenu.Clear();
}