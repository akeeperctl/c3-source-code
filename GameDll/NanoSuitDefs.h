/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2008.
-------------------------------------------------------------------------
$Id:$
$DateTime$
Description:  Common definitions for the Nanosuit v2 
-------------------------------------------------------------------------
History:
- 3-3-2008: Created by Benito G.R.
-21-10-2009: Updated for new suit design energy management

*************************************************************************/

#pragma once

#ifndef _NANOSUIT_DEFS_H_
#define _NANOSUIT_DEFS_H_

#if defined(GAME_IS_HF2)
#define SUPPORT_NANOSUIT 0
#else
#define SUPPORT_NANOSUIT 1
#endif

struct SActorStats;

//value for flagging different nanosuit super type. 
//type is basically a classification which specifies different parameter xml to use
//and may give seperate special abilities
enum ENanoSuitType
{
	eNanoSuitType_Invalid = -1,
	eNanoSuitType_Standard = 0,			// Regular nanosuit
	eNanoSuitType_Hunter,						// Hunter nanosuit used by MP Hunter (Gladiator) gamemode
	eNanoSuitType_LastNanoSuit,			// Must stay after all actual nanosuits - used for array bounds
	eNanoSuitType_None = eNanoSuitType_LastNanoSuit,
	eNanoSuitType_Num
};

enum ENanoSuitMode
{
	eNanoSuitMode_Invalid = -1,
	eNanoSuitMode_Default = 0,
	eNanoSuitMode_Armor,
	eNanoSuitMode_Stealth,
	eNanoSuitMode_Last
};

enum ENanoSuitMultiplayerMappedMode
{
	eNanoSuitMultiplayerMappedMode_Invalid = -1,
	eNanoSuitMultiplayerMappedMode_Power	= 0,
	eNanoSuitMultiplayerMappedMode_Armor,
	eNanoSuitMultiplayerMappedMode_Stealth,
	eNanoSuitMultiplayerMappedMode_Tactical,
	eNanoSuitMultiplayerMappedMode_Last
};

enum ENanoSuitState
{
	eNanoSuitState_Normal						= 0,
	eNanoSuitState_Disabled,				
};

enum ENanoSuitFlags
{
	eNanoSuitFlag_VisorOn						= BIT(0),
	eNanoSuitFlag_CloakOn						= BIT(1),
	eNanoSuitFlag_ForceDecloak			= BIT(2),
	eNanoSuitFlag_DisableSprint			= BIT(3),
	eNanoSuitFlag_Decloaking				= BIT(4),
	eNanoSuitFlag_Cloaking				  = BIT(5),
	eNanoSuitFlag_Cloaked					  = BIT(6),
	eNanoSuitFlag_ArmourBroken			= BIT(7),
	eNanoSuitFlag_AutoArmour				= BIT(8),
	eNanoSuitFlag_TemporaryDecloak	= BIT(9),
	eNanoSuitFlag_EnteredDefaultStateDueToNoEnergy = BIT(10),
	//Need to change network policy in CPlayer::NetSerialize_NanoSuitSetting() if we get past BIT(15)
};

enum ENanoSuitEvent
{
	eNanoSuitEvent_SHOT = 0,
	eNanoSuitEvent_HIT,
	eNanoSuitEvent_EXPLOSION,
	eNanoSuitEvent_SCANNED,
	eNanoSuitEvent_EMP_DISCHARGE,
	eNanoSuitEvent_DISABLE_SUIT,
	eNanoSuitEvent_REBOOT_SUIT,
	eNanoSuitEvent_POWER_GRAB,
	eNanoSuitEvent_POWER_THROW,
	eNanoSuitEvent_MELEE,
	eNanoSuitEvent_MELEE_HIT,
	eNanoSuitEvent_ACTION,
	eNanoSuitEvent_POWERJUMP,
	eNanoSuitEvent_SLIDE_ACTIVE,
	eNanoSuitEvent_ENEMY_RAMMING_RUN,
	eNanoSuitEvent_ENEMY_RAMMING_JUMP,
	eNanoSuitEvent_ENEMY_RAMMING_SLIDE,
	eNanoSuitEvent_ENERGY_LEECH,
	eNanoSuitEvent_KVOLT_CHARGE,
	eNanoSuitEvent_ENERGY_DRAIN,
	eNanoSuitEvent_ONAFTER_MODE_ACTIVATION,
	eNanoSuitEvent_CLOAK_INTERFERENCE,
	eNanoSuitEvent_SUIT_CLIENTSTARTUP,
	eNanoSuitEvent_CLOAKAWARENESS,
	eNanoSuitEvent_KNOCKDOWN,
	eNanoSuitEvent_OVERRIDELAYERPARAMS,
	eNanoSuitEvent_PERK_STAMP,
  eNanoSuitEvent_DEATH,
	eNanoSuitEvent_ADD_ENERGY,
	eNanoSuitEvent_ARMOR_DRAINED,
	eNanoSuitEvent_ARMOR_TAKE_DAMAGE,
	eNanoSuitEvent_KICK,
	eNanoSuitEvent_EMP_BLAST,
	eNanoSuitEvent_SUPERCHARGE,
	eNanoSuitEvent_LAST
};

enum ENanoSuitParamFlags
{
	// if you are stealthed, this will restore the cloak after the inteference.
	// UNLESS: armour mode was selected in between.
	eNanoSuitParamFlags_RESTORE_CLOAK = BIT(1),
};

struct SNanoSuitEvent
{
	SNanoSuitEvent():
	sParam(NULL),
	fParam(0.0f),
	bParam(false),
	nParam(0)
	{
	
	}

	ENanoSuitEvent event;
	bool  bParam;
	int		nParam;
	float	fParam;
	Vec3	vParam;
	const char* sParam;
};

struct SNanoSuitEnergyParams
{
	SNanoSuitEnergyParams()
		: maximumEnergy(100.0f)
		, minEnergyRecharge(15.0f)
		, disableTime(5.0f)
		, regenerationDelay(0.0f)
		, regenerationRate(0.0f)
		, consumptionRateMin(0.0f)
		, consumptionRateMax(0.0f)
		, maxSpeedReferenceForConsumption(0.0f)
		, speedToConsumptionRateCurve(1.0f)
		, ironsightStabilizationRate(10.0f)
		, nanoVisionRate(0.0f)
		, collectEnergyAmount(10.0f)
	{

	}

	void GetMemoryStatistics(ICrySizer* s) {};

	float maximumEnergy;						//Main energy reserve 
	float minEnergyRecharge;				//Minimum amount of energy to be recharged after disabled (so the suit can be used again)
	float disableTime;							//Default disable time

	float regenerationDelay;
	float regenerationRate;

	float consumptionRateMin;
	float consumptionRateMax;
	float maxSpeedReferenceForConsumption;
	float speedToConsumptionRateCurve;

	float ironsightStabilizationRate;
	float nanoVisionRate;

	float collectEnergyAmount;
};


struct SNanoSuitEnergy
{

	struct SUpdateContext
	{
		SUpdateContext(float _frameTime, float _movementSpeed, float _rechargeScale, float _nanoVisionCostScale, float _holdBreathConsumptionScale, ENanoSuitState _state, ENanoSuitMode _mode, bool _sprinting, bool _sliding, bool _isIronSightStable, bool _inAir, bool _inNanoVision)
			: frameTime(_frameTime)
			, movementSpeed(_movementSpeed)
			, rechargeRateScale(_rechargeScale)
			, nanoVisionCostScale(_nanoVisionCostScale)
			, holdBreathConsumptionScale(_holdBreathConsumptionScale)
			, suitState(_state)
			, suitMode(_mode)
			, sprinting(_sprinting)
			, sliding(_sliding)
			, isIronSightStable(_isIronSightStable)
			, inAir(_inAir)
			, inNanoVision(_inNanoVision)
		{

		}

		float frameTime;
		float movementSpeed;
		float rechargeRateScale;
		float nanoVisionCostScale;
		float holdBreathConsumptionScale;
		ENanoSuitState suitState;
		ENanoSuitMode suitMode;
		bool sprinting;
		bool sliding;
		bool isIronSightStable;
		bool inAir;
		bool inNanoVision;
	};

	SNanoSuitEnergy()
	{
		Reset();
	}

	void Reset()
	{
		m_currentEnergy = m_baseParams.maximumEnergy;
		m_consumptionRateMin = m_baseParams.consumptionRateMin;
		m_consumptionRateMax = m_baseParams.consumptionRateMax;
		m_maxSpeedReferenceForConsumption = m_baseParams.maxSpeedReferenceForConsumption;
		m_speedToConsumptionRateCurve = m_baseParams.speedToConsumptionRateCurve;
		m_desiredRegenerationDelay = m_baseParams.regenerationDelay;
		m_currentRegenerationDelay = m_baseParams.regenerationDelay;

		m_dynamicEnergyImmediate = 0.0f;
		m_dynamicEnergyImmediateNoNetSync = 0.0f;
		m_dynamicScaleEnergy = 1.0f;		
		m_disabledTimeOut = 0.0f;
		m_recharging = false;
		m_isPermanentlyDisabled = false;
		m_lastSuitState = eNanoSuitState_Normal;
	}

	ILINE float Get() const { return m_currentEnergy; };
	ILINE float GetMaxEnergy() const { return m_baseParams.maximumEnergy; }
	ILINE void	SetBaseParameters(const SNanoSuitEnergyParams& params) { m_baseParams = params; }
	ILINE void	AddImmediateConsumption(const float energyCost, const bool networkSyncThis = false) { m_dynamicEnergyImmediate += energyCost; if (!networkSyncThis) { m_dynamicEnergyImmediateNoNetSync += energyCost; } };
	ILINE float	GetImmediateConsumptionToBeNetworkSynced() { return (m_dynamicEnergyImmediate - m_dynamicEnergyImmediateNoNetSync); };
	ILINE float GetImmediateConsumption() const { return m_dynamicEnergyImmediate; }
	ILINE void	ScaleEnergyUse(float scale) { m_dynamicScaleEnergy *= scale; };

	ILINE float GetMinEnergyRecharge() const { return m_baseParams.minEnergyRecharge; }
	ILINE float GetDefaultDisableTime() const { return m_baseParams.disableTime; }
	ILINE void ResetDisableTimeOut() { m_disabledTimeOut = 0.f; }

	ILINE void	SetCurrentEnergy(float energy, bool bResetConsumptionTime)
	{
		if (bResetConsumptionTime && (m_currentEnergy > energy))
		{
			m_lastConsumptionTime = gEnv->pTimer->GetFrameStartTime();
		}
		m_currentEnergy = energy;
	}
	
	ILINE bool  IsReadyToBeUsed() const { return ((m_disabledTimeOut <= 0.0f) && !m_isPermanentlyDisabled && (m_currentEnergy >= m_baseParams.minEnergyRecharge)); }
	ILINE bool	IsRebooting() const { return (m_disabledTimeOut <= 0.0f) && !m_isPermanentlyDisabled && (m_currentEnergy < m_baseParams.minEnergyRecharge); }
	ILINE bool	IsRecharging() const { return m_recharging; }

	void	PatchModeModifiers(const SNanoSuitEnergyParams& mods);
	void	ForceRechargeTime(float fTime);
	void  RestoreToDefaultModifiers();
	void  OnDisabled( bool isPermanent = false, bool isDefaultTime = true, float time = 0 );
	void  OnRebooted();

	void	Update(const SUpdateContext& updateContext);

	void	Serialize(TSerialize ser, int index);

	ILINE float GetMaxConsumptionRate() const { return m_consumptionRateMax; }

	void  ForceApplyEnergyDrain();

private:

	void	UpdateNormal(const SUpdateContext& updateContext);
	void  UpdateDisabled(const SUpdateContext& updateContext);
	float GetEnergyRecharge(const SUpdateContext& updateContext);


	void ClearFrameValues()
	{
		m_dynamicEnergyImmediate = 0.0f;
		m_dynamicEnergyImmediateNoNetSync = 0.0f;
		m_dynamicScaleEnergy = 1.0f;
	}

	float GetFrameConsumption(const SUpdateContext& updateContext) const;

	float m_currentEnergy; 
	
	float m_consumptionRateMin;
	float m_consumptionRateMax;
	float m_maxSpeedReferenceForConsumption;
	float m_speedToConsumptionRateCurve;

	float m_dynamicEnergyImmediate;
	float m_dynamicEnergyImmediateNoNetSync;
	float m_dynamicScaleEnergy;

	float m_disabledTimeOut;
	float m_desiredRegenerationDelay;
	float m_currentRegenerationDelay;
	bool m_recharging;
	bool m_isPermanentlyDisabled;
	ENanoSuitState m_lastSuitState;
	CTimeValue m_lastConsumptionTime;

	SNanoSuitEnergyParams	m_baseParams;
};

//Parameters that might affect player abilities here
struct SNanoSuitProperties
{
	struct SProjectileGenericFloatValue
	{
		SProjectileGenericFloatValue() 
			: projectileClassId(~uint16(0))
			, value(0.f) {};

		SProjectileGenericFloatValue(uint16 classId, float val) 
			: projectileClassId(classId)
			, value(val) {};

		bool operator == (const SProjectileGenericFloatValue& compare) const
		{
			return projectileClassId == compare.projectileClassId;
		}

		bool operator < (const SProjectileGenericFloatValue& compare) const
		{
			return projectileClassId < compare.projectileClassId;
		}

		uint16 projectileClassId;
		float value;
	};

	typedef SProjectileGenericFloatValue SProjectileEnergyCostPerHit;

	typedef std::vector<SProjectileEnergyCostPerHit> TProjectileEnergyCostPerHit;

	SNanoSuitProperties()
	{
		Reset();
	}

	void Reset()
	{
		speedScale = 1.0f;
		sprintSpeedScale = 1.0f;
		strafeSpeedScale = 1.0f;
		crouchSpeedScale = 1.0f;
		rotationSpeedScale = 1.0f;
		superJumpScale = 1.0f;
		meleeStrengthScale = 1.0f;
		meleeStrengthVehicleScale = 1.0f;
		meleeDamageScale = 1.0f;
		throwStrengthScale = 1.0f;
		noiseSupression = 0.0f;
		damageAbsorptionBase = 0.0f;
		damageAbsorptionMelee = 0.0f;
		hitReactionAbsorption = 0.0f;
		camouflage = 0.0f;
		aiClassThreat = 0.0f;
		stealthPenaltyTimeout = 0.f;
	}

	void GetMemoryStatistics(ICrySizer* s) {};
	void Serialize(TSerialize ser);

	TProjectileEnergyCostPerHit projectileEnergyCostPerHit;

	float speedScale;
	float sprintSpeedScale;
	float strafeSpeedScale;
	float crouchSpeedScale;
	float rotationSpeedScale;
	float superJumpScale;
	float meleeStrengthScale;
	float meleeStrengthVehicleScale;
	float meleeDamageScale;
	float throwStrengthScale;
	float noiseSupression;
	float damageAbsorptionBase;
	float damageAbsorptionMelee;
	float hitReactionAbsorption;
	float camouflage;
	float aiClassThreat;
	float stealthPenaltyTimeout;
};

enum ENanoSuitEnergyBar
{
	eNEB_Current = -1,
	eNEB_Default,
	eNEB_Stealth,
	eNEB_NumEnergyBars,
};

#include "ISerialize.h"
struct SNanoSuitGameParameters
{
	SNanoSuitGameParameters()
	{
		Reset();
	}

	void Reset()
	{
		m_props.Reset();
		m_isMenuOpen = false;

		m_mode = eNanoSuitMode_Invalid;
		m_state = eNanoSuitState_Normal;
		m_suitFlags = 0;

		m_currentEnergyBar = eNEB_Default;
		for (int i = 0; i < eNEB_NumEnergyBars; ++ i)
		{
			m_energy[i].Reset();
		}
	}

	void ApplyGameParametersMods(const SNanoSuitProperties& mod);
	void RestoreDefaultParameters() { m_props = m_propsBase; }
	void SetBaseGameParameters(const SNanoSuitProperties& baseParams) { m_propsBase = baseParams; };

	void GetMemoryStatistics(ICrySizer* s) const {};

	ILINE const SNanoSuitProperties& GetProps() const { return (m_state != eNanoSuitState_Disabled) ? m_props : m_propsBase; }
	ILINE const SNanoSuitProperties& GetModePropsWhenDisabled() const { return m_props; }

	ILINE ENanoSuitMode GetMode() const { return m_mode; }
	ENanoSuitMultiplayerMappedMode GetMultiplayerMappedMode() const;

	ILINE bool IsSuitFlagSet(ENanoSuitFlags flag) const { return ((m_suitFlags & flag) != 0); }
	ILINE void SetSuitFlag(ENanoSuitFlags flag) { m_suitFlags |= flag; }
	ILINE void ClearSuitFlag(ENanoSuitFlags flag) { m_suitFlags &= ~flag; }
	ILINE uint16 GetSuitFlags() const { return m_suitFlags; }
	ILINE void NetSetFlags(uint16 netFlags) { m_suitFlags = netFlags; }

	ILINE bool IsCloakEnabled() const { return IsSuitFlagSet(eNanoSuitFlag_CloakOn); }
	ILINE void SetCloaked(bool set) 
	{ 
		if (set)
			SetSuitFlag(eNanoSuitFlag_CloakOn);
		else
			ClearSuitFlag(eNanoSuitFlag_CloakOn);
	};

	ILINE bool IsStateNormal() const { return (m_state == eNanoSuitState_Normal); }
	ILINE bool IsStateDisabled() const { return (m_state == eNanoSuitState_Disabled); }

	ILINE void SetState(ENanoSuitState state) { m_state = state; }
	ILINE ENanoSuitState GetState() const { return m_state; }

	ILINE const SNanoSuitEnergy& GetEnergy() const { return m_energy[m_currentEnergyBar]; }
	ILINE SNanoSuitEnergy& GetEnergy() { return m_energy[m_currentEnergyBar]; }
	ILINE SNanoSuitEnergy& GetSpecificEnergy(ENanoSuitEnergyBar energyBar) { return m_energy[energyBar]; }
	ILINE const SNanoSuitEnergy& GetSpecificEnergy(ENanoSuitEnergyBar energyBar) const { return m_energy[energyBar]; }
	ILINE float GetSpecificEnergyAmount(ENanoSuitEnergyBar energyBar) const { return m_energy[energyBar].Get(); }
	
	ILINE float GetSoundParamValue() const { return static_cast<float>(m_mode + 1) + ( 0.5f ); }	

	ILINE bool GetIsMenuOpen() const { return m_isMenuOpen; }
	ILINE void SetSuitMenuOpenStatus(bool IsOpen) { m_isMenuOpen = IsOpen; }

	static const char* ModeToAnimStringParam(ENanoSuitMode in_mode);

	void Serialize( TSerialize ser );

	ILINE void SetEnergyBar(ENanoSuitEnergyBar energyBar) { m_currentEnergyBar = energyBar; }
	ILINE ENanoSuitEnergyBar GetCurrentEnergyBar() const { return m_currentEnergyBar; }

private:
	friend class CNanoSuit;
	friend class CNanoSuitParams;
	SNanoSuitProperties m_props;

	ENanoSuitMode		m_mode;
	ENanoSuitState	m_state;
	SNanoSuitEnergy		m_energy[eNEB_NumEnergyBars];
	
	SNanoSuitProperties m_propsBase;

	ENanoSuitEnergyBar m_currentEnergyBar;

	uint16			m_suitFlags;
	bool				m_isMenuOpen;
};

#if SUPPORT_NANOSUIT

enum ENanoSuitDisableState
{
	eNanoSuitDisableState_Default = 0,
	eNanoSuitDisableState_ArmorDamaged,
	eNanoSuitDisableState_UnCloak,
	eNanoSuitDisableState_SuitDisruptor,
	eNanoSuitDisableState_Last,
};

class CNanoSuit;

struct INanoMode
{
	virtual	~INanoMode(){}
	virtual void Release() = 0;
	
	virtual void Reset() = 0;
	virtual void Activate(bool activate) = 0;
	virtual void Update(float frameTime) = 0;
	virtual void ProcessEvent(const SNanoSuitEvent& event) = 0;
	virtual ENanoSuitDisableState GetDesiredDisableState() const = 0; 

	virtual void GetMemoryUsage(ICrySizer* s) const= 0;

	virtual ENanoSuitMode GetType() const = 0;
};

#endif // SUPPORT_NANOSUIT

#endif
