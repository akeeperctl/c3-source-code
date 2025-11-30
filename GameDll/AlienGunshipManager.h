/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2010.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Manager to control the alien gunship team perk

-------------------------------------------------------------------------
History:
- 17/05/2010 : Created by Claire Allan

*************************************************************************/

#ifndef __ALIENGUNSHIP_MANAGER_H__
#define __ALIENGUNSHIP_MANAGER_H__

#if _MSC_VER > 1000
# pragma once
#endif

#include <CryFixedArray.h>
#include "PerkManager.h"
#include "Audio/AudioSignalPlayer.h"
#include "GameRulesModules/IGameRulesRevivedListener.h"
#include "GameRulesModules/IGameRulesTeamChangedListener.h"
#include "GameRulesModules/IGameRulesKillListener.h"
#include "IWeapon.h"

#define MAX_NUM_ALIENGUNSHIP_SPAWNPOINTS 16
#define MAX_NUM_ALIENGUNSHIP_WAYPOINTS 32
#define MAX_NUM_ENEMIES 16
#define MAX_QUEUED_REQUESTS 16
#define MAX_QUEUED_RAYCAST_REQUESTS 4
#define MAX_NUM_ROCKET_HELPERS 14
#define MAX_NUM_COMPLETED_ANNOUNCEMENTS 5

class CAlienGunshipManager;

struct SAGM_DeferredRaycastReceiver
{
	SAGM_DeferredRaycastReceiver() 
		: m_pGunshipManager(NULL) 
		, m_requestCounter(0)
	{

	};

	~SAGM_DeferredRaycastReceiver();

	void SetAlienGunShipManager(CAlienGunshipManager* pManager);
	void RequestRayCast(const Vec3 &startPos, const Vec3 &dir, int objTypes, int flags, IPhysicalEntity **pSkipEnts, int nSkipEnts, EntityId targetId); 
	void OnRayCastDataReceived(const QueuedRayID& rayID, const RayCastResult& result);

private:

	int FindRequestedRay(const QueuedRayID& rayID) const;
	void FreeOldestRequestIfNeeded();

	struct SQueuedRayInfo
	{
		SQueuedRayInfo()
			: rayID(0)
			, entityID(0)
			, request(0)
		{

		}

		QueuedRayID rayID;
		EntityId	entityID;
		uint32		request;
	};

	CryFixedArray<SQueuedRayInfo, MAX_QUEUED_RAYCAST_REQUESTS> m_queuedRays;

	CAlienGunshipManager* m_pGunshipManager;

	uint32		m_requestCounter;						
};

class CAlienGunshipManager : 
	public IWeaponFiringLocator, 
	public IGameRulesRevivedListener, 
	public IGameRulesTeamChangedListener,
	public IGameRulesKillListener
{
public:
	CAlienGunshipManager(); 
	~CAlienGunshipManager();

	static const NetworkAspectType ASPECT_ALIEN_GUNSHIP	= eEA_GameServerB;

	void PrecacheLevel();
	void OnGameResetBegin();
	void OnGameResetComplete();
	void OnEndGame();
	void Update(float frameTime);

	bool RequestAlienGunship(EntityId ownerId);
	void ClRequestAlienGunship(CPlayer& requestingPlayer);
	bool NetSerialize(TSerialize ser, EEntityAspects aspect, uint8 profile, int flags);

	void OnHostMigrationInitiated();
	void OnHostMigrationPromoteToServer();
	void OnHostMigrationFinished();

	void ProcessRaycast(const EntityId testId, const ray_hit* pHit);

	ILINE EntityId			GetGunshipId() { return m_gunshipId; }
	ILINE EntityId			GetGunshipOwner() { return m_gunshipOwnerId; }
	ILINE IEntityClass* GetGunshipClass() { return m_pAlienGunshipClass; }
	ILINE void					SetLastAttackerId(EntityId attackerId) { if(!m_destroyed) { m_lastAttackerId = attackerId; } }

	virtual void EntityRevived(EntityId entityId);
	virtual void OnChangedTeam(EntityId entityId, int oldTeamId, int newTeamId);

	// IGameRulesKillListener
	virtual void OnEntityKilledEarly(const HitInfo &hitInfo) {};
	virtual void OnEntityKilled(const HitInfo &hitInfo);
	// ~IGameRulesKillListener

	virtual bool GetProbableHit(EntityId weaponId, const IFireMode* pFireMode, Vec3& hit);
	virtual bool GetFiringPos(EntityId weaponId, const IFireMode* pFireMode, Vec3& pos);
	virtual bool GetFiringDir(EntityId weaponId, const IFireMode* pFireMode, Vec3& dir, const Vec3& probableHit, const Vec3& firingPos);
	virtual bool GetActualWeaponDir(EntityId weaponId, const IFireMode* pFireMode, Vec3& dir, const Vec3& probableHit, const Vec3& firingPos);
	virtual bool GetFiringVelocity(EntityId weaponId, const IFireMode* pFireMode, Vec3& vel, const Vec3& firingDir);
	virtual void WeaponReleased() {};

	void InitClient(int channelID);
	void ClSetupGunship(EntityId ownerId, Vec3 position, Quat rotation, EntityId gunshipId, bool isEntering);
	void ClHideGunship(EntityId gunshipId);
	void PlayerLeft(EntityId playerId);

	void OnRecordingSystemPlaybackStop();
	bool IsFriendlyToPlayer(EntityId playerId);

private:

	struct SIgnoreEnemyInfo
	{
		SIgnoreEnemyInfo() 
			: ignoreTime(0.f)
			, enemyId(0) {};

		float ignoreTime;
		EntityId enemyId;
	};

	struct SPointInfo
	{
		SPointInfo(IEntity* pEntity)
		{
			radius = 0.f;
			pointId = pEntity->GetId();
			pos = pEntity->GetWorldPos();
			startSpawn = false;

			SmartScriptTable props;
			IScriptTable* pScriptTable = pEntity->GetScriptTable();
			if (pScriptTable != NULL && pScriptTable->GetValue("Properties", props))
			{
				props->GetValue("Radius", radius);
			}
		}

		typedef std::vector<int> LinkIndexVector;

		struct SWayLinkInfo
		{
			explicit SWayLinkInfo(int _index) : index(_index) {};
			
			LinkIndexVector validLinks;
			int index;
		};

		typedef std::vector<SWayLinkInfo> WayLinkInfoVector;

		LinkIndexVector spawnLinks;
		WayLinkInfoVector wayLinks;
		Vec3 pos;
		float radius;						
		EntityId pointId;
		bool startSpawn;
	};

	enum EAGM_State
	{
		EAGMState_None = 0,
		eAGMState_Entering,
		eAGMState_Roaming,
		eAGMState_Leaving
	};

	typedef CryFixedArray<SPointInfo, MAX_NUM_ALIENGUNSHIP_WAYPOINTS> TWayPointArray;
	typedef CryFixedArray<SPointInfo, MAX_NUM_ALIENGUNSHIP_SPAWNPOINTS> TSpawnPointArray; 
	typedef CryFixedArray<SIgnoreEnemyInfo, MAX_NUM_ENEMIES> TEnemyIgnoreArray;
	typedef CryFixedArray<Matrix34, MAX_NUM_ROCKET_HELPERS> TRocketHelperArray;
	typedef std::queue<EntityId> TRequestQueue;

	void UpdateServer(IVehicle* pVehicle, const CPerkManager::SPerkVars* pPerkVars, float frameTime);
	void UpdateFiring(IVehicle* pVehicle, const CPerkManager::SPerkVars* pPerkVars, float frameTime);
	void UpdateTargetting(IEntity* pVehicle, const CPerkManager::SPerkVars* pPerkVars, float frameTime);
	void UpdateWeapon(IItem* pItem, bool fire, Vec3 destinationPos);
	void UpdateEntering(IVehicle* pVehicle, const CPerkManager::SPerkVars* pPerkVars, float frameTime);
	void UpdateRoaming(IVehicle* pVehicle, const CPerkManager::SPerkVars* pPerkVars, float frameTime);
	void UpdateLeaving(IVehicle* pVehicle, const CPerkManager::SPerkVars* pPerkVars, float frameTime);
	void UpdateScanningAudio();
	
	bool ProcessNavigation(IVehicle* pVehicle, const CPerkManager::SPerkVars* pPerkVars, float frameTime, Vec3 targetPos, Vec3 nextTargetPos, float maxSpeed, float minSpeed, float decelerationRange);
	void HeadToTargetPos(IVehicle* pVehicle, Vec3 targetPos, Vec3 lookAtPos, float desiredSpeed);
	void RequestRaycast(Vec3 startPos, Vec3 endPos, IPhysicalEntity* pVehiclePhys, EntityId testId);
	Vec3 SetupWeapon(IVehicle* pVehicle, IEntityClass* pWeaponClass, const char* weaponHelper, EntityId& weaponId);
	void SetupRocketHelper(IVehicle* pVehicle, const char* helper);
	float CalculateSpeed(float distanceToTargetSq, float decelerationRange, float maxSpeed, float minSpeed);
	void ChaseTarget(IVehicle* pVehicle, IEntity* pVehicleEntity, const CPerkManager::SPerkVars* pPerkVars);

	void SpawnGunship();
	bool InitialiseVehicle();
	void ResetVehicle(IVehicle* pVehicle);
	
	int  FindInIgnoreList(EntityId testId);
	void AddToIgnoreList(EntityId ignoreId, float ignoreTime, bool overrideExisting);
	void UpdateIgnoreList(float frameTime);
	
	void ClearTarget(float ignoreTime = 0.f);
	void ClearGunship();
	void ClearWeapons(EntityId& weaponOne, EntityId& weaponTwo);
	void ClearFiringLocator(IItem* pItem);

	bool GetFiringPosDirInternal(EntityId weaponId, bool increment, Vec3& position, Vec3& direction);
	bool ValidatePoint(SPointInfo* pInfo, bool isWayPoint);
	bool FinalPointValidation(SPointInfo* pInfo, float minIdealDot, bool isWayPoint);
	bool CheckAndAddLink(SPointInfo* pInfo, IEntity* pEntity, IEntity* pLinkedEntity, bool isWayPoint, bool linkedIsWayPoint);
	bool LinkAlreadyExists(SPointInfo* pInfo, int index, bool checkWaypoints);
	int	 FindIndex(EntityId entId, bool checkWaypoints);
	int	 PickWayPoint(SPointInfo* pInfo, SPointInfo* pPreviousInfo);
	void PickBestWaypoint(IEntity* pVehicleEntity);
	int  PickSpawnPoint(SPointInfo* pInfo, int currentTargetIndex);
	void CalculateLeavingRoute(Vec3 currentPos, Vec3 currentDirection);
	int	 FindBestWayPoint(Vec3 currentPos, Vec3 currentDirection);
	void FindSafePosition(Vec3& pos);
	void InitialiseRoute(int spawnIndex, Vec3 &outTargetPos);

	void DrawDebugInformation();

	void AddToRadar(const bool enable);
	
	void AnnounceAlienGunship();
	void SetOwner(EntityId ownerId);

	void SetState(const EAGM_State newState);
	bool IsFriendlyToLocalPlayer();

	SAGM_DeferredRaycastReceiver m_raycastReceiver;

	TRequestQueue m_requests;
	TSpawnPointArray m_spawnPoints;
	TWayPointArray m_wayPoints;
	TEnemyIgnoreArray m_ignoreEnemies;
	TRocketHelperArray m_rocketHelpers;
	static const char *s_completedAnnounceArray[MAX_NUM_COMPLETED_ANNOUNCEMENTS];

	IEntityClass* m_pSpawnPointClass;
	IEntityClass* m_pWayPointClass;
	IEntityClass* m_pAlienGunshipClass;
	IEntityClass* m_pPrimaryWeaponClass;
	IEntityClass* m_pSecondaryWeaponClass;
	uint16 m_primaryWeaponClassId;
	uint16 m_secondaryWeaponClassId;

	_smart_ptr<IMaterial>	m_pFriendlyMaterial;
	_smart_ptr<IMaterial>	m_pEnemyMaterial;
	_smart_ptr<IParticleEffect> m_pFriendlyExhaust;
	_smart_ptr<IParticleEffect> m_pEnemyExhaust;

	Vec3				m_lastTargetPos;
	Vec3				m_primaryWeaponOffset;

	CAudioSignalPlayer m_scanningSignal;

	float				m_gunshipActiveTimer;
	float				m_gunshipFailsafeTimer;
	float				m_raycastTimer;
	float				m_targetLockLostTimer;
	float				m_cloakedTargetLockLostTimer;
	float				m_secondaryFireWaitTimer;
	float				m_currentXRot;
	float				m_currentZRot;
	float				m_targetPosLerp;

	EntityId		m_gunshipId;
	EntityId		m_gunshipOwnerId;
	EntityId		m_currentTargetId;
	EntityId		m_primaryWeaponId;
	EntityId		m_secondaryWeaponId;
	EntityId		m_lastAttackerId;
	EntityId		m_hostMigrationCachedGunshipId;
	EntityId		m_hostMigrationCachedPrimaryWeaponId;
	EntityId		m_hostMigrationCachedSecondaryWeaponId;
	
	int					m_gunshipTeam;
	int					m_targetWaypointIndex;
	int					m_nextTargetWaypointIndex;
	int					m_targetSpawnpointIndex;
	int					m_nextTargetSpawnpointIndex;
	int					m_gunJointId;
	uint8				m_numPlayersKilledThisTime;

	EAGM_State	m_state;

	uint8				m_secondaryFireCount;
	uint8				m_rocketHelperIndex;
	uint8				m_numStartSpawns;
	
	bool				m_gunshipInitialised;
	bool				m_targetConfirmed;
	bool				m_primaryFiring;
	bool				m_secondaryFire;
	bool				m_destroyed;
	bool				m_localRequest;
	bool				m_hostMigrationCachedInitialised;

	static uint32 sGunshipCount;
};

#endif //__ALIENGUNSHIP_MANAGER_H__
