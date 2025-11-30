#ifdef _DEVIRTUALIZE_
	#include <Game03_devirt_defines.h>
#endif

#include "../HUD/Containers/HUDMessageQueue.cpp"
#include "../HUD/Containers/MessageDisplayManager.cpp"
#include "../Network/GameNetworkUtils.cpp"
#include "../Network/Lobby/CryGameSpyVoiceCodec.cpp"
#include "../Network/Lobby/GameAchievements.cpp"
#include "../Network/Lobby/GameBrowser.cpp"
#include "../Network/Lobby/GameLobby.cpp"
#include "../Network/Lobby/GameLobbyData.cpp"
#include "../Network/Lobby/GameServerLists.cpp"
#include "../Network/Lobby/SessionNames.cpp"
#include "../Network/Lobby/SessionSearchSimulator.cpp"
#include "../Network/Squad/SquadManager.cpp"
#include "../DownloadMgr.cpp"
#include "../CircularStatsStorage.cpp"
#include "../StatHelpers.cpp"
#include "../StatsRecordingMgr.cpp"
#include "../TelemetryCollector.cpp"
#include "../XMLStatsSerializer.cpp"
#include "../RecordingBuffer.cpp"
#include "../RecordingSystem.cpp"
#include "../RecordingSystemPackets.cpp"
#include "../ReplayActor.cpp"
#include "../ReplayHologram.cpp"
#include "../ReplayObject.cpp"
#include "../ReplayPinger.cpp"

#ifdef _DEVIRTUALIZE_
	#include <Game03_wrapper_includes.h>
#endif
