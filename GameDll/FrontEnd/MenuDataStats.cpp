#include "StdAfx.h"

#include "FrontEnd/MenuDataStats.h"

#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/FlashFrontEnd.h"

#include "HUD/HUDUtils.h"
#include "FrontEnd/FrontendUtils.h"
#include "IPlayerProfiles.h"
#include "PersistantStats.h"
#include <GameXmlParamReader.h>

#include "SPPerkDistribution.h"

#include "HUD/HUDMissionObjectiveSystem.h"
#include "FrontEnd/DatabaseManager.h"



//////////////////////////////////////////////////////////////////////////

// All stats listed adds up to 100% completion
// Create weightings
#define WEIGHT_STAT_LEVEL_EASY 4
#define WEIGHT_STAT_LEVEL_NORMAL 4
#define WEIGHT_STAT_LEVEL_HARD 4
#define WEIGHT_STAT_LEVEL_SUPERSOLDIER 6
#define WEIGHT_STAT_LEVEL_POSTHUMAN 8
#define WEIGHT_STAT_NANOSUITUPGRADE 1
#define WEIGHT_STAT_ATTACHMENT 1
#define WEIGHT_STAT_COLLECTABLE_SOUVENIR 1
#define WEIGHT_STAT_COLLECTABLE_DOGTAG 1
#define WEIGHT_STAT_COLLECTABLE_CARKEY 1
#define WEIGHT_STAT_COLLECTABLE_EMAIL 1

//////////////////////////////////////////////////////////////////////////


CMenuStats::CMenuStats()
{
}



CMenuStats::~CMenuStats()
{
}



void CMenuStats::Initialize(const XmlNodeRef paramNode)
{
}



void CMenuStats::Announce(IFlashPlayer* pPlayer)
{
	CPersistantStats* pStats = g_pGame->GetPersistantStats();
	if(!pStats)
		return;

	CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashFrontEnd().get();
	if(!pFrontEnd)
		return;

	const XmlNodeRef xmlData = pFrontEnd->GetLevelXMLData();
	if(!xmlData)
		return;

	CGameXmlParamReader xmlDataReader(xmlData);

	const XmlNodeRef collectibles = xmlDataReader.FindFilteredChild("Collectibles");
	if(!collectibles)
		return;

	if(!pPlayer)
		return;

	pPlayer->Advance(0.0f);

	IFlashVariableObject* object = NULL;
	FE_FLASHVAROBJ_REG(pPlayer, "_root", object);

	CryFixedStringT<64> levelName;
	levelName.Format("@ChapterTitle_%s_primary", pFrontEnd->GetLevelName());
	object->SetMember("LevelName", levelName.c_str());

	CryFixedStringT<32> valueString;
	CryFixedStringT<32> valueContent;

	CryFixedStringT<32> descString;
	CryFixedStringT<32> descContent;

	CGameXmlParamReader collectiblesReader(collectibles);

	const int numCollectibles = collectiblesReader.GetUnfilteredChildCount();
	int currentLineIndex = 0; // XMLs still contain data about music and flashbacks which aren't shown, ignore these
	for(int i=0; i<numCollectibles; ++i)
	{
		const XmlNodeRef child = collectiblesReader.GetFilteredChildAt(i);

		IF_UNLIKELY( child == NULL )
		{
			continue;
		}

		TStatName name;
		name = child->getTag();
		const char* description = "";

		EMapPersistantStats mapStat = EMPS_SPSouvenirsByLevel;
		if(!name.compareNoCase("souvenirs"))
		{
			mapStat = EMPS_SPSouvenirsByLevel;
			description = "@menu_NY_Suv";
		}
		else if(!name.compareNoCase("dogtags"))
		{
			mapStat = EMPS_SPDogtagsByCharacter;
			description = "@menu_NY_DogTags";
		}
		else if(!name.compareNoCase("vehiclekeys"))
		{
			mapStat = EMPS_SPKeysByVehicle;
			description = "@menu_NY_Vehicles";
		}
		else if(!name.compareNoCase("emails"))
		{
			mapStat = EMPS_SPEmailByName;
			description = "@menu_btn_emailconversation";
		}
		else
		{
			continue;
		}

		int max = 0;
		int cur = 0;

		CGameXmlParamReader childReader(child);

		const int numSubs = childReader.GetUnfilteredChildCount();
		for(int j=0; j<numSubs; ++j)
		{
			const XmlNodeRef sub = childReader.GetFilteredChildAt(j);
			if (sub)
			{
				TStatName collectible = sub->getTag();
				collectible.MakeLower();
				++max;
				if(pStats->GetStat(collectible.c_str(), mapStat))
				{
					++cur;
				}
			}
		}

		valueString.Format("Stat%dValue", currentLineIndex);
		valueContent.Format("%d/%d", cur, max);

		descString.Format("Stat%dDesc", currentLineIndex);
		
		object->SetMember(valueString.c_str(), valueContent.c_str());
		object->SetMember(descString.c_str(), description);

		currentLineIndex++;
	}

	// Set objectives when opening ingame menu
	IFlashVariableObject* pObjectiveIcon = NULL;
	FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("Root.Icon"), pObjectiveIcon);

	bool bHasObjective = false;
	if (pFrontEnd->IsGameActive())
	{
		CHUDMissionObjectiveSystem* pMOSystem = g_pGame->GetMOSystem();
		CRY_ASSERT(pMOSystem != NULL);
		const CHUDMissionObjectiveSystem::TObjectives& objectives = pMOSystem->GetObjectives();
		CHUDMissionObjectiveSystem::TObjectives::const_iterator itObjective = objectives.begin();
		CHUDMissionObjectiveSystem::TObjectives::const_iterator itObjectiveEnd = objectives.end();
		for (; itObjective != itObjectiveEnd; ++itObjective)
		{
			const CHUDMissionObjective &objective = *itObjective;
			if (objective.IsActivated() && !objective.IsSecondary())
			{
				pObjectiveIcon->SetVisible(true);
				object->SetMember("Objective", CHUDUtils::LocalizeStringW(objective.GetShortDescription()));
				bHasObjective = true;
				break;
			}
		}
	}

	if (!bHasObjective)
	{
		pObjectiveIcon->SetVisible(false);
		object->SetMember("Objective", SFlashVarValue(""));
	}

	FE_FLASHOBJ_SAFERELEASE(pObjectiveIcon);

	FE_FLASHOBJ_SAFERELEASE(object);
}



void CMenuStats::Close()
{
}


//////////////////////////////////////////////////////////////////////////


CMenuCampaignStats::CMenuCampaignStats()
{
}



CMenuCampaignStats::~CMenuCampaignStats()
{
}



void CMenuCampaignStats::Initialize(const XmlNodeRef paramNode)
{
}



void CMenuCampaignStats::Announce(IFlashPlayer* pPlayer)
{
	CPersistantStats* pStats = g_pGame->GetPersistantStats();
	if(!pStats)
		return;

	IFlashVariableObject* object = NULL;
	FE_FLASHVAROBJ_REG(pPlayer, "_root", object);

	CryFixedStringT<32> tmp;

	const int time = pStats->GetStat(EIPS_TimePlayed);
	if(time >= 0)
	{
		object->SetMember("CampaignPlaytimeValue", GetTimeStringW(time));
	}
	else
	{
		object->SetMember("CampaignPlaytimeValue", GetTimeStringW(0));
	}

	// curPoints / totalPoints = completion percent
	int curPoints = 0;
	int totalPoints = 0;

	int numLevelsPerDifficulty = FrontEndUtils::CountLevelsPerDifficulty(pStats, eDifficulty_Easy);
	tmp.Format("%d/%d", numLevelsPerDifficulty, FrontEndUtils::s_numLevels);
	object->SetMember("EasyProgressValue", tmp.c_str());
	curPoints += numLevelsPerDifficulty*WEIGHT_STAT_LEVEL_EASY;
	totalPoints += FrontEndUtils::s_numLevels*WEIGHT_STAT_LEVEL_EASY;

	numLevelsPerDifficulty = FrontEndUtils::CountLevelsPerDifficulty(pStats, eDifficulty_Normal);
	tmp.Format("%d/%d", numLevelsPerDifficulty, FrontEndUtils::s_numLevels);
	object->SetMember("NormalProgressValue", tmp.c_str());
	curPoints += numLevelsPerDifficulty*WEIGHT_STAT_LEVEL_NORMAL;
	totalPoints += FrontEndUtils::s_numLevels*WEIGHT_STAT_LEVEL_NORMAL;

	numLevelsPerDifficulty = FrontEndUtils::CountLevelsPerDifficulty(pStats, eDifficulty_Hard);
	tmp.Format("%d/%d", numLevelsPerDifficulty, FrontEndUtils::s_numLevels);
	object->SetMember("HardProgressValue", tmp.c_str());
	curPoints += numLevelsPerDifficulty*WEIGHT_STAT_LEVEL_HARD;
	totalPoints += FrontEndUtils::s_numLevels*WEIGHT_STAT_LEVEL_HARD;

	numLevelsPerDifficulty = FrontEndUtils::CountLevelsPerDifficulty(pStats, eDifficulty_Delta);
	tmp.Format("%d/%d", numLevelsPerDifficulty, FrontEndUtils::s_numLevels);
	object->SetMember("DeltaProgressValue", tmp.c_str());
	curPoints += numLevelsPerDifficulty*WEIGHT_STAT_LEVEL_SUPERSOLDIER;
	totalPoints += FrontEndUtils::s_numLevels*WEIGHT_STAT_LEVEL_SUPERSOLDIER;

	// Post human difficulty is pc only so doesn't exist in xbox/ps3 flash assets so don't track it (Otherwise ps3 / xbox can never reach 100%)
#if defined(WIN32) || defined(WIN64)
	numLevelsPerDifficulty = FrontEndUtils::CountLevelsPerDifficulty(pStats, eDifficulty_PostHuman);
	tmp.Format("%d/%d", numLevelsPerDifficulty, FrontEndUtils::s_numLevels);
	object->SetMember("PostHumanProgressValue", tmp.c_str());
	curPoints += numLevelsPerDifficulty*WEIGHT_STAT_LEVEL_POSTHUMAN;
	totalPoints += FrontEndUtils::s_numLevels*WEIGHT_STAT_LEVEL_POSTHUMAN;
#endif

	CSPPerkDistribution* pSPPerkDistribution = CSPPerkDistribution::GetInstance();
	if(pSPPerkDistribution)
	{
		int numPurchasedPerks = pSPPerkDistribution->GetNumPurchasedModules();
		int numPerks = pSPPerkDistribution->GetNumModules();
		tmp.Format("%d/%d", numPurchasedPerks, numPerks);
		object->SetMember("NanosuitUpgradeProgressValue", tmp.c_str());
		curPoints += numPurchasedPerks*WEIGHT_STAT_NANOSUITUPGRADE;
		totalPoints += numPerks*WEIGHT_STAT_NANOSUITUPGRADE;
	}

	int numGainedAttachments = CountAttachments(pStats);
	tmp.Format("%d/%d", numGainedAttachments, s_numDisplayableAttachmentsSP);
	object->SetMember("AttachmentsValue", tmp.c_str());
	curPoints += numGainedAttachments*WEIGHT_STAT_ATTACHMENT;
	totalPoints += s_numDisplayableAttachmentsSP*WEIGHT_STAT_ATTACHMENT;

	int max = 0;
	int num = 0;

	int maxCollectibles = 0;
	int numCollectibles = 0;

	object->SetMember("SouvenirsValue", "");

	CDatabaseManager* pDBMgr = g_pGame->GetDatabaseManager();

	static const char* s_posterIds[] =
	{
		"audio_bank_card_promo_01",
		"audio_cell_bear_01",
		"audio_energy_monopoly_01",
		"audio_energy_network_promo_01",
		"audio_evacuate_ny_01",
		"audio_work_away_01"
	};
	static const int s_numPosters = sizeof(s_posterIds)/sizeof(char*);

	int numPosters = 0;
	int maxPosters = 0;
	for(int posterIndex=0; posterIndex<s_numPosters; ++posterIndex)
	{
		const SDatabaseEntry* pEntry = pDBMgr->Get(s_posterIds[posterIndex]);
		if(pEntry)
		{
			++maxPosters;
			EMapPersistantStats mapStat = pDBMgr->GetMapStatFromType(pEntry->m_type);
			if(mapStat!=EMPS_Invalid)
			{
				int iDatabaseStatValueFlags = pStats->GetStat(pEntry->m_id.c_str(), mapStat);
				if(iDatabaseStatValueFlags & eDatabaseStatValueFlag_Available)
				{
					++numPosters;
				}
			}
		}
	}

	num = pDBMgr->NumUnlocked(eDBCT_GroupEmails, eDBCT_Email) + pDBMgr->NumUnlocked(eDBCT_GroupEmails, eDBCT_Audio);
	max = pDBMgr->Num(eDBCT_GroupEmails, eDBCT_Email) + pDBMgr->Num(eDBCT_GroupEmails, eDBCT_Audio);

	//posters are counted under email audios but should display separate so substract them from the email count
	num -= numPosters;
	max -= maxPosters;

	tmp.Format("%d/%d", num, max);
	object->SetMember("DogTagsValue", tmp.c_str());
	maxCollectibles += max; numCollectibles += num;
	curPoints += num*WEIGHT_STAT_COLLECTABLE_DOGTAG;
	totalPoints += max*WEIGHT_STAT_COLLECTABLE_DOGTAG;


	tmp.Format("%d/%d", numPosters, maxPosters);
	object->SetMember("CarKeysValue", tmp.c_str());
	maxCollectibles += maxPosters; numCollectibles += numPosters;
	curPoints += numPosters*WEIGHT_STAT_COLLECTABLE_CARKEY;
	totalPoints += maxPosters*WEIGHT_STAT_COLLECTABLE_CARKEY;

	num = pDBMgr->NumUnlocked(eDBCT_GroupAudio, eDBCT_Audio);
	max = pDBMgr->Num(eDBCT_GroupAudio, eDBCT_Audio);
	tmp.Format("%d/%d", num, max);
	object->SetMember("EmailsValue", tmp.c_str());
	maxCollectibles += max; numCollectibles += num;
	curPoints += num*WEIGHT_STAT_COLLECTABLE_EMAIL;
	totalPoints += max*WEIGHT_STAT_COLLECTABLE_EMAIL;

	tmp.Format("%d/%d", numCollectibles, maxCollectibles);
	object->SetMember("CollectiblesValue", tmp.c_str());

	float completionPercent = ((float)curPoints / (float)totalPoints)*100.0f;
	tmp.Format("%.2f", completionPercent);
	object->SetMember("total", tmp.c_str());

	FE_FLASHOBJ_SAFERELEASE(object);
}



void CMenuCampaignStats::Close()
{
}



int CMenuCampaignStats::CountAttachments(CPersistantStats* pStats) const
{
	int num = 0;
	for(int i=0; i<s_numDisplayableAttachmentsSP; ++i)
	{
		const int val = pStats->GetStat(s_displayableAttachmentNamesSP[i], EMPS_AttachmentUnlocked);
		if (val == 1)
		{
			num++;
		}
	}
	return num;
}


//////////////////////////////////////////////////////////////////////////


CMenuLevelStats::CMenuLevelStats()
: m_object(NULL)
{
}



CMenuLevelStats::~CMenuLevelStats()
{
}



void CMenuLevelStats::Initialize(const XmlNodeRef paramNode)
{
}



void CMenuLevelStats::Announce(IFlashPlayer* pPlayer)
{
	FE_FLASHVAROBJ_REG(pPlayer, "_root", m_object);
	PushData("Intro");
}



void CMenuLevelStats::OnCommand(const char* command, const char* param)
{
	if(!stricmp(command, "updateLevelStats"))
	{
		PushData(param);
	}
}



void CMenuLevelStats::PushData(const char* levelName)
{
	if(!levelName || !levelName[0])
		return;

	CPersistantStats* pStats = g_pGame->GetPersistantStats();
	if(!pStats)
		return;

	if(stricmp("River", levelName)==0)
	{
		levelName = "River2";
	}

	TStatName level = levelName;
	level.MakeLower();

	const EDifficulty diff = (EDifficulty)pStats->GetStat(level.c_str(), EMPS_SPLevelByDifficulty);
	const char* difficulty = "@ui_difficulty_none";

	switch(diff)
	{
	case eDifficulty_Easy:
		{
			difficulty = "@menu_btn_easy";
		}
		break;
	case eDifficulty_Normal:
		{
			difficulty = "@menu_btn_normal";
		}
		break;
	case eDifficulty_Hard:
		{
			difficulty = "@menu_btn_hard";
		}
		break;
	case eDifficulty_Delta:
		{
			difficulty = "@menu_btn_delta";
		}
		break;
	case eDifficulty_PostHuman:
		{
			difficulty = "@menu_btn_warrior";
		}
		break;
	}

	m_object->SetMember("DifficultyCompletedValue", difficulty);

	CryFixedStringT<32> tmp;

	int max = 0;
	int num = 0;

	m_object->SetMember("SouvenirsValue", "");

	CountCollectibles(pStats, max, num, levelName, "Emails");
	tmp.Format("%d/%d", num, max);
	m_object->SetMember("DogTagsValue", tmp.c_str());

	CountCollectibles(pStats, max, num, levelName, "Posters");
	tmp.Format("%d/%d", num, max);
	m_object->SetMember("CarKeysValue", tmp.c_str());

	CountCollectibles(pStats, max, num, levelName, "Blackboxes");
	tmp.Format("%d/%d", num, max);
	m_object->SetMember("EmailsValue", tmp.c_str());
}



void CMenuLevelStats::Close()
{
	FE_FLASHOBJ_SAFERELEASE(m_object);
}



void CMenuLevelStats::CountCollectibles(CPersistantStats* pStats, int& max, int& num, const char* levelName, const char* xmlTag) const
{
	max = 0;
	num = 0;

	CryFixedStringT<128> xmlPath;
	xmlPath.Format("levels/%s/%s.xml", levelName, levelName);

	CDatabaseManager* pDBMgr = g_pGame->GetDatabaseManager();

	XmlNodeRef bootDef = GetISystem()->LoadXmlFromFile( xmlPath.c_str() );
	if(bootDef)
	{
		IItemParamsNode* levelXML = g_pGame->GetIGameFramework()->GetIItemSystem()->CreateParams();
		levelXML->ConvertFromXML(bootDef);

		const IItemParamsNode* collectibles = levelXML->GetChild("Collectibles");
		if(collectibles)
		{
			const IItemParamsNode* child = collectibles->GetChild(xmlTag);
			if(child)
			{
				const int numSubs = child->GetChildCount();
				for(int j=0; j<numSubs; ++j)
				{
					const IItemParamsNode* sub = child->GetChild(j);
					TStatName collectible = sub->GetName();
					collectible.MakeLower();
					++max;

					const SDatabaseEntry* pEntry = pDBMgr->Get(collectible.c_str());
					if(pEntry)
					{
						EMapPersistantStats mapStat = pDBMgr->GetMapStatFromType(pEntry->m_type);
						if(mapStat!=EMPS_Invalid)
						{
							int iDatabaseStatValueFlags = pStats->GetStat(collectible.c_str(), mapStat);
							if(iDatabaseStatValueFlags & eDatabaseStatValueFlag_Available)
							{
								++num;
							}
						}
					}
				}
			}
		}

		levelXML->Release();
	}

}


//////////////////////////////////////////////////////////////////////////
