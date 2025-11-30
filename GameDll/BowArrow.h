#ifndef __BOW_ARROW_H__
#define __BOW_ARROW_H__

#if _MSC_VER > 1000
# pragma once
#endif

#include "Projectile.h"
#include "StickyProjectile.h"

struct EventPhysCollision;

class CBowArrow : public CProjectile
{
public:
	CRY_DECLARE_GTI(CProjectile);

	struct STarget;

public:
	CBowArrow();
	virtual ~CBowArrow();

	virtual void Update(SEntityUpdateContext &ctx, int updateSlot);
	virtual void ProcessEvent(SEntityEvent &event);
	virtual void HandleEvent(const SGameObjectEvent &);
	void SetCanStickActors(bool value) {m_canStickActors = value;}
	void Unstick() {m_stickyProjectile.UnStick();}
	void NotAutoPickable();

	void SwapToCorpse( const EntityId corpseId );

protected:

	bool UpdatePickableEntity( const float frameTime );
	virtual void ProcessHit(const STarget& target, EventPhysCollision* pCollision);

	CStickyProjectile m_stickyProjectile;

private:

	void EraseArrow();
	void UnstickDeadBody();
	void CreatePickableArrow();
	void OnPickableArrowAttachedToAI();
	void RemovePickableArrow();
	void ApplyUnstickImpulse();

	EntityId m_pickableEntity;
	EntityId m_pinnedEntity;
	float    m_pickableDelay;

	bool	m_canStickActors;
	bool  m_arrowErased;
	bool  m_arrowAutoPickable;
};

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

class CAirBurstBowArrow : public CBowArrow
{
	typedef CBowArrow Base;
	typedef CryFixedArray<Vec3, 16> TFragmentationTargets;

public:

	virtual void Update( SEntityUpdateContext &ctx, int updateSlot );

protected:
	
	virtual void ProcessHit( const STarget& target, EventPhysCollision* pCollision );

private:

	void FindTargets( TFragmentationTargets& targets, float radius ) const;
	void FragmentedExplosion(const SExplodeDesc& explosionDescriptor);
};

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


class CTaggingArrow : public CBowArrow
{
	typedef CBowArrow Base;

protected:
	virtual void	ProcessHit( const STarget& target, EventPhysCollision* pCollision );
	void					ProcessAOETag( EntityId shooterId, const Vec3& pos );
};

#endif
