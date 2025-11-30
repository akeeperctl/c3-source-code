#include "StdAfx.h"

#include "HUD/HUDObjectManager.h"
#include "HUD/HUDStateManager.h"

#include "HUD/HUD.h"
#include "HUD/Objects/HUDObject.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDObjectFactory.h"
#include "HUD/HUDUtils.h"
#include "Flash/Flash.h"

#include "Game.h"
#include "GameRules.h"

#include <GameXmlParamReader.h>

//////////////////////////////////////////////////////////////

#if ENABLE_HUD_EXTRA_DEBUG
#include "HUD/HUDCVars.h"
#include "Utility/CryWatch.h"
#define DEBUG_OBJMAN(...) { HUD_CRYDEBUGWATCH( hud_om_debug, "OBJMAN",  __VA_ARGS__); }
#else
#define DEBUG_OBJMAN(...) (0)
#endif

#define MAX_FLASHPLAYERS 12

//////////////////////////////////////////////////////////////

struct SHOM_XMLFileInfo{
	CryFixedStringT<255>	fname;
	XmlNodeRef						xmlNode;
};
typedef std::vector<SHOM_XMLFileInfo> THOM_Files;

CHUDObjectManager::CHUDObjectManager( )
{
	m_objects.clear();

	m_pObjectFactory = new CHUDObjectFactory();

	m_playersRenderedThisFrame.reserve(MAX_FLASHPLAYERS); // shouldn't have more than 5 flash players
	m_playersRequestingAdvanceThisFrame.reserve(MAX_FLASHPLAYERS); // shouldn't have more than 5 flash players
	if (ISoftCodeMgr* pMgr = gEnv->pSoftCodeMgr)
	{
		pMgr->AddListener("HUDObjects", this, "HUDObjectMgr");
	}

}

CHUDObjectManager::~CHUDObjectManager( )
{
	ClearObjects( );
	
	delete m_pObjectFactory;

	if (ISoftCodeMgr* pMgr = gEnv->pSoftCodeMgr)
	{
		pMgr->RemoveListener("HUDObjects", this);
}
}

void CHUDObjectManager::LoadObject( const char* xml_path, const XmlNodeRef xml_bit, const char* whichAssetType )
{
	if( stricmp( xml_bit->getTag(), "HUDObject" ) )
	{
		HUDWarning( "HUD: '%s' Tag is not a HUDObject! ('%s')", xml_bit->getTag(), xml_path);
		return;
	}

	string class_name = xml_bit->getAttr( "class" );
	if( class_name.size() == 0 )
	{
		HUDWarning( "HUD: No class attribute found for HUDObject tag! ('%s')", xml_path );
		return;
	}

	CryFixedStringT<32> name = xml_bit->getAttr( "name" );
	if( name.size() == 0 )
	{
		HUDWarning( "HUD: No name found for HUD Object of '%s' Tag is not a CHUDObject! ('%s')", class_name.c_str(), xml_path );
		return;
	}

	CryFixedStringT<128> gameMode = xml_bit->getAttr( "GameMode" );
	if(gameMode.size()>0) // only skip HUDObjects if they _have_ a GameMode specifier.
	{
		const int supportedModesBits=AutoEnum_GetBitfieldFromString(gameMode.c_str(), CGameRules::S_GetGameModeNamesArray(), eGM_NUM_GAMEMODES);
		CGameRules *pGameRules=g_pGame->GetGameRules();
		const EGameMode curGameMode=(pGameRules ? pGameRules->GetGameMode() : eGM_INVALID_GAMEMODE);
		const int curGameModeBit=((curGameMode > eGM_INVALID_GAMEMODE) ? (1 << (int)curGameMode) : 0);
		if((supportedModesBits == 0) || (curGameModeBit == 0) || !(curGameModeBit & supportedModesBits))
		{
			CryLog("HUD: Skipping loading of HUDObject '%s' as the gamemode(s) '%s' doesn't match the current one", name.c_str(), gameMode.c_str() );
			return;
		}
	}

	const char *platform = xml_bit->getAttr("platform");
	if((platform != NULL) && (platform[0]))
	{
#if defined(XENON)
		bool result = (strstr(platform, "xbox")==0);
#elif defined(PS3)
		bool result = (strstr(platform, "ps3")==0);
#else
		bool result = (strstr(platform, "pc")==0);
#endif

		if (result)
			return;
	}

	IHUDObject* pHudObject = FindObjectByName( name.c_str() );

	const bool allreadyLoaded = (pHudObject!=NULL);

	if( pHudObject != NULL && !pHudObject->HasClassName( class_name.c_str() ) )
	{
		HUDWarning( "HUD: HUDObject names must be unique! Duplicate found for '%s' in '%s'.", name.c_str(), xml_path );
		return;
	}

	IHUDObject* pObject = allreadyLoaded ? pHudObject : GetHUDObjectInstance( class_name.c_str() );

	if(!pObject)
	{
		return;
	}

	SOFTCODE_RETRY(pObject, pObject->Initialize(xml_bit, whichAssetType));

	if( !allreadyLoaded )
	{
		m_objects.push_back(pObject);
		m_objectsNameMap[name.MakeLower()] = pObject;
	}
}

void CHUDObjectManager::UnloadObject( const IHUDObject* objectToUnload )
{
	THUDObjectList::iterator it = m_objects.begin();
	while(it!=m_objects.end())
	{
		if( *it == objectToUnload )
		{
			SAFE_DELETE(objectToUnload);
			m_objects.erase( it );
			return;
		}
	}
}

XmlNodeRef CHUDObjectManager::LoadObjectsFile( const char* xml_path ) const
{
	XmlNodeRef hud_objects = GetISystem()->LoadXmlFromFile(xml_path);

	if(!hud_objects)
	{
		HUDWarning(  "HUD: FAILED to load file '%s'", xml_path );
	}

	return hud_objects;
}

void CHUDObjectManager::InitObjects( void )
{
	CryLog("HUD: Initialising HUDObjects");
	INDENT_LOG_DURING_SCOPE();

	THUDObjectList::iterator it = m_objects.begin();
	
	// All HUDObjects need to be hidden by default
	// and _then_ init'd as init occasionaly changes the
	// visibility state of the object.
	const THUDObjectList::const_iterator end = m_objects.end();
	while(it!=end)
	{
		IHUDObject* pObject = (*it);
#if ENABLE_HUD_EXTRA_DEBUG
		INDENT_LOG_DURING_SCOPE(true, "Hiding \"%s\"", pObject->DbgGetClassName());
#endif
		SOFTCODE_RETRY(pObject, pObject->SetVisible(false));
		++it;
	}

	it = m_objects.begin();
	while(it!=end)
	{
		IHUDObject* pObject = (*it);
#if ENABLE_HUD_EXTRA_DEBUG
		INDENT_LOG_DURING_SCOPE(true, "Initialising \"%s\"", pObject->DbgGetClassName());
#endif
		SOFTCODE_RETRY(pObject, pObject->Init());
		++it;
	}

	it = m_objects.begin();
	while(it!=end)
	{
		IHUDObject* pObject = (*it);
#if ENABLE_HUD_EXTRA_DEBUG
		INDENT_LOG_DURING_SCOPE(true, "Doing post-init forced advance for \"%s\"", pObject->DbgGetClassName());
#endif
		SOFTCODE_RETRY(pObject, pObject->ManagerPostInitForceAdvance());
		++it;
	}
}

void CHUDObjectManager::OnlyInitObjects( void )
{
	THUDObjectList::iterator it = m_objects.begin();
	const THUDObjectList::const_iterator end = m_objects.end();
	it = m_objects.begin();
	while(it!=end)
	{
		IHUDObject* pObject = (*it);
#if ENABLE_HUD_EXTRA_DEBUG
		INDENT_LOG_DURING_SCOPE(true, "Initialising \"%s\"", pObject->DbgGetClassName());
#endif
		SOFTCODE_RETRY(pObject, pObject->Init());
		++it;
	}
}

int CHUDObjectManager::GetObjectsInNode( const XmlNodeRef hud_objects )
{
	return (hud_objects != NULL) ? CGameXmlParamReader(hud_objects).GetFilteredChildCount() : 0;
}

void CHUDObjectManager::LoadObjects( const char* xml_path, const XmlNodeRef hud_objects )
{
	if(!hud_objects)
	{
		HUDWarning( "HUD: Failed to load HUDObjects xml file '%s'", xml_path );
		return;
	}

	CGameXmlParamReader objectsReader(hud_objects);

	const int number_objects = objectsReader.GetUnfilteredChildCount();

	// Load all assets with out dependencies i.e. assets which may contain subgfx assets
	for(int objId = 0; objId < number_objects; ++objId)
	{
		const XmlNodeRef child = objectsReader.GetFilteredChildAt(objId);
		if (child != NULL)
		{
			LoadObject( xml_path, child, "Gfx" );
			LoadObject( xml_path, child, "CGF" );
		}
	}// for objId

	// Load all assets which have dependencies.
	for(int objId = 0; objId < number_objects; ++objId)
	{
		const XmlNodeRef child =  objectsReader.GetFilteredChildAt(objId);
		if (child != NULL)
		{
			LoadObject( xml_path, child, "SubGfx" );
		}
	}// for objId
}

void CHUDObjectManager::ClearObjects( void )
{
	CryLog("HUD: Unloading HUDObjects");
	INDENT_LOG_DURING_SCOPE();

	PreDeleteObjects();

	CHUDFSCommandHandler::FreeFSCommandListeners();

	THUDObjectList::iterator it = m_objects.begin();
	while(it!=m_objects.end())
	{
		SOFTCODE_RETRY((*it), (*it)->ManagerPreDeleteAssets());       // Where a HUDObject's assets should clear up their flash references.
		SOFTCODE_RETRY((*it), (*it)->ManagerDeleteAssetRefs());       // Where references into other flash files should clear up their flash references.
		++it;
	}

#if (ENABLE_HUD_EXTRA_DEBUG && FLASHUTILS_TRACKALLOCS)
	if (FlashUtils::SFlashAllocTracker* pAllocTracker = HUDDefines::GetAllocTracker())
	{
		pAllocTracker->ReportUnreleasedVars();
	}
#endif //ENABLE_HUD_EXTRA_DEBUG

	it = m_objects.begin();
	while(it!=m_objects.end())
	{
		SAFE_DELETE(*it);   // Deletes the HUDObjects and releases it's [references to] FlashPlayers.
		++it;
	}

	stl::free_container(m_objects);
	m_objectsNameMap.clear();
}

void CHUDObjectManager::PreDeleteObjects( void )
{
	THUDObjectList::iterator it = m_objects.begin();
	while(it!=m_objects.end())
	{
		SOFTCODE_RETRY((*it), (*it)->PreDelete());                    // Where HUDObjects should clear up their flash references.
		++it;
	}
}

void CHUDObjectManager::LoadObjectsFromFileList( char* xml_path )
{
	XmlNodeRef xml = GetISystem()->LoadXmlFromFile(xml_path);
	if(!xml)
	{
		HUDWarning( "HUD: Failed to load HUD Objects xml file '%s'", xml_path );
		return;
	}

	CryLog("HUD: Loading HUDObjects");
	INDENT_LOG_DURING_SCOPE();

	CGameXmlParamReader paramNode(xml);

	int numberObjectsToLoad = 0;
	const int childXmlNodeCount = paramNode.GetUnfilteredChildCount();
	THOM_Files files;
	for(int i = 0; i < childXmlNodeCount; ++i)
	{
		const XmlNodeRef child = paramNode.GetFilteredChildAt(i);
		// Only interested in 'File' tags
		if( (child != NULL) && (0 == stricmp("File", child->getTag()) ) )
		{
			SHOM_XMLFileInfo fi;
			fi.fname = child->getAttr("path");
			fi.xmlNode = LoadObjectsFile( fi.fname.c_str() );
			if( fi.xmlNode )
			{
				files.push_back(fi);
				numberObjectsToLoad += GetObjectsInNode(fi.xmlNode);
			}
		}
	}

	m_objects.reserve( numberObjectsToLoad );

	THOM_Files::iterator file_it = files.begin();
	THOM_Files::iterator file_end = files.end();
	for(; file_it != file_end; ++file_it )
	{
		const char* fname = file_it->fname.c_str();
		const XmlNodeRef xmlNode = file_it->xmlNode;

		// Get the info about the file from the xml.
		LoadObjects( fname, xmlNode ); // Conditional loading for mp vs single player is handled by the GAME="MP" attribute and filtered by FilterXMLNode().
	}
}

IHUDObject* CHUDObjectManager::FindObjectByName( const char* object_ref_name )
{
	CryFixedStringT<32> object_name( object_ref_name );
	object_name.MakeLower();
	THUDObjectNameMap::iterator it = m_objectsNameMap.find(object_name);
	if( it == m_objectsNameMap.end() )
	{
		return NULL;
	}

	return it->second;
}


const char* CHUDObjectManager::FindObjectName( const IHUDObject* pObject ) const
{
	THUDObjectNameMap::const_iterator it = m_objectsNameMap.begin();
	THUDObjectNameMap::const_iterator end = m_objectsNameMap.end();
	for(; it!=end; ++it )
	{
		if( it->second == pObject )
		{
			return it->first.c_str();
		}
	}

	CRY_ASSERT_MESSAGE(0, "HUD: Object not found in map!");
	return "";
}


IHUDObject* CHUDObjectManager::GetHUDObjectInstance(const char* className)
{
	return m_pObjectFactory->GetClassInstance(className);
}

void CHUDObjectManager::GetMemoryUsage( ICrySizer *pSizer ) const
{
	pSizer->AddObject(this, sizeof(*this));
	pSizer->AddObject(m_pObjectFactory);
	pSizer->AddContainer(m_objectsNameMap);
	pSizer->AddContainer(m_objects);	
}

void CHUDObjectManager::ForceObjectsVisible(const bool visible)
{
	THUDObjectList::iterator it = m_objects.begin();
	const THUDObjectList::const_iterator end = m_objects.end();
	while(it!=end)
	{
		IHUDObject* pObject = (*it);
		SOFTCODE_RETRY(pObject, pObject->ForceVisible(visible));
		++it;
	}
}

void CHUDObjectManager::UnloadOnDemandAsset(IHUDObject* pObjectWithAsset, IHUDAsset* pAsset, const char* szAssetName)
{
	CRY_ASSERT(szAssetName);
	CRY_ASSERT(pAsset);

	if (pObjectWithAsset && pAsset && pAsset->IsLoadableOnDemand() && pAsset->IsLoaded() && szAssetName)
	{
		// Need to remember current flash player to determine sub assets
		IFlashPlayer* pCurrentFlashPlayer = pAsset->GetFlashPlayer();
		CRY_ASSERT(pCurrentFlashPlayer);
		pCurrentFlashPlayer->AddRef();

		// First unload the actual asset and notify containing object
		pAsset->UnloadOnDemand();
		pObjectWithAsset->UnloadOnDemandAssetData(szAssetName, pAsset);

		// A dummy flash player was created in unload, so get it to assign to all the sub assets
		IFlashPlayer* pNewFlashPlayer = pAsset->GetFlashPlayer();
		CRY_ASSERT(pNewFlashPlayer);

		THUDObjectList::iterator it = m_objects.begin();
		const THUDObjectList::const_iterator end = m_objects.end();
		while(it!=end)
		{
			IHUDObject* pObject = (*it);
			CRY_ASSERT(pObject);
			pObject->UnloadOnDemandAsset(szAssetName, pAsset, pCurrentFlashPlayer, pNewFlashPlayer, true);

			++it;
		}

		pCurrentFlashPlayer->Release();
	}
}

void CHUDObjectManager::LoadOnDemandAsset(IHUDObject* pObjectWithAsset, IHUDAsset* pAsset, const char* szAssetName)
{
	CRY_ASSERT(pObjectWithAsset);
	CRY_ASSERT(szAssetName);
	CRY_ASSERT(pAsset);

	if (pObjectWithAsset && pAsset && pAsset->IsLoadableOnDemand() && !pAsset->IsLoaded() && szAssetName)
	{
		// Need to remember current flash player to determine sub assets
		IFlashPlayer* pCurrentFlashPlayer = pAsset->GetFlashPlayer();
		CRY_ASSERT(pCurrentFlashPlayer);
		pCurrentFlashPlayer->AddRef();

		// First load the actual asset and notify containing object
		pAsset->LoadOnDemand();
		pObjectWithAsset->LoadOnDemandAssetData(szAssetName, pAsset);

		// Need to get the new flash player assigned from LoadOnDemand, and assign it to the all the sub assets in notify all the associated hud objects
		IFlashPlayer* pNewFlashPlayer = pAsset->GetFlashPlayer();
		CRY_ASSERT(pNewFlashPlayer);

		THUDObjectList::iterator it = m_objects.begin();
		const THUDObjectList::const_iterator end = m_objects.end();
		while(it!=end)
		{
			IHUDObject* pObject = (*it);
			CRY_ASSERT(pObject);
			pObject->LoadOnDemandAsset(szAssetName, pAsset, pCurrentFlashPlayer, pNewFlashPlayer, true);

			++it;
		}

		pCurrentFlashPlayer->Release();
	}
}

void CHUDObjectManager::UnloadOnDemand3DAssets(IFlashPlayer* pHud3DFlashPlayer, const char* szObjectName, const char* szAssetName)
{
	CRY_ASSERT(pHud3DFlashPlayer);

	// Double check that object + asset passed in actually has 3d flash material
	IHUDObject* p3DHUDObject = FindObjectByName(szObjectName);
	CRY_ASSERT(p3DHUDObject != NULL);
	if (p3DHUDObject)
	{
		IHUDAsset* p3DHUDAsset = p3DHUDObject->GetAsset(szAssetName);
		CRY_ASSERT(p3DHUDAsset != NULL);
		if (p3DHUDAsset)
		{
			IFlashPlayer* pFlashPlayer = p3DHUDAsset->GetFlashPlayer();
			CRY_ASSERT(pFlashPlayer != NULL);
			CRY_ASSERT(pFlashPlayer == pHud3DFlashPlayer);
			if (p3DHUDAsset->IsLoaded() && pFlashPlayer && (pFlashPlayer == pHud3DFlashPlayer))
			{
				IFlashPlayer* pNewDummy3DHUDFlashPlayer = CFlash::CreateSafeFlashPlayerInstance(); // Need to always make sure have a player
				CRY_ASSERT(pNewDummy3DHUDFlashPlayer);
				if (pNewDummy3DHUDFlashPlayer)
				{
					THUDObjectList::iterator it = m_objects.begin();
					const THUDObjectList::const_iterator end = m_objects.end();
					while(it!=end)
					{
						IHUDObject* pObject = (*it);
						CRY_ASSERT(pObject);
						pObject->UnloadOnDemandAsset(szAssetName, p3DHUDAsset, pHud3DFlashPlayer, pNewDummy3DHUDFlashPlayer, true);

						++it;
					}

					pNewDummy3DHUDFlashPlayer->Release();
				}
			}
		}
	}
}

void CHUDObjectManager::LoadOnDemand3DAssets(IFlashPlayer* pHud3DFlashPlayer, const char* szObjectName, const char* szAssetName)
{
	CRY_ASSERT(pHud3DFlashPlayer);

	// Double check that object + asset passed in actually has 3d flash material
	IHUDObject* p3DHUDObject = FindObjectByName(szObjectName);
	CRY_ASSERT(p3DHUDObject != NULL);
	if (p3DHUDObject)
	{
		IHUDAsset* p3DHUDAsset = p3DHUDObject->GetAsset(szAssetName);
		CRY_ASSERT(p3DHUDAsset != NULL);
		if (p3DHUDAsset)
		{
			IFlashPlayer* pFlashPlayer = p3DHUDAsset->GetFlashPlayer();
			CRY_ASSERT(pFlashPlayer != NULL);
			if (pFlashPlayer)
			{
				// Unload the dummy flash players + replace with the 3d hud flash player
				// Need to remember current flash player to determine sub assets
				IFlashPlayer* pCurrentFlashPlayer = p3DHUDAsset->GetFlashPlayer();
				CRY_ASSERT(pCurrentFlashPlayer);
				pCurrentFlashPlayer->AddRef();

				// Assign new 3d flashplayer to all the assets + sub assets
				THUDObjectList::iterator it = m_objects.begin();
				const THUDObjectList::const_iterator end = m_objects.end();
				while(it!=end)
				{
					IHUDObject* pObject = (*it);
					CRY_ASSERT(pObject);
					pObject->LoadOnDemandAsset(szAssetName, p3DHUDAsset, pCurrentFlashPlayer, pHud3DFlashPlayer, true);

					++it;
				}

				pCurrentFlashPlayer->Release();
			}
		}
	}
}

void CHUDObjectManager::ResetFlashPlayersTickStatus()
{
#if ENABLE_HUD_EXTRA_DEBUG
	if(g_pGame->GetHUD()->GetCVars()->hud_capturing_debug)
	{
		TFlashPlayers::const_iterator it = m_playersRenderedThisFrame.begin();
		const TFlashPlayers::const_iterator end = m_playersRenderedThisFrame.end();
		for(;it<end;++it)
		{
			const IFlashPlayer* pFlashPlayer = *it;
			DEBUG_OBJMAN("%s(%p)", pFlashPlayer->GetFilePath(), pFlashPlayer);
		}
	}
#endif //ENABLE_HUD_EXTRA_DEBUG

	DEBUG_OBJMAN("%d flash players explicitly renderlocklessed last frame", m_playersRenderedThisFrame.size() );
	m_playersRenderedThisFrame.clear();
}


const bool CHUDObjectManager::RequestFlashPlayerAdvance( IFlashPlayer* pPlayer )
{
	if(!FlashPtrExistsInArray(m_playersRequestingAdvanceThisFrame, pPlayer))
	{
		assert(m_playersRequestingAdvanceThisFrame.size()<MAX_FLASHPLAYERS);
		m_playersRequestingAdvanceThisFrame.push_back(pPlayer);
		return true;
	}
	return false;
}

void CHUDObjectManager::ProcessRequestedFlashPlayerAdvances( const float frameTime )
{
	TFlashPlayers::const_iterator it = m_playersRequestingAdvanceThisFrame.begin();
	const TFlashPlayers::const_iterator end = m_playersRequestingAdvanceThisFrame.end();
	for(;it<end;++it)
	{
		IFlashPlayer* pFlashPlayer = *it;

		const bool bAlreadyAdvanced = FlashPtrExistsInArray(m_playersRenderedThisFrame, pFlashPlayer);

		if(!bAlreadyAdvanced)
		{
			// Only advance if not advanced already in the render
			pFlashPlayer->Advance(frameTime);

#if ENABLE_HUD_EXTRA_DEBUG
			CryLog("CHUDObjectManager Manually advanced outside flash of render, %s(%p) ", pFlashPlayer->GetFilePath(), pFlashPlayer);
#endif //ENABLE_HUD_EXTRA_DEBUG
		}
	}

	m_playersRequestingAdvanceThisFrame.clear();
}

const bool CHUDObjectManager::FlashPtrExistsInArray(const TFlashPlayers& testArray, IFlashPlayer* pPlayer )
{
	TFlashPlayers::const_iterator it = testArray.begin();
	const TFlashPlayers::const_iterator end = testArray.end();
	for(;it<end;++it)
	{
		const IFlashPlayer* pFlashPlayer = *it;
		if(pPlayer==pFlashPlayer)
		{
			return true;
		}
	}
	return false;
}

const bool CHUDObjectManager::FlashPlayerAlreadyRenderedThisFrame( IFlashPlayer* pPlayer )
{
	if(!FlashPtrExistsInArray(m_playersRenderedThisFrame, pPlayer))
	{
		assert(m_playersRenderedThisFrame.size()<MAX_FLASHPLAYERS);
		m_playersRenderedThisFrame.push_back(pPlayer);
		return false;
	}
	return true;	
}


void CHUDObjectManager::InstanceReplaced(void* pOldInstance, void* pNewInstance)
{
	const size_t numObjects = m_objects.size();
	for(size_t i=0; i<numObjects; ++i)
	{
		if(m_objects[i] == pOldInstance)
		{
			IHUDObject* pOld = (IHUDObject*)pOldInstance;
			IHUDObject* pNew = (IHUDObject*)pNewInstance;
			m_objects[i] = pNew;
#ifdef SOFTCODE_ENABLED
			pNew->SoftCodeInitOnRuntime();
#endif
		}
	}
	g_pGame->GetHUD()->GetStateManager()->InstanceReplaced(pOldInstance, pNewInstance);
	CHUDEventDispatcher::ListenerInstanceReplaced(pOldInstance, pNewInstance);
}

void CHUDObjectManager::Serialize( TSerialize ser )
{
	ser.BeginGroup( "HUDObjectManager" );
	{
		THUDObjectList::const_iterator itEnd = m_objects.end();
		char objName[32] = "HUD_X";
		for(THUDObjectList::iterator it = m_objects.begin(); it != itEnd; ++it)
		{
			IHUDObject* obj = *it;
			if(obj && obj->NeedSerialize())
			{
				itoa(obj->GetClassHashID(), &objName[4], 10);

				ser.BeginGroup(objName);
				{
					SOFTCODE_RETRY(obj, obj->Serialize(ser));
					ser.EndGroup();
				}
			}
		}

		ser.EndGroup();
	}
}
