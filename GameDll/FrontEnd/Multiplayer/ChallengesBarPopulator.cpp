#include "StdAfx.h"

#include "ChallengesBarPopulator.h"
#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "Challenges/ChallengeManager.h"

#include "Network/Lobby/GameLobby.h"

#include "IFlashPlayer.h"

using namespace Challenge;

CChallengesBarPopulator::CChallengesBarPopulator()
	: m_pFlashPlayer(NULL)
	, m_pRoot(NULL)
	, m_pChallengesArr(NULL)
{
}

CChallengesBarPopulator::~CChallengesBarPopulator()
{
	Clear();
}

void CChallengesBarPopulator::Clear()
{
	m_pFlashPlayer = NULL;
	m_pRoot = NULL;
	m_pChallengesArr = NULL;
}

void CChallengesBarPopulator::SetFlashObjects(IFlashPlayer * pPlayer, IFlashVariableObject * pRoot, IFlashVariableObject * pChallengesArr)
{
	m_pFlashPlayer = pPlayer;
	m_pRoot = pRoot;
	m_pChallengesArr = pChallengesArr;
}

bool CChallengesBarPopulator::UpdateChallengesBar(bool bCompactVersion, bool bShowNullTasks, bool bShowProgress)
{
	bool bChallengesAvailable = false;
	if (m_pFlashPlayer && m_pRoot && m_pChallengesArr)
	{
		m_pChallengesArr->ClearElements();
#ifndef _RELEASE
		CHUD* pHUD = g_pGame->GetHUD();
		const int useTestData = pHUD ? pHUD->GetCVars()->menu_useTestData : 0;
		if (useTestData)
		{
			for (int i=0; i<useTestData; ++i)
			{
				IFlashVariableObject *pNewObject = NULL;
				if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
				{
					pNewObject->SetMember("m_displayName", string().Format("Challenge%d", i).c_str());
					pNewObject->SetMember("m_description", (i%2)?"Blah blah blah":"Yah dee yar yar");
					pNewObject->SetMember("m_time", "10min");
					pNewObject->SetMember("m_xp", "1000 XP");

					m_pChallengesArr->PushBack(pNewObject);

					pNewObject->Release();

					bChallengesAvailable = true;
				}
			}
		}
		else
#endif //~_RELEASE
		{
			// Grab the player challenge card, so we can see their current challenges (e.g. 3 chance, 3 social, 1 lobby)
			CChallengeManager* pChallengeManager = g_pGame->GetChallengeManager(); 
			if(pChallengeManager && pChallengeManager->CanDoChallenges())
			{
				// Display only the player's *selected* chance/social + lobby challenge
				CreateFlashObjectFromSelectedChallenge(pChallengeManager, eCT_Social, bShowNullTasks, bShowProgress);
				CreateFlashObjectFromSelectedChallenge(pChallengeManager, eCT_Chance, bShowNullTasks, bShowProgress);
				CreateFlashObjectFromSelectedChallenge(pChallengeManager, eCT_Squad, bShowNullTasks, bShowProgress);
				CreateFlashObjectFromSelectedChallenge(pChallengeManager, eCT_Lobby, bShowNullTasks, bShowProgress);
				bChallengesAvailable = true;
			}
		}

		// Update Display - Compact version is 1 row and animates between challenges. Rows version shows them all in one.
		m_pRoot->Invoke0(bCompactVersion ? "UpdateChallengesAnim" : "UpdateChallengesRows");
	}

	return bChallengesAvailable;
}


void CChallengesBarPopulator::CreateFlashObjectFromSelectedChallenge(CChallengeManager* pChallengeManager, const Challenge::EType challengeType, bool bShowNullTasks, bool bShowProgress) const
{
	if (challengeType == Challenge::eCT_Squad)
	{
		CGameLobby *pGameLobby = g_pGame->GetGameLobby();
		if(!pGameLobby || !pGameLobby->IsCurrentlyInSession())
		{
			return;
		}
	}

	if (pChallengeManager)
	{
		const CPlayerChallengeCard& challengeCard = pChallengeManager->GetPlayerChallengeCard(); 
		if(const SSelectableArray* pSelectableArray = challengeCard.GetChallengeArray(challengeType))
		{
			const CChallenge* pChallenge = pSelectableArray->GetSelected();
			if (pChallenge || bShowNullTasks)
			{
				IFlashVariableObject *pNewObject = NULL;
				if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
				{
					if(pChallenge)
					{
						if(pChallenge->Enabled())
						{
							Challenge::CreateFlashObjectFromChallenge(pChallenge, pNewObject);
						}
						else
						{
							Challenge::CreateFlashObjectFromDisabledChallenge(pChallenge, pNewObject);
						}
					}
					else
					{
						// Null challenge (this can validly happen e.g. a lobby challenge isn't handed out till the first match has been completed)
						Challenge::CreateFlashObjectFromNULLChallenge(pSelectableArray, pNewObject, challengeType);
					}

					bShowProgress = (pChallenge && pChallengeManager->CanProgressChallenges() && bShowProgress);
					pNewObject->SetMember("m_bShowProgress", bShowProgress);

					m_pChallengesArr->PushBack(pNewObject);
					pNewObject->Release();
				}
			}
		}
	}
}