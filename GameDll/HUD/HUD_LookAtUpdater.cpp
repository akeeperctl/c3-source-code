#include "StdAfx.h"
#include "HUD_LookAtUpdater.h"

#include "IHUDState.h"
#include "IInteractor.h"
#include "IWorldQuery.h"
#include "Player.h"
#include "SmokeManager.h"
#include "PlayerPlugin_Interaction.h"
#include "IVehicleSystem.h"
#include "EnvironmentalWeapon.h"

//////////////////////////////////////////////////////////////////////////


CHUD_LookAtUpdater::CHUD_LookAtUpdater()
: m_lookAtEntity(0)
, m_lookAtTargetEntity(0)
, m_usableEntity(0)
, m_lookatEntityWhileIgnoringEntity(0)
, m_interactionType(eInteraction_None)
, m_viewDistance(-1)
, m_lookAtRayID(0)
, m_lastLookAtDistance(-1.0f)
, m_bForceUpdate(false)
{
	// ...
}



CHUD_LookAtUpdater::~CHUD_LookAtUpdater()
{
	CancelLookAtRay();
}



void CHUD_LookAtUpdater::Update(float frameTime)
{
	IActor* pActor = gEnv->pGame->GetIGameFramework()->GetClientActor();
	if(!pActor)
		return;

	IGameObject* pGameObject = pActor->GetGameObject();
	if(!pGameObject)
		return;

	EntityId lookAt = pGameObject->GetWorldQuery()->GetLookAtEntityId(true);

	if(lookAt && !CSmokeManager::GetSmokeManager()->CanSeeEntityThroughSmoke(lookAt))
	{
		lookAt = 0;
	}

	// We need to check if we have an ignore entity, and if so overwrite this result
	if(gEnv->bMultiplayer || pActor->GetLinkedVehicle())
	{
		lookAt = m_lookatEntityWhileIgnoringEntity;
	}

	// Test if this is an environmental weapon. If so, get its OWNER (if aiming at a tiny thin pole, we still want to see the tagname of the player holding it). 
	CEnvironmentalWeapon *pEnvWeapon = static_cast<CEnvironmentalWeapon*>(g_pGame->GetIGameFramework()->QueryGameObjectExtension(lookAt, "EnvironmentalWeapon"));
	if(pEnvWeapon)
	{
		EntityId ownerId = pEnvWeapon->GetOwner(); 
		lookAt = ownerId;
	}
	
	
	if(lookAt!=m_lookAtEntity)
	{
		SHUDEvent lookAtEvent;
		lookAtEvent.eventType = eHUDEvent_OnLookAtChanged;
		lookAtEvent.AddData(SHUDEventData((int)lookAt));

		CHUDEventDispatcher::CallEvent(lookAtEvent);

		m_lookAtEntity = lookAt;
	}

	CPlayer* pPlayer = static_cast<CPlayer*>(pActor);
	if(!pPlayer)
		return;

	const SInteractionInfo& interactionInfo = pPlayer->GetCurrentInteractionInfo();
	if((interactionInfo.interactiveEntityId != m_usableEntity) || (interactionInfo.interactionType != m_interactionType) || m_bForceUpdate)
	{
		SHUDEvent event;
		event.eventType = eHUDEvent_OnUsableChanged;
		event.AddData(SHUDEventData((const void*)&interactionInfo));
		event.AddData(false);
		CHUDEventDispatcher::CallEvent(event);

		m_usableEntity = interactionInfo.interactiveEntityId;
		m_interactionType = interactionInfo.interactionType;
		m_bForceUpdate = false;
	}

	if(interactionInfo.lookAtInfo.lookAtTargetId != m_lookAtTargetEntity)
	{
		SHUDEvent event;
		event.eventType = eHUDEvent_OnUsableChanged;
		event.AddData(SHUDEventData((const void*)&interactionInfo));
		event.AddData(true);
		CHUDEventDispatcher::CallEvent(event);

		m_lookAtTargetEntity = interactionInfo.lookAtInfo.lookAtTargetId;
	}

	int nPhysics = 0;
	const CCamera& camera = gEnv->pRenderer->GetCamera();
	IPhysicalEntity* pSkip[3];
	pSkip[nPhysics] = pPlayer->GetEntity()->GetPhysics();
	if (pSkip[nPhysics])
	{
		++nPhysics;
	}
	IVehicle* pVehicle = pPlayer->GetLinkedVehicle();
	if (pVehicle)
	{
		IEntity* pDebuggingEnt = pVehicle->GetEntity();
		pSkip[nPhysics] = pVehicle->GetEntity()->GetPhysics();
		if (pSkip[nPhysics])
		{
			++nPhysics;
		}
	}
	if(pPlayer->GetPhysicalSkipEntities(&pSkip[nPhysics], 1))
	{
		++nPhysics; 
	}
	

	if (CanQueueLookAtRay())
	{
		m_lookAtRayID = g_pGame->GetRayCaster().Queue(
			RayCastRequest::MediumPriority,
			RayCastRequest(camera.GetPosition(), camera.GetViewdir()*200.f,
			ent_all,
			rwi_stop_at_pierceable|rwi_ignore_back_faces,
			pSkip,
			nPhysics),
			functor(*this, &CHUD_LookAtUpdater::OnLookAtRayCastResultReceived));
	}

	int distance = int_round(m_lastLookAtDistance);
	float fdistance = m_lastLookAtDistance;
	if(fdistance<=0.0f)
	{
		distance = -1;
		fdistance = -1.0f;
	}

	bool isStereo = false;
	if(ICVar* pCVar = gEnv->pConsole->GetCVar("r_StereoMode"))
	{
		isStereo = (pCVar->GetIVal() != 0);
	}

	if(m_viewDistance != distance || isStereo)
	{
		m_viewDistance = distance;
		SHUDEvent event;
		event.eventType = eHUDEvent_OnViewDistanceChanged;
		event.AddData(SHUDEventData(distance));
		event.AddData(SHUDEventData(fdistance));
		CHUDEventDispatcher::CallEvent(event);
	}
}

void CHUD_LookAtUpdater::OnHUDEvent(const SHUDEvent& event)
{
	switch( event.eventType )
	{
	case eHUDEvent_OnHUDLoadDone:
		{
			//Set Init State
			Update(0.0f);
		}
		break;
	case eHUDEvent_ShowNoAmmoWarning:
		{
			if (event.GetDataSize())
			{
				const bool bDropping = event.GetData(0).GetBool();
				if (!bDropping && m_interactionType == eInteraction_StopUsing)
				{
					m_bForceUpdate = true;
				}
			}
		}
		break;
	};
}

void CHUD_LookAtUpdater::OnLookAtRayCastResultReceived( const QueuedRayID& rayID, const RayCastResult& result )
{
	CRY_ASSERT(rayID == m_lookAtRayID);

	m_lookAtRayID = 0;

	if (result.hitCount > 0)
	{
		m_lastLookAtDistance = result.hits[0].dist;
		IEntity* plookatEntityWhileHaveIgnoreEntity = gEnv->pEntitySystem->GetEntityFromPhysics(result->pCollider);
		if (plookatEntityWhileHaveIgnoreEntity)
		{
			m_lookatEntityWhileIgnoringEntity = plookatEntityWhileHaveIgnoreEntity->GetId();
		}
		else
		{
			m_lookatEntityWhileIgnoringEntity = 0;
		}
	}
	else
	{
		m_lastLookAtDistance = -1.0f;
		m_lookatEntityWhileIgnoringEntity = 0;
	}
}

void CHUD_LookAtUpdater::CancelLookAtRay()
{
	if (m_lookAtRayID != 0)
	{
		g_pGame->GetRayCaster().Cancel(m_lookAtRayID);
	}
	m_lookAtRayID = 0;
}

//////////////////////////////////////////////////////////////////////////