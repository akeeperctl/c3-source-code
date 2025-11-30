/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios
-------------------------------------------------------------------------
History:
- 15:12:2011		Created by Jonathan Bunner
*************************************************************************/

#include "StdAfx.h"
#include "ChallengeHelpers.h"
#include "Challenges/ChallengeRewards.h"
#include "Utility/DesignerWarning.h"
#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDUtils.h"
#include "Challenges/Challenges.h"
#include "IFlashPlayer.h"
#include "Challenges/PlayerChallengeCard.h"
#include "Network/NYFeed/NYFeedMgr.h" 

namespace Challenge
{
	EStatType GetStatTypeFromPrefix(const char* prefix)
	{
#define CHECK_PREFIX(expectedPrefix, returnType) \
	if(strcmpi(prefix, expectedPrefix) == 0) \
		{ \
		return returnType; \
	}

		CHECK_PREFIX("EIPS", eST_Int);
		CHECK_PREFIX("EFPS", eST_Float);
		CHECK_PREFIX("ESIPS", eST_StreakInt);
		CHECK_PREFIX("ESFPS", eST_StreakFloat);
		CHECK_PREFIX("EMPS", eST_Map);
		CHECK_PREFIX("EDIPS", eST_DerivedInt);
		CHECK_PREFIX("EDFPS", eST_DerivedFloat);
		CHECK_PREFIX("EDIMPS", eST_DerivedIntMap);
		CHECK_PREFIX("EDFMPS", eST_DerivedFloatMap);

#undef CHECK_PREFIX

		DesignerWarning(false, ("Unknown stat prefix '%s'", prefix));

		return eST_Invalid;
	}


	//---------------------------------------
	ERewardType GetRewardType(const char* rewardName)
	{
		// Just want XP for now, but keeping this here so can easily support more
		if(strcmpi("XP", rewardName) == 0)
		{
			return eRT_XP;
		}
		else if(strcmpi("Dogtag", rewardName) == 0)
		{
			return eRT_Dogtag;
		}

		DesignerWarning(false, "Unknown reward type '%s'", rewardName);

		return eRT_Invalid;
	}

	//---------------------------------------
	void GetPrefixForStat(const char* stat, char* prefix, int len)
	{
		//copy stat until _
		for(int i = 0; i < len; i++)
		{
			DesignerWarning(stat[i], "Unknown stat prefix '%s'", prefix);
			if(stat[i] != '_')
			{
				prefix[i] = stat[i];
			}
			else
			{
				prefix[i] = '\0';
				return;
			}
		}

		DesignerWarning(false, "Unable to find _ in '%s' in %d chars", stat, len);
		prefix[len - 1] = '\0';
	}

	const char* GetNameFromChallengeType(const Challenge::EType challengeType)
	{
		switch(challengeType)
		{
		case Challenge::eCT_Chance:
			return CHUDUtils::LocalizeString("@ca_chance_type_name");
			break;
		case Challenge::eCT_Social:
			return CHUDUtils::LocalizeString("@ca_social_type_name");
			break;
		case Challenge::eCT_Lobby:
			return CHUDUtils::LocalizeString("@ca_lobby_type_name");
			break;
		case Challenge::eCT_Squad:
			return CHUDUtils::LocalizeString("@ca_squad_type_name");
			break;
		default:
			CRY_ASSERT_MESSAGE("GetNameFromChallengeType - requested string name for Unknown type %d", challengeType != Challenge::eCT_Invalid ? Challenge::s_challengeTypeNames[challengeType] : "INVALID");
			break;
		}
		return NULL; 
	}

	int GetXPReward( const CChallenge* pChallenge )
	{
		int xpOut = 0;
		const SRewards& rewards = pChallenge->GetRewards();
		if( rewards.IsValid() )
		{
			SRewards::TRewardsArray::const_iterator rewardsEndIter = rewards.m_rewards.end(); 
			for( SRewards::TRewardsArray::const_iterator rewardsIter = rewards.m_rewards.begin(); rewardsIter != rewardsEndIter; ++rewardsIter)
			{
				const SReward& reward = *rewardsIter; 

				if(reward.m_type == Challenge::eRT_XP)
				{
					xpOut += Challenge::CalculateXPReward( pChallenge->GetXPMultiplier(), reward );
				}
			}
		}

		return xpOut;
	}

	int CalculateXPReward(const uint8 xpMultiplier, const SReward& reward)
	{
	  if(reward.m_type == eRT_XP)
	  {
		  // simple addition of base xp + (extra random + rank based xp)
		  return ((reward.m_pParam ? *reward.m_pParam : 0) + reward.m_optionalParam) * xpMultiplier; 
	  }
	  return 0; 
	}

	bool IsFriendChallenge( const CChallenge& challenge ) 
	{
		if( challenge.GetType() == Challenge::eCT_Social && 
			challenge.GetSenderUID() != CryUserInvalidID)
		{
			return true; 
		}
		else
		{
			return false; 
		}
	}

	const char* GetChallengeDisplayName(const CChallenge* pChallenge, string &outString, bool bShowCategory /*= true*/)
	{
		CRY_ASSERT(pChallenge);

		Challenge::EType challengeType = pChallenge->GetType(); 
		if(challengeType  == eCT_Chance || challengeType == eCT_Squad)
		{
			// chance challenge 
			outString = CHUDUtils::LocalizeString(pChallenge->GetName()) ? CHUDUtils::LocalizeString(pChallenge->GetName()) : "INVALID"; 
			if (bShowCategory)
			{
				outString.Format("%s: %s", GetNameFromChallengeType(challengeType), outString.c_str());
			}
		}
		else
		{
			const char* pIssuerName = pChallenge->GetIssuerName();

#if !defined(_RELEASE)
			if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_namesAsWs)
			{
				pIssuerName = HUD_CVARS_NAMES_AS_WS_WITH_CLAN;
			}
#endif

			if(!IsFriendChallenge(*pChallenge))
			{
				if(pChallenge->GetType() == eCT_Social)
				{
					// Social challenge (personal)
					outString = CHUDUtils::LocalizeString(pChallenge->GetName()) ? CHUDUtils::LocalizeString(pChallenge->GetName()) : "INVALID"; 
					if (bShowCategory)
					{
						outString.Format("%s: %s", GetNameFromChallengeType(challengeType), outString.c_str());
					}
				}
				else
				{
					// lobby challenge 
					if (bShowCategory)
					{
						outString.Format("%s: <%s>", GetNameFromChallengeType(challengeType), pIssuerName ? pIssuerName : "UNKNOWN"); 
					}
					else
					{
						outString.Format("<%s>", pIssuerName ? pIssuerName : "UNKNOWN"); 
					}
				}
			}
			else if(pChallenge->GetType() == eCT_Social)
			{
				// Social challenge (friend)
				if (bShowCategory)
				{
					outString.Format("%s: <%s>", CHUDUtils::LocalizeString("@ca_friend"), pIssuerName ? pIssuerName : "UNKNOWN");
				}
				else
				{
					outString.Format("<%s>", pIssuerName ? pIssuerName : "UNKNOWN");
				}
			}
		}

		return outString.c_str();
	}

	const char* GetChallengeTypeName( Challenge::EType type )
	{
		const char* typeName = NULL;
		switch( type )
		{
		case eCT_Social:
			typeName = "social";
			break;
		case eCT_Chance:
			typeName = "crynet";
			break;
		case eCT_Squad:
			typeName = "squad";
			break;
		case eCT_Lobby:
			typeName = "lobby";
		}

		return typeName;
	}

	const char* GetChallengeDisplayDescription(const CChallenge* pChallenge, string &outString)
	{
		CRY_ASSERT(pChallenge); 

		outString.Format("%d", pChallenge->GetTarget());
		const char *pLocalizedString = CHUDUtils::LocalizeString(pChallenge->GetDescriptionMsg(), outString);
		outString = (pLocalizedString ? pLocalizedString : "");
		
		return outString.c_str();
	}

	void CreateFlashObjectFromChallenge( const CChallenge* pChallenge, IFlashVariableObject * pNewObject, bool bShowCategory /*= true*/) 
	{
		CRY_ASSERT(pChallenge); 

		string challengeTempStr;
		GetChallengeDisplayName(pChallenge, challengeTempStr, bShowCategory);
		pNewObject->SetMember("m_displayName", challengeTempStr.c_str());

		// Target // 
		// e.g. Get X headshots (NOTE: Can also call GetProgress() if want two values to render progress bar etc) 	
		GetChallengeDisplayDescription(pChallenge, challengeTempStr);
		pNewObject->SetMember("m_description", challengeTempStr.c_str());

		// Time // 
		uint8 numMatchesRemaining = pChallenge->GetMatchAllowanceRemaining(); 
		if(numMatchesRemaining == 1)
		{
			pNewObject->SetMember("m_time", CHUDUtils::LocalizeString("@ca_time_unit_single"));  
		}
		else
		{
			challengeTempStr.Format("%d", numMatchesRemaining); 
			pNewObject->SetMember("m_time", CHUDUtils::LocalizeString("@ca_time_unit_multiple", challengeTempStr));  
		}

		pNewObject->SetMember("m_bLastChance", numMatchesRemaining == 1);
		pNewObject->SetMember("m_isNew", pChallenge->IsNew());

		// XP // 
		if(pChallenge->GetRewards().IsValid())
		{
			const SRewards::TRewardsArray& rewards = pChallenge->GetRewards().m_rewards;

			SRewards::TRewardsArray::const_iterator rewardsEndIter = rewards.end(); 
			for( SRewards::TRewardsArray::const_iterator rewardsIter = rewards.begin(); rewardsIter != rewardsEndIter; ++rewardsIter)
			{
				const SReward& reward = *rewardsIter; 

				if(reward.m_type == Challenge::eRT_XP)
				{
					challengeTempStr.Format("%d XP", Challenge::CalculateXPReward(pChallenge->GetXPMultiplier(), reward));
					pNewObject->SetMember("m_xp", challengeTempStr.c_str());
				}
			}
		}
		else
		{
			pNewObject->SetMember("m_xp", "-- XP");
		}

		// Progress
		pNewObject->SetMember("m_target", pChallenge->GetTarget());
		pNewObject->SetMember("m_progress", pChallenge->GetProgress());

		const char* pProgressStr = GetProgressString(pChallenge);

		pNewObject->SetMember("m_progressStr", pProgressStr);
		pNewObject->SetMember("m_bComplete", pChallenge->IsComplete());
	}

	void CreateFlashObjectFromNULLChallenge( const SSelectableArray* pSelectableArray, IFlashVariableObject * pNewObject, Challenge::EType challengeType )
	{
		CryFixedStringT<32> tempStr; 
		tempStr.Format("%s:", GetNameFromChallengeType(pSelectableArray->m_type));
		pNewObject->SetMember("m_displayName", tempStr.c_str());

		
		switch (challengeType)
		{
		case Challenge::eCT_Lobby:
			{
				pNewObject->SetMember("m_description", "@challenges_assigned_match_completion");
			}
			break;
		case Challenge::eCT_Squad:
			{
				pNewObject->SetMember("m_description", "@challenges_assigned_squad");
			}
			break;
		default:
			{
				pNewObject->SetMember("m_description", "");
			}
			break;
		}
		 
		pNewObject->SetMember("m_time", "-");
		pNewObject->SetMember("m_xp", "-");
	}

	// Not 100% sure how we want to display these yet (if at all) So creating a basic stub.
	void CreateFlashObjectFromDisabledChallenge( const CChallenge* pChallenge, IFlashVariableObject* pNewObject )
	{
		string challengeTempStr;
		GetChallengeDisplayName(pChallenge, challengeTempStr);
		pNewObject->SetMember("m_displayName", challengeTempStr.c_str());

		// TODO - could override description to point out reason a challenge has been disabled
		GetChallengeDisplayDescription(pChallenge, challengeTempStr);
		pNewObject->SetMember("m_description", challengeTempStr.c_str());

		const char* pProgressStr = GetProgressString(pChallenge);
		pNewObject->SetMember("m_progressStr", pProgressStr);
		pNewObject->SetMember("m_bComplete", SFlashVarValue(false));

		pNewObject->SetMember("m_target", pChallenge->GetTarget());
		pNewObject->SetMember("m_progress", pChallenge->GetProgress());

		pNewObject->SetMember("m_time", "-");
		pNewObject->SetMember("m_xp", "-");
	}

	const char* GetProgressString( const CChallenge* pChallenge )
	{
		const bool bComplete = pChallenge->IsComplete();
		if (bComplete)
		{
			return CHUDUtils::LocalizeString("@ca_complete"); 
		}
		else if(!pChallenge->Enabled())
		{
			return CHUDUtils::LocalizeString("@ca_disabled");
		}
		else if (pChallenge->IsInProgress())
		{
			return CHUDUtils::LocalizeString("@ca_inprogress");
		}	
		
		return "UNKNOWN";
	}

}
