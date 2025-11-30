#include "StdAfx.h"
#include "HUDAsset_SubFlashAsset.h"

#include "HUD.h"
#include "Flash/Flash.h"
#include "Utility/CryWatch.h"

//////////////////////////////////////////////////////////////////////////


CHUDAsset_SubFlash::CHUDAsset_SubFlash(IFlashPlayer* pPlayer, const char* rootObjectPath) 
: CFlashAsset(pPlayer)
#if ENABLE_HUD_EXTRA_DEBUG
, m_flashFilePath(pPlayer->GetFilePath())
#endif //ENABLE_HUD_EXTRA_DEBUG
, m_flashObjectPath(rootObjectPath)
, m_voRoot(NULL)
, m_visible(false)
{
	InitFlashObjects(pPlayer, rootObjectPath);
}

CHUDAsset_SubFlash::~CHUDAsset_SubFlash()
{
	assert( m_voRoot==NULL );
}

void CHUDAsset_SubFlash::PreDelete( void )
{
	HUD_FLASHOBJ_SAFERELEASE( m_voRoot );
}

void CHUDAsset_SubFlash::SetVisible( const bool show, const bool force )
{
	const bool shouldShow = show && g_pGame->GetHUD()->ShouldShowHUD();

	if( m_visible != shouldShow || force)
	{
		m_visible = shouldShow;
		m_voRoot->SetVisible( shouldShow );
	}
}

bool CHUDAsset_SubFlash::LoadOnDemand(IFlashPlayer* pReplacementPlayer, const bool bForceWithoutFlag)
{
	CRY_ASSERT(pReplacementPlayer);
	if (pReplacementPlayer && !m_loaded)
	{
		// Remove null objects
		PreDelete();

		SAFE_RELEASE(m_pPlayer); // Get rid of dummy player
		m_pPlayer = pReplacementPlayer;
		pReplacementPlayer->AddRef();
		SetLoaded(true);

		// Assign data from pReplacementPlayer which is new flash player for the asset being loaded
		InitFlashObjects(pReplacementPlayer, m_flashObjectPath); // Load the objects again

		return true;
	}

	return false;
}

bool CHUDAsset_SubFlash::UnloadOnDemand(IFlashPlayer* pReplacementPlayer, const bool bForceWithoutFlag)
{
	CRY_ASSERT(pReplacementPlayer);
	if (pReplacementPlayer && m_loaded)
	{
		// Remove flash data
		PreDelete();

		CFlashAsset::UnloadOnDemand(pReplacementPlayer, bForceWithoutFlag);

		// Assign data from pReplacementPlayer which is new dummy flash player for the asset being loaded so it can be matched to the asset
		InitFlashObjects(pReplacementPlayer, m_flashObjectPath);

		return true;
	}

	return false;
}

void CHUDAsset_SubFlash::InitFlashObjects(IFlashPlayer* pPlayer, const char* szRootObjectPath)
{
	if( !szRootObjectPath || !strlen(szRootObjectPath) || !pPlayer->GetFilePath() || !strlen(pPlayer->GetFilePath()) )
	{
		m_voRoot = FlashUtils::GetNullFlashVariableObject();
	}
	else
	{
		HUD_FLASHVAROBJ_REG(this, szRootObjectPath, m_voRoot);
	}
	m_voRoot->SetVisible(false);
}

#if ENABLE_HUD_EXTRA_DEBUG
void CHUDAsset_SubFlash::DebugDraw( void )
{
	CryWatch( "$5SubGFx$o : '%s' : '%s' : '%s'", m_flashFilePath.c_str(), m_flashObjectPath.c_str(), m_visible?"VIS":"INVIS" );
}
#endif //ENABLE_HUD_EXTRA_DEBUG
