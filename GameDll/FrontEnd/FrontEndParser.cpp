#include "StdAfx.h"

#include "FrontEndParser.h"
#include "IItemSystem.h"
#include "GameCVars.h"
#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"

#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/MenuData.h"
#include "FrontEnd/MenuDataCollectables.h"
#include "FrontEnd/MenuDataProfile.h"
#include "FrontEnd/MenuDataKeyBind.h"
#include "FrontEnd/MenuDataModScreen.h"
#include "FrontEnd/MenuDataOptions.h"
#include "DLCManager.h"

#include <GameXmlParamReader.h>

//////////////////////////////////////////////////////////////////////////
namespace
{
	CMenuScreen* ReadScreen(const XmlNodeRef child)
	{
		if(!child)
			return NULL;

		if (CMenuScreen::ShouldInitialize(child) == false)
			return NULL;

		CMenuScreen* pScreen = NULL;
		const char* szName = child->getTag();
		if(!stricmp(szName, "Screen"))
		{
			pScreen = new CMenuScreen();
		}
		else if (!stricmp(szName, "AssetScreen"))
		{
			pScreen = new CMenuAssetScreen();
		}
		else if (!stricmp(szName, "AssetUnlockScreen"))
		{
			pScreen = new CMenuAssetUnlockScreen();
		}
		else if (!stricmp(szName, "MainScreen"))
		{
			pScreen = new CMenuMainScreen();
		}
		else if (!stricmp(szName, "ExtrasScreen"))
		{
			pScreen = new CMenuExtrasScreen();
		}
		else if (!stricmp(szName, "ModScreen"))
		{
			pScreen = new CMenuModScreen();
		}
		else if (!stricmp(szName, "ModCampaignScreen"))
		{
			pScreen = new CMenuModCampaignScreen();
		}
		else if (!stricmp(szName, "CollectablesScreen"))
		{
			pScreen = new CMenuCollectablesScreen();
		}
		else if (!stricmp(szName, "OperativeStats"))
		{
			pScreen = new CMenuOperativeStats();
		}
		else if (!stricmp(szName, "StoryStats"))
		{
			pScreen = new CMenuStoryStats();
		}
		else if (!stricmp(szName, "ApplyScreen"))
		{
			pScreen = new CMenuApplyScreen();
		}
		else if (!stricmp(szName, "ImageGalleryScreen"))
		{
			pScreen = new CMenuImageGalleryScreen();
		}
		else if (!stricmp(szName, "PlayerControlsScreen"))
		{
			pScreen = new CMenuPlayerControlsScreen();
		}
		else if (!stricmp(szName, "VehicleControlsScreen"))
		{
			pScreen = new CMenuVehicleControlsScreen();
		}
		else if (!stricmp(szName, "ChangeDifficultyScreen"))
		{
			pScreen = new CMenuChangeDifficultyScreen();
		}
		else if (!stricmp(szName, "SimplePauseScreen"))
		{
			pScreen = new CMenuSimplePauseScreen();
		}
		else if (!stricmp(szName, "OptionsScreen"))
		{
			pScreen = new CMenuOptionsScreen();
		}
		else if (!stricmp(szName, "OptionsController"))
		{
			pScreen = new CMenuOptionsController();
		}
		else if (!stricmp(szName, "OptionsKeybindingsScreen"))
		{
			pScreen = new CMenuOptionsKeybindings();
		}
		else if (!stricmp(szName, "InitialGammaScreen"))
		{
			pScreen = new CMenuInitialGammaScreen();
		}
		else if (!stricmp(szName, "InitialOverscanBordersScreen"))
		{
			pScreen = new CMenuInitialOverscanBordersScreen();
		}
		else if(!stricmp(szName, "ProfileSelectionScreen"))
		{
			pScreen = new CMenuProfileSelection();
		}
		else
		{
			return NULL;
		}

		CRY_ASSERT(pScreen != NULL);

		pScreen->Initialize(child);

		return pScreen;
	}
	//////////////////////////////////////////////////////////////////////////
	void ReadFromFile(CMenuData& outData, const char* path)
	{
		XmlNodeRef xml = GetISystem()->LoadXmlFromFile(path);
		if(!xml)
		{
			CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "FrontEnd: Failed to load front end setup xml file '%s'", path);
			return;
		}

		CGameXmlParamReader xmlReader(xml);

		const int childXmlNodeCount = xmlReader.GetUnfilteredChildCount();
		outData.ReserveScreens( xmlReader.GetFilteredChildCount() );
		for(int i = 0; i < childXmlNodeCount; ++i)
		{
			const XmlNodeRef chidXml = xmlReader.GetFilteredChildAt(i);
			if (chidXml)
			{
				CMenuScreen* pScreen = ReadScreen(chidXml);
				if(pScreen)
				{
					outData.AddScreen(pScreen);
				}
			}
		}
	}
}
//////////////////////////////////////////////////////////////////////////
void FrontEndParser::Read(CMenuData& outData, const char* filePath, EFlashScreenType screenType)
{
	outData.SetPath(filePath);
	outData.SetScreenType(screenType);
	ReadFromFile(outData, filePath);
	CDLCManager* pDLCManager = g_pGame->GetDLCManager();
	if (pDLCManager)
	{
		pDLCManager->PatchMenu(outData);
	}
}
//////////////////////////////////////////////////////////////////////////
void FrontEndParser::Read(CMenuData& outData, const int menu, const bool gameRunning, EFlashScreenType screenType)
{
	const char* path = AssembleCurrentPath(menu, gameRunning);
	outData.SetPath(path);
	outData.SetScreenType(screenType);
	ReadFromFile(outData, path);
	CDLCManager* pDLCManager = g_pGame->GetDLCManager();
	if (pDLCManager)
	{
		pDLCManager->PatchMenu(outData);
	}
}
//////////////////////////////////////////////////////////////////////////
const char* FrontEndParser::AssembleCurrentPath(const int menu, const bool gameRunning)
{
	const char* mode = "singleplayer";
	if(g_pGameCVars->g_multiplayerDefault || gEnv->bMultiplayer)
	{
		mode = "multiplayer";
	}
	else
	{
		const char* levelName = g_pGame->GetFlashFrontEnd()->GetLevelName();
		if(levelName!=NULL && stricmp("Tutorial", levelName)==0)
		{
			mode = "tutorial";
		}
	}

	static CryFixedStringT<64> path;

	if (menu == CFlashFrontEnd::eFlM_WeaponCustomization || menu == CFlashFrontEnd::eFlM_SuitCustomization)
	{
		path = "Libs/UI/config/navigation_infiction.xml";
	}
	else if(menu == CFlashFrontEnd::eFlM_AttractMode)
	{
		path = "Libs/UI/config/attractmode.xml";
	}
	else if(menu == CFlashFrontEnd::eFlM_LanguageSelection)
	{
		path = "Libs/UI/config/language_select.xml";
	}
	else if(gameRunning || (menu == CFlashFrontEnd::eFlM_Scoreboard))
	{
		path.Format("Libs/UI/config/navigation_%s_ingame.xml", mode);
	}
	else
	{
		path.Format("Libs/UI/config/navigation_%s.xml", mode);
	}
	
	return path.c_str();
}
