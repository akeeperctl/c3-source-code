/*************************************************************************
  Crytek Source File.
  Copyright (C), Crytek Studios, 2010.
 -------------------------------------------------------------------------
  $Id$
  $DateTime$
  Description: Version of the suit disruptor that can be placed in the editor
  
 -------------------------------------------------------------------------
  History:
  - 06:05:2010: Created by Colin Gulliver

*************************************************************************/

#ifndef __SUITDISRUPTOREFFECT_H__
#define __SUITDISRUPTOREFFECT_H__

#include "PerkManager.h"
#include "Audio/AudioSignalPlayer.h"
#include "Utility/SuitDisruptorUtils.h"

class CSuitDisruptorEffect : public CGameObjectExtensionHelper<CSuitDisruptorEffect, IGameObjectExtension>
{
public:
	CSuitDisruptorEffect();
	virtual ~CSuitDisruptorEffect() {};

	// IGameObjectExtension
	virtual bool Init(IGameObject *pGameObject);
	virtual void InitClient(int channelId) {}
	virtual void PostInit(IGameObject *pGameObject);
	virtual void PostInitClient(int channelId) {}
	virtual void Release();
	virtual void FullSerialize(TSerialize ser) {};
	virtual bool NetSerialize(TSerialize ser, EEntityAspects aspect, uint8 profile, int flags);
	virtual void PostSerialize() {}
	virtual void SerializeSpawnInfo(TSerialize ser) {}
	virtual ISerializableInfoPtr GetSpawnInfo() { return 0; }
	virtual void Update(SEntityUpdateContext &ctx, int updateSlot);
	virtual void PostUpdate(float frameTime) {}
	virtual void PostRemoteSpawn() {}
  virtual void HandleEvent(const SGameObjectEvent& event);
	virtual void ProcessEvent(SEntityEvent& event);
	virtual void SetChannelId(uint16 id) {}
	virtual void SetAuthority(bool auth) {}
	virtual void GetMemoryUsage(ICrySizer *pSizer) const;
	virtual bool ReloadExtension( IGameObject * pGameObject, const SEntitySpawnParams &params );
  virtual void PostReloadExtension( IGameObject * pGameObject, const SEntitySpawnParams &params ) {}
  virtual bool GetEntityPoolSignature( TSerialize signature ) { return true; }
	//~IGameObjectExtension

  bool Reset();

private:
	CAudioSignalPlayer m_suitDisruptorPlayer;

	SuitDisruptorUtils::SSuitDisruptorParams m_disruptorParams;

	bool m_bAffectAllTeams;
};

#endif //__SUITDISRUPTOREFFECT_H__
