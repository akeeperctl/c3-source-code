#ifdef _DEVIRTUALIZE_
	#include <Game03_devirt_defines.h>
#endif

#include "../AnimActionAIAiming.cpp"
#include "../AnimActionAICoverAction.cpp"
#include "../AI/RadioChatter/RadioChatterFlowNode.cpp"
#include "../AI/RadioChatter/RadioChatterModule.cpp"
#include "../AnimActionAIDetail.cpp"
#include "../AnimActionAILooking.cpp"
#include "../AnimActionAILookPose.cpp"
#include "../AnimActionAIStance.cpp"
#include "../AI/BehaviorTree/BehaviorTreeNodes_Game.cpp"
#include "../AnimActionBlendFromRagdoll.cpp"
#include "../AntiCheat/MedeaUtils.cpp"
#include "../AntiCheat/ServerPlayerTracker.cpp"
#include "../BlindSpotPerk.cpp"
#include "../BodyDefinitions.cpp"
#include "../CinematicWeapon.cpp"
#include "../CornerSmoother.cpp"
#include "../DataPatchDownloader.cpp"
#include "../AI/AloneDetectorModule.cpp"
#include "../DebugUtility/DataCollectors/GameLobbyDataCollector.cpp"
#include "../DebugUtility/DataCollectors/NetworkDataCollector.cpp"
#include "../DebugUtility/DebugDataCollectionHub.cpp"
#include "../DebugUtility/GameConnectionTracker.cpp"
#include "../DoubleMagazine.cpp"
#include "../Effects/GameEffects/LightningGameEffect.cpp"
#include "../Effects/GameEffects/ParameterGameEffect.cpp"

#ifdef _DEVIRTUALIZE_
	#include <Game03_wrapper_includes.h>
#endif
