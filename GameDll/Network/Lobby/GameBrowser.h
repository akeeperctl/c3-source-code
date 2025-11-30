#ifndef ___GAME_BROWSER_H___
#define ___GAME_BROWSER_H___

#include "CheatProtection.h"
#include "ICryLobby.h"
#include "ICryMatchMaking.h"
#include "GameMechanismManager/GameMechanismBase.h"

#if IMPLEMENT_PC_BLADES
#include "Network/Lobby/GameServerLists.h"
#endif


#define MAX_PRESENCE_STRING_SIZE 63
#define MATCHMAKING_SESSION_PASSWORD_MAX_LENGTH (32)

#if defined( DEDICATED_SERVER )
#define GAMESPY_DEDI_VERSION	( 1 )
#endif

#if ! defined(RELEASE)
#define USE_SESSION_SEARCH_SIMULATOR
#endif

//////////////////////////////////////////////////////////////////////////
//Pre-declarations
class CSessionSearchSimulator;
struct SCrysis3PersistentGameIdSearchResult;
struct SPersistentGameId;

class CGameBrowser
{
public :

#if USE_CRYLOBBY_GAMESPY
	enum EGameSpyCatalogCurrency
	{
		eGSCC_DEFAULT = 0,
		eGSCC_EURO = 1,
		eGSCC_GBP = 2,
		eGSCC_USD = 3
	};
#endif //USE_CRYLOBBY_GAMESPY

	CGameBrowser();
	~CGameBrowser();
	void Init( void );
	void StartSearchingForServers();
	ECryLobbyError StartSearchingForServers(SCrySessionSearchParam* param, CryMatchmakingSessionSearchCallback cb, void* cbArg);
	void FinishedSearch(bool feedback, bool finishedSearch);

	void Update(const float dt);

	const ENatType GetNatType() const;
	const char * GetNatTypeString() const;

	// Callback (public as also used by CGame in SP)
	static void ConfigurationCallback(ECryLobbyService service, SConfigurationParams *requestedParams, uint32 paramCount);
	CHEAT_PROTECTION_EXPORT static void InitialiseCallback(ECryLobbyService service, ECryLobbyError error, void* arg);

	static void InitLobbyServiceType();

#if IMPLEMENT_PC_BLADES
	void StartFavouriteIdSearch( const CGameServerLists::EGameServerLists serverList, SPersistentGameId *pFavouriteIds, uint32 numFavouriteIds );
#endif

#if USE_CRYLOBBY_GAMESPY
	void SetCatalog( EGameSpyCatalogCurrency catalog );
	bool CatalogChanged() { return m_catalogChanged; }
#endif

protected:
	enum EDelayedSearchType
	{
		eDST_None = 0,
		eDST_Full,
		eDST_FavouriteId
	};

	bool DoFavouriteIdSearch();
	bool CanStartSearch();

#if defined(USE_SESSION_SEARCH_SIMULATOR)
	CSessionSearchSimulator* m_pSessionSearchSimulator;
#endif //defined(USE_SESSION_SEARCH_SIMULATOR)

	ENatType m_NatType;
	CryLobbyTaskID m_searchingTask;
	EDelayedSearchType m_delayedSearchType;
	
#if IMPLEMENT_PC_BLADES
	SPersistentGameId m_searchFavouriteIds[CGameServerLists::k_maxServersStoredInList];
	uint32 m_numSearchFavouriteIds;

	CGameServerLists::EGameServerLists m_currentFavouriteIdSearchType;
#endif

	float m_lastSearchTime;

	bool m_bFavouriteIdSearch;
	bool m_bSearchCancelled;

#if USE_CRYLOBBY_GAMESPY
	bool m_catalogChanged;
	uint32 m_currentCatalog;
#endif //USE_CRYLOBBY_GAMESPY

	void SetNatType(ENatType natType) { m_NatType = natType; }

	// Callbacks
	static void GetNatTypeCallback(UCryLobbyEventData eventData, void *userParam);
	static void MatchmakingSessionSearchCallback(CryLobbyTaskID taskID, ECryLobbyError error, SCrySessionSearchResult* session, void* arg);
	static void FavouriteSessionSearchCallback(CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3PersistentGameIdSearchResult* session, void* arg);

private:
	void OnSessionSearchCallback(CryLobbyTaskID taskID, ECryLobbyError error, SCrySessionSearchResult* session, const SPersistentGameId &persistedGameId);

	void SetDelayedSearchType(EDelayedSearchType searchType);

#if defined(PS3)
	static void GetXMBString(const char* str, SCryLobbyXMBString*);
#endif

#if USE_CRYLOBBY_GAMESPY
	static void* ObfuscateGameSpyTitle();
	static void* ObfuscateGameSpySecretKey();
#endif

#if defined(PS3) || defined(ORBIS) || USE_STEAM
	static const char* GetGameModeStringFromId(int32 id);
	static const char* GetMapStringFromId(int32 id);
	static void LocalisePresenceString(CryFixedStringT<MAX_PRESENCE_STRING_SIZE> &out, const char* stringId);
	static void LocaliseInGamePresenceString(CryFixedStringT<MAX_PRESENCE_STRING_SIZE> &out, const char* stringId, const int32 gameModeId, const int32 mapId);
	static bool CreatePresenceString(CryFixedStringT<MAX_PRESENCE_STRING_SIZE> &out, SCryLobbyUserData *pData, uint32 numData);

public:
	static void UnpackRecievedInGamePresenceString(CryFixedStringT<MAX_PRESENCE_STRING_SIZE> &out, const CryFixedStringT<MAX_PRESENCE_STRING_SIZE>& inString);
#endif
};

#endif // ___GAME_LOBBY_H___
