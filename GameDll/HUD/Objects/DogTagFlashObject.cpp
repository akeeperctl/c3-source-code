#include "StdAfx.h" 

#include "DogTagFlashObject.h"

#include "DogTagProgression.h"
#include "Game.h"
#include "GameRules.h"
#include "GameRulesModules/IGameRulesStateModule.h"
#include "GameRulesModules/IGameRulesPlayerStatsModule.h"
#include "PlayerProgression.h"
#include "Utility/CryWatch.h"
#include "Utility/StringUtils.h"
#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDDefines.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include <IFlashPlayer.h>

#define DOGTAG_FLASH_OB_REG( bMenu, pFlashPlayer, path, flashObj )         \
{                                                                          \
	if( bMenu )                                                              \
	{                                                                        \
		FE_FLASHVAROBJ_REG(pFlashPlayer, path, flashObj);                      \
	}                                                                        \
	else                                                                     \
	{                                                                        \
		HUD_FLASHPLAYER_FLASHVAROBJ_REG(pFlashPlayer, path, flashObj);         \
	}                                                                        \
}

#define DOGTAG_FLASHOBJ_SAFERELEASE( bMenu, flashObj )                       \
	{                                                                          \
		if( bMenu )                                                              \
		{                                                                        \
			FE_FLASHOBJ_SAFERELEASE(flashObj);                                     \
		}                                                                        \
		else                                                                     \
		{                                                                        \
			HUD_FLASHOBJ_SAFERELEASE(flashObj);                                    \
		}                                                                        \
	}                                                                          


///////////////////////////////////////////////////////////////////////


CDogTagFlashObject::CDogTagFlashObject()
{
	m_vo = NULL;

	m_inited = false;
	m_isHud = false;
	m_bShowContents = true;

	m_ownerId = 0;
	m_currentStyle = 0;

	m_state = eState_Hidden;
}

CDogTagFlashObject::~CDogTagFlashObject()
{
	UnregisterForHUDEvents();
	Clear(false);
}

void CDogTagFlashObject::Clear(const bool shouldHide)
{
	if(shouldHide)
	{
		SetState(eState_Hidden);
	}

	for(int i = 0; i < k_flash_dogtag_styles; i++)
	{
		m_dogtagStyle[i].PreDelete();
	}
	m_dogtagStyle_Alpha.PreDelete();

	m_inited = false;

	m_currentStyle = 0;
	m_ownerId = 0;

	DOGTAG_FLASHOBJ_SAFERELEASE(!m_isHud, m_vo);
}

void CDogTagFlashObject::InitWithPath(IFlashPlayer *pFlashPlayer, const char *path, const bool hud)
{
	CRY_ASSERT(m_inited==false);

	string pathString;

	const bool isMenu = !hud;

	DOGTAG_FLASH_OB_REG(isMenu, pFlashPlayer, pathString.Format("%sdog_tags",path).c_str(), m_vo );

	for(int i = 0; i < k_flash_dogtag_styles; i++)
	{
		m_dogtagStyle[i].Init(pFlashPlayer, pathString.Format("%sdog_tags.tag%d", path, i ), hud);
	}

	m_dogtagStyle_Alpha.Init(pFlashPlayer, pathString.Format("%sdog_tags.%stag", path, "alpha").c_str(), hud);

	m_inited = true;
	m_isHud = hud;
	UpdateState(m_state);
}

CDogTagFlashObject::SDogtagStyleFlash::SDogtagStyleFlash()
{	
	m_vo_bg = NULL;
	m_vo_Front = NULL;
	m_vo_Texture = NULL;
	m_vo_Noise = NULL;

	m_vo_PlayerName_Text = NULL;
	m_vo_ClanTag_Text = NULL;
	m_vo_RankIcon = NULL;
	m_vo_Rank_Text_Text = NULL;
}

void CDogTagFlashObject::SDogtagStyleFlash::Init(IFlashPlayer *pFlashPlayer, const char *path, const bool hud)
{
	m_hud = hud;

	DOGTAG_FLASH_OB_REG( !hud, pFlashPlayer, path, m_vo_bg);

	string pathString;
	
	DOGTAG_FLASH_OB_REG( !hud, pFlashPlayer, pathString.Format("%s.Front",path).c_str(), m_vo_Front);
	DOGTAG_FLASH_OB_REG( !hud, pFlashPlayer, pathString.Format("%s.Texture",path).c_str(), m_vo_Texture);
	DOGTAG_FLASH_OB_REG( !hud, pFlashPlayer, pathString.Format("%s.Noise",path).c_str(), m_vo_Noise);

	DOGTAG_FLASH_OB_REG( !hud, pFlashPlayer, pathString.Format("%s.Front.PlayerName.Text",path).c_str(), m_vo_PlayerName_Text);
	DOGTAG_FLASH_OB_REG( !hud, pFlashPlayer, pathString.Format("%s.Front.ClanTag.Text",path).c_str(), m_vo_ClanTag_Text);
	DOGTAG_FLASH_OB_REG( !hud, pFlashPlayer, pathString.Format("%s.Front.RankIcon",path).c_str(), m_vo_RankIcon);
	DOGTAG_FLASH_OB_REG( !hud, pFlashPlayer, pathString.Format("%s.Front.Rank_Text.Text",path).c_str(), m_vo_Rank_Text_Text);
}

void CDogTagFlashObject::SDogtagStyleFlash::PreDelete()
{
	const bool isMenu = !m_hud;

	DOGTAG_FLASHOBJ_SAFERELEASE(isMenu, m_vo_bg);
	DOGTAG_FLASHOBJ_SAFERELEASE(isMenu, m_vo_Front);
	DOGTAG_FLASHOBJ_SAFERELEASE(isMenu, m_vo_Texture);
	DOGTAG_FLASHOBJ_SAFERELEASE(isMenu, m_vo_Noise);
	
	DOGTAG_FLASHOBJ_SAFERELEASE(isMenu, m_vo_PlayerName_Text);
	DOGTAG_FLASHOBJ_SAFERELEASE(isMenu, m_vo_ClanTag_Text);
	DOGTAG_FLASHOBJ_SAFERELEASE(isMenu, m_vo_RankIcon);
	DOGTAG_FLASHOBJ_SAFERELEASE(isMenu, m_vo_Rank_Text_Text);
}

void CDogTagFlashObject::SDogtagStyleFlash::UpdateTagInfo(const CDogtag::STagInfo &tagInfo, bool bShowContents)
{
	CryFixedStringT<DISPLAY_NAME_LENGTH> displayName = tagInfo.m_ownerName;
	CryFixedStringT<CLAN_TAG_LENGTH+2> displayClanTag;
	if(tagInfo.m_clanName && tagInfo.m_clanName[0])
	{
		displayClanTag.Format("[%s] ", tagInfo.m_clanName);
	}
		
#if !defined(_RELEASE)
	if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_namesAsWs)
	{
		displayName = HUD_CVARS_NAMES_AS_WS;
		displayClanTag = HUD_CVARS_CLANS_AS_WS;
	}
#endif
	SetName(displayName.c_str());
	SetClanTag(displayClanTag.c_str());
	SetRank(tagInfo.m_rank, tagInfo.m_reincarnations);
	SetTexture(tagInfo.GetTexturePath(true));

	if (bShowContents)
	{
		m_vo_bg->GotoAndPlay(1);
		m_vo_Front->SetVisible(true);
	}
	else
	{
		m_vo_bg->GotoAndStop(1);
		m_vo_Front->SetVisible(false);
	}
}

void CDogTagFlashObject::SDogtagStyleFlash::SetName(const char* name)
{
	m_vo_PlayerName_Text->SetText(name);
}

void CDogTagFlashObject::SDogtagStyleFlash::SetRank(const int8 rank, const int8 reincarnations)
{
	m_vo_Rank_Text_Text->SetText(string().Format("%d", rank).c_str());

	m_vo_Front->SetMember("m_rank", rank);
	m_vo_Front->SetMember("m_reincarnations", reincarnations);

	m_vo_RankIcon->Invoke0("Update");
}

void CDogTagFlashObject::SDogtagStyleFlash::SetVisible(const bool visible)
{
	m_vo_bg->SetVisible(visible);
}

void CDogTagFlashObject::SDogtagStyleFlash::SetTexture(const string& texturePath)
{
	if (!texturePath.empty())
	{
		SFlashVarValue  infoArgs[1] = { texturePath.c_str() };
		m_vo_Texture->Invoke("loadMovie", infoArgs, 1);
		m_vo_Texture->SetVisible(true);
		m_vo_Noise->SetVisible(true);
	}
	else
	{
		m_vo_Texture->SetVisible(false);
		m_vo_Noise->SetVisible(false);
	}
	
}

void CDogTagFlashObject::SDogtagStyleFlash::SetClanTag( const char * clan )
{
	m_vo_ClanTag_Text->SetText(clan);
}

void CDogTagFlashObject::SetState(TState newState)
{
	if(newState != m_state)
	{
		if(m_inited)
		{
			UpdateState(newState);
		}
		m_state = newState;
	}
}

void CDogTagFlashObject::UpdateState(TState newState)
{
	switch(newState)
	{
	case eState_Show:
		{
			m_vo->SetVisible(true);
		}
		break;
	case eState_Hidden:
		{
			m_vo->SetVisible(false);
		}
		break;
	default:
		{
			CRY_ASSERT(0);
		}
		break;
	}

}

void CDogTagFlashObject::ShowDogtag( const CDogtag::STagInfo &tagInfo, const bool bShowContents/*=true*/ )
{
	m_bShowContents = bShowContents;

	if (m_inited)
	{
		UpdateDogTagFlash(tagInfo);

		m_ownerId = tagInfo.m_ownerId;
		SetState(eState_Show);
	}
	else
	{
		SetState(eState_Hidden);
	}
}

void CDogTagFlashObject::HideDogtag()
{
	SetState(eState_Hidden);
}

//
void CDogTagFlashObject::UpdateDogTagFlash(const CDogtag::STagInfo &tagInfo)
{
	uint8 specialType = tagInfo.m_special;
	for(int i = 0; i < k_flash_dogtag_styles; i++)
	{
		const bool visible = ( tagInfo.m_special  == i);
		m_dogtagStyle[i].SetVisible(visible);
		if(visible)
		{
			m_currentStyle = i;
			m_dogtagStyle[i].UpdateTagInfo(tagInfo, m_bShowContents);
		}
	}

	m_dogtagStyle_Alpha.SetVisible(false);
}

void CDogTagFlashObject::RegisterForHUDEvents()
{
	CHUDEventDispatcher::AddHUDEventListener(this, "OnRenamePlayer");
}

void CDogTagFlashObject::UnregisterForHUDEvents()
{
	CHUDEventDispatcher::RemoveHUDEventListener(this);
}

void CDogTagFlashObject::OnHUDEvent(const SHUDEvent& event)
{
	if(event.eventType == eHUDEvent_RenamePlayer)
	{
		EntityId id = (EntityId)event.GetData(0).GetInt();
		if(m_ownerId == id)
		{
			IEntity *pEntity = gEnv->pEntitySystem->GetEntity(m_ownerId);
			if(pEntity)
			{
				CryLog("[DogTagFlashObject] Updating dogtag with name %s", pEntity->GetName());
				m_dogtagStyle[ m_currentStyle % k_flash_dogtag_styles ].SetName(pEntity->GetName());
			}
		}
	}
}
