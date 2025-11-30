#include "StdAfx.h"

#include "FrontEnd/MenuDataMPNetworkDebug.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/FlashFrontEnd.h"

bool CMenuMPNetworkDebug::m_bActive = false; 

CMenuMPNetworkDebug::CMenuMPNetworkDebug()
	: m_pText(NULL)
{

}

void CMenuMPNetworkDebug::Announce( IFlashPlayer* pPlayer )
{
	m_bActive = true; 
	pPlayer->Advance(0.f);

	FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("Text"), m_pText);
}

void CMenuMPNetworkDebug::Close()
{
	m_bActive = false; 
	FE_FLASHOBJ_SAFERELEASE(m_pText);
}

void CMenuMPNetworkDebug::Update( float frameTime )
{
	SetText(CDebugDataCollectionHub::GetTextBuffer());
}

void CMenuMPNetworkDebug::SetText( const CDebugDataCollectionHub::TTextBuffer &buffer )
{
	m_pText->SetText(buffer.c_str());
}


