/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2010.
-------------------------------------------------------------------------
$Id:$
$DateTime$
Description: Default nano suit mode 
-------------------------------------------------------------------------
History:
- 14-04-2010: Created by Benito G.R.

*************************************************************************/

#include "StdAfx.h"
#include "NanoSuit_v2.h"
#include "NanoModeDefault.h"
#include "GameCodeCoverage/GameCodeCoverageTracker.h"
#include "Player.h"
#include "AI/GameAIRecorder.h"

CNanoModeDefault::CNanoModeDefault(CNanoSuit& nanoSuit)
: m_nanoSuit(nanoSuit)
{
}

CNanoModeDefault::~CNanoModeDefault()
{
}

//-----------------------------------
void CNanoModeDefault::Release()
{
	delete this;
}

//-------------------------------------
void CNanoModeDefault::Reset()
{

}

//-------------------------------------
void CNanoModeDefault::Activate(bool activate)
{
	if(activate)
	{
		CCCPOINT(Nanosuit_DefaultMode_On);

		m_nanoSuit.m_suitGameParams.ApplyGameParametersMods(m_nanoSuit.m_nanoSuitParams.GetModePropertiesMod(GetType()));

		const SNanoSuitEnergyParams& modEnergyParams = m_nanoSuit.m_nanoSuitParams.GetModeEnergyMod(GetType());
		for (int i = 0; i < eNEB_NumEnergyBars; ++ i)
		{
			m_nanoSuit.m_suitGameParams.GetSpecificEnergy((ENanoSuitEnergyBar) i).PatchModeModifiers(modEnergyParams);
		}

		RecordAIComment(m_nanoSuit.GetOwner().GetEntityId(), "Suit Change: Default");
	}
	else
	{
		CCCPOINT(Nanosuit_DefaultMode_Off);

		m_nanoSuit.m_suitGameParams.GetEnergy().RestoreToDefaultModifiers();
		m_nanoSuit.m_suitGameParams.RestoreDefaultParameters();
	}
}

//-----------------------------------------------------------------
void CNanoModeDefault::Update(float frameTime)
{

}

//-------------------------------------
void CNanoModeDefault::ProcessEvent(const SNanoSuitEvent& event)
{
	switch(event.event)
	{
		case eNanoSuitEvent_MELEE:
			{
				if( event.sParam )
				{
					m_nanoSuit.ProcessSuitActionByName(event.sParam);
				}
				else
				{
					m_nanoSuit.ProcessSuitActionByName(event.bParam ? "Melee_Boosted" : "Melee");
				}
			}
			break;

		case eNanoSuitEvent_KICK:
			{
				m_nanoSuit.ProcessSuitActionByName( event.bParam ? "Kick_Boosted" : "Melee");
			}
			break;

		case eNanoSuitEvent_PERK_STAMP:
			{
				m_nanoSuit.ProcessSuitActionByName("Perk_Stamp");
			}
			break;

		default:
			break;
	}
}

//------------------------------------------
ENanoSuitDisableState CNanoModeDefault::GetDesiredDisableState() const
{
	return eNanoSuitDisableState_Default;
}

//-------------------------------------
ENanoSuitMode CNanoModeDefault::GetType() const
{
	return eNanoSuitMode_Default;
}

//--------------------------------------
void CNanoModeDefault::GetMemoryUsage(ICrySizer* s) const
{
	s->Add(*this);
}