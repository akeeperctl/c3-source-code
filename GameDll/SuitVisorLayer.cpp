/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2009.
-------------------------------------------------------------------------
$Id:$
$DateTime$
Description: Suit visor implementation
-------------------------------------------------------------------------
History:
- 3-2-2009: Created by Benito G.R.
- 15-4-2010: From CNanoModeTactical to CSuitVisorLayer

*************************************************************************/
#include "StdAfx.h"
#include "NanoSuit_v2.h"
#include "SuitVisorLayer.h"
#include "Player.h"
#include "Item.h"
#include "Weapon.h"
#include "GameCodeCoverage/GameCodeCoverageTracker.h"
#include "HUD/HUDEventWrapper.h"
#include "Utility/CryWatch.h"

/*static*/ const float CSuitVisorLayer::kMaxVisionModeEnergy = 1.0f;

CSuitVisorLayer::CSuitVisorLayer()
: m_pNanoSuit(NULL)
, m_fVisionModeEnergy(kMaxVisionModeEnergy)
, m_currentVisionMode(eVisionMode_None)
, m_visorAllowed(true)
, m_bRechargeAllowed(true)
, m_bInfiniteEnergy(false)
{
	for (uint32 i=0; i<eVisionMode_Last; ++i)
	{
		m_allowVisionMode[i] = true;
	}

	if(gEnv->bMultiplayer)
	{
		SetExclusiveVisionMode(eVisionMode_None);
	}

	m_nanoVisionAmbience.SetSignal("PlayerFeedback_NanoVision");
}

//-------------------------------------
void CSuitVisorLayer::InitWithSuit(CNanoSuit* pNanoSuit)
{
	CRY_ASSERT(m_pNanoSuit == NULL);

	m_pNanoSuit = pNanoSuit;
}

//-------------------------------------
void CSuitVisorLayer::Reset()
{
	const char* postEffect = GetVisionModePostEffect(m_currentVisionMode);
	if (postEffect)
	{
		gEnv->p3DEngine->SetPostEffectParam(postEffect, 1.0f);
	}

	if (m_currentVisionMode == eVisionMode_NanoVision && m_pNanoSuit->GetOwner().IsClient())
	{
		SHUDEventWrapper::ClearInteractionMsg(eHIMT_HELPERHINT_HIGHPRIORITY, "@ui_interaction_deactivatenanovision", 0.f);
	}
	m_currentVisionMode = eVisionMode_None;

	const EntityId ownerId = m_pNanoSuit->GetOwner().GetEntityId();
	m_nanoVisionAmbience.Stop(ownerId);

	for (uint32 i=0; i<eVisionMode_Last; ++i)
	{
		m_allowVisionMode[i] = true;
	}
	m_visorAllowed = true;
	m_bRechargeAllowed = true;
	m_bInfiniteEnergy = false;
	m_fVisionModeEnergy = kMaxVisionModeEnergy;
}

//-------------------------------------
void CSuitVisorLayer::SetExclusiveVisionMode(EVisionMode mode)
{
	for (uint32 i=0; i<eVisionMode_Last; ++i)
	{
		if ((mode == i) || (i == eVisionMode_None))
		{
			m_allowVisionMode[i] = true;
		}
		else
		{
			m_allowVisionMode[i] = false;
		}
	}
}

//-------------------------------------
void CSuitVisorLayer::ToggleVisor()
{
	CRY_ASSERT_MESSAGE(m_pNanoSuit, "Nanosuit not initialized!");

	CPlayer& suitOwner = m_pNanoSuit->GetOwner();

	CItem* pCurrentItem = static_cast<CItem*>(suitOwner.GetCurrentItem());

	bool isVisorOn = pCurrentItem ? (pCurrentItem->GetEntity()->GetClass() == CItem::sBinocularsClass) : false;

	if (!isVisorOn && !m_pNanoSuit->m_suitGameParams.IsSuitFlagSet(eNanoSuitFlag_VisorOn))
	{
		if (CanActivateVisor())
		{
			// On activating the visor clear the switchingToItemID to avoid quickly selecting/de-selecting a weapon whilst
			// the visor is still left on
			suitOwner.CancelScheduledSwitch();
			if (!gEnv->bMultiplayer)
				suitOwner.HolsterItem_NoNetwork(true);
			suitOwner.SelectItemByName("Binoculars", true);
		}
	}
	else
	{
		if(isVisorOn)
		{
			if (gEnv->bMultiplayer)
				suitOwner.SelectLastItem(false, true);
			else
				suitOwner.HolsterItem_NoNetwork(false);
		}
		else
		{
			suitOwner.CancelScheduledSwitch();
			if(pCurrentItem)
			{
				suitOwner.SelectItem(pCurrentItem->GetEntityId(), false, true);
			}
		}
	}
}

//-------------------------------------
void CSuitVisorLayer::ToggleVisionMode()
{
	EVisionMode nextVisionMode = GetNextVisionMode();

	CCCPOINT_IF(nextVisionMode != eVisionMode_None, NanoSuit_SpecialVisionModeOn);
	CCCPOINT_IF(nextVisionMode == eVisionMode_None, NanoSuit_SpecialVisionModeOff);

	ActivateVisionMode(nextVisionMode);
}

//-------------------------------------
void CSuitVisorLayer::DisableVisionMode()
{
	ActivateVisionMode(eVisionMode_None);
}

//-------------------------------------
void CSuitVisorLayer::ActivateVisionMode(const EVisionMode nextVisionMode, const bool playSuitVoice /* = true */)
{
	CRY_ASSERT(m_allowVisionMode[nextVisionMode] || gEnv->bMultiplayer);

	if(gEnv->bMultiplayer && !m_allowVisionMode[nextVisionMode])
		return;

	const char* postEffect = GetVisionModePostEffect(m_currentVisionMode);
	if (postEffect)
	{
		gEnv->p3DEngine->SetPostEffectParam(postEffect, 0.0f);
	}

	const char* nextPostEffect = GetVisionModePostEffect(nextVisionMode);
	if (nextPostEffect)
	{
		gEnv->p3DEngine->SetPostEffectParam(nextPostEffect, 1.0f);
	}

	//const bool soundFeedback = (nextVisionMode != eVisionMode_TechVision) && (m_currentVisionMode != eVisionMode_TechVision);
	if((m_currentVisionMode != nextVisionMode) && m_pNanoSuit->GetOwner().IsClient()) // && soundFeedback)
	{
		OnVisionModeChangeAudioFeedback(m_currentVisionMode, nextVisionMode, playSuitVoice);
	}

	const bool renderOffscreen = (nextVisionMode == eVisionMode_TechVision);
	gEnv->p3DEngine->SetPostEffectParam("ThermalVision_RenderOffscreen", renderOffscreen ? 1.0f : 0.0f, true);

	m_currentVisionMode = nextVisionMode;

	m_pNanoSuit->OnVisionModeChanged();
}

//-------------------------------------
CSuitVisorLayer::EVisionMode CSuitVisorLayer::GetNextVisionMode()
{
	if (m_currentVisionMode == eVisionMode_TechVision)
		return m_currentVisionMode;
	if (m_currentVisionMode == eVisionMode_None && m_allowVisionMode[eVisionMode_NanoVision])
		return eVisionMode_NanoVision;
	return eVisionMode_None;
}

//-----------------------------------------------------------------
const char* CSuitVisorLayer::GetVisionModePostEffect( const EVisionMode visionMode ) const
{
	static const char* visionModePostEffects[eVisionMode_Last] =
	{
		NULL,
		"NightVision_Active",
		"NightVision_Active",
		"NightVision_Active",
	};

	CRY_ASSERT((visionMode >= 0) && (visionMode < eVisionMode_Last));

	return visionModePostEffects[visionMode];
}

//-----------------------------------------------------------------
void CSuitVisorLayer::Update(float frameTime)
{
	CRY_ASSERT_MESSAGE(m_pNanoSuit, "Nanosuit not initialized!");

	CPlayer& suitOwner = m_pNanoSuit->GetOwner();

	// Auto deactivate visor when started to sprint
	if (suitOwner.IsClient())
	{
		if (suitOwner.IsSprinting() && m_pNanoSuit->GetGameParams().IsSuitFlagSet(eNanoSuitFlag_VisorOn))
		{
			// Call nanosuit method rather than our own ToggleVisor so that the HUD is informed as well
			m_pNanoSuit->ToggleVisor();
		}
	}

	if(gEnv->bMultiplayer)
	{
		HandleVisorEnergy(frameTime);
	}
}

//-----------------------------------------------------------------
void CSuitVisorLayer::HandleVisorEnergy(float frameTime)
{
	EVisionMode visionMode = GetActiveVisionMode();
	if(visionMode != eVisionMode_NanoVision)
	{
		m_fVisionModeEnergy = min(CSuitVisorLayer::kMaxVisionModeEnergy, m_fVisionModeEnergy + (frameTime / g_pGameCVars->pl_nanovision_timeToRecharge));
	}
	else if(!m_bInfiniteEnergy)
	{
		m_fVisionModeEnergy -= (frameTime / g_pGameCVars->pl_nanovision_timeToDrain);			
	}

	if(m_fVisionModeEnergy <= 0.0f)
	{
		DrainEnergy();
	}
	else if( m_fVisionModeEnergy >= g_pGameCVars->pl_nanovision_minFractionToUse )
	{
		//re-enable vision modes
		AllowVisionMode(eVisionMode_NanoVision, true);
	}

#if !defined(_RELEASE) && 0
	CryWatch("Vision Modes:\n  eVisionMode_NanoVision: %d\n  eVisionMode_HackVision: %d\n  eVisionMode_TechVision: %d\n  NRG: %f",
		m_allowVisionMode[eVisionMode_NanoVision], m_allowVisionMode[eVisionMode_HackVision], m_allowVisionMode[eVisionMode_TechVision], m_fVisionModeEnergy);
#endif
}


//-----------------------------------
bool CSuitVisorLayer::CanActivateVisor() const
{
	CRY_ASSERT_MESSAGE(m_pNanoSuit, "Nanosuit not initialized!");

	CPlayer& suitOwner = m_pNanoSuit->GetOwner();
	CWeapon* pCurrentWeapon = suitOwner.GetWeapon(suitOwner.GetCurrentItemId());

	bool canDeselectCurrentWeapon = true;
	bool deselectingCurrentWeapon = false;
	if (pCurrentWeapon)
	{
		canDeselectCurrentWeapon = pCurrentWeapon->CanDeselect();
		deselectingCurrentWeapon = pCurrentWeapon->IsDeselecting();
	}

	bool canUseVisor =	m_visorAllowed && !suitOwner.GetActorStats()->mountedWeaponID && !suitOwner.IsSprinting() && 
											suitOwner.CanSwitchItems() && canDeselectCurrentWeapon && !suitOwner.IsStillWaitingOnServerUseResponse() &&
											!deselectingCurrentWeapon;

	if (gEnv->bMultiplayer && suitOwner.HasHeavyWeaponEquipped())
		canUseVisor = false;

	return (canUseVisor);
}


//-----------------------------------
void CSuitVisorLayer::AllowVisionMode(EVisionMode mode, bool allow)
{
	CRY_ASSERT(mode > eVisionMode_None && mode < eVisionMode_Last);

	if (mode == eVisionMode_None)
		return;

	m_allowVisionMode[mode] = allow;

	// De-activate if now is forbidden
	if (mode == m_currentVisionMode && !allow)
	{
		ActivateVisionMode(eVisionMode_None);
	}
}

void CSuitVisorLayer::OnVisionModeChangeAudioFeedback( const EVisionMode previousMode, const EVisionMode newMode, const bool playSuitVoice )
{
	CRY_ASSERT(previousMode != newMode);
	CRY_ASSERT(m_pNanoSuit->GetOwner().IsClient());

	const EntityId ownerId = m_pNanoSuit->GetOwner().GetEntityId();
	const bool disablingVisionModes = (newMode == eVisionMode_None);

	//Going out of mode
	if (previousMode == eVisionMode_NanoVision)
	{
		SHUDEventWrapper::ClearInteractionMsg(eHIMT_HELPERHINT_HIGHPRIORITY, "@ui_interaction_deactivatenanovision");
		m_nanoVisionAmbience.Stop(ownerId);

		if (disablingVisionModes)
		{
			CAudioSignalPlayer::JustPlay("Player_LeaveNanoVision", ownerId);
		}
	}

	//Entering a new one
	if (newMode == eVisionMode_NanoVision)
	{
		SHUDEventWrapper::SetInteractionMsg(eHIMT_HELPERHINT_HIGHPRIORITY, "@ui_interaction_deactivatenanovision", -1.0f, false, "nanosuit_toggleVision", "crysis2_common");
		if(playSuitVoice)
		{
			CAudioSignalPlayer::JustPlay("SuitVoice_NanoVision", ownerId);
		}
		CAudioSignalPlayer::JustPlay("Player_EnterNanoVision", ownerId);
		
		m_nanoVisionAmbience.Play(ownerId);
	}
}

//-----------------------------------
CSuitVisorLayer::EVisionMode CSuitVisorLayer::GetExclusiveVisionMode() const
{
	// Find the first available visor mode that isn't the default
	for (uint32 i = (eVisionMode_None + 1); i < eVisionMode_Last; ++ i)
	{
		if (m_allowVisionMode[i])
		{
			return (EVisionMode)i;
		}
	}
	return eVisionMode_None;
}

void CSuitVisorLayer::AllowVisor( bool allow )
{
	m_visorAllowed = allow;
}

void CSuitVisorLayer::Serialize( TSerialize ser )
{
	ser.Value("nightVisionAllowed", m_allowVisionMode[eVisionMode_NanoVision]);
	ser.Value("visorAllowed", m_visorAllowed);

	if(ser.IsReading())
	{
		AllowVisionMode(eVisionMode_NanoVision, m_allowVisionMode[eVisionMode_NanoVision]);
	}
}

//-----------------------------------
void CSuitVisorLayer::HostMigrationForceSetVisor( bool bEnabled )
{
	CRY_ASSERT_MESSAGE(m_pNanoSuit, "Nanosuit not initialized!");

	CPlayer& suitOwner = m_pNanoSuit->GetOwner();

	CryLog("CSuitVisorLayer::HostMigrationForceSetVisor() owner=%u (%s), bEnabled=%s", suitOwner.GetEntityId(), suitOwner.GetEntity()->GetName(), bEnabled ? "true" : "false");

	if (bEnabled)
	{
		// On activating the visor clear the switchingToItemID to avoid quickly selecting/de-selecting a weapon whilst
		// the visor is still left on
		suitOwner.CancelScheduledSwitch();

		IEntityClass *pEntityClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass("Binoculars");
		CItem *pItem = suitOwner.GetItemByClass(pEntityClass);
		if (pItem)
		{
			suitOwner.SelectItem(pItem->GetEntityId(), false, true);
		}
	}
	else
	{
		bool bIsFlagSet = m_pNanoSuit->m_suitGameParams.IsSuitFlagSet(eNanoSuitFlag_VisorOn);
		if (bIsFlagSet)
		{
			m_pNanoSuit->ClearSuitFlag(eNanoSuitFlag_VisorOn);
		}
	}
}

//-----------------------------------
CSuitVisorLayer::EEnergyMode CSuitVisorLayer::GetEnergyMode() const
{
	if (m_currentVisionMode == eVisionMode_NanoVision && !gEnv->bMultiplayer)
		return EEnergyMode_Normal;

	return EEnergyMode_Free;
}