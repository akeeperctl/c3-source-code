#include "StdAfx.h"
#include "MinigameLoaderPopup.h"

#include "Flash/Flash.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "IItemSystem.h"
#include "ItemSharedParams.h"
#include "GameActions.h"
#include <IFlashPlayer.h>
#include "FrontEnd/MinigameFramework/MinigameManager.h"

//////////////////////////////////////////////////////////////////////////

CMinigameLoaderPopup::CMinigameLoaderPopup()
: m_pPlayer(NULL)
, m_pRoot(NULL)
, m_flashPath("")
, m_bCloseOnNextUpdate(false)
{
	m_id = CryStringUtils::CalculateHash(GetName());
}

CMinigameLoaderPopup::~CMinigameLoaderPopup()
{
}

/*static*/ CMinigame* CMinigameLoaderPopup::LoadMinigame(const char* szMinigameName, const char* szMinigameDifficultyId)
{
	CRY_ASSERT(szMinigameName != NULL && szMinigameDifficultyId != NULL);
	if (szMinigameName != NULL && szMinigameDifficultyId != NULL)
	{
		CMinigameManager* pMinigameManager = g_pGame->GetFlashMenu()->GetMinigameManager();
		CRY_ASSERT(pMinigameManager);

		CRY_ASSERT(!pMinigameManager->IsMinigameActive());
		if (!pMinigameManager->IsMinigameActive())
		{
			CWarningsManager* pWarningsManager = g_pGame->GetWarnings();
			CRY_ASSERT(pWarningsManager);

			ICustomWarningPopUp* pCustomWarning = pWarningsManager->AddCustomWarningPopUp(GetPopupName());
			if (pCustomWarning)
			{
				CMinigameLoaderPopup* pMinigameLoaderPopup = static_cast<CMinigameLoaderPopup*>(pCustomWarning);
				CRY_ASSERT(pMinigameLoaderPopup);

				bool bResult = pMinigameManager->LoadMinigame(szMinigameName, pMinigameLoaderPopup->GetFlashPlayer());
				CRY_ASSERT(bResult);
				if (bResult)
				{
					CMinigame* pMinigame = pMinigameManager->GetMinigame();
					CRY_ASSERT(pMinigame);
					if (pMinigame)
					{
						bResult = pMinigame->SetDifficultyByKey(szMinigameDifficultyId);
						CRY_ASSERT(bResult);
						if (bResult)
						{
							bResult = pMinigame->SetMainState(eMinigameState_Playing);
							CRY_ASSERT(bResult);
							if (bResult)
							{
								bResult = pMinigame->RegisterMinigameEventListener(pMinigameLoaderPopup);
								CRY_ASSERT(bResult);
								if (bResult)
								{

									return pMinigame;
								}
							}
						}
						else
						{
							GameWarning("CMinigameLoaderPopup::LoadMinigame: Failed to load minigame difficulty: %s for minigame: %s", szMinigameDifficultyId, szMinigameName);
						}
					}
				}
				else
				{
					GameWarning("CMinigameLoaderPopup::LoadMinigame: Failed to minigame loading for: %s", szMinigameName);
				}

				// Only get here if failed, custom warning already created, ensure its closed
				pMinigameManager->UnloadMinigame();
				GameWarning("CMinigameLoaderPopup::LoadMinigame: Failed to load minigame, terminating popup");
				pWarningsManager->RemoveCustomWarningPopUp(GetPopupName());
			}
			else
			{
				GameWarning("CMinigameLoaderPopup::LoadMinigame: Failed to load custom warning popup: %s", GetPopupName());
			}
		}
		else
		{
			GameWarning("CMinigameLoaderPopup::LoadMinigame: Can't load minigame when already active");
		}
	}

	return NULL;
}

void CMinigameLoaderPopup::Init(IFlashPlayer* pPlayer)
{
}

void CMinigameLoaderPopup::PreDelete()
{
	CMinigameManager* pMinigameManager = g_pGame->GetFlashMenu()->GetMinigameManager();
	CRY_ASSERT(pMinigameManager);
	pMinigameManager->PreDelete();
}

void CMinigameLoaderPopup::InitFromXml(const IItemParamsNode* pXMLParams)
{
	m_flashPath = pXMLParams->GetAttribute("flashPath");
}

bool CMinigameLoaderPopup::AddWarningPopUp()
{
	bool bSuccessful = false;

	CRY_ASSERT(m_pPlayer==NULL);
	if (m_pPlayer)
	{
		RemoveWarningPopUp();
	}

	m_pPlayer = CFlash::CreateSafeFlashPlayerInstance(GetFlashPath());
	if(m_pPlayer)
	{
		g_pGame->GetWarnings()->InitPopupFlashPlayerInstance(m_pPlayer);
		Init(m_pPlayer);

		m_bCloseOnNextUpdate = false;
		bSuccessful = true;
	}

	return bSuccessful;
}

void CMinigameLoaderPopup::RemoveWarningPopUp()
{
	PreDelete();
	SAFE_RELEASE(m_pPlayer);
}

void CMinigameLoaderPopup::Update(float frameTime)
{
	if(m_bCloseOnNextUpdate)
	{
		Close();
		return;
	}
	if (m_pPlayer)
	{
		m_pPlayer->Advance(frameTime);
	}
}

void CMinigameLoaderPopup::Draw()
{
	CMinigameManager* pMinigameManager = g_pGame->GetFlashMenu()->GetMinigameManager();
	CRY_ASSERT(pMinigameManager);
	pMinigameManager->Draw();
}

void CMinigameLoaderPopup::OnCommand(const char* command, const char* param)
{
	CMinigameManager* pMinigameManager = g_pGame->GetFlashMenu()->GetMinigameManager();
	CRY_ASSERT(pMinigameManager);
	pMinigameManager->OnCommand(command, param);

	if(stricmp(command, "close")==0)
	{
		m_bCloseOnNextUpdate = true;
	}
}

bool CMinigameLoaderPopup::OnInputEvent(const SInputEvent &rInputEvent)
{
	CMinigameManager* pMinigameManager = g_pGame->GetFlashMenu()->GetMinigameManager();
	CRY_ASSERT(pMinigameManager);
	return pMinigameManager->OnInputEvent(rInputEvent);
}

bool CMinigameLoaderPopup::OnInputEventUI(const SInputEvent &rInputEvent)
{
	CMinigameManager* pMinigameManager = g_pGame->GetFlashMenu()->GetMinigameManager();
	CRY_ASSERT(pMinigameManager);
	return pMinigameManager->OnInputEventUI(rInputEvent);
}

void CMinigameLoaderPopup::OnMinigameEvent(const EMinigameEvent event)
{
	m_bCloseOnNextUpdate = true;
}

void CMinigameLoaderPopup::Close()
{
	CWarningsManager* pWarnings = g_pGame->GetWarnings();
	if( pWarnings )
	{
		pWarnings->RemoveCustomWarningPopUp(GetPopupName());
	}
}