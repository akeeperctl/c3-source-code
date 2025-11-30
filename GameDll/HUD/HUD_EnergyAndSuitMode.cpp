#include "StdAfx.h"
#include "HUD_EnergyAndSuitMode.h"

#include "HUD/HUD.h"
#include "HUD/HUDDefines.h"
#include "HUD/HUDEventWrapper.h"
#include "HUD/IHUDAsset.h"

#include "GameRules.h"
#include "Player.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDEventWrapper.h"
#include "HUD/HUDSubAssetManager.h"

#include "IVehicleSystem.h"

#include "Effects/GameEffects/HudInterferenceGameEffect.h"

#define MAX_OVERCHARGE_INTEREFERENCE_SCALE 0.2f

//////////////////////////////////////////////////////////////////////////


CHUD_EnergyAndSuitMode::CHUD_EnergyAndSuitMode()
: m_pCurrentHUDStyleItems(NULL)
, m_suitMode(eNanoSuitMode_Invalid)
, m_lastSuitMode(eNanoSuitMode_Invalid)
, m_dirty(CHUD_EnergyAndSuitMode::eDF_None)
, m_objectRoot(NULL)
, m_ammoRoot(NULL)
, m_overChargeTimeRemaining(0.0f)
, m_overChargeDuration(0.0f)
, m_criticalMsgShowTimer(0.0f)
, m_hudStyle(eHUDStyle_Normal)
, m_sprinting(false)
, m_visible(true)
, m_overcharge(0)
, m_pAsset(NULL)
{
	CRY_ASSERT(eHUDStyle_NUMSTYLES > 0); // m_pCurrentHUDStyleItems should never be NULL
	m_hudStyleItems.resize(eHUDStyle_NUMSTYLES);
	m_pCurrentHUDStyleItems = &m_hudStyleItems[eHUDStyle_Normal];
}



CHUD_EnergyAndSuitMode::~CHUD_EnergyAndSuitMode()
{
}



void CHUD_EnergyAndSuitMode::Init()
{
	if(gEnv->bMultiplayer)
	{
		OnSubAssetLoaded();
		RefreshSuitRelatedObjectVisibilities(); // far too early - no client actor. But fine for vanilla mode hooks
	}
	else
	{
		IHUDAsset* pAsset = GetAsset("energybar");
		bool isMultiplayer = gEnv->bMultiplayer;
#if defined(PS3) || defined(XENON)
		HUDSubAssetManager::LoadSubAsset(this, "Ammo", pAsset, "Root_Ammo.HUD_Loader", isMultiplayer ? "/libs/ui/allinone_hud_3d_ammo_mp.gfx" : "/libs/ui/allinone_hud_3d_ammo_console.gfx");
#else
		HUDSubAssetManager::LoadSubAsset(this, "Ammo", pAsset, "Root_Ammo.HUD_Loader", isMultiplayer ? "/libs/ui/allinone_hud_3d_ammo_mp.gfx" : "/libs/ui/allinone_hud_3d_ammo_pc.gfx");
#endif
	}
}



void CHUD_EnergyAndSuitMode::OnSubAssetLoaded()
{
	m_pAsset = GetAsset("energybar");
	HUD_FLASHVAROBJ_REG(m_pAsset, "_root", m_objectRoot);
	HUD_FLASHVAROBJ_REG(m_pAsset, "Root_Ammo.HUD_Loader", m_ammoRoot);

	InitHUDStyleItems("Root_Ammo.HUD_Loader", m_hudStyleItems[eHUDStyle_Normal], m_pAsset);
	InitHUDStyleItems("Root_Ammo.AlienRoot_Ammo", m_hudStyleItems[eHUDStyle_Alien], m_pAsset);
}



void CHUD_EnergyAndSuitMode::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_objectRoot);
	HUD_FLASHOBJ_SAFERELEASE(m_ammoRoot);

	THUDStyleEnergyAndSuitModeItems::iterator iter = m_hudStyleItems.begin();
	THUDStyleEnergyAndSuitModeItems::const_iterator iterEnd = m_hudStyleItems.end();

	while (iter != iterEnd)
	{
		SHudStyleEnergyAndSuitModeItems& hudStyleItems = *iter;

		HUD_FLASHOBJ_SAFERELEASE(hudStyleItems.m_background);
		HUD_FLASHOBJ_SAFERELEASE(hudStyleItems.m_bgSuit);

		if (gEnv->bMultiplayer)
		{
			HUD_FLASHOBJ_SAFERELEASE(hudStyleItems.m_nanovisionBar);
		}

		HUD_FLASHOBJ_SAFERELEASE(hudStyleItems.m_objectSuitModes[eNanoSuitMode_Armor]);
		HUD_FLASHOBJ_SAFERELEASE(hudStyleItems.m_objectSuitModes[eNanoSuitMode_Stealth]);

		const int energyBars = GetNumEnergyBars();
		assert(energyBars<=eNEB_NumEnergyBars);

		for (int i = 0; i < energyBars; ++ i)
		{
			hudStyleItems.m_energyBarAssets[i].ReleaseFlash();
		}

		++iter;
	}
}

void CHUD_EnergyAndSuitMode::SEnergyBarAssets::InitFlash(IHUDAsset* pAsset, const char* pRootPath)
{
	m_bValid = true;

	CryFixedStringT<32> tempString;

	if (m_objectEnergy)
	{
		m_objectEnergy->SetVisible(false);
	}

	HUD_FLASHVAROBJ_REG(pAsset, pRootPath, m_objectEnergy);

	m_objectEnergy->GotoAndStop(1);
	tempString.Format("%s.energyBarFill", pRootPath);
	HUD_FLASHVAROBJ_REG(pAsset, tempString.c_str(), m_objectEnergyBarNormal);
	m_objectEnergy->GotoAndStop(2);
	tempString.Format("%s.energyBarFill.energyBarFill", pRootPath);
	HUD_FLASHVAROBJ_REG(pAsset, tempString.c_str(), m_objectEnergyBarRed);
	m_objectEnergy->GotoAndStop(3);
	HUD_FLASHVAROBJ_REG(pAsset, tempString.c_str(), m_objectEnergyBarFlashing);
	m_objectEnergy->GotoAndStop(1);
}

void CHUD_EnergyAndSuitMode::SEnergyBarAssets::ReleaseFlash()
{
	m_bValid = false;

	HUD_FLASHOBJ_SAFERELEASE(m_objectEnergy);
	HUD_FLASHOBJ_SAFERELEASE(m_objectEnergyBarNormal);
	HUD_FLASHOBJ_SAFERELEASE(m_objectEnergyBarRed);
	HUD_FLASHOBJ_SAFERELEASE(m_objectEnergyBarFlashing);
}

void CHUD_EnergyAndSuitMode::OnHUDEvent(const SHUDEvent& event)
{
	switch(event.eventType)
	{
	case eHUDEvent_OnEnergyChanged :
		SetEnergy(event.GetData(0).GetFloat(), (ENanoSuitEnergyBar)event.GetData(1).GetInt());
		break;
	case eHUDEvent_OnSuitModeChanged :
		{
			SetSuitMode(static_cast<ENanoSuitMode>(event.eventIntData));
		}
		break;
	case eHUDEvent_OnHealthChanged :
		SetHealth(event.GetData(0).GetFloat());
		break;
	case eHUDEvent_SetupPlayerTeamSpecifics:		// Deliberate fall-through
	case eHUDEvent_OnSpawn:
		if (gEnv->bMultiplayer)
		{
			CGameRules*  pGameRules = g_pGame->GetGameRules();
			if (pGameRules && ((pGameRules->GetGameMode() == eGM_Assault) || (pGameRules->GetGameMode() == eGM_Gladiator) || g_pGameCVars->g_modevarivar_disableNanosuit))
			{
				const int numEnergyBars = GetNumEnergyBars();
				InitHUDStyleItems("Root_Ammo.HUD_Loader", m_hudStyleItems[eHUDStyle_Normal], m_pAsset);
				m_dirty |= CHUD_EnergyAndSuitMode::eDF_All;
				for (int i = 0; i < numEnergyBars; ++ i)
				{
					m_energyBars[i].m_dirty |= CHUD_EnergyAndSuitMode::eDF_All;
				}
			}
			RefreshSuitRelatedObjectVisibilities();
		}
		break;
	case eHUDEvent_OnRoundStart:
		{
			const int energyBars = GetNumEnergyBars();
			assert(energyBars<=eNEB_NumEnergyBars);

			for (int i = 0; i < energyBars; ++ i)
			{

				m_energyBars[i].m_energyCritical = eEnergy_Normal;

				m_energyBars[i].m_dirty |= CHUD_EnergyAndSuitMode::eDF_EnergyCritical;
			}
			m_dirty |= CHUD_EnergyAndSuitMode::eDF_EnergyCritical;
			m_dirty |= CHUD_EnergyAndSuitMode::eDF_Energy;
		}
		break;
	case eHUDEvent_OnSuitOverChargeChanged:
		{
			SetOvercharge(event.GetData(0).GetFloat(), event.GetData(2).GetFloat());
		}
		break;
	case eHUDEvent_OnHUDStyleChangeWeaponArea:
		{
			EHUDStyle newStyle = (EHUDStyle)event.GetData(0).GetInt();
			SetHUDStyle(newStyle);
		}
		break;
	case eHUDEvent_OnVehiclePlayerEnter:
		{
			if(gEnv->bMultiplayer)
			{
				EntityId vehicleId = (EntityId)event.GetData(0).GetInt();

				if(IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(vehicleId))
				{
					if(IVehicleMovement* pMovement = pVehicle->GetMovement())
					{
						if( pMovement->GetMovementType()==IVehicleMovement::eVMT_Walker )
						{
							m_visible = false;
							m_ammoRoot->SetVisible(false);
						}
					}
				}
			}
		}
		break;
	case eHUDEvent_OnVehiclePlayerLeave:
		{
			if(gEnv->bMultiplayer)
			{
				m_visible = true;
				m_ammoRoot->SetVisible(true);
			}
		}
		break;
	}
}

bool CHUD_EnergyAndSuitMode::ShouldUpdateSoldierHealth ()
{
	CGameRules * pGameRules = g_pGame->GetGameRules();
	if (IsModeWithHealthBar(pGameRules))
	{
		CPlayer*  pClientActor = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
		if (pClientActor && !pClientActor->HasNanoSuit())
		{
			return (m_dirty & CHUD_EnergyAndSuitMode::eDF_Health) != 0;
		}
	}
	return false;
}

void CHUD_EnergyAndSuitMode::Update(float frameTime)
{
	IF_UNLIKELY(!HUDSubAssetManager::IsSubAssetLoaded(this))
		return;

	uint16 nextFrameDirtyFlags = CHUD_EnergyAndSuitMode::eDF_None;

	if(IActor* pClientActor = g_pGame->GetIGameFramework()->GetClientActor())
	{
		CPlayer* pPlayer = static_cast<CPlayer*>(pClientActor);
		ENanoSuitEnergyBar currentEnergyBar = pPlayer->GetActorSuitGameParameters().GetCurrentEnergyBar();

		if(gEnv->bMultiplayer)
		{
			// an optimisation elsewhere means that server-side nanosuit energy changes are no longer networked to _dead_ clients.  however, that in turn meant
			// that those clients never received the energy reduction caused by the fatal bullet if they were in armour mode at their time of death.  the following
			// code is a slightly quick and dirty method to ensure that clients always have 0 energy after dying in armour mode.
			// note: it would probably be enough to have just the IsDead() check on the line below, but the rest of the checks are there too just as a sanity check
			// to make sure the player is actually dead and not in some other non-alive state (spectating or something?) where it's better to display full health.
			if(pPlayer->IsDead() && ((m_energyBars[currentEnergyBar].m_energyCritical != CHUD_EnergyAndSuitMode::eEnergy_Normal) || (m_energyBars[currentEnergyBar].m_energy < 100)))
			{
				if(pPlayer->GetActorSuitGameParameters().GetMode() == eNanoSuitMode_Armor)
				{
					SetEnergy(0.f, currentEnergyBar);
				}
			}

			uint currentNanovisionEnergy = 100;
			CSuitVisorLayer * pVisor = pPlayer->GetSuitVisor();
			if (pVisor)
			{
				currentNanovisionEnergy = (uint)(pVisor->GetVisionModeEnergy() * 100.f);
			}

			if (m_pCurrentHUDStyleItems->m_nanovisionEnergy != currentNanovisionEnergy)
			{
				m_pCurrentHUDStyleItems->m_nanovisionEnergy = currentNanovisionEnergy;
				m_pCurrentHUDStyleItems->m_nanovisionBar->GotoAndStop(currentNanovisionEnergy);
				m_pCurrentHUDStyleItems->m_nanovisionBar->SetVisible(currentNanovisionEnergy < 100);
			}
		}
		else if (pPlayer->IsDead())
		{
			SetEnergy(0.f, currentEnergyBar);
		}
	}

	const bool criticalEnergyStateChanged = (0!=(m_dirty & CHUD_EnergyAndSuitMode::eDF_EnergyCritical));
	
	bool energyCritical = false; 

	const int numEnergyBars = GetNumEnergyBars();

	// If there are multiple bars, check critical for them both
	for (int i = 0; i < numEnergyBars; ++ i)
	{
		energyCritical = (m_energyBars[i].m_energyCritical!=eEnergy_Normal);

		if (energyCritical)
			break;
	}

	const bool isOverCharge = (m_overcharge > 0);
	float fOverchargePercentRemaining = 0.0f;
	if(isOverCharge)
	{
		energyCritical = false;
		const float fUpdatedOverChargeTimeRemaining = m_overChargeTimeRemaining - frameTime;
		m_overChargeTimeRemaining = fUpdatedOverChargeTimeRemaining;
		if (m_overChargeDuration > 0.0f)
		{
			fOverchargePercentRemaining = fUpdatedOverChargeTimeRemaining / m_overChargeDuration;
		}
	}

	if(criticalEnergyStateChanged)
	{
		for (int i = 0; i < numEnergyBars; ++ i)
		{
			SEnergyBar& energyInstance = m_energyBars[i];
			SEnergyBarAssets& energyInstanceAssets = m_pCurrentHUDStyleItems->m_energyBarAssets[i];
			if (energyInstance.m_dirty & CHUD_EnergyAndSuitMode::eDF_EnergyCritical)
			{
				if (energyInstanceAssets.m_bValid)
				{
					energyInstanceAssets.m_objectEnergy->GotoAndStop(energyInstance.m_energyCritical);
				}
				energyInstance.m_dirty &= ~CHUD_EnergyAndSuitMode::eDF_EnergyCritical;
			}
		}
		
		m_pCurrentHUDStyleItems->m_bgSuit->SetVisible(energyCritical);
	}

	// always set the low energy bar for MP
	if( energyCritical && (criticalEnergyStateChanged || gEnv->bMultiplayer) )
	{
		const float displayTime = gEnv->bMultiplayer ? g_pGame->GetHUD()->GetCVars()->hud_warningDisplayTimeMP_lowEnergy : g_pGame->GetHUD()->GetCVars()->hud_warningDisplayTimeSP;
		SHUDEventWrapper::DisplayInfo( eInfo_Warning, displayTime, "@hud_low_energy" );
	}

	
	if (ShouldUpdateSoldierHealth())
	{
		m_pCurrentHUDStyleItems->m_energyBarAssets[0].m_objectEnergyBarNormal->GotoAndStop(m_health);
	}
	else if(m_dirty & CHUD_EnergyAndSuitMode::eDF_Energy || fOverchargePercentRemaining > FLT_EPSILON)
	{
		for (int i = 0; i < numEnergyBars; ++ i)
		{
			SEnergyBar& energyInstance = m_energyBars[i];
			SEnergyBarAssets& energyInstanceAssets = m_pCurrentHUDStyleItems->m_energyBarAssets[i];
			if (energyInstance.m_dirty & CHUD_EnergyAndSuitMode::eDF_Energy || fOverchargePercentRemaining > FLT_EPSILON)
			{
				if (energyInstanceAssets.m_bValid)
				{
					const int overChargeEnergy = 100 + (int)(m_overcharge*fOverchargePercentRemaining);
					const int energy = isOverCharge ? overChargeEnergy : energyInstance.m_energy;
					m_objectRoot->SetMember("Energy", energy);
					energyInstanceAssets.m_objectEnergy->SetMember("Energy", energy);

					if(!isOverCharge)
					{
						switch (energyInstance.m_energyCritical)
						{
						case eEnergy_Critical:
							{
								energyInstanceAssets.m_objectEnergyBarRed->GotoAndStop(energyInstance.m_energy);
							}
							break;
						case eEnergy_Failing:
							{
								energyInstanceAssets.m_objectEnergyBarFlashing->GotoAndStop(energyInstance.m_energy);
							}
							break;
						default:
							{
								energyInstanceAssets.m_objectEnergyBarNormal->GotoAndStop(energyInstance.m_energy);
							}
							break;
						}
					}
					else
					{
						energyInstanceAssets.m_objectEnergyBarNormal->GotoAndStop(energy);
					}
				}

				energyInstance.m_dirty &= ~CHUD_EnergyAndSuitMode::eDF_Energy;
			}
		}
	}

	if (!gEnv->bMultiplayer) // For SP, need to constantly fire the DisplayInfo to keep the msg showing on screen till health goes above critical, can't change system now to support infinite duration
	{
		if (m_healthCritical)
		{
			if (m_criticalMsgShowTimer <= 0.0f)
			{
				// Showing for a sec longer than timer so never disappears
				SHUDEventWrapper::DisplayInfo( eInfo_Warning, (g_pGameCVars->pl_health.critical_health_updateTimeSP + 1.0f) , "@hud_health_critical", NULL, NULL, NULL, NULL, eInfoPriority_High);
				m_criticalMsgShowTimer = g_pGameCVars->pl_health.critical_health_updateTimeSP; // 1s less than the msg so doesn't disappear
			}
			else
			{
				m_criticalMsgShowTimer -= frameTime;
			}
		}
		else
		{
			if(m_dirty & CHUD_EnergyAndSuitMode::eDF_HealthCritical)
			{
				SHUDEventWrapper::ClearDisplayInfo( eInfo_Warning, eInfoPriority_High);
				m_criticalMsgShowTimer = 0.0f;
			}
		}
	}
	else // MP
	{
		if(m_dirty & CHUD_EnergyAndSuitMode::eDF_HealthCritical)
		{
			if(m_healthCritical)
			{
				SHUDEventWrapper::DisplayInfo( eInfo_Warning, g_pGameCVars->pl_health.normal_threshold_time_to_regenerateMP, "@hud_health_critical", NULL, NULL, NULL, NULL, eInfoPriority_High);
			}
			else
			{
				SHUDEventWrapper::ClearDisplayInfo( eInfo_Warning, eInfoPriority_High);
			}
		}
	}

	if(m_dirty & CHUD_EnergyAndSuitMode::eDF_SuitMode)
	{
		m_pCurrentHUDStyleItems->m_objectSuitModes[eNanoSuitMode_Armor]->SetVisible(m_suitMode==eNanoSuitMode_Armor);
		m_pCurrentHUDStyleItems->m_objectSuitModes[eNanoSuitMode_Stealth]->SetVisible(m_suitMode==eNanoSuitMode_Stealth);
	}

	const float interference = (float)m_overcharge * 0.01f;
	if (interference>0.0f)
	{
		CHudInterferenceGameEffect* pHudInterferenceGameEffect = g_pGame->GetHudInterferenceGameEffect();
		if(pHudInterferenceGameEffect)
		{
			const float scaledInterference = (float)m_overcharge * fOverchargePercentRemaining * 0.01f * MAX_OVERCHARGE_INTEREFERENCE_SCALE;
			pHudInterferenceGameEffect->SetInterference(scaledInterference, false);
		}
	}

	m_dirty = nextFrameDirtyFlags;
}



void CHUD_EnergyAndSuitMode::SetEnergy(float energy, ENanoSuitEnergyBar energyBar)
{
	SEnergyBar& energyInstance = m_energyBars[energyBar];

	int energyRounded = (int)(min(energy, 100.0f)+0.5f);
	if(energyInstance.m_energy != energyRounded)
	{
		energyInstance.m_energy = energyRounded;
		m_dirty |= CHUD_EnergyAndSuitMode::eDF_Energy;
		energyInstance.m_dirty |= CHUD_EnergyAndSuitMode::eDF_Energy;

		if(CActor* pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor()))
		{
			const int minEnergy = int_round(pActor->GetActorSuitGameParameters().GetEnergy().GetMinEnergyRecharge());

			EEnergyCriticalState energyState = eEnergy_Normal;
			if(energyInstance.m_energy < minEnergy)
			{
				energyState = eEnergy_Failing;

				if(gEnv->bMultiplayer)
				{
					// always show energy critical for MP
					m_dirty |= CHUD_EnergyAndSuitMode::eDF_EnergyCritical;
					energyInstance.m_dirty |= CHUD_EnergyAndSuitMode::eDF_EnergyCritical;
				}
			}

			if(energyInstance.m_energyCritical != energyState)
			{
				energyInstance.m_energyCritical = energyState;
				m_dirty |= CHUD_EnergyAndSuitMode::eDF_EnergyCritical;
				energyInstance.m_dirty |= CHUD_EnergyAndSuitMode::eDF_EnergyCritical;
			}
		}
	}
}



void CHUD_EnergyAndSuitMode::SetOvercharge(float overcharge, const float duration)
{
	const int roundedOvercharge = (int)(min(overcharge, 100.0f)+0.5f);
	if(m_overcharge != roundedOvercharge)
	{
		m_overcharge = roundedOvercharge;
		m_overChargeTimeRemaining = duration;
		m_overChargeDuration = duration;
		m_dirty |= CHUD_EnergyAndSuitMode::eDF_Overcharge | CHUD_EnergyAndSuitMode::eDF_Energy | CHUD_EnergyAndSuitMode::eDF_EnergyCritical;

		const int numEnergyBars = GetNumEnergyBars();
		for (int i = 0; i < numEnergyBars; ++ i)
		{
			SEnergyBar& energyInstance = m_energyBars[i];
			energyInstance.m_dirty |= CHUD_EnergyAndSuitMode::eDF_Energy;
		}
	}
}



void CHUD_EnergyAndSuitMode::SetHealth(float health)
{
	IActor *pClientActor=g_pGame->GetIGameFramework()->GetClientActor();
	assert(pClientActor);
	if (pClientActor)
	{
		const int healthRounded = pClientActor->GetHealthAsRoundedPercentage();
		if(m_health != healthRounded)
		{
			m_health = healthRounded;
			m_dirty |= CHUD_EnergyAndSuitMode::eDF_Health;

			bool healthCritical;
			if (!gEnv->bMultiplayer)
			{
				healthCritical = pClientActor->GetHealth() < (float)g_pGameCVars->g_playerLowHealthThreshold;
			}
			else
			{
				healthCritical = healthRounded < g_pGameCVars->pl_health.critical_health_thresholdMP;
			}

			if(m_healthCritical != healthCritical)
			{
				m_healthCritical = healthCritical;
				m_dirty |= CHUD_EnergyAndSuitMode::eDF_HealthCritical;
			}
		}
	}
}



void CHUD_EnergyAndSuitMode::SetSuitMode(const ENanoSuitMode mode)
{
	if(m_suitMode != mode)
	{
		m_suitMode = mode;
		m_dirty |= CHUD_EnergyAndSuitMode::eDF_SuitMode;
	}
}



void CHUD_EnergyAndSuitMode::RefreshSuitRelatedObjectVisibilities()
{
	IF_UNLIKELY(!HUDSubAssetManager::IsSubAssetLoaded(this))
		return;

	CRY_ASSERT(gEnv->bMultiplayer);

	CGameRules*  pGameRules = g_pGame->GetGameRules();
	CPlayer*  pClientActor = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());

	enum EPredatorBars
	{
		eHB_Soldier,		// Order must match the names in the flash asset.
		eHB_Predator,
		eHB_None
	} gladiatorModeBar;

	if (pClientActor && !pClientActor->HasNanoSuit())
	{
		gladiatorModeBar = eHB_Soldier;
	}
	else if (pGameRules && pGameRules->GetGameMode() == eGM_Gladiator)
	{
		gladiatorModeBar = eHB_Predator;
	}
	else
	{
		gladiatorModeBar = eHB_None;
	}

	m_pCurrentHUDStyleItems->m_background->GotoAndStop(1);

	m_pCurrentHUDStyleItems->m_objectSuitModes[eNanoSuitMode_Armor]->SetVisible(m_suitMode==eNanoSuitMode_Armor);
	m_pCurrentHUDStyleItems->m_objectSuitModes[eNanoSuitMode_Stealth]->SetVisible(m_suitMode==eNanoSuitMode_Stealth);

	const int numEnergyBars = GetNumEnergyBars();

	for (int i = 0; i < numEnergyBars; ++ i)
	{
		if (m_pCurrentHUDStyleItems->m_energyBarAssets[i].m_bValid)
		{
			if (gladiatorModeBar == eHB_None)
			{
				m_pCurrentHUDStyleItems->m_energyBarAssets[i].m_objectEnergy->SetVisible(true);
			}
			else
			{
				m_pCurrentHUDStyleItems->m_energyBarAssets[i].m_objectEnergy->SetVisible(i == gladiatorModeBar);
			}
		}
	}
}



void CHUD_EnergyAndSuitMode::InitHUDStyleItems(const char* szRootStyleElementName, SHudStyleEnergyAndSuitModeItems& hudStyleItems, IHUDAsset* pAsset)
{
	CryFixedStringT<32> rootPath;
	const int energyBars = GetNumEnergyBars();
	assert(energyBars<=eNEB_NumEnergyBars);

	const char *pEnergyBarName = "Energy_Bar";
	
	if (gEnv->bMultiplayer)
	{
		CPlayer *pClientActor = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
		if (pClientActor)
		{
			if (!pClientActor->HasNanoSuit() || (pClientActor->GetNanoSuit()->GetNanosuitType() == eNanoSuitType_Hunter))
			{
				pEnergyBarName = "Hunter_Energy_Bar";
			}
		}
	}

	for (int i = 0; i < energyBars; ++ i)
	{
		rootPath.Format("%s.%s", szRootStyleElementName, pEnergyBarName);
		if (i!=0) // For SP compatibility default has no num. 
		{
			rootPath.append(string().Format("%d", i).c_str());
		}
		hudStyleItems.m_energyBarAssets[i].InitFlash(pAsset, rootPath.c_str());

		if (!CNanoSuit::UseSpecificEnergyBars())
		{
			break;
		}
	}

	rootPath.Format("%s.SuitMode_Armor", szRootStyleElementName);
	HUD_FLASHVAROBJ_REG(pAsset,  rootPath.c_str(), hudStyleItems.m_objectSuitModes[eNanoSuitMode_Armor]);

	rootPath.Format("%s.SuitMode_Stealth", szRootStyleElementName);
	HUD_FLASHVAROBJ_REG(pAsset, rootPath.c_str(), hudStyleItems.m_objectSuitModes[eNanoSuitMode_Stealth]);

	rootPath.Format("%s.Background", szRootStyleElementName);
	HUD_FLASHVAROBJ_REG(pAsset, rootPath.c_str(), hudStyleItems.m_background);
	
	rootPath.Format("%s.SuitBG_red", szRootStyleElementName);
	HUD_FLASHVAROBJ_REG(pAsset, rootPath.c_str(), hudStyleItems.m_bgSuit);
	hudStyleItems.m_bgSuit->SetVisible(false);

	if (gEnv->bMultiplayer)
	{
		rootPath.Format("%s.NanovisionBar", szRootStyleElementName);
		HUD_FLASHVAROBJ_REG(pAsset, rootPath.c_str(), hudStyleItems.m_nanovisionBar);
	}
}

void CHUD_EnergyAndSuitMode::SetHUDStyle(const EHUDStyle hudStyle)
{
	CRY_ASSERT(hudStyle < eHUDStyle_NUMSTYLES);
	CRY_ASSERT(m_pCurrentHUDStyleItems != NULL);

	if (m_hudStyle != hudStyle)
	{
		m_dirty = eDF_All;
		m_hudStyle = hudStyle;
		m_pCurrentHUDStyleItems = &m_hudStyleItems[hudStyle];
		CRY_ASSERT(m_pCurrentHUDStyleItems != NULL);

		// Refresh energy bars
		for (int i = 0; i < GetNumEnergyBars(); i++)
		{
			PREFAST_SUPPRESS_WARNING (6385)
			SEnergyBar& energyBar = m_energyBars[i];
			energyBar.m_dirty |= CHUD_EnergyAndSuitMode::eDF_EnergyCritical;
			const float fEnergy = (float)energyBar.m_energy;
			energyBar.m_energy = -1;
			SetEnergy(fEnergy, (ENanoSuitEnergyBar) i);
		}
	}
}


int CHUD_EnergyAndSuitMode::GetNumEnergyBars() const
{
	return gEnv->bMultiplayer ? eNEB_NumEnergyBars : 1;
}

void CHUD_EnergyAndSuitMode::StateActivated( const bool active )
{
	CHUDObject::StateActivated(active);

	if(!m_visible && gEnv->bMultiplayer && active && m_ammoRoot)
	{
		m_ammoRoot->SetVisible(false);
	}
}

bool CHUD_EnergyAndSuitMode::IsModeWithHealthBar( CGameRules * pGameRules )
{
	return (pGameRules && ((pGameRules->GetGameMode() == eGM_Gladiator)|| (pGameRules->GetGameMode() == eGM_Assault)))
		|| g_pGameCVars->g_modevarivar_disableNanosuit;
}

//////////////////////////////////////////////////////////////////////////
