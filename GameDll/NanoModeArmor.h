/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2008.
-------------------------------------------------------------------------
$Id:$
$DateTime$
Description: Armor mode implementation
-------------------------------------------------------------------------
History:
- 10-3-2008: Created by Benito G.R.
- 20-10-2009: Renamed to armor mode

*************************************************************************/

#ifndef _NANOMODE_ARMOR_H_
#define _NANOMODE_ARMOR_H_

#include "NanoSuitDefs.h"
#include "Effects/GameEffects/ArmourGameEffect.h"

class CNanoModeArmor: public INanoMode
{

public:

	CNanoModeArmor(CNanoSuit& nanoSuit);
	virtual ~CNanoModeArmor();

	//INanoMode
	virtual void Release();

	virtual void Reset();
	virtual void Activate(bool activate);
	virtual void Update(float frameTime);
	virtual void ProcessEvent(const SNanoSuitEvent& event);
	virtual ENanoSuitDisableState GetDesiredDisableState() const; 

	virtual void GetMemoryUsage(ICrySizer* s) const;

	virtual ENanoSuitMode GetType() const;
	//~INanoMode

private:

	void ModifiedNanoSuitProperties(SNanoSuitProperties& modifiedProperties) const;
	void ModifiedNanoSuitEnergyParams(SNanoSuitEnergyParams& modifiedEnergyParams) const;

	void ApplySuitModulesArmorModifiers();

	CNanoSuit&	m_nanoSuit;
	CArmourGameEffect		m_armourGameEffect;

	uint32  m_suitVoiceCounter;

	float		m_heavyArmorHitAbsorption;
	float   m_lightArmorMeleeAbsorption;
	bool		m_armorWasDisabledByHit;
};

#endif
