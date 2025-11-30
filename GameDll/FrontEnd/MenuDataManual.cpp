#include "StdAfx.h"

#include "FrontEnd/MenuDataManual.h"
#include "FrontEnd/FrontEndDefines.h"

#include "IFlashPlayer.h"

//////////////////////////////////////////////////////////////////////////


CMenuDigitalManual::CMenuDigitalManual()
	: m_numPages(0)
{

}



CMenuDigitalManual::~CMenuDigitalManual()
{

}



void CMenuDigitalManual::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		paramNode->getAttr("pages", m_numPages);
	}
}



void CMenuDigitalManual::Announce(IFlashPlayer* pPlayer)
{
	CMenuObject::Announce(pPlayer);
	pPlayer->Advance(0.0f);
	IFlashVariableObject* root = NULL;
	FE_FLASHVAROBJ_REG( pPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, root );


	ILocalizationManager* pLocaMgr = gEnv->pSystem->GetLocalizationManager();
	CryFixedStringT<512> path;
	CryFixedStringT<256> localizationPath("img://");
//	localizationPath.append(pLocaMgr->GetLanguage());
//	localizationPath.append("/");
	CryFixedStringT<128> tmpLoca = PathUtil::GetLocalizationFolder().c_str();
	tmpLoca.replace("\\", "/");
	localizationPath.append(tmpLoca.c_str());
	localizationPath.append("digitalmanual/");
	SFlashVarValue args[2] = {0, 0};

	for(size_t i=0; i<m_numPages; ++i)
	{
		path.Format("%spage%d.dds", localizationPath.c_str(), i);
		root->Invoke1("LoadTexture", path.c_str());
	}
	FE_FLASHOBJ_SAFERELEASE(root);
}



void CMenuDigitalManual::Close()
{
	CMenuObject::Close();
}


//////////////////////////////////////////////////////////////////////////
