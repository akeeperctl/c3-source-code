#include "StdAfx.h"
#include "StampPerk.h"

#include "GameCVars.h"
#include "SShootHelper.h"
#include "Player.h"
#include "Game.h"
#include "GameActions.h"
#include "HUD/HUDEventWrapper.h"
#include "GameCodeCoverage/GameCodeCoverageTracker.h"
#include "GameRules.h"
#include "Weapon.h"
#include "PlayerStateUtil.h"
#include "PlayerPluginEventDistributor.h"
#include "PlayerAnimation.h"
#include "WeaponSystem.h"
#include "AmmoParams.h"
#include <IPhysics.h>
#include "GameRulesModules/IGameRulesObjectivesModule.h"

static const Vec3  s_k_maxVec (FLT_MAX, FLT_MAX, FLT_MAX);
#define STAMP_NULL_POS  s_k_maxVec
#define STAMP_NULL_DMG  0
#define STAMP_NULL_RAD  0.f
#define STAMP_AMMO_TYPE "stamp"

class CStampAction : public TPlayerAction
{
public:
	DEFINE_ACTION("Stamp");

	CStampAction()
		:	TPlayerAction(PP_PlayerActionUrgent, PlayerMannequin.fragmentIDs.stamp)
		, m_hasExited(false)
	{
	}

	virtual void Enter()
	{
		TPlayerAction::Enter();

		const EntityId rootEntityId = GetRootScope().GetEntityId();
		CPlayer &player = *static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(rootEntityId));

		player.HolsterItem_NoNetwork(true);

		if( player.IsClient() )
		{
			player.LockInteractor(player.GetEntityId(), true);

			PlayerCameraAnimationSettings cameraAnimationSettings;
			cameraAnimationSettings.positionFactor = 1.0f;
			cameraAnimationSettings.rotationFactor = 1.0f;
			player.PartialAnimationControlled( true, cameraAnimationSettings );
		}
	}

	virtual void Exit()
	{
		TPlayerAction::Exit();

		if (!m_hasExited)
		{
			const EntityId rootEntityId = GetRootScope().GetEntityId();
			CPlayer &player = *static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(rootEntityId));

			if(!player.IsSwimming())
			{
				player.HolsterItem_NoNetwork(false, true);
			}

			if( player.IsClient() )
			{
				player.LockInteractor(player.GetEntityId(), false);
				player.PartialAnimationControlled( false, PlayerCameraAnimationSettings() );
			}
			m_hasExited = true;
		}
	}

	virtual EStatus Update(float timePassed)
	{
		const EntityId rootEntityId = GetRootScope().GetEntityId();
		CPlayer &player = *static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(rootEntityId));

		Vec3 currentLook = player.GetEntity()->GetWorldTM().GetColumn1();
		currentLook.z = 0.0f;
		currentLook.NormalizeSafe(Vec3Constants<f32>::fVec3_OneY);
		player.SetForceLookAt(currentLook);

		return TPlayerAction::Update(timePassed);
	}

	void SetLanded()
	{
		if (m_fragmentID != PlayerMannequin.fragmentIDs.stampLand)
		{
			SetFragment(PlayerMannequin.fragmentIDs.stampLand);
		}
	}

	virtual void OnAnimationEvent(ICharacterInstance *pCharacter, const AnimEventInstance &event)
	{
		const EntityId rootEntityId = GetRootScope().GetEntityId();
		CPlayer &player = *static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(rootEntityId));

		if (event.m_EventNameLowercaseCRC32 == player.GetAnimationEventsTable().m_plugginTriggerId)
		{
			if (!player.IsSwimming() && player.IsClient() && (stricmp(event.m_CustomParameter, "unholsterWeapon") == 0))
			{
				player.HolsterItem_NoNetwork(false, false);
			}
		}	
	}
	
public: 
	bool m_hasExited;
};

CStampPerk::CStampPerk()
: m_stampAction(NULL)
{
	m_damage = STAMP_NULL_DMG;
	m_radius = STAMP_NULL_RAD;
	m_requestRaycastId = 0;

	m_remoteExpPos = STAMP_NULL_POS;

	m_impactEntityID = 0;
	m_state = ESS_none;
	m_BailoutTimer	= 0.0f;
	m_rechargeTimer = 0.0f;
	m_startHeight		= 0.0f;

	m_bStamping = false;

	m_stampFlags = eSF_None;

	if(gEnv->bMultiplayer)
	{
		CRY_ASSERT_MESSAGE(g_pGameCVars->pl_stampTier > (int)eTierInvalid && g_pGameCVars->pl_stampTier < (int)eTierMax, "CStampPerk - invalid tier level set in MP (cvar: pl_stampTier)");
		SetTier((EPerkTier)g_pGameCVars->pl_stampTier);
	}

	IEntityClass* pAmmoClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass( STAMP_AMMO_TYPE );
	if (pAmmoClass != NULL)
	{
		const SAmmoParams* pAmmoParams = g_pGame->GetWeaponSystem()->GetAmmoParams( pAmmoClass );
		if (pAmmoParams != NULL)
		{
			pAmmoParams->CacheResources();
		}
	}

}	

CStampPerk::~CStampPerk()
{
	if(m_requestRaycastId)
	{
		g_pGame->GetRayCaster().Cancel(m_requestRaycastId);
	}
}

bool CStampPerk::InRequiredState() const
{
	bool  is = false;

	// Check stats
	const SPlayerStats *pActorStats = static_cast<SPlayerStats*>(m_ownerPlayer->GetActorStats());
	if(pActorStats)
	{
		const CPerkManager::SPerkVars*  perkVars = CPerkManager::GetInstance()->GetVars();
		if((m_ownerPlayer->CPlayer::GetActorStats()->inAir > perkVars->perk_Stamp_minAirTime) && !m_ownerPlayer->GetPickAndThrowEntity())
		{
			if(!m_ownerPlayer->HasHeavyWeaponEquipped() && m_ownerPlayer->HasBeenOffLedgeSince(0.5f))//possible to get into a state waiting for the damage event without this
			{
				IItem *pItem = m_ownerPlayer->GetCurrentItem(false);
				if(pItem && (!pItem->IsBusy() || gEnv->bMultiplayer))
				{
					if (m_state == ESS_jumping)
					{
						is = (perkVars->perk_Stamp_enableForNormalJump > 0);
					}
					else if (m_state == ESS_powerJumping)
					{
						is = (perkVars->perk_Stamp_enableForPowerJump > 0);
					}
					else if (m_state == ESS_none)
					{
						is = (perkVars->perk_Stamp_enableForFalling > 0);
					}
				}
			}
		}
	}

	if (is && !gEnv->bMultiplayer)
	{
		// Check enough suit energy
		const SNanoSuitEnergy& suitEnergy = m_ownerPlayer->GetActorSuitGameParameters().GetEnergy();				
		is = ((suitEnergy.Get() / suitEnergy.GetMaxEnergy()) >= 0.01f);
	}

	if(is)
	{
		if(IItem* pCurrentItem = m_ownerPlayer->GetCurrentItem())
		{
			is = pCurrentItem->GetEntity()->GetClass() != CItem::sBinocularsClass;
		}
	}

	return is;
}


void CStampPerk::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	CBasePerk::Enter(pEventDist);

	pEventDist->RegisterEvents(this, EPE_Reset, EPE_Spawn, EPE_StampMelee, EPE_Jump, EPE_PowerJump);
	pEventDist->RegisterEvents(this, EPE_EnterSwimming, EPE_Die, EPE_RequestItemUse, EPE_Landed, EPE_AnimationEvent, EPE_HostMigrationFinished);
}

void CStampPerk::HandleEvent(EPlayerPlugInEvent perkEvent, void* data)
{
	switch(perkEvent)
	{
		case EPE_Reset:
		case EPE_Spawn:
		{
			m_rechargeTimer = 0.f;
			if (g_pGame->GetHostMigrationState() == CGame::eHMS_NotMigrating)
			{
				SetState(ESS_none);
			}
			break;
		}
		case EPE_StampMelee:
		{
			if(CanTriggerStamp())
			{
				SOnActionData* actionData = static_cast<SOnActionData*>(data);

				if((actionData->activationMode == eIS_Pressed) || (!gEnv->bMultiplayer && actionData->activationMode == eIS_Down))
				{
					CCCPOINT(Perk_Stamp_Triggered);
					actionData->handled = true;
					m_rechargeTimer = CPerkManager::GetInstance()->GetVars()->perk_Stamp_rechargeTime;

					CreateAndQueueStampAction();

					CHANGED_NETWORK_STATE(m_ownerPlayer, CPlayer::ASPECT_PERK_STAMP_CLIENT);

					m_damage = STAMP_NULL_DMG;
					m_radius = STAMP_NULL_RAD;

					SetState(ESS_stamping);
					m_stampFlags &= ~(eSF_DamageDone | eSF_GoingDown);

					if(CWeapon* pWeapon = static_cast<CWeapon*>(m_ownerPlayer->GetWeapon(m_ownerPlayer->GetCurrentItemId(false))))
					{
						pWeapon->FumbleGrenade();
						pWeapon->CancelCharge();
					}

					SNanoSuitEvent event;
					event.event = eNanoSuitEvent_PERK_STAMP;
					m_ownerPlayer->SendActorSuitEvent(event);

					CNanoSuit *pNanoSuit = m_ownerPlayer->GetNanoSuit();
					if (pNanoSuit && (pNanoSuit->GetNanosuitType() != eNanoSuitType_Hunter && g_pGameCVars->g_infiniteCloak == 0))
					{
						SNanoSuitEvent nanSuitEvent;
						nanSuitEvent.event = eNanoSuitEvent_CLOAK_INTERFERENCE;
						nanSuitEvent.bParam = true;
						m_ownerPlayer->SendActorSuitEvent(nanSuitEvent);
					}

					m_startHeight = m_ownerPlayer->GetEntity()->GetWorldPos().z;
				}
			}
			break;
		}

		case EPE_Jump:
			if (!IsMidStamp())
			{
				SetState(ESS_jumping);
				m_stampFlags &= ~(eSF_HighEnoughToStamp);
			}
		break;

		case EPE_PowerJump:
			if (!IsMidStamp())
			{
				SetState(ESS_powerJumping);
				m_stampFlags &= ~(eSF_HighEnoughToStamp);
			}
		break;

		case EPE_EnterSwimming:
			CancelStamp();
		break;

		case EPE_Die:
		SetState(ESS_none);
		if((m_stampFlags & eSF_ShowingStampPrompt) != 0)
		{
			HideStampPrompt();
		}
		break;

		case EPE_RequestItemUse:
		if(!IsMidStamp())
		{
			SetState(ESS_blocked);
		}
		break;
		
		case EPE_Landed:
		{
			if (m_stampAction && m_state < ESS_awaitingDamageEvent && m_state!=ESS_none)
			{
				DoLanded(data);
			}
			else if((m_state == ESS_jumping) || (m_state == ESS_powerJumping))
			{
				SetState(ESS_none);
			}
		}
		break;

		case EPE_AnimationEvent:
		{
			if(m_state == ESS_awaitingDamageEvent && m_ownerPlayer->IsClient())
			{
				const char* pAnimParameter = static_cast<const char*>(data);
				PlayerPluginLog ("animEvent='%s' damage=%d state=%d", pAnimParameter, m_damage, m_state);

				if (strcmpi(pAnimParameter,"stampDamage") == 0)
				{
					PlayerPluginLog("About to do damage=%d because of receiving animation event '%s'", m_damage, pAnimParameter);
					DoDamage();
				}
			}
			else if (m_state == ESS_awaitingCompletionEvent)
			{
				const char* pAnimParameter = static_cast<const char*>(data);

				if (strcmpi(pAnimParameter,"unholsterWeapon") == 0)
				{
					if(m_ownerPlayer->IsClient())
					{
						if(!m_ownerPlayer->IsSwimming())
						{
							m_ownerPlayer->HolsterItem_NoNetwork(false, false);
						}

						m_ownerPlayer->LockInteractor(m_ownerPlayer->GetEntityId(), false);
		
						PlayerPluginLog("Unholstering weapon due to event");
					}
					SetState(ESS_none);
				}
			}

			break;
		}

		case EPE_HostMigrationFinished:
		{
			if (m_state == ESS_stamping)
			{
				CryLog("CStampPerk::HandleEvent() received EPE_HostMigrationFinished for %s while in state ESS_stamping", m_ownerPlayer->GetEntity()->GetName());
			}
			break;
		}

		default:
		{
			CBasePerk::HandleEvent(perkEvent, data);
			break;
		}
	}
}

void CStampPerk::DoLanded(void* pData)
{
	CCCPOINT(Perk_Stamp_HitGround);

	SLandedData*  pLanded = static_cast<SLandedData*>(pData);

	if (m_stampAction)
	{
		m_stampAction->SetLanded();
	}

	if (m_ownerPlayer->IsClient())
	{
		const CPerkManager::SPerkVars * perkVars = CPerkManager::GetInstance()->GetVars();
		float fallSpeed = pLanded->fallSpeed;

		m_impactEntityID = pLanded->targetId;

		//If you have impacted a player, add an addition fall speed to account for the extra height you're not falling
		if(pLanded->targetId)
		{
			fallSpeed += perkVars->perk_Stamp_directFallSpeedIncrease;
		}

		const float maximumTierFactor = (gEnv->bMultiplayer || !IsTier(eTierSPMaximum)) ? 1.0f : perkVars->perk_Stamp_hitScale_Maximum;

		m_damage = (int)((float)CalculateDamage(fallSpeed) * maximumTierFactor);
		m_radius = CalculateRadius(fallSpeed) * maximumTierFactor;

		SetState(ESS_awaitingDamageEvent);

		m_ownerPlayer->BlockMovementInputsForTime(IsTier(eTierThree) ? perkVars->perk_Stamp_zeroMovementInputsTime_tier3 : perkVars->perk_Stamp_zeroMovementInputsTime_tier1);
	}	
	else
	{
		m_radius = CalculateRadius(pLanded->fallSpeed);
		SetState(ESS_awaitingCompletionEvent);
		OnFinishStamp();

		if(pLanded->targetId)
		{
			IActor* pActor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(pLanded->targetId);
			if (pActor != NULL && pActor->IsClient())
			{
				CAudioSignalPlayer::JustPlay("Perk_Stamp_Stamped_On", pLanded->targetId);
			}
		}
	}
}

int CStampPerk::CalculateDamage(float fallspeed)
{
	const CPerkManager::SPerkVars* pPerkVars = CPerkManager::GetInstance()->GetVars();

	PlayerPluginAssert(pPerkVars->perk_Stamp_maxDamageSpeed > pPerkVars->perk_Stamp_minDamageSpeed, "Max damage speed %f, min damage speed %f", pPerkVars->perk_Stamp_maxDamageSpeed, pPerkVars->perk_Stamp_minDamageSpeed);
	PlayerPluginAssert(pPerkVars->perk_Stamp_maxDamage > pPerkVars->perk_Stamp_minDamage, "Max damage %f, min damage %f", pPerkVars->perk_Stamp_maxDamage, pPerkVars->perk_Stamp_minDamage);

	float clampedFallspeed = clamp_tpl(fallspeed, pPerkVars->perk_Stamp_minDamageSpeed, pPerkVars->perk_Stamp_maxDamageSpeed);

	float damageRange = pPerkVars->perk_Stamp_maxDamage - pPerkVars->perk_Stamp_minDamage;
	float fallspeedRange = pPerkVars->perk_Stamp_maxDamageSpeed - pPerkVars->perk_Stamp_minDamageSpeed;

	float normalizedFallspeed = (clampedFallspeed - pPerkVars->perk_Stamp_minDamageSpeed)/fallspeedRange;
	PlayerPluginAssert(normalizedFallspeed >= 0.0f && normalizedFallspeed <= 1.0f, "Normalized fall speed should be between 0 and 1, but it's %f", normalizedFallspeed);

	int damage = (int) ((normalizedFallspeed * damageRange) + pPerkVars->perk_Stamp_minDamage);

	PlayerPluginLog("Fallspeed %.2f equates to Damage %d", fallspeed, damage);
	return damage;
}

float CStampPerk::CalculateRadius(float fallspeed)
{
	const CPerkManager::SPerkVars* pPerkVars = CPerkManager::GetInstance()->GetVars();

	float clampedFallspeed = clamp_tpl(fallspeed, pPerkVars->perk_Stamp_minDamageSpeed, pPerkVars->perk_Stamp_maxDamageSpeed);

	float damageRadiusRange = pPerkVars->perk_Stamp_maxRadius - pPerkVars->perk_Stamp_minRadius;
	float fallspeedRange = pPerkVars->perk_Stamp_maxDamageSpeed - pPerkVars->perk_Stamp_minDamageSpeed;

	float normalizedFallspeed = (clampedFallspeed - pPerkVars->perk_Stamp_minDamageSpeed)/fallspeedRange;
	PlayerPluginAssert(normalizedFallspeed >= 0.0f && normalizedFallspeed <= 1.0f, "Normalized fall speed should be between 0 and 1, but it's %f", normalizedFallspeed);

	float radius = ((normalizedFallspeed * damageRadiusRange) + pPerkVars->perk_Stamp_minRadius);

	PlayerPluginLog("Fallspeed %.2f equates to Radius %.2f", fallspeed, radius);

	return radius;
}

const void* CStampPerk::GetData(EPlayerPlugInData dataType)
{
	switch(dataType)
	{
		case EPD_Stamp:
		{
			return &m_bStamping;
		}
	}

	return NULL;
}

bool CStampPerk::CanTriggerStamp()
{
	if(gEnv->bMultiplayer)
	{
		if(!m_ownerPlayer->HasNanoSuit() || m_ownerPlayer->IsDead())
		{
			return false;
		}

		//This could be NULL e.g. during ~CGameRules which will send out input events
		CGameRules* pGameRules = g_pGame->GetGameRules();
		if (pGameRules == NULL)
		{
			return false;
		}
		IGameRulesObjectivesModule *pObjectivesModule = pGameRules->GetObjectivesModule();
		if(pObjectivesModule)
		{
			//Disallow stamp usage whilst using carry objective (animation makes no sense)
			if(pObjectivesModule->CheckIsPlayerEntityUsingObjective(m_ownerPlayer->GetEntityId()))
			{
				return false;
			}
		}

		if(InAntiGravWell())
		{
			return false;
		}
	}

	if(m_rechargeTimer <= 0.f && InRequiredState() && InRequiredSuitMode())
	{
 		float height = CPerkManager::GetInstance()->GetVars()->perk_Stamp_minHeight;

		if(height > 0.f)
		{
			RequestRaycast(height);
		}
		else
		{
			m_stampFlags |= eSF_HighEnoughToStamp;
		}
	}
	else
	{
		m_stampFlags &= ~eSF_HighEnoughToStamp;
	}
	
	return (m_stampFlags & eSF_HighEnoughToStamp) != 0;
}

bool CStampPerk::InAntiGravWell() const
{
	if(IPhysicalWorld *pPhysicalWorld = GetISystem()->GetIPhysicalWorld())
	{
		AABB playerBounds;
		m_ownerPlayer->GetEntity()->GetWorldBounds(playerBounds);
		Vec3 gravity; MARK_UNUSED gravity;
		pe_params_buoyancy pb;
		pPhysicalWorld->CheckAreas(playerBounds.GetCenter(), gravity, &pb, 0);

		if( gravity.z > -9.0 )
		{
			return true;
		}
	}

	return false;
}

void CStampPerk::CancelStamp()
{
	if( m_ownerPlayer->IsClient() )
	{
		m_ownerPlayer->LockInteractor(m_ownerPlayer->GetEntityId(), false);
	}

	SetState(ESS_none);

	if (m_stampAction)
	{
		m_stampAction->ForceFinish();
		SAFE_RELEASE(m_stampAction);
	}
}

void CStampPerk::RequestRaycast(float height)
{
	if(m_requestRaycastId == 0 && m_ownerPlayer->IsClient())
	{
		IEntity* pEntity = m_ownerPlayer->GetEntity();

		const Vec3 startPos = pEntity->GetWorldPos();
		const Vec3 dir = Vec3(0.f, 0.f, -height);
		
		const int objTypes = ent_all & ~ent_living;
		const int flags = (geom_colltype_ray<<rwi_colltype_bit)|rwi_colltype_any|rwi_force_pierceable_noncoll|rwi_ignore_solid_back_faces|rwi_pierceability(15);

		const int nSkipEnts = 1;
		IPhysicalEntity* pSkipEnt = pEntity->GetPhysics();

		CRY_ASSERT(pSkipEnt);

		if(pSkipEnt)
		{
			m_requestRaycastId = g_pGame->GetRayCaster().Queue(
				RayCastRequest::HighPriority,
				RayCastRequest(startPos, dir,
				objTypes,
				flags,
				&pSkipEnt,
				nSkipEnts),
				functor(*this, &CStampPerk::OnRayCastDataReceived));
		}
	}
}

void CStampPerk::OnRayCastDataReceived( const QueuedRayID& rayID, const RayCastResult& result )
{
	if (rayID == m_requestRaycastId)
	{
		m_requestRaycastId = 0;

		if(result.hitCount <= 0)
			m_stampFlags |= eSF_HighEnoughToStamp;
		else
			m_stampFlags &= ~eSF_HighEnoughToStamp;
	}
}

void CStampPerk::Update(const float dt)
{
	bool goingDown = false;

	const SPlayerStats *pActorStats = static_cast<SPlayerStats*>(m_ownerPlayer->GetActorStats());
	const Vec3 &velocity = m_ownerPlayer->GetActorPhysics().velocity;
	const float velocityTolerance = 0.1f;
	if (velocity.z < -velocityTolerance)
	{
		goingDown = true;
	}

	if(m_state == ESS_blocked && !m_ownerPlayer->IsJumping())
	{
		SetState(ESS_none);
	}

	if (m_stampAction != NULL && m_stampAction->m_hasExited )
	{
		SAFE_RELEASE(m_stampAction);

		CRY_ASSERT_MESSAGE(!m_bStamping, "m_bStamping should already be false at this point");

		m_glassBreakerPhantom.Sleep(); 
		
		CHANGED_NETWORK_STATE(m_ownerPlayer, CPlayer::ASPECT_PERK_STAMP_CLIENT);
	}

	if (m_state == ESS_stamping && InAntiGravWell())
	{
		CancelStamp();
	}

	if(m_ownerPlayer->IsClient())
	{
		m_rechargeTimer = max(m_rechargeTimer - dt, 0.f);

		const bool canTriggerStamp = CanTriggerStamp();

		if (canTriggerStamp)
		{
			if((m_stampFlags & eSF_ShowingStampPrompt) == 0)
			{
				CCCPOINT(Perk_Stamp_ShowPrompt);
				SHUDEventWrapper::InteractionRequest(true, "@ui_prompt_stamp", "crouch", "crysis2_common", 99.0f);
				m_stampFlags |= eSF_ShowingStampPrompt;
			}
		}
		else if ( (m_stampFlags & eSF_ShowingStampPrompt) != 0 )
		{
			HideStampPrompt();
		}

		if (IsMidStamp())
		{
			if(!m_stampAction)
			{
				Vec3 currentLook = m_ownerPlayer->GetEntity()->GetWorldTM().GetColumn1();
				currentLook.z = 0.0f;
				currentLook.NormalizeSafe(Vec3Constants<f32>::fVec3_OneY);
				m_ownerPlayer->SetForceLookAt(currentLook);
			}
			else
			{
				m_glassBreakerPhantom.Update(*(m_ownerPlayer->GetEntity())); 
			}
		}

		if (m_state == ESS_stamping)
		{
			if (goingDown)
			{
				m_stampFlags |= eSF_GoingDown;
			}
			else if ( (m_stampFlags & eSF_GoingDown) != 0 )
			{
				// If the player was going downwards but has stopped falling for whatever reason then trigger the stamp
				// This can happen when the player gets stuck on some geometry but doesn't actually "land"
				SLandedData data(pActorStats->fallSpeed, 0);
				HandleEvent(EPE_Landed, &data);		
			}
		}
	}

	// If we are moving downward we might not be stuck in a state, but falling whilst in the midair 'stamp loop'
	if (IsMidStamp() && !goingDown)
	{
		if ((m_BailoutTimer += dt) >= g_pGame->GetCVars()->pl_stampTimeout)
		{
			// We've been stuck in a stamping state for too long - force into the next state.
			IncrementState();
		}
	}
}

void CStampPerk::IncrementState()
{
	// This function is purely to help bail out of stamp when stuck in a state.
	assert(m_BailoutTimer >= g_pGame->GetCVars()->pl_stampTimeout && "StampPerk::IncrementState() is being called when bailout timer hasn't maxxed out");
	EStampState newState = ESS_none;

	switch (m_state)
	{
		case ESS_stamping:
		case ESS_awaitingDamageEvent:
			newState = ESS_awaitingCompletionEvent;
			break;
		case ESS_awaitingCompletionEvent:
			{
				if(m_ownerPlayer->IsClient())
				{
					if(!m_ownerPlayer->IsSwimming())
					{
						m_ownerPlayer->HolsterItem_NoNetwork(false, false);
					}
					
					m_ownerPlayer->LockInteractor(m_ownerPlayer->GetEntityId(), false);
				}
				newState = ESS_none;
			}
			break;
		default:
			assert(0 && "Cannot get stuck in current state.");
			return;
			break;
	}

	CryLog("[Stamp] IncrementState() called. Moving from state %d to %d. Timer: %f", m_state, newState, m_BailoutTimer);
	SetState(newState);
}

void CStampPerk::NetSerialize(TSerialize ser, EEntityAspects aspect, uint8 profile, int flags)
{
	if(aspect == CPlayer::ASPECT_PERK_STAMP_CLIENT)
	{
		NET_PROFILE_SCOPE("Stamp", ser.IsReading());

		bool damageDone = ((m_stampFlags & eSF_DamageDone) != 0);

		ser.Value("stamp", m_bStamping, 'bool');
		ser.Value("damageDone", damageDone, 'bool');
		ser.Value("stamp_dmg", m_damage, 'ui9');
		ser.Value("stamp_rad", m_radius, 'rad0');
		ser.Value("stamp_expPos", m_remoteExpPos, 'wrld');

		if(ser.IsReading())
		{
			//IsInAir check prevents variable packet latency from getting remote players stuck in the 'stamping' pose if
			//	they land before the stamp action reaches the client.
			if (m_bStamping && !m_stampAction && m_ownerPlayer->IsInAir())
			{
				CreateAndQueueStampAction();
				SetState(ESS_stamping);
			}
			else if(gEnv->bServer && damageDone &&  (m_stampFlags & eSF_DamageDone) == 0)
			{
				CRY_ASSERT_MESSAGE((m_damage != STAMP_NULL_DMG), "A valid explosion damage value has not been serialized");
				CRY_ASSERT_MESSAGE((m_radius != STAMP_NULL_RAD), "A valid explosion radius has not been serialized");
				SShootHelper::Explode(m_ownerPlayer->GetEntityId(), 0, "stamp", m_remoteExpPos, Vec3(0.f,0.f,1.f), m_damage, m_radius, true);
			}

			if(damageDone)
				m_stampFlags |= eSF_DamageDone;
			else
				m_stampFlags &= ~eSF_DamageDone;
		}
	}
}

void CStampPerk::CreateAndQueueStampAction()
{
	IActionController *pActionController = m_ownerPlayer->GetAnimatedCharacter()->GetActionController();
	m_stampAction = new CStampAction();
	m_stampAction->AddRef();
	pActionController->Queue(*m_stampAction);
}

void CStampPerk::SetState(EStampState state)
{
	if (m_state != state)
	{
 		bool wasStamping = m_bStamping;
 		m_bStamping = IsMidStamp(state);
		m_BailoutTimer = 0.0f;

		if(m_ownerPlayer->IsClient() && (wasStamping != m_bStamping))
		{
			CHANGED_NETWORK_STATE(m_ownerPlayer, CPlayer::ASPECT_PERK_STAMP_CLIENT);

			if(!m_bStamping)
			{
				m_glassBreakerPhantom.Sleep(); 
			}
		}

		m_state = state;
	}
}

void CStampPerk::OnFinishStamp()
{
	EntityId entityId = m_ownerPlayer->GetEntityId();
	CAudioSignalPlayer::JustPlay("Perk_Stamp", entityId);

	SNanoSuitEvent event;	//technically it's not a shot but we want to nanosuit to react in the same way
	event.event = eNanoSuitEvent_SHOT;
	m_ownerPlayer->SendActorSuitEvent(event);

	SShootHelper::DoLocalExplodeEffect(entityId, "stamp", m_ownerPlayer->GetEntity()->GetPos(), Vec3(0.f,0.f,1.f), m_radius);

	if (IAIObject* pIAObj = m_ownerPlayer->GetEntity()->GetAI())
		pIAObj->Event(AIEVENT_PLAYER_STAMP_MELEE, 0);
}

void CStampPerk::DoDamage()
{
	CRY_ASSERT(m_damage > STAMP_NULL_DMG);
	CRY_ASSERT((m_radius > STAMP_NULL_RAD));
	CRY_ASSERT(m_ownerPlayer->IsClient());
	
	CCCPOINT(Perk_Stamp_DoDamage);
		
	OnFinishStamp();

	IEntity* pOwnerEntity = m_ownerPlayer->GetEntity();
	EntityId ownerId = pOwnerEntity->GetId();
	
	Vec3 entpos = pOwnerEntity->GetPos();
	entpos.z = entpos.z + 0.3f;
	m_remoteExpPos = entpos;

	if (gEnv->bServer)
	{
		SShootHelper::Explode(ownerId, 0, STAMP_AMMO_TYPE, m_remoteExpPos, Vec3(0.f,0.f,1.f), m_damage, m_radius, true);
	}

	if(m_impactEntityID)
	{
		CGameRules* pGameRules = g_pGame->GetGameRules();
		HitInfo hitInfo(ownerId, m_impactEntityID, 0, CPerkManager::GetInstance()->GetVars()->perk_Stamp_directHitDamage, 0.f,  0, -1, CGameRules::EHitType::Stamp, m_remoteExpPos, Vec3(0.f,0.f,0.f), Vec3(0.f, 0.f, 1.f));
		hitInfo.remote = false;

		pGameRules->ClientHit(hitInfo);
	}

	CHANGED_NETWORK_STATE(m_ownerPlayer, CPlayer::ASPECT_PERK_STAMP_CLIENT);
	m_stampFlags |= eSF_DamageDone;
	m_impactEntityID = 0;
	SetState(ESS_awaitingCompletionEvent);
}

void CStampPerk::HideStampPrompt()
{
	CRY_ASSERT( (m_stampFlags & eSF_ShowingStampPrompt) != 0 );
	CRY_ASSERT(m_ownerPlayer->IsClient());

	CCCPOINT(Perk_Stamp_HidePrompt);

	m_stampFlags &= ~(eSF_ShowingStampPrompt);
	SHUDEventWrapper::ClearInteractionRequest();
}


CGlassBreakerPhantom::CGlassBreakerPhantom():
m_pPhysEnt(NULL)
{
	Create(); 
}

void CGlassBreakerPhantom::Create()
{
	// Create box geometry
	IPhysicalWorld* pPhysWorld = gEnv->pPhysicalWorld;
	IGeomManager* pGeomMan = pPhysWorld->GetGeomManager();

	// Physicalize box
	if (m_pPhysEnt = pPhysWorld->CreatePhysicalEntity(PE_RIGID, NULL, NULL, PHYS_FOREIGN_ID_ENTITY))
	{
		primitives::box geomBox;
		geomBox.Basis.SetIdentity();
		geomBox.center.Set(0,0,0);
		geomBox.size = Vec3(0.5f,0.5f,1.0f);
		geomBox.bOriented = 0;
		IGeometry *pGeom = pGeomMan->CreatePrimitive( primitives::box::type,&geomBox );
		phys_geometry *physGeom = pGeomMan->RegisterGeometry( pGeom );
		pGeom->Release();

		pe_geomparams partpos;
		partpos.pos.Set(0,0,0);
		partpos.mass = 110.0f; 
		partpos.surface_idx = 149; // Doesn't really matter what we set this to (as long as its something!). 149 is the same material used on pick and throw poles. 
		partpos.flags = geom_collides; 

		m_pPhysEnt->AddGeometry( physGeom,&partpos,0 );
		pGeomMan->UnregisterGeometry( physGeom );

		pe_params_flags flags;
		flags.flagsOR = pef_log_collisions; // Must have logged collisions to get through to CActionGame::OnCollisionLogged() where the glass system can pick them up. 
		m_pPhysEnt->SetParams(&flags);	

		pe_params_part colltype;
		colltype.flagsOR = colltype.flagsAND = geom_no_coll_response;
		colltype.flagsColliderOR = colltype.flagsColliderAND = geom_colltype12;
		m_pPhysEnt->SetParams(&colltype);
	}
}

void CGlassBreakerPhantom::Update(const IEntity& parentEntity)
{
	pe_params_pos transParams;
	Matrix34 wMat = parentEntity.GetWorldTM(); 
	wMat.AddTranslation(Vec3(0.0f,0.0f,-0.5f));
	transParams.pMtx3x4 = &wMat;
	m_pPhysEnt->SetParams(&transParams);

	// Ensure we are going to break glass if we collide
	pe_action_set_velocity asv;
	asv.v = Vec3(0.0f,0.0f,-15.0f);
	m_pPhysEnt->Action(&asv);
}

CGlassBreakerPhantom::~CGlassBreakerPhantom()
{
	if(m_pPhysEnt)
	{
		gEnv->pPhysicalWorld->DestroyPhysicalEntity(m_pPhysEnt);
		m_pPhysEnt = NULL;
	}
}

void CGlassBreakerPhantom::Sleep()
{
	// Hide out of the way (This is not fixing the geom_no_coll_response properly! - that flag is broken and things like IK and grenades don't respect it still!). 
	pe_params_pos transParams;
	transParams.pos = Vec3(0.0f,0.0f,0.0f);
	m_pPhysEnt->SetParams(&transParams);

	pe_action_set_velocity asv;
	asv.v = Vec3(0.0f,0.0f,0.0f);
	m_pPhysEnt->Action(&asv);

	// Force entity to sleep until we next need it. 
	pe_action_awake pa;
	pa.bAwake = 0;
	m_pPhysEnt->Action( &pa );
}
