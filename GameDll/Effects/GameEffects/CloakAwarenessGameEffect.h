#ifndef _CLOAK_AWARENESS_GAME_EFFECT_
#define _CLOAK_AWARENESS_GAME_EFFECT_

#pragma once

// Includes
#include "GameEffect.h"
#include "Effects/GameEffectsSystem.h"

// Forward declarations
struct SCloakAwarenessTierData;

//==================================================================================================
// Name: CCloakAwarenessGameEffect
// Desc: Cloak Awareness visual effect
//			 - Spawns a cloned version of the entity passed in, and renders it in last known position
//			 - Wavey blue lines around cloned entity
// Author: James Chilvers
//==================================================================================================
class CCloakAwarenessGameEffect : public CGameEffect
{
public:
	CCloakAwarenessGameEffect();
	~CCloakAwarenessGameEffect();

	virtual void	Initialise(const SGameEffectParams* gameEffectParams = NULL);
	virtual void	Release();

	virtual void	SetActive(bool isActive);
	virtual void	Update(float frameTime);

	void	OnReused(const EntityId ownerId);

	void	StartMainEffect(uint32 tierIndex = 0);
	void	ApplyInterference(uint32 tierIndex = 0);

	const char* GetName() const { return "Cloak Awareness"; }

#if DEBUG_GAME_FX_SYSTEM
	static void  DebugOnInputEvent(int keyId);
	static void	 DebugDisplay(const Vec2& textStartPos,float textSize,float textYStep);
#endif

	static void LoadStaticData(IItemParamsNode* pRootNode);
	static void ReloadStaticData(IItemParamsNode* pRootNode);
	static void ReleaseStaticData();

private:

	static void LoadStaticTierEffectParams(const IItemParamsNode* pParamNode,SCloakAwarenessTierData* pTierData,const char* pEffectNameRef);

	void  SetTier(uint32 tierIndex);

	void	SpawnClonedEntity();
	void	SpawnClonedWeaponEntity();
	void	SyncEntityPose();

	void	HideClonedEntity(bool hide);
	void	CloakClonedEntity(bool applyCloak,bool fade);
	void	CloakEntity(IEntity* pEntity,bool applyCloak,bool fade);

	IParticleEmitter* CreateEmitter(IParticleEffect* pParticleEffect) const;
	void  ReleaseEmitter();

	IEntity*	GetEntity() const;
	IEntity*	GetClonedEntity();
	IEntity*	GetClonedWeaponEntity();

	IParticleEmitter*				m_pParticleEmitter;

	float										m_effectCountDownTimer;

	EntityId								m_entityId;
	EntityId								m_clonedEntityId;
	EntityId								m_clonedWeaponEntityId;

	uint8										m_tierIndex;
	bool										m_hasClonedEntity;
	bool										m_clonedEntityIsCloaked;

};//------------------------------------------------------------------------------------------------

//==================================================================================================
// Name: SCloakAwarenssGameEffectParams
// Desc: Cloak Awareness game effect parameters
// Author: James Chilvers
//==================================================================================================
struct SCloakAwarenssGameEffectParams : public SGameEffectParams
{
	SCloakAwarenssGameEffectParams()
	{
		entityId = 0;
	}

	EntityId	entityId;
};//------------------------------------------------------------------------------------------------

#endif // _CLOAK_AWARENESS_GAME_EFFECT_
