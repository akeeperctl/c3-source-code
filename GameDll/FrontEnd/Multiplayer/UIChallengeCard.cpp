#include "StdAfx.h"
#include "ChallengeCardPopUp.h"

#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "Challenges/ChallengeManager.h"
#include "Challenges/PlayerChallengeCard.h"

#include "HUD/HUDUtils.h"

#include "Network/Lobby/GameLobby.h"

#include <IFlashPlayer.h>

//--------------------------------------------------------------------------------------------------------------

#define CCPU_FSCOMMAND_SET_GROUP						  "set_group"
#define CCPU_FSCOMMAND_SET_INDEX						  "set_index"

//--------------------------------------------------------------------------------------------------------------

CUIChallengeCard::CUIChallengeCard()
	: m_pChallengeRoot(NULL)
	, m_pLobbyStatusText(NULL)
	, m_pSquadStatusText(NULL)
	, m_currentGroup(-1)
	, m_currentIndex(-1)
{
	memset(m_pChallengesArrays, 0, sizeof(m_pChallengesArrays));
}

CUIChallengeCard::~CUIChallengeCard()
{
}

void CUIChallengeCard::PreDelete()
{
	FE_FLASHOBJ_SAFERELEASE(m_pChallengeRoot);
	FE_FLASHOBJ_SAFERELEASE(m_pLobbyStatusText);
	FE_FLASHOBJ_SAFERELEASE(m_pSquadStatusText);
	for(int i=0; i<Challenge::eCT_Max; ++i)
	{
		SAFE_RELEASE(m_pChallengesArrays[i]);
	}
}


void CUIChallengeCard::Init(IFlashPlayer* pFlashPlayer, const char* pRootPath)
{
	string formatStr;
	formatStr.Format("%sChallengeCard", pRootPath);
	FE_FLASHVAROBJ_REG(pFlashPlayer,	formatStr.c_str(), m_pChallengeRoot);

	formatStr.Format("%sChallengeCard.LobbyText", pRootPath);
	FE_FLASHVAROBJ_REG(pFlashPlayer,	formatStr.c_str(), m_pLobbyStatusText);

	formatStr.Format("%sChallengeCard.SquadText", pRootPath);
	FE_FLASHVAROBJ_REG(pFlashPlayer,	formatStr.c_str(), m_pSquadStatusText);

	formatStr.Format("%sChallengeCard.XPText", pRootPath);
	IFlashVariableObject * pXPText = NULL;
	FE_FLASHVAROBJ_REG(pFlashPlayer, formatStr.c_str(), pXPText);
	string xpString;
	CPlayerProgression * pProgression = CPlayerProgression::GetInstance();
	if (pProgression)
	{
		int xpToNext = pProgression->GetData(EPP_XPToNextRank);
		xpString = CHUDUtils::LocalizeString("@ui_xp_next_rank", string().Format("%d", xpToNext).c_str());
	}
	else
	{
		xpString = "";
	}
	pXPText->SetText(xpString.c_str());
	FE_FLASHOBJ_SAFERELEASE(pXPText);

	m_pLobbyStatusText->SetText("");
	m_pSquadStatusText->SetText("");

	IFlashVariableObject *pGroupChallengesArray = NULL;
	if (m_pChallengeRoot->GetMember("m_groupChallengesArr", pGroupChallengesArray))
	{
		for (int i=0; i<(int)Challenge::eCT_Max; ++i)
		{
			if (pGroupChallengesArray->GetElement(i, m_pChallengesArrays[i]))
			{
				m_pChallengesArrays[i]->ClearElements();
			}
			else
			{
				FrontendWarning("Failed to get group array for challenge %d", i);
			}
		}

		SAFE_RELEASE(pGroupChallengesArray);
	}
}

bool CUIChallengeCard::OnCommand(const char* command, const char* param)
{
	bool bHandled = true; // Note handled defaults to true

	// Flash always sets group & index together, with index coming after group.
	if (stricmp(command, CCPU_FSCOMMAND_SET_GROUP)==0)
	{
		const int currentGroup = atoi(param);
		m_currentGroup = currentGroup;
	}
	else	if (stricmp(command, CCPU_FSCOMMAND_SET_INDEX)==0)
	{
		const int currentIndex = atoi(param);
		m_currentIndex = currentIndex;

		// If challenge is valid, set it.
		if (m_currentGroup>=0 && m_currentIndex>=0) 
		{
			if(CChallengeManager* pChallengeManager = g_pGame->GetChallengeManager())
			{
				CPlayerChallengeCard& challengeCard = pChallengeManager->GetPlayerChallengeCard(); 
				challengeCard.SelectIndex((Challenge::EType)m_currentGroup, (uint)currentIndex);
			}
		}
	}
	else
	{
		bHandled = false;
	}

	return bHandled;
}




void CUIChallengeCard::UpdateDisplay(IFlashPlayer* pFlashPlayer)
{
	if (pFlashPlayer && m_pChallengesArrays[0])
	{
		// Grab the player challenge card, so we can see their current challenges (e.g. 3 chance, 3 social, 1 squad, 1 lobby)
		CChallengeManager* pChallengeManager = g_pGame->GetChallengeManager(); 
		bool bShowAnimations = false;
		if(pChallengeManager)
		{
			CreateFlashObjectFromSelectedChallenge(pFlashPlayer, pChallengeManager, Challenge::eCT_Social);
			CreateFlashObjectFromSelectedChallenge(pFlashPlayer, pChallengeManager, Challenge::eCT_Chance);
			CreateFlashObjectFromSelectedChallenge(pFlashPlayer, pChallengeManager, Challenge::eCT_Squad);
			CreateFlashObjectFromSelectedChallenge(pFlashPlayer, pChallengeManager, Challenge::eCT_Lobby);
		}

		// Update Flash
		m_pChallengeRoot->Invoke0("ChallengesUpdated");

		// Select current challenges
		if(pChallengeManager)
		{
			CPlayerChallengeCard& challengeCard = pChallengeManager->GetPlayerChallengeCard(); 
			bShowAnimations = pChallengeManager->UIShouldShowChallenges();
			if (bShowAnimations)
			{
				pChallengeManager->UIClearShownChallenges(); // Only show once
			}

			SelectCurrentChallenge(challengeCard, Challenge::eCT_Social);
			SelectCurrentChallenge(challengeCard, Challenge::eCT_Chance);
			SelectCurrentChallenge(challengeCard, Challenge::eCT_Squad);
			SelectCurrentChallenge(challengeCard, Challenge::eCT_Lobby);
		}


		m_pChallengeRoot->Invoke1("UpdateFirstHighlight", bShowAnimations);
	}
}

void CUIChallengeCard::SelectCurrentChallenge(const CPlayerChallengeCard& challengeCard, const Challenge::EType challengeType) const
{
	if(const SSelectableArray* pSelectableArray = challengeCard.GetChallengeArray(challengeType))
	{
		SFlashVarValue selectArgs[2] = { (int)challengeType, pSelectableArray->m_selectedIndex };
		m_pChallengeRoot->Invoke("SelectRow", selectArgs, 2);
	}
}

void CUIChallengeCard::CreateFlashObjectFromSelectedChallenge(IFlashPlayer* pPlayer, CChallengeManager *pChallengeMgr, const Challenge::EType challengeType) const
{
	bool bSkipSquad = false;
	if (challengeType == Challenge::eCT_Squad)
	{
		CGameLobby *pGameLobby = g_pGame->GetGameLobby();
		bSkipSquad = !pGameLobby || !pGameLobby->IsCurrentlyInSession();
	}

	if (pChallengeMgr)
	{
		const CPlayerChallengeCard& challengeCard = pChallengeMgr->GetPlayerChallengeCard(); 
		if(const SSelectableArray* pSelectableArray = challengeCard.GetChallengeArray(challengeType))
		{
			bool bHasChallenge = false;

			if (!bSkipSquad)
			{
				IFlashVariableObject *pNewObject = NULL;
				const int numArray = pSelectableArray->m_array.size();
				for (int i=0; i<numArray; ++i)
				{
					if (pPlayer->CreateObject("Object", NULL, 0, pNewObject))
					{
						const CChallenge* pChallenge = pSelectableArray->m_array[i];
						if (pChallenge)
						{
							Challenge::CreateFlashObjectFromChallenge(pChallenge, pNewObject, false);
							bHasChallenge = true;
	
							if (i < (int)pSelectableArray->m_arrayOld.size())
							{
								const CChallenge* pChallengeOld = pSelectableArray->m_arrayOld[i];
								if (pChallengeOld)
								{
									IFlashVariableObject *pNewObjectLastChallenge = NULL;
									if (pPlayer->CreateObject("Object", NULL, 0, pNewObjectLastChallenge))
									{
										Challenge::CreateFlashObjectFromChallenge(pChallengeOld, pNewObjectLastChallenge);
										pNewObject->SetMember("m_lastChallenge", pNewObjectLastChallenge);
										pNewObject->SetMember("m_lastChallengeState", pChallengeOld->GetStatus());
	
										SAFE_RELEASE(pNewObjectLastChallenge);
									}
								}
							}
							
							CRY_ASSERT(challengeType < Challenge::eCT_Max);
							m_pChallengesArrays[(int)challengeType]->PushBack(pNewObject);
						}
						pNewObject->Release();
					}
				}
			}

			if (challengeType==Challenge::eCT_Lobby && !bHasChallenge)
			{
				m_pLobbyStatusText->SetText("@ca_no_lobby");
			}

			if (challengeType==Challenge::eCT_Squad && !bHasChallenge)
			{
				m_pSquadStatusText->SetText("@ca_no_squad");
			}
		}
	}
}

//--------------------------------------------------------------------------------------------------------------
