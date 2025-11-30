#include "StdAfx.h"
#include "SPPerkDistribution.h"

#include "PersistantStats.h"
#include "Utility/DesignerWarning.h"
#include "Player.h"
#include <GameXmlParamReader.h>
#include "HUD/HUDEventWrapper.h"

//////////////////////////////////////////////////////////////////////////

#define SP_PERK_DISTRIBUTION_FILENAME "Scripts/HUD/SPPerksDef.xml"

//////////////////////////////////////////////////////////////////////////

CSPPerkDistribution* CSPPerkDistribution::s_pThis = NULL;

CSPPerkDistribution::CSPPerkDistribution()
: m_collectedUpgradePoints(-1)
, m_activeModulesBitefield(0)
{
	CRY_ASSERT_MESSAGE(kMaxModules <= 32, "Too many modules allowed, requires update of active module bitefield member variable!");

	ReadFromXML();

	if(IPlayerProfileManager *pProfileMan = gEnv->pGame->GetIGameFramework()->GetIPlayerProfileManager())
	{
		pProfileMan->AddListener(this, true);
	}

#if DEBUG_SP_PERK_DISTRIBUTION
	REGISTER_CVAR2("g_perkDistributionSPDebug", &m_debug, 0, 0, "Enables debug screen info for perk distribution in SP");
#endif

	assert(s_pThis == NULL);
	s_pThis = this;
}

CSPPerkDistribution::~CSPPerkDistribution()
{
	if(IPlayerProfileManager *pProfileMan = gEnv->pGame->GetIGameFramework()->GetIPlayerProfileManager())
	{
		pProfileMan->RemoveListener(this);
	}

#if DEBUG_SP_PERK_DISTRIBUTION
	if (gEnv->pConsole)
	{
		gEnv->pConsole->UnregisterVariable("g_perkDistributionSPDebug");
	}
#endif

	s_pThis = NULL;
}


size_t CSPPerkDistribution::GetNumPurchasedModules() const
{
	size_t num = 0;
	TModules::const_iterator it = m_modules.begin();
	TModules::const_iterator end = m_modules.end();
	for(; it!=end; ++it)
	{
		const SModuleDefinition& module = (*it);
		if(module.m_purchased)
		{
			++num;
		}
	}
	return num;
}

void CSPPerkDistribution::ToggleModule(const char* moduleName)
{
	ToggleModule( GetModuleIdByName(moduleName) );
}

void CSPPerkDistribution::ToggleModule(const uint32 moduleID)
{
	CPlayer* pPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
	if((moduleID < m_modules.size()) && (pPlayer != NULL))
	{
		const SModuleDefinition& module = m_modules[moduleID];
		CRY_ASSERT(module.m_perkIds.size() > 0);
		const bool activatePerks = !pPlayer->IsPerkSet(module.m_perkIds[0]);

		const size_t perksInModule = module.m_perkIds.size();
		for (size_t perkIdx = 0; perkIdx < perksInModule; ++perkIdx)
		{
			pPlayer->SetPerkActive(module.m_perkIds[perkIdx], activatePerks);
		}

		if (activatePerks)
		{
			m_activeModulesBitefield |= BIT(moduleID);
		}
		else
		{
			m_activeModulesBitefield &= ~BIT(moduleID);
		}
	}
}

void CSPPerkDistribution::RefreshModuleActivationStatus(const CPlayer& clientPlayer)
{
	assert(clientPlayer.IsClient());

	m_activeModulesBitefield = 0;

	const size_t moduleCount = m_modules.size();

	for (size_t moduleIdx = 0; moduleIdx < moduleCount; ++moduleIdx)
	{
		const SModuleDefinition& moduleDefinition = m_modules[moduleIdx];
		CRY_ASSERT(moduleDefinition.m_perkIds.size() > 0);
		const bool moduleActive = clientPlayer.IsPerkSet(moduleDefinition.m_perkIds[0]);

		if (moduleActive)
		{
			m_activeModulesBitefield |= BIT(moduleIdx);
		}
		else
		{
			m_activeModulesBitefield &= ~BIT(moduleIdx);
		}
	}
}

void CSPPerkDistribution::Update(float frameTime)
{
	const CTimeValue frameTimeValue(frameTime);
	const CTimeValue zeroTime;

	CPersistantStats* pPersistantStats = g_pGame->GetPersistantStats();
	CRY_ASSERT(pPersistantStats);

	CryFixedArray<uint32, kMaxModules> modulesToUpgrade;

	const uint32 moduleCount = (uint32)m_modules.size();

	CRY_ASSERT(m_modules.size() == m_moduleUsage.size());

	for (uint32 moduleIdx = 0; moduleIdx < moduleCount; ++moduleIdx)
	{
		if(!(m_activeModulesBitefield & BIT(moduleIdx)))
			continue;

		const SModuleDefinition& module = m_modules[moduleIdx];
		SModuleUsage& moduleUsage = m_moduleUsage[moduleIdx];

		const bool statUpgradeAvailable = (moduleUsage.m_stats.empty() == false) && (module.m_maximumTier == false);

		if (statUpgradeAvailable && moduleUsage.CheckStatUpgrade(pPersistantStats))
		{
			modulesToUpgrade.push_back(moduleIdx);
		}
	}

	//////////////////////////////////////////////////////////////////////////
	/// Upgrade any module which requires it after the time update
	const size_t upgradeModuleCount = modulesToUpgrade.size();

	CryFixedStringT<32> tmp("");

	for (size_t upgradeIdx = 0; upgradeIdx < upgradeModuleCount; ++upgradeIdx)
	{
		SModuleDefinition& module = m_modules[modulesToUpgrade[upgradeIdx]];
		UpgradeModule(module);

		tmp.Format("@ui_module_%s", module.m_name.c_str());

		SHUDEventWrapper::DisplayInfo(eInfo_Info, 3.0f, "@ui_perk_upgraded", tmp.c_str());
	}

	//////////////////////////////////////////////////////////////////////////
	/// Check if all modules are upgraded and give the achievement
	if(upgradeModuleCount > 0)
	{
		if(AllModulesUpgraded())
		{
			g_pGame->GetGameAchievements()->GiveAchievement( eC3A_SPFeature_Suited_Up );
		}
		SHUDEventWrapper::OnPerkIconChanged(ePerk_Null, true);
	}

#if DEBUG_SP_PERK_DISTRIBUTION
	Debug();
#endif

}

void CSPPerkDistribution::UpdateUnlocks( bool forceUpdate /*= false*/ )
{
	int upgradePoints = 0;
	if (g_pGame->GetPersistantStats())
	{
		upgradePoints = g_pGame->GetPersistantStats()->GetStat(EIPS_NanosuitUpgradePoints);
	}
		
	if((forceUpdate == true) || (m_collectedUpgradePoints != upgradePoints))
	{
		m_collectedUpgradePoints = upgradePoints;

		UpdateUnlocksInternal();
	}

}

CSPPerkDistribution::SModuleDefinition* CSPPerkDistribution::FindModuleDefitionByName(const char* name)
{
	TModules::iterator it = m_modules.begin();
	TModules::const_iterator end = m_modules.end();
	for(; it != end; ++it)
	{
		SModuleDefinition& module = (*it);
		if(stricmp(module.m_name.c_str(), name) == 0)
		{
			return &module;
		}
	}

	return NULL;
}

CSPPerkDistribution::SModuleDefinition* CSPPerkDistribution::FindModuleDefinition(const uint32 moduleID)
{
	return (moduleID < m_modules.size()) ? &m_modules[moduleID] : NULL;
}

uint32 CSPPerkDistribution::GetModuleIdByName(const char* name) const
{
	TModules::const_iterator it = m_modules.begin();
	TModules::const_iterator end = m_modules.end();
	uint32 moduleId = 0;
	for(; it != end; ++it, ++moduleId)
	{
		const SModuleDefinition& module = (*it);
		if(stricmp(module.m_name.c_str(), name) == 0)
		{
			return moduleId;
		}
	}

	return INVALID_PERKS_MODULE_ID;
}

void CSPPerkDistribution::UpdateUnlocksInternal()
{
	TModules::iterator it = m_modules.begin();
	TModules::const_iterator end = m_modules.end();
	for(; it!=end; ++it)
	{
		SModuleDefinition& module = (*it);
		if(module.m_purchased == false && module.m_unlocked == true && !m_collectedUpgradePoints)
		{
			module.m_unlocked = false;
			continue;
		}

		if(module.m_unlocked == false && m_collectedUpgradePoints)
		{
			module.m_unlocked = true;
			continue;
		}
	}
}

bool CSPPerkDistribution::AllModulesUpgraded() const 
{
	bool allUpgraded = true;
	const uint32 moduleCount = m_modules.size();
	for (uint32 moduleIdx = 0; moduleIdx < moduleCount; ++moduleIdx)
	{
		allUpgraded &= m_modules[moduleIdx].m_maximumTier;
	}

	return allUpgraded;
}

bool CSPPerkDistribution::BuyModule(const char* moduleName, bool alreadyPurchased /* = false */)
{
	SModuleDefinition* pModuleDefinition = FindModuleDefitionByName(moduleName);
	if(pModuleDefinition)
	{
		return BuyModule(*pModuleDefinition, alreadyPurchased);
	}

	return false;
}

bool CSPPerkDistribution::BuyModule(SModuleDefinition& module, bool alreadyPurchased /* = false */)
{
	if(module.m_unlocked == true)
	{
		if (module.m_purchased == false)
		{
			module.m_purchased.SetDirty();

			//Note: If 'alreadyPurchased' it means we bought this perk, and it's being restored from the profile, don't spend points on it again
			const int pointsNeeded = alreadyPurchased ? 0 : -(int)module.m_cost;
			g_pGame->GetPersistantStats()->IncrementClientStats(EIPS_NanosuitUpgradePoints, pointsNeeded);

			return true;
		}
	}

	return false;
}

void CSPPerkDistribution::UpgradeModule(SModuleDefinition& module)
{
	CPlayer* pPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
	if (!pPlayer)
		return;

	for (size_t perkIdx = 0; perkIdx < module.m_perkIds.size(); ++perkIdx)
	{
		CBasePerk* pPerk = pPlayer->GetPerkInstance(module.m_perkIds[perkIdx]);
		if(pPerk)
		{
			pPerk->SetTier(CBasePerk::eTierSPMaximum);
		}
	}

	module.m_maximumTier.SetDirty();
}

void CSPPerkDistribution::ReadFromXML()
{

	CryLog("[PerkDistribution] - Loading data from xml '%s'", SP_PERK_DISTRIBUTION_FILENAME);

	XmlNodeRef xmlRootNode = GetISystem()->LoadXmlFromFile(SP_PERK_DISTRIBUTION_FILENAME);

	if(xmlRootNode)
	{
		INDENT_LOG_DURING_SCOPE();

		CGameXmlParamReader xmlReader(xmlRootNode);

		ReadModules(xmlReader.FindFilteredChild("Modules"));
		ReadCategories(xmlReader.FindFilteredChild("Categories"));

#if DEBUG_SP_PERK_DISTRIBUTION
		LogLoadedData();
#endif

	}

	CryLog("[PerkDistribution] - Loading data done");

}

namespace
{
	class CUsedPerksTracker
{
	struct SUsedPerk
	{
		SUsedPerk(EPerks perkId, uint32 moduleId)
			: m_perkId(perkId)
			, m_moduleId(moduleId)
		{

		}

		EPerks		m_perkId;
		uint32 m_moduleId;	
	};

	typedef std::vector<SUsedPerk> TUsedPerks;

public:

	CUsedPerksTracker()
	{
		m_usedPerks.reserve(ePerk_Last);
	}

	uint32 FindModuleUsingPerk(EPerks perkId) const
	{
		for (size_t i = 0; i < m_usedPerks.size(); ++i)
		{
			if (m_usedPerks[i].m_perkId != perkId)
				continue;

			return (uint32)i;
		}

		return INVALID_PERKS_MODULE_ID;
	}

	void PerkIsUsedByModule(EPerks perkId, uint32 moduleId)
	{
		m_usedPerks.push_back(SUsedPerk(perkId, moduleId));
	}

private:

	TUsedPerks	m_usedPerks;
};
}

void CSPPerkDistribution::ReadModules(const XmlNodeRef xmlNode)
{
	if (xmlNode)
	{
		CGameXmlParamReader modulesReader(xmlNode);

		const size_t maxModules = m_modules.max_size();
		const size_t modulesCount = modulesReader.GetUnfilteredChildCount();
		
		CUsedPerksTracker usedPerks;
		SModuleDefinition moduleDefinition;

		for (size_t moduleIdx = 0; (moduleIdx < modulesCount) && (m_modules.size() < maxModules); ++moduleIdx)
		{
			XmlNodeRef moduleNode = modulesReader.GetFilteredChildAt(moduleIdx);
			if(moduleNode == NULL)
				continue;

			const char* moduleNameId = moduleNode->getAttr("id");
			const char* moduleClass = moduleNode->getAttr("class");
			
			uint32 moduleCost = 1;
			moduleNode->getAttr("cost", moduleCost);

			const bool validModule = ((moduleNameId != NULL) && (moduleNameId[0])) && ((moduleClass != NULL) && (moduleClass[0]));
			if (validModule == false)
			{
				GameWarning("PerkDistribution::ReadModules - Invalid Module name and/or class at line %d", moduleNode->getLine());
				continue;
			}
			
			if (GetModuleIdByName(moduleNameId) != INVALID_PERKS_MODULE_ID)
			{
				GameWarning("PerkDistribution:ReadModules - Duplicated Module id '%s' at line %d, skipping", moduleNameId, moduleNode->getLine());
				continue;
			}
			
			moduleDefinition.m_name = moduleNameId;
			moduleDefinition.m_class = moduleClass;
			moduleDefinition.m_cost = moduleCost;
			moduleDefinition.m_perkIds.clear();
			
			CGameXmlParamReader moduleReader(moduleNode);
			const size_t maxPerksPerModule = moduleDefinition.m_perkIds.max_size();
			const size_t perksCount = moduleReader.GetUnfilteredChildCount();

			for (size_t perkIdx = 0; (perkIdx < perksCount) && (moduleDefinition.m_perkIds.size() < maxPerksPerModule); ++perkIdx)
			{
				XmlNodeRef perkNode = moduleReader.GetFilteredChildAt(perkIdx);
				if (perkNode == NULL)
					continue;

				if (stricmp(perkNode->getTag(), "Perk") != 0)
					continue;

				const char* perkNameId = perkNode->getAttr("id");
				const bool validPerk = ((perkNameId != NULL) && (perkNameId[0]));
				if(validPerk == false)
				{
					GameWarning("PerkDistribution:ReadModules - Invalid Perk id for Module '%s' at line %d", moduleNameId, perkNode->getLine());
					continue;
				}

				const EPerks perkId = CPerkManager::GetInstance()->FindPerkNumberByName(perkNameId);
				if (perkId == ePerk_Null)\
				{
					GameWarning("PerkDistribution::ReadModules - Perk '%s' at line %d does not exist, skipping", perkNameId, perkNode->getLine());
					continue;
				}

				const uint32 moduleUsingPerk = usedPerks.FindModuleUsingPerk(perkId);
				if (moduleUsingPerk != INVALID_PERKS_MODULE_ID)
				{
					GameWarning("PerkDistribution:ReadModules - Attempting to use Perk '%s' by Module '%s' at line %d, but is already used by Module '%s', skipping",
											perkNameId, moduleNameId, perkNode->getLine(), m_modules[moduleUsingPerk].m_name.c_str());
					continue;
				}

				moduleDefinition.m_perkIds.push_back(perkId);

				usedPerks.PerkIsUsedByModule(perkId, (uint32)m_modules.size());
			}

			if (moduleDefinition.m_perkIds.size() == 0)
			{
				GameWarning("PerkDistribution:ReadModules - No perks found for module '%s', skipping", moduleNameId);
				continue;
			}

			m_modules.push_back(moduleDefinition);
			m_moduleUsage.push_back(SModuleUsage());

			ReadModuleEvents((uint32)(m_modules.size() - 1), moduleReader.FindFilteredChild("MaximumMode"));
			ReadModuleStats((uint32)(m_modules.size() - 1), moduleReader.FindFilteredChild("Stats"));
		}
	}
}

void CSPPerkDistribution::ReadModuleEvents(const uint32 moduleID, const XmlNodeRef xmlNode)
{
	if (xmlNode)
	{
		CGameXmlParamReader maximumEventsReader(xmlNode);

		const size_t eventCount = maximumEventsReader.GetUnfilteredChildCount();
		for (size_t eventIdx = 0; eventIdx < eventCount; ++eventIdx)
		{
			XmlNodeRef eventNode = maximumEventsReader.GetFilteredChildAt(eventIdx);
			if(eventNode == NULL)
				continue;

			const char* eventType = eventNode->getAttr("type");
			const bool validEvent = (eventType != NULL) && (eventType[0]);

			if(!validEvent)
			{
				GameWarning("PerkDistribution:ReadModuleEvents - Event with no valid type at line %d", eventNode->getLine());
				continue;
			}

			if (stricmp(eventType, "UsageStat") == 0)
			{
				int statThreshold = 0; 
				eventNode->getAttr("value", statThreshold);

				if (m_moduleUsage[moduleID].SetStatFromName(eventNode->getAttr("stat"), (uint32)statThreshold) == false)
				{
					GameWarning("PerkDistribution:ReadModuleEvents - Stat type event does not define a supported stat at line %d", eventNode->getLine());
				}
			}
			else
			{
				GameWarning("PerkDistribution:ReadModuleEvents - Event type '%s' at line %d not supported", eventType, eventNode->getLine());
			}
		}
	}
}

void CSPPerkDistribution::ReadModuleStats(const uint32 moduleID, const XmlNodeRef xmlNode)
{
	if (xmlNode)
	{
		CGameXmlParamReader maximumEventsReader(xmlNode);

		const char* typeMapping[] =
		{
			"Strength",
			"Stealth",
			"Armor",
			"Speed",
			"Visor",
			"Energy"
		};

		const size_t eventCount = maximumEventsReader.GetUnfilteredChildCount();
		for (size_t eventIdx = 0; eventIdx < eventCount; ++eventIdx)
		{
			XmlNodeRef eventNode = maximumEventsReader.GetFilteredChildAt(eventIdx);
			if(eventNode == NULL)
				continue;

			const char* statType = eventNode->getAttr("type");
			const bool validStat = (statType != NULL) && (statType[0]);

			if(!validStat)
			{
				GameWarning("PerkDistribution:ReadModuleEvents - Event with no valid type at line %d", eventNode->getLine());
				continue;
			}

			for(size_t i=0; i<eMS_NumStats; ++i)
			{
				if(!stricmp(statType, typeMapping[i]))
				{
					int statValue = 0; 
					eventNode->getAttr("value", statValue);

					m_modules[moduleID].m_uiStats[i] += statValue;
				}
			}
		}
	}
}

void CSPPerkDistribution::ReadCategories(const XmlNodeRef xmlNode)
{
	if (xmlNode)
	{
		CGameXmlParamReader categoriesReader(xmlNode);

		const size_t categoriesCount = categoriesReader.GetUnfilteredChildCount();

		for (size_t categoryIdx = 0; categoryIdx < categoriesCount; ++categoryIdx)
		{
			XmlNodeRef categoryNode = categoriesReader.GetFilteredChildAt(categoryIdx);
			if (categoryNode == NULL)
				continue;

			const char* categoryName = categoryNode->getAttr("name");
			int categoryIndex = -1;
			categoryNode->getAttr("index", categoryIndex);
			const bool validCategory = ((categoryName != NULL) && categoryName[0]);
			if (validCategory == false)
			{
				GameWarning("PerkDistribution::ReadCategories - Invalid Category name at line %d", categoryNode->getLine());
				continue;
			}

			CGameXmlParamReader categoryReader(categoryNode);

			const size_t modulesCount = categoryReader.GetUnfilteredChildCount();
			for (size_t moduleIdx = 0; moduleIdx < modulesCount; ++moduleIdx)
			{
				XmlNodeRef moduleNode = categoryReader.GetFilteredChildAt(moduleIdx);
				if (moduleNode == NULL)
					continue;

				const char* moduleNameId = moduleNode->getAttr("id");
				const bool validModule = ((moduleNameId != NULL) && moduleNameId[0]);
				if(validModule == false)
				{
					GameWarning("PerkDistribution::ReadCategories - Invalid Module name for Category '%s' at line %d", categoryName, moduleNode->getLine());
					continue;
				}

				SModuleDefinition* pModuleDefinition = FindModuleDefitionByName(moduleNameId);
				if (!pModuleDefinition)
				{
					GameWarning("PerkDistribution::ReadCategories - Module '%s' was not found for Category '%s' at line %d", moduleNameId, categoryName, moduleNode->getLine());
					continue;
				}

				if (pModuleDefinition->m_category.empty() == false)
				{
					GameWarning("PerkDistribution::ReadCategories - Module '%s' at line %d can not be added to Category '%s', because it has already a Category '%s'",
											moduleNameId, moduleNode->getLine(), categoryName, pModuleDefinition->m_category.c_str());
					continue;
				}

				pModuleDefinition->m_category = categoryName;
				pModuleDefinition->m_categoryIndex = categoryIndex;
			}
		}
	}
}

void CSPPerkDistribution::SaveToProfile(IPlayerProfile* pProfile, bool online, unsigned int reason)
{
	if(reason & ePR_Game)
	{
		CryFixedStringT<64> name;
		TModules::iterator it = m_modules.begin();
		TModules::iterator end = m_modules.end();
		size_t moduleID = 0;
		for(; it !=end ; ++it, ++moduleID)
		{
			SModuleDefinition& moduleDefinition = (*it);

		  name.Format("PerkDistribution/%s", moduleDefinition.m_name.c_str());
		  pProfile->SetAttribute(name.c_str(), (bool)(*it).m_purchased);
  
		  name.Format("PerkDistribution/%s/Unlocked", moduleDefinition.m_name.c_str());
		  pProfile->SetAttribute(name.c_str(), (*it).m_unlocked);

			name.Format("PerkDistribution/%s/MaximumTier", moduleDefinition.m_name.c_str());
			pProfile->SetAttribute(name.c_str(), (bool)(*it).m_maximumTier);

			moduleDefinition.m_purchased.SetNonDirty();
			moduleDefinition.m_maximumTier.SetNonDirty();
	  }

	  pProfile->SetAttribute("PerkCollectedCatalyst", m_collectedUpgradePoints);
		//Only save this to the profile. Needed for the profile menu since we don't have this data in memory for not loaded modules
		pProfile->SetAttribute("PerksPurchased", (int)GetNumPurchasedModules());
	}
}

void CSPPerkDistribution::LoadFromProfile(IPlayerProfile* pProfile, bool online, unsigned int reason)
{
	if (reason & ePR_Game && CPerkManager::GetInstance())				// during MP initialisation, the online attributes can be received which will trigger a load from profile
	{																// this SP module is still listening and will attempt to read from the general profile
																	// the crash occurs as perks are NULL for a period during MP initialisation
																	// guarding here shouldn't lose any loaded data, as PerkDistribution/* is not in the online attributes
																	// so this function will not find anything different from the last time it read
																	// ideally, this module should only be instanced whilst in SP, but that's too big a change to be making now
																	// also it should probably not do anything if the passed 'online' parameter is true
																	
		//update unlocks and m_availablePurchases
		UpdateUnlocks();

		//Re-apply purchases
		string name;
		TModules::iterator it = m_modules.begin();
		TModules::const_iterator end = m_modules.end();
		size_t moduleID = 0;
		for(; it!=end; ++it, ++moduleID)
		{
			SModuleDefinition& moduleDefinition = (*it);

			name.Format("PerkDistribution/%s", moduleDefinition.m_name.c_str());
			bool purchased = false, unlocked = false, maximumTier = false;
			pProfile->GetAttribute(name.c_str(), purchased);

			name.Format("PerkDistribution/%s/Unlocked", moduleDefinition.m_name.c_str());
			pProfile->GetAttribute(name.c_str(), unlocked);

			name.Format("PerkDistribution/%s/MaximumTier", moduleDefinition.m_name.c_str());
			pProfile->GetAttribute(name.c_str(), maximumTier);

			if(purchased)
			{
				BuyModule(moduleDefinition.m_name.c_str(), true);
			}

			moduleDefinition.m_purchased.SetFromSavedProfile(purchased);
			moduleDefinition.m_unlocked = unlocked;
			moduleDefinition.m_maximumTier.SetFromSavedProfile(maximumTier);
		}

		pProfile->GetAttribute("PerkCollectedCatalyst", m_collectedUpgradePoints, false);

		UpdateUnlocks( true );
	}
}

void CSPPerkDistribution::UnlockAll()
{
	TModules::iterator it = m_modules.begin();
	TModules::const_iterator end = m_modules.end();
	for(; it!=end; ++it)
	{
		SModuleDefinition& moduleDefinition = (*it);

		moduleDefinition.m_unlocked = true;
		if (BuyModule(moduleDefinition.m_name.c_str()))
		{
			UpdateUnlocks();
		}
	}
}

void CSPPerkDistribution::LockAll()
{
	CPlayer* pPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
	if (!pPlayer)
		return;

	TModules::iterator it = m_modules.begin();
	TModules::const_iterator end = m_modules.end();
	for(; it!=end; ++it)
	{
		SModuleDefinition& moduleDefinition = (*it);

		moduleDefinition.m_purchased = SDirtyStatus();
		moduleDefinition.m_maximumTier = SDirtyStatus();

		for (size_t perkIdx = 0; perkIdx < moduleDefinition.m_perkIds.size(); ++perkIdx)
		{
			CBasePerk* pPerk = pPlayer->GetPerkInstance(moduleDefinition.m_perkIds[perkIdx]);
			if(pPerk)
			{
				pPerk->SetTier(CBasePerk::eTierSPDefault);
				pPlayer->SetPerkActive(moduleDefinition.m_perkIds[perkIdx], false);
			}
		}

		const uint32 moduleID = GetModuleIdByName(moduleDefinition.m_name.c_str());
		m_activeModulesBitefield &= ~BIT(moduleID);
	}
	UpdateUnlocks(true);
}

bool CSPPerkDistribution::IsModuleEnabled( uint32 moduleId ) const
{
	const SModuleDefinition* pModule = GetModuleDefinition(moduleId);
	
	if (pModule != NULL)
	{
		CPlayer* pPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
		if(pPlayer != NULL)
		{
			CRY_ASSERT(pModule->m_perkIds.size() > 0);
			return pPlayer->IsPerkSet(pModule->m_perkIds[0]);
		}
	}

	return false;
}

bool CSPPerkDistribution::IsModuleAvailable( uint32 moduleId ) const 
{
	const SModuleDefinition* pModule = GetModuleDefinition(moduleId);

	return (pModule != NULL) ? pModule->m_purchased : false;
}

void CSPPerkDistribution::Reset()
{
	TModules::iterator it = m_modules.begin();
	TModules::iterator end = m_modules.end();
	size_t moduleID = 0;
	for(; it !=end ; ++it, ++moduleID)
	{
		SModuleDefinition& moduleDefinition = (*it);

		moduleDefinition.m_purchased.ClearIfDirty();
		moduleDefinition.m_maximumTier.ClearIfDirty();
	}
}

//////////////////////////////////////////////////////////////////////////

#if DEBUG_SP_PERK_DISTRIBUTION

void CSPPerkDistribution::LogLoadedData() const
{
	const size_t moduleCount = m_modules.size();
	
	CRY_ASSERT(moduleCount == m_moduleUsage.size());

	CryFixedStringT<256> output;
	CryFixedStringT<32> perkName;
	CryFixedStringT<128> upgradeEvent;
	for (size_t moduleIdx = 0 ; moduleIdx < moduleCount; ++moduleIdx)
	{
		const SModuleDefinition& module = m_modules[moduleIdx];
		const SModuleUsage& moduleUsage = m_moduleUsage[moduleIdx];

		output.clear();
		output.Format("Module '%s': Category '%s' Class '%s'", module.m_name.c_str(), module.m_category.c_str(), module.m_class.c_str());

		CryLog("%s", output.c_str());
		{
			INDENT_LOG_DURING_SCOPE();

			//////////////////////////////////////////////////////////////////////////
			/// Perks in module
			output = "Perks in module:";

			for (size_t perkIdx = 0; perkIdx < module.m_perkIds.size(); ++perkIdx)
			{
				const SPerkData* pPerkData = CPerkManager::GetInstance()->GetPerkData(module.m_perkIds[perkIdx]);
				if(pPerkData)
				{		
					perkName.clear();
					perkName.Format(" %s ", pPerkData->GetIDName());
					output.append(perkName.c_str());
				}
			}

			CryLog("%s", output.c_str());
	
			//////////////////////////////////////////////////////////////////////////
			/// Events to upgrade
			output = "Maximum upgrade:";

			for (size_t statIdx = 0; statIdx < moduleUsage.m_stats.size(); ++statIdx)
			{
				const SModuleUsage::StatUsage& statUsage = moduleUsage.m_stats[statIdx];
			
				const char* statName = GetStatName(statUsage);

				upgradeEvent.clear();
				
				if (statUsage.m_mapStatName.empty())
				{
					upgradeEvent.Format(" %s (%d) ", statName, statUsage.m_statThreshold);
				}
				else
				{
					upgradeEvent.Format(" %s[%s] (%d) ", statName, statUsage.m_mapStatName.c_str(), statUsage.m_statThreshold);
				}
				
				output.append(upgradeEvent.c_str());
				
			}

			CryLog("%s", output.c_str());
		}
	}

}

void CSPPerkDistribution::Debug() const
{
	if (!m_debug)
		return;

	const CPlayer* pPlayer = static_cast<const CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
	if (!pPlayer)
		return;

	const float colorRed[4] = { 1.0f, 0.0f, 0.0f, 0.8f };
	const float colorGreen[4] = { 0.0f, 1.0f, 0.0f, 0.8f };

	float lineY = 50.0f;
	
	CryFixedStringT<256> output;
	CryFixedStringT<32> perkName;
	CryFixedStringT<128> upgradeEvent;

	CRY_ASSERT(m_modules.size() == m_moduleUsage.size());
	
	for (size_t moduleIdx = 0; moduleIdx < m_modules.size(); ++moduleIdx)
	{
		const SModuleDefinition& module = m_modules[moduleIdx];
		const SModuleUsage& moduleUsage = m_moduleUsage[moduleIdx];

		output.clear();
		output.Format("Module '%s': Category '%s' Class '%s' - %s", module.m_name.c_str(), module.m_category.c_str(), module.m_class.c_str(), 
									module.m_maximumTier ? "Maximum Mode" : "Normal Mode");

		CRY_ASSERT(module.m_perkIds.size() > 0);
		const bool isModuleEnabled = pPlayer->IsPerkSet(module.m_perkIds[0]);

		gEnv->pRenderer->Draw2dLabel(50.0f, lineY, 1.3f, isModuleEnabled ? colorGreen : colorRed, false, "%s", output.c_str());
		lineY += 13.0f;
		//////////////////////////////////////////////////////////////////////////
		/// Perks in module
		{
			output = "Perks in module:";

			for (size_t perkIdx = 0; perkIdx < module.m_perkIds.size(); ++perkIdx)
			{
				const SPerkData* pPerkData = CPerkManager::GetInstance()->GetPerkData(module.m_perkIds[perkIdx]);
				if(pPerkData)
				{		
					perkName.clear();
					perkName.Format(" %s ", pPerkData->GetIDName());
					output.append(perkName.c_str());
				}
			}

			gEnv->pRenderer->Draw2dLabel(60.0f, lineY, 1.3f, isModuleEnabled ? colorGreen : colorRed, false, "%s", output.c_str());
			lineY += 13.0f;
		}

		//////////////////////////////////////////////////////////////////////////
		/// Events to upgrade
		{
			//////////////////////////////////////////////////////////////////////////
			// Events to upgrade
			output = "Maximum upgrade:";

			for (size_t statIdx = 0; statIdx < moduleUsage.m_stats.size(); ++statIdx)
			{
				const SModuleUsage::StatUsage& statUsage = moduleUsage.m_stats[statIdx];

				const char* statName = GetStatName(statUsage);

				upgradeEvent.clear();

				if (statUsage.m_mapStatName.empty())
				{
					upgradeEvent.Format(" %s (%d-%d) ", statName, GetCurrentStatValue(statUsage), statUsage.m_statThreshold);
				}
				else
				{
					upgradeEvent.Format(" %s[%s] (%d-%d) ", statName, statUsage.m_mapStatName.c_str(), GetCurrentStatValue(statUsage), statUsage.m_statThreshold);
				}

				output.append(upgradeEvent.c_str());

			}

			gEnv->pRenderer->Draw2dLabel(60.0f, lineY, 1.3f, isModuleEnabled ? colorGreen : colorRed, false, "%s", output.c_str());
			lineY += 13.0f;
		}
	}

}

const char* CSPPerkDistribution::GetStatName(const SModuleUsage::StatUsage& statUsage) const
{
	const char* statName = "UnknownStat";

	if (statUsage.m_statType == SModuleUsage::eStat_Int)
	{
		statName = CPersistantStats::GetNameFromIntStat((EIntPersistantStats)statUsage.m_stat);
	}
	else if (statUsage.m_statType == SModuleUsage::eStat_DerivedInt)
	{
		statName = CPersistantStats::GetNameFromDerivedIntStat((EDerivedIntPersistantStats)statUsage.m_stat);
	}
	else if (statUsage.m_statType == SModuleUsage::eStat_Map)
	{
		statName = CPersistantStats::GetNameFromMapStat((EMapPersistantStats)statUsage.m_stat);
	}
	else if (statUsage.m_statType == SModuleUsage::eStat_Float)
	{
		statName = CPersistantStats::GetNameFromFloatStat((EFloatPersistantStats)statUsage.m_stat);
	}
	else
	{
		CRY_ASSERT(0);
	}

	return statName;
}

uint32 CSPPerkDistribution::GetCurrentStatValue(const SModuleUsage::StatUsage& statUsage) const
{
	uint32 statValue = 0;
	switch(statUsage.m_statType)
	{
	case SModuleUsage::eStat_Int:
		{
			statValue = (uint32)CPersistantStats::GetInstance()->GetStat((EIntPersistantStats)statUsage.m_stat);
		}
		break;

	case SModuleUsage::eStat_DerivedInt:
		{
			statValue = (uint32)CPersistantStats::GetInstance()->GetDerivedStat((EDerivedIntPersistantStats)statUsage.m_stat);
		}
		break;


	case SModuleUsage::eStat_Map:
		{
			statValue = (uint32)CPersistantStats::GetInstance()->GetStat(statUsage.m_mapStatName.c_str(), (EMapPersistantStats)statUsage.m_stat);
		}
		break;

	case SModuleUsage::eStat_Float:
		{
			statValue = (uint32)CPersistantStats::GetInstance()->GetStat((EFloatPersistantStats)statUsage.m_stat);
		}
		break;
	}

	return statValue;
}

#endif

bool CSPPerkDistribution::SModuleUsage::SetStatFromName( const char* statName, const uint32 threshold )
{
	if (!statName)
		return false;

	if (m_stats.size() >= m_stats.max_size())
		return false;

	stack_string name = statName;
	name.MakeLower();

	StatUsage statUsage;
	int statId = -1;
		
	if (name.find("eips_") != stack_string::npos)
	{
		statId = (int)CPersistantStats::GetIntStatFromName(statName);
		if (statId >= 0)
		{
			statUsage.m_stat = (uint16)statId;
			statUsage.m_statType = eStat_Int;
			statUsage.m_statThreshold = threshold;

			m_stats.push_back(statUsage);

			return true;
		}
	}
	else if (name.find("edips_") != stack_string::npos)
	{
		statId = (int)CPersistantStats::GetDerivedIntStatFromName(statName);
		if (statId >= 0)
		{
			statUsage.m_stat = (uint16)statId;
			statUsage.m_statType = eStat_DerivedInt;
			statUsage.m_statThreshold = threshold;

			m_stats.push_back(statUsage);

			return true;
		}
	}
	else if (name.find("emps_") != stack_string::npos)
	{
		stack_string::size_type splitPos = name.find(":");
		if (splitPos != stack_string::npos)
		{
			stack_string mapStatName = name.substr(0, splitPos);
			stack_string mapStatKey = name.substr(splitPos + 1, name.length());

			statId = (int)CPersistantStats::GetMapStatFromName(mapStatName.c_str());
			if (statId >= 0)
			{
				statUsage.m_stat = (uint16)statId;
				statUsage.m_statType = eStat_Map;
				statUsage.m_statThreshold = threshold;
				statUsage.m_mapStatName = mapStatKey.c_str();

				m_stats.push_back(statUsage);

				return true;
			}
		}
	}
	else if (name.find("efps_") != stack_string::npos)
	{
		statId = (int)CPersistantStats::GetFloatStatFromName(statName);
		if (statId >= 0)
		{
			statUsage.m_stat = (uint16)statId;
			statUsage.m_statType = eStat_Float;
			statUsage.m_statThreshold = threshold;

			m_stats.push_back(statUsage);

			return true;
		}
	}

	return false;
}

bool CSPPerkDistribution::SModuleUsage::CheckStatUpgrade( CPersistantStats* pPersistantStats )
{
	CRY_ASSERT(pPersistantStats);
	CRY_ASSERT(m_stats.size() > 0);

	const size_t statsCount = m_stats.size();
	
	bool upgrade = (statsCount > 0);

	float totalProgress = 0.0f;

	for (size_t statIdx = 0; statIdx < statsCount; ++statIdx)
	{
		const StatUsage& statUsage = m_stats[statIdx];

		uint32 statValue = 0;
		switch(statUsage.m_statType)
		{
		case SModuleUsage::eStat_Int:
			{
				statValue = (uint32)pPersistantStats->GetStat((EIntPersistantStats)statUsage.m_stat);
			}
			break;

		case SModuleUsage::eStat_DerivedInt:
			{
				statValue = (uint32)pPersistantStats->GetDerivedStat((EDerivedIntPersistantStats)statUsage.m_stat);
			}
			break;


		case SModuleUsage::eStat_Map:
			{
				statValue = (uint32)pPersistantStats->GetStat(statUsage.m_mapStatName.c_str(), (EMapPersistantStats)statUsage.m_stat);
			}
			break;

		case SModuleUsage::eStat_Float:
			{
				statValue = (uint32)pPersistantStats->GetStat((EFloatPersistantStats)statUsage.m_stat);
			}
			break;
		}

		upgrade &= (statValue >= statUsage.m_statThreshold);

		float progress = statUsage.m_statThreshold!=0 ? (float)statValue / (float)statUsage.m_statThreshold : 0.0f;
		totalProgress += clamp_tpl(progress, 0.0f, 1.0f);
	}
	m_progress = (statsCount > 0) ? totalProgress / (float)statsCount : totalProgress;

	return upgrade;
}