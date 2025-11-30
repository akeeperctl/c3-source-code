#include "StdAfx.h"
#include "MessageFlash_Promoted.h"
#include "HUD/HUD.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDUtils.h"
#include "HUD/Containers/MessageData.h"
#include <IFlashPlayer.h>

//----------------------------------------------------------------------------------------------

SMessageFlash_Promoted::SMessageFlash_Promoted()
:m_pPromotedHeading(NULL),
//m_pRankHeading(NULL),
m_pRankIcon(NULL),
m_pRoot(NULL),
m_visible(-1)
{
	//...
}

SMessageFlash_Promoted::~SMessageFlash_Promoted()
{
	//...
};

void SMessageFlash_Promoted::Init(IHUDAsset* pAsset, const char* root)
{
	//IFlashVariableObject* tmp = NULL;
	//if(doGoto)
	//{
	//	HUD_FLASHVAROBJ_REG( pAsset, string().Format("%s.RankHolder", root).c_str(), tmp);
	//	//tmp->GotoAndStop(19);
	//	//pAsset->Update(0.0f);
	//	HUD_FLASHOBJ_SAFERELEASE(tmp);
	//}
	HUD_FLASHVAROBJ_REG( pAsset, string().Format("%s.rankHolder.PromotedHeading", root).c_str(), m_pPromotedHeading );
	//HUD_FLASHVAROBJ_REG( pAsset, string().Format("%s.rankHolder.RankHeading", root).c_str(), m_pRankHeading );
	HUD_FLASHVAROBJ_REG( pAsset, string().Format("%s.rankHolder.RankIconLoader", root).c_str(), m_pRankIcon );
	HUD_FLASHVAROBJ_REG( pAsset, string().Format("%s.rankHolder", root).c_str(), m_pRoot );

	m_pRankIcon->Invoke1( "loadMovie", SFlashVarValue("cw2_Rank_Icons.gfx") );
}

void SMessageFlash_Promoted::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_pPromotedHeading);
	//HUD_FLASHOBJ_SAFERELEASE(m_pRankHeading);
	HUD_FLASHOBJ_SAFERELEASE(m_pRankIcon);
	HUD_FLASHOBJ_SAFERELEASE(m_pRoot);
};

void SMessageFlash_Promoted::SetData(const IMessageData* pMessageData)
{
	SHUDMessageGenericData* messageData = (SHUDMessageGenericData*)pMessageData;
	const char* promotedHeading = messageData->m_title.c_str();
	const char* rankHeading = messageData->m_description1.c_str();
	const int rank = messageData->score;

	SetDataPromoted( promotedHeading, rankHeading, rank );
}

void SMessageFlash_Promoted::UpdateFlash()
{
	m_pRoot->SetMember("m_rank", string().Format("Rank%d", m_rank).c_str());
	m_pRankIcon->Invoke0("Update");
	m_pPromotedHeading->SetText(m_promotedHeading.c_str());
	//m_pRankHeading->SetText(m_rankHeading.c_str());
}

void SMessageFlash_Promoted::Update(float frameTime)
{
	MPMESSAGESDEBUG("SPromoted - promoted=%s; rank=%s", m_promotedHeading.c_str(), m_rankHeading.c_str());
}

void SMessageFlash_Promoted::SetVisible(const bool show)
{
	m_visible=show;
	m_pRoot->SetVisible(show);
}

void SMessageFlash_Promoted::SetDataPromoted( const char* promotedHeading, const char* rankHeading, const int rank )
{
	m_promotedHeading = promotedHeading;
	m_rankHeading = rankHeading;
	m_rank = rank;
	UpdateFlash();
}

void SMessageFlash_Promoted::CopyData(const SMessageFlash_Promoted *inFrom)
{
	m_promotedHeading = inFrom->m_promotedHeading;
	m_rankHeading = inFrom->m_rankHeading;
	m_rank = inFrom->m_rank;
}
