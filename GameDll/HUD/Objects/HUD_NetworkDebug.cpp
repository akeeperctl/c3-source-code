#include "StdAfx.h"

#include "HUD_NetworkDebug.h"
#include "HUD/HUDEventWrapper.h"
#include "HUD/IHUDAsset.h"

CHUD_NetworkDebug::CHUD_NetworkDebug()
	: m_pText(NULL)
	, m_pAsset(NULL)
	, m_visible(false)
{
}

void CHUD_NetworkDebug::Init( void )
{
	m_pAsset = GetAsset("NetworkDebug");
	HUD_FLASHVAROBJ_REG( m_pAsset, "Text", m_pText );
}

void CHUD_NetworkDebug::Update( float frameTime )
{
	if (m_visible)
	{
		SetText(CDebugDataCollectionHub::GetTextBuffer());
	}
}

void CHUD_NetworkDebug::Draw()
{
	if (m_visible)
	{
		m_pAsset->Draw();
	}
}

void CHUD_NetworkDebug::PreDelete( void )
{
	HUD_FLASHOBJ_SAFERELEASE(m_pText)
}

void CHUD_NetworkDebug::OnHUDEvent( const SHUDEvent& event )
{
	switch (event.eventType)
	{
	case eHUDEvent_DisableNetworkDebug:
		{
			m_visible = false;
		}
		break;
	case eHUDEvent_EnableNetworkDebug:
		{
			m_visible = true;
		}
		break;
	}
}

void CHUD_NetworkDebug::SetText( const CDebugDataCollectionHub::TTextBuffer &buffer )
{
	m_pText->SetText(buffer.c_str());
}

void CHUD_NetworkDebug::CmdEnableNetworkDebug(IConsoleCmdArgs *pArgs)
{
	CHUDEventDispatcher::CallEvent(eHUDEvent_EnableNetworkDebug);
}

void CHUD_NetworkDebug::CmdDisableNetworkDebug(IConsoleCmdArgs *pArgs)
{
	CHUDEventDispatcher::CallEvent(eHUDEvent_DisableNetworkDebug);
}
