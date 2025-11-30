#include "StdAfx.h"

#include "FrontEnd/MenuDataCollectables.h"
#include "IFlashPlayer.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/FrontEndAudio.h"
#include "FrontEnd/MenuDataModScreen.h"
#include "FrontEnd/MinigameFramework/MinigameLoaderPopup.h"
#include "FrontEnd/MinigameFramework/MinigameFramework.h"
#include "FrontEnd/ProfileOptions.h"
#include "HUD/HUDUtils.h"
#include "GameActions.h"
#include "Item.h"
#include "PersistantStats.h"
#include "IMusicSystem.h"

//////////////////////////////////////////////////////////////////////////

CMenuAssetButton::CMenuAssetButton()
: CMenuButton()
, m_assetID("")
, m_image("")
, m_audio("")
, m_video("")
, m_desc("")
, m_mapAssetType(EMPS_Invalid)
, m_bLocked(false)
, m_bNewUnlocked(false)
{

}
CMenuAssetButton::~CMenuAssetButton()
{
}

void CMenuAssetButton::Announce(IFlashPlayer* pPlayer)
{
	if (!pPlayer)
		return;

	if (!ShouldAnnounce())
		return;

	SFlashVarValue argsButton[13] = {
		m_caption.c_str()
		, m_tooltip.c_str()
		, m_desc.c_str()
		, (m_actions.size()>0)?m_actions[0].m_action.c_str():""
		, (m_actions.size()>0)?m_actions[0].m_param.c_str():""
		, m_disabled
		, m_highlightAction.c_str()
		, m_highlightParam.c_str()
		, m_image.c_str()
		, m_audio.c_str()
		, m_video.c_str()
		, m_bNewUnlocked
		, m_bLocked
	};

	pPlayer->Invoke("addAssetButton", argsButton, 13);

	AnnounceButtonActions(pPlayer);
}

void CMenuAssetButton::Initialize(const XmlNodeRef paramNode)
{
	CMenuButton::Initialize(paramNode);

	if(!paramNode)
		return;

	m_assetID = paramNode->getAttr("assetid");

	m_image = paramNode->getAttr("image");
	m_audio = paramNode->getAttr("audio");
	m_video = paramNode->getAttr("video");

	m_desc = paramNode->getAttr("description");

	const char* szMapAssetType = paramNode->getAttr("mapAssetType");
	if (szMapAssetType != NULL && szMapAssetType[0] != '\0')
	{
		m_mapAssetType = CMenuAssetScreen::GetMapAssetTypeFromStr(szMapAssetType);
	}
}

//////////////////////////////////////////////////////////////////////////

CMenuAssetScreen::CMenuAssetScreen()
: CMenuScreen()
, m_currentAudioTheme("")
, m_currentAudioMood("")
, m_unlockedPadButtonDisplay("")
, m_mapAssetType(EMPS_SPSouvenirsByLevel)
, m_bUsesMapAsset(false)
, m_bHasNewUnlocked(false)
, m_bUpdateAudioVisuals(false)
, m_bDisableImageZoom(false)
, m_bMusicSwitched(false)
, m_bMusicPausedForMovie(false)
, m_bZoomed(false)
, m_bForceUpdateAssetData(false)
{ 
	SetScreenClassType(eMSCT_AssetScreen); 
}

CMenuAssetScreen::~CMenuAssetScreen()
{
}

void CMenuAssetScreen::Initialize(const XmlNodeRef paramNode)
{
	CMenuScreen::Initialize(paramNode);

	if(!paramNode)
		return;

	const char* szMapAssetType = paramNode->getAttr("mapAssetType");
	if (szMapAssetType != NULL && szMapAssetType[0] != '\0')
	{
		EMapPersistantStats mapAssetType = CMenuAssetScreen::GetMapAssetTypeFromStr(szMapAssetType);
		if (mapAssetType != EMPS_Invalid)
		{
			m_bUsesMapAsset = true;
			m_mapAssetType = mapAssetType;
		}
		else
		{
			m_bUsesMapAsset = false;
		}
	}
	else
	{
		m_bUsesMapAsset = false;
	}

	int disableImageZoom = -1;
	if (paramNode->getAttr("disableImageZoom", disableImageZoom))
	{
		if (disableImageZoom == 1)
		{
			m_bDisableImageZoom = true;
		}
		else
		{
			m_bDisableImageZoom = false;
		}
	}

	int forceUpdateAssetData = -1;
	if (paramNode->getAttr("forceUpdateAssetData", forceUpdateAssetData))
	{
		if (forceUpdateAssetData == 1)
		{
			m_bForceUpdateAssetData = true;
		}
		else
		{
			m_bForceUpdateAssetData = false;
		}
	}

	XmlNodeRef padIconSetNode = paramNode->findChild("PadIconSet");
	if (padIconSetNode)
	{
		const char* szUnlockedPadButtonDisplay;
		CPadButtonsDisplay::SPadButtonSet padButtonSet;
		szUnlockedPadButtonDisplay = padIconSetNode->getAttr("name");
		m_unlockedPadButtonDisplay = szUnlockedPadButtonDisplay;
	}
}

CMenuObject* CMenuAssetScreen::InitializeChild(const XmlNodeRef paramNode)
{
	CRY_ASSERT(paramNode != NULL);
	if (paramNode == NULL)
		return NULL;

	CMenuObject* pCreatedObject = NULL;
	const char* childName = paramNode->getTag();

	if (!stricmp(childName, "AssetButton"))
	{
		CMenuAssetButton* pAssetButton = new CMenuAssetButton();
		pCreatedObject = pAssetButton;
		CRY_ASSERT(pCreatedObject != NULL);
		m_assetButtons.push_back(pAssetButton);
	}
	else if (!stricmp(childName, "AssetUnlockButton"))
	{
		CMenuAssetUnlockButton* pAssetButton = new CMenuAssetUnlockButton();
		pCreatedObject = pAssetButton;
		CRY_ASSERT(pCreatedObject != NULL);
		m_assetButtons.push_back(pAssetButton);
	}

	if (pCreatedObject)
	{
		pCreatedObject->Initialize(paramNode);
		m_objects.push_back(pCreatedObject);
		return pCreatedObject;
	}

	return CMenuScreen::InitializeChild(paramNode);
}


void CMenuAssetScreen::AnnounceScreen(IFlashPlayer* pPlayer, bool announcePadbuttons)
{
	pPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("resetState")); // To avoid timing issues with the tweens when zoomed in and switching to new menu

	pPlayer->SetVariable("DisableZoomButton", SFlashVarValue(m_bDisableImageZoom));

	int audioChannel = 1;
	CFrontEndVideo* pVideo = g_pGame->GetFlashFrontEnd()->GetVideo();
	assert(pVideo);

	const bool showSubtitles = g_pGameCVars->hud_subtitles!=0;

	audioChannel = pVideo->ChooseLocalizedAudioChannel();
	if (audioChannel <= 0)
	{
		// Use English
		audioChannel = 1;
	}

	pPlayer->SetVariable("audioChannel", SFlashVarValue(audioChannel)); 

#if !defined(XENON) && !defined(PS3)
	const bool psycho = g_pGameCVars->hud_psychoPsycho!=0;
	pPlayer->SetVariable("easterEgg", SFlashVarValue(psycho));
#endif

	SFlashVarValue subtitleArgs[2] = {0, 0};
	CryFixedStringT<32> tmp;

	const size_t numSubtitleCharacters = CHUDUtils::GetNumSubtitleCharacters();
	for(size_t i=0; i<numSubtitleCharacters; ++i)
	{
		tmp.Format("@%s", CHUDUtils::GetSubtitleCharacter(i));
		subtitleArgs[0] = CHUDUtils::LocalizeStringW(tmp.c_str());
		subtitleArgs[1] = CHUDUtils::GetSubtitleColor(i);
		pPlayer->Invoke("addSubtitleCharacter", subtitleArgs, 2);
	}

	pPlayer->Invoke1("setSeparator", CHUDUtils::LocalizeStringW("@ui_subtitle_separator"));

	CMenuScreen::AnnounceScreen(pPlayer, announcePadbuttons);

	pPlayer->Advance(0.0f);

	// Want to select first item when using mouse since mouse functionality is click to select
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (pFlashMenu != NULL && pFlashMenu->GetCurControlScheme() == eControlScheme_KeyboardMouse)
	{
		pPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("selectFirstAsset"));
	}

	if(showSubtitles)
	{
		pPlayer->SetVariable(FRONTEND_SUBSCREEN_PATH_SET("showSubtitle"), SFlashVarValue(true));

		int subtitleCh = pVideo->ChooseLocalizedSubtitleChannel();
		if(subtitleCh <= 0)
		{
			subtitleCh = 1;
		}
		pPlayer->SetVariable(FRONTEND_SUBSCREEN_PATH_SET("selectedSubtitle"), SFlashVarValue(subtitleCh));
	}
	else
	{
		pPlayer->SetVariable(FRONTEND_SUBSCREEN_PATH_SET("showSubtitle"), SFlashVarValue(false));
		pPlayer->SetVariable(FRONTEND_SUBSCREEN_PATH_SET("selectedSubtitle"), SFlashVarValue(0));
	}

	if (m_bUsesMapAsset)
	{
		CPersistantStats* pStats = g_pGame->GetPersistantStats();
		CRY_ASSERT(pStats != NULL);

		// Now that the assets are shown, set newly unlocked to false so next time UpdateAssetData is called won't show that status anymore
		const size_t numAssetButtons = m_assetButtons.size();
		for (size_t i = 0; i < numAssetButtons; i++)
		{
			CMenuAssetButton* pAssetButton = m_assetButtons[i];
			CRY_ASSERT(pAssetButton != NULL);

			if (pAssetButton->IsNewUnlocked())
			{
				// If Button has a mapAssetType, it overrides the screen's
				EMapPersistantStats	mapAssetType = pAssetButton->GetMapAssetType();
				if (mapAssetType == EMPS_Invalid) // Take screen's instead
				{
					mapAssetType = m_mapAssetType;
				}

				// Make sure value is 1 meaning new unlocked, increment to 2
				int found = pStats->GetStat(pAssetButton->GetAssetID(), mapAssetType);
				if ((found & eDatabaseStatValueFlag_Available) && !(found & eDatabaseStatValueFlag_Viewed))
				{
					found |= eDatabaseStatValueFlag_Viewed;
					pStats->SetMapStat(mapAssetType, pAssetButton->GetAssetID(), found); // Nolonger show new icon
				}
				else if (found & eDatabaseStatValueFlag_Available)
				{
					// Do nothing, dont want to increment again (This can happen if go out and back in menu without going outside extras
				}
				else
				{
					GameWarning("CMenuAssetScreen::AnnounceScreen: Somehow data mismatch for newunlocked stat: %s", pAssetButton->GetAssetID());
					continue;
				}
			}
		}
	}
}


void CMenuAssetScreen::Close()
{
	CMenuScreen::Close();

	// If in the music screen and music has been changed from normal menu music, stop current music and play normal menu music
	if (m_bMusicSwitched)
	{
		m_bMusicSwitched = false;
		gEnv->pMusicSystem->EndTheme(EThemeFade_StopAtOnce, 0, true);

		CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
		if (pFlashMenu)
		{
			CFrontEndAudio* pAudio = pFlashMenu->GetAudio();
			if (pAudio)
			{
				pAudio->PlaySound(CFrontEndAudio::eFES_EnterMenu, true);
			}
		}
	}
	else if (m_bMusicPausedForMovie)
	{
		m_bMusicPausedForMovie = false;
		gEnv->pMusicSystem->Pause(false);
		gEnv->pMusicSystem->OverrideNativeBackgroundMusicPlayer(false);
	}

	m_bZoomed = false;
}


bool CMenuAssetScreen::OnInputEvent(const SInputEvent &rInputEvent)
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (!pFlashMenu)
		return false;

	IFlashPlayer* pFlashPlayer = pFlashMenu->GetFlash();
	if (!pFlashPlayer)
		return false;

	if (rInputEvent.state == eIS_Pressed && rInputEvent.deviceType == eIDT_Keyboard && rInputEvent.keyId == eKI_Escape) // Back on keyboard
	{
		pFlashPlayer->Invoke1("navigate", "back");
		UpdateZoomed();
		return true;
	}
	else
	{
		return CMenuScreen::OnInputEvent(rInputEvent);
	}
}


bool CMenuAssetScreen::OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent)
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (!pFlashMenu)
		return false;

	IFlashPlayer* pFlashPlayer = pFlashMenu->GetFlash();
	if (!pFlashPlayer)
		return false;

	const CGameActions& actions = g_pGame->Actions();

	bool bHandled = false;

	bool forwardBackSwapped = (gEnv->pInput->GetPlatformFlags() & eIPF_SwapFrontEndForwardAndBack);

	if (forwardBackSwapped && action == actions.menu_back) // Support zooming in with confirm for images on pc
	{
		pFlashPlayer->Invoke1("navigate", "confirm");
		UpdateZoomed();
		bHandled = true;
	}
	else if (!forwardBackSwapped && (action == actions.menu_confirm || action == actions.menu_confirm2)) // Support zooming in with confirm for images on pc
	{
		pFlashPlayer->Invoke1("navigate", "confirm");
		UpdateZoomed();
		bHandled = true;
	}
	else if (m_bZoomed && !forwardBackSwapped && action == actions.menu_back) // Can exit zooming with back
	{
		pFlashPlayer->Invoke1("navigate", "back");
		UpdateZoomed();
		bHandled = true;
	}
	else if (m_bZoomed && forwardBackSwapped && (action == actions.menu_confirm || action == actions.menu_confirm2)) // Can exit zooming with back
	{
		pFlashPlayer->Invoke1("navigate", "back");
		UpdateZoomed();
		bHandled = true;
	}
	else if (!m_bDisableImageZoom && action == actions.menu_assetzoom)
	{
		pFlashPlayer->Invoke1("navigate", "assetzoom"); // Zoom could fail, get result from flash
		UpdateZoomed();
		bHandled = true;
	}
	else if (m_bZoomed && action == actions.menu_up)
	{
		pFlashPlayer->Invoke1("navigate", "scrollup");
		bHandled = true;
	}
	else if (m_bZoomed && action == actions.menu_down)
	{
		pFlashPlayer->Invoke1("navigate", "scrolldown");
		bHandled = true;
	}
	else if (m_bZoomed && action == actions.menu_left)
	{
		pFlashPlayer->Invoke1("navigate", "up");
		bHandled = true;
	}
	else if (m_bZoomed && action == actions.menu_right)
	{
		pFlashPlayer->Invoke1("navigate", "down");
		bHandled = true;
	}
	return bHandled;

}

void CMenuAssetScreen::Update(float frameTime)
{
	CMenuScreen::Update(frameTime);
}

void CMenuAssetScreen::OnCommand(const char* command, const char* param)
{
	CMenuScreen::OnCommand(command,param); // Handle children

	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	if (!pFlashFrontEnd)
		return;

	IFlashPlayer* pFlashPlayer = pFlashFrontEnd->GetFlash();
	if (!pFlashPlayer)
		return;

	if (stricmp(command, "musicPlayer_Play")==0)
	{
		if (gEnv->pMusicSystem->IsPaused()) // Play should also unpause if paused
		{
			gEnv->pMusicSystem->Pause(false);
		}
		else
		{
			CryFixedStringT<64> temp(param);
			int separator = temp.find("|");
			if (separator == -1)
			{
				GameWarning("CFlashFrontEnd::Execute: Failed find separator in audio string: %s", param);
				return;
			}

			CryFixedStringT<64> theme = temp.substr(0,separator);
			CryFixedStringT<64> mood = temp.substr(separator+1,temp.length());
			gEnv->pMusicSystem->EndTheme(EThemeFade_StopAtOnce, 0, true);
			gEnv->pMusicSystem->SetTheme(theme, true, false);
			gEnv->pMusicSystem->SetMood(mood, true, true);
			m_bMusicSwitched = true; // Used to remember need to switch back to original menu music

			// Store audio data and update each frame so the timebar changes
			m_bUpdateAudioVisuals = true;
			m_currentAudioTheme = theme;
			m_currentAudioMood = mood;
			UpdateAudio();
		}
	}
	else if (stricmp(command, "musicPlayer_Stop")==0)
	{
		gEnv->pMusicSystem->EndTheme(EThemeFade_StopAtOnce, 0, true);

		m_bUpdateAudioVisuals = false;
		m_currentAudioTheme = "";
		m_currentAudioMood = "";
	}
	else if (stricmp(command, "musicPlayer_Pause")==0)
	{
		if (gEnv->pMusicSystem->IsPaused())
		{
			gEnv->pMusicSystem->Pause(false);
		}
		else
		{
			gEnv->pMusicSystem->Pause(true);
		}
	}
	else if (stricmp(command, "musicPlayer_mousePosition_onBar")==0)
	{
		/* Waiting for audio side to expose CMusicPatternInstance functionality before can complete this
		if (!m_bUpdateAudioVisuals) // Don't have music set
			return;

		IMusicSystem* pMusicSystem = gEnv->pMusicSystem;
		CRY_ASSERT(pMusicSystem != NULL);

		const char*	currentTheme = pMusicSystem->GetTheme();
		if (strcmp(m_currentAudioTheme, currentTheme) != 0)
			return;

		float clickedPercent = atof(param);

		// Get pattern associated with mood
		
		TPatternInstancesVec const& patternInstances = gEnv->pMusicSystem->GetPatternInstances();
		for (TPatternInstancesVecItConst iter = patternInstances.begin(); iter != patternInstances.end(); ++iter)
		{
			TPatternInstancePtr pPatternInstance = *iter;
			SMusicMood* pMusicMood = pPatternInstance->GetMood();
			CRY_ASSERT(pMusicMood != NULL);
			if (strcmp(pMusicMood->sName, m_currentAudioMood) == 0)
			{
				int seekPos = int((pPatternInstance->GetPos() + pPatternInstance->GetSamplesToEnd())*clickedPercent);
				pPatternInstance->SeekPos(seekPos);
				break;
			}
		}
		*/
	}
	else if (stricmp(command, "videoPlayer_Play")==0)
	{
		// Want to stop the menu music when a movie is played
		gEnv->pMusicSystem->Pause(true);
		gEnv->pMusicSystem->OverrideNativeBackgroundMusicPlayer(true);
		m_bMusicPausedForMovie = true; // Used to remember to unpause
	}
	else if (stricmp(command, "videoPlayer_Stop")==0)
	{
		// Want to stop the menu music when a movie is played
		gEnv->pMusicSystem->Pause(false);
		gEnv->pMusicSystem->OverrideNativeBackgroundMusicPlayer(false);
		m_bMusicPausedForMovie = false;
	}
	else if (stricmp(command, "collectible_UpdateZoom")==0)
	{
		UpdateZoomed();
	}
}

void CMenuAssetScreen::SetCurrentHighlight(int highlight)
{
	bool bDisabled = true;
	if (highlight >= 0 && highlight < (int)m_assetButtons.size())
	{
		CMenuAssetButton* pAssetButton = m_assetButtons[highlight];
		CRY_ASSERT(pAssetButton);
		if (!pAssetButton->IsDisabled())
		{
			bDisabled = false;
		}
	}

	if (bDisabled)
	{
		const bool bResult = SetPadButtonDisplay("backonly");
		if (!bResult)
		{
			GameWarning("CMenuAssetScreen::SetCurrentHighlight: Failed to set pad button display: backonly");
		}
	}
	else
	{
		const bool bResult = SetPadButtonDisplay(m_unlockedPadButtonDisplay);
		if (!bResult)
		{
			GameWarning("CMenuAssetScreen::SetCurrentHighlight: Failed to set pad button display: %s", m_unlockedPadButtonDisplay.c_str());
		}
	}
}

void CMenuAssetScreen::UpdateAssetData()
{
	if (!m_bUsesMapAsset && !m_bForceUpdateAssetData)
		return;

	bool bHasNewUnlocked = false;

	CPersistantStats* pStats = g_pGame->GetPersistantStats();
	CRY_ASSERT(pStats != NULL);

	const size_t numAssetButtons = m_assetButtons.size();
	for (size_t i = 0; i < numAssetButtons; i++)
	{
		CMenuAssetButton* pAssetButton = m_assetButtons[i];
		CRY_ASSERT(pAssetButton != NULL);

		// If Button has a mapAssetType, it overrides the screen's
		EMapPersistantStats	mapAssetType = pAssetButton->GetMapAssetType();
		if (mapAssetType == EMPS_Invalid) // Take screen's instead
		{
			mapAssetType = m_mapAssetType;
		}

		int found = pStats->GetStat(pAssetButton->GetAssetID(), mapAssetType);
		if ((found & eDatabaseStatValueFlag_Available) && !(found & eDatabaseStatValueFlag_Viewed))
		{
			if (!bHasNewUnlocked)
			{
				bHasNewUnlocked = true;
			}

			pAssetButton->SetNewUnlocked(true);
			pAssetButton->SetLocked(false);
			pAssetButton->SetDisabled(false);
		}
		else if (found & eDatabaseStatValueFlag_Available)
		{
			pAssetButton->SetNewUnlocked(false);
			pAssetButton->SetLocked(false);
			pAssetButton->SetDisabled(false);
		}
		else
		{
			pAssetButton->SetNewUnlocked(false);
			pAssetButton->SetLocked(true);
			pAssetButton->SetDisabled(true);
		}
	}

	SetHasNewUnlocked(bHasNewUnlocked);
}

int CMenuAssetScreen::GetNumUnlockedAssets() const
{
	int numUnlockedAssets = 0;

	const size_t numAssetButtons = m_assetButtons.size();
	for (size_t i = 0; i < numAssetButtons; i++)
	{
		CMenuAssetButton* pAssetButton = m_assetButtons[i];
		CRY_ASSERT(pAssetButton != NULL);
		if (!pAssetButton->IsLocked())
		{
			numUnlockedAssets++;
		}
	}

	return numUnlockedAssets;
}

int CMenuAssetScreen::GetNumTotalAssets() const
{
	return m_assetButtons.size();
}

CMenuAssetButton* CMenuAssetScreen::GetAssetButton(int iIndex) const
{
	CRY_ASSERT(iIndex >= 0 && (size_t)(iIndex) < m_assetButtons.size());
	if (iIndex < 0 || (size_t)(iIndex) >= m_assetButtons.size())
		return NULL;

	return m_assetButtons[iIndex];
}

CMenuAssetButton* CMenuAssetScreen::FindAssetButtonByAssetID(const char* szName) const
{
	CMenuAssetButton* pFoundAssetButton = NULL;
	const size_t numAssetButtons = m_assetButtons.size();
	for (size_t i = 0; i < numAssetButtons; i++)
	{
		CMenuAssetButton* pAssetButton = m_assetButtons[i];
		CRY_ASSERT(pAssetButton != NULL);

		if (!strcmp(pAssetButton->GetAssetID(), szName))
		{
			pFoundAssetButton = pAssetButton;
			break;
		}
	}

	return pFoundAssetButton;
}

/*static*/ EMapPersistantStats CMenuAssetScreen::GetMapAssetTypeFromStr(const char* szMapAssetType)
{
	EMapPersistantStats mapAssetType = EMPS_Invalid;

	if (!stricmp(szMapAssetType, "souvenirs"))
	{
		mapAssetType = EMPS_SPSouvenirsByLevel;
	}
	else if (!stricmp(szMapAssetType, "flashbacks"))
	{
		mapAssetType = EMPS_SPFlashbacksByName;
	}
	else if (!stricmp(szMapAssetType, "dogtags"))
	{
		mapAssetType = EMPS_SPDogtagsByCharacter;
	}
	else if (!stricmp(szMapAssetType, "vehiclekeys"))
	{
		mapAssetType = EMPS_SPKeysByVehicle;
	}
	else if (!stricmp(szMapAssetType, "music"))
	{
		mapAssetType = EMPS_SPMusicByName;
	}
	else if (!stricmp(szMapAssetType, "videos"))
	{
		mapAssetType = EMPS_SPVideoByName;
	}
	else if (!stricmp(szMapAssetType, "emails"))
	{
		mapAssetType = EMPS_SPEmailByName;
	}
	else if (!stricmp(szMapAssetType, "audiologs"))
	{
		mapAssetType = EMPS_SPAudiologByName;
	}
	else if (!stricmp(szMapAssetType, "interestvideos"))
	{
		mapAssetType = EMPS_SPInterestVideoByName;
	}
	else if (!stricmp(szMapAssetType, "speedcameras"))
	{
		mapAssetType = EMPS_SPSpeedCameraByName;
	}
	else
	{
		mapAssetType = EMPS_Invalid;
		FrontendWarning("CMenuAssetScreen::Initialize: Invalid mapAssetType: %s", szMapAssetType);
	}

	return mapAssetType;
}

/*static*/ CMenuAssetScreen* CMenuAssetScreen::GetAssetScreen(const char* szName)
{
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	CRY_ASSERT(pFlashFrontEnd != NULL);

	CMenuScreen* pAssetScreen = pFlashFrontEnd->GetScreen(szName);
	if (pAssetScreen == NULL)
		return NULL;

	CRY_ASSERT(pAssetScreen->GetScreenClassType() == eMSCT_AssetScreen);
	if (pAssetScreen->GetScreenClassType() != eMSCT_AssetScreen)
		return NULL;

	CMenuAssetScreen* pAssetScreenCasted = static_cast<CMenuAssetScreen*>(pAssetScreen);
	CRY_ASSERT(pAssetScreenCasted != NULL);
	
	return pAssetScreenCasted;
}

void CMenuAssetScreen::UpdateAudio()
{
	/* Waiting for audio side to expose CMusicPatternInstance functionality before can complete this
	if (!m_bUpdateAudioVisuals)
		return;

	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	if (!pFlashFrontEnd)
		return;

	IFlashPlayer* pFlashPlayer = pFlashFrontEnd->GetFlash();
	if (!pFlashPlayer)
		return;

	IMusicSystem* pMusicSystem = gEnv->pMusicSystem;
	CRY_ASSERT(pMusicSystem != NULL);

	float timeBarPercent = 0.0f;

	const char*	currentTheme = pMusicSystem->GetTheme();
	if (strcmp(m_currentAudioTheme, currentTheme) == 0) // Its possible theme won't switch immediately, so bar will be at beginning till then
	{
		// Get pattern associated with mood
		TPatternInstancesVec const& patternInstances = gEnv->pMusicSystem->GetPatternInstances();
		TPatternInstancesVecItConst iter = patternInstances.begin();
		for (; iter != patternInstances.end(); ++iter)
		{
			TPatternInstancePtr pPatternInstance = *iter;
			SMusicMood* pMusicMood = pPatternInstance->GetMood();
			CRY_ASSERT(pMusicMood != NULL);
			if (strcmp(pMusicMood->sName, m_currentAudioMood) == 0)
			{
				float currentPos = (float)pPatternInstance->GetPos();
				timeBarPercent = currentPos / (currentPos + pPatternInstance->GetSamplesToEnd());
				break;
			}
		}

		if (iter == patternInstances.end()) // Must be invalid mood, disable updating, but still let bar go to beginning
		{
			m_bUpdateAudioVisuals = false;
			m_currentAudioTheme = "";
			m_currentAudioMood = "";
		}
	}

	pFlashPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("setProgressBar"), SFlashVarValue(timeBarPercent));

	*/
}

void CMenuAssetScreen::UpdateZoomed()
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (!pFlashMenu)
		return;

	IFlashPlayer* pFlashPlayer = pFlashMenu->GetFlash();
	if (!pFlashPlayer)
		return;

	SFlashVarValue zoomedVariable(0);
	bool bResult = pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_SET("zoomed"), zoomedVariable);
	if (bResult)
	{
		m_bZoomed = zoomedVariable.GetBool();
	}
}

//////////////////////////////////////////////////////////////////////////

CMenuImageGalleryButton::CMenuImageGalleryButton()
: CMenuAssetButton()
, m_origCaption("")
, m_origTooltip("")
, m_origImage("")
{

}
CMenuImageGalleryButton::~CMenuImageGalleryButton()
{
}

void CMenuImageGalleryButton::Initialize(const XmlNodeRef paramNode)
{
	CMenuAssetButton::Initialize(paramNode);

	if(!paramNode)
		return;

	// Need to remember certain attributes so can keep replacing original values
	m_origCaption = GetCaption();
	m_origTooltip = GetTooltip();
	m_origImage = GetImage();
}

//////////////////////////////////////////////////////////////////////////

CMenuObject* CMenuImageGalleryScreen::InitializeChild(const XmlNodeRef paramNode)
{
	CRY_ASSERT(paramNode != NULL);
	if (paramNode == NULL)
		return NULL;

	CMenuObject* pCreatedObject = NULL;
	const char* childName = paramNode->getTag();

	if (!stricmp(childName, "ImageGalleryButton"))
	{
		CMenuImageGalleryButton* pImageGalleryButton = new CMenuImageGalleryButton();
		pCreatedObject = pImageGalleryButton;
		CRY_ASSERT(pCreatedObject != NULL);
		m_assetButtons.push_back(pImageGalleryButton);
		m_imageGalleryButtons.push_back(pImageGalleryButton);
	}

	if (pCreatedObject)
	{
		pCreatedObject->Initialize(paramNode);
		m_objects.push_back(pCreatedObject);
		return pCreatedObject;
	}

	return CMenuAssetScreen::InitializeChild(paramNode);
}

void CMenuImageGalleryScreen::SetReplaceText(const char* szText)
{
	const size_t numImageGalleryButtons = m_imageGalleryButtons.size();
	CryFixedStringT<64> replacedStr;
	CryFixedStringT<64> numberedStr;
	for (size_t i = 0; i < numImageGalleryButtons; i++)
	{
		CMenuImageGalleryButton* pImageGalleryButton = m_imageGalleryButtons[i];
		CRY_ASSERT(pImageGalleryButton != NULL);

		replacedStr = pImageGalleryButton->GetOrigCaption();
		replacedStr.replace("%1", szText);
		replacedStr = CHUDUtils::LocalizeString(replacedStr);
		numberedStr.Format("%s 0%d", replacedStr.c_str(), ((int)i + 1));
		pImageGalleryButton->SetCaption(numberedStr);

		replacedStr = pImageGalleryButton->GetOrigTooltip();
		replacedStr.replace("%1", szText);
		replacedStr = CHUDUtils::LocalizeString(replacedStr);
		numberedStr.Format("%s 0%d", replacedStr.c_str(), ((int)i + 1));
		pImageGalleryButton->SetTooltip(numberedStr);

		replacedStr = pImageGalleryButton->GetOrigImage();
		replacedStr.replace("%1", szText);
		pImageGalleryButton->SetImage(replacedStr);
	}
}

//////////////////////////////////////////////////////////////////////////

CMenuAssetUnlockButton::CMenuAssetUnlockButton()
: CMenuAssetButton()
{

}
CMenuAssetUnlockButton::~CMenuAssetUnlockButton()
{
}

void CMenuAssetUnlockButton::Initialize(const XmlNodeRef paramNode)
{
	CMenuAssetButton::Initialize(paramNode);
}

void CMenuAssetUnlockButton::Announce(IFlashPlayer* pPlayer)
{
	if(!IsLocked()) // Only showing button if its unlocked
	{
		CMenuAssetButton::Announce(pPlayer);
	}
}

//////////////////////////////////////////////////////////////////////////

void CMenuAssetUnlockScreen::OnCommand(const char* command, const char* param)
{
	CMenuScreen::OnCommand(command,param); // Handle children

	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	if (!pFlashFrontEnd)
		return;

	IFlashPlayer* pFlashPlayer = pFlashFrontEnd->GetFlash();
	if (!pFlashPlayer)
		return;

	if (stricmp(command, "nanodecrypt")==0)
	{
		CMinigameManager* pMinigameManager = pFlashFrontEnd->GetMinigameManager();
		CRY_ASSERT(pMinigameManager != NULL);
		const char* szGameName = "Decryption";
		CryFixedStringT<256> paramStr(param);
		const int iSeperatorIndex = paramStr.find("|");
		if (iSeperatorIndex != -1)
		{
			CryFixedStringT<256> difficultyStr = paramStr.substr(0, iSeperatorIndex);
			CryFixedStringT<256> imageStr = paramStr.substr(iSeperatorIndex + 1, (paramStr.length() - iSeperatorIndex - 1));

			m_unlockDifficulty = difficultyStr.c_str();

			pFlashPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("loadImage"), SFlashVarValue(imageStr.c_str()));

			CMinigame* pMinigame = CMinigameLoaderPopup::LoadMinigame(szGameName, difficultyStr);
			if (pMinigame)
			{
				pMinigame->RegisterMinigameEventListener(this);
			}
			else
			{
				GameWarning("CMenuAssetUnlockScreen::OnCommand: Failed loading minigame: %s", szGameName);
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CMenuAssetUnlockScreen::OnMinigameEvent(const EMinigameEvent event)
{
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	if (!pFlashFrontEnd)
		return;

	if (event == eMinigameEvent_Won)
	{
		CryFixedStringT<32> unlockKey;
		unlockKey.Format("music_nanodecrypt_%s", m_unlockDifficulty.c_str());
		CPersistantStats* pStats = g_pGame->GetPersistantStats();
		CRY_ASSERT(pStats != NULL);
		pStats->SetMapStat(EMPS_SPMusicByName, unlockKey, eDatabaseStatValueFlag_Available);
		UpdateAssetData();
		pFlashFrontEnd->SetScreen(pFlashFrontEnd->GetCurrentMenuScreenIndex()); // Refresh

		g_pGame->GetProfileOptions()->SaveProfile(ePR_Game);
	}
	else
	{
		pFlashFrontEnd->ScreenBack();
	}
}

//////////////////////////////////////////////////////////////////////////

void CMenuMainScreen::AnnounceScreen(IFlashPlayer* pPlayer, bool announcePadbuttons)
{
	// Update all assetscreen data now to refresh newlyunlocked, locked, unlocked items

	// The asset buttons assetid contains the name of the assetscreens
	// update them
	bool bHasNewUnlocked = false;
	const size_t numAssetButtons = m_assetButtons.size();
	for (size_t i = 0; i < numAssetButtons; i++)
	{
		CMenuAssetButton* pAssetButton = m_assetButtons[i];
		CRY_ASSERT(pAssetButton != NULL);

		CMenuAssetScreen* pAssetScreen = CMenuAssetScreen::GetAssetScreen(pAssetButton->GetAssetID());
		if (pAssetScreen == NULL)
		{
			GameWarning("CMenuMainScreen::AnnounceScreen: Can't find screen: %s", pAssetButton->GetAssetID());
			continue;
		}
		pAssetScreen->UpdateAssetData();
		if (pAssetScreen->HasNewUnlocked())
		{
			if (!bHasNewUnlocked)
			{
				bHasNewUnlocked = true;
			}

			pAssetButton->SetNewUnlocked(true);
		}
		else
		{
			pAssetButton->SetNewUnlocked(false);
		}
	}

	SetHasNewUnlocked(bHasNewUnlocked);

	// Now can do the announce since buttons are updated
	CMenuAssetScreen::AnnounceScreen(pPlayer, announcePadbuttons);

	// Show MOD info if currently have an active mod
	IFlashVariableObject* pUsedModName = NULL;
	IFlashVariableObject* pUsedModValue = NULL;
	FE_FLASHVAROBJ_REG(pPlayer, "_root.Root.ProfileDisplay.MODTitle", pUsedModName);
	FE_FLASHVAROBJ_REG(pPlayer, "_root.Root.ProfileDisplay.MODString", pUsedModValue);
	CModInfoManager* pModManager = g_pGame->GetModInfoManager();
	CRY_ASSERT(pModManager != NULL);
	const ModInfo* pActiveModInfo = pModManager->GetActiveMod();
	if(pActiveModInfo != NULL)
	{
		pUsedModName->SetVisible(true);
		pUsedModValue->SetVisible(true);
		pPlayer->SetVariable("UsedMod", SFlashVarValue(pActiveModInfo->displayName));
	}
	else
	{
		pUsedModName->SetVisible(false);
		pUsedModValue->SetVisible(false);
	}

	FE_FLASHOBJ_SAFERELEASE(pUsedModName);
	FE_FLASHOBJ_SAFERELEASE(pUsedModValue);
}

//////////////////////////////////////////////////////////////////////////

void CMenuExtrasScreen::AnnounceScreen(IFlashPlayer* pPlayer, bool announcePadbuttons)
{
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	if(!pFlashFrontEnd)
		return;

	IFlashVariableObject* pRootObject = NULL;
	FE_FLASHVAROBJ_REG(pPlayer, "_root", pRootObject);

	CryFixedStringT<32> statTitle;
	statTitle = CHUDUtils::LocalizeString("@menu_btn_extras_statstitle");
	pRootObject->SetMember("LevelName", statTitle.c_str());

	// Show the stats for the collectables
	CMenuAssetScreen* pCollectablesScreen = CMenuAssetScreen::GetAssetScreen("collectibles");
	if (pCollectablesScreen == NULL)
	{
		GameWarning("CMenuExtrasScreen::AnnounceScreen: Can't find collectables screen");
		return;
	}

	int iCurrentOutputStatNum = 0; // Order from top to bottom in flash
	CryFixedStringT<32> valueString;
	CryFixedStringT<32> valueContent;

	CryFixedStringT<32> descString;
	CryFixedStringT<32> descContent;

	CMenuAssetScreen* pAssetScreen = NULL;

	for (int i = 0; i < pCollectablesScreen->GetNumTotalAssets(); i++)
	{
		CMenuAssetButton* pAssetButton = pCollectablesScreen->GetAssetButton(i);
		CRY_ASSERT(pAssetButton != NULL);

		const char* assetID = pAssetButton->GetAssetID();

		pAssetScreen = CMenuAssetScreen::GetAssetScreen(assetID);
		if (pAssetScreen == NULL)
		{
			GameWarning("CMenuExtrasScreen::AnnounceScreen: Can't find screen: %s", assetID);
			continue;
		}

		valueString.Format("Stat%dValue", iCurrentOutputStatNum);
		valueContent.Format("%d/%d", pAssetScreen->GetNumUnlockedAssets(), pAssetScreen->GetNumTotalAssets());

		descString.Format("Stat%dDesc", iCurrentOutputStatNum);
		descContent.Format("@menu_btn_%s", assetID);

		pRootObject->SetMember(valueString.c_str(), valueContent.c_str());
		pRootObject->SetMember(descString.c_str(), descContent.c_str());

		iCurrentOutputStatNum++;
	}

	FE_FLASHOBJ_SAFERELEASE(pRootObject);

	CMenuAssetScreen::AnnounceScreen(pPlayer, announcePadbuttons);
}

void CMenuExtrasScreen::UpdateAssetData()
{
	// Called from CMenuMainScreen::AnnounceScreen

	CMenuAssetScreen::UpdateAssetData();

	// Update all assetscreen data now to refresh newlyunlocked, locked, unlocked items

	// The asset buttons assetid contains the name of the assetscreens
	// update them
	bool bHasNewUnlocked = false;
	const size_t numAssetButtons = m_assetButtons.size();
	for (size_t i = 0; i < numAssetButtons; i++)
	{
		CMenuAssetButton* pAssetButton = m_assetButtons[i];
		CRY_ASSERT(pAssetButton != NULL);

		// All asset buttons updated above, ensure that asset buttons which are just using assetid to reference a screen are never disabled
		if (pAssetButton->GetMapAssetType() == EMPS_Invalid)
		{
			pAssetButton->SetLocked(false);
			pAssetButton->SetDisabled(false);
		}

		CMenuAssetScreen* pAssetScreen = CMenuAssetScreen::GetAssetScreen(pAssetButton->GetAssetID());
		if (pAssetScreen != NULL)
		{
			pAssetScreen->UpdateAssetData();
			if (pAssetScreen->HasNewUnlocked())
			{
				if (!bHasNewUnlocked)
				{
					bHasNewUnlocked = true;
				}

				pAssetButton->SetNewUnlocked(true);
			}
			else
			{
				pAssetButton->SetNewUnlocked(false);
			}
		}
	}

	SetHasNewUnlocked(bHasNewUnlocked);
}

//////////////////////////////////////////////////////////////////////////

bool CMenuExtrasScreen::OnInputEvent(const SInputEvent &rInputEvent)
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (!pFlashMenu)
		return false;

	IFlashPlayer* pFlashPlayer = pFlashMenu->GetFlash();
	if (!pFlashPlayer)
		return false;

	const bool isAnalogInput = IsAnalogInput(rInputEvent);
	if(rInputEvent.state == eIS_Pressed || rInputEvent.state == eIS_Released || isAnalogInput)
	{

		bool forwardBackSwapped = (gEnv->pInput->GetPlatformFlags() & eIPF_SwapFrontEndForwardAndBack);
		EKeyId ePS3KeyIdConfirm = forwardBackSwapped? eKI_PS3_Circle : eKI_PS3_Cross;
		EKeyId ePS3KeyIdDecline = forwardBackSwapped? eKI_PS3_Cross : eKI_PS3_Circle;
		EKeyId eXIKeyIdDecline = eKI_XI_B;

		const bool confirmInput = (rInputEvent.keyId == eKI_Enter || rInputEvent.keyId == eKI_NP_Enter);
		const bool cancelInput = rInputEvent.keyId == eKI_Escape;

		if(rInputEvent.keyId == ePS3KeyIdDecline || rInputEvent.keyId == eXIKeyIdDecline || cancelInput)
		{
			Close();
		}
		else
		{
			SFlashVarValue args[3] = {rInputEvent.keyName.c_str(), (rInputEvent.state == eIS_Pressed ? 1 : 0), 0};
			if(isAnalogInput)
			{
				args[2] = rInputEvent.value;
			}
			pFlashPlayer->Invoke("navigateShip", args, 3);
		}
	}

	return CMenuScreen::OnInputEvent(rInputEvent);
}

//////////////////////////////////////////////////////////////////////////

bool CMenuExtrasScreen::HandleCommand(const char* szCommand, const char* szArgs, void* pUserData)
{
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	if (!pFlashFrontEnd)
		return false;

	IFlashPlayer* pFlashPlayer = pFlashFrontEnd->GetFlash();
	if (!pFlashPlayer)
		return false;

	if (stricmp(szCommand, "konami_obasan")==0)
	{
		CPersistantStats* pStats = g_pGame->GetPersistantStats();
		CRY_ASSERT(pStats != NULL);
		pStats->SetMapStat(EMPS_SPMusicByName, "music_nanodecrypt", eDatabaseStatValueFlag_Available);
		UpdateAssetData();
		pFlashFrontEnd->SetScreen(pFlashFrontEnd->GetCurrentMenuScreenIndex()); // Refresh
		m_fKCodeActive = 0.2f;
	}
	else if (stricmp(szCommand, "konami_almost")==0)
	{
		m_bKCodeActive = true;
		m_fKCodeActive = 2.0f;
	}
	else
	{
		if (m_bKCodeActive) // Block flash handling, so can't confirm or go back when code almost complete
		{
			if (stricmp(szCommand, "back")==0)
			{
				SFlashVarValue args[2] = {"xi_b", 1};
				pFlashPlayer->Invoke("navigateShip", args, 2);
			}

			return true;
		}
	}

	return CMenuAssetScreen::HandleCommand(szCommand, szArgs, pUserData);
}

//////////////////////////////////////////////////////////////////////////
void CMenuExtrasScreen::Update(float frameTime)
{
	if (m_bKCodeActive)
	{
		const float fUpdatedTime = m_fKCodeActive - frameTime;
		if (fUpdatedTime <= 0.0f)
		{
			m_bKCodeActive = false;
		}
		else
		{
			m_fKCodeActive = fUpdatedTime;
		}
	}

	CMenuAssetScreen::Update(frameTime);
}

//////////////////////////////////////////////////////////////////////////

bool CMenuExtrasScreen::IsAnalogInput(const SInputEvent &rInputEvent)
{
	if(rInputEvent.state == eIS_Changed)
	{
		if(	rInputEvent.keyId == eKI_XI_ThumbLX ||
				rInputEvent.keyId == eKI_XI_ThumbLY ||
				rInputEvent.keyId == eKI_XI_ThumbRX ||
				rInputEvent.keyId == eKI_XI_ThumbRY)
		{
			return true;
		}
	}
	return false;
}

//////////////////////////////////////////////////////////////////////////

void CMenuCollectablesScreen::UpdateAssetData()
{
	// Called from CMenuExtrasScreen::AnnounceScreen

	// Update all assetscreen data now to refresh newlyunlocked, locked, unlocked items

	// The asset buttons assetid contains the name of the assetscreens
	// update them
	bool bHasNewUnlocked = false;
	const size_t numAssetButtons = m_assetButtons.size();
	for (size_t i = 0; i < numAssetButtons; i++)
	{
		CMenuAssetButton* pAssetButton = m_assetButtons[i];
		CRY_ASSERT(pAssetButton != NULL);

		CMenuAssetScreen* pAssetScreen = CMenuAssetScreen::GetAssetScreen(pAssetButton->GetAssetID());
		if (pAssetScreen == NULL)
		{
			GameWarning("CMenuCollectablesScreen::AnnounceScreen: Can't find screen: %s", pAssetButton->GetAssetID());
			continue;
		}
		pAssetScreen->UpdateAssetData();
		if (pAssetScreen->HasNewUnlocked())
		{
			if (!bHasNewUnlocked)
			{
				bHasNewUnlocked = true;
			}

			pAssetButton->SetNewUnlocked(true);
		}
		else
		{
			pAssetButton->SetNewUnlocked(false);
		}
	}

	SetHasNewUnlocked(bHasNewUnlocked);
}

//////////////////////////////////////////////////////////////////////////

CMenuReplayMissionButton::CMenuReplayMissionButton()
: m_restrict("")
{
}

CMenuReplayMissionButton::~CMenuReplayMissionButton()
{
}

void CMenuReplayMissionButton::Initialize(const XmlNodeRef paramNode)
{
	CMenuAssetButton::Initialize(paramNode);
	if(paramNode)
	{
		m_restrict = paramNode->getAttr("restrict");
		m_restrict.MakeLower();
	}
}

void CMenuReplayMissionButton::Announce(IFlashPlayer* pPlayer)
{
	if(IsValid())
	{
		CMenuAssetButton::Announce(pPlayer);
	}
}

bool CMenuReplayMissionButton::IsValid()
{
	const int diff = g_pGame->GetPersistantStats()->GetStat(m_restrict.c_str(), EMPS_SPLevelByDifficulty);
	return diff!=0;
}

//////////////////////////////////////////////////////////////////////////

CMenuTutorialButton::CMenuTutorialButton()
{
}

CMenuTutorialButton::~CMenuTutorialButton()
{
}

bool CMenuTutorialButton::IsValid()
{
	const int diff = g_pGame->GetPersistantStats()->GetStat("intro", EMPS_SPVideoByName);
	return diff!=0;
}

//////////////////////////////////////////////////////////////////////////
