#include "StdAfx.h"
#include "StoryInfoPopup.h"

#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/DatabaseManager.h"
#include "Flash/Flash.h"
#include "IItemSystem.h"
#include "ItemSharedParams.h"
#include "WeaponStats.h"
#include "Game.h"
#include "HUD/HUD.h"
#include "HUD/HUDTacticalInformations.h"
#include "HUD/HUDUtils.h"
#include "GameActions.h"
#include <IFlashPlayer.h>
#include "FrontEnd/FrontEndAudio.h"
#include "FrontEnd/PlayInfo.h"
#include "FrontEnd/MinigameFramework/MinigameManager.h"
#include "FrontEnd/DecryptionMinigame/DecryptionMinigameTypes.h"

CryFixedStringT<64> CStoryInfoPopup::s_currentContentId;
CryFixedStringT<64> CStoryInfoPopup::s_focusContentId;
CryFixedStringT<64> CStoryInfoPopup::s_storedFocusContentId;
EDatabaseContentType CStoryInfoPopup::s_currentContentType;
int CStoryInfoPopup::s_iCurItemIndex = -1;
int CStoryInfoPopup::s_iCurScrollPos = 0;
int CStoryInfoPopup::s_iCurGroupIndex = -1;
bool CStoryInfoPopup::s_bCurrentEncrypted = false;
bool CStoryInfoPopup::s_bHasDelayedShow = false;
bool CStoryInfoPopup::s_bReloadMenuOnClose = false;
bool CStoryInfoPopup::s_bOnCloseReturnToGame = false;

#define ASSETNAME_BUTTON "_root.POPUP_MC.curButton0.Controls_Loader_MC"

//////////////////////////////////////////////////////////////////////////

CStoryInfoPopup::CStoryInfoPopup()
: m_pPlayer(NULL)
, m_pRoot(NULL)
, m_flashPath("")
, m_pSuppressInvalidFileAccesses(NULL)
, m_dirty(eDF_None)
, m_updateOnFirstControlSchemeSwitchDone(false)
{
	m_id = CryStringUtils::CalculateHash(GetName());

	for(int i=0; i<eDBCT_NumDatabaseContentGroups; ++i)
	{
		m_containers[i] = NULL;
	}
}



CStoryInfoPopup::~CStoryInfoPopup()
{
}



/*static*/ void CStoryInfoPopup::Show(const EDatabaseContentType contentType, const char* contentId, const bool bOnCloseReturnToGame)
{
	s_currentContentId = contentId;
	s_currentContentType = contentType;
	s_bOnCloseReturnToGame = bOnCloseReturnToGame;
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	if (pFlashFrontEnd && pFlashFrontEnd->IsGameActive()) // Need to delay a frame to allow menu to be unloaded
	{
		s_bHasDelayedShow = true;
		return;
	}

	Show();
}



/*static*/ void CStoryInfoPopup::Show()
{
	if (s_bHasDelayedShow)
	{
		s_bHasDelayedShow = false;
	}

	g_pGame->GetWarnings()->AddCustomWarningPopUp(GetStoryInfoPopupName());
	CFrontEndAudio* pAudio = g_pGame->GetFlashFrontEnd()->GetAudio();
	if(pAudio)
	{
		pAudio->PlaySound(CFrontEndAudio::eFES_Confirm, true);
	}
}

/*static*/ bool CStoryInfoPopup::ShowAndFocusOnContent(const char* szContentId, const bool bOverrideNeedsUnlocked, const bool bOnCloseReturnToGame )
{
	const SDatabaseEntry* pFoundDatabaseEntry = NULL;
	EDatabaseContentType foundGroupType = eDBCT_NumDatabaseContentTypes;

	CDatabaseManager* pDatabaseManager = g_pGame->GetDatabaseManager();
	CRY_ASSERT(pDatabaseManager);
	if (!pDatabaseManager)
		return false;

	// Determine category and contentid
	for (int i = (int)eDBCT_GroupCharacters; i < eDBCT_NumDatabaseContentGroups; i++)
	{
		const EDatabaseContentType curGroupType = (EDatabaseContentType)i;
		const SDatabaseEntry* pDatabaseEntry = pDatabaseManager->Get(curGroupType);
		if (pDatabaseEntry)
		{
			const SDatabaseEntry* pChildEntry = pDatabaseEntry->GetChild(szContentId);
			if (pChildEntry)
			{
				pFoundDatabaseEntry = pChildEntry;
				foundGroupType = curGroupType;
				break;
			}
		}
	}

	if (!pFoundDatabaseEntry)
	{
		GameWarning("CStoryInfoPopup::ShowAndFocusOnContent: FAILED, failed to find entry in database: %s", szContentId);
		return false;
	}

	EMapPersistantStats dataType = pDatabaseManager->GetMapStatFromType(pFoundDatabaseEntry->m_type);
	if (dataType == EMPS_Invalid)
	{
		GameWarning("CStoryInfoPopup::ShowAndFocusOnContent: FAILED, invalid data type for: %s", szContentId);
		return false;
	}

	if (!bOverrideNeedsUnlocked) // Check if should block locked items
	{
		CPersistantStats* pStats = g_pGame->GetPersistantStats();
		CRY_ASSERT(pStats != NULL);

		const int iDataValue = pStats->GetStat(szContentId, dataType);
		if (!(iDataValue & eDatabaseStatValueFlag_Available))
		{
			GameWarning("CStoryInfoPopup::ShowAndFocusOnContent: FAILED, can't show locked data: %s", szContentId);
			return false;
		}
	}

	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	CRY_ASSERT(pFlashFrontEnd != NULL);
	pFlashFrontEnd->Initialize(CFlashFrontEnd::eFlM_SimplePause);
	if (foundGroupType == eDBCT_GroupEmails || foundGroupType == eDBCT_GroupAudio) // Need to pass popup parent id since operating on group but focusing on found content
	{
		SetFocusContentId(pFoundDatabaseEntry->m_id);
		Show(eDBCT_GroupEmails, pFoundDatabaseEntry->m_parentId, bOnCloseReturnToGame); // Both groupemails + groupaudio use emails type
	}
	else
	{
		Show(foundGroupType, pFoundDatabaseEntry->m_id, bOnCloseReturnToGame);
	}

	return true;
}

void CStoryInfoPopup::Init(IFlashPlayer* pPlayer)
{
	// ignore invalid file access, as we load images from disc which we don't want to have in memory all the time
	m_pSuppressInvalidFileAccesses = new CDebugAllowFileAccess();
	
	pPlayer->Invoke0("Set");

	
	FE_FLASHVAROBJ_REG(pPlayer, "POPUP_MC", m_pRoot);

	FE_FLASHVAROBJ_REG(pPlayer, "POPUP_MC.Email_Conversation", m_containers[eDBCT_GroupEmails]);
	FE_FLASHVAROBJ_REG(pPlayer, "POPUP_MC.Email_Conversation", m_containers[eDBCT_GroupAudio]);
	FE_FLASHVAROBJ_REG(pPlayer, "POPUP_MC.CharacterInformation", m_containers[eDBCT_GroupCharacters]);
	FE_FLASHVAROBJ_REG(pPlayer, "POPUP_MC.Weapon_Information", m_containers[eDBCT_GroupWeapons]);
	FE_FLASHVAROBJ_REG(pPlayer, "POPUP_MC.ObjectInformation", m_containers[eDBCT_GroupObjects]);

	for(int i=0; i<eDBCT_NumDatabaseContentGroups; ++i)
	{
		if(m_containers[i]!=NULL)
		{
			m_containers[i]->SetVisible(i==s_currentContentType);
		}
	}

	SFlashVarValue buttonArgs[7] = {
		"@menu_btn_back",
		"close",
		"B",
		0,
		1,
		0,
		false};

	pPlayer->Invoke("addButton", buttonArgs, 7);

	m_updateOnFirstControlSchemeSwitchDone = false;
	InitControllerButtons();

	m_pPlayer->SetVariable("DecryptionActive", SFlashVarValue(false));

	CPersistantStats* pStats = g_pGame->GetPersistantStats();

	int iFocusContentAddedIndex = -1;

	IFlashVariableObject* pCurrentContainer = m_containers[s_currentContentType];
	if(pCurrentContainer!=NULL && m_pRoot!=NULL && pStats!=NULL)
	{
		CDatabaseManager* pMgr = g_pGame->GetDatabaseManager();
		if(pMgr)
		{
			const SDatabaseEntry* pEntry = pMgr->Get(s_currentContentId);
			if(pEntry)
			{
				const int iEncryptionLevel = pEntry->m_iEncryptionLevel;
				if (iEncryptionLevel > 0 && IsDataEncrypted())
				{
					CMinigameManager* pMinigameManager = g_pGame->GetFlashMenu()->GetMinigameManager();
					CRY_ASSERT(pMinigameManager);
					bool bResult = pMinigameManager->LoadMinigame(DECRYPTIONMINIGAME_NAME, pPlayer);
					CRY_ASSERT(bResult);
					if (bResult)
					{
						CMinigame* pMinigame = pMinigameManager->GetMinigame();
						CRY_ASSERT(pMinigame);
						if (pMinigame)
						{
							bResult = pMinigame->SetDifficulty(iEncryptionLevel);
							if (bResult)
							{
								bResult = pMinigame->SetMainState(eMinigameState_Playing);
								if (bResult)
								{
									pMinigame->RegisterMinigameEventListener(this);
									m_pPlayer->SetVariable("DecryptionActive", SFlashVarValue(true));
								}
								else
								{
									GameWarning("CStoryInfoPopup::Init: Failed loading minigame for: %s", s_currentContentId.c_str());
								}
							}
							else
							{
								GameWarning("CStoryInfoPopup::Init: Failed setting minigame difficulty for: %s, at difficulty: %d", s_currentContentId.c_str(), iEncryptionLevel);
							}
						}
					}
					else
					{
						GameWarning("CStoryInfoPopup::Init: Failed to init minigame, showing: %s unencrypted", s_currentContentId.c_str());
					}

					if (!bResult) // Any failures should unload game to avoid designer data causing a problem
					{
						pMinigameManager->UnloadMinigame();
					}
				}

				m_pRoot->SetMember("Header", pEntry->m_header.c_str());
				pCurrentContainer->SetMember("Header", pEntry->m_header.c_str());
				pCurrentContainer->SetMember("Body", pEntry->m_body.c_str());
						
				switch (s_currentContentType)
				{
				case eDBCT_GroupWeapons:
					{
						const char* className = pEntry->m_id.c_str();

						pCurrentContainer->Invoke1("loadWeaponImage", pEntry->m_resource.c_str());

						CItemSharedParams* pItemSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(className, false);
						if(pItemSharedParams)
						{
							SFlashVarValue statArgs[3] = {0, 0, 0};
							for (int i = 0; i < eWeaponStat_NumStats; i++)
							{
								statArgs[0] = s_weaponStatNames[i];
								const int iStatVal = pItemSharedParams->params.weaponStats.stats[i];
								statArgs[1] = iStatVal;
								statArgs[2] = iStatVal; // Compare value, but not comparing so make it compare to itself
								pCurrentContainer->Invoke("setWeaponInfoStat", statArgs, 3);
							}
						}

						CHUDTacticalInformations* pTacMgr = g_pGame->GetHUD()->GetTacticalInfo();
						if(pTacMgr)
						{
							const STacticalInformation* pInfo = pTacMgr->GetByClass(className);
							if(pInfo)
							{
								CryFixedWStringT<256> dataText = CHUDUtils::LocalizeStringW("%1\n%2", pInfo->m_secondary, pInfo->m_tertiary);
								pCurrentContainer->SetMember("Data", dataText.c_str());
							}
						}

						pCurrentContainer->Invoke0("updateContent");
					}
					break;
				case eDBCT_GroupCharacters:
					{
						pCurrentContainer->SetMember("Data", pEntry->m_data.c_str());
						pCurrentContainer->Invoke1("loadVideo", pEntry->m_resource.c_str());
						pCurrentContainer->Invoke0("done");
					}
					break;
				case eDBCT_GroupEmails:
				case eDBCT_GroupAudio:
					{
						SFlashVarValue args[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0};

						uint run = 0;

						const uint numChildren = pEntry->m_children.size();
						for(uint i = 0; i<numChildren; ++i)
						{
							const SDatabaseEntry& child = pEntry->m_children[i];

							if (!CStoryInfoPopup::s_focusContentId.empty())
							{
								if (strcmp(CStoryInfoPopup::s_focusContentId.c_str(), child.m_id.c_str()) == 0)
								{
									iFocusContentAddedIndex = i;
								}
							}

							bool isDisabled = true;
							EMapPersistantStats mapStat = pMgr->GetMapStatFromType(child.m_type);
							if(mapStat!=EMPS_Invalid)
							{
								int iDatabaseStatValueFlags = pStats->GetStat(child.m_id.c_str(), mapStat);
								isDisabled = (iDatabaseStatValueFlags & eDatabaseStatValueFlag_Available)==0;
							}

							args[0] = i+1;
							args[1] = child.m_id.c_str();
							args[2] = child.m_type;
							args[3] = child.m_from.c_str();
							args[4] = child.m_header.c_str();
							args[5] = child.m_data.c_str();
							args[6] = CHUDUtils::LocalizeStringW(child.m_body.c_str());
							args[7] = child.m_resource.c_str();
							args[8] = isDisabled;
							pCurrentContainer->Invoke("addEmail", args, 9);
						}
						pCurrentContainer->Invoke0("done");
					}
					break;
				case eDBCT_GroupObjects:
					{
						pCurrentContainer->Invoke1("loadVideo", pEntry->m_resource.c_str());
						pCurrentContainer->Invoke0("done");
					}
					break;
				}
			}
		}
	}

	pPlayer->Advance(0.0f);

	if (iFocusContentAddedIndex != -1) // Want to focus on element
	{
		if (pCurrentContainer)
		{
			SFlashVarValue setFocusArgs[2] = {0, 0};
			setFocusArgs[0] = iFocusContentAddedIndex;
			setFocusArgs[1] = true;
			pCurrentContainer->Invoke("selectEntry", setFocusArgs, 2);
			pCurrentContainer->Invoke0("confirmAction");
		}
	}

	const bool showSubtitles = g_pGameCVars->hud_subtitles!=0;

	pPlayer->SetVariable("showSubtitle", SFlashVarValue(showSubtitles));

	CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashMenu();
	if(pFrontEnd)
	{
		pPlayer->Invoke1("ControlSchemeChanged", pFrontEnd->GetCurControlScheme());
	}
}



void CStoryInfoPopup::PreDelete()
{
	SAFE_DELETE(m_pSuppressInvalidFileAccesses);

	FE_FLASHOBJ_SAFERELEASE(m_pRoot);
	for(int i=0; i<eDBCT_NumDatabaseContentGroups; ++i)
	{
		FE_FLASHOBJ_SAFERELEASE(m_containers[i]);
	}

	const size_t num = m_playInfos.size();
	for(size_t i=0; i<num; ++i)
	{
		CPlayInfo* pInfo = m_playInfos[i];
		pInfo->Clear();
		SAFE_DELETE(pInfo);
	}
	m_playInfos.clear();

	m_button.ClearAsset();
	m_consoleBtnNavigate.ClearAsset();
	m_consoleBtnOpenClose.ClearAsset();
	m_consoleBtnScrollDown.ClearAsset();
	m_consoleBtnScrollUp.ClearAsset();
	m_consoleBtnBack.ClearAsset();
}



void CStoryInfoPopup::InitFromXml(const IItemParamsNode* pXMLParams)
{
	m_flashPath = pXMLParams->GetAttribute("flashPath");
}



bool CStoryInfoPopup::AddWarningPopUp()
{
	bool bSuccessful = false;

	CRY_ASSERT(m_pPlayer==NULL);
	if (m_pPlayer)
	{
		RemoveWarningPopUp();
	}

	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	if (pFlashFrontEnd)
	{
		if (pFlashFrontEnd->IsGameActive()) // Want to dynamically unload menu and reload on close
		{
			CStoryInfoPopup::s_bReloadMenuOnClose = true;
			pFlashFrontEnd->UnloadMenuOnDemand();
		}
	}

	m_pPlayer = CFlash::CreateSafeFlashPlayerInstance(GetFlashPath(), IFlashPlayer::eCat_Temp_TessHeavy);
	if(m_pPlayer)
	{
		m_pPlayer->ExtendCanvasToViewport(true);
		g_pGame->GetWarnings()->InitPopupFlashPlayerInstance(m_pPlayer);
		m_dirty |= eDF_Init;
		m_dirty &= ~eDF_Close;

		bSuccessful = true;
	}

	return bSuccessful;
}



void CStoryInfoPopup::RemoveWarningPopUp()
{
	CStoryInfoPopup::SetFocusContentId("");

	PreDelete();
	SAFE_RELEASE(m_pPlayer);

	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	if (pFlashFrontEnd)
	{
		if (!s_bOnCloseReturnToGame)
		{
			// Now that warning is closed, return back to menu if was dynamically unloaded
			if (CStoryInfoPopup::IsReloadMenuOnClose())
			{
				pFlashFrontEnd->LoadMenuOnDemand(CFlashFrontEnd::eFlM_IngameMenu);

				// Need to set story info menu back to previous tab + index selected
				CMenuScreen* pCurrentScreen = pFlashFrontEnd->GetCurrentMenuScreenPtr();
				CRY_ASSERT(pCurrentScreen);
				if (pCurrentScreen)
				{
					bool bCurrentScreenIsStoryInfoScreen = strcmp(pCurrentScreen->GetName(), "StoryStats") == 0;
					if (!bCurrentScreenIsStoryInfoScreen)
					{
						pFlashFrontEnd->ScreenForward("StoryStats");
						pCurrentScreen = pFlashFrontEnd->GetCurrentMenuScreenPtr();
						bCurrentScreenIsStoryInfoScreen = strcmp(pCurrentScreen->GetName(), "StoryStats") == 0;
					}

					CRY_ASSERT(bCurrentScreenIsStoryInfoScreen);
					if (bCurrentScreenIsStoryInfoScreen)
					{
						IFlashPlayer* pFlash = pFlashFrontEnd->GetFlash();
						CRY_ASSERT(pFlash);
						if (pFlash)
						{
							pFlash->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("ChangeStatsGroup"), s_iCurGroupIndex);
							pFlash->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("setScrollPos"), s_iCurScrollPos);
							pFlash->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("setMouseFocus"), s_iCurItemIndex);
						}
					}
				}

				CStoryInfoPopup::s_bReloadMenuOnClose = false;
			}
		}
		else
		{
			s_bOnCloseReturnToGame = false;
			pFlashFrontEnd->Schedule(eSchedule_Clear);
		}

		gEnv->pMusicSystem->Pause(false);
		gEnv->pMusicSystem->OverrideNativeBackgroundMusicPlayer(false);
	}
}



void CStoryInfoPopup::Update(float frameTime)
{
	if(m_dirty&eDF_Init)
	{
		Init(m_pPlayer);
	}

	if(m_dirty&eDF_Close)
	{
		Close();
		return;
	}


	const size_t num = m_playInfos.size();
	for(size_t i=0; i<num; ++i)
	{
#if defined(XENON) || defined(PS3) 
		if(m_playInfos[i]->GetState() != CPlayInfo::ePlayInfoState_Stopped)
#endif
		{
			m_playInfos[i]->Update(frameTime);
		}
	}

	m_dirty = eDF_None;

	if (m_pPlayer)
	{
		m_pPlayer->Advance(frameTime);
	}
}



void CStoryInfoPopup::OnCommand(const char* command, const char* param)
{
	CMinigameManager* pMinigameManager = g_pGame->GetFlashMenu()->GetMinigameManager();
	CRY_ASSERT(pMinigameManager);
	if (pMinigameManager->IsMinigameActive())
	{
		const bool bResult = pMinigameManager->OnCommand(command, param);
		if (bResult)
			return;
	}

	if(!m_pPlayer)
	{
		return;
	}

	if(stricmp("play_audio_register", command) == 0)
	{
		CDatabaseManager* pMgr = g_pGame->GetDatabaseManager();
		if(pMgr)
		{
			CryFixedStringT<128> temp(param);
			const size_t separatorPos = temp.find("|");
			if(separatorPos!=CryFixedStringT<128>::npos)
			{
				CryFixedStringT<128> contentId = temp.substr(0, separatorPos);
				CryFixedStringT<128> flashPath = temp.substr(separatorPos+1);

				const SDatabaseEntry* pEntry = pMgr->Get(contentId);
				if(pEntry)
				{
					CPlayInfo* pInfo = new CPlayInfo();
					pInfo->Init(contentId.c_str(), pEntry->m_resource.c_str(), m_pPlayer, flashPath.c_str());
					m_playInfos.push_back(pInfo);
				}
			}
		}
	}
	else if(stricmp("play_audio_start", command) == 0)
	{
		bool soundFound = false;

		const size_t num = m_playInfos.size();
		for(size_t i=0; i<num; ++i)
		{
			CPlayInfo* pInfo = m_playInfos[i];
			if(pInfo->IsEqual(param))
			{
				pInfo->Continue();
			}
			else if(pInfo->IsPlaying())
			{
				pInfo->Pause();
			}
		}

		if(!soundFound)
		{
		}
	}
	else if(stricmp("play_audio_stop", command) == 0)
	{
		const size_t num = m_playInfos.size();
		for(size_t i=0; i<num; ++i)
		{
			CPlayInfo* pInfo = m_playInfos[i];
			if(pInfo->IsEqual(param))
			{
				pInfo->Stop();
			}
		}
	}
	else if(stricmp("play_audio_pause", command) == 0)
	{
		const size_t num = m_playInfos.size();
		for(size_t i=0; i<num; ++i)
		{
			CPlayInfo* pInfo = m_playInfos[i];
			if(pInfo->IsEqual(param))
			{
				pInfo->Pause();
			}
		}
	}
	else if(stricmp("play_audio_scrap", command) == 0)
	{
		CryFixedStringT<128> temp(param);
		const size_t separatorPos = temp.find("|");
		if(separatorPos!=CryFixedStringT<128>::npos)
		{
			const char* contentId = temp.substr(0, separatorPos);
			const char* valstr = temp.substr(separatorPos+1);

			const float newPosition = (float)atof(valstr);

			const size_t num = m_playInfos.size();
			for(size_t i=0; i<num; ++i)
			{
				CPlayInfo* pInfo = m_playInfos[i];
				if(pInfo->IsEqual(contentId))
				{
					pInfo->Scrap(newPosition);
				}
			}
		}
	}
	else if(stricmp(command, "close")==0)
	{
		m_dirty |= eDF_Close;
	}
}



bool CStoryInfoPopup::OnInputEventUI(const SInputEvent &rInputEvent)
{
	CMinigameManager* pMinigameManager = g_pGame->GetFlashMenu()->GetMinigameManager();
	CRY_ASSERT(pMinigameManager);
	if (pMinigameManager->IsMinigameActive())
	{
		const bool bResult = pMinigameManager->OnInputEventUI(rInputEvent);
		if (bResult)
			return true;
	}

	return false;
}



bool CStoryInfoPopup::OnInputEvent(const SInputEvent &rInputEvent)
{
	CMinigameManager* pMinigameManager = g_pGame->GetFlashMenu()->GetMinigameManager();
	CRY_ASSERT(pMinigameManager);
	if (pMinigameManager->IsMinigameActive())
	{
		return false;
	}

	bool pressedBackConsole = rInputEvent.state==eIS_Pressed && ((rInputEvent.keyId==eKI_XI_B) || (rInputEvent.keyId==eKI_PS3_Circle));
	const bool forwardBackSwapped = (gEnv->pInput->GetPlatformFlags() & eIPF_SwapFrontEndForwardAndBack);
	if(forwardBackSwapped)
	{
		pressedBackConsole = rInputEvent.state==eIS_Pressed && ((rInputEvent.keyId==eKI_XI_A) || (rInputEvent.keyId==eKI_PS3_Cross));
	}

	if(pressedBackConsole)
	{
		Close();
		return true;
	}
	return false;
}



bool CStoryInfoPopup::OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent)
{
	CMinigameManager* pMinigameManager = g_pGame->GetFlashMenu()->GetMinigameManager();
	CRY_ASSERT(pMinigameManager);
	if (pMinigameManager->IsMinigameActive())
	{
		const bool bResult = pMinigameManager->OnAction(action, activationMode, value, inputEvent);
		if (bResult)
			return true;
	}

	const CGameActions& actions = g_pGame->Actions();

	bool bHandled = false;

	IFlashVariableObject* pCurrentContainer = m_containers[s_currentContentType];

	bool forwardBackSwapped = (gEnv->pInput->GetPlatformFlags() & eIPF_SwapFrontEndForwardAndBack);

	if(action == actions.menu_exit)
	{
		Close();
		bHandled = true;
	}
	if (action == actions.menu_scrollup || action == actions.menu_switchtab_left)
	{
		if(pCurrentContainer)
		{
			pCurrentContainer->Invoke0("scrollUp");
		}
		bHandled = true;
	}
	else if (action == actions.menu_scrolldown || action == actions.menu_switchtab_right)
	{
		if(pCurrentContainer)
		{
			pCurrentContainer->Invoke0("scrollDown");
		}
		bHandled = true;
	}
	else if (action == actions.menu_up)
	{
		if(pCurrentContainer)
		{
			pCurrentContainer->Invoke0("selectPrevious");
		}
		bHandled = true;
	}
	else if (action == actions.menu_down)
	{
		if(pCurrentContainer)
		{
			pCurrentContainer->Invoke0("selectNext");
		}
		bHandled = true;
	}
	else if (forwardBackSwapped && action == actions.menu_back)
	{
		if(pCurrentContainer)
		{
			pCurrentContainer->Invoke0("confirmAction");
		}
		bHandled = true;
	}
	else if (!forwardBackSwapped && (action == actions.menu_confirm))
	{
		if(pCurrentContainer)
		{
			pCurrentContainer->Invoke0("confirmAction");
		}
		bHandled = true;
	}

	return bHandled;
}



void CStoryInfoPopup::OnControlSchemeChanged(const EControlScheme curControlScheme)
{
	CMinigameManager* pMinigameManager = g_pGame->GetFlashMenu()->GetMinigameManager();
	CRY_ASSERT(pMinigameManager);
	if (pMinigameManager->IsMinigameActive())
	{
		pMinigameManager->OnControlSchemeChanged(curControlScheme);
	}

	if(m_pPlayer)
	{
		m_pPlayer->Invoke1("ControlSchemeChanged", curControlScheme);
	}

	if(!m_updateOnFirstControlSchemeSwitchDone)
	{
		InitControllerButtons();
		m_updateOnFirstControlSchemeSwitchDone = true;
	}

	m_button.UpdateVisibility();
}



void CStoryInfoPopup::InitControllerButtons()
{
	if(!m_pPlayer)
		return;

	m_button.SetAsset(m_pPlayer, ASSETNAME_BUTTON);
	m_button.SetMenuButton("back");
	m_button.UpdateVisibility();

	m_consoleBtnNavigate.SetAsset(m_pPlayer, "_root.POPUP_MC.consoleButtons.Button0.Icon");
	m_consoleBtnNavigate.SetMenuButton("dpad_vertical");
	m_consoleBtnOpenClose.SetAsset(m_pPlayer, "_root.POPUP_MC.consoleButtons.Button1.Icon");
	m_consoleBtnOpenClose.SetMenuButton("confirm");
	m_consoleBtnScrollDown.SetAsset(m_pPlayer, "_root.POPUP_MC.consoleButtons.Button2.Icon");
	m_consoleBtnScrollDown.SetActionButton("menu_switchtab_right", "menu");
	m_consoleBtnScrollUp.SetAsset(m_pPlayer, "_root.POPUP_MC.consoleButtons.Button3.Icon");
	m_consoleBtnScrollUp.SetActionButton("menu_switchtab_left", "menu");
	m_consoleBtnBack.SetAsset(m_pPlayer, "_root.POPUP_MC.consoleButtons.Button4.Icon");
	m_consoleBtnBack.SetMenuButton("back");
}



void CStoryInfoPopup::OnMinigameEvent(const EMinigameEvent event)
{
	if (event == eMinigameEvent_Won)
	{
		// Don't need to do anything extra, visibility is already turned off

		// Mark so nolonger encrypted
		CPersistantStats* pStats = g_pGame->GetPersistantStats();
		CRY_ASSERT(pStats != NULL);
		// Currently only support emails
		if (CStoryInfoPopup::s_currentContentType == eDBCT_GroupEmails)
		{
			const char* szCurrentContentId = s_currentContentId.c_str();
			int found = pStats->GetStat(szCurrentContentId, EMPS_SPEmailByName);
			found |= eDatabaseStatValueFlag_Decrypted;
			pStats->SetMapStat(EMPS_SPEmailByName, szCurrentContentId, found);
			CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
			if (pFlashFrontEnd)
			{
				IFlashPlayer* pMenuFlashPlayer = pFlashFrontEnd->GetFlash();
				if (pMenuFlashPlayer && pMenuFlashPlayer != CFlash::GetNullPlayer()) // In-game doesn't need to be refreshed since menu will be recreated
				{
					pStats->SendDatabaseStat(pMenuFlashPlayer, eDBCT_GroupEmails, EMPS_SPEmailByName); // Refreshes the menu screen
				}
			}

			m_pPlayer->SetVariable("DecryptionActive", SFlashVarValue(false)); // So can open using mouse again
		}
	}
	else if (event == eMinigameEvent_Lost)
	{
		m_dirty |= eDF_Close; // Keep failure screen on and close popup to avoid showing unencrypted content
	}
}



void CStoryInfoPopup::Close()
{
	CFrontEndAudio* pAudio = g_pGame->GetFlashFrontEnd()->GetAudio();
	if(pAudio)
	{
		pAudio->PlaySound(CFrontEndAudio::eFES_Cancel, true);
	}

	CMinigameManager* pMinigameManager = g_pGame->GetFlashMenu()->GetMinigameManager();
	CRY_ASSERT(pMinigameManager);
	if (pMinigameManager->IsMinigameActive())
	{
		pMinigameManager->UnloadMinigame();
	}

	CWarningsManager* pWarnings = g_pGame->GetWarnings();
	if( pWarnings )
	{
		pWarnings->RemoveCustomWarningPopUp(GetStoryInfoPopupName());
	}
}
