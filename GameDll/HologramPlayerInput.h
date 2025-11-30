#ifndef __HOLOGRAMPLAYERINPUT_H__
#define __HOLOGRAMPLAYERINPUT_H__

#pragma once

#include "IPlayerInput.h"

class CPlayer;

class CHologramPlayerInput : public IPlayerInput
{
public:
	CHologramPlayerInput( CPlayer * pPlayer );

	// IPlayerInput
	virtual void PreUpdate();
	virtual void Update();
	virtual void PostUpdate();

	virtual void SetState( const SSerializedPlayerInput& input );
	virtual void GetState( SSerializedPlayerInput& input );

	virtual void OnAction(  const ActionId& action, int activationMode, float value  ) {};

	virtual void Reset();
	virtual void DisableXI(bool disabled);
	virtual void ClearXIMovement() {};

	virtual void GetMemoryUsage(ICrySizer * s) const {s->Add(*this);}

	virtual EInputType GetType() const
	{
		return HOLOGRAM_PLAYER_INPUT;
	};

	ILINE virtual uint32 GetMoveButtonsState() const { return 0; }
	ILINE virtual uint32 GetActions() const { return 0; }

	virtual float GetLastRegisteredInputTime() const { return 0.0f; }
	virtual void SerializeSaveGame( TSerialize ser ) {}
	// ~IPlayerInput

protected:
	CPlayer * m_pPlayer;
	SSerializedPlayerInput m_curInput;

	void UpdateMoveRequest();

	Vec3		m_lookDir;
};


#endif
