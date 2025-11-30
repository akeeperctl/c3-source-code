#ifdef _DEVIRTUALIZE_
	#include <Game03_devirt_defines.h>
#endif

#include "../Effects/GameEffects/KillCamGameEffect.cpp"
#include "../Effects/GameEffects/MaximumSuitGameEffect.cpp"
#include "../Effects/GameEffects/NanoGlassGameEffect.cpp"
#include "../Effects/GameEffects/PlayerHealthEffect.cpp"
#include "../Effects/HUDEventListeners/LetterBoxHudEventListener.cpp"
#include "../Effects/Tools/CVarActivationSystem.cpp"
#include "../Effects/Tools/PostEffectActivationSystem.cpp"
#include "../GameCodeCoverage/GameCodeCoverageGUI.cpp"
#include "../GameCodeCoverage/GameCodeCoverageManager.cpp"
#include "../GameCodeCoverage/GameCodeCoverageTracker.cpp"
#include "../GameCodeCoverage/IGameCodeCoverageListener.cpp"
#include "../Audio/Announcer.cpp"
#include "../Audio/AreaAnnouncer.cpp"
#include "../Audio/MiscAnnouncer.cpp"
#include "../HUD/HUDControllerInputIcons.cpp"
#include "../HUD/HUDOnScreenMessageDef.cpp"
#include "../Graphics/2DRenderUtils.cpp"
#include "../HUD/ColourFromXML.cpp"
#include "../HUD/HUDAsset_CGF.cpp"
#include "../HUD/HUDAsset_SubFlashAsset.cpp"
#include "../HUD/HUDDefines.cpp"
#include "../HUD/HUDEventWrapper.cpp"
#include "../HUD/HUDObjectManager.cpp"
#include "../HUD/HUDStateManager.cpp"
#include "../HUD/HUDTester.cpp"

#ifdef _DEVIRTUALIZE_
	#include <Game03_wrapper_includes.h>
#endif
