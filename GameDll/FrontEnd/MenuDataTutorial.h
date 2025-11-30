#ifndef __MENU_DATA_TUTORIAL_H___
#define __MENU_DATA_TUTORIAL_H___
#pragma once

#include "FrontEnd/MenuData.h"


#define NUM_TUTORIAL_SECTIONS 20


//////////////////////////////////////////////////////////////////////////

enum ETutorialEventType
{
	eTutorialEventType_Jump = 0,
	eTutorialEventType_RefreshFromData,
};

enum ETutorialSectionState
{
	eTutorialSectionState_Disabled = 0,
	eTutorialSectionState_Finished,
	eTutorialSectionState_Unfinished,
};

struct STutorialCompletionData
{
	ETutorialSectionState	m_tutorialSections[NUM_TUTORIAL_SECTIONS];
	int		m_currentTutorialSection;
};


class CMenuDataTutorial: public CMenuButton
{

public:

	CMenuDataTutorial();
	virtual ~CMenuDataTutorial(void);

	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);

	static STutorialCompletionData& GetCompletionData() { return s_tutorialCompletionData; }

private:

	static STutorialCompletionData s_tutorialCompletionData;
	int m_index;

};
#endif //__MENU_DATA_TUTORIAL_H___