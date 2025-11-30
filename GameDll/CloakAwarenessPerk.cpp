#include "StdAfx.h"
#include "CloakAwarenessPerk.h"

#include "Player.h"
#include "PerkManager.h"
#include "Battlechatter.h"
#include "GameRules.h"
#include "PlayerPerkParticleInfo.h"
#include "PlayerPluginEventDistributor.h"

CloakAwarenessPerk::CloakAwarenessPerk(const float* range, const float* timeTillFlicker2, const float* timeTillFlicker3, const float* flickerTime, const float* timeFromUncloakToKill)
{
	m_flickerTimer = 0.0f;

	m_timeTillFlickerTierTwo = timeTillFlicker2;
	m_timeTillFlickerTierThree = timeTillFlicker3;

	m_range = range;
	m_suitFlickerTime = flickerTime;
	m_timeFromUncloakToKill = timeFromUncloakToKill;

	m_signal.SetSignal("Perk_CloakAwareness");
}

void CloakAwarenessPerk::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	CBasePerk::Enter(pEventDist);

	pEventDist->RegisterEvent(this, EPE_PlayerCloaking);
}

void CloakAwarenessPerk::HandleEvent(EPlayerPlugInEvent perkEvent, void* data)
{
	switch(perkEvent)
	{
	case EPE_PlayerCloaking:
		{
			if(m_ownerPlayer->IsClient())
			{
				EntityId* pId = (EntityId*) data;
				EntityId entityId = *pId;
				IActor *pActor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(entityId);
				if(pActor)
				{
					CPlayer* pPlayer = static_cast<CPlayer*>(pActor);

					if(ShouldGenerateParticles(pPlayer))
					{
						NET_BATTLECHATTER(BC_CloakedEnemy, pPlayer);

						CBasePerk::EPerkTier tier = GetTier();
						uint32 tierIndex = tier-1;
						pPlayer->GetCloakAwarenessGameEffect().StartMainEffect(tierIndex);
						m_signal.Play(pPlayer->GetEntityId());
					}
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

void CloakAwarenessPerk::Update(const float dt)
{
	if(m_ownerPlayer->IsClient())
	{
		m_flickerTimer+= dt;
		CBasePerk::EPerkTier tier = GetTier();
		if(tier >= eTierTwo)
		{
			const float flickerTime = tier == eTierTwo ? *m_timeTillFlickerTierTwo : *m_timeTillFlickerTierThree;
			if(m_flickerTimer > flickerTime)
			{
				m_flickerTimer = 0.0f;

				IActorIteratorPtr pIt = g_pGame->GetIGameFramework()->GetIActorSystem()->CreateActorIterator();
				while (IActor* pActor = pIt->Next())
				{
					CPlayer* pPlayer = static_cast<CPlayer*>(pActor);
					if(pPlayer->GetActorSuitGameParameters().IsCloakEnabled() && ShouldGenerateParticles(pPlayer))
					{
						uint32 tierIndex = tier-1;
						pPlayer->GetCloakAwarenessGameEffect().ApplyInterference(tierIndex);
						m_signal.Play(pPlayer->GetEntityId());
					}
				}
			}
		}
	}
}

bool CloakAwarenessPerk::ShouldGenerateParticles(CPlayer* pPlayer)
{
	Vec3 worldPos = m_ownerPlayer->GetEntity()->GetWorldPos();
	float distance = worldPos.GetDistance(pPlayer->GetEntity()->GetWorldPos());
	if(distance < (*m_range))
	{
		return CPlayerPerkParticleInfo::ShouldGenerateEffectsForEntity(pPlayer->GetEntityId(), m_ownerPlayer, ePPPEI_CloakAwareness);
	}

	return false;
}

const void* CloakAwarenessPerk::GetData(EPlayerPlugInData dataType)
{
	switch(dataType)
	{
		case EPD_CloakAwarenessTimeFromUnCloak:
		{
			return m_timeFromUncloakToKill;
		}
	}

	return NULL;
}