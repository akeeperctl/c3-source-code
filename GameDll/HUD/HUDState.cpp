#include "StdAfx.h"
#include "HUDState.h"

#include "HUD/HUD.h"
#include "HUD/Objects/HUDObject.h"
#include "HUD/HUDStateManager.h"
#include "HUD/HUDObjectManager.h"
#include "HUD/UIElementManager.h"

#include "HUD/UI/IUIElement.h"

#include "GameRules.h"

#include "Utility/CryWatch.h"
#include "Utility/DesignerWarning.h"

#include "StlUtils.h"

#include <GameXmlParamReader.h>

//////////////////////////////////////////////////////////////////////////


CHUDState::CHUDState() : m_active(false)
{
	if (ISoftCodeMgr* pMgr = gEnv->pSoftCodeMgr)
	{
		pMgr->AddListener("HUDObjects", this, "HUDObjectMgr");
	}
#if ENABLE_HUD_TESTS
	m_stateManager = NULL;
	m_objectManager = NULL;
#endif
}

CHUDState::~CHUDState()
{
	if (ISoftCodeMgr* pMgr = gEnv->pSoftCodeMgr)
	{
		pMgr->RemoveListener("HUDObjects", this);
	}
	// clear the references to objects and other states required by this one.
	m_objects.clear();
	m_otherRequiredStates.clear();
	m_modeAddons.clear();
}

void CHUDState::Initialize(const XmlNodeRef state, CHUDObjectManager* pObjectManager, CUIElementManager* pElementManager, CHUDStateManager* pStateManager)
{
#if ENABLE_HUD_TESTS
	m_stateManager = pStateManager;
	m_objectManager = pObjectManager;
#endif

	CGameXmlParamReader stateReader(state);

	const int iNumStateChildren = stateReader.GetUnfilteredChildCount();
	for(int i = 0; i < iNumStateChildren; ++i)
	{		
		const XmlNodeRef child = stateReader.GetFilteredChildAt(i);

		IF_UNLIKELY(child == NULL)
		{
			continue;
		}

		const char* tagname = child->getTag();

		if( g_pGameCVars->g_modevarivar_proHud )
		{
			// TODO: Move this out of this if when more gamemode specific hud variants are supported
			EHUDStateHiddenForGameVariantsFlags gameModeFlags = pStateManager->GetGameVariantsHiddenForBitSet( child->getAttr("hiddenmodes") );

			if(gameModeFlags&eHSVM_Pro)
			{
				continue; // don't show in this state
			}
		}

		if( stricmp( tagname, "HUDObjectRef" ) )
		{
			if( stricmp( tagname, "HUDStateRef" ) )
			{
				if( stricmp( tagname, "HUDUIRef" ) )
				{
					if( stricmp( tagname, "HUDAddonRef" ) )
					{
						CRY_ASSERT_MESSAGE( 0, string().Format( "HUD: Unknown tag found initializing state was expecting one of \"HUDObjectRef\", \"HUDStateRef\", \"HUDUIRef\" or \"HUDAddonRef\". Instead got '%s'.", tagname ) );
						continue;
					}

					const char* typeName = child->getAttr("type");
					SHUDStateGameModeAddon* pAddons = pStateManager->FindGameModeAddonByTypeName(typeName);
					CRY_ASSERT_MESSAGE( pAddons, string().Format( "HUD: GameModeAddon of type '%s' not found in HUD_Impl!.", typeName ) );
					if (pAddons)
					{
						m_modeAddons.push_back(pAddons);
					}
					continue;
				}
				
				IHUDUIElement* pUiElement = pElementManager->FindSubElement(child->getAttr( "name" ));
				CRY_ASSERT_MESSAGE( pUiElement, string().Format( "HUD: UI Element '%s' not found in HUD_Impl!.", child->getAttr( "name" ) ) );
				if(pUiElement)
				{
					m_uiElements.push_back(pUiElement);
				}
				continue;
			}

			const char* depState_name = child->getAttr( "name" );
			IHUDState* depState = pStateManager->FindStateByName(depState_name);
			DesignerWarning( depState != CHUDStateManager::s_pHUDStateNULL, "HUD: HUD State '%s' depends on '%s' which does not exist (yet)!", pStateManager->FindStateName(this), depState_name );
			m_otherRequiredStates.push_back( depState ); // could be null state, find state should log warnings.
			continue;
		}

		const char *platform = child->getAttr("platform");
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
				continue;
		}

		// Is this object an overlay (e.g. suit-menu, cross-hair, etc.) 
		const char* objectName = "";
		bool is_overlay = false;

		const int iNumAttributes = child->getNumAttributes();
		for(int j=0; j<iNumAttributes; j++ )
		{

			const char* attributeName = NULL, *value = NULL;
			child->getAttributeByIndex(j, &attributeName, &value);

			if( !stricmp( attributeName, "name" ) )
			{		
				objectName = child->getAttr( "name" );
			}
			else if( !stricmp( attributeName, "isoverlay" ) )
			{
				is_overlay = true;
			}
			else if( !stricmp( attributeName, "platform" ) || !stricmp( attributeName, "hiddenmodes" ) )
			{
				// already handled
			}
			else
			{
				CRY_ASSERT_MESSAGE( 0, string().Format( "HUD: Whilst initializing state could not find found unknown attribute for HUDObject '%s' : Attribute was '%s'.", child->getAttr( "name" ), attributeName ) );
			}
		}


		IHUDObject* pObject = pObjectManager->FindObjectByName( objectName );
		CRY_ASSERT_MESSAGE( pObject, string().Format( "HUD: Whilst initializing state could not find object reference '%s'.", objectName ) );
		if(pObject)
		{
			m_objects.push_back(pObject);

#if ENABLE_HUD_TESTS
			if( is_overlay )
			{
#if IS_HUD_DEV
				CryLog( "HUD: Registering '%s.%s' as overlay : '%s'.", pStateManager->FindStateName(this), objectName, pObjectManager->FindObjectName(pObject) );
#endif //IS_HUD_DEV
				m_overlayObjects.push_back( pObject );
			}

			// Check sub-node for Allowed Overlays - object-object-specific
			CGameXmlParamReader childReader(child);
			const int iNumRefChildren = childReader.GetUnfilteredChildCount();
			for(int j=0; j<iNumRefChildren; j++)
			{
				const XmlNodeRef refChild = childReader.GetFilteredChildAt(j);
				
				IF_UNLIKELY(refChild == NULL)
				{
					continue;
				}

				const char* refChildName = refChild->getTag();
				if( !stricmp( refChildName, "AllowedOverlaps" ) )
				{
					CGameXmlParamReader refChildReader(refChild);

					const int iNumAllowedOverlaps = refChildReader.GetUnfilteredChildCount();
					THUDObjects allowedObjects;
					allowedObjects.reserve( refChildReader.GetFilteredChildCount() );
					for(int k=0; k<iNumAllowedOverlaps; ++k)
					{
						const XmlNodeRef allowedOverlayNode = refChildReader.GetFilteredChildAt(k);

						if (allowedOverlayNode)
						{
							CRY_ASSERT_MESSAGE( !stricmp( "ref", allowedOverlayNode->getTag() ), "HUD: Unknown tag in allowed overlays!" );
							IHUDObject* pAllowedObject = pObjectManager->FindObjectByName( allowedOverlayNode->getAttr("name") );
							allowedObjects.push_back( pAllowedObject );
						}
					}

					m_allowedOverlaps.insert(THUDObjectsOkToOverlap::value_type(pObject, allowedObjects));
				}
				else
				{
					CRY_ASSERT_MESSAGE( 0, string().Format( "HUD: Whilst initializing state found unkown tag '%s' for object '%s'.", refChildName, objectName ) );
				}
			}

			const char* activeStateName = pStateManager->FindStateName(this);

			TRequiredStates::const_iterator it_subState = m_otherRequiredStates.begin();
			TRequiredStates::const_iterator end_subState = m_otherRequiredStates.end();
			for( ; it_subState!=end_subState; ++it_subState )
			{
				const IHUDState* subState = *it_subState;
				const char* subStateName = pStateManager->FindStateName(subState);

#if IS_HUD_DEV
				CryLog( "HUD: '%s' : Copying Allowed Overlaps from State '%s'.", activeStateName, subStateName );
#endif //IS_HUD_DEV
				
				const THUDObjectsOkToOverlap* sub_allowedOverlaps = subState->GetAllowedObjectObjectOverlaps();
				
				THUDObjectsOkToOverlap::const_iterator it_subObjectAllowedOverlap = sub_allowedOverlaps->begin();
				THUDObjectsOkToOverlap::const_iterator end_subObjectAllowedOverlap = sub_allowedOverlaps->end();
				for( ; it_subObjectAllowedOverlap!=end_subObjectAllowedOverlap; ++it_subObjectAllowedOverlap )
				{
					const IHUDObject* pSubObject = it_subObjectAllowedOverlap->first;
					const THUDObjects& subObjectsAllowed = it_subObjectAllowedOverlap->second;

					THUDObjects::const_iterator it_allowedSubObject = subObjectsAllowed.begin();
					THUDObjects::const_iterator end_allowedSubObject = subObjectsAllowed.end();
					for( ; it_allowedSubObject!=end_allowedSubObject; ++it_allowedSubObject )
					{
						const IHUDObject* pOtherSubObject = *it_allowedSubObject;
#if IS_HUD_DEV
						CryLog( "HUD: \t\t'%s' & '%s'", pObjectManager->FindObjectName(pSubObject), pObjectManager->FindObjectName(pOtherSubObject) );
#endif //IS_HUD_DEV
					}

					THUDObjectsOkToOverlap::iterator it_objectAllowedInfo = m_allowedOverlaps.find( pSubObject );
					THUDObjectsOkToOverlap::const_iterator end_objectAllowedInfo = m_allowedOverlaps.end();
					
					if( it_objectAllowedInfo == end_objectAllowedInfo )
					{ 
						// not found, dump.
						m_allowedOverlaps.insert(THUDObjectsOkToOverlap::value_type(pSubObject, subObjectsAllowed));
					}
					else
					{
						THUDObjects& objectsAllowed = it_objectAllowedInfo->second;
						objectsAllowed.insert( objectsAllowed.end(), subObjectsAllowed.begin(), subObjectsAllowed.end()  );
					}
				}
			}

#endif // ENABLE_HUD_TESTS
		}
	}
}

// TODO : Recursion checks.
/*static*/ void CHUDState::Update(float frameTime, CHUDObjectManager* pObjectManager)
{
	HUD_PIXMARKER("HUDObjectUpdate");
	THUDObjects::const_iterator objects_it = m_objects.begin();
	THUDObjects::const_iterator objects_end = m_objects.end();
	for(; objects_it!=objects_end; ++objects_it)
	{
		IHUDObject* pObject = *objects_it;
		HUD_PIXMARKER("HUDObject_%s", pObjectManager->FindObjectName(pObject));
		SOFTCODE_RETRY(pObject, pObject->Update(frameTime));
	}

	CGameRules* pGameRules = g_pGame->GetGameRules();
	if(!pGameRules)
	{
		return;
	}

	const EGameMode  gameModeIdx = pGameRules->GetGameMode();

	HUD_PIXMARKER("HUDGameModeAddons");
	TModeAddonsList::const_iterator addons_it = m_modeAddons.begin();
	TModeAddonsList::const_iterator addons_end = m_modeAddons.end();
	for(; addons_it!=addons_end; ++addons_it)
	{
		(*addons_it)->Update(gameModeIdx, frameTime);
	}

	HUD_PIXMARKER("HUDOtherStates");
	TRequiredStates::iterator state_it = m_otherRequiredStates.begin();
	TRequiredStates::iterator state_end = m_otherRequiredStates.end();
	for(;state_it!=state_end;++state_it)
	{
		IHUDState* otherState = *state_it;
		otherState->Update(frameTime, pObjectManager);
	}

	HUD_PIXMARKER("HUDUiElements");
	TUIElements::const_iterator ui_it = m_uiElements.begin();
	TUIElements::const_iterator ui_end = m_uiElements.end();
	for(; ui_it!=ui_end; ++ui_it)
	{
		(*ui_it)->Update(frameTime);
	}
	HUD_PIXMARKER("HUDStateUpdateDone");
}

void CHUDState::Advance(float frameTime, CHUDObjectManager* pObjectManager)
{
	// By this point we know that all frame-data has been sent to the HUD Assets, 
	// so now we can Advance all the flash.
	THUDObjects::const_iterator objects_it = m_objects.begin();
	THUDObjects::const_iterator objects_end = m_objects.end();
	for(; objects_it!=objects_end; ++objects_it)
	{
		IHUDObject* pObject = *objects_it;
		HUD_PIXMARKER("HUDObjectAdvance_%s", pObjectManager->FindObjectName(pObject));
		SOFTCODE_RETRY(pObject, pObject->ManagerAdvanceAndRender(frameTime, pObjectManager));
	}

	CGameRules* pGameRules = g_pGame->GetGameRules(); // can be NULL in HUD Tests.
	if( pGameRules )
	{// game mode add ons
		const EGameMode  gameModeIdx = pGameRules->GetGameMode();

		TModeAddonsList::const_iterator addons_it = m_modeAddons.begin();
		TModeAddonsList::const_iterator addons_end = m_modeAddons.end();
		for(; addons_it!=addons_end; ++addons_it)
		{
			SHUDStateGameModeAddon* pAddon = (*addons_it);
			pAddon->ManagerAdvanceAndRender(gameModeIdx, frameTime, pObjectManager);
		}
	}

	TRequiredStates::iterator state_it = m_otherRequiredStates.begin();
	TRequiredStates::iterator state_end = m_otherRequiredStates.end();
	for(;state_it!=state_end;++state_it)
	{
		IHUDState* otherState = *state_it;
		otherState->Advance(frameTime, pObjectManager);
	}
}

// TODO : Recursion checks.
void CHUDState::Draw() const
{
	TUIElements::const_iterator ui_it = m_uiElements.begin();
	TUIElements::const_iterator ui_end = m_uiElements.end();
	for(; ui_it!=ui_end; ++ui_it)
	{
		(*ui_it)->Draw();
	}

	THUDObjects::const_iterator it = m_objects.begin();
	THUDObjects::const_iterator end = m_objects.end();
	for(; it!=end; ++it)
	{
		IHUDObject* pObject = (*it);
		SOFTCODE_RETRY(pObject, pObject->Draw());
	}

	CGameRules* pGameRules = g_pGame->GetGameRules(); // can be NULL in HUD Tests.
	if( pGameRules )
	{// game mode add ons
		const EGameMode  gameModeIdx = pGameRules->GetGameMode();

		TModeAddonsList::const_iterator addons_it = m_modeAddons.begin();
		TModeAddonsList::const_iterator addons_end = m_modeAddons.end();
		for(; addons_it!=addons_end; ++addons_it)
		{
			(*addons_it)->Draw(gameModeIdx);
		}
	}

	TRequiredStates::const_iterator state_it = m_otherRequiredStates.begin();
	TRequiredStates::const_iterator state_end = m_otherRequiredStates.end();
	for(;state_it!=state_end;++state_it)
	{
		IHUDState* otherState = *state_it;
		otherState->Draw( );
	}
}

#if ENABLE_HUD_EXTRA_DEBUG
void CHUDState::DebugDraw()
{
	CryWatch( "$2HUDState$o '%s'", g_pGame->GetHUD()->GetStateManager()->FindStateName(this) );

	/*
	TUIElements::const_iterator ui_it = m_uiElements.begin();
	TUIElements::const_iterator ui_end = m_uiElements.end();
	for(; ui_it!=ui_end; ++ui_it)
	{
		(*ui_it)->DebugDraw();
	}
	*/

	THUDObjects::const_iterator it = m_objects.begin();
	THUDObjects::const_iterator end = m_objects.end();
	for(; it!=end; ++it)
	{
		IHUDObject* pObject = (*it);
		SOFTCODE_RETRY(pObject, pObject->DebugDraw());
	}

	CGameRules* pGameRules = g_pGame->GetGameRules(); // can be NULL in HUD Tests.
	if( pGameRules )
	{// game mode add ons
		const EGameMode  gameModeIdx = pGameRules->GetGameMode();

		TModeAddonsList::const_iterator addons_it = m_modeAddons.begin();
		TModeAddonsList::const_iterator addons_end = m_modeAddons.end();
		for(; addons_it!=addons_end; ++addons_it)
		{
			(*addons_it)->DebugDraw(gameModeIdx);
		}
	}

	TRequiredStates::const_iterator state_it = m_otherRequiredStates.begin();
	TRequiredStates::const_iterator state_end = m_otherRequiredStates.end();
	for(;state_it!=state_end;++state_it)
	{
		IHUDState* otherState = *state_it;
		otherState->DebugDraw( );
	}
}
#endif //ENABLE_HUD_EXTRA_DEBUG

#if ENABLE_HUD_EXTRA_DEBUG
void CHUDState::InitializeWithSingleObject( IHUDObject* pObject )
{
	assert(m_objects.size()==0);
	CRY_ASSERT_MESSAGE( pObject, string().Format( "HUD: Whilst initializing state could not find object reference '%p'.", pObject ) );
	if(pObject)
	{
		m_objects.push_back(pObject);
	}
}
#endif //ENABLE_HUD_EXTRA_DEBUG

void CHUDState::SetActive( const bool active, const bool recursive ) 
{ 
	// Standard HUDObjects
	THUDObjects::iterator objectIt = m_objects.begin();
	THUDObjects::const_iterator objectEnd = m_objects.end();
	for(; objectIt!=objectEnd; ++objectIt)
	{
		IHUDObject* pHudObject = *objectIt;
		SOFTCODE_RETRY(pHudObject, pHudObject->StateActivated(active));
	}

	// Game-mode specific Addons
	CGameRules* pGameRules = g_pGame->GetGameRules(); // can be NULL in HUD Tests.
	if( pGameRules )
	{
		const EGameMode  gameModeIdx = pGameRules->GetGameMode();

		TModeAddonsList::const_iterator addons_it = m_modeAddons.begin();
		TModeAddonsList::const_iterator addons_end = m_modeAddons.end();
		for(; addons_it!=addons_end; ++addons_it)
		{
			SHUDStateGameModeAddon* pAddon = (*addons_it);
			pAddon->StateActivated(gameModeIdx, active);
		}
	}

	if( recursive )
	{
		TRequiredStates::iterator  it = m_otherRequiredStates.begin();
		TRequiredStates::const_iterator end = m_otherRequiredStates.end();
		for(;it!=end;++it)
		{
			IHUDState* otherState = *it;
			otherState->SetActive( active, recursive );
		}
	}

	m_active = active; 
}

void CHUDState::InstanceReplaced(void* pOldInstance, void* pNewInstance)
{
	const size_t numObjects = m_objects.size();
	for(size_t i=0; i<numObjects; ++i)
	{
		if(m_objects[i] == pOldInstance)
		{
			IHUDObject* pOld = (IHUDObject*)pOldInstance;
			IHUDObject* pNew = (IHUDObject*)pNewInstance;
			//pOld->PreDelete();
			m_objects[i] = pNew;
			//pNew->Init();
		}
	}
}

#if ENABLE_HUD_TESTS
TRequiredStates CHUDState::GetDepAncestralStates() const
{
	TRequiredStates ret_states = m_otherRequiredStates;

	TRequiredStates::const_iterator it_parentState = m_otherRequiredStates.begin();
	TRequiredStates::const_iterator end_parentState = m_otherRequiredStates.end();
	for(; it_parentState!=end_parentState; ++it_parentState)
	{
		IHUDState* pParentState = *it_parentState;
		TRequiredStates ancestorStates = pParentState->GetDepAncestralStates();

		TRequiredStates::iterator it_ancState = ancestorStates.begin();
		TRequiredStates::const_iterator end_ancState = ancestorStates.end();
		for( ; it_ancState!= end_ancState; ++it_ancState )
		{
			stl::push_back_unique( ret_states, *it_ancState );
		}
	}
	return ret_states;
};

bool CHUDState::IsObjectAnOverlay( const IHUDObject* pObject ) const
{
	THUDObjects::const_iterator it = m_overlayObjects.begin();
	THUDObjects::const_iterator end = m_overlayObjects.end();

	for( ; it!=end; ++it )
	{
		if( pObject == *it)
		{
			CryLog( "HUD: Object is overlay : '%s.%s'.", m_stateManager->FindStateName(this), m_objectManager->FindObjectName(pObject) );
			return true;
		}
	}
	return false;
}

bool CHUDState::IsObjectObjectOverlapAllowed( const IHUDObject* pObject, const IHUDObject* pObject2 ) const 
{
	THUDObjectsOkToOverlap::const_iterator ao1 = m_allowedOverlaps.find( pObject );

	if( ao1 != m_allowedOverlaps.end() )
	{
		const THUDObjects& o1 = ao1->second;
		THUDObjects::const_iterator it = o1.begin();
		THUDObjects::const_iterator end = o1.end();
		for( ; it!=end; ++it )
		{
			if( *it == pObject2 )
				return true;
		}
	}

	THUDObjectsOkToOverlap::const_iterator ao2 = m_allowedOverlaps.find( pObject2 );

	if( ao2 != m_allowedOverlaps.end() )
	{
		const THUDObjects& o2 = ao2->second;
		THUDObjects::const_iterator it = o2.begin();
		THUDObjects::const_iterator end = o2.end();
		for( ; it!=end; ++it )
		{
			if( *it == pObject )
				return true;
		}
	}

	return false;
}
#endif // ENABLE_HUD_TESTS

//////////////////////////////////////////////////////////////////////////