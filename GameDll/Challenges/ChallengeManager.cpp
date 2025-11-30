/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios
-------------------------------------------------------------------------
History:
- 09:12:2011		Created by Jonathan Bunner
*************************************************************************/

#include "StdAfx.h"
#include "ChallengeManager.h"
#include "Challenges/ChallengeHelpers.h"
#include "PersistantStats.h"
#include "Network/Lobby/GameAchievements.h"
#include "Network/Lobby/GameLobbyData.h"
#include "Network/Lobby/GameLobby.h"
#include "Utility/CryWatch.h"
#include "Utility/DesignerWarning.h"
#include "HUD/HUDEventWrapper.h"
#include "PersistantStats.h"

#include <IPlayerProfiles.h>	
#include "PlayerProgression.h"
#include "Network/NYFeed/NYFeedMgr.h"
#include "Network/FriendManager/GameFriendsMgr.h"

#include "Utility/CryDebugLog.h"  
#include "Network/Squad/SquadManager.h"
#include "Network/NYFeed/FeedItemUserdata.h"
#include "GameRulesModules/IGameRulesObjectivesModule.h"

#include "Game.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"

// CVAR REG
#ifndef _RELEASE
static int	g_challengeSystemDumpChallengeInfo; 
static int	g_challengeSystemDebugInfo; 
static int	g_challengeSystemDebugSelectionInfo;
static int  g_challengeSystemForceReturnDummyLobbyChallenge;
static int  g_challengeSystemWatchChosenLobbyChallenge;
static int	g_challengeSystemAddDummyPendingFriendChallenge;
static int  g_challengeSystemWatchChallengeCategoryInfo;
#endif //#ifndef _RELEASE

// Friend challenge generation
static int	g_challengeSystemPromotePersonalToFriendChallenge;
static int	g_challengeSystemReattemptAcquireServerXPOnFail;

// Challenge selection
static float	g_challengeSystemSocialWildCardChance; //[0.0f,1.0f] - 0.25f means a social challenge has a 25% chance of still being added to the pool of 'worthy' candidates even if the user has not beaten its target with their last 5 match average of this stat

// XP
static int    g_challengeSystemXPRoundToNearest;			// if adding random xp quantity, round the random xp awarded to this divide. e.g. nearest 50 
static float  g_challengeSystemXPApplyRankMultiplierBonus;  // is a rank multiplier applied to this xp? if > 0.0f then total xp awarded is * this percentage e.g. 0.3 == 30% additional xp for every rank the player has above 1 
static float  g_challengeSystemPollForChallengesInterval;

// Defines 
#define CHALLENGE_XML				"Scripts/Progression/Challenges.xml"
#define MAX_NAME_STRING_LENGTH		32

#ifndef _RELEASE
#define TO_STR(val) val ? "TRUE" : "FALSE" 
#else
#define TO_STR(val)
#endif // #ifndef _RELEASE

// DO NOT INCREASE THIS without also changing server Game History configs - reports only return the last 5 matches worth of stats. 
#define NUM_GAMES_TO_AVG_STAT_OVER 5 
COMPILE_TIME_ASSERT(NUM_GAMES_TO_AVG_STAT_OVER <= CRYSIS3_NUM_HISTORY_ENTRIES); 


#ifndef _RELEASE
#define CHALLENGE_DEBUG_INFO(...) \
{ \
	if (g_challengeSystemDebugInfo) { CryLogAlways("[CHALLENGE SYSTEM]: " __VA_ARGS__); } \
}
#else
#define CHALLENGE_DEBUG_INFO(...)
#endif //#ifndef _RELEASE

#ifndef _RELEASE
#define CHALLENGE_DEBUG_SELECTION_INFO(...) \
{ \
	if (g_challengeSystemDebugInfo && g_challengeSystemDebugSelectionInfo) { CryLogAlways("[CHALLENGE SYSTEM]: " __VA_ARGS__); } \
}
#else
#define CHALLENGE_DEBUG_SELECTION_INFO(...)
#endif //#ifndef _RELEASE

// save typing out Challenge:: prefix everywhere
using namespace Challenge; 

//---------------------------------------
CChallengeManager::CChallengeManager()
:m_bIsRankedGame(true)
,m_bEnabled(true)
,m_bInitialised(false)
,m_pChosenLobbyChallenge(NULL)
,m_bInPostGame(false)
,m_gameOverType(EGOT_Unknown)
,m_bHaveLocalPlayer(true)
,m_bUIShowChallenges(false)
,m_currentTaskId(CryLobbyInvalidTaskID)
,m_timeTillNextPollForFriendChallenges(0.0f)
,m_bReattemptAcquireXPConfig(true)
,m_numGamesPlayedInThisLobby(0)
,m_pObtainConfigListener(NULL)
,m_pDatabaseWriteLimiter(NULL)
,m_bNewSquaddiesToBrief(false)
,m_pPersistantStats(NULL)
{
	CNYFeedMgr* pNYFeed = g_pGame->GetNYFeedMgr();
	if(pNYFeed)
	{
		m_pDatabaseWriteLimiter = &pNYFeed->GetDatabaseWriteLimiter(); 
	}

	m_pPersistantStats = g_pGame->GetPersistantStats();

	m_bHaveLocalPlayer = !gEnv->IsDedicated();

	RegisterCVars(); 

	XmlNodeRef xml = GetISystem()->LoadXmlFromFile( CHALLENGE_XML );
	if(xml)
	{
		InitChallengeData(xml); 
	}

	PerformChallengeCRCGen(); 
}

//---------------------------------------
CChallengeManager::~CChallengeManager()
{
	UnregisterCVars(); 

	CGameLobbyManager *pGameLobbyManager = g_pGame->GetGameLobbyManager();
	if(pGameLobbyManager)
	{
		pGameLobbyManager->RemoveRankedGameListener(this);
	}

	if(m_currentTaskId != CryLobbyInvalidTaskID)
	{
		ICryLobbyService* pLobbyService = gEnv->pLobby->GetLobbyService(eCLS_Online); 
		ICrysis3Lobby *pCrysis3Lobby = pLobbyService->GetCrysis3Lobby();
		if(pCrysis3Lobby)
		{
			ICrysis3ChallengeSystem* pChallengeSystem = pCrysis3Lobby->GetChallengeSystem();
			if(pChallengeSystem)
			{
				pChallengeSystem->CancelTask(m_currentTaskId);
			}
		}
	}

	if (CSquadManager *pSquadManger = g_pGame->GetSquadManager())
	{
		pSquadManger->UnregisterSquadEventListener(this);
	}

	if(CGameFriendsMgr *pGameFriendsMgr = g_pGame->GetGameFriendsMgr())
	{
		pGameFriendsMgr->UnregisterFriendsEventListener(this);
	}
}

//---------------------------------------
void CChallengeManager::Init()
{
	CGameLobbyManager *pGameLobbyManager = g_pGame->GetGameLobbyManager();
	if(pGameLobbyManager)
	{
		pGameLobbyManager->AddRankedGameListener(this);
	}

	// Init challenge randomizer
	const static int seed =  (int)(gEnv->pTimer->GetFrameStartTime(ITimer::ETIMER_UI).GetValue()); // Arbitrary seed for now
	m_randomChanceDeck.Init(seed, m_chanceChallenges.size()-1);
	m_randomSquadDeck.Init(seed, m_squadChallenges.size()-1);

	m_bInitialised = true; 

	if (CSquadManager *pSquadManger = g_pGame->GetSquadManager())
	{
		pSquadManger->RegisterSquadEventListener(this);
	}

	if(CGameFriendsMgr *pGameFriendsMgr = g_pGame->GetGameFriendsMgr())
	{
		pGameFriendsMgr->RegisterGameFriendsEventListener(this);
	}
}

void CChallengeManager::CRCGenForCategory( TChallengeContainer& challenges )
{
	if( ! challenges.empty() )
	{
		TChallengeContainer::iterator endIter = challenges.end(); 
		for( TChallengeContainer::iterator iter = challenges.begin(); iter != endIter; ++iter)
		{
			CChallenge& challenge = *iter;

			challenge.m_uniqueCRC = gEnv->pSystem->GetCrc32Gen()->GetCRC32Lowercase(challenge.m_descriptionMsg); 
		}

		// Check for clashes (should never happen - if 2 friend challenges have the same description, they are the same challenge). 
	#ifndef _RELEASE
		for( TChallengeContainer::iterator primaryIter = challenges.begin(); primaryIter != endIter; ++primaryIter)
		{
			CChallenge& challengeA = *primaryIter;

			TChallengeContainer::iterator secondaryIter = primaryIter;
			++secondaryIter;
			for(; secondaryIter != endIter; ++secondaryIter)
			{
				CChallenge& challengeB = *secondaryIter;
				if(challengeA.m_uniqueCRC == challengeB.m_uniqueCRC)
				{
					CryFatalError("CChallengeManager::PerformChallengeCRCGen() - CRC CLASH - this is not supported - 2 social challenges have the SAME Description string ID<%s, %s> [index %d , index %d]? ",challengeA.m_descriptionMsg.c_str(), challengeB.m_descriptionMsg.c_str() ,CalculateChallengeIndex(&challengeA, m_socialChallenges), CalculateChallengeIndex(&challengeB, m_socialChallenges) );
				}
			}
		}
	#endif // #ifndef _RELEASE
	}
}

void CChallengeManager::PerformChallengeCRCGen()
{
	// [JB] At present only FRIEND challenges ever leave the safety of this system and venture into the outside world.
	// To prevent versioning issues we need to be able to *uniquely* identify a given challenge, array index is not enough. 
	// F.Challenges are assigned a CRC based on their (hopefully) unique String description. On leaving this system
	// we identify via CRC, then on arrival we convert back from CRC -> array index. On failure we can jetison
	// the mismatched challenge.

	// [AB] - adding unique CRCs to all challenges so we can use them in telemetry
	CRCGenForCategory( m_socialChallenges );
	CRCGenForCategory( m_chanceChallenges );
	CRCGenForCategory( m_lobbyChallenges );
	CRCGenForCategory( m_squadChallenges );
	
}

void CChallengeManager::InitialiseDefaultXP(XmlNodeRef node)
{
	// really we should never likely be using these... 
	// They should all be server provided, unless we cannot connect to blaze - use the xml to specify defaults that will be grabbed here. 
	XmlNodeRef pXpConfigNode = node->findChild("XPConfigs");
	DesignerWarning(pXpConfigNode, "expected to find <XPConfigs> </XPConfigs>, not found - all challenge xp configs will be set as 'default' - 250");
	if(pXpConfigNode)
	{
		ConfigureXPFromChildNode("social_easy",m_xpConfig.baseSocialXP[eCD_Easy],pXpConfigNode);
		ConfigureXPFromChildNode("social_normal",m_xpConfig.baseSocialXP[eCD_Normal],pXpConfigNode);
		ConfigureXPFromChildNode("social_hard",m_xpConfig.baseSocialXP[eCD_Hard],pXpConfigNode);

		ConfigureXPFromChildNode("squad_easy",m_xpConfig.baseSquadXP[eCD_Easy],pXpConfigNode);
		ConfigureXPFromChildNode("squad_normal",m_xpConfig.baseSquadXP[eCD_Normal],pXpConfigNode);
		ConfigureXPFromChildNode("squad_hard",m_xpConfig.baseSquadXP[eCD_Hard],pXpConfigNode);
		
		ConfigureXPFromChildNode("chance_easy",m_xpConfig.baseChanceXP[eCD_Easy],pXpConfigNode);
		ConfigureXPFromChildNode("chance_normal",m_xpConfig.baseChanceXP[eCD_Normal],pXpConfigNode);
		ConfigureXPFromChildNode("chance_hard",m_xpConfig.baseChanceXP[eCD_Hard],pXpConfigNode);

		ConfigureXPFromChildNode("lobby_easy",m_xpConfig.baseLobbyXP[eCD_Easy],pXpConfigNode);
		ConfigureXPFromChildNode("lobby_normal",m_xpConfig.baseLobbyXP[eCD_Normal],pXpConfigNode);
		ConfigureXPFromChildNode("lobby_hard",m_xpConfig.baseLobbyXP[eCD_Hard],pXpConfigNode);
	}
	else
	{
		const int defaultXP = 250;		
		for(int i = 0; i < static_cast<int>(eCD_Max); ++i)
		{
			m_xpConfig.baseSocialXP[i] = defaultXP;
			m_xpConfig.baseChanceXP[i] = defaultXP;
			m_xpConfig.baseLobbyXP[i]  = defaultXP;
			m_xpConfig.baseSocialXP[i]  = defaultXP;
		}
	}
}

void CChallengeManager::ConfigureXPFromChildNode(const char* pChildName,uint16& outXp,const XmlNodeRef parentNode)
{
	XmlNodeRef pXpConfigChild = parentNode->findChild(pChildName);
	DesignerWarning(pXpConfigChild, "expected to find child xml elem <%s value = 'X'>but NOT found",pChildName);
	if(pXpConfigChild)
	{
		DesignerWarning(pXpConfigChild->haveAttr("value"), "expected child %s to have attr 'value' but NOT found",pChildName);
		pXpConfigChild->getAttr("value", outXp);
	}
}

void CChallengeManager::InitChallengeData(XmlNodeRef node)
{
	// First things first.. let us build our TEMP subcategory list used by all challenges. This is only needed during Init so no point keeping it around.
	TSubCategoryList subCategoryList; 
	InitSubCategoryData(node, subCategoryList); 

	// we are going to have to default this to some default values (in case there are blaze problems and we get no xp desc)
	// although if we have blaze problems, we likely can't play online anyway and thus wont be able to complete challenges?
	InitialiseDefaultXP(node); 

#ifndef _RELEASE
	// For debugging ONLY we can keep this around
	m_subCategoryNameList = subCategoryList; 
#endif // #ifndef _RELEASE

	if(m_bHaveLocalPlayer)
	{
		InitChanceChallengeData(node,subCategoryList);
		InitSocialChallengeData(node,subCategoryList);
		InitSquadChallengeData(node,subCategoryList);
	}
	InitLobbyChallengeData(node,subCategoryList);
}

void CChallengeManager::InitSubCategoryData(XmlNodeRef node, TSubCategoryList& subcategoryList) 
{
	XmlNodeRef pSubCategories = node->findChild("ChallengeSubCategories");
	DesignerWarning(pSubCategories, "expected to find <ChallengeSubCategories> </ChallengeSubCategories>, not found- all challenges will be set as 'default' - 0");
	if(pSubCategories)
	{
		const int categoryCount = pSubCategories->getChildCount();
		subcategoryList.reserve(categoryCount);
		m_desiredSubCategoryLimits.reserve(categoryCount);
		for(int i = 0; i < categoryCount; ++i)
		{
			XmlNodeRef pCategory = pSubCategories->getChild(i);
			if(pCategory)
			{
				// Add new
				DesignerWarning(pCategory->haveAttr("name"), "SubCategory[%d] Expected attribute name", i+1);
				subcategoryList.push_back(TFixedString32(pCategory->getAttr("name")));

				// Also record the desired max limit of this category in any one challenge card row
				uint8 desiredLimit = 1; 
				DesignerWarning(pCategory->haveAttr("desiredLimit"), "SubCategory[%d] Expected attribute 'desiredLimit' - defaulting to 1", i+1);
				pCategory->getAttr("desiredLimit", desiredLimit);
				m_desiredSubCategoryLimits.push_back(desiredLimit);
			}
		}
	}

#ifndef _RELEASE
	CHALLENGE_DEBUG_INFO("------ Challenge Sub categories --------"); 
	TSubCategoryList::const_iterator endIter	 = subcategoryList.end(); 
	TSubCategoryList::const_iterator beginIter = subcategoryList.begin(); 
	for(TSubCategoryList::const_iterator iter = beginIter; iter != endIter; ++iter)
	{
		CHALLENGE_DEBUG_INFO(" Subcategory <%d> - <%s>", static_cast<int>(iter-beginIter), iter->c_str()); 
	}
	CHALLENGE_DEBUG_INFO("---------------------------------------");  
#endif //#ifndef _RELEASE
}

// Most likely 90% of this parsing function can be refactored + shared when we come to 
// add friend/social challenges later, just calling an extra type specific parsing function
// at the end. 
void CChallengeManager::InitChanceChallengeData(XmlNodeRef node, TSubCategoryList& subcategoryList)
{
	// Parse chance challenges from XML and Add to m_ChanceChallenges; 
	XmlNodeRef pChanceChallenges = node->findChild("ChanceChallenges");
	DesignerWarning(pChanceChallenges, "expected to find <ChanceChallenges> </ChanceChallenges>, not found");
	if(pChanceChallenges)
	{
		// Grab the chance challenge node
		bool bFailedToParse = false; 
		const int challengeCount = pChanceChallenges->getChildCount();
		m_chanceChallenges.reserve(challengeCount);
		for(int i = 0; i < challengeCount; ++i)
		{
			bFailedToParse = false; 
			XmlNodeRef pChanceChallenge = pChanceChallenges->getChild(i);
			if(pChanceChallenge)
			{
				// Add new
				m_chanceChallenges.push_back(CChallenge());
				CChallenge& newChallenge     = m_chanceChallenges.back(); 
				newChallenge.m_challengeType = eCT_Chance; 

				// GENERAL 
				DesignerWarning(pChanceChallenge->haveAttr("name"), "Chance Challenge[%d] Expected attribute name", i+1);
				newChallenge.m_name			  = pChanceChallenge->getAttr("name");				// e.g.name="@sa_alt_melee" 
				InitChallengeStat(&newChallenge, pChanceChallenge);								// e.g.stat="EMPS_KillsByDamageType" + optional param="melee" 
				newChallenge.m_descriptionMsg = pChanceChallenge->getAttr("descriptionMsg");	// e.g.descriptionMsg="@sa_meleekills_desc"
				pChanceChallenge->getAttr("timeLimit",newChallenge.m_initialMatchAllowance);	// e.g.timeLimit ="5" matches
				newChallenge.m_numMatchesRemainingTillFailure = newChallenge.m_initialMatchAllowance; 
				
				// Sub category - e.g. 'weapon' ' skill' ' general' 
				InitChallengeSubCategory(newChallenge, pChanceChallenge, subcategoryList); 

				// ASSESSMENT 

				// e.g. target="3" reward="XP" param="500" 
				XmlNodeRef pAssessment = pChanceChallenge->findChild("Assessment");
				if(pAssessment)
				{
					InitAssessment(&newChallenge, pAssessment);
				}
				else
				{
					DesignerWarning(false, "Challenge [%s] Expected attribute 'Assessment'", newChallenge.m_name);
					bFailedToParse = true; 
				}

				InitUnlockRequirements(newChallenge, pChanceChallenge);
			}

			// recovery
			if(bFailedToParse)
			{
				m_chanceChallenges.pop_back(); 
			}
		}
	}
}

void CChallengeManager::InitSquadChallengeData(XmlNodeRef node, TSubCategoryList& subcategoryList)
{
	InitSquadChallengeProgressionTiers(node); 

	// Parse squad challenges from XML and Add to m_SquadChallenges; 
	XmlNodeRef pSquadChallenges = node->findChild("SquadChallenges");
	DesignerWarning(pSquadChallenges, "expected to find <SquadChallenges> </SquadChallenges>, not found");
	if(pSquadChallenges)
	{
		// Grab the squad challenge node
		bool bFailedToParse = false; 
		const int challengeCount = pSquadChallenges->getChildCount();
		m_squadChallenges.reserve(challengeCount);
		for(int i = 0; i < challengeCount; ++i)
		{
			bFailedToParse = false; 
			XmlNodeRef pSquadChallenge = pSquadChallenges->getChild(i);
			if(pSquadChallenge)
			{
				// Add new
				m_squadChallenges.push_back(CChallenge());
				CChallenge& newChallenge     = m_squadChallenges.back(); 
				newChallenge.m_challengeType = eCT_Squad; 

				// GENERAL 
				DesignerWarning(pSquadChallenge->haveAttr("name"), "Squad Challenge[%d] Expected attribute name", i+1);
				newChallenge.m_name			  = pSquadChallenge->getAttr("name");				// e.g.name="@sa_alt_melee" 
				InitChallengeStat(&newChallenge, pSquadChallenge);								// e.g.stat="EMPS_KillsByDamageType" + optional param="melee" 
				newChallenge.m_descriptionMsg = pSquadChallenge->getAttr("descriptionMsg");	// e.g.descriptionMsg="@sa_meleekills_desc"
				pSquadChallenge->getAttr("timeLimit",newChallenge.m_initialMatchAllowance);	// e.g.timeLimit ="5" matches
				newChallenge.m_numMatchesRemainingTillFailure = newChallenge.m_initialMatchAllowance; 

				// Sub category - e.g. 'weapon' ' skill' ' general' 
				InitChallengeSubCategory(newChallenge, pSquadChallenge, subcategoryList); 

				// ASSESSMENT 

				// e.g. baseTargetPerSquadMember="3" 
				XmlNodeRef pAssessment = pSquadChallenge->findChild("Assessment");
				if(pAssessment)
				{
					InitAssessment(&newChallenge, pAssessment);
				}
				else
				{
					DesignerWarning(false, "Challenge [%s] Expected attribute 'Assessment'", newChallenge.m_name);
					bFailedToParse = true; 
				}

				InitUnlockRequirements(newChallenge, pSquadChallenge);
			}

			// recovery
			if(bFailedToParse)
			{
				m_squadChallenges.pop_back(); 
			}
		}
	}
}

void CChallengeManager::InitSquadChallengeProgressionTiers(XmlNodeRef node)
{
	// Parse squad challenges from XML and Add to m_SquadChallenges; 
	XmlNodeRef pProgressionTiers = node->findChild("SquadChallengeProgressionTiers");
	DesignerWarning(pProgressionTiers, "expected to find <SquadChallengeProgressionTiers> </SquadChallengeProgressionTiers>, not found");
	if(pProgressionTiers)
	{
		// Grab the squad challenge node
		bool bFailedToParse = false; 
		const int tierCount = pProgressionTiers->getChildCount();
		m_squadChallengeProgressionTiers.reserve(tierCount);
		for(int i = 0; i < tierCount; ++i)
		{
			bFailedToParse = false; 
			XmlNodeRef pTier = pProgressionTiers->getChild(i);
			if(pTier)
			{
				m_squadChallengeProgressionTiers.push_back(SChallengeProgressionTier());
				SChallengeProgressionTier& tier = m_squadChallengeProgressionTiers.back(); 
				tier.m_prevTarget = 0; 

				DesignerWarning(pTier->haveAttr("timeCompletedWithin"), "Squad Challenge[%d] Expected attribute timeCompletedWithin", i+1);
				DesignerWarning(pTier->haveAttr("targetTierMultiplier"), "Squad Challenge[%d] Expected attribute targetTierMultiplier", i+1);

				pTier->getAttr("timeCompletedWithin",tier.minTimeRemainingToQualify);	 // e.g. if completed with '0.5' (50%) of time allowance remaining
				pTier->getAttr("targetTierMultiplier",tier.targetTierMultiplier);						 // new target should be e.g. '0.35' greater than previous (e.g. 35% increase)
			}
		}

		// recovery
		if(bFailedToParse)
		{
			m_squadChallengeProgressionTiers.pop_back(); 
		}
	}

	// TODO - could make sure sorted here... (easy enough to keep arranged in xml though!)
}

void CChallengeManager::InitChallengeSubCategory(CChallenge& challenge, XmlNodeRef node, const TSubCategoryList& subCategories) const
{
		TFixedString32 temp = "DEFAULT";
		if(node->haveAttr("SubCategory"))
		{
			temp = node->getAttr("SubCategory");

			TSubCategoryList::const_iterator endIter   = subCategories.end();
			TSubCategoryList::const_iterator beginIter = subCategories.begin();
			for(TSubCategoryList::const_iterator iter  = beginIter; iter != endIter; ++iter)
			{
				if (strcmpi(iter->c_str(), temp) == 0) // Yuck.. at least its only once on init through a tiny list :(
				{
					challenge.m_subCategory = static_cast<int>(iter-beginIter);
					break; 
				}	
			}

			// Not found
			DesignerWarning("SubCategory <%s>  - no match found in Challenges.xml <ChallengeSubCategories> - resorting to 0 - default", temp.c_str());
		}
		else
		{
			DesignerWarning(node->haveAttr("SubCategory"), "Challenge Expected attribute SubCategory - resorting to 0 - default");
			challenge.m_subCategory = 0; 
		}

#ifndef _RELEASE
		if(!subCategories.empty())
		{
			challenge.m_subCategoryName = temp;
		}
		else
		{
			challenge.m_subCategoryName = "DEFAULT";
		}
#endif //#ifndef _RELEASE

}

void CChallengeManager::InitUnlockRequirements(CChallenge& challenge, XmlNodeRef node) const
{
	if(node->haveAttr("locked"))
	{
		bool locked = false;
		node->getAttr("locked", locked);
		challenge.m_hasUnlockRequirements = locked;

		if(locked)
		{
			if(node->haveAttr("UnlockWith"))
			{
				challenge.m_unlockWith = node->getAttr("UnlockWith");

				if(node->haveAttr("UnlockWithType"))
				{
					const char* unlockType	   = node->getAttr("UnlockWithType");
					challenge.m_unlockWithType = SUnlock::GetUnlockTypeFromName(unlockType);
					DesignerWarning(challenge.m_unlockWithType != eUT_Invalid, "Invalid UnlockWithType %s on %s", unlockType, CHUDUtils::LocalizeString(challenge.m_name.c_str()));
				}
			}
		}
	}
}

void CChallengeManager::InitLobbyChallengeData(XmlNodeRef node, TSubCategoryList& subcategoryList)
{
	// Parse challenges from XML and Add to m_LobbyChallenges; 
	XmlNodeRef pLobbyChallenges = node->findChild("LobbyChallenges");
	DesignerWarning(pLobbyChallenges, "expected to find <LobbyChallenges> </LobbyChallenges>, not found");
	if(pLobbyChallenges)
	{
		// Grab the challenge node
		bool bFailedToParse = false; 
		const int challengeCount = pLobbyChallenges->getChildCount();
		m_lobbyChallenges.reserve(challengeCount);
		for(int i = 0; i < challengeCount; ++i)
		{
			bFailedToParse = false; 
			XmlNodeRef pLobbyChallenge = pLobbyChallenges->getChild(i);
			if(pLobbyChallenge)
			{
				// Add new
				m_lobbyChallenges.push_back(CChallenge());
				CChallenge& newChallenge     = m_lobbyChallenges.back(); 
				newChallenge.m_challengeType = eCT_Lobby; 

				// GENERAL 
				DesignerWarning(pLobbyChallenge->haveAttr("name"), "Challenge[%d] Expected attribute name", i+1);
				newChallenge.m_name			  = pLobbyChallenge->getAttr("name");				// e.g.name="@sa_alt_melee" 
				InitChallengeStat(&newChallenge, pLobbyChallenge);								// e.g.stat="EMPS_KillsByDamageType" + optional param="melee" 
				newChallenge.m_descriptionMsg = pLobbyChallenge->getAttr("descriptionMsg");	// e.g.descriptionMsg="@sa_meleekills_desc"

				// Sub category - e.g. 'weapon' ' skill' ' general' 
				InitChallengeSubCategory(newChallenge, pLobbyChallenge, subcategoryList); 
				
				// Lobby challenges all last for one match 
				newChallenge.m_initialMatchAllowance = 1; 
				newChallenge.m_numMatchesRemainingTillFailure = newChallenge.m_initialMatchAllowance; 	

				// All Lobby challenges are expected to have a 'worthiness' value
				DesignerWarning(pLobbyChallenge->haveAttr("worthyValue"), "Lobby Challenge[%d] Expected attribute worthyValue",i+1);
				pLobbyChallenge->getAttr("worthyValue",newChallenge.m_worthyThreshold);

				// ASSESSMENT 
				// e.g. reward="XP" param="500" (no target="x" param as target set when challenge issued based on player stats)
				XmlNodeRef pAssessment = pLobbyChallenge->findChild("Assessment");
				if(pAssessment)
				{
					InitAssessment(&newChallenge, pAssessment);
				}
				else
				{
					DesignerWarning(false, "Challenge [%s] Expected attribute 'Assessment'", newChallenge.m_name);
					bFailedToParse = true; 
				}

				InitUnlockRequirements(newChallenge, pLobbyChallenge);
			}

			// recovery
			if(bFailedToParse)
			{
				m_lobbyChallenges.pop_back(); 
			}
		}
	}
	
}

void CChallengeManager::InitSocialChallengeData(XmlNodeRef node, TSubCategoryList& subcategoryList)
{
	// Parse challenges from XML and Add to m_SocialChallenges; 
	XmlNodeRef pSocialChallenges = node->findChild("SocialChallenges");
	DesignerWarning(pSocialChallenges, "expected to find <SocialChallenges> </SocialChallenges>, not found");
	if(pSocialChallenges)
	{
		// Grab the challenge node
		bool bFailedToParse = false; 
		const int challengeCount = pSocialChallenges->getChildCount();
		m_socialChallenges.reserve(challengeCount);
		for(int i = 0; i < challengeCount; ++i)
		{
			bFailedToParse = false; 
			XmlNodeRef pSocialChallenge = pSocialChallenges->getChild(i);
			if(pSocialChallenge)
			{
				// Add new
				m_socialChallenges.push_back(CChallenge());
				CChallenge& newChallenge     = m_socialChallenges.back(); 
				newChallenge.m_challengeType = eCT_Social; 

				// GENERAL 
				DesignerWarning(pSocialChallenge->haveAttr("name"), "Challenge[%d] Expected attribute name", i+1);
				newChallenge.m_name			  = pSocialChallenge->getAttr("name");				// e.g.name="@sa_alt_melee" 
				InitChallengeStat(&newChallenge, pSocialChallenge);								// e.g.stat="EMPS_KillsByDamageType" + optional param="melee" 
				newChallenge.m_descriptionMsg = pSocialChallenge->getAttr("descriptionMsg");	// e.g.descriptionMsg="@sa_meleekills_desc"
				pSocialChallenge->getAttr("timeLimit",newChallenge.m_initialMatchAllowance);	// e.g.timeLimit ="2" matches
				newChallenge.m_numMatchesRemainingTillFailure = newChallenge.m_initialMatchAllowance; 

				// Sub category - e.g. 'weapon' ' skill' ' general' 
				InitChallengeSubCategory(newChallenge, pSocialChallenge, subcategoryList); 

				// All social challenges are expected to have a 'worthiness' value
				DesignerWarning(pSocialChallenge->haveAttr("worthyValue"), "Social Challenge[%d] Expected attribute worthyValue",i+1);
				pSocialChallenge->getAttr("worthyValue",newChallenge.m_worthyThreshold);

				// ASSESSMENT 
				// e.g. reward="XP" param="500" (no target="x" param as target set when challenge issued based on player stats)
				XmlNodeRef pAssessment = pSocialChallenge->findChild("Assessment");
				if(pAssessment)
				{
					InitAssessment(&newChallenge, pAssessment);
				}
				else
				{
					DesignerWarning(false, "Challenge [%s] Expected attribute 'Assessment'", newChallenge.m_name);
					bFailedToParse = true; 
				}

				InitUnlockRequirements(newChallenge, pSocialChallenge);
			}

			// recovery
			if(bFailedToParse)
			{
				m_socialChallenges.pop_back(); 
			}
		}
	}
}

//---------------------------------------
void CChallengeManager::InitChallengeStat(CChallenge* pChallenge, XmlNodeRef node)
{	
	DesignerWarning(node->haveAttr("stat"), "Challenge[%s] Expected attribute stat",pChallenge->m_name);

	TFixedString32 stat;
	stat = node->getAttr("stat");

	GetStatInfo(pChallenge, stat.c_str());
#ifndef _RELEASE
	pChallenge->m_debugStatName = stat.c_str();
#endif
	const bool expectParam = pChallenge->m_statType == eST_Map || pChallenge->m_statType == eST_DerivedIntMap || pChallenge->m_statType == eST_DerivedFloatMap;

	if(expectParam)
	{
		DesignerWarning(node->haveAttr("statParam"), "Challenge [%s] Expected statParam attribute for stat", pChallenge->m_name);
		if(node->haveAttr("statParam"))
		{
			pChallenge->m_param = node->getAttr("statParam");
		}
	}
}

//---------------------------------------
void CChallengeManager::GetStatInfo(CChallenge* pSet, const char* stat)
{
	const static int k_prefixLen = 7;
	char prefix[k_prefixLen];
	GetPrefixForStat(stat, prefix, k_prefixLen);

	pSet->m_statType = GetStatTypeFromPrefix(prefix);
	GetStatFromType(pSet, stat);
}

//---------------------------------------
void CChallengeManager::GetStatFromType(CChallenge* pChallenge, const char* stat)
{
	switch(pChallenge->m_statType)
	{
	case eST_Int:
		pChallenge->m_iStat = CPersistantStats::GetIntStatFromName(stat);
		break;
	case eST_Float:
		pChallenge->m_fStat = CPersistantStats::GetFloatStatFromName(stat);
		break;
	case eST_StreakInt:
		pChallenge->m_siStat = CPersistantStats::GetStreakIntStatFromName(stat);
		break;
	case eST_StreakFloat:
		pChallenge->m_sfStat = CPersistantStats::GetStreakFloatStatFromName(stat);
		break;
	case eST_Map:
		pChallenge->m_miStat = CPersistantStats::GetMapStatFromName(stat);
		break;
	case eST_DerivedInt:
		pChallenge->m_diStat = CPersistantStats::GetDerivedIntStatFromName(stat);
		break;
	case eST_DerivedFloat:
		pChallenge->m_dfStat = CPersistantStats::GetDerivedFloatStatFromName(stat);
		break;
	case eST_DerivedIntMap:
		pChallenge->m_dimStat = CPersistantStats::GetDerivedIntMapStatFromName(stat);
		break;
	case eST_DerivedFloatMap:
		pChallenge->m_dfmStat = CPersistantStats::GetDerivedFloatMapStatFromName(stat);
		break;

	default:
		DesignerWarning(false, "Challenge[%s] Unable to get stat from Type '%d'", pChallenge->m_name.c_str(),pChallenge->m_statType);
		break;
	}

	DesignerWarning(pChallenge->m_stat != -1, "Challenge[%s] Unable to find stat '%s'", pChallenge->m_name.c_str(),stat);
}


//---------------------------------------
void CChallengeManager::InitAssessment(CChallenge* pChallenge, XmlNodeRef node)
{
	DesignerWarning(strcmpi(node->getTag(), "Assessment") == 0, ("Challenge[%s] Expected 'Assessment' tag but found %s", pChallenge->m_name.c_str(),node->getTag()));

	const Challenge::EType challengeType = pChallenge->GetType(); 
	if(challengeType == eCT_Chance)
	{
		DesignerWarning(node->haveAttr("target"), "Chance Challenge[%s] - Expected attribute target", pChallenge->m_name.c_str());
		node->getAttr("target", pChallenge->m_target);
	}
	else if(challengeType == eCT_Squad)
	{
		DesignerWarning(node->haveAttr("baseTargetPerSquadMember"), "Squad Challenge[%s] - Expected attribute target", pChallenge->m_name.c_str());
		node->getAttr("baseTargetPerSquadMember", pChallenge->m_baseTarget);
		pChallenge->m_target = 0; 
	}

	uint32 perTargetUnitIncrement = 0; 
	node->getAttr("perTargetUnitIncrement", perTargetUnitIncrement);
	DesignerWarning(perTargetUnitIncrement <= 255, "Challenge[%s] - per target unit increment too high (255 max) - See JONB if you want this higher", pChallenge->m_name.c_str());
	pChallenge->m_perTargetUnitIncrement = MIN(perTargetUnitIncrement,255);

	InitRewards(&(pChallenge->m_rewards), node, challengeType);
}

//---------------------------------------
void CChallengeManager::InitRewards(SRewards* pReward, XmlNodeRef node, Challenge::EType challengeType)
{
	if(node->haveAttr("reward"))
	{
		SReward newReward;
		InitReward(&newReward, node, challengeType);
		pReward->m_rewards.push_back(newReward);
	}
	else
	{
		const int childCount = node->getChildCount();
		DesignerWarning(childCount > 0, "Expecting reward childNodes");

		pReward->m_rewards.reserve(childCount);

		for(int i = 0; i < childCount; i++)
		{
			XmlNodeRef rewardNode = node->getChild(i);
			SReward newReward;
			InitReward(&newReward, rewardNode,challengeType);
			pReward->m_rewards.push_back(newReward);
		}
	}
}

//---------------------------------------
void CChallengeManager::InitReward(SReward* pReward, XmlNodeRef node, Challenge::EType challengeType)
{
	DesignerWarning(node->haveAttr("reward"), "Expected attribute reward");


	TFixedString32 rewardName;
	rewardName = node->getAttr("reward");

	pReward->m_type = GetRewardType(rewardName);

	// Only have XP atm.. but can add more later in same way skill assessments do
	if(pReward->m_type == eRT_XP)
	{
		TFixedString32 difficultyStr; // default to easy if error in parsing
		EChallengeDifficulty difficulty = eCD_Easy; // assume easy in-case parse error ior squad challenge
	
		if(challengeType != Challenge::eCT_Squad) // Squad challenges always start at easy and tier up through completion
		{
			DesignerWarning(node->haveAttr("param"), "Expected Param attribute");
			difficultyStr = node->getAttr("param");
		
			if(strcmpi(difficultyStr.c_str(), "NORMAL") == 0)
			{
				difficulty = eCD_Normal; 
			}
			else if(strcmpi(difficultyStr.c_str(), "HARD") == 0)
			{
				difficulty = eCD_Hard;
			}
		}

		switch(challengeType)
		{
		case eCT_Chance:
			{
				pReward->m_pParam = &(m_xpConfig.baseChanceXP[difficulty]);
			}
			break;
		case eCT_Social:
			{
				pReward->m_pParam = &(m_xpConfig.baseSocialXP[difficulty]);
			}
			break;
		case eCT_Lobby:
			{
				pReward->m_pParam = &(m_xpConfig.baseLobbyXP[difficulty]);
			}
			break;
		case eCT_Squad:
			{
				pReward->m_pParam = &(m_xpConfig.baseSquadXP[difficulty]); 
			}
			break;
		}
	}
	else if(pReward->m_type == eRT_Dogtag)
	{
		TFixedString32 dogtagStr;
		DesignerWarning(node->haveAttr("param"), "Expected Param attribute");
		dogtagStr = node->getAttr("param");

		int styleOut = 0;
		int tagIdOut = 0;
		const bool success = CDogTagProgression::GetInstance()->GetStyleIdFromUnlockName( dogtagStr, styleOut, tagIdOut, NULL, 0 );
		CRY_ASSERT(success);

		pReward->m_optionalParam = styleOut;
		pReward->m_optionalParam2 = tagIdOut;
	}
}

//---------------------------------------
void CChallengeManager::Update(float dt)
{
	if(!m_bEnabled || !m_bInitialised)
	{
		return;
	}

	m_playerChallengeCard.Update(dt);

	// Queued tasks
	if(m_bHaveLocalPlayer)
	{
		ProcessFriendChallengeTasks(); 
		ProcessRemoveChallengeTasks(); 

		// For now we just check for new friend challenges on a periodic timer
		UpdatePollForNewFriendChallenges(dt); 
	}

	// Need to aqquire server specified xp config
	UpdateGetChallengeXPConfig(); 

#if !defined(_RELEASE)
	DebugUpdate(dt);
#endif
}

void CChallengeManager::UpdateGetChallengeXPConfig()
{
	if( m_bReattemptAcquireXPConfig && 
		  m_currentTaskId == CryLobbyInvalidTaskID && 
			gEnv->pLobby->GetLobbyServiceType() == eCLS_Online && CurrentlySignedIn())
	{
		
		ICryLobbyService* pLobbyService = gEnv->pLobby->GetLobbyService(eCLS_Online); 
		ICrysis3Lobby *pCrysis3Lobby = pLobbyService->GetCrysis3Lobby();
		if(pCrysis3Lobby)
		{
			ICrysis3ChallengeSystem* pChallengeSystem = pCrysis3Lobby->GetChallengeSystem();
			if(pChallengeSystem)
			{
				int user															= g_pGame->GetExclusiveControllerDeviceIndex();
				CHALLENGE_DEBUG_INFO("[UpdateGetChallengeXPConfig] - Attempting to obtain xp config ");
				// TODO - Hook this up once we have refactored GetChallengeXP blaze side to use client config data source
				ECryLobbyError result									= pChallengeSystem->RequestChallengeConfig(user,&m_currentTaskId,OnGetChallengeXPConfig,this);
			}
		}
		
	}
}

// Primitive polling for now - in future we can possibly poll when buffer of pending below some level / on some event etc
void CChallengeManager::UpdatePollForNewFriendChallenges(const float dt)
{
	m_timeTillNextPollForFriendChallenges -= dt; 
	m_timeTillNextPollForFriendChallenges = max(m_timeTillNextPollForFriendChallenges, 0.0f);
	if(m_timeTillNextPollForFriendChallenges <= 0.0f)
	{
		if(!CPersistantStats::GetInstance()->IsInGame())
		{
			if(m_currentTaskId == CryLobbyInvalidTaskID && gEnv->pLobby->GetLobbyServiceType() == eCLS_Online && CurrentlySignedIn())
			{
				if(m_pendingFriendChallengeInbox.size() < s_maxPendingChallenges)
				{
					ICryLobbyService* pLobbyService = gEnv->pLobby->GetLobbyService(eCLS_Online); 
					ICrysis3Lobby *pCrysis3Lobby = pLobbyService->GetCrysis3Lobby();
					if(pCrysis3Lobby)
					{
						ICrysis3ChallengeSystem* pChallengeSystem = pCrysis3Lobby->GetChallengeSystem();
						if(pChallengeSystem)
						{
							int user															= g_pGame->GetExclusiveControllerDeviceIndex();
							CHALLENGE_DEBUG_INFO("[UpdatePollForNewFriendChallenges] - Time till next poll expired, polling for new challenges, resetting timer to [%d]", static_cast<int>(g_challengeSystemPollForChallengesInterval));
							ECryLobbyError result									= pChallengeSystem->GetChallenges(user,&m_currentTaskId,OnGetFriendChallengesComplete,this);

							m_timeTillNextPollForFriendChallenges = g_challengeSystemPollForChallengesInterval;
						}
					}
				}
			}
		}
	}
}

void CChallengeManager::SetRankedGame(const bool rankedGame)
{
	if (m_bIsRankedGame != rankedGame)
	{
		m_bIsRankedGame = rankedGame;
		CMPMenuHub* pMPMenu = (g_pGame->GetFlashFrontEnd())? g_pGame->GetFlashFrontEnd()->GetMPMenu() : NULL;
		if (pMPMenu)
		{
			pMPMenu->SetMustRefreshChallenges(true);
		}
	}
}

bool CChallengeManager::CanDoChallenges()
{
	// Cannot do challenges in private games
	return m_bIsRankedGame;
}

bool CChallengeManager::CanProgressChallenges()
{
	bool bAllowed = false;

	if (CanDoChallenges())
	{
		if(CPersistantStats::GetInstance()->IsInGame())
		{
			CGameRules *pGameRules = g_pGame->GetGameRules();
			if (pGameRules && pGameRules->HasGameActuallyStarted())
			{
				// Only allowed to progress them ingame
				bAllowed = true;
			}
		}
	}

	return bAllowed;
}


//---------------------------------------

// TODO - these are duplicated from SkillAssessments (for now) - TODO refactor and share
// NOTE - Rather than getting rewards from challenges (loaded from XML) we could just get from server to prevent cheating
void CChallengeManager::Rewards(const uint8 xpMultiplier, SRewards* pReward, bool reward, const void* param /*= NULL*/, const void* param2 /*= NULL*/, const char* description/*=NULL*/, const char* descriptionParam/*=NULL*/)
{
	const int rewardsCount = pReward->m_rewards.size();
	for(int i = 0; i < rewardsCount; i++)
	{
		Reward(xpMultiplier, &pReward->m_rewards[i], reward, param, param2, description, descriptionParam);
	}
}

void CChallengeManager::Reward(const uint8 xpMultiplier, SReward *pReward, bool reward, const void* param /*= NULL*/, const void* param2 /*= NULL*/, const char* description/*=NULL*/, const char* descriptionParam/*=NULL*/ )
{
	CHALLENGE_DEBUG_INFO( "CChallengeManager::Reward() type=%d; reward=%d; param=%s; param2=%s",	pReward->m_type, reward, param ? (char*)param : "NULL", param2 ? (char*)param2 : "NULL" );

	// For now only have to worry about giving XP but can add different types very easily
	switch(pReward->m_type)
	{
		case eRT_XP:
			{
				if (reward)
				{
					CRY_ASSERT(param && param2);	//won't crash but will give show %1 and %2 in hud message

					const char* groupName				= (const char*)param;        // Group name, e.g 'Chance/Social/Lobby' etc
					const char* challengeName			= (const char*)param2;       // Assessment name e.g 'Recruit'
					const char* xpAwardDescription		= description;
					const char* xpAwardDescriptionParam	= descriptionParam;
					const int   xp						= CalculateXPReward(xpMultiplier, *pReward);          // XP given

					// Just hijack the assessment complete message as a quick test
					SHUDEventWrapper::OnChallengeCompleteMessage( groupName, challengeName, xpAwardDescription, xpAwardDescriptionParam, xp );

					// moved to after so that promotions from skill assessments come in AFTER the assessment 
					CPlayerProgression::GetInstance()->ChallengeCompletedEvent(xp);
				}
			}
			break;
		case eRT_Dogtag:
			{
				CDogTagProgression::GetInstance()->UnlockDogtag( (CDogtag::SStyle::EEnum)pReward->m_optionalParam, pReward->m_optionalParam2, true, true );
			}
			break;

		default:
			CRY_ASSERT(0);
			break;
	}
}

CChallenge* CChallengeManager::RequestChallenge( const Challenge::EType challengeType, const TChallengeArray* pForbiddenChallenges )
{
	CHALLENGE_DEBUG_SELECTION_INFO( "//////////////////////////////////////////////" );
	CHALLENGE_DEBUG_SELECTION_INFO( "[RequestChallenge] - type<%s>", s_challengeTypeNames[challengeType] );  

	// We pick challenges differently depending on what their type is
	CChallenge* pSelected = NULL;

	switch(challengeType)
	{
	case eCT_Chance:
			// For now we just pick randomly from challenges in list (TODO - We will ultimately add weighting of some sort to these). 
			CRY_ASSERT(m_bHaveLocalPlayer);
			pSelected = RequestChanceChallenge( pForbiddenChallenges );
		break;
	case eCT_Squad:
		CRY_ASSERT(m_bHaveLocalPlayer);
		pSelected = RequestSquadChallenge( pForbiddenChallenges );
		if(pSelected)
		{
			SetupSquadChallengeProgressionTier(*pSelected);
			RefreshSquadChallengeTargetAndXP(*pSelected); 
		}
		break;
	case eCT_Social:
			// This will eventually requisition a friend challenge or (if none suitable) a 'personal best' type challenge. 
			CRY_ASSERT(m_bHaveLocalPlayer);
			pSelected = RequestSocialChallenge( pForbiddenChallenges );  
		break;
	case eCT_Lobby:
			// At this point we *should* have already calculated what our next lobby challenge is (the game ended a while ago and winner should have sent challenge to all) If not, return nothing / default
			pSelected = RequestLobbyChallenge( pForbiddenChallenges ); 
		break;
	default:
		CRY_ASSERT_MESSAGE("CChallengeManager::RequestChallenge - requested Unknown type %d", challengeType != eCT_Invalid ? Challenge::s_challengeTypeNames[challengeType] : "INVALID");
		break;
	}

	if(pSelected)
	{
		// Before we hand a challenge back to the user, perform any processing required on this challenge (e.g. resetting random xp quantity etc)
		CHALLENGE_DEBUG_SELECTION_INFO("[RequestChallenge] - Selected <%s> <subcategory %d - %s> - Now calling Init XP Awards", CHUDUtils::LocalizeString(pSelected->m_name.c_str()), pSelected->m_subCategory, pSelected->m_subCategoryName.c_str() );
		InitXPAwards(pSelected); 
	}

	CHALLENGE_DEBUG_SELECTION_INFO( "//////////////////////////////////////////////" );
	return pSelected; 
}

void CChallengeManager::RefreshSquadChallengeTargetAndXP(CChallenge& challenge)
{
	// Once IN an active game.. we can no longer update target / xp
	bool bInActiveGame =  CPersistantStats::GetInstance()->IsInGame(); 
	if(bInActiveGame)
	{
		return; 
	}

	CRY_ASSERT(challenge.m_challengeType == eCT_Squad); 

	CSquadManager* pSquadManager = g_pGame->GetSquadManager();
	int numSquadMates = 1; // Always count self
	if(pSquadManager)
	{
		numSquadMates = pSquadManager->GetSquadSize(); 
		if(challenge.m_currentProgressionTier.m_prevTarget == 0)
		{
			challenge.m_target = challenge.m_baseTarget * numSquadMates; 
			CHALLENGE_DEBUG_SELECTION_INFO("[RefreshSquadChallengeTargetAndXP] - <%s> - First time setup - setting challenge target to base target<%u> * numSquadmates<%u> [TOTAL: %u]", CHUDUtils::LocalizeString(challenge.GetName()), challenge.m_baseTarget, numSquadMates, challenge.m_target);
		}
		else
		{
			// subsequent refresh 
			CHALLENGE_DEBUG_SELECTION_INFO("[RefreshSquadChallengeTargetAndXP] - <%s> - num Squadmates<%d> - baseTarget<%u> ", CHUDUtils::LocalizeString(challenge.GetName()), numSquadMates, challenge.m_baseTarget);

			// NOTE - how do we handle numbers of squadmates changing BETWEEN matches?? i.e. we could be doubling the target, but 3 leave... Is it a self 
			// policing problem? i.e. players leave, cant be completed, so resets? Or do we want something cleverer?

			// This reflects the TOTAL TARGET
			challenge.m_target = challenge.m_currentProgressionTier.m_prevTarget;
			challenge.m_target += static_cast<uint8>(static_cast<float>(challenge.m_target) * challenge.m_currentProgressionTier.targetTierMultiplier);
			CHALLENGE_DEBUG_SELECTION_INFO("[RefreshSquadChallengeTargetAndXP] - <%s> - progressionTier< prevTarget[%u] Multiplier[%.3f] > - FINAL CHALLENGE TARGET <%u>", CHUDUtils::LocalizeString(challenge.GetName()), challenge.m_currentProgressionTier.m_prevTarget, challenge.m_currentProgressionTier.targetTierMultiplier, challenge.m_target );
		}
	}

	// Squad Challenge XP rewards now need to point to the correct tier. E.g. when upgraded ( look at numCompletions) , if was awarding 'EASY' xp, now award 'MEDIUM'. If was awarding 'MEDIUM' now award 'HARD' etc
	uint8 index = challenge.m_numCompletions;
	index = min(index, static_cast<uint8>(eCD_Max-1));
	SRewards& rewards = challenge.m_rewards; 
	const int rewardsCount  = rewards.m_rewards.size(); 
	for(int i = 0; i < rewardsCount; i++)
	{
		SReward& reward = rewards.m_rewards[i]; 
		if(reward.m_type == eRT_XP)
		{
				// Just directly index by num completions for now to obtain xp reward. 0 completions == easy. 1 completions == normal. 2 completions == hard.
				reward.m_pParam = &m_xpConfig.baseSquadXP[index];
				CHALLENGE_DEBUG_SELECTION_INFO("[RefreshSquadChallengeTargetAndXP] - <%s> - challenge completed <%u> times, so challenge xp tier set to <%u - %s> - worth base xp <%u>", CHUDUtils::LocalizeString(challenge.GetName()), challenge.m_numCompletions, index, (index == eCD_Easy ? "EASY" : index == eCD_Normal ? "NORMAL" : "HARD"), m_xpConfig.baseSquadXP[index]);
				CHALLENGE_DEBUG_SELECTION_INFO("[RefreshSquadChallengeTargetAndXP] - Calling init xp awards to calculate new total xp");
				InitXPAwards(&challenge);
		}
	}

	// The per player target + xp will be multiplied by this value
	challenge.m_xpMultiplier = static_cast<uint8>(numSquadMates); 
}

CChallenge* CChallengeManager::RequestLobbyChallenge(const TChallengeArray* pForbiddenChallenges)
{
	// If we have already calculated our lobby challenge at this point (should have) then return the cached one we calculated from last round's stats
	// Only supporting one for now (can add an array of these if necessary)
	if(m_pChosenLobbyChallenge && !m_pChosenLobbyChallenge->IsComplete() && !m_pChosenLobbyChallenge->IsFailed()) // Check if completed/failed (could be the OLD challenge!)
	{

		CHALLENGE_DEBUG_SELECTION_INFO("[RequestLobbyChallenge] - providing CORRECT Lobby Challenge received earlier from <%s>", m_pChosenLobbyChallenge->m_issuedByPlayerName.empty() ? "UNKNOWN PLAYER": m_pChosenLobbyChallenge->m_issuedByPlayerName.c_str());
		return m_pChosenLobbyChallenge; 
	}
	else if(m_numGamesPlayedInThisLobby > 0) 
	{
		// If this is not our first game.. but we haven't received a new lobby challenge yet then something strange has happened. Perhaps there is a large amount of lag 
		// and we haven't yet received the new lobby challenge from the server. Fall back on creating one of our own
		CHALLENGE_DEBUG_SELECTION_INFO("[RequestLobbyChallenge] - haven't received lobby challenge from winner yet.. providing FALLBACK Lobby Challenge based on our own stats");
		m_pChosenLobbyChallenge = GenerateLobbyChallengeFromLocalPlayer(pForbiddenChallenges); 
		m_pChosenLobbyChallenge->ResetProgress(true); 
		return m_pChosenLobbyChallenge; 
	}

	// Having to play one round to generate the first lobby challenge gets old fast... for debugging... lets add a way to bypass this standard behaviour
#ifndef _RELEASE
	if(!m_pChosenLobbyChallenge && g_challengeSystemForceReturnDummyLobbyChallenge)
	{
		// Then there is no lobby challenge chosen (e.g. its the first game...) but for debugging we don't care what stat is chosen.
		CHALLENGE_DEBUG_SELECTION_INFO("[RequestLobbyChallenge] - DEBUG - FORCE RETURN SET TO TRUE - forcing generation of lobby challenge from local player");
		m_pChosenLobbyChallenge = GenerateLobbyChallengeFromLocalPlayer(pForbiddenChallenges); 
		m_pChosenLobbyChallenge->ResetProgress(true); 
		return m_pChosenLobbyChallenge; 
	}
#endif // #ifndef _RELEASE
	
	CHALLENGE_DEBUG_SELECTION_INFO("[RequestLobbyChallenge] - NONE set yet - is this our first game? ");
	return NULL; 
	
}

void CChallengeManager::InitXPAwards(CChallenge* pChallenge) const
{
	CRY_ASSERT(pChallenge); 
	CHALLENGE_DEBUG_INFO( "--------------------------------------------------------------------------------------------");
	CHALLENGE_DEBUG_INFO( "CChallengeManager::InitXPAwards() name = %s",	CHUDUtils::LocalizeString(pChallenge->m_name.c_str()));

	// Cache/create these here once
	CIntToFloat fRank(CalculateRankData(*pChallenge)); // rank in range [1,N]
	
	CIntToFloat xpRoundToNearest(g_challengeSystemXPRoundToNearest);
	float fBonusXP	  = 0.0f; 

	SRewards& rewards = pChallenge->m_rewards; 
	const int rewardsCount  = rewards.m_rewards.size(); 
	for(int i = 0; i < rewardsCount; i++)
	{
		SReward& reward = rewards.m_rewards[i]; 

		// Setup the random quantity of xp on this challenge
		if(reward.m_type == eRT_XP)
		{
			// Set the optional param to contain the bonus xp (DONT MESS WITH m_param - this contains the *base* xp that never changes). 
			reward.m_optionalParam   = 0;
			int baseXPVal = (reward.m_pParam ? *reward.m_pParam : 0 ); 
			CIntToFloat baseRewardXP(baseXPVal);

			///////////////
			//  RANK XP  // 
			///////////////

			// By design - apply the rank multiplier NOW (i.e. leveling up after being handed this challenge will not affect the xp awarded)
			if(g_challengeSystemXPApplyRankMultiplierBonus > 0.0f)
			{
				// Calculate the desired total xp this challenge should be worth
				const float totalUnmultipliedXP = baseRewardXP.Convert() + fBonusXP; // (BaseXP) + (small quantity of Random XP - up to a % of base)
				const float desiredTotalXP		= totalUnmultipliedXP + (totalUnmultipliedXP * (fRank.Convert()-1.0f) * g_challengeSystemXPApplyRankMultiplierBonus); // always grant *full* xp for level 1, multiplier is for each *additional* rank  

				// work out diff between base and desired + store in optional param (e.g. total xp to award now == baseXP(reward.m_param) + fBonusXP)
				fBonusXP = max(desiredTotalXP - baseXPVal, 0.0f);

				CHALLENGE_DEBUG_INFO( "[InitXPAwards - applying rank mult] : rankMultiplier<%.3f>, rank<%.1f>, bonusXP<%d>, totalXPAfterRankMP<%d>", g_challengeSystemXPApplyRankMultiplierBonus, fRank.Convert(), static_cast<int>(fBonusXP), baseXPVal + static_cast<int>(fBonusXP));  
			}

			///////////////
			//	Unit XP	 //
			///////////////
			fBonusXP += static_cast<float>(pChallenge->GetPerTargetUnitIncrement() * pChallenge->GetTarget());

			///////////////
			//   ROUND   // 
			///////////////

			if(g_challengeSystemXPRoundToNearest > 0)
			{
				// Ensure we always round to nearest (rather than just chopping off the remainder)
				fBonusXP += 0.5f * xpRoundToNearest.Convert();							 // e.g. 130 to nearest 50 becomes (130 + 25 (half50) ) == 180. 
				const float remainder     = fmodf(fBonusXP, xpRoundToNearest.Convert()); // 180 % 50 == 30
				fBonusXP -= remainder;													 // 180 - 30 == 150 

				CHALLENGE_DEBUG_INFO( "[InitXPAwards - rounding] : baseXP<%d>, roundedBonusXP<%d>, roundedTotal<%d>", baseXPVal, static_cast<int>(fBonusXP), baseXPVal + static_cast<int>(fBonusXP) ); 
			}

			// Now assign back to stored member var in a single int cast
			reward.m_optionalParam = static_cast<int>(fBonusXP); 
			
		}
	}
}

int CChallengeManager::CalculateRankData(CChallenge& challenge) const
{
	if(challenge.GetType() != Challenge::eCT_Squad)
	{
		// Local challenges use local player rank
		return CPlayerProgression::GetInstance()->GetData(EPP_DisplayRank);
	}
	else
	{
		// Squad challenges use average player rank (round up?)
		CSquadManager* pSquadManager = g_pGame->GetSquadManager();
		CRY_ASSERT(pSquadManager);

		uint32 rankTotal	 = 0; 
		uint8 numSquaddies = 0; 

		const SSessionNames* pSquadSessionNames = pSquadManager->GetSessionNames();
		CRY_ASSERT(pSquadSessionNames); 
		CRY_ASSERT(!pSquadSessionNames->m_sessionNames.empty()); 
		numSquaddies = static_cast<uint8>(pSquadSessionNames->m_sessionNames.size()); 

		// DUMMY TEST
		const SSessionNames &sessionNames = g_pGame->GetGameLobby()->GetSessionNames();
		unsigned int numPlayers			  = sessionNames.Size();
		CRY_ASSERT(!sessionNames.m_sessionNames.empty()); 
		// DUMMY TEST

		for (unsigned int i = 0; i < numSquaddies; ++i)
		{
			const SSessionNames::SSessionName &squadSessionName = pSquadSessionNames->m_sessionNames[i];
			if(!squadSessionName.m_isDedicated)
			{
			
				// For some reason squad manager eLUD_Rank data is always 0. grab from here instead.
				for (unsigned int j = 0; j < numPlayers; ++j)
				{
					const SSessionNames::SSessionName &player = sessionNames.m_sessionNames[j];
					if(player.m_userId == squadSessionName.m_userId)
					{
						rankTotal += player.m_userData[eLUD_Rank]; 
						break;
					}
				}
			}
		}

		CRY_ASSERT(numSquaddies > 0); // Should always have ourselves at least...
		float fAvgRank = static_cast<float>(rankTotal) + 0.5f; // round up 
		fAvgRank /= numSquaddies; 

		CHALLENGE_DEBUG_INFO( "[CalculateRankData] : numSquaddies-inclSelf<%u> totalRank<%u> avgRank<%u>", numSquaddies, rankTotal, static_cast<int>(fAvgRank) ); 

		return static_cast<int>(fAvgRank); 
	}
}

void CChallengeManager::CalculateLowestSquaddieRankData(int& rank, int& reincarnations) const
{
	unsigned int localPlayerControllerDeviceIndex = g_pGame->GetExclusiveControllerDeviceIndex();
	CryUserID localUserId								= gEnv->pLobby->GetLobbyService()->GetUserID(localPlayerControllerDeviceIndex);

	CSquadManager* pSquadManager = g_pGame->GetSquadManager();
	CRY_ASSERT(pSquadManager);

	const SSessionNames* pSquadSessionNames = pSquadManager->GetSessionNames();
	CRY_ASSERT(pSquadSessionNames); 
	CRY_ASSERT(!pSquadSessionNames->m_sessionNames.empty()); 

#ifndef _RELEASE
	uint8 lowestIndex = 0; 
#endif // #ifndef _RELEASE

	uint8 numSquaddies = static_cast<uint8>(pSquadSessionNames->m_sessionNames.size()); 
	for (unsigned int i = 0; i < numSquaddies; ++i)
	{
		const SSessionNames::SSessionName &squadSessionName = pSquadSessionNames->m_sessionNames[i];
		if(!squadSessionName.m_isDedicated)
		{
			if(squadSessionName.m_userId == localUserId)
			{
				int localRank = CPlayerProgression::GetInstance()->GetData(EPP_DisplayRank); 
				if(localRank < rank)
				{
					rank					 = localRank; 
					reincarnations = CPlayerProgression::GetInstance()->GetData(EPP_Reincarnate); 

#ifndef _RELEASE
					lowestIndex = i;
#endif // #ifndef _RELEASE

				}
			}
			else if(squadSessionName.m_userData[eLUD_Rank]  < rank)
			{
				rank					 = squadSessionName.m_userData[eLUD_Rank]; 
				reincarnations = squadSessionName.GetReincarnations();

#ifndef _RELEASE
				lowestIndex = i;
#endif // #ifndef _RELEASE

			}
		}
	}

	CHALLENGE_DEBUG_INFO( "[CalculateLowestSquaddieRank] : lowestRank<%d>, reincarnations<%d> - <%s>", rank, reincarnations, (lowestIndex > 0) ? pSquadSessionNames->m_sessionNames[lowestIndex].m_name : "UNKNOWN"); 
}

CChallenge* CChallengeManager::RequestChanceChallenge(const TChallengeArray* pForbiddenChallenges)
{
	CChallenge* pNext = NULL; 
	bool bContinueSelecting = true;
	int remainingDealAttempts = m_chanceChallenges.size(); 
	while(bContinueSelecting)
	{
		if(!m_chanceChallenges.empty())
		{
			pNext = &m_chanceChallenges[m_randomChanceDeck.DealNext()];
			--remainingDealAttempts;
		}
	#ifndef _RELEASE
		else
		{
			CryLogAlways("[RequestChanceChallenge] < error - no chance challenges... this isnt good");
		}
	#endif //#ifndef _RELEASE

		bContinueSelecting = false; 

		// Test against forbidden
		if(pNext)
		{
			if(IsChallengeForbidden(pNext, pForbiddenChallenges, eCT_Chance))
			{
				CHALLENGE_DEBUG_SELECTION_INFO("[RequestChanceChallenge] - Rejected <%s> as it is forbidden", CHUDUtils::LocalizeString(pNext->m_name.c_str()));
				bContinueSelecting = true; 
			}
			else if(IsChallengeLocked(pNext))
			{
				CHALLENGE_DEBUG_SELECTION_INFO("[RequestChanceChallenge] - Rejected <%s> as unlock requirements not met", CHUDUtils::LocalizeString(pNext->m_name.c_str()));
				bContinueSelecting = true; 
			}
			else if(IsChallengeSubCategoryOversaturated(*pNext)) // e.g. we already have 2 weapon challenges.. don't pick a 3rd of that type if we can help it
			{
				if(remainingDealAttempts > 0)
				{
					CHALLENGE_DEBUG_SELECTION_INFO("[RequestChanceChallenge] - Rejected <%s> as sub category<%d - %s> oversaturated", CHUDUtils::LocalizeString(pNext->m_name.c_str()), pNext->m_subCategory, pNext->m_subCategoryName.c_str() );
					bContinueSelecting = true; 
				}
				else
				{
					CHALLENGE_DEBUG_SELECTION_INFO("[RequestChanceChallenge] - Ideally would have liked to Reject <%s> as sub category<%d - %s> oversaturated - BUT no attempts remaining - perhaps there aren't enough subcategories of challenge added in <ChanceChallenges> - challenges.xml ", CHUDUtils::LocalizeString(pNext->m_name.c_str()), pNext->m_subCategory, pNext->m_subCategoryName.c_str() );
				}
			}
		}
	}
	return pNext; 
}


CChallenge* CChallengeManager::RequestSquadChallenge(const TChallengeArray* pForbiddenChallenges)
{

	// Only hand out a squad challenge if A) this player is in a squad B) they are squad leader C) they are in a lobby
	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	bool bSquadLeader = pSquadManager ? pSquadManager->InCharge() : true;
	bool bHaveSquadMates = pSquadManager ? pSquadManager->HaveSquadMates() : false; 
	bool bInActiveGame =  CPersistantStats::GetInstance()->IsInGame(); 
	bool bInLobby = (g_pGame->GetGameLobby() != NULL);

	if(!bHaveSquadMates || !bSquadLeader || bInActiveGame || !bInLobby)
	{
		CHALLENGE_DEBUG_SELECTION_INFO("[RequestSquadChallenge] - Rejected Request outright as local user does not meet eligibility requirements - HaveSquadMates[ %s ] SquadLeader[ %s ] - Active game[ %s ] - In Lobby[ %s ]", bHaveSquadMates ? "TRUE" : "FALSE" , bSquadLeader ? "TRUE" : "FALSE", bInActiveGame ? "TRUE" : "FALSE", bInLobby ? "TRUE" : "FALSE");
		return NULL; 
	}

	CChallenge* pNext = NULL; 
	bool bContinueSelecting = true;
	int remainingDealAttempts = m_squadChallenges.size(); 
	while(bContinueSelecting)
	{
		if(!m_squadChallenges.empty())
		{
			pNext = &m_squadChallenges[m_randomSquadDeck.DealNext()];
			--remainingDealAttempts;
		}
#ifndef _RELEASE
		else
		{
			CryLogAlways("[RequestSquadChallenge] < error - no squad challenges... this isnt good");
		}
#endif //#ifndef _RELEASE

		bContinueSelecting = false; 

		// Test against forbidden
		if(pNext)
		{
			if(IsChallengeForbidden(pNext, pForbiddenChallenges, eCT_Squad))
			{
				CHALLENGE_DEBUG_SELECTION_INFO("[RequestSquadChallenge] - Rejected <%s> as it is forbidden", CHUDUtils::LocalizeString(pNext->m_name.c_str()));
				bContinueSelecting = true; 
			}
			else if(IsChallengeLocked(pNext))
			{
				CHALLENGE_DEBUG_SELECTION_INFO("[RequestSquadChallenge] - Rejected <%s> as unlock requirements not met", CHUDUtils::LocalizeString(pNext->m_name.c_str()));
				bContinueSelecting = true; 
			}
			else if(IsChallengeSubCategoryOversaturated(*pNext)) // e.g. we already have 2 weapon challenges.. don't pick a 3rd of that type if we can help it
			{
				if(remainingDealAttempts > 0)
				{
					CHALLENGE_DEBUG_SELECTION_INFO("[RequestSquadChallenge] - Rejected <%s> as sub category<%d - %s> oversaturated", CHUDUtils::LocalizeString(pNext->m_name.c_str()), pNext->m_subCategory, pNext->m_subCategoryName.c_str() );
					bContinueSelecting = true; 
				}
				else
				{
					CHALLENGE_DEBUG_SELECTION_INFO("[RequestSquadChallenge] - Ideally would have liked to Reject <%s> as sub category<%d - %s> oversaturated - BUT no attempts remaining - perhaps there aren't enough subcategories of challenge added in <SquadChallenges> - challenges.xml ", CHUDUtils::LocalizeString(pNext->m_name.c_str()), pNext->m_subCategory, pNext->m_subCategoryName.c_str() );
				}
			}
		}
	}

	// If exists.. reset xp / progression 
	ResetSquadChallenge(pNext);

	return pNext; 
}

// If we already have challenges on the challenge card that are the same subcategory as the replacement challenge, we can reject it
// if we feel that having too many of that particular category is a bad thing. 
bool CChallengeManager::IsChallengeSubCategoryOversaturated(const CChallenge& selected) const
{
	TChallengeArray currentlyAvailableChallenges = m_playerChallengeCard.GetChallengeArray(selected.GetType())->m_array;
	return !CanAddAnotherOfSubCategory(currentlyAvailableChallenges,selected.m_subCategory);
}

bool CChallengeManager::IsChallengeLocked(const CChallenge* pSelected) const
{
	if(pSelected && pSelected->m_hasUnlockRequirements)
	{
		SPPHaveUnlockedQuery results;

		// Depending on wether this is a squad challenger, or a local challenge, we have different requirements to check unlocks
		// Squad challenges require checking unlocks against the lowest ranking squad member
		if(pSelected->GetType() == eCT_Squad)
		{
			int reincarnations =0 ; 
			int rank = 0; 
			CalculateLowestSquaddieRankData(rank, reincarnations); 
			CPlayerProgression::GetInstance()->HaveUnlockedByRank(pSelected->m_unlockWithType, pSelected->m_unlockWith.c_str() ,results, rank, reincarnations, true);
			if (results.exists && results.unlocked == false)
			{
				return true; 
			}
		}
		else
		{
			CPlayerProgression::GetInstance()->HaveUnlocked(pSelected->m_unlockWithType, pSelected->m_unlockWith.c_str() ,results);
			if (results.exists && results.unlocked == false)
			{
				return true; 
			}
		}


	}
	return false; 
}

bool CChallengeManager::IsChallengeForbidden(const CChallenge* pChallenge, const TChallengeArray* pForbiddenChallenges, const Challenge::EType challengeType) const
{
	if(pChallenge && pForbiddenChallenges && std::find(pForbiddenChallenges->begin(), pForbiddenChallenges->end(), pChallenge) != pForbiddenChallenges->end())
	{
		const TChallengeContainer* pChallengeContainer = NULL; 
		switch(challengeType)
		{
		case eCT_Chance:
			pChallengeContainer =  &m_chanceChallenges;
			break;
		case eCT_Social:
			pChallengeContainer =  &m_socialChallenges;
			break;
		case eCT_Lobby:
			pChallengeContainer =  &m_lobbyChallenges;
			break;
		case eCT_Squad:
			pChallengeContainer =  &m_squadChallenges;
			break;
		default:
			CRY_ASSERT_MESSAGE(false, "[IsChallengeForbidden] < Error - challenge type unknown");
			break; 
		}

		// If we have forbidden *ALL* available challenges (e.g. we only have 3 chance challenges defined from bad data + 3 slots  or whatever..).. prevent getting stuck in an infinite loop where we reject all challenges. 
		if(pChallengeContainer && pChallengeContainer->size() > pForbiddenChallenges->size()) 
		{
#ifndef _RELEASE
			CryFixedStringT<32> challengeTypeString = CHUDUtils::LocalizeString(GetNameFromChallengeType(pChallenge->GetType()));
			CryFixedStringT<64> challengeNameString = CHUDUtils::LocalizeString(pChallenge->m_name.c_str());
#endif//#ifndef _RELEASE
			CHALLENGE_DEBUG_SELECTION_INFO("[IsChallengeForbidden] - Rejected <%s %s> as appears in forbidden challenges and other challenges available", challengeTypeString.c_str(), challengeNameString.c_str());
			return true; 
		}
	}
	return false; 
}

CChallenge* CChallengeManager::RequestSocialChallenge(const TChallengeArray* pForbiddenChallenges)
{
	if(!m_socialChallenges.empty())
	{
		TChallengeArray worthyChallenges; 
		worthyChallenges.reserve(m_socialChallenges.size()); 

		// Attempt to select friend challenge
		TServerChallengeUID chosenChallengeUID = 0; 
		CChallenge* pChallenge							   = RequestAppropriateFriendChallenge(pForbiddenChallenges, chosenChallengeUID); 

		// If we have no appropriate friend challenge, fall back on a 'personal best' style challenge
		if(!pChallenge)
		{
			// Determine which of our possible challenges are good fits for the local player
			DetermineWorthyChallenges( m_socialChallenges, worthyChallenges, pForbiddenChallenges );

			// Of those challenges that are worthy, select one (this can be random for now)
			if(!worthyChallenges.empty())
			{
				pChallenge = SelectChallengeFromWorthy( worthyChallenges ); 
				if(pChallenge)
				{
					CHALLENGE_DEBUG_SELECTION_INFO("[RequestSocialChallenge] - Challenge %s Selected from worthy", CHUDUtils::LocalizeString(pChallenge->m_name.c_str()));
				}
			}

			if(!pChallenge)
			{
				CHALLENGE_DEBUG_SELECTION_INFO("[RequestSocialChallenge] - No Worthy challenges found!! Selecting from all social at random");
				pChallenge = SelectChallengeAtRandom(pForbiddenChallenges, eCT_Social); 
			}

			if( pChallenge )
			{
				// If a player has played no games... we don't want to hand out challenges like 'get 1 kill' as they feel pretty rubbish. At least hand out the 'worthy' value
				pChallenge->m_target = max(GetRecentPlayerStatValue(pChallenge)+1, static_cast<int>(pChallenge->m_worthyThreshold));

				// RESET Fields NOT used by social challenges (friend challenge specific)
				pChallenge->m_senderUID = CryUserInvalidID;
				pChallenge->m_issuedByPlayerName = ""; 
			}
		}
		else
		{
			// We have selected a friend challenge, it is now in play, remove from server immediately, game now responsible for it. 
			RemoveMyFriendChallengeFromInbox(chosenChallengeUID); 
			RemoveMyFriendChallengeFromServer(chosenChallengeUID); 
		}

		if(pChallenge)
		{
			CHALLENGE_DEBUG_SELECTION_INFO("[RequestSocialChallenge] - Challenge %s target set as %d [actual %d / minWorthy %d]", CHUDUtils::LocalizeString(pChallenge->m_name.c_str()), pChallenge->m_target,GetRecentPlayerStatValue(pChallenge), pChallenge->m_worthyThreshold);
			return pChallenge; 
		}
	}
#ifndef _RELEASE
	else
	{
		CryLogAlways("CChallengeManager RequestSocialChallenge() < error - no social challenges...  this isnt good");
	}
#endif //#ifndef _RELEASE

	return NULL;
}

CChallenge* CChallengeManager::SelectChallengeAtRandom(const TChallengeArray* pForbiddenChallenges, const Challenge::EType challengeType)
{
	CChallenge* pChallenge = NULL; 
	TChallengeContainer& challengeContainer = *SelectArrayByType(challengeType);

	if(!challengeContainer.empty())
	{

		// Configure a random number deck (no autoreshuffle on empty), and attempt to pull randomly selected challenges till have exhausted all (ensures no duplicates). 
		CRandomNumberDeck randomNumberDeck;
		const int seed =  (int)(gEnv->pTimer->GetFrameStartTime(ITimer::ETIMER_UI).GetValue()); // Arbitrary seed for now
		randomNumberDeck.Init(seed, challengeContainer.size()-1, 0, false);

		uint32 containerSize				= challengeContainer.size(); 
		uint32 numAttemptsRemaining 		= containerSize; 
		while(!randomNumberDeck.Empty())
		{
			pChallenge = &challengeContainer[randomNumberDeck.DealNext()]; 
			--numAttemptsRemaining;

#ifndef _RELEASE
			CryFixedStringT<32> challengeTypeString = CHUDUtils::LocalizeString(GetNameFromChallengeType(pChallenge->GetType()));
			CryFixedStringT<64> challengeNameString = CHUDUtils::LocalizeString(pChallenge->m_name.c_str());
#endif//#ifndef _RELEASE

			if(IsChallengeForbidden(pChallenge, pForbiddenChallenges, challengeType))
			{
				CHALLENGE_DEBUG_SELECTION_INFO("[SelectChallengeAtRandom -%s-] - Rejected <%s> as it is forbidden", challengeTypeString.c_str(), challengeNameString.c_str());
			}
			else if(IsChallengeLocked(pChallenge))
			{
				CHALLENGE_DEBUG_SELECTION_INFO("[SelectChallengeAtRandom -%s-] - Rejected <%s> as unlock requirements not met", challengeTypeString.c_str(), challengeNameString.c_str());
			}
			else if(numAttemptsRemaining > 0 && IsChallengeSubCategoryOversaturated(*pChallenge)) // e.g. we already have 2 weapon challenges.. don't pick a 3rd of that type if we can help it
			{
				CHALLENGE_DEBUG_SELECTION_INFO("[SelectChallengeAtRandom -%s-] - Rejected <%s> as sub category<%d - %s> oversaturated", challengeTypeString.c_str(), CHUDUtils::LocalizeString(pChallenge->m_name.c_str()), pChallenge->m_subCategory, pChallenge->m_subCategoryName.c_str() );
			}
			else
			{
				return pChallenge; 
			}
		}
		
		CHALLENGE_DEBUG_SELECTION_INFO("[SelectChallengeAtRandom] - random number deck OUT OF INDICES - aborting and returning NULL");
		return NULL;	
	}
	return pChallenge; 
}

CChallenge* CChallengeManager::RequestAppropriateFriendChallenge(const TChallengeArray* pForbiddenChallenges, TServerChallengeUID& outChosenUID)
{
	CHALLENGE_DEBUG_SELECTION_INFO("[RequestAppropriateFriendChallenge] - Currently have <%d> pending friend challenges, assessing candidates.", static_cast<int>(m_pendingFriendChallengeInbox.size()));
	if(!m_pendingFriendChallengeInbox.empty() && !HaveExceededLimitForAvailableFriendChallenges())
	{
		// Do a pass over challenges and remove any that are no longer valid (e.g. friend no longer a friend etc)
		RemoveObsoleteChallengesFromFriendInbox();

		// Find first new friend challenge candidate
		uint8 size  = static_cast<uint8>(m_pendingFriendChallengeInbox.size());
		for(uint8 i = 0; i < size; ++i )
		{
			SChallengeInfo& candidate = m_pendingFriendChallengeInbox[i]; 
		
			// If passes all tests.. create a real challenge from this challenge
			CChallenge* pNextChallenge = &m_socialChallenges[candidate.m_challenge_id];
			if(!IsChallengeForbidden(pNextChallenge, pForbiddenChallenges, eCT_Social) 
				&& !IsChallengeLocked(pNextChallenge)) // we don't allow locked challenges
			{
				// Don't hand out this friend challenge if already have friend challenge from same sender, if others available
				if( (!HaveActiveChallengeFromSameSender(eCT_Social, candidate) || 
					i >= (size-1)) )
				{
					CHALLENGE_DEBUG_SELECTION_INFO("[RequestAppropriateFriendChallenge] - Challenge <%s> <UID %llu> SELECTED", CHUDUtils::LocalizeString(pNextChallenge->GetName()), candidate.m_serverUID );
					ConfigureChallengeFromInfo(*pNextChallenge, candidate);
					outChosenUID = candidate.m_serverUID;
					return pNextChallenge; 
				}
#ifndef _RELEASE
				else
				{
					CHALLENGE_DEBUG_SELECTION_INFO("[RequestAppropriateFriendChallenge] - Challenge <%s> REJECTED, not appropriate as already have active challenge from that sender, and there are other candidates to check", CHUDUtils::LocalizeString(pNextChallenge->GetName()) );
				}
#endif // #ifndef _RELEASE

			}
#ifndef _RELEASE
			else
			{
				CHALLENGE_DEBUG_SELECTION_INFO("[RequestAppropriateFriendChallenge] - Challenge <%s> REJECTED, as is FORBIDDEN (already have same challenge active)", CHUDUtils::LocalizeString(pNextChallenge->GetName()));
			}
#endif // #ifndef _RELEASE

		}
	}

	CHALLENGE_DEBUG_SELECTION_INFO("[RequestAppropriateFriendChallenge] - No Appropriate Friend challenge chosen");
	return NULL;
}

bool CChallengeManager::HaveExceededLimitForAvailableFriendChallenges() const
{
		// 2 rules
		
		// a) if already have 2 friend challenges on card, don't hand out another
		// b) ONLY hand out a max of ONE NEW friend challenge per match (limits 'removeChallenge' calls which trigger blaze db write)
		int count = 0; 
		const TChallengeArray& challengeContainer = m_playerChallengeCard.GetChallengeArray(eCT_Social)->m_array; 
		TChallengeArray::const_iterator endIter   = challengeContainer.end(); 
		TChallengeArray::const_iterator beginIter = challengeContainer.begin(); 
		for(TChallengeArray::const_iterator iter = beginIter; iter != endIter; ++iter)
		{
			const CChallenge* pChallenge = *iter; 
			if(pChallenge)
			{
				if(IsFriendChallenge(*pChallenge))
				{
					if(!pChallenge->IsComplete() && !pChallenge->IsFailed())
					{
						++count; 
					}

					if(pChallenge->IsNew()) // current matches remaining till expiry == initial match allowance
					{
						// No more allowed right now
						CHALLENGE_DEBUG_SELECTION_INFO("[HaveExceededLimitForAvailableFriendChallenges] - we have already assigned a new friend challenge - no more till next match");
						return true; 
					}
				}
			}
		}

		const int maxFriendChallengesOnCardAtOneTime = 2; 
		if(count >= maxFriendChallengesOnCardAtOneTime)
		{
			// No more right now
			CHALLENGE_DEBUG_SELECTION_INFO("[HaveExceededLimitForAvailableFriendChallenges] - already have 2 friend challenges on card.. no more can be handed out - always want 1 personal");
			return true; 
		}

		CHALLENGE_DEBUG_SELECTION_INFO("[HaveExceededLimitForAvailableFriendChallenges] - Limit for friend challenges NOT exceeded");
		return false; 
}

void CChallengeManager::RemoveObsoleteChallengesFromFriendInbox()
{
	// Need to grab player name from friend info
	CGameFriendsMgr *pGameFriendsMgr    = g_pGame->GetGameFriendsMgr();
	if (pGameFriendsMgr)
	{
		SGameFriendsList &friendsList    = pGameFriendsMgr->GetFriendsList();

		// Find first new friend challenge candidate
		for(int i = 0; i < static_cast<int>(m_pendingFriendChallengeInbox.size()); ++i )
		{
			SChallengeInfo& candidate = m_pendingFriendChallengeInbox[i]; 

			SGameFriendData* pFriendData = friendsList.GetFriendDataByCryUser(candidate.m_senderUID);
			if(!pFriendData)
			{
				RemoveMyFriendChallengeFromServer(candidate.m_serverUID);
				m_pendingFriendChallengeInbox.removeAt(i); 
				--i;
			}
		}
	}
}

void CChallengeManager::ConfigureChallengeFromInfo( CChallenge& challenge, const SChallengeInfo& challengeInfo ) const
{
	challenge.m_target			= challengeInfo.m_target;
	challenge.m_senderUID		= challengeInfo.m_senderUID; 
	challenge.m_numCompletions	= challengeInfo.m_numCompletions;

	// Need to grab player name from friend info
	CGameFriendsMgr *pGameFriendsMgr    = g_pGame->GetGameFriendsMgr();
	if (pGameFriendsMgr)
	{
		SGameFriendsList &friendsList    = pGameFriendsMgr->GetFriendsList();
		SGameFriendData* pFriendData = friendsList.GetFriendDataByCryUser(challengeInfo.m_senderUID);
		if(pFriendData)
		{
			challenge.m_issuedByPlayerName.Format("%s",pFriendData->m_name.c_str()); 
		}
		else
		{
			CHALLENGE_DEBUG_SELECTION_INFO("[ConfigureChallengeFromInfo] - ChallengeInfo %s conversion to challenge aborted as sender no longer exists in friends", CHUDUtils::LocalizeString(challenge.m_name.c_str()));
			challenge.m_issuedByPlayerName = "Removed friend";
		}
	}


	CHALLENGE_DEBUG_SELECTION_INFO("[ConfigureChallengeFromInfo] - Challenge %s configured from info <target:%d> <sender:%s> <NumCompletions:%d>", CHUDUtils::LocalizeString(challenge.m_name.c_str()), challenge.m_target, challenge.m_senderUID.get()->GetGUIDAsString().c_str(), challenge.m_numCompletions);
	
}

bool CChallengeManager::HaveActiveChallengeFromSameSender( const Challenge::EType type, const SChallengeInfo& candidate ) const
{
	const SSelectableArray* pArray = m_playerChallengeCard.GetChallengeArray(type); 
	if(pArray && !pArray->m_array.empty())
	{
		const TChallengeArray& challArray = pArray->m_array; 
		TChallengeArray::const_iterator endIter = challArray.end(); 
		for(TChallengeArray::const_iterator iter = challArray.begin(); iter != endIter; ++iter)
		{
			const CChallenge* pCurrChallenge = *iter; 
			if(pCurrChallenge && pCurrChallenge->m_senderUID == candidate.m_senderUID)
			{
				return true;
			}
		}
	}
	return false; 
}

CChallenge* CChallengeManager::SelectChallengeFromWorthy( const TChallengeArray& worthyChallengeContainer ) const
{
	if(!worthyChallengeContainer.empty())
	{
		CChallenge* pChosen = NULL; 

		// Setup temp random number deck
		const static int seed =  (int)(gEnv->pTimer->GetFrameStartTime(ITimer::ETIMER_UI).GetValue()); // Arbitrary seed for now
		CRandomNumberDeck worthyChallengeDeck; 
		worthyChallengeDeck.Init(seed, worthyChallengeContainer.size()-1);

		// *Attempt* to select worthy challenge that doesn't match existing category... if we absolutely *must* select a duplicate category though, we will favour that over returning nothing. 
		int numAttemptsRemaining = worthyChallengeContainer.size(); 
		while(!pChosen && numAttemptsRemaining)
		{
			CChallenge* pCandidate = worthyChallengeContainer[worthyChallengeDeck.DealNext()]; 
			--numAttemptsRemaining;
			if(!IsChallengeSubCategoryOversaturated(*pCandidate))
			{
				pChosen = pCandidate; 
				CHALLENGE_DEBUG_SELECTION_INFO("[SelectChallengeFromWorthy] - Selected <%s> as sub category<%d - %s> not oversaturated", CHUDUtils::LocalizeString(pCandidate->m_name.c_str()), pCandidate->m_subCategory, pCandidate->m_subCategoryName.c_str() );
			}
			else
			{
				if(numAttemptsRemaining > 0)
				{
					CHALLENGE_DEBUG_SELECTION_INFO("[SelectChallengeFromWorthy] - Rejected <%s> as sub category<%d - %s> oversaturated", CHUDUtils::LocalizeString(pCandidate->m_name.c_str()), pCandidate->m_subCategory, pCandidate->m_subCategoryName.c_str() );
				}
				else
				{
					CHALLENGE_DEBUG_SELECTION_INFO("[SelectChallengeFromWorthy] - Rejected <%s> BUT no more attempts remaining - sub category <%d - %s> oversaturation no longer a priority - selecting at random from worthy", CHUDUtils::LocalizeString(pCandidate->m_name.c_str()), pCandidate->m_subCategory, pCandidate->m_subCategoryName.c_str() );
					pChosen = worthyChallengeContainer[cry_rand() % worthyChallengeContainer.size()]; 
					CHALLENGE_DEBUG_SELECTION_INFO("[SelectChallengeFromWorthy] - Selected <%s> at RANDOM from worthy subset ( sub categories oversaturated for all worthy challenges )", CHUDUtils::LocalizeString(pChosen->m_name.c_str()));
				}
			}
		}
		
		return pChosen; 

	}
	return NULL; 
}

// Ultimately we will pass in some object that represents the 'recent' stats of the player over the last N matches (or most likely allow access to such stats from CPersistentStats interface)
void CChallengeManager::DetermineWorthyChallenges(TChallengeContainer& sourceChallengeContainer, TChallengeArray& worthyChallengeContainer, const TChallengeArray* pForbiddenChallenges ) 
{
	enum EWorthyStateState
	{
		eWSS_None,
		eWSS_Mediocre,
		eWSS_Worthy
	};
	
	EWorthyStateState eBestWorthyState = eWSS_None;

	// For each challenge in our array of source challenges, test the player's corresponding stat against the challenges worthy threshold
	TChallengeContainer::iterator  endIter = sourceChallengeContainer.end(); 
	for(TChallengeContainer::iterator iter = sourceChallengeContainer.begin(); iter != endIter; ++iter)
	{
		// If the players stat exceeds the threshold this challenge is interesting enough, and is considered worthy, if not, bin it and move on. 
		const CChallenge& challenge = *iter;

#ifndef _RELEASE
		CryFixedStringT<32> challengeTypeString = CHUDUtils::LocalizeString(GetNameFromChallengeType(challenge.GetType()));
		CryFixedStringT<64> challengeNameString = CHUDUtils::LocalizeString(challenge.m_name.c_str());
#endif//#ifndef _RELEASE
		// If this challenge is forbidden.. go no further
		if(IsChallengeForbidden(&challenge,pForbiddenChallenges,challenge.GetType()))
		{
			CHALLENGE_DEBUG_SELECTION_INFO("[DetermineWorthyChallenges] - %s Challenge %s UNWORTHY [FORBIDDEN]", challengeTypeString.c_str(), challengeNameString.c_str());
			continue; 
		}

		// If this challenge has unlock requirements that are not met.. select again
		if (!IsChallengeLocked(&challenge))
		{
			// Grab the player's recent stat (Ultimately from telem server - stat averaged over last N Games) - for now something primitive as placeholder.  
			const int correspondingPlayerStatValue = GetRecentPlayerStatValue(&challenge);

			const float kWorthiness = challenge.GetWorthiness(correspondingPlayerStatValue);

			if(kWorthiness >= 1.0f)
			{
				//We've now found a 'properly' worthy stat, so we'll erase the mediocre ones we were looking at before.
				if(eBestWorthyState == eWSS_Mediocre)
					worthyChallengeContainer.clear();

				CHALLENGE_DEBUG_SELECTION_INFO("[DetermineWorthyChallenges] - %s Challenge %s  WORTHY :) [actual:%d / req:%d]",  challengeTypeString.c_str(), challengeNameString.c_str(), correspondingPlayerStatValue,challenge.m_worthyThreshold );
				worthyChallengeContainer.push_back(&(*iter));
				eBestWorthyState = eWSS_Worthy;
			}
			else
			{
				// This challenge does not meet worthy requirements based on player's last 5 match average for this stat. However, to prevent challenge selection becoming repetitive
				// we always give a small 'wild card' chance that a non-worthy challenge can still be handed out, with its target set to min worthy challenge
				const float fWildCardRoll = cry_frand(); 
				if(challenge.GetType() == eCT_Social && 
					 fWildCardRoll <= g_challengeSystemSocialWildCardChance)
				{
					CHALLENGE_DEBUG_SELECTION_INFO("[DetermineWorthyChallenges] - %s Challenge %s WORTHY ( WILD CARD - WAS UNWORTHY) :( [actual:%d / req:%d]. [Roll %.3f, required %.3f]",  challengeTypeString.c_str(), challengeNameString.c_str(), correspondingPlayerStatValue,challenge.m_worthyThreshold, fWildCardRoll, g_challengeSystemSocialWildCardChance);
					worthyChallengeContainer.push_back(&(*iter)); 
				}
#ifndef _RELEASE
				else 
				{
					CHALLENGE_DEBUG_SELECTION_INFO("[DetermineWorthyChallenges] - %s Challenge %s  UNWORTHY :( [actual:%d / req:%d] [Roll %.3f, required %.3f]",  challengeTypeString.c_str(), challengeNameString.c_str(), correspondingPlayerStatValue,challenge.m_worthyThreshold, fWildCardRoll, g_challengeSystemSocialWildCardChance);
				}
#endif // _RELEASE

				if(challenge.GetType() == eCT_Lobby && eBestWorthyState != eWSS_Worthy && kWorthiness > 0.0f)
				{
					worthyChallengeContainer.push_back(&(*iter));
					eBestWorthyState = eWSS_Mediocre;
				}			
			}

		}
#ifndef _RELEASE
		else
		{
			CHALLENGE_DEBUG_SELECTION_INFO("[DetermineWorthyChallenges] - %s Challenge <%s> UNWORTHY as it is NOT UNLOCKED", challengeTypeString.c_str(), challengeNameString.c_str());
		}
#endif // #ifndef _RELEASE
	}
}

// Grab the player's recent stat 
int CChallengeManager::GetRecentPlayerStatValue(const CChallenge* pChallenge)
{
	int recentStat = 0; 
	if(pChallenge)
	{
		if(pChallenge->GetType() == eCT_Lobby)
		{
			// return the stat delta the player achieved for this challenge during the most recent match
			recentStat = pChallenge->GetProgress(false);
		}
		else if(pChallenge->GetType() == eCT_Social && !IsFriendChallenge(*pChallenge))
		{
			// We want the AVERAGE stat for these challenges
			recentStat = CalculateAverageStat(*pChallenge);
		}
	}

	// For social challenges we should ultimately grab the avg stat over last X games- Min worthy threshold will always kick in for now for social challenges till that logic implemented as we force return 0.
	return recentStat; 
}

int CChallengeManager::CalculateAverageStat( const CChallenge& challenge )
{
	// We want to know the average stat this player achieved over the last N (NUM_GAMES_TO_AVG_STAT_OVER) games
	int avgStat = 0; 

	if(!m_pPersistantStats)
	{
		return avgStat; 
	}

	// 1) Calculate the total for this stat over the last 5 games! (NOTE:I'd expect deltas not absolute stats!)
	int total = 0; 
	int numAvailableGameHistories = 0; 
	for(int i = 0; i < NUM_GAMES_TO_AVG_STAT_OVER; ++i)
	{
		// we can stop here
		const SSessionStats* pPrevGameSessionStats = m_pPersistantStats->GetPreviousGameSessionStatsForClient(i); 
		if(pPrevGameSessionStats)
		{
			const int currStat = challenge.GetCurrentStat(*pPrevGameSessionStats);
			total += currStat; 
			++numAvailableGameHistories;
		}
		else
		{
			break; 
		}
	}

	if(numAvailableGameHistories)
	{
		// 2) divide total by min(NUM RESULTS OBTAINED, NUM_GAMES_TO_AVG_STAT_OVER) to get average. 
		const float fAvgStat = static_cast<float>(total) / static_cast<float>(numAvailableGameHistories); 

		// ROUND UP 
		avgStat = static_cast<int>(fAvgStat + 0.5f); 
	}
	
	return avgStat; 
}

void CChallengeManager::NotifyChallengeCompleted( CChallenge* pChallenge )
{
	CRY_ASSERT(pChallenge); 

	if(m_bHaveLocalPlayer && !pChallenge->HasFinishEventBeenProcessed())
	{
		// Give a notification of completion. Then hold the challenge in this state (don't replace till we have shown the post match challenge awards)
		
		// For now... notify
		CryFixedStringT<32> target;
		const char *pDescription	  = pChallenge->m_descriptionMsg.c_str();
		const char *pDescriptionParam = target.Format("%d", pChallenge->m_target);

		CHALLENGE_DEBUG_INFO("[NotifyChallengeCompleted] - [%s challenge] - base xp multiplier value of %u %s", s_challengeTypeNames[pChallenge->GetType()], pChallenge->m_xpMultiplier, pChallenge->GetType() == eCT_Squad ? "Splitting between all members, xp mult of 1 will be used when rewarding" : "-");

		// when giving out xp, squad xp is *SPLIT BETWEEN ALL MEMBERS*
		uint8 xpMultiplier = pChallenge->m_xpMultiplier;
		if(pChallenge->GetType() == Challenge::eCT_Squad)
		{
			xpMultiplier = 1;  
		}

		bool isLobby = pChallenge->m_challengeType == eCT_Lobby;

		CryFixedStringT<32> challengeName = (isLobby)? pChallenge->m_issuedByPlayerName.c_str(): CHUDUtils::LocalizeString(pChallenge->m_name.c_str());

		Rewards(xpMultiplier, &pChallenge->m_rewards, true,  GetNameFromChallengeType(pChallenge->GetType()),
			challengeName.c_str(), pDescription, pDescriptionParam);

		NotifyNYFeedChallengeCompleted(pChallenge, *SelectArrayByType(pChallenge->GetType()));

		// If this was a friend challenge need to inform server it has been completed (server may want to generate rechallenge)
		if(IsFriendChallenge(*pChallenge))
		{
			FlagPotentialRechallenge(pChallenge); 
		}
		// If they completed a social challenge we could promote this TO a friend challenge
		else if(pChallenge->m_challengeType == Challenge::eCT_Social)
		{
			FlagSocialChallengeForPromotion(pChallenge); 
		}

		// If squad challenge, now would be a good point to increment num completions
		if(pChallenge->m_challengeType == eCT_Squad)
		{
			++(pChallenge->m_numCompletions);

			// Also setup new challenge completion tier (for next game)
			pChallenge->m_currentProgressionTier.m_prevTarget = pChallenge->m_target; 
			SetupSquadChallengeProgressionTier(*pChallenge); 
		}

		if(m_pPersistantStats)
		{
			m_pPersistantStats->IncrementStatsForActor( g_pGame->GetClientActorId(), EIPS_ChallengesCompleted );
			if(m_pPersistantStats->GetStat(EIPS_ChallengesCompleted) >= s_wouldYouKindlyChallengesToComplete)
			{
				g_pGame->GetGameAchievements()->GiveAchievement(eC3A_MP_Would_You_Kindly);
			}

			switch(pChallenge->GetType())
			{
			case eCT_Social:
				{
					int user = g_pGame->GetExclusiveControllerDeviceIndex();
					CryUserID localUserId = gEnv->pLobby->GetLobbyService()->GetUserID(user);
					const bool bWasFriendChallenge = pChallenge->m_senderUID != localUserId;

					if(bWasFriendChallenge)
					{
						m_pPersistantStats->IncrementStatsForActor( g_pGame->GetClientActorId(), EIPS_ChallengesCompleteFriend );
					}
					else
					{
						m_pPersistantStats->IncrementStatsForActor( g_pGame->GetClientActorId(), EIPS_ChallengesCompletePersonal );
					}
				}
				break;
			case eCT_Chance:
				m_pPersistantStats->IncrementStatsForActor( g_pGame->GetClientActorId(), EIPS_ChallengesCompleteCrynet );
				break;
			case eCT_Squad:
				m_pPersistantStats->IncrementStatsForActor( g_pGame->GetClientActorId(), EIPS_ChallengesCompleteSquad );
				break;
			case eCT_Lobby:
				m_pPersistantStats->IncrementStatsForActor( g_pGame->GetClientActorId(), EIPS_ChallengesCompleteLobby );
				break;
			}
		}

		// And make sure we don't do this again
		pChallenge->m_bFinishEventProcessed = true; 
	}

#if USE_BLAZE
	//Create Challenge Telem Event
	if( ICrysis3Lobby* pC3Lobby = gEnv->pLobby->GetLobbyService( gEnv->pLobby->GetLobbyServiceType() )->GetCrysis3Lobby() )
	{
		if( ICrysis3PartnerTelemetry* pTelemetry = pC3Lobby->GetPartnerTelemetry() )
		{
			CPlayerChallengeCard& challengeCard = GetPlayerChallengeCard(); 

			const SSelectableArray* challengeCat = challengeCard.GetChallengeArray( pChallenge->GetType() );
			const TChallengeArray& catVec = challengeCat->m_array;

			int slot = 0;
			int nChallenges = catVec.size();
			for( int iChallenge = 0; iChallenge < nChallenges; iChallenge++ )
			{
				if( catVec[ iChallenge ]->m_uniqueCRC == pChallenge->m_uniqueCRC )
				{
					slot = iChallenge+1;
					break;
				}
			}

			const char* typeName = Challenge::GetChallengeTypeName( pChallenge->GetType() );

			pTelemetry->ChallengeEvent( true, pChallenge->m_uniqueCRC, typeName, slot, pChallenge->GetTarget(), IsFriendChallenge(*pChallenge), pChallenge->m_initialMatchAllowance, pChallenge->m_initialMatchAllowance - pChallenge->m_numMatchesRemainingTillFailure + 1 );
		}
	}
#endif //USE_BLAZE
}

void CChallengeManager::SetupSquadChallengeProgressionTier(CChallenge& challenge) const
{
	SChallengeProgressionTier& tier = challenge.m_currentProgressionTier;

	if(!challenge.IsComplete())
	{
		if(!m_squadChallengeProgressionTiers.empty())
		{
			tier.minTimeRemainingToQualify = 0.0f;
			tier.targetTierMultiplier			 = 1.0f; 
			CHALLENGE_DEBUG_SELECTION_INFO("[SetupSquadChallengeProgressionTier] - Challenge <%s> - INITIAL SETUP - Setting DEFAULT Tier values [minTimeAllowed <%.3f> - TargetMultiplier <%.3f> ] ", CHUDUtils::LocalizeString(challenge.GetName()), tier.minTimeRemainingToQualify, tier.targetTierMultiplier);
		}
	}
	else
	{
		const uint8 matchesTakenToComplete = challenge.m_numMatchesRemainingTillFailure == 0 ? challenge.m_initialMatchAllowance : challenge.m_initialMatchAllowance - challenge.m_numMatchesRemainingTillFailure; 
		const float percentageTimeTakenToComplete = static_cast<float>(matchesTakenToComplete) / static_cast<float>(challenge.m_initialMatchAllowance);

		CHALLENGE_DEBUG_SELECTION_INFO("[SetupSquadChallengeProgressionTier] - Challenge <%s> - MatchesTaken[ %u / %u ] - percentage [%.3f] ", CHUDUtils::LocalizeString(challenge.GetName()), matchesTakenToComplete, challenge.m_initialMatchAllowance, percentageTimeTakenToComplete );

		for(uint i = 0; i < m_squadChallengeProgressionTiers.size(); ++i)
		{
			const SChallengeProgressionTier& selectedTier = m_squadChallengeProgressionTiers[i]; 
			if(percentageTimeTakenToComplete <= selectedTier.minTimeRemainingToQualify)
			{
				tier.minTimeRemainingToQualify = selectedTier.minTimeRemainingToQualify;
				tier.targetTierMultiplier			 = selectedTier.targetTierMultiplier; 
				CHALLENGE_DEBUG_SELECTION_INFO("[SetupSquadChallengeProgressionTier] - Challenge <%s> - SelectedTier[%u - minTimeAllowed <%.3f> - TargetMultiplier <%.3f> ] ", CHUDUtils::LocalizeString(challenge.GetName()), i, m_squadChallengeProgressionTiers[i].minTimeRemainingToQualify, m_squadChallengeProgressionTiers[i].targetTierMultiplier);
				break;
			}
		}	
	}
}

void CChallengeManager::FlagSocialChallengeForPromotion( const CChallenge* pChallenge )
{
#ifndef _RELEASE
	CryFixedStringT<32> tempStr;
	tempStr.Format("%d", pChallenge->m_target);
#endif //#ifndef _RELEASE

	CHALLENGE_DEBUG_INFO("[FlagSocialChallengeForPromotion] - queuing challenge <desc:%s> to promote to friend challenge", CHUDUtils::LocalizeString(pChallenge->GetDescriptionMsg(),tempStr));
	// Add to list of challenges we can create re-challenges for on match end
	CRY_ASSERT(m_flaggedPromoteToFriendChallenges.size() < s_maxQueuedPromoteChallenges); 
	m_flaggedPromoteToFriendChallenges.push_back(pChallenge); 
}

void CChallengeManager::NotifyChallengeFailed( CChallenge* pChallenge )
{
	// Only have something to do with friend challenges for now
	if(IsFriendChallenge(*pChallenge))
	{
		// Remove from local 
		RemoveFriendChallengeFromInbox(pChallenge); 
	}

#if USE_BLAZE
	//Create Challenge Telem Event
	if( ICrysis3Lobby* pC3Lobby = gEnv->pLobby->GetLobbyService( gEnv->pLobby->GetLobbyServiceType() )->GetCrysis3Lobby() )
	{
		if( ICrysis3PartnerTelemetry* pTelemetry = pC3Lobby->GetPartnerTelemetry() )
		{
			CPlayerChallengeCard& challengeCard = GetPlayerChallengeCard(); 

			const SSelectableArray* challengeCat = challengeCard.GetChallengeArray( pChallenge->GetType() );
			const TChallengeArray& catVec = challengeCat->m_array;

			bool selected = false;
			int slot = 0;
			int nChallenges = catVec.size();
			for( int iChallenge = 0; iChallenge < nChallenges; iChallenge++ )
			{
				if( catVec[ iChallenge ]->m_uniqueCRC == pChallenge->m_uniqueCRC )
				{
					slot = iChallenge+1;
					if( iChallenge == challengeCat->m_selectedIndex )
					{
						selected = true;
					}
					break;
				}
			}

			if( selected )
			{
				//only count expired challenges which were selected as failed.
				const char* typeName = Challenge::GetChallengeTypeName( pChallenge->GetType() );
						
				pTelemetry->ChallengeEvent( false, pChallenge->m_uniqueCRC, typeName, slot, pChallenge->GetTarget(), IsFriendChallenge(*pChallenge), pChallenge->m_initialMatchAllowance, pChallenge->m_initialMatchAllowance - pChallenge->m_numMatchesRemainingTillFailure );	
			}
		}
	}
#endif //USE_BLAZE
}

void CChallengeManager::RemoveFriendChallengeFromInbox(const CChallenge* pChallenge)
{
	CHALLENGE_DEBUG_SELECTION_INFO("CChallengeManager[RemoveFriendChallengeFromInbox] - Handling removed friend challenge");

	// remove from pending 
	if(pChallenge && !m_pendingFriendChallengeInbox.empty())
	{
		// Check for dupes (no need to add dupes)
		int size = static_cast<int>(m_pendingFriendChallengeInbox.size()); 
		for(int i = 0; i < size; ++i)
		{
			SChallengeInfo& currChallenge = m_pendingFriendChallengeInbox[i];

			// Only check relevant members to check if considered 'duplicate'
			if( currChallenge.m_challenge_id	== pChallenge->m_uniqueCRC &&  // challenges in inbox store a CRC as their ID
					currChallenge.m_senderUID		== pChallenge->m_senderUID &&
					currChallenge.m_target			== pChallenge->m_target &&
					currChallenge.m_numCompletions  == pChallenge->m_numCompletions )
			{
				CHALLENGE_DEBUG_SELECTION_INFO("CChallengeManager[RemoveFriendChallengeFromInbox] - Removing challenge %s from pending challenges", CHUDUtils::LocalizeString(pChallenge->GetName()));
				m_pendingFriendChallengeInbox.removeAt(i);
				break; 
			}
		}
	}

}

void CChallengeManager::NotifyNYFeedChallengeCompleted(const CChallenge* pChallenge, const TChallengeContainer& container ) const
{
	// Also tell the NYFeed manager about this (cache this system as member if used frequently)
	CNYFeedMgr* pNYFeed = g_pGame->GetNYFeedMgr();
	if(pNYFeed)
	{
		CryFixedStringT<32> target;
		const char *pDescription	  = pChallenge->m_descriptionMsg.c_str();
		const char *pDescriptionParam = target.Format("%d", pChallenge->m_target);

		int challengeIndex = CalculateChallengeIndex(pChallenge, container); 
		if( challengeIndex >= 0 )
		{
			// Setup feed item request (string Id @ params required to localize)
			SRequestedFeedItem item; 
			item.SetType(eItemType_Accomplishment); 
			item.SetStringId(pDescription);			// e.g "@sa_feline_kills" - "Get %1 feline kills" (ultimately will be "completed get %1 feline kills challenge" or the like)
			item.AddStringParam(pDescriptionParam); // e.g. Get "10" feline kills

			FeedUserData::WriteFeedItemDogtagData( item );

			int itemSubtype;
			if( pChallenge->GetType() == Challenge::eCT_Social && ( ! Challenge::IsFriendChallenge( *pChallenge ) ) )
			{
				itemSubtype = eAS_WorthyStat;
			}
			else
			{
				itemSubtype = eAS_Challenge;
			}

			item.pUserDatas[ eUDIndex_Icon ] = FEED_ICONS_CHALLENGE_ID;

			item.pUserDatas[ eUDIndex_Accomplishment_Subtype ] = itemSubtype;
			item.pUserDatas[ eUDIndex_Challenge_ID ] = pChallenge->m_uniqueCRC;
			item.pUserDatas[ eUDIndex_Challenge_Val ] = pChallenge->m_target;
			item.pUserDatas[ eUDIndex_Challenge_XP ] = Challenge::GetXPReward( pChallenge );
		
			item.numUserDatas = eUDIndex_Challenge_Max; 

			// Send 
			pNYFeed->AddFeedItem(item);

#ifndef _RELEASE
			CryFixedStringT<64> descriptionString = CHUDUtils::LocalizeString(pDescription,pDescriptionParam); 
			CHALLENGE_DEBUG_INFO("[NotifyNYFeedChallengeCompleted] - accomplishment sent to NYFEED [AccomplishmentIDX<%d>, briefdesc<%s>, fulldesc<%s>, UD1<%d>, UD2<%d>]", challengeIndex, GetNameFromChallengeType(pChallenge->GetType()), descriptionString.c_str(), static_cast<int>(pChallenge->GetType()), pChallenge->GetTarget()); 
#endif // #ifndef _RELEASE
		}
#ifndef _RELEASE
		else
		{
			CryFixedStringT<64> challengeNameString = CHUDUtils::LocalizeString(pChallenge->m_name.c_str());
			CHALLENGE_DEBUG_INFO("[NotifyNYFeedChallengeCompleted] - Could not send data to NYFeed, INVALID CHALLENGE INDEX"); 
		}
#endif //#ifndef _RELEASE

	}
}

CPlayerChallengeCard& CChallengeManager::GetPlayerChallengeCard()
{
	return m_playerChallengeCard; 
}


const CChallenge* CChallengeManager::GetChallengeFromIndex(const Challenge::EType type, const int challengeIndex)
{
	TChallengeContainer *pArray = SelectArrayByType(type);
	if (pArray && challengeIndex>=0 && challengeIndex<(int)pArray->size())
	{
		return &(pArray->at(challengeIndex));
	}
	return NULL;
}

// PC Prematch game's start a bit later if they're waiting for players
void CChallengeManager::NotifyMatchActuallyStarted()
{
	if(!m_bEnabled)
	{
		return; 
	}

	CHALLENGE_DEBUG_INFO("[NotifyMatchActuallyStarted] - reset all challenge progress");

	m_playerChallengeCard.ResetAllChallengeProgress(false); 
	ResetStartingStatValues(eCT_Lobby);
}

void CChallengeManager::ResetStartingStatValues(Challenge::EType challengeType)
{
	CChallengeManager::TChallengeContainer* pChallengeContainer = SelectArrayByType(challengeType);
	if(pChallengeContainer)
	{
		TChallengeContainer::iterator endIter   = pChallengeContainer->end(); 
		for(TChallengeContainer::iterator iter = pChallengeContainer->begin(); iter != endIter; ++iter)
		{
			iter->ResetProgress(false); 
		}
	}
}

// Hmm.. it would be nicer if there was a generic event/Message we could listen to rather than having this called directly :(
void CChallengeManager::NotifyNewMatchStarted()
{
	if(!m_bEnabled)
	{
		return; 
	}

	CHALLENGE_DEBUG_INFO("[NotifyNewMatchStarted] - reset all challenge progress");

	m_playerChallengeCard.ResetAllChallengeProgress(false); 
	m_playerChallengeCard.NotifyNewMatchStarted();
	m_gameOverType = EGOT_Unknown;

	// Add as game rules listener
	CGameRules* pGameRules = g_pGame->GetGameRules();
	if(pGameRules)
	{
		pGameRules->AddGameRulesListener(this);
	}

	// Just to make sure we have cleared any flagged challenges 
	m_flaggedRechallenges.clear(); 
	m_flaggedPromoteToFriendChallenges.clear(); 

	ResetStartingStatValues(eCT_Lobby);

	// Check if we should *locally* disable squad challenges (but the rest of the squad can still compete)
	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	bool bSquadChallengesEnabled = false;
	if(pGameRules->GetTeamCount() >= 2 &&
		 (pSquadManager && !pSquadManager->IsSquadSplitAcrossTeams()))
	{
		IGameRulesObjectivesModule *pObjectivesModule = pGameRules->GetObjectivesModule();
		if(pObjectivesModule)
		{
			bSquadChallengesEnabled = pObjectivesModule->SquadChallengesEnabled(); 
		}
		else
		{
			// If no objectives module (e.g. team deathmatch) but *is* a team game, assume enabled
			bSquadChallengesEnabled = true;
		}
	}

	if(bSquadChallengesEnabled)
	{
		m_playerChallengeCard.SetCategoryEnabled(eCT_Squad,true);
	}
	else
	{
		m_playerChallengeCard.SetCategoryEnabled(eCT_Squad,false);
	}
}

void CChallengeManager::NotifyGameSessionEnded()
{
	if(!m_bEnabled)
	{
		return; 
	}

	++m_numGamesPlayedInThisLobby;
	m_bInPostGame = false; 

	// We can now build SChallengeInfo stucts describing rechallenges / challenge promotions, as we can now gather player's final stat e.g. beat a challenge of 3 frag grenade kills and got 8... so send rechallenge with target of 9 etc
	if(m_bHaveLocalPlayer)
	{
		BuildAnyPendingFriendRechallenges(); 
		BuildAnyPendingChallengePromotions(); 
	}

	// Ensure squad challenges are enabled again no matter what so they can be updated properly for the next match
	m_playerChallengeCard.SetCategoryEnabled(eCT_Squad,true);

	// Reset progress + replace challenges for next round
	CHALLENGE_DEBUG_INFO("[NotifyGameSessionEnded] - About to replace all finished challenges w/new + reset progress");

	// The challenge card should be told the game has ended (in case this was a quit, and post game stage wasn't hit -internally it will handle being called more than once per match)
	CHALLENGE_DEBUG_INFO("[NotifyGameSessionEnded] - Ensuring challenge card knows game session is over, and has decremented challenge lifetime accordingly");
	m_playerChallengeCard.NotifyMatchCompleted(); 

	// At this point we are safe to replace completed/failed challenges with new ones 
	m_playerChallengeCard.ReplaceAllFinishedChallengesWithNew();
	m_playerChallengeCard.ResetAllChallengeProgress(true); 

	// If this was a valid match finish (and not a quit for example) this is probably the point we could assess our stats and see if we have any good friend challenges
	// that we could issue to other players based on the recently completed match. 

	// Add as game rules listener
	CGameRules* pGameRules = g_pGame->GetGameRules();
	if(pGameRules)
	{
		pGameRules->RemoveGameRulesListener(this);
	}
}


void CChallengeManager::BuildAnyPendingFriendRechallenges()
{
	CHALLENGE_DEBUG_INFO("[BuildAnyPendingFriendRechallenges] - Currently have %d friend re-challenges pending in outbox", m_flaggedRechallenges.size());
	TQueuedRechallengeArray::const_iterator endIter = m_flaggedRechallenges.end(); 
	for(TQueuedRechallengeArray::const_iterator iter = m_flaggedRechallenges.begin(); iter != endIter; ++iter)
	{
		const CChallenge* pChallenge = *iter;
		if(pChallenge)
		{
			if(m_pDatabaseWriteLimiter && m_pendingFriendChallengeTasks.size() < s_maxPendingChallenges)
			{
				m_pendingFriendChallengeTasks.push_back(SChallengeInfoScorePair());
				ConfigureExternalChallengeInfoFromChallenge(m_pendingFriendChallengeTasks.back(), *pChallenge); 
				m_pDatabaseWriteLimiter->RegisterWriteInterest(eDBWC_ChallengeManager_AddChallenge, true);
			}
#ifndef _RELEASE
			else
			{
				CHALLENGE_DEBUG_INFO("[BuildAnyPendingFriendRechallenges] - no room in pending friend challenge outbox, discarding rechallenge - may want to increase buffer size");
			}
#endif // #ifndef _RELEASE
		}
	}
	m_flaggedRechallenges.clear(); 
}

void CChallengeManager::ConfigureExternalChallengeInfoFromChallenge( SChallengeInfoScorePair& outInfo, const CChallenge& inChallenge, const bool bSetSenderIdToLocalUserId ) const
{
		outInfo.challengedata.m_serverUID				= 0;	// Setting to 0 fine, shouldn't be needed, server side challenge was removed long ago			
		outInfo.challengedata.m_senderUID				= inChallenge.m_senderUID;		
		outInfo.challengedata.m_target					= inChallenge.m_target;
		outInfo.challengedata.m_numCompletions  = inChallenge.m_numCompletions; 
		outInfo.challengedata.m_subCategory			= inChallenge.m_subCategory; 
		outInfo.achievedScore										= inChallenge.GetProgress(false);

		// When communicating externally we switch from identifying challenges via array index, to identifying via unique CRC based id
		outInfo.challengedata.m_challenge_id		= inChallenge.m_uniqueCRC; 

		if(bSetSenderIdToLocalUserId)
		{
			unsigned int localPlayerControllerDeviceIndex = g_pGame->GetExclusiveControllerDeviceIndex();
			CryUserID localUserId								= gEnv->pLobby->GetLobbyService()->GetUserID(localPlayerControllerDeviceIndex);
			outInfo.challengedata.m_senderUID		= localUserId; 
		}
}

void CChallengeManager::SetEnabled( const bool isEnabled )
{
	m_bEnabled = isEnabled; 
}

//---------------------------------------
#ifndef _RELEASE 
void CChallengeManager::DebugUpdate(const float dt)
{
	if(g_challengeSystemDumpChallengeInfo)
	{
		for(EType i = static_cast<EType>(0); i < eCT_Max; i = static_cast<EType>(i+1))
		{
			DumpAllChallengeData(*SelectArrayByType(i)); 
		}
		g_challengeSystemDumpChallengeInfo = 0; 
	}

	if(g_challengeSystemDebugInfo && g_challengeSystemWatchChallengeCategoryInfo)
	{
		CryFixedStringT<256> tempStr; 
		CryWatch("------Challenge Card Sub Category Info--------");
		for(EType i = static_cast<EType>(0); i < eCT_Max; i = static_cast<EType>(i+1))
		{
			tempStr.clear(); 
			
			CryWatch("Type: %s", Challenge::s_challengeTypeNames[i]);
			const TChallengeArray& challengeContainer = m_playerChallengeCard.GetChallengeArray(i)->m_array; 
			TChallengeArray::const_iterator endIter   = challengeContainer.end(); 
			TChallengeArray::const_iterator beginIter = challengeContainer.begin(); 
			for(TChallengeArray::const_iterator iter = beginIter; iter != endIter; ++iter)
			{
				if(*iter)
				{
					tempStr.append("[");
					char numBuffer[8];
					itoa((*iter)->m_subCategory,numBuffer, 10);
					tempStr.append(numBuffer);
					tempStr.append(" - ");
					tempStr.append((*iter)->m_subCategoryName);
					tempStr.append("] ");
				}
				else
				{
					tempStr.append("[ NULL ] "); 
				}
			}

			CryWatch(tempStr.c_str()); 

			// Output sub category counts + limits
			TSubCategoryList::const_iterator categoryEndIter	 = m_subCategoryNameList.end(); 
			TSubCategoryList::const_iterator categoryBeginIter = m_subCategoryNameList.begin(); 
			for(TSubCategoryList::const_iterator categoryIter = categoryBeginIter; categoryIter != categoryEndIter; ++categoryIter)
			{
				const int index = static_cast<int>(categoryIter-categoryBeginIter); 
				int present = GetCountOfSubCategoryInContainer(index, challengeContainer, true);
				int desired = m_desiredSubCategoryLimits[index];
				CryWatch(" Subcategory [ %d - %s ] - PRESENT/DESIRED [ %u / %u ] %s", index, categoryIter->c_str(), present, desired, (present > desired) ? " - EXCEEDED DESIRED " : " "); 
			}
			CryWatch("----------------------------------------------");
			CryWatch("");			
		}
	}

	if(g_challengeSystemDebugInfo && g_challengeSystemWatchChosenLobbyChallenge)
	{
		CryWatch("NumGamesPlayedInThisLobby <%u>", m_numGamesPlayedInThisLobby); 
		if(m_pChosenLobbyChallenge)
		{
			CryWatch("Pending Lobby Challenge <%s> <issuer: %s>",m_pChosenLobbyChallenge->m_name.c_str() ? CHUDUtils::LocalizeString(m_pChosenLobbyChallenge->m_name.c_str()): "NULL", m_pChosenLobbyChallenge->m_issuedByPlayerName.c_str() ? m_pChosenLobbyChallenge->m_issuedByPlayerName.c_str(): "Unknown Player" );
		}
		else
		{
			CryWatch("Pending Lobby Challenge <NULL>");
		}
	}

	if(g_challengeSystemAddDummyPendingFriendChallenge && g_pGame->GetGameLobby())
	{
		unsigned int localPlayerControllerDeviceIndex = g_pGame->GetExclusiveControllerDeviceIndex();
		CryUserID localUserId = gEnv->pLobby->GetLobbyService()->GetUserID(localPlayerControllerDeviceIndex);

		SChallengeInfo dummyChallengeInfo; 
		dummyChallengeInfo.m_challenge_id	= 1;
		dummyChallengeInfo.m_senderUID		= localUserId; // dummy data for now (pretend sending to self :) )		
		dummyChallengeInfo.m_target			= 5;		
		dummyChallengeInfo.m_numCompletions = 0;
		
		SChallengeInfo dummyChallengeInfo2  = dummyChallengeInfo; 

		NotifyNewChallengeReceived(dummyChallengeInfo);
		NotifyNewChallengeReceived(dummyChallengeInfo2);
		g_challengeSystemAddDummyPendingFriendChallenge = 0; 
	}	
}		
#endif //#ifndef _RELEASE

#ifndef _RELEASE
void CChallengeManager::DumpAllChallengeData(const TChallengeContainer& challengeContainer) const
{
	TChallengeContainer::const_iterator endIter = challengeContainer.end(); 
	TChallengeContainer::const_iterator beginIter = challengeContainer.begin(); 
	for(TChallengeContainer::const_iterator iter = beginIter; iter != endIter; ++iter)
	{
		CryLog(" ");
		CryLog("---------------------------------------");
		CryLog("------------[Challenge %d]-------------", static_cast<int>(iter - beginIter));
		iter->DumpInfo(); 
	}
}

#endif //#ifndef _RELEASE


void CChallengeManager::RegisterCVars() const
{
	// Register our own cvars

#ifndef _RELEASE

	// Challenge card may also want to register CVars
	m_playerChallengeCard.RegisterCVars(); 

	REGISTER_CVAR(g_challengeSystemDumpChallengeInfo, 0, 0, "Dumps all challenge data to output");
	REGISTER_CVAR(g_challengeSystemDebugInfo, CHALLENGE_DEBUG, 0, "Enable certain debug logging sections in challenge systems");
	REGISTER_CVAR(g_challengeSystemDebugSelectionInfo, CHALLENGE_DEBUG, 0, "Enable certain debug logging sections in challenge systems");
	REGISTER_CVAR(g_challengeSystemForceReturnDummyLobbyChallenge, CHALLENGE_DEBUG, 0, "Forces return of any lobby challenge on lobby challenge request, when in reality none has been selected yet - saves playing a game to generate first lobby challenge - useful for debugging ");
	REGISTER_CVAR(g_challengeSystemWatchChosenLobbyChallenge, CHALLENGE_DEBUG, 0, "Watches currently selected lobby challenge (i.e. pending challenge for next round)");
	REGISTER_CVAR(g_challengeSystemAddDummyPendingFriendChallenge, 0, 0, "Fake a server generated friend challenge being passed into the challenge manager"); 
	REGISTER_CVAR(g_challengeSystemWatchChallengeCategoryInfo,0,0,"Dumps challenge sub category overview");
#endif //#ifndef _RELEASE

	REGISTER_CVAR(g_challengeSystemPromotePersonalToFriendChallenge, 1, 0, "If 1, then a completed 'personal' social challenge will be used as the basis for a friend challenge for a (randomly?) selected friend ");
	REGISTER_CVAR(g_challengeSystemXPRoundToNearest, 50, 0, "if adding random xp quantity, round the random xp awarded to this divide. e.g. nearest 25");			
	REGISTER_CVAR(g_challengeSystemXPApplyRankMultiplierBonus, 0.08f, 0, "is a rank multiplier applied to this xp? if > 0.0f then total xp awarded is * this percentage e.g. 0.3 == 30% additional xp for every rank the player has above 1");
	REGISTER_CVAR(g_challengeSystemPollForChallengesInterval, 60.0f, 0, "how often we should poll for new friend challenges (provided we aren't in game)");
	REGISTER_CVAR(g_challengeSystemReattemptAcquireServerXPOnFail, 0,0,"If the challenge system fails to obtain db defined xp should we attempt to reacquire?");
	REGISTER_CVAR(g_challengeSystemSocialWildCardChance, 0.25f, 0, "The [0.0f, 1.0f] chance that a social challenge that the player does not meet requirements for with their last 5 match average stat, can *still* be added to the pool of worthy candidates");
}



void CChallengeManager::UnregisterCVars() const
{
#ifndef _RELEASE

	// Challenge card may also want to register CVars
	m_playerChallengeCard.UnregisterCVars(); 

	// Unregister our own cvars
	gEnv->pConsole->UnregisterVariable("g_challengeSystemDumpChallengeInfo");
	gEnv->pConsole->UnregisterVariable("g_challengeSystemDebugInfo");
	gEnv->pConsole->UnregisterVariable("g_challengeSystemDebugSelectionInfo");
	gEnv->pConsole->UnregisterVariable("g_challengeSystemForceReturnDummyLobbyChallenge");
	gEnv->pConsole->UnregisterVariable("g_challengeSystemWatchChosenLobbyChallenge"); 
	gEnv->pConsole->UnregisterVariable("g_challengeSystemAddDummyPendingFriendChallenge"); 
	gEnv->pConsole->UnregisterVariable("g_challengeSystemWatchChallengeCategoryInfo"); 
#endif //#ifndef _RELEASE

	gEnv->pConsole->UnregisterVariable("g_challengeSystemXPRoundToNearest");
	gEnv->pConsole->UnregisterVariable("g_challengeSystemXPApplyRankMultiplierBonus");
	gEnv->pConsole->UnregisterVariable("g_challengeSystemPollForChallengesInterval"); 
	gEnv->pConsole->UnregisterVariable("g_challengeSystemReattemptAcquireServerXPOnFail"); 
	gEnv->pConsole->UnregisterVariable("g_challengeSystemPromotePersonalToFriendChallenge"); 
	gEnv->pConsole->UnregisterVariable("g_challengeSystemSocialWildCardChance"); 
}

CChallengeManager::TChallengeContainer* CChallengeManager::SelectArrayByType( const Challenge::EType type )
{
	return const_cast<CChallengeManager::TChallengeContainer*>(static_cast<const CChallengeManager*>(this)->SelectArrayByType(type));
}

const CChallengeManager::TChallengeContainer* CChallengeManager::SelectArrayByType( const Challenge::EType type ) const
{
	switch(type)
	{
	case eCT_Chance:
		return &m_chanceChallenges;
		break;
	case eCT_Social:
		return &m_socialChallenges;
		break;
	case eCT_Lobby:
		return &m_lobbyChallenges;
		break;
	case eCT_Squad:
		return &m_squadChallenges;
		break;
	default:
		CRY_ASSERT_MESSAGE(false, "CChallengeManager::SelectArrayByType < Error - challenge type unknown");
		return NULL;
		break; 
	}
}

void CChallengeManager::GetLocalUserDisplayNameNoClan(CryFixedStringT<DISPLAY_NAME_LENGTH>& nameOut) const
{
	CGameLobby* pGameLobby = g_pGame->GetGameLobby();
	if (pGameLobby)
	{
		const SSessionNames &lobbySessionNames = pGameLobby->GetSessionNames();
		if(!lobbySessionNames.m_sessionNames.empty())
		{
			const SSessionNames::SSessionName& sessionName = lobbySessionNames.m_sessionNames[0]; 
			nameOut = sessionName.m_name;
		}
	}
}

// This is the current placeholder logic for generating lobby challenges. we can easily rip out the contents of this function and update however we see fit. 
// Currently, the winning player in the match, generates a challenge based on one of their worthy stats, and this challenge then gets routed to all other players. 
// This could be updated to be anything else e.g. server picks a particular stat e.g. num headshots, polls all other clients for their stat, and then generates challenge
// based on the highest instance across all players. 
void CChallengeManager::PostGameStageEntered()
{
	m_bInPostGame = true; 
	
	const CActor* pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
	const bool isSpectator = pActor ? pActor->GetSpectatorState() == CActor::eASS_SpectatorMode : false;

	if(isSpectator)
	{
		return;
	}

	//Force an update to complete after the end-of-match values have appeared.
	//Set 'ingame' to try to allow the challenges to complete properly
	
	CPersistantStats *pStats = CPersistantStats::GetInstance();
	bool bWasInGame = pStats->IsInGame();
	pStats->SetInGame(true);

	m_playerChallengeCard.Update(0.1f);

	pStats->SetInGame(bWasInGame);

	// The challenge card should be told the game has ended (so it can knows that a non-completed lobby challenge is now failed)
	CHALLENGE_DEBUG_INFO("[PostGameStageEntered] - Notifying challenge card so it can decrement matchCount remaining for all challenges");
	m_playerChallengeCard.NotifyMatchCompleted();

	m_bUIShowChallenges = true; // Automatically pop-up when returning to the lobby

	CHALLENGE_DEBUG_SELECTION_INFO("[Post Game Entered] - Checking to see if we should select next lobby challenge");
	const bool bWasWinner = IsLocalClientWinner();

	// The Winner currently picks the lobby challenge for others based on one of their stats
	if(bWasWinner)
	{
		CHALLENGE_DEBUG_SELECTION_INFO("[Post Game Entered] - WINNER so SELECTING Lobby challenge to send to other players");
		CChallenge* pChosenChallenge = NULL;

		// Try where possible not to hand out duplicates
		const TChallengeArray* pForbiddenChallenges = NULL; 
		const SSelectableArray* pArray = m_playerChallengeCard.GetChallengeArray(eCT_Lobby);
		if(pArray)
		{
			pForbiddenChallenges = &pArray->m_array; 
		}


		pChosenChallenge = GenerateLobbyChallengeFromLocalPlayer(pForbiddenChallenges); 
		if(pChosenChallenge)
		{
			// Need to tell everyone else what the new lobby challenge is! (bounce this off the server if we are not the server ourselves)
			CHALLENGE_DEBUG_SELECTION_INFO("[Post Game Entered] - WINNER so SENDING my lobby challenge to other players");
			int challengeIdx = CalculateChallengeIndex(pChosenChallenge, m_lobbyChallenges);
			CRY_ASSERT_MESSAGE(challengeIdx > -1, "CChallengeManager::PostGameStageEntered() < ERROR - Challenge not found in container - something has broken");
			
			CryFixedStringT<DISPLAY_NAME_LENGTH> displayName = "Unknown Player";
			GetLocalUserDisplayNameNoClan(displayName); 
			
			// Manually call back to self immediately in same way packet will ultimately be processed by all other remote clients
			NotifyLobbyChallengeChosen(challengeIdx, pChosenChallenge->m_target, displayName.c_str());	

			// If not the server, we tell the server so it can bounce the challenge to all other clients
			if(!IsServer())
			{
				ClSendLobbyChallengeDataToServer(pChosenChallenge, static_cast<uint8>(challengeIdx));
			}
		}
#ifndef _RELEASE
		else
		{
			CHALLENGE_DEBUG_SELECTION_INFO("[Post Game Entered] - WINNER but NO WORTHY stats - by design, no lobby challenge issued");
		}
#endif
 	}
#ifndef _RELEASE
	else
	{
		CHALLENGE_DEBUG_SELECTION_INFO("[Post Game Entered] - LOSER so waiting for new lobby challenge to be sent from winning player");
	}
#endif //#ifndef _RELEASE
}

bool CChallengeManager::IsLocalClientWinner() const
{
	if(m_bHaveLocalPlayer)
	{
		// If our local player was the winner, then we should select a lobby challenge based on our stats and tell everyone else.
		CGameRules* pGameRules = g_pGame->GetGameRules();
		if(pGameRules)
		{
			EntityId clientActorId = gEnv->pGame->GetIGameFramework()->GetClientActorId(); 

			// If on the winning team (...in the case of a draw, just go with team 1 for now)
			bool bOnWinningTeam = false;
			if( !pGameRules->IsTeamGame() ||
				m_gameOverType == EGOT_Win || 
				(m_gameOverType == EGOT_Draw && pGameRules->GetTeam(clientActorId))==1)
			{
				bOnWinningTeam = true; 
			}
			CHALLENGE_DEBUG_SELECTION_INFO("[CChallengeManager::IsLocalClientWinner] - <TeamGame: %s > <TeamId: %d> < bOnWinningTeam: %s >", pGameRules->IsTeamGame()? "TRUE":"FALSE", pGameRules->GetTeam(clientActorId), bOnWinningTeam ? "TRUE":"FALSE");
		
			if(bOnWinningTeam)
			{
				int		 myPosition				  = 0; 
				int		 myPoints				  = 0; 
				EntityId myClosestCompetitorId    = 0; 
				int		 myclosestCompetitorScore = 0; 
				GetClientScoreInfo(pGameRules,myPosition,myPoints,myClosestCompetitorId,myclosestCompetitorScore);
				CHALLENGE_DEBUG_SELECTION_INFO("[CChallengeManager::IsLocalClientWinner] - <isServer: %s > < myPosition: %d > < myPoints %d > < closestCompetId %d > < closestCompetPoints %d >", IsServer() ? "TRUE":"FALSE", myPosition, myPoints, myClosestCompetitorId, myclosestCompetitorScore);

				const bool bEligibleToSendLobbyChallenge = myPoints > 0 || LocalClientHasLowestConnectionUID(); // In case where all players have 0 points - then ONLY one person can send out a lobby challenge... for a deterministic solution, the lowest conn uid should suffice
				if(myPosition == 1 && bEligibleToSendLobbyChallenge) 
				{
					CHALLENGE_DEBUG_SELECTION_INFO("[CChallengeManager::IsLocalClientWinner] - <CompetId < clientId: %s>", myClosestCompetitorId < clientActorId ? "TRUE":"FALSE");
					// In a case where the closest competitor has the same number of points, both players will locally think they are in position 1.. ensure ONLY lowest Id will hands out lobby challenge
					if( myPoints == 0 ||
						myclosestCompetitorScore != myPoints ||
						myClosestCompetitorId < clientActorId)
					{
						return true;
					}
				}
			}
		}
	}
	return false; 
}

bool CChallengeManager::LocalClientHasLowestConnectionUID() const
{
	CHALLENGE_DEBUG_SELECTION_INFO("[CChallengeManager::LocalClientHasLowestConnectionUID] - Determining if this player has the lowest connection UID, to see if *we* should generate the lobby challenge");

	const SSessionNames &sessionNames = g_pGame->GetGameLobby()->GetSessionNames();
	unsigned int numPlayers			  = sessionNames.Size();
	CRY_ASSERT(!sessionNames.m_sessionNames.empty()); 

	const SSessionNames::SSessionName &localPlayer = sessionNames.m_sessionNames[0];
	const uint32 localConUid = localPlayer.m_conId.m_uid;

	for (unsigned int i = 1; i < numPlayers; ++i)
	{
		const SSessionNames::SSessionName &player = sessionNames.m_sessionNames[i];
		if(!player.m_isDedicated && player.m_conId.m_uid < localConUid)
		{
			CHALLENGE_DEBUG_SELECTION_INFO("[CChallengeManager::LocalClientHasLowestConnectionUID] - local client does NOT have lowest connection UID %d", localConUid);
			return false; 
		}
	}
		
	CHALLENGE_DEBUG_SELECTION_INFO("[CChallengeManager::LocalClientHasLowestConnectionUID] - local client DOES have lowest connection UID %d", localConUid);
	return true;
}

int CChallengeManager::CalculateChallengeIndex(const CChallenge* pChallenge, const TChallengeContainer& challengeContainer ) const
{
	TChallengeContainer::const_iterator endIter = challengeContainer.end(); 
	for(TChallengeContainer::const_iterator iter = challengeContainer.begin(); iter != endIter; ++iter)
	{
		const CChallenge* pIterChallenge = &(*iter);
		if(pIterChallenge == pChallenge)
		{
			return static_cast<int>(iter - challengeContainer.begin()); 
		}
	}

	CryFatalError("[ChallengeManager:]CalculateChallengeIndex - We shouldn't ever be unable to find a challenge in its container something has gone seriously wrong");
	return 0; 
}

void CChallengeManager::NotifyLobbyChallengeChosen(uint8 lobbychallengeIdx, uint8 challengeTarget, const char* pIssuedByPlayerName)
{
	if(!m_bEnabled)
	{
		return; 
	}

	CHALLENGE_DEBUG_SELECTION_INFO("[NotifyLobbyChallengeChosen] - Have received new lobby challenge details! params Received < From: %s > < ChalIdx: %d > < Target: %d >",pIssuedByPlayerName, lobbychallengeIdx, challengeTarget);

	m_pChosenLobbyChallenge	= &m_lobbyChallenges[lobbychallengeIdx];
	CGameLobby* pLobby		= g_pGame->GetGameLobby();

	if(m_pChosenLobbyChallenge && pLobby)
	{
		m_pChosenLobbyChallenge->m_issuedByPlayerName.Format("%s",pIssuedByPlayerName ? pIssuedByPlayerName : "Unknown Player"); 

		// Configure our lobby challenge 
		m_pChosenLobbyChallenge->m_target = challengeTarget; 
		m_pChosenLobbyChallenge->ResetProgress(true); 

		CHALLENGE_DEBUG_SELECTION_INFO("[NotifyLobbyChallengeChosen] - New lobby challenge initialised and set from <%s>", m_pChosenLobbyChallenge->m_issuedByPlayerName.c_str());

		if(IsServer())
		{
			CGameLobby *pGameLobby = g_pGame->GetGameLobby();
			if(pGameLobby)
			{
				CHALLENGE_DEBUG_SELECTION_INFO("[NotifyLobbyChallengeChosen] - calling OnLobbyChallengeChosen() on game lobby, with INVALID connection id (send to all)");
				pGameLobby->OnLobbyChallengeChosen(-1); // by specifying -1 as the target channel we are indicating we wish the packet to be sent to all remote clients
			}
		}

		return;
	}
	CHALLENGE_DEBUG_SELECTION_INFO("[NotifyLobbyChallengeChosen] - something unexpected happened, the lobby or challenge did not exist");
	return;
}

void CChallengeManager::ClSendLobbyChallengeDataToServer(const CChallenge* pChallenge, uint8 challengeIdx)
{
	CRY_ASSERT(!IsServer()); 
	if(pChallenge)
	{
		CGameLobby *pGameLobby = g_pGame->GetGameLobby();
		if(pGameLobby)
		{
			ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
			if (pLobby)
			{
				ICryMatchMaking *pMatchMaking = pLobby->GetMatchMaking();
				if (pMatchMaking)
				{ 
					SCryMatchMakingConnectionUID hostConnectionUID = pMatchMaking->GetHostConnectionUID(pGameLobby->GetCurrentSessionHandle());
					CHALLENGE_DEBUG_SELECTION_INFO("[ClSendLobbyChallengeDataToServer] - calling OnLobbyChallengeChosen() on game lobby, with HOST connection id <%d>", static_cast<int>(hostConnectionUID.m_uid));
					pGameLobby->OnLobbyChallengeChosen(hostConnectionUID.m_uid); // by specifying invalid connection UID we make the packet get sent to all remote clients
				}
			}

		}
	}
}

CChallenge* CChallengeManager::GenerateLobbyChallengeFromLocalPlayer(const TChallengeArray* pForbiddenChallenges)
{
	CChallenge* pChallenge = NULL; 
	if(!m_lobbyChallenges.empty())
	{
		TChallengeArray worthyChallenges; 
		worthyChallenges.reserve(m_lobbyChallenges.size()); // Only holding pointers so reserving won't be hogging too much. (could have some persistent static/member array if we like) 

		// Determine which of our possible challenges are good fits for the local player
		DetermineWorthyChallenges( m_lobbyChallenges, worthyChallenges, pForbiddenChallenges );

		// Of those challenges that are worthy, select one (this can be random for now)
		if(!worthyChallenges.empty())
		{
			pChallenge = SelectChallengeFromWorthy( worthyChallenges ); 
			if(pChallenge)
			{
				CHALLENGE_DEBUG_SELECTION_INFO("[GenerateLobbyChallenge] - Challenge %s Selected from worthy", CHUDUtils::LocalizeString(pChallenge->m_name.c_str()));
			}
		}

		if(!pChallenge)
		{
			// If no worthy challenge.. for now we will fall back on a random one...
			CHALLENGE_DEBUG_SELECTION_INFO("[GenerateLobbyChallenge] - No Worthy challenges found!! Selecting from all lobby at random");
			pChallenge = SelectChallengeAtRandom(pForbiddenChallenges, eCT_Lobby);
		}

		// Configure challenge stats ready to hand out to the player
		// If a player has played no games... we dont want to hand out challenges like 'get 1 kill' as they are pretty rubbish. At least hand out the 'worthy' value as target
		pChallenge->m_target = max(GetRecentPlayerStatValue(pChallenge)+1, static_cast<int>(pChallenge->m_worthyThreshold));
		CHALLENGE_DEBUG_SELECTION_INFO("[GenerateLobbyChallenge] - Challenge %s target set as %d [actual %d / minWorthy %d]", CHUDUtils::LocalizeString(pChallenge->m_name.c_str()), pChallenge->m_target,GetRecentPlayerStatValue(pChallenge), pChallenge->m_worthyThreshold);
	
		// Stamp this challenge as being created by us (can switch to player GUID if exist and calc name from that?)
		CryFixedStringT<DISPLAY_NAME_LENGTH> displayName = "Unknown Player";
		GetLocalUserDisplayNameNoClan(displayName); 
		pChallenge->m_issuedByPlayerName.Format("%s",displayName.c_str() ? displayName.c_str() : "Unknown Player");
	}
#ifndef _RELEASE
	else
	{
		CryLogAlways("CChallengeManager - NO LOBBY CHALLENGES TO SELECT... this isn't good..");
	}
#endif //#ifndef _RELEASE
	return pChallenge;

}

bool CChallengeManager::IsServer()
{
	bool bIsServer = gEnv->bServer; 

	// If in lobby gEnvBServer will be false on all, have to check game lobby for server status
	if (!bIsServer)
	{
		CGameLobby *pGameLobby = g_pGame->GetGameLobby();
		if(pGameLobby && pGameLobby->IsServer())
		{
			bIsServer = true; 
		}
	}

	return bIsServer;
}

void CChallengeManager::NotifyUserJoinSession(SCryMatchMakingConnectionUID userConnectionUID)
{
	if(!m_bEnabled)
	{
		return; 
	}

	if(IsServer()) 
	{
		// lets send the new user the lobby challenge info if we have one
		if(m_pChosenLobbyChallenge)
		{
			CGameLobby *pGameLobby = g_pGame->GetGameLobby();
			if (pGameLobby)
			{
				if(!pGameLobby->IsLocalChannelUser(userConnectionUID.m_uid))
				{
					int challengeIdx = CalculateChallengeIndex(m_pChosenLobbyChallenge, m_lobbyChallenges);
					CRY_ASSERT_MESSAGE(challengeIdx > -1, "CChallengeManager::OnUserJoinSession() < ERROR - Challenge not found in container - something has broken");

					CHALLENGE_DEBUG_SELECTION_INFO("[SvSendLobbyChallengeDataToPlayer] - packet params Sent <ChalIdx: %d > <Target: %d >", challengeIdx, m_pChosenLobbyChallenge->m_target);
					CHALLENGE_DEBUG_SELECTION_INFO("[SvSendLobbyChallengeDataToPlayer] - calling OnLobbyChallengeChosen() on game lobby, with connection id[Session:<%d>Channel:<%d>] (send to player)", static_cast<int>(userConnectionUID.m_sid), static_cast<int>(userConnectionUID.m_uid));
					pGameLobby->OnLobbyChallengeChosen(userConnectionUID.m_uid); // send to specific client by connUID
				}
			}
		}
	}

	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	bool bSquadLeader = pSquadManager ? pSquadManager->InCharge() : true;
	bool bHaveSquadMates = pSquadManager ? pSquadManager->HaveSquadMates() : false;
	bool bInActiveGame =  CPersistantStats::GetInstance()->IsInGame(); 

	CGameLobby *pGameLobby = g_pGame->GetGameLobby();
	if (pGameLobby)
	{
		if(bHaveSquadMates)
		{
			if(bSquadLeader)
			{	

				// Is the joiner actually a squad mate?
				bool bIsLocalJoin = pGameLobby->IsLocalChannelUser(userConnectionUID.m_uid); 
				CryUserID joiningUserID;
				bool bJoinerIsSquaddie = bIsLocalJoin; 
				if( !bIsLocalJoin && pGameLobby->GetUserIDFromConnectionUID(userConnectionUID, joiningUserID) && 
					  joiningUserID != CryUserInvalidID)
				{
					bJoinerIsSquaddie = IsUserIDASquaddie(joiningUserID); 
				}
				
				// If this user is US (and we are squad leader) , or we haven't created a squad challenge yet...
				bool bHaveSquadChallenge = (m_playerChallengeCard.GetActiveSquadChallenge() != NULL); 
				if((bIsLocalJoin || !bHaveSquadChallenge) && !bInActiveGame) // Only hand out a NEW challenge if not in game
				{
					CHALLENGE_DEBUG_SELECTION_INFO("[NotifyUserJoinSession] - As SQUAD LEADER - with NO current squad challenge - Creating and issuing to all - [WasLocalJoin %s] [bHaveSquadChallenge %s]", TO_STR(bIsLocalJoin), TO_STR(bHaveSquadChallenge));

					// Then lets create a new squad challenge and issue it to everyone.. we have arrived to the party!
					SetSquadChallengeForAllSquaddies(); 
				}
				else if(bJoinerIsSquaddie)
				{
					// THis is needed to handle cases whereby users join from *outside* the lobby. we need a callback late enough to allow us to send challenge data to the user.
					CHALLENGE_DEBUG_SELECTION_INFO("[NotifyUserJoinSession] - As SQUAD LEADER - [WasLocalJoin %s] [bHaveSquadChallenge %s] - attempting to send existing squad challenge to joining squaddie [%s]", TO_STR(bIsLocalJoin), TO_STR(bHaveSquadChallenge), joiningUserID.get()->GetGUIDAsString().c_str()); 
					CRY_ASSERT(m_playerChallengeCard.GetActiveSquadChallenge());			
					RefreshSquadChallengeTargetAndXP(*m_playerChallengeCard.GetActiveSquadChallenge());
					SetSquadChallengeForSquaddie(joiningUserID); 
				}	
			}
		}
	}
}

void CChallengeManager::GameOver( EGameOverType localWinner, bool isClientSpectator )
{
	if(!m_bEnabled)
	{
		return; 
	}

	// Cache this for later use
	m_gameOverType = localWinner;
	CHALLENGE_DEBUG_INFO("ChallengeManager:GameOver - Setting m_gameOverType to %s", m_gameOverType == EGOT_Win ? "Win": m_gameOverType == EGOT_Lose ? "Lose": m_gameOverType == EGOT_Draw ? "Draw" : "Unknown");
	PostGameStageEntered(); 
}

bool CChallengeManager::IsUserIDASquaddie(const CryUserID userId) const
{
	return g_pGame->GetSquadManager()->IsSquadMateByUserId(userId);
}

void CChallengeManager::WriteLobbyChallengePacket(CCryLobbyPacket& packet) const
{
	CHALLENGE_DEBUG_INFO("[Challenge Manager]: writing eGUPD_LobbyChallengeChosen");
	if(m_pChosenLobbyChallenge)
	{
		uint8 issuerNameLength = m_pChosenLobbyChallenge->m_issuedByPlayerName.size();
		const uint32 MaxBufferSize = CryLobbyPacketHeaderSize + (3 * CryLobbyPacketUINT8Size) + CryLobbyPacketBoolSize + issuerNameLength;
		if (packet.CreateWriteBuffer(MaxBufferSize))
		{
			packet.StartWrite(eGUPD_LobbyChallengeChosen, true); 

			CHALLENGE_DEBUG_SELECTION_INFO("[Challenge Manager: WriteLobbyChallengePacket] - Packet write refers to challenge <%s>", CHUDUtils::LocalizeString(m_pChosenLobbyChallenge->m_name.c_str()));

			// Challenge + target
			int challengeIdx = CalculateChallengeIndex(m_pChosenLobbyChallenge, m_lobbyChallenges); 
			packet.WriteUINT8(uint8(m_pChosenLobbyChallenge->m_target));	// uint8 challengeTarget; 
			packet.WriteUINT8(uint8(challengeIdx));							// uint8 lobbychallengeIdx; 
			
			// Issuer details (do we have some global UID for a player we can send instead and lookup the name from? - although that means more requests from data stored on server) - we will ultimately need this though i guess for friend re-challenges etc
			packet.WriteUINT8(issuerNameLength + 1);  // +1 is null teminator
			if (issuerNameLength>0 && issuerNameLength<MAX_NAME_STRING_LENGTH)
			{
				packet.WriteString(m_pChosenLobbyChallenge->m_issuedByPlayerName.c_str(), issuerNameLength + 1);  // +1 is null teminator
			}
			
			// State details at time packet issued
			packet.WriteBool(m_bInPostGame);			// True if this is the next 'real' lobby challenge (e.g. handed out on game end) and the receiver should not force refresh their challenge card, but wait until post match UI is over. e.g. false whena late joiner is sent the challenge when game in progress, so they force refresh immediately.
			CHALLENGE_DEBUG_SELECTION_INFO("[Challenge Manager: WriteLobbyChallengePacket] - Packet Written <ChalIdx: %d > <Target: %d > <IssuedBy : %s>", challengeIdx, m_pChosenLobbyChallenge->m_target, m_pChosenLobbyChallenge->m_issuedByPlayerName.c_str());
		}
	}
#ifndef _RELEASE
	else
	{
		CHALLENGE_DEBUG_SELECTION_INFO("[Challenge Manager: WriteLobbyChallengePacket] - aborted writing lobby packet.. we dont have an active lobby challenge :S !" );
	}
#endif //#ifndef _RELEASE
}

void CChallengeManager::ReadLobbyChallengePacket(CCryLobbyPacket& packet)
{
	CHALLENGE_DEBUG_INFO("[Challenge Manager]: reading eGUPD_LobbyChallengeChosen");

	CRY_ASSERT_MESSAGE(packet.GetReadBuffer() != NULL, "[Challenge Manager: ReadLobbyChallengePacket] - No packet data");

	const uint32 packetType = packet.StartRead();
	CRY_ASSERT_MESSAGE(packetType == eGUPD_LobbyChallengeChosen, "[Challenge Manager: ReadLobbyChallengePacket] - wrong packet type!");

	// Read challenge + target
	const uint8 challengeTarget		   =  packet.ReadUINT8();
	const uint8 challengeIdx		   =  packet.ReadUINT8();
	
	// Read issuer details
	uint8 messageSize = packet.ReadUINT8(); // includes +1 for null terminator
	CRY_ASSERT(messageSize <= MAX_NAME_STRING_LENGTH);
	char buffer[MAX_NAME_STRING_LENGTH];
	if (messageSize <= MAX_NAME_STRING_LENGTH && messageSize > 0)
	{
		packet.ReadString(buffer, messageSize);
	}

	// Read state details
	const bool  bIsEndOfMatchChallenge =  packet.ReadBool(); // Is this the next 'real' challenge handed out at the end of a game, or the existing challenge (e.g. we are late joining). 

	CHALLENGE_DEBUG_SELECTION_INFO("[Challenge Manager: ReadLobbyChallengePacket] - Packet Read <EID: %d > <ChalIdx: %d > <Target: %d > <EOMChallenge : %s>", -1, challengeIdx, challengeTarget, bIsEndOfMatchChallenge ? "TRUE" : "FALSE" );
	CHALLENGE_DEBUG_SELECTION_INFO("[Challenge Manager: ReadLobbyChallengePacket] - Packet Read refers to challenge <%s>", CHUDUtils::LocalizeString(m_lobbyChallenges[challengeIdx].m_name.c_str()));

	NotifyLobbyChallengeChosen(challengeIdx, challengeTarget, buffer); 

	// Never force refresh if this is the new challenge for next match (alternately this could be late join challenge or sent from a client -> server )
	CHALLENGE_DEBUG_SELECTION_INFO("[Challenge Manager: ReadLobbyChallengePacket] - Received new challenge < Server:%s > < PostGame:%s > < IsEndOfMatchChallenge:%s >",IsServer() ? "TRUE":"FALSE" ,  m_bInPostGame? "TRUE":"FALSE", bIsEndOfMatchChallenge? "TRUE":"FALSE" );
	if(!m_bInPostGame && !bIsEndOfMatchChallenge && !IsServer())
	{
		CHALLENGE_DEBUG_SELECTION_INFO("[Challenge Manager: ReadLobbyChallengePacket] - forcing Refresh, newly cached challenge will be added to challenge card immediately");
		m_playerChallengeCard.ForceLobbyChallengeRefresh(); 
	}
}



void CChallengeManager::WriteSquadChallengePacket(CCryLobbyPacket& packet, bool bBouncePacket, const SCryMatchMakingConnectionUID& bounceUID) const
{
	CHALLENGE_DEBUG_INFO("[WriteSquadChallengePacket]: writing eGUPD_SquadChallengeChosen");

	// Validity checks
	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	bool bSquadLeader = pSquadManager ? pSquadManager->InCharge() : true;
	bool bHaveSquadMates = pSquadManager ? pSquadManager->HaveSquadMates() : false;

	if(bSquadLeader && bHaveSquadMates)
	{
		const CChallenge* pSquadChallengeToSend = m_playerChallengeCard.GetActiveSquadChallenge();
		if(pSquadChallengeToSend)
		{

#ifndef _RELEASE
			CHALLENGE_DEBUG_INFO("[WriteSquadChallengePacket] - Writing squad challenge details!: OVERVIEW");
			pSquadChallengeToSend->DumpInfo(true,false);
			CHALLENGE_DEBUG_INFO("[WriteSquadChallengePacket] - Writing squad challenge details!: ~OVERVIEW");
#endif // #ifndef _RELEASE

			// Calculate xp to send
			uint16 optionalXP = 0;  
			const SRewards& rewards = pSquadChallengeToSend->m_rewards; 
			const int rewardsCount  = rewards.m_rewards.size(); 
			for(int i = 0; i < rewardsCount; i++)
			{
				const SReward& reward = rewards.m_rewards[i]; 

				if(reward.m_type == eRT_XP)
				{
					optionalXP = reward.m_optionalParam;
					break;
				}
			}

			const uint32 MaxBufferSize = CryLobbyPacketHeaderSize + (8 * CryLobbyPacketUINT8Size) + (1 * CryLobbyPacketUINT16Size) + (bBouncePacket ? CryLobbyPacketConnectionUIDSize : 0);
			if (packet.CreateWriteBuffer(MaxBufferSize))
			{
				if (bBouncePacket)
				{
					packet.StartWrite(eGUPD_ServerBounceSquadChallengeChosenToTarget, true); 
					packet.WriteConnectionUID(bounceUID);
				}
				else
				{
					packet.StartWrite(eGUPD_SquadChallengeChosen, true); 
				}

				// uint16 - optionalxp - the portion of xp created from num squad members / avg rank / any random amount / rounding / etc
				packet.WriteUINT16(optionalXP);

				// uint8  - numCompletions
				packet.WriteUINT8(pSquadChallengeToSend->m_numCompletions); 

				// uint8  - challenge id (could use CRC if we want to be super safe, but array index should be fine
				packet.WriteUINT8(static_cast<uint8>(CalculateChallengeIndex(pSquadChallengeToSend,m_squadChallenges))); 

				// uint8 - Target
				packet.WriteUINT8(pSquadChallengeToSend->m_target); 

				// uint8 - XP Multiplier
				packet.WriteUINT8(pSquadChallengeToSend->m_xpMultiplier); 

				// uint8 progression Tier index
				uint8 xpIndex = pSquadChallengeToSend->m_numCompletions;
				xpIndex = min(xpIndex, static_cast<uint8>(eCD_Max-1));
				packet.WriteUINT8(xpIndex);

				// State - in progress, completed, failed
				packet.WriteUINT8(pSquadChallengeToSend->m_status+1); // int -> uint

				// How long remains?
				packet.WriteUINT8(pSquadChallengeToSend->m_numMatchesRemainingTillFailure);

				// absolute progress
				packet.WriteUINT8(pSquadChallengeToSend->GetProgress());
			}
		}
	}
#ifndef _RELEASE
	else
	{
		CHALLENGE_DEBUG_SELECTION_INFO("[WriteSquadChallengePacket] - aborted writing squad packet.. Leader[ %s ] HaveSquadmates[ %s ]", bSquadLeader ? "TRUE":"FALSE", bHaveSquadMates ? "TRUE":"FALSE" );
	}
#endif //#ifndef _RELEASE
}

void CChallengeManager::ReadSquadChallengePacket(CCryLobbyPacket& packet)
{
	CHALLENGE_DEBUG_INFO("[ReadSquadChallengePacket]: reading eGUPD_SquadChallengeChosen");

	// Validity checks
	CRY_ASSERT_MESSAGE(packet.GetReadBuffer() != NULL, "[Challenge Manager: ReadSquadChallengePacket] - No packet data");
	const uint32 packetType = packet.StartRead();
	CRY_ASSERT_MESSAGE(packetType == eGUPD_SquadChallengeChosen, "[Challenge Manager: ReadSquadChallengePacket] - wrong packet type!");

	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	bool bSquadLeader = pSquadManager ? pSquadManager->InCharge() : true;
	bool bHaveSquadMates = pSquadManager ? pSquadManager->HaveSquadMates() : false;

	
	// Read data (can't skip otherwise network system gets upset. MUST read).

	// uint16 - optional xp
	uint16 optionalXP = packet.ReadUINT16(); 

	// uint8  - numCompletions
	uint8 numCompletions = packet.ReadUINT8(); 

	// uint8  - challenge id (could use CRC if we want to be super safe, but array index should be fine)
	uint8 challengeIdx = packet.ReadUINT8(); 

	// uint8 - Target
	uint8 target = packet.ReadUINT8(); 

	// uint8 - XP Multiplier
	uint8 xpMultiplier = packet.ReadUINT8(); 

	// uint8 progression Tier index
	uint8 tierIndex = packet.ReadUINT8();

	// Read state
	CChallenge::EStatus status = static_cast<CChallenge::EStatus>(static_cast<int>(packet.ReadUINT8())-1); 

	uint8 numMatchesRemaining = packet.ReadUINT8(); 

	uint8 totalProgress = packet.ReadUINT8(); 

	if(!bSquadLeader && bHaveSquadMates) 
	{
		// Handle
		CHALLENGE_DEBUG_SELECTION_INFO("[ReadSquadChallengePacket]: NumCompletions[%u] challengeIdx[%u] target[%u] xpMultiplier[%u] tierIndex[%u], status[ %s ], numMatchesRemaining[%u], totalProgress[ %u ]", numCompletions, challengeIdx, target, xpMultiplier, tierIndex, status == CChallenge::ECS_InProgress ? "IN PROGRESS" : (status == CChallenge::ECS_Complete ? "COMPLETE" : (status == CChallenge::ECS_Failed ? "FAILED" : "NONE")), numMatchesRemaining, totalProgress);

		// Setup squad challenge as specified by squad leader. Then force player challenge card to accept it. 
		CRY_ASSERT(challengeIdx >= 0 && challengeIdx < m_squadChallenges.size());
		CChallenge& challengeChosen = m_squadChallenges[challengeIdx]; 

		// Reset all data
		int prevLocalProgress = 0; 
		if(totalProgress > 0)
		{
			prevLocalProgress = challengeChosen.GetProgress() - challengeChosen.m_remoteProgressTowardsTarget; 
		}
		else
		{
			challengeChosen.ResetProgress(true); 
			ResetSquadChallenge(&challengeChosen);
		}

		// override progression tier
		CRY_ASSERT(tierIndex >= 0 && tierIndex < m_squadChallengeProgressionTiers.size()); 

		challengeChosen.m_currentProgressionTier	= m_squadChallengeProgressionTiers[tierIndex];
		challengeChosen.m_numCompletions					= numCompletions; 
		challengeChosen.m_xpMultiplier						= xpMultiplier; 
		challengeChosen.m_target								  = target; 
		challengeChosen.m_status									= status; 
		challengeChosen.m_numMatchesRemainingTillFailure = numMatchesRemaining; 
		challengeChosen.m_remoteProgressTowardsTarget = totalProgress - prevLocalProgress; 


		// Need to get rid of these 'flexible' rewards. we only have xp now anyway!
		// Calc xp tier
		uint8 index = numCompletions;
		index = min(index, static_cast<uint8>(eCD_Max-1));

		// Set xp
		SRewards& rewards = challengeChosen.m_rewards; 
		const int rewardsCount  = rewards.m_rewards.size(); 
		for(int i = 0; i < rewardsCount; i++)
		{
			SReward& reward = rewards.m_rewards[i]; 
			if(reward.m_type == eRT_XP)
			{
				reward.m_optionalParam = optionalXP;
				reward.m_pParam			   = &m_xpConfig.baseSquadXP[index];
			}
		}

	
#ifndef _RELEASE
		CHALLENGE_DEBUG_INFO("[READSquadChallengePacket] - Reading squad challenge details!: OVERVIEW");
		challengeChosen.DumpInfo(true,false);
		CHALLENGE_DEBUG_INFO("[READSquadChallengePacket] - Reading squad challenge details!: ~OVERVIEW");
#endif // #ifndef _RELEASE

		// Make sure the player challenge card accepts this!
		m_playerChallengeCard.ForceSetSquadChallenge(&challengeChosen); 
	}
}

void CChallengeManager::NotifyLobbySessionEnded()
{
	if(!m_bEnabled)
	{
		return; 
	}

	// Reset progress + replace challenges for next round
	CHALLENGE_DEBUG_INFO("[NotifyLobbySessionEnded] - User has left game - About to replace all finished challenges w/new + reset progress");

	// The challenge card should be told the game has ended (in case this was a quit, and post game stage wasn't hit -internally it will handle being called more than once per match)
	CHALLENGE_DEBUG_INFO("[NotifyLobbySessionEnded] - User has left game - Ensuring challenge card knows game session is over, and has decremented challenge lifetime accordingly (even if the user quit!)");
	m_playerChallengeCard.NotifyMatchCompleted(); 

	// At this point we are safe to replace completed/failed challenges with new ones 
	m_playerChallengeCard.ReplaceAllFinishedChallengesWithNew();
	m_playerChallengeCard.ResetAllChallengeProgress(true); 

	// Locally Keep track of how many games the user has played in this single lobby session
	m_numGamesPlayedInThisLobby = 0;

	// If leaving a lobby.. goodbye squad challenges
	m_playerChallengeCard.RemoveSquadChallenges();						// Remove existing
	m_playerChallengeCard.SetCategoryEnabled(eCT_Squad,true); // But ensure unlocked, so can at least show next time. 

	// Inhibit debug behaviour that would otherwise force return a lobby challenge
#ifndef _RELEASE
	int temp = g_challengeSystemForceReturnDummyLobbyChallenge;
	g_challengeSystemForceReturnDummyLobbyChallenge = 0; 
#endif //#ifndef _RELEASE

	// No longer have a lobby challenge, set to null
	m_pChosenLobbyChallenge = NULL; 
	m_playerChallengeCard.ForceLobbyChallengeRefresh(); 

	// restore standard debug behaviour
#ifndef _RELEASE
	g_challengeSystemForceReturnDummyLobbyChallenge = temp; 
#endif //#ifndef _RELEASE

	CMPMenuHub* pMPMenu = (g_pGame->GetFlashFrontEnd())? g_pGame->GetFlashFrontEnd()->GetMPMenu() : NULL;
	if (pMPMenu)
	{
		pMPMenu->SetMustRefreshChallenges(true);
	}
}

#ifndef _RELEASE
const char* GetFriendName( const CryUserID& userId) 
{
	if(userId != CryUserInvalidID)
	{
		if (CGameFriendsMgr *pGameFriendsMgr = g_pGame->GetGameFriendsMgr())
		{
			SGameFriendsList &friendsList   = pGameFriendsMgr->GetFriendsList();
			SGameFriendData* pFriendData    = friendsList.GetFriendDataByCryUser(userId);
			if (pFriendData && pFriendData->m_havename)
			{
				return pFriendData->m_name.c_str();
			}
		}
	}
	return "unknown";
}
#endif // #ifndef _RELEASE

int CChallengeManager::CalculateChallengeIndexFromCRC(CChallenge::TChallengeCRC inCRC, TChallengeContainer& challengeContainer) const
{
	if(!challengeContainer.empty())
	{
		// Don't have lots of challenges currently and infrequent calls, but can store + map this if would prefer O(N) access over linear search. 
		TChallengeContainer::iterator endIter = challengeContainer.end(); 
		for(TChallengeContainer::iterator iter = challengeContainer.begin(); iter != endIter; ++iter)
		{
			if(iter->m_uniqueCRC == inCRC)
			{
				return static_cast<uint32>(iter - challengeContainer.begin()); 
			}
		}
	}
	return -1; 
}

void CChallengeManager::NotifyNewChallengeReceived(const SChallengeInfo& pendingChallenge)
{
	CHALLENGE_DEBUG_SELECTION_INFO("CChallengeManager[NotifyNewChallengeReceived] - New pendingChallenge info received: <CRC: %u> <Sender: %s %s> <Target: %d> <numCompletions: %d>", pendingChallenge.m_challenge_id, GetFriendName(pendingChallenge.m_senderUID), pendingChallenge.m_senderUID.get()->GetGUIDAsString().c_str(), pendingChallenge.m_target, pendingChallenge.m_numCompletions);
	if(m_pendingFriendChallengeInbox.size() < s_maxPendingChallenges)
	{
		if(pendingChallenge.m_senderUID.IsValid())
		{
			// attempt to match and convert external Challenge CRC back to internal ID (index into array)
			int index = CalculateChallengeIndexFromCRC(pendingChallenge.m_challenge_id, m_socialChallenges);

			// Only incoming friend challenges to handle (for now)
			if(index != -1)
			{
				// Check for dupes (no need to add dupes)
				int size = static_cast<int>(m_pendingFriendChallengeInbox.size()); 
				for(int i = 0; i < size; ++i)
				{
					SChallengeInfo& currChallenge = m_pendingFriendChallengeInbox[i];

					// Only check relevant members to check if considered 'duplicate'
					if(index															== currChallenge.m_challenge_id &&
						 pendingChallenge.m_senderUID				== currChallenge.m_senderUID &&
						 pendingChallenge.m_target					== currChallenge.m_target &&
						 pendingChallenge.m_numCompletions	== currChallenge.m_numCompletions)
	
					{
						CHALLENGE_DEBUG_SELECTION_INFO("CChallengeManager[NotifyNewChallengeReceived] - Flagged for server REJECTION as was DUPLICATE");
						return;
					}
				}

				// SUCCESS!
				CHALLENGE_DEBUG_SELECTION_INFO("CChallengeManager[NotifyNewChallengeReceived] - ADDING to pending challenges");
				m_pendingFriendChallengeInbox.push_back(pendingChallenge); 
				m_pendingFriendChallengeInbox.back().m_challenge_id = index; // Set back to internal index now we have verified. 
			}
			else
			{
				CHALLENGE_DEBUG_SELECTION_INFO("CChallengeManager[NotifyNewChallengeReceived] - Flagged for REJECTION - could not map incoming CRC To known challenge");
				RemoveMyFriendChallengeFromServer(pendingChallenge.m_serverUID); 
				return;
			}
		}
		else
		{
			CHALLENGE_DEBUG_SELECTION_INFO("CChallengeManager[NotifyNewChallengeReceived] - Flagged for REJECTION - Sender UID invalid");
			RemoveMyFriendChallengeFromServer(pendingChallenge.m_serverUID); 
			return; 
		}
	}
#ifndef _RELEASE
	else
	{
		CHALLENGE_DEBUG_SELECTION_INFO("CChallengeManager[NotifyNewChallengeReceived] - NO ROOM IN INBOX - Will try again later (not rejecting outright - may well be valid)");
	}
#endif // #ifndef _RELEASE
}

void CChallengeManager::FlagPotentialRechallenge( const CChallenge* pChallenge )
{
	if(m_flaggedRechallenges.size() < s_maxQueuedRechallenges)
	{
		// inform the server that we have completed this friend challenge (it will handle any rechallenge logic)
		CHALLENGE_DEBUG_INFO("[FlagPotentialRechallenge] - queuing rechallenge <desc:%s> to be sent to <user: %s>", CHUDUtils::LocalizeString(pChallenge->GetDescriptionMsg()), pChallenge->m_issuedByPlayerName.c_str());
		m_flaggedRechallenges.push_back(pChallenge); 
	}
	
}

void CChallengeManager::BuildAnyPendingChallengePromotions() 
{
	if(g_challengeSystemPromotePersonalToFriendChallenge)
	{
		CHALLENGE_DEBUG_INFO("[BuildAnyPendingChallengePromotions] - Currently have %d challenges pending promotion to friend challenge in outbox", m_flaggedPromoteToFriendChallenges.size());
		TQueuedRechallengeArray::const_iterator endIter  = m_flaggedPromoteToFriendChallenges.end(); 
		for(TQueuedRechallengeArray::const_iterator iter = m_flaggedPromoteToFriendChallenges.begin(); iter != endIter; ++iter)
		{
			const CChallenge* pChallenge = *iter;
			if(pChallenge)
			{
				PromoteChallengeToFriendChallenge(pChallenge);
			}
		}
	}
	m_flaggedRechallenges.clear(); 
}


void CChallengeManager::PromoteChallengeToFriendChallenge( const CChallenge* pChallenge )
{
	CRY_ASSERT(pChallenge);
	CRY_ASSERT(pChallenge->m_challengeType == eCT_Social);
	CRY_ASSERT(!IsFriendChallenge(*pChallenge));

	CHALLENGE_DEBUG_INFO("[PromoteChallengeToFriendChallenge] - Promoting personal challenge %s to Friend challenge", CHUDUtils::LocalizeString(pChallenge->GetName()));
		
	CGameFriendsMgr *pGameFriendsMgr = g_pGame->GetGameFriendsMgr();
	if(pGameFriendsMgr)
	{
		const SGameFriendsList &friendsList = pGameFriendsMgr->GetFriendsList();
		if(friendsList.HasFriends()) 
		{
			if(m_pendingFriendChallengeTasks.size() < s_maxPendingChallenges)
			{
				m_pendingFriendChallengeTasks.push_back(SChallengeInfoScorePair());
				ConfigureExternalChallengeInfoFromChallenge(m_pendingFriendChallengeTasks.back(), *pChallenge, true); 
				m_pendingFriendChallengeTasks.back().challengedata.m_target = m_pendingFriendChallengeTasks.back().achievedScore + 1; 
				m_pDatabaseWriteLimiter->RegisterWriteInterest(eDBWC_ChallengeManager_AddChallenge, true);
			}
		}
#ifndef _RELEASE
		else
		{
			CHALLENGE_DEBUG_INFO("[PromoteChallengeToFriendChallenge] - Obtained friend's list, but player has no friends to send friend challenges to!");
		}
#endif // #ifndef _RELEASE
	}
#ifndef _RELEASE
	else
	{
		CHALLENGE_DEBUG_INFO("[PromoteChallengeToFriendChallenge] - Could not obtain Game friends manager, so aborting personal promotion to friend challenge");
	}
#endif // #ifndef _RELEASE

	
}


// Send any pending requests to create new friend challenges / rechallenge a rival if we are onli
void CChallengeManager::ProcessRemoveChallengeTasks()
{
	if(m_currentTaskId == CryLobbyInvalidTaskID && gEnv->pLobby->GetLobbyServiceType() == eCLS_Online && CurrentlySignedIn())
	{
		// We ALWAYS perform remove challenge tasks regardless of limit (most important DB write task there is)
		if(!m_pendingRemoveChallengeTasks.empty())
		{
			ICryLobbyService* pLobbyService = gEnv->pLobby->GetLobbyService(eCLS_Online); 
			ICrysis3Lobby *pCrysis3Lobby = pLobbyService->GetCrysis3Lobby();
			if(pCrysis3Lobby)
			{
				ICrysis3ChallengeSystem* pChallengeSystem = pCrysis3Lobby->GetChallengeSystem();
				if(pChallengeSystem)
				{
					const TServerChallengeUID challengeUID = m_pendingRemoveChallengeTasks.back();
					int user															 = g_pGame->GetExclusiveControllerDeviceIndex();
					CHALLENGE_DEBUG_INFO("[ProcessRemoveChallengeTasks] - Attempting to remove challenge with UID[%llu]", challengeUID);
					ECryLobbyError result									 = pChallengeSystem->RemoveChallenge(challengeUID,user,&m_currentTaskId,OnRemoveChallengeTaskCompleted,this);
					m_pendingRemoveChallengeTasks.pop_back(); 

					// Update limiter
					m_pDatabaseWriteLimiter->OnWritePerformed(eDBWC_ChallengeManager_RemoveChallenge);
				}
			}
		}
	}
}

//--------------------------------------------- Tasks ---------------------------------------------

// Send any pending requests to create new friend challenges / rechallenge a rival if we are online
void CChallengeManager::ProcessFriendChallengeTasks()
{
	if(m_currentTaskId == CryLobbyInvalidTaskID && gEnv->pLobby->GetLobbyServiceType() == eCLS_Online && CurrentlySignedIn())
	{
		if(!m_pendingFriendChallengeTasks.empty())
		{
			// If write allowed, send, else we have to wait
			if(m_pDatabaseWriteLimiter && m_pDatabaseWriteLimiter->IsWritePermitted(eDBWC_ChallengeManager_AddChallenge))
			{
				const SChallengeInfoScorePair& next = m_pendingFriendChallengeTasks.back();
				ICryLobbyService* pLobbyService = gEnv->pLobby->GetLobbyService(eCLS_Online); 
				ICrysis3Lobby *pCrysis3Lobby = pLobbyService->GetCrysis3Lobby();
				if(pCrysis3Lobby)
				{
					ICrysis3ChallengeSystem* pChallengeSystem = pCrysis3Lobby->GetChallengeSystem();
					if(pChallengeSystem)
					{
						int user								= g_pGame->GetExclusiveControllerDeviceIndex();
						CryUserID localUserId		= gEnv->pLobby->GetLobbyService()->GetUserID(user);

						// Logging
	#ifndef _RELEASE
							CryFixedStringT<32> tempStr = "UNKNOWN";
							CChallenge::TFixedString32 tempDescStr = "UNKNOWN"; 
							int index = CalculateChallengeIndexFromCRC(next.challengedata.m_challenge_id, m_socialChallenges);
							if(index >= 0)
							{
								CChallenge* pNextChallenge = &m_socialChallenges[index];
								tempStr.Format("%d", pNextChallenge->m_target);
								tempDescStr = pNextChallenge->GetDescriptionMsg(); 
							}
	#endif //#ifndef _RELEASE
						// ~Logging
						
						const bool bWasFriendChallenge = next.challengedata.m_senderUID != localUserId; // If we created this, it was a promoted personal challenge. If from someone else, this is a friend challenge. 
						if(bWasFriendChallenge)
						{
						CHALLENGE_DEBUG_INFO("[ProcessFriendChallengeTasks] - completed EXISTING FRIEND CHALLENGE -Informing server 'COMPLETEDCHALLENGE' UID[%d] Desc[%s] CRC[%u] with achieved score[%d]", static_cast<int>(next.challengedata.m_serverUID), CHUDUtils::LocalizeString(tempDescStr.c_str(),tempStr.c_str()), next.challengedata.m_challenge_id, static_cast<int>(next.achievedScore));
							ECryLobbyError result	 = pChallengeSystem->CompletedChallenge(next.challengedata, next.achievedScore, user,&m_currentTaskId,OnChallengeCompletedTaskComplete,this);
						}
						else
						{
						CHALLENGE_DEBUG_INFO("[ProcessFriendChallengeTasks] - completed PERSONAL CHALLENGE [Desc: %s] CRC[%u]  -Informing server 'ADDCHALLENGE', to create NEW FRIEND CHALLENGE For friends", CHUDUtils::LocalizeString(tempDescStr.c_str(),tempStr.c_str()), next.challengedata.m_challenge_id);
							ECryLobbyError result	 = pChallengeSystem->AddChallenge(next.challengedata,user,&m_currentTaskId,OnAddChallengeTaskComplete,this);
						}
						m_pendingFriendChallengeTasks.pop_back(); 
						m_pDatabaseWriteLimiter->OnWritePerformed(eDBWC_ChallengeManager_AddChallenge);

						if(m_pendingFriendChallengeTasks.size() == 0)
						{
							m_pDatabaseWriteLimiter->RegisterWriteInterest(eDBWC_ChallengeManager_AddChallenge, false);
						}
					}
				}
			}
		}
	}
}

void CChallengeManager::RemoveMyFriendChallengeFromServer( const TServerChallengeUID challengeUID )
{
	// Add to a list of challenges to be removed. Process when we next have a free task.
	if(!stl::find(m_pendingRemoveChallengeTasks, challengeUID))
	{
		CHALLENGE_DEBUG_INFO("[RemoveMyFriendChallengeFromServer] - Queuing a new challenge UID[%d] to be removed - task kick off deferred", static_cast<int>(challengeUID));
		m_pendingRemoveChallengeTasks.push_back(challengeUID); 
	}
}

void CChallengeManager::RemoveMyFriendChallengeFromInbox( const TServerChallengeUID challengeUID )
{
	uint8 size  = static_cast<uint8>(m_pendingFriendChallengeInbox.size());
	for(uint8 i = 0; i < size; ++i )
	{
		SChallengeInfo& candidate = m_pendingFriendChallengeInbox[i]; 
		if(candidate.m_serverUID == challengeUID)
		{
			m_pendingFriendChallengeInbox.removeAt(i); 
			return;
		}
	}

}

/*static*/ void CChallengeManager::OnChallengeCompletedTaskComplete( CryLobbyTaskID taskID, ECryLobbyError error, void *arg )
{
	CChallengeManager *pThis = (CChallengeManager*) arg;
	CRY_ASSERT(pThis->m_currentTaskId == taskID);

	CHALLENGE_DEBUG_INFO("[OnChallengeCompletedTaskComplete] - Task completed with Errorcode[%d]", static_cast<int>(error));

	pThis->m_currentTaskId = CryLobbyInvalidTaskID; 
}

/*static*/ void CChallengeManager::OnAddChallengeTaskComplete( CryLobbyTaskID taskID, ECryLobbyError error, void *arg )
{
	CChallengeManager *pThis = (CChallengeManager*) arg;
	CRY_ASSERT(pThis->m_currentTaskId == taskID);

	CHALLENGE_DEBUG_INFO("[OnAddChallengeTaskComplete] - Task completed with Errorcode[%d]", static_cast<int>(error));

	pThis->m_currentTaskId = CryLobbyInvalidTaskID; 
}

/*static*/ void CChallengeManager::OnGetFriendChallengesComplete( CryLobbyTaskID taskID, ECryLobbyError error, SChallengeInfo* pChallenges, uint32 numChallenges, void *arg )
{
	CChallengeManager *pThis = (CChallengeManager*) arg;
	CRY_ASSERT(pThis->m_currentTaskId == taskID);

	CHALLENGE_DEBUG_INFO("[OnGetFriendChallengesComplete] - Task completed with Errorcode[%d] - received [%d] challenges", static_cast<int>(error), numChallenges);

	// Lets store payload (internally we will ignore dupes)
	if(error == eCLE_Success)
	{
		for(uint32 i = 0; i < numChallenges; ++i)
		{
			SChallengeInfo* pChallengeInfo = &pChallenges[i]; 
			pThis->NotifyNewChallengeReceived(*pChallengeInfo); 
		}
	}

	// Task done
	pThis->m_currentTaskId = CryLobbyInvalidTaskID; 
}

/*static*/ void CChallengeManager::OnRemoveChallengeTaskCompleted( CryLobbyTaskID taskID, ECryLobbyError error, void *arg )
{
	CChallengeManager *pThis = (CChallengeManager*) arg;
	CRY_ASSERT(pThis->m_currentTaskId == taskID);

	CHALLENGE_DEBUG_INFO("[OnRemoveChallengeTaskCompleted] - Task for remove challenge completed with Errorcode[%d]", static_cast<int>(error));

	pThis->m_currentTaskId = CryLobbyInvalidTaskID; 
}

/*static */ void CChallengeManager::OnGetChallengeXPConfig( CryLobbyTaskID taskID, ECryLobbyError error, SChallengeXPConfig* pConfig, void *arg )
{
	CChallengeManager *pThis = (CChallengeManager*) arg;
	CRY_ASSERT(pThis->m_currentTaskId == taskID);

	CHALLENGE_DEBUG_INFO("[OnGetChallengeXPConfig] - Task for GetChallengeXP completed with Errorcode[%d]", static_cast<int>(error));
	if(error == eCLE_Success && pConfig)
	{
		CHALLENGE_DEBUG_INFO("[OnGetChallengeXPConfig] - Task success, so taking xp values provided by server");
		pThis->m_xpConfig = (*pConfig); 
		pThis->m_bReattemptAcquireXPConfig = false; 

#ifndef _RELEASE
		CHALLENGE_DEBUG_INFO("---------------------------------XP CONFIG---------------------------------------");
		for(int i = 0; i < static_cast<int>(eCD_Max); ++i)
		{
			const char* pDiff = (i == eCD_Easy ? "EASY" : i == eCD_Normal ? "NORMAL" : "HARD");
			CHALLENGE_DEBUG_INFO(" "); 
			CHALLENGE_DEBUG_INFO(" [SOCIAL] [%s] [%d] ", pDiff, pThis->m_xpConfig.baseSocialXP[i]);
			CHALLENGE_DEBUG_INFO(" [LOBBY]  [%s] [%d] ", pDiff, pThis->m_xpConfig.baseLobbyXP[i]);
			CHALLENGE_DEBUG_INFO(" [CHANCE] [%s] [%d] ", pDiff, pThis->m_xpConfig.baseChanceXP[i]);
			CHALLENGE_DEBUG_INFO(" [SQUAD] [%s] [%d] ", pDiff, pThis->m_xpConfig.baseSquadXP[i]);
			CHALLENGE_DEBUG_INFO(" ");
		}
		CHALLENGE_DEBUG_INFO("---------------------------------------------------------------------------------");
#endif //#ifndef_RELEASE
	}
	else 
	{
		CHALLENGE_DEBUG_INFO("[OnGetChallengeXPConfig] - Task had error, so remain with default values");
		if(g_challengeSystemReattemptAcquireServerXPOnFail)
		{
			pThis->m_bReattemptAcquireXPConfig = true; 
		}
	}

	pThis->m_currentTaskId = CryLobbyInvalidTaskID; 

	// Tell any listeners
	if(pThis->m_pObtainConfigListener)
	{
		pThis->m_pObtainConfigListener->ObtainOnlineConfigCompleted(); 
	}

	// Kick off obtaining friend challenges as early as possible
	pThis->UpdatePollForNewFriendChallenges(0.0f); 
}

bool CChallengeManager::CurrentlySignedIn() const
{
	CGameLobbyManager *pLobbyManager = g_pGame->GetGameLobbyManager();
	if (pLobbyManager)
	{
		const int user = g_pGame->GetExclusiveControllerDeviceIndex();
		if (pLobbyManager->GetOnlineState(user) == eOS_SignedIn)
		{
			return true;
		}
	}
	return false; 
}

// if the container already contains active challenges of the subCategoryToAdd, and adding another would exceed the desired, then return false, else true
bool CChallengeManager::CanAddAnotherOfSubCategory( const TChallengeArray& container, const uint8 subCategoryToAdd ) const
{
	int count = GetCountOfSubCategoryInContainer(subCategoryToAdd, container, false);

	if(count >= m_desiredSubCategoryLimits[subCategoryToAdd])
	{
		return false; 
	}
	
	return true; 
}

int CChallengeManager::GetCountOfSubCategoryInContainer( const uint8 querySubCategory, const TChallengeArray& container, const bool bIncludeCompletedAndFailedInCount ) const
{
	int count = 0; 
	TChallengeArray::const_iterator endIter  = container.end(); 
	for(TChallengeArray::const_iterator iter = container.begin(); iter != endIter; ++iter)
	{
		CChallenge* pChallenge = *iter;
		if(pChallenge && pChallenge->m_subCategory == querySubCategory)
		{
			if( bIncludeCompletedAndFailedInCount || (!pChallenge->IsComplete() && !pChallenge->IsFailed()) )
			{
				++count; 
			}
		}
	}

	return count; 
}

void CChallengeManager::CommenceObtainOnlineConfig(IChallengeConfigListener* pObtainConfigListener)
{
	// Let's kick things off
	CRY_ASSERT_MESSAGE(!m_pObtainConfigListener, "CChallengeManager::CommenceObtainOnlineConfig(IChallengeConfigListener* pObtainConfigListener) < warning - already have a listener"); 
	m_pObtainConfigListener = pObtainConfigListener; 
	UpdateGetChallengeXPConfig(); 
}

void CChallengeManager::RemoveObtainOnlineConfigListener()
{
	m_pObtainConfigListener = NULL; 
}

void CChallengeManager::UpgradeSquadChallengeToNextProgressionTier( CChallenge& challenge ) 
{
	SetupSquadChallengeProgressionTier(challenge);
	RefreshSquadChallengeTargetAndXP(challenge); 
}

void CChallengeManager::AddedSquaddie( CryUserID userId )
{
	// If this user is already present in the lobby we can send out the squad challenge asap.
	// otherwise we need to wait until the friends list gets updated, so the data we require is available. 
	CSquadManager* pSquadManager = g_pGame->GetSquadManager();
	CRY_ASSERT(pSquadManager);

	const bool bIsSquaddie		 = pSquadManager->IsSquadMateByUserId(userId);
	const bool bIsInActiveGame = CPersistantStats::GetInstance()->IsInGame();
	const bool bSquadLeader		 = pSquadManager->InCharge();

	bool bExistingLobbyMember = false; 
	const SSessionNames &lobbySessionNames = g_pGame->GetGameLobby()->GetSessionNames();
	unsigned int numPlayers								 = lobbySessionNames.Size();

	for (unsigned int i = 0; i < numPlayers; ++i) 
	{
		const SSessionNames::SSessionName &player = lobbySessionNames.m_sessionNames[i];
		if(player.m_userId == userId && player.m_bFullyConnected)
		{
			bExistingLobbyMember = true;
			break;
		}
	}
	
	
	if(bIsSquaddie && bSquadLeader)
	{
		if(!bExistingLobbyMember && !bIsInActiveGame)
		{
			// Do a full re-evaluation of challenge target + xp, but only when full sessionName details are ready (when ::UpdatedFriendsList() callback is hit)
			m_bNewSquaddiesToBrief = true; 
		}
		else
		{
			if(bIsInActiveGame)
			{ 
				CHALLENGE_DEBUG_INFO("[AddedSquaddie] - Nothing to change. challenge is LOCKED in target + xp. Just tell this one person" );
				SetSquadChallengeForSquaddie(userId);
			}
			else
			{
				CHALLENGE_DEBUG_INFO("[AddedSquaddie] - Challenge may be updated, and we have all session name details. reevaluate." );
				SetSquadChallengeForAllSquaddies(); 
			}
		}
	}
}

// Same as 'left squad' event? or are they local only?
void CChallengeManager::RemovedSquaddie( CryUserID userId )
{
	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	bool bSquadLeader = pSquadManager ? pSquadManager->InCharge() : true;
	bool bHaveSquadMates = pSquadManager ? pSquadManager->HaveSquadMates() : false;
	bool bInActiveGame =  CPersistantStats::GetInstance()->IsInGame(); 

	CHALLENGE_DEBUG_INFO("[RemovedSquaddie] - SquadLeader[ %s ] InActiveGame[ %s ]", TO_STR(bSquadLeader), TO_STR(bInActiveGame) );

	// If other squadmates should update challenge target + xp... 
	if(bHaveSquadMates)
	{
		if(!CPersistantStats::GetInstance()->IsInGame())
		{
			if(bSquadLeader)
			{
				CHALLENGE_DEBUG_INFO("[RemovedSquaddie] - AS SQUAD LEADER - updating all other squaddies with revised challenge brief, as we arent in a game yet - no challenge lock" );
				SetSquadChallengeForAllSquaddies(); 
			}
		}
#ifndef _RELEASE
		else
		{
			CHALLENGE_DEBUG_INFO("[RemovedSquaddie] - AS SQUAD LEADER - in game.. so challenge locked and still have squadmates - nothing changes" );
		}
#endif //#ifndef _RELEASE

	}
	else
	{
		CHALLENGE_DEBUG_INFO("[RemovedSquaddie] - Squaddie removed, and we no longer have squad mates! removing squad challenges" );
		m_playerChallengeCard.RemoveSquadChallenges(); 
	}
	
}

void CChallengeManager::SquadLeaderChanged( CryUserID oldLeaderId, CryUserID newLeaderId )
{
	unsigned int localPlayerControllerDeviceIndex = g_pGame->GetExclusiveControllerDeviceIndex();
	CryUserID localUserId								= gEnv->pLobby->GetLobbyService()->GetUserID(localPlayerControllerDeviceIndex);

	// If new squad leader not in the game with us.. goodbye squad challenges
	// If he is another member in the same game... nothing to worry about
	if(localUserId != newLeaderId) 
	{
		// Is the new squad leader in game with us?
		bool bSquadLeaderIsInGame = false;
		const SSessionNames &sessionNames = g_pGame->GetGameLobby()->GetSessionNames();
		unsigned int numPlayers			  = sessionNames.Size();

		for (unsigned int i = 1; i < numPlayers; ++i) // start at 1 since 0 is local player
		{
			const SSessionNames::SSessionName &player = sessionNames.m_sessionNames[i];
			if(player.m_userId == newLeaderId)
			{
				bSquadLeaderIsInGame = true; 
				break; 
			}
		}

		// If new squad leader not in the lobby with us.. goodbye squad challenges
		// If he is another member in the same game... nothing to worry about
		if(newLeaderId != CryUserInvalidID)
		{
			if(!bSquadLeaderIsInGame) 
			{
				m_playerChallengeCard.RemoveSquadChallenges();
				CHALLENGE_DEBUG_INFO("[SquadLeaderChanged] - SquadLeader[ %s ] not in game - removing squad challenges", newLeaderId.get()->GetGUIDAsString().c_str() );
			}
	#ifndef _RELEASE
			else
			{
				CHALLENGE_DEBUG_INFO("[SquadLeaderChanged] - SquadLeader[ %s ] IS IN game - keeping existing squad challenges", newLeaderId.get()->GetGUIDAsString().c_str() );
			}
	#endif //#ifndef _RELEASE
		}
		else
		{
			m_playerChallengeCard.RemoveSquadChallenges();
			CHALLENGE_DEBUG_INFO("[SquadLeaderChanged] - SquadLeader[ INVALID USER ID ] - removing challenges" );
		}

	}
	else
	{
		CSquadManager *pSquadManager = g_pGame->GetSquadManager();
		bool bHaveSquadMates = pSquadManager ? pSquadManager->HaveSquadMates() : false;

		// We are squad leader
		if(bHaveSquadMates)
		{
			CHALLENGE_DEBUG_INFO("[SquadLeaderChanged] - SquadLeader[ %s ] IS US! - keeping existing squad challenges", newLeaderId.get()->GetGUIDAsString().c_str() );
		}
		else
		{
			m_playerChallengeCard.RemoveSquadChallenges();
			CHALLENGE_DEBUG_INFO("[SquadLeaderChanged] - SquadLeader us, but no squad mates - removing challenges" );
		}
	}
}

// These events are all for the LOCAL USER
void CChallengeManager::SquadEvent( ISquadEventListener::ESquadEventType eventType )
{
	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	bool bSquadLeader = pSquadManager ? pSquadManager->InCharge() : true;
	bool bInActiveGame =  CPersistantStats::GetInstance()->IsInGame(); 
	bool bInLobby = (g_pGame->GetGameLobby() != NULL);
	bool bHaveSquadMates = pSquadManager ? pSquadManager->HaveSquadMates() : false;

	CHALLENGE_DEBUG_INFO("[SquadEvent] - SquadEvent[ %d ] to be handled", eventType );

	switch (eventType)
	{
	case eSET_CreatedSquad:
		{
			CHALLENGE_DEBUG_INFO("[SquadEvent] - SquadEvent[ %d ] - eSET_CreatedSquad ", eventType );
			if(bSquadLeader && bHaveSquadMates)	
			{
				if(!bInActiveGame && bInLobby)
				{
					SetSquadChallengeForAllSquaddies(); 
				}
			}
		}
		break;
	case eSET_MigratedSquad:
		{
			CHALLENGE_DEBUG_INFO("[SquadEvent] - SquadEvent[ %d ] - eSET_MigratedSquad ", eventType );
			// Unsure.. is this going directly from squad A to squad B?
		}
		break;
	case eSET_LeftSquad:
		{
			CHALLENGE_DEBUG_INFO("[SquadEvent] - SquadEvent[ %d ] - eSET_LeftSquad - REMOVING SQUAD CHALLENGES ", eventType );
			m_playerChallengeCard.RemoveSquadChallenges();
		}
		break;
	case eSET_JoinedNewSession:
		{
			CHALLENGE_DEBUG_INFO("[SquadEvent] - SquadEvent[ %d ] - eSET_JoinedNewSession ", eventType );
			CHALLENGE_DEBUG_INFO("[SquadEvent] - eSET_JoinedNewSession - SquadLeader[ %s ] - ActiveGame[ %s ] - InLobby[ %s ]", TO_STR(bSquadLeader), TO_STR(bInActiveGame), TO_STR(bInLobby) );
			if(bSquadLeader && bHaveSquadMates)
			{
				if(!bInActiveGame && bInLobby)
				{
					CHALLENGE_DEBUG_INFO("[SquadEvent] - SquadEvent[ %d ] - eSET_JoinedNewSession  - Calling Refresh squad target and xp + sending to others!", eventType );
					SetSquadChallengeForAllSquaddies(); 
				}
			}
		}
		break;
	}
}

void CChallengeManager::SetSquadChallengeForAllSquaddies()
{
	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	bool bSquadLeader = pSquadManager ? pSquadManager->InCharge() : true;
	bool bInActiveGame =  CPersistantStats::GetInstance()->IsInGame(); 

	const CChallenge* pChallenge = m_playerChallengeCard.GetActiveSquadChallenge(); 
	if(!bInActiveGame)
	{
		m_playerChallengeCard.RefreshSquadChallengeTargetAndXP(); 
	}

	// Send to all squadmates that are present in the lobby!
	if(bSquadLeader && (!pChallenge || pChallenge->Enabled()))
	{
		const SSessionNames* pSquadSessionNames = pSquadManager->GetSessionNames();
		CRY_ASSERT(pSquadSessionNames); 
		CRY_ASSERT(!pSquadSessionNames->m_sessionNames.empty()); 

		uint8 numSquaddies = static_cast<uint8>(pSquadSessionNames->m_sessionNames.size()); 
		for (unsigned int i = 0; i < numSquaddies; ++i)
		{
			const SSessionNames::SSessionName &squadSessionName = pSquadSessionNames->m_sessionNames[i];
			if(!squadSessionName.m_isDedicated)
			{
				SetSquadChallengeForSquaddie(squadSessionName.m_userId);
			}
		}
	}
}

void CChallengeManager::SetSquadChallengeForSquaddie(CryUserID userId)
{
	
	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	bool bSquadLeader = pSquadManager ? pSquadManager->InCharge() : true;

	// Send to the single specified user
	if(bSquadLeader)
	{
		CGameLobby *pGameLobby = g_pGame->GetGameLobby();
		if (pGameLobby)
		{
			SCryMatchMakingConnectionUID conUID;
			if(pGameLobby->GetConnectionUIDFromUserID(userId,conUID))
			{
				if(!pGameLobby->IsLocalChannelUser(conUID.m_uid))
				{
					CHALLENGE_DEBUG_INFO("[SetSquadChallengeForSquaddie] /////////// - Sending squad challenge to Squaddie [ %s ] /////////", userId.get()->GetGUIDAsString().c_str());
					pGameLobby->OnSquadChallengeChosen(conUID.m_uid); // send to specific client by connUID
				}
			}
		}
	}
}

void CChallengeManager::ResetSquadChallenge( CChallenge* pChallenge )
{
	if(pChallenge)
	{
		SRewards& rewards = pChallenge->m_rewards; 
		const int rewardsCount  = rewards.m_rewards.size(); 
		for(int i = 0; i < rewardsCount; i++)
		{
			SReward& reward = rewards.m_rewards[i]; 

			// Setup the random quantity of xp on this challenge
			if(reward.m_type == eRT_XP)
			{
				if(!m_squadChallengeProgressionTiers.empty())
				{
					reward.m_pParam = &m_xpConfig.baseSquadXP[eCD_Easy];
				}
				else
				{
					reward.m_pParam = NULL; 
				}
			}
		}

		pChallenge->m_numCompletions = 0; 
		if(!m_squadChallengeProgressionTiers.empty())
		{
			pChallenge->m_currentProgressionTier = *m_squadChallengeProgressionTiers.begin(); 
			pChallenge->m_currentProgressionTier.m_prevTarget = 0; 
		}
	}
}

void CChallengeManager::WriteSquadChallengeProgressPacket( CCryLobbyPacket& packet, bool bBouncePacket, const SCryMatchMakingConnectionUID& bounceUID ) const
{
	CHALLENGE_DEBUG_INFO("[WriteSquadChallengeProgressPacket] - about to write eGUPD_NotifyRemoteSquadChallengeProgressGained packet ");

	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	bool bSquadLeader = pSquadManager ? pSquadManager->InCharge() : true;
	const CChallenge* pSquadChallenge = m_playerChallengeCard.GetActiveSquadChallenge(); 
	if(pSquadChallenge)
	{
		const uint32 MaxBufferSize = CryLobbyPacketHeaderSize + (1 * CryLobbyPacketUINT8Size) + (bBouncePacket ? CryLobbyPacketConnectionUIDSize : 0);
		if (packet.CreateWriteBuffer(MaxBufferSize))
		{
			if (bBouncePacket)
			{
				packet.StartWrite(eGUPD_ServerBounceSquadChallengeProgressToTarget, true); 
				packet.WriteConnectionUID(bounceUID);
			}
			else
			{
				packet.StartWrite(eGUPD_NotifyRemoteSquadChallengeProgressGained, true); 
			}

			if(bSquadLeader)
			{
				CHALLENGE_DEBUG_INFO("[WriteSquadChallengeProgressPacket] - SQUAD LEADER - Writing ABSOLUTE PROGRESS <%u> ", pSquadChallenge->GetProgress());

				// If squad leader.. we write ABSOLUTE PROGRESS VALUE To all squaddies (i.e. grand total local + remote)
				packet.WriteUINT8(pSquadChallenge->GetProgress()); 
			}
			else
			{
				CHALLENGE_DEBUG_INFO("[WriteSquadChallengeProgressPacket] - SQUADDIE - Writing DELTA PROGRESS to squad leader <%u> ", pSquadChallenge->m_localProgressGainedThisFrame);

				// If squad member.. we write DELTA local progress to squad leader
				// NOTE : CHECK THIS IS STILL VALID (is callback to write delayed etc)
				packet.WriteUINT8(pSquadChallenge->m_localProgressGainedThisFrame); 
			}
		}
	}

}

void CChallengeManager::ReadSquadChallengeProgressPacket( CCryLobbyPacket& packet )
{
	// Validity checks
	CHALLENGE_DEBUG_INFO("[ReadSquadChallengePacket]: reading eGUPD_NotifySquadChallengeProgress");
	CRY_ASSERT_MESSAGE(packet.GetReadBuffer() != NULL, "[Challenge Manager: ReadSquadChallengeProgressPacket] - No packet data");
	const uint32 packetType = packet.StartRead();
	CRY_ASSERT_MESSAGE(packetType == eGUPD_NotifyRemoteSquadChallengeProgressGained, "[Challenge Manager: ReadSquadChallengeProgressPacket] - wrong packet type!");

	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	bool bSquadLeader = pSquadManager ? pSquadManager->InCharge() : true;
	bool bHaveSquadMates = pSquadManager ? pSquadManager->HaveSquadMates() : false;

	// represents absolute total (e.g. remote + local xp must == this)
	uint8 readProgressVal = packet.ReadUINT8(); 

	CChallenge* pCurrSquadChallenge = m_playerChallengeCard.GetActiveSquadChallenge(); 
	if(pCurrSquadChallenge && pCurrSquadChallenge->Enabled())
	{
		if(bSquadLeader)
		{
			CHALLENGE_DEBUG_INFO("[ReadSquadChallengeProgressPacket] - SQUAD LEADER - Reading DELTA progress <%u>, adding to our current remote progress <%u> for new total <%u> ", readProgressVal, pCurrSquadChallenge->m_remoteProgressTowardsTarget, pCurrSquadChallenge->m_remoteProgressTowardsTarget + readProgressVal);

			// If squad leader we READ a DELTA progress.. Add it to our current remote progress, THEN
			pCurrSquadChallenge->m_remoteProgressTowardsTarget += readProgressVal;

			// Send new ABSOLUTE progress to all squaddies
			SquadLeader_UpdateSquaddiesRemoteChallengeProgress(); 
		}
		else
		{
			// If squaddie, we read an ABSOULTE progress value and overwrite any current value we have
			uint8 localProgress  = pCurrSquadChallenge->GetProgress() - pCurrSquadChallenge->m_remoteProgressTowardsTarget; 
			CHALLENGE_DEBUG_INFO("[ReadSquadChallengeProgressPacket] - SQUADDIE - Reading ABSOLUTE  progress [ %u ], local Progress [ %u ], old Remote Progress [ %u ], new remote progress [ %u ], new total [ %u ] ", readProgressVal, localProgress, pCurrSquadChallenge->m_remoteProgressTowardsTarget, readProgressVal - localProgress, (readProgressVal - localProgress) + localProgress);
			pCurrSquadChallenge->m_remoteProgressTowardsTarget = readProgressVal - localProgress; 
		}
	}
}

void CChallengeManager::NotifyClientMadeProgressInSquadChallenge( const CChallenge& challenge, uint8 progressMade )
{
	CRY_ASSERT(challenge.GetType() == eCT_Squad && progressMade > 0);

	if(CanProgressChallenges())
	{
		CHALLENGE_DEBUG_INFO("[NotifyClientMadeProgressInSquadChallenge] - Local client has made progress[%u] in current squad challenge[%s]", progressMade, CHUDUtils::LocalizeString(challenge.m_name.c_str()) );

		CSquadManager *pSquadManager = g_pGame->GetSquadManager();
		bool bSquadLeader = pSquadManager ? pSquadManager->InCharge() : true;
		bool bHaveSquadMates = pSquadManager ? pSquadManager->HaveSquadMates() : false; 

		CHALLENGE_DEBUG_INFO("[NotifyClientMadeProgressInSquadChallenge] - IsSquadleader[%s] HaveSquadMates[%s]",bSquadLeader ? "TRUE" : "FALSE", bHaveSquadMates ? "TRUE" : "FALSE" );
		if(bSquadLeader)
		{	
			if(bHaveSquadMates)
			{
				// If we are squad leader, feed to everyone else!
				CHALLENGE_DEBUG_INFO("[NotifyClientMadeProgressInSquadChallenge] - SQUAD LEADER - Sending Happy news to other squaddies" );
				SquadLeader_UpdateSquaddiesRemoteChallengeProgress();
			}
		}
		else
		{
			// if we are NOT the squad leader.. then tell the squad leader.. so he can pass on the good news!
			CHALLENGE_DEBUG_INFO("[NotifyClientMadeProgressInSquadChallenge] - SQUADDIE -  Sending Happy news to other squad leader" );
			Squaddie_NotifySquadLeaderToUpdateRemoteChallengeProgress(); 
		}
	}
}

void CChallengeManager::SquadLeader_UpdateSquaddiesRemoteChallengeProgress() 
{
	// Send message to all squadmates to update challenge progress - send ABSOLUTE VALUE!
	CSquadManager* pSquadManager = g_pGame->GetSquadManager();
	CRY_ASSERT(pSquadManager);

	const SSessionNames* pSquadSessionNames = pSquadManager->GetSessionNames();
	CRY_ASSERT(pSquadSessionNames); 
	CRY_ASSERT(!pSquadSessionNames->m_sessionNames.empty()); 

	uint8 numSquaddies = static_cast<uint8>(pSquadSessionNames->m_sessionNames.size()); 
	for (unsigned int i = 0; i < numSquaddies; ++i)
	{
		const SSessionNames::SSessionName &squadSessionName = pSquadSessionNames->m_sessionNames[i];
		if(!squadSessionName.m_isDedicated)
		{
			UpdateRemoteSquadChallengeProgressForSquaddie(squadSessionName.m_userId);
		}
	}
}


// NOTE - Send increment TO squad leader, but squad leader sends out ABSOLUTE value (to fix any discrepancies that could creep in!!!)
void CChallengeManager::UpdateRemoteSquadChallengeProgressForSquaddie(CryUserID userId) 
{
	// Send to the single specified user
	CGameLobby *pGameLobby = g_pGame->GetGameLobby();
	if (pGameLobby)
	{
		SCryMatchMakingConnectionUID conUID;
		if(pGameLobby->GetConnectionUIDFromUserID(userId,conUID))
		{
			if(!pGameLobby->IsLocalChannelUser(conUID.m_uid))
			{
				pGameLobby->OnSquadChallengeProgressGained(conUID.m_uid); // send to specific client by connUID
			}
		}
	}
}

void CChallengeManager::Squaddie_NotifySquadLeaderToUpdateRemoteChallengeProgress() 
{
	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	bool bSquadLeader = pSquadManager ? pSquadManager->InCharge() : true;
	CRY_ASSERT(!bSquadLeader);

	UpdateRemoteSquadChallengeProgressForSquaddie(pSquadManager->GetSquadLeader());
}

void CChallengeManager::OnNewSquadChallengeChosen()
{
	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	bool bSquadLeader = pSquadManager ? pSquadManager->InCharge() : true;
	bool bHaveSquadMates = pSquadManager ? pSquadManager->HaveSquadMates() : false; 
	if(bSquadLeader && bHaveSquadMates)
	{
		SetSquadChallengeForAllSquaddies();
	}
}

void CChallengeManager::UpdatedFriendsList()
{
	// At THIS point all friend user data is present and correct (e.g. eUD_Rank etc ). 
	// If we had any squaddies that we added recently, we now have all the data needed to update squad challenge details correctly
	if(m_bNewSquaddiesToBrief)
	{
		CSquadManager *pSquadManager = g_pGame->GetSquadManager();
		bool bSquadLeader = pSquadManager ? pSquadManager->InCharge() : true;
		bool bHaveSquadMates = pSquadManager ? pSquadManager->HaveSquadMates() : false; 

		CHALLENGE_DEBUG_INFO("[UpdatedFriendsList] - SquadLeader[ %s ]", TO_STR(bSquadLeader) );
 
		if(bSquadLeader && bHaveSquadMates)
		{
			SetSquadChallengeForAllSquaddies();	
		}

		m_bNewSquaddiesToBrief = false; 
	}
}

void CChallengeManager::MPLoaderComplete()
{
	// We have waited as long as we possibly can for tasks to complete. We have to hand out challenges now!
	if(!m_bReattemptAcquireXPConfig)
	{
		m_playerChallengeCard.Init(this); 
	}
}
