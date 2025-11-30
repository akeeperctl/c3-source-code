/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2009.
-------------------------------------------------------------------------
Description: Handles interference for perks that other players have, e.g E.C.M and Counter-Radar
-------------------------------------------------------------------------
History:
- 24:05:2010: Created for initial implementation of E.C.M perk

*************************************************************************/

#include "StdAfx.h"
#include "ElectronicInterferenceReceiver.h"

#include "Player.h"
#include "HUD/HUD_BootSystem.h"
#include "ActorManager.h"
#include "GameRules.h"
#include "Effects/GameEffects/HudInterferenceGameEffect.h"

CElectronicInterferenceReceiver::CElectronicInterferenceReceiver()
{
	m_ecmLoop.SetSignal("Perk_ECM");
}

CElectronicInterferenceReceiver::~CElectronicInterferenceReceiver()
{

}

void CElectronicInterferenceReceiver::Update(const float dt, CPlayer * pClientPlayer)
{
	float interferenceAmount = 0.0f;

	if(IsActive(pClientPlayer))
	{
		CActorManager * pActorManager = CActorManager::GetActorManager();

		pActorManager->PrepareForIteration();

		const int kNumActors		= pActorManager->GetNumActors();
		const int kPlayerTeamId = g_pGame->GetGameRules()->GetTeam(pClientPlayer->GetEntityId());

		for(int i = 0; i < kNumActors; i++)
		{
			SActorData actorData;
			pActorManager->GetNthActorData(i, actorData);

			if(actorData.teamId != kPlayerTeamId && actorData.health > 0 && actorData.spectatorMode == CActor::eASM_None)
			{
				IActor* pActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(actorData.entityId);
				if(pActor && pActor->IsPlayer())
				{
					CPlayer* pPlayer = static_cast<CPlayer*>(pActor);
					if(pPlayer->IsPerkActive(ePerk_ECM))
					{
						const float interference = pPlayer->GetPerkData<float>(EPD_ElectronicInterferenceAmount);

						interferenceAmount = max(interference, interferenceAmount);
					}
				}
			}
		}
		SetEffect(interferenceAmount, pClientPlayer);
	}
}

void CElectronicInterferenceReceiver::SetEffect(const float amount, CPlayer * pClientPlayer)
{
	CHudInterferenceGameEffect* pHudInterferenceGameEffect = g_pGame->GetHudInterferenceGameEffect();
	if(pHudInterferenceGameEffect)
	{
		const bool bApplyInterferenceFilter = true;
		pHudInterferenceGameEffect->SetInterference(amount,bApplyInterferenceFilter);
	}

	const EntityId clientId = pClientPlayer->GetEntityId();
	if(amount > 0.0f)
	{
		if(!m_ecmLoop.IsPlaying(clientId))
		{
			m_ecmLoop.Play(clientId);
		}
	}
	else if(m_ecmLoop.IsPlaying(clientId))
	{
		m_ecmLoop.Stop(clientId);
	}
}

bool CElectronicInterferenceReceiver::IsActive(CPlayer* pPlayer) const
{
	return !pPlayer->IsDead();
}