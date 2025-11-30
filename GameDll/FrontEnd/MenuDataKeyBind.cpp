#include "StdAfx.h"

#include "FrontEnd/MenuDataKeyBind.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "IItemSystem.h"
#include "GameActions.h"
#include "TypeInfo_impl.h"

#define FLASHKEYBINDINGSARRAYSIZE 64 // 16 Keybindings at most on 1 page * 3 variables per keybinding, rounded up

//////////////////////////////////////////////////////////////////////////

void CMenuOptionsKeybindings::Announce(IFlashPlayer* pPlayer)
{
	CMenuApplyScreen::Announce(pPlayer);

	if(CFrontEndKeyBindings* pBindings = g_pGame->GetFlashMenu()->GetKeyBindings())
	{
		pBindings->AddListener(this);
	}
	UpdateKeybindings();

	// Highlight item in screen if mouse isn't visible, but also in keyboard control scheme, since using keyboard to navigate
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	if (pFlashFrontEnd)
	{
		IFlashPlayer* pFlashPlayer = pFlashFrontEnd->GetFlash();
		if (pFlashPlayer)
		{
			if(pFlashFrontEnd->GetCurControlScheme() == eControlScheme_Keyboard || !pFlashFrontEnd->IsMouseShowing())
			{
				pFlashPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("HighlightKeybindButton"), SFlashVarValue(0));
			}
		}
	}
}



void CMenuOptionsKeybindings::Close()
{
	if(CFrontEndKeyBindings* pBindings = g_pGame->GetFlashMenu()->GetKeyBindings())
	{
		pBindings->RemoveListener(this);
	}

	CMenuApplyScreen::Close();
}



void CMenuOptionsKeybindings::PushData()
{
	CFrontEndKeyBindings* pBindings = g_pGame->GetFlashMenu()->GetKeyBindings();
	IFlashPlayer* pPlayer = g_pGame->GetFlashMenu()->GetFlash();
	CRY_ASSERT(pPlayer != NULL);

	if(pBindings)
	{
		CryFixedStringT<64> tempKeyFormatting;
		CryFixedStringT<64> tempActionFormatting;

		CryFixedArray<CryFixedStringT<64>, FLASHKEYBINDINGSARRAYSIZE> fixedPushArray;
		std::vector<const char*> pushArray;
		pushArray.reserve(FLASHKEYBINDINGSARRAYSIZE);

		const int numGroups = pBindings->NumKeyBindGroups();
		for(int group=0; group<numGroups; ++group)
		{
			const char* groupCaptionName = pBindings->GetKeyBindGroupCaptionName(group);

			fixedPushArray.clear();
			pushArray.clear();
			SFlashVarValue pArgs[] = { groupCaptionName, 0 };
			pPlayer->Invoke(FRONTEND_SUBSCREEN_PATH_SET("UpdateStatsGroup"), pArgs, ARRAY_COUNT(pArgs));

			const int numBindings = pBindings->NumKeyBindings(group);
			for(int i=0; i<numBindings; ++i)
			{
				CFrontEndKeyBindings::SKeyBinding* binding = pBindings->GetKeyBinding(group, i);
				if(binding)
				{
					const char* keyName = NULL;
					if (binding->m_bHasChangedKey)
					{
						keyName = binding->m_changedkey;
					}
					else
					{
						keyName = binding->m_key;
					}

					if (strlen(keyName) != 0)
					{
						tempKeyFormatting.Format("@cc_%s", keyName);
					}
					else // Can have empty keys if have cleared keys
					{
						tempKeyFormatting = "";
					}

					tempActionFormatting.Format("%s|%s", binding->m_actionmap.c_str(), binding->m_action.c_str());

					fixedPushArray.push_back(binding->m_caption.c_str());
					fixedPushArray.push_back(tempKeyFormatting.c_str());
					fixedPushArray.push_back(tempActionFormatting.c_str());
				}
			}

			int arraySize = fixedPushArray.size();
			if(arraySize > 0)
			{
				for (int arrayIndex = 0; arrayIndex<arraySize; ++arrayIndex)
				{
					pushArray.push_back(fixedPushArray[arrayIndex].c_str());
				}

				pPlayer->SetVariableArray(FVAT_ConstStrPtr, FRONTEND_SUBSCREEN_PATH_SET("m_allValues"), 0, &pushArray[0], pushArray.size());
			}

			pPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("UpdateStatsGroupDone"));
		}

		pPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("OnFinishedUpdating"));
	}
}



void CMenuOptionsKeybindings::UpdateKeybindings()
{
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	if (pFlashFrontEnd)
	{
		IFlashPlayer* pFlashPlayer = pFlashFrontEnd->GetFlash();
		if (pFlashPlayer)
		{
			PushData();
		}
	}
}



void CMenuOptionsKeybindings::OnKeyBindingsChanged()
{
	UpdateKeybindings();
}

CMenuObject* CMenuOptionsKeybindings::InitializeChild(const XmlNodeRef paramNode)
{
	CRY_ASSERT(paramNode != NULL);
	if (paramNode == NULL)
		return NULL;

	CMenuObject* pCreatedObject = NULL;
	const char* childName = paramNode->getTag();

	if (!stricmp(childName, "BackButton"))
	{
		CBackButton* pBackButton = new CBackButton();
		m_pBackButton = pBackButton;
		pCreatedObject = pBackButton;
		CRY_ASSERT(pCreatedObject != NULL);
	}
	else if (!stricmp(childName, "ApplyButton"))
	{
		CApplyButton* pApplyButton = new CApplyButton();
		m_pApplyButton = pApplyButton;
		pCreatedObject = pApplyButton;
		CRY_ASSERT(pCreatedObject != NULL);
	}
	else if (!stricmp(childName, "DefaultButton"))
	{
		CDefaultButton* pDefaultButton = new CDefaultButton();
		m_pDefaultButton = pDefaultButton;
		pCreatedObject = pDefaultButton;
		CRY_ASSERT(pCreatedObject != NULL);
	}

	if (pCreatedObject)
	{
		pCreatedObject->Initialize(paramNode);
		m_objects.push_back(pCreatedObject);
		return pCreatedObject;
	}

	return CMenuApplyScreen::InitializeChild(paramNode);
}

void CMenuOptionsKeybindings::OnCommand(const char* command, const char* param)
{
	CMenuApplyScreen::OnCommand(command, param);

	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	if (pFlashFrontEnd)
	{
		IFlashPlayer* pFlashPlayer = pFlashFrontEnd->GetFlash();
		if (pFlashPlayer)
		{
			if(strcmpi(command, "update_keybind") == 0)
			{
				UpdateKeybindings();
			}
			else if (stricmp(command, "default_settings")==0)
			{
				ResetToDefault();
			}
		}
	}
}



bool CMenuOptionsKeybindings::OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent)
{
	const CGameActions& actions = g_pGame->Actions();

	if (action == actions.menu_default)
	{
		ResetToDefault();
		return true;
	}

	return CMenuApplyScreen::OnAction(action, activationMode, value, inputEvent);
}



void CMenuOptionsKeybindings::ResetToDefault()
{
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	CRY_ASSERT(pFlashFrontEnd != NULL);
	CFrontEndKeyBindings* pKeyBindings = pFlashFrontEnd->GetKeyBindings();
	CRY_ASSERT(pKeyBindings != NULL);
	pKeyBindings->ResetToDefault();
}
