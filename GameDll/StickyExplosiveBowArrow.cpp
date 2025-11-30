#include "StdAfx.h"
#include "StickyExplosiveBowArrow.h"
#include "HUD/HUDEventWrapper.h"
#include "HUD/HUDTypes.h"
#include "HUD/HUDEventDispatcher.h"

CRY_IMPLEMENT_GTI(CStickyExplosiveBowArrow, CProjectile);

//------------------------------------------
CStickyExplosiveBowArrow::CStickyExplosiveBowArrow()
	: m_stickyProjectile(false)
	//, m_beepingSoundId(INVALID_SOUNDID)
	, m_timeSinceLastFlash(0.f)
	, m_flashInterval(1.f)
{
}

//------------------------------------------------------------------------
CStickyExplosiveBowArrow::~CStickyExplosiveBowArrow()
{
	DisplayStuckWithArrowHint(false); 
}

//------------------------------------------------------------------------
bool CStickyExplosiveBowArrow::Init( IGameObject *pGameObject )
{
	bool bSuccess = CProjectile::Init(pGameObject);
	if (bSuccess)
	{
		// Need to clone the material so that multiple arrows can blink independently
		IEntityRenderProxy *pRenderProxy = (IEntityRenderProxy*)GetEntity()->GetProxy(ENTITY_PROXY_RENDER);
		if (pRenderProxy)
		{
			IMaterial *pOriginalMaterial = pRenderProxy->GetRenderMaterial(0);
			if (pOriginalMaterial)
			{
				IMaterial *pCloned = pOriginalMaterial->GetMaterialManager()->CloneMultiMaterial(pOriginalMaterial, NULL);
				pRenderProxy->SetSlotMaterial(0, pCloned);

				m_pMaterial = pCloned;
			}
		}
	}
	return bSuccess;
}

//------------------------------------------------------------------------
void CStickyExplosiveBowArrow::Release()
{
	StopSound();

	CProjectile::Release();
}

//------------------------------------------------------------------------
void CStickyExplosiveBowArrow::FullSerialize(TSerialize ser)
{
	CProjectile::FullSerialize(ser);
	m_stickyProjectile.Serialize(ser);
}

//------------------------------------------------------------------------
bool CStickyExplosiveBowArrow::NetSerialize(TSerialize ser, EEntityAspects aspect, uint8 profile, int pflags)
{
	bool bWasStuck = m_stickyProjectile.IsStuck();
	
	m_stickyProjectile.NetSerialize(this, ser, aspect);

	if (!bWasStuck && m_stickyProjectile.IsStuck())
	{
		OnStuck();
	}

	return CProjectile::NetSerialize(ser, aspect, profile, pflags);
}

NetworkAspectType CStickyExplosiveBowArrow::GetNetSerializeAspects()
{
	return CProjectile::GetNetSerializeAspects() | m_stickyProjectile.GetNetSerializeAspects();
}

//------------------------------------------
void CStickyExplosiveBowArrow::HandleEvent(const SGameObjectEvent &event)
{
	if (CheckAnyProjectileFlags(ePFlag_destroying))
		return;

	CProjectile::HandleEvent(event);

	if (gEnv->bServer && (event.event == eGFE_OnCollision) && (!m_stickyProjectile.IsStuck()))
	{
		EventPhysCollision *pCollision = (EventPhysCollision *)event.ptr;

		float bouncy, friction;
		uint32 pierceabilityMat;
		gEnv->pPhysicalWorld->GetSurfaceParameters(pCollision->idmat[1], bouncy, friction, pierceabilityMat);
		pierceabilityMat &= sf_pierceable_mask;

		const uint32 pierceabilityProj = GetAmmoParams().pParticleParams ? GetAmmoParams().pParticleParams->iPierceability : 13;
		const bool collidedWater = s_materialLookup.IsMaterial(pCollision->idmat[1], CProjectile::SMaterialLookUp::eType_Water);
		if ((pierceabilityMat > pierceabilityProj) && !collidedWater)
			return;

		CStickyProjectile::SStickParams stickParams(this, pCollision, CStickyProjectile::eO_AlignToVelocity );
		m_stickyProjectile.Stick(stickParams);

		if (m_stickyProjectile.IsStuck())
		{
			NotifyStuckedArrowToAIAgents(stickParams);
			OnStuck();
		}
	}
}

void CStickyExplosiveBowArrow::NotifyStuckedArrowToAIAgents(const CStickyProjectile::SStickParams& stickParams)
{
	if(gEnv->pAISystem)
	{
		// Notify everyone the presence of an explosive stimulus on the arrow position
		IEntity *pOwnerEntity = gEnv->pEntitySystem->GetEntity(m_ownerId);
		if(pOwnerEntity)
		{
			const float notificationRange(10.0f);
			SAIStimulus stim(AISTIM_EXPLOSION, 0, pOwnerEntity->GetId(), 0,
				GetEntity()->GetPos(), ZERO, notificationRange);
			gEnv->pAISystem->RegisterStimulus(stim);	
		}
	}
}

//------------------------------------------
void CStickyExplosiveBowArrow::Update( SEntityUpdateContext &ctx, int updateSlot )
{
	if ((updateSlot == 0) && (m_stickyProjectile.IsStuck()))
	{
		float fTimer = m_timeSinceLastFlash;
		fTimer += ctx.fFrameTime;
		m_timeSinceLastFlash = fTimer;

		const float interval = m_flashInterval;
		const float halfInterval = (interval * 0.5f);
		fTimer -= halfInterval;
		fTimer = fabs(fTimer);
		fTimer /= halfInterval;
		fTimer = (fTimer * fTimer * fTimer);

		float fValue = fTimer * 50.f;

		if (m_pMaterial)
		{
			IMaterial *pSubMaterial = m_pMaterial->GetSafeSubMtl(5);
			bool bResult = pSubMaterial->SetGetMaterialParamFloat( "glow", fValue, false );
			CRY_ASSERT(bResult && "Failed to set arrow glow");
		}

		if (m_timeSinceLastFlash > interval)
		{
			m_timeSinceLastFlash -= interval;
			m_flashInterval = interval * 0.8f;
		}
	}

	CProjectile::Update(ctx, updateSlot);
}

//------------------------------------------
void CStickyExplosiveBowArrow::Launch( const Vec3 &pos, const Vec3 &dir, const Vec3 &velocity, float speedScale/*=1.0f*/ )
{
	CProjectile::Launch(pos, dir, velocity, speedScale);

	OnLaunch();
}

//------------------------------------------
void CStickyExplosiveBowArrow::OnStuck()
{
	float lifetime = m_pAmmoParams->lifetime;
	if (lifetime > 0.0f)
	{
		GetEntity()->SetTimer(ePTIMER_LIFETIME, (int)(lifetime*1000.0f));
	}

	/*ISound* pSound = gEnv->pSoundSystem->CreateSound("Sounds/w_bow:bow_handling:bow_timer", FLAG_SOUND_ADD_TO_CACHE);
	if (pSound)
	{
		pSound->SetSemantic(eSoundSemantic_Projectile);
		
		IEntityAudioProxyPtr pIEntityAudioProxy = crycomponent_cast<IEntityAudioProxyPtr>(GetEntity()->CreateProxy(ENTITY_PROXY_AUDIO));
		if(pIEntityAudioProxy)
		{
			const bool bResult = pIEntityAudioProxy->PlaySound(pSound);
			if (!bResult)
			{
				pSound->Stop();
			}
			else
			{
				m_beepingSoundId = pSound->GetId();
			}
		}
	}*/

	if(const EntityId targetId = m_stickyProjectile.GetStuckEntityId())
	{
		ReportHit(targetId);
	}

	DisplayStuckWithArrowHint(true); 
}

//------------------------------------------
void CStickyExplosiveBowArrow::Explode( const SExplodeDesc& explodeDesc)
{
	StopSound();

	CProjectile::Explode(explodeDesc);
}

//------------------------------------------
void CStickyExplosiveBowArrow::OnExplosion( const ExplosionInfo &explosion )
{
	if ((explosion.projectileId != 0) && (explosion.projectileId == GetEntityId()))
	{
		StopSound();
	}

	CProjectile::OnExplosion(explosion);
}

//------------------------------------------
void CStickyExplosiveBowArrow::StopSound()
{
	/*if (m_beepingSoundId != INVALID_SOUNDID)
	{
		IEntityAudioProxy *pProxy = static_cast<IEntityAudioProxy*>(GetEntity()->GetProxy(ENTITY_PROXY_AUDIO));
		if (pProxy)
		{
			pProxy->StopSound(m_beepingSoundId);
			m_beepingSoundId = INVALID_SOUNDID;
		}
	}*/
}

void CStickyExplosiveBowArrow::DisplayStuckWithArrowHint( const bool bShouldDisplay )
{
	const bool bDisplayStuckArrowHintEnabled = gEnv->bMultiplayer; 
	const EntityId stuckEntityId = m_stickyProjectile.GetStuckEntityId();
	if(bDisplayStuckArrowHintEnabled)
	{
		const EntityId clientId = gEnv->pGame->GetIGameFramework()->GetClientActorId();
		if(stuckEntityId == clientId)
		{
			const char* pInteraction = "@ui_msg_client_stuck_with_explosive_arrow";
			if (bShouldDisplay)
			{
				SHUDEventWrapper::SetInteractionMsg(eHIMT_HELPERHINT, pInteraction, g_pGameCVars->g_nanoBowStuckWithArrowHintDuration, false, "attack1_xi", "crysis2_common");
			}
			else
			{
				SHUDEventWrapper::ClearInteractionMsg(eHIMT_HELPERHINT, pInteraction);
			}
		}
		else if(GetOwnerId() == clientId && stuckEntityId)
		{
			//We just hit somebody with an explosive arrow.
			if(bShouldDisplay)
			{
				IActor* pActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(stuckEntityId);
				if(pActor)
				{
					CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_OnTargetStuck));
				}
			}
		}
	}
}

