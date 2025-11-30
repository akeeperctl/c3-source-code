/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2009.
-------------------------------------------------------------------------
Description: Particle info for player perks ('Sonar Vision' and 'Cloak Awareness')
-------------------------------------------------------------------------
History:
- 22:5:2009: Created by Tim Furnish

*************************************************************************/

#ifndef __PLAYER_PERK_PARTICLE_INFO_H__
#define __PLAYER_PERK_PARTICLE_INFO_H__

class CPlayer;

enum EPlayerPerkParticleElementID
{
	ePPPEI_Body,
	ePPPEI_Gunfire,
	ePPPEI_Projectile,
	ePPPEI_CloakAwareness,
};

class CPlayerPerkParticleInfo
{
	public:
	static bool					ShouldGenerateEffectsForEntity (EntityId thisEntity, CPlayer * pLocalPlayer, EPlayerPerkParticleElementID element);
};

#endif // __PLAYER_PERK_PARTICLE_INFO_H__
