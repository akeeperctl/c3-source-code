#include "StdAfx.h"
#include "DroneScanModule.h"
#include <VisionMapTypes.h>
#include "GameCVars.h"

DroneScanInstance::DroneScanInstance()
: m_fov(25.0f)
, m_range(15.0f)
{
}

void DroneScanInstance::Update( float frameTime )
{
	Agent agent(m_entityID);
	IAIActorProxy* proxy = agent.GetAIActor()->GetProxy();

	IVisionMap& visionMap = *gEnv->pAISystem->GetVisionMap();

	SAIBodyInfo bodyInfo; 
	proxy->QueryBodyInfo(bodyInfo);

	ObserverParams observerParams;
	observerParams.eyePosition = bodyInfo.vEyePos;
	observerParams.eyeDirection = bodyInfo.GetEyeDir();

	visionMap.ObserverChanged(m_visionID, observerParams, eChangedPosition | eChangedOrientation);

#ifndef _RELEASE
	if (g_pGameCVars->ai_DebugDrone == 1)
		DebugDraw(observerParams);
#endif
}

void DroneScanInstance::VisionChanged( const VisionID& observerID, const ObserverParams& observerParams, const VisionID& observableID, const ObservableParams& observableParams, bool visible )
{
	if(visible)
	{
		static ICVar* ignorePlayer = gEnv->pConsole->GetCVar("ai_IgnorePlayer");
		if (ignorePlayer && ignorePlayer->GetIVal() == 1)
		{
			IActor *actor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(observableParams.entityId);
			if(actor && actor->IsPlayer())
				return;
		}

		Agent agent(m_entityID);
		IAISignalExtraData* data = gEnv->pAISystem->CreateSignalExtraData();
		data->nID = observableParams.entityId;
		SendSignal("OnScanDetect", data);
	}
}

void DroneScanInstance::ReadParams()
{
	if (IEntity* entity = gEnv->pEntitySystem->GetEntity(m_entityID))
	{
		SmartScriptTable scanTable;
		IScriptTable* entityTable = entity->GetScriptTable();

		if (entityTable != NULL && entityTable->GetValue("Scan", scanTable))
		{
			scanTable->GetValue("FOV", m_fov);
			scanTable->GetValue("Range", m_range);
		}
	}
}

#ifndef _RELEASE
void DroneScanInstance::DebugDraw( ObserverParams &observerParams )
{
	IRenderAuxGeom * pAux = gEnv->pRenderer->GetIRenderAuxGeom();

	static const int flags3D = e_Mode3D | e_AlphaBlended | e_FillModeSolid | e_CullModeBack | e_DepthWriteOn | e_DepthTestOn;
	pAux->SetRenderFlags( flags3D );

	float coneHeight = m_range;
	float coneRadius = tanf(DEG2RAD(m_fov)) * m_range;
	const ColorF color(0.0f, 1.0f, 0.0f, 0.8f);
	Vec3 coneBasePos = observerParams.eyePosition + (observerParams.eyeDirection.normalize() * coneHeight);

	pAux->DrawCone(coneBasePos, observerParams.eyePosition - coneBasePos, coneRadius, coneHeight, color);
}
#endif

void DroneScanModule::InitializeInstance( const InstanceInitContext<DroneScanInstance>& context )
{
	DroneScanInstance& instance = context.instance;

	instance.Init(context.entityID);
	instance.ReadParams();

	Agent agent(context.entityID);
	IVisionMap& visionMap = *gEnv->pAISystem->GetVisionMap();
	instance.m_visionID = visionMap.CreateVisionID(agent.GetName());

	ObserverParams observerParams;
	observerParams.entityId = context.entityID;
	observerParams.typeMask = General | AliveAgent | Player;
	// TODO : Properly get the vision faction mask for this AIActor :
	observerParams.factionsToObserveMask = ~0ul^(1 << agent.GetFactionID());
	observerParams.sightRange = instance.m_range;
	observerParams.fovCos = cosf(DEG2RAD(instance.m_fov));
	observerParams.callback = functor(*this, &DroneScanModule::VisionChanged);

	visionMap.RegisterObserver(instance.m_visionID, observerParams);
}

void DroneScanModule::DeinitializeInstance( InstanceID instanceID )
{
	DroneScanInstance* instance = GetInstanceFromID(instanceID);

	if (instance->m_visionID)
	{
		IVisionMap& visionMap = *gEnv->pAISystem->GetVisionMap();
		visionMap.UnregisterObserver(instance->m_visionID);
		instance->m_visionID = VisionID();
	}
}

void DroneScanModule::VisionChanged( const VisionID& observerID, const ObserverParams& observerParams, const VisionID& observableID, const ObservableParams& observableParams, bool visible )
{
	if (DroneScanInstance* instance = GetRunningInstance(observerParams.entityId))
		instance->VisionChanged(observerID, observerParams, observableID, observableParams, visible);
}