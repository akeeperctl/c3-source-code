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

#include "StdAfx.h"
#include "AlienGunshipManager.h"
#include "IVehicleSystem.h"
#include "VehicleMovementBase.h"
#include "GameRules.h"
#include "ActorManager.h"
#include "Player.h"
#include "Single.h"
#include "Utility/CryWatch.h"
#include "HUD/HUDEventDispatcher.h"
#include "HUD/HUDEventWrapper.h"
#include "PlayerProgression.h"
#include "Audio/Announcer.h"
#include "GameRulesModules/IGameRulesSpectatorModule.h"
#include "Battlechatter.h"

#define GUNSHIP_FAILED_TIMER (60.f)
#define TARGET_HEIGHT (1.25f)

uint32 CAlienGunshipManager::sGunshipCount = 0;

const char *CAlienGunshipManager::s_completedAnnounceArray[] = 
{
	"AlienGunship_0kills",
	"AlienGunship_1kill",
	"AlienGunship_2kills",
	"AlienGunship_3kills",
	"AlienGunship_manykills"
};



//-------------------------------------------------------------------------
SAGM_DeferredRaycastReceiver::~SAGM_DeferredRaycastReceiver()
{
	for (uint32 i = 0; i < m_queuedRays.size(); ++i)
	{
		g_pGame->GetRayCaster().Cancel(m_queuedRays[i].rayID);
	}
	m_queuedRays.clear();
}

void SAGM_DeferredRaycastReceiver::OnRayCastDataReceived( const QueuedRayID& rayID, const RayCastResult& result )
{
	CRY_ASSERT(m_pGunshipManager);

	const int numHits = result.hitCount;
	const int queuedRayIdx = FindRequestedRay(rayID);

	CRY_ASSERT(queuedRayIdx != -1);

	if (queuedRayIdx != -1)
	{
		const EntityId targetId = m_queuedRays[queuedRayIdx].entityID;
		m_queuedRays.removeAt(queuedRayIdx);
		m_pGunshipManager->ProcessRaycast(targetId, (numHits > 0) ? &result.hits[0] : NULL);
	}
}

void SAGM_DeferredRaycastReceiver::RequestRayCast( const Vec3 &startPos, const Vec3 &dir, int objTypes, int flags, IPhysicalEntity **pSkipEnts, int nSkipEnts, EntityId targetId )
{
	FreeOldestRequestIfNeeded();

	SQueuedRayInfo requestedRay;
	requestedRay.entityID = targetId;
	requestedRay.request = ++m_requestCounter;
	
	requestedRay.rayID = g_pGame->GetRayCaster().Queue(
		RayCastRequest::HighPriority,
		RayCastRequest(startPos, dir,
		objTypes,
		flags,
		pSkipEnts,
		nSkipEnts),
		functor(*this, &SAGM_DeferredRaycastReceiver::OnRayCastDataReceived));

	m_queuedRays.push_back(requestedRay);
}

int SAGM_DeferredRaycastReceiver::FindRequestedRay( const QueuedRayID& rayID ) const
{
	const int queuedCount = m_queuedRays.size();
	for (int i = 0; i < queuedCount; ++i)
	{
		if (m_queuedRays[i].rayID == rayID)
			return i;
	}

	return -1;
}

void SAGM_DeferredRaycastReceiver::SetAlienGunShipManager( CAlienGunshipManager* pManager )
{
	CRY_ASSERT(m_pGunshipManager == NULL);
	CRY_ASSERT(pManager);

	m_pGunshipManager = pManager;
}

void SAGM_DeferredRaycastReceiver::FreeOldestRequestIfNeeded()
{
	const int queuedCount = m_queuedRays.size();

	if (queuedCount == m_queuedRays.max_size())
	{
		int oldestIdx = 0;
		uint32 oldestRequest = 0xFFFFFFFF;

		for (int i = 0; i < queuedCount; ++i)
		{
			if (m_queuedRays[i].request < oldestRequest)
			{
				oldestIdx = i;
				oldestRequest = m_queuedRays[i].request;
			}
		}

		g_pGame->GetRayCaster().Cancel(m_queuedRays[oldestIdx].rayID);

		m_queuedRays.removeAt(oldestIdx);
	}
}

//-------------------------------------------------------------------------
CAlienGunshipManager::CAlienGunshipManager()
: m_lastTargetPos(0.f, 0.f, 0.f)
, m_primaryWeaponOffset(0.f, 0.f, 0.f)
, m_gunshipId(0)
, m_gunshipOwnerId(0)
, m_currentTargetId(0)
, m_primaryWeaponId(0)
, m_secondaryWeaponId(0)
, m_lastAttackerId(0)
, m_hostMigrationCachedGunshipId(0)
, m_hostMigrationCachedPrimaryWeaponId(0)
, m_hostMigrationCachedSecondaryWeaponId(0)
, m_gunshipActiveTimer(0.f)
, m_gunshipFailsafeTimer(0.f)
, m_raycastTimer(0.f)
, m_targetLockLostTimer(0.f)
, m_cloakedTargetLockLostTimer(0.f)
, m_secondaryFireWaitTimer(FLT_MAX)
,	m_currentXRot(0.f)
, m_currentZRot(0.f)
, m_targetPosLerp(0.f)
, m_gunshipTeam(0)
, m_targetWaypointIndex(-1)
, m_nextTargetWaypointIndex(-1)
, m_targetSpawnpointIndex(-1)
, m_gunJointId(-1)
, m_numPlayersKilledThisTime(0)
, m_state(EAGMState_None)
, m_secondaryFireCount(0)
, m_rocketHelperIndex(0)
, m_gunshipInitialised(false)
, m_targetConfirmed(false)
, m_primaryFiring(false)
, m_secondaryFire(false)
, m_destroyed(false)
, m_localRequest(false)
, m_hostMigrationCachedInitialised(false)
{
	const char *pPrimaryWeaponClassName = "AlienGunship_PulseCannon";
	const char *pSecondaryWeaponClassName = "AlienGunship_ClusterRockets";

	IEntityClassRegistry *pClassRegistry = gEnv->pEntitySystem->GetClassRegistry();
	m_pSpawnPointClass = pClassRegistry->FindClass("AlienGunshipSpawnPoint");
	m_pWayPointClass = pClassRegistry->FindClass("AlienGunshipWayPoint");
	m_pAlienGunshipClass = pClassRegistry->FindClass("MP_PerkAlienGunship");
	m_pPrimaryWeaponClass = pClassRegistry->FindClass(pPrimaryWeaponClassName);
	m_pSecondaryWeaponClass = pClassRegistry->FindClass(pSecondaryWeaponClassName);

	bool found = g_pGame->GetIGameFramework()->GetNetworkSafeClassId(m_primaryWeaponClassId, pPrimaryWeaponClassName);
	CRY_ASSERT(found);
	found = g_pGame->GetIGameFramework()->GetNetworkSafeClassId(m_secondaryWeaponClassId, pSecondaryWeaponClassName);
	CRY_ASSERT(found);

	m_pFriendlyMaterial = gEnv->p3DEngine->GetMaterialManager()->LoadMaterial("Objects/vehicles/alien/Gunship/gunship_friendly.mtl");
	m_pEnemyMaterial = gEnv->p3DEngine->GetMaterialManager()->LoadMaterial("Objects/vehicles/alien/Gunship/gunship.mtl");
	m_pFriendlyExhaust = gEnv->p3DEngine->GetParticleManager()->FindEffect("cw2_gameplay.gunship_engine_friendly");
	m_pEnemyExhaust = gEnv->p3DEngine->GetParticleManager()->FindEffect("cw2_gameplay.gunship_engine_enemy");

	m_raycastReceiver.SetAlienGunShipManager(this);

	m_scanningSignal.SetSignal("AlienGunshipMP_ScanLoop");

	if(CGameRules* pGameRules = g_pGame->GetGameRules())
	{
		pGameRules->RegisterRevivedListener(this);
		pGameRules->RegisterTeamChangedListener(this);
		pGameRules->RegisterKillListener(this);
	}
}

//-------------------------------------------------------------------------
CAlienGunshipManager::~CAlienGunshipManager()
{
	ClearGunship();
	ClearWeapons(m_primaryWeaponId, m_secondaryWeaponId);
	ClearWeapons(m_hostMigrationCachedPrimaryWeaponId, m_hostMigrationCachedSecondaryWeaponId);

	if (m_gunshipId)
	{
		gEnv->pEntitySystem->RemoveEntity(m_gunshipId);
	}
	
	m_gunshipId = 0;

	if(CGameRules* pGameRules = g_pGame->GetGameRules())
	{
		pGameRules->UnRegisterRevivedListener(this);
		pGameRules->UnRegisterTeamChangedListener(this);
		pGameRules->UnRegisterKillListener(this);
	}
}



//-------------------------------------------------------------------------
void CAlienGunshipManager::PrecacheLevel()
{
	m_numStartSpawns = 0;
	m_spawnPoints.clear();
	m_wayPoints.clear();

	if (m_pSpawnPointClass && m_pWayPointClass)
	{
		const CPerkManager::SPerkVars* pPerkVars = CPerkManager::GetInstance()->GetVars();
		const float minIdealDot = cos_tpl(DEG2RAD(pPerkVars->perk_alienGunship_idealWaypointAngleRange));

		IEntityItPtr entityIt = gEnv->pEntitySystem->GetEntityIterator();

		while (IEntity *pEntity = entityIt->Next())
		{
			IEntityClass* pClass = pEntity->GetClass();

			if (pClass == m_pSpawnPointClass)
			{
				SPointInfo newPoint(pEntity);

				m_spawnPoints.push_back(newPoint);
			}
			else if (pClass == m_pWayPointClass)
			{
				SPointInfo newPoint(pEntity);

				m_wayPoints.push_back(newPoint);
			}
		}

		bool allValid = true;

		int numSpawns = m_spawnPoints.size();

		for(int i = 0; i < numSpawns; i++)
		{
			if(!ValidatePoint(&m_spawnPoints[i], false))
			{
				allValid = false;
			}
		}

		int numWays = m_wayPoints.size();

		for(int i = 0; i < numWays; i++)
		{
			if(!ValidatePoint(&m_wayPoints[i], true))
			{
				allValid = false;
			}
		}

		for(int i = 0; i < numSpawns; i++)
		{
			if(!FinalPointValidation(&m_spawnPoints[i], minIdealDot, false))
			{
				allValid = false;
			}
		}

		for(int i = 0; i < numWays; i++)
		{
			if(!FinalPointValidation(&m_wayPoints[i], minIdealDot, true))
			{
				allValid = false;
			}
		}

		if(m_numStartSpawns == 0)
		{
			allValid = false;

			GameWarning("ALIEN GUNSHIP ERROR: No valid start spawns");
		}

		if(!allValid)
		{
			GameWarning("!ALIEN GUNSHIP ERROR: Validation failed. 'Alien Gunship Perk' will be inactive. Check game.log/editor.log for error specifics");
			m_spawnPoints.clear();
			m_wayPoints.clear();
		}
		else if(gEnv->bServer)
		{
			SpawnGunship();
		}
	}
}

//-------------------------------------------------------------------------
void CAlienGunshipManager::SpawnGunship()
{
	SEntitySpawnParams params;
	params.pClass = m_pAlienGunshipClass;
	CryFixedStringT<32> name;
	name.Format("AlienGunship(%d)", sGunshipCount++);
	params.sName = name.c_str();
	params.nFlags = ENTITY_FLAG_NEVER_NETWORK_STATIC;
	params.vPosition = m_spawnPoints[0].pos;
	params.qRotation.SetRotationVDir(Vec3(0.f, 1.f, 0.f));

	IEntity *pGunship = gEnv->pEntitySystem->SpawnEntity(params);

	CRY_ASSERT(pGunship);
	if (pGunship)
	{
		m_gunshipId = pGunship->GetId();

		InitialiseVehicle();
	}
}

//-------------------------------------------------------------------------
void CAlienGunshipManager::OnGameResetBegin()
{
	m_gunshipId = 0;
}

//-------------------------------------------------------------------------
void CAlienGunshipManager::OnGameResetComplete()
{
	if (gEnv->bServer && !m_spawnPoints.empty())
	{
		CRY_ASSERT(!m_gunshipId);
		SpawnGunship();
	}
}

//-------------------------------------------------------------------------
void CAlienGunshipManager::OnEndGame()
{
	if(gEnv->bServer && m_gunshipId && m_state != eAGMState_Leaving)
	{
		if(IEntity* pGunshipEntity = gEnv->pEntitySystem->GetEntity(m_gunshipId))
		{
			SetState(eAGMState_Leaving);
			m_targetWaypointIndex = -1;
			ClearTarget();

			Matrix34 worldTM = pGunshipEntity->GetWorldTM();

			CalculateLeavingRoute(worldTM.GetTranslation(), worldTM.GetColumn1());

			CHANGED_NETWORK_STATE(g_pGame->GetGameRules(), ASPECT_ALIEN_GUNSHIP);
		}		
	}
}

//-------------------------------------------------------------------------
bool CAlienGunshipManager::ValidatePoint(SPointInfo* pInfo, bool isWaypoint)
{
	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(pInfo->pointId);

	if(!pEntity)
	{
		GameWarning("ALIEN GUNSHIP ERROR: Null entity added to list");
		return false;
	}

	IEntityLink* pEntityLink = pEntity->GetEntityLinks();
	EntityId entId = pEntity->GetId();
	
	while (pEntityLink)
	{
		IEntity* pLinkedEntity = gEnv->pEntitySystem->GetEntity(pEntityLink->entityId);

		if(pLinkedEntity)
		{
			IEntityClass* pLinkedClass = pLinkedEntity->GetClass();

			if(pLinkedClass == m_pWayPointClass)
			{
				if(!CheckAndAddLink(pInfo, pEntity, pLinkedEntity, isWaypoint, true))
				{
					return false;
				}
			}
			else if(pLinkedClass == m_pSpawnPointClass)
			{
				if(!CheckAndAddLink(pInfo, pEntity, pLinkedEntity, isWaypoint, false))
				{
					return false;
				}
			}
			else
			{
				GameWarning("ALIEN GUNSHIP ERROR: Entity '%s' links to an inappropriate entity '%s' of type '%s'", pEntity->GetName(), pLinkedEntity->GetName(), pLinkedClass->GetName());
				return false;
			}
		}
		else
		{
			GameWarning("ALIEN GUNSHIP ERROR: Entity '%s' links to a NULL entity", pEntity->GetName());
			return false;
		}

		pEntityLink = pEntityLink->next;
	}

	return true;
}

//-------------------------------------------------------------------------
bool CAlienGunshipManager::FinalPointValidation(SPointInfo* pInfo, float minIdealDot, bool isWaypoint)
{
	const int numWayLinks = pInfo->wayLinks.size();
	const int numSpawnLinks = pInfo->spawnLinks.size();

	if(numWayLinks == 0 && numSpawnLinks == 0)
	{
		IEntity* pEntity = gEnv->pEntitySystem->GetEntity(pInfo->pointId);
		GameWarning("ALIEN GUNSHIP ERROR: point '%s' doesn't have any links", pEntity->GetName());
		return false;
	}

	for(int i = 0; i < numWayLinks; i++)
	{
		SPointInfo* pLinkedInfo = &m_wayPoints[pInfo->wayLinks[i].index];

		const int numLinkedWayLinks = pLinkedInfo->wayLinks.size();
		Vec3 pointToLink = (pLinkedInfo->pos - pInfo->pos);

		pointToLink.z = 0.f;
		pointToLink.Normalize();

		for(int j = 0; j < numLinkedWayLinks; j++)
		{
			const int linksLinkIndex = pLinkedInfo->wayLinks[j].index;

			SPointInfo* pLinksLinkInfo = &m_wayPoints[linksLinkIndex];

			Vec3 linkToLink = (pLinksLinkInfo->pos - pLinkedInfo->pos);
			
			linkToLink.z = 0.f;
			linkToLink.Normalize();

			if(linkToLink.Dot(pointToLink) > minIdealDot)
			{
				pInfo->wayLinks[i].validLinks.push_back(linksLinkIndex);
			}
		}
	}
	
	if(!isWaypoint)
	{
		if(numWayLinks == 0)
		{
			pInfo->radius = 0.f; 
		}

		if(numSpawnLinks == 0 || (numSpawnLinks == 1 && numWayLinks == 0))
		{
			pInfo->startSpawn = true;
			m_numStartSpawns++;
		}
		
		if((numSpawnLinks > 2) || (numWayLinks > 0 && numSpawnLinks > 1))
		{
			IEntity* pEntity = gEnv->pEntitySystem->GetEntity(pInfo->pointId);
			GameWarning("ALIEN GUNSHIP ERROR: spawnpoint '%s' doesn't have correct links: currently %d waypoint links and %d spawnpoint links", pEntity->GetName(), numWayLinks, numSpawnLinks);
			return false;
		}
	}
	else if (numWayLinks == 0 || (numSpawnLinks == 0 && numWayLinks == 1))
	{
		IEntity* pEntity = gEnv->pEntitySystem->GetEntity(pInfo->pointId);
		GameWarning("ALIEN GUNSHIP ERROR: waypoint '%s' doesn't have enough links: currently %d waypoint links and %d spawnpoint links", pEntity->GetName(), numWayLinks, numSpawnLinks);
		return false;
	}

	return true;
}

//-------------------------------------------------------------------------
bool CAlienGunshipManager::CheckAndAddLink(SPointInfo* pInfo, IEntity* pEntity, IEntity* pLinkedEntity, bool isWayPoint, bool linkedIsWayPoint)
{
	int linkedIndex = FindIndex(pLinkedEntity->GetId(), linkedIsWayPoint);
	int index = FindIndex(pEntity->GetId(), isWayPoint);
	bool success = false;

	if(linkedIndex >=0 && index >=0)
	{
		SPointInfo* pLinkedInfo = linkedIsWayPoint ? &m_wayPoints[linkedIndex] : &m_spawnPoints[linkedIndex];
		
		if(!LinkAlreadyExists(pInfo, linkedIndex, linkedIsWayPoint) && !LinkAlreadyExists(pLinkedInfo, index, isWayPoint))
		{
			success = true;
			if(linkedIsWayPoint)
			{
				pInfo->wayLinks.push_back(SPointInfo::SWayLinkInfo(linkedIndex));
			}
			else
			{
				pInfo->spawnLinks.push_back(linkedIndex);
			}

			if(isWayPoint)
			{
				pLinkedInfo->wayLinks.push_back(SPointInfo::SWayLinkInfo(index));
			}
			else
			{
				pLinkedInfo->spawnLinks.push_back(index);
			}
		}
	}
	
	if(!success)
	{
		if(index < 0 || linkedIndex < 0)
		{
			GameWarning("ALIEN GUNSHIP ERROR: Entity %s (linked to by %s) index not found", pLinkedEntity->GetName(), pEntity->GetName());
		}
		else
		{
			GameWarning("ALIEN GUNSHIP ERROR: Entities '%s' and '%s' are multiply linked", pEntity->GetName(), pLinkedEntity->GetName());
		}
	}

	return success;
}

//-------------------------------------------------------------------------
int CAlienGunshipManager::FindIndex(EntityId entId, bool checkWaypoints)
{
	if(checkWaypoints)
	{
		int numWaypoints = m_wayPoints.size();

		for(int i = 0; i < numWaypoints; i++)
		{
			if(entId == m_wayPoints[i].pointId)
			{
				return i;
			}
		}
	}
	else
	{
		int numSpawnpoints = m_spawnPoints.size();

		for(int i = 0; i < numSpawnpoints; i++)
		{
			if(entId == m_spawnPoints[i].pointId)
			{
				return i;
			}
		}
	}

	return -1;
}

//-------------------------------------------------------------------------
bool CAlienGunshipManager::LinkAlreadyExists(SPointInfo* pInfo, int index, bool checkWaypoints)
{
	if(checkWaypoints)
	{
		int numWaylinks = pInfo->wayLinks.size();

		for(int i = 0; i < numWaylinks; i++)
		{
			if(pInfo->wayLinks[i].index == index)
			{
				return true;
			}
		}
	}
	else
	{
		int numSpawnlinks = pInfo->spawnLinks.size();

		for(int i = 0; i < numSpawnlinks; i++)
		{
			if(pInfo->spawnLinks[i] == index)
			{
				return true;
			}
		}
	}

	return false;
}

//-------------------------------------------------------------------------
int CAlienGunshipManager::PickWayPoint(SPointInfo* pInfo, SPointInfo* pPreviousInfo)
{
	if(pPreviousInfo)
	{
		const int numLinks = pPreviousInfo->wayLinks.size();

		for (int i = 0; i < numLinks; i++)
		{
			if(&m_wayPoints[pPreviousInfo->wayLinks[i].index] == pInfo)
			{
				const int numValidLinks = pPreviousInfo->wayLinks[i].validLinks.size();

				if(numValidLinks > 0)
				{
					const int randomNum = g_pGame->GetRandomNumber() % numValidLinks;

					return pPreviousInfo->wayLinks[i].validLinks[randomNum];
				}
			}
		}
	}

	const int numLinks = pInfo->wayLinks.size();
	
	if(numLinks > 0)
	{
		const int randomNum = g_pGame->GetRandomNumber() % numLinks;

		int newIndex = pInfo->wayLinks[randomNum].index;

		return &m_wayPoints[newIndex] == pPreviousInfo ? pInfo->wayLinks[(randomNum + 1) % numLinks].index : newIndex;
	}

	return -1;
}

//-------------------------------------------------------------------------
int CAlienGunshipManager::PickSpawnPoint(SPointInfo* pInfo, int currentTargetIndex)
{
	const int numLinks = pInfo->spawnLinks.size();

	if(numLinks > 1)
	{
		const int randomNum = g_pGame->GetRandomNumber() % numLinks;

		int newIndex = pInfo->spawnLinks[randomNum];

		return newIndex == currentTargetIndex ? pInfo->spawnLinks[(randomNum + 1) % numLinks] : newIndex;
	}
	else if(numLinks == 1)
	{
		int newIndex = pInfo->spawnLinks[0];

		return newIndex == currentTargetIndex ? -1 : newIndex;
	}

	return -1;
}

void CAlienGunshipManager::ClRequestAlienGunship(CPlayer& requestingPlayer)
{
	if(m_gunshipOwnerId)
	{
		SHUDEventWrapper::GameStateNotify("@ui_msg_gunship_inbound");
	}
	else
	{
		m_localRequest = true;
	}

	if(gEnv->bServer)
	{
		RequestAlienGunship(requestingPlayer.GetEntityId());
	}
	else
	{
		requestingPlayer.GetGameObject()->InvokeRMI(CPlayer::SvRequestAlienGunship(), CPlayer::NoParams(), eRMI_ToServer);
	}
}

//-------------------------------------------------------------------------
bool CAlienGunshipManager::RequestAlienGunship(EntityId ownerId)
{
	CRY_ASSERT(gEnv->bServer);

	if(m_gunshipId)
	{
		if(!m_gunshipOwnerId)
		{
			int numWayPoints = m_wayPoints.size();
			if (m_numStartSpawns > 0 && numWayPoints > 0)
			{
				int randomSpawn = g_pGame->GetRandomNumber() % m_numStartSpawns;
				int spawnIndex = -1;
				int countedSpawns = -1;

				while (countedSpawns < randomSpawn)
				{
					if(m_spawnPoints[++spawnIndex].startSpawn)
					{
						countedSpawns++;
					}
				}

				Vec3 targetPoint;
				Quat rotation;
				Vec3 spawnPos = m_spawnPoints[spawnIndex].pos;

				InitialiseRoute(spawnIndex, targetPoint);

				Vec3 forwardDirection = (targetPoint - spawnPos).GetNormalized();

				rotation.SetRotationVDir(forwardDirection);

				if(IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(m_gunshipId))
				{
					pVehicle->GetEntity()->Hide(false);
					pVehicle->GetEntity()->SetPosRotScale(spawnPos, rotation, Vec3(1.f, 1.f, 1.f));

					CGameRules* pGameRules = g_pGame->GetGameRules();

					SetOwner(ownerId);
					pGameRules->SetTeam(m_gunshipTeam, m_gunshipId);

					ResetVehicle(pVehicle);

					CPlayer *pPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_gunshipOwnerId));
					if(pPlayer)
					{
						pPlayer->GetGameObject()->InvokeRMIWithDependentObject(CPlayer::ClSetupGunship(), CPlayer::GunshipParams(spawnPos, rotation, m_gunshipId, true), eRMI_ToRemoteClients, m_gunshipId);
						pPlayer->GetTelemetry()->OnTeamPerkActivated(STeamPerkActivated(ePerk_AlienGunship));
					}

					ClearTarget();
					m_ignoreEnemies.clear();
					m_gunshipActiveTimer = CTeamPerks::AdjustTime(m_gunshipOwnerId, CPerkManager::GetInstance()->GetVars()->perk_alienGunship_timeInLevel);
					m_lastTargetPos.zero();
					SetState(eAGMState_Entering);
					AnnounceAlienGunship(); // clients will do this in ClSetupGunship
					CHANGED_NETWORK_STATE(g_pGame->GetGameRules(), ASPECT_ALIEN_GUNSHIP);
					return true;
				}
			}
#if !defined(_RELEASE)
			else
			{
				GameWarning("Trying to use the alien gunship perk on a level with either no gunship spawn or way points");		
			}
#endif
		}
		else
		{
			int numRequests = m_requests.size();
			if(numRequests < MAX_QUEUED_REQUESTS)
			{
				m_requests.push(ownerId);	
			}
			else
			{
				GameWarning("Too many gunships requested, dropping this request");
			}
		}
	}
	
	return false;
}

void CAlienGunshipManager::InitialiseRoute( int spawnIndex, Vec3 &outTargetPos )
{
	m_targetSpawnpointIndex = -1;
	m_nextTargetSpawnpointIndex = -1;
	m_nextTargetWaypointIndex = -1;
	m_targetWaypointIndex = PickWayPoint(&m_spawnPoints[spawnIndex], NULL);
	
	if(m_targetWaypointIndex < 0)
	{
		m_targetSpawnpointIndex = PickSpawnPoint(&m_spawnPoints[spawnIndex], -1);
	
		CRY_ASSERT(m_targetSpawnpointIndex >= 0);

		outTargetPos = m_spawnPoints[m_targetSpawnpointIndex].pos;

		m_nextTargetSpawnpointIndex = PickSpawnPoint(&m_spawnPoints[m_targetSpawnpointIndex], spawnIndex);

		if(m_nextTargetSpawnpointIndex < 0)
		{
			m_nextTargetWaypointIndex = PickWayPoint(&m_spawnPoints[m_targetSpawnpointIndex], NULL);
	
			CRY_ASSERT(m_nextTargetWaypointIndex >= 0);
		}
	}
	else
	{
		outTargetPos = m_wayPoints[m_targetWaypointIndex].pos;

		m_nextTargetWaypointIndex = PickWayPoint(&m_wayPoints[m_targetWaypointIndex], &m_spawnPoints[spawnIndex]);
	}
}

bool CAlienGunshipManager::IsFriendlyToLocalPlayer()
{
	EntityId localPlayerId = g_pGame->GetIGameFramework()->GetClientActorId();

	return IsFriendlyToPlayer(localPlayerId);
}

bool CAlienGunshipManager::IsFriendlyToPlayer(EntityId playerId)
{
	if(playerId != m_gunshipOwnerId)
	{
		int teamNumber = g_pGame->GetGameRules()->GetTeam(playerId);

		return teamNumber != 0 && teamNumber == m_gunshipTeam;
	}

	return true;
}

void CAlienGunshipManager::ResetVehicle(IVehicle* pVehicle)
{
	pVehicle->TriggerEngineSlotBySpeed(false);

	bool isFriendly = IsFriendlyToLocalPlayer();

	IGameObject* pGameObject = pVehicle->GetGameObject(); 

	pGameObject->SetUpdateSlotEnableCondition(pVehicle, IVehicle::eVUS_Always, eUEC_WithoutAI);
	pGameObject->SetUpdateSlotEnableCondition(pVehicle, IVehicle::eVUS_EnginePowered, eUEC_WithoutAI);
	pGameObject->EnableUpdateSlot(pVehicle, IVehicle::eVUS_EnginePowered);
	pGameObject->EnableUpdateSlot(pVehicle, IVehicle::eVUS_Always);

	if(IVehiclePart* pGunPart = pVehicle->GetPart("gun_arm"))
	{
		IVehiclePart* pGunParent = pGunPart->GetParent();

		pGunPart->SetMoveable();

		if(pGunParent)
		{
			pGunParent->SetMoveable();
		}
	}

	if(IVehiclePart* pBodyPart = pVehicle->GetPart("body"))
	{
		int slot = pBodyPart->GetSlot();

		if(slot >= 0)
		{
			IMaterial* pMaterial = isFriendly ? m_pFriendlyMaterial : m_pEnemyMaterial;

			if(pMaterial)
			{
				pVehicle->GetEntity()->SetMaterial(pMaterial);

				if(ICharacterInstance* pCharacter = pVehicle->GetEntity()->GetCharacter(slot))
				{
					pCharacter->SetIMaterial_Instance(pMaterial);
				}	
			}
		}
	}

	if (CVehicleMovementBase* pMovement = StaticCast_CVehicleMovementBase(pVehicle->GetMovement()))
	{	
		pMovement->Reset();
		pMovement->SetRemotePilot(true);
		pMovement->StartDriving(0);

		if(IParticleEffect* pParticleEffect = isFriendly ? m_pFriendlyExhaust.get() : m_pEnemyExhaust.get())
		{
			// this relies on StartEngine() being called in the Reset() call above
			SParticleParams* vehicleParticleParams = pMovement->GetParticleParams();
			SParticleStatus& vehicleParticles = pMovement->GetParticleStats();

			if(vehicleParticleParams)
			{   
				if (pParticleEffect)
				{ 
					SEntitySlotInfo slotInfo;
					SpawnParams spawnParams;
					spawnParams.fSizeScale = vehicleParticleParams->GetExhaustParams()->runBaseSizeScale;

					for (std::vector<SExhaustStatus>::const_iterator it = vehicleParticles.exhaustStats.begin(); it != vehicleParticles.exhaustStats.end(); ++it)
					{ 
						CRY_ASSERT(it->runSlot >= 0);

						if(IParticleEmitter* pExistingEmitter = pVehicle->GetEntity()->GetParticleEmitter(it->runSlot))
						{
							pExistingEmitter->Activate(false);
						}

						pVehicle->GetEntity()->LoadParticleEmitter(it->runSlot, pParticleEffect);

						if (pVehicle->GetEntity()->GetSlotInfo(it->runSlot, slotInfo) && slotInfo.pParticleEmitter)
						{ 
							Matrix34 tm;
							it->pHelper->GetVehicleTM(tm);    
							pVehicle->GetEntity()->SetSlotLocalTM(it->runSlot, tm);
							slotInfo.pParticleEmitter->SetSpawnParams(spawnParams);
						}              
					}  
				}
			}
		}
	}
}

void CAlienGunshipManager::OnRecordingSystemPlaybackStop()
{
	if(m_state != EAGMState_None)
	{
		IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(m_gunshipId);

		if(pVehicle)
		{
			ResetVehicle(pVehicle);
		}
	}
	else if(IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(m_gunshipId))
	{
		pVehicle->GetEntity()->Hide(true);
	}
}

//-------------------------------------------------------------------------
bool CAlienGunshipManager::InitialiseVehicle()
{
	if(IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(m_gunshipId))
	{
		pVehicle->Reset(false); 

		if(!m_gunshipOwnerId)
		{
			pVehicle->GetEntity()->Hide(true);
		}

		IVehiclePart* pGunPart = pVehicle->GetPart("gun_arm");

		if (ICharacterInstance* pCharInstance = pVehicle->GetEntity()->GetCharacter(0))
		{
			IDefaultSkeleton& rIDefaultSkeleton = pCharInstance->GetIDefaultSkeleton();
			m_gunJointId = rIDefaultSkeleton.GetJointIDByName(pGunPart->GetName());
		}

		if (IPhysicalEntity* pent = pVehicle->GetEntity()->GetPhysics())
		{
			// Turn off all collisions apart from ray and explosion
			// bullets + grenades still work
			pe_status_nparts np;
			pe_params_part pp;
			int numParts = pent->GetStatus(&np);
			for (int i=0; i<numParts; i++)
			{
				pp.ipart = i;
				pp.flagsAND = geom_colltype_ray | geom_colltype_explosion;
				pent->SetParams(&pp);
			}
		}
		
		if (CVehicleMovementBase* pMovement = StaticCast_CVehicleMovementBase(pVehicle->GetMovement()))
		{

			m_primaryWeaponOffset = SetupWeapon(pVehicle, m_pPrimaryWeaponClass, "pulse_cannon_out", m_primaryWeaponId);
			SetupWeapon(pVehicle, m_pSecondaryWeaponClass, "rocketleft_1", m_secondaryWeaponId);

			m_rocketHelpers.clear();
			
			for(int i = 1; i <= 7; i++)
			{
				SetupRocketHelper(pVehicle, string().Format("rocketleft_%d", i));	
				SetupRocketHelper(pVehicle, string().Format("rocketright_%d", i));			
			}

			m_gunshipInitialised = true;	

			return true;
		}
	}

	return false;
}

void CAlienGunshipManager::SetupRocketHelper(IVehicle* pVehicle, const char* helper)
{
	if(IVehicleHelper* pHelper = pVehicle->GetHelper(helper))
	{
		Matrix34 helperTM;

		pHelper->GetVehicleTM(helperTM);

		m_rocketHelpers.push_back(helperTM);
	}
}

//-------------------------------------------------------------------------
Vec3 CAlienGunshipManager::SetupWeapon(IVehicle* pVehicle, IEntityClass* pWeaponClass, const char* weaponHelper, EntityId& weaponId)
{
	SEntitySpawnParams spawnParams;

	spawnParams.pClass = pWeaponClass;

	CryFixedStringT<32> name;
	name.Format("%s", pWeaponClass->GetName());
	spawnParams.sName = name.c_str();    
	spawnParams.vPosition.zero();
	spawnParams.nFlags = ENTITY_FLAG_CLIENT_ONLY;

	IEntity* pWeaponEntity = gEnv->pEntitySystem->SpawnEntity(spawnParams);

	if(pWeaponEntity)
	{
		weaponId = pWeaponEntity->GetId();

		CItem* pItem = static_cast<CItem*>(g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(weaponId));

		if(pItem)
		{
			IVehicleHelper* pHelper = pVehicle->GetHelper(weaponHelper);
			Matrix34 helperTM;
			if(pHelper)
			{
				pHelper->GetVehicleTM(helperTM); 

				Vec3 offset(helperTM.GetTranslation()); 
				Ang3 angles(Ang3::GetAnglesXYZ(helperTM));
				pItem->MountAtEntity(m_gunshipId, offset, angles);

				if (CWeapon* pWeapon = static_cast<CWeapon*>(pItem->GetIWeapon()))
				{
					pWeapon->SetHostId(m_gunshipId);
					
					pWeapon->SetFiringLocator(this);
					pWeapon->SetIsProxyWeapon(true);
				}

				return pHelper->GetLocalSpaceTranslation();
			}
		}
	}

	return Vec3(0.f, 0.f, 0.f);
}

//-------------------------------------------------------------------------
void CAlienGunshipManager::Update(float frameTime)
{
	if(m_gunshipId)
	{
		const CPerkManager::SPerkVars* pPerkVars = CPerkManager::GetInstance()->GetVars();

#if !defined(_RELEASE)
		if(pPerkVars->perk_alienGunship_debugInfo > 0)
		{
			CryWatch("m_numPlayersKilledThisTime=%d", m_numPlayersKilledThisTime);
		}
#endif

		UpdateIgnoreList(frameTime);

		if (m_state != EAGMState_None)
		{
			IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(m_gunshipId);

			CRY_ASSERT(pVehicle);

			if(pVehicle)
			{
				UpdateFiring(pVehicle, pPerkVars, frameTime);

				if(gEnv->bServer)
				{
					UpdateServer(pVehicle, pPerkVars, frameTime);
				}	
			}
		}
		else if(gEnv->bServer && !m_requests.empty())
		{
			EntityId requestId = m_requests.front();
			m_requests.pop();

			if(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(requestId)) //check there is still a valid owner
			{
				RequestAlienGunship(requestId);
			}
		}
	}
}

//-------------------------------------------------------------------------
void CAlienGunshipManager::UpdateServer(IVehicle* pVehicle, const CPerkManager::SPerkVars* pPerkVars, float frameTime)
{
	switch(m_state)
	{
	case eAGMState_Entering:
		UpdateEntering(pVehicle, pPerkVars, frameTime);
		break;
	case eAGMState_Roaming:
		UpdateRoaming(pVehicle, pPerkVars, frameTime);
		break;
	case eAGMState_Leaving:
		UpdateLeaving(pVehicle, pPerkVars, frameTime);
		break;
	default:
		CRY_ASSERT_MESSAGE(0, "Invalid state in UpdateServer");
	}

#if !defined(_RELEASE)
	if(pPerkVars->perk_alienGunship_debugInfo > 0)
	{
		DrawDebugInformation();
	}
#endif
}

bool CAlienGunshipManager::ProcessNavigation(IVehicle* pVehicle, const CPerkManager::SPerkVars* pPerkVars, float frameTime, Vec3 targetPos, Vec3 nextTargetPos, float maxSpeed, float minSpeed, float decelerationRange)
{
	bool finished = false;
	Vec3 currentPos = pVehicle->GetEntity()->GetWorldPos();
	Vec3 lookAtPos = targetPos;
	float targetDistSq = FLT_MAX; 
	
	if(m_targetPosLerp <= 0.f)
	{
		targetDistSq = (targetPos - currentPos).GetLengthSquared();

		if(targetDistSq < sqr(pPerkVars->perk_alienGunship_lookToNextTargetDistance))
		{
			m_targetPosLerp = frameTime * pPerkVars->perk_alienGunship_targetLerpSpeed;
		}
	}
	else
	{
		Vec3 nextTargetDirection = nextTargetPos - targetPos;
		lookAtPos = nextTargetPos;

		float maxAdditionalDistance = nextTargetDirection.GetLength() * 0.5f;
		float additionalDistance = m_targetPosLerp * pPerkVars->perk_alienGunship_lookToNextTargetDistance;

		if(additionalDistance > maxAdditionalDistance || additionalDistance > pPerkVars->perk_alienGunship_lookToNextTargetDistance)
		{		
			targetPos = nextTargetPos;
	
			m_targetPosLerp = 0.f;
			finished = true;
		}
		else
		{
			nextTargetDirection.Normalize();

			targetPos += nextTargetDirection * additionalDistance; 

			m_targetPosLerp += (frameTime * pPerkVars->perk_alienGunship_targetLerpSpeed);
		}

		targetDistSq = (targetPos - currentPos).GetLengthSquared();
	}	

	float speed = CalculateSpeed(targetDistSq, decelerationRange, maxSpeed, minSpeed);
	HeadToTargetPos(pVehicle, targetPos, lookAtPos, speed);

	return finished;
}

float CAlienGunshipManager::CalculateSpeed(float distanceToTargetSq, float decelerationRange, float maxSpeed, float minSpeed)
{
	float speed = maxSpeed;

	if(decelerationRange > 0.f && distanceToTargetSq < sqr(decelerationRange))
	{
		float speedLerp = clamp_tpl(sqrt_tpl(distanceToTargetSq) / decelerationRange, 0.f, 1.f);
		speed = LERP(minSpeed, maxSpeed, speedLerp);
	}

	return speed;
}

//-------------------------------------------------------------------------
void CAlienGunshipManager::UpdateEntering(IVehicle* pVehicle, const CPerkManager::SPerkVars* pPerkVars, float frameTime)
{
	m_gunshipFailsafeTimer += frameTime;

	Vec3 targetPos;
	Vec3 nextTargetPos;

	if(m_targetSpawnpointIndex >= 0)
	{
		targetPos = m_spawnPoints[m_targetSpawnpointIndex].pos;
		nextTargetPos = m_nextTargetSpawnpointIndex >= 0 ? m_spawnPoints[m_nextTargetSpawnpointIndex].pos : m_wayPoints[m_nextTargetWaypointIndex].pos;
	}
	else
	{
		CRY_ASSERT(m_targetWaypointIndex >= 0);
		CRY_ASSERT(m_nextTargetWaypointIndex >= 0);
		
		targetPos = m_wayPoints[m_targetWaypointIndex].pos;
		nextTargetPos = m_wayPoints[m_nextTargetWaypointIndex].pos;
	}

	if(ProcessNavigation(pVehicle, pPerkVars, frameTime, targetPos, nextTargetPos, pPerkVars->perk_alienGunship_inOutSpeed, pPerkVars->perk_alienGunship_roamingMaxSpeed, pPerkVars->perk_alienGunship_enteringDecelerationRange))
	{
		const int previousSpawnpoint = m_targetSpawnpointIndex;
		const int previousWaypoint = m_targetWaypointIndex;

		m_targetSpawnpointIndex = m_nextTargetSpawnpointIndex;

		if(m_targetSpawnpointIndex >= 0)
		{
			m_nextTargetSpawnpointIndex = PickSpawnPoint(&m_spawnPoints[m_targetSpawnpointIndex], previousSpawnpoint);

			if(m_nextTargetSpawnpointIndex < 0)
			{
				m_nextTargetWaypointIndex = PickWayPoint(&m_spawnPoints[m_targetSpawnpointIndex], &m_spawnPoints[previousSpawnpoint]);
			}
		}
		else
		{
			SPointInfo* pPreviousInfo = previousWaypoint >= 0 ? &m_wayPoints[previousWaypoint] : NULL;
			m_targetWaypointIndex = m_nextTargetWaypointIndex;		
			m_nextTargetWaypointIndex = PickWayPoint(&m_wayPoints[m_targetWaypointIndex], pPreviousInfo);

			if(previousWaypoint >= 0)
			{
				SetState(eAGMState_Roaming);
				m_gunshipFailsafeTimer = 0.f;
			}
		}
		
		CHANGED_NETWORK_STATE(g_pGame->GetGameRules(), ASPECT_ALIEN_GUNSHIP);
	}

	if(m_gunshipFailsafeTimer > GUNSHIP_FAILED_TIMER)
	{
		SetState(EAGMState_None);
		CHANGED_NETWORK_STATE(g_pGame->GetGameRules(), ASPECT_ALIEN_GUNSHIP);
	}
}

void CAlienGunshipManager::ChaseTarget(IVehicle* pVehicle, IEntity* pVehicleEntity, const CPerkManager::SPerkVars* pPerkVars)
{
	Vec3 currentPos = pVehicleEntity->GetWorldPos();
	Vec3 targetDirection = m_lastTargetPos - currentPos;
	Vec3 lookAtPos(m_lastTargetPos.x, m_lastTargetPos.y, currentPos.z);

	targetDirection.z = 0.f;
	float distanceToTarget = targetDirection.len();

	if(distanceToTarget > FLT_EPSILON)
	{
		targetDirection /= distanceToTarget;
	}

	targetDirection *= pPerkVars->perk_alienGunship_optimum2DDistFromTarget;
	
	Vec3 movePos = lookAtPos - targetDirection;
	
	FindSafePosition(movePos);

	float speed = CalculateSpeed((movePos - currentPos).GetLengthSquared(), pPerkVars->perk_alienGunship_roamingDecelerationRange, pPerkVars->perk_alienGunship_roamingMaxSpeed, pPerkVars->perk_alienGunship_targettingMinSpeed);

	HeadToTargetPos(pVehicle, movePos, lookAtPos, speed);
}

//-------------------------------------------------------------------------
void CAlienGunshipManager::UpdateRoaming(IVehicle* pVehicle, const CPerkManager::SPerkVars* pPerkVars, float frameTime)
{
	CRY_ASSERT(m_targetWaypointIndex >= 0);
	CRY_ASSERT(m_nextTargetWaypointIndex >= 0);

	m_gunshipActiveTimer -= frameTime;

	IEntity* pEntity = pVehicle->GetEntity();

	UpdateTargetting(pEntity, pPerkVars, frameTime);

	m_destroyed = pVehicle->GetDamageRatio(true) > pPerkVars->perk_alienGunship_maxDamage;

	if(m_currentTargetId && m_targetConfirmed)
	{
		ChaseTarget(pVehicle, pEntity, pPerkVars);
	}
	else
	{
		Vec3 targetPos = m_wayPoints[m_targetWaypointIndex].pos;
		Vec3 nextTargetPos = m_wayPoints[m_nextTargetWaypointIndex].pos;

		if(ProcessNavigation(pVehicle, pPerkVars, frameTime, targetPos, nextTargetPos, pPerkVars->perk_alienGunship_roamingMaxSpeed, pPerkVars->perk_alienGunship_roamingMinSpeed, pPerkVars->perk_alienGunship_roamingDecelerationRange))
		{
			SPointInfo* pPreviousInfo = &m_wayPoints[m_targetWaypointIndex];
			m_targetWaypointIndex = m_nextTargetWaypointIndex;
			m_nextTargetWaypointIndex = PickWayPoint(&m_wayPoints[m_nextTargetWaypointIndex], pPreviousInfo);
		}
	}

	if(m_gunshipActiveTimer <= 0.f || m_destroyed)
	{
		SVehicleEventParams params;
		params.bParam = true;

		if(m_destroyed && m_lastAttackerId && m_lastAttackerId == g_pGame->GetIGameFramework()->GetClientActorId())
		{
			CPlayerProgression::GetInstance()->Event(EPP_DestroyAlienGunship);
		}

		pVehicle->BroadcastVehicleEvent(eVE_Indestructible, params);
		
		SetState(eAGMState_Leaving);
		m_targetWaypointIndex = -1;
		ClearTarget();

		Matrix34 worldTM = pEntity->GetWorldTM();

		CalculateLeavingRoute(worldTM.GetTranslation(), worldTM.GetColumn1());
	}

	CHANGED_NETWORK_STATE(g_pGame->GetGameRules(), ASPECT_ALIEN_GUNSHIP);
}

//-------------------------------------------------------------------------
void CAlienGunshipManager::UpdateLeaving(IVehicle* pVehicle, const CPerkManager::SPerkVars* pPerkVars, float frameTime)
{
	float failsafeTimer = m_gunshipFailsafeTimer + frameTime;
	
	if(!(failsafeTimer > GUNSHIP_FAILED_TIMER))
	{
		Vec3 targetPos;
		Vec3 nextTargetPos;

		if(m_targetSpawnpointIndex >= 0)
		{
			targetPos = m_spawnPoints[m_targetSpawnpointIndex].pos;
			nextTargetPos = m_nextTargetSpawnpointIndex >= 0 ? m_spawnPoints[m_nextTargetSpawnpointIndex].pos : m_spawnPoints[m_targetSpawnpointIndex].pos;
		}
		else
		{
			targetPos = m_wayPoints[m_targetWaypointIndex].pos;
			nextTargetPos = m_nextTargetSpawnpointIndex >= 0 ? m_spawnPoints[m_nextTargetSpawnpointIndex].pos : m_wayPoints[m_nextTargetWaypointIndex].pos;
		}
		
		if(ProcessNavigation(pVehicle, pPerkVars, frameTime, targetPos, nextTargetPos, pPerkVars->perk_alienGunship_inOutSpeed, pPerkVars->perk_alienGunship_roamingMaxSpeed, pPerkVars->perk_alienGunship_enteringDecelerationRange))
		{
			if(m_nextTargetSpawnpointIndex >= 0)
			{
				const int previousSpawnpoint = m_targetSpawnpointIndex;
				m_targetSpawnpointIndex = m_nextTargetSpawnpointIndex;
				m_nextTargetSpawnpointIndex = PickSpawnPoint(&m_spawnPoints[m_targetSpawnpointIndex], previousSpawnpoint);
				m_targetWaypointIndex = -1;
				m_nextTargetWaypointIndex = -1;
			}
			else if(m_targetSpawnpointIndex >= 0)
			{
				SetState(EAGMState_None);
			}
			else
			{
				CRY_ASSERT(m_targetWaypointIndex >= 0);
				CRY_ASSERT(m_nextTargetWaypointIndex >= 0);

				const int previousWaypoint = m_targetWaypointIndex;
				m_targetWaypointIndex = m_nextTargetWaypointIndex;
				m_nextTargetWaypointIndex = -1;
				m_nextTargetSpawnpointIndex = PickSpawnPoint(&m_wayPoints[m_targetWaypointIndex], -1);
				
				if(m_nextTargetSpawnpointIndex < 0)
				{
					m_nextTargetWaypointIndex = PickWayPoint(&m_wayPoints[m_targetWaypointIndex], &m_wayPoints[previousWaypoint]);
				}
			}
		
			CHANGED_NETWORK_STATE(g_pGame->GetGameRules(), ASPECT_ALIEN_GUNSHIP);
		}
	}
	else
	{
		SetState(EAGMState_None);

		CHANGED_NETWORK_STATE(g_pGame->GetGameRules(), ASPECT_ALIEN_GUNSHIP);
	}

	m_gunshipFailsafeTimer = failsafeTimer;
}

//-------------------------------------------------------------------------
void CAlienGunshipManager::FindSafePosition(Vec3& pos)
{
	int numWaypoints = m_wayPoints.size();
	float closestWayDistSq = FLT_MAX;
	int closestIndex = -1;
	
	for (int i = 0; i < numWaypoints; i++)
	{
		Vec3 directionToWayPoint = (m_wayPoints[i].pos - pos);
		directionToWayPoint.z = 0.f;

		float distSq = directionToWayPoint.len2();

		if(distSq < sqr(m_wayPoints[i].radius))
		{
			return;
		}
		else if(distSq < closestWayDistSq)
		{
			closestWayDistSq = distSq;
			closestIndex = i;
		}
	}

	CRY_ASSERT(closestIndex >= 0);

	Vec3 targetDirection = pos - m_wayPoints[closestIndex].pos;
	targetDirection.z = 0.f;

	float distanceToTarget = targetDirection.len();

	if(distanceToTarget > FLT_EPSILON)
	{
		targetDirection /= distanceToTarget;
	}

	targetDirection *= m_wayPoints[closestIndex].radius;
	pos = (m_wayPoints[closestIndex].pos + targetDirection);
}

//-------------------------------------------------------------------------
int CAlienGunshipManager::FindBestWayPoint(Vec3 currentPos, Vec3 currentDirection)
{
	const int numWaypoints = m_wayPoints.size();
	
	float closestWayDistSq = FLT_MAX;
	float bestDot = -FLT_MAX;
	
	int	closestIndex = 0;
	int bestIndex = -1;

	for (int i = 0; i < numWaypoints; i++)
	{
		Vec3 pointDirection = m_wayPoints[i].pos - currentPos;
		float distSq = pointDirection.len2();

		if(distSq < closestWayDistSq)
		{
			closestWayDistSq = distSq;
			closestIndex = i;
		}

		if(distSq < sqr(m_wayPoints[i].radius))
		{
			pointDirection.Normalize();

			float dot = currentDirection.Dot(pointDirection);

			if(dot > bestDot)
			{
				bestDot = dot;
				bestIndex = i;
			}
		}
	}

	return bestIndex >= 0 ? bestIndex : closestIndex;
}

//-------------------------------------------------------------------------
void CAlienGunshipManager::CalculateLeavingRoute(Vec3 currentPos, Vec3 currentDirection)
{
	int numSpawnpoints = m_spawnPoints.size();
	m_targetSpawnpointIndex = -1;
	m_nextTargetWaypointIndex = -1;
	m_targetWaypointIndex = -1;
	m_nextTargetSpawnpointIndex = -1;

	float bestDot = -FLT_MAX;

	for (int i = 0; i < numSpawnpoints; i++)
	{
		Vec3 pointDirection = m_spawnPoints[i].pos - currentPos;
		float distSq = pointDirection.len2();

		if(distSq < sqr(m_spawnPoints[i].radius))
		{
			pointDirection.Normalize();

			float dot = currentDirection.Dot(pointDirection);

			if(dot > bestDot)
			{
				bestDot = dot;
				m_targetSpawnpointIndex = i;
			}
		}
	}

	if(m_targetSpawnpointIndex == -1)
	{
		m_targetWaypointIndex = FindBestWayPoint(currentPos, currentDirection);

		SPointInfo& waypoint = m_wayPoints[m_targetWaypointIndex];
		const int numSpawnLinks = waypoint.spawnLinks.size();
		bestDot = 0.f;

		Vec3 dirToTarget = (waypoint.pos - currentPos).GetNormalized();

		for (int i = 0; i < numSpawnLinks; i++)
		{
			int index = waypoint.spawnLinks[i];
			Vec3 newDirection = (m_spawnPoints[index].pos - waypoint.pos).GetNormalized();
			float dot = dirToTarget.Dot(newDirection);

			if(dot > bestDot)
			{
				bestDot = dot;
				m_nextTargetSpawnpointIndex = index;
			}
		}

		if(m_nextTargetSpawnpointIndex < 0)
		{
			const int numWayLinks = waypoint.wayLinks.size();
			bestDot = 0.f;

			for (int i = 0; i < numWayLinks; i++)
			{
				int index = waypoint.wayLinks[i].index;
				Vec3 newDirection = (m_wayPoints[index].pos - waypoint.pos).GetNormalized();
				float dot = dirToTarget.Dot(newDirection);

				if(dot > bestDot)
				{
					bestDot = dot;
					m_nextTargetWaypointIndex = index;
				}
			}

			if(m_nextTargetWaypointIndex < 0)
			{
				const int randomNum = g_pGame->GetRandomNumber() % numWayLinks;

				m_nextTargetWaypointIndex = waypoint.wayLinks[randomNum].index;
			}
		}
	}
	else
	{
		m_nextTargetSpawnpointIndex = PickSpawnPoint(&m_spawnPoints[m_targetSpawnpointIndex], -1);
	}
}

//-------------------------------------------------------------------------
void CAlienGunshipManager::RequestRaycast(Vec3 startPos, Vec3 endPos, IPhysicalEntity* pVehiclePhys, EntityId testId)
{
	static const int kObjectTypes = ent_all;
	static const int kFlags = (geom_colltype_ray<<rwi_colltype_bit)|rwi_colltype_any|rwi_force_pierceable_noncoll|rwi_ignore_solid_back_faces|rwi_pierceability(12);

	m_raycastReceiver.RequestRayCast(startPos, endPos - startPos, kObjectTypes, kFlags, &pVehiclePhys, 1, testId);
	m_raycastTimer = 0.0f;
}

//-------------------------------------------------------------------------
void CAlienGunshipManager::ProcessRaycast(const EntityId testId, const ray_hit* pHit)
{
	//ignore if the test id doesn't match, it's an out of date raycast
	if(testId == m_currentTargetId)
	{
		if(pHit && pHit->pCollider)
		{
			IEntity* pHitEntity = gEnv->pEntitySystem->GetEntityFromPhysics(pHit->pCollider);

			if(pHitEntity && pHitEntity->GetId() == m_currentTargetId)
			{
				m_targetLockLostTimer = 0.f;
				m_targetConfirmed = true;
			}
			else if(!m_targetConfirmed)
			{
				ClearTarget(CPerkManager::GetInstance()->GetVars()->perk_alienGunship_enemyIgnoreTime);
			}
		}
		else
		{
			//didn't hit anything, assume the raycast just didn't reach the target, or he's moved since the ray was requested
			m_targetLockLostTimer = 0.f;
			m_targetConfirmed = true;
		}
	}
}

//-------------------------------------------------------------------------
void CAlienGunshipManager::ClearTarget(float ignoreTime)
{
	if(ignoreTime > 0.f)
	{
		AddToIgnoreList(m_currentTargetId, ignoreTime, false);
	}
	
	m_currentTargetId = 0;
	m_targetConfirmed = false;
	m_targetLockLostTimer = 0.f;
	m_cloakedTargetLockLostTimer = 0.f;
	m_secondaryFireWaitTimer = FLT_MAX;
	m_secondaryFire = false;
	m_primaryFiring = false;
	m_lastTargetPos.zero();
}

//-------------------------------------------------------------------------
void CAlienGunshipManager::ClearGunship()
{
	AddToRadar(false);

	if(IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(m_gunshipId))
	{
		pVehicle->Reset(false);
		pVehicle->GetEntity()->Hide(true);
	}

	m_lastAttackerId = 0;
	m_gunshipTeam = 0;
	m_gunshipActiveTimer = 0.f;
	m_gunshipFailsafeTimer = 0.f;
	m_currentXRot = 0.f;
	m_currentZRot = 0.f;
	m_targetWaypointIndex = -1;
	m_nextTargetWaypointIndex = -1;
	m_targetSpawnpointIndex = -1;
	m_nextTargetSpawnpointIndex = -1;
	m_destroyed = false;

	SetOwner(0);
}

void CAlienGunshipManager::ClearWeapons(EntityId& weaponOne, EntityId& weaponTwo)
{
	if(weaponOne || weaponTwo)
	{
		IItemSystem* pItemSystem = g_pGame->GetIGameFramework()->GetIItemSystem();

		ClearFiringLocator(pItemSystem->GetItem(weaponOne));
		ClearFiringLocator(pItemSystem->GetItem(weaponTwo));

		gEnv->pEntitySystem->RemoveEntity(weaponOne);
		gEnv->pEntitySystem->RemoveEntity(weaponTwo);

		weaponOne = 0;
		weaponTwo = 0;
	}
}

//-------------------------------------------------------------------------
void CAlienGunshipManager::ClearFiringLocator(IItem* pItem)
{
	if(pItem)
	{
		if (IWeapon* pWeapon = pItem->GetIWeapon())
		{
			pWeapon->SetFiringLocator(NULL);
		}
	}
}

//-------------------------------------------------------------------------
void CAlienGunshipManager::PickBestWaypoint(IEntity* pVehicleEntity)
{
	float bestDot = 0.f;
	float closestDistSq = FLT_MAX;
	int closestIndex = -1;
	int bestIndex = -1;

	const Matrix34& vehicleTM = pVehicleEntity->GetWorldTM();
	const Vec3 vehiclePos = vehicleTM.GetTranslation();
	const Vec3 vehicleDirection = vehicleTM.GetColumn1();
	const int numWaypoints = m_wayPoints.size();

	for (int i = 0; i < numWaypoints; i++)
	{
		Vec3 waypointDir = m_wayPoints[i].pos - vehiclePos;

		waypointDir.z = 0.f;

		float distSq = waypointDir.GetLengthSquared();

		waypointDir.Normalize();

		if(distSq <= sqr(m_wayPoints[i].radius+FLT_EPSILON))
		{
			if(distSq < closestDistSq)
			{
				closestIndex = i;
			}

			const float dot = vehicleDirection.Dot(waypointDir);

			if(dot > bestDot)
			{
				bestDot = dot;
				bestIndex = i;
			}
		}
	}

	if(bestIndex >= 0)
	{
		m_targetWaypointIndex = bestIndex;
	}
	else if (closestIndex >= 0)
	{
		m_targetWaypointIndex = closestIndex;
	}

	m_nextTargetWaypointIndex = PickWayPoint(&m_wayPoints[m_targetWaypointIndex], NULL);
}

//-------------------------------------------------------------------------
void CAlienGunshipManager::UpdateTargetting(IEntity* pVehicle, const CPerkManager::SPerkVars* pPerkVars, float frameTime)
{
	if(m_currentTargetId)
	{
		m_targetLockLostTimer = m_targetConfirmed ? m_targetLockLostTimer + frameTime : 0.f;
	
		m_raycastTimer += frameTime;

		bool clearTarget = true;

		if(m_targetLockLostTimer < pPerkVars->perk_alienGunship_targetLockTime)
		{
			CActor* pTargetActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_currentTargetId));
			IEntity* pTargetEntity = gEnv->pEntitySystem->GetEntity(m_currentTargetId);
			CGameRules* pGameRules = g_pGame->GetGameRules();
			if( pTargetEntity && (!pTargetActor || !pTargetActor->IsDead()) && pGameRules->GetThreatRating(m_gunshipOwnerId, m_currentTargetId)==CGameRules::eHostile )
			{
				clearTarget = false;

				if(pTargetActor && pTargetActor->IsCloaked())
				{
					float cloakedTargetTimer = m_cloakedTargetLockLostTimer;
					float secondaryFireTimer = m_secondaryFireWaitTimer;
										
					if(cloakedTargetTimer < pPerkVars->perk_alienGunship_targetCloakedSecondaryFireTime)
					{
						m_targetLockLostTimer = 0.f; //reset here as there won't be a raycast to do it
						
						cloakedTargetTimer += frameTime;
						
						if(cloakedTargetTimer >= pPerkVars->perk_alienGunship_targetCloakedSecondaryFireTime)
						{
							m_secondaryFire = true;
							m_secondaryFireCount++;
							m_secondaryFireWaitTimer = 0.f;
							m_rocketHelperIndex = 0;
						}					
					}
					else if(secondaryFireTimer < pPerkVars->perk_alienGunship_secondaryFireWaitTime) 
					{
						m_targetLockLostTimer = 0.f; //reset here as there won't be a raycast to do it

						secondaryFireTimer += frameTime;

						if(secondaryFireTimer >= pPerkVars->perk_alienGunship_secondaryFireWaitTime)
						{
							clearTarget = true;
						}
					}

					m_cloakedTargetLockLostTimer = cloakedTargetTimer;
					m_secondaryFireWaitTimer = secondaryFireTimer;
				}
				else
				{
					m_secondaryFireWaitTimer = FLT_MAX;
					m_cloakedTargetLockLostTimer = 0.f;
					m_lastTargetPos = pTargetEntity->GetWorldPos();
					m_lastTargetPos.z += TARGET_HEIGHT; //raise it off the ground
				
					if(m_raycastTimer > pPerkVars->perk_alienGunship_timeBetweenRaycasts)
					{
						RequestRaycast(pVehicle->GetWorldPos(), m_lastTargetPos, pVehicle->GetPhysics(), m_currentTargetId);
					}
				}
			}
		}
		
		if(clearTarget)
		{
			ClearTarget(pPerkVars->perk_alienGunship_enemyIgnoreTime);
			PickBestWaypoint(pVehicle);
		}
	}

	if(!m_currentTargetId)
	{
		CActorManager* pActorManager = CActorManager::GetActorManager();
		pActorManager->PrepareForIteration();

		const int numActors	= pActorManager->GetNumActorsIncludingLocalPlayer();
		
		const Vec3 currentPos = pVehicle->GetWorldPos();
		const Vec3 currentDirection = pVehicle->GetWorldTM().GetColumn1();
		CGameRules* pGameRules = g_pGame->GetGameRules();
		for(int i = 0; i < numActors && !m_currentTargetId; i++)
		{
			SActorData actorData;
			pActorManager->GetNthActorData(i, actorData);

			if(FindInIgnoreList(actorData.entityId) < 0)
			{
				if(m_gunshipOwnerId != actorData.entityId && pGameRules->GetThreatRatingByTeam(m_gunshipTeam, actorData.teamId)==CGameRules::eHostile && actorData.health > 0)
				{
					Vec3 dirToTarget = actorData.position - currentPos;
					Vec2 displacement2D(dirToTarget.x, dirToTarget.y);

					if(displacement2D.GetLength2() < pPerkVars->perk_alienGunship_targetting2DRangeSq)
					{
						CActor* pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(actorData.entityId));

						if(pActor && pActor->IsPlayer() && !pActor->IsCloaked())
						{
							dirToTarget.Normalize();

							if(dirToTarget.Dot(currentDirection) > cos_tpl(DEG2RAD(pPerkVars->perk_alienGunship_targettingFOV)))
							{
								CPlayer* pPlayer = static_cast<CPlayer*>(pActor);
								CBasePerk* pInstance = NULL;

								if(pPlayer->IsPerkActive(ePerk_BlindSpot))
								{
									pInstance = pPlayer->GetPerkInstance(ePerk_BlindSpot);
									if(pInstance && pInstance->IsTier(CBasePerk::eTierThree)) //Tier 3 of Blind Spot stops targeting by gunship
									{
										AddToIgnoreList(actorData.entityId, 300.f, true); //We can ignore this player as they are safe until they revive (At which point perks may have changed)
										continue;
									}
								}

								if(pPlayer->IsPerkActive(ePerk_SilentFeet))
								{
									pInstance = pPlayer->GetPerkInstance(ePerk_SilentFeet);
								}

								if(!(pInstance && pInstance->IsTier(CBasePerk::eTierTwo)))
								{
									m_currentTargetId = actorData.entityId;
									m_lastTargetPos = actorData.position;
									m_lastTargetPos.z += TARGET_HEIGHT; //raise it off the ground

									if(CActor* pTargetActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_currentTargetId)))
									{
										if(IVehicle* pTargetVehicle = pTargetActor->GetLinkedVehicle())
										{
											m_currentTargetId = pTargetVehicle->GetEntityId();
										}
									}

									RequestRaycast(currentPos, actorData.position, pVehicle->GetPhysics(), actorData.entityId);
								}
							}
						}
					}
					
					if(!m_currentTargetId)
					{
						AddToIgnoreList(actorData.entityId, pPerkVars->perk_alienGunship_enemyIgnoreTime, false);
					}
				}
			}
		}
	}
}

//-------------------------------------------------------------------------
void CAlienGunshipManager::UpdateFiring(IVehicle* pVehicle, const CPerkManager::SPerkVars* pPerkVars, float frameTime)
{
	IItemSystem* pItemSystem = g_pGame->GetIGameFramework()->GetIItemSystem();

	IItem* pPrimaryWeapon = pItemSystem->GetItem(m_primaryWeaponId);

	bool allowFire = true;

	if(IVehiclePart* pGunPart = pVehicle->GetPart("gun_arm"))
	{
		if(IVehiclePart* pParentPart = pGunPart->GetParent())
		{
			if(pPrimaryWeapon != NULL && m_gunJointId >= 0)
			{
				if (ICharacterInstance* pCharInstance = pVehicle->GetEntity()->GetCharacter(0))
				{
					float angleX = 0.f;
					float angleZ = 0.f;
					float maxAngleDiff = DEG2RAD(pPerkVars->perk_alienGunship_turretMaxAngleDiffForFiring);

					ISkeletonPose* pSkeletonPose = pCharInstance->GetISkeletonPose();
					Matrix34 gunJoint(pSkeletonPose->GetAbsJointByID(m_gunJointId));
					Matrix34 weaponMatrix;
					Matrix34 vehicleMatrix = pVehicle->GetEntity()->GetWorldTM();
					
					weaponMatrix.SetIdentity();
					weaponMatrix.SetTranslation(m_primaryWeaponOffset);

					weaponMatrix = vehicleMatrix * gunJoint * weaponMatrix;

					if(m_currentTargetId && m_targetConfirmed)
					{
						Matrix34 inverseVehicleMatrix = vehicleMatrix.GetInverted();
						
						Vec3 currentPos = gunJoint.GetTranslation();
						Vec3 targetPos = inverseVehicleMatrix * m_lastTargetPos;
						Vec3 targetFacing = targetPos - currentPos;
						Vec3 targetFacingNoZ(targetFacing.x, targetFacing.y, 0.f);

						targetFacing.Normalize();
						targetFacingNoZ.Normalize();

						angleX = acos_tpl(targetFacing.Dot(targetFacingNoZ)) * (float)__fsel(targetFacing.z, 1.f, -1.f);
						angleZ = -atan2_tpl(targetFacing.x, targetFacing.y);
					}

					angleZ = (float)__fsel(fabsf(m_currentZRot - angleZ) - fabsf(m_currentZRot - (gf_PI2 + angleZ)), gf_PI2 + angleZ, angleZ);
					m_currentZRot = (float)__fsel(fabsf(angleZ - m_currentZRot) - fabsf(angleZ - (gf_PI2 + m_currentZRot)), gf_PI2 + m_currentZRot, m_currentZRot);

					m_currentXRot = LERP(m_currentXRot, angleX, frameTime * pPerkVars->perk_alienGunship_turretLerpSpeed);
					m_currentZRot = LERP(m_currentZRot, angleZ, frameTime * pPerkVars->perk_alienGunship_turretLerpSpeed);

					if(gEnv->bServer)
					{
						allowFire = (fabsf(m_currentZRot - angleZ) < maxAngleDiff) && (fabsf(m_currentXRot - angleX) < maxAngleDiff);
					}						

					m_currentZRot = (float)__fsel(m_currentZRot - gf_PI, m_currentZRot - gf_PI2, m_currentZRot);
					m_currentZRot = (float)__fsel(m_currentZRot + gf_PI, m_currentZRot, m_currentZRot + gf_PI2);

					Matrix34 newMatrixGun, newMatrixParent;

					newMatrixGun.SetRotationX(m_currentXRot);
					newMatrixParent.SetRotationZ(m_currentZRot);

					pGunPart->SetLocalBaseTM(newMatrixGun);
					pParentPart->SetLocalBaseTM(newMatrixParent);
					pParentPart->InvalidateTM(true);
					pGunPart->InvalidateTM(true);

					pPrimaryWeapon->GetEntity()->SetWorldTM(weaponMatrix);
				}
			}	
		}
	}

	m_primaryFiring = gEnv->bServer ?  allowFire && m_targetConfirmed && m_cloakedTargetLockLostTimer < 0.1f : m_primaryFiring;

	UpdateScanningAudio();

	Vec3 approxGroundPos = Vec3(m_lastTargetPos.x, m_lastTargetPos.y, m_lastTargetPos.z - TARGET_HEIGHT);

	UpdateWeapon(pPrimaryWeapon, m_primaryFiring, m_lastTargetPos);
	UpdateWeapon(pItemSystem->GetItem(m_secondaryWeaponId), m_secondaryFire, approxGroundPos);

	m_secondaryFire = false;
}

//-------------------------------------------------------------------------
void CAlienGunshipManager::UpdateWeapon(IItem* pItem, bool fire, Vec3 destinationPos)
{
	if(pItem)
	{
		if(IWeapon* pWeapon = pItem->GetIWeapon())
		{	
			if(fire)
			{
				pWeapon->SetDestination(destinationPos);
				pWeapon->StartFire();	
			}
			else
			{
				pWeapon->StopFire();
			}
		}
	}
}

//-------------------------------------------------------------------------
void CAlienGunshipManager::HeadToTargetPos(IVehicle* pVehicle, Vec3 targetPos, Vec3 lookAtPos, float desiredSpeed)
{	
	CRY_ASSERT(!targetPos.IsZero());
	CRY_ASSERT(!lookAtPos.IsZero());

	if (IVehicleMovement* pMovement = pVehicle->GetMovement())
	{
		CMovementRequest movementRequest;

		movementRequest.SetDesiredSpeed(desiredSpeed);
		movementRequest.SetMoveTarget(targetPos);	
		movementRequest.SetBodyTarget(targetPos);
		movementRequest.SetLookTarget(lookAtPos);

		pMovement->RequestMovement(movementRequest);

#if !defined(_RELEASE)
		if(CPerkManager::GetInstance()->GetVars()->perk_alienGunship_debugInfo == 3)
		{
			IRenderAuxGeom* pRenderAux = gEnv->pRenderer->GetIRenderAuxGeom();
			pRenderAux->DrawSphere(targetPos, 2.f, ColorB(255, 0, 0, 255));
			pRenderAux->DrawSphere(lookAtPos, 2.f, ColorB(0, 0, 255, 255));
			CryWatch("requested speed: %.4f", desiredSpeed);
		}
#endif
	}
}

//-------------------------------------------------------------------------
bool CAlienGunshipManager::NetSerialize(TSerialize ser, EEntityAspects aspect, uint8 profile, int flags)
{
	if(aspect == ASPECT_ALIEN_GUNSHIP)
	{
		int state = (int)m_state;
		uint8 secondaryFireCount = m_secondaryFireCount;
		EntityId destroyerId = m_destroyed ? m_lastAttackerId : 0;

		ser.Value("timer", m_gunshipActiveTimer, 'fsec');
		ser.Value("waypointId", m_targetWaypointIndex, 'i8');
		ser.Value("nextWayId", m_nextTargetWaypointIndex, 'i8');
		ser.Value("spawnId", m_targetSpawnpointIndex, 'i8');
		ser.Value("nextSpawnId", m_nextTargetSpawnpointIndex, 'i8');
		ser.Value("target", m_currentTargetId, 'eid');
		ser.Value("confirmed", m_targetConfirmed, 'bool');
		ser.Value("lstTrgPos", m_lastTargetPos, 'wrl3');
		ser.Value("cloakTimer", m_cloakedTargetLockLostTimer, 'fsec');
		ser.Value("state", state, 'ui2');
		ser.Value("fireCount", secondaryFireCount, 'ui8');
		ser.Value("firing", m_primaryFiring, 'bool');
		ser.Value("destroyer", destroyerId, 'eid');

		if(ser.IsReading())
		{
			SetState((EAGM_State)state);

			if(m_gunshipId && secondaryFireCount != m_secondaryFireCount)
			{
				m_secondaryFire = true;
				m_rocketHelperIndex = 0;
			}

			m_secondaryFireCount = secondaryFireCount;

			if(destroyerId != m_lastAttackerId && destroyerId == g_pGame->GetIGameFramework()->GetClientActorId())
			{
				CPlayerProgression::GetInstance()->Event(EPP_DestroyAlienGunship);
			}

			m_lastAttackerId = destroyerId;
		}
	}

	return true;
}

//-------------------------------------------------------------------------
void CAlienGunshipManager::AddToIgnoreList(EntityId ignoreId, float ignoreTime, bool overrideExisting)
{
	int ignoreIndex = FindInIgnoreList(ignoreId);

	if(ignoreIndex < 0)
	{
		SIgnoreEnemyInfo enemy;
		enemy.enemyId = ignoreId;
		enemy.ignoreTime = ignoreTime;

		m_ignoreEnemies.push_back(enemy);
	}
	else
	{
		if(!overrideExisting)
		{
			m_ignoreEnemies[ignoreIndex].ignoreTime = max(m_ignoreEnemies[ignoreIndex].ignoreTime, ignoreTime);
		}
		else
		{
			m_ignoreEnemies[ignoreIndex].ignoreTime = ignoreTime;
		}
	}
}

//-------------------------------------------------------------------------
int CAlienGunshipManager::FindInIgnoreList(EntityId testId)
{
	int numEnemies = m_ignoreEnemies.size();

	for(int i = 0; i < numEnemies; i++)
	{
		if(m_ignoreEnemies[i].enemyId == testId)
		{
			return i;
		}
	}

	return -1;
}

//-------------------------------------------------------------------------
void CAlienGunshipManager::UpdateIgnoreList(float frameTime)
{
	float currentTime = gEnv->pTimer->GetFrameStartTime().GetSeconds();

	int numEnemies = m_ignoreEnemies.size();

	int enemyIndex = 0;

	while(enemyIndex < numEnemies)
	{
		if(m_ignoreEnemies[enemyIndex].ignoreTime <= frameTime)
		{
			m_ignoreEnemies.removeAt(enemyIndex);	
			numEnemies--;
		}
		else
		{
			m_ignoreEnemies[enemyIndex].ignoreTime -= frameTime;
			enemyIndex++;
		}
	}
}

bool CAlienGunshipManager::GetFiringPosDirInternal(EntityId weaponId, bool increment, Vec3& position, Vec3& direction)
{
	position.zero();
	direction.zero();

	if (IEntity* pEntity = gEnv->pEntitySystem->GetEntity(weaponId))
	{
		position = pEntity->GetWorldPos();
		direction = m_lastTargetPos - position;

		if(weaponId == m_secondaryWeaponId)
		{
			direction = pEntity->GetWorldTM().GetColumn1();
			direction.z = 0.f;

			if(IEntity* pVehicleEntity = gEnv->pEntitySystem->GetEntity(m_gunshipId))
			{
				Matrix34 worldSpaceTM = pVehicleEntity->GetWorldTM() * m_rocketHelpers[m_rocketHelperIndex];

				if(increment)
				{
					m_rocketHelperIndex = (m_rocketHelperIndex + 1) % m_rocketHelpers.size();
				}

				position = worldSpaceTM.GetTranslation();
			}
		}

		return true;
	}

	return false;
}

//------------------------------------------------------------------------
bool CAlienGunshipManager::GetProbableHit(EntityId weaponId, const IFireMode* pFireMode, Vec3& hitPos)
{
	hitPos.zero();

	Vec3 position;
	Vec3 direction;

	bool success = GetFiringPosDirInternal(weaponId, false, position, direction);

	float hitDist = direction.GetLength();

	direction.Normalize();
	

	direction = pFireMode->ApplySpread(direction, pFireMode->GetSpread());
	hitPos = position + direction * hitDist;

	return success;
}


//------------------------------------------------------------------------
bool CAlienGunshipManager::GetFiringPos(EntityId weaponId, const IFireMode* pFireMode, Vec3& pos)
{
	Vec3 direction(0.f, 0.f, 0.f);

	return GetFiringPosDirInternal(weaponId, true, pos, direction);
}

//------------------------------------------------------------------------
bool CAlienGunshipManager::GetFiringDir(EntityId weaponId, const IFireMode* pFireMode, Vec3& dir, const Vec3& probableHit, const Vec3& firingPos)
{ 
	dir = (probableHit-firingPos).normalize();

	return true;
}
//------------------------------------------------------------------------
bool CAlienGunshipManager::GetActualWeaponDir(EntityId weaponId, const IFireMode* pFireMode, Vec3& dir, const Vec3& probableHit, const Vec3& firingPos)
{ 
	CRY_ASSERT_MESSAGE(0, "GetActualWeaponDir not implemented, i didn't think it would get called :)");

	return false;
}

//------------------------------------------------------------------------
bool CAlienGunshipManager::GetFiringVelocity(EntityId weaponId, const IFireMode* pFireMode, Vec3& vel, const Vec3& firingDir)
{
	vel.zero();

	return true;  
}

//------------------------------------------------------------------------
void CAlienGunshipManager::DrawDebugInformation()
{
	const CPerkManager::SPerkVars* pPerkVars = CPerkManager::GetInstance()->GetVars();
	IRenderAuxGeom* pRenderAux = gEnv->pRenderer->GetIRenderAuxGeom();

	bool showWaypoints = (pPerkVars->perk_alienGunship_debugInfo <= 3);
	
	if(showWaypoints)
	{
		bool showRadii = (pPerkVars->perk_alienGunship_debugInfo == 2);

		int numWaypoints = m_wayPoints.size();
		int numSpawnpoints = m_spawnPoints.size();

		SAuxGeomRenderFlags originalRenderFlags = pRenderAux->GetRenderFlags();
		SAuxGeomRenderFlags newRenderFlags = originalRenderFlags;

		newRenderFlags.SetAlphaBlendMode(e_AlphaBlended);
		pRenderAux->SetRenderFlags(newRenderFlags);

		for (int i = 0; i < numWaypoints; i++)
		{
			SPointInfo* pInfo = &m_wayPoints[i];

			if(showRadii)
			{
				pRenderAux->DrawSphere(pInfo->pos, pInfo->radius, ColorB(255, 0, 0, 50));
			}
			else
			{
				pRenderAux->DrawSphere(pInfo->pos, 1.f, ColorB(255, 0, 0, 255));
			}

			int numWayLinks = pInfo->wayLinks.size();

			for(int j = 0; j < numWayLinks; j++)
			{
				pRenderAux->DrawLine(pInfo->pos, ColorB(255, 0, 0, 255), m_wayPoints[pInfo->wayLinks[j].index].pos, ColorB(255, 0, 0, 255));
			}
		}

		for (int i = 0; i < numSpawnpoints; i++)
		{
			SPointInfo* pInfo = &m_spawnPoints[i];

			if(showRadii)
			{
				pRenderAux->DrawSphere(pInfo->pos, pInfo->radius, ColorB(0, 0, 255, 50));
			}
			else
			{
				pRenderAux->DrawSphere(pInfo->pos, 1.f, ColorB(0, 0, 255, 255));
			}

			int numWayLinks = pInfo->wayLinks.size();
			int numSpawnLinks = pInfo->spawnLinks.size();

			for(int j = 0; j < numWayLinks; j++)
			{
				pRenderAux->DrawLine(pInfo->pos, ColorB(0, 0, 255, 255), m_wayPoints[pInfo->wayLinks[j].index].pos, ColorB(0, 0, 255, 255));
			}

			for(int j = 0; j < numSpawnLinks; j++)
			{
				pRenderAux->DrawLine(pInfo->pos, ColorB(0, 0, 255, 255), m_spawnPoints[pInfo->spawnLinks[j]].pos, ColorB(0, 0, 255, 255));
			}

		}

		if(!showRadii)
		{
			if(m_targetWaypointIndex >= 0)
			{
				SPointInfo* pTargetPoint = &m_wayPoints[m_targetWaypointIndex];
				Vec3 targetPos = pTargetPoint->pos;

				pRenderAux->DrawSphere(targetPos, 2.f, ColorB(0, 255, 0, 255));

				if(m_nextTargetWaypointIndex >= 0)
				{
					Vec3 nextTargetPos = m_wayPoints[m_nextTargetWaypointIndex].pos;

					pRenderAux->DrawSphere(nextTargetPos, 1.5f, ColorB(0, 255, 255, 255));
					pRenderAux->DrawLine(targetPos, ColorB(0, 255, 0, 255), nextTargetPos, ColorB(0, 255, 0, 255), 3.f);
					
					const int numWayLinks = pTargetPoint->wayLinks.size();

					for(int i = 0; i < numWayLinks; i++)
					{
						if(pTargetPoint->wayLinks[i].index == m_nextTargetWaypointIndex)
						{
							const int numValidLinks = pTargetPoint->wayLinks[i].validLinks.size();

							for(int j = 0; j < numValidLinks; j++)
							{
								Vec3 linkPos = m_wayPoints[pTargetPoint->wayLinks[i].validLinks[j]].pos;
								Vec3 direction = (linkPos - nextTargetPos);
								direction.SetLength(2.5f);

								pRenderAux->DrawLine( nextTargetPos, ColorB(0, 255, 255, 255), linkPos - direction, ColorB(0, 255, 255, 255), 3.f);
								pRenderAux->DrawCone( linkPos - direction, direction, 2.5f, 2.5f, ColorB(0, 255, 255, 255));
							}
						}
					}
				}
			}

			if(m_targetSpawnpointIndex >= 0)
			{
				pRenderAux->DrawSphere(m_spawnPoints[m_targetSpawnpointIndex].pos, 1.5f, ColorB(0, 255, 0, 255));
			}
		}

		pRenderAux->SetRenderFlags(originalRenderFlags);
	}
	else if(pPerkVars->perk_alienGunship_debugInfo == 4)
	{
		if(IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(m_gunshipId))
		{
			CryWatch("Damage Fraction: %.4f", pVehicle->GetDamageRatio(true));
		}

		int numEnemies = m_ignoreEnemies.size();

		for(int i = 0; i < numEnemies; i++)
		{
			if(IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_ignoreEnemies[i].enemyId))
			{
				pRenderAux->DrawSphere(pEntity->GetWorldPos(), 1.f, ColorB(255, 0, 0, 255));	
			}	
		}
	}
}

//------------------------------------------------------------------------
void CAlienGunshipManager::SetState(const EAGM_State newState)
{
	if(newState != m_state)
	{
		switch(newState)
		{
		case eAGMState_Entering:
			break;
		case eAGMState_Roaming:
			{
				CAudioSignalPlayer::JustPlay("AlienGunshipMP_Roaming", m_gunshipId);

				if (!IsFriendlyToLocalPlayer())
				{
					BATTLECHATTER_NEAREST_ACTOR(BC_SeeGunship);
				}
				m_numPlayersKilledThisTime=0;
			}
			break;
		case eAGMState_Leaving:
			{
				CAudioSignalPlayer::JustPlay("AlienGunshipMP_Leave", m_gunshipId);

				EntityId localClientId = g_pGame->GetClientActorId();
				CGameRules *pGameRules = g_pGame->GetGameRules();
				CryLog("CAlienGunshipManager::SetState() gunship is leaving with owner=%d (%s) isLocalClient=%d; numKilled=%d", m_gunshipOwnerId, pGameRules->GetEntityName(m_gunshipOwnerId), m_gunshipOwnerId == localClientId, m_numPlayersKilledThisTime);
				
				if (m_gunshipOwnerId == localClientId)
				{
					// this is our local players gunship. Report announcements based off of number of people killed
					int index = min((int)m_numPlayersKilledThisTime, (MAX_NUM_COMPLETED_ANNOUNCEMENTS-1));
					const char *pAnnouncement = s_completedAnnounceArray[index];
					CAnnouncer::GetInstance()->Announce(pAnnouncement, CAnnouncer::eAC_inGame);
				}
			}
			break;
		case EAGMState_None:
			ClearGunship();
			break;
		}

		m_state = newState;
	}
}

//------------------------------------------------------------------------
void CAlienGunshipManager::UpdateScanningAudio()
{
	const bool isPlaying = m_scanningSignal.IsPlaying();
	if(m_cloakedTargetLockLostTimer > 0.1f)
	{
		if(m_cloakedTargetLockLostTimer > CPerkManager::GetInstance()->GetVars()->perk_alienGunship_targetCloakedSecondaryFireTime && isPlaying)
		{
			m_scanningSignal.Stop(m_gunshipId);
			CAudioSignalPlayer::JustPlay("AlienGunshipMP_ScanStop", m_gunshipId);
		}
		else if(!isPlaying)
		{
			m_scanningSignal.Play(m_gunshipId);
		}
	}
	else if(isPlaying)
	{
		m_scanningSignal.Stop(m_gunshipId);
	}
}

//------------------------------------------------------------------------
void CAlienGunshipManager::EntityRevived(EntityId entityId)
{
	if (m_gunshipId)
	{
		AddToIgnoreList(entityId, CPerkManager::GetInstance()->GetVars()->perk_alienGunship_spawnIgnoreTime, true);
	}
}

//------------------------------------------------------------------------
void CAlienGunshipManager::AddToRadar(const bool enable)
{
	SHUDEvent hudevent(enable ? eHUDEvent_AddEntity : eHUDEvent_RemoveEntity);
	hudevent.AddData(SHUDEventData((int) m_gunshipId));
	CHUDEventDispatcher::CallEvent(hudevent);
}

void CAlienGunshipManager::AnnounceAlienGunship()
{
  AddToRadar(true);

	if(m_state == eAGMState_Entering)
	{	
		CGameRules* pGameRules = g_pGame->GetGameRules();
		CRY_ASSERT(m_gunshipOwnerId != 0);

		CAnnouncer::GetInstance()->Announce(m_gunshipOwnerId, "AlienGunship", CAnnouncer::eAC_inGame);
		CAudioSignalPlayer::JustPlay("AlienGunshipMP_Enter", m_gunshipId);

		EntityId clientId = gEnv->pGame->GetIGameFramework()->GetClientActorId();
		if(m_gunshipOwnerId == clientId)
		{
			SHUDEventWrapper::GameStateNotify("@ui_msg_gunship_inbound_now");
			if(pGameRules && gEnv->IsClient())
			{
				CAudioSignalPlayer::JustPlay("Multiplayer_Music_FriendlyGunship");
			}
		}
		else
		{
			if(m_localRequest)
			{
				SHUDEventWrapper::GameStateNotify("@ui_msg_gunship_inbound");
			}

			if(pGameRules && gEnv->IsClient())
			{
				int clientTeam = 0;
				int gunshipTeam = 0;
				clientTeam =  pGameRules->GetTeam(clientId);
				gunshipTeam =  pGameRules->GetTeam(m_gunshipOwnerId);

				if(clientTeam != 0 && gunshipTeam == clientTeam)
				{
					CAudioSignalPlayer::JustPlay("Multiplayer_Music_FriendlyGunship");
				}
				else
				{
					CAudioSignalPlayer::JustPlay("Multiplayer_Music_EnemyGunship");
				}
			}
		}
	}

	m_localRequest = false;
}

void CAlienGunshipManager::InitClient(int channelID)
{
	if(m_gunshipId)
	{
		if(m_gunshipOwnerId)
		{
			CPlayer *pPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_gunshipOwnerId));
			IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_gunshipId);
			if(pEntity != NULL && pPlayer != NULL)
			{
				pPlayer->GetGameObject()->InvokeRMIWithDependentObject(CPlayer::ClSetupGunship(), CPlayer::GunshipParams(pEntity->GetWorldPos(), pEntity->GetRotation(), m_gunshipId, m_state == eAGMState_Entering), eRMI_ToClientChannel, m_gunshipId, channelID);
			}
		}
		else
		{
			CGameRules* pGameRules = g_pGame->GetGameRules();

			pGameRules->GetGameObject()->InvokeRMIWithDependentObject(CGameRules::ClHideGunship(), CGameRules::EntityParams(m_gunshipId), eRMI_ToClientChannel, m_gunshipId, channelID);
		}
	}
}

void CAlienGunshipManager::SetOwner(EntityId ownerId)
{
	CryLog("[AlienGunship] SetOwner %d", ownerId);

	m_gunshipOwnerId = ownerId;
	
	if(m_gunshipInitialised)
	{
		CItem* pPrimary = static_cast<CItem*>(g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(m_primaryWeaponId));
		CItem* pSecondary = static_cast<CItem*>(g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(m_secondaryWeaponId));

		if(pPrimary)
		{
			pPrimary->SetOwnerId(m_gunshipOwnerId);
		}

		if(pSecondary)
		{
			pSecondary->SetOwnerId(m_gunshipOwnerId);
		}
	}

	if(m_gunshipOwnerId)
	{
		m_gunshipTeam = g_pGame->GetGameRules()->GetTeam(m_gunshipOwnerId);
	}
}

void CAlienGunshipManager::ClSetupGunship(EntityId ownerId, Vec3 position, Quat rotation, EntityId gunshipId, bool isEntering)
{
	CryLog("[AlienGunship] ClSetupGunship %d", ownerId);

	m_gunshipId = gunshipId;

	if(!m_gunshipInitialised)
	{
		InitialiseVehicle();
	}

	SetOwner(ownerId);
	
	if(isEntering)
	{
		SetState(eAGMState_Entering);
	}
	
	AnnounceAlienGunship();

	if(IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(m_gunshipId))
	{
		pVehicle->GetEntity()->Hide(false);
		pVehicle->GetEntity()->SetPosRotScale(position, rotation, Vec3(1.f, 1.f, 1.f));

		ResetVehicle(pVehicle);
	}
}

void CAlienGunshipManager::ClHideGunship(EntityId gunshipId)
{
	CRY_ASSERT(m_gunshipId == 0);
	m_gunshipId = gunshipId;

	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(gunshipId);

	CRY_ASSERT(pEntity);

	if(!m_gunshipInitialised)
	{
		InitialiseVehicle();
	}

	if(pEntity)
	{
		pEntity->Hide(true);
	}
}

void CAlienGunshipManager::PlayerLeft(EntityId playerId)
{
	if(m_gunshipOwnerId == playerId)
	{
		CryLog("[AlienGunshipManager] PlayerLeft gunship owner %d has left, clearing...", playerId);

		SetOwner(0);

		if (m_state != eAGMState_Leaving)
		{
			if(IEntity* pGunshipEntity = gEnv->pEntitySystem->GetEntity(m_gunshipId))
			{
				SetState(eAGMState_Leaving);
				m_targetWaypointIndex = -1;
				ClearTarget();

				Matrix34 worldTM = pGunshipEntity->GetWorldTM();
				CalculateLeavingRoute(worldTM.GetTranslation(), worldTM.GetColumn1());

				CHANGED_NETWORK_STATE(g_pGame->GetGameRules(), ASPECT_ALIEN_GUNSHIP);
			}		
		}
	}
}

void CAlienGunshipManager::OnChangedTeam(EntityId entityId, int oldTeamId, int newTeamId)
{
	bool ownerChanged = entityId == m_gunshipOwnerId;
	
	if(ownerChanged || entityId == g_pGame->GetIGameFramework()->GetClientActorId())
	{
		if(ownerChanged)
		{
			m_gunshipTeam = newTeamId;
		}

		IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(m_gunshipId);

		if(pVehicle && m_gunshipOwnerId)
		{
			ResetVehicle(pVehicle);
		}
	}
}

void CAlienGunshipManager::OnEntityKilled(const HitInfo &hitInfo)
{
	if (m_state == eAGMState_Roaming)
	{
		if (hitInfo.weaponClassId == m_primaryWeaponClassId || hitInfo.weaponClassId == m_secondaryWeaponClassId)
		{
			m_numPlayersKilledThisTime++;
		}
	}
}

void CAlienGunshipManager::OnHostMigrationInitiated()
{
	m_hostMigrationCachedGunshipId = m_gunshipId;
	m_hostMigrationCachedPrimaryWeaponId = m_primaryWeaponId;
	m_hostMigrationCachedSecondaryWeaponId = m_secondaryWeaponId;
	m_hostMigrationCachedInitialised = m_gunshipInitialised;

	m_gunshipInitialised = false;
	m_primaryWeaponId = 0;
	m_secondaryWeaponId = 0;
	m_gunshipId = 0;
}

void CAlienGunshipManager::OnHostMigrationPromoteToServer()
{
	// If the weapons have been initialised again, they will be attached to the wrong entity, remove them
	ClearWeapons(m_primaryWeaponId, m_secondaryWeaponId);
	// Note: Don't remove the gunship - this will have already been done

	m_gunshipId = m_hostMigrationCachedGunshipId;
	m_primaryWeaponId = m_hostMigrationCachedPrimaryWeaponId;
	m_secondaryWeaponId = m_hostMigrationCachedSecondaryWeaponId;
	m_gunshipInitialised = m_hostMigrationCachedInitialised;

	m_hostMigrationCachedGunshipId = 0;
	m_hostMigrationCachedInitialised = false;
	m_hostMigrationCachedPrimaryWeaponId = 0;
	m_hostMigrationCachedSecondaryWeaponId = 0;

	if (m_gunshipId)
	{
		IEntity *pGunshipEntity = gEnv->pEntitySystem->GetEntity(m_gunshipId);
		if (pGunshipEntity)
		{
			if (m_state == eAGMState_Entering)
			{
				if ((m_targetWaypointIndex < 0) && (m_targetSpawnpointIndex < 0))
				{
					const Vec3 worldPos = pGunshipEntity->GetWorldPos();
					const int numSpawnPoints = m_numStartSpawns;
					int closestIndex = 0;
					float closestDistSqr = FLT_MAX;
					for (int i = 0; i < numSpawnPoints; ++ i)
					{
						float distSqr = m_spawnPoints[i].pos.GetSquaredDistance(worldPos);
						if (distSqr < closestDistSqr)
						{
							closestDistSqr = distSqr;
							closestIndex = i;
						}
					}

					Vec3 targetPos;
					InitialiseRoute(closestIndex, targetPos);
				}
			}
		}
	}
}

void CAlienGunshipManager::OnHostMigrationFinished()
{
	if (!gEnv->bServer)
	{
		ClearWeapons(m_hostMigrationCachedPrimaryWeaponId, m_hostMigrationCachedSecondaryWeaponId);
		// Note: Don't remove the gunship - this will have already been done
	}

	m_hostMigrationCachedGunshipId = 0;
	m_hostMigrationCachedPrimaryWeaponId = 0;
	m_hostMigrationCachedSecondaryWeaponId = 0;
	m_hostMigrationCachedInitialised = false;
}
