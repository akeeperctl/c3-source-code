#include "StdAfx.h"

#include "FrontEnd/MenuDataModScreen.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "GameActions.h"

//////////////////////////////////////////////////////////////////////////

#define MOD_GROUPNAME_ALL "@mod_all"
#define MOD_GROUPNAME_SPMOD "@mod_spmod"
#define MOD_GROUPNAME_MPMOD "@mod_mpmod"
#define MOD_GROUPNAME_SPANDMPMOD "@mod_spandmpmod"
#define MOD_GROUPNAME_SPLVL "@mod_splvl"

#define MOD_GROUPNAME_SHORT_SPMOD "@mod_sh_spmod"
#define MOD_GROUPNAME_SHORT_MPMOD "@mod_sh_mpmod"
#define MOD_GROUPNAME_SHORT_SPANDMPMOD "@mod_sh_spandmpmod"
#define MOD_GROUPNAME_SHORT_SPLVL "@mod_sh_splvl"

//////////////////////////////////////////////////////////////////////////

void CMenuModCampaignButton::Initialize(const XmlNodeRef paramNode)
{
	CMenuAssetButton::Initialize(paramNode);
	SetNewUnlocked(true);
}

void CMenuModCampaignButton::Announce(IFlashPlayer* pPlayer)
{
	CModInfoManager* pModManager = g_pGame->GetModInfoManager();
	CRY_ASSERT(pModManager != NULL);

	if (pModManager)
	{
		pModManager->Refresh();

		// If have an active mod, then want to show the mod campaign button
		if(pModManager->GetActiveMod() != NULL)
		{
			CMenuAssetButton::Announce(pPlayer);
		}
	}
}

//////////////////////////////////////////////////////////////////////////

void CMenuModsScreenButton::OnCommand(const char* command, const char* param)
{
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	if (pFlashFrontEnd)
	{
		IFlashPlayer* pFlashPlayer = pFlashFrontEnd->GetFlash();
		if (pFlashPlayer)
		{
			if (stricmp(command, "gotomods")==0)
			{
				CModInfoManager* pModManager = g_pGame->GetModInfoManager();
				CRY_ASSERT(pModManager != NULL);

				if (pModManager)
				{
					// If have an active mod, then want to show the mod campaign button
					if(pModManager->GetModCount() > 0)
					{
						pFlashFrontEnd->Execute(CFlashFrontEnd::eFECMD_goto, "mods");
					}
					else
					{
						CWarningsManager* pWarningsManager = g_pGame->GetWarnings();
						CRY_ASSERT(pWarningsManager != NULL);

						pWarningsManager->AddWarning(pWarningsManager->GetWarningId("NoMods"), NULL);
					}
				}
			}
		}
	}
}

CMenuObject* CMenuModCampaignScreen::InitializeChild(const XmlNodeRef paramNode)
{
	CRY_ASSERT(paramNode != NULL);
	if (paramNode == NULL)
		return NULL;

	CMenuObject* pCreatedObject = NULL;
	const char* childName = paramNode->getTag();

	if (!stricmp(childName, "ModLevelButton"))
	{
		CMenuAssetButton* pModLevelButton = new CMenuAssetButton();
		pCreatedObject = pModLevelButton;
		CRY_ASSERT(pCreatedObject != NULL);
		CRY_ASSERT(m_pModLevelButtonTemplate == NULL);
		m_pModLevelButtonTemplate = pModLevelButton;
	}

	if (pCreatedObject)
	{
		pCreatedObject->Initialize(paramNode);
		return pCreatedObject;
	}

	return CMenuAssetScreen::InitializeChild(paramNode);
}

void CMenuModCampaignScreen::Announce(IFlashPlayer* pPlayer)
{
	CRY_ASSERT(m_pModLevelButtonTemplate != NULL);
	if (m_pModLevelButtonTemplate == NULL)
		return;

	ClearModLevelButtons();

	bool bPopulate = PopulateModLevelButtons();
	if (bPopulate)
	{
		ModLevelButtons::iterator iter = m_modLevelButtons.begin();
		ModLevelButtons::const_iterator iterEnd = m_modLevelButtons.end();
		for (; iter != iterEnd; ++iter)
		{
			CMenuAssetButton* pModLevelButton = *iter;
			CRY_ASSERT(pModLevelButton != NULL);
			pModLevelButton->Announce(pPlayer);
		}
	}
	else
	{
		GameWarning("CMenuModCampaignScreen::Announce: Failed to find at least 1 mod level");
	}

	CMenuAssetScreen::Announce(pPlayer);
}

void CMenuModCampaignScreen::ClearModLevelButtons()
{
	// First clear all level buttons
	ModLevelButtons::iterator iter = m_modLevelButtons.begin();
	ModLevelButtons::const_iterator iterEnd = m_modLevelButtons.end();
	for (; iter != iterEnd; ++iter)
	{
		CMenuAssetButton* pModLevelButton = *iter;
		CRY_ASSERT(pModLevelButton != NULL);
		SAFE_DELETE(pModLevelButton);
	}
	m_modLevelButtons.clear();
}

bool CMenuModCampaignScreen::PopulateModLevelButtons()
{
	CModInfoManager* pModManager = g_pGame->GetModInfoManager();
	CRY_ASSERT(pModManager != NULL);
	bool bPopulatedAtLeastOneModLevel = false;

	const ModInfo* pActiveModInfo = pModManager->GetActiveMod();
	CRY_ASSERT(pActiveModInfo != NULL); // This screen should never have been tried to show if don't have an active mod
	if (pActiveModInfo)
	{
		CMenuButton::SAction action;
		action.m_action = "difficulty_screen";

		const size_t iNumModLevels = pModManager->GetLevelCount();
		for (size_t i = 0; i < iNumModLevels; ++i)
		{
			const ModInfo* pLevelData = pModManager->GetLevelByIndex(i); 
			const char* szLevelName = pLevelData->keyName;
			action.m_param = szLevelName;

			CMenuAssetButton* pModLevelButton = new CMenuAssetButton();
			CMenuButton::TActions& buttonActions = pModLevelButton->GetActions();
			buttonActions.push_back(action); // Selecting action will open difficulty screen for that level
			pModLevelButton->SetCaption(pLevelData->displayName);
			pModLevelButton->SetTooltip(m_pModLevelButtonTemplate->GetTooltip());
			pModLevelButton->SetDisabled(false);

			const char* szMainImage = NULL;
			if (strcmp(pLevelData->mainImage, "") != 0) // Use image from level folder if have one
			{
				szMainImage = pLevelData->mainImage;
			}
			else // Default to mod image
			{
				szMainImage = pActiveModInfo->mainImage;
			}

			pModLevelButton->SetImage(szMainImage); // For now all levels using main image, but later will support per level images
			m_modLevelButtons.push_back(pModLevelButton);
			bPopulatedAtLeastOneModLevel = true;
		}
	}

	return bPopulatedAtLeastOneModLevel;
}

//////////////////////////////////////////////////////////////////////////

bool CMenuModScreen::OnWarningReturn(THUDWarningId id, const char* returnValue)
{
	CWarningsManager* pWarningsManager = g_pGame->GetWarnings();
	CRY_ASSERT(pWarningsManager != NULL);
	CModInfoManager* pModManager = g_pGame->GetModInfoManager();
	CRY_ASSERT(pModManager != NULL);

	if(id == pWarningsManager->GetWarningId("LoadMod"))
	{
		if(returnValue && returnValue[0] && strcmp(returnValue, "ok") == 0)
		{
			const ModInfo* pSelectedModInfo = pModManager->GetModByIndex(m_iSelectedModIndex);
			CRY_ASSERT(pSelectedModInfo != NULL);
			if (pSelectedModInfo)
			{
				bool bResult = pModManager->LoadMod(pSelectedModInfo->keyName);
				if (!bResult)
				{
					GameWarning("CMenuModScreen::OnWarningReturn: Failed to load mod: %s", pSelectedModInfo->keyName.c_str());
				}
			}
		}
	}
	else if(id == pWarningsManager->GetWarningId("UnLoadMod"))
	{
		if(returnValue && returnValue[0] && strcmp(returnValue, "ok") == 0)
		{
			const ModInfo* pSelectedModInfo = pModManager->GetModByIndex(m_iSelectedModIndex);
			CRY_ASSERT(pSelectedModInfo != NULL);
			if (pSelectedModInfo)
			{
				bool bResult = pModManager->UnloadMod();
				if (!bResult)
				{
					GameWarning("CMenuModScreen::ResetToDefault: Failed unloading mod");
				}
			}
		}
	}

	return true;
}

bool CMenuModScreen::OnInputEvent(const SInputEvent &rInputEvent)
{
	if ( (rInputEvent.deviceType == eIDT_Gamepad) && 
			 (rInputEvent.state == eIS_Pressed) && 
		   (rInputEvent.keyId == eKI_XI_X || rInputEvent.keyId == eKI_PS3_Square))
	{
		IFlashPlayer* pPlayer = g_pGame->GetFlashMenu()->GetFlash();
		CRY_ASSERT(pPlayer != NULL);

		pPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("TogglePopUp"));

		UpdatePopupStatus();
	}

	return CMenuScreen::OnInputEvent(rInputEvent);
}

bool CMenuModScreen::OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent)
{
	if (!m_bReadmeModalOpen)
	{
		const CGameActions& actions = g_pGame->Actions();

		if (action == actions.menu_default)
		{
			ResetToDefault();
			return true;
		}
	}

	return CMenuScreen::OnAction(action, activationMode, value, inputEvent);
}

void CMenuModScreen::OnCommand(const char* command, const char* param)
{
	CMenuScreen::OnCommand(command, param);

	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	if (pFlashFrontEnd)
	{
		IFlashPlayer* pFlashPlayer = pFlashFrontEnd->GetFlash();
		if (pFlashPlayer)
		{
			if (stricmp(command, "mod_default")==0)
			{
				ResetToDefault();
			}
			else if (stricmp(command, "mod_confirmaction")==0)
			{
				if (m_iSelectedModIndex != -1)
				{
					if (m_selectedActionType == eMAT_LOADMOD)
					{
						LoadNonLevelMod();
					}
					else if (m_selectedActionType == eMAT_UNLOADMOD)
					{
						ResetToDefault();
					}
					else if (m_selectedActionType == eMAT_PLAYSPLVL)
					{
						PlayLevel();
					}
				}
			}
			else if (stricmp(command, "mod_select")==0)
			{
				m_iSelectedModIndex = atoi(param);
				UpdateButtons();
			}
			else if (stricmp(command, "mod_gotolink")==0)
			{
				IGameFramework *pFramework = g_pGame->GetIGameFramework();
				if(pFramework)
				{
					pFramework->ShowPageInBrowser(param);
				}
			}
			else if ( (stricmp(command, "mod_openreadme")==0) ||
							  (stricmp(command, "mod_closereadme")==0) )
			{
				UpdatePopupStatus();
			}
		}
	}
}

void CMenuModScreen::Announce(IFlashPlayer* pPlayer)
{
	CMenuScreen::Announce(pPlayer);

	m_bReadmeModalOpen = false;
	UpdateData();
	UpdateButtons();
}

void CMenuModScreen::OnControlSchemeChanged( const EControlScheme curControlScheme )
{
	UpdateButtons();

	CMenuScreen::OnControlSchemeChanged(curControlScheme);
}

void CMenuModScreen::UpdateData()
{
	CModInfoManager* pModManager = g_pGame->GetModInfoManager();
	CRY_ASSERT(pModManager != NULL);

	m_iSelectedModIndex = -1;

	IFlashPlayer* pPlayer = g_pGame->GetFlashMenu()->GetFlash();
	CRY_ASSERT(pPlayer != NULL);

	pPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("ClearData"));

	pPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("AddGroup"), SFlashVarValue("@mod_all"));
	pPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("AddGroup"), SFlashVarValue("@mod_spmod"));
	pPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("AddGroup"), SFlashVarValue("@mod_mpmod"));
	pPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("AddGroup"), SFlashVarValue("@mod_spandmpmod"));
	pPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("AddGroup"), SFlashVarValue("@mod_splvl"));

	SFlashVarValue argsAddItem[13] = { "", 0, "", 0, 0, "", "", "", "", "", "", "", false };

	for (size_t i = 0; i < pModManager->GetModCount(); ++i)
	{
		const ModInfo* pMODInfo = pModManager->GetModByIndex(i);
		CRY_ASSERT(pMODInfo != NULL);

		const char* szModGroupName = NULL;
		const char* szModGroupNameShort = NULL;
		if (pMODInfo->modType == eMIT_SPMOD)
		{
			szModGroupName = MOD_GROUPNAME_SPMOD;
			szModGroupNameShort = MOD_GROUPNAME_SHORT_SPMOD;
		}
		else if (pMODInfo->modType == eMIT_MPMOD)
		{
			szModGroupName = MOD_GROUPNAME_MPMOD;
			szModGroupNameShort = MOD_GROUPNAME_SHORT_MPMOD;
		}
		else if (pMODInfo->modType == eMIT_SPANDMPMOD)
		{
			szModGroupName = MOD_GROUPNAME_SPANDMPMOD;
			szModGroupNameShort = MOD_GROUPNAME_SHORT_SPANDMPMOD;
		}
		else
		{
			szModGroupName = MOD_GROUPNAME_SPLVL;
			szModGroupNameShort = MOD_GROUPNAME_SHORT_SPLVL;
		}

		argsAddItem[0] = pMODInfo->keyName.c_str();
		argsAddItem[1] = (int)i;
		argsAddItem[2] = pMODInfo->displayName.c_str();
		argsAddItem[3] = pMODInfo->versionMajor;
		argsAddItem[4] = pMODInfo->versionMinor;
		argsAddItem[5] = szModGroupName;
		argsAddItem[6] = szModGroupNameShort;

		argsAddItem[7] = pMODInfo->description.c_str();
		argsAddItem[8] = pMODInfo->author.c_str();
		argsAddItem[9] = pMODInfo->website.c_str();
		argsAddItem[10] = pMODInfo->logoImage.c_str();
		argsAddItem[11] = pMODInfo->mainImage.c_str();

		const bool bIsActive = pMODInfo == pModManager->GetActiveMod();
		argsAddItem[12] = bIsActive;
		pPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("AddItem"), argsAddItem, 13); // Add to actual group
		argsAddItem[5] = MOD_GROUPNAME_ALL;
		pPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("AddItem"), argsAddItem, 13); // Copy to all group
	}

	pPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("OnFinishedUpdating"));
}

void CMenuModScreen::UpdatePopupStatus()
{
	m_bReadmeModalOpen = !m_bReadmeModalOpen;
	UpdatePadButtonDisplay();
}

void CMenuModScreen::ResetToDefault()
{
	CModInfoManager* pModManager = g_pGame->GetModInfoManager();
	CRY_ASSERT(pModManager != NULL);

	if (pModManager->GetActiveMod() == NULL)
	{
		GameWarning("CMenuModScreen::ResetToDefault: No active mod to unload");
		return;
	}

	CWarningsManager* pWarningsManager = g_pGame->GetWarnings();
	CRY_ASSERT(pWarningsManager != NULL);

	pWarningsManager->AddWarning(pWarningsManager->GetWarningId("UnLoadMod"), this);
}

void CMenuModScreen::PlayLevel()
{
	CModInfoManager* pModManager = g_pGame->GetModInfoManager();
	CRY_ASSERT(pModManager != NULL);

	const ModInfo* pSelectedModInfo = pModManager->GetModByIndex(m_iSelectedModIndex);
	CRY_ASSERT(pSelectedModInfo != NULL);
	if (pSelectedModInfo)
	{
		CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();
		CRY_ASSERT(pFlashFrontEnd != NULL);

		pFlashFrontEnd->Execute(CFlashFrontEnd::eFECMD_difficulty_screen, pSelectedModInfo->keyName);
	}
}

void CMenuModScreen::LoadNonLevelMod()
{
	CWarningsManager* pWarningsManager = g_pGame->GetWarnings();
	CRY_ASSERT(pWarningsManager != NULL);

	pWarningsManager->AddWarning(pWarningsManager->GetWarningId("LoadMod"), this);
}

void CMenuModScreen::UpdateButtons()
{
	CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();
	IFlashPlayer* pPlayer = pFlashFrontEnd ? pFlashFrontEnd->GetFlash() : NULL;

	if (pPlayer)
	{
		CModInfoManager* pModManager = g_pGame->GetModInfoManager();
		CRY_ASSERT(pModManager != NULL);

		IFlashVariableObject* pLoadButton = NULL;
		IFlashVariableObject* pUnLoadButton = NULL;
		IFlashVariableObject* pPlayButton = NULL;
		IFlashVariableObject* pDefaultButton = NULL;
		IFlashVariableObject* pReadmeButton = NULL;
		IFlashVariableObject* pPopupCloseButton = NULL;
		FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("LoadButton"), pLoadButton);
		FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("UnloadButton"), pUnLoadButton);
		FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("PlayButton"), pPlayButton);
		FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("DefaultButton"), pDefaultButton);
		FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("ReadmeButton"), pReadmeButton);
		FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("MODPOPUP.OkButton"), pPopupCloseButton);

		const ModInfo* pActiveModInfo = pModManager->GetActiveMod();
		if (pActiveModInfo != NULL)
		{
			pDefaultButton->Invoke1("disable", false);
		}
		else
		{
			pDefaultButton->Invoke1("disable", true);
		}

		if (m_iSelectedModIndex >= 0)
		{
			const ModInfo* pCurrentSelectedModInfo = pModManager->GetModByIndex(m_iSelectedModIndex);
			CRY_ASSERT(pCurrentSelectedModInfo != NULL);
			if (pCurrentSelectedModInfo)
			{
				IFlashVariableObject* pMainActionButton = NULL;
				if (pCurrentSelectedModInfo->modType == eMIT_SPLEVEL)
				{
					m_selectedActionType = eMAT_PLAYSPLVL;
					pMainActionButton = pPlayButton;

					pLoadButton->SetVisible(false);
					pUnLoadButton->SetVisible(false);
				}
				else
				{
					// If selected is the active, then want to show unload instead of load
					if (pActiveModInfo == pCurrentSelectedModInfo)
					{
						m_selectedActionType = eMAT_UNLOADMOD;
						pMainActionButton = pUnLoadButton;

						pPlayButton->SetVisible(false);
						pLoadButton->SetVisible(false);
					}
					else
					{
						m_selectedActionType = eMAT_LOADMOD;
						pMainActionButton = pLoadButton;

						pPlayButton->SetVisible(false);
						pUnLoadButton->SetVisible(false);
					}
				}

				// Only show pad button display if not using keyboard scheme
				if ( (pFlashFrontEnd->GetCurControlScheme() != eControlScheme_Keyboard) && 
						 (pFlashFrontEnd->GetCurControlScheme() != eControlScheme_KeyboardMouse) )
				{
					pMainActionButton->SetVisible(false);
					pDefaultButton->SetVisible(false);
					pReadmeButton->SetVisible(false);
					pPopupCloseButton->SetVisible(false);
				}
				else
				{
					pMainActionButton->SetVisible(true);
					pDefaultButton->SetVisible(true);
					pReadmeButton->SetVisible(true);
					pPopupCloseButton->SetVisible(true);
				}
			}
		}
		else // No mods in list, hide clickable buttons
		{
			pLoadButton->SetVisible(false);
			pUnLoadButton->SetVisible(false);
			pPlayButton->SetVisible(false);
			pReadmeButton->SetVisible(false);
		}

		FE_FLASHOBJ_SAFERELEASE(pLoadButton);
		FE_FLASHOBJ_SAFERELEASE(pUnLoadButton);
		FE_FLASHOBJ_SAFERELEASE(pPlayButton);
		FE_FLASHOBJ_SAFERELEASE(pDefaultButton);
		FE_FLASHOBJ_SAFERELEASE(pReadmeButton);
		FE_FLASHOBJ_SAFERELEASE(pPopupCloseButton);
	}

	UpdatePadButtonDisplay();
}

void CMenuModScreen::UpdatePadButtonDisplay()
{
	CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();
	CRY_ASSERT(pFlashFrontEnd != NULL);

	IFlashPlayer* pPlayer = pFlashFrontEnd ? pFlashFrontEnd->GetFlash() : NULL;
	if (pPlayer)
	{
		const char* szPadButtonSetName = NULL;

		if (m_bReadmeModalOpen)
		{
			szPadButtonSetName = "mods_readme";
		}
		else
		{
			if (m_selectedActionType == eMAT_LOADMOD)
			{
				szPadButtonSetName = "mods_load";
			}
			else if (m_selectedActionType == eMAT_UNLOADMOD)
			{
				szPadButtonSetName = "mods_unload";
			}
			else
			{
				szPadButtonSetName = "mods_playsplvl";
			}
		}

		// Update pad buttons
		bool bResult = SetPadButtonDisplay(szPadButtonSetName);
		if (!bResult)
		{
			GameWarning("CMenuModScreen::UpdatePadButtonDisplay: Failed to set pad button set: %s", szPadButtonSetName);
			return;
		}
	}
}
