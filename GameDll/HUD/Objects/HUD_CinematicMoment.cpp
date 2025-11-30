/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2010.

-------------------------------------------------------------------------
History:
- 11:08:2010  Created by Jens Schöbel
- 07:10:2010	Modified to play USM videos by Oliver Jäpel

*************************************************************************/

#include "StdAfx.h"
#include "Actor.h"
#include "GameCVars.h"
#include "Game.h"

#include "HUD_CinematicMoment.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDStateManager.h"
#include "HUD/ScreenLayoutManager.h"
#include "HUD/HUDCVars.h"

static float DEFAULT_DEPTH_PS3 = 0.98f;
static float DEFAULT_DEPTH_XBOX = 0.93f;
static float DEFAULT_DEPTH_PC = 0.93f;

//////////////////////////////////////////////////////////////////////////
HUD_CinematicMoment::HUD_CinematicMoment()
: m_cinematicPlaneObject(NULL)
, m_flashplayer(NULL)
, m_hudStateAtPlayStart("")
, m_entityId(0)
, m_startPlaying(false)
, m_isPlaying(false)
, m_postReleaseUpdateTimer(0.0f)
{}

//////////////////////////////////////////////////////////////////////////
HUD_CinematicMoment::~HUD_CinematicMoment()
{
	SAFE_RELEASE(m_flashplayer);
}

//////////////////////////////////////////////////////////////////////////
void HUD_CinematicMoment::Init()
{
}

//////////////////////////////////////////////////////////////////////////
void HUD_CinematicMoment::PreDelete()
{
  if (m_entityId)
  {
    gEnv->pEntitySystem->RemoveEntity(m_entityId);
    m_entityId = 0;
  }

  HUD_FLASHOBJ_SAFERELEASE(m_cinematicPlaneObject);
}

//////////////////////////////////////////////////////////////////////////
void HUD_CinematicMoment::Update(float frameTime)
{
  if ( m_startPlaying )
  {
    if ( m_flashplayer )
    {
      if(m_flashplayer->IsAvailable("playCinematic"))
      {
        m_flashplayer->Invoke0("playCinematic"); 
      }

      if(m_flashplayer->IsAvailable("vPlay"))
      {
        m_flashplayer->Invoke0("vPlay"); 
      }
    }
    m_startPlaying = false;
  }

	if(m_flashplayer)
	{

		float timer = m_postReleaseUpdateTimer;
		if(timer > 0.0f) //we have a flashplayer, which we need to keep updating for some time to release the movie correctly
		{
			timer -= frameTime;
			if(timer < 0.0f)
			{
				SAFE_RELEASE(m_flashplayer);
			}
			m_postReleaseUpdateTimer = timer;
		}
	}
		
	if(m_flashplayer)
	{
		const bool isPaused = gEnv->pSystem->IsPaused();
		if (isPaused != m_flashplayer->IsPaused())
			m_flashplayer->Pause(isPaused);

		IFlashPlayer* pPlayer = m_flashplayer;
		HUD_PIXMARKER("Advance_%s", pPlayer->GetFilePath());
		pPlayer->Advance(frameTime);
		HUD_PIXMARKER("AdvanceEND_%s", pPlayer->GetFilePath());

		HUD_PIXMARKER("RenderLockless_%s", pPlayer->GetFilePath());
		pPlayer->RenderRecordLockless();
		HUD_PIXMARKER("RenderLocklessEND_%s", pPlayer->GetFilePath());
	}
}

//////////////////////////////////////////////////////////////////////////
void HUD_CinematicMoment::OnHUDEvent(const SHUDEvent& evt)
{
  switch (evt.eventType)
  {
  case eHUDEvent_OnCinematicPlay:
    EventPlayCinematic( (evt.GetData(0)).GetInt() );
    break;
  case eHUDEvent_OnCinematicStop:
    EventStopCinematic();
    break;
  case eHUDEvent_OnViewUpdate :
    {
      const CCamera* pCamera = static_cast<const CCamera *>(evt.GetData(0).GetPtr());
      const SViewParams* pViewParams = static_cast<const SViewParams *>(evt.GetData(1).GetPtr());
      if(pCamera)
      {
        UpdateView(pCamera);
      }
      else if(pViewParams)
      {
        UpdateView(pViewParams);
      }
    }
    break;
  default:
    break;
  }
}

//////////////////////////////////////////////////////////////////////////
void HUD_CinematicMoment::EventPlayCinematic( int cID )
{
  const char* cgfName = "objects/hud/USM_Player800x512.cgf";
  const char* usmName = "";
  switch (cID)
  {
  case 0:
    usmName = "/Videos/CinematicHud/Spore1_survivesForUsm.usm";
    break;
  case 1:
    usmName = "/Videos/CinematicHud/Spore2_recoversForUsm.usm";
    break;
  case 2:
    usmName = "/Videos/CinematicHud/spore3_defendForUsm.usm";
    break;
  case 3:
    usmName = "/Videos/CinematicHud/Spore4_finalForUsm.usm";
    break;
  case 4:
    cgfName = "objects/hud/hud_bootup.cgf";
    break;
  case 5:
    usmName = "/Videos/CinematicHud/Spore4_final2ForUsm.usm";
    break;
  case 6:
    usmName = "/Videos/CinematicHud/cradleboot.usm";
    break;
  case 7:
    usmName = "/Videos/CinematicHud/hargreavehackingsuit.usm";
    break;
  case 8:
    usmName = "/Videos/CinematicHud/gouldhackingsuit.usm";
    break;
  case 9:
    usmName = "/Videos/CinematicHud/reserved.usm";
    break;
  default:
    return;
  }

  SafeReleaseCurrentEntity();

	if(m_isPlaying || m_postReleaseUpdateTimer > 0.0f)
	{
		SAFE_RELEASE(m_flashplayer);
		m_postReleaseUpdateTimer = 0.0f;
	}

  IEntity* pCgfEntity = NULL;
  pCgfEntity = CHUDUtils::SpawnCgf( "CinematicPlane", cgfName, false );
  if( pCgfEntity )
  {
    m_entityId = pCgfEntity->GetId();
    m_flashplayer = CHUDUtils::GetFlashPlayerFromCgfMaterial(pCgfEntity);

		if(m_flashplayer)
		{
			m_flashplayer->AddRef();
		}

    if( m_flashplayer && m_flashplayer->IsAvailable("setMoviePath") )
    {
      m_flashplayer->Invoke1("setMoviePath",usmName); 
    }
  }
  else
  {
    HUDWarning( "HUD: Failed to load/find/spawn 3D HUDAsset Cgf 'CinematicMoment' at path '%s'.", cgfName );
    return;
  }

  m_startPlaying = true;
  if ( !m_isPlaying )
  {
    m_isPlaying = true;
		CHUDStateManager* stateMNG = g_pGame->GetHUD()->GetStateManager();
		const CHUDStateManager::TStateName& hudState = stateMNG->GetActiveStateName( );
    m_hudStateAtPlayStart = hudState.c_str();
    g_pGame->GetHUD()->ActivateState("sp_cutscene");
  }
}

//////////////////////////////////////////////////////////////////////////
void HUD_CinematicMoment::EventStopCinematic()
{
  m_isPlaying = false;
  SafeReleaseCurrentEntity();
	m_postReleaseUpdateTimer = 0.5f;
  g_pGame->GetHUD()->ActivateState(m_hudStateAtPlayStart.c_str());
}

//////////////////////////////////////////////////////////////////////////
void HUD_CinematicMoment::UpdateView(const CCamera *pCamera)
{
  Matrix34 camMat = pCamera->GetMatrix();

  UpdateView(camMat.GetTranslation(), (Quat)camMat, pCamera->GetFov());
}

//////////////////////////////////////////////////////////////////////////
void HUD_CinematicMoment::UpdateView(const SViewParams *pViewParams)
{
  UpdateView(pViewParams->position, pViewParams->rotation, pViewParams->fov);
}

//////////////////////////////////////////////////////////////////////////
void HUD_CinematicMoment::UpdateView(Vec3 viewPosition, const Quat& viewRotation, const float fov)
{
  if(m_entityId == 0)
    return;

  CActor* pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
  if(!pActor)
    return;

  const QuatT& cameraTran = pActor->GetCameraTran();
  const QuatT& hudTran = pActor->GetHUDTran();

  const Quat& cameraRotation = cameraTran.q;

  Quat deltaHudRotation = cameraRotation.GetInverted() * hudTran.q;
  if(g_pGameCVars->cl_bobHud > 0.0f)
  {
    deltaHudRotation.w *= (float)__fres(g_pGameCVars->cl_bobHud);

    // Avoid divide by 0  
    if (!(fabs(deltaHudRotation.w) < FLT_EPSILON)) // IsValid() doesn't catch it
    {
      deltaHudRotation.Normalize();
    }
  }
  else
  {
    deltaHudRotation.SetIdentity();
  }
  Quat clientRotation = viewRotation * deltaHudRotation;

  Vec3 deltaPosition = hudTran.t - cameraTran.t;
	Vec3 entityPos = deltaPosition;

  const Vec3 forward(clientRotation.GetColumn1());

	// Allow overscanBorders to control safe zones
	float viewDepth = 1.0f;
	CHUD* pHud = g_pGame->GetHUD();
	const CHUDCVars* pHudCVars = pHud ? pHud->GetCVars() : NULL;
	if(pHudCVars)
	{
		viewDepth = pHudCVars->hud_overscanBorder_defaultDepth;
		if(gEnv->pRenderer)
		{
			Vec2 overscanBorders = Vec2(0.0f,0.0f);
			gEnv->pRenderer->EF_Query(EFQ_OverscanBorders, overscanBorders);
			viewDepth += (pHudCVars->hud_overscanBorder_depthScale * overscanBorders.y);
		}
	}
	entityPos += forward*viewDepth;

  IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_entityId);
  if(!pEntity)
    return;
	
	const int slotIndex = 0;
	uint32 slotFlags = pEntity->GetSlotFlags(slotIndex);

	if(pHudCVars && pHudCVars->hud_renderInNearest)
	{
		// Set camera space position
		pEntity->SetSlotCameraSpacePos(slotIndex,entityPos);
		slotFlags |= ENTITY_SLOT_RENDER_NEAREST;
	}
	else
	{
		slotFlags &= ~ENTITY_SLOT_RENDER_NEAREST;
	}

	pEntity->SetSlotFlags(slotIndex,slotFlags);

	// Transform into world space
	entityPos += viewPosition;

  pEntity->SetPos(entityPos);
  pEntity->SetRotation(clientRotation);
	
//<HACK>
  // The game would also work without this hack
  // small hack to avoid clipping on a non 16:9 resolution
  // For proper implementatin rather set the position by taking the FOV into account
  // 16 / 9 = 1.77777
  const CCamera& camera = gEnv->pRenderer->GetCamera();
  float ratio = camera.GetProjRatio();
  if ( ratio < 1.77777f ) {
    pEntity->SetScale( Vec3( ratio / 1.77777f) );
  }
//<HACK>
}

//////////////////////////////////////////////////////////////////////////
void HUD_CinematicMoment::SafeReleaseCurrentEntity()
{
	if( m_flashplayer && m_flashplayer->IsAvailable("vStop") )
	{
		m_flashplayer->Invoke0("vStop");
		m_flashplayer->Advance(0.1f);
	}
	if (m_entityId)
	{
		gEnv->pEntitySystem->RemoveEntity(m_entityId);
		m_entityId = 0;
	}
}

