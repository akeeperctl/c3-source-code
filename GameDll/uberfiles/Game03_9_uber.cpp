#ifdef _DEVIRTUALIZE_
	#include <Game03_devirt_defines.h>
#endif

#include "../HUD/Objects/HUD_C4Indicator.cpp"
#include "../HUD/Objects/HUD_HackingInfo.cpp"
#include "../HUD/Objects/HUD_VehiclesC3.cpp"
#include "../HUD/Objects/HUD_VTOL.cpp"
#include "../HUD/TacticalOverrideEntity.cpp"
#include "../ItemAnimation.cpp"
#include "../HUD/Objects/HUD_Trajectory.cpp"
#include "../MovementAction.cpp"
#include "../HUD/Objects/HUD_WeaponOverlay.cpp"
#include "../HUD/Objects/HUDObject.cpp"
#include "../HUD/Objects/HUDObjectLibrary.cpp"
#include "../MPPathFollowingManager.cpp"
#include "../Network/FriendManager/GameFriendsMgr.cpp"
#include "../Network/RecentPlayers/RecentPlayersMgr.cpp"
#include "../Network/NYFeed/NYFeedMgr.cpp"
#include "../Network/Lobby/PlaylistActivityTracker.cpp"
#include "../Nodes/AIAssignmentNodes.cpp"
#include "../Nodes/HackingNodes.cpp"
#include "../PerkManager.cpp"
#include "../PlasmaThrower.cpp"
#include "../PlayerEntityInteraction.cpp"
#include "../PlayerPositionChecker.cpp"
#include "../PlayerStateLinked.cpp"
#include "../PlayerStateEntry.cpp"
#include "../PlayerStatePinned.cpp"

#ifdef _DEVIRTUALIZE_
	#include <Game03_wrapper_includes.h>
#endif
