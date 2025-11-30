
#include "StdAfx.h"

#include "FrontEndScreenFader.h"

//////////////////////////////////////////////////////////////////////////

CFrontEndScreenFader::CFrontEndScreenFader() : 
	m_fCurrentFadeTime(0.f),
	m_fTotalFadeTime(0.f), 
	m_fStartAlpha(0.f), 
	m_fEndAlpha(0.f), 
	m_bActive(false)
{

}

CFrontEndScreenFader::~CFrontEndScreenFader()
{
}

void CFrontEndScreenFader::StartFade(
		const float fTotalFadeTime, const float fStartAlpha, const float fEndAlpha)
{
	m_fTotalFadeTime = fTotalFadeTime;
	m_fEndAlpha = fEndAlpha;
	m_fStartAlpha = fStartAlpha;
	m_fCurrentFadeTime = 0.0f;

	m_bActive = true;
}

void CFrontEndScreenFader::Update(const float frameTime)
{
	if (!m_bActive)
		return;

	float fTime = m_fCurrentFadeTime + frameTime;

	if (gEnv->pRenderer)
	{
		float ratio =  fTime * __fres(m_fTotalFadeTime);
		if(ratio < 0.f) ratio = 0.f;
		if(ratio > 1.f) 
		{
			ratio = 1.f;
			m_bActive = false;
		}

		const float fAlpha = LERP(m_fStartAlpha, m_fEndAlpha, ratio);

		gEnv->pRenderer->SetState(GS_BLSRC_SRCALPHA|GS_BLDST_ONEMINUSSRCALPHA|GS_NODEPTHTEST);
		gEnv->pRenderer->Draw2dImage(0, 0, 800, 600, -1, 0.0f,0.0f,1.0f,1.0f,	0.f,
			0.0f, 0.0f, 0.0f, fAlpha,0.f); 
	}

	m_fCurrentFadeTime = fTime;
}

//////////////////////////////////////////////////////////////////////////
