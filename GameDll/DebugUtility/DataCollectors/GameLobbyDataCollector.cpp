#include <StdAfx.h>
#include "GameLobbyDataCollector.h"

#if ENABLE_RELEASE_DEBUG_INFO_SCREEN
#include "ICryLobby.h"
#include "ICrysis3Lobby.h"
#include "Network/Lobby/GameLobby.h"

void CGameLobbyDataCollector::Init()
{

}

const bool CGameLobbyDataCollector::Enabled() const
{
	return true; 
}

void CGameLobbyDataCollector::GetCollectedData(TTextBuffer& buffer)
{
	CGameLobby* pGameLobby = g_pGame->GetGameLobby();
	if(pGameLobby)
	{
		// IS HOST? 
		buffer.append("[IsHost] ");
		buffer.append( pGameLobby->IsServer()? "TRUE" : "FALSE");
		buffer.append("\n");

		// Session details
		const char * pSessionName = NULL;
		char sessionID[CRYSESSIONID_STRINGLEN];
		sessionID[0] = 0;

		pSessionName = pGameLobby->GetSessionName();
		if (pSessionName && pSessionName[0]==0)
		{
			pSessionName=NULL;
		}
		pGameLobby->GetSessionIDAsString(sessionID, CRYSESSIONID_STRINGLEN);
		buffer.append("[Session Name] ");
		buffer.append(pSessionName ? pSessionName : "NULL" );
		buffer.append("\n");

		buffer.append("[Session ID] ");
		buffer.append(sessionID[0] ? sessionID : "NULL");
		buffer.append("\n");
		buffer.append("\n");

		// GAME LOBBY STATE 
		ELobbyState state = pGameLobby->GetState();

		// LOBBY STATE 
		const char* pLobbyStateStr = "unknown";
		switch( state )
		{
		case	eLS_None:						pLobbyStateStr = "eLS_None";
			break;
		case	eLS_Initializing:		pLobbyStateStr = "eLS_Initializing";
			break;
		case	eLS_FindGame:				pLobbyStateStr = "eLS_FindGame";
			break;
		case	eLS_JoinSession:		pLobbyStateStr = "eLS_JoinSession";
			break;
		case	eLS_Lobby:					pLobbyStateStr = "eLS_Lobby";
			break;
		case	eLS_PreGame:				pLobbyStateStr = "eLS_PreGame";
			break;
		case	eLS_PostGame:				pLobbyStateStr = "eLS_PostGame";
			break;
		case	eLS_Game:						pLobbyStateStr = "eLS_Game";
			break;
		case	eLS_EndSession:			pLobbyStateStr = "eLS_EndSession";
			break;
		case	eLS_GameEnded:			pLobbyStateStr = "eLS_GameEnded";
			break;
		case	eLS_Leaving:				pLobbyStateStr = "eLS_Leaving";
			break;
		}

		buffer.append("[Lobby state] ");
		buffer.append(pLobbyStateStr);
		buffer.append("\n");

		// Playlist / variant data
		if(state != eLS_None)
		{
			CryFixedStringT<16> tempStr; 
			buffer.append("[PlaylistID] ");
			tempStr.Format("%u  ",GameLobbyData::GetPlaylistId());
			buffer.append(tempStr.c_str());
			buffer.append("	[VariantID] ");
			tempStr.Format("%u  ",GameLobbyData::GetVariantId());
			buffer.append(tempStr.c_str());
			buffer.append("\n");
		}

		// MIGRATION STATE
		const char* pMigrateStateStr = "unknown";
		switch(g_pGame->GetHostMigrationState() )
		{
		case	CGame::eHMS_NotMigrating:			 pMigrateStateStr = "eHMS_NotMigrating";
			break;
		case	CGame::eHMS_WaitingForPlayers: pMigrateStateStr = "eHMS_WaitingForPlayers";
			break;
		case	CGame::eHMS_Resuming:					 pMigrateStateStr = "eHMS_Resuming";
			break;
		}

		buffer.append("[Migration state] ");
		buffer.append(pMigrateStateStr);
		buffer.append("\n");

		uint8 numMigrations = pGameLobby->GetTotalNumMigrations();
		CryFixedStringT<32> tempStr; 
		tempStr.Format("%u", numMigrations);
		buffer.append("[Num Migrations] ");
		buffer.append(tempStr.c_str());
		buffer.append("\n");
		if(numMigrations > 0)
		{
			float lastMigrateStamp = pGameLobby->GetLastMigrationTimestamp();
			int diff = static_cast<int>(gEnv->pTimer->GetFrameStartTime().GetSeconds() - lastMigrateStamp); 
			if(diff >= 60)
			{
				tempStr.Format(" %d min %d sec ago", static_cast<int>(diff / 60), diff % 60);
			}
			else
			{
				tempStr.Format("%d sec ago", diff);
			}
			buffer.append("[Last Migration] ", tempStr.c_str());
			buffer.append("\n");
		}

		buffer.append("\n");

		// PLAYERS IN LOBBY   
		buffer.append("[Session Names]");
		buffer.append("\n");
		const SSessionNames& sessionNames = pGameLobby->GetSessionNames();
		int count = sessionNames.m_sessionNames.size();
		if(count > 0)
		{
			CryFixedStringT<CRYLOBBY_USER_GUID_STRING_LENGTH> uidString;
			for( int iUser = 0; iUser < count; iUser++ )
			{
				const SSessionNames::SSessionName& nameStruct = sessionNames.m_sessionNames[ iUser ];
				if(nameStruct.m_userId.get())
				{
					uidString = nameStruct.m_userId.get()->GetGUIDAsString();
				}
				else
				{
					uidString = "UNKNOWN"; 
				}

				buffer.append("[USERNAME] "); 
				buffer.append(nameStruct.m_name);

				buffer.append("   [UID] "); 
				buffer.append(uidString.c_str());

				// 2 users per line
				if(iUser %2 > 0)
				{
					buffer.append("\n");
				}
				else
				{
					buffer.append("	");
				}
			}
		}
		else
		{
			buffer.append("None");
			buffer.append("\n \n");
		}
	}
}

CGameLobbyDataCollector::CGameLobbyDataCollector()
{

}

CGameLobbyDataCollector::~CGameLobbyDataCollector()
{

}

const char* CGameLobbyDataCollector::GetIdentifier() const
{
	return "GAME LOBBY";
}

#endif // ENABLE_RELEASE_DEBUG_INFO_SCREEN
