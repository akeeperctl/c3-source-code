#ifndef _ARMOUR_GAME_EFFECT_
#define _ARMOUR_GAME_EFFECT_

#pragma once

// Includes
#include "GameEffect.h"
#include "Effects/GameEffectsSystem.h"
#include "Audio/AudioSignalPlayer.h"

//==================================================================================================
// Name: CArmourGameEffect
// Desc: Armour visual effects
// Author: James Chilvers
//==================================================================================================
class CArmourGameEffect : public CGameEffect
{
	DECLARE_TYPE(CArmourGameEffect, CGameEffect); // Exposes this type for SoftCoding
public:
	CArmourGameEffect();
	~CArmourGameEffect();

	virtual void	Initialise(const SGameEffectParams* pGameEffectParams = NULL);
	virtual void	Release();
	virtual void	Update(float frameTime);
	virtual const char* GetName() const;

	void					ApplyHit(bool bPlaySound = true);
	void					ApplyArmourDrained();

#if DEBUG_GAME_FX_SYSTEM
	static void  DebugOnInputEvent(int keyId);
	static void	 DebugDisplay(const Vec2& textStartPos,float textSize,float textYStep);
#endif

	static void LoadStaticData(IItemParamsNode* pRootNode);
	static void ReloadStaticData(IItemParamsNode* pRootNode);
	static void ReleaseStaticData();
	static void EnteredGame();

private:

#if DEBUG_GAME_FX_SYSTEM
	void DebugDrawSkeleton();
	static void IncrementDebugBoneIndex(int incrementAmount,EntityId entityId);
#endif

	static void LoadSkeletonData(const IItemParamsNode* pSkeletonNode);

	void CreateLightSource();
	void ReleaseLightSource();
	void UpdateLightSource(float lightStrength,IEntity* pEntity,bool bForceUpdate=false);

	void	SetHitPulse(IEntity* pEntity,float newHitPulse);
	float	GetPulseStrength() const;
	void  SpawnDrainedParticleEffect(IEntity* pEntity);
	void	SpawnParticlesOnBones(IEntity* pEntity, IParticleEmitter* pParticleEmitter, uint numParticles,const Vec3& entityVel,float randDirStrength) const;
	void  GetEmitterWorldTM(IEntity* pEntity,Matrix34& worldTM,bool bAddOffsetTowardsCamera=true) const;
	void  UpdateParticleEmitters(IEntity* pEntity);
	void  UpdateEffectFalloffValue(IEntity* pEntity);

	IParticleEffect* GetSmashParticleEffect(IEntity* pEntity) const;

	CAudioSignalPlayer	SOFT(m_pulseSoundFP);
	CAudioSignalPlayer	SOFT(m_pulseSound3P);
	CAudioSignalPlayer	SOFT(m_shatterSoundFP);
	CAudioSignalPlayer	SOFT(m_shatterSound3P);
	ILightSource*				SOFT(m_pLightSource);
	IParticleEmitter*		SOFT(m_pRefractionParticleEmitter);
	EntityId						SOFT(m_entityId);
	float								SOFT(m_pulseAge);
	float								SOFT(m_minPulseStrength);
	float								SOFT(m_falloffScale);
	bool								SOFT(m_bSpawnParticleEffect);

};//------------------------------------------------------------------------------------------------

//==================================================================================================
// Name: SHologramGameEffectParams
// Desc: Hologram game effect parameters
// Author: James Chilvers
//==================================================================================================
struct SArmourGameEffectParams : public SGameEffectParams
{
	SArmourGameEffectParams()
	{
		entityId = 0;
	}

	EntityId	entityId;
};//------------------------------------------------------------------------------------------------

#endif // _ARMOUR_GAME_EFFECT_
