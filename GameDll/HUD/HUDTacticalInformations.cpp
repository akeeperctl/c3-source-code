#include "StdAfx.h"

#include "HUDTacticalInformations.h"

#include "StringUtils.h"
#include "IVehicleSystem.h"
#include <GameXmlParamReader.h>
#include "FrontEnd/FlashFrontEnd.h"

//////////////////////////////////////////////////////////////////////////


CHUDTacticalInformations::CHUDTacticalInformations()
{
	//Registering the weapon icons
	RegisterWeaponIconType(eIconType_AGL, "AGL");
	RegisterWeaponIconType(eIconType_Ay89, "ay89");
	RegisterWeaponIconType(eIconType_C4, "C4");
	RegisterWeaponIconType(eIconType_Dsg1, "DSG1");
	RegisterWeaponIconType(eIconType_Feline, "Feline");
	RegisterWeaponIconType(eIconType_Feline, "CellFeline");
	RegisterWeaponIconType(eIconType_Frag_Grenade, "FragGrenade");
	RegisterWeaponIconType(eIconType_Gauss, "GaussRifle");
	RegisterWeaponIconType(eIconType_Gauss, "CellGauss");
	RegisterWeaponIconType(eIconType_Grendel, "Grendel");
	RegisterWeaponIconType(eIconType_Hammer, "Hammer");
	RegisterWeaponIconType(eIconType_Hammer, "CellHammer");
	RegisterWeaponIconType(eIconType_Hmg, "HMG");
	RegisterWeaponIconType(eIconType_Jackall, "Jackal");
	RegisterWeaponIconType(eIconType_Jaw, "JAW");
	RegisterWeaponIconType(eIconType_K_Volt, "K-Volt");
	RegisterWeaponIconType(eIconType_K_Volt, "CellK-Volt");
	RegisterWeaponIconType(eIconType_Ltag, "LTag");
	//RegisterWeaponIconType(eIconType_Majestic, "ay89");
	RegisterWeaponIconType(eIconType_Majestic, "Revolver");
	RegisterWeaponIconType(eIconType_Marshall, "Marshall");
	RegisterWeaponIconType(eIconType_Mk60, "Mk60");
	RegisterWeaponIconType(eIconType_Nova, "Nova");
	RegisterWeaponIconType(eIconType_Scar, "SCAR");
	RegisterWeaponIconType(eIconType_Scar, "CellSCAR");
	RegisterWeaponIconType(eIconType_Scar, "SCARAB");
	RegisterWeaponIconType(eIconType_Scar, "CellSCARAB");
	RegisterWeaponIconType(eIconType_Typhoon, "Typhoon");
	RegisterWeaponIconType(eIconType_Frag_Grenade, "FlashBangGrenades");
	RegisterWeaponIconType(eIconType_Microwave, "mike");
	RegisterWeaponIconType(eIconType_Microwave, "CellMike");
	RegisterWeaponIconType(eIconType_AY69, "AY69");
	RegisterWeaponIconType(eIconType_HeavyMortar, "Heavy_mortar");
	RegisterWeaponIconType(eIconType_HeavyMinigun, "Heavy_minigun");
	RegisterWeaponIconType(eIconType_GruntPlasmaRifle, "Grunt_PlasmaRifle");
	RegisterWeaponIconType(eIconType_LightningGun, "LightningGun");
	RegisterWeaponIconType(eIconType_PlasmaThrower, "plasma_thrower");
}



CHUDTacticalInformations::~CHUDTacticalInformations()
{
}


void CHUDTacticalInformations::Reset()
{
	OnUnloadLevel();
	m_informations.clear();
}


void CHUDTacticalInformations::OnUnloadLevel()
{
	m_levelInformations.clear();
}


void CHUDTacticalInformations::Init(const char* path)
{
	XmlNodeRef xml = GetISystem()->LoadXmlFromFile(path);
	if(!xml)
		return;

	CGameXmlParamReader xmlReader(xml);

	const int numChildren = xmlReader.GetUnfilteredChildCount();
	for(int i = 0; i < numChildren; ++i)
	{
		const XmlNodeRef infoXML = xmlReader.GetFilteredChildAt(i);
		if((infoXML == NULL) || stricmp(infoXML->getTag(), "Info"))
			continue;

		Add(infoXML->getAttr("class"), infoXML->getAttr("primary"), infoXML->getAttr("secondary"), infoXML->getAttr("tertiary"), infoXML->getAttr("icon"), infoXML->getAttr("videopath"), infoXML->getAttr("database"));
	}
}



void CHUDTacticalInformations::Add(const char* className, const char* primary, const char* secondary, const char* tertiary, const char* icon /*= NULL*/, const char* videopath /*= NULL*/, const char* database /*= NULL*/)
{
	if(!className || !className[0])
		return;

	uint32 id = CryStringUtils::CalculateHash(className);

	ETacticalInformationIconType iconType = eIconType_Usable;

	if(icon)
	{
		if(!stricmp("weapon", icon))
		{
			iconType = GetWeaponIconType(className);
		}
		else if(!stricmp("enemy", icon))
		{
			iconType = eIconType_EnemyGreen;
		}
		else if(!stricmp("friendly", icon))
		{
			iconType = eIconType_Friendly;
		}
		else if(!stricmp("ammo", icon))
		{
			iconType = eIconType_AmmoBox;
		}
		else if(!stricmp("arrowbox", icon))
		{
			iconType = eIconType_ArrowBox;
		}
		else if(!stricmp("arrow", icon))
		{
			iconType = eIconType_Arrow;
		}
		else if(!stricmp("upgrade", icon))
		{
			iconType = eIconType_SuitUpgrade;
		}
		else if(!stricmp("explosive", icon))
		{
			iconType = eIconType_Explosive;
		}
		else if(!stricmp("smartmine_cell", icon))
		{
			iconType = eIconType_SmartMine_Cell;
		}
		else if(!stricmp("minefield_cell", icon))
		{
			iconType = eIconType_MineField_Cell;
		}
		else if(!stricmp("collectible", icon))
		{
			iconType = eIconType_Collectible;
		}
	}

	if (!g_pGame->GetFlashMenu()->IsGameActive())
	{
		m_informations.insert(std::make_pair(id, STacticalInformation(primary, secondary, tertiary, iconType, videopath, database)));
	}
	else
	{
		m_levelInformations.insert(std::make_pair(id, STacticalInformation(primary, secondary, tertiary, iconType, videopath, database)));
	}
}



const STacticalInformation* CHUDTacticalInformations::Get(const char* overrideClassName, const EntityId entityId, const bool logWarning)
{
	const STacticalInformation* pInfo = GetByClass(overrideClassName);
	if(!pInfo) // Try finding it from entity only if override lookup fails
	{
		pInfo = GetByEntityID(entityId); // This first tries by archetype before trying actual entity class
	}

#ifndef _RELEASE
	if(!pInfo && logWarning && !stl::find(m_warnings, CONST_TEMP_STRING(overrideClassName)))
	{
		CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "Unknown Interest Point Type '%s'", overrideClassName);
		ScopedSwitchToGlobalHeap useGlobalHeap;
		m_warnings.push_back(overrideClassName);
	}
#endif //_RELEASE

	return pInfo;
}



const STacticalInformation* CHUDTacticalInformations::GetByEntityID(const EntityId entityId) const
{
	if(!entityId)
		return NULL;

	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(entityId);
	if(!pEntity)
		return NULL;

	CryFixedStringT<64> className(pEntity->GetClass()->GetName());
	CryFixedStringT<64> lookupHelper(className.c_str());

	const STacticalInformation* pInfo = NULL;

	// First try archetype look up
	if (IEntityArchetype* pArchetype = pEntity->GetArchetype()) 
	{
		CryFixedStringT<128> archetypeName(pArchetype->GetName());

		pInfo = GetByClass(archetypeName);

		// If fails, then try AIObject specific lookup (Currently allows HumanGrunt class to be separated to Marines, Civilians, and CrynetOps)
		if(!pInfo)
		{
			if(IAIObject* pAIObject = pEntity->GetAI())
			{
				// string changes for HumanGrunt AIObject lookup
				if (className.compare("HumanGrunt") == 0) // Default is CrynetOps
				{
					if (archetypeName.find("Crysis2_humans.Marines") == 0) // Marines
					{
						lookupHelper.Format("%s_%s", className.c_str(), "Marines");
					}
					else if (archetypeName.find("Crysis2_humans.Civilian") == 0) // Civilian
					{
						lookupHelper.Format("%s_%s", className.c_str(), "Civilian");
					}
				}

				pInfo = GetByClass(lookupHelper.c_str());
			}
		}
	}

	// if entity is a vehicle, use its modification as part of the lookup
	if (!pInfo)
	{
		if(IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(entityId))
		{
			const char* mod =	pVehicle->GetModification();
			if(mod != NULL && mod[0])
			{
				lookupHelper.Format("%s_%s", className.c_str(), mod);

				pInfo = GetByClass(lookupHelper.c_str());
			}
		}
	}

	// Special lookups failed, now do it by class
	if (!pInfo)
	{
		pInfo = GetByClass(className.c_str());
	}

	return pInfo;
}



const STacticalInformation* CHUDTacticalInformations::GetByClass(const char* className) const
{
	if(className && className[0])
	{
		uint32 id = CryStringUtils::CalculateHash(className);
		return GetByID(id);
	}
	return NULL;
}



const STacticalInformation* CHUDTacticalInformations::GetByID(uint32 id) const
{
	TInfoMap::const_iterator it = m_levelInformations.find(id);
	if (it != m_levelInformations.end())
	{
		const STacticalInformation& info = (*it).second;
		return &(info);
	}

	it = m_informations.find(id);
	if (it != m_informations.end())
	{
		const STacticalInformation& info = (*it).second;
		return &(info);
	}
	return NULL;
}



void CHUDTacticalInformations::RegisterWeaponIconType(ETacticalInformationIconType type, const char* weaponName)
{
	m_weapons.insert(std::make_pair(CryStringUtils::CalculateHash(weaponName), type));
}



ETacticalInformationIconType CHUDTacticalInformations::GetWeaponIconType(const char* weaponName) const
{
	TWeaponTypeMap::const_iterator it = m_weapons.find(CryStringUtils::CalculateHash(weaponName));
	if (it != m_weapons.end())
	{
		return (*it).second; // This should be the specific weapon icon
	}
	return eIconType_Weapons; // this is the generic one
}


//////////////////////////////////////////////////////////////////////////
