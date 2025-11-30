#include "StdAfx.h"
#include "MessageFlash_PSkillAssessment.h"
#include "HUD/HUD.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDUtils.h"
#include <IFlashPlayer.h>

//----------------------------------------------------------------------------------------------

SMessageFlash_PSkillAssessment::SMessageFlash_PSkillAssessment()
: m_pAssessmentHeading(NULL)
, m_pAssessmentBody(NULL)
, m_pRoot(NULL)
, m_visible(-1)
{
	//...
}

SMessageFlash_PSkillAssessment::~SMessageFlash_PSkillAssessment()
{
	// ...
};

void SMessageFlash_PSkillAssessment::Init(IHUDAsset* pAsset, const char* root)
{
	//if(doGoto)
	//{
	//	IFlashVariableObject* tmp = NULL;
	//	HUD_FLASHVAROBJ_REG( pAsset, string().Format("%s.AssessHolder", root).c_str(), tmp);
	//	//tmp->GotoAndStop(19);
	//	//pAsset->Update(0.0f);
	//	HUD_FLASHOBJ_SAFERELEASE(tmp);
	//}

	// Not in flash at the moment
	//HUD_FLASHVAROBJ_REG( pAsset, string().Format("%s.AssessHolder.content.AssessmentHeading", root).c_str(), m_pAssessmentHeading );
	//HUD_FLASHVAROBJ_REG( pAsset, string().Format("%s.AssessHolder.content.AssessmentBody", root).c_str(), m_pAssessmentBody );
}

void SMessageFlash_PSkillAssessment::PreDelete()
{
	// Not in flash at the moment
	//HUD_FLASHOBJ_SAFERELEASE(m_pAssessmentHeading);
	//HUD_FLASHOBJ_SAFERELEASE(m_pAssessmentBody);
};

void SMessageFlash_PSkillAssessment::UpdateFlash()
{
	m_pAssessmentHeading->SetText(m_assessmentHeading.c_str());
	m_pAssessmentBody->SetText( string().Format("%s\n%s\n%s\n%s", m_description1.c_str(), m_description2.c_str(), m_description3.c_str(), m_description4.c_str()).c_str());
}

void SMessageFlash_PSkillAssessment::Update(float frameTime)
{
	MPMESSAGESDEBUG("SPSkill - assessment=%s; description=%s", m_assessmentHeading.c_str(), m_description1.c_str());
}

void SMessageFlash_PSkillAssessment::SetVisible(const bool show)
{
	//m_visible=show;
	//m_pRoot->SetVisible(show);
}

void SMessageFlash_PSkillAssessment::SetData(const IMessageData* messageData)
{
	// TODO :???
}

void SMessageFlash_PSkillAssessment::SetDataSkillAssessment( const char* assessmentHeading, const int xpPoints, const char* desciption )
{
	m_assessmentHeading = assessmentHeading;
	CRY_TODO( 23, 07, 2010, "Localise XP");
	m_description1.Format( "%s%dXP", (xpPoints < 0 ? "" : "+"), xpPoints);
	m_description2 = desciption;
	UpdateFlash();
}

void SMessageFlash_PSkillAssessment::CopyData(const SMessageFlash_PSkillAssessment *inFrom)
{
	m_assessmentHeading = inFrom->m_assessmentHeading;
	m_description1 = inFrom->m_description1;
	m_description2 = inFrom->m_description2;
	m_description3 = inFrom->m_description3;
	m_description4 = inFrom->m_description4;
}
