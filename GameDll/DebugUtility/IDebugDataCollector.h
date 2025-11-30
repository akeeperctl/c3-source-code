////////////////////////////////////////////////////////////////////////////
//
//  Crytek Engine Source File.
//  Copyright (C), Crytek Studios, 2012.
// -------------------------------------------------------------------------
//  File name:   IDebugDataCollector
//  Created:     03/10/2012
//  Description: Interface class for data gatherers. Small lightweight classes used
//							 to collect + output data values from a related area. (e.g. network 
//							 Data gatherer). 
//
////////////////////////////////////////////////////////////////////////////

#ifndef _IDEBUGDATACOLLECTOR_
#define _IDEBUGDATACOLLECTOR_

#if ENABLE_RELEASE_DEBUG_INFO_SCREEN

typedef CryFixedStringT<1024> TTextBuffer;

class IDebugDataCollector
{
public:

	IDebugDataCollector(){}
	virtual ~IDebugDataCollector(){};

	virtual void Init() = 0;

	// Desc: If not enabled, this data collector will not be output to screen when the Debug data collection hub cycles output sources. 
	virtual const bool Enabled() const = 0; 

	// Desc: return Identifier for this data collector
	virtual const char* GetIdentifier() const = 0; 

	// Desc: Output any desired data to the screen
	virtual void GetCollectedData(TTextBuffer& buffer) = 0;

private:

};
#endif //ENABLE_RELEASE_DEBUG_INFO_SCREEN

#endif // __IDEBUGDATACOLLECTOR_
