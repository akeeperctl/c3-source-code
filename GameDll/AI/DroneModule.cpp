#include "StdAfx.h"
#include "DroneModule.h"
#include "Agent.h"

#ifndef _RELEASE
#include "GameCVars.h"
#endif

#define COOLDOWN_TIME 60.0f

void DroneModule::Reset( bool bUnload )
{
	DroneModuleBaseClass::Reset(bUnload);
	m_scanSpots.clear();
}

void DroneModule::RegisterScanSpot( EntityId entityId )
{
	IEntity* entity = gEnv->pEntitySystem->GetEntity(entityId);
	assert(entity);
	m_scanSpots.insert(std::pair<EntityId, ScanSpot>(entityId, ScanSpot(entity->GetWorldPos())));
}

EntityId DroneModule::GetTheBestAvailableScanSpot( EntityId entityId )
{
	Agent agent(entityId);
	if(!agent.IsValid())
	{
		CRY_ASSERT_MESSAGE(0, "Entity is not a valid agent.");
		return 0;
	}

	if(m_scanSpots.empty())
		return 0;

	// The selection criteria for the scan spot is :
	// 1st - Have the smallest last scan time
	// 2nd - Be the closest spot to the agent

	ScanSpotsIterator it = m_scanSpots.begin();
	ScanSpotsIterator end = m_scanSpots.end();
	ScanSpotsIterator chosenScanSpotIt = m_scanSpots.end();

	Vec3 agentPosition = agent.GetEntityPos();
	CTimeValue bestScanSpotTime;
	bestScanSpotTime.SetValue(std::numeric_limits<int64>::max());
	float distanceToChosenScanSpotSq = 0.0f;
	
	for ( ; it != end; ++it)
	{
		ScanSpot& scanSpot = it->second;
		if(scanSpot.status == ScanSpot::Available)
		{
			if(scanSpot.lastScanTime < bestScanSpotTime)
			{
				chosenScanSpotIt = it;
				bestScanSpotTime = scanSpot.lastScanTime;
				distanceToChosenScanSpotSq = agentPosition.GetSquaredDistance(scanSpot.position);
			}
			else if(scanSpot.lastScanTime == bestScanSpotTime)
			{
				if(chosenScanSpotIt == end || agentPosition.GetSquaredDistance(scanSpot.position) < distanceToChosenScanSpotSq)
				{
					chosenScanSpotIt = it;
					distanceToChosenScanSpotSq = agentPosition.GetSquaredDistance(scanSpot.position);
				}
			}
		}
	}

	if(chosenScanSpotIt == end)
		return 0;

	return chosenScanSpotIt->first;
}


bool DroneModule::AssignScanSpot( EntityId droneEntityId, EntityId scanSpotEntityId )
{
	ScanSpotsIterator scanSpotsIterator = m_scanSpots.find(scanSpotEntityId);
	if(scanSpotsIterator == m_scanSpots.end())
	{
		assert(0); // scanspot not registered
		return false;
	}

	ScanSpot& selectedScanSpot = scanSpotsIterator->second;

	if(selectedScanSpot.status != ScanSpot::Available)
	{
		assert(0); // scanspot not available
		return false;
	}

	selectedScanSpot.status = ScanSpot::Assigned;
	selectedScanSpot.assignedEntityId = droneEntityId;
	return true;
}

void DroneModule::ScanSpotHasBeenScanned( EntityId scanSpotEntityId )
{
	ScanSpotsIterator it = m_scanSpots.find(scanSpotEntityId);
	if (it == m_scanSpots.end())
	{
		GameWarning("DroneModule::StartScanSpotCooldown - ScanSpot entity not registered");
		return;
	}

	ScanSpot& scanSpot = it->second;
	scanSpot.lastScanTime = gEnv->pTimer->GetFrameStartTime();
}

void DroneModule::UnassignScanSpot( EntityId entityId )
{
 	ScanSpotsIterator it = m_scanSpots.find(entityId);
 	if (it != m_scanSpots.end())
 	{
 		ScanSpot& scanSpot = it->second;
 
 		scanSpot.assignedEntityId = 0;
		scanSpot.status = ScanSpot::Available;
 	}
}

void DroneModule::ScanSpotUnreachable( EntityId entityId )
{
	ScanSpotsIterator it = m_scanSpots.find(entityId);
	if (it != m_scanSpots.end())
	{
		ScanSpot& scanSpot = it->second;

		scanSpot.status = ScanSpot::Unreachable;
	}
}

#ifndef _RELEASE
void DroneModule::Update( float dt )
{
	if (g_pGameCVars->ai_DebugDrone == 2)
		DebugDraw();
}

void DroneModule::DebugDraw()
{
	IRenderAuxGeom* pDebugRenderer = gEnv->pRenderer->GetIRenderAuxGeom();
	const CTimeValue now = gEnv->pTimer->GetFrameStartTime();

	ScanSpotsIterator it = m_scanSpots.begin();
	ScanSpotsIterator end = m_scanSpots.end();

	for ( ; it != end; ++it)
	{
		ScanSpot& scanSpot = it->second;

		ColorB spotColor;
		switch (scanSpot.status)
		{
		case ScanSpot::Available:
			{
				const CTimeValue timeInCooldown = now - scanSpot.lastScanTime;
				uint8 green = (uint8)(255 * clamp_tpl(((COOLDOWN_TIME - timeInCooldown.GetSeconds()) / COOLDOWN_TIME), 0.0f, 1.0f));
				uint8 blue = (uint8)(255 * clamp_tpl((timeInCooldown.GetSeconds() / COOLDOWN_TIME), 0.0f, 1.0f));
				spotColor = ColorB(0, green, blue);
			}
			break;
		case ScanSpot::Assigned:
			spotColor = ColorB(255, 255, 0);
			if (scanSpot.assignedEntityId)
			{
				Agent agent(scanSpot.assignedEntityId);
				if (agent)
					pDebugRenderer->DrawLine(agent.GetPos(), spotColor, scanSpot.position, spotColor, 2.0f);
			}
			break;
		case ScanSpot::Unreachable:
			spotColor = ColorB(255, 0, 0);
			break;
		}

		pDebugRenderer->DrawSphere(scanSpot.position, 0.3f, spotColor);
	}
}

#endif