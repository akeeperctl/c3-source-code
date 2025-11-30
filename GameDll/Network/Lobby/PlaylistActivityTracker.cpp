/*************************************************************************
  Crytek Source File.
  Copyright (C), Crytek Studios, 2012.
 -------------------------------------------------------------------------
  $Id$
  $DateTime$
  Description: PlaylistActivityTracker - retrieves counts of current playlist activity
  
 -------------------------------------------------------------------------
  History:
  - 05:01:2012: Created by Andrew Blackwell
	- 23:03:2012: Rebuilt to use census data

*************************************************************************/

//////////////////////////////////////////////////////////////////////////
// Pre-compiled Header
#include "StdAfx.h"
// This Include
#include "PlaylistActivityTracker.h"

// Game Includes
#include "Game.h"
#include "Network/Lobby/GameLobby.h"
#include "PlaylistManager.h"
#include "GameRules.h"

// Engine Includes
#include "ICrysis3Lobby.h"

const float k_activityUpdateFrequency = 30.0f;		//1 min, just depends on how up to date we want this to be


//------------------------------------------------------------------------
// Constructor
CPlaylistActivityTracker::CPlaylistActivityTracker()
:	m_timeToNextCensusCache( 0.0f )
{
	m_activityData.resize( PAT_MAX_PLAYLISTS );
}

//------------------------------------------------------------------------
// Destructor
CPlaylistActivityTracker::~CPlaylistActivityTracker()
{

}


//------------------------------------------------------------------------
void CPlaylistActivityTracker::Update( float dt )
{
	if( m_timeToNextCensusCache <= 0.0f )
	{
		if( ICryLobbyService* pLobby = gEnv->pLobby->GetLobbyService( gEnv->pLobby->GetLobbyServiceType() ) )
		{
			if( ICrysis3Lobby* pC3Lobby = pLobby->GetCrysis3Lobby() )
			{
				const SCensusData& censusData = pC3Lobby->GetCensusData();
				if( censusData.lastUpdated != 0.0f )
				{
					if( CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager() )
					{
						//we actually have data, gather it
						DynArray< SCensusData::SAttribute >::const_iterator attIt = censusData.attributes.begin();
						DynArray< SCensusData::SAttribute >::const_iterator attEnd = censusData.attributes.end();

						for( ; attIt < attEnd; ++attIt )
						{
							DynArray< SCensusData::SElement >::const_iterator elemIt = attIt->elements.begin();
							DynArray< SCensusData::SElement >::const_iterator elemEnd = attIt->elements.end();

							int dataType = 0;
							if( stricmp( attIt->name, "playlist" ) == 0 )
							{
								for( ; elemIt < elemEnd; ++elemIt )
								{
									if( const SPlaylist* pPlaylist = pPlaylistManager->GetPlaylistByUniqueName( elemIt->strValue ) )
									{
										uint32 destIndex = pPlaylistManager->GetPlaylistIndex( pPlaylist->id );

										if( destIndex >= m_activityData.size() )
										{
											m_activityData.resize( destIndex+1 );
											CryLog( "PAT: Increasing activity data size to cope with playlist index %d", destIndex );
										}

										cry_strncpy( m_activityData[ destIndex ].name, elemIt->strValue, PAT_MAX_LEN_PLAYLIST_NAME );
										m_activityData[ destIndex ].id = pPlaylist->id;
										m_activityData[ destIndex ].nGames = elemIt->nGames;
										m_activityData[ destIndex ].nPlayers = elemIt->nPlayers;

										CryLog( "PAT: adding record of playlist %d %s 0x%x %p", destIndex, elemIt->strValue, pPlaylist->id, pPlaylist );
									}
								}
							}
							else if( stricmp( attIt->name, "playlist_variant_id" ) == 0 )
							{
								for( ; elemIt < elemEnd; ++elemIt )
								{
									uint32 destPlaylistIdx = elemIt->intValue / PAT_MAX_VARIANTS;
									uint32 destVariantIdx = elemIt->intValue % PAT_MAX_VARIANTS;

									if( destPlaylistIdx >= m_activityData.size() )
									{
										m_activityData.resize( destPlaylistIdx+1 );
										CryLog( "PAT: Increasing activity data size to cope with playlist index %d", destPlaylistIdx );
									}

									//Variant Index can't go out of bounds as it is generated from a mod
									VariantActivity& currentVariant = m_activityData[ destPlaylistIdx ].variants[ destVariantIdx ];

									currentVariant.nPlayers = elemIt->nPlayers;
									currentVariant.nGames = elemIt->nGames;
									currentVariant.id = destVariantIdx;
								}
							}
							else if (strstr(attIt->name, "c3mode_"))
							{
								const char *pGameModeName = attIt->name + 7;

								int gameModeInt = eGM_INVALID_GAMEMODE;
								const bool bFoundMode = AutoEnum_GetEnumValFromString(pGameModeName, CGameRules::S_GetGameModeNamesArray(), eGM_NUM_GAMEMODES, &gameModeInt);
								if (bFoundMode)
								{
									for( ; elemIt < elemEnd; ++elemIt )
									{
										int index = 0;
										if (elemIt->intValue == (int) SGameModeDetails::eAT_Ranked)
										{
											index = (int) SGameModeActivity::eI_Ranked;
										}
										else if (elemIt->intValue == (int) SGameModeDetails::eAT_UnRanked)
										{
											index = (int) SGameModeActivity::eI_UnRanked;
										}

										m_gameModesActivity[gameModeInt].nGames[index] = elemIt->nGames;
										m_gameModesActivity[gameModeInt].nPlayers[index] = elemIt->nPlayers;
									}
								}
							}
						}
					}

					m_timeToNextCensusCache = k_activityUpdateFrequency;
				}
			}
		}
	}
	else
	{
		m_timeToNextCensusCache -= dt;
	}
}

//------------------------------------------------------------------------
bool CPlaylistActivityTracker::JoinedPlaylist( ILevelRotation::TExtInfoId playlistId, uint32 variantId )
{
	//don't need to record our own data with census
	return true;
}

//------------------------------------------------------------------------
bool CPlaylistActivityTracker::CreatedGame( ILevelRotation::TExtInfoId playlistId, uint32 variantId )
{
	//don't need to record our own data with census
	return true;
}

//------------------------------------------------------------------------
bool CPlaylistActivityTracker::RequestCurrentActivity( PlayListActivityCallback callback )
{
	//don't need to request data with census
	return true;
}

//------------------------------------------------------------------------
bool CPlaylistActivityTracker::GetCachedActivity( ILevelRotation::TExtInfoId playlistId, uint32& players, uint32& games ) const
{
	bool exists = false;

	for( uint32	i = 0; i < PAT_MAX_PLAYLISTS; i++ )
	{
		if( m_activityData[ i ].id == playlistId )
		{
			players = m_activityData[ i ].nPlayers;
			games = m_activityData[ i ].nGames;
			exists = true;
			break;
		}
	}

	return exists;
}

//------------------------------------------------------------------------
bool CPlaylistActivityTracker::GetCachedActivity( ILevelRotation::TExtInfoId playlistId, uint32 variantId, uint32& players, uint32& games ) const
{
	bool exists = false;
	
	for( uint32	i = 0; i < PAT_MAX_PLAYLISTS; i++ )
	{
		if( m_activityData[ i ].id == playlistId )
		{
			const PlaylistActivity& playlist = m_activityData[ i ];
			for( uint32	 j = 0; j < PAT_MAX_VARIANTS; j++ )
			{
				if( playlist.variants[ j ].id == variantId )
				{
					players = playlist.variants[ j ].nPlayers;
					games = playlist.variants[ j ].nGames;
					exists = true;
					break;
				}
			}
			break;
		}
	}

	return exists;
}

//------------------------------------------------------------------------
void CPlaylistActivityTracker::GetCachedActivity( EGameMode gameMode, bool bRanked, uint32 &players, uint32 &games ) const
{
	int index = (int) (bRanked ? SGameModeActivity::eI_Ranked : SGameModeActivity::eI_UnRanked);

	players = m_gameModesActivity[(int) gameMode].nPlayers[index];
	games   = m_gameModesActivity[(int) gameMode].nGames[index];
}

//------------------------------------------------------------------------
void CPlaylistActivityTracker::SetState( EActivityTrackerState state )
{
	//no internal state with census
}



