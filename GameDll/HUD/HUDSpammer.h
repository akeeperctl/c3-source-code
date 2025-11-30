#ifndef __HUDSPAMMER_H__
#define __HUDSPAMMER_H__

#include "HUD/HUDDefines.h"

#if ENABLE_HUD_EXTRA_DEBUG

//////////////////////////////////////////////////////////////////////////

#include "PerkManager.h"

//////////////////////////////////////////////////////////////////////////

// Forward declarations
class CHUD_Radar;
class CHUD_ObjectiveDisplay;
class CHUD_WeaponInfo;

//////////////////////////////////////////////////////////////////////////

class CHUDSpammer : public IGameFrameworkListener
{
private :

	typedef std::vector<EntityId> TFakeEntities;

private :

	CHUDSpammer();
	~CHUDSpammer();

	// IGameFrameworkListener
	virtual void OnPostUpdate(float fDeltaTime);
	virtual void OnSaveGame(ISaveGame* pSaveGame){}
	virtual void OnLoadGame(ILoadGame* pLoadGame){}
	virtual void OnLevelEnd(const char* nextLevel){}
	virtual void OnActionEvent(const SActionEvent& event){}
	// IGameFrameworkListener

public :

	static void Start();
	static void Stop();
	static void SpawnDummyPlayers();

	static void CmdThrottleHUD(IConsoleCmdArgs *pArgs);
	static void CmdFakeRadarData( IConsoleCmdArgs *pArgs );
	static void CmdFakeObjectives( IConsoleCmdArgs *pArgs );
	static void CmdFakeLowEnergy( IConsoleCmdArgs *pArgs );
	static void CmdFakeWeaponInfo( IConsoleCmdArgs *pArgs );
	static void CmdFakeTransmission( IConsoleCmdArgs *pArgs );
	static void CMDTriggerXP( IConsoleCmdArgs *pArgs );
	static void CMDTriggerPerks( IConsoleCmdArgs *pArgs );
	static void CMDTriggerGameStateNotify( IConsoleCmdArgs *pArgs );
	static void DebugNewPerkMessage(const EPerks inPerk);

private:

	void UpdateMPSPecific(const float fDeltaTime);
	void UpdateSPSPecific(const float fDeltaTime);
	void UpdateShared(const float fDeltaTime);

	void UpdateFakeRadarData(const float fDeltaTime);
	static void UpdateFakeObjectives(const float fDeltaTime);	
	static void UpdateFakeLowEnergy(const float fDeltaTime);	
	static void UpdateFakeWeaponInfo(const float fDeltaTime);
	static void UpdateFakeTransmission(const float fDeltaTime);
	void UpdateFakeCrosshairInfo(const float fDeltaTime);

private: // data

	static CHUDSpammer* s_pInst;

	static CHUD_Radar* m_pRadarInstance;
	static TFakeEntities m_fakeEntities;
	static CHUD_ObjectiveDisplay* m_pObjectiveDisplayInstance;
	static CHUD_WeaponInfo* m_pWeaponInfoInstance;

	float m_timeCumulator_messages;
	float m_timeCumulator_crosshair;
};

//////////////////////////////////////////////////////////////////////////

#endif // ENABLE_HUD_EXTRA_DEBUG

#endif

