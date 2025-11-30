#include "StdAfx.h"

#include "HUDStateManager.h"

#include "HUD/IHUDState.h"
#include "HUD/HUDState.h"
#include "HUD/HUDState_NULL.h"
#include "HUD/HUDObjectManager.h"
#include "HUD/Objects/HUDObject.h"
#include "HUD/UI/UIElement.h" // TODO: Remove.
#include "HUD/HUDCVars.h"
#include "FrontEnd/FlashFrontEnd.h"

#include "Game.h"
#include "GameRules.h"

#include "Utility/CryWatch.h"
#include "Utility/DesignerWarning.h"
#include "Utility/StringUtils.h"

#include <GameXmlParamReader.h>

#if !defined(_RELEASE) && !defined(PROFILE) && defined(USER_frankh)
#define DO_STATE_MGR_DBG_CODE			1
#else
#define DO_STATE_MGR_DBG_CODE			0
#endif

#define HSM_INVALID_HUD_STATE_NAME "<INVALID>" // when the hud state name is this the HUD is unloaded

IHUDState* CHUDStateManager::s_pHUDStateNULL = new CHUDStateNull();

CHUDStateManager::CHUDStateManager( CHUDObjectManager* pObjectManager, CUIElementManager* pElementManager )
:  m_requestedStateName( HSM_INVALID_HUD_STATE_NAME )
 , m_objectManager( pObjectManager )
 , m_elementManager( pElementManager )
 , m_activeState( s_pHUDStateNULL )
#if ENABLE_HUD_EXTRA_DEBUG
 , m_debugState( s_pHUDStateNULL )
#endif // ENABLE_HUD_EXTRA_DEBUG
 , m_stateChangeRequested(false)
 , m_storedStateName("")
{
	memset(m_gameModeAddons, 0, sizeof(m_gameModeAddons));
	m_numGameModeAddons = 0;
}

CHUDStateManager::~CHUDStateManager()
{
	ClearStates();

#if ENABLE_HUD_EXTRA_DEBUG
	if( m_debugState != s_pHUDStateNULL )
	{
		SAFE_DELETE( m_debugState );
	}
#endif // ENABLE_HUD_EXTRA_DEBUG

	SAFE_DELETE(s_pHUDStateNULL);
}

void CHUDStateManager::ClearStates( void )
{
	CryLog("HUD: Unloading HUDStates");
	INDENT_LOG_DURING_SCOPE();

	TStates::iterator it = m_hudStates.begin();
	while( it != m_hudStates.end() )
	{
		IHUDState* pState = it->second;
		SAFE_DELETE(pState);
		++it;
	}

	m_hudStates.clear();
	m_activeState = s_pHUDStateNULL;
	m_requestedStateName = HSM_INVALID_HUD_STATE_NAME;
	m_storedStateName.clear();

	memset(m_gameModeAddons, 0, sizeof(m_gameModeAddons));
	m_numGameModeAddons = 0;
}

void CHUDStateManager::LoadStatesFromFileList( char* xml_path )
{
	XmlNodeRef xml = GetISystem()->LoadXmlFromFile(xml_path);
	if(!xml)
	{
		HUDWarning( "HUD: Failed to load States file list'%s'", xml_path );
		return;
	}

	CryLog("HUD: Loading HUDStates");
	INDENT_LOG_DURING_SCOPE();

	CGameXmlParamReader xmlReader(xml);

	const int numChildren = xmlReader.GetUnfilteredChildCount();

	for(int i = 0; i < numChildren; ++i)
	{
		const XmlNodeRef child = xmlReader.GetFilteredChildAt(i);
		// Only interested in 'File' tags
		if( (child != NULL) && (0 == stricmp("File", child->getTag() )) )
		{
			// Get the info about the file from the xml.
			LoadStates( child->getAttr("path") ); // Conditional loading for mp vs single player is handled by the GAME="MP" attribute and filtered by FilterXMLNode().
		}
	}
}

void CHUDStateManager::LoadStates( const char* filename )
{
	XmlNodeRef xml = GetISystem()->LoadXmlFromFile(filename);
	if(!xml)
	{
		HUDWarning( "HUD: Failed to load State xml file '%s'", filename );
		return;
	}

	CGameXmlParamReader xmlReader(xml);

	const int numChildren = xmlReader.GetUnfilteredChildCount();

	for(int i = 0; i < numChildren; ++i)
	{
		const XmlNodeRef child = xmlReader.GetFilteredChildAt(i);

		IF_UNLIKELY( child == NULL )
		{
			continue;
		}

		if (!stricmp(child->getTag(), "State"))
		{
			TStateName name = "";
			bool enabled = true;

			for(int attr = 0; attr < child->getNumAttributes(); ++attr)		
			{
				const char* key = NULL, *value = NULL;
				child->getAttributeByIndex(attr, &key, &value);
				if(key != NULL && value != NULL)
				{
					if(!stricmp(key, "name"))
					{
						name = value;
					}
					else if(!stricmp(key, "enabled"))
					{
						assert(0); // deprecated
						enabled = value && !stricmp(value, "1");
					}
					else
					{
#if ENABLE_HUD_EXTRA_DEBUG
						if(stricmp(key, "GAME")/*key!="GAME"*/)
						{
							HUDWarning( "HUD: Unknown Attribute '%s' in state '%s' (<- may be blank). Ignoring.", key, name.c_str() );
						}
#endif // ENABLE_HUD_EXTRA_DEBUG
					}
				}
			}

			if(name.empty())
			{
				HUDWarning( "HUD: The 'name' attribute wasn't found in a HUD State tag!" );
				continue;
			}

			std::pair<TStates::iterator, bool> result = m_hudStates.insert(TStates::value_type(name, new CHUDState()));

			if(result.second)
			{
				IHUDState* pState = result.first->second;
				pState->Initialize(child,m_objectManager,m_elementManager,this);
			}
			else
			{
				HUDWarning( "HUD: Ignoring duplicate state name '%s' in file '%s'", name.c_str(), filename );
			}
		}
		else if (!stricmp(child->getTag(), "StateGameModeAddon"))
		{
			CryFixedStringT<HUD_STATEMGR_GAMEMODEADDONS_TYPENAME_LEN>  typeName = "";

			for (int attr = 0; attr < child->getNumAttributes(); ++attr)		
			{
				const char* key = NULL, *value = NULL;
				child->getAttributeByIndex(attr, &key, &value);
				if(key != NULL && value != NULL)
				{
					if(!stricmp(key, "type"))
					{
						typeName = value;
					}
				}
			}

			if (typeName.empty())
				continue;

			// [tlh] TODO debug code to check for duplicates

			if (m_numGameModeAddons < HUD_STATEMGR_GAMEMODEADDONS_LEN)
			{
				SHUDStateGameModeAddon*  a = &m_gameModeAddons[m_numGameModeAddons];
				m_numGameModeAddons++;
				a->Init(child, m_objectManager, m_elementManager, this);
			}
			else HUDWarning( "HUD: Whilst loading states, no more space in game mode addons array for new addons.");
		}
	}
}

void CHUDStateManager::DeactivateAllStates( void )
{
	TStates::iterator it  = m_hudStates.begin();
	TStates::iterator end = m_hudStates.end();
	for(;it!=end;++it)
	{
		IHUDState* hudState = (it->second);
		hudState->SetActive( false, false );
	}
	m_activeState->Advance(0.0f,g_pGame->GetHUD()->GetObjectManager());
}

IHUDState* CHUDStateManager::FindStateByName( const char* name )
{
	return FindStateByName( TStateName(name) );
}

IHUDState* CHUDStateManager::FindStateByName( const TStateName& statename )
{
	TStates::iterator it = m_hudStates.begin();

#if DO_STATE_MGR_DBG_CODE
	CryFixedStringT<128> listOfStates = "Valid HUD State are :";
#endif

	for(; it!=m_hudStates.end(); ++it )
	{
		if( it->first == statename )
		{
			return it->second;
		}

#if DO_STATE_MGR_DBG_CODE
		listOfStates.append("\n\t");
		listOfStates.append(it->first);
#endif
	}

	if( !gEnv->IsEditor() )
	{
		HUDWarning( "HUD: Invalid HUD state '%s' requested", statename.c_str() );
	}

#if DO_STATE_MGR_DBG_CODE
	CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "(%s)", listOfStates.c_str());
#endif

	return s_pHUDStateNULL;
}

const char* CHUDStateManager::FindStateName( const IHUDState* pState ) const
{
	if( pState == s_pHUDStateNULL)
	{
		return "<NULLHUDSTATE>";
	}

#if ENABLE_HUD_EXTRA_DEBUG
	if(pState==m_debugState)
	{
		return "<DEBUGHUDSTATE>";
	}
#endif // ENABLE_HUD_EXTRA_DEBUG

	TStates::const_iterator it = m_hudStates.begin();
	TStates::const_iterator end = m_hudStates.end();
	for(; it!=end; ++it )
	{
		if( it->second == pState )
		{
			return it->first.c_str();
		}
	}

	HUDWarning( "HUD: State not found in map!");
	return "";
}

SHUDStateGameModeAddon* CHUDStateManager::FindGameModeAddonByTypeName(const char* typeName)
{
	SHUDStateGameModeAddon*  a = NULL;
	CRY_ASSERT(m_numGameModeAddons <= HUD_STATEMGR_GAMEMODEADDONS_LEN);
	for (int i=0; i<m_numGameModeAddons; i++)
	{
		if (!stricmp(typeName, m_gameModeAddons[i].GetTypeName()))
		{
			a = &m_gameModeAddons[i];
			break;
		}
	}
	return a;
}

void CHUDStateManager::InstanceReplaced(void* pOldInstance, void* pNewInstance)
{
	SHUDStateGameModeAddon*  a = NULL;
	CRY_ASSERT(m_numGameModeAddons <= HUD_STATEMGR_GAMEMODEADDONS_LEN);
	for (int i=0; i<m_numGameModeAddons; i++)
	{
		 m_gameModeAddons[i].InstanceReplaced(pOldInstance, pNewInstance);
	}
}

//------------------------------------------------------------------------------------------------------

void CHUDStateManager::ActivateState( const char* name )
{
	ActivateState( TStateName(name) );
}

void CHUDStateManager::ActivateState( const TStateName& name )
{  
#if DO_STATE_MGR_DBG_CODE
	CryLog( "HUD: HUD State change requested to '%s' (from '%s')", name.c_str(), FindStateName(m_activeState) );
#endif
	if (!gEnv->bMultiplayer)
	{
#if !defined(_RELEASE)
		CHUDCVars* pHUDCVars = g_pGame->GetHUD()->GetCVars();
		if(pHUDCVars)
		{
			if(pHUDCVars->hud_debugNoHUDCalls!=0 && name.compare("no_hud")==0)
			{
				gEnv->pSystem->debug_LogCallStack();
			}
		}
#endif //!defined(_RELEASE)
		// Check if we need to store the state the hud was before going into a new state
		// Used for instance for the menu, when going in the menu, you would like to be in the same state when you get out
		// of it again
		if (ShouldStorePreviousState(name) && !g_pGame->GetFlashFrontEnd()->IsLoading())
		{
			m_storedStateName = m_requestedStateName;
			m_requestedStateName = name;
		}
		else
		{
			// see if there is an actual stored state, and prefer this over the one we are going back to.
			if (m_storedStateName.length() > 0 && name.compare("menu") && name.compare("infiction_menu"))
			{
				m_requestedStateName = m_storedStateName;
				m_storedStateName.clear();
			}
			else
			{
				m_requestedStateName = name;
			}
		}

	}
	else
	{
		m_requestedStateName = name;
	}
	m_stateChangeRequested = true;
}

bool CHUDStateManager::ShouldStorePreviousState(const TStateName& gotoStateName)const
{
	if(!m_requestedStateName.compareNoCase("<INVALID>") || !m_requestedStateName.compareNoCase("menu") || !m_requestedStateName.compareNoCase("infiction_menu"))
	{
		return false;
	}
	if (g_pGame->GetFlashFrontEnd()->IsCustomizing())
	{
		return true;
	}
	//Add additional states here in case you want to add states that remember their previous state
	if (!gotoStateName.compare("menu") && m_storedStateName.empty())
	{
		return true;
	}
	return false;
}

void CHUDStateManager::ProcessDefferedStateChange()
{
	if(!m_stateChangeRequested)
		return; // most likely branch.

	m_stateChangeRequested = false;

	// Remove any render delays caused by the PostEffect's cache delay.
	gEnv->p3DEngine->SetPostEffectParam( "HUD3D_OverrideCacheDelay", 1.0f );

#if DO_STATE_MGR_DBG_CODE
	CryLog( "HUD: Changing HUD State to '%s' (from '%s')", m_requestedStateName.c_str(), FindStateName(m_activeState) );
#endif

#if ENABLE_HUD_EXTRA_DEBUG
	if( (m_debugState!=s_pHUDStateNULL) && (m_activeState==m_debugState) )
	{
		CryLogAlways( "HUD: Can't activate HUDState '%s' whilst the debug state is active! ", m_requestedStateName.c_str() );
	}
#endif // ENABLE_HUD_EXTRA_DEBUG

	HUD_STATOSCOPE("Changing HUD State to '%s' (from '%s')", m_requestedStateName.c_str(), FindStateName(m_activeState));

	if(IHUDState* pState = FindStateByName(m_requestedStateName.c_str()) )
	{
		if( pState != m_activeState )
		{
			CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_OnStartActivateNewState));

			DeactivateAllStates( ); // Turn everything currently on, off.
			pState->SetActive(true, true);
			m_activeState = pState;
			
			CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_OnEndActivateNewState));
		}
	}
}

void SHUDModeAddonSet::Init(const XmlNodeRef node, CHUDObjectManager* pObjectManager, CUIElementManager* pElementManager, CHUDStateManager* pStateManager)
{
	memset(m_objs, 0, sizeof(m_objs));
	m_numObjs = 0;

	CGameXmlParamReader nodeReader(node);

	const int  numChildren = nodeReader.GetUnfilteredChildCount();

	for (int i=0; i<numChildren; i++)
	{
		const XmlNodeRef  child = nodeReader.GetFilteredChildAt(i);

		IF_UNLIKELY( child == NULL )
		{
			continue;
		}

		if( g_pGameCVars->g_modevarivar_proHud )
		{
			// TODO: Move this out of this if when more gamemode specific hud variants are supported
			EHUDStateHiddenForGameVariantsFlags gameModeFlags = pStateManager->GetGameVariantsHiddenForBitSet( child->getAttr("hiddenmodes") );

			if(gameModeFlags&eHSVM_Pro)
			{
				continue; // don't show in this state
			}
		}

		if (!stricmp(child->getTag(), "HUDObjectRef"))
		{	
			if (const char* objName = child->getAttr("name"))
			{
				if (IHUDObject* pObject = pObjectManager->FindObjectByName(objName))
				{
					if (m_numObjs < HUD_STATEMGR_MODEADDONSET_OBJS_LEN)
					{
						m_objs[m_numObjs] = pObject;
						m_numObjs++;
					}
					else HUDWarning( "HUD: Whilst initializing ModeAddonSet, no more space in objects array for object reference '%s'.", objName );
				}
				else HUDWarning( "HUD: Whilst initializing ModeAddonSet could not find object reference '%s'.", objName );
			}
			else HUDWarning( "HUD: No \"name\" attribute found in HUDObjectRef child node." );
		}
		else HUDWarning( "HUD: Wasn't expecting a child node called '%s'!", child->getTag() );
	}
}

void SHUDModeAddonSet::Update(float ftime)
{
	for (int i=0; i<m_numObjs; i++)
	{
		CRY_ASSERT(m_objs[i]);
		SOFTCODE_RETRY(m_objs[i], m_objs[i]->Update(ftime));
	}
}

void SHUDModeAddonSet::Draw()
{
	for (int i=0; i<m_numObjs; i++)
	{
		CRY_ASSERT(m_objs[i]);
		SOFTCODE_RETRY(m_objs[i], m_objs[i]->Draw());
	}
}

void SHUDModeAddonSet::ManagerAdvanceAndRender(const float dftime, CHUDObjectManager* pObjectManager)
{
	assert(m_numObjs<=HUD_STATEMGR_MODEADDONSET_OBJS_LEN);
	for (int i=0; i<m_numObjs; i++)
	{
		IHUDObject* pObject = m_objs[i];
		CRY_ASSERT(pObject);
		HUD_PIXMARKER("HUDObjectAddonAdvance_%s", pObjectManager->FindObjectName(pObject));
		SOFTCODE_RETRY(pObject, pObject->ManagerAdvanceAndRender(dftime, pObjectManager));
	}
}

void SHUDModeAddonSet::SetVisible(const bool show)
{
	for (int i=0; i<m_numObjs; i++)
	{
		CRY_ASSERT(m_objs[i]);
		SOFTCODE_RETRY(m_objs[i], m_objs[i]->SetVisible(show));
	}
}

#if ENABLE_HUD_EXTRA_DEBUG
void SHUDModeAddonSet::DebugDraw()
{
	CryWatch("$6SHUDModeAddonSet%o : %d Objects ", m_numObjs );
	for (int i=0; i<m_numObjs; i++)
	{
		IHUDObject* pObject = m_objs[i];
		CRY_ASSERT(pObject);
		SOFTCODE_RETRY(pObject, pObject->DebugDraw());
	}
}
#endif //ENABLE_HUD_EXTRA_DEBUG


void SHUDModeAddonSet::InstanceReplaced(void* pOldInstance, void* pNewInstance)
{
	for(size_t i=0; i<HUD_STATEMGR_MODEADDONSET_OBJS_LEN; ++i)
	{
		if(m_objs[i] == pOldInstance)
		{
			m_objs[i] = (IHUDObject*)pNewInstance;
		}
	}
}


//------------------------------------------------------------------------------------------------------

void SHUDStateGameModeAddon::Init(const XmlNodeRef node, CHUDObjectManager* pObjectManager, CUIElementManager* pElementManager, CHUDStateManager* pStateManager)
{
	memset(m_modeSets, 0, sizeof(m_modeSets));
	memset(m_typeName, 0, sizeof(m_typeName));

	if (const char* typeName = node->getAttr("type"))
	{
		strncpy(m_typeName, typeName, sizeof(m_typeName));
		CRY_ASSERT(m_typeName[sizeof(m_typeName)-1] == '\0');
		m_typeName[sizeof(m_typeName)-1] = '\0';
	}
	else HUDWarning( "HUD: No \"type\" attribute found for this StateGameModeAddon.");

	CGameXmlParamReader nodeReader(node);

	const int  numChildren = nodeReader.GetUnfilteredChildCount();

	for (int i=0; i<numChildren; i++)
	{
		const XmlNodeRef  child = nodeReader.GetFilteredChildAt(i);

		IF_UNLIKELY( child == NULL )
		{
			continue;
		}

		if (!stricmp(child->getTag(), "Mode"))
		{
			if (const char* modeName=child->getAttr("name"))
			{
				union {EGameMode eGM; int i;} modeidx; modeidx.eGM = eGM_INVALID_GAMEMODE;
				const bool modeOk = AutoEnum_GetEnumValFromString(modeName, CGameRules::S_GetGameModeNamesArray(), eGM_NUM_GAMEMODES, &modeidx.i);

				CGameRules *pGameRules=g_pGame->GetGameRules();
				const EGameMode curGameMode = pGameRules ? pGameRules->GetGameMode() : eGM_INVALID_GAMEMODE;
				const bool modeValid = (modeidx.eGM >= 0) && (modeidx.eGM < eGM_NUM_GAMEMODES);
				if(modeOk && modeValid)
				{
					if(modeidx.eGM != eGM_INVALID_GAMEMODE && curGameMode==modeidx.eGM) // don't init if not in the stated game mode.
					{
						m_modeSets[modeidx.i].Init(child, pObjectManager, pElementManager, pStateManager);
					}
				}
				else HUDWarning( "HUD: Whilst initializing SHUDStateGameModeAddon type '%s', mode name '%s' did not translate into a valid array idx.", m_typeName, modeName );
			}
			else HUDWarning( "HUD: Whilst initializing SHUDStateGameModeAddon type '%s', no \"name\" attribute found for this ModeAddonSet.", m_typeName );
		}
	}
}

void SHUDStateGameModeAddon::Update(const EGameMode gameModeIdx, float ftime)
{
	if ((gameModeIdx >= 0) && (gameModeIdx < eGM_NUM_GAMEMODES))
	{
		m_modeSets[gameModeIdx].Update(ftime);
	}
	else 
	{
		HUDWarning( "HUD: Current game mode (%d) is not a valid modeSets array idx. (Update)", gameModeIdx );
	}
}

void SHUDStateGameModeAddon::Draw(const EGameMode gameModeIdx)
{
	if ((gameModeIdx >= 0) && (gameModeIdx < eGM_NUM_GAMEMODES))
	{
		m_modeSets[gameModeIdx].Draw();
	}
	else 
	{
		HUDWarning( "HUD: Current game mode (%d) is not a valid modeSets array idx. (Draw)", gameModeIdx );
	}
}

void SHUDStateGameModeAddon::ManagerAdvanceAndRender(const EGameMode gameModeIdx, const float dftime, CHUDObjectManager* pObjectManager)
{
	if ((gameModeIdx >= 0) && (gameModeIdx < eGM_NUM_GAMEMODES))
	{
		m_modeSets[gameModeIdx].ManagerAdvanceAndRender(dftime,pObjectManager);
	}
	else 
	{
		HUDWarning("HUD: Current game mode (%d) is not a valid modeSets array idx. (Draw)", gameModeIdx);
	}
}

#if ENABLE_HUD_EXTRA_DEBUG
void SHUDStateGameModeAddon::DebugDraw(const EGameMode gameModeIdx)
{
	if ((gameModeIdx >= 0) && (gameModeIdx < eGM_NUM_GAMEMODES))
	{
		m_modeSets[gameModeIdx].DebugDraw();
	}
	else 
	{
		HUDWarning( "HUD: Current game mode (%d) is not a valid modeSets array idx. (Draw)", gameModeIdx );
	}	
}
#endif //ENABLE_HUD_EXTRA_DEBUG

void SHUDStateGameModeAddon::StateActivated(const EGameMode gameModeIdx, const bool active)
{
	if ((gameModeIdx >= 0) && (gameModeIdx < eGM_NUM_GAMEMODES))
	{
		m_modeSets[gameModeIdx].SetVisible(active);
	}
	else 
	{
		HUDWarning( "HUD: Current game mode (%d) is not a valid modeSets array idx. (StateActivated - SetVisible)", gameModeIdx );
	}
}


void SHUDStateGameModeAddon::InstanceReplaced(void* pOldInstance, void* pNewInstance)
{
	for(int i=0; i<eGM_NUM_GAMEMODES; ++i)
	{
		m_modeSets[i].InstanceReplaced(pOldInstance, pNewInstance);
	}
}


EHUDStateHiddenForGameVariantsFlags CHUDStateManager::GetHiddenGameVariantsIdFromString( const char* name )
{
	if( !stricmp(name, "Standard") )
	{
		return eHSVM_Standard;
	}
	else if( !stricmp(name, "Pro") )
	{
		return eHSVM_Pro;
	}
	else if( !stricmp(name, "Vanilla") )
	{
		return eHSVM_Vanilla;
	}

	DesignerWarning( 0, "HUD: Unknown game mode flag '%s'!", name );

	return eHSVM_None;
}

EHUDStateHiddenForGameVariantsFlags CHUDStateManager::GetGameVariantsHiddenForBitSet( const char* csvModes )
{
	uint32 ret = eHSVM_None;
	if( csvModes && csvModes[0] )
	{
		char localCsvVariants[128];
		cry_strncpy( localCsvVariants, csvModes, 128 );

		char* start = localCsvVariants;
		char* commaloc = strstr( start, "," );
		do
		{
			if( commaloc )
			{
				assert( *commaloc==',' );
				*commaloc = '\0';
			}

			ret |= GetHiddenGameVariantsIdFromString( start );

			start = commaloc ? commaloc+1 : NULL;
			if( start )
			{
				commaloc = strstr( start, "," );
			}
		}
		while( start );
	}
	return (EHUDStateHiddenForGameVariantsFlags)ret;
}

#if ENABLE_HUD_EXTRA_DEBUG
void CHUDStateManager::PrintStateInfo( void ) const 
{
	TStates::const_iterator it = m_hudStates.begin();
	TStates::const_iterator end = m_hudStates.end();
	for(; it!=end; ++it)
	{
		const string& stateName = it->first;
		IHUDState* pState = it->second;
		CryWatch( "%s : %s", stateName.c_str(), pState->IsActive() ? "Active" : "Inactive" );		
		PrintStateObjectInfo(pState);
	}
}
#endif // ENABLE_HUD_EXTRA_DEBUG

#if ENABLE_HUD_EXTRA_DEBUG
void CHUDStateManager::PrintStateObjectInfo( const IHUDState* pState ) const
{
	if( pState == s_pHUDStateNULL )
	{
		CryWatch( "TRYING TO SHOW INFO FOR NULLSTATE!" );
		return;
	}
	
	const THUDObjects* pObjects = pState->GetObjects();
	THUDObjects::const_iterator objects_it = pObjects->begin();
	THUDObjects::const_iterator objects_end = pObjects->end();
	CryWatch( "%s :", FindStateName(pState) );
	for(; objects_it!=objects_end; ++objects_it)
	{
		const IHUDObject* pObject = *objects_it;
		const char* objName = m_objectManager->FindObjectName( pObject );
		CryWatch( "\t %s (HUDOBJ)", objName );
	}

	const TUIElements* pElements = pState->GetElements();
	TUIElements::const_iterator elements_it = pElements->begin();
	TUIElements::const_iterator elements_end = pElements->end();
	for(; elements_it!=elements_end; ++elements_it)
	{
		const IHUDUIElement* pUIElement = *elements_it;
		CryWatch( "\t %s (UI)", pUIElement->GetName() );
	}

	CryWatch( "State Refs :" );
	const TRequiredStates* pDepStates = pState->GetDepStates();
	TRequiredStates::const_iterator it_state = pDepStates->begin();
	TRequiredStates::const_iterator end_state = pDepStates->end();
	for(; it_state!=end_state; ++it_state)
	{
		CryWatch( "SUBSTATE: %s", FindStateName(*it_state) );
		PrintStateObjectInfo( *it_state );
	}
}
#endif // ENABLE_HUD_EXTRA_DEBUG

#if ENABLE_HUD_EXTRA_DEBUG
void CHUDStateManager::SetStateWithSingleObject( const char* objectName )
{
	if(m_debugState!=s_pHUDStateNULL)
	{
		if(m_activeState==m_debugState)
		{
			m_activeState=s_pHUDStateNULL;
		}
		SAFE_DELETE(m_debugState);
	}
	m_debugState=s_pHUDStateNULL;

	CHUD* pHud = g_pGame->GetHUD();
	if(pHud)
	{
		CHUDObjectManager* pObjectMan = pHud->GetObjectManager();
		if(pObjectMan)
		{
			IHUDObject* pObject = pObjectMan->FindObjectByName(objectName);
			
			if(pObject)
			{
				ActivateState("no_hud");

				CHUDState* pDummyState = new CHUDState();
				pDummyState->InitializeWithSingleObject(pObject);
				m_debugState = pDummyState;

				CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_OnStartActivateNewState));
				DeactivateAllStates( ); // Turn everything currently on, off.
				pDummyState->SetActive(true, true);
				m_activeState = m_debugState;
				CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_OnEndActivateNewState));

				CryLogAlways( "HUD: Successful : Set debug state with object '%s' ", objectName );
				return;
			}
		}
	}

	HUDWarning( "HUD: Failed to set debug state with object '%s'", objectName );
}

void CHUDStateManager::ClearDebugState()
{
	if(m_debugState!=s_pHUDStateNULL)
	{
		if(m_activeState==m_debugState)
		{
			m_activeState=s_pHUDStateNULL;
		}
		SAFE_DELETE(m_debugState);
	}
	m_debugState=s_pHUDStateNULL;

	CHUD* pHud = g_pGame->GetHUD();
	if(pHud)
	{
		pHud->ActivateDefaultState();
	}
}
#endif // ENABLE_HUD_EXTRA_DEBUG
