/******************************************************************************
** GameLobbyData.h
******************************************************************************/

#ifndef __GAMELOBBYDATA_H__
#define __GAMELOBBYDATA_H__

#include "AutoEnum.h"

//------------
// LOBBY DATA
//------------

#if defined(XENON)

//The chosen way to include auto-generated XLast information (needs to link against XenonLauncher and GameDll)
#include "../../../XenonLauncher/XLast/Crysis3.spa.h"

enum ELOBBYIDS
{
	LID_MATCHDATA_GAMEMODE = PROPERTY_MATCHDATA_GAMEMODE,
	LID_MATCHDATA_MAP = PROPERTY_MATCHDATA_MAP,
	LID_MATCHDATA_ACTIVE = PROPERTY_MATCHDATA_ACTIVE,
	LID_MATCHDATA_VERSION = PROPERTY_MATCHDATA_VERSION,
	LID_MATCHDATA_REQUIRED_DLCS = PROPERTY_MATCHDATA_REQUIRED_DLCS,
	LID_MATCHDATA_PLAYLIST = PROPERTY_MATCHDATA_PLAYLIST,
	LID_MATCHDATA_VARIANT = PROPERTY_MATCHDATA_VARIANT,
	LID_MATCHDATA_SKILL = PROPERTY_MATCHDATA_SKILL,
	LID_MATCHDATA_LANGUAGE = PROPERTY_MATCHDATA_LANGUAGE,
	LID_MATCHDATA_COUNTRY = PROPERTY_MATCHDATA_COUNTRY,
	LID_MATCHDATA_SPECTATORS_ALLOWED = 9998,
	LID_MATCHDATA_SPECTATORS_CURRENT = 9999,
};

#define REQUIRED_SESSIONS_QUERY SESSION_MATCH_QUERY_MATCHMAKING_QUERY_1
#define FIND_GAME_SESSION_QUERY SESSION_MATCH_QUERY_MATCHMAKING_FIND_QUERY
#define FIND_GAME_SESSION_QUERY_WC SESSION_MATCH_QUERY_MATCHMAKING_FIND_QUERY_WC
#define REQUIRED_SESSIONS_SEARCH_PARAM	X_CONTEXT_GAME_MODE

// rich presence

#define RICHPRESENCE_ID					X_CONTEXT_PRESENCE

#define RICHPRESENCE_GAMEPLAY		CONTEXT_PRESENCE_GAMEPLAY        
#define RICHPRESENCE_LOBBY			CONTEXT_PRESENCE_LOBBY
#define RICHPRESENCE_FRONTEND		CONTEXT_PRESENCE_FRONTEND
#define RICHPRESENCE_SINGLEPLAYER	CONTEXT_PRESENCE_SINGLEPLAYER
#define RICHPRESENCE_IDLE			CONTEXT_PRESENCE_IDLE
#define RICHPRESENCE_SHOWROOM		CONTEXT_PRESENCE_SHOWROOM

#define RICHPRESENCE_GAMEMODES	CONTEXT_GAMEMODES
#define RICHPRESENCE_MAPS				CONTEXT_MAPS	                       

#elif defined(PS3) || defined(ORBIS)

// PS3/PS4 Note : There are only 8 uint32 attribute fields on PSN, everything else must be packed into 1 of 2 binary attribute fields which
//						are 256 bytes each. If filtering is to be required make sure items you want to filter by are in the 8 uint32 fields.
//						To put it another way, the first 8 eCSUDT_Int32 values registered will be allocated to the 8 searchable uint32 fields,
//						all other data will be placed into binary data and not be able to be filtered!


// Ids
enum ELOBBYIDS
{
	LID_MATCHDATA_GAMEMODE = 0,
	LID_MATCHDATA_MAP,
	LID_MATCHDATA_ACTIVE,
	LID_MATCHDATA_VERSION,
	LID_MATCHDATA_REQUIRED_DLCS,
	LID_MATCHDATA_PLAYLIST,
	LID_MATCHDATA_VARIANT,
	LID_MATCHDATA_SKILL,
	LID_MATCHDATA_LANGUAGE,
	LID_MATCHDATA_COUNTRY,
	LID_MATCHDATA_SPECTATORS_ALLOWED,
	LID_MATCHDATA_SPECTATORS_CURRENT,
};

#define REQUIRED_SESSIONS_QUERY	0
#define FIND_GAME_SESSION_QUERY 0
#define FIND_GAME_SESSION_QUERY_WC 0
#define REQUIRED_SESSIONS_SEARCH_PARAM	0

// Rich presence string
#define RICHPRESENCE_ID					0

// Types of rich presence we can have
#define RICHPRESENCE_GAMEPLAY		0        
#define RICHPRESENCE_LOBBY			1
#define RICHPRESENCE_FRONTEND		2
#define RICHPRESENCE_SINGLEPLAYER	3
#define RICHPRESENCE_IDLE			4
#define RICHPRESENCE_SHOWROOM		5

// Rich presence string params
#define RICHPRESENCE_GAMEMODES	0
#define RICHPRESENCE_MAPS				1

// These string ids need to match those found in Scripts/Network/RichPresence.xml

// Rich presence strings, game mode
#define RICHPRESENCE_GAMEMODES_INSTANTACTION			0   
#define RICHPRESENCE_GAMEMODES_TEAMINSTANTACTION	1
#define RICHPRESENCE_GAMEMODES_ASSAULT						2          
#define RICHPRESENCE_GAMEMODES_CAPTURETHEFLAG			3
#define RICHPRESENCE_GAMEMODES_EXTRACTION					4
#define RICHPRESENCE_GAMEMODES_CRASHSITE					5
#define RICHPRESENCE_GAMEMODES_ALLORNOTHING				6
#define	RICHPRESENCE_GAMEMODES_BOMBTHEBASE				7
#define RICHPRESENCE_GAMEMODES_POWERSTRUGGLE			8
#define RICHPRESENCE_GAMEMODES_GLADIATOR				9

// Rich presence strings for maps
#define RICHPRESENCE_MAPS_ROOFTOPGARDENS    0
#define RICHPRESENCE_MAPS_MUSEUM            1
#define RICHPRESENCE_MAPS_AIRPORT           2
#define RICHPRESENCE_MAPS_DAM               3
#define RICHPRESENCE_MAPS_BRIDGE            4
#define RICHPRESENCE_MAPS_CANYON            5
#define RICHPRESENCE_MAPS_RIVER             6
#define RICHPRESENCE_MAPS_SWAMP             7
#define RICHPRESENCE_MAPS_CAVES             8
#define RICHPRESENCE_MAPS_FIELDS            9
#define RICHPRESENCE_MAPS_POWERPLANT        10
#define RICHPRESENCE_MAPS_TANKER            11
#define RICHPRESENCE_MAPS_DLC_1_MAP_1       12
#define RICHPRESENCE_MAPS_DLC_1_MAP_2       13
#define RICHPRESENCE_MAPS_DLC_1_MAP_3       14
#define RICHPRESENCE_MAPS_DLC_1_MAP_4       15

#elif USE_CRYLOBBY_GAMESPY

// ELOBBYIDS that map to predefined GameSpy keys should be defined to be equal
// to one of the eCGSK_*Key constants between eCGSK_FirstGameSpyUsedKey and
// eCGSK_LastGameSpyUsedKey. Other ELOBBYIDS should have values in the range
// eCGSK_FirstGameReservedKey to eCGSK_LastGameReservedKey.

// Ids
enum ELOBBYIDS
{
	LID_MATCHDATA_GAMEMODE,
	LID_MATCHDATA_MAP,
	LID_MATCHDATA_ACTIVE,
	LID_MATCHDATA_VERSION,
	LID_MATCHDATA_REQUIRED_DLCS,
	LID_MATCHDATA_PLAYLIST,
	LID_MATCHDATA_VARIANT,
	LID_MATCHDATA_SKILL,
	LID_MATCHDATA_LANGUAGE,
	LID_MATCHDATA_OFFICIAL,
	LID_MATCHDATA_REGION,
	LID_MATCHDATA_FAVOURITE_ID,
	LID_MATCHDATA_SPECTATORS_ALLOWED,
	LID_MATCHDATA_SPECTATORS_CURRENT
};

// Names for GameSpy keys.
#define GAMESPY_KEYNAME_MATCHDATA_GAMEMODE	"gt"
#define GAMESPY_KEYNAME_MATCHDATA_MAP	"mn"
#define GAMESPY_KEYNAME_MATCHDATA_ACTIVE	"a"
#define GAMESPY_KEYNAME_MATCHDATA_VERSION	"gv"
#define GAMESPY_KEYNAME_MATCHDATA_REQUIRED_DLCS		"d"
#define GAMESPY_KEYNAME_MATCHDATA_PLAYLIST	"p"
#define GAMESPY_KEYNAME_MATCHDATA_VARIANT	"v"
#define GAMESPY_KEYNAME_MATCHDATA_SKILL	"s"
#define GAMESPY_KEYNAME_MATCHDATA_LANGUAGE "l"
#define GAMESPY_KEYNAME_MATCHDATA_OFFICIAL "o"
#define GAMESPY_KEYNAME_MATCHDATA_REGION "rg"
#define GAMESPY_KEYNAME_MATCHDATA_FAVOURITE_ID "fi"


#define REQUIRED_SESSIONS_QUERY	0
#define FIND_GAME_SESSION_QUERY 0
#define REQUIRED_SESSIONS_SEARCH_PARAM	0

// Rich presence string
#define RICHPRESENCE_ID					0

// Types of rich presence we can have
#define RICHPRESENCE_GAMEPLAY		0        
#define RICHPRESENCE_LOBBY			1
#define RICHPRESENCE_FRONTEND		2
#define RICHPRESENCE_SINGLEPLAYER	3
#define RICHPRESENCE_IDLE			4
#define RICHPRESENCE_SHOWROOM		5

// Rich presence string params
#define RICHPRESENCE_GAMEMODES	0
#define RICHPRESENCE_MAPS				1

// These string ids need to match those found in Scripts/Network/RichPresence.xml

// Rich presence strings, game mode
#define RICHPRESENCE_GAMEMODES_INSTANTACTION        0   
#define RICHPRESENCE_GAMEMODES_TEAMINSTANTACTION    1
#define RICHPRESENCE_GAMEMODES_ASSAULT              2          
#define RICHPRESENCE_GAMEMODES_CAPTURETHEFLAG       3
#define RICHPRESENCE_GAMEMODES_EXTRACTION           4
#define RICHPRESENCE_GAMEMODES_CRASHSITE            5
#define RICHPRESENCE_GAMEMODES_ALLORNOTHING         6
#define	RICHPRESENCE_GAMEMODES_BOMBTHEBASE          7
#define RICHPRESENCE_GAMEMODES_POWERSTRUGGLE        8
#define RICHPRESENCE_GAMEMODES_GLADIATOR            9

// Rich presence strings for maps
#define RICHPRESENCE_MAPS_ROOFTOPGARDENS    0
#define RICHPRESENCE_MAPS_MUSEUM            1
#define RICHPRESENCE_MAPS_AIRPORT           2
#define RICHPRESENCE_MAPS_DAM               3
#define RICHPRESENCE_MAPS_BRIDGE            4
#define RICHPRESENCE_MAPS_CANYON            5
#define RICHPRESENCE_MAPS_RIVER             6
#define RICHPRESENCE_MAPS_SWAMP             7
#define RICHPRESENCE_MAPS_CAVES             8
#define RICHPRESENCE_MAPS_FIELDS            9
#define RICHPRESENCE_MAPS_POWERPLANT        10
#define RICHPRESENCE_MAPS_TANKER            11
#define RICHPRESENCE_MAPS_DLC_1_MAP_1       12
#define RICHPRESENCE_MAPS_DLC_1_MAP_2       13
#define RICHPRESENCE_MAPS_DLC_1_MAP_3       14
#define RICHPRESENCE_MAPS_DLC_1_MAP_4       15


#else // default

// Ids
enum ELOBBYIDS
{
	LID_MATCHDATA_GAMEMODE = 0,
	LID_MATCHDATA_MAP,
	LID_MATCHDATA_ACTIVE,
	LID_MATCHDATA_VERSION,
	LID_MATCHDATA_REQUIRED_DLCS,
	LID_MATCHDATA_PLAYLIST,
	LID_MATCHDATA_VARIANT,
	LID_MATCHDATA_SKILL,
	LID_MATCHDATA_LANGUAGE,
	LID_MATCHDATA_OFFICIAL,
	LID_MATCHDATA_SPECTATORS_ALLOWED,
	LID_MATCHDATA_SPECTATORS_CURRENT,
#if USE_REGION_FILTER
	LID_MATCHDATA_REGION,
#endif
};

#define REQUIRED_SESSIONS_QUERY	0
#define FIND_GAME_SESSION_QUERY 0
#define REQUIRED_SESSIONS_SEARCH_PARAM	0

// Rich presence string
#define RICHPRESENCE_ID					0

// Types of rich presence we can have
#define RICHPRESENCE_GAMEPLAY		0        
#define RICHPRESENCE_LOBBY			1
#define RICHPRESENCE_FRONTEND		2
#define RICHPRESENCE_SINGLEPLAYER	3
#define RICHPRESENCE_IDLE			4
#define RICHPRESENCE_SHOWROOM		5

// Rich presence string params
#define RICHPRESENCE_GAMEMODES	0
#define RICHPRESENCE_MAPS				1

// Rich presence strings, game mode
#define RICHPRESENCE_GAMEMODES_INSTANTACTION        0   
#define RICHPRESENCE_GAMEMODES_TEAMINSTANTACTION    1
#define RICHPRESENCE_GAMEMODES_ASSAULT              2          
#define RICHPRESENCE_GAMEMODES_CAPTURETHEFLAG       3
#define RICHPRESENCE_GAMEMODES_EXTRACTION           4
#define RICHPRESENCE_GAMEMODES_CRASHSITE            5
#define RICHPRESENCE_GAMEMODES_ALLORNOTHING         6
#define	RICHPRESENCE_GAMEMODES_BOMBTHEBASE          7
#define RICHPRESENCE_GAMEMODES_POWERSTRUGGLE        8
#define RICHPRESENCE_GAMEMODES_GLADIATOR            9

// Rich presence strings for maps
#define RICHPRESENCE_MAPS_ROOFTOPGARDENS    0
#define RICHPRESENCE_MAPS_MUSEUM            1
#define RICHPRESENCE_MAPS_AIRPORT           2
#define RICHPRESENCE_MAPS_DAM               3
#define RICHPRESENCE_MAPS_BRIDGE            4
#define RICHPRESENCE_MAPS_CANYON            5
#define RICHPRESENCE_MAPS_RIVER             6
#define RICHPRESENCE_MAPS_SWAMP             7
#define RICHPRESENCE_MAPS_CAVES             8
#define RICHPRESENCE_MAPS_FIELDS            9
#define RICHPRESENCE_MAPS_POWERPLANT        10
#define RICHPRESENCE_MAPS_TANKER            11
#define RICHPRESENCE_MAPS_DLC_1_MAP_1       12
#define RICHPRESENCE_MAPS_DLC_1_MAP_2       13
#define RICHPRESENCE_MAPS_DLC_1_MAP_3       14
#define RICHPRESENCE_MAPS_DLC_1_MAP_4       15

#endif

#define INVALID_SESSION_FAVOURITE_ID 0	// For eLDI_FavouriteID/LID_MATCHDATA_FAVOURITE_ID

#if defined(XENON) || defined(PS3)
	#define GAMELOBBY_USE_COUNTRY_FILTERING 1
#else
	#define GAMELOBBY_USE_COUNTRY_FILTERING 0
#endif

enum ELobbyDataIndex
{
	eLDI_Gamemode = 0,
	eLDI_Version = 1,
	eLDI_Playlist = 2,
	eLDI_Variant = 3,
	eLDI_RequiredDLCs = 4,
#if USE_BLAZE_PC
	eLDI_Official = 5,
#elif USE_CRYLOBBY_GAMESPY
	eLDI_Official = 5,
	eLDI_FavouriteID = 6,
#elif GAMELOBBY_USE_COUNTRY_FILTERING
	eLDI_Country = 5,
#endif
#if USE_REGION_FILTER
	eLDI_Region,
#endif
	eLDI_Language,
	eLDI_Map,
	eLDI_Skill,
	eLDI_Active,
	eLDI_SpectatorsAllowed,
	eLDI_NumSpectators,

	eLDI_Num
};

namespace GameLobbyData
{
	extern char const * const g_sUnknownMapName;

	const uint32 ConvertGameRulesToHash(const char* gameRules);
	const char* GetGameRulesFromHash(uint32 hash, const char* unknownStr="Unknown");

	const uint32 ConvertMapToHash(const char* mapName);
	const char* GetMapFromHash(uint32 hash, const char *pUnknownStr = g_sUnknownMapName);

	const uint32 GetVersion();
	const bool IsCompatibleVersion(uint32 version);

	const uint32 GetPlaylistId();
	const uint32 GetVariantId();
	const uint32 GetGameDataPatchCRC();

#if USE_CRYLOBBY_GAMESPY || USE_BLAZE_PC
	const int GetOfficialServer();
#endif

	const int32 GetSearchResultsData(SCrySessionSearchResult* session, CryLobbyUserDataID id);
};

#endif // __GAMELOBBYDATA_H__
