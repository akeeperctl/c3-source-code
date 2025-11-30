#include "StdAfx.h"
#include <StlUtils.h>

#include "FlashFrontEnd.h"

#include "ICrySignIn.h"
#include "PadButtonsDisplay.h"
#include <IPlatformOS.h>
#include <ICryLobbyUI.h>
#include <ICryVoice.h>
#include "IPlayerProfiles.h"
#include "Flash/Flash.h"
#include "ProfileOptions.h"
#include "Game.h"
#include "GameCVars.h"
#include "StringUtils.h"
#include "Utility/FlashUtils.h"
#include "FrontEnd/MenuData.h"
#include "FrontEnd/MenuDataCollectables.h"
#include "FrontEnd/MenuDataOptions.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/StoryInfoPopup.h"
#include "FrontEnd/CreditsEffectsPopup.h"
#include "FrontEnd/FrontEndPopUpMenu.h"
#include "FrontEnd/FrontendUtils.h"
#include "FrontEnd/Multiplayer/FriendsOverviewWidget.h"
#include "FrontEnd/Multiplayer/Squads/QuickSquadPopUp.h"
#include "FrontEnd/Menu3dModels/MenuRender3DModelMgr.h"
#include "FrontEnd/MenuDataTutorial.h"
#include "HUD/HUD.h"
#include "HUD/HUDEventDispatcher.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDUtils.h"
#include "HUD/ScreenLayoutManager.h"
#include "HUD/HUDNULLFlashVariableObject.h"
#include "HUD/ControllerButtons.h"
#include "GameActions.h"
#include "Graphics/2DRenderUtils.h"
#include "Multiplayer/MPMenuHub.h"
#include "Utility/CryWatch.h"
#include "Utility/DesignerWarning.h"
#include "GameCodeCoverage/GameCodeCoverageTracker.h"
#include "DLCManager.h"
#include "EquipmentLoadout.h"
#include "Network/Lobby/GameLobby.h"
#include "Network/Lobby/GameLobbyManager.h"
#include "Network/Squad/SquadManager.h"
#include "Network/LoginManager/LoginManager.h"
#include "Network/FriendManager/GameFriendsMgr.h"
#include "GameRulesModules/IGameRulesStateModule.h"
#include "PersistantStats.h"
#include "DogTagProgression.h"
#include "Player.h"
#include "ActionMap.h"
#include "TypeInfo_impl.h"
#include "FrontEndAudio.h"
#include "MenuScreenManager.h"
#include "Effects/GameEffects/NanoGlassGameEffect.h"
#include "MyCrysis.h"
#include "NanoSuitDefs.h"
#include "IStereoRenderer.h"
#include "IStatoscope.h"
#include "TelemetryCollector.h"
#include "PlaylistManager.h"
#include "FrontEnd/Multiplayer/ToSDownloader.h"
#include "HUD/HUDMissionObjectiveSystem.h"
#include "Weapon.h"
#include "FrontEnd/MinigameFramework/MinigameManager.h"
#include "FrontEnd/Menu3dModels/FrontEndModelCache.h"
#include "IOverloadSceneManager.h"
#include "PatchPakManager.h"
#include "Effects/GameEffects/AlienHudGameEffect.h"
#include "FrontEnd/MinigameFramework/MinigameLoaderPopup.h"
#include "ILoadGame.h"
#include "GameLocalizationManager.h"
#include "StatsEntityIdRegistry.h"

//////////////////////////////////////////////////////////////////////////

#define BAD_CLAN_TAG L"****"

#define KEY_REPEAT_DELAY 400.f // In ms
#define KEY_REPEAT_SPEED 20.f // In ms

#define ATTRACT_MODE_TIMEOUT 120.0f //in sec.

enum EFrontEndPrecacheType
{
	eFrontEndPrecacheType_FlashTexs,
	eFrontEndPrecacheType_GFX,
	eFrontEndPrecacheType_TOTAL
};

const char *FRONTEND_PRECACHE_TYPES[eFrontEndPrecacheType_TOTAL] = 
{
	"FlashTexs",
	"GFXs",
};

const char *FRONTEND_PRECACHE_LIST_XML = "Scripts/FrontEnd/PrecacheLists.xml";

#define FE_LOADING_MENU "/Libs/UI/IdleAnimation.gfx"
#define FE_LOADING_MENU_MP "/Libs/UI/IdleAnimationMP.gfx"
#define LOADING_OVERLAY_MP "Multiplayer"
#define LOADING_USM_MP "Multiplayer"

static bool s_tosAccepted = false;

//////////////////////////////////////////////////////////////////////////

static TKeyValuePair<CFlashFrontEnd::EFlashMenus,const char*>
gFrontEndMenus[] = {
{	CFlashFrontEnd::eFlM_NotSpecified,				"NotSpecified"					},
{	CFlashFrontEnd::eFlM_GameSelect,					"GameSelect"						},
{	CFlashFrontEnd::eFlM_Menu,								"Menu"									},
{	CFlashFrontEnd::eFlM_IngameMenu,					"IngameMenu"						},
{	CFlashFrontEnd::eFlM_Scoreboard,					"Scoreboard"						},
{	CFlashFrontEnd::eFlM_WeaponCustomization,	"WeaponCustomization"		},
{	CFlashFrontEnd::eFlM_SuitCustomization,		"SuitCustomization"			},
{	CFlashFrontEnd::eFlM_AttractMode,					"AttractMode"						},
{	CFlashFrontEnd::eFlM_LanguageSelection,		"LanguageSelection"			},
{	CFlashFrontEnd::eFlM_LoadingScreen,				"LoadingScreen"					},
{	CFlashFrontEnd::eFlM_Showroom,						"Showroom"							},
{ CFlashFrontEnd::eFlM_TutorialBox,					"TutorialBox"						},
{ CFlashFrontEnd::eFlM_SimplePause,					"SimplePause"						},
{	CFlashFrontEnd::eFlM_Last,								"Last"									},
};

//////////////////////////////////////////////////////////////////////////

CFlashFrontEnd::CFlashFrontEnd()
: m_pFlashUI(NULL)
# if FE_USE_LOADTIME_CALLBACK
, m_pLoadingFlashUI(NULL)
# endif // FE_USE_LOADTIME_CALLBACK
, m_currentScreenIndex(-1)
, m_curControlScheme(eControlScheme_NotSpecified)
, m_prevUsedDevice(eIDT_Unknown)
, m_bMouseShowing(false)
, m_bMouseEnabled(false)
, m_maxLevelProgress(500)
, m_saveMaxLevelProgress(false)
, m_bFilterCutsceneNoPlayerEnabled(false)
, m_bFilterCutscenePlayerMovingEnabled(false)
, m_bFilterButtonMashingSequenceEnabled(false)
, m_bIntroDone(false)
, m_bIntroDoneOnce(false)
, m_scheduleDrawBlackQuad(false)
, m_bIgnoreInfictionScoreboardOpen(false)
, m_switchGameMultiplayer(false)
, m_switchGameCallback(false)
, m_blockClose(false)
, m_currentMenu(eFlM_NotSpecified)
, m_lastMenu(eFlM_NotSpecified)
, m_currentScreen(eFFES_unknown)
, m_scheduleMenu(eFlM_NotSpecified)
, m_onDemandUnloadedMenu(eFlM_NotSpecified)
, m_scheduleScreen(eFFES_unknown)
, m_scheduleScreenGoTo(eFFES_unknown)
, m_currentVirtualKeyboardType(eVKT_None)
, m_frontendPreloadXML(NULL)
, m_systemGlobalState(ESYSTEM_GLOBAL_STATE_UNKNOWN)
, m_backgroundFlashObj(NULL)
#if defined(ENABLE_DEBUG_FLASH_PLAYBACK)
, m_pDbgFlashPlayer(NULL)
#endif
#if FE_POPUPMENU_ENABLED
, m_pPopUpMenu(NULL)
#endif
, m_currentResolution(1, 1)
, m_virtualMousePos(0, 0)
, m_mpMenuHub(0)
, m_frontEndInited(false)
, m_ingameInited(false)
, m_hudHidePS3HackErmWorkaround(false)
, m_bWaitingForSignin(false)
, m_bWaitingForBootChecks(false)
, m_attractModeTimer(0.0f)
, m_schedules(eSchedule_None)
, m_pendingApplyFollowup(eSchedule_None)
, m_loadingMovieMapFromMenu("")
, m_loadingMovieMapFromLevel("")
, m_loadingLevelName("")
, m_difficultyScreenParam("")
, m_fatalErrorDisplayed(false)
, m_pMenuScreenManager(0)
, m_pMinigameManager(NULL)
, m_selectedDifficulty(eDifficulty_Default)
, m_currentPreloadGroup(eFrontEndPreloadGroup_Init)
, m_pLevelXML(NULL)
, m_pCreditsXML(NULL)
, m_levelPath("")
, m_levelName("")
, m_bDisableSetScreen(false)
, m_bDesiredShowSaveIcon(false)
, m_bShowSaveIcon(false)
, m_timerShownSaveIcon(0.f)
, m_bAllowVideoAdvance(true)
, m_bAllowProcessInput(true)
, m_bWaitForGameStartInput(false)
, m_bLoadWithFlash(false)
, m_bWaitForGameStarted(false)
, m_bIgnoreOnDemandLoadingOnEnterLevel(false)
, m_startCountdownAfterIntro(false)
, m_bSigninChangeFromVideo(false)
, m_bForceUpdateSchedules(false)
, m_bReadyToProceedProfileLogin(false)
, m_requestedFadeInTime(2.0f)
, m_bIsSuitCustomizationEnabled(true)
, m_bIsWeaponCustomizationEnabled(true)
, m_ignoreNoMenuUntilLoadingScreen(false)
, m_ignoreMenuOpeningUntilDefaultHUDStateIsSet(false)
, m_bDelayedGameStart(false)
, m_bPreCacheDone(false)
, m_isReloading(false)
, m_serializeWhileLoading(false)
, m_bIsInSysMenu(false)
, m_bReverbManagerPaused(false)
, m_bSelectedNewCampaign(false)
, m_bGotoMultiplayerWaitingOnStorage(false)
, m_bGotoMultiplayerAlreadyTriedStorage(false)
, m_bMenuOnDemandLoadingInProgress(false)
, m_performingEarlyLogin(false)
, m_bBackgroundObjectLoaded(false)
, m_lastStereoMode(0)
, m_connectedControllerDeviceCount(0)
, m_lastStereoStrength(0.0f)
, m_preInfictionMenuWeaponName("")
, m_controlSchemeListeners(1)
, m_fExpectedLoadingTime(10.0f)
, m_fLoadingTimeFactor(1.0f)
, m_fLoadTimeLastStage(0.0f)
, m_fLoadingTime(0.0f)
, m_nCurrentProgress(-1)
{
	// Init preload texture group data
	for (int i = 0; i < eFrontEndPreloadGroup_Num; i++)
	{
		m_preloadedTextures.push_back(TPreloadedTextures());
	}

	SAFE_HARDWARE_MOUSE_FUNC(AddListener(this));
	gEnv->pGame->GetIGameFramework()->RegisterListener(this, "frontend", FRAMEWORKLISTENERPRIORITY_MENU);
	gEnv->pGame->GetIGameFramework()->GetILevelSystem()->AddListener(this);

	if (gEnv->pInput)
		gEnv->pInput->AddEventListener(this);
	GetISystem()->GetISystemEventDispatcher()->RegisterListener(this);
	GetISystem()->GetPlatformOS()->AddListener(this, "FlashFrontEnd");

	RegisterCommand(eFECMD_command, "cmd");
	RegisterCommand(eFECMD_goto, "goto");
	RegisterCommand(eFECMD_gotoPageInStack, "gotoPageInStack");					// Go back to a screen if it exists in the stack
	RegisterCommand(eFECMD_gotoPageClearStack, "gotoPageClearStack");		// Set new screen, remove all others from stack
	RegisterCommand(eFECMD_exit, "exit");
	RegisterCommand(eFECMD_back, "back");
	RegisterCommand(eFECMD_back_with_check, "back_with_check");
	RegisterCommand(eFECMD_load, "load");
	RegisterCommand(eFECMD_load_with_movie, "load_with_movie");
	RegisterCommand(eFECMD_load_with_movie_mp, "load_with_movie_mp");
	RegisterCommand(eFECMD_resume, "resume");
	RegisterCommand(eFECMD_restart, "restart");
	RegisterCommand(eFECMD_back_to_mainmenu, "back_to_mainmenu");
	RegisterCommand(eFECMD_back_to_mainmenu_noprompt, "back_to_mainmenu_noprompt");
	RegisterCommand(eFECMD_suicide, "suicide");
	RegisterCommand(eFECMD_switch_game, "switch_game");
	RegisterCommand(eFECMD_set_highlight, "menu_set_highlight");
	RegisterCommand(eFECMD_invite_squad, "invite_squad");
	RegisterCommand(eFECMD_verify_profile, "verify_profile");
	RegisterCommand(eFECMD_splashstart, "splashscreen_start");
	RegisterCommand(eFECMD_save_game, "save_game");
	RegisterCommand(eFECMD_load_game, "load_game");
	RegisterCommand(eFECMD_load_savegame, "load_savegame");
	RegisterCommand(eFECMD_addButtonDisplay, "add_button_display");
	RegisterCommand(eFECMD_removeButtonDisplay, "remove_button_display");
	RegisterCommand(eFECMD_newcampaign, "newcampaign");
	RegisterCommand(eFECMD_selectDifficulty, "select_difficulty");
	RegisterCommand(eFECMD_difficulty_screen, "difficulty_screen");
	RegisterCommand(eFECMD_goto_attract_mode, "goto_attract_mode");
	RegisterCommand(eFECMD_set_language, "set_language");
	RegisterCommand(eFECMD_enable_3d, "enable_3d");
	RegisterCommand(eFECMD_accept_tos, "accept_tos");
	RegisterCommand(eFECMD_decline_tos, "decline_tos");
	RegisterCommand(eFECMD_request_thirdparty, "request_thirdparty");
	RegisterCommand(eFECMD_blaze_submit_create, "blaze_submit_create");	// To be removed
	RegisterCommand(eFECMD_blaze_submit_cancel, "blaze_submit_cancel");	// To be removed
	RegisterCommand(eFECMD_pii_optin_accept, "pii_accept");	
	RegisterCommand(eFECMD_pii_optin_decline, "pii_decline");	

	RegisterCommand(eFECMD_blaze_create_submit, "blaze_create_submit");
	RegisterCommand(eFECMD_blaze_create_cancel, "blaze_create_cancel");
	RegisterCommand(eFECMD_blaze_login_submit, "blaze_login_submit");
	RegisterCommand(eFECMD_blaze_login_create, "blaze_login_create");
	RegisterCommand(eFECMD_blaze_login_cancel, "blaze_login_cancel");
	RegisterCommand(eFECMD_blaze_login_forgot_password, "blaze_login_forgot_password");
	RegisterCommand(eFECMD_blaze_password_submit, "blaze_password_submit");
	RegisterCommand(eFECMD_blaze_password_cancel, "blaze_password_cancel");

	RegisterCommand(eFECMD_mycrysis_submit_login, "mycrysis_submit_login");
	RegisterCommand(eFECMD_mycrysis_accept_tos, "mycrysis_accept_tos");
	RegisterCommand(eFECMD_mycrysis_decline_tos, "mycrysis_decline_tos");
	RegisterCommand(eFECMD_mycrysis_skip, "mycrysis_skip");
	RegisterCommand(eFECMD_select_storage, "select_storage");
	RegisterCommand(eFECMD_catch_keybind, "catch_keybind");
	RegisterCommand(eFECMD_apply, "apply");
	RegisterCommand(eFECMD_apply_without_confirmation, "apply_without_confirmation");
	RegisterCommand(eFECMD_apply_pending_options, "apply_pending_options");
	RegisterCommand(eFECMD_clear_pending_options, "clear_pending_options");
	RegisterCommand(eFECMD_gotoimagegallery, "gotoimagegallery");
	RegisterCommand(eFECMD_gotoStereo, "goto_stereo");
	RegisterCommand(eFECMD_accept_stereo, "accept_stereo");
	RegisterCommand(eFECMD_decline_stereo, "decline_stereo");
	RegisterCommand(eFECMD_showroom_select, "showroom_select");
	RegisterCommand(eFECMD_handle_fatal_disconnect, "handle_fatal_disconnect");
	RegisterCommand(eFECMD_play_sound, "play_sound");
	RegisterCommand(eFECMD_open_url, "open_url");
	RegisterCommand(eFECMD_tutorial_end, "tutorial_end");
	RegisterCommand(eFECMD_tutorial_skipnext, "tutorial_skipnext");
	RegisterCommand(eFECMD_tutorial_skipto, "tutorial_skipto");
	RegisterCommand(eFECMD_show_detail_popup_email, "show_detail_popup_email");
	RegisterCommand(eFECMD_show_detail_popup_character, "show_detail_popup_character");
	RegisterCommand(eFECMD_show_detail_popup_weapon, "show_detail_popup_weapon");
	RegisterCommand(eFECMD_show_detail_popup_object, "show_detail_popup_object");
	RegisterCommand(eFECMD_show_credits_effects, "show_credits_effects");
	RegisterCommand(eFECMD_squad_quicksquad_open, "squad_quicksquad_open");
	RegisterCommand(eFECMD_click_link,						"click_link");
	
	m_screenStack.reserve(32);
	m_storedScreenStack.reserve(32);

	m_padButtonsDisplay = new CPadButtonsDisplay();
	m_padButtonsDisplay->Initialize();

	m_pFriendInfo = new CFriendsOverviewWidget;

	m_pMinigameManager = new CMinigameManager();
	CRY_ASSERT(m_pMinigameManager);
	if (!m_pMinigameManager->Init())
	{
		GameWarning("CFlashFrontEnd::CFlashFrontEnd: Failed to init minigame manager");
	}

	PreloadInitResources();
	
	for ( int idx = 0; idx < CScoreRewardTable::k_maxEntries; ++idx )
	{
		m_loadingScreenPerks[idx].m_givePerk = ePerk_Null;
	}

	m_lastUpdateTime = gEnv->pTimer->GetCurrTime(ITimer::ETIMER_UI);
	m_bIntroDone = m_bIntroDoneOnce = gEnv->IsEditor();

	m_clanTag = L"";
	m_clanTagTitle = L"";
	m_currentLoadoutName = L"";
	m_renameSquadTitle = L"";
	m_renameSquadCurrentName = L"";

	SetLoading(false);

	SetDefaultControlScheme();

	m_audio = new CFrontEndAudio();

	memset(m_warningExceptionsForScheduledClear, 0, sizeof(m_warningExceptionsForScheduledClear));
	m_numWarningExceptionsForScheduledClear = 0;

	m_bSetupMultiplayerLoaderInfo = false;
	m_bFlashRenderingDuringLoad = false;

	m_mpSignInChange = false;
	m_bShowChatRestrictedMsg = true;
	m_bFlashLoadingFinished = false;
}



CFlashFrontEnd::~CFlashFrontEnd()
{
	ClearControlSchemeListeners();

	GetISystem()->GetPlatformOS()->RemoveListener(this);

	GetISystem()->GetISystemEventDispatcher()->RemoveListener(this);

	if (gEnv->pInput)
		gEnv->pInput->RemoveEventListener(this);

#if USE_CRYLOBBY_GAMESPY
	if(IPlayerProfileManager *pProfileMan = gEnv->pGame->GetIGameFramework()->GetIPlayerProfileManager())
	{
		pProfileMan->RemoveListener(this);
	}
#endif

	gEnv->pGame->GetIGameFramework()->GetILevelSystem()->RemoveListener(this);
	gEnv->pGame->GetIGameFramework()->UnregisterListener(this);
	SAFE_HARDWARE_MOUSE_FUNC(RemoveListener(this));
	Clear();

	SAFE_DELETE(m_padButtonsDisplay);
	SAFE_DELETE(m_pFriendInfo);
	SAFE_DELETE(m_mpMenuHub);
#if defined(ENABLE_DEBUG_FLASH_PLAYBACK)
	SAFE_RELEASE(m_pDbgFlashPlayer);
#endif
	SAFE_DELETE(m_audio);

	SAFE_DELETE(m_pMinigameManager);

	delete m_pMenuScreenManager;
	m_pMenuScreenManager = 0;
	CFlash::Clear();

	m_mouseWheelTrackers.clear();
}

void CFlashFrontEnd::Init()
{
	m_pMenuScreenManager = new CMenuScreenManager();
	//m_pMenuScreenManager->LoadFrontEndData(gEnv->bMultiplayer);

#if USE_CRYLOBBY_GAMESPY
	if(IPlayerProfileManager *pProfileMan = gEnv->pGame->GetIGameFramework()->GetIPlayerProfileManager())
	{
		pProfileMan->AddListener(this, true);
	}
#endif
}

void CFlashFrontEnd::UnloadMenuOnDemand()
{
	if (m_onDemandUnloadedMenu == eFlM_NotSpecified)
	{
		m_bMenuOnDemandLoadingInProgress = true;

		m_onDemandUnloadedMenu = m_currentMenu;
		StoreCurrentScreenStack();
		Clear();
		m_pFlashUI = CFlash::GetNullPlayer(); // Assign dummy player

		m_bMenuOnDemandLoadingInProgress = false;
	}
}

void CFlashFrontEnd::LoadMenuOnDemand(const EFlashMenus overridePreviousMenu)
{	
	EFlashMenus flashMenuToLoad;
	if (overridePreviousMenu != eFlM_NotSpecified)
	{
		flashMenuToLoad = overridePreviousMenu;
	}
	else
	{
		flashMenuToLoad = m_onDemandUnloadedMenu;
	}

	if (flashMenuToLoad != eFlM_NotSpecified)
	{
		m_bMenuOnDemandLoadingInProgress = true;

		if(CFlash::IsNullPlayer(m_pFlashUI))
		{
			SAFE_RELEASE(m_pFlashUI);
		}
		m_currentResolution = Vec2i(1,1); // Force menu resolution change to get correct size again
		Initialize(flashMenuToLoad, eFFES_restore_stack);
		m_storedScreenStack.clear();
		m_onDemandUnloadedMenu = eFlM_NotSpecified;

		m_bMenuOnDemandLoadingInProgress = false;
	}
}

void CFlashFrontEnd::OnUnloadLevel()
{
	FE_LOG("OnUnloadLevel");

	if (IsMenuLoaded() && m_menuData.GetScreenType()==FrontEndParser::eFST_Ingame)
	{
		CryLog("[UI] In an ingame menu that's data is about to be clear, close it");
		Clear();
	}

	m_pMenuScreenManager->UnloadIngameData();

	m_audio->CleanupPlayingSounds();

	//Clear all menu listeners
	stl::free_container(m_menuScreenListeners);
	stl::free_container(m_mouseWheelTrackers);
}

void CFlashFrontEnd::OnLoadLevel()
{
	FE_LOG("OnLoadLevel");

	m_pMenuScreenManager->LoadInGameMenuData(gEnv->bMultiplayer);
	m_bIsSuitCustomizationEnabled = true;
	m_bIsWeaponCustomizationEnabled = true;
}

void CFlashFrontEnd::InitGameType(bool multiplayer, bool fromInit)
{	

	PreloadGameTypeResources(multiplayer, fromInit); // Clears & Preloads any menu resources required

	if (multiplayer)
	{
		// Create MP stuff
		if (!m_mpMenuHub)
			m_mpMenuHub = new CMPMenuHub();

		XmlNodeRef xml = GetISystem()->LoadXmlFromFile("Scripts/FrontEnd/LoadingBar.xml");

#if defined(XENON)
		const char * pLoadingProgressValues = "LoadingValues360";
#elif defined(PS3)
		const char * pLoadingProgressValues = "LoadingValuesPS3";
#else
		const char * pLoadingProgressValues = "LoadingValues";
#endif

		if (XmlNodeRef loadingValues = xml->findChild(pLoadingProgressValues))
		{
			if (XmlNodeRef loadingProgressValues = loadingValues->findChild("LoadingProgressValues"))
			{
				const int childCount = loadingProgressValues->getChildCount();
				m_loadingProgress.clear();

				for (int i=0; i<childCount; ++i)
				{
					int progressValue;
					XmlNodeRef progress = loadingProgressValues->getChild(i);
					if (progress->getAttr("value", progressValue))
					{
						m_loadingProgress.push_back(progressValue);
					}
				}
			}

			if (XmlNodeRef loadingGlobals = loadingValues->findChild("LoadingGlobals"))
			{
				loadingGlobals->getAttr("expectedTime", m_fExpectedLoadingTime);
			}
		}
	}
	else
	{
		// Remove MP stuff
		SAFE_DELETE(m_mpMenuHub);
	}

	CRY_ASSERT(IsMenuLoaded()==false);

	m_audio->InitGameType(multiplayer, fromInit);

	m_pMenuScreenManager->LoadFrontEndData(multiplayer);
}

void CFlashFrontEnd::ScheduleInitialize(EFlashMenus menu, EFlashFrontEndScreens screen /*= eFFES_auto_first*/, EFlashFrontEndScreens gotoScreen /*= eFFES_unknown*/)
{
	FE_LOG("ScheduleInitialize menu:%d, screen:%d, gotoScreen:%d", (int)menu, (int)screen, (int)gotoScreen);

	m_scheduleMenu = menu;
	m_scheduleScreen = screen;
	m_scheduleScreenGoTo = gotoScreen;
	Schedule(eSchedule_Initialize);
}



void CFlashFrontEnd::Initialize(EFlashMenus menu/* = eFlM_NotSpecified*/, EFlashFrontEndScreens screen/* = eFFES_auto_first*/, EFlashFrontEndScreens overrideScreen/* = eFFES_unknown*/)
{
	CryLog("Initialize menu:%d, screen:%d, overrideScreen:%d", (int)menu, (int)screen, (int)overrideScreen);
#if FRONTEND_ENABLE_EXTRA_DEBUG
	INDENT_LOG_DURING_SCOPE();
#endif

	if(gEnv->IsEditor() && (!IsCustomizationMenu(menu) && menu != eFlM_Showroom && menu != eFlM_TutorialBox))
		return;

	if(g_pGame->GetIGameFramework()->IsInTimeDemo() && !g_pGame->GetIGameFramework()->IsTimeDemoRecording())
	{
		if(IsCustomizationMenu(menu) || menu==eFlM_IngameMenu || menu==eFlM_SimplePause)
		{
			FE_LOG("We're in a time demo, ignore request to open menu %d.", (int)menu);
			return;
		}
	}

	if (IsCustomizationMenu(menu))
	{
		IActor* pPlayer = g_pGame->GetIGameFramework()->GetClientActor();
		if(!pPlayer)
		{
			return;
		}

		if (pPlayer->GetHealth() <= 0.f)
		{
			return;
		}

		if (screen == eFFES_auto_first && !m_bIsSuitCustomizationEnabled)
		{
			return;
		}
		if (screen == eFFES_attachments && !m_bIsWeaponCustomizationEnabled)
		{
			return;
		}

		if (pPlayer->GetLinkedVehicle())
		{
			return; //refuse opening of the infiction menu while in a vehicle
		}

		CPlayer* pActualPlayer = (CPlayer*)pPlayer;

		//Check weapon can be customized

		if(g_pGameCVars->g_allowWeaponCustomisation == 0)
			return;

		CWeapon* pWeapon = pActualPlayer->GetWeapon(pActualPlayer->GetCurrentItemId());
		if(screen == eFFES_attachments && (!pWeapon || !pWeapon->CanModify() || pWeapon->IsReloading()))
			return;

		SPlayerStats* pPlayerStats = pActualPlayer->GetActorStats();

		bool bVisorActive = false;

#if SUPPORT_NANOSUIT
		CNanoSuit* pNanoSuit = pActualPlayer->GetNanoSuit();
		if (pNanoSuit)
		{
			bVisorActive = pNanoSuit->GetGameParams().IsSuitFlagSet(eNanoSuitFlag_VisorOn);
			if (gEnv->bMultiplayer && pNanoSuit->GetGameParams().GetState() == eNanoSuitState_Disabled)
			{
				return;
			}
		}
#endif

		if (screen == eFFES_auto_first && pPlayerStats && (pPlayerStats->mountedWeaponID || pPlayerStats->pickAndThrowEntity || pActualPlayer->HasHeavyWeaponEquipped()))
		{
			return;
		}
		else if (screen == eFFES_attachments && pPlayerStats && (pPlayerStats->mountedWeaponID || pPlayerStats->pickAndThrowEntity || bVisorActive))
		{
			return;
		}
		else if (screen == eFFES_attachments && pPlayerStats != NULL && ((pPlayerStats->cinematicFlags & SPlayerStats::eCinematicFlag_LowerWeapon) || (pPlayerStats->cinematicFlags & SPlayerStats::eCinematicFlag_HolsterWeapon) || (pPlayerStats->animationControlledID != 0) || pActualPlayer->IsSwimming()))
		{
			return;
		}

		EControlScheme controlScheme = GetCurControlScheme();
		if(controlScheme == eControlScheme_Keyboard || controlScheme == eControlScheme_KeyboardMouse)
		{
			SetMouseEnabled(true); // We have to force the mouse to be visible since it get's set to false when the mousewheel closes
		}
	}

	RemoveSchedule(eSchedule_Clear);	// Switching to a new menu, don't clear it straight away!
	CMenuRender3DModelMgr::Release();

	if(menu==eFlM_NotSpecified)
	{
		menu = m_currentMenu;
	}

	const char* path = NULL;

	switch(menu)
	{
	case eFlM_LanguageSelection:
	case eFlM_Menu:
		path = "/libs/ui/menus_startmenu.gfx";
		break;
	case eFlM_IngameMenu:
		FE_STATOSCOPE("Initializing In Game Menu Start");
		path = "/libs/ui/menus_startmenu.gfx";
		break;
	case eFlM_SimplePause:
		FE_STATOSCOPE("Initializing In Game Simple Pause Menu");
		path = "/libs/ui/menus_startmenu.gfx";
		break;
	case eFlM_Scoreboard:
		FE_STATOSCOPE("Initializing Scoreboard");
		path = "/libs/ui/menus_blankmenu.gfx";
		break;
	case eFlM_WeaponCustomization:
		FE_STATOSCOPE("Initializing Weapon Customization");
		path = "/libs/ui/menus_weaponcustomization.gfx";
		break;
	case eFlM_SuitCustomization:
		FE_STATOSCOPE("Initializing Suit Customization");
		path = "/libs/ui/menus_suitcustomization.gfx";
		break;
	case eFlM_LoadingScreen:
		FE_STATOSCOPE("Initializing Loading Screen");
		path = gEnv->bMultiplayer ? FE_LOADING_MENU_MP : FE_LOADING_MENU;
		break;
	case eFlM_Showroom:
		path = "/libs/ui/menus_showroom/menus_showroom.gfx";
		break;
	case eFlM_TutorialBox:
		path = "/libs/ui/tutorial_popup/tutorial_box.gfx";
		break;
	}

	if (IsMenuLoaded()) // If menu is already open, clear it
	{
		bool releaseFlashPlayer = (strcmp(m_pFlashUI->GetFilePath(), path) == 0) ? false : true;
#if defined(PS3)
		const THUDWarningId  exceptions[] = { g_pGame->GetWarnings()->GetWarningId("ControllerDisconnect") };
		ClearWithWarningExceptions(exceptions, ARRAY_COUNT(exceptions), releaseFlashPlayer, true);
#else
		Clear(releaseFlashPlayer, true);
#endif
	}
	
	FrontEndDefines::Init();
	
	const bool gameRunning = IsGameActive();
	m_pMenuScreenManager->GetMenuData((int)menu, m_menuData);

	if(menu != eFlM_WeaponCustomization)
	{
		m_audio->EnterMenu(gameRunning, menu);
	}

	if (menu!=eFlM_Menu && m_frontEndInited==true)
	{
		DestroyFrontEndMenu();
	}

	if ((menu!=eFlM_IngameMenu && menu!=eFlM_SimplePause) && m_ingameInited==true)
	{
		DestroyIngameMenu();
	}

	bool loadFlashBg = false;

	if(!gameRunning)
	{
		loadFlashBg = (menu != eFlM_LoadingScreen) ? true : false;
	}
	else if ((menu==eFlM_IngameMenu) || (menu==eFlM_Scoreboard))
	{
		loadFlashBg = true;
	}
	
	LoadBackground(menu, loadFlashBg);

	if(!m_pFlashUI)
	{
		const IFlashPlayer::ECategory cat = (menu == eFlM_IngameMenu || IsCustomizationMenu(menu) || menu ==eFlM_SimplePause) ? IFlashPlayer::eCat_Temp_TessHeavy : IFlashPlayer::eCat_Default;
		m_pFlashUI = CFlash::CreateSafeFlashPlayerInstance(path, cat);
	}

	m_pFlashUI->SetFSCommandHandler(this);
	m_pFlashUI->SetBackgroundAlpha(0.0f);
	
	if (m_padButtonsDisplay)
	{
		m_padButtonsDisplay->GetPadButtonGroup(CPadButtonsDisplay::ePBG_Menu).Init(m_pFlashUI);
	}

	if(menu == eFlM_Menu || menu == eFlM_IngameMenu || menu == eFlM_LanguageSelection || menu == eFlM_SimplePause)
	{
		// ONLY enable on menus which suffer from masks that mask other objects outside of the viewport (causes bug where you can see masked objects offscreen in 4:3) and can't be changed to use a scissor rect.
		m_pFlashUI->ExtendCanvasToViewport(true); 
	}

	if(menu == eFlM_Menu || menu == eFlM_LanguageSelection)
	{
		SetBackgroundObject(true);
	}
	ShowSaveMessage(m_bDesiredShowSaveIcon); // set its current state to visible/invisible

	SetSharedMenuVariables(m_pFlashUI);

	if (m_mpMenuHub)
	{
		m_mpMenuHub->SetFlashPlayer(m_pFlashUI);
	}

	if(IPlayerProfileManager *pProfileMgr = g_pGame->GetIGameFramework()->GetIPlayerProfileManager())
	{
		const char* userName = pProfileMgr->GetCurrentUser();
		if(userName != NULL && userName[0])
		{
			if(IPlayerProfile* pCurrentProfile = pProfileMgr->GetCurrentProfile(userName))
			{
				CryFixedStringT<64> name = pCurrentProfile->GetName();
				name.MakeUpper();
				if(stricmp(name.c_str(), "DEFAULT"))
				{
					m_pFlashUI->SetVariable("ProfileName", name.c_str());
				}
				else
				{
					wstring locUserName;
					gEnv->pSystem->GetLocalizationManager()->LocalizeString("@menu_defaultProfileName", locUserName);
					locUserName.MakeUpper();
					m_pFlashUI->SetVariable("ProfileName", locUserName.c_str());
				}
			}
		}
	}

	if(m_pFriendInfo)
	{
		m_pFriendInfo->Init(m_pFlashUI, menu, GetCurControlScheme());
	}

	if(menu==eFlM_Menu)
	{
		if (m_frontEndInited==false)
		{
			InitFrontEndMenu();
		}
	}

	else if ((menu==eFlM_IngameMenu) || (menu==eFlM_Scoreboard) || (menu==eFlM_SimplePause))
	{
		if (m_ingameInited==false)
		{
			InitIngameMenu();
		}
	}

	m_currentMenu = menu;

	// Want to show mouse when entering screen as long as its enabled and not loading screen
	if(IsMouseEnabled() && menu != eFlM_LoadingScreen)
	{
		SetMouseShowing(true);
	}

	if(!m_bIntroDone && menu!=eFlM_LanguageSelection)
	{
		m_pMenuScreenManager->GetMenuData(eFlM_AttractMode, m_attractData);
		if(g_pGameCVars->g_skipIntro==0 && (!gEnv->bMultiplayer || g_pGameCVars->g_multiplayerModeOnly || g_pGameCVars->g_EPD!=0))
		{
			CryLog("apparently the intro has been done");
			m_bIntroDone = true;
			m_startCountdownAfterIntro = true;
			Execute(eFECMD_goto_attract_mode, m_bIntroDoneOnce ? "signout" : "intro");
			m_bIntroDoneOnce = true;
		}
	}

	if(screen == eFFES_auto_first)
	{
		if (m_menuData.NumScreens())
		{
			ScreenForward(0);
		}
		else
		{
			GameWarning("FlashFrontEnd::Initialize tried going to eFFES_auto_first but there is no menu data");
		}
	}
	else if (screen == eFFES_restore_stack)
	{
		if (!m_storedScreenStack.empty())
		{
			TScreenStack::const_iterator it = m_storedScreenStack.begin();
			TScreenStack::const_iterator itEnd = m_storedScreenStack.end();

			int screenIndex = -1;
			for(;it!=itEnd;++it)
			{
				screenIndex = *it;
				m_screenStack.push_back(screenIndex);
			}

			if (screenIndex >= 0 && screenIndex < m_menuData.NumScreens())
				SetScreen(screenIndex, false, true);
			else
				GameWarning("FlashFrontEnd::Initialize tried going to eFFES_restore_stack but failed to set a screen");
		}
		else
		{
			GameWarning("FlashFrontEnd::Initialize tried going to eFFES_restore_stack but failed to find any stored stack");
		}
	}
	else
	{
		// Only set the screen if there is no override screen. This is to prevent situations like where we are adding the
		// splash screen to the stack so we can return to it via the B button, but we don't want it's Set code to call
		// RemoveExclusiveController et.al
		m_bDisableSetScreen = (overrideScreen != eFFES_unknown) && (overrideScreen != screen);
		ScreenForward(CMenuScreen::GetScreenNameByType(screen));
		m_bDisableSetScreen = false;
	}

	// If have an override screen, set it now since the original screen to be in the stack is already set
	if (overrideScreen != eFFES_unknown && overrideScreen != screen)
	{
		ScreenForward(CMenuScreen::GetScreenNameByType(overrideScreen));
	}

	if (!IsMenuOnDemandLoadingInProgress())
	{
		if (IsMenuOnDemandUnLoaded()) // Reset just to be safe
		{
			m_onDemandUnloadedMenu = eFlM_NotSpecified;
		}

		if (gameRunning)
		{
			FromGame(!gEnv->bMultiplayer && !IsCustomizationMenu(menu));
		}
	}

	m_inputRepeatData.Clear();

	g_pGame->GetProfileOptions()->InitializeFromCVar();

	NotifyMenuScreenListeners(menu, screen, true);
}

void CFlashFrontEnd::SetSharedMenuVariables(IFlashPlayer *pFlashPlayer)
{
	if (pFlashPlayer)
	{
		// Set platform specific variable
#if defined(PS3)
		pFlashPlayer->SetVariable("_root.m_platform", "ps3");
#elif defined(XENON)
		pFlashPlayer->SetVariable("_root.m_platform", "xbox360");
#else
		pFlashPlayer->SetVariable("_root.m_platform", "pc");
#endif

		pFlashPlayer->SetVariable("_root.m_multiplayer", SFlashVarValue(gEnv->bMultiplayer));

		CryFixedStringT<32> versionStr;
		char strProductVersion[32];
		gEnv->pSystem->GetProductVersion().ToString(strProductVersion);
		versionStr.Format("v%s", strProductVersion);
		pFlashPlayer->SetVariable("_root.m_gameVersion", SFlashVarValue(versionStr.c_str()));

		pFlashPlayer->Invoke1("ControlSchemeChanged", SFlashVarValue(m_curControlScheme));
	}
}

void CFlashFrontEnd::InitPopUpMenu()
{
#if FE_POPUPMENU_ENABLED
	if (gEnv->bMultiplayer)
	{
		CRY_ASSERT(!m_pPopUpMenu);

		m_pPopUpMenu = new CFrontEndPopUpMenu();
		m_pPopUpMenu->Init(m_pFlashUI);
	}
#endif
}

void CFlashFrontEnd::ReleasePopUpMenu()
{
#if FE_POPUPMENU_ENABLED
	if (m_pPopUpMenu)
	{
		m_pPopUpMenu->Close();
		SAFE_DELETE(m_pPopUpMenu);
	}
#endif
}

void CFlashFrontEnd::GetLoadingHint(CryFixedStringT<64> &hintStr)
{
	CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
	CRY_ASSERT(pCvars != NULL);

#ifndef _RELEASE
	const char* szOverrideMsg = pCvars->hud_loadingmsgs_overridemsg_sp->GetString();
	if (strlen(szOverrideMsg) > 0)
	{
		hintStr = szOverrideMsg;
		return;
	}
#endif

#ifndef _RELEASE
	hintStr.Format("No VALID hint found");
#endif
	
	const int iNumMsgs = pCvars->hud_loadingmsgs_number;

	int iRandomMsgNum = 0;
	if (iNumMsgs > 0)
	{
		iRandomMsgNum = rand() % iNumMsgs;
	}

	if (pCvars->hud_loadingmsgs_enableperlevel)
	{
		const char* szLoadingLevelName = GetLoadingLevelName();
		const string& strLowerMapName = CryStringUtils::toLower(szLoadingLevelName);
		const char* szLowerMapName = strLowerMapName.c_str();

		// Crysis3 ---HACK---: fallback to avoid some rare bug where the level name seems not correctly set up
		// note: this hack is probably not needed anymore, as we found and fixed a possible cause of memory corruption in the strings assignments right before this comment. 
		//        But im not removing this anyway until after c3. better safe than sorry!
		const char* pValidNames[]={"tutorial", "jailbreak", "fields", "canyon", "swamp", "river", "river2", "islands", "cave", "endgame", NULL};

		bool isValidName = false;
		for (uint32 i=0; pValidNames[i]!=NULL; ++i)
		{
			if (strcmp(szLowerMapName,pValidNames[i])==0)
			{
				isValidName = true;
				break;
			}
		}
		if (!isValidName)
			szLowerMapName = pValidNames[1];
		//-------end hack----------

		
		if (szLowerMapName != NULL && szLowerMapName[0] != 0)
		{
			hintStr.Format("@ui_loadingtext_%s_%02i", szLowerMapName, iRandomMsgNum);				
		}
		else
		{
			hintStr = "";
		}
	}
	else // Leave backwards compatible till data all setup
	{
		hintStr.Format("@menu_hinttext%02i", iRandomMsgNum);
	}
}

void CFlashFrontEnd::InitIngameMenu()
{
	FE_LOG("InitIngameMenu");
	CRY_ASSERT(m_ingameInited==false);

	if (m_mpMenuHub)
		m_mpMenuHub->InitIngameMenu();

	if(m_pFlashUI)
	{
		SFlashVarValue var = SFlashVarValue(false);
		m_pFlashUI->SetVariable("_root.enable3Di", var);
		m_pFlashUI->SetVariable("ingameMenu", true);
	}

	if (m_backgroundFlashObj)
	{
		m_backgroundFlashObj->SetVisible(false);
	}

	InitPopUpMenu();

	m_ingameInited = true;
}

void CFlashFrontEnd::DestroyIngameMenu()
{
	FE_LOG("DestroyIngameMenu");
	if (m_ingameInited==true)
	{
		if (m_mpMenuHub)
			m_mpMenuHub->DestroyIngameMenu();

		ReleasePopUpMenu();

		m_ingameInited = false;
	}

	ClearPendingChangedSettings();
	
	m_blockClose = false;
}

void CFlashFrontEnd::InitFrontEndMenu()
{
	FE_LOG("InitFrontEndMenu");
	CRY_ASSERT(m_frontEndInited==false);
	
	gEnv->pRenderer->InitSystemResources(FRR_SYSTEM_RESOURCES);

	if ((g_pGameCVars->g_multiplayerDefault!=0) && m_mpMenuHub)
	{
		//JAT - put spinner movie around MPMenuHub::InitFrontEnd() 
		//MPMenuHub::InitFront() takes 10secs to load all the meshes for the customize menu
		//Don't show the spinner movie if it is already playing i.e. entering multiplayer menu
		const bool showSpinnerMovie = !m_bFlashRenderingDuringLoad;
		bool startedFlashRendering = false;
		if (showSpinnerMovie)
		{
			// optical drive will be busy when swapping gametypes
			gEnv->pSystem->GetPlatformOS()->AllowOpticalDriveUsage(false);

			if (g_pGameCVars->g_flashrenderingduringloading && !m_bLoadWithFlash) 
			{
				startedFlashRendering = true;
				m_loadingMovieMapFromMenu.clear();
				m_loadingMovieMapFromLevel.clear();
				m_bLoadWithFlash = true;
				StartFlashRenderingDuringLoading(false, true);
			}
			gEnv->pCryPak->LockReadIO(true);
		}

		m_mpMenuHub->InitFrontEndMenu();

		if (showSpinnerMovie)
		{
			if (m_bLoadWithFlash)
			{
				if(startedFlashRendering)	// need to ensure we were the ones to start the flash rendering, otherwise we could clear legitimate data
				{
					StopFlashRenderingDuringLoading();
					m_video.StopCurrentVideo();
				}
#if !defined(_RELEASE)
				else
				{
					CryLog("attempting to stop flash rendering when we were not the ones to start it");
				}
#endif
			}
			gEnv->pCryPak->LockReadIO(false);

			gEnv->pSystem->GetPlatformOS()->AllowOpticalDriveUsage(true);
		}
	}

	SFlashVarValue var = SFlashVarValue(true);
	m_pFlashUI->SetVariable("_root.enable3Di", var);

	if (m_backgroundFlashObj)
	{
		m_backgroundFlashObj->SetVisible(true);
	}

	InitPopUpMenu();
	
	m_frontEndInited = true;

	gEnv->pSystem->GetISystemEventDispatcher()->OnSystemEvent(ESYSTEM_EVENT_FRONTEND_INITIALISED, NULL, NULL);
}

void CFlashFrontEnd::DestroyFrontEndMenu()
{
	FE_LOG("DestroyFrontEndMenu");
	CRY_ASSERT(m_frontEndInited==true);

	if (m_mpMenuHub)
		m_mpMenuHub->DestroyFrontEndMenu();

	ClearPendingChangedSettings();

	ReleasePopUpMenu();

	m_frontEndInited = false;
}

void CFlashFrontEnd::ScheduleDrawBlackQuad()
{
	m_scheduleDrawBlackQuad = true;
}

void CFlashFrontEnd::DrawBlackBackground()
{
	ScreenLayoutManager* pLayoutManager = g_pGame->GetHUD()->GetLayoutManager();
	C2DRenderUtils* pRenderUtils = g_pGame->GetHUD()->Get2DRenderUtils();
	const float fWidth  = pLayoutManager->GetVirtualWidth();
	const float fHeight = pLayoutManager->GetVirtualHeight();
	pRenderUtils->PreRender();
	pLayoutManager->SetState(eSLO_FullScreen);

	const float alpha = (m_scheduleDrawBlackQuad ? 1.f : 0.85f);
	pRenderUtils->DrawQuad(0.0f, 0.0f, fWidth, fHeight, ColorF(0.0f, 0.0f, 0.0f, alpha));
	m_scheduleDrawBlackQuad = false;
	pRenderUtils->PostRender();
}

void CFlashFrontEnd::Clear(bool releaseFlashPlayer, bool initialisingMenu)
{
	ClearWithWarningExceptions(NULL, 0, releaseFlashPlayer, initialisingMenu);
}

void CFlashFrontEnd::ClearWithWarningExceptions(const THUDWarningId exceptions[], const int numExceptions, bool releaseFlashPlayer, bool initialisingMenu)
{
#if FRONTEND_ENABLE_EXTRA_DEBUG
	FE_LOG("Clear menu:%d, initialisingMenu:%d", m_currentMenu, initialisingMenu);
	INDENT_LOG_DURING_SCOPE();
#endif

	CMenuRender3DModelMgr::Release();

	FE_STATOSCOPE("Clearing");

	PREFAST_SUPPRESS_WARNING(6237);
	if(gEnv->IsEditor() && !CanRunInEditor(m_currentMenu))
	{
		SAFE_RELEASE(m_pFlashUI);
		SetMouseEnabled(false);
		return;
	}

	NotifyMenuScreenListeners(m_currentMenu, m_currentScreen, false);

	if (m_frontEndInited==true)
	{
		DestroyFrontEndMenu();
	}

	if (m_ingameInited==true)
	{
		DestroyIngameMenu();
	}

	if (!IsMenuOnDemandLoadingInProgress())
	{
		if (IsMenuOnDemandUnLoaded()) // Reset just to be safe
		{
			m_onDemandUnloadedMenu = eFlM_NotSpecified;
		}

		if (g_pGame->GetWarnings())
		{
			g_pGame->GetWarnings()->ClearCurrentWarningsWithExceptions(exceptions, numExceptions, false);
		}
	}

	EFlashFrontEndScreens currentScreen = m_currentScreen;

	ClearScreen(eFFES_invalid, false, true);

	if (m_padButtonsDisplay)
	{
		m_padButtonsDisplay->GetPadButtonGroup(CPadButtonsDisplay::ePBG_Menu).Release();
	}

	if (m_mpMenuHub)
		m_mpMenuHub->SetFlashPlayer(NULL);

	if(m_pFriendInfo)
	{
		m_pFriendInfo->PreDelete();
	}

	m_currentResolution = Vec2i(1,1);
	if (releaseFlashPlayer)
	{
		// Only free minigame resources if minigame popup isn't an exception
		bool bMinigamePopupIsException = false;
		const THUDWarningId minigamePopupId = g_pGame->GetWarnings()->GetWarningId(CMinigameLoaderPopup::GetPopupName());
		for (int i = 0; i < numExceptions; i++)
		{
			if (exceptions[i] == minigamePopupId)
			{
				bMinigamePopupIsException = true;
				break;
			}
		}

		if (!bMinigamePopupIsException)
		{
			m_pMinigameManager->PreDelete();
		}
		
		// No Flash variable objects should exits at this point as the flash player 
		// is about to be deleted.
#if (FRONTEND_ENABLE_ALLOC_TRACKING && FLASHUTILS_TRACKALLOCS)
		if (FlashUtils::SFlashAllocTracker* pAllocTracker = FrontEndDefines::GetAllocTracker())
		{
			pAllocTracker->ReportUnreleasedVars();
		}
#endif

		SAFE_RELEASE(m_pFlashUI);
		 m_bBackgroundObjectLoaded = false;

		// Logs can possibly be interogated here, to find out what allocs exist 
		// if we hit a debug break.
		FrontEndDefines::ClearFlashLogs();
	}

	const bool gameRunning = IsGameActive();

	if(m_currentMenu != eFlM_WeaponCustomization && m_currentMenu != eFlM_NotSpecified)
	{
		const bool pleaseDontStopTheMusic = m_serializeWhileLoading && (m_currentMenu==eFlM_LoadingScreen);
		m_audio->LeaveMenu(gameRunning, pleaseDontStopTheMusic);
	}

	DestroyBackground();

	m_pMenuScreenManager->GetInvalidMenuData(m_menuData);
	m_screenStack.resize(0);
	m_currentScreenIndex = -1;
	m_currentScreen = eFFES_unknown;

	m_lastMenu = m_currentMenu;
	m_currentMenu = eFlM_NotSpecified;

	RemoveSchedule(eSchedule_Clear);

	if (gameRunning && !IsMenuOnDemandLoadingInProgress())
	{
		ToGame(initialisingMenu);
	}

	if (m_lastMenu)
	{
		if(m_lastMenu == eFlM_IngameMenu)
		{
			// On the in-game menu we delay disabling the post effect until we close the menu, otherwise the 
			// flash can render garbage because it uses the render target on a fade out
			CMenuRender3DModelMgr::SetPostEffect(false);
		}

		if (IsCustomizationMenu(m_lastMenu))
		{
			if(gEnv->bMultiplayer && currentScreen == eFFES_attachments)
			{
				g_pGameActions->FilterMPWeaponCustomizationMenu()->Enable(false);
			}
			else
			{
				g_pGameActions->FilterInfictionMenu()->Enable(false);
			}
		}
		else if (m_lastMenu == eFlM_Scoreboard)
		{
			g_pGameActions->FilterScoreboard()->Enable(false);
		}
		else if ((m_lastMenu == eFlM_IngameMenu || m_lastMenu == eFlM_SimplePause) && !m_bMenuOnDemandLoadingInProgress) // Don't want unload on demand to disable filter since still in menu state
		{
			g_pGameActions->FilterIngameMenu()->Enable(false);
		}
	}

	m_blockClose = false;

	if (ICVar* pCVar = gEnv->pConsole->GetCVar("hud_allowMouseInput"))
	{
		if (pCVar->GetIVal() != 0)
		{
			SetMouseShowing(false);
		}
	}
}


void CFlashFrontEnd::DestroyBackground()
{
	SAFE_RELEASE(m_backgroundFlashObj);
}


void CFlashFrontEnd::OnPostUpdate(float frameTime)
{
	INDENT_LOG_DURING_SCOPE(true, "During CFlashFrontEnd::OnPostUpdate, screen=%s...", (m_currentScreenIndex >= 0 && m_menuData.IsDataLoaded()) ? m_menuData.GetScreen(m_currentScreenIndex)->GetName() : "none");

#if defined(PS3) || defined(XENON)
	{
		const bool isGameActive = IsGameActive();
		if (!isGameActive)
		{
			// !!!HACK!!! prevent heavy tearing of attract video in main main due to lockless frame updates and insufficient load on main thread
			Sleep(10);
		}
	}
#endif

	float tmpFrameTime = frameTime;
	CorrectFrameTime(tmpFrameTime, true);
	UpdateShowSaveMessage(tmpFrameTime, true);

	//-----------------------------------------------------------------------------------------------------------
	//if (IsMenuActive(eFlM_Menu))
	//{
	//	ScreenLayoutManager* pLayoutManager = g_pGame->GetHUD()->GetLayoutManager();
	//	C2DRenderUtils* pRenderUtils = g_pGame->GetHUD()->Get2DRenderUtils();
	//	const float fWidth  = pLayoutManager->GetVirtualWidth();
	//	const float fHeight = pLayoutManager->GetVirtualHeight();

	//	pRenderUtils->PreRender();
	//	pLayoutManager->SetState(eSLO_FullScreen);
	//	pRenderUtils->DrawQuad(0.0f, 0.0f, fWidth, fHeight, ColorF(0.0f, 0.0f, 0.0f, 1.f));
	//	pRenderUtils->PostRender();
	//}
	//-----------------------------------------------------------------------------------------------------------

	bool allowPostUpdate = true;

	// If there has been and error while loading, remove flash loading and let the update deal with it.
	if (m_bFlashRenderingDuringLoad)
	{
		ProcessLoadTimeWarnings(frameTime);

		if (gEnv->bMultiplayer && m_errorHandling.HasError())
		{
			StopFlashRenderingDuringLoading();

			return;
		}
	}

	if(gEnv->pRenderer && gEnv->pRenderer->IsRenderingIntroMovies())
	{
		return;
	}

#if !defined(PS3) && !defined(XENON)
	CheckStereoChanged();
#endif //!defined(PS3) && !defined(XENON)

	if (m_bWaitForGameStartInput)
	{
		if (m_bForceUpdateSchedules)
			WorkSchedules();

		// if the video stopped playing, then input must have been processed to stop the video
		// so send the start game event
		if (!m_video.IsPlaying())
			gEnv->pSystem->GetISystemEventDispatcher()->OnSystemEvent(ESYSTEM_EVENT_LEVEL_GAMEPLAY_START, NULL, NULL);

		allowPostUpdate = false;
	}

	// make sure game has properly started before procesing any other stuff
	if (m_bWaitForGameStarted && allowPostUpdate)
	{
		bool okToBlockUpdate=true;

		if (m_errorHandling.HasError())
		{
			okToBlockUpdate=false;     // we must never block updates whenever we've got a fatal disconnect in flight.. stop getting stuck in black screens
		}

		if (okToBlockUpdate)
		{
			m_bWaitForGameStarted = !IsGameActive();
			allowPostUpdate = false;
		}
		else
		{
			m_bWaitForGameStarted = false;
		}
	}


	if (allowPostUpdate)
	{
		CorrectFrameTime(frameTime);

		WorkSchedules();
		UpdateTimers(frameTime);

#if !defined(_RELEASE)
		if (m_bGotoMultiplayerWaitingOnStorage)
		{
			//CryWatch("goto multiplayer waiting on storage");
		}

		DebugWatches();
#endif

		if(	!IsGameActive() && !IsMenuActive(CFlashFrontEnd::eFlM_LoadingScreen)
				&& m_loadingMovieMapFromLevel.empty() && m_loadingMovieMapFromMenu.empty() && !IsMenuOnDemandUnLoaded()
			)
		{
			if(!gEnv->bMultiplayer || !m_mpMenuHub || !m_mpMenuHub->HasConnectionFailed())
			{
				const char* path = FrontEndParser::AssembleCurrentPath((int)m_currentMenu, IsGameActive());
				if(!m_ignoreNoMenuUntilLoadingScreen && stricmp(path, m_menuData.GetPath()))
				{
					FE_LOG("No game active, reinitializing frontend ('%s' != '%s')", path, m_menuData.GetPath());

					g_pGame->GetHUD()->Unload(); // Unload the Hud (if it isn't already)

					if (m_ingameInited)
					{
						DestroyIngameMenu();
					}

					SetCurrentPreloadGroup(eFrontEndPreloadGroup_PreGameOnly); // All frontend assets preloaded after are pregameonly unless changed
					PreloadGroup("PreGameOnly");

					EFlashFrontEndScreens startScreen = eFFES_auto_first;

					if (m_mpMenuHub) // Multiplayer
					{
						startScreen = CMenuScreen::GetScreenTypeByName(m_mpMenuHub->GetCurrentLobbyServiceScreen());

						CGameLobbyManager *pLobbyManager = g_pGame->GetGameLobbyManager();
						if (pLobbyManager)
						{
							if (pLobbyManager->IsMultiplayer() && pLobbyManager->HaveActiveLobby(false))
							{
								if (!m_storedScreenStack.empty())
								{
									startScreen = eFFES_restore_stack;
								}
								else
								{
									CRY_ASSERT_MESSAGE(0,"BJ - Unable to goto game lobby - no screen stack available.");
								}
							}
						}
					}

					// Don't want to show the intro screens again if already shown
					if (startScreen == eFFES_auto_first && m_bIntroDone)
					{
						EFlashFrontEndScreens overrideScreen = eFFES_unknown;
						if(g_pGame->GetInviteAcceptedState() == CGame::eIAS_None)
						{
							if(g_pGameCVars->autotest_enabled)
							{
								overrideScreen = eFFES_profile_login;
							}
							else
							{
								const bool hasSignInOrOutEventOccured = g_pGame->SignInOrOutEventOccured();
								const bool hasExclusiveController = g_pGame->HasExclusiveControllerIndex();
								//const bool isSignedIn = GetISystem()->GetPlatformOS()->UserIsSignedIn(g_pGame->GetExclusiveControllerDeviceIndex());
								if(!hasSignInOrOutEventOccured && hasExclusiveController)
								{
									overrideScreen = eFFES_main;
								}
								else
								{
									overrideScreen = eFFES_saveicon;
								}
							}
							CryLog("setting override screen to %d", overrideScreen);
						}
						else
						{
							if(g_pGame->GetExclusiveControllerDeviceIndex() == g_pGame->GetInviteUser())
							{
								overrideScreen = eFFES_profile_login;
							}
						}
#if defined(XENON) || defined(PS3)
						ScheduleInitialize(eFlM_Menu, eFFES_splashscreen, overrideScreen);
#else	//defined(XENON) || defined(PS3)
						ScheduleInitialize(eFlM_Menu, overrideScreen);
#endif //defined(XENON) || defined(PS3)
					}
					else
					{
						ScheduleInitialize(eFlM_Menu, startScreen);
					}

					return;
				}
			}
		}

		if (m_mpMenuHub)
			m_mpMenuHub->Update(frameTime);

		m_pMinigameManager->Update(frameTime);

		if (CStoryInfoPopup::HasDelayedShow()) // Might have a delayed show if in-game since have to wait till update to be able to ondemand unload menu
		{
			CStoryInfoPopup::Show();
		}

		if(!IsMenuLoaded())
		{
			//update at least the video player, it might be used in game
			if(m_video.IsPlaying())
			{
				DrawBlackBackground();
				m_video.Update(frameTime, m_bAllowVideoAdvance, true);
			}
			g_pGame->GetWarnings()->Update(frameTime);
			m_errorHandling.Update();
			m_screenFader.Update(frameTime);
			return;
		}

		if (m_padButtonsDisplay)
		{
			m_padButtonsDisplay->GetPadButtonGroup(CPadButtonsDisplay::ePBG_Menu).Update(frameTime);
		}


#if defined(XENON) || defined(PS3)
		if (m_bWaitingForSignin)
		{
			IPlatformOS* os = GetISystem()->GetPlatformOS();
			unsigned int userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
			bool signedIn = os->UserIsSignedIn(userIndex);
			//#if defined(XENON)
			// Unknown_User == default user saving to memory (for non-HDD machines for example)
			// EPD must have a signed in user, so just return false
			signedIn |= !g_pGameCVars->g_EPD ? os->UserIsSignedIn(IPlatformOS::Unknown_User) : false; 
			//#endif
			if (signedIn)
			{
				if(!g_pGame->GetWarnings()->IsActive()) // Wait for all warnings to go away and head to main menu
				{
					m_bWaitingForSignin = false;

					ShowNextInitialScreen();
					
				}
			}
		}

#endif


		// Handle input repeat
		if (m_inputRepeatData.m_bHasRepeatInput)
		{
			float nextTimer = KEY_REPEAT_SPEED;
			float now = gEnv->pTimer->GetAsyncTime().GetMilliSeconds();

			if (now - m_inputRepeatData.m_fRepeatTimer > nextTimer)
			{
				// Action takes priority over plain input as its processed input
				if (m_inputRepeatData.m_bHasRepeatActionID)
				{
					OnAction(m_inputRepeatData.m_repeatActionID, m_inputRepeatData.m_iActionActivationMode, m_inputRepeatData.m_fActionValue, m_inputRepeatData.m_repeatEvent);
				}
				else
				{
					OnInputEvent(m_inputRepeatData.m_repeatEvent);
				}

				m_inputRepeatData.m_fRepeatTimer = now + nextTimer;
			}
		}

		int width = gEnv->pRenderer->GetNativeWidth();
		int height = gEnv->pRenderer->GetNativeHeight();

		if(m_currentResolution.x != width || m_currentResolution.y != height)
		{
			UpdateResolution(m_pFlashUI, width, height, m_currentMenu==eFlM_WeaponCustomization);
			m_currentResolution.x = width;
			m_currentResolution.y = height;
		}

		if (!IsGameActive())
		{
			ColorF cBlack(Col_Black);
			gEnv->pRenderer->ClearBuffer(FRT_CLEAR | FRT_CLEAR_IMMEDIATE,&cBlack);
		}

		if (m_currentMenu!=eFlM_Scoreboard)
		{
			CMenuScreen* pMenuScreen = m_menuData.GetScreen(m_currentScreenIndex);
			if( (m_currentScreenIndex<0 || (pMenuScreen != NULL && (pMenuScreen->IsFlagSet(eFMSF_NoIngameBackground)==false)))
					&& (MenuHasNanoGlass() == false)) // Don't draw black quad when nano glass it rendered
			{
				DrawBlackBackground();
			}
		}

		m_video.Update(frameTime, m_bAllowVideoAdvance, true);

		if(!m_video.IsPlaying() || m_video.IsBackground())
		{
			if (m_backgroundFlashObj)
			{
				m_backgroundFlashObj->Advance(frameTime);
				//m_backgroundFlashObj->Render(true);
				m_backgroundFlashObj->RenderRecordLockless();
				m_backgroundFlashObj->RenderPlaybackLockless(true);
			}

			if(m_currentScreenIndex>=0)
			{
				CMenuScreen* pMenuScreen = m_menuData.GetScreen(m_currentScreenIndex);
				if (pMenuScreen)
				{
					pMenuScreen->Update(frameTime);
				}
			}

			m_pFlashUI->Advance(frameTime);
			//m_pFlashUI->Render(true);
			m_pFlashUI->RenderRecordLockless();
			m_pFlashUI->RenderPlaybackLockless(true);
			m_pFlashUI->ResetDirtyFlags();
		}
		else
		{
			m_attractModeTimer = ATTRACT_MODE_TIMEOUT;
		}

		m_screenFader.Update(frameTime);

#if defined(ENABLE_DEBUG_FLASH_PLAYBACK)
		if (m_pDbgFlashPlayer)
		{
			m_pDbgFlashPlayer->Advance(frameTime);
			//m_pDbgFlashPlayer->Render(true);
			m_pDbgFlashPlayer->RenderRecordLockless();
			m_pDbgFlashPlayer->RenderPlaybackLockless(true);
		}
#endif

		g_pGame->GetWarnings()->Update(frameTime);

#if !defined(_RELEASE)
	DebugPost3DRenderer();
#endif
	}	else {
		m_screenFader.Update(frameTime);
	}

	if (m_pFriendInfo)
	{
		m_pFriendInfo->Update(frameTime);
	}

	m_errorHandling.Update();
}



void CFlashFrontEnd::CorrectFrameTime(float &frameTime, const bool temporary)
{
	float now = gEnv->pTimer->GetCurrTime(ITimer::ETIMER_UI);

	if(m_currentMenu == eFlM_LoadingScreen)
	{
		now = gEnv->pTimer->GetAsyncCurTime() ;
	}

	if(frameTime <= 0.0f)
	{
		frameTime = now - m_lastUpdateTime;

		if(frameTime <= 0.0f)
		{
			// last ditch attempt to rescue us
			frameTime = (1.f/30.f);
		}
	}

	if(!temporary)
	{
		m_lastUpdateTime = now;
	}
}



void CFlashFrontEnd::WorkSchedules()
{
	if (IsScheduled(eSchedule_GoTo))
	{
		RemoveSchedule(eSchedule_GoTo);
		if (!m_scheduleGoToParam.empty())
		{
			ScreenForward(m_scheduleGoToParam.c_str());
		}
	}

	if (IsScheduled(eSchedule_GoToClear))
	{
		RemoveSchedule(eSchedule_GoToClear);
		if (!m_scheduleGoToClearParam.empty())
		{
			SetScreenClearOthers(m_scheduleGoToClearParam.c_str());
		}
	}

	if (IsScheduled(eSchedule_GoToClear))
	{
		RemoveSchedule(eSchedule_GoToClear);
		if (!m_scheduleGoToClearParam.empty())
		{
			SetScreenClearOthers(m_scheduleGoToClearParam.c_str());
		}
	}

	if (IsScheduled(eSchedule_Back))
	{
		RemoveSchedule(eSchedule_Back);
		ScreenBack();
	}

	if (IsScheduled(eSchedule_GoBackTo))
	{
		RemoveSchedule(eSchedule_GoBackTo);
		if (!m_scheduleGoBackToParam.empty())
		{
			ScreenBackToScreen(m_scheduleGoBackToParam.c_str());
		}
		else
		{
			ScreenBack();
		}
	}

	if(IsScheduled(eSchedule_ClearPendingOptionValues))
	{
		RemoveSchedule(eSchedule_ClearPendingOptionValues);
		g_pGame->GetProfileOptions()->ClearPendingOptionValuesFromConfirmation();
		m_keyBindings.FlushChanges(false);
		if(m_pendingApplyFollowup == eSchedule_None)
		{
			SetScreen(m_currentScreenIndex, false, false);	//update the options to reflect the value reset
		}
		else
		{
			Schedule((EScheduledTask)m_pendingApplyFollowup);
			m_pendingApplyFollowup = eSchedule_None;
		}
	}

	if (IsScheduled(eSchedule_ApplyPendingOptionChanges))
	{
		RemoveSchedule(eSchedule_ApplyPendingOptionChanges);
		if(!m_keyBindings.HasUnboundRequiredKeybinds())
		{
			g_pGame->GetWarnings()->AddWarning("RequiredKeybinds", this);
		}
		else if(g_pGame->GetProfileOptions()->HasPendingOptionValuesWithConfirmation())
		{
			g_pGame->GetProfileOptions()->ApplyPendingOptionsValuesForConfirmation();
			g_pGame->GetWarnings()->AddWarning("TimedConfirmation", this);
		}
		else
		{
			Execute(eFECMD_apply_without_confirmation, "");
		}
	}

	if(IsScheduled(eSchedule_DeferredWeaponCustomization))
	{
		CActor* pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
		if(pActor)
		{
			CWeapon* pWeapon = pActor->GetWeapon(pActor->GetCurrentItemId());
			if(pWeapon)
			{
				if (!pWeapon->IsBusy() && !pWeapon->IsSelecting() && !pWeapon->IsDeselecting() && !pWeapon->IsZoomingInOrOut() && !pWeapon->IsZoomed())
				{
					RemoveSchedule(eSchedule_DeferredWeaponCustomization);
					RemoveSchedule(eSchedule_Clear);
					CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_ShowWeaponCustomization));
					Initialize(eFlM_WeaponCustomization, eFFES_attachments);
				}
			}
		}
	}

	if (IsScheduled(eSchedule_Clear))
	{
		RemoveSchedule(eSchedule_Clear);
		ClearWithWarningExceptions(m_warningExceptionsForScheduledClear, m_numWarningExceptionsForScheduledClear);
		m_numWarningExceptionsForScheduledClear = 0;
	}

	if (IsScheduled(eSchedule_Initialize))
	{
		RemoveSchedule(eSchedule_Initialize);
		// Schedule a goto before we go to our first screen so that we can check our "target screen" when we enter the first screen
		if ((m_scheduleScreenGoTo!=eFFES_auto_first) && (m_scheduleScreenGoTo!=eFFES_unknown) && (m_scheduleScreenGoTo!=m_currentScreen))
		{
			Initialize(m_scheduleMenu, m_scheduleScreen, m_scheduleScreenGoTo);
			m_scheduleScreenGoTo = eFFES_unknown;
		}
		else
		{
			Initialize(m_scheduleMenu, m_scheduleScreen);
		}
	}

	if (IsScheduled(eSchedule_Reload))
	{
		RemoveSchedule(eSchedule_Reload);
		
		const char* szLoadingLevelName = gEnv->pGame->GetIGameFramework()->GetLevelName();
		m_loadingMovieMapFromLevel = szLoadingLevelName;
		SetLoadingLevelName(szLoadingLevelName);
		if (g_pGameCVars->g_flashrenderingduringloading) 
		{
			m_bLoadWithFlash = true;
			g_pGame->GetIGameFramework()->ScheduleEndLevelNow(szLoadingLevelName);
		}
		else
		{
			ShowLevelVideo(szLoadingLevelName);
			m_loadingMovieMapFromLevel.clear();
		}
		m_isReloading = true;
	}

	if (IsScheduled(eSchedule_Quit))
	{
		RemoveSchedule(eSchedule_Quit);
		gEnv->pSystem->Quit();
	}

	if (IsScheduled(eSchedule_SwitchGame))
	{
		RemoveSchedule(eSchedule_SwitchGame);

		bool allowSwitch = true;
		if(m_switchGameMultiplayer)
		{
			IPlatformOS* pOS = gEnv->pSystem->GetPlatformOS();
			if(!gEnv->bMultiplayer && !pOS->UserIsSignedIn(g_pGame->GetExclusiveControllerDeviceIndex()))
			{
        if(gEnv->pLobby->GetLobbyServiceType() == eCLS_Online)
        {
          // If the player isn't signed in don't go.
          g_pGame->GetWarnings()->AddWarning("CantMultiplayerNoSignIn", this);
          allowSwitch = false;
        }
			}
		}

		if(allowSwitch)
		{
			// optical drive will be busy when swapping gametypes
			gEnv->pSystem->GetPlatformOS()->AllowOpticalDriveUsage(false);

			if (g_pGameCVars->g_flashrenderingduringloading && !m_bLoadWithFlash) 
			{
				m_bLoadWithFlash = true;
				StartFlashRenderingDuringLoading(false, true, true);
			}

			gEnv->pCryPak->LockReadIO(true);

			if (!m_switchGameMultiplayer)
			{
				m_errorHandling.OnLeaveMultiplayer(CErrorHandling::eEMR_Other);
			}

			g_pGame->InitGameType(m_switchGameMultiplayer);	// this stalls, hence the show loading screen marlarkey

			if (m_bLoadWithFlash)
			{
				StopFlashRenderingDuringLoading();
				m_video.StopCurrentVideo();
			}

			gEnv->pCryPak->LockReadIO(false);
			gEnv->pSystem->GetPlatformOS()->AllowOpticalDriveUsage(true);
		}
	}

	if (IsScheduled(eSchedule_AbortCutScene))
	{
		RemoveSchedule(eSchedule_AbortCutScene);
		if (gEnv->pMovieSystem)
		{
			for(int m=0; m<gEnv->pMovieSystem->GetNumPlayingSequences(); ++m)
			{
				IAnimSequence *pSeq = gEnv->pMovieSystem->GetPlayingSequence(m);
				if ((pSeq->GetFlags() & IAnimSequence::eSeqFlags_CutScene) == 0)
					continue;
				gEnv->pMovieSystem->AbortSequence(pSeq, false);
			}
		}
	}

	if(IsScheduled(eSchedule_RefreshCurrentScreen))
	{
		RemoveSchedule(eSchedule_RefreshCurrentScreen);
		SetScreen(m_currentScreenIndex, false, false);
	}

	if (IsScheduled(eSchedule_InitSystemResources))
	{
		CryLog("CFlashFrontEnd::WorkSchedules() Reinitialising system resources");
		gEnv->pRenderer->InitSystemResources(FRR_SYSTEM_RESOURCES);

		if (g_pGameCVars->g_flashrenderingduringloading && !m_bLoadWithFlash) 
		{
			m_bLoadWithFlash = true;
			StartFlashRenderingDuringLoading(false, true);
		}

		CFrontEndModelCache::Allow3dFrontEndAssets(true, true);
		CFrontEndModelCache::UpdateNeed3dFrontEndAssets();

		if (CMenuRender3DModelMgr::GetInstance() != NULL)
		{
			// Need to refresh the post effect param - gets wiped during the call to InitSystemResources
			gEnv->p3DEngine->SetPostEffectParam("Post3DRenderer_Active",1.0f,true);
		}

		if (m_bLoadWithFlash)
		{
			StopFlashRenderingDuringLoading();
			m_video.StopCurrentVideo();
		}

		RemoveSchedule(eSchedule_InitSystemResources);
	}

	if (IsScheduled(eSchedule_ApplyPendingOptionChangesWithoutConfirmation))
	{
		RemoveSchedule(eSchedule_ApplyPendingOptionChangesWithoutConfirmation);

		bool isChanged = false;

		CProfileOptions* pOptions = g_pGame->GetProfileOptions();
		assert(pOptions);

		const bool requiresRestart = pOptions->HasPendingOptionValuesWithRequiresRestart();
#if defined(PS3)
		//special case for ps3 so that the profile is not saved while stereo mode is switched
		//which would lead to race conditions
		const bool avoidSave = pOptions->HasPendingOptionValue("Stereo");
#else
		const bool avoidSave = false;
#endif

		// Need to show a warning when using frame compatible stereo mode to warn about overscan settings set from driver can cause problems
#if !defined(XENON) && !defined(PS3)
		const bool bStereoChanged = pOptions->HasPendingOptionValue("Stereo");
		if (bStereoChanged)
		{
			const char* szStereoValue = pOptions->GetPendingOptionValue("Stereo").c_str();
			if ( (strcmp(szStereoValue, "sidebyside") == 0) || (strcmp(szStereoValue, "interlaced") == 0) )
			{
				g_pGame->GetWarnings()->AddWarning("StereoFrameOverscanWarning", this);
			}
		}
#endif //!defined(XENON) && !defined(PS3)

		if (pOptions->HasPendingOptionValues())
		{
			const char* beforeControllerButtonLayout = g_pGame->GetControllerLayout(eControllerLayout_Button);
			const char* beforeControllerStickLayout = g_pGame->GetControllerLayout(eControllerLayout_Stick);

			pOptions->FlushPendingOptionValues();

			const char* afterControllerButtonLayout = g_pGame->GetControllerLayout(eControllerLayout_Button);
			const char* afterControllerStickLayout = g_pGame->GetControllerLayout(eControllerLayout_Stick);
			if ( (strcmp(beforeControllerButtonLayout, afterControllerButtonLayout) != 0) || 
				(strcmp(beforeControllerStickLayout, afterControllerStickLayout) != 0) )
			{
				g_pGame->SetControllerLayouts(afterControllerButtonLayout, afterControllerStickLayout, false);
			}
			isChanged = true;
		}
		if(m_keyBindings.HasChangedActions())
		{
			m_keyBindings.FlushChanges(true);
			isChanged = true;
		}

		PREFAST_SUPPRESS_WARNING(6240)
		if(isChanged && !avoidSave)
		{
			pOptions->SaveProfile();
		}

#if !defined(XENON) && !defined(PS3)
		if(requiresRestart)
		{
			g_pGame->GetWarnings()->AddWarning("ChangesRequireRestart", this);
		}
		else
#endif //!defined(XENON) && !defined(PS3)
		{
			if(m_pendingApplyFollowup == eSchedule_None)
			{
				Execute(eFECMD_back, "");
			}
			else
			{
				Schedule((EScheduledTask)m_pendingApplyFollowup);
				m_pendingApplyFollowup = eSchedule_None;
			}
		}
	}
}



void CFlashFrontEnd::UpdateTimers(const float frameTime)
{
	// only update attract timers when on the splashscreen and gamedata has intalled (for ps3)
	if(m_menuData.NumScreens() && m_currentScreenIndex>=0)
	{
		CMenuScreen* pScreen = m_menuData.GetScreen(m_currentScreenIndex);
		if(pScreen != NULL && pScreen->GetScreenType()==eFFES_splashscreen && g_pGame->GameDataInstalled() && g_pGame->GetInviteAcceptedState() == CGame::eIAS_None)
		{
			if (gEnv->pSystem->GetPlatformOS()->IsInstalling() == false)
			{
				float timer = m_attractModeTimer;
				if(timer > 0.0f)
				{
					timer -= frameTime;
					if(timer<=0.0f)
					{
						Execute(eFECMD_goto_attract_mode, "attract");
					}
				}
				m_attractModeTimer = timer;
			}
		}
	}
}



void CFlashFrontEnd::UpdateResolution(IFlashPlayer* pFlashPlayer, const int width, const int height, const bool scaleToHeight)
{
	if(!pFlashPlayer)
		return;

	const float assetWidth = (float)pFlashPlayer->GetWidth();
	const float assetHeight = (float)pFlashPlayer->GetHeight();

	const float renderWidth = (float)width;
	const float renderHeight = (float)height;

	const float pixelAR = gEnv->pRenderer->GetPixelAspectRatio();

	int viewportX=0, viewportY=0, viewportW=width, viewportH=height;
	float viewportAR=1.f;

#if defined(XENON) || defined(PS3) //probably back buffer scaling going on so don't affect the viewport as much here

	if(scaleToHeight)
	{
		const int proposedWidth = int_round( (renderHeight / assetHeight) * assetWidth);
		const int offset = int_round(0.5f * (float)(width - proposedWidth));
		viewportX = offset;
		viewportY = 0;
		viewportW = proposedWidth;
		viewportH = height;
		viewportAR = __fres(pixelAR);
	}
	else if ((renderWidth * __fres(renderHeight)) > MIN_ASPECT_RATIO)
	{
		const int offset = (pixelAR>1.0f) ? 0 : int_round((((renderWidth * pixelAR) - renderWidth) * 0.5f) * pixelAR);
		viewportX = offset;
		viewportY = 0;
		viewportW = width;
		viewportH = height;
		viewportAR = __fres(pixelAR);
	}
	else
	{
		viewportAR = __fres(pixelAR);
	}

#else

	if( (renderWidth * __fres(renderHeight)) > MIN_ASPECT_RATIO || scaleToHeight)
	{
		const int proposedWidth = int_round( (renderHeight / assetHeight) * assetWidth);
		const int offset = int_round(0.5f * (float)(width - proposedWidth));
		viewportX = offset;
		viewportY = 0;
		viewportW = proposedWidth;
		viewportH = height;
	}
	else
	{
		const int proposedHeight = int_round( (renderWidth / assetWidth) * assetHeight);
		const int offset = int_round(0.5f * (float)(height - proposedHeight));
		viewportX = 0;
		viewportY = offset;
		viewportW = width;
		viewportH = proposedHeight;
	}

#endif

	pFlashPlayer->SetViewport(viewportX, viewportY, viewportW, viewportH, viewportAR);

	if (m_backgroundFlashObj)
	{
		m_backgroundFlashObj->SetViewport(0, 0, width, height);
		m_backgroundFlashObj->SetViewScaleMode(IFlashPlayer::eSM_ExactFit);
	}
}



void CFlashFrontEnd::CheckStereoChanged()
{
	bool hasChanged = false;

	bool stereoEnabled = false;
	float newStereoStrength = 1.0f;

	gEnv->pRenderer->GetIStereoRenderer()->GetNVControlValues(stereoEnabled, newStereoStrength);

	const int newStereoMode = stereoEnabled ? 2 : 0;

	if(m_lastStereoMode != newStereoMode)
	{
		m_lastStereoMode = newStereoMode;
		if(ICVar* pCVar = gEnv->pConsole->GetCVar("r_StereoMode"))
		{
			if(pCVar->GetIVal() != newStereoMode)
			{
				hasChanged = true;
				pCVar->Set(newStereoMode);

				if (CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions())
				{
					pProfileOptions->ResetOverscanBorders();
				}
			}
		}
	}

	if(m_lastStereoStrength != newStereoStrength)
	{
		hasChanged = true;
		m_lastStereoStrength = newStereoStrength;
		if(ICVar* pCVar = gEnv->pConsole->GetCVar("r_stereoStrength"))
		{
			float finalStereoStrength = newStereoStrength * 0.01f + 0.5f;
			if(pCVar->GetFVal() != finalStereoStrength)
			{
				hasChanged = true;
				pCVar->Set(finalStereoStrength);
			}
		}
	}

	if(hasChanged)
	{
		g_pGame->GetProfileOptions()->SaveProfile();
		CMenuScreen* pMenuScreen = m_menuData.GetScreen(m_currentScreenIndex);
		if(pMenuScreen != NULL && pMenuScreen->GetScreenType()==eFFES_options_stereo)
		{
			//update the screen
			SetScreen(m_currentScreenIndex);
		}
	}
}


void CFlashFrontEnd::LoadBackground(EFlashMenus menu, bool flashBackground)
{
	if (flashBackground && !m_backgroundFlashObj )
	{
		const IFlashPlayer::ECategory cat = (menu == eFlM_IngameMenu || menu == eFlM_SimplePause) ? IFlashPlayer::eCat_Temp_TessHeavy : IFlashPlayer::eCat_Default;
		m_backgroundFlashObj = CFlash::CreateSafeFlashPlayerInstance("/libs/ui/menus_bg.gfx", cat);
		m_backgroundFlashObj->SetBackgroundAlpha(0.0f);
	}
}



void CFlashFrontEnd::InputScreenForward()
{
	if (m_currentScreenIndex >= 0)
	{
		CMenuScreen* pScreen = m_menuData.GetScreen(m_currentScreenIndex);
		if(pScreen != NULL && pScreen->AllowTabSwitching(true))
		{
			const int next = min(m_menuData.NumScreens()-1, m_currentScreenIndex+1);
			if(next != m_currentScreenIndex)
			{
				ScreenForward(next);
			}
		}
		else
		{
			m_pFlashUI->Invoke1("navigate", "rightbutton");
		}
	}
}



void CFlashFrontEnd::InputScreenBackward()
{
	if (m_currentScreenIndex >= 0)
	{
		CMenuScreen* pScreen = m_menuData.GetScreen(m_currentScreenIndex);
		if(pScreen != NULL && pScreen->AllowTabSwitching(false))
		{
			const int next = max(0, m_currentScreenIndex-1);
			if(next != m_currentScreenIndex)
			{
				ScreenForward(next);
			}
		}
		else
		{
			m_pFlashUI->Invoke1("navigate", "leftbutton");
		}
	}
}



void CFlashFrontEnd::HandleFSCommand(const char* pCommand, const char* pArgs, void* pUserData)
{
	FE_LOG("[CFlashFrontEnd] FSCommand: screen=\"%s\" command=\"%s\" args=\"%s\" data=%p", (m_currentScreenIndex >= 0) ? m_menuData.GetScreen(m_currentScreenIndex)->GetName() : "no screen active", pCommand?pCommand:"", pArgs?pArgs:"", pUserData);

	if ( m_pMinigameManager->OnCommand(pCommand, pArgs))
	{
		return;
	}
	else if( m_audio->HandleCommand(pCommand) )
	{
		return;
	}
	else if( g_pGame->GetProfileOptions()->IsOption(pCommand) )
	{
		g_pGame->GetProfileOptions()->SetOptionValue(pCommand, pArgs, true);
	}
	else if ( HandleCurrentScreenCommand(pCommand, pArgs, pUserData) )
	{
		// Handled by current screen
	}
	else if( m_mpMenuHub && m_mpMenuHub->HandleCommand(pCommand, pArgs, pUserData) )
	{
		// Handled by MP Menu
	}
	else if( EFlashFrontEndCommand command = GetCommand(pCommand) )
	{
		Execute(command, pArgs);
	}
	else // This is deprecated, path is for old code using OnCommand (HandleCommand should be used from now)
	{
		CurrentScreenCommand(pCommand, pArgs);
	}
}

bool CFlashFrontEnd::HandleCurrentScreenCommand(const char* szCommand, const char* szArgs, void* pUserData)
{
	if (m_currentScreenIndex >= 0)
	{
		if (m_menuData.GetScreen(m_currentScreenIndex)->HandleCommand(szCommand, szArgs, pUserData))
		{
			return true;
		}
	}

	return false;
}

void CFlashFrontEnd::CurrentScreenCommand(const char* pCommand, const char* pArgs)
{
	if (m_currentScreenIndex >= 0)
	{
		m_menuData.GetScreen(m_currentScreenIndex)->OnCommand(pCommand, pArgs);
	}
}

void CFlashFrontEnd::OnHardwareMouseEvent(int iX,int iY,EHARDWAREMOUSEEVENT eHardwareMouseEvent, int wheelDelta)
{
	m_pMinigameManager->OnHardwareMouseEvent(iX, iY, eHardwareMouseEvent, wheelDelta);

	if(!IsMenuLoaded())
		return;

	if(g_pGame->GetWarnings()->IsActive())
		return;

	if(!IsMouseEnabled())
		return;

	if(HARDWAREMOUSEEVENT_LBUTTONDOUBLECLICK == eHardwareMouseEvent)
	{
		//Handle double clicks

		if(HARDWAREMOUSEEVENT_LBUTTONDOUBLECLICK == eHardwareMouseEvent)
		{
			CRY_TODO(02, 10, 2011, "CFlashFrontEnd::OnHardwareMouseEvent: Refactor HardwareMouse into CryInput to allow double click usable in action mappings");

			const EControlScheme curControlScheme = GetCurControlScheme();
			if ( (curControlScheme == eControlScheme_Keyboard) || 
					 (curControlScheme == eControlScheme_KeyboardMouse) ) // Just to be safe cant execute on consoles
			{
				// Enable double clicking in the collectibles
				const EFlashFrontEndScreens curScreen = GetCurrentMenuScreen();
				if ( (curScreen == eFFES_imagegallery) ||
						 (curScreen == eFFES_dogtags) ||
						 (curScreen == eFFES_vehiclekeys) ||
						 (curScreen == eFFES_musicscore) ||
						 (curScreen == eFFES_videos) ||
						 (curScreen == eFFES_flashbacks) ||
						 (curScreen == eFFES_emailconversation) )
				{
					IFlashPlayer* pFlashPlayer = GetFlash();
					if (pFlashPlayer)
					{
						pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("HandleDoubleClick"));
					}
				}
			}
		}
	}
	else
	{
		SFlashCursorEvent::ECursorState eCursorState = SFlashCursorEvent::eCursorMoved;
		if(HARDWAREMOUSEEVENT_LBUTTONDOWN == eHardwareMouseEvent)
		{
			eCursorState = SFlashCursorEvent::eCursorPressed;
		}
		else if(HARDWAREMOUSEEVENT_LBUTTONUP == eHardwareMouseEvent)
		{
			eCursorState = SFlashCursorEvent::eCursorReleased;
		}

		{
			int x(iX), y(iY);
			m_pFlashUI->ScreenToClient(x,y);
			m_pFlashUI->SendCursorEvent(SFlashCursorEvent(eCursorState,x,y));

			if(!gEnv->IsEditor())
			{
				m_virtualMousePos.x = (float)iX * __fres((float)m_currentResolution.x);
				m_virtualMousePos.y = (float)iY * __fres((float)m_currentResolution.y);
			}
		}

#if defined(ENABLE_DEBUG_FLASH_PLAYBACK)
		if(m_pDbgFlashPlayer)
		{
			int x(iX), y(iY);
			m_pDbgFlashPlayer->ScreenToClient(x,y);
			m_pDbgFlashPlayer->SendCursorEvent(SFlashCursorEvent(eCursorState,x,y));
		}
#endif
	}
}



bool CFlashFrontEnd::OnInputEvent(const SInputEvent &rInputEvent)
{	
	if(gEnv->IsDedicated() || rInputEvent.keyId == eKI_SYS_Commit || gEnv->pConsole->GetStatus() || !m_bAllowProcessInput)
	{
/*
		// if warning message needs to be processed whatsoever, uncomment this code
		// and check UpdateLoadtime in CSystem as well
		if(m_keyBindings.OnInputEvent(rInputEvent))
		{
			return true;
		}

		CWarningsManager* pWarnings = g_pGame->GetWarnings();
		if(pWarnings && pWarnings->IsActive())
		{
			return pWarnings->OnInputEvent(rInputEvent);
		}
*/

		return false;
	}

	if(rInputEvent.keyId == eKI_Enter && (rInputEvent.modifiers&eMM_Alt) != 0)
	{
		// we don't want to have the "switch fullscreen" action also confirm a menu item
		// returning true so no other processing happens (e.g. actions)
		return true;
	}

	m_attractModeTimer = ATTRACT_MODE_TIMEOUT;
	const bool bMenuLoaded = IsMenuLoaded();
	const bool bEditor = gEnv->IsEditor();

	bool bHandled = false;
#if !defined(XENON) && !defined(PS3)
	// For PC, Need to update all UI when disconnecting and reconnecting device
	if (rInputEvent.deviceType == eIDT_Gamepad)
	{
		if (rInputEvent.keyId == eKI_SYS_DisconnectDevice)
		{
			const int iNewConnectedControllDeviceCount = m_connectedControllerDeviceCount - 1;
			m_connectedControllerDeviceCount = iNewConnectedControllDeviceCount;
			CRY_ASSERT(m_connectedControllerDeviceCount >= 0);
			if (iNewConnectedControllDeviceCount == 0) // Only showing if disconnected last controller
			{
				SetCurControlScheme(eControlScheme_KeyboardMouse);
			}

			bHandled = true;
		}
		else if (rInputEvent.keyId == eKI_SYS_ConnectDevice)
		{
			m_connectedControllerDeviceCount++;
		}
		else if (rInputEvent.keyId == eKI_XI_Disconnect || rInputEvent.keyId == eKI_XI_Connect) // Block deprecated msgs (Otherwise would trigger a controlscheme change)
		{
			bHandled = true;
		}
	}
#endif

	// Handle control scheme automatic switching
	if (!bHandled && rInputEvent.deviceType != m_prevUsedDevice)
	{
#if !defined(XENON) && !defined(PS3)
		if (rInputEvent.deviceType == eIDT_Keyboard)
		{
			SetCurControlScheme(eControlScheme_Keyboard);
		}
		else if (rInputEvent.deviceType == eIDT_Mouse)
		{
			SetCurControlScheme(eControlScheme_KeyboardMouse);
		}
		else if (rInputEvent.deviceType == eIDT_Gamepad)
#endif
		{
			#if defined(PS3)
				SetCurControlScheme(eControlScheme_PS3Controller);
			#elif defined(XENON) || defined(ANDROID)
				SetCurControlScheme(eControlScheme_XBoxController);
			#else // Support PC using Xbox controller
				// After controller disconnect msg is received, controller input msgs are still received (i.e. stick resetting)
				if (m_connectedControllerDeviceCount > 0)
				{
					SetCurControlScheme(eControlScheme_XBoxController);
				}
			#endif
		}
	}

#if defined(XENON) || defined(PS3)
	// Need to update pad button display when disconnecting and reconnecting device
	// If disconnecting controller, it will be hidden
	// Input event is first processed in Game::OnInputEvent
	if ( (rInputEvent.keyId == eKI_SYS_DisconnectDevice || rInputEvent.keyId == eKI_XI_Disconnect) ||
			 (rInputEvent.keyId == eKI_SYS_ConnectDevice || rInputEvent.keyId == eKI_XI_Connect) )
	{
		if(g_pGame->HasExclusiveControllerIndex())
		{
			if (m_padButtonsDisplay)
			{
				m_padButtonsDisplay->OnControlSchemeChanged(m_curControlScheme); // Refresh buttons showing if connected or disconnected
			}
		}
	}
#endif

	if (bMenuLoaded)
	{
		// Key repeat handling
		if(rInputEvent.state == eIS_Pressed)
		{
			switch (rInputEvent.keyId)
			{
				// Supported repeated inputs (To repeat keys now, use actions with holdRepeatDelay)
				case eKI_Backspace:
				{
					float repeatDelay = KEY_REPEAT_DELAY;
					float now = gEnv->pTimer->GetAsyncTime().GetMilliSeconds();

					m_inputRepeatData.m_bHasRepeatInput = true;
					m_inputRepeatData.m_bHasRepeatActionID = false;
					m_inputRepeatData.m_fRepeatTimer = now+repeatDelay;
					m_inputRepeatData.m_repeatEvent = rInputEvent;
				}
			};
		}
		else if (rInputEvent.state == eIS_Released) // This happens also for repeated actions
		{
			m_inputRepeatData.Clear();
		}
	}

	if(m_keyBindings.OnInputEvent(rInputEvent))
	{
		return true;
	}

	CWarningsManager* pWarnings = g_pGame->GetWarnings();
	if(pWarnings != NULL && pWarnings->IsActive())
	{
		return pWarnings->OnInputEvent(rInputEvent);
	}

	if (m_pMinigameManager->OnInputEvent(rInputEvent))
	{
		return true;
	}

	// All nongeneral handling of inputs should be moved to OnAction (Either in frontend or overridden in derived MenuObject)
	const bool bIsCutScenePlaying = g_pGame->GetHUD()->IsCutScenePlaying();
	if(bIsCutScenePlaying && !bMenuLoaded)
	{
		if(g_pGame->GetHUD()->IsCutSceneSkippable())
		{
			if(!FrontEndUtils::IsMovementKey(rInputEvent.keyId))
			{
				SHUDEvent event(eHUDEvent_OnShowSkippablePrompt);
				event.AddData(SHUDEventData(true));
				CHUDEventDispatcher::CallEvent(event);
			}
		}
	}

	if(m_video.IsPlaying() && !m_video.IsBackground())
	{
		return m_video.OnInputEvent(rInputEvent);
	}

	if(bMenuLoaded)
	{
		if(rInputEvent.deviceType == eIDT_Keyboard)
		{
			if(eIS_Pressed == rInputEvent.state || eIS_Released == rInputEvent.state)
			{
				m_input.Input(m_pFlashUI, rInputEvent);
			}
		}
		else if(rInputEvent.deviceType == eIDT_Gamepad)
		{
			if(m_controllerMouse.IsActive())
			{
				m_controllerMouse.Input(rInputEvent);

				if(gEnv->bMultiplayer && m_currentScreen == eFFES_map)
				{
					CPlayer* pClientPlayer = static_cast<CPlayer*> (gEnv->pGame->GetIGameFramework()->GetClientActor());
					
					if(pClientPlayer && pClientPlayer->IsPerkActive(ePerk_MicrowaveBeam))
					{
#if defined(PS3)
						EKeyId rightThumbX = eKI_PS3_StickRX;
						EKeyId rightThumbY = eKI_PS3_StickRY;
#else
						EKeyId rightThumbX = eKI_XI_ThumbRX;
						EKeyId rightThumbY = eKI_XI_ThumbRY;
#endif

						SInputSymbol* x = gEnv->pInput->LookupSymbol(eIDT_Gamepad, 0, rightThumbX);
						SInputSymbol* y = gEnv->pInput->LookupSymbol(eIDT_Gamepad, 0, rightThumbY);
						if(x && y)
						{
							float total = fabsf(x->value) + fabsf(y->value);
							if(total > 0.8f)
							{
								float deg = RAD2DEG(atan2(-y->value, x->value));
								m_pFlashUI->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("setArrowRotation"), deg);
							}
						}
					}
				}
			}
		}
		else if(rInputEvent.deviceType == eIDT_Mouse)
		{
			if(m_controllerMouse.IsActive())
			{
				m_controllerMouse.SetRealMouse(true);
			}
		}
	}

	bool handled = false;
	CMenuScreen* pCurrentScreen = NULL;
	// Handling can now be done in each class, refactor other code later, for now, just allow screen / menuobject handling
	if (m_currentScreenIndex >= 0)
	{
		pCurrentScreen = m_menuData.GetScreen(m_currentScreenIndex);
		if(pCurrentScreen)
		{
			handled = pCurrentScreen->OnInputEvent(rInputEvent);
			if (handled) // Was handled by screen / menuobjects inside screen
			{
				return true;
			}
		}
	}

	if(rInputEvent.state==eIS_Pressed)
	{
		if(IsGameActive() && m_blockClose==false && m_ignoreMenuOpeningUntilDefaultHUDStateIsSet==false)
		{
			if(bMenuLoaded)
			{
				if(!bEditor && (rInputEvent.keyId == eKI_XI_Start || rInputEvent.keyId == eKI_Escape || rInputEvent.keyId == eKI_PS3_Start))
				{
					if(m_currentMenu==eFlM_Scoreboard)	// On scoreboard can open ingame menu
					{
						Initialize(eFlM_IngameMenu);
						handled = true;
					}
					else if (m_currentMenu==eFlM_IngameMenu)
					{
						const bool hasPendingChanges = g_pGame->GetProfileOptions()->HasPendingOptionValues() || m_keyBindings.HasChangedActions();
						if(hasPendingChanges)
						{
							m_pendingApplyFollowup = eSchedule_Clear;
							g_pGame->GetWarnings()->AddWarning("PendingApply", this);
						}
						else if(m_currentScreen != eFFES_map)	//you can't close the map screen.... I blame design
						{
							Schedule(eSchedule_Clear);
						}
						handled = true;
					}
					else if (IsCustomizing())
					{
						Initialize(eFlM_IngameMenu);
						handled = true;
					}
				}
			}
			else
			{
				if(!bEditor && (rInputEvent.keyId == eKI_XI_Start || rInputEvent.keyId == eKI_Escape || rInputEvent.keyId == eKI_PS3_Start))
				{
					if (!bIsCutScenePlaying)
					{
						Initialize(eFlM_IngameMenu);

						SHUDEvent event(eHUDEvent_OnCustomInputAction);
						event.AddData(SHUDEventData("storyinfo_openitem"));
						CHUDEventDispatcher::CallEvent(event);
					}
					
					handled = true;
				}
			}
		}

		if (bMenuLoaded && handled==false)
		{
			if(rInputEvent.deviceType == eIDT_Gamepad)
			{
				if (rInputEvent.keyId == eKI_XI_Start || rInputEvent.keyId == eKI_PS3_Start)
				{
					m_pFlashUI->Invoke1("navigate", "start");
					//return true; // Removed as it blocks any start menu actions. I think only the splash screen uses this.
				}
#if !defined(PS3) && !defined(XENON)
				else if(!IsGameActive() && IsMenuActive(eFlM_Menu) && pCurrentScreen && pCurrentScreen->GetScreenType() == eFFES_main)
				{
					bool pressedBack = (rInputEvent.keyId==eKI_XI_B) || (rInputEvent.keyId==eKI_PS3_Circle);
					const bool forwardBackSwapped = (gEnv->pInput->GetPlatformFlags() & eIPF_SwapFrontEndForwardAndBack);
					if(forwardBackSwapped)
					{
						pressedBack = (rInputEvent.keyId==eKI_XI_A) || (rInputEvent.keyId==eKI_PS3_Cross);
					}

					if(pressedBack)
					{
						g_pGame->GetWarnings()->AddWarning("Exit", this);
					}
				}
#endif //!defined(PS3) && !defined(XENON)
			}

			if(rInputEvent.deviceType == eIDT_Keyboard || rInputEvent.deviceType == eIDT_Mouse)
			{
				if (rInputEvent.keyId == eKI_Escape)
				{
					// OnInputEvent still contains hardcoded inputs (After input changes are in, move all hardcoded to actions)
					// This should be in an action menu_exit, handled together with the above code which opens the menus
					// Need this to allow escape to go back in menus in main menu
					if (!IsGameActive() || IsMenuActive(eFlM_Menu))
					{
						if (IsMenuActive(eFlM_Menu) && pCurrentScreen && pCurrentScreen->GetScreenType() == eFFES_main)
						{
							g_pGame->GetWarnings()->AddWarning("Exit", this);
						}
						else
						{
							m_pFlashUI->Invoke1("navigate", "back");
						}

						return true;
					}
				}
			}
		}
	}
	if (rInputEvent.deviceType == eIDT_Gamepad && (m_currentMenu == eFlM_Menu || m_currentMenu == eFlM_LanguageSelection))
	{
		if(rInputEvent.keyId == eKI_XI_ThumbRX || rInputEvent.keyId == eKI_PS3_StickRX)
		{
			m_pFlashUI->Invoke1("consoleScreenRotationX", rInputEvent.value * 640.f);
			return true;
		}
		else if(rInputEvent.keyId ==  eKI_XI_ThumbRY || rInputEvent.keyId == eKI_PS3_StickRY)
		{
			m_pFlashUI->Invoke1("consoleScreenRotationY", rInputEvent.value  * 480.f);
			return true;
		}
	}
	

	return false;
}



bool CFlashFrontEnd::OnInputEventUI( const SInputEvent &rInputEvent )
{
	CWarningsManager* pWarnings = g_pGame ? g_pGame->GetWarnings() : NULL;
	if(pWarnings != NULL && pWarnings->IsActive())
	{
		pWarnings->OnInputEventUI(rInputEvent);
		return false;
	}

	if (m_pMinigameManager->OnInputEventUI(rInputEvent))
	{
		return true;
	}

	m_input.Input(m_pFlashUI, rInputEvent);
	return false;
}

bool CFlashFrontEnd::OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent)
{
	if(gEnv->IsDedicated() || inputEvent.keyId == eKI_SYS_Commit || gEnv->pConsole->GetStatus())
		return false;

	m_attractModeTimer = ATTRACT_MODE_TIMEOUT;

	const CGameActions& actions = g_pGame->Actions();
	bool handled = false;
	bool bGameActive = IsGameActive();
	bool bIsPostMatch = false;

	CGameRules *pGameRules = g_pGame->GetGameRules();
	IGameRulesStateModule *pStateModule = pGameRules ? pGameRules->GetStateModule() : NULL;
	if (pStateModule && pStateModule->GetGameState() == IGameRulesStateModule::EGRS_PostGame)
	{
		// If it's post match don't let you open scoreboard or infiction menus
		bIsPostMatch = true;
	}

	const bool isCutScenePlaying = g_pGame->GetHUD()->IsCutScenePlaying();
	const bool isCutSceneTrainRide = isCutScenePlaying && g_pGameActions->FilterCutsceneTrain()->Enabled(); 
	const bool isFMVPlaying = (m_video.IsPlaying() && !m_video.IsBackground());
	
	const bool skipCutscene = action==actions.skip_cutscene;
	bool forwardBackSwapped = (gEnv->pInput->GetPlatformFlags() & eIPF_SwapFrontEndForwardAndBack);
	const bool skipLoadingScreen = forwardBackSwapped ? action==actions.skip_loadingscreen_switched : action==actions.skip_loadingscreen;

	const bool isLoadingScreen = IsMenuActive(CFlashFrontEnd::eFlM_LoadingScreen) || m_bFlashRenderingDuringLoad;

	if((isCutScenePlaying || isFMVPlaying) && (skipCutscene || skipLoadingScreen))
	{
		if(isFMVPlaying)
		{
			if(isLoadingScreen && (skipCutscene || skipLoadingScreen))
			{
				if(m_bFlashLoadingFinished || !m_bLoadWithFlash)
				{
					m_video.SkipVideo();
				}
			}
			else if(skipCutscene)
			{
				if(!IsGameActive())
				{
					m_video.SkipVideo();
				}
				else if((m_video.GetFlags()&eVideoFlag_Skippable)!=0)
				{
					m_video.SkipVideo();
				}
#if !defined(_RELEASE)
				else
				{
					m_video.PauseCurrentVideo(true);
					g_pGame->GetWarnings()->AddWarning("SkipVideoNonskippable", this, eWarningFlag_Default|eWarningFlag_PauseMusic);
				}
#endif
			}

			return true;
		}

		if(isCutScenePlaying && skipCutscene)
		{
			if(g_pGame->GetHUD()->IsCutSceneSkippable())
			{
				Schedule(eSchedule_AbortCutScene);
			}
#if !defined(_RELEASE)
			else
			{
				g_pGame->GetWarnings()->AddWarning("SkipCutsceneNonskippable", this, eWarningFlag_Default|eWarningFlag_PauseMusic);
			}
#endif
			return true;
		}
	}

	if(isLoadingScreen || isFMVPlaying)
	{
		//don't react to any other inputs while loading screen or full screen movie is displayed
		return false;
	}

	if (bGameActive && (!isCutScenePlaying || isCutSceneTrainRide) && !bIsPostMatch)
	{
		bool actionCanCloseMenu = (action == actions.special && inputEvent.keyId != eKI_XI_B) || (action == actions.attack1_xi && inputEvent.deviceType == eIDT_Gamepad);

		CActor* pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
		if (!m_bIgnoreInfictionScoreboardOpen && action == actions.menu_open_customizeweapon && (pActor && !(pActor->IsStillWaitingOnServerUseResponse())))
		{
			if (!IsMenuLoaded())
			{
				CWeapon* pWeapon = pActor->GetWeapon(pActor->GetCurrentItemId());
				if(pWeapon)
				{
					if (!pWeapon->IsBusy() && !pWeapon->IsSelecting() && !pWeapon->IsDeselecting() && !pWeapon->IsZoomingInOrOut() && !pWeapon->IsZoomed())
					{
						CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_ShowWeaponCustomization));

						Initialize(eFlM_WeaponCustomization, eFFES_attachments);
					}
					else
					{
						Schedule(eSchedule_DeferredWeaponCustomization);
					}
				}

				return true;
			}
			else
			{
				CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_ShowWeaponCustomization));

				if (GetCurrentMenuScreen() == eFFES_perks)
				{
					Initialize(eFlM_WeaponCustomization, eFFES_attachments);
					return true;
				}
			}
		}
		else if (m_blockClose==false && 
						 (action == actions.menu_close_customizeweapon || actionCanCloseMenu))
		{
			if (IsMenuActive(eFlM_WeaponCustomization))
			{
				if (gEnv->bMultiplayer && inputEvent.deviceType == eIDT_Gamepad)
				{
					if (inputEvent.state == eIS_Pressed)
					{
						m_bIgnoreInfictionScoreboardOpen = true;
					}
				}

				if(actionCanCloseMenu)
				{
					if(CMenuScreen* pCurrentScreen = m_menuData.GetScreen(m_currentScreenIndex))
					{
						pCurrentScreen->OnAction(action, activationMode, value, inputEvent);
					}
				}

				Schedule(eSchedule_Clear);
				return true;
			}
			else // Already closed but haven't reset blocking flag
			{
				if (m_bIgnoreInfictionScoreboardOpen && inputEvent.state == eIS_Released)
				{
					m_bIgnoreInfictionScoreboardOpen = false;
					bool eventHandled = !(action == actions.attack1_xi && inputEvent.deviceType == eIDT_Gamepad);
					return eventHandled;
				}
			}
			RemoveSchedule(eSchedule_DeferredWeaponCustomization);
		}
		else if (!gEnv->bMultiplayer && 
						 !m_bIgnoreInfictionScoreboardOpen &&
						 action == actions.menu_open_customizeperks)
		{
			if (!IsMenuLoaded())
			{
				CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_ShowPerkCustomization));

				RemoveSchedule(eSchedule_DeferredWeaponCustomization);
				Initialize(eFlM_SuitCustomization);
				return true;
			}
			else
			{
				if (GetCurrentMenuScreen() == eFFES_attachments)
				{
					CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_ShowPerkCustomization));

					RemoveSchedule(eSchedule_DeferredWeaponCustomization);
					Initialize(eFlM_SuitCustomization);
					return true;
				}
			}
		}
		else if (!gEnv->bMultiplayer &&
						 m_blockClose==false && 
						 action == actions.menu_close_customizeperks)
		{
			if (IsMenuActive(eFlM_SuitCustomization))
			{
				if (inputEvent.deviceType == eIDT_Gamepad)
				{
					if (inputEvent.state == eIS_Pressed)
					{
						m_bIgnoreInfictionScoreboardOpen = true;
					}
				}

				Schedule(eSchedule_Clear);
				return true;
			}
			else // Already closed but haven't reset blocking flag
			{
				if (m_bIgnoreInfictionScoreboardOpen && inputEvent.state == eIS_Released)
				{
					m_bIgnoreInfictionScoreboardOpen = false;
					return true;
				}
			}
		}
	}

	// Handling for open & closing the MP scoreboard
	if (gEnv->bMultiplayer && bGameActive && !bIsPostMatch && !m_bIgnoreInfictionScoreboardOpen && (action == actions.menu_scoreboard_open))
	{
		if (!IsMenuActive())
		{
				FE_LOG("OnAction *menu_scoreboard_open* - Scoreboard initialising as keybind triggered this event");
				Initialize(eFlM_Scoreboard, eFFES_scoreboard);
				return true;
			}
		}
	else if (gEnv->bMultiplayer && bGameActive && !bIsPostMatch && (action == actions.menu_scoreboard_close))
	{
		if(m_blockClose==false && IsMenuActive(eFlM_Scoreboard))
		{
			if (inputEvent.deviceType == eIDT_Gamepad)
			{
				if (inputEvent.state == eIS_Pressed)
				{
					m_bIgnoreInfictionScoreboardOpen = true;
				}
			}
	#if defined(XENON) || defined(PS3)
			if (inputEvent.state != eIS_Released)	// PC Only - close on release
	#endif
			{
				Schedule(eSchedule_Clear);
				return true;
			}
		}
		else
		{
			if (m_bIgnoreInfictionScoreboardOpen && inputEvent.state == eIS_Released)
			{
				m_bIgnoreInfictionScoreboardOpen = false;
				return true;
			}
		}
	}

	if (gEnv->bMultiplayer && (action == actions.voice_chat_talk))
	{
		INetwork* pNetwork = gEnv->pNetwork;
		ICryLobby* pNetworkLobby = pNetwork ? pNetwork->GetLobby() : NULL;
		ICryLobbyService* pNetworkService = pNetworkLobby ? pNetworkLobby->GetLobbyService() : NULL;
		ICryVoice* pVoice = pNetworkService ? pNetworkService->GetVoice() : NULL;
		if (pVoice)
		{
			if (activationMode == eAAM_OnPress)
			{
				pVoice->PushToTalkButtonDown(g_pGame->GetExclusiveControllerDeviceIndex());
			}
			else if (activationMode == eAAM_OnRelease)
			{
				pVoice->PushToTalkButtonUp(g_pGame->GetExclusiveControllerDeviceIndex());
			}
		}
	}

	CWarningsManager* pWarnings = g_pGame->GetWarnings();
	if(pWarnings != NULL && pWarnings->IsActive())
	{
		if (pWarnings->OnAction(action, activationMode, value, inputEvent))
		{
			return true;
		}
	}

	if (m_pMinigameManager->OnAction(action, activationMode, value, inputEvent))
	{
		return true;
	}

	// This is called after OnInputEvent so all the checks are already done if made it here
	if (IsMenuLoaded())
	{
		// Pass input to the screen
		if (m_currentScreenIndex >= 0)
		{
			const char* forwardCmd = "confirm";
			const char* backCmd = "back";
			if(forwardBackSwapped)
			{
				forwardCmd = "back";
				backCmd = "confirm";
			}

			CMenuScreen* pCurrentScreen = m_menuData.GetScreen(m_currentScreenIndex);
			if(pCurrentScreen)
			{
				// Want to handle recursively so children can override
				handled = pCurrentScreen->OnAction(action, activationMode, value, inputEvent);
				if (handled) // Was handled by screen / menuobjects inside screen
				{
					return true;
				}

				// Handle actions associated with every screen
				if (action == actions.menu_scrollup)
				{
					m_pFlashUI->Invoke1("navigate", "scrollup");
					handled = true;
				}
				else if (action == actions.menu_scrolldown)
				{
					m_pFlashUI->Invoke1("navigate", "scrolldown");
					handled = true;
				}
				else if (action == actions.menu_fcommand1)
				{
					m_pFlashUI->Invoke1("navigate", "f1");
					handled = true;
				}
				else if (action == actions.menu_fcommand2)
				{
					m_pFlashUI->Invoke1("navigate", "f2");
					handled = true;
				}
				else if (action == actions.menu_switchtab_left)
				{
					InputScreenBackward();
					handled = true;
				}
				else if (action == actions.menu_switchtab_right)
				{
					InputScreenForward();
					handled = true;
				}
				else if (action == actions.menu_confirm || action == actions.menu_confirm2)
				{
					m_pFlashUI->Invoke1("navigate", forwardCmd);
					m_pFlashUI->Invoke1("navigate", "a");
					handled = true;
				}
				else if (action == actions.menu_back)
				{
					m_pFlashUI->Invoke1("navigate", backCmd);
					m_pFlashUI->Invoke1("navigate", "b");
					handled = true;
				}
				else if (action == actions.menu_exit)
				{
					m_pFlashUI->Invoke1("navigate", "exit");
					handled = true;
				}
				else if (action == actions.menu_back_select)
				{
					if(bGameActive && m_blockClose==false && IsCustomizing()) 
					{
						if(!(GetCurrentMenuScreen() == eFFES_attachments || GetCurrentMenuScreen() == eFFES_perks))
						{
							Schedule(eSchedule_Clear);
							handled = true;
						}
					}
				}
				else if (action == actions.menu_input_1)
				{
					m_pFlashUI->Invoke1("navigate", "y");
					handled = true;
				}
				else if (action == actions.menu_input_2)
				{
					m_pFlashUI->Invoke1("navigate", "x");
					handled = true;
				}
				else if (action == actions.menu_tab)
				{
					m_pFlashUI->Invoke1("navigate", "tab");
					handled = true;
				}
				else if (action == actions.menu_mp_challenges_open)
				{
					m_pFlashUI->Invoke1("navigate", "mp_challenges_open");
					handled = true;
				}
				else if (action == actions.menu_friends_open && gEnv->bMultiplayer)
				{
					m_pFlashUI->Invoke1("navigate", "friends_open");
					handled = true;
				}

				// Want to be able to still move in the infliction menu
				if (IsCustomizing())
				{
					if (action == actions.menu_up)
					{
						m_pFlashUI->Invoke1("navigate", "up");
					}
					else if (action == actions.menu_down)
					{
						m_pFlashUI->Invoke1("navigate", "down");
					}
					else if (action == actions.menu_left)
					{
						m_pFlashUI->Invoke1("navigate", "left");
					}
					else if (action == actions.menu_right)
					{
						m_pFlashUI->Invoke1("navigate", "right");
					}
				}
				else
				{
					if (action == actions.menu_up)
					{
						m_pFlashUI->Invoke1("navigate", "up");
						handled = true;
					}
					else if (action == actions.menu_down)
					{
						m_pFlashUI->Invoke1("navigate", "down");
						handled = true;
					}
					else if (action == actions.menu_left)
					{
						m_pFlashUI->Invoke1("navigate", "left");
						handled = true;
					}
					else if (action == actions.menu_right)
					{
						m_pFlashUI->Invoke1("navigate", "right");
						handled = true;
					}
				}
			}
		}
	}

	return handled;
}

void CFlashFrontEnd::OnLevelNotFound(const char *levelName)
{
	FE_LOG("CFlashFrontEnd::OnLevelNotFound %s", levelName ? levelName : "");
	
	if(m_mpMenuHub)
	{
		CErrorHandling::ENonFatalError error = CErrorHandling::eNFE_HostMigrationFailed;
		
		CDLCManager *pDLCManager = g_pGame->GetDLCManager();
		if (pDLCManager != NULL && pDLCManager->GetRequiredDLCsForLevel(levelName))
		{
			error = CErrorHandling::eNFE_DLCLoadingFailed;
		}

		FE_LOG("OnLevelNotFound error %d", error);

		if (m_errorHandling.OnNonFatalError(error, true))
		{
			CGameLobby *pGameLobby = g_pGame->GetGameLobby();
			if (pGameLobby)
			{
				pGameLobby->LeaveSession(true, false);
			}
		}
	}
}

void CFlashFrontEnd::OnLoadingStart(ILevelInfo *pLevel)
{
	if(gEnv->IsEditor())
		return;

	m_bIntroDone = true;

	FE_LOG("OnLoadingStart %d", m_bLoadWithFlash);

	if (!m_bLoadWithFlash)
	{
		m_video.Clear();

		if (m_currentMenu!=eFlM_LoadingScreen)
		{
			ShowLoadingScreen();
		}		
	}
	else
	{
		if (IsMenuLoaded())
		{
			Clear();
		}
	}

	if(pLevel)
	{
		CryFixedStringT<64> option(pLevel->GetName());
		option.append(".maxLevelProgress");

		string result = g_pGame->GetProfileOptions()->GetOptionValueOrCreate(option.c_str());
		if(result.empty())
			m_maxLevelProgress = 500;
		else
			m_maxLevelProgress = atoi(result.c_str());

		m_saveMaxLevelProgress = false;
	}

	if(m_mpMenuHub && gEnv->bMultiplayer)
	{
		m_mpMenuHub->OnLoadingStart();
	}

	SetLoading(true);

	REINST("inform the audio system?");

	// Now unload the PreGameOnly resources
	UnPreloadGroup(eFrontEndPreloadGroup_PreGameOnly);
	// Unload preload xml
	m_frontendPreloadXML = NULL;

	// All assets loaded now are level specific
	SetCurrentPreloadGroup(eFrontEndPreloadGroup_LevelSpecific);

	m_bIgnoreOnDemandLoadingOnEnterLevel = true; // Need to ignore first time, because ToGame is called when first enter level
}



void CFlashFrontEnd::OnLoadingComplete(ILevel *pLevel)
{
	if(pLevel)
	{
		if(ILevelInfo* pLevelInfo = pLevel->GetLevelInfo())
		{
			if(m_saveMaxLevelProgress)
			{
				CryFixedStringT<64> option(pLevelInfo->GetName());
				option.append(".maxLevelProgress");
				CProfileOptions* pProfileOptions = g_pGame->GetProfileOptions();
				pProfileOptions->SetOptionValue(option.c_str(), m_maxLevelProgress);
			}

			PreloadResources(pLevelInfo);

			SHUDEvent loadMinimapEvent(eHUDEvent_LoadMinimap);
			CHUDEventDispatcher::CallEvent(loadMinimapEvent);
		}
	}
	else if(gEnv->IsEditor())
	{
		PreloadResources(NULL);
	}

	if (IsMenuLoaded() && m_menuData.GetScreenType()==FrontEndParser::eFST_FrontEnd)
	{
		FE_LOG("In a frontend menu that's data is about to be clear, close it");
		Clear();
	}

	m_pMenuScreenManager->UnloadFrontEndData();
}

void CFlashFrontEnd::FinishedLoading(const bool intoGame /*= true*/)
{
	if(gEnv->IsEditor())
		return;

	m_isReloading = false;

	if (m_mpMenuHub && gEnv->bMultiplayer)
	{
		m_mpMenuHub->OnLoadingFinished(intoGame);
	}
	else
	{
#if defined(PS3)
		//Don't clear the controller disconnect message
		const THUDWarningId  exceptions[] = { g_pGame->GetWarnings()->GetWarningId("ControllerDisconnect") };
		ScheduleClearWithWarningExceptions(exceptions, ARRAY_COUNT(exceptions));
#else
		Schedule(eSchedule_Clear);
#endif
	}

	SetLoading(false);

	g_pGame->SetRichPresence(CGame::eRPS_inGame);

	REINST("inform the audio system?");

	if (gEnv->pStatoscope)
		gEnv->pStatoscope->AddUserMarker("TrimLog", "From start");
}

void CFlashFrontEnd::TryToQuitGame(EFlashFrontEndCommand inCommand)
{
	if(gEnv->bMultiplayer)
	{
		CGameRules *pGameRules = g_pGame->GetGameRules();
		IGameRulesStateModule *pStateModule = pGameRules ? pGameRules->GetStateModule() : NULL;

		FE_LOG("Checking to see if this game should count as a loss, pStateModule %p state %d", pStateModule, pStateModule ? pStateModule->GetGameState() : -1);
		if(pStateModule != NULL && pStateModule->GetGameState() == IGameRulesStateModule::EGRS_InGame)
		{
			CPersistantStats *pPersistantStats = CPersistantStats::GetInstance();
			if(pPersistantStats)
			{
				FE_LOG("Counting this game as a loss due to disconnection while in in-game state");
				pPersistantStats->OnQuit();
			}
		}

		CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance();
		if (pPlayerProgression)
		{
			pPlayerProgression->OnQuit();
		}

#if USE_BLAZE
		CGameLobby* pGameLobby = g_pGame->GetGameLobby();
		if (pGameLobby && pGameLobby->IsRankedGame() && pGameLobby->IsOnlineGame())
		{
			ICrysis3Lobby* pC3Lobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby();
			if (pC3Lobby)
			{
				ICrysis3MatchMaking *pC3MatchMaking = pC3Lobby->GetCrysis3MatchMaking();
				if (pC3MatchMaking)
				{
					CryLog("CFlashFrontEnd::TryToQuitGame() trying to leave a ranked game, reporting a loss");

					CStatsEntityIdRegistry *pIdRegistry = g_pGame->GetStatsEntityIdRegistry();

					int modeId = pIdRegistry->GetGameModeId(pGameLobby->GetCurrentGameModeName());
					const char *pLevelName = pGameLobby->GetCurrentLevelName();
					const char *pStrippedLevelName = strstr(pLevelName, "/");
					int mapId = pIdRegistry->GetMapId(pStrippedLevelName ? (pStrippedLevelName + 1) : pLevelName);

					pC3MatchMaking->ReportLoss(pGameLobby->GetCurrentSessionHandle(), modeId, mapId, NULL, NULL, NULL);
				}
			}
		}
#endif
	}

	Execute(inCommand, "");
}


void CFlashFrontEnd::PreloadResources(ILevelInfo* pLevelInfo)
{
	if(pLevelInfo == NULL && !gEnv->IsEditor())
		return;

	if(pLevelInfo == NULL)
	{
		char* levelName = NULL;
		char* levelPath = NULL;
		g_pGame->GetIGameFramework()->GetEditorLevel(&levelName, &levelPath);
		if(levelName && levelName[0])
		{
			CryFixedStringT<512> name(&levelName[0]);
			size_t lastSlash = name.rfind('/');
			pLevelInfo = g_pGame->GetIGameFramework()->GetILevelSystem()->GetLevelInfo(name.substr(lastSlash+1, name.length()-(lastSlash+1)).c_str());
		}

		if(pLevelInfo == NULL)
		{
			return;
		}
	}

	string levelName(pLevelInfo->GetName());
	const bool bMultiplayer = gEnv->bMultiplayer;
	if(bMultiplayer)
	{
		int slashPos = levelName.rfind('/');
		levelName = levelName.substr(slashPos+1, levelName.length()-slashPos).c_str();	//remove the Wars/ from in front
	}

	CryFixedStringT<128> xmlPath;
	xmlPath.Format("%s/%s.xml", pLevelInfo->GetPath(), levelName.c_str());

	m_pLevelXML = GetISystem()->LoadXmlFromFile( xmlPath.c_str() );

	m_levelPath = pLevelInfo->GetPath();
	m_levelName = levelName.c_str();

	if(CHUDMissionObjectiveSystem* pMOSystem = g_pGame->GetMOSystem())
	{
		pMOSystem->LoadLevelObjectives(pLevelInfo->GetPath());
	}

	if(levelName.compareNoCase("EndGame")==0)
	{
		g_pGame->GetGameLocalizationManager()->SetCredits(true);
		m_pCreditsXML = GetISystem()->LoadXmlFromFile("libs/ui/config/credits.xml");
	}

	m_pMinigameManager->PreloadGameTypeResources(bMultiplayer);
}


void CFlashFrontEnd::PreloadInitResources()
{
	// This is for preloads on the construction of the FlashFrontEnd.
	//		Any assets used before initializing SP or MP (so pre-boot sequence which should only be language select screen) should go here.
	//		Game type specific preloads will are done in PreloadGameTypeResources().

	CRY_ASSERT(m_currentPreloadGroup == eFrontEndPreloadGroup_Init);

	PreloadGroup("Init");

	PreloadGroup("PostInit"); // Separated incase want to move loading to a different place later, both load to the init group

	//preload warnings
	if (CWarningsManager *pWarningsMgr = g_pGame->GetWarnings())
	{
		pWarningsMgr->PreloadWarnings();
	}

	SetCurrentPreloadGroup(eFrontEndPreloadGroup_PreGameOnly);
	UnPreloadGroup(eFrontEndPreloadGroup_PreGameOnly); // UnPreload for now just to be sure not duplicating, could also have a unique check
	PreloadGroup("PreGameOnly");
}

void CFlashFrontEnd::PreloadGameTypeResources(const bool bMultiplayer, bool fromInit )
{
	// This is for preloads on selecting gametype, so either SP or MP.

	if (!fromInit)
	{
		UnPreloadGroup(eFrontEndPreloadGroup_GameModeSpecific); // UnPreload for now just to be sure not duplicating, could also have a unique check

		// For MP, due to CPatchPakManager::BlockingUpdate downloading and installing the patch before getting here, and for SP unload that pak
		// need to reload all assets to ensure preloaded assets like menus_startmenu.gfx can be patched
		CFlash::ReloadAll();
		ReloadPreloadedTextures();
	}

	SetCurrentPreloadGroup(eFrontEndPreloadGroup_GameModeSpecific); // Anything preloaded after this point will go into the gamemodespecific group so can be unloaded without unloading everything

	//notice the '/' at the beginning of the path
	//use this exact same path in the xml file or the loadMovie() call in ActionScript, including lower case

	CFlash::Preload(bMultiplayer ? FE_LOADING_MENU_MP : FE_LOADING_MENU);
}


void CFlashFrontEnd::ReleaseAllPreloadedTextures()
{
	const int iNumPreloadGroups = (int)eFrontEndPreloadGroup_Num;
	CRY_ASSERT(m_preloadedTextures.size() == iNumPreloadGroups);
	for (int i = 0; i < iNumPreloadGroups; i++)
	{
		ReleaseAllPreloadedTexturesByGroup((EFrontEndPreloadGroup)i);
	}
}



void CFlashFrontEnd::ReleaseAllPreloadedTexturesByGroup(const EFrontEndPreloadGroup preloadGroup)
{
	CRY_ASSERT(preloadGroup >= 0 && (unsigned int)preloadGroup < m_preloadedTextures.size());
	TPreloadedTextures& textures = m_preloadedTextures[preloadGroup];

	TPreloadedTextures::iterator texturesIt = textures.begin();
	TPreloadedTextures::const_iterator texturesItEnd = textures.end();
	for(; texturesIt!=texturesItEnd; ++texturesIt)
	{
		SPreloadedTextureData& preloadedTextureData = *texturesIt;
		ITexture* pTexture = preloadedTextureData.m_pTexture;
		if (pTexture)
		{
			gEnv->pRenderer->RemoveTexture(pTexture->GetTextureID());
		}
	}
	stl::free_container(textures);
}



void CFlashFrontEnd::PreloadSubScreen(IFlashPlayer* pPlayer, const char* path)
{
	if(pPlayer)
	{
		pPlayer->Invoke1("preloadSubScreen", path);
		pPlayer->Advance(0.0f);
	}
}



void CFlashFrontEnd::PreloadTexture(const char* path, EFrontEndPreloadGroup intoGroup, bool bLoadAsync)
{
	if (intoGroup == eFrontEndPreloadGroup_Num)
		intoGroup = m_currentPreloadGroup;

	CRY_ASSERT(intoGroup >= 0 && (unsigned int)intoGroup < m_preloadedTextures.size());

	uint32 texFlags = FT_DONT_STREAM | FT_DONT_RESIZE | FT_NOMIPS;

	if(bLoadAsync)
	{
		texFlags |= FT_ASYNC_PREPARE;
	}

	ITexture* pTexture = gEnv->pRenderer->EF_LoadTexture(path, texFlags);
	SPreloadedTextureData preloadedTextureData;
	preloadedTextureData.m_pTexture = pTexture;
	preloadedTextureData.m_bLoadAsync = bLoadAsync;
	m_preloadedTextures[intoGroup].push_back(preloadedTextureData);
}



void CFlashFrontEnd::UnPreloadTexture(const char* path)
{
	CRY_ASSERT(m_currentPreloadGroup >= 0 && (unsigned int)m_currentPreloadGroup < m_preloadedTextures.size());
	TPreloadedTextures& textures = m_preloadedTextures[m_currentPreloadGroup];
	for (TPreloadedTextures::iterator it = textures.begin(), itEnd = textures.end(); it != itEnd; ++ it)
	{
		SPreloadedTextureData& preloadedTextureData = *it;
		ITexture* pTex = preloadedTextureData.m_pTexture;
		if (strcmp(pTex->GetName(), path) == 0)
		{
			pTex->Release();
			textures.erase(it);
			break;
		}
	}
}



void CFlashFrontEnd::ReloadPreloadedTextures()
{
	const int iNumPreloadGroups = (int)eFrontEndPreloadGroup_Num;
	CRY_ASSERT(m_preloadedTextures.size() == iNumPreloadGroups);
	TReloadPreloadedTextureData texturesToReload;
	for (int i = 0; i < iNumPreloadGroups; i++)
	{
		texturesToReload.clear();

		// Get all the names
		TPreloadedTextures& preloadedTextures = m_preloadedTextures[i];
		TPreloadedTextures::iterator preloadedTexturesIter = preloadedTextures.begin();
		const TPreloadedTextures::const_iterator preloadedTexturesIterEnd = preloadedTextures.end();
		while (preloadedTexturesIter != preloadedTexturesIterEnd)
		{
			SPreloadedTextureData& preloadedTextureData = *preloadedTexturesIter;
			ITexture* pTexture = preloadedTextureData.m_pTexture;
			if (pTexture)
			{
				SReloadTextureData reloadTextureData;
				reloadTextureData.m_name = pTexture->GetName();
				reloadTextureData.m_bLoadAsync = preloadedTextureData.m_bLoadAsync;
				texturesToReload.push_back(reloadTextureData);
			}

			++preloadedTexturesIter;
		}

		// Free textures
		const EFrontEndPreloadGroup preloadGroup = (EFrontEndPreloadGroup)i;
		ReleaseAllPreloadedTexturesByGroup(preloadGroup);

		// Reload them
		TReloadPreloadedTextureData::iterator reloadTexturesIter = texturesToReload.begin();
		const TReloadPreloadedTextureData::const_iterator reloadTexturesIterEnd = texturesToReload.end();
		while (reloadTexturesIter != reloadTexturesIterEnd)
		{
			const SReloadTextureData& reloadTextureData = *reloadTexturesIter;
			PreloadTexture(reloadTextureData.m_name.c_str(), preloadGroup, reloadTextureData.m_bLoadAsync);
			++reloadTexturesIter;
		}
	}
}



void CFlashFrontEnd::UnloadLevelResources()
{
	m_pMinigameManager->UnloadData();

	ReleaseAllPreloadedTextures();
	CFlash::ClearByGroup(eFrontEndPreloadGroup_LevelSpecific);

	m_pLevelXML = NULL;  // NULL Assignment will auto-release
	m_levelPath.clear();
	m_levelName.clear();
	g_pGame->GetGameLocalizationManager()->SetCredits(false);
	m_pCreditsXML = NULL;  // NULL Assignment will auto-release
	m_serializeWhileLoading = false;
	m_bFilterCutscenePlayerMovingEnabled = false;
	m_bFilterCutsceneNoPlayerEnabled = false;
	m_bFilterButtonMashingSequenceEnabled = false;
}



void CFlashFrontEnd::UnloadResources()
{
	UnloadLevelResources();

	UnPreloadAllGroups();
}



void CFlashFrontEnd::SetCurrentPreloadGroup(const EFrontEndPreloadGroup preloadGroup)
{ 
	m_currentPreloadGroup = preloadGroup; 
	CFlash::SetCurrentPreloadGroup(preloadGroup); 
}



bool CFlashFrontEnd::PreloadGroup(const char* szSourceGroupName)
{
	// TODO: Eventually the preloading from gamerules should be abstracted and used by this
	XmlNodeRef preloadXml = m_frontendPreloadXML;
	if (!preloadXml)
	{
		preloadXml = gEnv->pSystem->LoadXmlFromFile(FRONTEND_PRECACHE_LIST_XML);
		m_frontendPreloadXML = preloadXml;
	}
	
	if (preloadXml)
	{
		XmlNodeRef groupNode = preloadXml->findChild(szSourceGroupName);
		if (groupNode)
		{
			int totPrecacheTypes = groupNode->getChildCount();

			for (int p = 0; p < totPrecacheTypes; ++ p)
			{
				//Update loading screen and important tick functions
				SYNCHRONOUS_LOADING_TICK();

				XmlNodeRef precacheNode = groupNode->getChild(p);
				int totPrecacheItems = precacheNode->getChildCount();

				int type;
				const char *precacheType = precacheNode->getTag();
				for (type=0; type<eFrontEndPrecacheType_TOTAL; type++)
				{
					if (strcmpi(precacheType, FRONTEND_PRECACHE_TYPES[type]) == 0)
					{
						break;
					}
				}

				DesignerWarning((type != eFrontEndPrecacheType_TOTAL), "Unknown type %s in %s", precacheType, FRONTEND_PRECACHE_LIST_XML);
				if (type != eFrontEndPrecacheType_TOTAL)
				{
					for (int k = 0; k < totPrecacheItems; ++k)
					{
						XmlNodeRef precacheItemNode = precacheNode->getChild(k);
						const char *precacheItem = precacheItemNode->getAttr("name");
						const char *precachePlatform = precacheItemNode->getAttr("platform");

						bool bLoadAsync=false;
						precacheItemNode->getAttr("loadAsync", bLoadAsync);

						if (strlen(precachePlatform) > 0)
						{
#if defined(XENON)
							if (strcmpi(precachePlatform, "360") != 0) // it's NOT 360
							{
								continue;
							}
#elif defined(PS3)
							if (strcmpi(precachePlatform, "ps3") != 0) // it's NOT ps3
							{
								continue;
							}
#else
							if (strcmpi(precachePlatform, "pc") != 0) // it's NOT pc
							{
								continue;
							}
#endif
						}

						switch(type)
						{
						case eFrontEndPrecacheType_FlashTexs:
							{
								CryLog("Preload FlashTex %s", precacheItem);
								PreloadTexture(precacheItem, m_currentPreloadGroup, bLoadAsync);
								break;
							}
						case eFrontEndPrecacheType_GFX:
							{
								CryLog("Preload GFX %s", precacheItem);
								CFlash::Preload(precacheItem);
								break;
							}
						}
					}
				}

				SLICE_AND_SLEEP();
			}
		}
		else
		{
			GameWarning("CFlashFrontEnd::PreloadGroup: Failed finding group: %s", szSourceGroupName);
			return false;
		}
	}
	else
	{
		GameWarning("CFlashFrontEnd::PreloadGroup: Failed loading data for: %s", FRONTEND_PRECACHE_LIST_XML);
		return false;
	}

	return true;
}



bool CFlashFrontEnd::UnPreloadGroup(const EFrontEndPreloadGroup targetGroup)
{
	ReleaseAllPreloadedTexturesByGroup(targetGroup);
	CFlash::ClearByGroup(targetGroup);
	return true;
}



void CFlashFrontEnd::UnPreloadAllGroups()
{
	ReleaseAllPreloadedTextures();
	CFlash::Clear();
}



bool CFlashFrontEnd::RegisterControlSchemeListener(IFrontEndControlSchemeListener* pListener)
{
	return m_controlSchemeListeners.Add(pListener);
}



bool CFlashFrontEnd::UnregisterControlSchemeListener(IFrontEndControlSchemeListener* pListener)
{
	if (m_controlSchemeListeners.Contains(pListener))
	{
		m_controlSchemeListeners.Remove(pListener);
		return true;
	}

	return false;
}



void CFlashFrontEnd::ClearControlSchemeListeners()
{
	m_controlSchemeListeners.Clear();
}



void CFlashFrontEnd::SetDefaultControlScheme()
{
	EControlScheme defaultControlScheme;

	#if defined(PS3)
		defaultControlScheme = eControlScheme_PS3Controller;
	#elif defined(XENON)
		defaultControlScheme = eControlScheme_XBoxController;
	#else
		defaultControlScheme = eControlScheme_Keyboard;
	#endif

	SetCurControlScheme(defaultControlScheme);
}

void CFlashFrontEnd::SetCurControlScheme( const EControlScheme controlScheme )
{
	if (GetCurControlScheme() == controlScheme)
		return;

	const EControlScheme prevControlScheme = m_curControlScheme;
	m_curControlScheme = controlScheme;

	// Put controller specific code below when switching
	switch (controlScheme)
	{
	case eControlScheme_Keyboard:
	case eControlScheme_KeyboardMouse:
		{
			SetMouseEnabled(true);

			// Support mouse switching when changing control scheme at any time
			if (IsMenuLoaded() && !IsMenuActive(CFlashFrontEnd::eFlM_LoadingScreen)) // If menu screen is showing except for loading screen
			{
				SetMouseShowing(true);
				// Support pad buttons toggling when changing control scheme at any time
				CPadButtonsDisplay* pPadButtonsDisplay = GetPadButtonDisplay();
				if (pPadButtonsDisplay)
				{
					pPadButtonsDisplay->OnControlSchemeChanged(controlScheme);
				}

				if (m_pFriendInfo)
				{
					m_pFriendInfo->OnControlSchemeChanged(controlScheme);
				}
			}
		}
		break;
	case eControlScheme_XBoxController:
	case eControlScheme_PS3Controller:
		{
			SetMouseEnabled(false); // Automatically hides mouse

			// Support mouse switching when changing control scheme at any time
			if (IsMenuLoaded() && !IsMenuActive(CFlashFrontEnd::eFlM_LoadingScreen)) // If menu screen is showing except for loading screen
			{
				// Support pad buttons toggling when changing control scheme at any time
				CPadButtonsDisplay* pPadButtonsDisplay = GetPadButtonDisplay();
				if (pPadButtonsDisplay)
				{
					pPadButtonsDisplay->OnControlSchemeChanged(controlScheme);
				}

				if (m_pFriendInfo)
				{
					m_pFriendInfo->OnControlSchemeChanged(controlScheme);
				}
			}

		}
		break;
	}

	// Notify active screen that control scheme has changed
	if (IsMenuLoaded())
	{
		if (m_currentScreenIndex >= 0)
		{
			CMenuScreen* pCurrentScreen = m_menuData.GetScreen(m_currentScreenIndex);
			if(pCurrentScreen)
			{
				pCurrentScreen->OnControlSchemeChanged(controlScheme);
			}
		}
	}

	// Notify warnings manager
	CWarningsManager* pWarningsManager = g_pGame->GetWarnings();
	CRY_ASSERT(pWarningsManager != NULL);
	pWarningsManager->OnControlSchemeChanged(controlScheme);

	SHUDEvent hudEvent(eHUDEvent_OnControlSchemeSwitch);
	hudEvent.AddData(SHUDEventData((int)controlScheme));
	hudEvent.AddData(SHUDEventData((int)prevControlScheme));
	CHUDEventDispatcher::CallEvent(hudEvent);

	// Notify minigame manager
	m_pMinigameManager->OnControlSchemeChanged(controlScheme);

	// Notify listeners (Msg3D entities use this currently)
	for (TFrontEndControlSchemeListeners::Notifier notifier(m_controlSchemeListeners); notifier.IsValid(); notifier.Next())
	{
		bool bHandled = notifier->OnControlSchemeChanged(controlScheme);
		if (bHandled) // Allow blocking
		{
			break;
		}
	}
}

const SActionInput* CFlashFrontEnd::GetInputDataFromAction( const char* actionName, const char* actionMapName, EControlScheme controlScheme )
{
	// Keep this function to encapsulate the action manager function, as control scheme combines controllers (Keyboard and mouse, and controllers currently 1 device at lower level, but this will change)
	IActionMapManager* pActionMapManager = gEnv->pGame->GetIGameFramework()->GetIActionMapManager();
	assert(pActionMapManager != NULL);
	if(!pActionMapManager)
		return NULL;

	const SActionInput* pInputData = NULL;

	if (controlScheme == eControlScheme_Keyboard || controlScheme == eControlScheme_KeyboardMouse)
	{
		pInputData = pActionMapManager->GetActionInput(actionMapName, ActionId(actionName), eAID_KeyboardMouse, 0);
	}
	else if (controlScheme == eControlScheme_XBoxController)
	{
		pInputData = pActionMapManager->GetActionInput(actionMapName, ActionId(actionName), eAID_XboxPad, 0);
	}
	else if (controlScheme == eControlScheme_PS3Controller)
	{
		pInputData = pActionMapManager->GetActionInput(actionMapName, ActionId(actionName), eAID_PS3Pad, 0);
	}
	else
	{
		CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CFlashFrontEnd::GetInputDataFromAction: Unhandled control scheme");
		return NULL;
	}

	if (pInputData == NULL)
	{
		CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CFlashFrontEnd::GetInputDataFromAction: Failed to find input data for action name: %s, in actionmap: %s", actionName, actionMapName);
		return NULL;
	}

	return pInputData;
}

bool CFlashFrontEnd::IsInputKeyPS3Controller( const char* keyName )
{
	// All ps3 input keys begin with pad_ so can check if its at the beginning
	CryFixedStringT<16> keyNameStr(keyName);
	if (keyNameStr.find("pad_") == 0)
		return true;
	else
		return false;
}

bool CFlashFrontEnd::IsInputKeyXBoxController( const char* keyName )
{
	// All xbox input keys begin with pad_ so can check if its at the beginning
	CryFixedStringT<16> keyNameStr(keyName);
	if (keyNameStr.find("xi_") == 0)
		return true;
	else
		return false;
}

void CFlashFrontEnd::SetMouseShowing( bool bShow )
{
	if(g_pGameCVars->hud_allowMouseInput == 0)
		return;

	if (m_bMouseShowing == bShow)
		return;

	m_bMouseShowing = bShow;

	if (bShow == true)
	{
		SAFE_HARDWARE_MOUSE_FUNC(IncrementCounter());
	}
	else
	{
		SAFE_HARDWARE_MOUSE_FUNC(DecrementCounter());
	}
}

void CFlashFrontEnd::SetMouseEnabled( bool bEnabled )
{
	if(g_pGameCVars->hud_allowMouseInput == 0)
		return;

	if (m_bMouseEnabled == bEnabled)
		return;

	m_bMouseEnabled = bEnabled;

	if (m_bMouseEnabled == false)
	{
		SetMouseShowing(false);
	}
}


void CFlashFrontEnd::OnLoadingError(ILevelInfo *pLevel, const char *error)
{
	if(gEnv->IsEditor())
		return;

	if(m_mpMenuHub && gEnv->bMultiplayer)
	{
		m_mpMenuHub->OnLoadingError(pLevel, error);
		m_errorHandling.OnLoadingError(pLevel, error);
	}

	SetLoading(false);

	Clear();
}



void CFlashFrontEnd::OnLoadingProgress(ILevelInfo *pLevel, int progressAmount)
{
	if(!IsMenuLoaded())
		return;

	if (m_currentMenu != eFlM_LoadingScreen)
	{
		return;
	}

	if(IsScheduled(eSchedule_Clear))
		return;

	bool bDeviceLost = false;
	gEnv->pRenderer->EF_Query(EFQ_DeviceLost, bDeviceLost);
	if (bDeviceLost)
		return;
	int nRecursiveLevel = 0;
	gEnv->pRenderer->EF_Query(EFQ_RecurseLevel, nRecursiveLevel);
	bool bStandAlone = ( nRecursiveLevel <= 0 );
	if (bStandAlone)
		gEnv->pSystem->RenderBegin();

	if(m_maxLevelProgress)
	{
		const int progress = int_round(((float)progressAmount / (float)m_maxLevelProgress) * 100.0f);
		m_pFlashUI->Invoke1("setLoadingProgress", progress);
#		if FE_USE_LOADTIME_CALLBACK
		if(m_pLoadingFlashUI)
		{
			m_pLoadingFlashUI->Invoke1("setLoadingProgress", progress);
		}
#		endif // FE_USE_LOADTIME_CALLBACK

		if(progressAmount>m_maxLevelProgress)
		{
			m_maxLevelProgress = progressAmount;
			m_saveMaxLevelProgress = true;
		}
	}

	OnPostUpdate(0.0f);

	if (bStandAlone)
		gEnv->pSystem->RenderEnd();
}

void CFlashFrontEnd::OnUnloadComplete(ILevel* pLevel)
{
}

void CFlashFrontEnd::ResetFromSigninChange()
{
	CryLog("ResetFromSigninChange");

	m_bIntroDone = false; // go back to the videos

	m_video.SkipVideo();
	m_loadingMovieMapFromLevel.clear();
	m_loadingMovieMapFromMenu.clear();
	m_bWaitingForSignin = false;

	SetLoading(false);

	CWarningsManager* pWM = g_pGame->GetWarnings();
	pWM->RemoveWarning("SignedInInGameSP");
	pWM->RemoveWarning("SignedOutInGameSP");
	//pWM->ClearCurrentWarnings(); // Without this here we end up crashing in CWarningsManager::DeleteWarning after returning to main menu
	//Clear();

	IGameFramework *pFramework = g_pGame->GetIGameFramework();
	if(pFramework->StartedGameContext() || m_bSigninChangeFromVideo)
	{
		pFramework->ExecuteCommandNextFrame("disconnect");
		pFramework->PauseGame(false, true);
	}

	if(m_audio)
	{
		m_audio->EnterMenu(IsGameActive(), eFlM_NotSpecified);
	}

	// Kick the user back to the start game menu
	if(gEnv->bMultiplayer) // this is not actually possible since you are already signed in and you cant sign in again, but we dont want this in SP
	{
		Execute(CFlashFrontEnd::eFECMD_switch_game, "singleplayer");
	}
	else if(!IsGameActive() && !m_bSigninChangeFromVideo)
	{
		if(m_currentMenu != eFlM_Showroom) // the ultimate hack to end all hacks. from the showroom we end up with two scheduled initializes so we want to skip this one
		{
			ScheduleInitialize(eFlM_Menu, eFFES_auto_first, m_currentMenu == eFlM_Showroom ? eFFES_saveicon : eFFES_unknown);
		}
	}

	
	m_bSigninChangeFromVideo = false;
}

bool CFlashFrontEnd::OnWarningReturn(THUDWarningId id, const char* returnValue)
{
	CWarningsManager* pWM = g_pGame->GetWarnings();
	if(id == pWM->GetWarningId("Exit"))
	{
		if(!stricmp(returnValue, "exit"))
		{
			Schedule(eSchedule_Quit);
		}
	}
	else if(id == pWM->GetWarningId("ExitPublicSession") || id == pWM->GetWarningId("ExitSession") || id == pWM->GetWarningId("ExitSessionSP"))
	{
		if(!stricmp(returnValue, "exit"))
		{
			TryToQuitGame(eFECMD_quit);
		}
	}
	else if ((id == pWM->GetWarningId("ExitPublicSessionSquadLeader")) || (id == pWM->GetWarningId("ExitSessionSquadLeader")))
	{
		if (!stricmp(returnValue, "take_squad"))
		{
			TryToQuitGame(eFECMD_quitTakeSquadWith);
		}
		if (!stricmp(returnValue, "leave_squad"))
		{
			TryToQuitGame(eFECMD_quit);
		}
	}
	else if(id == pWM->GetWarningId("Suicide"))
	{
		if(!stricmp(returnValue, "suicide"))
		{
			Schedule(eSchedule_Clear);
			gEnv->pGame->GetIGameFramework()->ExecuteCommandNextFrame("kill");
		}
	}
	else if(id == pWM->GetWarningId("StereoWarning"))
	{
		if(!stricmp(returnValue, "yes"))
		{
			Execute(eFECMD_goto, "options_stereo");
		}
	}
	else if(id == pWM->GetWarningId("SkipCutscene") || id == pWM->GetWarningId("SkipCutsceneNonskippable"))
	{
		if(!stricmp(returnValue, "yes"))
		{
			Schedule(eSchedule_AbortCutScene);
		}
	}
	else if(id == pWM->GetWarningId("SkipVideo") || id == pWM->GetWarningId("SkipVideoNonskippable"))
	{
		m_video.PauseCurrentVideo(false);
		if(!stricmp(returnValue, "yes"))
		{
			m_video.SkipVideo();
		}
	}
	else if(id == pWM->GetWarningId("ChangesRequireRestart"))
	{
		if(m_pendingApplyFollowup == eSchedule_None)
		{
			Execute(eFECMD_back, "");
		}
		else
		{
			Schedule((EScheduledTask)m_pendingApplyFollowup);
			m_pendingApplyFollowup = eSchedule_None;
		}
	}
	else if(id == pWM->GetWarningId("TimedConfirmation"))
	{
		if(!stricmp(returnValue, "yes"))
		{
			Execute(eFECMD_apply_without_confirmation, "");
		}
		else if(!stricmp(returnValue, "timeout") || !stricmp(returnValue, "no"))
		{
			Schedule(eSchedule_ClearPendingOptionValues);
		}
	}
	else if(id == pWM->GetWarningId("PendingApply"))
	{
		const bool apply = (stricmp(returnValue, "apply")==0);
		const bool cancel = (stricmp(returnValue, "cancel")==0);
		const bool discard = (stricmp(returnValue, "discard")==0);
		if(!cancel)
		{
			if(apply)
			{
				Schedule(eSchedule_ApplyPendingOptionChanges);
			}
			else
			{
				g_pGame->GetProfileOptions()->ClearPendingOptionValues();
				m_keyBindings.FlushChanges(false);
				Schedule((EScheduledTask)m_pendingApplyFollowup);
				m_pendingApplyFollowup = eSchedule_None;
			}
		}
	}
	else if(id == pWM->GetWarningId("RequiredKeybinds"))
	{
		if(g_pGame->GetProfileOptions()->HasPendingOptionValuesWithConfirmation())
		{
			g_pGame->GetProfileOptions()->ApplyPendingOptionsValuesForConfirmation();
			g_pGame->GetWarnings()->AddWarning("TimedConfirmation", this);
		}
		else
		{
			Execute(eFECMD_apply_without_confirmation, "");
		}
	}
	else if (id == pWM->GetWarningId("LogIn"))
	{
		if (stricmp(returnValue, "yes")==0)
		{
			// Try again
			Execute(eFECMD_verify_profile, NULL);
			return false; // Don't close dialog
		}
		else // No..
		{
			if(!g_pGameCVars->g_EPD)
			{
				// Instruct the default profile to be signed in
				Execute(eFECMD_verify_profile, "default");
			}
			else
			{
				HandleScreenBack();
			}
		}
	}
	else if(id == pWM->GetWarningId("RestartLevel"))
	{
		if (stricmp(returnValue, "yes")==0)
		{
			// Stop if video playing
			// Prevents issue where if disconnect controller during flashback (Flashback will continue then crash)
			if (m_video.IsPlaying())
			{
				m_video.StopCurrentVideo();
			}

			Schedule(eSchedule_Clear);
			Schedule(eSchedule_Reload);
		}
		return true;
	}
	else if(id == pWM->GetWarningId("SaveSavegameInput"))
	{
		if(returnValue && returnValue[0] && strcmp(returnValue, "*cancel*"))
		{
			CryFixedStringT<64> name;
			name.Format("%s%s", returnValue, CRY_SAVEGAME_FILE_EXT);
			if(g_pGame->GetIGameFramework()->SaveGame(name.c_str()))
			{
				g_pGame->GetWarnings()->AddWarning("SavingSuccess", this);
			}
		}
	}

	else if(id == pWM->GetWarningId("LoadLastSave"))
	{
		m_serializeWhileLoading = false;
		if (stricmp(returnValue, "yes")==0)
		{
			m_serializeWhileLoading = true;
			gEnv->pGame->GetIGameFramework()->ExecuteCommandNextFrame("loadLastSave");
#ifndef _RELEASE
			gEnv->pSystem->SetLoadOrigin(ISystem::eLLO_Resumed);
#endif
		}
	}
	else if(id == pWM->GetWarningId("LoadSavegame"))
	{
		m_serializeWhileLoading = false;
		if (stricmp(returnValue, "yes")==0)
		{
			m_serializeWhileLoading = true;
			CryFixedStringT<64> cmd;
			cmd.Format("load %s", m_nextLoadLevel.c_str());
			gEnv->pGame->GetIGameFramework()->ExecuteCommandNextFrame(cmd.c_str());
#ifndef _RELEASE
			gEnv->pSystem->SetLoadOrigin(ISystem::eLLO_Resumed);
#endif
		}
		m_nextLoadLevel.clear();
	}
	else if(id == pWM->GetWarningId("SignedInInGameSP"))
	{
		ResetFromSigninChange();
	}
	else if(id == pWM->GetWarningId("SignedOutInGameSP"))
	{
		ResetFromSigninChange();
	}
	else if (id == pWM->GetWarningId("EasyWarning"))
	{
		if (stricmp(returnValue, "yes")==0)
		{
			CheckAndStartLevelWithDifficulty(eDifficulty_Easy);
		}
	}
	else if (id == pWM->GetWarningId("MediumWarning"))
	{
		if (stricmp(returnValue, "yes")==0)
		{
			CheckAndStartLevelWithDifficulty(eDifficulty_Normal);
		}
	}
	else if (id == pWM->GetWarningId("HardWarning"))
	{
		if (stricmp(returnValue, "yes")==0)
		{
			CheckAndStartLevelWithDifficulty(eDifficulty_Hard);
		}
	}
	else if (id == pWM->GetWarningId("DeltaWarning"))
	{
		if (stricmp(returnValue, "yes")==0)
		{
			CheckAndStartLevelWithDifficulty(eDifficulty_Delta);
		}
	}
	else if (id == pWM->GetWarningId("PostHumanWarning"))
	{
		if (stricmp(returnValue, "yes")==0)
		{
			CheckAndStartLevelWithDifficulty(eDifficulty_PostHuman);
		}
	}
	else if (id == pWM->GetWarningId("PlayTutorial"))
	{
		if (stricmp(returnValue, "yes")==0)
		{
			g_pGameCVars->g_goToCampaignAfterTutorial = 1;
			StartLevelInternal(m_selectedDifficulty, "Tutorial");
		}
		else
		{
			m_pFlashUI->SetVisible(false); // Prevent some of the menu ui + level difficulty picture showing for a very short period of time between new campaign video + level loading video
			Execute(eFECMD_goto_attract_mode, "campaign_intro");
		}
	}
	else if (id == pWM->GetWarningId("FinishTutorial"))
	{
		if (stricmp(returnValue, "yes")==0)
		{
			if(g_pGameCVars->g_goToCampaignAfterTutorial==1)
			{
				Execute(eFECMD_goto_attract_mode, "campaign_intro");
			}
			else
			{
				Execute(eFECMD_quit,"");
			}
		}
	}
	else if (id == pWM->GetWarningId("InvertYAxis"))
	{
		if (stricmp(returnValue, "yes")==0)
		{
			CProfileOptions* pProfileOptions = g_pGame->GetProfileOptions();
			if(pProfileOptions)
			{
				pProfileOptions->SetOptionValue("InvertY", "1");
			}
		}
	}
	else if (id == pWM->GetWarningId("KeepInvertYAxis"))
	{
		if (stricmp(returnValue, "no")==0)
		{
			CProfileOptions* pProfileOptions = g_pGame->GetProfileOptions();
			if(pProfileOptions)
			{
				pProfileOptions->SetOptionValue("InvertY", "0");
			}
		}
	}
	else if (id == pWM->GetWarningId("InviteSelectController"))
	{
		g_pGame->SetInviteUserFromPreviousControllerIndex();
	}
	else if(id == pWM->GetWarningId("ConfirmInvite"))
	{
		if(!stricmp(returnValue, "yes"))
		{
			CryLog("[invite] invite confirmed, moving to accept stage");
			g_pGame->SetInviteAcceptedState(CGame::eIAS_StartAcceptInvite);
		}
		else
		{
			CryLog("[invite] declined invite, clearing");
			g_pGame->InvalidateInviteData();
		}
	}
	else if(id == pWM->GetWarningId("ChatRestricted"))
	{
		m_bShowChatRestrictedMsg = false;

		CGame::EInviteAcceptedState inviteState = g_pGame->GetInviteAcceptedState();
		if (inviteState)
		{
			CRY_ASSERT_MESSAGE(inviteState==CGame::eIAS_WaitForInitOnline || inviteState == CGame::eIAS_WaitForSquadManagerEnabled,"Trying to join squad, invite is in an incorrect state");
			g_pGame->SetInviteAcceptedState(CGame::eIAS_Accept);
		}
	}
	else if (id == pWM->GetWarningId("SwitchGameCantOnlineNotOnlineSignIn"))
	{
		IPlatformOS* pOS = GetISystem()->GetPlatformOS();
		unsigned int userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
		pOS->UserDoSignIn(1, userIndex);
	}
	else if (id == pWM->GetWarningId("ClickLink"))
	{
		if(!stricmp(returnValue, "yes"))
		{
			IGameFramework *pFramework = g_pGame->GetIGameFramework();
			if(pFramework)
			{
				pFramework->ShowPageInBrowser(m_linkURL.c_str());
				gEnv->pSystem->Quit();
			}
		}
	}

	return true;
}

void CFlashFrontEnd::OnWarningRemoved( THUDWarningId id )
{
}



void CFlashFrontEnd::CheckAndStartLevelWithDifficulty(const EDifficulty difficulty)
{
	m_selectedDifficulty = difficulty;

	if (IsGameActive())
	{
		StartLevelWithDifficulty(difficulty);
	}
	else
	{
		if (m_bSelectedNewCampaign)
		{
			g_pGame->GetWarnings()->AddWarning("PlayTutorial", this);
		}
		else
		{
			StartLevelWithDifficulty(difficulty);
		}
	}
}



void CFlashFrontEnd::StartLevel()
{
	StartLevelWithDifficulty(m_selectedDifficulty);
}



void CFlashFrontEnd::StartLevelWithDifficulty(const EDifficulty difficulty)
{
	const char* levelName = m_difficultyScreenParam.empty() ? "Jailbreak" : m_difficultyScreenParam.c_str();

	g_pGameCVars->g_goToCampaignAfterTutorial = 0;
	StartLevelInternal(difficulty, levelName);

	m_difficultyScreenParam.clear();
}


void CFlashFrontEnd::StartLevelInternal(const EDifficulty difficulty, const char* szLevelName)
{
	g_pGameCVars->g_difficultyLevelLowestPlayed = -1;
	g_pGame->SetDifficultyLevel(difficulty);

	if(!IsGameActive())
	{
		//loading level from menu, starting a singleplayer game session
#if USE_BLAZE
		if(!gEnv->bMultiplayer && !gEnv->IsEditor())
		{
			if( ICrysis3Lobby* pC3Lobby = gEnv->pLobby->GetLobbyService( gEnv->pLobby->GetLobbyServiceType() )->GetCrysis3Lobby() )
			{
				if( ICrysis3PartnerTelemetry* pTelemetry = pC3Lobby->GetPartnerTelemetry() )
				{
					ICrysis3PartnerTelemetry::EGameDifficulty telemDifficulty = (ICrysis3PartnerTelemetry::EGameDifficulty)g_pGame->GetDifficultyForTelemetry();
					pTelemetry->StartGameSessionEvent(telemDifficulty, false, szLevelName, "SinglePlayer", CrySessionInvalidHandle);
				}
			}
		}
#endif //USE_BLAZE

		Execute(eFECMD_load_with_movie, szLevelName);
	}
	else
	{
		Execute(eFECMD_load_with_movie_from_game, szLevelName);
		Execute(eFECMD_load, szLevelName);
	}
}



void CFlashFrontEnd::WarningCountChanged(const bool firstAdded, const bool lastRemoved)
{
	if(!m_pFlashUI)
		return;

	if(firstAdded)
	{
		m_pFlashUI->Invoke0("fadeMenuOut");
	}
	else if(lastRemoved)
	{
		m_pFlashUI->Invoke0("fadeMenuIn");
	}
}

void CFlashFrontEnd::AddExternalWebsiteWarning(const char* pURL)
{
	CWarningsManager* pWM = g_pGame->GetWarnings();
	if (pURL != NULL && pWM != NULL)
	{
		pWM->AddWarning("ExternalWebsite", this);
		m_warningURL = pURL;	
	}
}

void CFlashFrontEnd::ForceLoadingWithFlash(float fadeInTime)
{
	CTelemetryCollector* pTelemetryCollector = (CTelemetryCollector*)g_pGame->GetITelemetryCollector();
	if (pTelemetryCollector)
		pTelemetryCollector->CloseStatoscopeStream();

	if (gEnv->IsEditor() 
		|| !g_pGameCVars->g_flashrenderingduringloading)
		return;

	m_bLoadWithFlash = true;
	m_requestedFadeInTime = fadeInTime;

	gEnv->pCryPak->LockReadIO(true);

	StartFlashRenderingDuringLoading(false);

	gEnv->pGame->GetIGameFramework()->SetLevelPrecachingDone(false);

	// wait for the game start input before sending the start game event
	m_bWaitForGameStartInput = true;
}


void CFlashFrontEnd::ProcessLoadTimeWarnings(float frameTime)
{
	CorrectFrameTime(frameTime);	//In case we get 0.0f passed in

	if(m_bSigninChangeFromVideo && m_bAllowProcessInput && !m_signinChangeWarning.empty())
	{
		// show new popup text and allow processing

		//if(m_video.IsPlaying() && !m_video.IsBackground())
		//	m_video.SkipVideo(1 + m_video.NumVideosInQueue());

		StopFlashRenderingDuringLoading(true);

		CWarningsManager* pWM = g_pGame->GetWarnings();
		assert(pWM);

		if(pWM)
		{
			pWM->ProcessRemoveList();

			CryLog("CFlashFrontEnd::ProcessLoadTimeWarnings()");
			DoSigninChange(m_signinChangeWarning);
			m_signinChangeWarning.clear();
		}

		// make sure the video is rendered into the backbuffer again after swapping the renderthreads
		LoadtimeRender();
	}
	else
	{
		//Handle any warnings that have been summoned by the game other than sign-in changes
		if(CWarningsManager* pWM = g_pGame->GetWarnings())
		{
			//Some warnings may have been dismissed as well e.g. pad disconnect followed by reconnect during loading
			pWM->Update(frameTime);

			static bool bWasPaused = false;

			//Warnings are still in effect
			if(pWM->IsActive())
			{
				m_video.PauseCurrentVideo( true );
				bWasPaused = true;
			}
			else if(bWasPaused)
			{
				m_video.PauseCurrentVideo( false );
				bWasPaused = false;
			}
		}
	}
}

void CFlashFrontEnd::OnSystemEvent( ESystemEvent eEvent,UINT_PTR wparam,UINT_PTR lparam )
{
	// Ensure frontend flash movies are freed at the beginning of load
	// Otherwise redundant IO requests can cause synchronization issues
	if(eEvent == ESYSTEM_EVENT_LEVEL_LOAD_PREPARE && IsMenuLoaded())
	{
		Clear();
	}

	if (eEvent == ESYSTEM_EVENT_SHUTDOWN)
	{
		if( m_pFlashUI )
		{
			//Shut down flashback and intro movie rendering to ensure no 'black screen' hangs on the unlocks screen.
			m_pFlashUI->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("vStop"));
		}

		// make sure video playback has fully stopped
		if (m_video.IsPlaying())
		{
			gEnv->pRenderer->FlushRTCommands(true, true, true);
			m_video.StopCurrentVideo();
		}
		return;
	}

	if (gEnv->IsEditor() 
		|| !g_pGameCVars->g_flashrenderingduringloading 
		|| !m_bLoadWithFlash)
	{
		if (eEvent == ESYSTEM_EVENT_LEVEL_LOAD_START_LOADINGSCREEN)
		{
			gEnv->pGame->GetIGameFramework()->SetLevelPrecachingDone(true);
			gEnv->pRenderer->InitSystemResources(FRR_SYSTEM_RESOURCES);
		}
	
		return;
	}

	switch (eEvent)
	{
	case ESYSTEM_EVENT_LEVEL_LOAD_PREPARE:
		{
			m_requestedFadeInTime = (float)g_pGameCVars->g_levelfadein_levelload;
			m_bDelayedGameStart=false;
			m_bPreCacheDone=false;
			break; 
		}
	case ESYSTEM_EVENT_LEVEL_LOAD_START_LOADINGSCREEN:
		{			
			if (m_bWaitForGameStartInput)
				break;

			if (!gEnv->pGame->GetIGameFramework()->StartedGameContext() || !gEnv->bServer)
			{
				if(gEnv->bMultiplayer)
				{
					// need to preload this early, if the guide is brought up at
					// the right time, it won't load otherwise
					CGameLobby *pGameLobby = g_pGame->GetGameLobby();
					if(pGameLobby)
					{
						CryFixedStringT<128> imagePath;
						imagePath = m_mpMenuHub->GetBGImageForGameMode();
						CryFixedStringT<128> levelName = pGameLobby->GetCurrentLevelName();
						if (imagePath.empty())
						{
							GetImageName(levelName.c_str(), &imagePath, eLSI_Background);
						}
						if (!imagePath.empty())
						{
							PreloadTexture(imagePath.c_str(), eFrontEndPreloadGroup_LevelLoadSpecific);
						}

						GetImageName(levelName.c_str(), &imagePath, eLSI_Preview);
						if (!imagePath.empty())
						{
							PreloadTexture(imagePath.c_str());
						}
						GetImageName(levelName.c_str(), &imagePath, eLSI_Minimap);
						if (!imagePath.empty())
						{
							PreloadTexture(imagePath.c_str());
						}
						
					}

					CWarningsManager *pWM = g_pGame->GetWarnings();
					if(pWM)
					{
						pWM->ClearCurrentWarnings( false );
					}
				}

				gEnv->pSystem->GetISystemEventDispatcher()->OnSystemEvent(ESYSTEM_EVENT_LEVEL_LOAD_LOADINGSCREEN_ACTIVE, NULL, NULL);
				StartFlashRenderingDuringLoading( ! gEnv->bMultiplayer );

				gEnv->pGame->GetIGameFramework()->SetLevelPrecachingDone(false);
				
				// wait for the game start input before sending the start game event
				m_bWaitForGameStartInput = true;
				m_bFlashLoadingFinished = false;
			} else {				
				// render a black screen to show the user the request is in process
				gEnv->pRenderer->SetState(GS_BLSRC_SRCALPHA|GS_BLDST_ONEMINUSSRCALPHA|GS_NODEPTHTEST);
				gEnv->pRenderer->Draw2dImage(0, 0, 800.f, 600.f, -1,
					0.0f,0.0f,1.0f,1.0f, 0.f, 0.f,0.f,0.f,1.f,0.f);
			}
					
			break;
		}
	case ESYSTEM_EVENT_LEVEL_PRECACHE_END:
		{
			m_bPreCacheDone=true;

			if (!gEnv->bMultiplayer || m_bDelayedGameStart)
			{
				m_bAllowProcessInput = true;

				m_loadingMovieMapFromLevel.clear();
				m_loadingMovieMapFromMenu.clear();

				if(!gEnv->bMultiplayer)
					gEnv->pGame->GetIGameFramework()->PauseGame(true, false);

				if(!gEnv->bMultiplayer && !g_pGameCVars->g_skipAfterLoadingScreen)
				{
					IFlashPlayer* pVideoFlashPlayer = m_video.GetFlashPlayer();
					const char* levelName = g_pGame->GetIGameFramework()->GetLevelName();
					if (levelName && levelName[0] && (stricmp(levelName, "NanoSuit_Showroom") == 0))
					{
						m_video.SkipVideo();
					}
					else if (pVideoFlashPlayer && !m_bSigninChangeFromVideo)
					{
						pVideoFlashPlayer->Invoke0("loadingFinished");
					}

					m_bFlashLoadingFinished = true;
				}
				else
				{
					m_video.SkipVideo();
				}
			}

			break;
		}
	case ESYSTEM_EVENT_LEVEL_GAMEPLAY_START:
		{

			gEnv->pGame->GetIGameFramework()->SetLevelPrecachingDone(true);

			StopFlashRenderingDuringLoading();
			//m_video.StopCurrentVideo();

			m_bWaitForGameStarted = true;
			m_loadingMovieMapFromLevel.clear();

			if (gEnv->bMultiplayer)
			{
				FinishedLoading();
				m_bDelayedGameStart=false;
			}

			m_screenFader.StartFade(m_requestedFadeInTime, 1.0f, 0.0f);

			if(!gEnv->bMultiplayer)
			{
				gEnv->pGame->GetIGameFramework()->PauseGame(false, false);
			}

			UnPreloadGroup(eFrontEndPreloadGroup_LevelLoadSpecific);

			if (gEnv->pStatoscope)
				gEnv->pStatoscope->AddUserMarker("TrimLog", "From start");

			break;
		}
	case ESYSTEM_EVENT_LEVEL_LOAD_ERROR:
		{
			m_bLoadWithFlash = false;
			break;
		}
	}
}

void CFlashFrontEnd::StartFlashRenderingDuringLoading( bool bPlayVideo, bool bIsLanguageChange /*= false*/, bool bShowHints /*= false*/ )
{
	FE_LOG("StartFlashRenderingDuringLoading");

	m_ignoreNoMenuUntilLoadingScreen = false;

	if (gEnv->IsEditor() 
		|| !g_pGameCVars->g_flashrenderingduringloading)
		return;

	// ignore invalid file access for now, until good solution is available for USM player
	CDebugAllowFileAccess ignoreInvalidFileAccess;

	bool isValidMap = !m_loadingMovieMapFromLevel.empty();

	gEnv->pRenderer->InitSystemResources(FRR_SYSTEM_RESOURCES);
	CryFixedStringT<128> videopath("invalid");
	uint16 videoFlags = 0;
	if (bPlayVideo)
	{
		videopath.Format("/Videos/Levels/%s.usm", !gEnv->bMultiplayer ? m_loadingMovieMapFromLevel.c_str() : LOADING_USM_MP);
	}
	else
	{
		if( gEnv->bMultiplayer )
		{
			videopath = "none";
		}
	}

	CryFixedStringT<128> overlaypath;
	CryFixedStringT<32> overlayName = "";

	if(!gEnv->bMultiplayer)
	{
		overlayName = m_loadingMovieMapFromLevel.c_str();
		videoFlags = eVideoFlag_Skippable|eVideoFlag_KeepAspectRatio|eVideoFlag_ShowFollowUpAnimation|eVideoFlag_IsLoadingVideo/*|eVideoFlag_NoAutoDestroy*/;
		if(!bIsLanguageChange)
		{
			videoFlags |= eVideoFlag_MusicFadeInsteadPause;
		}
	}
	else
	{
		if(isValidMap)
		{
			overlayName = LOADING_OVERLAY_MP;
		}

		//eVideoFlag_MusicFadeInsteadPause needs to be made thread safe inside StopCurrentVideo() in FrontEndVideo.cpp
		videoFlags = eVideoFlag_Skippable|eVideoFlag_KeepAspectRatio|eVideoFlag_BlackBackground|eVideoFlag_KeepBackgroundMusic|eVideoFlag_IsLoadingVideo/*|eVideoFlag_NoAutoDestroy*/;

		if(!bPlayVideo)
			videoFlags |= eVideoFlag_ShowFollowUpAnimation;
	}


	if (bIsLanguageChange)
	{
		if (bShowHints)
		{
			videopath.assign("/Libs/UI/LoadingHintsScreen.gfx");
		}
		else
		{
			videopath.assign("/Libs/UI/LoadingLanguageScreen.gfx");
		}
		videoFlags |= eVideoFlag_BlackBackground;
	}

	if (bShowHints)
	{
		videoFlags |= eVideoFlag_ShowingHints;
	}

	overlaypath.Format("/Libs/UI/Overlays/%s.gfx", overlayName.c_str());
	m_video.PlayVideo(videopath.c_str(), videoFlags, this, overlaypath.c_str());

	// update video once to prepare video buffers, so main thread can not block
	// streaming system for first reads
	m_video.Update(0.25f, true, false);

	// only allow updating the video on the render thread for now
	m_bAllowVideoAdvance = false;

	// don't process any input when we are loading
	m_bAllowProcessInput = false;

	m_bSetupMultiplayerLoaderInfo = (isValidMap && gEnv->bMultiplayer);

	// add ref to the player and store it
	IFlashPlayer* pFlashPlayer = m_video.GetFlashPlayer();
	if (pFlashPlayer)
	{
		pFlashPlayer->AddRef();
		m_loadtimeFlashPlayers.push_back(pFlashPlayer);
	}

	//when we're waiting for the player to finish watching the movie, we silence all possible environment sounds.
	//will be set to 1.0 again on StopFlashRenderingDuringLoading()
	if(gEnv->pConsole)
	{
		if(ICVar* pCVar = gEnv->pConsole->GetCVar("s_GameSFXVolume"))
		{
			pCVar->Set(0.0f);
		}
	}

	SetLoading(true);

	gEnv->pSystem->GetISystemEventDispatcher()->OnSystemEvent(ESYSTEM_EVENT_LEVEL_LOAD_START_PRELOADINGSCREEN, 0, 0);

	gEnv->pRenderer->StartLoadtimeFlashPlayback(this);
#if defined(_RELEASE)
	gEnv->pConsole->ShowConsole(false);
	gEnv->pConsole->EnableActivationKey(false);
#endif
	m_bFlashRenderingDuringLoad = true;

	if (gEnv->pStatoscope)
		gEnv->pStatoscope->AddUserMarker("LoadtimeFlashPlayback", "Start");
}

void CFlashFrontEnd::StopFlashRenderingDuringLoading(const bool fromProcessLoadTimeWarnings /*= false*/)
{
	FE_LOG("StopFlashRenderingDuringLoading");

	if (gEnv->pStatoscope)
		gEnv->pStatoscope->AddUserMarker("LoadtimeFlashPlayback", "Stop");

#if defined(_RELEASE)
	gEnv->pConsole->EnableActivationKey(true);
#endif
	gEnv->pRenderer->StopLoadtimeFlashPlayback();
	m_bFlashRenderingDuringLoad = false;

	//when we were waiting for the player to finish watching the movie, we silenced all possible environment sounds.
	if(gEnv->pConsole)
	{
		if(ICVar* pCVar = gEnv->pConsole->GetCVar("s_GameSFXVolume"))
		{
			pCVar->Set(1.0f);
		}
	}

	SetLoading(false);

	if(!gEnv->bMultiplayer && IsGameActive())
	{
		m_ignoreMenuOpeningUntilDefaultHUDStateIsSet = true;
	}

	// release all loadtime flash players
	for (TFlashPlayers::iterator it = m_loadtimeFlashPlayers.begin(); it != m_loadtimeFlashPlayers.end(); ++it)
	{
		IFlashPlayer* pFlashPlayer = *it;
		if (pFlashPlayer)		
			pFlashPlayer->Release();
	}
	m_loadtimeFlashPlayers.clear();

	m_loadingMovieMapFromLevel.clear();
	m_loadingMovieMapFromMenu.clear();

	m_bAllowProcessInput = true; 
	m_bAllowVideoAdvance = true;
	m_bWaitForGameStartInput = false;
	m_bWaitForGameStarted = false;

	m_bLoadWithFlash = false;
	m_bForceUpdateSchedules = false;
	m_bSetupMultiplayerLoaderInfo = false;

	m_lastUpdateTime = gEnv->pTimer->GetAsyncCurTime();
	
	gEnv->pCryPak->LockReadIO(false);

	if (!fromProcessLoadTimeWarnings && m_bSigninChangeFromVideo && !m_signinChangeWarning.empty())
	{
		DoSigninChange(m_signinChangeWarning.c_str());
	}
}

void CFlashFrontEnd::DoSigninChange(const char* warning)
{
	CryLog("CFlashFrontEnd::DoSigninChange() warning=%s, m_bFlashRenderingDuringLoad=%s", warning, m_bFlashRenderingDuringLoad ? "true" : "false");
	if(m_bFlashRenderingDuringLoad)
	{
		m_signinChangeWarning = warning;
		m_bSigninChangeFromVideo = true;
	}
	else
	{
		// HACK, terminate frontend videos when warning appears (Otherwise when intro campaign video finishes, it will load the first level when it should be going back to IIS)
		// Handles going from no profile to signed in
		if (!gEnv->bMultiplayer)
		{
			CFrontEndVideo* pFrontEndVideo = GetVideo();
			if (pFrontEndVideo)
			{
				pFrontEndVideo->StopCurrentVideo();
			}
		}

		// Kick the user to the main menu (done on returning from the warning now)
		if(gEnv->pGame->GetIGameFramework()->StartedGameContext())
			gEnv->pGame->GetIGameFramework()->PauseGame(true, true);
		//g_pGame->GetWarnings()->RemoveWarning("SignedOutInGameSP");
		//g_pGame->GetWarnings()->RemoveWarning("SignedOutInLevelLoadSP");
		//g_pGame->GetWarnings()->RemoveWarning("SignedInInGameSP");
		//g_pGame->GetWarnings()->RemoveWarning("SignedInInLevelLoadSP");
		g_pGame->GetWarnings()->ClearCurrentWarnings(true);
		g_pGame->GetWarnings()->AddWarning(warning, this);
		m_signinChangeWarning.clear();
	}
	m_bIntroDone = false;
}

void CFlashFrontEnd::LoadtimeUpdate(float deltaTime)
{
	const bool isLevelLoadingScreen = !m_loadingMovieMapFromLevel.empty();

	// TRC/TCR requires we tick PlatformOS and handle system events such as sign-in/sign-out
	gEnv->pSystem->UpdateLoadtime();

	IFlashPlayer* pPlayer = m_video.GetFlashPlayer();
	if (pPlayer)
	{
		const bool isPaused = m_bIsInSysMenu;
		if (isPaused != pPlayer->IsPaused())
			pPlayer->Pause(isPaused);
	}

	m_video.Update(deltaTime, true, false);

	// do something to make the flash 'interesting' to the user
	// such as updating hints every 10 seconds. 
	// Beware this function is called from RenderThread, not MainThread!
	m_video.OnUpdateWhileLoading(deltaTime);

	if (pPlayer && gEnv->bMultiplayer && isLevelLoadingScreen)
	{
		m_fLoadingTime += deltaTime;

		const ESystemGlobalState currentState = gEnv->pSystem->GetSystemGlobalState();
		
		//Update the current stage of loading
		if (currentState != m_systemGlobalState)
		{
			m_systemGlobalState = currentState;

			if (m_systemGlobalState != ESYSTEM_GLOBAL_STATE_RUNNING)
			{
				//Work out how long we should have taken to get to this stage given the expected loading time and the percentage loaded

				//Prior to LEVEL_LOAD_START_PREPARE, we're not in the loading system correctly
				if(m_systemGlobalState >= ESYSTEM_GLOBAL_STATE_LEVEL_LOAD_START_PREPARE)
				{
					int nLoadingProgress = m_loadingProgress[clamp_tpl<uint32>(m_systemGlobalState, 0, m_loadingProgress.size()-1)];
					float fExpectedTimeToLastStage = m_fExpectedLoadingTime * (((float) nLoadingProgress) / 100.f);
					m_fLoadingTimeFactor = clamp_tpl(m_fLoadingTime / fExpectedTimeToLastStage, 0.2f, 5.0f);
				}
				
				m_fLoadTimeLastStage = m_fLoadingTime;
			}
			else
			{
				ResetLoadingBarProgress();
			}
		}

		int32 nNextStage = (int)m_systemGlobalState + 1;

		float fEndProgress = 100.f;
		int		nEndProgress = 100;

		//Get the percentage complete that we should be when we hit the next stage
		if ((uint)nNextStage < m_loadingProgress.size())
		{
			nEndProgress = m_loadingProgress.at(nNextStage);
			fEndProgress = ((float)nEndProgress);
		}

		float fExpectedTimeToFinishStage = ((fEndProgress / 100.f) * m_fExpectedLoadingTime * m_fLoadingTimeFactor);

		float fExpectedLengthOfStage = fExpectedTimeToFinishStage - m_fLoadTimeLastStage;

		float fCurrentLengthOfStage = m_fLoadingTime - m_fLoadTimeLastStage;

		float fEstimatedFractionStageComplete = 0.0f;
		
		if(fExpectedLengthOfStage > 0.0f)
		{
			fEstimatedFractionStageComplete = min(fCurrentLengthOfStage / fExpectedLengthOfStage, 1.0f);
		}
		
		int prevProgress = m_loadingProgress.at(max(nNextStage - 1, 0));

		int progress = 100;
		
		//special case for end of the loading bar to force the last stage to 100%
		if(nEndProgress != 100)
		{
			progress = prevProgress + (int)(fEstimatedFractionStageComplete * (float)(nEndProgress - prevProgress));
		}		

		progress = clamp_tpl<int>(progress, m_nCurrentProgress, nEndProgress);
		if(progress != m_nCurrentProgress)
		{
			FlashUtils::CScopedFlashVariableObjectRef LoadingRoot(pPlayer, "_root.LSMLoader");
			LoadingRoot.Get()->Invoke1("SetLoadingProgress", progress);
			m_nCurrentProgress = progress;
		}		
	}
}

void CFlashFrontEnd::LoadtimeRender()
{
	if(m_bSetupMultiplayerLoaderInfo)
	{
		if(SetupFlashMultiplayerLoadingInfo())
		{
			m_bSetupMultiplayerLoaderInfo = false;
		}
	}

	if (m_video.GetFlashPlayer())
	{
		m_video.GetFlashPlayer()->Render(true);
	}

	if( !m_bSigninChangeFromVideo )
	{
		// Draw any non sign-in/sign-out warnings while loading to be TCR compliant
		g_pGame->GetWarnings()->Draw(false, false);
	}
}

void CFlashFrontEnd::OnPlatformEvent( const IPlatformOS::SPlatformEvent& event )
{
	switch(event.m_eEventType)
	{
	case IPlatformOS::SPlatformEvent::eET_StorageMounted:
		{
			// Listen for storage mounted events to update enabled/disabled menu items etc.
			// On 360 it's possible to remove/mount different storage devices whilst the game is running.
			// This enables the menu system to refresh menu states when a new game is mounted.
			if(event.m_user != IPlatformOS::Unknown_User)
			{
#if defined(XENON)
				// we get the storage mounted platform event several times, causing it to initialize the mp loader screen serveral times
				// in quick succession, messing up some of the loader tasks
				if (m_bGotoMultiplayerWaitingOnStorage)
				{
					m_bGotoMultiplayerWaitingOnStorage=false;
					if (event.m_uParams.m_storageMounted.m_bPhysicalMedia)
					{
						CryLog("CFlashFrontEnd::OnPlatformEvent() eET_StorageMounted whilst goto multiplayer is waiting on storage.. now automatically going to mp");
					}
					else
					{
						CryLog("CFlashFrontEnd::OnPlatformEvent() eET_StorageMounted non-physical media whilst goto multiplayer is waiting on storage.. this multiplayer switch attempt needs to give up requiring storage now");
						m_bGotoMultiplayerAlreadyTriedStorage=true;
					}

					Execute(eFECMD_switch_game, "multiplayer");
				}
				else if (m_currentScreen == eFFES_profile_login)
				{
					if (!(IsScheduled(eSchedule_GoTo) && ( m_scheduleGoToParam=="main" || m_scheduleGoToParam=="initialgamma" || m_scheduleGoToParam=="blaze_wait" )))
					{
						m_bReadyToProceedProfileLogin = true;
						Execute(eFECMD_verify_profile, NULL);
					}
				}
				else
#endif
				{
					RefreshCurrentScreen();
				}
			}
			break;
		}
	case IPlatformOS::SPlatformEvent::eET_StorageCancelled:
		CryLog("CFlashFrontEnd::OnPlatformEvent() eET_StorageCancelled m_bGotoMultiplayerWaitingOnStorage=%s", m_bGotoMultiplayerWaitingOnStorage ? "true" : "false");
		if (m_bGotoMultiplayerWaitingOnStorage)
		{
			m_bGotoMultiplayerWaitingOnStorage=false;
			m_bGotoMultiplayerAlreadyTriedStorage=true;

			CryLog("CFlashFrontEnd::OnPlatformEvent() eET_StorageCancelled whilst goto multiplayer is waiting on storage.. now automatically going to mp without caching.. eek");
			Execute(eFECMD_switch_game, "multiplayer");
		}
		break;

	case IPlatformOS::SPlatformEvent::eET_InstallComplete:
		{
			CryLog("FFE InstallComplete");
			SetBackgroundObject(true);
		}
		// fall through
	case IPlatformOS::SPlatformEvent::eET_PostLocalisationBootChecksDone:
		{
			//The order of executing these platform event listeners isn't guaranteed, this is a hack to ensure that the game has its state variables up to date.
			//This allows us to rely on the game being up to date
			g_pGame->OnPlatformEvent(event);
			if(m_bWaitingForBootChecks && g_pGame->BootChecksComplete() && g_pGame->GameDataInstalled() )
			{
				//Boot checks are done. Dismiss the warning.
				IPlatformOS* pOS = GetISystem()->GetPlatformOS();
				pOS->ShowBootCheckMessage(false);
				m_bWaitingForBootChecks = false;
				//The user is still on <press start> screen and may now proceed
			}
			break;
		}
	case IPlatformOS::SPlatformEvent::eET_InstallBegin:
		{
			CryLog("FFE InstallBegin");
			// stop video playing during installation (prevents seeks and we don't see the videos anyway)
			SetBackgroundObject(false);
			break;
		}

	case IPlatformOS::SPlatformEvent::eET_SystemMenu:
		{
			const IPlatformOS::SPlatformEvent::UEventParams::SSystemMenu& systemMenuEventData = event.m_uParams.m_systemMenu;
			if (systemMenuEventData.m_bOpened)
			{
				m_bIsInSysMenu = true;

				if (m_pMinigameManager && m_pMinigameManager->IsMinigameActive())
				{
					m_pMinigameManager->Pause(true, eMinigamePauseReason_InSystemMenu);
				}
			}
			else if (systemMenuEventData.m_bClosed)
			{
				m_bIsInSysMenu = false;

				if (m_pMinigameManager && m_pMinigameManager->IsMinigameActive())
				{
					m_pMinigameManager->Pause(false, eMinigamePauseReason_InSystemMenu);
				}
			}
			break;
		}
	}
}


void CFlashFrontEnd::LoadFromProfile(IPlayerProfile* pProfile, bool online, unsigned int reason)
{
	if (online)
	{
		return;
	}

	CRY_ASSERT(pProfile != NULL);
	if (pProfile == NULL)
		return;

#if USE_CRYLOBBY_GAMESPY

#ifndef _RELEASE
	if ((g_pGameCVars->g_gamespy_cdkey->GetFlags()&VF_WASINCONFIG)==0)
#endif
	{
		string tempString("");
		pProfile->GetAttribute("GameSpy.serial", tempString);

		if (tempString.empty())
		{
			tempString = GameSerialKeyFileUtils::GetSerialFromFile();

			if (!tempString.empty())
			{
				tempString.MakeUpper();
				if (GameSerialKeyFileUtils::VerifySerialSyntax(tempString.c_str()))
				{
					pProfile->SetAttribute("GameSpy.serial", tempString);
				}
				else
				{
					CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "Serial from file has invalid syntax %s", tempString.c_str());
				}
			}
		}

		if (g_pGameCVars && !(tempString.empty()))
		{
			g_pGameCVars->g_gamespy_cdkey->Set(tempString.c_str());
		}
	}
#endif

	m_keyBindings.Refresh();
}


void CFlashFrontEnd::Execute(EFlashFrontEndCommand command, const char* param)
{
	switch(command)
	{
	case eFECMD_play_sound:
		{
			if(param && param[0])
			{
				CAudioSignalPlayer::JustPlay(param);
			}
		}
		break;
	case eFECMD_exit:
		{
			g_pGame->GetWarnings()->AddWarning("Exit", this);
		}
		break;
	case eFECMD_goto:
		{
			const bool hasPendingChanges = g_pGame->GetProfileOptions()->HasPendingOptionValues() || m_keyBindings.HasChangedActions();
			if(hasPendingChanges)
			{
				m_pendingApplyFollowup = eSchedule_GoTo;
				g_pGame->GetWarnings()->AddWarning("PendingApply", this);
			}
			else
			{
				Schedule(eSchedule_GoTo);
			}
			m_scheduleGoToParam = param;		
		}
		break;
	case eFECMD_gotoPageInStack:
		{
			Schedule(eSchedule_GoBackTo);
			m_scheduleGoBackToParam = param;
		}
		break;
	case eFECMD_gotoPageClearStack:
		{
			Schedule(eSchedule_GoToClear);
			m_scheduleGoToClearParam = param;
		}
		break;
	case eFECMD_back:
		{
			if(strcmpi("force", param) == 0)
			{
				Schedule(eSchedule_Back);
			}
			else
			{
				const bool hasPendingChanges = g_pGame->GetProfileOptions()->HasPendingOptionValues() || m_keyBindings.HasChangedActions();
				if(hasPendingChanges)
				{
					if (m_currentScreen == eFFES_choose_gametype)
					{
						// Special case for PC choose game type screen - just save without confirmation
						Execute(CFlashFrontEnd::eFECMD_apply_pending_options, "");
						HandleScreenBack();
					}
					else
					{
						m_pendingApplyFollowup = eSchedule_Back;
						g_pGame->GetWarnings()->AddWarning("PendingApply", this);
					}
				}
				else
				{
					HandleScreenBack();
				}
			}
		}
    break;
	case eFECMD_back_with_check:
		{
			const bool hasPendingChanges = g_pGame->GetProfileOptions()->HasPendingOptionValues() || m_keyBindings.HasChangedActions();
			if(hasPendingChanges)
			{
				m_pendingApplyFollowup = eSchedule_Back;
				g_pGame->GetWarnings()->AddWarning("PendingApply", this);
			}
			else
			{
				Execute(eFECMD_back, "");
			}
		}
		break;
	case eFECMD_load:
		{
			if(!g_pGame->IsInviteInProgress())
			{
				if (g_pGameCVars->g_flashrenderingduringloading)
				{
					m_bLoadWithFlash = true;
				} else {
					m_bLoadWithFlash = false;
				}

				if(param && param[0])
				{
#ifndef _RELEASE
					gEnv->pSystem->SetLoadOrigin(ISystem::eLLO_NewLevel);
#endif

					// Want to reuse loading level hints from tutorial for nanosuit showroom
					if (strcmp(param, "NanoSuit_Showroom") == 0)
					{
						SetLoadingLevelName("tutorial");
					}
					else
					{
						SetLoadingLevelName(param);
					}

					gEnv->pGame->GetIGameFramework()->ExecuteCommandNextFrame(string().Format("map %s nb", param).c_str());
				}
			}
		}
		break;
	case eFECMD_load_with_movie_from_game:
		{
			if(param && param[0])
			{
				if(!g_pGame->IsInviteInProgress())
				{
					SetLoadingLevelName(param);
					m_loadingMovieMapFromLevel = param;
					if (g_pGameCVars->g_flashrenderingduringloading)
					{
						m_bLoadWithFlash = true;
					}
					else
					{
						m_bLoadWithFlash = false;
						if(!gEnv->bMultiplayer)
						{
							g_pGame->GetIGameFramework()->PauseGame(true, false);
						}
						ShowLevelVideo(param);
					}
				}
			}
		}
		break;
	case eFECMD_load_with_movie:
		{
			if(param && param[0])
			{
				if(!g_pGame->IsInviteInProgress())
				{
					SetLoadingLevelName(param);
					if (g_pGameCVars->g_flashrenderingduringloading)
					{
						m_bLoadWithFlash = true;
						m_loadingMovieMapFromLevel = param;
						Execute(eFECMD_load, param);
					} else {
						m_bLoadWithFlash = false;
						m_loadingMovieMapFromMenu = param;
						ShowLevelVideo(param);
					}
					Schedule(eSchedule_Clear);
				}
			}
		}
		break;
	case eFECMD_load_with_movie_mp:
		{
			CRY_ASSERT(gEnv->bMultiplayer);

			if(param && param[0])
			{
				SetLoadingLevelName(param);
				if(g_pGameCVars->g_flashrenderingduringloading)
				{
					m_bLoadWithFlash = true;
					m_loadingMovieMapFromLevel = param;
					
					// restore loading music handling for flash rendered loading
					const bool gameRunning = IsGameActive();
					m_audio->EnterMenu(gameRunning, eFlM_LoadingScreen);

					if(CGameLobby *pGameLobby = g_pGame->GetGameLobby())
					{
						CryFixedStringT<32> levelName = pGameLobby->GetCurrentLevelName();
						CScoreRewardTable::GetScoreRewardTable(levelName.c_str(), m_loadingScreenPerks, CScoreRewardTable::k_maxEntries);

						//Preload the MP loading info strings to avoid lock contention
						if( CMPMenuHub *pMPMenuHub = GetMPMenu() )
						{
							pMPMenuHub->CacheLoadingInfo();
						}
					}
				}
				else
				{
					m_bLoadWithFlash = false;
					OnLoadingStart(NULL);
				}
			}

			CMenuRender3DModelMgr::Release();

			break;
		}
	case eFECMD_save_game:
		{
			CryFixedStringT<64> name(g_pGame->CreateSaveGameName());

			size_t separator = name.find_first_of("_");
			if(separator>=0)
			{
				name = name.substr(separator+1, name.length() - (separator+1));
			}

			//remove the ".CSF" from the end
			name = name.substr(0, name.length()-strlen(CRY_SAVEGAME_FILE_EXT));
			
			g_pGame->GetWarnings()->AddInputFieldWarning("SaveSavegameInput", this, 32, name.c_str());
		}
		break;
	case eFECMD_load_game:
		{
			if(m_bFlashRenderingDuringLoad)
				return;

			if(!g_pGame->IsInviteInProgress())
			{
				if (g_pGameCVars->g_flashrenderingduringloading)
				{
					m_bLoadWithFlash = true;
				} else {
					m_bLoadWithFlash = false;
				}

				m_serializeWhileLoading = false;
				if(IsGameActive())
				{
					g_pGame->GetWarnings()->AddWarning("LoadLastSave", this);
				}
				else
				{
					m_serializeWhileLoading = true;
					gEnv->pGame->GetIGameFramework()->ExecuteCommandNextFrame("loadLastSave");
					m_ignoreNoMenuUntilLoadingScreen = true;	//we don't want the game to think it should bring up a menu,
																												//because the game is not yet running and no menu is up
#ifndef _RELEASE
					gEnv->pSystem->SetLoadOrigin(ISystem::eLLO_Resumed);
#endif
				}
			}
		}
		break;
	case eFECMD_load_savegame:
		{
			if(m_bFlashRenderingDuringLoad)
				return;

			CryFixedStringT<128> split(param);
			int separator = split.find("\n");
			if(separator>=0)
			{
				CryFixedStringT<128> s0 = split.substr(0,separator);
				CryFixedStringT<128> s1 = split.substr(separator+1,split.length());

				if(g_pGame->GetIGameFramework()->StartedGameContext())
				{
					g_pGame->GetWarnings()->AddWarning("LoadSavegame", s0.c_str(), this);
					m_nextLoadLevel = s1.c_str();
				}
				else
				{
					CryFixedStringT<64> cmd;
					cmd.Format("load %s", s1.c_str());
					gEnv->pGame->GetIGameFramework()->ExecuteCommandNextFrame(cmd.c_str());
				}
			}
			m_serializeWhileLoading = !g_pGame->GetIGameFramework()->StartedGameContext();
		}
		break;
	case eFECMD_resume:
		{
			if (m_pMinigameManager && m_pMinigameManager->IsMinigameActive()) // Don't want to unload minigame popup if in pause menu
			{
				const THUDWarningId  exceptions[] = { g_pGame->GetWarnings()->GetWarningId(CMinigameLoaderPopup::GetPopupName()) }; // Want minigame popup to stay active after clear
				ScheduleClearWithWarningExceptions(exceptions, (sizeof(exceptions) / sizeof(THUDWarningId)));
			}
			else
			{
				Schedule(eSchedule_Clear);
			}
		}
		break;
	case eFECMD_restart:
		{
			g_pGame->GetWarnings()->AddWarning("RestartLevel", this);
		}
		break;
	case eFECMD_back_to_mainmenu:
		{
			if(m_currentMenu == eFlM_Showroom)
			{
				if(!gEnv->IsEditor())
				{
					Execute(eFECMD_quit, "");
				}
			}
			else if(gEnv->bMultiplayer)
			{
				bool isValidSquadLeader=false;

				CSquadManager *pSquadManager = g_pGame->GetSquadManager();
				if (pSquadManager)
				{
					if (pSquadManager->InCharge() && pSquadManager->HaveSquadMates())
					{
						isValidSquadLeader=true;
					}
				}

				if (CGameLobby* pLob=g_pGame->GetGameLobby())
				{
					if (!pLob->IsRankedGame())
					{
						g_pGame->GetWarnings()->AddWarning(isValidSquadLeader ? "ExitSessionSquadLeader" : "ExitSession", this);
					}
					else
					{
						g_pGame->GetWarnings()->AddWarning(isValidSquadLeader ? "ExitPublicSessionSquadLeader" : "ExitPublicSession", this);
					}
				}
				else
				{
					// we shouldn't come through here, but this message should cover it if we do
					g_pGame->GetWarnings()->AddWarning(isValidSquadLeader ? "ExitSessionSquadLeader" : "ExitSession", this);
				}
			}
			else
				g_pGame->GetWarnings()->AddWarning("ExitSessionSP", this);
		}
		break;
	case eFECMD_back_to_mainmenu_noprompt:
		{
			Execute(eFECMD_quit, "");
		}
		break;
	case eFECMD_show_detail_popup_email:
		{
			if(param)
			{
				CStoryInfoPopup::Show(eDBCT_GroupEmails, param);
			}
		}
		break;
	case eFECMD_show_detail_popup_character:
		{
			if(param)
			{
				CStoryInfoPopup::Show(eDBCT_GroupCharacters, param);
			}
		}
		break;
	case eFECMD_show_detail_popup_weapon:
		{
			if(param)
			{
				CStoryInfoPopup::Show(eDBCT_GroupWeapons, param);
			}
		}
		break;
	case eFECMD_show_detail_popup_object:
		{
			if(param)
			{
				CStoryInfoPopup::Show(eDBCT_GroupObjects, param);
			}
		}
		break;
	case eFECMD_show_credits_effects:
		{
			if(param)
			{
#if !defined(XENON) && !defined(PS3)
				CCreditsEffectsPopup::Show();
#endif
			}
		}
		break;
	case eFECMD_tutorial_end:
		{
			g_pGame->GetWarnings()->AddWarning("FinishTutorial", this);
		}
		break;
	case eFECMD_tutorial_skipnext:
		{
			SHUDEvent event(eHUDEvent_OnTutorialEvent);
			event.AddData((int)eTutorialEventType_Jump);
			STutorialCompletionData& data = CMenuDataTutorial::GetCompletionData();
			event.AddData(data.m_currentTutorialSection+1);
			CHUDEventDispatcher::CallEvent(event);
			Schedule(eSchedule_Clear);
		}
		break;
	case eFECMD_tutorial_skipto:
		{
			if(param && param[0])
			{
				const int section = atoi(param);
				SHUDEvent event(eHUDEvent_OnTutorialEvent);
				event.AddData((int)eTutorialEventType_Jump);
				event.AddData(section);
				CHUDEventDispatcher::CallEvent(event);
				Schedule(eSchedule_Clear);
			}
		}
		break;
	case eFECMD_squad_quicksquad_open:
		{
			if (gEnv->bMultiplayer)
			{
				CWarningsManager* pWarnings = g_pGame->GetWarnings();
				if(pWarnings)
				{
					pWarnings->AddCustomWarningPopUp(CQuickSquadPopUp::GetQuickSquadPopUpName());
				}
			}
		}
		break;
	case eFECMD_quit:
	case eFECMD_quitTakeSquadWith:
		{
			if(!g_pGame->IsInviteInProgress())
			{
				g_pGame->OnExitGameSession();
				//g_pGame->GetIGameFramework()->SaveGame(CRY_SAVEGAME_FILENAME CRY_SAVEGAME_FILE_EXT);

				// Stop if video playing
				// Prevents issue where if disconnect controller during flashback (Flashback will continue then crash)
				if (m_video.IsPlaying())
				{
					m_video.StopCurrentVideo();
				}

				Schedule(eSchedule_Clear);

				if (gEnv->bMultiplayer)
				{
					CGameLobby *pGameLobby = g_pGame->GetGameLobby();
					if (pGameLobby)
					{
						pGameLobby->RequestLeaveFromMenu((command == eFECMD_quitTakeSquadWith) ? true : false);
					}
				}
				else
				{
					//quitting the level, end singleplayer game session
#if USE_BLAZE
					if(!gEnv->bMultiplayer && !gEnv->IsEditor())
					{
						if( ICrysis3Lobby* pC3Lobby = gEnv->pLobby->GetLobbyService( gEnv->pLobby->GetLobbyServiceType() )->GetCrysis3Lobby() )
						{
							if( ICrysis3PartnerTelemetry* pTelemetry = pC3Lobby->GetPartnerTelemetry() )
							{
								pTelemetry->EndGameSessionEvent();
							}
						}
					}
#endif //USE_BLAZE
					gEnv->pGame->GetIGameFramework()->ExecuteCommandNextFrame("disconnect");
				}
			}
		}
		break;
	case eFECMD_suicide:
		{
			g_pGame->GetWarnings()->AddWarning("Suicide", this);
		}
		break;
	case eFECMD_request_thirdparty:
		{
			if(m_pFlashUI)
			{
				IFlashVariableObject *pSubScreen = NULL;
				FE_FLASHVAROBJ_REG( m_pFlashUI, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, pSubScreen );

				wstring UberThirdPartyString;
				UberThirdPartyString.reserve(64*1024);

				// Because EA translator's databases can't handle uber long strings, the TOS has been split in the strings table.
				UberThirdPartyString.clear();

				wstring tempStr;
				tempStr.reserve(64*1024);

				CryFixedStringT<64> stringId;
				ILocalizationManager	*pLocMgr=GetISystem()->GetLocalizationManager();
				SLocalizedInfoGame		dontCare;

				for (int i = 0; i <= 100; ++i)
				{
					stringId.Format("@ui_3rd_party_credits_%d", i);

					// check if string exists, then we don't need to keep code in sync with assets as ToS is updated
					if (pLocMgr->GetLocalizedInfoByKey(stringId.c_str()+1,dontCare))
					{
						tempStr = CHUDUtils::LocalizeStringW(stringId.c_str());
						UberThirdPartyString += tempStr;
					}
					else
					{
						CryLog("TThird party credits had %d strings",i-1);
						break;
					}
				}

				pSubScreen->SetMember("ThirdPartyText", UberThirdPartyString.c_str());
				FE_FLASHOBJ_SAFERELEASE(pSubScreen);
			}
		}
		break;
	case eFECMD_splashstart:
		{
			// if we have an invite, then that will push forwards for us
			if( g_pGame->BootChecksComplete() && g_pGame->GameDataInstalled() )	//Always true on 360, PC
			{
					if(g_pGame->GetInviteAcceptedState() == CGame::eIAS_None)
					{
						m_audio->PlaySound(CFrontEndAudio::eFES_Start, true);
						Execute(CFlashFrontEnd::eFECMD_goto, "profile_login");
					}
			}
			else if(!m_bWaitingForBootChecks)	//If we're already waiting for boot checks to finish, don't attempt to start more
			{
				//Wait for the boot checks to finish on PS3, display a message or something
				IPlatformOS* pOS = GetISystem()->GetPlatformOS();
				m_bWaitingForBootChecks = pOS->ShowBootCheckMessage(true);
				//ShowBootCheckMessage can return false, if there's a problem displaying the message
			}
		}
		break;
	case eFECMD_handle_fatal_disconnect:
		{
			// need to ensure we go somewhere other than autofirst, otherwise
			// there's a chance we'll lose the exclusive controller for a bit
			Initialize(eFlM_Menu, gEnv->bMultiplayer ? eFFES_play_online : eFFES_main);
		}
		// deliberate fall through
	case eFECMD_switch_game:
		{
			if(param && param[0])
			{
				m_switchGameMultiplayer = !stricmp(param, "multiplayer");

				if(m_loadingMovieMapFromMenu.size() || m_loadingMovieMapFromLevel.size())
				{
					m_loadingMovieMapFromMenu.clear();
					m_loadingMovieMapFromLevel.clear();
					m_video.SkipVideo();
					Schedule(eSchedule_SwitchGame);
					return;
				}
				
				if(m_switchGameMultiplayer)
				{
					bool checkPrivileges = true;
#if USE_CRYLOBBY_GAMESPY
					checkPrivileges = false;	// Done after entering log-in details
#endif

					unsigned int userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
					IPlatformOS* pOS = GetISystem()->GetPlatformOS();
						
					bool signedIn = pOS->UserIsSignedIn(userIndex);

					// We need to check if there is a user signed in.
					// If not, ask the OS to sign a user in 
					if (signedIn)
					{
						if (CPatchPakManager *pPatchPakManager = g_pGame->GetPatchPakManager())
						{
							if (pPatchPakManager->IsOkToCachePaks())
							{
								CryLog("CFlashFrontEnd::Execute() eFECMD_switch_game and we're ok to cache paks.. awesome");
							}
							else if (m_bGotoMultiplayerAlreadyTriedStorage)
							{
								CryLog("CFlashFrontEnd::Execute() eFECMD_switch_game and we've already tried to choose storage once. We've gotta go on without caching");
							}
							else
							{
								CryLog("CFlashFrontEnd::Execute() eFECMD_switch_game and we're NOT ok to cache paks.. we need to select a storage device before we can continue");
								GetISystem()->GetPlatformOS()->UserSelectStorageDevice(userIndex, true);
								m_bGotoMultiplayerWaitingOnStorage=true;
								return;
							}
						}
					}
					else
					{
						// no need for any queuing of intent to go into MP. If they sign in they get booted back to the root screen due to a sign in change 
						
						// Show warning - on warning return request sign in
						g_pGame->GetWarnings()->AddWarning("SwitchGameCantOnlineNotOnlineSignIn", this);
						return;
					}

				  if(!(g_pGameCVars->g_EPD || g_pGameCVars->g_multiplayerModeOnly) && checkPrivileges)
					{
							if(!m_switchGameCallback)
							{
									m_switchGameCallback = true;

									ECryLobbyError error = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetUserPrivileges(userIndex, NULL, CFlashFrontEnd::UserPrivilegeCallback, this);
									if(error == eCLE_Success)
									{
										Execute(CFlashFrontEnd::eFECMD_gotoPageClearStack, "blaze_wait");
									}
									else
									{
										m_switchGameCallback = false;
										CGameLobby::ShowErrorDialog(error, NULL, NULL, NULL);
									}
							}
					}
					else
					{
						Execute(CFlashFrontEnd::eFECMD_gotoPageClearStack, "blaze_wait");
						m_switchGameCallback = false;
						Schedule(eSchedule_SwitchGame);
					}
				}
				else
				{
					//SP just works
					m_switchGameCallback = false;
					Schedule(eSchedule_SwitchGame);
				}
			}
		}
		break;
	case eFECMD_set_highlight:
		{
			if (param && param[0] && (m_currentScreenIndex >= 0))
				m_menuData.GetScreen(m_currentScreenIndex)->SetCurrentHighlight(atoi(param));
		}
		break;
	case eFECMD_verify_profile:
		{
			// This needs to be verified to make sure it is TCR & TRC compliant
			// Note sure the PS3 TRC's let you sign in e.g. you should ALWAYS be signed in just because of how the PS3 OS works

			// Checks for a profile log-in. On consoles this wants to prompt xmb to log-in.
			// PC - just use default for now..
			CCCPOINT(PlayerProfile_SignIn);

			bool bDefaultUser = param && !strcmp(param, "default");
			unsigned int controllerIndex = g_pGame->GetExclusiveControllerDeviceIndex();
			unsigned int userIndex = bDefaultUser ? IPlatformOS::Unknown_User : controllerIndex;

			IPlatformOS* pOS = GetISystem()->GetPlatformOS();
			bool signedIn = pOS->UserIsSignedIn(userIndex);

			// We need to check if there is a user signed in.
			// If not, ask the OS to sign a user in and if there isn't an immediate response
			// ask the user if they are sure to not sign in or they will lose any game progress.
			if (!signedIn)
			{
				// Schedule user sign-in
				m_bWaitingForSignin = true;
				pOS->UserDoSignIn(bDefaultUser ? 0 : 1, controllerIndex);
				// Check if user was immediately signed in
				signedIn = pOS->UserIsSignedIn(userIndex);
			}
			else
			{
				m_bWaitingForSignin=false;
			}

			if (signedIn && m_bReadyToProceedProfileLogin)
			{
				CGameLobbyManager* pGameLobbyManager = g_pGame->GetGameLobbyManager();
				CGameFriendsMgr* pGFM = g_pGame->GetGameFriendsMgr();
				EOnlineState userOnlineState = pGameLobbyManager->GetOnlineState(userIndex);
				if (pGFM && pGameLobbyManager && (userOnlineState==eOS_SignedIn) && !pGFM->IsEnabled())
				{
					pGFM->Enabled(true);
				}

				CCCPOINT(PlayerProfile_Verified);

#if !defined(XENON) && !defined(PS3)
				ICVar* pCVar = gEnv->pConsole->GetCVar("r_AntiAliasingMode");
				COption* pOption = g_pGame->GetProfileOptions()->GetOption("MSAAPostAA");
				if(pCVar && pOption)
				{
					const char* cvarValue = pCVar->GetString();
					if(pOption->Get().compare(cvarValue))
					{
						pOption->Set(cvarValue);
					}
				}
#endif

				ShowNextInitialScreen();
			}
		}
		break;
	case eFECMD_addButtonDisplay:
		{
			if (m_padButtonsDisplay)
			{
				const char *feedback = param;
				char eachOne[16];
				size_t sizeRead = cry_copyStringUntilFindChar(eachOne, feedback, sizeof(eachOne), '|');
				if (sizeRead>0)
				{
					CPadButtonsDisplay::SPadButton newButton;

					newButton.m_icon = CPadButtonsDisplay::GetPadIcon(eachOne);
					newButton.m_action = eachOne;
					feedback += sizeRead;
					newButton.m_caption = feedback;

					m_padButtonsDisplay->AddTemporaryButton(newButton);
				}
			}
		}
		break;
	case eFECMD_removeButtonDisplay:
		{
			if (m_padButtonsDisplay)
			{
				m_padButtonsDisplay->RemoveTemporaryButton(param);
			}
		}
		break;
	case eFECMD_command:
		{
			gEnv->pConsole->ExecuteString(param);
		}
		break;
	case eFECMD_open_url:
		{
			if(param && param[0])
			{
				AddExternalWebsiteWarning(param);
			}
		}
		break;
	case eFECMD_newcampaign:
		{
			if(param && param[0])
			{
				m_difficultyScreenParam = param;
				m_bSelectedNewCampaign = true;
				Execute(eFECMD_goto, "selectdifficulty");
			}
		}
		break;
	case eFECMD_difficulty_screen:
		{
			if(param && param[0])
			{
				m_bSelectedNewCampaign = false;
				m_difficultyScreenParam = param;
				Execute(eFECMD_goto, "selectdifficulty");
			}
		}
		break;
	case eFECMD_selectDifficulty:
		{
			if(param && param[0])
			{
				if(!g_pGame->IsInviteInProgress())
				{
					const string& lastSaveGame = g_pGame->GetLastSaveGame();
					const bool dontShowWarning = lastSaveGame.empty() || m_difficultyScreenParam.compareNoCase("Tutorial")==0;
					if(!stricmp(param, "easy"))
					{
						if (dontShowWarning)
						{
							CheckAndStartLevelWithDifficulty(eDifficulty_Easy);
						}
						else
						{
							g_pGame->GetWarnings()->AddWarning("EasyWarning", this);
						}
					}
					else if(!stricmp(param, "medium"))
					{
						if (dontShowWarning)
						{
							CheckAndStartLevelWithDifficulty(eDifficulty_Normal);
						}
						else
						{
							g_pGame->GetWarnings()->AddWarning("MediumWarning", this);
						}
					}
					else if(!stricmp(param, "hard"))
					{
						if (dontShowWarning)
						{
							CheckAndStartLevelWithDifficulty(eDifficulty_Hard);
						}
						else
						{
							g_pGame->GetWarnings()->AddWarning("HardWarning", this);
						}
					}
					else if(!stricmp(param, "delta"))
					{
						if (dontShowWarning)
						{
							CheckAndStartLevelWithDifficulty(eDifficulty_Delta);
						}
						else
						{
							g_pGame->GetWarnings()->AddWarning("DeltaWarning", this);
						}
					}
					else if(!stricmp(param, "posthuman"))
					{
						if (dontShowWarning)
						{
							CheckAndStartLevelWithDifficulty(eDifficulty_PostHuman);
						}
						else
						{
							g_pGame->GetWarnings()->AddWarning("PostHumanWarning", this);
						}
					}
				}
			}
		}
		break;
	case eFECMD_invite_squad:
		{
			CRY_TODO(05, 03, 2010, "Have way of inviting people to squads");
		}
		break;
	case eFECMD_set_language:
		{
			if(param)
			{
				if(!param[0])
				{
					param = "english";
					if(ILocalizationManager* pMgr = gEnv->pSystem->GetLocalizationManager())
					{
						for(int i=0; i<ILocalizationManager::ePILID_MAX_OR_INVALID; ++i)
						{
							ILocalizationManager::EPlatformIndependentLanguageID pilid = (ILocalizationManager::EPlatformIndependentLanguageID)i;
							if(pMgr->IsLanguageSupported(pilid) != 0)
							{
								param = pMgr->LangNameFromPILID(pilid);
								break;
							}
						}
					}
				}

				// optical drive will be busy when changing languages!
				gEnv->pSystem->GetPlatformOS()->AllowOpticalDriveUsage(false);

				// this action can take some time, so perform active flash rendering now on renderthread
				if (g_pGameCVars->g_flashrenderingduringloading) 
				{
					m_bLoadWithFlash = true;
					m_bForceUpdateSchedules = true;
					StartFlashRenderingDuringLoading(false, true);
				}

				gEnv->pCryPak->LockReadIO(true);

				if(ICVar* pCVar = gEnv->pConsole->GetCVar("g_language"))
				{
					pCVar->Set(param);
				}

				if(ICVar* pCVar = gEnv->pConsole->GetCVar("g_languageAudio"))
				{
					pCVar->Set(param);
				}

				g_pGame->LoadPatchLocalizationData();

				gEnv->pSystem->GetPlatformOS()->AllowOpticalDriveUsage(true);

				// Since language changed, need to reload all preloaded flash bootstrappers + textures
				CFlash::ReloadAll();
				ReloadPreloadedTextures();

				if(!IsGameActive())
				{
					Execute(eFECMD_switch_game, (g_pGameCVars->g_multiplayerDefault!=0)?"multiplayer":"singleplayer");
				}
			}
			//Perform crucial post-localization boot checks
			gEnv->pSystem->GetPlatformOS()->PostLocalizationBootChecks();

			// we need this to setup the xmb buttons
			ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
			ICryLobbyService *pLobbyService = pLobby ? pLobby->GetLobbyService(eCLS_Online) : NULL;
			ICryLobbyUI *pLobbyUI = pLobbyService ? pLobbyService->GetLobbyUI() : NULL;
			if(pLobbyUI)
			{
				pLobbyUI->PostLocalizationChecks();
			}
			ICrysis3Lobby* pC3Lobby = pLobbyService ? pLobbyService->GetCrysis3Lobby(): NULL;
			if( pC3Lobby )
			{
				ICVar *pLanguageCVar = gEnv->pConsole->GetCVar("g_language");
				if (pLanguageCVar && (pLanguageCVar->GetString()[0] != '\0'))
				{
					pC3Lobby->SetLocale(pLanguageCVar->GetString());
				}
				else
				{
					pC3Lobby->SetLocale("english");
				}
			}
		}
		break;
	case eFECMD_accept_tos:
		{
			g_pGame->GetProfileOptions()->SetOptionValue("TOSAccepted", 1);

			s_tosAccepted = true;

			bool console = true;
#if !defined(XENON) && !defined(PS3)
			console = false;

			//post boot checks for console are on saveicon leave as toc screen is PC only.
			gEnv->pSystem->GetPlatformOS()->PostBootCheckProcessing();
#endif


#if !defined(XENON) && !defined(PS3)
			Execute(eFECMD_goto, "splashscreen");
#else
			Execute(eFECMD_goto, "saveicon");
#endif //!defined(XENON) && !defined(PS3)
		}
		break;
	case eFECMD_decline_tos:
		{
			Execute(eFECMD_exit, "");
		}
		break;
		
	case eFECMD_blaze_login_submit:
		{
			if(CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions())
			{
				if(pProfileOptions->HasPendingOptionValues())
				{
					pProfileOptions->FlushPendingOptionValues();
				}

				CryFixedStringT<IC3_MAX_EMAIL_LENGTH> emailStr = pProfileOptions->GetOptionValue("MP/Blaze/Email").c_str();
				CryFixedStringT<IC3_MAX_PASSWORD_LENGTH> passwordStr = pProfileOptions->GetOptionValue("MP/Blaze/Password").c_str();

				if (emailStr.empty())
				{
					g_pGame->GetWarnings()->AddWarning( "EmailEmpty", NULL );
				}
				else if (!CLoginManager::ValidateEmail(emailStr.c_str()))
				{
					g_pGame->GetWarnings()->AddWarning("BadEmailAddress", NULL);
				}
				else if (passwordStr.empty())
				{
					g_pGame->GetWarnings()->AddWarning( "PasswordEmpty", NULL );
				}
				else
				{
					SAssociateAccountResponse response;
					strcpy_s(response.pEmail, ARRAY_COUNT(response.pEmail), emailStr.c_str());
					strcpy_s(response.pPassword, ARRAY_COUNT(response.pPassword), passwordStr.c_str());
					g_pGame->GetLoginManager()->BeginAssociateAccount(response);
				}
			}
		}
		break;
	case eFECMD_blaze_login_create:
		{
#if (defined(XENON) || defined(PS3))
			// Clear previous option values on console
			if (CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions())
			{
				pProfileOptions->SetOptionValue("MP/Blaze/Email", "");
				pProfileOptions->SetOptionValue("MP/Blaze/Password", "");
				pProfileOptions->SetOptionValue("MP/Blaze/PasswordConfirm", "");
				pProfileOptions->SetOptionValue("MP/Blaze/ContactThirdParty", "0");
				pProfileOptions->SetOptionValue("MP/Blaze/ContactEA", "0");
			}
#endif

			Execute(CFlashFrontEnd::eFECMD_gotoPageClearStack, CMenuScreen::GetScreenNameByType(eFFES_blaze_console_create));
		}
		break;
	case eFECMD_blaze_login_cancel:
		{
			g_pGame->GetLoginManager()->Logout();
		}
		break;
	case eFECMD_blaze_login_forgot_password:
		{
			if(CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions())
			{
				if(pProfileOptions->HasPendingOptionValues())
				{
					pProfileOptions->FlushPendingOptionValues();
				}

				CryFixedStringT<IC3_MAX_EMAIL_LENGTH> emailStr = pProfileOptions->GetOptionValue("MP/Blaze/Email").c_str();

				if (emailStr.empty())
				{
					g_pGame->GetWarnings()->AddWarning("BlazeForgotPassword_None", NULL);
				}
				else
				{
					SAssociateAccountResponse response;
					strcpy_s(response.pEmail, ARRAY_COUNT(response.pEmail), emailStr.c_str());
					g_pGame->GetLoginManager()->ForgotPassword(emailStr.c_str());
				}
			}
		}
		break;
	case eFECMD_blaze_create_submit:
		{
			CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions();
			if( pProfileOptions != NULL )
			{
				const bool bHasChanges = pProfileOptions->HasPendingOptionValues();
				if( bHasChanges == true )
				{
					pProfileOptions->FlushPendingOptionValues();
				}

				CryFixedStringT<IC3_MAX_EMAIL_LENGTH> emailStr = pProfileOptions->GetOptionValue("MP/Blaze/Email").c_str();
				CryFixedStringT<IC3_MAX_PASSWORD_LENGTH> passwordStr = pProfileOptions->GetOptionValue("MP/Blaze/Password").c_str();
				CryFixedStringT<IC3_MAX_PASSWORD_LENGTH> passwordConfirmStr = pProfileOptions->GetOptionValue("MP/Blaze/PasswordConfirm").c_str();

				CLoginManager* pLoginMgr = g_pGame->GetLoginManager();

				// Validation
				bool bValidData = true;
				if (emailStr.empty())
				{
					bValidData = false;
					g_pGame->GetWarnings()->AddWarning( "EmailEmpty", NULL );
				}
				else if (!CLoginManager::ValidateEmail(emailStr.c_str()))
				{
					bValidData = false;
					g_pGame->GetWarnings()->AddWarning( "BadEmailAddress", NULL );
				}
				else
				{
					int requiredValue = 0;
					CLoginManager::ELocalFieldValidateResult passwordResult = pLoginMgr->ValidatePassword(passwordStr.c_str(), &requiredValue);

					if (passwordResult == CLoginManager::eLFVR_Empty)
					{
						g_pGame->GetWarnings()->AddWarning( "PasswordEmpty", NULL );
						bValidData = false;
					}
					else if (passwordResult != CLoginManager::eLFVR_Valid && passwordResult != CLoginManager::eLFVR_Unavailable)
					{
						const char* pPasswordErrorMsg = pLoginMgr->GetValidationError(passwordResult, "@ui_validation_password", requiredValue);
						g_pGame->GetWarnings()->AddWarningUTF8( g_pGame->GetWarnings()->GetWarningId("ParamOkError"), NULL, pPasswordErrorMsg );
						bValidData = false;
					}
					else if ( passwordStr != passwordConfirmStr )
					{
						g_pGame->GetWarnings()->AddWarning( "PasswordMismatch", NULL );
						bValidData = false;
					}
				}

				if (bValidData)
				{
					const bool bThirdPartyCheck = (pProfileOptions->GetOptionValueAsInt("MP/Blaze/ContactThirdParty")!=0);
					const bool bEACheck = (pProfileOptions->GetOptionValueAsInt("MP/Blaze/ContactEA")!=0);

					SCreateAccountResponse response;
					strcpy_s(response.pEmail, ARRAY_COUNT(response.pEmail), emailStr.c_str());
					strcpy_s(response.pPassword, ARRAY_COUNT(response.pPassword), passwordStr.c_str());
					response.mEaEmailAllowed = bEACheck;
					response.mThirdPartyEmailAllowed = bThirdPartyCheck;

					g_pGame->GetLoginManager()->OnDisplayCreateAccountResponse(response);
				}
			}
		}
		break;
	case eFECMD_blaze_create_cancel:
		{
#if (defined(XENON) || defined(PS3))
			// Clear previous option values on console
			if (CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions())
			{
				pProfileOptions->SetOptionValue("MP/Blaze/Email", "");
				pProfileOptions->SetOptionValue("MP/Blaze/Password", "");
				pProfileOptions->SetOptionValue("MP/Blaze/PasswordConfirm", "");
				pProfileOptions->SetOptionValue("MP/Blaze/ContactThirdParty", "0");
				pProfileOptions->SetOptionValue("MP/Blaze/ContactEA", "0");
			}
#endif

			// Go back to login
			Execute(CFlashFrontEnd::eFECMD_gotoPageClearStack, CMenuScreen::GetScreenNameByType(eFFES_blaze_console_login));
		}
		break;
	case eFECMD_blaze_password_submit:
		{
			CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions();
			if( pProfileOptions != NULL )
			{
				if(pProfileOptions->HasPendingOptionValues())
				{
					pProfileOptions->FlushPendingOptionValues();
				}

				CryFixedStringT<IC3_MAX_PASSWORD_LENGTH> passwordStr = pProfileOptions->GetOptionValue("MP/Blaze/Password").c_str();

				SPasswordRequiredResponse response;
				strcpy_s(response.pPassword, ARRAY_COUNT(response.pPassword), passwordStr.c_str());

				// Pass data back to the login manager
				g_pGame->GetLoginManager()->OnPasswordRequiredResponse(response);
			}
		}
		break;
	case eFECMD_blaze_password_cancel:
		{
			g_pGame->GetLoginManager()->Logout();
		}
		break;

	case eFECMD_blaze_submit_create: // To be removed
		{
			CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions();
			if( pProfileOptions != NULL )
			{
				bool bHasChanges = pProfileOptions->HasPendingOptionValues();
				if( bHasChanges == true )
				{
					pProfileOptions->FlushPendingOptionValues();
				}

				CryFixedStringT<IC3_MAX_EMAIL_LENGTH> emailStr = pProfileOptions->GetOptionValue("MP/Blaze/Email").c_str();
				CryFixedStringT<IC3_MAX_PASSWORD_LENGTH> passwordStr = pProfileOptions->GetOptionValue("MP/Blaze/Password").c_str();

				CMyCrysisManager		*pMC=g_pGame->GetMyCrysisManager();
				if( pMC->VerifyEmailAddress( emailStr.c_str() ) == false ||
					pMC->VerifyPassword( passwordStr.c_str() ) == false )
				{
					g_pGame->GetWarnings()->AddWarning( "MyCrysisInvalidLogin", NULL );
				}
				else
				{
					const bool bThirdPartyCheck = (pProfileOptions->GetOptionValueAsInt("MP/Blaze/ContactThirdParty")!=0);
					const bool bEACheck = (pProfileOptions->GetOptionValueAsInt("MP/Blaze/ContactEA")!=0);

					SCreateAccountResponse response;
					strcpy_s(response.pEmail, ARRAY_COUNT(response.pEmail), emailStr.c_str());
					strcpy_s(response.pPassword, ARRAY_COUNT(response.pPassword), passwordStr.c_str());
					response.mEaEmailAllowed = bEACheck;
					response.mThirdPartyEmailAllowed = bThirdPartyCheck;

					// Pass data back to the login manager
					g_pGame->GetLoginManager()->OnDisplayCreateAccountResponse(response);
				}
			}
		}
		break;
	case eFECMD_blaze_submit_cancel: // To be removed
		{
			g_pGame->GetLoginManager()->Logout();
			TFlashFrontEndPtr pFlashMenu = g_pGame->GetFlashFrontEnd();
			if (pFlashMenu)
			{
				if (gEnv->bMultiplayer)
				{
					pFlashMenu->Execute(CFlashFrontEnd::eFECMD_switch_game, "singleplayer");
				}
				else
				{
					pFlashMenu->Execute(CFlashFrontEnd::eFECMD_gotoPageClearStack, "main");
				}
			}
		}
		break;

	case eFECMD_pii_optin_accept:
		{
			HandlePIIOptinReturn( true );
		}
		break;
	case eFECMD_pii_optin_decline:
		{
			HandlePIIOptinReturn( false );
		}
		break;

	case eFECMD_mycrysis_submit_login:
		{
			//'SUBMIT' pressed on the MyCrysis signup screen. Ensure that the email address and password pass some basic verification
			CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions();
			if( pProfileOptions != NULL )
			{
				bool bHasChanges = pProfileOptions->HasPendingOptionValues();
				if( bHasChanges == true )
				{
					pProfileOptions->FlushPendingOptionValues();
				}
				CMyCrysisManager		*pMC=g_pGame->GetMyCrysisManager();
				if( pMC->VerifyEmailAddress( pProfileOptions->GetOptionValue("MP/MyCrysis/Email") ) == false ||
						pMC->VerifyPassword( pProfileOptions->GetOptionValue("MP/MyCrysis/Password") ) == false )
				{
					g_pGame->GetWarnings()->AddWarning( "MyCrysisInvalidLogin", NULL );
				}
				else
				{
					if( bHasChanges == true )
					{
						pProfileOptions->SetDeferredMPSave(true);
					}
					Execute(eFECMD_goto, "mycrysis_tosscreen_console");
				}
			}
		}
		break;
	case eFECMD_mycrysis_accept_tos:
		{
			bool		acceptEnabled=true;

			// get version of tos that has been accepted
			int		tosVersionAccepted=MYCRYSIS_TOS_VERSION;
			if (CMenuToSDownloader *pDln=CMenuToSDownloader::Get())
			{
				tosVersionAccepted=pDln->GetToSVersion();
				acceptEnabled=pDln->IsAcceptButtonEnabled();
			}

			if (!acceptEnabled)
			{
				FE_LOG("Accept button disabled - ToS not ready yet");
				break;
			}

			CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions();
			bool bConsole = (m_currentScreen == eFFES_mycrysis_tosscreen_console);
			if (bConsole==false)
			{
				IFlashVariableObject *pCrytekCheck = NULL, *pEACheck = NULL;
				FE_FLASHVAROBJ_REG( m_pFlashUI, FRONTEND_SUBSCREEN_PATH_SET("CrytekCheck"), pCrytekCheck );
				FE_FLASHVAROBJ_REG( m_pFlashUI, FRONTEND_SUBSCREEN_PATH_SET("EACheck"), pEACheck );

				bool bCrytekCheckValue = false;
				bool bEACheckValue = false;

				SFlashVarValue result(bCrytekCheckValue);
				if (pCrytekCheck->Invoke("GetValue", NULL, 0, &result))
				{
					bCrytekCheckValue = result.GetBool();
				}

				result = bEACheckValue;
				if (pEACheck->Invoke("GetValue", NULL, 0, &result))
				{
					bEACheckValue = result.GetBool();
				}

				if (pProfileOptions)
				{
					pProfileOptions->SetOptionValue("MP/MyCrysis/ContactCrytek", bCrytekCheckValue?1:0, false);
					pProfileOptions->SetOptionValue("MP/MyCrysis/ContactEA", bEACheckValue?1:0, false);
				}

				FE_FLASHOBJ_SAFERELEASE(pCrytekCheck);
				FE_FLASHOBJ_SAFERELEASE(pEACheck);
			}

			CMyCrysisManager		*pMC=g_pGame->GetMyCrysisManager();
			if (pMC)
			{
				pMC->SetUserPreferences(
					pProfileOptions->GetOptionValue("MP/MyCrysis/Email"),
					pProfileOptions->GetOptionValue("MP/MyCrysis/Password"),
					pProfileOptions->GetOptionValueAsInt("MP/MyCrysis/ContactCrytek")!=0,
					pProfileOptions->GetOptionValueAsInt("MP/MyCrysis/ContactEA")!=0,
					tosVersionAccepted);
			}

			if (pProfileOptions)
			{
				pProfileOptions->SetOptionValue("MP/MyCrysis/TOSAccepted", tosVersionAccepted, false);
				pProfileOptions->SetDeferredMPSave(true);
			}

#if (defined(XENON) || defined(PS3))
			g_pGame->GetWarnings()->AddWarning( "MyCrysisSubmitted", NULL );
#endif

			// TODO: Use profile values to send details
			if (gEnv->bMultiplayer)
			{
				CMPMenuHub *pMenuHub = GetMPMenu();
				if (pMenuHub)
				{
					const char *pLobbyServiceScreen = pMenuHub->GetCurrentLobbyServiceScreen();
					if (IsScreenInStack(pLobbyServiceScreen))
					{
						pMenuHub->GoToCurrentLobbyServiceScreen();
						break;
					}
				}
			}
			Execute(eFECMD_goto, "main");
		}
		break;
	case eFECMD_mycrysis_decline_tos:
		{
#if USE_CRYLOBBY_GAMESPY
			ICryLobby*				pLobby = gEnv->pNetwork->GetLobby();

			if ( pLobby )
			{
				ICryLobbyService*	pLobbyService = pLobby->GetLobbyService();

				if ( pLobbyService )
				{
					ICrySignIn* pSignIn = pLobbyService->GetSignIn();

					if ( pSignIn )
					{
						unsigned int			userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
						pSignIn->SignOutUser( userIndex, NULL, NULL, NULL );
					}
				}
			}
#endif

			if (gEnv->bMultiplayer)
			{
				CMPMenuHub *pMenuHub = GetMPMenu();
				if (pMenuHub)
				{
					const char *pLobbyServiceScreen = pMenuHub->GetCurrentLobbyServiceScreen();
					if (IsScreenInStack(pLobbyServiceScreen))
					{
						pMenuHub->GoToCurrentLobbyServiceScreen();
						break;
					}
				}
				Execute(eFECMD_switch_game, "singleplayer");
			}
			else
			{
				Execute(eFECMD_goto, "main");
			}
		}
		break;
	case eFECMD_mycrysis_skip:
		{
			Execute(eFECMD_goto, "main");
		}
		break;
	case eFECMD_goto_attract_mode:
		{
			if(param && param[0])
			{
				const int screenId = m_attractData.GetScreen(param);
				if(screenId!=-1)
				{
					SetBackgroundObject(false); // Don't want to have background videos running during attract video (Could cause stalls on dvd emu)
					m_video.SetReenableBgMoviesOnMoviesDone(true);
					m_attractData.GetScreen(screenId)->AnnounceScreen(m_pFlashUI, false);
				}
			}
		}
		break;
	case eFECMD_select_storage:
		{
			GetISystem()->GetPlatformOS()->UserSelectStorageDevice(g_pGame->GetExclusiveControllerDeviceIndex(), true);
		}
		break;
	case eFECMD_catch_keybind:
		{
			CryFixedStringT<64> temp(param);
			int separator = temp.find("|");
			if(separator>=0)
			{
				CryFixedStringT<64> s0 = temp.substr(0,separator);
				CryFixedStringT<64> s1 = temp.substr(separator+1,temp.length());

				m_keyBindings.CatchNextInput(s0.c_str(), s1.c_str());
			}
		}
		break;
	case eFECMD_apply:
		{
			Schedule(eSchedule_ApplyPendingOptionChanges);
		}
		break;
	case eFECMD_apply_without_confirmation:
		{
			Schedule(eSchedule_ApplyPendingOptionChangesWithoutConfirmation);
		}
		break;
	case eFECMD_apply_pending_options:
		{
			Execute(eFECMD_apply_without_confirmation, "");
		}
		break;
	case eFECMD_clear_pending_options:
		{
			CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions();
			if (pProfileOptions && pProfileOptions->HasPendingOptionValues())
			{
				pProfileOptions->ClearPendingOptionValues();
				m_keyBindings.FlushChanges(false);
			}
		}
		break;
	case eFECMD_gotoimagegallery:
		{
			CryFixedStringT<32> lowerCaseName = param; // Could type it in lowercase, but more prone to human error having different cases in xml, can copy and paste this way
			lowerCaseName.MakeLower();
			CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
			CRY_ASSERT(pFlashFrontEnd != NULL);

			CMenuScreen* pScreen = pFlashFrontEnd->GetScreen("imagegallery");
			if (pScreen == NULL)
			{
				GameWarning("CFlashFrontEnd::Execute: Failed find screen: imagegallery");
				return;
			}

			CRY_ASSERT(pScreen->GetScreenClassType() == eMSCT_ImageGallery);
			if (pScreen->GetScreenClassType() != eMSCT_ImageGallery)
				return;

			// Now replace context specific text
			CMenuImageGalleryScreen* pImageGalleryScreen = static_cast<CMenuImageGalleryScreen*>(pScreen);
			CRY_ASSERT(pImageGalleryScreen != NULL);
			pImageGalleryScreen->SetReplaceText(lowerCaseName);

			Execute(eFECMD_goto, "imagegallery");
		}
		break;
	case eFECMD_gotoStereo:
		{
			ICVar* pCVar = gEnv->pConsole->GetCVar("r_stereoMode");
			const bool isStereo = pCVar ? pCVar->GetIVal()>0 : false;

#if defined(XENON)
			const bool needs1080p = gEnv->pRenderer->GetIStereoRenderer()->GetDeviceState() == STEREO_DEVSTATE_REQ_1080P;
			if(needs1080p)
			{
				g_pGame->GetWarnings()->AddWarning("Stereo1080Warning", this);
				return;
			}
#endif //defined(XENON)

#if defined(PS3)
			const bool needsStereoHDMI = gEnv->pRenderer->GetIStereoRenderer()->GetDeviceState() == STEREO_DEVSTATE_REQ_FRAMEPACKED;
			if(needsStereoHDMI)
			{
				g_pGame->GetWarnings()->AddWarning("StereoFramePackedWarning", this);
				return;
			}
#endif //defined(PS3)

			if(!isStereo)
			{
				Execute(eFECMD_goto, "stereo_warning");
			}
			else
			{
				Execute(eFECMD_goto, "options_stereo");
			}
		}
		break;
	case eFECMD_accept_stereo:
		{
			Execute(eFECMD_goto, "options_stereo");
		}
		break;
	case eFECMD_decline_stereo:
		{
			Execute(eFECMD_back, "");
		}
		break;
	case eFECMD_showroom_select:
		{
			SHUDEvent hudEvent(eHUDEvent_ShowCasePerkSwitch);
			hudEvent.AddData(param);
			CHUDEventDispatcher::CallEvent(hudEvent);
		}
		break;
	case eFECMD_click_link:
		{
			m_linkURL = param;
			g_pGame->GetWarnings()->AddWarning("ClickLink", param, this);
		}
		break;
	}
}



void CFlashFrontEnd::ShowLevelVideo(const char* level)
{
	m_bReverbManagerPaused = true;
	//gEnv->pSoundSystem->GetIReverbManager()->TogglePause(m_bReverbManagerPaused);
	REINST("inform the audio system?");

	assert(level);
	CryFixedStringT<128> videopath;
	videopath.Format("/Videos/Levels/%s.usm", level);
	CryFixedStringT<128> overlaypath;
	overlaypath.Format("/libs/ui/overlays/%s.gfx", level);
	overlaypath.MakeLower();
	m_video.PlayVideo(videopath.c_str(), eVideoFlag_Skippable|eVideoFlag_KeepAspectRatio|eVideoFlag_MusicFadeInsteadPause|eVideoFlag_IsLoadingVideo, this, overlaypath.c_str());
}



void CFlashFrontEnd::OnVideoFinished(const bool finishedCorrectly)
{
	if(m_bReverbManagerPaused)
	{
		m_bReverbManagerPaused = false;
		//gEnv->pSoundSystem->GetIReverbManager()->TogglePause(m_bReverbManagerPaused);
		REINST("inform the audio system?");
	}

	if (m_isReloading && !g_pGameCVars->g_flashrenderingduringloading) //Only on pc we should go and reset the game
	{
		if(stricmp("Prism2", GetLevelName()) == 0)
		{
			//Prism2 level "restart level" loads Prism map
			m_levelName = "prism";
		}
		g_pGame->GetIGameFramework()->ScheduleEndLevelNow(GetLevelName());
		m_isReloading = false;
		return;
	}
	if(m_startCountdownAfterIntro)
	{
		const bool lastVideo = m_video.NumVideosInQueue() <= 0;
		if(lastVideo && m_pFlashUI)
		{
			m_pFlashUI->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("startCountdown"));
			m_startCountdownAfterIntro = false;
		}
	}

	if (g_pGameCVars->g_flashrenderingduringloading)
	{
		VideoUnlocked(GetLevelName());		
	}
	else
	{
		if(!m_loadingMovieMapFromMenu.empty())
		{
			const char* levelName = m_loadingMovieMapFromMenu.c_str();
			VideoUnlocked(levelName);
			Execute(eFECMD_load, levelName);
		}
		else if(!m_loadingMovieMapFromLevel.empty())
		{
			if(!gEnv->bMultiplayer)
			{
				g_pGame->GetIGameFramework()->PauseGame(false, false);
			}
			const char* levelName = m_loadingMovieMapFromLevel.c_str();
			VideoUnlocked(levelName);
			g_pGame->GetIGameFramework()->ScheduleEndLevelNow(levelName);	
		}
	}	
}

void CFlashFrontEnd::VideoUnlocked(const char* acMapName)
{
	CryFixedStringT<32> lowerMapName = acMapName;
	lowerMapName.MakeLower();
	// Notify that have viewed this video for unlocking in collectables
	CPersistantStats* pStats = g_pGame->GetPersistantStats();
	CRY_ASSERT(pStats != NULL);

	int found = pStats->GetStat(lowerMapName, EMPS_SPVideoByName);
	if (found == eDatabaseStatValueFlag_None)
	{
		pStats->SetMapStat(EMPS_SPVideoByName, lowerMapName, eDatabaseStatValueFlag_Available);
	}
}


//static
void CFlashFrontEnd::UserPrivilegeCallback(CryLobbyTaskID taskID, ECryLobbyError error, uint32 privilege, void* pArg)
{
	bool bLeaveBlazeWaitScreen = true;

	CFlashFrontEnd* pFrontEnd = (CFlashFrontEnd*) pArg;
	if(error != eCLE_Success)
	{
		CErrorHandling::EFatalError fatalError = CErrorHandling::GetFatalErrorFromLobbyError(error);
		pFrontEnd->m_errorHandling.OnFatalError(fatalError);
	}
	else
	{
		if(privilege & CLPF_BlockMultiplayerSessons)
		{
			g_pGame->GetWarnings()->AddWarning("CantOnlineInsufficientPrivileges", NULL);
			g_pGame->InvalidateInviteData();	// don't really want to leave this spinning if we're not going into multiplayer
			pFrontEnd->SetGotoMultiplayerAlreadyTriedStorage(false);
		}
		else
		{
			pFrontEnd->m_errorHandling.OnEnterMultiplayer();

			CLoginManager *pLoginManager = g_pGame->GetLoginManager();
			if (!pLoginManager || pLoginManager->GetOnlineState(g_pGame->GetExclusiveControllerDeviceIndex()) == eOS_SignedIn)
			{
				pFrontEnd->RemoveSchedule(eSchedule_Back);
				pFrontEnd->Schedule(eSchedule_SwitchGame);
				pFrontEnd->SetGotoMultiplayerAlreadyTriedStorage(false);	// now we're properly switching we shouldn't need to guard within eFECMD_switch_game handling anymore
			}
			else
			{
				pLoginManager->StartLoginProcess(true, true);
			}
			bLeaveBlazeWaitScreen = false;
		}
	}

	pFrontEnd->m_switchGameCallback = false;	//can try callback again

	if (bLeaveBlazeWaitScreen && pFrontEnd->IsScreenInStack("blaze_wait"))
	{
		pFrontEnd->Execute(CFlashFrontEnd::eFECMD_gotoPageClearStack, "main");
	}
}

//static
void CFlashFrontEnd::ProfanityCheckCallback( CryLobbyTaskID taskID, ECryLobbyError error, const char* pString, bool isProfanity, void* pArg )
{
	CFlashFrontEnd* pFrontEnd = (CFlashFrontEnd*) pArg;

	FE_LOG("ProfanityCheckCallback %d", error);

	if((error == eCLE_Success) && !isProfanity)
	{
		pFrontEnd->SetClanTag(pString);
	}
	else
	{
		pFrontEnd->SetClanTag(BAD_CLAN_TAG);
	}
}

void CFlashFrontEnd::ScreenForward(const char* name)
{
	assert(name);

	const int index = m_menuData.GetScreen(name);
	if(index != -1)
	{
		ScreenForward(index);
	}
}



void CFlashFrontEnd::ScreenForward(const int screenIndex)
{
	CCCPOINT(FrontEnd_ScreenForward);
	assert(screenIndex!=-1);
	assert(screenIndex < m_menuData.NumScreens());
	if (screenIndex >= 0 && screenIndex < m_menuData.NumScreens())
	{
		if(m_screenStack.size()>=1)
		{
			const int last = m_screenStack[m_screenStack.size()-1];
			if(last != -1)
			{
				const CMenuScreen *screen = m_menuData.GetScreen(last);
				if (screen != NULL && !screen->ShouldKeepInStack())
				{
					m_screenStack.pop_back(); // Don't remember screen to go back to
				}
			}
		}

		m_screenStack.push_back(screenIndex);
		if(!m_bDisableSetScreen)
			SetScreen(screenIndex, false, true);
	}
}

void CFlashFrontEnd::SetScreenClearOthers(const char* name)
{
	assert(name);

	const int index = m_menuData.GetScreen(name);
	if(index != -1)
	{
		SetScreenClearOthers(index);
	}
	else
	{
		CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CFlashFrontEnd::SetScreenClearOthers: Screen invalid for current menu data: %d %s", (int)m_currentMenu, name);
	}
}


void CFlashFrontEnd::SetScreenClearOthers(const int screenIndex)
{
	if(!IsMenuLoaded())
		return;

	CMenuScreen* screen = m_menuData.GetScreen(screenIndex);
	if (screen)
	{
		m_screenStack.resize(0);

		m_screenStack.push_back(screenIndex);
		SetScreen(screenIndex, true, true);
	}
	else
	{
		CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CFlashFrontEnd::SetScreenClearOthers: Screen invalid for current menu data: %d", (int)m_currentMenu);
	}
}



void CFlashFrontEnd::HandleScreenBack()
{
	bool doBack = true;

	if (m_mpMenuHub)
	{
		doBack = m_mpMenuHub->HandleScreenBack(m_currentScreen);
	}

	if (doBack)
	{
		Schedule(eSchedule_Back);
	}
}

#if defined(SONY_ANTI_TAMPER_ENABLED)
DWORD g_dwEvaluationVar2 = (DWORD)&g_dwEvaluationVar2;
DWORD g_dwTriggerValue2 = (DWORD)&g_dwTriggerValue2; 
#endif

void CFlashFrontEnd::ScreenBack()
{
#if defined(SONY_ANTI_TAMPER_ENABLED) 
	if(g_dwEvaluationVar2 == g_dwTriggerValue2) { 
		//crack detected 
		return;
	} 
#endif 

	if(m_screenStack.size()<=1)
	{
		if(IsGameActive() && m_blockClose==false)
		{
			m_audio->PlaySound(CFrontEndAudio::eFES_Cancel, true);
			Schedule(eSchedule_Clear);
		}
#if (defined(XENON) || defined(PS3))
		else if (!gEnv->bMultiplayer && IsMenuActive(eFlM_Menu) && m_currentScreen!=eFFES_saveicon)
		{
			CLoginManager *pLoginManager = g_pGame->GetLoginManager();
			if (!pLoginManager || !pLoginManager->LoginProcessInProgress())
			{
				Execute(CFlashFrontEnd::eFECMD_gotoPageClearStack, "splashscreen");
			}
		}
#endif
		return;
	}

	m_screenStack.pop_back();

	const int last = m_screenStack[m_screenStack.size()-1];
	if(last != -1)
	{
		m_audio->PlaySound(CFrontEndAudio::eFES_Cancel, true);
		SetScreen(last, true, false);
	}
}

bool CFlashFrontEnd::ScreenBackToScreen(const char *screenName)
{
	int screen = m_menuData.GetScreen(screenName);

	TScreenStack::const_iterator it = m_screenStack.begin();
	TScreenStack::const_iterator itEnd = m_screenStack.end();

	bool found = false;

	for(;it!=itEnd;++it)
	{
		if (*it == screen)
		{
			found = true;
			break;
		}
	}

	if (!found)
	{
		FE_LOG("Menu failed to find screen %d to go back to", (int)screen);
		return false;
	}

	while(!m_screenStack.empty())
	{
		if (m_screenStack[m_screenStack.size()-1] == screen)
		{
			SetScreen(screen, true, false);
			break;
		}
		else
		{
			m_screenStack.pop_back();
		}
	}

	return true;
}

bool CFlashFrontEnd::IsScreenInStack(const char *screenName)
{
	int screen = m_menuData.GetScreen(screenName);

	TScreenStack::const_iterator it = m_screenStack.begin();
	TScreenStack::const_iterator itEnd = m_screenStack.end();

	bool found = false;

	for(;it!=itEnd;++it)
	{
		if (*it == screen)
		{
			return true;
		}
	}
	return false;
}

void CFlashFrontEnd::RefreshHighlight(CMenuScreen *screen/*=NULL*/)
{
	if (!screen)
		screen = m_menuData.GetScreen(m_currentScreenIndex);

	if (screen != NULL && m_pFlashUI != NULL)
	{
		SFlashVarValue args[2] = { -1, screen->GetCurrentHighlight() };
		m_pFlashUI->Invoke("highlightButton", args, 2);
	}
}

void CFlashFrontEnd::StoreCurrentScreenStack()
{
	m_storedScreenStack.resize(0);

	TScreenStack::const_iterator it = m_screenStack.begin();
	TScreenStack::const_iterator itEnd = m_screenStack.end();

	for(;it!=itEnd;++it)
	{
		m_storedScreenStack.push_back(*it);
	}
}
void CFlashFrontEnd::SetScreen(const int index, bool goingBack/*=false*/, bool goingForward/*=false*/)
{
	if(!IsMenuLoaded())
		return;

	CMenuScreen* screen = m_menuData.GetScreen(index);
	if (screen)
	{
#if FRONTEND_ENABLE_EXTRA_DEBUG
		FE_LOG ("Setting front-end screen to #%d '%s' (goingBack=%d, goingForward=%d)...", index, screen->GetName(), goingBack, goingForward);
		INDENT_LOG_DURING_SCOPE();
#endif

		ClearScreen(screen->GetScreenType(), goingBack, false);

		m_currentScreenIndex = index;
		m_currentScreen = screen->GetScreenType();

		screen->AnnounceScreen(m_pFlashUI);

		m_pFlashUI->Advance(0.f); // To load the subscreen

		// Highlight item in screen if mouse isn't visible, but also in keyboard control scheme, since using keyboard to navigate
		if(GetCurControlScheme() == eControlScheme_Keyboard || !IsMouseShowing())
		{
			RefreshHighlight(screen);
		}

		EnterScreen(screen->GetScreenType(), goingForward);
	}
}



void CFlashFrontEnd::ClearScreen(EFlashFrontEndScreens nextScreen, bool goingBack,bool closing)
{
	if(!IsMenuLoaded())
		return;

	if (m_currentScreenIndex>=0)
	{
		if(CMenuScreen* pScreen = m_menuData.GetScreen(m_currentScreenIndex))
		{
			pScreen->Close();
			LeaveScreen(pScreen->GetScreenType(), nextScreen, goingBack, closing);
			m_currentScreenIndex = -1;

			if (goingBack)
			{
				pScreen->SetCurrentHighlight(0);
			}
		}
	}
	
	m_pFlashUI->Invoke0("clearButtons");
}

void CFlashFrontEnd::EnterScreen(const EFlashFrontEndScreens screen, bool goingForward) PREFAST_SUPPRESS_WARNING(6262)
{
	switch(screen)
	{
		case eFFES_tosscreen:
		{
			// must be done before remove exclusive controller so we set the correct
			// status index
			if(m_currentMenu == eFlM_Menu)
			{
				// the squad manager has to be completely disabled, if not
				// then it tries to create a new squad after deleting the old one,
				// this can lead to a squad being created in undesirable locations
				DisableSquadAndGameSessions();

				g_pGame->SetRichPresence(CGame::eRPS_idle);
			}

			// Any controller should be able to press start on this screen and become the exclusive controller
			g_pGame->RemoveExclusiveController();

			// Set TOS Text
			IFlashVariableObject *pSubScreen = NULL;
			FE_FLASHVAROBJ_REG( m_pFlashUI, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, pSubScreen );

			const int MAX_TOS_STRING_SIZE = 20 * 1024;
			CryFixedStringT<MAX_TOS_STRING_SIZE> UberTOSString;

			// Because EA translator's databases can't handle uber long strings, the TOS has been split in the strings table.
			{
				UberTOSString = CHUDUtils::LocalizeString("@menu_terms_of_service");

				string tempStr;
				tempStr = CHUDUtils::LocalizeString("@menu_terms_of_service2"); UberTOSString += tempStr;
				tempStr = CHUDUtils::LocalizeString("@menu_terms_of_service3"); UberTOSString += tempStr;
				tempStr = CHUDUtils::LocalizeString("@menu_terms_of_service4"); UberTOSString += tempStr;
				tempStr = CHUDUtils::LocalizeString("@menu_terms_of_service5"); UberTOSString += tempStr;
				tempStr = CHUDUtils::LocalizeString("@menu_terms_of_service6"); UberTOSString += tempStr;
				tempStr = CHUDUtils::LocalizeString("@menu_terms_of_service7"); UberTOSString += tempStr;
			}

			pSubScreen->SetMember("TOSText", UberTOSString.c_str());
			FE_FLASHOBJ_SAFERELEASE(pSubScreen);

			if(AreTOSAccepted())
			{
				Execute(eFECMD_accept_tos, "");
			}
		}
		break;
		case eFFES_mycrysis_tosscreen:
		case eFFES_mycrysis_tosscreen_console:
			{
				// Set TOS Text
				IFlashVariableObject *pCrytekCheck = NULL, *pEACheck = NULL;
				FE_FLASHVAROBJ_REG( m_pFlashUI, FRONTEND_SUBSCREEN_PATH_SET("CrytekCheck"), pCrytekCheck );
				FE_FLASHVAROBJ_REG( m_pFlashUI, FRONTEND_SUBSCREEN_PATH_SET("EACheck"), pEACheck );

				bool bConsole = (screen == eFFES_mycrysis_tosscreen_console);
				if (bConsole)
				{
					pCrytekCheck->SetVisible(false);
					pEACheck->SetVisible(false);
				}
				else
				{
					pCrytekCheck->SetMember("Description", SFlashVarValue("@ui_mycrysis_tos_crytek_tick"));
					pEACheck->SetMember("Description", SFlashVarValue("@ui_mycrysis_tos_ea_tick"));
				}

				FE_FLASHOBJ_SAFERELEASE(pCrytekCheck);
				FE_FLASHOBJ_SAFERELEASE(pEACheck);
			}
			break;
		case eFFES_mycrysis_signup:
			{
				if (m_padButtonsDisplay)
				{
					size_t numScreens = m_screenStack.size();
					if (numScreens <= 1)
					{
						// hide back button, because there's nowhere to go back to
						m_padButtonsDisplay->AddTemporaryButton("back","", true);
					}
				}
			}
			break;
		case eFFES_splashscreen:
			{
				// only allow optical drive usage when we have reached the IIS
				gEnv->pSystem->GetPlatformOS()->AllowOpticalDriveUsage(true);
			}
		case eFFES_saveicon:
			{
				// must be done before remove exclusive controller so we set the correct
				// status index
				if(m_currentMenu == eFlM_Menu)
				{
					// the squad manager has to be completely disabled, if not
					// then it tries to create a new squad after deleting the old one,
					// this can lead to a squad being created in undesirable locations
					DisableSquadAndGameSessions();

					g_pGame->SetRichPresence(CGame::eRPS_idle);
				}
				
				// Any controller should be able to press start on this screen and become the exclusive controller
				g_pGame->RemoveExclusiveController();
			}
		break;
		case eFFES_main:
			{
				if(m_currentMenu == eFlM_Menu)
				{
					// the squad manager has to be completely disabled, if not
					// then it tries to create a new squad after deleting the old one,
					// this can lead to a squad being created in undesirable locations
					bool bShouldDisableSquadManager = true;
					if (IsScheduled(eSchedule_GoTo))
					{
						// Don't disable the squad manager if we're going to the play_online or game_lobby screens
						if ((!stricmp(m_scheduleGoToParam.c_str(), "play_online")) || (!stricmp(m_scheduleGoToParam.c_str(), "game_lobby")))
						{
							bShouldDisableSquadManager = false;
						}
					}
					if (bShouldDisableSquadManager)
					{
						DisableSquadAndGameSessions();
					}

					CryLog("CFlashFrontEnd::EnterScreen() eFFES_main, bMultiplayer=%s", gEnv->bMultiplayer ? "true" : "false");
					if (!gEnv->bMultiplayer)
					{
						g_pGame->ResetSignInOrOutEventOccured();
					}
					g_pGame->SetRichPresence(CGame::eRPS_frontend);
				}
			}
			break;
			case eFFES_profile_login:
			{
#if defined(XENON)
				m_bReadyToProceedProfileLogin = g_pGame->HasExclusiveControllerIndex();
#else
				m_bReadyToProceedProfileLogin = true;	// PC & PS3 use login or don't have storage select dialog
#endif

				// Set which ever controller pressed start to be the exclusive controller
				g_pGame->SetExclusiveControllerFromPreviousInput();

#if defined(XENON)
				// 360 - Sign in the user assigned to the controller pressed, otherwise display login warning
				IPlatformOS* os = GetISystem()->GetPlatformOS();
				unsigned int userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
				if (!os->UserIsSignedIn(userIndex))
				{
					g_pGame->GetWarnings()->AddWarning("LogIn", NULL, this);
					break;
				}
				else
				{
					// Ensure the user has selected a storage device
//#ifdef XENON
//					os->UserSignOut(userIndex); // ensure the user is fully signed out / files erased so a new login event occurs
//#endif
//					os->UserSelectStorageDevice(userIndex);
					Execute(eFECMD_verify_profile, NULL);
				}
#endif

#if defined(PS3)
				// PS3 - User is always signed in on
				IPlatformOS* os = GetISystem()->GetPlatformOS();
				if(!os->UserIsSignedIn(0))
					os->UserDoSignIn(1, g_pGame->GetExclusiveControllerDeviceIndex());
				// Go immediately to profile verification since you are always logged in on PS3
				Execute(eFECMD_verify_profile, NULL);
#endif

#if !defined(XENON) && !defined(PS3)
				// PC will always be logged in
				Execute(eFECMD_verify_profile, NULL);
#endif
			}
			break;
		case eFFES_options_stereo:
			{
				// Turn nano glass off when entering in-game options stereo menu 
				// (need to see level to experience stereo options settings)
				if(m_currentMenu==eFlM_IngameMenu)
				{
					CNanoGlassGameEffect* pNanoGlassGameEffect = g_pGame->GetNanoGlassGameEffect();
					if(pNanoGlassGameEffect)
					{
						pNanoGlassGameEffect->SetMenu(false);
					}
				}
			}
			break;
		case eFFES_play_online:
			m_loadingMovieMapFromLevel.clear();
			break;
		case eFFES_blaze_console_login:
		case eFFES_blaze_console_create:	// intentional fall throughs
		case eFFES_blaze_console_password:
		case eFFES_blaze_console_forgot_password:
			{
				IFlashVariableObject *pText = NULL;
				FE_FLASHVAROBJ_REG(m_pFlashUI, FRONTEND_SUBSCREEN_PATH_SET("Info"), pText);
				if (screen == eFFES_blaze_console_login)
					pText->SetText("@ui_blaze_login_text_desc");
				else if (screen == eFFES_blaze_console_create)
					pText->SetText("@ui_blaze_console_create_text_desc");	// TODO: Enter password limitation info
				else if (screen == eFFES_blaze_console_password)
					pText->SetText("@ui_blaze_console_password_text_desc");
				else if (screen == eFFES_blaze_console_forgot_password)
					pText->SetText("@ui_blaze_console_forgot_password_text_desc");
				FE_FLASHOBJ_SAFERELEASE(pText);
			}
			break;
	};

	if (m_mpMenuHub)
	{
		m_mpMenuHub->EnterScreen(m_currentMenu, screen, goingForward);
	}

	if (m_pFriendInfo)
	{
		m_pFriendInfo->EnterScreen(m_currentMenu, screen);
	}
}

void CFlashFrontEnd::LeaveScreen(const EFlashFrontEndScreens screen, const EFlashFrontEndScreens nextScreen, bool goingBack, bool closing)
{
	switch(screen)
	{
	case eFFES_profile_login:
		{
				g_pGame->GetWarnings()->RemoveWarning("LogIn");
			}
		break;
	case eFFES_map:
		{
			m_controllerMouse.Deactivate();
		}
		break;
	case eFFES_saveicon:
		{
#if (defined(XENON) || defined(PS3))
			//Now that the save icon has been accepted, it's permissible to perform platform specific post-check tasks here, e.g. installing gamedata on the PS3
			gEnv->pSystem->GetPlatformOS()->PostBootCheckProcessing();
#endif
		}
		break;
	case eFFES_options_stereo:
		{
			// Turn nano glass back on when leaving in-game options stereo menu
			if(m_currentMenu==eFlM_IngameMenu)
			{
				CNanoGlassGameEffect* pNanoGlassGameEffect = g_pGame->GetNanoGlassGameEffect();
				if(pNanoGlassGameEffect)
				{
					pNanoGlassGameEffect->SetMenu(true);
				}
			}
		}
		break;
	};

	if (m_mpMenuHub)
	{
		m_mpMenuHub->LeaveScreen(m_currentMenu, screen, nextScreen, goingBack, closing);
	}

	if (m_pFriendInfo)
	{
		m_pFriendInfo->LeaveScreen(m_currentMenu, screen);
	}

	m_currentScreen = eFFES_unknown;
}


bool CFlashFrontEnd::IsGameActive() const
{
	return (g_pGame->GetIGameFramework()->StartingGameContext() || g_pGame->GetIGameFramework()->StartedGameContext());
}



bool CFlashFrontEnd::IsCustomizing() const
{
	return (m_currentMenu==eFlM_WeaponCustomization || m_currentMenu==eFlM_SuitCustomization);
}



bool CFlashFrontEnd::IsCustomizationMenu(const EFlashMenus menu) const
{
	return (menu==eFlM_WeaponCustomization || menu==eFlM_SuitCustomization);
}



bool CFlashFrontEnd::CanRunInEditor(EFlashMenus menu)
{
	return IsCustomizationMenu(menu) || menu==eFlM_TutorialBox || menu==eFlM_Showroom;
}


CMenuScreen* CFlashFrontEnd::GetScreen(const char* szName) const
{
	int iMenuScreenIndex = m_menuData.GetScreen(szName); 
	if (iMenuScreenIndex == -1)
		return NULL;

	CMenuScreen* pMenuScreen = m_menuData.GetScreen(iMenuScreenIndex);
	CRY_ASSERT(pMenuScreen != NULL);

	return pMenuScreen;
}


bool CFlashFrontEnd::AreTOSAccepted()
{
	const int tosAccepted = g_pGame->GetProfileOptions()->GetOptionValueAsInt("TOSAccepted");
	return !g_pGameCVars->g_EPD ? tosAccepted != 0 : s_tosAccepted;
}

bool CFlashFrontEnd::CanSkipTOS()
{
	return s_tosAccepted;
}

bool CFlashFrontEnd::MenuHasNanoGlass() const
{
	return (m_currentMenu!=eFlM_Scoreboard) && !IsCustomizing() && (m_currentMenu != eFlM_Showroom)  && (m_currentMenu != eFlM_TutorialBox);
}

bool CFlashFrontEnd::MenuEnablesOSM() const
{
	return gEnv->bMultiplayer && MenuHasNanoGlass() && m_currentMenu!=eFlM_Scoreboard;
}

void CFlashFrontEnd::FromGame(const bool pausegame)
{
	IActionMapManager *pActionMapManager = gEnv->pGame->GetIGameFramework()->GetIActionMapManager();
	if(!pActionMapManager)
		return;

	if(pausegame)
		g_pGame->GetIGameFramework()->PauseGame(true, false);

	if (IsCustomizing())
	{
		CActor* pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
		CWeapon* pWeapon = pActor ? pActor->GetWeapon(pActor->GetCurrentItemId()) : 0;
		if (pWeapon)
			pWeapon->CancelCharge();

		if(gEnv->bMultiplayer && m_currentScreen == eFFES_attachments)
		{
			g_pGameActions->FilterMPWeaponCustomizationMenu()->Enable(true);
		}
		else
		{
			g_pGameActions->FilterInfictionMenu()->Enable(true);
		}
	}
	else if (m_currentMenu == eFlM_Scoreboard)
	{
		g_pGameActions->FilterScoreboard()->Enable(true);
	}
	else
	{
		g_pGameActions->FilterIngameMenu()->Enable(true);
	}
	pActionMapManager->ReleaseFilteredActions();

	// Cutscene filters and InGame filters both use pass check
	// Only 1 filter using that should be active at a time
	// Must disable the others since the menu takes priority
	// otherwise menu actions will be filtered out when a cutscene is 
	// playing even if menu is open
	if (g_pGame->GetHUD()->IsCutScenePlaying() || m_video.IsPlaying())
	{
		IActionFilter* pCutsceneFilter = pActionMapManager->GetActionFilter("cutscene_player_moving");
		if (pCutsceneFilter != NULL && pCutsceneFilter->Enabled())
		{
			m_bFilterCutscenePlayerMovingEnabled = true;
			pCutsceneFilter->Enable(false);
		}

		pCutsceneFilter = pActionMapManager->GetActionFilter("cutscene_no_player");
		if (pCutsceneFilter && pCutsceneFilter->Enabled())
		{
			m_bFilterCutsceneNoPlayerEnabled = true;
			pCutsceneFilter->Enable(false);
		}
	}

	// Prevent mastermind / systemx grabbing filter from interfering with menu
	IActionFilter* pButtonMashingFilter = pActionMapManager->GetActionFilter("button_mashing_sequence");
	if (pButtonMashingFilter && pButtonMashingFilter->Enabled())
	{
		m_bFilterButtonMashingSequenceEnabled = true;
		pButtonMashingFilter->Enable(false);
	}

	//Pause the video only if it's not a loading video
	m_video.PauseCurrentVideo(pausegame && !m_bFlashRenderingDuringLoad);

	// Turn on nano glass screen effect
	if (MenuHasNanoGlass())
	{
		CNanoGlassGameEffect* pNanoGlassGameEffect = g_pGame->GetNanoGlassGameEffect();
		if(pNanoGlassGameEffect)
		{
			pNanoGlassGameEffect->SetMenu(true);
		}
	}

	// Enable OSM behind to speed up game.
	if(MenuEnablesOSM())
	{
		gEnv->pOverloadSceneManager->OverrideScale(0.0f, 0.5f);     // scale to minimum, over 0.5s
	}

	SHUDEvent hudEvent(eHUDEvent_OpenedIngameMenu);
	CHUDEventDispatcher::CallEvent(hudEvent);

	CHUD* pHUD = g_pGame->GetHUD();

	if (pHUD && !IsCustomizing())
	{
		pHUD->ActivateState("menu");

		if (!gEnv->bMultiplayer)
		{
			if (m_pMinigameManager->IsMinigameActive())
			{
				m_pMinigameManager->Pause(true, eMinigamePauseReason_InGameMenu);
			}

			if (pHUD->IsLoaded()) // Avoids initial loading
			{
				pHUD->OnPostUpdate(0.0f); // Force hud update

				pHUD->UnloadOnDemand(CHUD::eHUDOnDemandLoadingParam_2DAnd3DHud); // Unload flash player instances

				gEnv->pSystem->ResetFlashMeshCache();
			}
		}
	}
	else
	{
		g_pGame->GetHUD()->ActivateState("infiction_menu");
	}
}



void CFlashFrontEnd::ToGame(bool initialisingMenu)
{
	IActionMapManager *pActionMapManager = gEnv->pGame->GetIGameFramework()->GetIActionMapManager();
	if(!pActionMapManager)
		return;

	// Since can be using the holdTriggerDelayRepeatOverride in an action input (Overrides hold trigger delay if already fired once)
	// Need to make sure don't override the initial hold delay if pressed key in a menu, or before entering game and then pressing
	// that key before hitting anything else
	pActionMapManager->ClearStoredCurrentInputData();

	g_pGameActions->FilterIngameMenu()->Enable(false);
	g_pGameActions->FilterScoreboard()->Enable(false);
	g_pGameActions->FilterInfictionMenu()->Enable(false);
	g_pGameActions->FilterMPWeaponCustomizationMenu()->Enable(false);

	// Cutscene filters disabled in FromGame
	// Enable again if cutscene still playing now that leaving menu
	if (g_pGame->GetHUD()->IsCutScenePlaying() || m_video.IsPlaying())
	{
		if (m_bFilterCutscenePlayerMovingEnabled)
		{
			IActionFilter* pCutsceneFilter = pActionMapManager->GetActionFilter("cutscene_player_moving");
			if (pCutsceneFilter)
			{
				pCutsceneFilter->Enable(true);
			}
			m_bFilterCutscenePlayerMovingEnabled = false;
		}

		if (m_bFilterCutsceneNoPlayerEnabled)
		{
			IActionFilter* pCutsceneFilter = pActionMapManager->GetActionFilter("cutscene_no_player");
			if (pCutsceneFilter)
			{
				pCutsceneFilter->Enable(true);
			}
			m_bFilterCutsceneNoPlayerEnabled = false;
		}
	}

	// Reenable mastermind / systemx grabbing filter since was disabled to prevent from interfering with menu
	if (m_bFilterButtonMashingSequenceEnabled)
	{
		IActionFilter* pButtonMashingFilter = pActionMapManager->GetActionFilter("button_mashing_sequence");
		if (pButtonMashingFilter)
		{
			pButtonMashingFilter->Enable(true);
		}

		m_bFilterButtonMashingSequenceEnabled = false;
	}

	if (!gEnv->bMultiplayer)
	{
		// If we're singleplayer, unpause the game when leaving the menu
		if(g_pGame->GetIGameFramework()->IsGamePaused())
			g_pGame->GetIGameFramework()->PauseGame(false, false);

		m_video.PauseCurrentVideo(false);
	}

	if(!initialisingMenu)
	{
		CHUD* pHUD = g_pGame->GetHUD();

		if (!gEnv->bMultiplayer)
		{
			if (!IsCustomizing())
			{
				if (m_pMinigameManager->IsMinigameActive())
				{
					m_pMinigameManager->Pause(false, eMinigamePauseReason_InGameMenu);
				}

				if (!m_bIgnoreOnDemandLoadingOnEnterLevel)
				{
					pHUD->LoadOnDemand(CHUD::eHUDOnDemandLoadingParam_2DAnd3DHud); // Load back flash player instances
				}
				else
				{
					m_bIgnoreOnDemandLoadingOnEnterLevel = false; // Don't try to load first time when entering level since haven't unloaded
				}
			}
		}

		m_ignoreMenuOpeningUntilDefaultHUDStateIsSet = false;
		pHUD->ActivateDefaultState();
	}

	if(gEnv->bMultiplayer)
	{
		CNanoGlassGameEffect* pNanoGlassGameEffect = g_pGame->GetNanoGlassGameEffect();
		if(!pNanoGlassGameEffect || ((pNanoGlassGameEffect->GetCurrentState()&MENU_ACTIVE) == 0))
		{
			gEnv->pOverloadSceneManager->Reset();
		}
	}

	// Turn off nano glass menu screen effect
	if (MenuHasNanoGlass())
	{
		bool bDisableNanoGlass = true;

		CGameRules *pGameRules = g_pGame->GetGameRules();
		if (pGameRules)
		{
			IGameRulesStateModule *pStateModule = pGameRules->GetStateModule();
			if (pStateModule)
			{
				if (pStateModule->GetGameState() == IGameRulesStateModule::EGRS_PostGame)
				{
					const IGameRulesStateModule::EPostGameState postGameState = pStateModule->GetPostGameState();
					if ((postGameState == IGameRulesStateModule::ePGS_Scoreboard) || (postGameState == IGameRulesStateModule::ePGS_Top3))
					{
						bDisableNanoGlass = false;
					}
				}
			}
		}

		if (bDisableNanoGlass)
		{
			CNanoGlassGameEffect* pNanoGlassGameEffect = g_pGame->GetNanoGlassGameEffect();
			if(pNanoGlassGameEffect)
			{
				pNanoGlassGameEffect->SetMenu(false);
			}
		}
	}

	SHUDEvent hudEvent(eHUDEvent_ClosedIngameMenu);
	CHUDEventDispatcher::CallEvent(hudEvent);
}



void CFlashFrontEnd::RegisterCommand(EFlashFrontEndCommand command, const char *name)
{
	m_commandMap.insert(TCommandMap::value_type(CryStringUtils::CalculateHash(name), command));
}



CFlashFrontEnd::EFlashFrontEndCommand CFlashFrontEnd::GetCommand(const char *name)
{
	uint32 hash = CryStringUtils::CalculateHash(name);
	TCommandMap::iterator it = m_commandMap.find(hash);
	if (it != m_commandMap.end())
		return it->second;
	else
		return eFECMD_none;
}


void CFlashFrontEnd::OnActionEvent(const SActionEvent& event)
{
	switch(event.m_event)
	{
	case eAE_connectFailed:
		if (m_mpMenuHub)
		{
			m_mpMenuHub->ConnectionFailed();
		}
		break;
	case eAE_disconnected:
		if (m_mpMenuHub)
		{
			// We disconnect as part of the host migration flow, don't need to do anything
			if (g_pGame->GetHostMigrationState() == CGame::eHMS_NotMigrating)
			{
				m_mpMenuHub->Disconnected(event.m_value);
			}
		}
		break;
	case eAE_channelCreated:
		break;
	case eAE_resetBegin:
		ResetBegin();
		break;
	case eAE_resetEnd:
		ResetEnd();
		break;
	case eAE_resetProgress:
		ResetProgress(event.m_value);
		break;
	case eAE_inGame:
		{
			// Re-enter game during host migration flow, don't react
			if (g_pGame->GetHostMigrationState() == CGame::eHMS_NotMigrating)
			{
				if (gEnv->bMultiplayer && g_pGameCVars->g_flashrenderingduringloading)
				{
					m_bDelayedGameStart=true;
					if (m_bPreCacheDone)
					{
						OnSystemEvent(ESYSTEM_EVENT_LEVEL_PRECACHE_END, NULL, NULL);
					}
				}
				else
				{
					FinishedLoading();
				}
			}
		}
		break;
	case eAE_earlyPreUpdate:
		break;
	case eAE_mapCmdIssued:
		if (!g_pGame->GetGameLobby())	// Not a multiplayer lobby handled game
		{
			ShowLoadingScreen();
		}
		break;
	case eAE_unloadLevel:
		{
			UnloadLevelResources();
			ResetVolumeSettings(); //in case the level designers did some volume fading magic during the level
		}
		break;
	}
}



void CFlashFrontEnd::OnLevelEnd(const char* pNextLevel)
{
	if(!gEnv->IsEditor())
	{
		if(!pNextLevel || !pNextLevel[0])
		{
			//campaign finished
#if USE_BLAZE
			if(!gEnv->bMultiplayer && !gEnv->IsEditor())
			{
				if( ICrysis3Lobby* pC3Lobby = gEnv->pLobby->GetLobbyService( gEnv->pLobby->GetLobbyServiceType() )->GetCrysis3Lobby() )
				{
					if( ICrysis3PartnerTelemetry* pTelemetry = pC3Lobby->GetPartnerTelemetry() )
					{
						pTelemetry->CampaignCompleted();
					}
				}
			}
#endif //USE_BLAZE

			Execute(eFECMD_quit,"");
		}
	}
}



void CFlashFrontEnd::OnLoadGame(ILoadGame* pLoadGame)
{
#if USE_BLAZE
	if(!gEnv->bMultiplayer && !gEnv->IsEditor() && !IsGameActive())
	{
		if( ICrysis3Lobby* pC3Lobby = gEnv->pLobby->GetLobbyService( gEnv->pLobby->GetLobbyServiceType() )->GetCrysis3Lobby() )
		{
			if( ICrysis3PartnerTelemetry* pTelemetry = pC3Lobby->GetPartnerTelemetry() )
			{
				ICrysis3PartnerTelemetry::EGameDifficulty telemDifficulty = (ICrysis3PartnerTelemetry::EGameDifficulty)g_pGame->GetDifficultyForTelemetry();
				const char* levelName = "invalid";
				if(pLoadGame->HaveMetadata("sp_difficulty"))
				{
					const char* difficulty = pLoadGame->GetMetadata("sp_difficulty");
					if(difficulty!=NULL && difficulty[0])
					{
						telemDifficulty = (ICrysis3PartnerTelemetry::EGameDifficulty)g_pGame->GetDifficultyForTelemetry(atoi(difficulty));
					}
				}
				if(pLoadGame->HaveMetadata("sp_levelname"))
				{
					levelName = pLoadGame->GetMetadata("sp_levelname");
				}

				pTelemetry->StartGameSessionEvent(telemDifficulty, false, levelName, "SinglePlayer", CrySessionInvalidHandle);
			}
		}
	}
#endif //USE_BLAZE
}


void CFlashFrontEnd::ShowLoadingScreen()
{
	FE_LOG("ShowLoadingScreen %d", g_pGameCVars->g_flashrenderingduringloading);

	RemoveSchedule(eSchedule_Initialize);

	if(gEnv->IsEditor())
		return;

	if(gEnv->bMultiplayer)
	{
		if(!g_pGameCVars->g_flashrenderingduringloading)
		{
			Initialize(eFlM_LoadingScreen);
			OnLoadingProgress(NULL, 0);
		}
	}
	else
	{
		Initialize(eFlM_LoadingScreen);
		OnLoadingProgress(NULL, 0);
	}

	if(!g_pGameCVars->g_flashrenderingduringloading)
	{
		if(gEnv->bMultiplayer)
		{
			SetupMPLoadingScreen();
		}
		else
		{
			CryFixedStringT<64> hintText;
			CryFixedWStringT<256> localizedHintText;
			GetLoadingHint(hintText);
			localizedHintText = CHUDUtils::LocalizeStringW(hintText.c_str());

			IFlashVariableObject* pLoadScreenInfo = 0;
			FE_FLASHVAROBJ_REG(  m_pFlashUI, "HintText", pLoadScreenInfo );
			pLoadScreenInfo->SetText(localizedHintText.c_str());
			FE_FLASHOBJ_SAFERELEASE(pLoadScreenInfo);
		}
	}

	m_loadingMovieMapFromLevel.clear();
	m_loadingMovieMapFromMenu.clear();
}

void CFlashFrontEnd::SetupMPLoadingScreen()
{
	CRY_ASSERT(gEnv->bMultiplayer);

	// no need to do if we're showing the funky flash videos...or the editor
	if (gEnv->IsEditor() || g_pGameCVars->g_flashrenderingduringloading)
		return;

	CGameLobby *pGameLobby = g_pGame->GetGameLobby();

	if(pGameLobby)
	{
		const char* currentGameModeName = pGameLobby->GetLoadingGameModeName();
		const char* currentLevelName = pGameLobby->GetLoadingLevelName();
		
		CryFixedWStringT<64> gameModeName;
		CryFixedWStringT<32> levelName;
		CryFixedWStringT<256> variantDescription;
		CryFixedWStringT<256> gameModeDescription;

		gameModeName = CHUDUtils::LocalizeStringW(string().Format("@ui_rules_%s", currentGameModeName).c_str());
		gameModeDescription = CHUDUtils::LocalizeStringW(string().Format("@ui_rules_%s_desc", currentGameModeName).c_str());

		string fileName = PathUtil::GetFileName(currentLevelName);
		levelName = CHUDUtils::LocalizeStringW(g_pGame->GetMappedLevelName(fileName.c_str()));

		CScoreRewardTable::GetScoreRewardTable(currentLevelName, m_loadingScreenPerks, CScoreRewardTable::k_maxEntries);

		CPlayerProgression *pProgression = CPlayerProgression::GetInstance();
		int xpToNextRank = pProgression ? pProgression->GetData(EPP_XPToNextRank) : 0;

		if (CPlaylistManager *pPlaylistMgr = g_pGame->GetPlaylistManager())
		{
			const int activeVariant = pPlaylistMgr->GetActiveVariantIndex();
			if (const SGameVariant *pVariant = pPlaylistMgr->GetVariant(activeVariant))
			{
				const bool bRanked = (!pPlaylistMgr->IsUsingCustomVariant() && !pGameLobby->IsPasswordedGame());
				CryFixedWStringT<32> rankedState = CHUDUtils::LocalizeStringW( bRanked ? "@ui_serverlist_filter_ranked" : "@ui_menu_btn_server_unranked" );

				CryFixedWStringT<32> variantName = CHUDUtils::LocalizeStringW(pVariant->m_localName.c_str());
				variantDescription.Format(L"%ls (%ls): %ls", variantName.c_str(), rankedState.c_str(), gameModeDescription.c_str());
			}
		}

		FlashUtils::CScopedFlashVariableObjectRef gameTypeDetails(m_pFlashUI, "_root.GameTypeDetails");
		gameTypeDetails.Get()->SetVisible(true);

		FlashUtils::CScopedFlashVariableObjectRef infoPane(m_pFlashUI, "_root.Pane");
		infoPane.Get()->SetVisible(true);

		FlashUtils::CScopedFlashVariableObjectRef mapName(m_pFlashUI, "_root.GameTypeDetails.MapName.MapName");
		mapName.Get()->SetText(levelName.c_str());

		FlashUtils::CScopedFlashVariableObjectRef gameType(m_pFlashUI, "_root.GameTypeDetails.GameType.GameType");
		gameType.Get()->SetText(gameModeName.c_str());

		FlashUtils::CScopedFlashVariableObjectRef gameTypeDesc(m_pFlashUI, "_root.GameTypeDetails.Map_Image_BG.GameTypeDesc.GameDescription");
		gameTypeDesc.Get()->SetText(variantDescription.c_str());

		// Progression
		CryFixedStringT<DISPLAY_NAME_LENGTH> playerNameString;
		pGameLobby->GetLocalUserDisplayName(playerNameString);

		int maxRank = 0, rank = 0, displayRank = 0, reincarnations = 0;
		if (CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance())
		{
			maxRank = pPlayerProgression->GetData(EPP_MaxRank);
			rank = pPlayerProgression->GetData(EPP_Rank);
			displayRank = pPlayerProgression->GetData(EPP_DisplayRank);
			reincarnations = pPlayerProgression->GetData(EPP_Reincarnate);
		}

		FlashUtils::CScopedFlashVariableObjectRef rankIcon(m_pFlashUI, "_root.Pane.Pane.Hints.Promotion.Promotion.RankIcon");
		FlashUtils::CScopedFlashVariableObjectRef rankIconLoader(m_pFlashUI, "_root.Pane.Pane.Hints.Promotion.Promotion.RankIcon.IconLoader");
		rankIcon.Get()->SetMember("m_rank", SFlashVarValue(displayRank));
		rankIcon.Get()->SetMember("m_reincarnations", SFlashVarValue(reincarnations));
		rankIconLoader.Get()->Invoke0("Update");

		FlashUtils::CScopedFlashVariableObjectRef flashPlayerName(m_pFlashUI, "_root.Pane.Pane.Hints.Promotion.Promotion.PlayerName");
		flashPlayerName.Get()->SetText(playerNameString.c_str());

		FlashUtils::CScopedFlashVariableObjectRef rankText(m_pFlashUI, "_root.Pane.Pane.Hints.Promotion.Promotion.NextRank");
		FlashUtils::CScopedFlashVariableObjectRef xP(m_pFlashUI, "_root.Pane.Pane.Hints.Promotion.Promotion.XPToPromotion");

		if (rank == maxRank)
		{
			rankText.Get()->SetText("@ui_menu_max_rank");
			xP.Get()->SetText("");
		}
		else
		{
			rankText.Get()->SetText("@ui_setup_promotion");
			xP.Get()->SetText(string().Format("%dXP", xpToNextRank).c_str());
		}

		CryFixedStringT<128> mapImagePath;
		GetImageName(currentLevelName, &mapImagePath, eLSI_Preview);

		if (!mapImagePath.empty())
		{
			FlashUtils::CScopedFlashVariableObjectRef previewImage(m_pFlashUI, "_root.GameTypeDetails.Map_Image.ImageLoader");

			PreloadTexture(mapImagePath.c_str());

			CryFixedStringT<256> loadImagePath;
			loadImagePath.Format("img://%s", mapImagePath.c_str());
			previewImage.Get()->Invoke1("loadMovie", SFlashVarValue(loadImagePath.c_str()));
		}

		if(m_mpMenuHub)
		{
			// hint
			const char *hintStr=m_mpMenuHub->GetLoadingHintForGameMode();
			const char *localisedHintStr=CHUDUtils::LocalizeString(hintStr);
			FlashUtils::CScopedFlashVariableObjectRef mpHintText(m_pFlashUI, "_root.MPHintText");
			mpHintText.Get()->SetVisible(true);
			mpHintText.Get()->SetText(hintStr);

			// background
			CryFixedStringT<128> bgTexture;
			m_mpMenuHub->GetBackgroundLoadingImage(&bgTexture);
			
			ITexture* pBgTexture = !bgTexture.empty() ? gEnv->pRenderer->EF_LoadTexture(bgTexture.c_str(), FT_DONT_STREAM|FT_DONT_RESIZE) : NULL;

			if(pBgTexture)
			{
				FlashUtils::CScopedFlashVariableObjectRef bg(m_pFlashUI, "_root.mpbg");

				SFlashVarValue bgWidth(1280.f);
				SFlashVarValue bgHeight(720.f);
				float imgWidth = (float)pBgTexture->GetWidth();
				float imgHeight = (float)pBgTexture->GetHeight();
				float fXScale = 100.f;
				float fYScale = 100.f;

				if(bg.Get()->GetMember("_width", bgWidth))
				{
					float fWidth = (float) bgWidth.GetDouble();
					if(imgWidth > 0.f)
					{
						fXScale = (fWidth/imgWidth) * 100.f;
					}
				}


				if(bg.Get()->GetMember("_height", bgHeight))
				{
					float fHeight = (float) bgHeight.GetDouble();
					if(imgHeight > 0.f)
					{
						fYScale = (fHeight/imgHeight) * 100.f;
					}
				}

				gEnv->pRenderer->RemoveTexture(pBgTexture->GetTextureID());

				CryFixedStringT<64> imgLoader;
				imgLoader.Format("img://%s", bgTexture.c_str());
				bg.Get()->Invoke1("loadMovie", SFlashVarValue(imgLoader.c_str()));

				SFlashDisplayInfo displayInfo;
				displayInfo.SetXScale(fXScale);
				displayInfo.SetYScale(fYScale);
				bg.Get()->SetDisplayInfo(displayInfo);

				bg.Get()->SetVisible(true);
			}
		}

		// Team Perks
		const int numPerkDisplays = 3;

		CryFixedStringT<128> tempString;
		CryFixedStringT<128> tempString2;
		for ( int perkDisplayNum = 0; perkDisplayNum < numPerkDisplays; ++perkDisplayNum )
		{
			tempString.Format("_root.Pane.Pane.Perk%d", perkDisplayNum+1);	// Display name +1 than index
			FlashUtils::CScopedFlashVariableObjectRef perkDisplay(m_pFlashUI, tempString.c_str());

			bool bPerkValid = false;

			if (perkDisplayNum < CScoreRewardTable::k_maxEntries)
			{
				SScoreRewardTableEntry& reward = m_loadingScreenPerks[perkDisplayNum];

				if (m_loadingScreenPerks[perkDisplayNum].m_givePerk != ePerk_Null)
				{
					CPerkManager* pPerkInstance = CPerkManager::GetInstance();
					const SPerkData* pPerkData = pPerkInstance ? pPerkInstance->GetPerkData(reward.m_givePerk) : NULL;
					if (pPerkData)
					{
						perkDisplay.Get()->SetVisible(true);

						FlashUtils::CScopedFlashVariableObjectRef count(m_pFlashUI, tempString2.Format("%s.Dogtag", tempString.c_str()).c_str());
						FlashUtils::CScopedFlashVariableObjectRef name(m_pFlashUI, tempString2.Format("%s.Name", tempString.c_str()).c_str());
						FlashUtils::CScopedFlashVariableObjectRef descriptionText(m_pFlashUI, tempString2.Format("%s.ScrollingText.AnimatedText.Text", tempString.c_str()).c_str());
						FlashUtils::CScopedFlashVariableObjectRef description(m_pFlashUI, tempString2.Format("%s.ScrollingText", tempString.c_str()).c_str());
						FlashUtils::CScopedFlashVariableObjectRef icon(m_pFlashUI, tempString2.Format("%s.PerkIcon", tempString.c_str()).c_str());
						FlashUtils::CScopedFlashVariableObjectRef iconLoader(m_pFlashUI, tempString2.Format("%s.PerkIcon.IconLoader", tempString.c_str()).c_str());

						count.Get()->SetText(tempString2.Format("%d", reward.m_dogtagsNeeded).c_str());
						name.Get()->SetText(pPerkData->GetShowOnScreenName().c_str());
						descriptionText.Get()->SetText(pPerkData->GetDescription().c_str());
						description.Get()->Invoke0("Reset");

						icon.Get()->SetMember("PerkName", SFlashVarValue(pPerkData->GetIDName()));
						icon.Get()->SetMember("PerkTier", SFlashVarValue(1));
						iconLoader.Get()->Invoke0("Update");

						bPerkValid = true;
					}
				}
			}

			if (!bPerkValid)
			{
				perkDisplay.Get()->SetVisible(false);
			}
		}

		// hints
		if(m_mpMenuHub)
		{
			CMPLoadingHints::TGameModeRules gameModeRules;

			m_mpMenuHub->GetGameModeRules(currentGameModeName, gameModeRules);
		

			const int numHints = 3;
			int size = gameModeRules.size();

			FlashUtils::CScopedFlashVariableObjectRef gameModeHints(m_pFlashUI, "_root.Pane.Pane.Hints");
			if(size > 0)
			{
				gameModeHints.Get()->GotoAndStop(1);

				for(int i=0; i < numHints; i++)
				{
					tempString.Format("_root.Pane.Pane.Hints.Hint%d", i+1);
					FlashUtils::CScopedFlashVariableObjectRef gameModeHint(m_pFlashUI, tempString.c_str());

					if(gameModeRules[i].m_icon != "")
					{
						gameModeHint.Get()->GotoAndStop(2);

						tempString2.Format("%s.HintIcon", tempString.c_str());
						FlashUtils::CScopedFlashVariableObjectRef hintIcon(m_pFlashUI, tempString2.c_str());
						hintIcon.Get()->GotoAndStop(gameModeRules[i].m_icon.c_str());
					}
					else
					{
						gameModeHint.Get()->GotoAndStop(1);
					}

					tempString2.Format("%s.HintText", tempString.c_str());
					FlashUtils::CScopedFlashVariableObjectRef hintText(m_pFlashUI, tempString2.c_str());
					hintText.Get()->SetText(gameModeRules[i].m_stringid.c_str());
				}
			}
			else
			{
				gameModeHints.Get()->GotoAndStop(4);
			}
		}
		
#if USE_BLAZE_PC
		SDetailedServerInfo *pInfo = pGameLobby->GetDetailedServerInfo();
		if(pInfo)
		{
			FlashUtils::CScopedFlashVariableObjectRef messageClip(m_pFlashUI, "_root.ServerMessage");
			messageClip.Get()->SetVisible(true);

			FlashUtils::CScopedFlashVariableObjectRef motd(m_pFlashUI, "_root.ServerMessage.Message");
			motd.Get()->SetText(pInfo->m_motd);

			// server image cache is currently gamespy only, does it need to be?
			CryFixedStringT<DETAILED_SESSION_INFO_URL_SIZE> currentTexture;

			// Get server image if 1 is available
			CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub();
			CServerImageCache *pServerImageCache = pMPMenu ? pMPMenu->GetServerImageCache() : NULL;
			if (pServerImageCache)
			{
				const char* serverImageUrl = pInfo->m_url;
				if (serverImageUrl && serverImageUrl[0]!='\0')
				{
					CryHashStringId urlHash = serverImageUrl;
					pServerImageCache->GetServerImageFromCache(urlHash, serverImageUrl, false, &currentTexture);
				}

				pServerImageCache->CancelAllDownloads();
			} 

			if(!currentTexture.empty())
			{
				FlashUtils::CScopedFlashVariableObjectRef svLogo(m_pFlashUI, "_root.ServerLogo");
				svLogo.Get()->SetVisible(true);

				FlashUtils::CScopedFlashVariableObjectRef svImage(m_pFlashUI, "_root.ServerLogo.ServerImage");
				CryFixedStringT<64> imgLoader;
				imgLoader.Format("img://%s", currentTexture.c_str());
				svImage.Get()->Invoke1("loadMovie", SFlashVarValue(imgLoader.c_str()));
			}
		} // pInfo
#endif
	} // CGameLobby
}

bool CFlashFrontEnd::SetupFlashMultiplayerLoadingInfo()
{
	if(!g_pGameCVars->g_flashrenderingduringloading)
		return true;

	ResetLoadingBarProgress();

	CGameLobby *pGameLobby = g_pGame->GetGameLobby();
	IFlashPlayer *pPlayer = m_video.GetFlashPlayer();

	if(pGameLobby != NULL && pPlayer != NULL)
	{
		FlashUtils::CScopedFlashVariableObjectRef mapName(pPlayer, "_root.LSMLoader.GameModePages.MapName.MapName");

		// need to wait for asset to stream in, if it ever does
		if(mapName.Get() == FlashUtils::GetNullFlashVariableObject())
		{
			return false;
		}

		// Game mode name and level name
		const char *currentGameModeName = pGameLobby->GetLoadingGameModeName();
		const char *currentLevelName = pGameLobby->GetLoadingLevelName();
		CryFixedStringT<64> gameModeName;
		CryFixedStringT<32> levelName = currentLevelName;

		gameModeName.Format("@ui_rules_%s", currentGameModeName);
		gameModeName = CHUDUtils::LocalizeString(gameModeName.c_str());

		levelName = PathUtil::GetFileName(levelName.c_str()).c_str();
		levelName = g_pGame->GetMappedLevelName(levelName.c_str());

		CPlayerProgression *pProgression = CPlayerProgression::GetInstance();
		int xpToNextRank = pProgression ? pProgression->GetData(EPP_XPToNextRank) : 0;

		mapName.Get()->SetText(levelName.c_str());

		FlashUtils::CScopedFlashVariableObjectRef gameType(pPlayer, "_root.LSMLoader.GameModePages.GameType.GameType");
		gameType.Get()->SetText(gameModeName.c_str());

		bool bShowPage1 = false, bShowPage2 = false, bShowPage3 = false;

		if(m_mpMenuHub)
		{
			// Game mode rules

			CMPLoadingHints::TGameModeRules gameModeRules;

			m_mpMenuHub->GetGameModeRules(currentGameModeName, gameModeRules);
			int i;
			int page;
			int pos;
			
#ifndef _RELEASE
			if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_useTestData)
			{
				bShowPage1 = true;
				bShowPage2 = true;
				for(i=0; i < 5; i++)
				{
					GetGameRulePageAndPos(i, page, pos);

					FlashUtils::CScopedFlashVariableObjectRef hintText(pPlayer, string().Format("_root.LSMLoader.GameModePages.Page%d.Description%d.HintText", page, pos).c_str());
					FlashUtils::CScopedFlashVariableObjectRef hintIcon(pPlayer, string().Format("_root.LSMLoader.GameModePages.Page%d.Description%d.HintIcon", page, pos).c_str());

					hintText.Get()->SetText(string().Format("This is rule %d", i+1).c_str());
					hintIcon.Get()->GotoAndStop(string().Format("%d", pos).c_str());
				}
			}
			else
#endif
			{
				int size = gameModeRules.size();
				
				if(size > 0)
				{
					bShowPage1 = true;
					if (size > 3)
					{
						bShowPage2 = true;
					}
				}

#ifndef _RELEASE
				// Warning messages if we have no rules
				if (size == 0)
				{
					FlashUtils::CScopedFlashVariableObjectRef hintText(pPlayer, string().Format("_root.LSMLoader.GameModePages.Page%d.Description%d.HintText", 1, 1).c_str());
					hintText.Get()->SetText("[WARNING] We should have always at least one hint!");
				}
#endif

				for(i=0; i < size; i++)
				{
					GetGameRulePageAndPos(i, page, pos);

					FlashUtils::CScopedFlashVariableObjectRef hintText(pPlayer, string().Format("_root.LSMLoader.GameModePages.Page%d.Description%d.HintText", page, pos).c_str());
					FlashUtils::CScopedFlashVariableObjectRef hintIcon(pPlayer, string().Format("_root.LSMLoader.GameModePages.Page%d.Description%d.HintIcon", page, pos).c_str());
					hintText.Get()->SetText(gameModeRules[i].m_stringid.c_str());
					if (!gameModeRules[i].m_icon.empty())
					{
						hintIcon.Get()->GotoAndStop(gameModeRules[i].m_icon.c_str());
					}
					else
					{
						hintIcon.Get()->GotoAndStop(1);
					}
				}
			}

			for (;i<6;++i)
			{
				if (i!=0)
				{
					GetGameRulePageAndPos(i, page, pos);

					FlashUtils::CScopedFlashVariableObjectRef desc(pPlayer, string().Format("_root.LSMLoader.GameModePages.Page%d.Description%d.", page, pos).c_str());
					desc.Get()->SetVisible(false);
				}
			}
		}

		// Progression
		int xpInCurrRank = 0, xpForCurrRank = 0, xpForNextRank = 0, maxRank = 0, rank = 0, displayRank = 0, nextDisplayRank = 0, reincarnations = 0;
		if (CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance())
		{
			maxRank = pPlayerProgression->GetData(EPP_MaxRank);
			rank = pPlayerProgression->GetData(EPP_Rank);
			nextDisplayRank = pPlayerProgression->GetData(EPP_NextDisplayRank);
			displayRank = pPlayerProgression->GetData(EPP_DisplayRank);
			reincarnations = pPlayerProgression->GetData(EPP_Reincarnate);
			xpForCurrRank = pPlayerProgression->GetXPForRank(rank);
			xpForNextRank = pPlayerProgression->GetXPForRank(rank+1);
			xpInCurrRank = pPlayerProgression->GetData(EPP_XPInCurrentRank);
		}

		FlashUtils::CScopedFlashVariableObjectRef rankIcon(pPlayer, "_root.LSMLoader.GameModePages.Promotion.Promotion.RankIcon");
		FlashUtils::CScopedFlashVariableObjectRef rankIconLoader(pPlayer, "_root.LSMLoader.GameModePages.Promotion.Promotion.RankIcon.IconLoader");
		rankIcon.Get()->SetMember("m_rank", SFlashVarValue(displayRank));
		rankIcon.Get()->SetMember("m_reincarnations", SFlashVarValue(reincarnations));
		rankIconLoader.Get()->Invoke0("Update");

		//Cached session variables
		const CMPMenuHub::SCachedMultiplayerLoadingInfo& cachedMPInfo = GetMPMenu()->GetCachedLoadingInfo();

		FlashUtils::CScopedFlashVariableObjectRef flashPlayerName(pPlayer, "_root.LSMLoader.GameModePages.Promotion.Promotion.PlayerName");
		FlashUtils::CScopedFlashVariableObjectRef rankNumber(pPlayer, "_root.LSMLoader.GameModePages.Promotion.Promotion.RankNum");
		flashPlayerName.Get()->SetText(cachedMPInfo.m_playerNameString.c_str());
		rankNumber.Get()->SetText(string().Format("%d", displayRank));

		FlashUtils::CScopedFlashVariableObjectRef rankText(pPlayer, "_root.LSMLoader.GameModePages.Promotion.Promotion.NextRank");
		FlashUtils::CScopedFlashVariableObjectRef xP(pPlayer, "_root.LSMLoader.GameModePages.Promotion.Promotion.XPToPromotion");

		FlashUtils::CScopedFlashVariableObjectRef nextRankNumber(pPlayer, "_root.LSMLoader.GameModePages.Promotion.Promotion.NextRankNum");
		FlashUtils::CScopedFlashVariableObjectRef xPBar(pPlayer, "_root.LSMLoader.GameModePages.Promotion.Promotion.Bar");

		if (rank == maxRank)
		{
			rankText.Get()->SetText("@ui_menu_max_rank");
			xP.Get()->SetText("");
			nextRankNumber.Get()->SetText("");
			xPBar.Get()->GotoAndStop(101);
		}
		else
		{
			FlashUtils::CScopedFlashVariableObjectRef nextRankIcon(pPlayer, "_root.LSMLoader.GameModePages.Promotion.Promotion.NextRankIcon");
			FlashUtils::CScopedFlashVariableObjectRef nextRankIconLoader(pPlayer, "_root.LSMLoader.GameModePages.Promotion.Promotion.NextRankIcon.IconLoader");

			rankText.Get()->SetText("@ui_setup_promotion");
			xP.Get()->SetText(string().Format("%d XP", xpToNextRank).c_str());
			nextRankNumber.Get()->SetText(string().Format("%d", nextDisplayRank));
			nextRankIcon.Get()->SetMember("m_rank", SFlashVarValue(nextDisplayRank));
			nextRankIcon.Get()->SetMember("m_reincarnations", SFlashVarValue(reincarnations));
			nextRankIconLoader.Get()->Invoke0("Update");

			int xpBetweenRanks = (xpForNextRank - xpForCurrRank);
			int progress=1;
			if (xpBetweenRanks > 0)
			{
				progress = (xpInCurrRank*100)/xpBetweenRanks + 1;
			}
			xPBar.Get()->GotoAndStop(progress);
		}

		// Hints
		m_video.SetupMPHints();

		const bool shouldShowPerks = !(strcmpi(currentGameModeName, "Gladiator") == 0 || strcmpi(currentGameModeName, "Assault") == 0);
		if(shouldShowPerks)
		{
			// Team Perks
			const int numPerkDisplays = 4;

			CryFixedStringT<128> tempString;
			CryFixedStringT<128> tempString2;
			bShowPage3 = true;
			bool bAnyValidPerk = false;
			for ( int perkDisplayNum = 0; perkDisplayNum < numPerkDisplays; ++perkDisplayNum )
			{
				tempString.Format("_root.LSMLoader.GameModePages.Page3.Perk%d", perkDisplayNum+1);	// Display name +1 than index
				FlashUtils::CScopedFlashVariableObjectRef perkDisplay(pPlayer, tempString.c_str());

				bool bPerkValid = false;

				if (perkDisplayNum < CScoreRewardTable::k_maxEntries)
				{
					SScoreRewardTableEntry& reward = m_loadingScreenPerks[perkDisplayNum];

					if (m_loadingScreenPerks[perkDisplayNum].m_givePerk != ePerk_Null)
					{
						CPerkManager* pPerkInstance = CPerkManager::GetInstance();
						const SPerkData* pPerkData = pPerkInstance ? pPerkInstance->GetPerkData(reward.m_givePerk) : NULL;
						if (pPerkData)
						{
							perkDisplay.Get()->SetVisible(true);

							FlashUtils::CScopedFlashVariableObjectRef count(pPlayer, tempString2.Format("%s.Dogtag", tempString.c_str()).c_str());
							FlashUtils::CScopedFlashVariableObjectRef name(pPlayer, tempString2.Format("%s.Name", tempString.c_str()).c_str());
							FlashUtils::CScopedFlashVariableObjectRef descriptionText(pPlayer, tempString2.Format("%s.ScrollingText.AnimatedText.Text", tempString.c_str()).c_str());
							FlashUtils::CScopedFlashVariableObjectRef description(pPlayer, tempString2.Format("%s.ScrollingText", tempString.c_str()).c_str());
							FlashUtils::CScopedFlashVariableObjectRef icon(pPlayer, tempString2.Format("%s.PerkIcon", tempString.c_str()).c_str());
							FlashUtils::CScopedFlashVariableObjectRef iconLoader(pPlayer, tempString2.Format("%s.PerkIcon.IconLoader", tempString.c_str()).c_str());

							count.Get()->SetText(tempString2.Format("%d", reward.m_dogtagsNeeded).c_str());
							name.Get()->SetText(pPerkData->GetShowOnScreenName().c_str());
							//descriptionText.Get()->SetText(pPerkData->GetDescription().c_str());
							descriptionText.Get()->SetText("");
							description.Get()->Invoke0("Reset");

							icon.Get()->SetMember("PerkName", SFlashVarValue(pPerkData->GetIDName()));
							icon.Get()->SetMember("PerkTier", SFlashVarValue(1));
							iconLoader.Get()->Invoke0("Update");

							bPerkValid = true;
							bAnyValidPerk = true;
						}
					}
				}

				if (!bPerkValid)
				{
					perkDisplay.Get()->SetVisible(false);
				}
			}

			FlashUtils::CScopedFlashVariableObjectRef minimap(pPlayer, "_root.LSMLoader.GameModePages.Page3.Minimap");
			if (bAnyValidPerk)
			{
				minimap.Get()->GotoAndStop("bonus");
			}
			else
			{
				minimap.Get()->GotoAndStop("no_bonus");
			}
		}

		// Set in flash wich pages are visible (those that have content in them)
		FlashUtils::CScopedFlashVariableObjectRef gameModePages(pPlayer, "_root.LSMLoader.GameModePages");

		if (bShowPage1 || !(bShowPage1 || bShowPage2 || bShowPage3))
		{
			gameModePages.Get()->SetMember("m_showPage1", true);
		}

		if (bShowPage2)
		{
			gameModePages.Get()->SetMember("m_showPage2", true);
		}

		if (bShowPage3)
		{
			gameModePages.Get()->SetMember("m_showPage3", true);
		}


		// Background Image
		CryFixedStringT<128> imagePath;

    imagePath = m_mpMenuHub->GetBGImageForGameMode();

		if (imagePath.empty())
		{
			GetImageName(currentLevelName, &imagePath, eLSI_Background);
		}

		FlashUtils::CScopedFlashVariableObjectRef LoadingRoot(pPlayer, "_root.LSMLoader");
		if (!imagePath.empty())
		{
			FlashUtils::CScopedFlashVariableObjectRef BGImage(pPlayer, "_root.LSMLoader.ImageLoader");

			CryFixedStringT<256> loadImagePath;
			loadImagePath.Format("img://%s", imagePath.c_str());
			BGImage.Get()->Invoke1("loadMovie", SFlashVarValue(loadImagePath.c_str()));
			pPlayer->Advance(0.f);
			LoadingRoot.Get()->Invoke0("ResizeBGImage");
		}

		//Minimap Image
		GetImageName(currentLevelName, &imagePath, eLSI_Minimap);
		if (!imagePath.empty())
		{
			FlashUtils::CScopedFlashVariableObjectRef MinimapImage(pPlayer, "_root.LSMLoader.GameModePages.Page3.Minimap.MinimapLoader");
			CryFixedStringT<256> loadImagePath;
			imagePath.replace(".tif", ".dds");
			loadImagePath.Format("img://%s", imagePath.c_str());
			MinimapImage.Get()->Invoke1("loadMovie", SFlashVarValue(loadImagePath.c_str()));
		}

		// Current form XP
		const SSessionNames &sessionNames = pGameLobby->GetSessionNames();
		unsigned int numPlayers			  = sessionNames.Size();
		CRY_ASSERT(!sessionNames.m_sessionNames.empty()); 

		const SSessionNames::SSessionName &localPlayer = sessionNames.m_sessionNames[0];
		const uint32 localConUid = localPlayer.m_conId.m_uid;

		TAverageXPEntries entries;
		entries.reserve(numPlayers);

		IFlashVariableObject * pEntriesArr = NULL;
		FE_FLASHVAROBJ_REG(pPlayer, "_root.LSMLoader.m_currentFormXPArray", pEntriesArr);
		pEntriesArr->ClearElements();

#ifndef _RELEASE
		if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_useTestData)
		{
			entries.push_back( SAverageXPEntry(2,	200, localPlayer.m_conId.m_uid, 0, false, false, "Yourself"));
			entries.push_back( SAverageXPEntry(7,	720, 0, 2, false, false, "Fake Player"));
			entries.push_back( SAverageXPEntry(4, 400, 0, 1, false, true, HUD_CVARS_NAMES_AS_WS_WITH_CLAN));
			entries.push_back( SAverageXPEntry(7,	800, 0, 2, false, false, "[TAG] Dummy Player"));
			entries.push_back( SAverageXPEntry(1, 0, 0, 0, true, false, "Player Dummy"));
			entries.push_back( SAverageXPEntry(1, 0, 0, 0, true, false, "Random Name"));
			entries.push_back( SAverageXPEntry(5, 600, 0, 0, false, false, "Name Random"));
			entries.push_back( SAverageXPEntry(8,	1000,	0, 4, false, false, "Cheater"));
			entries.push_back( SAverageXPEntry(7,	700, 0, 2, false, false, "Another One"));
			numPlayers = 9;
		}
		else
#endif
		{
			CSquadManager* pSquadMgr = g_pGame->GetSquadManager();
			CryUserID pSquadLeaderId = pSquadMgr->GetSquadLeader();
			bool isSquadLeaderValid = pSquadLeaderId.IsValid();

			for (unsigned int i = 0; i < numPlayers; ++i)
			{
				const SSessionNames::SSessionName &sessionName = sessionNames.m_sessionNames[i];
				CryFixedStringT<DISPLAY_NAME_LENGTH> name;
				sessionName.GetDisplayName(name);
				CryUserID userId = pGameLobby->GetUserIDFromChannelID(sessionName.m_conId.m_uid);
				bool isSquadLeader = ( isSquadLeaderValid && (pSquadLeaderId == userId));

				entries.push_back( SAverageXPEntry(
					(int)sessionName.m_userData[eLUD_Rank],
					sessionName.GetLastFiveMatchesXPAvg(),
					sessionName.m_conId.m_uid,
					sessionName.GetReincarnations(),
					pSquadMgr->IsSquadMateByUserId(userId),
					isSquadLeader,
					name ));
			}
		}

		std::sort(entries.begin(), entries.end(), SAverageXPEntry::SortFunction());

		unsigned int localIdx;
		for(localIdx=0; ; ++localIdx)
		{
			if ( localPlayer.m_conId.m_uid == entries[localIdx].m_uid)
			{
				entries[localIdx].m_isLocal = true;
				break;
			}
		}

		AddCurrentXPFormEntry(pEntriesArr, 1, entries[0]);
		if(localIdx<=3)
		{
			for (unsigned int i=1; (i<=4) && (i<numPlayers); ++i)
			{
				AddCurrentXPFormEntry(pEntriesArr, i+1, entries[i]);
			}
		}
		else if ((numPlayers>=5) && (localIdx == (numPlayers-1)) )
		{
			for (unsigned int i=(localIdx-3); i<=localIdx; ++i)
			{
				AddCurrentXPFormEntry(pEntriesArr, i+1, entries[i]);
			}
		}
		else
		{
			for (unsigned int i=(localIdx-2); i<=(localIdx+1); ++i)
			{
				AddCurrentXPFormEntry(pEntriesArr, i+1, entries[i]);
			}
		}

		LoadingRoot.Get()->Invoke0("UpdateCurrentFormXP");
		FE_FLASHOBJ_SAFERELEASE(pEntriesArr);

		// Challenges
		PopulateChallenges(pPlayer);

// the server image cache is wrapped around gamespy only at the moment, seeing as how the info play
// was for C2 gamespy hosted server partners, I've nerfed the lot around gamespy for now, though it would
// be nice if it could be made more generic so that it could used in other projects in the future
#if USE_SERVER_IMAGE_CACHE
		FlashUtils::CScopedFlashVariableObjectRef sessionName(pPlayer, "_root.LSMLoader.GameModePages.Server.ServerDetails.Title");
		sessionName.Get()->SetText(cachedMPInfo.m_currentSessionName);

		if(strlen(cachedMPInfo.m_motd)>0)
		{
			FlashUtils::CScopedFlashVariableObjectRef message(pPlayer, "_root.LSMLoader.GameModePages.Server.ServerDetails.Info");
			message.Get()->SetText(cachedMPInfo.m_motd);
		}

		CryFixedStringT<DETAILED_SESSION_INFO_URL_SIZE> currentTexture;

		// Get server image if 1 is available
		CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub();
		CServerImageCache *pServerImageCache = pMPMenu ? pMPMenu->GetServerImageCache() : NULL;
		if (pServerImageCache)
		{
			if (strlen(cachedMPInfo.m_url)>0)
			{
				CryHashStringId urlHash = cachedMPInfo.m_url;
				pServerImageCache->GetServerImageFromCache(urlHash, cachedMPInfo.m_url, false, &currentTexture);
			}

			pServerImageCache->CancelAllDownloads();
		} 

		if(!currentTexture.empty())
		{
			FlashUtils::CScopedFlashVariableObjectRef image(pPlayer, "_root.LSMLoader.GameModePages.Server.ServerDetails.ServerImage");
			CryFixedStringT<64> imgLoader;
			imgLoader.Format("img://%s", currentTexture.c_str());
			image.Get()->Invoke1("loadMovie", SFlashVarValue(imgLoader.c_str()));
		}
#else

		FlashUtils::CScopedFlashVariableObjectRef serverDetails(pPlayer, "_root.LSMLoader.GameModePages.Server");
		serverDetails.Get()->SetVisible(false);
#endif

#if USE_BLAZE
		IFlashVariableObject *pCurrentFormXPArray = NULL;
		FE_FLASHVAROBJ_REG(pPlayer, "_root.LSMLoader.m_xpData", pCurrentFormXPArray);
		// Current XP Form (from remote stats)
		pCurrentFormXPArray->ClearElements();

		CPersistantStats *pStats = CPersistantStats::GetInstance();
		// NOTE currently within pStats 0 == MOST RECENT GAME , 5 == OLDEST GAME. So currently sorted in newest -> oldest order. Want to display oldest -> newest on graph so flip.
		for (int i = CRYSIS3_NUM_HISTORY_ENTRIES-1; i >= 0; --i)
		{
			const SSessionStats* pSessionStats = pStats->GetPreviousGameSessionStatsForClient(i);
			if(pSessionStats)
			{
				pCurrentFormXPArray->PushBack(pSessionStats->m_xpHistoryDelta);
			}
		}

		LoadingRoot.Get()->Invoke0("UpdateCurrentForm");
		FE_FLASHOBJ_SAFERELEASE(pCurrentFormXPArray);
#endif
	}

	return true;
}

void CFlashFrontEnd::GetGameRulePageAndPos(int idx, int &page, int &pos) const
{
	if (idx<=2)
	{
		page = 1;
		pos = idx+1;
	}
	else
	{
		page = 2;
		pos = idx - 2;
	}
}

void CFlashFrontEnd::AddCurrentXPFormEntry(IFlashVariableObject * pEntriesArr, int place, const SAverageXPEntry &entry) const
{
	IFlashPlayer *pPlayer = m_video.GetFlashPlayer();

	IFlashVariableObject *pNewObject = NULL;
	if (pPlayer->CreateObject("Object", NULL, 0, pNewObject))
	{
		pNewObject->SetMember("Place", string().Format("%d.", place).c_str());
		pNewObject->SetMember("Name", entry.m_name.c_str());
		pNewObject->SetMember("Score", string().Format("%d", entry.m_averageXP).c_str());
		pNewObject->SetMember("Local", entry.m_isLocal);
		pNewObject->SetMember("SquadMember", entry.m_squadMember);
		pNewObject->SetMember("SquadLeader", entry.m_squadLeader);
		pNewObject->SetMember("Rank", string().Format("%d", entry.m_rank).c_str());
		pNewObject->SetMember("Reincarnations", entry.m_numReincarnations);


		pEntriesArr->PushBack(pNewObject);

		pNewObject->Release();
	}
}

void CFlashFrontEnd::PopulateChallenges(IFlashPlayer * pPlayer)
{
	string tempPath;
	IFlashVariableObject * pRoot = NULL;
	IFlashVariableObject * pChallengesArr = NULL;
	IFlashVariableObject * pPadButton = NULL;
	CryFixedStringT<64> loaderPath = "_root.LSMLoader.RightPanel.ChallengeLoader";
	CryFixedStringT<32> challengeFlashPath =  "cw2_Menus_ChallengeBar.gfx";

	FE_FLASHVAROBJ_REG(pPlayer, loaderPath.c_str(), pRoot);

	if (!challengeFlashPath.empty())
	{
		pRoot->Invoke1("loadMovie", SFlashVarValue(challengeFlashPath.c_str()));
		pPlayer->Advance(0.f); // Advance to make sure loader has loaded
	}

	tempPath.Format("%s.m_challengesArr", loaderPath.c_str());
	FE_FLASHVAROBJ_REG(pPlayer, tempPath.c_str(), pChallengesArr);

	// Rows version
	tempPath.Format("%s.ChallengesRows.StartButton", loaderPath.c_str());
	FE_FLASHVAROBJ_REG(pPlayer, tempPath.c_str(), pPadButton);
	pPadButton->SetVisible(false);
	FE_FLASHOBJ_SAFERELEASE(pPadButton);

	pRoot->SetMember("m_selectable", SFlashVarValue(false));
	pRoot->SetMember("m_useDarkBG", SFlashVarValue(true));

	m_challengesBarPopulator.SetFlashObjects(pPlayer, pRoot, pChallengesArr);

	bool bChallengesAvailable = m_challengesBarPopulator.UpdateChallengesBar();

	FlashUtils::CScopedFlashVariableObjectRef rightPanel(pPlayer, "_root.LSMLoader.RightPanel");
	rightPanel.Get()->SetMember("m_challengesAvailable", bChallengesAvailable);

	m_challengesBarPopulator.Clear();

	FE_FLASHOBJ_SAFERELEASE(pRoot);
	FE_FLASHOBJ_SAFERELEASE(pChallengesArr);
}

void CFlashFrontEnd::GetImageName(const char *levelFileName, CryFixedStringT<128>* pOutLevelImageName, ELoadingScreenImage type) const
{
	IF_UNLIKELY(!levelFileName || !pOutLevelImageName)
	{
		return;
	}

	pOutLevelImageName->assign("");

	ILevelInfo* pLevelInfo = gEnv->pGame->GetIGameFramework()->GetILevelSystem()->GetLevelInfo(levelFileName);
	if(pLevelInfo)
	{
		const char *pImage = NULL;
		if (type == eLSI_Background)
		{
			pImage = pLevelInfo->GetBackgroundImagePath();
		}
		else if (type == eLSI_Minimap)
		{
			pImage = pLevelInfo->GetMinimapImagePath();
		}
		else if (type==eLSI_Preview)
		{
			pImage = pLevelInfo->GetPreviewImagePath();
		}

		if (pImage != NULL && pImage[0])
		{
			CDLCManager*  pDLCManager = g_pGame->GetDLCManager();

			if( pDLCManager->GetRequiredDLCsForLevel( levelFileName ) != 0 )
			{
				//get the preview out of the DLC pak, path should be good
				pOutLevelImageName->Format("%s/%s", pLevelInfo->GetPath(), pImage);
			}
			else
			{
				//get the preview out of the textures pak
				pOutLevelImageName->Format("textures/%s/%s", pLevelInfo->GetPath(), pImage);
			}
		}
	}
}

void CFlashFrontEnd::ResetBegin()
{
	g_pGame->GetHUD()->ActivateState("no_hud"); // hide the hud
}

void CFlashFrontEnd::ResetEnd()
{
	g_pGame->GetHUD()->ActivateDefaultState(); // show the hud
}

void CFlashFrontEnd::ResetProgress(int progress)
{
}

void CFlashFrontEnd::ResetVolumeSettings()
{
	ICVar* pCVar = gEnv->pConsole->GetCVar("s_GameSFXVolume");
	if(pCVar)
	{
		pCVar->Set(1.0f);
	}
	pCVar = gEnv->pConsole->GetCVar("s_GameMusicVolume");
	if(pCVar)
	{
		pCVar->Set(1.0f);
	}
	pCVar = gEnv->pConsole->GetCVar("s_GameDialogVolume");
	if(pCVar)
	{
		pCVar->Set(1.0f);
	}
}

//////////////////////////////////////////////////////////////////////////
void CFlashFrontEnd::ShowShowRoom()
{
  Initialize(eFlM_Showroom);

	g_pGame->SetRichPresence(CGame::eRPS_nanosuitShowRoom);
}
//////////////////////////////////////////////////////////////////////////
void CFlashFrontEnd::HideShowRoom()
{
  if(IsGameActive() && m_blockClose==false)
  {
    Schedule(eSchedule_Clear);
  }
}

void CFlashFrontEnd::RefreshCurrentScreen()
{
	Schedule(eSchedule_RefreshCurrentScreen);
}

#if !defined(_RELEASE)
void CFlashFrontEnd::DebugWatches()
{
	if(g_pGame->GetHUD()->GetCVars()->menu_debugScreenStack)
	{
		TScreenStack::const_iterator it = m_screenStack.begin();
		TScreenStack::const_iterator itEnd = m_screenStack.end();
		
		CryWatch("Menu Current Menu %d", (int)m_currentScreen);
		CryWatch("Menu Current Screen %s", CMenuScreen::GetScreenNameByType(m_currentScreen));
		CryWatch("Menu Screen Stack size %d", m_screenStack.size());
		CryWatch("Menu Current Data path %s", m_menuData.GetPath());
		for(int i=0;it!=itEnd;++it)
		{
			const CMenuScreen *screen = (*it >= 0) ? m_menuData.GetScreen(*it) : NULL;
			CryWatch("  %d. %d - %s", i, *it, screen?screen->GetName():"null");

			i++;
		}
	}

	if(g_pGame->GetHUD()->GetCVars()->fea_debug)
	{
		m_audio->DebugWatches();
	}
}

//////////////////////////////////////////////////////////////////////////
void CFlashFrontEnd::DebugPost3DRenderer()
{
	if(g_pGameCVars->g_post3DRendererDebug)
	{
		// Force post effect active
		gEnv->p3DEngine->SetPostEffectParam("Post3DRenderer_Active",1.0f,true);

		// Get post3DRenderer texture
		static ITexture* pPost3DRendererTexture = NULL;
		if(pPost3DRendererTexture == NULL)
		{
			pPost3DRendererTexture = gEnv->pRenderer->EF_LoadTexture("$BackBuffer");
		}

		// Render debug view
		CHUD* pHUD = g_pGame->GetHUD();
		if(pHUD != NULL && pPost3DRendererTexture != NULL)
		{
			ScreenLayoutManager* pLayoutManager = pHUD->GetLayoutManager();
			C2DRenderUtils* pRenderUtils = pHUD->Get2DRenderUtils();

			if(pRenderUtils != NULL && pLayoutManager != NULL)
			{
				const float screenWidth  = pLayoutManager->GetVirtualWidth();
				const float screenHeight = pLayoutManager->GetVirtualHeight();
				
				pRenderUtils->PreRender();
				pLayoutManager->SetState(eSLO_FullScreen);

				// Render black background
				const float screenLeft = 0.0f;
				const float screenTop = 0.0f;
				const ColorF backgroundColor(0.2f, 0.2f, 0.2f, 1.0f);
				pRenderUtils->DrawQuad(screenLeft,screenTop,screenWidth,screenHeight,backgroundColor);

				// Render post3DRenderer texture
				const float rotation = 0.0f;
				const float u0 = 0.0f;
				const float v0 = 1.0f;
				const float u1 = 1.0f;
				const float v1 = 0.0f;
				const ColorF post3DColor(1.0f,1.0f,1.0f,1.0f);
				pRenderUtils->DrawImage(pPost3DRendererTexture->GetTextureID(),screenLeft,screenTop,screenWidth,screenHeight,rotation,post3DColor,u0,v0,u1,v1);

				// Draw grid
				if(g_pGameCVars->g_post3DRendererDebugGridSegmentCount > 0)
				{
					const ColorF lineColor(1.0f,1.0f,1.0f,0.2f);
					const float fontSize = 16.0f;
					const float safeTextX = 30.0f;
					const float safeTextY = 20.0f;
					const ColorF textColor(1.0f,1.0f,1.0f,1.0f);

					int segmentCount = g_pGameCVars->g_post3DRendererDebugGridSegmentCount;
					int lineCount = segmentCount - 1;
					float step = 1.0f / segmentCount;
					float currentStep = 0.0f;

					// Draw grid
					for(int i=0; i<lineCount; i++)
					{
						currentStep += step;

						char uvCoord[16];
						cry_sprintf(uvCoord, 16, "%f", currentStep);

						pRenderUtils->DrawLine(screenLeft,screenHeight*currentStep,screenWidth,screenHeight*currentStep,lineColor);
						pRenderUtils->DrawText(screenLeft+safeTextX,screenHeight*currentStep,fontSize,fontSize,uvCoord,textColor);
						pRenderUtils->DrawLine(screenWidth*currentStep,screenTop,screenWidth*currentStep,screenHeight,lineColor);
						pRenderUtils->DrawText(screenWidth*currentStep,screenTop+safeTextY,fontSize,fontSize,uvCoord,textColor);
					}
				}

				pRenderUtils->PostRender();
			}
		}
	}
}

#endif


//////////////////////////////////////////////////////////////////////////

// This should only be called on the Main thread
void CFlashFrontEnd::ShowSaveMessage(bool writing)
{
	if(!g_pGameCVars->g_EPD)	// removed for EPD
	{
		//CryLog("CFlashFrontEnd::ShowSaveMessage() writing=%d", writing);

		m_bDesiredShowSaveIcon = writing;
	}
}

// One thing to note is that during flash rendering whilst loading into MP this function will be called from the Render thread
void CFlashFrontEnd::ActuallyShowSaveMessage(bool isShowing)
{
	if(!g_pGameCVars->g_EPD)	// removed for EPD
	{
		//CryLog("CFlashFrontEnd::ActuallyShowSaveMessage() m_bShowSaveIcon from %d to %d", m_bShowSaveIcon, isShowing);

		if(m_pFlashUI)
		{
			m_bShowSaveIcon=isShowing;
			m_pFlashUI->SetVariable("Root.SaveProgress._visible", isShowing); // is this safe to be called off of the RT ?
			m_pFlashUI->Invoke1("disableQuitButton", SFlashVarValue(isShowing));
		}
	}
}

// TCR #047 states that most save warnings should display for at least 1 or 3 seconds
// This update function ensures that this is respected
// One thing to note is that during flash rendering whilst loading into MP this function will be called from the Render thread
void CFlashFrontEnd::UpdateShowSaveMessage(float dt, bool bOnMainThread)
{
	bool actuallyShowing=m_bShowSaveIcon;
	//CryLog("CFlashFrontEnd::UpdateShowSaveMessage() bOnMainThread=%d; dt=%.2f; actuallyShowing=%d; desiredShowing=%d; desiredShowSaveIconCount=%d; timerShown=%.2f", bOnMainThread, dt, actuallyShowing, m_bDesiredShowSaveIcon, m_desiredShowSaveIconCount, m_timerShownSaveIcon);

	if (m_bDesiredShowSaveIcon)
	{
		if (!m_bShowSaveIcon)
		{
			m_timerShownSaveIcon=0.f;	// only reset timer if we're not already showing the icon

			ActuallyShowSaveMessage(true);		
			actuallyShowing=true;
		}
	}

	if (actuallyShowing)
	{
		float newTimer = m_timerShownSaveIcon + dt;

		if (newTimer > IPlatformOS::MINIMUM_SAVE_ICON_DISPLAY_TIME)	// we've been showing the icon long enough to be TCR compliant
		{
			//CryLog("CFlashFrontEnd::UpdateShowSaveMessage() spinner shown for > 3 seconds");
			if (!m_bDesiredShowSaveIcon) // we now don't want to be showing the icon anymore
			{
				//CryLog("CFlashFrontEnd::UpdateShowSaveMessage() spinner shown for > 3 seconds and no longer want to show it.. hiding");
				ActuallyShowSaveMessage(false);	
			}
		}

		m_timerShownSaveIcon = newTimer;
	}
}

//////////////////////////////////////////////////////////////////////////
void CFlashFrontEnd::KeyboardStart(EVirtualKeyboardType keyboardType, unsigned int keyboardFlags, const wchar_t *pTitle, int maxLength, const char* pParam/*=""*/)
{
	IPlatformOS *pPlatformOS = gEnv->pSystem->GetPlatformOS();
	if (pPlatformOS)
	{
		m_currentVirtualKeyboardType = keyboardType;

		bool bStartedVKeyboard = false;
		switch(keyboardType)
		{
			case eVKT_MyCrysisEmail:
				{
					m_currentVirtualKeyboardParam = pParam;
					pPlatformOS->KeyboardStart(g_pGame->GetExclusiveControllerDeviceIndex(), keyboardFlags, pTitle, L"", maxLength, this);
					bStartedVKeyboard = true;
				}
				break;
			case eVKT_MyCrysisPassword:
				{
					m_currentVirtualKeyboardParam = pParam;
					pPlatformOS->KeyboardStart(g_pGame->GetExclusiveControllerDeviceIndex(), keyboardFlags, pTitle, L"", maxLength, this);
					bStartedVKeyboard = true;
				}
				break;
			case eVKT_LoadoutRename:
				{
					if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
					{
						m_currentLoadoutName = CHUDUtils::LocalizeStringW(pEquipmentLoadout->GetCurrentHighlightPackageName());
						pPlatformOS->KeyboardStart(g_pGame->GetExclusiveControllerDeviceIndex(), keyboardFlags, pTitle, m_currentLoadoutName.c_str(), maxLength, this);
						bStartedVKeyboard = true;
					}
				}
				break;
			case eVKT_ClanTag:
				{
					CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions();
					if (pProfileOptions)	// without any of these, we are screwed
					{
						if(!pPlatformOS->IsVerifyingString())
						{
							CryFixedStringT<32> option("MP/OperativeStatus/ClanTag");
							if(pProfileOptions->IsOption(option.c_str()))
							{
								// setup text entry with clan tag
								m_clanTag = CHUDUtils::LocalizeStringW(pProfileOptions->GetOptionValue(option.c_str()).c_str()); 
							}

							CryFixedWStringT<16> badString = BAD_CLAN_TAG;
							if (badString.compare(m_clanTag.c_str())==0)
							{
								// If it's currently invalid, clear it so you can enter a valid one
								m_clanTag = L"";
							}

							m_clanTagTitle = pTitle ? wstring(pTitle) : L"";

							pPlatformOS->KeyboardStart(g_pGame->GetExclusiveControllerDeviceIndex(), keyboardFlags, m_clanTagTitle.c_str(), m_clanTag.c_str(), maxLength, this);
							bStartedVKeyboard = true;
						}
#if !defined(_RELEASE)
						else
						{
							FE_LOG("[ClanTag] Cannot start keyboard due to still verifying previous input");
						}
#endif
					}
				}
				break;
			case eVKT_RenameSquad:
				{
					CSquadManager *pSquadManager = g_pGame->GetSquadManager();
					if (pSquadManager)
					{
						const char *currentSquadName = pSquadManager->SquadNameIsDefault() ? "" : pSquadManager->GetSquadName();
						m_renameSquadCurrentName = CryStringUtils::UTF8ToWStr(currentSquadName);
						m_renameSquadTitle = pTitle ? wstring(pTitle) : L"";

						// string params must persist for the entire length of time the system keyboard is on screen. They need caching, can't be on the stack
						pPlatformOS->KeyboardStart(g_pGame->GetExclusiveControllerDeviceIndex(), keyboardFlags, m_renameSquadTitle.c_str(), m_renameSquadCurrentName.c_str(), maxLength, this);
						bStartedVKeyboard = true;
					}
				}
				break;
			default:
				{
					CRY_ASSERT_MESSAGE(0, "Unknown virtual keyboard type.");
				}
				break;
		};

		if (bStartedVKeyboard)
		{
			IActionMapManager* pActionMapManager = gEnv->pGame->GetIGameFramework()->GetIActionMapManager();
			if (pActionMapManager)
			{
				pActionMapManager->RemoveAllRefireData();
			}
		}
	}
}

void CFlashFrontEnd::SetClanTag(const wchar_t *pClanTag)
{
	wstring in(pClanTag);
	string out;

	CryStringUtils::WStrToUTF8(in, out);

	SetClanTag(out.c_str());
}

void CFlashFrontEnd::SetClanTag(const char* pClanTag)
{
	CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions();

	CryFixedStringT<32> clanTag(pClanTag);
	clanTag = clanTag.Trim();
	if(pProfileOptions)
	{
		CryFixedStringT<32> option("MP/OperativeStatus/ClanTag");
		if(pProfileOptions->IsOption(option.c_str()))
		{
			pProfileOptions->SetOptionValue(option.c_str(), clanTag.c_str());

			// set the new clantag to the textfield
			CurrentScreenCommand("update_text_field", "");

			CPlayerProgression::UpdateLocalUserData();

			pProfileOptions->SaveProfile();
		}
	}
}


void CFlashFrontEnd::KeyboardCancelled()
{
	m_currentVirtualKeyboardType = eVKT_None;
	m_currentVirtualKeyboardParam = "";
}

void CFlashFrontEnd::KeyboardFinished(const wchar_t *pInString)
{
	CRY_ASSERT(m_currentVirtualKeyboardType != eVKT_None);

	switch (m_currentVirtualKeyboardType)
	{
	case eVKT_ClanTag:
		{
			ICryLobby *pLobby = gEnv->pNetwork->GetLobby();
			if(pLobby)
			{
				ICryLobbyService *pLobbyService = pLobby->GetLobbyService(eCLS_Online);
				if(pLobbyService)
				{
					string utfString;
					CryStringUtils::WStrToUTF8(pInString, utfString);
					utfString.replace("<", "");
					utfString.replace(">", "");
					ECryLobbyError error = pLobbyService->CheckProfanity(utfString, NULL, ProfanityCheckCallback, this);
					if(error != eCLE_Success)
					{
						SetClanTag(BAD_CLAN_TAG);
					}
				}
			}
		}
		break;

	case eVKT_LoadoutRename:
		{
			if ( m_currentScreen == eFFES_equipment_select ) 
			{
				if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
				{
					wstring in(pInString);
					string out;

					CryStringUtils::WStrToUTF8(in, out);

					if (!out.empty() && out.at(0)=='@')	// Don't allow first char to be @ or Scaleform will try and localize it.
					{
						out.Format(" %s", out.c_str());
					}

					if ( pEquipmentLoadout->RenameCurrentHighlightPackage(m_pFlashUI, out.c_str()) )
					{
#if LOADOUT_USES_ONLINE_PROFILE
						pEquipmentLoadout->SaveToOnlineProfile();
#endif

						RefreshCurrentScreen();
					}
				}
			}
		}
		break;

	case eVKT_RenameSquad:
		{
			wstring in(pInString);
			string out;
			CryStringUtils::WStrToUTF8(in, out);		
			CSquadManager *pSquadManager = g_pGame->GetSquadManager();
			if (pSquadManager)
			{
				pSquadManager->SetSquadName(out.c_str());
			}
		}
		break;

	case eVKT_MyCrysisEmail:
		{
			wstring in(pInString);
			string out;
			CryStringUtils::WStrToUTF8(in, out);
			CryFixedStringT<64> actionCmd;
			actionCmd.Format("mycrysis_email_changed|%s", m_currentVirtualKeyboardParam.c_str());
			CurrentScreenCommand(actionCmd.c_str(), out.c_str());
		}
		break;

	case eVKT_MyCrysisPassword:
		{
			wstring in(pInString);
			string out;
			CryStringUtils::WStrToUTF8(in, out);
			CryFixedStringT<64> actionCmd;
			actionCmd.Format("mycrysis_password_changed|%s", m_currentVirtualKeyboardParam.c_str());
			CurrentScreenCommand(actionCmd.c_str(), out.c_str());
		}
		break;
	};
	
	m_currentVirtualKeyboardType = eVKT_None;
}

void CFlashFrontEnd::StringVerifyFinished(const wchar_t *inString, EStringVerifyResponse response)
{
	// Clan tag specific, if more textfields require it it the handling will need to change.
	
	FE_LOG("StringVerifyFinished %d", response);

	const wchar_t *pClanTag = (response == eSVR_OK) ? inString : BAD_CLAN_TAG;
	SetClanTag(pClanTag);
}

void CFlashFrontEnd::StringVerifyFailed(const wchar_t *inString)
{
	FE_LOG("StringVerifyFailed");

	// currently assumes that a failure is down to trying to cheat the system so doesn't set it,
	// i.e. removing the network cable to try and bypass verification
	// SetClanTag(BAD_CLAN_TAG);
}

#if defined(ENABLE_DEBUG_FLASH_PLAYBACK)
bool CFlashFrontEnd::PlayFlashAnim(const char* pFlashAnim)
{
	SAFE_RELEASE(m_pDbgFlashPlayer);
	if (pFlashAnim && pFlashAnim[0])
	{
		m_pDbgFlashPlayer = gEnv->pSystem->CreateFlashPlayerInstance();
		if (m_pDbgFlashPlayer && m_pDbgFlashPlayer->Load(pFlashAnim))
		{
			// TODO: SetViewport should also be called when we resize the app window to scale flash animation accordingly
			int flashWidth(m_pDbgFlashPlayer->GetWidth());
			int flashHeight(m_pDbgFlashPlayer->GetHeight());

			int screenWidth(gEnv->pRenderer->GetWidth());
			int screenHeight(gEnv->pRenderer->GetHeight());

			float scaleX((float)screenWidth / (float)flashWidth);
			float scaleY((float)screenHeight / (float)flashHeight);

			float scale(scaleY);
			if (scaleY * flashWidth > screenWidth)
				scale = scaleX;

			int w((int)(flashWidth * scale));
			int h((int)(flashHeight * scale));
			int x((screenWidth - w) / 2);
			int y((screenHeight - h) / 2);

			m_pDbgFlashPlayer->SetViewport(x, y, w, h);
			m_pDbgFlashPlayer->SetScissorRect(x, y, w, h);
			m_pDbgFlashPlayer->SetBackgroundAlpha(0);
			// flash player is now initialized, frames are rendered in PostUpdate( ... )
		}
		else
		{
			SAFE_RELEASE(m_pDbgFlashPlayer);
			return false;
		}
	}
	return true;
}
#endif // #if defined(ENABLE_DEBUG_FLASH_PLAYBACK)

//////////////////////////////////////////////////////////////////////////

/*static*/ CFlashFrontEnd::EFlashMenus CFlashFrontEnd::GetTypeByMenuName(const char* name)
{
	return KEY_BY_VALUE(name, gFrontEndMenus);
}

/*static*/ const char * CFlashFrontEnd::GetMenuNameByType(EFlashMenus menu)
{
	return VALUE_BY_KEY(menu, gFrontEndMenus);
}

//////////////////////////////////////////////////////////////////////////
void CFlashFrontEnd::DisableSquadAndGameSessions()
{
	CSquadManager *pSquadManager = g_pGame->GetSquadManager();
	if(pSquadManager)
	{
		pSquadManager->Enable(false, false);
	}
	CGameLobbyManager* pGameLobbyManager = g_pGame->GetGameLobbyManager();
	if (pGameLobbyManager)
	{
		pGameLobbyManager->LeaveGameSession(CGameLobbyManager::eLSR_Menu);
	}
}

//////////////////////////////////////////////////////////////////////////
void CFlashFrontEnd::ScheduleClearWithWarningExceptions(const THUDWarningId exceptions[], const int numExceptions)
{
	FE_LOG("ScheduleClearWithWarningExceptions");
	if ((numExceptions > 0) && exceptions)
	{
		const int  maxExceptions = ARRAY_COUNT(m_warningExceptionsForScheduledClear);
		CRY_ASSERT(maxExceptions > 0);
		CRY_ASSERT(numExceptions <= maxExceptions);
		m_numWarningExceptionsForScheduledClear = MIN(numExceptions, maxExceptions);
		memcpy(m_warningExceptionsForScheduledClear, exceptions, (m_numWarningExceptionsForScheduledClear * sizeof(m_warningExceptionsForScheduledClear[0])));
	}
	else
	{
		m_numWarningExceptionsForScheduledClear = 0;
	}

	m_schedules |= eSchedule_Clear;
}

//////////////////////////////////////////////////////////////////////////
void CFlashFrontEnd::Schedule(const EScheduledTask task)
{
	if (task & eSchedule_Clear)
	{
		ScheduleClearWithWarningExceptions(NULL, 0);
	}

	m_schedules |= task;
}

//////////////////////////////////////////////////////////////////////////
void CFlashFrontEnd::OnLocalPlayerDeath()
{
	if(IsMenuLoaded() && IsCustomizing())
	{
		Clear();
	}
}

////////////////////////////////////////////////////////////////////////
void CFlashFrontEnd::OnDisconnect()
{
	CRY_ASSERT(gEnv->bMultiplayer);

	gEnv->pConsole->ExecuteString("disconnect", false, true);
	g_pGame->GetIGameFramework()->PauseGame(false, true);
	SetLoading(false);

	if(g_pGameCVars->g_flashrenderingduringloading)
	{
		CFrontEndVideo *pVideo = GetVideo();
		if(pVideo != NULL && pVideo->IsPlaying())
		{
			pVideo->SkipVideo();
			StopFlashRenderingDuringLoading();
		}

		m_loadingMovieMapFromLevel.clear();
	}

	m_bWaitForGameStartInput = false;
	m_bSigninChangeFromVideo = false;
}

void CFlashFrontEnd::RegisterMenuListener(IMenuScreenListener* listener)
{
	stl::push_back_unique(m_menuScreenListeners, listener);
}

void CFlashFrontEnd::RemoveMenuListener(IMenuScreenListener* listener)
{
	stl::find_and_erase(m_menuScreenListeners, listener);
}
void CFlashFrontEnd::RegisterMouseWheelTracker(IMouseWheelTracker* pListener)
{
	if (pListener)
	{
		stl::push_back_unique(m_mouseWheelTrackers, pListener);
	}
}

void CFlashFrontEnd::RemoveMouseWheelTracker(IMouseWheelTracker* pListener)
{
	stl::find_and_erase(m_mouseWheelTrackers, pListener);
}

void CFlashFrontEnd::NotifyMouseWheelListeners(MouseWheelEvents event, bool bOpen)
{
	TMouseWheelTrackers::iterator it = m_mouseWheelTrackers.begin();
	TMouseWheelTrackers::iterator end = m_mouseWheelTrackers.end();
	unsigned int size =m_mouseWheelTrackers.size();
	for (; it != end; ++it)
	{
		(*it)->OnMouseWheelEvent(event, bOpen);
	}
}

void CFlashFrontEnd::NotifyMenuScreenListeners(EFlashMenus menu, EFlashFrontEndScreens screen, bool bOpened)
{
	TMenuScreenListeners::iterator it = m_menuScreenListeners.begin();
	TMenuScreenListeners::iterator end = m_menuScreenListeners.end();

	for (; it != end; ++it)
	{
		if (bOpened)
		{
			(*it)->OnMenuOpened(menu, screen);
		}
		else
		{
			(*it)->OnMenuClosed(menu, screen);
		}
	}
}



void CFlashFrontEnd::CloseInfictionMenu()
{
	if (IsCustomizing())
	{
		Clear();
	}
}



void CFlashFrontEnd::ShowCreditsFromGame()
{
	ScheduleInitialize(eFlM_IngameMenu, eFFES_credits);
}



void CFlashFrontEnd::ClearPendingChangedSettings()
{
	CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions();
	CFrontEndKeyBindings* pKeyBindings = GetKeyBindings();
	
	const bool hasPendingChanges = pProfileOptions->HasPendingOptionValues() || pKeyBindings->HasChangedActions();
	
	if (hasPendingChanges)
	{
		pKeyBindings->FlushChanges(false);

		if(IPlayerProfileManager *pProfileMgr = g_pGame->GetIGameFramework()->GetIPlayerProfileManager())
		{
			const char* userName = pProfileMgr->GetCurrentUser();
			if(userName != NULL && userName[0])
			{
				if(IPlayerProfile* pCurrentProfile = pProfileMgr->GetCurrentProfile(userName)) // Guard to make sure there's a profile available
				{
					pProfileOptions->ClearPendingOptionValuesFromConfirmation();
				}
			}
		}
	}
}

void CFlashFrontEnd::ResetLoadingBarProgress()
{
	m_fLoadTimeLastStage = 0.0f;
	m_fLoadingTime = 0.0f;
	m_fLoadingTimeFactor = 1.0f;
	m_nCurrentProgress = -1;
	m_systemGlobalState = ESYSTEM_GLOBAL_STATE_UNKNOWN;
}

void CFlashFrontEnd::OnLoadingAborted()
{
	if (!m_bFlashRenderingDuringLoad)
	{
		m_bLoadWithFlash = false;
	}
	m_schedules |= eSchedule_InitSystemResources;
}

void CFlashFrontEnd::ShowNextInitialScreen()
{
	const char *pNextScreen = "main";

	if( g_pGameCVars->g_enableInitialLoginSilent )
	{
		if( CLoginManager* pLogin = g_pGame->GetLoginManager() )
		{
			if( pLogin->GetOnlineState( g_pGame->GetExclusiveControllerDeviceIndex() ) != eOS_SignedIn && !m_performingEarlyLogin )
			{
				//we want to do an early sign in to online
				m_performingEarlyLogin = true;

				//first thing is to check if we are allowed multiplayer though
				unsigned int userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
				ECryLobbyError error = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetUserPrivileges(userIndex, NULL, CFlashFrontEnd::EarlyLoginUserPrivilegeCallback, this);
				if( error != eCLE_Success )
				{
					EndEarlyLogin();
				}		
			}
		}
	}

	if ( ! CMenuInitialGammaScreen::IsAlreadyShown() )
	{
		// Show initial gamma screen first time entering
		CMenuInitialGammaScreen::ShowInitialGammaScreen( pNextScreen );
	}
#if defined(XENON) || defined(PS3)
	else if( ! CMenuInitialOverscanBordersScreen::IsAlreadyShown() )
	{
		CMenuInitialOverscanBordersScreen::ShowInitialOverscanBordersScreen( pNextScreen );
	}
#endif
	else
	{
		Execute(eFECMD_goto, pNextScreen);
	}
}

void CFlashFrontEnd::SetBackgroundObject(const bool bShow)
{
	if (m_bBackgroundObjectLoaded != bShow)
	{
		m_bBackgroundObjectLoaded = bShow;

		if (m_pFlashUI)
		{
			SFlashVarValue pArgs[] = { bShow, gEnv->bMultiplayer && g_pGameCVars->g_frontEndEnableNewYorkFeed };
			m_pFlashUI->Invoke("setBackgroundObject", pArgs, 2);
		}
	}
}

//static
void CFlashFrontEnd::EarlyLoginUserPrivilegeCallback( CryLobbyTaskID taskID, ECryLobbyError error, uint32 privilege, void* pArg )
{
	CFlashFrontEnd* pFrontEnd = (CFlashFrontEnd*) pArg;
	if(error != eCLE_Success)
	{
		pFrontEnd->EndEarlyLogin();
	}
	else
	{
		bool endEarlyLogin = true;
		if( (privilege & ( CLPF_BlockMultiplayerSessons | CLPF_NotOnline )) == 0 )
		{
			//we are allowed online
			//check whether we have locally cached telemetry connection data or if we need to sign in to fetch it
			bool needLogin = ! g_pGame->SetTelemTokenFromProfile();
	
//silent login only possible on console where we have a platform acount which may be associated with a blaze account
#if defined(XENON) || defined(PS3)
			if( needLogin )
			{
				if( CLoginManager* pLogin = g_pGame->GetLoginManager() )
				{
					pLogin->StartLoginProcess( false, false );
					endEarlyLogin = false;
				}
			}
#endif //defined(XENON) || defined(PS3)
		}

		if( endEarlyLogin )
		{
			pFrontEnd->EndEarlyLogin();
		}
	}
}

void CFlashFrontEnd::EndEarlyLogin()
{
	m_performingEarlyLogin = false;
	g_pGameCVars->g_enableInitialLoginSilent = 0;
}

void CFlashFrontEnd::HandlePIIOptinReturn( bool accepted )
{
#if USE_BLAZE
	if( COnlineProfileManager *pOnlineProfileManager = g_pGame->GetOnlineProfileManager() )
	{
		pOnlineProfileManager->SetSetting( ONLINE_PROFILE_SETTING_PII_SEEN, "1", true );
	}

	if( accepted )
	{
		if( CDLCManager* pDLCManager = g_pGame->GetDLCManager() )
		{
			pDLCManager->SetPIIOptInEntitlement();
		}
	}

	if( CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub() )
	{
		pMPMenu->GoToCurrentLobbyServiceScreen(); // go to correct lobby service screen - play_online or play_lan
	}

	if(accepted)
	{
		g_pGame->GetWarnings()->AddWarning("PiiOptedIn", NULL);
	}
#endif
}

void CFlashFrontEnd::CheckChatRestricted(bool &bOutShowingWarning)
{
	bOutShowingWarning = false;
	if (m_bShowChatRestrictedMsg)
	{
		CGameLobbyManager* pGameLobbyManager = g_pGame->GetGameLobbyManager();
		if (pGameLobbyManager != NULL && pGameLobbyManager->IsChatRestricted())
		{
			CWarningsManager *pWM = g_pGame->GetWarnings();
			{
				pWM->AddWarning("ChatRestricted", this);
				bOutShowingWarning = true;
			}
		}
	}
}
