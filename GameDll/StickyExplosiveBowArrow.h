#ifndef __STICKY_EXPLOSIVE_BOW_ARROW_H__
#define __STICKY_EXPLOSIVE_BOW_ARROW_H__

#if _MSC_VER > 1000
# pragma once
#endif

#include "Projectile.h"
#include "StickyProjectile.h"
#include "Audio/AudioSignalPlayer.h"

class CStickyExplosiveBowArrow : public CProjectile
{
public:
	CRY_DECLARE_GTI(CProjectile);

	CStickyExplosiveBowArrow();
	virtual ~CStickyExplosiveBowArrow(); 

	// IGameObjectExtension
	virtual bool Init(IGameObject *pGameObject);
	virtual void Release();
	virtual void FullSerialize(TSerialize ser);
	virtual bool NetSerialize(TSerialize ser, EEntityAspects aspect, uint8 profile, int pflags);
	virtual NetworkAspectType GetNetSerializeAspects();
	virtual void HandleEvent(const SGameObjectEvent &);
	virtual void Update( SEntityUpdateContext &ctx, int updateSlot);	
	// ~IGameObjectExtension

	// CProjectile
	virtual void Launch(const Vec3 &pos, const Vec3 &dir, const Vec3 &velocity, float speedScale=1.0f);
	virtual void Explode(const SExplodeDesc& explodeDesc);
	// ~CProjectile

	// IHitListener
	virtual void OnExplosion(const ExplosionInfo &explosion);
	// ~IHitListener

private:
	void OnStuck();
	void StopSound();
	void DisplayStuckWithArrowHint(const bool bShouldDisplay);

	void NotifyStuckedArrowToAIAgents(const CStickyProjectile::SStickParams& stickParams);

	CStickyProjectile m_stickyProjectile;

	//tSoundID m_beepingSoundId;

	_smart_ptr<IMaterial> m_pMaterial;

	float m_timeSinceLastFlash;
	float m_flashInterval;
};

#endif		// __STICKY_EXPLOSIVE_BOW_ARROW_H__

