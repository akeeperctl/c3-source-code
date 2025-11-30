/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2009.
-------------------------------------------------------------------------
Description: Handles interference for perks that other players have, e.g E.C.M and Counter-Radar
-------------------------------------------------------------------------
History:
- 24:05:2010: Created for initial implementation of E.C.M perk

*************************************************************************/

#ifndef __ELECTRONIC_INTERFERENCE_RECEIVER_H__
#define __ELECTRONIC_INTERFERENCE_RECEIVER_H__

#include "Audio/AudioSignalPlayer.h"


class CPlayer;

class CElectronicInterferenceReceiver
{
public:
	CElectronicInterferenceReceiver();
	virtual ~CElectronicInterferenceReceiver();

	void Update(const float dt, CPlayer * pClientPlayer);

	void SetLocalPlayer(CPlayer* pPlayer);

protected:
	void SetEffect(const float amount, CPlayer * pClientPlayer);
	bool IsActive(CPlayer * pClientPlayer) const;

	CAudioSignalPlayer m_ecmLoop;
};

#endif