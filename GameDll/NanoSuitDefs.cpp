/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2008.
-------------------------------------------------------------------------
$Id:$
$DateTime$
Description:  Common definitions for the Nanosuit v2 
-------------------------------------------------------------------------
History:
- 4-3-2010: Created by Ian Masters for serialization purposes

*************************************************************************/

#include "StdAfx.h"
#include "NanoSuitDefs.h"

void SNanoSuitGameParameters::Serialize( TSerialize ser )
{
	// [Ian|02.03.10] I was going to save m_lastMode and m_lastState for completeness but they don't appear to be used anywhere.
	// [Ian|03.03.10] Will be revisiting these shortly to strip all references from engine.

	// Double check that int& is the same size as enum
	COMPILE_TIME_ASSERT(sizeof(int&) == sizeof(m_mode));
	union {ENanoSuitMode *pM; int *pI;}u; u.pM = &m_mode;
	ser.Value("suitMode", *u.pI);
	union {ENanoSuitState *pM; int *pI;}u1; u1.pM = &m_state;
	ser.Value("suitState", *u1.pI);
	//ser.Value("isMenuOpen", m_isMenuOpen);

	m_props.Serialize(ser); // m_propsBase also?
	for (int i = 0; i < eNEB_NumEnergyBars; ++ i)
	{
		m_energy[i].Serialize(ser, i);
	}
}

void SNanoSuitEnergy::Serialize(TSerialize ser, int index)
{
	CryFixedStringT<16> groupName;
	groupName.Format("EnergyBar%d", index);
	ser.BeginGroup(groupName.c_str());

	ser.Value("currentEnergy", m_currentEnergy);
	//ser.Value("consumptionRateMin", m_consumptionRateMin);
	//ser.Value("consumptionRateMax", m_consumptionRateMax);
	//ser.Value("maxSpeedReferenceForConsumption", m_maxSpeedReferenceForConsumption);
	//ser.Value("speedToConsumptionRateCurve", m_speedToConsumptionRateCurve);
	//ser.Value("dynamicEnergyImmediate", m_dynamicEnergyImmediate);
	//ser.Value("dynamicScaleEnergy", m_dynamicScaleEnergy);
	ser.Value("disabledTimeOut", m_disabledTimeOut);
	//ser.Value("regenerationDelay", m_regenerationDelay);
	ser.Value("recharging", m_recharging);
	ser.Value("isPermanentlyDisabled", m_isPermanentlyDisabled);
	union {ENanoSuitState *pM; int *pI;} u; u.pM = &m_lastSuitState;
	ser.Value("lastSuitState", *u.pI);
	// m_baseParams?

	ser.EndGroup();
}

void SNanoSuitProperties::Serialize(TSerialize ser)
{
}

ENanoSuitMultiplayerMappedMode SNanoSuitGameParameters::GetMultiplayerMappedMode() const
{
	if(IsSuitFlagSet(eNanoSuitFlag_VisorOn))
	{
		return eNanoSuitMultiplayerMappedMode_Tactical;
	}
	else if(GetMode() == eNanoSuitMode_Armor)
	{
		return eNanoSuitMultiplayerMappedMode_Armor;
	}
	else if(GetMode() == eNanoSuitMode_Stealth)
	{
		return eNanoSuitMultiplayerMappedMode_Stealth;
	}
	else
	{
		return eNanoSuitMultiplayerMappedMode_Power;
	}
}
