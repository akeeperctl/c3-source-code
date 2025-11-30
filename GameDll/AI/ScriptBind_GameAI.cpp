#include "StdAfx.h"
#include "ScriptBind_GameAI.h"
#include "GameAIEnv.h"
#include "GameRules.h"
#include "SearchModule.h"
#include "SoftPingModule.h"
#include "PingerModule.h"
#include "PlasmaModule.h"
#include "AIBattleFront.h"
#include "HeavyModule.h"
#include "ScorcherFriendlyFireWarningModule.h"
#include "DroneModule.h"
#include "Assignment.h"
#include "MastermindModule/MastermindShared.h"
#include "MastermindModule/Module/MastermindModule.h"
#include "AloneDetectorModule.h"
#include <ICryMannequin.h>
#include "IAnimatedCharacter.h"
#include "HUD/HUDEventDispatcher.h"
#include "Actor.h"


CScriptBind_GameAI::CScriptBind_GameAI(ISystem* system, IGameFramework* gameFramework)
: m_system(system)
, m_gameFramework(gameFramework)
, m_scriptSystem(system->GetIScriptSystem())
{
	Init(m_scriptSystem, m_system);
	SetGlobalName("GameAI");

	RegisterMethods();
	RegisterGlobals();
}

void CScriptBind_GameAI::RegisterMethods()
{
#undef SCRIPT_REG_CLASSNAME
#define SCRIPT_REG_CLASSNAME &CScriptBind_GameAI::

	SCRIPT_REG_TEMPLFUNC(RegisterWithModule, "moduleName, entityId");
	SCRIPT_REG_TEMPLFUNC(UnregisterWithModule, "moduleName, entityId");
	SCRIPT_REG_TEMPLFUNC(UnregisterWithAllModules, "entityId");
	SCRIPT_REG_TEMPLFUNC(PauseModule, "moduleName, entityId");
	SCRIPT_REG_TEMPLFUNC(PauseAllModules, "entityId");
	SCRIPT_REG_TEMPLFUNC(ResumeModule, "moduleName, entityId");
	SCRIPT_REG_TEMPLFUNC(ResumeAllModules, "entityId");
	SCRIPT_REG_TEMPLFUNC(GetClosestEntityToTarget, "attackerPos, targetPos, radius, maxAngle");
	SCRIPT_REG_TEMPLFUNC(GetBattleFrontPosition, "groupID");

 	SCRIPT_REG_FUNC(ResetAdvantagePointOccupancyControl);
 	SCRIPT_REG_TEMPLFUNC(OccupyAdvantagePoint, "entityId, point");
 	SCRIPT_REG_TEMPLFUNC(ReleaseAdvantagePointFor, "entityId");
	SCRIPT_REG_TEMPLFUNC(IsAdvantagePointOccupied, "point");

	SCRIPT_REG_TEMPLFUNC(StartSearchModuleFor, "groupID, point, [targetId], [searchSpotTimeout]");
	SCRIPT_REG_TEMPLFUNC(StopSearchModuleFor, "groupID");
	SCRIPT_REG_TEMPLFUNC(GetNextSearchSpot, "entityId, closenessToAgentWeight, closenessToTargetWeight, minDistanceFromAgent, [closenessToTargetCurrentPosWeight]");
	SCRIPT_REG_TEMPLFUNC(MarkAssignedSearchSpotAsUnreachable, "entityId");

	SCRIPT_REG_TEMPLFUNC(CreateSoftPingInterference, "entityId");

	SCRIPT_REG_TEMPLFUNC(SetRadarEnabled, "entityId, enabled");

	SCRIPT_REG_TEMPLFUNC(QueryPlasmaPoint, "entityId, suspectPos");

	SCRIPT_REG_TEMPLFUNC(ResetRanges, "entityID");
	SCRIPT_REG_TEMPLFUNC(AddRange, "entityID, range, enterSignal, leaveSignal");
	SCRIPT_REG_TEMPLFUNC(GetRangeState, "entityID, rangeID");
	SCRIPT_REG_TEMPLFUNC(ChangeRange, "entityID, rangeID, distance");

	SCRIPT_REG_TEMPLFUNC(ResetAloneDetector, "entityID");
	SCRIPT_REG_TEMPLFUNC(SetupAloneDetector, "entityID, range, aloneSignal, notAloneSignal");
	SCRIPT_REG_TEMPLFUNC(AddActorClassToAloneDetector, "entityID, entityClassName");
	SCRIPT_REG_TEMPLFUNC(RemoveActorClassFromAloneDetector, "entityID, entityClassName");
	SCRIPT_REG_TEMPLFUNC(IsAloneForAloneDetector, "entityID");

	SCRIPT_REG_TEMPLFUNC(RegisterObjectVisible, "entityID");
	SCRIPT_REG_TEMPLFUNC(UnregisterObjectVisible, "entityID");

	SCRIPT_REG_TEMPLFUNC(AddObstacle, "heavyID, objectID");
	SCRIPT_REG_TEMPLFUNC(SetObstacleProcessing, "heavyID, enabled");

	SCRIPT_REG_FUNC(IsAISystemEnabled);

	SCRIPT_REG_TEMPLFUNC(SetScorchFriendlyFireWarningParams, "entityID, maxFireDelay, sphereOffset, sphereRadius");

	SCRIPT_REG_TEMPLFUNC(RegisterScanSpot, "entityID");
	SCRIPT_REG_TEMPLFUNC(GetTheBestAvailableScanSpot, "entityID");
	SCRIPT_REG_TEMPLFUNC(AssignScanSpot, "droneEntityId, scanSpotEntityId");
	SCRIPT_REG_TEMPLFUNC(ScanSpotHasBeenScanned, "scanSpotEntityId");
	SCRIPT_REG_TEMPLFUNC(UnassignScanSpot, "entityID");
	SCRIPT_REG_TEMPLFUNC(ScanSpotUnreachable, "entityID");

	SCRIPT_REG_TEMPLFUNC(SetMastermindParams, "entityID, params");
	SCRIPT_REG_TEMPLFUNC(FindMastermindResurrectEntity, "entityID, selectionFilter");
	SCRIPT_REG_TEMPLFUNC(StartMastermindResurrection, "entityID, resurrectionMode");	
	SCRIPT_REG_TEMPLFUNC(FinalizeMastermindResurrection, "entityID");
	SCRIPT_REG_TEMPLFUNC(AbortMastermindResurrection, "entityID");	
	SCRIPT_REG_TEMPLFUNC(GetControllingMastermindEntityIDForSlaveHusk, "entityID");
	SCRIPT_REG_TEMPLFUNC(SelectMastermindFormationMode, "entityID, formationMode, formationVariation");
	SCRIPT_REG_TEMPLFUNC(SetMastermindShield, "entityID, enableFlag");	
	SCRIPT_REG_TEMPLFUNC(NotifyMastermindTargetSeen, "entityID, mastermindEntityID, seenEntityID");	
	SCRIPT_REG_TEMPLFUNC(MastermindHuskReplenisherTracking, "entityID, availableFlag");	
	SCRIPT_REG_TEMPLFUNC(KamikazeMastermindHusks, "entityID, husksAmount");	
	SCRIPT_REG_TEMPLFUNC(MastermindIncBodyAlignToTargetLock, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindDecBodyAlignToTargetLock, "entityID");
	SCRIPT_REG_TEMPLFUNC(GetMastermindResurrectionTarget, "entityID");
	SCRIPT_REG_TEMPLFUNC(SetMastermindResurrectionTarget, "entityID, resurrectTargetEntityID");
	SCRIPT_REG_TEMPLFUNC(ResetMastermindResurrectionTarget, "entityID");
	SCRIPT_REG_TEMPLFUNC(CanMastermindResurrectTargetNow, "entityID, resurrectTargetEntityID");
	SCRIPT_REG_TEMPLFUNC(MastermindReinforcementsDepleted, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindStopReqestingReinforcements, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindEnableVisualThreatAssessment, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindDisableVisualThreatAssessment, "entityID");	
	SCRIPT_REG_TEMPLFUNC(MastermindHuskFormationLock, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindHuskFormationUnlock, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindIncBodyRotationLock, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindDecBodyRotationLock, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindAllowAttackOverWall, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindDisallowAttackOverWall, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindStartChargingUpBuff, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindBuffChargedUp, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindStopBuffing, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindRegisterBuffableEntity, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindUnregisterBuffableEntity, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindWeakSpotRevealed, "entityID, revealedFlag");
	SCRIPT_REG_TEMPLFUNC(MastermindStartChargingDirectedEMP, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindCancelChargingDirectedEMP, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindFireChargedDirectedEMP, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindDirectedEMPGuessOffset, "entityID, guessOffset");
	SCRIPT_REG_TEMPLFUNC(GetMastermindHuskAmountScale, "entityID");	
	SCRIPT_REG_TEMPLFUNC(IsValidPositionToGuardMastermind, "mastermindEntityID, guardEntityID");
	SCRIPT_REG_TEMPLFUNC(GetPositionToGuardMastermind, "mastermindEntityID, guardingEntityID");
	SCRIPT_REG_TEMPLFUNC(GetMastermindHusksInFormationAmount, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindEnergizeHands, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindTransferEnergyFromHandsIntoHusks, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindEnergizeHusks, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindEnergizeBetweenHuskHeavyBlast, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindHuskFormationOpenFire, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindHuskFormationHoldFire, "entityID");
	SCRIPT_REG_TEMPLFUNC(OnMastermindDamageTaken, "entityID, damage");
	SCRIPT_REG_TEMPLFUNC(SetMastermindCombatPhase, "entityID, combatPhaseID");
	SCRIPT_REG_TEMPLFUNC(SetMastermindHuskUsageConfig, "entityID, huskResurrectionAmount, discardHuskThreshold");
	SCRIPT_REG_TEMPLFUNC(GetMastermindHusksAmount, "entityID");
	SCRIPT_REG_TEMPLFUNC(TriggerMastermindWeapon, "entityID, weaponTrigger");
	SCRIPT_REG_TEMPLFUNC(CanMastermindPerformAttack, "entityID, attackID");
	SCRIPT_REG_TEMPLFUNC(StartMastermindFormationAttackAnimation, "entityID, attackID");
	SCRIPT_REG_TEMPLFUNC(StopMastermindFormationAttackAnimation, "entityID, attackID");
	SCRIPT_REG_TEMPLFUNC(StartMastermindMindGame, "entityID");
	SCRIPT_REG_TEMPLFUNC(MastermindStopMindGameHandLinkEffect, "entityID");
	SCRIPT_REG_TEMPLFUNC(EndMastermindMindGame, "entityID");
	SCRIPT_REG_TEMPLFUNC(EnablePlayerHandsDischargeBeamEffectOnMastermind, "entityID, enableFlag");
	SCRIPT_REG_TEMPLFUNC(EnablePlayerHandsSappingEnergyEffectOnMastermind, "entityID, enableFlag");
	SCRIPT_REG_TEMPLFUNC(EnablePlayerTractorBeamLinkFromMastermind, "entityID, enableFlag");
	SCRIPT_REG_TEMPLFUNC(MastermindStopAllEnergizeEffects, "entityID");	
	SCRIPT_REG_TEMPLFUNC(GetRandomMastermindBuffingCandidateEntity, "entityID");	

	SCRIPT_REG_TEMPLFUNC(RegisterEntityForAISquadManager, "entityID");
	SCRIPT_REG_TEMPLFUNC(RemoveEntityForAISquadManager, "entityID");

	SCRIPT_REG_TEMPLFUNC(GetSquadId, "entityId");
	SCRIPT_REG_TEMPLFUNC(GetSquadMembers, "squadId");
	SCRIPT_REG_TEMPLFUNC(GetAveragePositionOfSquadScopeUsers, "entityId, squadScopeName");
	SCRIPT_REG_TEMPLFUNC(GetSquadScopeUserCount, "entityId, squadScopeName");

	SCRIPT_REG_FUNC(DroneScanHitPlayer);
	SCRIPT_REG_TEMPLFUNC(DroneDistanceToPlayerUpdate, "entityId");
	SCRIPT_REG_TEMPLFUNC(SetDroneTrackingState, "entityId, state");

	SCRIPT_REG_TEMPLFUNC(IsSwimmingUnderwater, "entityID");

#undef SCRIPT_REG_CLASSNAME
}

void CScriptBind_GameAI::RegisterGlobals()
{
	m_scriptSystem->SetGlobalValue("InsideRange", RangeContainer::Range::Inside);
	m_scriptSystem->SetGlobalValue("OutsideRange", RangeContainer::Range::Outside);
	m_scriptSystem->SetGlobalValue("UseAttentionTargetDistance", RangeContainer::Range::UseAttentionTargetDistance);
	m_scriptSystem->SetGlobalValue("UseLiveTargetDistance", RangeContainer::Range::UseLiveTargetDistance);

	m_scriptSystem->SetGlobalValue("VOR_Always", eVOR_Always);
	m_scriptSystem->SetGlobalValue("VOR_UseMaxViewDist", eVOR_UseMaxViewDist);
	m_scriptSystem->SetGlobalValue("VOR_OnlyWhenMoving", eVOR_OnlyWhenMoving);
	m_scriptSystem->SetGlobalValue("VOR_FlagNotifyOnSeen", eVOR_FlagNotifyOnSeen);
	m_scriptSystem->SetGlobalValue("VOR_FlagDropOnceInvisible", eVOR_FlagDropOnceInvisible);

	m_scriptSystem->SetGlobalValue("Assignment_NoAssignment", Assignment::NoAssignment);
	m_scriptSystem->SetGlobalValue("Assignment_DefendArea", Assignment::DefendArea);
	m_scriptSystem->SetGlobalValue("Assignment_HoldPosition", Assignment::HoldPosition);
	m_scriptSystem->SetGlobalValue("Assignment_CombatMove", Assignment::CombatMove);
	m_scriptSystem->SetGlobalValue("Assignment_ScanSpot", Assignment::ScanSpot);
	m_scriptSystem->SetGlobalValue("Assignment_GuardMastermind", Assignment::GuardMastermind);
	m_scriptSystem->SetGlobalValue("Assignment_ScorchSpot", Assignment::ScorchSpot);
	m_scriptSystem->SetGlobalValue("Assignment_PsychoCombatAllowed", Assignment::PsychoCombatAllowed);
	m_scriptSystem->SetGlobalValue("Assignment_StalkerAggressive", Assignment::StalkerAggressive);

	m_scriptSystem->SetGlobalValue("Mastermind_ResurrectionModeNormal", Mastermind::ResurrectionMode_Normal);
	m_scriptSystem->SetGlobalValue("Mastermind_ResurrectionModeInstant", Mastermind::ResurrectionMode_Instant);

	m_scriptSystem->SetGlobalValue("Mastermind_HusksCombatPhase", Mastermind::cpidHuskSwarm);
	m_scriptSystem->SetGlobalValue("Mastermind_ReinforcementsCombatPhase", Mastermind::cpidBuffingReinforcements);
	m_scriptSystem->SetGlobalValue("Mastermind_ResurrectionCombatPhase", Mastermind::cpidResurrecting);
	m_scriptSystem->SetGlobalValue("Mastermind_MindGameCombatPhase", Mastermind::cpidHuskSwarm);

	m_scriptSystem->SetGlobalValue("Mastermind_FluxFormation", Mastermind::fmFlux);
	m_scriptSystem->SetGlobalValue("Mastermind_NormalFormation", Mastermind::fmNormal);
	m_scriptSystem->SetGlobalValue("Mastermind_GuardFormation", Mastermind::fmGuard);
	m_scriptSystem->SetGlobalValue("Mastermind_ShieldFormation", Mastermind::fmShield);
	m_scriptSystem->SetGlobalValue("Mastermind_RaisedFormation", Mastermind::fmRaised);
	m_scriptSystem->SetGlobalValue("Mastermind_KamikazeFormation", Mastermind::fmKamikaze);

	m_scriptSystem->SetGlobalValue("Mastermind_FormationVariationDefault", Mastermind::fvDefault);
	m_scriptSystem->SetGlobalValue("Mastermind_FormationVariationRapidFire", Mastermind::fvNormalRapidFire);
	m_scriptSystem->SetGlobalValue("Mastermind_FormationVariationHeavyBlast", Mastermind::fvNormalHeavyBlast);

	m_scriptSystem->SetGlobalValue("Mastermind_WeaponTriggerHeavyBlastLeft", Mastermind::WeaponTrigger_HeavyBlastLeft);
	m_scriptSystem->SetGlobalValue("Mastermind_WeaponTriggerHeavyBlastRight", Mastermind::WeaponTrigger_HeavyBlastRight);

	m_scriptSystem->SetGlobalValue("Mastermind_AttackIDHeavyBlastLeft", Mastermind::AttackID_HeavyBlastLeft);
	m_scriptSystem->SetGlobalValue("Mastermind_AttackIDHeavyBlastRight", Mastermind::AttackID_HeavyBlastRight);

	m_scriptSystem->SetGlobalValue("Mastermind_ResurrectionFilter_Any", Mastermind::ResurrectionFilter_Any);
	m_scriptSystem->SetGlobalValue("Mastermind_ResurrectionFilter_HuskReplenisherOnly", Mastermind::ResurrectionFilter_HuskReplenisherOnly);
}

int CScriptBind_GameAI::RegisterWithModule(IFunctionHandler* pH, const char* moduleName, ScriptHandle entityID)
{
	if (g_pGame->GetGameAISystem())
		g_pGame->GetGameAISystem()->EnterModule((EntityId)entityID.n, moduleName);
	return pH->EndFunction();
}

int CScriptBind_GameAI::UnregisterWithModule(IFunctionHandler* pH, const char* moduleName, ScriptHandle entityID)
{
	if (g_pGame->GetGameAISystem())
		g_pGame->GetGameAISystem()->LeaveModule((EntityId)entityID.n, moduleName);
	return pH->EndFunction();
}

int CScriptBind_GameAI::UnregisterWithAllModules(IFunctionHandler* pH, ScriptHandle entityID)
{
	if (g_pGame->GetGameAISystem())
		g_pGame->GetGameAISystem()->LeaveAllModules((EntityId)entityID.n);
	return pH->EndFunction();
}

int CScriptBind_GameAI::PauseModule(IFunctionHandler* pH, const char* moduleName, ScriptHandle entityID)
{
	if (g_pGame->GetGameAISystem())
		g_pGame->GetGameAISystem()->PauseModule((EntityId)entityID.n, moduleName);
	return pH->EndFunction();
}

int CScriptBind_GameAI::PauseAllModules(IFunctionHandler* pH, ScriptHandle entityID)
{
	if (g_pGame->GetGameAISystem())
		g_pGame->GetGameAISystem()->PauseAllModules((EntityId)entityID.n);
	return pH->EndFunction();
}

int CScriptBind_GameAI::ResumeModule(IFunctionHandler* pH, const char* moduleName, ScriptHandle entityID)
{
	if (g_pGame->GetGameAISystem())
		g_pGame->GetGameAISystem()->ResumeModule((EntityId)entityID.n, moduleName);
	return pH->EndFunction();
}


int CScriptBind_GameAI::ResumeAllModules(IFunctionHandler* pH, ScriptHandle entityID)
{
	if (g_pGame->GetGameAISystem())
		g_pGame->GetGameAISystem()->ResumeAllModules(static_cast<EntityId>(entityID.n));
	return pH->EndFunction();
}

bool CScriptBind_GameAI::GetEntitiesInRange(const Vec3& center, float radius, const char* pClassName, SEntityProximityQuery* pQuery) const
{
	CRY_ASSERT(pQuery);

	IEntitySystem* pEntitySystem = gEnv->pEntitySystem;
	IEntityClass* pClass = pEntitySystem->GetClassRegistry()->FindClass(pClassName);
	if (!pClass)
		return false;

	pQuery->box.min = center - Vec3(radius, radius, radius);
	pQuery->box.max = center + Vec3(radius, radius, radius);
	pQuery->pEntityClass = pClass;
	pEntitySystem->QueryProximity(*pQuery);

	return true;
}

int CScriptBind_GameAI::GetClosestEntityToTarget(IFunctionHandler* funcHandler, Vec3 attackerPos, Vec3 targetPos, const char* pClassName, float radius, float maxAngle)
{
	SEntityProximityQuery query;

	if (GetEntitiesInRange(targetPos, radius, pClassName, &query))
	{
		int closestIndex = -1;
		float closestDistSq = FLT_MAX;
		float cosMaxAngle = cosf(maxAngle);
		Vec3 attackerToTargetDir = (targetPos - attackerPos).GetNormalized();

		for (int i = 0; i < query.nCount; ++i)
		{
			IEntity* pEntity = query.pEntities[i];
			if (pEntity)
			{
				float targetToEntityDistSq = (pEntity->GetWorldPos() - targetPos).GetLengthSquared();
				if (targetToEntityDistSq < closestDistSq)
				{
					// Closer than the current, but is the angle valid?
					Vec3 attackerToEntityDir = (pEntity->GetWorldPos() - attackerPos).GetNormalized();
					if (attackerToTargetDir.Dot(attackerToEntityDir) > cosMaxAngle)
					{
						closestIndex = i;
						closestDistSq = targetToEntityDistSq;
					}
				}
			}
		}

		if (closestIndex != -1)
		{
			return funcHandler->EndFunction(query.pEntities[closestIndex]->GetScriptTable());
		}
	}

	return funcHandler->EndFunction();
}

int CScriptBind_GameAI::GetBattleFrontPosition(IFunctionHandler* pH, int groupID)
{
	if(CAIBattleFrontModule* battleFrontModule = static_cast<CAIBattleFrontModule*>(g_pGame->GetGameAISystem()->FindModule("BattleFront")))
		if(CAIBattleFrontGroup* battleFrontGroup = battleFrontModule->GetGroupByID(groupID))
			return pH->EndFunction(battleFrontGroup->GetBattleFrontPosition());

	return pH->EndFunction();
}

int CScriptBind_GameAI::ResetAdvantagePointOccupancyControl(IFunctionHandler* pH)
{
	g_pGame->GetGameAISystem()->GetAdvantagePointOccupancyControl().Reset();
	return pH->EndFunction();
}

int CScriptBind_GameAI::OccupyAdvantagePoint(IFunctionHandler* pH, ScriptHandle entityID, Vec3 point)
{
	g_pGame->GetGameAISystem()->GetAdvantagePointOccupancyControl().OccupyAdvantagePoint(static_cast<EntityId>(entityID.n), point);
	return pH->EndFunction();
}

int CScriptBind_GameAI::ReleaseAdvantagePointFor(IFunctionHandler* pH, ScriptHandle entityID)
{
	g_pGame->GetGameAISystem()->GetAdvantagePointOccupancyControl().ReleaseAdvantagePoint(static_cast<EntityId>(entityID.n));
	return pH->EndFunction();
}

int CScriptBind_GameAI::IsAdvantagePointOccupied(IFunctionHandler* pH, Vec3 point)
{
	g_pGame->GetGameAISystem()->GetAdvantagePointOccupancyControl().IsAdvantagePointOccupied(point);
	return pH->EndFunction();
}

int CScriptBind_GameAI::StartSearchModuleFor(IFunctionHandler* pH, int groupID, Vec3 targetPos)
{
	ScriptHandle target(0);
	if (pH->GetParamType(3) == svtPointer)
		pH->GetParam(3, target);
	EntityId targetID = static_cast<EntityId>(target.n);

	float searchSpotTimeout(0);
	if (pH->GetParamType(4) == svtNumber)
		pH->GetParam(4, searchSpotTimeout);

	if(!gGameAIEnv.searchModule->GroupExist(groupID))
		gGameAIEnv.searchModule->GroupEnter(groupID, targetPos, targetID, searchSpotTimeout);

	return pH->EndFunction();
}

int CScriptBind_GameAI::StopSearchModuleFor(IFunctionHandler* pH, int groupID)
{
	if(gGameAIEnv.searchModule->GroupExist(groupID))
		gGameAIEnv.searchModule->GroupLeave(groupID);

	return pH->EndFunction();
}

int CScriptBind_GameAI::GetNextSearchSpot(IFunctionHandler* pH,
	ScriptHandle entityID,
	float closenessToAgentWeight,
	float closenessToTargetWeight,
	float minDistanceFromAgent
	)
{
	SearchSpotQuery query;
	query.closenessToAgentWeight = closenessToAgentWeight;
	query.closenessToTargetWeight = closenessToTargetWeight;
	query.minDistanceFromAgent = minDistanceFromAgent;

	if (pH->GetParamType(5) == svtNumber)
		pH->GetParam(5, query.closenessToTargetCurrentPosWeight);
	else
		query.closenessToTargetCurrentPosWeight = 0.0f;

	if (gGameAIEnv.searchModule->GetNextSearchPoint((EntityId)entityID.n, &query))
	{
		return pH->EndFunction(Script::SetCachedVector(query.result, pH, 1));
	}

	return pH->EndFunction();
}

int CScriptBind_GameAI::MarkAssignedSearchSpotAsUnreachable(IFunctionHandler* pH, ScriptHandle entityID)
{
	gGameAIEnv.searchModule->MarkAssignedSearchSpotAsUnreachable((EntityId)entityID.n);
	return pH->EndFunction();
}

int CScriptBind_GameAI::CreateSoftPingInterference(IFunctionHandler* pH, ScriptHandle entityID)
{
	gGameAIEnv.softPingModule->CreateSoftPingInterference((EntityId)entityID.n);
	return pH->EndFunction();
}

int CScriptBind_GameAI::SetRadarEnabled(IFunctionHandler* pH, ScriptHandle entityID, bool enabled)
{
	PingerInstance* instance = gGameAIEnv.pingerModule->GetRunningInstance((EntityId)entityID.n);

	if (instance)
		instance->SetRadarEnabled(enabled);

	return pH->EndFunction();
}

int CScriptBind_GameAI::QueryPlasmaPoint(IFunctionHandler* pH, ScriptHandle entityID, Vec3 suspectPos)
{
	gGameAIEnv.plasmaModule->QueryPoint((EntityId)entityID.n, suspectPos);
	return pH->EndFunction();
}


int CScriptBind_GameAI::ResetRanges(IFunctionHandler* pH, ScriptHandle entityID)
{
	if (RangeContainer* rangeContainer = gGameAIEnv.rangeModule->GetRunningInstance((EntityId)entityID.n))
		rangeContainer->ResetRanges();

	return pH->EndFunction();
}

int CScriptBind_GameAI::AddRange(IFunctionHandler* pH, ScriptHandle entityID, float range, const char* enterSignal, const char* leaveSignal)
{
	if (RangeContainer* rangeContainer = gGameAIEnv.rangeModule->GetRunningInstance((EntityId)entityID.n))
	{
		RangeContainer::Range r;
		r.enterSignal = enterSignal;
		r.leaveSignal = leaveSignal;
		r.rangeSq = square(range);

		if (pH->GetParamCount() >= 5)
		{
			int targetMode = 0;
			if (pH->GetParam(5, targetMode))
			{
				r.targetMode = static_cast<RangeContainer::Range::TargetMode>(targetMode);
			}
		}

		RangeContainer::RangeID rangeID = rangeContainer->AddRange(r);
		return pH->EndFunction(rangeID);
	}

	return pH->EndFunction();
}

int CScriptBind_GameAI::ResetAloneDetector(IFunctionHandler* pH, ScriptHandle entityID)
{
	if(AloneDetectorContainer* aloneDetectorContainer = gGameAIEnv.aloneDetectorModule->GetRunningInstance(static_cast<EntityId>(entityID.n)))
		aloneDetectorContainer->ResetDetector();

	return pH->EndFunction();
}

int CScriptBind_GameAI::SetupAloneDetector(IFunctionHandler* pH, ScriptHandle entityID, float range, const char* aloneSignal, const char* notAloneSignal)
{
	if(AloneDetectorContainer* aloneDetectorContainer = gGameAIEnv.aloneDetectorModule->GetRunningInstance(static_cast<EntityId>(entityID.n)))
		aloneDetectorContainer->SetupDetector(AloneDetectorContainer::AloneDetectorSetup(range,aloneSignal,notAloneSignal));

	return pH->EndFunction();
}

int CScriptBind_GameAI::AddActorClassToAloneDetector(IFunctionHandler* pH, ScriptHandle entityID, const char* entityClassName)
{
	if(AloneDetectorContainer* aloneDetectorContainer = gGameAIEnv.aloneDetectorModule->GetRunningInstance(static_cast<EntityId>(entityID.n)))
		aloneDetectorContainer->AddEntityClass(entityClassName);

	return pH->EndFunction();
}

int CScriptBind_GameAI::RemoveActorClassFromAloneDetector(IFunctionHandler* pH, ScriptHandle entityID, const char* entityClassName)
{
	if(AloneDetectorContainer* aloneDetectorContainer = gGameAIEnv.aloneDetectorModule->GetRunningInstance(static_cast<EntityId>(entityID.n)))
		aloneDetectorContainer->RemoveEntityClass(entityClassName);

	return pH->EndFunction();
}

int CScriptBind_GameAI::IsAloneForAloneDetector(IFunctionHandler* pH, ScriptHandle entityID)
{
	if(AloneDetectorContainer* aloneDetectorContainer = gGameAIEnv.aloneDetectorModule->GetRunningInstance(static_cast<EntityId>(entityID.n)))
		return pH->EndFunction(aloneDetectorContainer->IsAlone());

	return pH->EndFunction();
}

int CScriptBind_GameAI::GetRangeState(IFunctionHandler* pH, ScriptHandle entityID, int rangeID)
{
	if (RangeContainer* rangeContainer = gGameAIEnv.rangeModule->GetRunningInstance((EntityId)entityID.n))
	{
		if (const RangeContainer::Range* range = rangeContainer->GetRange((RangeContainer::RangeID)rangeID))
			return pH->EndFunction(range->state);
	}

	return pH->EndFunction();	
}

int CScriptBind_GameAI::ChangeRange(IFunctionHandler* pH, ScriptHandle entityID, int rangeID, float distance)
{
	if (RangeContainer* rangeContainer = gGameAIEnv.rangeModule->GetRunningInstance((EntityId)entityID.n))
	{
		rangeContainer->ChangeRange((RangeContainer::RangeID)rangeID, distance);
	}

	return pH->EndFunction();
}

int CScriptBind_GameAI::RegisterObjectVisible(IFunctionHandler *pH, ScriptHandle entityID)
{
	const int paramCount = pH->GetParamCount();

	uint32 visibleObjectRule = eVOR_Default;
	int factionId = 0;
	if (paramCount > 1)
	{
		pH->GetParam(2, visibleObjectRule);

		if (paramCount > 2)
		{
			pH->GetParam(3, factionId);
		}
	}

	const bool bRegistered = g_pGame->GetGameAISystem()->GetVisibleObjectsHelper().RegisterObject((EntityId)entityID.n, factionId, visibleObjectRule);
	return pH->EndFunction(bRegistered);
}

int CScriptBind_GameAI::UnregisterObjectVisible(IFunctionHandler *pH, ScriptHandle entityID)
{
	const bool bUnregistered = g_pGame->GetGameAISystem()->GetVisibleObjectsHelper().UnregisterObject((EntityId)entityID.n);
	return pH->EndFunction(bUnregistered);
}

int CScriptBind_GameAI::AddObstacle(IFunctionHandler *pH, ScriptHandle heavyID, ScriptHandle objectID)
{
	gGameAIEnv.heavyModule->AddObstacle((EntityId)heavyID.n, (EntityId)objectID.n);
	return pH->EndFunction();
}

int CScriptBind_GameAI::SetObstacleProcessing(IFunctionHandler *pH, ScriptHandle heavyID, bool enabled)
{
	gGameAIEnv.heavyModule->SetObstacleProcessing((EntityId)heavyID.n, enabled);
	return pH->EndFunction();
}

int CScriptBind_GameAI::IsAISystemEnabled(IFunctionHandler *pH)
{
	bool enabled = gEnv->pAISystem && gEnv->pAISystem->IsEnabled();
	return pH->EndFunction(enabled);
}


// ===========================================================================
//	Set the scorcher friend-fire warning parameters.
//
//	Use this function to configure the scorcher friendly-fire warning instance.
//
//	In:			The function handler.
//	In:			The entity ID.
//	In:			How long to delay firing (>= 0.0) (in seconds).
//	In:			The distance in front of the scorcher entity where the sphere 
//				will be located (>= 0.0) (in meters).
//	In:			The radius of the sphere in which we should	search for friendly 
//				entities to send warning signal to (>= 0.0) (in meters).
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::SetScorchFriendlyFireWarningParams(
	IFunctionHandler* pH, ScriptHandle entityID, 
	const float firingDelay,
	const float sphereOffset, const float sphereRadius)
{
	if (ScorcherFriendlyFireWarningInstance* scorcherFFWarningInstance = 
		gGameAIEnv.scorcherFriendlyFireWarningModule->GetRunningInstance((EntityId)entityID.n))
	{
		scorcherFFWarningInstance->SetupWarning(firingDelay, sphereOffset, sphereRadius);
	}

	return pH->EndFunction();	
}

int CScriptBind_GameAI::RegisterScanSpot( IFunctionHandler* pH, ScriptHandle entityId )
{
	gGameAIEnv.droneModule->RegisterScanSpot((EntityId)entityId.n);
	return pH->EndFunction();
}

int CScriptBind_GameAI::GetTheBestAvailableScanSpot( IFunctionHandler* pH, ScriptHandle entityId )
{
	if(EntityId scanSpotId = gGameAIEnv.droneModule->GetTheBestAvailableScanSpot((EntityId)entityId.n))
	{
		IEntity* entity = gEnv->pEntitySystem->GetEntity(scanSpotId);
		return pH->EndFunction(entity->GetScriptTable());
	}

	return pH->EndFunction();
}

int CScriptBind_GameAI::AssignScanSpot(IFunctionHandler* pH, ScriptHandle droneEntityId, ScriptHandle scanSpotEntityId)
{
	return pH->EndFunction(gGameAIEnv.droneModule->AssignScanSpot((EntityId)droneEntityId.n, (EntityId)scanSpotEntityId.n));
}

int CScriptBind_GameAI::ScanSpotHasBeenScanned(IFunctionHandler* pH, ScriptHandle scanSpotEntityId)
{
	gGameAIEnv.droneModule->ScanSpotHasBeenScanned((EntityId)scanSpotEntityId.n);
	return pH->EndFunction();
}

int CScriptBind_GameAI::UnassignScanSpot( IFunctionHandler* pH, ScriptHandle entityId )
{
	gGameAIEnv.droneModule->UnassignScanSpot((EntityId)entityId.n);
	return pH->EndFunction();
}

int CScriptBind_GameAI::ScanSpotUnreachable( IFunctionHandler* pH, ScriptHandle entityId )
{
	gGameAIEnv.droneModule->ScanSpotUnreachable((EntityId)entityId.n);
	return pH->EndFunction();
}

// ===========================================================================
//	Set the resurrection module instance parameters.
//
//	Use this function to configure the parameters for the resurrection 
//	module instances.
//
//	In:		The function handler.
//	In:		The entity ID.
//	In:		A Lua table that contains the configuration parameters.
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::SetMastermindParams(
	IFunctionHandler* pH, ScriptHandle entityID, SmartScriptTable params)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		Mastermind::MastermindModuleInstanceConfig config;

#define MASTERMIND_PARAM(name) \
		if  (! (params->GetValue(#name, config.m_##name)) ) \
		{\
			CRY_ASSERT_MESSAGE(false, "Mastermind config parameter '" #name "' is missing!");\
		}

#define MASTERMIND_PARAM_STRING(name) \
		{\
			const char* tempString;\
			if  (! (params->GetValue(#name, tempString)) ) \
			{\
				CRY_ASSERT_MESSAGE(false, "Mastermind config parameter '" #name "' is missing!");\
			}\
			else\
			{\
				config.m_##name = tempString;\
			}\
		}

#define MASTERMIND_SUB_PARAM(name, subfield) \
		if  (! (params->GetValue(#name, config.subfield)) ) \
		{\
			CRY_ASSERT_MESSAGE(false, "Mastermind config parameter '" #name "' is missing!");\
		}

#define MASTERMIND_SUB_PARAM_STRING(name, subfield) \
		{\
			const char* tempString;\
			if  (! (params->GetValue(#name, tempString)) ) \
			{\
				CRY_ASSERT_MESSAGE(false, "Mastermind config parameter '" #name "' is missing!");\
			}\
			else\
			{\
				config.subfield = tempString;\
			}\
		}


		MASTERMIND_PARAM(SearchRadius);
		MASTERMIND_PARAM(ResurrectionRadius);
		MASTERMIND_PARAM_STRING(CorpseAvailableSignal);
		MASTERMIND_PARAM_STRING(CorpseUnavailableSignal);
		MASTERMIND_PARAM_STRING(RefillStationAvailableSignal);
		MASTERMIND_PARAM_STRING(RefillStationUnavailableSignal);
		MASTERMIND_PARAM(ShieldForwardOffset);
		MASTERMIND_PARAM(ShieldUpwardOffset);
		MASTERMIND_PARAM_STRING(HusksSpawnedSignal);
		MASTERMIND_PARAM_STRING(HusksAllDestroyedSignal);
		MASTERMIND_PARAM_STRING(ResurrectionSequenceLockSignal);
		MASTERMIND_PARAM_STRING(ResurrectionSequenceUnlockSignal);
		MASTERMIND_PARAM(EnemySpottedByHuskNotifyDelay);		
		MASTERMIND_PARAM(KamikazeDelay);
		MASTERMIND_PARAM(CallReinforcementsHuskAmountThreshold);		
		MASTERMIND_PARAM(ReplenisherStationHuskThreshold);
		MASTERMIND_PARAM_STRING(PreferFullHuskRefillSignal);
		MASTERMIND_PARAM_STRING(UnpreferFullHuskRefillSignal);
		MASTERMIND_PARAM(InitialFullRefillPreventionDelay);
		MASTERMIND_PARAM(ShieldRechargeInitialDelay);
		MASTERMIND_PARAM(ShieldRechargeDelay);
		MASTERMIND_PARAM(ShieldUsageDelay);
		MASTERMIND_PARAM(ShieldCollapsibleFlag);
		MASTERMIND_PARAM_STRING(ShieldEnabledSignal);
		MASTERMIND_PARAM_STRING(ShieldDisabledSignal);
		MASTERMIND_PARAM_STRING(ShieldAvailableSignal);
		MASTERMIND_PARAM_STRING(ShieldUnavailableSignal);
		MASTERMIND_PARAM_STRING(HuskReplenisherInvalidatedSignal);
		MASTERMIND_PARAM(HuskFormationOfsAngularVelocity);
		MASTERMIND_PARAM(HuskFormationDefAngularVelocity);
		MASTERMIND_PARAM_STRING(ThreatResponseDefaultHuskWeaponItem);
		MASTERMIND_PARAM_STRING(ThreatResponseRaisedFormationHuskWeaponItem);
		MASTERMIND_PARAM_STRING(HuskFireModeRapidFire);
		MASTERMIND_PARAM_STRING(HuskFireModeHeavyBlast);
		MASTERMIND_PARAM_STRING(HuskFireModeAttackOverWall);
		MASTERMIND_PARAM_STRING(PreferHuskKamikazeSignal);
		MASTERMIND_PARAM_STRING(UnpreferHuskKamikazeSignal);
		MASTERMIND_PARAM(DefaultThreatAssessmentResponseDelay);
		MASTERMIND_PARAM(CloakedThreatAssessmentResponseDelay);
		MASTERMIND_PARAM(MinAssessedThreatResponseDuration);
		MASTERMIND_PARAM_STRING(FormationPreferenceChangedSignal);
		MASTERMIND_PARAM_STRING(FormationPreferenceMatchedSignal);
		MASTERMIND_PARAM_STRING(PreferNormalHuskFormationSignal);
		MASTERMIND_PARAM_STRING(UnpreferNormalHuskFormationSignal);
		MASTERMIND_PARAM_STRING(PreferShieldHuskFormationSignal);
		MASTERMIND_PARAM_STRING(UnpreferShieldHuskFormationSignal);
		MASTERMIND_PARAM_STRING(PreferGuardHuskFormationSignal);
		MASTERMIND_PARAM_STRING(UnpreferGuardHuskFormationSignal);
		MASTERMIND_PARAM(HuskShieldFormationDamageReductionFactor);
		MASTERMIND_PARAM(AttackOverWallPredictionHaloOffsetZ);
		MASTERMIND_PARAM(AttackOverWallPredictionHaloRadius);
		MASTERMIND_PARAM(AttackOverWallPredictionHaloIntervals);
		MASTERMIND_PARAM(AttackOverWallPredictionHaloScanDistance);
		MASTERMIND_PARAM(AttackOverWallMinDuration);
		MASTERMIND_PARAM_STRING(AttackOverWallAllowedSignal);
		MASTERMIND_PARAM_STRING(AttackOverWallDisallowedSignal);
		MASTERMIND_PARAM(AttackOverWallVisibleRampUpDelay);
		MASTERMIND_PARAM(AttackOverWallHiddenRampDownDelay);
		MASTERMIND_PARAM(HuskAmountFromActorCorpse);
		MASTERMIND_PARAM(BuffRechargeDelay);
		MASTERMIND_PARAM(BuffDistance);
		MASTERMIND_PARAM(BuffDelayAfterLoosingAllHusks);
		MASTERMIND_PARAM(HuskTrailsOnlyDuringFluxFormation);
		MASTERMIND_PARAM_STRING(EffectNameEMPChargeUp);		
		MASTERMIND_PARAM_STRING(EffectNameEMPWave);
		MASTERMIND_PARAM_STRING(EffectNameChargingUpBuff);
		MASTERMIND_PARAM_STRING(EffectNameChargingUpBuffHands);
		MASTERMIND_SUB_PARAM_STRING(EffectNameCastingBetweenHandsAndBuffedEntities, m_LightningEffectCastingBetweenHandsAndBuffedEntities.m_EffectName);
		MASTERMIND_SUB_PARAM_STRING(MaterialNameCastingBetweenHandsAndBuffedEntities, m_LightningEffectCastingBetweenHandsAndBuffedEntities.m_MaterialName);
		MASTERMIND_SUB_PARAM(MinRestartDelayCastingBetweenHandsAndBuffedEntities, m_LightningEffectCastingBetweenHandsAndBuffedEntities.m_MinRestartDelay);
		MASTERMIND_SUB_PARAM(MaxRestartDelayCastingBetweenHandsAndBuffedEntities, m_LightningEffectCastingBetweenHandsAndBuffedEntities.m_MaxRestartDelay);
		MASTERMIND_PARAM_STRING(EffectNameCastingHands);		
		MASTERMIND_PARAM_STRING(EffectNameCoverCorpseToHideSwap);
		MASTERMIND_PARAM_STRING(EffectNameLiftingCorpse);
		MASTERMIND_PARAM_STRING(EffectNameDismemberCorpse);
		MASTERMIND_PARAM_STRING(EffectNameGibCorpseAndExtractHusks);
		MASTERMIND_PARAM_STRING(EffectNameHuskBirth);
		MASTERMIND_SUB_PARAM_STRING(EffectNameBetweenHandsAndHusksInCombat, m_LightningEffectBetweenHandsAndHusksInCombat.m_EffectName);
		MASTERMIND_SUB_PARAM_STRING(MaterialNameBetweenHandsAndHusksInCombat, m_LightningEffectBetweenHandsAndHusksInCombat.m_MaterialName);
		MASTERMIND_SUB_PARAM(MinRestartDelayBetweenHandsAndHusksInCombat, m_LightningEffectBetweenHandsAndHusksInCombat.m_MinRestartDelay);
		MASTERMIND_SUB_PARAM(MaxRestartDelayBetweenHandsAndHusksInCombat, m_LightningEffectBetweenHandsAndHusksInCombat.m_MaxRestartDelay);
		MASTERMIND_SUB_PARAM_STRING(EffectNameHeavyBlastBetweenHusks, m_LightningEffectHeavyBlastBetweenHusks.m_EffectName);
		MASTERMIND_SUB_PARAM_STRING(MaterialNameHeavyBlastBetweenHusks, m_LightningEffectHeavyBlastBetweenHusks.m_MaterialName);
		MASTERMIND_SUB_PARAM(MinRestartDelayHeavyBlastBetweenHusks, m_LightningEffectHeavyBlastBetweenHusks.m_MinRestartDelay);
		MASTERMIND_SUB_PARAM(MaxRestartDelayHeavyBlastBetweenHusks, m_LightningEffectHeavyBlastBetweenHusks.m_MaxRestartDelay);
		MASTERMIND_PARAM_STRING(EffectNameHeavyBlastHuskChargeUp);
		MASTERMIND_PARAM_STRING(EffectNameHeavyBlastCannotChargeHusk);
		MASTERMIND_PARAM_STRING(EffectNameHeavyBlastShot);
		MASTERMIND_SUB_PARAM_STRING(EffectNameResurrectionLink, m_LightningEffectResurrectionLink.m_EffectName);
		MASTERMIND_SUB_PARAM_STRING(MaterialNameResurrectionLink, m_LightningEffectResurrectionLink.m_MaterialName);
		MASTERMIND_SUB_PARAM(MinRestartDelayResurrectionLink, m_LightningEffectResurrectionLink.m_MinRestartDelay);
		MASTERMIND_SUB_PARAM(MaxRestartDelayResurrectionLink, m_LightningEffectResurrectionLink.m_MaxRestartDelay);
		MASTERMIND_PARAM_STRING(EffectNameResurrectionHand);
		MASTERMIND_PARAM_STRING(EffectNameHuskCombatHand);
		MASTERMIND_PARAM(BuffableCandidatesInFrontOffset)
		MASTERMIND_PARAM(BuffedEntitiesInFrontOffset)
		MASTERMIND_PARAM(StartBuffingCandidatesInFrontThreshold)
		MASTERMIND_PARAM(FollowBuffedTargetsInFrontThreshold)
		MASTERMIND_PARAM(ReinforcementPosMinOffset)
		MASTERMIND_PARAM(ReinforcementPosMaxOffset)
		MASTERMIND_PARAM_STRING(BuffEffectLinkDestinationJointName);
		MASTERMIND_PARAM(HuskClipPreventionRadius);
		MASTERMIND_PARAM(HuskClipPreventionMinHeight);
		MASTERMIND_PARAM(HuskReassignmentDurationNormalFormation);
		MASTERMIND_PARAM(HuskReassignmentDurationHeavyBlastFormation);
		MASTERMIND_PARAM(HuskReassignmentDurationGuardFormation);
		MASTERMIND_PARAM(HuskReassignmentDurationAttackOverWallFormation);
		MASTERMIND_PARAM(HuskReassignmentDurationAttackOverWallFormation);		
		MASTERMIND_PARAM(HuskReassignmentDelayWeakSpotGuardFormation);
		MASTERMIND_PARAM(HuskReassignmentDurationWeakSpotGuardFormation);
		MASTERMIND_PARAM_STRING(DirectedEMPHitType);
		MASTERMIND_PARAM(DirectedEMPPhysicalDamage);
		MASTERMIND_PARAM(HuskGuardWeakSpotRedistributionDamageTreshold);
		MASTERMIND_PARAM(HuskGuardWeakSpotRedistributionDelay);
		MASTERMIND_PARAM(FormationNormalRapidFireHuskBatchSize);
		MASTERMIND_PARAM(FormationNormalRapidFireInitialFireDelay);
		MASTERMIND_PARAM(FormationNormalRapidFireNextBatchDelay);
		MASTERMIND_PARAM(FormationNormalRapidFireHuskCycleFiringDuration);
		MASTERMIND_PARAM(FormationNormalRapidFireHuskCycleFiringDelay);
		MASTERMIND_PARAM(FormationNormalRapidFireMaxActivatedHusks);
		MASTERMIND_PARAM(FormationNormalRapidFireEnergizeDelayPerHusk);
		MASTERMIND_PARAM(FormationNormalHeavyBlastHuskBatchSize);
		MASTERMIND_PARAM(FormationNormalHeavyBlastInitialFireDelay);
		MASTERMIND_PARAM(FormationNormalHeavyBlastNextBatchDelay);
		MASTERMIND_PARAM(FormationNormalHeavyBlastHuskCycleFiringDuration);
		MASTERMIND_PARAM(FormationNormalHeavyBlastHuskCycleFiringDelay);
		MASTERMIND_PARAM(FormationNormalHeavyBlastReassignDelayUponCenterDestroyed);
		MASTERMIND_PARAM(FormationNormalHeavyBlastCenterHuskDamageReductionScale);
		MASTERMIND_PARAM(FormationAttackOverWallHuskBatchSize);
		MASTERMIND_PARAM(FormationAttackOverWallInitialFireDelay);
		MASTERMIND_PARAM(FormationAttackOverWallNextBatchDelay);
		MASTERMIND_PARAM(FormationAttackOverWallHuskCycleFiringDuration);
		MASTERMIND_PARAM(FormationAttackOverWallHuskCycleFiringDelay);

#undef MASTERMIND_PARAM
#undef MASTERMIND_PARAM_STRING
#undef MASTERMIND_SUB_PARAM
#undef MASTERMIND_SUB_PARAM_STRING

		instance->SetupMastermind(config);
	}
	return pH->EndFunction();	
}


// ===========================================================================
//	Find a resurrection entity for a Mastermind (nearest fallen entity).
//
//	In:		The function handler.
//	In:		The entity ID.
//	In:		The ID of the target selection mode (must be a 
//	        Mastermind_ResurrectionFilter_XXX value!)
//
//	Returns:	On success the Lua script table of an entity, otherwise 'nil'.
//
int CScriptBind_GameAI::FindMastermindResurrectEntity(
	IFunctionHandler* pH, ScriptHandle entityID, int selectionFilter)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		IEntity* ressurectEntity = instance->GetPreferredResurrectTargetEntity((Mastermind::ResurrectionFilter)selectionFilter);
		if (ressurectEntity != NULL)
		{
			return pH->EndFunction(ressurectEntity->GetScriptTable());
		}
	}

	return pH->EndFunction();
}


// ===========================================================================
//	Mastermind: Start resurrection sequence.
//
//	In:		The function handler.
//	In:		The entity ID.
//	In:		The resurrection mode (must be a Mastermind_ResurrectionModeXXX
//			value!)
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::StartMastermindResurrection(
	IFunctionHandler* pH, ScriptHandle entityID, const int resurrectionMode)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->StartResurrection((Mastermind::ResurrectionMode)resurrectionMode);
	}
	return pH->EndFunction();	
}


// ===========================================================================
//	Mastermind: Finalize resurrection sequence.
//
//	In:		The function handler.
//	In:		The entity ID.
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::FinalizeMastermindResurrection(IFunctionHandler* pH, ScriptHandle entityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->FinalizeResurrection();
	}
	return pH->EndFunction();	
}


// ===========================================================================
//	Mastermind: Abort resurrection sequence.
//
//	In:		The function handler.
//	In:		The entity ID.
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::AbortMastermindResurrection(IFunctionHandler* pH, ScriptHandle entityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->AbortResurrection();
	}
	return pH->EndFunction();	
}


//<<< spruit: deprecated
// ===========================================================================
//	Unregister a slave husk entity from the a mastermind entity.
//
//	In:		The function handler.
//	In:		The entity ID (of the slave husk).
//	In:		The entity ID of the mastermind.
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::GetControllingMastermindEntityIDForSlaveHusk(
	IFunctionHandler* pH, ScriptHandle entityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->FindInstanceToWhichHuskIsSlaved((EntityId)entityID.n);
	if (instance == NULL)
	{
		return pH->EndFunction(0);
	}
	return pH->EndFunction(instance->GetEntityID());	
}


// ===========================================================================
//	Select the husk formation for a mastermind entity.
//
//	In:		The function handler.
//	In:		The entity ID.
//	In:		The formation mode (must be a Mastermind_xxxxFormation value).
//	In:		The formation variation (must be a Mastermind_FormationVariationxxx value).
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::SelectMastermindFormationMode(
	IFunctionHandler* pH, ScriptHandle entityID,
	int formationMode, int formationVariation)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->SelectFormationMode((Mastermind::FormationMode)formationMode, (Mastermind::FormationVariation)formationVariation);
	}
	return pH->EndFunction();	
}


// ===========================================================================
//	Set the shield state for a mastermind entity.
//
//	In:		The function handler.
//	In:		The entity ID.
//	In:		True if the shield should be enabled; otherwise false.
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::SetMastermindShield(
	IFunctionHandler* pH, ScriptHandle entityID,
	bool enableFlag)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		if (enableFlag)
		{
			instance->EnableShield();
		}
		else
		{
			instance->DisableShield();
		}
	}
	return pH->EndFunction();
}


//<<<< TODO: deprecated (when the hardcoded husks go live).
// ===========================================================================
//	Notify the Mastermind that a target has been spotted.
//
//	In:		The function handler.
//	In:		The entity handle (should be a Husk entity).
//	In:		The entity ID of the Mastermind.
//	In:		The entity handle of the entity that was seen.
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::NotifyMastermindTargetSeen(
	IFunctionHandler* pH, ScriptHandle entityID,
	int mastermindEntityID,
	ScriptHandle seenEntityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)mastermindEntityID);	
	if (instance != NULL)
	{		
		instance->NotifySlaveHuskTargetSeen((EntityId)entityID.n, (EntityId)seenEntityID.n);
	}
	// Else: it is possible that the Mastermind already died (hit events seem to be buffered, 
	// see MastermindModuleInstance::ForcedKillActor()).
	return pH->EndFunction();
}


// ===========================================================================
//	Report a Husk Replenisher (Mastermind module will keep track of these).
//
//	In:		The function handler.
//	In:		The entity handle (this is the Husk Replenisher!)
//	In:		True if the entity should be registered; false if it should 
//			be unregistered (if needed).
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::MastermindHuskReplenisherTracking(
	IFunctionHandler* pH, 
	ScriptHandle entityID,
	bool availableFlag)
{
	if (availableFlag)
	{
		gGameAIEnv.mastermindModule->RegisterHuskReplenisher((EntityId)entityID.n);
	}
	else
	{
		gGameAIEnv.mastermindModule->UnregisterHuskReplenisher((EntityId)entityID.n);
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Send a number of Husks into a kamikaze attack.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//	In:		The amount of Husks to send into kamikaze (-1 will send all of them).
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::KamikazeMastermindHusks(
	IFunctionHandler* pH, ScriptHandle entityID, int husksAmount)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->SendHusksIntoKamikaze(husksAmount);
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Increase the 'keep body aligned to attack target' lock counter on a
//	Mastermind.
//
//	As long as the lock counter >0 then we will forcefully keep the Mastermind's
//	body aligned to its attack target.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::MastermindIncBodyAlignToTargetLock(
	IFunctionHandler* pH, ScriptHandle entityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->IncBodyAlignedToTargetLock();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Decrease the 'keep body aligned to attack target' lock counter on a
//	Mastermind.
//
//	As long as the lock counter >0 then we will forcefully keep the Mastermind's
//	body aligned to its attack target.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::MastermindDecBodyAlignToTargetLock(
	IFunctionHandler* pH, ScriptHandle entityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->DecBodyAlignedToTargetLock();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Query a Mastermind model instance what its current resurrection target is.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	On success the Lua script table of an entity, otherwise 'nil'.
//
int CScriptBind_GameAI::GetMastermindResurrectionTarget(
	IFunctionHandler* pH, ScriptHandle entityID)
{
	EntityId resultEntityID = (EntityId)0;
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		EntityId targetEntityID = instance->GetResurrectionTargetEntityID();
		IEntity* targetEntity = gEnv->pEntitySystem->GetEntity(targetEntityID);
		if (targetEntity != NULL)
		{
			return pH->EndFunction(targetEntity->GetScriptTable());
		}
	}
	return pH->EndFunction(resultEntityID);
}


// ===========================================================================
//	Notify a Mastermind module instance which resurrection target is 
//	currently selected.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//  In:		The entity ID of the target we are intending to resurrect (0 if none).
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::SetMastermindResurrectionTarget(
	IFunctionHandler* pH, ScriptHandle entityID, ScriptHandle resurrectTargetEntityID)
{
 	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		instance->SetResurrectionTargetEntityID((EntityId)resurrectTargetEntityID.n);
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Notify a Mastermind module instance that its resurrection target has 
//  been reset.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::ResetMastermindResurrectionTarget(
	IFunctionHandler* pH, ScriptHandle entityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		instance->ResetResurrectionTargetEntityID();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Query if an entity can be resurrected by the Mastermind right now.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//  In:		The entity ID of the target we are intending to resurrect (0 if none).
//
//	Returns:	True if the entity is within the range of the resurrection spell;
//				otherwise false.
//
int CScriptBind_GameAI::CanMastermindResurrectTargetNow(
	IFunctionHandler* pH, ScriptHandle entityID, ScriptHandle resurrectTargetEntityID)
{
	bool inRangeFlag = false;
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		// Note: later on we could extend this with visibility checks and such.
		inRangeFlag = instance->IsEntityWithinResurrectSpellRange((EntityId)resurrectTargetEntityID.n);
	}
	return pH->EndFunction(inRangeFlag);
}


// ===========================================================================
//	Notify a Mastermind that his reinforcements have been depleted.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default value.
//
int CScriptBind_GameAI::MastermindReinforcementsDepleted(
	IFunctionHandler* pH, ScriptHandle entityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		instance->NotifyReinforcementsDepleted();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	The Mastermind voluntarily stops requesting reinforcements.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default value.
//
int CScriptBind_GameAI::MastermindStopReqestingReinforcements(
	IFunctionHandler* pH, ScriptHandle entityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		instance->StopRequestingReinforcements();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Enable visual threat assessment on a Mastermind.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default value.
//
int CScriptBind_GameAI::MastermindEnableVisualThreatAssessment(
	IFunctionHandler* pH, ScriptHandle entityID)
{
   	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		instance->EnableVisualThreatAssessment();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Disable visual threat assessment on a Mastermind.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default value.
//
int CScriptBind_GameAI::MastermindDisableVisualThreatAssessment(
	IFunctionHandler* pH, ScriptHandle entityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		instance->DisableVisualThreatAssessment();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Mastermind is not allowed to change Husk formation mode now.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default value.
//
int CScriptBind_GameAI::MastermindHuskFormationLock(
	IFunctionHandler* pH, ScriptHandle entityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		instance->FormationModeLocked();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Mastermind is again allowed to change Husk formation mode now.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default value.
//
int CScriptBind_GameAI::MastermindHuskFormationUnlock(
	IFunctionHandler* pH, ScriptHandle entityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		instance->FormationModeUnlocked();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Increase the 'prevent body rotation' lock counter on a	Mastermind.
//
//	As long as the lock counter >0 then we will forcefully prevent the 
//  Mastermind's body from rotating.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::MastermindIncBodyRotationLock(
	IFunctionHandler* pH, ScriptHandle entityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->IncBodyRotationLock();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Decrease the 'prevent body rotation' lock counter on a	Mastermind.
//
//	As long as the lock counter >0 then we will forcefully prevent the 
//  Mastermind's body from rotating.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::MastermindDecBodyRotationLock(
	IFunctionHandler* pH, ScriptHandle entityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->DecBodyRotationLock();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Allow a Mastermind to attack over a wall.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::MastermindAllowAttackOverWall(
	IFunctionHandler* pH, ScriptHandle entityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->AllowAttackOverWall();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Disallow a Mastermind to attack over a wall.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::MastermindDisallowAttackOverWall(
	IFunctionHandler* pH, ScriptHandle entityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->DisallowAttackOverWall();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Start charging up for buffing a friendly target.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::MastermindStartChargingUpBuff(
	IFunctionHandler* pH, ScriptHandle entityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->StartChargingUpBuff();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	The buffing of a friendly target has been charged up and d can be applied.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::MastermindBuffChargedUp(
	IFunctionHandler* pH, ScriptHandle entityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->ApplyChargedUpBuff();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Stop buffing a friendly target (if needed).
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::MastermindStopBuffing(
	IFunctionHandler* pH, ScriptHandle entityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->StopBuffing();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Register an entity as buffable by a Mastermind.
//
//	In:		The function handler.
//	In:		The ID of the entity that should be registered as being buffable.
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::MastermindRegisterBuffableEntity(
	IFunctionHandler* pH, ScriptHandle entityID)
{
	gGameAIEnv.mastermindModule->RegisterBuffableEntity((EntityId)entityID.n);
	return pH->EndFunction();
}


// ===========================================================================
//	Unregister an entity as buffable by a Mastermind.
//
//	In:		The function handler.
//	In:		The ID of the entity that should be unregistered as being buffable.
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::MastermindUnregisterBuffableEntity(
	IFunctionHandler* pH, ScriptHandle entityID)
{
	gGameAIEnv.mastermindModule->UnregisterBuffableEntity((EntityId)entityID.n);
	return pH->EndFunction();
}


// DEPRECATED
// ===========================================================================
//	Notify the Mastermind module instance if the weak-spot is intentionally 
//	shown or not.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::MastermindWeakSpotRevealed(
	IFunctionHandler* pH, ScriptHandle entityID, bool revealedFlag)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		if (revealedFlag)
		{
			instance->WeakSpotRevealed();
		}
		else
		{
			instance->WeakSpotHidden();
		}		
	}
	return pH->EndFunction();
}


// DEPRECATED!
// ===========================================================================
//	Start charging the Mastermind's directed EMP.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::MastermindStartChargingDirectedEMP(
	IFunctionHandler* pH, ScriptHandle entityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->StartChargingDirectedEMP();
	}
	return pH->EndFunction();
}


// DEPRECATED!
// ===========================================================================
//	Cancel charging the Mastermind's directed EMP.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::MastermindCancelChargingDirectedEMP(
	IFunctionHandler* pH, ScriptHandle entityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->CancelChargingDirectedEMP();
	}
	return pH->EndFunction();
}


// DEPRECATED!
// ===========================================================================
//	Let a Mastermind fire a charged-up directed EMP.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::MastermindFireChargedDirectedEMP(
	IFunctionHandler* pH, ScriptHandle entityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->FireChargedDirectedEMP();
	}
	return pH->EndFunction();
}


// Deprecated!
// ===========================================================================
//	Set the Mastermind's directed EMP guess offset (where to fire at).
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//	In:		The 'guessed' direction offset (< 0.0f = left, 0.0f = dead center, > 0.0f = right).
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::MastermindDirectedEMPGuessOffset(
	IFunctionHandler* pH, ScriptHandle entityID, float guessOffset)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->SetDirectedEMPGuessOffset(guessOffset);
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Get the amount of husks as a uniform scale value.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code. The Lua value returned: The amount of 
//				husks in the range of [0.0f .. 1.0f] (with 0.0f	= empty, 
//				1.0f = full).
//
int CScriptBind_GameAI::GetMastermindHuskAmountScale(
	IFunctionHandler* pH, ScriptHandle entityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{	
		return pH->EndFunction(instance->GetHuskAmountScale());
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Query if a position is valid to 'guard' a Mastermind.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//	In:		The entity ID of the guard.
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::IsValidPositionToGuardMastermind(
	IFunctionHandler* pH, ScriptHandle mastermindEntityID, ScriptHandle guardEntityID)
{
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)mastermindEntityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->IsValidReinforcementEntityGuardPosition((EntityId)guardEntityID.n);
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Get a position for a reinforcement entity to guard a Mastermind.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//	In:		The entity ID of the guard.
//
//	Returns:	A default result code (a world-space position will be returned
//				via the Lua function).
//
int CScriptBind_GameAI::GetPositionToGuardMastermind(
	IFunctionHandler* pH, ScriptHandle mastermindEntityID, ScriptHandle guardEntityID)
{
	Vec3 guardPos(ZERO);
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)mastermindEntityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		if (instance->RetrieveGuardPositionForEntity((EntityId)guardEntityID.n, &guardPos))
		{
			return pH->EndFunction(guardPos);
		}
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Get the amount of Husks that are still in a Mastermind's formation.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code (the husk amount will be returned
//				via the Lua function).
//
int CScriptBind_GameAI::GetMastermindHusksInFormationAmount(IFunctionHandler* pH, ScriptHandle entityID)
{	
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		return pH->EndFunction(instance->GetHusksInFormationAmount());
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Mastermind Husk energizing: Start charging up the Mastermind's hands.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code (void in Lua).
//
int CScriptBind_GameAI::MastermindEnergizeHands(IFunctionHandler* pH, ScriptHandle entityID)
{	
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->EnergizeHands();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Mastermind Husk energizing: Transfer energy from the hands to the Husks.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code (void in Lua).
//
int CScriptBind_GameAI::MastermindTransferEnergyFromHandsIntoHusks(IFunctionHandler* pH, ScriptHandle entityID)
{	
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->TransferEnergyFromHandsIntoHusks();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Mastermind Husk energizing: Energize the Husks.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code (void in Lua).
//
int CScriptBind_GameAI::MastermindEnergizeHusks(IFunctionHandler* pH, ScriptHandle entityID)
{	
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->EnergizeHusks();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Mastermind Husk energizing: Energize between the husks during the heavy-blast 
//	charge up intro.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code (void in Lua).
//
int CScriptBind_GameAI::MastermindEnergizeBetweenHuskHeavyBlast(IFunctionHandler* pH, ScriptHandle entityID)
{	
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->EnergizeBetweenHuskHeavyBlast();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Allow the Mastermind's Husk formation to open fire.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code (void in Lua).
//
int CScriptBind_GameAI::MastermindHuskFormationOpenFire(IFunctionHandler* pH, ScriptHandle entityID)
{	
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->HuskFormationOpenFire();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Tell the Mastermind's Husk formation to hold their fire.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code (void in Lua).
//
int CScriptBind_GameAI::MastermindHuskFormationHoldFire(IFunctionHandler* pH, ScriptHandle entityID)
{	
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->HuskFormationHoldFire();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Event: A Mastermind has taken damage.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//	In:		The amount of damage that was taken (>= 0.0f).
//
//	Returns:	A default result code (void in Lua).
//
int CScriptBind_GameAI::OnMastermindDamageTaken(IFunctionHandler* pH, ScriptHandle entityID, const float damage)
{	
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->OnDamageTaken(damage);
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Set the Mastermind combat phase.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//	In:		The combat phase (must be a Mastermind_xxxxCombatPhase value).
//
//	Returns:	A default result code (void in Lua).
//
int CScriptBind_GameAI::SetMastermindCombatPhase(
	IFunctionHandler* pH, ScriptHandle entityID, const int combatPhaseID)
{	
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{		
		instance->SetCombatPhase((Mastermind::CombatPhaseID)combatPhaseID);
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Set Mastermind husk related properties.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//	In:		The amount of Husks to have after a resurrection (>= 1).
//	In:		If the amount of Husks reaches this threshold or lower, the
//          Mastermind will discarding them all by sending them into kamikaze
//          (>= 0).
//
//	Returns:	A default result code.
//
int CScriptBind_GameAI::SetMastermindHuskUsageConfig(
	IFunctionHandler* pH, ScriptHandle entityID, 	
	const int huskResurrectionAmount,
	const int discardHuskThreshold)
{	
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{	
		Mastermind::MastermindInstanceHuskUsageConfig huskUsageConfig;

		assert(huskResurrectionAmount > 0);
		assert(discardHuskThreshold >= 0);
		
		huskUsageConfig.m_HuskResurrectionAmount = huskResurrectionAmount;
		huskUsageConfig.m_FullKamikazeHuskAmountThreshold = discardHuskThreshold;

		instance->SetHuskUsageConfig(huskUsageConfig);
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Get the amount of living Husks the Mastermind currently has.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code (in Lua: the number of living husks (>= 0)).
//
int CScriptBind_GameAI::GetMastermindHusksAmount(IFunctionHandler* pH, ScriptHandle entityID)
{	
	int husksAmount = 0;
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		husksAmount = instance->GetHusksAmount();
	}
	return pH->EndFunction(husksAmount);
}


// ===========================================================================
//	Get the amount of living Husks the Mastermind currently has.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//	In:		The weapon trigger (must be a Mastermind_WeaponTriggerXXX value!)
//
//	Returns:	A default result code (void in Lua).
//
int CScriptBind_GameAI::TriggerMastermindWeapon(
	IFunctionHandler* pH, ScriptHandle entityID, const int weaponTrigger)
{	
	int husksAmount = 0;
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		instance->TriggerWeapon((Mastermind::WeaponTrigger)weaponTrigger);
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Query if the Mastermind can perform a specific attack.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//	In:		The attack ID (must be a Mastermind_AttackIDXXX value).
//
//	Returns:	A default result code (in Lua: true if the attack can be 
//				performed, false if not, nil if the Mastermind ID is invalid).
//
int CScriptBind_GameAI::CanMastermindPerformAttack(
	IFunctionHandler* pH, ScriptHandle entityID, const int attackID)
{	
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		return pH->EndFunction(instance->CanPerformAttack((Mastermind::AttackID)attackID));		
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Start a Mastermind formation attack animation.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//	In:		The attack ID (must be a Mastermind_AttackIDXXX value).
//
//	Returns:	A default result code (in Lua: void).
//
int CScriptBind_GameAI::StartMastermindFormationAttackAnimation(
	IFunctionHandler* pH, ScriptHandle entityID, const int attackID)
{	
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		instance->StartFormationAttackAnimation((Mastermind::AttackID)attackID);
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Stop a Mastermind formation attack animation (if needed).
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//	In:		The attack ID (must be a Mastermind_AttackIDXXX value).
//
//	Returns:	A default result code (in Lua: void).
//
int CScriptBind_GameAI::StopMastermindFormationAttackAnimation(
	IFunctionHandler* pH, ScriptHandle entityID, const int attackID)
{	
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		instance->StopFormationAttackAnimation((Mastermind::AttackID)attackID);
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Start the Mastermind mind-game with the player.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code (in Lua: void).
//
int CScriptBind_GameAI::StartMastermindMindGame(
	IFunctionHandler* pH, ScriptHandle entityID)
{	
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		instance->StartMindGame();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Stop the Mastermind mind-game hand linking effect.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code (in Lua: void).
//
int CScriptBind_GameAI::MastermindStopMindGameHandLinkEffect(
	IFunctionHandler* pH, ScriptHandle entityID)
{	
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		instance->StopMindGameHandLinkEffect();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	End the Mastermind mind-game with the player.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code (in Lua: void).
//
int CScriptBind_GameAI::EndMastermindMindGame(
	IFunctionHandler* pH, ScriptHandle entityID)
{	
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		instance->EndMindGame();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Enable/disable the plaeyr's hands discharge energy effect on the Mastermind.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//	In:		True to enable; false to disable.
//
//	Returns:	A default result code (in Lua: void).
//
int CScriptBind_GameAI::EnablePlayerHandsDischargeBeamEffectOnMastermind(
	IFunctionHandler* pH, ScriptHandle entityID, const bool enableFlag)
{	
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		instance->EnablePlayerHandsDischargeBeamEffect(enableFlag);
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Enable/disable the rendering of the energy link that shows the player 
//	sapping energy from the Mastermind.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//	In:		True to enable; false to disable.
//
//	Returns:	A default result code (in Lua: void).
//
int CScriptBind_GameAI::EnablePlayerHandsSappingEnergyEffectOnMastermind(
	IFunctionHandler* pH, ScriptHandle entityID, const bool enableFlag)
{	
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		instance->EnablePlayerHandsSappingEnergyEffect(enableFlag);
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Enable/disable the rendering of the tractor-beam between the player and 
//	the Mastermind.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//	In:		True to enable; false to disable.
//
//	Returns:	A default result code (in Lua: void).
//
int CScriptBind_GameAI::EnablePlayerTractorBeamLinkFromMastermind(
	IFunctionHandler* pH, ScriptHandle entityID, const bool enableFlag)
{	
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		instance->EnablePlayerTractorBeamEffect(enableFlag);
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Stop all energizing effects on the Mastermind.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code (in Lua: void).
//
int CScriptBind_GameAI::MastermindStopAllEnergizeEffects(
	IFunctionHandler* pH, ScriptHandle entityID)
{	
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		instance->StopAllEnergizeEffects();
	}
	return pH->EndFunction();
}


// ===========================================================================
//	Get a random entity that is a candidate for buffing by the Mastermind.
//
//	In:		The function handler.
//	In:		The entity ID (of the Mastermind).
//
//	Returns:	A default result code (in Lua: void if no candidate available; 
//              otherwise the entity table of the candidate).
//
int CScriptBind_GameAI::GetRandomMastermindBuffingCandidateEntity(
	IFunctionHandler* pH, ScriptHandle entityID)
{	
	Mastermind::MastermindModuleInstance* instance = gGameAIEnv.mastermindModule->GetRunningInstance((EntityId)entityID.n);
	assert(instance != NULL);
	if (instance != NULL)
	{
		const EntityId candidateEntityID = instance->GetRandomBuffingCandidateEntity();		
		IEntity* candidateEntity = gEnv->pEntitySystem->GetEntity(candidateEntityID);
		if (candidateEntity != NULL)
		{
			IScriptTable* scriptTable = candidateEntity->GetScriptTable();
			if (scriptTable != NULL)
			{
				return pH->EndFunction(scriptTable);
			}
		}
	}
	return pH->EndFunction();
}


/* 
	Squad Manager	
*/
int CScriptBind_GameAI::RegisterEntityForAISquadManager(IFunctionHandler* pH, ScriptHandle entityID)
{
	EntityId entID = static_cast<EntityId>(entityID.n);
	if(entID)
	{
		g_pGame->GetGameAISystem()->GetAISquadManager().RegisterAgent(entID);
	}

	return pH->EndFunction();
}

int CScriptBind_GameAI::RemoveEntityForAISquadManager(IFunctionHandler* pH, ScriptHandle entityID)
{
	EntityId entID = static_cast<EntityId>(entityID.n);
	if(entID)
	{
		g_pGame->GetGameAISystem()->GetAISquadManager().UnregisterAgent(entID);
	}

	return pH->EndFunction();
}

int CScriptBind_GameAI::GetSquadId(IFunctionHandler* pH, ScriptHandle entityId)
{
	AISquadManager& squadManager = g_pGame->GetGameAISystem()->GetAISquadManager();

	const SquadId squadId = squadManager.GetSquadIdForAgent(static_cast<SquadId>(entityId.n));

	if (squadId!=UnknownSquadId)
		return pH->EndFunction(squadId);
	else
		return pH->EndFunction(); // lua expects a nil for invalid squad value
}

int CScriptBind_GameAI::GetSquadMembers(IFunctionHandler* pH, int squadId)
{
	// Query the squad manager for the entity id's of all members of the squad

	AISquadManager& squadManager = g_pGame->GetGameAISystem()->GetAISquadManager();
	AISquadManager::MemberIDArray memberIDs;
	squadManager.GetSquadMembers(squadId, memberIDs);

	// Go through all members and construct a table where
	//   key = entity ID
	//   value = entity script table

	SmartScriptTable memberTable(m_pSS);

	AISquadManager::MemberIDArray::const_iterator it = memberIDs.begin();
	AISquadManager::MemberIDArray::const_iterator end = memberIDs.end();

	for (; it != end; ++it)
	{
		const EntityId id = *it;

		if (IEntity* entity = gEnv->pEntitySystem->GetEntity(id))
		{
			memberTable->SetAt(id, entity->GetScriptTable());
		}
	}

	return pH->EndFunction(memberTable);
}

int CScriptBind_GameAI::GetAveragePositionOfSquadScopeUsers(IFunctionHandler* pH, ScriptHandle entityIdHandle, const char* squadScopeName)
{
	AISquadManager& squadManager = g_pGame->GetGameAISystem()->GetAISquadManager();

	const EntityId entityId = static_cast<EntityId>(entityIdHandle.n);
	const SquadId squadId = squadManager.GetSquadIdForAgent(entityId);
	const SquadScopeID squadScopeID(squadScopeName);

	AISquadManager::MemberIDArray memberIDs;
	squadManager.GetSquadMembersInScope(squadId, squadScopeID, memberIDs);

	// Calculate the average position of all the members
	AISquadManager::MemberIDArray::const_iterator it = memberIDs.begin();
	AISquadManager::MemberIDArray::const_iterator end = memberIDs.end();

	Vec3 averagePosition(ZERO);
	float count = 0.0f;

	for (; it != end; ++it)
	{
		const EntityId id = *it;

		if (IEntity* entity = gEnv->pEntitySystem->GetEntity(id))
		{
			averagePosition += entity->GetWorldPos();
			count += 1.0f;
		}
	}

	if (count > 0.0f)
		averagePosition /= count;
	else
		averagePosition.zero();

	return pH->EndFunction(averagePosition);
}

int CScriptBind_GameAI::GetSquadScopeUserCount(IFunctionHandler* pH, ScriptHandle entityIdHandle, const char* squadScopeName)
{
	AISquadManager& squadManager = g_pGame->GetGameAISystem()->GetAISquadManager();

	const EntityId entityId = static_cast<EntityId>(entityIdHandle.n);
	const SquadId squadId = squadManager.GetSquadIdForAgent(entityId);
	const SquadScopeID squadScopeID(squadScopeName);

	AISquadManager::MemberIDArray memberIDs;
	squadManager.GetSquadMembersInScope(squadId, squadScopeID, memberIDs);

	return pH->EndFunction(static_cast<uint32>(memberIDs.size()));
}

 int CScriptBind_GameAI::DroneScanHitPlayer(IFunctionHandler* pH)
 {
 	SHUDEvent hudEvent(eHUDEvent_OnDroneScanHit);
 	CHUDEventDispatcher::CallEvent(hudEvent);
 
 	return pH->EndFunction();
 }
 
 int CScriptBind_GameAI::DroneDistanceToPlayerUpdate(IFunctionHandler* pH, ScriptHandle entityId)
 {
 	IActor* playerActor = gEnv->pGame->GetIGameFramework()->GetClientActor();
 	IF_UNLIKELY(!playerActor)
	{
		return pH->EndFunction();
	}

 	IEntity* playerEntity = playerActor->GetEntity();
	IF_UNLIKELY(!playerEntity)
	{
		return pH->EndFunction();
	}

	EntityId droneEntityId = static_cast<EntityId>(entityId.n);
	IEntity* droneEntity = gEnv->pEntitySystem->GetEntity(droneEntityId);
	float droneDistanceToPlayerSq = playerEntity->GetWorldPos().GetSquaredDistance(droneEntity->GetWorldPos());
 
 	SHUDEvent hudEvent(eHUDEvent_OnDroneDistanceUpdate);
	hudEvent.AddData(SHUDEventData(static_cast<int>(droneEntityId)));
 	hudEvent.AddData(SHUDEventData(droneDistanceToPlayerSq));
 	CHUDEventDispatcher::CallEvent(hudEvent);
 
 	return pH->EndFunction();
 }
 
 int CScriptBind_GameAI::SetDroneTrackingState(IFunctionHandler* pH, ScriptHandle entityId, bool state)
 {
 	SHUDEvent hudEvent(eHUDEvent_OnDroneTrackingStateUpdate);
	hudEvent.AddData(SHUDEventData(static_cast<int>(entityId.n)));
 	hudEvent.AddData(SHUDEventData(state));
 	CHUDEventDispatcher::CallEvent(hudEvent);
 
 	return pH->EndFunction();
 }


 // ============================================================================
 //	Query if an actor entity is swimming underwater.
 //
 //	In:		The function handler (NULL is invalid!)
 //	In:		The script handle of the target entity.
 //
 //	Returns:	A default result code (in Lua: true if swimming underwater; 
 //	            otherwise false).
 //
 int CScriptBind_GameAI::IsSwimmingUnderwater(IFunctionHandler* pH, ScriptHandle entityID)
 {	
	 bool swimmingUnderwaterFlag = false;

	 CActor *pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor((EntityId)entityID.n));
	 if (pActor != NULL)
	 {
		 swimmingUnderwaterFlag = (pActor->IsSwimming() && pActor->IsHeadUnderWater());
	 }

	 return pH->EndFunction(swimmingUnderwaterFlag);
 }
