#ifndef __HUD_TRAJECTORY_H__
#define __HUD_TRAJECTORY_H__

#include "HUD/Objects/HUDObject.h"

class CThrow;

//-----------------------------------------------------------------------------------------------------

class CHUD_Trajectory : public CHUDObject, CGame::IRenderSceneListener
{
	DECLARE_TYPE(CHUD_Trajectory, CHUDObject);

public:

	enum DirtyFlags
	{
		eDF_None							= 0,
		eDF_Render						= BIT(0),
		eDF_All								= 0xFFFF
	};

	CHUD_Trajectory();
	virtual ~CHUD_Trajectory();

	virtual void Init();
	virtual void PreDelete();

	virtual void OnHUDEvent(const SHUDEvent& event);
	virtual void Update(float frameTime);

	//CGame::IRenderSceneListener
	virtual void OnRenderScene(const SRenderingPassInfo &passInfo);
	//~CGame::IRenderSceneListener

#if !defined(_RELEASE)
	static void CmdDebugOutput(IConsoleCmdArgs *pArgs);
#endif

private:

#if !defined(_RELEASE)
	static int									s_debugOutput;
	static CryFixedStringT<128>	s_debugOutputPath;
#endif

	IMaterial*				SOFT(m_pMaterial);

	SVF_P3F_C4B_T2F*	SOFT(m_pVertexBuffer);

	SPipTangents*			SOFT(m_pTangentBuffer);

	float							SOFT(m_trajectoryTime);
	float							SOFT(m_projectileLifeTime);

	int								SOFT(m_iVertexBufferSize);
	int								SOFT(m_currentNumVertices);
	int								SOFT(m_currentNumIndices);

	uint16*						SOFT(m_pIndexBuffer);

	CThrow*						SOFT(m_pFireMode);

	bool							SOFT(m_showTrajectory);
	uint8							SOFT(m_dirty);

};

#endif

