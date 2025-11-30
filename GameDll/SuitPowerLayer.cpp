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

#include "StdAfx.h"
#include "NanoSuit_v2.h"
#include "SuitPowerLayer.h"
#include "Player.h"
#include "ScreenEffects.h"
#include "GameCVars.h"
#include "Game.h"
#include "Audio/AudioSignalPlayer.h"
#include "GameCodeCoverage/GameCodeCoverageTracker.h"

#include "HUD/HUDEventDispatcher.h"

CSuitPowerLayer::CSuitPowerLayer()
	: m_sprintingActive(false)
	, m_fallSpeedSafe(0.0f)
	, m_pNanoSuit(NULL)
{
}

//-----------------------------------------------------------------
void CSuitPowerLayer::InitWithSuit( CNanoSuit* pNanoSuit )
{
	CRY_ASSERT(m_pNanoSuit == NULL);

	m_pNanoSuit = pNanoSuit;
}

//-----------------------------------------------------------------
void CSuitPowerLayer::Update(float frameTime, const SPlayerStats& playerStats)
{
	CRY_ASSERT_MESSAGE(m_pNanoSuit, "Nanosuit not initialized!");

	if (!m_pNanoSuit->GetGameParams().IsStateDisabled())
	{
		const SPlayerStats* pStats = static_cast<const SPlayerStats*>(m_pNanoSuit->GetOwner().GetActorStats());

		if (m_pNanoSuit->GetGameParams().GetMode() == eNanoSuitMode_Default)
		{
			if(m_pNanoSuit->GetOwner().IsSprinting() && !m_sprintingActive)
			{
				ActivateSprinting(true);
			}
			else if(!m_pNanoSuit->GetOwner().IsSprinting() && m_sprintingActive)
			{
				ActivateSprinting(false);
			}
		}
		else if (m_sprintingActive)
		{
			ActivateSprinting(false);
		}
	}
}

//-------------------------------------
void CSuitPowerLayer::ProcessEvent(const SNanoSuitEvent& event)
{
	CRY_ASSERT_MESSAGE(m_pNanoSuit, "Nanosuit not initialized!");

	switch(event.event)
	{
		case eNanoSuitEvent_POWERJUMP:
			{
				if(event.bParam)
				{
					const char* powerAction = (event.nParam < CBasePerk::eTierSPMaximum) ? "PowerJumpPerk" : "PowerJumpPerkMaximum";
					m_pNanoSuit->ProcessSuitActionByName(powerAction);
				}
				else
				{
					m_pNanoSuit->ProcessSuitActionByName("PowerJump");
				}
				
				if(m_pNanoSuit->GetOwner().IsClient())
				{
					SHUDEvent suitEvent(eHUDEvent_OnSuitPowerSpecial);
					suitEvent.AddData(1.f);
					CHUDEventDispatcher::CallEvent(suitEvent);
				}
			}
			break;

		case eNanoSuitEvent_KVOLT_CHARGE:
			{
				ActivateSprinting(false);
			}
			break;

		case eNanoSuitEvent_KNOCKDOWN:
			{
				m_pNanoSuit->ProcessSuitActionByName("KnockDown");
			}
			break;
			
		default:
			break;
	}
}

//-------------------------------------
void CSuitPowerLayer::ActivateSprinting(bool activate)
{
	CPlayer& suitOwner = m_pNanoSuit->GetOwner();

	m_pNanoSuit->ActivateSuitStateByName("PowerSprint", activate);

	m_sprintingActive = activate;

	
	if (suitOwner.IsClient())
	{
		g_pGame->GetScreenEffects()->ProcessSprintingFX(activate, false);
	}
}

//-------------------------------------
void CSuitPowerLayer::Reset()
{
	m_fallSpeedSafe = g_pGameCVars->pl_health.fallDamage_SpeedSafe;
}

void CSuitPowerLayer::OnSuitDisabled()
{
	if (m_sprintingActive)
	{
		ActivateSprinting(false);
	}
}