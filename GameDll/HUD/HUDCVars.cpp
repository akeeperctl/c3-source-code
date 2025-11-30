#include "StdAfx.h"
#include "HUDCVars.h"

#include "HUDEventDispatcher.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/MenuData.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"
#include "GameCVars.h"
#include "PlayerProgression.h"

#include "HUD/HUD_Crosshair.h"
#include "HUD/Objects/HUD_ScoreNotify.h"
#include "HUD/Objects/HUD_Hacking.h"
#include "HUD/HUD_Detector.h"
#if !defined(_RELEASE)
#include "HUD/HUDStateManager.h"
#include "HUD/HUDObjectManager.h"
#include "HUD/IHUDState.h"
#endif //!defined(_RELEASE)
#include "HUD/HUDTester.h"
#include "HUD/HUD_CustomTextDisplay.h"

#include "HUD/Objects/HUD_NetworkDebug.h"

#if ENABLE_HUD_EXTRA_DEBUG
	#include "HUD/HUDSpammer.h"
	#include "HUD/Objects/HUD_BattleLog.h"
	#include "HUD/Objects/HUD_ChatLog.h"
	#include "HUD/Objects/HUD_VoteKick.h"
#endif // ENABLE_HUD_EXTRA_DEBUG

#include <GameXmlParamReader.h>

//////////////////////////////////////////////////////////////////////////
	
#define GET_HUD_CVARS_AS_INT_ARRAY() (int*)((&__HUDCVARSSTART) + 1);
#define GET_HUD_CVARS_AS_FLOAT_ARRAY() (float*)((&__HUDCVARSSTART) + 1);

#define HUD_VAR_STRINGS(myType, myName) "" #myName "",

static const char * s_hudCvarNames[]  =
{
	HUD_CVAR_LIST_INT(HUD_VAR_STRINGS)
	HUD_CVAR_LIST_FLOAT(HUD_VAR_STRINGS)
};

#define HUD_VARIABLE_ENUMIFY(myType, myName) kHUDVar_ ## myName,

enum { HUD_CVAR_LIST_INT(HUD_VARIABLE_ENUMIFY) HUD_CVAR_LIST_FLOAT(HUD_VARIABLE_ENUMIFY) kHUDVar_numVarsTotal, kHUDVar_numIntVars = (kHUDVar_hud_deathmsgs_number + 1) };


//////////////////////////////////////////////////////////////////////////

#if ENABLE_HUD_TESTS
static HUDTester* s_hudTester;
#endif // ENABLE_HUD_TESTS

//////////////////////////////////////////////////////////////////////////

#if !defined(_RELEASE)

// Auto complete for hud_states.
struct SHUDActiveStatesAutoComplete : public IConsoleArgumentAutoComplete
{
	// Gets number of matches for the argument to auto complete.
	virtual int GetCount() const
	{
		const CHUDStateManager::TStates* pHUDStates = g_pGame->GetHUD()->GetStateManager()->GetStates();
		return pHUDStates->size();
	}
	// Gets argument value by index, nIndex must be in 0 <= nIndex < GetCount()
	virtual const char* GetValue( int nIndex ) const
	{
		const CHUDStateManager::TStates* pHUDStates = g_pGame->GetHUD()->GetStateManager()->GetStates();
		assert( nIndex < (int)pHUDStates->size() );

		CHUDStateManager::TStates::const_iterator it = pHUDStates->begin();
		const CHUDStateManager::TStates::const_iterator end = pHUDStates->end();
		for( int i=0; it!=end; ++it, ++i)
		{
			if( i==nIndex )
			{
				return it->first.c_str();
			}
		}
		return "";
	}
};

static SHUDActiveStatesAutoComplete s_activeStatesAutoComplete;


// Auto complete for hud_states.
struct SHUDHUDObjectsAutoComplete : public IConsoleArgumentAutoComplete
{
	// Gets number of matches for the argument to auto complete.
	virtual int GetCount() const
	{
		const CHUDObjectManager::THUDObjectNameMap* pHUDObjectNames = g_pGame->GetHUD()->GetObjectManager()->GetNameMap();
		return pHUDObjectNames->size();
	}
	// Gets argument value by index, nIndex must be in 0 <= nIndex < GetCount()
	virtual const char* GetValue( int nIndex ) const
	{
		const CHUDObjectManager::THUDObjectNameMap* pHUDObjectNames = g_pGame->GetHUD()->GetObjectManager()->GetNameMap();
		assert( nIndex < (int)pHUDObjectNames->size() );

		CHUDObjectManager::THUDObjectNameMap::const_iterator it = pHUDObjectNames->begin();
		const CHUDObjectManager::THUDObjectNameMap::const_iterator end = pHUDObjectNames->end();
		for( int i=0; it!=end; ++it, ++i)
		{
			if( i==nIndex )
			{
				return it->first.c_str();
			}
		}
		return "";
	}
};

static SHUDHUDObjectsAutoComplete s_hudObjectsAutoComplete;

// Chat log
class CHUDDebug_ChatlogTest : public IGameFrameworkListener
{
public :

	CHUDDebug_ChatlogTest()
		: m_timer(0.0f)
	{
		assert(s_instance==NULL);
		g_pGame->GetIGameFramework()->RegisterListener(this,"HUDChatDebug", FRAMEWORKLISTENERPRIORITY_GAME);
		s_instance = this;
	}

	~CHUDDebug_ChatlogTest()
	{
		assert(s_instance!=NULL);
		g_pGame->GetIGameFramework()->UnregisterListener(this);
		s_instance = NULL;
	}

	static void CmdDebugChat( IConsoleCmdArgs *pArgs )
	{
		ToggleOnOff();
	}

	static void ToggleOnOff()
	{
		if(s_instance)
		{
			StopSendingDebugChatMessages();
		}
		else
		{
			StartSendingDebugChatMessages();
		}
	}

	static void StartSendingDebugChatMessages()
	{
		s_instance = new CHUDDebug_ChatlogTest;
	}

	static void StopSendingDebugChatMessages()
	{
		delete s_instance;
	}

	void SendDebugMessage()
	{
		static int count =0; count++;
		const EntityId localActorId = g_pGame->GetIGameFramework()->GetClientActorId();
		const int teamid = count%2;
		string message("");
		message.Format("Message #%d", count);
		SHUDEventWrapper::OnChatMessage( localActorId, teamid, message.c_str());
	}

	// IGameFrameworkListener
	virtual void OnPostUpdate(float fDeltaTime)
	{
		float newTime = m_timer - fDeltaTime;
		if( newTime<= 0.0f )
		{
			SendDebugMessage();
			newTime = 0.7f; // every X seconds
		}
		m_timer = newTime;
	}
	virtual void OnSaveGame(ISaveGame* pSaveGame) {}
	virtual void OnLoadGame(ILoadGame* pLoadGame) {}
	virtual void OnLevelEnd(const char* nextLevel) {}
	virtual void OnActionEvent(const SActionEvent& event) {}
	virtual void OnPreRender() {}
	//~IGameFrameworkListener

	static CHUDDebug_ChatlogTest* s_instance;
	float m_timer;
};

CHUDDebug_ChatlogTest* CHUDDebug_ChatlogTest::s_instance = NULL;

#endif // !defined(_RELEASE)

//////////////////////////////////////////////////////////////////////////
#if !defined(_RELEASE)

// Auto complete for menu screens.
struct SMenuScreensAutoComplete : public IConsoleArgumentAutoComplete
{
	// Gets number of matches for the argument to auto complete.
	virtual int GetCount() const
	{
		const CMenuData *pMenuData = g_pGame->GetFlashMenu()->GetMenuData();
		return pMenuData->NumScreens();
	}
	// Gets argument value by index, nIndex must be in 0 <= nIndex < GetCount()
	virtual const char* GetValue( int nIndex ) const
	{
		const CMenuData *pMenuData = g_pGame->GetFlashMenu()->GetMenuData();
		assert( nIndex < (int)pMenuData->NumScreens() );

		if (CMenuScreen *pScreen = pMenuData->GetScreen(nIndex))
		{
			return pScreen->GetName();
		}

		return "";
	}
};

static SMenuScreensAutoComplete s_menuScreensAutoComplete;



// Auto complete for menu screens.
struct SAddWarningAutoComplete : public IConsoleArgumentAutoComplete
{
	// Gets number of matches for the argument to auto complete.
	virtual int GetCount() const
	{
		if (CWarningsManager *pWarnings = g_pGame->GetWarnings())
		{
			return pWarnings->Debug_GetNumWarnings();
		}
		return 0;
	}
	// Gets argument value by index, nIndex must be in 0 <= nIndex < GetCount()
	virtual const char* GetValue( int nIndex ) const
	{
		const CWarningsManager *pWarnings = g_pGame->GetWarnings();
		assert( nIndex < pWarnings->Debug_GetNumWarnings() );

		if (pWarnings)
		{
			return pWarnings->Debug_GetWarningFromIndex(nIndex);
		}

		return "";
	}
};

static SAddWarningAutoComplete s_menuAddWarningAutoComplete;

#endif

//////////////////////////////////////////////////////////////////////////

void CmdTestHud(IConsoleCmdArgs *pArgs);
void CmdTestHudDone(IConsoleCmdArgs *pArgs);

//////////////////////////////////////////////////////////////////////////

CHUDCVars::CHUDCVars()
{
	int * pHUDCvars = GET_HUD_CVARS_AS_INT_ARRAY();
	memset(pHUDCvars, 0, sizeof(int) * kHUDVar_numVarsTotal);

	RegisterConsoleCommandsAndVars();
}



CHUDCVars::~CHUDCVars()
{
	UnregisterConsoleCommandsAndVars();
}

namespace {

	template<typename T>
	void ReadFromXML( const char *sMyName, string &stmp, bool &notDoneYet, T &myType, const XmlNodeRef sectionChild, const char *filename, const char * cvarName, const char *helpText )
	{
		if (0 == stricmp(sMyName, cvarName))
		{
			if (sectionChild->getAttr("default", myType) == false)   /*set the value*/
			{
				stmp.Format("HUDCvars file '%s' contains a '%s' cvar which doesn't specify a value!", filename, sMyName);
				HUDWarning( stmp.c_str() );
			}
			else
			{ /* register the cvar */
				REGISTER_CVAR2(sMyName, &myType, myType, VF_NULL, helpText);
			}
			notDoneYet = false;
		}               
	}
}

#define READ_FROM_XML(myType, myName)                                                                                 \
	ReadFromXML<myType>( # myName, stmp, notDoneYet, myName, sectionChild, filename, cvarName, helpText );

void CHUDCVars::ReadCvarData( void )
{
	const char* filename = "Scripts/HUD/HUDCVars.xml";
	XmlNodeRef xmlData = GetISystem()->LoadXmlFromFile(filename);
	if( xmlData )
	{
		CGameXmlParamReader xmlReader(xmlData);

		const int childCount = xmlReader.GetUnfilteredChildCount();
		for (int iChild = 0; iChild < childCount; ++iChild)
		{
			const XmlNodeRef sectionChild = xmlReader.GetFilteredChildAt(iChild);

			const char * tagName = sectionChild ? sectionChild->getTag() : "";
			if( 0 != stricmp("cvar", tagName) )
			{
				HUDWarning( "HUD: Unexpected tag '%s' in %s!", tagName, filename );
				continue;
			}

			const char *platforms = sectionChild->getAttr("platform");
			if((platforms != NULL) && (platforms[0]))
			{
				bool bResult = false;
#if defined(XENON)
				bResult = (strstr(platforms, "xbox")!=0);
#elif defined(PS3)
				bResult = (strstr(platforms, "ps3")!=0);
#else
				bResult = (strstr(platforms, "pc")!=0);
#endif
				if (!bResult)
				{
					continue;
				}
			}

			const char * cvarName = sectionChild->getAttr("name");
			const char * helpText = sectionChild->getAttr("description");
			bool notDoneYet = true;

			string stmp("");

			int * pIntCvars = GET_HUD_CVARS_AS_INT_ARRAY();
			for(int i = 0; i < kHUDVar_numIntVars && notDoneYet; i++)
			{
				ReadFromXML<int>( s_hudCvarNames[i], stmp, notDoneYet, pIntCvars[i], sectionChild, filename, cvarName, helpText );
			}

			float * pFloatCvars = GET_HUD_CVARS_AS_FLOAT_ARRAY();
			for(int i = kHUDVar_numIntVars; i < kHUDVar_numVarsTotal && notDoneYet; i++)
			{
				ReadFromXML<float>( s_hudCvarNames[i], stmp, notDoneYet, pFloatCvars[i], sectionChild, filename, cvarName, helpText );
			}

			if( notDoneYet )
			{
				HUDWarning( "Unexpected cvar '%s' found in %s", cvarName, filename );
			}
		}
	}
	else
	{
		HUDWarning( "HUD: %s not found!!", filename );
	}
}

void CHUDCVars::RegisterCallBacks( void )
{
	IConsole* pConsole = gEnv->pConsole;

	// HUD Hiding
	ICVar* pHUDHideCVar = pConsole->GetCVar( "hud_hide" );
	if(pHUDHideCVar)
	{
		pHUDHideCVar->SetOnChangeCallback(CmdOnHideHUD);
	}

#if !defined(_RELEASE)
	// Cross hair callbacks
	ICVar* pHUDCrosshairCVar = pConsole->GetCVar( "hud_Crosshair" );
	if(pHUDCrosshairCVar)
	{
		pHUDCrosshairCVar->SetOnChangeCallback(CmdOnCrosshairSelected);
	}

	// Threat indicator callbacks
	ICVar* pCVar = pConsole->GetCVar( "hud_threat_useRotationFromPlayer" );
	if(pCVar)
	{
		pCVar->SetOnChangeCallback(CmdOnChangeThreatType_UseRotationFromPlayer);
	}

	// continuing threat indicator callbacks
	pCVar = pConsole->GetCVar( "hud_threat_useScaledThreatLocation" );
	if(pCVar)
	{
		pCVar->SetOnChangeCallback(CmdOnChangeThreatType_UseScaledThreatLocation);
	}
#endif //!defined(_RELEASE)

#if ENABLE_HUD_EXTRA_DEBUG
	// HUD PosteEffects
	ICVar* pHUDPpostEffects = pConsole->GetCVar( "hud_posteffects_enable" );
	if(pHUDPpostEffects)
	{
		pHUDPpostEffects->SetOnChangeCallback(CmdUpdatePostEffectFlag); // register on hud reload when post effects flag is changed.
	}
#endif

}

void CHUDCVars::RegisterCMDS( void )
{
	if (IConsole* pConsole = gEnv->pConsole)
	{
#if !defined(_RELEASE)
		// HUD Loading
		REGISTER_COMMAND("hud_reload", CmdReloadHUD, VF_CHEAT, "Reload HUD");
		REGISTER_COMMAND("hud_reloadHacking", CHUD_Hacking::ReloadXML, VF_CHEAT, "Reload Hacking animations xml.");

		REGISTER_COMMAND("hud_leavingBattleAreaToggle", CmdToggleBattleAreaState, VF_CHEAT, "Force display/non-display of battle area notification.");

		// HUD State and Object Management
		REGISTER_COMMAND("hud_setActiveState", CmdActivateState, VF_CHEAT, "Sets the active HUD state");
		hud_debugDrawAssets_search = REGISTER_STRING("hud_debugDrawAssets_search","",0,"A string on which to match assets names for debug drawing");
		pConsole->RegisterAutoComplete("hud_setActiveState", &s_activeStatesAutoComplete);

		REGISTER_COMMAND("hud_createStateWithSingleObject", CmdCreateStateWithSingleObject, VF_CHEAT, "Creates and sets the current state to a state with only the named HUDObject.");
		pConsole->RegisterAutoComplete("hud_createStateWithSingleObject", &s_hudObjectsAutoComplete);

		REGISTER_COMMAND("hud_cmdClearDebugState", CmdClearDebugState, VF_CHEAT, "Clears any debug state set by hud_createStateWithSingleObject.");

		// Custom text messages
		REGISTER_COMMAND("hud_customtextmsg", CmdHUDCustomTextMsg, VF_CHEAT, "Sends a custom text msg to the hud custom text display");

		// Interactive msgs
		REGISTER_COMMAND("hud_setinteractionmsg", CmdHUDSetInteractionMsg, VF_CHEAT, "Sends a interaction msg to the hud interactive. Takes msg, EHUDInteractionMsgType, duration as parameters");
		REGISTER_COMMAND("hud_clearinteractionmsg", CmdHUDClearInteractionMsg, VF_CHEAT, "Clears a interaction msg on the hud interactive. Takes EHUDInteractionMsgType as parameter");

#if ENABLE_HUD_EXTRA_DEBUG
		REGISTER_COMMAND("hud_throttle", CHUDSpammer::CmdThrottleHUD, VF_CHEAT, "Force HUD to continual update many elements." );

		// Battle Log
		REGISTER_COMMAND("hud_battlelog_test", CHUD_BattleLog::CmdTestBattleLog, 0, "Add a test message to the battle log, 0: All example messages, 1: Join/Leave, 2: Promotion, ... 9: Old version using actors");

		// Chat Log
		REGISTER_COMMAND("hud_chatlog_test", CHUD_ChatLog::CmdTestChatLog, 0, "Add a test messages to the chat log, 0: Example messages, 1: Max length message");

		// Vote Kick
		REGISTER_COMMAND("hud_votekick_start", CHUD_VoteKick::CmdVoteKickStart, 0, "Starts a dummy vote kick.");
		REGISTER_COMMAND("hud_votekick_vote", CHUD_VoteKick::CmdVoteKickVote, 0, "Simulates a vote kick vote. Use 1 for, 0 against.");
		REGISTER_COMMAND("hud_votekick_end", CHUD_VoteKick::CmdVoteKickEnd, 0, "Ends a dummy vote kick. Use 1 for success, 0 for failed.");

		// Network debug
		REGISTER_COMMAND("hud_network_debug_enable", CHUD_NetworkDebug::CmdEnableNetworkDebug, 0, "Shows network debug info.");
		REGISTER_COMMAND("hud_network_debug_disable", CHUD_NetworkDebug::CmdDisableNetworkDebug, 0, "Hides network debug info.");

		// Messages
		REGISTER_COMMAND("hud_fakeXP", CHUDSpammer::CMDTriggerXP, VF_CHEAT, "Send fake XP messages to the HUD" );
		REGISTER_COMMAND("hud_fakePerks", CHUDSpammer::CMDTriggerPerks, VF_CHEAT, "Send fake perks to the HUD. Takes a parameter 1,2,3 to choose the sets of perks to send" );
		REGISTER_COMMAND("hud_fakeScores", CHUD_ScoreNotify::CMDTriggerScore, VF_CHEAT, "Send fake score messages to the HUD" );
		REGISTER_COMMAND("hud_fakeRankMessages", CHUD_ScoreNotify::CMDTriggerRankMessages, VF_CHEAT, "Send fake rank messages to the HUD" );
		REGISTER_COMMAND("hud_fakeGameStateNotify", CHUDSpammer::CMDTriggerGameStateNotify, VF_CHEAT, "Send a fake Game state notify message to the HUD" );
		REGISTER_COMMAND("hud_scores_showX", CHUD_ScoreNotify::CMDShowSpecificPopup, VF_CHEAT, "Shows a specific Score asset, 1-9 inclusive." );

		// SP HUD throttle
		REGISTER_COMMAND("hud_fakeradardata", CHUDSpammer::CmdFakeRadarData, VF_CHEAT, "Enable/disable fake radar data" );
		REGISTER_COMMAND("hud_fakeobjectives", CHUDSpammer::CmdFakeObjectives, VF_CHEAT, "Enable/disable fake objective" );
		REGISTER_COMMAND("hud_faketransmission", CHUDSpammer::CmdFakeTransmission, VF_CHEAT, "Shows fake transmission" );
		REGISTER_COMMAND("hud_fakeweaponinfo", CHUDSpammer::CmdFakeWeaponInfo, VF_CHEAT, "Enable/disable fake weapon info" );
		REGISTER_COMMAND("hud_fakelowenergy", CHUDSpammer::CmdFakeLowEnergy, VF_CHEAT, "Shows a fake low energy message" );

		// Crosshair
		REGISTER_COMMAND("hud_crosshair_triggerCantFire", CHUD_Crosshair::CmdTestCantShoot, VF_CHEAT, "Triggers `can't fire` feed back" );

		REGISTER_COMMAND("hud_threats_setLookAtThreat", CHUD_Detector::CmdSetLookAtAsThreat, VF_CHEAT, "Sets the entity that the player is looking at as the threat entity!" );

		menu_testdata_string = REGISTER_STRING("menu_testdata_string","",0,"String used by various menu debug, usually in conjunction with menu_useTestData");
#endif

		REGISTER_COMMAND("hud_forceDrawAllAssets", CmdForceDrawAll, VF_CHEAT, "Forces all HUDObjects in the active state to render (if listed in teh func)." );

		// Menus
		REGISTER_COMMAND("reloadFrontEnd",CmdReloadUI,VF_CHEAT,"Reload FrontEnd User Interface.");
		REGISTER_COMMAND("menu_refreshPage",CmdFrontEndRefreshPage,VF_CHEAT,"Refresh the current page.");
		REGISTER_COMMAND("menu_cmd",CmdFrontEndCommand,VF_CHEAT,"Do a frontend menu command.");
		REGISTER_COMMAND("menu_list_loading_hints", CmdListLoadingHints, VF_CHEAT, "List all the available loading hints loaded");
		REGISTER_COMMAND("menu_newDisplayFlagsSet", CmdFrontEndNewDisplayFlags, VF_CHEAT, "Spoof display of new items available icon. Enter a flag value e.g. dogtag token is 512.");
		REGISTER_COMMAND("menu_hostMigration", CmdFrontEndHostMigration, VF_CHEAT, "Spoof a host migration. Param 1 to start, 0 to end.");
		REGISTER_COMMAND("menu_addWarning",CmdFrontEndAddWarning,VF_CHEAT,"Displays the warning dialog of the name provided. The returns of the warning will not be handled.");

		pConsole->RegisterAutoComplete("menu_gotoPage", &s_menuScreensAutoComplete);
		pConsole->RegisterAutoComplete("menu_addWarning", &s_menuAddWarningAutoComplete);

		REGISTER_COMMAND("hud_chatlog_spam", CHUDDebug_ChatlogTest::CmdDebugChat, VF_CHEAT,"Toggles chat messages to be sent continualy.");

		// HUD Testing 
#if ENABLE_HUD_TESTS
		REGISTER_COMMAND("hud_test",CmdTestHud,VF_CHEAT,"Runs TRC checks on the HUD.");
		REGISTER_COMMAND("hud_testDone",CmdTestHudDone,VF_CHEAT,"Stops the test.");
#endif // ENABLE_HUD_TESTS
#endif // !RELEASE

		REGISTER_COMMAND("menu_gotoPage",CmdFrontEndSwitchPage,VF_CHEAT,"Goes the to page with the name provided.");

		// rank text colour in tganmes
		hud_colour_enemy = REGISTER_STRING("hud_colour_enemy","AC0000",0,"An enemy specific hex code colour string. Used in tagnames, battlelog etc.");
		hud_colour_friend = REGISTER_STRING("hud_colour_friend","9AD5B7",0,"A friend specific hex code colour string. Used in tagnames, battlelog etc..");
		hud_colour_squaddie = REGISTER_STRING("hud_colour_squaddie","00CCFF",0,"A friend on local player's sqaud specific hex code colour string. Used in tagnames, battlelog etc.");
		hud_colour_localclient = REGISTER_STRING("hud_colour_localclient","FFC800",0,"A local player specific hex code colour string. Used in tagnames, battlelog etc..");

#if !defined(_RELEASE)
		hud_loadingmsgs_overridemsg_sp = REGISTER_STRING("hud_loadingmsgs_overridemsg_sp","",0,"Used to force hint to a specific msg");
		hud_loadingmsgs_overridemsg_mp = REGISTER_STRING("hud_loadingmsgs_overridemsg_mp","",0,"Used to force hint to a specific msg");
		hud_deathmsgs_overridemsg_sp = REGISTER_STRING("hud_deathmsgs_overridemsg_sp","",0,"Used to force hint to a specific msg");
		hud_nyfeed_overridemsg = REGISTER_STRING("hud_nyfeed_overridemsg","",0,"Used to force nyfeed to a specific msg");
		hud_nyfeed_overridemsg_type = REGISTER_INT("hud_nyfeed_overridemsg_type",0,0,"Used to force nyfeed to a specific type - broadcast / accomplishment / promotion");
#endif
	}
}

void CHUDCVars::RegisterConsoleCommandsAndVars()
{

	ReadCvarData();
	RegisterCallBacks();
	RegisterCMDS();
}



void CHUDCVars::UnregisterConsoleCommandsAndVars()
{
	IConsole* pConsole = gEnv->pConsole;
	
	// Unregister all console variables
	for(int i = 0; i < kHUDVar_numVarsTotal; i++)
	{
		pConsole->UnregisterVariable( s_hudCvarNames[i], true );
	}

	// String console vars
	pConsole->UnregisterVariable( "hud_debugDrawAssets_search", true );
	pConsole->UnregisterVariable( "hud_colour_enemy", true );
	pConsole->UnregisterVariable( "hud_colour_friend", true );
	pConsole->UnregisterVariable( "hud_colour_squaddie", true );
	pConsole->UnregisterVariable( "hud_colour_localclient", true );

#if !defined(_RELEASE)
	pConsole->UnregisterVariable( "hud_loadingmsgs_overridemsg_sp", true );
	pConsole->UnregisterVariable( "hud_loadingmsgs_overridemsg_mp", true );
	pConsole->UnregisterVariable( "hud_deathmsgs_overridemsg_sp", true );
	pConsole->UnregisterVariable( "hud_nyfeed_overridemsg", true );
	pConsole->UnregisterVariable( "hud_nyfeed_overridemsg_type", true );
#endif

	// CONSOLE COMMANDS :

	// HUD Loading
	pConsole->RemoveCommand("hud_reload");

#if ENABLE_HUD_EXTRA_DEBUG
	pConsole->RemoveCommand("hud_leavingBattleAreaToggle");
#endif

	// HUD State and Object Management
	pConsole->RemoveCommand("hud_setActiveState");

	// Battle Log
	pConsole->RemoveCommand("hud_battlelog_test");

	// HUD Testing 
#if ENABLE_HUD_TESTS
	pConsole->RemoveCommand("hud_test");
#endif // ENABLE_HUD_TESTS
#if ENABLE_HUD_EXTRA_DEBUG
	pConsole->RemoveCommand("hud_forceDrawAllAssets");
#endif // ENABLE_HUD_EXTRA_DEBUG

	// Misc
#if ENABLE_HUD_EXTRA_DEBUG
	pConsole->RemoveCommand("hud_fakeScores");
	pConsole->RemoveCommand("hud_fakeXP");
#endif // ENABLE_HUD_EXTRA_DEBUG

#if !defined(_RELEASE)
	// Menus
	pConsole->RemoveCommand("reloadFrontEnd");
	pConsole->RemoveCommand("menu_gotoPage");
#endif
}

/*static*/ void CHUDCVars::CmdOnHideHUD(ICVar* pCVar)
{
	g_pGame->GetHUD()->UpdateHudShowing();
}

#if !defined(_RELEASE)
/*static*/ void CHUDCVars::CmdReloadHUD(IConsoleCmdArgs *pArgs)
{
	if( g_pGame )
	{
		CHUD* pHud = g_pGame->GetHUD();
		CDebugAllowFileAccess allowFileAccess;

		CHUDStateManager* pStateManager = pHud->GetStateManager();
		IHUDState* pActiveState = pStateManager->GetActiveState();
		const CHUDStateManager::TStates* pStates = pStateManager->GetStates();
		CHUDStateManager::TStates::const_iterator state = pStates->begin();
		CHUDStateManager::TStates::const_iterator end = pStates->end();
		CHUDStateManager::TStateName curStateName("");
		bool validPreviousState = false;
		for(; state!=end; ++state )
		{
			IHUDState* pCurState = state->second;
			if(pActiveState == pCurState)
			{
				curStateName = state->first;
				validPreviousState = true;
			}
		}

		pHud->Reload();

		IActor* pPlayer = g_pGame->GetIGameFramework()->GetClientActor();
		if (pPlayer)
		{
			SHUDEvent initPlayerHudEvent;
			initPlayerHudEvent.eventType = eHUDEvent_OnInitLocalPlayer;
			initPlayerHudEvent.AddData(static_cast<int>(g_pGame->GetIGameFramework()->GetClientActorId()));
			CHUDEventDispatcher::CallEvent(initPlayerHudEvent);
		}

		SHUDEvent rescanActorsHudEvent;
		rescanActorsHudEvent.eventType = eHUDEvent_RescanActors;
		CHUDEventDispatcher::CallEvent(rescanActorsHudEvent);

		SHUDEvent onSpawnHudEvent;
		onSpawnHudEvent.eventType = eHUDEvent_OnSpawn;
		CHUDEventDispatcher::CallEvent(onSpawnHudEvent);

		if( validPreviousState )
		{
			pHud->ActivateState( curStateName.c_str() );
		}
		else
		{
			pHud->ActivateDefaultState();
		}
	}
}

/*static*/ void CHUDCVars::CmdUpdatePostEffectFlag( ICVar* pCVar )
{
	CmdReloadHUD(NULL);
}

/*static*/ void CHUDCVars::CmdActivateState(IConsoleCmdArgs *pArgs)
{
	if( pArgs->GetArgCount()>1 && g_pGame )
	{
		g_pGame->GetHUD()->ActivateState(pArgs->GetArg(1));
	}
}

/*static*/ void CHUDCVars::CmdCreateStateWithSingleObject(IConsoleCmdArgs *pArgs)
{
	if( pArgs->GetArgCount()>1 && g_pGame )
	{
		CHUD* pHud = g_pGame->GetHUD();
		if(pHud)
		{
			CHUDStateManager* pSm = pHud->GetStateManager();
			if(pSm)
			{
#if ENABLE_HUD_EXTRA_DEBUG
				const char* nameToUse = pArgs->GetArg(1);
				pSm->SetStateWithSingleObject(nameToUse);
#else // 
				CryLogAlways("hud_createStateWithSingleObject is not enabled in this build");
#endif // ENABLE_HUD_EXTRA_DEBUG
			}
		}
	}
	else
	{
		CryLogAlways("hud_createStateWithSingleObject failed with only %d args. Please pass the name of an hud object instance", pArgs->GetArgCount());
	}
}

/*static*/ void CHUDCVars::CmdClearDebugState(IConsoleCmdArgs *pArgs)
{
	CHUD* pHud = g_pGame->GetHUD();
	if(pHud)
	{
		CHUDStateManager* pSm = pHud->GetStateManager();
		if(pSm)
		{
#if ENABLE_HUD_EXTRA_DEBUG
			pSm->ClearDebugState();
#else // 
			CryLogAlways("hud_cmdClearDebugState is not enabled in this build");
#endif // ENABLE_HUD_EXTRA_DEBUG
		}
	}
}

/*static*/ void CHUDCVars::CmdOnCrosshairSelected(ICVar* pCVar)
{
	CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_OnCrosshairVisibilityChanged));
}

/*static*/ void CHUDCVars::CmdReloadUI(IConsoleCmdArgs *pArgs)
{
	if (g_pGame->GetFlashMenu() && g_pGame->GetFlashMenu()->IsMenuLoaded())
	{
		g_pGame->GetFlashMenu()->Initialize();
	}
}

/*static*/ void CHUDCVars::CmdFrontEndRefreshPage(IConsoleCmdArgs *pArgs)
{
	if (g_pGame->GetFlashMenu())
	{
		g_pGame->GetFlashMenu()->RefreshCurrentScreen();
	}
}


/*static*/ void CHUDCVars::CmdFrontEndCommand(IConsoleCmdArgs *pArgs)
{
	if (g_pGame->GetFlashMenu())
	{
		int argCount = pArgs->GetArgCount();
		if (argCount>1)
		{
			g_pGame->GetFlashMenu()->CFlashFrontEnd::HandleFSCommand(pArgs->GetArg(1), (argCount>2) ? pArgs->GetArg(2) : "");
		}
		else
		{
			CryLogAlways("CmdFrontEndCommand not enough params");
		}
	}
}

/*static*/ void CHUDCVars::CmdFrontEndNewDisplayFlags(IConsoleCmdArgs *pArgs)
{
	if (CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance())
	{
		int argCount = pArgs->GetArgCount();
		if (argCount>1)
		{
			pPlayerProgression->RemoveUINewDisplayFlags(FLASHMENUBUTTON_NEW_DISPLAY_FLAGS_ALL);
			pPlayerProgression->AddUINewDisplayFlags(atoi(pArgs->GetArg(1)));
		}
		else
		{
			CryLogAlways("CmdFrontEndNewDisplayFlags not enough params");
		}
	}
}

/*static*/ void CHUDCVars::CmdFrontEndHostMigration(IConsoleCmdArgs *pArgs)
{
	if (CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub())
	{
		int argCount = pArgs->GetArgCount();
		if (argCount>1)
		{
			int onOff = atoi(pArgs->GetArg(1));
			
			CryLogAlways("CmdFrontEndHostMigration end migration.");
			pMPMenu->DoMigration_Debug(onOff!=0);
		}
		else
		{
			CryLogAlways("CmdFrontEndHostMigration no params, use 1 to start, 0 to end.");
		}
	}
}

/*static*/ void CHUDCVars::CmdFrontEndAddWarning(IConsoleCmdArgs *pArgs)
{
	int argCount = pArgs->GetArgCount();
	if (argCount>1)
	{
		g_pGame->GetWarnings()->AddWarning(pArgs->GetArg(1), NULL);
	}
	else
	{
		CryLogAlways("CmdFrontEndAddWarning no params, please provide a warning name.");
	}
}

/*static*/ void CHUDCVars::CmdHUDCustomTextMsg(IConsoleCmdArgs *pArgs)
{
	int argCount = pArgs->GetArgCount();
	if (argCount > 1)
	{
		const char* msg = pArgs->GetArg(1);
		const char* substituteMsg = "";
		const float displayDuration = 1.0f;
		const float fadeInTime = CUSTOMTEXTDISPLAY_FADEINTIME;
		const float fadeOutTime = CUSTOMTEXTDISPLAY_FADEOUTTIME;
		const float typeTime = CUSTOMTEXTDISPLAY_TYPETIME;

		SHUDEvent customTextSetEvent(eHUDEvent_OnCustomTextSet);
		customTextSetEvent.AddData(SHUDEventData(true));
		customTextSetEvent.AddData(SHUDEventData(msg));
		customTextSetEvent.AddData(SHUDEventData(substituteMsg));
		customTextSetEvent.AddData(SHUDEventData(displayDuration));
		customTextSetEvent.AddData(SHUDEventData(fadeInTime));
		customTextSetEvent.AddData(SHUDEventData(fadeOutTime));
		customTextSetEvent.AddData(SHUDEventData(typeTime));

		CHUDEventDispatcher::CallEvent(customTextSetEvent);
	}
	else
	{
		CryLogAlways("CmdHUDCustomTextMsg has invalid params, need to pass in the msg");
	}
}

/*static*/ void CHUDCVars::CmdHUDSetInteractionMsg(IConsoleCmdArgs *pArgs)
{
	const int argCount = pArgs->GetArgCount();
	if (argCount > 2)
	{
		const char* msg = pArgs->GetArg(1);
		EHUDInteractionMsgType interactionType = static_cast<EHUDInteractionMsgType>(atoi(pArgs->GetArg(2)));
		float duration = -1.0f;
		if (argCount > 3)
		{
			duration = static_cast<float>(atof(pArgs->GetArg(3)));
		}

		SHUDEventWrapper::SetInteractionMsg(interactionType, msg, duration, false, "", "");
	}
	else
	{
		CryLogAlways("CmdHUDSetInteractionMsg has invalid params, need to pass in the msg and interaction type");
	}
}

/*static*/ void CHUDCVars::CmdHUDClearInteractionMsg(IConsoleCmdArgs *pArgs)
{
	const int argCount = pArgs->GetArgCount();
	if (argCount > 1)
	{
		EHUDInteractionMsgType interactionType = static_cast<EHUDInteractionMsgType>(atoi(pArgs->GetArg(1)));
		SHUDEventWrapper::ClearInteractionMsg(interactionType);
	}
	else
	{
		CryLogAlways("CmdHUDClearInteractionMsg has invalid params, need to pass in the interaction type");
	}
}

/*static*/ void CHUDCVars::CmdListLoadingHints(IConsoleCmdArgs *pArgs)
{
	CMPMenuHub *menuHub = CMPMenuHub::GetMPMenuHub();
	if (menuHub)
	{
		CMPLoadingHints *loadingHints = menuHub->GetLoadingHints();
		loadingHints->Debug();
	}
}

/*static*/ void CHUDCVars::CmdToggleBattleAreaState(IConsoleCmdArgs* pArgs)
{
	static bool on = false;
	if( on )
	{
		CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_ReturningToBattleArea));
	}
	else
	{
		CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_LeavingBattleArea));
	}
	on = !on;
}

/*static*/ void CHUDCVars::CmdForceDrawAll( IConsoleCmdArgs *pArgs )
{
	gEnv->pConsole->ExecuteString( "hud_forceShowVehicleHUD 1" );
	gEnv->pConsole->ExecuteString( "hud_forceInteractive 1" );
	gEnv->pConsole->ExecuteString( "hud_forceLowAmmoOn 1" );
}


/*static*/ void CHUDCVars::CmdOnChangeThreatType_UseRotationFromPlayer(ICVar* pCVar)
{	
	if(CHUD* pHud = g_pGame->GetHUD() )
	{
		const bool use = (pCVar->GetIVal()!=0);	
		CHUDCVars* pCvars = pHud->GetCVars();
		pCvars->hud_threat_useScaledThreatLocation = !use;
		CryLogAlways( "HUD: Turning %s hud_threat_useScaledThreatLocation with change to hud_threat_useRotationFromPlayer", use?"off":"on");
	}
}

/*static*/ void CHUDCVars::CmdOnChangeThreatType_UseScaledThreatLocation(ICVar* pCVar)
{	
	if(CHUD* pHud = g_pGame->GetHUD() )
	{
		const bool use = (pCVar->GetIVal()!=0);	
		CHUDCVars* pCvars = pHud->GetCVars();
		pCvars->hud_threat_useRotationFromPlayer = !use;
		CryLogAlways( "HUD: Turning %s hud_threat_useRotationFromPlayer with change to hud_threat_useScaledThreatLocation", use?"off":"on");
	}
}
#endif //!defined(_RELEASE)

/*static*/ void CHUDCVars::CmdFrontEndSwitchPage(IConsoleCmdArgs *pArgs)
{
	if (pArgs->GetArgCount()>1 && g_pGame->GetFlashMenu())
	{
		g_pGame->GetFlashMenu()->Execute(CFlashFrontEnd::eFECMD_goto, pArgs->GetArg(1));
	}
}

//////////////////////////////////////////////////////////////////////////
// HUD TESTS

#if ENABLE_HUD_TESTS
void CmdTestHud(IConsoleCmdArgs *pArgs)
{
	if( pArgs->GetArgCount() != 2 )
	{
		CryLogAlways("hud_test accepts a file path as it's parameter.");
		return;
	}

	if(!s_hudTester)
	{
		s_hudTester = new HUDTester(g_pGame->GetHUD()->GetStateManager(), g_pGame->GetHUD()->GetObjectManager());
	}

	s_hudTester->Start(pArgs->GetArg(1));
}

void CmdTestHudDone(IConsoleCmdArgs *pArgs)
{
	assert(s_hudTester);
	SAFE_DELETE(s_hudTester);
	assert(!s_hudTester);
}
#endif // ENABLE_HUD_TESTS


//////////////////////////////////////////////////////////////////////////
