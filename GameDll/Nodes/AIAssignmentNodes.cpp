#include "StdAfx.h"
#include "AIAssignmentNodes.h"

//////////////////////////////////////////////////////////////////////////

void AssignmentFlowNodeBase::DispatchAssignment( Assignment assignment, IEntity* entity)
{
	assert(entity);
	SmartScriptTable entityScript = entity->GetScriptTable();
	Script::CallMethod(entityScript, "SetAssignment", assignment.type, assignment.data);
}

void AssignmentFlowNodeBase::ProcessEvent( EFlowEvent event, SActivationInfo* pActInfo )
{
	if(!pActInfo->pEntity)
		return;

	if(event == eFE_Activate && IsPortActive(pActInfo, GetSetPortNumber()))
	{
		DispatchAssignment(SpecifyAssignment(pActInfo), pActInfo->pEntity);
	}
}

//////////////////////////////////////////////////////////////////////////

void ClearAssignmentFlowNode::GetConfiguration( SFlowNodeConfig& config )
{
	static const SInputPortConfig inputPortConfig[] = 
	{
		InputPortConfig_Void("Set"),
		{0}
	};

	config.pInputPorts = inputPortConfig;
	config.sDescription = _HELP("Removes the active assignment. Usable by: All");
	config.nFlags |= EFLN_TARGET_ENTITY;
	config.SetCategory(EFLN_APPROVED);
}

Assignment ClearAssignmentFlowNode::SpecifyAssignment( SActivationInfo* pActInfo )
{
	return Assignment(Assignment::NoAssignment, NULL);
}

//////////////////////////////////////////////////////////////////////////

void DefendAreaAssignmentFlowNode::GetConfiguration( SFlowNodeConfig& config )
{
	static const SInputPortConfig inputPortConfig[] = 
	{
		InputPortConfig_Void("Set"),
		InputPortConfig<Vec3>("Position"),
		InputPortConfig<int>("Radius", 15),
		{0}
	};

	config.pInputPorts = inputPortConfig;
	config.sDescription = _HELP("Assigns the entity/wave to defend an area. With this assignment, the agents will try to remain inside the specified perimeter and will not advance towards the targets. Usable by: Human, Grunt, Heavy");
	config.nFlags |= EFLN_TARGET_ENTITY;
	config.SetCategory(EFLN_APPROVED);
}

Assignment DefendAreaAssignmentFlowNode::SpecifyAssignment( SActivationInfo* pActInfo )
{
	SmartScriptTable data(gEnv->pScriptSystem);
	data->SetValue("position", GetPortVec3(pActInfo, InputPort_Position));
	data->SetValue("radius", GetPortInt(pActInfo, InputPort_Radius));
	return Assignment(Assignment::DefendArea, data);
}

//////////////////////////////////////////////////////////////////////////

void HoldPositionAssignmentFlowNode::GetConfiguration( SFlowNodeConfig& config )
{
	static const SInputPortConfig inputPortConfig[] = 
	{
		InputPortConfig_Void("Set"),
		InputPortConfig<Vec3>("Position"),
		InputPortConfig<int>("Radius", 3),
		InputPortConfig<Vec3>("Direction"),
		InputPortConfig<bool>("UseCover", true),
		{0}
	};

	config.pInputPorts = inputPortConfig;
	config.sDescription = _HELP("Assigns the entity/wave to stay in a specific position. Usable by: Human, Grunt, Heavy");
	config.nFlags |= EFLN_TARGET_ENTITY;
	config.SetCategory(EFLN_APPROVED);
}

Assignment HoldPositionAssignmentFlowNode::SpecifyAssignment( SActivationInfo* pActInfo )
{
	SmartScriptTable data(gEnv->pScriptSystem);
	data->SetValue("position", GetPortVec3(pActInfo, InputPort_Position));
	data->SetValue("radius", GetPortInt(pActInfo, InputPort_Radius));
	data->SetValue("direction", GetPortVec3(pActInfo, InputPort_Direction));
	data->SetValue("useCover", GetPortBool(pActInfo, InputPort_UseCover));
	return Assignment(Assignment::HoldPosition, data);
}

//////////////////////////////////////////////////////////////////////////

void CombatMoveAssignmentFlowNode::GetConfiguration( SFlowNodeConfig& config )
{
	static const SInputPortConfig inputPortConfig[] = 
	{
		InputPortConfig_Void("Set"),
		InputPortConfig<Vec3>("Position"),
		InputPortConfig<bool>("UseCover", true),
		{0}
	};

	config.pInputPorts = inputPortConfig;
	config.sDescription = _HELP("Assigns the entity/wave to relocate and keep engaging the targets at the same time. The assignment will end when the agent reaches the destination. Usable by: Human, Grunt");
	config.nFlags |= EFLN_TARGET_ENTITY;
	config.SetCategory(EFLN_APPROVED);
}

Assignment CombatMoveAssignmentFlowNode::SpecifyAssignment( SActivationInfo* pActInfo )
{
	SmartScriptTable data(gEnv->pScriptSystem);
	data->SetValue("position", GetPortVec3(pActInfo, InputPort_Position));
	data->SetValue("useCover", GetPortBool(pActInfo, InputPort_UseCover));
	return Assignment(Assignment::CombatMove, data);
}

//////////////////////////////////////////////////////////////////////////

void ScanSpotAssignmentFlowNode::GetConfiguration( SFlowNodeConfig& config )
{
	static const SInputPortConfig inputPortConfig[] = 
	{
		InputPortConfig_Void("Set"),
		InputPortConfig<EntityId>("ScanSpotEntityId", 0, _HELP("EntityId of the ScanSpot to be scanned.")),
		{0}
	};

	config.pInputPorts = inputPortConfig;
	config.sDescription = _HELP("Assigns the entity/wave to perform a scan on the ScanSpot entity. Usable by: Drone");
	config.nFlags |= EFLN_TARGET_ENTITY;
	config.SetCategory(EFLN_APPROVED);
}

Assignment ScanSpotAssignmentFlowNode::SpecifyAssignment( SActivationInfo* pActInfo )
{
	SmartScriptTable data(gEnv->pScriptSystem);
	data->SetValue("scanSpotEntityId", ScriptHandle(GetPortEntityId(pActInfo, InputPort_ScanSpotEntityId)));
	return Assignment(Assignment::ScanSpot, data);
}

//////////////////////////////////////////////////////////////////////////

void GuardMastermindAssignmentFlowNode::GetConfiguration( SFlowNodeConfig& config )
{
	static const SInputPortConfig inputPortConfig[] = 
	{
		InputPortConfig_Void("Set"),
		InputPortConfig<EntityId>("MastermindEntityId", 0, _HELP("EntityId of the Mastermind that is to be guarded.")),
		{0}
	};

	config.pInputPorts = inputPortConfig;
	config.sDescription = _HELP(
		"Assigns the entity/wave to guard a Mastermind AI entity. With this "
		"assignment, the agents will try to remain positioned between the "
		"player and the Mastermind and support him while fighting the player. "
		"Usable by: Grunt");
	config.nFlags |= EFLN_TARGET_ENTITY;
	config.SetCategory(EFLN_APPROVED);
}

Assignment GuardMastermindAssignmentFlowNode::SpecifyAssignment( SActivationInfo* pActInfo )
{
	SmartScriptTable data(gEnv->pScriptSystem);
	data->SetValue("mastermindEntityID", ScriptHandle(GetPortEntityId(pActInfo, InputPort_MastermindEntityId)));
	return Assignment(Assignment::GuardMastermind, data);
}

//////////////////////////////////////////////////////////////////////////

void ScorchSpotAssignmentFlowNode::GetConfiguration( SFlowNodeConfig& config )
{
	static const SInputPortConfig inputPortConfig[] = 
	{
		InputPortConfig_Void("Set"),
		InputPortConfig<EntityId>("scorchSpotEntityID", 0, _HELP("EntityId that indicates the position and direction of the scorching.")),
		InputPortConfig<int>("aimOffset", 10, _HELP("How far we should adjust the Scorcher's aim forwards (>= 0)")),
		InputPortConfig<int>("firingPattern", 0, _HELP("0 = Straight ahead, 1 = Randomly forwards")),
		{0}
	};

	config.pInputPorts = inputPortConfig;
	config.sDescription = _HELP(
		"Assigns the entity to perform a scorch from the entity position and its direction."
		"Usable by: Scorcher");
	config.nFlags |= EFLN_TARGET_ENTITY;
	config.SetCategory(EFLN_APPROVED);
}

Assignment ScorchSpotAssignmentFlowNode::SpecifyAssignment( SActivationInfo* pActInfo )
{
	SmartScriptTable data(gEnv->pScriptSystem);
	data->SetValue("scorchSpotEntityID", ScriptHandle(GetPortEntityId(pActInfo, InputPort_ScorchSpotEntityId)));
	data->SetValue("aimOffset", GetPortInt(pActInfo, InputPort_AimOffset));
	data->SetValue("firingPattern", GetPortInt(pActInfo, InputPort_FiringPattern));
	return Assignment(Assignment::ScorchSpot, data);
}

//////////////////////////////////////////////////////////////////////////

void StalkerAggressive::GetConfiguration( SFlowNodeConfig& config )
{
	static const SInputPortConfig inputPortConfig[] = 
	{
		InputPortConfig_Void("Set"),
		{0}
	};

	config.pInputPorts = inputPortConfig;
	config.sDescription = _HELP(
		"Makes the Stalkers more aggressive by skipping the check for target reachability before starting to search.");
	config.nFlags |= EFLN_TARGET_ENTITY;
	config.SetCategory(EFLN_APPROVED);
}

Assignment StalkerAggressive::SpecifyAssignment( SActivationInfo* pActInfo )
{
	SmartScriptTable data(gEnv->pScriptSystem);
	return Assignment(Assignment::StalkerAggressive, data);
}

//////////////////////////////////////////////////////////////////////////

void PsychoCombatAllowed::GetConfiguration( SFlowNodeConfig& config )
{
	static const SInputPortConfig inputPortConfig[] = 
	{
		InputPortConfig_Void("Set"),
		{0}
	};

	config.pInputPorts = inputPortConfig;
	config.sDescription = _HELP(
		"Allows Phsyco to enter into a combat state.");
	config.nFlags |= EFLN_TARGET_ENTITY;
	config.SetCategory(EFLN_APPROVED);
}

Assignment PsychoCombatAllowed::SpecifyAssignment( SActivationInfo* pActInfo )
{
	SmartScriptTable data(gEnv->pScriptSystem);
	return Assignment(Assignment::PsychoCombatAllowed, data);
}


REGISTER_FLOW_NODE("AIAssignments:Clear", ClearAssignmentFlowNode);
REGISTER_FLOW_NODE("AIAssignments:DefendArea", DefendAreaAssignmentFlowNode);
REGISTER_FLOW_NODE("AIAssignments:HoldPosition", HoldPositionAssignmentFlowNode);
REGISTER_FLOW_NODE("AIAssignments:CombatMove", CombatMoveAssignmentFlowNode);
REGISTER_FLOW_NODE("AIAssignments:ScanSpot", ScanSpotAssignmentFlowNode);
REGISTER_FLOW_NODE("AIAssignments:GuardMastermind", GuardMastermindAssignmentFlowNode);
REGISTER_FLOW_NODE("AIAssignments:ScorchSpot", ScorchSpotAssignmentFlowNode);
REGISTER_FLOW_NODE("AIAssignments:PsychoCombatAllowed", PsychoCombatAllowed);
REGISTER_FLOW_NODE("AIAssignments:StalkerAggressive", StalkerAggressive);