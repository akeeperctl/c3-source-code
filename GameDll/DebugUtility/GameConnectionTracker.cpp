#include <StdAfx.h>
#include "GameConnectionTracker.h"

#if GAME_CONNECTION_TRACKER_ENABLED

#include "Utility/CryWatch.h"
#include "Network/FriendManager/GameFriendsMgr.h"
#include "Network/Lobby/GameLobby.h"
#include "GameRules.h"
#include "StatsEntityIdRegistry.h"
#include "StatsRecordingMgr.h"

#define DEBUG_CONNECTION_TRACKER 0

// Error logging
#if DEBUG_CONNECTION_TRACKER
#define LOG_CONNTRACK(...)			CryLogAlways("[ConnectionTracker]: " __VA_ARGS__)
#else
#define LOG_CONNTRACK(...)
#endif

#define CONNTRACKING_BUFFER_SIZE	1024

CGameConnectionTracker::CGameConnectionTracker():
m_successfullMatchMakeTimeStamp(0.0f)
,m_lastConnectionMethod(eCM_Unknown)
,m_startedAnyConnectionAttemptTimeStamp(0.0f)
,m_startedLastConnectionAttemptTimeStamp(0.0f)
,m_ownClientEnteredGameTimeStamp(0.0f)
,m_ownClientEnteredLobbyTimeStamp(0.0f)
,m_numFailedMatchMakeAttempts(0)
,m_startedTryingToMatchmakeTimeStamp(0.0f)
,m_bLastMatchMakeFailEventSet(false)
,m_pBuffer(NULL)
{

}

CGameConnectionTracker::~CGameConnectionTracker()
{
	CGameLobby *pGameLobby = g_pGame->GetGameLobby();
	if(pGameLobby)
	{
		pGameLobby->UnregisterGameLobbyEventListener(this);
	}

	GetISystem()->GetISystemEventDispatcher()->RemoveListener(this);

	SAFE_DELETE( m_pBuffer );
}

void CGameConnectionTracker::SetCurrentConnectionMethod( const eConnectionMethod method )
{
	LOG_CONNTRACK("SetCurrentConnectionMethod() - %s", ConnectionMethodToStr(method)); 

	// Create new buffer if needed
	if( m_pBuffer == NULL )
	{
		m_pBuffer = new CRecordingBuffer( CONNTRACKING_BUFFER_SIZE );

		if( m_pBuffer != NULL )
		{
			m_pBuffer->SetPacketDiscardCallback( NULL, NULL );
		}


		// Push back initial server timestamp
		if(ICryLobbyService* pLobbyService = gEnv->pLobby->GetLobbyService(eCLS_Online))
		{
			SGCBeginConnectionSequenceEvent newEvent;
			newEvent.m_timeStamp = 0.0f; 

			ICrysis3Lobby *pCrysis3Lobby				= pLobbyService->GetCrysis3Lobby();
			ICrysis3UserSettings *pUserSettings = pCrysis3Lobby->GetUserSettings();
			newEvent.m_serverTimestamp					= pUserSettings->GetServerTime(); 
			AddEvent(newEvent);
		}
	}

	// If this is the first time the user has attempted to connect via any method...
	const float timer = gEnv->pTimer->GetAsyncTime().GetSeconds();
	if(m_lastConnectionMethod == eCM_Unknown)
	{
		m_startedAnyConnectionAttemptTimeStamp = timer; 
		LOG_CONNTRACK("SetCurrentConnectionMethod() - First Attempt since their last successful connection"); 
	}

	// Matchmaking special cases
	if( m_lastConnectionMethod != eCM_MatchMake && method == eCM_MatchMake)
	{
		m_startedTryingToMatchmakeTimeStamp = timer;
	}
	else if( m_lastConnectionMethod == eCM_MatchMake && method != eCM_MatchMake )
	{
		ProcessPendingMatchmakeFailEvents();

		SGCMatchMakeUserAbandonEvent newEvent;
		newEvent.m_timeStamp = timer - m_startedAnyConnectionAttemptTimeStamp; 
		AddEvent(newEvent); 
	}

	// Handle player creating a lobby rather than ever joining
	if(method == eCM_CreatePrivateGame)
	{
		m_ownClientEnteredLobbyTimeStamp = timer; 
	}

	bool bPushEvent = true;
	if(method == eCM_MatchMake && m_lastConnectionMethod == eCM_MatchMake)
	{
		// Matchmaking special case (only push one attempt matchmake event)
		bPushEvent = false; 
	}

	// Store most recent connection method here. 
	m_lastConnectionMethod								  = method; 
	m_startedLastConnectionAttemptTimeStamp = timer; 

	if(bPushEvent)
	{
		SGCAttemptConnectionEvent newEvent;
		newEvent.m_connectionMethodChosen  = method; 
		newEvent.m_timeStamp = timer - m_startedAnyConnectionAttemptTimeStamp; 
		AddEvent(newEvent);
	}
}

void CGameConnectionTracker::Event_EnteredGame()
{
	m_ownClientEnteredGameTimeStamp = gEnv->pTimer->GetAsyncTime().GetSeconds(); 

	LOG_CONNTRACK("Event_EnteredGame() - %s", ConnectionMethodToStr(m_lastConnectionMethod)); 
	LOG_CONNTRACK("Time taken to reach game since last connection method selected  == %.3f secs", m_ownClientEnteredGameTimeStamp - m_startedLastConnectionAttemptTimeStamp); 
	LOG_CONNTRACK("Time taken to reach game since ANY connection method selected == %.3f secs", m_ownClientEnteredGameTimeStamp - m_startedAnyConnectionAttemptTimeStamp); 

	SGCEnteredGameEvent newEvent;
	newEvent.m_timeStamp = m_ownClientEnteredGameTimeStamp - m_startedAnyConnectionAttemptTimeStamp;


	CStatsEntityIdRegistry* pIdRegistry = g_pGame->GetStatsEntityIdRegistry();
	if( pIdRegistry )
	{
		CGameLobby* pLobby = g_pGame->GetGameLobby(); 
		newEvent.m_modeId = pIdRegistry->GetGameModeId( pLobby->GetLoadingGameModeName() );
		const char *pLevelName = pLobby->GetLoadingLevelName();
		const char *pStrippedLevelName = strstr(pLevelName, "/");
		newEvent.m_mapId = pIdRegistry->GetMapId(pStrippedLevelName ? (pStrippedLevelName + 1) : pLevelName );
	}


	AddEvent(newEvent);
}

void CGameConnectionTracker::Event_StartLoadLevel()
{
	LOG_CONNTRACK("Event_StartLoadLevel() - %s", ConnectionMethodToStr(m_lastConnectionMethod)); 

	SGCStartLoadLevelEvent newEvent;
	newEvent.m_timeStamp = gEnv->pTimer->GetAsyncTime().GetSeconds() - m_startedAnyConnectionAttemptTimeStamp;
	AddEvent(newEvent);
}

void CGameConnectionTracker::Event_Ping(CryUserID guid, SCryMatchMakingConnectionUID conUID, CryPing ping)
{
	LOG_CONNTRACK("Event_Ping() - GUID=\"%s\" conUID=\"%d\" ping=\"%d\"", guid.get()->GetGUIDAsString().c_str(), conUID.m_uid, ping); 

	SGCPingEvent newEvent;
	newEvent.m_timeStamp = gEnv->pTimer->GetAsyncTime().GetSeconds() - m_startedAnyConnectionAttemptTimeStamp;
	newEvent.m_guid = guid.get()->GetGUIDAsString();
	newEvent.m_conUID = conUID;
	newEvent.m_ping = ping;
	AddEvent(newEvent);
}


void CGameConnectionTracker::ResetTrackedConnectionSequence()
{
	LOG_CONNTRACK("ResetTrackedConnectionSequence()"); 
	m_lastConnectionMethod										= eCM_Unknown; 				
	m_startedAnyConnectionAttemptTimeStamp		= 0.0f; 
	m_ownClientEnteredLobbyTimeStamp					= 0.0f; 	 
	m_ownClientEnteredGameTimeStamp						= 0.0f; 	 
	m_numFailedMatchMakeAttempts							= 0; 
	m_successfullMatchMakeTimeStamp						= 0.0f; 
	m_startedLastConnectionAttemptTimeStamp		= 0.0f; 
	m_bLastMatchMakeFailEventSet							= false; 
	SAFE_DELETE( m_pBuffer );
}

void CGameConnectionTracker::EndTrackingConnectionSequence()
{
	const float timer = gEnv->pTimer->GetAsyncTime().GetSeconds();; 
	LOG_CONNTRACK("EndTrackingConnectionSequence() [abs] %.3f secs [Time taken since start] %.3f", timer, timer - m_startedAnyConnectionAttemptTimeStamp); 
	LOG_CONNTRACK("EndTrackingConnectionSequence() [Time taken for last method] %.3f ", timer - m_startedLastConnectionAttemptTimeStamp); 

	// Upload
	LogTelemetry(); 
}

void CGameConnectionTracker::LogTelemetry()
{
	LOG_CONNTRACK(" Log Telemetry() ");
	if(m_pBuffer == NULL || m_pBuffer->size() == 0)
	{
		LOG_CONNTRACK(" No data in buffer to submit to telemetry collector.. aborting");
		return;
	}
	LOG_CONNTRACK(" Submitting data to Telemetry collector");

	CStatsRecordingMgr	*pSRM=g_pGame->GetStatsRecorder();
	if (pSRM && (pSRM->GetSubmitPermissions()&CStatsRecordingMgr::k_submitConnectivityEventLogs))
	{
		CTelemetryCollector* pTelemCollector = static_cast<CTelemetryCollector*>(g_pGame->GetITelemetryCollector());
		if(pTelemCollector)
		{
			ITelemetryProducer* pProducer = new CGameConnectionTelemProducer( m_pBuffer ); // Producer now takes ownership of memory

			char* nameBase = "ConnectionTracking";

			CryFixedStringT<32> remoteFilename;
			remoteFilename.Format( "%s.xml", nameBase );

			pTelemCollector->SubmitTelemetryProducer( pProducer, remoteFilename.c_str() );
			m_pBuffer = NULL; // We don't own that buffer anymore
		}
	}
	ResetTrackedConnectionSequence(); 
}

void CGameConnectionTracker::Update( const float dt )
{
#if DEBUG_CONNECTION_TRACKER
	
	CryWatch("[Last Connection Method] %s", ConnectionMethodToStr(m_lastConnectionMethod)); 
	CryWatch("[Start ANY Connection Attempt TS] %.3f secs", m_startedAnyConnectionAttemptTimeStamp); 
	CryWatch("[Start LAST Connection Attempt TS] %.3f secs", m_startedLastConnectionAttemptTimeStamp); 

	if(m_ownClientEnteredLobbyTimeStamp)
	{
		CryWatch("[Entered Lobby TS] [Last] %.3f secs, [Total] %.3f secs", m_ownClientEnteredLobbyTimeStamp - m_startedLastConnectionAttemptTimeStamp, m_ownClientEnteredLobbyTimeStamp - m_startedAnyConnectionAttemptTimeStamp); 
	}
	else
	{
		CryWatch("[Entered Lobby TS] --N/A--");
	}

	if(m_ownClientEnteredGameTimeStamp > 0.0f)
	{
		CryWatch("[Entered Game TS] [Last] %.3f secs [Total] %.3f secs", m_ownClientEnteredGameTimeStamp - m_startedLastConnectionAttemptTimeStamp, m_ownClientEnteredGameTimeStamp - m_startedAnyConnectionAttemptTimeStamp); 
	}
	else
	{
		CryWatch("[Entered Game TS] --N/A--");
	}

	if(m_successfullMatchMakeTimeStamp > 0.0f)
	{
		CryWatch("[Time to successfully MM]  [rel] %.3f secs", m_successfullMatchMakeTimeStamp - m_startedTryingToMatchmakeTimeStamp); 
	}
	else
	{
		CryWatch("[Time to successfully MM] --N/A--");
	}

#endif 

}

void CGameConnectionTracker::ProcessPendingMatchmakeFailEvents()
{
	if(m_bLastMatchMakeFailEventSet)
	{
		AddEvent(m_lastMatchMakeFailEvent);
		m_bLastMatchMakeFailEventSet = false; 
	}
}

void CGameConnectionTracker::Event_OnOwnClientJoinedGameLobby()
{
	m_ownClientEnteredLobbyTimeStamp = gEnv->pTimer->GetAsyncTime().GetSeconds(); 
	LOG_CONNTRACK("Event_OnOwnClientJoinedGameLobby() %.3f secs", m_ownClientEnteredLobbyTimeStamp); 
	LOG_CONNTRACK("Time taken to reach lobby == [Last] %.3f secs [Total]", m_ownClientEnteredLobbyTimeStamp - m_startedLastConnectionAttemptTimeStamp, m_ownClientEnteredLobbyTimeStamp - m_startedAnyConnectionAttemptTimeStamp); 

	CGameLobby* pGameLobby = g_pGame->GetGameLobby();
	if(pGameLobby)
	{
		SGCJoinedSessionEvent newEvent;

		newEvent.m_timeStamp = (m_ownClientEnteredLobbyTimeStamp - m_startedAnyConnectionAttemptTimeStamp);
		pGameLobby->GetSessionIDAsString(newEvent.m_sessionID, CRYSESSIONID_STRINGLEN);

		AddEvent(newEvent);
	}

	ProcessPendingMatchmakeFailEvents();
}

void CGameConnectionTracker::Event_MatchMakingFailed()
{
	const float timer = gEnv->pTimer->GetAsyncTime().GetSeconds();
	++m_numFailedMatchMakeAttempts; 

	LOG_CONNTRACK("Event_MatchMakingFailed() [Abs] %.3f secs [Last] %.3f secs [Total] %.3f secs", timer, timer-m_startedLastConnectionAttemptTimeStamp, timer-m_startedTryingToMatchmakeTimeStamp); 
	LOG_CONNTRACK("total Number of failed attempts %u", m_numFailedMatchMakeAttempts); 

	if(!m_bLastMatchMakeFailEventSet)
	{
		m_lastMatchMakeFailEvent.m_timeStamp	= (timer - m_startedAnyConnectionAttemptTimeStamp);
		m_lastMatchMakeFailEvent.m_numFails		= 1; 
		m_bLastMatchMakeFailEventSet = true; 
	}
	else
	{
		// Merge 
		m_lastMatchMakeFailEvent.m_timeStamp = timer - m_startedAnyConnectionAttemptTimeStamp;
		++m_lastMatchMakeFailEvent.m_numFails;
	}
}

void CGameConnectionTracker::Event_MatchMakingSuccess()
{
	ProcessPendingMatchmakeFailEvents(); // If we were tracking a number of fails prior to this, we can go ahead and add the packet (fails are over!)

	m_successfullMatchMakeTimeStamp = gEnv->pTimer->GetAsyncTime().GetSeconds(); 
	LOG_CONNTRACK("Event_MatchMakingSuccess() [Abs] %.3f secs [Last] %.3f secs ", m_successfullMatchMakeTimeStamp, m_successfullMatchMakeTimeStamp-m_startedLastConnectionAttemptTimeStamp); 
	LOG_CONNTRACK("Time taken to successfully MM == %.3f secs [Attempts] %u", m_successfullMatchMakeTimeStamp - m_startedTryingToMatchmakeTimeStamp, m_numFailedMatchMakeAttempts+1); 

	SGCMatchMakeSuccessEvent newEvent;
	newEvent.m_timeStamp					= (m_successfullMatchMakeTimeStamp - m_startedAnyConnectionAttemptTimeStamp);
	newEvent.m_totalTimeSearching = m_successfullMatchMakeTimeStamp - m_startedTryingToMatchmakeTimeStamp; 
	newEvent.m_totalNumAttempts   = m_numFailedMatchMakeAttempts+1; 
	AddEvent(newEvent);
}

void CGameConnectionTracker::Init()
{
	CGameLobby *pGameLobby = g_pGame->GetGameLobby();
	CRY_ASSERT(pGameLobby);

	pGameLobby->RegisterGameLobbyEventListener(this);
	GetISystem()->GetISystemEventDispatcher()->RegisterListener(this);
}

void CGameConnectionTracker::InsertedUser( CryUserID userId, const char *userName )
{
	CryUserID localUserId = gEnv->pNetwork->GetLobby()->GetLobbyService()->GetUserID(g_pGame->GetExclusiveControllerDeviceIndex());
	if(userId == localUserId)
	{
		Event_OnOwnClientJoinedGameLobby(); 
	}
}

void CGameConnectionTracker::OnSystemEvent( ESystemEvent event,UINT_PTR wparam,UINT_PTR lparam )
{
	if(event == ESYSTEM_EVENT_LEVEL_GAMEPLAY_START && m_ownClientEnteredGameTimeStamp <= 0.0f && m_lastConnectionMethod != eCM_Unknown)
	{
		Event_EnteredGame();
	}
	else if(event == ESYSTEM_EVENT_LEVEL_LOAD_START && m_ownClientEnteredLobbyTimeStamp >= 0.0f)
	{
		Event_StartLoadLevel(); 
	}
}

void CGameConnectionTracker::AddEvent( const SBaseGameConnectionEvent& event )
{
	if( m_pBuffer )
	{
		m_pBuffer->AddPacket( event );
	}
}

ITelemetryProducer::EResult CGameConnectionTelemProducer::ProduceTelemetry( char *pOutBuffer, int inMinRequired, int inBufferSize, int *pOutWritten )
{
	LOG_CONNTRACK(" Produce Telemetry() ");

	ITelemetryProducer::EResult retVal = eTS_Available;
	uint32 outBufferIndex				= 0;
	const uint32 bufferSize			= inBufferSize;

	CRecordingBuffer::iterator end = m_pDataBuffer->end();
	bool bWrittenEnough = false;

	// Top level tag //
	TXMLString entryString; 
	if( m_currentElement == m_pDataBuffer->begin() )
	{
		entryString.Format( "<GameConnectionSequence>\n" );
		if( (outBufferIndex + entryString.length()) < bufferSize )
		{
			strncpy( pOutBuffer + outBufferIndex, entryString.c_str(), entryString.length() );
			outBufferIndex += entryString.length();
		}
	}

	// Main body //
	while( !bWrittenEnough && m_currentElement != end )
	{
		entryString.clear(); 
		
		switch( m_currentElement->type )
		{
		case EGCE_BeginConnectionSequence:					
			static_cast<SGCBeginConnectionSequenceEvent*>(&(*m_currentElement))->OutputAsXML(entryString);
			break;
		case EGCE_AttemptConnection:					
			static_cast<SGCAttemptConnectionEvent*>(&(*m_currentElement))->OutputAsXML(entryString);
			break;
		case EGCE_JoinedSession:					
			static_cast<SGCJoinedSessionEvent*>(&(*m_currentElement))->OutputAsXML(entryString);
			break;
		case EGCE_EnteredGame:					
			static_cast<SGCEnteredGameEvent*>(&(*m_currentElement))->OutputAsXML(entryString);
			break;
		case EGCE_MatchMakeFail:					
			static_cast<SGCMatchMakeFailEvent*>(&(*m_currentElement))->OutputAsXML(entryString);
			break;
		case EGCE_MatchMakeSuccess:					
			static_cast<SGCMatchMakeSuccessEvent*>(&(*m_currentElement))->OutputAsXML(entryString);
			break;
		case EGCE_MatchMakeUserAbandon:					
			static_cast<SGCMatchMakeUserAbandonEvent*>(&(*m_currentElement))->OutputAsXML(entryString);
			break;
		case EGCE_StartLoadLevel:					
			static_cast<SGCStartLoadLevelEvent*>(&(*m_currentElement))->OutputAsXML(entryString);
			break;
		case EGCE_Ping:					
			static_cast<SGCPingEvent*>(&(*m_currentElement))->OutputAsXML(entryString);
			break;
		default:			
			entryString.clear();
		}

		entryString.append("\n"); 

		// check we have space then add the data to the buffer
		if( (outBufferIndex + entryString.length()) < bufferSize )
		{
			strncpy( pOutBuffer + outBufferIndex, entryString.c_str(), entryString.length() );
			outBufferIndex += entryString.length();

			// successfully written event, move onto next
			m_currentElement++;
		}
		else
		{
			CRY_ASSERT_MESSAGE( static_cast<int>(outBufferIndex) >= inMinRequired, "Game Connection Telemetry event is too large to send" );
			bWrittenEnough = true;
		}
	}

	// Closing tag // 
	if( m_currentElement == end )
	{
		//close the top level XML tag
		entryString.clear(); 
		entryString.append( "</GameConnectionSequence>" );

		//check we're not going to run out of space
		if( (outBufferIndex + entryString.length()) < bufferSize )
		{
			strncpy( pOutBuffer + outBufferIndex, entryString.c_str(), entryString.length() );
			outBufferIndex += entryString.length();
			retVal = eTS_EndOfStream;
		}
	}

	*pOutWritten = outBufferIndex;

	LOG_CONNTRACK("ProduceTelemetry() - retval %d", retVal);

	return retVal;
}

CGameConnectionTelemProducer::CGameConnectionTelemProducer( CRecordingBuffer* pInBuffer )
	:	m_pDataBuffer( pInBuffer ),
	m_currentElement( pInBuffer->begin() )
{

}

CGameConnectionTelemProducer::~CGameConnectionTelemProducer()
{
	// delete the buffer, as we took ownership of it
	SAFE_DELETE( m_pDataBuffer );
}

#endif //GAME_CONNECTION_TRACKER_ENABLED
