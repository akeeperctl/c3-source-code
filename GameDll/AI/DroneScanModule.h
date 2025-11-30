#pragma 

#ifndef DroneScanModule_h__
#define DroneScanModule_h__

#include "GameAIHelpers.h"
#include <IVisionMap.h>

#include "Agent.h"

class DroneScanInstance : public CGameAIInstanceBase
{
	friend class DroneScanModule;

public:
	DroneScanInstance();
	void Update(float frameTime);
	void VisionChanged(const VisionID& observerID, const ObserverParams& observerParams, const VisionID& observableID, const ObservableParams& observableParams, bool visible);

private:
	void ReadParams();;
	void DebugDraw( ObserverParams &observerParams );

	VisionID m_visionID;
	float m_fov;
	float m_range;
};

class DroneScanModule : public AIModuleWithInstanceUpdate<DroneScanModule, DroneScanInstance, 16, 8>
{
public:
	virtual void InitializeInstance(const InstanceInitContext<DroneScanInstance>& context);
	virtual void DeinitializeInstance(InstanceID instanceID);

	void VisionChanged(const VisionID& observerID, const ObserverParams& observerParams, const VisionID& observableID, const ObservableParams& observableParams, bool visible);
	virtual const char* GetName() const { return "DroneScanModule"; }
};

#endif // DroneScanModule_h__