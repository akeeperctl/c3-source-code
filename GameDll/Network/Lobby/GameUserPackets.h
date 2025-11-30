/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2009.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Game side definitions for lobby user packets

-------------------------------------------------------------------------
History:
- 12:03:2010 : Created By Ben Parbury

*************************************************************************/

#include "ICryLobby.h"
#include "CryLobbyPacket.h"

#pragma once

enum GameUserPacketDefinitions
{
	eGUPD_LobbyStartCountdownTimer = CRYLOBBY_USER_PACKET_START,
	eGUPD_LobbyGameHasStarted,
	eGUPD_LobbyEndGame,
	eGUPD_LobbyEndGameResponse,
	eGUPD_LobbyUpdatedSessionInfo,
	eGUPD_SetTeam,
	eGUPD_SendChatMessage,								// Clients request to send a message to other players
	eGUPD_ChatMessage,										// Server sent message to all appropriate other players.
	eGUPD_ReservationClientIdentify,			// Sent by clients after joined game to identify self to game server so it can check if client passes reserve checks (if any)
	eGUPD_SyncPlaylistContents,						// Sync entire playlist
	eGUPD_SetGameVariant,
	eGUPD_SyncPlaylistRotation,
	eGUPD_UpdateCountdownTimer,
	eGUPD_RequestAdvancePlaylist,
	eGUPD_SyncExtendedServerDetails,
	eGUPD_DetailedServerInfoRequest,
	eGUPD_DetailedServerInfoResponse,
	eGUPD_LobbyChallengeChosen,						// Server request to send lobby challenge to a client
	eGUPD_SquadChallengeChosen,
	eGUPD_NotifyRemoteSquadChallengeProgressGained,
	eGUPD_ServerBounceSquadChallengeChosenToTarget,
	eGUPD_ServerBounceSquadChallengeProgressToTarget,

	eGUPD_End
};

