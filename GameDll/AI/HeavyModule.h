// Jonas Johansson

#pragma once

#ifndef HeavyModule_h
#define HeavyModule_h

#include "GameAIHelpers.h"

class HeavyInstance : public CGameAIInstanceBase
{
	friend class HeavyModule;

public:
	HeavyInstance();
	void ReadParams();
	void Update(float frameTime);

private:
	struct Obstacle
	{
		Obstacle()
			: entityID(0)
			, timestamp(-999.9f)
		{
		}

		Obstacle(EntityId _entityID)
			: entityID(_entityID)
			, timestamp(-999.9f)
		{
		}

		bool operator == (const Obstacle& rhs) const
		{
			return entityID == rhs.entityID;
		}

		bool operator < (const Obstacle& rhs) const
		{
			return entityID < rhs.entityID;
		}

		EntityId entityID;
		float timestamp;
	};

	typedef std::vector<Obstacle> Obstacles;
	Obstacles m_obstacles;
	uint32 m_currentObstacleIndex;
	float m_lastPush;
	bool m_processing;
};

class HeavyModule : public AIModuleWithInstanceUpdate<HeavyModule, HeavyInstance, 2, 1>
{
public:
	virtual const char* GetName() const { return "HeavyModule"; }
	void AddObstacle(const EntityId heavyID, const EntityId obstacleID);
	void SetObstacleProcessing(const EntityId heavyID, const bool enabled);
};

#endif // HeavyModule_h
