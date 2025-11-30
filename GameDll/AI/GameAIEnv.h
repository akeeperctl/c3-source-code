#pragma once

#ifndef GameAIEnv_h
#define GameAIEnv_h


// Forward declarations:
namespace HazardSystem
{
	class HazardModule;
};

namespace Mastermind
{
	class MastermindModule;
}


struct GameAIEnv
{
	GameAIEnv();

	class CAIPressureModule* pressureModule;
	class CAIAggressionModule* aggressionModule;
	class CAIBattleFrontModule* battleFrontModule;
	class SearchModule* searchModule;
	class SoftPingModule* softPingModule;
	class PingerModule* pingerModule;
	class PlasmaModule* plasmaModule;
	class StalkerJumpModule* stalkerJumpModule;
	class RangeModule* rangeModule;
	class AloneDetectorModule* aloneDetectorModule;
	class StalkerModule* stalkerModule;
	class HeavyModule* heavyModule;
	class DroneScanModule* droneScanModule;
	class DroneModule* droneModule;
	class ScorcherFriendlyFireWarningModule* scorcherFriendlyFireWarningModule;
	class HazardSystem::HazardModule* hazardModule;
	class Mastermind::MastermindModule* mastermindModule;
	class RadioChatterModule* radioChatterModule;
};

extern GameAIEnv gGameAIEnv;

#endif // GameAIEnv_h
