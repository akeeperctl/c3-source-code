/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2010.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: UI Server List

-------------------------------------------------------------------------
History:
- 02/2010: Created by Ben Johnson

*************************************************************************/
#ifndef __UI_SERVER_LIST_H__
#define __UI_SERVER_LIST_H__

#pragma once

#include "Network/Lobby/GameLobby.h"
#include "FrontEnd/Multiplayer/ServerImageCache.h"
#include "Utility/CryHash.h"

#define MAX_DISPLAY_SERVER_ROWS 10

struct IFlashPlayer;
struct IFlashVariableObject;

class CUIServerList
#if USE_SERVER_IMAGE_CACHE
							: public IServerImageCacheListener
#endif // ~USE_CRYLOBBY_GAMESPY
{
public:
	typedef CryFixedStringT<32> TFixedString32;
	typedef CryFixedStringT<8>  TFixedString8;

	enum EServerListSortType
	{
		eSLST_None = 0,
		eSLST_Official,
		eSLST_Ranked,
		eSLST_Friends,
		eSLST_Passworded,
		eSLST_Name,
		eSLST_GameType,
		eSLST_GameVariant,
		eSLST_Map,
		eSLST_Players,
		eSLST_Ping,
	};

	enum EServerListFilterType
	{
		eSLFT_Invalid = 0,
		eSLFT_HostName,
		eSLFT_GameType,
		eSLFT_Variant,
		eSLFT_Map,
		eSLFT_Region,
		eSLFT_Ranked,
		eSLFT_Passworded,
		eSLFT_Full,
		eSLFT_Empty,
		eSLFT_Friends,
		eSLFT_Official,
		eSLFT_Ping,
	};

	enum EServerListDisplayType
	{
		eSLDT_All = 0,
		eSLDT_Favorites,
		eSLDT_Recent,
		eSLDT_Count  // Must remain last
	};

	struct SServerFilter
	{
		enum EServerCheckType
		{
			eSCT_None = 0,
			eSCT_OnlyShow,
			eSCT_OnlyDontShow,
		};

		SServerFilter()
		{
			Reset();
		}

		void Reset(bool bComplete=true)
		{
			if (bComplete)
			{
				m_hostName.clear();
			}

			m_mapName.clear();
			m_gameTypeName.clear();
			m_gameVariant.clear();
			m_ping.clear();
			m_region.clear();
			m_regionBit = eSR_All;

			m_empty = eSCT_None;
			m_full = eSCT_None;
			m_official = eSCT_None;
			m_ranked = eSCT_None;
			m_reqPassword = eSCT_None;
			m_friends = eSCT_None;
		}

		bool IsActive()
		{
			if ( (m_empty != eSCT_None)
				|| (m_full != eSCT_None)
				|| (m_official != eSCT_None)
				|| (m_ranked != eSCT_None)
				|| (m_reqPassword != eSCT_None)
				|| (m_friends != eSCT_None)
				|| (!m_hostName.empty())
				|| (!m_mapName.empty())
				|| (!m_gameTypeName.empty())
				|| (!m_gameVariant.empty())
				|| (m_regionBit && (m_regionBit != eSR_All))
				|| (!m_ping.empty()) )
			{
				return true;
			}

			return false;
		}

		void LoadFromProfile();
		void SaveToProfile();

		TFixedString32    m_hostName;
		TFixedString32    m_mapName;
		TFixedString32		m_gameTypeName;
		TFixedString32    m_gameVariant;
		TFixedString32		m_region;

		TFixedString8			m_ping;

		int								m_regionBit;

		EServerCheckType	m_empty;
		EServerCheckType	m_full;
		EServerCheckType	m_official;
		EServerCheckType	m_ranked;
		EServerCheckType	m_reqPassword;
		EServerCheckType	m_friends;
	};


	struct SServerInfo 
	{
		SServerInfo():
			m_numPlayers(0),
			m_maxPlayers(0),
			m_region(0),
			m_ping(-1),
			m_maxSpectators(0),
			m_numSpectators(0),
			m_serverId(-1),
			m_sessionId(CrySessionInvalidID),
			m_official(false),
			m_ranked(false),
			m_reqPassword(false),
			m_friends(false)
			{	}

		bool IsFull() const { return (m_numPlayers == m_maxPlayers); }
		bool IsEmpty() const { return (m_numPlayers == 0); }

		TFixedString32    m_hostName;
		TFixedString32    m_mapName;
		TFixedString32    m_mapDisplayName;
		TFixedString32		m_gameTypeName;
		TFixedString32		m_gameTypeDisplayName;
		TFixedString32    m_gameVariantName;
		TFixedString32    m_gameVariantDisplayName;
		TFixedString32    m_gameVersion;

		int				m_numPlayers;
		int				m_maxPlayers;
		int				m_region;
		int       m_ping;
		int				m_maxSpectators;
		int				m_numSpectators;

		int       m_serverId;
		SPersistentGameId		m_sessionFavouriteKeyId;
		CrySessionID  m_sessionId;

		bool			m_official;
		bool			m_ranked;
		bool			m_reqPassword;
		bool			m_friends;
	};

public:
	CUIServerList();
	virtual ~CUIServerList();

	const CUIServerList::SServerInfo* GetServerInfo(const int index) const;

	void AddServer(EServerListDisplayType serverType, const CUIServerList::SServerInfo &serverInfo, IFlashPlayer *pFlashPlayer);
	void ServerRequiresPassword(CrySessionID sessionId, IFlashPlayer *pFlashPlayer);

	void FailedGettingExtendedDetails(IFlashPlayer *pFlashPlayer);

  void ClearServerList(IFlashPlayer *pFlashPlayer, bool bVisualOnly);
  void JoinServer(uint32 serverIdx);

	void StartSearching(EServerListDisplayType searchType, IFlashPlayer *pFlashPlayer);
	void SearchComplete(EServerListDisplayType searchType, IFlashPlayer *pFlashPlayer);

	const uint32 GetStartIndex() const { return m_startIndex; }
	void ServerSelected(const int serverIndex) { m_currentSelectedServerIndex = serverIndex; m_currentSelectedServerValid = true; }
	void SetStartIndex(const uint32 startIndex);
	void SetSortType(const char* sortType, bool sortAscending);
	void SetFilterString(const char* filterString);
	void ResetFilters(bool bComplete=true);
	void RefreshServers(bool bForce);

	void SetDisplayType(const char *displayTypeName);
	const char* GetDisplayTypeByName() const;
	void SetCurrentConnectToServer(int serverIndex) { m_currentConnectToServerIdx = serverIndex; }
	int GetCurrentConnectToServer() const { return m_currentConnectToServerIdx; }

	void EnterScreen(IFlashPlayer *pFlashPlayer);
	void LeaveScreen(IFlashPlayer *pFlashPlayer);

#if IMPLEMENT_PC_BLADES
	void AddToFavourites(IFlashPlayer *pFlashPlayer);
	void RemoveFromFavourites(IFlashPlayer *pFlashPlayer);
#endif
	void OpenExtendedInfoPopUp(IFlashPlayer *pFlashPlayer);
	void ClosedExtendedInfoPopUp(IFlashPlayer *pFlashPlayer);
	void UpdateExtendedInfoPopUp(IFlashPlayer *pFlashPlayer, SDetailedServerInfo* pDetails);

	void UpdateServerList(IFlashPlayer *pFlashPlayer);
	void Update(float frameTime);

	bool SetServerFilterData(EServerListFilterType type, const char* stringData);
	bool SetServerFilterData(EServerListFilterType type, int intData);
	const char* GetServerFilterDataString(EServerListFilterType type) const;
	int GetServerFilterDataInt(EServerListFilterType type) const;

	CUIServerList::EServerListFilterType GetFilterTypeByName(const char* name);

#if USE_SERVER_IMAGE_CACHE
	//IServerImageCacheListener
	virtual void ServerImageDownloaded(CryHashStringId urlHash, CryFixedStringT<DETAILED_SESSION_INFO_URL_SIZE> URLString);
	virtual void ServerImageFailedToDownload(CryHashStringId urlHash) {}
	//~IServerImageCacheListener
#endif

private:

	typedef std::vector<CUIServerList::SServerInfo> TAllServers;
	typedef std::vector<uint32> TDisplayedServers;

	struct SSortServers
	{
		enum ESortResult
		{
			eSR_Same,
			eSR_Greater,
			eSR_Less,
		};

		const TAllServers* m_allServers;
		const bool m_sortAscending;
		const bool m_previousSortAscending;
		const EServerListSortType m_sortType;
		const EServerListSortType m_previousSortType;

		SSortServers(const TAllServers* allServers, bool sortAscending, EServerListSortType sortType, bool previousSortAscending, EServerListSortType previousSortType) : m_allServers(allServers), m_sortAscending(sortAscending), m_sortType(sortType), m_previousSortAscending(previousSortAscending), m_previousSortType(previousSortType) {}

		ESortResult StringCompare(const char* string1, const char* string2, const bool sortAscending) const;
		ESortResult StringCompare(const char* string1, const char* string2, const bool sortAscending, int length1, int length2, bool bIgnoreCase) const;
		ESortResult GetSortResult(EServerListSortType sortType, const bool sortAscending, const CUIServerList::SServerInfo& elem1, const CUIServerList::SServerInfo& elem2) const;
		bool operator()(uint32 lhs, uint32 rhs) const;
	};

	void UpdateDisplayServers();
	void SortServers();
	void SetTotalNumServers(IFlashPlayer *pFlashPlayer);

#ifndef _RELEASE
	void AddDummyServers_Debug(const uint32 numServers, IFlashPlayer *pFlashPlayer);
#endif

#if IMPLEMENT_PC_BLADES
	static void GetPersistentIdCallback(CryLobbyTaskID taskID, ECryLobbyError error, SPersistentGameId persistentId, void *pArg);
	void OnGetPersistentIdCallback(CryLobbyTaskID taskID, ECryLobbyError error, SPersistentGameId persistentId);
#endif

	TAllServers					m_allServers[eSLDT_Count];
	TDisplayedServers		m_displayedServers;

	SServerFilter m_serverFilter;

	IFlashVariableObject* m_displayRows[MAX_DISPLAY_SERVER_ROWS];
	IFlashVariableObject* m_scrollObject;

	int m_currentConnectToServerIdx;
	int m_currentSelectedServerIndex;
	uint32 m_startIndex;
	
	EServerListSortType	m_sortType;
	EServerListSortType	m_previousSortType;
	EServerListDisplayType m_displayType;

	CrySessionID m_pendingRequestedSessionId;
	CryLobbyTaskID m_taskId;

	float m_lastUpdateTime;
	bool	m_displayUpdate;	// Whether a display update is required
	bool	m_sortAscending;
	bool	m_previousSortAscending;
	bool	m_currentSelectedServerValid;

	bool	m_bInfoPopUpOpen;
	bool	m_bHasRequestedFullList;
	bool	m_bSearchInProgressOrQueued[eSLDT_Count];
	bool	m_bSearchSpinnerActive;

#ifndef _RELEASE
	float m_updateTimer;	// Debug update timer used to populating random servers
#endif

	static TKeyValuePair<CUIServerList::EServerListSortType,const char*> s_serverListSortTypeStrings[];
	static TKeyValuePair<CUIServerList::EServerListFilterType,const char*> s_serverListFilterTypeStrings[];
	static TKeyValuePair<CUIServerList::EServerListDisplayType,const char*>	s_serverListDisplayTypeStrings[];
};
#endif /*__UI_SERVER_LIST_H__*/
