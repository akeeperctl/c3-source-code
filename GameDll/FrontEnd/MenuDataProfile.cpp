#include "StdAfx.h"

#include "FrontEnd/MenuDataProfile.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/FrontEndKeyBindings.h"
#include "IPlayerProfiles.h"
#include "IGameFramework.h"
#include "Utility/StringUtils.h"
#include "HUD/HUDUtils.h"
#include "PersistantStats.h"
#include "GameActions.h"
#include "ProfileOptions.h"


//////////////////////////////////////////////////////////////////////////
#define MAX_PROFILE_NAME_LENGTH 10


CMenuProfileDeleteButton::CMenuProfileDeleteButton()
{
}



CMenuProfileDeleteButton::~CMenuProfileDeleteButton()
{
}



void CMenuProfileDeleteButton::Announce(IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		pPlayer->Invoke0("addDeleteButton");
		CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
		if (pFlashMenu)
		{
			const EControlScheme controlScheme = pFlashMenu->GetCurControlScheme();
			pPlayer->SetVariable("Root.PCButtonContainer.PCDeleteBtn._visible", (controlScheme==eControlScheme_KeyboardMouse || controlScheme==eControlScheme_Keyboard));
		}
	}
}



void CMenuProfileDeleteButton::OnControlSchemeChanged(const EControlScheme controlScheme)
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (!pFlashMenu)
		return;

	IFlashPlayer* pFlashPlayer = pFlashMenu->GetFlash();
	if (!pFlashPlayer)
		return;

	pFlashPlayer->SetVariable("Root.PCButtonContainer.PCDeleteBtn._visible", (controlScheme==eControlScheme_KeyboardMouse || controlScheme==eControlScheme_Keyboard));
}


//////////////////////////////////////////////////////////////////////////


CMenuProfileSelection::CMenuProfileSelection()
: CMenuScreen()
, m_pDeleteProfileButton(NULL)
, m_pBackButton(NULL)
{
}



CMenuProfileSelection::~CMenuProfileSelection()
{
}

CMenuObject* CMenuProfileSelection::InitializeChild(const XmlNodeRef paramNode)
{
	CRY_ASSERT(paramNode != NULL);
	if (paramNode == NULL)
		return NULL;

	CMenuObject* pCreatedObject = NULL;
	const char* childName = paramNode->getTag();

	if (!stricmp(childName, "DeleteProfileButton"))
	{
		CMenuProfileDeleteButton* pDeleteButton = new CMenuProfileDeleteButton();
		m_pDeleteProfileButton = pDeleteButton;
		pCreatedObject = pDeleteButton;
		CRY_ASSERT(pCreatedObject != NULL);
	}
	else if (!stricmp(childName, "BackButton")) // Override back button initialization too
	{
		CBackButton* pBackButton = new CBackButton();
		m_pBackButton = pBackButton;
		pCreatedObject = pBackButton;
		CRY_ASSERT(pCreatedObject != NULL);
	}

	if (pCreatedObject)
	{
		pCreatedObject->Initialize(paramNode);
		m_objects.push_back(pCreatedObject);
		return pCreatedObject;
	}

	return CMenuScreen::InitializeChild(paramNode);
}


void CMenuProfileSelection::Close()
{
}


void CMenuProfileSelection::PushData()
{
	IPlayerProfileManager *pProfileMgr = g_pGame->GetIGameFramework()->GetIPlayerProfileManager();
	if(!pProfileMgr)
		return;

	const char* userName = pProfileMgr->GetCurrentUser();
	if(!userName || !userName[0])
		return;

	CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashMenu();
	CRY_ASSERT(pFrontEnd != NULL);
	if(!pFrontEnd)
		return;

	IFlashPlayer* pFlashPlayer = pFrontEnd->GetFlash();
	if (!pFlashPlayer)
		return;

	IFlashVariableObject* pObject = NULL;
	FE_FLASHVAROBJ_REG(pFlashPlayer, "_root", pObject);

	pObject->Invoke0("clearButtonsWithoutSubScreen");

	SFlashVarValue normButton[7] = {0, 0, 0, 0, 0, 0, 0};
	SFlashVarValue argsButton[8] = {0, 0, 0, 0, 0, 0, 0, 0};
	SFlashVarValue argsData[2] = {0, 0};

	normButton[0] = "@menu_new_profile";
	normButton[1] = "@menu_new_profile_tooltip";
	normButton[2] = "new_profile";
	normButton[3] = "";
	normButton[4] = false;
	normButton[5] = "";
	normButton[6] = "";
	pObject->Invoke("addButton", normButton, 7);


	const int numProfiles = pProfileMgr->GetProfileCount(userName);
	int activeProfile = 0;

	IPlayerProfile* pCurrentProfile = pProfileMgr->GetCurrentProfile(userName);
	if(!pCurrentProfile)
		return;

	string name;
	wstring date;
	CryFixedStringT<8> index;

	CryFixedWStringT<256> data;
	CryFixedWStringT<256> tooltip;

	CryFixedStringT<64> currentActiveProfile = pCurrentProfile->GetName();
	currentActiveProfile.MakeUpper();
	if (stricmp(currentActiveProfile, "DEFAULT"))
	{
		pObject->SetMember("ProfileName", currentActiveProfile.c_str());
	}
	else
	{
		wstring locUserName;
		gEnv->pSystem->GetLocalizationManager()->LocalizeString("@menu_defaultProfileName", locUserName);
		locUserName.MakeUpper();
		pObject->SetMember("ProfileName", locUserName.c_str());
	}

	for(int i=0; i<numProfiles; ++i)
	{
		IPlayerProfileManager::SProfileDescription profDesc;
		pProfileMgr->GetProfileInfo(userName, i, profDesc);
		
		index.Format("%02d", i+1);
		gEnv->pSystem->GetLocalizationManager()->LocalizeDate(profDesc.lastLoginTime, true, true, true, date);

		bool isActive = false;
		if(!stricmp(pCurrentProfile->GetName(), profDesc.name))
		{
			isActive = true;
			activeProfile = i+1;
		}

		name = profDesc.name;
		name.MakeUpper();

		if (!stricmp(name, "DEFAULT"))
		{
			wstring locUserName;
			gEnv->pSystem->GetLocalizationManager()->LocalizeString("@menu_defaultProfileName", locUserName);
			locUserName.MakeUpper();
			CryStringUtils::WStrToUTF8(locUserName.c_str(), name);
			tooltip = CHUDUtils::LocalizeStringW("@menu_profile_tooltip", "@menu_defaultProfileName");
		}
		else
		{
			tooltip = CHUDUtils::LocalizeStringW("@menu_profile_tooltip", name.c_str());
		}


		argsButton[0] = name.c_str();
		argsButton[1] = isActive ? L"" : tooltip.c_str();
		argsButton[2] = "set_profile";
		argsButton[3] = profDesc.name;
		argsButton[4] = index.c_str();
		argsButton[5] = date.c_str();
		argsButton[6] = isActive;
		argsButton[7] = false;
		pObject->Invoke("addProfileButton", argsButton, 8);

		wstring wname;
		if (argsButton[0].GetType() == SFlashVarValue::eConstWstrPtr)
		{
			wname = argsButton[0].GetConstWstrPtr();
		}
		else
		{
			StrToWstr(name.c_str(), wname);
		}
		data = wname.c_str();
		data.append(L"|");
		
		int iTimePlayed = 0;
		const IPlayerProfile * pTempProfile = isActive ? pCurrentProfile : pProfileMgr->PreviewProfile(userName, profDesc.name);
		if (pTempProfile)
		{
			pTempProfile->GetAttribute("SP/PersistantStats/EIPS_TimePlayed", iTimePlayed);
			data.append(GetTimeStringW(iTimePlayed, false, true, true));
			data.append(L"|");

			data.append(date.c_str());
			data.append(L"|");

			CryFixedStringT<16> attributeString;
			wstring wAttrString;

			int nKills = 0;
			pTempProfile->GetAttribute("SP/PersistantStats/ESIPS_Kills", nKills);
			attributeString.Format("%i|", nKills);
			StrToWstr(attributeString.c_str(), wAttrString);
			data.append(wAttrString.c_str());

			int nDeaths = 0;
			pTempProfile->GetAttribute("SP/PersistantStats/ESIPS_Deaths", nDeaths);
			attributeString.Format("%i|", nDeaths);
			StrToWstr(attributeString.c_str(), wAttrString);
			data.append(wAttrString.c_str());

			//Perks
			int nPerksPurchased = 0;
			pTempProfile->GetAttribute("PerksPurchased", nPerksPurchased);

			CryFixedWStringT<8> purchasedPerks;
			purchasedPerks.Format(L"%i|", nPerksPurchased);
			data.append(purchasedPerks.c_str());

			//Mission
			string lastSaveGame;
			pTempProfile->GetAttribute("Singleplayer.LastSavedGame", lastSaveGame);
			if (!lastSaveGame.empty())
			{
				size_t firstUnderScorePos = lastSaveGame.find("_");
				size_t secondUnderScorePos = lastSaveGame.find("_", firstUnderScorePos + 1);
				if (firstUnderScorePos != string::npos && secondUnderScorePos != string::npos)
				{
					string lastMission = lastSaveGame.substr(firstUnderScorePos + 1, secondUnderScorePos - firstUnderScorePos - 1);
					lastMission.insert(0, "@menu_levelname_");
					lastMission.append("|");
					StrToWstr(lastMission.c_str(), wAttrString);
					data.append(wAttrString.c_str());
				}
				else if (firstUnderScorePos != string::npos && secondUnderScorePos == string::npos)
				{
					string lastMission = lastSaveGame.substr(0, firstUnderScorePos);
					lastMission.insert(0, "@menu_levelname_");
					lastMission.append("|");
					StrToWstr(lastMission.c_str(), wAttrString);
					data.append(wAttrString.c_str());
				}
				else
				{
					data.append(L"/|");
				}
			}
			else
			{
				data.append(L"/|");
			}


			//Rank
			data.append(L"n00b");

			argsData[0] = (i+1);
			argsData[1] = data.c_str();
			pObject->Invoke("provideData", argsData, 2);
		}
	}

	{
		if(pFrontEnd->GetCurControlScheme() == eControlScheme_Keyboard || !pFrontEnd->IsMouseShowing())
		{
			SFlashVarValue args[2] = { -1, activeProfile };
			pObject->Invoke("highlightButton", args, 2);
		}
	}

	// Reactivate the active profile
	if(numProfiles > 1)
	{
		int currentProfile = 0;
		const char* otherProfileName = NULL;
		for(int i=0; i<numProfiles; ++i)
		{
			IPlayerProfileManager::SProfileDescription info;
			pProfileMgr->GetProfileInfo(userName, i, info);
			if(0 == strcmp(pCurrentProfile->GetName(), info.name))
			{
				currentProfile = i;
			}
			else
			{
				otherProfileName = info.name;
			}
		}
		if(currentProfile != numProfiles - 1 && otherProfileName)
		{
			stack_string profilename = pCurrentProfile->GetName();
			pProfileMgr->ActivateProfile(userName, otherProfileName);
			pProfileMgr->ActivateProfile(userName, profilename);
		}
	}

	// All buttons were removed, need add back back and delete profile buttons
	CRY_ASSERT(m_pBackButton != NULL && m_pDeleteProfileButton != NULL);
	if (m_pBackButton != NULL && m_pDeleteProfileButton != NULL)
	{
		m_pBackButton->Announce(pFlashPlayer);
		m_pDeleteProfileButton->Announce(pFlashPlayer);
	}

	FE_FLASHOBJ_SAFERELEASE(pObject);
}



void CMenuProfileSelection::OnCommand(const char* command, const char* param)
{
	if(!stricmp(command, "update_profiles"))
	{
		PushData();
	}
	else if(!stricmp(command, "set_profile"))
	{
		if(param && param[0])
		{
			SetProfile(param);
		}
	}
	else if(!stricmp(command, "new_profile"))
	{
		g_pGame->GetWarnings()->AddInputFieldWarning("NewProfile", this, MAX_PROFILE_NAME_LENGTH);
	}
	else if(!stricmp(command, "delete_profile"))
	{
		SelectDeleteCurrentProfile();
	}
}



bool CMenuProfileSelection::OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent)
{
	bool handled = false;
	const CGameActions& actions = g_pGame->Actions();

	if (action == actions.menu_delete)
	{
		SelectDeleteCurrentProfile();
		handled = true;
	}

	if(!handled)
	{
		handled = CMenuScreen::OnAction(action, activationMode, value, inputEvent);
	}

	return handled;
}



bool CMenuProfileSelection::OnWarningReturn(THUDWarningId id, const char* returnValue)
{
	if(id == g_pGame->GetWarnings()->GetWarningId("NewProfile"))
	{
		if(returnValue != NULL && returnValue[0] && strcmp(returnValue, "*cancel*"))
		{
			CreateProfile(returnValue);
		}
		else if(!returnValue || strcmp(returnValue, "*cancel*"))
		{
			g_pGame->GetWarnings()->AddWarning("WrongLoginName", this);
		}
	}
	else if(id == g_pGame->GetWarnings()->GetWarningId("DeleteProfile"))
	{
		if(returnValue && returnValue[0] && !strcmp(returnValue, "delete"))
		{
			DeleteCurrentProfile();
		}
	}
	return true;
}



void CMenuProfileSelection::SetProfile(const char* name)
{
	IPlayerProfileManager *pProfileMgr = g_pGame->GetIGameFramework()->GetIPlayerProfileManager();
	if(!pProfileMgr)
		return;

	const char* userName = pProfileMgr->GetCurrentUser();
	if(!userName || !userName[0])
		return;

	IPlayerProfile* pCurrentProfile = pProfileMgr->GetCurrentProfile(userName);
	if(pCurrentProfile && !stricmp(pCurrentProfile->GetName(), name))
		return;

	IPlayerProfile* pProfile = pProfileMgr->ActivateProfile(userName, name);
	if (pProfile)
	{
		// Update controller layouts from profile
		g_pGame->SetControllerLayouts(g_pGame->GetControllerLayout(eControllerLayout_Button), g_pGame->GetControllerLayout(eControllerLayout_Stick), false);

		// Update UI
		CFrontEndKeyBindings* pKeyBindings = g_pGame->GetFlashMenu()->GetKeyBindings();
		CRY_ASSERT(pKeyBindings);
		pKeyBindings->UpdateFromActions(); // Updates UI
	}

	PushData();
}



void CMenuProfileSelection::CreateProfile(const char* name)
{
	IPlayerProfileManager *pProfileMgr = g_pGame->GetIGameFramework()->GetIPlayerProfileManager();
	if(!pProfileMgr)
		return;

	const char* userName = pProfileMgr->GetCurrentUser();
	if(!userName || !userName[0])
		return;

	IPlayerProfileManager::EProfileOperationResult profileResult;
	if(!pProfileMgr->CreateProfile(userName, name, false, profileResult))
	{
		if(profileResult == IPlayerProfileManager::ePOR_NameInUse)
			g_pGame->GetWarnings()->AddWarning("ErrorCreateProfileExists", this);
		else
			g_pGame->GetWarnings()->AddWarning("ErrorCreateProfile", this);
		return;
	}
	
	IPlayerProfileManager::EProfileOperationResult	result;

	pProfileMgr->SaveInactiveProfile(userName, name, result, ePR_Options);

	SetProfile(name);

	// HACKY HACK HACK
	// Profile code is spaghetti so can only hack this right now
	// Need profile saved after everything reset
	CProfileOptions* pProfileOptions = g_pGame->GetProfileOptions();
	if (pProfileOptions)
	{
		// Don't want initial gamma screen to come up again
		IPlayerProfile* pCurProfile = pProfileMgr->GetCurrentProfile(userName);
		if (pCurProfile)
		{
			string viewed = "YES";
			pCurProfile->SetAttribute("GammaSettingsViewed",viewed);
		}

		// All options + settings were copied from past profile
		// Set keybindings back to default
		IActionMapManager* pActionMapManager = gEnv->pGame->GetIGameFramework()->GetIActionMapManager();
		if (pActionMapManager)
		{
			pActionMapManager->Reset(); // Resets to default

			CFrontEndKeyBindings* pKeyBindings = g_pGame->GetFlashMenu()->GetKeyBindings();
			CRY_ASSERT(pKeyBindings);
			pKeyBindings->UpdateFromActions(); // Updates UI
		}

		// Save the change
		pProfileOptions->SaveProfile(ePR_All);
	}
}



void CMenuProfileSelection::SelectDeleteCurrentProfile()
{
	g_pGame->GetWarnings()->AddWarning("DeleteProfile", this);
}



void CMenuProfileSelection::DeleteCurrentProfile()
{
	IPlayerProfileManager *pProfileMgr = g_pGame->GetIGameFramework()->GetIPlayerProfileManager();
	if(!pProfileMgr)
		return;

	const char* userName = pProfileMgr->GetCurrentUser();
	if(!userName || !userName[0])
		return;

	const int numProfiles = pProfileMgr->GetProfileCount(userName);

	if(numProfiles<=1)
	{
		g_pGame->GetWarnings()->AddWarning("LastProfile", this);
		return;
	}

	IPlayerProfile* pCurrentProfile = pProfileMgr->GetCurrentProfile(userName);
	if(!pCurrentProfile)
		return;

	const char* currentProfile = pCurrentProfile->GetName();
	const char* nextProfile = NULL;


	for(int i=0; i<numProfiles; ++i)
	{
		IPlayerProfileManager::SProfileDescription profDesc;
		pProfileMgr->GetProfileInfo(userName, i, profDesc);
		if(stricmp(currentProfile, profDesc.name))
		{
			nextProfile = profDesc.name;
			break;
		}
	}

	if(nextProfile==NULL)
	{
		g_pGame->GetWarnings()->AddWarning("LastProfile", this);
		return;
	}

	IPlayerProfileManager::EProfileOperationResult profileResult;
	pProfileMgr->ActivateProfile(userName, nextProfile);
	pProfileMgr->DeleteProfile(userName, currentProfile, profileResult);
	
	PushData();
}


//////////////////////////////////////////////////////////////////////////
