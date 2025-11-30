#include "StdAfx.h"

#include "FrontEnd/DatabaseManager.h"

#include <GameXmlParamReader.h>


//////////////////////////////////////////////////////////////////////////


const SDatabaseEntry* SDatabaseEntry::GetChild(const char* id) const
{
	const SDatabaseEntry* result = NULL;
	const size_t numChildren = m_children.size();
	for(size_t i=0; i<numChildren; ++i)
	{
		const SDatabaseEntry& entry = m_children[i];
		if(!entry.m_id.compareNoCase(id))
		{
			result = &entry;
			break;
		}
		result = entry.GetChild(id);
		if(result)
		{
			break;
		}
	}
	return result;
}


//////////////////////////////////////////////////////////////////////////



CDatabaseManager::CDatabaseManager()
{
}



CDatabaseManager::~CDatabaseManager()
{

}



void CDatabaseManager::Init()
{
	XmlNodeRef xml = GetISystem()->LoadXmlFromFile("scripts/frontend/databasecontent.xml");
	if(!xml)
		return;

	ReadEntry(xml, m_database);
}



bool CDatabaseManager::ReadEntry(const XmlNodeRef& xml, SDatabaseEntry& entry)
{
	if(xml)
	{
		CGameXmlParamReader xmlReader(xml);

		if(xml->haveAttr("type"))
		{
			const char* type = xml->getAttr("type");
			entry.m_type = GetTypeFromString(type);
		}

		if(xml->haveAttr("id"))
		{
			entry.m_id = xml->getAttr("id");
		}

		if(xml->haveAttr("dontCountTowardAchievement"))
		{
			xml->getAttr("dontCountTowardAchievement", entry.m_dontCountTowardAchievement);
		}

		if(xml->haveAttr("encryptionLvl"))
		{
			xml->getAttr("encryptionLvl", entry.m_iEncryptionLevel);
		}

		const int num = xmlReader.GetUnfilteredChildCount();
		for(int i=0; i<num; ++i)
		{
			XmlNodeRef childXML = xmlReader.GetFilteredChildAt(i);

			if(!stricmp(childXML->getTag(), "content"))
			{
				if(childXML->haveAttr("header"))
				{
					entry.m_header = childXML->getAttr("header");
				}
				if(childXML->haveAttr("body"))
				{
					entry.m_body = childXML->getAttr("body");
				}
				if(childXML->haveAttr("from"))
				{
					entry.m_from = childXML->getAttr("from");
				}
				if(childXML->haveAttr("data"))
				{
					entry.m_data = childXML->getAttr("data");
				}
				if(childXML->haveAttr("resource"))
				{
					entry.m_resource = childXML->getAttr("resource");
				}
			}
			else
			{
				SDatabaseEntry childEntry;
				if(ReadEntry(childXML, childEntry))
				{
					childEntry.m_parentId = entry.m_id;
					stl::push_back_unique(entry.m_children, childEntry);
				}
			}
		}
		return true;
	}
	return false;
}



EDatabaseContentType CDatabaseManager::GetTypeFromString(const char* typeString)
{
	if(!stricmp(typeString, "group_characters"))
	{
		return eDBCT_GroupCharacters;
	}
	else if(!stricmp(typeString, "group_weapons"))
	{
		return eDBCT_GroupWeapons;
	}
	else if(!stricmp(typeString, "group_objects"))
	{
		return eDBCT_GroupObjects;
	}
	else if(!stricmp(typeString, "group_audio"))
	{
		return eDBCT_GroupAudio;
	}
	else if(!stricmp(typeString, "group_emails"))
	{
		return eDBCT_GroupEmails;
	}
	else if(!stricmp(typeString, "group"))
	{
		return eDBCT_Group;
	}
	else if(!stricmp(typeString, "character"))
	{
		return eDBCT_Character;
	}
	else if(!stricmp(typeString, "weapon"))
	{
		return eDBCT_Weapon;
	}
	else if(!stricmp(typeString, "object"))
	{
		return eDBCT_Object;
	}
	else if(!stricmp(typeString, "audio"))
	{
		return eDBCT_Audio;
	}
	else if(!stricmp(typeString, "message"))
	{
		return eDBCT_Email;
	}
	else if(!stricmp(typeString, "image"))
	{
		return eDBCT_Image;
	}
	else
	{
		return eDBCT_NumDatabaseContentTypes;
	}
}



EMapPersistantStats CDatabaseManager::GetMapStatFromType(const EDatabaseContentType type)
{
	switch (type)
	{
	case eDBCT_Email:
	case eDBCT_Audio:
	case eDBCT_Image:
	case eDBCT_Group:
		return EMPS_SPEmailByName;
	case eDBCT_Character:
	case eDBCT_Object:
		return EMPS_SPInterestVideoByName;
	case eDBCT_Weapon:
		return EMPS_SPWeaponByName;
	default:
		return EMPS_Invalid;
	}
}



void CDatabaseManager::Clear()
{

}



void CDatabaseManager::Lock(const char* entry)
{
#if !defined(_RELEASE)
	if(entry && entry[0])
	{
		ChangeUnlock(eDatabaseStatValueFlag_None, entry);
	}
	else
	{
		ChangeUnlockAll(eDatabaseStatValueFlag_None, m_database);
	}
#endif
}



void CDatabaseManager::Unlock(const char* entry)
{
#if !defined(_RELEASE)
	if(entry && entry[0])
	{
		ChangeUnlock(eDatabaseStatValueFlag_Available | eDatabaseStatValueFlag_Decrypted, entry);
	}
	else
	{
		ChangeUnlockAll(eDatabaseStatValueFlag_Available | eDatabaseStatValueFlag_Decrypted, m_database);
	}
#endif
}



void CDatabaseManager::UnlockNoDecrypt(const char* entry)
{
#if !defined(_RELEASE)
	if(entry && entry[0])
	{
		ChangeUnlock(eDatabaseStatValueFlag_Available, entry);
	}
	else
	{
		ChangeUnlockAll(eDatabaseStatValueFlag_Available, m_database);
	}
#endif
}



void CDatabaseManager::ChangeUnlock(const int val, const char* entry)
{
	CPersistantStats* pStats = g_pGame->GetPersistantStats();
	assert(pStats);
	assert(entry && entry[0]);

	const SDatabaseEntry* pEntry = m_database.GetChild(entry);
	while(pEntry && !pEntry->m_id.empty())
	{
		EMapPersistantStats mapStat = GetMapStatFromType(pEntry->m_type);
		if(mapStat!=EMPS_Invalid)
		{
			pStats->SetMapStat(mapStat, pEntry->m_id.c_str(), val);
		}
		//only if unlocking, we want to unlock parent ids as well
		pEntry = (val==eDatabaseStatValueFlag_None) ? NULL : m_database.GetChild(pEntry->m_parentId.c_str());
	}
}



#if !defined(_RELEASE)
void CDatabaseManager::ChangeUnlockAll(const int val, const SDatabaseEntry& parent)
{
	CPersistantStats* pStats = g_pGame->GetPersistantStats();
	assert(pStats);

	const size_t numEntries = parent.m_children.size();
	for(size_t i=0; i<numEntries; ++i)
	{
		const SDatabaseEntry& child = parent.m_children[i];
		if(!child.m_id.empty())
		{
			EMapPersistantStats mapStat = GetMapStatFromType(child.m_type);
			if(mapStat!=EMPS_Invalid)
			{
				pStats->SetMapStat(mapStat, child.m_id.c_str(), val);
			}
		}
		ChangeUnlockAll(val, child);
	}
}
#endif



const SDatabaseEntry* CDatabaseManager::Get(const EDatabaseContentType type)
{
	const int num = m_database.m_children.size();
	for(int i=0; i<num; ++i)
	{
		if(m_database.m_children[i].m_type == type)
		{
			return (&(m_database.m_children[i]));
		}
	}
	return NULL;
}



const SDatabaseEntry* CDatabaseManager::Get(const char* id)
{
	return m_database.GetChild(id);
}



int CDatabaseManager::Num(const EDatabaseContentType type, const EDatabaseContentType subtype)
{
	int numout = 0;
	const int num = m_database.m_children.size();
	for(int i=0; i<num; ++i)
	{
		if(m_database.m_children[i].m_type == type)
		{
			NumEntries(m_database.m_children[i], subtype, numout);
		}
	}
	return numout;
}



int CDatabaseManager::NumUnlocked(const EDatabaseContentType type, const EDatabaseContentType subtype)
{
	int numout = 0;
	const int num = m_database.m_children.size();
	for(int i=0; i<num; ++i)
	{
		if(m_database.m_children[i].m_type == type)
		{
			NumEntries(m_database.m_children[i], subtype, numout, true);
		}
	}
	return numout;
}



void CDatabaseManager::NumEntries(const SDatabaseEntry &entry, const EDatabaseContentType subtype, int& outNum, bool onlyCountUnlocked /*= false*/)
{
	//we only want to count those types when counting unlocked items
	if(entry.m_type==subtype && entry.m_dontCountTowardAchievement==false)
	{
		if(onlyCountUnlocked)
		{
			CPersistantStats* pStats = g_pGame->GetPersistantStats();
			assert(pStats);
			
			EMapPersistantStats mapStat = GetMapStatFromType(entry.m_type);
			if(mapStat!=EMPS_Invalid)
			{
				int iDatabaseStatValueFlags = pStats->GetStat(entry.m_id.c_str(), mapStat);
				if(iDatabaseStatValueFlags & eDatabaseStatValueFlag_Available)
				{
					++outNum;
				}
			}
		}
		else
		{
			++outNum;
		}
	}
	const size_t numEntries = entry.m_children.size();
	for(size_t i=0; i<numEntries; ++i)
	{
		const SDatabaseEntry& child = entry.m_children[i];
		NumEntries(child, subtype, outNum, onlyCountUnlocked);
	}
}



void CDatabaseManager::OnGiveAchievement(ECrysis3Achievement achievement)
{
	if(achievement == eC3A_SPFeature_Collector)
	{
		ChangeUnlock(eDatabaseStatValueFlag_Available, "email_easter_full_database_unlock_01");
	}
}


//////////////////////////////////////////////////////////////////////////