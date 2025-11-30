#include "StdAfx.h"
#include "EnhancedVisorPerk.h"
#include "ActorManager.h"

#include "Player.h"
#include "HUD/HUD.h"
#include "HUD/HUDSilhouettes.h"
#include "GameRules.h"
#include "ActorManager.h"

#include "GameCodeCoverage/GameCodeCoverageTracker.h"
#include "PlayerVisTable.h"
#include "PlayerPluginEventDistributor.h"
#include "HUD/HUDEventDispatcher.h"
#include "IWorldQuery.h"

EnhancedVisorPerk::EnhancedVisorPerk()
	: m_taggedEntityId(0)
{
	bool found = g_pGame->GetIGameFramework()->GetNetworkSafeClassId(m_flashbangProjectileClassId, "flashbang");
	CRY_ASSERT_MESSAGE(found, "Unable to find flashbang");

	m_seenTarget = false;
}

void EnhancedVisorPerk::Update(const float dt)
{
	if(gEnv->bMultiplayer)
	{
		m_retagTime = max(m_retagTime-dt, 0.f);
	}

	if(ShouldHighlight())
	{
		IActorSystem *pActorSystem=gEnv->pGame->GetIGameFramework()->GetIActorSystem();

		if(gEnv->bMultiplayer)
		{
			if(IGameObject* pOwnerGameObject = m_ownerPlayer->GetGameObject())
			{
				const EntityId entityId = pOwnerGameObject->GetWorldQuery()->GetLookAtEntityId(true);
				IActor * pActor = pActorSystem->GetActor(entityId);
				if(	pActor && !pActor->IsDead() && pActor->IsPlayer() &&
						!(static_cast<CPlayer*>(pActor)->IsCloaked()) && 
						g_pGame->GetGameRules()->GetThreatRating(m_ownerPlayer->GetEntityId(), entityId)==CGameRules::eHostile )
				{
					const float tagDuration = CPerkManager::GetInstance()->GetVars()->perk_EnhancedVisor_EnemyTagTime;

					// Highlight.
					g_pGame->GetHUD()->GetSilhouettes()->SetSilhouette( pActor, 1.0f, 0.0f, 0.0f, 1.0f, tagDuration );
					
					if( IsTier(eTierTwo) && ((entityId!=m_taggedEntityId) || (m_retagTime<=0.f)) )
					{
						// Tag.
						SHUDEvent event(eHUDEvent_OnEntityTagged);
						event.AddData(SHUDEventData((int)entityId));
						event.AddData(SHUDEventData(tagDuration));
						CHUDEventDispatcher::CallEvent(event);

						static float retagTime = 1.0f;
						m_retagTime = retagTime;
						m_taggedEntityId = entityId;
					}
				}
			}
		}
		else
		{
			Vec3 viewDir;
			Vec3 playerPos;
			float fov;
			if(!m_seenTarget)
			{
				viewDir = gEnv->pRenderer->GetCamera().GetViewdir();
				playerPos = m_ownerPlayer->GetEntity()->GetWorldPos();
				fov = gEnv->pRenderer->GetCamera().GetFov();
			}

			IActorIteratorPtr pIter = pActorSystem->CreateActorIterator();

			while (CActor* pActor = (CActor*)pIter->Next())
			{
				EntityId actorId = pActor->GetEntityId();
				if(!m_ownerPlayer->IsFriendlyEntity(actorId))
				{
					g_pGame->GetHUD()->GetSilhouettes()->SetSilhouette(pActor,1.0f,0.0f,0.0f,1.0f,1.0f);
					CCCPOINT(Perk_EagleVision_Highlight);
					if(!m_seenTarget)
					{
						Vec3 actorPos = pActor->GetEntity()->GetWorldPos();

						if(viewDir.Dot((actorPos-playerPos).normalized()) > fov &&
							g_pGame->GetPlayerVisTable()->CanLocalPlayerSee(actorId, 5))
						{
							m_seenTarget = true;
						}
					}
				}
			}
		}		
	}
	else
	{
		m_seenTarget = false;
	}
}

bool EnhancedVisorPerk::ShouldHighlight()
{
	if(m_ownerPlayer->IsClient())
	{
		IItem *pItem = m_ownerPlayer->GetCurrentItem();
		if(pItem)
		{
			IWeapon *pWeapon = pItem->GetIWeapon();
			if(pWeapon != NULL && pWeapon->IsZoomed() && (!gEnv->bMultiplayer || !pWeapon->IsZoomingInOrOut()))
			{
				return true;
			}
		}
	}

	return false;
}


void EnhancedVisorPerk::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	CBasePerk::Enter(pEventDist);

	if(!gEnv->bMultiplayer)
	{
		pEventDist->RegisterEvents(this, EPE_FlashbangEnabled, EPE_DamageHandlingTarget);
	}
}


void EnhancedVisorPerk::HandleEvent(EPlayerPlugInEvent perkEvent, void* data)
{
	switch(perkEvent)
	{
	case EPE_FlashbangEnabled:
		{
			if(IsTier(eTierTwo))
			{
				bool* pData = (bool*) data;
				(*pData) = false;

				CAudioSignalPlayer::JustPlay("Perk_VisorProtector", m_ownerPlayer->GetEntityId());
				CCCPOINT(Perk_VisorProtector_ScaleFlashbangEffect);			
			}
		}
		break;
	case EPE_DamageHandlingTarget:
		{
			if(IsTier(eTierTwo))
			{
				PlayerPluginAssert(gEnv->bServer, "EPE_DamageHandlingTarget should only be used on a server");
				SDamageHandling* pDamageInfo = static_cast<SDamageHandling*>(data);

				if(pDamageInfo->pHitInfo->projectileClassId == m_flashbangProjectileClassId)
				{
					pDamageInfo->damageMultiplier = 0.0f;
				}
			}
		}
		break;
	}
}
