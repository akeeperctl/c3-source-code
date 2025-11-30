/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2009.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: A pod dropped from a floating ship to transport an Alien into the combat zone.

-------------------------------------------------------------------------
History:
- 02:15:2009: Created by Kevin Kirst

*************************************************************************/

#include "StdAfx.h"
#include "AlienDropPod.h"
#include "../GameRules.h"
#include "IAIObject.h"
#include "GamePhysicsSettings.h"

//////////////////////////////////////////////////////////////////////////
namespace ADP
{
	void RegisterEvents( IGameObjectExtension& goExt, IGameObject& gameObject )
	{
		const int eventID = eGFE_OnCollision;
		gameObject.UnRegisterExtForEvents( &goExt, NULL, 0 );
		gameObject.RegisterExtForEvents( &goExt, &eventID, 1 );
	}

	void SendScriptEvent( IEntity* const pEntity, const char* const eventName )
	{
		CRY_ASSERT( pEntity );

		SEntityEvent event( ENTITY_EVENT_SCRIPT_EVENT );
		event.nParam[ 0 ] = ( INT_PTR )( eventName );
		event.nParam[ 1 ] = IEntityClass::EVT_BOOL;
		bool value = true;
		event.nParam[ 2 ] = ( INT_PTR )( &value );
		pEntity->SendEvent( event );
	}
}
//////////////////////////////////////////////////////////////////////////
SAlienPodLaunchProperties::SAlienPodLaunchProperties()
: targetWorldPos(0.0, 0.0f, 0.0f)
, forwardDir(0.0, 0.0f, 1.0f)
, groupId(0), podId(0)
, linkedAIEntityId(0)
, canSpawnAI(false)
{
}

//////////////////////////////////////////////////////////////////////////
IAlienDropPodListener::~IAlienDropPodListener()
{
}

//////////////////////////////////////////////////////////////////////////
CAlienDropPod::CAlienDropPod()
: m_buryDepth(0.0f), m_openDelay(0.0f)
, m_currentState(eState_Init)
, m_stateTimer(0.0f)
, m_traileParticleEmitterSlot(-1)
, m_landForceFeedbackFxId(InvalidForceFeedbackFxId), m_openForceFeedbackFxId(InvalidForceFeedbackFxId)
, m_collisionWorldPos(0.0f, 0.0f, 0.0f)
, m_distanceToTargetSquared(0.0f)
{
	m_states[eState_ReadyToLaunch]	= State(NULL, NULL, NULL);
	m_states[eState_Launching]			= State(&CAlienDropPod::EnterState_Launching, &CAlienDropPod::ExitState_Launching, &CAlienDropPod::UpdateState_Launching);
	m_states[eState_Resting]				= State(&CAlienDropPod::EnterState_Resting, NULL, &CAlienDropPod::UpdateState_Resting);
	m_states[eState_Opening]				= State(NULL, NULL, NULL);
	m_states[eState_Finished]				= State(&CAlienDropPod::EnterState_Finished, NULL, NULL);
	m_states[eState_SelfDestruct]		= State(NULL, NULL, &CAlienDropPod::UpdateState_SelfDestruct);
}

//////////////////////////////////////////////////////////////////////////
CAlienDropPod::~CAlienDropPod()
{
	if(CGameRules *pGameRules = g_pGame->GetGameRules())
	{
		pGameRules->RemoveHitListener(this);
	}

	const EntityId	entityId = GetEntityId();

	for(TListenerVector::iterator itListener = m_listeners.begin(), itListenerEnd = m_listeners.end(); itListener != itListenerEnd; ++ itListener)
	{
		if(IAlienDropPodListener *pListener = *itListener)
		{
			pListener->OnPodDestroyed(this, m_launchProperties.podId, entityId);
		}
	}

	stl::find_and_erase_all(m_listeners, NULL);
}

//////////////////////////////////////////////////////////////////////////
bool CAlienDropPod::Init(IGameObject *pGameObject)
{
	SetGameObject(pGameObject);

	SmartScriptTable	pScriptTable;

	if(GetScriptTable("General", pScriptTable))
	{
		pScriptTable->GetValue("buryDepth", m_buryDepth);
		pScriptTable->GetValue("openDelay", m_openDelay);
	}

	IForceFeedbackSystem	*pForceFeedbackSystem = g_pGame->GetIGameFramework()->GetIForceFeedbackSystem();

	m_landForceFeedbackFxId	= pForceFeedbackSystem->GetEffectIdByName("alienDropPodLand");
	m_openForceFeedbackFxId	= pForceFeedbackSystem->GetEffectIdByName("alienDropPodOpen");

	SetState(eState_ReadyToLaunch);

	return true;
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::InitClient(int channelId)
{
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::PostInit(IGameObject *pGameObject)
{
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::PostInitClient(int channelId)
{
}

//////////////////////////////////////////////////////////////////////////
bool CAlienDropPod::ReloadExtension(IGameObject *pGameObject, const SEntitySpawnParams &params)
{
	ResetGameObject();

	CRY_ASSERT_MESSAGE(false, "CAlienDropPod::ReloadExtension not implemented");

	return false;
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::PostReloadExtension(IGameObject *pGameObject, const SEntitySpawnParams &params)
{
}

//////////////////////////////////////////////////////////////////////////
bool CAlienDropPod::GetEntityPoolSignature(TSerialize signature)
{
	CRY_ASSERT_MESSAGE(false, "CAlienDropPod::GetEntityPoolSignature not implemented");

	return true;
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::Release()
{
	delete this;
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::FullSerialize(TSerialize serializer)
{
	serializer.Value("m_launchProperties.groupId", m_launchProperties.groupId);
	serializer.Value("m_launchProperties.linkedAIEntityId", m_launchProperties.linkedAIEntityId);
	serializer.Value("m_launchProperties.canSpawnAI", m_launchProperties.canSpawnAI);

	if(serializer.IsReading())
	{
		EState	state = eState_Init;

		serializer.EnumValue("m_currentState", state, eState_Init, eState_Count);

		SetState(state);
	}
	else
	{
		serializer.EnumValue("m_currentState", m_currentState, eState_Init, eState_Count);
	}

	if (m_currentState>=eState_Launching) // assuming all states that are part of the launching/opening sequence are after this in the enum
	{
		serializer.Value( "targetWorldPos", m_launchProperties.targetWorldPos );
		serializer.Value( "forwardDir", m_launchProperties.forwardDir );
		serializer.Value( "territory", m_launchProperties.territory );
		serializer.Value( "wave", m_launchProperties.wave );
		serializer.Value( "podId", m_launchProperties.podId );
		serializer.Value( "stateTimer", m_stateTimer );
	}
}

//////////////////////////////////////////////////////////////////////////
bool CAlienDropPod::NetSerialize(TSerialize serializer, EEntityAspects aspect, uint8 profile, int flags)
{
	return true;
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::PostSerialize()
{
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::SerializeSpawnInfo(TSerialize serializer)
{

}

//////////////////////////////////////////////////////////////////////////
ISerializableInfoPtr CAlienDropPod::GetSpawnInfo()
{
	return 0;
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::Update(SEntityUpdateContext &context, int updateSlot)
{
	m_stateTimer += context.fFrameTime;

	if((m_currentState > eState_Init) && (m_currentState < eState_Count) && m_states[m_currentState].update)
	{
		(this->*m_states[m_currentState].update)();
	}
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::PostUpdate(float frameTime)
{
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::PostRemoteSpawn()
{
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::HandleEvent(const SGameObjectEvent &event)
{
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::ProcessEvent(SEntityEvent &event)
{
	if(event.event == ENTITY_EVENT_RESET)
	{
		SetState(eState_ReadyToLaunch);
	}
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::SetChannelId(uint16 id)
{
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::SetAuthority(bool authority)
{
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::GetMemoryUsage(ICrySizer *pSizer) const
{
	pSizer->Add(*this);
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::OnHit(const HitInfo &hit)
{
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::OnExplosion(const ExplosionInfo &explosionInfo)
{
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::OnServerExplosion(const ExplosionInfo &explosionInfo)
{
	if((m_currentState == eState_Resting) && (explosionInfo.weaponId == GetEntityId()))
	{
		SetState(eState_Finished);
	}
}

//////////////////////////////////////////////////////////////////////////
bool CAlienDropPod::Launch(const SAlienPodLaunchProperties &launchProperties, EntityId dropshipEntityId)
{
	if((m_currentState == eState_ReadyToLaunch) && gEnv->bServer)
	{
		m_launchProperties = launchProperties;

		Physicalize(dropshipEntityId);

		SetState(eState_Launching);

		return true;
	}
	else
	{
		return false;
	}
}

//////////////////////////////////////////////////////////////////////////
bool CAlienDropPod::AddListener(IAlienDropPodListener *pListener)
{
	return stl::push_back_unique(m_listeners, pListener);
}

//////////////////////////////////////////////////////////////////////////
bool CAlienDropPod::RemoveListener(IAlienDropPodListener *pListener)
{
	for(TListenerVector::iterator iListener = m_listeners.begin(), iEndListener = m_listeners.end(); iListener != iEndListener; ++ iListener)
	{
		if(*iListener == pListener)
		{
			*iListener = NULL;

			return true;
		}
	}

	return false;
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::EnterState_Launching()
{
	ADP::RegisterEvents( *this, *GetGameObject() );

	// Get pointers to entity and game object.

	IEntity			*pEntity = GetEntity();

	IGameObject	*pGameObject = GetGameObject();

	// Get world position.

	const Vec3	worldPos = pEntity->GetWorldPos();

	// Calculate initial world transform matrix.

	const Vec3	direction = (m_launchProperties.targetWorldPos - worldPos).GetNormalizedSafe(), up = -direction;

	Vec3				right, at(0.0f, 0.0f, 1.0f);

	right = at.Cross(up);

	right.Normalize();

	at = up.Cross(right);

	at.Normalize();

	Matrix34		worldTM;

	worldTM.SetColumn(0, right);
	worldTM.SetColumn(1, at);
	worldTM.SetColumn(2, up);

	worldTM.SetTranslation(worldPos);

	pEntity->SetWorldTM(worldTM);

	pGameObject->EnableUpdateSlot(this, 0);

	// If forward direction in not set look at player.

	if(m_launchProperties.forwardDir.IsZero())
	{
		if(IActor *pClientActor = gEnv->pGame->GetIGameFramework()->GetClientActor())
		{
			if(IEntity *pClientEntity = pClientActor->GetEntity())
			{
				const Vec3	&clientWorldPos = pClientEntity->GetWorldPos();

				m_launchProperties.forwardDir.x	= clientWorldPos.x - m_launchProperties.targetWorldPos.x;
				m_launchProperties.forwardDir.y	= clientWorldPos.y - m_launchProperties.targetWorldPos.y;
				m_launchProperties.forwardDir.z	= 0.0f;

				m_launchProperties.forwardDir.Normalize();
			}
		}
	}

	// Hide and deactivate linked AI entity.

	if(IEntity *pLinkedAIEntity = GetLinkedAIEntity())
	{
		pLinkedAIEntity->Hide(true);

		pLinkedAIEntity->Activate(false);

		ADP::SendScriptEvent( pLinkedAIEntity, "DropPod_Launch" );
	}

	// Apply initial movement.

	float force = 1.f;
	SmartScriptTable	pScriptTable;
	if(GetScriptTable("General", pScriptTable))
	{
		pScriptTable->GetValue("force", force);
	}

	m_distanceToTargetSquared = Distance::Point_PointSq(m_launchProperties.targetWorldPos, worldPos);
	ApplyMovement(direction, force);

	// Trigger trail effect.

	m_traileParticleEmitterSlot = TriggerEffect("TrailEffect");

	// Broadcast event to listeners.

	for(TListenerVector::iterator itListener = m_listeners.begin(), itListenerEnd = m_listeners.end(); itListener != itListenerEnd; ++ itListener)
	{
		if(IAlienDropPodListener *pListener = *itListener)
		{
			pListener->OnPodLaunched(this, m_launchProperties.podId, worldPos);
		}
	}

	stl::find_and_erase_all(m_listeners, NULL);
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::UpdateState_Launching()
{
	IEntity* pEntity = GetEntity();

	const Vec3 worldPos = pEntity->GetWorldPos();

	const Vec3 direction = (m_launchProperties.targetWorldPos - worldPos).GetNormalizedSafe();

	const float distanceToTargetSquared = Distance::Point_PointSq(m_launchProperties.targetWorldPos, worldPos);
	if (distanceToTargetSquared > m_distanceToTargetSquared)
	{
		SetState(eState_Resting);
	}
	m_distanceToTargetSquared = distanceToTargetSquared;
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::ExitState_Launching()
{
	// Get pointers to entity and game object.

	IEntity			*pEntity = GetEntity();

	IGameObject	*pGameObject = GetGameObject();

	// De-physicalize.

	SEntityPhysicalizeParams	entityPhysicalizeParams;

	entityPhysicalizeParams.nSlot	= -1;
	entityPhysicalizeParams.type	= PE_NONE; 

	pEntity->Physicalize(entityPhysicalizeParams);

	// Stand almost upright and bury in ground.

	Quat	rotation(pEntity->GetWorldTM());

	rotation.SetSlerp(rotation, Quat(IDENTITY), 0.75f);

	Matrix34	worldTM(rotation);

	worldTM.SetTranslation(m_launchProperties.targetWorldPos - (worldTM.GetColumn2() * m_buryDepth));

	pEntity->SetWorldTM(worldTM);

	// Kill trail effect.

	if(m_traileParticleEmitterSlot != -1)
	{
		pEntity->FreeSlot(m_traileParticleEmitterSlot);

		m_traileParticleEmitterSlot = -1;
	}

	GetGameObject()->UnRegisterExtForEvents( this, NULL, 0 );
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::EnterState_Resting()
{
	// Get pointers to entity and game object.

	IEntity			*pEntity = GetEntity();

	IGameObject	*pGameObject = GetGameObject();

	// Trigger land explosion effect.

	const Matrix34	&worldTM = pEntity->GetWorldTM();

	TriggerEffect("LandExplosion", true, worldTM.GetTranslation(), worldTM.GetColumn2());

	// Shake camera.

	if(IActor *pClientActor = gEnv->pGame->GetIGameFramework()->GetClientActor())
	{
		if(IEntity *pClientEntity = pClientActor->GetEntity())
		{
			float							angle = 0.0f, shift = 0.0f, duration = 0.0f, frequency = 0.0f, range = 0.0f, falloffRange = 0.0f;

			SmartScriptTable	pScriptTable;

			if(GetScriptTable("CameraShake", pScriptTable))
			{
				pScriptTable->GetValue("angle", angle);

				pScriptTable->GetValue("shift", shift);

				pScriptTable->GetValue("duration", duration);

				pScriptTable->GetValue("frequency", frequency);

				pScriptTable->GetValue("range", range);

				pScriptTable->GetValue("falloffRange", falloffRange);
			}

			const Vec3	worldPos = pEntity->GetWorldPos(), clientWorldPos = pClientEntity->GetWorldPos();

			const float	distanceFromClient = (worldPos - clientWorldPos).len();

			if(distanceFromClient <= range)
			{
				float	scale	= CalculateFalloffScale(distanceFromClient, range, falloffRange);

				shift			*= scale;
				duration	*= scale;

				pClientActor->CameraShake(angle, shift, duration, frequency, worldPos, 0);
			}
		}
	}

	// Trigger force feedback.

	TriggerForceFeedback(m_landForceFeedbackFxId);

	// Enable update.

	pGameObject->EnableUpdateSlot(this, 0);

	// Broadcast event to listeners.

	const Vec3	worldPos = worldTM.GetTranslation();

	for (TListenerVector::iterator itListener = m_listeners.begin(), itListenerEnd = m_listeners.end(); itListener != itListenerEnd; ++ itListener)
	{
		if(IAlienDropPodListener *pListener = *itListener)
		{
			pListener->OnPodLanded(this, m_launchProperties.podId, worldPos);
		}
	}

	stl::find_and_erase_all(m_listeners, NULL);
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::UpdateState_Resting()
{
	if(m_stateTimer >= m_openDelay)
	{
		// Disable update.

		GetGameObject()->DisableUpdateSlot(this, 0);

		// Trigger pod open effect.

		if(TriggerEffect("PodOpenExplosion", true, GetEntity()->GetWorldPos(), Vec3Constants<float>::fVec3_OneZ) == -1)
		{
			// Effect failed so just finish now.

			SetState(eState_Finished);
		}
		else
		{
			// Listen for explosions so that we know when its safe to spawn the alien.

			if(CGameRules *pGameRules = g_pGame->GetGameRules())
			{
				pGameRules->AddHitListener(this);
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::EnterState_Finished()
{
	// Disable update.

	GetGameObject()->DisableUpdateSlot(this, 0);

	// Trigger force feedback.

	TriggerForceFeedback(m_openForceFeedbackFxId);

	// Finish.

	Finish();

	// Remove entity from entity system.

	gEnv->pEntitySystem->RemoveEntity(GetEntityId());
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::UpdateState_SelfDestruct()
{
	gEnv->pEntitySystem->RemoveEntity(GetEntityId());
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::Physicalize(EntityId dropshipEntityId)
{
	float							mass = 0.0f, density = 0.0f, damping = 0.0f, waterDamping = 0.0f, waterResistance = 0.0f;

	SmartScriptTable	pScriptTable;

	if(GetScriptTable("Physics", pScriptTable))
	{
		pScriptTable->GetValue("Mass", mass);

		pScriptTable->GetValue("Density", density);

		pScriptTable->GetValue("damping", damping);

		pScriptTable->GetValue("water_damping", waterDamping);

		pScriptTable->GetValue("water_resistance", waterResistance);
	}

	SEntityPhysicalizeParams	physicsParams;

	physicsParams.mass		= 0;
	physicsParams.density	= 0;
	physicsParams.type		= PE_RIGID; 

	IEntity	*pEntity = GetEntity();

	pEntity->Physicalize(physicsParams);

	if(IPhysicalEntity *pPhysics = pEntity->GetPhysics())
	{
		pe_simulation_params	 simulation_params;

		simulation_params.mass		= 0;
		simulation_params.density	= 0;
		simulation_params.damping	= damping;

		pPhysics->SetParams(&simulation_params);

		g_pGame->GetGamePhysicsSettings()->AddCollisionClassFlags(*pPhysics, gcc_alien_drop_pod);

		pe_params_buoyancy	params_buoyancy;

		params_buoyancy.waterDamping		= waterDamping;
		params_buoyancy.waterResistance	= waterResistance;

		if(IEntity *pDropshipEntity = dropshipEntityId ? gEnv->pEntitySystem->GetEntity(dropshipEntityId) : NULL)
		{
			if(IPhysicalEntity *pDropshipPhysics = pDropshipEntity->GetPhysics())
			{
				pe_action_add_constraint	action_add_constraint;

				action_add_constraint.flags		= constraint_inactive | constraint_ignore_buddy | constraint_no_tears;
				action_add_constraint.pBuddy	= pDropshipPhysics;

				action_add_constraint.pt[0].Set(0.0f, 0.0f, 0.0f);

				pPhysics->Action(&action_add_constraint);
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::Finish()
{
	// Setup world transform matrix.

	Vec3	right, at(m_launchProperties.forwardDir), up(0.0f, 0.0f, 1.0f);

	right = at.Cross(up);

	right.Normalize();

	at = up.Cross(right);

	at.Normalize();

	Matrix34		worldTM;

	worldTM.SetColumn(0, right);
	worldTM.SetColumn(1, at);
	worldTM.SetColumn(2, up);

	worldTM.SetTranslation(m_launchProperties.targetWorldPos);

	// Beam linked entity or spawn a new one?

	EntityId	alienEntityId = 0;

	if(IEntity *pLinkedAlienEntity = GetLinkedAIEntity())
	{
		// Activate and then beam (in that order, otherwise physics will beam back when activation completes).

		pLinkedAlienEntity->Hide(false);

		pLinkedAlienEntity->Activate(true);

		pLinkedAlienEntity->SetWorldTM(worldTM);

		ADP::SendScriptEvent( pLinkedAlienEntity, "DropPod_Land" );

		// Set alien entity id.

		alienEntityId = pLinkedAlienEntity->GetId();
	}
	else if(m_launchProperties.canSpawnAI)
	{
		// Read entity archetype from script table.

		char const	*pEntityArchetype = NULL;

		{
			SmartScriptTable	pScriptTable;

			if(GetScriptTable("AlienSpawn", pScriptTable))
			{
				pScriptTable->GetValue("es_entity_archetypes", pEntityArchetype);
			}
		}

		// Spawn entity.

		IEntitySystem				*pEntitySystem = gEnv->pEntitySystem;

		SEntitySpawnParams	entitySpawnParams;

		if(pEntityArchetype && pEntityArchetype[0])
		{
			entitySpawnParams.sName				= pEntityArchetype;
			entitySpawnParams.pArchetype	= pEntitySystem->LoadEntityArchetype(pEntityArchetype);
		}
		else
		{
			entitySpawnParams.sName = "AlienFromDropPod";
		}

		entitySpawnParams.pClass		= pEntitySystem->GetClassRegistry()->GetDefaultClass();
		entitySpawnParams.vPosition	= worldTM.GetTranslation();

		if(IEntity *pNewAlienEntity = entitySpawnParams.pArchetype ? pEntitySystem->SpawnEntity(entitySpawnParams) : NULL)
		{
			// Setup group, territory and wave.

			if(m_launchProperties.groupId > 0)
			{
				if(IAIObject *pNewAlienAI = pNewAlienEntity->GetAI())
				{
					pNewAlienAI->SetGroupId(m_launchProperties.groupId);
				}
			}

			if(IScriptTable *pScriptTable = pNewAlienEntity->GetScriptTable())
			{
				Script::CallMethod(pScriptTable, "SetupTerritoryAndWave", m_launchProperties.territory.c_str(), m_launchProperties.wave.c_str());
			}

			// Set alien entity id.

			alienEntityId = pNewAlienEntity->GetId();
		}
		else
		{
			GameWarning("Alien drop pod failed to spawn the alien using archetype '%s'. If an alien was linked to the pod, it's possible it was killed before the pod was launched.", pEntityArchetype ? pEntityArchetype : "UNKNOWN");
		}
	}

	if(alienEntityId > 0)
	{
		// Ignore collisions with alien.

		if(IPhysicalEntity *pPhysics = GetEntity()->GetPhysics())
		{
			IgnoreEntityCollision(pPhysics, alienEntityId);
		}
	}
	
	// Broadcast event to listeners.

	for(TListenerVector::iterator itListener = m_listeners.begin(), itListenerEnd = m_listeners.end(); itListener != itListenerEnd; ++ itListener)
	{
		if(IAlienDropPodListener *pListener = *itListener)
		{
			pListener->OnPodOpened(this, m_launchProperties.podId, alienEntityId);
		}
	}

	stl::find_and_erase_all(m_listeners, NULL);
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::ApplyMovement(const Vec3 &direction, float force) const
{
	if(IPhysicalEntity *pPhysics = GetEntity()->GetPhysics())
	{
		pe_action_set_velocity	action_set_velocity;

		action_set_velocity.v = direction * force;

		pPhysics->Action(&action_set_velocity);
	}
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::SetState(EState state)
{
	CRY_ASSERT((state >= eState_Init) && (state < eState_Count));

	if((m_currentState > eState_Init) && (m_currentState < eState_Count) && m_states[m_currentState].exit)
	{
		(this->*m_states[m_currentState].exit)();
	}

	m_currentState	= state;
	m_stateTimer		= 0.0f;

	if((m_currentState > eState_Init) && (m_currentState < eState_Count) && m_states[m_currentState].enter)
	{
		(this->*m_states[m_currentState].enter)();
	}
}

//////////////////////////////////////////////////////////////////////////
IEntity *CAlienDropPod::GetLinkedAIEntity() const
{
	if(m_launchProperties.linkedAIEntityId > 0)
	{
		if(IActor *pLinkedAI = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_launchProperties.linkedAIEntityId))
		{
			if(!pLinkedAI->IsDead())
			{
				return pLinkedAI->GetEntity();
			}
			return NULL;
		}
		IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_launchProperties.linkedAIEntityId);
		return pEntity;
	}

	return NULL;
}

//////////////////////////////////////////////////////////////////////////
int CAlienDropPod::TriggerEffect(const string &name, bool isExplosion, const Vec3 &pos, const Vec3 &normal)
{
	SmartScriptTable	pScriptTable;

	if(GetScriptTable(name, pScriptTable))
	{
		bool	bEnabled = false;

		pScriptTable->GetValue("bEnabled", bEnabled);

		if(bEnabled)
		{
			IEntity	*pEntity = GetEntity();

			if(isExplosion)
			{
				if(CGameRules *pGameRules = g_pGame->GetGameRules())
				{
					const char	*pEffectName = NULL;

					float				effectScale = 0.0f, damage = 0.0f, pressure = 0.0f, radius = 0.0f, minRadius = 0.0f, physRadius = 0.0f, minPhysRadius = 0.0f, holeSize = 0.0f;

					pScriptTable->GetValue("Effect", pEffectName);
					pScriptTable->GetValue("EffectScale", effectScale);
					pScriptTable->GetValue("Damage", damage);
					pScriptTable->GetValue("Pressure", pressure);
					pScriptTable->GetValue("Radius", radius);
					pScriptTable->GetValue("MinRadius", minRadius);
					pScriptTable->GetValue("PhysRadius", physRadius);
					pScriptTable->GetValue("MinPhysRadius", minPhysRadius);
					pScriptTable->GetValue("HoleSize", holeSize);

					ExplosionInfo	info(0, pEntity->GetId(), 0, damage, pos, normal, minRadius, radius, minPhysRadius, physRadius, 0.0f, pressure, holeSize, 0);

					info.type = CGameRules::EHitType::AlienDropPodBounce;

					info.SetEffect(pEffectName, effectScale, 0.0f);

					pGameRules->QueueExplosion(info);
				}

				return 0;
			}
			else
			{
				const char	*pEffectName = NULL;

				pScriptTable->GetValue("Effect", pEffectName);

				if(pEffectName)
				{
					if(IParticleEffect *pParticleEffect = gEnv->pParticleManager->FindEffect(pEffectName))
					{
						return pEntity->LoadParticleEmitter(-1, pParticleEffect);
					}
				}
			}
		}
	}

	return -1;
}

//////////////////////////////////////////////////////////////////////////
bool CAlienDropPod::GetScriptTable(const string &name, SmartScriptTable &pOutputScriptTable) const
{
	if(IScriptTable *pScriptTable = GetEntity()->GetScriptTable())
	{
		SmartScriptTable	pPropertiesScriptTable;

		if(pScriptTable->GetValue("Properties", pPropertiesScriptTable))
		{
			return pPropertiesScriptTable->GetValue(name.c_str(), pOutputScriptTable);
		}
	}

	return false;
}

//////////////////////////////////////////////////////////////////////////
uint CAlienDropPod::IgnoreEntityCollision(IPhysicalEntity *pPhysics, EntityId entityId) const
{
	CRY_ASSERT(pPhysics);

	CRY_ASSERT(entityId > 0);

	if(IEntity *pOtherEntity = gEnv->pEntitySystem->GetEntity(entityId))
	{
		if(IPhysicalEntity *pOtherPhysics = pOtherEntity->GetPhysics())
		{
			pe_action_add_constraint	action_add_constraint;

			action_add_constraint.flags		= constraint_inactive | constraint_ignore_buddy;
			action_add_constraint.pBuddy	= pOtherPhysics;

			action_add_constraint.pt[0].Set(0.0f, 0.0f, 0.0f);

			return pPhysics->Action(&action_add_constraint);
		}
	}

	return 0;
}

//////////////////////////////////////////////////////////////////////////
void CAlienDropPod::TriggerForceFeedback(ForceFeedbackFxId forceFeedbackFxId) const
{
	if(forceFeedbackFxId != InvalidForceFeedbackFxId)
	{
		IGameFramework	*pGameFramework = gEnv->pGame->GetIGameFramework();

		if(IActor *pClientActor = pGameFramework->GetClientActor())
		{
			if(IEntity *pClientEntity = pClientActor->GetEntity())
			{
				float							range = 0.0f, falloffRange = 0.0f;

				SmartScriptTable	pScriptTable;

				if(GetScriptTable("ForceFeedback", pScriptTable))
				{
					pScriptTable->GetValue("range", range);

					pScriptTable->GetValue("falloffRange", falloffRange);
				}

				const Vec3	worldPos = GetEntity()->GetWorldPos(), clientWorldPos = pClientEntity->GetWorldPos();

				const float	distanceFromClient = (worldPos - clientWorldPos).len();

				if(distanceFromClient <= range)
				{
					pGameFramework->GetIForceFeedbackSystem()->PlayForceFeedbackEffect(forceFeedbackFxId, SForceFeedbackRuntimeParams(CalculateFalloffScale(distanceFromClient, range, falloffRange), 0.0f));
				}
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
float CAlienDropPod::CalculateFalloffScale(float distance, float range, float falloffRange) const
{
	if((range > falloffRange) && (distance > falloffRange))
	{
		return 1.0f - ((distance - falloffRange) / (range - falloffRange));
	}
	else
	{
		return 1.0f;
	}
}