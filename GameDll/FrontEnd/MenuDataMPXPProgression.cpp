#include "StdAfx.h"

#include "FrontEnd/MenuDataMPXPProgression.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "PlayerProgression.h"
#include "PersistantStats.h"
#include "AfterMatchAwards.h"
#include "DogTagProgression.h"
#include "IFlashPlayer.h"
#include "HUD/Objects/DogTagFlashObject.h"
#include "Challenges/ChallengeManager.h"
#include "ItemSharedParams.h"
#include "SkillAssessments.h"
#include "Network/Lobby/GameLobby.h"

#include "HUD/HUD.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDUtils.h"

//////////////////////////////////////////////////////////////////////////

CMenuMPXPProgression::CMenuMPXPProgression()
	: m_pFlashPlayer(NULL)
	, m_pRoot(NULL)
	, m_pRankInfoArray(NULL)
	, m_pConveyorObjects(NULL)
	, m_firstTimeShown(true)
	, m_rankedGame(true)
{
}

CMenuMPXPProgression::~CMenuMPXPProgression()
{
}

void CMenuMPXPProgression::Announce(IFlashPlayer* pPlayer)
{
	CGameLobby * pLobby = g_pGame->GetGameLobby();
	if (pLobby && !pLobby->IsRankedGame())
	{
		m_rankedGame = false;
	}

	pPlayer->Advance(0.f);

	FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, m_pRoot);
	FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("m_rankInfo"), m_pRankInfoArray);
	FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("m_conveyorObjects"), m_pConveyorObjects);

	m_pFlashPlayer = pPlayer;

	UpdateDisplay();
}

void CMenuMPXPProgression::Close()
{
	FE_FLASHOBJ_SAFERELEASE(m_pRoot);
	
	FE_FLASHOBJ_SAFERELEASE(m_pRankInfoArray);
	FE_FLASHOBJ_SAFERELEASE(m_pConveyorObjects);
}


void CMenuMPXPProgression::UpdateDisplay()
{
	if (m_pFlashPlayer)
	{
		int shownXP = 0;

		// Rank info
		UpdateRankInformation();

		// Conveyor
		m_pConveyorObjects->ClearElements();

#if defined (EVENT_ENTITLE_DOGTAG)
		if( CDLCManager* pDLCMan = g_pGame->GetDLCManager() )
		{
			if( pDLCMan->ShouldGiveEventEntitlement() ) 
			{
				SendEventDogtagObject();
			}
		}
#endif

		shownXP += SendMatchObjects();
		shownXP += SendSkillAssessmentObjects();
		shownXP += SendChallengeObjects();
		SendAwardObjects();

		m_pRoot->Invoke0("StartXPBreakdown");

		if (!m_firstTimeShown)
		{
			m_pRoot->Invoke0("forceEndState");
		}

#if IS_HUD_DEV
		if (CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance())
		{
			int actualXP = pPlayerProgression->GetData(EPP_XPLastMatch);

			if (actualXP != shownXP)
			{
				CryLog("WARNING: We have earned %dXP on last match but the endgame breakdown shows %d", actualXP, shownXP);
			}
		}
#endif
	}
}

IFlashVariableObject* CMenuMPXPProgression::CreateConveyorFlashObject(const EConveryorObjectType conveyorType)
{
	IFlashVariableObject *pNewObject = NULL;
	if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
	{
		pNewObject->SetMember("m_type", (int)conveyorType);
	}

	return pNewObject; // DON'T FORGET THE OBJECT MUST BE RELEASED!
}

int CMenuMPXPProgression::SendMatchObjects()
{
	if (!m_rankedGame)
	{
		return 0;
	}

	int earnedXP = 0;

	if (CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance())
	{
		int matchScore = pPlayerProgression->GetData(EPP_MatchScore);
		int matchBonus = pPlayerProgression->GetData(EPP_MatchBonus);
		int skillKillXP = pPlayerProgression->GetData(EPP_SkillKillXP);

#if !defined(_RELEASE)
		if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_useTestData == 1)
		{
			matchScore = 3500;
			skillKillXP = 300;
			matchBonus = 500;
		}
		else if(g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_useTestData == 2)
		{
			matchScore = 100000;
			skillKillXP = 10100;
			matchBonus = 2300;
		}
		else if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_useTestData == 4)
		{
			matchScore = 0;
			skillKillXP = 0;
			matchBonus = 0;
		}
#endif

		if (matchScore > 0)
		{
			if (IFlashVariableObject *pMatchScoreObject = CreateConveyorFlashObject(eCOT_MatchScore))
			{
				pMatchScoreObject->SetMember("m_title", "@ui_mp_xpprog_title_match_score");
				pMatchScoreObject->SetMember("m_subtitle", "");
				pMatchScoreObject->SetMember("m_description", "");
				pMatchScoreObject->SetMember("m_xp", matchScore);
				m_pConveyorObjects->PushBack(pMatchScoreObject);
				SAFE_RELEASE(pMatchScoreObject);

				earnedXP += matchScore;
			}
		}

		if (matchBonus>0)
		{
			if (IFlashVariableObject *pMatchBonusObject = CreateConveyorFlashObject(eCOT_MatchBonus))
			{
				pMatchBonusObject->SetMember("m_title", "@ui_mp_xpprog_title_match_bonus"); 
				pMatchBonusObject->SetMember("m_subtitle", "");
				pMatchBonusObject->SetMember("m_description", "");
				pMatchBonusObject->SetMember("m_xp", matchBonus);
				m_pConveyorObjects->PushBack(pMatchBonusObject);
				SAFE_RELEASE(pMatchBonusObject);

				earnedXP += matchBonus;
			}
		}

		
		if (skillKillXP>0)
		{
			if (IFlashVariableObject *pMatchSkillKillsObject = CreateConveyorFlashObject(eCOT_SkillKills))
			{
				pMatchSkillKillsObject->SetMember("m_title", "@ui_mp_xpprog_title_skill_kills"); 
				pMatchSkillKillsObject->SetMember("m_subtitle", "");
				pMatchSkillKillsObject->SetMember("m_description", "");
				pMatchSkillKillsObject->SetMember("m_xp", skillKillXP);
				m_pConveyorObjects->PushBack(pMatchSkillKillsObject);
				SAFE_RELEASE(pMatchSkillKillsObject);

				earnedXP += skillKillXP;
			}
		}
	}

	return earnedXP;
}

int CMenuMPXPProgression::SendSkillAssessmentObjects()
{
	if (!m_rankedGame)
	{
		return 0;
	}

	int earnedXP = 0;

#if !defined(_RELEASE)
	if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_useTestData
		&& (g_pGame->GetHUD()->GetCVars()->menu_useTestData != 4))
	{
		if (IFlashVariableObject *pSkillAssessmentObject = CreateConveyorFlashObject(eCOT_SkillAssessmentWeapon))
		{
			pSkillAssessmentObject->SetMember("m_title", "@ui_mp_xpprog_title_skill_assessment");
			pSkillAssessmentObject->SetMember("m_subtitle", "SCAR LEVEL 5");
			pSkillAssessmentObject->SetMember("m_description", "Killed 20 enemies with the SCAR");
			pSkillAssessmentObject->SetMember("m_xp", 1000);
			
			IFlashVariableObject * pNewUnlockObject = NULL;
			if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewUnlockObject))
			{
				CItemSharedParams * pSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters("SniperScope", false);
				const char * pDisplayName = pSharedParams->params.display_name.c_str();
				pNewUnlockObject->SetMember("m_name", "SniperScope");
				pNewUnlockObject->SetMember("m_displayName", pSharedParams->params.display_name.c_str());
				pNewUnlockObject->SetMember("m_type", eUT_Weapon);

				pSkillAssessmentObject->SetMember("m_unlock", pNewUnlockObject);

				SAFE_RELEASE(pNewUnlockObject);
			}


			m_pConveyorObjects->PushBack(pSkillAssessmentObject);
			SAFE_RELEASE(pSkillAssessmentObject);

			earnedXP += 1000;
		}

		if (IFlashVariableObject *pSkillAssessmentObject = CreateConveyorFlashObject(eCOT_SkillAssessmentWeapon))
		{
			pSkillAssessmentObject->SetMember("m_title", "@ui_mp_xpprog_title_skill_assessment");
			pSkillAssessmentObject->SetMember("m_subtitle", "Mobility");
			pSkillAssessmentObject->SetMember("m_description", "Completed whatever this perk requires");
			pSkillAssessmentObject->SetMember("m_xp", 1000);

			IFlashVariableObject * pNewUnlockObject = NULL;
			if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewUnlockObject))
			{
				pNewUnlockObject->SetMember("m_name", "Mobility");
				pNewUnlockObject->SetMember("m_displayName", "Mobility Tier 2");
				pNewUnlockObject->SetMember("m_tier", 2);
				pNewUnlockObject->SetMember("m_type", eUT_Perk);

				pSkillAssessmentObject->SetMember("m_unlock", pNewUnlockObject);

				SAFE_RELEASE(pNewUnlockObject);
			}


			m_pConveyorObjects->PushBack(pSkillAssessmentObject);
			SAFE_RELEASE(pSkillAssessmentObject);

			earnedXP += 1000;
		}

		if (IFlashVariableObject *pSkillAssessmentObject = CreateConveyorFlashObject(eCOT_SkillAssessment))
		{
			pSkillAssessmentObject->SetMember("m_title", "@ui_mp_xpprog_title_skill_assessment");
			pSkillAssessmentObject->SetMember("m_subtitle", "Some Skill Assessment");
			pSkillAssessmentObject->SetMember("m_description", "Some description");
			pSkillAssessmentObject->SetMember("m_icon", "@sa_fun_category");
			pSkillAssessmentObject->SetMember("m_xp", 1001);
			m_pConveyorObjects->PushBack(pSkillAssessmentObject);
			SAFE_RELEASE(pSkillAssessmentObject);

			earnedXP += 1001;
		}
	} 
	else
#endif
	{
		const CSkillAssessments * pSkillAssessments = g_pGame->GetSkillAssessments();
	
		if (pSkillAssessments)
		{
			const CSkillAssessments::TEarnedAssessmentMatchVector &earnedAssessmentsVector = pSkillAssessments->GetEarnedAssessmentMatchVector();
	
			CSkillAssessments::TEarnedAssessmentMatchVector::const_iterator it = earnedAssessmentsVector.begin();
			CSkillAssessments::TEarnedAssessmentMatchVector::const_iterator endit = earnedAssessmentsVector.end();
	
			while(it != endit)
			{
				const CSkillAssessments::SReward * pReward = UnlockReward(it->m_pRewards);

				if (pReward)
				{
					if (IFlashVariableObject *pSkillAssessmentObject = CreateConveyorFlashObject(eCOT_SkillAssessmentWeapon))
					{
						pSkillAssessmentObject->SetMember("m_title", "@ui_mp_xpprog_title_skill_assessment");
						pSkillAssessmentObject->SetMember("m_subtitle", it->m_name.c_str());
						pSkillAssessmentObject->SetMember("m_description", it->m_desc.c_str());
						pSkillAssessmentObject->SetMember("m_xp", it->m_earnedXP);
						m_pConveyorObjects->PushBack(pSkillAssessmentObject);

						IFlashVariableObject * pNewUnlockObject = NULL;
						if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewUnlockObject))
						{
							if (pReward->m_type == CSkillAssessments::eRT_Unlock)
							{
								const SUnlock * pUnlock = pSkillAssessments->GetUnlockByIndex(pReward->m_param);

								CryFixedStringT<64> attachmentName = pUnlock->m_name;
								int pos = attachmentName.find('.');
								if (pos != CryFixedStringT<64>::npos)
								{
									attachmentName = attachmentName.substr(pos+1);
								}
								CItemSharedParams * pSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(attachmentName.c_str(), false);
								if (pSharedParams)
								{
									pNewUnlockObject->SetMember("m_name", attachmentName.c_str());
									pNewUnlockObject->SetMember("m_displayName", pSharedParams->params.display_name.c_str());
									pNewUnlockObject->SetMember("m_type", eUT_Weapon);
								}
							}
							else if (pReward->m_type == CSkillAssessments::eRT_PerkUnlock)
							{
								CPerkManager * pPerkManager = CPerkManager::GetInstance();

								if (pPerkManager)
								{
									EPerks perk;
									int tier;
									pReward->GetPerkAndTierReward(perk, tier);
									const SPerkData * pPerkData = pPerkManager->GetPerkData(perk);
									
									if (pPerkData)
									{
										pNewUnlockObject->SetMember("m_name", pPerkData->GetIDName());
										pNewUnlockObject->SetMember("m_displayName", it->m_level.c_str());
										pNewUnlockObject->SetMember("m_tier", tier);
										pNewUnlockObject->SetMember("m_type", eUT_Perk);
									}
								}
							}
							else if (pReward->m_type == CSkillAssessments::eRT_Dogtag)
							{
								int style = pReward->SDogtagUnlock.m_dtStyle;
								CRY_ASSERT( style > CDogtag::SStyle::INVALID && style < CDogtag::SStyle::NUM );
								int id = pReward->SDogtagUnlock.m_dtId;
								CRY_ASSERT( id >= 0 && id < DTP_MAX_DOGTAGS_PER_STYLE );
								char  name[64] = { 0 };
								CDogTagProgression::GetInstance()->GetName( (CDogtag::SStyle::EEnum)style, id, name, sizeof(name));

								pNewUnlockObject->SetMember( "m_name", id );
								pNewUnlockObject->SetMember( "m_displayName", name );
								pNewUnlockObject->SetMember( "m_type", eUT_Dogtag );
								pNewUnlockObject->SetMember( "m_special", 0.0 );
								pNewUnlockObject->SetMember( "m_skin", id );
								pNewUnlockObject->SetMember( "m_style", style);
							}

							pSkillAssessmentObject->SetMember("m_unlock", pNewUnlockObject);
							SAFE_RELEASE(pNewUnlockObject);
						}

						SAFE_RELEASE(pSkillAssessmentObject);

						earnedXP += it->m_earnedXP;
					}
				} 
				else
				{
					if (IFlashVariableObject *pSkillAssessmentObject = CreateConveyorFlashObject(eCOT_SkillAssessment))
					{
						pSkillAssessmentObject->SetMember("m_title", "@ui_mp_xpprog_title_skill_assessment");
						pSkillAssessmentObject->SetMember("m_subtitle", it->m_name.c_str());
						pSkillAssessmentObject->SetMember("m_description", it->m_desc.c_str());
						pSkillAssessmentObject->SetMember("m_xp", it->m_earnedXP);
						pSkillAssessmentObject->SetMember("m_icon", it->m_icon.c_str());

						m_pConveyorObjects->PushBack(pSkillAssessmentObject);
						SAFE_RELEASE(pSkillAssessmentObject);
		
						earnedXP += it->m_earnedXP;
					}
				}
	
				++it;
			}
		}
	}

	return earnedXP;
}

int CMenuMPXPProgression::SendChallengeObjects()
{
	if (!m_rankedGame)
	{
		return 0;
	}

	int earnedXP = 0;

	CChallengeManager* pChallengeManager = g_pGame->GetChallengeManager(); 
	if(pChallengeManager && pChallengeManager->CanDoChallenges())
	{
		const CPlayerChallengeCard& challengeCard = pChallengeManager->GetPlayerChallengeCard(); 
		for (int challengeType=0; challengeType<(int)Challenge::eCT_Max; ++challengeType)
		{
			if(const SSelectableArray* pSelectableArray = challengeCard.GetChallengeArray((Challenge::EType)challengeType))
			{
				const int numArray = pSelectableArray->m_arrayOld.size();
				for (int i=0; i<numArray; ++i)
				{
					const CChallenge* pChallengeOld = pSelectableArray->m_arrayOld[i];
					if (pChallengeOld && pChallengeOld->IsComplete())
					{
						int xpToReward = 0;
						if (IFlashVariableObject *pNewChallengeObject = CreateConveyorFlashObject(eCOT_Challenge))
						{
							const SRewards &challengeRewards = pChallengeOld->GetRewards();
							SRewards::TRewardsArray::const_iterator rewardsEndIter = challengeRewards.m_rewards.end(); 
							for( SRewards::TRewardsArray::const_iterator rewardsIter = challengeRewards.m_rewards.begin(); rewardsIter != rewardsEndIter; ++rewardsIter)
							{
								const SReward& reward = *rewardsIter; 
								if(reward.m_type == Challenge::eRT_XP)
								{
									xpToReward += Challenge::CalculateXPReward(pChallengeOld->GetXPMultiplier(), reward);
								}
							}

							string tempStr;

							pNewChallengeObject->SetMember("m_title", "@ui_mp_xpprog_title_challenge");
							pNewChallengeObject->SetMember("m_subtitle", Challenge::GetChallengeDisplayName(pChallengeOld, tempStr));
							pNewChallengeObject->SetMember("m_description", Challenge::GetChallengeDisplayDescription(pChallengeOld, tempStr));
							pNewChallengeObject->SetMember("m_group", challengeType);
							pNewChallengeObject->SetMember("m_xp", xpToReward);
							m_pConveyorObjects->PushBack(pNewChallengeObject);
							SAFE_RELEASE(pNewChallengeObject);

							earnedXP = xpToReward;
						}
					}
				}
			}
		}
	}

	return earnedXP;
}

void CMenuMPXPProgression::SendAwardObjects()
{
	if (CPersistantStats *pPersistantStats = g_pGame->GetPersistantStats())
	{
		if (CAfterMatchAwards *pAfterMatchAwards = pPersistantStats->GetAfterMatchAwards())
		{
			char  name[64] = { 0 };
			const int numAwards = pAfterMatchAwards->GetNumClientAwards();
			for (int i=0; i<numAwards; ++i)
			{
				EAfterMatchAwards award = pAfterMatchAwards->GetNthClientAward(i);

				const char* awardName = pAfterMatchAwards->GetNameForAward(award);

				int style;
				int dogtagId;
				pAfterMatchAwards->GetDogtagForAward( award, style, dogtagId );
				CDogTagProgression::GetInstance()->GetName( (CDogtag::SStyle::EEnum)style, dogtagId, name, sizeof(name) );

				if( *name != '\0' )
				{
					CryFixedStringT<64> awardDescription = name;
					awardDescription.append("_description");

					if (IFlashVariableObject *pNewAwardObject = CreateConveyorFlashObject(eCOT_AfterMatchAward))
					{
						pNewAwardObject->SetMember("m_title", "@ui_mp_xpprog_title_award"); 
						pNewAwardObject->SetMember("m_subtitle", name);
						pNewAwardObject->SetMember("m_award", awardName);
						pNewAwardObject->SetMember("m_description", awardDescription.c_str());

						const int numTimesAwarded = CDogTagProgression::GetInstance()->GetData((CDogtag::SStyle::EEnum)style, dogtagId, eDTPD_NumTimesAwarded );

						if( m_rankedGame )
						{
							if (numTimesAwarded == 1)
							{
								IFlashVariableObject * pNewUnlockObject = NULL;
								if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewUnlockObject))
								{
									pNewUnlockObject->SetMember("m_name", award);
									pNewUnlockObject->SetMember("m_displayName", name);
									pNewUnlockObject->SetMember("m_type", eUT_Dogtag);
									pNewUnlockObject->SetMember("m_special", 0.0);
									pNewUnlockObject->SetMember("m_skin", dogtagId );
									pNewUnlockObject->SetMember("m_style", style );
	
									pNewAwardObject->SetMember("m_unlock", pNewUnlockObject);
	
									SAFE_RELEASE(pNewUnlockObject);
								}
							}
						}


						m_pConveyorObjects->PushBack(pNewAwardObject);
						SAFE_RELEASE(pNewAwardObject);
					}
				}
			}
		}
	}
}

#if defined (EVENT_ENTITLE_DOGTAG)
void CMenuMPXPProgression::SendEventDogtagObject()
{
	if (CPersistantStats *pPersistantStats = g_pGame->GetPersistantStats())
	{
		if (CAfterMatchAwards *pAfterMatchAwards = pPersistantStats->GetAfterMatchAwards())
		{
			if( CDLCManager* pDLC = g_pGame->GetDLCManager() )
			{
				EAfterMatchAwards award = EAMA_NYF;
				CDogtag::SStyle::EEnum style = CDogtag::SStyle::special;
				int dogtagId = EVENT_DOGTAG_ID;

				const char* awardName = pAfterMatchAwards->GetNameForAward(award);
				char  name[64] = { 0 };
				
				CDogTagProgression::GetInstance()->GetName( style, dogtagId, name, sizeof(name) );

				if( *name != NULL )
				{
					CryFixedStringT<64> awardDescription = name;
					awardDescription.append("_description");

					if (IFlashVariableObject *pNewAwardObject = CreateConveyorFlashObject(eCOT_AfterMatchAward))
					{
						pNewAwardObject->SetMember("m_title", "@ui_mp_xpprog_title_award" ); 
						pNewAwardObject->SetMember("m_subtitle", name);
						pNewAwardObject->SetMember("m_award", awardName);
						pNewAwardObject->SetMember("m_description", "pp_dtu_07_016_description" );

						IFlashVariableObject * pNewUnlockObject = NULL;
						if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewUnlockObject))
						{
							pNewUnlockObject->SetMember("m_name", award);
							pNewUnlockObject->SetMember("m_displayName", name);
							pNewUnlockObject->SetMember("m_type", eUT_Dogtag);
							pNewUnlockObject->SetMember("m_special", 0.0);
							pNewUnlockObject->SetMember("m_skin", dogtagId );
							pNewUnlockObject->SetMember("m_style", style );

							pNewAwardObject->SetMember("m_unlock", pNewUnlockObject);

							SAFE_RELEASE(pNewUnlockObject);
						}


						m_pConveyorObjects->PushBack(pNewAwardObject);
						SAFE_RELEASE(pNewAwardObject);
					}
				}
			}
		}
	}
}
#endif //defined (EVENT_ENTITLE_DOGTAG)


void CMenuMPXPProgression::UpdateRankInformation()
{
	if (CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance())
	{
		int reincarnations = pPlayerProgression->GetData(EPP_Reincarnate);

		int currentRank = pPlayerProgression->GetData(EPP_Rank);
		int currentXP = pPlayerProgression->GetData(EPP_XP);

		int startRank = pPlayerProgression->GetData(EPP_MatchStartRank);
		int matchStartXP = pPlayerProgression->GetData(EPP_XPMatchStart);

		int maxRank = pPlayerProgression->GetData(EPP_MaxRank);
		int maxDisplayRank = pPlayerProgression->GetData(EPP_MaxDisplayRank);

#if !defined(_RELEASE)
		if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_useTestData == 1)
		{
			reincarnations = 0;
			currentRank = 7;
			currentXP = 11300;
			startRank = 4;
			matchStartXP = 5000;

			maxRank = 51;
			maxDisplayRank = 50;
		}
		else if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_useTestData == 2)
		{
			reincarnations = 0;
			currentRank = 51;
			currentXP = 1572800;
			startRank = 49;
			matchStartXP = 1460400;

			maxRank = 51;
			maxDisplayRank = 50;
		}
		else if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_useTestData == 3)
		{
			reincarnations = 0;
			currentRank = 51;
			currentXP = 1572800;
			startRank = 51;
			matchStartXP = 1460400;

			maxRank = 51;
			maxDisplayRank = 50;
		}
		else if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_useTestData == 4)
		{
			reincarnations = 0;
			currentRank = 50;
			currentXP = 1500000;
			startRank = 50;
			matchStartXP = 1500000;

			maxRank = 51;
			maxDisplayRank = 50;
		}
		else if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_useTestData == 5)
		{
			reincarnations = 5;
			currentRank = 51;
			currentXP = 1572800;
			startRank = 50;
			matchStartXP = 1571700;

			maxRank = 51;
			maxDisplayRank = 50;
		}
		else if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_useTestData == 6)
		{
			reincarnations = 5;
			currentRank = 51;
			currentXP = 1572800;
			startRank = 51;
			matchStartXP = 1573800;

			maxRank = 51;
			maxDisplayRank = 50;
		}
#endif

		m_pRankInfoArray->ClearElements();

		const bool bMaxReincarnations = (reincarnations >= pPlayerProgression->GetMaxReincarnations());

		int nextRank = CLAMP(currentRank + 1, 0, maxRank);
		TUnlockElementsVector unlocks;
		unlocks.reserve(nextRank - startRank);
		for (int rank = startRank+1; rank<=nextRank; ++rank)
		{
			TUnlockElements unlocksForRank;
			unlocksForRank.reserve( MAX_EXPECTED_UNLOCKS_PER_RANK );
			unlocks.push_back(unlocksForRank);
		}
		pPlayerProgression->GetRankUnlocks(startRank+1, nextRank, reincarnations, unlocks);

		bool bClassCustomizationNotSent = true;

		for (int rank = startRank; rank<=nextRank; ++rank)
		{
			IFlashVariableObject *pNewObject = NULL;
			if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
			{
				const char* rankName = pPlayerProgression->GetRankName(rank);
				const int rankXP = pPlayerProgression->GetXPForRank(rank);

				pNewObject->SetMember("m_name", rankName);
				pNewObject->SetMember("m_xp", rankXP);

				const int displayRank = ((rank == maxRank) ? maxDisplayRank : rank);
				pNewObject->SetMember("m_displayRank", displayRank);

				IFlashVariableObject *pNewArray = NULL;
				if (m_pFlashPlayer->CreateArray(pNewArray))
				{
					// TODO: Setup Playlist unlocks and any others
					if (rank != startRank)
					{
						TAsessmentsSetVector assessmentSetsSent;

						const int idx = rank-startRank-1;
						TUnlockElements::const_iterator it = unlocks[idx].begin();
						TUnlockElements::const_iterator endit = unlocks[idx].end();

						while (it != endit)
						{
							bool bAddObject = false;
							IFlashVariableObject *pNewUnlockObject = NULL;
							if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewUnlockObject))
							{
								pNewUnlockObject->SetMember("m_name", it->m_name);
								pNewUnlockObject->SetMember("m_type", it->m_type);

								if( it->m_type == eUT_Dogtag )
								{
									int dogtagId = 0;
									int style = 0;
									char name[256];

									if( CDogTagProgression::GetInstance()->GetStyleIdFromUnlockName( it->m_name, style, dogtagId, name, sizeof(name) ) )
									{
										pNewUnlockObject->SetMember("m_special", 0.0);
										pNewUnlockObject->SetMember("m_skin", dogtagId);
										pNewUnlockObject->SetMember("m_style", style);

										if( *name != '\0' )
										{
											pNewUnlockObject->SetMember("m_displayName", name);
											bAddObject = true;
										}
									}
								}
								else if (it->m_type == eUT_DogtagFrame)
								{
									pNewUnlockObject->SetMember("m_type", eUT_Dogtag);
									pNewUnlockObject->SetMember("m_special", atoi(it->m_name));
									pNewUnlockObject->SetMember("m_skin", -1);
									pNewUnlockObject->SetMember("m_style", atoi(it->m_name));
									pNewUnlockObject->SetMember("m_displayName", string().Format("@ui_dogtag_frame_%s", it->m_name).c_str());
									bAddObject = true;
								}
								else if (it->m_type == eUT_Weapon)
								{
									const CItemSharedParams* pItemShared = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(it->m_name, false);
									if (pItemShared)
									{
										pNewUnlockObject->SetMember("m_displayName", pItemShared->params.display_name.c_str());
										bAddObject = true;
									}
								}
								else if (it->m_type == eUT_Perk)
								{
									pNewUnlockObject->SetMember("m_tier", 1);

									CPerkManager * pPerkManager = CPerkManager::GetInstance();
									EPerks perk = pPerkManager->FindPerkNumberByName(it->m_name);
									const SPerkData *pPerkData = pPerkManager->GetPerkData(perk);
									if (pPerkData)
									{
										pNewUnlockObject->SetMember("m_displayName", pPerkData->GetShowOnScreenName().c_str());
										bAddObject = true;
									}
								}
								else if (it->m_type == eUT_Assessment)
								{
									const CSkillAssessments::SSet * pSetToSend = NULL;
									if (ShouldSendAssessmentSet(it->m_name, assessmentSetsSent, pSetToSend))
									{
										pNewUnlockObject->SetMember("m_displayName", pSetToSend->m_title.c_str());
										bAddObject = true;
									}
								}
								else if (bClassCustomizationNotSent && (it->m_type == eUT_CreateCustomClass))
								{
									pNewUnlockObject->SetMember("m_displayName", "@unlock_class_customization");
									bClassCustomizationNotSent = false;
									bAddObject = true;
								}

								if (bAddObject)
								{
									pNewArray->PushBack(pNewUnlockObject);
								}
								SAFE_RELEASE(pNewUnlockObject);
							}

							++it;
						}

						bool bSendMaxRank = ((rank == maxRank) && bMaxReincarnations);
						bool bSendReboot = (rank == maxRank) && (pPlayerProgression->WillReincarnate());

						if (bSendReboot || bSendMaxRank)
						{
							IFlashVariableObject *pNewUnlockObject = NULL;
							if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewUnlockObject))
							{
								if (bSendMaxRank)
								{
									pNewUnlockObject->SetMember("m_name", "MaxRank");
									pNewUnlockObject->SetMember("m_type", eUT_Max + 2); // Hardcoded into flash as +2
									pNewUnlockObject->SetMember("m_displayName", " "); // Empty
								}
								else
								{
									pNewUnlockObject->SetMember("m_name", "SuitReboot");
									pNewUnlockObject->SetMember("m_type", eUT_Max + 1);
									pNewUnlockObject->SetMember("m_displayName", "@unlock_suit_reboot");
								}
								pNewArray->PushBack(pNewUnlockObject);
								SAFE_RELEASE(pNewUnlockObject);
							}
						}
					}

					pNewObject->SetMember("m_unlocks", pNewArray);
					SAFE_RELEASE(pNewArray);
				}

				CryLog("Add RankInfo for %d - %s    [XP:%d]", rank, rankName, rankXP);

				m_pRankInfoArray->SetElement(rank, pNewObject);

				SAFE_RELEASE(pNewObject);
			}
		}

		m_pRoot->SetMember("m_startRank", startRank);
		m_pRoot->SetMember("m_startXP", matchStartXP);
		m_pRoot->SetMember("m_endRank", currentRank);
		m_pRoot->SetMember("m_endXP", currentXP);
		m_pRoot->SetMember("m_maxRank", maxRank);
	}
}


bool CMenuMPXPProgression::HandleCommand(const char* szCommand, const char* szArgs, void* pUserData)
{
	if (stricmp(szCommand, "SetupDogtag")==0)
	{
		// Dogtag can only be setup from code, get current stored values and update the dogtag.
		CDogtag::STagInfo dogtag;

		SFlashVarValue flashValue(0.0);
		if (m_pRoot->GetMember("m_unlockDogtagSkin", flashValue))
		{
			dogtag.m_currentSkin = (int)flashValue.GetDouble(); // All numbers in flash are doubles
		}

		if (m_pRoot->GetMember("m_unlockDogtagStyle", flashValue))
		{
			dogtag.m_currentSkinStyle = (int)flashValue.GetDouble();
		}

		if (m_pRoot->GetMember("m_unlockDogtagSpecial", flashValue))
		{
			dogtag.m_special = (int)flashValue.GetDouble();
		}

		CDogTagFlashObject dogTagFlashVars;
		CryFixedStringT<128> pathStr = szArgs;
		pathStr.append(".");
		dogTagFlashVars.InitWithPath(m_pFlashPlayer, pathStr.c_str());

		dogTagFlashVars.ShowDogtag(dogtag, false);

		dogTagFlashVars.Clear(false);
	}
	else if (stricmp(szCommand, "continue_next_screen")==0)
	{
#if defined(EVENT_ENTITLE_DOGTAG)
		if( CDLCManager* pDLC = g_pGame->GetDLCManager() )
		{
			pDLC->EventDogtagAwardShown();
		}
#endif
		m_firstTimeShown = false;
	}

	return false;
}

bool CMenuMPXPProgression::ShouldSendAssessmentSet( const char * setToAddName, TAsessmentsSetVector & assessmentSetsSent, const CSkillAssessments::SSet * &pSetToSend )
{
	const CSkillAssessments * pAssessments = g_pGame->GetSkillAssessments();

	if (pAssessments)
	{
		pSetToSend = pAssessments->FindSet(setToAddName);

		if (pSetToSend)
		{
			TAsessmentsSetVector::const_iterator sets_it = assessmentSetsSent.begin();
			TAsessmentsSetVector::const_iterator sets_endit = assessmentSetsSent.end();
			while (sets_it != sets_endit)
			{
				const CSkillAssessments::SSet * pSentSet = *sets_it;
				if (pSetToSend->m_title.compare(pSentSet->m_title) == 0)
				{
					return false;
				}

				++sets_it;
			}

			assessmentSetsSent.push_back(pSetToSend);
			return true;
		}
	}

	return false;
}

const CSkillAssessments::SReward * CMenuMPXPProgression::UnlockReward( const CSkillAssessments::SRewards * const m_pRewards )
{
	const CSkillAssessments::SReward * pReward = NULL;

	if (m_pRewards)
	{
		CSkillAssessments::SRewards::TRewardsArray::const_iterator it = m_pRewards->m_rewards.begin();
		CSkillAssessments::SRewards::TRewardsArray::const_iterator endit = m_pRewards->m_rewards.end();

		while (it != endit)
		{
			if ( (it->m_type == CSkillAssessments::eRT_Unlock)
				|| (it->m_type == CSkillAssessments::eRT_PerkUnlock)
				|| (it->m_type == CSkillAssessments::eRT_Dogtag))
			{
				pReward = &(*it);
				break;
			}

			++it;
		}
	}

	return pReward;
}
