#include "StdAfx.h"

#include "ICrySignIn.h"
#include "GameBrowser.h"
#include "GameLobbyData.h"

#include "ICryLobby.h"
#include "ICryMatchMaking.h"
#include "IGameFramework.h"
#include "IPlayerProfiles.h"

#include "PersistantStats.h"
#include "PlaylistManager.h"
#include "Game.h"
#include "HUD/HUDUtils.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"
#include "FrontEnd/Multiplayer/UIServerList.h"

#include "CryEndian.h"

#include "GameCVars.h"
#include "Utility/StringUtils.h"
#include "GameCodeCoverage/GameCodeCoverageTracker.h"
#include "Network/Squad/SquadManager.h"

#include <IPlayerProfiles.h>
#include "DLCManager.h"

#if USE_CRYLOBBY_GAMESPY_VOIP
#include "CryGameSpyVoiceCodec.h"
#endif // USE_CRYLOBBY_GAMESPY_VOIP

#if defined(USE_SESSION_SEARCH_SIMULATOR)
#include "SessionSearchSimulator.h"
#endif

static char s_profileName[CRYLOBBY_USER_NAME_LENGTH] = "";

#define LIVE_TITLE_ID									(0x4541098E)

#if USE_CRYLOBBY_GAMESPY
#define START_SEARCHING_FOR_SERVERS_NUM_DATA	5
#else
#define START_SEARCHING_FOR_SERVERS_NUM_DATA	3
#endif

#define MAX_NUM_PER_FRIEND_ID_SEARCH 15	// Number of favourite Id's to search for at once.
#define MIN_TIME_BETWEEN_SEARCHES 1.f		// Time in secs before performing another search query. See m_delayedSearchType. Excludes favouriteId searches.

#if IMPLEMENT_PC_BLADES
CUIServerList::EServerListDisplayType GetServerListType(CGameServerLists::EGameServerLists inType)
{
	switch (inType)
	{
	case CGameServerLists::eGSL_Recent:
		return CUIServerList::eSLDT_Recent;
	case CGameServerLists::eGSL_Favourite:
		return CUIServerList::eSLDT_Favorites;
	}
	return CUIServerList::eSLDT_All;
}
#endif

//-------------------------------------------------------------------------
CGameBrowser::CGameBrowser( void )
{
#if defined(USE_SESSION_SEARCH_SIMULATOR)
	m_pSessionSearchSimulator = NULL;
#endif //defined(USE_SESSION_SEARCH_SIMULATOR)

	m_NatType = eNT_Unknown;

	m_searchingTask = CryLobbyInvalidTaskID;

	m_bFavouriteIdSearch = false;
	m_bSearchCancelled = false;

	m_delayedSearchType = eDST_None;

	m_lastSearchTime = 0.f;

#if IMPLEMENT_PC_BLADES
	m_currentFavouriteIdSearchType = CGameServerLists::eGSL_Favourite;
	m_numSearchFavouriteIds = 0;
#endif

#if USE_CRYLOBBY_GAMESPY
	m_catalogChanged = false;
	m_currentCatalog = eGSCC_DEFAULT;
#endif

	Init(); // init and trigger a request to register data - needs to be done early.
}

//-------------------------------------------------------------------------
void CGameBrowser::Init( void )
{
	gEnv->pNetwork->GetLobby()->RegisterEventInterest(eCLSE_NatType, CGameBrowser::GetNatTypeCallback, this);

#if defined(USE_SESSION_SEARCH_SIMULATOR)
	m_pSessionSearchSimulator = new CSessionSearchSimulator();
#endif //defined(USE_SESSION_SEARCH_SIMULATOR)
}

//--------------------------------------------------------------------------
CGameBrowser::~CGameBrowser()
{
#if defined(USE_SESSION_SEARCH_SIMULATOR)
	SAFE_DELETE( m_pSessionSearchSimulator );
#endif //defined(USE_SESSION_SEARCH_SIMULATOR)
}

//-------------------------------------------------------------------------
void CGameBrowser::StartSearchingForServers()
{
	ICryLobby *lobby = gEnv->pNetwork->GetLobby();
	if (lobby != NULL && lobby->GetLobbyService())
	{
		CCCPOINT (GameLobby_StartSearchingForServers);

		if (!CanStartSearch())
		{
			CryLog("[UI] Delayed Searching for sessions");
			SetDelayedSearchType(eDST_Full);

			if (CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub())
			{
				pMPMenu->StartSearching(CUIServerList::eSLDT_All);
			}

			return;
		}

		SCrySessionSearchParam param;
		SCrySessionSearchData data[START_SEARCHING_FOR_SERVERS_NUM_DATA];

		param.m_type = REQUIRED_SESSIONS_QUERY;
		param.m_data = data;
#if defined(XENON) || defined(PS3)
		param.m_numFreeSlots = max(g_pGame->GetSquadManager()->GetSquadSize(), 1);
#else
		param.m_numFreeSlots = 0; 
#endif
		param.m_maxNumReturn = g_pGameCVars->g_maxGameBrowserResults;
		param.m_ranked = false;

		int curData = 0;

#if defined(XENON)
		data[curData].m_operator = eCSSO_Equal;
		data[curData].m_data.m_id = REQUIRED_SESSIONS_SEARCH_PARAM;
		data[curData].m_data.m_type = eCLUDT_Int32;
		data[curData].m_data.m_int32 = 0;
		curData++;
#endif

		CRY_ASSERT_MESSAGE( curData < START_SEARCHING_FOR_SERVERS_NUM_DATA, "Session search data buffer overrun" );
		data[curData].m_operator = eCSSO_Equal;
		data[curData].m_data.m_id = LID_MATCHDATA_VERSION;
		data[curData].m_data.m_type = eCLUDT_Int32;
		data[curData].m_data.m_int32 = GameLobbyData::GetVersion();
		curData++;

		if (!g_pGameCVars->g_ignoreDLCRequirements)
		{
			// Note: GetSquadCommonDLCs is actually a bit field, so it should really be doing a bitwise & to determine
			// if the client can join the server. However this is not supported so the less than equal operator
			// is used instead. This may return some false positives but never any false negatives, the false
			// positives will be filtered out when the results are retreived.
			CRY_ASSERT_MESSAGE( curData < START_SEARCHING_FOR_SERVERS_NUM_DATA, "Session search data buffer overrun" );
			data[curData].m_operator = eCSSO_LessThanEqual;
			data[curData].m_data.m_id = LID_MATCHDATA_REQUIRED_DLCS;
			data[curData].m_data.m_type = eCLUDT_Int32;
			data[curData].m_data.m_int32 = g_pGame->GetDLCManager()->GetSquadCommonDLCs();
			curData++;
		}

#if USE_CRYLOBBY_GAMESPY
		uint32	region = eSR_All;	// Game side support for region filtering needs to change this.

		if ( region != eSR_All )
		{
			CRY_ASSERT_MESSAGE( curData < START_SEARCHING_FOR_SERVERS_NUM_DATA, "Session search data buffer overrun" );
			data[curData].m_operator = eCSSO_BitwiseAndNotEqualZero;
			data[curData].m_data.m_id = LID_MATCHDATA_REGION;
			data[curData].m_data.m_type = eCLUDT_Int32;
			data[curData].m_data.m_int32 = region;
			curData++;
		}

		int32		favouriteID = 0;	// Game side support for favourite servers needs to change this.

		if ( favouriteID )
		{
			CRY_ASSERT_MESSAGE( curData < START_SEARCHING_FOR_SERVERS_NUM_DATA, "Session search data buffer overrun" );
			data[curData].m_operator = eCSSO_Equal;
			data[curData].m_data.m_id = LID_MATCHDATA_FAVOURITE_ID;
			data[curData].m_data.m_type = eCLUDT_Int32;
			data[curData].m_data.m_int32 = favouriteID;
			curData++;
		}

#endif

		param.m_numData = curData;

		CRY_ASSERT_MESSAGE(m_searchingTask==CryLobbyInvalidTaskID,"CGameBrowser Trying to search for sessions when you think you are already searching.");

		ECryLobbyError error = StartSearchingForServers(&param, CGameBrowser::MatchmakingSessionSearchCallback, this);

		CRY_ASSERT_MESSAGE(error==eCLE_Success,"CGameBrowser searching for sessions failed.");

		CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub();

		if (error == eCLE_Success)
		{
			if (pMPMenu)
			{
				pMPMenu->StartSearching(CUIServerList::eSLDT_All);
			}

			CryLog("CCGameBrowser::StartSearchingForServers %d", m_searchingTask);
		}
		else
		{
			if (pMPMenu)
			{
				pMPMenu->SearchComplete(CUIServerList::eSLDT_All);
			}

			m_searchingTask = CryLobbyInvalidTaskID;
		}
	}
	else
	{
		CRY_ASSERT_MESSAGE(0,"CGameBrowser Cannot search for servers : no lobby service available.");
	}
}

//-------------------------------------------------------------------------
ECryLobbyError CGameBrowser::StartSearchingForServers(SCrySessionSearchParam* param, CryMatchmakingSessionSearchCallback cb, void* cbArg)
{
	m_lastSearchTime = gEnv->pTimer->GetCurrTime(); 

#if defined(USE_SESSION_SEARCH_SIMULATOR)	
	if( m_pSessionSearchSimulator && gEnv->pConsole->GetCVar( "gl_searchSimulatorEnabled" )->GetIVal() )
	{
		const char* filepath = gEnv->pConsole->GetCVar( "gl_searchSimulatorFilepath" )->GetString();
		if( filepath != NULL && strcmpi( filepath, m_pSessionSearchSimulator->GetCurrentFilepath() ) != 0  )
		{
			m_pSessionSearchSimulator->OpenSessionListXML( filepath );
		}

		m_pSessionSearchSimulator->OutputSessionListBlock( m_searchingTask, cb, cbArg );
		return eCLE_Success;
	}
	else
#endif //defined(USE_SESSION_SEARCH_SIMULATOR)
	{
		ECryLobbyError error = eCLE_ServiceNotSupported;
		ICryLobby *lobby = gEnv->pNetwork->GetLobby();
		uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
		if(lobby)
		{
			CryLobbyTaskID previousTask = m_searchingTask;
			error = lobby->GetLobbyService()->GetMatchMaking()->SessionSearch(userIndex, param, &m_searchingTask, cb, cbArg);
			m_bFavouriteIdSearch = false;
			CryLog("CGameBrowser::StartSearchingForServers previousTask=%u, newTask=%u", previousTask, m_searchingTask);
		}
		return error;
	}
}

//-------------------------------------------------------------------------
void CGameBrowser::FinishedSearch(bool feedback, bool finishedSearch)
{
	CryLog("CGameBrowser::FinishedSearch()");

#if IMPLEMENT_PC_BLADES
	if (m_bFavouriteIdSearch)
	{
		for (uint32 i = 0; i < m_numSearchFavouriteIds; ++i)
		{
			if (m_searchFavouriteIds[i].IsValid())
			{
				g_pGame->GetGameServerLists()->ServerNotFound(m_currentFavouriteIdSearchType, m_searchFavouriteIds[i]);
			}

			m_searchFavouriteIds[i] = SPersistentGameId();
		}
	}
#endif
		
	if(feedback)
	{
		if (CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub())
		{
#if IMPLEMENT_PC_BLADES
			pMPMenu->SearchComplete(m_bFavouriteIdSearch ? GetServerListType(m_currentFavouriteIdSearchType) : CUIServerList::eSLDT_All);
#else
			pMPMenu->SearchComplete(CUIServerList::eSLDT_All);
#endif
		}
	}
}

bool CGameBrowser::CanStartSearch()
{
	const float currTime = gEnv->pTimer->GetCurrTime();
	return ((m_lastSearchTime + MIN_TIME_BETWEEN_SEARCHES) < currTime) && (m_searchingTask == CryLobbyInvalidTaskID);
}

//---------------------------------------
void CGameBrowser::Update(const float dt)
{
	if (m_delayedSearchType != eDST_None)
	{
		if (m_searchingTask==CryLobbyInvalidTaskID && CanStartSearch())
		{
			CryLog("[UI] Activate delayed search %d", m_delayedSearchType);
			if (m_delayedSearchType == eDST_Full)
			{
				StartSearchingForServers();
			}
			else if (m_delayedSearchType == eDST_FavouriteId)
			{
				if (!DoFavouriteIdSearch())
				{
					if (CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub())
					{
#if IMPLEMENT_PC_BLADES
						pMPMenu->SearchComplete(GetServerListType(m_currentFavouriteIdSearchType));
#else
						pMPMenu->SearchComplete(CUIServerList::eSLDT_All);
#endif
					}
				}
			}

			m_delayedSearchType = eDST_None;
		}
	}
}

//------------
// CALLBACKS
//------------

// This is a new callback since adding PSN support, Gamespy will also likely fire this callback.
//Basically whenever this callback is fired, you are required to fill in the requestedParams that are asked for.
//At present specifications are that the callback can fire multiple times.
//
// 'PCom'		void*		ptr to static sceNpCommunitcationId					(not copied - DO NOT PLACE ON STACK!)
// 'PPas'		void*		ptr to static sceNpCommunicationPassphrase	(not copied - DO NOT PLACE ON STACK!)
// 'XSvc'		uint32	Service Id for XLSP servers
// 'XPor'		uint16	Port for XLSP server to communicate with Telemetry
// 'LUnm'		void*		ptr to user name for local user - used by LAN (due to lack of guid) (is copied internally - DO NOT PLACE ON STACK)
//

#if USE_CRYLOBBY_GAMESPY

#define GAMESPY_GAMEVERSION	( 1 )			// Needs to live in a .dll that gets updated when the game gets patched.
#define GAMESPY_GAMEVERSIONSTRING	( "Crysis 2 PC 1.00" )			// Needs to live in a .dll that gets updated when the game gets patched.
#define GAMESPY_DISTRIBUTIONID	( 0 )
#define GAMESPY_PRODUCTID	( 13429 )
#define GAMESPY_GAMEID		( 3300 )
#define GAMESPY_NAMESPACEID	( 95 )
#define GAMESPY_PARTNERID	( 95 )
#define GAMESPY_REQUIREDNICK ( "MyCrysis" )
#define GAMESPY_P2P_LEADERBOARD_FORMAT	( "LDB%d" )
#define GAMESPY_DEDICATED_LEADERBOARD_FORMAT	( "DEDICATED%d" )
#define GAMESPY_P2P_STATS_TABLE	( "STATS" )
#define GAMESPY_DEDICATED_STATS_TABLE	( "DEDICATEDSTATS" )

#endif // USE_CRYLOBBY_GAMESPY

#if defined(PS3)

#include <np.h>

// For security reasons these values must NOT be placed outside of the executable (e.g. in xml data for instance!)

static const SceNpCommunicationId s_communication_id = {
	{'N','P','W','R','0','3','5','2','2'},
	'\0',
	0,
	0
};

static const SceNpCommunicationPassphrase s_communication_passphrase = {
	{
		0x7c,0x4d,0x7a,0x51,0xff,0xf9,0xdb,0xcd,
		0xef,0x8e,0x07,0x4c,0xec,0x2b,0x46,0xb5,
		0xee,0x6d,0x49,0x4a,0x40,0xb9,0x9d,0x09,
		0x0e,0xef,0x78,0xaf,0x70,0xe9,0xd1,0xd8,
		0xb6,0xf2,0x30,0xb0,0x60,0xf8,0x7f,0x0d,
		0x52,0x99,0x37,0xe5,0x8b,0xb5,0x1f,0xd7,
		0x5a,0xca,0x1b,0x45,0x70,0x6b,0x56,0x6e,
		0x26,0xc7,0x7a,0xc0,0x22,0x22,0x03,0xca,
		0x64,0x59,0xdf,0xfa,0x65,0x10,0x7d,0x8a,
		0x2b,0x22,0x4c,0x6b,0x6e,0xd8,0xcb,0x74,
		0xef,0x53,0x9f,0x07,0xe4,0xd5,0x51,0xd1,
		0x87,0xda,0x0f,0x0b,0x7f,0xb3,0x0e,0x4f,
		0x1e,0xd7,0xfb,0xf1,0x9a,0x6b,0xf5,0x73,
		0x52,0xa4,0xba,0x44,0x69,0x1a,0x39,0x44,
		0xed,0x39,0x97,0x5e,0xaa,0xb2,0xc5,0x50,
		0x86,0xb8,0x41,0xfc,0xeb,0x81,0x30,0x69
	}
};

const SceNpCommunicationSignature s_communication_signature = {
	{
		0xb9,0xdd,0xe1,0x3b,0x01,0x00,0x00,0x00,
		0x00,0x00,0x00,0x00,0x9f,0x9c,0xbd,0xf6,
		0x95,0x86,0x80,0xdf,0x31,0xd9,0xec,0x38,
		0x99,0xd8,0xdd,0x28,0x92,0x35,0xd9,0x55,
		0xbf,0x8d,0xfb,0xdb,0xef,0x6a,0xf4,0x12,
		0x4b,0x60,0xf6,0x6e,0xf7,0xd0,0xd4,0xbe,
		0x53,0x1e,0xba,0xe6,0x77,0x9c,0xe9,0x05,
		0xf9,0x55,0xb2,0x2d,0x34,0x09,0x9f,0x70,
		0x24,0x79,0x15,0xbe,0x79,0xa2,0xa8,0xa3,
		0xde,0x32,0x7d,0x25,0x4a,0x96,0x95,0xb5,
		0xe0,0x9d,0xf8,0x1c,0xbd,0x10,0xbe,0xa2,
		0x2b,0x30,0x95,0x3a,0x68,0x46,0x2f,0xd5,
		0xc3,0x1d,0x50,0x57,0x2f,0xc8,0x6d,0x20,
		0xa4,0x0f,0x57,0xee,0x8a,0x2a,0x1c,0x86,
		0xaa,0x51,0xdf,0xac,0x76,0x16,0xb9,0xa3,
		0x02,0xb9,0xd9,0x26,0xa6,0x7f,0xde,0x52,
		0xb4,0xb9,0x54,0xa0,0x76,0x07,0x0e,0xe5,
		0xa9,0x35,0x16,0x8c,0xa6,0xaf,0xff,0x7c,
		0x53,0x4d,0xe6,0xc9,0x15,0x20,0x0e,0xa9,
		0x2f,0x50,0xe6,0xc7,0x59,0x11,0x23,0x17
	}
};

//JAT - the temp store id for the old temp product code

static const char* s_testStore_id			= "UP0006-NPXX00245_00";	// Development store id
static const char* s_sceeStore_id			= "EP0006-BLES01649_00";	// SCEE store id
static const char* s_sceaStore_id			= "UP0006-BLUS30976_00";	// SCEA store id
static const char* s_scejStore_id			= "JP0006-BLJM60530_00";	// SCEJ store id
static const char* s_sceAsiaStore_id	= "HP0006-BLAS50497_00";	// SCE Asia Store id

void CGameBrowser::GetXMBString(const char* str, SCryLobbyXMBString* pData)
{
	assert(str && pData);

	// The HUD is not initialised by the time this function is called
	// so we have to use the LocalizationManager directly, not the HUD LocalizeString().

	if (gEnv->pSystem)
	{
		ILocalizationManager* pLocMgr = gEnv->pSystem->GetLocalizationManager();
		if (pLocMgr)
		{
			wstring localizedString;
			string utf8string;

			pLocMgr->LocalizeString(str, localizedString);
			CryStringUtils::WStrToUTF8(localizedString, utf8string);

			strncpy((char*)pData->m_pStringBuffer, utf8string, pData->m_sizeOfStringBuffer);
			pData->m_sizeOfStringBuffer = strlen(utf8string); //-- we want number of bytes, so strlen is ok with utf-8 too.
			
			return;
		}
	}

	//-- Failed to get a localised string, so just copy the string identifier into the buffer
	strncpy((char*)pData->m_pStringBuffer, str, pData->m_sizeOfStringBuffer);
	pData->m_sizeOfStringBuffer = strlen(str); //-- we want number of bytes, so strlen is ok with utf-8 too.
}

#elif defined(ORBIS)

// For security reasons these values must NOT be placed outside of the executable (e.g. in xml data for instance!)
#include <np.h>

static const SceNpTitleId s_title_id = {
	{'N','P','X','X','5','1','0','4','8','_','0','0','\0'},
	{0,0,0}
};

static const SceNpTitleSecret s_title_secret = {
	{
		0x96,0xdd,0xdf,0xbc,0x3d,0xcb,0x8a,0xe9,
			0x16,0x1d,0x71,0x1d,0x6b,0x7c,0x2f,0x10,
			0x90,0x10,0xfe,0x5f,0xe5,0xfd,0xb3,0x03,
			0x52,0x0d,0x80,0x88,0x29,0x22,0x4e,0x3a,
			0xd9,0x17,0xdc,0x61,0x6c,0x53,0x3f,0xe0,
			0x39,0x43,0xb3,0x78,0xea,0xff,0xf2,0xbf,
			0x2d,0x32,0xf0,0x64,0x4a,0xca,0xdf,0x43,
			0xde,0x59,0x97,0xef,0x38,0x9f,0xd4,0x36,
			0xd3,0x46,0xea,0x87,0x77,0x8c,0x5a,0x6a,
			0xb9,0x5e,0x0c,0x23,0xec,0x82,0x08,0x5b,
			0xdc,0xfd,0x03,0x9c,0x68,0x5c,0x1e,0x73,
			0x86,0x6d,0x92,0xce,0x4d,0x5f,0xe0,0xee,
			0xa8,0x98,0x03,0x41,0x39,0x5d,0xb0,0xee,
			0x6d,0xa6,0x69,0xce,0x5c,0x3f,0xda,0x9f,
			0xae,0x4e,0x75,0x62,0x26,0xaa,0x20,0x36,
			0x62,0xe2,0x38,0x53,0x6d,0x2b,0xdd,0xce
	}
};

#endif


#if defined(PS3) || defined(ORBIS) || USE_STEAM

/* static */
const char* CGameBrowser::GetGameModeStringFromId(int32 id)
{
	char *strGameMode = NULL;
	switch(id)
	{
	case RICHPRESENCE_GAMEMODES_INSTANTACTION:
		strGameMode = "@ui_rules_InstantAction";
		break;

	case RICHPRESENCE_GAMEMODES_TEAMINSTANTACTION:
		strGameMode = "@ui_rules_TeamInstantAction";
		break;

	case RICHPRESENCE_GAMEMODES_ASSAULT:
		strGameMode = "@ui_rules_Assault";
		break;

	case RICHPRESENCE_GAMEMODES_CAPTURETHEFLAG:
		strGameMode = "@ui_rules_CaptureTheFlag";
		break;

	case RICHPRESENCE_GAMEMODES_EXTRACTION:
		strGameMode = "@ui_rules_Extraction";
		break;

	case RICHPRESENCE_GAMEMODES_CRASHSITE:
		strGameMode = "@ui_rules_CrashSite";
		break;

	case RICHPRESENCE_GAMEMODES_ALLORNOTHING:
		strGameMode = "@ui_rules_AllOrNothing";
		break;

	case RICHPRESENCE_GAMEMODES_BOMBTHEBASE:
		strGameMode = "@ui_rules_BombTheBase";
		break;

	case RICHPRESENCE_GAMEMODES_POWERSTRUGGLE:
		strGameMode = "@ui_rules_PowerStruggle";
		break;

	case RICHPRESENCE_GAMEMODES_GLADIATOR:
		strGameMode = "@ui_rules_Gladiator";
		break;

	default:
		CRY_ASSERT_MESSAGE(false, "Failed to find game rules rich presence string");
		break;	
	}

	return strGameMode;
}

/* static */
const char* CGameBrowser::GetMapStringFromId(int32 id)
{
	char *strMap = NULL;
	switch(id)
	{
	case RICHPRESENCE_MAPS_ROOFTOPGARDENS:
		strMap = "@mp_map_rooftop_gardens";
		break;

	case RICHPRESENCE_MAPS_MUSEUM:
		strMap = "@mp_map_museum";
		break;

	case RICHPRESENCE_MAPS_AIRPORT:
		strMap = "@mp_map_airport";
		break;

	case RICHPRESENCE_MAPS_DAM:
		strMap = "@mp_map_dam";
		break;

	case RICHPRESENCE_MAPS_BRIDGE:
		strMap = "@mp_map_bridge";
		break;

	case RICHPRESENCE_MAPS_CANYON:
		strMap = "@mp_map_canyon";
		break;

	case RICHPRESENCE_MAPS_RIVER:
		strMap = "@mp_map_river";
		break;

	case RICHPRESENCE_MAPS_SWAMP:
		strMap = "@mp_map_swamp_boat";
		break;

	case RICHPRESENCE_MAPS_CAVES:
		strMap = "@mp_map_cave";
		break;

	case RICHPRESENCE_MAPS_FIELDS:
		strMap = "@mp_map_fields";
		break;

	case RICHPRESENCE_MAPS_POWERPLANT:
		strMap = "@mp_map_powerstation";
		break;

	case RICHPRESENCE_MAPS_TANKER:
		strMap = "@mp_map_tanker";
		break;

	case RICHPRESENCE_MAPS_DLC_1_MAP_1:
		strMap = "@mp_dlc1_map1";
		break;

	case RICHPRESENCE_MAPS_DLC_1_MAP_2:
		strMap = "@mp_dlc1_map2";
		break;

	case RICHPRESENCE_MAPS_DLC_1_MAP_3:
		strMap = "@mp_dlc1_map3";
		break;

	case RICHPRESENCE_MAPS_DLC_1_MAP_4:
		strMap = "@mp_dlc1_map4";
		break;

	default:
		CRY_ASSERT_MESSAGE(false, "Failed to find map rich presence string");
		break;	
	}

	return strMap;
}

/* static */
void CGameBrowser::LocalisePresenceString(CryFixedStringT<MAX_PRESENCE_STRING_SIZE> &out, const char* stringId)
{
#if USE_CRYLOBBY_GAMESPY
	out = stringId;
#else
	out = CHUDUtils::LocalizeString( stringId );
#endif
}

/*static*/
void CGameBrowser::UnpackRecievedInGamePresenceString(CryFixedStringT<MAX_PRESENCE_STRING_SIZE> &out, const CryFixedStringT<MAX_PRESENCE_STRING_SIZE>& inString)
{
#if USE_CRYLOBBY_GAMESPY

	const int firstIntStart = inString.find(':');
	const int lastIntStart = inString.rfind(':');

	CryFixedStringT<MAX_PRESENCE_STRING_SIZE> stringId( inString.substr(0, firstIntStart) );
	CryFixedStringT<MAX_PRESENCE_STRING_SIZE> sGameModeId(inString.substr(firstIntStart+1, lastIntStart));
	CryFixedStringT<MAX_PRESENCE_STRING_SIZE> sMapId(inString.substr(lastIntStart+1, inString.length()));

	const uint32 gameModeId = atoi(sGameModeId.c_str());
	const uint32 mapId = atoi(sMapId.c_str());

	const char* gamemodeStringId = GetGameModeStringFromId(gameModeId);
	const char* mapIDString = GetMapStringFromId(mapId);
	ILocalizationManager* pLocMgr = gEnv->pSystem->GetLocalizationManager();
	wstring translated;
	pLocMgr->LocalizeString( mapIDString, translated );
	const bool haveMapString = (translated.length()) && (translated[0] != '@');
	if(haveMapString)
	{
		out = CHUDUtils::LocalizeString(stringId.c_str(), gamemodeStringId, mapIDString);
	}
	else
	{
		out = CHUDUtils::LocalizeString("@mp_rp_gameplay_unknownmap", gamemodeStringId);
	}

#else
	out = inString;
#endif
}

/*static*/
void CGameBrowser::LocaliseInGamePresenceString(CryFixedStringT<MAX_PRESENCE_STRING_SIZE> &out, const char* stringId, const int32 gameModeId, const int32 mapId)
{
#if USE_CRYLOBBY_GAMESPY
	out.Format("%s:%d:%d", stringId, gameModeId, mapId);
#else
	out = CHUDUtils::LocalizeString("@mp_rp_gameplay", GetGameModeStringFromId(gameModeId), GetMapStringFromId(mapId));
#endif
}

/* static */
bool CGameBrowser::CreatePresenceString(CryFixedStringT<MAX_PRESENCE_STRING_SIZE> &out, SCryLobbyUserData *pData, uint32 numData)
{
	bool result = true;

	if(numData > 0)
	{
		CRY_ASSERT_MESSAGE(pData[CGame::eRPT_String].m_id == CryLobbyUserDataID(RICHPRESENCE_ID), "");

		// pData[0] indicates the type of rich presence we setting, i.e. frontend, lobby, in-game
		// additional pData's are parameters that can be passed into the rich presence string, only used for gameplay at the moment
		switch(pData[CGame::eRPT_String].m_int32)
		{
		case RICHPRESENCE_FRONTEND:
			LocalisePresenceString(out, "@mp_rp_frontend");
			break;

		case RICHPRESENCE_LOBBY:
			LocalisePresenceString(out, "@mp_rp_lobby");
			break;

		case RICHPRESENCE_GAMEPLAY:
			if(numData == 3)
			{
				const int gameModeId = pData[CGame::eRPT_Param1].m_int32;
				const int mapId = pData[CGame::eRPT_Param2].m_int32;
				LocaliseInGamePresenceString( out, "@mp_rp_gameplay", gameModeId, mapId );
			}
#if !defined(_RELEASE)
			else
			{
				CRY_ASSERT_MESSAGE(numData == 3, "Invalid data passed for gameplay rich presence state");
				result = false;
			}
#endif
			break;

		case RICHPRESENCE_SINGLEPLAYER:
			LocalisePresenceString(out, "@mp_rp_singleplayer");
			break;

		case RICHPRESENCE_IDLE:
			LocalisePresenceString(out, "@mp_rp_idle");
			break;

		case RICHPRESENCE_SHOWROOM:
			LocalisePresenceString(out, "@mp_rp_nanosuitshowroom");
			break;

		default:
			CRY_ASSERT_MESSAGE(false, "[RichPresence] unknown rich presence type given");
			result = false;
			break;
		}
	}
	else
	{
		CryLog("[RichPresence] Failed to set richpresence because numData was 0 or there was no hud");
		result = false;
	}

	return result;
}

#endif

#if USE_CRYLOBBY_GAMESPY
struct GSCatalogDetails
{
	const char* catalogToken;
	const char* catalogRegion;
	uint32 catalogVersion;
};

#define NUM_CATALOGS 4
static GSCatalogDetails s_catalogs[ NUM_CATALOGS ] =
{ {	"5A0D4D94-A35A-422A-9CA4-B14D9E7C47CA", "en", 3 },
	{	"223F2C64-52E8-40FB-8821-1D36D20C3182", "EN-IE", 20},
	{	"71BA041F-09F7-4694-B04E-7691124D055B", "EN-GB", 12 },
	{	"0AB2698B-A65D-4B8C-9D5F-7947DE0C78DF", "EN-US", 4 },
};
#endif

void CGameBrowser::ConfigurationCallback(ECryLobbyService service, SConfigurationParams *requestedParams, uint32 paramCount)
{
	uint32 a;
	for (a=0;a<paramCount;a++)
	{
		switch (requestedParams[a].m_fourCCID)
		{
		case CLCC_LAN_USER_NAME:
			{
				uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();

				IPlatformOS *pPlatformOS = gEnv->pSystem->GetPlatformOS();
				IPlatformOS::TUserName tUserName = "";
				if(pPlatformOS)
				{
					pPlatformOS->UserGetName(userIndex, tUserName);
				}
			
				// this will null terminate for us if necessary	
				cry_strncpy(s_profileName, tUserName.c_str(), CRYLOBBY_USER_NAME_LENGTH);

				requestedParams[a].m_pData = s_profileName;
			}
			break;

#if defined(PS3) || defined(ORBIS) || USE_STEAM
		case CLCC_CRYLOBBY_PRESENCE_CONVERTER:
			{
				SCryLobbyPresenceConverter* pConverter = (SCryLobbyPresenceConverter*)requestedParams[a].m_pData;
				if (pConverter)
				{
					//-- Use the pConverter->m_numData data items in pConverter->m_pData to create a string in pConverter->m_pStringBuffer
					//-- Use the initial value of pConverter->sizeOfStringBuffer as a maximum string length allowed, but
					//-- update pConverter->sizeOfStringBuffer to the correct length when the string is filled in.
					//-- Set pConverter->sizeOfStringBuffer = 0 to invalidate bad data so it isn't sent to PSN.
					CryFixedStringT<MAX_PRESENCE_STRING_SIZE> strPresence;
					if(CreatePresenceString(strPresence, pConverter->m_pData, pConverter->m_numData))
					{
						CryLog("[RichPresence] Succeeded %s", strPresence.c_str());
						sprintf((char*)pConverter->m_pStringBuffer, "%s", strPresence.c_str());
						pConverter->m_sizeOfStringBuffer = strlen((char*)pConverter->m_pStringBuffer);

#if defined(PS3)
						if (g_pGame)
						{
							pConverter->m_sessionId = g_pGame->GetPendingRichPresenceSessionID();
						}
#endif
					}
					else
					{
						CryLog("[RichPresence] Failed to create rich presence string");
						pConverter->m_sizeOfStringBuffer = 0;
					}
				}
			}
			break;
#endif

#if USE_CRYLOBBY_GAMESPY
			// The following GameSpy data are always available.

		case CLCC_GAMESPY_TITLE:
			requestedParams[ a ].m_pData = ObfuscateGameSpyTitle();
			break;
		case CLCC_GAMESPY_SECRETKEY:
			requestedParams[ a ].m_pData = ObfuscateGameSpySecretKey();
			break;
		case CLCC_GAMESPY_GAMEVERSION:
			requestedParams[ a ].m_32 = GameLobbyData::GetVersion();
			break;
		case CLCC_GAMESPY_GAMEVERSIONSTRING:
			requestedParams[ a ].m_pData = ( void* )GAMESPY_GAMEVERSIONSTRING;
			break;
		case CLCC_GAMESPY_DISTRIBUTIONID:
			requestedParams[ a ].m_32 = GAMESPY_DISTRIBUTIONID;
			break;
		case CLCC_GAMESPY_PRODUCTID:
			requestedParams[ a ].m_32 = GAMESPY_PRODUCTID;
			break;
		case CLCC_GAMESPY_GAMEID:
			requestedParams[ a ].m_32 = GAMESPY_GAMEID;
			break;
		case CLCC_GAMESPY_NAMESPACEID:
			requestedParams[ a ].m_32 = GAMESPY_NAMESPACEID;
			break;
		case CLCC_GAMESPY_PARTNERID:
			requestedParams[ a ].m_32 = GAMESPY_PARTNERID;
			break;
		case CLCC_GAMESPY_REQUIREDNICK:
			requestedParams[ a ].m_pData = GAMESPY_REQUIREDNICK;
			break;
		case CLCC_GAMESPY_D2GCATALOGREGION:
			requestedParams[a].m_pData = ( void* )s_catalogs[ g_pGame->GetGameBrowser()->m_currentCatalog ].catalogRegion;
			g_pGame->GetGameBrowser()->m_catalogChanged = false;
			break;
		case CLCC_GAMESPY_D2GCATALOGVERSION:
			requestedParams[a].m_32 = s_catalogs[ g_pGame->GetGameBrowser()->m_currentCatalog ].catalogVersion;
			g_pGame->GetGameBrowser()->m_catalogChanged = false;
			break;
		case CLCC_GAMESPY_D2GCATALOGTOKEN:
			requestedParams[a].m_pData = ( void* )s_catalogs[ g_pGame->GetGameBrowser()->m_currentCatalog ].catalogToken;
			g_pGame->GetGameBrowser()->m_catalogChanged = false;
			break;

		case CLCC_GAMESPY_CDKEY:
			if ( g_pGameCVars )
			{
				requestedParams[a].m_pData = (void*)g_pGameCVars->g_gamespy_cdkey->GetString();
			}
			else
			{
				requestedParams[a].m_pData = NULL;
			}
			break;

		case CLCC_CRYLOBBY_LOBBYDATAUSAGE:

			{
				SCryLobbyUserDataUsageParam*  pParam = static_cast< SCryLobbyUserDataUsageParam* >( requestedParams[ a ].m_pData );

				switch (  pParam->id )
				{
				case LID_MATCHDATA_GAMEMODE:
					pParam->usage = eCLDU_ServerGameTypeHash;
					break;
				case LID_MATCHDATA_MAP:
					pParam->usage = eCLDU_ServerMapNameHash;
					break;
				case LID_MATCHDATA_ACTIVE:
					pParam->usage = eCLDU_ServerGameState;
					break;
				case LID_MATCHDATA_VERSION:
					pParam->usage = eCLDU_ServerGameVersion;
					break;
				case LID_MATCHDATA_VARIANT:
					pParam->usage = eCLDU_ServerGameVariantHash;
					break;
				case LID_MATCHDATA_REGION:
					pParam->usage = eCLDU_ServerRegion;
					break;
				case LID_MATCHDATA_FAVOURITE_ID:
					pParam->usage = eCLDU_ServerHostUserID;
					break;
				default:
					pParam->usage = eCLDU_ServerOther;
					break;
				}
			}

			break;

		case CLCC_CRYLOBBY_LOBBYDATANAME:

			{
				SCryLobbyUserDataNameParam*  pParam = static_cast< SCryLobbyUserDataNameParam* >( requestedParams[ a ].m_pData );

				switch ( pParam->id )
				{
				case LID_MATCHDATA_GAMEMODE:
					pParam->pName = GAMESPY_KEYNAME_MATCHDATA_GAMEMODE;
					break;
				case LID_MATCHDATA_MAP:
					pParam->pName = GAMESPY_KEYNAME_MATCHDATA_MAP;
					break;
				case LID_MATCHDATA_REQUIRED_DLCS:
					pParam->pName = GAMESPY_KEYNAME_MATCHDATA_REQUIRED_DLCS;
					break;
				case LID_MATCHDATA_PLAYLIST:
					pParam->pName = GAMESPY_KEYNAME_MATCHDATA_PLAYLIST;
					break;
				case LID_MATCHDATA_VARIANT:
					pParam->pName = GAMESPY_KEYNAME_MATCHDATA_VARIANT;
					break;
				case LID_MATCHDATA_SKILL:
					pParam->pName = GAMESPY_KEYNAME_MATCHDATA_SKILL;
					break;
				case LID_MATCHDATA_LANGUAGE:
					pParam->pName = GAMESPY_KEYNAME_MATCHDATA_LANGUAGE;
					break;
				case LID_MATCHDATA_OFFICIAL:
					pParam->pName = GAMESPY_KEYNAME_MATCHDATA_OFFICIAL;
					break;
				case LID_MATCHDATA_FAVOURITE_ID:
					pParam->pName = GAMESPY_KEYNAME_MATCHDATA_FAVOURITE_ID;
					break;
				default:
					CRY_ASSERT_MESSAGE( 0, "Lobby user data name requested for lobby user data ID for which no name should be required" );
					pParam->pName = NULL;
					break;
				}
			}

			break;

		case CLCC_CRYLOBBY_QUERYTRANSLATEHASH:

			{
				SCryLobbyUserDataQueryTranslateHashParam* pParam = static_cast< SCryLobbyUserDataQueryTranslateHashParam* >( requestedParams[ a ].m_pData );

				switch ( pParam->id )
				{
				case LID_MATCHDATA_GAMEMODE:
				case LID_MATCHDATA_MAP:
					pParam->canTranslate = true;
					break;
				default:
					pParam->canTranslate = false;
					break;
				}
			}

			break;

		case CLCC_CRYLOBBY_TRANSLATEHASH:

			{
				SCryLobbyUserDataTranslateHashParam*	pParam = static_cast< SCryLobbyUserDataTranslateHashParam* >( requestedParams[ a ].m_pData );

				switch ( pParam->data.m_id )
				{
				case LID_MATCHDATA_MAP:
					pParam->pStrVal = GameLobbyData::GetMapFromHash( pParam->data.m_int32 );
					break;
				case LID_MATCHDATA_GAMEMODE:
					pParam->pStrVal = GameLobbyData::GetGameRulesFromHash( pParam->data.m_int32 );
					break;
				default:
					CRY_ASSERT_MESSAGE( 0, "Lobby user data hash translation requested for lobby user data ID for which hash translation is not supported" );
					pParam->pStrVal = NULL;
					break;
				}
			}

			break;

		case CLCC_CRYLOBBY_EXPORTGAMESTATE:

			{
				SCryLobbyUserDataGameStateParam*  pParam = static_cast< SCryLobbyUserDataGameStateParam* >( requestedParams[ a ].m_pData );

				switch ( pParam->data.m_int32 )
				{
				case CGameLobby::eAS_Lobby:
					pParam->gameStateBits = eCGSF_CanJoin;
					break;
				case CGameLobby::eAS_Game:
					pParam->gameStateBits = eCGSF_CanJoin | eCGSF_InGame;
					break;
				case CGameLobby::eAS_EndGame:
				case CGameLobby::eAS_StartingGame:
					pParam->gameStateBits = 0;
					break;
				}
			}

			break;

		case CLCC_CRYLOBBY_IMPORTGAMESTATE:

			{
				SCryLobbyUserDataGameStateParam*  pParam = static_cast< SCryLobbyUserDataGameStateParam* >( requestedParams[ a ].m_pData );

				switch ( pParam->gameStateBits )
				{
				case 0:
					pParam->data.m_int32 = CGameLobby::eAS_StartingGame;
					break;
				case eCGSF_CanJoin:
					pParam->data.m_int32 = CGameLobby::eAS_Lobby;
					break;
				case eCGSF_CanJoin | eCGSF_InGame:
					pParam->data.m_int32 = CGameLobby::eAS_Game;
					break;
				}
			}

			break;

		case CLCC_GAMESPY_P2PLEADERBOARDFMT:

			requestedParams[a].m_pData = ( void* )GAMESPY_P2P_LEADERBOARD_FORMAT;
			break;

		case CLCC_GAMESPY_DEDICATEDLEADERBOARDFMT:

			requestedParams[a].m_pData = ( void* )GAMESPY_DEDICATED_LEADERBOARD_FORMAT;
			break;

		case CLCC_GAMESPY_P2PSTATSTABLE:

			requestedParams[a].m_pData = ( void* )GAMESPY_P2P_STATS_TABLE;
			break;

		case CLCC_GAMESPY_DEDICATEDSTATSTABLE:

			requestedParams[a].m_pData = ( void* )GAMESPY_DEDICATED_STATS_TABLE;
			break;

		case CLCC_GAMESPY_TITLECDKEYSERVER:

			requestedParams[a].m_32 = 1;
			break;

#if defined( DEDICATED_SERVER )
		case CLCC_GAMESPY_DEDIVERSION:

			requestedParams[a].m_32 = GAMESPY_DEDI_VERSION;
			break;
#endif

#if USE_CRYLOBBY_GAMESPY_VOIP
		case CLCC_GAMESPY_VOICE_CODEC:
			requestedParams[a].m_pData = (void*)CCryGameSpyVoiceCodec::Initialise();
			break;
#endif // USE_CRYLOBBY_GAMESPY_VOIP
#endif // USE_CRYLOBBY_GAMESPY

#if defined(XENON)
		case CLCC_LIVE_TITLE_ID:
			requestedParams[a].m_32 = LIVE_TITLE_ID;
			break;
#endif//XENON

#if defined(ORBIS)
		// These are Orbis only - they replace PS3 CLCC_PSN_COMMUNICATION_ID, CLCC_PSN_COMMUNICATION_PASSPHRASE and CLCC_PSN_COMMUNICATION_SIGNATURE
		case CLCC_PSN_TITLE_ID:
			requestedParams[a].m_pData = (void*)&s_title_id;
			break;
		case CLCC_PSN_TITLE_SECRET:
			requestedParams[a].m_pData = (void*)&s_title_secret;
			break;
#endif

#if defined(PS3)
		// PS3 only
		case CLCC_PSN_COMMUNICATION_ID:
			requestedParams[a].m_pData = (void*)&s_communication_id;
			break;
		case CLCC_PSN_COMMUNICATION_PASSPHRASE:
			requestedParams[a].m_pData = (void*)&s_communication_passphrase;
			break;
		case CLCC_PSN_COMMUNICATION_SIGNATURE:
			requestedParams[a].m_pData = (void*)&s_communication_signature;
			break;
		case CLCC_PSN_CUSTOM_MENU_GAME_INVITE_STRING:
			GetXMBString("@xmb_invite_game_button", (SCryLobbyXMBString*)requestedParams[a].m_pData);			// <= SCE_NP_CUSTOM_MENU_ACTION_CHARACTER_MAX (max 21 chars + nul)	
			break;
		case CLCC_PSN_CUSTOM_MENU_GAME_JOIN_STRING:
			GetXMBString("@xmb_join_game_button", (SCryLobbyXMBString*)requestedParams[a].m_pData);				// <= SCE_NP_CUSTOM_MENU_ACTION_CHARACTER_MAX (max 21 chars + nul)	
			break;
		case CLCC_PSN_INVITE_SUBJECT_STRING:
			GetXMBString("@xmb_invite_game_sub", (SCryLobbyXMBString*)requestedParams[a].m_pData);					// < SCE_NP_BASIC_SUBJECT_CHARACTER_MAX (max 17 chars + nul)
			break;
		case CLCC_PSN_INVITE_BODY_STRING:
			GetXMBString("@xmb_invite_game_body", (SCryLobbyXMBString*)requestedParams[a].m_pData);				// < SCE_NP_BASIC_BODY_CHARACTER_MAX (max 511 chars + nul)																
			break;
		case CLCC_PSN_FRIEND_REQUEST_SUBJECT_STRING:
			GetXMBString("@xmb_friendrq_sub", (SCryLobbyXMBString*)requestedParams[a].m_pData);				// < SCE_NP_BASIC_SUBJECT_CHARACTER_MAX (max 17 chars + nul)																
			break;
		case CLCC_PSN_FRIEND_REQUEST_BODY_STRING:
			GetXMBString("@xmb_friendrq_body", (SCryLobbyXMBString*)requestedParams[a].m_pData);			// < SCE_NP_BASIC_BODY_CHARACTER_MAX	(max 511 chars + nul)																
			break;
		case CLCC_PSN_AGE_LIMIT:
			{
				SAgeData *pAgeData = (SAgeData*)requestedParams[a].m_pData;

				int userRegion = (pAgeData->countryCode[0] << 8) + pAgeData->countryCode[1];
				g_pGame->SetUserRegion(userRegion);

				if (strncmp(gPS3Env->sTitleID,"BLES",4)==0 || strncmp(gPS3Env->sTitleID,"NPEB",4)==0)
				{
					if (strncmp(pAgeData->countryCode,"de",2)==0)
					{
						// GERMANY
						requestedParams[a].m_32 = 18;
					}
					else if(strncmp(pAgeData->countryCode,"au",2)==0)
					{
						// AUSTRALIA
						requestedParams[a].m_32 = 15;
					}
					else if(strncmp(pAgeData->countryCode,"ru",2)==0)
					{
						// RUSSIA
						requestedParams[a].m_32 = 18;
					}
					else
					{
						// EUROPE EXCLUDING GERMANY, AUSTRALIA AND RUSSIA 
						// ALSO INCLUDES NEW ZEALAND AND SOUTH AFRICA
						requestedParams[a].m_32 = 16;
					}
				}
				else if (strncmp(gPS3Env->sTitleID,"BLAS",4)==0 )
				{
					//ALL ASIA (NOT JAPAN)
					requestedParams[a].m_32 = 18;
				}
				else
				{
					if(strncmp(pAgeData->countryCode,"br",2)==0)
					{
						// BRAZIL
						requestedParams[a].m_32 = 16;
					}
					else
					{
						// US AND JAPAN (and any unknown).
						requestedParams[a].m_32 = 17;
					}
				}
			}
			break;
		case CLCC_PSN_STORE_ID:
			if (strncmp(gPS3Env->sTitleID,"BLES",4)==0 || strncmp(gPS3Env->sTitleID,"NPEB",4)==0)
			{
				requestedParams[a].m_pData = (void*)s_sceeStore_id;
				break;
			}
			if (strncmp(gPS3Env->sTitleID,"BLUS",4)==0 || strncmp(gPS3Env->sTitleID,"NPUB",4)==0)
			{
				requestedParams[a].m_pData = (void*)s_sceaStore_id;
				break;
			}
			if (strncmp(gPS3Env->sTitleID,"BLJM",4)==0 || strncmp(gPS3Env->sTitleID,"NPJB",4)==0)
			{
				requestedParams[a].m_pData = (void*)s_scejStore_id;
				break;
			}
			if (strncmp(gPS3Env->sTitleID,"BLAS",4)==0 || strncmp(gPS3Env->sTitleID,"NPHB",4)==0)
			{
				requestedParams[a].m_pData = (void*)s_sceAsiaStore_id;
				break;
			}
			requestedParams[a].m_pData = (void*)s_testStore_id;
			break;
		case CLCC_PSN_TICKETING_ID:
			requestedParams[a].m_pData = (void*)s_sceeStore_id;
			break;
		case CLCC_PSN_IS_DLC_INSTALLED:
			if (g_pGame && g_pGame->GetDLCManager() && g_pGame->GetDLCManager()->IsDLCLoaded(requestedParams[a].m_8))
			{
				requestedParams[a].m_8 = 1;
			}
			else
			{
				requestedParams[a].m_8 = 0;
			}
			break;
#endif//PS3

		case CLCC_CRYSTATS_ENCRYPTION_KEY:
			{
#if defined(XENON)
				requestedParams[a].m_pData = (void*)"xB_7sdl;239aSj_+amMh2BbAS;sdp72e";
#elif defined(PS3) || defined(ORBIS)
				requestedParams[a].m_pData = (void*)"psN_149sJsid^sd[sEslor56*34t1o[2";
#else
				requestedParams[a].m_pData = (void*)"gSPy_19sdh83H8Uasd73nnJgh12gh[[&";
#endif
			}
			break;

		case CLCC_MATCHMAKING_SESSION_PASSWORD_MAX_LENGTH:
			requestedParams[a].m_8 = MATCHMAKING_SESSION_PASSWORD_MAX_LENGTH;
			break;

		default:
			CRY_ASSERT_MESSAGE(0,"Unknown Configuration Parameter Requested!");
			break;
		}
	}
}

//-------------------------------------------------------------------------
// Returns the NAT type when set-up.
void CGameBrowser::GetNatTypeCallback(UCryLobbyEventData eventData, void *arg)
{
	SCryLobbyNatTypeData *natTypeData = eventData.pNatTypeData;
	if (natTypeData)
	{
		CGameBrowser* pGameBrowser = (CGameBrowser*) arg;
		pGameBrowser->SetNatType(natTypeData->m_curState);

		const char* natString = pGameBrowser->GetNatTypeString();
		CryLog( "natString=%s", natString);

#if !defined(_RELEASE)
		if(g_pGameCVars)
		{
			g_pGameCVars->net_nat_type->ForceSet(natString);
		}
#endif
		if(g_pGame)
		{
			if (CFlashFrontEnd *flashMenu = g_pGame->GetFlashMenu())
			{
				if (flashMenu->GetMPMenu())
					flashMenu->GetMPMenu()->UpdateNatType(natString);
			}
		}
	}
}

//-------------------------------------------------------------------------
const ENatType CGameBrowser::GetNatType() const
{
	return m_NatType;
}

//-------------------------------------------------------------------------
const char * CGameBrowser::GetNatTypeString() const
{
	switch(m_NatType)
	{
	case eNT_Open:
		return "@ui_mp_nattype_open";
	case eNT_Moderate:
		return "@ui_mp_nattype_moderate";
	case eNT_Strict:
		return "@ui_mp_nattype_strict";
	default:
		return "@ui_mp_nattype_unknown";
	};
	return "";
}

//-------------------------------------------------------------------------
// Register the data in CryLobby.
void CGameBrowser::InitialiseCallback(ECryLobbyService service, ECryLobbyError error, void* arg)
{
	assert( error == eCLE_Success );

	if (error == eCLE_Success)
	{
		SCryLobbyUserData userData[eLDI_Num];

		userData[eLDI_Gamemode].m_id = LID_MATCHDATA_GAMEMODE;
		userData[eLDI_Gamemode].m_type = eCLUDT_Int32;
		userData[eLDI_Gamemode].m_int32 = 0;

		userData[eLDI_Version].m_id = LID_MATCHDATA_VERSION;
		userData[eLDI_Version].m_type = eCLUDT_Int32;
		userData[eLDI_Version].m_int32 = 0;

		userData[eLDI_Playlist].m_id = LID_MATCHDATA_PLAYLIST;
		userData[eLDI_Playlist].m_type = eCLUDT_Int32;
		userData[eLDI_Playlist].m_int32 = 0;

		userData[eLDI_Variant].m_id = LID_MATCHDATA_VARIANT;
		userData[eLDI_Variant].m_type = eCLUDT_Int32;
		userData[eLDI_Variant].m_int32 = 0;

		userData[eLDI_RequiredDLCs].m_id = LID_MATCHDATA_REQUIRED_DLCS;
		userData[eLDI_RequiredDLCs].m_type = eCLUDT_Int32;
		userData[eLDI_RequiredDLCs].m_int32 = 0;

#if GAMELOBBY_USE_COUNTRY_FILTERING
		userData[eLDI_Country].m_id = LID_MATCHDATA_COUNTRY;
		userData[eLDI_Country].m_type = eCLUDT_Int32;
		userData[eLDI_Country].m_int32 = 0;
#endif

#if USE_CRYLOBBY_GAMESPY || USE_BLAZE_PC
		userData[eLDI_Official].m_id = LID_MATCHDATA_OFFICIAL;
		userData[eLDI_Official].m_type = eCLUDT_Int32;
		userData[eLDI_Official].m_int32 = 0;
#endif

//#if USE_CRYLOBBY_GAMESPY && USE_REGION_FILTER
#if USE_REGION_FILTER
		userData[eLDI_Region].m_id = LID_MATCHDATA_REGION;
		userData[eLDI_Region].m_type = eCLUDT_Int32;
		userData[eLDI_Region].m_int32 = 0;
#endif

#if USE_CRYLOBBY_GAMESPY
		userData[eLDI_FavouriteID].m_id = LID_MATCHDATA_FAVOURITE_ID;
		userData[eLDI_FavouriteID].m_type = eCLUDT_Int32;
		userData[eLDI_FavouriteID].m_int32 = 0;
#endif

		userData[eLDI_Language].m_id = LID_MATCHDATA_LANGUAGE;
		userData[eLDI_Language].m_type = eCLUDT_Int32;
		userData[eLDI_Language].m_int32 = 0;

		userData[eLDI_Map].m_id = LID_MATCHDATA_MAP;
		userData[eLDI_Map].m_type = eCLUDT_Int32;
		userData[eLDI_Map].m_int32 = 0;

		userData[eLDI_Skill].m_id = LID_MATCHDATA_SKILL;
		userData[eLDI_Skill].m_type = eCLUDT_Int32;
		userData[eLDI_Skill].m_int32 = 0;

		userData[eLDI_Active].m_id = LID_MATCHDATA_ACTIVE;
		userData[eLDI_Active].m_type = eCLUDT_Int32;
		userData[eLDI_Active].m_int32 = 0;

		userData[eLDI_SpectatorsAllowed].m_id = LID_MATCHDATA_SPECTATORS_ALLOWED;
		userData[eLDI_SpectatorsAllowed].m_type = eCLUDT_Int32;
		userData[eLDI_SpectatorsAllowed].m_int32 = 0;

		userData[eLDI_NumSpectators].m_id = LID_MATCHDATA_SPECTATORS_CURRENT;
		userData[eLDI_NumSpectators].m_type = eCLUDT_Int32;
		userData[eLDI_NumSpectators].m_int32 = 0;

		// we only want to register the user data with the service here, not set the service itself, we
		// already do that during the Init call
		gEnv->pNetwork->GetLobby()->GetLobbyService(service)->GetMatchMaking()->SessionRegisterUserData(userData, eLDI_Num, 0, NULL, NULL);

#if !defined( DEDICATED_SERVER )
		if ( gEnv->IsDedicated() )
#endif
		{
			if ( service == eCLS_Online )
			{
				TUserCredentials        credentials;
				
#if USE_CRYLOBBY_GAMESPY
				credentials.push_back( SUserCredential( eCLUC_UserName, g_pGameCVars->g_gamespy_unique_nick->GetString() ) );
				credentials.push_back( SUserCredential( eCLUC_Password, g_pGameCVars->g_gamespy_password->GetString() ) );
				gEnv->pNetwork->GetLobby()->GetLobbyService( service )->GetSignIn()->SignInUser( 0, credentials, NULL, NULL, NULL );
#endif
			}
		}
	}
}

//-------------------------------------------------------------------------
// Process a search result.
void CGameBrowser::MatchmakingSessionSearchCallback(CryLobbyTaskID taskID, ECryLobbyError error, SCrySessionSearchResult* session, void* arg)
{
	CGameBrowser* pGameBrowser = (CGameBrowser*) arg;
	pGameBrowser->OnSessionSearchCallback(taskID, error, session, SPersistentGameId());
}

//-------------------------------------------------------------------------
void CGameBrowser::FavouriteSessionSearchCallback( CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3PersistentGameIdSearchResult* session, void* arg )
{
	CGameBrowser* pGameBrowser = (CGameBrowser*) arg;
	if (session)
	{
		pGameBrowser->OnSessionSearchCallback(taskID, error, &session->m_result, session->m_persistentGameId);
	}
	else
	{
		pGameBrowser->OnSessionSearchCallback(taskID, error, NULL, SPersistentGameId());
	}
}

//-------------------------------------------------------------------------
void CGameBrowser::OnSessionSearchCallback(CryLobbyTaskID taskID, ECryLobbyError error, SCrySessionSearchResult* session, const SPersistentGameId &persistedGameId)
{
	CFlashFrontEnd *menu = g_pGame->GetFlashMenu();
	CMPMenuHub *mpMenuHub = menu ? menu->GetMPMenu() : NULL;

	if (error == eCLE_SuccessContinue || error == eCLE_Success)
	{
		if(session && mpMenuHub != NULL && GameLobbyData::IsCompatibleVersion(GameLobbyData::GetSearchResultsData(session, LID_MATCHDATA_VERSION)) && !m_bSearchCancelled)
		{
			CUIServerList::SServerInfo si;
			si.m_hostName     = session->m_data.m_name;

			CRY_TODO(20, 5, 2010, "In the case where too many servers have been filtered out, start a new search query and merge the results with the existing ones");
			int requiredDLCs = GameLobbyData::GetSearchResultsData(session, LID_MATCHDATA_REQUIRED_DLCS);
			if (g_pGameCVars->g_ignoreDLCRequirements || CDLCManager::MeetsDLCRequirements(requiredDLCs, g_pGame->GetDLCManager()->GetSquadCommonDLCs()) || m_bFavouriteIdSearch)
			{
				si.m_numPlayers   = session->m_numFilledSlots;
				si.m_maxPlayers   = session->m_data.m_numPublicSlots;
				si.m_gameTypeName = GameLobbyData::GetGameRulesFromHash(GameLobbyData::GetSearchResultsData(session, LID_MATCHDATA_GAMEMODE));
				si.m_gameTypeDisplayName = si.m_gameTypeName.c_str();
				si.m_mapName = GameLobbyData::GetMapFromHash(GameLobbyData::GetSearchResultsData(session, LID_MATCHDATA_MAP));
				si.m_mapDisplayName = PathUtil::GetFileName(si.m_mapName.c_str()).c_str();
				si.m_friends = (session->m_numFriends>0);
				si.m_reqPassword = session->m_flags&eCSSRF_RequirePassword;
				si.m_maxSpectators = GameLobbyData::GetSearchResultsData(session, LID_MATCHDATA_SPECTATORS_ALLOWED);
				si.m_numSpectators = GameLobbyData::GetSearchResultsData(session, LID_MATCHDATA_SPECTATORS_CURRENT);

#if USE_CRYLOBBY_GAMESPY && USE_REGION_FILTER
				si.m_region = GameLobbyData::GetSearchResultsData(session, LID_MATCHDATA_REGION);
#endif

				uint32 variantId = GameLobbyData::GetSearchResultsData(session, LID_MATCHDATA_VARIANT);
				bool bCustomVariant = false;
				CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
				if (pPlaylistManager)
				{
					const SGameVariant* pVariant = pPlaylistManager->GetVariant(variantId);
					if (pVariant)
					{
						si.m_gameVariantName = pVariant->m_name.c_str();
						si.m_gameVariantDisplayName = CHUDUtils::LocalizeString(pVariant->m_localName.c_str());
					}

					bCustomVariant = (variantId == pPlaylistManager->GetCustomVariant());
				}

				// Get more readable map name and game type
				if (ILocalizationManager* pLocMgr = gEnv->pSystem->GetLocalizationManager())
				{
					si.m_mapDisplayName = CHUDUtils::LocalizeString(g_pGame->GetMappedLevelName(si.m_mapDisplayName.c_str()));

					CryFixedStringT<64> tmpString;
					tmpString.Format("ui_rules_%s", si.m_gameTypeName.c_str());
					SLocalizedInfoGame outInfo;
					if (pLocMgr->GetLocalizedInfoByKey(tmpString.c_str(), outInfo))
					{
						wstring wcharstr = outInfo.swTranslatedText;
						CryStringUtils::WStrToUTF8(wcharstr, si.m_gameTypeDisplayName);
					}
				}

#if USE_CRYLOBBY_GAMESPY || USE_BLAZE_PC
				int numData = session->m_data.m_numData;
				for (int i=0; i<numData; ++i)
				{
					SCryLobbyUserData& pUserData = session->m_data.m_data[i];
					if ((pUserData.m_id == LID_MATCHDATA_OFFICIAL))
					{
						CRY_ASSERT(pUserData.m_type == eCLUDT_Int32);
						if (pUserData.m_type == eCLUDT_Int32)
						{
							si.m_official = (pUserData.m_int32!=0);
						}
					}
				}

				si.m_ranked = (!si.m_reqPassword && !bCustomVariant);
				si.m_sessionFavouriteKeyId = persistedGameId;
#endif

				// FIXME :
				//   Make server id unique in some other way....
				si.m_serverId     = (int)(TRUNCATE_PTR)session->m_id.get(); // for lack of unique ids deref the pointer location of the server. This is the id that gets sent to flash...
				si.m_sessionId    = session->m_id;
				si.m_ping         = session->m_ping;

				if (m_bFavouriteIdSearch)
				{
#if IMPLEMENT_PC_BLADES
					if (si.m_sessionFavouriteKeyId.IsValid())
					{
						g_pGame->GetGameServerLists()->ServerFound(si, m_currentFavouriteIdSearchType, si.m_sessionFavouriteKeyId);

						// Mark server as found
						for (uint32 i = 0; i < m_numSearchFavouriteIds; ++i)
						{
							if (m_searchFavouriteIds[i] == si.m_sessionFavouriteKeyId)
							{
								m_searchFavouriteIds[i] = SPersistentGameId();
								break;
							}
						}
					}
#endif
				}
				else
				{
					mpMenuHub->AddServer(CUIServerList::eSLDT_All, si);
				}
			}
		}
	}
	else if (error != eCLE_SuccessUnreachable)
	{
		CryLog("CGameBrowser search for sessions error %d", (int)error);
		//CGameLobby::ShowErrorDialog(error, NULL, NULL, NULL);
	}

	if ((error != eCLE_SuccessContinue) && (error != eCLE_SuccessUnreachable))
	{
		CryLog("CCGameBrowser::MatchmakingSessionSearchCallback DONE");

		m_searchingTask = CryLobbyInvalidTaskID;
		FinishedSearch(true, !m_bFavouriteIdSearch); // FavouriteId might start another search after this one has finished
	}
}

//-------------------------------------------------------------------------
// static
void CGameBrowser::InitLobbyServiceType()
{
	// Setup the default lobby service. 
	ECryLobbyService defaultLobbyService = eCLS_LAN;

#if USE_BLAZE
	if (gEnv->IsDedicated())
	{
		if ( g_pGameCVars && (g_pGameCVars->g_useOnlineServiceForDedicated))
		{
			defaultLobbyService = eCLS_Online;
		}
	}
	else
	{
		defaultLobbyService = eCLS_Online;									// We support leaderboards so must use online by default to ensure stats are posted correctly
	}
#endif

#if !defined(_RELEASE) || defined(PERFORMANCE_BUILD)
	if (g_pGameCVars && g_pGameCVars->net_initLobbyServiceToLan)
	{
		defaultLobbyService = eCLS_LAN;
	}
#endif

	CGameLobby::SetLobbyService(defaultLobbyService);

#if USE_BLAZE
	if (defaultLobbyService == eCLS_Online)
	{
		if(ICryLobby *pLobby = gEnv->pLobby )
		{
			if(ICryLobbyService *pLobbyService = pLobby->GetLobbyService(eCLS_Online))
			{
				if(ICrysis3Lobby *pCrysis3Lobby = pLobbyService->GetCrysis3Lobby())
				{
					if(ICrysis3MatchMaking *pC3MatchMaking = pCrysis3Lobby->GetCrysis3MatchMaking())
					{
						pC3MatchMaking->SetGameProtocolVersion(GameLobbyData::GetVersion());			
					}
				}
			}
		}	
	}
#endif
}

#if IMPLEMENT_PC_BLADES
void CGameBrowser::StartFavouriteIdSearch( const CGameServerLists::EGameServerLists serverList, SPersistentGameId *pFavouriteIds, uint32 numFavouriteIds )
{
	CRY_ASSERT(numFavouriteIds <= CGameServerLists::k_maxServersStoredInList);
	numFavouriteIds = MIN(numFavouriteIds, CGameServerLists::k_maxServersStoredInList);
	if (numFavouriteIds <= CGameServerLists::k_maxServersStoredInList)
	{

		for (uint32 i=0; i<numFavouriteIds; ++i)
		{
			m_searchFavouriteIds[i] = pFavouriteIds[i];
		}

		for (uint32 i = numFavouriteIds; i < CGameServerLists::k_maxServersStoredInList; ++ i)
		{
			m_searchFavouriteIds[i] = SPersistentGameId();
		}
		
		m_numSearchFavouriteIds = numFavouriteIds;

		if (!CanStartSearch())
		{
			CryLog("[UI] Delayed Searching for favId sessions");
			SetDelayedSearchType(eDST_FavouriteId);

			if (CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub())
			{
				pMPMenu->StartSearching(GetServerListType(m_currentFavouriteIdSearchType));
			}
		}
		else
		{
			if (DoFavouriteIdSearch())
			{
				m_currentFavouriteIdSearchType = serverList;

				if (CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub())
				{
					pMPMenu->StartSearching(GetServerListType(m_currentFavouriteIdSearchType));
				}
			}
		}
	}
}
#endif

//-------------------------------------------------------------------------
bool CGameBrowser::DoFavouriteIdSearch()
{
	CryLog("[UI] DoFavouriteIdSearch");

	bool bResult = false;

#if IMPLEMENT_PC_BLADES
	if ((m_numSearchFavouriteIds > 0) && (gEnv->pLobby->GetLobbyServiceType() == eCLS_Online))
	{
		ICrysis3MatchMaking *pC3MatchMaking = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby()->GetCrysis3MatchMaking();
		ECryLobbyError result = pC3MatchMaking->SessionPersistentIdsSearch(m_searchFavouriteIds, m_numSearchFavouriteIds, &m_searchingTask, CGameBrowser::FavouriteSessionSearchCallback, this);
		m_bFavouriteIdSearch = true;

		CryLog("CCGameBrowser::DoFavouriteIdSearch result=%u, taskId=%u", result, m_searchingTask);
		if (result == eCLE_Success)
		{
			bResult = true;

			if (CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub())
			{
				pMPMenu->StartSearching(GetServerListType(m_currentFavouriteIdSearchType));
			}
		}
		else
		{
			m_searchingTask = CryLobbyInvalidTaskID;
		}
	}
#endif

	return bResult;
}

void CGameBrowser::SetDelayedSearchType( EDelayedSearchType searchType )
{
	switch (m_delayedSearchType)
	{
	case eDST_Full:
		if (CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub())
		{
			pMPMenu->SearchComplete(CUIServerList::eSLDT_All);
		}
		break;
	case eDST_FavouriteId:
		if (CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub())
		{
#if IMPLEMENT_PC_BLADES
			pMPMenu->SearchComplete(GetServerListType(m_currentFavouriteIdSearchType));
#else
			pMPMenu->SearchComplete(CUIServerList::eSLDT_All);
#endif
		}
		break;
	}

	m_delayedSearchType = searchType;
}

#if USE_CRYLOBBY_GAMESPY

void* CGameBrowser::ObfuscateGameSpyTitle()
{
	//#define GAMESPY_TITLE		( "capricorn" )
	static char buffer[10] = {0};
	strcpy(buffer, "ca");
	strcat(buffer, "p");
	strcat(buffer, "ric");
	strcat(buffer, "or");
	strcat(buffer, "n");
	return (void*)buffer;
}

void* CGameBrowser::ObfuscateGameSpySecretKey()
{
	//#define GAMESPY_SECRETKEY	( "8TTq4M" )
	static char buffer[7] = {0};
	strcpy(buffer, "8T");
	strcat(buffer, "T");
	strcat(buffer, "q");
	strcat(buffer, "4");
	strcat(buffer, "M");
	return (void*)buffer;
}


void CGameBrowser::SetCatalog( CGameBrowser::EGameSpyCatalogCurrency catalog )
{
	if( catalog != m_currentCatalog && catalog < NUM_CATALOGS )
	{
		m_currentCatalog = catalog;
		m_catalogChanged = true;
	}
}

#endif // USE_CRYLOBBY_GAMESPY
