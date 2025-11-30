#include <StdAfx.h>
#include "DebugDataCollectionHub.h"

#if ENABLE_RELEASE_DEBUG_INFO_SCREEN

#include "HUD/Objects/HUD_NetworkDebug.h"
#include "HUD/HUDEventDispatcher.h"
#include "GameCVars.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/MenuDataMPNetworkDebug.h"

static const float s_screenStateSyncDelay = 1.0f; 
CDebugDataCollectionHub::TTextBuffer CDebugDataCollectionHub::m_textBuffer = TTextBuffer(); 

CDebugDataCollectionHub::CDebugDataCollectionHub():
m_backButtonHeld(false)
,m_lBumperHeld(false)
,m_rBumperHeld(false)
,m_selectedIndex(0)
,m_bServerEnabled(false)
,m_bLocallyEnabled(false)
,m_timeSinceLastComboInput(0.0f)
{
	// Push back any embedded data collectors
	m_dataCollectors.clear(); 
	m_dataCollectors.push_back(&m_networkDataCollector);
	m_dataCollectors.push_back(&m_gameLobbyDataCollector);

	if(gEnv->pInput)
	{
		gEnv->pInput->AddEventListener(this);
	}
}

CDebugDataCollectionHub::~CDebugDataCollectionHub()
{
	if(gEnv->pInput)
	{
		gEnv->pInput->RemoveEventListener(this);
	}
}

void CDebugDataCollectionHub::Init()
{
#if ! defined(_RELEASE)
  m_bServerEnabled = true;
#endif
}

void CDebugDataCollectionHub::Update( const float dt )
{
	CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();
	if(!m_dataCollectors.empty())
	{
		if(m_bServerEnabled && m_bLocallyEnabled && g_pGameCVars->g_releaseDebugInfoScreenAllowed)
		{
			CRY_ASSERT(m_selectedIndex < m_dataCollectors.size()); 
			IDebugDataCollector* pDataCollector = m_dataCollectors[m_selectedIndex]; 
			CRY_ASSERT(pDataCollector);
			if(pDataCollector->Enabled())
			{
				m_textBuffer.clear(); 

				// HEADER
				m_textBuffer.append("["); 
				m_textBuffer.append(pDataCollector->GetIdentifier()); 
				CryFixedStringT<32> countStr; 
				countStr.Format("-- %u / %u -- ", GetSelectedIndexIgnoringDisabled()+1, GetNumEnabledCollectors()); 
				m_textBuffer.append(countStr.c_str());
				m_textBuffer.append(" ]"); 
				m_textBuffer.append("\n"); 

				if (pFlashFrontEnd && pFlashFrontEnd->IsGameActive())
				{
					CryFixedStringT<32> keyComboStr;

#if defined(WIN32) || defined(WIN64)
					keyComboStr.append("HIDE DEBUG - [ LShift + RCtrl + P ]");  
#elif defined(PS3)
					keyComboStr.append("HIDE DEBUG - [ Select + LBumper + RBumper + Circle ]");  
#else
					keyComboStr.append("HIDE DEBUG - [ Back + LBumper + RBumper + B ]");  
#endif
					m_textBuffer.append(keyComboStr.c_str());

					m_textBuffer.append("\n"); 
					m_textBuffer.append("\n"); 
				}
				// ~HEADER

				pDataCollector->GetCollectedData(m_textBuffer);		
			}
		}


		// Ensure we stop updating + outputting if menu has closed for some unexpected reason
		m_timeSinceLastComboInput += dt; 
		if(m_timeSinceLastComboInput > s_screenStateSyncDelay) // small delay to allow flash to actually process menu commands we send before we claim we are no longer in sync
		{
			if(m_bLocallyEnabled)
			{
				if (pFlashFrontEnd)
				{
					const bool bInGame = pFlashFrontEnd->IsGameActive(); 
					if(!bInGame)
					{
						if(m_bLocallyEnabled && !CMenuMPNetworkDebug::IsActive())
						{
							m_bLocallyEnabled = false; 
						}
					}
				}
			}
		}
	}
}



bool CDebugDataCollectionHub::OnInputEvent( const SInputEvent &rInputEvent )
{
	CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();
	if (pFlashFrontEnd && !pFlashFrontEnd->IsGameActive() && pFlashFrontEnd->GetCurrentMenuScreen() == eFFES_main) // Dont allow whilst loader active
	{
		return false; 
	}

#if defined(PS3)
	const EKeyId Button_Back = eKI_PS3_Left;
	const EKeyId Button_LBumper = eKI_PS3_L1;
	const EKeyId Button_RBumper = eKI_PS3_R1;
	const EKeyId Button_Activate = eKI_PS3_Triangle;
#else
	const EKeyId Button_Back = eKI_XI_DPadLeft;
	const EKeyId Button_LBumper = eKI_XI_ShoulderL;
	const EKeyId Button_RBumper = eKI_XI_ShoulderR;
	const EKeyId Button_Activate = eKI_XI_Y;
#endif

	if(rInputEvent.deviceType==eIDT_Gamepad)
	{
		if(rInputEvent.keyId == Button_Back)
		{
			m_backButtonHeld = rInputEvent.state == eIS_Down;
		}
		else if(rInputEvent.keyId == Button_LBumper)
		{
			m_lBumperHeld = rInputEvent.state == eIS_Down;
		}
		else if(rInputEvent.keyId == Button_RBumper)
		{
			m_rBumperHeld = rInputEvent.state == eIS_Down;
		}
		else if(rInputEvent.state==eIS_Released && rInputEvent.keyId == Button_Activate && (m_backButtonHeld && m_lBumperHeld && m_rBumperHeld))
		{
			OnSecretKeyComboInput(); 
			return true;
		}
	}
	else if(rInputEvent.deviceType==eIDT_Keyboard)
	{
		const static uint modifierKeyCombo = eMM_RCtrl|eMM_LShift;
		if(rInputEvent.state==eIS_Released && rInputEvent.keyId == eKI_P && ((rInputEvent.modifiers & modifierKeyCombo) == modifierKeyCombo))
		{
			OnSecretKeyComboInput(); 
			return true;
		}
	}

	return false;
}

void CDebugDataCollectionHub::OnSecretKeyComboInput()
{
	if(m_bServerEnabled)
	{
		m_timeSinceLastComboInput = 0.0f; 
		SyncHubAndFlashStates();

		// Perform standard user request logic
		if(!m_bLocallyEnabled)
		{
			Show(true); 
			m_bLocallyEnabled = true; 
			m_selectedIndex = 0; 
		}
		else
		{
			const bool bShownAllData = SelectNextIndex();
			if(bShownAllData) // turn off when cycled through all screens, when in game
			{
				CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();
				if (pFlashFrontEnd && pFlashFrontEnd->IsGameActive()) // in-game menu hasn't got a back button, front end does.
				{
					Show(false); 
					m_bLocallyEnabled = false; 
				}
			}
		}
	}
}

// Flash state + hub state can become out of sync e.g. we are enabled , but flash window has closed due to some unexpected event. 
// Re sync. 
void CDebugDataCollectionHub::SyncHubAndFlashStates()
{
	CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();
	if (pFlashFrontEnd)
	{
		const bool bInGame = pFlashFrontEnd->IsGameActive(); 
		if(!bInGame)
		{
			if(m_bLocallyEnabled && !CMenuMPNetworkDebug::IsActive())
			{
				pFlashFrontEnd->Execute(CFlashFrontEnd::eFECMD_goto, "network_debug");
			}
			else if(!m_bLocallyEnabled && CMenuMPNetworkDebug::IsActive())
			{
				pFlashFrontEnd->Execute(CFlashFrontEnd::eFECMD_back, "");
			}
		}
	}
}

void CDebugDataCollectionHub::Show(const bool bShow)
{
	CFlashFrontEnd *pFlashFrontEnd = g_pGame->GetFlashMenu();
	if (pFlashFrontEnd)
	{
		const bool bInGame = pFlashFrontEnd->IsGameActive(); 
		if(bShow)
		{
			if(bInGame)
			{
				CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_EnableNetworkDebug)); 
			}
			else
			{
				if(!CMenuMPNetworkDebug::IsActive())
				{
					pFlashFrontEnd->Execute(CFlashFrontEnd::eFECMD_goto, "network_debug");
				}
			}
		}
		else
		{
			if(bInGame)
			{
				CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_DisableNetworkDebug)); 
			}
			else
			{
				pFlashFrontEnd->Execute(CFlashFrontEnd::eFECMD_back, "");
			}
		}
	}
}

bool CDebugDataCollectionHub::OnInputEventUI( const SInputEvent &event )
{
	return false;
}


bool CDebugDataCollectionHub::SelectNextIndex()
{
	if(!m_dataCollectors.empty())
	{
		bool bEnabledCollectorFound = false; 
		while(!bEnabledCollectorFound)
		{
			++m_selectedIndex; 
			if(m_selectedIndex >= m_dataCollectors.size())
			{
				// Wrap
				m_selectedIndex = 0; 
				return true;
			}
			else
			{
				if(m_dataCollectors[m_selectedIndex]->Enabled())
				{
					bEnabledCollectorFound = true; 
				}
			}
		}
	}
	return false; 
}

void CDebugDataCollectionHub::RegisterDataCollector( IDebugDataCollector* pDataCollector )
{
	stl::push_back_unique(m_dataCollectors,pDataCollector); 
}

void CDebugDataCollectionHub::UnregisterDataCollector( IDebugDataCollector* pDataCollector )
{
	if(!m_dataCollectors.empty())
	{
		TDataCollectorArray::iterator iter = std::find(m_dataCollectors.begin(), m_dataCollectors.end(), pDataCollector);
		if(iter != m_dataCollectors.end())
		{
			m_dataCollectors.erase(iter);
		}
	}
}

uint8 CDebugDataCollectionHub::GetNumEnabledCollectors() const
{
	uint8 count = 0; 
	TDataCollectorArray::const_iterator endIter = m_dataCollectors.end(); 
	for(TDataCollectorArray::const_iterator iter = m_dataCollectors.begin(); iter != endIter; ++iter)
	{
		IDebugDataCollector* pDataCollector = *iter;
		if(pDataCollector->Enabled())
		{
			++count; 
		}
	}
	return count; 
}

uint8 CDebugDataCollectionHub::GetSelectedIndexIgnoringDisabled() const
{
	uint8 numDisabledBeforeSelected = 0; 
	TDataCollectorArray::const_iterator endIter = m_dataCollectors.end();
	TDataCollectorArray::const_iterator beginIter = m_dataCollectors.begin();
	for(TDataCollectorArray::const_iterator iter = beginIter; iter != endIter; ++iter)
	{
		IDebugDataCollector* pDataCollector = *iter;
		if(!pDataCollector->Enabled())
		{
			++numDisabledBeforeSelected; 
		}

		// Done
		uint8 range = static_cast<uint8>(iter - beginIter);
		if(range >= m_selectedIndex)
		{
			break;
		}
	}

	return m_selectedIndex - numDisabledBeforeSelected; 
}

const TTextBuffer& CDebugDataCollectionHub::GetTextBuffer()
{
	return m_textBuffer;
}

#endif // ENABLE_RELEASE_DEBUG_INFO_SCREEN
