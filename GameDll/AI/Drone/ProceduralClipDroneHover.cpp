#include "StdAfx.h"
#include "ProceduralContextDroneHover.h"
 
#include <ICryMannequin.h>
#include <CryExtension/CryCreateClassInstance.h>

class ProceduralClipDroneHover
	: public TProceduralContextualClip< ProceduralContextDroneHover, DroneHoverParams >
{
public:
	virtual void OnEnter( float blendTimeSeconds, float duration, const DroneHoverParams& params )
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

REGISTER_PROCEDURAL_CLIP(ProceduralClipDroneHover, "DroneHover");
