#include "StdAfx.h"

#include "FrontEnd/DecryptionMinigame/DecryptionMinigameTypes.h"

//////////////////////////////////////////////////////////////////////////

CDecryptionMinigameSettings*	CDecryptionMinigameSettings::s_pSingletonInstance = NULL;

//////////////////////////////////////////////////////////////////////////

void CDecryptionMinigameMainProgressiveSettings::ReadSettingsVariables(const XmlNodeRef& nodeRef, TProgressiveSettingsData& settings)
{
	if (nodeRef)
	{
		settings[eDifficultySetting_CodeToTime].m_bValueSet = nodeRef->getAttr("CodeToTime", settings[eDifficultySetting_CodeToTime].m_value);
		settings[eDifficultySetting_NextVirusMinInterval].m_bValueSet = nodeRef->getAttr("NextVirusMinInterval", settings[eDifficultySetting_NextVirusMinInterval].m_value);
		settings[eDifficultySetting_NextVirusMaxInterval].m_bValueSet = nodeRef->getAttr("NextVirusMaxInterval", settings[eDifficultySetting_NextVirusMaxInterval].m_value);
		settings[eDifficultySetting_FastMinInterval].m_bValueSet = nodeRef->getAttr("FastMinInterval", settings[eDifficultySetting_FastMinInterval].m_value);
		settings[eDifficultySetting_FastMaxInterval].m_bValueSet = nodeRef->getAttr("FastMaxInterval", settings[eDifficultySetting_FastMaxInterval].m_value);
		settings[eDifficultySetting_FastCodeToTime].m_bValueSet = nodeRef->getAttr("FastCodeToTime", settings[eDifficultySetting_FastCodeToTime].m_value);
		settings[eDifficultySetting_MaxGlobalComplexity].m_bValueSet = nodeRef->getAttr("MaxGlobalComplexity", settings[eDifficultySetting_MaxGlobalComplexity].m_value);
		settings[eDifficultySetting_MinComplexity].m_bValueSet = nodeRef->getAttr("MinComplexity", settings[eDifficultySetting_MinComplexity].m_value);
		settings[eDifficultySetting_MaxComplexity].m_bValueSet = nodeRef->getAttr("MaxComplexity", settings[eDifficultySetting_MaxComplexity].m_value);
		settings[eDifficultySetting_FastComplexity].m_bValueSet = nodeRef->getAttr("FastComplexity", settings[eDifficultySetting_FastComplexity].m_value);
		settings[eDifficultySetting_MaxNumViruses].m_bValueSet = nodeRef->getAttr("MaxNumViruses", settings[eDifficultySetting_MaxNumViruses].m_value);
		settings[eDifficultySetting_NextMultipleVirusMinInterval].m_bValueSet = nodeRef->getAttr("NextMultipleVirusMinInterval", settings[eDifficultySetting_NextMultipleVirusMinInterval].m_value);
		settings[eDifficultySetting_NextMultipleVirusMaxInterval].m_bValueSet = nodeRef->getAttr("NextMultipleVirusMaxInterval", settings[eDifficultySetting_NextMultipleVirusMaxInterval].m_value);
		settings[eDifficultySetting_NextMultipleVirusMinAmount].m_bValueSet = nodeRef->getAttr("NextMultipleVirusMinAmount", settings[eDifficultySetting_NextMultipleVirusMinAmount].m_value);
		settings[eDifficultySetting_NextMultipleVirusMaxAmount].m_bValueSet = nodeRef->getAttr("NextMultipleVirusMaxAmount", settings[eDifficultySetting_NextMultipleVirusMaxAmount].m_value);
	}
}

//////////////////////////////////////////////////////////////////////////

bool CDecryptionMinigameSettings::ReadGeneralSettings(const XmlNodeRef& nodeRef)
{
	if(nodeRef)
	{
		nodeRef->getAttr("MaxInputAreas", m_generalSettings.m_iMaxInputAreas);
		nodeRef->getAttr("MaxViruses", m_generalSettings.m_iMaxViruses);
		nodeRef->getAttr("NumCodeEntriesToControllerButton", m_generalSettings.m_iNumCodeEntriesToControllerButton);
		nodeRef->getAttr("MinInputAreaSize", m_generalSettings.m_fMinInputAreaSize);
		nodeRef->getAttr("InputAreaExtraSizeX", m_generalSettings.m_fInputAreaExtraSizeX);
		nodeRef->getAttr("WidthBetweenControllerButton", m_generalSettings.m_fWidthBetweenControllerButton);
		
		nodeRef->getAttr("BarrierToInputAreaPosOffset", m_generalSettings.m_vBarrierToInputAreaPosOffset);
		nodeRef->getAttr("BarrierToVirusPosOffset", m_generalSettings.m_vBarrierToVirusPosOffset);
		nodeRef->getAttr("BarriersIncrementalDelay", m_generalSettings.m_fBarriersIncrementalDelay);
		nodeRef->getAttr("BarriersNumHorizontal", m_generalSettings.m_iBarriersNumHorizontal);
		nodeRef->getAttr("BarriersNumVertical", m_generalSettings.m_iBarriersNumVertical);
		nodeRef->getAttr("NumRandomBarriersRemovals", m_generalSettings.m_iNumRandomBarriersRemovals);
		nodeRef->getAttr("NumLastBarrierIncrements", m_generalSettings.m_iNumLastBarrierIncrements);
		nodeRef->getAttr("NumRandomLastIncrements", m_generalSettings.m_iNumRandomLastIncrements);

		nodeRef->getAttr("MediumTimeRemaining", m_generalSettings.m_fMediumTimeRemaining);
		nodeRef->getAttr("CriticalTimeRemaining", m_generalSettings.m_fCriticalTimeRemaining);
		nodeRef->getAttr("VirusNormalGrowRateEarly", m_generalSettings.m_fVirusNormalGrowRateEarly);
		nodeRef->getAttr("VirusNormalGrowRateMedium", m_generalSettings.m_fVirusNormalGrowRateMedium);
		nodeRef->getAttr("VirusNormalGrowRateCritical", m_generalSettings.m_fVirusNormalGrowRateCritical);
		nodeRef->getAttr("VirusFastGrowRateEarly", m_generalSettings.m_fVirusFastGrowRateEarly);
		nodeRef->getAttr("VirusFastGrowRateMedium", m_generalSettings.m_fVirusFastGrowRateMedium);
		nodeRef->getAttr("VirusFastGrowRateCritical", m_generalSettings.m_fVirusFastGrowRateCritical);
		nodeRef->getAttr("StartDelay", m_generalSettings.m_fStartDelay);
		nodeRef->getAttr("CriticalFlashTimeIn", m_generalSettings.m_fCriticalFlashTimeIn);
		nodeRef->getAttr("CriticalFlashTimeOut", m_generalSettings.m_fCriticalFlashTimeOut);
		nodeRef->getAttr("CriticalFlashAlpha", m_generalSettings.m_fCriticalFlashAlpha);
		nodeRef->getAttr("MaxNumVirusCells", m_generalSettings.m_iMaxNumVirusCells);

		const XmlNodeRef& virusAdjPositionsNodeRef = nodeRef->findChild("VirusAdjPositions");
		if (virusAdjPositionsNodeRef)
		{
			Vec2 pos;
			bool bResult = virusAdjPositionsNodeRef->getAttr("Down", m_generalSettings.m_virusAdjPositions[eVirusCellAdjacentPos_Down]);
			if (!bResult)
			{
				GameWarning("CDecryptionMinigameSettings::ReadGeneralSettings: Failed to find Down in VirusCellPosOffsets");
				return false;
			}

			bResult = virusAdjPositionsNodeRef->getAttr("DownLeft", m_generalSettings.m_virusAdjPositions[eVirusCellAdjacentPos_DownLeft]);
			if (!bResult)
			{
				GameWarning("CDecryptionMinigameSettings::ReadGeneralSettings: Failed to find DownLeft in VirusCellPosOffsets");
				return false;
			}

			bResult = virusAdjPositionsNodeRef->getAttr("DownRight", m_generalSettings.m_virusAdjPositions[eVirusCellAdjacentPos_DownRight]);
			if (!bResult)
			{
				GameWarning("CDecryptionMinigameSettings::ReadGeneralSettings: Failed to find DownRight in VirusCellPosOffsets");
				return false;
			}

			bResult = virusAdjPositionsNodeRef->getAttr("Up", m_generalSettings.m_virusAdjPositions[eVirusCellAdjacentPos_Up]);
			if (!bResult)
			{
				GameWarning("CDecryptionMinigameSettings::ReadGeneralSettings: Failed to find Up in VirusCellPosOffsets");
				return false;
			}

			bResult = virusAdjPositionsNodeRef->getAttr("UpLeft", m_generalSettings.m_virusAdjPositions[eVirusCellAdjacentPos_UpLeft]);
			if (!bResult)
			{
				GameWarning("CDecryptionMinigameSettings::ReadGeneralSettings: Failed to find UpLeft in VirusCellPosOffsets");
				return false;
			}

			bResult = virusAdjPositionsNodeRef->getAttr("UpRight", m_generalSettings.m_virusAdjPositions[eVirusCellAdjacentPos_UpRight]);
			if (!bResult)
			{
				GameWarning("CDecryptionMinigameSettings::ReadGeneralSettings: Failed to find UpRight in VirusCellPosOffsets");
				return false;
			}
		}
		else
		{
			GameWarning("CDecryptionMinigameSettings::ReadGeneralSettings: Failed to find VirusAdjPositions child in General");
			return false;
		}
	}

	return true;
}

bool CDecryptionMinigameSettings::CreateMainProgressiveSettings()
{
	m_pMainProgressiveSettings = new CDecryptionMinigameMainProgressiveSettings();
	CRY_ASSERT(m_pMainProgressiveSettings != NULL);
	return m_pMainProgressiveSettings != NULL;
}

//////////////////////////////////////////////////////////////////////////
