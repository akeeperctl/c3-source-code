/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios
-------------------------------------------------------------------------
History:
- 06:05:2010		Created by Ben Parbury
*************************************************************************/

#include "StdAfx.h"
#include "SkillAssessments.h"
#include "PersistantStats.h"
#include "Network/Lobby/GameAchievements.h"
#include "Network/Lobby/GameLobbyData.h"
#include "Utility/CryWatch.h"
#include "Utility/DesignerWarning.h"
#include "HUD/HUDEventWrapper.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDTypes.h"

#include <IPlayerProfiles.h>	
#include "DogTagProgression.h"
#include "PlayerProgression.h"
#include "EquipmentLoadout.h"

#include "Utility/CryDebugLog.h"  

#include "Network/NYFeed/FeedItemUserdata.h"
#include "Network/NYFeed/NYFeedMgr.h"

#define SKILL_ASSESSMENTS_XML				((g_pGameCVars->g_EPD == 3) ? "Scripts/Progression/SkillAssessmentsBetaDemo.xml" : "Scripts/Progression/SkillAssessments.xml")

#if !defined(_RELEASE)
static int sa_debug = 0;
static int sa_debugReward = 0;
#endif

static AUTOENUM_BUILDNAMEARRAY(s_achievementNames, C3Achievement);

#define ID_LAST_TAG UINT_MAX

//---------------------------------------
CSkillAssessments::CSkillAssessments() : REGISTER_GAME_MECHANISM(CSkillAssessments)
{
	m_bReady = false;
#if !defined(_RELEASE)
	REGISTER_CVAR(sa_debug, sa_debug, 0, "Enable/Disables skill assessment debug messages");
	REGISTER_CVAR(sa_debugReward, sa_debugReward, 0, "Gives you the reward from the index");
	REGISTER_COMMAND("giveAchievement", &CSkillAssessments::CmdGiveAchievement ,VF_CHEAT, "Award an achievement based upon index");
	REGISTER_COMMAND("sa_unlock", &CSkillAssessments::CmdUnlock ,VF_CHEAT, "Unlock a skill assessment by index");
#endif
}

//---------------------------------------
CSkillAssessments::~CSkillAssessments()
{
	IConsole* pConsole = gEnv->pConsole;
	if (pConsole != NULL)
	{
		pConsole->RemoveCommand("sa_unlock");
		pConsole->RemoveCommand("giveAchievement");
		pConsole->UnregisterVariable("sa_debugReward");
		pConsole->UnregisterVariable("sa_debug");
	}

	if(IPlayerProfileManager *pProfileMan = gEnv->pGame->GetIGameFramework()->GetIPlayerProfileManager())
	{
		pProfileMan->RemoveListener(this);
	}

	CGameLobbyManager *pGameLobbyManager = g_pGame->GetGameLobbyManager();
	if(pGameLobbyManager)
	{
		pGameLobbyManager->RemoveRankedGameListener(this);
	}
}

//---------------------------------------
void CSkillAssessments::Init()
{
	m_pAssessmentReport = NULL;
	XmlNodeRef xml = GetISystem()->LoadXmlFromFile( SKILL_ASSESSMENTS_XML );
	if(xml && ((g_pGameCVars->g_EPD != 1) && (g_pGameCVars->g_EPD != 2)))
	{
		const int setCount = xml->getChildCount();

		m_sets.reserve(setCount);

		//start sequential IDs from 1, to match online layers
		m_nextGroupID = 1;

		for(int i = 0; i < setCount; i++)
		{
			XmlNodeRef node = xml->getChild(i);
			if(strcmpi(node->getTag(), "set") == 0)
			{
				InitSet(node);
			}
			else
			{
				InitUIGroupRewards(node);
			}
		}

		//init any sequential ids of skill assessments that have to be at the end (because they were added post launch)
		InitSequentialIdsEnd();
	}

	const bool notDedicated = !gEnv->IsDedicated();
	m_allowIter = notDedicated;
	m_assessmentIter.Init(m_sets, m_uiGroupRewards);

	if (notDedicated)
	{
		IPlayerProfileManager *pProfileMan = gEnv->pGame->GetIGameFramework()->GetIPlayerProfileManager();
		CRY_ASSERT(pProfileMan);
		if (pProfileMan)
		{
			pProfileMan->AddListener(this, true);
		}

		CGameLobbyManager *pGameLobbyManager = g_pGame->GetGameLobbyManager();
		CRY_ASSERT(pGameLobbyManager);
		if(pGameLobbyManager)
		{
			pGameLobbyManager->AddRankedGameListener(this);
		}
	}

	m_earnedAssessmentMatchVector.clear();

	m_bReady = true;
}

//---------------------------------------
void CSkillAssessments::InitSet(XmlNodeRef node)
{
	int groupCount = node->getChildCount();
	DesignerWarning(groupCount > 0, "Sets need to have at least 1 group!");
	if(groupCount > 0)
	{
		DesignerWarning(strcmpi(node->getTag(), "set") == 0, "Expected 'set' tag but found %s", node->getTag());
		DesignerWarning(node->haveAttr("name"), "Expected attribute name");

		CryFixedStringT<8> gametype = node->getAttr("gametype");
		if(!gametype.empty())
		{
#if defined(PS3) || defined(XENON)
			if((gametype == "MP" && !gEnv->bMultiplayer) || (gametype == "SP" && gEnv->bMultiplayer))
#else
			if((gametype == "MP" && !gEnv->bMultiplayer) || gametype == "SP")
#endif
				return;
		}

		SSet newSet;
		newSet.m_name = node->getAttr("name");
		newSet.m_description = node->getAttr("description");
		newSet.m_title = node->getAttr("title");
		newSet.m_uiGroupName = node->getAttr("UIGroup");

		node->getAttr("visibleInMenu", newSet.m_uiVisible);

		newSet.m_groups.reserve(groupCount);

		const int setIndex = m_sets.size();

		for(int i = 0; i < groupCount; i++)
		{
			InitGroup(&newSet, node->getChild(i), setIndex);
		}

		SRewardInfo rewardInfo;
		rewardInfo.m_type = eAUT_Set;
		rewardInfo.m_setIndex = setIndex;

		if(node->haveAttr("reward"))
		{
			InitRewards(&newSet.m_reward, node, &rewardInfo);
		}

		if(node->haveAttr("locked"))
		{
			bool locked = false;
			node->getAttr("locked", locked);
			newSet.m_lockable = locked;
			newSet.m_locked = locked;

			if(locked)
			{
				if(node->haveAttr("UnlockWith"))
				{
					newSet.m_unlockWith = node->getAttr("UnlockWith");

					if(node->haveAttr("UnlockWithType"))
					{
						const char* unlockType = node->getAttr("UnlockWithType");
						newSet.m_unlockWithType = SUnlock::GetUnlockTypeFromName(unlockType);
						DesignerWarning(newSet.m_unlockWithType != eUT_Invalid, "Invalid UnlockWithType %s on %s", unlockType, newSet.m_name.c_str());
					}
				}
				if(node->haveAttr("Reincarnation"))
				{
					node->getAttr("Reincarnation", newSet.m_reincarnation);
				}
			}
		}

		m_sets.push_back(newSet);
	}
}

//---------------------------------------
void CSkillAssessments::InitGroup(SSet* pSet, XmlNodeRef node, const int setIndex)  // Set Index is of a set not added to the set array yet
{
	int assessmentCount = node->getChildCount();

	DesignerWarning(strcmpi(node->getTag(), "group") == 0, "Expected 'group' tag but found %s", node->getTag());
	DesignerWarning(node->haveAttr("name"), "Expected attribute name");

	SGroup newGroup;
	newGroup.m_name = node->getAttr("name");
	newGroup.m_uniqueID = gEnv->pSystem->GetCrc32Gen()->GetCRC32Lowercase( newGroup.m_name ); 

	bool idEnd = false;

	node->getAttr( "idAfterMain", idEnd );

	if( !idEnd )
	{
		newGroup.m_sequentialID = m_nextGroupID++;
	}
	else
	{
		newGroup.m_sequentialID = ID_LAST_TAG;
	}

	newGroup.m_setIndex = setIndex;

	newGroup.m_assessments.reserve(assessmentCount);

	newGroup.m_toCompleteMsg = node->getAttr("toCompleteMsg");

	if(node->haveAttr("ignoreStartingValue"))
	{
		bool ignoreStartingValue = false;
		node->getAttr("ignoreStartingValue", ignoreStartingValue);
		newGroup.m_useStartingValue = !ignoreStartingValue;
	}

	InitGroupStat(&newGroup, node);
	
	const int groupIndex = pSet->m_groups.size();

	for(int i = 0; i < assessmentCount; i++)
	{
		InitAssessment(&newGroup, node->getChild(i), setIndex, groupIndex);
	}

#if !defined(_RELEASE)
	SanityCheckGroup(&newGroup);
#endif

	pSet->m_groups.push_back(newGroup);
}
//---------------------------------------
void CSkillAssessments::InitGroupStat(SGroup* pGroup, XmlNodeRef node)
{	
	DesignerWarning(node->haveAttr("stat"), "Expected attribute stat");

	TFixedString32 stat;
	stat = node->getAttr("stat");

	GetStatInfo(pGroup, stat.c_str());
#ifndef _RELEASE
	pGroup->m_debugStatName = stat.c_str();
#endif
	const bool expectParam = pGroup->m_statType == eST_Map || pGroup->m_statType == eST_DerivedIntMap || pGroup->m_statType == eST_DerivedFloatMap;

	if(expectParam)
	{
		DesignerWarning(node->haveAttr("param"), "Expected Param attribute");
		pGroup->m_param = node->getAttr("param");
	}
}

//---------------------------------------
void CSkillAssessments::InitUIGroupRewards(XmlNodeRef node)
{
	CryFixedStringT<8> gametype = node->getAttr("gametype");
	if(!gametype.empty())
	{
		if((gametype == "MP" && !gEnv->bMultiplayer) || (gametype == "SP" && gEnv->bMultiplayer))
			return;
	}

	DesignerWarning(strcmpi(node->getTag(), "UIGroupRewards") == 0, "Expected 'UIGroupRewards' tag but found %s", node->getTag());

	const int uiGroupRewards = node->getChildCount();
	m_uiGroupRewards.reserve(uiGroupRewards);

	for(int i = 0; i < uiGroupRewards; i++)
	{
		XmlNodeRef uiGroupRewardNode = node->getChild(i);

		DesignerWarning(strcmpi(uiGroupRewardNode->getTag(), "UIGroup") == 0, "Expected 'UIGroupRewards' tag but found %s", node->getTag());
		DesignerWarning(uiGroupRewardNode->haveAttr("name"), "Expected attribute name");

		SUIGroupRewards newUIGroupReward;
		newUIGroupReward.m_uiGroupName = uiGroupRewardNode->getAttr("name");

		SRewardInfo rewardInfo;
		rewardInfo.m_type = eAUT_UIGroup;
		rewardInfo.m_setIndex = m_uiGroupRewards.size();

		InitRewards(&newUIGroupReward.m_reward, uiGroupRewardNode, &rewardInfo);

		newUIGroupReward.BuildSearchList(m_sets);

		m_uiGroupRewards.push_back(newUIGroupReward);
	}
}

//---------------------------------------
void CSkillAssessments::InitSequentialIdsEnd()
{
	TSetArray::iterator setsEnd = m_sets.end();

	for( TSetArray::iterator set = m_sets.begin(); set < setsEnd; set++ )
	{
		SSet::TGroupArray::iterator groupEnd = set->m_groups.end();

		for( SSet::TGroupArray::iterator group = set->m_groups.begin(); group < groupEnd; group++ )
		{
			if( group->m_sequentialID == ID_LAST_TAG )
			{
				group->m_sequentialID = m_nextGroupID++;
			}
		}

	}
}

//---------------------------------------
void CSkillAssessments::GetStatInfo(SGroup* pSet, const char* stat)
{
	const static int k_prefixLen = 7;
	char prefix[k_prefixLen];
	GetPrefixForStat(stat, prefix, k_prefixLen);

	pSet->m_statType = GetStatTypeFromPrefix(prefix);
	GetStatFromType(pSet, stat);
}

//---------------------------------------
void CSkillAssessments::GetPrefixForStat(const char* stat, char* prefix, int len)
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

//---------------------------------------
CSkillAssessments::EStatType CSkillAssessments::GetStatTypeFromPrefix(const char* prefix)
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
void CSkillAssessments::GetStatFromType(SGroup* pGroup, const char* stat)
{
	switch(pGroup->m_statType)
	{
	case eST_Int:
		pGroup->m_iStat = CPersistantStats::GetIntStatFromName(stat);
		break;
	case eST_Float:
		pGroup->m_fStat = CPersistantStats::GetFloatStatFromName(stat);
		break;
	case eST_StreakInt:
		pGroup->m_siStat = CPersistantStats::GetStreakIntStatFromName(stat);
		break;
	case eST_StreakFloat:
		pGroup->m_sfStat = CPersistantStats::GetStreakFloatStatFromName(stat);
		break;
	case eST_Map:
		pGroup->m_miStat = CPersistantStats::GetMapStatFromName(stat);
		break;
	case eST_DerivedInt:
		pGroup->m_diStat = CPersistantStats::GetDerivedIntStatFromName(stat);
		break;
	case eST_DerivedFloat:
		pGroup->m_dfStat = CPersistantStats::GetDerivedFloatStatFromName(stat);
		break;
	case eST_DerivedIntMap:
		pGroup->m_dimStat = CPersistantStats::GetDerivedIntMapStatFromName(stat);
		break;
	case eST_DerivedFloatMap:
		pGroup->m_dfmStat = CPersistantStats::GetDerivedFloatMapStatFromName(stat);
		break;

	default:
		DesignerWarning(false, "Unable to get stat from Type '%d'", pGroup->m_statType);
		break;
	}

	DesignerWarning(pGroup->m_stat != -1, "Unable to find stat '%s'", stat);
}

#if !defined(_RELEASE)
//---------------------------------------
void CSkillAssessments::SanityCheckGroup(SGroup* pGroup)
{
	const int assessmentSize = pGroup->m_assessments.size();
	for(int i = 1; i < assessmentSize; i++)
	{
		DesignerWarning(pGroup->m_assessments[i - 1].m_target < pGroup->m_assessments[i].m_target, "Assessments targets need to be in order - otherwise won't be checked properly");
	}
}
#endif

//---------------------------------------
void CSkillAssessments::InitAssessment(SGroup* pGroup, XmlNodeRef node, const int setIndex, const int groupIndex) // Set & Group Indexes are of items not yet added to their arrays
{

	DesignerWarning(strcmpi(node->getTag(), "Assessment") == 0, ("Expected 'Assessment' tag but found %s", node->getTag()));
	DesignerWarning(node->haveAttr("name"), "Expected attribute name");
	DesignerWarning(node->haveAttr("target"), "Expected attribute target");

	SAssessment newAssessment;
	newAssessment.m_name = node->getAttr("name");
	node->getAttr("target", newAssessment.m_target);

	SRewardInfo rewardInfo;
	rewardInfo.m_type = eAUT_Assessment;
	rewardInfo.m_assessmentInfo.m_setIndex = setIndex;
	rewardInfo.m_assessmentInfo.m_groupIndex = groupIndex;
	rewardInfo.m_assessmentInfo.m_assessmentIndex = pGroup->m_assessments.size();

	InitRewards(&newAssessment.m_reward, node, &rewardInfo);

	pGroup->m_assessments.push_back(newAssessment);
}

//---------------------------------------
void CSkillAssessments::InitRewards(SRewards* pReward, XmlNodeRef node, const SRewardInfo* pRewardInfo)
{
	if(node->haveAttr("reward"))
	{
		SReward newReward;
		InitReward(&newReward, node, pRewardInfo);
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
			InitReward(&newReward, rewardNode, pRewardInfo);
			pReward->m_rewards.push_back(newReward);
		}
	}
}

//---------------------------------------
void CSkillAssessments::InitReward(SReward* pReward, XmlNodeRef node, const SRewardInfo* pRewardInfo)
{
	DesignerWarning(node->haveAttr("reward"), "Expected attribute reward");
	
	TFixedString32 rewardName;
	rewardName = node->getAttr("reward");

	pReward->m_type = GetRewardType(rewardName);

	if( pReward->m_type != eRT_Unlock )
	{
		DesignerWarning(node->haveAttr("param"), "Expected Param attribute");
	}

	if(pReward->m_type == eRT_XP)
	{
		node->getAttr("param", pReward->m_param);
	}
	else if(pReward->m_type == eRT_Achievement)
	{
		const char* achievementIdName = node->getAttr("param");
		bool ok = AutoEnum_GetEnumValFromString(achievementIdName, s_achievementNames, eC3A_NumAchievements, &pReward->m_param);
		DesignerWarning(ok, "Achievement %s not found", achievementIdName);	
	}
	else if(pReward->m_type == eRT_PerkUnlock)
	{
		DesignerWarning(node->haveAttr("perk"), "Expected Perk attribute");

		const char* perkName = node->getAttr("perk");
		EPerks perk = CPerkManager::GetInstance()->FindPerkNumberByName(perkName);
		if(perk != ePerk_Null)
		{
			int tier = 0;
			node->getAttr("param", tier);
			if(tier > CBasePerk::eTierOne && tier < CBasePerk::eTierMax)
			{
				pReward->SetPerkAndTierReward(perk, tier);
			}
			else
			{
				DesignerWarning(false, "Invalid Tier for perk '%s' - expected value be greater than %d and less than %d", perkName, CBasePerk::eTierInvalid, CBasePerk::eTierMax);
				pReward->SetPerkAndTierReward(ePerk_Null, CBasePerk::eTierInvalid);
			}
		}
		else
		{
			DesignerWarning(false, "Unable to find perk by name '%s'", perkName);
			pReward->SetPerkAndTierReward(ePerk_Null, CBasePerk::eTierInvalid);
		}
	}
	else if(pReward->m_type == eRT_Dogtag)
	{
		int dogtagId = 0;
		int dogtagStyle = CDogtag::SStyle::nanosuit; //most assessments dog tags are in nanosuit cat, i think
		const char* dogtagUnlockStr = node->getAttr( "param" );

		if( CDogTagProgression* pDogtags = CDogTagProgression::GetInstance() )
		{
			pDogtags->GetStyleIdFromUnlockName( dogtagUnlockStr, dogtagStyle, dogtagId, NULL, 0 );
			
			pReward->SDogtagUnlock.m_dtId = dogtagId;
			pReward->SDogtagUnlock.m_dtStyle = dogtagStyle;

			DesignerWarning( dogtagId >= 0 && dogtagId < DTP_MAX_DOGTAGS_PER_STYLE, "Dogtag param should be between 0 and %d", DTP_MAX_DOGTAGS_PER_STYLE );
			DesignerWarning( dogtagStyle >= 0 && dogtagStyle < CDogtag::SStyle::NUM, "Dogtag dt_style should be between 0 and %d", CDogtag::SStyle::NUM );
		}
	
	}
	else if(pReward->m_type == eRT_HUDMessage)
	{
		// param holds an int, to be inserted into the string as a parameter
		if(!node->getAttr("param", pReward->m_param))
			pReward->m_param = -1;
	}
	else if( pReward->m_type == eRT_Unlock )
	{
		DesignerWarning( node->getChildCount(), "Missing unlock sub node for skill assessment reward" );
		XmlNodeRef unlockNode = node->getChild( 0 );

		pReward->m_param = m_unlocks.size();

		SUnlock unlock( unlockNode, 0 );
		m_unlocks.push_back( unlock );

		if (pRewardInfo)
		{
			m_unlocksInfo.push_back(*pRewardInfo);
		}
		else
		{
			// Push an invalid info
			m_unlocksInfo.push_back(SRewardInfo());
		}

		CRY_ASSERT(m_unlocks.size()==m_unlocksInfo.size());	// List must both match
	}
}

//---------------------------------------
CSkillAssessments::ERewardType CSkillAssessments::GetRewardType(const char* rewardName)
{
	if(strcmpi("XP", rewardName) == 0)
	{
		return eRT_XP;
	}
	else if(strcmpi("Achievement", rewardName) == 0)
	{
		return eRT_Achievement;
	}
	else if(strcmpi("PerkUnlock", rewardName) == 0)
	{
		return eRT_PerkUnlock;
	}
	else if(strcmpi("Dogtag", rewardName) == 0)
	{
		return eRT_Dogtag;
	}
	else if(strcmpi("Null", rewardName) == 0)
	{
		return eRT_Null;
	}
	else if(strcmpi("AttachmentToken", rewardName) == 0)
	{
		return eRT_AttachmentToken;
	}
	else if(strcmpi("Unlock", rewardName) == 0)
	{
		return eRT_Unlock;
	}
	else if(strcmpi("HUDMessage", rewardName) == 0)
	{
		return eRT_HUDMessage;
	}

	DesignerWarning(false, "Unknown reward type '%s'", rewardName);

	return eRT_Invalid;
}

//---------------------------------------
const CSkillAssessments::SGroup* CSkillAssessments::GetGroupByUniqueID( uint32 id ) const
{
	const int setCount = m_sets.size();
	for( int iSet = 0; iSet < setCount; ++iSet )
	{
		const SSet& set = m_sets[ iSet ];
		const int groupCount = set.m_groups.size();
		for( int iGroup = 0; iGroup < groupCount; ++iGroup )
		{
			if( set.m_groups[ iGroup ].GetUniqueId() == id )
			{
				return & set.m_groups[ iGroup ];
			}
		}
	}

	return NULL;
}


//---------------------------------------
CSkillAssessments::SSet::SSet()
{
	m_name = "invalid";
	m_unlockWith = "";
	m_unlockWithType = eUT_Invalid;
	m_locked = false;
	m_lockable = false;
	m_newDisplay = false;
	m_completed = false;
	m_uiVisible = true;
	m_reincarnation = false;
}

//---------------------------------------
void CSkillAssessments::SSet::UpdateSet(bool reward)
{
	if(!m_completed && m_reward.IsValid() && IsComplete())
	{
		g_pGame->GetSkillAssessments()->m_earnedAssessmentMatchVector.push_back( SEarnedAssessmentMatch( m_name, "", (m_uiGroupName.empty() ? m_name : m_uiGroupName), m_description, "", eEAS_Set, &m_reward ) );
		g_pGame->GetSkillAssessments()->Rewards(&m_reward, reward, m_name.c_str());
		m_completed = true;
	}
}

//---------------------------------------
bool CSkillAssessments::SSet::IsComplete() const
{
	const int groupSize = m_groups.size();
	for(int j = 0; j < groupSize; j++)
	{
		if(!m_groups[j].IsComplete())
		{
			return false;
		}
	}

	return true;
}

//---------------------------------------
CSkillAssessments::SGroup* CSkillAssessments::SSet::FindGroup(const char* name)
{
	const int groupIdx = FindGroupIdx(name);
	if (groupIdx >= 0)
	{
		return &m_groups[groupIdx];
	}

	return NULL;
}

//---------------------------------------
int CSkillAssessments::SSet::FindGroupIdx(const char* name) const
{
	const int groupCount = m_groups.size();
	for(int i = 0; i < groupCount; i++)
	{
		const SGroup* pGroup = &m_groups[i];
		if(strcmpi(pGroup->m_name, name) == 0)
		{
			return i;
		}
	}

	CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "Unable to find SkillAssessment Group called '%s'", name);
	return -1;
}

//---------------------------------------
void CSkillAssessments::SSet::Reincarnate()
{
  const int groupCount = m_groups.size();
  for(int i = 0; i < groupCount; i++)
  {
    m_groups[i].Reincarnate();
  }
}

//---------------------------------------
CSkillAssessments::SGroup::SGroup()
{
	m_name = "invalid";
	m_uniqueID = 0;
	m_sequentialID = 0;
	m_setIndex = 0;
	m_param = "invalid";
	m_statType = eST_Invalid;
	m_stat = -1;
	m_startingValue = 0;
	m_useStartingValue = true;
}

//---------------------------------------
bool CSkillAssessments::SGroup::IsComplete(const SAssessment* pAssessment) const
{
	const int progress = GetProgress();
	return progress >= pAssessment->m_target;
}

//---------------------------------------
//All Assessments complete
bool CSkillAssessments::SGroup::IsComplete() const
{
	const int assessmentSize = m_assessments.size();
	for(int i = 0; i < assessmentSize; i++)
	{
		if(!m_assessments[i].m_completed)
		{
			return false;
		}
	}

	return true;
}

//---------------------------------------
void CSkillAssessments::SGroup::UnlockStreak()
{
	CRY_ASSERT(IsStreakStat());
	CPersistantStats* pPersistantStats = CPersistantStats::GetInstance();
	CRY_ASSERT(pPersistantStats);
	if(m_stat != -1)
	{
		switch(m_statType)
		{
		case eST_StreakInt:
			pPersistantStats->ResetStat(m_siStat);
			break;
		case eST_StreakFloat:
			pPersistantStats->ResetStat(m_sfStat);
			break;
		}
	}
}

//---------------------------------------
int CSkillAssessments::SGroup::GetCurrentStat() const
{
	CPersistantStats* pPersistantStats = CPersistantStats::GetInstance();
	CRY_ASSERT(pPersistantStats);
	if(m_stat != -1)	//stat index is valid
	{
		switch(m_statType)
		{
		case eST_Int:
			return pPersistantStats->GetStat(m_iStat);
		case eST_Float:
			return (int) pPersistantStats->GetStat(m_fStat);
		case eST_StreakInt:
			return pPersistantStats->GetStatThisSession(m_siStat);	//Streaks use current session (as they have to start at zero)
		case eST_StreakFloat:
			return (int) pPersistantStats->GetStatThisSession(m_sfStat);	//Streaks use current session (as they have to start at zero)
		case eST_Map:
			return pPersistantStats->GetStat(m_param.c_str(), m_miStat);
		case eST_DerivedInt:
			return pPersistantStats->GetDerivedStat(m_diStat);
		case eST_DerivedFloat:
			return (int) pPersistantStats->GetDerivedStat(m_dfStat);
		case eST_DerivedIntMap:
			return pPersistantStats->GetDerivedStat(m_param.c_str(), m_dimStat);
		case eST_DerivedFloatMap:
			return (int) pPersistantStats->GetDerivedStat(m_param.c_str(), m_dfmStat);

		default:
			CRY_ASSERT_MESSAGE(false, "Unable to get current stat from Type");
			break;
		}
	}

	return 0;
}

//---------------------------------------
int CSkillAssessments::SGroup::GetProgress() const
{
	return !IsStreakStat() ? GetNonStreakProgress() : GetStreakProgress();
}

//---------------------------------------
int CSkillAssessments::SGroup::GetNonStreakProgress() const
{
	CRY_ASSERT(!IsStreakStat());

	if(m_useStartingValue)
	{
		return GetCurrentStat() - m_startingValue;
	}
	else
	{
		return GetCurrentStat();
	}
}

//---------------------------------------
int CSkillAssessments::SGroup::GetStreakProgress() const
{
	CRY_ASSERT(IsStreakStat());
	return m_maxStreakValue;	//this is updated in UpdateAssessments
}

CSkillAssessments::SAssessment* CSkillAssessments::SGroup::FindAssessment(const char* name)
{
	const int assessmentSize = m_assessments.size();
	for(int i = 0; i < assessmentSize; i++)
	{
		if(strcmpi(m_assessments[i].m_name, name) == 0)
		{
			return &m_assessments[i];
		}
	}

	return NULL;
}

//---------------------------------------
int CSkillAssessments::SGroup::GetLastCompletedAssessment() const
{
	const int assessmentSize = m_assessments.size();
	for(int i = 0; i < assessmentSize; i++)
	{
		if (m_assessments[i].m_completed)
		{
			if ((i+1>=assessmentSize) || !m_assessments[i+1].m_completed)
			{
				return i;
			}
		}
	}

	return -1;	// None complete
}

//---------------------------------------
void CSkillAssessments::SGroup::UpdateAssessments( bool reward, bool sendToFeed )
{
	CSkillAssessments *pSkillAssessments = g_pGame->GetSkillAssessments();
	CryFixedStringT<32> target;

	//your stat was hopefully decremented because you got disconnected
	//To stop showing incorrect values we're going to set your starting value to your current stat
	//this will at the very least stop negative numbers in the system
	if(!IsStreakStat())	//not for streaks
	{
		const int currentStat = GetCurrentStat();
		if(currentStat < m_startingValue)
		{
			CryLog("Updating starting value for %s from %d to %d", m_name.c_str(), m_startingValue, currentStat);
			m_startingValue = currentStat;

			pSkillAssessments->AddAssessmentReport( this );
		}
	}
	//For streak stats, update the value while in game only
	//This is so when you unlock a skill assessment at the end of a game
	//you won't immediately complete it because you did it last session
	else
	{
		if(CPersistantStats::GetInstance()->IsInGame())
		{
			const int currentStat = GetCurrentStat();
			if(currentStat > m_maxStreakValue)
			{
				m_maxStreakValue = currentStat;
			}
		}
	}

	const int assessmentSize = m_assessments.size();
	for(int i = 0; i < assessmentSize; i++)
	{
		if(!m_assessments[i].m_completed)
		{
			if(IsComplete(&m_assessments[i]))
			{
				const char *pDescription=m_toCompleteMsg.c_str();
				const char *pDescriptionParam=NULL;

				if (reward)
				{
					target.Format("%d", m_assessments[i].m_target);
					pDescriptionParam = target.c_str();

					if (sendToFeed)
					{
						pSkillAssessments->NotifyFeedSkillAssessmentCompleted( m_assessments[i], this, i );
					}

					pSkillAssessments->AddAssessmentReport( this );
				}

				if (pSkillAssessments)
				{
					if (m_setIndex >= 0 && m_setIndex < (int)pSkillAssessments->GetSetCount())
					{
						const SSet *pSet = pSkillAssessments->GetSet(m_setIndex);

						pSkillAssessments->m_earnedXP = 0;
						pSkillAssessments->m_earnedAssessmentMatchVector.push_back( SEarnedAssessmentMatch( m_name, m_assessments[i].m_name, (pSet->m_uiGroupName.empty() ? pSet->m_name : pSet->m_uiGroupName), pDescription, pDescriptionParam, eEAS_Assessment, &m_assessments[i].m_reward ) );
						pSkillAssessments->Rewards(&m_assessments[i].m_reward, reward, m_name.c_str(), m_assessments[i].m_name.c_str(), pDescription, pDescriptionParam);
						pSkillAssessments->m_earnedAssessmentMatchVector.back().m_earnedXP = pSkillAssessments->m_earnedXP;
					}
				}
				m_assessments[i].m_completed = true;
			}
			else
			{
				return;
			}
		}
	}
}

//---------------------------------------
void CSkillAssessments::SGroup::Reincarnate()
{
  const int assessmentSize = m_assessments.size();
  for(int i = 0; i < assessmentSize; i++)
  {
    m_assessments[i].m_completed = false;
  }

	g_pGame->GetSkillAssessments()->AddAssessmentReport( this );
}


//---------------------------------------
void CSkillAssessments::Update(float dt)
{
	CGameRules *pGameRules = g_pGame->GetGameRules();
	if (pGameRules && !pGameRules->HasGameActuallyStarted())
	{
		return;
	}

	if(m_allowIter)
	{
		m_assessmentIter.Update(m_sets, m_uiGroupRewards);	//checks an assessments (or uiGroupReward) each frame
	}

#if !defined(_RELEASE)
	UpdateDebug();
#endif
}

//---------------------------------------
void CSkillAssessments::SetRankedGame(const bool rankedGame)
{
	m_allowIter = rankedGame;
}

//---------------------------------------
void CSkillAssessments::LoadFromProfile(IPlayerProfile* pProfile, bool online, unsigned int reason)
{
#if USE_BLAZE
	if( gEnv->bMultiplayer )
	{
		//skill assessment status is stored in stats or derivable
		return;
	}
#endif

	if(reason & ePR_Game)
	{
		const int setCount = m_sets.size();
		for(int i = 0; i < setCount; i++)
		{
			SSet* pSet = &m_sets[i];
			if(pSet->m_lockable)
			{
				pSet->m_locked = true;
				pSet->m_completed = false;

				string lockAttrName;
				lockAttrName.Format("SkillAssessment/%s/locked", pSet->m_name.c_str());
				pProfile->GetAttribute(lockAttrName.c_str(), pSet->m_locked);

				if(pSet->m_reincarnation)
				{
					if(!pSet->m_locked)
					{
						pSet->m_uiVisible = true;
					}
				}

				const size_t groupSize = pSet->m_groups.size();
				for(size_t j = 0; j < groupSize; j++)
				{
					SGroup* pGroup = &pSet->m_groups[j];
					const size_t assessmentSize = pGroup->m_assessments.size();
					for(size_t k = 0; k < assessmentSize; k++)
					{
						SAssessment* pAssessment = &pGroup->m_assessments[k];
						pAssessment->m_completed = false;
					}
					pGroup->m_startingValue = 0;

					string startingValueAttrName;
					startingValueAttrName.Format("SkillAssessment/%s/%s/startingValue", pSet->m_name.c_str(), pGroup->m_name.c_str());
					pProfile->GetAttribute(startingValueAttrName.c_str(), pGroup->m_startingValue);
				}

				
			}
			else
			{
				pSet->m_completed = false;
				const size_t groupSize = pSet->m_groups.size();
				for(size_t j = 0; j < groupSize; j++)
				{
					SGroup* pGroup = &pSet->m_groups[j];
					pGroup->m_startingValue = 0;
				}
			}
		}
	
		if(!gEnv->bMultiplayer)	//in mp this is done from the player progression (so the perk tiers are correct)
		{
			UpdateAllAssessments();
		}
	}
}

//---------------------------------------
void CSkillAssessments::SaveToProfile(IPlayerProfile* pProfile, bool online, unsigned int reason)
{
#if USE_BLAZE
	if( gEnv->bMultiplayer )
	{
		//skill assessment status is stored in stats or derivable
		return;
	}
#endif

	if(reason & ePR_Game)
	{
	  const int setCount = m_sets.size();
	  for(int i = 0; i < setCount; i++)
	  {
		  SSet* pSet = &m_sets[i];
		  if(pSet->m_lockable)
		  {
			  string lockAttrName;
			  lockAttrName.Format("SkillAssessment/%s/locked", pSet->m_name.c_str());
			  pProfile->SetAttribute(lockAttrName.c_str(), pSet->m_locked);
  
			  for(size_t j = 0; j < pSet->m_groups.size(); j++)
			  {
				  SGroup* pGroup = &pSet->m_groups[j];
  
				  string startingValueAttrName;
				  startingValueAttrName.Format("SkillAssessment/%s/%s/startingValue", pSet->m_name.c_str(), pGroup->m_name.c_str());
				  pProfile->SetAttribute(startingValueAttrName.c_str(), pGroup->m_startingValue);
			  }
		  }
	  }
	}
}

//---------------------------------------
void CSkillAssessments::Unlock(const char* name, bool isNew)
{
	SSet* pSet = FindSet(name);
	if(pSet)
	{
		UnlockInternal(pSet, isNew);
	}
}

//---------------------------------------
void CSkillAssessments::UnlockedWith(const char* name, const EUnlockType unlockType, bool isNew)
{
	if(strcmp(name, "") != 0)
	{
		CryLog( "CSkillAssessments::UnlockedWith checking %s", name );
		const int setCount = m_sets.size();
		for(int i = 0; i < setCount; i++)
		{
			SSet* pSet = &m_sets[i];
			if(pSet->m_lockable)
			{
				if(strcmpi(pSet->m_unlockWith, name) == 0 && (unlockType == pSet->m_unlockWithType || pSet->m_unlockWithType == eUT_Invalid))
				{
					UnlockInternal(pSet, isNew);
				}
			}
		}
	}
}

//---------------------------------------
void CSkillAssessments::Reincarnate()
{
	//Go through and lock all the lockable sets
	//therefore when they are unlocked again they have a starting value

	//And unlock Skill assessments for reincarnation
	const int setCount = m_sets.size();
	for(int i = 0; i < setCount; i++)
	{
		SSet* pSet = &m_sets[i];

		if(pSet->m_lockable)
		{
			pSet->m_locked = true;
			pSet->Reincarnate();

			if(pSet->m_reincarnation)
			{
				pSet->m_uiVisible = true;
				UnlockInternal(pSet,true);
			}
		}
		else
		{
			ReincarnateNonLockableSet( pSet );
		}
	}

	//mark all unlocks in array explicityly locked too
	const int unlockSize = m_unlocks.size();
	for(int i = 0; i < unlockSize; i++)
	{
		SUnlock& unlock = m_unlocks[i];
		unlock.m_unlocked = false;
	}

#if USE_BLAZE
	if( CPersistantStats* pStats = CPersistantStats::GetInstance() )
	{
		pStats->QueueSkillAssessmentsSave();
	}
#endif
}

//---------------------------------------
void CSkillAssessments::UnlockInternal(SSet* pSet, bool isNew)
{
	if(pSet->m_lockable)
	{
		if(pSet->m_locked)
		{
			CryLog( "CSkillAssessments::UnlockInternal unlocking set %s with %s", pSet->m_title.c_str(), pSet->m_unlockWith.c_str() );

			pSet->m_locked = false;
			if( isNew )
			{
				//this is newly unlocked, need to set starting value and report to online
				for(size_t j = 0; j < pSet->m_groups.size(); j++)
				{
					SGroup* pGroup = &pSet->m_groups[j];
					if(pGroup->IsStreakStat())
					{
						pGroup->UnlockStreak();
						CRY_ASSERT(pGroup->m_maxStreakValue == 0);
						pGroup->m_maxStreakValue = 0;
					}
					else
					{
						pGroup->m_startingValue = pGroup->GetCurrentStat();
					}

					AddAssessmentReport( pGroup );
				}

				pSet->m_newDisplay = true;
				if (CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance())
				{
					pPlayerProgression->AddUINewDisplayFlags(eFMBNF_SkillAssesment);
				}
			}
			//if it's not new starting value will be set soon from the last part of the profile load			
		}
	}
	else
	{
		CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "Unable to Unlock SkillAssessment '%s' because it's not lockable", pSet->m_name.c_str());
	}
}

//---------------------------------------
void CSkillAssessments::ReincarnateNonLockableSet( SSet* pSet )
{
	//similar process to unlocking, but called on sets which are always unlocked when we reincarnate (so they become fresh again)
	//don't call on hidden sets (they are for medals and don't need reincarnating
	if( ! pSet->m_lockable && pSet->m_uiVisible )
	{
		uint nGroups = pSet->m_groups.size();
		for( uint iGroup = 0; iGroup < nGroups; iGroup++ )
		{
			SGroup* pGroup = &pSet->m_groups[ iGroup ];
			if( pGroup->IsStreakStat() )
			{
				pGroup->UnlockStreak();
				CRY_ASSERT( pGroup->m_maxStreakValue == 0 );
				pGroup->m_maxStreakValue = 0;
			}
			else
			{
				pGroup->m_startingValue = pGroup->GetCurrentStat();
			}

			pGroup->Reincarnate();
		}
	}
}

//---------------------------------------
CSkillAssessments::SSet* CSkillAssessments::FindSet(const char* name)
{
	const int setIdx = FindSetIdx(name);
	if (setIdx >= 0)
	{
		return &m_sets[setIdx];
	}
	
	return NULL;
}

//---------------------------------------
const CSkillAssessments::SSet* CSkillAssessments::FindSet(const char* name) const
{
	const int setIdx = FindSetIdx(name);
	if (setIdx >= 0)
	{
		return &m_sets[setIdx];
	}

	return NULL;
}

//---------------------------------------
int CSkillAssessments::FindSetIdx(const char* name) const
{
	const int setCount = m_sets.size();
	for(int i = 0; i < setCount; i++)
	{
		const SSet* pSet = &m_sets[i];
		if(strcmpi(pSet->m_name.c_str(), name) == 0)
		{
			return i;
		}
	}

	CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "Unable to find SkillAssessment called '%s'", name);
	return -1;
}

//---------------------------------------
CSkillAssessments::SAssessmentIter::SAssessmentIter()
{
	m_iterChecksPerFrame = 1;
	m_setIndex = 0;
	m_groupIndex = 0;
}

//---------------------------------------
void CSkillAssessments::SAssessmentIter::Init(const TSetArray& sets, const TUIGroupRewardsArray &uiGroupRewards)
{
	const int uiGroupRewardsSize = uiGroupRewards.size();

	int setIterSize = 0;
	const int setCount = sets.size();
	for(int i = 0; i < setCount; i++)
	{
		const SSet& set = sets[i];
		setIterSize += set.m_groups.size();
	}

	const int iterCount = setIterSize + uiGroupRewardsSize;
	const int iterChecksPerFrame = (iterCount / 60);	//This should give us approx 2 second (60 frames) delay
	m_iterChecksPerFrame = max(1, iterChecksPerFrame);
}

//---------------------------------------
void CSkillAssessments::SAssessmentIter::Update(TSetArray& sets, TUIGroupRewardsArray &uiGroupRewards)
{
	const int setsSize = sets.size();
	if(setsSize > 0)
	{
		for(int i = 0; i < m_iterChecksPerFrame; i++)
		{
			//Process uiGroupRewards
			if(m_setIndex >= setsSize)
			{
				const int uiGroupIndex = m_setIndex - setsSize;
				uiGroupRewards[uiGroupIndex].Update(sets);

				const int uiGroupRewardCount = uiGroupRewards.size();
				//next set
				if(m_setIndex + 1 < setsSize + uiGroupRewardCount)
				{
					m_setIndex++;
				}
				else //back to first set
				{
					m_setIndex = 0;
					m_groupIndex = -1;
				}
			}
			else	//Process SkillAssessment
			{
				//next group
				if(m_groupIndex + 1 < (int)sets[m_setIndex].m_groups.size())
				{
					m_groupIndex++;
				}
				else	//next set
				{
					sets[m_setIndex].UpdateSet(true);
					m_groupIndex = 0;

					const int uiGroupRewardCount = uiGroupRewards.size();
					//next set (or continue onto uiGroupReward)
					if(m_setIndex + 1 < setsSize + uiGroupRewardCount)
					{
						m_setIndex++;
					}
					else //back to first set
					{
						m_setIndex = 0;
					}
				}

				if(m_setIndex < setsSize)
				{
					SSet& currentSet = sets[m_setIndex];
#ifndef _RELEASE
					ICVar *pCVar = gEnv->pConsole->GetCVar("pp_defaultUnlockAll");
					if(pCVar != NULL  && pCVar->GetIVal() > 0)
					{
						currentSet.m_locked = false;
					}
#endif

					if(!currentSet.m_locked)
					{
						currentSet.m_groups[m_groupIndex].UpdateAssessments(true, currentSet.m_uiVisible);
					}
				}
			}
		}
	}
}
//---------------------------------------
void CSkillAssessments::SReward::SetPerkAndTierReward(EPerks perk, int tier)
{
	CRY_ASSERT(m_type == eRT_PerkUnlock);
	SPerkUnlock.m_perkId = (int16) perk;
	SPerkUnlock.m_tier = (int16) tier;
}

//---------------------------------------
void CSkillAssessments::SReward::GetPerkAndTierReward(EPerks &perk, int &tier) const
{
	CRY_ASSERT(m_type == eRT_PerkUnlock);
	perk = (EPerks) SPerkUnlock.m_perkId;
	tier = (EPerks) SPerkUnlock.m_tier;
}

//---------------------------------------
bool CSkillAssessments::SRewards::IsValid() const
{
	const int rewardsCount = m_rewards.size();
	for(int i = 0; i < rewardsCount; i++)
	{
		if(!m_rewards[i].IsValid())
		{
			return false;
		}
	}

	return rewardsCount > 0;
}


//---------------------------------------
CSkillAssessments::SAssessment::SAssessment()
{
	m_name = "invalid";
	m_completed = false;
	m_target = 0;
}
//---------------------------------------
void CSkillAssessments::Rewards(SRewards* pReward, bool reward, const void* param /*= NULL*/, const void* param2 /*= NULL*/, const char* description/*=NULL*/, const char* descriptionParam/*=NULL*/)
{
	const int rewardsCount = pReward->m_rewards.size();
	for(int i = 0; i < rewardsCount; i++)
	{
		Reward(&pReward->m_rewards[i], reward, param, param2, description, descriptionParam);
	}
}

//---------------------------------------
void CSkillAssessments::Reward(SReward *pReward, bool reward, const void* param /*= NULL*/, const void* param2 /*= NULL*/, const char* description/*=NULL*/, const char* descriptionParam/*=NULL*/ )
{
	CRY_DEBUG_LOG(jim, "CSkillAssessments::Reward() type=%d; reward=%d; param=%s; param2=%s",	pReward->m_type, reward, param ? (char*)param : "NULL", param2 ? (char*)param2 : "NULL" );

	switch(pReward->m_type)
	{
		case eRT_XP:
			{
				if (reward)
				{
					CRY_ASSERT(param && param2);	//won't crash but will give show %1 and %2 in hud message

					const char* groupName = (const char*)param;            //Group name, e.g 'Scar Kills'
					const char* assesmentName = (const char*)param2;       //Assessment name e.g 'Recruit'
					const char* xpAwardDescription = description;
					const char* xpAwardDescriptionParam = descriptionParam;

					// moved to after so that promotions from skill assessments come in AFTER the assessment 
					const int xp = CPlayerProgression::GetInstance()->SkillAssessmentEvent(pReward->m_param);

					m_earnedXP += xp;

					SHUDEventWrapper::OnAssessmentCompleteMessage( groupName, assesmentName, xpAwardDescription, xpAwardDescriptionParam, xp );
				}
			}
			break;

		case eRT_Achievement:
			{
				if(reward)
				{
					g_pGame->GetGameAchievements()->GiveAchievement((ECrysis3Achievement)pReward->m_param);
				}
			}
			break;

		case eRT_PerkUnlock:
			{
				//TODO: do any HUD unlock ui here
				UpdatePerkAssessment(pReward);
			}
			break;

		case eRT_Dogtag:
			{			
				const char * dogtagAssessment = NULL;
				if(param2)	//if we have 2 params, 2nd one is Assessment name
				{
					dogtagAssessment = (const char*) param2;
				}
				else		//otherwise use param which should be the set name
				{
					dogtagAssessment = (const char*) param;
				}

				CRY_ASSERT(dogtagAssessment); //won't crash but will give show %1 in hud message
				// HUD message doesn't have room to fit this string in now. Just use the actual dog tag name now
				//const char* dogtagMedalName = CHUDUtils::LocalizeString( "@sa_dogtagAssessmentComplete", dogtagAssessment );
				//Don't localize here : const char* dogtagMedalName = CHUDUtils::LocalizeString( dogtagAssessment );

				if(reward)
				{
					SHUDEventWrapper::OnNewMedalMessage( dogtagAssessment, description, descriptionParam );
				}

				CDogTagProgression::GetInstance()->UnlockDogtag( (CDogtag::SStyle::EEnum)pReward->SDogtagUnlock.m_dtStyle, pReward->SDogtagUnlock.m_dtId, reward, false );
			}

		case eRT_Null:
			// dummy reward, used to mark part of the group/set as complete
			break;
		case eRT_Unlock:
			{
				//unlock the unlock from the reward param
				m_unlocks[ pReward->m_param ].Unlocked( reward );
			}
			break;
		case eRT_HUDMessage:
			{
				if(reward)
				{
					// We use the description as the overall text string, and the reward param as a
					//	parameter to insert into that string (as %1); param2 can be used as %2
					const char* assessmentName = (const char*)param2;
					CryFixedStringT<8> temp;
					if(pReward->m_param >= 0)
					{
						temp.Format("%d", pReward->m_param);
						descriptionParam = temp.c_str();
					}

					SHUDEventWrapper::DisplayInfo(eInfo_Info, 1.5f, description, descriptionParam, assessmentName);
				}
			}
			break;

		default:
			CRY_ASSERT(0);
			break;
	}
}

//---------------------------------------
void CSkillAssessments::UpdatePerkAssessment(SReward *pReward)
{
	EPerks perk = ePerk_Null;
	int tier = CBasePerk::eTierInvalid;

	pReward->GetPerkAndTierReward(perk, tier);

	if(perk != ePerk_Null && tier != CBasePerk::eTierInvalid)
	{
		CPlayerProgression::GetInstance()->PerkTierEvent(perk,tier);
	}
	else
	{
		CRY_ASSERT_MESSAGE(0, "CSkillAssessments::UpdatePerkAssessment error - Running with bad data?");
	}
}
//---------------------------------------
#if !defined(_RELEASE)
void CSkillAssessments::UpdateDebug()
{
	if(sa_debug > 0)
	{
		CryWatch("%s", m_allowIter ? "Updating" : "Not Updating - Should be a private game");
		const int setCount = m_sets.size();
		for(int i = 0; i < setCount; i++)
		{
			if(sa_debug == 1 || sa_debug - 2 == i)
			{
				SSet* pSet = &m_sets[i];
				CryWatch("Set - %s%s", CHUDUtils::LocalizeString(pSet->m_name.c_str()), pSet->m_locked ? " - Locked" : "");
				if(pSet->m_reward.IsValid())
				{
					const int rewardsCount = pSet->m_reward.m_rewards.size();
					for(int l = 0; l < rewardsCount; l++)
					{
						CryWatch(" Reward %d %d",pSet->m_reward.m_rewards[l].m_type, pSet->m_reward.m_rewards[l].m_param);
					}
				}
				for(size_t j = 0; j < pSet->m_groups.size(); j++)
				{
					SGroup* pGroup = &pSet->m_groups[j];
					CryWatch("	Group - %s value %d (%s)", CHUDUtils::LocalizeString(pGroup->m_name.c_str()), pGroup->GetCurrentStat(), pGroup->m_debugStatName.c_str());
					for(size_t k = 0; k < pGroup->m_assessments.size(); k++)
					{
						SAssessment* pAssessment = &pGroup->m_assessments[k];
						CryWatch("		Assessment %s (%d + %d) = %d %s", CHUDUtils::LocalizeString(pAssessment->m_name.c_str()), pGroup->m_startingValue, pAssessment->m_target, pGroup->m_startingValue + pAssessment->m_target, pGroup->IsComplete(pAssessment) ? " - Completed" : "");
						if(pAssessment->m_reward.IsValid())
						{
							const size_t rewardsCount = pAssessment->m_reward.m_rewards.size();
							for(size_t l = 0; l < rewardsCount; l++)
							{
								CryWatch("		Reward %d %d",pAssessment->m_reward.m_rewards[l].m_type, pAssessment->m_reward.m_rewards[l].m_param);
							}
						}
					}
				}
				CryWatch("");
			}
		}
	}

	if(sa_debugReward > 0)
	{
		int debugReward = 1;
		const int setCount = m_sets.size();
		for(int i = 0; i < setCount; i++)
		{
			SSet* pSet = &m_sets[i];
			for(size_t j = 0; j < pSet->m_groups.size(); j++)
			{
				SGroup* pGroup = &pSet->m_groups[j];
				for (size_t k = 0; k < pGroup->m_assessments.size(); k++)
				{
					SAssessment* pAssessment = &pGroup->m_assessments[k];
					if(sa_debugReward == debugReward)
					{
						if(!pAssessment->m_completed)
						{
							m_earnedXP = 0;
							m_earnedAssessmentMatchVector.push_back( SEarnedAssessmentMatch( pGroup->m_name, pAssessment->m_name, (pSet->m_uiGroupName.empty() ? pSet->m_name : pSet->m_uiGroupName), pGroup->m_toCompleteMsg, "", eEAS_Set, &pAssessment->m_reward ) );
							Rewards(&pAssessment->m_reward, true, pGroup->m_name.c_str(), pAssessment->m_name.c_str(), pGroup->m_toCompleteMsg.c_str());
							m_earnedAssessmentMatchVector.back().m_earnedXP = m_earnedXP;
							pAssessment->m_completed = true;
						}
					}
					debugReward++;
				}
			}
		}
	}
}
#endif

//---------------------------------------
//this should be done when the persistent stats have been loaded for MP
void CSkillAssessments::UpdateAllAssessments()
{
	CPersistantStats *pStats = CPersistantStats::GetInstance();
	bool wasInGame = pStats->IsInGame();
	pStats->SetInGame(true);	//So the Streaks update correctly

	const int setCount = m_sets.size();
	for(int i = 0; i < setCount; i++)
	{
		SSet* pSet = &m_sets[i];
		for(size_t j = 0; j < pSet->m_groups.size(); j++)
		{
			pSet->m_groups[j].UpdateAssessments(false,false);	//No rewards
		}
		pSet->UpdateSet(false);
	}

	pStats->SetInGame(wasInGame);
}

//---------------------------------------
//Done at the end of MP games (to update multiSession skill assessments (as they only update when the game is running))
void CSkillAssessments::GameOverUpdateAssessments()
{
	if(!m_allowIter)
	{
		return; //Don't do this in unranked matches
	}

	CRY_ASSERT(CPersistantStats::GetInstance()->IsInGame());

	const int setCount = m_sets.size();
	for(int i = 0; i < setCount; i++)
	{
		SSet* pSet = &m_sets[i];
		if(!pSet->m_locked)
		{
			for(size_t j = 0; j < pSet->m_groups.size(); j++)
			{
				pSet->m_groups[j].UpdateAssessments(true, pSet->m_uiVisible);
			}
		}
		pSet->UpdateSet(true);
	}
}
//---------------------------------------
void CSkillAssessments::GetAssessmentCountsInSet(const CSkillAssessments::SSet* pAssessmentCategory, uint32 *outCompleted, uint32 *outTotal)
{
	uint32 completed = *outCompleted;
	uint32 total = *outTotal;

	const uint32 groupCount = pAssessmentCategory->m_groups.size();
	for(size_t j = 0; j < groupCount; j++)
	{
		const CSkillAssessments::SGroup* pGroup = &pAssessmentCategory->m_groups[j];
		const uint32 assessCount = pGroup->m_assessments.size();
		for(size_t k = 0; k < assessCount; k++)
		{
			++total;

			const CSkillAssessments::SAssessment* pAssessment = &pGroup->m_assessments[k];
			if (pAssessment->m_completed)
			{
				++completed;
			}
		}
	}

	*outCompleted = completed;
	*outTotal = total;
}

//---------------------------------------
void CSkillAssessments::GetTotalAssessmentCounts(uint32 *outCompleted, uint32 *outTotal)
{
	uint32 completed = 0;
	uint32 total = 0;

	const uint32 setCount = m_sets.size();
	for(uint32 i = 0; i < setCount; i++)
	{
		SSet* pSet = &m_sets[i];
		if (pSet->m_uiVisible)	// Only visible ones, not hidden (e.g. achievements)
		{
			GetAssessmentCountsInSet(pSet, &completed, &total);
		}
	}

	*outCompleted = completed;
	*outTotal = total;
}

//---------------------------------------
void CSkillAssessments::GetAssessmentGroupCounts( uint32 *outCompleted, uint32 *outTotal )
{
	if( m_bReady )
	{
		uint32 completed = 0;
		uint32 total = 0;

		const uint32 setCount = m_sets.size();
		for( uint32 iSet = 0; iSet < setCount; ++iSet )
		{
			SSet* pSet = &m_sets[ iSet ];
			if( pSet->m_uiVisible )
			{
				const uint32 groupCount = pSet->m_groups.size();
				total += groupCount;

				for( uint32 iGroup = 0; iGroup < groupCount; ++iGroup )
				{
					const CSkillAssessments::SGroup* pGroup = &pSet->m_groups[ iGroup ];
					if( pGroup->m_assessments.back().m_completed )
					{
						++completed;
					}
				}
			}
		}

		*outCompleted = completed;
		*outTotal = total;
	}
}

//---------------------------------------
void CSkillAssessments::RemoveViewedUINewDisplays()
{
	bool hasUnviewedNewDisplays = false;

	for( unsigned int i = 0; i < m_sets.size(); i++ )
	{
		if( m_sets[i].m_newDisplay == true )
		{
			hasUnviewedNewDisplays = true;
			break;
		}
	}

	if (!hasUnviewedNewDisplays)
	{
		if (CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance())
		{
			pPlayerProgression->RemoveUINewDisplayFlags(eFMBNF_SkillAssesment);
		}
	}
}


//---------------------------------------
void CSkillAssessments::RemoveAllSetsNewDisplays()
{
	for( unsigned int i = 0; i < m_sets.size(); i++ )
	{
		if( m_sets[i].m_newDisplay == true )
		{
			m_sets[i].m_newDisplay = false;
		}
	}
}

#if !defined(_RELEASE)
//---------------------------------------
void CSkillAssessments::CmdGiveAchievement(IConsoleCmdArgs* pCmdArgs)
{
	if(pCmdArgs->GetArgCount() == 2)
	{
		if(strcmpi(pCmdArgs->GetArg(1), "all") == 0)
		{
			for(int i = 0; i < 50; i++)
			{
				SReward reward;
				reward.m_type = eRT_Achievement;
				reward.m_param = i;
				g_pGame->GetSkillAssessments()->Reward(&reward, true);
			}
			return;
		}
		int index = atoi(pCmdArgs->GetArg(1));
		SReward reward;
		reward.m_type = eRT_Achievement;
		reward.m_param = index;
		g_pGame->GetSkillAssessments()->Reward(&reward, true);
	}
	else
	{
		CryLogAlways("Usage: GiveAchievement <index>");
	}
}

//---------------------------------------
void CSkillAssessments::CmdUnlock(IConsoleCmdArgs* pCmdArgs)
{
	if(pCmdArgs->GetArgCount() == 2)
	{
		CSkillAssessments* pSkill = g_pGame->GetSkillAssessments();
		const int count = pSkill->GetSetCount();
		for(int i = 0; i < count; i++)
		{
			SSet* pUnlockSet = &pSkill->m_sets[i];
			if(strcmpi(pUnlockSet->m_name.c_str(), pCmdArgs->GetArg(1)) == 0)
			{
				if(pUnlockSet->m_lockable)
				{
					CryLogAlways("Found %s - unlocking...", pUnlockSet->m_name.c_str());
					pSkill->UnlockInternal(pUnlockSet, true);
					CryLogAlways("Unlocked");
				}
				else
				{
					CryLogAlways("Found %s - Skill assessment is not lockable", pUnlockSet->m_name.c_str());
				}
				return;
			}
		}

		CryLogAlways("Invalid skill assessment %s", pCmdArgs->GetArg(1));

	}
	else
	{
		CryLogAlways("Usage: sa_unlock <set name>");
	}
}

//---------------------------------------
void CSkillAssessments::CompleteAll()
{
	CSkillAssessments* pSkill = g_pGame->GetSkillAssessments();

	CPersistantStats* pStats = CPersistantStats::GetInstance();
	bool wasInGame = pStats->IsInGame();
	pStats->SetInGame(true);	//So streaks get updated

	const int setCount = (pSkill != NULL) ? pSkill->m_sets.size() : 0;
	for(int i = 0; i < setCount; i++)
	{
		SSet* pSet = &pSkill->m_sets[i];
		pSet->m_locked = false;
		for(size_t j = 0; j < pSet->m_groups.size(); j++)
		{
			SGroup* pGroup = &pSet->m_groups[j];

			if(pGroup->m_statType == eST_DerivedInt || pGroup->m_statType == eST_DerivedFloat || pGroup->m_statType == eST_DerivedIntMap || pGroup->m_statType == eST_DerivedFloatMap)
			{
				//devired stats need to set a different stat to complete them
				if(strcmpi("EDIMPS_GamesPlayed",pGroup->m_debugStatName) == 0)
				{
					pGroup->m_debugStatName = "EMPS_GamesWon";
				}
				else if(strcmpi("EDIPS_SupportBonus",pGroup->m_debugStatName) == 0)
				{
					pGroup->m_debugStatName = "EIPS_TeamRadar";
				}
				else if(strcmpi("EDIMPS_GamesPlayed",pGroup->m_debugStatName) == 0)
				{
					pGroup->m_debugStatName = "EMPS_GamesWon";
				}
				else if(strcmpi("EDIPS_Kills",pGroup->m_debugStatName) == 0)
				{
					pGroup->m_debugStatName = "EIPS_KillsSuitDefault";
				}
				else
				{
					CryLog("Unable to give %s", pGroup->m_debugStatName.c_str());
				}
			}

			pGroup->m_startingValue = 0;
			string debugCommand = "ps_set ";
			debugCommand.append(pGroup->m_debugStatName.c_str());

			const bool expectParam = pGroup->m_statType == eST_Map || pGroup->m_statType == eST_DerivedIntMap || pGroup->m_statType == eST_DerivedFloatMap;
			if(expectParam)
			{
				debugCommand.append(" ");
				debugCommand.append(pGroup->m_param.c_str());
			}

			debugCommand.append(" ");
			SAssessment* pAssessment = &pGroup->m_assessments[pGroup->m_assessments.size() - 1];
			debugCommand.append(string().Format("%d", pAssessment->m_target * 4).c_str());
			gEnv->pConsole->ExecuteString(debugCommand.c_str(), true, false);
		}
	}

	//these ones fail because they appear multiple times with very different targets
	gEnv->pConsole->ExecuteString("ps_set EIPS_HologramKills 25", true, false);
	gEnv->pConsole->ExecuteString("ps_set EIPS_TagAssist 250", true, false);
	gEnv->pConsole->ExecuteString("ps_set EIPS_DogtagsCollected 1000", true, false);

	for(int i = 0; i < setCount; i++)
	{
		SSet* pSet = &m_sets[i];
		for(size_t j = 0; j < pSet->m_groups.size(); j++)
		{
			pSet->m_groups[j].UpdateAssessments(true, false);
		}
		pSet->UpdateSet(true);
	}

	pStats->SetInGame(wasInGame);
}

//---------------------------------------
void CSkillAssessments::CompleteRandom( float fraction )
{
	CSkillAssessments* pSkill = g_pGame->GetSkillAssessments();

	CPersistantStats* pStats = CPersistantStats::GetInstance();
	bool wasInGame = pStats->IsInGame();
	pStats->SetInGame(true);	//So streaks get updated

	const int setCount = (pSkill != NULL) ? pSkill->m_sets.size() : 0;
	for(int i = 0; i < setCount; i++)
	{
		SSet* pSet = &pSkill->m_sets[i];
		if(pSet->m_locked == false)
		{
			for(size_t j = 0; j < pSet->m_groups.size(); j++)
			{
				SGroup* pGroup = &pSet->m_groups[j];

				SAssessment* pAssessment = &pGroup->m_assessments[pGroup->m_assessments.size() - 1];
				int targetToSet = Random((int) (pAssessment->m_target * fraction));
				if(targetToSet > pGroup->GetCurrentStat())
				{
					if(pGroup->m_statType == eST_DerivedInt || pGroup->m_statType == eST_DerivedFloat || pGroup->m_statType == eST_DerivedIntMap || pGroup->m_statType == eST_DerivedFloatMap)
					{
						//devired stats need to set a different stat to complete them
						if(strcmpi("EDIMPS_GamesPlayed",pGroup->m_debugStatName) == 0)
						{
							pGroup->m_debugStatName = "EMPS_GamesWon";
						}
						else if(strcmpi("EDIPS_SupportBonus",pGroup->m_debugStatName) == 0)
						{
							pGroup->m_debugStatName = "EIPS_TeamRadar";
						}
						else if(strcmpi("EDIMPS_GamesPlayed",pGroup->m_debugStatName) == 0)
						{
							pGroup->m_debugStatName = "EMPS_GamesWon";
						}
						else if(strcmpi("EDIPS_Kills",pGroup->m_debugStatName) == 0)
						{
							pGroup->m_debugStatName = "EIPS_KillsSuitDefault";
						}
						else
						{
							CryLog("Unable to give %s", pGroup->m_debugStatName.c_str());
						}
					}

					pGroup->m_startingValue = 0;
					string debugCommand = "ps_set ";
					debugCommand.append(pGroup->m_debugStatName.c_str());

					const bool expectParam = pGroup->m_statType == eST_Map || pGroup->m_statType == eST_DerivedIntMap || pGroup->m_statType == eST_DerivedFloatMap;
					if(expectParam)
					{
						debugCommand.append(" ");
						debugCommand.append(pGroup->m_param.c_str());
					}

					debugCommand.append(" ");
					debugCommand.append(string().Format("%d", targetToSet).c_str());
					gEnv->pConsole->ExecuteString(debugCommand.c_str(), true, false);
				}
			}
		}
	}

	for(int i = 0; i < setCount; i++)
	{
		SSet* pSet = &m_sets[i];
		if(pSet->m_locked == false)
		{
			for(size_t j = 0; j < pSet->m_groups.size(); j++)
			{
				pSet->m_groups[j].UpdateAssessments(true, pSet->m_uiVisible);
			}
			pSet->UpdateSet(true);
		}
	}

	pStats->SetInGame(wasInGame);
}

#endif //#if !defined(_RELEASE)

//---------------------------------------
CSkillAssessments::SUIGroupRewards::SUIGroupRewards()
{
	m_uiGroupName = "";
	m_completed = false;
}

//---------------------------------------
void CSkillAssessments::SUIGroupRewards::BuildSearchList(TSetArray& sets)
{
	//To save doing the strcmp at runtime, building a list of the set indicies that this is tie to
	const int setsSize = sets.size();
	for(int i = 0; i < setsSize; i++)
	{
		const SSet& currentSet = sets[i];
		if(strcmpi(m_uiGroupName, currentSet.m_uiGroupName) == 0)
		{
			m_setIndicies.push_back(i);
		}
	}
}

//---------------------------------------
void CSkillAssessments::SUIGroupRewards::Update(TSetArray& sets)
{
	if(!m_completed)
	{
		CRY_ASSERT(sets.size() > 0);
		const int setIndiciesSize = m_setIndicies.size();
		for(int i = 0; i < setIndiciesSize; i++)
		{
			const size_t index = m_setIndicies[i];

			CRY_ASSERT(index >= 0 && index < sets.size());
			
			const SSet& currentSet = sets[index];
			
			CRY_ASSERT(strcmpi(m_uiGroupName, currentSet.m_uiGroupName) == 0);

			if(!currentSet.IsComplete())
			{
				return;
			}
		}

		m_completed = true;
		if(m_reward.IsValid())
		{
			g_pGame->GetSkillAssessments()->m_earnedAssessmentMatchVector.push_back( SEarnedAssessmentMatch( m_uiGroupName, "", m_uiGroupName, "", "", eEAS_UIGroup, &m_reward ) );
			g_pGame->GetSkillAssessments()->Rewards(&m_reward, true, m_uiGroupName.c_str());
		}
	}
}

//---------------------------------------
//not used anymore - to remove?
void CSkillAssessments::DisableReward(XmlNodeRef node)
{
	DesignerWarning(strcmpi(node->getTag(), "reward") == 0, "expected reward tag");
	DesignerWarning(node->haveAttr("set"), "expected attr set");
	DesignerWarning(node->haveAttr("group"), "expected attr group");
	DesignerWarning(node->haveAttr("assessment"), "expected attr assessment");

	int setIndex = FindSetIdx(node->getAttr("set"));
	DesignerWarning(setIndex >= 0 && setIndex < m_sets.size(), "Unable to find skill assessment set %s", node->getAttr("set"));
	if(setIndex >= 0 && setIndex < (int) m_sets.size())
	{
		SSet* pSet = &m_sets[setIndex];
		if(pSet)
		{
			SGroup* pGroup = pSet->FindGroup(node->getAttr("group"));
			DesignerWarning(pGroup, "Unable to find skill assessment group %s in set %s", node->getAttr("group"), node->getAttr("set"));
			if(pGroup)
			{
				SAssessment* pAssessment = pGroup->FindAssessment(node->getAttr("assessment"));
				DesignerWarning(pAssessment, "Unable to find skill assessment assessment %s in group %s in set %s", node->getAttr("assessment"), node->getAttr("group"), node->getAttr("set"));
				if(pAssessment)
				{
					SReward disableReward;
					InitReward(&disableReward, node, NULL);

					SRewards::TRewardsArray& rewards = pAssessment->m_reward.m_rewards;
					SRewards::TRewardsArray::iterator iter = rewards.begin();
					SRewards::TRewardsArray::const_iterator iterEnd = rewards.end();
					for(; iter != iterEnd; ++iter)
					{
						SReward reward = (*iter);
						if(reward.m_param = disableReward.m_param)
						{
							if(reward.m_type == disableReward.m_type)
							{
								CryLog("Removing skill assessment reward from %s %s %s", node->getAttr("set"), node->getAttr("group"), node->getAttr("assessment"));
								rewards.erase(iter);
								return;
							}
						}
					}
				}
			}
		}
	}
}

int CSkillAssessments::GetUnlockedTokenCount( EUnlockType type, const char* paramName )
{
	int unlockedTokenCount = 0;

	const int setsSize = m_sets.size();
	for(int i = 0; i < setsSize; i++)
	{
		const SSet& currentSet = m_sets[i];
		//unlocks from set rewards
		if(currentSet.IsComplete() && currentSet.m_reward.IsValid())
		{
			unlockedTokenCount += GetUnlockedTokenCountFromRewards(currentSet.m_reward.m_rewards, type, paramName);
		}

		const int groupSize = currentSet.GetGroupCount();
		for(int j = 0; j < groupSize; j++)
		{
			const SGroup* pGroup = currentSet.GetGroup(j);
			const int assessmentCount = pGroup->GetAssessmentCount();
			for(int k = 0; k < assessmentCount; k++)
			{
				const SAssessment* pAssessment = pGroup->GetAssessment(k);
				if(pAssessment->m_completed && pAssessment->m_reward.IsValid())
				{
					//unlocks from assessments awards
					unlockedTokenCount += GetUnlockedTokenCountFromRewards(pAssessment->m_reward.m_rewards, type, paramName);
				}
			}
		}
	}

	return unlockedTokenCount;
}

void CSkillAssessments::ClearEarnedAssessmentsMatch()
{
	m_earnedAssessmentMatchVector.clear();
}

const CSkillAssessments::TEarnedAssessmentMatchVector &CSkillAssessments::GetEarnedAssessmentMatchVector() const
{
	return m_earnedAssessmentMatchVector;
}

int CSkillAssessments::GetUnlockedTokenCountFromRewards(const SRewards::TRewardsArray& rewards, EUnlockType type, const char* paramName)
{
	return 0;
}

bool CSkillAssessments::HaveUnlocked( EUnlockType type, const char* name, SPPHaveUnlockedQuery& results )
{
	bool found = false;
	const int unlockSize = m_unlocks.size();
	for( int i = 0; i < unlockSize; i++ )
	{
		const SUnlock& unlock = m_unlocks [i];
		if( unlock.m_type == type )
		{
			if( strcmpi(unlock.m_name, name) == 0 )
			{
				found = true;
				results.exists = true;
				results.reason = eUR_Assessment;

				results.unlocked = unlock.m_unlocked;
				
				if( results.unlocked == true )
				{
					//Unlock found so break. Otherwise continue as there may be multiple versions of an unlock with different parameters
					break;
				}
				else
				{
					if (results.getstring && unlock.m_type == eUT_Attachment)
					{
						SRewardInfo& rewardInfo = m_unlocksInfo[i];
						
						if (rewardInfo.m_type == eAUT_Assessment)
						{
							bool bMaxLevel = false;
							if (const CSkillAssessments::SSet * pSet = GetSet(rewardInfo.m_setIndex))
							{
								if (const CSkillAssessments::SGroup * pGroup = pSet->GetGroup(rewardInfo.m_assessmentInfo.m_groupIndex))
								{
									bMaxLevel = (pGroup->GetAssessmentCount() == (rewardInfo.m_assessmentInfo.m_assessmentIndex + 1));
								}
							}
							if (bMaxLevel)
							{
								results.unlockString = CHUDUtils::LocalizeString("@ui_loadout_unlock_attachment_max");
							} 
							else
							{
								results.unlockString = CHUDUtils::LocalizeString("@ui_loadout_unlock_attachment", CryStringUtils::toString(rewardInfo.m_assessmentInfo.m_assessmentIndex + 2).c_str());	// +2 as it's and index, & weapon levels are base 1 
							}
						}
						// Add handling if descriptions are needed for other reward types
					}
					// Add handling if descriptions are needed for items other than weapon attachments
				}
			}
		}
	}

	return found;
}

const SUnlock* CSkillAssessments::GetRewardUnlock(const uint32 index) const
{
	if (index < m_unlocks.size())
	{
		return &m_unlocks[index];
	}

	return NULL;
}

const CSkillAssessments::SRewardInfo* CSkillAssessments::GetRewardUnlockInfo(const uint32 index) const
{
	if (index < m_unlocksInfo.size())
	{
		return &m_unlocksInfo[index];
	}

	return NULL;
}

void CSkillAssessments::NotifyFeedSkillAssessmentCompleted( const SAssessment& assessment, const CSkillAssessments::SGroup* pGroup, uint8 level )
{
	// Also tell the NYFeed manager about this (cache this system as member if used frequently)
	CNYFeedMgr* pNYFeed = g_pGame->GetNYFeedMgr();
	if(pNYFeed)
	{
		CryFixedStringT<32> target;
		const char *pDescription	  = pGroup->m_toCompleteMsg;
		const char *pDescriptionParam = target.Format("%d", assessment.m_target );
			
		// Setup feed item request (string Id @ params required to localize)
		SRequestedFeedItem item; 
		item.SetType(eItemType_Accomplishment); 
		item.SetStringId(pDescription);			// e.g "@sa_feline_kills" - "Get %1 feline kills" (ultimately will be "completed get %1 feline kills challenge" or the like)
		item.AddStringParam(pDescriptionParam); // e.g. Get "10" feline kills

		FeedUserData::WriteFeedItemDogtagData( item );

		item.pUserDatas[ eUDIndex_Icon ] = FEED_ICONS_SKILL_ASSESSMENT_ID;

		item.pUserDatas[ eUDIndex_Accomplishment_Subtype ] = eAS_SkillAssessment;
		item.pUserDatas[ eUDIndex_SkillAssessment_ID ] = pGroup->GetUniqueId();
		item.pUserDatas[ eUDIndex_SkillAssessment_Level ] = level;

		item.numUserDatas = eUDIndex_SkillAssessment_Max; 

		// Send 
		pNYFeed->AddFeedItem(item);
	}
}

void CSkillAssessments::AddAssessmentReport( SGroup* pGroup )
{
	if( gEnv->bMultiplayer )
	{
		SSkillAssessmentReport* pReport = m_pAssessmentReport;

		while( pReport )
		{
			if( pReport->assessmentID == pGroup->m_sequentialID )
			{
				//found a match
				break;
			}
			pReport = pReport->pNext;
		}

		if( !pReport )
		{
			//didn't find a match, make one
			pReport = new SSkillAssessmentReport();

			pReport->assessmentID = pGroup->m_sequentialID;

			pReport->pNext = m_pAssessmentReport;
			m_pAssessmentReport = pReport;
		}

		pReport->initialValue = pGroup->m_startingValue;
		pReport->level = pGroup->GetLastCompletedAssessment()+1;
	}
}

void CSkillAssessments::ClearSkillAssessmentReports()
{
	while( m_pAssessmentReport )
	{
		SSkillAssessmentReport* pReport = m_pAssessmentReport->pNext;

		delete m_pAssessmentReport;

		m_pAssessmentReport = pReport;
	}
}

void CSkillAssessments::ReadAssessmentStats( SCrysis3AssessmentStats* pStats )
{
	if( gEnv->bMultiplayer )
	{
		CPlayerProgression* pProgression = CPlayerProgression::GetInstance();
		bool haveReincarnated = pProgression ? pProgression->GetData( EPP_Reincarnate ) > 0 : false;

		CryLog( "CSkillAssessments::ReadAssessmentStats" );
		//iterate over stats sets and groups
		const int setCount = m_sets.size();
		for( int iSet = 0; iSet < setCount; iSet++ )
		{
			SSet* pSet = &m_sets[ iSet ];

			//while we're here (this is effectively the MP profile load) - do the reincarnation skill assessments unlock check that SP profile load does
			if( pSet->m_reincarnation && haveReincarnated)
			{
				pSet->m_uiVisible = true;
				UnlockInternal( pSet, false );
			}

			const int groupCount = pSet->m_groups.size();
			for( int iGroup = 0; iGroup < groupCount; iGroup++ )
			{
				SGroup* pGroup = & pSet->m_groups[ iGroup ];

				if( ! pGroup->IsStreakStat() )
				{
					//find data for the assessments sequential ID
					SCrysis3AssessmentStats::SStats theseStats = pStats->GetStatsById( pGroup->GetSequentialId() );

					//read the starting value
					pGroup->m_startingValue = theseStats.m_initialValue;
				}
			}
		}	
	}
}
