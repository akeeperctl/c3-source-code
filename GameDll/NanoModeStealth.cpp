/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2008.
-------------------------------------------------------------------------
$Id:$
$DateTime$
Description: Stealth mode implementation
-------------------------------------------------------------------------
History:
- 10-3-2008: Created by Benito G.R.
- 20-10-2009: Renamed to stealth mode

*************************************************************************/

#include "StdAfx.h"
#include "NanoSuit_v2.h"
#include "NanoModeStealth.h"
#include "Player.h"
#include "Audio/GameAudio.h"
#include "Audio/AudioSignalPlayer.h"
#include "WeaponSystem.h"
#include "Weapon.h"
#include "Game.h"
#include "GameRules.h"
#include "Battlechatter.h"
#include "PersistantStats.h"
#include "FireMode.h"

#include "GameCodeCoverage/GameCodeCoverageTracker.h"
#include "AI/GameAIRecorder.h"

#include "IAIActor.h"
#include "Throw.h"

CNanoModeStealth::CNanoModeStealth(CNanoSuit& nanoSuit)
: m_nanoSuit(nanoSuit)
, m_suitVoiceCounter(0)
,	m_cloakingTimer(-1.0f)
, m_cloakedTimer(-1.0f)
, m_bIsSprinting(false)
{
	SCloakInterferenceGameEffectParams cloakInterferenceInitParams;
	cloakInterferenceInitParams.entityId = m_nanoSuit.GetOwner().GetEntityId();
	m_cloakInterferenceGameEffect.Initialise(&cloakInterferenceInitParams);
}

CNanoModeStealth::~CNanoModeStealth()
{
}

//-----------------------------------
void CNanoModeStealth::Release()
{
	m_cloakInterferenceGameEffect.Release();
	delete this;
}

//-------------------------------------
void CNanoModeStealth::Reset()
{
	m_suitVoiceCounter = 0;
}

//-------------------------------------
void CNanoModeStealth::Activate(bool activate)
{
	if(activate)
	{
		CCCPOINT(Nanosuit_StealthMode_On);

		m_nanoSuit.m_suitGameParams.ApplyGameParametersMods(m_nanoSuit.m_nanoSuitParams.GetModePropertiesMod(GetType()));

		SNanoSuitEnergyParams energyParams = m_nanoSuit.m_nanoSuitParams.GetModeEnergyMod(GetType());

		CPlayer& player = m_nanoSuit.GetOwner();
		player.SendPerkEvent(EPE_OverrideStealthEnergyParams, &energyParams);
		m_nanoSuit.m_suitGameParams.GetEnergy().PatchModeModifiers(energyParams);

		RecordAIComment(m_nanoSuit.GetOwner().GetEntityId(), "Suit Change: Stealth");

		SetCloak(true);
		
		if ( player.IsClient() )
		{
			StopOwnerWeapon(player);
		}
	}
	else
	{
		CCCPOINT(Nanosuit_StealthMode_Off);
		SetCloak(false);

		m_nanoSuit.CancelSuitActionSoundsByName("AfterActivate_Stealth");

		m_nanoSuit.m_suitGameParams.GetEnergy().RestoreToDefaultModifiers();
		m_nanoSuit.m_suitGameParams.RestoreDefaultParameters();

		if (m_bIsSprinting)
		{
			m_bIsSprinting = false;
			if (m_cloakInterferenceGameEffect.IsFlagSet(GAME_EFFECT_ACTIVE) && (m_cloakInterferenceGameEffect.GetMode() == CCloakInterferenceGameEffect::eCIM_Flicker))
			{
				m_cloakInterferenceGameEffect.SetActive(false);
			}
		}
		
		if (gEnv->bMultiplayer == false)
		{
			if (m_cloakInterferenceGameEffect.IsFlagSet(GAME_EFFECT_ACTIVE) && (m_nanoSuit.GetGameParams().GetEnergy().Get() <= 0.0f))
			{
				m_cloakInterferenceGameEffect.SetActive(false);
			}
		}
	}
}

//----------------------------------
void CNanoModeStealth::StopOwnerWeapon(const CPlayer& player)
{
	CWeapon* pWeapon = player.GetWeapon(player.GetCurrentItemId());
	if(pWeapon)
	{
		CFireMode* pFireMode = static_cast<CFireMode*>(pWeapon->GetFireMode(pWeapon->GetCurrentFireMode()));
		if (pFireMode && pFireMode->IsFiring() && !pFireMode->IsCharging())
		{
			if(!crygti_cast<CThrow*>(pFireMode))	// Allow Throw weapons as they won't disrupt cloak.
			{
				pWeapon->StopFire();
			}
		}
	}
}

//----------------------------------
void CNanoModeStealth::TriggerFlickeringPulse( const float overrideElectricTimer )
{
	const bool interferenceNonActive = !m_cloakInterferenceGameEffect.IsFlagSet(GAME_EFFECT_ACTIVE);
	if(interferenceNonActive)
	{
		SetInterference(true);
		SetRestoreStealthAfterInterference(true);
		SetOverrideElectricalTimer( overrideElectricTimer );
	}
}

//----------------------------------
void CNanoModeStealth::Update(float frameTime)
{
	if((gEnv->bMultiplayer == false) && m_nanoSuit.m_suitGameParams.IsSuitFlagSet(eNanoSuitFlag_Cloaking))
	{
		UpdateCloaking(frameTime);
	}

	UpdateCloakFlickering(frameTime);
}

//-------------------------------------
void CNanoModeStealth::UpdateCloaking(float frameTime)
{
	if(m_cloakingTimer >= 0)
	{
		m_cloakingTimer -= frameTime;

		if(m_cloakingTimer < 0.0f)
		{
			if(IAIActor* pAIActor = m_nanoSuit.GetAIActor())
			{
				AgentParameters ap = pAIActor->GetParameters();
				ap.m_fCloakScaleTarget = 1.0f;
				pAIActor->SetParameters(ap);
			}

			IAIObject *pOwnerAI = m_nanoSuit.GetOwner().GetEntity()->GetAI();
			if (pOwnerAI)
			{
				pOwnerAI->Event(AIEVENT_PLAYER_STUNT_CLOAK, 0);
			}

		}
	}

	assert(m_cloakedTimer >= 0.0f);
	m_cloakedTimer -= frameTime;
	if(m_cloakedTimer < 0.0f)
	{
		//Set a flag so the system knows the player has been cloaked a significant period of time
		m_nanoSuit.ClearSuitFlag(eNanoSuitFlag_Cloaking);
		m_nanoSuit.SetSuitFlag(eNanoSuitFlag_Cloaked);
	}
}

//-------------------------------------
void CNanoModeStealth::UpdateCloakFlickering(float frameTime)
{
	if ((g_pGameCVars->g_cloakFlickerOnRun == 1) || (gEnv->bMultiplayer && (g_pGameCVars->g_cloakFlickerOnRun == 2)))
	{
		if (m_nanoSuit.GetOwner().IsSprinting() != m_bIsSprinting)
		{
			m_bIsSprinting = !m_bIsSprinting;
			if (!m_cloakInterferenceGameEffect.IsFlagSet(GAME_EFFECT_ACTIVE) || (m_cloakInterferenceGameEffect.GetMode() == CCloakInterferenceGameEffect::eCIM_Flicker))
			{
				m_cloakInterferenceGameEffect.SetMode(CCloakInterferenceGameEffect::eCIM_Flicker);
				m_cloakInterferenceGameEffect.SetActive(m_bIsSprinting);
				if (!m_bIsSprinting)
				{
					SetCloak(false);
					SetCloak(true);
				}
			}
		}
	}
}

//-------------------------------------
void CNanoModeStealth::ProcessEvent(const SNanoSuitEvent& event)
{
	const SNanoSuitGameParameters& suitParams = m_nanoSuit.GetGameParams();

	switch(event.event)
	{
		case eNanoSuitEvent_SHOT:
		{
			float energyMultiplier = (float)__fsel(-(event.fParam+FLT_EPSILON), 1.0f, event.fParam);
			if(energyMultiplier)
			{
				m_nanoSuit.ProcessSuitActionByName("Shot_Cloaked", true, energyMultiplier);
				m_nanoSuit.GetOwner().SendPerkEvent(EPE_ShotFromCloak);
			
				const bool isSilent = event.bParam;
				const bool flickerOnShot = (gEnv->bMultiplayer == false) && !isSilent;
				if(flickerOnShot)
				{
					const SNanoSuitEnergy& suitEnergy = m_nanoSuit.GetGameParams().GetEnergy();
					const float currentEnergy = suitEnergy.Get();
					const float inmediateConsumption = suitEnergy.GetImmediateConsumption();
					if(inmediateConsumption < currentEnergy)
					{
						const float electricityTime = clamp_tpl(inmediateConsumption / suitEnergy.GetMaxEnergy(), 0.0f, 1.0f);
						TriggerFlickeringPulse( electricityTime );
					}
				}
			}
		}
		break;

		case eNanoSuitEvent_HIT:
			{
				bool isFallHit = (event.nParam == CGameRules::EHitType::Fall);
				m_nanoSuit.ProcessSuitActionByName(isFallHit ? "FallHit_Cloaked" : "Hit_Cloaked");
				
			}
			break;

		case eNanoSuitEvent_MELEE:
		case eNanoSuitEvent_KICK:
			{
				if ((m_nanoSuit.GetNanosuitType() != eNanoSuitType_Hunter) && (!g_pGameCVars->g_infiniteCloak))
				{
					if(!gEnv->bMultiplayer)
					{
						m_cloakInterferenceGameEffect.SetMode(CCloakInterferenceGameEffect::eCIM_FlickerThenDeactivate);
						m_cloakInterferenceGameEffect.SetActive(true);
					}

					if( event.nParam & eNanoSuitParamFlags_RESTORE_CLOAK )
					{
						m_cloakInterferenceGameEffect.SetRestoreStealth( true ) ;
						m_cloakInterferenceGameEffect.SetOverrideElectricalTimer( event.fParam );
					}
				}

				if (event.event == eNanoSuitEvent_MELEE)
				{
					if( event.sParam )
					{
						m_nanoSuit.ProcessSuitActionByName( event.sParam );
					}
					else
					{
						m_nanoSuit.ProcessSuitActionByName( event.bParam ? "Melee_Boosted" : "Melee_Cloaked");
					}
				}
				else
				{
					m_nanoSuit.ProcessSuitActionByName( event.bParam ? "Kick_Boosted" : "Melee_Cloaked");
				}
			}
			break;

		case eNanoSuitEvent_PERK_STAMP:
			{
				m_nanoSuit.ProcessSuitActionByName("Perk_Stamp");
			}
			break;


		case eNanoSuitEvent_ONAFTER_MODE_ACTIVATION:
			{
				const CNanoSuitParams::SSuitVoiceParams& voiceParams = m_nanoSuit.GetNanoSuitParams().GetVoiceParams();
				const bool playSuitVoice = voiceParams.IsUnlimited() || (m_suitVoiceCounter < voiceParams.maxRepetitions);
				if(playSuitVoice)
				{
					m_nanoSuit.ProcessSuitActionByName("AfterActivate_Stealth");
					m_suitVoiceCounter++;
				}
			}			
			break;

		default:
			break;
	}
}

//------------------------------------------
ENanoSuitDisableState CNanoModeStealth::GetDesiredDisableState() const
{
	return eNanoSuitDisableState_UnCloak;
}

//--------------------------------------------------------------------
void CNanoModeStealth::SetCloak(bool set)
{
	if ((m_nanoSuit.m_suitGameParams.IsCloakEnabled() == set) && !m_nanoSuit.IsReseting())
		return;

	m_nanoSuit.m_suitGameParams.SetCloaked(set);

	CPlayer& suitOwner = m_nanoSuit.GetOwner();

	if (set)
	{
		EntityId ownerId = suitOwner.GetEntityId();

		m_nanoSuit.ActivateSuitStateByName("Cloak", true, 0.0f);

		suitOwner.SendMusicLogicEvent(eMUSICLOGICEVENT_CLOAKMODE_ENTER);
		IActor *pClient=gEnv->pGame->GetIGameFramework()->GetClientActor();
		if(pClient)
		{
			CPlayer *pPlayer = static_cast<CPlayer*>(pClient);
			
			pPlayer->SendPerkEvent(EPE_PlayerCloaking, &ownerId);
		}

		BATTLECHATTER(BC_Cloaking, ownerId);

		//Only acknowledge to the AI that player is cloaking, if not in the process of decloaking
		if(!gEnv->bMultiplayer)
		{
			if(!m_nanoSuit.GetGameParams().IsSuitFlagSet(eNanoSuitFlag_Decloaking))
			{
				m_nanoSuit.SetSuitFlag(eNanoSuitFlag_Cloaking);
				//Nanosuit is cloaking, start the timer
				if(m_nanoSuit.GetOwner().IsPerkActive(ePerk_Phantom))
				{
					m_cloakingTimer = max(0.0f, m_nanoSuit.GetOwner().GetPerkData<float>(EPD_GetCloakTimeDelay));
				}
				else
				{
					m_cloakingTimer = g_pGameCVars->ai_CloakingDelay;
				}
				//Make sure that the time to register a complete cloak is no shorter than the cloaking delay
				m_cloakedTimer = max(0.0f, max(m_cloakingTimer, g_pGameCVars->ai_CompleteCloakDelay) );
			}
			else
			{
				if(IAIActor* pAIActor = m_nanoSuit.GetAIActor())
				{
					AgentParameters ap = pAIActor->GetParameters();
					ap.m_fCloakScaleTarget = 1.0f;
					pAIActor->SetParameters(ap);
				}
			}
		
			m_nanoSuit.ClearSuitFlag(eNanoSuitFlag_Decloaking);
		}

		//
		// Set distance bias on weapons, to ensure consistent cloak render order
		//

		IEntity *pPlayerEntity = suitOwner.GetEntity();
		uint32 entityFlags = pPlayerEntity->GetSlotFlags(0);

		//Nearest is set, assume first person
		if(entityFlags & ENTITY_SLOT_RENDER_NEAREST)
		{
			ICharacterInstance *pMainChar			= pPlayerEntity->GetCharacter(0);
			pMainChar->SetFlags( pMainChar->GetFlags() | CS_FLAG_BIAS_SKIN_SORT_DIST );
		}
	}
	else
	{
		m_nanoSuit.ActivateSuitStateByName("Cloak", false, 0.0f);

		suitOwner.SendMusicLogicEvent(eMUSICLOGICEVENT_CLOAKMODE_LEAVE);

		if(!gEnv->bMultiplayer)
		{
			//If the owner didn't have time to fully cloak, then "uncloak" immediately and don't inform the AI.
			if(!m_nanoSuit.GetGameParams().IsSuitFlagSet(eNanoSuitFlag_Cloaked))
			{
				if(IAIActor* pAIActor = m_nanoSuit.GetAIActor())
				{
					AgentParameters ap = pAIActor->GetParameters();
					ap.m_fCloakScaleTarget = 0.0f;
					ap.m_bCloaked = false;
					pAIActor->SetParameters(ap);
				}
			}
			//Otherwise start an uncloaking delay
			else
			{
				m_nanoSuit.SetSuitFlag(eNanoSuitFlag_Decloaking);
			}

			m_nanoSuit.ClearSuitFlag(eNanoSuitFlag_Cloaked);
			m_nanoSuit.ClearSuitFlag(eNanoSuitFlag_Cloaking);
		}

		IEntity *pPlayerEntity = suitOwner.GetEntity();
		uint32 entityFlags = pPlayerEntity->GetSlotFlags(0);

		if(entityFlags & ENTITY_SLOT_RENDER_NEAREST)
		{
			ICharacterInstance *pMainChar = pPlayerEntity->GetCharacter(0);
			pMainChar->SetFlags( pMainChar->GetFlags() & (~CS_FLAG_BIAS_SKIN_SORT_DIST) );
		}
	}

	suitOwner.SetCloakLayer(set);

	bool enable = set;
	suitOwner.SendPerkEvent(EPE_SetCloak, &set);
}
//-------------------------------------
ENanoSuitMode CNanoModeStealth::GetType() const
{
	return eNanoSuitMode_Stealth;
}

//-------------------------------------
void CNanoModeStealth::GetMemoryUsage(ICrySizer* s) const
{
	s->Add(*this);
}
