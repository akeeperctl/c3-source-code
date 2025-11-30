/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2004.
-------------------------------------------------------------------------
$Id: PlayerHologram.cpp$
$DateTime$
Description: Hologram player, a visual entity fired from the Hologram weapon mode

-------------------------------------------------------------------------
History:
- 01/04/2009 16:23:50: Created by Tom Berry

*************************************************************************/

#include "StdAfx.h"
#include "PlayerHologram.h"
#include "HologramPlayerInput.h"
#include "NetPlayerInput.h"
#include "GameActions.h"
#include "Audio/AudioSignalPlayer.h"
#include "Item.h"
#include "GameCVars.h"
#include "HUD/HUDEventWrapper.h"
#include "RecordingSystem.h"
#include "HologramManager.h"
#include "GameRules.h"
#include "ActorManager.h"

CPlayerHologram::CPlayerHologram() 
: 
	CPlayer(), 
	m_done(false), 
	m_moving(false),
	m_targetFacing(0.0f, 1.0f, 0.0f), 
	m_lastPosition(0.0f, 0.0f, 0.0f),
	m_newLookFacing(0.f, 1.f, 0.f),
	m_currentLookFacing(0.f,1.f,0.f),
	m_initialised(false),
	m_checkProxTimer(0.f),
	m_lifetime(0.f),
	m_blockedTime(0.f),
	m_updateLookTimer(0.f),
	m_registered(false),
	m_flickerCount(0),
	m_owner(0)
{
	m_crouch = (rand()%2) == 0;
	if (gEnv->bServer)
		m_pPlayerInput.reset(new CHologramPlayerInput(this));
	else
		m_pPlayerInput.reset(new CNetPlayerInput(this));
}

CPlayerHologram::~CPlayerHologram()
{
	SHUDEventWrapper::OnRemoveObjective(GetEntityId());

	UnregisterHologram();

	m_hologramGameEffect.Release();

	CRecordingSystem *pRecordingSystem = g_pGame->GetRecordingSystem();
	if (pRecordingSystem)
	{
		pRecordingSystem->OnPlayerLeft(GetEntityId());
	}
}

bool CPlayerHologram::Init(IGameObject * pGameObject)
{
	CHologramManager* pHologramManager = g_pGame->GetGameRules()->GetHologramManager();

	EntityId entityId = pGameObject->GetEntityId();
	CRY_ASSERT_MESSAGE(pHologramManager, "NO HOLOGRAM MANAGER INSTANTIATED");
	if (pHologramManager)
	{
		pHologramManager->RegisterHologram(entityId);
	}
	m_registered = true;

	CRecordingSystem *pRecordingSystem = g_pGame->GetRecordingSystem();
	if (pRecordingSystem)
	{
		pRecordingSystem->OnPlayerJoined(entityId);
	}

	return BaseClass::Init(pGameObject);
}

void CPlayerHologram::UnregisterHologram()
{
	CGameRules* pGameRules = g_pGame->GetGameRules();

	if(m_registered && pGameRules != NULL)
	{
		CHologramManager* pHologramManager = pGameRules->GetHologramManager();

		CRY_ASSERT_MESSAGE(pHologramManager, "NO HOLOGRAM MANAGER INSTANTIATED");
		if (pHologramManager)
		{
			pHologramManager->UnRegisterHologram(GetEntityId());
		}
		m_registered = false;
	}
}

void CPlayerHologram::Terminate()
{
	IEntity *pEntity = GetEntity();
	IScriptTable* pScriptTable = pEntity ? pEntity->GetScriptTable() : 0;

	if (pScriptTable)
	{
		HSCRIPTFUNCTION scriptEvent(NULL);	
		pScriptTable->GetValue("HologramTerm", scriptEvent);

		if (scriptEvent)
			Script::Call(gEnv->pScriptSystem,scriptEvent,pScriptTable);

		gEnv->pScriptSystem->ReleaseFunc(scriptEvent);
	}

	UnregisterHologram();
}

void CPlayerHologram::Update(SEntityUpdateContext& ctx, int updateSlot)
{
	if (!m_initialised)
	{
		Initialise();
		m_initialised = true;
		CAudioSignalPlayer::JustPlay("HologramActivate", GetEntityId());
	}

	CPlayer::Update(ctx, updateSlot);

	const Vec3 kEntityPos = GetEntity()->GetWorldPos();

	if (gEnv->bServer)
	{
		if (!GetPlayerInput() || (GetPlayerInput()->GetType() != IPlayerInput::HOLOGRAM_PLAYER_INPUT))
		{
			m_pPlayerInput.reset( new CHologramPlayerInput(this) );
		}
	}
	else
	{
		if (!GetPlayerInput() || (GetPlayerInput()->GetType() != IPlayerInput::NETPLAYER_INPUT))
		{
			m_pPlayerInput.reset( new CNetPlayerInput(this) );
		}
	}

	if (gEnv->bServer)
	{
		static float REACHED_TARGET_SQR_DIST = (0.25f*0.25f);
		static float DESIRED_SPEED = 1.0f;
		static float MIN_LOOK_TIME = 0.5f;
		static float MAX_LOOK_TIME = 2.f;
		static float MIN_PITCH	   = 0.0f;
		static float MAX_PITCH	   = -15.0f;
		static float MIN_YAW	   = -45.0f;
		static float MAX_YAW	   = 45.0f;

		bool updateInput = (m_done == m_moving);

		if (m_done)
		{
			m_updateLookTimer -= ctx.fFrameTime;
			if (m_updateLookTimer <= 0.0f)
			{
				float baseYaw = atan2_tpl(m_targetFacing.x, m_targetFacing.y);
				float pitch   = DEG2RAD(Random(MIN_PITCH, MAX_PITCH));
				float yaw     = baseYaw + DEG2RAD(Random(MIN_YAW, MAX_YAW));
				
				Quat rotation;
				Vec3 YAxis(0.0f, 1.0f, 0.0f);
				rotation.SetRotationXYZ(Ang3(0.0f, pitch, yaw));
				m_newLookFacing = YAxis * rotation;
				m_updateLookTimer = Random(MIN_LOOK_TIME, MAX_LOOK_TIME);
			}

			updateInput = true;
			m_currentLookFacing.SetSlerp(m_currentLookFacing, m_newLookFacing, 3.f*ctx.fFrameTime);
		}
		else
		{
			Vec3 curPos = kEntityPos;
			
			if(m_lifetime >= g_pGameCVars->g_hologram_initialNoMovementCheckTime)
			{
				if (m_lastPosition.GetSquaredDistance2D(curPos) < g_pGameCVars->g_hologram_negligibleMovementSqrd)
				{
					m_blockedTime += ctx.fFrameTime;
				}
				else
				{
					m_blockedTime = 0.0f;
				}
			}
			else
			{
				m_lifetime += ctx.fFrameTime;
			}
			
			m_lastPosition = curPos;

			if ((m_blockedTime > g_pGameCVars->g_hologram_maxBlockedTime) || (m_targetPosition.GetSquaredDistance2D(kEntityPos) <= REACHED_TARGET_SQR_DIST))
			{
				//--- Send our target position to the script
				IEntity *pEntity = GetEntity(); 
				IScriptTable* pScriptTable = pEntity ? pEntity->GetScriptTable() : 0;

				if (pScriptTable)
				{
					HSCRIPTFUNCTION scriptEvent(NULL);	
					pScriptTable->GetValue("HologramAtTarget", scriptEvent);

					if (scriptEvent)
						Script::Call(gEnv->pScriptSystem,scriptEvent,pScriptTable);

					gEnv->pScriptSystem->ReleaseFunc(scriptEvent);
				}

				m_done = true;
				updateInput = true;
			}
		}


		if (updateInput)
		{
			static bool USINGLOOKIK		 = true;
			static bool SET_PSUEDO_SPEED = true;
			static bool SET_AIMING		 = true;
			Vec3 dir = m_targetPosition - kEntityPos;
			dir.z = 0.0f;
			dir.Normalize();
			Quat worldRot = GetBaseQuat();
			SSerializedPlayerInput input;
			if (m_done)
			{
				input.stance		= m_crouch ? STANCE_CROUCH : STANCE_STAND;
				input.deltaMovement.Set(0.0f, 0.0f, 0.0f);
				input.lookDirection = m_currentLookFacing;
				input.bodyDirection = m_targetFacing;
				if (SET_PSUEDO_SPEED)
					input.pseudoSpeed   = 0.0f;
				m_moving = false;
			}
			else
			{
				m_targetFacing		= dir;
				m_currentLookFacing		= dir;
				input.stance		= STANCE_STAND;
				input.deltaMovement = dir * DESIRED_SPEED;
				input.lookDirection = m_currentLookFacing;
				input.bodyDirection = m_targetFacing;
				if (SET_PSUEDO_SPEED)
					input.pseudoSpeed   = DESIRED_SPEED;
				m_moving = true;
			}
			input.sprint		= false;
			input.usinglookik   = USINGLOOKIK;
			input.aiming		= SET_AIMING;

			GetPlayerInput()->SetState(input);
		}

		if((m_checkProxTimer += ctx.fFrameTime) > 0.5f)
		{
			m_checkProxTimer -= 0.25f;

			if(CActorManager::GetActorManager()->GetDistSqToClosestActor(kEntityPos) < 1.0f)
			{
				InitiateFlicker();
			}
		}
	}
}

void CPlayerHologram::Revive( EReasonForRevive reasonForRevive )
{
	CPlayer::Revive(reasonForRevive);

	if(m_pNanoSuit == NULL)
	{
		if(!m_pSuitVisor)
		{
			m_pSuitVisor = new CSuitVisorLayer();
		}

		//TODO AB: Make this use the player's suit type (only needed if other types can use holograms)
		m_pNanoSuit = new CNanoSuit(*this, *m_pSuitVisor, eNanoSuitType_Standard);

		// Set random suit mode
		ENanoSuitMode mode = (ENanoSuitMode)Random(eNanoSuitMode_Stealth);
		m_pNanoSuit->ActivateMode(mode);
	}
}

void CPlayerHologram::SetTarget(const Vec3 &targetPos)
{
	m_targetPosition = targetPos;

	//--- Send our target position to the script
	IEntity *pEntity = GetEntity(); 
	IScriptTable* pScriptTable = pEntity ? pEntity->GetScriptTable() : 0;

	if (pScriptTable)
	{
		HSCRIPTFUNCTION scriptEvent(NULL);	
		pScriptTable->GetValue("HologramInit", scriptEvent);

		if (scriptEvent)
			Script::Call(gEnv->pScriptSystem,scriptEvent,pScriptTable,targetPos);

		gEnv->pScriptSystem->ReleaseFunc(scriptEvent);
	}
}

void CPlayerHologram::SetOwner(EntityId owner)
{
	m_owner = owner;

	CPlayer* pPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_owner));
	if(pPlayer)
	{
		m_mpModelIndex = pPlayer->GetMPModelIndex();
	}
}

EntityId CPlayerHologram::GetOwner()
{
	return m_owner;
}

void CPlayerHologram::Physicalize(EStance stance)
{
	BaseClass::Physicalize(stance);

	IEntity *pEntity = GetEntity(); 
	IPhysicalEntity* pPhysicalEntity = pEntity->GetPhysics();
	ISkeletonPose* pSkeleton = pEntity->GetCharacter(0)->GetISkeletonPose();

	//slight hack using layer _FlowGraph to ensure it isn't overridden by the game 
	m_pAnimatedCharacter->RequestPhysicalColliderMode(eColliderMode_Disabled, eColliderModeLayer_FlowGraph, "CPlayerHologram::Physicalize");

	if (pPhysicalEntity)
	{
		//Setup correct collisions
		pe_player_dynamics pd;
		pd.collTypes = ent_static|ent_terrain|ent_rigid|ent_sleeping_rigid;
		pd.mass = 0;
		pPhysicalEntity->SetParams(&pd);

		pe_params_part pp;
		pp.flagsAND = ~geom_colltype_player;
		pPhysicalEntity->SetParams(&pp);

		pe_params_flags pf;
		pf.flagsAND = ~(lef_push_objects | lef_push_players | pef_log_collisions);
		pPhysicalEntity->SetParams(&pf);

		pSkeleton->DestroyCharacterPhysics(0);
	}
		IAnimationPoseBlenderDir *pIPoseBlenderAim = pSkeleton->GetIPoseBlenderAim();
		if (pIPoseBlenderAim)
			pIPoseBlenderAim->SetPolarCoordinatesSmoothTimeSeconds(0.f);
}

bool CPlayerHologram::NetSerialize( TSerialize ser, EEntityAspects aspect, uint8 profile, int flags )
{
	//We only care about the input, the current weapon and the physics
	if(aspect == eEA_GameClientM || aspect == CPlayer::ASPECT_INPUT_CLIENT || aspect == eEA_Physics)
		if (!CPlayer::NetSerialize(ser, aspect, profile, flags))
			return false;

	bool reading=ser.IsReading();

	if (aspect == eEA_Physics)
	{
		ser.Value("targetPosition", m_targetPosition, 'wrld');

		if(reading)
		{
			SetTarget(m_targetPosition);
		}
	}

	if(aspect == ASPECT_FLICKER)
	{
		ser.Value("flicker", static_cast<CPlayerHologram*>(this), &CPlayerHologram::NetGetFlickerCount, &CPlayerHologram::NetSetFlickerCount, 'ui2');
		ser.Value("ownerid", m_owner, 'eid');
	}

	return true;
}

void CPlayerHologram::SetParamsFromLua(SmartScriptTable &rTable)
{
	Vec3 targetPos;
	bool yesno;
	if(rTable->GetValue("setTarget", targetPos ))
	{
		//CryLog("Setting Target: (%f, %f, %f)", targetPos.x, targetPos.y, targetPos.z);
	}
	else if (rTable->GetValue("cloak", yesno ))
	{
		if(yesno == true)
		{
			Shutdown();
		}
	}

	CPlayer::SetParamsFromLua(rTable);
}

void CPlayerHologram::InitiateFlicker()
{
	m_hologramGameEffect.ApplyInterference();

	CAudioSignalPlayer::JustPlay("HologramFlicker", GetEntityId());

	CRecordingSystem* pRecordingSystem = g_pGame->GetRecordingSystem();
	if (pRecordingSystem)
	{
		pRecordingSystem->OnHologramFlicker(GetEntityId());
	}

	if(gEnv->bServer)
	{
		m_flickerCount = (m_flickerCount + 1) % kMaxFlickerCount;
		CHANGED_NETWORK_STATE(this, ASPECT_FLICKER);
	}
}

void CPlayerHologram::Shutdown()
{
	m_hologramGameEffect.Shutdown();

	CRecordingSystem* pRecordingSystem = g_pGame->GetRecordingSystem();
	if (pRecordingSystem)
	{
		pRecordingSystem->OnHologramShutdown(GetEntityId());
	}
}

void CPlayerHologram::Initialise()
{
	SHologramGameEffectParams hologramInitParams;
	hologramInitParams.entityId = GetEntityId();
	m_hologramGameEffect.Initialise(&hologramInitParams);
	m_hologramGameEffect.SetActive(true);
	m_hologramGameEffect.Startup();

	// Register with the RecordingSystem for Mann events.
	if(m_pAnimatedCharacter)
	{
		if(IActionController* pActionController = m_pAnimatedCharacter->GetActionController())
		{
			if(CRecordingSystem *pRecordingSystem = g_pGame->GetRecordingSystem())
			{
				CReplayMannListener *pListener = new CReplayMannListener(GetEntityId(), *pRecordingSystem);
				pActionController->RegisterListener(pListener);
				pRecordingSystem->RegisterReplayMannListener(*pListener);
			}
		}
	}

	Physicalize(m_stance);
}

void CPlayerHologram::SetHealth( float health )
{
	if(health == 0.0f)
	{
		CAudioSignalPlayer::JustPlay("HologramDeactivate", GetEntityId());
	}
}

void CPlayerHologram::OnChangeTeam()
{
	SetMultiplayerModelName();

	// Set Team number in hologram game effect
	CGameRules* gameRules = g_pGame->GetGameRules();
	if(gameRules)
	{
		int teamNum = gameRules->GetTeam(GetEntityId());
		m_hologramGameEffect.SetTeamNum(teamNum);
	}

	if(IsFriendlyEntity(g_pGame->GetIGameFramework()->GetClientActorId()))
	{
		SHUDEventWrapper::OnNewObjective(GetEntityId(), EGRMO_FriendlyHolo);
	}
}

uint8 CPlayerHologram::NetGetFlickerCount() const
{
	return m_flickerCount;
}

void CPlayerHologram::NetSetFlickerCount(uint8 count)
{
	if(count != m_flickerCount)
	{
		m_flickerCount = count;
		InitiateFlicker();
	}
}
