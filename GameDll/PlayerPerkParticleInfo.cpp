/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2009.
-------------------------------------------------------------------------
Description: Particle info for player perks ('Sonar Vision' and 'Cloak Awareness')
-------------------------------------------------------------------------
History:
- 22:5:2009: Created by Tim Furnish

*************************************************************************/

#include "StdAfx.h"
#include "PlayerPerkParticleInfo.h"
#include "GameCVars.h"
#include "Player.h"

bool CPlayerPerkParticleInfo::ShouldGenerateEffectsForEntity(EntityId thisEntity, CPlayer * pLocalPlayer, EPlayerPerkParticleElementID element)
{
	const CPerkManager::SPerkVars * perkVars = CPerkManager::GetInstance()->GetVars();
	if (perkVars->perk_particleTypesToHide & (1 << element))
	{
		return false;
	}

	switch (perkVars->perk_particleTypesGenerateOnWho)
	{
		case 0:
		return pLocalPlayer->IsFriendlyEntity(thisEntity) == false;
		break;

		case 1:
		return thisEntity != pLocalPlayer->GetEntityId();
		break;
	}

	return true;
}
