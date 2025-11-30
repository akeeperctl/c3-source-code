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


#pragma once

#if !defined(MastermindInstanceMindGame_h)
#define MastermindInstanceMindGame_h


#include "MastermindInstanceShared.h"

#include "../../../PlayerControl/PlayerEnslavement.h"

#include "Effects/MastermindInstanceSimpleEffect.h"
#include "Effects/MastermindInstanceHandToEntityLinkedEffect.h"

#include "../../../Effects/GameEffects/PlayerMindGameBeamEffect.h"


// Forward declarations:
struct IEntity;


namespace Mastermind
{

// Forward declarations:
class MastermindModuleInstance;
class ModuleInstanceHandsInfo;


// The Mind-game controller.
class ModuleInstanceMindGame
{
public:

	ModuleInstanceMindGame();

	// Life-cycle:
	void                                Setup(MastermindModuleInstance* ownerInstance);
	void                                Destroy();
	void                                Update(const float frameTime);

	// Control:
	void                                StartMindGame();
	void                                EndMindGame();
	void                                ButtonMashingPrepare();
	void                                ButtonMashingBegin();
	void                                ButtonMashingProgress(const float fightProgress);
	void                                ButtonMashingEnd(const bool playerWonFlag);

	// Events:
	void                                EnablePlayerHandsDischargeBeamEffect(const bool enableFlag);
	void                                EnablePlayerHandsSappingEnergyEffect(const bool enableFlag);
	void                                EnablePlayerTractorBeamEffect(const bool enableFlag);


private:

	// A pointer to the owner Mastermind module instance (NULL if not initialized).
	MastermindModuleInstance*           m_OwnerInstance;

	// Helper class for handling the synchronization of animation and movement 
	// on the player during the button mashing sequence.
	CPlayerEnslavementForButtonMashing  m_PlayerEnslavement;

	// Helper class for controlling the animation parameters on the 
	// slaved player character during the fight.
	CPlayerFightProgressionForButtonMashing m_PlayerFightProgression;

	// If true then the player is in the actual button-mashing sequence.
	bool                                m_ButtonMashingFlag;

	// A beaming effect that is rendered between the player's hands and the
	// System-X during the Mind-game (currently used to render the sapping of
	// energy by the player).
	CPlayerMindGameBeamEffect           m_PlayerHandsSappingBeamEffect;

	// A beaming effect that is rendered between the player's hands and the
	// System-X during the Mind-game (currently used to render the energy discharge).
	CPlayerMindGameBeamEffect           m_PlayerHandsDischargeBeamEffect;

	// A beaming effect that is rendered between the player's waist and the
	// System-X during the Mind-game (currently used to render the tractor beam).
	CPlayerMindGameBeamEffect           m_PlayerTractorBeamEffect;


private:

	// Effects:
	void                                InitBeamEffects();
	void                                ProgressEffects();
	void                                StopBeamEffects();
	void                                PurgeEffects();

	// Animations:
	void                                ProgressEnslavedFightAnimation(const float frameTime);
};


}; // namespace Mastermind


#endif // !defined(MastermindInstanceMindGame_h)