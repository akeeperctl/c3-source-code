#include "StdAfx.h"
#include "BasePerk.h"
#include "MessageFlash_PerkNotify.h"
#include "HUD/HUD.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDUtils.h"
#include "HUD/Containers/MessageData.h"

#include "Player.h"
#include <IFlashPlayer.h>

//----------------------------------------------------------------------------------------------

SMessageFlash_PerkNotify::SMessageFlash_PerkNotify()
: m_pRoot(NULL)
, m_visible(-1)
//			, m_voMainPerk(NULL)
, m_voPerkLoader(NULL)
, m_voPerkNameText(NULL)
, m_perkTier(CBasePerk::eTierInvalid)
{
	//..
}

SMessageFlash_PerkNotify::~SMessageFlash_PerkNotify()
{
	// ...
}

void SMessageFlash_PerkNotify::Init(IHUDAsset* pAsset, const char* root)
{
	HUD_FLASHVAROBJ_REG( pAsset, string().Format("%s.PerkModuleContainer", root).c_str(), m_pRoot );
	//			HUD_FLASHVAROBJ_REG( pAsset, string().Format("%s.perkModuleContainer.Perk.perkicons", root).c_str(), m_voMainPerk );
	HUD_FLASHVAROBJ_REG( pAsset, string().Format("%s.PerkModuleContainer.Perk", root).c_str(), m_voPerkLoader );
	HUD_FLASHVAROBJ_REG( pAsset, string().Format("%s.PerkModuleContainer.ModuleDesc", root).c_str(), m_voPerkNameText );

	m_voPerkLoader->Invoke1( "loadMovie", SFlashVarValue("cw2_Perk_Icons.gfx") );
}

void SMessageFlash_PerkNotify::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_pRoot);
	//			HUD_FLASHOBJ_SAFERELEASE(m_voMainPerk);
	HUD_FLASHOBJ_SAFERELEASE(m_voPerkLoader);
	HUD_FLASHOBJ_SAFERELEASE(m_voPerkNameText);
};

void SMessageFlash_PerkNotify::SetData(const IMessageData* pMessageData)
{
	SHUDMessageGenericData* messageData = (SHUDMessageGenericData*)pMessageData;
	SetDataPerk(messageData->m_perk);
}

void SMessageFlash_PerkNotify::UpdateFlash()
{
	m_voPerkNameText->SetText(m_perkName.c_str());
	m_pRoot->SetMember("PerkName", m_perkIDName.c_str()); // sets the icon to use via frame label
	m_pRoot->SetMember("PerkTier", m_perkTier); // sets the layer to use
	m_voPerkLoader->Invoke0("Update");
}

void SMessageFlash_PerkNotify::Update(float frameTime)
{
	//CryWatch("SPerkNotify - m_title=%s; m_subMsg=%s", m_title.c_str(), m_subMsg.c_str());
}

void SMessageFlash_PerkNotify::SetVisible(const bool show)
{
	m_visible = show;
	m_pRoot->SetVisible(show);
}

void SMessageFlash_PerkNotify::SetDataPerk( const EPerks inPerk )
{
	CRY_ASSERT_MESSAGE(inPerk != ePerk_Null, "SetDataPerk() trying to set a NULL perk");

	CActor* pLocalActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
	if( pLocalActor != NULL && pLocalActor->IsPlayer() )
	{
		CPlayer* pLocalPlayer = static_cast<CPlayer*>(pLocalActor);
		assert( pLocalPlayer->IsPerkActive(inPerk) );

		const SPerkData* pPerkData = CPerkManager::GetInstance()->GetPerkData(inPerk);

		CBasePerk* pPerk = pLocalPlayer->GetPerkInstance(inPerk);
		if( pPerk != NULL && pPerkData != NULL )
		{
			const char* perkIDName = pPerkData->GetIDName();
			const char* perkName = pPerkData->GetShowOnScreenName();
			const int tier = pPerk->GetTier();

			m_perkIDName.assign(perkIDName);
			m_perkName.assign(perkName);
			m_perkTier = tier;
		}
		else
		{
			CRY_ASSERT_MESSAGE(0, "SetDataPerk() failed to find perkData or perkInstance");
		}
	}
	else
	{
		CRY_ASSERT_MESSAGE(0, "SetDataPerk() failed to find a localActor player");
	}

	UpdateFlash();
}

void SMessageFlash_PerkNotify::CopyData(const SMessageFlash_PerkNotify *inFrom)
{
	m_perkIDName = inFrom->m_perkIDName;
	m_perkName = inFrom->m_perkName;
	m_perkTier = inFrom->m_perkTier;
}
