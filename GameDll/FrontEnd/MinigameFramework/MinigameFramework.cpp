#include "StdAfx.h"

#include "FrontEnd/MinigameFramework/MinigameFramework.h"

#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "GameActions.h"

//////////////////////////////////////////////////////////////////////////

//------------------------------------------------------------------------------------------------------------------------
CMinigame::CMinigame()
	: m_gameEventListeners(1)
	, m_pSettings(NULL)
	, m_pFlashPlayer(NULL)
	, m_pRoot(NULL)
	, m_gameState(eMinigameState_None)
	, m_curControlScheme(eControlScheme_NotSpecified)
	, m_iGameStage(0)
	, m_iPauseReasons(0)
	, m_bDataLoaded(false)
	, m_bPaused(false)
{
}

//------------------------------------------------------------------------------------------------------------------------
CMinigame::~CMinigame()
{
	ClearMinigameEventListeners();
}

//------------------------------------------------------------------------------------------------------------------------
bool CMinigame::Init()
{
	const bool bResult = InitSettings();
	CRY_ASSERT(bResult);
	if (!bResult)
	{
		GameWarning("CMinigame::Init: Failed loading settings data");
		return false;
	}

	m_bDataLoaded = true;

	return true;
}

//------------------------------------------------------------------------------------------------------------------------
bool CMinigame::InitFlashResources(IFlashPlayer* pFlashPlayer)
{
	CRY_ASSERT(m_bDataLoaded && pFlashPlayer != NULL);
	if (pFlashPlayer && m_bDataLoaded)
	{
		pFlashPlayer->AddRef();
		m_pFlashPlayer = pFlashPlayer;
		return true;
	}

	return false;
}

//------------------------------------------------------------------------------------------------------------------------
void CMinigame::Deinit()
{
	DeinitFlashResources();
	DeinitSettings();
	m_bDataLoaded = false;
	ClearMinigameEventListeners();
}

//------------------------------------------------------------------------------------------------------------------------
void CMinigame::DeinitFlashResources()
{
	SetMainState(eMinigameState_None); // To be safe

	FE_FLASHOBJ_SAFERELEASE(m_pRoot);
	SAFE_RELEASE(m_pFlashPlayer);
}

//------------------------------------------------------------------------------------------------------------------------
bool CMinigame::RegisterMinigameEventListener(IMinigameEventListener* pListener)
{
	return m_gameEventListeners.Add(pListener);
}

//------------------------------------------------------------------------------------------------------------------------
bool CMinigame::UnregisterMinigameEventListener(IMinigameEventListener* pListener)
{
	if (m_gameEventListeners.Contains(pListener))
	{
		m_gameEventListeners.Remove(pListener);
		return true;
	}
	
	GameWarning("CMinigame::UnregisterMinigameEventListener: Listener isn't registered");
	return false;
}

//------------------------------------------------------------------------------------------------------------------------
void CMinigame::ClearMinigameEventListeners()
{
	m_gameEventListeners.Clear();
}

//------------------------------------------------------------------------------------------------------------------------
void CMinigame::SendMinigameEvent(const EMinigameEvent event)
{
	for (TMinigameEventListeners::Notifier notifier(m_gameEventListeners); notifier.IsValid(); notifier.Next())
	{
		notifier->OnMinigameEvent(event);
	}
}

//------------------------------------------------------------------------------------------------------------------------
void CMinigame::OnControlSchemeChanged(const EControlScheme controlScheme)
{
	m_curControlScheme = controlScheme;
}

//------------------------------------------------------------------------------------------------------------------------
bool CMinigame::OnCommand(const char* command, const char* param)
{
	if (stricmp(command, "mg_playgame")==0) // Can be called from loadGame AS function
	{
		SetMainState(eMinigameState_Playing);
		return true;
	}
	else if (stricmp(command, "mg_wincomplete")==0)
	{
		OnWonCompleted();
		return true;
	}
	else if (stricmp(command, "mg_losecomplete")==0)
	{
		OnLoseCompleted();
		return true;
	}

	return false;
}

//------------------------------------------------------------------------------------------------------------------------
bool CMinigame::SetDifficultyByKey(const char* szKey)
{
	if (m_bDataLoaded)
	{
		CRY_ASSERT(m_pSettings != NULL);
		char tempStr[MINIGAME_PROGRESSIVE_IDSTR_SIZE] = "";
		bool bResult = m_pSettings->SetMainProgressiveSettings(szKey);
		if (bResult)
		{
			return true;
		}
	}

	GameWarning("CMinigame::SetDifficultyByKey: Failed to set difficulty setting: %s", szKey);
	return false;
}

//------------------------------------------------------------------------------------------------------------------------
bool CMinigame::SetDifficultyByIndex(const int iIndex)
{
	if (m_bDataLoaded)
	{
		CRY_ASSERT(m_pSettings != NULL);
		bool bResult = m_pSettings->SetMainProgressiveSettingsByIndex(iIndex);
		if (bResult)
		{
			return true;
		}
	}

	GameWarning("CMinigame::SetDifficultyByKey: Failed to set difficulty setting for index: %d", iIndex);
	return false;
}

//------------------------------------------------------------------------------------------------------------------------
bool CMinigame::SetDifficulty(const int iDifficulty)
{
	char tempStr[MINIGAME_PROGRESSIVE_IDSTR_SIZE] = "";
	return SetDifficultyByKey(itoa(iDifficulty, tempStr, 10));
}

//------------------------------------------------------------------------------------------------------------------------
void CMinigame::SetMinigameInputBlocking(const bool bEnable)
{
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	CRY_ASSERT(pFlashFrontEnd);
	IActionMapManager *pActionMapManager = gEnv->pGame->GetIGameFramework()->GetIActionMapManager();
	CRY_ASSERT(pActionMapManager != NULL);

	if (bEnable)
	{
		// After this point, only minigame actions are accepted
		if (pFlashFrontEnd->IsMenuActive())
		{
			g_pGameActions->FilterMinigameInMenu()->Enable(true);
		}
		else
		{
			g_pGameActions->FilterMinigame()->Enable(true);
		}
		
		pActionMapManager->ReleaseFilteredActions();
	}
	else
	{
		g_pGameActions->FilterMinigame()->Enable(false);
		g_pGameActions->FilterMinigameInMenu()->Enable(false);
		pActionMapManager->ReleaseFilteredActions();
	}
}

void CMinigame::OnUnload()
{
	if (m_pRoot)
	{
		m_pRoot->Invoke0("onUnload");
	}
}

//------------------------------------------------------------------------------------------------------------------------
bool CMinigame::SetMainState(const EMinigameState state)
{
	if (m_gameState != state)
	{
		m_gameState = state;

		switch (state)
		{
		case eMinigameState_None:
			{
				m_pSettings->Reset();
				SetMinigameInputBlocking(false);
				m_pRoot->SetVisible(false);
				m_iGameStage = 0;
				m_iPauseReasons = 0;
				OnUnload();
			}
			break;
		case eMinigameState_Loading:
			{
				// Need to assign initial control scheme since only gets assigned from callback if minigame is playing
				m_curControlScheme = g_pGame->GetFlashMenu()->GetCurControlScheme();

				SetMinigameInputBlocking(true);
				m_pRoot->SetVisible(true);
				m_pRoot->Invoke0("loadGame"); // Executes any loading code on flash file
			}
			break;
		case eMinigameState_Playing:
			{
				CRY_ASSERT(IsInited());
				if (!IsInited())
				{
					GameWarning("CMinigame::SetMainState: Unable to play, not fully inited");
					return false;
				}
			}
			break;
		case eMinigameState_Won:
			{
				m_pRoot->Invoke0("startWinAnimations");
			}
			break;
		case eMinigameState_Lost:
			{
				m_pRoot->Invoke0("startLoseAnimations");
			}
			break;
		}

		return true;
	}
	
	return false;
}

//------------------------------------------------------------------------------------------------------------------------
void CMinigame::Pause(const bool bPause, const EMinigamePauseReason pauseReason)
{
	int iPauseReasons = m_iPauseReasons;
	if (bPause)
	{
		iPauseReasons |= pauseReason;
	}
	else
	{
		iPauseReasons &= ~pauseReason;
	}
	m_iPauseReasons = iPauseReasons;

	const bool bActuallyPaused = iPauseReasons > 0;
	if (m_bPaused != bActuallyPaused)
	{
		m_bPaused = bActuallyPaused;

		SetMinigameInputBlocking(!bActuallyPaused);
		IActionMapManager* pActionMapManager = g_pGame->GetIGameFramework()->GetIActionMapManager();
		if (pActionMapManager)
		{
			pActionMapManager->EnableActionMap("minigame", !bActuallyPaused);
		}
		m_pRoot->SetVisible(!bActuallyPaused);
	}
}

//------------------------------------------------------------------------------------------------------------------------
void CMinigame::SetGameStage(const int iStage)
{
	if (m_iGameStage != iStage)
	{
		m_iGameStage = iStage;
	}
}

//------------------------------------------------------------------------------------------------------------------------
void CMinigame::OnWonCompleted()
{
	SendMinigameEvent(eMinigameEvent_Won);
}

//------------------------------------------------------------------------------------------------------------------------
void CMinigame::OnLoseCompleted()
{
	SendMinigameEvent(eMinigameEvent_Lost);
}

//////////////////////////////////////////////////////////////////////////
