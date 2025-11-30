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

#ifndef __PLAYLISTACTIVITYUTILITY_H__
#define __PLAYLISTACTIVITYUTILITY_H__


#define PAT_MAX_PLAYLISTS 16
#define PAT_MAX_VARIANTS 6
#define PAT_MAX_LEN_PLAYLIST_NAME 20

#include "GameRulesTypes.h"

//////////////////////////////////////////////////////////////////////////
// CPlaylistActivityTracker definition
class CPlaylistActivityTracker
{
public:
	//Constructor/Destructor
	CPlaylistActivityTracker();
	~CPlaylistActivityTracker();

//------------------------------------------------------------------------
// public types
	enum EActivityTrackerState
	{
		eATS_Idle,
		eATS_GetActivity,
		eATS_OnPlaylist,
	};

	struct VariantActivity
	{
		char		name[ PAT_MAX_LEN_PLAYLIST_NAME ];
		uint32	nPlayers;
		uint32	nGames;
		uint8		id;

		VariantActivity(): nPlayers( 0 ), nGames( 0 ), id( 0 ){}
	};

	struct PlaylistActivity
	{
		VariantActivity																variants[ PAT_MAX_VARIANTS ];
		char																					name[ PAT_MAX_LEN_PLAYLIST_NAME ];
		uint32																				nPlayers;
		uint32																				nGames;
		ILevelRotation::TExtInfoId										id;

		PlaylistActivity(): nPlayers( 0 ), nGames( 0 ), id( 0 )	{}
	};

	struct SGameModeActivity
	{
		enum EIndex
		{
			eI_Ranked,
			eI_UnRanked,
			eI_Num
		};

		SGameModeActivity()
		{
			for (int i = 0; i < (int) eI_Num; ++ i)
			{
				nPlayers[i] = 0;
				nGames[i] = 0;
			}
		}

		uint32 nPlayers[(int) eI_Num];
		uint32 nGames[(int) eI_Num];
	};

	typedef void			( *PlayListActivityCallback )( bool success, const PlaylistActivity* results, int numResults );
	
//------------------------------------------------------------------------
// public functions
	void Update( float dt );
	void SetState( EActivityTrackerState state );

	//'Advertise' joining a playlist
	//returns false if request fails to start
	bool JoinedPlaylist( ILevelRotation::TExtInfoId playlistId, uint32 variantId );

	//'Advertise' creating a game
	//returns false if request fails to start
	bool CreatedGame( ILevelRotation::TExtInfoId playlistId, uint32 variantId );

	//Request info on a playlist/playlists, with callback for results
	//returns false if request fails to start
	bool RequestCurrentActivity( PlayListActivityCallback callback = NULL );
	
	bool GetCachedActivity( ILevelRotation::TExtInfoId playlistId, uint32& players, uint32& games ) const;
	bool GetCachedActivity( ILevelRotation::TExtInfoId playlistId, uint32 variantId, uint32& players, uint32& games ) const;

	void GetCachedActivity(EGameMode gameMode, bool bRanked, uint32 &players, uint32 &games) const;
	
//------------------------------------------------------------------------
// private members
private:

	float							m_timeToNextCensusCache;
	//cache of playlist activity
	std::vector<PlaylistActivity>	m_activityData;

	SGameModeActivity m_gameModesActivity[eGM_NUM_GAMEMODES];
};


#endif //__PLAYLISTACTIVITYUTILITY_H__
