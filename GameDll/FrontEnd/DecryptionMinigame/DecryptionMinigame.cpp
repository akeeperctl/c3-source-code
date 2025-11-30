#include "StdAfx.h"

#include "FrontEnd/DecryptionMinigame/DecryptionMinigame.h"

#include "FrontEnd/DecryptionMinigame/DecryptionMinigameInputArea.h"
#include "FrontEnd/DecryptionMinigame/DecryptionMinigameBarriers.h"
#include "FrontEnd/DecryptionMinigame/DecryptionMinigameViruses.h"

#include "IFlashPlayer.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "HUD/HUDUtils.h"
#include "GameActions.h"
#include "Item.h"
#include "GameXmlParamReader.h"

//////////////////////////////////////////////////////////////////////////

#define CODESTART_1 L'1'
#define CODESTART_2 L'2'
#define CODESTART_3 L'3'
#define CODESTART_4 L'4'

#define BARRIER_DATAINDEX_BOSS -2

#define DECRYPTION_MINIGAME_DATAPATH "libs/ui/general/minigame_decrypt.xml"

//////////////////////////////////////////////////////////////////////////

CDecryptionMinigame::CDecryptionMinigame()
	: CMinigame()
	, m_nextCodeStr(L"")
	, m_pBarriers(NULL)
	, m_pViruses(NULL)
	, m_pSelectedInputArea(NULL)
	, m_pDerivedSettings(NULL)
	, m_fCurUpdateTime(0.0f)
	, m_fNextVirusSpawnTime(0.0f)
	, m_fNextFastVirusSpawnTime(0.0f)
	, m_fNextMultipleVirusSpawnTime(0.0f)
	, m_bDataLoaded(false)
	, m_bStarted(false)
	, m_iNumVirusesKilled(0)
	, m_iCurrentGlobalComplexity(0)
{
}

CDecryptionMinigame::~CDecryptionMinigame()
{
	Deinit();
}

bool CDecryptionMinigame::InitFlashResources(IFlashPlayer* pFlashPlayer)
{
	bool bResult = CMinigame::InitFlashResources(pFlashPlayer);
	if (bResult)
	{
		m_pBarriers = new CDecryptionMinigameBarriers();
		m_pViruses = new CDecryptionMinigameViruses();

		const int iMaxInputAreas = m_pDerivedSettings->m_generalSettings.m_iMaxInputAreas;
		CRY_ASSERT(pFlashPlayer != NULL && iMaxInputAreas > 0);
		if (pFlashPlayer && iMaxInputAreas > 0) // Ensure xml init is done
		{
			FE_FLASHVAROBJ_REG(pFlashPlayer, DECRYPTIONMINIGAME_PATH_NO_POSTFIX, m_pRoot);
			if (m_pBarriers)
			{
				bResult = m_pBarriers->InitFromFlashPlayer(pFlashPlayer);
				CRY_ASSERT(bResult);
				if (!bResult)
				{
					GameWarning("CDecryptionMinigame::InitFromFlashPlayer: Failed to init barriers");
					DeinitFlashResources();
					return false;
				}
			}

			if (m_pViruses)
			{
				bResult = m_pViruses->InitFromFlashPlayer(pFlashPlayer);
				CRY_ASSERT(bResult);
				if (!bResult)
				{
					GameWarning("CDecryptionMinigame::InitFromFlashPlayer: Failed to init barriers");
					DeinitFlashResources();
					return false;
				}
			}

			for (int i = 0; i < iMaxInputAreas; i++) // Init input areas after viruses to ensure always on top
			{
				CDecryptionMinigameInputArea* pInputArea = new CDecryptionMinigameInputArea();
				CRY_ASSERT(pInputArea != NULL);
				bResult = pInputArea->Init(i, pFlashPlayer, DECRYPTIONMINIGAME_PATH_NO_POSTFIX, DECRYPTIONMINIGAME_PATH_NO_POSTFIX, DECRYPTIONMINIGAME_INPUTAREA_NUMINITIALCODESUBS);
				if (!bResult)
				{
					GameWarning("CDecryptionMinigame::InitFromFlashPlayer: Failed to init inputarea: %d", i);
					DeinitFlashResources();
					return false;
				}

				const CDecryptionMinigameSettings::SGeneralSettings& generalSettings = m_pDerivedSettings->m_generalSettings;

				pInputArea->SetWidthBetweenControllerButton(generalSettings.m_fWidthBetweenControllerButton);
				pInputArea->SetMediumTimeRemaining(generalSettings.m_fMediumTimeRemaining);
				pInputArea->SetCriticalTimeRemaining(generalSettings.m_fCriticalTimeRemaining);
				pInputArea->SetNumCodeEntriesToControllerButton(generalSettings.m_iNumCodeEntriesToControllerButton);

				m_freeInputAreas.push_back(pInputArea);
			}

			return true;
		}
	}

	return false;
}

void CDecryptionMinigame::Deinit()
{
	SAFE_DELETE(m_pBarriers);
	SAFE_DELETE(m_pViruses);
	m_pDerivedSettings = NULL;

	CMinigame::Deinit();
}

void CDecryptionMinigame::DeinitFlashResources()
{
	SetMainState(eMinigameState_None); // Need to do this if terminating abnormally (i.e. clicking back button) can change this later

	// Deinit input areas
	CRY_ASSERT(m_activeInputAreas.size() == 0); // Setting state above should ensure this
	TFreeInputAreas::iterator iter = m_freeInputAreas.begin();
	const TFreeInputAreas::const_iterator iterEnd = m_freeInputAreas.end();
	for (; iter != iterEnd; ++iter)
	{
		CDecryptionMinigameInputArea* pInputArea = *iter;
		CRY_ASSERT(pInputArea);
		delete pInputArea;
	}
	m_freeInputAreas.clear();

	if (m_pBarriers)
	{
		m_pBarriers->DeinitFlashResources();
	}

	if (m_pViruses)
	{
		m_pViruses->DeinitFlashResources();
	}

	CMinigame::DeinitFlashResources();
}

bool CDecryptionMinigame::InitSettings()
{
	m_pDerivedSettings = &CDecryptionMinigameSettings::GetInstance();
	CRY_ASSERT(m_pDerivedSettings != NULL);
	const bool bResult = m_pDerivedSettings->InitFromXML(DECRYPTION_MINIGAME_DATAPATH);
	m_pSettings = m_pDerivedSettings;
	return bResult;
}

void CDecryptionMinigame::DeinitSettings()
{
	CDecryptionMinigameSettings::Destroy();
	m_pDerivedSettings = NULL;
	m_pSettings = NULL;
}

bool CDecryptionMinigame::OnInputEventUI(const SInputEvent &rInputEvent)
{
	/* Not needed right now since not using raw codes, only using action even for keyboard
	if (m_gameState == eMinigameState_Playing)
	{
		if (m_pSelectedInputArea != NULL)
		{
			const CDecryptionMinigameInputArea::EInputAreaState prevInputAreaState = m_pSelectedInputArea->GetState();
			m_pSelectedInputArea->OnInputEventUI(rInputEvent);
			const CDecryptionMinigameInputArea::EInputAreaState currentInputAreaState = m_pSelectedInputArea->GetState();
			if (currentInputAreaState != prevInputAreaState)
			{
				if (currentInputAreaState == CDecryptionMinigameInputArea::eInputAreaState_Complete)
				{
					OnInputAreaComplete(m_pSelectedInputArea);
					SetSelectedInputArea(NULL);
				}
				else if (currentInputAreaState == CDecryptionMinigameInputArea::eInputAreaState_Failure)
				{
					SetSelectedInputArea(NULL);
				}
			}
		}
		else // Start selecting if entering matching a code
		{
			TActiveInputAreas::iterator iter = m_activeInputAreas.begin();
			const TActiveInputAreas::const_iterator iterEnd = m_activeInputAreas.end();
			for (; iter != iterEnd; ++iter)
			{
				CDecryptionMinigameInputArea* pInputArea = *iter;
				CRY_ASSERT(pInputArea != NULL);
				const CDecryptionMinigameInputArea::EInputAreaState prevInputAreaState = pInputArea->GetState();
				pInputArea->OnInputEventUI(rInputEvent);
				const CDecryptionMinigameInputArea::EInputAreaState currentInputAreaState = pInputArea->GetState();
				if (currentInputAreaState != prevInputAreaState)
				{
					if (currentInputAreaState == CDecryptionMinigameInputArea::eInputAreaState_Complete) // Doesn't need to be selected to be complete if only 1 code or codesub
					{
						OnInputAreaComplete(pInputArea);
						break;
					}
					else if (currentInputAreaState == CDecryptionMinigameInputArea::eInputAreaState_RunningSelected)
					{
						SetSelectedInputArea(pInputArea);
						break;
					}
				}
			}
		}

		return true;
	}
	*/

	return false;
}

bool CDecryptionMinigame::OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent)
{
	const CGameActions& actions = g_pGame->Actions();

	bool bHandled = false;

	if ( (action == actions.minigame_decrypt_input_1) || 
			 (action == actions.minigame_decrypt_input_2) || 
			 (action == actions.minigame_decrypt_input_3) || 
			 (action == actions.minigame_decrypt_input_4) )
	{
		bHandled = true;

		if (m_gameState == eMinigameState_Playing)
		{
			if (m_pSelectedInputArea != NULL)
			{
				const CDecryptionMinigameInputArea::EInputAreaState prevInputAreaState = m_pSelectedInputArea->GetState();
				m_pSelectedInputArea->OnAction(action, activationMode, value, inputEvent);
				const CDecryptionMinigameInputArea::EInputAreaState currentInputAreaState = m_pSelectedInputArea->GetState();

				if (currentInputAreaState != prevInputAreaState)
				{
					if (currentInputAreaState == CDecryptionMinigameInputArea::eInputAreaState_Complete)
					{
						OnInputAreaComplete(m_pSelectedInputArea);
						SetSelectedInputArea(NULL);
					}
					else if (currentInputAreaState == CDecryptionMinigameInputArea::eInputAreaState_Failure)
					{
						SetSelectedInputArea(NULL);
					}
				}
			}
			else // Start selecting if entering matching a code
			{
				TActiveInputAreas::iterator iter = m_activeInputAreas.begin();
				const TActiveInputAreas::const_iterator iterEnd = m_activeInputAreas.end();
				for (; iter != iterEnd; ++iter)
				{
					CDecryptionMinigameInputArea* pInputArea = *iter;
					CRY_ASSERT(pInputArea != NULL);
					const CDecryptionMinigameInputArea::EInputAreaState prevInputAreaState = pInputArea->GetState();
					pInputArea->OnAction(action, activationMode, value, inputEvent);
					const CDecryptionMinigameInputArea::EInputAreaState currentInputAreaState = pInputArea->GetState();

					if (currentInputAreaState != prevInputAreaState)
					{
						if (currentInputAreaState == CDecryptionMinigameInputArea::eInputAreaState_Complete) // Doesn't need to be selected to be complete if only 1 code or codesub
						{
							OnInputAreaComplete(pInputArea);
						}
						else if (currentInputAreaState == CDecryptionMinigameInputArea::eInputAreaState_RunningSelected)
						{
							SetSelectedInputArea(pInputArea);
							break;
						}
					}
				}
			}
			
			return true;
		}
	}
	else if (action == actions.minigame_decrypt_quit)
	{
		bHandled = true;

		SetMainState(eMinigameState_Lost);
	}

	return bHandled;
}

void CDecryptionMinigame::OnControlSchemeChanged(const EControlScheme controlScheme)
{
	TActiveInputAreas::iterator iter = m_activeInputAreas.begin();
	const TActiveInputAreas::const_iterator iterEnd = m_activeInputAreas.end();
	CDecryptionMinigameInputArea* pFoundInputArea = NULL;
	for (; iter != iterEnd; ++iter)
	{
		CDecryptionMinigameInputArea* pInputArea = *iter;
		CRY_ASSERT(pInputArea != NULL);
		pInputArea->OnControlSchemeChanged(controlScheme);
	}
}

bool CDecryptionMinigame::OnCommand(const char* command, const char* param)
{
	if (stricmp(command, "close")==0)
	{
		SetMainState(eMinigameState_Lost);
		return true;
	}
	else if (stricmp(command, "mg_virusdestroyed")==0)
	{
		const int iMaxViruses = m_pDerivedSettings->m_generalSettings.m_iMaxViruses;		
		int iDataIndex = atoi(param);
		if (iDataIndex < iMaxViruses) // All virus cells will fire this, for now just ignore msgs which aren't viruses
		{
			bool bResult = m_pViruses->OnVirusDestroyComplete(iDataIndex);
			CRY_ASSERT(bResult);
			if (!bResult)
			{
				GameWarning("CDecryptionMinigame::OnCommand: mg_virusdestroyed, failed to set destroy complete on index: %d", iDataIndex);
			}
		}
	}
	else if (stricmp(command, "mg_sectionfailed")==0)
	{
		int iDataIndex = atoi(param);
		CDecryptionMinigameInputArea* pInputArea = GetInputAreaByDataIndex(iDataIndex);
		CRY_ASSERT(pInputArea != NULL);
		if (pInputArea)
		{
			pInputArea->Reset();
			return true;
		}
	}
	else if (stricmp(command, "mg_sectionsucceeded")==0)
	{
		int iDataIndex = atoi(param);
		TActiveInputAreas::iterator iter = m_activeInputAreas.begin();
		const TActiveInputAreas::const_iterator iterEnd = m_activeInputAreas.end();
		for (; iter != iterEnd; ++iter)
		{
			CDecryptionMinigameInputArea* pInputArea = *iter;
			CRY_ASSERT(pInputArea != NULL);
			if (pInputArea->GetDataIndex() == iDataIndex)
			{
				// Free up input area for reuse
				pInputArea->SetState(CDecryptionMinigameInputArea::eInputAreaState_None);
				m_activeInputAreas.erase(iter);
				m_freeInputAreas.push_back(pInputArea);

				return true;
			}
		}
	}

	return CMinigame::OnCommand(command, param);
}

void CDecryptionMinigame::Update(const float fFrameTime)
{
	switch (m_gameState)
	{
	case eMinigameState_Playing:
		{
			const float fCurTime = m_fCurUpdateTime + fFrameTime;

			if (!m_bStarted) // Stop game from starting until initial delay is passed
			{
				const float fStartDelay = m_pDerivedSettings->m_generalSettings.m_fStartDelay;
				if (fCurTime >= fStartDelay)
				{
					m_fCurUpdateTime = 0.0f;
					m_bStarted = true;
				}
				else
				{
					m_fCurUpdateTime = fCurTime;
				}

				return;
			}

			// Update game settings
			m_pSettings->Update(fFrameTime);

			const int iNumRemainingBarriers = m_pBarriers->GetNumRemainingBarriers();
			if (iNumRemainingBarriers == 1) // If boss stage, continues through update as usual
			{
				if (GetGameStage() == eDecryptionMinigameStage_Main)
				{
					SetGameStage(eDecryptionMinigameStage_Boss);
				}
			}
			else if (iNumRemainingBarriers <= 0) // Check if beat the game
			{
				SetMainState(eMinigameState_Won);
				return;
			}

			// First update viruses which determine game over
			CRY_ASSERT(m_pViruses);
			m_pViruses->Update(fFrameTime);
			const bool bHasSuccessfulVirus = m_pViruses->HasSuccessfulVirus();

			if (!bHasSuccessfulVirus)
			{
				// Update minigame parts
				TActiveInputAreas::iterator iter = m_activeInputAreas.begin();
				const TActiveInputAreas::const_iterator iterEnd = m_activeInputAreas.end();
				for (; iter != iterEnd; ++iter)
				{
					CDecryptionMinigameInputArea* pInputArea = *iter;
					CRY_ASSERT(pInputArea != NULL);
					pInputArea->Update(fFrameTime);
				}
			}
			else
			{
				SetMainState(eMinigameState_Lost);
				return;
			}

			// Spawn fast viruses
			const float fNextFastVirusSpawnTime = m_fNextFastVirusSpawnTime - fFrameTime;
			if (fNextFastVirusSpawnTime <= 0.0f)
			{
				// Don't reset time till virus is actually spawned so won't be delay after killing virus
				const bool bSpawned = SpawnVirus(eDecryptionMinigameVirusType_Fast);
				if (bSpawned)
				{
					m_fNextFastVirusSpawnTime = GetNextFastVirusSpawnTime();
				}
			}
			else
			{
				m_fNextFastVirusSpawnTime = fNextFastVirusSpawnTime;
			}

			// Spawn normal viruses
			const float fNextNormalVirusSpawnTime = m_fNextVirusSpawnTime - fFrameTime;
			if (fNextNormalVirusSpawnTime <= 0.0f)
			{
				const bool bSpawned = SpawnVirus(eDecryptionMinigameVirusType_Normal);
				if (bSpawned)
				{
					m_fNextVirusSpawnTime = GetNextNormalVirusSpawnTime();
				}
			}
			else
			{
				m_fNextVirusSpawnTime = fNextNormalVirusSpawnTime;
			}

			// Spawn multiple viruses
			const float fNextMultipleVirusSpawnTime = m_fNextMultipleVirusSpawnTime - fFrameTime;
			if (fNextMultipleVirusSpawnTime <= 0.0f)
			{
				const TProgressiveSettingsData& curMainProgressiveSettings = *m_pSettings->GetCurrentMainProgressiveSettings();
				const int iMultipleVirusMaxAmountLimit = (int)curMainProgressiveSettings[eDifficultySetting_NextMultipleVirusMaxAmount].m_value;
				if (iMultipleVirusMaxAmountLimit > 0)
				{
					const int iNumVirusesToAdd = (int)(LERP((int)(curMainProgressiveSettings[eDifficultySetting_NextMultipleVirusMinAmount].m_value), iMultipleVirusMaxAmountLimit, cry_frand()));
					if (iNumVirusesToAdd > 0)
					{
						for (int i = 0; i < iNumVirusesToAdd; i++)
						{
							const int iRandomNum = (int)Random(10); // Generate random num between 0 and 10
							EDecryptionMinigameVirusType virusType = eDecryptionMinigameVirusType_Normal;
							if (iRandomNum <= 1) // 80% chance its a normal, ~20% for fast
							{
								virusType = eDecryptionMinigameVirusType_Fast;
							}

							const bool bSpawned = SpawnVirus(virusType);
							if (bSpawned)
							{
								m_fNextMultipleVirusSpawnTime = GetNextMultipleVirusSpawnTime();
							}
						}
					}
				}
			}
			else
			{
				m_fNextMultipleVirusSpawnTime = fNextMultipleVirusSpawnTime;
			}

			// Want to ensure that always have at least 1 virus on screen
			if (m_pViruses->GetNumActiveViruses() == 0)
			{
				SpawnVirus(eDecryptionMinigameVirusType_Normal);
			}

			// Possible that # viruses exceeds input areas, check for this and assign free input areas
			const int iNumFreeInputAreas = (int)m_freeInputAreas.size();
			if (iNumFreeInputAreas > 0)
			{
				CDecryptionMinigameViruses::CVirus* pUnattachedVirus = m_pViruses->GetNextUnattachedActiveVirus();
				if (pUnattachedVirus)
				{
					CDecryptionMinigameInputArea* pInputArea = GetNextInputArea();
					CRY_ASSERT(pInputArea != NULL);
					if (pInputArea)
					{
						const int iCodeComplexity = pUnattachedVirus->GetCodeComplexity();
						const wchar_t* szNextCode = GetNextCode(iCodeComplexity);
						const TDecryptionMinigameCodeSubs& nextCodeSubs = GetNextCodeSubs(iCodeComplexity, m_nextCodeStr);
						const CDecryptionMinigameBarrierIndices& indices = pUnattachedVirus->GetIndices();

						const CDecryptionMinigameSettings::SGeneralSettings& generalSettings = m_pDerivedSettings->m_generalSettings;

						// Set pos
						Vec2 curPos(indices.m_vPos.x,indices.m_vPos.y);
						curPos += generalSettings.m_vBarrierToInputAreaPosOffset;
						pInputArea->Set(szNextCode, nextCodeSubs, curPos, pUnattachedVirus->GetTotalTime());
						pInputArea->SetIndices(indices);

						CDecryptionMinigameInputArea* pActivatedInputArea = GetAndActivateNextInputArea(); // Input area has to be activated after GetNextCode since uses active input areas
						CRY_ASSERT(pActivatedInputArea == pInputArea);
						pUnattachedVirus->SetAttached(true);
					}
				}
			}

			m_fCurUpdateTime = fCurTime;
		}
		break;
	}
}

bool CDecryptionMinigame::SetMainState(const EMinigameState state)
{
	if (state != m_gameState)
	{
		switch (state)
		{
		case eMinigameState_None:
			{
				m_pSettings->EnableMainProgressiveSettingsUpdate(true); // Boss settings disable this
				ClearInputAreas();
				m_pViruses->Clear();
				m_pBarriers->Clear();
				m_iCurrentGlobalComplexity = 0;
				m_iNumVirusesKilled = 0;
				m_iGameStage = 0;
				m_bStarted = false;
				m_fCurUpdateTime = 0.0f;
			}
			break;
		case eMinigameState_Loading:
			{
			}
			break;
		case eMinigameState_Playing:
			{
				// Reserve a barrier for the boss
				const CDecryptionMinigameSettings::SGeneralSettings& generalSettings = m_pDerivedSettings->m_generalSettings;
				const int iNumBarriersHorizontal = generalSettings.m_iBarriersNumHorizontal;
				const int iNumBarriersVertical = generalSettings.m_iBarriersNumVertical;

				// Pick center barrier
				CDecryptionMinigameBarrierIndices indices;
				indices.m_iX = iNumBarriersHorizontal / 2;
				indices.m_iY = iNumBarriersVertical / 2;
				CDecryptionMinigameBarriers::SBarrier* pBarrier = m_pBarriers->GetBarrierByIndices(indices);
				CRY_ASSERT(pBarrier != NULL);
				if (pBarrier)
				{
					CRY_ASSERT(pBarrier->m_state == CDecryptionMinigameBarriers::eBarrierState_Idle);
					pBarrier->m_state = CDecryptionMinigameBarriers::eBarrierState_Attached;
					pBarrier->m_iDataIndex = BARRIER_DATAINDEX_BOSS;
				}

				SetGameStage(eDecryptionMinigameStage_Main);
			}
			break;
		case eMinigameState_Lost:
			{
				ClearInputAreas();
			}
			break;
		}

		return CMinigame::SetMainState(state);
	}

	return false;
}

void CDecryptionMinigame::SetGameStage(const int iStage)
{
	if (m_iGameStage != iStage)
	{
		switch (iStage)
		{
		case eDecryptionMinigameStage_Boss:
			{
				// Change settings to make unique situation
				m_pSettings->EnableMainProgressiveSettingsUpdate(false); // Want to stay on boss settings and ignore time
				bool bResult = m_pSettings->SetMainProgressiveSettingsToEntry("BOSS");
				CRY_ASSERT(bResult);
				if (!bResult)
				{
					GameWarning("CDecryptionMinigame::SetGameStage: Failed to find BOSS difficulty entry");
				}

				// Unreserve the barrier initially reserved so it can be used now in update
				CDecryptionMinigameBarriers::SBarrier* pBossBarrier = m_pBarriers->GetBarrierByDataIndex(BARRIER_DATAINDEX_BOSS);
				CRY_ASSERT(pBossBarrier != NULL);
				if (pBossBarrier)
				{
					pBossBarrier->m_iDataIndex = -1;
					pBossBarrier->m_state = CDecryptionMinigameBarriers::eBarrierState_Idle;
				}
			}
			break;
		}

		CMinigame::SetGameStage(iStage);
	}
}

bool CDecryptionMinigame::SetDifficultyByKey(const char* szKey)
{
	const bool bResult = CMinigame::SetDifficultyByKey(szKey);
	if (bResult)
	{
		m_fNextVirusSpawnTime = 0.0f; // Always have one right when start game
		m_fNextFastVirusSpawnTime = GetNextFastVirusSpawnTime();
		m_fNextMultipleVirusSpawnTime = GetNextMultipleVirusSpawnTime();
	}

	return bResult;
}

void CDecryptionMinigame::SetMinigameInputBlocking(const bool bEnable)
{
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	CRY_ASSERT(pFlashFrontEnd);
	IActionMapManager *pActionMapManager = gEnv->pGame->GetIGameFramework()->GetIActionMapManager();
	CRY_ASSERT(pActionMapManager != NULL);

	if (bEnable)
	{
		// After this point, only minigame actions are accepted
		if (pFlashFrontEnd->IsGameActive())
		{
			g_pGameActions->FilterIngameMenu()->Enable(false);
		}
	}
	else
	{
		if (pFlashFrontEnd->IsGameActive())
		{
			g_pGameActions->FilterIngameMenu()->Enable(true);
		}
	}

	CMinigame::SetMinigameInputBlocking(bEnable);
}

void CDecryptionMinigame::ClearInputAreas()
{
	SetSelectedInputArea(NULL);

	TActiveInputAreas::iterator iter = m_activeInputAreas.begin();
	const TActiveInputAreas::const_iterator iterEnd = m_activeInputAreas.end();
	for (; iter != iterEnd; ++iter)
	{
		CDecryptionMinigameInputArea* pInputArea = *iter;
		CRY_ASSERT(pInputArea);
		pInputArea->SetState(CDecryptionMinigameInputArea::eInputAreaState_None);
		m_freeInputAreas.push_back(pInputArea);
	}
	m_activeInputAreas.clear();
}

void CDecryptionMinigame::OnInputAreaComplete(CDecryptionMinigameInputArea* pInputArea)
{
	CRY_ASSERT(pInputArea != NULL);
	if (pInputArea)
	{
		const CDecryptionMinigameBarrierIndices& associatedIndices = pInputArea->GetIndices();

		// Kill associated virus
		CDecryptionMinigameViruses::CVirus* pVirus = m_pViruses->GetVirusByIndices(associatedIndices);
		CRY_ASSERT(pVirus != NULL);
		if (pVirus)
		{
			SetCurrentGlobalComplexity(GetCurrentGlobalComplexity() - pVirus->GetCodeComplexity());
			m_pViruses->DestroyVirus(associatedIndices);
			m_iNumVirusesKilled++;
		}

		// Notify barrier complete
		bool bResult = m_pBarriers->DestroyBarrier(associatedIndices);
		CRY_ASSERT(bResult);
		if (!bResult)
		{
			GameWarning("CDecryptionMinigame::OnCommand: Failed to destroy barrier");
		}
	}
}

CDecryptionMinigameInputArea* CDecryptionMinigame::GetNextInputArea()
{
	if (m_freeInputAreas.size() > 0)
	{
		CDecryptionMinigameInputArea* pInputArea = m_freeInputAreas.front();
		CRY_ASSERT(pInputArea != NULL);
		return pInputArea;
	}

	return NULL;
}

CDecryptionMinigameInputArea* CDecryptionMinigame::GetAndActivateNextInputArea()
{
	if (m_freeInputAreas.size() > 0)
	{
		CDecryptionMinigameInputArea* pInputArea = m_freeInputAreas.front();
		CRY_ASSERT(pInputArea != NULL);
		m_activeInputAreas.push_back(pInputArea);
		m_freeInputAreas.pop_front();
		return pInputArea;
	}

	return NULL;
}

CDecryptionMinigameInputArea* CDecryptionMinigame::GetInputAreaByDataIndex(const int iDataIndex)
{
	TActiveInputAreas::iterator iter = m_activeInputAreas.begin();
	const TActiveInputAreas::const_iterator iterEnd = m_activeInputAreas.end();
	for (; iter != iterEnd; ++iter)
	{
		CDecryptionMinigameInputArea* pInputArea = *iter;
		CRY_ASSERT(pInputArea);
		if (pInputArea->GetDataIndex() == iDataIndex)
		{
			return pInputArea;
		}
	}

	return NULL;
}

void CDecryptionMinigame::SetSelectedInputArea(CDecryptionMinigameInputArea* pInputArea)
{
	if (m_pSelectedInputArea != pInputArea)
	{
		m_pSelectedInputArea = pInputArea;
	}
}

int CDecryptionMinigame::GetNextCodeComplexity(const EDecryptionMinigameVirusType virusType) const
{
	const TProgressiveSettingsData& curMainProgressiveSettings = *m_pSettings->GetCurrentMainProgressiveSettings();

	float fNextComplexity = 0.0f;

	switch (virusType)
	{
	case eDecryptionMinigameVirusType_Normal:
		{
			fNextComplexity = LERP(curMainProgressiveSettings[eDifficultySetting_MinComplexity].m_value, curMainProgressiveSettings[eDifficultySetting_MaxComplexity].m_value, cry_frand());
		}
		break;
	case eDecryptionMinigameVirusType_Fast:
		{
			fNextComplexity = curMainProgressiveSettings[eDifficultySetting_FastComplexity].m_value;
		}
		break;
	}

	if (fNextComplexity >= FLT_EPSILON)
	{
		const float fNewComplexity = (float)m_iCurrentGlobalComplexity + fNextComplexity;

		if (fNewComplexity <= curMainProgressiveSettings[eDifficultySetting_MaxGlobalComplexity].m_value)
		{
			return (int)fNextComplexity;
		}
		else
		{
			return 0;
		}
	}
	else
	{
		return -1;
	}
	
	return -1;
}

float CDecryptionMinigame::GetTimeFromCodeComplexity(const int iCodeComplexity, const EDecryptionMinigameVirusType virusType) const
{
	const TProgressiveSettingsData& curMainProgressiveSettings = *m_pSettings->GetCurrentMainProgressiveSettings();

	// Complexity is mapped to seconds
	switch (virusType)
	{
	case eDecryptionMinigameVirusType_Normal:
		{
			return curMainProgressiveSettings[eDifficultySetting_CodeToTime].m_value*iCodeComplexity;
		}
		break;
	case eDecryptionMinigameVirusType_Fast:
		{
			return curMainProgressiveSettings[eDifficultySetting_FastCodeToTime].m_value*iCodeComplexity;
		}
		break;
	}

	return -1.0f;
}

const wchar_t* CDecryptionMinigame::GetNextCode(const int iCodeComplexity)
{
	m_nextCodeStr = L"";
	const wchar_t startingChar = GetNextStartingCodeChar();
	if (startingChar != L'\0')
	{
		m_nextCodeStr.push_back(startingChar);
		for (int i = 1; i < iCodeComplexity; i++) // Starting char counts as 1
		{
			const uint32 randomNum = Random(eCodeStart_4);
			const ECodeStart codeStart = (ECodeStart)(randomNum);
			const wchar_t codeChar = GetCodeChar(codeStart);
			m_nextCodeStr.push_back(codeChar);
		}
	}

	return m_nextCodeStr.c_str();
}

const TDecryptionMinigameCodeSubs& CDecryptionMinigame::GetNextCodeSubs(const int iCodeComplexity, const TDecryptionMinigameCode& code)
{
	m_nextCodeSubArray.clear();

	const int iCodeLength = m_nextCodeStr.length();
	if (iCodeLength > 0)
	{
		const CDecryptionMinigameSettings::SGeneralSettings& generalSettings = m_pDerivedSettings->m_generalSettings;
		const int iNumCodeEntriesToControllerButton = generalSettings.m_iNumCodeEntriesToControllerButton;
		int iNumCodeSubsNeeded = iCodeLength / iNumCodeEntriesToControllerButton;
		if (iCodeLength % iNumCodeEntriesToControllerButton != 0) // Not evenly divisible so need 1 extra
		{
			iNumCodeSubsNeeded++;
		}

		// First codesub must match first char to avoid overlaps
		EDecryptionMinigameCodeSub codeSub = GetCodeSubFromCodeChar(m_nextCodeStr.at(0));
		m_nextCodeSubArray.push_back(codeSub);
		int iIndexToCheckCode = 0;
		for (int i = 1; i < iNumCodeSubsNeeded; i++)
		{
			iIndexToCheckCode += iNumCodeEntriesToControllerButton; // Already checked first one, so advance first
			codeSub = GetCodeSubFromCodeChar(m_nextCodeStr.at(iIndexToCheckCode));
			m_nextCodeSubArray.push_back(codeSub);
		}
	}

	return m_nextCodeSubArray;
}

EDecryptionMinigameCodeSub CDecryptionMinigame::GetCodeSubFromCodeChar(const wchar_t codeChar) const
{
	if (codeChar == CODESTART_4)
	{
		return eDecryptionMinigameCodeSub_4;
	}
	else if (codeChar == CODESTART_3)
	{
		return eDecryptionMinigameCodeSub_3;
	}
	else if (codeChar == CODESTART_2)
	{
		return eDecryptionMinigameCodeSub_2;
	}
	else
	{
		return eDecryptionMinigameCodeSub_1;
	}
}

wchar_t CDecryptionMinigame::GetNextStartingCodeChar() const
{
	bool bFoundCodeStart = true;
	int checkingCodeStart = (int)eCodeStart_1;
	wchar_t checkingCodeStartChar = GetCodeChar((ECodeStart)checkingCodeStart);
	
	// If no input areas, no checking necessary
	if (m_activeInputAreas.size() > 0)
	{
		TActiveInputAreas::const_iterator iter = m_activeInputAreas.begin();
		const TActiveInputAreas::const_iterator iterEnd = m_activeInputAreas.end();
		do
		{
			bFoundCodeStart = true;

			iter = m_activeInputAreas.begin();
			for (; iter != iterEnd; ++iter)
			{
				CDecryptionMinigameInputArea* pInputArea = *iter;
				CRY_ASSERT(pInputArea);
				CRY_ASSERT(pInputArea->GetState() != CDecryptionMinigameInputArea::eInputAreaState_None);
				const wchar_t codeStartChar = pInputArea->GetCodeStart();
				checkingCodeStartChar = GetCodeChar((ECodeStart)checkingCodeStart);
				if (codeStartChar == checkingCodeStartChar)
				{
					bFoundCodeStart = false;
					break;
				}
			}

			checkingCodeStart++;
		}
		while (!bFoundCodeStart && checkingCodeStart < eCodeStart_NUM);
	}

	if (bFoundCodeStart)
	{
		return checkingCodeStartChar;
	}
	else
	{
		return L'\0';
	}
}

wchar_t CDecryptionMinigame::GetCodeChar(const CDecryptionMinigame::ECodeStart codeStart) const
{
	if (codeStart == eCodeStart_1)
	{
		return CODESTART_1;
	}
	else if (codeStart == eCodeStart_2)
	{
		return CODESTART_2;
	}
	else if (codeStart == eCodeStart_3)
	{
		return CODESTART_3;
	}
	else if (codeStart == eCodeStart_4)
	{
		return CODESTART_4;
	}
	
	return L'\0';
}

float CDecryptionMinigame::GetNextNormalVirusSpawnTime() const
{
	const TProgressiveSettingsData& curMainProgressiveSettings = *m_pSettings->GetCurrentMainProgressiveSettings();
	return LERP(curMainProgressiveSettings[eDifficultySetting_NextVirusMinInterval].m_value, curMainProgressiveSettings[eDifficultySetting_NextVirusMaxInterval].m_value, cry_frand());
}

float CDecryptionMinigame::GetNextFastVirusSpawnTime() const
{
	const TProgressiveSettingsData& curMainProgressiveSettings = *m_pSettings->GetCurrentMainProgressiveSettings();
	return LERP(curMainProgressiveSettings[eDifficultySetting_FastMinInterval].m_value, curMainProgressiveSettings[eDifficultySetting_FastMaxInterval].m_value, cry_frand());
}

float CDecryptionMinigame::GetNextMultipleVirusSpawnTime() const
{
	const TProgressiveSettingsData& curMainProgressiveSettings = *m_pSettings->GetCurrentMainProgressiveSettings();
	return LERP(curMainProgressiveSettings[eDifficultySetting_NextMultipleVirusMinInterval].m_value, curMainProgressiveSettings[eDifficultySetting_NextMultipleVirusMaxInterval].m_value, cry_frand());
}

bool CDecryptionMinigame::SpawnVirus(const EDecryptionMinigameVirusType virusType)
{
	const TProgressiveSettingsData& curMainProgressiveSettings = *m_pSettings->GetCurrentMainProgressiveSettings();

	const int iNextCodeComplexity = GetNextCodeComplexity(virusType); // Complexity isn't exceeded
	const int iNumFreeBarriers = m_pBarriers->GetNumFreeBarriers();
	const int iNumFreeViruses = m_pViruses->GetNumFreeViruses();
	const int iCurMaxViruses = (int)curMainProgressiveSettings[eDifficultySetting_MaxNumViruses].m_value;
	const bool bCanSpawnVirus = (m_pViruses->GetNumActiveViruses() < iCurMaxViruses) && (iNumFreeViruses > 0); // Allowed + possible for a free virus
	if (iNextCodeComplexity > 0 && iNumFreeBarriers > 0 && bCanSpawnVirus) // Assign virus to barrier if have one free
	{
		const CDecryptionMinigameBarriers::SBarrier* pBarrier = m_pBarriers->AttachAndGetNextBarrier();
		CRY_ASSERT(pBarrier != NULL);
		if (pBarrier)
		{
			const CDecryptionMinigameBarrierIndices& indices = pBarrier->m_indices;
			const float fTime = GetTimeFromCodeComplexity(iNextCodeComplexity, virusType);
			EDecryptionMinigameVirusGrowthType growthType = m_pViruses->GetNextGrowthType(virusType);
			CDecryptionMinigameViruses::CVirus* pVirus = m_pViruses->AddVirus(indices, iNextCodeComplexity, fTime, virusType, growthType);
			CRY_ASSERT(pVirus != NULL);
			if (pVirus)
			{
				// If have an input area, immediately attach to the virus
				CDecryptionMinigameInputArea* pInputArea = GetNextInputArea();
				if (pInputArea)
				{
					const wchar_t* szNextCode = GetNextCode(iNextCodeComplexity);
					const TDecryptionMinigameCodeSubs& nextCodeSubs = GetNextCodeSubs(iNextCodeComplexity, m_nextCodeStr);

					const CDecryptionMinigameSettings::SGeneralSettings& generalSettings = m_pDerivedSettings->m_generalSettings;

					// Set pos
					Vec2 curPos(indices.m_vPos.x,indices.m_vPos.y);
					curPos += generalSettings.m_vBarrierToInputAreaPosOffset;
					pInputArea->Set(szNextCode, nextCodeSubs, curPos, fTime);
					pInputArea->SetIndices(indices);

					CDecryptionMinigameInputArea* pActivatedInputArea = GetAndActivateNextInputArea(); // Input area has to be activated after GetNextCode since uses active input areas
					CRY_ASSERT(pActivatedInputArea == pInputArea);
					pVirus->SetAttached(true);
				}

				SetCurrentGlobalComplexity(GetCurrentGlobalComplexity() + iNextCodeComplexity);

				return true;
			}
		}
	}

	return false;
}

//////////////////////////////////////////////////////////////////////////
