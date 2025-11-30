#include "StdAfx.h"
#include "HUDAsset_CGF.h"

#include "HUD.h"
#include "Flash/Flash.h"
#include "../FrontEnd/FlashFrontEnd.h"

#include "HUD/HUDCVars.h"
#include "GameCVars.h"
#include "HUD/HUDDefines.h"
#include "HUD/HUDObjectManager.h"
#include "HUD/HUDUtils.h"

#include "Graphics/2DRenderUtils.h"
#include "Utility/CryWatch.h"
#include "Actor.h"

#include <GameXmlParamReader.h>

//////////////////////////////////////////////////////////////////////////

#define SAFE_REMOVE_ENTITY(p)			{ if(p) { gEnv->pEntitySystem->RemoveEntity(p);	(p)=0; } }

//Screen width and height in which the 3D asset is full screen without offsets
static float DEFAULT_WIDTH = 1190.0f;
static float DEFAULT_HEIGHT = 720.0f;
static float X_OFFSET_MODIFIER = 0.58f;

//////////////////////////////////////////////////////////////////////////

CHUDAsset_CgfFlash::CHUDAsset_CgfFlash()
: CFlashAsset(NULL)
, m_mainObject(NULL)
, m_entityId(0)
, m_position(eHUDPosition_Invalid)
, m_offset3D(0.0f)
, m_fPosScaleRightOffset(0.0f)
, m_fPosScaleUpOffset(0.0f)
, m_frameLastUpdate(0)
, m_snapToCameraPosition(true)
, m_visible(true)
, m_noFlashObjectPath(false)
#if ENABLE_HUD_EXTRA_DEBUG
, m_prevViewPos(ZERO)
#endif
{
	CHUDEventDispatcher::AddHUDEventListener(this, "OnViewUpdate" );
	CHUDEventDispatcher::AddHUDEventListener(this, "OnResolutionChange" );
	CHUDEventDispatcher::AddHUDEventListener(this, "HUDSnapToCamera" );
}

CHUDAsset_CgfFlash::~CHUDAsset_CgfFlash()
{
	assert(m_mainObject==NULL);
	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_entityId);
	if(pEntity)
	{
		pEntity->ClearFlags(ENTITY_FLAG_UNREMOVABLE);
	}

	SAFE_REMOVE_ENTITY(m_entityId);
	CHUDEventDispatcher::RemoveHUDEventListener(this);
	SAFE_RELEASE( m_pPlayer );
}

void CHUDAsset_CgfFlash::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_mainObject);
}

void CHUDAsset_CgfFlash::SetPath(const string& path)
{
	// Load/spawn the 
}

void CHUDAsset_CgfFlash::SetVisible( const bool show, const bool force )
{
	const bool shouldShow = show && g_pGame->GetHUD()->ShouldShowHUD();

	if( m_visible != shouldShow || force )
	{
		SetEntityVisible(shouldShow, force);

		if(m_mainObject)
		{
			const bool ok = m_mainObject->SetVisible(shouldShow);
			assert(ok);
		}
#if ENABLE_HUD_EXTRA_DEBUG
		if(!m_noFlashObjectPath && (!m_mainObject || m_mainObject==FlashUtils::GetNullFlashVariableObject()))
		{
			HUDWarning( "m_mainObject is invalid! '%s' : '%s' : '%s'", m_cgfSpawnName.c_str(), m_cgfFilePath.c_str(), m_flashpath.c_str() );
		}
#endif //ENABLE_HUD_EXTRA_DEBUG

		m_visible = shouldShow;
	}
	//m_vPrevPos = g_pGame->GetIGameFramework()->GetClientActor()->GetEntity()->GetPos();
}

void CHUDAsset_CgfFlash::SetEntityVisible(const bool show, const bool force )
{
	const bool shouldShow = show && g_pGame->GetHUD()->ShouldShowHUD();

	if( m_visible != shouldShow || force)
	{
		if(IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_entityId))
		{
			pEntity->Hide( !shouldShow );
			assert(pEntity->IsHidden()==!shouldShow);
		}
		else
		{
#if ENABLE_HUD_EXTRA_DEBUG
			HUDWarning( "unable to find entity '%s' : '%s'", m_cgfSpawnName.c_str(), m_cgfFilePath.c_str() );
#endif //ENABLE_HUD_EXTRA_DEBUG
		}
		m_visible = shouldShow;
	}
}

void CHUDAsset_CgfFlash::Init( const char* cgfSpawnName, const char* cgfFilePathSz, const XmlNodeRef asset )
{
	string cgfFilePath(cgfFilePathSz);
	if( gEnv->bMultiplayer && (g_pGame->GetHUD()->GetCVars()->hud_mpHasOwnAssets>0) )
	{
		const int len = cgfFilePath.length();

		const char* str = cgfFilePath.c_str();

		int lastSlash=len;
		do
		{
			lastSlash--;
		}
		while(lastSlash>0 && (str[lastSlash]!='/' && str[lastSlash]!='\\') );

		assert( lastSlash>0 );
		assert( lastSlash<len );
		assert( str[lastSlash] == '/' || str[lastSlash] == '\\' );

		// lets not bake in cw2 into the cgf filenames anymore. Use GAME filtering inside HUDObjects_sp.xml
#if ENABLE_HUD_EXTRA_DEBUG
		if( !(str[lastSlash+1]=='c' && cgfFilePathSz[lastSlash+2]=='w' && cgfFilePathSz[lastSlash+3]=='2' && cgfFilePathSz[lastSlash+4]=='_') &&
			  !(str[lastSlash+1]=='c' && cgfFilePathSz[lastSlash+2]=='w' && cgfFilePathSz[lastSlash+3]=='3' && cgfFilePathSz[lastSlash+4]=='_') )
		{
			HUDWarning("Found a HUD CGF asset in mp that doesn't have a cw2_ or cw3_ prefix. This asset needs fixing. asset=%s; path=%s", cgfSpawnName, cgfFilePathSz);
		}
#endif
	}

	bool bMakeUnremovable = false;
	CHUDCVars* pCVars = g_pGame->GetHUD()->GetCVars();
	if(pCVars && (pCVars->hud_dontdestroyonrespawn == 1))
	{
		bMakeUnremovable = true;
	}

  IEntity* pCgfEntity = CHUDUtils::SpawnCgf( cgfSpawnName, cgfFilePath.c_str(), false, true, bMakeUnremovable );
	if( pCgfEntity )
	{
		m_entityId = pCgfEntity->GetId();
	}
	else
	{
		HUDWarning( "HUD: Failed to load/find/spawn 3D HUDAsset Cgf '%s' at path '%s'.", cgfSpawnName, cgfFilePath.c_str() );
		return;
	}

  IFlashPlayer* pPlayer = CHUDUtils::GetFlashPlayerFromCgfMaterial( pCgfEntity, true );
	if (pPlayer)
	{
		SetLoaded(true);
	}
	else
	{
		// If flash player doesn't exist, use the s_pHUDAssetNULL Flash Player - If no flash player, then 
		// the render element doesn't get passed to the renderer - Needed for non-flash hud render elements
		pPlayer = CHUD::s_pHUDAssetNULL->GetFlashPlayer();
	}

	CGameXmlParamReader assetReader(asset);

	if( const XmlNodeRef pos = assetReader.FindFilteredChild("Position") )
	{
		const char* szEnumHudPosition = pos->getAttr("pos3d");

		AUTOENUM_BUILDNAMEARRAY( szEnumHudPositionNames, AEHUDPositionList );

		int iHudPosition = eHUDPosition_Invalid;
		if( !AutoEnum_GetEnumValFromString( szEnumHudPosition, szEnumHudPositionNames, eHUDPosition_NumPositions, &iHudPosition ) )
		{
			HUDWarning( "[HUD] 3D HUDAsset failed to find a match for the postion offset value '%s' for CGF asset '%s' at path '%s'!", szEnumHudPosition, cgfSpawnName, cgfFilePath.c_str() );
			return;
		}
		m_position = (EHUDPosition)iHudPosition;
	}

	const XmlNodeRef noFlashObjectPath = assetReader.FindFilteredChild("NoFlashObjectPath");
	if(!noFlashObjectPath)
	{
	if( const XmlNodeRef flashObjectPathXml = assetReader.FindFilteredChild("FlashObjectPath") )
	{
		const char* flashpath = flashObjectPathXml->getAttr("path");
		m_flashpath = flashpath;
		InitFlashObjects(pPlayer, flashpath);

		m_mainObject->SetVisible(m_visible);
	}
	else
	{
		HUDWarning( "[HUD] 3D HUDAsset failed to find a 'FlashObjectPath' for the HUD CGf '%s' at %s!", cgfSpawnName, cgfFilePath.c_str());
		return;
	}
	}
	else
	{
		m_noFlashObjectPath = true;
	}

	CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();

	// pPlayer->AddRef(); Don't need to add ref when GetFlashPlayerFromCgfMaterial gets a temporary ptr since already added
	pPlayer->SetBackgroundAlpha(0.0f);
	m_pPlayer = pPlayer;
#if ENABLE_HUD_EXTRA_DEBUG
	m_cgfSpawnName = cgfSpawnName;
	m_cgfFilePath = cgfFilePath;
#endif //ENABLE_HUD_EXTRA_DEBUG

	SetVisible( false );
	return;
}

void CHUDAsset_CgfFlash::OnHUDEvent(const SHUDEvent& event)
{
	switch(event.eventType)
	{
	case eHUDEvent_OnViewUpdate :
		{
			if(m_visible)
			{
				const int curFrameId = gEnv->pRenderer->GetFrameID(false);
				if(curFrameId>m_frameLastUpdate)
				{
					m_frameLastUpdate = curFrameId;

					CActor* pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
					const CCamera* pCamera = static_cast<const CCamera *>(event.GetData(0).GetPtr());
					const SViewParams* pViewParams = static_cast<const SViewParams *>(event.GetData(1).GetPtr());
					if(pActor)
					{
						if(pCamera)
						{
							UpdateView(pActor, pCamera);
						}
						else if(pViewParams)
						{
							UpdateView(pActor, pViewParams);
						}
					}
				}
#if ENABLE_HUD_EXTRA_DEBUG
				else
				{
					HUDWarning( "CGF has already been updated this frame");
				}
#endif // ENABLE_HUD_EXTRA_DEBUG
			}
		}
		break;
	case eHUDEvent_HUDSnapToCamera:
		{
			SnapToCameraPosition();
		}
		break;
	case eHUDEvent_OnResolutionChange:
		{
			// set up 3D offset for HUD
			float canvasWidth =	event.GetData(0).GetFloat();
			const float canvasHeight = event.GetData(1).GetFloat();

			if(gEnv->bMultiplayer)
			{
				const float aspect169 = 16.0f/9.0f;
				const float widthIf169 = canvasHeight*aspect169;
				canvasWidth = MIN(canvasWidth, widthIf169) * g_pGame->GetCVars()->hud_canvas_width_adjustment;
			}

			const float relWidth = ( DEFAULT_HEIGHT * __fres(canvasHeight) ) * canvasWidth;
			m_offset3D = ( (relWidth*__fres(DEFAULT_WIDTH)) - 1.0f ) * X_OFFSET_MODIFIER;

			// set up viewport
			const float backbufferWidth =	event.GetData(2).GetFloat();
			const float backbufferHeight = event.GetData(3).GetFloat();
			const int iBackbufferWidth =	event.GetData(4).GetInt();
			const int iBackbufferHeight = event.GetData(5).GetInt();

			//const float backbufferAspectRatio = event.GetData(6).GetFloat();

			const int iPlayerWidth = m_pPlayer->GetWidth();
			const int iPlayerHeight = m_pPlayer->GetHeight();
			const float playerWidth = (float)iPlayerWidth;
			const float playerHeight = (float)iPlayerHeight;

			const int newWidth = min(iPlayerWidth, iBackbufferWidth);
			const int newHeight = min(iPlayerHeight, iBackbufferHeight);

			const float ar = (playerWidth * __fres((float)newWidth)) * ((float)newHeight * __fres(playerHeight));

			m_pPlayer->SetViewport(0, 0, newWidth, newHeight, ar);//, backbufferAspectRatio);
			m_pPlayer->SetScissorRect(0, 0, newWidth, newHeight);
			m_pPlayer->SetBackgroundAlpha(0.0f);
		}
		break;
	default :
		HUDWarning( "HUD: Unhandled event type in CGF!");
		break;
	}
}

bool CHUDAsset_CgfFlash::LoadOnDemand(IFlashPlayer* pReplacementPlayer, const bool bForceWithoutFlag)
{
	CRY_ASSERT(pReplacementPlayer);
	if (pReplacementPlayer && !m_loaded)
	{
		// Remove null objects
		PreDelete();

		CFlashAsset::LoadOnDemand(pReplacementPlayer, bForceWithoutFlag);

		// Assign data from pReplacementPlayer which is new flash player for the asset being loaded
		InitFlashObjects(pReplacementPlayer, m_flashpath); // Load the objects again

		return true;
	}

	return false;
}

bool CHUDAsset_CgfFlash::UnloadOnDemand(IFlashPlayer* pReplacementPlayer, const bool bForceWithoutFlag)
{
	CRY_ASSERT(pReplacementPlayer);
	if (pReplacementPlayer && m_loaded)
	{
		// Remove flash data
		PreDelete();

		CFlashAsset::UnloadOnDemand(pReplacementPlayer, bForceWithoutFlag);

		// Assign data from pReplacementPlayer which is new dummy flash player for the asset being loaded so it can be matched to the asset
		InitFlashObjects(pReplacementPlayer, m_flashpath);

		return true;
	}

	return false;
}

// 3D assets need to advance and render lockless.
void CHUDAsset_CgfFlash::ManagerAdvanceAndRender(const float deltaFTime, CHUDObjectManager* pObjectManager)
{
	IFlashPlayer* pPlayer = m_pPlayer;

	if( !pObjectManager->FlashPlayerAlreadyRenderedThisFrame(pPlayer) && !g_pGame->GetFlashFrontEnd()->IsFlashRenderingDuringLoad() )
	{
		HUD_PIXMARKER("Advance_%s", pPlayer->GetFilePath());
		pPlayer->Advance(deltaFTime);
		HUD_PIXMARKER("AdvanceEND_%s", pPlayer->GetFilePath());
		
		HUD_PIXMARKER("RenderLockless_%s", pPlayer->GetFilePath());
		pPlayer->RenderRecordLockless();
		HUD_PIXMARKER("RenderLocklessEND_%s", pPlayer->GetFilePath());

		pPlayer->ResetDirtyFlags();
	}
}

#if ENABLE_HUD_EXTRA_DEBUG
void CHUDAsset_CgfFlash::DebugDraw( void )
{
	if(IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_entityId))
	{
		assert(pEntity->IsHidden()==!m_visible);
	}
	CryWatch("$5CGF$o : '%s' : '%s' : '%s' : '%s'", m_cgfSpawnName.c_str(), m_cgfFilePath.c_str(), m_flashpath.c_str(), m_visible?"VIS":"INVIS" );
}
#endif //ENABLE_HUD_EXTRA_DEBUG

void CHUDAsset_CgfFlash::UpdateView(CActor* pActor, const CCamera *pCamera)
{
	Matrix34 camMat = pCamera->GetMatrix();

	UpdateView(pActor, camMat.GetTranslation(), (Quat)camMat, pCamera->GetFov());
}

void CHUDAsset_CgfFlash::UpdateView(CActor* pActor, const SViewParams *pViewParams)
{
	UpdateView(pActor, pViewParams->position, pViewParams->rotation, pViewParams->fov);
}

void CHUDAsset_CgfFlash::UpdateView(CActor* pActor, Vec3 viewPosition, const Quat& viewRotation, const float fov)
{
	const CHUDCVars* hudCVars = g_pGame->GetHUD()->GetCVars();

#if ENABLE_HUD_EXTRA_DEBUG
	if(hudCVars->hud_detach && !hudCVars->hud_renderInNearest)
		return;
#endif

	const QuatT& cameraTran = pActor->GetCameraTran();
	const QuatT& hudTran = pActor->GetHUDTran();

	const Quat& cameraRotation = cameraTran.q;
	const Quat& hudRotation = hudTran.q;
	Quat deltaHudRotation = cameraRotation.GetInverted() * hudRotation;

	Vec3 cameraPosition = cameraTran.t;
	Vec3 hudPosition = hudTran.t;
	Vec3 deltaPosition = hudPosition - cameraPosition;

	if(g_pGameCVars->cl_bobHud > 0.0f && !pActor->IsDead())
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
	Vec3 posVec = deltaPosition;

	const Vec3 forward(clientRotation.GetColumn1());
	const Vec3 up(clientRotation.GetColumn2());
	const Vec3 right(-(up % forward));

	const Vec3 offsetX = right * m_offset3D;

	ScreenLayoutManager* pLayoutMgr = g_pGame->GetHUD()->GetLayoutManager();
	EHUDSafeAreaID safeZoneId = pLayoutMgr->GetCurSafeAreaId();

	float offsetScale = 1.0f;
	if(fov > 0.0f)
	{
		offsetScale = (hudCVars->hud_cgf_positionScaleFOV * __fres(fov)) + hudCVars->hud_cgf_positionBase;
	}

	// Allow overscanBorders to control safe zones
	Vec2 overscanBorders = ZERO;
	if(gEnv->pRenderer)
	{	
		 gEnv->pRenderer->EF_Query(EFQ_OverscanBorders, overscanBorders);
	}
	const float viewDepth = hudCVars->hud_overscanBorder_defaultDepth + (hudCVars->hud_overscanBorder_depthScale * overscanBorders.y);
	posVec += forward*viewDepth*offsetScale;

	posVec += (up * (hudCVars->hud_cgf_positionUpScale + m_fPosScaleUpOffset));
	posVec += (right * (hudCVars->hud_cgf_positionRightScale + m_fPosScaleRightOffset));
	Vec3 viewPositionBack(posVec + forward*0.001f);

	{
		if(m_entityId == 0)
			return;

		IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_entityId);
		if(!pEntity)
			return;

		if (!m_visible != pEntity->IsHidden())
		{
			pEntity->Hide(!m_visible);
		}

		switch(m_position)
		{
		case eHUDPosition_left_front:
			posVec -= offsetX;
			break;
		case eHUDPosition_right_front:
			posVec += offsetX;
			break;
		case eHUDPosition_left_back:
			posVec = viewPositionBack - offsetX;
			break;
		case eHUDPosition_right_back:
			posVec = viewPositionBack + offsetX;
			break;
		case eHUDPosition_center_back:
			posVec = viewPositionBack;
			break;
		}

#if ENABLE_HUD_EXTRA_DEBUG
		// hud_detach
		if(hudCVars->hud_renderInNearest && hudCVars->hud_detach)
		{
			const bool relToParent = true;
			const int slotIndex = 0;
			const Matrix34 slotLocalTM = pEntity->GetSlotLocalTM(slotIndex,relToParent);
			posVec = slotLocalTM.GetTranslation();
			clientRotation = pEntity->GetWorldRotation();

			Vec3 viewPosStep = viewPosition - m_prevViewPos;
			posVec -= viewPosStep;
		}
		m_prevViewPos = viewPosition;
#endif

		const int slotIndex = 0;
		uint32 slotFlags = pEntity->GetSlotFlags(slotIndex);

		if(hudCVars->hud_renderInNearest)
		{
			// Set camera space pos
			pEntity->SetSlotCameraSpacePos(slotIndex,posVec);
			slotFlags |= ENTITY_SLOT_RENDER_NEAREST;
		}
		else
		{
			slotFlags &= ~ENTITY_SLOT_RENDER_NEAREST;
		}

		pEntity->SetSlotFlags(slotIndex,slotFlags);

		// Transform into world space
		posVec += viewPosition;

		pEntity->SetPosRotScale(posVec, clientRotation, pEntity->GetScale(), ENTITY_XFORM_NO_SEND_TO_ENTITY_SYSTEM);
	}
}

void CHUDAsset_CgfFlash::SnapToCameraPosition()
{
	m_snapToCameraPosition = true;
}

void CHUDAsset_CgfFlash::InitFlashObjects(IFlashPlayer* pPlayer, const char* szRootObjectPath)
{
	if( !szRootObjectPath || !strlen(szRootObjectPath) || !pPlayer->GetFilePath() || !strlen(pPlayer->GetFilePath()) )
	{
		m_mainObject = FlashUtils::GetNullFlashVariableObject();
	}
	else
	{
		HUD_FLASHPLAYER_FLASHVAROBJ_REG(pPlayer, szRootObjectPath, m_mainObject);
	}
	m_mainObject->SetVisible(false);
}
