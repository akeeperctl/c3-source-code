#include "StdAfx.h"
#include "HUD.h"

#include "HUD/HUDDefines.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDAsset.h"
#include "HUD/HUDAsset_NULL.h"
#include "HUD/HUDEventDispatcher.h"
#include "HUD/HUDEventTranslator.h"
#include "HUD/HUDObjectManager.h"
#include "HUD/IHUDState.h"
#include "HUD/HUDSubtitles.h"
#include "HUD/HUDTacticalInformations.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDStateManager.h"
#include "HUD/UIElementManager.h"
#include "HUD/ScreenLayoutManager.h"
#include "HUD/ScreenLayoutUtils.h"
#include "HUD/HUDNULLFlashVariableObject.h"
#include "HUD/HUDEventWrapper.h"
#include "HUD/HUDSilhouettes.h"
#include "Objects/HUD_CinematicScanning.h"
#include "Nodes/HUDNodes.h"
#include "Graphics/2DRenderUtils.h"
#include "FrontEnd/WarningsManager.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/Multiplayer/UIScoreboard.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"
#include "HUDMissionObjectiveSystem.h"
#include "Network/Lobby/GameLobby.h"
#include "Network/Lobby/GameAchievements.h"

#include "Game.h"
#include "GameRules.h"
#include "IRenderer.h"
#include "GameActions.h"
#include "RecordingSystem.h"
#include <ITweakMenuController.h>

#include "GameRulesModules/GameRulesModulesManager.h"
#include "GameRulesModules/IGameRulesSpectatorModule.h"
#include "GameRulesModules/IGameRulesStateModule.h"
#include "GameRulesModules/GameRulesMPSpawning.h"
#include "GameRulesModules/IGameRulesRoundsModule.h"

#include "ILocalizationManager.h"
#include "Utility/StringUtils.h"
#include "Utility/CryWatch.h"
#include "Utility/DesignerWarning.h"

#include "Effects/GameEffects/NanoGlassGameEffect.h"
#include "HackingManager.h"
#include "HUD/IHUDObject.h"
#include "HUDAsset_CGF.h"
#include "Effects/GameEffects/AlienHudGameEffect.h"

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

IHUDAsset * CHUD::s_pHUDAssetNULL = NULL;

// ---------------------------------

CHUD::CHUD() :
m_pEventTranslator(NULL),
m_p2DRenderUtils(NULL),
m_pSilhouettes(NULL),
m_pHUDFader(NULL),
m_elementsDrawn(0),
m_lastElementsDrawn(0),
m_isLoaded(false),
m_isCutScenePlaying(false),
m_isCutSceneSkippable(true),
m_isCustomHUDHide(false),
m_isCantJoinDisplaying(false),
m_isCinematicScanningPlaying(false),
m_bHUD2DDynamicallyUnloaded(false),
m_bHUD3DDynamicallyUnloaded(false)
{
	MEMSTAT_CONTEXT(EMemStatContextTypes::MSC_Other, 0, "HUD initialisation");

	SHUDEvent::InitDataStack();

	// CVARS
	m_pHUDCVars = new CHUDCVars();

	m_canvasSize = Vec2i( gEnv->pRenderer->GetWidth(), gEnv->pRenderer->GetHeight() );
	gEnv->pRenderer->EF_Query(EFQ_OverscanBorders, m_overscanBorders);

	m_sizeObjects.clear();

	m_pTacticalInformations = new CHUDTacticalInformations();
	
	m_pSubtitles = new CHUDSubtitles();

	m_pEventTranslator = new CHUDEventTranslator();
	m_layoutManager = new ScreenLayoutManager();
	m_p2DRenderUtils = new C2DRenderUtils(m_layoutManager);
	m_p2DRenderUtils->SetFont(gEnv->pCryFont->GetFont("default"));
	m_safeAreas = new SafeAreaRenderer(m_p2DRenderUtils, m_layoutManager);
	m_pSilhouettes = new CHUDSilhouettes();
	m_pHUDFader = new CHUDFaderObject();
	s_pHUDAssetNULL = new CHUDAssetNull();

	m_objectManager = new CHUDObjectManager();
	m_elementManager = new CUIElementManager();
	m_stateManager = new CHUDStateManager(m_objectManager,m_elementManager);

	m_pTweakMenuController = gEnv->pGame->GetIGameFramework()->CreateITweakMenuController();

	m_pAlienHudGameEffect = new CAlienHudGameEffect();
	m_pAlienHudGameEffectParams = new SAlienHudGameEffectParams();
	CHUDEventDispatcher::CheckRegisteredEvents( ); // sanity check.
#if !defined(_RELEASE)
	CHUD_CinematicScanning::RegisterReloadCmd();
#endif
}

CHUD::~CHUD()
{
	SAFE_DELETE(m_pTweakMenuController);

	// CVARS
	SAFE_DELETE(m_pHUDCVars);

	Unload();
	
	SAFE_DELETE(m_pAlienHudGameEffectParams);
	SAFE_DELETE(m_pAlienHudGameEffect);
	SAFE_DELETE(m_safeAreas);
	SAFE_DELETE( m_layoutManager );
	SAFE_DELETE(m_p2DRenderUtils);
	SAFE_DELETE(m_pSilhouettes);
	SAFE_DELETE(m_pHUDFader);

	SAFE_DELETE( m_objectManager );
	SAFE_DELETE( m_elementManager );
	SAFE_DELETE( m_stateManager );

	SAFE_DELETE(m_pEventTranslator);

	SAFE_DELETE(m_pSubtitles);

	SAFE_DELETE(m_pTacticalInformations);

	SAFE_DELETE(s_pHUDAssetNULL); 
	SHUDEvent::ClearDataStack();
}

void CHUD::AddLeftHudPlaneToAlienHudGameEffect(CHUDAsset_CgfFlash* pAsset)
{ 
	m_pAlienHudGameEffectParams->m_leftHudPlanes.push_back(pAsset); 
}

void CHUD::AddRightHudPlaneToAlienHudGameEffect(CHUDAsset_CgfFlash* pAsset)
{ 
	m_pAlienHudGameEffectParams->m_rightHudPlanes.push_back(pAsset); 
}

void CHUD::RegisterElementsDrawn( TBitfield drawnElements )
{
	m_elementsDrawn |= drawnElements;
}

void CHUD::Reload( const bool bFromSerialize )
{
	CHUDCVars* pCVars = g_pGame->GetHUD()->GetCVars();
	CRY_ASSERT(pCVars);

	if (!bFromSerialize || pCVars->hud_dontdestroyonrespawn != 1)
	{
		Unload( false );
		Load();
		SHUDEvent event;
		event.eventType = eHUDEvent_OnHUDReload;
		event.AddData( SHUDEventData( bFromSerialize ) );
		event.AddData( SHUDEventData( false ) );
		CHUDEventDispatcher::CallEvent( event );
	}
	else
	{
		SetCustomHudHide(false, false); // No need to update here, just mark as not hidden
		ResetCutSceneStatus();

		// HUD is nolonger destroyed when loading, and all entities are unhidden by load processes
		// Need to force all the entities to invisible again (Need to force since the cgf hud objects themselves can be invisible but entities visible due to unhiding)
		m_objectManager->ForceObjectsVisible(false);

		ActivateStateImmediate("no_hud"); // Need immediate state change otherwise it will stay in current state as it switches again before onpostupdate

		CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_OnHUDLoadDone));

		SHUDEvent event;
		event.eventType = eHUDEvent_OnHUDReload;
		event.AddData( SHUDEventData( bFromSerialize ) );
		event.AddData( SHUDEventData( false ) );
		CHUDEventDispatcher::CallEvent( event );
	}
}

void CHUD::Load()
{
	MEMSTAT_CONTEXT(EMemStatContextTypes::MSC_Other, 0, "HUD initialisation");
	HUD_STATOSCOPE( "Load" );

	if(!gEnv->IsEditor())
	{
		CHUDEventDispatcher::CheckEventListenersClear();
	}
	
	if( CGameAchievements* pGameAchivements = g_pGame->GetGameAchievements() )
	{
		pGameAchivements->AddHUDEventListeners();
	}

	if( CFlashFrontEnd *flashMenu = g_pGame->GetFlashMenu() )
	{
		if(CMPMenuHub *mpMenuHub = flashMenu->GetMPMenu())
		{
			mpMenuHub->RegisterForHUDEvents();
		}
	}

	if( gEnv->IsDedicated() || m_pHUDCVars->hud_skipLoadingAssets )
	{
		CryLog("HUD: Not loading HUD because %s %s %s", (gEnv->IsDedicated()?"is dedicated":""), ( (gEnv->IsDedicated()&&m_pHUDCVars->hud_skipLoadingAssets)?" and ":""), ((m_pHUDCVars->hud_skipLoadingAssets) ? "hud_skipLoadingAssets is on":""));
		return;
	}

	CryLog("HUD: Loading HUD");
	INDENT_LOG_DURING_SCOPE();

	HUDDefines::Init();

	/*if(gEnv->pAudioSystem)
	{
		gEnv->pAudioSystem->AddEventListener(this, true);
	}*/

	assert( g_pGame );
	if (g_pGame)
	{
		g_pGame->GetIGameFramework()->RegisterListener(this,"HUD", FRAMEWORKLISTENERPRIORITY_GAME);
		g_pGame->GetIGameFramework()->GetIViewSystem()->AddListener(this);
	}

	m_pEventTranslator->Init();

	assert(m_objectManager);
	assert(m_stateManager);

	// UI Elements & HUDObjects need to be loaded before HUDStates
	m_elementManager->Load(); 

	CHUDEventDispatcher::SetSafety(false); // HUD Event Sending is now unsafe and should not be done!
	m_objectManager->LoadObjectsFromFileList( "Scripts/HUD/HUDObjectFileList.xml" );

	m_stateManager->LoadStatesFromFileList( "Scripts/HUD/HUDStateFileList.xml" );

	// Object need to be Init'd after their dynamically loaded MCs are loaded - as late as possible
	// This may need to move.
	m_objectManager->InitObjects();
	CHUDEventDispatcher::SetSafety(true); // All HUD Elements are now constructed and initialised and HUD Event Sending is safe!

	m_pSilhouettes->Fill();
	m_pHUDFader->Register();

	// Force asset updates, don't rely on detection of resolution change.
	m_canvasSize.set( gEnv->pRenderer->GetWidth(), gEnv->pRenderer->GetHeight() );
	m_layoutManager->UpdateHUDCanvasSize();

	CHackingManager* pHackingManager = g_pGame->GetHackingManager();
	if (pHackingManager)
	{
		pHackingManager->Init();
	}

	if(CGameRules* pGameRules = g_pGame->GetGameRules())
	{
		// Set the game mode type.
		SHUDEvent gameModeSetEvent;
		gameModeSetEvent.eventType = eHUDEvent_OnGamemodeChange;
		string gameModename = pGameRules->GetEntity()->GetClass()->GetName();
		gameModeSetEvent.eventPtrData = &gameModename;
		CHUDEventDispatcher::CallEvent( gameModeSetEvent );
	}

	m_isLoaded = true;

	// Init alien hud game effect
	InitializeAlienHudEffect();

		// 3 monitor center hack
	IConsole* pConsole = gEnv->pConsole;
	ICVar* r_3MonHack = pConsole->GetCVar("r_3MonHack");
	if (r_3MonHack && r_3MonHack->GetIVal() == 1)
	{
		CAlienHudGameEffect::THUDPlaneAssets::iterator leftPlaneIter = m_pAlienHudGameEffectParams->m_leftHudPlanes.begin();
		const CAlienHudGameEffect::THUDPlaneAssets::const_iterator leftPlaneIterEnd = m_pAlienHudGameEffectParams->m_leftHudPlanes.end();
		for (; leftPlaneIter != leftPlaneIterEnd; ++leftPlaneIter)
		{
			CHUDAsset_CgfFlash* pPlane = *leftPlaneIter;
			CRY_ASSERT(pPlane != NULL);
			pPlane->SetPosScaleRightOffset(pConsole->GetCVar("r_3MonHackLeftCGFOffsetX")->GetFVal());
		}

		CAlienHudGameEffect::THUDPlaneAssets::iterator rightPlaneIter = m_pAlienHudGameEffectParams->m_rightHudPlanes.begin();
		const CAlienHudGameEffect::THUDPlaneAssets::const_iterator rightPlaneIterEnd = m_pAlienHudGameEffectParams->m_rightHudPlanes.end();
		for (; rightPlaneIter != rightPlaneIterEnd; ++rightPlaneIter)
		{
			CHUDAsset_CgfFlash* pPlane = *rightPlaneIter;
			CRY_ASSERT(pPlane != NULL);
			pPlane->SetPosScaleRightOffset(pConsole->GetCVar("r_3MonHackRightCGFOffsetX")->GetFVal());
		}
	}
	else
	{
		CAlienHudGameEffect::THUDPlaneAssets::iterator leftPlaneIter = m_pAlienHudGameEffectParams->m_leftHudPlanes.begin();
		const CAlienHudGameEffect::THUDPlaneAssets::const_iterator leftPlaneIterEnd = m_pAlienHudGameEffectParams->m_leftHudPlanes.end();
		for (; leftPlaneIter != leftPlaneIterEnd; ++leftPlaneIter)
		{
			CHUDAsset_CgfFlash* pPlane = *leftPlaneIter;
			CRY_ASSERT(pPlane != NULL);
			pPlane->SetPosScaleRightOffset(0.0f);
		}

		CAlienHudGameEffect::THUDPlaneAssets::iterator rightPlaneIter = m_pAlienHudGameEffectParams->m_rightHudPlanes.begin();
		const CAlienHudGameEffect::THUDPlaneAssets::const_iterator rightPlaneIterEnd = m_pAlienHudGameEffectParams->m_rightHudPlanes.end();
		for (; rightPlaneIter != rightPlaneIterEnd; ++rightPlaneIter)
		{
			CHUDAsset_CgfFlash* pPlane = *rightPlaneIter;
			CRY_ASSERT(pPlane != NULL);
			pPlane->SetPosScaleRightOffset(0.0f);
		}
	}
	// 3 monitor center hack

	ActivateState("no_hud");
	
	CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_OnHUDLoadDone));

	CryLog("HUD: Loading Done.");
}

void CHUD::Unload( const bool bFromSerialize )
{
	CryLog("HUD: Unloading HUD.");
	HUD_STATOSCOPE( "Unload" );
	INDENT_LOG_DURING_SCOPE();
	SetCustomHudHide(false, false); // No need to update here, just mark mark as not hidden

	// Need to clear the alien hud game effect params since hud planes will be readded on hud object creation
	CRY_ASSERT(m_pAlienHudGameEffectParams != NULL);
	stl::free_container(m_pAlienHudGameEffectParams->m_leftHudPlanes);
	stl::free_container(m_pAlienHudGameEffectParams->m_rightHudPlanes);
	m_pAlienHudGameEffect->Release();

	SHUDEvent event;
	event.eventType = eHUDEvent_OnHUDUnload;
	event.AddData( SHUDEventData( bFromSerialize ) );
	CHUDEventDispatcher::CallEvent( event );

	CHackingManager* pHackingManager = g_pGame->GetHackingManager();
	if (pHackingManager)
	{
		pHackingManager->Deinit();
	}

	m_pHUDFader->UnRegister();

	if( CGameAchievements* pGameAchivements = g_pGame->GetGameAchievements() )
	{
		pGameAchivements->RemoveHUDEventListeners();
	}

	if( CFlashFrontEnd *flashMenu = g_pGame->GetFlashMenu() )
	{
		if(CMPMenuHub *mpMenuHub = flashMenu->GetMPMenu())
		{
			mpMenuHub->UnregisterForHUDEvents();
		}
	}

	CHUDEventDispatcher::SetSafety(false); // All HUD Elements are in the process of being torn down and CAN NOT accept HUDEvents!
	m_elementManager->Clear();
	m_objectManager->ClearObjects();
	m_stateManager->ClearStates();
	CHUDEventDispatcher::SetSafety(true); // All HUD Elements no longer exist, but events are safe to send to them.
	m_pSilhouettes->Clear();

	m_pEventTranslator->Clear();

	/*if(gEnv->pAudioSystem)
	{
		gEnv->pAudioSystem->RemoveEventListener(this);
	}*/

	if (g_pGame)
	{
		g_pGame->GetIGameFramework()->GetIViewSystem()->RemoveListener(this);
		g_pGame->GetIGameFramework()->UnregisterListener(this);
	}

	m_pSubtitles->Unload();

	ResetCutSceneStatus();

	m_isLoaded = false;
	m_bHUD2DDynamicallyUnloaded = false;
	m_bHUD3DDynamicallyUnloaded = false;

#if ENABLE_HUD_EXTRA_DEBUG
	HUDDefines::ClearErrorLogs();
	HUDDefines::ClearFlashLogs();
#endif //ENABLE_HUD_EXTRA_DEBUG

	if(!gEnv->IsEditor())
	{
		CHUDEventDispatcher::CheckEventListenersClear();
	}

	CryLog("HUD: Unloading Done.");
}


void CHUD::CommonPostLoadSetup()
{
	CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_LoadMinimap));
}

void CHUD::UnloadOnDemand(const EHUDOnDemandLoadingParam onDemandParam)
{
	// Check if unloading 2d hud
	if (GetGameConstCVar(hud_ondemandloading_2d) == 1 && !m_bHUD2DDynamicallyUnloaded && !IsCinematicScanningPlaying())
	{
		if (onDemandParam == eHUDOnDemandLoadingParam_2DAnd3DHud || onDemandParam == eHUDOnDemandLoadingParam_2DHud)
		{
			// Ensure hud elements are freed from alien hud effect
			if (m_pAlienHudGameEffect)
			{
				m_pAlienHudGameEffect->OnDemandUnloadHud2D();
			}

			// Unload dependent hud objects data + assets
			SHUDEvent unload2DHudEvent(eHUDEvent_OnAssetOnDemandUnload);
			unload2DHudEvent.AddData(SHUDEventData("unified2d"));
			CHUDEventDispatcher::CallEvent(unload2DHudEvent);

			m_bHUD2DDynamicallyUnloaded = true;
		}
	}

	// Check if unloading 3d hud
	if (GetGameConstCVar(hud_ondemandloading_3d) == 1 && !m_bHUD3DDynamicallyUnloaded)
	{
		if (onDemandParam == eHUDOnDemandLoadingParam_2DAnd3DHud || onDemandParam == eHUDOnDemandLoadingParam_3DHud)
		{
			// Ensure hud elements are freed from alien hud effect			
			if (m_pAlienHudGameEffect)
			{
				m_pAlienHudGameEffect->OnDemandUnloadHud3D();
			}

			// Unload dependent hud objects data + assets
			IMaterial* pHUDMaterial = gEnv->p3DEngine->GetMaterialManager()->FindMaterial("objects/hud/hud.mtl");
			CRY_ASSERT(pHUDMaterial);
			if (pHUDMaterial)
			{
				IFlashPlayer* pHud3DFlashPlayer = CHUDUtils::GetFlashPlayerFromMaterialIncludingSubMaterials(pHUDMaterial, true);
				CRY_ASSERT(pHud3DFlashPlayer);
				if (pHud3DFlashPlayer)
				{
					if (m_objectManager)
					{
						m_objectManager->UnloadOnDemand3DAssets(pHud3DFlashPlayer, "Radar", "radar"); // Pick any 3d hud object asset

						// Free 3d hud flash player instance
						pHUDMaterial->ActivateDynamicTextureSources(false);
					}

					pHud3DFlashPlayer->Release();
				}
			}

			m_bHUD3DDynamicallyUnloaded = true;
		}
	}
}

void CHUD::LoadOnDemand(const EHUDOnDemandLoadingParam onDemandParam)
{
	bool bLoadingPerformed = false;

	// Check if loading 2d hud
	if (GetGameConstCVar(hud_ondemandloading_2d) == 1 && m_bHUD2DDynamicallyUnloaded)
	{
		if (onDemandParam == eHUDOnDemandLoadingParam_2DAnd3DHud || onDemandParam == eHUDOnDemandLoadingParam_2DHud)
		{
			// Load dependent hud objects data + assets
			SHUDEvent load2DHudEvent(eHUDEvent_OnAssetOnDemandLoad);
			load2DHudEvent.AddData(SHUDEventData("unified2d"));
			CHUDEventDispatcher::CallEvent(load2DHudEvent);

			// Reload alien hud effect elements
			if (m_pAlienHudGameEffect)
			{
				m_pAlienHudGameEffect->OnLoadHud2DItems();
			}

			bLoadingPerformed = true;
			m_bHUD2DDynamicallyUnloaded = false;
		}
	}

	// Check if loading 3d hud
	if (GetGameConstCVar(hud_ondemandloading_3d) == 1 && m_bHUD3DDynamicallyUnloaded)
	{
		if (onDemandParam == eHUDOnDemandLoadingParam_2DAnd3DHud || onDemandParam == eHUDOnDemandLoadingParam_3DHud)
		{
			// Recreate 3d hud flash player instance
			IMaterial* pHUDMaterial = gEnv->p3DEngine->GetMaterialManager()->FindMaterial("objects/hud/hud.mtl");
			if(pHUDMaterial)
			{
				pHUDMaterial->ActivateDynamicTextureSources(true);

				IFlashPlayer* pHud3DFlashPlayer = CHUDUtils::GetFlashPlayerFromMaterialIncludingSubMaterials(pHUDMaterial, true);
				CRY_ASSERT(pHud3DFlashPlayer);
				if (pHud3DFlashPlayer)
				{
					// Load dependent hud objects data + assets
					if (m_objectManager)
					{
						m_objectManager->LoadOnDemand3DAssets(pHud3DFlashPlayer, "Radar", "radar"); // Pick any 3d hud object asset
					}

					pHud3DFlashPlayer->Release();
				}
			}

			// Reload alien hud effect elements
			if (m_pAlienHudGameEffect)
			{
				m_pAlienHudGameEffect->OnLoadHud3DItems();
			}

			bLoadingPerformed = true;
			m_bHUD3DDynamicallyUnloaded = false;
		}
	}

	if (bLoadingPerformed) // Perform post loading steps if have loaded at least one of the huds
	{
		// Now notify all elements to return to normal state
		CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_OnHUDLoadDone));

		SHUDEvent event;
		event.eventType = eHUDEvent_OnHUDReload;
		event.AddData( SHUDEventData( false ) );
		event.AddData( SHUDEventData( true ) ); // Dynamically loaded
		CHUDEventDispatcher::CallEvent( event );
	}
}

void CHUD::UnloadOnDemandAsset(IHUDObject* pObjectWithAsset, IHUDAsset* pAsset, const char* szAssetName)
{
	if (m_objectManager)
	{
		m_objectManager->UnloadOnDemandAsset(pObjectWithAsset, pAsset, szAssetName);
	}
}

void CHUD::LoadOnDemandAsset(IHUDObject* pObjectWithAsset, IHUDAsset* pAsset, const char* szAssetName)
{
	if (m_objectManager)
	{
		m_objectManager->LoadOnDemandAsset(pObjectWithAsset, pAsset, szAssetName);
	}
}

void CHUD::ActivateState( const char* stateName )
{
	if(!m_isLoaded)
		return;

	gEnv->p3DEngine->SetPostEffectParam( "HUD3D_InterferenceMinValue", 0.03f, true );

	CryLog("CHUD::ActivateState(\"%s\")", stateName);

	CFlashFrontEnd* pMenu = g_pGame->GetFlashMenu();
	if( pMenu && pMenu->IsMenuActive() )
	{
		if (!pMenu->IsCustomizing())
		{
			HUD_STATOSCOPE("State: Menu Start");
			m_stateManager->ActivateState("menu");
		}
		else
		{
			m_stateManager->ActivateState("infiction_menu");
		}
		return;
	}

	m_stateManager->ActivateState(stateName);
}

void CHUD::ActivateStateImmediate( const char* stateName )
{
	ActivateState( stateName );
	OnPostUpdate(0.0f);
}

void CHUD::ActivateDefaultState( void )
{
	//Currently default is based on game mode defaults.
	// This may change to be gamemode's default or spectator 
	// cam or some other state...?
	CGameRules* pGamerules = g_pGame->GetGameRules();
	if (pGamerules)
	{
		IGameRulesStateModule *pStateModule = pGamerules->GetStateModule();
		IGameRulesRoundsModule *pRoundsModule = pGamerules->GetRoundsModule();
		CRecordingSystem *pRecordingSystem = g_pGame->GetRecordingSystem();

		IActor *pClientActor=g_pGame->GetIGameFramework()->GetClientActor();
		CRY_ASSERT_MESSAGE( !gEnv->IsEditor() || pClientActor, "HUD: Activate default state being called when we have no actor!" );
		
		if (gEnv->bMultiplayer)
		{
			if (pRecordingSystem && pRecordingSystem->IsPlayingBack())
			{
				gEnv->p3DEngine->SetPostEffectParam( "HUD3D_Interference", 0.0f, true );
				ActivateStateImmediate( "mp_killcam" );
				return;
			}
			else if (pRoundsModule && (pRoundsModule->GetRoundEndHUDState() == IGameRulesRoundsModule::eREHS_HUDMessage))
			{
				if( pClientActor && pClientActor->IsDead() )
				{
					ActivateState( "mp_spectator_gamefinished" );
				}
				else
				{
					ActivateState( "mp_gamefinished" );
				}
				return;
			}
			else if (pStateModule && pStateModule->GetGameState() == IGameRulesStateModule::EGRS_PostGame)
			{
				const IGameRulesStateModule::EPostGameState postGameState = pStateModule->GetPostGameState();
				if (postGameState == IGameRulesStateModule::ePGS_Top3)
				{
					if (CNanoGlassGameEffect* pNanoGlassGameEffect=g_pGame->GetNanoGlassGameEffect())
					{
						pNanoGlassGameEffect->SetMenu(true);
					}

					pStateModule->Add3DWinningTeamMember();
					ActivateState( "mp_endmatch" );
					return;
				}
				else if (postGameState	 == IGameRulesStateModule::ePGS_Scoreboard)
				{
					TFlashFrontEndPtr pFlashFrontEnd = g_pGame->GetFlashFrontEnd();
					if (pFlashFrontEnd && !pFlashFrontEnd->IsMenuActive() && pFlashFrontEnd->IsGameActive())
					{
						CryLog("HUD PostGame - Scoreboard Initializing");
						pFlashFrontEnd->Initialize(CFlashFrontEnd::eFlM_Scoreboard, eFFES_scoreboard);
					}
#ifndef _RELEASE
					else if(g_pGameCVars->g_hud_postgame_debug)
					{
							if(!pFlashFrontEnd)
							{
								CryLog("HUD PostGame - Scoreboard Blocked. No pFlashFrontEnd");
							}
							else if(pFlashFrontEnd->IsMenuActive())
							{
								CryLog("HUD PostGame - Scoreboard Blocked. Menu is active");
							}
							else if(!pFlashFrontEnd->IsGameActive())
							{
								CryLog("HUD PostGame - Scoreboard Blocked. Game is not active");
							}
					}
#endif
				}
			}
			else if (pRoundsModule && (pRoundsModule->GetRoundEndHUDState() == IGameRulesRoundsModule::eREHS_Top3))
			{
				pStateModule->Add3DWinningTeamMember();
				ActivateState( "mp_endround" );
				return;
			}
			else if(pStateModule && pStateModule->GetGameState() == IGameRulesStateModule::EGRS_Intro)
			{
				ActivateState( "mp_intro_sequence" );
				return;
			}
			else
			{
				if( pClientActor && pClientActor->IsDead() )
				{
					// dead so we may be in spectator mode or in death cam 
					// mode in which case the state should be set by the
					// controlling module.
					const CActor* pActorImpl = static_cast< CActor* >( pClientActor );
					const CActor::EActorSpectatorMode eSpectatorMode = pActorImpl ? (CActor::EActorSpectatorMode) pActorImpl->GetSpectatorMode() : CActor::eASM_None;

					const bool isSpectating = (eSpectatorMode != CActor::eASM_None);
					if( isSpectating )
					{
						// do one of 3 things
						//	respawn - if have already spawned.
						//	welcome screen - if the spectator state is CActor::EActorSpectatorState::eASS_None.
						//	mid-game join - if have NOT already spawned the spectator state is CActor::EActorSpectatorState::eASS_Ingame and the spectator mode is in Fixed.

						bool hasSpawnedAtLeastOnce = true;
						if (IGameRulesPlayerStatsModule* pPlayStatsMod=pGamerules->GetPlayerStatsModule())
						{
							const EntityId localActorId = pActorImpl->GetEntityId();
							const SGameRulesPlayerStat* pPlayerStats = pPlayStatsMod->GetPlayerStats(localActorId);
							if (pPlayerStats)
							{
								const uint8 playerSpawnedThisGameFlag = pPlayerStats->flags&SGameRulesPlayerStat::PLYSTATFL_HASSPAWNEDTHISGAME;
								hasSpawnedAtLeastOnce = (0!=playerSpawnedThisGameFlag);
							}
						}

						const CActor::EActorSpectatorState eSpectatorState = pActorImpl->GetSpectatorState();

						if(hasSpawnedAtLeastOnce)
						{
							if( eSpectatorState==CActor::eASS_ForcedEquipmentChange )
							{
								ActivateState( "no_hud" );
								return;
							}
							else
							{
								const uint8 mode = pActorImpl->GetSpectatorMode();
								switch(mode)
								{
								case CActor::eASM_Killer:
									// Kill stats Head to head.
									ActivateState( "mp_spectator_killedby" );
									break;
								default:
									{
										if (pRoundsModule && pRoundsModule->IsRestarting())
										{
											ActivateState( "mp_spectator_restarting_round" );
										}
										else
										{
											// respawn timers, etc.
											ActivateState( "mp_spectator" );
										}
									}
									break;
								}
								return;
							}
						}
						else
						{
							// dead so we may be in spectator mode or in death cam 
							// mode in which case the state should be set by the
							// controlling module.

							const IGameRulesStateModule::EGR_GameState curGameState = pStateModule->GetGameState();
							const bool isPreGame = (IGameRulesStateModule::EGRS_PreGame == curGameState);

							if( !isPreGame )
							{
								// late to game
								IGameRulesSpawningModule* pSpawningModule = pGamerules->GetSpawningModule();
								const bool canLocalPlayerSpawn = pSpawningModule->CanPlayerSpawnThisRound(pClientActor->GetEntityId());
								const bool showCantJoinYetScreen = !canLocalPlayerSpawn;

								if (showCantJoinYetScreen)
								{
									SHUDEventWrapper::DisplayLateJoinMessage();
									ActivateState( "mp_welcome_screen_spectating" );
									return;
								}
							}

							ActivateState( "mp_welcome_screen" );
							return;
						}
					}
				}
				else if (g_pGameCVars->g_gameRules_preGame_StartSpawnedFrozen && pStateModule && (pStateModule->GetGameState() == IGameRulesStateModule::EGRS_PreGame))
				{
					ActivateState( "mp_welcome_screen_frozen" );
					return;
				}
				else if (pGamerules->IsPrematchCountDown())
				{
					ActivateState( "mp_welcome_prematch_countdown" );
					return;
				}
			}
		}

    const char* sz_gameModeName = pGamerules->GetEntity()->GetClass()->GetName();
    // Set the default HUD state.
    const char* defaultHudState = CGameRulesModulesManager::GetInstance()->GetDefaultHud( sz_gameModeName );
    ActivateState( defaultHudState );
	}
}

void CHUD::ActivateDefaultStateImmediate( )
{
	ActivateDefaultState();
	OnPostUpdate(0.01f);
}

void CHUD::OnPostUpdate(float frameTime)
{	
	INDENT_LOG_DURING_SCOPE();

#if ENABLE_HUD_EXTRA_DEBUG
	CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
#endif

	m_layoutManager->CacheViewProjectionMatrix();
	m_objectManager->ResetFlashPlayersTickStatus();

	// Check for resolution change
	Vec2i curCanvasSize( gEnv->pRenderer->GetNativeWidth(), gEnv->pRenderer->GetNativeHeight() );
	if( m_canvasSize.x != curCanvasSize.x || m_canvasSize.y != curCanvasSize.y  )
	{
		m_canvasSize = curCanvasSize;
		// Force update of assets and other objects on res change.
		m_layoutManager->UpdateHUDCanvasSize();
	}

	// Check for overscan border change
	Vec2 currentOverscanBorders = Vec2(0.0f, 0.0f);
	gEnv->pRenderer->EF_Query(EFQ_OverscanBorders, currentOverscanBorders);
	const bool overscanBordersHaveChanged = ((m_overscanBorders.x != currentOverscanBorders.x) || 
																					 (m_overscanBorders.y != currentOverscanBorders.y));
	if(overscanBordersHaveChanged)
	{
		m_overscanBorders = currentOverscanBorders;

		SHUDEvent overscanBorderChangeEvent(eHUDEvent_OnOverscanBordersChange);
		CHUDEventDispatcher::CallEvent(overscanBorderChangeEvent);
	}

	HUD_PIXBEGIN(0xfffc00ff, "HUD_Update");
	m_stateManager->ProcessDefferedStateChange();
	IHUDState* pCurrentState = m_stateManager->GetActiveState();
	pCurrentState->Update( frameTime, m_objectManager );
	m_pSilhouettes->Update(frameTime);
	m_pSubtitles->Update(frameTime);

	// Update and draw before hud
	SHUDEvent onUpdateEvent(eHUDEvent_OnUpdate);
	onUpdateEvent.eventFloatData = frameTime;
	CHUDEventDispatcher::CallEvent( onUpdateEvent );
	HUD_PIXEND("HUD_Update");

	// Do all advancing after update.
	HUD_PIXBEGIN(0xfffc00ff, "HUD_Advance");
	pCurrentState->Advance( frameTime, m_objectManager ); // calls advance just once per frame for each of the active hudObjects.
	HUD_PIXEND("HUD_Advance");

	m_objectManager->ProcessRequestedFlashPlayerAdvances(frameTime); // process any requested advances that haven't been done in the above state advance

	// If the player is dead, we want the 2d hud to overwrite the screenfader, this to show the "press [KEY] to respawn" DT:22715 
	IActor* pActor = g_pGame->GetIGameFramework()->GetClientActor();
	bool bPlayerAlive = true;
	if (pActor && pActor->IsDead())
	{
		SHUDEvent onPostHUDDrawEvent(eHUDEvent_OnPostHUDDraw);
		onPostHUDDrawEvent.eventFloatData = frameTime;
		CHUDEventDispatcher::CallEvent( onPostHUDDrawEvent );
		bPlayerAlive = false;
	}

	if( ShouldShowHUD() )
	{
		HUD_PIXBEGIN(0xfffc00ff, "HUD_Render");

		m_p2DRenderUtils->PreRender();

		pCurrentState->Draw();

#if ENABLE_HUD_EXTRA_DEBUG
		if( pCvars->hud_debugDrawAssets )
		{
			pCurrentState->DebugDraw();
		}

		m_p2DRenderUtils->RenderTest(frameTime);
#endif

		m_p2DRenderUtils->PostRender();

		HUD_PIXEND("HUD_Render");
	}

	if (bPlayerAlive)
	{
		SHUDEvent onPostHUDDrawEvent(eHUDEvent_OnPostHUDDraw);
		onPostHUDDrawEvent.eventFloatData = frameTime;
		CHUDEventDispatcher::CallEvent( onPostHUDDrawEvent );
	}

	CHUDEventDispatcher::CallEvent( SHUDEvent(eHUDEvent_OnSubtitlesDraw) );
	CHUDEventDispatcher::CallEvent( SHUDEvent(eHUDEvent_OnCustomTextDraw) );
	CHUDEventDispatcher::CallEvent( SHUDEvent(eHUDEvent_OnInteractiveHintDraw) );

#if ENABLE_HUD_EXTRA_DEBUG
	if( pCvars->hud_debugActiveStates )
	{
		m_stateManager->PrintStateObjectInfo( m_stateManager->GetActiveState() );
	}
#endif

	m_pTweakMenuController->Update(frameTime);

#if ENABLE_HUD_EXTRA_DEBUG

	if( pCvars->hud_drawSafeAreas )
	{
		m_safeAreas->DrawSafeAreas();
	}

	if (pCvars->hud_drawCentreOfScreen != 0)
	{
		ColorF dbgColour(1.f, 1.f, 1.f, 1.f);
		ScreenLayoutStates prevStates = m_layoutManager->GetState();
		m_layoutManager->SetState(eSLO_ScaleMethod_None|eSLO_DoNotAdaptToSafeArea);
		gEnv->pRenderer->SetState(GS_NODEPTHTEST);
		m_p2DRenderUtils->DrawQuad(  399.5f,    0.f,   1.f,  600.f, dbgColour); // T2B
		m_p2DRenderUtils->DrawQuad(     0.f, 299.5f, 800.f,    1.f, dbgColour); // L2R
		m_layoutManager->SetState(prevStates);
	}

	HUDDefines::Tick(); // do some debug stuff for allocs and error messages.

#endif // ENABLE_HUD_EXTRA_DEBUG
}

void CHUD::OnAction(const ActionId& action, int activationMode, float value)
{
	const CGameActions &rGameActions = g_pGame->Actions();
	if (m_pTweakMenuController)
	{
		bool bTweakAction = true;

		// Just forward to the HUD Tweak menu
		ETweakAction eTweakAction = eTA_Exit;
		if (action == rGameActions.tweakenter)
			eTweakAction = eTA_Enter;
		else if (action == rGameActions.tweakup)
			eTweakAction = eTA_Up;
		else if (action == rGameActions.tweakdown)
			eTweakAction = eTA_Down;
		else if (action == rGameActions.tweakleft)
			eTweakAction = eTA_Left;
		else if (action == rGameActions.tweakright)
			eTweakAction = eTA_Right;
		else if (action == rGameActions.tweakincrement)
			eTweakAction = eTA_Inc;
		else if (action == rGameActions.tweakdecrement)
			eTweakAction = eTA_Dec;
		else
			bTweakAction = false;

		if (bTweakAction)
			m_pTweakMenuController->OnAction(eTweakAction, activationMode, value);
	}

#if ENABLE_CHAT_MESSAGES
	if(action == rGameActions.hud_openchat || action == rGameActions.hud_openteamchat)
	{
		SHUDEvent hudEventChat;
		hudEventChat.eventType = eHUDEvent_ToggleChatInput;
		hudEventChat.AddData( action == rGameActions.hud_openteamchat );
		CHUDEventDispatcher::CallEvent(hudEventChat);
	}
	else
#endif
	if(action == rGameActions.hud_vote_for)
	{
		IActor *pClientActor=g_pGame->GetIGameFramework()->GetClientActor();
		if (pClientActor)
		{
			CGameRules* pGameRules = g_pGame->GetGameRules();
			if (pGameRules && pGameRules->CanSendKickVote())
			{
				pGameRules->Vote(pClientActor, true);
			}
		}
	}
	else if(action == rGameActions.hud_vote_against)
	{
		IActor *pClientActor=g_pGame->GetIGameFramework()->GetClientActor();
		if (pClientActor)
		{
			CGameRules* pGameRules = g_pGame->GetGameRules();
			if (pGameRules && pGameRules->CanSendKickVote())
			{
				pGameRules->Vote(pClientActor, false);
			}
		}
	}
}



bool CHUD::ShouldShowHUD()
{
	return ( !gEnv->IsDedicated() && !(m_pHUDCVars->hud_hide) && !IsCustomHudHide());
}



void CHUD::UpdateHudShowing()
{
	SetHudShowing(ShouldShowHUD());
}



void CHUD::SetHudShowing(const bool bShow)
{
	if( bShow )
	{
		g_pGame->GetHUD()->ActivateDefaultState();
		g_pGame->GetHUD()->GetStateManager()->GetActiveState()->SetActive(true, true);
	}
	else
	{
		g_pGame->GetHUD()->ActivateState("no_hud");
	}

}


void CHUD::SetCustomHudHide(const bool bVisible, const bool bUpdate)
{
	if (m_isCustomHUDHide == bVisible)
		return;

	m_isCustomHUDHide = bVisible;

	if (bUpdate)
	{
		UpdateHudShowing();
	}
}

void CHUD::OnSaveGame( ISaveGame* pSaveGame )
{
	SHUDEvent hudEventSelectMenu;
	hudEventSelectMenu.eventType = eHUDEvent_OnGameSave;
	CHUDEventDispatcher::CallEvent(hudEventSelectMenu);
}



void CHUD::OnLoadGame( ILoadGame* pLoadGame )
{
	SHUDEvent hudEventSelectMenu;
	hudEventSelectMenu.eventType = eHUDEvent_OnGameLoad;
	CHUDEventDispatcher::CallEvent(hudEventSelectMenu);
}

void CHUD::OnActionEvent(const SActionEvent &event)
{
	if(event.m_event == eAE_inGame)
	{
		SHUDEvent	hudEvent_initLocalPlayer(eHUDEvent_OnInitLocalPlayer);

		IActor	*pActor = gEnv->pGame->GetIGameFramework()->GetClientActor();

		if(pActor)
		{	
			hudEvent_initLocalPlayer.AddData(static_cast<int>(pActor->GetEntityId()));
		}
		else
		{
			hudEvent_initLocalPlayer.AddData(static_cast<int>(0));
		}

		CHUDEventDispatcher::CallEvent(hudEvent_initLocalPlayer);
	}
}

void CHUD::OnPreRender()
{
	CCamera &camera = gEnv->pSystem->GetViewCamera();
	SHUDEvent viewUpdateEvent(eHUDEvent_OnViewUpdate);
	viewUpdateEvent.AddData(SHUDEventData((void*)&camera));
	viewUpdateEvent.AddData(SHUDEventData((void*)NULL));
	CHUDEventDispatcher::CallEvent(viewUpdateEvent);
}

const bool CHUD::IsCutScenePlaying() const
{
	return m_isCutScenePlaying;
}



const bool CHUD::IsCutSceneSkippable() const
{
	return m_isCutSceneSkippable;
}



bool CHUD::OnBeginCutScene(IAnimSequence* pSeq, bool bResetFX)
{
	m_isCutScenePlaying = true;
	CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_OnBeginCutScene));

	if(pSeq)
	{

		m_isCutSceneSkippable = !(pSeq->GetFlags() & IAnimSequence::eSeqFlags_NoAbort);

		g_pGame->GetFlashFrontEnd()->CloseInfictionMenu();

		if(pSeq->GetFlags() & IAnimSequence::eSeqFlags_NoHUD)
		{
			if(!gEnv->bMultiplayer)
			{
				ActivateState("sp_cutscene");
			}
			else
			{
				ActivateState("no_hud");
			}
		}
		return true;
	}
	m_isCutSceneSkippable = true;
	return false;
}


void CHUD::ResetCutSceneStatus()
{
	m_isCutScenePlaying = false;
	m_isCutSceneSkippable = true;
	if (g_pGameActions)
	{
		// Need to disable if quitting in middle of cutscene
		if(g_pGameActions->FilterCutsceneNoPlayer()->Enabled())
		{
			g_pGameActions->FilterCutsceneNoPlayer()->Enable(false); 
		}
		if (g_pGameActions->FilterCutscenePlayerMoving()->Enabled())
		{
			g_pGameActions->FilterCutscenePlayerMoving()->Enable(false);
		}
	}

	SHUDEvent event(eHUDEvent_OnShowSkippablePrompt);
	event.AddData(SHUDEventData(false));
	CHUDEventDispatcher::CallEvent(event);
}



void CHUD::InitializeAlienHudEffect()
{
	// Part of init was setting left and right hud planes which was done before this inside CHUDObject::GetCGFClassInstance
	// Done this way to support softcoding
	CHUDObjectManager* pObjectManager = GetObjectManager();
	CRY_ASSERT(pObjectManager != NULL);
	IHUDObject* pHUDStyle = pObjectManager->FindObjectByName("Style");
	CRY_ASSERT(pHUDStyle != NULL);
	if (pHUDStyle)
	{
		if(!gEnv->bMultiplayer)
		{
			IHUDAsset* pGhostedPlaneBr = pHUDStyle->GetAsset("alienhud_ghostedplane_br");
			CRY_ASSERT(pGhostedPlaneBr != NULL);
			if (pGhostedPlaneBr)
			{
				CHUDAsset_CgfFlash* pGhostedPlaneBrCasted = static_cast<CHUDAsset_CgfFlash*>(pGhostedPlaneBr);
				IFlashPlayer* pAllinOne3DPlayer = pGhostedPlaneBr->GetFlashPlayer();
				CRY_ASSERT(pAllinOne3DPlayer);
				if (pAllinOne3DPlayer)
				{
					IHUDAsset* pGhostedPlaneTl = pHUDStyle->GetAsset("alienhud_ghostedplane_tl");
					CRY_ASSERT(pGhostedPlaneTl != NULL);
					if (pGhostedPlaneTl)
					{
						CHUDAsset_CgfFlash* pGhostedPlaneTlCasted = static_cast<CHUDAsset_CgfFlash*>(pGhostedPlaneTl);
						m_pAlienHudGameEffectParams->m_pGhostedPlaneBr = pGhostedPlaneBrCasted;
						m_pAlienHudGameEffectParams->m_pGhostedPlaneTl = pGhostedPlaneTlCasted;
					}
				}
			}
		}
		else
		{
			m_pAlienHudGameEffectParams->m_pGhostedPlaneBr = NULL;
			m_pAlienHudGameEffectParams->m_pGhostedPlaneTl = NULL;
		}
		m_pAlienHudGameEffect->Initialise(m_pAlienHudGameEffectParams);
	}
}



bool CHUD::OnEndCutScene(IAnimSequence* pSeq)
{
	ResetCutSceneStatus();
	CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_OnEndCutScene));

	if(pSeq && pSeq->GetFlags() & IAnimSequence::eSeqFlags_NoHUD)
	{
		ActivateDefaultState();
		return true;
	}
	return false;
}

//void CHUD::OnSoundSystemEvent( ESoundSystemCallbackEvent event, ISound *pSound)
//{
//	if(!pSound)
//		return;
//
//	ILocalizationManager* pLocMgr = gEnv->pSystem->GetLocalizationManager();
//	if(!pLocMgr)
//		return;
//
//	if(event == SOUNDSYSTEM_EVENT_ON_PLAYBACK_STARTED)
//	{
//		const char* soundName = pSound->GetName();
//		if(soundName && soundName[0])
//		{
//			const char* soundKey = m_pSubtitles->GetSoundKey(soundName, false);
//			if(soundKey && soundKey[0])
//			{
//				SLocalizedSoundInfoGame* pSoundInfo = new SLocalizedSoundInfoGame;
//				if(pSoundInfo)
//				{
//					const bool validSoundInfo = pLocMgr->GetLocalizedInfoByKey(soundKey, pSoundInfo);
//					CRY_ASSERT_MESSAGE(validSoundInfo, string().Format("No localized sound info found for %s", soundKey).c_str());
//
//					if(validSoundInfo)
//					{
//						if(pSoundInfo->bIsDirectRadio)
//						{
//							SHUDEvent radioEvent(eHUDEvent_OnRadioReceived);
//							radioEvent.AddData(SHUDEventData((const void*)pSoundInfo->szCharacterName));
//							radioEvent.AddData(SHUDEventData(((float)pSound->GetLengthMs())*0.001f));
//							radioEvent.AddData(SHUDEventData(pSoundInfo->bIsIntercepted));
//							CHUDEventDispatcher::CallEvent(radioEvent);
//						}
//						if(/*g_pGameCVars->hud_subtitles!=0 &&*/ pSoundInfo->bUseSubtitle)
//						{
//							m_pSubtitles->ShowSubtitle(pSound, pSoundInfo->szCharacterName, true);
//						}
//					}
//
//					SAFE_DELETE(pSoundInfo);
//				}
//			}
//		}
//	}
//}



void CHUD::GetMemoryUsage( ICrySizer *pSizer ) const
{
	pSizer->AddObject(this, sizeof(*this));
	pSizer->AddObject(m_pSilhouettes);
	pSizer->AddObject(m_pHUDFader);
	pSizer->AddObject(m_pEventTranslator);
	pSizer->AddObject(m_objectManager);
	pSizer->AddObject(m_stateManager);
	pSizer->AddObject(m_elementManager);
	pSizer->AddObject(m_layoutManager);
	pSizer->AddObject(m_pHUDCVars);	
}
