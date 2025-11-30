/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2009.
-------------------------------------------------------------------------
Description: Global Perk data
	- Uses flags and enums for cheap and efficient checking of perks
	- Perks will inevitably be spread all over the code base so keeping management of perks as simple as possible
-------------------------------------------------------------------------
History:
- 13:3:2009: Created by Ben Parbury

*************************************************************************/

#ifndef __PERK_H__
#define __PERK_H__

#include "NanoSuitDefs.h"
#include "AutoEnum.h"
#include "FrontEnd/ILoadingMessageProvider.h"

class CPlayer;
class CGameXmlParamReader;

#define PERKBIT(n) (1LL<<(n))

#define PERK_STRIKE_POINTER_DEPLOYMENT (1)
#define PERK_USE_SLOT_SYSTEM           (0)

//STRINGS AND BOOLS ARE NOT SAFE TYPES TO USE BELOW.
//DONT.

#define PERK_CVAR_LIST_INT(f) \
	f(perk_lockedPerksA) \
	f(perk_lockedPerksB) \
	/* Sonar vision / threat trails / cloak awareness */ \
	f(perk_particleTypesGenerateOnWho) \
	f(perk_particleTypesToHide) \
	/* Sniper countermeasures */ \
	f(perk_antiSniperEffect) \
	/* Stamp */ \
	f(perk_Stamp_enableForNormalJump) \
	f(perk_Stamp_enableForPowerJump) \
	f(perk_Stamp_enableForFalling) \
	/* FatalityBonus */ \
	f(perk_FatalityBonus_deathStreakRequired) \
	f(perk_FatalityBonus_killStreakToStop) \
	/* Alien Gunship */ \
	f(perk_alienGunship_debugInfo) \
	/* XP Bonus */ \
	f(perk_xpBonus_percentageIncrease_tierOne) \
	f(perk_xpBonus_percentageIncrease_tierTwo) \
	/* DO NOT ADD ANY MORE AFTER THIS ONE */ \
	f(perk_xpBonus_percentageIncrease_tierThree) \




#define PERK_CVAR_LIST_FLOAT(f) \
	/* Icons */ \
	f(perk_icon_pulse_time) \
	/* General */ \
	f(perk_tell_team_perk_available_delay) \
	/* Sonar vision / threat trails / cloak awareness */ \
	f(perk_particleBoneChoiceScale) \
	f(perk_particleBoneEmitterSpawnRadius) \
	/* Cloak awareness */ \
	f(perk_cloakAwareness_Range) \
	f(perk_cloakAwareness_TimeTillFlickerTierTwo) \
	f(perk_cloakAwareness_TimeTillFlickerTierThree) \
	f(perk_cloakAwareness_FlickerTime) \
	f(perk_cloakAwareness_TimeFromUncloakToKill) \
	/* Threat trails */ \
	f(perk_threatTrails_BulletRenderRange) \
	f(perk_threatTrails_BulletRenderTime) \
	f(perk_threatTrails_BulletThickness) \
	f(perk_threatTrails_BulletOpacity) \
	f(perk_threatTrails_BulletFadeStartTime) \
	f(perk_threatTrails_BulletSpeedScale) \
	f(perk_threatTrails_GrenadeRenderRange) \
	f(perk_threatTrails_GrenadeRenderRange_MaximumSP) \
	/* Sniper countermeasures */ \
	f(perk_antiSniperEffectDecreaseRate) \
	f(perk_antiSniperEffectIncreaseRate) \
	f(perk_antiSniperEnergyUseRate) \
	f(perk_antiSniperEnergyRechargeRate) \
	f(perk_antiSniperEnergyMinimum) \
	f(perk_antiSniperSwayMult) \
	f(perk_antiSniperScreenEffectAmount) \
	/* Weapons training*/ \
	f(perk_weaponProReloadSpeedScale) \
	f(perk_weaponProZoomTimeScale) \
	f(perk_weaponProSelectSpeedScale) \
	f(perk_weaponProReloadSpeedScale_Maximum) \
	f(perk_weaponProZoomTimeScale_Maximum) \
	f(perk_weaponProSelectSpeedScale_Maximum) \
	f(perk_weaponProSkillMaxTimeSinceReload) \
	/* Deflection */ \
	f(perk_deflection_damageMultiplier) \
	f(perk_deflection_damageMultiplier_Maximum) \
	f(perk_deflection_knockDownRecoveryScale) \
	f(perk_deflection_knockDownRecoveryScale_Maximum) \
	/* Chaff */ \
	f(perk_chaffRechargeTime) \
	f(perk_chaffSpread) \
	f(perk_chaffFOV) \
	/* Enhanced Visor */ \
	f(perk_EnhancedVisor_FlashBangScale) \
	f(perk_EnhancedVisor_NanoVisionEnergyCostScale) \
	f(perk_EnhancedVisor_EnemyTagTime) \
	/* Stamp */ \
	f(perk_Stamp_minDamage) \
	f(perk_Stamp_maxDamage) \
	f(perk_Stamp_minDamageSpeed) \
	f(perk_Stamp_maxDamageSpeed) \
	f(perk_Stamp_minRadius) \
	f(perk_Stamp_maxRadius) \
	f(perk_Stamp_hitScale_Maximum) \
	f(perk_Stamp_directHitDamage) \
	f(perk_Stamp_directFallSpeedIncrease) \
	f(perk_Stamp_fallspeed) \
	f(perk_Stamp_rechargeTime) \
	f(perk_Stamp_zeroMovementInputsTime_tier1) \
	f(perk_Stamp_zeroMovementInputsTime_tier3) \
	f(perk_Stamp_minAirTime) \
	f(perk_Stamp_minHeight) \
	f(perk_Stamp_birdOfPreyHeight) \
	/* TEAM PERK: suit boost */ \
	f(perk_teamSuitBoost_scaleEnergyUse) \
	f(perk_teamSuitBoost_timeUntilDeactivate) \
	f(perk_teamSuitBoost_damageScale) \
	f(perk_teamSuitBoost_weaponOverchargeDamageScale) \
  /* TEAM PERK: super radar */ \
	f(perk_teamRadar_timeUntilDeactivate) \
	/* Resistant */ \
	f(perk_FragResistant_damageMultiplier) \
	f(perk_FragResistant_suitLayerOverrideR) \
	f(perk_FragResistant_suitLayerOverrideG) \
	f(perk_FragResistant_suitLayerOverrideB) \
	f(perk_FragResistant_suitLayerOverrideTimer) \
	/* Proximity Alarm */	\
	f(perk_proximityAlarm_range) \
	f(perk_proximityAlarm_height) \
	f(perk_proximityAlarm_scanSpeedTierOne) \
	f(perk_proximityAlarm_scanSpeedTierTwo) \
	f(perk_proximityAlarm_scanSpeedTierThree) \
	f(perk_proximityAlarm_range_hunter) \
	f(perk_proximityAlarm_height_hunter) \
	f(perk_proximityAlarm_scanSpeed_hunter) \
	/* Silent Feet */ \
	f(perk_silentFeet_scaleFootstepSounds) \
	f(perk_silentFeet_killRange) \
	f(perk_silentFeet_scaleEnergyConsumption) \
	f(perk_silentFeet_scaleEnergyConsumption_Maximum) \
	/* Tracker */ \
	f(perk_tracker_maxDistanceToSpawn) \
	f(perk_tracker_maxDistanceToSpawnExtended) \
	f(perk_tracker_updateRate) \
	f(perk_tracker_individualUpdateRateTier1) \
	f(perk_tracker_individualUpdateRateTier3) \
	f(perk_tracker_individualMinDistMovedTier1) \
	f(perk_tracker_individualMinDistMovedTier3) \
  f(perk_tracker_lifetimeStrength) \
	f(perk_tracker_steepestSurfaceAngle) \
	f(perk_tracker_maxGroundHeight) \
	/* Mobility */ \
	f(perk_Mobility_movementSpeedMultiplier) \
	f(perk_Mobility_fireFromSprintTimeMultiplier) \
	/* Phantom */ \
	f(perk_Phantom_timeFromCloakToKill) \
	f(perk_Phantom_cloakSpeedBlendScale) \
	f(perk_Phantom_cloakDelay) \
	f(perk_Phantom_cloakSpeedBlendScale_Maximum) \
	f(perk_Phantom_cloakDelay_Maximum) \
	f(perk_Phantom_shootFromStealthShutdownTime) \
	/* Regen */ \
	f(perk_Regen_healthRechargeScale) \
	f(perk_Regen_energyRechargeScale) \
	f(perk_Regen_healthRechargeDelayScale) \
	f(perk_Regen_healthRechargeScale_Maximum) \
	f(perk_Regen_mercyTimeScale) \
	f(perk_Regen_mercyTimeScale_Maximum) \
	/* Armor Transfer */ \
	f(perk_ArmorTransfer_tier3RechargeFraction) \
	f(perk_ArmorTransfer_tier2RechargeFraction) \
	f(perk_ArmorTransfer_tier1RechargeFraction) \
	/* Extraction suit mode perks */ \
	f(perk_teamPowerReductionStealth_scaleEnergyUse) \
	f(perk_teamPowerReductionArmour_scaleEnergyUse) \
	f(perk_teamPowerReductionDefault_scaleEnergyUse) \
	/* ECM */ \
	f(perk_ECM_rangeTierOne) \
	f(perk_ECM_rangeTierTwo) \
	f(perk_ECM_rangeTierThree) \
	f(perk_ECM_blendDistance) \
	f(perk_ECM_height) \
	/* Detonation Delay */ \
	f(perk_DetonationDelay_explosionDelay) \
	f(perk_DetonationDelay_blindAmountMultiplier) \
	f(perk_DetonationDelay_blindLengthMultiplier) \
	f(perk_DetonationDelay_stunSlowdownMultiplier) \
	/* Dogtag */ \
	f(perk_Dogtag_teamPerkTimeScale) \
	/* Microwave Beam */ \
	f(perk_MapDeployment_timer) \
	/* Armor Efficiency */ \
	f(perk_ArmorEfficiency_scaleEnergyDrain) \
	f(perk_ArmorEfficiency_scaleMovementSpeed) \
	f(perk_ArmorEfficiency_scaleMeleeAbsorption) \
	f(perk_ArmorEfficiency_scaleEnergyDrain_Maximum) \
	f(perk_ArmorEfficiency_scaleMovementSpeed_Maximum) \
	f(perk_ArmorEfficiency_scaleMeleeAbsorption_Maximum) \
	/* Heavy armor */ \
	f(perk_HeavyArmor_energyHitAbsorption) \
	f(perk_HeavyArmor_fallDamageAbsorption) \
	f(perk_HeavyArmor_burnAbsorption) \
	f(perk_HeavyArmor_scaleMovementSpeed) \
	f(perk_HeavyArmor_energyHitAbsorption_Maximum) \
	f(perk_HeavyArmor_fallDamageAbsorption_Maximum) \
	f(perk_HeavyArmor_burnAbsorption_Maximum) \
	f(perk_HeavyArmor_scaleMovementSpeed_Maximum) \
	/* Alien Gunship */ \
	f(perk_alienGunship_roamingMaxSpeed) \
	f(perk_alienGunship_roamingMinSpeed) \
	f(perk_alienGunship_targettingMinSpeed) \
	f(perk_alienGunship_inOutSpeed) \
	f(perk_alienGunship_roamingDecelerationRange) \
	f(perk_alienGunship_enteringDecelerationRange) \
	f(perk_alienGunship_lookToNextTargetDistance) \
	f(perk_alienGunship_timeInLevel) \
	f(perk_alienGunship_maxDamage) \
	f(perk_alienGunship_targettingFOV) \
	f(perk_alienGunship_targetting2DRangeSq) \
	f(perk_alienGunship_optimum2DDistFromTarget) \
	f(perk_alienGunship_timeBetweenRaycasts) \
	f(perk_alienGunship_enemyIgnoreTime) \
	f(perk_alienGunship_spawnIgnoreTime) \
	f(perk_alienGunship_targetLockTime) \
	f(perk_alienGunship_targetCloakedSecondaryFireTime) \
	f(perk_alienGunship_secondaryFireWaitTime) \
	f(perk_alienGunship_turretMaxAngleDiffForFiring) \
	f(perk_alienGunship_turretLerpSpeed) \
	f(perk_alienGunship_targetLerpSpeed) \
	f(perk_alienGunship_idealWaypointAngleRange) \
	/* Nano Stregth */ \
	f(perk_nanoStrengthMaximum_throwScale) \
	f(perk_nanoStrengthMaximum_meleeScale) \
	/* Auto Armour */ \
	f(perk_autoArmour_disableTime) \
	f(perk_autoArmour_activationHealthFraction) \
	/* Endurance */ \
	f(perk_endurance_sprintEnergyConsumptionScale) \
	f(perk_endurance_sprintEnergyConsumptionScale_Maximum) \
	/* Rapid Fire */ \
	f(perk_rapidFire_timeBetweenShotsMultiplier_tierOne) \
	f(perk_rapidFire_timeBetweenShotsMultiplier_tierTwo) \
	f(perk_rapidFire_timeBetweenShotsMultiplier_tierThree) \
	f(perk_rapidFire_timeBetweenShotsMultiplier_Maximum) \
	f(perk_rapidFire_holdBreathEnergyConsumptionScale) \
	f(perk_rapidFire_holdBreathEnergyConsumptionScale_Maximum) \
	/* Energy Update */ \
	f(perk_energyUpdate_energyRechargeScale) \
	f(perk_energyUpdate_energyRechargeScale_Maximum) \
	f(perk_energyUpdate_alienInterferanceScale) \
	f(perk_energyUpdate_alienInterferanceScale_Maximum) \
	f(perk_energyUpdate_EMPProtection) \
	f(perk_energyUpdate_EMPProtection_Maximum) \
	/* Sensor Package */ \
	f(perk_sensorPackage_zoomScale) \
	f(perk_sensorPackage_zoomScale_Maximum) \
	f(perk_sensorPackage_radarRangeScale) \
	f(perk_sensorPackage_radarRangeScale_Maximum) \
	/* Point Fire Enhance */ \
	f(perk_PointFireEnhance_hipSpreadMultiplier_tierOne) \
	f(perk_PointFireEnhance_hipSpreadMultiplier_tierTwo) \
	f(perk_PointFireEnhance_hipSpreadMultiplier_tierThree) \
	/* Aim Enhance */ \
	f(perk_aimEnhance_sightRecoilMultiplier_tierOne) \
	f(perk_aimEnhance_sightRecoilMultiplier_tierTwo) \
	f(perk_aimEnhance_sightRecoilMultiplier_tierThree) \
	/* Scout */ \
	f(perk_scout_radarSweepDuration) \
	/* Heavy Weapon Pro */ \
	f(perk_heavyWeaponPro_MovementSpeedMultiplier) \
	f(perk_heavyWeaponPro_SandboxInteractionSpeedMultiplier) \
	/* Threat Awareness */ \
	f(perk_threatAwareness_currentlyTargetingTimer) \
	/* EMP Blast */ \
	f(perk_EMPBlast_WarningDelay) \
	f(perk_EMPBlast_Length) \
	/* Max Suit */ \
	f(perk_teamSuitBoost_MovementSpeedMultiplier) \
	/* Fatality bonus */ \
	f(perk_FatalityBonus_timeToStop)

#define INSTANCE_PERKS_INT(myName) int myName;
#define INSTANCE_PERKS_FLOAT(myName) float myName;

class CBasePerk;

enum EPerkValidFor
{
	ePerkValid_Invalid    = 0,
	ePerkValid_Disabled   = BIT(0),
	ePerkValid_Players    = BIT(1),
	ePerkValid_Rewards    = BIT(2),
	ePerkValid_FatalityBonus = BIT(3),
	ePerkValid_AllEnabled = ePerkValid_Disabled | ePerkValid_Players | ePerkValid_Rewards | ePerkValid_FatalityBonus,
	ePerkValid_AllValid   = ePerkValid_Players | ePerkValid_Rewards | ePerkValid_FatalityBonus,
};

enum EPerkCategory
{
	ePerkSlot_Agility,
	ePerkSlot_Combat,
	ePerkSlot_Infiltration,
	ePerkSlot_Tactical,
	ePerkSlot_Any,
	ePerkSlot_Reward,
	ePerkSlot_FatalityBonus,
	ePerkSlot_Last,
	ePerkSlot_NotInitialised = ePerkSlot_Last
};

#define PerkList(f)                         \
	f(ePerk_Stamp)                            \
	f(ePerk_Kick)															\
	f(ePerk_ArmorTransfer)                    \
	f(ePerk_Mobility)			                    \
	f(ePerk_WeaponPro)												\
	f(ePerk_SilentFeet)                       \
	f(ePerk_RapidFire)												\
	f(ePerk_ProximityAlarm)                   \
	f(ePerk_Phantom)                          \
	f(ePerk_EnhancedVisor)                    \
	f(ePerk_Tracker)                          \
	f(ePerk_ThreatAwareness)                  \
	f(ePerk_CloakAwareness)                   \
	f(ePerk_FragResistant)                    \
	f(ePerk_Deflection)                       \
	f(ePerk_Countermeasures)                  \
	f(ePerk_BlindSpot)												\
	f(ePerk_PointFireEnhance)									\
	f(ePerk_Regen)														\
	f(ePerk_HeavyArms)												\
	f(ePerk_DetonationDelay)									\
	f(ePerk_ECM)															\
	f(ePerk_ArmorEfficiency)									\
	f(ePerk_HeavyArmor)												\
	f(ePerk_Dogtag)														\
	f(ePerk_NanoStrength)											\
	f(ePerk_AutoArmour)												\
	f(ePerk_StealthKill)											\
	f(ePerk_Endurance)												\
	f(ePerk_EnergyUpgrade)										\
	f(ePerk_SensorPackage)										\
	f(ePerk_XPBonusArmor)											\
	f(ePerk_XPBonusStealth)										\
	f(ePerk_XPBonusPower)											\
	f(ePerk_AimEnhance)												\
	f(ePerk_Scout)														\
	f(ePerk_HeavyWeaponPro)										\
	/* Non-nanosuit Perks */									\
	f(ePerk_MaximumStealth)										\
	f(ePerk_MaximumSpeed)											\
	f(ePerk_NanosuitSensor)										\
	f(ePerk_MotorStabilisation)								\
	f(ePerk_WeightsTraining)									\
	f(ePerk_ReflexStimulusPack)								\
	f(ePerk_ElectromagneticVisor)							\
	f(ePerk_CarbonFibreBracers)								\
	f(ePerk_LightweightCombatVest)						\
	/* Rewards NOTE: ALL MUST GO AFTER TEAM SUPER RADAR */ \
	f(ePerk_TeamSuperRadar)                   \
	f(ePerk_TeamSuitBoost)                    \
	f(ePerk_FatalityBonus)										\
	f(ePerk_MicrowaveBeam)										\
	f(ePerk_AlienGunship)											\
	f(ePerk_EMPBlast)													\
	f(ePerk_Swarmer)													\

AUTOENUM_BUILDENUMWITHTYPE_WITHINVALID_WITHNUM(EPerks, PerkList, ePerk_Null, ePerk_Last);

#define PerkDataFlagList(f)                 \
	f(ePerkDataFlag_permanent)                \

struct SPerkData
{
private:
	char						m_nameBuffer[24];

public:
	int							m_flag;
	EPerkCategory		m_slot;
	EPerkValidFor		m_validity;
	CryFixedStringT<16>	m_class;
	uint8						m_forcedTiers;

	SPerkData();
	~SPerkData();
	void Init(const char * name);
	void SetAvailability(bool enable, EPerkCategory s);
	void SetDefault(bool enable);
	bool IsDefault() const;
	ILINE const char * GetIDName() const
	{
		return m_nameBuffer;
	}
	string GetShowOnScreenName() const;
	wstring GetShowOnScreenNameW() const;
	string GetDescription() const;

	AUTOENUM_BUILDFLAGS_WITHZERO(PerkDataFlagList, ePerkData_null);
	static const char * s_perkDataFlagNames[];
};

struct SPerkCategoryData
{
	const char * m_name;
	const char * m_colour;
	const char * m_colourName;
	ENanoSuitMultiplayerMappedMode m_nanosuitMode;
};

class CPerkManager : public ILoadingMessageProvider
{
	public:
	static const SPerkCategoryData	s_categoryList[ePerkSlot_Last];

	typedef void (* TReportPerkErrorMethod) (const char * message, const char * func, int lineNumber);

	CPerkManager(TReportPerkErrorMethod errorMethod = NULL);
	~CPerkManager();

	void										Init();

	struct SPerkVars
	{
		PERK_CVAR_LIST_INT(INSTANCE_PERKS_INT)
		PERK_CVAR_LIST_FLOAT(INSTANCE_PERKS_FLOAT)
	};
	
	ILINE uint64 GetLockedPerksBitfield()
	{
		return ((uint32) m_vars.perk_lockedPerksA) + (((uint64)(uint32)m_vars.perk_lockedPerksB) << 32);
	}

	// iteration
	unsigned int     Count( const EPerkValidFor valid_for );
	EPerks           Begin( const EPerkValidFor valid_for );
	ILINE EPerks     End(void) const	{		return ePerk_Last;	}
	EPerks           GetNextId( const EPerks id_flag, const EPerkValidFor valid_for );

	// Data access
	EPerks                  FindPerkNumberByName(const char * name);
	EPerkCategory						FindPerkCategoryByName(const char * name);
	const SPerkData*				GetPerkData( const EPerks id_flag );
	ILINE const SPerkData * GetPerkData(int num) { return GetPerkData((EPerks)num); }
	ENanoSuitMultiplayerMappedMode	GetPerkRequiredSuitMode(EPerks perk);

	void AddDefaultPerksToBitfield(uint64 &bitfield);

	bool IsTeamPerk(const EPerks perkId);

	void NetSerialize( TSerialize ser, EEntityAspects aspect, uint8 profile, int flags);
	
	static ILINE CPerkManager *		GetInstance()
	{
		CRY_ASSERT_MESSAGE (s_instance, "No CPerk instance... GetInstance() is about to return NULL");
		return s_instance;
	}

	ILINE const SPerkVars *	GetVars() const
	{
		return & m_vars;
	}

	int GetDefaultPerksCount()
	{
		return m_defaultPerksCount;
	}

	void AddDefaultPerk(EPerks perk)
	{
		m_defaultPerksCount++;
	}

	TReportPerkErrorMethod	ReportPerkError_Func;

	private:
	typedef Functor2<const CGameXmlParamReader *, const char *> ReadDataFunc;

	// checks
	EPerkValidFor           IsPerkAllowed( const EPerks id_flag );

	static void             CmdPerk(IConsoleCmdArgs* pCmdArgs);
	static void             CmdPerks(IConsoleCmdArgs* pCmdArgs);
	static void             CmdPerkTier(IConsoleCmdArgs* pCmdArgs);
	static void             CmdPerksClear(IConsoleCmdArgs* pCmdArgs);
	static void             CmdPerkUnlock(IConsoleCmdArgs* pCmdArgs);
	static void             CmdPerkLock(IConsoleCmdArgs* pCmdArgs);
	static void             CmdPerkLockUnlock(IConsoleCmdArgs* pCmdArgs, bool lockIt);
	void										RegisterPerkCommands();
	void										UnregisterPerkCommands();

	void										ReadData(const char* filename, ReadDataFunc func);
	void										ReadVars(const CGameXmlParamReader* reader, const char * filename);
	void										ReadInfo(const CGameXmlParamReader* reader, const char * filename);

	static CPerkManager *					s_instance;
	SPerkVars								m_vars;
	SPerkData								m_perkList[ePerk_Last];
	int											m_defaultPerksCount;
	
	CLoadingMessageProviderListNode		m_loadingMessageProviderListNode;

	int LookUpLoadingMessage(int getNum = -1, string * toHere = NULL) const;
	int GetNumMessagesProvided() const;
	string GetMessageNum(int num) const;

	void UnregisterAllPerkCvars();
	void RegisterAllPerkCvars();
};

class CPerkChoice
{
public:
	CPerkChoice(uint64 initialValue = 0);
	bool SetPerkActive(EPerks perkIndex, bool enable);
	int CountPerksActive() const;
	int CountDefaultPerks() const;
	int CountPerksOfTypeActive(EPerkCategory category) const;
	string GetListAsString() const;

	ILINE bool IsPerkBitActive(uint64 perkBit) const			{		return ((m_perkFlags & perkBit) == perkBit);			}
	ILINE bool IsPerkActive(EPerks perk) const						{		return IsPerkBitActive(PERKBIT(perk));						}
	ILINE uint64 GetBitfield() const											{		return m_perkFlags;																}
	ILINE void SetBitfield(uint64 newfield)								{		m_perkFlags = newfield;														}
	ILINE const uint64 * GetPointerToBitfield() const			{		return & m_perkFlags;															}
	ILINE uint64 * GetPointerToBitfield()									{		return & m_perkFlags;															}
	ILINE bool operator==(const CPerkChoice & perk)				{		return (m_perkFlags == perk.m_perkFlags);					}
	ILINE bool operator!=(const CPerkChoice & perk)				{		return (m_perkFlags != perk.m_perkFlags);					}

	void CopyFrom(const CPerkChoice & perk)								{		m_perkFlags = perk.m_perkFlags;	}

	ILINE void SetAllowed(bool a)													{		m_allowed = a; }
	ILINE bool IsAllowed()																{		return m_allowed; }

	static bool IsPerkActive(const uint64 perkBitfield, const EPerks perk)
	{
		uint64 perkBit = PERKBIT(perk);
		return (perkBitfield & perkBit) == perkBit;
	}

	static CBasePerk* AllocateInstance(CPlayer * player, EPerks perk);

	const static int k_maxPickedPerks = 8;
	const static int k_maxRewardPerks = 1;
	const static int k_maxPermaPerks = 8;
	const static int k_maxPerks = k_maxPickedPerks + k_maxPermaPerks + k_maxRewardPerks;

private:
	uint64 m_perkFlags;
	bool m_allowed;

	bool SetPerkActiveInternal(EPerks perkIndex, const bool enable);
};

#endif // __PERK_H__

