#ifdef _DEVIRTUALIZE_
	#include <Game03_devirt_defines.h>
#endif

#include "../FrontEnd/MenuDataTutorial.cpp"
#include "../FrontEnd/MinigameFramework/MinigameFramework.cpp"
#include "../FrontEnd/MinigameFramework/MinigameFrameworkTypes.cpp"
#include "../FrontEnd/MinigameFramework/MinigameLoaderPopup.cpp"
#include "../FrontEnd/MinigameFramework/MinigameManager.cpp"
#include "../FrontEnd/ErrorHandling.cpp"
#include "../FrontEnd/Multiplayer/ChallengesBarPopulator.cpp"
#include "../FrontEnd/WaveDDRMinigame/WaveDDRMinigame.cpp"
#include "../FrontEnd/WaveDDRMinigame/WaveDDRMinigameTypes.cpp"
#include "../GameConstantCVars.cpp"
#include "../GameJobSystem.cpp"
#include "../GameRulesModules/GameRulesMPWaveSpawning.cpp"
#include "../GameRulesModules/GameRulesObjectiveVictoryConditionsIndividualScore.cpp"
#include "../GameTypeInfo.cpp"
#include "../HUD/FakeTagNameManager.cpp"
#include "../GamePhysicsSettings.cpp"
#include "../HUD/HUDSubAssetManager.cpp"
#include "../HUD/HUD_Tutorial.cpp"
#include "../HUD/Objects/CinematicScanningAnimation.cpp"
#include "../HUD/Objects/CinematicScanningObject.cpp"
#include "../HUD/Objects/HUD_AmmoLog.cpp"
#include "../HUD/Objects/HUD_BigWarningMessage.cpp"
#include "../HUD/Objects/HUD_ButtonMash.cpp"
#include "../HUD/Objects/HUD_CinematicScanning.cpp"
#include "../HUD/Objects/HUD_NetworkDebug.cpp"

#ifdef _DEVIRTUALIZE_
	#include <Game03_wrapper_includes.h>
#endif
