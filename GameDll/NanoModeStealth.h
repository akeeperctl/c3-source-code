/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2008.
-------------------------------------------------------------------------
$Id:$
$DateTime$
Description: Stealth mode implementation
-------------------------------------------------------------------------
History:
- 10-3-2008: Created by Benito G.R.
- 20-10-2009: Renamed to stealth mode

*************************************************************************/

#ifndef _NANOMODE_STEALTH_H_
#define _NANOMODE_STEALTH_H_

#include "NanoSuitDefs.h"
#include "Effects/GameEffects/CloakInterferenceGameEffect.h"


class CNanoModeStealth: public INanoMode
{

public:

	CNanoModeStealth(CNanoSuit& nanoSuit);
	virtual ~CNanoModeStealth();

	//INanoMode
	virtual void Release();

	virtual void Reset();
	virtual void Activate(bool activate);
	virtual void Update(float frameTime);
	virtual void ProcessEvent(const SNanoSuitEvent& event);
	virtual ENanoSuitDisableState GetDesiredDisableState() const; 

	inline void SetInterference(bool setActive)
	{
		m_cloakInterferenceGameEffect.SetMode(CCloakInterferenceGameEffect::eCIM_FlickerThenDeactivate);
		m_cloakInterferenceGameEffect.SetActive(setActive); 
	}

	inline void SetRestoreStealthAfterInterference( bool restoreStealth )
	{
		m_cloakInterferenceGameEffect.SetRestoreStealth( restoreStealth );
	}

	inline void SetOverrideElectricalTimer( float timer )
	{
		m_cloakInterferenceGameEffect.SetOverrideElectricalTimer( timer );
	}

	virtual void GetMemoryUsage(ICrySizer* s) const;

	virtual ENanoSuitMode GetType() const;
	//~INanoMode

	bool IsInterferenceActive() const { return m_cloakInterferenceGameEffect.IsFlagSet(GAME_EFFECT_ACTIVE); }

private:

	void SetCloak(bool set);
	void UpdateCloaking(float frameTime);
	void UpdateCloakFlickering(float frameTime);

	void StopOwnerWeapon(const CPlayer& player);

	void TriggerFlickeringPulse( const float overrideElectricTimer );

	CCloakInterferenceGameEffect m_cloakInterferenceGameEffect;
	CNanoSuit&	m_nanoSuit;

	uint32 m_suitVoiceCounter;

	float	m_cloakedTimer; // Timer used to determine cloaking event succeeded
	float	m_cloakingTimer; // Keeps track of cloaking event.

	bool m_bIsSprinting;
};

#endif
