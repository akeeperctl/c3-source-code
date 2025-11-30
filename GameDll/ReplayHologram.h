/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2010.
-------------------------------------------------------------------------
$Id: ReplayHologram.h$
$DateTime$
Description: A replay entity spawned during KillCam replay

-------------------------------------------------------------------------
History:
- 03/19/2010 09:15:00: Created by Martin Sherburn

*************************************************************************/

#ifndef __REPLAYHOLOGRAM_H__
#define __REPLAYHOLOGRAM_H__

#include "ReplayObject.h"
#include "ReplayActor.h"
#include "Effects/GameEffects/HologramGameEffect.h"


class CReplayHologram : public CReplayObject
{
public:
	
	CReplayHologram();
	virtual ~CReplayHologram();

	virtual void PostInit(IGameObject *pGameObject);
	virtual void Release();
	virtual void Update(SEntityUpdateContext& ctx, int updateSlot);

	// IEntityEvent
	virtual	void ProcessEvent( SEntityEvent &event );
	virtual ComponentEventPriority GetEventPriority(const int eventID) const;
	// ~IEntityEvent

	void Initialise();

	void ShowHologramIcon();
	void InitiateFlicker();
	void ShutdownEffect();
	void SetTeam(const int8 team, const bool isFriendly);
	void SetModel(const char* pModelName);
	void AddItem( const EntityId itemId );

	void ApplyMannequinEvent(const struct SMannHistoryItem &mannEvent, float animTime);
	ILINE class IActionController* GetActionController() const { return m_pActionController; }
	ILINE SBasicReplayMovementParams& GetBasicMovement() { return m_basicMovement; }

private:
	void InitActionController();
	void DeleteActionController();
	void UpdateCharacter();

	struct SAnimationContext* m_pAnimContext;
	class IActionController* m_pActionController;
	const class IAnimationDatabase* m_pAnimDB;

	CHologramGameEffect m_hologramGameEffect;
	SBasicReplayMovementParams m_basicMovement;
	CReplayItemList m_itemList;
};

#endif //!__REPLAYHOLOGRAM_H__
