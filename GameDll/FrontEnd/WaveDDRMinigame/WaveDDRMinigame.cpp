#include "StdAfx.h"

#include "FrontEnd/WaveDDRMinigame/WaveDDRMinigame.h"
#include "FrontEnd/MinigameFramework/MinigameManager.h"
#include "FrontEnd/MinigameFramework/MinigameLoaderPopup.h"
#include "FrontEnd/WaveDDRMinigame/WaveDDRMinigameTypes.h"
#include "FrontEnd/DecryptionMinigame/DecryptionMinigameInputArea.h"
#include "IFlashPlayer.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "HUD/HUDUtils.h"
#include "GameActions.h"
#include "Item.h"
#include "GameXmlParamReader.h"
#include "HUD/HUDTypes.h"
#include "HUD/HUDEventWrapper.h"
#include "HUD/HUDAsset_CGF.h"
#include "HUD/HUDObjectManager.h"
#include "HUD/IHUDObject.h"
#include "HUD/HUDDefines.h"
#include "FrontEnd/FrontendUtils.h"
#include "HackingManager.h"
#include "Player.h"
#include "SPPerkDistribution.h"
#include "HUD/ScreenLayoutManager.h"
#include "Graphics/2DRenderUtils.h"
#include "Effects/GameEffects/ParameterGameEffect.h"

//////////////////////////////////////////////////////////////////////////

#define WAVEDDR_MINIGAME_DATAPATH "libs/ui/waveddr.xml"

#define CODESTART_1 L'1'
#define CODESTART_2 L'2'
#define CODESTART_3 L'3'
#define CODESTART_4 L'4'

//////////////////////////////////////////////////////////////////////////

bool CWaveDDRMinigame::SFlashLineData::Init(IFlashPlayer* pFlashPlayer, const char* szPath)
{
	IFlashVariableObject* pLinePoint = NULL;
	FE_FLASHVAROBJ_REG(pFlashPlayer, szPath, pLinePoint);
	m_pLinePoint = pLinePoint;

	UpdateLinePointPos();
	return true;
}

void CWaveDDRMinigame::SFlashLineData::Deinit()
{
	SAFE_RELEASE(m_pLinePoint);
}

//////////////////////////////////////////////////////////////////////////

CWaveDDRMinigame::CWaveDDRMinigame()
: CMinigame()
, m_pDerivedSettings(NULL)
, m_pSectionsRoot(NULL)
, m_pMoviePlayer(NULL)
, m_pWarningMC(NULL)
, m_pWorldDifficultySettings(NULL)
, m_fCurUpdateTime(0.0f)
, m_fCurLineUpdateTime(0.0f)
, m_fTotalRemainingTime(0.0f)
, m_fLineDrawStartTime(0.0f)
, m_fFailedLockOnStartTime(0.0f)
, m_fLockOnStartTime(0.0f)
, m_fxIdHackingLossImminent(InvalidForceFeedbackFxId)
, m_fxIdHackingFreqCurrentlyAligned(InvalidForceFeedbackFxId)
, m_fxIdHackingLockonFailed(InvalidForceFeedbackFxId)
, m_fxIdHackingLockonSucceeded(InvalidForceFeedbackFxId)
, m_iCurSection(-1)
, m_iNumSections(0)
, m_iLineDrawStage(0)
, m_linesState(eLinesState_None)
, m_bShowedLossImminentWarning(false)
, m_bWaveMovieShowing(false)
, m_bWaveSectionsUpdating(false)
, m_bHackingPerkActive(false)
, m_bHackingPerkMaximumMode(false)
{
}

CWaveDDRMinigame::~CWaveDDRMinigame()
{
	Deinit();
}

bool CWaveDDRMinigame::InitFlashResources(IFlashPlayer* pFlashPlayer)
{
	bool bResult = CMinigame::InitFlashResources(pFlashPlayer);
	if (bResult)
	{
		FE_FLASHVAROBJ_REG(pFlashPlayer, WAVEDDRMINIGAME_PATH_NO_POSTFIX, m_pRoot);
		FE_FLASHVAROBJ_REG(pFlashPlayer, WAVEDDRMINIGAME_PATH_SET("Sections"), m_pSectionsRoot);
		FE_FLASHVAROBJ_REG(pFlashPlayer, WAVEDDRMINIGAME_PATH_SET("WaveVideo"), m_pMoviePlayer);
		FE_FLASHVAROBJ_REG(pFlashPlayer, WAVEDDRMINIGAME_PATH_SET("WarningMC"), m_pWarningMC);
		m_pWarningMC->SetVisible(false);

		m_msgObjects.Init(pFlashPlayer, WAVEDDRMINIGAME_PATH_NO_POSTFIX);
		
		return true;
	}

	return false;
}

void CWaveDDRMinigame::Deinit()
{
	m_pDerivedSettings = NULL;
	CMinigame::Deinit();
}

bool CWaveDDRMinigame::InitSettings()
{
	m_pDerivedSettings = &CWaveDDRMinigameSettings::GetInstance();
	CRY_ASSERT(m_pDerivedSettings != NULL);
	const bool bResult = m_pDerivedSettings->InitFromXML(WAVEDDR_MINIGAME_DATAPATH);
	m_pSettings = m_pDerivedSettings;
	return bResult;
}

void CWaveDDRMinigame::DeinitSettings()
{
	CWaveDDRMinigameSettings::Destroy();
	m_pDerivedSettings = NULL;
	m_pSettings = NULL;
}

void CWaveDDRMinigame::DeinitFlashResources()
{	
	m_msgObjects.Clear();

	DeinitSectionFlashElements();

	FE_FLASHOBJ_SAFERELEASE(m_pSectionsRoot);
	FE_FLASHOBJ_SAFERELEASE(m_pMoviePlayer);
	FE_FLASHOBJ_SAFERELEASE(m_pWarningMC);
	
	CMinigame::DeinitFlashResources();
}

bool CWaveDDRMinigame::OnInputEvent(const SInputEvent &rInputEvent)
{
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	CRY_ASSERT(pFlashFrontEnd);

	const bool bMenuLoaded = pFlashFrontEnd->IsMenuLoaded();

	if(!gEnv->IsEditor() && 
		 (rInputEvent.state==eIS_Pressed) &&
		 (rInputEvent.keyId == eKI_XI_Start || rInputEvent.keyId == eKI_Escape || rInputEvent.keyId == eKI_PS3_Start))
	{
		if (bMenuLoaded)
		{
			const CFlashFrontEnd::EFlashMenus curMenu = pFlashFrontEnd->GetCurrentMenu();
			 if ((curMenu==CFlashFrontEnd::eFlM_IngameMenu || curMenu==CFlashFrontEnd::eFlM_SimplePause) && !g_pGame->IsPausedForControllerDisconnect())
			 {
				 const THUDWarningId  exceptions[] = { g_pGame->GetWarnings()->GetWarningId(CMinigameLoaderPopup::GetPopupName()) }; // Want minigame popup to stay active after clear
				 pFlashFrontEnd->ScheduleClearWithWarningExceptions(exceptions, (sizeof(exceptions) / sizeof(THUDWarningId)));
				 return true;
			 }
		}
		else // Pausing
		{
			pFlashFrontEnd->Initialize(CFlashFrontEnd::eFlM_SimplePause);
			return true;
		}
	}

	return false;
}

bool CWaveDDRMinigame::OnInputEventUI(const SInputEvent &rInputEvent)
{
	return false;
}

bool CWaveDDRMinigame::OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent)
{
	const CGameActions& actions = g_pGame->Actions();
	IForceFeedbackSystem* pForceFeedback = g_pGame->GetIGameFramework()->GetIForceFeedbackSystem();
	CRY_ASSERT(pForceFeedback != NULL);

	if (m_gameState == eMinigameState_Playing)
	{
		if (m_iCurSection >= 0 && m_iCurSection < m_iNumSections)
		{
			SWaveDDRMinigameSectionData& sectionData = m_sectionsFlashData[m_iCurSection];
			const ESectionState sectionState = sectionData.m_sectionState;
			const TProgressiveSettingsData& curMainProgressiveSettings = *m_pSettings->GetCurrentMainProgressiveSettings();

			if (sectionState == eSectionState_Interacting)
			{
				if (action == actions.minigame_waveddr_lockon || action == actions.visor_hacking)
				{
					IFlashVariableObject* pNanobox = sectionData.m_pNanobox;
					CRY_ASSERT(pNanobox);

					SFlashDisplayInfo info;
					pNanobox->GetDisplayInfo(info);
					const float fNanoboxPosY = info.GetY();
					const float fNanoboxPosX = info.GetX();

					// Nanobox pos is centered so need to take half height
					SFlashVarValue nanoboxHeight(0);
					pNanobox->GetMember("_height", nanoboxHeight);
					const float fNanoboxHeight = (float)nanoboxHeight.GetDouble();
					const float fNanoboxHalfHeight = fNanoboxHeight / 2.0f;
					const float fNanoboxPosYStart = fNanoboxPosY - fNanoboxHalfHeight;
					const float fNanoboxPosYEnd = fNanoboxPosY + fNanoboxHalfHeight;

					SFlashVarValue targetHeight(0);
					IFlashVariableObject* pTarget = sectionData.m_pTarget;
					CRY_ASSERT(pTarget);
					pTarget->GetMember("_height", targetHeight);
					const float fTargetHeight = (float)targetHeight.GetDouble();

					info.Clear();
					sectionData.m_pTarget->GetDisplayInfo(info);

					// Check if timed it correctly
					const float fTargetYPos = info.GetY();
					const float fTargetHighestPos = fTargetYPos + fTargetHeight;
					if ( (fNanoboxPosYStart >= fTargetYPos && fNanoboxPosYStart <= fTargetHighestPos) ||
						   (fNanoboxPosYEnd >= fTargetYPos && fNanoboxPosYEnd <= fTargetHighestPos) )
					{
						sectionData.m_sectionState = eSectionState_LockingOn;
						SetTarget(m_iCurSection + 1, "setTargetPosition", curMainProgressiveSettings[eWaveDDRMinigame_MainProgressiveSetting_LockOnSucceedDelay].m_value);

						// Setup input area
						char tempStr[MINIGAME_PROGRESSIVE_IDSTR_SIZE] = "";
						itoa(m_iCurSection, tempStr, 10);

						CProgressiveSettingsCollectionEntry* pEntry = m_pDerivedSettings->m_waveSectionsActiveProgressiveData.GetEntryCollectionById(tempStr);
						if (pEntry)
						{
							m_fLockOnStartTime = m_fCurUpdateTime;
						}

						m_pRoot->Invoke0("OnLockOn");
						CAudioSignalPlayer::JustPlay("HUD_Hacking_LockOnSuccess");
						pForceFeedback->PlayForceFeedbackEffect(m_fxIdHackingLockonSucceeded, SForceFeedbackRuntimeParams(1.0f, 0.0f));
					}
					else
					{
						// Apply fail penalty time
						m_fTotalRemainingTime -= curMainProgressiveSettings[eWaveDDRMinigame_MainProgressiveSetting_LockOnFailPenaltyTime].m_value;
						m_fTotalRemainingTime -= m_pWorldDifficultySettings->m_finalSettingsData[eWaveDDRMinigame_MainProgressiveSetting_LockOnFailPenaltyTime].m_value; // Add world difficulty modifier

						sectionData.m_sectionState = eSectionState_FailedLockingOn;
						m_pRoot->Invoke0("OnFailedLockOn");
						m_fFailedLockOnStartTime = m_fCurUpdateTime;
						CAudioSignalPlayer::JustPlay("HUD_Hacking_LockOnFail");
						pForceFeedback->PlayForceFeedbackEffect(m_fxIdHackingLockonFailed, SForceFeedbackRuntimeParams(1.0f, 0.0f));
					}
				}
			}
		}
		
		if (action == actions.minigame_ingame_quit)
		{
			SetMainState(eMinigameState_Lost);
		}
	}

	return false;
}

void CWaveDDRMinigame::OnControlSchemeChanged(const EControlScheme controlScheme)
{
	SetHelperMsg(m_msg.c_str());
	
	if (m_iCurSection >= 0 && m_iCurSection < m_iNumSections)
	{
		SWaveDDRMinigameSectionData& sectionData = m_sectionsFlashData[m_iCurSection];
		const ESectionState sectionState = sectionData.m_sectionState;
	}

	CMinigame::OnControlSchemeChanged(controlScheme);
}

bool CWaveDDRMinigame::OnCommand(const char* command, const char* param)
{
	if (stricmp(command, "mg_sectioncomplete")==0)
	{
		CompleteCurrentSection();

		return true;
	}
	else if (stricmp(command, "mg_sectionfailed")==0)
	{
		if (m_iCurSection >= 0 && m_iCurSection < m_iNumSections)
		{
			SWaveDDRMinigameSectionData& curSectionFlashData = m_sectionsFlashData[m_iCurSection];
			curSectionFlashData.m_sectionState = eSectionState_Interacting;
		}
	}
	else if (stricmp(command, "waveddr_targethit") == 0)
	{
		// Stop constant force feedback response (Failure / success fx get played after this function call)
		if (m_fxIdHackingFreqCurrentlyAligned != InvalidForceFeedbackFxId)
		{
			IForceFeedbackSystem* pForceFeedback = g_pGame->GetIGameFramework()->GetIForceFeedbackSystem();
			CRY_ASSERT(pForceFeedback != NULL);
			pForceFeedback->StopForceFeedbackEffect(m_fxIdHackingFreqCurrentlyAligned);
			pForceFeedback->PlayForceFeedbackEffect(m_fxIdHackingFreqCurrentlyAligned, SForceFeedbackRuntimeParams(1.0f, 0.0f));
		}
	}

	return CMinigame::OnCommand(command, param);
}

void CWaveDDRMinigame::Update(const float fFrameTime)
{
	if (IsPaused())
	{
		return;
	}

	if (m_gameState == eMinigameState_Playing)
	{
		const TProgressiveSettingsData& curMainProgressiveSettings = *m_pSettings->GetCurrentMainProgressiveSettings();

		float fCurTime = m_fCurUpdateTime + fFrameTime;

		// Start playing wave moving after delay (Need delay due to actual rendering a couple frames late
		if (!m_bWaveMovieShowing)
		{
			if (fCurTime >= m_pDerivedSettings->m_generalSettings.m_fWaveMovieStartDelay)
			{
				m_bWaveMovieShowing = true;

				const SWaveDDRMinigameProgressiveSettingsCollectionEntry* pCollectionEntry = static_cast<const SWaveDDRMinigameProgressiveSettingsCollectionEntry*>(m_pDerivedSettings->GetCurrentMainProgressiveCollectionEntry());
				CRY_ASSERT(pCollectionEntry != NULL);
				if (pCollectionEntry)
				{
					CryFixedStringT<128> movieName = "/Videos/HackingChallenge/";

					CHackingManager* pHackingManager = g_pGame->GetHackingManager();
					CRY_ASSERT(pHackingManager);
					if (pHackingManager->IsCurrentHackingTypeAlien()) // Adding alien_ to take the alien movie
					{
						movieName += "alien_";
					}

					movieName += pCollectionEntry->m_movieName.c_str();

					movieName += ".usm";
					m_pMoviePlayer->SetMember("MoviePath", SFlashVarValue(movieName.c_str()));
					m_pMoviePlayer->Invoke0("PlayMovie");
				}
			}
		}

		if (!m_bWaveSectionsUpdating)
		{
			if (fCurTime >= m_pDerivedSettings->m_generalSettings.m_fWaveSectionsUpdateDelay)
			{
				m_bWaveSectionsUpdating = true;
				fCurTime = fFrameTime; // Reset it
			}
			else
			{
				UpdateLineDrawing(fFrameTime); // Line drawing normally happens after section update, but needs to happen if that doenst happen

				m_fCurUpdateTime = fCurTime;
				return;
			}
		}

		// Add update adjustment to account for actual playback being slightly slower than it should be for some reason
		const float fWaveSectionsUpdateAdjustment = m_pDerivedSettings->m_generalSettings.m_fWaveSectionsUpdateAdjustment;
		fCurTime += fWaveSectionsUpdateAdjustment;

		m_pSettings->Update(fFrameTime + fWaveSectionsUpdateAdjustment);

		m_fCurUpdateTime = fCurTime;

		const CWaveDDRMinigameSectionProgressiveSettings& waveSectionsActiveProgressiveData = m_pDerivedSettings->m_waveSectionsActiveProgressiveData;

		if (m_iCurSection >= 0 && m_iCurSection < m_iNumSections)
		{
			SWaveDDRMinigameSectionData& curSectionFlashData = m_sectionsFlashData[m_iCurSection];
			const ESectionState	sectionState = curSectionFlashData.m_sectionState;

			if (sectionState == eSectionState_FailedLockingOn)
			{
				const float fLockOnFailBlockTime = curMainProgressiveSettings[eWaveDDRMinigame_MainProgressiveSetting_LockOnFailBlockTime].m_value;
				if (fCurTime - m_fFailedLockOnStartTime >= fLockOnFailBlockTime)
				{
					curSectionFlashData.m_sectionState = eSectionState_Interacting;
				}
			}
			else if (sectionState == eSectionState_LockingOn)
			{
				const float fLockOnSucceedDelay = curMainProgressiveSettings[eWaveDDRMinigame_MainProgressiveSetting_LockOnSucceedDelay].m_value;
				if (fCurTime - m_fLockOnStartTime >= fLockOnSucceedDelay)
				{
					CompleteCurrentSection();
				}
			}
		}

		// Update section elements, section data was just updated
		char tempStr[MINIGAME_PROGRESSIVE_IDSTR_SIZE] = "";
		const int iNumSections = (int)m_sectionsFlashData.size();

		if (iNumSections > 0)
		{
			for (int i = 0; i < iNumSections; i++)
			{
				SWaveDDRMinigameSectionData& sectionFlashData = m_sectionsFlashData[i];
				CRY_ASSERT(sectionFlashData.m_pSectionRoot != NULL);
				CRY_ASSERT(sectionFlashData.m_pTarget != NULL);

				// Get corresponding data
				itoa(i, tempStr, 10);

				const CProgressiveSettingsCollectionEntry* pSectionEntry = waveSectionsActiveProgressiveData.GetEntryCollectionById(tempStr);
				if (pSectionEntry)
				{
					// Calculate pos Y for the target area
					SFlashVarValue sectionHeightVal(0);
					sectionFlashData.m_pSectionRoot->GetMember("_height", sectionHeightVal);
					const float fSectionHeight = (float)sectionHeightVal.GetDouble();

					const float fTargetSize = pSectionEntry->m_finalSettingsData[eWaveDDRMinigame_eSectionProgressiveSetting_TargetSize].m_value;
					const float fPosYPercent = pSectionEntry->m_finalSettingsData[eWaveDDRMinigame_eSectionProgressiveSetting_TargetAreaPosYPercent].m_value;

					const float fTargetPosY = (fSectionHeight - fTargetSize)*(fPosYPercent / 100.0f);

					// Update size
					sectionFlashData.m_pTarget->SetMember("_height", SFlashVarValue(fTargetSize));

					// Update pos of target
					SFlashDisplayInfo displayInfo;
					displayInfo.SetY(fTargetPosY);
					sectionFlashData.m_pTarget->SetDisplayInfo(displayInfo);

					// Update pos of nanobox
					SFlashVarValue nanoboxHeight(0);
					sectionFlashData.m_pNanobox->GetMember("_height", nanoboxHeight);
					const float fNanoboxHeight = (float)nanoboxHeight.GetDouble();

					if (m_iGameStage == eWaveDDRMinigameStage_Interacting && sectionFlashData.m_sectionState == eSectionState_Interacting) // Nanobox follows defined path
					{
						const float fNanoboxPosYPercent = pSectionEntry->m_finalSettingsData[eWaveDDRMinigame_eSectionProgressiveSetting_NanoBoxPosYPercent].m_value;
						const float fNanoboxSizeOffset = fNanoboxHeight / 2.0f; // Nanobox origin is from center point
						const float fNewNanoboxPosY = CLAMP((fSectionHeight * fNanoboxPosYPercent / 100.0f), fNanoboxSizeOffset, fSectionHeight - fNanoboxSizeOffset);
						displayInfo.Clear();
						displayInfo.SetY(fNewNanoboxPosY);
						sectionFlashData.m_pNanobox->SetDisplayInfo(displayInfo);
						sectionFlashData.m_nanoBoxPos.y = fNewNanoboxPosY;
					}
					else if (m_iGameStage == eWaveDDRMinigameStage_AnalysisAutoComplete && sectionFlashData.m_sectionState == eSectionState_Interacting) // Autocompleted sections have nanoboxes interpolating to completed position
					{
						float fStagePercentComplete = 1.0f;
						const float fEndStageTime = m_pDerivedSettings->m_generalSettings.m_fAnalysisAutoCompleteTime;
						if (fEndStageTime > 0.0f)
						{
							fStagePercentComplete = CLAMP((fCurTime / fEndStageTime), 0.0f, 1.0f);
						}

						SFlashVarValue targetHeight(0);
						sectionFlashData.m_pTarget->GetMember("_height", targetHeight);
						const float fTargetHeight = (float)targetHeight.GetDouble();
						const float fNanoboxTargetPosY = fTargetPosY + ((fTargetHeight - fNanoboxHeight) / 2.0f); // Center it

						const float fBlendedYPos = LERP(sectionFlashData.m_fOrigNanoboxPosY, fNanoboxTargetPosY, fStagePercentComplete);
						displayInfo.Clear();
						displayInfo.SetY(fBlendedYPos);
						sectionFlashData.m_nanoBoxPos.y = fBlendedYPos;
						sectionFlashData.m_pNanobox->SetDisplayInfo(displayInfo);							
					}
				}
				else
				{
					GameWarning("CWaveDDRMinigame::Update: Failed to find section settings data for: %s", tempStr);
				}
			}

			switch (m_iGameStage)
			{
			case eWaveDDRMinigameStage_AnalysisEntry:
				{
					if (fCurTime > m_pDerivedSettings->m_generalSettings.m_fAnalysisEntryTime)
					{
						SetGameStage(eWaveDDRMinigameStage_AnalysisEntryWait);
					}
				}
				break;
			case eWaveDDRMinigameStage_AnalysisEntryWait:
				{
					if (fCurTime > m_pDerivedSettings->m_generalSettings.m_fAnalysisEntryWaitTime)
					{
						SetGameStage(eWaveDDRMinigameStage_AnalysisAutoComplete);
					}
				}
				break;
			case eWaveDDRMinigameStage_AnalysisAutoComplete:
				{
					if (fCurTime > m_pDerivedSettings->m_generalSettings.m_fAnalysisAutoCompleteTime)
					{
						SetGameStage(eWaveDDRMinigameStage_AnalysisAutoCompleteWait);
					}
				}
				break;
			case eWaveDDRMinigameStage_AnalysisAutoCompleteWait:
				{
					if (fCurTime > m_pDerivedSettings->m_generalSettings.m_fAnalysisAutoCompleteWaitTime)
					{
						SetGameStage(eWaveDDRMinigameStage_Interacting);
					}
				}
				break;
			case eWaveDDRMinigameStage_Interacting:
				{
					// Update section timer
					const float fCurRemainingTime = m_fTotalRemainingTime - fFrameTime;
					const float fTotalTime = curMainProgressiveSettings[eWaveDDRMinigame_MainProgressiveSetting_InitialTime].m_value + m_pWorldDifficultySettings->m_finalSettingsData[eWaveDDRMinigame_MainProgressiveSetting_InitialTime].m_value;

					// Prevent time running when between sections
					if (m_iCurSection >= 0 && m_iCurSection < m_iNumSections)
					{
						if (m_sectionsFlashData[m_iCurSection].m_sectionState == eSectionState_Interacting)
						{
							float fRemainingTimePercent = 0.0f;
							if (fTotalTime > 0.0f)
							{
								fRemainingTimePercent = 1.0f - CLAMP((fCurRemainingTime / fTotalTime), 0.0f, 1.0f);
							}
							m_pRoot->Invoke1("setRemainingTimePercent", SFlashVarValue(fRemainingTimePercent * 100.0f));

							if (fCurRemainingTime <= 0.0f)
							{
								SetMainState(eMinigameState_Lost);
								return;
							}
							else
							{
								CWaveDDRMinigameSettings::SGeneralSettings& generalSettings = m_pDerivedSettings->m_generalSettings;
								if (fCurRemainingTime < generalSettings.m_fWarningLossImminentTime && !m_bShowedLossImminentWarning) // Show a loss warning before it happens
								{
									m_bShowedLossImminentWarning = true;
									CAudioSignalPlayer::JustPlay("HUD_Hacking_AlmostFail");
									m_pWarningMC->SetVisible(true);
									m_pRoot->Invoke1("startFlickering", SFlashVarValue(fCurRemainingTime));

									// Start loss imminent force feedback response
									if (m_fxIdHackingLossImminent != InvalidForceFeedbackFxId)
									{
										IForceFeedbackSystem* pForceFeedback = g_pGame->GetIGameFramework()->GetIForceFeedbackSystem();
										CRY_ASSERT(pForceFeedback != NULL);
										pForceFeedback->PlayForceFeedbackEffect(m_fxIdHackingLossImminent, SForceFeedbackRuntimeParams(1.0f, 0.0f));
									}
								}

								m_fTotalRemainingTime = fCurRemainingTime;
							}
						}
					}
				}
				break;
			}

			UpdateLineDrawing(fFrameTime); // Ok to update lines now that positions have been updated

			/* Finish debug draw to check accuracy
#ifndef _RELEASE
			if (g_pGame->GetHUD()->GetCVars()->hud_hackingchallenge_debugdraw == 1)
			{
				IRenderAuxGeom* pRenderAuxGeom = gEnv->pRenderer->GetIRenderAuxGeom();
				float x1, float x2, float y1, float y2, const ColorB &col = ColorB(0, 0, 0), float thickness = 1.0f;
				m_pRAG->DrawLine(Vec3(x1,y1,0), col, Vec3(x2, y2, 0), col, thickness);

				if (m_iCurSection >= 0 && m_iCurSection < m_iNumSections)
				{
					SWaveDDRMinigameSectionData& curSectionFlashData = m_sectionsFlashData[m_iCurSection];
					const ESectionState	sectionState = curSectionFlashData.m_sectionState;

					IFlashVariableObject* pNanobox = curSectionFlashData.m_pNanobox;
					CRY_ASSERT(pNanobox);

					SFlashDisplayInfo info;
					pNanobox->GetDisplayInfo(info);
					const float fNanoboxPosY = info.GetY();
					const float fNanoboxPosX = info.GetX();

					SFlashVarValue targetHeight(0);
					IFlashVariableObject* pTarget = curSectionFlashData.m_pTarget;
					CRY_ASSERT(pTarget);
					pTarget->GetMember("_height", targetHeight);
					const float fTargetHeight = (float)targetHeight.GetDouble();

					info.Clear();
					curSectionFlashData.m_pTarget->GetDisplayInfo(info);

					// Check if timed it correctly
					const float fTargetYPos = info.GetY();
					const float fTargetHighestPos = fTargetYPos + fTargetHeight;
					if (fNanoboxPosY >= fTargetYPos && fNanoboxPosY <= fTargetHighestPos)
					{
					}
				}
			}
#endif	
			*/
		}
	}
}

void CWaveDDRMinigame::Draw()
{
	// Due to using nanovision, need to darken screen to make it more readable
	CHUD* pHud = g_pGame->GetHUD();
	if(pHud)
	{
		C2DRenderUtils* pRenderUtils = pHud->Get2DRenderUtils();
		ScreenLayoutManager* pLayoutManager = pHud->GetLayoutManager();
		if(pRenderUtils != NULL && pLayoutManager != NULL)
		{
			pRenderUtils->PreRender();
			ScreenLayoutStates previous = pLayoutManager->GetState();
			pLayoutManager->SetState(eSLO_FullScreen);

			const Vec4& vBackgroundColor = m_pDerivedSettings->m_generalSettings.m_vBackgroundColor;
			const float fRenderWidth = (float)gEnv->pRenderer->GetWidth();
			const float fRenderHeight = (float)gEnv->pRenderer->GetHeight();

			pRenderUtils->DrawQuad(0.0f, 0.0f, fRenderWidth, fRenderHeight, ColorF(vBackgroundColor.x, vBackgroundColor.y, vBackgroundColor.z, vBackgroundColor.w));
			pLayoutManager->SetState(previous);
			pRenderUtils->PostRender();
		}
	}
}

bool CWaveDDRMinigame::SetMainState(const EMinigameState state)
{
	if (state != m_gameState)
	{
		switch (state)
		{
		case eMinigameState_None:
			{
				EnableScreenEffects(false);
				DeinitSectionFlashElements();
				m_fCurUpdateTime = 0.0f;
				m_fTotalRemainingTime = 0.0f;
				m_bShowedLossImminentWarning = false;
				if (m_pWarningMC)
				{
					m_pWarningMC->SetVisible(false);
				}
				m_iCurSection = -1;
				m_pDerivedSettings->m_waveSectionsActiveProgressiveData.ClearDataEntries();
				m_fLineDrawStartTime = 0.0f;
				m_iLineDrawStage = 0;
				m_linesState = eLinesState_None;
				m_fCurLineUpdateTime = 0.0f;
				m_bWaveMovieShowing = false;
				m_bWaveSectionsUpdating = false;
				m_fLockOnStartTime = 0.0f;
				m_fFailedLockOnStartTime = 0.0f;
				if (m_pRoot)
				{
					m_pRoot->Invoke0("stopFlickering");
				}

				IForceFeedbackSystem* pForceFeedback = g_pGame->GetIGameFramework()->GetIForceFeedbackSystem();
				CRY_ASSERT(pForceFeedback != NULL);
				pForceFeedback->StopForceFeedbackEffect(m_fxIdHackingLossImminent);
				pForceFeedback->StopForceFeedbackEffect(m_fxIdHackingFreqCurrentlyAligned);
				pForceFeedback->StopForceFeedbackEffect(m_fxIdHackingLockonFailed);
				pForceFeedback->StopForceFeedbackEffect(m_fxIdHackingLockonSucceeded);
			}
			break;
		case eMinigameState_Loading:
			{
				EnableScreenEffects(true);
				bool bResult = InitForceFeedbackFx();
				if (!bResult)
				{
					GameWarning("CWaveDDRMinigame::SetMainState: Failed to init force feedback fx");
				}

				SetHelperMsg("");

				// Set encryption level data
				const CHackingManager* pHackingManager = g_pGame->GetHackingManager();
				if (pHackingManager)
				{
					if (pHackingManager->IsCurrentlyHacking())
					{
						const CHackingManager::SHackingData* pHackingData = pHackingManager->GetEntityHackingData(pHackingManager->GetCurrentHackableEntity());
						if (pHackingData)
						{
							const string encryptionLevelStr = pHackingManager->GetEncryptionStringFromlevel(pHackingData->m_encryptionLevel);
							m_pRoot->Invoke1("setEncryptionLevel", SFlashVarValue(encryptionLevelStr.c_str()));
						}
					}
				}
			}
			break;
		case eMinigameState_Playing:
			{
				const TProgressiveSettingsData& curMainProgressiveSettings = *m_pSettings->GetCurrentMainProgressiveSettings();

				m_fTotalRemainingTime = curMainProgressiveSettings[eWaveDDRMinigame_MainProgressiveSetting_InitialTime].m_value + m_pWorldDifficultySettings->m_finalSettingsData[eWaveDDRMinigame_MainProgressiveSetting_InitialTime].m_value;

				// Get section + auto complete data
				const SWaveDDRMinigameProgressiveSettingsCollectionEntry* pCollectionEntry = static_cast<const SWaveDDRMinigameProgressiveSettingsCollectionEntry*>(m_pDerivedSettings->GetCurrentMainProgressiveCollectionEntry());
				CRY_ASSERT(pCollectionEntry != NULL);
				if (pCollectionEntry)
				{
					CWaveDDRMinigameSectionProgressiveSettings& waveSectionsActiveProgressiveData = m_pDerivedSettings->m_waveSectionsActiveProgressiveData;

					const TSectionLayout&	sectionLayout = pCollectionEntry->m_sectionLayout;
					const size_t numSections = sectionLayout.size();
					char tempStr[MINIGAME_PROGRESSIVE_IDSTR_SIZE] = "";
					CryFixedStringT<64> formatStr;

					// Set right layout in flash
					m_pRoot->Invoke1("setNumSections", SFlashVarValue((int)numSections));
					//formatStr.Format("%dSections", numSections);
					//m_pSectionsRoot->GotoAndStop(formatStr.c_str());
					m_pFlashPlayer->Advance(0.0f); // Force objects to be loaded
						
					SetMachineLearningData();

					// Setup the data settings + flash object for section
					SFlashDisplayInfo info;
					for (size_t i = 0; i < numSections; i++)
					{
						const TMinigameProgressiveIdStr& sectionTypeStr = sectionLayout[i];
						CProgressiveSettingsCollectionEntry* pEntry = waveSectionsActiveProgressiveData.AddEntryCollectionFromTemplate(sectionTypeStr.c_str(), itoa(i, tempStr, 10));
						if (pEntry)
						{
							pEntry->SetActive(true); // Want every section data being updated at same time unlike main stats

							SWaveDDRMinigameSectionData sectionFlashData;

							IFlashVariableObject* pSectionRoot = NULL;
							formatStr.Format("%s.Sections.Section%d", WAVEDDRMINIGAME_PATH_NO_POSTFIX, i);
							FE_FLASHVAROBJ_REG(m_pFlashPlayer, formatStr.c_str(), pSectionRoot);
							sectionFlashData.m_pSectionRoot = pSectionRoot;

							info.Clear();
							pSectionRoot->GetDisplayInfo(info);
							sectionFlashData.m_rootPos.x = info.GetX();
							sectionFlashData.m_rootPos.y = info.GetY();

							IFlashVariableObject* pSectionTarget = NULL;
							formatStr.Format("%s.Sections.Section%d.Target", WAVEDDRMINIGAME_PATH_NO_POSTFIX, i);
							FE_FLASHVAROBJ_REG(m_pFlashPlayer, formatStr.c_str(), pSectionTarget);
							sectionFlashData.m_pTarget = pSectionTarget;

							SFlashVarValue targetWidth(0);
							pSectionTarget->GetMember("_width", targetWidth);
							const float fTargetWidth = (float)targetWidth.GetDouble();
							sectionFlashData.m_fOrigTargetWidth = fTargetWidth;

							IFlashVariableObject* pNanobox = NULL;
							formatStr.Format("%s.Sections.Section%d.Nanobox", WAVEDDRMINIGAME_PATH_NO_POSTFIX, i);
							FE_FLASHVAROBJ_REG(m_pFlashPlayer, formatStr.c_str(), pNanobox);
							sectionFlashData.m_pNanobox = pNanobox;

							// Remember orig nanobox pos y
							info.Clear();
							pNanobox->GetDisplayInfo(info);
							const float fOrigNanoboxPosY = info.GetY();
							sectionFlashData.m_fOrigNanoboxPosY = fOrigNanoboxPosY;
							sectionFlashData.m_nanoBoxPos.y = fOrigNanoboxPosY;
							sectionFlashData.m_nanoBoxPos.x = info.GetX();

							formatStr.Format("%s.Sections.LinePoint%d_Left", WAVEDDRMINIGAME_PATH_NO_POSTFIX, i);
							sectionFlashData.m_linePointLeft.Init(m_pFlashPlayer, formatStr);

							formatStr.Format("%s.Sections.LinePoint%d_Right", WAVEDDRMINIGAME_PATH_NO_POSTFIX, i);
							sectionFlashData.m_linePointRight.Init(m_pFlashPlayer, formatStr);

							m_sectionsFlashData.push_back(sectionFlashData);
						}
					}
					m_iNumSections = (int)numSections;

					UpdateLines(true); // Ensure lines drawn initially

					SetGameStage(eWaveDDRMinigameStage_AnalysisEntry);
				}
			}
			break;
		}

		return CMinigame::SetMainState(state);
	}

	return false;
}

void CWaveDDRMinigame::SetGameStage(const int iStage)
{
	CMinigame::SetGameStage(iStage);

	switch (iStage)
	{
	case eWaveDDRMinigameStage_AnalysisEntry:
		{
			m_pRoot->Invoke0("startAnalysis");

			m_linesState = eLinesState_Showing;
		}
		break;
	case eWaveDDRMinigameStage_AnalysisEntryWait:
		{
			m_fCurUpdateTime = 0.0f;
		}
		break;
	case eWaveDDRMinigameStage_AnalysisAutoComplete:
		{
			bool bHasAutoCompleteSections = false;

			const SWaveDDRMinigameProgressiveSettingsCollectionEntry* pCollectionEntry = static_cast<const SWaveDDRMinigameProgressiveSettingsCollectionEntry*>(m_pDerivedSettings->GetCurrentMainProgressiveCollectionEntry());
			CRY_ASSERT(pCollectionEntry != NULL);
			if (pCollectionEntry)
			{
				// Setup auto complete sections
				TAutoCompleteOrder autoCompleteOrder = pCollectionEntry->m_autoCompleteOrder;
				const size_t numAutoCompletedSections = autoCompleteOrder.size();
				CRY_ASSERT(((int)autoCompleteOrder.size()) < m_iNumSections);
				for (size_t i = 0; i < numAutoCompletedSections; i++)
				{
					const int iSectionNum = autoCompleteOrder[i];
					CRY_ASSERT(iSectionNum >= 0 && iSectionNum < m_iNumSections);
					if (iSectionNum >= 0 && iSectionNum < m_iNumSections)
					{
						m_sectionsFlashData[iSectionNum].m_sectionState = eSectionState_Interacting;
						m_pRoot->Invoke1("analyzeSection", SFlashVarValue(iSectionNum));
						bHasAutoCompleteSections = true;
					}
				}

				TPlayOrder playOrder = pCollectionEntry->m_playOrder;

				// Apply perk + perk progress to remaining sections
				const TProgressiveSettingsData& curMainProgressiveSettings = *m_pSettings->GetCurrentMainProgressiveSettings();
				float fPercentAutoCompletable = curMainProgressiveSettings[eWaveDDRMinigame_MainProgressiveSetting_PercentAutoCompletableBase].m_value;
				fPercentAutoCompletable += m_pWorldDifficultySettings->m_finalSettingsData[eWaveDDRMinigame_MainProgressiveSetting_PercentAutoCompletableBase].m_value; // Add world difficulty modifier

				if (m_bHackingPerkActive)
				{
					if (m_bHackingPerkMaximumMode)
					{
						fPercentAutoCompletable += curMainProgressiveSettings[eWaveDDRMinigame_MainProgressiveSetting_PercentAutoCompletablePerkMaxMode].m_value;
					}
					else
					{
						fPercentAutoCompletable += curMainProgressiveSettings[eWaveDDRMinigame_MainProgressiveSetting_PercentAutoCompletablePerkOnly].m_value;
					}
				}

				CLAMP(fPercentAutoCompletable, 0.0f, 1.0f);

				int iNumRemainingSections = (int)playOrder.size();
				if (iNumRemainingSections > 0)
				{
					const int iNumRemainingSectionsToAutoComplete = (int)(iNumRemainingSections*fPercentAutoCompletable); // Rounds down

					for (int i = 0; i < iNumRemainingSectionsToAutoComplete; i++)
					{
						const int iSectionNum = playOrder.front();
						playOrder.pop_front();
						CRY_ASSERT(iSectionNum >= 0 && iSectionNum < m_iNumSections);
						if (iSectionNum >= 0 && iSectionNum < m_iNumSections)
						{
							m_sectionsFlashData[iSectionNum].m_sectionState = eSectionState_Interacting;
							m_pRoot->Invoke1("analyzeSection", SFlashVarValue(iSectionNum));
							autoCompleteOrder.push_back(iSectionNum);
							bHasAutoCompleteSections = true;
						}
					}

					iNumRemainingSections = (int)playOrder.size();
				}

				m_autoCompleteOrder = autoCompleteOrder;

				// Setup play order
				m_playOrder = playOrder;
				m_fCurUpdateTime = 0.0f;
				TPlayOrder::const_iterator playOrderIter = playOrder.begin();
				const TPlayOrder::const_iterator playOrderIterEnd = playOrder.end();
				while (playOrderIter != playOrderIterEnd)
				{
					m_pRoot->Invoke1("addPlayOrderSection", SFlashVarValue(*playOrderIter));
					++playOrderIter;
				}

				/*
				if (bHasAutoCompleteSections == false)
				{
					SetGameStage(eWaveDDRMinigameStage_Interacting); // Skip this state and auto complete waiting state if have no sections to auto complete
				}
				*/
			}
		}
		break;
	case eWaveDDRMinigameStage_AnalysisAutoCompleteWait:
		{
			m_fCurUpdateTime = 0.0f;

			// Set target area pos
			int iFirstSection = m_playOrder.front();
			//const float fInterpolationTime = m_pDerivedSettings->m_generalSettings.m_fAnalysisAutoCompleteWaitTime;
			SetTarget(iFirstSection, "setInitialTargetPosition", 0.001f);
		}
		break;
	case eWaveDDRMinigameStage_Interacting:
		{
			m_pRoot->Invoke0("endAnalysisAutoComplete");

			// Complete the ones that are auto completing so they stop moving
			const size_t numAutoCompletedSections = m_autoCompleteOrder.size();
			CRY_ASSERT(((int)m_autoCompleteOrder.size()) <= m_iNumSections);
			for (size_t i = 0; i < numAutoCompletedSections; i++)
			{
				const int iSectionNum = m_autoCompleteOrder[i];
				CRY_ASSERT(iSectionNum >= 0 && iSectionNum < m_iNumSections);
				if (iSectionNum >= 0 && iSectionNum < m_iNumSections)
				{
					m_sectionsFlashData[iSectionNum].m_sectionState = eSectionState_Completed;
				}
			}

			m_pRoot->Invoke0("startInteracting");

			if (m_playOrder.size() == 0) // Possible to have autocompleting completely finishing minigame without needing to play
			{
				SetMainState(eMinigameState_Won);
				return;
			}

			m_iCurSection = m_playOrder.front();

			if (m_iCurSection >= 0 && m_iCurSection < m_iNumSections)
			{
				SWaveDDRMinigameSectionData& curSectionFlashData = m_sectionsFlashData[m_iCurSection];
				curSectionFlashData.m_sectionState = eSectionState_Interacting;
			}

			SetHelperMsg("@mg_waveddr_lockonhint");
			m_fCurUpdateTime = 0.0f;
		}
		break;
	}
}

bool CWaveDDRMinigame::SetDifficultyByKey(const char* szKey)
{
	// First try key since could be a complete key
	// If fails, take random variations on key i.e. _0, _1 _2
	bool bResult = m_pSettings->HasMainProgressiveSettings(szKey);
	bool bKeySuccessfullySet = false;
	if (!bResult)
	{
		CryFixedStringT<16> formatStr;

		// First calculate # of variations
		int iNumVariations = 0;
		do 
		{
			formatStr.Format("%s_%d", szKey, iNumVariations);
			bResult = m_pSettings->HasMainProgressiveSettings(formatStr);
			if (bResult)
			{
				iNumVariations++;
			}

		} while (bResult);

		if (iNumVariations > 0)
		{
			// Pick a random variation and set it
			const int iVariationIndex = Random(iNumVariations);
			formatStr.Format("%s_%d", szKey, iVariationIndex);
			bKeySuccessfullySet = CMinigame::SetDifficultyByKey(formatStr);
		}
	}
	else
	{
		bKeySuccessfullySet = CMinigame::SetDifficultyByKey(szKey);
	}

	if (bKeySuccessfullySet)
	{
		// Set world difficulty addition settings
		const char* szDifficultyStr;
		const EDifficulty difficulty = (EDifficulty)g_pGameCVars->g_difficultyLevel;
		if (difficulty == eDifficulty_Easy)
		{
			szDifficultyStr = "easy";
		}
		else if (difficulty == eDifficulty_Hard)
		{
			szDifficultyStr = "hard";
		}
		else if (difficulty == eDifficulty_Delta || difficulty == eDifficulty_PostHuman)
		{
			szDifficultyStr = "supersoldier";
		}
		else
		{
			szDifficultyStr = "normal";
		}
		
		bResult = m_pDerivedSettings->m_worldDifficultyAdditionSettings.SetEntryCollection(szDifficultyStr, true);
		if (bResult)
		{
			m_pWorldDifficultySettings = m_pDerivedSettings->m_worldDifficultyAdditionSettings.GetEntryCollectionById(szDifficultyStr);
			CRY_ASSERT(m_pWorldDifficultySettings != NULL);
		}
		else
		{
			m_pWorldDifficultySettings = NULL;
			GameWarning("CWaveDDRMinigame::SetDifficulty: Unable to find world difficulty settings: %s", szDifficultyStr);
		}

		// Verify data to avoid designer data causing problems
		const SWaveDDRMinigameProgressiveSettingsCollectionEntry* pCollectionEntry = static_cast<const SWaveDDRMinigameProgressiveSettingsCollectionEntry*>(m_pDerivedSettings->GetCurrentMainProgressiveCollectionEntry());
		CRY_ASSERT(pCollectionEntry != NULL);
		if (pCollectionEntry)
		{
			const size_t numSections = pCollectionEntry->m_sectionLayout.size();
			if (numSections > 0 && numSections <= WAVEDDRMINIGAME_MAXNUMSECTIONS)
			{
				if (pCollectionEntry->m_playOrder.size() + pCollectionEntry->m_autoCompleteOrder.size() == numSections)
				{
					return true;
				}
				else
				{
					GameWarning("CWaveDDRMinigame::SetDifficulty: Invalid matchup of playorder, autocomplete order + num sections");
					return false;
				}
			}
			else
			{
				GameWarning("CWaveDDRMinigame::SetDifficulty: Invalid number of sections: %" PRISIZE_T, numSections);
				return false;
			}
		}
	}
	else
	{
		GameWarning("CWaveDDRMinigame::SetDifficulty: Failed setting data: %s, no variations found", szKey);
	}

	return bResult;
}

void CWaveDDRMinigame::DeinitSectionFlashElements()
{
	for (size_t i = 0; i < m_sectionsFlashData.size(); i++)
	{
		SWaveDDRMinigameSectionData& sectionFlashData = m_sectionsFlashData[i];
		FE_FLASHOBJ_SAFERELEASE(sectionFlashData.m_pSectionRoot);
		FE_FLASHOBJ_SAFERELEASE(sectionFlashData.m_pTarget);
		FE_FLASHOBJ_SAFERELEASE(sectionFlashData.m_pNanobox);
		sectionFlashData.m_linePointLeft.Deinit();
		sectionFlashData.m_linePointRight.Deinit();
	}
	m_sectionsFlashData.clear();
	m_iNumSections = 0;
}

bool CWaveDDRMinigame::InitForceFeedbackFx()
{
	IForceFeedbackSystem* pForceFeedbackSystem = g_pGame->GetIGameFramework()->GetIForceFeedbackSystem();
	if (pForceFeedbackSystem)
	{
		m_fxIdHackingLossImminent = pForceFeedbackSystem->GetEffectIdByName("hackingLossImminent");
		m_fxIdHackingFreqCurrentlyAligned = pForceFeedbackSystem->GetEffectIdByName("hackingFreqCurrentlyAligned");
		m_fxIdHackingLockonFailed = pForceFeedbackSystem->GetEffectIdByName("hackingLockonFailed");
		m_fxIdHackingLockonSucceeded = pForceFeedbackSystem->GetEffectIdByName("hackingLockonSucceeded");
	}

	if ( (m_fxIdHackingLossImminent != InvalidForceFeedbackFxId) &&
			 (m_fxIdHackingFreqCurrentlyAligned != InvalidForceFeedbackFxId) &&
			 (m_fxIdHackingLockonFailed != InvalidForceFeedbackFxId) &&
			 (m_fxIdHackingLockonSucceeded != InvalidForceFeedbackFxId) )
	{
		return true;
	}

	return false;
}

void CWaveDDRMinigame::UpdateLineDrawing(const float fFrameTime)
{
	const float fCurTime = m_fCurLineUpdateTime + fFrameTime;
	m_fCurLineUpdateTime = fCurTime;
	const int iNumSections = (int)m_sectionsFlashData.size();

	// Update line drawing
	switch (m_linesState)
	{
	case eLinesState_Showing:
		{
			UpdateLines();
		}
		break;
	}
}

void CWaveDDRMinigame::UpdateLines(const bool bForce)
{
	const int iNumSections = (int)m_sectionsFlashData.size();
	CRY_ASSERT(iNumSections > 0);

	// Connect sections
	for (int i = 0; i < iNumSections; i++)
	{
		// Only update section if is in interaction
		SWaveDDRMinigameSectionData& sectionData = m_sectionsFlashData[i];
		const ESectionState sectionState = sectionData.m_sectionState;
		if ((sectionState != eSectionState_Completed && sectionState != eSectionState_NotCompleted) || bForce) // Only update active section
		{
			// Draw from start of section -> nanobox -> right point
			const Vec2 vNanoBoxCenter = sectionData.m_nanoBoxPos + sectionData.m_rootPos; // Add root offset
			UpdateLine(sectionData.m_linePointLeft, sectionData.m_linePointLeft.m_linePointPos, vNanoBoxCenter);
			UpdateLine(sectionData.m_linePointRight, sectionData.m_linePointRight.m_linePointPos, vNanoBoxCenter);
		}
	}
}

void CWaveDDRMinigame::UpdateLine(SFlashLineData& sourceLineData, SFlashLineData& targetLineData, const Vec2& vStartPos, const Vec2& vEndPos)
{
	UpdateLine(sourceLineData, vStartPos, vEndPos);
}

void CWaveDDRMinigame::UpdateLine(SFlashLineData& sourceLineData, const Vec2& vStartPos, const Vec2& vEndPos)
{
	const Vec2 vDir = vEndPos - vStartPos;

	const float fRotation = atan2_tpl(vDir.x, vDir.y);
	const float fDistance = vDir.GetLength();
	const float fRatio = 1.0f;
	const float fLength = min(fDistance, fDistance*fRatio);

	SFlashDisplayInfo info;
	info.SetX(vStartPos.x);
	info.SetY(vStartPos.y);
	info.SetRotation(RAD2DEG(-fRotation));
	sourceLineData.m_pLinePoint->SetDisplayInfo(info);

	info.Clear();
	info.SetYScale(fLength);
	sourceLineData.m_pLinePoint->SetDisplayInfo(info);
}

void CWaveDDRMinigame::SetHelperMsg(const char* szMsg)
{
	m_msg = szMsg;

	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	CRY_ASSERT(pFlashFrontEnd);

	TInteractiveMsgLocalizedStr	parsedMessage(CHUDUtils::LocalizeStringW(szMsg)); // Need to reset to pre parsed string since might need to refresh because of key bind
	parsedMessage.replace(L"\\n", L"\n");
	m_msgLocalized = parsedMessage;
	m_specialParseKeyData.Clear();
	FrontEndUtils::DetermineInTextParseKeys(parsedMessage, m_specialParseKeyData);
	FrontEndUtils::ParseAndSetInteractiveText(m_msgLocalized, parsedMessage, m_specialParseKeyData, pFlashFrontEnd->GetCurControlScheme(), m_msgObjects);
	FrontEndUtils::CenterInteractiveText(m_msgObjects, pFlashFrontEnd->GetCurControlScheme());
}

void CWaveDDRMinigame::CompleteCurrentSection()
{
	// Reset section timer
	const TProgressiveSettingsData& curMainProgressiveSettings = *m_pSettings->GetCurrentMainProgressiveSettings();
	float fNewTotalRemainingTime = m_fTotalRemainingTime + curMainProgressiveSettings[eWaveDDRMinigame_MainProgressiveSetting_TimeAddedOnSectionComplete].m_value;
	fNewTotalRemainingTime += m_pWorldDifficultySettings->m_finalSettingsData[eWaveDDRMinigame_MainProgressiveSetting_TimeAddedOnSectionComplete].m_value; // Add world difficulty modifier

	const float fTotalInitialTime = curMainProgressiveSettings[eWaveDDRMinigame_MainProgressiveSetting_InitialTime].m_value + m_pWorldDifficultySettings->m_finalSettingsData[eWaveDDRMinigame_MainProgressiveSetting_InitialTime].m_value;
	m_fTotalRemainingTime = MIN(fNewTotalRemainingTime, fTotalInitialTime); // Cap time remaining
	m_bShowedLossImminentWarning = false;
	m_pWarningMC->SetVisible(false);
	m_pRoot->Invoke0("stopFlickering");
	
	// Stop loss imminent force feedback response
	if (m_fxIdHackingLossImminent != InvalidForceFeedbackFxId)
	{
		IForceFeedbackSystem* pForceFeedback = g_pGame->GetIGameFramework()->GetIForceFeedbackSystem();
		CRY_ASSERT(pForceFeedback != NULL);
		pForceFeedback->StopForceFeedbackEffect(m_fxIdHackingLossImminent);
	}

	m_pRoot->Invoke0("sectionComplete");

	// Update section, check for completion
	CRY_ASSERT(m_iCurSection >= 0 && m_iCurSection < m_iNumSections);
	if (m_iCurSection >= 0 && m_iCurSection < m_iNumSections)
	{
		m_sectionsFlashData[m_iCurSection].m_sectionState = eSectionState_Completed;

		m_playOrder.pop_front();

		if (m_playOrder.size() != 0)
		{
			const int iNewSectionID = m_playOrder.front();
			m_iCurSection = iNewSectionID;
			m_sectionsFlashData[iNewSectionID].m_sectionState = eSectionState_Interacting;
		}
		else
		{
			m_iCurSection = -1;
			SetMainState(eMinigameState_Won);
		}
	}
}

void CWaveDDRMinigame::EnableScreenEffects(const bool bEnable)
{
	CParameterGameEffect* pParameterGameEffect = g_pGame->GetParameterGameEffect();
	FX_ASSERT_MESSAGE(pParameterGameEffect, "Pointer to ParameterGameEffect is NULL");
	if (pParameterGameEffect)
	{
		if (bEnable)
		{
			pParameterGameEffect->SetSaturationAmount(-1.f, CParameterGameEffect::eSEU_Hacking);
		}
		else
		{
			pParameterGameEffect->SetSaturationAmount(1.f, CParameterGameEffect::eSEU_Hacking);
		}
	}
}

void CWaveDDRMinigame::SetMachineLearningData()
{
	bool bHackingPerkActive = false;
	bool bMaximumMode = false;
	float fModuleProgress = 0.0f;

	CPlayer* pPlayer = static_cast<CPlayer*>(gEnv->pGame->GetIGameFramework()->GetClientActor());
	if (pPlayer)
	{
		if (pPlayer->IsPerkActive(ePerk_SensorPackage))
		{
			bHackingPerkActive = true;

			CBasePerk* pPerk = pPlayer->GetPerkInstance(ePerk_SensorPackage);
			if (pPerk)
			{
				if (!gEnv->bMultiplayer && pPerk->IsTier(CBasePerk::eTierSPMaximum)) // Tier lvl can only be checked in SP
				{
					bMaximumMode = true;
					fModuleProgress = 1.0f;
				}
				else
				{
					CSPPerkDistribution* pSPPerkDistribution = CSPPerkDistribution::GetInstance();
					if (pSPPerkDistribution != NULL)
					{
						const uint32 hackingModuleId = pSPPerkDistribution->GetModuleIdByName("SensorPackage");
						const CSPPerkDistribution::SModuleUsage* pModuleUsage = pSPPerkDistribution->GetModuleUsage(hackingModuleId);
						if (pModuleUsage)
						{
							fModuleProgress = pModuleUsage->m_progress;
						}
					}
				}
			}
		}
	}

	m_bHackingPerkActive = bHackingPerkActive;
	m_bHackingPerkMaximumMode = bMaximumMode;
	SFlashVarValue machineLearningItems[3] = { fModuleProgress, bHackingPerkActive, bMaximumMode }; // Percent, perk, perk maximum mode
	m_pRoot->Invoke("setMachineLearning", machineLearningItems, 3);
}

void CWaveDDRMinigame::SetTarget(const int iTargetSectionNum, const char* szFuncName, const float fInterpolationTime)
{
	if (iTargetSectionNum >= 0 && iTargetSectionNum < m_iNumSections)
	{
		SWaveDDRMinigameSectionData& sectionData = m_sectionsFlashData[iTargetSectionNum];
		SFlashDisplayInfo info;
		Vec2 vPos;

		SFlashVarValue targetHeight(0);
		//SFlashVarValue targetWidth(0);
		IFlashVariableObject* pTarget = sectionData.m_pTarget;
		CRY_ASSERT(pTarget);
		pTarget->GetMember("_height", targetHeight);
		//pTarget->GetMember("_width", targetWidth);
		const float fTargetHeight = (float)targetHeight.GetDouble();
		const float fTargetWidth = sectionData.m_fOrigTargetWidth; // Need to use original to compensate for error caused by large width

		// Get centered pos
		sectionData.m_pTarget->GetDisplayInfo(info);
		vPos.x = info.GetX() + (fTargetWidth / 2.0f);
		vPos.y = info.GetY() + (fTargetHeight / 2.0f);

		// Add section root offset
		info.Clear();
		sectionData.m_pSectionRoot->GetDisplayInfo(info);
		vPos.x += info.GetX();
		vPos.y += info.GetY();

		// Add sections offset
		info.Clear();
		m_pSectionsRoot->GetDisplayInfo(info);
		vPos.x += info.GetX();
		vPos.y += info.GetY();

		SFlashVarValue params[3] = { vPos.x, vPos.y, fInterpolationTime }; // Xpos, Ypos, interpolation time
		m_pRoot->Invoke(szFuncName, params, 3);
	}
}

//////////////////////////////////////////////////////////////////////////
