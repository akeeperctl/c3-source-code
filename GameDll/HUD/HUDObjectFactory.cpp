#include "StdAfx.h"
#include "HUDObjectFactory.h"

#include "HUD/HUDCVars.h"

#include "HUD/Objects/HUD_AllinOne2DController.h"
#include "HUD_Radar.h"
#include "HUD_Interactive.h"
#include "HUD_EnergyAndSuitMode.h"
#include "HUD_LookAtUpdater.h"
#include "HUD_Ammo.h"
#include "HUD_Crosshair.h"
#include "HUD_InterestPoints.h"
#include "HUD_ReviveCycle.h"
#include "HUD_MatchEndTop3.h"
#include "HUD_CTFScoreElement.h"
#include "HUD_AONScoreElement.h"
#include "HUD_IAScoreElement.h"
#include "HUD_TIAScoreElement.h"
#include "HUD_ASScoreElement.h"
#include "HUD_PSLScoreElement.h"
#include "HUD_PredatorScoreElement.h"
#include "HUD_Visor.h"
#include "HUD_Debug.h"
#include "HUD_AIUpdater.h"
#include "HUD_Vehicles.h"
#include "HUD/Objects/HUD_VehiclesC3.h"
#include "HUD/Objects/HUD_VehiclePingerMP.h"
#include "HUD_ScannedEnemiesUpdater.h"
#include "HUD_TacticalInfo.h"
#include "HUD_ObjectiveDisplay.h"
#include "HUD/Objects/HUD_LeavingBattle.h"
#include "HUD_WeaponSelect.h"
#include "HUD_Tutorial.h"
#include "HUD_Video.h"
#include "HUD/Objects/HUD_NanoGlass.h"
#include "HUD/Objects/HUD_WeaponInfo.h"
#include "HUD_SaveLoadDisplay.h"
#include "HUD/Objects/HUD_Tagnames.h"
#include "HUD/Objects/HUD_ScoreNotify.h"
#include "HUD_Detector.h"
#include "HUD/Objects/HUD_BattleLog.h"
#include "HUD/Objects/HUD_ChatLog.h"
#include "HUD/Objects/HUD_TextChat.h"
#include "HUD/Objects/HUD_VoteKick.h"
#include "HUD/Objects/HUD_CapturingObjective.h"
#include "HUD_Stance.h"
#include "HUD/HUD_SubtitlesDisplay.h"
#include "HUD/HUD_CustomTextDisplay.h"
#include "HUD/Objects/HUD_PreMatch.h"
#include "HUD/Objects/HUD_MPObjectives.h"
#include "HUD_BootSystem.h"
#include "HUD/Objects/HUD_KillCam.h"
#include "HUD/Objects/HUD_Minimap.h"
#include "HUD/Objects/HUD_PerkIcons.h"
#include "HUD/Objects/HUD_InfoSystems.h"
#include "HUD/Objects/HUD_SpectatorCam.h"
#include "HUD/Objects/HUD_SpectatorCamKilledBy.h"
#include "HUD/Objects/HUD_EXTScoreElement.h"
#include "HUD/Objects/HUD_CinematicMoment.h"
#include "HUD/Objects/HUD_SupportBonus.h"
#include "HUD/Objects/HUD_CinematicScanning.h"
#include "HUD/Objects/HUD_MouseWheel.h"
#include "HUD/Objects/HUD_PlayerDeathMessages.h"
#include "HUD/Objects/HUD_EnergyOverlay.h"
#include "HUD/Objects/HUD_BigMessage.h"
#include "HUD/Objects/HUD_BigWarningMessage.h"
#include "HUD/Objects/HUD_VictoryMessage.h"
#include "HUD/Objects/HUD_OnScreenRadar.h"
#include "HUD/Objects/HUD_ObjectiveLine.h"
#include "HUD/Objects/HUD_Style.h"
#include "HUD/Objects/HUD_InterestVideo.h"
#include "HUD/Objects/HUD_Hacking.h"
#include "HUD/Objects/HUD_HackingInfo.h"
#include "HUD/Objects/HUD_WeaponOverlay.h"
#include "HUD/Objects/HUD_PSL_CaptureBar.h"
#include "HUD/Objects/HUD_C4Indicator.h"
#include "HUD/Objects/HUD_VTOL.h"
#include "HUD/Objects/HUD_Trajectory.h"
#include "HUD/Objects/HUD_PerkDisplay.h"
#include "HUD/Objects/HUD_Video3D.h"
#include "HUD/Objects/HUD_AmmoLog.h"
#include "HUD/Objects/HUD_ThreatAwareness.h"
#include "HUD/Objects/HUD_NetworkDebug.h"
#include "HUD/Objects/HUD_ButtonMash.h"

#include "Network/GameNetworkDefines.h"


//////////////////////////////////////////////////////////////////////////


template <typename T, typename R> R *CreateHUDObject() { return new T(); };


//////////////////////////////////////////////////////////////////////////


CHUDObjectFactory::CHUDObjectFactory()
{
	RegisterHUDObject("HUD_AllInOne2D", &CreateHUDObject<CHUD_AllInOne2DController, CHUDObject>);
	RegisterHUDObject("HUD_Radar", &CreateHUDObject<CHUD_Radar, CHUDObject>);
	RegisterHUDObject("HUD_Interactive", &CreateHUDObject<CHUD_Interactive, CHUDObject>);
	RegisterHUDObject("HUD_EnergyAndSuitMode", &CreateHUDObject<CHUD_EnergyAndSuitMode, CHUDObject>);
	RegisterHUDObject("HUD_Ammo", &CreateHUDObject<CHUD_Ammo, CHUDObject>);
	RegisterHUDObject("HUD_Crosshair", &CreateHUDObject<CHUD_Crosshair, CHUDObject>);
	RegisterHUDObject("HUD_LookAtUpdater", &CreateHUDObject<CHUD_LookAtUpdater, CHUDObject>);
	RegisterHUDObject("HUD_tia", &CreateHUDObject<CHUD_TiaScoreElement, CHUDObject>);
	RegisterHUDObject("HUD_ctf", &CreateHUDObject<CHUD_CtfScoreElement, CHUDObject>);
#if SURVIVOR_ONE_ENABLED
	RegisterHUDObject("HUD_aon", &CreateHUDObject<CHUD_AONScoreElement, CHUDObject>);
#endif
	RegisterHUDObject("HUD_ia", &CreateHUDObject<CHUD_IAScoreElement, CHUDObject>);
	RegisterHUDObject("HUD_as", &CreateHUDObject<CHUD_AsScoreElement, CHUDObject>);
	RegisterHUDObject("HUD_ps", &CreateHUDObject<CHUD_PSLScoreElement, CHUDObject>);
	RegisterHUDObject("HUD_predatorScoreElement", &CreateHUDObject<CHUD_PredatorScoreElement, CHUDObject>);
	RegisterHUDObject("HUD_InterestPoints", &CreateHUDObject<CHUD_InterestPoints, CHUDObject>);
	RegisterHUDObject("HUD_Visor", &CreateHUDObject<CHUD_Visor, CHUDObject>);
	RegisterHUDObject("HUD_Debug", &CreateHUDObject<CHUD_Debug, CHUDObject>);
	RegisterHUDObject("HUD_ReviveCycle", &CreateHUDObject<CHUD_ReviveCycle, CHUDObject>);
	RegisterHUDObject("HUD_MatchEndTop3", &CreateHUDObject<CHUD_MatchEndTop3, CHUDObject>);
	RegisterHUDObject("HUD_AIUpdater", &CreateHUDObject<CHUD_AIUpdater, CHUDObject>);
	RegisterHUDObject("HUD_Vehicles", &CreateHUDObject<CHUD_Vehicles, CHUDObject>);
	RegisterHUDObject("HUD_VehiclesC3", &CreateHUDObject<CHUD_VehiclesC3, CHUDObject>);
	RegisterHUDObject("HUD_VehiclePingerMP", &CreateHUDObject<CHUD_VehiclePingerMP, CHUDObject>);
	RegisterHUDObject("HUD_ScannedEnemiesUpdater", &CreateHUDObject<CHUD_ScannedEnemiesUpdater, CHUDObject>);
	RegisterHUDObject("HUD_TacticalInfo", &CreateHUDObject<CHUD_TacticalInfo, CHUDObject>);
	RegisterHUDObject("HUD_ObjectiveDisplay", &CreateHUDObject<CHUD_ObjectiveDisplay, CHUDObject>);
	RegisterHUDObject("HUD_LeavingBattleNotification", &CreateHUDObject<CHUD_LeavingBattleNotification, CHUDObject>);
	RegisterHUDObject("HUD_WeaponSelect", &CreateHUDObject<CHUD_WeaponSelect, CHUDObject>);
	RegisterHUDObject("HUD_Tutorial", &CreateHUDObject<CHUD_Tutorial, CHUDObject>);	
	RegisterHUDObject("HUD_Video", &CreateHUDObject<CHUD_Video, CHUDObject>);	
	RegisterHUDObject("HUD_WeaponInfo", &CreateHUDObject<CHUD_WeaponInfo, CHUDObject>);	
	RegisterHUDObject("HUD_WeaponOverlay", &CreateHUDObject<CHUD_WeaponOverlay, CHUDObject>);	
	RegisterHUDObject("HUD_SaveLoadDisplay", &CreateHUDObject<CHUD_SaveLoadDisplay, CHUDObject>);	
	RegisterHUDObject("HUD_Tagnames", &CreateHUDObject<CHUD_Tagnames, CHUDObject>);	
	//RegisterHUDObject("HUD_MPMessages", &CreateHUDObject<CHUD_MPMessages, CHUDObject>);	
	RegisterHUDObject("HUD_ScoreNotify", &CreateHUDObject<CHUD_ScoreNotify, CHUDObject>);	
	RegisterHUDObject("HUD_BattleLog", &CreateHUDObject<CHUD_BattleLog, CHUDObject>);
	RegisterHUDObject("HUD_ChatLog", &CreateHUDObject<CHUD_ChatLog, CHUDObject>);
	RegisterHUDObject("HUD_TextChat", &CreateHUDObject<CHUD_TextChat, CHUDObject>);
	RegisterHUDObject("HUD_VoteKick", &CreateHUDObject<CHUD_VoteKick, CHUDObject>);
	RegisterHUDObject("HUD_ThreatDetector", &CreateHUDObject<CHUD_Detector, CHUDObject>);	
	RegisterHUDObject("HUD_ObjectiveStatus", &CreateHUDObject<CHUD_CapturingObjective, CHUDObject>);	
	RegisterHUDObject("HUD_Stance", &CreateHUDObject<CHUD_Stance, CHUDObject>);	
	RegisterHUDObject("HUD_SubtitlesDisplay", &CreateHUDObject<CHUD_SubtitlesDisplay, CHUDObject>);
	RegisterHUDObject("HUD_CustomTextDisplay", &CreateHUDObject<CHUD_CustomTextDisplay, CHUDObject>);
	RegisterHUDObject("HUD_GameStartCountdown", &CreateHUDObject<CHUD_PreMatch, CHUDObject>);	
	RegisterHUDObject("HUD_MPObjectives", &CreateHUDObject<CHUD_MPObjectives, CHUDObject>);	
	RegisterHUDObject("HUD_BootSystem", &CreateHUDObject<CHUD_BootSystem, CHUDObject>);	
	RegisterHUDObject("HUD_KillCam", &CreateHUDObject<CHUD_KillCam, CHUDObject>);
	RegisterHUDObject("HUD_Minimap", &CreateHUDObject<CHUD_Minimap, CHUDObject>);	
	RegisterHUDObject("HUD_PerkIcons", &CreateHUDObject<CHUD_PerkIcons, CHUDObject>);
	RegisterHUDObject("HUD_InfoSystems", &CreateHUDObject<CHUD_InfoSystems, CHUDObject>);
	RegisterHUDObject("HUD_SpectatorCamNavigation", &CreateHUDObject<CHUD_SpectatorCamNavigation, CHUDObject>);
	RegisterHUDObject("HUD_SpectatorCamKilledBy", &CreateHUDObject<CHUD_SpectatorCamKilledBy, CHUDObject>);
	RegisterHUDObject("HUD_ext", &CreateHUDObject<CHUD_ExtScoreElement, CHUDObject>);
  RegisterHUDObject("HUD_CinematicMoment", &CreateHUDObject<HUD_CinematicMoment, CHUDObject>);
	RegisterHUDObject("HUD_SupportBonus", &CreateHUDObject<CHUD_SupportBonus, CHUDObject>);
	RegisterHUDObject("HUD_CinematicScanning", &CreateHUDObject<CHUD_CinematicScanning, CHUDObject>);
	RegisterHUDObject("HUD_MouseWheel", &CreateHUDObject<CHUD_MouseWheel, CHUDObject>);
	RegisterHUDObject("HUD_NanoGlass", &CreateHUDObject<CHUD_NanoGlass, CHUDObject>);
	RegisterHUDObject("HUD_PlayerDeathMessages", &CreateHUDObject<CHUD_PlayerDeathMessages, CHUDObject>);
	RegisterHUDObject("HUD_EnergyOverlay", &CreateHUDObject<CHUD_EnergyOverlay, CHUDObject>);
	RegisterHUDObject("HUD_BigMessage", &CreateHUDObject<CHUD_BigMessage, CHUDObject>);
	RegisterHUDObject("HUD_BigWarningMessage", &CreateHUDObject<CHUD_BigWarningMessage, CHUDObject>);
	RegisterHUDObject("HUD_NetworkDebug", &CreateHUDObject<CHUD_NetworkDebug, CHUDObject>);
	RegisterHUDObject("HUD_VictoryMessage", &CreateHUDObject<CHUD_VictoryMessage, CHUDObject>);
	RegisterHUDObject("HUD_OnScreenRadar", &CreateHUDObject<CHUD_OnScreenRadar, CHUDObject>);
	RegisterHUDObject("HUD_ObjectiveLine", &CreateHUDObject<CHUD_ObjectiveLine, CHUDObject>);
	RegisterHUDObject("HUD_Style", &CreateHUDObject<CHUD_Style, CHUDObject>);
	RegisterHUDObject("HUD_InterestVideo", &CreateHUDObject<CHUD_InterestVideo, CHUDObject>);
	RegisterHUDObject("HUD_Hacking", &CreateHUDObject<CHUD_Hacking, CHUDObject>);
	RegisterHUDObject("HUD_HackingInfo", &CreateHUDObject<CHUD_HackingInfo, CHUDObject>);
	RegisterHUDObject("HUD_PSL_CaptureBar", &CreateHUDObject<CHUD_PSL_CaptureBar, CHUDObject>);
	RegisterHUDObject("HUD_C4Indicator", &CreateHUDObject<CHUD_C4Indicator, CHUDObject>);
	RegisterHUDObject("HUD_VTOL", &CreateHUDObject<CHUD_VTOL, CHUDObject>);
	RegisterHUDObject("HUD_Trajectory", &CreateHUDObject<CHUD_Trajectory, CHUDObject>);
	RegisterHUDObject("HUD_PerkDisplay", &CreateHUDObject<CHUD_PerkDisplay, CHUDObject>);
	RegisterHUDObject("HUD_Video3D", &CreateHUDObject<CHUD_Video3D, CHUDObject>);
	RegisterHUDObject("HUD_AmmoLog", &CreateHUDObject<CHUD_AmmoLog, CHUDObject>);
	RegisterHUDObject("HUD_ThreatAwareness", &CreateHUDObject<CHUD_ThreatAwareness, CHUDObject>);
	RegisterHUDObject("HUD_ButtonMash", &CreateHUDObject<CHUD_ButtonMash, CHUDObject>);
}


CHUDObjectFactory::~CHUDObjectFactory()
{
}



void CHUDObjectFactory::RegisterHUDObject(const char *name, CHUDObject *(*CreateProc)())
{
	m_objectRegistry.insert(THUDObjectRegistry::value_type(CryStringUtils::CalculateHash(name), CreateProc));
}



IHUDObject* CHUDObjectFactory::GetClassInstance(const char* className)
{
#ifdef SOFTCODE_ENABLED
	IHUDObject::TLibrary* pLib = IHUDObject::TLibrary::Instance();

	CryFixedStringT<64> classString("C");
	classString.append(className);
	if(IHUDObject* pHUDObject = pLib->CreateInstance(classString.c_str()))
	{
		SOFTCODE_RETRY(pHUDObject, pHUDObject->SetClassName( className ));
		return pHUDObject;
	}
	//if hud object wasn't defined in soft code, try normal hud object registry
#endif
	THUDObjectRegistry::iterator it = m_objectRegistry.find(CryStringUtils::CalculateHash(className));
	if (it != m_objectRegistry.end())
	{
		IHUDObject* pHudObject = it->second();
		pHudObject->SetClassName( className );
		return pHudObject;
	}
	else
	{
		CRY_ASSERT_MESSAGE(0,string().Format("unknown class name! : '%s'", className ).c_str() );
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////

