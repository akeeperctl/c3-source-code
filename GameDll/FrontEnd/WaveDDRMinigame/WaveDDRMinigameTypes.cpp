#include "StdAfx.h"

#include "FrontEnd/WaveDDRMinigame/WaveDDRMinigameTypes.h"

//////////////////////////////////////////////////////////////////////////

CWaveDDRMinigameSettings*	CWaveDDRMinigameSettings::s_pSingletonInstance = NULL;

//////////////////////////////////////////////////////////////////////////

void SWaveDDRMinigameProgressiveSettingsCollectionEntry::Init(const XmlNodeRef& nodeRef, const SProgressiveSettingsSnapshot& baseSettings, const int iNumSettings)
{
	CProgressiveSettingsCollectionEntry::Init(nodeRef, baseSettings, iNumSettings);

	// Read custom data specific to an entry
	string readStr = nodeRef->getAttr("SectionsLayout");
	int curPos = 0;
	string curToken, nextToken;
	nextToken = readStr.Tokenize(",", curPos);
	while (!nextToken.empty())
	{
		curToken = nextToken;
		curToken.Trim();
		m_sectionLayout.push_back(curToken.c_str());
		nextToken = readStr.Tokenize(",", curPos);
	}

	curPos = 0;
	readStr = nodeRef->getAttr("AutoComplete");
	nextToken = readStr.Tokenize(",", curPos);
	while (!nextToken.empty())
	{
		curToken = nextToken;
		curToken.Trim();
		m_autoCompleteOrder.push_back(atoi(curToken.c_str()));
		nextToken = readStr.Tokenize(",", curPos);
	}

	curPos = 0;
	readStr = nodeRef->getAttr("PlayOrder");
	nextToken = readStr.Tokenize(",", curPos);
	while (!nextToken.empty())
	{
		curToken = nextToken;
		curToken.Trim();
		m_playOrder.push_back(atoi(curToken.c_str()));
		nextToken = readStr.Tokenize(",", curPos);
	}

	m_movieName = nodeRef->getAttr("WaveMovie");
}

//////////////////////////////////////////////////////////////////////////

void CWaveDDRMinigameMainProgressiveSettingsCollection::ReadSettingsVariables(const XmlNodeRef& nodeRef, TProgressiveSettingsData& settings)
{
	if (nodeRef)
	{
		settings[eWaveDDRMinigame_MainProgressiveSetting_InitialTime].m_bValueSet = nodeRef->getAttr("InitialTime", settings[eWaveDDRMinigame_MainProgressiveSetting_InitialTime].m_value);
		settings[eWaveDDRMinigame_MainProgressiveSetting_TimeAddedOnSectionComplete].m_bValueSet = nodeRef->getAttr("TimeAddedOnSectionComplete", settings[eWaveDDRMinigame_MainProgressiveSetting_TimeAddedOnSectionComplete].m_value);
		settings[eWaveDDRMinigame_MainProgressiveSetting_LockOnFailBlockTime].m_bValueSet = nodeRef->getAttr("LockOnFailBlockTime", settings[eWaveDDRMinigame_MainProgressiveSetting_LockOnFailBlockTime].m_value);
		settings[eWaveDDRMinigame_MainProgressiveSetting_LockOnFailPenaltyTime].m_bValueSet = nodeRef->getAttr("LockOnFailPenaltyTime", settings[eWaveDDRMinigame_MainProgressiveSetting_LockOnFailPenaltyTime].m_value);
		settings[eWaveDDRMinigame_MainProgressiveSetting_LockOnSucceedDelay].m_bValueSet = nodeRef->getAttr("LockOnSucceedDelay", settings[eWaveDDRMinigame_MainProgressiveSetting_LockOnSucceedDelay].m_value);
		settings[eWaveDDRMinigame_MainProgressiveSetting_InputCodeComplexityToTime].m_bValueSet = nodeRef->getAttr("InputCodeComplexityToTime", settings[eWaveDDRMinigame_MainProgressiveSetting_InputCodeComplexityToTime].m_value);
		settings[eWaveDDRMinigame_MainProgressiveSetting_PercentAutoCompletableBase].m_bValueSet = nodeRef->getAttr("PercentAutoCompletableBase", settings[eWaveDDRMinigame_MainProgressiveSetting_PercentAutoCompletableBase].m_value);
		settings[eWaveDDRMinigame_MainProgressiveSetting_PercentAutoCompletablePerkOnly].m_bValueSet = nodeRef->getAttr("PercentAutoCompletablePerkOnly", settings[eWaveDDRMinigame_MainProgressiveSetting_PercentAutoCompletablePerkOnly].m_value);
		settings[eWaveDDRMinigame_MainProgressiveSetting_PercentAutoCompletablePerkMaxMode].m_bValueSet = nodeRef->getAttr("PercentAutoCompletablePerkMaxMode", settings[eWaveDDRMinigame_MainProgressiveSetting_PercentAutoCompletablePerkMaxMode].m_value);
	}
}

CProgressiveSettingsCollectionEntry* CWaveDDRMinigameMainProgressiveSettingsCollection::CreateCollectionEntry()
{
	return new SWaveDDRMinigameProgressiveSettingsCollectionEntry();
}

//////////////////////////////////////////////////////////////////////////

void CWaveDDRMinigameSectionProgressiveSettings::ReadSettingsVariables(const XmlNodeRef& nodeRef, TProgressiveSettingsData& settings)
{
	if (nodeRef)
	{
		settings[eWaveDDRMinigame_eSectionProgressiveSetting_TargetSize].m_bValueSet = nodeRef->getAttr("TargetSize", settings[eWaveDDRMinigame_eSectionProgressiveSetting_TargetSize].m_value);
		settings[eWaveDDRMinigame_eSectionProgressiveSetting_TargetAreaPosYPercent].m_bValueSet = nodeRef->getAttr("TargetAreaPosYPercent", settings[eWaveDDRMinigame_eSectionProgressiveSetting_TargetAreaPosYPercent].m_value);
		settings[eWaveDDRMinigame_eSectionProgressiveSetting_NanoBoxPosYPercent].m_bValueSet = nodeRef->getAttr("NanoBoxPosYPercent", settings[eWaveDDRMinigame_eSectionProgressiveSetting_NanoBoxPosYPercent].m_value);
		settings[eWaveDDRMinigame_eSectionProgressiveSetting_InputComplexity].m_bValueSet = nodeRef->getAttr("InputComplexity", settings[eWaveDDRMinigame_eSectionProgressiveSetting_InputComplexity].m_value);
	}
}

//////////////////////////////////////////////////////////////////////////

CWaveDDRMinigameSettings::~CWaveDDRMinigameSettings()
{
}

void CWaveDDRMinigameSettings::Update(const float fUpdateTime)
{
	CMinigameSettings::Update(fUpdateTime);

	m_waveSectionsActiveProgressiveData.Update(fUpdateTime);
	m_worldDifficultyAdditionSettings.Update(fUpdateTime);
}

bool CWaveDDRMinigameSettings::ReadSettings(const XmlNodeRef& nodeRef)
{
	bool bResult = CMinigameSettings::ReadSettings(nodeRef);
	if (bResult)
	{
		bResult = m_waveSectionsActiveProgressiveData.InitFromXML(nodeRef->findChild("SectionProgressionSettings"));
		if (!bResult)
		{
			GameWarning("CWaveDDRMinigameSettings::ReadSettings: Failed to settings: SectionProgressionSettings");
			return false;
		}

		bResult = m_worldDifficultyAdditionSettings.InitFromXML(nodeRef->findChild("WorldDifficultyAdditionSettings"));
		if (!bResult)
		{
			GameWarning("CWaveDDRMinigameSettings::ReadSettings: Failed to settings: WorldDifficultyAdditionSettings");
			return false;
		}

		return true;
	}

	return false;
}

bool CWaveDDRMinigameSettings::ReadGeneralSettings(const XmlNodeRef& nodeRef)
{
	if(nodeRef)
	{
		nodeRef->getAttr("BackgroundColor", m_generalSettings.m_vBackgroundColor);
		nodeRef->getAttr("WarningLossImminentTime", m_generalSettings.m_fWarningLossImminentTime);
		nodeRef->getAttr("WarningLossImminentDisplayTime", m_generalSettings.m_fWarningLossImminentDisplayTime);
		nodeRef->getAttr("AnalysisEntryTime", m_generalSettings.m_fAnalysisEntryTime);
		nodeRef->getAttr("AnalysisEntryWaitTime", m_generalSettings.m_fAnalysisEntryWaitTime);
		nodeRef->getAttr("AnalysisAutoCompleteTime", m_generalSettings.m_fAnalysisAutoCompleteTime);
		nodeRef->getAttr("AnalysisAutoCompleteWaitTime", m_generalSettings.m_fAnalysisAutoCompleteWaitTime);
		nodeRef->getAttr("LineDrawTime", m_generalSettings.m_fLineDrawTime);
		nodeRef->getAttr("WaveMovieStartDelay", m_generalSettings.m_fWaveMovieStartDelay);
		nodeRef->getAttr("WaveSectionsUpdateDelay", m_generalSettings.m_fWaveSectionsUpdateDelay);
		nodeRef->getAttr("WaveSectionsUpdateAdjustment", m_generalSettings.m_fWaveSectionsUpdateAdjustment);

		nodeRef->getAttr("MinInputAreaSize", m_generalSettings.m_fMinInputAreaSize);
		nodeRef->getAttr("InputAreaExtraSizeX", m_generalSettings.m_fInputAreaExtraSizeX);
		nodeRef->getAttr("WidthBetweenControllerButton", m_generalSettings.m_fWidthBetweenControllerButton);
		nodeRef->getAttr("MediumTimeRemaining", m_generalSettings.m_fMediumTimeRemaining);
		nodeRef->getAttr("CriticalTimeRemaining", m_generalSettings.m_fCriticalTimeRemaining);
		nodeRef->getAttr("NumCodeEntriesToControllerButton", m_generalSettings.m_iNumCodeEntriesToControllerButton);

		return true;
	}

	return false;
}

bool CWaveDDRMinigameSettings::CreateMainProgressiveSettings()
{
	m_pMainProgressiveSettings = new CWaveDDRMinigameMainProgressiveSettingsCollection();
	CRY_ASSERT(m_pMainProgressiveSettings != NULL);
	return m_pMainProgressiveSettings != NULL;
}

//////////////////////////////////////////////////////////////////////////
