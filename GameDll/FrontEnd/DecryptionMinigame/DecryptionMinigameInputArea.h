#ifndef __DECRYPTIONMINIGAME_INPUTAREA_H__
#define __DECRYPTIONMINIGAME_INPUTAREA_H__

#include "FrontEnd/DecryptionMinigame/DecryptionMinigameTypes.h"
#include "HUD/ControllerButtons.h"

//////////////////////////////////////////////////////////////////////////

class CDecryptionMinigameInputArea
{
public:
	enum EInputAreaState
	{
		eInputAreaState_None = 0,
		eInputAreaState_Running,
		eInputAreaState_RunningSelected,
		eInputAreaState_Failure,
		eInputAreaState_Complete,
	};

	enum EInputAreaVisualState
	{
		eInputAreaVisualState_None = 0,
		eInputAreaVisualState_Early,
		eInputAreaVisualState_Medium,
		eInputAreaVisualState_Critical,
		eInputAreaVisualState_Failure,
		eInputAreaVisualState_Complete,
	};

public:
	CDecryptionMinigameInputArea()
		: m_code(L"")
		,	m_pFlashPlayer(NULL)
		, m_pCodeSubsNotEnteredRoot(NULL)
		, m_pCodeSubsEnteredRoot(NULL)
		, m_state(eInputAreaState_None)
		, m_visualState(eInputAreaVisualState_Early)
		, m_fTotalTime(0.0f)
		, m_fCurTime(0.0f)
		, m_fWidthBetweenControllerButton(0.0f)
		, m_fMediumTimeRemaining(0.0f)
		, m_fCriticalTimeRemaining(0.0f)
		, m_fCurFlashTime(0.0f)
		, m_iNumCodeEntriesToControllerButton(0)
		, m_iCurCodePos(0)
		,	m_iCurCodeSubPos(0)
		,	m_iDataIndex(0)
		, m_bFlashedIn(true)
	{
	}
	~CDecryptionMinigameInputArea();

	bool Init(const int iDataIndex, IFlashPlayer* pFlashplayer, const char* szRootPath, const char* szInputAreaRoot, const int iNumCodeSubs);
	void Deinit();
	bool OnInputEventUI(const SInputEvent &rInputEvent);
	bool OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent);
	void OnControlSchemeChanged(const EControlScheme controlScheme);
	void Update(const float fFrameTime);
	void SetState(const EInputAreaState state);
	ILINE EInputAreaState GetState() const { return m_state; }
	void SetVisualState(const EInputAreaVisualState state, bool bForce = false);
	ILINE EInputAreaVisualState GetVisualState() const { return m_visualState; }
	bool Set(const wchar_t* szCode, const TDecryptionMinigameCodeSubs& codeSubs, const Vec2& curPos, const float fTime);
	void Reset();
	ILINE int GetDataIndex() const { return m_iDataIndex; }
	ILINE float GetCurTime() const { return m_fCurTime; }
	ILINE float GetTotalTime() const { return m_fTotalTime; }
	ILINE const CDecryptionMinigameBarrierIndices& GetIndices() const { return m_indices; }
	ILINE wchar_t GetCodeStart() const { return m_code.at(0); }

	ILINE void SetIndices(const CDecryptionMinigameBarrierIndices& indices) { m_indices = indices; }

	void SetWidthBetweenControllerButton(const float fWidthBetweenControllerButton) { m_fWidthBetweenControllerButton = fWidthBetweenControllerButton; }
	void SetMediumTimeRemaining(const float fMediumTimeRemaining) { m_fMediumTimeRemaining = m_fMediumTimeRemaining; }
	void SetCriticalTimeRemaining(const float fCriticalTimeRemaining) { m_fCriticalTimeRemaining = fCriticalTimeRemaining; }
	void SetNumCodeEntriesToControllerButton(const int iNumCodeEntriesToControllerButton) { m_iNumCodeEntriesToControllerButton = iNumCodeEntriesToControllerButton; }

private:
	struct SCommonInputAreaControls
	{
		SCommonInputAreaControls()
		: m_pRoot(NULL)
		, m_pInputCodeEntered(NULL)
		, m_pInputCodeNotEntered(NULL)
		, m_pProgressBar(NULL)
		, m_pArrow_GFX(NULL)
		, m_pBackground_GFX(NULL)
		{
		}

		IFlashVariableObject*	m_pRoot;
		IFlashVariableObject*	m_pInputCodeEntered;
		IFlashVariableObject*	m_pInputCodeNotEntered;
		IFlashVariableObject*	m_pProgressBar;
		IFlashVariableObject*	m_pArrow_GFX;
		IFlashVariableObject*	m_pBackground_GFX;
	};

	struct SCodeSub
	{
		SCodeSub()
			: m_pCodeSubEnteredRoot(NULL)
			, m_pCodeSubNotEnteredRoot(NULL)
			, m_pActionStr(NULL)
		{
		}

		CControllerButtons		m_codeSubEnteredButton;
		CControllerButtons		m_codeSubNotEnteredButton;
		IFlashVariableObject* m_pCodeSubEnteredRoot;
		IFlashVariableObject* m_pCodeSubNotEnteredRoot;
		const char*						m_pActionStr; // Points to created strs in gameactions
	};

	typedef std::vector<SCodeSub*> TActiveCodeSubs;
	typedef std::list<SCodeSub*> TFreeCodeSubs;

	bool InitCodeSubs(IFlashPlayer* pFlashplayer, const char* szRootPath, const char* szInputAreaRoot, const int iNumCodeSubs);
	SCodeSub* InitCodeSub(CryFixedStringT<DECRYPTIONMINIGAME_FORMATSTRLENGTH>& formatPath, const char* szRootPath, const char* szInputAreaRoot);
	void DeInitCodeSubs();
	void ClearCodeSubs();
	SCodeSub* GetNextActiveCodeSub();
	bool IsRawInputMatchCode(const SInputEvent &rInputEvent);
	bool IsRawInputMatchKeyName(const SInputEvent &rInputEvent);
	void InputCodeFromRawInput(const SInputEvent &rInputEvent);
	bool IsActionInputMatchCodeSub(const char* szAction);
	void InputCodeFromCodeSub(const char* szAction);
	void InputCode(const int iNumToAdvance);
	void InputCodeSub();
	void SetInputAreaAlpha(const float fAlpha);

	CryFixedWStringT<DECRYPTIONMINIGAME_MAXCODELENGTH> m_code;
	SCommonInputAreaControls	m_codeOnlyArea;
	SCommonInputAreaControls	m_codeWithSubArea;
	TActiveCodeSubs						m_activeCodeSubs;
	TFreeCodeSubs							m_freeCodeSubs;
	CDecryptionMinigameBarrierIndices m_indices;
	IFlashPlayer*							m_pFlashPlayer;
	IFlashVariableObject*			m_pCodeSubsNotEnteredRoot;
	IFlashVariableObject*			m_pCodeSubsEnteredRoot;
	EInputAreaState						m_state;
	EInputAreaVisualState			m_visualState;
	float											m_fTotalTime;
	float											m_fCurTime;
	float											m_fWidthBetweenControllerButton;
	float											m_fMediumTimeRemaining;
	float											m_fCriticalTimeRemaining;
	float											m_fCurFlashTime;
	int												m_iNumCodeEntriesToControllerButton;
	int												m_iCurCodePos;
	int												m_iCurCodeSubPos;
	int												m_iDataIndex;
	bool											m_bFlashedIn;
};

//////////////////////////////////////////////////////////////////////////

#endif // __DECRYPTIONMINIGAME_INPUTAREA_H__
