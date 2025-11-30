#ifdef _DEVIRTUALIZE_
	#include <Game03_devirt_defines.h>
#endif

#include "../HUD/Objects/HUD_PerkDisplay.cpp"
#include "../HUD/Objects/HUD_SpectatorCamKilledBy.cpp"
#include "../HUD/Objects/HUD_ThreatAwareness.cpp"
#include "../HUD/Objects/HUD_VehiclePingerMP.cpp"
#include "../HUD/Objects/HUD_Video3D.cpp"
#include "../HUD/Objects/HUD_VoteKick.cpp"
#include "../HUD/Utility/TypeWriter.cpp"
#include "../ICameraMode.cpp"
#include "../IntersectionAssistanceUnit.cpp"
#include "../LagOMeter.cpp"
#include "../MastermindHusk/MastermindHuskEntity.cpp"
#include "../MastermindHusk/Support/MastermindHuskBehavior.cpp"
#include "../MastermindHusk/Support/MastermindHuskBehaviorParams.cpp"
#include "../MastermindHusk/Support/ScriptBind_MastermindHusk.cpp"
#include "../MPPath.cpp"
#include "../LoadoutProPerk.cpp"
#include "../NanosuitUpgrade.cpp"
#include "../Network/Lobby/TeamBalancing.cpp"
#include "../Network/OnlineProfile/OnlineProfileManager.cpp"
#include "../Network/LoginManager/LoginManager.cpp"
#include "../PickAndThrowUtilities.cpp"
#include "../PlayerAI.cpp"
#include "../PlayerControl/PlayerEnslavement.cpp"
#include "../PlayerPlugin_InteractiveEntityMonitor.cpp"
#include "../PlayerStateAIMovement.cpp"

#ifdef _DEVIRTUALIZE_
	#include <Game03_wrapper_includes.h>
#endif
