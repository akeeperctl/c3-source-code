/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios
-------------------------------------------------------------------------
History:
- 14:05:2010		Created by Steve Humphreys
*************************************************************************/

#pragma once

#ifndef __GAME_ACHIEVEMENTS_H__
#define __GAME_ACHIEVEMENTS_H__

#include "IGameFramework.h"
#include "GameRulesTypes.h"
#include "GameRulesModules/IGameRulesKillListener.h"
#include "../../DownloadMgr.h"
#include "HUD/HUDEventDispatcher.h"
#include "Network/Lobby/GameLobbyManager.h"

#include "StatsStructures.h"

//////////////////////////////////////////////////////////////////////////
// Achievements / Trophies
//	For now we assume that achievements are numbered sequentially on
//	both platforms, though potentially starting at different indices.
//	Since this depends on xlast etc it may be necessary to assign
//	an id per achievement for each platform later.
//////////////////////////////////////////////////////////////////////////

#if defined (XENON)
//The chosen way to include auto-generated XLast information (needs to link against XenonLauncher and GameDll)
#include "../../../XenonLauncher/XLast/Crysis3.spa.h"
static const int ACHIEVEMENT_STARTINDEX =  ACHIEVEMENT_SPACHIEVEMENT1;
#elif defined(PS3)
//PS3 starts are 1 because of the platinum trophy
static const int ACHIEVEMENT_STARTINDEX = 1;
#else
//Currently PC achievements are stubbed out in CryNetwork (Will need Origin/Blaze integration? )
static const int ACHIEVEMENT_STARTINDEX = 0;
#endif

#define C3Achievement(f) \
	f(eC3A_Tutorial) \
	f(eC3A_Jailbreak) \
	f(eC3A_Fields) \
	f(eC3A_Canyon) \
	f(eC3A_Swamp) \
	f(eC3A_River) \
	f(eC3A_Island) \
	f(eC3A_Cave) \
	f(eC3A_SPProg_Half_Veteran) \
	f(eC3A_SPProg_Half_Supersoldier) \
	f(eC3A_Complete_Campaign) \
	f(eC3A_SPProg_Veteran) \
	f(eC3A_SPProg_Supersoldier) \
	f(eC3A_SPFeature_PerkOfTheJob) \
	f(eC3A_SPFeature_Geared_Up) \
	f(eC3A_SPFeature_Suited_Up) \
	f(eC3A_SPFeature_Pro_Bow) \
	f(eC3A_SPFeature_Maximum_Strength) \
	f(eC3A_SPFeature_Hunter_Gatherer) \
	f(eC3A_SPFeature_Hacking) \
	f(eC3A_SPFeature_Ill_Have_That) \
	f(eC3A_SPFeature_Supercharge) \
	f(eC3A_SPFeature_Collector) \
	f(eC3A_SPLevel_BangForTheBuck) \
	f(eC3A_SPLevel_CanYouHearMe) \
	f(eC3A_SPLevel_Jailbreak_Rockets) \
	f(eC3A_SPLevel_Donut_Surf) \
	f(eC3A_SPLevel_Roadkill) \
	f(eC3A_SPLevel_Pingers) \
	f(eC3A_SPSkill_InsideJob) \
	f(eC3A_SPSkill_Post_Human) \
	f(eC3A_SPSkill_Arrow_Knee) \
	f(eC3A_SPSkill_Improviser) \
	f(eC3A_SPSkill_From_Behind) \
	f(eC3A_SPSkill_Stick_Around) \
	f(eC3A_SPSkill_Clever_Girl) \
	f(eC3A_SPSkill_Poltergeist) \
	f(eC3A_MP_Rising_Star) \
	f(eC3A_MP_Block_Party) \
	f(eC3A_MP_Odd_Job) \
	f(eC3A_MP_Lord_Of_The_Pings) \
	f(eC3A_MP_The_Specialist) \
	f(eC3A_MP_Bird_Of_Prey) \
	f(eC3A_MP_Going_Commando) \
	f(eC3A_MP_Hit_Me_Baby_One_More_Time) \
	f(eC3A_MP_Rudely_Interrupted) \
	f(eC3A_MP_No_More_Merry_Men) \
	f(eC3A_MP_Would_You_Kindly) \
	f(eC3A_MP_20_Metre_High_Club) \
	f(eC3A_MP_Kicking_Off_The_Training_Wheels) \


AUTOENUM_BUILDENUMWITHTYPE_WITHNUM(ECrysis3Achievement, C3Achievement, eC3A_NumAchievements);

struct IActor;

class CGameAchievements : public IGameRulesKillListener, public IGameFrameworkListener,	public IHUDEventListener, public IRankedGameListener, public SGameRulesListener
{
public:
	CGameAchievements();
	virtual ~CGameAchievements();

	bool GiveAchievement(int achievement);
	
	void PlayerThrewObject(const EntityId objectId, const bool ai);
	void PlayerKickedObject(const EntityId objectId);

	void AddHUDEventListeners();
	void RemoveHUDEventListeners();

	bool AttemptQueueNonDetectedKill(const EIntPersistantStats killStat);

	void Update(const float frameTime);

	//IGameFrameworkListener
	virtual void OnPostUpdate(float fDeltaTime) {};
	virtual void OnSaveGame(ISaveGame* pSaveGame) {};
	virtual void OnLoadGame(ILoadGame* pLoadGame) {};
	virtual void OnLevelEnd(const char* nextLevel) {};
	virtual void OnActionEvent(const SActionEvent& event);
	//IGameFrameworkListener

	// IGameRulesKillListener
	virtual void OnEntityKilledEarly(const HitInfo &hitInfo) {};
	virtual void OnEntityKilled(const HitInfo &hitInfo);
	// ~IGameRulesKillListener

	//IHUDEventListener
	virtual void OnHUDEvent(const SHUDEvent& event);
	//~IHUDEventListener

	//IRankedGameListener
	virtual void SetRankedGame(const bool rankedGame);
	//~IRankedGameListener

	// SGameRulesListener
	virtual void GameOver(EGameOverType localWinner, bool isClientSpectator);
	// ~SGameRulesListener

protected:
	enum EClientKillTypes
	{
		eCKT_PrimaryWeapon			= BIT(0),
		eCKT_SecondaryWeapon		= BIT(1),
		eCKT_ExplosiveWeapon		= BIT(2),
		eCKT_StealthKill				= BIT(3),
		eCKT_PickAndThrow				= BIT(4),
		eCKT_Stamp							= BIT(5),
	};

	enum ECategorisedHitType
	{
		eCHT_Collision,
		eCHT_Bullet,
		eCHT_Grenade,
		eCHT_Stamp,
		eCHT_StealthKill,
		eCHT_PickAndThrow,
		eCHT_PingerRipOut,
		eCHT_Other,
	};

	struct SNonDetectedKill
	{
		enum
		{
			MaxCount = 16,
		};

		SNonDetectedKill( const EIntPersistantStats killStat, const float timeOut )
			: m_killStat(killStat)
			, m_timeOut(timeOut)
		{

		}

		EIntPersistantStats m_killStat;
		float               m_timeOut;
	};

	ECategorisedHitType CategoriseHit(int hitType);
	ILINE bool AllowAchievement();

	void CheckObjectThrownCollisionKill(const ECategorisedHitType hitCategory, const HitInfo& hitInfo);
	void CheckSuperChargedKill(IActor* pShooterActor);
	void CheckEnvironmentKillStrike(const HitInfo& hitInfo, const bool specialCollisionKill);
	void CheckBangForTheBuckKill(const IActor* pTarget, const uint16 projectileClassId);

	bool WeaponIsObjectThrownByPlayer(const EntityId weaponId) const;
	bool WeaponIsObjectKickedByPlayer(const EntityId weaponId) const;

	static void GiveAchievementCb( CryLobbyTaskID taskID, uint32 playerID, uint32 awardID, ECryLobbyError error, bool alreadyAwarded, void* pArg );

	// track some things for detecting certain achievements.
	//	NB: DO NOT SERIALIZE... potential for cheating:
	//	- player throws object
	//	- saves
	//	- on load object kills enemy
	//	- repeated loading = achievement
	EntityId m_lastPlayerThrownObject;
	CTimeValue m_lastPlayerThrownTime;

	// Kicked objects
	EntityId m_lastPlayerKickedObject;
	CTimeValue m_lastPlayerKickTime;

	// Supercharge tracking
	int m_superChargeCounter;
	int m_currentSuperChargeKillCount;

	// Environment kills
	EntityId m_lastKillWeaponId;
	int m_environmentKillStrike;

	// Non detected kills queue (SP only)
	CryFixedArray<SNonDetectedKill, SNonDetectedKill::MaxCount> m_nonDetectedKillsQueue;

	// bullet types
	int m_HMGHitType;
	int m_gaussBulletHitType;

	uint8 m_KillTypeFlags;

	// 'Bang for the Buck'
	IEntityClass*  m_pDeerAntlerClass;
	uint16         m_explosiveArrowClass;
	uint16         m_airburstArrowClass;

	bool m_allowAchievements;
};

#endif // __GAME_ACHIEVEMENTS_H__
