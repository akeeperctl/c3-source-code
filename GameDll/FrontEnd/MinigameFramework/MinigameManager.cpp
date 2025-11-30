#include "StdAfx.h"
#include "MinigameManager.h"
#include "FrontEnd/MinigameFramework/MinigameLoaderPopup.h"

#include "Flash/Flash.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "GameActions.h"

#include "FrontEnd/WaveDDRMinigame/WaveDDRMinigame.h"
#include "FrontEnd/DecryptionMinigame/DecryptionMinigame.h"

//////////////////////////////////////////////////////////////////////////

CMinigameManager::CMinigameManager()
: m_pMinigame(NULL)
, m_pLoaderObject(NULL)
, m_bUnloading(false)
, m_bUnloadMinigameOnWinLoss(true)
{
#if !defined(_RELEASE)
	REGISTER_COMMAND("minigame_unload",CmdUnloadMinigame,VF_CHEAT,"Unloads minigame data");
	REGISTER_COMMAND("minigame_reload",CmdReloadMinigame,VF_CHEAT,"Reloads minigame data");
	REGISTER_COMMAND("minigame_play",CmdPlayMinigame,VF_CHEAT,"Plays minigame");
#endif //!defined(_RELEASE)
}

//------------------------------------------------------------------------------------------------------------------------
CMinigameManager::~CMinigameManager()
{
	Deinit();

#if !defined(_RELEASE)
	IConsole* pConsole = gEnv->pConsole;
	pConsole->RemoveCommand("minigame_reload");
	pConsole->RemoveCommand("minigame_play");
#endif //!defined(_RELEASE)
}

//------------------------------------------------------------------------------------------------------------------------
void CMinigameManager::OnMinigameEvent(const EMinigameEvent event)
{
	if (m_bUnloadMinigameOnWinLoss)
	{
		if (event == eMinigameEvent_Won || event == eMinigameEvent_Lost)
		{
			UnloadMinigame();
		}
	}
}

//------------------------------------------------------------------------------------------------------------------------
bool CMinigameManager::Init()
{
	bool bAllGamesSucceeded = true;

	CMinigame* pNewMinigame;

	// TODO: Use creator later to remove actual game dependencies
	pNewMinigame = new CWaveDDRMinigame();
	bool bResult = AddMinigame(pNewMinigame);
	CRY_ASSERT(bResult);
	if (!bResult)
	{
		bAllGamesSucceeded = false;
		SAFE_DELETE(pNewMinigame);
	}

	pNewMinigame = new CDecryptionMinigame();
	bResult = AddMinigame(pNewMinigame);
	CRY_ASSERT(bResult);
	if (!bResult)
	{
		bAllGamesSucceeded = false;
		SAFE_DELETE(pNewMinigame);
	}

	return bAllGamesSucceeded;
}

//------------------------------------------------------------------------------------------------------------------------
void CMinigameManager::Deinit()
{
	UnloadData();

	TMinigames::iterator iter = m_minigames.begin();
	const TMinigames::const_iterator iterEnd = m_minigames.end();
	while (iter != iterEnd)
	{
		CMinigame* pMinigame = iter->second;
		CRY_ASSERT(pMinigame);

		SAFE_DELETE(pMinigame);

		++iter;
	}

	m_minigames.clear();
}

//------------------------------------------------------------------------------------------------------------------------
bool CMinigameManager::AddMinigame(CMinigame* pMinigame)
{
	CRY_ASSERT(pMinigame != NULL);
	if (pMinigame)
	{
		const char* szMinigameName = pMinigame->GetName();
		TMinigames::iterator iter = m_minigames.find(szMinigameName);
		if (iter == m_minigames.end())
		{
			m_minigames[szMinigameName] = pMinigame;
			return true;
		}
		else
		{
			GameWarning("CMinigameManager::AddMinigame: Minigame name must be unique, %s already exists", szMinigameName);
		}
	}

	return false;
}

//------------------------------------------------------------------------------------------------------------------------
void CMinigameManager::PreloadGameTypeResources(const bool bMultiplayer)
{
	// Minigame xml data must be loaded here to avoid IFA later

	if (!bMultiplayer) // SP resources
	{
		const bool bResult = LoadData();
		if (!bResult)
		{
			GameWarning("CMinigameManager::PreloadGameTypeResources: Failed to load data");
		}
	}
}

//------------------------------------------------------------------------------------------------------------------------
bool CMinigameManager::LoadData()
{
	bool bAllGamesLoaded = true;
	
	// Preload xmls
	TMinigames::iterator iter = m_minigames.begin();
	const TMinigames::const_iterator iterEnd = m_minigames.end();
	while (iter != iterEnd)
	{
		CMinigame* pMinigame = iter->second;
		CRY_ASSERT(pMinigame);

		const bool bResult = pMinigame->Init();
		CRY_ASSERT(bResult);
		if (!bResult)
		{
			bAllGamesLoaded = false;
			GameWarning("CMinigameManager::PreloadGameTypeResources: Failed to init minigame: %s", pMinigame->GetName());
		}

		++iter;
	}

	return bAllGamesLoaded;
}

//------------------------------------------------------------------------------------------------------------------------
void CMinigameManager::UnloadData()
{
	PreDelete();

	TMinigames::iterator iter = m_minigames.begin();
	const TMinigames::const_iterator iterEnd = m_minigames.end();
	while (iter != iterEnd)
	{
		CMinigame* pMinigame = iter->second;
		CRY_ASSERT(pMinigame);

		pMinigame->Deinit();
		
		++iter;
	}
}

//------------------------------------------------------------------------------------------------------------------------
void CMinigameManager::PreDelete()
{
	if (m_pMinigame)
	{
		m_pMinigame->ClearMinigameEventListeners();

		IFlashPlayer* pFlashPlayer = m_pMinigame->GetFlashPlayer();
		CRY_ASSERT(pFlashPlayer != NULL);
		m_pMinigame->DeinitFlashResources();
		m_pLoaderObject->Invoke0("unloadMinigame");
		if (pFlashPlayer)
		{
			pFlashPlayer->Advance(0.0f);
		}
		FE_FLASHOBJ_SAFERELEASE( m_pLoaderObject );
		m_pMinigame = NULL;
	}

	if (m_bUnloading)
	{
		m_bUnloading = false;
	}
}

//------------------------------------------------------------------------------------------------------------------------
bool CMinigameManager::LoadMinigame(const char* szMinigameName, IFlashPlayer* pFlashPlayer, const char* szCustomLoaderObjectPath, bool bUnloadOnWinLoss )
{
	CRY_ASSERT(szMinigameName != NULL);
	if (szMinigameName != NULL)
	{
		CRY_ASSERT(!IsMinigameActive() && !m_bUnloading);
		if (!IsMinigameActive() && !m_bUnloading)
		{
			TMinigames::iterator minigameIter = m_minigames.find(szMinigameName);
			if (minigameIter != m_minigames.end())
			{
				CMinigame* pFoundMinigame = minigameIter->second;
				CRY_ASSERT(pFoundMinigame);

				if (!pFoundMinigame->IsDataLoaded()) // Support on-demand loading to allow easy testing
				{
					bool bResult = pFoundMinigame->Init();
					if (!bResult)
					{
						GameWarning("CMinigameManager::LoadMinigame: Failed to init minigame: %s", pFoundMinigame->GetName());
						return false;
					}
				}

				const char* szFoundMinigameLoaderPath = NULL;

				if (szCustomLoaderObjectPath != NULL)
				{
					szFoundMinigameLoaderPath = szCustomLoaderObjectPath;
				}
				else
				{
					szFoundMinigameLoaderPath = pFoundMinigame->GetLoaderPath();
				}

				IFlashVariableObject* pLoaderObject = NULL;
				FE_FLASHVAROBJ_REG(pFlashPlayer, szFoundMinigameLoaderPath, m_pLoaderObject);

				const char* szFlashPath = pFoundMinigame->GetFlashPath();
				m_pLoaderObject->Invoke1("loadMinigame", szFlashPath);
				pFlashPlayer->Advance(0.0f);

				bool bResult = pFoundMinigame->InitFlashResources(pFlashPlayer);
				CRY_ASSERT(bResult);
				if (bResult)
				{
					bResult = pFoundMinigame->SetMainState(eMinigameState_Loading);
					if (bResult)
					{
						m_pMinigame = pFoundMinigame;
						pFoundMinigame->RegisterMinigameEventListener(this);
						m_bUnloadMinigameOnWinLoss = bUnloadOnWinLoss;
						return true;
					}
					else
					{
						GameWarning("CMinigameManager::LoadMinigame: Failed setting loading state for minigame: %s", pFoundMinigame->GetName());
					}
				}
				else
				{
					GameWarning("CMinigameManager::LoadMinigame: Failed to init from flash minigame: %s", pFoundMinigame->GetName());
				}

				FE_FLASHOBJ_SAFERELEASE( m_pLoaderObject );
			}
		}
	}

	return false;
}

//------------------------------------------------------------------------------------------------------------------------
void CMinigameManager::UnloadMinigame()
{
	if (m_pMinigame)
	{
		if (m_pMinigame->GetGameState() != eMinigameState_None)
		{
			m_pMinigame->SetMainState(eMinigameState_None);
		}
		m_bUnloading = true;
	}
}

//------------------------------------------------------------------------------------------------------------------------
void CMinigameManager::Pause(const bool bPause, const EMinigamePauseReason pauseReason)
{
	if (m_pMinigame)
	{
		m_pMinigame->Pause(bPause, pauseReason);
	}
}

//------------------------------------------------------------------------------------------------------------------------
bool CMinigameManager::IsPaused() const
{
	if (m_pMinigame)
	{
		return m_pMinigame->IsPaused();
	}

	return false;
}

//------------------------------------------------------------------------------------------------------------------------
bool CMinigameManager::OnInputEvent(const SInputEvent &rInputEvent)
{
	if (m_pMinigame)
	{
		return m_pMinigame->OnInputEvent(rInputEvent);
	}

	return false;
}

//------------------------------------------------------------------------------------------------------------------------
bool CMinigameManager::OnInputEventUI(const SInputEvent &rInputEvent)
{
	if (m_pMinigame)
	{
		return m_pMinigame->OnInputEventUI(rInputEvent);
	}

	return false;
}

//------------------------------------------------------------------------------------------------------------------------
bool CMinigameManager::OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent)
{
	if (m_pMinigame)
	{
		return m_pMinigame->OnAction(action, activationMode, value, inputEvent);
	}

	return false;
}

//------------------------------------------------------------------------------------------------------------------------
void CMinigameManager::OnHardwareMouseEvent(int iX,int iY,EHARDWAREMOUSEEVENT eHardwareMouseEvent, int wheelDelta)
{
	if (m_pMinigame)
	{
		return m_pMinigame->OnHardwareMouseEvent(iX, iY, eHardwareMouseEvent, wheelDelta);
	}
}

//------------------------------------------------------------------------------------------------------------------------
void CMinigameManager::OnControlSchemeChanged(const EControlScheme controlScheme)
{
	if (m_pMinigame)
	{
		m_pMinigame->OnControlSchemeChanged(controlScheme);
	}
}

void CMinigameManager::Update(float frameTime)
{
	if (IsMinigameActive())
	{
		CRY_ASSERT(!m_bUnloading); // Minigame state will be none when unloading
		m_pMinigame->Update(frameTime);
	}
	else
	{
		if (m_bUnloading)
		{
			PreDelete();
		}
	}
}

void CMinigameManager::Draw()
{
	if (IsMinigameActive())
	{
		return m_pMinigame->Draw();
	}
}

bool CMinigameManager::OnCommand(const char* command, const char* param)
{
	if (IsMinigameActive())
	{
		return m_pMinigame->OnCommand(command, param);
	}

	return false;
}

#if !defined(_RELEASE)

/*static*/ void CmdUnloadMinigame(IConsoleCmdArgs* pArgs)
{
	CMinigameManager* pMinigameManager = g_pGame->GetFlashMenu()->GetMinigameManager();
	CRY_ASSERT(pMinigameManager);
	CMinigame* pMinigame = pMinigameManager->GetMinigame();
	if (pMinigame)
	{
		pMinigameManager->UnloadMinigame();
	}
}

/*static*/ void CmdReloadMinigame(IConsoleCmdArgs* pArgs)
{
	ReloadMinigame();
}

/*static*/ void CmdPlayMinigame(IConsoleCmdArgs* pArgs)
{
	const int iArgCount = pArgs->GetArgCount();
	if (iArgCount < 2)
		return;

	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	CRY_ASSERT(pFlashFrontEnd);
	CMinigameManager* pMinigameManager = pFlashFrontEnd->GetMinigameManager();
	CRY_ASSERT(pMinigameManager != NULL);
	const char* szGameName = pArgs->GetArg(1);
	const char* szDifficulty = NULL;
	
	if (iArgCount >= 3)
	{
		szDifficulty = pArgs->GetArg(2);
	}

	if (!pMinigameManager->IsMinigameActive())
	{
		pMinigameManager->UnloadData();
		CMinigame* pMinigame = CMinigameLoaderPopup::LoadMinigame(szGameName, szDifficulty);
		if (!pMinigame)
		{
			GameWarning("CmdPlayMinigame: Failed loading minigame: %s", szGameName);
		}
	}
	else
	{
		ReloadMinigame();
	}
}

void ReloadMinigame()
{
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	CRY_ASSERT(pFlashFrontEnd);
	CMinigameManager* pMinigameManager = pFlashFrontEnd->GetMinigameManager();
	CRY_ASSERT(pMinigameManager != NULL);

	if (pMinigameManager->IsMinigameActive())
	{
		CMinigame* pMinigame = pMinigameManager->GetMinigame();
		CRY_ASSERT(pMinigame);
		if (pMinigame)
		{
			// Remember id to set back to difficulty that was playing
			TMinigameProgressiveIdStr idStr = pMinigame->GetSettings()->GetMainProgressiveSettingsId();

			pMinigame->DeinitSettings();
			pMinigame->InitSettings();
			pMinigame->SetMainState(eMinigameState_None);
			pMinigame->SetMainState(eMinigameState_Loading);

			const bool bResult = pMinigame->SetDifficultyByKey(idStr.c_str());
			CRY_ASSERT(bResult);
			if (bResult)
			{
				pMinigame->SetMainState(eMinigameState_Playing);
			}
			else
			{
				GameWarning("CmdPlayMinigame: Failed to set difficulty: %s ", idStr.c_str());
			}

			pMinigame->SetMainState(eMinigameState_Playing);
		}
	}
}

#endif //!defined(_RELEASE)
