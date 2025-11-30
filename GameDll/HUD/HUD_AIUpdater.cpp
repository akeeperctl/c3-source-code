#include "StdAfx.h"
#include "HUD_AIUpdater.h"
#include "AI/GameAISystem.h"

#include "HUDEventDispatcher.h"
//////////////////////////////////////////////////////////////////////////


CHUD_AIUpdater::CHUD_AIUpdater()
: m_awarenessSent(0)
{
	// ...	
}



CHUD_AIUpdater::~CHUD_AIUpdater()
{
	// ...		
}



void CHUD_AIUpdater::Update(float frameTime)
{
	if (g_pGame && (g_pGame->GetGameAISystem()))
	{
		int awareness = g_pGame->GetGameAISystem()->GetAIAwarenessToPlayerHelper().GetIntAwareness();
		// Send new awareness if it has changed
		if(awareness != m_awarenessSent)
		{
			OnAwarenessChanged(awareness);
		}
	}
}



void CHUD_AIUpdater::OnHUDEvent(const SHUDEvent& event)
{
	if (event.eventType == eHUDEvent_OnHUDLoadDone ||
		event.eventType == eHUDEvent_OnHUDReload)
	{
		OnAwarenessChanged(0);
	}
}



void CHUD_AIUpdater::OnAwarenessChanged(int awareness)
{
	m_awarenessSent = awareness;
	SHUDEvent awarenessChangedEvent;
	awarenessChangedEvent.eventType = eHUDEvent_OnAIAwarenessChanged;
	awarenessChangedEvent.eventIntData = awareness;
	CHUDEventDispatcher::CallEvent(awarenessChangedEvent);
}


//////////////////////////////////////////////////////////////////////////
