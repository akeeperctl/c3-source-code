#ifndef __WAVEDDRMINIGAME_TYPES_H__
#define __WAVEDDRMINIGAME_TYPES_H__

#include "FrontEnd/MinigameFramework/MinigameFrameworkTypes.h"

//////////////////////////////////////////////////////////////////////////

struct IFlashVariableObject;

//////////////////////////////////////////////////////////////////////////

#define WAVEDDRMINIGAME_NAME "WaveDDR"
#define WAVEDDRMINIGAME_FLASHPATH "/libs/ui/waveddr.gfx"
#define WAVEDDRMINIGAME_LOADERPATH "_root.MgLoader"

#define WAVEDDRMINIGAME_PATH_NO_POSTFIX "_root.MgLoader.MgHolder"
#define WAVEDDRMINIGAME_PATH WAVEDDRMINIGAME_PATH_NO_POSTFIX "."
#define WAVEDDRMINIGAME_PATH_SET(a) WAVEDDRMINIGAME_PATH a

enum EWaveWaveDDRMinigameStage
{
	eWaveDDRMinigameStage_AnalysisEntry = 1, // 0 must be entry stage as its reset by framework
	eWaveDDRMinigameStage_AnalysisEntryWait,
	eWaveDDRMinigameStage_AnalysisAutoComplete,
	eWaveDDRMinigameStage_AnalysisAutoCompleteWait,
	eWaveDDRMinigameStage_Interacting,
};

enum EWaveDDRMinigameMainProgressiveSettingType
{
	eWaveDDRMinigame_MainProgressiveSetting_InitialTime,
	eWaveDDRMinigame_MainProgressiveSetting_TimeAddedOnSectionComplete,
	eWaveDDRMinigame_MainProgressiveSetting_LockOnFailBlockTime,
	eWaveDDRMinigame_MainProgressiveSetting_LockOnFailPenaltyTime,
	eWaveDDRMinigame_MainProgressiveSetting_LockOnSucceedDelay,
	eWaveDDRMinigame_MainProgressiveSetting_InputCodeComplexityToTime,
	eWaveDDRMinigame_MainProgressiveSetting_PercentAutoCompletableBase,
	eWaveDDRMinigame_MainProgressiveSetting_PercentAutoCompletablePerkOnly,
	eWaveDDRMinigame_MainProgressiveSetting_PercentAutoCompletablePerkMaxMode,
	eWaveDDRMinigame_MainProgressiveSetting_NUMTYPES,
};

enum EWaveDDRMinigameSectionProgressiveSettingType
{
	eWaveDDRMinigame_eSectionProgressiveSetting_TargetSize = 0,
	eWaveDDRMinigame_eSectionProgressiveSetting_TargetAreaPosYPercent,
	eWaveDDRMinigame_eSectionProgressiveSetting_NanoBoxPosYPercent,
	eWaveDDRMinigame_eSectionProgressiveSetting_InputComplexity,
	eWaveDDRMinigame_eSectionProgressiveSetting_NUMTYPES,
};

#define WAVEDDRMINIGAME_MAXNUMSECTIONS 8
#define WAVEDDRMINIGAME_INPUTAREA_NUMINITIALCODESUBS 3

typedef std::vector<TMinigameProgressiveIdStr> TSectionLayout;
typedef std::vector<int> TAutoCompleteOrder;
typedef std::list<int> TPlayOrder;

class SWaveDDRMinigameProgressiveSettingsCollectionEntry : public CProgressiveSettingsCollectionEntry
{
public:
	SWaveDDRMinigameProgressiveSettingsCollectionEntry()
	: CProgressiveSettingsCollectionEntry()
	, m_movieName("")
	{
	}
	virtual ~SWaveDDRMinigameProgressiveSettingsCollectionEntry() {}

	virtual void Init(const XmlNodeRef& nodeRef, const SProgressiveSettingsSnapshot& baseSettings, const int iNumSettings);

	TSectionLayout			m_sectionLayout;
	TAutoCompleteOrder	m_autoCompleteOrder;
	TPlayOrder					m_playOrder;
	CryFixedStringT<32> m_movieName;
};

class CWaveDDRMinigameMainProgressiveSettingsCollection : public CProgressiveSettingsCollection
{
public:
	CWaveDDRMinigameMainProgressiveSettingsCollection()
	: CProgressiveSettingsCollection(eWaveDDRMinigame_MainProgressiveSetting_NUMTYPES)
	{
	}

	virtual ~CWaveDDRMinigameMainProgressiveSettingsCollection() {};

	virtual void ReadSettingsVariables(const XmlNodeRef& nodeRef, TProgressiveSettingsData& settings);
	virtual CProgressiveSettingsCollectionEntry* CreateCollectionEntry();
};

class CWaveDDRMinigameSectionProgressiveSettings : public CProgressiveSettingsCollection
{
public:
	CWaveDDRMinigameSectionProgressiveSettings()
		: CProgressiveSettingsCollection(eWaveDDRMinigame_eSectionProgressiveSetting_NUMTYPES)
	{
	}

	virtual ~CWaveDDRMinigameSectionProgressiveSettings() {};

	virtual void ReadSettingsVariables(const XmlNodeRef& nodeRef, TProgressiveSettingsData& settings);
};

class CWaveDDRMinigameSettings : public CMinigameSettings
{
public:
	struct SGeneralSettings
	{
		SGeneralSettings()
		: m_vBackgroundColor(0.0f,0.0f,0.0f,0.0f)
		, m_fWarningLossImminentTime(5.0f)
		, m_fWarningLossImminentDisplayTime(2.0f)
		, m_fAnalysisEntryTime(1.0f)
		, m_fAnalysisEntryWaitTime(1.0f)
		, m_fAnalysisAutoCompleteTime(1.0f)
		, m_fAnalysisAutoCompleteWaitTime(1.0f)
		, m_fLineDrawTime(1.0f)
		, m_fWaveMovieStartDelay(0.0f)
		, m_fWaveSectionsUpdateDelay(0.0f)
		, m_fWaveSectionsUpdateAdjustment(0.0f)
		, m_fMinInputAreaSize(0.0f)
		, m_fInputAreaExtraSizeX(0.0f)
		, m_fWidthBetweenControllerButton(0.0f)
		, m_fMediumTimeRemaining(0.0f)
		, m_fCriticalTimeRemaining(0.0f)
		, m_iNumCodeEntriesToControllerButton(0)
		{
		}

		Vec4  m_vBackgroundColor;
		float m_fWarningLossImminentTime;
		float m_fWarningLossImminentDisplayTime;
		float m_fAnalysisEntryTime;
		float m_fAnalysisEntryWaitTime;
		float m_fAnalysisAutoCompleteTime;
		float m_fAnalysisAutoCompleteWaitTime;
		float m_fLineDrawTime;
		float m_fWaveMovieStartDelay;
		float m_fWaveSectionsUpdateDelay;
		float m_fWaveSectionsUpdateAdjustment;

		float m_fMinInputAreaSize;
		float m_fInputAreaExtraSizeX;
		float m_fWidthBetweenControllerButton;
		float m_fMediumTimeRemaining;
		float m_fCriticalTimeRemaining;
		int		m_iNumCodeEntriesToControllerButton;
	};

public:
	virtual void Update(const float fUpdateTime);

	// ---------- Singleton static functions ----------
	static inline CWaveDDRMinigameSettings& GetInstance()
	{
		if(s_pSingletonInstance == NULL)
		{
			s_pSingletonInstance = new CWaveDDRMinigameSettings;
		}
		return *s_pSingletonInstance;
	}

	static void	Destroy()
	{
		SAFE_DELETE(s_pSingletonInstance);
	}
	// ---------- Singleton static functions ----------

	SGeneralSettings																	m_generalSettings;
	CWaveDDRMinigameSectionProgressiveSettings				m_waveSectionsActiveProgressiveData;
	CWaveDDRMinigameMainProgressiveSettingsCollection	m_worldDifficultyAdditionSettings;

protected:
	CWaveDDRMinigameSettings()
	: CMinigameSettings()
	{
	}

	virtual ~CWaveDDRMinigameSettings();

	virtual bool ReadSettings(const XmlNodeRef& nodeRef);
	virtual bool ReadGeneralSettings(const XmlNodeRef& nodeRef);
	virtual bool CreateMainProgressiveSettings();

	static CWaveDDRMinigameSettings*	s_pSingletonInstance;
};

//////////////////////////////////////////////////////////////////////////

#endif // __WAVEDDRMINIGAME_TYPES_H__
