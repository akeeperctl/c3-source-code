#ifndef __HUDWARNINGSMANAGER_H__
#define __HUDWARNINGSMANAGER_H__


//////////////////////////////////////////////////////////////////////////


#include "IFlashPlayer.h"
#include "IHardwareMouse.h"
#include "StringUtils.h"
#include "FrontEnd/FrontEndInput.h"
#include "FrontEnd/FlashFrontEndTypes.h"

#include "Network/GameNetworkDefines.h"

//////////////////////////////////////////////////////////////////////////


struct IFlashPlayer;
class CMatchInvitePopupWidget;

//////////////////////////////////////////////////////////////////////////

#define INVALID_WARNING_INSTANCE_INDEX -1

enum EWarningFlags
{
	eWarningFlag_None				= 0,
	eWarningFlag_PauseGame	= BIT(0),
	eWarningFlag_PauseMusic	= BIT(1),
	eWarningFlag_Default		= eWarningFlag_PauseGame,
	eWarningFlag_All				= 0xFF
};

struct SHUDWarning
{
	SHUDWarning()
		: m_title("")
		, m_message("")
		, m_btnA("")
		, m_btnAreturn("")
		, m_btnB("")
		, m_btnBreturn("")
		, m_btnX("")
		, m_btnXreturn("")
		, m_btnY("")
		, m_btnYreturn("")
		, m_icon("empty")
		, m_color("red")
		, m_priority(0)
		, m_timer(0)
		, m_numFramesToDefer(0)
		, m_showError(false)
		, m_overrideAudio(true)
	{
	}

	void GetMemoryUsage(ICrySizer *pSizer) const{}

	THUDWarningId				m_id;

#ifndef _RELEASE
	string m_debugIdName;	// Only used by menu_addWarning console cmd
#endif

	string m_title;
	string m_message;

	CCryName m_btnA;
	CCryName m_btnAreturn;

	CCryName m_btnB;
	CCryName m_btnBreturn;

	CCryName m_btnX;
	CCryName m_btnXreturn;

	CCryName m_btnY;
	CCryName m_btnYreturn;

	CCryName m_icon;
	CCryName m_color;

	int									m_priority;
	int									m_timer;
	int									m_numFramesToDefer; // some warnings need to defer so other higher priority warnings can be received 

	bool								m_showError;
	bool								m_overrideAudio;
};



struct SHUDWarningInstance
{
	SHUDWarningInstance()
		: m_pListener(NULL)
		, m_pPlayer (NULL)
		, m_priority(0)
		, m_btnAIdx(INVALID_WARNING_INSTANCE_INDEX)
		, m_btnBIdx(INVALID_WARNING_INSTANCE_INDEX)
		, m_btnXIdx(INVALID_WARNING_INSTANCE_INDEX)
		, m_btnYIdx(INVALID_WARNING_INSTANCE_INDEX)
	{
	}

	bool operator ==( const SHUDWarningInstance& compare ) const
	{
		return m_priority == compare.m_priority;
	}

	bool operator <( const SHUDWarningInstance& compare ) const
	{
		return m_priority < compare.m_priority;
	}

	void GetMemoryUsage(ICrySizer *pSizer) const{}

public :

	THUDWarningId					m_id;
	IGameWarningsListener*	m_pListener;
	IFlashPlayer*					m_pPlayer;
	int										m_priority;

	int										m_btnAIdx;
	int										m_btnBIdx;
	int										m_btnXIdx;
	int										m_btnYIdx;
};

struct SHUDWarningDeferred
{
	SHUDWarningDeferred()
	{
		Clear();
	}

	void Clear()
	{
		Set(0, NULL, L"", eWarningFlag_None, 0);
	}

	void Set(
		THUDWarningId inId, 
		IGameWarningsListener *inListener, 
		const wchar_t* inParamMessage, 
		const uint8 inFlags, 
		const int inFramesToDefer)
	{
		m_id = inId;
		m_pListener = inListener;
		m_paramMessage = inParamMessage;
		m_flags = inFlags;
		m_framesLeft = inFramesToDefer;
	}

	THUDWarningId m_id;
	IGameWarningsListener* m_pListener;
	wstring m_paramMessage;
	uint8 m_flags;
	int		m_framesLeft;
};

//////////////////////////////////////////////////////////////////////////

struct ICustomWarningPopUp
{
	virtual ~ICustomWarningPopUp() {}
	virtual void InitFromXml(const IItemParamsNode* pXMLParams) = 0;
	virtual const char* GetName() = 0; // Unique name used to identify it
	virtual const char* GetFlashPath() = 0;
	virtual THUDWarningId GetID() = 0;

	virtual bool AddWarningPopUp() = 0;
	virtual void RemoveWarningPopUp() = 0;
	virtual void InitWarningPopUp() = 0;
	virtual void Update(float frameTime) = 0;
	virtual void Draw() {}

	virtual void OnCommand(const char* pCommand, const char* pArgs) = 0;
	virtual bool OnInputEvent(const SInputEvent &rInputEvent) = 0;
	virtual bool OnInputEventUI(const SInputEvent &rInputEvent) = 0;
	virtual bool OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent) = 0;
	virtual void OnControlSchemeChanged(const EControlScheme curControlScheme) = 0;

	virtual bool IsUseGrabInputAndPause() const { return true; };
	virtual bool IsUseWarningScreenDarken() const { return true; };

	virtual IFlashPlayer* GetFlashPlayer() = 0;
};


//////////////////////////////////////////////////////////////////////////


class CWarningsManager : public IFSCommandHandler, IHardwareMouseEventListener
{
private:

	typedef std::vector<SHUDWarning> TWarnings;
	typedef std::vector<SHUDWarningInstance> TWarningsStack;
	typedef std::vector<THUDWarningId> TRemoveSchedule;
	typedef std::vector<IFlashPlayer*> TFlashPlayerInstances;
	typedef std::vector<ICustomWarningPopUp*> TCustomWarningPopUps;

public:

	CWarningsManager();
	virtual ~CWarningsManager();

	// IHardwareMouseEventListener
	virtual void OnHardwareMouseEvent(int iX,int iY, EHARDWAREMOUSEEVENT eHardwareMouseEvent, int wheelDelta = 0);
	// ~IHardwareMouseEventListener

	// IFSCommandHandler
	virtual void HandleFSCommand(const char* pCommand, const char* pArgs, void* pUserData = 0);
	// ~IFSCommandHandler


	virtual void Update	(float frameTime);
	void Draw		(bool bAllowLockless, bool drawFriendsWidget = true);

	void UpdateResolution(const int renderWidth, const int renderHeight);
	void ProcessRemoveList();
	void CheckRemoveCustomPopup(bool bForceRemove);

	bool OnInputEvent(const SInputEvent &rInputEvent);
	bool OnInputEventUI(const SInputEvent &rInputEvent);
	void OnControlSchemeChanged(const EControlScheme controlScheme);

	bool OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent);

	bool IsActive() const;

	THUDWarningId AddWarning(const char* stringId, const char* paramMessage, IGameWarningsListener* pListener, uint8 flags = eWarningFlag_Default)
	{
		if (gEnv->IsDedicated())
		{
			CryLog("Dedicated trying to AddWarning '%s' param '%s', ignoring.", stringId?stringId:"<null>", paramMessage?paramMessage:"<null>");
			return 0;
		}
		
#ifndef _RELEASE
		CryLog("WarningsManager::AddWarning '%s' param '%s'", stringId?stringId:"<null>", paramMessage?paramMessage:"<null>");
#endif

		return AddWarning(GetWarningId(stringId), pListener, paramMessage, flags);
	}

	THUDWarningId AddWarning(const char* stringId, IGameWarningsListener* pListener, uint8 flags = eWarningFlag_Default)
	{
		if (gEnv->IsDedicated())
		{
			CryLog("Dedicated trying to AddWarning '%s', ignoring.", stringId?stringId:"<null>");
			return 0;
		}
	
#ifndef _RELEASE
		CryLog("WarningsManager::AddWarning '%s'", stringId?stringId:"<null>");
#endif

		return AddWarning(GetWarningId(stringId), pListener, NULL, flags);
	}

	THUDWarningId AddInputFieldWarning(const char* stringId, IGameWarningsListener* pListener, uint32 maxCharacters, const char* defaultText=NULL, const char* restrictChars=NULL, bool isPassword=false);

	bool RemoveWarning(const char* stringId)
	{
		return RemoveWarning(GetWarningId(stringId));
	}

	bool RemoveWarningImmediate(const char* stringId)
	{
		return RemoveWarningImmediate(GetWarningId(stringId));
	}

	bool RemoveWarningImmediate(const THUDWarningId id);

	bool IsWarningActive(const THUDWarningId id) const;

	THUDWarningId GetWarningId(const char* stringId) const;

	bool RemoveWarning(const THUDWarningId id);
	THUDWarningId AddWarning(const THUDWarningId id, IGameWarningsListener* pListener, const char *paramMessage = NULL, uint8 flags = eWarningFlag_Default, bool isDeferredAdd=false);
	THUDWarningId AddWarningUTF8(const THUDWarningId id, IGameWarningsListener* pListener, const char *paramMessage = NULL, uint8 flags = eWarningFlag_Default, bool isDeferredAdd=false);
	THUDWarningId AddWarningWStr(const THUDWarningId id, IGameWarningsListener* pListener, const wchar_t* paramMessage = NULL, uint8 flags = eWarningFlag_Default, bool isDeferredAdd=false);
	void UpdateWarningParam(const THUDWarningId id, const char *paramMessage);

	ICustomWarningPopUp* AddCustomWarningPopUp(const char* pCustomWarningName);
	void RemoveCustomWarningPopUp(const char* pCustomWarningName/*=NULL*/);
	bool IsCustomWarningActive(const char* pWarningName) const ;

	void ClearCurrentWarnings(bool forceClearAll);
	void ClearCurrentWarningsWithExceptions(const THUDWarningId exceptions[], const int numExceptions, const bool forceClearAllOthers);
	void RemoveCustomPopupWithExceptions(const THUDWarningId exceptions[], const int numExceptions);

	void LoadWarnings();
	void InitPopupFlashPlayerInstance(IFlashPlayer* pPlayer);

	void PreloadWarnings();
	
	void GetMemoryUsage( ICrySizer *pSizer ) const;

#ifndef _RELEASE
	int Debug_GetNumWarnings() const { return m_warnings.size(); }
	const char* Debug_GetWarningFromIndex(const int index) const { return m_warnings.at(index).m_debugIdName.c_str(); }
#endif

	void CancelCallbacks(IGameWarningsListener *pListener);
	CMatchInvitePopupWidget *GetMatchInvitePopup() { return m_pMatchInvitePopup; }

private:

	const SHUDWarning* GetWarning(const THUDWarningId id) const;
	const SHUDWarningInstance* GetWarningInstance(const THUDWarningId id) const;
	void DeleteWarning(const THUDWarningId id);
	void AddButtonToFlash(IFlashPlayer *pFlashPlayer, const wchar_t *pCaption, const char *pReturn, const char *pPadIcon, const int curIndex, const int totalButtons, const int buttonTextOffset, const bool isInputOk);
	const char* GetButtonAssetnameFromButtonIndex(const int buttonIndex);

	IFlashPlayer* GetCurrentFlashPlayer();

	void DrawPopupInstance(IFlashPlayer* pPlayer, const bool allowLockless) const;

	void GrabInputAndPause(bool overrideAudio);
	void FreeInputIfDone(bool overrideAudio);
	void PauseMusic();
	void SetMouseEnabled(const bool enable);

	void ReleaseCustomWarnings();

private:

	CryCriticalSection						m_oCS;

	TWarnings             m_warnings;			// Standard warnings
	TCustomWarningPopUps  m_customWarnings;		// Custom warnings - PC Friends, Quick Squad
	TWarningsStack        m_stack;
	SHUDWarningDeferred   m_deferredWarning;	// contains a single warning that's been deferred
	TRemoveSchedule       m_remove;
	TFlashPlayerInstances m_warningFlashPlayers;
	CFrontEndInput        m_input;
	THUDWarningId         m_infoPopupId;
	ICustomWarningPopUp*  m_pCurrentCustomWarning;

	CMatchInvitePopupWidget* m_pMatchInvitePopup;

	int										m_lastRenderWidth;
	int										m_lastRenderHeight;

	float									m_previousGameSFXVolume;
	bool                  m_wasPaused;
	bool									m_musicPaused;
	bool                  m_inputLocked;
	bool                  m_removeCustomPopup;
	bool									m_mouseEnabled;
};


//////////////////////////////////////////////////////////////////////////

#endif

