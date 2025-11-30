#ifndef __MINIGAMEFRAMEWORK_TYPES_H__
#define __MINIGAMEFRAMEWORK_TYPES_H__

//////////////////////////////////////////////////////////////////////////

enum EMinigameEvent
{
	eMinigameEvent_Won = 0,
	eMinigameEvent_Lost,
};

struct IMinigameEventListener
{
	virtual ~IMinigameEventListener() {};
	virtual void OnMinigameEvent(const EMinigameEvent event) = 0;
};

enum EMinigameState
{
	eMinigameState_None = 0,
	eMinigameState_Loading,
	eMinigameState_Playing,
	eMinigameState_Won,
	eMinigameState_Lost,
};

enum EMinigamePauseReason
{
	eMinigamePauseReason_None					= 0,
	eMinigamePauseReason_InGameMenu		= BIT(0),
	eMinigamePauseReason_InSystemMenu	= BIT(1),
};

typedef CryFixedStringT<16> TMinigameNameStr;

#define MINIGAME_PROGRESSIVE_IDSTR_SIZE 32
typedef CryFixedStringT<MINIGAME_PROGRESSIVE_IDSTR_SIZE> TMinigameProgressiveIdStr;

struct SSingleProgressiveSettingData
{
	SSingleProgressiveSettingData()
		: m_value(0.0f)
		, m_bValueSet(false)
	{
	}

	float m_value;
	bool	m_bValueSet;
};

typedef std::vector<SSingleProgressiveSettingData> TProgressiveSettingsData;

struct SProgressiveSettingsSnapshot
{
	void Resize(const int iNumSettings)
	{
		m_baseSettings.resize(iNumSettings);
		m_addModifiers.resize(iNumSettings);
		m_multModifiers.resize(iNumSettings);
	}

	TProgressiveSettingsData m_baseSettings;
	TProgressiveSettingsData m_addModifiers;
	TProgressiveSettingsData m_multModifiers;
};

struct SProgressiveSettingsEntry
{
	SProgressiveSettingsEntry()
		: m_keyName("")
		, m_fTime(0.0f)
	{
	}

	SProgressiveSettingsSnapshot m_settings;
	CryFixedStringT<16> m_keyName;
	float m_fTime;
};

typedef std::vector<SProgressiveSettingsEntry> TProgressiveSettingEntries;

class CProgressiveSettingsCollectionEntry
{
public:
	CProgressiveSettingsCollectionEntry()
	: m_pCurProgressiveSettingsSnapshot(NULL)
	, m_pBaseSettings(NULL)
	, m_fCurTime(0.0f)
	, m_fInterpolationStartTime(0.0f)
	, m_iNumSettings(0)
	, m_bActive(false)
	, m_bInterpolateToNextEntry(false)
	, m_bLoopTimeEntries(false)
	{
	}

	virtual ~CProgressiveSettingsCollectionEntry() {}

	virtual void Init(const XmlNodeRef& nodeRef, const SProgressiveSettingsSnapshot& baseSettings, const int iNumSettings);
	virtual void CopyFrom(const CProgressiveSettingsCollectionEntry& source);
	void Update(const float fUpdateTime);
	bool AssignCurrentEntryBaseSettings();
	bool AssignBaseSettings();
	bool SetEntry(const char* szKey);
	bool SetEntry(const int iIndex);
	bool Reset();
	void SetActive(const bool bActive);
	ILINE bool IsActive() const { return m_bActive; }
	void InterpolateTo(const SProgressiveSettingsSnapshot& sourceSettings, const SProgressiveSettingsSnapshot& targetSettings, const float fInterpolationFactor, TProgressiveSettingsData& finalSettings);

	TProgressiveSettingsData									m_finalSettingsData;
	TProgressiveSettingEntries								m_settingsEntries;
	const SProgressiveSettingsSnapshot*				m_pCurProgressiveSettingsSnapshot;
	const SProgressiveSettingsSnapshot*				m_pBaseSettings;
	float																			m_fCurTime;
	float																			m_fInterpolationStartTime;
	int																				m_iNumSettings;
	bool																			m_bActive;
	bool																			m_bInterpolateToNextEntry;
	bool																			m_bLoopTimeEntries;
};

typedef std::map<TMinigameProgressiveIdStr, CProgressiveSettingsCollectionEntry*> TProgressiveSettingsCollectionData;

class CProgressiveSettingsCollection
{
public:
	CProgressiveSettingsCollection(const int iNumSettings)
	: m_iNumSettings(iNumSettings)
	, m_bUpdateEnabled(true)
	{
		m_baseSettings.Resize(iNumSettings);
	}

	virtual ~CProgressiveSettingsCollection();

	virtual bool InitFromXML(const XmlNodeRef& nodeRef);
	void ReadSettingsSnapshot(const XmlNodeRef& nodeRef, SProgressiveSettingsSnapshot& settingsSnapshot);
	virtual void ReadSettingsVariables(const XmlNodeRef& nodeRef, TProgressiveSettingsData& settings) = 0;
	virtual CProgressiveSettingsCollectionEntry* CreateCollectionEntry();
	bool SetEntryCollection(const char* szId, const bool bActive);
	const CProgressiveSettingsCollectionEntry* GetEntryCollectionById(const char* szId) const;
	CProgressiveSettingsCollectionEntry* GetEntryCollectionById(const char* szId);
	const char* GetEntryCollectionIdFromIndex(const int iIndex) const;
	CProgressiveSettingsCollectionEntry* AddEntryCollectionFromTemplate(const char* szTemplateId, const char* szId);
	void ClearDataEntries();
	void ClearDataTemplateEntries();
	const CProgressiveSettingsCollectionEntry* GetEntryCollectionTemplateById(const char* szId) const;
	void Update(const float fUpdateTime);
	ILINE void EnableUpdate(const bool bEnable) { m_bUpdateEnabled = bEnable; }
	ILINE bool IsUpdateEnabled() const { return m_bUpdateEnabled; }
	void Reset();

	TProgressiveSettingsCollectionData	m_data;
	TProgressiveSettingsCollectionData	m_dataTemplates;
	SProgressiveSettingsSnapshot				m_baseSettings;
	int																	m_iNumSettings;
	bool																m_bUpdateEnabled;
};

class CMinigameSettings
{
public:
	virtual ~CMinigameSettings();

	virtual void Update(const float fUpdateTime);
	virtual bool ReadSettings(const XmlNodeRef& nodeRef);
	virtual void Reset();

	bool InitFromXML(const char* szPath);

	const CProgressiveSettingsCollectionEntry* GetCurrentMainProgressiveCollectionEntry() const;
	const TProgressiveSettingsData* GetCurrentMainProgressiveSettings() const;
	bool HasMainProgressiveSettings(const char* szId);
	bool SetMainProgressiveSettings(const char* szId);
	bool SetMainProgressiveSettingsByIndex(const int iIndex);
	const char* GetMainProgressiveSettingsId() const { return m_currentMainSettingsId.c_str(); }
	void EnableMainProgressiveSettingsUpdate(const bool bEnable);
	bool SetMainProgressiveSettingsToEntry(const char* szEntry);

protected:
	CMinigameSettings()
	: m_pMainProgressiveSettings(NULL)
	, m_currentMainSettingsId("")
	{
	}

	virtual bool CreateMainProgressiveSettings() = 0;
	virtual bool ReadGeneralSettings(const XmlNodeRef& nodeRef) = 0;

	CProgressiveSettingsCollection* m_pMainProgressiveSettings;
	TMinigameProgressiveIdStr				m_currentMainSettingsId;
};

//////////////////////////////////////////////////////////////////////////

#endif // __MINIGAMEFRAMEWORK_TYPES_H__
