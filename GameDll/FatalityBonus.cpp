#include "StdAfx.h"
#include "FatalityBonus.h"

#include "GameRules.h"
#include "Player.h"
#include "HUD/HUDEventDispatcher.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDEventWrapper.h"
#include "PlayerPluginEventDistributor.h"

CFatalityBonus::CFatalityBonus()
{
	m_killStreak = 0;
	m_deathStreak = 0;
	m_rewardedPerks.clear();
	m_rewardedPerks.reserve(3);
	m_shouldRewardPerks = false;
	m_bCanRewardPerks = false;
	m_timeToRemove = 0.f;
}

void CFatalityBonus::OnEntityKilled(const HitInfo &hitInfo)
{
	const EntityId clientId = m_ownerPlayer->GetEntityId();
	if(hitInfo.targetId == clientId && hitInfo.shooterId != clientId)
	{
		if(m_killStreak) //Don't carry on after death if we have killed someone.
		{
			RemoveRewardedPerks();
			m_killStreak = 0;
		}
		m_deathStreak++;
		if((m_deathStreak >= CPerkManager::GetInstance()->GetVars()->perk_FatalityBonus_deathStreakRequired) && (g_pGameCVars->g_allowFatalityBonus != 0) && ((g_pGameCVars->g_EPD != 1) && (g_pGameCVars->g_EPD != 2)))
		{
			m_shouldRewardPerks = true;
		}
	}
	else if(hitInfo.shooterId == clientId && !m_ownerPlayer->IsFriendlyEntity(hitInfo.targetId))
	{
		m_deathStreak = 0;
		m_killStreak++;
		m_shouldRewardPerks = false;
		int requiredKills = CPerkManager::GetInstance()->GetVars()->perk_FatalityBonus_killStreakToStop;
		if (requiredKills && (m_killStreak >= requiredKills))
		{
			RemoveRewardedPerks();
		}
	}
}

void CFatalityBonus::BonusFeedback()
{
	if(m_ownerPlayer->IsClient())
	{
		SHUDEventWrapper::SimpleBannerMessage(CHUDUtils::LocalizeString("@ui_msg_fatalitybonus_awarded", CryStringUtils::toString(+m_deathStreak).c_str()), g_pGame->GetGameAudio()->GetSignalID("FatalityBonus"));
	}
}

void CFatalityBonus::HandleEvent(EPlayerPlugInEvent perkEvent, void* data)
{
	switch(perkEvent)
	{
	case EPE_Spawn:
		{
			RewardPerks();
			break;
		}
	case EPE_RoundEnd:
		{
			m_killStreak = 0;
			m_deathStreak = 0;
			m_shouldRewardPerks = false;
			break;
		};
	default:
		{	
			CBasePerk::HandleEvent (perkEvent, data);
			break;
		}
	}
}

void CFatalityBonus::RemoveRewardedPerks()
{
	int numPerks = m_rewardedPerks.size();

	for(int i = 0; i < numPerks; i++)
	{
		m_ownerPlayer->SetPerkActive(m_rewardedPerks[i], false);
	}

	m_rewardedPerks.clear();
}

void CFatalityBonus::RewardPerks()
{
	if(m_shouldRewardPerks || (g_pGameCVars->g_allowFatalityBonus == 2))
	{
		m_bCanRewardPerks = true;
		m_shouldRewardPerks = false;
	}
}

void CFatalityBonus::RewardPerk(EPerks perkId)
{
	m_ownerPlayer->SetPerkActive(perkId, true);
	m_rewardedPerks.push_back(perkId);
}

void CFatalityBonus::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	CBasePerk::Enter(pEventDist);

	CGameRules* pGameRules = g_pGame->GetGameRules();
	pGameRules->RegisterKillListener(this);

	pEventDist->RegisterEvents(this, EPE_Spawn, EPE_RoundEnd);
}

void CFatalityBonus::Leave()
{
	CGameRules* pGameRules = g_pGame->GetGameRules();
	if(pGameRules)
	{
		pGameRules->UnRegisterKillListener(this);
	}
	
	CBasePerk::Leave();
}

void CFatalityBonus::Update( const float dt )
{
	if (m_timeToRemove > 0.f)
	{
		m_timeToRemove -= dt;
		if (m_timeToRemove <= 0.f)
		{
			RemoveRewardedPerks();
		}
	}
	if (m_bCanRewardPerks)
	{
		RewardPerk(ePerk_Deflection);
		BonusFeedback();
		m_timeToRemove = CPerkManager::GetInstance()->GetVars()->perk_FatalityBonus_timeToStop;
		m_bCanRewardPerks = false;
	}
}
