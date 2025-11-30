#ifndef _HOLOGRAM_GAME_EFFECT_
#define _HOLOGRAM_GAME_EFFECT_

#pragma once

// Includes
#include "GameEffect.h"
#include "Effects/GameEffectsSystem.h"
#include <CryFixedArray.h>

// Forward declares
struct SHologramParticleEffectData;

//==================================================================================================
// Name: CHologramGameEffect
// Desc: Hologram game effect - applies hologram effects to an entity
// Author: James Chilvers
//==================================================================================================
class CHologramGameEffect : public CGameEffect
{
public:
	CHologramGameEffect();
	~CHologramGameEffect();

	virtual void	Initialise(const SGameEffectParams* gameEffectParams = NULL);
	virtual void	Release();
	virtual void	Update(float frameTime);

	virtual const char* GetName() const { return "Hologram"; }

	void Startup(float startPointScale = 0.0f); // If you want to start half way through the startup, then set startPointScale = 0.5
	void Shutdown(float startPointScale = 0.0f); // If you want to start half way through the shutdown, then set startPointScale = 0.5
	void ApplyInterference(float startPointScale = 0.0f);// If you want to start half way through the interference, then set startPointScale = 0.5

	float GetInterferenceMaxTime() const;
	float GetShutdownMaxTime() const;

	void SetTeamNum(int teamNum);

#if DEBUG_GAME_FX_SYSTEM
	static void  DebugOnInputEvent(int keyId);
	static void	 DebugDisplay(const Vec2& textStartPos,float textSize,float textYStep);
#endif

	static void LoadStaticData(IItemParamsNode* rootNode);
	static void ReloadStaticData(IItemParamsNode* rootNode);
	static void ReleaseStaticData();

private:

	static void ReadStaticMaterialData(const IItemParamsNode* paramNode,int materialIndex);
	static void ReadStaticParticleEffectData(const IItemParamsNode* paramNode,SHologramParticleEffectData* particleEffectData);
	static void ReadStaticBodyAttachmentNames(const IItemParamsNode* paramNode);

	IParticleEmitter* CreateEmitter(IParticleEffect* particleEffect);

	IEntity* GetEntity() const;

	void Hide(bool enableHide);
	void HideWeapon(bool enableHide);
	void HideEntity(IEntity* entity,bool enableHide);
	void HideEntityShadow(IEntity* entity,bool enableHide);
	void HideKnife();

	void SetCloak(bool enableCloak);

	void UpdateShutdown(float frameTime);
	void UpdateStartup(float frameTime);
	void UpdateEmitterPositions();
	void UpdateInterference(float frameTime);
	void SpawnFlashPartices(uint32 particleCount,float frameTime,float maxHeightScale = 1.0f,bool onSkeleton = true);
	void SpawnRefractionPartices(uint32 particleCount,float frameTime,float maxHeightScale = 1.0f,bool onSkeleton = true);
	void SpawnNoisePartices(uint32 particleCount,float frameTime,float maxHeightScale = 1.0f,bool onSkeleton = true);
	void SpawnStarParticles(uint32 particleCount,float frameTime,float minHeightScale,float maxHeightScale);
	void CalcNextMaterialToggleTime();
	void CalcNextHideToggleTime();

	void SpawnParticlesInSkeletonBB(uint32 numParticles,IParticleEmitter* pParticleEmitter,float minHeightScale,float maxHeightScale);
	void SetMaterial(uint32 materialIndex);

#if DEBUG_GAME_FX_SYSTEM
	void DrawDebugDisplay();
#endif

	enum EHologramGameEffectState
	{
		eHologramGameEffectState_default = 0,
		eHologramGameEffectState_interference,
		eHologramGameEffectState_startup,
		eHologramGameEffectState_shutdown
	};

	IParticleEmitter* m_flashesParticleEmitter;
	IParticleEmitter* m_refractionParticleEmitter;
	IParticleEmitter* m_noiseParticleEmitter;
	IParticleEmitter* m_starParticleEmitter;
	EntityId		m_entityId;
	float				m_interferenceTimer;
	float				m_nextMaterialToggleTime;
	float				m_nextHideToggleTime;
	float				m_refractionParticleSpawnTimer;
	float				m_flashParticleSpawnTimer;
	float				m_noiseParticleSpawnTimer;
	float				m_starParticleSpawnTimer;
	float				m_shutdownTimer;
	int					m_teamMaterialIndex;
	uchar				m_currentState;
	uchar				m_currentMaterialIndex;
	bool				m_isHidden;
	bool				m_bIsReplay;
};//------------------------------------------------------------------------------------------------

//==================================================================================================
// Name: SHologramGameEffectParams
// Desc: Hologram game effect parameters
// Author: James Chilvers
//==================================================================================================
struct SHologramGameEffectParams : public SGameEffectParams
{
	SHologramGameEffectParams()
		: replay(false)
	{
		entityId = 0;
	}

	EntityId entityId;
	bool replay;
};//------------------------------------------------------------------------------------------------

#endif // _HOLOGRAM_GAME_EFFECT_
