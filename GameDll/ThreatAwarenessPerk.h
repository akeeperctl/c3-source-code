#ifndef __THREATAWARENESSPERK_H__
#define __THREATAWARENESSPERK_H__

#include "BasePerk.h"
#include <CryFixedArray.h>
#include "Audio/AudioTypes.h"

class CProjectile;

class CThreatAwarenessPerk:
	public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(CThreatAwarenessPerk);

	CThreatAwarenessPerk();
	virtual ~CThreatAwarenessPerk() {}

	virtual void Update(const float dt);

	virtual void HandleEvent(EPlayerPlugInEvent perkEvent, void* data);

	static int CreateBulletTrail(const Vec3 &initialPos, const Vec3 &currentPos,EntityId bulletId = 0);
	static void AttachGrenadeTrail(IEntity* pProj, bool friendly);
protected:
	virtual void Enter(CPlayerPluginEventDistributor* pEventDist);
	bool ShouldTrackGrenade(const CProjectile* pProj);
	bool ShouldCreateBulletTrail(const CProjectile* pProj, const Vec3 currentPos, Vec3 &closestPoint);
	bool GladiatorCheck(const CProjectile* pProj);

	struct STrackedGrenade
	{
		STrackedGrenade(EntityId projId)
		{
			m_projId = projId;
		}

		EntityId m_projId;
	};

	const static int k_maxGrenadeTrails = 8;
	typedef CryFixedArray<STrackedGrenade, k_maxGrenadeTrails> TTrackedGrenades;
	TTrackedGrenades m_trackedGrenades;

	TAudioSignalID m_threatBulletSignalId;
	TAudioSignalID m_threatGrenadeSignalId;
	IEntityClass* m_pC4Class;
};

#endif //__THREATAWARENESSPERK_H__
