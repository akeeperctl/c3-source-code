#include "StdAfx.h"

#include "FrontEnd/FrontEndKeyBindings.h"
#include <IItemSystem.h>
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include <StringUtils.h>
#include "HUD/HUDUtils.h"

//////////////////////////////////////////////////////////////////////////


CFrontEndKeyBindings::CFrontEndKeyBindings()
: m_groupToCatch("")
, m_actionMapToCatch("")
, m_actionToCatch("")
, m_inputToCatch("")
, m_catchNextAction(false)
, m_bIgnoreNavigationTillRelease(false)
, m_hasChangedActions(false)
{
	ReadFromXML();
}



CFrontEndKeyBindings::~CFrontEndKeyBindings()
{

}



bool CFrontEndKeyBindings::OnWarningReturn(THUDWarningId id, const char* returnValue)
{
	CWarningsManager* pWarningsManager = g_pGame->GetWarnings();
	CRY_ASSERT(pWarningsManager != NULL);
	if(id == pWarningsManager->GetWarningId("ResetKeybindingsDefault"))
	{
		if(returnValue && returnValue[0] && strcmp(returnValue, "yes") == 0)
		{
			SetToDefault();
		}
	}
	else if(id == pWarningsManager->GetWarningId("KeyBindOverwrite"))
	{
		if(returnValue && returnValue[0] && strcmp(returnValue, "yes") == 0)
		{
			ChangeKey(m_groupToCatch, m_actionMapToCatch, m_actionToCatch, m_inputToCatch);
		}
	}

	return true;
}



void CFrontEndKeyBindings::AddListener(IFrontEndKeyBindingsListener* pListener)
{
	stl::push_back_unique(m_listeners, pListener);
}



void CFrontEndKeyBindings::RemoveListener(IFrontEndKeyBindingsListener* pListener)
{
	stl::find_and_erase(m_listeners, pListener);
}



int CFrontEndKeyBindings::NumKeyBindGroups() const
{
	return m_data.size();
}



const char* CFrontEndKeyBindings::GetKeyBindGroupCaptionName(const int groupindex) const
{
	if (groupindex >= 0 && groupindex < (int)m_data.size())
	{
		return m_data[groupindex].m_groupcaption.c_str();
	}
	return "invalid";
}



const char* CFrontEndKeyBindings::GetKeyBindGroupName(const int groupindex) const
{
	if (groupindex >= 0 && groupindex < (int)m_data.size())
	{
		return m_data[groupindex].m_name.c_str();
	}
	return "invalid";
}



const char* CFrontEndKeyBindings::GetKeyBindGroupNameFromAction(const char* actionmap, const char* action) const
{
	const int numGroups = NumKeyBindGroups();
	for(int groupindex=0; groupindex<numGroups; ++groupindex)
	{
		const int numKeyBinds = NumKeyBindings(groupindex);
		for(int index=0; index<numKeyBinds; ++index)
		{
			const CFrontEndKeyBindings::SKeyBinding* pKeyBinding = GetKeyBinding(groupindex, index);
			CRY_ASSERT(pKeyBinding != NULL);

			const char* curActionMap = pKeyBinding->m_actionmap;
			const char* curAction = pKeyBinding->m_action;
			if( (strcmp(actionmap, curActionMap) == 0) && (strcmp(action, curAction) == 0) )
			{
				return GetKeyBindGroupName(groupindex);
			}
		}
	}

	return "invalid";
}



int CFrontEndKeyBindings::NumKeyBindings(const int groupindex) const
{
	if (groupindex >= 0 && groupindex < (int)m_data.size())
	{
		return m_data[groupindex].m_group.size();
	}
	return 0;
}



CFrontEndKeyBindings::SKeyBinding* CFrontEndKeyBindings::GetKeyBinding(const int groupindex, const int index)
{
	if (groupindex >= 0 && groupindex < (int)m_data.size())
	{
		CFrontEndKeyBindings::SKeyBindGroup& group = m_data[groupindex];
		if (groupindex >= 0 && groupindex < (int)m_data.size())
		{
			return &group.m_group[index];
		}
	}
	return NULL;
}



const CFrontEndKeyBindings::SKeyBinding* CFrontEndKeyBindings::GetKeyBinding(const int groupindex, const int index) const
{
	if (groupindex >= 0 && groupindex < (int)m_data.size())
	{
		const CFrontEndKeyBindings::SKeyBindGroup& group = m_data[groupindex];
		if (groupindex >= 0 && groupindex < (int)m_data.size())
		{
			return &group.m_group[index];
		}
	}
	return NULL;
}



bool CFrontEndKeyBindings::OnInputEvent(const SInputEvent &rInputEvent)
{
	if(rInputEvent.deviceType != eIDT_Keyboard && rInputEvent.deviceType != eIDT_Mouse)
		return false;

	if(!m_catchNextAction)
	{
		if (m_bIgnoreNavigationTillRelease)
		{
			if (rInputEvent.state == eIS_Released)
			{
				m_bIgnoreNavigationTillRelease = false;
			}
			
			return true;
		}

		return false;
	}

	if(rInputEvent.state != eIS_Pressed)
	{
		return false;
	}

	CWarningsManager* pWarningsManager = g_pGame->GetWarnings();
	CRY_ASSERT(pWarningsManager != NULL);
	pWarningsManager->RemoveWarning("CatchKeyBind");

	// Mouse highlighting is disabled immediately after starting to enter keybinding to avoid highlighting in the short time during effects
	// enable again
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	if (pFlashFrontEnd)
	{
		IFlashPlayer* pFlashPlayer = pFlashFrontEnd->GetFlash();
		if (pFlashPlayer)
		{
				pFlashPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("EnableHighlightChangeFromMouse"), SFlashVarValue(true));
		}
	}

	if(rInputEvent.keyId == eKI_Escape)
	{
		m_catchNextAction = false;
		return false;
	}

	m_catchNextAction = false;

	bool bAllowRebinding = true;
	const char* duplicateBindingGroupCaption = NULL;
	const char* duplicateBindingCaption = NULL;
	const int numGroups = NumKeyBindGroups();

	for(int groupindex=0; groupindex<numGroups; ++groupindex)
	{
		const char* groupName = GetKeyBindGroupName(groupindex);
		const int numKeyBinds = NumKeyBindings(groupindex);
		for(int index=0; index<numKeyBinds; ++index)
		{
			CFrontEndKeyBindings::SKeyBinding* pKeyBinding = GetKeyBinding(groupindex, index);
			CRY_ASSERT(pKeyBinding != NULL);
			if (!pKeyBinding)
			{
				continue;
			}

			const char* compareKey;
			if(pKeyBinding->m_bHasChangedKey)
			{
				compareKey = pKeyBinding->m_changedkey;
			}
			else
			{
				compareKey = pKeyBinding->m_key;
			}

			const char* actionMap = pKeyBinding->m_actionmap;
			const char* action = pKeyBinding->m_action;
			if(strcmp(compareKey, rInputEvent.keyName.c_str()) == 0)
			{
				if(!((strcmp(actionMap, m_actionMapToCatch) == 0) && (strcmp(action, m_actionToCatch) == 0))) // Ignore if already binded to the action its being changed in
				{
					if (!IsAllowedDuplicate(m_groupToCatch, m_actionMapToCatch, m_actionToCatch, groupName, actionMap, action))
					{
						duplicateBindingGroupCaption = GetKeyBindGroupCaptionName(groupindex);
						duplicateBindingCaption = pKeyBinding->m_caption.c_str();
						bAllowRebinding = false;
						break;
					}
				}
			}
		}
		if(!bAllowRebinding)
		{
			break;
		}
	}

	if (!bAllowRebinding)
	{
		CRY_ASSERT(duplicateBindingGroupCaption != NULL);
		CRY_ASSERT(duplicateBindingCaption != NULL);
		m_inputToCatch = rInputEvent.keyName.c_str();

		// Showing GROUPNAME/ACTIONNAME is better but AddWarning can't be passed a wide char str as parameter
		// need to minimize change for release so comment out this feature for now
		/*
		// AddWarning only supports 1 param so localize the combination then make it utf8, flash can handle this
		CryFixedWStringT<32> locBindingGroupCaption = CHUDUtils::LocalizeStringW(duplicateBindingGroupCaption);
		CryFixedWStringT<32> locBindingCaption = CHUDUtils::LocalizeStringW(duplicateBindingCaption);
		wstring bindingInfoWStr;
		bindingInfoWStr.Format(L"%ls/%ls", locBindingGroupCaption.c_str(), locBindingCaption.c_str());

		string bindingInfoStr;
		CryStringUtils::WStrToUTF8(bindingInfoWStr, bindingInfoStr);

		
		pWarningsManager->AddWarning(pWarningsManager->GetWarningId("KeyBindOverwrite"), this, bindingInfoStr.c_str());
		*/

		pWarningsManager->AddWarning(pWarningsManager->GetWarningId("KeyBindOverwrite"), this, duplicateBindingCaption);

		return true;
	}
	
	// Even though press is handled, need to block until release (Since hold on arrow keys can trigger navigation so you would move up,down, or switch tabs)
	// If a warning appeared, it would block the hold and release events so dont need there
	m_bIgnoreNavigationTillRelease = true;

	ChangeKey(m_groupToCatch.c_str(), m_actionMapToCatch.c_str(), m_actionToCatch.c_str(), rInputEvent.keyName.c_str());

	return true;
}



void CFrontEndKeyBindings::CatchNextInput(const char* actionmap, const char* action)
{
 	m_catchNextAction = true;
	m_groupToCatch = GetKeyBindGroupNameFromAction(actionmap, action);
	m_actionMapToCatch = actionmap;
	m_actionToCatch = action;
	g_pGame->GetWarnings()->AddWarning("CatchKeyBind", NULL);
}



void CFrontEndKeyBindings::ChangeKey(const char* groupName, const char* actionmap, const char* action, const char* key)
{
	bool hasChangedActions = false;

	const int numGroups = NumKeyBindGroups();
	for(int groupindex=0; groupindex<numGroups; ++groupindex)
	{
		const char* currentGroupName = GetKeyBindGroupName(groupindex);
		const int numKeyBinds = NumKeyBindings(groupindex);
		for(int index=0; index<numKeyBinds; ++index)
		{
			CFrontEndKeyBindings::SKeyBinding* keyBinding = GetKeyBinding(groupindex, index);

			// First try compare with changedkey if has one, otherwise comparing with original
			const char* compareKey = NULL;
			bool comparingWithOriginal = false;
			bool hasChangedKey = keyBinding->m_bHasChangedKey;
			bool isSameAsOriginal = false;
			if(hasChangedKey)
			{
				isSameAsOriginal = keyBinding->m_key.compare(key)==0;
				compareKey = keyBinding->m_changedkey;
			}
			else
			{
				compareKey = keyBinding->m_key;
				comparingWithOriginal = true;
			}

			if(!keyBinding->m_actionmap.compare(actionmap) && !keyBinding->m_action.compare(action)) // Change the key
			{
				if(isSameAsOriginal || (comparingWithOriginal && strcmp(compareKey, key) == 0)) // Original uses key want to switch to, so just clear
				{
					keyBinding->m_changedkey.clear();
					hasChangedKey = false;
					keyBinding->m_bHasChangedKey = hasChangedKey;
				}
				else
				{
					keyBinding->m_changedkey = key;
					hasChangedKey = true;
					keyBinding->m_bHasChangedKey = hasChangedKey;
				}
			}
			else
			{
				if(strcmp(compareKey, key) == 0) // If duplicate not allowed for this one, clear binding
				{
					if (!IsAllowedDuplicate(groupName, actionmap, action, currentGroupName, keyBinding->m_actionmap, keyBinding->m_action))
					{
						keyBinding->m_changedkey.clear();
						hasChangedKey = true;
						keyBinding->m_bHasChangedKey = hasChangedKey;
					}
				}
			}

			hasChangedActions |= (hasChangedKey);
		}
	}

	m_hasChangedActions = hasChangedActions;

	const int numListeners = m_listeners.size();
	for(int i=0; i<numListeners; ++i)
	{
		m_listeners[i]->OnKeyBindingsChanged();
	}
}



bool CFrontEndKeyBindings::IsAllowedDuplicate(const char* group1,
																							const char* actionmap1,
																							const char* action1,
																							const char* group2,
																							const char* actionmap2,
																							const char* action2) const
{
	CRY_ASSERT(group1 != NULL);
	CRY_ASSERT(actionmap1 != NULL);
	CRY_ASSERT(action1 != NULL);
	CRY_ASSERT(group2 != NULL);
	CRY_ASSERT(actionmap2 != NULL);
	CRY_ASSERT(action2 != NULL);

	if ( (group1 == NULL) || 
			 (actionmap1 == NULL) || 
			 (action1 == NULL) || 
			 (group2 == NULL) || 
			 (actionmap2 == NULL) || 
			 (action2 == NULL) )
	{
		return false;
	}

	if ((strcmp(action1, "menu_open_customizeperks") == 0) || (strcmp(action2, "menu_open_customizeperks") == 0))
	{
		//Since menu_open_customizeperks is sp only, it can be duplicate with mp ones
		if( ((strcmp(action1, "grenade") == 0) && (strcmp(group1, "player_mp")==0)) || 
			((strcmp(action2, "grenade") == 0) && (strcmp(group2, "player_mp") == 0)) ||
			((strcmp(action1, "teamPerk") == 0) || (strcmp(action2, "teamPerk") == 0)) ||
			((strcmp(action1, "hud_openchat") == 0) || (strcmp(action2, "hud_openchat") == 0)) ||
			((strcmp(action1, "hud_openteamchat") == 0) || (strcmp(action2, "hud_openteamchat") == 0)) ||
			((strcmp(action1, "voice_chat_talk") == 0) || (strcmp(action2, "voice_chat_talk") == 0)) ||
			((strcmp(action1, "menu_scoreboard_open") == 0) || (strcmp(action2, "menu_scoreboard_open") == 0)))
		{
			return true;
		}
	}

	if ( ((strcmp(actionmap1, "player_sp")==0) && (strcmp(actionmap2, "player_mp")==0)) ||
		((strcmp(actionmap2, "player_sp")==0) && (strcmp(actionmap1, "player_mp")==0)) )
	{
		return true;
	}
	// Take care of the special cases which never allow duplicates for
	else if ( ((strcmp(action1, "itemPickup") == 0) || (strcmp(action2, "itemPickup") == 0)) || // Used for many actions
			 ((strcmp(action1, "nanosuit_toggleVision") == 0) || (strcmp(action2, "nanosuit_toggleVision") == 0)) || // Used for v_nanosuit_toggleVision
			 ((strcmp(action1, "hud_openchat") == 0) || (strcmp(action2, "hud_openchat") == 0)) ||
			 ((strcmp(action1, "hud_openteamchat") == 0) || (strcmp(action2, "hud_openteamchat") == 0)) ||
			 ((strcmp(action1, "menu_open_customizeperks") == 0) || (strcmp(action2, "menu_open_customizeperks") == 0)) || // It shouldn't be allowed using vehicles but currently is, so block it for now to be safe if bug isn't fixed
			 ((strcmp(action1, "menu_open_customizeweapon") == 0) || (strcmp(action2, "menu_open_customizeweapon") == 0)) || // It shouldn't be allowed using vehicles but currently is, so block it for now to be safe if bug isn't fixed
			 ((strcmp(action1, "mouse_wheel") == 0) || (strcmp(action2, "mouse_wheel") == 0)) ) // It shouldn't be allowed using vehicles but currently is, so block it for now to be safe if bug isn't fixed
	{
		return false;
	}
	else if ( (!strcmp(actionmap1, "vehicle_driver")) != (!strcmp(actionmap2, "vehicle_driver")) ) // Duplicate allowed when its vehicle and non vehicle control
	{
		return true;
	}
	else // All other cases
	{
		return false;
	}
}



bool CFrontEndKeyBindings::HasChangedActions() const
{
	return m_hasChangedActions;
}



bool CFrontEndKeyBindings::HasUnboundRequiredKeybinds() const
{
	bool hasUnboundRequiredKey = false;

	const int numGroups = NumKeyBindGroups();
	for(int groupindex=0; groupindex<numGroups; ++groupindex)
	{
		const char* currentGroupName = GetKeyBindGroupName(groupindex);
		const int numKeyBinds = NumKeyBindings(groupindex);
		for(int index=0; index<numKeyBinds; ++index)
		{
			const CFrontEndKeyBindings::SKeyBinding* keyBinding = GetKeyBinding(groupindex, index);
			if(keyBinding->m_isRequired)
			{
				if(keyBinding->m_bHasChangedKey && keyBinding->m_changedkey.empty())
				{
					return false; //we found a key that has no key bound, but is required to have one
				}
			}
		}
	}
	return true;
}


void CFrontEndKeyBindings::FlushChanges(const bool applyChanges)
{
	IActionMapManager* pMgr = gEnv->pGame->GetIGameFramework()->GetIActionMapManager();
	if(!pMgr)
		return;

	const int numGroups = NumKeyBindGroups();
	for(int groupindex=0; groupindex<numGroups; ++groupindex)
	{
		const int numKeyBinds = NumKeyBindings(groupindex);
		for(int index=0; index<numKeyBinds; ++index)
		{
			CFrontEndKeyBindings::SKeyBinding* keyBinding = GetKeyBinding(groupindex, index);
			if(keyBinding->m_bHasChangedKey)
			{
				IActionMap* pActionMap = pMgr->GetActionMap(keyBinding->m_actionmap.c_str());
				if (pActionMap)
				{
					if(applyChanges)
					{
						const char* actionName = keyBinding->m_action.c_str();
						const char* inputName = keyBinding->m_key.c_str();
						const char* changedInputName = keyBinding->m_changedkey.c_str();

						// Only rebinding first keyboard input (There shouldn't be any actions with multiple keyboard keys)
						pActionMap->ReBindActionInput(CCryName(actionName), changedInputName, eAID_KeyboardMouse, 0);

						// Some keybinding entries need to change multiple actions, process this
						const TAdditionalBindings& additionalBindings = keyBinding->m_additionalBindings;
						const size_t numAdditionalBindings = additionalBindings.size();
						for (size_t i = 0; i < numAdditionalBindings; ++i)
						{
							const SAdditionalBinding& additionalBinding = additionalBindings[i];
							IActionMap* pAdditionalActionMap = pMgr->GetActionMap(additionalBinding.m_actionmap.c_str());
							if (pAdditionalActionMap)
							{
								pAdditionalActionMap->ReBindActionInput(CCryName(additionalBinding.m_action.c_str()), changedInputName, eAID_KeyboardMouse, 0);
							}
						}

						keyBinding->m_key = keyBinding->m_changedkey;
					}
					keyBinding->m_changedkey.clear();
					keyBinding->m_bHasChangedKey = false;
				}
			}
		}
	}

	m_hasChangedActions = false;

	const int numListeners = m_listeners.size();
	for(int i=0; i<numListeners; ++i)
	{
		m_listeners[i]->OnKeyBindingsChanged();
	}
}

void CFrontEndKeyBindings::Refresh()
{
	if(IActionMapManager *pActionMapManager = gEnv->pGame->GetIGameFramework()->GetIActionMapManager())
	{
		for(KeyBindGroups::iterator iKeyBindGroup = m_data.begin(), iEndKeyBindGroup = m_data.end(); iKeyBindGroup != iEndKeyBindGroup; ++ iKeyBindGroup)
		{
			KeyBindGroup	&keyBindGroup = iKeyBindGroup->m_group;
			
			for(KeyBindGroup::iterator iKeyBind = keyBindGroup.begin(), iEndKeyBind = keyBindGroup.end(); iKeyBind != iEndKeyBind; ++ iKeyBind)
			{
				SKeyBinding	&keyBind = *iKeyBind;

				if(const IActionMap *pActionMap = pActionMapManager->GetActionMap(keyBind.m_actionmap))
				{
					if(const IActionMapAction *pAction = pActionMap->GetAction(ActionId(keyBind.m_action)))
					{
						if(const SActionInput *pActionInput = pAction->GetActionInput(eAID_KeyboardMouse, 0))
						{
							keyBind.m_key							= pActionInput->input.c_str();
							keyBind.m_bHasChangedKey	= false;

							keyBind.m_changedkey.clear();
						}
					}
				}
			}
		}
	}
}

void CFrontEndKeyBindings::ResetToDefault()
{
	g_pGame->GetWarnings()->AddWarning("ResetKeybindingsDefault", this);
}



void CFrontEndKeyBindings::SetToDefault()
{
	// Reset actual inputs
	IActionMapManager* pMgr = gEnv->pGame->GetIGameFramework()->GetIActionMapManager();
	if(pMgr)
	{
		// Reset the data for the flash data
		KeyBindGroups::iterator iter = m_data.begin();
		const KeyBindGroups::const_iterator iterEnd = m_data.end();
		for (; iter != iterEnd; ++iter)
		{
			SKeyBindGroup& keyBindGroupData = *iter;
			KeyBindGroup& keyBindGroup = keyBindGroupData.m_group;

			KeyBindGroup::iterator keybindsIter = keyBindGroup.begin();
			const KeyBindGroup::const_iterator keybindsIterEnd = keyBindGroup.end();
			for (; keybindsIter != keybindsIterEnd; ++keybindsIter)
			{
				SKeyBinding& keybinding = *keybindsIter;
				const SActionInput* pActionInput = pMgr->GetActionInput(keybinding.m_actionmap.c_str(), CCryName(keybinding.m_action.c_str()), eAID_KeyboardMouse, 0);
				keybinding.m_changedkey = pActionInput->defaultInput.c_str();
				keybinding.m_bHasChangedKey = true;
			}
		}
	}

	// Now trigger flash update
	m_hasChangedActions = true;

	const int numListeners = m_listeners.size();
	for(int i=0; i<numListeners; ++i)
	{
		m_listeners[i]->OnKeyBindingsChanged();
	}
}



void CFrontEndKeyBindings::UpdateFromActions()
{
	IActionMapManager* pMgr = gEnv->pGame->GetIGameFramework()->GetIActionMapManager();
	if(pMgr)
	{
		// Reset the data for the flash data
		KeyBindGroups::iterator iter = m_data.begin();
		const KeyBindGroups::const_iterator iterEnd = m_data.end();
		for (; iter != iterEnd; ++iter)
		{
			SKeyBindGroup& keyBindGroupData = *iter;
			KeyBindGroup& keyBindGroup = keyBindGroupData.m_group;

			KeyBindGroup::iterator keybindsIter = keyBindGroup.begin();
			const KeyBindGroup::const_iterator keybindsIterEnd = keyBindGroup.end();
			for (; keybindsIter != keybindsIterEnd; ++keybindsIter)
			{
				SKeyBinding& keybinding = *keybindsIter;
				const SActionInput* pActionInput = pMgr->GetActionInput(keybinding.m_actionmap.c_str(), CCryName(keybinding.m_action.c_str()), eAID_KeyboardMouse, 0);
				keybinding.m_key = pActionInput->input.c_str();
				keybinding.m_changedkey = "";
				keybinding.m_bHasChangedKey = false;
			}
		}
	}
}



void CFrontEndKeyBindings::ReadFromXML()
{
	IActionMapManager* pMgr = gEnv->pGame->GetIGameFramework()->GetIActionMapManager();
	if(!pMgr)
		return;

	XmlNodeRef xml = GetISystem()->LoadXmlFromFile("Scripts/FrontEnd/KeyBindInfo.xml");
	if(!xml)
		return;

	IItemParamsNode *paramNode = g_pGame->GetIGameFramework()->GetIItemSystem()->CreateParams();
	paramNode->ConvertFromXML(xml);

	const int numGroups = paramNode->GetChildCount();
	m_data.reserve(numGroups);

	for(int i = 0; i < numGroups; ++i)
	{
		const IItemParamsNode* group = paramNode->GetChild(i);
		if(strcmp(group->GetName(), "KeyGroup"))
			continue;

		const char* groupname = group->GetAttribute("caption");
		const char* groupKeyName = group->GetAttribute("name");

		if(groupname != NULL && groupname[0] && groupKeyName != NULL && groupKeyName[0])
		{
			SKeyBindGroup newGroup;
			newGroup.m_groupcaption = groupname;
			newGroup.m_name = groupKeyName;

			const int numKeyBinds = group->GetChildCount();
			newGroup.m_group.reserve(numKeyBinds);

			for(int j = 0; j < numKeyBinds; ++j)
			{
				const IItemParamsNode* keyBind = group->GetChild(j);
				if(strcmp(keyBind->GetName(), "KeyBind"))
					continue;

				const char* action = keyBind->GetAttribute("action");
				const char* actionmap = keyBind->GetAttribute("actionmap");

				IActionMap* pActionMap = pMgr->GetActionMap(actionmap);
				if (pActionMap)
				{
					const IActionMapAction* pAction = pActionMap->GetAction(ActionId(action));
					if (pAction != NULL)
					{
						// Want to give the 1st keyboard/mouse input
						int iNumActionInputs = pAction->GetNumActionInputs();
						for (int k = 0; k < iNumActionInputs; k++)
						{
							const SActionInput* pActionInput = pAction->GetActionInput(k);
							CRY_ASSERT(pActionInput != NULL);

							if (pActionInput->inputDevice == eAID_KeyboardMouse)
							{
								SKeyBinding binding;
								binding.m_action = action;
								binding.m_actionmap = actionmap;
								binding.m_caption = keyBind->GetAttribute("caption");
								int required = 0;
								keyBind->GetAttribute("required", required);
								binding.m_isRequired = (required!=0);
								binding.m_key = pActionInput->input.c_str();

								// Read additional bind data if any
								ReadAdditionalBindDataFromXML(keyBind, binding);

								newGroup.m_group.push_back(binding);
								break;
							}
						}
					}
				}
			}

			m_data.push_back(newGroup);
		}
	}

	SAFE_DELETE(paramNode);
}



void CFrontEndKeyBindings::ReadAdditionalBindDataFromXML(const IItemParamsNode* pNode, SKeyBinding& binding)
{
	CRY_ASSERT(pNode != NULL);
	if (!pNode)
		return;

	const int numAdditionalBindData = pNode->GetChildCount();
	binding.m_additionalBindings.reserve(numAdditionalBindData);

	for(int i = 0; i < numAdditionalBindData; ++i)
	{
		const IItemParamsNode* pAdditionalBindDataNode = pNode->GetChild(i);
		CRY_ASSERT(pAdditionalBindDataNode != NULL);

		if(strcmp(pAdditionalBindDataNode->GetName(), "AdditionalBind"))
		{
			GameWarning("CFrontEndKeyBindings::ReadAdditionalBindDataFromXML: Can't read child: %s, Children must be AdditionalBind", pAdditionalBindDataNode->GetName());
			continue;
		}

		const char* action = pAdditionalBindDataNode->GetAttribute("action");
		const char* actionmap = pAdditionalBindDataNode->GetAttribute("actionmap");

		if (!action || (strlen(action) == 0))
		{
			GameWarning("CFrontEndKeyBindings::ReadAdditionalBindDataFromXML: Failed loading AdditionalBind for keybind: %s, must have action", binding.m_caption.c_str());
			continue;
		}

		if (!actionmap || (strlen(actionmap) == 0))
		{
			GameWarning("CFrontEndKeyBindings::ReadAdditionalBindDataFromXML: Failed loading AdditionalBind for keybind: %s, must have actionmap", binding.m_caption.c_str());
			continue;
		}

		SAdditionalBinding additionalBinding;
		additionalBinding.m_action = action;
		additionalBinding.m_actionmap = actionmap;
		binding.m_additionalBindings.push_back(additionalBinding);
	}
}



//////////////////////////////////////////////////////////////////////////
