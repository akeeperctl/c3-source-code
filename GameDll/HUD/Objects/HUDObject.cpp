#include "StdAfx.h"
#include "HUD/Objects/HUDObject.h"

#include "HUD/HUD.h"
#include "HUD/HUDDefines.h" 
#include "HUD/IHUDAsset.h"
#include "HUD/HUDAsset.h"
#include "HUD/HUDAsset_SubFlashAsset.h"
#include "HUD/HUDAsset_CGF.h"
#include "HUD/HUDObjectManager.h"
#include "HUD/HUDStateManager.h"
#include "HUD/HUDCVars.h"

#include "Flash/Flash.h"

#include "Graphics/2DRenderUtils.h"
#include "HUD/ScreenLayoutUtils.h"
#include "StringUtils.h"
#include "GameRules.h"
#include "Utility/CryWatch.h"
#include "Utility/StringUtils.h"

#include "Effects/GameEffects/AlienHudGameEffect.h"

#include <GameXmlParamReader.h>

IMPLEMENT_TYPE(CHUDObject);

//////////////////////////////////////////////////////////////////////////

void PreDeleteTAssets( CHUDObject::TAssets& tassets )
{
	CHUDObject::TAssets::iterator todelete = tassets.begin();
	CHUDObject::TAssets::const_iterator end = tassets.end();

	for(; todelete!=end; ++todelete)
	{
		IHUDAsset* pAsset = todelete->second;
		// Don't delete if we're the shared HUDNullAsset
		if( pAsset != CHUD::s_pHUDAssetNULL )
		{
			pAsset->PreDelete();
		}
	}
}

void FreeTAssets( CHUDObject::TAssets& tassets )
{
	CHUDObject::TAssets::iterator todelete = tassets.begin();
	CHUDObject::TAssets::const_iterator end = tassets.end();

	for(; todelete!=end; ++todelete)
	{
		IHUDAsset* pAsset = todelete->second;
		// Don't delete if we're the shared HUDNullAsset
		if( pAsset != CHUD::s_pHUDAssetNULL )
		{
			SAFE_DELETE(pAsset);
		}
	}

	tassets.clear();
}

void SetVisibleTAssets( CHUDObject::TAssets& tassets, const bool show, bool force = false )
{
	CHUDObject::TAssets::iterator assetIt = tassets.begin();
	CHUDObject::TAssets::const_iterator assetEnd = tassets.end();

	for(; assetIt!=assetEnd; ++assetIt)
	{
		IHUDAsset* pAsset = assetIt->second;
		pAsset->SetVisible(show, force);
	}
}

//////////////////////////////////////////////////////////////////////////


CHUDObject::CHUDObject()
: m_classHashID(0)
{
}



CHUDObject::~CHUDObject()
{
	CHUDEventDispatcher::RemoveHUDEventListener(this);
	CHUDFSCommandHandler::RemoveFSCommandListener(this);

	FreeTAssets( m_assetSources );
}

void CHUDObject::ManagerPreDeleteAssets(void)
{
	PreDeleteTAssets(m_assetSources);
	PreDeleteTAssets(m_assetReferences);
}

void CHUDObject::ManagerDeleteAssetRefs( void )
{
	FreeTAssets( m_assetReferences );
}

void CHUDObject::ManagerPostInitForceAdvance()
{
	CHUDObject::TAssets::iterator toupdate = m_assetSources.begin(); // Only need to update source assets.
	CHUDObject::TAssets::const_iterator end = m_assetSources.end();

	for(; toupdate!=end; ++toupdate)
	{
		IHUDAsset* pAsset = toupdate->second;
		IFlashPlayer* pPlayer = pAsset->GetFlashPlayer();
		if(pPlayer)
		{
			pPlayer->Advance(0.0f);
		}
	}
}

void CHUDObject::ManagerAdvanceAndRender(const float deltaFTime, CHUDObjectManager* pObjectManager)
{
	CHUDObject::TAssets::iterator toupdate = m_assetSources.begin(); // Only need to update source assets.
	CHUDObject::TAssets::const_iterator end = m_assetSources.end();

	for(; toupdate!=end; ++toupdate)
	{
		IHUDAsset* pAsset = toupdate->second;
		if(pAsset->GetVisible())
		{
			pAsset->ManagerAdvanceAndRender(deltaFTime, pObjectManager);
		}
	}
}

void CHUDObject::Initialize(const XmlNodeRef object, const char* whichAssetType)
{
	CGameXmlParamReader objectReader(object);
	
	InitializeAssets(objectReader.FindFilteredChild("Assets"), whichAssetType);
	InitializeEvents(objectReader.FindFilteredChild("Events"));
}



void CHUDObject::InitializeAssets(const XmlNodeRef assets, const char* whichAssetType)
{
	if(!assets)
		return;
		
	ScreenLayoutManager* pScreenLayout = g_pGame->GetHUD()->GetLayoutManager();
	assert( pScreenLayout );

	CGameXmlParamReader assetsReader(assets);

	const int assetCount = assetsReader.GetUnfilteredChildCount();
	for(int i = 0; i < assetCount; ++i)
	{
		const XmlNodeRef child = assetsReader.GetFilteredChildAt(i);

		IF_UNLIKELY(child == NULL)
		{
			continue;
		}

		const char* tagName = child->getTag();

		if( stricmp( whichAssetType, tagName ) )
		{// don't load assets unless they match the given type
			continue;
		}

		IHUDAsset::THUDAssetStr name = "";
		IHUDAsset::THUDAssetStr path = "";

		const int numAttributes = child->getNumAttributes();
		bool isHidden = false;
		bool handlesFSCommands = false;

		for(int attr = 0; attr < numAttributes; ++attr)		
		{
			const char* key = NULL, *value = NULL;
			int val = 0;
			child->getAttributeByIndex(attr, &key, &value);
			child->getAttr(key, val);
			if(key != NULL && (value != NULL || val!=0))
			{
				if(!stricmp(key, "name"))
				{
					name = value;
				}
				else if(!stricmp(key, "path"))
				{
					path = value;
				}
				else if( !stricmp(key, "hidden" ) )
				{
					isHidden = true;
				}
				else if( !stricmp(key, "fscommandhandler" ) )
				{
					handlesFSCommands = true;
				}

			}
		}

		const int isSource = stricmp( whichAssetType, "SubGfx" );

		if(name.empty() || (isSource && path.empty()) )
		{
			HUDWarning( "HUD: Invalid tag in XML Assets data. '%s' tag! '%s' attribute is missing! (%s is '%s')", tagName, (name.empty() ? "name" : "path"), (name.empty() ? "path" : "name"), (name.empty() ? path.c_str() : name.c_str() ) );
			continue;
		}

		IHUDAsset::THUDAssetStr objectRefName("");
		IHUDAsset::THUDAssetStr assetRefName("");

		CGameXmlParamReader childReader(child);
		const int childrenCount = childReader.GetUnfilteredChildCount();
		for (int childIndex = 0; childIndex < childrenCount; childIndex++)
		{
			const XmlNodeRef dataNode = childReader.GetFilteredChildAt(childIndex);

			IF_UNLIKELY(dataNode == NULL)
			{
				continue;
			}

			const char* childTagName = dataNode->getTag();

			if( !stricmp(childTagName, "ObjectRef" ) )
			{
				objectRefName = dataNode->getAttr("name");
			}
			else if( !stricmp(childTagName, "AssetRef" ) )
			{
				assetRefName = dataNode->getAttr("name");
			}
		}

		IHUDAsset* pAsset = GetAssetClassInstance( name.c_str(), tagName, objectRefName.c_str(), assetRefName.c_str(), path.c_str(), child, pScreenLayout );

		if(!pAsset)
		{
			continue;
		}

		if(handlesFSCommands)
		{
			CHUDFSCommandHandler::AddFSCommandListener(this, pAsset->GetFlashPlayer());
		}

		if( isHidden )
		{
			pAsset->SetVisible(true);
		}
#if ENABLE_HUD_TESTS
		pAsset->SetName(name.c_str());
#endif //ENABLE_HUD_TESTS

		if( isSource )
		{
			m_assetSources.insert(std::make_pair(CryStringUtils::CalculateHash(name.c_str()), pAsset));
		}
		else
		{
			m_assetReferences.insert(std::make_pair(CryStringUtils::CalculateHash(name.c_str()), pAsset));
		}
	}
}



void CHUDObject::InitializeEvents(const XmlNodeRef events)
{
	if(!events)
		return;

	CHUDStateManager* pStateManager = g_pGame->GetHUD()->GetStateManager();

	CGameXmlParamReader eventsReader(events);
	const int eventsCount = eventsReader.GetUnfilteredChildCount();

	for(int i = 0; i < eventsCount; ++i)
	{
		const XmlNodeRef child = eventsReader.GetFilteredChildAt(i);

		IF_UNLIKELY(child == NULL)
		{
			continue;
		}

		if( g_pGameCVars->g_modevarivar_proHud )
		{
			// TODO: Move this out of this if when more gamemode specific hud variants are supported
			EHUDStateHiddenForGameVariantsFlags gameModeFlags = pStateManager->GetGameVariantsHiddenForBitSet( child->getAttr("hiddenmodes") );

			if(gameModeFlags&eHSVM_Pro)
			{
				continue; // don't register for this object in pro mode.
			}
		}

		CHUDEventDispatcher::AddHUDEventListener(this, child->getTag());
	}
}






IHUDAsset* CHUDObject::GetAsset(const char* asset)
{
	const uint32 assetNameHash = CryStringUtils::CalculateHash(asset);

	TAssets::const_iterator it = m_assetSources.find(assetNameHash);
	if (it != m_assetSources.end())
	{
		IHUDAsset* pPtr = it->second;
		return pPtr;
	}

	it = m_assetReferences.find(assetNameHash);
	if (it != m_assetReferences.end())
	{
		IHUDAsset* pPtr = it->second;
		return pPtr;
	}

	HUDWarning( "HUD: Invalid HUD asset '%s' requested!", asset );
	return CHUD::s_pHUDAssetNULL;
}



void CHUDObject::UnloadOnDemandAsset(const char* szAssetName, IHUDAsset* pAsset, IFlashPlayer* pCurrentFlashPlayer, IFlashPlayer* pNewFlashPlayer, const bool bForceWithoutFlag )
{
	CRY_ASSERT(szAssetName);
	CRY_ASSERT(pAsset);
	CRY_ASSERT(pCurrentFlashPlayer);
	CRY_ASSERT(pNewFlashPlayer);

	TOnDemandAssets refAssetsToUnload;
	TOnDemandAssets sourceAssetsToUnload;

	// Scan through the ref assets to determine if have matching sub assets to the unloading asset
	CHUDObject::TAssets::iterator assetRefsIter = m_assetReferences.begin();
	const CHUDObject::TAssets::const_iterator assetRefsIterEnd = m_assetReferences.end();
	for(; assetRefsIter!=assetRefsIterEnd; ++assetRefsIter)
	{
		IHUDAsset* pAssetRef = assetRefsIter->second;
		IFlashPlayer* pAssetRefPlayer = pAssetRef->GetFlashPlayer();
		if(pAssetRefPlayer == pCurrentFlashPlayer) // Its a match to the asset being unloaded
		{
			refAssetsToUnload.push_back(pAssetRef);
		}
	}

	// Now scan through the source assets (This is only needed for 3d hud since same flash player is on multiple source assets)
	CHUDObject::TAssets::iterator assetSourcesIter = m_assetSources.begin();
	const CHUDObject::TAssets::const_iterator assetSourcesIterEnd = m_assetSources.end();
	for(; assetSourcesIter!=assetSourcesIterEnd; ++assetSourcesIter)
	{
		IHUDAsset* pAssetSource = assetSourcesIter->second;
		IFlashPlayer* pAssetSourcePlayer = pAssetSource->GetFlashPlayer();
		if(pAssetSourcePlayer == pCurrentFlashPlayer) // Its a match to the asset being unloaded
		{
			sourceAssetsToUnload.push_back(pAssetSource);
		}
	}

	const size_t numRefAssetsToUnload = refAssetsToUnload.size();
	const size_t numSourceAssetsToUnload = sourceAssetsToUnload.size();
	if ((numRefAssetsToUnload + numSourceAssetsToUnload) > 0)
	{
		// First send general unload so can handle all assets at once if choose to
		UnloadOnDemandAssetData(szAssetName, pAsset);

		// First unload all the ref assets
		for (size_t i = 0; i < numRefAssetsToUnload; i++)
		{
			IHUDAsset* pAssetToUnload = refAssetsToUnload[i];
			CRY_ASSERT(pAssetToUnload);

			// Now its safe to actually unload the asset itself, and pass its in new flash player to match the dummy one
			pAssetToUnload->UnloadOnDemand(pNewFlashPlayer, bForceWithoutFlag);
		}

		// Then unload all the source assets (3D hud objects)
		for (size_t i = 0; i < numSourceAssetsToUnload; i++)
		{
			IHUDAsset* pAssetToUnload = sourceAssetsToUnload[i];
			CRY_ASSERT(pAssetToUnload);

			// Now its safe to actually unload the asset itself, and pass its in new flash player to match the dummy one
			pAssetToUnload->UnloadOnDemand(pNewFlashPlayer, bForceWithoutFlag); // True to force since don't want to have to mark every 3d hud object asset
		}

		// Now call post unload so can repopulate with dummy player to avoid crashes
		PostUnloadOnDemandAssetData(szAssetName, pAsset);
	}
}



void CHUDObject::UnloadOnDemandAssetData(const char* szAssetName, IHUDAsset* pAsset)
{
	// This is only called if this is an asset being unloaded or a subasset of that asset
	// Default behavior unless overridden is to always deinit all flash data
	PreDelete();
}



void CHUDObject::PostUnloadOnDemandAssetData(const char* szAssetName, IHUDAsset* pAsset)
{
	// Default behavior unless overridden is to always reinit variables
	Init();
}



void CHUDObject::LoadOnDemandAsset(const char* szAssetName, IHUDAsset* pAsset, IFlashPlayer* pCurrentFlashPlayer, IFlashPlayer* pNewFlashPlayer, const bool bForceWithoutFlag )
{
	CRY_ASSERT(szAssetName);
	CRY_ASSERT(pAsset);
	CRY_ASSERT(pCurrentFlashPlayer);
	CRY_ASSERT(pNewFlashPlayer);

	TOnDemandAssets refAssetsToLoad;
	TOnDemandAssets sourceAssetsToLoad;

	// Scan through the assets to determine if have matching sub assets to the loading asset
	CHUDObject::TAssets::iterator assetRefsIter = m_assetReferences.begin();
	const CHUDObject::TAssets::const_iterator assetRefsIterEnd = m_assetReferences.end();
	for(; assetRefsIter!=assetRefsIterEnd; ++assetRefsIter)
	{
		IHUDAsset* pAssetRef = assetRefsIter->second;
		IFlashPlayer* pAssetRefPlayer = pAssetRef->GetFlashPlayer();
		if(pAssetRefPlayer == pCurrentFlashPlayer) // Its a match to the asset being unloaded
		{
			refAssetsToLoad.push_back(pAssetRef);
		}
	}

	// Now scan through the source assets (This is only needed for 3d hud since same flash player is on multiple source assets)
	CHUDObject::TAssets::iterator assetSourcesIter = m_assetSources.begin();
	const CHUDObject::TAssets::const_iterator assetSourcesIterEnd = m_assetSources.end();
	for(; assetSourcesIter!=assetSourcesIterEnd; ++assetSourcesIter)
	{
		IHUDAsset* pAssetSource = assetSourcesIter->second;
		IFlashPlayer* pAssetSourcePlayer = pAssetSource->GetFlashPlayer();
		if(pAssetSourcePlayer == pCurrentFlashPlayer) // Its a match to the asset being unloaded
		{
			sourceAssetsToLoad.push_back(pAssetSource);
		}
	}

	const size_t numRefAssetsToLoad = refAssetsToLoad.size();
	const size_t numSourceAssetsToLoad = sourceAssetsToLoad.size();
	if ((numRefAssetsToLoad + numSourceAssetsToLoad) > 0)
	{
		// First load all the ref assets
		for (size_t i = 0; i < numRefAssetsToLoad; i++)
		{
			IHUDAsset* pAssetToLoad = refAssetsToLoad[i];
			CRY_ASSERT(pAssetToLoad);
			pAssetToLoad->LoadOnDemand(pNewFlashPlayer, bForceWithoutFlag);
		}

		// Then load all the source assets (3D hud objects)
		for (size_t i = 0; i < numSourceAssetsToLoad; i++)
		{
			IHUDAsset* pAssetToLoad = sourceAssetsToLoad[i];
			CRY_ASSERT(pAssetToLoad);
			pAssetToLoad->LoadOnDemand(pNewFlashPlayer, bForceWithoutFlag); // True to force since don't want to have to mark every 3d hud object asset
		}

		// Now send general load so can handle all assets at once if choose to
		LoadOnDemandAssetData(szAssetName, pAsset);
	}
}



void CHUDObject::LoadOnDemandAssetData(const char* szAssetName, IHUDAsset* pAsset)
{
	// This is only called if this is an asset being loaded or a subasset of that asset
	// Default behavior unless overridden is to always recreate all flash data
	Init();
}


IHUDAsset* CHUDObject::GetFirstAsset( void )
{
	TAssets::const_iterator it = m_assetSources.begin();
	if (it != m_assetSources.end())
	{
		IHUDAsset* pPtr = it->second;
		return pPtr;
	}

	it = m_assetReferences.begin();
	if (it != m_assetReferences.end())
	{
		IHUDAsset* pPtr = it->second;
		return pPtr;
	}

	HUDWarning( "HUD: No HUD Asset found!");
	return CHUD::s_pHUDAssetNULL;
}



IHUDAsset* CHUDObject::GetAssetClassInstance(const char* name, const char* classType, const char* objectRefName, const char* assetRefName, const char* path, const XmlNodeRef assetXml, ScreenLayoutManager* pScreenLayout  )
{
	if( !stricmp(classType, "Gfx") )
	{
		assert( (!objectRefName || !strlen(objectRefName)) && (!assetRefName || !strlen(assetRefName)) );
		return GetGFxClassInstance(name, path, assetXml, pScreenLayout);
	}
	else if( !stricmp(classType, "SubGfx") )
	{
		return GetSubGfxClassInstance(name, objectRefName, assetRefName, path, assetXml, pScreenLayout);
	}
	else if( !stricmp(classType, "CGF"))
	{
		assert( (!objectRefName || !strlen(objectRefName)) && (!assetRefName || !strlen(assetRefName)) );
		return GetCGFClassInstance(name, path, assetXml, pScreenLayout);
	}
	else
	{
		HUDWarning( "HUD: Unkown HUDAsset class type '%s'!", classType );
		return NULL;
	}

}

IHUDAsset* CHUDObject::GetGFxClassInstance(const char* name, const char* path, const XmlNodeRef assetXml, ScreenLayoutManager* pScreenLayout )
{
	CFlashAsset* pStdAsset = new CFlashAsset();
	pStdAsset->Init( path, assetXml, pScreenLayout );
	return static_cast<IHUDAsset*>(pStdAsset);
}

IHUDAsset* CHUDObject::GetSubGfxClassInstance(const char* name, const char* objectRefName, const char* assetRefName, const char* path, const XmlNodeRef asset, ScreenLayoutManager* pScreenLayout )
{
	assert( objectRefName && assetRefName && strlen(objectRefName) && strlen(assetRefName) );
	CHUD* pHud = g_pGame->GetHUD();
	CHUDObjectManager* pObjectManager = pHud->GetObjectManager();
	IHUDObject* refObject = pObjectManager->FindObjectByName( objectRefName );
	IHUDAsset* pAssetToRef = CHUD::s_pHUDAssetNULL;
	if( refObject )
	{
		if( !stricmp("unified3d_hardcoded", assetRefName) )
		{
			assert( !"unified3d_hardcoded" );
			CryLog( "HUD: Something's ref'ing the 3D HUD asset directly");
			CryLog( "HUD: %s", name );
		}
		else
		{
			pAssetToRef = refObject->GetAsset(assetRefName);
			if( !pAssetToRef )
			{
				HUDWarning(  "HUD: Failed to find asset '%s' in HUDObject '%s'! Using NULL Asset ref instead!", assetRefName, objectRefName );
				pAssetToRef = CHUD::s_pHUDAssetNULL;;
			}
		}
	}
	else
	{
		HUDWarning(  "HUD: Object '%s' not found! Using NULL Asset ref instead!", objectRefName );
	}

	CHUDAsset_SubFlash* pSubFlashAsset = new CHUDAsset_SubFlash(pAssetToRef->GetFlashPlayer(), path);
	return static_cast<IHUDAsset*>(pSubFlashAsset);
}

IHUDAsset* CHUDObject::GetCGFClassInstance(const char* cgfSpawnName, const char* cgfFilePath, const XmlNodeRef asset, ScreenLayoutManager* pScreenLayout )
{
	CHUDAsset_CgfFlash* pCgfFlashAsset = new CHUDAsset_CgfFlash();
	pCgfFlashAsset->Init( cgfSpawnName, cgfFilePath, asset );
	IHUDAsset* pNewFlashAsset = static_cast<IHUDAsset*>(pCgfFlashAsset);
	if( pNewFlashAsset->GetFlashPlayer() )
	{
		CHUD* pHUD = g_pGame->GetHUD();
		CRY_ASSERT(pHUD != NULL);
		const EHUDPosition hudPosition = pCgfFlashAsset->GetHUDPosition();
		if (hudPosition == eHUDPosition_left_front)
		{
			pHUD->AddLeftHudPlaneToAlienHudGameEffect(pCgfFlashAsset);
		}
		else if (hudPosition == eHUDPosition_right_front)
		{
			pHUD->AddRightHudPlaneToAlienHudGameEffect(pCgfFlashAsset);
		}
		
		// we have a valid player 
		return pNewFlashAsset;
	}
	else
	{
		// we don't have a valid player 
		// use the null asset instead.....
		delete pNewFlashAsset;
		return CHUD::s_pHUDAssetNULL;
	}
}

void CHUDObject::StateActivated( const bool active )
{
	SetVisible(active);
}

void CHUDObject::SetVisible( const bool show )
{
	SetVisibleTAssets( m_assetSources, show );
	SetVisibleTAssets( m_assetReferences, show );
}

void CHUDObject::ForceVisible( const bool show )
{
	SetVisibleTAssets( m_assetSources, show, true );
	SetVisibleTAssets( m_assetReferences, show, true );
}

#if ENABLE_HUD_EXTRA_DEBUG
void CHUDObject::DebugDraw( void )
{
	const char* objectName = g_pGame->GetHUD()->GetObjectManager()->FindObjectName(this);
	if( g_pGame->GetHUD()->GetCVars()->hud_debugDrawAssets == 3 )
	{
		if( NULL == strstr( objectName, g_pGame->GetHUD()->GetCVars()->hud_debugDrawAssets_search->GetString() ) )
		{			
			return; // the substring wasn't found, don't debug draw this asset.
		}
	}

	CryWatch("$3HUDObject$o: '$4%s$o'", objectName);
	if( g_pGame->GetHUD()->GetCVars()->hud_debugDrawAssets )
	{
		CHUDObject::TAssets::iterator assetIt = m_assetSources.begin();
		CHUDObject::TAssets::const_iterator assetEnd = m_assetSources.end();

		for(; assetIt!=assetEnd; ++assetIt)
		{
			IHUDAsset* pAsset = assetIt->second;
			pAsset->DebugDraw();
		}

		assetIt = m_assetReferences.begin();
		assetEnd = m_assetReferences.end();

		for(; assetIt!=assetEnd; ++assetIt)
		{
			IHUDAsset* pAsset = assetIt->second;
			pAsset->DebugDraw();
		}
	}
}
#endif //ENABLE_HUD_EXTRA_DEBUG

bool CHUDObject::HasClassName( const char* className )
{
	return( m_classHashID == CryStringUtils::CalculateHash(className) );
}

void CHUDObject::SetClassName( const char* className )
{
	m_classHashID = CryStringUtils::CalculateHash(className);

#if ENABLE_HUD_EXTRA_DEBUG
	cry_strncpy (m_className, className, sizeof(m_className));
#endif

}

void CHUDObject::GetMemoryUsage(ICrySizer *pSizer) const
{		
	pSizer->AddContainer(m_assetSources);
	pSizer->AddContainer(m_assetReferences);
}

//////////////////////////////////////////////////////////////////////////
