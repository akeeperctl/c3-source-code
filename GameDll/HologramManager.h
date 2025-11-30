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
#ifndef __HOLOGRAMMANAGER_H__
#define __HOLOGRAMMANAGER_H__

#if _MSC_VER > 1000
# pragma once
#endif

#define MAX_HOLOGRAMS (MAX_PLAYER_LIMIT)

#include <CryFixedArray.h>

class CNanoSuitParams;

class CHologramManager
{

	struct SHologramInfo
	{
		SHologramInfo(EntityId _id, float _time) : hologramId(_id), creationTime(_time) {};
		
		EntityId hologramId;
		float creationTime;
	};

public:
	CHologramManager(); 
	~CHologramManager();

	void RegisterHologram(EntityId hologramId);
	void UnRegisterHologram(EntityId hologramId);
	int GetHologramCount();

	void PrecacheComplete();

	void OnBullet(const Vec3 &pos, const Vec3 &dir, float range, EntityId shooter);
	void OnExplosion(const Vec3 &pos, float range);

private:

	void RemoveOldestHologram();

	CNanoSuitParams * m_pNanoSuitParams;

	CryFixedArray<SHologramInfo, MAX_HOLOGRAMS>  m_activeHolograms;
};


#endif // __HOLOGRAMMANAGER_H__
