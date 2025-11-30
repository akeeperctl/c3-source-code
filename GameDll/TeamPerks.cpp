#include "StdAfx.h"
#include "TeamPerks.h"

#include "Player.h"
#include "GameCVars.h"
#include "GameRules.h"
#include "PerkDbgDisplay.h"
#include "Audio/AudioSignalPlayer.h"
#include "HUD/HUDEventDispatcher.h"
#include "GameCodeCoverage/GameCodeCoverageTracker.h"
#include "Audio/Announcer.h"

STeamPerkData::STeamPerkData(const char * name, const char * announcement)
{
	m_name = name;
	m_announcement = announcement;
};

const STeamPerkData CTeamPerks::s_teamPerkList[] =
{
	STeamPerkData ("Radar",			"TeamRadar"),
	STeamPerkData ("PowerReductionStealth",	""),
	STeamPerkData ("PowerReductionArmour", ""),
	STeamPerkData ("PowerReductionDefault", "")
};

CTeamPerks::CTeamPerks(void)
{
	memset (m_teamPerkActivationInfo, 0, sizeof(m_teamPerkActivationInfo));
}

void CTeamPerks::Update(float fFrameTime)
{
	for (int i=0; i<eTeamPerk_Last; i++)
	{
		if (m_teamPerkActivationInfo[i].m_numReasonsToBeActive)
		{
			PerkDbgDisplay("TEAM %p: %d team-members are enabling '%s' team perk", this, m_teamPerkActivationInfo[i].m_numReasonsToBeActive, s_teamPerkList[i].m_name);
		}
	}
}

void CTeamPerks::UpdateTeamPerkCount(int teamNum, ETeamPerks teamPerkID, EntityId activatorId, int change)
{
	CRY_ASSERT_MESSAGE(teamPerkID >= 0 && teamPerkID < eTeamPerk_Last, string().Format("Invalid team perk ID %d! About to access data outside of array bounds!", teamPerkID));
	STeamPerkActivationInfo * info = & m_teamPerkActivationInfo[teamPerkID];

	bool wasActive = (info->m_numReasonsToBeActive > 0);
	info->m_numReasonsToBeActive += change;
	CRY_ASSERT_MESSAGE(info->m_numReasonsToBeActive >= 0, string().Format("Number of reasons for team perk %d to be active has dropped to %d! This should not happen!", teamPerkID, info->m_numReasonsToBeActive));
	bool nowActive = info->m_numReasonsToBeActive > 0;
	
	CryLog ("[TEAMPERK] Team %d team-perk %d was %s, is now %s; reasons to be active = %d (just changed by %d)", teamNum, teamPerkID, wasActive ? "on" : "off", nowActive ? "on" : "off", info->m_numReasonsToBeActive, change);

	if (nowActive != wasActive)
	{
		TeamPerkStateHasChanged(teamPerkID, teamNum, activatorId, nowActive);
	}
}

//===============================================================================================
// This function should ONLY give feedback about a team perk being activated or deactivated!
//===============================================================================================
void CTeamPerks::TeamPerkStateHasChanged(ETeamPerks teamPerk, int teamNum, EntityId activatorId, bool isNowOn)
{
	if (isNowOn)
	{
		CActor* pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(activatorId));
		if (pActor)
		{
			EPerks perk = ePerk_Null;
			switch (teamPerk)
			{
			case eTeamPerk_Radar:
				perk = ePerk_TeamSuperRadar;
				break;
			}
			if (perk != ePerk_Null)
			{
				pActor->GetTelemetry()->OnTeamPerkActivated(STeamPerkActivated(perk));
			}
		}
	}

	EntityId localActorId = gEnv->pGame->GetIGameFramework()->GetClientActorId();
	
	if (localActorId == 0)
	{
		CryLogAlways ("[TEAMPERK] A team perk is getting %s while there's no local player! Skipping all feedback!", isNowOn ? "enabled" : "disabled");
	}
	else
	{
		bool localTeam = teamNum == g_pGame->GetGameRules()->GetTeam(localActorId);
		assert((size_t)teamPerk<sizeof(s_teamPerkList) / sizeof(s_teamPerkList[0]));
		if(isNowOn && s_teamPerkList[teamPerk].m_announcement[0] != '\0')
		{
			CAnnouncer::GetInstance()->Announce(activatorId, s_teamPerkList[teamPerk].m_announcement, CAnnouncer::eAC_inGame);
		}

		CryLog ("[TEAMPERK] Team perk '%s' %s for %s team", s_teamPerkList[teamPerk].m_name, isNowOn ? "enabled" : "disabled", localTeam ? "local player's" : "enemy");

		switch (teamPerk)
		{
		case eTeamPerk_Radar:
			{
				CCCPOINT_IF(isNowOn && localTeam, TeamPerk_EnhancedRadarOn_MyTeam);
				CCCPOINT_IF(!isNowOn && localTeam, TeamPerk_EnhancedRadarOff_MyTeam);
				CCCPOINT_IF(isNowOn && !localTeam, TeamPerk_EnhancedRadarOn_EnemyTeam);
				CCCPOINT_IF(!isNowOn && !localTeam, TeamPerk_EnhancedRadarOff_EnemyTeam);

				IActor *pActor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(localActorId);
				if(pActor != NULL && pActor->IsPlayer())
				{
					if(isNowOn && !localTeam)
					{
						CPlayer* pPlayer = static_cast<CPlayer*>(pActor);
						if(pPlayer->IsPerkActive(ePerk_BlindSpot))
						{
							CAudioSignalPlayer::JustPlay("Perk_RadarJammer", localActorId);
						}
					}
					if(localTeam)
					{
						SHUDEvent eventTeamRadar(eHUDEvent_OnTeamRadarChanged);
						eventTeamRadar.AddData(SHUDEventData(isNowOn));
						CHUDEventDispatcher::CallEvent(eventTeamRadar);
					}
				}
			}
			break;
		}
	}
}



//static
float CTeamPerks::AdjustTime(EntityId ownerId, const float time)
{
	if (CActor* pOwnerActor = static_cast<CActor*>(gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(ownerId)))
	{
		if(pOwnerActor->IsPlayer())
		{
			CPlayer* pOwnerPlayer = static_cast<CPlayer*>(pOwnerActor);
			return AdjustTime(pOwnerPlayer, time);
		}
	}

	return time;
}

//static
float CTeamPerks::AdjustTime(CPlayer* pOwnerPlayer, const float time)
{
	if(pOwnerPlayer && pOwnerPlayer->IsPerkActive(ePerk_Dogtag))
	{
		CBasePerk* pDogtagInstance = pOwnerPlayer->GetPerkInstance(ePerk_Dogtag);
		if(pDogtagInstance->IsTier(CBasePerk::eTierThree))
		{
			return time * CPerkManager::GetInstance()->GetVars()->perk_Dogtag_teamPerkTimeScale;
		}
	}

	return time;
}
