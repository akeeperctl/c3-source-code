#ifdef _DEVIRTUALIZE_
	#include <Game03_devirt_defines.h>
#endif

#include "../Vehicle/VehicleMovementDummy.cpp"
#include "../VehicleMovementHelicopterCrysis2.cpp"
#include "../VehicleMovementStdBoat.cpp"
#include "../VehicleMovementTank.cpp"
#include "../VehicleDamageBehaviorBurn.cpp"
#include "../VehicleDamageBehaviorCameraShake.cpp"
#include "../VehicleDamageBehaviorExplosion.cpp"
#include "../VehicleDamageBehaviorTire.cpp"
#include "../VehicleActionAutomaticDoor.cpp"
#include "../VehicleActionDeployRope.cpp"
#include "../VehicleActionEntityAttachment.cpp"
#include "../VehicleActionLandingGears.cpp"
#include "../FlowItemAnimation.cpp"
#include "../Item.cpp"
#include "../ItemAccessory.cpp"
#include "../ItemClientServer.cpp"
#include "../ItemEffect.cpp"
#include "../ItemEvents.cpp"
#include "../ItemPackages.cpp"
#include "../ItemParams.cpp"
#include "../ItemResource.cpp"
#include "../ItemResourceCache.cpp"
#include "../ItemScheduler.cpp"
#include "../ItemView.cpp"
#include "../ScopeReticule.cpp"

#ifdef _DEVIRTUALIZE_
	#include <Game03_wrapper_includes.h>
#endif
