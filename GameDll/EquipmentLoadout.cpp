/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2007.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Equipment Loadouts for C2MP

-------------------------------------------------------------------------
History:
- 18:09:2009  : Created by Ben Johnson

*************************************************************************/

#include "StdAfx.h"
#include "EquipmentLoadout.h"
#include "Actor.h"
#include "Player.h"
#include "Item.h"
#include "IItemSystem.h"
#include "IFlashPlayer.h"
#include "StringUtils.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"
#include "HUD/HUD.h"
#include "HUD/HUDEventWrapper.h"
#include "HUD/HUDUtils.h"
#include "PersistantStats.h"
#include "SkillAssessments.h"
#include "TypeInfo_impl.h"
#include "WeaponSystem.h"
#include "Utility/CryWatch.h"
#include "Utility/DesignerWarning.h"
#include "LocalPlayerComponent.h"

#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/Menu3dModels/MenuRender3DModelMgr.h"
#include "FrontEnd/Menu3dModels/FrontEndModelCache.h"

#include "GameRulesModules/IGameRulesSpawningModule.h"
#include "GameRulesModules/IGameRulesRoundsModule.h"
#include "GameRulesModules/IGameRulesStateModule.h"
#include "GameRulesModules/IGameRulesObjectivesModule.h"

#include "GameCodeCoverage/GameCodeCoverageTracker.h"

#include "GameRulesTypes.h"

#include "Network/Lobby/GameAchievements.h"
#include "Network/Lobby/GameLobbyData.h"
#include "Network/Lobby/GameLobby.h"

#ifdef SERVER_CHECKS
#include "AntiCheatManager.h"
#endif

//------------------------------------------------------------------------
#define EQUIPMENT_LOADOUT_ITEMS_XML_PATH		"Scripts/GameRules/EquipmentLoadoutItems.xml"
#define EQUIPMENT_LOADOUT_PACKAGES_XML_PATH		"Scripts/GameRules/EquipmentLoadoutPackages.xml"
#define EQUIPMENT_LOADOUT_PROFILE_PATH		"Multiplayer.EquipmentLoadout"

#define INVALID_INDEX -1

#define EQUIPMENT_LOADOUT_WEAPON_SUBCATEGORY_SECONDARY 0

static TKeyValuePair<CEquipmentLoadout::EEquipmentLoadoutCategory,const char*>
s_equipmentLoadoutCategories[] = {  
	{CEquipmentLoadout::eELC_NONE,""},
	{CEquipmentLoadout::eELC_WEAPON,"Weapon"},
	{CEquipmentLoadout::eELC_EXPLOSIVE,"Explosive"},
	{CEquipmentLoadout::eELC_ATTACHMENT,"Attachment"},
	{CEquipmentLoadout::eELC_PERK,"Perk"},
};

#define EQUIP_PAIR(a) { CEquipmentLoadout::a, #a },

static TKeyValuePair<CEquipmentLoadout::EEquipmentPackageGroup, const char*> s_equipmentPackageGroups[] =
{
	EQUIPMENT_PACKAGE_TYPES(EQUIP_PAIR)
};

#undef EQUIP_PAIR

AUTOENUM_BUILDNAMEARRAY(s_packageGroupNames, EQUIPMENT_PACKAGE_TYPES);



//------------------------------------------------------------------------
// CEquipmentLoadout::SEquipmentPackage
//------------------------------------------------------------------------

// Takes the display name string and tries to get a string with an added postfix
const bool CEquipmentLoadout::SEquipmentPackage::GetDisplayString(string& outDisplayStr, const char* szPostfix) const
{
	// Don't clear outDisplayStr, a default might be set.

	if (!m_displayName.empty() && m_displayName.at(0) == '@')
	{
		if (ILocalizationManager* pLocMgr = gEnv->pSystem->GetLocalizationManager())
		{
			string tempString;
			tempString.Format("%s%s", m_displayName.c_str(), szPostfix);
			const char *tempStringPtr = tempString.c_str();

			SLocalizedInfoGame outInfo;
			if (pLocMgr->GetLocalizedInfoByKey((tempStringPtr + 1), outInfo)) // check if the string exists (minus @)
			{
				wstring wcharstr = outInfo.swTranslatedText;
				CryStringUtils::WStrToUTF8(wcharstr, outDisplayStr);

				return true;
			}
		}
	}

	return false;
}



const uint8 CEquipmentLoadout::SEquipmentPackage::GetSlotItem(const EEquipmentLoadoutCategory slotCategory, const int Nth, const bool bDefault/*=false*/) const
{
	CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout();

	// Deal with any overridden special cases first
	const bool bGameActive = g_pGame->GetFlashMenu()->IsGameActive();
	if (bGameActive)
	{
		switch(slotCategory)
		{
		case CEquipmentLoadout::eELC_PERK:
			{
				// Perks disabled
				if (g_pGameCVars->g_allowSuitPerks == eASP_None)
				{
					return 0;
				}
				else if (g_pGameCVars->g_allowSuitPerks == eASP_AutoArmourOnly)
				{
					if (Nth == 0)
					{
						int numItems = pEquipmentLoadout->m_allItems.size();
						for (int i = 0; i < numItems; ++ i)
						{
							if ((pEquipmentLoadout->m_allItems[i].m_category == eELC_PERK) && (pEquipmentLoadout->m_allItems[i].m_perkId == ePerk_AutoArmour))
							{
								return (uint8) i;
							}
						}
						return 0;
					}
					else
					{
						return 0;
					}
				}
			}
			break;
		case CEquipmentLoadout::eELC_EXPLOSIVE:
			{
				// Explosives disabled
				if (g_pGameCVars->g_allowExplosives == 0 || strlen(g_pGameCVars->g_forceHeavyWeapon->GetString()) > 0)
				{
					return 0;
				}
			}
			break;
		case CEquipmentLoadout::eELC_WEAPON:
			{
				if(strlen(g_pGameCVars->g_forceHeavyWeapon->GetString()) > 0)
				{
					return 0; //No Weapons of any kind
				}

				// PrimaryWeapon overridden
				if (Nth == 0 && g_pGameCVars->g_forceWeapon != -1)
				{
					return g_pGameCVars->g_forceWeapon;
				}
			}
			break;
		}
	}

	// Get Nth slot contents
	int slotCount = 0;
	for (int i=0; i<EQUIPMENT_LOADOUT_NUM_SLOTS; i++)
	{
		uint8 contentsValue = bDefault ? m_defaultContents[i] : m_contents[i];
		CEquipmentLoadout::EEquipmentLoadoutCategory curSlotCategory = pEquipmentLoadout->GetSlotCategory(i);
		if (slotCategory == curSlotCategory)	
		{
			if (slotCount == Nth)
			{
				if (bGameActive && (slotCategory == eELC_PERK) && (g_pGameCVars->g_allowSuitPerks == eASP_NoAutoArmour))
				{
					if (contentsValue < pEquipmentLoadout->m_allItems.size())
					{
						if (pEquipmentLoadout->m_allItems[contentsValue].m_perkId == ePerk_AutoArmour)
						{
							return 0;
						}
					}
				}
				return contentsValue;
			}

			++slotCount;
		}
	}

	// Not found
	return 0;
}

void CEquipmentLoadout::SEquipmentPackage::GetAttachmentItems(int weaponNth, CEquipmentLoadout::TDefaultAttachmentsArr& attachmentsArr) const
{
	attachmentsArr.clear();

	CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout();
	if (weaponNth == 0 && g_pGameCVars->g_forceWeapon != -1)
	{
		// When forcing weapon, set the attachments to be default.
		pEquipmentLoadout->GetAvailableAttachmentsForWeapon(g_pGameCVars->g_forceWeapon, NULL, &attachmentsArr);

		return;
	}

	if(strlen(g_pGameCVars->g_forceHeavyWeapon->GetString()) > 0)
	{
		//No attachments on heavy weapons
		return;
	}

	uint8 weaponId = 0; // Store the weapon to get attachments for

	// Get Nth slot contents
	int weaponCount = 0;
	int attachmentCount = 0;
	for (int i=0; i<EQUIPMENT_LOADOUT_NUM_SLOTS; i++)
	{
		uint8 contentsValue = m_contents[i];
		CEquipmentLoadout::EEquipmentLoadoutCategory curSlotCategory = pEquipmentLoadout->GetSlotCategory(i);
		if (curSlotCategory == CEquipmentLoadout::eELC_WEAPON)
		{
			if (weaponCount == weaponNth)
			{
				weaponId = contentsValue;
			}

			if (weaponCount>weaponNth)
			{
				// Moved onto next Nth weapon, so return
				return;
			}
			++weaponCount;
		}
		else if (curSlotCategory == CEquipmentLoadout::eELC_ATTACHMENT)
		{
			if (weaponId)
			{
				attachmentsArr.push_back(contentsValue);
			}
		}
	}
}


//------------------------------------------------------------------------
// CEquipmentLoadout
//------------------------------------------------------------------------
CEquipmentLoadout::CEquipmentLoadout()
{
	m_pFlashPlayer = NULL;

	m_currentlyCustomizingWeapon = false;
	m_currentPackageGroup = Nanosuit;

	m_weaponsStartIndex = 0;
	m_attachmentsStartIndex = 0;

	m_currentCustomizeNameChanged = false;
	m_haveSortedWeapons = false;
	m_hasPreGamePackageSent = false;

	m_unlockPack = 0;
	m_unlockItem = 0;

	m_currentCategory = 0;
	m_currentNth = 0;
	m_curUICategory = eELUIC_None;
	m_curUICustomiseAttachments = false;

	m_lastSelectedWeaponName = "";

	m_bShowCellModel = false;

	memset(&m_currentCustomizePackage,0,sizeof(m_currentCustomizePackage));

	m_allItems.reserve(64);
	m_allWeapons.reserve(18);

	// Item 0 used for invalid/null item.
	SEquipmentItem item("");
	item.m_uniqueIndex = 0;
	m_allItems.push_back(item);
	
	memset(&m_slotCategories,0,sizeof(m_slotCategories));
	m_slotCategories[0] = eELC_WEAPON;
	m_slotCategories[1] = eELC_ATTACHMENT;
	m_slotCategories[2] = eELC_ATTACHMENT;
	m_slotCategories[3] = eELC_ATTACHMENT;
	m_slotCategories[4] = eELC_WEAPON;
	m_slotCategories[5] = eELC_ATTACHMENT;
	m_slotCategories[6] = eELC_ATTACHMENT;
	m_slotCategories[7] = eELC_ATTACHMENT;
	m_slotCategories[8] = eELC_EXPLOSIVE;
	m_slotCategories[9] = eELC_EXPLOSIVE; // Unused
	m_slotCategories[10] = eELC_PERK;
	m_slotCategories[11] = eELC_PERK;
	m_slotCategories[12] = eELC_PERK;
	m_slotCategories[13] = eELC_PERK;	// Unused
	COMPILE_TIME_ASSERT(14 == EQUIPMENT_LOADOUT_NUM_SLOTS);

	int currentWeapon = -1;
	for (int i=0; i<EQUIPMENT_LOADOUT_NUM_SLOTS; ++i)
	{
		if (m_slotCategories[i] == eELC_WEAPON)
		{
			++currentWeapon;
			m_attachmentsOverridesWeapon.push_back(TAttachmentsOverridesVector());
		}
		else if (m_slotCategories[i] == eELC_ATTACHMENT)
		{
			m_attachmentsOverridesWeapon[currentWeapon].push_back(SAttachmentOverride());
		}
	}

	LoadItemDefinitions();					// Load item definitions from xml.
	LoadDefaultEquipmentPackages(); // Load default from xml.

#if LOADOUT_USES_ONLINE_PROFILE
	COnlineProfileManager *pOnlineProfileManager = g_pGame->GetOnlineProfileManager();
	pOnlineProfileManager->AddListener(this, "CEquipmentLoadout");
	if (pOnlineProfileManager->GetState() == COnlineProfileManager::ePS_Ready)
	{
		LoadFromOnlineProfile();
	}
#else
	if(IPlayerProfileManager *pProfileMan = gEnv->pGame->GetIGameFramework()->GetIPlayerProfileManager())
	{
		pProfileMan->AddListener(this, true);
	}
#endif

	for(int i=0; i<ePGE_Total; i++)
	{
		m_streamedGeometry[i] = "";
	}

	m_bGoingBack = false;
}

//------------------------------------------------------------------------
const CEquipmentLoadout::TWeaponsVec & CEquipmentLoadout::GetWeaponsList()
{
	if (!m_haveSortedWeapons)
	{	
		TWeaponsVec::iterator itBegin = m_allWeapons.begin();
		TWeaponsVec::iterator itEnd = m_allWeapons.end();

		for (TWeaponsVec::iterator it = itBegin; it != itEnd; ++ it)
		{
			it->m_displayName = CHUDUtils::LocalizeString(it->m_displayName.c_str());
		}

		std::sort(itBegin, itEnd, CompareWeapons);
		m_haveSortedWeapons = true;
	}
	return m_allWeapons;
}

//------------------------------------------------------------------------
bool CEquipmentLoadout::CompareWeapons(const SLoadoutWeapon &elem1, const SLoadoutWeapon &elem2)
{
	int result = elem1.m_displayName.compare(elem2.m_displayName);
	return (result < 0);
}

//------------------------------------------------------------------------
CEquipmentLoadout::~CEquipmentLoadout()
{
#if LOADOUT_USES_ONLINE_PROFILE
	COnlineProfileManager *pOnlineProfileManager = g_pGame->GetOnlineProfileManager();
	if (pOnlineProfileManager)
	{
		pOnlineProfileManager->RemoveListener(this);
	}
#else
	if(IPlayerProfileManager *pProfileMan = gEnv->pGame->GetIGameFramework()->GetIPlayerProfileManager())
	{
		pProfileMan->RemoveListener(this);
	}
#endif
}

//------------------------------------------------------------------------
void CEquipmentLoadout::Reset()
{
	for (int i = 0; i < eEPG_NumGroups; ++ i)
	{
	  m_packageGroups[i].Reset();
	}
  LoadDefaultEquipmentPackages();
}

#if !LOADOUT_USES_ONLINE_PROFILE
//------------------------------------------------------------------------
void CEquipmentLoadout::LoadFromProfile(IPlayerProfile* pProfile, bool online, unsigned int reason)
{
	if (reason & ePR_Game)
	{
		Reset();
	  
		for (int i = 0; i < eEPG_NumGroups; ++ i)
		{
			LoadSavedEquipmentPackages((EEquipmentPackageGroup)i, pProfile, online);		// Load saved changes from profile.

			SPackageGroup &group = m_packageGroups[i];

			// Load default choice from profile.
			int selectedId = 0;
			CryFixedStringT<128> pathName;
			pathName.Format("%s.%d.SelectedId", EQUIPMENT_LOADOUT_PROFILE_PATH, i);

			if (pProfile->GetAttribute(pathName.c_str(), selectedId))
			{
				int index = GetPackageIndexFromId((EEquipmentPackageGroup)i, selectedId);
				if ((index == INVALID_INDEX) || (index >= (int)group.m_packages.size()))
				{
					index = 0;
				}

				group.m_profilePackage = index;
				group.m_selectedPackage = index;

				TEquipmentPackageContents &contents = group.m_packages[index].m_contents;
				memcpy( (void*)m_currentCustomizePackage, (void*)contents, sizeof(contents));
			}
		}
	}
}
#endif

//------------------------------------------------------------------------
void CEquipmentLoadout::SelectProfileLoadout()
{
	const char* forcedPackage = g_pGameCVars->g_forceLoadoutPackage->GetString();
	if(strlen(forcedPackage) > 0)
	{
		for(int i = 0; i < eEPG_NumGroups; ++i)
		{
			int packageCount = m_packageGroups[i].m_packages.size();
			for(int j = 0; j < packageCount; ++j)
			{
				if(strcmpi(m_packageGroups[i].m_packages[j].m_name, forcedPackage) == 0)
				{
					m_currentPackageGroup = (EEquipmentPackageGroup)i;
					m_packageGroups[(EEquipmentPackageGroup)i].m_selectedPackage = j;

					return;
				}
			}
		}
	}

	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	group.m_selectedPackage = group.m_profilePackage;
}

//------------------------------------------------------------------------
void CEquipmentLoadout::LoadItemDefinitions()
{
	CryLog ("Loading item definitions from \"%s\"", EQUIPMENT_LOADOUT_ITEMS_XML_PATH);
	INDENT_LOG_DURING_SCOPE();

	bool hasSetAttachmentStart = false, hasSetWeaponStart = false;

	XmlNodeRef root = gEnv->pSystem->LoadXmlFromFile( EQUIPMENT_LOADOUT_ITEMS_XML_PATH );
	if (root && !stricmp(root->getTag(), "loadouts"))
	{
		int numCategories = root->getChildCount();
		for (int i = 0; i < numCategories; ++ i)
		{
			XmlNodeRef categoryXml = root->getChild(i);
			const char *categoryName = categoryXml->getTag();
			EEquipmentLoadoutCategory category = KEY_BY_VALUE(categoryName, s_equipmentLoadoutCategories);

			uint32 allItemsSize = m_allItems.size();
			if (category==eELC_ATTACHMENT && hasSetAttachmentStart==false)
			{
				m_attachmentsStartIndex = allItemsSize;
				hasSetAttachmentStart = true;
			}
			else if (category==eELC_WEAPON && hasSetWeaponStart==false)
			{
				m_weaponsStartIndex = allItemsSize;
				hasSetWeaponStart = true;
			}

			int numItems = categoryXml->getChildCount();
			for (int j = 0; j < numItems; ++ j)
			{
				XmlNodeRef itemXml = categoryXml->getChild(j);

				if (!stricmp(itemXml->getTag(), "item"))
				{
					if (g_pGameCVars->g_EPD > 0)
					{
						int  epd = 0;
						const bool  gotEPD = itemXml->getAttr("EPD", epd);
						if (!gotEPD || (epd != g_pGameCVars->g_EPD))
						{
							continue;
						}
					}
				
					const char *strValue = NULL;
					itemXml->getAttr("name", &strValue);

					SEquipmentItem item(strValue);

					if (itemXml->getAttr("parentName", &strValue))
					{
						// It's a skin item with a parent, copy parent's members.
						LoadItemDefinitionFromParent(strValue, item);
					}

					LoadItemDefinitionParams(itemXml, item);

					item.m_category = category;
					item.m_uniqueIndex = m_allItems.size(); // unique index must match index in array.

					if (item.m_category == eELC_PERK)
					{
						item.m_perkId = CPerkManager::GetInstance()->FindPerkNumberByName(item.m_name.c_str());
					}

					m_allItems.push_back(item);

					if ((category == eELC_WEAPON) && (item.m_parentItemId==0))
					{
						m_allWeapons.push_back(SLoadoutWeapon(item.m_displayName.c_str(), item.m_uniqueIndex, item.m_showSwitchWeapon));
					}
				}
			} // ~for categoryXml
		} // ~for root
	}
	else
	{
		CryLogAlways("CEquipmentLoadout Failed to get root node for xml %s", EQUIPMENT_LOADOUT_ITEMS_XML_PATH);
	}
}

//------------------------------------------------------------------------
void CEquipmentLoadout::LoadItemDefinitionFromParent(const char* parentItemName, SEquipmentItem &item)
{
	int itemId = GetItemIndexFromName(parentItemName);
	item.m_parentItemId = itemId;
	
	CRY_ASSERT_TRACE((itemId > 0), ("Couldn't find parent '%s' for item '%s', make sure it has been declared above it.", parentItemName, item.m_name.c_str()));

	if (itemId > 0 && itemId < (int)m_allItems.size())
	{
		SEquipmentItem &parentItem = m_allItems[itemId];

		item.m_displayName = parentItem.m_displayName.c_str();
		item.m_displayTypeName = parentItem.m_displayTypeName.c_str();
		item.m_description = parentItem.m_description.c_str();

		item.m_category = parentItem.m_category;
		item.m_subcategory = parentItem.m_subcategory;
		item.m_allowedPackageGroups = parentItem.m_allowedPackageGroups;

		item.m_assessmentSetIdx = parentItem.m_assessmentSetIdx;
		item.m_assessmentGroupIdx = parentItem.m_assessmentGroupIdx;

#if !defined(_RELEASE)
		item.m_tierLevel = parentItem.m_tierLevel;
#endif
	}
}

//------------------------------------------------------------------------
void CEquipmentLoadout::LoadItemDefinitionParams(XmlNodeRef itemXML, SEquipmentItem &item)
{
	CSkillAssessments* pSkillAssessments = g_pGame->GetSkillAssessments();
	int numParams = itemXML->getChildCount();
	for (int i = 0; i < numParams; ++ i)
	{
		XmlNodeRef paramXml = itemXML->getChild(i);

		const char *name = paramXml->getTag();

		int value = 0;
		const char* strValue = 0;
		if (!stricmp(name, "HideWhenLocked"))
		{
			if (paramXml->getAttr("value", value))
				item.m_hideWhenLocked = (value != 0);
		}
		if (!stricmp(name, "ShowSwitchWeapon"))
		{
			if (paramXml->getAttr("value", value))
				item.m_showSwitchWeapon = (value != 0);
		}
		else if (!stricmp(name, "UseIcon"))
		{
			if (paramXml->getAttr("value", value))
				item.m_bUseIcon = (value != 0);
		}
		else if (!stricmp(name, "Name"))
		{
			if (paramXml->getAttr("value", &strValue))
				item.m_displayName = strValue;
		}
		else if (!stricmp(name, "TypeName"))
		{
			if (paramXml->getAttr("value", &strValue))
				item.m_displayTypeName = strValue;
		}
		else if (!stricmp(name, "Description"))
		{
			if (paramXml->getAttr("value", &strValue))
				item.m_description = strValue;
		}
		else if (!stricmp(name, "Subcategory"))
		{
			if (paramXml->getAttr("value", value))
				item.m_subcategory = value;

			if (paramXml->getAttr("lockedToLoadoutSlot", value))
				item.m_bLockedToLoadoutSlot = value > 0 ? true : false;

			if (paramXml->getAttr("allowedInMultipleSlots", value))
				item.m_bAllowedInMultipleSlots = value > 0 ? true : false;

		}
#if !defined(_RELEASE)
		else if(!stricmp(name, "Tier"))
		{
			if(g_pGameCVars->g_loadoutUsePerkTiers)
			{
				if (paramXml->getAttr("value", value))
					item.m_tierLevel = value;
			}
		}
#endif
		else if (!stricmp(name, "Assessment") && pSkillAssessments != NULL)
		{
			const char* setName;
			if (paramXml->getAttr("set", &setName))
			{
				const char* groupName;
				if (paramXml->getAttr("group", &groupName))
				{
					item.m_assessmentSetIdx = pSkillAssessments->FindSetIdx(setName);

					if (item.m_assessmentSetIdx>=0)
					{
						const CSkillAssessments::SSet *pSet = pSkillAssessments->GetSet(item.m_assessmentSetIdx);
						item.m_assessmentGroupIdx = pSet->FindGroupIdx(groupName);
					}
				}
				else
				{
					CryLog("Loadout item '%s' has skill assessment set name '%s' but not group tag", name, setName);
				}
			}
			else
			{
				CryLog("Loadout item '%s' has skill assessment tag but no set defined", name);
			}
		}
		else if (!stricmp(name, "AllowedPackageGroups"))
		{
			const char *pAllowedGroups;
			if (paramXml->getAttr("value", &pAllowedGroups))
			{
				uint32 bitfield = AutoEnum_GetBitfieldFromString(pAllowedGroups, s_packageGroupNames, eEPG_NumGroups);
				item.m_allowedPackageGroups = (uint8) bitfield;
			}
		}
	} // ~for
}

//------------------------------------------------------------------------
void CEquipmentLoadout::GetNanosuitType(const char* pSuitTypeName, ENanoSuitType &suitType)
{
	if (!stricmp(pSuitTypeName, "None"))
	{
		suitType = eNanoSuitType_None;
	}
	else if (!stricmp(pSuitTypeName, "Hunter"))
	{
		suitType = eNanoSuitType_Hunter;
	}
	else
	{
		CRY_ASSERT_TRACE(0,("Loadout unknown nanosuit type defined '%s'", pSuitTypeName?pSuitTypeName:"<null>"));
		suitType = eNanoSuitType_Standard;
	}
}

//------------------------------------------------------------------------
void CEquipmentLoadout::LoadDefaultEquipmentPackages()
{
	CryLog ("[LOADOUT] Loading default equipment packages");
	INDENT_LOG_DURING_SCOPE();

	XmlNodeRef root = gEnv->pSystem->LoadXmlFromFile( EQUIPMENT_LOADOUT_PACKAGES_XML_PATH );
	if (root)
	{
		if (!stricmp(root->getTag(), "default"))
		{
			int numGroups = root->getChildCount();
			for (int groupIndex = 0; groupIndex < numGroups; ++ groupIndex)
			{
				XmlNodeRef groupXml = root->getChild(groupIndex);
				const char *pTag = groupXml->getTag();

				if (!stricmp(pTag, "Group"))
				{
					const char *pString = NULL;
					if (groupXml->getAttr("name", &pString))
					{
						EEquipmentPackageGroup groupId = KEY_BY_VALUE(pString, s_equipmentPackageGroups);
						SPackageGroup &group = m_packageGroups[groupId];
						int numLoadouts = groupXml->getChildCount();
						group.m_packages.reserve(numLoadouts);

						const char*  groupSuitType = NULL;
						const bool bGroupSuitType = groupXml->getAttr("nanosuitType", &groupSuitType);

						for (int loadoutIndex = 0; loadoutIndex < numLoadouts; ++ loadoutIndex)
						{
							XmlNodeRef loadoutXml = groupXml->getChild(loadoutIndex);
							pString = loadoutXml->getTag();

							if (!stricmp(pString, "loadout"))
							{
								const char *strName = loadoutXml->getAttr("name");
								const char *displayName = loadoutXml->getAttr("displayName"); // displayName string is also used for small name (by adding _small)
								const char *displayDescription = loadoutXml->getAttr("displayDescription");

								SEquipmentPackage package(strName, displayName, displayDescription);
								loadoutXml->getAttr("id", package.m_id);

								int attrIcon = 0;
								if (loadoutXml->getAttr("useIcon",attrIcon))
								{
									package.m_bUseIcon = (attrIcon!=0);
								}

								const char*  loadoutSuitType = NULL;
								if (loadoutXml->getAttr("nanosuitType", &loadoutSuitType))
								{
									GetNanosuitType(loadoutSuitType, package.m_nanosuitType);
								}
								else if (bGroupSuitType)
								{
									GetNanosuitType(groupSuitType, package.m_nanosuitType);
								}

								const char *pModelName;
								if (loadoutXml->getAttr("modelOverride", &pModelName))
								{
									package.m_modelIndex = AddModel(pModelName);
								}

								int slotCounts[eELC_SIZE];
								memset(&slotCounts,0,sizeof(slotCounts));

								int numItems = loadoutXml->getChildCount();
								for (int itemIndex = 0; itemIndex < numItems; ++ itemIndex)
								{
									XmlNodeRef itemXml = loadoutXml->getChild(itemIndex);
									const char* slotTag = itemXml->getTag();

									if (!stricmp(slotTag,"option"))
									{
										itemXml->getAttr("name", &strName);

										if (!stricmp(strName,"Customizable"))
										{
											package.m_flags |= ELOF_CAN_BE_CUSTOMIZED;
										}
										else if (!stricmp(strName,"HideWhenLocked"))
										{
											package.m_flags |= ELOF_HIDE_WHEN_LOCKED;
										}
									}
									else
									{
										itemXml->getAttr("name", &strName);

										EEquipmentLoadoutCategory category = KEY_BY_VALUE(slotTag, s_equipmentLoadoutCategories);

										int slotIndex = GetSlotIndex(category, slotCounts[category]);

										if (category == eELC_WEAPON)
										{
											slotCounts[eELC_ATTACHMENT] += CountOfCategoryUptoIndex(eELC_ATTACHMENT, slotCounts[eELC_ATTACHMENT], slotIndex);	// Add empty attachment slots
										}

										if (slotIndex >= 0)
										{
											int index = GetItemIndexFromName(strName);
											package.m_contents[slotIndex] = index;
											package.m_defaultContents[slotIndex] = index;
											++slotCounts[category];
										}
									}
								}
								
								group.m_packages.push_back(package);
							}
						}

#ifndef _RELEASE
						// Verify package ids
						int numPackages = group.m_packages.size();
						for (int i = 0; i < numPackages; ++ i)
						{
							int id = group.m_packages[i].m_id;
							for (int j = i + 1; j < numPackages; ++ j)
							{
								if (group.m_packages[j].m_id == id)
								{
									DesignerWarning(false, "Multiple packages with the same id (%d) in group %s", id, VALUE_BY_KEY(groupId, s_equipmentPackageGroups));
								}
							}
						}
#endif
					}
				}
				else if(!stricmp(pTag, "Classic"))
				{
					//<Classic rebel="Objects/characters/human/rebels/rebel_%s.cdf">
					//	<Map weapon="SCAR" rebel="01"/>
					//	<Map weapon="DSG1" rebel="03"/>
					//	<Map weapon="Typhoon" rebel="02"/>
					//</Classic>

					const char* pRebelBase = groupXml->getAttr("rebel");
					if(pRebelBase && !pRebelBase[0])
						pRebelBase = NULL;

					const char* pCellBase = groupXml->getAttr("cell");
					if(pCellBase && !pCellBase[0])
						pCellBase = NULL;

					// Load the Classic Mode Weapon/Model mappings.
					const int numMappings = groupXml->getChildCount();
					for (int mappingIndex = 0; mappingIndex<numMappings; ++mappingIndex)
					{
						XmlNodeRef mappingXml = groupXml->getChild(mappingIndex);
						if (!stricmp(mappingXml->getTag(), "Map"))
						{
							const char * pName = NULL;
							if(mappingXml->getAttr("weapon", &pName))
							{
								if(const int mapKey = GetItemIndexFromName(pName))
								{
									SClassicModel& map = m_classicMap[mapKey];
									const char* pVariant = NULL;
									CryFixedStringT<64> modelName;
									if(pRebelBase && mappingXml->getAttr("rebel", &pVariant))
									{
										modelName.Format(pRebelBase, pVariant);
										map.m_modelIndex[SClassicModel::eMT_Rebel] = AddModel(modelName.c_str());
									}
									if(pCellBase && mappingXml->getAttr("cell", &pVariant))
									{
										modelName.Format(pCellBase, pVariant);
										map.m_modelIndex[SClassicModel::eMT_Cell] = AddModel(modelName.c_str());
									}
								}
							}
						}
					}
				}
			}
		}
	}
	else
	{
		CryLogAlways("CEquipmentLoadout Failed to get root node for xml %s", EQUIPMENT_LOADOUT_PACKAGES_XML_PATH);
	}
}

//------------------------------------------------------------------------
// 
int CEquipmentLoadout::CountOfCategoryUptoIndex(EEquipmentLoadoutCategory category, int Nth, int upToIndex)
{
	if (upToIndex<0)
		return 0;

	int result = 0;

	int currNth = 0;
	for (int i=0; i<upToIndex; i++)
	{
		if (m_slotCategories[i] == category)
		{
			if (currNth >= Nth)
			{
				result++;
			}

			currNth++;
		}
	}

	return result;
}

//------------------------------------------------------------------------
// Gets the slot index for the Nth in that category (Nth 0 is first)
int CEquipmentLoadout::GetSlotIndex(EEquipmentLoadoutCategory category, int Nth)
{
	int result = INVALID_INDEX;

	int currNth = 0;
	for (int i=0; i<EQUIPMENT_LOADOUT_NUM_SLOTS; i++)
	{
		if (m_slotCategories[i] == category)
		{
			if (currNth == Nth)
			{
				result = i;
				break;
			}
			else
			{
				currNth++;
			}
		}
	}

	return result;
}

#if !LOADOUT_USES_ONLINE_PROFILE
//------------------------------------------------------------------------
// Load saved loadouts from profile.
void CEquipmentLoadout::LoadSavedEquipmentPackages(EEquipmentPackageGroup group, IPlayerProfile* pProfile, bool online)
{
	SPackageGroup &packageGroup = m_packageGroups[group];

	CryFixedStringT<256> strPathRoot;
	strPathRoot.Format("%s.%d", EQUIPMENT_LOADOUT_PROFILE_PATH, group);

	CryFixedStringT<256> strPathName;
	strPathName.Format("%s.NumPacks", strPathRoot.c_str());
	int numEntries = 0;
	if(pProfile->GetAttribute(strPathName,numEntries))
	{
		int loadoutId = 0;
		for(int i(0); i<numEntries; ++i)
		{
			strPathName.Format("%s.%d.Id", strPathRoot.c_str(), i);
			if (pProfile->GetAttribute(strPathName, loadoutId))
			{
				int loadoutIndex = GetPackageIndexFromId(group, loadoutId);
				if ((loadoutIndex != INVALID_INDEX) && (loadoutIndex < (int)packageGroup.m_packages.size()))
				{
					SEquipmentPackage &package = packageGroup.m_packages[loadoutIndex];
					string displayName = "";
					strPathName.Format("%s.%d.DisplayName", strPathRoot.c_str(), i);
					
					if (pProfile->GetAttribute(strPathName, displayName))
					{
						package.m_displayName = displayName.c_str();
					}

					strPathName.Format("%s.%d.Num", strPathRoot.c_str(), i);
					int numItemEntries = 0;
					if(pProfile->GetAttribute(strPathName,numItemEntries))
					{
						int itemIndex = INVALID_INDEX;
						int slotIndex = INVALID_INDEX;
						for(int j(0); j<numItemEntries; ++j)
						{
							strPathName.Format("%s.%d.%d.SlotIndex", strPathRoot.c_str(), i, j);
							if(pProfile->GetAttribute(strPathName, slotIndex))
							{
								if (slotIndex >= 0 && slotIndex < EQUIPMENT_LOADOUT_NUM_SLOTS)
								{
									strPathName.Format("%s.%d.%d.Index", strPathRoot.c_str(), i, j);
									if(pProfile->GetAttribute(strPathName, itemIndex))
									{
										if(itemIndex > INVALID_INDEX && itemIndex < (int)m_allItems.size())
										{
											package.m_contents[slotIndex] = itemIndex;
										}
									}
								}
							}
						} // ~for
					}
				}
			}
		}
	}
}

//------------------------------------------------------------------------
// Save any changes in loadout from the default packages to profile.
void CEquipmentLoadout::SaveToProfile(IPlayerProfile* pProfile, bool online, unsigned int reason)
{
	if(reason & ePR_Game)
	{
		for (int i = 0; i < eEPG_NumGroups; ++ i)
		{
			SPackageGroup &group = m_packageGroups[i];

			int count = 0;
			const int numEntries = group.m_packages.size();
			for (int j = 0; j < numEntries; ++ j)
			{
				if (SaveEquipmentPackage(pProfile, (EEquipmentPackageGroup)i, j, count))
				{
					count++;
				}
			}
			CryFixedStringT<128> strPath;
			strPath.Format("%s.%d.NumPacks", EQUIPMENT_LOADOUT_PROFILE_PATH, i);

			pProfile->SetAttribute(strPath.c_str(), count);

			if (group.m_packages.size() > 0)
			{
				strPath.Format("%s.%d.SelectedId", EQUIPMENT_LOADOUT_PROFILE_PATH, i);
				pProfile->SetAttribute(strPath.c_str(), group.m_packages[group.m_selectedPackage].m_id);
				group.m_profilePackage = group.m_selectedPackage;
			}
		}
  }
}

//------------------------------------------------------------------------
bool CEquipmentLoadout::SaveEquipmentPackage(IPlayerProfile* pProfile, EEquipmentPackageGroup group, int packIndex, int count)
{
	bool done = false;

	SEquipmentPackage &package = m_packageGroups[group].m_packages[packIndex];
	if (package.m_flags & ELOF_CAN_BE_CUSTOMIZED)
	{
		CryFixedStringT<128> strPathRoot;
		strPathRoot.Format("%s.%d", EQUIPMENT_LOADOUT_PROFILE_PATH, group);

		CryFixedStringT<128> strPathName;
		strPathName.Format("%s.%d.Id", strPathRoot.c_str(), count);
		pProfile->SetAttribute(strPathName, package.m_id);
		
		string displayName(package.m_displayName.c_str());
		strPathName.Format("%s.%d.DisplayName", strPathRoot.c_str(), count);
		pProfile->SetAttribute(strPathName, displayName);

		strPathName.Format("%s.%d.Num", strPathRoot.c_str(), count);
		pProfile->SetAttribute(strPathName, EQUIPMENT_LOADOUT_NUM_SLOTS);

		for (int i=0; i<EQUIPMENT_LOADOUT_NUM_SLOTS; ++i)
		{
			strPathName.Format("%s.%d.%d.Index", strPathRoot.c_str(), count, i);
			int itemIndex = package.m_contents[i];
			pProfile->SetAttribute(strPathName, itemIndex);

			strPathName.Format("%s.%d.%d.SlotIndex", strPathRoot.c_str(), count, i);
			pProfile->SetAttribute(strPathName, i);
		}

		done = true;
	}

	return done;
}
#endif

//------------------------------------------------------------------------
// SERVER: Create a client's loadout representation
void CEquipmentLoadout::OnClientConnect(int channelId, bool isReset, EntityId playerId)
{
	if (!isReset)
	{
		m_clientLoadouts.insert(TClientEquipmentPackages::value_type(channelId, SClientEquipmentPackage()));
	}
}

//------------------------------------------------------------------------
// SERVER: Remove a client's loadout representation
void CEquipmentLoadout::OnClientDisconnect(int channelId, EntityId playerId)
{
	stl::member_find_and_erase(m_clientLoadouts, channelId);
}

//------------------------------------------------------------------------
// SERVER: Set a client's current loadout.
void CEquipmentLoadout::SvSetClientLoadout(int channelId, const CGameRules::EquipmentLoadoutParams &params)
{
	SClientEquipmentPackage &package = m_clientLoadouts[channelId];
	package.m_flags |= (ELOF_HAS_CHANGED|ELOF_HAS_BEEN_SET_ON_SERVER);

	memcpy( (void*)package.m_contents, (void*)params.m_contents, sizeof(package.m_contents));
	package.m_nanosuitType = (ENanoSuitType)params.m_nanosuitType;
	package.m_weaponAttachmentFlags = params.m_weaponAttachmentFlags; 
	package.m_modelIndex = params.m_modelIndex;
	package.m_loadoutIdx = params.m_loadoutIndex;
}
//------------------------------------------------------------------------
void CEquipmentLoadout::ApplyAttachmentOverrides(uint8 * contents) const
{
	int currWeapon = -1;
	int currAttachmentForWeapon = 0;
	for (int i=0; i<EQUIPMENT_LOADOUT_NUM_SLOTS; ++i)
	{
		if (m_slotCategories[i] == eELC_WEAPON)
		{
			++currWeapon;
			currAttachmentForWeapon = 0;
		}
		else if (m_slotCategories[i] == eELC_ATTACHMENT)
		{
			const SAttachmentOverride & attachmentOverride = m_attachmentsOverridesWeapon[currWeapon].at(currAttachmentForWeapon);
			if (attachmentOverride.m_bInUse)
			{
				contents[i] = attachmentOverride.m_id;
			}
			++currAttachmentForWeapon;
		}
	}
}


//------------------------------------------------------------------------
// CLIENT: Send the current loadout to the server
void CEquipmentLoadout::ClSendCurrentEquipmentLoadout(int channelId)
{
	CGameRules::EquipmentLoadoutParams params;

	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	const int numPackage = group.m_packages.size();
	if ((numPackage > 0) && (numPackage > (int)group.m_selectedPackage))
	{
		SEquipmentPackage& package = group.m_packages[group.m_selectedPackage];
		TEquipmentPackageContents &contents = package.m_contents;

		CGameRules *pGameRules = g_pGame->GetGameRules();

		memcpy( (void*)params.m_contents, (void*)contents, sizeof(contents));
		ApplyAttachmentOverrides(params.m_contents);
		params.m_nanosuitType = (ENanoSuitType)package.m_nanosuitType;
		params.m_modelIndex = package.m_modelIndex;
		params.m_loadoutIndex = group.m_selectedPackage;

		if (!pGameRules->UseNanoSuit())	// Classic Mode.
		{
			if(const int itemId = package.GetSlotItem(eELC_WEAPON,0))
			{
				SClassicModel::EModelType modelType = SClassicModel::eMT_Rebel;
				const EntityId localId = g_pGame->GetIGameFramework()->GetClientActorId();
				if(localId)
				{
					modelType = (g_pGame->GetGameRules()->GetTeam(localId)==2)?SClassicModel::eMT_Cell:SClassicModel::eMT_Rebel;
				}
				else if(!g_pGame->GetFlashMenu()->IsGameActive())
				{
					modelType = (m_bShowCellModel) ? SClassicModel::eMT_Cell : SClassicModel::eMT_Rebel;
				}

				params.m_modelIndex = GetClassicModeModel(itemId, modelType);
			}
		}

		// Build attachment inclusion list here so server knows which attachments this
		// Package includes
		ClSetAttachmentInclusionFlags(contents, params.m_weaponAttachmentFlags); 

		group.m_lastSentPackage = group.m_selectedPackage;

		if (gEnv->bServer)
		{
			SvSetClientLoadout(channelId, params);
		}
		else
		{
			pGameRules->GetGameObject()->InvokeRMI(CGameRules::SvSetEquipmentLoadout(), params, eRMI_ToServer);
		}
	}
}

//------------------------------------------------------------------------
// Client: we need to tell the server which attachments we have got equipped
void CEquipmentLoadout::ClSetAttachmentInclusionFlags(const TEquipmentPackageContents &contents, uint32& inclusionFlags)
{
	// Clear
	inclusionFlags = 0; 

	// For all weapons (primary and secondary) weapons in this equipment package
	IItemSystem *pItemSystem = g_pGame->GetIGameFramework()->GetIItemSystem();
	SEquipmentItem *item = NULL;
	for(int i = 0; i < EQUIPMENT_LOADOUT_NUM_SLOTS; ++i)
	{
		uint8 itemId = contents[i];
		if (itemId >= m_allItems.size())
		{
			CryLogAlways("CEquipmentLoadout::ClSetAttachmentInclusionFlags Invalid item id");
			continue;
		}

		if (itemId == 0) // nil item
		{
			continue;
		}

		// Grab next
		item = &m_allItems[itemId];

		// If weapon.. check which attachments are included/excluded
		if(item->m_category == eELC_WEAPON)
		{
			// Grab all attachments
			// Give the player all unlocked attachments for this weapon
			TDefaultAttachmentsArr arrayDefaultAttachments;
			TAttachmentsArr				  arrayAttachments;
			GetAvailableAttachmentsForWeapon(itemId, &arrayAttachments, &arrayDefaultAttachments);

			bool playSound    = false; 
			bool setAsDefault = false; 
			size_t size = arrayAttachments.size();
			int allItemsSize = static_cast<int>(m_allItems.size()); 
			for (size_t a=0; a<size; ++a)
			{
				// Init reused data
				SPPHaveUnlockedQuery results; 
				SEquipmentItem* pAttachmentItem = NULL; 

				const int attachmentItemId = arrayAttachments[a].m_itemId;
				if ((attachmentItemId > 0) && (attachmentItemId < allItemsSize))
				{
					if( !arrayAttachments[a].m_locked )
					{
						// Grab the attachment
						pAttachmentItem = &m_allItems[attachmentItemId];

						// check if we need to set inclusion flag
						if(ClIsAttachmentIncluded(pAttachmentItem, item->m_name, contents))
						{
							// Set attachment flag
							SetAttachmentInclusionFlag(inclusionFlags, attachmentItemId);
						}
					}
				}
			}

			// Now make sure the default attachments are also included
			setAsDefault = true;
			size = arrayDefaultAttachments.size();
			for (size_t a=0; a<size; ++a)
			{
				const int attachmentItemId = arrayDefaultAttachments[a];
				if ((attachmentItemId > 0) && (attachmentItemId < static_cast<int>(m_allItems.size())))
				{
					SEquipmentItem *pAttachmentItem = &m_allItems[attachmentItemId];

					if(ClIsAttachmentIncluded(pAttachmentItem, item->m_name, contents))
					{
						// Set attachment flag
						SetAttachmentInclusionFlag(inclusionFlags, attachmentItemId);
					}
				}
			}
		}
	} // end for(int i = 0; i < EQUIPMENT_LOADOUT_NUM_SLOTS; ++i)
}

//------------------------------------------------------------------------
// convert item id into a [0,31] flag and set
void CEquipmentLoadout::SetAttachmentInclusionFlag(uint32& inclusionFlags, const int attachmentItemId)
{
	uint8 bitNum = static_cast<uint8>(attachmentItemId - m_attachmentsStartIndex); 
	CRY_ASSERT_MESSAGE(bitNum < 32, "CEquipmentLoadout::SetAttachmentInclusionFlag < ERROR - attachment Flag >= 32 require more storage bits");
	
	//CryLog("CEquipmentLoadout::SetAttachmentInclusionFlag() < Inclusion bit num %d set", bitNum);
	inclusionFlags |= (1<<bitNum); 
}

//------------------------------------------------------------------------
// convert item id into a [0,31] flag and check if set
const bool CEquipmentLoadout::IsAttachmentInclusionFlagSet(const uint32& inclusionFlags, const int attachmentItemId) const
{
	uint8 bitNum = static_cast<uint8>(attachmentItemId - m_attachmentsStartIndex); 
	CRY_ASSERT_MESSAGE(bitNum < 32, "CEquipmentLoadout::IsAttachmentInclusionFlagSet() < ERROR - attachment Flag >= 32 require more storage bits");
	//CryLog("CEquipmentLoadout::IsAttachmentInclusionFlagSet() < Inclusion bit num %d checked", bitNum);

	return (inclusionFlags & (1<<bitNum)) > 0; 
}

//------------------------------------------------------------------------
// Allow easy checking of any attachment against inclusion flags data etc
const bool CEquipmentLoadout::ClIsAttachmentIncluded(const SEquipmentItem* pAttachmentItem, const char* pWeaponItemName, const TEquipmentPackageContents& contents) const
{
	IItemSystem *pItemSystem = g_pGame->GetIGameFramework()->GetIItemSystem();
	CRY_ASSERT_MESSAGE(pAttachmentItem != NULL, "CEquipmentLoadout::ClIsAttachmentIncluded < ERROR pAttachmentItem is NULL");
	CRY_ASSERT_MESSAGE(pWeaponItemName != NULL, "CEquipmentLoadout::ClIsAttachmentIncluded < ERROR pWeaponItemName is NULL");

	////////////////////////////////////////////////////////////////////////////////
	// a) Loadout - if explicitly included in loadout (e.g default ' 'Assault' loadout gives reflex sight.. even when haven't unlocked )
	////////////////////////////////////////////////////////////////////////////////
	// If item is locked we *may* still be able to give it to the player if it is an attachment that
	// was included in one of the default 'non-custom' load-outs.
	if(AttachmentIncludedInPackageContents(pAttachmentItem, contents))
	{
		// Explicitly included so not restricted. 
		return true; 
	}

	////////////////////////////////////////
	// b) Progression - is this unlocked?
	////////////////////////////////////////
	
	// Until UI sorted we give players all weapons they have unlocked. 

	string itemLockName(pWeaponItemName); // Need to append weapon + attachment name (e.g. Scar.Reflex)
	const char*   pWeaponName  = NULL;
	IEntityClass* pWeaponClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(pWeaponItemName);
	if(pWeaponClass)
	{
		g_pGame->GetWeaponSystem()->GetWeaponAlias().UpdateClass(&pWeaponClass);
		pWeaponName = pWeaponClass->GetName();
		itemLockName.Format("%s.%s", pWeaponName, pAttachmentItem->m_name.c_str());
	}

	SPPHaveUnlockedQuery results; 
	bool bLocked = IsLocked(eUT_Attachment,itemLockName,results);
	if ( bLocked)
	{
		// No.. this *really* is locked. Sorry you cant have it. 
		return false; 
	}

	////////////////////////////////////////
	// b) TODO - Explicit override
	////////////////////////////////////////
	// Design may want the ability for users to explicitly disable/enable attachments in the front end HUD equipment customize menu. TBD

	// Not locked 
	return true; 
}

//------------------------------------------------------------------------
// Checks the package contents for the specified attachment
const bool CEquipmentLoadout::AttachmentIncludedInPackageContents(const SEquipmentItem* pAttachmentItem,  const TEquipmentPackageContents& contents) const
{
	// How many attachments are there?
	int startIndex = m_attachmentsStartIndex;
	int endIndex   = m_attachmentsStartIndex;
	int allItemsSize = static_cast<int>(m_allItems.size()); 
	for (int i = m_attachmentsStartIndex; i < allItemsSize; ++i)
	{
		const SEquipmentItem &item = m_allItems[i];

		if (item.m_category != eELC_ATTACHMENT)
		{
			break;
		}
		else
		{
			// We have one more valid attachment
			++endIndex;
		}
	}
	int numAttachments = endIndex - startIndex; 
	// TEST // 

	const SEquipmentItem *item = NULL;
	for (int i=0; i<EQUIPMENT_LOADOUT_NUM_SLOTS; i++)
	{
		uint8 itemId = contents[i];
		if (itemId >= m_allItems.size())
		{
			continue;
		}

		if (itemId == 0)
		{
			continue;
		}

		item = &m_allItems[itemId];
		if(item->m_category == eELC_ATTACHMENT)
		{
			// Is this equal to the one we are checking?
			if(pAttachmentItem->m_uniqueIndex == itemId)
			{
				// Not Locked, explicitly included in loud-out
				return true; 
			}
		}
	}

	// not included
	return false; 
}

//------------------------------------------------------------------------
// Allow easy checking of any attachment against inclusion flags data etc
const bool CEquipmentLoadout::SvIsAttachmentIncluded(const SEquipmentItem* pAttachmentItem,const uint32& inclusionFlags) const
{
	IItemSystem *pItemSystem = g_pGame->GetIGameFramework()->GetIItemSystem();
	CRY_ASSERT_MESSAGE(pAttachmentItem != NULL, "CEquipmentLoadout::SvIsAttachmentIncluded < ERROR pAttatchmentItem is NULL");
	
	// Check appropriate bit
	if(inclusionFlags > 0 && IsAttachmentInclusionFlagSet(inclusionFlags,pAttachmentItem->m_uniqueIndex))
	{
		// On list. Included.
		return true; 
	}

	// Not on inclusion list so we are good to go. 
	return false; 
}


//------------------------------------------------------------------------
// Client: On spawning, assign any local items. 
void CEquipmentLoadout::ClAssignLastSentEquipmentLoadout(CActor *pActor)
{
	CRY_ASSERT(pActor->IsClient());

#if !defined(_RELEASE) // Used to assign visor modes. Now only things left are debug.
	if(g_pGameCVars->g_loadoutUsePerkTiers)
	{
		SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
		const int numPackage = group.m_packages.size();
		if ((numPackage > 0) && (numPackage > group.m_lastSentPackage))
		{
			TEquipmentPackageContents &contents = group.m_packages[group.m_lastSentPackage].m_contents;

			SEquipmentItem *item = NULL;
			for (int i=0; i<=EQUIPMENT_LOADOUT_NUM_SLOTS-1; i++)
			{
				uint8 itemId = contents[i];
				if (itemId >= m_allItems.size())
				{
					CryLogAlways("CEquipmentLoadout::ClAssignLastSentEquipmentLoadout Invalid item id");
					continue;
				}

				if (itemId == 0)
				{
					continue;
				}

				item = &m_allItems[itemId];

				switch (item->m_category)
				{
				case eELC_PERK:
					{
						EPerks perkId = item->m_perkId;
						if (perkId > ePerk_Null && perkId < ePerk_Last)
						{
							if(item->m_tierLevel > CBasePerk::eTierInvalid && item->m_tierLevel < CBasePerk::eTierMax)
							{
								CPlayerProgression::GetInstance()->PerkTierEvent(perkId, (int) item->m_tierLevel);
							}
						}

						if(perkId == ePerk_AutoArmour)
						{
							static_cast<CPlayer*>(pActor)->GetLocalPlayerComponent()->SetHasUsedAutoArmour();
						}
					}
					break;
				};
			}
		}
	}
#endif
}

//------------------------------------------------------------------------
// Server: sets up correct weapon attachments for current player based on client equipment package
void CEquipmentLoadout::SvAssignWeaponAttachments( const uint8 itemId, const SClientEquipmentPackage& package, CActor * pActor, int playerId )
{
	CRY_ASSERT_MESSAGE(pActor != NULL, "CEquipmentLoadout::SvAssignWeaponAttachments < ERROR pActor is NULL");
	int numItems =  m_allItems.size();
	IGameFramework *pGameFramework = g_pGame->GetIGameFramework();
	IItemSystem *pItemSystem = pGameFramework->GetIItemSystem();

	// Give the player all unlocked attachments for this weapon
	// TEST- Add ALL attachments a player has unlocked to their inventory
	TDefaultAttachmentsArr arrayDefaultAttachments;
	TAttachmentsArr				  arrayAttachments;
	GetListedAttachmentsForWeapon(itemId, &arrayAttachments);

	CActor::AttachmentsParams attachmentParams;

	uint16 networkClassId = ~uint16(0);
	bool playSound    = false; 
	bool setAsDefault = false; 
	size_t size = arrayAttachments.size();
	for (size_t i=0; i<size; ++i)
	{
		// Init reused data
		SPPHaveUnlockedQuery results; 
		SEquipmentItem* pAttachmentItem = NULL; 

		const int attachmentItemId = arrayAttachments[i].m_itemId;
		if ((attachmentItemId > 0) && (attachmentItemId < numItems) )
		{
			// Grab the attachment
			pAttachmentItem = &m_allItems[attachmentItemId];

			// Give to player if on inclusion list
			if(SvIsAttachmentIncluded(pAttachmentItem,package.m_weaponAttachmentFlags))
			{
				if(pItemSystem->GiveItem(pActor, pAttachmentItem->m_name, playSound, setAsDefault, true, NULL, EEntityFlags(ENTITY_FLAG_SERVER_ONLY)))
				{
					if(pGameFramework->GetNetworkSafeClassId(networkClassId, pAttachmentItem->m_name))
					{
						attachmentParams.m_attachments.push_back(CActor::AttachmentsParams::SWeaponAttachment(networkClassId, setAsDefault));
					}
#if !defined(_RELEASE)
					else
					{
						CryLog("could not find network safe class id for attachment %s", pAttachmentItem->m_name.c_str());
					}
#endif
				}
			}
		}
	}

	// Now make sure the default attachments are created and attached when starting 
	setAsDefault = true;
	size = arrayDefaultAttachments.size();
	for (size_t i=0; i<size; ++i)
	{
		const int attachmentItemId = arrayDefaultAttachments[i];
		if ((attachmentItemId > 0) && (attachmentItemId < numItems))
		{
			SEquipmentItem *pAttachmentItem = &m_allItems[attachmentItemId];
			// Give to player if not on inclusion list
			if(SvIsAttachmentIncluded(pAttachmentItem,package.m_weaponAttachmentFlags))
			{
				if(pItemSystem->GiveItem(pActor, pAttachmentItem->m_name, playSound, setAsDefault, true, NULL, EEntityFlags(ENTITY_FLAG_SERVER_ONLY)))
				{
					if(pGameFramework->GetNetworkSafeClassId(networkClassId, pAttachmentItem->m_name))
					{
						attachmentParams.m_attachments.push_back(CActor::AttachmentsParams::SWeaponAttachment(networkClassId, setAsDefault));
					}
#if !defined(_RELEASE)
					else
					{
						CryLog("could not find network safe class id for attachment %s", pAttachmentItem->m_name.c_str());
					}
#endif
				}
			}
		}
	}

	attachmentParams.m_loadoutIdx = package.m_loadoutIdx;

	if( pActor->IsClient() )
	{
		SpawnedWithLoadout( package.m_loadoutIdx );
	}

	pActor->GetGameObject()->InvokeRMI(CActor::ClAssignWeaponAttachments(), attachmentParams, eRMI_ToRemoteClients);
	
}

//------------------------------------------------------------------------
// SERVER: On spawning, assign the current client's loadout. Assigns all server controlled items, not local ones (used to be vision modes).
void CEquipmentLoadout::SvAssignClientEquipmentLoadout(int channelId, int playerId)
{
	TClientEquipmentPackages::iterator it= m_clientLoadouts.find(channelId);
	if (it != m_clientLoadouts.end())
	{
		SClientEquipmentPackage &package = it->second;

		/*
		CryLog("@@ SERVER SvAssignClientEquipmentLoadout for channel %d", channelId);
		for (int i=0; i<EQUIPMENT_LOADOUT_NUM_SLOTS; ++i)
		{
			CryLog("     %d - %d", i, package.m_contents[i]);
		}
		*/

		IItemSystem *pItemSystem = g_pGame->GetIGameFramework()->GetIItemSystem();
		CActor *pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(playerId));

		CRY_ASSERT_MESSAGE(pActor->IsPlayer(), "Actor appling loadout to is not a player!");
		CPlayer *pPlayer = static_cast<CPlayer*>(pActor);
		if (pPlayer && pItemSystem != NULL)
		{
			SEquipmentItem *item = NULL;
			EntityId lastWeaponId = 0;
			int numItems = m_allItems.size();

			CGameRules *pGameRules = g_pGame->GetGameRules();

			uint64 perkBitField = 0;
			CPerkManager *pPerk = CPerkManager::GetInstance();

			bool  useWeaponLoadouts = (!pGameRules || pGameRules->RulesUseWeaponLoadouts());
			bool  usePerkLoadouts = (!pGameRules || pGameRules->RulesUsePerkLoadouts());

			//Store if we have a perk applied multiple times (Currently only supports one perk being applied additional times due to only have 3 perk slots)
			int8 perkAssignedMultipleTimes = -1;
			uint8 perkAdditionalTimesApplied = 0;

			if(usePerkLoadouts && pPerk != NULL)
			{
				for (int i=0; i<=EQUIPMENT_LOADOUT_NUM_SLOTS-1; i++)
				{
					uint8 itemId = package.m_contents[i];
					if (itemId >= numItems)
					{
						CryLogAlways("CEquipmentLoadout::SvAssignClientEquipmentLoadout Invalid item id");
						continue;
					}

					if (itemId == 0) // nil item
					{
						continue;
					}

					item = &m_allItems[itemId];

					if (item->m_category == eELC_PERK)
					{
						if (AllowedPerk(*item))
						{
							EPerks perkId = item->m_perkId;
							if (perkId > ePerk_Null && perkId < ePerk_Last)
							{
								const uint64 perkBit = PERKBIT(perkId);
								if( (perkBitField & perkBit) == 0)
								{
									perkBitField |= perkBit;
								}
								else
								{
									//Applied in multiple slots
									CRY_ASSERT(item->m_bAllowedInMultipleSlots);
									CRY_ASSERT(perkAssignedMultipleTimes == -1 || perkAssignedMultipleTimes == perkId);

									perkAssignedMultipleTimes = perkId;
									++perkAdditionalTimesApplied;
								}
							}
						}
					}
				}

				if (g_pGameCVars->g_allowSuitPerks == eASP_AutoArmourOnly)
				{
					perkBitField |= PERKBIT(ePerk_AutoArmour);
				}

				if (package.m_flags & ELOF_HAS_CHANGED)
				{
					package.m_flags &= ~ELOF_HAS_CHANGED; // Don't set perks after first time, even if they have changed

					pPerk->AddDefaultPerksToBitfield(perkBitField);

					perkBitField = pPlayer->ApplyExistingTeamPerksToBitfield(perkBitField);
					if (pPlayer->NetGetPerksBitfield() != perkBitField)
					{
						pPlayer->GetGameObject()->InvokeRMI(CPlayer::ClSetThesePerks(), CPlayer::SetPerksParams(perkBitField, perkAssignedMultipleTimes, perkAdditionalTimesApplied), eRMI_ToClientChannel, pPlayer->GetChannelId());
		
						pPlayer->ClUpdatePerks(perkBitField, perkAssignedMultipleTimes, perkAdditionalTimesApplied); //set them immediately on the server as weapon assignment relys on them being ready
					}
				}
			}
			
			const bool onlyGetsHeavyWeapon = strlen(g_pGameCVars->g_forceHeavyWeapon->GetString()) > 0;
			if(!onlyGetsHeavyWeapon)
			{
				for (int i=0; i<=EQUIPMENT_LOADOUT_NUM_SLOTS-1; i++)
				{
					uint8 itemId = package.m_contents[i];
					if (itemId >= numItems)
					{
						CryLogAlways("CEquipmentLoadout::SvAssignClientEquipmentLoadout Invalid item id");
						continue;
					}

					if (itemId == 0) // nil item
					{
						continue;
					}

					item = &m_allItems[itemId];

					switch(item->m_category)
					{
						// Perks
					case eELC_PERK:
						//perks already dealt with
						break;

						// Primary weapon should be selected immediately, others aren't
					case eELC_WEAPON:
						{
							if (useWeaponLoadouts)
							{
								if (g_pGameCVars->g_forceWeapon == -1)
								{
									lastWeaponId = pItemSystem->GiveItem(pActor, item->m_name, false, (lastWeaponId==0), true); // select first only 
									SvAssignWeaponAttachments(itemId, package, pActor, playerId);

								}
								else if (lastWeaponId == 0)
								{
									itemId = g_pGameCVars->g_forceWeapon;
									if ((itemId >= numItems) || (itemId == 0))
									{
										continue;
									}

									item = &m_allItems[itemId];
									lastWeaponId = pItemSystem->GiveItem(pActor, item->m_name, false, (lastWeaponId==0), true); // select first only

									// Because we are using a force weapon, we must override with the default attachments
									TDefaultAttachmentsArr arrayDefaultAttachments;
									GetAvailableAttachmentsForWeapon(itemId, NULL, &arrayDefaultAttachments);

									size_t size = arrayDefaultAttachments.size();
									for (size_t a=0; a<size; ++a)
									{
										const int attachmentItemId = arrayDefaultAttachments[a];
										if ((attachmentItemId > 0) && (attachmentItemId < numItems))
										{
											SEquipmentItem *pAttachmentIteam = &m_allItems[attachmentItemId];
											ApplyWeaponAttachment(pAttachmentIteam, pItemSystem, lastWeaponId);
										}
									}
								}
							}
						}
						break;

					case eELC_EXPLOSIVE:
						{
							if (useWeaponLoadouts && g_pGameCVars->g_allowExplosives)
							{
								pItemSystem->GiveItem(pActor, item->m_name, false, false, true);
							}
						}
						break;

					case eELC_ATTACHMENT:
						{
							if (useWeaponLoadouts && (g_pGameCVars->g_forceWeapon == -1))
							{
								// In mp some loadouts have attachments that must begin detached (e.g. explosive arrows)
								bool bApply = true;
								IEntityClass* pAttachmentClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(item->m_name.c_str());
								if(pAttachmentClass)
								{
									IItem* pWeaponItem = pItemSystem->GetItem(lastWeaponId);
									if(pWeaponItem)
									{
										CItemSharedParams * pItemSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(pWeaponItem->GetEntity()->GetClass()->GetName(), false);
										if(pItemSharedParams)
										{
											const int numAccessoryParams = pItemSharedParams->accessoryparams.size();
											for(int a = 0; a < numAccessoryParams; a++)
											{
												SAccessoryParams& accessoryParams = pItemSharedParams->accessoryparams[a];

												if(pAttachmentClass == accessoryParams.pAccessoryClass && accessoryParams.beginsDetached)
												{
													bApply = false; 
													break; 
												}
											}
										}
									}
								}

								if(bApply)
								{
									ApplyWeaponAttachment(item, pItemSystem, lastWeaponId);
								}
							}
						}
						break;

						// All other items e.g. weapons, attachments (all given the same way)
					default:
						{
							pItemSystem->GiveItem(pActor, item->m_name, false, false, true);
						}
						break;
					}
				} // ~for

				//Need this weapon to allow environmental weapons to be used
				if(!g_pGameCVars->g_mpNoEnvironmentalWeapons)
					pItemSystem->GiveItem(pActor, "PickAndThrowWeapon", false, false, false);
			}

			// Release the cached resources because the player has now taken over.
			ReleaseStreamedFPGeometry( CEquipmentLoadout::ePGE_All );

			//pPlayer->EquipAttachmentsOnCarriedWeapons();
			pPlayer->OnReceivingLoadout();
		}
	}
}


//------------------------------------------------------------------------
// SERVER: On spawning, get the client nanosuit type from their loadout.
ENanoSuitType CEquipmentLoadout::SvGetClientNanosuitType(int channelId)
{
	ENanoSuitType retval = eNanoSuitType_Invalid;

	TClientEquipmentPackages::iterator it= m_clientLoadouts.find(channelId);
	if (it != m_clientLoadouts.end())
	{
		SClientEquipmentPackage &package = it->second;
		retval = package.m_nanosuitType;
	}

	return retval;
}

//------------------------------------------------------------------------
void CEquipmentLoadout::ApplyWeaponAttachment(const SEquipmentItem *pItem, const IItemSystem *pItemSystem, EntityId lastWeaponId)
{
	IItem* pWeaponItem = pItemSystem->GetItem(lastWeaponId);

	CRY_ASSERT_MESSAGE(pWeaponItem, "No item found!");

	if (pWeaponItem)
	{
		if (IWeapon *pWeapon = pWeaponItem->GetIWeapon())
		{
			CItem * pCWeaponItem = static_cast<CItem*>(pWeaponItem);

			if (pCWeaponItem)
			{
				pCWeaponItem->AttachAccessory(pItem->m_name.c_str(), true, true, true, true, true);
				CItem* pAccessory = pCWeaponItem->GetAccessory(pItem->m_name.c_str());
				if(!pAccessory)
				{
					GameWarning("Failed to attach accessory %s on item %s", pItem->m_name.c_str(), pCWeaponItem->GetDisplayName());
				}
			}
		}
	}
	else
	{
		GameWarning("Failed to attach accessory %s because last weapon not found (id:%d).", pItem->m_name.c_str(), (int)lastWeaponId);
	}
}

//------------------------------------------------------------------------
bool CEquipmentLoadout::SvHasClientEquipmentLoadout(int channelId)
{
	TClientEquipmentPackages::iterator it= m_clientLoadouts.find(channelId);
	if (it != m_clientLoadouts.end())
	{
		return ((it->second.m_flags & ELOF_HAS_BEEN_SET_ON_SERVER) != 0);
	}

	return false;
}

//------------------------------------------------------------------------
void CEquipmentLoadout::SvRemoveClientEquipmentLoadout(int channelId)
{
	TClientEquipmentPackages::iterator it= m_clientLoadouts.find(channelId);
	if (it != m_clientLoadouts.end())
	{
		it->second.m_flags = it->second.m_flags & ~ELOF_HAS_BEEN_SET_ON_SERVER;
	}
}

//------------------------------------------------------------------------
// HUD Related
//------------------------------------------------------------------------
void CEquipmentLoadout::InitializeLoadoutPage(IFlashPlayer *pFlashPlayer, const bool bShowBack)
{
	// This will hopefully be removed soon & replaced by a menu object that does the same (e.g. CMenuMPEquipmentSelect). Currently this is still required for weapon customizing)
	if (pFlashPlayer)
	{
		m_pFlashPlayer = pFlashPlayer;

		SelectProfileLoadout();

		// Hide token unlock display when we can't spend them
		IFlashVariableObject *pUnlockTokens = NULL;
		FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("UnlockTokens"), pUnlockTokens);
		pUnlockTokens->SetVisible(false);
		FE_FLASHOBJ_SAFERELEASE(pUnlockTokens);
		
		SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
		m_pFlashPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("SetCurrentEquipmentPackage"), SFlashVarValue(group.m_selectedPackage));

		SendAllItemsToFlash();
		SendAllPackagesToFlash(bShowBack);
		SendTeamToFlash();
		SendSpawnStatusMessageToFlash("");		// Clear the spawn status message
		UpdateSpawnStatusMessage();
	}
}

//------------------------------------------------------------------------
void CEquipmentLoadout::SendAllPackagesToFlash(const bool bShowBack)
{
	if (!m_pFlashPlayer)
		return;

	const bool bGameActive = g_pGame->GetFlashMenu()->IsGameActive();
	const bool allowExplosives = !(bGameActive && (g_pGameCVars->g_allowExplosives == 0));
	const bool forceWeapon = (bGameActive && (g_pGameCVars->g_forceWeapon != -1));
	const bool allowCustomLoadouts = !(bGameActive && (g_pGameCVars->g_allowCustomLoadouts == 0));
	CryFixedStringT<128> customLoadoutDisableString;
	if (!allowCustomLoadouts)
	{
		customLoadoutDisableString = CHUDUtils::LocalizeString("@ui_loadout_custom_disallowed");
	}

	IFlashVariableObject *pAllPackagesArray = NULL;
	FE_FLASHVAROBJ_REG( m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("m_allPackages"), pAllPackagesArray );
	pAllPackagesArray->ClearElements();

	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	const int numPacks = group.m_packages.size();
	for(int j=0; j<numPacks; ++j)
	{
		const SEquipmentPackage& pack = group.m_packages[j];

		bool customizable = ((pack.m_flags&ELOF_CAN_BE_CUSTOMIZED)!=0);

		bool locked = false, bAvailable = false;
		const char *pLockedDescString = "";

		if ((!allowCustomLoadouts) && bGameActive && customizable)
		{
			locked = true;
			bAvailable = false;
			pLockedDescString = customLoadoutDisableString.c_str();
		}
		else
		{
			SPPHaveUnlockedQuery results;
			EUnlockType type = customizable ? eUT_CreateCustomClass : eUT_Loadout;
			CryFixedStringT<128> unlockName;
			unlockName.Format("%s_%s", VALUE_BY_KEY(m_currentPackageGroup, s_equipmentPackageGroups), pack.m_name.c_str());
			if (IsLocked(type, unlockName.c_str(), results))
			{
				locked = true;

				if( customizable )
				{
					bAvailable = false;
				}
				else
				{
					bAvailable = results.available;
				}
				pLockedDescString = results.unlockString.c_str();
			}
		}

		bool skipDisplay = locked && (pack.m_flags & ELOF_HIDE_WHEN_LOCKED);
		if (!skipDisplay)
		{
			IFlashVariableObject *pNewObject = NULL;
			if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
			{
				bool dontCustomize = (customizable==false || bGameActive);

				bool hasNewDisplay = false;
				if (CPlayerProgression* pPlayerProgression = CPlayerProgression::GetInstance())
				{
					hasNewDisplay = (!dontCustomize && (pPlayerProgression->CheckUINewDisplayFlags(eFMBNF_CustomLoadout
																																													|eFMBNF_Weapon|eFMBNF_SecondaryWeapon|eFMBNF_ExplosiveWeapon|eFMBNF_WeaponToken
																																													|eFMBNF_WeaponPerk|eFMBNF_PerkToken
																																													|eFMBNF_ArmorPerk|eFMBNF_ArmorPerkToken
																																													|eFMBNF_StealthPerk|eFMBNF_StealthPerkToken
																																													|eFMBNF_AttachmentToken)) );
				}

				const bool customClass = ((pack.m_flags&ELOF_CAN_BE_CUSTOMIZED)!=0);

				pNewObject->SetMember("m_id", j);
				pNewObject->SetMember("m_name", pack.m_displayName.c_str());
				pNewObject->SetMember("m_customizable", dontCustomize ? 0 : 1);
				pNewObject->SetMember("m_isCustomClass", customClass);
				pNewObject->SetMember("m_locked", locked ? 1 : 0);
				pNewObject->SetMember("m_available", bAvailable);
				pNewObject->SetMember("m_unlockString", pLockedDescString);
				pNewObject->SetMember("m_newDisplay", hasNewDisplay);

				IFlashVariableObject *pContentsArray = NULL;
				if (m_pFlashPlayer->CreateArray(pContentsArray))
				{
					pNewObject->SetMember("m_pushContents", pContentsArray);

					TDefaultAttachmentsArr arrayDefaultAttachments;	// Only used by force weapons
					uint32 attachmentCount = 0;

					const TEquipmentPackageContents& contents = pack.m_contents;
					bool hasSetWeapon = false;
					bool hasSetPerk = false;
					const uint32 totalNumItems = m_allItems.size();
					for (int i=0; i<EQUIPMENT_LOADOUT_NUM_SLOTS; i++)
					{
						uint32 contentsValue = uint32(contents[i]);
						if ((contentsValue >= 0) && (contentsValue < totalNumItems))
						{
							if (m_slotCategories[i] == eELC_PERK)
							{
								if (g_pGameCVars->g_allowSuitPerks == eASP_AutoArmourOnly)
								{
									if (hasSetPerk)
									{
										contentsValue = 0;
									}
									else
									{
										for (uint32 k = 0; k < totalNumItems; ++ k)
										{
											if ((m_allItems[k].m_category == eELC_PERK) && (m_allItems[k].m_perkId == ePerk_AutoArmour))
											{
												contentsValue = k;
												break;
											}
										}
										hasSetPerk = true;
									}
								}
								else
								{
									SEquipmentItem &item = m_allItems[contentsValue];
									if (AllowedPerk(item) == false)
									{
										contentsValue = 0;
									}
								}
							}
							else if ((!allowExplosives) && (m_slotCategories[i] == eELC_EXPLOSIVE))
							{
								contentsValue = 0;
							}
							else if (forceWeapon && (m_slotCategories[i] == eELC_ATTACHMENT))
							{
								// When forcing weapon the attachments must be the default ones for the last set weapon
								contentsValue = 0;

								size_t size = arrayDefaultAttachments.size();
								if (size > 0 && attachmentCount < size)
								{
									contentsValue = arrayDefaultAttachments[attachmentCount];
								}

								++attachmentCount;
							}
							else if (forceWeapon && (m_slotCategories[i] == eELC_WEAPON))
							{
								if (hasSetWeapon)
								{
									contentsValue = 0;
								}
								else
								{
									contentsValue = g_pGameCVars->g_forceWeapon;

									arrayDefaultAttachments.clear();
									GetAvailableAttachmentsForWeapon(g_pGameCVars->g_forceWeapon, NULL, &arrayDefaultAttachments);
									attachmentCount = 0;

									hasSetWeapon = true;
								}
							}
						}
						pContentsArray->PushBack(contentsValue);
					}
				
					SAFE_RELEASE( pContentsArray );
				}

				pAllPackagesArray->PushBack(pNewObject);
				SAFE_RELEASE( pNewObject );
			}
		}
	}

	SFlashVarValue pArgs[2] = { bGameActive, bShowBack };
	m_pFlashPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("UpdateAllEquipmentPackagesFVO"), pArgs, 2);

	FE_FLASHOBJ_SAFERELEASE( pAllPackagesArray );
}

//------------------------------------------------------------------------
void CEquipmentLoadout::Display3DItem(uint8 itemNumber)
{
	CMenuRender3DModelMgr::Release();
	// Only allow 3D ModelMgr to be created if you're allowed to in the frontend
	if (!CFrontEndModelCache::IsAllowed3dFrontEndAssets())
	{
		return;
	}
	if (m_currentlyCustomizingWeapon)
	{
		int slot = GetSlotIndex((EEquipmentLoadoutCategory)m_currentCategory, m_currentNth);
		assert (itemNumber == m_currentCustomizePackage[slot]);
		itemNumber = m_currentCustomizePackage[slot];
	}

	EEquipmentLoadoutCategory category = (itemNumber < m_allItems.size()) ? m_allItems[itemNumber].m_category : eELC_NONE;
	uint8 displayStartSlot = 255;
	uint8 displayEndSlot = 255;
	const TEquipmentPackageContents& contents = m_currentCustomizePackage;

	switch (category)
	{
		case eELC_WEAPON:
		if (contents[0] == itemNumber || m_allItems[contents[0]].m_parentItemId == itemNumber)
		{
			displayStartSlot = 0;
			displayEndSlot = 3;
		}
		else if (contents[4] == itemNumber || m_allItems[contents[4]].m_parentItemId == itemNumber)
		{
			displayStartSlot = 4;
			displayEndSlot = 7;
		}
		break;

		case eELC_EXPLOSIVE:
		if (contents[8] == itemNumber || m_allItems[contents[8]].m_parentItemId == itemNumber)
		{
			displayStartSlot = displayEndSlot = 8;
		}
		break;
	}

	if (displayStartSlot < EQUIPMENT_LOADOUT_NUM_SLOTS)
	{
		CMenuRender3DModelMgr* pRender3DModelMgr = NULL;

		assert (displayEndSlot < EQUIPMENT_LOADOUT_NUM_SLOTS);
		CMenuRender3DModelMgr::TAddedModelIndex mainModelIndex = CMenuRender3DModelMgr::kAddedModelIndex_Invalid;
		CItemSharedParams * mountAccessoriesOnThis = NULL;

		for (uint8 i = displayStartSlot; i <= displayEndSlot; ++ i)
		{
			const char * itemName = GetItemNameFromIndex(contents[i]);
			if (itemName != NULL && itemName[0])
			{
				CItemSharedParams * pItemSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(itemName, false);
				CRY_ASSERT_TRACE(pItemSharedParams, ("Failed to get item params for class called '%s'", itemName));

				if (pItemSharedParams)
				{
					if(const SGeometryDef* pGeomDef = pItemSharedParams->GetGeometryForSlot(eIGS_ThirdPerson))
					{
						if (i == displayStartSlot)
						{
							// TODO: Implement game code side of 3d models in front end
							/*pRender3DModelMgr = new CMenuRender3DModelMgr(menuRender3DModelMgrSettingsIndex);
							mainModelIndex = pRender3DModelMgr->AddModel(pItemSharedParams->geometry[1].modelPath.c_str(), pItemSharedParams->geometry[1].material.c_str(), false);*/
							mountAccessoriesOnThis = pItemSharedParams;
						}
						else if (pRender3DModelMgr)
						{
							const int numAccessoryParams = mountAccessoriesOnThis->accessoryparams.size();
							int a;
							for(a = 0; a < numAccessoryParams; a++)
							{
								SAccessoryParams& accessoryParams = mountAccessoriesOnThis->accessoryparams[a];
								const char* accessoryName = accessoryParams.pAccessoryClass->GetName();
								bool heyThatsMe = (0 == stricmp(accessoryName, itemName));
								if (heyThatsMe)
								{
									const char * mountPointName = accessoryParams.attach_helper.c_str();
									CryLog ("Attaching '%s' to weapon - mount point name is '%s'", itemName, mountPointName);
									INDENT_LOG_DURING_SCOPE();
									// TODO: Implement game code side of 3d models in front end
									/*CMenuRender3DModelMgr::TAddedModelIndex attachmentModelIndex = pRender3DModelMgr->AddModel(pGeomDef->modelPath.c_str(), pGeomDef->material.c_str(), false);
								   pRender3DModelMgr->AttachToStaticObject(mainModelIndex, attachmentModelIndex, mountPointName);*/
									break;
								}
							}

							if (a == numAccessoryParams)
							{
								CryLog ("Failed to attach '%s' to weapon - found no appropriate accessory params", itemName);
							}
						}
					}
				}
			}
		}
	}
	else if (category == eELC_WEAPON || category == eELC_EXPLOSIVE)
	{
		// TODO: Implement game code side of 3d models in front end
		// Display a weapon which we've highlighted but which doesn't appear in the current loadout...
		/*const char * itemName = GetItemNameFromIndex(itemNumber);
		CMenuRender3DModelMgr * pRender3DModelMgr = new CMenuRender3DModelMgr(menuRender3DModelMgrSettingsIndex);
		if (itemName != NULL && itemName[0])
		{
			CItemSharedParams * pItemSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(itemName, false);
			CRY_ASSERT_TRACE(pItemSharedParams, ("Failed to get item params for class called '%s'", itemName));

			if (pItemSharedParams)
			{
			if (pItemSharedParams && pItemSharedParams->geometry.size() >= 2)
			{
				pRender3DModelMgr->AddModel(pItemSharedParams->geometry[1].modelPath.c_str(), pItemSharedParams->geometry[1].material.c_str(), false);
				}
			}
		}*/
	}
}

//------------------------------------------------------------------------
const char* CEquipmentLoadout::GetCurrentPackageGroupName()
{
	return VALUE_BY_KEY(m_currentPackageGroup, s_equipmentPackageGroups);
}

//------------------------------------------------------------------------
void CEquipmentLoadout::DetachInLoadout(const ItemString &oldAttachmentName, int weapon)
{
	int deletingId = GetItemIndexFromName(oldAttachmentName.c_str());
	if (deletingId == 0)
		return;
	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	const int numPackage = group.m_packages.size();
	if ((numPackage > 0) && (numPackage > (int)group.m_selectedPackage))
	{
		TEquipmentPackageContents &contents = group.m_packages[group.m_selectedPackage].m_contents;
		int startIdx = GetSlotIndex(eELC_WEAPON, weapon)+1;

		if (startIdx>0)
		{
			for (int i=0; (m_slotCategories[startIdx+i] == eELC_ATTACHMENT) && ((startIdx+i) < EQUIPMENT_LOADOUT_NUM_SLOTS); ++i)
			{
				int id;
				SAttachmentOverride & attachmentOverride = m_attachmentsOverridesWeapon[weapon].at(i);
				if (attachmentOverride.m_bInUse)
				{
					id = attachmentOverride.m_id;
				}
				else
				{
					id = contents[startIdx + i];
				}

				if (deletingId ==  id)
				{
					attachmentOverride.m_bInUse = true;
					attachmentOverride.m_id = 0;

					CGameRules *pGameRules = g_pGame->GetGameRules();
					if (pGameRules)
					{
						pGameRules->SetPendingLoadoutChange();
					}
					group.m_packages[group.m_selectedPackage].m_flags |= ELOF_HAS_CHANGED;
					return;
				}
			}
		}
	}
}

//------------------------------------------------------------------------
void CEquipmentLoadout::NewAttachmentInLoadout(const ItemString &newAttachmentName, int weapon)
{
	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	const int numPackage = group.m_packages.size();
	int newId = GetItemIndexFromName(newAttachmentName.c_str());
	if ((numPackage > 0) && (numPackage > (int)group.m_selectedPackage))
	{
		TEquipmentPackageContents &contents = group.m_packages[group.m_selectedPackage].m_contents;
		int startIdx = GetSlotIndex(eELC_WEAPON, weapon)+1;

		if (startIdx>0)
		{
			for (int i=0; (m_slotCategories[startIdx+i] == eELC_ATTACHMENT) && ((startIdx+i) < EQUIPMENT_LOADOUT_NUM_SLOTS); ++i)
			{
				SAttachmentOverride & attachmentOverride = m_attachmentsOverridesWeapon[weapon].at(i);
				if (attachmentOverride.m_bInUse)
				{
					if (attachmentOverride.m_id == 0)
					{
						attachmentOverride.m_id = newId;
						CGameRules *pGameRules = g_pGame->GetGameRules();
						if (pGameRules)
						{
							pGameRules->SetPendingLoadoutChange();
						}
						group.m_packages[group.m_selectedPackage].m_flags |= ELOF_HAS_CHANGED;
						return;
					}
				}
				else
				{
					if (contents[startIdx + i] == 0)
					{
						attachmentOverride.m_id = newId;
						attachmentOverride.m_bInUse = true;
						CGameRules *pGameRules = g_pGame->GetGameRules();
						if (pGameRules)
						{
							pGameRules->SetPendingLoadoutChange();
						}
						group.m_packages[group.m_selectedPackage].m_flags |= ELOF_HAS_CHANGED;
						return;
					}
				}
			}
		}
	}
}

//------------------------------------------------------------------------
void CEquipmentLoadout::UpdateCurrentCustomizePackage(IFlashPlayer *pFlashPlayer)
{
	if (!pFlashPlayer)
		return;

	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	const size_t index = group.m_selectedPackage;
	if (index < group.m_packages.size())
	{
		const SEquipmentPackage& pack = group.m_packages[index];

		CryFixedStringT<128> unlockName;
		unlockName.Format("%s_%s", VALUE_BY_KEY(m_currentPackageGroup, s_equipmentPackageGroups), pack.m_name.c_str());
		SPPHaveUnlockedQuery results;
		bool locked = IsLocked(eUT_Loadout, unlockName.c_str(), results);
		bool skipDisplay = locked && (pack.m_flags & ELOF_HIDE_WHEN_LOCKED);
		if (!skipDisplay)
		{
			IFlashVariableObject *pPackage = NULL;
			FE_FLASHVAROBJ_REG( pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("m_package"), pPackage );

			const bool customClass = ((pack.m_flags&ELOF_CAN_BE_CUSTOMIZED)!=0);
			const bool dontCustomize = (!customClass || g_pGame->GetFlashMenu()->IsGameActive());

			pPackage->SetMember("m_name", pack.m_displayName.c_str());
			pPackage->SetMember("m_customizable", dontCustomize ? 0 : 1);
			pPackage->SetMember("m_isCustomClass", customClass);
			pPackage->SetMember("m_locked", locked ? 1 : 0);
			pPackage->SetMember("m_unlockString", locked ? results.unlockString.c_str() : "");

			IFlashVariableObject *pContentsArray = NULL;
			if (pFlashPlayer->CreateArray(pContentsArray))
			{
				pPackage->SetMember("m_pushContents", pContentsArray);

				const TEquipmentPackageContents& contents = m_currentCustomizePackage;
				for (int i=0; i<EQUIPMENT_LOADOUT_NUM_SLOTS; i++)
				{
					pContentsArray->PushBack(contents[i]);
				}
				
				FE_FLASHOBJ_SAFERELEASE( pContentsArray );
			}
			
			pFlashPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("UpdateEquipmentPackageFVO"), group.m_selectedPackage);
			FE_FLASHOBJ_SAFERELEASE(pPackage);
		}
	}

	if (m_currentlyCustomizingWeapon)
	{
		int slot = GetSlotIndex((EEquipmentLoadoutCategory)m_currentCategory, m_currentNth);
		Display3DItem(m_currentCustomizePackage[slot]);
	}
}

//------------------------------------------------------------------------
void CEquipmentLoadout::GetPerkTierStringForItem(const SEquipmentItem &item, const int perkTier, string &outTierString, bool bShort)
{
	// Construct a string for the perk tier descriptions.
	// Take 'perk_desc', strip the desc, and make it 'perk_TierX'.
	// Add '_short' for the short version on the loadout select screen.

	if (ILocalizationManager* pLocMgr = gEnv->pSystem->GetLocalizationManager())
	{
		TFixedString tempString = item.m_description.c_str();
		size_t pos = tempString.find("_desc");
		if (pos>=0)
		{
			if (perkTier == 1)
			{
				tempString.Format("%s%s", tempString.c_str(), bShort?"_short":"");
			}
			else
			{
				tempString.Format("%s_Tier%d%s", tempString.substr(0, pos).c_str(), perkTier, bShort?"_short":"");
			}

			SLocalizedInfoGame outInfo;
			const char *tempStringPtr = tempString.c_str();
			if ((tempString.size()>1) && (tempStringPtr[0] == '@') && pLocMgr->GetLocalizedInfoByKey((tempStringPtr + 1), outInfo)) // check if the string exists (minus @)
			{
				wstring wcharstr = outInfo.swTranslatedText;
				CryStringUtils::WStrToUTF8(wcharstr, outTierString);
			}
		}
	}
}

//------------------------------------------------------------------------
void CEquipmentLoadout::SendAllItemsToFlash()
{
	if (!m_pFlashPlayer)
		return;

	const EAllowSuitPerkValues perksMode = g_pGame->GetFlashMenu()->IsGameActive() ? (EAllowSuitPerkValues) g_pGameCVars->g_allowSuitPerks : eASP_All;
	const bool allowExplosives = !(g_pGame->GetFlashMenu()->IsGameActive() && (g_pGameCVars->g_allowExplosives == 0));
	const char *pPerksDisableString = "";
	const char *pExplosivesDisableString = "";
	if (perksMode == eASP_None)
	{
		pPerksDisableString = CHUDUtils::LocalizeString("@ui_loadout_perks_disallowed");
	}
	if (!allowExplosives)
	{
		pExplosivesDisableString = CHUDUtils::LocalizeString("@ui_loadout_explosives_disallowed");
	}

	IFlashVariableObject *pAllItemsArray = NULL;
	FE_FLASHVAROBJ_REG( m_pFlashPlayer, "_root.EquipmentData.m_allItems", pAllItemsArray );
	pAllItemsArray->ClearElements();


	std::vector<SEquipmentItem>::const_iterator it = m_allItems.begin();
	for(; it != m_allItems.end(); ++it)
	{
		const SEquipmentItem& item = (*it);
		
		bool locked = false;
		SPPHaveUnlockedQuery results;
		
		const char *pLockedDesc = "";

		if ((item.m_category == eELC_WEAPON) || (item.m_category == eELC_EXPLOSIVE))
		{
			if (IsLocked(eUT_Weapon, item.m_name.c_str(), results))
			{
				locked = true;
				pLockedDesc = results.unlockString.c_str();
			}
		}
		else if(item.m_category == eELC_ATTACHMENT)
		{
			//Updated in GetAvailableAttachmentsForWeapon
			locked = true;
			results.available = true;
			//pLockedDesc = "@ui_loadout_unlock_token_attachment"; // No tokens anymore
		}
		else if (item.m_category == eELC_PERK)
		{
			if (AllowedPerk(item) == false)
			{
				locked = true;
				pLockedDesc = pPerksDisableString;
			}
			else
			{
				if (IsLocked(eUT_Perk, item.m_name.c_str(), results))
				{
					locked = true;
					pLockedDesc = results.unlockString.c_str();
				}
			}
		}
		else if (item.m_category == eELC_EXPLOSIVE)
		{
			if (!allowExplosives)
			{
				locked = true;
				pLockedDesc = pExplosivesDisableString;
			}
		}



		IFlashVariableObject *pNewObject = NULL;
		if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
		{
			bool bHideItem = false;

			if (locked && item.m_hideWhenLocked)
			{
				bHideItem = true;
			}
			else
			{
				uint8 currentGroupBit = BIT(m_currentPackageGroup);
				if ((item.m_allowedPackageGroups & currentGroupBit) == 0)
				{
					bHideItem = true;
				}
			}

			if (bHideItem)
			{
				pNewObject->SetMember("m_name", "");
			}
			else
			{
				CPerkManager *pPerks = CPerkManager::GetInstance();
				CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance();

				CryFixedStringT<32> shortStringName;
				shortStringName.Format("%s_short", item.m_displayName.c_str());

				CryFixedWStringT<32> displayName = CHUDUtils::LocalizeStringW(item.m_displayName.c_str());
				CryFixedWStringT<32> displayNameShort = CHUDUtils::LocalizeStringW(shortStringName.c_str());

				if (displayNameShort.size() > 0 && displayNameShort.at(0) == '@')
				{
					GameWarning("Failed to get short localization name in the loadouts, using standard one '%ls'", displayName.c_str());
					displayNameShort = displayName;
				}

				// Skill assessment info - for perks
				int perkTier = 1;
				if (item.m_category == eELC_PERK)
				{
					if (pPerks && pPlayerProgression)
					{
						EPerks perkId = pPerks->FindPerkNumberByName(item.m_name.c_str());
						if (perkId > ePerk_Null && perkId < ePerk_Last)
						{
							perkTier = pPlayerProgression->GetPerkTier(perkId);
						}
					}

					if (perkTier>2)
					{
						displayNameShort.append(L" ");
						displayNameShort.append(CHUDUtils::LocalizeStringW("@perk_name_tier3"));
					}
					else if (perkTier>1)
					{
						displayNameShort.append(L" ");
						displayNameShort.append(CHUDUtils::LocalizeStringW("@perk_name_tier2"));
					}

					string perkDescriptionString;
					GetPerkTierStringForItem(item, perkTier, perkDescriptionString, true);
					pNewObject->SetMember("m_shortDescription", perkDescriptionString.c_str());
				
					perkDescriptionString.clear();
					GetPerkTierStringForItem(item, 2, perkDescriptionString, false);
					pNewObject->SetMember("m_tier2String", perkDescriptionString.c_str());

					perkDescriptionString.clear();
					GetPerkTierStringForItem(item, 3, perkDescriptionString, false);
					pNewObject->SetMember("m_tier3String", perkDescriptionString.c_str());
					
					CryFixedStringT<32> videoName;
					videoName.Format("@perk_%s_name", item.m_name.c_str());
					videoName.MakeUpper();
					videoName.append("mp");
					pNewObject->SetMember("m_videoName", videoName.c_str());
				}

				pNewObject->SetMember("m_name", item.m_name.c_str());
				pNewObject->SetMember("m_category", item.m_category);
				pNewObject->SetMember("m_displayName", displayName.c_str());
				pNewObject->SetMember("m_displayNameShort", displayNameShort.c_str());
				pNewObject->SetMember("m_displayTypeName", item.m_displayTypeName.c_str());
				pNewObject->SetMember("m_description", item.m_description.c_str());
				pNewObject->SetMember("m_locked", locked ? 1 : 0);
				pNewObject->SetMember("m_unlockString", pLockedDesc);

				pNewObject->SetMember("m_accuracy", 0);
				pNewObject->SetMember("m_rateOfFire", 0);
				pNewObject->SetMember("m_range", 0);
				pNewObject->SetMember("m_damage", 0);
				pNewObject->SetMember("m_mobility", 0);
				
				pNewObject->SetMember("m_subcategory", item.m_subcategory);

				pNewObject->SetMember("m_parentItemId", item.m_parentItemId);
				pNewObject->SetMember("m_tierLevel", perkTier);

				pNewObject->SetMember("m_showNew", item.m_bShowNew);
				pNewObject->SetMember("m_showAttachmentsNew", item.m_bShowAttachmentsNew);
				pNewObject->SetMember("m_showAvailable", results.available);

				pNewObject->SetMember("m_assessmentSetIdx", item.m_assessmentSetIdx);
				pNewObject->SetMember("m_assessmentGroupIdx", item.m_assessmentGroupIdx);
				pNewObject->SetMember("m_assessmentLocked", true);

				if (item.m_assessmentSetIdx >= 0 && item.m_assessmentGroupIdx >= 0)
				{
					if( CSkillAssessments* pSkillAssessments = g_pGame->GetSkillAssessments() )
					{
						if( const CSkillAssessments::SSet* pAssesmentCategory = pSkillAssessments->GetSet( item.m_assessmentSetIdx ) )
						{
							pNewObject->SetMember("m_assessmentLocked", pAssesmentCategory->m_locked);

							if( const CSkillAssessments::SGroup* pAssesmentGroup = pAssesmentCategory->GetGroup( item.m_assessmentGroupIdx ) )
							{
								int current = pAssesmentGroup->GetLastCompletedAssessment();
								pNewObject->SetMember("m_assessmentLevel", current);

								uint32 count = pAssesmentGroup->GetAssessmentCount();
								if (count>0)
								{
									current = 0;
								}

								if (current>=0)
								{
									const char* currentLevelName = pAssesmentGroup->GetAssessment(current)->m_name.c_str();
									pNewObject->SetMember("m_assessmentString", currentLevelName);
								}
							}
						}
					}
				}
			}

			pAllItemsArray->PushBack(pNewObject);
			SAFE_RELEASE( pNewObject );
		}
	}

	FE_FLASHOBJ_SAFERELEASE( pAllItemsArray );
}

//------------------------------------------------------------------------
void CEquipmentLoadout::SendTeamToFlash()
{
	if (!m_pFlashPlayer)
		return;

	int teamId = 0;
	CGameRules *pGameRules = g_pGame->GetGameRules();
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (pFlashMenu != NULL && pFlashMenu->IsGameActive() && pGameRules != NULL)
	{
		teamId = pGameRules->GetTeam(g_pGame->GetIGameFramework()->GetClientActorId());
	}

	const int frameNum = teamId + 1;

	IFlashVariableObject *pTeamsClip = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("TeamDisplay"), pTeamsClip);
	pTeamsClip->GotoAndStop(frameNum);
	FE_FLASHOBJ_SAFERELEASE(pTeamsClip);
}

//------------------------------------------------------------------------
// Hopefully soon to be depreciated by the loadout menu objects - see CMenuMPEquipmentSelect::UpdateSpawnStatusMessage
void CEquipmentLoadout::UpdateSpawnStatusMessage()
{
	if (m_pFlashPlayer)
	{
		CGameRules *pGameRules = g_pGame->GetGameRules();
		CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
		if (pFlashMenu != NULL && pFlashMenu->IsGameActive() && pGameRules != NULL)
		{
			IGameRulesStateModule *pStateModule = pGameRules->GetStateModule();
			if (pStateModule)
			{
				if (pStateModule->GetGameState() == IGameRulesStateModule::EGRS_PreGame)
				{
					float timeTillStart = pGameRules->GetRemainingStartTimer() + 0.5f;
					timeTillStart = CLAMP(timeTillStart, 0.f, 50.f);
					char arg[16] = {0};
					cry_sprintf(arg, 16, "%.0f", timeTillStart);

					if (pStateModule->IsInCountdown())
					{
						IGameRulesRoundsModule *pRoundsModule = pGameRules->GetRoundsModule();
						if (pRoundsModule)
						{
							// Show round 1 starting message
							const char *pMessage = CHUDUtils::LocalizeString("@ui_loadout_round_starting", "1", arg);
							SendSpawnStatusMessageToFlash(pMessage);
							return;
						}
						else
						{
							// Show match starting message
							const char *pMessage = CHUDUtils::LocalizeString("@ui_loadout_match_starting", arg);
							SendSpawnStatusMessageToFlash(pMessage);
							return;
						}
					}
					else
					{
						// Show waiting for players message
						const char *pMessage = CHUDUtils::LocalizeString("@ui_menu_gamelobby_waiting_for_players");
						SendSpawnStatusMessageToFlash(pMessage);
						return;
					}
				}
				else if (pStateModule->GetGameState() == IGameRulesStateModule::EGRS_InGame)
				{
					IGameRulesRoundsModule *pRoundsModule = pGameRules->GetRoundsModule();
					if (pRoundsModule != NULL && pRoundsModule->IsRestarting())
					{
						// Show round x starting message
						const int roundNumber = pRoundsModule->GetRoundNumber() + 2;		// Add 2 since the round number won't have increased yet and starts from 0 not 1
						float timeTillRestart = pRoundsModule->GetTimeTillRoundStart() + 0.5f;
						timeTillRestart = CLAMP(timeTillRestart, 0.f, 50.f);
						char arg[16] = {0};
						cry_sprintf(arg, 16, "%d", roundNumber);
						char arg2[16] = {0};
						cry_sprintf(arg2, 16, "%.0f", timeTillRestart);
						const char *pMessage = CHUDUtils::LocalizeString("@ui_loadout_round_starting", arg, arg2);
						SendSpawnStatusMessageToFlash(pMessage);
						return;
					}
					else
					{
						// Check if auto spawn timer is enabled
						IGameRulesSpawningModule *pSpawningModule = pGameRules->GetSpawningModule();
						if (pSpawningModule)
						{
							float autoSpawnTime = pSpawningModule->GetRemainingInitialAutoSpawnTimer();
							if (autoSpawnTime > 0.f)
							{
								// Show auto spawn message
								const float timeTillSpawn = autoSpawnTime + 0.5f;
								char arg[16] = {0};
								cry_sprintf(arg, 16, "%.0f", timeTillSpawn);
								const char *pMessage = CHUDUtils::LocalizeString("@ui_loadout_autospawn", arg);
								SendSpawnStatusMessageToFlash(pMessage);
								return;
							}
						}
					}
				}
			}
		}
		else
		{
			const char* pHighlightedName = GetCurrentHighlightPackageName();
			SendSpawnStatusMessageToFlash(pHighlightedName);

			return;
		}

		SendSpawnStatusMessageToFlash(NULL);
	}
}

//------------------------------------------------------------------------
// Hopefully soon to be depreciated by the loadout menu objects - see CMenuMPEquipmentSelect::UpdateSpawnStatusMessage
void CEquipmentLoadout::SendSpawnStatusMessageToFlash(const char *pMessage)
{
	if (m_pFlashPlayer)
	{
		IFlashVariableObject *pSpawnStatusMessage = NULL;
		FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Pane.GameStateMessage"), pSpawnStatusMessage);
		pSpawnStatusMessage->SetText(pMessage);
		FE_FLASHOBJ_SAFERELEASE(pSpawnStatusMessage);
	}
}

//------------------------------------------------------------------------
bool CEquipmentLoadout::CanViewItemAssessments(int index)
{
	bool result = false;
	const int numItems = m_allItems.size();
	if (index < numItems)
	{
		SEquipmentItem &item = m_allItems[index];
		if ((item.m_assessmentSetIdx>=0) && (item.m_assessmentGroupIdx>=0) && (item.m_category!=eELC_PERK) && (item.m_category!=eELC_EXPLOSIVE) && (item.m_parentItemId==0))
		{
			if (IsItemLocked(index, true)==false)
			{
				if( CSkillAssessments* pSkillAssessments = g_pGame->GetSkillAssessments() )
				{
					if( const CSkillAssessments::SSet* pAssesmentCategory = pSkillAssessments->GetSet( item.m_assessmentSetIdx ) )
					{
						if (pAssesmentCategory->m_locked==false)
						{
							result = true;
						}
					}
				}
			}
		}
	}

	return result;
}

//------------------------------------------------------------------------
bool CEquipmentLoadout::IsItemLocked(int index, bool bNeedUnlockDescriptions, SPPHaveUnlockedQuery* pResults/*=NULL*/) const
{
	bool result = false;
	const int numItems = m_allItems.size();
	if (index < numItems)
	{
		const SEquipmentItem &item = m_allItems[index];
		SPPHaveUnlockedQuery results;

		string itemLockName(item.m_name.c_str());
		EUnlockType type = eUT_Weapon;
		if(item.m_category == eELC_PERK)
		{
			type = eUT_Perk;
		}
		else if(item.m_category == eELC_ATTACHMENT)
		{
			type = eUT_Attachment;

			CRY_ASSERT(m_lastSelectedWeaponName != "");
			const char* weaponName = m_lastSelectedWeaponName.c_str();

			if (IEntityClass* pWeaponClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(weaponName))
			{
				g_pGame->GetWeaponSystem()->GetWeaponAlias().UpdateClass(&pWeaponClass);

				weaponName = pWeaponClass->GetName();
				itemLockName.Format("%s.%s", weaponName, item.m_name.c_str());
			}
		}

		SPPHaveUnlockedQuery* pReturnResults = (pResults ? pResults : &results);

		pReturnResults->getstring = bNeedUnlockDescriptions && (pResults != NULL);

		return (IsLocked(type, itemLockName.c_str(), *pReturnResults));
	}

	return false;
}

//------------------------------------------------------------------------
bool CEquipmentLoadout::IsLocked(EUnlockType type, const char* name, SPPHaveUnlockedQuery &results) const
{
	bool locked = false;
	CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance();
	if (pPlayerProgression)
	{
		pPlayerProgression->HaveUnlocked(type, name, results);

		if (results.exists && results.unlocked == false)
		{
			locked = true;
		}
	}

	return locked;
}

//------------------------------------------------------------------------
int CEquipmentLoadout::GetCurrentSelectedPackageIndex()
{
	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	return group.m_selectedPackage;
}

//------------------------------------------------------------------------
bool CEquipmentLoadout::LoadoutMenuClosed()
{
	bool hasChanged = false;

	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	const int numPackages = group.m_packages.size();
	if (group.m_selectedPackage < numPackages)
	{
		SEquipmentPackage &package = group.m_packages[group.m_selectedPackage];
		if (!m_bGoingBack && ( (group.m_selectedPackage != group.m_lastSentPackage) || (package.m_flags&ELOF_HAS_CHANGED) ))
		{
			package.m_flags &= ~ELOF_HAS_CHANGED;

			hasChanged = true;

			// Send equipment package as soon as a new one is picked.
			if (CActor *pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor()))
			{
				// Set the loadout change as pending - Can't send it straight away as this can result in a player
				// being spawned in direct response to a flash callback - a bad idea which causes deadlocks if not
				// all the resources required have been loaded
				CGameRules *pGameRules = g_pGame->GetGameRules();
				pGameRules->SetPendingLoadoutChange();

				bool bShowEquipmentOnSpawnMessage = (!pActor->IsDead());

				IGameRulesRoundsModule *pRoundsModule = pGameRules->GetRoundsModule();
				if (pRoundsModule)
				{
					if (pRoundsModule->IsRestarting() || (pActor->GetSpectatorState() != CActor::eASS_ForcedEquipmentChange))
					{
						bShowEquipmentOnSpawnMessage = false;
					}
				}

				if (bShowEquipmentOnSpawnMessage)
				{
					SHUDEventWrapper::GameStateNotify("@ui_announce_changedLoadout_small");
				}
			}
			else
			{
				CRY_ASSERT_MESSAGE(0,"Failed to send EquipmentLoadout, Local actor not found.");
			}
		}
	}

	m_pFlashPlayer = NULL;
	m_bGoingBack = false;

	return hasChanged;
}

EFlashMenuButtonNewFlags CEquipmentLoadout::GetNewFlagForItemCategory(EEquipmentLoadoutCategory category, int subcategory)
{
	EFlashMenuButtonNewFlags newFlag = eFMBNF_None;
	switch (category)
	{
	case eELC_WEAPON:
		{
			if (subcategory==EQUIPMENT_LOADOUT_WEAPON_SUBCATEGORY_SECONDARY) // Secondary weapons
				newFlag = eFMBNF_SecondaryWeapon;
			else
				newFlag = eFMBNF_Weapon;
		}
		break;
	case eELC_EXPLOSIVE:
		newFlag = eFMBNF_ExplosiveWeapon;
		break;
	case eELC_PERK:
		{
			if (subcategory==0)
				newFlag = eFMBNF_ArmorPerk;
			else if (subcategory==1)
				newFlag = eFMBNF_StealthPerk;
			else if (subcategory==2)
				newFlag = eFMBNF_WeaponPerk;
		}
		break;
	}

	return newFlag;
}

//------------------------------------------------------------------------
void CEquipmentLoadout::FlagItemAsNew(const char* itemName)
{
	size_t allItemsSize = m_allItems.size();
	for (size_t i=0; i<allItemsSize; ++i)
	{
		SEquipmentItem &item = m_allItems[i];
		if (item.m_name.compare(itemName)==0)
		{
			item.m_bShowNew = true;

			if (CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance())
			{
				EFlashMenuButtonNewFlags newFlag = GetNewFlagForItemCategory(item.m_category, item.m_subcategory);
				if (newFlag != eFMBNF_None)
				{
					pPlayerProgression->AddUINewDisplayFlags(newFlag);
				}
			}

			CryLog("Flagged item!");
		}
	}
}

//------------------------------------------------------------------------
void CEquipmentLoadout::FlagItemAttachmentAsNew(const char* itemName)
{
	size_t allItemsSize = m_allItems.size();
	for (size_t i=0; i<allItemsSize; ++i)
	{
		SEquipmentItem &item = m_allItems[i];
		if (item.m_name.compare(itemName)==0)
		{
			if (item.m_category==eELC_WEAPON)
			{
				item.m_bShowAttachmentsNew = true;

				int flags = eFMBNF_AttachmentToken;
				if (item.m_subcategory==EQUIPMENT_LOADOUT_WEAPON_SUBCATEGORY_SECONDARY) // Secondary weapons
				{
					flags |= eFMBNF_SecondaryWeaponAttachmentToken;
				}
				else
				{
					flags |= eFMBNF_WeaponAttachmentToken;
				}

				if (CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance())
				{
					pPlayerProgression->AddUINewDisplayFlags(flags);
				}
			}
			else
			{
				CRY_ASSERT_TRACE(0, ("Trying to set attachment weapon new flag on %s which is not of weapon loadout type", item.m_name.c_str()));
			}
		}
	}
}

//------------------------------------------------------------------------
void CEquipmentLoadout::ClearItemNewFlags(const int itemId)
{
	if ((itemId >= 0) && ((int)m_allItems.size() > itemId))
	{
		SEquipmentItem &item = m_allItems[itemId];
		if (item.m_bShowNew)
		{
			item.m_bShowNew = false;
		}
	}
}

//------------------------------------------------------------------------
bool CEquipmentLoadout::CanCustomizePackage(int index)
{
	bool result = false;
	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	if ((index >= 0) && ((int)group.m_packages.size() > index))
	{
		SEquipmentPackage &package = group.m_packages[index];
		result = ((package.m_flags&ELOF_CAN_BE_CUSTOMIZED)!=0);
	}

	return result;
}

//------------------------------------------------------------------------
bool CEquipmentLoadout::IsPackageLocked(int index)
{
	bool result = false;
	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	if ((index >= 0) && ((int)group.m_packages.size() > index))
	{
		SEquipmentPackage &package = group.m_packages[index];

		SPPHaveUnlockedQuery results;
		EUnlockType type = (package.m_flags&ELOF_CAN_BE_CUSTOMIZED) ? eUT_CreateCustomClass : eUT_Loadout;
		CryFixedStringT<128> unlockName;
		unlockName.Format("%s_%s", VALUE_BY_KEY(m_currentPackageGroup, s_equipmentPackageGroups), package.m_name.c_str());
		result = IsLocked(type, unlockName.c_str(), results);
	}

	return result;
}

//------------------------------------------------------------------------
bool CEquipmentLoadout::TokenUnlockPackage()
{
	return true;
}

//------------------------------------------------------------------------
EUnlockType CEquipmentLoadout::GetUnlockTypeForItem(int index) const
{
	if ((index >= 0) && ((int)m_allItems.size() > index))
	{
		const SEquipmentItem &item = m_allItems[index];

		switch (item.m_category)
		{
		case eELC_WEAPON:
    case eELC_EXPLOSIVE:
			return eUT_Weapon;

		case eELC_ATTACHMENT:
			return eUT_Attachment;

		case eELC_PERK:
			return eUT_Perk;
		};
	}

	return eUT_Invalid;
}

//------------------------------------------------------------------------
bool CEquipmentLoadout::TokenUnlockItem()
{
	return true;
}

//------------------------------------------------------------------------
void CEquipmentLoadout::SetSelectedPackage(int index)
{
	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	const int numPackages = group.m_packages.size();
	if (index < numPackages)
	{
		CryLog("@@ CEquipmentLoadout::SetSelectedPackage new:%d (%s) from old:%d", index, group.m_packages.at(index).m_name.c_str(), group.m_selectedPackage);

		group.m_selectedPackage = index;
		TAttachmentsOverridesWeapons::iterator weaponIter = m_attachmentsOverridesWeapon.begin();
		TAttachmentsOverridesWeapons::iterator weaponEndIter = m_attachmentsOverridesWeapon.end();
		while(weaponIter != weaponEndIter)
		{
			TAttachmentsOverridesVector::iterator attachmentIter = weaponIter->begin();
			TAttachmentsOverridesVector::iterator attachmentEndIter = weaponIter->end();
			while (attachmentIter != attachmentEndIter)
			{
				attachmentIter->Reset();
				++attachmentIter;
			}
			++weaponIter;
		}

		TEquipmentPackageContents &contents = group.m_packages[group.m_selectedPackage].m_contents;
		memcpy( (void*)m_currentCustomizePackage, (void*)contents, sizeof(contents));
		m_currentCustomizeNameChanged = false;
	}
}


//------------------------------------------------------------------------
const bool CEquipmentLoadout::HasCurrentCustomizePackageChanged() const
{
	if (m_currentCustomizeNameChanged)
	{
		return true;
	}

	const SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	const int numPackages = group.m_packages.size();
	if (group.m_selectedPackage < numPackages)
	{
		const SEquipmentPackage &package = group.m_packages[group.m_selectedPackage];

		for (int i=0; i<EQUIPMENT_LOADOUT_NUM_SLOTS; ++i)
		{
			if (package.m_contents[i] != m_currentCustomizePackage[i])
				return true;
		}
	}

	return false;
}


//------------------------------------------------------------------------
bool CEquipmentLoadout::HasLastSavedPackageChanged()
{
	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	return (group.m_selectedPackage != group.m_profilePackage);
}

//------------------------------------------------------------------------
void CEquipmentLoadout::SetCurrentCustomizePackage()
{
	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	const int numPackages = group.m_packages.size();
	if (group.m_selectedPackage < numPackages)
	{
		SEquipmentPackage &package = group.m_packages[group.m_selectedPackage];

		for (int i=0; i<EQUIPMENT_LOADOUT_NUM_SLOTS; ++i)
		{
			if (package.m_contents[i] != m_currentCustomizePackage[i])
			{
				 package.m_contents[i] = m_currentCustomizePackage[i];
			}
		}
	}
}


//------------------------------------------------------------------------
bool CEquipmentLoadout::SetPackageCustomizeItem(int packageId, int itemId, int category, int Nth)
{
	bool bChanged = false;

	if (SEquipmentPackage *pPackage = GetPackageFromIdInternal(packageId))
	{
		int slot = GetSlotIndex((EEquipmentLoadoutCategory)category, Nth);
		if (slot != INVALID_INDEX)
		{
			if (pPackage->m_contents[slot] != itemId)
			{
				uint8 oldItemId = pPackage->m_contents[slot];
				pPackage->m_contents[slot] = itemId;

				if ((EEquipmentLoadoutCategory)category == eELC_WEAPON)
				{
					if (m_allItems[itemId].m_parentItemId == 0 && m_allItems[oldItemId].m_parentItemId != itemId)
					{
						CryLog ("Old item and new item are of different base types so setting default attachments");

						TDefaultAttachmentsArr arrayDefaultAttachments;
						GetAvailableAttachmentsForWeapon(itemId, NULL, &arrayDefaultAttachments);
						SetPackageNthWeaponAttachments(packageId, Nth, arrayDefaultAttachments);
					}
				}
				bChanged = true;
			}
		}
	}

	return bChanged;
}

//------------------------------------------------------------------------
bool CEquipmentLoadout::SetPackageNthWeaponAttachments(const int packageId, uint32 Nth, TDefaultAttachmentsArr& arrayAttachments)
{
	bool bChanged = false;

	if (SEquipmentPackage *pPackage = GetPackageFromIdInternal(packageId))
	{
		while (arrayAttachments.size()<MAX_DISPLAY_DEFAULT_ATTACHMENTS)	// Pad to max attachments to null any other slots
		{
			arrayAttachments.push_back(0);
		};

		int attachmentNth = 0;
		const int slot = GetSlotIndex(eELC_WEAPON, Nth) + 1;	// after weapon slot
		const int numAttachments = arrayAttachments.size();
		for (int i=slot; i<EQUIPMENT_LOADOUT_NUM_SLOTS && attachmentNth<numAttachments; ++i)
		{
			const int itemId = pPackage->m_contents[i];
			if (m_slotCategories[i] == eELC_ATTACHMENT)
			{
				if (itemId != arrayAttachments[attachmentNth])
				{
					pPackage->m_contents[i] = arrayAttachments[attachmentNth];
					bChanged = true;
				}
				++attachmentNth;
			}
			else if (m_slotCategories[i] == eELC_WEAPON)	// Onto next weapon, bail
				break;
		}
	}

	return bChanged;
}

//------------------------------------------------------------------------
void CEquipmentLoadout::SetCurrentCustomizeItem(int itemId)
{
	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
#ifndef _RELEASE
	CryLog ("SetCurrentCustomizeItem: m_selectedPackage=%d m_currentNth=%d category=%d", group.m_selectedPackage, m_currentNth, m_currentCategory);
	INDENT_LOG_DURING_SCOPE();
#endif

	if ((group.m_selectedPackage >= 0) && (group.m_selectedPackage < (int)group.m_packages.size()))
	{
		int slot = GetSlotIndex((EEquipmentLoadoutCategory)m_currentCategory, m_currentNth);

#ifndef _RELEASE
		CryLog ("Changing contents[%d] from %u '%s' to %d '%s'", slot, m_currentCustomizePackage[slot], GetItemNameFromIndex(m_currentCustomizePackage[slot]), itemId, GetItemNameFromIndex(itemId));
		INDENT_LOG_DURING_SCOPE();
#endif

		if (m_currentCustomizePackage[slot] != itemId)
		{
			uint8 oldItemId = m_currentCustomizePackage[slot];
			m_currentCustomizePackage[slot] = itemId;

			if ((EEquipmentLoadoutCategory)m_currentCategory == eELC_WEAPON)
			{
				if (m_allItems[itemId].m_parentItemId == 0 && m_allItems[oldItemId].m_parentItemId != itemId)
				{
					CryLog ("Old item and new item are of different base types so setting default attachments");
					SetDefaultAttachmentsForWeapon(itemId, m_currentNth);
				}
				else
				{
					CryLog ("Old item and new item are of the same base type so not setting default attachments");
					assert (m_currentlyCustomizingWeapon);
				}
			}

			UpdateCurrentCustomizePackage(m_pFlashPlayer);
		}
	}
}

//------------------------------------------------------------------------
static const char * s_playerModels_frontend[][2] =
{
	{
		"objects/characters/human/us/nanosuit_mp/nanosuit_mp_army.cdf",
		"objects/characters/human/us/nanosuit_mp/nanosuit_mp_ops.cdf",
	},
	{
		"objects/characters/human/rebels/rebelMP_01.cdf",
		"objects/characters/human/us/cell/trooper/cell_trooperMP_01.cdf",
	},
};

static const char * s_playerModels_ingame[][2] =
{
	{
		"objects/characters/human/us/nanosuit_mp/nanosuit_mp_army.cdf",
		"objects/characters/human/us/nanosuit_mp/nanosuit_mp_ops.cdf",
	},
	{
		"objects/characters/human/rebels/rebelMP_01.cdf",
		"objects/characters/human/us/cell/trooper/cell_trooperMP_01.cdf",
	},
};

//------------------------------------------------------------------------
const char* CEquipmentLoadout::GetPlayerModel(const int index)
{
	const char * usePlayerModelName = NULL;
	if (const SEquipmentPackage* pPackage = GetPackageFromId(index))
	{
		IActor * localActor = g_pGame->GetIGameFramework()->GetClientActor();
		CGameRules *pGameRules = g_pGame->GetGameRules();
		bool bUseNanosuit = pGameRules ? pGameRules->UseNanoSuit() : (g_pGameCVars->g_modevarivar_disableNanosuit == 0);

		if (bUseNanosuit)
		{
			if(pPackage->m_modelIndex != MP_MODEL_INDEX_DEFAULT)
			{
				return GetModelName(pPackage->m_modelIndex);
			}
		}

		const bool localActorHasNanosuit = bUseNanosuit && (pPackage->m_nanosuitType != eNanoSuitType_Invalid && pPackage->m_nanosuitType != eNanoSuitType_None);
		int modelIndex = (localActorHasNanosuit ? 0 : 1);
		int teamIndex = 0;

		bool bGameActive = true;
		if (localActor)
		{
			if(localActorHasNanosuit && pGameRules && pGameRules->GetGameMode() == eGM_Gladiator)
			{
				teamIndex = 0;
			}
			else
			{
				int teamId = pGameRules ? pGameRules->GetTeam(localActor->GetEntityId()) : 0;
				teamIndex = (teamId == 2) ? 1 : 0;
			}
		}
		else
		{
			bGameActive = g_pGame->GetFlashMenu()->IsGameActive();
			if(!bGameActive)
			{
				teamIndex = (m_bShowCellModel)? 1 : 0;
			}
			else
			{
				modelIndex = 0;
				teamIndex = 0;
			}
		}

		// Classic Mode.
		if (!bUseNanosuit)
		{
			if(const int itemId = pPackage->GetSlotItem(CEquipmentLoadout::eELC_WEAPON, 0))
			{
				TClassicMap::const_iterator it = m_classicMap.find(itemId);
				if(it!=m_classicMap.end())
				{
					const SClassicModel& classicModel = it->second;
					const uint8 classicModelIndex = classicModel.m_modelIndex[teamIndex];
					if(classicModelIndex!=MP_MODEL_INDEX_DEFAULT)
					{
						return GetModelName(classicModelIndex);
					}
				}
			}
		}

		if(bGameActive)
			usePlayerModelName = s_playerModels_ingame[modelIndex][teamIndex];
		else
			usePlayerModelName = s_playerModels_frontend[modelIndex][teamIndex];
	}

	return usePlayerModelName;
}

//------------------------------------------------------------------------
void CEquipmentLoadout::SetHighlightedPackage(int packageIndex)
{
	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	assert (packageIndex >= 0 && packageIndex < static_cast<int>(group.m_packages.size()));
	SEquipmentPackage &package = group.m_packages[packageIndex];

	group.m_highlightedPackage = (int) packageIndex;

	// Only allow 3D ModelMgr to be created if you're allowed to in the frontend
	if (CFrontEndModelCache::IsAllowed3dFrontEndAssets())
	{
		IActor * localActor = g_pGame->GetIGameFramework()->GetClientActor();
		const char * usePlayerModelName = GetPlayerModel(packageIndex);
		
		/*uint8 menuRender3DModelMgrSettingsIndex = kMenuRender3DModelSettingsID_humanFrontEnd;
		if(g_pGame->GetFlashMenu()->IsGameActive())
		{
			const bool localActorHasNanosuit = (package.m_nanosuitType != eNanoSuitType_Invalid && package.m_nanosuitType != eNanoSuitType_None);
			if(localActorHasNanosuit)
			{
				menuRender3DModelMgrSettingsIndex = kMenuRender3DModelSettingsID_humanInGame;
			}
			else
			{
				menuRender3DModelMgrSettingsIndex = kMenuRender3DModelSettingsID_humanInGameNoNanoSuit;
			}
		}

		CMenuRender3DModelMgr * render3DModelMgr = new CMenuRender3DModelMgr(menuRender3DModelMgrSettingsIndex);
		assert (render3DModelMgr);

		CMenuRender3DModelMgr::TAddedModelIndex characterModelIndex = render3DModelMgr->AddModel(usePlayerModelName, "");*/

		const char * primaryItemName = GetItemNameFromIndex(package.m_contents[0]);
		const char * secondaryItemName = GetItemNameFromIndex(package.m_contents[4]);
		const char * explosiveItemName = GetItemNameFromIndex(package.m_contents[8]);

		if (primaryItemName && primaryItemName[0])
		{
			CItemSharedParams * pItemSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(primaryItemName, false);
			CRY_ASSERT_TRACE(pItemSharedParams, ("Failed to get item params for class called '%s'", primaryItemName));

			if (pItemSharedParams)
			{
				const float SPEED_MULTIPLIER = 0.5f;
				const char * itemHoldPoseName = pItemSharedParams->params.pose.c_str();
				// TODO: Implement game code side of 3d models in front end
				//render3DModelMgr->SetAnim(string().Format("_stand_tac_idle_%s_3p_01", itemHoldPoseName).c_str(), characterModelIndex, SPEED_MULTIPLIER, 0);
				const char * attachPos = pItemSharedParams->params.attachment[IItem::eIH_Right].c_str();

				const SGeometryDef* pGeomDef = pItemSharedParams->GetGeometryForSlot(eIGS_ThirdPerson);

				if (pGeomDef && attachPos[0])
				{
					bool hasUnderBarrelAttachment = false;

					// TODO: Implement game code side of 3d models in front end
					/*CMenuRender3DModelMgr::TAddedModelIndex weaponModelIndex = render3DModelMgr->AddModel(pItemSharedParams->geometry[1].modelPath.c_str(), pItemSharedParams->geometry[1].material.c_str(), false);
					render3DModelMgr->AttachToCharacter(characterModelIndex, weaponModelIndex, attachPos);*/

					for (uint8 i = 1; i < 4; ++ i)
					{
						const char * attachmentName = GetItemNameFromIndex(package.m_contents[i]);
						if (attachmentName && attachmentName[0])
						{
							CItemSharedParams * pSubItemSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(attachmentName, false);
							CRY_ASSERT_TRACE(pSubItemSharedParams, ("Failed to get item params for class called '%s'", attachmentName));

							if (pSubItemSharedParams)
							{
								if(const SGeometryDef* pSubGeomDef = pSubItemSharedParams->GetGeometryForSlot(eIGS_ThirdPerson))
								{
									const int numAccessoryParams = pItemSharedParams->accessoryparams.size();
									for(int a = 0; a < numAccessoryParams; a++)
									{
										SAccessoryParams& accessoryParams = pItemSharedParams->accessoryparams[a];
										const char* accessoryName = accessoryParams.pAccessoryClass->GetName();
										bool heyThatsMe = (0 == stricmp(accessoryName, attachmentName));
										if (heyThatsMe)
										{
											const char * mountPointName = accessoryParams.attach_helper.c_str();
											CryLog ("Attaching '%s' to weapon - mount point name is '%s'", attachmentName, mountPointName);
											INDENT_LOG_DURING_SCOPE();
											// TODO: Implement game code side of 3d models in front end
											/*CMenuRender3DModelMgr::TAddedModelIndex attachmentModelIndex = render3DModelMgr->AddModel(pSubGeomDef->modelPath.c_str(), pSubGeomDef->material.c_str(), false);
										  render3DModelMgr->AttachToStaticObject(weaponModelIndex, attachmentModelIndex, mountPointName);*/

											if (stricmp(mountPointName, "attachment_bottom") == 0)
											{
												hasUnderBarrelAttachment = true;
											}
											break;
										}
									}
								}								
							}
						}
					}

					if(hasUnderBarrelAttachment)
					{
						// TODO: Implement game code side of 3d models in front end
						//render3DModelMgr->SetAnim("stand_tac_idlePose_rifle_modifier_add_3p_01", characterModelIndex, 1.0f, 1);
					}
				}
			}
		}

		if (secondaryItemName && secondaryItemName[0])
		{
			CItemSharedParams * pItemSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(secondaryItemName, false);
			CRY_ASSERT_TRACE(pItemSharedParams, ("Failed to get item params for class called '%s'", secondaryItemName));

			if (pItemSharedParams)
			{
				const char * attachPos = pItemSharedParams->params.bone_attachment_01.c_str();
				const SGeometryDef* pGeomDef = pItemSharedParams->GetGeometryForSlot(eIGS_ThirdPerson);

				if (pGeomDef && attachPos[0])
				{
					// TODO: Implement game code side of 3d models in front end
					/*CMenuRender3DModelMgr::TAddedModelIndex weaponModelIndex = render3DModelMgr->AddModel(pItemSharedParams->geometry[1].modelPath.c_str(), pItemSharedParams->geometry[1].material.c_str(), false);
					render3DModelMgr->AttachToCharacter(characterModelIndex, weaponModelIndex, attachPos);*/
				}
			}
		}

		if (explosiveItemName && explosiveItemName[0])
		{
			CItemSharedParams * pItemSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(explosiveItemName, false);
			CRY_ASSERT_TRACE(pItemSharedParams, ("Failed to get item params for class called '%s'", explosiveItemName));

			if (pItemSharedParams)
			{
				const char * attachPos = pItemSharedParams->params.bone_attachment_02.c_str();
				const SGeometryDef* pGeomDef = pItemSharedParams->GetGeometryForSlot(eIGS_ThirdPerson);

				if (pGeomDef && attachPos[0])
				{
					// TODO: Implement game code side of 3d models in front end
					/*CMenuRender3DModelMgr::TAddedModelIndex weaponModelIndex = render3DModelMgr->AddModel(pItemSharedParams->geometry[1].modelPath.c_str(), pItemSharedParams->geometry[1].material.c_str(), false);
					render3DModelMgr->AttachToCharacter(characterModelIndex, weaponModelIndex, attachPos);*/
				}
			}
		}
	}
}

//------------------------------------------------------------------------
const char* CEquipmentLoadout::GetCurrentHighlightPackageName()
{
	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	const int numPackages = group.m_packages.size();
	if (group.m_highlightedPackage >= 0 && group.m_highlightedPackage < numPackages)
	{
		SEquipmentPackage &package = group.m_packages[group.m_highlightedPackage];

		CRY_ASSERT(package.m_flags & ELOF_CAN_BE_CUSTOMIZED);

		return package.m_displayName.c_str();
	}

	return "";
}

//------------------------------------------------------------------------
const char* CEquipmentLoadout::GetCurrentSelectPackageName()
{
	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	const int numPackages = group.m_packages.size();
	if (group.m_selectedPackage >= 0 && group.m_selectedPackage < numPackages)
	{
		SEquipmentPackage &package = group.m_packages[group.m_selectedPackage];

		CRY_ASSERT(package.m_flags & ELOF_CAN_BE_CUSTOMIZED);

		return package.m_displayName.c_str();
	}

	return "";
}

//------------------------------------------------------------------------
bool CEquipmentLoadout::RenameCurrentHighlightPackage(IFlashPlayer *pFlashPlayer, const char* newName)
{
	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	const int numPackages = group.m_packages.size();
	if (pFlashPlayer && group.m_highlightedPackage >= 0 && group.m_highlightedPackage < numPackages)
	{
		SEquipmentPackage &package = group.m_packages[group.m_highlightedPackage];
		
		CRY_ASSERT(package.m_flags & ELOF_CAN_BE_CUSTOMIZED);
		
		if ( package.m_flags & ELOF_CAN_BE_CUSTOMIZED )
		{
			package.m_displayName = newName;
			return true;
		}
	}

	return false;
}

//------------------------------------------------------------------------
bool CEquipmentLoadout::RenameCurrentCustomizePackage(IFlashPlayer *pFlashPlayer, const char* newName)
{
	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	bool doneCustomize = false;
	const int numPackages = group.m_packages.size();
	if (pFlashPlayer && group.m_selectedPackage < numPackages)
	{
		SEquipmentPackage &package = group.m_packages[group.m_selectedPackage];

		CRY_ASSERT(package.m_flags & ELOF_CAN_BE_CUSTOMIZED);

		pFlashPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("UpdatePackageName"), newName);

		package.m_displayName = newName;
		m_currentCustomizeNameChanged = true;
		return true;
	}

	return false;
}

//------------------------------------------------------------------------
void CEquipmentLoadout::GetWeaponSkinsForWeapon(int itemId, TAttachmentsArr& arrayAttachments)
{
	const int allItemsSize = (int)m_allItems.size();
	if (itemId >= 0 && itemId < allItemsSize)
	{
		for (int i=m_weaponsStartIndex; i<allItemsSize; ++i)
		{
			SEquipmentItem &item = m_allItems[i];

			if (item.m_category==eELC_WEAPON && itemId!=0 && itemId==item.m_parentItemId)
			{
				const bool bLocked = IsItemLocked(i, true);

				// Dont add skin if it should be hidden
				if (bLocked && item.m_hideWhenLocked)
				{
					continue;
				}
				else
				{
					uint8 currentGroupBit = BIT(m_currentPackageGroup); // Use current group, should be correct
					if ((item.m_allowedPackageGroups & currentGroupBit) == 0)
					{
						continue;
					}
				}

				SAttachmentInfo attachmentInfo(item.m_uniqueIndex);
				attachmentInfo.m_locked = (bLocked ? 1 : 0 );
				arrayAttachments.push_back(attachmentInfo);
			}
		}
	}
}

//------------------------------------------------------------------------
void CEquipmentLoadout::GetAvailableAttachmentsForWeapon(int itemId, TAttachmentsArr* arrayAttachments, TDefaultAttachmentsArr* arrayDefaultAttachments, bool bNeedUnlockDescriptions /*= true*/)
{
	int allItemsSize = (int)m_allItems.size();

	if (itemId >= 0 && itemId < allItemsSize)
	{
		CItemSharedParams* pItemShared = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(m_allItems[itemId].m_name, false);
		if (pItemShared)
		{
			const int numAccessoryParams = pItemShared->accessoryparams.size();

			m_lastSelectedWeaponName = m_allItems[itemId].m_name.c_str();

			for(int i = 0; i < numAccessoryParams; i++)
			{
				SAccessoryParams& accessoryParams = pItemShared->accessoryparams[i];
				const char* accessoryName = accessoryParams.pAccessoryClass->GetName();

#if !defined(_RELEASE)
				if ( (stricmp(accessoryParams.category.c_str(), "bottom")==0)
					|| (stricmp(accessoryParams.category.c_str(), "scope")==0)
					|| (stricmp(accessoryParams.category.c_str(), "barrel")==0)
					|| (stricmp(accessoryParams.category.c_str(), "ammo")==0))
				{
#endif
					for (int j=m_attachmentsStartIndex; j<allItemsSize; ++j)
					{
						SEquipmentItem &item = m_allItems[j];

						if (item.m_category != eELC_ATTACHMENT)
							break;

						if (stricmp(accessoryName, item.m_name.c_str())==0)
						{
							const bool bLocked = IsItemLocked(j, bNeedUnlockDescriptions, NULL) && !IsItemInCurrentLoadout(j);

							// Dont add attachment if it should be hidden
							if (bLocked && item.m_hideWhenLocked)
							{
								continue;
							}
							else
							{
								uint8 currentGroupBit = BIT(m_currentPackageGroup); // Use current group, should be correct
								if ((item.m_allowedPackageGroups & currentGroupBit) == 0)
								{
									continue;
								}
							}

							if (accessoryParams.defaultAccessory==false)
							{
								if (arrayAttachments)
								{
									SAttachmentInfo attachmentInfo(item.m_uniqueIndex);
									attachmentInfo.m_locked = (bLocked ? 1 : 0);
									arrayAttachments->push_back(attachmentInfo);
								}
							}
							else
							{
								if (arrayDefaultAttachments)
								{
									arrayDefaultAttachments->push_back(item.m_uniqueIndex);
								}
							}
							//CryLog("Found loadout attachment %s", item.m_name.c_str());
						}
					}
#if !defined(_RELEASE)
				}
				else
				{
					CryLog("Unknown loadout attachment <%s> category<%s>", accessoryName, accessoryParams.category.c_str());
					DesignerWarning(0, "Unknown loadout attachment <%s> category<%s>", accessoryName, accessoryParams.category.c_str());
				}
#endif
			}
		}
	}
}

//------------------------------------------------------------------------
void CEquipmentLoadout::GetListedAttachmentsForWeapon(int itemId, TAttachmentsArr* arrayAttachments )
{
	int allItemsSize = (int)m_allItems.size();

	if( itemId >= 0 && itemId < allItemsSize )
	{
		CItemSharedParams* pItemShared = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters( m_allItems[ itemId ].m_name, false );
		if( pItemShared )
		{
			const int numAccessoryParams = pItemShared->accessoryparams.size();

			for( int i = 0; i < numAccessoryParams; i++ )
			{
				SAccessoryParams& accessoryParams = pItemShared->accessoryparams[ i ];
				const char* accessoryName = accessoryParams.pAccessoryClass->GetName();

				for( int j = m_attachmentsStartIndex; j < allItemsSize; ++j )
				{
					SEquipmentItem &item = m_allItems[ j ];

					if (item.m_category != eELC_ATTACHMENT)
						break;

					if (stricmp(accessoryName, item.m_name.c_str())==0)
					{
						if (arrayAttachments)
						{
							SAttachmentInfo attachmentInfo(item.m_uniqueIndex);
							arrayAttachments->push_back(attachmentInfo);
						}
					}
				}
			}
		}
	}
}

//------------------------------------------------------------------------
#if LIST_LOADOUT_CONTENTS_ON_SCREEN
void CEquipmentLoadout::ListLoadoutContentsOnScreen()
{
	CryWatch ("Currently %s, last selected weapon '%s' (category=%d, Nth=%d)", m_currentlyCustomizingWeapon ? "customizing a weapon" : "not customising anything", m_lastSelectedWeaponName.c_str(), m_currentCategory, m_currentNth);

	for (uint8 i=0; i<EQUIPMENT_LOADOUT_NUM_SLOTS; i++)
	{
		CryWatch ("Contents[%u] = %u '%s'", i, m_currentCustomizePackage[i], GetItemNameFromIndex(m_currentCustomizePackage[i]));
	}
}
#endif

//------------------------------------------------------------------------
void CEquipmentLoadout::SendAvailableAttachmentsForWeaponToFlash(int itemId)
{
	if (!m_pFlashPlayer)
		return;

	TAttachmentsArr arrayAttachments;
	TDefaultAttachmentsArr arrayDefaultAttachments;

	int allItemsSize = (int)m_allItems.size();

	assert (m_currentlyCustomizingWeapon == false);

	if (itemId >= 0 && itemId < allItemsSize)
	{
		m_lastSelectedWeaponName = GetItemNameFromIndex(itemId);
		m_currentlyCustomizingWeapon = true;

		CRY_ASSERT(m_lastSelectedWeaponName != "");
	}

	GetAvailableAttachmentsForWeapon(itemId, &arrayAttachments, &arrayDefaultAttachments);

	bool bAttachmentNewDisplayRequired = false, bSecondaryAttachmentNewDisplayRequired = false;

	// Remove attachment new display
	if (itemId >= 0 && itemId < allItemsSize)
	{
		SEquipmentItem &item = m_allItems[itemId];
		if (item.m_bShowAttachmentsNew)
		{
			item.m_bShowAttachmentsNew = false;
		}
	}

	// Look for weapon skins & piggy back loop for attachment new display check
	for (int i=m_weaponsStartIndex; i<allItemsSize; ++i)
	{
		SEquipmentItem &item = m_allItems[i];

		if (item.m_category != eELC_WEAPON)
			break;

		if (item.m_subcategory==EQUIPMENT_LOADOUT_WEAPON_SUBCATEGORY_SECONDARY)
		{
			if (!bSecondaryAttachmentNewDisplayRequired && item.m_bShowAttachmentsNew)
			{
				bSecondaryAttachmentNewDisplayRequired = true;
			}
		}
		else
		{
			if (!bAttachmentNewDisplayRequired && item.m_bShowAttachmentsNew)
			{
				bAttachmentNewDisplayRequired = true;
			}
		}


		if (itemId == 0 || item.m_parentItemId != itemId)
			continue;

		SAttachmentInfo attachmentInfo(item.m_uniqueIndex);
		attachmentInfo.m_locked = (IsItemLocked(i, true) ? 1 : 0 );
		arrayAttachments.push_back(attachmentInfo);
	}

	CPlayerProgression* pPlayerProgression = CPlayerProgression::GetInstance();
	if (pPlayerProgression)
	{
		int flags = eFMBNF_None;
		
		if (!bAttachmentNewDisplayRequired)
		{
			flags |= (eFMBNF_WeaponAttachmentToken);
		}
		
		if (!bSecondaryAttachmentNewDisplayRequired)
		{
			flags |= (eFMBNF_SecondaryWeaponAttachmentToken);
		}

		if ((!bAttachmentNewDisplayRequired) && (!bSecondaryAttachmentNewDisplayRequired))
		{
			flags |= (eFMBNF_AttachmentToken);
		}

		if (flags != eFMBNF_None)
		{
			pPlayerProgression->RemoveUINewDisplayFlags(flags);
		}
	}

	IFlashVariableObject* pFlashObj;
	if(m_pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, pFlashObj))
	{
		IFlashVariableObject* pPushArray;
		if (pFlashObj->GetMember("m_allValues", pPushArray))
		{
			pPushArray->ClearElements();

			int size = arrayAttachments.size();
			for (int i=0; i<size; ++i)
			{
				IFlashVariableObject *pNewObject = NULL;
				if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
				{
					pNewObject->SetMember("m_id", arrayAttachments[i].m_itemId);
					pNewObject->SetMember("m_locked", arrayAttachments[i].m_locked);

					pPushArray->PushBack(pNewObject);
					pNewObject->Release();
				}
			}

			pPushArray->Release();
		}
		else
		{
			CryLog("Error : unable to find elements array to set available attachments");
		}

		if (pFlashObj->GetMember("m_defaultAttachments", pPushArray))
		{
			pPushArray->ClearElements();

			int size = arrayDefaultAttachments.size();
			for (int i=0; i<size; ++i)
			{
				pPushArray->PushBack(SFlashVarValue(arrayDefaultAttachments[i]));
			}

			pPushArray->Release();
		}
		else
		{
			CryLog("Error : unable to find elements array to set available attachments");
		}

		pFlashObj->Release();
	}

	m_pFlashPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("UpdateWeaponAttachments"), SFlashVarValue(itemId));
}

//------------------------------------------------------------------------
void CEquipmentLoadout::SetDefaultAttachmentsForWeapon(int itemId, uint32 Nth)
{
	TDefaultAttachmentsArr arrayDefaultAttachments;

	GetAvailableAttachmentsForWeapon(itemId, NULL, &arrayDefaultAttachments);

	SetNthWeaponAttachments(Nth, arrayDefaultAttachments);

	Display3DItem(m_currentCustomizePackage[GetSlotIndex(eELC_WEAPON, Nth)]);
}

//------------------------------------------------------------------------
void CEquipmentLoadout::SetCurrentCustomizeAttachments(IFlashPlayer *pFlashPlayer)
{
	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	if ((group.m_selectedPackage >= 0) && ((int)group.m_packages.size() > group.m_selectedPackage))
	{
		TDefaultAttachmentsArr arrayDefaultAttachments;
		for (int i=0; i<MAX_DISPLAY_DEFAULT_ATTACHMENTS; ++i)
		{
			arrayDefaultAttachments.push_back(0);
		}

		const int MAX_BACK_ARRAY_RETURN = 4;
		int iSize = pFlashPlayer->GetVariableArraySize(FRONTEND_SUBSCREEN_PATH_SET("m_backArray"));
		iSize = MIN(iSize,MAX_BACK_ARRAY_RETURN);
		if (iSize)
		{
			const char * getArray[MAX_BACK_ARRAY_RETURN];

			pFlashPlayer->GetVariableArray(FVAT_ConstStrPtr, FRONTEND_SUBSCREEN_PATH_SET("m_backArray"), 0, &getArray[0], iSize);

			for (int i=0; (i<iSize && i<MAX_DISPLAY_DEFAULT_ATTACHMENTS); i++)
			{
				int itemId = atoi(getArray[i]);
				arrayDefaultAttachments[i] = itemId;
			}
		}

		if ((EEquipmentLoadoutCategory)m_currentCategory == eELC_WEAPON)
		{
			SetNthWeaponAttachments(m_currentNth, arrayDefaultAttachments);
			UpdateCurrentCustomizePackage(m_pFlashPlayer);
		}
		else
		{
			CRY_ASSERT_MESSAGE(0, "Trying to save attachments when not customizing a weapon category");
		}
	}
}

//------------------------------------------------------------------------
void CEquipmentLoadout::SetNthWeaponAttachments(uint32 Nth, TDefaultAttachmentsArr& arrayAttachments)
{
	while (arrayAttachments.size()<MAX_DISPLAY_DEFAULT_ATTACHMENTS)	// Pad to max attachments to null any other slots
	{
		arrayAttachments.push_back(0);
	};

	int attachmentNth = 0;
	const int slot = GetSlotIndex(eELC_WEAPON, Nth) + 1;	// after weapon slot
	const int numAttachments = arrayAttachments.size();
	for (int i=slot; i<EQUIPMENT_LOADOUT_NUM_SLOTS && attachmentNth<numAttachments; ++i)
	{
		int itemId = m_currentCustomizePackage[i];
		if (m_slotCategories[i] == eELC_ATTACHMENT)
		{
			//CryLogAlways("Save attachments slot:%d attachmentNow:%d, attachmentOld;%d", i, m_currentCustomizePackage[i], attachments[attachmentNth]);
			if (m_currentCustomizePackage[i] != arrayAttachments[attachmentNth])
			{
				m_currentCustomizePackage[i] = arrayAttachments[attachmentNth];
			}
			++attachmentNth;
		}
		else if (m_slotCategories[i] == eELC_WEAPON)	// Onto next weapon, bail
			break;
	}
}

//------------------------------------------------------------------------
void CEquipmentLoadout::SetDefaultLoadout(IFlashPlayer *flashPlayer)
{
	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	int numPackage = group.m_packages.size();
	int index = group.m_selectedPackage;
	if ((index >= 0) && (numPackage > index))
	{
		SEquipmentPackage &package = group.m_packages[index];
		bool changed = false;

		for (int i=0; i<EQUIPMENT_LOADOUT_NUM_SLOTS; ++i)
		{
			if (m_currentCustomizePackage[i] != package.m_defaultContents[i])
			{
				m_currentCustomizePackage[i] = package.m_defaultContents[i];
				changed = true;
			}
		}

		if (changed)
		{
			package.m_flags |= ELOF_HAS_CHANGED;

			UpdateCurrentCustomizePackage(flashPlayer);
		}
	}
}

//------------------------------------------------------------------------
void CEquipmentLoadout::ResetLoadoutsToDefault()
{
	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	const uint32 numPackages = group.m_packages.size();
	for (uint32 i = 0; i < numPackages; ++ i)
	{
		SEquipmentPackage &package = group.m_packages[i];

		for (int a=0; a<EQUIPMENT_LOADOUT_NUM_SLOTS; ++a)
		{
			package.m_contents[a] = package.m_defaultContents[a];
		}
	}
	group.m_selectedPackage = 0;
}

//------------------------------------------------------------------------
void CEquipmentLoadout::CheckPresale()
{
	bool anyChangesMade = false;

	SPackageGroup &packageGroup = m_packageGroups[CEquipmentLoadout::Nanosuit];
	const int numItems = m_allItems.size();
	const uint32 numPackages = packageGroup.m_packages.size();
	for( uint32 iPackage = 0; iPackage < numPackages; ++iPackage )
	{
		SEquipmentPackage &package = packageGroup.m_packages[ iPackage ];

		for( int iSlot = 0; iSlot < EQUIPMENT_LOADOUT_NUM_SLOTS; ++iSlot )
		{
			uint8 itemId = package.m_contents[ iSlot ];
			if( itemId >= numItems )
			{
				CryLogAlways("CEquipmentLoadout::CheckPresale Invalid item id");
				continue;
			}

			if( itemId == 0 ) // nil item
			{
				continue;
			}

			if( package.m_contents[ iSlot ] == package.m_defaultContents[ iSlot ] )
			{
				//no point checking if it's the default
				continue;
			}

			SEquipmentItem &item = m_allItems[ itemId ];
			EUnlockType unlockType = GetUnlockTypeForItem( itemId );

			SPPHaveUnlockedQuery results;

			bool locked = IsLocked( unlockType, item.m_name.c_str(), results );

			if( ! locked && item.m_parentItemId != 0 )
			{
				EUnlockType parentUnlockType = GetUnlockTypeForItem( item.m_parentItemId );

				SEquipmentItem &parentItem = m_allItems[ item.m_parentItemId ];

				locked = IsLocked( parentUnlockType, parentItem.m_name.c_str(), results );
			}

			if( locked && results.exists )
			{
				//don't have access to this thing, replace with default;
				package.m_contents[ iSlot ] = package.m_defaultContents[ iSlot ];

				anyChangesMade = true;

				//if we've reset a weapon, also reset the attachments on the weapon
				if( m_slotCategories[ iSlot ] == eELC_WEAPON )
				{
					int iAttachment = iSlot+1;
					while( m_slotCategories[ iAttachment ] == eELC_ATTACHMENT )
					{
						package.m_contents[ iAttachment ] = package.m_defaultContents[ iAttachment ];
						iAttachment++;
					}
				}
			}
		}
	}	

#if LOADOUT_USES_ONLINE_PROFILE
	//if any changes made, we should probably update the online copy of the loadouts
	if( anyChangesMade )
	{
		SaveToOnlineProfile();
	}
#endif

}

//------------------------------------------------------------------------
int CEquipmentLoadout::GetItemIndexFromName(const char *name)
{
	TEquipmentItems::iterator itCurrent = m_allItems.begin();
	TEquipmentItems::iterator itEnd = m_allItems.end();

	while (itCurrent != itEnd)
	{
		if (!stricmp(name, itCurrent->m_name.c_str()))
			return itCurrent->m_uniqueIndex;

		++itCurrent;
	}

	return 0;
}

//------------------------------------------------------------------------
const char* CEquipmentLoadout::GetItemNameFromIndex(int idx)
{
	const int numItems = m_allItems.size();
	if (idx > 0  && idx < numItems)
	{
		return m_allItems.at(idx).m_name.c_str();
	}

	return "";
}

//------------------------------------------------------------------------
int CEquipmentLoadout::GetPackageIndexFromName(EEquipmentPackageGroup group, const char *name)
{
	if (name)
	{
		SPackageGroup &packageGroup = m_packageGroups[group];
		int num = packageGroup.m_packages.size();

		for (int i=0; i<num; ++i)
		{
			if (!stricmp(name, packageGroup.m_packages[i].m_name.c_str()))
			{
				return i;
			}
		}
	}

	return INVALID_INDEX;
}

//------------------------------------------------------------------------
int CEquipmentLoadout::GetPackageIndexFromId( EEquipmentPackageGroup group, int id )
{
	SPackageGroup &packageGroup = m_packageGroups[group];
	int numPackages = packageGroup.m_packages.size();

	for (int i = 0; i < numPackages; ++ i)
	{
		if (packageGroup.m_packages[i].m_id == id)
		{
			return i;
		}
	}
	return INVALID_INDEX;
}

//------------------------------------------------------------------------
const char* CEquipmentLoadout::GetPackageDisplayFromIndex(int index)
{
	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	const int numPackages = group.m_packages.size();
	if (index < numPackages)
	{
		SEquipmentPackage& pEquipment = group.m_packages[index];
		
		return pEquipment.m_displayName.c_str();
	}

	return NULL;
}

//------------------------------------------------------------------------
const char* CEquipmentLoadout::GetPackageDisplayFromName(const char *name)
{
	SEquipmentPackage* pEquipment = GetPackageFromName(name);
	if(pEquipment)
	{
		return pEquipment->m_displayName.c_str();
	}

	return NULL;
}

//------------------------------------------------------------------------
CEquipmentLoadout::SEquipmentPackage *CEquipmentLoadout::GetPackageFromName(const char *name)
{
	if (name)
	{
		char groupName[32];
		size_t skipChars = cry_copyStringUntilFindChar(groupName, name, sizeof(groupName), '_');
		EEquipmentPackageGroup group = KEY_BY_VALUE(groupName, s_equipmentPackageGroups);
		int index = GetPackageIndexFromName(group, name + skipChars);
		if (index >= 0)
		{
			return &m_packageGroups[group].m_packages[index];
		}
	}

	return NULL;
}

//------------------------------------------------------------------------
void CEquipmentLoadout::ClGetCurrentLoadoutParams( CGameRules::EquipmentLoadoutParams &params )
{
	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	const int numPackages = group.m_packages.size();
	if (group.m_selectedPackage < numPackages)
	{
		TEquipmentPackageContents &contents = group.m_packages[group.m_selectedPackage].m_contents;

		memcpy( (void*)params.m_contents, (void*)contents, sizeof(contents));
	}
}

//------------------------------------------------------------------------
void CEquipmentLoadout::OnGameEnded()
{
	m_clientLoadouts.clear();

	m_currentPackageGroup = Nanosuit;
}

//------------------------------------------------------------------------
void CEquipmentLoadout::OnRoundEnded()
{
	TClientEquipmentPackages::const_iterator end = m_clientLoadouts.end();
	for (TClientEquipmentPackages::iterator it = m_clientLoadouts.begin(); it != end; ++ it)
	{
//		IActor *pActor = g_pGame->GetGameRules()->GetActorByChannelId(it->first);
//		CryLog("CEquipmentLoadout::OnRoundEnded() clearing set on server for actor=%s", pActor ? pActor->GetEntity()->GetName() : "NULL");
		it->second.m_flags &= ~ELOF_HAS_BEEN_SET_ON_SERVER;
	}
}

//------------------------------------------------------------------------
void CEquipmentLoadout::PrecacheLevel()
{
	LOADING_TIME_PROFILE_SECTION;
	CGameSharedParametersStorage* pGameParamsStorage = g_pGame->GetGameSharedParametersStorage();
	std::vector<SEquipmentItem>::const_iterator it = m_allItems.begin();
	std::vector<SEquipmentItem>::const_iterator itEnd = m_allItems.end();
	for(; it != itEnd; ++it)
	{
		IEntityClass* pItemClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(it->m_name);
		if (pItemClass)
		{
			CItemSharedParams *pSharedParams = pGameParamsStorage->GetItemSharedParameters(pItemClass->GetName(), false);
			if(!pSharedParams)
			{
				GameWarning("Uninitialised item params. Has the xml been setup correctly for item %s?", pItemClass->GetName());
			}
			else
			{
				pSharedParams->CacheResourcesForLevelStartMP(pGameParamsStorage->GetItemResourceCache(), pItemClass);
			}
		}
	}


	IEntityClass* pBinocularsClass = CItem::sBinocularsClass;
	if (!pBinocularsClass)
	{
		pBinocularsClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass("Binoculars");
	}

	if (pBinocularsClass)
	{
		CItemSharedParams *pBinocularSharedParams = pGameParamsStorage->GetItemSharedParameters(pBinocularsClass->GetName(), false);
		if(!pBinocularSharedParams)
		{
			GameWarning("Uninitialised item params. Has the xml been setup correctly for item %s?", pBinocularsClass->GetName());
		}
		else
		{
			pBinocularSharedParams->CacheResourcesForLevelStartMP(pGameParamsStorage->GetItemResourceCache(), pBinocularsClass);
		}
	}
}

//------------------------------------------------------------------------
void CEquipmentLoadout::InvalidateLastSentLoadout()
{
	CryLog("CEquipmentLoadout::InvalidateLastSentLoadout()");

	for (int i = 0; i < eEPG_NumGroups; ++ i)
	{
		m_packageGroups[i].m_lastSentPackage = INVALID_PACKAGE;		
	}
}

//------------------------------------------------------------------------
void CEquipmentLoadout::ForceSelectLastSelectedLoadout()
{
	//This prevents any mis-setting of this from meaning that the force loadout select fails
	m_bGoingBack = false;

	// Select the currently highlighted package.
	SetSelectedPackage(GetCurrentHighlightPackageIndex());

	// Ensure we actually send the loadout
	InvalidateLastSentLoadout();

	LoadoutMenuClosed();

	TFlashFrontEndPtr pFlashMenu = g_pGame->GetFlashFrontEnd();
	if (pFlashMenu.get())
	{
		pFlashMenu->Schedule(eSchedule_Clear);

		CMPMenuHub *pMPMenu = pFlashMenu->GetMPMenu();
		if (pMPMenu)
		{
			pMPMenu->ForceCompletePreGame();
		}
	}
}

//------------------------------------------------------------------------
bool CEquipmentLoadout::AllowedPerk( const SEquipmentItem &item ) const
{
	if (g_pGameCVars->g_allowSuitPerks == eASP_All)
	{
		return true;
	}
	else if (g_pGameCVars->g_allowSuitPerks == eASP_AutoArmourOnly)
	{
		return (item.m_perkId == ePerk_AutoArmour);
	}
	else if (g_pGameCVars->g_allowSuitPerks == eASP_NoAutoArmour)
	{
		return (item.m_perkId != ePerk_AutoArmour);
	}
	return false;
}

//------------------------------------------------------------------------
int CEquipmentLoadout::GetSelectedPackage() const
{
	const SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	return group.m_selectedPackage;
}

//------------------------------------------------------------------------
int CEquipmentLoadout::GetCurrentHighlightPackageIndex() const
{
	const SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	return group.m_highlightedPackage;
}

//------------------------------------------------------------------------
void CEquipmentLoadout::OnGameReset()
{
	// Mark all loadouts as changed so that perks get reapplied
	TClientEquipmentPackages::const_iterator end = m_clientLoadouts.end();
	for (TClientEquipmentPackages::iterator it = m_clientLoadouts.begin(); it != end; ++ it)
	{
		SClientEquipmentPackage &package = it->second;
		package.m_flags |= (ELOF_HAS_CHANGED);
	}
}

#if LOADOUT_USES_ONLINE_PROFILE
//------------------------------------------------------------------------
void CEquipmentLoadout::OnOnlineProfileDownloaded()
{
	LoadFromOnlineProfile();
}

//------------------------------------------------------------------------
int LoadoutUtil_ReadInt(const char **ppSetting, int &remainingLength)
{
	const char *pString = *ppSetting;

	int result = 0;
	while ((pString[0] <= '9') && (pString[0] >= '0'))
	{
		result *= 10;
		result += (pString[0] - '0');
		pString ++;
		remainingLength --;
	}

	if (pString[0] == ',')
	{
		pString ++;
		remainingLength --;
	}

	*ppSetting = pString;
	return result;
}

//------------------------------------------------------------------------
bool LoadoutUtil_WriteInt(char **ppSetting, int numValue, int &remainingLength, bool bAddDelimiter)
{
	char strValue[20] = {0};
	cry_sprintf(strValue, 20, "%d", numValue);

	int valueLength = strlen(strValue) + (bAddDelimiter ? 1 : 0);
	if (valueLength > remainingLength)
	{
		return false;
	}

	char *pString = *ppSetting;

	cry_sprintf(pString, remainingLength, "%s", strValue);

	if (bAddDelimiter)
	{
		pString[valueLength - 1] = ',';
	}

	*ppSetting += valueLength;
	remainingLength -= valueLength;

	return true;
}

#define EQUIPMENT_LOADOUT_ONLINE_VERSION_NUMBER 1

//------------------------------------------------------------------------
void CEquipmentLoadout::LoadFromOnlineProfile()
{
	COnlineProfileManager *pOnlineProfileManager = g_pGame->GetOnlineProfileManager();
	const char *pSetting = pOnlineProfileManager->GetSetting(ONLINE_PROFILE_SETTING_LOADOUT);
	if (pSetting)
	{
		int remainingLength = strlen(pSetting);

		const int version = LoadoutUtil_ReadInt(&pSetting, remainingLength);
		if (version != EQUIPMENT_LOADOUT_ONLINE_VERSION_NUMBER)
		{
			CryLog("CEquipmentLoadout::LoadFromOnlineProfile() failed - setting string is incorrect version");
			return;
		}

		int numAttempts = 0;
		const int numItems = (int) m_allItems.size();
		while (*pSetting && (numAttempts < 20))
		{
			int groupId = LoadoutUtil_ReadInt(&pSetting, remainingLength);
			int loadoutId = LoadoutUtil_ReadInt(&pSetting, remainingLength);

			if (groupId >= eEPG_NumGroups)
			{
				// TODO: Probably wipe the saved setting since it has invalid data in it
				return;
			}
			SPackageGroup &packageGroup = m_packageGroups[groupId];
			const int numPackages = (int)packageGroup.m_packages.size();

			int loadoutIndex = GetPackageIndexFromId((EEquipmentPackageGroup) groupId, loadoutId);
			if ((loadoutIndex != INVALID_INDEX) && (loadoutIndex < numPackages))
			{
				SEquipmentPackage &package = packageGroup.m_packages[loadoutIndex];
				TFixedString displayName = "";

				int nameLength = LoadoutUtil_ReadInt(&pSetting, remainingLength);
				if (nameLength > remainingLength)
				{
					// TODO: Probably wipe the saved setting since it has invalid data in it
					return;
				}

				package.m_displayName.clear();
				package.m_displayName.append(pSetting, nameLength);
				pSetting += nameLength;
				if (pSetting[0] != ',')
				{
					// TODO: Probably wipe the saved setting since it has invalid data in it
					return;
				}
				pSetting ++;

				int numItemEntries = LoadoutUtil_ReadInt(&pSetting, remainingLength);

				for (int i = 0; i < numItemEntries; ++ i)
				{
					int slotIndex = LoadoutUtil_ReadInt(&pSetting, remainingLength);
					int itemIndex = LoadoutUtil_ReadInt(&pSetting, remainingLength);
					
					if ((slotIndex >= 0) && (slotIndex < EQUIPMENT_LOADOUT_NUM_SLOTS) && 
							(itemIndex > INVALID_INDEX) && (itemIndex < numItems))
					{
						package.m_contents[slotIndex] = itemIndex;
					}
				}
			}
			++ numAttempts;
		}
		if (numAttempts == 20)
		{
			CryLog("CEquipmentLoadout::LoadFromOnlineProfile() Failed to load online profile");
			CRY_ASSERT(!"CEquipmentLoadout::LoadFromOnlineProfile() Failed to load online profile");
		}
	}
}

//------------------------------------------------------------------------
void CEquipmentLoadout::SaveToOnlineProfile()
{
	const int k_maxSize = 3000;

	char settingMem[k_maxSize] = {0};

	char *pString = settingMem;
	int remainingLength = k_maxSize - 1;		// Leave room for the null terminator on the end

	LoadoutUtil_WriteInt(&pString, EQUIPMENT_LOADOUT_ONLINE_VERSION_NUMBER, remainingLength, true);

	bool bResult = true;
	bool bNeedsPreceedingComma = false;

	for (int groupId = 0; groupId < (int)eEPG_NumGroups; ++ groupId)
	{
		SPackageGroup &packageGroup = m_packageGroups[groupId];
		const int numPackages = (int)packageGroup.m_packages.size();

		for (int packageIdx = 0; packageIdx < numPackages; ++ packageIdx)
		{
			SEquipmentPackage &package = packageGroup.m_packages[packageIdx];
			if (package.m_flags & ELOF_CAN_BE_CUSTOMIZED)			// Only need to save packages that the user can change
			{
				if (bNeedsPreceedingComma && (remainingLength > 1))
				{
					pString[0] = ',';
					pString ++;
					remainingLength --;
				}

				bResult &= LoadoutUtil_WriteInt(&pString, groupId, remainingLength, true);
				bResult &= LoadoutUtil_WriteInt(&pString, package.m_id, remainingLength, true);

				int nameLength = package.m_displayName.size();
				bResult &= LoadoutUtil_WriteInt(&pString, nameLength, remainingLength, true);
				if (remainingLength > (nameLength + 1))
				{
					strcpy(pString, package.m_displayName.c_str());
					pString += nameLength;
					pString[0] = ',';
					pString ++;
					remainingLength -= (nameLength + 1);
				}
				
				const int numItemEntries = EQUIPMENT_LOADOUT_NUM_SLOTS;
				bResult &= LoadoutUtil_WriteInt(&pString, numItemEntries, remainingLength, true);

				for (int i = 0; i < numItemEntries; ++ i)
				{
					bResult &= LoadoutUtil_WriteInt(&pString, i, remainingLength, true);
					bResult &= LoadoutUtil_WriteInt(&pString, package.m_contents[i], remainingLength, (i != (numItemEntries - 1)));
				}

				bNeedsPreceedingComma = true;
			}
		}
	}

	if (bResult)
	{
		COnlineProfileManager *pOnlineProfileManager = g_pGame->GetOnlineProfileManager();
		pOnlineProfileManager->SetSetting(ONLINE_PROFILE_SETTING_LOADOUT, settingMem, true);
	}
	else
	{
		CryLog("CEquipmentLoadout::SaveToOnlineProfile() failed to create settings string");
		CRY_ASSERT(!"CEquipmentLoadout::SaveToOnlineProfile() failed to create settings string");
	}
}
#endif




const CEquipmentLoadout::SPackageGroup& CEquipmentLoadout::GetCurrentPackageGroup()
{
	return m_packageGroups[m_currentPackageGroup];
}

const CEquipmentLoadout::SEquipmentPackage* CEquipmentLoadout::GetPackageFromId(const int index)
{
	return GetPackageFromIdInternal(index);
}

CEquipmentLoadout::SEquipmentPackage* CEquipmentLoadout::GetPackageFromIdInternal(const int index)
{
	if (index>=0 && index<(int)m_packageGroups[m_currentPackageGroup].m_packages.size())
	{
		return &m_packageGroups[m_currentPackageGroup].m_packages[index];
	}
	return NULL;
}

const CEquipmentLoadout::SEquipmentItem* CEquipmentLoadout::GetItem(const int index)
{
	if (index>=0 && index<(int)m_allItems.size())
	{
		return &m_allItems[index];
	}
	return NULL;
}

const CEquipmentLoadout::SEquipmentItem* CEquipmentLoadout::GetItemByName(const char *name) const
{
	if (name && name[0]!=0)
	{
		TEquipmentItems::const_iterator itCurrent = m_allItems.begin();
		TEquipmentItems::const_iterator itEnd = m_allItems.end();

		while (itCurrent != itEnd)
		{
			if (stricmp(name, itCurrent->m_name.c_str())==0)
			{
				return &(*itCurrent);
			}

			++itCurrent;
		}
	}

	return NULL;
}

CEquipmentLoadout::EEquipmentLoadoutCategory CEquipmentLoadout::GetSlotCategory(const int slot)
{
	if (slot>=0 && slot<EQUIPMENT_LOADOUT_NUM_SLOTS)
	{
		return (EEquipmentLoadoutCategory)m_slotCategories[slot];
	}
	return eELC_NONE;
}

const char * CEquipmentLoadout::GetModelName( uint8 modelIndex ) const
{
	return m_modelNames[modelIndex].c_str();
}

uint8 CEquipmentLoadout::GetModelIndexOverride( uint16 channelId ) const
{
	TClientEquipmentPackages::const_iterator it= m_clientLoadouts.find(channelId);
	if (it != m_clientLoadouts.end())
	{
		return it->second.m_modelIndex;
	}
	return MP_MODEL_INDEX_DEFAULT;
}

uint8 CEquipmentLoadout::AddModel( const char *pModelName )
{
	uint8 index = MP_MODEL_INDEX_DEFAULT;
	int numKnownModels = m_modelNames.size();
	for (int i = 0; i < numKnownModels; ++ i)
	{
		if (!stricmp(m_modelNames[i].c_str(), pModelName))
		{
			index = (uint8)i;
			break;
		}
	}
	if (index == MP_MODEL_INDEX_DEFAULT)
	{
#ifndef _RELEASE
		if (m_modelNames.size() == (MP_MODEL_INDEX_DEFAULT - 1))
		{
			CryFatalError("Too many player models");
		}
#endif
		m_modelNames.push_back(pModelName);
		index = m_modelNames.size() - 1;
	}
	return index;
}

int CEquipmentLoadout::IsWeaponInCurrentLoadout( const ItemString &weaponName )
{
	SPackageGroup &group = m_packageGroups[m_currentPackageGroup];
	const int numPackage = group.m_packages.size();
	if ((numPackage > 0) && (numPackage > (int)group.m_selectedPackage))
	{
		TEquipmentPackageContents &contents = group.m_packages[group.m_selectedPackage].m_contents;
		int idx = GetItemIndexFromName(weaponName.c_str());
		int weaponNumber = 0;
		int slotIdx = GetSlotIndex(eELC_WEAPON, weaponNumber);
		while (slotIdx != -1)
		{
			if (contents[slotIdx] == idx)
			{
				return weaponNumber;
			}
			++weaponNumber;
			slotIdx = GetSlotIndex(eELC_WEAPON, weaponNumber);
		}
	}
	return -1;
}

bool CEquipmentLoadout::IsItemInCurrentLoadout( const int index ) const
{
	const SPackageGroup& group = m_packageGroups[m_currentPackageGroup];
	const int numPackage = group.m_packages.size();
	if (group.m_selectedPackage>=0 && group.m_selectedPackage<numPackage)
	{
		const TEquipmentPackageContents &contents = group.m_packages[group.m_selectedPackage].m_contents;
		for (int i=0; i<EQUIPMENT_LOADOUT_NUM_SLOTS; i++)
		{
			if(contents[i]==index)
			{
				return true;
			}
		}
	}
	return false;
}

void CEquipmentLoadout::RandomChoiceModel()
{
	m_bShowCellModel = (cry_rand() % 2) == 0;
}

void CEquipmentLoadout::UpdateClassicModeModel( uint16 channelId, int teamId )
{
	TClientEquipmentPackages::iterator it= m_clientLoadouts.find(channelId);
	if (it != m_clientLoadouts.end())
	{
		SClientEquipmentPackage &package = it->second;

		int numItems = m_allItems.size();
		for (int i = 0; i < EQUIPMENT_LOADOUT_NUM_SLOTS; ++ i)
		{
			uint8 itemId = package.m_contents[i];
			if ((itemId > 0) && (itemId < numItems))
			{
				SEquipmentItem &item = m_allItems[itemId];
				if (item.m_category == eELC_WEAPON)
				{
					package.m_modelIndex = GetClassicModeModel(itemId, (teamId == 2) ? SClassicModel::eMT_Cell : SClassicModel::eMT_Rebel);
					break;
				}
			}
		}
	}
}

uint8 CEquipmentLoadout::GetClassicModeModel( int itemId, SClassicModel::EModelType modelType ) const
{
	TClassicMap::const_iterator it = m_classicMap.find(itemId);
	if (it != m_classicMap.end())
	{
		const SClassicModel& classicModel = it->second;
		return classicModel.m_modelIndex[modelType];
	}
	return MP_MODEL_INDEX_DEFAULT;
}

void CEquipmentLoadout::StreamFPGeometry( const EPrecacheGeometryEvent event, const int package )
{
	const SPackageGroup& group = m_packageGroups[m_currentPackageGroup];
	const TEquipmentPackageContents& contents = group.m_packages[package].m_contents;
	CGameSharedParametersStorage* pStorage = g_pGame->GetGameSharedParametersStorage();

	int entry = 0;
	if(ICharacterManager* pCharManager = gEnv->pCharacterManager)
	{
		for (int i=0; i<EQUIPMENT_LOADOUT_NUM_SLOTS; i++)
		{
			if( m_slotCategories[i] == eELC_WEAPON )
			{
				const char * itemName = GetItemNameFromIndex(contents[i]);
				if (itemName != NULL && itemName[0])
				{
					if(CItemSharedParams* pItemSharedParams = pStorage->GetItemSharedParameters(itemName, false))
					{
						if(const SGeometryDef* pGeomDef = pItemSharedParams->GetGeometryForSlot(eIGS_FirstPerson))
						{
							pCharManager->StreamKeepCharacterResourcesResident(pGeomDef->modelPath.c_str(), 0, true);
							m_streamedGeometry[(event*FPWEAPONCACHEITEMS)+entry] = pGeomDef->modelPath.c_str();
							CryLog("Streaming in: %s", pGeomDef->modelPath.c_str());
							if(++entry==FPWEAPONCACHEITEMS)
								break;
						}
					}
				}
			}
		}
	}
}

void CEquipmentLoadout::ReleaseStreamedFPGeometry( const EPrecacheGeometryEvent event )
{
	ICharacterManager* pCharManager = gEnv->pCharacterManager;
	for(int i=0; i<ePGE_Total; i++)
	{
		if( event==ePGE_All || event==(i/FPWEAPONCACHEITEMS) )
		{
			if(pCharManager)
			{
				pCharManager->StreamKeepCharacterResourcesResident(m_streamedGeometry[i].c_str(), 0, false);
			}
			m_streamedGeometry[i] = "";
		}
	}
}

void CEquipmentLoadout::Debug()
{
	for(int i=0; i<ePGE_Total; i++)
	{
		CryWatch("[File: %s] %s", m_streamedGeometry[i].c_str(), gEnv->pCharacterManager ? gEnv->pCharacterManager->StreamHasCharacterResources(m_streamedGeometry[i].c_str(), 0) ? "LOADED" : "LOADING" : "NO CHARACTER MANAGER" );
	}
}

void CEquipmentLoadout::InitUnlockedAttachmentFlags()
{
	m_unlockedAttachments.clear();

	TWeaponsVec::iterator weaponsIter = m_allWeapons.begin();
	TWeaponsVec::iterator weaponsEnd  = m_allWeapons.end();

	CPlayerProgression* pPlayerProgression = CPlayerProgression::GetInstance();
	string fullAttachmentName;

	for( ; weaponsIter < weaponsEnd; ++weaponsIter )
	{
		SEquipmentItem& weapItem = m_allItems[ weaponsIter->m_id ];
		const char* pWeapName = weapItem.m_name.c_str();

		uint32 unlockedAttachFlags = 0;

		if( CItemSharedParams* pItemSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(pWeapName, false) )
		{
			TAccessoryParamsVector& accessories = pItemSharedParams->accessoryparams;
			const int numAccessoryParams = accessories.size();

			uint32 attachBit = 1;
		
			for( int iAttach = 0; iAttach < numAccessoryParams; iAttach++, attachBit <<= 1 )
			{
				const SAccessoryParams* accessoryParams = &accessories[iAttach];
				const char* itemName = accessoryParams->pAccessoryClass->GetName();

				const char* tempItemNameStr;

				// Make naming match up with existing names
				if( strstr( itemName, "Ironsight" ) != NULL )
				{
					tempItemNameStr = "Ironsight";
				}
				else if( stricmp( itemName, "Single" ) == 0 )
				{
					tempItemNameStr = "SemiAutomaticFire";
				}
				else
				{
					tempItemNameStr = itemName;
				}

				fullAttachmentName.Format( "%s.%s", pWeapName,  tempItemNameStr );

				SPPHaveUnlockedQuery results;
				bool found = pPlayerProgression->HaveUnlocked( eUT_Attachment, fullAttachmentName.c_str(), results);

				if( results.unlocked || found == false )
				{
					unlockedAttachFlags |= attachBit;
				}
			}

			uint32 crc = gEnv->pSystem->GetCrc32Gen()->GetCRC32Lowercase( weapItem.m_name.c_str() );
			
			m_unlockedAttachments.insert( TWeaponAttachmentFlagMap::value_type( crc, unlockedAttachFlags ) );
		}
	}
}

uint32 CEquipmentLoadout::GetWeaponAttachmentFlags( const char* pWeaponName )
{
	if( IEntityClass* pWeaponClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass( pWeaponName ) )
	{
		g_pGame->GetWeaponSystem()->GetWeaponAlias().UpdateClass( &pWeaponClass );

		const char* className = pWeaponClass->GetName();

		uint32 crc = gEnv->pSystem->GetCrc32Gen()->GetCRC32Lowercase( className );

		TWeaponAttachmentFlagMap::iterator it = m_currentAvailableAttachments.find( crc );

		if( it != m_currentAvailableAttachments.end() )
		{
			return it->second;
		}
	}

	return 0;
}

void CEquipmentLoadout::UpdateWeaponAttachments( IEntityClass* pWeaponClass, IEntityClass* pAccessory )
{
	g_pGame->GetWeaponSystem()->GetWeaponAlias().UpdateClass( &pWeaponClass );

	const char* className = pWeaponClass->GetName();

	uint32 crc = gEnv->pSystem->GetCrc32Gen()->GetCRC32Lowercase( className );

	CryLog( "CEquipmentLoadout::UpdateWeaponAttachments weap %s attach %s", className, pAccessory->GetName() );

	TWeaponAttachmentFlagMap::iterator it = m_currentAvailableAttachments.find( crc );

	if( it != m_currentAvailableAttachments.end() )
	{
		if( CItemSharedParams * pItemSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(className, false) )
		{
			TAccessoryParamsVector& accessories = pItemSharedParams->accessoryparams;
			const int numAccessoryParams = accessories.size();

			uint32 attachBit = 1;

			for( int iAttach = 0; iAttach < numAccessoryParams; iAttach++, attachBit <<= 1 )
			{
				//can direct compare pointers as only one instance of each class type
				if( accessories[ iAttach ].pAccessoryClass == pAccessory )
				{
					it->second |= attachBit;
					break;
				}
			}
		}
	}
}

void CEquipmentLoadout::SetCurrentAttachmentsToUnlocked()
{
	m_currentAvailableAttachments = m_unlockedAttachments;
}

void CEquipmentLoadout::SpawnedWithLoadout( uint8 loadoutIdx )
{
	SPackageGroup &group = m_packageGroups[ m_currentPackageGroup ];
	const int numPackage = group.m_packages.size();
	if( numPackage > loadoutIdx )
	{
		SEquipmentPackage& package = group.m_packages[loadoutIdx];

		//only needed for default loadouts
		if( (package.m_flags & ELOF_CAN_BE_CUSTOMIZED) == 0 )
		{
			TEquipmentPackageContents &contents = package.m_contents;

			const char* currentWeapon = NULL;
			IEntityClass* pWeaponClass = NULL;
			IEntityClassRegistry* pReg = gEnv->pEntitySystem->GetClassRegistry();

			for (int i=0; i<EQUIPMENT_LOADOUT_NUM_SLOTS; ++i)
			{
				if ( m_slotCategories[i] == eELC_WEAPON )
				{
					currentWeapon = m_allItems[ package.m_contents[ i ] ].m_name.c_str();
					pWeaponClass = pReg->FindClass( currentWeapon );
				}
				else if ( m_slotCategories[ i ] == eELC_ATTACHMENT )
				{
					//only non-zero contents IDs
					if( int contentindx = package.m_contents[ i ]  )
					{
						const char* attachmentName = m_allItems[ contentindx ].m_name.c_str();
						IEntityClass* pAttachmentClass = pReg->FindClass( attachmentName );
						UpdateWeaponAttachments( pWeaponClass, pAttachmentClass );
					}
				}
			}
		}
	}
}



 