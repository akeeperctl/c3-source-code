#pragma once

#ifndef ScriptBind_GameAI_h
#define ScriptBind_GameAI_h

#include <IScriptSystem.h>
#include <ScriptHelpers.h>
#include "RangeModule.h" // For RangeID

struct IGameFramework;
struct ISystem;

class CScriptBind_GameAI : public CScriptableBase
{
public:
	CScriptBind_GameAI(ISystem* system, IGameFramework* gameFramework);

	virtual void GetMemoryUsage(ICrySizer *pSizer) const
	{
		pSizer->AddObject(this, sizeof(*this));
	}

private:
	void RegisterMethods();
	void RegisterGlobals();

	int RegisterWithModule(IFunctionHandler* pH, const char* moduleName, ScriptHandle entityID);
	int UnregisterWithModule(IFunctionHandler* pH, const char* moduleName, ScriptHandle entityID);
	int UnregisterWithAllModules(IFunctionHandler* pH, ScriptHandle entityID);
	int PauseModule(IFunctionHandler* pH, const char* moduleName, ScriptHandle entityID);
	int PauseAllModules(IFunctionHandler* pH, ScriptHandle entityID);
	int ResumeModule(IFunctionHandler* pH, const char* moduleName, ScriptHandle entityID);
	int ResumeAllModules(IFunctionHandler* pH, ScriptHandle entityID);
	bool GetEntitiesInRange(const Vec3& center, float radius, const char* pClassName, SEntityProximityQuery* pQuery) const;
	int GetClosestEntityToTarget(IFunctionHandler* funcHandler, Vec3 attackerPos, Vec3 targetPos, const char* pClassName, float radius, float maxAngle);
	int GetBattleFrontPosition(IFunctionHandler* pH, int groupID);

	int ResetAdvantagePointOccupancyControl(IFunctionHandler* pH);
	int OccupyAdvantagePoint(IFunctionHandler* pH, ScriptHandle entityID, Vec3 point);
	int ReleaseAdvantagePointFor(IFunctionHandler* pH, ScriptHandle entityID);
	int IsAdvantagePointOccupied(IFunctionHandler* pH, Vec3 point);

	int StartSearchModuleFor(IFunctionHandler* pH, int groupID, Vec3 targetPos);
	int StopSearchModuleFor(IFunctionHandler* pH, int groupID);
	int GetNextSearchSpot(IFunctionHandler* pH, ScriptHandle entityID, float closenessToAgentWeight, float closenessToTargetWeight, float minDistanceFromAgent);
	int MarkAssignedSearchSpotAsUnreachable(IFunctionHandler* pH, ScriptHandle entityID);

	int CreateSoftPingInterference(IFunctionHandler* pH, ScriptHandle entityID);

	int SetRadarEnabled(IFunctionHandler* pH, ScriptHandle entityID, bool enabled);
	int QueryPlasmaPoint(IFunctionHandler* pH, ScriptHandle entityID, Vec3 suspectPos);

	int ResetRanges(IFunctionHandler* pH, ScriptHandle entityID);
	int AddRange(IFunctionHandler* pH, ScriptHandle entityID, float range, const char* enterSignal, const char* leaveSignal);
	int GetRangeState(IFunctionHandler* pH, ScriptHandle entityID, int rangeID);
	int ChangeRange(IFunctionHandler* pH, ScriptHandle entityID, int rangeID, float distance);

	int ResetAloneDetector(IFunctionHandler* pH, ScriptHandle entityID);
	int SetupAloneDetector(IFunctionHandler* pH, ScriptHandle entityID, float range, const char* aloneSignal, const char* notAloneSignal);
	int AddActorClassToAloneDetector(IFunctionHandler* pH, ScriptHandle entityID, const char* entityClassName);
	int RemoveActorClassFromAloneDetector(IFunctionHandler* pH, ScriptHandle entityID, const char* entityClassName);
	int IsAloneForAloneDetector(IFunctionHandler* pH, ScriptHandle entityID);

	int RegisterObjectVisible(IFunctionHandler *pH, ScriptHandle entityID);
	int UnregisterObjectVisible(IFunctionHandler *pH, ScriptHandle entityID);

	int AddObstacle(IFunctionHandler *pH, ScriptHandle heavyID, ScriptHandle objectID);
	int SetObstacleProcessing(IFunctionHandler *pH, ScriptHandle heavyID, bool enabled);

	int IsAISystemEnabled(IFunctionHandler *pH);

	int SetScorchFriendlyFireWarningParams(IFunctionHandler* pH, ScriptHandle entityID, const float firingDelay, const float sphereOffset, const float sphereRadius);

	int RegisterScanSpot(IFunctionHandler* pH, ScriptHandle entityId);
	int GetTheBestAvailableScanSpot(IFunctionHandler* pH, ScriptHandle entityId);
	int AssignScanSpot(IFunctionHandler* pH, ScriptHandle droneEntityId, ScriptHandle scanSpotEntityId);
	int ScanSpotHasBeenScanned(IFunctionHandler* pH, ScriptHandle scanSpotEntityId);
	int UnassignScanSpot(IFunctionHandler* pH, ScriptHandle entityId);
	int ScanSpotUnreachable(IFunctionHandler* pH, ScriptHandle entityId);

	int SetMastermindParams(IFunctionHandler* pH, ScriptHandle entityID, SmartScriptTable params);
	int FindMastermindResurrectEntity(IFunctionHandler* pH, ScriptHandle entityID, int selectionFilter);
	int StartMastermindResurrection(IFunctionHandler* pH, ScriptHandle entityID, const int resurrectionMode);
	int FinalizeMastermindResurrection(IFunctionHandler* pH, ScriptHandle entityID);
	int AbortMastermindResurrection(IFunctionHandler* pH, ScriptHandle entityID);
	int GetControllingMastermindEntityIDForSlaveHusk(IFunctionHandler* pH, ScriptHandle entityID);
	int SelectMastermindFormationMode(IFunctionHandler* pH, ScriptHandle entityID, int formationMode, int formationVariation);
	int SetMastermindShield(IFunctionHandler* pH, ScriptHandle entityID, bool enableFlag);	
	int NotifyMastermindTargetSeen(IFunctionHandler* pH, ScriptHandle entityID, int mastermindEntityID, ScriptHandle seenEntityID);
	int MastermindHuskReplenisherTracking(IFunctionHandler* pH, ScriptHandle entityID, bool availableFlag);
	int KamikazeMastermindHusks(IFunctionHandler* pH, ScriptHandle entityID, int husksAmount);
	int MastermindIncBodyAlignToTargetLock(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindDecBodyAlignToTargetLock(IFunctionHandler* pH, ScriptHandle entityID);
	int GetMastermindResurrectionTarget(IFunctionHandler* pH, ScriptHandle entityID);
	int SetMastermindResurrectionTarget(IFunctionHandler* pH, ScriptHandle entityID, ScriptHandle resurrectTargetEntityID);
	int ResetMastermindResurrectionTarget(IFunctionHandler* pH, ScriptHandle entityID);
	int CanMastermindResurrectTargetNow(IFunctionHandler* pH, ScriptHandle entityID, ScriptHandle resurrectTargetEntityID);
	int MastermindReinforcementsDepleted(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindStopReqestingReinforcements(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindEnableVisualThreatAssessment(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindDisableVisualThreatAssessment(IFunctionHandler* pH, ScriptHandle entityID);	
	int MastermindHuskFormationLock(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindHuskFormationUnlock(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindIncBodyRotationLock(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindDecBodyRotationLock(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindAllowAttackOverWall(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindDisallowAttackOverWall(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindStartChargingUpBuff(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindBuffChargedUp(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindStopBuffing(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindRegisterBuffableEntity(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindUnregisterBuffableEntity(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindWeakSpotRevealed(IFunctionHandler* pH, ScriptHandle entityID, bool revealedFlag);
	int MastermindStartChargingDirectedEMP(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindCancelChargingDirectedEMP(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindFireChargedDirectedEMP(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindDirectedEMPGuessOffset(IFunctionHandler* pH, ScriptHandle entityID, float guessOffset);
	int GetMastermindHuskAmountScale(IFunctionHandler* pH, ScriptHandle entityID);
	int IsValidPositionToGuardMastermind(IFunctionHandler* pH, ScriptHandle mastermindEntityID, ScriptHandle guardEntityID);
	int GetPositionToGuardMastermind(IFunctionHandler* pH, ScriptHandle mastermindEntityID, ScriptHandle guardingEntityID);
	int GetMastermindHusksInFormationAmount(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindEnergizeHands(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindTransferEnergyFromHandsIntoHusks(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindEnergizeHusks(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindEnergizeBetweenHuskHeavyBlast(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindHuskFormationOpenFire(IFunctionHandler* pH, ScriptHandle entityID);
	int MastermindHuskFormationHoldFire(IFunctionHandler* pH, ScriptHandle entityID);
	int OnMastermindDamageTaken(IFunctionHandler* pH, ScriptHandle entityID, const float damage);
	int SetMastermindCombatPhase(IFunctionHandler* pH, ScriptHandle entityID, const int combatPhaseID);
	int SetMastermindHuskUsageConfig(IFunctionHandler* pH, ScriptHandle entityID, const int huskResurrectionAmount, const int discardHuskThreshold);
	int GetMastermindHusksAmount(IFunctionHandler* pH, ScriptHandle entityID);	
	int TriggerMastermindWeapon(IFunctionHandler* pH, ScriptHandle entityID, const int weaponTrigger);
	int CanMastermindPerformAttack(IFunctionHandler* pH, ScriptHandle entityID, const int attackID);
	int StartMastermindFormationAttackAnimation(IFunctionHandler* pH, ScriptHandle entityID, const int attackID);
	int StopMastermindFormationAttackAnimation(IFunctionHandler* pH, ScriptHandle entityID, const int attackID);
	int StartMastermindMindGame(IFunctionHandler* pH, ScriptHandle entityID);	
	int MastermindStopMindGameHandLinkEffect(IFunctionHandler* pH, ScriptHandle entityID);
	int EndMastermindMindGame(IFunctionHandler* pH, ScriptHandle entityID);	
	int EnablePlayerHandsDischargeBeamEffectOnMastermind(IFunctionHandler* pH, ScriptHandle entityID, const bool enableFlag);
	int EnablePlayerHandsSappingEnergyEffectOnMastermind(IFunctionHandler* pH, ScriptHandle entityID, const bool enableFlag);
	int EnablePlayerTractorBeamLinkFromMastermind(IFunctionHandler* pH, ScriptHandle entityID, const bool enableFlag);
	int MastermindStopAllEnergizeEffects(IFunctionHandler* pH, ScriptHandle entityID);
	int GetRandomMastermindBuffingCandidateEntity(IFunctionHandler* pH, ScriptHandle entityID);

	int RegisterEntityForAISquadManager(IFunctionHandler* pH, ScriptHandle entityId);
	int RemoveEntityForAISquadManager(IFunctionHandler* pH, ScriptHandle entityId);
	int GetSquadId(IFunctionHandler* pH, ScriptHandle entityId);
	int GetSquadMembers(IFunctionHandler* pH, int squadId);
	int GetAveragePositionOfSquadScopeUsers(IFunctionHandler* pH, ScriptHandle entityId, const char* squadScopeName);
	int GetSquadScopeUserCount(IFunctionHandler* pH, ScriptHandle entityId, const char* squadScopeName);

	int DroneScanHitPlayer(IFunctionHandler* pH);
	int DroneDistanceToPlayerUpdate(IFunctionHandler* pH, ScriptHandle entityId);
	int SetDroneTrackingState(IFunctionHandler* pH, ScriptHandle entityId, bool state);

	int IsSwimmingUnderwater(IFunctionHandler* pH, ScriptHandle entityID);

	ISystem* m_system;
	IGameFramework* m_gameFramework;
	IScriptSystem* m_scriptSystem;
};

#endif // ScriptBind_GameAI_h
