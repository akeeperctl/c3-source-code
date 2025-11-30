#include "StdAfx.h"
#include "HUD_ScannedEnemiesUpdater.h"

#include "TacticalManager.h"
#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDSilhouettes.h"

#include "GameRules.h"
#include <IAIActorProxy.h>
#include "Player.h"

#include "Game.h"
#include "IVehicleSystem.h"

//////////////////////////////////////////////////////////////////////////


CHUD_ScannedEnemiesUpdater::CHUD_ScannedEnemiesUpdater()
: m_bVisorActive(false)
{
}



CHUD_ScannedEnemiesUpdater::~CHUD_ScannedEnemiesUpdater()
{
}

void CHUD_ScannedEnemiesUpdater::Init()
{
	if (gEnv->bMultiplayer)
	{
		// Only Multiplayer tracks temporary tags
		m_temporaryTagsVec.reserve(MAX_PLAYER_LIMIT);
	}
}

void CHUD_ScannedEnemiesUpdater::OnHUDEvent(const SHUDEvent& event)
{
	if(event.eventType == eHUDEvent_OnEntityTagged)
	{
		CRY_ASSERT(gEnv->bMultiplayer);

		EntityId entityId = (EntityId)event.GetData(0).GetInt();
		float duration = 0.f;
		if(event.GetDataSize() > 1)
		{
			duration = event.GetData(1).GetFloat();
		}
		
		TagEnemy(entityId, duration);
	}
	else if ( (event.eventType == eEHUDEvent_OnScannedEnemyRemove) || 
	          (event.eventType == eHUDEvent_OnRemotePlayerDeath) )
	{
		EntityId entityId = (EntityId)event.GetData(0).GetInt();
		RemoveEnemySilhouette(entityId);
		RemoveTemporaryTag(entityId);
	}
	else if (event.eventType == eHUDEvent_TemporarilyTrackEntity)
	{
		// SP handles setting it's silhouettes in the update
		CRY_ASSERT(gEnv->bMultiplayer);

		if (gEnv->bMultiplayer)
		{
			const bool showOnRadarOnly = event.GetData(2).GetBool();
			if( !showOnRadarOnly )
			{
				CHUDSilhouettes* pHUDSilhouettes = g_pGame->GetHUD()->GetSilhouettes();
				assert(pHUDSilhouettes != NULL);
				if (pHUDSilhouettes)
				{
					const EntityId entityToTrackId = static_cast<EntityId>( event.GetData(0).GetInt() );
					if(IEntity *pEntity = gEnv->pEntitySystem->GetEntity(entityToTrackId))
					{
						const float time = event.GetData(1).GetFloat();
						const CHUDCVars*  pHudCvars = g_pGame->GetHUD()->GetCVars();
						const ColorF  objectHighlightColor (pHudCvars->hud_tagging_colour_combat_r, pHudCvars->hud_tagging_colour_combat_g, pHudCvars->hud_tagging_colour_combat_b, 1.0f);
						pHUDSilhouettes->SetSilhouette(pEntity, objectHighlightColor.r, objectHighlightColor.g, objectHighlightColor.b, objectHighlightColor.a, time, false);

						CRY_ASSERT(m_temporaryTagsVec.size() < MAX_PLAYER_LIMIT);

						STemporaryTagging newTag;
						newTag.m_entityId = entityToTrackId;
						newTag.m_taggedTime = gEnv->pTimer->GetCurrTime();
						newTag.m_taggedDuration = time;
						m_temporaryTagsVec.push_back(newTag);
					}
				}
			}
		}
	}
	else if (event.eventType == eHUDEvent_OnVisorChanged)
	{
		const bool bVisorActive = event.GetData(0).GetBool();
		m_bVisorActive = bVisorActive;
		if (!bVisorActive)
		{
			if (!gEnv->bMultiplayer)
			{
				CTacticalManager::TInterestPoints points = g_pGame->GetTacticalManager()->GetTacticalPoints(CTacticalManager::eTacticalEntity_Unit);

				CTacticalManager::TInterestPoints::const_iterator it = points.begin();
				CTacticalManager::TInterestPoints::const_iterator end = points.end();
				for(; it!=end; ++it)
				{
					const CTacticalManager::STacticalInterestPoint &entry = (*it);
					if(entry.m_tagged)
					{
						if(IEntity *pEntity = gEnv->pEntitySystem->GetEntity(entry.m_entityId))
						{
							if(IEntityRenderProxy *pEntityRenderProxy = static_cast<IEntityRenderProxy *>(pEntity->GetProxy(ENTITY_PROXY_RENDER)))
							{
								pEntityRenderProxy->SetHUDSilhouettesParams(0.f, 0.f, 0.f, 0.f);
							}
						}
					}
				}
			}
		}
	}
}



void CHUD_ScannedEnemiesUpdater::Update(float frameTime)
{
	if (gEnv->bMultiplayer)
	{
		// Multiplayer keeps a list of temporarily tagged enemies and releases them after a set time.
		const float curTime = gEnv->pTimer->GetCurrTime();

		TTemporaryTagsVec::iterator iter = m_temporaryTagsVec.begin();
		for(; iter != m_temporaryTagsVec.end();)
		{
			const STemporaryTagging& temporaryTag = (*iter);
			if ((temporaryTag.m_taggedTime + temporaryTag.m_taggedDuration) < curTime)
			{
				g_pGame->GetTacticalManager()->SetEntityTagged(temporaryTag.m_entityId, CTacticalManager::eTacticalEntity_Unit, false);

				iter = m_temporaryTagsVec.erase(iter);
			}
			else
			{
				++iter;
			}
		}
	}
	else // SP
	{
		const CHUDCVars*  pHudCvars = g_pGame->GetHUD()->GetCVars();

		const ColorF&  hudColour = CHUDUtils::GetHUDColor();
		const ColorF  taggingColourAlerted (pHudCvars->hud_tagging_colour_alerted_r, pHudCvars->hud_tagging_colour_alerted_g, pHudCvars->hud_tagging_colour_alerted_b, 1.0f);
		const ColorF  taggingColourCombat (pHudCvars->hud_tagging_colour_combat_r, pHudCvars->hud_tagging_colour_combat_g, pHudCvars->hud_tagging_colour_combat_b, 1.0f);

		CTacticalManager::TInterestPoints points = g_pGame->GetTacticalManager()->GetTacticalPoints(CTacticalManager::eTacticalEntity_Unit);

		CTacticalManager::TInterestPoints::const_iterator it = points.begin();
		CTacticalManager::TInterestPoints::const_iterator end = points.end();
		for(; it!=end; ++it)
		{
			const CTacticalManager::STacticalInterestPoint &entry = (*it);
			if(entry.m_tagged)
			{
				// When quick loading, entities may have been already destroyed when we do a ShowBinoculars(false)
				if(IEntity *pEntity = gEnv->pEntitySystem->GetEntity(entry.m_entityId))
				{
					const ColorF*  pColour = &hudColour;

					if(IAIObject* pAIObject = pEntity->GetAI())
					{
						if(IAIActorProxy* pAIActorProxy = pAIObject->GetProxy())
						{
							int alertness = pAIActorProxy->GetAlertnessState();
							switch (alertness)
							{
							case 1:  // alerted
								pColour = &taggingColourAlerted;
								break;
							case 2:  // combat
								pColour = &taggingColourCombat;
								break;
							}
						}
					}
					// Don't set if thermal vision is on, the vision params are treated like a union for silhouettes and heat
					if(g_pGame->IsNanoVisionOn() == false)
					{
						if (m_bVisorActive)
						{
							// Some actor accessories may not have render proxy
							if(IEntityRenderProxy *pEntityRenderProxy = static_cast<IEntityRenderProxy *>(pEntity->GetProxy(ENTITY_PROXY_RENDER)))
							{
								CRY_ASSERT(pColour);
								pEntityRenderProxy->SetHUDSilhouettesParams(pColour->r, pColour->g, pColour->b, pColour->a);
							}
						}
					}
				}
			}
		}
	}
}



void CHUD_ScannedEnemiesUpdater::Draw()
{
}



void CHUD_ScannedEnemiesUpdater::TagEnemy(EntityId entity, float durationOverride)
{
	IActor* pActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(entity);
	if(pActor)
	{
		const CBasePerk* pEnhancedVisor = static_cast<CPlayer*>(pActor)->GetPerkInstance(ePerk_EnhancedVisor);
		if(pEnhancedVisor && pEnhancedVisor->IsTier(CBasePerk::eTierThree))
		{
			SHUDEvent cantfire( eHUDEvent_CantFire );
			CHUDEventDispatcher::CallEvent(cantfire);
			return;
		}
	}
	else if(!gEnv->bMultiplayer)
	{
		return;
	}

	if(!pActor)
	{
		IVehicle *pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(entity);
		if(!pVehicle || pVehicle->GetMovement()->GetMovementType() != IVehicleMovement::eVMT_Walker)
		{
			return;
		}
	}

	CHUD* pHud = g_pGame->GetHUD();
	CHUDCVars* pHudCvars = pHud->GetCVars();

	const EntityId localActorId = gEnv->pGame->GetIGameFramework()->GetClientActorId();
	g_pGame->GetGameRules()->RequestTagEntity( localActorId, entity, durationOverride > 0.f ? durationOverride : pHudCvars->hud_tagging_duration, CGameRules::eRTR_Tagging );
}



//////////////////////////////////////////////////////////////////////////
void CHUD_ScannedEnemiesUpdater::RemoveEnemySilhouette(EntityId id)
{
	CHUDSilhouettes* pHUDSilhouettes = g_pGame->GetHUD()->GetSilhouettes();
	assert(pHUDSilhouettes != NULL);
	if (pHUDSilhouettes)
	{
		pHUDSilhouettes->ResetSilhouette(id);
	}
}

void CHUD_ScannedEnemiesUpdater::RemoveTemporaryTag(EntityId id)
{
	TTemporaryTagsVec::iterator it = m_temporaryTagsVec.begin();
	TTemporaryTagsVec::const_iterator itEnd = m_temporaryTagsVec.end();
	for(; it != itEnd; ++it)
	{
		const STemporaryTagging& temporaryTag = (*it);
		if (temporaryTag.m_entityId == id)
		{
			g_pGame->GetTacticalManager()->SetEntityTagged(id, CTacticalManager::eTacticalEntity_Unit, false);

			m_temporaryTagsVec.erase(it);
			break;
		}
	}
}
//////////////////////////////////////////////////////////////////////////