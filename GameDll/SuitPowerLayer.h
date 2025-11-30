/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2010.
-------------------------------------------------------------------------
$Id:$
$DateTime$
Description: Suit basic layer of 'powers'
-------------------------------------------------------------------------
History:
- 4-3-2008: Created by Benito G.R.
- 20-10-2009: Renamed to power mode
- 14-04-2010: Adapted from CNanoModePower to CSuitPowerLayer to accomodate new design

*************************************************************************/

#ifndef _SUIT_POWER_LAYER_H_
#define _SUIT_POWER_LAYER_H_

#include "NanoSuitDefs.h"
#include <IAISystem.h>

struct SPlayerStats;
class CNanoSuit;

class CSuitPowerLayer
{
public:

	CSuitPowerLayer();

	void Reset();
	void InitWithSuit(CNanoSuit* pNanoSuit);
	void Update(float frameTime, const SPlayerStats& playerStats);
	void ProcessEvent(const SNanoSuitEvent& event);

	void OnSuitDisabled();


private:

	void ActivateSprinting(bool activate);

	CNanoSuit	*m_pNanoSuit;

	float m_fallSpeedSafe;

	bool m_sprintingActive;
};

#endif
