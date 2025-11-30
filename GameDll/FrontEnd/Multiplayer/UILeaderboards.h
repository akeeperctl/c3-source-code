/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2010.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: UI Leaderboards

-------------------------------------------------------------------------
History:
- 03/2010: Created by Ben Johnson

*************************************************************************/

#ifndef __UI_LEADERBOARDS_H__
#define __UI_LEADERBOARDS_H__

#pragma once

struct IFlashPlayer;
#include <ICryLobby.h>
#include <ICryStats.h>
#include <ICryFriends.h>
#include <CryFixedArray.h>
#include "Dogtag.h"

#include "FrontEnd/FrontEndPopUpMenu.h"

#if USE_BLAZE
#define LEADERBOARD_PLATFORM 1
#else
#define LEADERBOARD_PLATFORM 0
#endif

#if LEADERBOARD_PLATFORM

enum ELeaderboards
{
	eLB_Start = 0,

	eLB_XP = 0,
	eLB_Kills = 1,
	eLB_Accuracy = 2,
	eLB_Wins = 3,
	eLB_SkillKills = 4,

	eLB_Num = 5
};

//eLB_XP
enum EXPColumnLeaderboards
{
	eXPCL_Invalid = -1,

	eXPCL_TimePlayed = 0,
	eXPCL_GamesPlayed = 1,
	eXPCL_Dogtag = 2,

	eXPCL_num = 3
};

//eLB_Kills
enum EKillsColumnLeaderboards
{
	eKCL_Invalid = -1,

	eKCL_Deaths = 0,
	eKCL_Assist = 1,
	eKCL_Ratio = 2,
	eKCL_Streak = 3,
	eKCL_Dogtag = 4,

	eKCL_num = 5
};

//eLB_Accuracy
enum EAccuracyColumnLeaderboards
{
	eACL_Invalid = -1,

	eACL_ShotsFired = 0,
	eACL_ShotsHit = 1,
	eACL_ShotsMissed = 2,
	eACL_Headshots = 3,
	eACL_Dogtag = 4,

	eACL_num = 5
};

//eLB_Wins
enum EWinsColumnLeaderboards
{
	eWCL_Invalid = -1,

	eWCL_Losses = 0,
	eWCL_MVP = 1,
	eWCL_Ratio = 2,
	eWCL_Streak = 3,
	eWCL_Dogtag = 4,

	eWCL_num = 5
};

//eLB_SkillKills
enum ESkillKillsColumnLeaderboards
{
	eSKCL_Invalid = -1,

	eSKCL_Kills = 0,
	eSKCL_Dogtags = 1,
	eSKCL_SkillKillRatio = 2,
	eSKCL_Dogtag = 3,

	eSKCL_num = 4
};
#endif

struct SCryStatsLeaderBoardReadResult;

class CUILeaderboards
{
public:
	CUILeaderboards();
	~CUILeaderboards();

	void EnterLeaderboard( bool goingForward );

	void LeaveLeaderboard();

	void Update(float dt);

#ifndef _RELEASE
	void ReadFromLeaderboards();
#endif

	void SetEntriesSize(int num) { m_numEntries = num; }

	void GetLocalUserLeaderboard();
	void MoveToLocalUser();
	void MoveTopLeaderboard();
	void MoveLeaderboard(bool up);
	void GetNextLeaderboardType(bool previous);
	void SetLeaderboardType(int leaderboardIdx);
	void RequestStatsLeaderboard();	// Request leaderboard used for operative status stats
	void PlayerHighlighted(int leaderboardIdx);

	void ToggleFriendsFilter();
	void ShowGamercard(int index);
	void GetDogtagInfo(int index, CDogtag::STagInfo &dogtagInfo);
	void GetCurrentLeaderboardStats(int *outWorldRank, int *outPlacing, int *outFriends) { *outWorldRank = m_statsWorldRank; *outPlacing = m_statsFriendsPlace; *outFriends = m_statsFriendsTotal; }

	CryUserID GetUserIdFromLeaderboardIndex(int index);
	const char * GetUserNameFromLeaderboardIndex(int index) const;

#if FE_POPUPMENU_ENABLED
	void CreatePCPopup(int index);
	void ShowPCPopup();
#endif

private:

	typedef CryFixedStringT<64> TFixedString64;
	typedef CryFixedStringT<32> TFixedString32;
	typedef CryFixedStringT<16> TFixedString16;
	typedef CryFixedStringT<8> TFixedString8;
	typedef CryFixedStringT<4> TFixedString4;

#if !defined(XENON) && !defined(PS3)
	static const int kNumLeaderboardRequestResults = 64;
#else
	static const int kNumLeaderboardRequestResults = 10;
#endif
	static const int kMaxFriendResults = 100;
	static const int kMaxLeaderboardResults = kMaxFriendResults + 1;
	static const int kMaxLeaderboardColumns = 5;

	struct SLeaderboardResultsRow
	{
		SLeaderboardResultsRow() {}

		SCryStatsLeaderBoardReadRow resultsRow;
		SCryStatsLeaderBoardUserColumn userColumns[kMaxLeaderboardColumns]; // Pointers in SCryStatsLeaderBoardReadRow point here
	};

	typedef CryFixedArray<SLeaderboardResultsRow, kMaxLeaderboardResults> TLeaderboardResultsArray;
	typedef CryFixedArray<SFriendInfo, kMaxFriendResults> TFriendsArray;

	enum ELeaderboardRequestType
	{
		eLRT_None = 0,
		eLRT_LocalUser,
		eLRT_Users,
		eLRT_RangeTop,
		eLRT_RangeUp,
		eLRT_RangeDown,
	};

	struct SLeaderboardEntry
	{
		SLeaderboardEntry() : m_index(0), m_rank(0), m_iconRank(0), m_reincarnations(0), m_name(0), m_isLocal(false) { }

		const static uint32 k_maxColumns = 4;
		TFixedString16 m_score;
		TFixedString16 m_column[k_maxColumns];

		uint32 m_index;
		uint32 m_rank;
		uint32 m_iconRank;
		uint32 m_reincarnations;
		
		const char * m_name;

		bool m_isLocal;
	};
	
	void Reset();

	
	const char * GetScoreString(const CryStatsLeaderBoardID leaderboardId, const SCryLobbyUserData &score);
	const char * GetScoreString(const CryStatsLeaderBoardID leaderboardId, const int column, const SCryLobbyUserData &score);

	ECryLobbyError GetFriendsLeaderboard(const char *pLeaderboard, CryLobbyTaskID* outTaskId);
	void GetLeaderboardStats(SCryStatsLeaderBoardReadResult* pResult);
	void GetStatsFromResults(TLeaderboardResultsArray &pResultsArray);

	void SetNextLeaderboardRequestType(ELeaderboardRequestType type);
	void ProcessNextLeaderboardRequest();
	void ProcessLeaderboardRead(SCryStatsLeaderBoardReadResult* pResult, ELeaderboardRequestType requestType);
	void GetLocalRank(SCryStatsLeaderBoardReadResult* pResult);

	CryLobbyTaskID GetCurrentTask() { return m_currentTask; }
	void SetCurrentTask(CryLobbyTaskID task) { m_currentTask = task; }
	void RetrieveFriendsList();

	// Static Callbacks
	static void ReadLeaderboardCallback(CryLobbyTaskID taskID, ECryLobbyError error, SCryStatsLeaderBoardReadResult* pResult, void* pArg);
	static void RetrieveFriendsListCallback(CryLobbyTaskID taskID, ECryLobbyError error, SFriendInfo* pFriendInfo, uint32 numFriends, void* pArg);

	// sort
	static bool CompareRanks(const SLeaderboardResultsRow &elem1, const SLeaderboardResultsRow &elem2);

	// Flash functions
	void UpdateStatusFlash();
	void SendLeaderboardToFlash();

	// Button functions
	void AddToggleFriendsButton();
	void AddShowMeButton();
	void RemoveShowMeButton();
	void RemoveShowMeAndTopButtons();
	void ShowProfileButton();
	void HideProfileButton();

#if LEADERBOARD_PLATFORM
	void SendLeaderboardChangedToFlash(IFlashPlayer *pFlashPlayer, int leaderboardIndex);
#endif

	bool IsAtTop () const;
	void UpdateShowButtons( bool atTop );

	CryFixedArray<SLeaderboardEntry, 10> m_flashPushArray;

	TLeaderboardResultsArray m_leaderboardResults;	// Array of last leaderboard results
	TLeaderboardResultsArray m_statsReadResults;	// Temporary Array of stats leaderboard results

	TFriendsArray m_friendsList;	// Array of player's friends
	CryUserID m_currentUserId;
	CryUserID m_highlightUserId;

	CryLobbyTaskID m_currentTask;
	CryLobbyTaskID m_statsTask;

	int m_currentUserIdx;	// The current player's index

	int m_currentLeaderboardIdx;
	int m_requestedLeaderboardIdx;
	int	m_startIndex;
	int m_currentNum;
	int m_numEntries;
	int m_localRank;

	CryStatsLeaderBoardID m_resultsLeaderboardId;
	int m_resultsTotalLeaderboardRows;

	// Operative Status Stats - XP leaderboard
	int m_statsWorldRank;			// World Rank, -1 is uninted, 0 is not ranked.
	int m_statsFriendsPlace;	// Rank placing amongst friends
	int m_statsFriendsTotal;	// Number of friends ranked, including self.

	bool m_requestStatsLeaderboard;
	bool m_atLeaderboardEnd;
	bool m_friendsFilterEnabled;
	bool m_initLeaderboards;
	bool m_localRankedYet;
	bool m_showNotRankedWarning;
	bool m_bHasReadCurrentLeaderboard;
	bool m_bShowingShowMeButton;
	bool m_bLastMovedUp;
	bool m_bShowingProfileButton;

	ELeaderboardRequestType m_nextLeaderboardRequestType;
	ELeaderboardRequestType m_currentLeaderboardRequestType;
	
	IFlashPlayer *m_pFlashPlayer; // Pointer to menu flash player.
};
#endif /*__UI_LEADERBOARDS_H__*/
