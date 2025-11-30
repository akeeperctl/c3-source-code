////////////////////////////////////////////////////////////////////////////
//
//  Crytek Engine Source File.
//  Copyright (C), Crytek Studios, 2012.
// -------------------------------------------------------------------------
//  File name:   DebugDataCollectionHub
//  Created:     03/10/2012
//  Description: Manager for a collection of IDataCollectors, still enabled in _RELEASE mode
//							 Enables Debug data output on secret button combo press (if enabled by 
//							 certain systems e.g. parse enabled value from Blaze server config)	
//							 Allows selection between various registered IDataCollectors to output desired data. 
//							 e.g. NetworkDataCollector / GameModeDataCollector / etc. 
//
//							 TODO - allow external systems to register their own externally managed IDataCollector *s?
//
////////////////////////////////////////////////////////////////////////////

#ifndef _DEBUG_DATA_COLLECTION_HUB_
#define _DEBUG_DATA_COLLECTION_HUB_


#if ENABLE_RELEASE_DEBUG_INFO_SCREEN

#include "IInput.h"

#include "DebugUtility/IDebugDataCollector.h"

// Embedded collectors
#include "DebugUtility/DataCollectors/NetworkDataCollector.h"
#include "DebugUtility/DataCollectors/GameLobbyDataCollector.h"

class CDebugDataCollectionHub : public IInputEventListener
{
public:
	typedef CryFixedStringT<1024> TTextBuffer;

	CDebugDataCollectionHub();
	~CDebugDataCollectionHub(); 

	virtual void Init();
	void ServerEnable() { m_bServerEnabled = true; }

	void Update(const float dt); 

	void RegisterDataCollector(IDebugDataCollector* pDataCollector); 
	void UnregisterDataCollector(IDebugDataCollector* pDataCollector); 

	// IInputEventListener
	bool OnInputEvent( const SInputEvent &event );
	bool OnInputEventUI( const SInputEvent &event );
	// ~IInputEventListener

	static const TTextBuffer& GetTextBuffer();

private:

	void Show(const bool bShow);
	void OnSecretKeyComboInput();
	bool SelectNextIndex(); 
	void SyncHubAndFlashStates(); 

	uint8 GetNumEnabledCollectors() const;
	uint8 GetSelectedIndexIgnoringDisabled() const; 

	static TTextBuffer m_textBuffer; 

	typedef std::vector<IDebugDataCollector*> TDataCollectorArray;
	TDataCollectorArray m_dataCollectors;

	// Locally managed Data collectors 
	CNetworkDataCollector m_networkDataCollector;
	CGameLobbyDataCollector m_gameLobbyDataCollector;

	// For activation input
	bool m_backButtonHeld;
	bool m_lBumperHeld; 
	bool m_rBumperHeld; 
	bool m_bServerEnabled; 
	bool m_bLocallyEnabled; 

	float m_timeSinceLastComboInput; 

	uint8 m_selectedIndex; 
};
#endif // ENABLE_RELEASE_DEBUG_INFO_SCREEN

#endif // _DEBUG_DATA_COLLECTION_HUB_
