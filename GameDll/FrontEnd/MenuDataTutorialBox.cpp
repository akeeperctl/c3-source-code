#include "StdAfx.h"
#include "MenuDataTutorialBox.h"
#include "IFlashPlayer.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "HUD/HUD.h"
#include <GameXmlParamReader.h>

bool s_bTutorialDataSet = false;
const char* s_tutorialDataText = "";

CMenuDataTutorialBox::CMenuDataTutorialBox(const XmlNodeRef tutorialNode):
m_object(0)
{
	ReadFromXml(tutorialNode);
}

CMenuDataTutorialBox::~CMenuDataTutorialBox(void)
{
}

void CMenuDataTutorialBox::Close()
{
	FE_FLASHOBJ_SAFERELEASE(m_object);
	CMenuObject::Close();
}
void CMenuDataTutorialBox::Announce(IFlashPlayer* pPlayer)
{
	FE_FLASHVAROBJ_REG(  pPlayer, "_root", m_object );

	CMenuObject::Announce(pPlayer);

	TFlashFrontEndPtr pFrontEnd = g_pGame->GetFlashFrontEnd();
	if (pFrontEnd)
	{
		EControlScheme curControlScheme = pFrontEnd->GetCurControlScheme();
		if ((curControlScheme != eControlScheme_Keyboard) && (curControlScheme != eControlScheme_KeyboardMouse) )
		{
			m_object->Invoke0("setConsoleBtns");
		}
		else
		{
			m_object->Invoke0("setPcBtns");
		}
	}

}
void CMenuDataTutorialBox::Update(float frameTime)
{
	if (s_bTutorialDataSet)
	{
		uint32 key = CryStringUtils::CalculateHash(s_tutorialDataText);
		TTutorials::iterator it = m_tutorials.find(key);
		if(it != m_tutorials.end())
		{
			unsigned int nPages = it->second;
			SFlashVarValue val[]={s_tutorialDataText, nPages};
			m_object->Invoke("openTutorial", val, 2);
		}
		s_bTutorialDataSet = false;
	}
}
void CMenuDataTutorialBox::ReadFromXml(const XmlNodeRef tutorialNode)
{
	CGameXmlParamReader tutorialReader(tutorialNode);

	const unsigned int childCount = tutorialReader.GetUnfilteredChildCount();
	unsigned int i = 0;
	int nPages = 0;
	const char* name;
	uint32 hashedName;

	for(; i != childCount; ++i)
	{
		const XmlNodeRef childTutorial = tutorialReader.GetFilteredChildAt(i);
		if (childTutorial != NULL)
		{
			name = childTutorial->getTag();
			if (!stricmp(name, "ControllerButtons"))
			{
				continue;
			}
			hashedName = CryStringUtils::CalculateHash(name);
			childTutorial->getAttr("numberOfPages", nPages);

			m_tutorials.insert(std::make_pair(hashedName, nPages));
		}
	}
}
void CMenuDataTutorialBox::OnControlSchemeChanged(const EControlScheme controlScheme)
{
	if ((controlScheme != eControlScheme_Keyboard) && (controlScheme != eControlScheme_KeyboardMouse) )
	{
		m_object->Invoke0("setConsoleBtns");
	}
	else
	{
		m_object->Invoke0("setPcBtns");
	}

	CMenuObject::OnControlSchemeChanged(controlScheme);
}
