// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance - Mind-Game.
// ====
// ==== Central place for handing the Mind-game sequence with 
// ==== the button-mashing.
// ====
//


#include "StdAfx.h"

#include "MastermindInstanceMindGame.h"

#include "../MastermindConfig.h"

#include "MastermindInstance.h"
#include "MastermindInstanceSupport.h"


namespace Mastermind
{	


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstanceMindGame -- ModuleInstanceMindGame -- ModuleInstanceMindGame --
//
// ============================================================================
// ============================================================================
// ============================================================================


ModuleInstanceMindGame::ModuleInstanceMindGame() :
	m_OwnerInstance(NULL)
	, m_PlayerEnslavement()
	, m_PlayerFightProgression()
	, m_ButtonMashingFlag(false)
	, m_PlayerHandsSappingBeamEffect()
	, m_PlayerHandsDischargeBeamEffect()
	, m_PlayerTractorBeamEffect()
{
}


// ============================================================================
//	Setup the weak-spot controller.
//
//	In:		The owner module instance (NULL is invalid!)
//
void ModuleInstanceMindGame::Setup(MastermindModuleInstance* ownerInstance)
{
	assert(ownerInstance != NULL);

	m_OwnerInstance = ownerInstance;

	const MastermindModuleInstanceConfig& config = ownerInstance->GetConfig();

	m_PlayerEnslavement.PreLoadADB(g_MastermindPlayerEnslaveADB);

	InitBeamEffects();
}


// ============================================================================
//	Destroy the controller (release all resources).
//
void ModuleInstanceMindGame::Destroy()
{
	PurgeEffects();
}


// ============================================================================
//	Update the controller.
//
//	In:		The amount of time that has passed since the last update (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceMindGame::Update(const float frameTime)
{
	ProgressEffects();	
	if (m_ButtonMashingFlag)
	{
		ProgressEnslavedFightAnimation(frameTime);	
	}
}


void ModuleInstanceMindGame::StartMindGame()
{
	m_PlayerFightProgression.ResetFightProgress();

	assert(m_OwnerInstance != NULL);
	IActionController* actionController = m_OwnerInstance->GetActionController();
	IF_LIKELY (actionController != NULL)
	{		
		actionController->SetParam(g_MastermindAnimationParamFightProgress, m_PlayerFightProgression.GetCurrentFightProgress());
		actionController->SetParam(g_MastermindAnimationParamFightProgressInv, m_PlayerFightProgression.GetCurrentFightProgressInv());
	}

	m_ButtonMashingFlag = false;
}


void ModuleInstanceMindGame::ButtonMashingPrepare()
{
	m_PlayerEnslavement.EnslavePlayer(m_OwnerInstance->GetActionController(), true);
}


void ModuleInstanceMindGame::ButtonMashingBegin()
{
	m_ButtonMashingFlag = true;
}


void ModuleInstanceMindGame::ButtonMashingProgress(const float fightProgress)
{
	m_PlayerFightProgression.SetFightProgress(fightProgress);
}


void ModuleInstanceMindGame::ButtonMashingEnd(const bool playerWonFlag)
{
	m_ButtonMashingFlag = false;

	assert(m_OwnerInstance != NULL);
	if (playerWonFlag)
	{
		m_OwnerInstance->SendSignalForced("OnMindGamePlayerSucceeded");
	}
	else
	{
		m_OwnerInstance->SendSignalForced("OnMindGamePlayerFailed");
	}
}


void ModuleInstanceMindGame::EndMindGame()
{
	// Safety code.
	StopBeamEffects();
	m_PlayerEnslavement.EnslavePlayer(m_OwnerInstance->GetActionController(), false);
}


// ===========================================================================
//	Enable/disable the energy link between the hands of the player and the Mastermind.
//
//	In:		True to enable; false to disable.
//
void ModuleInstanceMindGame::EnablePlayerHandsDischargeBeamEffect(const bool enableFlag)
{
	if (enableFlag)
	{
		assert(m_OwnerInstance != NULL);
		const EntityId entityID = m_OwnerInstance->GetEntityID();
		m_PlayerHandsDischargeBeamEffect.Enable(entityID, CPlayerMindGameBeamEffect::ConnectionPositionOnPlayer_Hands);
	}
	else
	{
		m_PlayerHandsDischargeBeamEffect.Disable();
	}
}


// ===========================================================================
//	Enable/disable the rendering of the energy link that shows the player 
//	sapping energy from the Mastermind.
//
//	In:		True to enable; false to disable.
//
void ModuleInstanceMindGame::EnablePlayerHandsSappingEnergyEffect(const bool enableFlag)
{	
	if (enableFlag)
	{
		assert(m_OwnerInstance != NULL);
		const EntityId entityID = m_OwnerInstance->GetEntityID();
		m_PlayerHandsSappingBeamEffect.Enable(entityID, CPlayerMindGameBeamEffect::ConnectionPositionOnPlayer_Hands);
	}
	else
	{
		m_PlayerHandsSappingBeamEffect.Disable();
	}
}


// ===========================================================================
//	Enable/disable the rendering of the tractor-beam between the player and 
//	the Mastermind.
//
//	In:		True to enable; false to disable.
//
void ModuleInstanceMindGame::EnablePlayerTractorBeamEffect(const bool enableFlag)
{
	if (enableFlag)
	{
		assert(m_OwnerInstance != NULL);
		const EntityId entityID = m_OwnerInstance->GetEntityID();
		m_PlayerTractorBeamEffect.Enable(entityID, CPlayerMindGameBeamEffect::ConnectionPositionOnPlayer_WaistArea);
	}
	else
	{
		m_PlayerTractorBeamEffect.Disable();
	}
}


void ModuleInstanceMindGame::InitBeamEffects()
{
	assert(m_OwnerInstance != NULL);
	IScriptTable* pScriptTable = m_OwnerInstance->GetEntity()->GetScriptTable();
	IF_LIKELY (pScriptTable != NULL)
	{
		SmartScriptTable ssMindGamePlayerBeamTable;

		if (pScriptTable->GetValue("MindGamePlayerHandsSappingBeam", ssMindGamePlayerBeamTable))
		{
			m_PlayerHandsSappingBeamEffect.SetupFromLuaTable(ssMindGamePlayerBeamTable);
		}
		else
		{
			CryLog("MindGamePlayerHandsSappingBeam table is missing from AlienBoss!");
		}

		if (pScriptTable->GetValue("MindGamePlayerHandsDischargeBeam", ssMindGamePlayerBeamTable))
		{
			m_PlayerHandsDischargeBeamEffect.SetupFromLuaTable(ssMindGamePlayerBeamTable);
		}
		else
		{
			CryLog("MindGamePlayerHandsDischargeBeam table is missing from AlienBoss!");
		}

		if (pScriptTable->GetValue("MindGamePlayerTractorBeam", ssMindGamePlayerBeamTable))
		{
			m_PlayerTractorBeamEffect.SetupFromLuaTable(ssMindGamePlayerBeamTable);
		}
		else
		{
			CryLog("MindGamePlayerTractorBeam table is missing from AlienBoss!");
		}
	}
}


// ============================================================================
//	Progress the mind-game combat/effects.
//
void ModuleInstanceMindGame::ProgressEffects()
{
	m_PlayerHandsSappingBeamEffect.Update();
	m_PlayerHandsDischargeBeamEffect.Update();
	m_PlayerTractorBeamEffect.Update();
}


void ModuleInstanceMindGame::StopBeamEffects()
{
	m_PlayerHandsSappingBeamEffect.Disable();
	m_PlayerHandsDischargeBeamEffect.Disable();
	m_PlayerTractorBeamEffect.Disable();
}


void ModuleInstanceMindGame::PurgeEffects()
{
	m_PlayerHandsSappingBeamEffect.Purge();
	m_PlayerHandsDischargeBeamEffect.Purge();
	m_PlayerTractorBeamEffect.Purge();
}


void ModuleInstanceMindGame::ProgressEnslavedFightAnimation(const float frameTime)
{
	float currentFightProgress;
	float currentFightProgressInv;
	m_PlayerFightProgression.UpdateAnimationParams(frameTime, &currentFightProgress, &currentFightProgressInv);

	assert(m_OwnerInstance != NULL);
	IActionController* actionController = m_OwnerInstance->GetActionController();
	IF_LIKELY (actionController != NULL)
	{
		actionController->SetParam(g_MastermindAnimationParamFightProgress, currentFightProgress);
		actionController->SetParam(g_MastermindAnimationParamFightProgressInv, currentFightProgressInv);
	}
}


} // namespace Mastermind
