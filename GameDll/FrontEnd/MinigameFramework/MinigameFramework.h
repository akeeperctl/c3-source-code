#ifndef __MINIGAMEFRAMEWORK_H__
#define __MINIGAMEFRAMEWORK_H__

#include "MinigameFrameworkTypes.h"
#include <CryListenerSet.h>
#include "FrontEnd/FlashFrontEndTypes.h"
#include "IHardwareMouse.h"

struct IFlashPlayer;
struct IFlashVariableObject;

//////////////////////////////////////////////////////////////////////////

class CMinigame
{
public:
	CMinigame();
	virtual ~CMinigame();

	virtual bool Init();
	virtual bool InitFlashResources(IFlashPlayer* pFlashPlayer);
	virtual void Deinit();
	virtual bool InitSettings() = 0;
	virtual void DeinitSettings() = 0;
	virtual void DeinitFlashResources();
	virtual const char* GetName() = 0;
	virtual const char* GetFlashPath() = 0;
	virtual const char* GetLoaderPath() = 0;
	virtual bool OnInputEvent(const SInputEvent &rInputEvent) { return false; }
	virtual bool OnInputEventUI(const SInputEvent &rInputEvent) { return false; }
	virtual bool OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent) { return false; }
	virtual void OnHardwareMouseEvent(int iX,int iY,EHARDWAREMOUSEEVENT eHardwareMouseEvent, int wheelDelta = 0) {}
	virtual void OnControlSchemeChanged(const EControlScheme controlScheme);
	virtual bool OnCommand(const char* command, const char* param);
	virtual void Update(const float fFrameTime) {};
	virtual void Draw() {};
	virtual bool SetMainState(const EMinigameState state);
	virtual void Pause(const bool bPause, const EMinigamePauseReason pauseReason);
	virtual bool IsPaused() const { return m_bPaused; }
	virtual void SetGameStage(const int iStage);
	virtual bool SetDifficulty(const int iDifficulty);
	virtual bool SetDifficultyByKey(const char* szKey);
	virtual bool SetDifficultyByIndex(const int iIndex);
	virtual void SetMinigameInputBlocking(const bool bEnable);

	bool RegisterMinigameEventListener(IMinigameEventListener* pHandler);
	bool UnregisterMinigameEventListener(IMinigameEventListener* pHandler);
	void ClearMinigameEventListeners();
	ILINE bool IsDataLoaded() const { return m_bDataLoaded; }
	ILINE bool IsInited() const { return m_pFlashPlayer != NULL && IsDataLoaded(); }
	ILINE EMinigameState GetGameState() const { return m_gameState; }
	ILINE int GetGameStage() const { return m_iGameStage; }
	CMinigameSettings* GetSettings() const { return m_pSettings; }
	IFlashPlayer* GetFlashPlayer() const { return m_pFlashPlayer; }
	void OnUnload();

protected:
	typedef CListenerSet<IMinigameEventListener*> TMinigameEventListeners;

	virtual void OnWonCompleted();
	virtual void OnLoseCompleted();

	void SendMinigameEvent(const EMinigameEvent event);

	TMinigameEventListeners				m_gameEventListeners;
	CMinigameSettings*						m_pSettings;
	IFlashPlayer*									m_pFlashPlayer;
	IFlashVariableObject*					m_pRoot;
	EMinigameState								m_gameState;
	EControlScheme								m_curControlScheme;
	int 													m_iGameStage;
	int														m_iPauseReasons;
	bool													m_bDataLoaded;
	bool													m_bPaused;
};

//////////////////////////////////////////////////////////////////////////

#endif // __MINIGAMEFRAMEWORK_H__
