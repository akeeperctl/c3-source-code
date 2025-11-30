#include "StdAfx.h"
#include "Weapon.h"
#include "MaximumSuitPerk.h"
#include "PlayerPlugin_ScoreRewards.h"
#include "Player.h"
#include "PerkDbgDisplay.h"
#include "GameRules.h"
#include "Audio/AudioSignalPlayer.h"
#include "Audio/Announcer.h"
#include "PlayerProgression.h"
#include "PlayerPluginEventDistributor.h"
#include "Effects/GameEffects/NanoGlassGameEffect.h"

#include "GameCodeCoverage/GameCodeCoverageTracker.h"
#include "EntityUtility/EntityEffects.h"

#include "HUD/HUDEventDispatcher.h"

#define MAXIMUM_SUIT_HIT_FEEDBACK_EFFECT "bullet.hit_nanosuit.a_maxsuit"
#define MAXIMUM_SUIT_HIT_FEEDBACK_EFFECT_HEAVY "bullet.hit_nanosuit.a50_maxsuit"

#define MAXIMUM_SUIT_HIT_FEEDBACK_SIGNAL "SuitBoostHitFeedback"
#define MAXIMUM_SUIT_START_SIGNAL "SuitBoostStart"
#define MAXIMUM_SUIT_STOP_SIGNAL "SuitBoostStop"
#define MAXIMUM_SUIT_LOOP_SIGNAL "SuitBoostLoop"


CMaximumSuitPerk::CMaximumSuitPerk() :
m_timeAlive(0.0f),
m_singlePlayerTimeOut(1.0f),
m_active(false),
m_activatable(true),
m_activateNextFrame(false),
m_usageCounter(0),
m_startSignalID(INVALID_AUDIOSIGNAL_ID),
m_stopSignalID(INVALID_AUDIOSIGNAL_ID)
{
	if(gEnv->bMultiplayer)
	{
		m_startSignalID = g_pGame->GetGameAudio()->GetSignalID(MAXIMUM_SUIT_START_SIGNAL);
		m_stopSignalID = g_pGame->GetGameAudio()->GetSignalID(MAXIMUM_SUIT_STOP_SIGNAL);
		m_loopSignal.SetSignal(MAXIMUM_SUIT_LOOP_SIGNAL);
	}

	m_HitFeedbackSignal.SetSignal(MAXIMUM_SUIT_HIT_FEEDBACK_SIGNAL);
}

void CMaximumSuitPerk::Activate(const bool enable)
{
	const bool isClient = m_ownerPlayer->IsClient();
	const bool isMultiplayer = gEnv->bMultiplayer;

	CryLog("CMaximumSuitPerk::Activate() enable=%d; player=%s local=%d", enable, m_ownerPlayer->GetEntity()->GetName(), m_ownerPlayer->IsClient());

	CRY_ASSERT(enable != m_active);
	m_active = enable;
	
	if(enable)
	{
		EntityId entityId = m_ownerPlayer->GetEntityId();

		CCCPOINT(Perk_MaximumSuit_Enter);

		if (isMultiplayer)
		{
			if(m_startSignalID != INVALID_AUDIOSIGNAL_ID && isClient)
			{
				CAudioSignalPlayer::JustPlay(m_startSignalID, m_ownerPlayer->GetEntityId());
			}

			CAnnouncer::GetInstance()->Announce(m_ownerPlayer->GetEntityId(), "SuitBoost", CAnnouncer::eAC_inGame);
		}

		CancelQueuedAvailableAnnouncement();	// no need to announce this perk now we've just used it!

		if(isClient)
		{
			if (CGameRules* pGameRules = g_pGame->GetGameRules())
			{
				if (pGameRules->GetGameMode() != eGM_PowerStruggle)
				{
					CPlayerProgression::GetInstance()->Event(EPP_SuitBoost);
				}

				CAudioSignalPlayer::JustPlay("Multiplayer_Music_Maxsuit");
			}

			if(m_loopSignal.GetSignalID() != INVALID_AUDIOSIGNAL_ID)
			{
				m_loopSignal.Play(entityId);
			}

			if (isMultiplayer)
			{
				STeamPerkActivated data(m_perkId);
				m_ownerPlayer->SendPerkEvent(EPE_TeamPerkActivated, &data);
			}

			m_activatable = false;
		}

		//activation restores players health - only if player is not currently dead, otherwise player gets left in limbo
		if(gEnv->bServer && !m_ownerPlayer->IsDead())
		{
			m_ownerPlayer->SetHealth(m_ownerPlayer->GetMaxHealth());
		}

		m_ownerPlayer->GetTelemetry()->OnTeamPerkActivated(STeamPerkActivated(ePerk_TeamSuitBoost));

		m_usageCounter++;
	}

	CNanoSuit* pNanosuit = m_ownerPlayer->GetNanoSuit();
	if (pNanosuit)
	{
		if (!isMultiplayer)
		{
			pNanosuit->AllowMode(eNanoSuitMode_Stealth, !enable);
		}
		else
		{
			pNanosuit->SetEnableChangeToArmourWhenShooting(enable);
		}

		if(!isMultiplayer)
		{
			//Make sure to go to 'default' first (to force armor activation feedback)
			pNanosuit->ActivateMode( eNanoSuitMode_Default );
		}

		pNanosuit->AllowMode(eNanoSuitMode_Default, !enable);

		pNanosuit->SetMaximumSuitMaterial(enable);

		if(!enable)	//when disabling it puts you into default suit mode
		{
			pNanosuit->ActivateMode(eNanoSuitMode_Default);
		}
	}

	if(isMultiplayer)
	{
		CPlayerModifiableValues& pModifiableValues = m_ownerPlayer->GetModifiableValues();
		const CPerkManager::SPerkVars * perkVars = CPerkManager::GetInstance()->GetVars();

		pModifiableValues.GetValue(kPMV_MovementSpeedMultiplier).ChangeModifierStateIfRequired(&perkVars->perk_teamSuitBoost_MovementSpeedMultiplier, enable);

		if (enable)
		{
			IInventory * pInventory = m_ownerPlayer->GetInventory();
			IItemSystem* pItemSystem = g_pGame->GetIGameFramework()->GetIItemSystem();
			if (pItemSystem && pInventory)
			{
				const int itemCount = pInventory->GetCount();
				for (int i = 0; i < itemCount; ++i)
				{
					IItem* pItem = pItemSystem->GetItem(pInventory->GetItem(i));
	
					CWeapon* pWeapon = pItem ? static_cast<CWeapon*>(pItem->GetIWeapon()) : NULL;
					if (pWeapon && pWeapon->CanPickUpAutomatically())
						pWeapon->RefillAllAmmo(0);
				}
			}
		}

		if (isClient)
		{
			if(CSuitVisorLayer * pVisor = m_ownerPlayer->GetSuitVisor())
				pVisor->SetInfiniteEnergy(enable);

			CHANGED_NETWORK_STATE(m_ownerPlayer, CPlayer::ASPECT_PERK_TEAMPERK_CLIENT);

			SHUDEvent eventTeamRadar(eHUDEvent_OnMaxSuitRadarChanged);
			eventTeamRadar.AddData(SHUDEventData(enable));
			CHUDEventDispatcher::CallEvent(eventTeamRadar);
		}
	}

	if (!isMultiplayer || isClient)
	{
		SHUDEvent event(eHUDEvent_OnSuitOverChargeChanged);
		event.AddData(SHUDEventData(enable ? 100.0f : 0.0f));
		event.AddData(SHUDEventData(enable ? m_usageCounter : 0));
		event.AddData(SHUDEventData(enable ? GetDuration() : 0.0f));
		CHUDEventDispatcher::CallEvent(event);

		// Turn on alien super-charged version of nano glass
		CNanoGlassGameEffect* pNanoGlassEffect = g_pGame->GetNanoGlassGameEffect();
		if(pNanoGlassEffect)
		{
			pNanoGlassEffect->SetAlienArmourType(enable);
		}
	}
}

void CMaximumSuitPerk::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	CryLog("CMaximumSuitPerk::Enter() player=%s local=%d", m_ownerPlayer->GetEntity()->GetName(), m_ownerPlayer->IsClient());
	CBasePerk::Enter(pEventDist);

	QueueUpAvailableAnnouncement();

	CRY_ASSERT(m_active == false); 

	if (gEnv->bMultiplayer)
	{
		pEventDist->RegisterEvents(this, EPE_Reset, EPE_Die, EPE_Spawn, EPE_ActivateTeamPerk, EPE_DamageHandlingTarget, EPE_DamageHandlingFeedback);
	}
	else
	{
		pEventDist->RegisterEvents(this, EPE_Reset, EPE_SuitSupercharge, EPE_DamageHandlingTarget, EPE_DamageHandlingFeedback);
	}
}

void CMaximumSuitPerk::Leave()
{
	CCCPOINT(Perk_MaximumSuit_Exit);

	if(IsActive())
	{
		Activate(false);
	}

	CBasePerk::Leave();

	if(m_ownerPlayer->IsClient())
	{
		if(m_stopSignalID != INVALID_AUDIOSIGNAL_ID)
		{
			CAudioSignalPlayer::JustPlay(m_stopSignalID, m_ownerPlayer->GetEntityId());
		}
		m_loopSignal.Stop(m_ownerPlayer->GetEntityId());
		m_activatable = true;
	}
}

void CMaximumSuitPerk::HandleEvent(EPlayerPlugInEvent perkEvent, void* data)
{
	CBasePerk::HandleEvent (perkEvent, data);

	switch(perkEvent)
	{
	case EPE_Reset:
		{
			m_singlePlayerTimeOut = 1.0f;
			m_timeAlive = 0.0f;
		}
		break;

	case EPE_Die:
		{
			CRY_ASSERT(gEnv->bMultiplayer);

			if (m_active && m_ownerPlayer->IsClient())
			{
				// keep perk active even when you die in powerstruggle
				if (g_pGame->GetGameRules()->GetGameMode() == eGM_PowerStruggle)
				{
					CryLog("CMaximumSuitPerk::HandleEvent() EPE_Die of local player in powerstruggle with max suit perk active. Deactivating the actual perk whilst we're dead");
					Activate(false);	// stop showing the HUD effect whilst we are dead
				}
				else
				{
					m_timeAlive = GetDuration();
				}
			}
		}
		break;
	
	case EPE_Spawn:

		CRY_ASSERT(gEnv->bMultiplayer);

		// Ensure the perk is active on respawn when its a powerstruggle giant spear activation
		if (!IsActive() && m_ownerPlayer->IsClient() && (g_pGame->GetGameRules()->GetGameMode() == eGM_PowerStruggle))
		{
			// cannot activate the perk here.. killcam will trample over it and turn it the HUD effect off straight away. 
			// activate next update to be away from any netrevive code
			CryLog("CMaximumSuitPerk::HandleEvent() EPE_Spawn of local player in powerstruggle with maximum suit perk active but !m_active.. restarting it to ensure it is still applied after respawning. via m_activateNextFrame");
			m_activateNextFrame=true;
		}

		break;

	case EPE_ActivateTeamPerk:
		{
			CRY_ASSERT(gEnv->bMultiplayer);
			CRY_ASSERT(m_ownerPlayer->IsClient());
			if(!IsActive())
			{
				Activate(true);
			}
		}
		break;

	case EPE_DamageHandlingTarget:
		{
			if(IsActive())
			{
				PlayerPluginAssert(gEnv->bServer, "EPE_DamageHandlingTarget should only be used on a server");
				CNanoSuit* pNanosuit = m_ownerPlayer->GetNanoSuit();
				if (pNanosuit && (pNanosuit->GetActiveMode()==eNanoSuitMode_Armor))
				{
					SDamageHandling* pDamageInfo = static_cast<SDamageHandling*>(data);
	
					int damageType = pDamageInfo->pHitInfo->type;
					if ((damageType != CGameRules::EHitType::Punish) && (damageType != CGameRules::EHitType::PunishFall) && (damageType != CGameRules::EHitType::StealthKill))
					{
						const CPerkManager::SPerkVars * perkVars = CPerkManager::GetInstance()->GetVars();
						pDamageInfo->damageMultiplier *= perkVars->perk_teamSuitBoost_damageScale;
	
						PlayerPluginLog("Scaling damage by %.3f - multiplier is now %.3f",perkVars->perk_teamSuitBoost_damageScale, pDamageInfo->damageMultiplier);
					}
				}
			}
		}
		break;

	case EPE_DamageHandlingFeedback:
		{
			if(IsActive())
			{
				const HitInfo * info = static_cast<HitInfo*>(data);

				const EntityId ownerId = m_ownerPlayer->GetEntityId();
				if(ownerId == info->targetId)
				{
					m_HitFeedbackSignal.Play(ownerId);

					SpawnEffect(GetHitEffect(info), info);
				}
			}
		}
		break;

	case EPE_SuitSupercharge:
		{
			CRY_ASSERT(gEnv->bMultiplayer == false);

			if (!IsActive())
			{
				const float superchargedTime = *(static_cast<const float*>(data));
				m_singlePlayerTimeOut = superchargedTime;

				Activate( true );
			}
		}
		break;
	}
}

const char* CMaximumSuitPerk::GetHitEffect(const HitInfo* info)
{
	if(info->type == CGameRules::EHitType::HeavyBullet)
	{
		return MAXIMUM_SUIT_HIT_FEEDBACK_EFFECT_HEAVY;
	}
	else
	{
		return MAXIMUM_SUIT_HIT_FEEDBACK_EFFECT;
	}
}

void CMaximumSuitPerk::SpawnEffect(const char* effectName, const HitInfo* info)
{
	PlayerPluginAssert(! info->pos.IsZero(), "Want to do particle effect %s but hit position is zero, i.e. info not been initialized properly", effectName);
	PlayerPluginAssert(  info->dir.IsUnit(), "Want to do particle effect %s but hit direction isn't a unit vector, i.e. info not been initialized properly", effectName);

	if (EntityEffects::SpawnParticleFX( effectName, EntityEffects::SEffectSpawnParams( info->pos, -info->dir, 1.0f, -1.0f, false), "MaximumPerk.SpawnEffect") == NULL)
	{
		PlayerPluginLog("No particle effect by the name of '%s'", effectName);
	}
}

void CMaximumSuitPerk::InformActiveHasChanged()
{
	CPlayerModifiableValues& modifiableValues = m_ownerPlayer->GetModifiableValues();
	const CPerkManager::SPerkVars * perkVars = CPerkManager::GetInstance()->GetVars();

	modifiableValues.GetValue(kPMV_WeaponOverchargeDamageMultiplier).ChangeModifierStateIfRequired(&perkVars->perk_teamSuitBoost_weaponOverchargeDamageScale, InRequiredSuitMode());
}

void CMaximumSuitPerk::Update(const float dt)
{
	if(m_ownerPlayer->IsClient())
	{
		if (m_activateNextFrame)
		{
			CryLog("CMaximumSuitPerk::Update() m_activateNextFrame is set.. activating now");
			m_activateNextFrame=false;
			Activate(true);
		}

		if(m_active)
		{
			m_timeAlive += dt;
		}

		const float duration = GetDuration();
		PlayerPluginWatch("Time alive = %.1f / %.1f", m_timeAlive, duration);

		EntityId entityId = m_ownerPlayer->GetEntityId();
		if (m_timeAlive > duration)
		{
			m_ownerPlayer->SetPerkActive(m_perkId, false);
		}
		else
		{
			//iconData->SetIconDrainAmount(m_perkId, m_timeAlive / duration);
		}

		if(m_loopSignal.IsPlaying())
		{
			//m_loopSignal.SetRtpc( entityId, CAudioSignalPlayer::SRtpcParam::Create("boost", 1.0f - (m_timeAlive/duration)) );
		}

		if (UpdateQueuedAvailableAnnouncement(dt))
		{
			CAnnouncer::GetInstance()->Announce(m_ownerPlayer->GetEntityId(), "SuitBoostAvailable", CAnnouncer::eAC_inGame);
		}
	}
}

void CMaximumSuitPerk::NetSerialize(TSerialize ser, EEntityAspects aspect, uint8 profile, int flags)
{
	if(aspect == CPlayer::ASPECT_PERK_TEAMPERK_CLIENT)
	{
		NET_PROFILE_SCOPE("MaximumSuit", ser.IsReading());

		if(ser.IsReading())
		{
			const bool previousActive = m_active;
			bool active = false;
			ser.Value("active", active, 'bool');
			if(active != previousActive)	//must be reading and changed
			{
				Activate(active);
				CRY_ASSERT(active == m_active);	//function above should set this
			}
		}
		else	//Writing
		{
			ser.Value("active", m_active, 'bool');
		}
	}
}

const void* CMaximumSuitPerk::GetData(EPlayerPlugInData dataType)
{
	static float superchargeTimeLeft = 0.0f;

	switch(dataType)
	{
	case EPD_SuitBoostActive:
		{
			return &m_active;
		}
	case EPD_ActivatableTeamPerk:
		{
			return &m_activatable;
		}
	case EPD_SuperChargeTime:
		{
			superchargeTimeLeft = (m_singlePlayerTimeOut - m_timeAlive);

			return &superchargeTimeLeft;
		}
	case EPD_SuperChargesCounter:
		{
			return &m_usageCounter;
		}
	}

	return NULL;
}

const float CMaximumSuitPerk::GetDuration() const
{
	if (gEnv->bMultiplayer)
	{
		const CPerkManager::SPerkVars * perkVars = CPerkManager::GetInstance()->GetVars();
		return CTeamPerks::AdjustTime(m_ownerPlayer, perkVars->perk_teamSuitBoost_timeUntilDeactivate);
	}
	else 
	{
		return m_singlePlayerTimeOut;
	}
}
