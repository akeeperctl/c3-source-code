#include "StdAfx.h"
#include "ResistantPerk.h"

#include "Player.h"
#include "PerkManager.h"
#include "GameRules.h"
#include "PlayerPluginEventDistributor.h"

#include "GameCodeCoverage/GameCodeCoverageTracker.h"
#include "EntityUtility/EntityEffects.h"

#include "WeaponSystem.h"
#include "AmmoParams.h"
#include "SShootHelper.h"

#define DEFLECT_BULLET_CLASS        "DeflectionFragment"
#define DEFLECT_BULLET_COUNTER_MAX	4

CResistantPerk::CResistantPerk(EPlayerPlugInEvent type, 
															 const char* hitType, 
															 const float* pDamageMultiplier,
															 const float* pDamageMultiplierMaximum,
															 const char* feedbackSignal, 
															 const char* particleName, 
															 const char* screenEffectLib, 
															 const char* screenEffect,
															 const float* pSuitOverrideR,
															 const float* pSuitOverrideG,
															 const float* pSuitOverrideB,
															 const float* pSuitOverrideTimer)
{
	m_damageModifierType = type;
	m_hitTypeId = g_pGame->GetGameRules()->GetHitTypeId(hitType);
	m_pDamageMultiplier = pDamageMultiplier;
	m_pDamageMultiplierMaximum = pDamageMultiplierMaximum;
	m_feedback.SetSignal(feedbackSignal);
	m_bullectDeflectedFeedback.SetSignal( "Perk_Deflection_Bullet_FP" ); 
	m_particleEffectName = particleName;
	m_hasScreenEffect = false;
	m_pDeflectionBulletClass = NULL;
	m_bulletDeflectionEnabled = (gEnv->bMultiplayer == false) && (hitType != NULL) && (stricmp(hitType, "bullet") == 0);
	m_bulletDeflectionCounter = (int8)Random(DEFLECT_BULLET_COUNTER_MAX) + 1;

	if (m_bulletDeflectionEnabled)
	{
		m_pDeflectionBulletClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(DEFLECT_BULLET_CLASS);
		if (m_pDeflectionBulletClass != NULL)
		{
			const SAmmoParams* pAmmoParams = g_pGame->GetWeaponSystem()->GetAmmoParams(m_pDeflectionBulletClass);
			if (pAmmoParams != NULL)
			{
				pAmmoParams->CacheResources();
			}
		}
	}

	if(screenEffectLib && screenEffect)
	{
		SDeflectionGameEffectParams deflectionScreenEffectParams;
		deflectionScreenEffectParams.screenEffectId = gEnv->pGame->GetIGameFramework()->GetIMaterialEffects()->GetEffectIdByName(screenEffectLib, screenEffect);
		deflectionScreenEffectParams.autoUpdatesWhenActive = false;
		m_deflectionScreenEffect.Initialise(&deflectionScreenEffectParams);
		m_deflectionScreenEffect.SetActive(true);

		m_hasScreenEffect = true;
	}

	if(pSuitOverrideR && pSuitOverrideG && pSuitOverrideB && pSuitOverrideTimer)
	{
		m_pSuitOverrideR = pSuitOverrideR;
		m_pSuitOverrideG = pSuitOverrideG;
		m_pSuitOverrideB = pSuitOverrideB;
		m_pSuitOverrideTimer = pSuitOverrideTimer;
	}
	else
	{
		m_pSuitOverrideR = NULL;
		m_pSuitOverrideG = NULL;
		m_pSuitOverrideB = NULL;
		m_pSuitOverrideTimer = NULL;
	}
}

CResistantPerk::~CResistantPerk()
{
	if(m_hasScreenEffect && m_deflectionScreenEffect.IsFlagSet(GAME_EFFECT_INITIALISED))
	{
		m_deflectionScreenEffect.Release();
	}
}


void CResistantPerk::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	CBasePerk::Enter(pEventDist);

	pEventDist->RegisterEvents(this, EPE_DamageHandlingTarget, EPE_DamageHandlingFeedback);
}

void CResistantPerk::HandleEvent(EPlayerPlugInEvent perkEvent, void* data)
{
	switch(perkEvent)
	{
		case EPE_DamageHandlingTarget:
		{
			if(m_damageModifierType == perkEvent)
			{
				PlayerPluginAssert(gEnv->bServer, "EPE_DamageHandlingTarget should only be used on a server");
				SDamageHandling* pDamageInfo = static_cast<SDamageHandling*>(data);

				const bool bIgnoreHitType = gEnv->bMultiplayer;
				if((bIgnoreHitType || (pDamageInfo->pHitInfo->type == m_hitTypeId)) && InRequiredSuitMode() && 
					(pDamageInfo->pHitInfo->shooterId != m_ownerPlayer->GetEntityId() && perkEvent == EPE_DamageHandlingTarget))
				{
					const float scaleDamage = ((gEnv->bMultiplayer == false) && IsTier(eTierSPMaximum)) ? *m_pDamageMultiplierMaximum : *m_pDamageMultiplier;

					pDamageInfo->damageMultiplier *= scaleDamage;

					CCCPOINT_IF(m_perkId == ePerk_FragResistant, Perk_FragResistant_ScaledDamage);
					CCCPOINT_IF(m_perkId == ePerk_Deflection, Perk_Deflection_ScaledDamage);

					PlayerPluginLog("Scaling %s damage by %.3f - multiplier is now %.3f", g_pGame->GetGameRules()->GetHitType(m_hitTypeId), scaleDamage, pDamageInfo->damageMultiplier);
				}
			}
			break;
		}
	
		case EPE_DamageHandlingFeedback:
		{
			const HitInfo * info = static_cast<HitInfo*>(data);
				
			EntityId ownerId = m_ownerPlayer->GetEntityId();
			bool targetFeedback = (m_damageModifierType == EPE_DamageHandlingTarget && ownerId == info->targetId);

			if(info->type == m_hitTypeId && InRequiredSuitMode() && targetFeedback)
			{
				CCCPOINT_IF(m_perkId == ePerk_FragResistant, Perk_FragResistant_AudioAndVisuals);
				CCCPOINT_IF(m_perkId == ePerk_Deflection, Perk_Deflection_AudioAndVisuals);

				//m_feedback.Play(m_ownerPlayer->GetEntityId());

				if (m_particleEffectName)
				{
					PlayerPluginAssert(! info->pos.IsZero(), "Want to do particle effect '%s' but hit position is zero, i.e. info not been initialized properly", m_particleEffectName);
					PlayerPluginAssert(  info->dir.IsUnit(), "Want to do particle effect '%s' but hit direction isn't a unit vector, i.e. info not been initialized properly", m_particleEffectName);

					if (EntityEffects::SpawnParticleFX( m_particleEffectName, EntityEffects::SEffectSpawnParams( info->pos, -info->dir, 2.0f, -1.0f, false), "ResistantPerk.DamageHandling" ) == NULL)
					{
						PlayerPluginLog("No particle effect by the name of '%s'", m_particleEffectName);
					}
				}

				// Handle deflection 1st person effect
				if(m_ownerPlayer->IsClient())
				{ 
					if(m_hasScreenEffect)
					{
						m_deflectionScreenEffect.Deflect(m_ownerPlayer->GetEntity()->GetRotation(),info->dir);
					}

					if (m_bulletDeflectionEnabled)
					{
						const uint8 countDown = m_bulletDeflectionCounter - 1;
						if (countDown == 0)
						{
							m_bulletDeflectionCounter = (int8)Random(DEFLECT_BULLET_COUNTER_MAX) + 1;

							SpawnDeflectedBullet( *info );
							//m_bullectDeflectedFeedback.Play( m_ownerPlayer->GetEntityId() );
						}
						else
						{
							m_bulletDeflectionCounter = countDown;
						}
					}
					
					if(m_pSuitOverrideTimer)
					{
						SNanoSuitEvent nanoEvent;

						nanoEvent.event = eNanoSuitEvent_OVERRIDELAYERPARAMS;
						nanoEvent.fParam = *m_pSuitOverrideTimer;
						nanoEvent.vParam.Set(*m_pSuitOverrideR, *m_pSuitOverrideG, *m_pSuitOverrideB);

						m_ownerPlayer->SendActorSuitEvent(nanoEvent);
					}
				}
			}

			break;
		}

		default:
		CBasePerk::HandleEvent (perkEvent, data);
		break;
	}
}

void CResistantPerk::SpawnDeflectedBullet( const HitInfo& hitInfo ) const
{
	if (m_pDeflectionBulletClass != NULL)
	{
		//IPersistantDebug* pDebug = g_pGame->GetIGameFramework()->GetIPersistantDebug();
		//pDebug->Begin("DeflectionPerk", true);

		const Vec3 playerFrontDirection = m_ownerPlayer->GetEntity()->GetWorldTM().GetColumn1();
		Vec3 spawnDirection = Quat::CreateRotationVDir( -hitInfo.dir, 0.0f ).GetColumn0();
		spawnDirection *= fsgnnz(playerFrontDirection.dot(spawnDirection));
		spawnDirection += Vec3(Random(-0.15f, 0.15f), Random(-0.1f, 0.1f), Random(-0.05f, -0.2f));
		spawnDirection = (spawnDirection - hitInfo.dir);
		spawnDirection.Normalize();

		SShootHelper::Shoot( m_ownerPlayer->GetEntityId(), 0, m_pDeflectionBulletClass->GetName(), CGameRules::EHitType::Bullet, hitInfo.pos, spawnDirection, (int)hitInfo.damage );

		//pDebug->AddLine(hitInfo.pos, hitInfo.pos + (spawnDirection * 5.0f), Col_SlateBlue, 5.0f);
	}
}
