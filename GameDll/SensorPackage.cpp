#include "StdAfx.h"
#include "SensorPackage.h"

#include "Player.h"
#include "PersistantStats.h"
#include "PlayerPluginEventDistributor.h"

CSensorPackagePerk::CSensorPackagePerk()
{

}

CSensorPackagePerk::~CSensorPackagePerk()
{

}

void CSensorPackagePerk::HandleEvent( EPlayerPlugInEvent perkEvent, void* data )
{
	switch(perkEvent)
	{
	case EPE_VisorTag:
		{
			if(m_ownerPlayer->IsClient())
			{
				const bool enemyTagged = *static_cast<const bool*>(data);
				if(enemyTagged)
				{
					g_pGame->GetPersistantStats()->IncrementClientStats(EIPS_TaggedEntitiesWithSensorPackage);
				}
			}
			break;
		}
	default:
		{
			CBasePerk::HandleEvent (perkEvent, data);
			break;
		}
	}
}

void CSensorPackagePerk::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	CBasePerk::Enter(pEventDist);

	pEventDist->RegisterEvent(this, EPE_VisorTag);
}