/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2009.
-------------------------------------------------------------------------
Description: Global Perk data
	- Uses flags and enums for cheap and efficient checking of perks
	- SPerkData will inevitably be spread all over the code base so keeping management of perks as simple as possible
-------------------------------------------------------------------------
History:
- 28:4:2009: Created by Tim Furnish

*************************************************************************/

#include "StdAfx.h"
#include "PerkManager.h"
#include "GameCVars.h"

#include "BasePerk.h"
#include "StampPerk.h"
#include "PlayerPlugin_Perk_TeamPerkWithTimeout.h"
#include "PlayerPlugin_Perk_ModifyValues.h"
#include "ResistantPerk.h"
#include "ProximityPerk.h"
#include "TrackerPerk.h"
#include "EnhancedVisorPerk.h"
#include "MissileCountermeasuresPerk.h"
#include "CloakAwarenessPerk.h"
#include "PhantomPerk.h"
#include "SilentFeetPerk.h"
#include "ThreatAwarenessPerk.h"
#include "FatalityBonus.h"
#include "ECMPerk.h"
#include "MicrowaveBeamPerk.h"
#include "AlienGunshipPerk.h"
#include "BlindSpotPerk.h"
#include "MaximumSuitPerk.h"
#include "HeavyArmorPerk.h"
#include "SensorPackage.h"
#include "XpBonusPerk.h"
#include "LoadoutProPerk.h"
#include "ScoutPerk.h"
#include "EMPBlastPerk.h"
#include "SwarmerPerk.h"

#include "GameXmlParamReader.h"

#include "HUD/HUDUtils.h"
#include "Player.h"
#include "Game.h"
#include "PerkIconData.h"
#include "Utility/StringUtils.h"

#if !defined(PROFILE) && !defined(_RELEASE)
#define MAKE_SURE_ALL_PERK_VALUES_LOADED_FROM_XML		1
#define MAKE_SURE_ALL_PERKS_HAVE_NAMES_AND_DESCRIPTIONS		1
#else
#define MAKE_SURE_ALL_PERK_VALUES_LOADED_FROM_XML		0
#define MAKE_SURE_ALL_PERKS_HAVE_NAMES_AND_DESCRIPTIONS		0
#endif


#define PERK_VAR_STRINGS(myName) "" #myName "",

static const char * s_perkCvarNames[]  =
{
	PERK_CVAR_LIST_INT(PERK_VAR_STRINGS)
	PERK_CVAR_LIST_FLOAT(PERK_VAR_STRINGS)
};

#define PERK_VARIABLE_ENUMIFY(myName) kVarNum_ ## myName,

enum { PERK_CVAR_LIST_INT(PERK_VARIABLE_ENUMIFY) PERK_CVAR_LIST_FLOAT(PERK_VARIABLE_ENUMIFY) kVarNum_numVarsTotal, kVarNum_numIntVars = (kVarNum_perk_xpBonus_percentageIncrease_tierThree + 1) };

//------------------------------------------------------------
// Error reporting
//
static void ReportPerkError_NormalFunc(const char * message, const char * func, int lineNumber)
{
	CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "PERK ERROR! [" __FILE__ " line %d, %s] %s", lineNumber, func, message);
#if (defined(USER_benp) || defined(USER_gary)) && !defined(XENON)
	CRY_ASSERT_MESSAGE(false, message);
#endif
}

#define ReportPerkError(...)            ReportPerkError_Func(string().Format(__VA_ARGS__), __FUNC__, __LINE__)
#define ReportPerkErrorAnywhere(...)    CPerkManager::GetInstance()->ReportPerkError_Func(string().Format(__VA_ARGS__), __FUNC__, __LINE__)

//------------------------------------------------------------
// Pointer to only CPerk instance (it's a singleton class)
//
CPerkManager * CPerkManager::s_instance = NULL;

AUTOENUM_BUILDNAMEARRAY(SPerkData::s_perkDataFlagNames, PerkDataFlagList);

SPerkData::SPerkData()
: m_class("")
{
	m_slot = ePerkSlot_NotInitialised;
	m_validity = ePerkValid_Invalid;
	m_flag = 0;
	m_forcedTiers = 0;
}

SPerkData::~SPerkData()
{
}

void SPerkData::Init(const char * name)
{
	cry_strncpy(m_nameBuffer, strchr(name, '_') + 1, sizeof(m_nameBuffer));
}

void SPerkData::SetAvailability(bool enable, EPerkCategory s)
{
	m_slot = s;
	if(enable)
	{
		if(s == ePerkSlot_Reward)
		{
			m_validity = ePerkValid_Rewards;
		}
		else if(s == ePerkSlot_FatalityBonus)
		{
			m_validity = ePerkValid_FatalityBonus;
		}
		else
		{
			m_validity = ePerkValid_Players;
		}
	}
	else
	{
		m_validity = ePerkValid_Disabled;
	}
}

void SPerkData::SetDefault(bool enable)
{
	if(enable)
	{
		m_flag |= ePerkDataFlag_permanent;
	}
	else
	{
		m_flag &= ~ePerkDataFlag_permanent;
	}
	
}

bool SPerkData::IsDefault() const
{
	return (m_flag & ePerkDataFlag_permanent) == ePerkDataFlag_permanent;
}

string SPerkData::GetDescription() const
{
	CryFixedStringT<64> strHandle, colourTheName;
	strHandle.Format("@perk_%s_desc", m_nameBuffer);
	colourTheName.Format("$8%s$o", GetShowOnScreenName().c_str());

	return CHUDUtils::LocalizeString(strHandle.c_str(), colourTheName.c_str(), NULL);
}

string SPerkData::GetShowOnScreenName() const
{
	CryFixedStringT<64> strHandle;
	strHandle.Format("@perk_%s_name", m_nameBuffer);

	return CHUDUtils::LocalizeString(strHandle.c_str(), NULL, NULL);
}

wstring SPerkData::GetShowOnScreenNameW() const
{
	CryFixedStringT<64> strHandle;
	strHandle.Format("@perk_%s_name", m_nameBuffer);

	return CHUDUtils::LocalizeStringW(strHandle.c_str());
}

const SPerkCategoryData CPerkManager::s_categoryList[] =
{
	{"Agility",       "$6", "Yellow",   eNanoSuitMultiplayerMappedMode_Power},
	{"Combat",        "$4", "Red",      eNanoSuitMultiplayerMappedMode_Armor},
	{"Infiltration",  "$5", "Cyan",     eNanoSuitMultiplayerMappedMode_Stealth},
	{"Tactical",      "$3", "Green",    eNanoSuitMultiplayerMappedMode_Tactical},
	{"Any",           "$8", "Orange",   eNanoSuitMultiplayerMappedMode_Last},
	{"Reward",        "$1", "White",    eNanoSuitMultiplayerMappedMode_Last},
	{"FatalityBonus", "$2", "Blue",     eNanoSuitMultiplayerMappedMode_Last}
};

#define DEFINE_PERKS(n) m_perkList[n].Init(#n);

CPerkManager::CPerkManager(CPerkManager::TReportPerkErrorMethod errorMethod) :
	ILoadingMessageProvider(& m_loadingMessageProviderListNode)
{
	ReportPerkError_Func = errorMethod ? errorMethod : ReportPerkError_NormalFunc;
	CRY_ASSERT(s_instance == NULL);
	s_instance = this;

	PerkList(DEFINE_PERKS);
	RegisterPerkCommands();

	m_defaultPerksCount = 0;
}

#undef DEFINE_PERKS
	
void CPerkManager::RegisterAllPerkCvars()
{
	if (IConsole * pConsole = gEnv->pConsole)
	{
		//We know the int variables are all in one memory block.
		int * pIntVar = (int*)&m_vars;
		for(int i = 0; i < kVarNum_numIntVars; i++)
		{
			//-- Should be safe to mark these dev-only, since they're only initialised by the registration, only referenced by variable, and never changed.
			REGISTER_CVAR2_DEV_ONLY(s_perkCvarNames[i], &pIntVar[i], pIntVar[i], VF_NULL, "");
		}

		//The float variables are in a second block immediately after the int variables
		float * pFloatVar = (float*)pIntVar;
		for(int i = kVarNum_numIntVars; i < kVarNum_numVarsTotal; i++)
		{
			//-- Should be safe to mark these dev-only, since they're only initialised by the registration, only referenced by variable, and never changed.
			REGISTER_CVAR2_DEV_ONLY(s_perkCvarNames[i], &pFloatVar[i], pFloatVar[i], VF_NULL, "");
		}
	}
}

void CPerkManager::UnregisterAllPerkCvars()
{
	if (gEnv->pConsole)
	{
		for(int i = 0; i < kVarNum_numVarsTotal; i++)
		{
			gEnv->pConsole->UnregisterVariable(s_perkCvarNames[i], false);
		}
	}
}

CPerkManager::~CPerkManager()
{
	CRY_ASSERT(s_instance == this);
	s_instance = NULL;

	UnregisterPerkCommands();
	UnregisterAllPerkCvars();
}

void CPerkManager::Init()
{
	CryLog ("[PERK] Init");
	INDENT_LOG_DURING_SCOPE();

	ReadData("Scripts/PerkInfo/PerkInfo.xml", functor(*this, &CPerkManager::ReadInfo));
	ReadData("Scripts/PerkInfo/PerkVars.xml", functor(*this, &CPerkManager::ReadVars));
}

void CPerkManager::ReadData(const char* filename, ReadDataFunc func)
{
	CryLog ("[PERK] Reading perk data from '%s'", filename);

	XmlNodeRef xmlData = GetISystem()->LoadXmlFromFile(filename);
	if(xmlData)
	{
		const CGameXmlParamReader reader(xmlData);
		func(&reader, filename);
	}
	else
	{
		ReportPerkError("Failed to load %s", filename);
	}
}

#if MAKE_SURE_ALL_PERK_VALUES_LOADED_FROM_XML
	static ILINE void DoLog(const char * name, float val) { /* CryLog("READING PERK VARIABLES: %s = %f", name, val); */ }
	static ILINE void DoLog(const char * name, int val) { /* CryLog("READING PERK VARIABLES: %s = %d", name, val); */ }

	namespace {
		template<typename T>
		void CheckVariableWasRead( bool *haveReadVariable, uint32 nIndex, const char *sMyName, const char *filename, T &myVar, CPerkManager::TReportPerkErrorMethod ReportPerkError_Func )
		{		
			if (haveReadVariable[nIndex] == false) 
			{ 
				ReportPerkError("Didn't find value for '%s' in Vars section of file '%s'", sMyName, filename); 
			} 
			DoLog(sMyName, myVar);
		}
	}

	#define CHECK_VARIABLE_WAS_READ_INT(myName) \
	CheckVariableWasRead<int>(haveReadVariable, kVarNum_ ## myName, # myName, filename, m_vars.myName, ReportPerkError_Func );

	#define CHECK_VARIABLE_WAS_READ_FLOAT(myName) \
	CheckVariableWasRead<float>(haveReadVariable, kVarNum_ ## myName, # myName, filename, m_vars.myName, ReportPerkError_Func );

	#define ADDITIONAL_READ_CODE(myName) \
		if(haveReadVariable[kVarNum_ ## myName]) \
		{ \
			ReportPerkError("Vars section in '%s' contains multiple '%s' tags!", filename, # myName); \
		} \
		haveReadVariable[kVarNum_ ## myName] = true;
#else
	#define ADDITIONAL_READ_CODE(myName)
#endif

namespace
{
	template<typename T>
	void ReadFromXML( const char *sMyName, bool &notDoneYet, T &myVar, const XmlNodeRef childRef, const char * childName, const char *filename, bool *haveReadVariable, uint32 nIndex, CPerkManager::TReportPerkErrorMethod ReportPerkError_Func)
	{
		if (0 == stricmp(sMyName, childName))
		{
			if (childRef->getAttr("value", myVar) == false )
			{
				ReportPerkError("Vars section in '%s' contains a '%s' tag which doesn't specify a value!", filename, sMyName);
			}
#if MAKE_SURE_ALL_PERK_VALUES_LOADED_FROM_XML
			if(haveReadVariable[nIndex])
			{
				ReportPerkError("Vars section in '%s' contains multiple '%s' tags!", filename, sMyName);
			}
			haveReadVariable[nIndex] = true;
#endif
			notDoneYet = false;
		}
	}
}


void CPerkManager::ReadVars(const CGameXmlParamReader* reader, const char * filename)
{
#if MAKE_SURE_ALL_PERK_VALUES_LOADED_FROM_XML
	bool haveReadVariable[kVarNum_numVarsTotal];
	memset (& haveReadVariable, 0, sizeof(haveReadVariable));

	// TODO: PerkLock console command currently not functioning... when (if? ) it returns, it might not even use these variables.
	// However, let's keep 'em for the time being; they should be happy to default to 0 and don't need to be read in from the XML file.
	haveReadVariable[kVarNum_perk_lockedPerksA] = true;
	haveReadVariable[kVarNum_perk_lockedPerksB] = true;
#endif

	// Clear memory outside of all conditional bits!
	// Better to have it zero'd if the load fails than to have it full of random values...
	memset (& m_vars, 0, sizeof(m_vars));

	// Remove old CVars
	UnregisterAllPerkCvars();

	const int childCount = reader->GetUnfilteredChildCount();

	for (int j = 0; j < childCount; ++ j)
	{
		const XmlNodeRef childRef = reader->GetFilteredChildAt(j);
		if(childRef)
		{
			const char * childName = childRef->getTag();
			bool notDoneYet = true;

			//We know the int variables are all in one memory block.
			int * pIntVar = (int*)&m_vars;
			for(int i = 0; i < kVarNum_numIntVars && notDoneYet; i++)
			{
#if MAKE_SURE_ALL_PERK_VALUES_LOADED_FROM_XML
				ReadFromXML<int>( s_perkCvarNames[i], notDoneYet, pIntVar[i], childRef, childName, filename, haveReadVariable, i, ReportPerkError_Func );
#else
				ReadFromXML<int>( s_perkCvarNames[i], notDoneYet, pIntVar[i], childRef, childName, filename, NULL, 0, ReportPerkError_Func );
#endif
			}

			//The float variables are in a second block immediately after the int variables
			float * pFloatVar = (float*)pIntVar;
			for(int i = kVarNum_numIntVars; i < kVarNum_numVarsTotal && notDoneYet; i++)
			{
#if MAKE_SURE_ALL_PERK_VALUES_LOADED_FROM_XML
				ReadFromXML<float>( s_perkCvarNames[i], notDoneYet, pFloatVar[i], childRef, childName, filename, haveReadVariable, i, ReportPerkError_Func );
#else
				ReadFromXML<float>( s_perkCvarNames[i], notDoneYet, pFloatVar[i], childRef, childName, filename, NULL, 0, ReportPerkError_Func );
#endif
			}

			if (notDoneYet)
			{
				ReportPerkError("Unexpected tag '%s' found in Vars section of '%s'", childName, filename);
			}
		}
	}


#if MAKE_SURE_ALL_PERK_VALUES_LOADED_FROM_XML
	PERK_CVAR_LIST_INT(CHECK_VARIABLE_WAS_READ_INT)
	PERK_CVAR_LIST_FLOAT(CHECK_VARIABLE_WAS_READ_FLOAT)
#endif

	// Add CVars
	RegisterAllPerkCvars();
}

void CPerkManager::ReadInfo(const CGameXmlParamReader* reader, const char * filename)
{
	const int childCount = reader->GetUnfilteredChildCount();
	int countDefaultPerks = 0;

	const bool  needMatchingEPD = (g_pGameCVars->g_EPD == 3);

	for(int j=0; j<childCount; j++)
	{
		const XmlNodeRef perkData = reader->GetFilteredChildAt(j);
		if(perkData)
		{
			if (0 == stricmp("DefinePerk", perkData->getTag()))
			{
				int enable = 0;
				perkData->getAttr("enable", enable);

				if (needMatchingEPD)
				{
					if (enable)
					{
						int  epd;
						const bool  gotEPD = perkData->getAttr("EPD", epd);
						enable = (gotEPD && (epd == g_pGameCVars->g_EPD));
					}
				}

				const char * perkName = perkData->getAttr("ID");
				const char * slotName = perkData->getAttr("category");
				const char* perkClass = perkData->getAttr("class");
				EPerks perkID = FindPerkNumberByName(perkName);
				EPerkCategory category = FindPerkCategoryByName(slotName);

				uint8 forcedTiers = 0;
				if(perkData->haveAttr("forcedTiers"))
				{
					const string strForcedTiers(perkData->getAttr("forcedTiers"));
					const int length = strForcedTiers.length();
					for(int i = 0; i < length; ++i)
					{
						const int tier = atoi(strForcedTiers.substr(i, 1).c_str());
						CRY_ASSERT(tier > 0 && tier <= 3);
						forcedTiers |= (1 << tier);
					}
				}

				if (perkID == ePerk_Null)
				{
					ReportPerkError("There's no perk by the name of '%s' - skipping tag %d of PerkList in '%s'", perkName, j, filename);
				}
				else if (category == ePerkSlot_NotInitialised)
				{
					ReportPerkError("There's no category by the name of '%s' for perk '%s' - skipping tag %d of PerkList in '%s'", slotName, perkName, j, filename);
				}
				else
				{
					m_perkList[perkID].SetAvailability(enable ? true : false, category);
					m_perkList[perkID].m_class = perkClass;
					m_perkList[perkID].m_forcedTiers = forcedTiers;

					int defaultPerk = 0;

					if(perkData->getAttr("default", defaultPerk))
					{
						countDefaultPerks += defaultPerk ? 1 : 0;
					}

					if(defaultPerk)
					{
						if (category == ePerkSlot_Reward)
						{
							ReportPerkError("Shouldn't set perk %s as being both a reward AND on by default!", perkName);
						}
						else
						{
							m_perkList[perkID].SetDefault(defaultPerk ? true : false);
							AddDefaultPerk(perkID);
						}
					}
				}
			}
			else
			{
				ReportPerkError("Only expected 'DefinePerk' tags within PerkList in '%s', but found a '%s' tag...", filename, perkData->getTag());
			}
		}
	}

	CryLog ("[PERK] %d perks are marked as defaults (can cope with up to %d)", countDefaultPerks, CPerkChoice::k_maxPermaPerks);
	CRY_ASSERT_MESSAGE(countDefaultPerks <= CPerkChoice::k_maxPermaPerks, string().Format("%d perks marked as permanent/default, but can only cope with up to %d", countDefaultPerks, CPerkChoice::k_maxPermaPerks));

#if MAKE_SURE_ALL_PERKS_HAVE_NAMES_AND_DESCRIPTIONS
	{
		CryLog ("[PERK] Making sure all perks have names and descriptions...");
		INDENT_LOG_DURING_SCOPE();

		for (int i = 0; i < ePerk_Last; ++ i)
		{
			const SPerkData * data = GetPerkData(i);
			if (data->m_validity != ePerkValid_Disabled)
			{
				const string nameString = data->GetShowOnScreenName();
				if(!gEnv->IsEditor())	//strings aren't loaded in the editor at this point...
				{
					CryLog("Perk %d ID '%s' name '%s'", i, data->GetIDName(), nameString.c_str());
					if (nameString[0] == '@' || nameString[0] == '\0')
					{
						ReportPerkError ("%s perk has no name specified in string look-up table: \"%s\"", data->GetIDName(), nameString.c_str());
					}

					// We currently don't need to provide a description for perks given as rewards, although this may change... [TF]
					if (data->m_validity != ePerkValid_Rewards)
					{
						const string descString = data->GetDescription();
						if (descString[0] == '@' || descString[0] == '\0')
						{
							ReportPerkError ("%s perk has no description specified in string look-up table: \"%s\"", data->GetIDName(), descString.c_str());
						}
					}
				}
			}
			else
			{
				CryLog ("Perk %d ID '%s' disabled", i, data->GetIDName());
			}
		}
	}
#endif
}

unsigned int CPerkManager::Count( const EPerkValidFor valid_for )
{
	unsigned int count = 0;

	// count the valid perks returned by GetNext.
	
	for( EPerks pid = Begin( valid_for ); 
			 pid != End( );
			 pid = GetNextId( pid, valid_for ) )
	{
		count++;
	}
	return count;
}

const SPerkData* CPerkManager::GetPerkData( const EPerks id )
{
	if( id >= 0 && id < End() )
	{
		return &(m_perkList[id]);
	}

	ReportPerkError("Bad value %d passed into GetPerkData", id);
	return NULL;
}

ENanoSuitMultiplayerMappedMode CPerkManager::GetPerkRequiredSuitMode(EPerks perk)
{
	const SPerkData* pd = GetPerkData(perk);
	EPerkCategory category = pd ? pd->m_slot : ePerkSlot_Any;
	CRY_ASSERT_MESSAGE(category >= 0 && category < ePerkSlot_Last, string().Format("Perk %d has invalid perk category %d! Valid range is 0 to %d", perk ,category, ePerkSlot_Last - 1));
	return s_categoryList[category].m_nanosuitMode;
}

EPerks CPerkManager::FindPerkNumberByName(const char * name)
{
	for (int i = 0; i < ePerk_Last; ++ i)
	{
		if (strcmpi(m_perkList[i].GetIDName(), name) == 0)
		{
			return (EPerks) i;
		}
	}

	return ePerk_Null;
}

EPerkCategory CPerkManager::FindPerkCategoryByName(const char * name)
{
	for (int i = 0; i < ePerkSlot_Last; ++ i)
	{
		if (strcmpi(s_categoryList[i].m_name, name) == 0)
		{
			return (EPerkCategory) i;
		}
	}

	return ePerkSlot_NotInitialised;
}

EPerkValidFor CPerkManager::IsPerkAllowed( const EPerks id_flag )
{
	CRY_FIXME(14,8,2009, "This function shouldn't support bad EPerks values being passed in! This should be an assert rather than a check which goes through to the final build!");

	if(id_flag >= 0 && id_flag < ePerk_Last)
	{
		return GetPerkData(id_flag)->m_validity;
	}

	return ePerkValid_Invalid;
}

EPerks CPerkManager::Begin( const EPerkValidFor valid_for )
{
	return GetNextId( static_cast<EPerks>(-1), valid_for );
}

EPerks CPerkManager::GetNextId( const EPerks id_flag, const EPerkValidFor valid_for )
{
	int retid = (int) id_flag;
	EPerks nextPerk = (EPerks) retid;
	bool invalid = true;
	while( invalid && nextPerk < ePerk_Last )
	{
		nextPerk = (EPerks) ++retid;
		invalid = !(valid_for & IsPerkAllowed( nextPerk ));
	}

	return nextPerk < ePerk_Last ? nextPerk : ePerk_Last;
}

int CPerkManager::LookUpLoadingMessage(int getNum, string * toHere) const
{
	int total = 0;

	for (int i = 0; i < ePerk_Last; ++ i)
	{
		const SPerkData * data = s_instance->GetPerkData(i);

		// TODO: When have support for perks being locked and then earned through play, skip locked perks!
		if (data->m_validity != ePerkValid_Disabled && data->m_validity != ePerkValid_Rewards)
		{
			if (getNum == 0)
			{
				*toHere = data->GetDescription();
				return -1;
			}

			++ total;
			getNum --;
		}
	}

	assert (toHere == NULL);
	return total;
}

int CPerkManager::GetNumMessagesProvided() const
{
	return LookUpLoadingMessage();
}

string CPerkManager::GetMessageNum(int num) const
{
	string response;
	LookUpLoadingMessage(num, & response);
	return response;
}

void CPerkManager::NetSerialize(TSerialize ser, EEntityAspects aspect, uint8 profile, int flags)
{
	if(aspect == eEA_GameServerC)
	{
		ser.Value("lockedPerksA", m_vars.perk_lockedPerksA, 'i32');
		ser.Value("lockedPerksB", m_vars.perk_lockedPerksB, 'i32');
	}
}

CPerkChoice::CPerkChoice(uint64 initialValue)
{
	m_perkFlags = initialValue;
	m_allowed = true;
}

bool ShouldCreatePerk(EPerks perk)
{
	const SPerkData* pPerkData = CPerkManager::GetInstance()->GetPerkData(perk);
	if (pPerkData != NULL && (pPerkData->m_validity != ePerkValid_Invalid && pPerkData->m_validity != ePerkValid_Disabled))
	{
		return true;
	}

	return false;
}

CBasePerk* CreatePerk(CPlayer * player, EPerks perk, CBasePerk* pInstance, bool bNetSerialisable)
{
	CRY_ASSERT(player);

	if (pInstance)
	{
		pInstance->SetOwnerPlayer(player);
		pInstance->SetPerkID(perk);
		if (bNetSerialisable)
		{
			player->AddNetSerialisablePerk(perk);
		}

		const SPerkData* pPerkData = CPerkManager::GetInstance()->GetPerkData(perk);
		if(pPerkData && pPerkData->m_forcedTiers)
		{
			pInstance->SetForcedTiers(pPerkData->m_forcedTiers);
		}

		return pInstance;
	}

	return NULL;
}

CBasePerk* CPerkChoice::AllocateInstance(CPlayer * player, EPerks perk)
{
#define GENERATE_INSTANCE(ePerk, instance)									GENERATE_PERK_INSTANCE(ePerk, instance, false)
#define GENERATE_INSTANCE_NETSERIALISABLE(ePerk, instance)	GENERATE_PERK_INSTANCE(ePerk, instance, true)

#define GENERATE_PERK_INSTANCE(ePerk, instance, netSer)																				\
	if(perk == ePerk)																																						\
	{																																														\
		return CreatePerk(player, ePerk, new instance, netSer);																		\
	}

	if(ShouldCreatePerk(perk))
	{
		const CPerkManager::SPerkVars * perkVars = CPerkManager::GetInstance()->GetVars();


		GENERATE_INSTANCE_NETSERIALISABLE(ePerk_Stamp, CStampPerk);
		GENERATE_INSTANCE_NETSERIALISABLE(ePerk_TeamSuitBoost, CMaximumSuitPerk());
		GENERATE_INSTANCE_NETSERIALISABLE(ePerk_TeamSuperRadar, CPlayerPlugin_Perk_TeamPerkWithTimeout(eTeamPerk_Radar, perkVars->perk_teamRadar_timeUntilDeactivate, "StartRadar", "StopRadar"));
		GENERATE_INSTANCE_NETSERIALISABLE(ePerk_EMPBlast, CEMPBlastPerk);
		GENERATE_INSTANCE_NETSERIALISABLE(ePerk_Swarmer, CSwarmerPerk);
		GENERATE_INSTANCE(ePerk_FragResistant, CResistantPerk(EPE_DamageHandlingTarget, "frag", &perkVars->perk_FragResistant_damageMultiplier, &perkVars->perk_FragResistant_damageMultiplier, "Perk_FragResistant", NULL, "cw2_player_fx", "c2mp_shrapnelResistant", &perkVars->perk_FragResistant_suitLayerOverrideR, &perkVars->perk_FragResistant_suitLayerOverrideG, &perkVars->perk_FragResistant_suitLayerOverrideB, &perkVars->perk_FragResistant_suitLayerOverrideTimer));
		GENERATE_INSTANCE(ePerk_Deflection, CResistantPerk(EPE_DamageHandlingTarget, "bullet", &perkVars->perk_deflection_damageMultiplier, &perkVars->perk_deflection_damageMultiplier_Maximum, "Perk_Deflection", "perk_fx.deflection.deflect", "cw2_player_fx", "cw2_deflection"));
		GENERATE_INSTANCE(ePerk_ProximityAlarm, ProximityPerk());
		GENERATE_INSTANCE(ePerk_Tracker, CTrackerPerk());
		GENERATE_INSTANCE(ePerk_WeaponPro, CPlayerPlugin_Perk_WeaponPro);
		GENERATE_INSTANCE(ePerk_EnhancedVisor, EnhancedVisorPerk);
		GENERATE_INSTANCE_NETSERIALISABLE(ePerk_DetonationDelay, CMissileCountermeasuresPerk);
		GENERATE_INSTANCE(ePerk_CloakAwareness, CloakAwarenessPerk(&perkVars->perk_cloakAwareness_Range, &perkVars->perk_cloakAwareness_TimeTillFlickerTierTwo, &perkVars->perk_cloakAwareness_TimeTillFlickerTierThree, &perkVars->perk_cloakAwareness_FlickerTime, &perkVars->perk_cloakAwareness_TimeFromUncloakToKill));
		GENERATE_INSTANCE(ePerk_Phantom, PhantomPerk);
		GENERATE_INSTANCE(ePerk_SilentFeet, CSilentFeetPerk(&perkVars->perk_silentFeet_killRange, &perkVars->perk_silentFeet_scaleEnergyConsumption, &perkVars->perk_silentFeet_scaleEnergyConsumption_Maximum));
		GENERATE_INSTANCE(ePerk_ThreatAwareness, CThreatAwarenessPerk);
		GENERATE_INSTANCE(ePerk_HeavyArms, CLoadoutProPerk);
		GENERATE_INSTANCE(ePerk_ECM, CECMPerk());
		GENERATE_INSTANCE(ePerk_Mobility, CPlayerPlugin_Perk_Mobility);
		GENERATE_INSTANCE(ePerk_FatalityBonus, CFatalityBonus);
		GENERATE_INSTANCE(ePerk_MicrowaveBeam, CMicrowaveBeamPerk);
		GENERATE_INSTANCE(ePerk_AlienGunship, CAlienGunshipPerk);
		GENERATE_INSTANCE(ePerk_BlindSpot,		CBlindSpotPerk);
		GENERATE_INSTANCE(ePerk_HeavyArmor, CHeavyArmorPerk(perkVars->perk_HeavyArmor_burnAbsorption, perkVars->perk_HeavyArmor_burnAbsorption_Maximum));
		GENERATE_INSTANCE(ePerk_SensorPackage, CSensorPackagePerk);
		GENERATE_INSTANCE(ePerk_XPBonusArmor, CXpBonusPerk);
		GENERATE_INSTANCE(ePerk_XPBonusStealth, CXpBonusPerk);
		GENERATE_INSTANCE(ePerk_XPBonusPower, CXpBonusPerk);
		GENERATE_INSTANCE(ePerk_Scout, CScoutPerk);
		GENERATE_INSTANCE(ePerk_PointFireEnhance, CPlayerPlugin_Perk_PointFireEnhance);
		GENERATE_INSTANCE(ePerk_RapidFire, CPlayerPlugin_Perk_RapidFire);
		GENERATE_INSTANCE(ePerk_AimEnhance, CPlayerPlugin_Perk_AimEnhance);
		GENERATE_INSTANCE(ePerk_HeavyWeaponPro, CPlayerPlugin_Perk_HeavyWeaponPro);
		GENERATE_INSTANCE(ePerk_NanosuitSensor, ProximityPerk);
		GENERATE_INSTANCE(ePerk_MotorStabilisation, CPlayerPlugin_Perk_AimEnhance);
		GENERATE_INSTANCE(ePerk_WeightsTraining, CPlayerPlugin_Perk_HeavyWeaponPro);
		GENERATE_INSTANCE(ePerk_ReflexStimulusPack, CPlayerPlugin_Perk_WeaponPro);
		GENERATE_INSTANCE(ePerk_ElectromagneticVisor, CThreatAwarenessPerk);
		GENERATE_INSTANCE(ePerk_CarbonFibreBracers, CPlayerPlugin_Perk_PointFireEnhance);
		GENERATE_INSTANCE(ePerk_LightweightCombatVest, CPlayerPlugin_Perk_Mobility);


		GENERATE_INSTANCE(perk, CBasePerk);

		CRY_ASSERT_MESSAGE(false, "Failed to create perk instance!");

	}
	return NULL;

#undef GENERATE_INSTANCE
#undef GENERATE_INSTANCE_NETSERIALISABLE
#undef GENERATE_PERK_INSTANCE
}

bool CPerkChoice::SetPerkActiveInternal(EPerks perkIndex, const bool enable)
{
	assert (perkIndex > ePerk_Null && perkIndex < ePerk_Last);
	CPerkManager * perkInstance = CPerkManager::GetInstance();
	const SPerkData * perkData = perkInstance->GetPerkData(perkIndex);
	const SPerkCategoryData * slotData = & CPerkManager::s_categoryList[perkData->m_slot];

	if (!m_allowed && enable)
	{
		CryLog("Perks have been disallowed for this local player.");
		return false;
	}

	if (enable == IsPerkActive(perkIndex))
	{
		if(perkData->m_slot != ePerkSlot_NotInitialised)
		{
			CryLog("    %s[%s]$1 %s is already %s\n", slotData->m_colour, slotData->m_name, perkData->GetIDName(), enable ? "activated" : "deactivated");
		}
		else
		{
			CryLog("CPerkChoice::SetPerkActiveInternal - Perk %s failed to initialise",  perkData->GetIDName());
		}
		return false;
	}

	if(enable)
	{
#if PERK_USE_SLOT_SYSTEM
		uint64 bit = 1;
		for(int i = 0; i < ePerk_Last; i++)
		{
			if(perkInstance->GetPerkData(i)->m_slot == perkData->m_slot && IsPerkBitActive(bit))
			{
				m_perkFlags &= ~PERKBIT(i);
				CryLog("    %s[%s]$1 Deactivated %s for %s\n", slotData->m_colour, slotData->m_name, perkInstance->GetPerkData(i)->m_name.c_str(), perkData->m_name.c_str());
			}
			bit <<= 1;
		}
#else
		if(perkData->m_validity != ePerkValid_Rewards && !perkData->IsDefault())
		{
			// Only count non team perks and non default perks!

			int numNonTeamPerks = CountPerksActive() - CountPerksOfTypeActive(ePerkSlot_Reward) - CountDefaultPerks();
			uint64 bit = 1;
			int i = 0;

			// Only disable non team perks and non default perks!
			while (numNonTeamPerks >= k_maxPickedPerks)
			{
				CRY_ASSERT(i < ePerk_Last);
				const SPerkData * nthPerkData = perkInstance->GetPerkData(i);
				if (IsPerkBitActive(bit) && (nthPerkData->m_slot != ePerkSlot_Reward) && (!nthPerkData->IsDefault()) )
				{
					SetPerkActiveInternal((EPerks)i, false);
					-- numNonTeamPerks;
				}
				bit <<= 1;
				++ i;
			}
		}
		else if(perkData->m_validity == ePerkValid_Rewards)
		{
				//Currently Allowed multiple team perks at once...
#if 0
			uint64 bit = 1;

			for(int i = 0; i < ePerk_Last; i++)
			{
				if(IsPerkBitActive(bit) && perkInstance->GetPerkData(i)->m_validity == ePerkValid_Rewards)
				{
					SetPerkActiveInternal((EPerks)i, false);
					break;
				}
				bit <<= 1;
			}
#endif
		}

#endif
		m_perkFlags |= PERKBIT(perkIndex);
		CryLog("    %s[%s]$1 Activated %s\n", slotData->m_colour, slotData->m_name, perkData->GetIDName());
	}
	else
	{
		m_perkFlags &= ~PERKBIT(perkIndex);
		CryLog("    %s[%s]$1 Deactivated %s\n", slotData->m_colour, slotData->m_name, perkData->GetIDName());
	}

	return true;
}

bool CPerkChoice::SetPerkActive(EPerks perkIndex, bool enable)
{
	if (perkIndex <= ePerk_Null || perkIndex >= ePerk_Last)
	{
		GameWarning("Perk index %d is outside valid range!", perkIndex);
		return false;
	}

	if (enable)
	{
		CPerkManager * perkInstance = CPerkManager::GetInstance();

		if (g_pGameCVars && (perkInstance->GetLockedPerksBitfield() & PERKBIT(perkIndex)))
		{
			CryLog ("Can't enable perk '%s' because that perk is locked by the server!", perkInstance->GetPerkData(perkIndex)->GetIDName());
			enable = false;
		}
	}

	return SetPerkActiveInternal(perkIndex, enable);
}

void CPerkManager::AddDefaultPerksToBitfield(uint64 &bitfield)
{
#if !defined(_RELEASE)
	int defaultCount = 0;
#endif
	for(int i = 0; i < ePerk_Last; i++)
	{
		EPerks perk = (EPerks) i;
		if(GetPerkData(perk)->IsDefault())
		{
			bitfield |= PERKBIT(i);
#if !defined(_RELEASE)
			defaultCount++;
#endif
		}
	}
#if !defined(_RELEASE)
	CRY_ASSERT_MESSAGE(defaultCount == m_defaultPerksCount, "Something's gone wrong initializing default perks");
#endif

}

bool CPerkManager::IsTeamPerk(const EPerks perkId)
{
	bool  is = false;
	if (const SPerkData* pPerkData=GetPerkData(perkId))
	{
		is = (pPerkData->m_validity == ePerkValid_Rewards);
	}
	return is;
}

int CPerkChoice::CountPerksActive() const
{
	int total = 0;
	uint64 bit = 1;

	for(int i = 0; i < ePerk_Last; i++)
	{
		total += (IsPerkBitActive(bit)) ? 1 : 0;
		bit <<= 1;
	}

	return total;
}

int CPerkChoice::CountDefaultPerks() const
{
	int total = 0;
	uint64 bit = 1;

	CPerkManager * perkInstance = CPerkManager::GetInstance();

	for(int i = 0; i < ePerk_Last; i++)
	{
		total += (IsPerkBitActive(bit) && perkInstance->GetPerkData(i)->IsDefault()) ? 1 : 0;
		bit <<= 1;
	}

	return total;
}

int CPerkChoice::CountPerksOfTypeActive(EPerkCategory category) const
{
	int total = 0;
	uint64 bit = 1;

	CPerkManager * instance = CPerkManager::GetInstance();

	for(int i = 0; i < ePerk_Last; i++)
	{
		total += (IsPerkBitActive(bit) && instance->GetPerkData(i)->m_slot == category) ? 1 : 0;
		bit <<= 1;
	}

	return total;
}

string CPerkChoice::GetListAsString() const
{
	string output = "";
	bool got = false;
	uint64 bit = 1;

	for(int i = 0; i < ePerk_Last; i++)
	{
		if (IsPerkBitActive(bit))
		{
			if (got)
			{
				output += "+";
			}
			else
			{
				got = true;
			}
			output = string(output + CPerkManager::GetInstance()->GetPerkData(i)->GetIDName());
		}
		bit <<= 1;
	}

	return got ? output : string("none");
}
