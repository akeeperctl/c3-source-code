#ifndef __MENUS_STORY_INFO_POPUP_H__
#define __MENUS_STORY_INFO_POPUP_H__

#include "Network/GameNetworkDefines.h"
#include "FrontEnd/WarningsManager.h"
#include "StringUtils.h"
#include "HUD/ControllerButtons.h"
#include "FrontEnd/MinigameFramework/MinigameFrameworkTypes.h"
#include "FrontEnd/FlashFrontEnd.h"

//////////////////////////////////////////////////////////////////////////

struct IFlashVariableObject;
class CDecryptionMinigame;
class CDebugAllowFileAccess;
class CPlayInfo;


//////////////////////////////////////////////////////////////////////////

class CStoryInfoPopup : public ICustomWarningPopUp, public IMinigameEventListener
{
private:

	typedef std::vector<CPlayInfo*> TPlayInfoVec;

	enum EDirtyFlags
	{
		eDF_None = 0,
		eDF_Init = BIT(0),
		eDF_Close = BIT(1),
		eDF_All = 0xFFFF
	};

public:
	CStoryInfoPopup();
	~CStoryInfoPopup();

	// ICustomWarningPopUp
	virtual void InitFromXml(const IItemParamsNode* pXMLParams);
	virtual const char* GetName() { return GetStoryInfoPopupName(); } // Unique name used to identify it
	virtual const char* GetFlashPath() { return m_flashPath.c_str(); }
	virtual THUDWarningId GetID() { return m_id; }

	virtual bool AddWarningPopUp();
	virtual void RemoveWarningPopUp();
	virtual void InitWarningPopUp() {};
	virtual void Update(float frameTime);

	virtual void OnCommand(const char* pCommand, const char* pArgs);
	virtual bool OnInputEvent(const SInputEvent &rInputEvent);
	virtual bool OnInputEventUI(const SInputEvent &rInputEvent);
	virtual bool OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent);
	virtual void OnControlSchemeChanged(const EControlScheme curControlScheme);

	virtual IFlashPlayer* GetFlashPlayer() { return m_pPlayer; }
	// ~ICustomWarningPopUp

	// IMinigameEventListener
	virtual void OnMinigameEvent(const EMinigameEvent event);
	// ~IMinigameEventListener

	void Init(IFlashPlayer* pPlayer);
	void PreDelete();

	static const char* GetStoryInfoPopupName() { return "StoryInfoPopup"; }
	static void Show(const EDatabaseContentType contentType, const char* contentId, const bool bOnCloseReturnToGame = false);
	static void Show();
	static bool ShowAndFocusOnContent(const char* szContentId, const bool bOverrideNeedsUnlocked = false, const bool bOnCloseReturnToGame = false);
	static void SetEncryptedData(const bool bEncrypted) { s_bCurrentEncrypted = bEncrypted; }
	static bool IsDataEncrypted()  { return s_bCurrentEncrypted; }
	static bool HasDelayedShow() { return s_bHasDelayedShow; }
	static void SetCurItemIndex(const int iItemIndex) { s_iCurItemIndex = iItemIndex; }
	static void SetCurScrollPos(const int iScrollPos) { s_iCurScrollPos = iScrollPos; }
	static void SetCurGroupIndex(const int iGroupIndex) { s_iCurGroupIndex = iGroupIndex; }
	static bool IsReloadMenuOnClose() { return s_bReloadMenuOnClose; }
	static void SetFocusContentId(const char* contentId) { s_focusContentId = contentId; }
	static void SetStoredFocusContentId(const char* contentId) { s_storedFocusContentId = contentId; }
	static const char* GetStoredFocusContentId() { return s_storedFocusContentId.c_str(); }

private :

	void InitControllerButtons();
	void Close();

	static CryFixedStringT<64>		s_currentContentId;
	static CryFixedStringT<64>		s_focusContentId; // Child inside s_currentContentId group to focus on
	static CryFixedStringT<64>		s_storedFocusContentId; // Temporarily stored here as possible input later
	static EDatabaseContentType		s_currentContentType;
	static int										s_iCurItemIndex;
	static int										s_iCurScrollPos;
	static int										s_iCurGroupIndex;
	static bool										s_bCurrentEncrypted;
	static bool										s_bHasDelayedShow;
	static bool										s_bReloadMenuOnClose;
	static bool										s_bOnCloseReturnToGame;

	CryFixedStringT<128>					m_flashPath;

	TPlayInfoVec									m_playInfos;

	CControllerButtons						m_button;

	CControllerButtons						m_consoleBtnNavigate;
	CControllerButtons						m_consoleBtnOpenClose;
	CControllerButtons						m_consoleBtnScrollDown;
	CControllerButtons						m_consoleBtnScrollUp;
	CControllerButtons						m_consoleBtnBack;

	THUDWarningId									m_id;

	IFlashVariableObject*					m_containers[eDBCT_NumDatabaseContentGroups];

	IFlashPlayer*									m_pPlayer;
	IFlashVariableObject*					m_pRoot;

	CDebugAllowFileAccess*				m_pSuppressInvalidFileAccesses;

	bool													m_updateOnFirstControlSchemeSwitchDone;
	uint8													m_dirty;
};

//////////////////////////////////////////////////////////////////////////

#endif //__MENUS_STORY_INFO_POPUP_H__
