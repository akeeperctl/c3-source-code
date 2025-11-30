#include "StdAfx.h"
#include "ZipLine.h"

#include <IGameVolumes.h>
#include <IRenderAuxGeom.h>

#include "PlayerPlugin.h"
#include "Player.h"

namespace ZL
{
	void RegisterEvents( IGameObjectExtension& goExt, IGameObject& gameObject )
	{
		const int eventID = eGFE_ScriptEvent;
		gameObject.UnRegisterExtForEvents( &goExt, NULL, 0 );
		gameObject.RegisterExtForEvents( &goExt, &eventID, 1 );
	}
}


CZipLine::ZipLineProperties::ZipLineProperties( const IEntity& entity )
{
	memset(this, 0, sizeof(ZipLineProperties));

	SmartScriptTable properties;
	IScriptTable* pScriptTable = entity.GetScriptTable();

	if ((pScriptTable != NULL) && pScriptTable->GetValue("Properties", properties))
	{
		SmartScriptTable lineProperties;
		if (properties->GetValue("Line", lineProperties))
		{
			lineProperties->GetValue("bRender", line_Render);
			
			lineProperties->GetValue("fThickness", line_Thickness);
			clamp_tpl (line_Thickness, 0.001f, 1.0f );

			lineProperties->GetValue("fTextureTileU", line_TextureTileU);
			lineProperties->GetValue("fTextureTileV", line_TextureTileV);

			lineProperties->GetValue("vSplineControl", line_splineControl);
		}

		SmartScriptTable usableAreaProperties;
		if (properties->GetValue("UsableArea", usableAreaProperties))
		{
			usableAreaProperties->GetValue("vSize", usableArea_Size);

			if (usableArea_Size.IsZero())
			{
				usableArea_Size.Set(1.0f, 1.0f, 1.0f);
			}

			usableAreaProperties->GetValue("vOffset", usableArea_Offset);
			usableAreaProperties->GetValue("fStartOffset", usableArea_StartOffset);
			usableAreaProperties->GetValue("fEndOffset", usableArea_EndOffset);
		}

		SmartScriptTable animationProperties;
		if (properties->GetValue("Animation", animationProperties))
		{
			animationProperties->GetValue("bStopAtEnd", animation_StopAtEnd);
			animationProperties->GetValue("bManualExit", animation_ManualExit);
		}
	}
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

CZipLine::CZipLine()
	: m_active( true )
	, m_userId( 0 )
	, m_manualExitEnabled( true )
	, m_stopAtEndEnabled( false )
{

}

CZipLine::~CZipLine()
{

}

bool CZipLine::Init( IGameObject * pGameObject )
{
	SetGameObject(pGameObject);

	if(!GetGameObject()->BindToNetwork())
		return false;

	// Create required proxies
	GetEntity()->SetFlags(GetEntity()->GetFlags() | ENTITY_FLAG_CASTSHADOW);
	
	GetEntity()->CreateProxy(ENTITY_PROXY_ROPE);
	GetEntity()->CreateProxy(ENTITY_PROXY_TRIGGER);

	// Setup the static rope
	SetupZipLine();

	return true;
}

void CZipLine::PostInit( IGameObject * pGameObject )
{
	ZL::RegisterEvents(*this,*pGameObject);
	//////////////////////////////////////////////////////////////////////////
	/// For debugging purposes
	if (gEnv->IsEditor())
	{
		GetGameObject()->EnableUpdateSlot( this, DEBUG_UPDDATE_SLOT );
	}
}

bool CZipLine::ReloadExtension( IGameObject * pGameObject, const SEntitySpawnParams &params )
{
	ResetGameObject();
	ZL::RegisterEvents(*this,*pGameObject);

	CRY_ASSERT_MESSAGE(false, "CZipLine::ReloadExtension not implemented");

	return false;
}

bool CZipLine::GetEntityPoolSignature( TSerialize signature )
{
	CRY_ASSERT_MESSAGE(false, "CZipLine::GetEntityPoolSignature not implemented");

	return true;
}

void CZipLine::Release()
{
	delete this;
}

void CZipLine::Update( SEntityUpdateContext& ctx, int slot )
{
	CRY_ASSERT( slot == DEBUG_UPDDATE_SLOT );

	if ( gEnv->IsEditing() )
	{
		if(g_pGame->DisplayEditorHelpersEnabled())
		{
			IRenderAuxGeom* pRenderAux = gEnv->pRenderer->GetIRenderAuxGeom();

			IEntityTriggerProxy* pTriggerProxy = GetTriggerProxy();
			if ( pTriggerProxy != NULL )
			{
				AABB localBounds;
				pTriggerProxy->GetTriggerBounds( localBounds );

				if ( localBounds.IsEmpty() == false )
				{
					pRenderAux->DrawAABB( localBounds, GetEntity()->GetWorldTM(), false, Col_SlateBlue, eBBD_Faceted );
				}
			}

			if ( m_spline.GetStartSamplePoint().IsEquivalent( m_spline.GetEndSamplePoint() ) == false )
			{
				const Matrix34& worldTM = GetEntity()->GetWorldTM();
				pRenderAux->DrawSphere( worldTM.TransformPoint(m_spline.GetUsableSplineStart()), 0.3f, Col_SeaGreen, true );
				pRenderAux->DrawSphere( worldTM.TransformPoint(m_spline.GetUsableSplineEnd()), 0.3f, Col_SeaGreen, true );
				pRenderAux->DrawSphere( worldTM.TransformPoint(m_spline.GetControlSamplePoint()), 0.3f, Col_SlateBlue, true );
			}
		}
	}
}

void CZipLine::HandleEvent( const SGameObjectEvent& gameObjectEvent )
{
	if ((gameObjectEvent.event == eGFE_ScriptEvent) && (gameObjectEvent.param != NULL))
	{
		const char* eventName = static_cast<const char*>(gameObjectEvent.param);
		if (strcmp(eventName, "activate") == 0)
		{
			Activate();
		}
		else if (strcmp(eventName, "deactivate") == 0)
		{
			Deactivate();
		}
	}
}

void CZipLine::ProcessEvent( SEntityEvent& entityEvent )
{
	switch( entityEvent.event )
	{

	case ENTITY_EVENT_RESET:
		{
			if (gEnv->IsEditor() && (entityEvent.nParam[0] == 0))
			{
				m_active = true;
				m_userId = 0;
			}
		}
		break;

	case ENTITY_EVENT_EDITOR_PROPERTY_CHANGED:
		{
			SetupZipLine();
		}
		break;
		
	case ENTITY_EVENT_ENTERAREA:
	case ENTITY_EVENT_LEAVEAREA:
		{
			const EntityId entityId = static_cast<const EntityId>(entityEvent.nParam[0]);
			IActor* pClientActor = g_pGame->GetIGameFramework()->GetClientActor();
			
			if ((pClientActor != NULL) && (pClientActor->GetEntityId() == entityId))
			{
				CRY_ASSERT(pClientActor->GetActorClass() == CPlayer::GetActorClassType());

				CPlayer* pClientPlayer = static_cast<CPlayer*>(pClientActor);

				if ( entityEvent.event == ENTITY_EVENT_ENTERAREA )
				{
					if (IsActive())
					{
						const Matrix34& worldTM = GetEntity()->GetWorldTM();
						
						SZipLineAreaInfo eventInfo( GetEntityId(), m_spline, m_manualExitEnabled, m_stopAtEndEnabled );
						pClientPlayer->SendPerkEvent( EPE_ZipLineEnterArea, &eventInfo );
						m_userId = entityId;
					}
				}
				else
				{
					SZipLineAreaInfo eventInfo( GetEntityId(), CZipLineSpline() );
					pClientPlayer->SendPerkEvent( EPE_ZipLineLeaveArea, &eventInfo );
					m_userId = 0;
				}

			}
		}
		break;

	}
}

void CZipLine::GetMemoryUsage( ICrySizer *pSizer ) const
{

}

void CZipLine::SetupZipLine()
{
	Vec3 lineSegment[2];
	
	if (!GetLineSegment( &lineSegment[0], &lineSegment[1] ))
		return;

	const ZipLineProperties zipLineProperties( *GetEntity() );

	//////////////////////////////////////////////////////////////////////////
	const Vec3 zipLineDir = (lineSegment[1] - lineSegment[0]).GetNormalized();

	Vec3 samplePoints[CZipLineSpline::SAMPLE_POINT_COUNT];
	samplePoints[0] = lineSegment[0];
	samplePoints[1] = ((lineSegment[0] + lineSegment[1]) * 0.5f) + (zipLineDir * zipLineProperties.line_splineControl.x) + Vec3(0.0f, 0.0f, zipLineProperties.line_splineControl.z);
	samplePoints[2] = lineSegment[1];

	m_spline.SetupSpline( samplePoints, zipLineProperties.usableArea_StartOffset, zipLineProperties.usableArea_EndOffset );
	
	CZipLineSpline::SmoothLine smoothLine;
	m_spline.GenerateSmoothLine( smoothLine );

	//////////////////////////////////////////////////////////////////////////

	IRopeRenderNode* pRopeNode = GetRopeRenderNode();

	//////////////////////////////////////////////////////////////////////////
	// Set up Rode node
	if (zipLineProperties.line_Render)
	{
		if (pRopeNode != NULL)
		{
			IRopeRenderNode::SRopeParams ropeParams;

			ropeParams.nFlags						= 0;
			ropeParams.fThickness				= zipLineProperties.line_Thickness;
			ropeParams.fAnchorRadius		= zipLineProperties.line_Thickness * 1.25f;
			ropeParams.nNumSegments			= (smoothLine.numberOfPoints - 1);//min((int)((lineSegment[1] - lineSegment[0]).len() / 8.0f), 12);
			ropeParams.nNumSides				= 6;
			ropeParams.nMaxSubVtx				= 3;
			ropeParams.nPhysSegments		= ropeParams.nNumSegments;
			ropeParams.mass							= 0.0f; // This will make static, not a rope
			ropeParams.friction					= 0;
			ropeParams.frictionPull			= 0;
			ropeParams.wind							= Vec3(0.0f, 0.0f, 0.0f);
			ropeParams.windVariance			= 0;
			ropeParams.waterResistance	= 0;
			ropeParams.jointLimit				= 0;
			ropeParams.maxForce					= 0;
			ropeParams.airResistance		= 0;
			ropeParams.fTextureTileU		= zipLineProperties.line_TextureTileU;
			ropeParams.fTextureTileV		= zipLineProperties.line_TextureTileV;
			ropeParams.tension					= 0.0f;

			pRopeNode->SetParams(ropeParams);
			//pRopeNode->SetPoints(lineSegment, 2);	
			pRopeNode->SetPoints(&smoothLine.points[0], smoothLine.numberOfPoints);
			pRopeNode->SetMatrix( GetEntity()->GetWorldTM() );
			pRopeNode->SetMaterial( GetEntity()->GetMaterial() );
		}
	}
	else
	{
		if (pRopeNode != NULL)
		{
			pRopeNode->Dephysicalize();
			pRopeNode->SetPoints( NULL, 0 );
		}
	}

	//////////////////////////////////////////////////////////////////////////
	/// Set up usable area
	IEntityTriggerProxy *pTriggerProxy = GetTriggerProxy();
	if (pTriggerProxy)
	{
		AABB bbox;
		bbox.min = -zipLineProperties.usableArea_Size + zipLineProperties.usableArea_Offset;
		bbox.max = zipLineProperties.usableArea_Size + zipLineProperties.usableArea_Offset;
		pTriggerProxy->SetTriggerBounds( bbox );
	}

	//////////////////////////////////////////////////////////////////////////
	/// Store animation properties
	m_stopAtEndEnabled  = zipLineProperties.animation_StopAtEnd;
	m_manualExitEnabled = zipLineProperties.animation_ManualExit;
}

bool CZipLine::GetLineSegment( Vec3* pStart, Vec3* pEnd ) const 
{
	CRY_ASSERT( (pStart != NULL) && (pEnd != NULL) );

	IGameVolumes* pGameVolumesMgr = gEnv->pGame->GetIGameFramework()->GetIGameVolumesManager();
	if (pGameVolumesMgr != NULL)
	{
		IGameVolumes::VolumeInfo volumeInfo;
		if (pGameVolumesMgr->GetVolumeInfoForEntity(GetEntityId(), &volumeInfo))
		{
			if (volumeInfo.verticesCount >= 2)
			{
				*pStart = volumeInfo.pVertices[0]; 
				*pEnd   = volumeInfo.pVertices[1]; 

				return true;
			}
		}
	}

	return false;
}

IEntityTriggerProxy* CZipLine::GetTriggerProxy() const
{
	return static_cast<IEntityTriggerProxy*>(GetEntity()->GetProxy(ENTITY_PROXY_TRIGGER));
}

IRopeRenderNode* CZipLine::GetRopeRenderNode() const 
{
	IEntityRopeProxy	*pEntityProxy = static_cast<IEntityRopeProxy*>(GetEntity()->GetProxy(ENTITY_PROXY_ROPE));

	return (pEntityProxy != NULL) ? pEntityProxy->GetRopeRenderNode() : NULL;
}

void CZipLine::Activate()
{
	m_active = true;

	// Invalidate trigger so entities inside are reconsidered
	IEntityTriggerProxy* pTriggerProxy = GetTriggerProxy();
	if (pTriggerProxy != NULL)
	{
		pTriggerProxy->InvalidateTrigger();
	}
}

void CZipLine::Deactivate()
{
	m_active = false;

	// If the user is inside, process it like if he left the area
	if (IsUserInside())
	{
		SEntityEvent event( ENTITY_EVENT_LEAVEAREA );
		event.nParam[0] = m_userId;
		ProcessEvent( event );
	}
}

