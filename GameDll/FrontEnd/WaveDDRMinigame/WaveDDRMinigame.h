#ifndef __WAVEDDRMINIGAME_H__
#define __WAVEDDRMINIGAME_H__

#include "FrontEnd/MinigameFramework/MinigameFramework.h"
#include "WaveDDRMinigameTypes.h"
#include "FrontEnd/DecryptionMinigame/DecryptionMinigameTypes.h"
#include <IFlashPlayer.h>
#include "IForceFeedbackSystem.h"

class CWaveDDRMinigameSettings;
class CDecryptionMinigameInputArea;

//////////////////////////////////////////////////////////////////////////

class CWaveDDRMinigame : public CMinigame
{
public:
	CWaveDDRMinigame();
	virtual ~CWaveDDRMinigame();

	// CMinigame
	virtual bool InitFlashResources(IFlashPlayer* pFlashPlayer);
	virtual void Deinit();
	virtual bool InitSettings();
	virtual void DeinitSettings();
	virtual void DeinitFlashResources();
	virtual const char* GetName() { return WAVEDDRMINIGAME_NAME; }
	virtual const char* GetFlashPath() { return WAVEDDRMINIGAME_FLASHPATH; }
	virtual const char* GetLoaderPath() { return WAVEDDRMINIGAME_LOADERPATH; }
	virtual bool OnInputEvent(const SInputEvent &rInputEvent);
	virtual bool OnInputEventUI(const SInputEvent &rInputEvent);
	virtual bool OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent);
	virtual void OnControlSchemeChanged(const EControlScheme controlScheme);
	virtual bool OnCommand(const char* command, const char* param);
	virtual void Update(const float fFrameTime);
	virtual void Draw();
	virtual bool SetMainState(const EMinigameState state);
	virtual void SetGameStage(const int iStage);
	virtual bool SetDifficultyByKey(const char* szKey);
	// ~CMinigame

	CWaveDDRMinigameSettings* GetDerivedSettings() const { return m_pDerivedSettings; }
	void DeinitSectionFlashElements();
	bool InitForceFeedbackFx();

private:
	enum ELinesState
	{
		eLinesState_None = 0,
		eLinesState_Showing,
	};

	enum ESectionLinePos
	{
		eSectionLinePos_NanoboxCenter,
		eSectionLinePos_Left,
		eSectionLinePos_Right,
	};

	struct SFlashLineData
	{
		SFlashLineData()
			: m_pLinePoint(NULL)
			, m_linePointPos(0.0f, 0.0f)
		{
		}
		
		bool Init(IFlashPlayer* pFlashPlayer, const char* szPath);
		void Deinit();

		ILINE const Vec2& UpdateLinePointPos()
		{
			SFlashDisplayInfo info;
			CRY_ASSERT(m_pLinePoint);
			m_pLinePoint->GetDisplayInfo(info);
			m_linePointPos.x = info.GetX();
			m_linePointPos.y = info.GetY();
			return m_linePointPos;
		}

		IFlashVariableObject* m_pLinePoint;
		Vec2									m_linePointPos;
	};

	enum ESectionState
	{
		eSectionState_NotCompleted,
		eSectionState_Completed,
		eSectionState_Interacting,
		eSectionState_LockingOn,
		eSectionState_FailedLockingOn,
	};

	struct SWaveDDRMinigameSectionData
	{
		SWaveDDRMinigameSectionData()
			: m_nanoBoxPos(0.0f,0.0f)
			, m_rootPos(0.0f, 0.0f)
			, m_pSectionRoot(NULL)
			, m_pTarget(NULL)
			, m_pNanobox(NULL)
			, m_fOrigNanoboxPosY(0.0f)
			, m_fOrigTargetWidth(0.0f)
			, m_sectionState(eSectionState_NotCompleted)
		{
		}

		SFlashLineData				m_linePointLeft;
		SFlashLineData				m_linePointRight;
		Vec2									m_nanoBoxPos;
		Vec2									m_rootPos;
		IFlashVariableObject*	m_pSectionRoot;
		IFlashVariableObject*	m_pTarget;
		IFlashVariableObject*	m_pNanobox;
		float									m_fOrigNanoboxPosY;
		float									m_fOrigTargetWidth; // Cached due to componensate for flash width error from large target element
		ESectionState					m_sectionState;
	};

	typedef std::vector<SWaveDDRMinigameSectionData> TSectionsFlashData;

	void UpdateLineDrawing(const float fFrameTime);
	void UpdateLines(const bool bForce = false);
	void UpdateLine(SFlashLineData& sourceLineData, SFlashLineData& targetLineData, const Vec2& vStartPos, const Vec2& vEndPos);
	void UpdateLine(SFlashLineData& sourceLineData, const Vec2& vStartPos, const Vec2& vEndPos);
	const Vec2& GetLinePosFromSectionData(SWaveDDRMinigameSectionData& sectionData, const ESectionLinePos sectionLinePos );
	void SetHelperMsg(const char* szMsg);
	void CompleteCurrentSection();
	void EnableScreenEffects(const bool bEnable);
	void SetMachineLearningData();
	void SetTarget(const int iTargetSectionNum, const char* szFuncName, const float fInterpolationTime);

	TDecryptionMinigameCode							m_nextCodeStr;
	TDecryptionMinigameCodeSubs					m_nextCodeSubArray;

	TInteractiveMsgLocalizedStr					m_msgLocalized;
	TInteractiveMsgStr									m_msg;
	SInteractiveMsgSpecialParseKeyData	m_specialParseKeyData;
	SInteractiveMsgFlashObjects					m_msgObjects;

	TAutoCompleteOrder			m_autoCompleteOrder;
	TPlayOrder							m_playOrder;
	TSectionsFlashData			m_sectionsFlashData;

	CWaveDDRMinigameSettings*	m_pDerivedSettings;
	IFlashVariableObject*		m_pSectionsRoot;
	IFlashVariableObject*		m_pMoviePlayer;
	IFlashVariableObject*		m_pWarningMC;
	CProgressiveSettingsCollectionEntry* m_pWorldDifficultySettings;
	float										m_fCurUpdateTime;
	float										m_fCurLineUpdateTime;
	float										m_fTotalRemainingTime;
	float										m_fLineDrawStartTime;
	float										m_fFailedLockOnStartTime;
	float										m_fLockOnStartTime;
	float										m_fHackingModuleProgress;

	ForceFeedbackFxId				m_fxIdHackingLossImminent;
	ForceFeedbackFxId				m_fxIdHackingFreqCurrentlyAligned;
	ForceFeedbackFxId				m_fxIdHackingLockonFailed;
	ForceFeedbackFxId				m_fxIdHackingLockonSucceeded;
	int											m_iCurSection;
	int											m_iNumSections;
	int											m_iLineDrawStage;
	ELinesState							m_linesState;
	bool										m_bShowedLossImminentWarning;
	bool										m_bWaveMovieShowing;
	bool										m_bWaveSectionsUpdating;
	bool										m_bHackingPerkActive;
	bool										m_bHackingPerkMaximumMode;
};

//////////////////////////////////////////////////////////////////////////

#endif // __WAVEDDRMINIGAME_H__
