#ifndef __DECRYPTIONMINIGAME_TYPES_H__
#define __DECRYPTIONMINIGAME_TYPES_H__

#include "FrontEnd/MinigameFramework/MinigameFrameworkTypes.h"

//////////////////////////////////////////////////////////////////////////

#define DECRYPTIONMINIGAME_NAME "Decryption"
#define DECRYPTIONMINIGAME_FLASHPATH "/libs/ui/general/minigame_decrypt.gfx"
#define DECRYPTIONMINIGAME_LOADERPATH "_root.MgLoader"

#define DECRYPTIONMINIGAME_MAXCODELENGTH 64
#define DECRYPTIONMINIGAME_MAXCODESUBS 64

#define DECRYPTIONMINIGAME_FORMATSTRLENGTH 64

#define DECRYPTIONMINIGAME_PATH_NO_POSTFIX "_root.MgLoader.MgHolder"
#define DECRYPTIONMINIGAME_PATH DECRYPTIONMINIGAME_PATH_NO_POSTFIX "."
#define DECRYPTIONMINIGAME_PATH_SET(a) DECRYPTIONMINIGAME_PATH a

enum EDecryptionMinigameCodeSub
{
	eDecryptionMinigameCodeSub_1 = 0,
	eDecryptionMinigameCodeSub_2,
	eDecryptionMinigameCodeSub_3,
	eDecryptionMinigameCodeSub_4,
	eDecryptionMinigameCodeSub_NUM,
};

typedef CryFixedWStringT<DECRYPTIONMINIGAME_MAXCODELENGTH> TDecryptionMinigameCode;
typedef CryFixedArray<EDecryptionMinigameCodeSub, DECRYPTIONMINIGAME_MAXCODESUBS> TDecryptionMinigameCodeSubs;

enum EDecryptionMinigameStage
{
	eDecryptionMinigameStage_Main = 1, // 0 must be entry stage as its reset by framework
	eDecryptionMinigameStage_Boss,
};

class CDecryptionMinigameBarrierIndices
{
public:
	bool operator==( const CDecryptionMinigameBarrierIndices &other ) const
	{
		return	(other.m_iX == m_iX) && (other.m_iY == m_iY);
	}

	Vec2 m_vPos;
	int m_iX;
	int m_iY;
};

enum EDecryptionMinigameVirusType
{
	eDecryptionMinigameVirusType_Normal = 0,
	eDecryptionMinigameVirusType_Fast,
	eDecryptionMinigameVirusType_NumTypes,
};

enum EDecryptionMinigameVirusGrowthType
{
	eDecryptionMinigameVirusGrowthType_Normal = 0,
	eDecryptionMinigameVirusGrowthType_Fast,
	eDecryptionMinigameVirusGrowthType_NumTypes,
};

enum EVirusCellAdjacentPos
{
	eVirusCellAdjacentPos_Down = 0,
	eVirusCellAdjacentPos_DownLeft,
	eVirusCellAdjacentPos_DownRight,
	eVirusCellAdjacentPos_Up,
	eVirusCellAdjacentPos_UpLeft,
	eVirusCellAdjacentPos_UpRight,
	eVirusCellAdjacentPos_NUM,
};

enum EDecryptionWaveMinigame_MainProgressiveSetting
{
	eDifficultySetting_CodeToTime = 0,
	eDifficultySetting_NextVirusMinInterval,
	eDifficultySetting_NextVirusMaxInterval,
	eDifficultySetting_FastMinInterval,
	eDifficultySetting_FastMaxInterval,
	eDifficultySetting_FastCodeToTime,
	eDifficultySetting_MaxGlobalComplexity,
	eDifficultySetting_MinComplexity,
	eDifficultySetting_MaxComplexity,
	eDifficultySetting_FastComplexity,
	eDifficultySetting_MaxNumViruses,
	eDifficultySetting_NextMultipleVirusMinInterval,
	eDifficultySetting_NextMultipleVirusMaxInterval,
	eDifficultySetting_NextMultipleVirusMinAmount,
	eDifficultySetting_NextMultipleVirusMaxAmount,
	eDifficultySetting_NUMTYPES,
};

struct CDecryptionMinigameMainProgressiveSettings : public CProgressiveSettingsCollection
{
	CDecryptionMinigameMainProgressiveSettings()
		: CProgressiveSettingsCollection(eDifficultySetting_NUMTYPES)
	{
	}

	virtual ~CDecryptionMinigameMainProgressiveSettings() {};

	virtual void ReadSettingsVariables(const XmlNodeRef& nodeRef, TProgressiveSettingsData& settings);
};

class CDecryptionMinigameSettings : public CMinigameSettings
{
public:
	virtual ~CDecryptionMinigameSettings() {}

	struct SGeneralSettings
	{
		SGeneralSettings()
			: m_vBarrierToInputAreaPosOffset(0.0f,0.0f)
			, m_vBarrierToVirusPosOffset(0.0f,0.0f)
			, m_fMinInputAreaSize(0.0f)
			, m_fInputAreaExtraSizeX(0.0f)
			, m_fWidthBetweenControllerButton(0.0f)
			, m_iMaxInputAreas(0)
			, m_iMaxViruses(0)
			, m_iNumCodeEntriesToControllerButton(0)
			, m_fBarriersIncrementalDelay(0)
			, m_fMediumTimeRemaining(0)
			, m_fCriticalTimeRemaining(0)
			, m_fVirusNormalGrowRateEarly(0.0f)
			, m_fVirusNormalGrowRateMedium(0.0f)
			, m_fVirusNormalGrowRateCritical(0.0f)
			, m_fVirusFastGrowRateEarly(0.0f)
			, m_fVirusFastGrowRateMedium(0.0f)
			, m_fVirusFastGrowRateCritical(0.0f)
			, m_fStartDelay(0.0f)
			, m_fCriticalFlashTimeIn(0.0f)
			, m_fCriticalFlashTimeOut(0.0f)
			, m_iBarriersNumHorizontal(0)
			, m_iBarriersNumVertical(0)
			, m_iNumRandomBarriersRemovals(0)
			, m_iNumLastBarrierIncrements(0)
			, m_iNumRandomLastIncrements(0)
			, m_iMaxNumVirusCells(0)
		{
			for (int i = 0; i < eVirusCellAdjacentPos_NUM; i++)
			{
				m_virusAdjPositions.push_back(Vec2(0,0));
			}
		}

		CryFixedArray<Vec2, eVirusCellAdjacentPos_NUM> m_virusAdjPositions;
		Vec2 m_vBarrierToInputAreaPosOffset;
		Vec2 m_vBarrierToVirusPosOffset;
		float m_fMinInputAreaSize;
		float m_fInputAreaExtraSizeX;
		float m_fWidthBetweenControllerButton;
		float m_fBarriersIncrementalDelay;
		float m_fMediumTimeRemaining;
		float m_fCriticalTimeRemaining;
		float m_fVirusNormalGrowRateEarly;
		float m_fVirusNormalGrowRateMedium;
		float m_fVirusNormalGrowRateCritical;
		float m_fVirusFastGrowRateEarly;
		float m_fVirusFastGrowRateMedium;
		float m_fVirusFastGrowRateCritical;
		float m_fStartDelay;
		float m_fCriticalFlashTimeIn;
		float m_fCriticalFlashTimeOut;
		float m_fCriticalFlashAlpha;
		int m_iMaxInputAreas;
		int m_iMaxViruses;
		int m_iNumCodeEntriesToControllerButton;
		int m_iBarriersNumHorizontal;
		int m_iBarriersNumVertical;
		int m_iNumRandomBarriersRemovals;
		int m_iNumLastBarrierIncrements;
		int m_iNumRandomLastIncrements;
		int m_iMaxNumVirusCells;
	};

public:
	// ---------- Singleton static functions ----------
	static inline CDecryptionMinigameSettings& GetInstance()
	{
		if(s_pSingletonInstance == NULL)
		{
			s_pSingletonInstance = new CDecryptionMinigameSettings;
		}
		return *s_pSingletonInstance;
	}

	static void	Destroy()
	{
		SAFE_DELETE(s_pSingletonInstance);
	}
	// ---------- Singleton static functions ----------

	SGeneralSettings m_generalSettings;

protected:
	CDecryptionMinigameSettings()
		: CMinigameSettings()
	{
	}

	virtual bool ReadGeneralSettings(const XmlNodeRef& nodeRef);
	virtual bool CreateMainProgressiveSettings();

	static CDecryptionMinigameSettings*	s_pSingletonInstance;
};

//////////////////////////////////////////////////////////////////////////

#endif // __DECRYPTIONMINIGAME_TYPES_H__
