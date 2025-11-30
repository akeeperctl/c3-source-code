/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios
-------------------------------------------------------------------------

Description:		Given a CryUserID fetches stats for that player,
								stores them and informs you when they are ready.
								Create one instance per user you want to know stats for,
								or reuse one instance if old data can be thrown away.

History:
- 17:04:2012		Created by Andrew Blackwell
*************************************************************************/

#include "StdAfx.h"
#include "RemoteStats.h"

#include "StatsStructures.h"
#include "StatsEntityIdRegistry.h"

//------------------------------------------
// Constructor
CRemoteStats::CRemoteStats()
: m_userID( CryUserInvalidID ) 
, m_statsTaskId( CryLobbyInvalidTaskID )
, m_pSavedGeneralStats( NULL )
, m_pSavedMiscStats( NULL )
, m_pSavedScopedStats( NULL )
, m_pSavedWeaponStats( NULL )
, m_pSavedPerkStats( NULL )
, m_pSavedDogtagStats( NULL )
, m_pSavedAssessmentStats( NULL )
, m_pSavedKillsByDamageTypeStats( NULL )
, m_statsDownloadState( eSDS_Unknown )
, m_bLoadStatHistory(false)
, m_bCancelled(false)
{
	for(int i = 0; i < CRYSIS3_NUM_HISTORY_ENTRIES; ++i)
	{
		m_pPreviousGeneralStats[i] = NULL;
		m_pPreviousScopedStats[i] = NULL;
		m_pPreviousWeaponStats[i] = NULL;
		m_pPreviousKillsByDamageTypeStats[i] = NULL;
	}
}

//------------------------------------------
// Destructor
CRemoteStats::~CRemoteStats()
{
	SAFE_DELETE( m_pSavedGeneralStats );
	SAFE_DELETE( m_pSavedMiscStats );
	SAFE_DELETE( m_pSavedScopedStats );
	SAFE_DELETE( m_pSavedWeaponStats );
	SAFE_DELETE( m_pSavedPerkStats );
	SAFE_DELETE( m_pSavedDogtagStats );
	SAFE_DELETE( m_pSavedAssessmentStats );
	SAFE_DELETE( m_pSavedKillsByDamageTypeStats );

	for(int i = 0; i < CRYSIS3_NUM_HISTORY_ENTRIES; ++i)
	{
		SAFE_DELETE( m_pPreviousGeneralStats[i] );
		SAFE_DELETE( m_pPreviousScopedStats[i] );
		SAFE_DELETE( m_pPreviousWeaponStats[i] );
		SAFE_DELETE( m_pPreviousKillsByDamageTypeStats[i] ); 
	}
}

//------------------------------------------
void CRemoteStats::LoadOnlineStats( CryUserID user, LoadOnlineStatsCallback cb, void* arg, const bool bLoadStatHistory )
{
	if( user != CryUserInvalidID )
	{
		m_userID = user;
		m_cb = cb;
		m_cbArg = arg;
		m_bLoadStatHistory = bLoadStatHistory; 

		CryLog("CRemoteStats::LoadOnlineStats() m_bCancelled=%s", m_bCancelled ? "true" : "false");
		if (m_bCancelled)
		{
			// Still cleaning up the previous cancelled task
			return;
		}

		SAFE_DELETE( m_pSavedGeneralStats );
		SAFE_DELETE( m_pSavedMiscStats );
		SAFE_DELETE( m_pSavedScopedStats );
		SAFE_DELETE( m_pSavedWeaponStats );
		SAFE_DELETE( m_pSavedPerkStats );
		SAFE_DELETE( m_pSavedDogtagStats );
		SAFE_DELETE( m_pSavedAssessmentStats );
		SAFE_DELETE( m_pSavedKillsByDamageTypeStats );

		for(int i = 0; i < CRYSIS3_NUM_HISTORY_ENTRIES; ++i)
		{
			SAFE_DELETE( m_pPreviousGeneralStats[i] );
			SAFE_DELETE( m_pPreviousScopedStats[i] );
			SAFE_DELETE( m_pPreviousWeaponStats[i] );
			SAFE_DELETE( m_pPreviousKillsByDamageTypeStats[i] ); 
		}

		if( ICrysis3Lobby *pC3Lobby = gEnv->pLobby->GetLobbyService( eCLS_Online )->GetCrysis3Lobby() )
		{
			if( pC3Lobby->GetCrysis3Stats()->LoadC3GeneralStats( m_userID, &m_statsTaskId, LoadStatsCb, this ) == eCLE_Success )
			{
				m_statsDownloadState = eSDS_DownloadingGeneralStats;
			}
			else
			{
				CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats Request to load general stats failed" );
				m_statsDownloadState = eSDS_Failed;
			}
		}
		else
		{
			CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats C3 Lobby doesn't exist" );
			m_statsDownloadState = eSDS_Failed;
		}
	}
	else
	{
		CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats Don't pass CryUserInvalidID to this function" );
		m_statsDownloadState = eSDS_Failed;
	}
	
}

//------------------------------------------
void CRemoteStats::LoadStatsCb( CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3GeneralPlayerStats *pResults, void *arg )
{
	CRemoteStats *pThis = (CRemoteStats*) arg;

#ifndef _RELEASE
	if( pThis->m_statsTaskId != taskID )
	{
		CryFatalError( "Something went wrong here, did we have multiple tasks in flight?" );
	}
#endif

	pThis->m_statsTaskId = CryLobbyInvalidTaskID;

	if (pThis->CheckCancelled())
	{
		return;
	}

	CryLog( "CRemoteStats::LoadStatsCb() result=%u", error );
	if (error == eCLE_Success)
	{
#ifndef _RELEASE
		if( pThis->m_pSavedGeneralStats )
		{
			CryFatalError( "shouldn't already have a saved stats struct" );
		}
#endif
		pThis->m_pSavedGeneralStats = new SCrysis3GeneralPlayerStats();
		if( pResults )
		{
			// We only get results if specified user previously uploaded some stats
			(*pThis->m_pSavedGeneralStats) = (*pResults);
		}

		if( ICrysis3Lobby *pC3Lobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby() )
		{
			if( pC3Lobby->GetCrysis3Stats()->LoadC3MiscStats( pThis->m_userID, &pThis->m_statsTaskId, LoadMiscStatsCb, pThis ) == eCLE_Success )
			{
				pThis->m_statsDownloadState = eSDS_DownloadingMiscStats;
			}
			else
			{
				CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats Request to load misc stats failed" );
				pThis->m_statsDownloadState = eSDS_Failed;
			}
		}
		else
		{
			CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats C3 Lobby doesn't exist" );
			pThis->m_statsDownloadState = eSDS_Failed;
		}
	}
	else
	{
		pThis->m_statsDownloadState = eSDS_Failed;
	}

	if( pThis->m_cb && pThis->m_statsDownloadState == eSDS_Failed )
	{
		//done with task flow, call callback
		(pThis->m_cb)( false, pThis, pThis->m_cbArg );
	}
}

//------------------------------------------
void CRemoteStats::LoadMiscStatsCb( CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3MiscPlayerStats *pResults, void *arg )
{
	CRemoteStats *pThis = (CRemoteStats*) arg;

#ifndef _RELEASE
	if( pThis->m_statsTaskId != taskID )
	{
		CryFatalError("Something went wrong here, did we have multiple tasks in flight?");
	}
#endif

	pThis->m_statsTaskId = CryLobbyInvalidTaskID;

	if (pThis->CheckCancelled())
	{
		return;
	}

	CryLog("CRemoteStats::LoadMiscStatsCb() result=%u", error);
	if( error == eCLE_Success )
	{
#ifndef _RELEASE
		if( pThis->m_pSavedMiscStats )
		{
			CryFatalError("shouldn't already have a saved stats struct");
		}
#endif
		pThis->m_pSavedMiscStats = new SCrysis3MiscPlayerStats();
		if( pResults )
		{
			// We only get results if specified user previously uploaded some stats
			(*pThis->m_pSavedMiscStats) = (*pResults);
		}

		if( ICrysis3Lobby *pC3Lobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby() )
		{
			if( pC3Lobby->GetCrysis3Stats()->LoadC3ScopedStats( pThis->m_userID, &pThis->m_statsTaskId, LoadScopedStatsCb, pThis ) == eCLE_Success )
			{
				pThis->m_statsDownloadState = eSDS_DownloadingScopedStats;
			}
			else
			{
				CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats Request to load misc stats failed" );
				pThis->m_statsDownloadState = eSDS_Failed;
			}
		}
		else
		{
			CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats C3 Lobby doesn't exist" );
			pThis->m_statsDownloadState = eSDS_Failed;
		}
	
	}
	else
	{
		pThis->m_statsDownloadState = eSDS_Failed;
	}

	if( pThis->m_cb && pThis->m_statsDownloadState == eSDS_Failed )
	{
		//done with task flow, call callback
		(pThis->m_cb)( false, pThis, pThis->m_cbArg );
	}
}

//------------------------------------------
void CRemoteStats::LoadScopedStatsCb( CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3ScopedPlayerStats *pResults, void *arg )
{
	CRemoteStats *pThis = (CRemoteStats*) arg;

#ifndef _RELEASE
	if( pThis->m_statsTaskId != taskID )
	{
		CryFatalError( "Something went wrong here, did we have multiple tasks in flight?" );
	}
#endif

	pThis->m_statsTaskId = CryLobbyInvalidTaskID;

	if (pThis->CheckCancelled())
	{
		return;
	}

	if (error == eCLE_Success)
	{
		pThis->m_pSavedScopedStats = new SCrysis3ScopedPlayerStats();
		if (pResults)
		{
			(*pThis->m_pSavedScopedStats) = (*pResults);
		}
		
		if( ICrysis3Lobby *pC3Lobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby() )
		{
			if( pC3Lobby->GetCrysis3Stats()->LoadC3WeaponStats( pThis->m_userID, &pThis->m_statsTaskId, LoadWeaponStatsCb, pThis ) == eCLE_Success )
			{
				pThis->m_statsDownloadState = eSDS_DownloadingWeaponStats;
			}
			else
			{
				CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats Request to load misc stats failed" );
				pThis->m_statsDownloadState = eSDS_Failed;
			}
		}
		else
		{
			CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats C3 Lobby doesn't exist" );
			pThis->m_statsDownloadState = eSDS_Failed;
		}
	}
	else
	{
		pThis->m_statsDownloadState = eSDS_Failed;
	}

	if( pThis->m_cb && pThis->m_statsDownloadState == eSDS_Failed )
	{
		//done with task flow, call callback
		(pThis->m_cb)( false, pThis, pThis->m_cbArg );
	}
}

//------------------------------------------
void CRemoteStats::LoadWeaponStatsCb( CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3WeaponStats *pResults, void *arg )
{
	CRemoteStats *pThis = (CRemoteStats*) arg;

#ifndef _RELEASE
	if (pThis->m_statsTaskId != taskID)
	{
		CryFatalError("Something went wrong here, did we have multiple tasks in flight?");
	}
#endif

	pThis->m_statsTaskId = CryLobbyInvalidTaskID;

	if (pThis->CheckCancelled())
	{
		return;
	}

	if (error == eCLE_Success)
	{
		pThis->m_pSavedWeaponStats = new SCrysis3WeaponStats();
		if (pResults)
		{
			(*pThis->m_pSavedWeaponStats) = (*pResults);
		}

		if( ICrysis3Lobby *pC3Lobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby() )
		{
			if( pC3Lobby->GetCrysis3Stats()->LoadC3PerkStats( pThis->m_userID, &pThis->m_statsTaskId, LoadPerkStatsCb, pThis ) == eCLE_Success )
			{
				pThis->m_statsDownloadState = eSDS_DownloadingPerkStats;
			}
			else
			{
				CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats Request to load Kills by damage type stats failed" );
				pThis->m_statsDownloadState = eSDS_Failed;
			}
		}
		else
		{
			CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats C3 Lobby doesn't exist" );
			pThis->m_statsDownloadState = eSDS_Failed;
		}
	}
	else
	{
		pThis->m_statsDownloadState = eSDS_Failed;
	}
	
	//If done with flow, callback
	if( pThis->m_cb && pThis->m_statsDownloadState == eSDS_Failed)
	{
		(pThis->m_cb)( false, pThis, pThis->m_cbArg );
	}
}

//------------------------------------------
void CRemoteStats::LoadPerkStatsCb( CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3PerkStats *pResults, void *arg )
{
	CRemoteStats *pThis = (CRemoteStats*) arg;

#ifndef _RELEASE
	if (pThis->m_statsTaskId != taskID)
	{
		CryFatalError("Something went wrong here, did we have multiple tasks in flight?");
	}
#endif

	pThis->m_statsTaskId = CryLobbyInvalidTaskID;

	if (pThis->CheckCancelled())
	{
		return;
	}

	if (error == eCLE_Success)
	{
		pThis->m_pSavedPerkStats = new SCrysis3PerkStats();
		if (pResults)
		{
			(*pThis->m_pSavedPerkStats) = (*pResults);
		}

		if( ICrysis3Lobby *pC3Lobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby() )
		{
			if( pC3Lobby->GetCrysis3Stats()->LoadC3DogtagStats( pThis->m_userID, &pThis->m_statsTaskId, LoadDogtagStatsCb, pThis ) == eCLE_Success )
			{
				pThis->m_statsDownloadState = eSDS_DownloadingDogtagStats;
			}
			else
			{
				CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats Request to load Kills by damage type stats failed" );
				pThis->m_statsDownloadState = eSDS_Failed;
			}
		}
		else
		{
			CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats C3 Lobby doesn't exist" );
			pThis->m_statsDownloadState = eSDS_Failed;
		}
	}
	else
	{
		pThis->m_statsDownloadState = eSDS_Failed;
	}

	//If done with flow, callback
	if( pThis->m_cb && pThis->m_statsDownloadState == eSDS_Failed)
	{
		(pThis->m_cb)( false, pThis, pThis->m_cbArg );
	}
}

//------------------------------------------
void CRemoteStats::LoadDogtagStatsCb( CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3DogtagStats *pResults, void *arg )
{
	CRemoteStats *pThis = (CRemoteStats*) arg;

#ifndef _RELEASE
	if (pThis->m_statsTaskId != taskID)
	{
		CryFatalError("Something went wrong here, did we have multiple tasks in flight?");
	}
#endif

	pThis->m_statsTaskId = CryLobbyInvalidTaskID;

	if (pThis->CheckCancelled())
	{
		return;
	}

	if (error == eCLE_Success)
	{
		pThis->m_pSavedDogtagStats = new SCrysis3DogtagStats();
		if (pResults)
		{
			(*pThis->m_pSavedDogtagStats) = (*pResults);
		}

		if( ICrysis3Lobby *pC3Lobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby() )
		{
			if( pC3Lobby->GetCrysis3Stats()->LoadC3AssessmentStats( pThis->m_userID, &pThis->m_statsTaskId, LoadAssessmentStatsCb, pThis ) == eCLE_Success )
			{
				pThis->m_statsDownloadState = eSDS_DownloadingAssessmentStats;
			}
			else
			{
				CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats Request to load skill assessment stats failed" );
				pThis->m_statsDownloadState = eSDS_Failed;
			}
		}
		else
		{
			CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats C3 Lobby doesn't exist" );
			pThis->m_statsDownloadState = eSDS_Failed;
		}
	}
	else
	{
		pThis->m_statsDownloadState = eSDS_Failed;
	}

	//If done with flow, callback
	if( pThis->m_cb && pThis->m_statsDownloadState == eSDS_Failed)
	{
		(pThis->m_cb)( false, pThis, pThis->m_cbArg );
	}
}

//------------------------------------------
void CRemoteStats::LoadAssessmentStatsCb( CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3AssessmentStats *pResults, void *arg )
{
	CRemoteStats *pThis = (CRemoteStats*) arg;

#ifndef _RELEASE
	if (pThis->m_statsTaskId != taskID)
	{
		CryFatalError("Something went wrong here, did we have multiple tasks in flight?");
	}
#endif

	pThis->m_statsTaskId = CryLobbyInvalidTaskID;

	if (pThis->CheckCancelled())
	{
		return;
	}

	if (error == eCLE_Success)
	{
		pThis->m_pSavedAssessmentStats = new SCrysis3AssessmentStats();
		if (pResults)
		{
			(*pThis->m_pSavedAssessmentStats) = (*pResults);
		}

		if( ICrysis3Lobby *pC3Lobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby() )
		{
			if( pC3Lobby->GetCrysis3Stats()->LoadC3KillsByDamageTypeStats( pThis->m_userID, &pThis->m_statsTaskId, LoadKillsByDamageTypeStatsCb, pThis ) == eCLE_Success )
			{
				pThis->m_statsDownloadState = eSDS_DownloadingKillsByDamageTypeStats;
			}
			else
			{
				CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats Request to load Kills by damage type stats failed" );
				pThis->m_statsDownloadState = eSDS_Failed;
			}
		}
		else
		{
			CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats C3 Lobby doesn't exist" );
			pThis->m_statsDownloadState = eSDS_Failed;
		}
	}
	else
	{
		pThis->m_statsDownloadState = eSDS_Failed;
	}
	
	//If done with flow, callback
	if( pThis->m_cb && pThis->m_statsDownloadState == eSDS_Failed)
	{
		(pThis->m_cb)( false, pThis, pThis->m_cbArg );
	}
}

//------------------------------------------
bool CRemoteStats::CopyStatsToSessionStats( SSessionStats* pTarget )
{
	// Copy current stats
	return CopyStatsToSessionStats( pTarget, m_pSavedGeneralStats, m_pSavedMiscStats, m_pSavedScopedStats, m_pSavedWeaponStats, m_pSavedPerkStats, m_pSavedKillsByDamageTypeStats );
}

//------------------------------------------
bool CRemoteStats::CopyPreviousGameStatsToSessionStats( SSessionStats* pTarget, const int prevGameIndex )
{
	CRY_ASSERT(prevGameIndex >= 0 && prevGameIndex < CRYSIS3_NUM_HISTORY_ENTRIES);
	bool bSuccess = CopyStatsToSessionStats( pTarget, m_pPreviousGeneralStats[prevGameIndex], NULL, m_pPreviousScopedStats[prevGameIndex], m_pPreviousWeaponStats[prevGameIndex], NULL, m_pPreviousKillsByDamageTypeStats[prevGameIndex] );
	if(bSuccess)
	{
		// XP History (in delta format)
		SCrysis3ScopedPlayerStats* pPrevScoped = m_pPreviousScopedStats[prevGameIndex];
		if(pPrevScoped)
		{
			pTarget->m_xpHistoryDelta = pPrevScoped->m_totals.m_xp;
		}
	}
	return true;
}

//------------------------------------------
bool CRemoteStats::CopyStatsToSessionStats( SSessionStats* pTarget, 
																						SCrysis3GeneralPlayerStats*	pSavedGeneralStats, 
																						SCrysis3MiscPlayerStats*		pSavedMiscStats, 
																						SCrysis3ScopedPlayerStats*	pSavedScopedStats, 
																						SCrysis3WeaponStats*				pSavedWeaponStats, 
																						SCrysis3PerkStats*					pSavedPerkStats,
																						SCrysis3KillsByDamageTypeStats* pSavedKillsByDamageTypeStats )
{
	if( !pTarget )
	{
		//invalid arg, early out
		CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::CopyStatsToSessionStats Don't call this function with NULL pTarget" );
		return false;
	}

	CStatsEntityIdRegistry* pIdRegistry = g_pGame->GetStatsEntityIdRegistry();

	if( !pIdRegistry )
	{
		CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::CopyStatsToSessionStats game not set up for MP correctly" );
		return false;
	}

	pTarget->Clear();

	bool anyStats = false;

	//general stats - many
	if( pSavedGeneralStats )
	{
#define CRYSIS3_STATS_COPY_FROM_BLAZE( dataType, name, enumValue ) \
	pTarget->SetStat( enumValue, pSavedGeneralStats->m_##name );

		CRYSIS3_STATS_LIST( CRYSIS3_STATS_COPY_FROM_BLAZE );

#undef CRYSIS3_STATS_COPY_FROM_BLAZE

		anyStats = true;
	}

	//misc stats
	if( pSavedMiscStats )
	{
		pTarget->SetStat( EIPS_Overall, pSavedMiscStats->m_overallTime );
		pTarget->SetStat( EIPS_LobbyTime, pSavedMiscStats->m_lobbyTime );

		anyStats = true;
	}

	//scoped stats
	if( pSavedScopedStats )
	{
		uint32 numTimesPlayedLevel[CRYSIS3_NUM_MAPS] = {0};
		uint32 numInteractiveKillsLevel[CRYSIS3_NUM_MAPS] = {0};

		for( uint16 modeId = 1; modeId <= CRYSIS3_NUM_MODES; ++ modeId )
		{
			const char *pGameModeName = pIdRegistry->GetGameMode( modeId );
			if( pGameModeName )
			{
				uint32 gamesPlayed = 0;
				uint32 timePlayed = 0;
				uint32 mvp = 0;
				uint32 gamesWon = 0;
				uint32 gamesLost = 0;
				uint32 gamesDrawn = 0;
				uint32 highScore = 0;

				for( uint16 mapId = 1; mapId <= CRYSIS3_NUM_MAPS; ++ mapId )
				{
					const SCrysis3ScopedPlayerStats::SStats	&scopedStats = pSavedScopedStats->GetStats( modeId, mapId );

					gamesPlayed += scopedStats.m_gamesPlayed;
					timePlayed += scopedStats.m_timePlayed;
					mvp += scopedStats.m_mvp;
					gamesWon += scopedStats.m_gamesWon;
					gamesLost += scopedStats.m_gamesLost;
					gamesDrawn += scopedStats.m_gamesDrawn;

					if( highScore < scopedStats.m_highscore )
					{
						highScore = scopedStats.m_highscore;
					}

					numTimesPlayedLevel[ mapId - 1 ] += scopedStats.m_gamesPlayed;	// -1 since ids start from 1, indexes from 0
					numInteractiveKillsLevel[ mapId - 1 ] += scopedStats.m_interactiveKills;
				}

				pTarget->m_mapStats[ EMPS_Gamemodes ].SetStat( pGameModeName, gamesPlayed );
				pTarget->m_mapStats[ EMPS_GamemodesTime ].SetStat( pGameModeName, timePlayed );
				pTarget->m_mapStats[ EMPS_GamemodesMVP ].SetStat( pGameModeName, mvp );
				pTarget->m_mapStats[ EMPS_GamesWon ].SetStat( pGameModeName, gamesWon );
				pTarget->m_mapStats[ EMPS_GamesLost ].SetStat( pGameModeName, gamesLost );
				pTarget->m_mapStats[ EMPS_GamesDrawn ].SetStat( pGameModeName, gamesDrawn );
				pTarget->m_mapStats[ EMPS_GamemodesHighscore ].SetStat( pGameModeName, highScore );
			}
		}


		for( uint32 mapId = 1; mapId <= CRYSIS3_NUM_MAPS; ++ mapId )
		{
			const char *pMapName = pIdRegistry->GetMap( mapId );
			if( pMapName )
			{
				pTarget->m_mapStats[EMPS_Levels].SetStat( pMapName, numTimesPlayedLevel[mapId - 1] );
				pTarget->m_mapStats[EMPS_LevelsInteractiveKills].SetStat( pMapName, numInteractiveKillsLevel[mapId - 1] );
			}
		}

		anyStats = true;
	}

	//weapon stats
	if( pSavedWeaponStats )
	{
		for( uint16 weaponId = 1; weaponId <= CRYSIS3_NUM_WEAPONS; ++ weaponId )
		{
			const char *pWeaponName = pIdRegistry->GetWeapon( weaponId );
			if( pWeaponName )
			{
				const SCrysis3WeaponStats::SStats	&scopedStats = pSavedWeaponStats->GetStats( weaponId );

				pTarget->m_mapStats[ EMPS_WeaponHits ].SetStat( pWeaponName, scopedStats.m_hits );
				pTarget->m_mapStats[ EMPS_WeaponShots ].SetStat( pWeaponName, scopedStats.m_shots );
				pTarget->m_mapStats[ EMPS_WeaponShotsSilenced ].SetStat (pWeaponName, scopedStats.m_silencedShots );
				pTarget->m_mapStats[ EMPS_WeaponKills ].SetStat( pWeaponName, scopedStats.m_kills );
				pTarget->m_mapStats[ EMPS_WeaponDeaths ].SetStat( pWeaponName, scopedStats.m_deaths);
				pTarget->m_mapStats[ EMPS_WeaponHeadshotKills ].SetStat( pWeaponName, scopedStats.m_headShotKills );
				pTarget->m_mapStats[ EMPS_WeaponHeadshots ].SetStat( pWeaponName, scopedStats.m_headShots );
				pTarget->m_mapStats[ EMPS_WeaponTime ].SetStat( pWeaponName, scopedStats.m_time );
				pTarget->m_mapStats[ EMPS_WeaponUsage ].SetStat( pWeaponName, scopedStats.m_usageCount );
			}
		}

		anyStats = true;
	}

	if( pSavedPerkStats )
	{
		for( uint16 perkId = 1; perkId <= CRYSIS3_NUM_PERKS; ++ perkId )
		{
			const char* pPerkName = pIdRegistry->GetPerk( perkId );
			if( pPerkName )
			{
				const SCrysis3PerkStats::SStats	&scopedStats = pSavedPerkStats->GetStats( perkId );

				pTarget->m_mapStats[ EMPS_PerkKills ].SetStat( pPerkName, scopedStats.m_kills );
				pTarget->m_mapStats[ EMPS_PerkDeaths ].SetStat( pPerkName, scopedStats.m_deaths );
				pTarget->m_mapStats[ EMPS_PerkTime ].SetStat( pPerkName, scopedStats.m_time );
				pTarget->m_mapStats[ EMPS_PerkUsage ].SetStat( pPerkName, scopedStats.m_usageCount );
				pTarget->m_mapStats[ EMPS_PerkXpGain ].SetStat( pPerkName, scopedStats.m_xpGain );
			}
		}

		anyStats = true;
	}


	if(pSavedKillsByDamageTypeStats)
	{
		for( uint16 damageTypeId = 1; damageTypeId <= CRYSIS3_NUM_DAMAGETYPES; ++ damageTypeId )
		{
			const char* pDamageTypeName = pIdRegistry->GetHitType(damageTypeId); 
			if(pDamageTypeName)
			{
				const SCrysis3KillsByDamageTypeStats::SStats	&scopedStats = pSavedKillsByDamageTypeStats->GetStats( damageTypeId );
				pTarget->m_mapStats[ EMPS_KillsByDamageType ].SetStat( pDamageTypeName, scopedStats.m_kills );
			}
		}

		anyStats = true;
	}


	return anyStats;
}

//------------------------------------------
void CRemoteStats::LoadKillsByDamageTypeStatsCb( CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3KillsByDamageTypeStats *pResults, void *arg )
{
	CRemoteStats *pThis = (CRemoteStats*) arg;

#ifndef _RELEASE
	if (pThis->m_statsTaskId != taskID)
	{
		CryFatalError("Something went wrong here, did we have multiple tasks in flight?");
	}
#endif

	pThis->m_statsTaskId = CryLobbyInvalidTaskID;

	if (pThis->CheckCancelled())
	{
		return;
	}

	if (error == eCLE_Success)
	{
		pThis->m_pSavedKillsByDamageTypeStats = new SCrysis3KillsByDamageTypeStats();
		if (pResults)
		{
			(*pThis->m_pSavedKillsByDamageTypeStats) = (*pResults);
		}

		if(pThis->m_bLoadStatHistory)
		{
			if( ICrysis3Lobby *pC3Lobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby() )
			{
				// Begin stat history task chaining
				if( pC3Lobby->GetCrysis3Stats()->LoadC3GeneralStatsHistory( pThis->m_userID, &pThis->m_statsTaskId, LoadGeneralStatsHistoryCb, pThis ) == eCLE_Success )
				{
					pThis->m_statsDownloadState = eSDS_DownloadingGeneralStatsHistory;
				}
				else
				{
					CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats Request to load Kills by damage type stats failed" );
					pThis->m_statsDownloadState = eSDS_Failed;
				}
			}
			else
			{
				CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats C3 Lobby doesn't exist" );
				pThis->m_statsDownloadState = eSDS_Failed;
			}	
			pThis->m_bLoadStatHistory = false;
		}
		else
		{
			pThis->m_statsDownloadState = eSDS_Done;
		}
	}
	else
	{
		pThis->m_statsDownloadState = eSDS_Failed;
	}

	//If done with flow, callback
	if( pThis->m_cb && ( pThis->m_statsDownloadState == eSDS_Failed || pThis->m_statsDownloadState == eSDS_Done ) )
	{
		(pThis->m_cb)( pThis->m_statsDownloadState == eSDS_Done, pThis, pThis->m_cbArg );
	}
}

//------------------------------------------
void CRemoteStats::LoadGeneralStatsHistoryCb( CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3GeneralPlayerStats *pResults, const uint32 numResults, void *arg )
{
	CRemoteStats *pThis = (CRemoteStats*) arg;

#ifndef _RELEASE
	if (pThis->m_statsTaskId != taskID)
	{
		CryFatalError("Something went wrong here, did we have multiple tasks in flight?");
	}
#endif

	pThis->m_statsTaskId = CryLobbyInvalidTaskID;

	if (pThis->CheckCancelled())
	{
		return;
	}

	if (error == eCLE_Success)
	{
		// Store results
		for(uint8 i = 0; i < CRYSIS3_NUM_HISTORY_ENTRIES; ++i)
		{
			CRY_ASSERT(!pThis->m_pPreviousGeneralStats[i]);
			if(i < numResults)
			{
				if( pResults )
				{
					pThis->m_pPreviousGeneralStats[i] = new SCrysis3GeneralPlayerStats();
					(*pThis->m_pPreviousGeneralStats[i]) = (*pResults);
				}
			}
			else
			{
				pThis->m_pPreviousGeneralStats[i] = NULL; 
			}
			++pResults; 
		}

		if( ICrysis3Lobby *pC3Lobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby() )
		{
			// Begin stat history task chaining
			if( pC3Lobby->GetCrysis3Stats()->LoadC3ScopedStatsHistory( pThis->m_userID, &pThis->m_statsTaskId, LoadScopedStatsHistoryCb, pThis ) == eCLE_Success )
			{
				pThis->m_statsDownloadState = eSDS_DownloadingScopedStatsHistory;
			}
			else
			{
				CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats Request to load game stats - game history -  failed" );
				pThis->m_statsDownloadState = eSDS_Failed;
			}
		}
		else
		{
			CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats C3 Lobby doesn't exist" );
			pThis->m_statsDownloadState = eSDS_Failed;
		}	
		
	}
	else
	{
		pThis->m_statsDownloadState = eSDS_Failed;
	}

	//If done with flow, callback
	if( pThis->m_cb && pThis->m_statsDownloadState == eSDS_Failed)
	{
		(pThis->m_cb)( false, pThis, pThis->m_cbArg );
	}
}

//------------------------------------------
void CRemoteStats::LoadScopedStatsHistoryCb( CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3ScopedPlayerStats *pResults, const uint32 numResults, void *arg )
{
	CRemoteStats *pThis = (CRemoteStats*) arg;

#ifndef _RELEASE
	if (pThis->m_statsTaskId != taskID)
	{
		CryFatalError("Something went wrong here, did we have multiple tasks in flight?");
	}
#endif

	pThis->m_statsTaskId = CryLobbyInvalidTaskID;

	if (pThis->CheckCancelled())
	{
		return;
	}

	if (error == eCLE_Success)
	{
		// Store results
		for(uint8 i = 0; i < CRYSIS3_NUM_HISTORY_ENTRIES; ++i)
		{
			CRY_ASSERT(!pThis->m_pPreviousScopedStats[i]);
			if(i < numResults)
			{
				if( pResults )
				{
					pThis->m_pPreviousScopedStats[i] = new SCrysis3ScopedPlayerStats();
					(*pThis->m_pPreviousScopedStats[i]) = (*pResults);
				}
			}
			else
			{
				pThis->m_pPreviousScopedStats[i] = NULL; 
			}
			++pResults; 
		}

		if( ICrysis3Lobby *pC3Lobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby() )
		{
			// Begin stat history task chaining
			if( pC3Lobby->GetCrysis3Stats()->LoadC3WeaponStatsHistory(pThis->m_userID, &pThis->m_statsTaskId, LoadWeaponStatsHistoryCb, pThis ) == eCLE_Success )
			{
				pThis->m_statsDownloadState = eSDS_DownloadingWeaponStatsHistory;
			}
			else
			{
				CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats Request to load weapon stats - game history -  failed" );
				pThis->m_statsDownloadState = eSDS_Failed;
			}
		}
		else
		{
			CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats C3 Lobby doesn't exist" );
			pThis->m_statsDownloadState = eSDS_Failed;
		}	

	}
	else
	{
		pThis->m_statsDownloadState = eSDS_Failed;
	}

	//If done with flow, callback
	if( pThis->m_cb && pThis->m_statsDownloadState == eSDS_Failed)
	{
		(pThis->m_cb)( false, pThis, pThis->m_cbArg );
	}
}

//------------------------------------------
void CRemoteStats::LoadWeaponStatsHistoryCb( CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3WeaponStats *pResults, const uint32 numResults, void *arg )
{
	CRemoteStats *pThis = (CRemoteStats*) arg;

#ifndef _RELEASE
	if (pThis->m_statsTaskId != taskID)
	{
		CryFatalError("Something went wrong here, did we have multiple tasks in flight?");
	}
#endif

	pThis->m_statsTaskId = CryLobbyInvalidTaskID;

	if (pThis->CheckCancelled())
	{
		return;
	}

	if (error == eCLE_Success)
	{
		// Store results
		for(uint8 i = 0; i < CRYSIS3_NUM_HISTORY_ENTRIES; ++i)
		{
			CRY_ASSERT(!pThis->m_pPreviousWeaponStats[i]);
			if(i < numResults)
			{
				if( pResults )
				{
					pThis->m_pPreviousWeaponStats[i] = new SCrysis3WeaponStats();
					(*pThis->m_pPreviousWeaponStats[i]) = (*pResults);
				}
			}
			else
			{
				pThis->m_pPreviousWeaponStats[i] = NULL; 
			}
			++pResults; 
		}

		if( ICrysis3Lobby *pC3Lobby = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby() )
		{
			// Begin stat history task chaining
			if( pC3Lobby->GetCrysis3Stats()->LoadC3KillsByDamageTypeStatsHistory( pThis->m_userID, &pThis->m_statsTaskId, LoadKillsByDamageTypeStatsHistoryCb, pThis ) == eCLE_Success )
			{
				pThis->m_statsDownloadState = eSDS_DownloadingKillsByDamageTypeStatsHistory;
			}
			else
			{
				CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats Request to load weapon stats - game history -  failed" );
				pThis->m_statsDownloadState = eSDS_Failed;
			}
		}
		else
		{
			CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "CRemoteStats::LoadOnlineStats C3 Lobby doesn't exist" );
			pThis->m_statsDownloadState = eSDS_Failed;
		}	
		
	}
	else
	{
		pThis->m_statsDownloadState = eSDS_Failed;
	}

	//If done with flow, callback
	if( pThis->m_cb && pThis->m_statsDownloadState == eSDS_Failed)
	{
		(pThis->m_cb)( false, pThis, pThis->m_cbArg );
	}
}

//------------------------------------------
void CRemoteStats::LoadKillsByDamageTypeStatsHistoryCb( CryLobbyTaskID taskID, ECryLobbyError error, SCrysis3KillsByDamageTypeStats *pResults, const uint32 numResults, void *arg )
{
	CRemoteStats *pThis = (CRemoteStats*) arg;

#ifndef _RELEASE
	if (pThis->m_statsTaskId != taskID)
	{
		CryFatalError("Something went wrong here, did we have multiple tasks in flight?");
	}
#endif

	pThis->m_statsTaskId = CryLobbyInvalidTaskID;

	if (pThis->CheckCancelled())
	{
		return;
	}

	if (error == eCLE_Success)
	{
		// Store results
		for(uint8 i = 0; i < CRYSIS3_NUM_HISTORY_ENTRIES; ++i)
		{
			CRY_ASSERT(!pThis->m_pPreviousKillsByDamageTypeStats[i]);
			if(i < numResults)
			{
				if( pResults )
				{
					pThis->m_pPreviousKillsByDamageTypeStats[i] = new SCrysis3KillsByDamageTypeStats();
					(*pThis->m_pPreviousKillsByDamageTypeStats[i]) = (*pResults);
				}
			}
			else
			{
				pThis->m_pPreviousKillsByDamageTypeStats[i] = NULL; 
			}
			++pResults; 
		}

		// Finally done!
		pThis->m_statsDownloadState = eSDS_Done;
		
	}
	else
	{
		pThis->m_statsDownloadState = eSDS_Failed;
	}

	//done with task flow, call callback
	if( pThis->m_cb )
	{
		(pThis->m_cb)( pThis->m_statsDownloadState == eSDS_Done, pThis, pThis->m_cbArg );
	}
}

uint32 CRemoteStats::GetXpHistoryDelta( uint8 pastIndex ) const
{
	CStatsEntityIdRegistry* pIdRegistry = g_pGame->GetStatsEntityIdRegistry();
	if( pIdRegistry )
	{
		SCrysis3ScopedPlayerStats* pScopedPlayerStats = GetScopedStatsHistory(pastIndex); 
		if(pScopedPlayerStats)
		{
			return pScopedPlayerStats->m_totals.m_xp; 
		}
	}
	return 0;
}

uint32 CRemoteStats::GetXpHistoryAverage( uint8 numGamesToAverageOver ) const
{
	uint32 totalXp = 0; 
	uint32 avgXp	 = 0;
	if(numGamesToAverageOver > 0)
	{
		const uint8 numIterations = MIN(CRYSIS3_NUM_HISTORY_ENTRIES, numGamesToAverageOver);
		for(uint8 i = 0; i < numIterations; ++i)
		{
			totalXp += GetXpHistoryDelta(i);
		}
		avgXp = totalXp / numIterations; 
	}

	return avgXp; 
}

void CRemoteStats::Cancel()
{
	if (m_statsTaskId != CryLobbyInvalidTaskID)
	{
		CryLog("CRemoteStats::Cancel()");
		m_userID = CryUserInvalidID;
		m_cb = NULL;
		m_bCancelled = true;
		m_statsDownloadState = eSDS_Unknown;
	}
}

bool CRemoteStats::CheckCancelled()
{
	if (m_bCancelled)
	{
		CryLog("CRemoteStats::CheckCancelled() task is cancelled, have new task = %s", m_userID.IsValid() ? "true" : "false");
		m_bCancelled = false;

		if (m_userID.IsValid())
		{
			LoadOnlineStats(m_userID, m_cb, m_cbArg, m_bLoadStatHistory);
		}

		return true;
	}
	else
	{
		return false;
	}
}
