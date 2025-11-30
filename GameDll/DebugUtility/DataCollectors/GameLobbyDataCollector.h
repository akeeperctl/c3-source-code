////////////////////////////////////////////////////////////////////////////
//
//  Crytek Engine Source File.
//  Copyright (C), Crytek Studios, 2002.
// -------------------------------------------------------------------------
//  File name:   CGameLobbyDataCollector
//  Created:     03/10/2012
//  Description: Data gatherer to output debug information for the GameLobby.  
//
////////////////////////////////////////////////////////////////////////////

#ifndef _GAMELOBBY_DATA_COLLECTOR_
#define _GAMELOBBY_DATA_COLLECTOR_

#if ENABLE_RELEASE_DEBUG_INFO_SCREEN

#include "DebugUtility/IDebugDataCollector.h"

class CGameLobbyDataCollector : public IDebugDataCollector
{
public:

	CGameLobbyDataCollector();
	virtual ~CGameLobbyDataCollector(); 

	// IDebugDataCollector
	virtual void Init();

	virtual const bool Enabled() const; 

	virtual const char* GetIdentifier() const; 

	virtual void GetCollectedData(TTextBuffer& buffer);
	//~IDebugDataCollector

private:
};

#endif // ENABLE_RELEASE_DEBUG_INFO_SCREEN

#endif // _GAMELOBBY_DATA_COLLECTOR_
