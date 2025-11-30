#include "StdAfx.h"

#include "FrontendUtils.h"
#include "PersistantStats.h"

#include "TypeInfo_impl.h" // ARRAY_COUNT
#include <IFlashPlayer.h>
#include "HUD/HUDUtils.h"
#include <StringUtils.h>
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FlashFrontEndTypes.h"
#include "HUD/ControllerButtons.h"
#include "GameActions.h"

void FrontEndUtils::AddButton( IFlashPlayer* pPlayer, const char* caption, const char* tooltip, const char* onPressAction, const SFlashVarValue& onPressParam, const bool disable, const char* onHighlightAction, const SFlashVarValue& onHighlightParam )
{
	SFlashVarValue buttonData[7] = {
		  caption
		, tooltip
		, onPressAction
		, onPressParam
		, disable
		, onHighlightAction
		, onHighlightParam
	};

	assert(pPlayer);
	if(pPlayer)
	{
		pPlayer->Invoke("addButton", buttonData, ARRAY_COUNT(buttonData) );
	}
}

void FrontEndUtils::AddNewButton( IFlashPlayer* pPlayer, const char* caption, const char* tooltip, const char* onPressAction, const SFlashVarValue& onPressParam, const bool disable, const char* onHighlightAction, const SFlashVarValue& onHighlightParam, bool isNew )
{
	SFlashVarValue buttonData[8] = {
		caption
		, tooltip
		, onPressAction
		, onPressParam
		, disable
		, onHighlightAction
		, onHighlightParam
		,	isNew
	};

	assert(pPlayer);
	if(pPlayer)
	{
		pPlayer->Invoke("addNewDisplayButton", buttonData, ARRAY_COUNT(buttonData) );
	}
}

void FrontEndUtils::AddButtonAction( IFlashPlayer* pPlayer, const char* caption, const char* onPressAction, const SFlashVarValue& onPressParam )
{
	SFlashVarValue argsButtonAction[3] = {caption, onPressAction, onPressParam};

	assert(pPlayer);
	if(pPlayer)
	{
		pPlayer->Invoke("addButtonAction", argsButtonAction, 3);
	}
};

void FrontEndUtils::AddLockedButton( IFlashPlayer* pPlayer, const char* title, const char* caption, const char* onPressAction, const SFlashVarValue& onPressParam, const char* onLockedAction, const SFlashVarValue& onLockedParam, const char* onHighlightAction, const SFlashVarValue& onHighlightParam )
{
	SFlashVarValue buttonData[8] = {
		title
		, caption
		, onPressAction
		, onPressParam
		, onLockedAction
		, onLockedParam
		, onHighlightAction
		, onHighlightParam
	};

	assert(pPlayer);
	if(pPlayer)
	{
		pPlayer->Invoke("addLockedButton", buttonData, ARRAY_COUNT(buttonData) );
	}
}

void FrontEndUtils::AddFriendListButton( IFlashPlayer* pPlayer, const char* title, const char* caption, const char* onPressAction, const SFlashVarValue& onPressParam, const char* onHighlightAction, const SFlashVarValue& onHighlightParam, const bool online, const bool hasMessage )
{
	SFlashVarValue argsButton[8] = {
		title
		, caption
		, onPressAction 
		, onPressParam
		, onHighlightAction
		, onHighlightParam
		, online
		, hasMessage
	};

	assert(pPlayer);
	if(pPlayer)
	{
		pPlayer->Invoke("addFriendListButton", argsButton, ARRAY_COUNT(argsButton));
	}
}


void FrontEndUtils::AddAssessmentButton( IFlashPlayer* pPlayer, const char* caption, const char* tooltip, const char* onPressAction, const SFlashVarValue& onPressParam, const char* onHighlightAction, const SFlashVarValue& onHighlightParam, const uint32 assessmentLevel, const uint32 assessmentTotalLevel )
{
	SFlashVarValue buttonData[] = {
		caption
		, tooltip
		, onPressAction
		, onPressParam
		, onHighlightAction
		, onHighlightParam
		, assessmentLevel
		, assessmentTotalLevel
	};

	assert(pPlayer);
	if(pPlayer)
	{
		pPlayer->Invoke("addAssessmentButton", buttonData, ARRAY_COUNT(buttonData) );
	}
}

void FrontEndUtils::AddPCButton( IFlashPlayer* pPlayer, const char* typeName, const char* forcedPCPos, const char* caption, const char* tooltip, const char* onPressAction, const SFlashVarValue& onPressParam, const bool disable, const char* onHighlightAction, const SFlashVarValue& onHighlightParam )
{
	SFlashVarValue buttonData[9] = {
		typeName
		, forcedPCPos
		, caption
		, tooltip
		, onPressAction
		, onPressParam
		, disable
		, onHighlightAction
		, onHighlightParam
	};

	assert(pPlayer);
	if(pPlayer)
	{
		pPlayer->Invoke("addPCButton", buttonData, ARRAY_COUNT(buttonData) );
	}
}


int FrontEndUtils::CountLevelsPerDifficulty(CPersistantStats* pStats, const EDifficulty difficulty)
{
	int num = 0;
	CryFixedStringT<32> lower;
	for(int i=0; i<s_numLevels; ++i)
	{
		lower = s_levelNames[i];
		lower.MakeLower();
		const int diff = pStats->GetStat(lower.c_str(), EMPS_SPLevelByDifficulty);
		if(diff>=(int)difficulty)
		{
			++num;
		}
	}
	return num;
}


//////////////////////////////////////////////////////////////////////////

int FrontEndUtils::DetermineInTextParseKeys(const TInteractiveMsgLocalizedStr& msg, SInteractiveMsgSpecialParseKeyData&	determinedSpecialParseKeyData)
{
	int nextFoundInTextIndex = msg.find(INTERACTIVEMSG_INTEXTPARSEKEY_START);
	int numInTextParseKeys = 0;
	while (nextFoundInTextIndex != -1)
	{
		const int actionStartIndex = nextFoundInTextIndex + INTERACTIVEMSG_INTEXTPARSEKEY_STARTSIZE;
		if (actionStartIndex == msg.length())
		{
			GameWarning("InteractiveMsg::DetermineInTextParseKeys: Detected InText input in str: %ls, but incomplete token", msg.c_str());
			return -1;
		}

		const int actionToActionMapSeparator = msg.find(INTERACTIVEMSG_INTEXTPARSEKEY_ACTIONSEPERATOR, actionStartIndex);
		if (actionToActionMapSeparator == -1)
		{
			GameWarning("InteractiveMsg::DetermineInTextParseKeys: Detected InText input in str: %ls, but missing action/actionmap separator", msg.c_str());
			return -1;
		}

		const int actionMapStartIndex = actionToActionMapSeparator + INTERACTIVEMSG_INTEXTPARSEKEY_ACTIONSEPERATORSIZE;
		const int endTokenIndex = msg.find(INTERACTIVEMSG_INTEXTPARSEKEY_END, actionMapStartIndex + INTERACTIVEMSG_INTEXTPARSEKEY_ENDSIZE);
		if (endTokenIndex == -1)
		{
			GameWarning("InteractiveMsg::DetermineInTextParseKeys: Detected InText input in str: %ls, but missing end token", msg.c_str());
			return -1;
		}

		SInteractiveMsgSingleSpecialParseKeyData parseKeyData;
		parseKeyData.m_iParseKeyFoundIndex = nextFoundInTextIndex;
		parseKeyData.m_iParseKeyEndIndex = endTokenIndex + INTERACTIVEMSG_INTEXTPARSEKEY_ENDSIZE - 1;
		s_dummyStr4 = msg.substr(actionStartIndex, (actionToActionMapSeparator - actionStartIndex)).c_str();
		CryStringUtils::WStrToUTF8(s_dummyStr4, s_dummyStr3);
		parseKeyData.m_action = s_dummyStr3.c_str();
		s_dummyStr4 = msg.substr(actionMapStartIndex, (endTokenIndex - actionMapStartIndex)).c_str();
		CryStringUtils::WStrToUTF8(s_dummyStr4, s_dummyStr3);
		parseKeyData.m_actionMap = s_dummyStr3.c_str();

		determinedSpecialParseKeyData.m_data.push_back(parseKeyData);

		numInTextParseKeys++;
		nextFoundInTextIndex = msg.find(INTERACTIVEMSG_INTEXTPARSEKEY_START, (endTokenIndex + 1));
	}

	return numInTextParseKeys;
}

bool FrontEndUtils::ReplaceActivationStr(TInteractiveMsgLocalizedStr& inOutStr, const int inputNum, const int activationMode)
{
	CRY_ASSERT(inputNum >= 1 && inputNum <= INTERACTIVEMSG_MAXSPECIALPARSEKEYS);

	CryFixedWStringT<16> actString = L"";
	int actStrSize = -1;
	int actFoundIndex = -1;
	int actNumber = -1; // act# corresponds to text strings ui_act#_press or ui_act#_hold

	// Substitute activation [act] (Backwards compatible same as [act1_input1]), [act1_input1], [act2_input1], [act1_input2], act2_input2] input strings
	if (inputNum == 1)
	{
		actFoundIndex = inOutStr.find(INTERACTIVEMSG_SPECIALPARSEACTIVATETYPEW_OLD_ACT1_INPUT1); // OLD type
		if (actFoundIndex != -1)
		{
			actString = INTERACTIVEMSG_SPECIALPARSEACTIVATETYPEW_OLD_ACT1_INPUT1;
			actStrSize = INTERACTIVEMSG_SPECIALPARSEACTIVATETYPEW_OLD_SIZE;
			actNumber = 1;
		}
		else // Now try new ones
		{
			actStrSize = INTERACTIVEMSG_SPECIALPARSEACTIVATETYPEW_SIZE;

			actFoundIndex = inOutStr.find(INTERACTIVEMSG_SPECIALPARSEACTIVATETYPEW_ACT1_INPUT1); // ACT1_INPUT1
			if (actFoundIndex != -1)
			{
				actString = INTERACTIVEMSG_SPECIALPARSEACTIVATETYPEW_ACT1_INPUT1;
				actNumber = 1;
			}
			else
			{
				actFoundIndex = inOutStr.find(INTERACTIVEMSG_SPECIALPARSEACTIVATETYPEW_ACT2_INPUT1); // ACT2_INPUT1
				if (actFoundIndex != -1)
				{
					actString = INTERACTIVEMSG_SPECIALPARSEACTIVATETYPEW_ACT2_INPUT1;
					actNumber = 2;
				}
			}
		}
	}
	else if (inputNum == 2)
	{
		actStrSize = INTERACTIVEMSG_SPECIALPARSEACTIVATETYPEW_SIZE;

		actFoundIndex = inOutStr.find(INTERACTIVEMSG_SPECIALPARSEACTIVATETYPEW_ACT1_INPUT2); // ACT1_INPUT2
		if (actFoundIndex != -1)
		{
			actString = INTERACTIVEMSG_SPECIALPARSEACTIVATETYPEW_ACT1_INPUT2;
			actNumber = 1;
		}
		else
		{
			actFoundIndex = inOutStr.find(INTERACTIVEMSG_SPECIALPARSEACTIVATETYPEW_ACT2_INPUT2); // ACT2_INPUT2
			if (actFoundIndex != -1)
			{
				actString = INTERACTIVEMSG_SPECIALPARSEACTIVATETYPEW_ACT2_INPUT2;
				actNumber = 2;
			}
		}
	}
	else
	{
		GameWarning("InteractiveMsg::ReplaceActivationStr: Failed to handle input #: %d", inputNum);
		return false;
	}

	if (actString.empty()) // Dont have any act strings
		return false;

	if (activationMode & eAAM_OnHold)
	{
		s_dummyStr1.Format("@ui_act%d_hold", actNumber);
	}
	else // Can add more cases here if needed later
	{
		s_dummyStr1.Format("@ui_act%d_press", actNumber);
	}

	s_dummyStr2 = CHUDUtils::LocalizeStringW(s_dummyStr1);
	inOutStr.replace(actFoundIndex, actStrSize, s_dummyStr2);

	return true;
}

void FrontEndUtils::ParseAndSetInteractiveText(const TInteractiveMsgLocalizedStr& msg, 
																							 TInteractiveMsgLocalizedStr& parsedMsg, 
																							 const SInteractiveMsgSpecialParseKeyData& specialParseKeyData, 
																							 const EControlScheme controlScheme,
																							 SInteractiveMsgFlashObjects& msgObjects)
{
	CRY_ASSERT(msgObjects.IsInited());
	if (!msgObjects.IsInited())
		return;

	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	CRY_ASSERT(pFlashFrontEnd);

	parsedMsg = msg;

	msgObjects.m_bButton1IsUseAction = false;
	msgObjects.m_bButton2IsUseAction = false;

	CryFixedStringT<32> rawString;
	CryFixedWStringT<64> parsedString;

	const TInteractiveMsgSingleSpecialParseKeyData& innerParseKeyData = specialParseKeyData.m_data;
	const size_t numParseData = MIN(innerParseKeyData.size(), INTERACTIVEMSG_MAXSPECIALPARSEKEYS);
	msgObjects.m_iNumButtonsSet = numParseData;

	if (numParseData == 0) // No special keys, just display text centered
	{
		msgObjects.m_pObjectRoot2DKeyboardMouseText->SetMember("htmlText", SFlashVarValue(parsedMsg.c_str()));
		msgObjects.m_pObjectRoot2DKeyboardMouse->SetVisible(true);
		msgObjects.m_pObjectRoot2DConsoleController->SetVisible(false);
	}
	else if (controlScheme == eControlScheme_Keyboard || 
					 controlScheme == eControlScheme_KeyboardMouse)
	{
		// Get localized key string, then replace the special char with it
		CryFixedWStringT<64> completeString;

		// Substitute special keys
		for (size_t i = 0; i < numParseData; i++)
		{
			const SInteractiveMsgSingleSpecialParseKeyData& singleSpecialParseKeyData = innerParseKeyData[i];
			const SActionInput* pInputData = pFlashFrontEnd->GetInputDataFromAction(singleSpecialParseKeyData.m_action, singleSpecialParseKeyData.m_actionMap, eControlScheme_KeyboardMouse);
			if (pInputData != NULL)
			{
				// Substitute activation [act] (Backwards compatible same as [act1_input1]), [act1_input1], [act2_input1], [act1_input2], act2_input2] input strings
				// act# corresponds to text strings ui_act#_press or ui_act#_hold
				if (i == 0)
				{
					FrontEndUtils::ReplaceActivationStr(parsedMsg, 1, pInputData->activationMode);
				}
				else if (i == 1) // 2nd input
				{
					FrontEndUtils::ReplaceActivationStr(parsedMsg, 2, pInputData->activationMode);
				}

				rawString.Format("@cc_%s", pInputData->input.c_str());
			}
			else
			{
				rawString = "?";
				CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "FrontEndUtils::ParseAndSetInteractiveText: Failed to find keyboard/mouse data for action %s, in actionmap: %s", singleSpecialParseKeyData.m_action.c_str(), singleSpecialParseKeyData.m_actionMap.c_str());
			}

			parsedString = CHUDUtils::LocalizeStringW(rawString);
			completeString.Format(L"<font color =\"" INTERACTIVEMSG_KEYBOARDKEYCOLORW L"\">%s</font>", parsedString.c_str()); // Set the text color
			parsedString = msg.substr(singleSpecialParseKeyData.m_iParseKeyFoundIndex, singleSpecialParseKeyData.m_iParseKeyEndIndex - singleSpecialParseKeyData.m_iParseKeyFoundIndex + 1).c_str();
			parsedMsg.replace(parsedString, completeString);
		}

		msgObjects.m_pObjectRoot2DKeyboardMouseText->SetMember("htmlText", SFlashVarValue(parsedMsg.c_str()));
		msgObjects.m_pObjectRoot2DKeyboardMouse->SetVisible(true);
		msgObjects.m_pObjectRoot2DConsoleController->SetVisible(false);
	}
	else if (controlScheme == eControlScheme_XBoxController ||
					 controlScheme == eControlScheme_PS3Controller )
	{
		if (numParseData == 1) // Only showing 1 input
		{
			const SInteractiveMsgSingleSpecialParseKeyData& singleSpecialParseKeyData = innerParseKeyData[0];

			// Break the string into 2 strings separated by the special parse key since the icon will show in the middle
			TInteractiveMsgLocalizedStr leftString;
			TInteractiveMsgLocalizedStr middleString;
			leftString = msg.substr(0, singleSpecialParseKeyData.m_iParseKeyFoundIndex).c_str();
			int nextStartPos = singleSpecialParseKeyData.m_iParseKeyEndIndex + 1; // Right pos starts char after the special parse key
			middleString = msg.substr(nextStartPos, msg.length() - nextStartPos).c_str();

			const SActionInput* pInputData = pFlashFrontEnd->GetInputDataFromAction(singleSpecialParseKeyData.m_action, singleSpecialParseKeyData.m_actionMap, controlScheme);
			if (pInputData != NULL)
			{
				bool bReplaced = ReplaceActivationStr(leftString, 1, pInputData->activationMode); // Substitute activation type (i.e. Press, Hold)

				// Need to account for all languages (English activation word could be left of icon, where German could be on the right side of the icon)
				if (!bReplaced)
				{
					ReplaceActivationStr(middleString, 1, pInputData->activationMode); // Substitute activation type (i.e. Press, Hold)
				}

				msgObjects.m_pButton->SetActionButton(singleSpecialParseKeyData.m_action, singleSpecialParseKeyData.m_actionMap);

				msgObjects.m_bButton1IsUseAction = IsUseHoldAction(singleSpecialParseKeyData.m_action.c_str());
			}
			else
			{
				CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "FrontEndUtils::ParseAndSetInteractiveText: Failed to find input data for action %s, in actionmap: %s", singleSpecialParseKeyData.m_action.c_str(), singleSpecialParseKeyData.m_actionMap.c_str());
			}

			msgObjects.m_pObjectRoot2DConsoleControllerTextLeft->SetText(leftString.c_str());
			msgObjects.m_pObjectRoot2DConsoleControllerTextRight->SetText("");
			msgObjects.m_pObjectRoot2DConsoleControllerTextMiddle->SetText(middleString.c_str());
		}
		else // Max is 2 for now
		{
			const SInteractiveMsgSingleSpecialParseKeyData& firstSpecialParseKeyData = innerParseKeyData[0];
			const SInteractiveMsgSingleSpecialParseKeyData& secondSpecialParseKeyData = innerParseKeyData[1];

			const SActionInput* pFirstInputData = pFlashFrontEnd->GetInputDataFromAction(firstSpecialParseKeyData.m_action, firstSpecialParseKeyData.m_actionMap, controlScheme);
			if (pFirstInputData == NULL)
			{
				CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "FrontEndUtils::ParseAndSetInteractiveText: Failed to find input data for action %s, in actionmap: %s", firstSpecialParseKeyData.m_action.c_str(), firstSpecialParseKeyData.m_actionMap.c_str());
			}

			const SActionInput* pSecondInputData = pFlashFrontEnd->GetInputDataFromAction(secondSpecialParseKeyData.m_action, secondSpecialParseKeyData.m_actionMap, controlScheme);
			if (pSecondInputData == NULL)
			{
				CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "FrontEndUtils::ParseAndSetInteractiveText: Failed to find input data for action %s, in actionmap: %s", secondSpecialParseKeyData.m_action.c_str(), secondSpecialParseKeyData.m_actionMap.c_str());
			}

			// Break the string into 3 strings separated by the special parse keys since the icons will show
			TInteractiveMsgLocalizedStr leftString;
			TInteractiveMsgLocalizedStr rightString;
			TInteractiveMsgLocalizedStr middleString;
			leftString = msg.substr(0, firstSpecialParseKeyData.m_iParseKeyFoundIndex).c_str();
			int nextStartPos = firstSpecialParseKeyData.m_iParseKeyEndIndex + 1; // Start pos starts char after the special parse key
			middleString = msg.substr(nextStartPos, (secondSpecialParseKeyData.m_iParseKeyFoundIndex - nextStartPos)).c_str();
			nextStartPos = secondSpecialParseKeyData.m_iParseKeyEndIndex + 1;
			rightString = msg.substr(nextStartPos, msg.length() - nextStartPos).c_str();

			// Substitute activation type (i.e. Press, Hold)
			if (pFirstInputData != NULL)
			{
				// Need to account for all languages (English activation word could be left of icon, where German could be on the right side of the icon)
				bool bReplaced = ReplaceActivationStr(leftString, 1, pFirstInputData->activationMode);
				if (!bReplaced)
				{
					ReplaceActivationStr(middleString, 1, pFirstInputData->activationMode);
				}
			}
			if (pSecondInputData != NULL)
			{
				// Need to account for all languages (English activation word could be left of icon, where German could be on the right side of the icon)
				bool bReplaced = ReplaceActivationStr(middleString, 2, pSecondInputData->activationMode);
				if (!bReplaced)
				{
					ReplaceActivationStr(rightString, 2, pSecondInputData->activationMode);
				}
			}

			msgObjects.m_pObjectRoot2DConsoleControllerTextLeft->SetText(leftString.c_str());
			msgObjects.m_pObjectRoot2DConsoleControllerTextRight->SetText(rightString.c_str());
			msgObjects.m_pObjectRoot2DConsoleControllerTextMiddle->SetText(middleString.c_str());

			msgObjects.m_pButton->SetActionButton(firstSpecialParseKeyData.m_action, firstSpecialParseKeyData.m_actionMap);
			msgObjects.m_pButton2->SetActionButton(secondSpecialParseKeyData.m_action, secondSpecialParseKeyData.m_actionMap);

			msgObjects.m_bButton1IsUseAction = IsUseHoldAction(firstSpecialParseKeyData.m_action.c_str());
			msgObjects.m_bButton2IsUseAction = IsUseHoldAction(secondSpecialParseKeyData.m_action.c_str());
		}

		msgObjects.m_pObjectRoot2DKeyboardMouse->SetVisible(false);
	}
	else
	{
		CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "FrontEndUtils::ParseAndSetInteractiveText: Can't handle control scheme");
	}
}

void FrontEndUtils::CenterInteractiveText(SInteractiveMsgFlashObjects& msgObjects, const EControlScheme controlScheme)
{
	CRY_ASSERT(msgObjects.IsInited());
	if (msgObjects.IsInited())
	{
		// Currently centering is only needed for console buttons since for plain text / keyboard its auto centered from flash
		if (msgObjects.m_iNumButtonsSet > 0)
		{
			switch (controlScheme)
			{
			case eControlScheme_XBoxController:
			case eControlScheme_PS3Controller:
				{
					// Centered around center of MIDDLETEXT SO NEED TO OFFSET

					// Center console text fields and button
					SFlashVarValue leftTextWidth(0), middleTextWidth(0), buttonWidth(0);
					SFlashDisplayInfo buttonDisplayInfo, leftDisplayInfo, middleDisplayInfo, outerDisplayInfo;

					msgObjects.m_pObjectRoot2DConsoleControllerButton->GetDisplayInfo(buttonDisplayInfo);
					msgObjects.m_pObjectRoot2DConsoleControllerTextLeft->GetDisplayInfo(leftDisplayInfo);
					msgObjects.m_pObjectRoot2DConsoleControllerTextMiddle->GetDisplayInfo(middleDisplayInfo);
					msgObjects.m_pObjectRoot2DConsoleController->GetDisplayInfo(outerDisplayInfo);

					msgObjects.m_pObjectRoot2DConsoleControllerButton->GetMember("_width", buttonWidth);
					msgObjects.m_pObjectRoot2DConsoleControllerTextLeft->GetMember("_width", leftTextWidth);
					msgObjects.m_pObjectRoot2DConsoleControllerTextMiddle->GetMember("_width", middleTextWidth);

					float outerXPos = 0; // Leftmost side at center

					const float fMiddleTextWidth = (float)middleTextWidth.GetDouble();
					const float fLeftTextWidth = (float)leftTextWidth.GetDouble();
					const float fButtonWidth = (float)buttonWidth.GetDouble();
					const float fHalfButtonWidth = fButtonWidth * 0.5f;

					// Manually set all the pos going out from left at 0
					// Relative pos of left text fields is left, buttons are center
					float newPos = 0;
					leftDisplayInfo.SetX(newPos);
					msgObjects.m_pObjectRoot2DConsoleControllerTextLeft->SetDisplayInfo(leftDisplayInfo);
					const float paddingButton1 = msgObjects.m_bButton1IsUseAction ? INTERACTIVEMSG_CONTROLLERBUTTON_USEHOLD_NUMPIXELSBETWEENTEXT : INTERACTIVEMSG_CONTROLLERBUTTON_NUMPIXELSBETWEENTEXT;
					newPos = fLeftTextWidth + paddingButton1 + fHalfButtonWidth;
					buttonDisplayInfo.SetX(newPos);
					msgObjects.m_pObjectRoot2DConsoleControllerButton->SetDisplayInfo(buttonDisplayInfo);
					newPos += fHalfButtonWidth + paddingButton1;
					middleDisplayInfo.SetX(newPos);
					msgObjects.m_pObjectRoot2DConsoleControllerTextMiddle->SetDisplayInfo(middleDisplayInfo);
					newPos += fMiddleTextWidth;

					if (msgObjects.m_iNumButtonsSet == 1)
					{
						// It looks like LEFTTEXT->BUTTON->MIDDLETEXT

						// newPos = width
						outerXPos -= (newPos * 0.5f); // Add offset to center

						msgObjects.m_pButton->SetVisible(true);
						msgObjects.m_pButton2->SetVisible(false);
					}
					else // Current max is 2 buttons
					{
						SFlashVarValue rightTextWidth(0), button2Width(0);
						SFlashDisplayInfo rightDisplayInfo, button2DisplayInfo;
						msgObjects.m_pObjectRoot2DConsoleControllerTextRight->GetDisplayInfo(rightDisplayInfo);
						msgObjects.m_pObjectRoot2DConsoleControllerButton2->GetDisplayInfo(button2DisplayInfo);
						msgObjects.m_pObjectRoot2DConsoleControllerTextRight->GetMember("_width", rightTextWidth);
						msgObjects.m_pObjectRoot2DConsoleControllerButton2->GetMember("_width", button2Width);

						// It looks like LEFTTEXT->BUTTON->MIDDLETEXT->BUTTON2->RIGHTTEXT

						const float fButton2Width = (float)button2Width.GetDouble();
						const float fHalfButton2Width = fButton2Width * 0.5f;
						const float fRightTextWidth = (float)rightTextWidth.GetDouble();
						const float farthestLeftPos = newPos;

						const float paddingButton2 = msgObjects.m_bButton2IsUseAction ? INTERACTIVEMSG_CONTROLLERBUTTON_USEHOLD_NUMPIXELSBETWEENTEXT : INTERACTIVEMSG_CONTROLLERBUTTON_NUMPIXELSBETWEENTEXT;
						newPos += paddingButton2 + fHalfButton2Width;
						button2DisplayInfo.SetX(newPos);
						msgObjects.m_pObjectRoot2DConsoleControllerButton2->SetDisplayInfo(button2DisplayInfo);
						newPos += fHalfButton2Width + paddingButton2;
						rightDisplayInfo.SetX(newPos);
						msgObjects.m_pObjectRoot2DConsoleControllerTextRight->SetDisplayInfo(rightDisplayInfo);

						const float totalWidth = newPos + fRightTextWidth;
						outerXPos -= (totalWidth * 0.5f); // Add offset to center

						msgObjects.m_pButton->SetVisible(true);
						msgObjects.m_pButton2->SetVisible(true);
					}

					outerDisplayInfo.SetX(outerXPos);
					msgObjects.m_pObjectRoot2DConsoleController->SetDisplayInfo(outerDisplayInfo);
					msgObjects.m_pObjectRoot2DConsoleController->SetVisible(true); // Now its ok to show
				}
				break;
			}
		}
	}
}

bool FrontEndUtils::IsUseHoldAction(const char* pActionId)
{
	if (gEnv->bMultiplayer) // Button hold display is in MP only for now pending SP taking a look. Remove this check for if it's wanted in SP
	{
		if (pActionId)
		{
			const CGameActions& actions = g_pGame->Actions();
			if (actions.use == pActionId || actions.itemPickup == pActionId)
			{
				return true;
			}
		}
	}

	return false;
}


bool FrontEndUtils::IsMovementKey(const EKeyId keyId)
{
	const bool isMovementInput = (
		keyId == eKI_MouseX ||
		keyId == eKI_MouseY ||
		keyId == eKI_MouseZ ||
		keyId == eKI_XI_ThumbLX ||
		keyId == eKI_XI_ThumbLY ||
		keyId == eKI_XI_ThumbRX ||
		keyId == eKI_XI_ThumbRY ||
		keyId == eKI_XI_ThumbLRight ||
		keyId == eKI_XI_ThumbLLeft ||
		keyId == eKI_XI_ThumbLUp ||
		keyId == eKI_XI_ThumbLDown ||
		keyId == eKI_XI_ThumbRRight ||
		keyId == eKI_XI_ThumbRLeft ||
		keyId == eKI_XI_ThumbRUp ||
		keyId == eKI_XI_ThumbRDown ||
		keyId == eKI_PS3_StickLX ||
		keyId == eKI_PS3_StickLY ||
		keyId == eKI_PS3_StickRX ||
		keyId == eKI_PS3_StickRY
		);
	return isMovementInput;
}

void FrontEndUtils::ClearResources()
{
	stl::free_container(s_dummyStr3);
	stl::free_container(s_dummyStr4);
}