#include "StdAfx.h"
#include "PadButtonsDisplay.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "Utility/CryWatch.h"
#include "HUD/ControllerButtons.h"
#include "HUD/HUD.h"

#include <GameXmlParamReader.h>

#define ActionButton_Str "ActionButton"

// Sorted by order of display
static TKeyValuePair<EPadIcon,const char*>
gPadButtonIcons[] = {
	{	ePBDPI_invalid,		""					},
	{	ePBDPI_x,					"x"					},
	{	ePBDPI_y,					"y"					},
	{	ePBDPI_confirm,		"confirm"		},
	{	ePBDPI_dpad,			"dpad"			},
	{	ePBDPI_dpad_left,	"dpad_left"	},
	{	ePBDPI_dpad_right,"dpad_right"},
	{	ePBDPI_back,			"back"			}
};

//static------------------------------------------------------------------------
bool CPadButtonsDisplay::SortByIcon(const CPadButtonsDisplay::SPadButton &elem1, const CPadButtonsDisplay::SPadButton &elem2)
{
	EPadIcon icon1 = elem1.m_icon;
	EPadIcon icon2= elem2.m_icon;

	if((gEnv->pInput->GetPlatformFlags() & eIPF_SwapFrontEndForwardAndBack))
	{
		if (icon1 == ePBDPI_confirm)
			icon1 = ePBDPI_back;
		else if (icon1 == ePBDPI_back)
			icon1 = ePBDPI_confirm;

		if (icon2 == ePBDPI_confirm)
			icon2 = ePBDPI_back;
		else if (icon2 == ePBDPI_back)
			icon2 = ePBDPI_confirm;
	}

	if (icon1 < icon2)
		return true;
	else
		return false;
}

//------------------------------------------------------------------------
// CPadButtonsDisplay::SPadButton
//------------------------------------------------------------------------
void CPadButtonsDisplay::SPadButton::Initialize(const XmlNodeRef paramNode)
{
	const char *iconName = paramNode->getAttr("icon");

	m_icon = CPadButtonsDisplay::GetPadIcon(iconName);
	m_caption = paramNode->getAttr("caption");

	// Read in type specific data
	const char* setType = paramNode->getAttr("setType");
	if (setType != NULL && !stricmp(setType, ActionButton_Str))
	{
		m_setType = ePIST_ActionButton;

		const char* actionName = paramNode->getAttr("actionName");
		if (actionName)
		{
			m_action = actionName;
		}

		const char* actionMapName = paramNode->getAttr("actionMapName");
		if (actionMapName)
		{
			m_actionMapName = actionMapName;
		}
	}
	else
	{
		m_setType = ePIST_MenuButton;
		m_action = iconName;
	}
}


//------------------------------------------------------------------------
void CPadButtonsDisplay::SPadButton::operator=(const SPadButton &fromHere)
{
	m_icon = fromHere.m_icon;
	m_action = fromHere.m_action;
	m_actionMapName = fromHere.m_actionMapName;
	m_caption = fromHere.m_caption;
	m_setType = fromHere.m_setType;
}

//------------------------------------------------------------------------
// CPadButtonsDisplay::SPadButtonSet
//------------------------------------------------------------------------
void CPadButtonsDisplay::SPadButtonSet::operator=(const SPadButtonSet &fromHere)
{
	m_nameHash = fromHere.m_nameHash;
	m_buttonSet = fromHere.m_buttonSet;
}

void CPadButtonsDisplay::SPadButtonSet::Clear()
{
	m_nameHash = 0;
	m_buttonSet.clear();
}

//------------------------------------------------------------------------
void CPadButtonsDisplay::SPadButtonSet::AddOrInsert(SPadButton &button)
{
	TFixedPadButtonArray::iterator it = m_buttonSet.begin();
	TFixedPadButtonArray::iterator itEnd = m_buttonSet.end();

	while (it != itEnd)
	{
		SPadButton &curButton = (*it);
		if(curButton.m_setType==button.m_setType)
		{
			if (curButton.m_icon == button.m_icon)
			{
#if PAD_BUTTON_DISPLAY_DEBUG
				CryLog("SPadButtonSet::AddOrInsert Button '%s' found, replacing with '%s' with icon '%d'", curButton.m_caption.c_str(), button.m_caption.c_str(), curButton.m_icon);
#endif
				curButton = button;

				return;
			}
		}

		++it;
	}

#if PAD_BUTTON_DISPLAY_DEBUG
	CryLog("SPadButtonSet::AddOrInsert Button not found, adding '%s'", button.m_caption.c_str());
#endif
	m_buttonSet.push_back(button);
}


//------------------------------------------------------------------------
void CPadButtonsDisplay::SPadButtonSet::RemoveByIcon(EPadIcon icon)
{
	int num = m_buttonSet.size();
	for (int i=0; i<num; ++i)
	{
		if (m_buttonSet[i].m_icon == icon)
		{
#if PAD_BUTTON_DISPLAY_DEBUG
			CryLog("SPadButtonSet::RemoveByIcon Button found %d, removing", icon);
#endif
			m_buttonSet.removeAt(i);
			return;
		}
	}

#if PAD_BUTTON_DISPLAY_DEBUG
	CryLog("SPadButtonSet::RemoveByIcon Button not found so can't remove %d", icon);
#endif
}

//------------------------------------------------------------------------
// CPadButtonsDisplay
//------------------------------------------------------------------------
CPadButtonsDisplay::CPadButtonsDisplay()
{

}

//------------------------------------------------------------------------
CPadButtonsDisplay::~CPadButtonsDisplay()
{
}

//------------------------------------------------------------------------
void CPadButtonsDisplay::Initialize()
{
	const char *path = "Scripts/FrontEnd/PadButtonsDisplay.xml";

	XmlNodeRef xml = GetISystem()->LoadXmlFromFile(path);
	if(!xml)
	{
		CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CPadButtonsDisplay: Failed to load pad button sets xml file '%s'", path);
		return;
	}

	CGameXmlParamReader xmlReader(xml);

	const int numIconSets = xmlReader.GetUnfilteredChildCount();
	for(int i = 0; i < numIconSets; ++i)
	{
		const XmlNodeRef iconSetChild = xmlReader.GetFilteredChildAt(i);

		IF_UNLIKELY( iconSetChild == NULL )
		{
			continue;
		}

#ifndef _RELEASE
		CRY_ASSERT(stricmp(iconSetChild->getTag(),"PadIconSet")==0);
#endif

		SPadButtonSet buttonSet;
		buttonSet.m_nameHash = CryStringUtils::CalculateHash(iconSetChild->getAttr("name"));

		CGameXmlParamReader iconSetChildReader(iconSetChild);

		const int numIcons = iconSetChildReader.GetUnfilteredChildCount();
		for(int j = 0; j < numIcons; ++j)
		{
			const XmlNodeRef iconChild = iconSetChildReader.GetFilteredChildAt(j);

			IF_UNLIKELY(iconChild == NULL)
			{
				continue;
			}

#ifndef _RELEASE
			CRY_ASSERT(stricmp(iconChild->getTag(),"PadIcon")==0);
#endif

			SPadButton padButton;
			padButton.Initialize(iconChild);

			buttonSet.m_buttonSet.push_back(padButton);
		}

		if (buttonSet.m_buttonSet.size()>0)
		{
			m_buttonSets.push_back(buttonSet);
		}
	}

}


//------------------------------------------------------------------------
bool CPadButtonsDisplay::FindButtonSet(const char *name, CPadButtonsDisplay::SPadButtonSet &buttonSet)
{
	if (name)
	{
		uint32 findHash = CryStringUtils::CalculateHash(name);

		const int num = m_buttonSets.size();
		for(int i = 0; i < num; ++i)
		{
			if (findHash == m_buttonSets[i].m_nameHash)
			{
				buttonSet = m_buttonSets[i];
				return true;
			}
		}
	}

	return false;
}

//------------------------------------------------------------------------
// Multiple groups have been added, so to keep current functionality these functions all apply to the default group, ePBG_Menu.
void CPadButtonsDisplay::AddTemporaryButton(const char* icon, const char *caption, const bool immediateUpdate/*=false*/)
{
	m_buttonGroups[ePBG_Menu].AddTemporaryButton(icon, caption, immediateUpdate);
}

void CPadButtonsDisplay::AddTemporaryButton(CPadButtonsDisplay::SPadButton &button, const bool immediateUpdate/*=false*/)
{
	m_buttonGroups[ePBG_Menu].AddTemporaryButton(button, immediateUpdate);
}

void CPadButtonsDisplay::RemoveTemporaryButton(const char *iconName, const bool immediateUpdate/*=false*/)
{
	m_buttonGroups[ePBG_Menu].RemoveTemporaryButton(iconName, immediateUpdate);
}

void CPadButtonsDisplay::RemoveTemporaryButton(EPadIcon icon, const bool immediateUpdate/*=false*/)
{
	m_buttonGroups[ePBG_Menu].RemoveTemporaryButton(icon, immediateUpdate);
}
//------------------------------------------------------------------------


//static------------------------------------------------------------------------
EPadIcon CPadButtonsDisplay::GetPadIcon(const char* name)
{
	EPadIcon result = name ? KEY_BY_VALUE(name, gPadButtonIcons) : ePBDPI_invalid;
	if((gEnv->pInput->GetPlatformFlags() & eIPF_SwapFrontEndForwardAndBack))
	{
		if (result == ePBDPI_confirm)
			result = ePBDPI_back;
		else if (result == ePBDPI_back)
			result = ePBDPI_confirm;
	}

	return result;
}

//------------------------------------------------------------------------
bool CPadButtonsDisplay::IsControlSchemeThatShouldBeVisible(const EControlScheme controlScheme)
{
	return (controlScheme==eControlScheme_XBoxController || controlScheme==eControlScheme_PS3Controller);
}

//------------------------------------------------------------------------
void CPadButtonsDisplay::OnControlSchemeChanged(const EControlScheme controlScheme)
{
	bool bSchemeShouldBeVisible = IsControlSchemeThatShouldBeVisible(controlScheme);
	for (int i=0; i<(int)ePBG_Num; ++i)
	{
		SPadButtonGroup &group = m_buttonGroups[i];

		if (bSchemeShouldBeVisible)
		{
			if (group.IsShouldShow()) // IsShouldShow is set true depending if the screen has button display
			{
				if ( (!g_pGame->HasExclusiveControllerIndex()) || // If don't have exclusive controller, should show
					(g_pGame->IsExclusiveControllerConnected()) ) // If have exclusive controller, and its connected, should show
				{
					group.SetVisible(true);
					group.UpdateButtonsDisplay(); // Update in case previous control state was mouse/keyboard causing the pad buttons to be incorrect
				}
				else // Not connected and showing platform reconnect msg so don't show controller buttons
				{
					group.SetVisible(false);
				}
			}
		}
		else
		{
			if (group.IsShouldShow()) // IsShouldShow is set true depending if the screen has button display
			{
				group.SetVisible(false);
			}
		}
	}
}


//------------------------------------------------------------------------
// CPadButtonsDisplay::SPadButtonGroup
//------------------------------------------------------------------------
CPadButtonsDisplay::SPadButtonGroup::SPadButtonGroup() :
	m_pRootButtons(NULL),
	m_bShouldShow(false),
	m_bRequiresUpdate(false)
{

}

//------------------------------------------------------------------------
CPadButtonsDisplay::SPadButtonGroup::~SPadButtonGroup()
{
}

//------------------------------------------------------------------------
void CPadButtonsDisplay::SPadButtonGroup::Clear()
{
	SetVisible(false);
	m_currentButtons.m_buttonSet.clear();
	m_tempButtons.m_buttonSet.clear();
}

//------------------------------------------------------------------------
void CPadButtonsDisplay::SPadButtonGroup::Init(IFlashPlayer *pFlashPlayer)
{
	Release();

	pFlashPlayer->GetVariable("Root.PadButtonsDisplay", m_pRootButtons);
	m_pFlashPlayer = pFlashPlayer;
}

//------------------------------------------------------------------------
void CPadButtonsDisplay::SPadButtonGroup::Release()
{
	if (m_pRootButtons)
	{
		SetVisible(false);
		SAFE_RELEASE(m_pRootButtons);
	}

	m_pFlashPlayer = NULL;
}

//------------------------------------------------------------------------
void CPadButtonsDisplay::SPadButtonGroup::SetCurrentButtonSet(const CPadButtonsDisplay::SPadButtonSet &buttonSet)
{
	Clear();

	CRY_ASSERT(m_currentButtons.m_buttonSet.size() == 0);

	m_currentButtons.m_buttonSet = buttonSet.m_buttonSet;
}


//------------------------------------------------------------------------
void CPadButtonsDisplay::SPadButtonGroup::AddTemporaryButton(const char* icon, const char *caption, const bool immediateUpdate/*=false*/)
{
	CPadButtonsDisplay::SPadButton newButton;

	newButton.m_action = icon; // m_action should contain unparsed icon name since its passed to CControllerButtons::SetMenuButton(GetPadIcon converts icon if X-O swap is enabled)
	newButton.m_icon = CPadButtonsDisplay::GetPadIcon(icon);
	newButton.m_caption = caption;

#if PAD_BUTTON_DISPLAY_DEBUG
	CryLog("AddTemporaryButton icon '%d' caption '%s'", newButton.m_icon, newButton.m_action.c_str());
#endif

	m_tempButtons.AddOrInsert(newButton);

	if (immediateUpdate)
	{
		UpdateButtonsDisplay();
	}
	else
	{
		// Update calls advance which cannot be called if coming from an fscommand callback, hence the delayed update
		m_bRequiresUpdate = true;
	}
}

//------------------------------------------------------------------------
void CPadButtonsDisplay::SPadButtonGroup::AddTemporaryButton(CPadButtonsDisplay::SPadButton &button, const bool immediateUpdate/*=false*/)
{
	m_tempButtons.AddOrInsert(button);

	if (immediateUpdate)
	{
		UpdateButtonsDisplay();
	}
	else
	{
		m_bRequiresUpdate = true;
	}
}

//------------------------------------------------------------------------
void CPadButtonsDisplay::SPadButtonGroup::RemoveTemporaryButton(const char *iconName, const bool immediateUpdate/*=false*/)
{
	EPadIcon icon = CPadButtonsDisplay::GetPadIcon(iconName);

	RemoveTemporaryButton(icon, immediateUpdate);
}

//------------------------------------------------------------------------
void CPadButtonsDisplay::SPadButtonGroup::RemoveTemporaryButton(EPadIcon icon, const bool immediateUpdate/*=false*/)
{
	m_tempButtons.RemoveByIcon(icon);

	if (immediateUpdate)
	{
		UpdateButtonsDisplay();
	}
	else
	{
		m_bRequiresUpdate = true;
	}
}

//------------------------------------------------------------------------
void CPadButtonsDisplay::SPadButtonGroup::UpdateButtonsDisplay()
{
	m_bRequiresUpdate = false;

	if (m_pRootButtons)
	{
		CPadButtonsDisplay::SPadButtonSet buttonSet;
		buttonSet.m_buttonSet = m_currentButtons.m_buttonSet;

		int numprev = buttonSet.m_buttonSet.size();
		int num = m_tempButtons.m_buttonSet.size();
		for(int i = 0; (i < num); ++i)
		{
			buttonSet.AddOrInsert(m_tempButtons.m_buttonSet[i]);
		}

		std::sort(buttonSet.m_buttonSet.begin(), buttonSet.m_buttonSet.end(), CPadButtonsDisplay::SortByIcon);


		CryFixedStringT<64> format; 
		CControllerButtons button;

		const float MIN_COL_WIDTH = 10.f;
		const float COL_PADDING = 15.f;

		float totalWidth = 0.f;

		IFlashVariableObject *pButtons[CPadButtonsDisplay::kMaxDisplayButtons] = { NULL };

		int currentButtonIndex = 0;

		num = buttonSet.m_buttonSet.size();
		for(int i = 0; (i < CPadButtonsDisplay::kMaxDisplayButtons); ++i)
		{
			format.Format("Button%d", i+1);
			m_pRootButtons->GetMember(format.c_str(), pButtons[i]);

			IFlashVariableObject *pButton = pButtons[i];
			if (pButton)
			{
				bool found = false;
				for (; currentButtonIndex < num; ++currentButtonIndex)
				{
					CPadButtonsDisplay::SPadButton& padButton = buttonSet.m_buttonSet[currentButtonIndex];

					if (padButton.m_caption.empty() == false)
					{
						pButton->SetVisible(true);

						IFlashVariableObject *pButtonCaption = NULL;
						pButton->GetMember("Caption", pButtonCaption);

						float width = MIN_COL_WIDTH;

						if (pButtonCaption)
						{
							pButtonCaption->SetText(padButton.m_caption.c_str());

							SFlashDisplayInfo captionDI;
							if (pButtonCaption->GetDisplayInfo(captionDI))
							{
								SFlashVarValue val = SFlashVarValue::CreateUndefined();
								pButtonCaption->GetMember("textWidth", val);
								width += MAX(width, captionDI.GetX() + (float)val.GetDouble());
							}

							pButtonCaption->Release();
						}

						format.Format("Root.PadButtonsDisplay.Button%d.Icon", i+1);
						button.SetAsset(m_pFlashPlayer, format.c_str());

						// Set depending on type (Either actual icon name or looked up from action map)
						if (padButton.m_setType == ePIST_ActionButton)
						{
							button.SetActionButton(padButton.m_action.c_str(), padButton.m_actionMapName.c_str());
						}
						else if (padButton.m_setType == ePIST_MenuButton)
						{
							button.SetMenuButton(padButton.m_action.c_str());
						}

						button.ClearAsset();

						SFlashDisplayInfo info;
						info.SetX(totalWidth + (COL_PADDING*currentButtonIndex));
						info.SetY(0.f);
						pButton->SetDisplayInfo(info);

						totalWidth += width;

						found = true;
						++currentButtonIndex;
						break;
					}
				}

				if (!found)
				{
					pButton->SetVisible(false);
				}
			}
		}

		float groupXPos = -(totalWidth + (COL_PADDING * MAX(0,currentButtonIndex-1))) / 2;

		SFlashDisplayInfo info;
		info.SetX(groupXPos);
		//info.SetY(310.f); Doesn't need to change Y, that can be set in the flash.
		m_pRootButtons->SetDisplayInfo(info);

		for(int i = 0; (i < kMaxDisplayButtons); ++i)
		{
			if (pButtons[i])
			{
				pButtons[i]->Release();
			}
		}
	}
}

//------------------------------------------------------------------------
void CPadButtonsDisplay::SPadButtonGroup::Update(float dt)
{
	if (m_bRequiresUpdate)
	{
		UpdateButtonsDisplay();
	}

#if PAD_BUTTON_DISPLAY_DEBUG
	CryWatch("Pad Buttons %p:", this);
	CryWatch("    Current Pad Buttons:");

	int num = m_currentButtons.m_buttonSet.size();
	for (int i=0; i<num; ++i)
	{
		CPadButtonsDisplay::SPadButton &button = m_currentButtons.m_buttonSet[i];
		CryWatch("        %d. %d - %s", i, m_currentButtons.m_buttonSet[i].m_icon, m_currentButtons.m_buttonSet[i].m_caption.c_str());
	}

	int numTemp = m_tempButtons.m_buttonSet.size();
	if (numTemp > 0)
	{
		CryWatch("    Temporary Pad Buttons:");

		for (int i=0; i<numTemp; ++i)
		{
			CPadButtonsDisplay::SPadButton &button = m_tempButtons.m_buttonSet[i];
			CryWatch("        %d. %d - %s", i, m_tempButtons.m_buttonSet[i].m_icon, m_tempButtons.m_buttonSet[i].m_caption.c_str());
		}
	}
#endif
}

//------------------------------------------------------------------------
void CPadButtonsDisplay::SPadButtonGroup::SetVisible( bool bVisible )
{
	if (m_pRootButtons)
	{
		SFlashDisplayInfo displayInfo;
		m_pRootButtons->GetDisplayInfo(displayInfo);

		if (displayInfo.GetVisible() != bVisible)
		{
			m_pRootButtons->SetVisible(bVisible);
		}
	}
}