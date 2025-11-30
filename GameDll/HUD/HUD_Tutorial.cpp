#include "StdAfx.h"
#include "HUD_Tutorial.h"
#include "HUD/HUDDefines.h"
#include "HUD/IHUDAsset.h"
#include "FrontEnd/MenuDataTutorial.h"


//////////////////////////////////////////////////////////////////////////

CHUD_Tutorial::CHUD_Tutorial()
: m_pOjectRoot(NULL)
{
}



CHUD_Tutorial::~CHUD_Tutorial()
{
}



void CHUD_Tutorial::Init()
{
	IHUDAsset* pAsset = GetAsset("transmissions");
	HUD_FLASHVAROBJ_REG( pAsset, "TutorialBox", m_pOjectRoot);

	CryFixedStringT<16> formatStr;
	for (int i = 0; i < NUM_TUTORIAL_HUDSECTIONS; i++)
	{
		SSectionElement& sectionElement = m_sectionElements[i];
		formatStr.Format("TutorialBox.Section%d", i);
		IFlashVariableObject* pSectionObject = NULL;
		HUD_FLASHVAROBJ_REG( pAsset, formatStr.c_str(), pSectionObject);
		sectionElement.m_pSectionObject = pSectionObject;

		formatStr += ".Active";
		IFlashVariableObject* pActiveObject = NULL;
		HUD_FLASHVAROBJ_REG( pAsset, formatStr.c_str(), pActiveObject);
		sectionElement.m_pActiveObject = pActiveObject;

	}
}



void CHUD_Tutorial::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_pOjectRoot);

	for (int i = 0; i < NUM_TUTORIAL_HUDSECTIONS; i++)
	{
		SSectionElement& sectionElement = m_sectionElements[i];
		HUD_FLASHOBJ_SAFERELEASE(sectionElement.m_pSectionObject);
		HUD_FLASHOBJ_SAFERELEASE(sectionElement.m_pActiveObject);
	}
}



void CHUD_Tutorial::OnHUDEvent(const SHUDEvent& event)
{
	switch (event.eventType)
	{
	case eHUDEvent_OnTutorialEvent:
		{
			const ETutorialEventType eventType = (ETutorialEventType)event.GetData(0).GetInt();
			if (eventType == eTutorialEventType_RefreshFromData)
			{
				const STutorialCompletionData& data = CMenuDataTutorial::GetCompletionData();

				CRY_ASSERT(NUM_TUTORIAL_HUDSECTIONS < NUM_TUTORIAL_SECTIONS);

				const char* szStateName;
				for (int i = 0; i < NUM_TUTORIAL_HUDSECTIONS; i++)
				{
					const ETutorialSectionState sectionState = data.m_tutorialSections[i];
					SSectionElement& sectionElement = m_sectionElements[i];

					if (sectionState == eTutorialSectionState_Finished)
					{
						szStateName = "finished";
					}
					else if (sectionState == eTutorialSectionState_Unfinished)
					{
						szStateName = "unfinished";
					}
					else
					{
						szStateName = "disabled";
					}

					sectionElement.m_pSectionObject->GotoAndStop(szStateName);

					if (data.m_currentTutorialSection == i)
					{
						CryFixedStringT<32> tutorialSectionName;
						tutorialSectionName.Format("@menu_btn_tut_part%d", i);
						m_pOjectRoot->SetMember("CurTutorialName", tutorialSectionName.c_str());
						sectionElement.m_pActiveObject->SetVisible(true);
					}
					else
					{
						sectionElement.m_pActiveObject->SetVisible(false);
					}
				}
			}
		}
		break;
	default:
		HUDWarning( "[HUD] Unknown HUD event received in CHUD_Tutorial.");
		break;
	}
}



void CHUD_Tutorial::Update(float frameTime)
{
}

//////////////////////////////////////////////////////////////////////////