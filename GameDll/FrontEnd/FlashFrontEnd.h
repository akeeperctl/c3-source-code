#ifndef __FLASHFRONTEND_H__
#define __FLASHFRONTEND_H__

//////////////////////////////////////////////////////////////////////////

#include "ISystem.h"
#include "IGameFramework.h"
#include "IHardwareMouse.h"
#include "ILevelSystem.h"
#include "IInput.h"
#include "Audio/AudioSignalPlayer.h"
#include "IFlashPlayer.h"
#include "FrontEnd/FlashFrontEndTypes.h"
#include "FrontEnd/FrontEndParser.h"
#include "FrontEnd/FrontEndVideo.h"
#include "FrontEnd/FrontEndScreenFader.h"
#include "FrontEnd/FrontEndInput.h"
#include "FrontEnd/FrontEndKeyBindings.h"
#include "FrontEnd/FrontEndPopUpMenu.h"
#include "WarningsManager.h"
#include "IPlatformOS.h"
#include "Utility/GameSerialKeyFileUtils.h"
#include "Network/GameNetworkDefines.h" // for IMPLEMENT_PC_BLADES
#include "PlayerPlugin_ScoreRewards.h" // SScoreRewardTableEntry
#include "Network/Lobby/SessionNames.h"
#include "Multiplayer/ChallengesBarPopulator.h"
#include "ErrorHandling.h"


//////////////////////////////////////////////////////////////////////////

class CMPMenuHub;
class CPadButtonsDisplay;
class CFriendsOverviewWidget;
class CFrontEndAudio;
class CMenuScreenManager;
class CMinigameManager;
struct IFlashVariableObject;

struct IMenuScreenListener;

//////////////////////////////////////////////////////////////////////////

enum EScheduledTask
{
	eSchedule_None																					= 0,
	eSchedule_Back																					= BIT(0),
	eSchedule_GoBackTo																			= BIT(1),
	eSchedule_GoTo																					= BIT(2),
	eSchedule_Clear																					= BIT(3),
	eSchedule_Initialize																		= BIT(4),
	eSchedule_Reload																				= BIT(5),
	eSchedule_Quit																					= BIT(6),
	eSchedule_SwitchGame																		= BIT(7),
	eSchedule_AbortCutScene																	= BIT(8),
	eSchedule_GoToClear																			= BIT(9),
	eSchedule_RefreshCurrentScreen													= BIT(10),
	eSchedule_InitSystemResources														= BIT(11),
	eSchedule_DeferredWeaponCustomization										= BIT(12),
	eSchedule_ApplyPendingOptionChanges											= BIT(13),
	eSchedule_ApplyPendingOptionChangesWithoutConfirmation	= BIT(14),
	eSchedule_ClearPendingOptionValues											= BIT(15),
};

enum MouseWheelEvents
{
	EMW_Visor,
	EMW_Armor,
	EMW_Stealth,
};

class IMouseWheelTracker
{
public:
	virtual ~IMouseWheelTracker(){}
	virtual void OnMouseWheelEvent(MouseWheelEvents event, bool open) = 0;
};

//////////////////////////////////////////////////////////////////////////

class CFlashFrontEnd	: public IGameFrameworkListener
											, IHardwareMouseEventListener
											, IInputEventListener
											, ILevelSystemListener
											, IFSCommandHandler
											, public IGameWarningsListener
											, ISystemEventListener
											, IPlatformOS::IPlatformListener
											, IVirtualKeyboardEvents
											, IStringVerifyEvents
											, public IFrontEndVideoListener
											, public IBlockingActionListener
											, ILoadtimeCallback
											, IPlayerProfileListener
{

public:
	virtual void OnLoadingLevelEntitiesStart(ILevelInfo* pLevel) {}
	enum ELoadingScreenImage
	{
		eLSI_Preview,
		eLSI_Background,
		eLSI_Minimap
	};

	enum EFlashMenus
	{
		eFlM_NotSpecified,
		eFlM_GameSelect,
		eFlM_Menu,
		eFlM_IngameMenu,
		eFlM_Scoreboard,
		eFlM_WeaponCustomization,
		eFlM_SuitCustomization,
		eFlM_AttractMode,
		eFlM_LanguageSelection,
		eFlM_LoadingScreen,
    eFlM_Showroom,
		eFlM_TutorialBox,
		eFlM_SimplePause,
		eFlM_Last,
	};

	enum EFlashFrontEndCommand
	{
		eFECMD_none,
		eFECMD_command,
		eFECMD_goto,
		eFECMD_gotoPageInStack,
		eFECMD_gotoPageClearStack,
		eFECMD_exit,
		eFECMD_back,
		eFECMD_back_with_check,
		eFECMD_load,
		eFECMD_load_with_movie,
		eFECMD_load_with_movie_from_game,
		eFECMD_load_with_movie_mp,
		eFECMD_resume,
		eFECMD_restart,
		eFECMD_back_to_mainmenu,
		eFECMD_back_to_mainmenu_noprompt,
		eFECMD_quit,
		eFECMD_quitTakeSquadWith,
		eFECMD_suicide,
		eFECMD_switch_game,
		eFECMD_set_highlight,
		eFECMD_invite_squad,
		eFECMD_verify_profile,
		eFECMD_splashstart,
		eFECMD_save_game,
		eFECMD_load_game,
		eFECMD_load_savegame,
		eFECMD_addButtonDisplay,
		eFECMD_removeButtonDisplay,
		eFECMD_newcampaign,
		eFECMD_selectDifficulty,
		eFECMD_difficulty_screen,
		eFECMD_changeDifficulty,
		eFECMD_goto_attract_mode,
		eFECMD_set_language,
		eFECMD_enable_3d,
		eFECMD_accept_tos,
		eFECMD_decline_tos,
		eFECMD_request_thirdparty,
		eFECMD_blaze_submit_create,
		eFECMD_blaze_submit_cancel,
		eFECMD_pii_optin_accept,
		eFECMD_pii_optin_decline,
		eFECMD_blaze_create_submit,
		eFECMD_blaze_create_cancel,
		eFECMD_blaze_login_submit,
		eFECMD_blaze_login_create,
		eFECMD_blaze_login_cancel,
		eFECMD_blaze_login_forgot_password,
		eFECMD_blaze_password_submit,
		eFECMD_blaze_password_cancel,
		eFECMD_mycrysis_submit_login,
		eFECMD_mycrysis_accept_tos,
		eFECMD_mycrysis_decline_tos,
		eFECMD_mycrysis_skip,
		eFECMD_select_storage,
		eFECMD_catch_keybind,
		eFECMD_apply,
		eFECMD_apply_without_confirmation,
		eFECMD_apply_pending_options,
		eFECMD_clear_pending_options,
		eFECMD_gotoimagegallery,
		eFECMD_gotoStereo,
		eFECMD_accept_stereo,
		eFECMD_decline_stereo,
		eFECMD_showroom_select,
		eFECMD_handle_fatal_disconnect,
		eFECMD_play_sound,
		eFECMD_open_url,
		eFECMD_tutorial_end,
		eFECMD_tutorial_skipnext,
		eFECMD_tutorial_skipto,
		eFECMD_show_detail_popup_email,
		eFECMD_show_detail_popup_character,
		eFECMD_show_detail_popup_weapon,
		eFECMD_show_detail_popup_object,
		eFECMD_show_credits_effects,
		eFECMD_squad_quicksquad_open,
		eFECMD_click_link
	};

	enum EVirtualKeyboardType {
		eVKT_None,
		eVKT_ClanTag,
		eVKT_LoadoutRename,
		eVKT_MyCrysisEmail,
		eVKT_MyCrysisPassword,
		eVKT_RenameSquad,
	};

	// IGameFrameworkListener
	virtual void OnActionEvent(const SActionEvent& event);
	virtual void OnLevelEnd(const char* pNextLevel);
	virtual void OnPostUpdate(float frameTime);
	virtual void OnLoadGame(ILoadGame* pLoadGame);
	virtual void OnSaveGame(ISaveGame* pSaveGame) {}
	// ~IGameFrameworkListener

	// IInputEventListener
	virtual bool OnInputEvent(const SInputEvent &rInputEvent);
	virtual bool OnInputEventUI(const SInputEvent &rInputEvent);
	virtual int GetPriority() const { return 1; } // Need priority to be ahead of actionmanager which uses default 0
	// ~IInputEventListener

	// ILevelSystemListener
	virtual void OnLevelNotFound(const char *levelName);
	virtual void OnLoadingStart(ILevelInfo *pLevel);
	virtual void OnLoadingComplete(ILevel *pLevel);
	virtual void OnLoadingError(ILevelInfo *pLevel, const char *error);
	virtual void OnLoadingProgress(ILevelInfo *pLevel, int progressAmount);
	virtual void OnUnloadComplete(ILevel* pLevel);
		//~ILevelSystemListener

	// IHardwareMouseEventListener
	virtual void OnHardwareMouseEvent(int iX,int iY,EHARDWAREMOUSEEVENT eHardwareMouseEvent, int wheelDelta = 0);
	// ~IHardwareMouseEventListener

	// IFSCommandHandler
	virtual void HandleFSCommand(const char* pCommand, const char* pArgs, void* pUserData = 0);
	// ~IFSCommandHandler

	// IHUDWarningsListener
	virtual bool OnWarningReturn(THUDWarningId id, const char* returnValue);
	virtual void OnWarningRemoved(THUDWarningId id);
	// ~IHUDWarningsListener

	// ISystemEventListener
	virtual void OnSystemEvent( ESystemEvent event,UINT_PTR wparam,UINT_PTR lparam );
	// ~ISystemEventListener

	// IPlatformOS::IPlatformListener
	virtual void OnPlatformEvent( const IPlatformOS::SPlatformEvent& event );
	// ~IPlatformOS::IPlatformListener

	// IFrontEndVideoListener
	virtual void OnVideoFinished(const bool finishedCorrectly);
	// ~IFrontEndVideoListener

	//IPlayerProfileListener
	void			SaveToProfile(IPlayerProfile* pProfile, bool online, unsigned int reason) {}
	void			LoadFromProfile(IPlayerProfile* pProfile, bool online, unsigned int reason);
	//~IPlayerProfileListener

	// IBlockingActionListener
	virtual bool OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent);
	// !IBlockingActionListener

	// IStringVerifyEvents
	virtual void StringVerifyFinished(const wchar_t *pInString, EStringVerifyResponse response);
	virtual void StringVerifyFailed(const wchar_t *pInString);
	// ~IStringVerifyEvents

	// ILoadtimeCallback
	virtual void LoadtimeUpdate(float deltaTime);
	virtual void LoadtimeRender();
	// ~ILoadtimeCallback

	void FinishedLoading(const bool intoGame = true);
	void TryToQuitGame(EFlashFrontEndCommand inCommand);

	// Control scheme related
	bool RegisterControlSchemeListener(IFrontEndControlSchemeListener* pListener);
	bool UnregisterControlSchemeListener(IFrontEndControlSchemeListener* pListener);
	void ClearControlSchemeListeners();
	void SetDefaultControlScheme();
	void SetCurControlScheme( const EControlScheme controlScheme );
	EControlScheme GetCurControlScheme() const { return m_curControlScheme; }
	const SActionInput* GetInputDataFromAction( const char* actionName, const char* actionMapName, EControlScheme controlScheme );
	bool IsInputKeyPS3Controller( const char* keyName );
	bool IsInputKeyXBoxController( const char* keyName );
	void SetMouseShowing( bool bShow );
	bool IsMouseShowing() const { return m_bMouseShowing; }
	void SetMouseEnabled( bool bEnabled );
	bool IsMouseEnabled() const { return m_bMouseEnabled; }

	void Init();
	void UnloadMenuOnDemand();
	void LoadMenuOnDemand(const EFlashMenus overridePreviousMenu = eFlM_NotSpecified);
	ILINE bool IsMenuOnDemandUnLoaded() const { return m_onDemandUnloadedMenu != eFlM_NotSpecified; }
	ILINE bool IsMenuOnDemandLoadingInProgress() const { return m_bMenuOnDemandLoadingInProgress; } // Need a separate function from IsMenuOnDemandUnLoaded just to be safe
	void OnUnloadLevel();
	void OnLoadLevel();

	void OnLocalPlayerDeath();
	
	ILINE bool IsIntroDone() const { return m_bIntroDone; }
	ILINE bool IsWaitingForSignin() const { return m_bWaitingForSignin; }

	ILINE void EnableSuitCustomization(bool bEnable){m_bIsSuitCustomizationEnabled = bEnable;}
	ILINE void EnableWeaponCustomization(bool bEnable){m_bIsWeaponCustomizationEnabled = bEnable;}

	void CloseInfictionMenu();
	void SetIntroDone(bool yesNo) { m_bIntroDone = yesNo; }

private:

	struct SAverageXPEntry
	{
		SAverageXPEntry(int rank, int averageXP, uint32 uid, int numReincarnations, bool squadMember, bool squadLeader, const CryFixedStringT <DISPLAY_NAME_LENGTH> &name):
			m_rank(rank),
			m_averageXP(averageXP),
			m_uid(uid),
			m_name(name),
			m_isLocal(false),
			m_squadMember(squadMember),
			m_squadLeader(squadLeader),
			m_numReincarnations(numReincarnations)
			{};

		struct SortFunction 
		{
			bool operator ()(const SAverageXPEntry &v1, const SAverageXPEntry &v2)
			{
				return v1.m_averageXP > v2.m_averageXP;
			}
		};

		CryFixedStringT <DISPLAY_NAME_LENGTH> m_name;
		int m_rank;
		int m_averageXP;
		int m_numReincarnations;
		uint32 m_uid;
		bool m_isLocal;
		bool m_squadMember;
		bool m_squadLeader;
	};

	typedef std::map<uint32, EFlashFrontEndCommand> TCommandMap;
	typedef std::vector<int> TScreenStack;
	typedef std::vector<SAverageXPEntry> TAverageXPEntries;

public:

						CFlashFrontEnd();
	virtual ~	CFlashFrontEnd();

	void InitGameType(bool multiplayer, bool fromInit );

	void ScheduleInitialize(EFlashMenus menu, EFlashFrontEndScreens screen = eFFES_auto_first, EFlashFrontEndScreens gotoScreen = eFFES_unknown);
	void ScheduleDrawBlackQuad();

	void Initialize(EFlashMenus menu = eFlM_NotSpecified, EFlashFrontEndScreens screen = eFFES_auto_first, EFlashFrontEndScreens overrideScreen = eFFES_unknown);
	void Clear(bool releaseFlashPlayer = true, bool initialisingMenu = false);
	void ClearWithWarningExceptions(const THUDWarningId exceptions[], const int numExceptions, bool releaseFlashPlayer = true, bool initialisingMenu = false);
	void Execute(EFlashFrontEndCommand command, const char* param);

	bool IsMenuLoaded() const { return m_pFlashUI!=NULL; }
	bool IsMenuActive(EFlashMenus menu = eFlM_NotSpecified) const { return ((m_pFlashUI!=NULL) && ((menu == eFlM_NotSpecified) || (m_currentMenu==menu)) && (!IsScheduled(eSchedule_Clear))); }
	bool IsGameActive() const;
	bool CanRunInEditor(EFlashMenus menu);

	bool IsCustomizing() const;
	bool IsCustomizationMenu(const EFlashMenus menu) const;

	CMenuScreen* GetScreen(const char* szName) const;
	CMenuScreen* GetCurrentMenuScreenPtr() { return m_menuData.GetScreen(m_currentScreenIndex); }
	ILINE int GetCurrentMenuScreenIndex() const { return m_currentScreenIndex; }
	EFlashFrontEndScreens GetCurrentMenuScreen() { return m_currentScreen; }
	EFlashMenus GetCurrentMenu() { return m_currentMenu; }
	FrontEndParser::EFlashScreenType GetCurrentMenuDataScreenType() { return m_menuData.GetScreenType(); }
	
	IFlashPlayer* GetFlash() { return m_pFlashUI; }
	CMPMenuHub*		GetMPMenu() { return m_mpMenuHub; }
	CPadButtonsDisplay* GetPadButtonDisplay() { return m_padButtonsDisplay; }
	CFriendsOverviewWidget* GetFriendInfo() { return m_pFriendInfo; }
	CFrontEndVideo* GetVideo() { return &m_video; }
	CFrontEndAudio* GetAudio() { return m_audio; }
	CFrontEndKeyBindings* GetKeyBindings() { return &m_keyBindings; }
	CFrontEndControllerMouseInput* GetControllerMouseInput() { return &m_controllerMouse; }
	CMinigameManager*	GetMinigameManager() const { return m_pMinigameManager; }
#if FE_POPUPMENU_ENABLED
	CFrontEndPopUpMenu* GetPopUpMenu() { return m_pPopUpMenu; }
#endif

	ILINE bool IsWaitingForGameStartInput() const { return m_bWaitForGameStartInput; }
	ILINE bool IsFlashRenderingDuringLoad() const { return m_bFlashRenderingDuringLoad; }
	ILINE bool IsFlashLoadingFinished() const { return m_bFlashLoadingFinished; }
	void DoSigninChange(const char* warning);
	void ResetFromSigninChange();
	void ForceLoadingWithFlash(float fadeInTime);

	ILINE void SetMPSignInChange(bool yesNo) { m_mpSignInChange = yesNo; }
	ILINE bool HasMPSignInChange() { return m_mpSignInChange; }

	ILINE const XmlNodeRef GetCreditsXML() const { return m_pCreditsXML; }

	ILINE const XmlNodeRef GetLevelXMLData() const { return m_pLevelXML; }
	ILINE const char* GetLevelPath() const { return m_levelPath.c_str(); }
	ILINE const char* GetLevelName() const { return m_levelName.c_str(); }
	void SetLoadingLevelName(const char* szLevelName) { m_loadingLevelName = szLevelName; }
	const char* GetLoadingLevelName() const { return m_loadingLevelName; }
	void GetLoadingHint(CryFixedStringT<64> &hintStr);

	void InitIngameMenu();
	void DestroyIngameMenu();

	// Level Specific Preloads
	void PreloadResources(ILevelInfo* pLevelInfo = NULL);
	void UnloadLevelResources(); // level specific

	void UnloadResources();

	void SetCurrentPreloadGroup(const EFrontEndPreloadGroup preloadGroup);
	ILINE EFrontEndPreloadGroup GetCurrentPreloadGroup() const { return m_currentPreloadGroup; }
	bool PreloadGroup(const char* szSourceGroupName);
	bool UnPreloadGroup(const EFrontEndPreloadGroup targetGroup);
	void UnPreloadAllGroups();

	void PreloadSubScreen(IFlashPlayer* pPlayer, const char* path);
	void PreloadTexture(const char* path, EFrontEndPreloadGroup intoGroup = eFrontEndPreloadGroup_Num, bool bLoadAsync=false);
	void UnPreloadTexture(const char* path);
	void ReloadPreloadedTextures();

	void ScreenForward(const char* name);
	void ScreenBack();
	bool ScreenBackToScreen(const char *screenName);
	bool IsScreenInStack(const char *screenName);
	void RefreshHighlight(CMenuScreen *screen=NULL);
	void SetSharedMenuVariables(IFlashPlayer *pFlashPlayer);

	void CurrentScreenCommand(const char* pCommand, const char* pArgs);
	bool HandleCurrentScreenCommand(const char* szCommand, const char* szArgs, void* pUserData);

	void StoreCurrentScreenStack();

	void SetBlockClose(bool block) { m_blockClose = block; }

	void RefreshCurrentScreen();
	void ShowSaveMessage(bool writing);
	void UpdateShowSaveMessage(float dt, bool bOnMainThread);

  void ShowShowRoom();
  void HideShowRoom();
	void ShowCreditsFromGame();
	void InitPopUpMenu();
	void ReleasePopUpMenu();

	void Schedule(const EScheduledTask task);
	void ScheduleClearWithWarningExceptions(const THUDWarningId exceptions[], const int numExceptions);

	ILINE bool IsScheduled(const EScheduledTask task) const { return (m_schedules & task) != 0; }
	ILINE void RemoveSchedule(const EScheduledTask task) {m_schedules &= ~task;}
	ILINE void ClearSchedules() { m_schedules = eSchedule_None; }

	void ShowLevelVideo(const char* level);
	void StartLevel();
	void StartLevelWithDifficulty(const EDifficulty difficulty);
	void CheckAndStartLevelWithDifficulty(const EDifficulty difficulty);

	void WarningCountChanged(const bool firstAdded, const bool lastRemoved);
	void AddExternalWebsiteWarning(const char* pURL);

	bool IsLoading() { return m_loading; }
	void SetLoading(bool yesNo) { m_loading = yesNo; }

	void KeyboardStart(CFlashFrontEnd::EVirtualKeyboardType keyboardType, unsigned int keyboardFlags, const wchar_t *pTitle, int maxLength, const char* pParam="");

	void SetClanTag(const wchar_t *pClanTag);
	void SetClanTag(const char* pClanTag);
	
	// IVirtualKeyboardEvents
	virtual void		KeyboardCancelled();
	virtual void		KeyboardFinished(const wchar_t *pInString);	
	// ~IVirtualKeyboardEvents

#if defined(ENABLE_DEBUG_FLASH_PLAYBACK)
	bool PlayFlashAnim(const char* pFlashAnim);
#endif
	static EFlashMenus GetTypeByMenuName(const char* name);
	static const char * GetMenuNameByType(EFlashMenus menu);
	
	bool AreTOSAccepted();
	bool CanSkipTOS();
	
#if !defined(_RELEASE)
	ILINE const CMenuData *GetMenuData() const { return &m_menuData; }		// Used by console auto completing only
#endif

	ILINE const Vec2& GetCurrentMousePos() const { return m_virtualMousePos; }

	void UpdateResolution(IFlashPlayer* pFlashPlayer, const int width, const int height, const bool scaleToHeight);

	void OnDisconnect();

	void RegisterMenuListener(IMenuScreenListener* listener);
	void RemoveMenuListener(IMenuScreenListener* listener);
	void RegisterMouseWheelTracker(IMouseWheelTracker* pTracker);
	void RemoveMouseWheelTracker(IMouseWheelTracker* pTracker);
	void NotifyMouseWheelListeners(MouseWheelEvents event, bool bOpen);

	void StopFlashRenderingDuringLoading(const bool fromProcessLoadTimeWarnings = false);

	void ClearPendingChangedSettings();
	void ClearLoadingMovieMapFromLevel() { m_loadingMovieMapFromLevel.clear(); }

	ILINE bool IsInSysMenu() const { return m_bIsInSysMenu; }

	void GetImageName(const char *levelFileName, CryFixedStringT<128>* pOutLevelImageName, ELoadingScreenImage type) const;

	void ResetLoadingBarProgress();
	void OnLoadingAborted();
	void VideoUnlocked(const char* acMapName);

	void SetScreen(const int index, bool goingBack=false, bool goingForward=false);
	void EndEarlyLogin();
	void CheckChatRestricted(bool &bOutShowingWarning);

	void SetBackgroundObject(const bool bShow);
	bool IsShowingSavingSpinner() { return m_bShowSaveIcon; }

private:
	struct SInputRepeatData
	{
		SInputRepeatData()
		: m_fRepeatTimer(0.0f)
		,	m_fActionValue(0.0f)
		, m_iActionActivationMode(0)
		, m_bHasRepeatInput(false)
		,	m_bHasRepeatActionID(false)
		, m_repeatActionID("")
		{
		}

		void Clear()
		{
			if (!m_bHasRepeatInput)
				return;

			// Don't need to clear all variables, they'll be reset, only main ones that are checked
			m_bHasRepeatInput = false;
			m_bHasRepeatActionID = false;
			m_fRepeatTimer = 0.0f;
			m_repeatEvent.keyId = eKI_Unknown;
		}

		SInputEvent			m_repeatEvent;
		ActionId				m_repeatActionID;
		float						m_fRepeatTimer;
		float						m_fActionValue;
		int							m_iActionActivationMode;
		bool						m_bHasRepeatInput;
		bool						m_bHasRepeatActionID;
	};

	void InitFrontEndMenu();
	void DestroyFrontEndMenu();
	void ShowLoadingScreen();
	void SetupMPLoadingScreen();

	void RegisterCommand(EFlashFrontEndCommand command, const char *name);
	EFlashFrontEndCommand GetCommand(const char *name);

	void CorrectFrameTime(float &frameTime, const bool temporary = false);

	void UpdateTimers(const float frameTime);

	void WorkSchedules();

	void CheckStereoChanged();
	void LoadBackground(EFlashMenus menu, bool flash);

	void InputScreenForward();
	void InputScreenBackward();
	void ScreenForward(const int screenIndex);
	void SetScreenClearOthers(const char* name);
	void SetScreenClearOthers(const int screenIndex);
	void HandleScreenBack();
	void ClearScreen(EFlashFrontEndScreens nextScreen, bool goingBack, bool closing);

	void EnterScreen(const EFlashFrontEndScreens screen, bool goingBack);
	void LeaveScreen(const EFlashFrontEndScreens screen, const EFlashFrontEndScreens nextScreen, bool goingBack, bool closing);

	void DestroyBackground();
	void DrawBlackBackground();

	// Global Preloads
	void PreloadInitResources();
	void PreloadGameTypeResources(const bool bMultiplayer, bool fromInit );

	void ReleaseAllPreloadedTextures();
	void ReleaseAllPreloadedTexturesByGroup(const EFrontEndPreloadGroup preloadGroup);

	void ToGame(bool initialisingMenu);
	void FromGame(const bool pausegame);
	bool MenuHasNanoGlass() const;
	bool MenuEnablesOSM() const;

	void ResetBegin();
	void ResetEnd();
	void ResetProgress(int progress);
	void ResetVolumeSettings();

	void StartFlashRenderingDuringLoading(bool bPlayVideo, bool bIsLanguageChange = false, bool bShowHints = false);

	static void UserPrivilegeCallback(CryLobbyTaskID taskID, ECryLobbyError error, uint32 privilege, void* pArg);
	static void EarlyLoginUserPrivilegeCallback(CryLobbyTaskID taskID, ECryLobbyError error, uint32 privilege, void* pArg);

	static void ProfanityCheckCallback ( CryLobbyTaskID taskID, ECryLobbyError error, const char* pString, bool isProfanity, void* pArg );

#if !defined(_RELEASE)
	void DebugWatches();
	void DebugPost3DRenderer();
#endif

	void DisableSquadAndGameSessions();
	bool SetupFlashMultiplayerLoadingInfo();
	void AddCurrentXPFormEntry(IFlashVariableObject * pEntriesArr, int place, const SAverageXPEntry &entry) const;
	void PopulateChallenges(IFlashPlayer * pPlayer);
	void GetGameRulePageAndPos(int idx, int &page, int &pos) const;

	void ProcessLoadTimeWarnings(float frameTime);

	void NotifyMenuScreenListeners(EFlashMenus menu, EFlashFrontEndScreens screen, bool bOpened);

	void StartLevelInternal(const EDifficulty difficulty, const char* szLevelName);
	void HandlePIIOptinReturn( bool accepted );
	void ShowNextInitialScreen();
	void SetGotoMultiplayerAlreadyTriedStorage(bool inAlreadyTried) { m_bGotoMultiplayerAlreadyTriedStorage = inAlreadyTried; }

	void ActuallyShowSaveMessage(bool isShowing);

	string					m_signinChangeWarning;
	wstring					m_clanTagTitle;
	wstring					m_clanTag;
	wstring					m_currentLoadoutName;
	wstring					m_renameSquadTitle;
	wstring					m_renameSquadCurrentName;

	CMenuData				m_menuData;
	CMenuData				m_attractData;

	CryFixedStringT<128>	m_warningURL;
	CryFixedStringT<128>	m_levelPath;
	CryFixedStringT<128>	m_levelName;
	CryFixedStringT<32>	m_loadingMovieMapFromMenu;
	CryFixedStringT<32>	m_difficultyScreenParam;
	CryFixedStringT<32>	m_loadingMovieMapFromLevel;
	CryFixedStringT<32>	m_loadingLevelName;
	CryFixedStringT<128>	m_followVideoCmd;
	CryFixedStringT<64>		m_nextLoadLevel;

	CryFixedStringT<32> m_scheduleGoToClearParam;
	CryFixedStringT<32> m_scheduleGoBackToParam;
	CryFixedStringT<32> m_scheduleGoToParam;

	CryFixedStringT<32> m_preInfictionMenuWeaponName;

	CryFixedStringT<64> m_fatalErrorDialog;

	CryFixedStringT<32> m_linkURL;

	CryFixedStringT<FE_SOLID_SHIELD_MAX_LENGTH> lastSerialAttempt;
	CryFixedStringT<32>	m_currentVirtualKeyboardParam; // Used to uniquely identify the object using the keyboard

	struct SPreloadedTextureData
	{
		SPreloadedTextureData()
		: m_pTexture(NULL)
		, m_bLoadAsync(false)
		{

		}
		ITexture* m_pTexture;
		bool			m_bLoadAsync;
	};

	struct SReloadTextureData
	{
		SReloadTextureData()
			: m_name("")
			, m_bLoadAsync(false)
		{
		}
		string m_name;
		bool	 m_bLoadAsync;
	};

	typedef std::vector<SReloadTextureData> TReloadPreloadedTextureData;
	typedef std::vector<SPreloadedTextureData> TPreloadedTextures;
	typedef CryFixedArray<TPreloadedTextures, eFrontEndPreloadGroup_Num> TPreloadedTexturesContainer; // EFrontEndTexturePreloadGroup used as index
	TPreloadedTexturesContainer m_preloadedTextures;
	XmlNodeRef m_frontendPreloadXML;

	typedef std::vector<IFlashPlayer*> TFlashPlayers;
	TFlashPlayers m_loadtimeFlashPlayers;

	typedef CryFixedArray<int8, 16> TLoadingProgressVector;
	TLoadingProgressVector m_loadingProgress;

	float	m_fExpectedLoadingTime;
	float m_fLoadingTimeFactor;
	float m_fLoadingTime;
	float m_fLoadTimeLastStage;
	int		m_nCurrentProgress;

	THUDWarningId		m_warningExceptionsForScheduledClear[2];
	uint8						m_numWarningExceptionsForScheduledClear;

	TCommandMap			m_commandMap;
	TScreenStack		m_screenStack;
	TScreenStack		m_storedScreenStack;

	CChallengesBarPopulator m_challengesBarPopulator;

#if FE_POPUPMENU_ENABLED
	CFrontEndPopUpMenu* m_pPopUpMenu;
#endif
	CFrontEndAudio*	m_audio;
	CFrontEndVideo	m_video;
	CFrontEndInput	m_input;
	CFrontEndScreenFader m_screenFader;
	CFrontEndControllerMouseInput m_controllerMouse;
	CFrontEndKeyBindings m_keyBindings;

	SScoreRewardTableEntry m_loadingScreenPerks[CScoreRewardTable::k_maxEntries];

	// Input repeat
	SInputRepeatData	m_inputRepeatData;

	Vec2i						m_currentResolution;
	Vec2						m_virtualMousePos;

	IFlashPlayer*		m_pFlashUI;
#	if FE_USE_LOADTIME_CALLBACK
	IFlashPlayer*		m_pLoadingFlashUI;
#	endif //FE_USE_LOADTIME_CALLBACK
	IFlashPlayer*		m_backgroundFlashObj;
#if defined(ENABLE_DEBUG_FLASH_PLAYBACK)
	IFlashPlayer*		m_pDbgFlashPlayer;
#endif
	CMPMenuHub*			m_mpMenuHub;
	CErrorHandling	m_errorHandling;

	XmlNodeRef			m_pLevelXML;
	XmlNodeRef			m_pCreditsXML;

	CPadButtonsDisplay* m_padButtonsDisplay;
	CFriendsOverviewWidget*       m_pFriendInfo;

	float						m_attractModeTimer;
	float						m_lastUpdateTime;

	float						m_requestedFadeInTime;

	int							m_maxLevelProgress;
	int							m_currentScreenIndex;

	int							m_lastStereoMode;
	int							m_connectedControllerDeviceCount; // Tracks connected + disconnected msgs
	float						m_lastStereoStrength;

	EControlScheme		m_curControlScheme;
	EInputDeviceType	m_prevUsedDevice;

	EFlashMenus			m_currentMenu;
	EFlashMenus			m_lastMenu;
	EFlashFrontEndScreens m_currentScreen;
	EFlashMenus			m_scheduleMenu;
	EFlashMenus			m_onDemandUnloadedMenu;
	EFlashFrontEndScreens m_scheduleScreen;
	EFlashFrontEndScreens m_scheduleScreenGoTo; // After scheduling init, go straight to this page (keeps back functionality).
	EVirtualKeyboardType m_currentVirtualKeyboardType;

	ESystemGlobalState m_systemGlobalState;

	CMenuScreenManager* m_pMenuScreenManager;
	CMinigameManager*		m_pMinigameManager;

	EDifficulty			m_selectedDifficulty;
	EFrontEndPreloadGroup m_currentPreloadGroup;

	uint16					m_schedules;
	uint16					m_pendingApplyFollowup;

	bool						m_bMouseShowing;
	bool						m_bMouseEnabled;

	bool						m_scheduleDrawBlackQuad;

	bool						m_bIgnoreInfictionScoreboardOpen; // Needed due to same button used for weapon customization/perk select/scoreboard

	bool						m_switchGameMultiplayer;
	bool						m_switchGameCallback;

	bool						m_isReloading;

	bool						m_blockClose;

	bool						m_bAllowVideoAdvance;
	bool						m_bAllowProcessInput;
	bool						m_bWaitForGameStartInput;
	bool						m_bLoadWithFlash;
	bool						m_bWaitForGameStarted;
	bool						m_bForceUpdateSchedules;
	bool						m_bSetupMultiplayerLoaderInfo;
	bool						m_bFlashRenderingDuringLoad;
	bool						m_bFlashLoadingFinished;

	bool						m_serializeWhileLoading;

	bool						m_frontEndInited;
	bool						m_ingameInited;
	bool						m_hudHidePS3HackErmWorkaround;
	bool						m_bWaitingForSignin;
	bool						m_bWaitingForBootChecks;
	bool						m_loading;
	bool						m_bIgnoreOnDemandLoadingOnEnterLevel;
	bool						m_startCountdownAfterIntro;

	bool						m_fatalErrorDisplayed;

	bool						m_saveMaxLevelProgress;

	bool						m_bFilterCutsceneNoPlayerEnabled;
	bool						m_bFilterCutscenePlayerMovingEnabled;
	bool						m_bFilterButtonMashingSequenceEnabled;

	bool						m_bIntroDone;
	bool						m_bIntroDoneOnce;						// have we ever done the intro (not reset on sign out)
	bool						m_bDisableSetScreen;
	bool						m_bDesiredShowSaveIcon;			// written from MT, can be read from RT
	bool						m_bShowSaveIcon;						// updated by ticking func, can be run on MT or RT
	float						m_timerShownSaveIcon;				// updated by ticking func, can be run on MT or RT
	bool						m_bSigninChangeFromVideo;

	bool						m_mpSignInChange;

	bool						m_bReadyToProceedProfileLogin;
	
	bool						m_bIsSuitCustomizationEnabled;
	bool						m_bIsWeaponCustomizationEnabled;

	bool						m_bDelayedGameStart;
	bool						m_bPreCacheDone;
	bool						m_bShowChatRestrictedMsg;

	bool						m_bIsInSysMenu;

	bool						m_bReverbManagerPaused;
	bool						m_bSelectedNewCampaign;
	bool						m_bGotoMultiplayerWaitingOnStorage;
	bool						m_bGotoMultiplayerAlreadyTriedStorage;
	bool						m_bBackgroundObjectLoaded;
	bool						m_performingEarlyLogin;

	bool						m_bMenuOnDemandLoadingInProgress; // True when unloading or loading
	bool						m_ignoreNoMenuUntilLoadingScreen;
	bool						m_ignoreMenuOpeningUntilDefaultHUDStateIsSet;

	typedef std::vector<IMenuScreenListener*> TMenuScreenListeners;
	TMenuScreenListeners m_menuScreenListeners;

	typedef std::vector<IMouseWheelTracker*> TMouseWheelTrackers;
	TMouseWheelTrackers m_mouseWheelTrackers;

	TFrontEndControlSchemeListeners m_controlSchemeListeners;
};


//////////////////////////////////////////////////////////////////////////

typedef boost::shared_ptr<CFlashFrontEnd> TFlashFrontEndPtr;

struct IMenuScreenListener
{
	IMenuScreenListener(){}
	virtual ~IMenuScreenListener(){}

	virtual void OnMenuOpened(CFlashFrontEnd::EFlashMenus menu, EFlashFrontEndScreens screen) = 0;
	virtual void OnMenuClosed(CFlashFrontEnd::EFlashMenus menu, EFlashFrontEndScreens screen) = 0;
};

#endif
