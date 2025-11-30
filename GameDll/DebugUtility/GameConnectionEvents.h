////////////////////////////////////////////////////////////////////////////
//
//  Crytek Engine Source File.
//  Copyright (C), Crytek Studios, 2012.
// -------------------------------------------------------------------------
//  File name:   GameConnectionEvents
//  Created:     08/10/2012
//  Description: Event packets for use with GameConnectionTracker
//
////////////////////////////////////////////////////////////////////////////

#ifndef _GAME_CONNECTION_EVENTS_
#define _GAME_CONNECTION_EVENTS_

#include "RecordingBuffer.h"

enum eConnectionMethod
{
	eCM_Unknown = 0,
	eCM_MatchMake,
	eCM_JoinFriendsGame,
	eCM_AcceptFriendInvite,
	eCM_SquadJoinedGame,
	eCM_SquadAlreadyInGame,
	eCM_CreatePrivateGame,
	eCM_ServerBrowser,
};

static char* ConnectionMethodToStr(eConnectionMethod connectionMethod)
{
	switch(connectionMethod)
	{
	case	eCM_Unknown:								return "Unknown";
		break;																 
	case	eCM_MatchMake:							return "MatchMake";
		break;			
	case	eCM_JoinFriendsGame:				return "JoinFriendsGame";
		break;																 
	case	eCM_AcceptFriendInvite:			return "AcceptFriendInvite";
		break;			
	case	eCM_SquadJoinedGame:				return "SquadJoinedGame";
		break;																 
	case	eCM_SquadAlreadyInGame:			return "SquadAlreadyInGame";
		break;			
	case	eCM_CreatePrivateGame:			return "CreatePrivateGame";
		break;																 
	case	eCM_ServerBrowser:					return "ServerBrowser";
		break;			
	}
	return "ERROR";
}

enum EGameConnectionEvent
{
	EGCE_AttemptConnection = eRBPT_Custom,
	EGCE_JoinedSession,
	EGCE_EnteredGame,
	EGCE_MatchMakeFail,
	EGCE_MatchMakeSuccess,
	EGCE_MatchMakeUserAbandon,
	EGCE_BeginConnectionSequence,
	EGCE_StartLoadLevel,
	EGCE_Ping,
};

typedef CryFixedStringT<256> TXMLString;

//////////////////////////////////////////////////////////////////////////
// Base Class for Game Connection Events
struct SBaseGameConnectionEvent : public SRecording_Packet
{
	SBaseGameConnectionEvent(){}

	CTimeValue m_timeStamp;
};

//////////////////////////////////////////////////////////////////////////
// General Connection Events

struct SGCAttemptConnectionEvent : public SBaseGameConnectionEvent
{
	SGCAttemptConnectionEvent()
	{
		m_connectionMethodChosen = eCM_Unknown; 
		size = sizeof( SGCAttemptConnectionEvent );
		type = EGCE_AttemptConnection;
	}

	eConnectionMethod m_connectionMethodChosen; 

	void OutputAsXML(TXMLString& outStr)
	{
		CryFixedStringT<32> tempStr; 
		outStr.append("<AttemptConnection");

		tempStr.Format(" Method=\"%s\"", ConnectionMethodToStr(m_connectionMethodChosen));
		outStr.append(tempStr.c_str());

		tempStr.Format(" Timestamp=\"%.3f\"", m_timeStamp.GetSeconds() ); 
		outStr.append(tempStr.c_str());

		outStr.append(" />\n");
	}
};

struct SGCBeginConnectionSequenceEvent : public SBaseGameConnectionEvent
{
	SGCBeginConnectionSequenceEvent()
	{
		size = sizeof( SGCBeginConnectionSequenceEvent );
		type = EGCE_BeginConnectionSequence;
		m_serverTimestamp = 0; 
	}

	uint32 m_serverTimestamp; 

	void OutputAsXML(TXMLString& outStr)
	{
		CryFixedStringT<32> tempStr; 
		outStr.append("<BeginSequence");

		// Relative
		tempStr.Format(" Timestamp=\"%.3f\"", m_timeStamp.GetSeconds() ); 
		outStr.append(tempStr.c_str());

		tempStr.Format(" ServerTimestamp=\"%u\"", m_serverTimestamp); 
		outStr.append(tempStr.c_str());

		outStr.append(" />\n");
	}
};

struct SGCJoinedSessionEvent : public SBaseGameConnectionEvent
{
	SGCJoinedSessionEvent()
	{
		size = sizeof( SGCJoinedSessionEvent );
		type = EGCE_JoinedSession;
	}

	char m_sessionID[ CRYSESSIONID_STRINGLEN ];

	void OutputAsXML(TXMLString& outStr)
	{
		CryFixedStringT<64> tempStr; 
		outStr.append("<JoinedSession");

		tempStr.Format(" Timestamp=\"%.3f\"", m_timeStamp.GetSeconds());
		outStr.append(tempStr.c_str());
		tempStr.clear(); 

		tempStr.append(" SessionId=\"");
		tempStr.append(m_sessionID);
		tempStr.append("\"");

		outStr.append(tempStr.c_str());

		outStr.append(" />\n");
	}
};

struct SGCEnteredGameEvent : public SBaseGameConnectionEvent
{
	SGCEnteredGameEvent()
	{
		size = sizeof( SGCEnteredGameEvent );
		type = EGCE_EnteredGame;
		m_mapId		= 0; 
		m_modeId	= 0; 
	}

	uint16 m_mapId; 
	uint16 m_modeId; 

	void OutputAsXML(TXMLString& outStr)
	{
		CryFixedStringT<32> tempStr; 
		outStr.append("<EnteredGame ");

		tempStr.Format(" Timestamp=\"%.3f\"", m_timeStamp.GetSeconds());
		outStr.append(tempStr.c_str());

		tempStr.Format(" MapId=\"%u\"", m_mapId);
		outStr.append(tempStr.c_str());

		tempStr.Format(" ModeId=\"%u\"", m_modeId);
		outStr.append(tempStr.c_str());

		outStr.append(" />\n");
	}
};

struct SGCStartLoadLevelEvent : public SBaseGameConnectionEvent
{
	SGCStartLoadLevelEvent()
	{
		size = sizeof( SGCStartLoadLevelEvent );
		type = EGCE_StartLoadLevel;
	}

	void OutputAsXML(TXMLString& outStr)
	{
		CryFixedStringT<32> tempStr; 
		outStr.append("<StartLevelLoad");

		tempStr.Format(" Timestamp=\"%.3f\"", m_timeStamp.GetSeconds() ); 
		outStr.append(tempStr.c_str());

		outStr.append(" />\n");
	}
};


struct SGCPingEvent : public SBaseGameConnectionEvent
{
	SGCPingEvent()
	{
		size = sizeof( SGCPingEvent );
		type = EGCE_Ping;
		m_ping = 0;
	}

	CryFixedStringT<CRYLOBBY_USER_GUID_STRING_LENGTH> m_guid; 
	CryPing m_ping;
  SCryMatchMakingConnectionUID m_conUID;

	void OutputAsXML(TXMLString& outStr)
	{
		CryFixedStringT<256> tempStr; 
		outStr.append("<Ping");

		tempStr.Format(" Timestamp=\"%.3f\"", m_timeStamp.GetSeconds() ); 
		outStr.append(tempStr.c_str());

		tempStr.Format(" GUID=\"%s\"", m_guid.c_str());
		outStr.append(tempStr.c_str());

		tempStr.Format(" conUID=\"%d\"", m_conUID.m_uid);
		outStr.append(tempStr.c_str());

		tempStr.Format(" ping=\"%d\"", m_ping);
		outStr.append(tempStr.c_str());

		outStr.append(" />\n");
	}
};
//////////////////////////////////////////////////////////////////////////
// Matchmaking specific events

struct SGCMatchMakeFailEvent : public SBaseGameConnectionEvent
{
	SGCMatchMakeFailEvent()
	{
		m_numFails = 1; 
		size = sizeof( SGCMatchMakeFailEvent );
		type = EGCE_MatchMakeFail;
	}

	void OutputAsXML(TXMLString& outStr)
	{
		CryFixedStringT<32> tempStr; 
		outStr.append("<MatchMakeFail ");

		tempStr.Format(" Timestamp=\"%.3f\"", m_timeStamp.GetSeconds());
		outStr.append(tempStr.c_str());

		tempStr.Format(" TotalNumFails=\"%u\"", m_numFails);
		outStr.append(tempStr.c_str());

		outStr.append(" />\n");
	}

	uint8 m_numFails;
};

struct SGCMatchMakeSuccessEvent : public SBaseGameConnectionEvent
{
	SGCMatchMakeSuccessEvent()
	{
		m_totalTimeSearching = 0.0f; 
		m_totalNumAttempts	 = 0; 
		size = sizeof( SGCMatchMakeSuccessEvent );
		type = EGCE_MatchMakeSuccess;
	}

	float m_totalTimeSearching; 
	uint8 m_totalNumAttempts; 

	void OutputAsXML(TXMLString& outStr)
	{
		CryFixedStringT<32> tempStr; 
		outStr.append("<MatchMakeSuccess ");

		tempStr.Format(" TotalTimeSearching=\"%.3f\"", m_totalTimeSearching);
		outStr.append(tempStr.c_str());

		tempStr.Format(" TotalNumAttempts=\"%u\"", m_totalNumAttempts);
		outStr.append(tempStr.c_str());

		outStr.append(" />\n");
	}
};

struct SGCMatchMakeUserAbandonEvent : public SBaseGameConnectionEvent
{
	SGCMatchMakeUserAbandonEvent()
	{
		size = sizeof( SGCMatchMakeUserAbandonEvent );
		type = EGCE_MatchMakeUserAbandon;
	}

	void OutputAsXML(TXMLString& outStr)
	{
		CryFixedStringT<32> tempStr; 
		outStr.append("<MatchMakeUserAbandon ");

		tempStr.Format(" Timestamp=\"%.3f\"", m_timeStamp.GetSeconds());
		outStr.append(tempStr.c_str());

		outStr.append(" />\n");
	}
};


#endif // _GAME_CONNECTION_EVENTS_
