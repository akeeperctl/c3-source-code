#ifndef __MENURENDER3DMODELMGR_MENUOBJECT_H__
#define __MENURENDER3DMODELMGR_MENUOBJECT_H__

// Includes
#include "FrontEnd/MenuData.h"
#include "FrontEnd/Menu3dModels/MenuRender3DModelMgr.h"

// Forward declares
class CMenuRender3DModelMgr;

//==================================================================================================
// Name: CMenuRender3DModelMgrMenuObject
// Desc: Menu object to handle data for 3d model manager
// Author: James Chilvers
//==================================================================================================
class CMenuRender3DModelMgrMenuObject : public CMenuObject
{
public:
		CMenuRender3DModelMgrMenuObject();
		virtual ~CMenuRender3DModelMgrMenuObject();

		// CMenuObject
		virtual void Initialize(const XmlNodeRef pParamNode);
		virtual void Announce(IFlashPlayer* pPlayer);
		virtual void Close();
		// ~CMenuObject

private:

	void InitializeModelData(const XmlNodeRef pModelsNode);
	void InitializeScene(const XmlNodeRef pSceneNode);

	PodArray<CMenuRender3DModelMgr::SModelData>			m_modelArray;
	CMenuRender3DModelMgr::SSceneSettings						m_sceneSettings;
	CMenuRender3DModelMgr*													m_pRender3DModelMgr;
};//------------------------------------------------------------------------------------------------

#endif
