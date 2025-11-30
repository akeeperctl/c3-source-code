#ifndef __TRACKERPERK_H__
#define __TRACKERPERK_H__

#include "BasePerk.h"

struct IParticleEffect;

#define MAX_TRACKED_ENTITIES (22)

class CActor;

class CTrackerPerk : public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(CTrackerPerk);

	CTrackerPerk();
	virtual ~CTrackerPerk() {}

	virtual void Update(const float dt);

protected:

	struct STrackerInfo
	{
		STrackerInfo()
			: lastPosition(ZERO)
			, updateTimer(0.f)
			, actorId(0)
			, remove(false) {};

		STrackerInfo(Vec3 _position, float _updateTime, EntityId _actorId)
		: lastPosition(_position)
		, updateTimer(_updateTime)
		, actorId(_actorId) 
		, remove(false) {};

		Vec3			lastPosition;
		float			updateTimer;
		EntityId	actorId;
		bool			remove;
	};

	virtual void HandleEvent(EPlayerPlugInEvent perkEvent, void* data);
	const void* GetData(EPlayerPlugInData dataType);

	virtual void Enter(CPlayerPluginEventDistributor* pEventDist);

	const int FindInfoIndex(EntityId entityId);
	void PreProcessTrackedList(float dt);
	void ProcessTrackedActors();
	void PostProcessTrackedList();
	void ProcessIndividualInfo(STrackerInfo& info, CActor* pActor, Vec3 currentPosition, IParticleEffect* pEffect, float individualUpdateRate, float individualMinMovementSqrd, const float minSlopeCos);
	
	CryFixedArray<STrackerInfo, MAX_TRACKED_ENTITIES> m_trackedList;

	float	m_updateTimer;
	IParticleEffect* m_effect[3];

	bool m_muteFootsteps;
};

#endif
