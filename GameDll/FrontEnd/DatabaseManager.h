#ifndef __DATABASEMANAGER_H__
#define __DATABASEMANAGER_H__

//////////////////////////////////////////////////////////////////////////

#include "FrontEnd/FlashFrontEndTypes.h"
#include "PersistantStats.h"

//////////////////////////////////////////////////////////////////////////


typedef CryFixedStringT<64> TDatabaseString;
typedef CryFixedStringT<256> TDatabaseImagePath;

struct SDatabaseEntry;

typedef std::vector<SDatabaseEntry> TDatabaseArray;

struct SDatabaseEntry
{
	SDatabaseEntry()
	: m_type(eDBCT_NumDatabaseContentTypes)
	, m_id("")
	, m_parentId("")
	, m_header("")
	, m_body("")
	, m_from("")
	, m_data("")
	, m_resource("")
	, m_iEncryptionLevel(0)
	, m_dontCountTowardAchievement(false)
	{
	}

	EDatabaseContentType	m_type;
	TDatabaseString			m_id;
	TDatabaseString			m_header;
	TDatabaseString			m_body;
	TDatabaseString			m_from;
	TDatabaseString			m_data;
	TDatabaseImagePath	m_resource;

	TDatabaseString			m_parentId;

	TDatabaseArray			m_children;

	int									m_iEncryptionLevel;
	bool								m_dontCountTowardAchievement;

	bool operator == ( const SDatabaseEntry& other ) const { return !other.m_id.compare(m_id) && other.m_type == m_type; }

	const SDatabaseEntry* GetChild(const char* id) const;
};

class CDatabaseManager
{
public:

	CDatabaseManager();
	virtual ~CDatabaseManager();

	void Init();
	void Clear();

	const SDatabaseEntry* Get(const EDatabaseContentType type);
	const SDatabaseEntry* Get(const char* id);
	int										Num(const EDatabaseContentType type, const EDatabaseContentType subtype);
	int										NumUnlocked(const EDatabaseContentType type, const EDatabaseContentType subtype);
	void									Lock(const char* entry = NULL);
	void									Unlock(const char* entry = NULL);
	void									UnlockNoDecrypt(const char* entry = NULL);
	void									OnGiveAchievement(ECrysis3Achievement achievement);

	EMapPersistantStats		GetMapStatFromType(const EDatabaseContentType type);

	void ChangeUnlock(const int val, const char* entry);

private:

	bool ReadEntry(const XmlNodeRef &xml, SDatabaseEntry &entry);
	EDatabaseContentType GetTypeFromString(const char* typeString);

	void NumEntries(const SDatabaseEntry &entry, const EDatabaseContentType subtype, int& outNum, bool onlyCountUnlocked = false);

#if !defined(_RELEASE)
	void ChangeUnlockAll(const int val, const SDatabaseEntry& parent);
#endif

	SDatabaseEntry	m_database;
};


//////////////////////////////////////////////////////////////////////////

#endif
