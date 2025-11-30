#include "StdAfx.h"
#include "AlienGunshipPerk.h"
#include "Player.h"
#include "AlienGunshipManager.h"
#include "GameRules.h"
#include "HUD/HUDEventDispatcher.h"
#include "HUD/HUDEventWrapper.h"
#include "PlayerProgression.h"
#include "Audio/Announcer.h"
#include "PlayerPluginEventDistributor.h"


//------------------------------------------------------------------------
CAlienGunshipPerk::CAlienGunshipPerk()
	: m_deactivatePerk(false)
{

}

//------------------------------------------------------------------------
CAlienGunshipPerk::~CAlienGunshipPerk()
{

}

//------------------------------------------------------------------------
void CAlienGunshipPerk::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	CBasePerk::Enter(pEventDist);

	QueueUpAvailableAnnouncement();

	pEventDist->RegisterEvent(this, EPE_ActivateTeamPerk);
}

//------------------------------------------------------------------------
void CAlienGunshipPerk::HandleEvent(EPlayerPlugInEvent perkEvent, void* data)
{
	if(perkEvent ==  EPE_ActivateTeamPerk)
	{
		PlayerPluginAssert(m_ownerPlayer->IsClient(), "EPE_ActivateTeamPerk should only be received by client!");
		
		if(m_deactivatePerk == false)
		{
			CAlienGunshipManager* pGunshipManager = g_pGame->GetGameRules()->GetAlienGunshipManager();

			STeamPerkActivated perkdata(m_perkId);
			m_ownerPlayer->SendPerkEvent(EPE_TeamPerkActivated, &perkdata);
			CPlayerProgression::GetInstance()->Event(EPP_AlienGunship);

			pGunshipManager->ClRequestAlienGunship(*m_ownerPlayer);

			CancelQueuedAvailableAnnouncement(); // no need to announce this perk now we've just used it!
		}

		m_deactivatePerk = true;
	}
	else
	{
		CBasePerk::HandleEvent (perkEvent, data);
	}
}

//------------------------------------------------------------------------
void CAlienGunshipPerk::Update( const float dt )
{
	if(m_deactivatePerk)
	{
		m_ownerPlayer->SetPerkActive(m_perkId, false);
		m_deactivatePerk = false;
	}

	if (UpdateQueuedAvailableAnnouncement(dt))
	{
		CAnnouncer::GetInstance()->Announce("AlienGunshipAvailable", CAnnouncer::eAC_inGame);
	}
}
