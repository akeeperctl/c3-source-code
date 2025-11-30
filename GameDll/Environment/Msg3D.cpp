/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2012.
-------------------------------------------------------------------------

Description: 3D msg which can handle input parsing

-------------------------------------------------------------------------
History:
- 09:07:2012: Created by Dean Claassen

*************************************************************************/

#include "StdAfx.h"
#include "Msg3D.h"

#include "EntityUtility/EntityScriptCalls.h"
#include "HUD/HUDUtils.h"
#include <GameObjects/GameObject.h>
#include "GameCache.h"
#include "../SShootHelper.h"
#include "../WeaponSystem.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontendUtils.h"

#define MSG3D_MODEL_NORMAL_SLOT			0
#define MSG3D_MODEL_NORMAL								"Objects/default/primitive_box.cgf"
#define MSG3D_FLASHOBJECT_ROOT						"_root"

#define MSG3D_TRIGGER_BOX									Vec3(5.0f, 5.0f, 3.0f)

//////////////////////////////////////////////////////////////////////////

namespace M3D
{
	void RegisterEvents( IGameObjectExtension& goExt, IGameObject& gameObject )
	{
		gameObject.UnRegisterExtForEvents( &goExt, NULL, 0 );
		const int iScriptEventID = eGFE_ScriptEvent;
		gameObject.RegisterExtForEvents( &goExt, &iScriptEventID, 1 );
	}
}

//////////////////////////////////////////////////////////////////////////

DEFINE_STATE_MACHINE( CMsg3D, Behavior );

CMsg3D::CMsg3D()
: m_msgLocalized(L"")
, m_msg("")
, m_pFlashPlayer(NULL)
, m_pFlashObjectRoot(NULL)
, m_vAreaTriggerBox(MSG3D_TRIGGER_BOX)
, m_fShowDuration(-1.0f)
, m_fFadeInTime(-1.0f)
, m_fFadeOutTime(-1.0f)
, m_fTypeWriterTime(0.5f)
, m_iCurrentVisibleSlot(-1)
, m_bEntityVisible(false)
, m_bAlwaysFacing(false)
, m_bStartShowing(true)
, m_bUseTypeWriterEffect(false)
, m_bUseAreaTrigger(false)
{
}

CMsg3D::~CMsg3D()
{
	StateMachineReleaseBehavior();
	DeinitFlashResources();
}

bool CMsg3D::Init( IGameObject * pGameObject )
{
	SetGameObject( pGameObject );

	return true;
}

void CMsg3D::PostInit( IGameObject * pGameObject )
{
	M3D::RegisterEvents( *this, *pGameObject );

	StateMachineInitBehavior();

	Reset( !gEnv->IsEditor() );
}

bool CMsg3D::ReloadExtension( IGameObject * pGameObject, const SEntitySpawnParams &params )
{
	ResetGameObject();
	M3D::RegisterEvents( *this, *pGameObject );

	CRY_ASSERT_MESSAGE( false, "CMsg3D::ReloadExtension not implemented" );

	return false;
}

bool CMsg3D::GetEntityPoolSignature( TSerialize signature )
{
	CRY_ASSERT_MESSAGE( false, "CMsg3D::GetEntityPoolSignature not implemented" );

	return true;
}

void CMsg3D::Release()
{
	delete this;
}

void CMsg3D::FullSerialize( TSerialize serializer )
{
	if (serializer.IsReading())
	{
		string msg("");
		serializer.Value( "msg", msg );

		UpdateMsg( msg.c_str() );
	}
	else
	{
		string msg = m_msg;
		serializer.Value( "msg", msg );
	}

	StateMachineSerializeBehavior( SStateEventSerialize(serializer) );
}

void CMsg3D::Update( SEntityUpdateContext& ctx, int slot )
{
	// Render for the editor area trigger box
	#if !defined(_RELEASE)
		if ( m_bUseAreaTrigger && gEnv->IsEditing() )
		{
			IEntity* pEntity = GetEntity();
			CRY_ASSERT( pEntity );
			AABB localBounds;
			localBounds.min = -m_vAreaTriggerBox;
			localBounds.max =  m_vAreaTriggerBox;
			Matrix34	worldTM = pEntity->GetWorldTM();
			ColorB drawColor(255,0,0,255);
			gEnv->pRenderer->GetIRenderAuxGeom()->DrawAABB(localBounds, worldTM, false, drawColor, eBBD_Faceted);
		}
	#endif //!defined(_RELEASE)

	if ( m_bAlwaysFacing )
	{
		CCamera& camera = gEnv->pSystem->GetViewCamera();

		IEntity* pEntity = GetEntity();
		CRY_ASSERT( pEntity );
		Vec3 vDir = camera.GetPosition() - pEntity->GetWorldPos();
		Vec2 vDirXZ(vDir);
		vDirXZ = vDirXZ.rot90ccw();

		vDir.x = vDirXZ.x;
		vDir.y = vDirXZ.y;
		vDir.z = 0.0f;
		vDir.Normalize();

		const Quat dirRotation = Quat::CreateRotationVDir( vDir );
		
		if (dirRotation.IsValid())
		{
			pEntity->SetRotation( dirRotation );
		}

		//gEnv->pRenderer->GetIRenderAuxGeom()->DrawLine(pEntity->GetWorldPos(), ColorB(255, 255, 0), (pEntity->GetWorldPos() + vDir*10.0f), ColorB(255, 255, 0));
	}

	// Send update event which is used for fadein,fadeout,typing
	SMsg3DUpdateEvent updateEvent( ctx );
	StateMachineHandleEventBehavior( updateEvent );
}

void CMsg3D::HandleEvent( const SGameObjectEvent& gameObjectEvent )
{
	const uint32 eventId = gameObjectEvent.event;
	void* pParam = gameObjectEvent.param;
	if ( (eventId == eGFE_ScriptEvent) && (pParam != NULL) )
	{
		const char* szEventName = static_cast<const char*>( pParam );
		if ( strcmp(szEventName, "UpdateMsgFromProperties") == 0 )
		{
			Reset(false);
		}
		else if ( strcmp(szEventName, "StartShowing") == 0 )
		{
			StateMachineHandleEventBehavior( SStateEvent( STATE_EVENT_MSG3D_STARTSHOWING ) );
		}
		else if ( strcmp(szEventName, "StopShowing") == 0 )
		{
			StateMachineHandleEventBehavior( SStateEvent( STATE_EVENT_MSG3D_STOPSHOWING ) );
		}
		else
		{
			// Message is combined with ChangeMsg_%s
			CryFixedStringT<128> tempStr = szEventName;
			const string::size_type strLen = tempStr.length();
			string::size_type pos = tempStr.find_first_not_of( "ChangeMsg_" );
			if ( pos != string::npos )
			{
				const char* szMsg = tempStr.substr( pos, tempStr.length() - pos ).c_str();
				UpdateMsg( szMsg );
			}
		}
	}
}

void CMsg3D::ProcessEvent( SEntityEvent& entityEvent )
{
	switch( entityEvent.event )
	{
	case ENTITY_EVENT_RESET:
		{
			const bool bEnteringGameMode = ( entityEvent.nParam[ 0 ] == 1 );
			Reset( bEnteringGameMode );
		}
		break;
	case ENTITY_EVENT_UNHIDE:
		{
			StateMachineHandleEventBehavior( SStateEvent(STATE_EVENT_MSG3D_UNHIDE) );
		}
		break;
	case ENTITY_EVENT_HIDE:
		{
			StateMachineHandleEventBehavior( SStateEvent(STATE_EVENT_MSG3D_HIDE) );
		}
		break;
	case ENTITY_EVENT_ENTERAREA:
		{
			if ( gEnv->IsEditing() == false )
			{
				ActivateOutputPortBool( "OnEnterAreaTrigger" );
			}
		}
		break;
	case ENTITY_EVENT_LEAVEAREA:
		{
			if ( gEnv->IsEditing() == false )
			{
				ActivateOutputPortBool( "OnExitAreaTrigger" );
			}
		}
		break;
	case ENTITY_EVENT_MATERIAL:
		{
			if ( gEnv->IsEditing() )
			{
				Reset( false ); // Force reset so it uses the updated material
			}			
		}
		break;
	}
}

void CMsg3D::GetMemoryUsage( ICrySizer *pSizer ) const
{

}

bool CMsg3D::OnControlSchemeChanged( const EControlScheme controlScheme )
{
	StateMachineHandleEventBehavior( SStateEvent(STATE_EVENT_MSG3D_UPDATEMSG) );

	return false; // Don't want to block
}

void CMsg3D::Reset( const bool bEnteringGameMode )
{
	SetupEntity();

	StateMachineResetBehavior();

	SMsg3DResetEvent resetEvent( bEnteringGameMode );
	StateMachineHandleEventBehavior( resetEvent );

#if !defined(_RELEASE)
	// Need to enable update to see the trigger area
	if ( m_bUseAreaTrigger && !bEnteringGameMode )
	{
		EnableUpdate( true );
	}
#endif //!defined(_RELEASE)
}

void CMsg3D::UpdateMsg( const char* szMsg )
{
	m_msg = szMsg;

	if (m_pFlashObjectRoot)
	{
		CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
		if (pFlashFrontEnd)
		{
			TInteractiveMsgLocalizedStr	parsedMessage(CHUDUtils::LocalizeStringW(szMsg)); // Need to reset to pre parsed string since might need to refresh because of key bind
			parsedMessage.replace(L"\\n", L"\n");
			m_msgLocalized = parsedMessage;
			m_specialParseKeyData.Clear();
			FrontEndUtils::DetermineInTextParseKeys(parsedMessage, m_specialParseKeyData);
			FrontEndUtils::ParseAndSetInteractiveText(m_msgLocalized, parsedMessage, m_specialParseKeyData, pFlashFrontEnd->GetCurControlScheme(), m_msgObjects);
			FrontEndUtils::CenterInteractiveText(m_msgObjects, pFlashFrontEnd->GetCurControlScheme());
		}
	}
}

void CMsg3D::EnableUpdate( const bool bUpdate )
{
	if ( bUpdate )
	{
		GetGameObject()->EnableUpdateSlot( this, MSG3D_MODEL_NORMAL_SLOT );
	}
	else
	{
#if !defined(_RELEASE)
		if ( m_bUseAreaTrigger && gEnv->IsEditing() ) // To keep code simple, block disabling of update when in editor showing trigger area
		{
			return;
		}
#endif //!defined(_RELEASE)

		GetGameObject()->DisableUpdateSlot( this, MSG3D_MODEL_NORMAL_SLOT );
	}
}

void CMsg3D::ActivateOutputPortBool( const char* szPortName )
{
	IEntity* pEntity = GetEntity();
	CRY_ASSERT( pEntity );

	IEntityClass::SEventInfo eventInfo;
	IEntityClass *pEntityClass = pEntity->GetClass();
	if ( pEntityClass->FindEventInfo( szPortName,eventInfo ) )
	{
		SEntityEvent event( ENTITY_EVENT_SCRIPT_EVENT );
		event.nParam[0] = (INT_PTR)szPortName;
		event.nParam[1] = IEntityClass::EVT_BOOL;

		bool bValue = true;
		event.nParam[2] = (INT_PTR)&bValue;

		GetEntity()->SendEvent( event );
	}
	else
	{
		GameWarning( "CMsg3D::ActivateOutputPortBool: Called with undefined port %s", szPortName );
	}
}

void CMsg3D::SetupEntity()
{
	const char* szModelName = MSG3D_MODEL_NORMAL;

	IEntity* pEntity = GetEntity();
	CRY_ASSERT( pEntity != NULL );

	const char* szMsg = "";

	IScriptTable* pScriptTable = pEntity->GetScriptTable();
	if ( pScriptTable != NULL )
	{
		SmartScriptTable propertiesTable;
		if ( pScriptTable->GetValue( "Properties", propertiesTable) )
		{
			propertiesTable->GetValue( "msg", szMsg );
			propertiesTable->GetValue( "bStartShowing", m_bStartShowing );

			propertiesTable->GetValue( "fFadeInTime", m_fFadeInTime );
			propertiesTable->GetValue( "fFadeOutTime", m_fFadeOutTime );
			propertiesTable->GetValue( "fShowDuration", m_fShowDuration );
			propertiesTable->GetValue( "bUseTypeWriterEffect", m_bUseTypeWriterEffect );
			propertiesTable->GetValue( "fTypeWriterTime", m_fTypeWriterTime );

			propertiesTable->GetValue( "bAlwaysFacing", m_bAlwaysFacing );
			propertiesTable->GetValue( "objModel", szModelName );
			propertiesTable->GetValue( "vAreaTriggerBox", m_vAreaTriggerBox );
			propertiesTable->GetValue( "bUseAreaTrigger", m_bUseAreaTrigger );
		}
	}

	m_msg = szMsg;

	// Load model
	pEntity->LoadGeometry( MSG3D_MODEL_NORMAL_SLOT, szModelName );

	// Switch model and physicalize it
	SwitchSlot( MSG3D_MODEL_NORMAL_SLOT );

	// Setup area trigger
	if ( m_bUseAreaTrigger )
	{
		pEntity->CreateProxy( ENTITY_PROXY_TRIGGER );

		IEntityTriggerProxy* pTriggerProxy = static_cast<IEntityTriggerProxy*>( pEntity->GetProxy( ENTITY_PROXY_TRIGGER ) );
		if ( pTriggerProxy != NULL )
		{
			AABB localBounds;
			localBounds.min = -m_vAreaTriggerBox;
			localBounds.max =  m_vAreaTriggerBox;
			pTriggerProxy->SetTriggerBounds( localBounds );
		}
	}

	// Initial state is not visible
	SwitchSlot( -1 );
}

bool CMsg3D::SetupFlash()
{
	DeinitFlashResources();

	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	CRY_ASSERT( pFlashFrontEnd != NULL );
	if ( pFlashFrontEnd )
	{
		pFlashFrontEnd->RegisterControlSchemeListener( this );
	}

	bool bResult = false;

	IEntity* pEntity = GetEntity();
	CRY_ASSERT( pEntity != NULL );

	// Setup flash material
	_smart_ptr<IMaterial> pAnimatedMaterial;
	_smart_ptr<IMaterial> pOriginalMaterial;

	IEntityRenderProxy* pRenderProxy = static_cast<IEntityRenderProxy*>( pEntity->GetProxy( ENTITY_PROXY_RENDER ) );
	if ( pRenderProxy )
	{
		pOriginalMaterial = pRenderProxy->GetRenderMaterial( MSG3D_MODEL_NORMAL_SLOT );
	}

	if ( pOriginalMaterial )
	{
		// Currently want to always clone and remove flash player instance from original to save its memory (Layer switching off would always cause original to be deactivated which would be a problem since original one would have its texture removed)
		pOriginalMaterial->ActivateDynamicTextureSources( false );

		// If have a custom material, create a clone from that, otherwise use the original material
		IMaterial* pCustomMaterial = pEntity->GetMaterial();
		if ( pCustomMaterial )
		{
			pAnimatedMaterial = CreateClonedMaterial( pCustomMaterial );
		}
		else
		{
			pAnimatedMaterial = CreateClonedMaterial( pOriginalMaterial );
		}

		if ( pAnimatedMaterial )
		{
			ReplaceAnimatedMaterial( pOriginalMaterial, pAnimatedMaterial );
		}
		else
		{
			GameWarning( "CMsg3D::SetupFlash: Failed to clone material" );
			return false;
		}
	}
	else
	{
		GameWarning( "CMsg3D::SetupFlash: Failed finding original material" );
	}

	// Setup flash object + callback
	if ( pAnimatedMaterial )
	{
		bResult = SetupFlashFromMaterial( pAnimatedMaterial );
		if ( !bResult )
		{
			DeinitFlashResources();
			GameWarning( "CMsg3D::SetupFlash: Failed getting flash object: %s", MSG3D_FLASHOBJECT_ROOT );
		}
	}

	return bResult;
}

void CMsg3D::DrawSlot( const int iSlot, const bool bEnable )
{
	IEntity* pEntity = GetEntity();

	if (pEntity)
	{
		int flags = pEntity->GetSlotFlags(iSlot);

		if (bEnable)
		{
			flags |= ENTITY_SLOT_RENDER;
		}
		else
		{
			flags &= ~(ENTITY_SLOT_RENDER);
		}

		pEntity->SetSlotFlags(iSlot, flags);	
	}
}

void CMsg3D::SwitchSlot( const int iSlot )
{
	if ( m_iCurrentVisibleSlot != -1 )
	{
		DrawSlot( m_iCurrentVisibleSlot, false );
	}

	m_iCurrentVisibleSlot = iSlot;

	if ( iSlot != -1 )
	{
		DrawSlot( iSlot, true );

		SEntityPhysicalizeParams physicalizeParams;
		physicalizeParams.nSlot = iSlot;
		physicalizeParams.type = PE_STATIC;

		GetEntity()->Physicalize( physicalizeParams );
	}
}

IMaterial* CMsg3D::CreateClonedMaterial( IMaterial* pMaterial )
{
	IMaterial* pClonedMaterial = NULL;

	IMaterialManager* pMatManager = gEnv->p3DEngine->GetMaterialManager();
	CRY_ASSERT( pMatManager );

	pClonedMaterial = pMatManager->CloneMaterial( pMaterial );
	if ( pClonedMaterial )
	{
		pClonedMaterial->SetFlags( pClonedMaterial->GetFlags()|MTL_FLAG_PURE_CHILD ); // Notify that its not shared so won't try to remove by name in material manager which removes original material
	}
	else
	{
		GameWarning( "CMsg3D::CreateClonedMaterial: Failed to clone material" );
	}

	return pClonedMaterial;
}

bool CMsg3D::SetupFlashFromMaterial( IMaterial* pMaterial )
{
	bool bSetupFlash = false;

	pMaterial->ActivateDynamicTextureSources( true ); // Ensure player is created

	IFlashPlayer* pFlashPlayer = CHUDUtils::GetFlashPlayerFromMaterialIncludingSubMaterials( pMaterial, true );
	if ( pFlashPlayer )
	{
		m_pFlashPlayer = pFlashPlayer; // Ref count is increased already, not releasing below

		IFlashVariableObject* pFlashObject = NULL;
		pFlashPlayer->GetVariable( MSG3D_FLASHOBJECT_ROOT, pFlashObject );
		if ( pFlashObject )
		{
			m_pFlashObjectRoot = pFlashObject;

			m_msgObjects.Init( pFlashPlayer, "_root" );

			bSetupFlash = true;
		}
		else
		{
			GameWarning( "CMsg3D::SetupFlashFromMaterial: Failed to get flash object: %s", MSG3D_FLASHOBJECT_ROOT );
		}
	}
	else
	{
		GameWarning( "CMsg3D::SetupFlashFromMaterial: Failed to get flash player from material" );
	}

	return bSetupFlash;
}

void CMsg3D::UpdateFlashVisibility( const bool bVisible )
{
	if ( m_bEntityVisible != bVisible )
	{
		m_bEntityVisible = bVisible;

		if ( bVisible )
		{
			if (m_pFlashObjectRoot == NULL)
			{
				SwitchSlot( MSG3D_MODEL_NORMAL_SLOT );
				SetupFlash();
			}

			UpdateMsg(m_msg.c_str());
		}
		else
		{
			DeinitFlashResources();
			SwitchSlot( -1 );
		}
	}
}

void CMsg3D::DeinitFlashResources()
{
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	CRY_ASSERT( pFlashFrontEnd != NULL );
	if ( pFlashFrontEnd )
	{
		pFlashFrontEnd->UnregisterControlSchemeListener( this );
	}

	if ( m_pFlashObjectRoot )
	{
		m_msgObjects.Clear();

		SAFE_RELEASE( m_pFlashObjectRoot );
		SAFE_RELEASE( m_pFlashPlayer );

		IEntity* pEntity = GetEntity();

		IEntityRenderProxy* pRenderProxy = static_cast<IEntityRenderProxy*>( pEntity->GetProxy( ENTITY_PROXY_RENDER ) );
		if ( pRenderProxy )
		{
			IMaterial* pMaterial = pRenderProxy->GetRenderMaterial( MSG3D_MODEL_NORMAL_SLOT );
			if ( pMaterial )
			{
				IFlashPlayer* pFlashPlayer = CHUDUtils::GetFlashPlayerFromMaterialIncludingSubMaterials( pMaterial, true );
				if ( pFlashPlayer )
				{
					pFlashPlayer->Release();
				}
			}
		}

		if ( m_pActualAnimatedMaterial )
		{
			ChangeMaterial( MSG3D_MODEL_NORMAL_SLOT, m_pOriginalAnimatedMaterial );
			m_pOriginalAnimatedMaterial.reset();
			m_pActualAnimatedMaterial.reset();
		}
	}
}

void CMsg3D::ChangeMaterial(const int iSlot, IMaterial* pMaterial )
{
	if ( pMaterial != NULL )
	{
		GetEntity()->SetSlotMaterial( iSlot, pMaterial );
	}
}

void CMsg3D::ChangeMaterial(const int iSlot, const char* szMaterial )
{
	IMaterial* pMaterial = gEnv->p3DEngine->GetMaterialManager()->LoadMaterial( szMaterial );
	ChangeMaterial( iSlot, pMaterial );
}

void CMsg3D::ReplaceAnimatedMaterial(IMaterial* pOriginalMaterial, IMaterial* pAnimatedMaterial )
{
	CRY_ASSERT(m_pActualAnimatedMaterial == NULL);

	ChangeMaterial( MSG3D_MODEL_NORMAL_SLOT, pAnimatedMaterial );
	m_pOriginalAnimatedMaterial = pOriginalMaterial;
	m_pActualAnimatedMaterial = pAnimatedMaterial;
}
