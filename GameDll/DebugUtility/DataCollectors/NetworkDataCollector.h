////////////////////////////////////////////////////////////////////////////
//
//  Crytek Engine Source File.
//  Copyright (C), Crytek Studios, 2002.
// -------------------------------------------------------------------------
//  File name:   NetworkDataCollector
//  Created:     03/10/2012
//  Description: Data gatherer to output debug information for Network related systems.  
//
////////////////////////////////////////////////////////////////////////////

#ifndef _NETWORK_DATA_COLLECTOR_
#define _NETWORK_DATA_COLLECTOR_

#if ENABLE_RELEASE_DEBUG_INFO_SCREEN

#include "DebugUtility/IDebugDataCollector.h"

class CNetworkDataCollector : public IDebugDataCollector
{
public:

	CNetworkDataCollector();
	virtual ~CNetworkDataCollector(); 

	// IDebugDataCollector
	virtual void Init();

	virtual const bool Enabled() const; 

	virtual const char* GetIdentifier() const; 

	virtual void GetCollectedData(TTextBuffer& buffer);
	//~IDebugDataCollector

private:

};

#endif // ENABLE_RELEASE_DEBUG_INFO_SCREEN

#endif // _NETWORK_DATA_COLLECTOR_
