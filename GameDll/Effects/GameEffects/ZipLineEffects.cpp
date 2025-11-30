#include "StdAfx.h"
#include "ZipLineEffects.h"
#include "Effects/GameEffects/ParameterGameEffect.h"

#include "IItemSystem.h" 

REGISTER_DATA_CALLBACKS(CZipLineEffects::LoadStaticData, CZipLineEffects::ReleaseStaticData, CZipLineEffects::ReloadStaticData, ZipLineEffectData);

struct SZipLineGameEffectData
{
	SZipLineGameEffectData()
		: focusRangeFactor (1.5f)
		, blurAmount(0.6f)
	{

	}

	float		focusRangeFactor;
	float		blurAmount;
};

static SZipLineGameEffectData s_zipLineGEData;

void CZipLineEffects::LoadStaticData(IItemParamsNode* pRootNode)
{
	const IItemParamsNode* pEffectNode = pRootNode->GetChild("ZipLineEffects");

	if(pEffectNode)
	{
		const IItemParamsNode* pParamsNode = pEffectNode->GetChild("params");
		if(pParamsNode)
		{
			pParamsNode->GetAttribute("focusRangeFactor", s_zipLineGEData.focusRangeFactor);
			pParamsNode->GetAttribute("blurAmount", s_zipLineGEData.blurAmount);
		}
	}
}

void CZipLineEffects::ReloadStaticData(IItemParamsNode* pRootNode)
{
	ReleaseStaticData();
	LoadStaticData(pRootNode);
}

void CZipLineEffects::ReleaseStaticData()
{

}

CZipLineEffects::CZipLineEffects()
	: m_initialFocusDistance(100.0f)
	, m_currentFocusDistance(100.0f)
{

}

CZipLineEffects::~CZipLineEffects()
{

}

void CZipLineEffects::SetActive( bool isActive )
{
	BaseEffectClass::SetActive(isActive);

	if(!isActive)
	{
		gEnv->p3DEngine->SetPostEffectParam("Dof_Active", 0.0f);
	}
}

void CZipLineEffects::Update( float frameTime )
{
	gEnv->p3DEngine->SetPostEffectParam("Dof_Active", 1.0f);
	gEnv->p3DEngine->SetPostEffectParam("Dof_FocusDistance", m_currentFocusDistance);
	gEnv->p3DEngine->SetPostEffectParam("Dof_FocusRange", m_initialFocusDistance * s_zipLineGEData.focusRangeFactor);
	gEnv->p3DEngine->SetPostEffectParam("Dof_BlurAmount", s_zipLineGEData.blurAmount);
}

const char* CZipLineEffects::GetName( ) const
{
	return "ZipLineEffects";
}

void CZipLineEffects::GetMemoryUsage( ICrySizer *pSizer ) const
{
	pSizer->AddObject(this, sizeof(*this));
}

