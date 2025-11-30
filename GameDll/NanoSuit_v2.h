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

# pragma once

#ifndef _NANOSUIT_V2_H_
#define _NANOSUIT_V2_H_

#if !defined(_RELEASE)
	#define DEBUG_NANOSUIT 1
#else
	#define DEBUG_NANOSUIT 0
#endif

#include "NanoSuitDefs.h"
#include "NanoSuitParams.h"
#include "SuitPowerLayer.h"
#include "SuitVisorLayer.h"
#include "Effects/GameEffects/MaximumSuitGameEffect.h"

class CPlayer;
struct SActorStats;
struct IAttachment;
struct ILightSource;
struct SPlayerStats;
class CWeapon;
struct IAIActor;

struct SSuitUpdateContext
{
	SSuitUpdateContext(CWeapon* _pWeapon, float _frameTime)
		: pCurrentWeapon(_pWeapon)
		, frameTime(_frameTime)
	{

	}

	CWeapon* pCurrentWeapon;
	float frameTime;
};

class CNanoSuit
{

private:

	friend class CSuitPowerLayer;
	friend class CSuitVisorLayer;

	friend class CNanoModeDefault;
	friend class CNanoModeArmor;
	friend class CNanoModeStealth;

	struct SDisableState
	{
		const char* stateName;
		float disableTime;
	};
	
public:

	static void InitCVars();

public:

		struct SNanosuitNetParams
		{
			SNanosuitNetParams() : layerColour(0.f, 0.f, 0.f), layerTime(0.f), defaultEnergy(0.0f), stealthEnergy(0.f), flags(0), mode(0), bRechargingDefault(false), bRechargingStealth(false)
			{
			}
			Vec3 layerColour;
			float layerTime;
			float defaultEnergy;
			float stealthEnergy;
			uint16 flags;
			uint8 mode;
			bool bRechargingDefault;
			bool bRechargingStealth;
		};

		struct INanoSuitListener
		{
			virtual	~INanoSuitListener(){}
			virtual void ModeChanged(ENanoSuitMode mode) = 0;			
			virtual void EnergyChanged(float energy, ENanoSuitEnergyBar energyBar) = 0;					
			virtual void OnSuitStateChanged(ENanoSuitState state) = 0;
			virtual void OnVisorSwitch(bool enable) = 0;
			virtual void OnVisionModeChanged(CSuitVisorLayer::EVisionMode mode) = 0;

			virtual void GetMemoryUsage(ICrySizer *pSizer ) const{};
		};

		CNanoSuit(CPlayer& _owner, CSuitVisorLayer& _visorLayer, ENanoSuitType suitType);
		~CNanoSuit();

		void Reset();

		void UpdateDead(const float frameTime);
		void Update(const SSuitUpdateContext& suitUpdateCtx);
		void ActivateMode(ENanoSuitMode mode, bool defaultDueToNoEnergy=false);
		void ProcessEvent(const SNanoSuitEvent& event);
		void AllowMode( ENanoSuitMode mode, bool allow );
		bool IsModeAllowed( ENanoSuitMode mode );
		void SwitchToSuitState(ENanoSuitState newState);
		void UpdateMPNanoSuitMaterial();
		ENanoSuitMode GetActiveMode () const {return m_suitGameParams.GetMode();};

		void ToggleVisor();
		void HandleVisorSFX(bool turnedOn);
		void OnVisorToggled(bool turnOn);
		void ToggleVisionMode();
		void ActivateVisionMode(const CSuitVisorLayer::EVisionMode visionMode, const bool playSuitVoice = true);
		void SetExclusiveVisionMode(CSuitVisorLayer::EVisionMode mode);
		CSuitVisorLayer::EVisionMode GetExclusiveVisionMode() const;
		void SetSuitEnergyAfterHostMigration(ENanoSuitEnergyBar bar, float energy) { m_suitGameParams.GetSpecificEnergy(bar).SetCurrentEnergy(energy, true); }
		void ForceRechargeTime(ENanoSuitEnergyBar bar, float rechargeTime) { m_suitGameParams.GetSpecificEnergy(bar).ForceRechargeTime(rechargeTime); }
		void InformHealthHasBeenReduced();

		void AllowVisor(bool allow);
		void AllowNanoVision(bool allow);

		ILINE const SNanoSuitGameParameters& GetGameParams() const { return m_suitGameParams; }
		ILINE CPlayer& GetOwner() const { return m_suitOwner; }
		
		IAIActor* GetAIActor() const;

		float GetDamageAbsorptionRate(const SNanoSuitProperties* pSuitModeProperties, const ENanoSuitMode suitMode, const int hitTypeId, const uint16 projectileClassId, const bool isMelee);
		float GetDamageEnergyCostPerHitPoint(const SNanoSuitProperties* pSuitModeProperties, const ENanoSuitMode suitMode, const int hitTypeId, const uint16 projectileClassId, const bool isMelee);

		void GetDamageAbsorptionAndEnergyReduction(float* pOutDamageAbsorption, float* pOutEnergyReduction, const float origDamage, const int hitTypeId, const uint16 projectileClassId, const bool isMelee);
		void GetDamageAbsorptionAndEnergyReductionEx(float* pOutDamageAbsorption, float* pOutEnergyReduction, const float origDamage, const float origEnergy, const float origHealth, const int hitTypeId, const uint16 projectileClassId, const bool isMelee);

		void ScaleEnergyUse (float scale) { m_suitGameParams.GetEnergy().ScaleEnergyUse(scale); }
		void SetSuitFlag (ENanoSuitFlags flag) { m_suitGameParams.SetSuitFlag(flag); }
		void ClearSuitFlag (ENanoSuitFlags flag) { m_suitGameParams.ClearSuitFlag(flag); }

		// listener 
		void AddListener(INanoSuitListener* pListener);
		void RemoveListener(INanoSuitListener* pListener);

		// Memory stats
		void GetMemoryUsage(ICrySizer *pSizer ) const;

		// Network
		void SetNetState(const SNanosuitNetParams &data, EEntityAspects aspect, bool bFromInit);
		void GetNetState(SNanosuitNetParams &data) const;

		// Serialization
		void Serialize( TSerialize ser );
		void PostSerialize();
		void ResetEnergyDisableTimeOutAfterSerialize() { m_suitGameParams.GetEnergy().ResetDisableTimeOut(); }

		static void ReloadSuitData(ENanoSuitType suitType);
		static void ReloadAllSuitData();
		static void InvalidateSuitDataIfNoUsers();
		void OnSuitDataChanged();

		//Recording system stuff
		static const char* GetNanoSuitModeName(int mode);
		static const char* GetLocalizedNanoSuitModeName(int mode);
		static const char* GetNanoSuitMultiplayerMappedModeName(int mode);

		void SetMaximumSuitMaterial(bool setMaterial);
		void UpdateMaximumSuitMaterial(ENanoSuitMode mode);

		void SetSuitDisruptorState(bool disrupted, float energyDrain, float percentage);

		ILINE void AddImmediateEnergyConsumption(const float amount, const bool networkSyncThis = false) { m_suitGameParams.GetEnergy().AddImmediateConsumption(amount, networkSyncThis); }

		CSuitVisorLayer::EVisionMode GetCurrentVisionMode()const{return m_visorLayer.GetActiveVisionMode();}
		void DisableVisionMode() {m_visorLayer.DisableVisionMode();}

		const float GetPostStealthTime() const { return m_postStealthTimer; }

		void HostMigrationForceSetVisor(bool bEnabled);
		bool ShouldApplyStealthPenalty() const;
		bool ShouldChangeToArmourWhenShooting() const {return m_shouldChangeToArmourWhenShooting;}
		void SetEnableChangeToArmourWhenShooting(const bool enabled) {m_shouldChangeToArmourWhenShooting = enabled;}

		CNanoSuitParams& GetNanoSuitParams();
		static CNanoSuitParams& GetNanoSuitParams(ENanoSuitType suitType);
		ENanoSuitType GetNanosuitType() const { return m_suitType; }

		void SvSuitModeRequested(ENanoSuitMode requestedMode, bool defaultSuitModeSetDueToNoEnergy);
		void ClSuitModeRefused(ENanoSuitMode requestedMode, ENanoSuitMode actualMode);

		bool IsDisrupted() const { return m_suitDisruptor; }
		void SvActivateAutoArmour();
		void SvOnHit(bool bKilled, int hitType, EntityId shooterId);
		bool WasRecentlyShotOufOfStealthBy(EntityId entityId, float timeLimitSeconds);

		static bool UseSpecificEnergyBars();

#ifdef SERVER_CHECKS
		void ShotFiredInCloak(const float shotTime);
		void UpdateServerChecks();
#endif

		enum ECloakHighlightOwner
		{
			eCHO_FlowGraph = 0,
			eCHO_Explosion,
			eCHO_MaxOwners
		};
		void SetCloakHighlightStrength(float strength,uint owner);

		bool IsEMPBlasted() { return m_empBlastTriggered; }
		
	private:

		void Init();
		void Release();
		ILINE bool IsReseting() const { return m_reseting; }

		bool DoActivateMode(ENanoSuitMode mode);

		void SynchNanoSuitMaterial();
		void StopRunningSpecialStates();
		void StopSuitDeathEffect();

		void OnLeaveState(ENanoSuitState leavingState);
		void OnEnterState(ENanoSuitState enteringState);

		void UpdateSoundParam();
		float CalculateRechargeRateScale();
		float CalculateHoldBreathConsumptionScale();
		float CalculateNanosuitVisionConsumptionScale();

		void UpdateAIClassThreat() const;

		//Action, state (only accessible inside suit/modes)
		void ProcessSuitActionByName(const char* actionName, bool playSound = true, float energyMultiplier=1.0f);
		void ProcessSuitAction(const CryHashStringId& actionId, bool playSound = true, float energyMultiplier=1.0f);
		void CancelSuitActionSoundsByName(const char* actionName);
		void CancelSuitActionSounds(const CryHashStringId& actionId);
		void ActivateSuitStateByName(const char* stateName, bool activate, float timer = 0.0f, bool playSound = true, float soundActionParam = -1.0f);
		void ActivateSuitState(const CryHashStringId& stateId, bool activate, float timer = 0.0f, bool playSound = true, float soundActionParam = -1.0f);

		// Notify listeners
		void OnEnergyChanged(float prevEnergy, ENanoSuitEnergyBar energyBar);
		void OnSuitModeChanged();
		void OnSuitStateChanged();
		void OnVisorSwitch();
		void OnVisionModeChanged();

		// Common suit update 
		void UpdateCommon(float frameTime, const SPlayerStats& playerStats);
		void UpdateSuitModeTimers(float frameTime);
		void PostStateUpdate(float prevEnergy);

		// Initialize stuff		
		void CreateNanoModes();

		// Suit layer effects
		void StartModeTransition();
		void EndModeTransition();
		void UpdateModeTransition();
		void SetLayerEffectParameters(const Vec3& layerConfig, float transitionWeight);
		Vec3 GetLayerEffectColour(const CNanoSuitParams::SSuitLayerEffects& layerFxParams);

		// Cloak highlight
		void ResetCloakHighlight();
		void UpdateCloakHighlight(const SSuitUpdateContext& suitUpdateCtx);
		void ApplyCloakHighlight();

		bool IsMuted(CBasePerk::EPerkTier muteTier);

		void PickBestDisableStateAndTime(SDisableState& outInfo);
		void GetLastPickedDisableState(SDisableState& outInfo) const;

		void AddEnergy(float amount, ENanoSuitEnergyBar bar = eNEB_Current);
		void SetNetEnergyBar(ENanoSuitEnergyBar bar, float energy, bool bRecharging);

		void OnArmourModeBroken();

#ifdef DEBUG_NANOSUIT
		void DebugDraw(float frameTime);
#endif

		typedef CryFixedArray<INanoMode*, eNanoSuitMode_Last>		TNanoModeVector;
		typedef std::vector<INanoSuitListener *>								TNanoSuitListenersVector;

		CMaximumSuitGameEffect m_maximumSuitPerkGameEffect;
		CPlayer&				m_suitOwner;
		CSuitPowerLayer m_powerLayer;
		CSuitVisorLayer&	m_visorLayer;

		SNanoSuitGameParameters	m_suitGameParams;

		CNanoSuitParams::TNanoSuitSpecialStates m_specialSuitStates;

		CryHashStringId m_shotCloakedActionId;

		INanoMode*			m_pNanoMode;
		TNanoModeVector	m_nanoModes;

		TNanoSuitListenersVector m_listeners;
		
		ENanoSuitState m_lastState;

		CNanoSuitParams& m_nanoSuitParams;

		Vec3					m_suitLayerOverride;

		EntityId			m_lastShotInStealthShooterId;

		float					m_suitModeTimer; // Times how long in current suit mode
		float					m_decloakingTimer; // Keeps track of de-cloaking event.
		float					m_postStealthTimer;	//Time since last left cloak
		float					m_curretSuitShaderLayerTransitionWeight;
		float					m_suitLayerOverrideTimer;
		float					m_disableSprintTimer;
		float					m_timeLastHit;
		float					m_timeLastShotInStealth;
		float					m_serializedSuperChargeTimeout;
		ENanoSuitDisableState	m_lastPickedDisableState;
		ENanoSuitType m_suitType;

#ifdef SERVER_CHECKS
		float					m_AntiCheat_TimeFirstShotInCloakWasFired;
		bool					m_AntiCheat_DoTestForPlayerDecloaked;
#endif

		float					m_cloakHighlightExplosionDuration;
		CryFixedArray<uint8,eCHO_MaxOwners>		m_cloakHighlightStrength;

		bool					m_notifiedAfterModeActivation; // there is a delayed notification to the current nanosuit mode a fixed time after activation
		bool					m_modeTransitioning;
		bool					m_suitWasStressed;
		bool					m_reseting;
		bool					m_hasSilhouette;
		bool					m_suitDisruptor;
		bool					m_suitDeathEffectTriggered;
		bool					m_empBlastTriggered;

		bool					m_shouldChangeToArmourWhenShooting;
		bool					m_maxSuitEffectEnabled;
		bool					m_showingMaxSuitEffect;
		
		bool          m_allowedModes[eNanoSuitMode_Last];

		static const char* s_nanoSuitModeName[eNanoSuitMode_Last];
		static const char* s_nanoSuitMultiplayerMappedModeName[eNanoSuitMultiplayerMappedMode_Last];
};

#endif
