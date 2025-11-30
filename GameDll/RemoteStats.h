/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios
-------------------------------------------------------------------------

Description:		Given a CryUserID fetches stats for that player,
								stores them and informs you when they are ready.
								Create one instance per user you want to know stats for,
								or reuse one instance if old data can be thrown away.
								Can also set stats into a SSession Stats Structure

History:
- 17:04:2012		Created by Andrew Blackwell
*************************************************************************/

#ifndef __REMOTESTATS_H__
#define __REMOTESTATS_H__

//engine includes
#include <ICryStats.h>
#include <ICryLobby.h>
#include <ICrysis3Lobby.h>

//Type Pre-declarations
struct SSessionStats;
class CRemoteStats;

typedef void (*LoadOnlineStatsCallback)(bool success, CRemoteStats* pStats, void *arg);

#define CRYSIS3_NUM_HISTORY_ENTRIES 5

// Remote Stats Class, collects data from online
class CRemoteStats
{
public:

	enum EStatsDownloadState
	{
		eSDS_Unknown,
		eSDS_DownloadingGeneralStats,
		eSDS_DownloadingMiscStats,
		eSDS_DownloadingScopedStats,
		eSDS_DownloadingWeaponStats,
		eSDS_DownloadingPerkStats,
		eSDS_DownloadingDogtagStats,
		eSDS_DownloadingAssessmentStats,
		eSDS_DownloadingKillsByDamageTypeStats,
		eSDS_DownloadingGeneralStatsHistory,
		eSDS_DownloadingScopedStatsHistory,
		eSDS_DownloadingWeaponStatsHistory,
		eSDS_DownloadingKillsByDamageTypeStatsHistory,
		eSDS_Done,
		eSDS_Failed,
	};

	CRemoteStats();
	virtual ~ CRemoteStats();
		
	void LoadOnlineStats( CryUserID user, LoadOnlineStatsCallback cb, void* arg, const bool bLoadStatHistory );
	void Cancel();

	//returns true if stats are copied, false if there are no stats
	bool CopyStatsToSessionStats( SSessionStats* pTarget );	
	bool CopyPreviousGameStatsToSessionStats( SSessionStats* pTarget, const int prevGameIndex );

	EStatsDownloadState GetOnlineStatsState() const { return m_statsDownloadState; }

	// Current stats (Cumulative)
	SCrysis3GeneralPlayerStats* GetGeneralStats() const { return m_pSavedGeneralStats; }
	SCrysis3MiscPlayerStats* GetMiscStats() const { return m_pSavedMiscStats; }
	SCrysis3ScopedPlayerStats* GetScopedStats() const { return m_pSavedScopedStats; }
	SCrysis3WeaponStats* GetWeaponStats() const { return m_pSavedWeaponStats; }
	SCrysis3PerkStats* GetPerkStats() const { return m_pSavedPerkStats; }
	SCrysis3DogtagStats* GetDogtagStats() const { return m_pSavedDogtagStats; }
	SCrysis3AssessmentStats* GetAssessmentStats() const { return m_pSavedAssessmentStats; }
	SCrysis3KillsByDamageTypeStats* GetKillsByDamageTypeStats() const { return m_pSavedKillsByDamageTypeStats; }

	// History stats (NonCumulative) - index 0 == most recent game played, index 1 == game prior to most recent etc
	SCrysis3GeneralPlayerStats* GetGameStatsHistory(uint8 pastIndex) const { return (pastIndex < CRYSIS3_NUM_HISTORY_ENTRIES) ? m_pPreviousGeneralStats[pastIndex] : NULL; }
	SCrysis3ScopedPlayerStats* GetScopedStatsHistory(uint8 pastIndex) const { return (pastIndex < CRYSIS3_NUM_HISTORY_ENTRIES) ? m_pPreviousScopedStats[pastIndex] : NULL; }
	SCrysis3WeaponStats* GetWeaponStatsHistory(uint8 pastIndex) const { return (pastIndex < CRYSIS3_NUM_HISTORY_ENTRIES) ? m_pPreviousWeaponStats[pastIndex] : NULL; }
	SCrysis3KillsByDamageTypeStats* GetKillsByDamageTypeStatsHistory(uint8 pastIndex) const { return (pastIndex < CRYSIS3_NUM_HISTORY_ENTRIES) ? m_pPreviousKillsByDamageTypeStats[pastIndex] : NULL; }

	// Making this a bit simpler
	uint32 GetXpHistoryDelta(uint8 pastIndex) const;
	uint32 GetXpHistoryAverage(uint8 numGamesToAverageOver) const;


	void GetMemoryUsage(ICrySizer *pSizer) const
	{
		pSizer->AddObject(this, sizeof(*this));
	}

	const CryUserID & GetUserID() const {return m_userID;}

protected:
	static void LoadStatsCb(CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3GeneralPlayerStats *pResults, void *arg);
	static void LoadMiscStatsCb(CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3MiscPlayerStats *pResults, void *arg);
	static void LoadScopedStatsCb(CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3ScopedPlayerStats *pResults, void *arg);
	static void LoadWeaponStatsCb(CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3WeaponStats *pResults, void *arg);
	static void LoadPerkStatsCb(CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3PerkStats *pResults, void *arg);
	static void LoadDogtagStatsCb(CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3DogtagStats *pResults, void *arg);
	static void LoadAssessmentStatsCb(CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3AssessmentStats *pResults, void *arg);
	static void LoadKillsByDamageTypeStatsCb(CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3KillsByDamageTypeStats *pResults, void *arg);

	static void LoadGeneralStatsHistoryCb(CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3GeneralPlayerStats *pResults, const uint32 numResults, void *arg);
	static void LoadScopedStatsHistoryCb(CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3ScopedPlayerStats *pResults, const uint32 numResults, void *arg);
	static void LoadWeaponStatsHistoryCb(CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3WeaponStats *pResults, const uint32 numResults, void *arg);
	static void LoadKillsByDamageTypeStatsHistoryCb(CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3KillsByDamageTypeStats *pResults, const uint32 numResults, void *arg);

	bool CopyStatsToSessionStats( SSessionStats* pTarget, 
																SCrysis3GeneralPlayerStats*	pSavedGeneralStats, 
																SCrysis3MiscPlayerStats*		pSavedMiscStats, 
																SCrysis3ScopedPlayerStats*	pSavedScopedStats, 
																SCrysis3WeaponStats*				pSavedWeaponStats, 
																SCrysis3PerkStats*					pSavedPerkStats,
																SCrysis3KillsByDamageTypeStats* pSavedKillsByDamageTypeStats );

	bool CheckCancelled();

	// Current stats (cumulative)
	SCrysis3GeneralPlayerStats*	m_pSavedGeneralStats;
	SCrysis3MiscPlayerStats*		m_pSavedMiscStats;
	SCrysis3ScopedPlayerStats*	m_pSavedScopedStats;
	SCrysis3WeaponStats*				m_pSavedWeaponStats;
	SCrysis3PerkStats*					m_pSavedPerkStats;
	SCrysis3DogtagStats*				m_pSavedDogtagStats;
	SCrysis3AssessmentStats*		m_pSavedAssessmentStats;
	SCrysis3KillsByDamageTypeStats* m_pSavedKillsByDamageTypeStats; 

	// Previous game stats (just storing what is necessary for now.. no misc stats needed at present)
	SCrysis3GeneralPlayerStats*			m_pPreviousGeneralStats[CRYSIS3_NUM_HISTORY_ENTRIES];
	SCrysis3ScopedPlayerStats*			m_pPreviousScopedStats[CRYSIS3_NUM_HISTORY_ENTRIES];
	SCrysis3WeaponStats*						m_pPreviousWeaponStats[CRYSIS3_NUM_HISTORY_ENTRIES];
	SCrysis3KillsByDamageTypeStats* m_pPreviousKillsByDamageTypeStats[CRYSIS3_NUM_HISTORY_ENTRIES]; 

	CryLobbyTaskID m_statsTaskId;
	EStatsDownloadState m_statsDownloadState;

	CryUserID	m_userID;
	LoadOnlineStatsCallback m_cb;
	void* m_cbArg;
	bool m_bLoadStatHistory; 
	bool m_bCancelled;

};

#endif // __REMOTESTATS_H__
