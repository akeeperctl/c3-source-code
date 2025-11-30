////////////////////////////////////////////////////////////////////////////
//
//  Crytek Engine Source File.
//  Copyright (C), Crytek Studios, 2012.
// -------------------------------------------------------------------------
//  File name:   GameConnectionTracker
//  Created:     08/10/2012
//  Description: System to track the sequence of events from a user loading MP, until they actually get in game. 
//							 e.g. 'Quickmatch Select', 'Quickmatch Failed - reason - no sessions', 'Quickmatch Select', 
//							 'Quickmatch success - ...serverDetails...' 'loading', ' entered game'.
//							 A successful sequence of events will be logged out using a telemetry tracker with other useful stats
//							 e.g. total time taken from starting join attempts to actually getting into game
//
////////////////////////////////////////////////////////////////////////////

#ifndef _GAME_CONNECTION_TRACKER_
#define _GAME_CONNECTION_TRACKER_

#include "Network/Lobby/IGameLobbyEventListener.h"
#include "GameRulesTypes.h"
#include <ISystem.h>
#include "GameConnectionEvents.h"
#include "TelemetryCollector.h"

//#ifdef _RELEASE
#define GAME_CONNECTION_TRACKER_ENABLED 1
//#else
//#define GAME_CONNECTION_TRACKER_ENABLED 1
//#endif

#if GAME_CONNECTION_TRACKER_ENABLED

class CGameConnectionTracker : public IGameLobbyEventListener, public ISystemEventListener
{
public:

	CGameConnectionTracker();
	~CGameConnectionTracker(); 

	void Init(); 

	void ResetTrackedConnectionSequence(); 
	void SetCurrentConnectionMethod(const eConnectionMethod method); 

	void Update(const float dt);

	// IGameLobbyEventListener
	virtual void InsertedUser(CryUserID userId, const char *userName);
	virtual void SessionChanged(const CrySessionHandle inOldSession, const CrySessionHandle inNewSession) { }
	// ~IGameLobbyEventListener

	// ISystemEventListener
	virtual void OnSystemEvent( ESystemEvent event,UINT_PTR wparam,UINT_PTR lparam );
	// ~ISystemEventListener

	// Connection events
	void Event_OnOwnClientJoinedGameLobby(); 
	void Event_EnteredGame(); 
	void Event_MatchMakingFailed(); 
	void Event_MatchMakingSuccess(); 
	void Event_StartLoadLevel(); 
	void Event_Ping(CryUserID guid, SCryMatchMakingConnectionUID conUID, CryPing ping);

	void EndTrackingConnectionSequence(); 
private:

	void ClearEventBuffer();
	
	void LogTelemetry();
	void AddEvent( const SBaseGameConnectionEvent& event );
	void ProcessPendingMatchmakeFailEvents();

	// Various General Stats 
	eConnectionMethod m_lastConnectionMethod;						
	float							m_startedAnyConnectionAttemptTimeStamp; 
	float							m_startedLastConnectionAttemptTimeStamp; // starting to connect (any method e.g. clicks quickmatch / accepts friend invite)
	float							m_ownClientEnteredLobbyTimeStamp;	 // connecting to the game lobby (not actually *in* game yet)
	float							m_ownClientEnteredGameTimeStamp;	 // when user fully loads into game

	float							m_successfullMatchMakeTimeStamp; // quickmatch specific
	float							m_startedTryingToMatchmakeTimeStamp; // timestamp the first time the user quickMatches. If MM fails, then retries, this is *not* altered
	uint8							m_numFailedMatchMakeAttempts; 

	// Event buffer
	bool									 m_bLastMatchMakeFailEventSet; // Merge matchmake fail events into one telem event
	SGCMatchMakeFailEvent  m_lastMatchMakeFailEvent; 

	CRecordingBuffer			*m_pBuffer;
};


class CGameConnectionTelemProducer : public ITelemetryProducer
{
public:
	CGameConnectionTelemProducer( CRecordingBuffer* pInBuffer );
	virtual ~CGameConnectionTelemProducer();

	virtual ITelemetryProducer::EResult	ProduceTelemetry( char *pOutBuffer, int inMinRequired, int inBufferSize, int *pOutWritten );

private:

	typedef CryFixedStringT<256> EventDataString;

	CRecordingBuffer*						m_pDataBuffer;
	CRecordingBuffer::iterator	m_currentElement;
};

#endif // GAME_CONNECTION_TRACKER_ENABLED
#endif // _GAME_CONNECTION_TRACKER_
