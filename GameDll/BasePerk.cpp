#include "StdAfx.h"
#include "BasePerk.h"
#include "Player.h"
#include "PlayerProgression.h"


CBasePerk::CBasePerk() : m_timeTillAnnounceAvailable(0.f), m_perkId(ePerk_Null), m_forcedTiers(0), m_announceAvailablePending(false)
{
	if(gEnv->bMultiplayer)
	{
		SetTier(eTierOne);
	}
	else
	{
		//Defaulting to Tier Three for SP so doesn't change what they have currently 
		//Also taking into account that the next level is eTierMaximum (there are 2 levels in SP, Normal and Maximum)
		SetTier(eTierSPDefault);	
	}
	
}

void CBasePerk::UpdateTier()
{
	EPerkTier tier = CPlayerProgression::GetInstance()->GetPerkTier(m_perkId);
	if(tier != eTierInvalid)
	{
		SetTier(tier);
	}
}

void CBasePerk::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	PlayerPluginAssert(m_ownerPlayer->IsPerkSet(m_perkId), "Class being entered but perk is currently not set!");

	if(gEnv->bMultiplayer && m_ownerPlayer->IsClient())
	{
		EPerkTier tier = CPlayerProgression::GetInstance()->GetPerkTier(m_perkId);
		if(tier != eTierInvalid)
		{
			SetTier(tier);
		}
	}

	CPlayerPlugin::Enter(pEventDist);
}

void CBasePerk::QueueUpAvailableAnnouncement()
{
	if(m_ownerPlayer->IsClient() && gEnv->bMultiplayer)
	{
#if PLAYER_PLUGIN_DEBUGGING
		CryLog("CBasePerk::QueueUpAvailableAnnouncement() perk=%s actually queuing up for delay of %.2f", DbgGetPerkName(), CPerkManager::GetInstance()->GetVars()->perk_tell_team_perk_available_delay);
#endif
		m_announceAvailablePending=true;
		m_timeTillAnnounceAvailable = CPerkManager::GetInstance()->GetVars()->perk_tell_team_perk_available_delay;
	}
}

void CBasePerk::CancelQueuedAvailableAnnouncement()
{
#if PLAYER_PLUGIN_DEBUGGING
	CryLog("CBasePerk::CancelQueuedAvailableAnnouncement() perk=%s", DbgGetPerkName());
#endif
	m_announceAvailablePending=false;
}

bool CBasePerk::UpdateQueuedAvailableAnnouncement(float dt)
{
	bool doAnnouncement=false;

	if (m_announceAvailablePending && m_ownerPlayer->IsClient() && gEnv->bMultiplayer)
	{
		float timeRemaining = m_timeTillAnnounceAvailable - dt;

#if PLAYER_PLUGIN_DEBUGGING
		//CryLog("CBasePerk::UpdateQueuedAvailableAnnouncement() perk=%s ticking down till announce timeRemaining=%.2f", DbgGetPerkName(), timeRemaining);
#endif

		if (timeRemaining <= 0.f)
		{
			doAnnouncement=true;

#if PLAYER_PLUGIN_DEBUGGING
			CryLog("CBasePerk::UpdateQueuedAvailableAnnouncement() perk=%s its time to do the announcement!", DbgGetPerkName());
#endif

			m_announceAvailablePending=false;
		}

		m_timeTillAnnounceAvailable = timeRemaining;
	}

	return doAnnouncement;
}

void CBasePerk::SetPerkID(EPerks perkId)
{
	m_perkId = perkId;
	SetRequiredSuitMode(CPerkManager::GetInstance()->GetPerkRequiredSuitMode(perkId));
}

void CBasePerk::SetTier(EPerkTier tier)
{
	CRY_ASSERT_MESSAGE(tier > eTierInvalid && (gEnv->bMultiplayer ? (tier < eTierMax) : (tier <= eTierMax)), "Invalid tier set");
	m_tier = tier;
	if(m_ownerPlayer)
	{
		CHANGED_NETWORK_STATE(m_ownerPlayer, CPlayer::ASPECT_PERK_SETTINGS_CLIENT);
	}
	InformActiveHasChanged();
}

void CBasePerk::SetForcedTiers( uint8 forcedTiers )
{
	m_forcedTiers = forcedTiers;

	//Set the top tier (For places that call GetTier rather than IsTier)
	if((m_forcedTiers & (1 << eTierThree)) > 0)
	{
		m_tier = eTierThree;
	}
	else if((m_forcedTiers & (1 << eTierTwo)) > 0)
	{
		m_tier = eTierTwo;
	}
	else if((m_forcedTiers & (1 << eTierOne)) > 0)
	{
		m_tier = eTierOne;
	}

	InformActiveHasChanged();
}

bool CBasePerk::IsTier(EPerkTier tier) const
{
	CRY_ASSERT_MESSAGE(tier > eTierInvalid && (gEnv->bMultiplayer ? (tier < eTierMax) : (tier <= eTierMax)), "Invalid tier check");
	return m_forcedTiers == 0 ? m_tier >= tier : (m_forcedTiers & (1 << tier)) > 0;
}
	
#if PLAYER_PLUGIN_DEBUGGING
const char * CBasePerk::DbgGetPerkName() const
{
	if (g_pGame->GetGameRules())
	{
		CPerkManager* pPerk = CPerkManager::GetInstance();
		const SPerkData* pPerkData = pPerk ? pPerk->GetPerkData(m_perkId) : NULL;
		return pPerkData ? pPerkData->GetIDName() : "[Unknown Perk]";
	}
	return "[Unknown Perk]";
}

void CBasePerk::Leave()
{
	PlayerPluginAssert(! m_ownerPlayer->IsPerkSet(m_perkId), "Class being left but perk is currently set!");
	CPlayerPlugin::Leave();
}
#endif
