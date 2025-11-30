#ifndef __SPPERKDISTRIBUTION_H__
#define __SPPERKDISTRIBUTION_H__

#include <IPlayerProfiles.h>
#include "PerkManager.h"

#if !defined(_RELEASE)
#define  DEBUG_SP_PERK_DISTRIBUTION		1
#else
#define  DEBUG_SP_PERK_DISTRIBUTION		0
#endif

#define INVALID_PERKS_MODULE_ID 0xFFFFFFFF

//////////////////////////////////////////////////////////////////////////

class CPlayer;

class CSPPerkDistribution : public IPlayerProfileListener
{
	struct SDirtyStatus
	{
	private:

		enum Status
		{
			eStatus_Set = BIT(0),
			eStatus_Dirty = BIT(1)
		};

	public:
		SDirtyStatus()
			: value(0)
		{

		}

		void SetDirty()
		{
			value = (eStatus_Set|eStatus_Dirty);
		}

		void SetNonDirty()
		{
			value &= ~eStatus_Dirty;
		}

		void ClearIfDirty()
		{
			if((value&eStatus_Dirty) != 0)
			{
				value = 0;
			}
		}

		operator bool() const
		{
			return ((value&eStatus_Set) != 0);
		}

		void SetFromSavedProfile(const bool set)
		{
			value = set ? eStatus_Set : 0;
		}

	private:
		uint8 value;
	};

public:

	enum EModuleStats
	{
		eMS_Strength = 0,
		eMS_Stealth = 1,
		eMS_Armor = 2,
		eMS_Speed = 3,
		eMS_Visor = 4,
		eMS_Energy = 5,
		eMS_NumStats = 6
	};

	struct SModuleDefinition
	{
		SModuleDefinition()
			: m_name("")
			, m_class("")
			, m_category("")
			, m_unlocked(false)
			, m_cost(1)
		{
			for(size_t i=0; i<eMS_NumStats; ++i)
			{
				m_uiStats.push_back(0);
			}
		}

		CryFixedArray<EPerks, 2>	m_perkIds;
		CryFixedStringT<32>				m_name;
		CryFixedStringT<16>				m_category;
		CryFixedStringT<12>				m_class;
		CryFixedArray<int, eMS_NumStats> m_uiStats;
		uint32										m_cost;
		uint8											m_categoryIndex;
		SDirtyStatus							m_purchased;
		SDirtyStatus							m_maximumTier;
		bool											m_unlocked;
	};

	struct SModuleUsage
	{
		enum eStatType
		{
			eStat_Invalid      = 0,
			eStat_Int          = BIT(0),
			eStat_DerivedInt   = BIT(1),
			eStat_Map          = BIT(2),
			eStat_Float        = BIT(3),
		};

		struct StatUsage
		{
			StatUsage()
				: m_stat(0xFFFF)
				, m_statType(eStat_Invalid)
				, m_statThreshold(0)
				, m_mapStatName("")
			{

			}

			uint16 m_statType;
			uint16 m_stat;
			uint32 m_statThreshold;
			CryFixedStringT<16>	m_mapStatName;
		};

		typedef CryFixedArray<StatUsage, 2>	TStats;

		SModuleUsage()
			: m_progress(0.0f)
		{
		}

		bool SetStatFromName(const char* statName, const uint32 threshold);
		bool CheckStatUpgrade(CPersistantStats* pPersistantStats);
		ILINE float GetProgress() const { return m_progress; }

		float			 m_progress;
		TStats		 m_stats;
	};

private:

	const static int kMaxModules = 16;
	typedef CryFixedArray<SModuleDefinition, kMaxModules> TModules;
	typedef CryFixedArray<SModuleUsage, kMaxModules>	TModuleUsage;
	typedef uint16 ModuleActivation;

public:

	CSPPerkDistribution();
	virtual ~CSPPerkDistribution();

	//IOnlinePlayerProfileListener
	virtual void		SaveToProfile(IPlayerProfile* pProfile, bool online, unsigned int reason);
	virtual void		LoadFromProfile(IPlayerProfile* pProfile, bool online, unsigned int reason);
	//~IOnlinePlayerProfileListener

	ILINE const int GetCollectedNanosuitUpgradePoints() const { return m_collectedUpgradePoints; }

	ILINE size_t GetNumModules() const { return m_modules.size(); };
	size_t GetNumPurchasedModules() const;

	ILINE const SModuleDefinition* GetModuleDefinition(const uint32 moduleID) const 
	{
		return (moduleID < m_modules.size()) ? &m_modules[moduleID] : NULL;
	}

	ILINE const SModuleUsage* GetModuleUsage(const uint32 moduleID) const 
	{
		return (moduleID < m_moduleUsage.size()) ? &m_moduleUsage[moduleID] : NULL;
	}

	uint32 GetModuleIdByName(const char* name) const;

	void ToggleModule(const char* moduleName);
	void ToggleModule(const uint32 moduleID);

	void RefreshModuleActivationStatus(const CPlayer& clientPlayer);

	void Update(float frameTime);
	void UpdateUnlocks(bool forceUpdate = false);
	bool BuyModule(const char* moduleName, bool alreadyPurchased = false);

	void UnlockAll();
	void LockAll();

	bool IsModuleEnabled(uint32 moduleId) const;
	bool IsModuleAvailable(uint32 moduleId) const;

	void Reset();

	static CSPPerkDistribution* GetInstance() { return s_pThis; }

private:

	SModuleDefinition* FindModuleDefitionByName(const char* name);
	SModuleDefinition* FindModuleDefinition(const uint32 moduleId);

	bool BuyModule(SModuleDefinition& module, bool alreadyPurchased = false);
	void UpgradeModule(SModuleDefinition& module);

	void ReadFromXML();
	void ReadModules(const XmlNodeRef xmlNode);
	void ReadModuleEvents(const uint32 moduleID, const XmlNodeRef xmlNode);
	void ReadModuleStats(const uint32 moduleID, const XmlNodeRef xmlNode);
	void ReadCategories(const XmlNodeRef xmlNode);

	void UpdateUnlocksInternal();

	bool AllModulesUpgraded() const;

	TModules		 m_modules;
	TModuleUsage m_moduleUsage;

	uint32		m_activeModulesBitefield;
	int				m_collectedUpgradePoints;

#if DEBUG_SP_PERK_DISTRIBUTION
	void Debug() const;
	void LogLoadedData() const;
	const char* GetStatName(const SModuleUsage::StatUsage& statUsage) const;
	uint32 GetCurrentStatValue(const SModuleUsage::StatUsage& statUsage) const;

	int				m_debug;
#endif

	static CSPPerkDistribution* s_pThis;
};


//////////////////////////////////////////////////////////////////////////


#endif //__SPPERKDISTRIBUTION_H__

