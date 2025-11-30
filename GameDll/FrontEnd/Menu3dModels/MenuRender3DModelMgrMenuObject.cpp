//==================================================================================================
// Name: CMenuRender3DModelMgrMenuObject
// Desc: Menu object to handle data for 3d model manager
// Author: James Chilvers
//==================================================================================================

// Includes
#include "StdAfx.h"
#include "MenuRender3DModelMgrMenuObject.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "GameXmlParamReader.h"

//--------------------------------------------------------------------------------------------------
// Name: CMenuRender3DModelMgrMenuObject
// Desc: Constructor
//--------------------------------------------------------------------------------------------------
CMenuRender3DModelMgrMenuObject::CMenuRender3DModelMgrMenuObject()
{
	m_pRender3DModelMgr = NULL;
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ~CMenuRender3DModelMgrMenuObject
// Desc: Destructor
//--------------------------------------------------------------------------------------------------
CMenuRender3DModelMgrMenuObject::~CMenuRender3DModelMgrMenuObject()
{
	stl::free_container(m_modelArray);
	stl::free_container(m_sceneSettings.lights);
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: Initialize
// Desc: Initializes menu object
//--------------------------------------------------------------------------------------------------
void CMenuRender3DModelMgrMenuObject::Initialize(const XmlNodeRef pParamNode)
{
	if(pParamNode)
	{
		CGameXmlParamReader xmlParamReader(pParamNode);
		InitializeModelData(xmlParamReader.FindFilteredChild("models"));
		InitializeScene(xmlParamReader.FindFilteredChild("scene"));
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: InitializeModelData
// Desc: Initializes model data
//--------------------------------------------------------------------------------------------------
void CMenuRender3DModelMgrMenuObject::InitializeModelData(const XmlNodeRef pModelsNode)
{
	if(pModelsNode)
	{
		const int modelCount = pModelsNode->getChildCount();
		m_modelArray.resize(modelCount);

		// Cache data for each model
		for(int i=0; i<modelCount; i++)
		{
			const XmlNodeRef pModelNode = pModelsNode->getChild(i);
			if(pModelNode)
			{
				CGameXmlParamReader xmlParamReader(pModelNode);
				CMenuRender3DModelMgr::SModelData& modelData = m_modelArray[i];

				modelData.name = pModelNode->getAttr("name");
				modelData.filename = pModelNode->getAttr("filename");
				modelData.materialOverrideFilename = pModelNode->getAttr("materialOverride");

				const XmlNodeRef pOrientationNode = xmlParamReader.FindFilteredChild("orientation");
				if(pOrientationNode)
				{
					Vec3 rot(ZERO);
					pOrientationNode->getAttr("rot",rot);
					modelData.rot.Set(rot.x,rot.y,rot.z);

					pOrientationNode->getAttr("rot2",rot);
					modelData.secondRot.Set(rot.x,rot.y,rot.z);

					pOrientationNode->getAttr("userRotScale",modelData.userRotScale);
					pOrientationNode->getAttr("posOffset",modelData.posOffset);
					pOrientationNode->getAttr("posOffset2",modelData.posSecondOffset);
					pOrientationNode->getAttr("scale",modelData.scale);
					pOrientationNode->getAttr("scale2",modelData.secondScale);
				}

				const XmlNodeRef pSilhouetteNode = xmlParamReader.FindFilteredChild("silhouette");
				if(pSilhouetteNode)
				{
					pSilhouetteNode->getAttr("color",modelData.silhouetteColor);
				}

				const XmlNodeRef pAnimNode = xmlParamReader.FindFilteredChild("animation");
				if(pAnimNode)
				{
					modelData.animName = pAnimNode->getAttr("name");
					pAnimNode->getAttr("speed",modelData.animSpeed);
				}

				const XmlNodeRef pAttachNode = xmlParamReader.FindFilteredChild("attachment");
				if(pAttachNode)
				{
					modelData.attachmentParent = pAttachNode->getAttr("parent");
					modelData.attachmentLocation = pAttachNode->getAttr("location");
				}

				const XmlNodeRef pScreenAreaNode = xmlParamReader.FindFilteredChild("screenRect");
				if(pScreenAreaNode)
				{
					pScreenAreaNode->getAttr("x1",modelData.screenRect[0]);
					pScreenAreaNode->getAttr("y1",modelData.screenRect[1]);
					pScreenAreaNode->getAttr("x2",modelData.screenRect[2]);
					pScreenAreaNode->getAttr("y2",modelData.screenRect[3]);
				}
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: InitializeScene
// Desc: Initializes scene data
//--------------------------------------------------------------------------------------------------
void CMenuRender3DModelMgrMenuObject::InitializeScene(const XmlNodeRef pSceneNode)
{
	if(pSceneNode)
	{
		CGameXmlParamReader xmlSceneParamReader(pSceneNode);

		pSceneNode->getAttr("fadeInSpeed",m_sceneSettings.fadeInSpeed);
		pSceneNode->getAttr("fovScale",m_sceneSettings.fovScale);
		pSceneNode->getAttr("flashEdgeFadeScale",m_sceneSettings.flashEdgeFadeScale);

		const XmlNodeRef pAmbientLightNode = xmlSceneParamReader.FindFilteredChild("ambientLight");
		if(pAmbientLightNode)
		{
			Vec3 ambientLightColor(ZERO);
			pAmbientLightNode->getAttr("color",ambientLightColor);
			m_sceneSettings.ambientLight.x = ambientLightColor.x;
			m_sceneSettings.ambientLight.y = ambientLightColor.y;
			m_sceneSettings.ambientLight.z = ambientLightColor.z;
			pAmbientLightNode->getAttr("alpha",m_sceneSettings.ambientLight.w);
		}

		const XmlNodeRef pLightsNode = xmlSceneParamReader.FindFilteredChild("lights");
		if(pLightsNode)
		{
			const int lightCount = pLightsNode->getChildCount();
			m_sceneSettings.lights.resize(lightCount);

			// Cache data for each model
			for(int i=0; i<lightCount; i++)
			{
				const XmlNodeRef pLightNode = pLightsNode->getChild(i);
				if(pLightNode)
				{
					CMenuRender3DModelMgr::SLightData& lightData = m_sceneSettings.lights[i];
					pLightNode->getAttr("pos",lightData.pos);
					pLightNode->getAttr("color",lightData.color);
					pLightNode->getAttr("specular",lightData.specular);
					pLightNode->getAttr("radius",lightData.radius);
				}
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: Announce
// Desc: Receives announcements
//--------------------------------------------------------------------------------------------------
void CMenuRender3DModelMgrMenuObject::Announce(IFlashPlayer* pPlayer)
{
	// Create and initialize render 3d model manager
	m_pRender3DModelMgr = new CMenuRender3DModelMgr();

	if(m_pRender3DModelMgr)
	{
		m_pRender3DModelMgr->SetSceneSettings(m_sceneSettings);
		m_pRender3DModelMgr->AddModelData(m_modelArray);
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: Close
// Desc: Closes menu object
//--------------------------------------------------------------------------------------------------
void CMenuRender3DModelMgrMenuObject::Close()
{
	bool bInGameMenu = false;
	if(g_pGame)
	{
		CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
		if(pFlashFrontEnd)
		{
			bInGameMenu = pFlashFrontEnd->IsMenuActive(CFlashFrontEnd::eFlM_IngameMenu);
		}
	}

	// If in-game menu then turn on immediate delete of model mgr
	const bool bModelMgrImmediateDelete = bInGameMenu;
	
	// If we're in the in-game menu then defer turning off post effect when we release the model mgr,
	// so when the flash fades out it doesn't render garbage
	const bool bModelMgrTurnOffPostEffect = !bInGameMenu;

	// Release model mgr
	CMenuRender3DModelMgr::Release(bModelMgrImmediateDelete,bModelMgrTurnOffPostEffect);
}//-------------------------------------------------------------------------------------------------
