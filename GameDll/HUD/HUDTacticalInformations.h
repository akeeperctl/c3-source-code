#ifndef __HUDTACTICALINFORMATIONS_H__
#define __HUDTACTICALINFORMATIONS_H__

//////////////////////////////////////////////////////////////////////////

#include "HUD/HUDTypes.h"

//////////////////////////////////////////////////////////////////////////

#define TACTICAL_INFO_XML_FILE			"Libs/UI/TacticalInfo.xml"

struct STacticalInformation
{
	STacticalInformation(const char* primary, const char* secondary, const char* tertiary, ETacticalInformationIconType icon, const char* videopath, const char* database) : m_primary(primary), m_secondary(secondary), m_tertiary(tertiary), m_icon(icon), m_videoPath(""), m_database("")
	{
		if(videopath!=NULL)
		{
			m_videoPath = videopath;
		}
		if(database)
		{
			m_database = database;
		}
	}

	CryFixedStringT<64> m_primary;
	CryFixedStringT<64> m_secondary;
	CryFixedStringT<64> m_tertiary;
	ETacticalInformationIconType m_icon;
	CryFixedStringT<128> m_videoPath;
	CryFixedStringT<128> m_database;
};


class CHUDTacticalInformations
{

public:

	typedef std::map<uint32, STacticalInformation> TInfoMap;
	typedef std::map<uint32, ETacticalInformationIconType> TWeaponTypeMap;

#ifndef _RELEASE
	typedef std::vector<string> TWarnings;
#endif //_RELEASE

	CHUDTacticalInformations();
	virtual ~CHUDTacticalInformations();

	void Reset();
	void OnUnloadLevel();
	void Init(const char* path);

	void Add(const char* className, const char* primary, const char* secondary, const char* tertiary, const char* icon = NULL, const char* videopath = NULL, const char* database = NULL);

	const STacticalInformation* Get(const char* overrideClassName, const EntityId entityId, const bool logWarning);
	const STacticalInformation* GetByEntityID(const EntityId entityId) const;
	const STacticalInformation* GetByClass(const char* className) const;
	const STacticalInformation* GetByID(const uint32 id) const;

private:

	void RegisterWeaponIconType(ETacticalInformationIconType type, const char* weaponName);
	ETacticalInformationIconType GetWeaponIconType(const char* weaponName) const;

	TInfoMap m_informations;
	TInfoMap m_levelInformations;
	TWeaponTypeMap m_weapons;

#ifndef _RELEASE
	TWarnings m_warnings;
#endif //_RELEASE
};


//////////////////////////////////////////////////////////////////////////


#endif //__HUDTACTICALINFORMATIONS_H__

