#include "StdAfx.h"
#include "HUD_Visor.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDDefines.h"
#include "HUD/HUDMissionObjectiveSystem.h"
#include "HUD/HUDEventWrapper.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDTypes.h"
#include "HUD/IHUDAsset.h"
#include "Nodes/HUDNodes.h"

#include "Player.h"
#include "PlayerInput.h"
#include "Game.h"
#include "GameCVars.h"
#include "GameRules.h"
#include "TacticalManager.h"
#include <IWorldQuery.h>
#include "HackingManager.h"
#include "PlayerPlugin.h"
#include "PersistantStats.h"

#define HINTTEXT_VISORCLOSE "@ui_interaction_visor_close"
#define RELATIVE_FLASH_ASSET_HEIGHT (970.0f / 80.0f)

static IEntityClass* s_pStalkerClass = NULL;


//////////////////////////////////////////////////////////////////////////


CHUD_Visor::CHUD_Visor()
: m_dirty(CHUD_Visor::eDF_None)
, m_zoomPos(0.0f)
, m_zoomTarget(0.0f)
, m_currentZoom(2.0f)
, m_scanTimeLeft(0.0f)
, m_scanTime(2.0f)
, m_fFailedRescanTimer(0.0f)
, m_fTaggingTime(2.0f)
, m_fTaggingTimeLeft(0.0f)
, m_pitch(0.0f)
, m_currentCenterEntity(0)
, m_currentScanEntity(0)
, m_currentTaggingEntity(0)
, m_speed(0)
, m_suitMode("")
, m_suitModeIdent(eNanoSuitMode_Invalid)
, m_visorEnabled(false)
, m_objectInfinity(NULL)
, m_object2DVisor(NULL)
, m_objectStealthBar(NULL)
, m_leftBracket(NULL)
, m_rightBracket(NULL)
, m_bTagging(false)
, m_bScanning(false)
, m_bUseFailedRescan(false)
, m_bDelayScanResult(false)
, m_currentVVVStep(0)
, m_visorDepth(10.0f)
, m_hudStyle(eHUDStyle_Normal)
{
	s_pStalkerClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass("AlienStalker");
}



CHUD_Visor::~CHUD_Visor()
{
	//m_scanningSound.Stop(); // TODO: should not be needed. 
}



void CHUD_Visor::Init()
{
	IHUDAsset* pAsset3D = GetAsset("stealthbar");
	IHUDAsset* pAsset2D = GetAsset("visor2d");

	// Radar??
	if(!gEnv->bMultiplayer)
	{
		HUD_FLASHVAROBJ_REG( pAsset3D, "Root_Radar.StealthBar", m_objectStealthBar);
	}
	
	// Sounds
	m_scanningSound.SetSignal("HUD_TacticalScanning");
	m_scanDoneSound.SetSignal("HUD_TacticalScanningComplete");
	m_scanFailedSound.SetSignal("HUD_TacticalScanningFailed");

	m_visorZoomIn[eVisorUpgrade_None].SetSignal("Visor_ZoomIn_FP");
	m_visorZoomIn[eVisorUpgrade_SensorPackage].SetSignal("Visor_Perk_Sensor_ZoomIn_FP");

	m_visorZoomOut[eVisorUpgrade_None].SetSignal("Visor_ZoomOut_FP");
	m_visorZoomOut[eVisorUpgrade_SensorPackage].SetSignal("Visor_Perk_Sensor_ZoomOut_FP");

	m_newObjectiveText = CHUDUtils::LocalizeStringW("@ui_visor_newobjective");

	HUD_FLASHVAROBJ_REG( pAsset2D, "Visor", m_object2DVisor);
	HUD_FLASHVAROBJ_REG( pAsset2D, "Visor.InfinityIcon", m_objectInfinity);

	HUD_FLASHVAROBJ_REG( pAsset2D, "Visor.Visor.Brackets.Left_Bracket.Meter", m_leftBracket);
	HUD_FLASHVAROBJ_REG( pAsset2D, "Visor.Visor.Brackets.Right_Bracket.Meter", m_rightBracket);

	m_dirty = eDF_All;
}



void CHUD_Visor::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_object2DVisor);
	HUD_FLASHOBJ_SAFERELEASE(m_objectInfinity);
	HUD_FLASHOBJ_SAFERELEASE(m_objectStealthBar);
	HUD_FLASHOBJ_SAFERELEASE(m_leftBracket);
	HUD_FLASHOBJ_SAFERELEASE(m_rightBracket);
}



void CHUD_Visor::OnHUDEvent(const SHUDEvent& event)
{
	switch (event.eventType)
	{
	case eHUDEvent_OnViewUpdate:
		{
			const CCamera *pCamera = static_cast<const CCamera *>(event.GetData(0).GetPtr());
			if(pCamera)
			{
				const Ang3 angles = pCamera->GetAngles();
				const float pitch = RAD2DEG(angles.y);
				if(m_pitch != pitch)
				{
					m_pitch = pitch;
					m_dirty |= eDF_Pitch;
				}
			}
		}
		break;
	case eHUDEvent_OnZoom:
		{
			OnZoom(event.GetData(0).GetInt(), event.GetData(1).GetInt());

			m_currentZoom = event.GetData(2).GetFloat();
			m_dirty |= CHUD_Visor::eDF_SliderText;
		}
		break;
	case eHUDEvent_OnLookAtChanged:
		{
			assert( gEnv->bMultiplayer );
			const EntityId currentlyLookingAt = static_cast<const EntityId>(event.GetData(0).GetInt());
			CenterEntityChanged( currentlyLookingAt );
		}
		break;
	case eHUDEvent_OnCenterEntityScannableChanged:
		{
			assert( !gEnv->bMultiplayer );
			const EntityId currentlyLookingAt = static_cast<const EntityId>(event.GetData(0).GetInt());
			CenterEntityChanged(currentlyLookingAt);
		}
		break;
	case eHUDEvent_OnSuitModeChanged:
		{
			const char* data = (const char*) event.eventPtrData;
			if(data)
				SetSuitMode(event.eventIntData, data);
		}
		break;
	case eHUDEvent_OnVisorChanged:
		{
			SetVisorEnabled(event.GetData(0).GetBool());
		}
		break;
	case eHUDEvent_OnAIAwarenessChanged:
		{
			SetAIAwareness(event.eventIntData);
		}
		break;

	case eHUDEvent_OnObjectiveChanged:
		{
			const CHUDMissionObjective* pObjective = static_cast<const CHUDMissionObjective*>(event.GetData(0).GetPtr());
			if(pObjective)
				ObjectiveChanged(pObjective);
		}
		break;
	case eHUDEvent_OnViewDistanceChanged:
		{
			OnRangeFinderChanged(event.GetData(0).GetInt());
		}
		break;
	case eHUDEvent_OnEndActivateNewState:
		{
			m_dirty |= eDF_All;
		}
		break;
	case eHUDEvent_OnPreHUDStyleChanged :
		{
			EHUDStyle newStyle = (EHUDStyle)event.GetData(0).GetInt();
			if(newStyle != m_hudStyle)
			{
				m_hudStyle = newStyle;
			}
		}
		break;
	case eHUDEvent_OnControlCurrentTacticalScan :
		{
			const bool bDelayResult = event.GetData(0).GetBool();

			if (bDelayResult)
			{
				SetDelayScanResult(true);
			}
			else
			{
				SetDelayScanResult(false);

				const bool bMakeSucceed = event.GetData(1).GetBool();

				// For now unless design changes for tagging and scanning, control both here
				bool bShowFailedFeedback = false;
				if (m_bScanning)
				{
					if (bMakeSucceed)
					{
						EndScanning(); // Could still end up as failure if conditions don't succeed
					}
					else
					{
						bShowFailedFeedback = true;
						EndScanning(true);
						SetFailedDelayedRescan(true);
					}
				}

				if (m_bTagging)
				{
					if (bMakeSucceed)
					{
						EndTagging(); // Could still end up as failure if conditions don't succeed
					}
					else
					{
						bShowFailedFeedback = true;
						EndTagging(true);
						SetFailedDelayedRescan(true);
					}
				}

				if (bShowFailedFeedback)
				{
					PlayScanningFailedFeedback();
				}
			}
		}
		break;
	}
}



void CHUD_Visor::Update(float frameTime)
{
	// Until ping functionality completed, ping every update

	const CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
	CRY_ASSERT(pCvars != NULL);

	if (!gEnv->bMultiplayer && m_visorEnabled)
	{
		g_pGame->GetTacticalManager()->Ping(pCvars->hud_InterestPointsPingDistance);
	}

	IHUDAsset* pVisor = GetAsset("visor2d");

	UpdateScanningProgress(frameTime);
	UpdateTaggingProgress(frameTime);

	if(m_dirty & CHUD_Visor::eDF_SuitMode)
	{
		const bool proMode = gEnv->bMultiplayer && g_pGameCVars->g_modevarivar_proHud;
		if(m_visorEnabled) 
		{
			m_object2DVisor->SetVisible(true);
		}
		else
		{
			m_object2DVisor->SetVisible(false);
		}
	}

	if(m_dirty & CHUD_Visor::eDF_Pitch)
	{
		SFlashDisplayInfo info;
		info.SetY(m_pitch * RELATIVE_FLASH_ASSET_HEIGHT);
		m_leftBracket->SetDisplayInfo(info);
		m_rightBracket->SetDisplayInfo(info);
	}
	
	if(m_dirty & CHUD_Visor::eDF_AIAwareness)
	{
		if(!gEnv->bMultiplayer && m_objectStealthBar)
		{
			m_objectStealthBar->GotoAndStop(m_aiAwareness);
			m_objectStealthBar->SetMember("StealthValue", SFlashVarValue(m_aiAwareness));
		}
	}


	if(m_dirty & CHUD_Visor::eDF_Range)
	{
		if(m_visorEnabled)
		{
			const bool atInfinity = (m_range == -1);
			const bool renderInfinityIcon = !gEnv->bMultiplayer ? atInfinity : false;
			m_objectInfinity->SetVisible(renderInfinityIcon);

			if(atInfinity)
			{
				m_object2DVisor->SetMember("Range", SFlashVarValue(""));
			}
			else
			{				
				CryFixedStringT<16> distanceTmp;
				distanceTmp.Format("%d", m_range);
				CryFixedWStringT<16> distance = CHUDUtils::LocalizeStringW("@ui_distance_m", distanceTmp.c_str());
				m_object2DVisor->SetMember("Range", SFlashVarValue(distance.c_str()));
			}
		}
	}

	if(m_dirty & CHUD_Visor::eDF_SliderText)
	{
		pVisor->SetVariable("curZoomMode", string().Format("%2.0fx", m_currentZoom).c_str());

		if (m_object2DVisor)
		{
			CryFixedStringT<8> zoomLevelStr;
			zoomLevelStr.Format("%.1f", m_currentZoom);
			m_object2DVisor->SetMember("ZoomLevel", SFlashVarValue(zoomLevelStr.c_str()));
		}
	}

/*
	if(m_suitModeIdent == eNanoSuitMode_Power)
	{
		UpdateSpeed();

		if(m_dirty & CHUD_Visor::eDF_Speed)
		{
			GetAsset("visor3d")->Invoke("Root_Binoculars.SpeedBar.gotoAndStop", m_speed);
		}
	}*/


	m_dirty = CHUD_Visor::eDF_None;
}



void CHUD_Visor::OnZoom(int targetStep, int numSteps)
{
	if((numSteps <= 1) || (targetStep == 0))
	{		
		m_zoomTarget = 0.0f;
		m_zoomPos = 0.0f;
		return;
	}

	const VisorUpgrade upgradeSlot = CHUDUtils::IsSensorPackageActive() ? eVisorUpgrade_SensorPackage : eVisorUpgrade_None;

	const EntityId clientEntityId = g_pGame->GetClientActorId();

	const float zoomTarget = (float)(targetStep-1) / (float)(numSteps-1);
	if (zoomTarget > 0.f)
	{
		m_visorZoomIn[upgradeSlot].Play(clientEntityId);
	}
	else
	{
		m_visorZoomOut[upgradeSlot].Play(clientEntityId);
	}

	m_zoomTarget = zoomTarget;
}


bool CHUD_Visor::CanStartScanning()
{
	if(m_currentCenterEntity)
	{
		IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_currentCenterEntity);
		if (!pEntity)
			return false;

		bool isEnemy = true;
		// Multiplayer you can scan multiple times - because you can tag players again after being tagged
		CPlayer* pPlayer = static_cast<CPlayer*>(gEnv->pGame->GetIGameFramework()->GetClientActor());
		if(pPlayer)
		{
			isEnemy = !pPlayer->IsFriendlyEntity(m_currentCenterEntity);
		}

		if(gEnv->bMultiplayer)
		{
			return isEnemy;
		}
		else
		{
			CTacticalManager* pTacticalManager = g_pGame->GetTacticalManager();
			if ( (pTacticalManager) && 
				(pTacticalManager->GetEntityScanned(m_currentCenterEntity) != CTacticalManager::eScanned_None) )
			{
				return false; // Can't scan if already scanned
			}
			else
			{
				return isEnemy;
			}
		}
	}
	return false;
}


void CHUD_Visor::StartScanning(const float time)
{
	if(CanStartScanning())
	{
		m_currentScanEntity = m_currentCenterEntity;
		//m_scanningSound.Play();

		m_scanTime = time;
		assert(time>=0.0f); // sanity check after code change.

		m_scanTimeLeft = time;
		m_bScanning = true; // is reset when scanning ends

		SHUDEvent startScanningEvent(eHUDEvent_OnScanningStart);
		startScanningEvent.AddData(SHUDEventData((int)m_currentScanEntity));
		startScanningEvent.AddData(SHUDEventData(gEnv->bMultiplayer ? g_pGameCVars->pl_TacticalScanDurationMP : g_pGameCVars->pl_TacticalScanDuration));
		CHUDEventDispatcher::CallEvent(startScanningEvent);
	}
}



void CHUD_Visor::EndScanning(bool bTerminate)
{
	//m_scanningSound.Stop();
	m_scanTimeLeft = 0.0f;
	m_bScanning = false;

	const EntityId scannedEntity = m_currentScanEntity;
	m_currentScanEntity = 0;

	if (!bTerminate)
	{
		bool scanSuccessful = true;

		IActor* pScannedActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(scannedEntity);

		if(pScannedActor)
		{
			if (pScannedActor->IsPlayer())
			{
				CPlayer* pScannedPlayer = static_cast<CPlayer*>(pScannedActor);

				if (gEnv->bMultiplayer)
				{
					if (pScannedPlayer->IsDead())
					{
						scanSuccessful = false;
					}
				}
			}
		}

		if(scanSuccessful)
		{
			//m_scanDoneSound.Play();
			g_pGame->GetTacticalManager()->SetEntityScanned(scannedEntity);
			SHUDEvent scannedEvent(eHUDEvent_OnEntityScanned);
			scannedEvent.AddData(SHUDEventData(static_cast<int>(scannedEntity)));
			CHUDEventDispatcher::CallEvent(scannedEvent);

			if(IEntity* pEntity = gEnv->pEntitySystem->GetEntity(scannedEntity))
			{
				if(IScriptTable *pScriptTable = pEntity->GetScriptTable())
				{
					Script::CallMethod(pScriptTable, "HasBeenScanned");
				}
			}
		}
		else
		{
			PlayScanningFailedFeedback();

			SHUDEvent stopScanningEvent(eHUDEvent_OnScanningStop);
			CHUDEventDispatcher::CallEvent(stopScanningEvent);
		}
	}
	else // Terminating abruptly
	{
		SHUDEvent stopScanningEvent(eHUDEvent_OnScanningStop);
		CHUDEventDispatcher::CallEvent(stopScanningEvent);
	}
}



void CHUD_Visor::UpdateScanningProgress(const float frameTime)
{
	if(!m_bScanning)
	{
		if (m_bUseFailedRescan)
		{
			m_fFailedRescanTimer -= frameTime;

			if (m_fFailedRescanTimer<=0.0f)
			{
				SetFailedDelayedRescan(false);
				StartScanning(m_scanTime);
				StartTagging(m_fTaggingTime);
			}
		}

		return;
	}

	m_scanTimeLeft = m_scanTimeLeft-frameTime;
	if(m_scanTimeLeft<=0.0f && !m_bDelayScanResult)
	{
		SHUDEvent completeEvent(eHUDEvent_OnScanningComplete);
		completeEvent.AddData(SHUDEventData(static_cast<int>(m_currentScanEntity)));
		CHUDEventDispatcher::CallEvent(completeEvent);

		if (!m_bDelayScanResult) // Possible for above event to be handled and scanning failed externally (i.e. flownodes: TacticalScanComplete -> TacticalScanCurrentControl)
		{
			EndScanning();
		}
	}
}



void CHUD_Visor::PlayScanningFailedFeedback()
{
	//m_scanFailedSound.Play();
	SHUDEventWrapper::CantFire();
}



bool CHUD_Visor::CanStartTagging()
{
	if(m_currentCenterEntity)
	{
		IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_currentCenterEntity);
		if (!pEntity)
			return false;

		if(!gEnv->bMultiplayer)
		{
			if(pEntity->GetClass()==s_pStalkerClass)
			{
				return false;
			}
		}

		CTacticalManager* pTacticalManager = g_pGame->GetTacticalManager();
		if ( (pTacticalManager) && 
			   (pTacticalManager->IsEntityTagged(m_currentCenterEntity)) )
		{
			return false; // Can't tag if already tagged
		}

		CPlayer* pPlayer = static_cast<CPlayer*>(gEnv->pGame->GetIGameFramework()->GetClientActor());
		if(pPlayer)
		{
			IActor* pTargetActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_currentCenterEntity);
			if(pTargetActor)
			{
				return !pPlayer->IsFriendlyEntity(m_currentCenterEntity);
			}
			return true;
		}
	}
	return false;
}



void CHUD_Visor::StartTagging(const float time)
{
	if(CanStartTagging())
	{
		m_currentTaggingEntity = m_currentCenterEntity;

		m_fTaggingTime = time;
		assert(time>=0.0f); // sanity check after code change.

		m_fTaggingTimeLeft = time;
		m_bTagging = true; // is reset when tagging ends

		SHUDEvent startEvent(eHUDEvent_OnTaggingStart);
		startEvent.AddData(SHUDEventData((int)m_currentTaggingEntity));
		startEvent.AddData(SHUDEventData(m_fTaggingTime));
		CHUDEventDispatcher::CallEvent(startEvent);
	}
}



void CHUD_Visor::EndTagging(bool bTerminate)
{
	m_fTaggingTimeLeft = 0.0f;
	m_bTagging = false;

	const EntityId taggedEntity = m_currentTaggingEntity;
	m_currentTaggingEntity = 0;

	if (!bTerminate)
	{
		bool taggingSuccessful = true;
		bool enemyTagged = false;

		IActor* pActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(taggedEntity);

		if(pActor)
		{
			if (pActor->IsPlayer())
			{
				CPlayer* pPlayer = static_cast<CPlayer*>(pActor);

				if (gEnv->bMultiplayer)
				{
					if (pPlayer->IsDead())
					{
						taggingSuccessful = false;
					}
				}
			}
			else
			{
				enemyTagged = g_pGame->GetAutoAimManager().SetTargetTagged(taggedEntity);
			}
		}

		if(taggingSuccessful)
		{
			if (!gEnv->bMultiplayer)
			{
				// Multiplayer handles this via RMI instead of locally here - via RequestTagEntity
				g_pGame->GetTacticalManager()->SetEntityTagged(taggedEntity, true);

				IActor *pClient = gEnv->pGame->GetIGameFramework()->GetClientActor();
				CPlayer *pClientPlayer = static_cast<CPlayer*>(pClient);
				if (pClientPlayer)
				{
					pClientPlayer->SendPerkEvent(EPE_VisorTag, &enemyTagged);
				}

				g_pGame->GetPersistantStats()->IncrementClientStats(EIPS_TaggedEntitiesSP);
			}

			SHUDEvent taggedEvent(eHUDEvent_OnEntityTagged);
			taggedEvent.AddData(SHUDEventData(static_cast<int>(taggedEntity)));
			CHUDEventDispatcher::CallEvent(taggedEvent);
		}
	}
}



void CHUD_Visor::UpdateTaggingProgress(const float frameTime)
{
	if(!m_bTagging)
	{
		return;
	}

	m_fTaggingTimeLeft = m_fTaggingTimeLeft-frameTime;
	if(m_fTaggingTimeLeft<=0.0f)
	{
		SHUDEvent completeEvent(eHUDEvent_OnTaggingComplete);
		completeEvent.AddData(SHUDEventData(static_cast<int>(m_currentTaggingEntity)));
		CHUDEventDispatcher::CallEvent(eHUDEvent_OnTaggingComplete);

		if (m_bTagging) // Possible for above event to be handled and scanning failed externally (i.e. CTacticalScanCompleteNode)
		{
			EndTagging();
		}

		return;
	}
}

void CHUD_Visor::OnRangeFinderChanged(const int range)
{
	if(m_range != range)
	{
		m_range = range;
		m_dirty |= CHUD_Visor::eDF_Range;
	}
}



void CHUD_Visor::SetSuitMode(int suitModeIdent, const char* suitMode)
{
	if (m_suitModeIdent != suitModeIdent)
	{
		m_suitMode = suitMode;
		m_suitModeIdent = static_cast<ENanoSuitMode>(suitModeIdent);
		m_dirty |= CHUD_Visor::eDF_SuitMode;
	}
}



void CHUD_Visor::SetVisorEnabled(bool enabled)
{
	ShowVignette(enabled);
	if(m_visorEnabled != enabled)
	{
		m_visorEnabled = enabled;
		m_dirty |= CHUD_Visor::eDF_SuitMode;
		if(enabled)
		{
			m_dirty |= CHUD_Visor::eDF_Range;
			if(!gEnv->bMultiplayer)
			{
				SHUDEventWrapper::SetInteractionMsg(eHIMT_HELPERHINT, HINTTEXT_VISORCLOSE, -1.0f, false, "nanosuit_visor", "crysis2_common");
			}

			if(!m_bScanning)
			{
				StartScanning(gEnv->bMultiplayer ? g_pGameCVars->pl_TacticalScanDurationMP : g_pGameCVars->pl_TacticalScanDuration);
			}

			if(!m_bTagging)
			{
				StartTagging(gEnv->bMultiplayer ? g_pGameCVars->pl_TacticalTaggingDurationMP : g_pGameCVars->pl_TacticalTaggingDuration);
			}
		}
		else
		{
			if(!gEnv->bMultiplayer)
			{
				SHUDEventWrapper::ClearInteractionMsg(eHIMT_HELPERHINT, HINTTEXT_VISORCLOSE);
			}

			SetFailedDelayedRescan(false);
			SetDelayScanResult(false);

			if(m_bScanning)
			{
				EndScanning(true);
			}

			if(m_bTagging)
			{
				EndTagging(true);
			}
		}
	}
}

void CHUD_Visor::ShowVignette(bool bShow)
{
	CHUD* pHud = g_pGame->GetHUD();
	if (pHud)
	{
		CHUDFader* pHUDFader = pHud->GetFader()->GetHUDFader(1);
		if (bShow)
		{
			pHUDFader->FadeOut(ColorF(0.f, 0.f, 0.f, 0.f), 0.5f, "Textures/UI2/visor_vignette.tif");
		}
		else
		{
			pHUDFader->FadeIn(ColorF(0.f, 0.f, 0.f, 0.f), 0.5f);
		}
	}
}

void CHUD_Visor::SetNextVVVTarget(const uint32 nextStep)
{
	const uint32 primarySize = m_activePrimaryVVVObjectives.size();
	const uint32 secondarySize = m_activeSecondaryVVVObjectives.size();
	EntityId nextTarget = 0;

	uint32 step = nextStep;

	if(step < primarySize)
	{
		nextTarget = m_activePrimaryVVVObjectives[step];
	}
	else
	{
		step -= primarySize;
		if(step < secondarySize)
		{
			nextTarget = m_activeSecondaryVVVObjectives[step];
		}
	}

	m_currentVVVStep = nextStep;

	SetVVVTarget(nextTarget);
}



void CHUD_Visor::SetVVVTarget(const EntityId target)
{
	CActor* pLocalActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
	if(pLocalActor)
	{
		pLocalActor->SetLookAtTargetId(target);
	}
}



void CHUD_Visor::ClearVVVTargets()
{
	m_activeSecondaryVVVObjectives.clear();
}



void CHUD_Visor::CenterEntityChanged(const EntityId entity)
{
	if(m_currentCenterEntity != entity)
	{
		m_currentCenterEntity = entity;

		SetFailedDelayedRescan(false);
		SetDelayScanResult(false);

		if(m_visorEnabled)
		{
			if (m_bScanning)
			{
				EndScanning(true);
			}

			if (m_bTagging)
			{
				EndTagging(true);
			}

			StartScanning(gEnv->bMultiplayer ? g_pGameCVars->pl_TacticalScanDurationMP : g_pGameCVars->pl_TacticalScanDuration);
			StartTagging(gEnv->bMultiplayer ? g_pGameCVars->pl_TacticalTaggingDurationMP : g_pGameCVars->pl_TacticalTaggingDuration);
		}
	}
}



void CHUD_Visor::SetAIAwareness(int level)
{
	if(m_aiAwareness != level)
	{
		m_aiAwareness = level;
		m_dirty |= CHUD_Visor::eDF_AIAwareness;
	}
}

void CHUD_Visor::ObjectiveChanged(const CHUDMissionObjective* pObjective)
{
	const bool isSecondary = pObjective->IsSecondary();
	const bool isActivated = pObjective->IsActivated();

	TObjectiveVector& objectives = isSecondary ? m_activeSecondaryVVVObjectives : m_activePrimaryVVVObjectives;

	EntityId trackedEntityId = pObjective->GetTrackedEntity();
	if(trackedEntityId)
	{
		if(isActivated)
		{
			stl::push_back_unique(objectives, trackedEntityId);
		}
		else
		{
			stl::find_and_erase(objectives, trackedEntityId);
		}
	}
}



void CHUD_Visor::UpdateSpeed()
{
	CPlayer* pPlayer = static_cast<CPlayer*>(gEnv->pGame->GetIGameFramework()->GetClientActor());

	if(!pPlayer)
		return;

	const float maxSpeed = 8.9f;
	const float frameScale = 21.0f;
	const int frameOffset = 1;

	//stuartm 20/01/10 I'm leaving this as flat speed for now, but we can easily change
	//it to accurately read off the true velocity using the code below
/*
	float playerSpeed = pPlayer->GetActorStats()->velocity.GetLengthSquared();

	if (playerSpeed > VEC_EPSILON)
	{
		playerSpeed = min(pPlayer->GetActorStats()->velocity.GetLength(), maxSpeed);
	}
*/

	float playerSpeed = min(pPlayer->GetActorStats()->speedFlat.Value(), maxSpeed);

	const int speedRounded = (int)((playerSpeed / maxSpeed) * frameScale) + frameOffset;

	if(m_speed != speedRounded)
	{
		m_speed = speedRounded;
		m_dirty |= CHUD_Visor::eDF_Speed;
	}
}



void CHUD_Visor::SetDelayScanResult(const bool bEnable)
{
	m_bDelayScanResult = bEnable;
}



void CHUD_Visor::SetFailedDelayedRescan(const bool bEnable)
{
	if (m_bUseFailedRescan == bEnable)
		return;

	m_bUseFailedRescan = bEnable;

	if (bEnable)
	{
		const CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
		CRY_ASSERT(pCvars != NULL);
		m_fFailedRescanTimer = pCvars->hud_visor_failedrescantime;
	}
}



//////////////////////////////////////////////////////////////////////////
