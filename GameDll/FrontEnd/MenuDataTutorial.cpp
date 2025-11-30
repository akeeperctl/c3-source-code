#include "StdAfx.h"
#include "MenuDataTutorial.h"

#include <GameXmlParamReader.h>

//////////////////////////////////////////////////////////////////////////


STutorialCompletionData CMenuDataTutorial::s_tutorialCompletionData;



CMenuDataTutorial::CMenuDataTutorial()
	: m_index(-1)
{
}



CMenuDataTutorial::~CMenuDataTutorial()
{
}



void CMenuDataTutorial::Initialize(const XmlNodeRef paramNode)
{
	CMenuButton::Initialize(paramNode);
	if(paramNode)
	{
		paramNode->getAttr("index", m_index);
	}
}



void CMenuDataTutorial::Announce(IFlashPlayer* pPlayer)
{
	if(m_index>0)
	{
		SetDisabled(s_tutorialCompletionData.m_tutorialSections[m_index-1] == eTutorialSectionState_Disabled);
	}
	CMenuButton::Announce(pPlayer);
}


//////////////////////////////////////////////////////////////////////////