/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2008.
-------------------------------------------------------------------------
$Id:$
$DateTime$
Description:  Nanosuit v2 
-------------------------------------------------------------------------
History:
- 3-3-2008: Created by Benito G.R.

*************************************************************************/

#include "StdAfx.h"

#include "NanoSuit_v2.h"
#include "Player.h"
#include "GameCVars.h"

#include "HUD/HUD.h"
#include "HUD/HUDEventWrapper.h"
#include "HUD/Objects/HUD_EnergyOverlay.h"

#include "NanoModeArmor.h"
#include "NanoModeStealth.h"
#include "NanoModeDefault.h"

#include "ScreenEffects.h"
#include "Game.h"

#include "GameRules.h"
#include "TeamPerks.h"

#include "ITargetTrackManager.h"
#include "PersistantStats.h"
#include "GameCodeCoverage/GameCodeCoverageTracker.h"
#include "Weapon.h"
#include "ActorManager.h"
#include "PlayerInput.h"
#include "Effects/GameEffects/NanoGlassGameEffect.h"

#include "Utility/CryWatch.h"
#include "Utility/CryDebugLog.h"

#include "GameRulesModules/IGameRulesPlayerStatsModule.h"
#include "GameRulesModules/IGameRulesObjectivesModule.h"
#include "GameActions.h"
#include "Battlechatter.h"
#include "SuitVisorLayer.h"
#include "HUD/HUDSilhouettes.h"
#include "IAIActor.h"

#ifdef SERVER_CHECKS
#include "AntiCheatManager.h"
#endif

#define NANOSUIT_DATA_FILE		"scripts/entities/nanosuit/nanosuit.xml"
#define HUNTER_DATA_FILE			"scripts/entities/nanosuit/hunter.xml"

const float DELAYTIMEEVENT_AFTERACTIVATION = 0.7f;  // seconds
const float DELAYTIMEEVENT_SUITVOICE = 0.2f;

const char* CNanoSuit::s_nanoSuitModeName[eNanoSuitMode_Last] = 
{
	"Default",
	"Armor",
	"Stealth"
};

const char* CNanoSuit::s_nanoSuitMultiplayerMappedModeName[eNanoSuitMultiplayerMappedMode_Last] = 
{
	"Power",
	"Armor",
	"Stealth",
	"Tactical"
};

#ifndef _RELEASE
static void CmdArmResetTest(IConsoleCmdArgs* pCmdArgs);
static void CmdArmTestHit(IConsoleCmdArgs* pCmdArgs);
#endif

#if DEBUG_NANOSUIT
namespace
{
	void WatchSuitAllEnergyLevels( const CPlayer& nanoSuitOwner )
	{
		if (g_pGameCVars->g_watchSuitAllEnergyLevels != 0)
		{
			if (nanoSuitOwner.GetEntityId() == gEnv->pGame->GetIGameFramework()->GetClientActorId())
			{
				if (IGameRulesPlayerStatsModule* pPlayStatsMod=g_pGame->GetGameRules()->GetPlayerStatsModule())
				{
					const int  numStats = pPlayStatsMod->GetNumPlayerStats();
					for (int i=0; i<numStats; i++)
					{
						const SGameRulesPlayerStat*  pPlayerStats = pPlayStatsMod->GetNthPlayerStats(i);
						if (const CPlayer* pPlayer = static_cast< CPlayer* >( g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(pPlayerStats->playerId) ))
						{
							if (const CNanoSuit* nanoSuit = pPlayer->GetNanoSuit())
							{
								CryWatch(" [%s] health = %f (as a pcnt = %d), energy = %f", pPlayer->GetEntity()->GetName(), pPlayer->GetHealth(), pPlayer->GetHealthAsRoundedPercentage(), nanoSuit->GetGameParams().GetEnergy().Get());
								if (nanoSuit->UseSpecificEnergyBars())
								{
									for (int j = 0; j < eNEB_NumEnergyBars; ++ j)
									{
										CryWatch("     Energy %d: %f", j, nanoSuit->GetGameParams().GetSpecificEnergyAmount((ENanoSuitEnergyBar)i));
									}
								}
							}
						}
					}
				}
			}
		}
	}
}
#endif

CNanoSuitParams& CNanoSuit::GetNanoSuitParams()
{
	return GetNanoSuitParams( m_suitType );
}

CNanoSuitParams& CNanoSuit::GetNanoSuitParams( ENanoSuitType suitType )
{
	// We need a separate copy of nanoSuitParams for Standard Nanosuits, and Hunter Nanosuits
	static CNanoSuitParams s_nanoSuitParams[ eNanoSuitType_LastNanoSuit ];

	if( suitType < eNanoSuitType_LastNanoSuit && suitType > eNanoSuitType_Invalid )
	{
		return s_nanoSuitParams[ suitType ];
	}
	else
	{
		CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "NanoSuit: Invalid suit type value %d, defaulting to standard", suitType );
		return s_nanoSuitParams[ eNanoSuitType_Standard ];
	}
}

void CNanoSuit::InitCVars()
{
#ifndef _RELEASE
	REGISTER_COMMAND("arm_resetTest", CmdArmResetTest, VF_CHEAT, CVARHELP("Reset info for armour hit test"));
	REGISTER_COMMAND("arm_testHit", CmdArmTestHit, VF_CHEAT, CVARHELP("Perform a test hit to test armour"));
#endif
}

//Constructor, destructor

CNanoSuit::CNanoSuit(CPlayer& _owner, CSuitVisorLayer& _visorLayer, ENanoSuitType suitType)
: m_suitOwner(_owner)
, m_visorLayer(_visorLayer)
, m_suitType(suitType)
, m_nanoSuitParams(GetNanoSuitParams(suitType))
, m_pNanoMode(NULL)
, m_suitLayerOverride(ZERO)
, m_suitLayerOverrideTimer(0.f)
, m_disableSprintTimer(0.f)
, m_lastPickedDisableState(eNanoSuitDisableState_Default)
, m_suitDeathEffectTriggered(false)
, m_empBlastTriggered(false)
, m_shouldChangeToArmourWhenShooting(false)
, m_showingMaxSuitEffect(false)
, m_maxSuitEffectEnabled(false)
, m_serializedSuperChargeTimeout(0.0f)
#ifdef SERVER_CHECKS
, m_AntiCheat_TimeFirstShotInCloakWasFired(0.0f)
, m_AntiCheat_DoTestForPlayerDecloaked(false)
#endif
{
	Init();

	m_shotCloakedActionId = CryHashStringId::GetIdForName("Shot_Cloaked");
}

CNanoSuit::~CNanoSuit()
{
	Release();
}

//-------------------------------------------------
void CNanoSuit::Init()
{
	CreateNanoModes();
	
	m_nanoSuitParams.AddNanoSuit(this);

	m_powerLayer.InitWithSuit(this);
	m_visorLayer.InitWithSuit(this);

	//Each suit needs some instanced copy of certain data
	m_specialSuitStates = m_nanoSuitParams.GetSuitStates();
	m_suitGameParams = m_nanoSuitParams.GetDefaultGameParams();

	m_pNanoMode = m_nanoModes[eNanoSuitMode_Default];

	SMaximumSuitGameEffectParams maximumSuitInitParams;
	maximumSuitInitParams.entityId = m_suitOwner.GetEntityId();
	maximumSuitInitParams.autoUpdatesWhenActive = (gEnv->bMultiplayer == false);
	m_maximumSuitPerkGameEffect.Initialise(&maximumSuitInitParams);

	CGameRules* pGameRules = g_pGame->GetGameRules();
	if(!gEnv->bMultiplayer || !pGameRules->AreNanosuitCloakRenderParamsSet(m_suitType)) //SP only have one suit so don't need to care
	{
		gEnv->pSystem->GetIRenderer()->SetCloakParams(m_nanoSuitParams.GetRenderCloakParams());
		pGameRules->NanosuitCloakRenderParamsSet(m_suitType);
	}

	Reset();
}

//-------------------------------------------------
void CNanoSuit::Reset()
{
	m_reseting = true;
	
	for (uint32 i=0; i<eNanoSuitMode_Last; ++i)
		m_allowedModes[i] = true;

	if(m_suitOwner.IsClient())
		OnVisorToggled(false);

	StopSuitDeathEffect();

	m_suitGameParams.Reset();
	m_suitWasStressed = false;
	m_lastState = eNanoSuitState_Normal;
	m_notifiedAfterModeActivation = false;
	m_suitModeTimer = 0.0f;
	m_decloakingTimer = -1.0f;
	m_postStealthTimer = 0.0f;
	m_modeTransitioning = false;
	m_hasSilhouette	= false;
	m_suitDisruptor = false;
	m_curretSuitShaderLayerTransitionWeight = 0.0f;
	m_disableSprintTimer = 0.0f;
	m_lastPickedDisableState = eNanoSuitDisableState_Default;

	m_timeLastHit = 0.f;
	m_timeLastShotInStealth = 0.f;
	m_lastShotInStealthShooterId = 0;

#ifdef SERVER_CHECKS
	m_AntiCheat_TimeFirstShotInCloakWasFired = 0.0f;
	m_AntiCheat_DoTestForPlayerDecloaked = false;
#endif

	OnSuitStateChanged();
	DoActivateMode(eNanoSuitMode_Default);
	SynchNanoSuitMaterial();

	StopRunningSpecialStates();
	EndModeTransition();
	
	m_powerLayer.Reset();
	m_visorLayer.Reset();

	for(int modeIdx = 0; modeIdx < eNanoSuitMode_Last; ++modeIdx)
	{
		m_nanoModes[modeIdx]->Reset();
	}

	if(!gEnv->bMultiplayer)
	{
		//Disable nanosuit boost if it was left active
		const bool isNotLoadingSavedGame = (gEnv->pSystem->IsSerializingFile() == 0);
		if (isNotLoadingSavedGame)
		{
			if (m_suitOwner.IsPerkActive(ePerk_TeamSuitBoost))
			{
				m_suitOwner.SetPerkActive(ePerk_TeamSuitBoost, false);
			}
		}
	}

	ResetCloakHighlight();

	m_reseting = false;
}

//-------------------------------------------------
void CNanoSuit::CreateNanoModes()
{
	//WARNING - Keep order defined in NanoSuitDefs.h (enum ENanoSuitMode)
	m_nanoModes.push_back(new CNanoModeDefault(*this));
	m_nanoModes.push_back(new CNanoModeArmor(*this));
	m_nanoModes.push_back(new CNanoModeStealth(*this));
}

//-----------------------------------------------
void CNanoSuit::Release()
{
	m_reseting = true;

	m_pNanoMode->Activate(false);

	TNanoModeVector::iterator endIt = m_nanoModes.end();
	for(TNanoModeVector::iterator it = m_nanoModes.begin(); it!=endIt; ++it )
	{
		SAFE_RELEASE(*it);
	}
	m_nanoModes.clear();

	m_pNanoMode = NULL;
	m_nanoSuitParams.RemoveNanoSuit(this);

	m_maximumSuitPerkGameEffect.Release();

	CAudioSignalPlayer *energyBarAudioSignal = m_nanoSuitParams.GetEnergyBarAudioSignal();
	//energyBarAudioSignal->Stop(m_suitOwner.GetEntityId());
	energyBarAudioSignal->Reset();
}

IAIActor* CNanoSuit::GetAIActor() const
{
	IEntity *pOwner = m_suitOwner.GetEntity();
	IAIObject *pOwnerAI = pOwner->GetAI();
	if (pOwnerAI)
	{
		return CastToIAIActorSafe(pOwnerAI);
	}

	return NULL;
}

//----------------------------------------------
void CNanoSuit::SetMaximumSuitMaterial(bool setMaterial)
{
	m_maxSuitEffectEnabled = setMaterial;
	UpdateMaximumSuitMaterial(GetActiveMode());
}

//----------------------------------------------
void CNanoSuit::UpdateMaximumSuitMaterial(ENanoSuitMode mode)
{
	const bool enabled = m_maxSuitEffectEnabled && (!gEnv->bMultiplayer || (mode != eNanoSuitMode_Stealth));
	if (m_showingMaxSuitEffect != enabled)
	{
		m_maximumSuitPerkGameEffect.SetActive(enabled);
		m_showingMaxSuitEffect = enabled;
	}
}

//----------------------------------------------
void CNanoSuit::ActivateMode(ENanoSuitMode mode, bool defaultDueToNoEnergy/*=false*/)
{
	if (gEnv->bServer)
	{
		if (DoActivateMode(mode))
		{
			ClearSuitFlag(eNanoSuitFlag_AutoArmour);
			ClearSuitFlag(eNanoSuitFlag_TemporaryDecloak);

			if (mode != eNanoSuitMode_Default)
			{
				ClearSuitFlag(eNanoSuitFlag_EnteredDefaultStateDueToNoEnergy);
			}

			CHANGED_NETWORK_STATE_REF(m_suitOwner, CPlayer::ASPECT_NANO_SUIT_SETTING);
		}
	}
	else if (m_suitOwner.IsClient())
	{
		if (DoActivateMode(mode))
		{
			m_suitOwner.GetGameObject()->InvokeRMI(CPlayer::SvRequestSuitMode(), CPlayer::SSuitModeParams(mode, defaultDueToNoEnergy), eRMI_ToServer);
		}
	}
}

//----------------------------------------------
bool CNanoSuit::DoActivateMode(ENanoSuitMode mode)
{
	if((mode == m_suitGameParams.GetMode()) || (mode <= eNanoSuitMode_Invalid) || (mode >= eNanoSuitMode_Last) || ((gEnv->bServer || m_suitOwner.IsClient()) && !m_allowedModes[mode]) )
	{
		return false;
	}

	m_suitModeTimer = 0.0f;

	if(mode == eNanoSuitMode_Stealth && !m_suitGameParams.IsSuitFlagSet(eNanoSuitFlag_ForceDecloak))
	{
		m_postStealthTimer = 0.0f;
	}

	m_pNanoMode->Activate(false);

	//Nanosuit is decloaking, start the timer
	if(!gEnv->bMultiplayer && m_suitGameParams.m_mode == eNanoSuitMode_Stealth && m_suitGameParams.IsSuitFlagSet(eNanoSuitFlag_Decloaking))
	{
		if(m_suitOwner.IsPerkActive(ePerk_Phantom))
		{
			m_decloakingTimer = max(0.0f, m_suitOwner.GetPerkData<float>(EPD_GetCloakTimeDelay));
		}
		else
		{
			m_decloakingTimer = max(0.0f, g_pGameCVars->ai_UnCloakingDelay);
		}
	}

	if (UseSpecificEnergyBars())
	{
		if (mode == eNanoSuitMode_Stealth)
		{
			m_suitGameParams.SetEnergyBar(eNEB_Stealth);
		}
		else
		{
			m_suitGameParams.SetEnergyBar(eNEB_Default);
		}
	}

	m_suitGameParams.m_mode = mode; 
	m_pNanoMode = m_nanoModes[mode];

	m_pNanoMode->Activate(true);

	m_notifiedAfterModeActivation = false;

	UpdateSoundParam();
	UpdateAIClassThreat();

	StartModeTransition();

	SynchNanoSuitMaterial();

	OnSuitModeChanged();

	m_suitOwner.AddHeatPulse(0.3f, 0.75f);

	ClearSuitFlag(eNanoSuitFlag_ArmourBroken);

	UpdateMaximumSuitMaterial(mode);

	return true;
}


//----------------------------------------------
void CNanoSuit::AllowMode( ENanoSuitMode mode, bool allow )
{
	if (mode>=0 && mode<eNanoSuitMode_Last)
		m_allowedModes[mode] = allow;

	// activate another mode if current one is forbidden
	if (mode==m_suitGameParams.GetMode() && !allow)
	{
		for (uint32 i=0; i<eNanoSuitMode_Last; ++i)
		{
			if (m_allowedModes[i])
			{
				ActivateMode( ENanoSuitMode(i) )		;
				break;
			}
		}
	}

	// make sure cant forbid all modes	
	bool allAreForbidden = true;
	for (uint32 i=0; i<eNanoSuitMode_Last; ++i)
		allAreForbidden = allAreForbidden && !m_allowedModes[i];
		
	if (allAreForbidden)
	{
		m_allowedModes[eNanoSuitMode_Default] = true;
		ActivateMode( eNanoSuitMode_Default );
	}
}


//----------------------------------------------
bool CNanoSuit::IsModeAllowed( ENanoSuitMode mode )
{
	bool allowed = false;
	if (mode>=0 && mode<eNanoSuitMode_Last)
		allowed = m_allowedModes[mode];
	return allowed;
}

//----------------------------------------------
void CNanoSuit::ToggleVisor()
{
	m_visorLayer.ToggleVisor();
}

//----------------------------------------------
// only called when the visor state has changed.. on local client and remote players
void CNanoSuit::HandleVisorSFX(bool turnedOn)
{
	if (turnedOn)
	{
		ProcessSuitActionByName("Visor_Activated");
		ProcessSuitActionByName("Visor_Activated_Loop"); // TODO - add the two sounds into 1 signal instead
	}
	else
	{
		CancelSuitActionSoundsByName("Visor_Activated_Loop"); // to turn off the visor loop that was played when activated
		ProcessSuitActionByName("Visor_Deactivated");
	}
}

//----------------------------------------------------------
void CNanoSuit::OnVisorToggled(bool turnOn)
{
	CRY_ASSERT(m_suitOwner.IsClient());

	bool enabled = m_suitGameParams.IsSuitFlagSet(eNanoSuitFlag_VisorOn);

	if (turnOn)
	{
		m_suitGameParams.SetSuitFlag(eNanoSuitFlag_VisorOn);
	}
	else
	{
		m_suitGameParams.ClearSuitFlag(eNanoSuitFlag_VisorOn);
	}

	//visor changed
	if(enabled != turnOn)
	{
		CCCPOINT_IF(enabled, NanoSuit_VisorDisabled);
		CCCPOINT_IF(!enabled, NanoSuit_VisorEnabled);

		OnVisorSwitch();
		CHANGED_NETWORK_STATE_REF(m_suitOwner, CPlayer::ASPECT_NANO_SUIT_SETTING); // so that visor triggering can be detected for remote players
		HandleVisorSFX(turnOn);
	}
	else
	{
		CCCPOINT(NanoSuit_VisorDidNotToggle);
	}
}

//-----------------------------------------------
void CNanoSuit::ToggleVisionMode()
{
	if (GetGameParams().IsStateNormal())
		m_visorLayer.ToggleVisionMode();
}

//-----------------------------------------------
void CNanoSuit::ActivateVisionMode( const CSuitVisorLayer::EVisionMode visionMode, const bool playSuitVoice /* = true */)
{
	return m_visorLayer.ActivateVisionMode(visionMode, playSuitVoice);
}

//-----------------------------------------------
void CNanoSuit::SetExclusiveVisionMode(CSuitVisorLayer::EVisionMode mode)
{
	m_visorLayer.SetExclusiveVisionMode(mode);
}

//-----------------------------------------------
CSuitVisorLayer::EVisionMode CNanoSuit::GetExclusiveVisionMode() const
{
	return m_visorLayer.GetExclusiveVisionMode();
}

//-----------------------------------------------
void CNanoSuit::InformHealthHasBeenReduced()
{
	ENanoSuitMode currentMode = m_suitGameParams.GetMode();
	if(currentMode == eNanoSuitMode_Armor)
	{
		SNanoSuitEvent suitEvent; 
		suitEvent.event = eNanoSuitEvent_ARMOR_TAKE_DAMAGE;
		m_nanoModes[eNanoSuitMode_Armor]->ProcessEvent( suitEvent );
	}
}

//-----------------------------------------------
void CNanoSuit::UpdateSoundParam()
{
	IEntityAudioProxyPtr pAudioProxy =  crycomponent_cast<IEntityAudioProxyPtr>(GetOwner().GetEntity()->CreateProxy(ENTITY_PROXY_AUDIO));
	if (pAudioProxy)
	{
		const CAudioSignalPlayer::SRtpcParam rtpcParam = CAudioSignalPlayer::SRtpcParam::Create("player_suit_mode", m_suitGameParams.GetSoundParamValue());
		pAudioProxy->SetRtpcValue(rtpcParam.id, rtpcParam.value);
	}
}

//-----------------------------------------------
void CNanoSuit::UpdateAIClassThreat() const
{
	IAISystem *pAISystem = gEnv->pAISystem;
	ITargetTrackManager *pManager = pAISystem ? pAISystem->GetTargetTrackManager() : NULL;
	if (pManager)
	{
		assert(m_suitOwner.GetEntity());
		IAIObject *pAI = m_suitOwner.GetEntity()->GetAI();
		if (pAI)
		{
			const float fClassThreat = m_suitGameParams.GetProps().aiClassThreat;
			pManager->SetTargetClassThreat(pAI->GetAIObjectID(), fClassThreat);
		}
	}
}

//-----------------------------------------------
void CNanoSuit::SynchNanoSuitMaterial()
{
	const CNanoSuitParams::SSuitLayerEffects& layerFxParams = m_nanoSuitParams.GetLayerEffectParams();

	SetLayerEffectParameters(GetLayerEffectColour(layerFxParams), 1.0f);
}

//-----------------------------------------------
float CNanoSuit::CalculateRechargeRateScale()
{
	float rechargeScale = 1.f;
	if(m_suitOwner.IsPerkActive(ePerk_Regen))
	{
		CBasePerk * pPerkInstance = m_suitOwner.GetPerkInstance(ePerk_Regen);
		CRY_ASSERT_MESSAGE(pPerkInstance, "Perk Instance not valid, when the perk was active");

		if((pPerkInstance != NULL) && pPerkInstance->GetTier() >= CBasePerk::eTierTwo)
		{
			rechargeScale *= CPerkManager::GetInstance()->GetVars()->perk_Regen_energyRechargeScale;
		}
	}

	if(m_suitOwner.IsPerkActive(ePerk_EnergyUpgrade))
	{
		CBasePerk * pPerkInstance = m_suitOwner.GetPerkInstance(ePerk_EnergyUpgrade);
		CRY_ASSERT_MESSAGE(pPerkInstance, "Perk Instance not valid, when the perk was active");

		// Note: This perk is not existing in MP, so it's fine to check against eTierSPMaximum (if it gets enabled, it will assert internally)
		//       Regen is used in SP, but the multiplier is set to 1.0; yet it's better to accumulate the effects by multiplying
		if(pPerkInstance != NULL)
		{
			rechargeScale *= pPerkInstance->IsTier(CBasePerk::eTierSPMaximum) ? CPerkManager::GetInstance()->GetVars()->perk_energyUpdate_energyRechargeScale_Maximum :
				                                                                  CPerkManager::GetInstance()->GetVars()->perk_energyUpdate_energyRechargeScale;
		}
	}

	return rechargeScale;
}

//-----------------------------------------------
float CNanoSuit::CalculateHoldBreathConsumptionScale()
{
	if (gEnv->bMultiplayer == false)
	{
		if (m_suitOwner.IsPerkActive(ePerk_RapidFire))
		{
			CBasePerk* pPerk = m_suitOwner.GetPerkInstance(ePerk_RapidFire);
			const bool maximumMode = (pPerk != NULL) && pPerk->IsTier(CBasePerk::eTierSPMaximum);
			return maximumMode ? CPerkManager::GetInstance()->GetVars()->perk_rapidFire_holdBreathEnergyConsumptionScale_Maximum :
				CPerkManager::GetInstance()->GetVars()->perk_rapidFire_holdBreathEnergyConsumptionScale;
		}
	}

	return 1.0f;
}

//-----------------------------------------------
float CNanoSuit::CalculateNanosuitVisionConsumptionScale()
{
	if(m_suitOwner.IsPerkActive(ePerk_EnhancedVisor))
	{
		CBasePerk * pPerkInstance = m_suitOwner.GetPerkInstance(ePerk_EnhancedVisor);
		CRY_ASSERT_MESSAGE(pPerkInstance, "Perk Instance not valid, when the perk was active");

		if(pPerkInstance && pPerkInstance->GetTier() >= CBasePerk::eTierThree)
		{
			return CPerkManager::GetInstance()->GetVars()->perk_EnhancedVisor_NanoVisionEnergyCostScale;
		}
	}

	return 1.0f;
}

//----------------------------------------------
void CNanoSuit::UpdateMPNanoSuitMaterial()
{
	CNanoGlassGameEffect* pNanoGlassGameEffect = g_pGame->GetNanoGlassGameEffect();
	if(pNanoGlassGameEffect)
	{
		CActor* pActor = (CActor*)gEnv->pGame->GetIGameFramework()->GetClientActor();
		EntityId entityId = GetOwner().GetEntityId();
		bool isFriendlyToLocalClient = (pActor && pActor->IsFriendlyEntity(entityId)) ? true : false;

		CGameRules* pGameRules = g_pGame->GetGameRules();
		if(pGameRules)
		{
			int teamIndex = pGameRules->GetTeam(entityId);
			pNanoGlassGameEffect->UpdateMPNanoSuitMaterials(GetOwner().GetEntity(), teamIndex, isFriendlyToLocalClient);
		}
	}

	// If the client changes model, then all other player need to update
	if(GetOwner().IsClient())
	{
		CActorManager* pActorManager = CActorManager::GetActorManager();
		if(pActorManager)
		{
			pActorManager->PrepareForIteration();
			const int numActors	= pActorManager->GetNumActors();

			for(int i=0; i<numActors; i++)
			{
				SActorData actorData;
				pActorManager->GetNthActorData(i,actorData);

				CPlayer* pPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(actorData.entityId));
				if(pPlayer)
				{
					pPlayer->SetMPNanoSuitMaterialDirty();
				}
			}
		}
	}
}

#ifdef SERVER_CHECKS
void CNanoSuit::ShotFiredInCloak(const float shotTime)
{
	if (!m_AntiCheat_DoTestForPlayerDecloaked)
	{
		m_AntiCheat_DoTestForPlayerDecloaked = true;
		m_AntiCheat_TimeFirstShotInCloakWasFired = shotTime;
	}
}

void CNanoSuit::UpdateServerChecks()
{
	if (m_AntiCheat_DoTestForPlayerDecloaked)
	{
		if (!m_suitOwner.IsCloaked())
		{
			m_AntiCheat_DoTestForPlayerDecloaked = false;
			m_AntiCheat_TimeFirstShotInCloakWasFired = 0.0f;
		}
		else
		{
			const float deltaTime = gEnv->pTimer->GetAsyncCurTime() - m_AntiCheat_TimeFirstShotInCloakWasFired;
			float disableTimer = m_suitGameParams.GetEnergy().GetDefaultDisableTime();
			if (disableTimer < 0.5f)
			{
				disableTimer = 5.0f;
			}

			if (deltaTime > disableTimer)
			{
				const float hasArmorTransfer = m_suitOwner.IsPerkActive(ePerk_ArmorTransfer) ? 1.0f : 0.0f;

				g_pGame->GetAntiCheatManager()->FlagActivity(eCT_FiringFromCloak, m_suitOwner.GetChannelId(), hasArmorTransfer);

				m_AntiCheat_DoTestForPlayerDecloaked = false;
				m_AntiCheat_TimeFirstShotInCloakWasFired = 0.0f;
			}
		}
	}
}
#endif

//----------------------------------------------
void CNanoSuit::UpdateDead( const float frameTime )
{
	UpdateSuitModeTimers(frameTime);
}

//----------------------------------------------
void CNanoSuit::Update(const SSuitUpdateContext& suitUpdateCtx)
{

#if DEBUG_NANOSUIT
	WatchSuitAllEnergyLevels( m_suitOwner );
#endif

#ifdef SERVER_CHECKS
	UpdateServerChecks();
#endif

	UpdateCloakHighlight(suitUpdateCtx);
	UpdateSuitModeTimers(suitUpdateCtx.frameTime);

	const SPlayerStats* pStats = static_cast<const SPlayerStats*>(m_suitOwner.GetActorStats());
	CRY_ASSERT_MESSAGE(pStats, "Nano suit owner does not have stats!");

	const float prevEnergy = m_suitGameParams.GetEnergy().Get();

	UpdateCommon(suitUpdateCtx.frameTime, *pStats);

	const bool suitOwnerIsClient = m_suitOwner.IsClient();
	const bool isSprinting = m_suitOwner.IsSprinting();
	const float rechargeRateScale = CalculateRechargeRateScale();

	const bool isIronSightStable = suitUpdateCtx.pCurrentWeapon ? suitUpdateCtx.pCurrentWeapon->IsZoomStable() : false;
	const float holdBreathConsumptionScale = isIronSightStable ? CalculateHoldBreathConsumptionScale() : 1.0f;
	
	const float nanovisionCostScale = CalculateNanosuitVisionConsumptionScale();
	
	const bool previouslyRecharging = m_suitGameParams.GetEnergy().IsRecharging();


	const bool inAir = m_suitOwner.GetActorStats()->inAir > 0.5f;
	const bool bSliding = m_suitOwner.IsSliding();
	
	const float energyConsumptionToBeNetworked = m_suitGameParams.GetEnergy().GetImmediateConsumptionToBeNetworkSynced();

#if DEBUG_NANOSUIT
	const float  was = m_suitGameParams.GetEnergy().Get();
#endif

	float previousEnergy[eNEB_NumEnergyBars];

	bool visorConsumesEnergy =
		(m_visorLayer.GetActiveVisionMode() != CSuitVisorLayer::eVisionMode_None) &&
		(m_visorLayer.GetEnergyMode() != CSuitVisorLayer::EEnergyMode_Free);
	SNanoSuitEnergy::SUpdateContext updateContext(
			suitUpdateCtx.frameTime,
			m_suitOwner.GetActorPhysics().velocity.len(),
			rechargeRateScale,
			nanovisionCostScale,
			holdBreathConsumptionScale,
			m_suitGameParams.GetState(),
			m_suitGameParams.GetMode(),
			isSprinting,
			bSliding,
			isIronSightStable,
			inAir,
			visorConsumesEnergy);

	for (int i = 0; i < eNEB_NumEnergyBars; ++ i)
	{
		SNanoSuitEnergy &energyBar = m_suitGameParams.GetSpecificEnergy((ENanoSuitEnergyBar) i);
		bool bPreviouslyRecharging = energyBar.IsRecharging();
		previousEnergy[i] = energyBar.Get();
		energyBar.Update(updateContext);
		if (gEnv->bServer && !bPreviouslyRecharging && energyBar.IsRecharging())
		{
			NetworkAspectType aspects = CPlayer::ASPECT_NANO_SUIT_ENERGY;
			if (m_suitGameParams.IsSuitFlagSet(eNanoSuitFlag_ArmourBroken))
			{
				ClearSuitFlag(eNanoSuitFlag_ArmourBroken);
				aspects |= CPlayer::ASPECT_NANO_SUIT_SETTING;
			}
			CHANGED_NETWORK_STATE_REF(GetOwner(), aspects);
		}
	}

#if DEBUG_NANOSUIT
	const float  now = m_suitGameParams.GetEnergy().Get();
	if (now != was)
	{
		LOG_SUIT_ENERGY_ASPECTS("^^ \"%s\"s energy changed by %f to %f (consumption to network = %f)", m_suitOwner.GetEntity()->GetName(), (now - was), now, energyConsumptionToBeNetworked);
	}
#endif
	
	if(!previouslyRecharging && m_suitGameParams.GetEnergy().IsRecharging())
	{
		if(suitOwnerIsClient && m_suitOwner.IsPerkActive(ePerk_Regen))
		{
			CBasePerk * pPerkInstance = m_suitOwner.GetPerkInstance(ePerk_Regen);

			if(pPerkInstance->IsTier(CBasePerk::eTierTwo))
			{
				const char* audioSignal = gEnv->bMultiplayer ? "Perk_Regen_Suit_MP" : "Perk_Regen_Suit";
				CAudioSignalPlayer::JustPlay( audioSignal, m_suitOwner.GetEntityId() );
			}
		}
	}

	const float currentEnergy = m_suitGameParams.GetEnergy().Get();
	
	if (prevEnergy < currentEnergy && currentEnergy==m_suitGameParams.GetEnergy().GetMaxEnergy())
	{
		ProcessSuitActionByName( "Suit_EnergyFullyRestored");
	}

	const float energyThreshold = m_suitGameParams.GetEnergy().GetMinEnergyRecharge();
	if (prevEnergy > energyThreshold && currentEnergy <= energyThreshold)
	{
		ActivateSuitStateByName("LowEnergy", true);
	}
	else if (prevEnergy <= energyThreshold && currentEnergy > energyThreshold)
	{
		ActivateSuitStateByName("LowEnergy", false);
	}

	if (m_suitGameParams.IsStateDisabled() == false)
	{
		if ((m_suitType == eNanoSuitType_Hunter || g_pGameCVars->g_infiniteCloak == 1) && suitOwnerIsClient)
		{
			if (m_suitGameParams.GetMode() != eNanoSuitMode_Stealth)
			{
				CNanoModeStealth* pNanoModeStealth = static_cast<CNanoModeStealth*>(m_nanoModes[eNanoSuitMode_Stealth]);
				if (!pNanoModeStealth->IsInterferenceActive())
				{
					ActivateMode(eNanoSuitMode_Stealth);
				}
			}
		}

		if (suitOwnerIsClient)
		{
			ENanoSuitMode currentMode = m_suitGameParams.GetMode();
			if ((currentMode == eNanoSuitMode_Armor) && m_suitGameParams.IsSuitFlagSet(eNanoSuitFlag_AutoArmour))
			{
				float currentTime = gEnv->pTimer->GetFrameStartTime().GetSeconds();
				if ((m_timeLastHit + CPerkManager::GetInstance()->GetVars()->perk_autoArmour_disableTime) < currentTime)
				{
					ActivateMode(eNanoSuitMode_Default);
				}
			}
		}

		m_pNanoMode->Update(suitUpdateCtx.frameTime);

		if (CGameRules *pGameRules = g_pGame->GetGameRules())
		{
			if(m_suitOwner.IsPerkActive(ePerk_TeamSuitBoost))
			{
				if(m_suitOwner.GetPerkData<bool>(EPD_SuitBoostActive))
				{
					m_suitGameParams.GetEnergy().ScaleEnergyUse(CPerkManager::GetInstance()->GetVars()->perk_teamSuitBoost_scaleEnergyUse);
				}
			}

			EntityId ownerId = m_suitOwner.GetEntityId();
			int teamId = pGameRules->GetTeam(ownerId);
			const CTeamPerks *pTeamPerks = pGameRules->GetTeamPerks(teamId);
			ENanoSuitMode currentMode = m_suitGameParams.GetMode();
			switch(currentMode)
			{
				case eNanoSuitMode_Default:
					if (pTeamPerks && pTeamPerks->IsTeamPerkActive(eTeamPerk_PowerReductionDefault))
					{
						m_suitGameParams.GetEnergy().ScaleEnergyUse(CPerkManager::GetInstance()->GetVars()->perk_teamPowerReductionDefault_scaleEnergyUse);
					}
					break;
				case eNanoSuitMode_Stealth:
					if (pTeamPerks && pTeamPerks->IsTeamPerkActive(eTeamPerk_PowerReductionStealth))
					{
						m_suitGameParams.GetEnergy().ScaleEnergyUse(CPerkManager::GetInstance()->GetVars()->perk_teamPowerReductionStealth_scaleEnergyUse);
					}
					break;
				case eNanoSuitMode_Armor:
					if (pTeamPerks && pTeamPerks->IsTeamPerkActive(eTeamPerk_PowerReductionArmour))
					{
						m_suitGameParams.GetEnergy().ScaleEnergyUse(CPerkManager::GetInstance()->GetVars()->perk_teamPowerReductionArmour_scaleEnergyUse);
					}
					break;
			}
		}

		if (suitOwnerIsClient && (m_suitGameParams.IsSuitFlagSet(eNanoSuitFlag_VisorOn) == false))
		{
			float energy = m_suitGameParams.GetEnergy().Get() * (1.0f/m_suitGameParams.GetEnergy().GetMaxEnergy());
			bool recharging = m_suitGameParams.GetEnergy().IsRecharging();
			bool consuming = (m_suitGameParams.GetMode() != eNanoSuitMode_Default) && (m_suitGameParams.GetEnergy().GetMaxConsumptionRate() > 0.f) && m_suitGameParams.IsStateNormal();
			CAudioSignalPlayer* energyBarAudioSignal = m_nanoSuitParams.GetEnergyBarAudioSignal();

			if ((consuming || recharging) && !energyBarAudioSignal->IsPlaying())
			{
				CAudioSignalPlayer::SPlaybackParams playbackParams;
				playbackParams.AddRtpc("mp_suit_energy", energy);
				energyBarAudioSignal->Play(m_suitOwner.GetEntityId(), playbackParams);
			}
			else if ((!consuming && !recharging) && energyBarAudioSignal->IsPlaying())
			{
				energyBarAudioSignal->Stop(m_suitOwner.GetEntityId());
			}

			if (consuming || recharging)
			{
				const EntityId ownerId = m_suitOwner.GetEntityId();
				energyBarAudioSignal->SetRtpc(ownerId, CAudioSignalPlayer::SRtpcParam::Create("mp_suit_energy", energy));
				if(gEnv->bMultiplayer)
				{
					energyBarAudioSignal->SetRtpc(ownerId, CAudioSignalPlayer::SRtpcParam::Create("mp_team", (float) g_pGame->GetGameRules()->GetTeam(ownerId)));
				}
			}
		}
	}

	if (gEnv->bMultiplayer && (energyConsumptionToBeNetworked > FLT_EPSILON))
	{
		CRY_ASSERT_MESSAGE(gEnv->bServer, "Network-syncing of suit energy consumption is not (yet?) implemented for client-to-server. It's currently only for server-to-clients (ie. server-side consumption). Any client-side energy consumption should be made to \"automatically\" happen on all clients instead.");

		LOG_SUIT_ENERGY_ASPECTS("!! changing network state of ASPECT_NANO_SUIT_ENERGY for \"%s\"", m_suitOwner.GetEntity()->GetName());
		CHANGED_NETWORK_STATE_REF(m_suitOwner, CPlayer::ASPECT_NANO_SUIT_ENERGY);
	}

	PostStateUpdate(prevEnergy);

	for (int i = 0; i < eNEB_NumEnergyBars; ++ i)
	{
		const float currentBarEnergy = m_suitGameParams.GetSpecificEnergy((ENanoSuitEnergyBar) i).Get();
		if(previousEnergy[i] != currentBarEnergy)
		{
			OnEnergyChanged(currentBarEnergy, (ENanoSuitEnergyBar)i);
			const float energyUsed = previousEnergy[i]-currentBarEnergy;
			if (gEnv->bMultiplayer)
			{
				if (suitOwnerIsClient && (energyUsed > 0.0f))
				{
					CPersistantStats::GetInstance()->IncrementClientStats(EFPS_EnergyUsed, energyUsed);
				}
			}
			else
			{
				if ((energyUsed < 0.0f) && m_suitOwner.IsPerkActive(ePerk_EnergyUpgrade))
				{
					CPersistantStats::GetInstance()->IncrementClientStats( EFPS_EnergyRegeneratedWithEnergyUpgrade, -energyUsed );
				}
			}
		}
	}

	if ((m_suitType == eNanoSuitType_Hunter || g_pGameCVars->g_infiniteCloak == 1)  && !suitOwnerIsClient)
	{
		if (m_suitGameParams.GetMode() != eNanoSuitMode_Stealth)
		{
			SHUDEvent eventTempAddToRadar(eHUDEvent_TemporarilyTrackEntity);
			eventTempAddToRadar.AddData( static_cast<int>(m_suitOwner.GetEntityId()) );
			eventTempAddToRadar.AddData( 0.2f );			// Time
			eventTempAddToRadar.AddData( true );			// Only show on radar
			eventTempAddToRadar.AddData( false );			// Do not force to be no updating pos
			CHUDEventDispatcher::CallEvent(eventTempAddToRadar);
		}
	}

#ifdef DEBUG_NANOSUIT
	if(g_pGameCVars->pl_debug_suit != 0)
	{
		DebugDraw(suitUpdateCtx.frameTime);
	}
#endif

}

//////////////////////////////////////////////////////////////////////////
void CNanoSuit::UpdateSuitModeTimers(float frameTime)
{
	// Update mode timer
	const float newSuitTime = m_suitModeTimer + frameTime;
	
	m_suitModeTimer = newSuitTime;

	if(m_suitGameParams.GetMode() != eNanoSuitMode_Stealth || m_suitGameParams.IsSuitFlagSet(eNanoSuitFlag_ForceDecloak))
	{
		m_postStealthTimer = min(m_postStealthTimer + frameTime, 10000.f); //keep this a sensible number
	}

	if (!m_notifiedAfterModeActivation && (newSuitTime >= DELAYTIMEEVENT_SUITVOICE) && (m_suitGameParams.IsStateDisabled() == false))
	{
		SNanoSuitEvent suitEvent; 
		suitEvent.event = eNanoSuitEvent_ONAFTER_MODE_ACTIVATION;
		m_pNanoMode->ProcessEvent( suitEvent );
		m_notifiedAfterModeActivation = true;
	}

	if(m_suitLayerOverrideTimer > 0.f)
	{
		float overrideTimer = m_suitLayerOverrideTimer - frameTime;

		if(overrideTimer <= 0.f)
		{
			m_suitLayerOverride = ZERO;
			m_suitLayerOverrideTimer = 0.f;

			if(!m_modeTransitioning)
			{
				const CNanoSuitParams::SSuitLayerEffects& layerFxParams = m_nanoSuitParams.GetLayerEffectParams();
				SetLayerEffectParameters(GetLayerEffectColour(layerFxParams), 0.0f);

				CHANGED_NETWORK_STATE_REF(m_suitOwner, CPlayer::ASPECT_NANO_SUIT_LAYER);
			}
		}
		else
		{
			m_suitLayerOverrideTimer = overrideTimer;
		}
	}

	if(gEnv->bMultiplayer && m_suitGameParams.IsSuitFlagSet(eNanoSuitFlag_DisableSprint))
	{
		m_disableSprintTimer -= frameTime;
		if(m_disableSprintTimer < 0.0f)
		{
			ClearSuitFlag(eNanoSuitFlag_DisableSprint);
		}
	}
	
	//If we are in a decloaking state, update the timers and check for decloaking to finish
	assert(! (m_suitGameParams.IsSuitFlagSet(eNanoSuitFlag_Decloaking) && m_suitGameParams.IsSuitFlagSet(eNanoSuitFlag_Cloaking)) );

	if(m_suitGameParams.IsSuitFlagSet(eNanoSuitFlag_Decloaking))
	{
		assert(m_decloakingTimer >= 0.0f);

		m_decloakingTimer -= frameTime;
		if(m_decloakingTimer < 0.0f)
		{
			IAIObject *pOwnerAI = GetOwner().GetEntity()->GetAI();
			IAIActor* pAIActor = pOwnerAI ? CastToIAIActorSafe(pOwnerAI) : NULL;

			if(pAIActor)
			{
				AgentParameters ap = pAIActor->GetParameters();
				ap.m_fCloakScaleTarget = 0.0f;
				pAIActor->SetParameters(ap);
			}

			if(pOwnerAI)
			{
				pOwnerAI->Event(AIEVENT_PLAYER_STUNT_UNCLOAK, 0);
			}

			ClearSuitFlag(eNanoSuitFlag_Decloaking);
		}
	}

	UpdateModeTransition();
}

//-------------------------------------------
void CNanoSuit::UpdateCommon(float frameTime, const SPlayerStats& playerStats)
{
	CNanoSuitParams::TNanoSuitSpecialStates::iterator it = m_specialSuitStates.begin();
	CNanoSuitParams::TNanoSuitSpecialStates::iterator end = m_specialSuitStates.end();

	for ( ; it != end; ++it)
	{
		if(!it->second.bRunning)
			continue;

		CNanoSuitParams::SNanoSuitSpecialState& state = it->second;

		//Update timers 
		// fExternaTimer < 0.0f --> Do not update the internal timer
		// fExternalTimer == 0.0f --> Use normal timer if applies
		// fExternalTimer > 0.0f --> Use external timer instead of internal
		if(state.fExternalTimer > 0.0f)
		{
			state.fRunningTime += frameTime;
			if(state.fRunningTime >= state.fExternalTimer)
			{
				ActivateSuitState(it->first, false);
			}
		}
		else if(state.fTime > 0.0f && state.fExternalTimer == 0.0f)
		{
			state.fRunningTime += frameTime;
			if(state.fRunningTime >= state.fTime)
			{
				ActivateSuitState(it->first, false);
			}
		}
	}

	// Layer's update
	m_powerLayer.Update(frameTime, playerStats);

	m_visorLayer.Update(frameTime);
}

//--------------------------------------------
void CNanoSuit::PostStateUpdate(float prevEnergy)
{
	const float maxEnergy = m_suitGameParams.GetEnergy().GetMaxEnergy();
	const float currentEnergy = m_suitGameParams.GetEnergy().Get();
	
	if (m_suitGameParams.IsStateNormal())
	{
		if (currentEnergy <= 0.0f)
		{
			if (gEnv->bServer || m_suitOwner.IsClient())
			{
				const ENanoSuitMode currentMode = GetGameParams().GetMode();

				switch (currentMode)
				{
				case eNanoSuitMode_Default:
					if (!gEnv->bMultiplayer)
					{
						SwitchToSuitState(eNanoSuitState_Disabled);
					}
					break;
				case eNanoSuitMode_Armor:
					// Armour mode broken
					if (gEnv->bServer)
					{
						BATTLECHATTER(BC_Drained, m_suitOwner.GetEntityId());
						SetSuitFlag(eNanoSuitFlag_EnteredDefaultStateDueToNoEnergy);				
					}
					OnArmourModeBroken();
					break;
				case eNanoSuitMode_Stealth:
					if (gEnv->bServer)
					{
						BATTLECHATTER(BC_Drained, m_suitOwner.GetEntityId());
						SetSuitFlag(eNanoSuitFlag_EnteredDefaultStateDueToNoEnergy);				
					}
					ActivateMode(eNanoSuitMode_Default, true);
					break;
				}
			}
		}
	}
	if (m_suitGameParams.IsStateDisabled())
	{
		if (m_suitGameParams.GetEnergy().IsReadyToBeUsed())
		{
			SwitchToSuitState(eNanoSuitState_Normal);
		}
	}
}

//----------------------------------------------------
void CNanoSuit::StartModeTransition()
{
	m_modeTransitioning = true;
}

//----------------------------------------------------
void CNanoSuit::EndModeTransition()
{
	SetLayerEffectParameters(GetLayerEffectColour(m_nanoSuitParams.GetLayerEffectParams()), 0.0f);

	m_modeTransitioning = false;
}

//-------------------------------------------------
void CNanoSuit::UpdateModeTransition()
{
	if (m_modeTransitioning == false)
		return;

	if (m_suitModeTimer < DELAYTIMEEVENT_AFTERACTIVATION)
	{
		const float transitionMult = cos_tpl((m_suitModeTimer/DELAYTIMEEVENT_AFTERACTIVATION) * ((float)g_PI * 0.5f));
		SetLayerEffectParameters(GetLayerEffectColour(m_nanoSuitParams.GetLayerEffectParams()), transitionMult);
	}
	else
	{
		EndModeTransition();
	}
}

Vec3 CNanoSuit::GetLayerEffectColour(const CNanoSuitParams::SSuitLayerEffects& layerFxParams)
{
	return m_suitLayerOverrideTimer > 0.f ? m_suitLayerOverride : layerFxParams.GetLayerConfig(m_suitGameParams.GetMode());
}

//-------------------------------------------------
void CNanoSuit::SetLayerEffectParameters(const Vec3& layerConfig, float transitionWeight)
{
	if (IEntityRenderProxy* pOwnerRenderProxy = static_cast<IEntityRenderProxy*>(m_suitOwner.GetEntity()->GetProxy(ENTITY_PROXY_RENDER)))
	{
		Vec4  layerParams = Vec4( layerConfig, transitionWeight);

		// Channel X is now controlled by the maximum suit perk
		uint32 currentEffectLayerParams = pOwnerRenderProxy->GetEffectLayerParams();
		float scale = (1.0f / 255.0f);
		layerParams.x = float((currentEffectLayerParams&0xff000000)>>24) * scale;

		// Channel Z now represents a hit-pulse when the player takes damage
		layerParams.z = float((currentEffectLayerParams&0x0000ff00)>>8) * scale;

		pOwnerRenderProxy->SetEffectLayerParams(layerParams);
	}
}


//-------------------------------------------------
void CNanoSuit::ProcessEvent(const SNanoSuitEvent& event)
{
	switch(event.event)
	{
		case eNanoSuitEvent_ENERGY_LEECH:
			{
				float maxArmorEnergy = m_suitGameParams.GetSpecificEnergy(eNEB_Default).GetMaxEnergy();
				AddEnergy(event.fParam * maxArmorEnergy, eNEB_Default);
				CHANGED_NETWORK_STATE_REF(GetOwner(), CPlayer::ASPECT_NANO_SUIT_ENERGY);
				ProcessSuitActionByName("Suit_EnergyLeech");
				SHUDEventWrapper::ActivateOverlay(eEOT_EnergyLeech);
			}
			break;

		case eNanoSuitEvent_ACTION:
			{
				ProcessSuitActionByName(event.sParam, true);
			}
			break;

		case eNanoSuitEvent_SUIT_CLIENTSTARTUP:
			{
				if(g_pGameCVars->cl_suitModeSpecificScreenFX)
					ProcessSuitActionByName("Suit_StartUp", true);
			}
			break;

		case eNanoSuitEvent_DISABLE_SUIT:
			{
				SwitchToSuitState(eNanoSuitState_Disabled);
				
				float time = event.fParam;
				bool isPermanent = (time<0.f);
				bool isDefaultTime = (time==0.f);
				m_suitGameParams.GetSpecificEnergy(eNEB_Default).OnDisabled( isPermanent, isDefaultTime, time );
				m_suitGameParams.GetSpecificEnergy(eNEB_Stealth).OnDisabled( isPermanent, isDefaultTime, time );
			}
			break;

		case eNanoSuitEvent_REBOOT_SUIT:
			{
				if(m_suitGameParams.GetState() != eNanoSuitState_Disabled)
					return;

				m_suitGameParams.GetSpecificEnergy(eNEB_Default).OnRebooted();
				m_suitGameParams.GetSpecificEnergy(eNEB_Stealth).OnRebooted();

			}
			break;

		case eNanoSuitEvent_POWER_GRAB:
			{
					ProcessSuitActionByName( "PowerGrab" );
			}
			break;

		case eNanoSuitEvent_POWER_THROW:
			{
				ProcessSuitActionByName( "PowerThrow" );
				SHUDEvent suitEvent(eHUDEvent_OnSuitPowerSpecial);
				suitEvent.AddData(0.5f);
				CHUDEventDispatcher::CallEvent(suitEvent);
			}
			break;

		case eNanoSuitEvent_SLIDE_ACTIVE:
			{
				const float SOUND_PARAM_ACTION_SLIDE = 7.0f;
				ActivateSuitStateByName("Player_Sliding", event.bParam, 0.0f, true, SOUND_PARAM_ACTION_SLIDE);
				if(event.bParam && m_suitOwner.IsClient())
				{
					if(g_pGame->GetScreenEffects())
						g_pGame->GetScreenEffects()->ProcessSlidingFX();
				}
			}
			break;

		case eNanoSuitEvent_ENEMY_RAMMING_RUN:
			{
				ProcessSuitActionByName("Enemy_Ramming_Run", true);
			}
			break;
		case eNanoSuitEvent_ENEMY_RAMMING_JUMP:
			{
				ProcessSuitActionByName("Enemy_Ramming_Jump", true);
			}
			break;
		case eNanoSuitEvent_ENEMY_RAMMING_SLIDE:
			{
				ProcessSuitActionByName("Enemy_Ramming_Slide", true);
			}
			break;

		case eNanoSuitEvent_EMP_DISCHARGE:
			{
				const char* suitAction = "Suit_EMP";
				if(m_suitOwner.IsPerkActive( ePerk_EnergyUpgrade ))
				{
					CBasePerk* pPerkInstance = m_suitOwner.GetPerkInstance( ePerk_EnergyUpgrade );
					suitAction = ((gEnv->bMultiplayer == false) && pPerkInstance->IsTier(CBasePerk::eTierSPMaximum)) ? "Suit_EnergyUpgradeMax_EMP" : "Suit_EnergyUpgrade_EMP";
				}
				ProcessSuitActionByName( suitAction );
				
				SHUDEvent hudEvent(eHUDEvent_OnHitEMP);
				CHUDEventDispatcher::CallEvent(hudEvent);
			}
			break;
		case eNanoSuitEvent_SCANNED:
			{
				SHUDEvent hudEvent(eHUDEvent_OnScannedExternally);
				CHUDEventDispatcher::CallEvent(hudEvent);
			}
			break;
		case eNanoSuitEvent_HIT:
			{
				if(gEnv->bMultiplayer)
				{
					static int fallHitType = g_pGame->GetGameRules()->GetHitTypeId("fall");

					const float minDamageToDisableSprint = fallHitType != event.nParam ? g_pGameCVars->g_nanoSuitDisableSprintDamageTaken : g_pGameCVars->g_nanoSuitDisableSprintFallDamageTaken;
					if(event.fParam > minDamageToDisableSprint && minDamageToDisableSprint != 0.0f)
					{
						SetSuitFlag(eNanoSuitFlag_DisableSprint);
						m_disableSprintTimer = (GetNanosuitType() == eNanoSuitType_Hunter ? g_pGameCVars->g_hunterNanoSuitDisableSprintTime : g_pGameCVars->g_nanoSuitDisableSprintTime);
					}
				}

				if (GetGameParams().GetMode() == eNanoSuitMode_Armor)
				{
					ProcessSuitActionByName("Suit_Hit_Armor", true);
				}
				else
				{
					ProcessSuitActionByName("Suit_Hit", true);
				}
				m_timeLastHit = gEnv->pTimer->GetFrameStartTime().GetSeconds();
			}
			break;

		case eNanoSuitEvent_CLOAK_INTERFERENCE:
			if((m_suitGameParams.m_mode == eNanoSuitMode_Stealth) || (event.bParam == false))
			{
				CNanoModeStealth* pNanoModeStealth = static_cast<CNanoModeStealth*>(m_nanoModes[eNanoSuitMode_Stealth]);
				pNanoModeStealth->SetInterference(event.bParam);
				if( event.nParam & eNanoSuitParamFlags_RESTORE_CLOAK )
				{
					pNanoModeStealth->SetRestoreStealthAfterInterference(true);
					pNanoModeStealth->SetOverrideElectricalTimer( event.fParam );
				}
			}
			break;
	
		case eNanoSuitEvent_KVOLT_CHARGE:
			{
				if(m_suitGameParams.m_state == eNanoSuitState_Disabled)
				{
					CNanoSuitParams::TNanoSuitSpecialStates::iterator it = m_specialSuitStates.find(CONST_TEMPITEM_STRING("Suit_KVolt"));
					if(it != m_specialSuitStates.end())
					{
						CNanoSuitParams::SNanoSuitSpecialState* state = &it->second;
						state->fRunningTime = state->fExternalTimer - event.fParam; //Reset remaining time
					}		
				}
				else
				{
					StopRunningSpecialStates();
					ActivateSuitStateByName("Suit_KVolt", true, event.fParam);
				}
			}
			break;


		case eNanoSuitEvent_ENERGY_DRAIN:
			if(!UseSpecificEnergyBars())
			{
				m_suitGameParams.GetEnergy().AddImmediateConsumption(event.fParam);
			}
			else //Handle MPs multiple energy bars
			{
				if(event.nParam >= -1 && event.nParam < eNEB_NumEnergyBars)
				{
					if(event.nParam == -1) //All  energy bars
					{
						for(int i = 0; i < eNEB_NumEnergyBars; ++i)
						{
							m_suitGameParams.GetSpecificEnergy((ENanoSuitEnergyBar)i).AddImmediateConsumption(event.fParam);
						}
					}
					else
					{
						m_suitGameParams.GetSpecificEnergy((ENanoSuitEnergyBar)event.nParam).AddImmediateConsumption(event.fParam);
					}
				}
			}

			StopRunningSpecialStates();
			ActivateSuitStateByName("Suit_EnergyDrain", true, 0.5f);
			break;

		case eNanoSuitEvent_OVERRIDELAYERPARAMS:
			{
				if(event.fParam > 0.f)
				{
					m_suitLayerOverride = event.vParam;
					m_suitLayerOverrideTimer = event.fParam;

					if(!m_modeTransitioning)
					{
						const CNanoSuitParams::SSuitLayerEffects& layerFxParams = m_nanoSuitParams.GetLayerEffectParams();
						SetLayerEffectParameters(GetLayerEffectColour(layerFxParams), 0.0f);
						CHANGED_NETWORK_STATE_REF(m_suitOwner, CPlayer::ASPECT_NANO_SUIT_LAYER);
					}
				}
			}

    case eNanoSuitEvent_DEATH:
			if (!gEnv->bMultiplayer)
			{
				ProcessSuitAction("Suit_Death");
				m_suitDeathEffectTriggered = true;
			}
      break;

		case eNanoSuitEvent_SHOT:
			{
				if (ShouldChangeToArmourWhenShooting())
				{
					ActivateMode(eNanoSuitMode_Armor);
				}
			}
			break;

		case eNanoSuitEvent_MELEE_HIT:
			{
				ProcessSuitActionByName("Melee_Hit");
			}
			break;

		case eNanoSuitEvent_ADD_ENERGY:
			AddEnergy(event.fParam);
			break;
		case eNanoSuitEvent_ARMOR_DRAINED:
			if( GetGameParams().GetMode() == eNanoSuitMode_Armor )
			{
				OnArmourModeBroken();
			}
			break;
		case eNanoSuitEvent_EMP_BLAST:
			{
				const bool empBlastActivated = event.bParam;

				m_empBlastTriggered = empBlastActivated;

				if(gEnv->bServer || GetOwner().IsClient()) //Server disables all Nanosuits, clients only disable their own
				{
					if(empBlastActivated)
					{
						SwitchToSuitState(eNanoSuitState_Disabled);
						m_suitGameParams.GetSpecificEnergy(eNEB_Default).OnDisabled( true, false, -1.f );
						m_suitGameParams.GetSpecificEnergy(eNEB_Stealth).OnDisabled( true, false, -1.f );
					}
					else if(m_suitGameParams.GetState() == eNanoSuitState_Disabled)
					{
						m_suitGameParams.GetSpecificEnergy(eNEB_Default).OnRebooted();
						m_suitGameParams.GetSpecificEnergy(eNEB_Stealth).OnRebooted();
					}
				}

				//Everyone plays the suit actions
				if(empBlastActivated)
				{
					ProcessSuitActionByName("Perk_EMPBlast_SuitDeactivated");
				}
				else
				{
					CancelSuitActionSoundsByName("Perk_EMPBlast_SuitDeactivated");
					ProcessSuitActionByName("Perk_EMPBlast_SuitRecovered");
				}
			}
			break;

		case eNanoSuitEvent_SUPERCHARGE:
			{
				const bool activate = event.bParam;
				const bool isPerkActive = m_suitOwner.IsPerkActive(ePerk_TeamSuitBoost);
				if(activate != isPerkActive)
				{
					m_suitOwner.SetPerkActive( ePerk_TeamSuitBoost, activate );
					if (activate)
					{
						float activationTime = (event.fParam > 0.0f) ? event.fParam : FLT_MAX;
						m_suitOwner.SendPerkEvent( EPE_SuitSupercharge, &activationTime );
					}
				}
			}
			break;

		default:
			break;
	}

	m_powerLayer.ProcessEvent(event);

	m_pNanoMode->ProcessEvent(event);
}

//-----------------------------------------------
bool CNanoSuit::ShouldApplyStealthPenalty() const
{
	if (m_suitGameParams.GetMode() == eNanoSuitMode_Stealth)
	{
		return true;
	}

	float penaltyTimeout = m_suitGameParams.GetProps().stealthPenaltyTimeout;

	if(penaltyTimeout > 0.f)
	{
		penaltyTimeout /= max(m_suitOwner.GetPerkData<float>(EPD_GetCloakBlendSpeedScale), FLT_EPSILON);

		return m_postStealthTimer < penaltyTimeout;
	}

	return false;
}
//-----------------------------------------------
void CNanoSuit::ProcessSuitActionByName(const char* actionName, bool playSound /* = true */, float energyMultiplier /*=1.0f*/)
{
	const CryHashStringId actionId = CryHashStringId::GetIdForName(actionName);
	ProcessSuitAction(actionId, playSound, energyMultiplier);
}

//-----------------------------------------------
void CNanoSuit::ProcessSuitAction(const CryHashStringId& actionId, bool playSound /* = true */, float energyMultiplier /*=1.0f*/)
{
	if(IsReseting())
		return;

	if(g_pGameCVars->g_infiniteCloak == 1 && actionId == m_shotCloakedActionId)
	{
		return;
	}

	CNanoSuitParams::TNanoSuitActions::iterator actionIt = m_nanoSuitParams.GetSuitActions().find(actionId);

#ifdef DEBUG_NANOSUIT
	if (g_pGameCVars->g_logSuitActions)
	{
		CryLog ("Frame %d: %s doing '%s' playSound=%s found=%s", gEnv->pRenderer->GetFrameID(), m_suitOwner.GetEntity()->GetName(), actionId.GetDebugName(), playSound ? "TRUE" : "FALSE", (actionIt != m_nanoSuitParams.GetSuitActions().end()) ? "TRUE" : "FALSE");
	}
#endif

	if(actionIt != m_nanoSuitParams.GetSuitActions().end())
	{
		bool suitOwnerIsClient = m_suitOwner.IsClient();

		//Update energy
		const CNanoSuitParams::SActionCost& energyCost = actionIt->second.cost;
		m_suitGameParams.GetEnergy().AddImmediateConsumption(energyCost.energyCost * energyMultiplier);

		//Sound
		CNanoSuitParams::SActionSound& soundData = actionIt->second.soundChoice.GetBestSoundChoice( m_suitOwner );

		if (playSound && !IsMuted(soundData.perkMuteSuitSoundTier))
		{
			int slot = gEnv->bMultiplayer ? (m_suitOwner.IsClient()?0:1) : (m_suitOwner.IsThirdPerson() == false) ? 0 : 1;
			
			const EntityId ownerId = m_suitOwner.GetEntityId();
			if(soundData.setTeamParam)
			{
				CGameRules* pGameRules = g_pGame->GetGameRules();
				CAudioSignalPlayer::SPlaybackParams playbackParams;
				playbackParams.AddRtpc("mp_team", (float) pGameRules->GetTeam(ownerId));
				soundData.audioSignals[slot].Play(ownerId, playbackParams);
			}
			else
			{
				soundData.audioSignals[slot].Play(ownerId);
			}
		}

		//Client only
		if(suitOwnerIsClient)
		{
			//Force feedback
			const CNanoSuitParams::SActionFFeedback& fFeedback = actionIt->second.fFeedback;
			if (fFeedback.fxId != InvalidForceFeedbackFxId)
			{
				IForceFeedbackSystem* pForceFeedback = g_pGame->GetIGameFramework()->GetIForceFeedbackSystem();
				assert(pForceFeedback);
				pForceFeedback->PlayForceFeedbackEffect(fFeedback.fxId, SForceFeedbackRuntimeParams(1.0f, fFeedback.delay));
			}

			const CNanoSuitParams::SActionScreenFX& screenFX = actionIt->second.screenFX;
			if (screenFX.fxId != InvalidEffectId)
			{
					//Screen fx
				IMaterialEffects* pMaterialEffects = g_pGame->GetIGameFramework()->GetIMaterialEffects();
				CRY_ASSERT(pMaterialEffects);

				SMFXRunTimeEffectParams fxParams;
				fxParams.pos = m_suitOwner.GetEntity()->GetWorldPos();
				//fxParams.soundSemantic = eSoundSemantic_Player_Foley;
				pMaterialEffects->ExecuteEffect(screenFX.fxId, fxParams);

				if(screenFX.blendOutTime > 0.0f)
				{
					SMFXCustomParamValue fxCustomParam;
					fxCustomParam.fValue = screenFX.blendOutTime;
					pMaterialEffects->SetCustomParameter(screenFX.fxId, "BlendOutTime", fxCustomParam);
				}
			}
	
			//Camera shaking
			const CNanoSuitParams::SActionCameraShake& camShake = actionIt->second.cameraShake;
			if(camShake.time > 0.0f)
			{
				CScreenEffects* pScreenFX = g_pGame->GetScreenEffects();
				CRY_ASSERT(pScreenFX);

				float attenuation = 1.0f;
				if (camShake.viewAngleAttenuation)
				{
					const Vec3 up(0, 0, 1);
					Vec3 upVector = m_suitOwner.GetViewQuat() * up;
					float viewDot = upVector * up;
					attenuation = viewDot * viewDot;
				}
				float time = camShake.time * attenuation;
				float frequency = camShake.frequency * attenuation;
				Vec3 shift = camShake.shift * attenuation;
				Vec3 rotate = camShake.rotate * attenuation;

				bool changeCamDir = camShake.randomDirection && (cry_rand()%2);
				if (changeCamDir)
				{
					shift.x = -shift.x;
					rotate.y = -rotate.y;
				}

				pScreenFX->CamShake(rotate, shift, frequency, time,	0.0f, CScreenEffects::eCS_GID_Nanosuit);
			}
		}
	}
}

//----------------------------------------------
void CNanoSuit::CancelSuitActionSoundsByName(const char* actionName)
{
	const CryHashStringId actionId = CryHashStringId::GetIdForName(actionName);
	CancelSuitActionSounds(actionId);
}

//----------------------------------------------
void CNanoSuit::CancelSuitActionSounds(const CryHashStringId& actionId)
{
	if(IsReseting())
		return;

	CNanoSuitParams::TNanoSuitActions::iterator actionIt = m_nanoSuitParams.GetSuitActions().find(actionId);

	if(actionIt != m_nanoSuitParams.GetSuitActions().end())
	{
		actionIt->second.soundChoice.StopSoundsForSlot( m_suitOwner.GetEntityId(), !m_suitOwner.IsThirdPerson() );
	}

#ifdef DEBUG_NANOSUIT
	if (g_pGameCVars->g_logSuitActions)
	{
		CryLog ("Frame %d: %s Cancel sounds for '%s'", gEnv->pRenderer->GetFrameID(), m_suitOwner.GetEntity()->GetName(), actionId.GetDebugName());
	}
#endif
}

//----------------------------------------------
void CNanoSuit::ActivateSuitStateByName(const char* stateName, bool activate, float timer /* = 0.0f */, bool playSound /* = true */, float soundActionParam /* = -1.0f */)
{
	const CryHashStringId stateId = CryHashStringId::GetIdForName(stateName);

	ActivateSuitState(stateId, activate, timer, playSound, soundActionParam);
}

//----------------------------------------------
void CNanoSuit::ActivateSuitState(const CryHashStringId& stateId, bool activate, float timer /* = 0.0f */, bool playSound /* = true */, float soundActionParam /*= -1.0f*/)
{
	CNanoSuitParams::TNanoSuitSpecialStates::iterator it = m_specialSuitStates.find(stateId);
	if(it != m_specialSuitStates.end())
	{
		int slot = gEnv->bMultiplayer ? (m_suitOwner.IsClient()?0:1) : m_suitOwner.IsThirdPerson() ? 1 : 0;

		CNanoSuitParams::SNanoSuitSpecialState& state = it->second;
		if(activate)
		{
			//Already running? Skip it...
			if(state.bRunning)
			{
				//Restart only timer
				if(state.bAllowRestart)
					state.fRunningTime = 0.0f;

				return;
			}

			state.bRunning = true;
			state.fExternalTimer = timer;
			ProcessSuitAction(state.onEnterAction, playSound);

			CNanoSuitParams::SActionSound& soundData = state.readability.soundChoice.GetBestSoundChoice( m_suitOwner );
			//Start loop sound
			if(playSound && !IsMuted(soundData.perkMuteSuitSoundTier))
			{
				CAudioSignalPlayer& audioSignal = soundData.audioSignals[slot]; 
				EntityId suitOwnerEntityId = m_suitOwner.GetEntityId();
				audioSignal.Play(suitOwnerEntityId);
				if (soundActionParam >= 0.0f)
				{
					//audioSignal.SetParam(suitOwnerEntityId, "action", soundActionParam);
				}
				if(soundData.setTeamParam)
				{
					audioSignal.SetRtpc(suitOwnerEntityId, CAudioSignalPlayer::SRtpcParam::Create("mp_team", (float) g_pGame->GetGameRules()->GetTeam(suitOwnerEntityId)));
				}
			}

			//Force feedback
			if (m_suitOwner.IsClient() && GetNanosuitType() != eNanoSuitType_Hunter && !g_pGameCVars->g_infiniteCloak)
			{
				const CNanoSuitParams::SActionFFeedback& ffeedBack = state.readability.ffeedBack;
				if (ffeedBack.fxId != InvalidForceFeedbackFxId)
				{
					IForceFeedbackSystem* pForceFeedback = g_pGame->GetIGameFramework()->GetIForceFeedbackSystem();
					assert(pForceFeedback);
					pForceFeedback->PlayForceFeedbackEffect(ffeedBack.fxId, SForceFeedbackRuntimeParams(1.0f, ffeedBack.delay));
				}
			}

		}
		else
		{
			//Not running? Skip it...
			if(!state.bRunning)
				return;

			state.bRunning = false;
			state.fRunningTime = 0.0f;
			state.fExternalTimer = 0.0f;
			ProcessSuitAction(state.onLeaveAction, playSound);

			//Stop looping sounds
			state.readability.soundChoice.StopAllSounds( m_suitOwner.GetEntityId() );

			//Force feedback
			if (m_suitOwner.IsClient() && GetNanosuitType() != eNanoSuitType_Hunter)
			{
				if (state.readability.ffeedBack.fxId != InvalidForceFeedbackFxId)
				{
					IForceFeedbackSystem* pForceFeedback = g_pGame->GetIGameFramework()->GetIForceFeedbackSystem();
					assert(pForceFeedback);
					pForceFeedback->StopForceFeedbackEffect(state.readability.ffeedBack.fxId);
				}
			}
		}
	}
}

//---------------------------------------------
void CNanoSuit::StopRunningSpecialStates()
{
	CNanoSuitParams::TNanoSuitSpecialStates::const_iterator cit = m_specialSuitStates.begin();
	CNanoSuitParams::TNanoSuitSpecialStates::const_iterator cEnd = m_specialSuitStates.end();

	for ( ; cit != cEnd; ++cit)
	{
		if(cit->second.bRunning)
			ActivateSuitState(cit->first, false);
	}
}

//--------------------------------------------
void CNanoSuit::StopSuitDeathEffect()
{
	if (m_suitDeathEffectTriggered && m_suitOwner.IsClient())
	{
		const CryHashStringId actionId = CryHashStringId::GetIdForName("Suit_Death");
		CNanoSuitParams::TNanoSuitActions::iterator actionIt = m_nanoSuitParams.GetSuitActions().find(actionId);

		if (actionIt != m_nanoSuitParams.GetSuitActions().end())
		{
			const CNanoSuitParams::SActionScreenFX& screenFX = actionIt->second.screenFX;
			if (screenFX.fxId != InvalidEffectId)
			{
				IMaterialEffects* pMaterialEffects = g_pGame->GetIGameFramework()->GetIMaterialEffects();
				CRY_ASSERT(pMaterialEffects);
	
				pMaterialEffects->StopEffect(screenFX.fxId);
			}
		}
	}

	m_suitDeathEffectTriggered = false;
}

//--------------------------------------------
void CNanoSuit::SetCloakHighlightStrength(float strength,uint owner)
{
	// Set cloak highlight using owners so multiple effects won't interfere which each other
	if(owner < eCHO_MaxOwners)
	{
		strength = clamp_tpl<float>(strength,0.0f,1.0f);
		const uint8 newOwnerStrength = static_cast<uint8>(strength*255.0f);
		m_cloakHighlightStrength[owner] = newOwnerStrength;

		ApplyCloakHighlight();

		if(owner == eCHO_Explosion)
		{
			const float cloakHighlightExplosionDuration = m_nanoSuitParams.GetCloakExplosionHighlightDuration();
			m_cloakHighlightExplosionDuration = cloakHighlightExplosionDuration;
		}
	}
}

//--------------------------------------------
void CNanoSuit::ResetCloakHighlight()
{
	const uint cloakHighlightOwnerMaxSize = m_cloakHighlightStrength.max_size();
	while(m_cloakHighlightStrength.size() < cloakHighlightOwnerMaxSize)
	{
		m_cloakHighlightStrength.push_back(0);
	}

	for(uint i=0; i<cloakHighlightOwnerMaxSize; i++)
	{
		m_cloakHighlightStrength[i] = 0;
	}

	m_cloakHighlightExplosionDuration = 0.0f;
	ApplyCloakHighlight();
}

//--------------------------------------------
void CNanoSuit::ApplyCloakHighlight()
{
	IEntity* pEntity = m_suitOwner.GetEntity();
	if(pEntity)
	{
		IEntityRenderProxy* pRenderProxy = static_cast<IEntityRenderProxy*>(pEntity->GetProxy(ENTITY_PROXY_RENDER));
		if(pRenderProxy)
		{
			// Calc max cloak highlight
			const uint cloakHighlightOwnerMaxSize = m_cloakHighlightStrength.size();
			uint8 maxCloakHighlightStrength = 0;
			for(uint i=0; i<cloakHighlightOwnerMaxSize; i++)
			{
				maxCloakHighlightStrength = max(m_cloakHighlightStrength[i],maxCloakHighlightStrength);
			}

			// Set cloak highlight on render proxy
			const float uint8ToFloatConversionScale = (1.0f / 255.0f);
			const float newStrength = float(maxCloakHighlightStrength) * uint8ToFloatConversionScale;
			pRenderProxy->SetCloakHighlightStrength(newStrength);
		}
	}
}

//--------------------------------------------
void CNanoSuit::UpdateCloakHighlight(const SSuitUpdateContext& suitUpdateCtx)
{
	// Update explosion highlight falloff
	const float frameTime = suitUpdateCtx.frameTime;
	const uint8 explosionHighlights = m_cloakHighlightStrength[eCHO_Explosion];
	if(explosionHighlights > 0)
	{
		if(m_cloakHighlightExplosionDuration > 0.0f)
		{
			m_cloakHighlightExplosionDuration = max(0.0f,m_cloakHighlightExplosionDuration-frameTime);
		}
		else
		{
			const float explosionHighlightFadeSpeed = m_nanoSuitParams.GetCloakExplosionHighlightFadeSpeed();
			const uint8 minFadeStep = 1;
			const uint8 fadeStep = max(minFadeStep,(uint8)(frameTime*explosionHighlightFadeSpeed*255.0f));
			m_cloakHighlightStrength[eCHO_Explosion] = explosionHighlights - min(fadeStep,explosionHighlights);
			ApplyCloakHighlight();
		}
	}
}

//---------------------------------------------
void CNanoSuit::AddListener(CNanoSuit::INanoSuitListener *pListener)
{
	stl::push_back_unique(m_listeners, pListener);
}

//---------------------------------------------
void CNanoSuit::RemoveListener(CNanoSuit::INanoSuitListener *pListener)
{
	stl::find_and_erase(m_listeners, pListener);
}

//-------------------------------------------
void CNanoSuit::OnEnergyChanged(float prevEnergy, ENanoSuitEnergyBar energyBar)
{
	//Notify listeners
	if (!m_listeners.empty())
	{
		TNanoSuitListenersVector::iterator iter = m_listeners.begin();
		while (iter != m_listeners.end())
		{
			(*iter)->EnergyChanged(m_suitGameParams.GetSpecificEnergyAmount(energyBar), energyBar);
			++iter;
		}
	}
}

//-------------------------------------------
void CNanoSuit::OnSuitModeChanged()
{

	//Notify listeners
	if (!m_listeners.empty())
	{
		TNanoSuitListenersVector::iterator iter = m_listeners.begin();
		while (iter != m_listeners.end())
		{
			(*iter)->ModeChanged(m_suitGameParams.GetMode());
			++iter;
		}
	}

	CItem* pCurrentItem = m_suitOwner.GetItem( m_suitOwner.GetCurrentItemId( ) );
	if (pCurrentItem != NULL)
	{
		pCurrentItem->OnOwnerSuitModeChanged( m_suitGameParams.GetMode() );
	}

	if(m_suitGameParams.GetMode() == eNanoSuitMode_Stealth)
	{
		g_pGame->GetHUD()->GetSilhouettes()->CloakActivated(m_suitOwner.GetEntityId()); 
	}
}

//-------------------------------------------
void CNanoSuit::SwitchToSuitState( ENanoSuitState newState )
{
	if (m_suitGameParams.GetState() != newState)
	{
		OnLeaveState(m_suitGameParams.GetState());

		m_lastState = m_suitGameParams.GetState();
		m_suitGameParams.SetState(newState);

		OnEnterState(newState);

		OnSuitStateChanged();
	}
}

//-------------------------------------------
void CNanoSuit::OnEnterState(ENanoSuitState enteringState)
{
	if (enteringState == eNanoSuitState_Disabled)
	{
		SDisableState disableState;
		PickBestDisableStateAndTime(disableState);

		ActivateMode(eNanoSuitMode_Default);

		const bool isPermanent = false;
		const bool isDefaultTime = (disableState.disableTime < 0.001f);
		m_suitGameParams.GetSpecificEnergy(eNEB_Default).OnDisabled( isPermanent, isDefaultTime, disableState.disableTime );
		m_suitGameParams.GetSpecificEnergy(eNEB_Stealth).OnDisabled( isPermanent, isDefaultTime, disableState.disableTime );

		ActivateSuitState(disableState.stateName, true);

		m_powerLayer.OnSuitDisabled();

		// Stop sprinting if it requires energy
		if (m_suitGameParams.GetEnergy().GetMaxConsumptionRate() > 0.f)
		{
			IPlayerInput* pPlayerInput = GetOwner().GetPlayerInput();
			if (pPlayerInput && pPlayerInput->GetType() == IPlayerInput::PLAYER_INPUT)
			{
				static_cast<CPlayerInput*>(pPlayerInput)->ForceStopSprinting();
			}
		}
		if (m_visorLayer.GetEnergyMode() != CSuitVisorLayer::EEnergyMode_Free)
			m_visorLayer.DisableVisionMode();
	}
}

//-------------------------------------------
void CNanoSuit::OnLeaveState(ENanoSuitState leavingState)
{
	if (leavingState == eNanoSuitState_Disabled)
	{
		SDisableState disableState;
		GetLastPickedDisableState(disableState);

		ActivateSuitState(disableState.stateName, false);
	}
}

//--------------------------------------------
void CNanoSuit::OnSuitStateChanged()
{
	//Notify listeners
	if (!m_listeners.empty())
	{
		TNanoSuitListenersVector::iterator iter = m_listeners.begin();
		while (iter != m_listeners.end())
		{
			(*iter)->OnSuitStateChanged(m_suitGameParams.GetState());
			++iter;
		}
	}
}

//--------------------------------------------
void CNanoSuit::OnVisorSwitch()
{
	//Notify listeners
	if (!m_listeners.empty())
	{
		TNanoSuitListenersVector::iterator iter = m_listeners.begin();
		while (iter != m_listeners.end())
		{
			(*iter)->OnVisorSwitch(m_suitGameParams.IsSuitFlagSet(eNanoSuitFlag_VisorOn));
			++iter;
		}
	}
}

//--------------------------------------------
void CNanoSuit::OnVisionModeChanged()
{
	//Notify listeners
	if (!m_listeners.empty())
	{
		TNanoSuitListenersVector::iterator iter = m_listeners.begin();
		while (iter != m_listeners.end())
		{
			(*iter)->OnVisionModeChanged(m_visorLayer.GetActiveVisionMode());
			++iter;
		}
	}
}

//------------------------------------------
void CNanoSuit::SetNetState(const SNanosuitNetParams &data, EEntityAspects aspect, bool bFromInit)
{
	// nb. this only gets called on read...

	if (aspect & CPlayer::ASPECT_NANO_SUIT_SETTING)
	{
		if (!bFromInit)
		{
			if(data.flags & eNanoSuitFlag_ForceDecloak)
			{
				SNanoSuitEvent suitEvent; 
				suitEvent.event = eNanoSuitEvent_CLOAK_INTERFERENCE;
				suitEvent.bParam = true;
				GetOwner().SendActorSuitEvent( suitEvent );
			}
			if (data.flags & eNanoSuitFlag_TemporaryDecloak)
			{
				SNanoSuitEvent suitEvent; 
				suitEvent.event = eNanoSuitEvent_CLOAK_INTERFERENCE;
				suitEvent.bParam = true;
				suitEvent.nParam = eNanoSuitParamFlags_RESTORE_CLOAK;
				GetOwner().SendActorSuitEvent( suitEvent );
			}
		}

		ENanoSuitMode previousMode = m_suitGameParams.GetMode();
		if (data.mode != previousMode)
		{
			if ((ENanoSuitMode) data.mode == eNanoSuitMode_Stealth)
			{
				CNanoModeStealth* pNanoModeStealth = static_cast<CNanoModeStealth*>(m_nanoModes[eNanoSuitMode_Stealth]);
				// If the interference effect is active cancel it
				if (pNanoModeStealth->IsInterferenceActive())
				{
					pNanoModeStealth->SetInterference(false);
				}
			}

			DoActivateMode((ENanoSuitMode)data.mode);
		}

		if (!bFromInit && ((data.flags & ~m_suitGameParams.GetSuitFlags()) & eNanoSuitFlag_ArmourBroken))
		{
			OnArmourModeBroken();

			// Need to force the recharge delay since we might have gone through our entire armour bar in one hit and thus never activated armour mode properly
			m_suitGameParams.GetSpecificEnergy(eNEB_Default).ForceRechargeTime(m_nanoSuitParams.GetModeEnergyMod(eNanoSuitMode_Armor).regenerationDelay);
		}
		uint16 dataFlagsVisorOn = data.flags & eNanoSuitFlag_VisorOn;
		if ( (dataFlagsVisorOn) != (m_suitGameParams.GetSuitFlags() & eNanoSuitFlag_VisorOn) )
		{
			bool turnedOn = (dataFlagsVisorOn != 0);
			HandleVisorSFX(turnedOn);
		}

		if (!bFromInit && (data.flags & ~m_suitGameParams.GetSuitFlags() & eNanoSuitFlag_EnteredDefaultStateDueToNoEnergy))
		{
			// only gets newly set when just losing suit energy
			BATTLECHATTER(BC_Drained, m_suitOwner.GetEntityId());
		}

		m_suitGameParams.NetSetFlags(data.flags);	
	}

	if (aspect & CPlayer::ASPECT_NANO_SUIT_ENERGY)
	{
		if (GetOwner().IsClient())
		{
			SetNetEnergyBar(eNEB_Default, data.defaultEnergy, data.bRechargingDefault);
			SetNetEnergyBar(eNEB_Stealth, data.stealthEnergy, data.bRechargingStealth);
		}
		else
		{
			m_suitGameParams.GetSpecificEnergy(eNEB_Default).SetCurrentEnergy(data.defaultEnergy, !data.bRechargingDefault);
			m_suitGameParams.GetSpecificEnergy(eNEB_Stealth).SetCurrentEnergy(data.stealthEnergy, !data.bRechargingStealth);
		}
	}

	if (aspect & CPlayer::ASPECT_NANO_SUIT_LAYER)
	{
		m_suitLayerOverride = data.layerColour;
		m_suitLayerOverrideTimer = data.layerTime;

		if(!m_modeTransitioning)
		{
			const CNanoSuitParams::SSuitLayerEffects& layerFxParams = m_nanoSuitParams.GetLayerEffectParams();
			SetLayerEffectParameters(GetLayerEffectColour(layerFxParams), 0.0f);
		}
	}
}

//------------------------------------------
void CNanoSuit::SetNetEnergyBar(ENanoSuitEnergyBar bar, float energy, bool bRecharging)
{
	SNanoSuitEnergy &energyBar = m_suitGameParams.GetSpecificEnergy(bar);
	float previousEnergy = energyBar.Get();
	energyBar.SetCurrentEnergy(energy, !bRecharging);
	if (previousEnergy != energy)
	{
		OnEnergyChanged(previousEnergy, bar);
	}
}

//------------------------------------------
void CNanoSuit::GetNetState(SNanosuitNetParams &data) const
{
	data.mode		= m_suitGameParams.GetMode();
	data.flags	= m_suitGameParams.GetSuitFlags();
	data.layerColour = m_suitLayerOverride;
	data.layerTime = m_suitLayerOverrideTimer;

	const SNanoSuitEnergy &defaultBar = m_suitGameParams.GetSpecificEnergy(eNEB_Default);
	data.defaultEnergy = defaultBar.Get();
	data.bRechargingDefault = defaultBar.IsRecharging();

	const SNanoSuitEnergy &stealthBar = m_suitGameParams.GetSpecificEnergy(eNEB_Stealth);
	data.stealthEnergy = stealthBar.Get();
	data.bRechargingStealth = stealthBar.IsRecharging();
}

//---------------------------------------------------------
void CNanoSuit::ReloadSuitData(ENanoSuitType suitType)
{
	CNanoSuitParams& suitParams = GetNanoSuitParams( suitType );

	if( suitParams.IsDataLoaded() )
	{
		suitParams.InvalidateData();
	}

	switch( suitType )
	{
		case eNanoSuitType_Standard:
			suitParams.LoadXMLData(NANOSUIT_DATA_FILE);
			break;
		case eNanoSuitType_Hunter:
			suitParams.LoadXMLData(HUNTER_DATA_FILE);
			break;
		default:
			CRY_ASSERT_MESSAGE(0, "Unrecognised Nanosuit type value" );
	}
	
}

//---------------------------------------------------------
void CNanoSuit::ReloadAllSuitData()
{
	for( int suitType = eNanoSuitType_Standard; suitType < eNanoSuitType_LastNanoSuit; suitType++ )
	{
		ReloadSuitData((ENanoSuitType)suitType);
	}
}
//---------------------------------------------------------
void CNanoSuit::InvalidateSuitDataIfNoUsers()
{
	for( int suitType = eNanoSuitType_Standard; suitType < eNanoSuitType_LastNanoSuit; suitType++ )
	{
		CNanoSuitParams& suitParams = GetNanoSuitParams( (ENanoSuitType)suitType );
		if (suitParams.IsDataLoaded() && suitParams.GetNumUsers() == 0)
		{
			suitParams.InvalidateData();
		}
	}
}

//---------------------------------------------------------
void CNanoSuit::OnSuitDataChanged()
{
	//Gather shared data again
	m_specialSuitStates = m_nanoSuitParams.GetSuitStates();
	m_suitGameParams = m_nanoSuitParams.GetDefaultGameParams();

	Reset();
}

//---------------------------------------------------------
void CNanoSuit::GetMemoryUsage(ICrySizer* s) const
{
	s->Add(*this);
	m_suitGameParams.GetMemoryStatistics(s);

	s->AddContainer(m_specialSuitStates);	
	s->AddContainer(m_listeners);

}

//----------------------------------------------------
#ifdef DEBUG_NANOSUIT
void CNanoSuit::DebugDraw(float frameTime)
{
	if(m_suitOwner.IsClient())
	{
		float green[4] = {0.0f,1.0f,0.0f,1.0f};
		float red[4] = {1.0f, 0.0f, 0.0f, 1.0f};
		
		const SNanoSuitGameParameters& debugParams = m_suitGameParams;

		gEnv->pRenderer->Draw2dLabel(50.0f,50.0f,1.5f,green,false,"Base Speed scale : %.2f", debugParams.GetProps().speedScale);
		gEnv->pRenderer->Draw2dLabel(50.0f,65.0f,1.5f,green,false,"Sprint speed scale : %.2f", debugParams.GetProps().sprintSpeedScale);
		gEnv->pRenderer->Draw2dLabel(50.0f,80.0f,1.5f,green,false,"Strafe speed scale : %.2f", debugParams.GetProps().strafeSpeedScale);
		gEnv->pRenderer->Draw2dLabel(50.0f,95.0f,1.5f,green,false,"Crouch speed scale : %.2f", debugParams.GetProps().crouchSpeedScale);
		gEnv->pRenderer->Draw2dLabel(50.0f,110.0f,1.5f,green,false,"Rotation speed scale : %.2f", debugParams.GetProps().rotationSpeedScale);
		gEnv->pRenderer->Draw2dLabel(50.0f,125.0f,1.5f,green,false,"Super Jump scale : %.2f", debugParams.GetProps().superJumpScale);
		gEnv->pRenderer->Draw2dLabel(50.0f,140.0f,1.5f,green,false,"Melee Damage scale : %.2f", debugParams.GetProps().meleeDamageScale);
		gEnv->pRenderer->Draw2dLabel(50.0f,155.0f,1.5f,green,false,"Melee Strength scale : %.2f", debugParams.GetProps().meleeStrengthScale);

		gEnv->pRenderer->Draw2dLabel(50.0f,185.0f,1.5f,green,false,"Melee Strength scale (Vehicles): %.2f", debugParams.GetProps().meleeStrengthScale);
		gEnv->pRenderer->Draw2dLabel(50.0f,200.0f,1.5f,green,false,"Throw Strength scale : %.2f", debugParams.GetProps().throwStrengthScale);
		gEnv->pRenderer->Draw2dLabel(50.0f,215.0f,1.5f,green,false,"Camouflage : %.2f", debugParams.GetProps().camouflage);
		gEnv->pRenderer->Draw2dLabel(50.0f,230.0f,1.5f,green,false,"Noise supression : %.2f", debugParams.GetProps().noiseSupression);
		gEnv->pRenderer->Draw2dLabel(50.0f,260.0f,1.5f,green,false,"Damage absorption Base: %.2f", debugParams.GetProps().damageAbsorptionBase);
		gEnv->pRenderer->Draw2dLabel(50.0f,275.0f,1.5f,green,false,"Damage absorption Melee: %.2f", debugParams.GetProps().damageAbsorptionMelee);
		gEnv->pRenderer->Draw2dLabel(50.0f,365.0f,1.5f,green,false,"Throw Strength scale : %.2f", debugParams.GetProps().hitReactionAbsorption);
		gEnv->pRenderer->Draw2dLabel(50.0f,380.0f,1.5f,green,false,"AI Target Class Threat : %.2f", debugParams.GetProps().aiClassThreat);
	}
}
#endif //DEBUG_NANOSUIT

const char* CNanoSuit::GetNanoSuitModeName(int mode)
{
	CRY_ASSERT(mode > eNanoSuitMode_Invalid && mode < eNanoSuitMode_Last);
	return s_nanoSuitModeName[mode];
}

const char* CNanoSuit::GetLocalizedNanoSuitModeName(int mode)
{
	static CryFixedStringT<32> suitModeName;
	suitModeName.clear();

	CRY_ASSERT(mode > eNanoSuitMode_Invalid && mode < eNanoSuitMode_Last);
	suitModeName.Format("@ui_suit_%s", s_nanoSuitModeName[mode]);
	return suitModeName.c_str();
}

const char* CNanoSuit::GetNanoSuitMultiplayerMappedModeName(int mode)
{
	CRY_ASSERT(mode > eNanoSuitMultiplayerMappedMode_Invalid && mode < eNanoSuitMultiplayerMappedMode_Last);
	return s_nanoSuitMultiplayerMappedModeName[mode];
}

/////////////////////////////////////////////
// Serialization
/////////////////////////////////////////////

void CNanoSuit::Serialize( TSerialize ser )
{
	m_suitGameParams.Serialize(ser);

	assert( eNanoSuitMode_Last<=32 );

	if(ser.IsReading())
	{
		uint32 val = 0;
		ser.Value("allowedModes", val);
		uint32 bitMask = 1;
		for (uint32 i=0;i<eNanoSuitMode_Last;++i)
		{
			m_allowedModes[i] = (val&bitMask)!=0;
			bitMask = bitMask<<1;
		}

		uint32 visionMode = 0;
		uint32 energyMode = 0;
		ser.Value("visionMode", visionMode);
		m_visorLayer.ActivateVisionMode((CSuitVisorLayer::EVisionMode)visionMode, false);
	}
	else
	{
		uint32 val = 0;
		uint32 bitMask = 1;
		for (uint32 i=0;i<eNanoSuitMode_Last;++i)
		{
			if (m_allowedModes[i])
				val |= bitMask;
			bitMask = bitMask<<1;
		}
		ser.Value("allowedModes", val);

		uint32 visionMode = (uint32)m_visorLayer.GetActiveVisionMode();
		ser.Value("visionMode", visionMode);
	}

	m_serializedSuperChargeTimeout = m_suitOwner.GetPerkData<float>(EPD_SuperChargeTime);
	ser.Value("SuperChargeTimeout", m_serializedSuperChargeTimeout);

	m_visorLayer.Serialize(ser);
}

//----------------------------------------------------
void CNanoSuit::PostSerialize()
{
	const ENanoSuitState suitStateRestore = m_suitGameParams.GetState();
	const ENanoSuitMode suitModeRestore = m_suitGameParams.GetMode();
	const CSuitVisorLayer::EVisionMode visorModeRestore = GetCurrentVisionMode();

	const bool defaultWasAllowed = IsModeAllowed(eNanoSuitMode_Default);

	AllowMode(eNanoSuitMode_Default, true);
	
	SwitchToSuitState(eNanoSuitState_Disabled);
	ResetEnergyDisableTimeOutAfterSerialize();
	SwitchToSuitState(suitStateRestore);
	
	ActivateMode(suitModeRestore);
	ActivateVisionMode(visorModeRestore, false);

	AllowMode(eNanoSuitMode_Default, defaultWasAllowed);

	if (m_suitOwner.IsPerkActive(ePerk_TeamSuitBoost))
	{
		float activationTime = m_serializedSuperChargeTimeout;
		assert(activationTime > 0.0f);
		m_suitOwner.SendPerkEvent( EPE_SuitSupercharge, &activationTime );
	}
}

//----------------------------------------------------
void CNanoSuit::SetSuitDisruptorState( bool disrupted, float energyDrain, float percentage )
{
	m_suitDisruptor = disrupted;

	CNanoSuitParams::SSuitDisruptorParams& suitDisParams = m_nanoSuitParams.GetSuitDisruptorParams();
	CAudioSignalPlayer &audioPlayer = suitDisParams.disruptorLoop;
	const EntityId ownerId = GetOwner().GetEntityId();
	if (disrupted)
	{
		m_suitGameParams.GetSpecificEnergy(eNEB_Default).AddImmediateConsumption(energyDrain);
		m_suitGameParams.GetSpecificEnergy(eNEB_Stealth).AddImmediateConsumption(energyDrain);
		if (!audioPlayer.IsPlaying())
		{
			audioPlayer.Play(ownerId);
		}
		//audioPlayer.SetRtpc( ownerId, CAudioSignalPlayer::SRtpcParam::Create("power", percentage) );
	}
	else if (audioPlayer.IsPlaying())
	{
		audioPlayer.Stop(ownerId);
		suitDisParams.disruptorStop.Play(ownerId);
	}
}

//----------------------------------------------------
bool CNanoSuit::IsMuted(CBasePerk::EPerkTier muteTier)
{
	EPerks mutePerk = gEnv->bMultiplayer ? ePerk_Phantom : ePerk_SilentFeet;

	if(muteTier > CBasePerk::eTierInvalid && m_suitOwner.IsPerkActive(mutePerk))
	{
		CBasePerk* pPerk = m_suitOwner.GetPerkInstance(mutePerk);

		if(pPerk && pPerk->IsTier(muteTier))
		{
			return true;
		}
	}

	return false;
}

//----------------------------------------------------
float CNanoSuit::GetDamageAbsorptionRate(const SNanoSuitProperties* pSuitModeProperties, const ENanoSuitMode suitMode, const int hitTypeId, const uint16 projectileClassId, const bool isMelee)
{
	CRY_ASSERT(pSuitModeProperties);
	CRY_ASSERT(pSuitModeProperties == &GetGameParams().GetProps());
	const bool  isArmourMode = (suitMode == eNanoSuitMode_Armor);
	float  rate = 0.f;
	if (isMelee)
	{
		rate = pSuitModeProperties->damageAbsorptionMelee;
	}
	else if ((hitTypeId != CGameRules::EHitType::Fall) || isArmourMode)  // only Armour mode absorbs fall damage, but all modes absorb all other types of damage
	{
		rate = pSuitModeProperties->damageAbsorptionBase;
	}
	return rate;
}

//----------------------------------------------------
float CNanoSuit::GetDamageEnergyCostPerHitPoint(const SNanoSuitProperties* pSuitModeProperties, const ENanoSuitMode suitMode, const int hitTypeId, const uint16 projectileClassId, const bool isMelee)
{
	CRY_ASSERT(pSuitModeProperties);
	CRY_ASSERT(pSuitModeProperties == &GetGameParams().GetProps());

	float  cost = 0.f;

	const CNanoSuitParams::SArmorParams*  pArmourParams = &m_nanoSuitParams.GetArmorModeParams();

	cost =  pArmourParams->energyCostPerHitPoint;

	const int  numProjectileMods = pSuitModeProperties->projectileEnergyCostPerHit.size();
	for (int i=0; i<numProjectileMods; i++)
	{
		if (projectileClassId == pSuitModeProperties->projectileEnergyCostPerHit[i].projectileClassId)
		{
			cost += pSuitModeProperties->projectileEnergyCostPerHit[i].value;
			break;
		}
	}

	return cost;
}

//----------------------------------------------------
void CNanoSuit::GetDamageAbsorptionAndEnergyReduction(float* pOutDamageAbsorption, float* pOutEnergyReduction, const float origDamage, const int hitTypeId, const uint16 projectileClassId, const bool isMelee)
{
#ifndef _RELEASE
	if (g_pGameCVars->g_logSuitArmourDamageAbsorption != 0)
	{
		CryLog("CNanoSuit::GetDamageAbsorptionAndEnergyReduction: '%s' @ %f", m_suitOwner.GetEntity()->GetName(), gEnv->pTimer->GetFrameStartTime().GetSeconds());
	}
#endif

	SNanoSuitEnergy&  suitEnergy = m_suitGameParams.GetEnergy();
	const SNanoSuitProperties&  suitModeProperties = m_suitGameParams.GetProps();

	//This is used because the suitEnergy.get() doesn't get the running total of the energy; it doesn't include any other deductions from this frame caused by other bullet impacts.
	//	This is especially noticable with shotgun blasts, where the lack of correct energy reduction in armour mode makes it impossible to 1-hit-kill people
	const float fCurrentEnergy = suitEnergy.Get() - suitEnergy.GetImmediateConsumption();
	// new method (15/09/2010) : calculate what the new damage (and new health and new energy) will be, then derive an "absorb multiplier" from the new damage and the original damage
	GetDamageAbsorptionAndEnergyReductionEx(pOutDamageAbsorption, pOutEnergyReduction, origDamage, fCurrentEnergy, m_suitOwner.GetHealth(), hitTypeId, projectileClassId, isMelee);
}

//----------------------------------------------------
void CNanoSuit::GetDamageAbsorptionAndEnergyReductionEx(float* pOutDamageAbsorption, float* pOutEnergyReduction, const float origDamage, const float origEnergy, const float origHealth, const int hitTypeId, const uint16 projectileClassId, const bool isMelee)
{
#ifndef _RELEASE
	const bool bDoLogs = (g_pGameCVars->g_logSuitArmourDamageAbsorption != 0);
	#define DO_LOG(...) if (bDoLogs) CryLog(__VA_ARGS__);
#else
	#define DO_LOG(...) ;
#endif

	DO_LOG("CNanoSuit::GetDamageAbsorptionAndEnergyReductionEx()");
	DO_LOG("  original values: Health=%f, Energy=%f, Damage=%f", origHealth, origEnergy, origDamage); 

	float newDamage = origDamage;
	float newEnergy = origEnergy;

	if (newDamage > 0.f)
	{
		const SNanoSuitProperties*  pSuitModeProperties = &GetGameParams().GetProps();
		const ENanoSuitMode  suitMode = m_suitOwner.GetActorSuitGameParameters().GetMode();

		if (suitMode == eNanoSuitMode_Armor)
		{
			const float damageAbsorptionRate = GetDamageAbsorptionRate(pSuitModeProperties, suitMode, hitTypeId, projectileClassId, isMelee);
			const float energyCostPerHitPoint = GetDamageEnergyCostPerHitPoint(pSuitModeProperties, suitMode, hitTypeId, projectileClassId, isMelee);

			DO_LOG("  in armour mode, absorbRate=%f, energyCostPerHitPoint=%f", damageAbsorptionRate, energyCostPerHitPoint);

			const float energyReqByFullDamage = (origDamage * energyCostPerHitPoint);
			if (energyReqByFullDamage > origEnergy)
			{
				newEnergy = 0.f;
				newDamage -= (origEnergy * __fres(energyCostPerHitPoint));
			}
			else
			{
				newEnergy -= energyReqByFullDamage;
				newDamage *= (1.f - damageAbsorptionRate);
			}
		}
		else
		{
			const float  damageAbsorptionRate = GetDamageAbsorptionRate(pSuitModeProperties, suitMode, hitTypeId, projectileClassId, isMelee);

			DO_LOG("  not in armour mode, absorbRate=%f", damageAbsorptionRate);

			newDamage *= (1.f - damageAbsorptionRate);
		}
	}

	float newHealth = origHealth - newDamage;

	if (m_suitOwner.IsPerkActive(ePerk_TeamSuitBoost) && m_suitOwner.GetPerkData<bool>(EPD_SuitBoostActive))
	{
		// Maximum Suit is active:-
		// - damage scaling is handled by the EPE_DamageHandlingTarget perk event, so here we pretend full damage is taken
		// - energy reduction is scaled by SNanoSuitEnergy::m_dynamicScaleEnergy in SNanoSuitEnergy::UpdateNormal(), so below we return how much energy /would've/ been used in normal circumstances and let that be scaled later
		const float  healthAfterFullDamage = (origHealth - origDamage);
		DO_LOG("  MaxSuit active, so overriding newHealth from %f to %f (healthAfterFullDamage) to be scaled elsewhere", newHealth, healthAfterFullDamage);
		newHealth = healthAfterFullDamage;
	}

	(*pOutEnergyReduction) = (origEnergy - newEnergy);

	if (origDamage > 0.f)
	{
		DO_LOG("  newHealth=%f, origHealth=%f", newHealth, origHealth);
		const float healthChange = origHealth - newHealth;
		(*pOutDamageAbsorption) = 1.f - (healthChange / origDamage);
	}
	else
	{
		(*pOutDamageAbsorption) = 1.f;
	}

	DO_LOG("  returning: pOutDamageAbsorption=%f, pOutEnergyReduction=%f", *pOutDamageAbsorption, *pOutEnergyReduction);

#undef DO_LOG
}

static const char* g_CNanoSuit_DisableStateNames[eNanoSuitDisableState_Last] = 
{ 
	"Suit_Disabled", 
	"Suit_Disabled_ArmorDamaged", 
	"Suit_Disabled_Uncloak",
	"Suit_Disabled_SuitDisruptor"
};

//----------------------------------------------------
void CNanoSuit::PickBestDisableStateAndTime(SDisableState& outInfo)
{
	m_lastPickedDisableState = eNanoSuitDisableState_Default;
	if(!m_suitDisruptor)
	{
		if (m_pNanoMode)
		{
			m_lastPickedDisableState = m_pNanoMode->GetDesiredDisableState();
		}
	}
	else
	{
		m_lastPickedDisableState = eNanoSuitDisableState_SuitDisruptor;
	}

	CRY_ASSERT((m_lastPickedDisableState >= 0) && (m_lastPickedDisableState < eNanoSuitDisableState_Last));

	outInfo.stateName = g_CNanoSuit_DisableStateNames[m_lastPickedDisableState];
	
	float disableTime = 0.0f;
	CNanoSuitParams::TNanoSuitSpecialStates::const_iterator cit = m_specialSuitStates.find(outInfo.stateName);
	if(cit != m_specialSuitStates.end())
	{
		disableTime = cit->second.fTime;
	}	
	
	outInfo.disableTime = disableTime;
}

//----------------------------------------------------
void CNanoSuit::GetLastPickedDisableState(SDisableState& outInfo) const
{
	CRY_ASSERT((m_lastPickedDisableState >= 0) && (m_lastPickedDisableState < eNanoSuitDisableState_Last));

	outInfo.stateName = g_CNanoSuit_DisableStateNames[m_lastPickedDisableState];
	outInfo.disableTime = 0.0f;
}

void CNanoSuit::AllowVisor( bool allow )
{
	m_visorLayer.AllowVisor(allow);
}

void CNanoSuit::AllowNanoVision( bool allow )
{
	m_visorLayer.AllowVisionMode(CSuitVisorLayer::eVisionMode_NanoVision, allow);
}

void CNanoSuit::AddEnergy(float amount, ENanoSuitEnergyBar bar)
{
	if( m_suitGameParams.GetState() == eNanoSuitState_Disabled)
	{
		SNanoSuitEvent rebootEvent;
		rebootEvent.event = eNanoSuitEvent_REBOOT_SUIT;
		ProcessEvent(rebootEvent);
	}

	bool isCurrentBar = bar == eNEB_Current;
	SNanoSuitEnergy& energy = isCurrentBar ? m_suitGameParams.GetEnergy() : m_suitGameParams.GetSpecificEnergy(bar);

	float prevEnergy = energy.Get();
	float maxEnergy = energy.GetMaxEnergy();
	float newEnergy = min(prevEnergy + amount, maxEnergy);

	energy.SetCurrentEnergy(newEnergy, true);

	OnEnergyChanged(prevEnergy, isCurrentBar ? m_suitGameParams.GetCurrentEnergyBar() : bar);

	IItem* pCurrentItem = m_suitOwner.GetCurrentItem();
	CWeapon* pCurrentWeapon = pCurrentItem ? static_cast<CWeapon*>(pCurrentItem->GetIWeapon()) : 0;
	if (pCurrentWeapon)
		pCurrentWeapon->AddSuitEnergy(amount);
}

//----------------------------------------------------
void CNanoSuit::HostMigrationForceSetVisor( bool bEnabled )
{
	m_visorLayer.HostMigrationForceSetVisor(bEnabled);
}

//----------------------------------------------------
bool CNanoSuit::UseSpecificEnergyBars()
{
	return (g_pGameCVars->g_nanosuitUsesSpecificEnergyBars == 1) || (gEnv->bMultiplayer && (g_pGameCVars->g_nanosuitUsesSpecificEnergyBars == 2));
}

//----------------------------------------------------
void CNanoSuit::OnArmourModeBroken()
{
	if (gEnv->bServer)
	{
		ActivateMode(eNanoSuitMode_Default);
		SetSuitFlag(eNanoSuitFlag_ArmourBroken);
	}

	SNanoSuitEvent suitEvent; 
	suitEvent.event = eNanoSuitEvent_ARMOR_DRAINED;
	m_nanoModes[eNanoSuitMode_Armor]->ProcessEvent( suitEvent );
}

//----------------------------------------------------
void CNanoSuit::SvSuitModeRequested( ENanoSuitMode requestedMode, bool defaultSuitModeSetDueToNoEnergy )
{
	const SNanoSuitGameParameters &gameParams = GetGameParams();
	bool bAllowed = false;
	switch (requestedMode)
	{
		case eNanoSuitMode_Default:
			bAllowed = true;
			if (defaultSuitModeSetDueToNoEnergy)
			{
				BATTLECHATTER(BC_Drained, m_suitOwner.GetEntityId());
				SetSuitFlag(eNanoSuitFlag_EnteredDefaultStateDueToNoEnergy);

				if(requestedMode != m_suitGameParams.GetMode())
					m_suitGameParams.GetEnergy().SetCurrentEnergy(0.f, true);
			}
			break;
		case eNanoSuitMode_Armor:
			if (gameParams.GetSpecificEnergyAmount(eNEB_Default) > 0.f)
			{
				bAllowed = true;
			}
			break;
		case eNanoSuitMode_Stealth:
			if (gameParams.GetSpecificEnergyAmount(eNEB_Stealth) > 0.f)
			{
				bAllowed = true;
			}
			break;
	}
	if (bAllowed)
	{
		ActivateMode(requestedMode);
	}
	else
	{
		// Mode change disallowed, tell the client to reactivate the old mode
		CPlayer &owner = GetOwner();
		CPlayer::SSuitModeRefusedParams params(requestedMode, gameParams.GetMode());
		owner.GetGameObject()->InvokeRMI(CPlayer::ClSuitModeRefused(), params, eRMI_ToClientChannel, owner.GetChannelId());
	}
}

//----------------------------------------------------
void CNanoSuit::ClSuitModeRefused( ENanoSuitMode requestedMode, ENanoSuitMode actualMode )
{
	if (GetGameParams().GetMode() == requestedMode)		// Check that we haven't tried to change mode again before this message arrived
	{
		DoActivateMode(actualMode);
	}
}

//----------------------------------------------------
void CNanoSuit::SvActivateAutoArmour()
{
	SNanoSuitEnergy &energyBar = m_suitGameParams.GetSpecificEnergy(eNEB_Default);
	if ((energyBar.Get() - energyBar.GetImmediateConsumption()) > 0.f)
	{
		ActivateMode(eNanoSuitMode_Armor);
		SetSuitFlag(eNanoSuitFlag_AutoArmour);
	}
}

//----------------------------------------------------
void CNanoSuit::SvOnHit(bool bKilled, int hitType, EntityId shooterId)
{
	m_timeLastHit = gEnv->pTimer->GetFrameStartTime().GetSeconds();

	const ENanoSuitMode currentMode = m_suitGameParams.GetMode();
	if ((currentMode == eNanoSuitMode_Stealth) && (m_suitType != eNanoSuitType_Hunter && g_pGameCVars->g_infiniteCloak == 0))
	{
		SNanoSuitEnergy &defaultEnergyBar = m_suitGameParams.GetSpecificEnergy(eNEB_Default);
		defaultEnergyBar.AddImmediateConsumption(defaultEnergyBar.Get(), true);

		SNanoSuitEnergy &stealthEnergyBar = m_suitGameParams.GetSpecificEnergy(eNEB_Stealth);
		stealthEnergyBar.AddImmediateConsumption(stealthEnergyBar.Get(), true);

		//Record that the shooter has knocked someone out of stealth, and when
		m_timeLastShotInStealth = m_timeLastHit;
		m_lastShotInStealthShooterId = shooterId;
	}
	else if (currentMode == eNanoSuitMode_Armor)
	{
		SNanoSuitEnergy &defaultEnergyBar = m_suitGameParams.GetSpecificEnergy(eNEB_Default);
		if ((defaultEnergyBar.Get() - defaultEnergyBar.GetImmediateConsumption()) <= 0.f)
		{
			BATTLECHATTER(BC_Drained, m_suitOwner.GetEntityId());
			SetSuitFlag(eNanoSuitFlag_EnteredDefaultStateDueToNoEnergy);				
			OnArmourModeBroken();
		}
	}

	if (bKilled)
	{
		bool bChanged = false;

		for (int i = 0; i < eNEB_NumEnergyBars; ++ i)
		{
			SNanoSuitEnergy &energyBar = m_suitGameParams.GetSpecificEnergy((ENanoSuitEnergyBar) i);
			const float previous = energyBar.Get();
			energyBar.ForceApplyEnergyDrain();
			const float current = energyBar.Get();
			
			if (previous != current)
			{
				OnEnergyChanged(previous, (ENanoSuitEnergyBar) i);
				bChanged = true;
			}
		}

		if (bChanged)
		{
			CHANGED_NETWORK_STATE_REF(GetOwner(), CPlayer::ASPECT_NANO_SUIT_ENERGY);
		}
	}
	else
	{
		// Hunter revealed when shot
		if (m_suitType == eNanoSuitType_Hunter)
		{
			if (m_suitGameParams.m_mode == eNanoSuitMode_Stealth)
			{
				// Only certain damages decloak
				bool damageTypeRelevant		= (hitType != CGameRules::EHitType::Invalid) &&
					(hitType != CGameRules::EHitType::Punish) &&
					(hitType != CGameRules::EHitType::StealthKill) &&
					(hitType != CGameRules::EHitType::StealthKill_Maximum) &&
					(hitType != CGameRules::EHitType::PunishFall) &&
					(hitType != CGameRules::EHitType::Fall) &&
					(hitType != CGameRules::EHitType::Collision);

				if (damageTypeRelevant)
				{
					CNanoModeStealth* pNanoModeStealth = static_cast<CNanoModeStealth*>(m_nanoModes[eNanoSuitMode_Stealth]);
					pNanoModeStealth->SetInterference(true);

					m_suitGameParams.SetSuitFlag(eNanoSuitFlag_TemporaryDecloak);
					CHANGED_NETWORK_STATE_REF(m_suitOwner, CPlayer::ASPECT_NANO_SUIT_SETTING);
				}
			}
		}
	}
}

bool CNanoSuit::WasRecentlyShotOufOfStealthBy( EntityId entityId, float timeLimitSeconds )
{
	if(entityId == m_lastShotInStealthShooterId)
	{
		return gEnv->pTimer->GetFrameStartTime().GetSeconds() - m_timeLastShotInStealth < timeLimitSeconds;
	}

	return false;
}

//////////////////////////////////////////////////////
#ifndef _RELEASE

struct SDbgArmourTestInfo
{
	float  energy;
	float  health;
}
s_dbgArmourTestInfo;

// [tlh] TODO cmd args for this
static void CmdArmResetTest(IConsoleCmdArgs* pCmdArgs)
{
	CActor*  pActor = (CActor*) gEnv->pGame->GetIGameFramework()->GetClientActor();
	CPlayer*  pLocalPlayer = (CPlayer*) pActor;

	s_dbgArmourTestInfo.health = pLocalPlayer->GetMaxHealth();
	s_dbgArmourTestInfo.energy = pLocalPlayer->GetNanoSuit()->GetGameParams().GetEnergy().GetMaxEnergy();

	//s_dbgArmourTestInfo.health = 100.f;
	//s_dbgArmourTestInfo.energy = 90.f;

	//s_dbgArmourTestInfo.health = 100.f;
	//s_dbgArmourTestInfo.energy = 5.f;
}

// [tlh] TODO cmd args for this
static void CmdArmTestHit(IConsoleCmdArgs* pCmdArgs)
{
	CActor*  pActor = (CActor*) gEnv->pGame->GetIGameFramework()->GetClientActor();
	CPlayer*  pLocalPlayer = (CPlayer*) pActor;

	const float  testDamage = 30.f;

	CryLogAlways(">> health was = %f", s_dbgArmourTestInfo.health);
	CryLogAlways(">> energy was = %f", s_dbgArmourTestInfo.energy);

	float  damageAbsorption = 0.f;
	float  energyDrain = 0.f;

	uint16  projectileClassId = (~uint16(0));
	g_pGame->GetIGameFramework()->GetNetworkSafeClassId(projectileClassId, "PistolBullet");

	int origCVar = g_pGameCVars->g_logSuitArmourDamageAbsorption;
	g_pGameCVars->g_logSuitArmourDamageAbsorption = 1;
	pLocalPlayer->GetNanoSuit()->GetDamageAbsorptionAndEnergyReductionEx(&damageAbsorption, &energyDrain, testDamage, s_dbgArmourTestInfo.energy, s_dbgArmourTestInfo.health, CGameRules::EHitType::Bullet, projectileClassId, false/*isMelee*/);
	g_pGameCVars->g_logSuitArmourDamageAbsorption = origCVar;

	s_dbgArmourTestInfo.energy -= energyDrain;
	s_dbgArmourTestInfo.health -= ((1.f - damageAbsorption) * testDamage);

	CryLogAlways(">> health now = %f", s_dbgArmourTestInfo.health);
	CryLogAlways(">> energy now = %f", s_dbgArmourTestInfo.energy);
}

#endif
//////////////////////////////////////////////////////
