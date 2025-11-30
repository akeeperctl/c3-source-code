/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2004.
-------------------------------------------------------------------------
$Id: PlayerHologram.h$
$DateTime$
Description: Hologram player, a visual entity fired from the Hologram weapon mode

-------------------------------------------------------------------------
History:
- 01/04/2009 16:23:34: Created by Tom Berry

*************************************************************************/

#ifndef __PLAYERHOLOGRAM_H__
#define __PLAYERHOLOGRAM_H__

#include "Player.h"
#include "Effects/GameEffects/HologramGameEffect.h"

class CPlayerHologram : public CPlayer
{
public:
	CPlayerHologram();
	virtual ~CPlayerHologram();
	
	static const NetworkAspectType ASPECT_FLICKER = eEA_GameServerB;

	void SetParamsFromLua(SmartScriptTable &rTable);

	virtual bool Init(IGameObject * pGameObject);
	virtual void Revive(EReasonForRevive reasonForRevive);
	virtual void Physicalize(EStance stance);
	virtual bool NetSerialize( TSerialize ser, EEntityAspects aspect, uint8 profile, int flags );
	virtual void SetHealth( float health );
	virtual void Update(SEntityUpdateContext& ctx, int updateSlot);
	
	virtual void OnFootStepAnimEvent(ICharacterInstance* pCharacter, const char* boneName) {};
	virtual void UpdatePerks(SEntityUpdateContext& ctx) {};
	virtual void UpdateIPerks(const float dt) {};

	void SetTarget(const Vec3 &targetPos);
	void SetOwner(EntityId owner);
	EntityId GetOwner();

	virtual const char* GetActorClassName() const { return "CPlayerHologram"; };
	static  ActorClass GetActorClassType() { return (ActorClass)eActorClass_PlayerHologram; }
	virtual ActorClass GetActorClass() const { return (ActorClass)eActorClass_PlayerHologram; };

	void Terminate();

	void InitiateFlicker();

	void GetMemoryUsage(ICrySizer *pSizer) const
	{
		pSizer->AddObject(this, sizeof(*this));
		CPlayer::GetInternalMemoryUsage(pSizer); // collect memory of parent class
	}
protected:
	virtual bool ShouldRegisterAsAutoAimTarget() { return false; }
	virtual void OnChangeTeam();
	void UnregisterHologram();

	uint8 NetGetFlickerCount() const;
	void NetSetFlickerCount(uint8 count);

	virtual float GetBaseHeat() const { return 0.15f; }

private:

	typedef CPlayer BaseClass;

	void Initialise();
	void Shutdown();

	static const int kMaxFlickerCount = 4;

	CHologramGameEffect m_hologramGameEffect;
	Vec3 m_targetPosition;
	Vec3 m_targetFacing;
	Vec3 m_newLookFacing;
	Vec3 m_currentLookFacing;
	Vec3 m_lastPosition;
	float m_blockedTime;
	float m_lifetime;
	float m_updateLookTimer;
	float m_checkProxTimer;
	uint8 m_flickerCount;
	EntityId m_owner;
	bool m_done;
	bool m_initialised;
	bool m_moving;
	bool m_crouch;
	bool m_registered;
};

#endif //!__PLAYERHOLOGRAM_H__
