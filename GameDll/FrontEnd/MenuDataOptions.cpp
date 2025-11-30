#include "StdAfx.h"

#include "MenuDataOptions.h"
#include "IFlashPlayer.h"
#include "IItemSystem.h"
#include "ProfileOptions.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"

//////////////////////////////////////////////////////////////////////////

CMenuPlayerControlsScreen::CMenuPlayerControlsScreen()
{
}

CMenuPlayerControlsScreen::~CMenuPlayerControlsScreen()
{
}

void CMenuPlayerControlsScreen::Announce(IFlashPlayer* pPlayer)
{
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	CRY_ASSERT(pFlashFrontEnd);

	pPlayer->SetVariable("stickLayoutName", SFlashVarValue(g_pGame->GetControllerLayout(eControllerLayout_Stick)));
	pPlayer->SetVariable("buttonLayoutName", SFlashVarValue(g_pGame->GetControllerLayout(eControllerLayout_Button)));

	CMenuScreen::Announce(pPlayer);
	pPlayer->Advance(0.0f);
	pPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("ButtonInit"));
}

//////////////////////////////////////////////////////////////////////////

CMenuVehicleControlsScreen::CMenuVehicleControlsScreen()
{
}

CMenuVehicleControlsScreen::~CMenuVehicleControlsScreen()
{
}

void CMenuVehicleControlsScreen::Announce(IFlashPlayer* pPlayer)
{
	CMenuScreen::Announce(pPlayer);
	pPlayer->Advance(0.0f);
	pPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("ButtonInit"));
	pPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("setLayout"), SFlashVarValue(g_pGame->GetControllerLayout(eControllerLayout_Stick)));
}

//////////////////////////////////////////////////////////////////////////

void CMenuOptionsScreen::Initialize(const XmlNodeRef paramNode)
{
	CMenuScreen::Initialize(paramNode);

	if(!paramNode)
		return;

	// PC header will be options but consoles should say settings
#if defined(PS3)
	m_title = "@menu_header_settings";
#elif defined(XENON)
	m_title = "@menu_header_settings";
#endif
}

//////////////////////////////////////////////////////////////////////////

void CMenuOptionsController::Initialize(const XmlNodeRef paramNode)
{
	CMenuApplyScreen::Initialize(paramNode);

	if(!paramNode)
		return;

	// PC header will be Gamepad options (menu_header_gamepadoptions) but consoles should say Controller options
#if defined(PS3)
	m_title = "@menu_header_controlleroptions";
#elif defined(XENON)
	m_title = "@menu_header_controlleroptions";
#endif
}

//////////////////////////////////////////////////////////////////////////

void CMenuInitialGammaScreen::ConfirmSettings()
{
	CProfileOptions* pProfileOptions = g_pGame->GetProfileOptions();
	CRY_ASSERT(pProfileOptions != NULL);
	if (pProfileOptions)
	{
		if (pProfileOptions->HasPendingOptionValues())
		{
			pProfileOptions->FlushPendingOptionValues();
		}
	}

	// Force save, on xbox, (Even if user doesnt select a non default brightness value, when user goes back right away to the Press Start to Begin
	// profile is cleared and GammaSettingsViewed attribute is lost
	IPlayerProfileManager* const pProfileManager = g_pGame->GetIGameFramework()->GetIPlayerProfileManager();
	if (pProfileManager)
	{
		IPlayerProfileManager::EProfileOperationResult result;
		pProfileManager->SaveProfile(pProfileManager->GetCurrentUser(), result, ePR_All);
	}

#if defined(XENON) || defined(PS3)
	if (!CMenuInitialOverscanBordersScreen::IsAlreadyShown())
	{
		CMenuInitialOverscanBordersScreen::ShowInitialOverscanBordersScreen(m_gotoAfterConfirmScreen.c_str());
	}
	else
#endif
	{
		TFlashFrontEndPtr pFlashFrontEnd = g_pGame->GetFlashFrontEnd();
		CRY_ASSERT(pFlashFrontEnd!=0);
		pFlashFrontEnd->Execute(CFlashFrontEnd::eFECMD_goto, m_gotoAfterConfirmScreen.c_str());
	}
}

/*static*/ void CMenuInitialGammaScreen::ShowInitialGammaScreen(const char* szNextScreen)
{
	TFlashFrontEndPtr pFlashFrontEnd = g_pGame->GetFlashFrontEnd();
	CRY_ASSERT(pFlashFrontEnd!=0);

	CMenuScreen* pScreen = pFlashFrontEnd->GetScreen("initialgamma");
	CRY_ASSERT(pScreen != NULL);
	if (pScreen)
	{
		CMenuInitialGammaScreen* pInitialGammaScreen = static_cast<CMenuInitialGammaScreen*>(pScreen);
		CRY_ASSERT(pInitialGammaScreen != NULL);
		pInitialGammaScreen->SetGotoAfterConfirmScreen(szNextScreen);
		pFlashFrontEnd->Execute(CFlashFrontEnd::eFECMD_goto, "initialgamma");
	}
	else
	{
#if defined(XENON) || defined(PS3)
		if (!CMenuInitialOverscanBordersScreen::IsAlreadyShown())
		{
			CMenuInitialOverscanBordersScreen::ShowInitialOverscanBordersScreen(szNextScreen);
		}
		else
#endif
		{
			pFlashFrontEnd->Execute(CFlashFrontEnd::eFECMD_goto, szNextScreen);
		}
	}
}

//////////////////////////////////////////////////////////////////////////

void CMenuInitialOverscanBordersScreen::ConfirmSettings()
{
	CProfileOptions* pProfileOptions = g_pGame->GetProfileOptions();
	CRY_ASSERT(pProfileOptions != NULL);
	if (pProfileOptions)
	{
		if (pProfileOptions->HasPendingOptionValues())
		{
			pProfileOptions->FlushPendingOptionValues();
		}
	}

	// Force save, on xbox, (Even if user doesn't select a non default overscan value, when user goes back right away to the Press Start to Begin
	// profile is cleared and OverscanBordersSettingsViewed attribute is lost
	IPlayerProfileManager* const pProfileManager = g_pGame->GetIGameFramework()->GetIPlayerProfileManager();
	if (pProfileManager)
	{
		IPlayerProfileManager::EProfileOperationResult result;
		pProfileManager->SaveProfile(pProfileManager->GetCurrentUser(), result, ePR_All);
	}

	TFlashFrontEndPtr pFlashFrontEnd = g_pGame->GetFlashFrontEnd();
	CRY_ASSERT(pFlashFrontEnd!=0);
	pFlashFrontEnd->Execute(CFlashFrontEnd::eFECMD_goto, m_gotoAfterConfirmScreen);
}

/*static*/ void CMenuInitialOverscanBordersScreen::ShowInitialOverscanBordersScreen(const char* pNextScreen)
{
	TFlashFrontEndPtr pFlashFrontEnd = g_pGame->GetFlashFrontEnd();
	CRY_ASSERT(pFlashFrontEnd!=0);

	CMenuScreen* pScreen = pFlashFrontEnd->GetScreen("overscanBorders_initial");
	if (pScreen)
	{
		CMenuInitialOverscanBordersScreen* pInitialOverscanBordersScreen = static_cast<CMenuInitialOverscanBordersScreen*>(pScreen);
		CRY_ASSERT(pInitialOverscanBordersScreen != NULL);
		pInitialOverscanBordersScreen->SetGotoAfterConfirmScreen(pNextScreen);
		pFlashFrontEnd->Execute(CFlashFrontEnd::eFECMD_goto, "overscanBorders_initial");
	}
	else
	{
		GameWarning("CMenuInitialOverscanBordersScreen::ShowInitialOverscanBordersScreen: Failed to find InitialOverscanBordersScreen");
		pFlashFrontEnd->Execute(CFlashFrontEnd::eFECMD_goto, pNextScreen);
	}
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


CMenuOverscanBordersSizer::CMenuOverscanBordersSizer()
{
	m_min = m_max = m_step = 0.f;
	m_pSubScreen = NULL;
}


CMenuOverscanBordersSizer::~CMenuOverscanBordersSizer()
{
	FE_FLASHOBJ_SAFERELEASE(m_pSubScreen);
}


void CMenuOverscanBordersSizer::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		paramNode->getAttr("min", m_min);
		paramNode->getAttr("max", m_max);
		paramNode->getAttr("step", m_step);
	}
}


void CMenuOverscanBordersSizer::Announce(IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		pPlayer->Advance(0.f);

		FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, m_pSubScreen);

		//CryLog("CMenuOverscanBordersSizer::Announce() m_min=%f, m_max=%f, m_step=%f", m_min, m_max, m_step);
		m_pSubScreen->SetMember("m_min", m_min);
		m_pSubScreen->SetMember("m_max", m_max);
		m_pSubScreen->SetMember("m_step", m_step);
		
		CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions();
		const float overscanBorderX = pProfileOptions->GetOptionValueAsFloat("OverscanBorderX");
		const float overscanBorderY = pProfileOptions->GetOptionValueAsFloat("OverscanBorderY");

		//CryLog("CMenuOverscanBordersSizer::Announce() overscanBorderX=%f, overscanBorderY=%f", overscanBorderX, overscanBorderY);
		m_pSubScreen->SetMember("m_overscanBorderX", overscanBorderX);
		m_pSubScreen->SetMember("m_overscanBorderY", overscanBorderY);

		const float invPixelAR = 1.f / (float)gEnv->pRenderer->GetPixelAspectRatio();
		const float renderWidth = (float)gEnv->pRenderer->GetWidth();
		const float renderHeight = (float)gEnv->pRenderer->GetHeight();
		const float assetWidth = (float)pPlayer->GetWidth();
		const float assetHeight = (float)pPlayer->GetHeight();

		CryLog("CMenuOverscanBordersSizer::Announce() aspectRatio=%f; invAspectRatio=%f; renderWidth=%f; renderHeight=%f; flashPlayer width=%f; height=%f", 
			gEnv->pRenderer->GetPixelAspectRatio(), invPixelAR, renderWidth, renderHeight, assetWidth, assetHeight);

		float adjustScaleX = 1.f;
		float adjustScaleY = 1.f;

		if( (renderWidth * __fres(renderHeight)) > MIN_ASPECT_RATIO)
		{
			// asset height fills render height
			float flashSpaceToScreenSpaceScale = renderHeight / assetHeight;
			float assetWidthInScreenSpace = assetWidth * flashSpaceToScreenSpaceScale;
			adjustScaleX = (renderWidth*invPixelAR) / assetWidthInScreenSpace; 
		}
		else
		{
			// asset width fills render width
			float flashSpaceToScreenSpaceScale = (renderWidth*invPixelAR) / assetWidth;
			float assetHeightInScreenSpace = assetHeight * flashSpaceToScreenSpaceScale;
			adjustScaleY = renderHeight / assetHeightInScreenSpace; 
		}

		m_pSubScreen->SetMember("m_adjustScaleX", adjustScaleX);
		m_pSubScreen->SetMember("m_adjustScaleY", adjustScaleY);

		CryLog("CMenuOverscanBordersSizer::Announce() adjustScaleX=%f; adjustScaleY=%f", adjustScaleX, adjustScaleY);

		m_pSubScreen->Invoke0("updateOverscanSizer");
	}
}

void CMenuOverscanBordersSizer::Close()
{
	m_pSubScreen->Invoke0("removeOverscanSizer");

	FE_FLASHOBJ_SAFERELEASE(m_pSubScreen);
}

//////////////////////////////////////////////////////////////////////////
