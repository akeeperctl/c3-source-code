#ifdef _DEVIRTUALIZE_
	#include <Game03_devirt_defines.h>
#endif

#include "../GameRulesModules/GameRulesHoldObjectiveBase.cpp"
#include "../GameRulesModules/GameRulesKingOfTheHillObjective.cpp"
#include "../GameRulesModules/GameRulesObjective_CTF.cpp"
#include "../GameRulesModules/GameRulesObjective_Extraction.cpp"
#include "../GameRulesModules/GameRulesSimpleEntityBasedObjective.cpp"
#include "../Testing/AutoTester.cpp"
#include "../CodeCheckpointDebugMgr.cpp"
#include "../Testing/FeatureTester.cpp"
#include "../Testing/FeatureTestMgr.cpp"
#include "../AutoEnum.cpp"
#include "../Utility/CryHash.cpp"
#include "../Utility/CryWatch.cpp"
#include "../Utility/DesignerWarning.cpp"
#include "../Utility/SingleAllocTextBlock.cpp"
#include "../SShootHelper.cpp"
#include "../Utility/StringUtils.cpp"
#include "../Effects/GameEffectsSystem.cpp"
#include "../Effects/GameEffects/CloakAwarenessGameEffect.cpp"
#include "../Effects/GameEffects/CloakInterferenceGameEffect.cpp"
#include "../Effects/GameEffects/DeflectionGameEffect.cpp"
#include "../Effects/GameEffects/ExplosionGameEffect.cpp"
#include "../Effects/GameEffects/GameEffect.cpp"
#include "../Effects/GameEffects/HitRecoilGameEffect.cpp"
#include "../Effects/GameEffects/HologramGameEffect.cpp"
#include "../Effects/GameEffects/HudInterferenceGameEffect.cpp"

#ifdef _DEVIRTUALIZE_
	#include <Game03_wrapper_includes.h>
#endif
