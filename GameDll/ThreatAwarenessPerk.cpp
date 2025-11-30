#include "StdAfx.h"
#include "ThreatAwarenessPerk.h"

#include "Player.h"
#include "PerkManager.h"
#include "Projectile.h"
#include "WeaponSystem.h"

#include "GameCodeCoverage/GameCodeCoverageTracker.h"
#include "PlayerPerkParticleInfo.h"
#include "PersistantStats.h"

#include "PlayerPluginEventDistributor.h"

//Tiers
//One - C4 HUD icon
//Two - HUD warning when being targeted
//Three - Bullet Trails

CThreatAwarenessPerk::CThreatAwarenessPerk()
{
	m_trackedGrenades.clear();

	CGameAudio * pGameAudio = g_pGame->GetGameAudio();
	m_threatBulletSignalId = pGameAudio->GetSignalID( "Perk_ThreatTrails_Bullet" );
	m_threatGrenadeSignalId = pGameAudio->GetSignalID( "Perk_ThreatTrails_Grenade" );

	m_pC4Class = gEnv->pEntitySystem->GetClassRegistry()->FindClass("c4explosive");
	CRY_ASSERT(m_pC4Class);
}


void CThreatAwarenessPerk::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	CBasePerk::Enter(pEventDist);

	if(gEnv->bMultiplayer)
	{
		pEventDist->RegisterEvent(this, EPE_BulletTrail);
	}
	else
	{
		pEventDist->RegisterEvents(this, EPE_GrenadeLaunched, EPE_GrenadeDestroyed, EPE_BulletTrail, EPE_VisorTag);
	}
}

void CThreatAwarenessPerk::HandleEvent(EPlayerPlugInEvent perkEvent, void* data)
{
	switch(perkEvent)
	{
	case EPE_GrenadeLaunched:
		{
			STrailInfo* pTrailInfo = static_cast<STrailInfo*>(data);
			CProjectile *pProj = pTrailInfo->pProjectile;
			if (ShouldTrackGrenade(pProj))
			{
				if(m_trackedGrenades.size() < k_maxGrenadeTrails)
				{
					m_trackedGrenades.push_back(STrackedGrenade(pProj->GetEntityId()));
				}
			}
			break;
		}
	case EPE_GrenadeDestroyed:
		{
			STrailInfo* pTrailInfo = static_cast<STrailInfo*>(data);
			const int removedProjId = pTrailInfo->pProjectile->GetEntityId();
			const int grenadeCount = m_trackedGrenades.size();
			for(int i = 0; i < grenadeCount; i++)
			{
				if(m_trackedGrenades[i].m_projId == removedProjId)
				{
					m_trackedGrenades.removeAt(i);
					return;
				}
			}
			break;
		}
	case EPE_BulletTrail:
		{
			if(m_ownerPlayer->IsClient())
			{
				STrailInfo* pTrailInfo = static_cast<STrailInfo*>(data);
				CProjectile *pProj = pTrailInfo->pProjectile;
				Vec3 currentPos = pTrailInfo->pos;
				Vec3 closestPoint(0.0f, 0.0f, 0.0f);

				if(ShouldCreateBulletTrail(pProj, currentPos, closestPoint))
				{
					int tracerIdx = CreateBulletTrail(pProj->GetInitialPos(), currentPos,pProj->GetEntityId());
					pProj->BindToThreatTrailTracer(tracerIdx);

					CAudioSignalPlayer::JustPlay(m_threatBulletSignalId, closestPoint);
#if 0
					IPersistantDebug *pDebug = gEnv->pGame->GetIGameFramework()->GetIPersistantDebug();
					const Vec3& pos = pProj->GetInitialPos();
					pDebug->Begin("CThreatAwarenessPerk::HandleEvent", true);
					pDebug->AddSphere(closestPoint, 1.0f, ColorF(0.0f,0.0f,1.0f,1.0f), 5.0f);
					pDebug->AddLine( pos, currentPos, ColorF(1.0f,0.0f,0.0f,1.0f), 120.0f);
#endif
					CCCPOINT(Perk_ThreatTrails_RenderBulletTrail);
				}
			}

			break;
		}
	case EPE_VisorTag:
		{
			assert(m_ownerPlayer->IsClient());
					
			const bool enemyTagged = *static_cast<const bool*>(data);
			if(enemyTagged)
			{
				g_pGame->GetPersistantStats()->IncrementClientStats(EIPS_TaggedEntitiesWithThreatAwareness);
			}
			break;
		}
	default:
		{
			CBasePerk::HandleEvent (perkEvent, data);
			break;
		}
	}
}

bool CThreatAwarenessPerk::ShouldTrackGrenade(const CProjectile* pProj)
{
	if(m_ownerPlayer->IsClient() && IsTier(eTierThree))
	{
		CGameRules *pGameRules = g_pGame->GetGameRules();
		if ((pGameRules->GetGameMode() == eGM_Gladiator) && (pGameRules->GetTeam(m_ownerPlayer->GetEntityId()) == 2))
		{
			return false;
		}

		const SAmmoParams& ammoParams = pProj->GetAmmoParams();
		CRY_ASSERT(ammoParams.bulletType == -1);

		return (pProj->GetOwnerId() != m_ownerPlayer->GetEntityId()
#ifndef _RELEASE
			|| CPerkManager::GetInstance()->GetVars()->perk_particleTypesGenerateOnWho == 2
#endif
			) &&
			pProj->GetEntity()->GetParent() == NULL;
	}

	return false;
}


//Not pretty. Sorry. - Rich S
bool CThreatAwarenessPerk::GladiatorCheck(const CProjectile* pProj)
{
	CGameRules *pGameRules = g_pGame->GetGameRules();

	IEntity * pOwnerEntity = gEnv->pEntitySystem->GetEntity(pProj->GetOwnerId());

	if (m_ownerPlayer->IsFriendlyEntity(pProj->GetOwnerId()) == true)
	{
		return pGameRules->GetTeam(m_ownerPlayer->GetEntityId()) == 2;
	}
	else
	{
		return pGameRules->GetTeam(m_ownerPlayer->GetEntityId()) != 2;
	}
}

bool CThreatAwarenessPerk::ShouldCreateBulletTrail(const CProjectile* pProj, const Vec3 currentPos, Vec3 &closestPoint)
{
	CGameRules *pGameRules = g_pGame->GetGameRules();
	if (pGameRules->GetGameMode() == eGM_Gladiator)
	{
		if(GladiatorCheck(pProj))
		{
			const SAmmoParams& ammoParams = pProj->GetAmmoParams();
			return ((ammoParams.bulletType != -1) && (ammoParams.physicalizationType == ePT_Particle) && !pProj->CheckAnyProjectileFlags(CProjectile::ePFlag_threatTrailEmitted));
		}
		else
			return false;
	}

	if( (!gEnv->bMultiplayer || IsTier(CBasePerk::eTierThree)) && CPlayerPerkParticleInfo::ShouldGenerateEffectsForEntity(pProj->GetOwnerId(), m_ownerPlayer, ePPPEI_Projectile) )
	{
		const SAmmoParams& ammoParams = pProj->GetAmmoParams();
		if((ammoParams.bulletType != -1) && (ammoParams.physicalizationType == ePT_Particle) && !pProj->CheckAnyProjectileFlags(CProjectile::ePFlag_threatTrailEmitted))
		{
			const CPerkManager::SPerkVars * perkVars = CPerkManager::GetInstance()->GetVars();
			const Vec3& initialPos(pProj->GetInitialPos());
			const Vec3 &playerPos = m_ownerPlayer->GetEntity()->GetPos();
			if(Distance::Point_LineSq(playerPos, initialPos, currentPos, closestPoint) < sqr(perkVars->perk_threatTrails_BulletRenderRange))
			{
				const Vec3 bulletDir = (currentPos - initialPos);
				const Vec3 playerDir = (playerPos - initialPos);
				if ((bulletDir.dot(playerDir) > 0.f) || (pProj->GetOwnerId() == m_ownerPlayer->GetEntityId()))
				{
					return true;
				}
			}
		}
	}

	return false;
}

void CThreatAwarenessPerk::Update(const float dt)
{
	int grenadeCount = m_trackedGrenades.size();
	for(int i = 0; i < grenadeCount; i++)
	{
		bool remove = false;
		CProjectile *pProjectile = g_pGame->GetWeaponSystem()->GetProjectile(m_trackedGrenades[i].m_projId);
		if(pProjectile)
		{
			if (pProjectile->CheckAnyProjectileFlags(CProjectile::ePFlag_launched))
			{
				const CPerkManager::SPerkVars * perkVars = CPerkManager::GetInstance()->GetVars();
				Vec3 projectilePos = pProjectile->GetEntity()->GetWorldPos();

				float thresholdDistance = perkVars->perk_threatTrails_GrenadeRenderRange;
				if ((gEnv->bMultiplayer == false) && IsTier(eTierSPMaximum))
				{
					thresholdDistance = perkVars->perk_threatTrails_GrenadeRenderRange_MaximumSP;
				}

				if (Distance::Point_PointSq(projectilePos, m_ownerPlayer->GetEntity()->GetPos()) < sqr(thresholdDistance))
				{
					AttachGrenadeTrail(pProjectile->GetEntity(), m_ownerPlayer->IsFriendlyEntity(pProjectile->GetOwnerId()) != 0);
					CAudioSignalPlayer::JustPlay(m_threatGrenadeSignalId, pProjectile->GetEntityId());
					CCCPOINT(Perk_ThreatTrails_RenderGrenadeTrail);
					remove = true;
				}
			}
		}
		else
		{
			remove = true;
		}
		if (remove)
		{
			m_trackedGrenades.removeAt(i);
			i--;
			grenadeCount--;
		}
	}
}

int CThreatAwarenessPerk::CreateBulletTrail(const Vec3 &initialPos, const Vec3 &currentPos, EntityId bulletId)
{
	const CPerkManager::SPerkVars * perkVars = CPerkManager::GetInstance()->GetVars();

	CTracerManager::STracerParams tracerParams;
	//tracerParams.geometry = "Objects/effects/weapons/cw2_threat_trails_tracer.cgf";
	tracerParams.effect = "perk_fx.threat.ThreatAwareness";
	tracerParams.position = initialPos;
	//Ensure the tracer travels a small amount during the first update or it'll be deleted instantly
	tracerParams.position -= (currentPos-initialPos).GetNormalized() * 0.01f;
	tracerParams.destination = currentPos;
	tracerParams.speed = perkVars->perk_threatTrails_BulletSpeedScale;
	tracerParams.lifetime = perkVars->perk_threatTrails_BulletRenderTime;
	tracerParams.delayBeforeDestroy = perkVars->perk_threatTrails_BulletRenderTime;
	tracerParams.scaleToDistance = true;
	tracerParams.startFadeOutTime = perkVars->perk_threatTrails_BulletFadeStartTime;
	tracerParams.scale = perkVars->perk_threatTrails_BulletThickness;
	tracerParams.geometryOpacity = perkVars->perk_threatTrails_BulletOpacity;
	tracerParams.updateDestPosFromBullet = (bulletId != 0);
	tracerParams.dontTranslate = !tracerParams.updateDestPosFromBullet;

	int tracerIdx = g_pGame->GetWeaponSystem()->GetTracerManager().EmitTracer(tracerParams,bulletId);
	return tracerIdx;
}

void CThreatAwarenessPerk::AttachGrenadeTrail(IEntity* pProj, bool friendly)
{
	CryFixedStringT<128> effectName;	//perk_fx.threat.trail_[friendly|enemy]
	effectName.Format("perk_fx.threat.trail_%s", friendly ? "friendly" : "enemy");
	IParticleEffect *pEffect = gEnv->pParticleManager->FindEffect(effectName);
	if (pEffect)
	{
		pProj->LoadParticleEmitter(-1, pEffect);
	}
}

