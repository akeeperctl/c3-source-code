#ifndef _ALIEN_BOSS_DEFS_H_
#define _ALIEN_BOSS_DEFS_H_

#include <ICryMannequin.h>
#include <ICryMannequinUserParams.h>

#if !defined(_RELEASE)
	#define ALIEN_BOSS_DEBUG_ENABLED 1
#else
	#define ALIEN_BOSS_DEBUG_ENABLED 0
#endif

#define MAN_ALIENBOSS_FRAGMENTS( x ) \
	x( Motion_Combat ) \
	x( Detail_Breathing ) \
	x( Detail_Mouth ) \
	x( DrillHead_Idle ) \
	x( DrillHead_Fire ) \
	x( DrillHead_SpinIdle) \
	x( DrillHead_SpinDamaged ) \
	x( DrillHead_WeakspotDamaged ) \
	x( Damage_Reaction ) \
	x( Ping ) \
	x( Taunt ) \
	x( PreCombat_Waiting ) \
	x( PreCombat_Start ) \
	x( PreCombat_Return ) \
	x( Look ) \
	x( PlayerFight_Start) \
	x( PlayerFight_Succeeded ) \
	x( Melee_Sweep ) \
	x( Melee_Stomp ) \
	x( Melee_Stomp_Outerring )

#define MAN_ALIENBOSS_TAGS( x ) \
	x( Stage1 ) \
	x( Stage2 ) \
	x( Stage3 ) \
	x( IdleBreak ) \
	x( TopDrillCoolingDown )

#define MAN_ALIENBOSS_TAGGROUPS( x ) \
	x( HealthStages )

#define MAN_ALIENBOSS_SCOPES( x ) \
	x( FullBody3P ) \
	x( Detail ) \
	x( DrillArmLeft ) \
	x( DrillWeaponLeft ) \
	x( DrillArmUp ) \
	x( DrillWeaponUp ) \
	x( DrillArmRight ) \
	x( DrillWeaponRight )

#define MAN_ALIENBOSS_CONTEXTS( x ) \
	x ( Char3P )

#define MAN_DRILLHEADS_FRAGMENT_TAGS( x ) \
	x ( right ) \
	x ( left ) \
	x ( up ) \
	x ( machinegun ) \
	x ( lightningbolt ) \
	x ( plasma )

#define MAN_ALIENBOSS_FRAGMENT_TAGS( x ) \
	x ( DrillHead_Idle, MAN_DRILLHEADS_FRAGMENT_TAGS, MANNEQUIN_USER_PARAMS__EMPTY_LIST ) \
	x ( DrillHead_Fire, MAN_DRILLHEADS_FRAGMENT_TAGS, MANNEQUIN_USER_PARAMS__EMPTY_LIST ) \
	x ( DrillHead_SpinIdle, MAN_DRILLHEADS_FRAGMENT_TAGS, MANNEQUIN_USER_PARAMS__EMPTY_LIST ) \
	x ( DrillHead_SpinDamaged, MAN_DRILLHEADS_FRAGMENT_TAGS, MANNEQUIN_USER_PARAMS__EMPTY_LIST ) \
	x ( DrillHead_WeakspotDamaged, MAN_DRILLHEADS_FRAGMENT_TAGS, MANNEQUIN_USER_PARAMS__EMPTY_LIST )

MANNEQUIN_USER_PARAMS( SMannequinAlienBossParams, MAN_ALIENBOSS_FRAGMENTS, MAN_ALIENBOSS_TAGS, MAN_ALIENBOSS_TAGGROUPS, MAN_ALIENBOSS_SCOPES, MAN_ALIENBOSS_CONTEXTS, MAN_ALIENBOSS_FRAGMENT_TAGS );

#define ALIEN_BOSS_PLAYERENSLAVE_ADB	"Animations/Mannequin/ADB/playerEnslaveByAlienBossAnims1P.adb"

//////////////////////////////////////////////////////////////////////////

enum EAlienBossDrillHead
{
	eDrillHead_Left = 0,
	eDrillHead_Right,
	eDrillHead_Upper,
	eDrillHead_Count
};


enum EAlienBossDrillHeadMannequinState
{
	eDrillHeadState_Invalid = -1,
	eDrillHeadState_Idle = 0,
	eDrillHeadState_IdleDamaged,
	eDrillHeadState_Fire,
	eDrillHeadState_Count
};

enum EAlienBossStages
{
	eAlienBossStage_01 = 0,
	eAlienBossStage_02,
	eAlienBossStage_03,
	eAlienBossStage_Count
};

struct SAlienBossMovementConfig
{
	SAlienBossMovementConfig()
		: m_minDeviationAngle(DEG2RAD(15.0f))
		, m_angleCompensationDisabled(DEG2RAD(5.0f))
		, m_deviationTimeThreshold(0.5f)
		, m_turnSpeed(DEG2RAD(15.0f))
		, m_turnAcceleration(DEG2RAD(30.0f))
		, m_turnDeceleration(DEG2RAD(-20.0f))
	{

	}

	float m_minDeviationAngle;
	float m_angleCompensationDisabled;
	float m_deviationTimeThreshold;
	float m_turnSpeed;
	float m_turnAcceleration;
	float m_turnDeceleration;
};

struct SAlienBossWeaponConfig
{
	enum
	{
		MaxFireModes = 3,
	};

	enum EFireModeType
	{
		eFireMode_Rapid = 0,
		eFireMode_Charge
	};

	struct SFireModeInfo
	{
		SFireModeInfo()
			: m_type(eFireMode_Rapid)
			, m_startFireDelay(0.5f)
			, m_shotTime(3.0f)
		{

		}

		string m_name;
		EFireModeType m_type;
		float  m_startFireDelay;
		float  m_shotTime;
	};

	SAlienBossWeaponConfig()
		: m_pClass(NULL)
	{
		
	}

	IEntityClass* m_pClass;
	CryFixedArray<SFireModeInfo, MaxFireModes>	m_fireModes;
};

struct SAlienBossFireCommand
{
	uint32			m_fireMode;
	float				m_fireTime;
	uint32			m_numberOfShots;
	float				m_accuracy;
};

#endif //_ALIEN_BOSS_DEFS_H_