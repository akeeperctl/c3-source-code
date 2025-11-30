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

#ifndef __ALIENDROPPOD_H__
#define __ALIENDROPPOD_H__

#include "IGameRulesSystem.h"
#include "IForceFeedbackSystem.h"

struct SAlienPodLaunchProperties
{
	SAlienPodLaunchProperties();

	Vec3			targetWorldPos, forwardDir;
	string		territory, wave;
	int				groupId, podId;
	EntityId	linkedAIEntityId;
	bool			canSpawnAI;
};

class CAlienDropPod;

class IAlienDropPodListener
{
public:

	virtual ~IAlienDropPodListener();

	virtual void OnPodLaunched(CAlienDropPod *pPod, int podId, const Vec3 &pos) = 0;
	virtual void OnPodLanded(CAlienDropPod *pPod, int podId, const Vec3 &pos) = 0;
	virtual void OnPodOpened(CAlienDropPod *pPod, int podId, EntityId alienEntityId) = 0;
	virtual void OnPodDestroyed(CAlienDropPod *pPod, int podId, EntityId podEntityId) = 0;
};

class CAlienDropPod : public CGameObjectExtensionHelper<CAlienDropPod, IGameObjectExtension>, IHitListener
{
public:

	CAlienDropPod();

	virtual ~CAlienDropPod();

	// IGameObjectExtension

	virtual bool Init(IGameObject *pGameObject);
	virtual void InitClient(int channelId);
	virtual void PostInit(IGameObject *pGameObject);
	virtual void PostInitClient(int channelId);
	virtual bool ReloadExtension(IGameObject *pGameObject, const SEntitySpawnParams &params);
	virtual void PostReloadExtension(IGameObject *pGameObject, const SEntitySpawnParams &params);
	virtual bool GetEntityPoolSignature(TSerialize signature);
	virtual void Release();
	virtual void FullSerialize(TSerialize serializer);
	virtual bool NetSerialize(TSerialize serializer, EEntityAspects aspect, uint8 profile, int flags);
	virtual void PostSerialize();
	virtual void SerializeSpawnInfo(TSerialize serializer);
	virtual ISerializableInfoPtr GetSpawnInfo();
	virtual void Update(SEntityUpdateContext &context, int updateSlot);
	virtual void PostUpdate(float frameTime);
	virtual void PostRemoteSpawn();
	virtual void HandleEvent(const SGameObjectEvent& event);
	virtual void ProcessEvent(SEntityEvent& event);
	virtual void SetChannelId(uint16 id);
	virtual void SetAuthority(bool authority);
	virtual void GetMemoryUsage(ICrySizer *pSizer) const;

	//~IGameObjectExtension

	//IHitListener

	virtual void OnHit(const HitInfo &hit);
	virtual void OnExplosion(const ExplosionInfo &explosionInfo);
	virtual void OnServerExplosion(const ExplosionInfo &explosionInfo);

	//~IHitListener

	bool Launch(const SAlienPodLaunchProperties &launchProperties, EntityId dropshipEntityId = 0);
	bool AddListener(IAlienDropPodListener *pListener);
	bool RemoveListener(IAlienDropPodListener *pListener);

private:

	enum EState
	{
		eState_Init = -1,
		eState_ReadyToLaunch,
		eState_Launching,
		eState_Resting,
		eState_Opening,
		eState_Finished,
		eState_SelfDestruct,
		eState_Count
	};

	typedef void (CAlienDropPod::*StateEnterFunction)();
	typedef void (CAlienDropPod::*StateExitFunction)();
	typedef void (CAlienDropPod::*StateUpdateFunction)();

	struct State
	{
		inline State() : enter(NULL), exit(NULL), update(NULL)
		{
		}

		inline State(StateEnterFunction _enter, StateExitFunction _exit, StateUpdateFunction _update) : enter(_enter), exit(_exit), update(_update)
		{
		}

		StateEnterFunction	enter;
		StateExitFunction		exit;
		StateUpdateFunction	update;
	};

	typedef std::vector<IAlienDropPodListener *> TListenerVector;

	void EnterState_Launching();
	void ExitState_Launching();
	void UpdateState_Launching();
	void EnterState_Resting();
	void UpdateState_Resting();
	void EnterState_Finished();
	void UpdateState_SelfDestruct();
	void Physicalize(EntityId dropshipEntityId);
	void Finish();
	void ApplyMovement(const Vec3 &direction, float force) const;
	void SetState(EState state);
	IEntity *GetLinkedAIEntity() const;
	int TriggerEffect(const string &name, bool isExplosion = false, const Vec3 &pos = Vec3(0.0f, 0.0f, 0.0f), const Vec3 &normal = Vec3(0.0f, 0.0f, 0.0f));
	bool GetScriptTable(const string &name, SmartScriptTable &pOutputScriptTable) const;
	uint IgnoreEntityCollision(IPhysicalEntity *pPhysics, EntityId entityId) const;
	void TriggerForceFeedback(ForceFeedbackFxId forceFeedbackFxId) const;
	float CalculateFalloffScale(float distance, float range, float falloffRange) const;

	float											m_buryDepth, m_openDelay;

	State											m_states[eState_Count];

	EState										m_currentState;

	float											m_stateTimer;

	SAlienPodLaunchProperties	m_launchProperties;

	int												m_traileParticleEmitterSlot;

	ForceFeedbackFxId					m_landForceFeedbackFxId, m_openForceFeedbackFxId;

	Vec3											m_collisionWorldPos;

	TListenerVector						m_listeners;

	float m_distanceToTargetSquared;
};

#endif //__ALIENDROPPOD_H__
