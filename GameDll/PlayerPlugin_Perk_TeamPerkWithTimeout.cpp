#include "StdAfx.h"
#include "PlayerPlugin_Perk_TeamPerkWithTimeout.h"
#include "PlayerPlugin_ScoreRewards.h"
#include "Player.h"
#include "PerkDbgDisplay.h"
#include "GameRules.h"
#include "Utility/StringUtils.h"
#include "Audio/AudioSignalPlayer.h"
#include "PlayerProgression.h"
#include "Audio/Announcer.h"
#include "HUD/HUDEventDispatcher.h"
#include "PlayerPluginEventDistributor.h"

#include "GameCodeCoverage/GameCodeCoverageTracker.h"

CPlayerPlugin_Perk_TeamPerkWithTimeout::CPlayerPlugin_Perk_TeamPerkWithTimeout(ETeamPerks teamPerkID, float duration, const char* startSignal, const char* stopSignal, const char* loopSignal) :
	m_teamPerkID(teamPerkID),
	m_duration(duration),
	m_timeAlive(0.f),
	m_activatedPerkForTeam(0),
	m_active(false),
	m_activatable(true)
{

	m_startSignalID = startSignal ? g_pGame->GetGameAudio()->GetSignalID(startSignal) : INVALID_AUDIOSIGNAL_ID;
	m_stopSignalID = stopSignal ? g_pGame->GetGameAudio()->GetSignalID(stopSignal) : INVALID_AUDIOSIGNAL_ID;
	if(loopSignal)
	{
		m_loopSignal.SetSignal(loopSignal);
	}

	CRY_ASSERT(teamPerkID == eTeamPerk_Radar);
}

void CPlayerPlugin_Perk_TeamPerkWithTimeout::Activate()
{
	if(!m_active)
	{
		m_activatable = false;
		m_active = true;

		CGameRules * rules = g_pGame->GetGameRules();
		PlayerPluginLog ("On team %d, Starting now!", rules->GetTeam(m_ownerPlayer->GetEntityId()));
		EntityId entityId = m_ownerPlayer->GetEntityId();
		ActivatePerkForTeam(rules->GetTeam(entityId), entityId);

		if(m_ownerPlayer->IsClient())
		{
			if(m_perkId == ePerk_TeamSuperRadar)
			{
				CPlayerProgression::GetInstance()->Event(EPP_TeamRadar);
			}
		}

		if(m_ownerPlayer->IsClient())
		{
			CAudioSignalPlayer::JustPlay(m_startSignalID, entityId);
			m_loopSignal.Play(entityId);

			STeamPerkActivated data(m_perkId);
			m_ownerPlayer->SendPerkEvent(EPE_TeamPerkActivated, &data);

			CancelQueuedAvailableAnnouncement(); // no need to announce this perk now we've just used it!
		}

	}
}

const void* CPlayerPlugin_Perk_TeamPerkWithTimeout::GetData(EPlayerPlugInData dataType)
{
	switch(dataType)
	{
		case EPD_ActivatableTeamPerk:
			return &m_activatable;
	}
	return NULL;
}

void CPlayerPlugin_Perk_TeamPerkWithTimeout::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	CCCPOINT_IF(m_ownerPlayer->IsClient(),  Perk_TeamPerkWithTimeout_Enter_LocalPlayer);
	CCCPOINT_IF(!m_ownerPlayer->IsClient(), Perk_TeamPerkWithTimeout_Enter_NonLocalPlayer);

	CBasePerk::Enter(pEventDist);

	QueueUpAvailableAnnouncement();

	pEventDist->RegisterEvents(this, EPE_Reset, EPE_SetTeam, EPE_ActivateTeamPerk);
}

void CPlayerPlugin_Perk_TeamPerkWithTimeout::Leave()
{
	bool isClient = m_ownerPlayer->IsClient();

	CCCPOINT_IF(isClient,  Perk_TeamPerkWithTimeout_Leave_LocalPlayer);
	CCCPOINT_IF(!isClient, Perk_TeamPerkWithTimeout_Leave_NonLocalPlayer);


	m_active = false;

	ActivatePerkForTeam(0, m_ownerPlayer->GetEntityId());

	CBasePerk::Leave();

	if(isClient)
	{
		EntityId entityId = m_ownerPlayer->GetEntityId();
		CAudioSignalPlayer::JustPlay(m_stopSignalID, entityId);
		m_loopSignal.Stop(entityId);
	}
}

void CPlayerPlugin_Perk_TeamPerkWithTimeout::HandleEvent(EPlayerPlugInEvent perkEvent, void* data)
{
	CBasePerk::HandleEvent (perkEvent, data);

	switch(perkEvent)
	{
		case EPE_Reset:
		m_timeAlive = 0.f;
		m_activatable = true;
		break;

		case EPE_SetTeam:
		{
			const STeamChangeInfo * teamChangeInfo = (const STeamChangeInfo *)data;
			CGameRules * rules = g_pGame->GetGameRules();

			EntityId entityId = m_ownerPlayer->GetEntityId();
			PlayerPluginAssert(rules->GetTeam(entityId) == teamChangeInfo->newTeamNum, "New team numbers should match");
			PlayerPluginAssert((!m_activatedPerkForTeam) || (m_activatedPerkForTeam == teamChangeInfo->oldTeamNum), "Old team numbers should match");

			PlayerPluginLog("Changed team from %d to %d", teamChangeInfo->oldTeamNum, teamChangeInfo->newTeamNum);
			if (m_active)
			{
				ActivatePerkForTeam(teamChangeInfo->newTeamNum, entityId);
			}
			break;
		}

		case EPE_ActivateTeamPerk:
		{
			Activate();
			break;
		}
	}
}

void CPlayerPlugin_Perk_TeamPerkWithTimeout::Update(const float dt)
{
	if(m_active)
	{
		m_timeAlive += dt;
	}
	
	EntityId entityId = m_ownerPlayer->GetEntityId();

	if(m_ownerPlayer->IsClient())
	{
		const float duration = CTeamPerks::AdjustTime(m_ownerPlayer, m_duration);
		PlayerPluginWatch("Time alive = %.1f / %.1f", m_timeAlive, duration);
		if (m_timeAlive > duration)
		{
			m_ownerPlayer->SetPerkActive(m_perkId, false);
		}
		else
		{
			//iconData->SetIconDrainAmount(m_perkId, m_timeAlive / m_duration);
		}

		//m_loopSignal.SetRtpc( entityId, CAudioSignalPlayer::SRtpcParam::Create("boost", 1.0f - (m_timeAlive/duration)) );

		if (UpdateQueuedAvailableAnnouncement(dt))
		{
			if(m_perkId == ePerk_TeamSuperRadar)
			{
				CAnnouncer::GetInstance()->Announce("TeamRadarAvailable", CAnnouncer::eAC_inGame);
			}
		}
	}
}

void CPlayerPlugin_Perk_TeamPerkWithTimeout::NetSerialize(TSerialize ser, EEntityAspects aspect, uint8 profile, int flags)
{
	if(aspect == CPlayer::ASPECT_PERK_TEAMPERK_CLIENT)
	{
		NET_PROFILE_SCOPE("TeamPerkWithTimeout", ser.IsReading());

		bool previousActive = m_active;
		ser.Value("active", m_active, 'bool');
		if(m_active != previousActive)	//must be reading and changed
		{
			CGameRules * rules = g_pGame->GetGameRules();
			EntityId entityId = m_ownerPlayer->GetEntityId();
			ActivatePerkForTeam(m_active ? rules->GetTeam(entityId) : 0, entityId);
		}
	}
}

void CPlayerPlugin_Perk_TeamPerkWithTimeout::ActivatePerkForTeam(int team, EntityId activatorId)
{
	CGameRules * pGameRules = g_pGame->GetGameRules();
	if (pGameRules)
	{
		//This is a special case to make radar and counter radar work in Instant Action
		//Ideally in future projects we'd change instant action so every player is on a team (instead of having no teams as it is now)
		if(pGameRules->GetGameMode() == eGM_InstantAction)
		{
			switch (m_teamPerkID)
			{
			case eTeamPerk_Radar:
				{
					if(m_active)
					{
						CAnnouncer::GetInstance()->Announce(m_ownerPlayer->GetEntityId(), "TeamRadar", CAnnouncer::eAC_inGame);
					}
					if(m_ownerPlayer->IsClient())
					{
						SHUDEvent eventTeamRadar(eHUDEvent_OnTeamRadarChanged);
						eventTeamRadar.AddData(SHUDEventData(m_active));
						CHUDEventDispatcher::CallEvent(eventTeamRadar);
						CHANGED_NETWORK_STATE(m_ownerPlayer, CPlayer::ASPECT_PERK_TEAMPERK_CLIENT);
					}
				}
			}
		}
		else if (m_activatedPerkForTeam != team)
		{
			pGameRules->UpdateTeamPerkCount(m_activatedPerkForTeam, m_teamPerkID, activatorId, -1);
			pGameRules->UpdateTeamPerkCount(team, m_teamPerkID, activatorId, 1);
			m_activatedPerkForTeam = team;

			if(m_ownerPlayer->IsClient())
			{
				CHANGED_NETWORK_STATE(m_ownerPlayer, CPlayer::ASPECT_PERK_TEAMPERK_CLIENT);
			}
		}
	}
	else
	{
		// The only time having no rules is OK is when we're leaving because the game's over (i.e. when setting team number to 0)
		PlayerPluginAssert(team == 0, "Failed to find game rules while setting team number in team perk plug-in class");
	}
}
