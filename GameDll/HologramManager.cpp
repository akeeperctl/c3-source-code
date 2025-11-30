/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2010.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: 'Hologram Manager' used to control number of holograms in a level

-------------------------------------------------------------------------
History:
- 19:03:2010   16:30 : Created by Claire Allan

*************************************************************************/
#include "StdAfx.h"
#include "HologramManager.h"
#include "PlayerHologram.h"
#include "PersistantStats.h"
#include "Battlechatter.h"

const float HOLOGRAM_SQR_FLICKER_DIST = (3.0f * 3.0f);
const float HOLOGRAM_EXPLOSION_FLICKER_RATIO = 1.0f;

CHologramManager::CHologramManager()
	: m_pNanoSuitParams(&CNanoSuit::GetNanoSuitParams(eNanoSuitType_Standard))
{
}

void CHologramManager::PrecacheComplete()
{
	//The Holograms use a "Standard" nanosuit type. As there may not be any of these present, we need to ensure that
	//	there is always a valid copy of the parameters as we will otherwise end up with runtime file access
	m_pNanoSuitParams->SetCanUnload(false);
}

CHologramManager::~CHologramManager()
{
	m_pNanoSuitParams->SetCanUnload(true);
	
	if(m_pNanoSuitParams->GetNumUsers() == 0)
	{
		m_pNanoSuitParams->InvalidateData();
	}

	m_pNanoSuitParams = NULL;
}

void CHologramManager::RegisterHologram(EntityId hologramId)
{
	if(gEnv->bServer && ((int)m_activeHolograms.size() >= g_pGameCVars->g_hologram_maxNumber))
	{
		RemoveOldestHologram();
	}

	m_activeHolograms.push_back(SHologramInfo(hologramId, gEnv->pTimer->GetAsyncCurTime()));
}

void CHologramManager::UnRegisterHologram(EntityId hologramId)
{
	int numHolograms = m_activeHolograms.size();
	for(int i = 0; i < numHolograms; i++)
	{
		if(m_activeHolograms[i].hologramId == hologramId)
		{
			m_activeHolograms.removeAt(i);
			return;
		}
	}

	CRY_ASSERT_MESSAGE(0, "FAILED TO UNREGISTER HOLOGRAM");
}

void CHologramManager::RemoveOldestHologram()
{
	float oldestTime = FLT_MAX;
	int oldestHologram = -1;

	int numHolograms = m_activeHolograms.size();
	for(int i = 0; i < numHolograms; i++)
	{
		if(m_activeHolograms[i].creationTime < oldestTime)
		{
			oldestTime = m_activeHolograms[i].creationTime;
			oldestHologram = i;
		}
	}

	CRY_ASSERT_MESSAGE(oldestHologram >= 0, "FAILED TO FIND OLDEST HOLOGRAM");

	CPlayerHologram* pHologram = static_cast<CPlayerHologram*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_activeHolograms[oldestHologram].hologramId));
	if(pHologram)
	{
		pHologram->Terminate();
	}
}

int CHologramManager::GetHologramCount()
{
	return m_activeHolograms.size();
}

void CHologramManager::OnBullet(const Vec3 &pos, const Vec3 &dir, float range, EntityId shooter)
{
	int numHolograms = m_activeHolograms.size();
	if (numHolograms > 0)
	{
		Lineseg lof(pos, pos + dir*range);
		float t;

		for(int i = 0; i < numHolograms; i++)
		{
			EntityId holoId = m_activeHolograms[i].hologramId;
			IEntity *pEnt = gEnv->pEntitySystem->GetEntity(holoId);
			float d = Distance::Point_LinesegSq(pEnt->GetPos(), lof, t);
			if (d < HOLOGRAM_SQR_FLICKER_DIST)
			{
				CPlayerHologram* pHologram = static_cast<CPlayerHologram*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(holoId));
				pHologram->InitiateFlicker();

				BATTLECHATTER(BC_Hologram, shooter);

				//if we are the owner of this hologram store the entity of the shooter that attached the hologram
				IActor * pClientActor = gEnv->pGame->GetIGameFramework()->GetClientActor();
				if ( pClientActor != NULL && pClientActor->IsPlayer() && pHologram->GetOwner() == pClientActor->GetEntityId() )
				{
					CPersistantStats::GetInstance()->SetHologramAttacker(shooter);
				}
			}
		}
	}
}

void CHologramManager::OnExplosion(const Vec3 &pos, float range)
{
	int numHolograms = m_activeHolograms.size();
	if (numHolograms > 0)
	{
		const float rangeSq = sqr(range * HOLOGRAM_EXPLOSION_FLICKER_RATIO);

		for(int i = 0; i < numHolograms; i++)
		{
			EntityId holoId = m_activeHolograms[i].hologramId;
			IEntity *pEnt = gEnv->pEntitySystem->GetEntity(holoId);
			float distSq = Distance::Point_PointSq(pos, pEnt->GetPos());
			if (distSq < rangeSq)
			{
				CPlayerHologram* pHologram = static_cast<CPlayerHologram*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(holoId));
				pHologram->InitiateFlicker();
			}
		}
	}
}
