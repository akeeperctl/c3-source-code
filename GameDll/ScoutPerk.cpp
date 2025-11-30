#include "StdAfx.h"
#include "ScoutPerk.h"
#include "HUD/HUDEventDispatcher.h"
#include "GameRules.h"
#include "Player.h"

CScoutPerk::CScoutPerk()
{

}

void CScoutPerk::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	CBasePerk::Enter(pEventDist);

	if(m_ownerPlayer->IsClient())
	{
		if(IsTier(eTierTwo))
		{
			if(CGameRules* pGameRules = g_pGame->GetGameRules())
			{
				pGameRules->RegisterRevivedListener(this);
			}

			TriggerSingleRadarSweep();
		}
	}
}

void CScoutPerk::Leave()
{
	CBasePerk::Leave();

	if(CGameRules* pGameRules = g_pGame->GetGameRules())
	{
		pGameRules->UnRegisterRevivedListener(this);
	}

	if(m_ownerPlayer->IsClient())
	{
		if(IsTier(eTierThree))
		{
			SHUDEvent hudevent_showEnemyHealthBars(eHUDEvent_ShowEnemyHealthbars);
			hudevent_showEnemyHealthBars.AddData(false);
			CHUDEventDispatcher::CallEvent(hudevent_showEnemyHealthBars);
		}
	}
}

void CScoutPerk::InformActiveHasChanged()
{
	if(IsRunning())
	{
		if(IsTier(eTierThree) && m_ownerPlayer->IsClient())
		{
			SHUDEvent hudevent_showEnemyHealthBars(eHUDEvent_ShowEnemyHealthbars);
			hudevent_showEnemyHealthBars.AddData(true);
			CHUDEventDispatcher::CallEvent(hudevent_showEnemyHealthBars);
		}

		TriggerSingleRadarSweep();
	}
}

void CScoutPerk::EntityRevived( EntityId entityId )
{
	if(entityId == m_ownerPlayer->GetEntityId())
	{
		TriggerSingleRadarSweep();
	}
}

void CScoutPerk::TriggerSingleRadarSweep() const
{
	if(IsTier(eTierTwo) && m_ownerPlayer->IsClient())
	{
		const SHUDEvent hudevent_rescanActors(eHUDEvent_RescanActors);
		CHUDEventDispatcher::CallEvent(hudevent_rescanActors);

		SHUDEvent hudevent_sweepRadar(eHUDEvent_SetRadarSweepCount);
		hudevent_sweepRadar.AddData((int)1);
		CHUDEventDispatcher::CallEvent(hudevent_sweepRadar);
	}
}
