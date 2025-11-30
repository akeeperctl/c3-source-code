#ifndef __MINIGAME_MANAGER_H__
#define __MINIGAME_MANAGER_H__

#include "FrontEnd/MinigameFramework/MinigameFrameworkTypes.h"
#include "FrontEnd/FlashFrontEndTypes.h"
#include "FrontEnd/MinigameFramework/MinigameFramework.h"

//////////////////////////////////////////////////////////////////////////

struct IFlashVariableObject;

//////////////////////////////////////////////////////////////////////////

class CMinigameManager : public IMinigameEventListener
{
private:

public:
	CMinigameManager();
	~CMinigameManager();

	// IMinigameEventListener
	virtual void OnMinigameEvent(const EMinigameEvent event);
	// ~IMinigameEventListener

	bool Init();
	void Deinit();
	bool AddMinigame(CMinigame* pMinigame);
	void PreloadGameTypeResources(const bool bMultiplayer);
	bool LoadData();
	void UnloadData();
	void PreDelete();

	bool LoadMinigame(const char* szMinigameName, IFlashPlayer* pFlashPlayer, const char* szCustomLoaderObjectPath = 0, bool bUnloadOnWinLoss = true );
	void UnloadMinigame();
	void Pause(const bool bPause, const EMinigamePauseReason pauseReason);
	bool IsPaused() const;

	bool OnInputEvent(const SInputEvent &rInputEvent);
	bool OnInputEventUI(const SInputEvent &rInputEvent);
	bool OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent);
	void OnHardwareMouseEvent(int iX,int iY,EHARDWAREMOUSEEVENT eHardwareMouseEvent, int wheelDelta = 0);
	void OnControlSchemeChanged(const EControlScheme controlScheme);
	bool OnCommand(const char* command, const char* param);
	void Update(const float fFrameTime);
	void Draw();

	ILINE CMinigame* GetMinigame() const { return m_pMinigame; }
	ILINE const char* GetMinigameName() const { return m_pMinigame != NULL ? m_pMinigame->GetName() : NULL; }
	ILINE bool IsMinigameActive() const { return m_pMinigame != NULL && m_pMinigame->GetGameState() != eMinigameState_None; }
	ILINE bool IsMinigameUnloading() const { return m_bUnloading; }

private:	
	typedef std::map<TMinigameNameStr, CMinigame*> TMinigames;
	TMinigames							m_minigames;
	CMinigame*							m_pMinigame;
	IFlashVariableObject*		m_pLoaderObject;
	bool										m_bUnloading; // Need to wait a frame since game could end from a fscommand which would crash
	bool										m_bUnloadMinigameOnWinLoss;
};

//////////////////////////////////////////////////////////////////////////

#if !defined(_RELEASE)
static void CmdUnloadMinigame(IConsoleCmdArgs* pArgs);
static void CmdReloadMinigame(IConsoleCmdArgs* pArgs);
static void CmdPlayMinigame(IConsoleCmdArgs* pArgs);
static void ReloadMinigame();
#endif //!defined(_RELEASE)

//////////////////////////////////////////////////////////////////////////

#endif //__MINIGAME_MANAGER_H__
