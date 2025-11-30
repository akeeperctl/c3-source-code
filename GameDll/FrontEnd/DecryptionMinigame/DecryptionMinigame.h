#ifndef __DECRYPTIONMINIGAME_H__
#define __DECRYPTIONMINIGAME_H__

#include "FrontEnd/MinigameFramework/MinigameFramework.h"
#include "FrontEnd/FlashFrontEndTypes.h"
#include "FrontEnd/DecryptionMinigame/DecryptionMinigameTypes.h"

#define DECRYPTIONMINIGAME_INPUTAREA_NUMINITIALCODESUBS 15

struct IFlashPlayer;
struct IFlashVariableObject;
class CDecryptionMinigameSettings;
class CDecryptionMinigameInputArea;
class CDecryptionMinigameBarriers;
class CDecryptionMinigameViruses;

//////////////////////////////////////////////////////////////////////////

class CDecryptionMinigame : public CMinigame
{
public:
	CDecryptionMinigame();
	virtual ~CDecryptionMinigame();

	// CMinigame
	virtual bool InitFlashResources(IFlashPlayer* pFlashPlayer);
	virtual void Deinit();
	virtual bool InitSettings();
	virtual void DeinitSettings();
	virtual void DeinitFlashResources();
	virtual const char* GetName() { return DECRYPTIONMINIGAME_NAME; }
	virtual const char* GetFlashPath() { return DECRYPTIONMINIGAME_FLASHPATH; }
	virtual const char* GetLoaderPath() { return DECRYPTIONMINIGAME_LOADERPATH; }
	virtual bool OnInputEventUI(const SInputEvent &rInputEvent);
	virtual bool OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent);
	virtual void OnControlSchemeChanged(const EControlScheme controlScheme);
	virtual bool OnCommand(const char* command, const char* param);
	virtual void Update(const float fFrameTime);
	virtual bool SetMainState(const EMinigameState state);
	virtual void SetGameStage(const int iStage);
	virtual bool SetDifficultyByKey(const char* szKey);
	virtual void SetMinigameInputBlocking(const bool bEnable);
	// ~CMinigame

	CDecryptionMinigameSettings* GetDerivedSettings() const { return m_pDerivedSettings; }

private:
	typedef std::list<CDecryptionMinigameInputArea*> TActiveInputAreas;
	typedef std::list<CDecryptionMinigameInputArea*> TFreeInputAreas;

	enum ECodeStart
	{
		eCodeStart_1 = 0,
		eCodeStart_2,
		eCodeStart_3,
		eCodeStart_4,
		eCodeStart_NUM,
	};

	void ClearInputAreas();
	void OnInputAreaComplete(CDecryptionMinigameInputArea* pInputArea);
	bool HasFreeInputArea() const { return m_freeInputAreas.size() > 0; }
	CDecryptionMinigameInputArea* GetNextInputArea();
	CDecryptionMinigameInputArea* GetAndActivateNextInputArea();
	CDecryptionMinigameInputArea* GetInputAreaByDataIndex(const int iDataIndex);
	void SetSelectedInputArea(CDecryptionMinigameInputArea* pInputArea);
	int GetNextCodeComplexity(const EDecryptionMinigameVirusType virusType) const;
	float GetTimeFromCodeComplexity(const int iCodeComplexity, const EDecryptionMinigameVirusType virusType) const;
	const wchar_t* GetNextCode(const int iCodeComplexity);
	const TDecryptionMinigameCodeSubs& GetNextCodeSubs(const int iCodeComplexity, const TDecryptionMinigameCode& code);
	wchar_t GetNextStartingCodeChar() const;
	void SetCurrentGlobalComplexity(const int iValue) { m_iCurrentGlobalComplexity = iValue; }
	int GetCurrentGlobalComplexity() const { return m_iCurrentGlobalComplexity; }
	wchar_t GetCodeChar(const ECodeStart codeStart) const;
	EDecryptionMinigameCodeSub GetCodeSubFromCodeChar(const wchar_t codeChar) const;
	float GetNextNormalVirusSpawnTime() const;
	float GetNextFastVirusSpawnTime() const;
	float GetNextMultipleVirusSpawnTime() const;
	bool SpawnVirus(const EDecryptionMinigameVirusType virusType);

	TDecryptionMinigameCode				m_nextCodeStr;
	TDecryptionMinigameCodeSubs		m_nextCodeSubArray;
	TActiveInputAreas							m_activeInputAreas;
	TFreeInputAreas								m_freeInputAreas;
	CDecryptionMinigameBarriers*	m_pBarriers;
	CDecryptionMinigameViruses*		m_pViruses;
	CDecryptionMinigameInputArea*	m_pSelectedInputArea;
	CDecryptionMinigameSettings*	m_pDerivedSettings;
	float													m_fCurUpdateTime;
	float													m_fNextVirusSpawnTime;
	float													m_fNextFastVirusSpawnTime;
	float													m_fNextMultipleVirusSpawnTime;
	int														m_iNumVirusesKilled;
	int														m_iCurrentGlobalComplexity;
	bool													m_bDataLoaded;
	bool													m_bStarted;
};

//////////////////////////////////////////////////////////////////////////

#endif // __DECRYPTIONMINIGAME_H__
