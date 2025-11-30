#include "StdAfx.h"
#include "ProceduralContextDroneBank.h"
 
#include <ICryMannequin.h>
#include <CryExtension/CryCreateClassInstance.h>

class ProceduralClipDroneBank
	: public TProceduralContextualClip< ProceduralContextDroneBank, DroneBankParams >
{
public:
	virtual void OnEnter( float blendTimeSeconds, float duration, const DroneBankParams& params )
	{
		m_context->SetParams(params, blendTimeSeconds);
	}

 	virtual void Update( float timePassed )
 	{
 	}

	virtual void OnExit( float blendTimeSeconds )
	{
		m_context->ResetToDefaultParams(blendTimeSeconds);
	}
};

REGISTER_PROCEDURAL_CLIP(ProceduralClipDroneBank, "DroneBank");
