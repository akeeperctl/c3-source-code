#include "StdAfx.h"

#include "FrontEnd/MinigameFramework/MinigameFrameworkTypes.h"

//////////////////////////////////////////////////////////////////////////

void CProgressiveSettingsCollectionEntry::Init(const XmlNodeRef& nodeRef, const SProgressiveSettingsSnapshot& baseSettings, const int iNumSettings)
{
	m_pBaseSettings = &baseSettings;
	m_iNumSettings = iNumSettings;
	m_finalSettingsData.resize(iNumSettings);
}

void CProgressiveSettingsCollectionEntry::CopyFrom(const CProgressiveSettingsCollectionEntry& source)
{
	m_bInterpolateToNextEntry = source.m_bInterpolateToNextEntry;
	m_bLoopTimeEntries = source.m_bLoopTimeEntries;
	m_settingsEntries = source.m_settingsEntries;
	m_iNumSettings = source.m_iNumSettings;
	m_finalSettingsData = source.m_finalSettingsData;

	const size_t numEntries = source.m_settingsEntries.size();
	CRY_ASSERT(numEntries > 0);
	if (numEntries > 0)
	{
		m_pCurProgressiveSettingsSnapshot = &m_settingsEntries[0].m_settings;
	}

	m_pBaseSettings = source.m_pBaseSettings; // Pointer is copied on purpose since its shared
}

void CProgressiveSettingsCollectionEntry::Update(const float fUpdateTime)
{
	CRY_ASSERT(m_pBaseSettings != NULL);
	CRY_ASSERT(m_pCurProgressiveSettingsSnapshot != NULL);
	if (m_pCurProgressiveSettingsSnapshot)
	{
		const float fCurUpdateTime = m_fCurTime + fUpdateTime;
		m_fCurTime = fCurUpdateTime;

		// Determine if changing settings to a different time entry
		SProgressiveSettingsEntry* pMatchingEntry = NULL;
		SProgressiveSettingsSnapshot* pMatchingSnapshot = NULL;
		float fMatchingTime = -1.0f;
		const int iNumSettingEntries = m_settingsEntries.size();
		bool bAtLastTimeEntry = true;
		int iMatchingIndex = -1;
		for (int i = (iNumSettingEntries - 1); i >= 0 ; i--)
		{
			SProgressiveSettingsEntry& currentSettingsEntry = m_settingsEntries[i];
			if (currentSettingsEntry.m_keyName.empty()) // Only time entries should be checked
			{
				const float fCurrentSettingsEntryTime = currentSettingsEntry.m_fTime;
				if (fCurUpdateTime >= fCurrentSettingsEntryTime)
				{
					if (fCurrentSettingsEntryTime > fMatchingTime) // Take largest
					{
						pMatchingEntry = &currentSettingsEntry;
						pMatchingSnapshot = &currentSettingsEntry.m_settings;
						iMatchingIndex = i;
						fMatchingTime = fCurrentSettingsEntryTime;
					}
				}
				else // Found one which haven't passed in time yet
				{
					bAtLastTimeEntry = false;
				}
			}
		}

		CRY_ASSERT(pMatchingSnapshot != NULL);
		if (pMatchingSnapshot)
		{
			if (pMatchingSnapshot != m_pCurProgressiveSettingsSnapshot)
			{
				if (bAtLastTimeEntry && m_bLoopTimeEntries)
				{
					// Reset timers
					m_fCurTime = 0.0f;
					m_fInterpolationStartTime = 0.0f;

					// Assign first snapshot as current
					const SProgressiveSettingsSnapshot& settingsSnapshot = m_settingsEntries[0].m_settings;
					m_pCurProgressiveSettingsSnapshot = &settingsSnapshot;
				}
				else
				{
					m_pCurProgressiveSettingsSnapshot = pMatchingSnapshot;

					// Switching entries so reset interpolation time
					m_fInterpolationStartTime = fCurUpdateTime;
				}

				AssignCurrentEntryBaseSettings();
			}
			else // Not switching to next entry, so check if need to update from interpolation
			{
				if (m_bInterpolateToNextEntry)
				{
					// Get next time entry
					const SProgressiveSettingsEntry* pNextTimeEntry = NULL;
					for (int i = iMatchingIndex + 1; i < iNumSettingEntries; i++)
					{
						const SProgressiveSettingsEntry& currentSettingsEntry = m_settingsEntries[i];
						if (currentSettingsEntry.m_keyName.empty())
						{
							pNextTimeEntry = &currentSettingsEntry;
							break;
						}
					}

					if (pNextTimeEntry != NULL) // Possible don't have one if at last entry
					{
						const float fTimeToNextInterval = pNextTimeEntry->m_fTime - pMatchingEntry->m_fTime;
						float fTimeFactor = 0.0f;
						if (fTimeToNextInterval > 0.0f) // Prevent divide by 0
						{
							const float fInterpolationTimeElapsed = fCurUpdateTime - m_fInterpolationStartTime;
							fTimeFactor = CLAMP(fInterpolationTimeElapsed / fTimeToNextInterval, 0.0f, 1.0f);
						}

						// Only using 
						CRY_ASSERT(pMatchingSnapshot);
						InterpolateTo(*pMatchingSnapshot, pNextTimeEntry->m_settings, fTimeFactor, m_finalSettingsData);
					}
				}
			}
		}

		// Set add and mult modifiers
		const TProgressiveSettingsData& baseAddModifiers = m_pBaseSettings->m_addModifiers;
		const TProgressiveSettingsData& baseMultModifiers = m_pBaseSettings->m_multModifiers;

		const TProgressiveSettingsData& levelSpecificAddModifiers = m_pCurProgressiveSettingsSnapshot->m_addModifiers;
		const TProgressiveSettingsData& levelSpecificMultModifiers = m_pCurProgressiveSettingsSnapshot->m_multModifiers;

		for (int i = 0; i < m_iNumSettings; i++)
		{
			float& finalValue = m_finalSettingsData[i].m_value;

			// Level specific values override base settings if set
			// Base add and mult modifiers may not be set at all

			// Set add modifier
			const SSingleProgressiveSettingData& levelSpecificAddModifier = levelSpecificAddModifiers[i];
			if (levelSpecificAddModifier.m_bValueSet)
			{
				finalValue += levelSpecificAddModifier.m_value;
			}
			else
			{
				const SSingleProgressiveSettingData& baseAddModifier = baseAddModifiers[i];
				if (baseAddModifier.m_bValueSet)
				{
					finalValue += baseAddModifier.m_value;
				}
			}

			// Set mult modifier
			const SSingleProgressiveSettingData& levelSpecificMultModifier = levelSpecificMultModifiers[i];
			if (levelSpecificMultModifier.m_bValueSet)
			{
				finalValue *= levelSpecificAddModifier.m_value;
			}
			else
			{
				const SSingleProgressiveSettingData& baseMultModifier = baseMultModifiers[i];
				if (baseMultModifier.m_bValueSet)
				{
					finalValue *= baseMultModifier.m_value;
				}
			}
		}
	}
}

bool CProgressiveSettingsCollectionEntry::AssignCurrentEntryBaseSettings()
{
	CRY_ASSERT(m_pCurProgressiveSettingsSnapshot != NULL);
	if (m_pCurProgressiveSettingsSnapshot != NULL)
	{
		const TProgressiveSettingsData& currentEntryBaseSettings = m_pCurProgressiveSettingsSnapshot->m_baseSettings;

		for (int i = 0; i < m_iNumSettings; i++)
		{
			float& finalValue = m_finalSettingsData[i].m_value;

			// Level specific values override base settings if set
			const SSingleProgressiveSettingData& currentEntryBaseSetting = currentEntryBaseSettings[i];
			if (currentEntryBaseSetting.m_bValueSet)
			{
				finalValue = currentEntryBaseSetting.m_value;
			}
		}

		return true;
	}

	return false;
}

bool CProgressiveSettingsCollectionEntry::AssignBaseSettings()
{
	// Assign base settings
	CRY_ASSERT(m_pBaseSettings != NULL);
	if (m_pBaseSettings != NULL)
	{
		const TProgressiveSettingsData& baseBaseSettings = m_pBaseSettings->m_baseSettings;

		for (int i = 0; i < m_iNumSettings; i++)
		{
			float& finalValue = m_finalSettingsData[i].m_value;

			const SSingleProgressiveSettingData& baseBaseSetting = baseBaseSettings[i];
			finalValue = baseBaseSetting.m_value;
		}

		return true;
	}

	return false;
}

bool CProgressiveSettingsCollectionEntry::SetEntry(const char* szKey)
{
	const bool bValid = szKey != NULL && szKey[0] != '\0';
	CRY_ASSERT(bValid);
	if (bValid)
	{
		int iFoundIndex = -1;

		const int iNumSettingEntries = m_settingsEntries.size();
		for (int i = (iNumSettingEntries - 1); i >= 0 ; i--)
		{
			const SProgressiveSettingsEntry& currentSettingsEntry = m_settingsEntries[i];
			const char* szCurrentKeyName = currentSettingsEntry.m_keyName.c_str();
			if (strcmpi(szCurrentKeyName, szKey) == 0) // Only non time entries should be checked
			{
				iFoundIndex = i;
				break;
			}
		}

		if (iFoundIndex != -1)
		{
			return SetEntry(iFoundIndex);
		}
	}

	return false;
}

bool CProgressiveSettingsCollectionEntry::SetEntry(const int iIndex)
{
	const SProgressiveSettingsSnapshot* pMatchingSnapshot = NULL;
	const int iNumSettingEntries = (int)m_settingsEntries.size();
	CRY_ASSERT(iIndex >= 0 && iIndex < iNumSettingEntries);
	if (iIndex >= 0 && iIndex < iNumSettingEntries)
	{
		const SProgressiveSettingsEntry& settingsEntry = m_settingsEntries[iIndex];
		m_pCurProgressiveSettingsSnapshot = &settingsEntry.m_settings;
		AssignCurrentEntryBaseSettings();
		return true;
	}

	return false;
}

bool CProgressiveSettingsCollectionEntry::Reset()
{
	m_fCurTime = 0.0f;

	bool bResult = AssignBaseSettings(); // First time force all settings to ProgressiveBaseSettings
	CRY_ASSERT(bResult);
	if (bResult)
	{
		CRY_ASSERT(m_settingsEntries.size() > 0);
		const SProgressiveSettingsSnapshot& settingsSnapshot = m_settingsEntries[0].m_settings;
		m_pCurProgressiveSettingsSnapshot = &settingsSnapshot;
		AssignCurrentEntryBaseSettings();

		return true;
	}

	return false;
}

void CProgressiveSettingsCollectionEntry::InterpolateTo(const SProgressiveSettingsSnapshot& sourceSettings, const SProgressiveSettingsSnapshot& targetSettings, const float fInterpolationFactor, TProgressiveSettingsData& finalSettings)
{
	// For now, only interpolating base values

	const TProgressiveSettingsData& sourceBaseSettings = sourceSettings.m_baseSettings;
	const TProgressiveSettingsData& targetBaseSettings = targetSettings.m_baseSettings;
	const size_t numSettings = finalSettings.size();
	CRY_ASSERT(numSettings == targetBaseSettings.size() && numSettings == sourceBaseSettings.size());

	for (size_t i = 0; i < numSettings; i++)
	{
		const SSingleProgressiveSettingData& singleSourceSetting = sourceBaseSettings[i];
		const SSingleProgressiveSettingData& singleTargetSetting = targetBaseSettings[i];

		if (singleTargetSetting.m_bValueSet)
		{
			const float fInterpolatedValue = LERP(singleSourceSetting.m_value, singleTargetSetting.m_value, fInterpolationFactor);
			finalSettings[i].m_value = fInterpolatedValue;
		}
	}
}

void CProgressiveSettingsCollectionEntry::SetActive(const bool bActive)
{
	m_bActive = bActive;

	if (bActive)
	{
		Reset();
	}
}
//////////////////////////////////////////////////////////////////////////

CProgressiveSettingsCollection::~CProgressiveSettingsCollection()
{
	ClearDataEntries();
	ClearDataTemplateEntries();
}

bool CProgressiveSettingsCollection::InitFromXML(const XmlNodeRef& nodeRef)
{
	if (nodeRef)
	{
		const XmlNodeRef& baseSettingsNode = nodeRef->findChild("ProgressiveBaseSettings");
		if (baseSettingsNode)
		{
			ReadSettingsSnapshot(baseSettingsNode, m_baseSettings);
		}
		else
		{
			GameWarning("CProgressiveSettingsCollection::InitFromXML: Failed finding: ProgressiveBaseSettings");
			return false;
		}

		m_data.clear();

		const XmlNodeRef& progressiveEntryCollectionsNode = nodeRef->findChild("ProgressiveEntryCollections");
		if (progressiveEntryCollectionsNode)
		{
			int iLoadEntriesAsTemplates = 0;
			progressiveEntryCollectionsNode->getAttr("LoadEntriesAsTemplates", iLoadEntriesAsTemplates);

			const int iEntryCollectionsCount = progressiveEntryCollectionsNode->getChildCount();
			for (int i = 0; i < iEntryCollectionsCount; i++)
			{
				const XmlNodeRef progressiveNode = progressiveEntryCollectionsNode->getChild(i);
				TMinigameProgressiveIdStr id;
				id = progressiveNode->getAttr("Id");
				if (id.length() > 0)
				{
					int iInterpolateToNextEntry = 0;
					int iLoopTimeEntries = 0;
					progressiveNode->getAttr("InterpolateToNextEntry", iInterpolateToNextEntry);
					progressiveNode->getAttr("LoopTimeEntries", iLoopTimeEntries);

					TProgressiveSettingsCollectionData::iterator iter = m_data.find(id);
					if (iter == m_data.end())
					{
						CProgressiveSettingsCollectionEntry* pSettings = CreateCollectionEntry();
						pSettings->Init(progressiveNode, m_baseSettings, m_iNumSettings);
						pSettings->m_bInterpolateToNextEntry = iInterpolateToNextEntry == 1;
						pSettings->m_bLoopTimeEntries = iLoopTimeEntries == 1;

						TProgressiveSettingEntries& settingEntries = pSettings->m_settingsEntries;

						// Now go through all the entries (Currently just time based)
						const int iEntryCount = progressiveNode->getChildCount();
						for (int j = 0; j < iEntryCount; j++)
						{
							const XmlNodeRef entryNode = progressiveNode->getChild(j);
							SProgressiveSettingsEntry settingsEntry;
							float fTime = -1.0;
							const char* szKeyName = entryNode->getAttr("Key");
							entryNode->getAttr("Time", fTime);
							if (fTime > -1.0f || szKeyName != NULL && szKeyName[0] != '\0')
							{
								settingsEntry.m_fTime = fTime;
								settingsEntry.m_keyName = szKeyName;
								ReadSettingsSnapshot(entryNode, settingsEntry.m_settings);
								settingEntries.push_back(settingsEntry);
							}
							else
							{
								GameWarning("CProgressiveSettingsCollection::InitFromXML: Failed reading entry at progressive level: %s, need Time or Key", id.c_str());
							}
						}

						if (settingEntries.size() > 0)
						{
							if (iLoadEntriesAsTemplates == 1)
							{
								m_dataTemplates[id] = pSettings;
							}
							else
							{
								m_data[id] = pSettings;
							}
						}
					}
					else
					{
						GameWarning("CProgressiveSettingsCollection::InitFromXML: Progressive setting: %s is duplicated", id.c_str());
					}
				}
				else
				{
					GameWarning("CProgressiveSettingsCollection::InitFromXML: Must have id");
				}
			}		
		}
		else
		{
			GameWarning("CProgressiveSettingsCollection::InitFromXML: Failed finding: ProgressiveLevelSpecific");
		}

		if (m_data.size() > 0 || m_dataTemplates.size() > 0)
		{
			return true;
		}
		else
		{
			GameWarning("CProgressiveSettingsCollection::InitFromXML: Didn't load any data collection entries");
		}
	}
	else
	{
		GameWarning("CProgressiveSettingsCollection::InitFromXML: Failed finding: root node");
	}
	
	return false;
}

void CProgressiveSettingsCollection::ReadSettingsSnapshot(const XmlNodeRef& nodeRef, SProgressiveSettingsSnapshot& settingsSnapshot)
{
	if (nodeRef)
	{
		settingsSnapshot.Resize(m_iNumSettings);

		ReadSettingsVariables(nodeRef, settingsSnapshot.m_baseSettings);

		const XmlNodeRef& addStatsNode = nodeRef->findChild("AddStats");
		if (addStatsNode)
		{
			ReadSettingsVariables(addStatsNode, settingsSnapshot.m_addModifiers);
		}

		const XmlNodeRef& multStatsNode = nodeRef->findChild("MultStats");
		if (multStatsNode)
		{
			ReadSettingsVariables(multStatsNode, settingsSnapshot.m_multModifiers);
		}
	}
}

CProgressiveSettingsCollectionEntry* CProgressiveSettingsCollection::CreateCollectionEntry()
{
	return new CProgressiveSettingsCollectionEntry();
}

bool CProgressiveSettingsCollection::SetEntryCollection(const char* szId, const bool bActive)
{
	TProgressiveSettingsCollectionData::iterator iter = m_data.find(szId);
	CRY_ASSERT(iter != m_data.end());
	if (iter != m_data.end())
	{
		CProgressiveSettingsCollectionEntry* pSettings = iter->second;
		pSettings->SetActive(bActive);
		
		return true;
	}

	return false;
}

const CProgressiveSettingsCollectionEntry* CProgressiveSettingsCollection::GetEntryCollectionById(const char* szId) const
{
	const CProgressiveSettingsCollectionEntry* pSettings = NULL;
	const TProgressiveSettingsCollectionData::const_iterator iter = m_data.find(szId);
	if (iter != m_data.end())
	{
		pSettings = iter->second;
	}

	return pSettings;
}

CProgressiveSettingsCollectionEntry* CProgressiveSettingsCollection::GetEntryCollectionById(const char* szId)
{
	CProgressiveSettingsCollectionEntry* pSettings = NULL;
	const TProgressiveSettingsCollectionData::iterator iter = m_data.find(szId);
	if (iter != m_data.end())
	{
		pSettings = iter->second;
	}

	return pSettings;
}

const char* CProgressiveSettingsCollection::GetEntryCollectionIdFromIndex(const int iIndex) const
{
	const char* szId = NULL;
	
	int iCurIndex = 0;
	TProgressiveSettingsCollectionData::const_iterator iter = m_data.begin();
	const TProgressiveSettingsCollectionData::const_iterator iterEnd = m_data.end();
	while (iter != iterEnd)
	{
		if (iIndex == iCurIndex)
		{
			szId = iter->first;
		}

		++iter;
	}

	return szId;
}

const CProgressiveSettingsCollectionEntry* CProgressiveSettingsCollection::GetEntryCollectionTemplateById(const char* szId) const
{
	const CProgressiveSettingsCollectionEntry* pSettings = NULL;
	const TProgressiveSettingsCollectionData::const_iterator iter = m_dataTemplates.find(szId);
	if (iter != m_dataTemplates.end())
	{
		pSettings = iter->second;
	}

	return pSettings;
}

CProgressiveSettingsCollectionEntry* CProgressiveSettingsCollection::AddEntryCollectionFromTemplate(const char* szTemplateId, const char* szId)
{
	const CProgressiveSettingsCollectionEntry* pDataTemplateEntry = GetEntryCollectionTemplateById(szTemplateId);
	CRY_ASSERT(pDataTemplateEntry != NULL);
	if (pDataTemplateEntry)
	{
		// Double check doesn't exist already
		if (!GetEntryCollectionById(szId))
		{
			CProgressiveSettingsCollectionEntry* pDataEntry = CreateCollectionEntry();
			CRY_ASSERT(pDataEntry != NULL);
			if (pDataEntry)
			{
				pDataEntry->CopyFrom(*pDataTemplateEntry);
				m_data[szId] = pDataEntry;

				return pDataEntry;
			}
		}
		else
		{
			GameWarning("CProgressiveSettingsCollection::AddEntryCollectionFromTemplate: Can't add Template id: %s, id: %s already exists", szTemplateId, szId);
		}		
	}
	else
	{
		GameWarning("CProgressiveSettingsCollection::AddEntryCollectionFromTemplate: Template id: %s doesn't exist", szTemplateId);
	}

	return NULL;
}

void CProgressiveSettingsCollection::ClearDataEntries()
{
	TProgressiveSettingsCollectionData::iterator iter = m_data.begin();
	const TProgressiveSettingsCollectionData::const_iterator iterEnd = m_data.end();
	while (iter != iterEnd)
	{
		CProgressiveSettingsCollectionEntry* pSettings = iter->second;
		SAFE_DELETE(pSettings);

		++iter;
	}

	m_data.clear();
}

void CProgressiveSettingsCollection::ClearDataTemplateEntries()
{
	TProgressiveSettingsCollectionData::iterator iter = m_dataTemplates.begin();
	const TProgressiveSettingsCollectionData::const_iterator iterEnd = m_dataTemplates.end();
	while (iter != iterEnd)
	{
		CProgressiveSettingsCollectionEntry* pSettings = iter->second;
		SAFE_DELETE(pSettings);

		++iter;
	}

	m_dataTemplates.clear();
}

void CProgressiveSettingsCollection::Update(const float fUpdateTime)
{
	if (m_bUpdateEnabled)
	{
		TProgressiveSettingsCollectionData::iterator iter = m_data.begin();
		const TProgressiveSettingsCollectionData::const_iterator iterEnd = m_data.end();
		while (iter != iterEnd)
		{
			CProgressiveSettingsCollectionEntry* pSettings = iter->second;
			if (pSettings->IsActive())
			{
				pSettings->Update(fUpdateTime);
			}
			++iter;
		}
	}
}

void CProgressiveSettingsCollection::Reset()
{
	TProgressiveSettingsCollectionData::iterator iter = m_data.begin();
	const TProgressiveSettingsCollectionData::const_iterator iterEnd = m_data.end();
	while (iter != iterEnd)
	{
		CProgressiveSettingsCollectionEntry* pSettings = iter->second;
		if (pSettings->IsActive())
		{
			pSettings->SetActive(false);
		}
		++iter;
	}
}

//////////////////////////////////////////////////////////////////////////

CMinigameSettings::~CMinigameSettings()
{
	SAFE_DELETE(m_pMainProgressiveSettings);
}

bool CMinigameSettings::InitFromXML(const char* szPath)
{
	XmlNodeRef rootNode = gEnv->pSystem->LoadXmlFromFile(szPath);
	if (!rootNode)
	{
		GameWarning("CMinigameSettings::InitFromXML: Failed to load minigame data: %s", szPath);
		return false;
	}

	const bool bResult = ReadSettings(rootNode);
	if (!bResult)
	{
		GameWarning("CMinigameSettings::InitFromXML: Failed reading settings");
		return false;
	}

	return true;
}

const CProgressiveSettingsCollectionEntry* CMinigameSettings::GetCurrentMainProgressiveCollectionEntry() const
{
	if (m_pMainProgressiveSettings != NULL)
	{
		return m_pMainProgressiveSettings->GetEntryCollectionById(m_currentMainSettingsId);
	}

	return NULL;
}

const TProgressiveSettingsData* CMinigameSettings::GetCurrentMainProgressiveSettings() const
{
	const CProgressiveSettingsCollectionEntry* pCollectionEntry = GetCurrentMainProgressiveCollectionEntry();
	CRY_ASSERT(pCollectionEntry);
	if (pCollectionEntry != NULL)
	{
		return &pCollectionEntry->m_finalSettingsData;
	}

	return NULL;
}

bool CMinigameSettings::HasMainProgressiveSettings(const char* szId)
{
	CRY_ASSERT(m_pMainProgressiveSettings != NULL);
	if (m_pMainProgressiveSettings)
	{
		const CProgressiveSettingsCollectionEntry* pEntry = m_pMainProgressiveSettings->GetEntryCollectionById(szId);
		if (pEntry)
		{
			return true;
		}
	}

	return false;
}

bool CMinigameSettings::SetMainProgressiveSettings(const char* szId)
{
	CRY_ASSERT(m_pMainProgressiveSettings != NULL);
	if (m_pMainProgressiveSettings)
	{
		bool bResult = m_pMainProgressiveSettings->SetEntryCollection(szId, true);
		if (bResult)
		{
			m_currentMainSettingsId = szId;
			return true;
		}
	}

	return false;
}

bool CMinigameSettings::SetMainProgressiveSettingsByIndex(const int iIndex)
{
	CRY_ASSERT(m_pMainProgressiveSettings != NULL);
	if (m_pMainProgressiveSettings)
	{
		const char* szId = m_pMainProgressiveSettings->GetEntryCollectionIdFromIndex(iIndex);
		return SetMainProgressiveSettings(szId);
	}

	return false;
}

void CMinigameSettings::EnableMainProgressiveSettingsUpdate(const bool bEnable)
{
	CRY_ASSERT(m_pMainProgressiveSettings != NULL);
	if (m_pMainProgressiveSettings)
	{
		m_pMainProgressiveSettings->EnableUpdate(bEnable);
	}
}

bool CMinigameSettings::SetMainProgressiveSettingsToEntry(const char* szEntry)
{
	if (m_pMainProgressiveSettings != NULL)
	{
		CProgressiveSettingsCollectionEntry* pSettings = m_pMainProgressiveSettings->GetEntryCollectionById(m_currentMainSettingsId);
		CRY_ASSERT(pSettings != NULL);
		if (pSettings)
		{
			return pSettings->SetEntry(szEntry);
		}
	}

	return false;

}

bool CMinigameSettings::ReadSettings(const XmlNodeRef& nodeRef)
{
	if (nodeRef)
	{
		bool bResult = ReadGeneralSettings(nodeRef->findChild("General"));
		if (!bResult)
		{
			GameWarning("CMinigameSettings::ReadSettings: Failed to read general settings");
			return false;
		}

		if (!m_pMainProgressiveSettings)
		{
			bResult = CreateMainProgressiveSettings();
			if (!bResult)
			{
				GameWarning("CMinigameSettings::ReadSettings: Failed to create main progressive settings");
				return false;
			}
		}

		CRY_ASSERT(m_pMainProgressiveSettings);

		return m_pMainProgressiveSettings->InitFromXML(nodeRef->findChild("MainProgressiveSettings"));
	}

	return false;
}

void CMinigameSettings::Reset()
{
	m_pMainProgressiveSettings->Reset();
	m_currentMainSettingsId = "";
}

void CMinigameSettings::Update(const float fUpdateTime)
{
	CRY_ASSERT(m_pMainProgressiveSettings != NULL);
	if (m_pMainProgressiveSettings != NULL)
	{
		m_pMainProgressiveSettings->Update(fUpdateTime);
	}
}

//////////////////////////////////////////////////////////////////////////
