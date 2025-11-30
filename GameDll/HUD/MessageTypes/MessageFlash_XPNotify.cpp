#include "StdAfx.h"
#include "MessageFlash_XPNotify.h"
#include "HUD/HUD.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDUtils.h"
#include "HUD/Containers/MessageData.h"
#include <IFlashPlayer.h>

//----------------------------------------------------------------------------------------------

SMessageFlash_XPNotify::SMessageFlash_XPNotify()
: m_pMainMessage(NULL)
, m_pSubMessage(NULL)
, m_pRoot(NULL)
, m_visible(-1)
{
	//..
}

void SMessageFlash_XPNotify::Init(IHUDAsset* pAsset, const char* root)
{
	//IFlashVariableObject* tmp = NULL;
	//if(doGoto)
	//{
	//	HUD_FLASHVAROBJ_REG( pAsset, string().Format("%s.HeadingHolder", root).c_str(), tmp);
	//	//tmp->GotoAndStop(19);
	//	//pAsset->Update(0.0f);
	//	HUD_FLASHOBJ_SAFERELEASE(tmp);
	//}
	HUD_FLASHVAROBJ_REG( pAsset, string().Format("%s.xpHolder.MainMessage", root).c_str(), m_pMainMessage );
	HUD_FLASHVAROBJ_REG( pAsset, string().Format("%s.xpHolder.SubMessage", root).c_str(), m_pSubMessage );
	HUD_FLASHVAROBJ_REG( pAsset, string().Format("%s.xpHolder", root).c_str(), m_pRoot );
}

void SMessageFlash_XPNotify::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_pMainMessage);
	HUD_FLASHOBJ_SAFERELEASE(m_pSubMessage);
	HUD_FLASHOBJ_SAFERELEASE(m_pRoot);
}

void SMessageFlash_XPNotify::SetData(const IMessageData* pMessageData)
{
	SHUDMessageGenericData* messageData = (SHUDMessageGenericData*)pMessageData;
	const char* xpTitle = messageData->m_title.c_str();
	const int xpPoints = messageData->score;

	SetDataXP( xpTitle, xpPoints );
}

void SMessageFlash_XPNotify::UpdateFlash()
{
	m_pMainMessage->SetText(m_title.c_str());
	m_pSubMessage->SetText(m_subMsg.c_str());
}

void SMessageFlash_XPNotify::Update(float frameTime)
{
	MPMESSAGESDEBUG("SXPNotify - m_title=%s; m_subMsg=%s", m_title.c_str(), m_subMsg.c_str());
}

void SMessageFlash_XPNotify::SetDataXP( const char* text, const int points )
{
	m_title = (text ? ( (strlen(text) && text[0] == '@') ? CHUDUtils::LocalizeString(text) : text) : "");
	CRY_TODO( 23, 07, 2010, "Localise XP");
	m_subMsg.Format( "%s%dXP", (points < 0 ? "" : "+"), points);
	UpdateFlash();
}

void SMessageFlash_XPNotify::SetVisible(const bool show)
{
	m_visible = show;
	m_pRoot->SetVisible(show);
}

void SMessageFlash_XPNotify::CopyData(const SMessageFlash_XPNotify *inFrom)
{
	m_title = inFrom->m_title;
	m_subMsg = inFrom->m_subMsg;
}
