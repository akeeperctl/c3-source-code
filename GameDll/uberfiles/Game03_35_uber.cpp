#ifdef _DEVIRTUALIZE_
	#include <Game03_devirt_defines.h>
#endif

#include "../AI/VisibleObjectsHelper.cpp"
#include "../CheckpointGame.cpp"
#include "../Boids/BirdsFlock.cpp"
#include "../Boids/BoidBird.cpp"
#include "../Boids/BoidCollision.cpp"
#include "../Boids/BoidFish.cpp"
#include "../Boids/BoidObject.cpp"
#include "../Boids/BoidsProxy.cpp"
#include "../Boids/BugsFlock.cpp"
#include "../Boids/ChickenBoids.cpp"
#include "../Boids/FishFlock.cpp"
#include "../Boids/Flock.cpp"
#include "../Boids/FrogBoids.cpp"
#include "../Boids/ScriptBind_Boids.cpp"
#include "../GameMechanismManager/GameMechanismBase.cpp"
#include "../GameMechanismManager/GameMechanismManager.cpp"
#include "../Stereo3D/StereoFramework.cpp"
#include "../Stereo3D/StereoZoom.cpp"
#include "../VTOLVehicleManager/VTOLVehicleManager.cpp"
#include "../EntityUtility/EntityEffects.cpp"
#include "../EntityUtility/EntityEffectsCloak.cpp"
#include "../EntityUtility/EntityEffectsHeat.cpp"
#include "../EntityUtility/EntityScriptCalls.cpp"
#include "../AntiCheatManager.cpp"
#include "../Network/Lobby/CryLobbySessionHandler.cpp"

#ifdef _DEVIRTUALIZE_
	#include <Game03_wrapper_includes.h>
#endif
