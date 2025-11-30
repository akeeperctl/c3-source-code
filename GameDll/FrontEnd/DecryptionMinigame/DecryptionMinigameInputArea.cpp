#include "StdAfx.h"

#include "FrontEnd/DecryptionMinigame/DecryptionMinigameInputArea.h"

#include "IFlashPlayer.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "HUD/HUDUtils.h"
#include "GameActions.h"

//////////////////////////////////////////////////////////////////////////

#define INPUTAREANORMAL_PATH "InputAreaContainer.InputAreaNormal_"
#define INPUTAREACODESUB_PATH "InputAreaContainer.InputAreaCodeSub_"

//////////////////////////////////////////////////////////////////////////

CDecryptionMinigameInputArea::~CDecryptionMinigameInputArea()
{
	Deinit();
}

bool CDecryptionMinigameInputArea::Init(const int iDataIndex, IFlashPlayer* pFlashplayer, const char* szRootPath, const char* szInputAreaRoot, const int iNumCodeSubs)
{
	CRY_ASSERT(iDataIndex >= 0);
	CRY_ASSERT(pFlashplayer != NULL);
	if (iDataIndex >= 0 && pFlashplayer)
	{
		CryFixedStringT<DECRYPTIONMINIGAME_FORMATSTRLENGTH> formatPath;

		formatPath.Format("%s.addNormalInputArea", szRootPath);
		pFlashplayer->Invoke0(formatPath.c_str());
		formatPath.Format("%s.%s%d", szInputAreaRoot, INPUTAREANORMAL_PATH, iDataIndex);
		FE_FLASHVAROBJ_REG(pFlashplayer, formatPath.c_str(), m_codeOnlyArea.m_pRoot);
		formatPath.Format("%s.%s%d.InputCodeEntered", szInputAreaRoot, INPUTAREANORMAL_PATH, iDataIndex);
		FE_FLASHVAROBJ_REG(pFlashplayer, formatPath.c_str(), m_codeOnlyArea.m_pInputCodeEntered);
		formatPath.Format("%s.%s%d.InputCodeNotEntered", szInputAreaRoot, INPUTAREANORMAL_PATH, iDataIndex);
		FE_FLASHVAROBJ_REG(pFlashplayer, formatPath.c_str(), m_codeOnlyArea.m_pInputCodeNotEntered);
		formatPath.Format("%s.%s%d.ProgressBar.ProgressBar", szInputAreaRoot, INPUTAREANORMAL_PATH, iDataIndex);
		FE_FLASHVAROBJ_REG(pFlashplayer, formatPath.c_str(), m_codeOnlyArea.m_pProgressBar);
		formatPath.Format("%s.%s%d.Arrow_GFX", szInputAreaRoot, INPUTAREANORMAL_PATH, iDataIndex);
		FE_FLASHVAROBJ_REG(pFlashplayer, formatPath.c_str(), m_codeOnlyArea.m_pArrow_GFX);
		formatPath.Format("%s.%s%d.Background_GFX", szInputAreaRoot, INPUTAREANORMAL_PATH, iDataIndex);
		FE_FLASHVAROBJ_REG(pFlashplayer, formatPath.c_str(), m_codeOnlyArea.m_pBackground_GFX);

		formatPath.Format("%s.addCodeSubInputArea", szRootPath);
		pFlashplayer->Invoke0(formatPath.c_str());
		formatPath.Format("%s.%s%d.CodeSubContainerNotEntered", szInputAreaRoot, INPUTAREACODESUB_PATH, iDataIndex);
		FE_FLASHVAROBJ_REG(pFlashplayer, formatPath.c_str(), m_pCodeSubsNotEnteredRoot);
		formatPath.Format("%s.%s%d.CodeSubContainerEntered", szInputAreaRoot, INPUTAREACODESUB_PATH, iDataIndex);
		FE_FLASHVAROBJ_REG(pFlashplayer, formatPath.c_str(), m_pCodeSubsEnteredRoot);

		formatPath.Format("%s.%s%d", szInputAreaRoot, INPUTAREACODESUB_PATH, iDataIndex);
		FE_FLASHVAROBJ_REG(pFlashplayer, formatPath.c_str(), m_codeWithSubArea.m_pRoot);
		formatPath.Format("%s.%s%d.InputCodeEntered", szInputAreaRoot, INPUTAREACODESUB_PATH, iDataIndex);
		FE_FLASHVAROBJ_REG(pFlashplayer, formatPath.c_str(), m_codeWithSubArea.m_pInputCodeEntered);
		formatPath.Format("%s.%s%d.InputCodeNotEntered", szInputAreaRoot, INPUTAREACODESUB_PATH, iDataIndex);
		FE_FLASHVAROBJ_REG(pFlashplayer, formatPath.c_str(), m_codeWithSubArea.m_pInputCodeNotEntered);
		formatPath.Format("%s.%s%d.ProgressBar.ProgressBar", szInputAreaRoot, INPUTAREACODESUB_PATH, iDataIndex);
		FE_FLASHVAROBJ_REG(pFlashplayer, formatPath.c_str(), m_codeWithSubArea.m_pProgressBar);
		formatPath.Format("%s.%s%d.Arrow_GFX", szInputAreaRoot, INPUTAREACODESUB_PATH, iDataIndex);
		FE_FLASHVAROBJ_REG(pFlashplayer, formatPath.c_str(), m_codeWithSubArea.m_pArrow_GFX);
		formatPath.Format("%s.%s%d.Background_GFX", szInputAreaRoot, INPUTAREACODESUB_PATH, iDataIndex);
		FE_FLASHVAROBJ_REG(pFlashplayer, formatPath.c_str(), m_codeWithSubArea.m_pBackground_GFX);

		m_codeOnlyArea.m_pRoot->SetMember("DataIndex", SFlashVarValue(iDataIndex));
		m_codeWithSubArea.m_pRoot->SetMember("DataIndex", SFlashVarValue(iDataIndex));

		m_iDataIndex = iDataIndex;
		m_pFlashPlayer = pFlashplayer;

		m_codeOnlyArea.m_pRoot->SetVisible(false);
		m_codeWithSubArea.m_pRoot->SetVisible(false);

		if (!InitCodeSubs(pFlashplayer, szRootPath, szInputAreaRoot, iNumCodeSubs))
		{
			Deinit();
			return false;
		}

		return true;
	}

	return false;
}

void CDecryptionMinigameInputArea::Deinit()
{
	FE_FLASHOBJ_SAFERELEASE(m_codeOnlyArea.m_pRoot);
	FE_FLASHOBJ_SAFERELEASE(m_codeOnlyArea.m_pInputCodeEntered);
	FE_FLASHOBJ_SAFERELEASE(m_codeOnlyArea.m_pInputCodeNotEntered);
	FE_FLASHOBJ_SAFERELEASE(m_codeOnlyArea.m_pProgressBar);
	FE_FLASHOBJ_SAFERELEASE(m_codeOnlyArea.m_pArrow_GFX);
	FE_FLASHOBJ_SAFERELEASE(m_codeOnlyArea.m_pBackground_GFX);

	FE_FLASHOBJ_SAFERELEASE(m_pCodeSubsNotEnteredRoot);
	FE_FLASHOBJ_SAFERELEASE(m_pCodeSubsEnteredRoot);

	FE_FLASHOBJ_SAFERELEASE(m_codeWithSubArea.m_pRoot);
	FE_FLASHOBJ_SAFERELEASE(m_codeWithSubArea.m_pInputCodeEntered);
	FE_FLASHOBJ_SAFERELEASE(m_codeWithSubArea.m_pInputCodeNotEntered);
	FE_FLASHOBJ_SAFERELEASE(m_codeWithSubArea.m_pProgressBar);
	FE_FLASHOBJ_SAFERELEASE(m_codeWithSubArea.m_pArrow_GFX);
	FE_FLASHOBJ_SAFERELEASE(m_codeWithSubArea.m_pBackground_GFX);

	DeInitCodeSubs();

	m_iDataIndex = -1;
	m_pFlashPlayer = NULL;
}

bool CDecryptionMinigameInputArea::OnInputEventUI(const SInputEvent &rInputEvent)
{
	if(gEnv->pConsole->GetStatus())
		return false;

	if (m_state == eInputAreaState_Running)
	{
		if (IsRawInputMatchCode(rInputEvent))
		{
			InputCodeFromRawInput(rInputEvent);
		}
	}
	else if (m_state == eInputAreaState_RunningSelected)
	{
		if (IsRawInputMatchCode(rInputEvent))
		{
			InputCodeFromRawInput(rInputEvent);
		}
		else
		{
			SetState(eInputAreaState_Failure);
		}
	}

	return false;
}

bool CDecryptionMinigameInputArea::OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent)
{
	if (m_state == eInputAreaState_Running)
	{
		// Support keyboard through actions for now
		if (IsRawInputMatchKeyName(inputEvent))
		{
			InputCodeFromRawInput(inputEvent);
		}
		else
		{
			const char* szAction = action.c_str();
			if (IsActionInputMatchCodeSub(szAction))
			{
				InputCodeFromCodeSub(szAction);
			}
		}
	}
	else if (m_state == eInputAreaState_RunningSelected)
	{
		// Support keyboard through actions for now
		if (IsRawInputMatchKeyName(inputEvent))
		{
			InputCodeFromRawInput(inputEvent);
		}
		else
		{
			const char* szAction = action.c_str();
			if (IsActionInputMatchCodeSub(szAction))
			{
				InputCodeFromCodeSub(szAction);
			}
			else
			{
				SetState(eInputAreaState_Failure);
			}
		}
	}

	return false;
}

void CDecryptionMinigameInputArea::OnControlSchemeChanged(const EControlScheme controlScheme)
{
	if (controlScheme == eControlScheme_Keyboard || controlScheme == eControlScheme_KeyboardMouse)
	{
		m_codeOnlyArea.m_pRoot->SetVisible(true);
		m_codeWithSubArea.m_pRoot->SetVisible(false);
	}
	else
	{
		m_codeOnlyArea.m_pRoot->SetVisible(false);
		m_codeWithSubArea.m_pRoot->SetVisible(true);

		// All buttons in code subs need an update (Fixes cases where entered with keyboard scheme, then switching to controller
		TActiveCodeSubs::iterator iter = m_activeCodeSubs.begin();
		TActiveCodeSubs::const_iterator iterEnd = m_activeCodeSubs.end();
		for (; iter != iterEnd; ++iter)
		{
			SCodeSub* pCodeSub = *iter;
			CRY_ASSERT(pCodeSub != NULL);
			pCodeSub->m_codeSubEnteredButton.UpdateActionButton(controlScheme);
			pCodeSub->m_codeSubNotEnteredButton.UpdateActionButton(controlScheme);
		}
	}
}

void CDecryptionMinigameInputArea::SetState(const EInputAreaState state)
{
	if (m_state != state)
	{
		m_state = state;

		CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
		CRY_ASSERT(pFlashFrontEnd != NULL);

		switch (state)
		{
		case eMinigameState_None:
			{
				m_pCodeSubsNotEnteredRoot->SetVisible(true);
				m_pCodeSubsEnteredRoot->SetVisible(true);
				ClearCodeSubs();
				SetVisualState(eInputAreaVisualState_None);
			}
			break;
		case eInputAreaState_Running:
			{
				m_pCodeSubsNotEnteredRoot->SetVisible(true);
				m_pCodeSubsEnteredRoot->SetVisible(true);
				const EControlScheme controlScheme = pFlashFrontEnd->GetCurControlScheme();
				if (controlScheme == eControlScheme_Keyboard || controlScheme == eControlScheme_KeyboardMouse)
				{
					m_codeOnlyArea.m_pRoot->SetVisible(true);
				}
				else
				{
					m_codeWithSubArea.m_pRoot->SetVisible(true);
				}

				SetVisualState(eInputAreaVisualState_Early);
			}
			break;
		case eInputAreaState_RunningSelected:
			{
				m_pCodeSubsNotEnteredRoot->SetVisible(true);
				m_pCodeSubsEnteredRoot->SetVisible(true);
				SetVisualState(GetVisualState(), true); // Refreshes since need change frame even though visual state is same
			}
			break;
		case eInputAreaState_Failure:
			{
				m_pCodeSubsNotEnteredRoot->SetVisible(false);
				m_pCodeSubsEnteredRoot->SetVisible(false);

				SetVisualState(eInputAreaVisualState_Failure);

				m_iCurCodePos = 0;
				m_iCurCodeSubPos = 0;

				const wchar_t* szCode = m_code.c_str();
				m_codeOnlyArea.m_pRoot->SetMember("CodeNotEnteredText",SFlashVarValue(szCode));
				m_codeOnlyArea.m_pRoot->SetMember("CodeEnteredText",SFlashVarValue(szCode));
				m_codeWithSubArea.m_pRoot->SetMember("CodeNotEnteredText",SFlashVarValue(szCode));
				m_codeWithSubArea.m_pRoot->SetMember("CodeEnteredText",SFlashVarValue(szCode));

				TActiveCodeSubs::iterator iter = m_activeCodeSubs.begin();
				TActiveCodeSubs::const_iterator iterEnd = m_activeCodeSubs.end();
				for (; iter != iterEnd; ++iter)
				{
					SCodeSub* pCodeSub = *iter;
					CRY_ASSERT(pCodeSub != NULL);
					pCodeSub->m_pCodeSubNotEnteredRoot->SetVisible(true);
					pCodeSub->m_pCodeSubEnteredRoot->SetVisible(true);
				}
			}
			break;
		case eInputAreaState_Complete:
			{
				m_pCodeSubsNotEnteredRoot->SetVisible(false);
				m_pCodeSubsEnteredRoot->SetVisible(false);

				SetVisualState(eInputAreaVisualState_Complete);
			}
			break;
		}

		if (state != eInputAreaState_None)
		{
			m_pFlashPlayer->Advance(0.0f);
		}
	}
}

void CDecryptionMinigameInputArea::SetVisualState(const EInputAreaVisualState state, bool bForce)
{
	if (m_visualState != state || bForce)
	{
		m_visualState = state;

		SetInputAreaAlpha(100.0f); // Ensure alpha is reset
		m_bFlashedIn = true;
		m_fCurFlashTime = 0.0f;

		CryFixedStringT<16> frameName;

		switch (state)
		{
		case eInputAreaVisualState_None:
			{
				m_codeOnlyArea.m_pRoot->SetVisible(false);
				m_codeWithSubArea.m_pRoot->SetVisible(false);
				return;
			}
			break;
		case eInputAreaVisualState_Early:
			{
				frameName = "normal";
			}
			break;
		case eInputAreaVisualState_Medium:
			{
				frameName = "medium";
			}
			break;
		case eInputAreaVisualState_Critical:
			{
				frameName = "critical";
			}
			break;

		case eInputAreaVisualState_Failure:
			{
				m_codeOnlyArea.m_pRoot->GotoAndPlay("failure");
				m_codeWithSubArea.m_pRoot->GotoAndPlay("failure");
				return;
			}
			break;
		case eInputAreaVisualState_Complete:
			{
				m_codeOnlyArea.m_pRoot->GotoAndPlay("success");
				m_codeWithSubArea.m_pRoot->GotoAndPlay("success");
				return;
			}
			break;
		}

		if (GetState() == eInputAreaState_RunningSelected)
		{
			frameName += "_chosen";
		}

		const char* szFrameName = frameName.c_str();
		const bool bValid = szFrameName != NULL && szFrameName[0] != '\0';
		CRY_ASSERT(bValid);
		if (bValid)
		{
			m_codeOnlyArea.m_pArrow_GFX->GotoAndPlay(szFrameName);
			m_codeWithSubArea.m_pArrow_GFX->GotoAndPlay(szFrameName);				
			m_codeOnlyArea.m_pBackground_GFX->GotoAndPlay(szFrameName);
			m_codeWithSubArea.m_pBackground_GFX->GotoAndPlay(szFrameName);

			m_codeOnlyArea.m_pRoot->GotoAndPlay(szFrameName);
			m_codeWithSubArea.m_pRoot->GotoAndPlay(szFrameName);
			m_pFlashPlayer->Advance(0.0f);
		}
	}
}

void CDecryptionMinigameInputArea::Update(const float fFrameTime)
{
	if (m_state != eInputAreaState_Complete && m_state != eInputAreaState_None)
	{
		const float fCurTime = m_fCurTime + fFrameTime;
		m_fCurTime = fCurTime;
		float fTimeFactor = 1.0f;
		if (m_fTotalTime > 0.0f) // Prevent divide by 0
		{
			fTimeFactor = CLAMP((fCurTime / m_fTotalTime), 0.0f, 1.0f);
		}

		const unsigned int iTimeFactor = (unsigned int)(fTimeFactor*100.0f);
		m_codeOnlyArea.m_pProgressBar->GotoAndPlay(iTimeFactor);
		m_codeWithSubArea.m_pProgressBar->GotoAndPlay(iTimeFactor);

		if (m_state != eInputAreaState_Failure)
		{
			// Update visual state
			const float fTimeRemaining = m_fTotalTime - fCurTime;

			if (fTimeRemaining <= 0.0f)
			{
				SetState(eInputAreaState_Failure);
			}
			else if (fTimeRemaining <= m_fCriticalTimeRemaining)
			{
				SetVisualState(eInputAreaVisualState_Critical);
			}
			else if (fTimeRemaining <= m_fMediumTimeRemaining)
			{
				SetVisualState(eInputAreaVisualState_Medium);
			}
			else
			{
				SetVisualState(eInputAreaVisualState_Early);
			}

			if (m_visualState == eInputAreaVisualState_Critical)
			{
				CDecryptionMinigameSettings& settings = CDecryptionMinigameSettings::GetInstance();
				CDecryptionMinigameSettings::SGeneralSettings& generalSettings = settings.m_generalSettings;

				const float fCurFlashTime = m_fCurFlashTime + fFrameTime;
				if (m_bFlashedIn)
				{
					if (fCurFlashTime >= generalSettings.m_fCriticalFlashTimeIn)
					{
						m_bFlashedIn = false;
						SetInputAreaAlpha(generalSettings.m_fCriticalFlashAlpha);
						m_fCurFlashTime = 0.0f;
					}
					else
					{
						m_fCurFlashTime = fCurFlashTime;
					}
				}
				else
				{
					if (fCurFlashTime >= generalSettings.m_fCriticalFlashTimeOut)
					{
						m_bFlashedIn = true;
						SetInputAreaAlpha(100.0f);
						m_fCurFlashTime = 0.0f;
					}
					else
					{
						m_fCurFlashTime = fCurFlashTime;
					}
				}
			}
		}
	}
}

bool CDecryptionMinigameInputArea::Set(const wchar_t* szCode, const TDecryptionMinigameCodeSubs& codeSubs, const Vec2& curPos, const float fTime)
{
	const int iNumCodeSubsNeeded = (int)codeSubs.size();
	if (szCode != NULL && szCode[0] != L'\0' && iNumCodeSubsNeeded > 0)
	{
		ClearCodeSubs();
		m_fCurTime = 0.0f;
		m_fTotalTime = fTime;
		m_iCurCodePos = 0;
		m_iCurCodeSubPos = 0;

		// Set actual text
		m_code = szCode;
		SFlashVarValue args[2] = { szCode, szCode };
		m_codeOnlyArea.m_pRoot->Invoke("setText", args, 2);
		m_codeWithSubArea.m_pRoot->Invoke("setText", args, 2);

		m_codeOnlyArea.m_pRoot->SetMember("CodeNotEnteredText",SFlashVarValue(szCode));
		m_codeOnlyArea.m_pRoot->SetMember("CodeEnteredText",SFlashVarValue(szCode));
		m_codeWithSubArea.m_pRoot->SetMember("CodeNotEnteredText",SFlashVarValue(szCode));
		m_codeWithSubArea.m_pRoot->SetMember("CodeEnteredText",SFlashVarValue(szCode));

		SFlashDisplayInfo displayInfo;
		displayInfo.SetX(curPos.x);
		displayInfo.SetY(curPos.y);
		m_codeOnlyArea.m_pRoot->SetDisplayInfo(displayInfo);
		m_codeWithSubArea.m_pRoot->SetDisplayInfo(displayInfo);

		SetState(eInputAreaState_Running);

		// Setup the code subs
		Vec2 codeSubPos(0.0f,0.0f);
		float fCodeSubWidth = 0.0f;
		CRY_ASSERT(m_freeCodeSubs.size() > 0);
		if (m_freeCodeSubs.size() > 0)
		{
			// Need size to determine spacing
			SCodeSub* pNextActiveCodeSub = m_freeCodeSubs.front();
			CRY_ASSERT(pNextActiveCodeSub != NULL);

			SFlashVarValue codeSubWidth(0);
			IFlashVariableObject* pCodeSubObject = pNextActiveCodeSub->m_pCodeSubNotEnteredRoot;
			if (pCodeSubObject)
			{
				pCodeSubObject->GetMember("_width", codeSubWidth);
				fCodeSubWidth = (float)codeSubWidth.GetDouble();
			}

			for (int i = 0; i < iNumCodeSubsNeeded; i++)
			{
				pNextActiveCodeSub = GetNextActiveCodeSub();
				CRY_ASSERT(pNextActiveCodeSub != NULL);
				if (pNextActiveCodeSub)
				{
					codeSubPos.x += (fCodeSubWidth / 2.0f); // Account for button has a center pivot, want pos to start at 0

					if (i != 0)
					{
						// Advance position
						codeSubPos.x += m_fWidthBetweenControllerButton;
					}
					const CGameActions& actions = g_pGame->Actions();
					const char* szActionStr = NULL;
					const EDecryptionMinigameCodeSub codeSubId = codeSubs[i];
					if (codeSubId == eDecryptionMinigameCodeSub_1)
					{
						szActionStr = actions.minigame_decrypt_input_1.c_str();
					}
					else if (codeSubId == eDecryptionMinigameCodeSub_2)
					{
						szActionStr = actions.minigame_decrypt_input_2.c_str();
					}
					else if (codeSubId == eDecryptionMinigameCodeSub_3)
					{
						szActionStr = actions.minigame_decrypt_input_3.c_str();
					}
					else if (codeSubId == eDecryptionMinigameCodeSub_4)
					{
						szActionStr = actions.minigame_decrypt_input_4.c_str();
					}

					pNextActiveCodeSub->m_pActionStr = szActionStr;
					pNextActiveCodeSub->m_codeSubNotEnteredButton.SetActionButton(szActionStr, "minigame");
					pNextActiveCodeSub->m_codeSubEnteredButton.SetActionButton(szActionStr, "minigame");

					displayInfo.SetX(codeSubPos.x);
					displayInfo.SetY(codeSubPos.y);
					pNextActiveCodeSub->m_pCodeSubNotEnteredRoot->SetDisplayInfo(displayInfo);
					pNextActiveCodeSub->m_pCodeSubEnteredRoot->SetDisplayInfo(displayInfo);

					codeSubPos.x += (fCodeSubWidth / 2.0f); // Account for button has a center pivot, want pos to be right after button
				}
				else
				{
					GameWarning("CDecryptionMinigameInputArea::Set: Failed getting code sub");
					return false;
				}
			}

			// Post update to resize
			m_pFlashPlayer->Advance(0.0f);
			m_codeOnlyArea.m_pRoot->Invoke0("updateSize");
			m_codeWithSubArea.m_pRoot->Invoke1("setCodeAreaSize", SFlashVarValue(codeSubPos.x));
			m_codeWithSubArea.m_pRoot->Invoke0("updateSize");
		}
		else
		{
			GameWarning("CDecryptionMinigameInputArea::Set: Must have at least 1 free code sub");
			return false;
		}

		/*
		// Need to center the code and code subs and resize the outer width
		const float fCodeSubsWidth = curPos.x + fCodeSubWidth;

		// Determine and set outer width
		SFlashVarValue textWidth(0);
		m_codeOnlyArea.m_pInputCodeEntered->GetMember("_width", textWidth);
		const float fTextWidth = (float)textWidth.GetDouble();
		const float fMaxCodeWidth = MAX(fCodeSubsWidth, fTextWidth);
		float fOuterWidth = fMaxCodeWidth + generalSettings.m_fInputAreaExtraSizeX;
		const float fMinWidth = generalSettings.m_fMinInputAreaSize;
		if (fOuterWidth < fMinWidth)
		{
			fOuterWidth = fMinWidth;
		}
		m_codeOnlyArea.m_pRoot->SetMember("_width", fOuterWidth);
		m_codeWithSubArea.m_pRoot->SetMember("_width", fOuterWidth);

		SFlashDisplayInfo innerDisplayInfo;

		// Center code text
		const float fCodeTextCenterPos = (fOuterWidth - fTextWidth) * 0.5f;
		innerDisplayInfo.SetX(fCodeTextCenterPos);
		m_codeOnlyArea.m_pInputCodeEntered->SetDisplayInfo(innerDisplayInfo);
		m_codeOnlyArea.m_pInputCodeNotEntered->SetDisplayInfo(innerDisplayInfo);
		m_codeWithSubArea.m_pInputCodeEntered->SetDisplayInfo(innerDisplayInfo);
		m_codeWithSubArea.m_pInputCodeNotEntered->SetDisplayInfo(innerDisplayInfo);
		

		// Center code subs
		const float fCodeSubsCenterPos = (fOuterWidth - fCodeSubsWidth) * 0.5f;
		innerDisplayInfo.SetX(fCodeSubsCenterPos);
		m_pCodeSubsNotEnteredRoot->SetDisplayInfo(innerDisplayInfo);
		m_pCodeSubsEnteredRoot->SetDisplayInfo(innerDisplayInfo);
		*/

		return true;
	}
	else
	{
		GameWarning("CDecryptionMinigameInputArea::Set: Failed setting empty text or code subs empty");
		return false;
	}
}

void CDecryptionMinigameInputArea::Reset()
{
	if (m_state == eInputAreaState_Failure) // Currently, this gets called twice since NotEntered and Entered elements fire at the same time, 2nd call is ignored
	{
		SetState(eInputAreaState_Running);
	}
}

bool CDecryptionMinigameInputArea::InitCodeSubs(IFlashPlayer* pFlashplayer, const char* szRootPath, const char* szInputAreaRoot, const int iNumCodeSubs)
{
	CRY_ASSERT(pFlashplayer);
	if (pFlashplayer)
	{
		CryFixedStringT<DECRYPTIONMINIGAME_FORMATSTRLENGTH> formatPath;
		formatPath.Format("%s.addCodeSubs", szRootPath);

		SFlashVarValue args[2] = { m_iDataIndex, iNumCodeSubs };
		pFlashplayer->Invoke(formatPath.c_str(), args, 2);
		pFlashplayer->Advance(0.0f);

		for (int i = 0; i < iNumCodeSubs; i++)
		{
			SCodeSub* pCodeSub = InitCodeSub(formatPath, szRootPath, szInputAreaRoot);
			CRY_ASSERT(pCodeSub != NULL);
			if (!pCodeSub)
			{
				return false;
			}
		}

		return true;
	}

	return false;
}

CDecryptionMinigameInputArea::SCodeSub* CDecryptionMinigameInputArea::InitCodeSub(CryFixedStringT<DECRYPTIONMINIGAME_FORMATSTRLENGTH>& formatPath, const char* szRootPath, const char* szInputAreaRoot)
{
	SCodeSub* pCodeSub = new SCodeSub();
	CRY_ASSERT(pCodeSub != NULL);
	const int iNumCodeSubs = (int)(m_freeCodeSubs.size() + m_activeCodeSubs.size());
	
	formatPath.Format("%s.%s%d.CodeSubContainerNotEntered.CodeSub_%d", szInputAreaRoot, INPUTAREACODESUB_PATH, m_iDataIndex, iNumCodeSubs);
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, formatPath.c_str(), pCodeSub->m_pCodeSubNotEnteredRoot);
	formatPath.Format("%s.%s%d.CodeSubContainerNotEntered.CodeSub_%d", szInputAreaRoot, INPUTAREACODESUB_PATH, m_iDataIndex, iNumCodeSubs);
	pCodeSub->m_codeSubNotEnteredButton.SetAsset(m_pFlashPlayer, formatPath);
	pCodeSub->m_pCodeSubNotEnteredRoot->SetVisible(false);

	formatPath.Format("%s.%s%d.CodeSubContainerEntered.CodeSub_%d", szInputAreaRoot, INPUTAREACODESUB_PATH, m_iDataIndex, iNumCodeSubs);
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, formatPath.c_str(), pCodeSub->m_pCodeSubEnteredRoot);
	formatPath.Format("%s.%s%d.CodeSubContainerEntered.CodeSub_%d", szInputAreaRoot, INPUTAREACODESUB_PATH, m_iDataIndex, iNumCodeSubs);
	pCodeSub->m_codeSubEnteredButton.SetAsset(m_pFlashPlayer, formatPath);
	pCodeSub->m_pCodeSubEnteredRoot->SetVisible(false);

	m_freeCodeSubs.push_back(pCodeSub);

	return pCodeSub;
}

void CDecryptionMinigameInputArea::DeInitCodeSubs()
{
	ClearCodeSubs();

	TFreeCodeSubs::iterator iter = m_freeCodeSubs.begin();
	TFreeCodeSubs::const_iterator iterEnd = m_freeCodeSubs.end();
	for (; iter != iterEnd; ++iter)
	{
		SCodeSub* pCodeSub = *iter;
		CRY_ASSERT(pCodeSub != NULL);
		FE_FLASHOBJ_SAFERELEASE(pCodeSub->m_pCodeSubNotEnteredRoot);
		pCodeSub->m_codeSubNotEnteredButton.ClearAsset();
		FE_FLASHOBJ_SAFERELEASE(pCodeSub->m_pCodeSubEnteredRoot);
		pCodeSub->m_codeSubEnteredButton.ClearAsset();
		delete pCodeSub;
	}
	m_freeCodeSubs.clear();
}

void CDecryptionMinigameInputArea::ClearCodeSubs()
{
	TActiveCodeSubs::iterator iter = m_activeCodeSubs.begin();
	TActiveCodeSubs::const_iterator iterEnd = m_activeCodeSubs.end();
	for (; iter != iterEnd; ++iter)
	{
		SCodeSub* pCodeSub = *iter;
		CRY_ASSERT(pCodeSub != NULL);
		pCodeSub->m_pCodeSubNotEnteredRoot->SetVisible(false);
		pCodeSub->m_pCodeSubEnteredRoot->SetVisible(false);
		m_freeCodeSubs.push_back(pCodeSub);
	}
	m_activeCodeSubs.clear();
}

CDecryptionMinigameInputArea::SCodeSub* CDecryptionMinigameInputArea::GetNextActiveCodeSub()
{
	SCodeSub* pNextActiveCodeSub = NULL;
	if (m_freeCodeSubs.size() > 0)
	{
		pNextActiveCodeSub = m_freeCodeSubs.front();
		CRY_ASSERT(pNextActiveCodeSub != NULL);
		m_freeCodeSubs.pop_front();
	}
	else // Need to create first
	{
		CRY_ASSERT(false);

		return NULL;
		/*SFlashVarValue args[2] = { m_iDataIndex, 1 };
		m_pFlashPlayer->Invoke(DECRYPTIONMINIGAME_PATH_SET("addCodeSubs"), args, 2);
		CryFixedStringT<DECRYPTIONMINIGAME_FORMATSTRLENGTH> formatStr;
		pNextActiveCodeSub = InitCodeSub(formatStr);
		CRY_ASSERT(pNextActiveCodeSub != NULL);
		if (!pNextActiveCodeSub)
		{
			return false;
		}
		*/
	}
	CRY_ASSERT(pNextActiveCodeSub != NULL);
	if (pNextActiveCodeSub)
	{
		pNextActiveCodeSub->m_pCodeSubNotEnteredRoot->SetVisible(true);
		pNextActiveCodeSub->m_pCodeSubEnteredRoot->SetVisible(true);
		m_activeCodeSubs.push_back(pNextActiveCodeSub);
	}

	return pNextActiveCodeSub;
}

bool CDecryptionMinigameInputArea::IsRawInputMatchCode(const SInputEvent &rInputEvent)
{
	CRY_ASSERT(m_iCurCodePos >= 0 && m_iCurCodePos < (int)m_code.size());
	if (m_code.at(m_iCurCodePos) == rInputEvent.inputChar)
	{
		return true;
	}

	return false;
}

bool CDecryptionMinigameInputArea::IsRawInputMatchKeyName(const SInputEvent &rInputEvent)
{
	CRY_ASSERT(m_iCurCodePos >= 0 && m_iCurCodePos < (int)m_code.size());
	const char* szKeyName = rInputEvent.keyName.c_str();
	if (szKeyName != NULL)
	{
		if (m_code.at(m_iCurCodePos) == (wchar_t)szKeyName[0])
		{
			return true;
		}
	}

	return false;
}

void CDecryptionMinigameInputArea::InputCodeFromRawInput(const SInputEvent &rInputEvent)
{
	// Removing char from the left and set to the text fields
	InputCode(1);

	// TODO: Play typed sound

	// Need to advance code sub as well
	const bool bCodeCracked = m_iCurCodePos == (int)m_code.size();
	if ((m_iCurCodePos % m_iNumCodeEntriesToControllerButton == 0) || bCodeCracked) // Need to check if full since last one might not might divide evenly
	{
		InputCodeSub();
	}

	if (bCodeCracked)
	{
		SetState(eInputAreaState_Complete);
	}
	else
	{
		SetState(eInputAreaState_RunningSelected);
	}
}

bool CDecryptionMinigameInputArea::IsActionInputMatchCodeSub(const char* szAction)
{
	CRY_ASSERT(m_iCurCodeSubPos >= 0 && m_iCurCodeSubPos < (int)m_activeCodeSubs.size());
	if (m_iCurCodeSubPos >= 0 && m_iCurCodeSubPos < (int)m_activeCodeSubs.size())
	{
		SCodeSub* pCodeSub = m_activeCodeSubs[m_iCurCodeSubPos];
		CRY_ASSERT(pCodeSub != NULL);
		if (pCodeSub)
		{
			if (strcmp(pCodeSub->m_pActionStr, szAction) == 0)
			{
				return true;
			}
			else
			{
				return false;
			}
		}
	}

	return false;
}

void CDecryptionMinigameInputArea::InputCodeFromCodeSub(const char* szAction)
{
	// Determine num of code positions to advance
	const int iFutureCodeIndex = ((m_iCurCodeSubPos + 1)*m_iNumCodeEntriesToControllerButton);
	int iNumCodeToInput = iFutureCodeIndex - m_iCurCodePos;

	if (iFutureCodeIndex > (int)m_code.size())
	{
		iNumCodeToInput--;
	}
	InputCode(iNumCodeToInput);
	InputCodeSub();

	// TODO: Play input sound

	const bool bCodeCracked = m_iCurCodePos == (int)m_code.size();
	if (bCodeCracked)
	{
		SetState(eInputAreaState_Complete);
	}
	else
	{
		SetState(eInputAreaState_RunningSelected);
	}
}

void CDecryptionMinigameInputArea::InputCode(const int iNumToAdvance)
{
	const int iCodeLength = m_code.length();
	CRY_ASSERT(m_iCurCodePos >= 0 && m_iCurCodePos < iCodeLength);

	const int iNewCodePos = m_iCurCodePos + iNumToAdvance;
	m_iCurCodePos = iNewCodePos;

	CryFixedWStringT<DECRYPTIONMINIGAME_MAXCODELENGTH> tempStr;
	const wchar_t* szEntered = NULL;
	if (iNewCodePos < iCodeLength)
	{
		tempStr = m_code.substr(iNewCodePos, iCodeLength - iNewCodePos);
	}
	else // iNewCodePos == length is valid, just means its over
	{
		tempStr = L"";
	}

	szEntered = tempStr.c_str();
	m_codeOnlyArea.m_pRoot->SetMember("CodeEnteredText",SFlashVarValue(szEntered));
	m_codeWithSubArea.m_pRoot->SetMember("CodeEnteredText",SFlashVarValue(szEntered));
}

void CDecryptionMinigameInputArea::InputCodeSub()
{
	int iCodeSubPos = -1;
	if ((int)m_code.length() >= m_iNumCodeEntriesToControllerButton)
	{
		iCodeSubPos = (m_iCurCodePos / m_iNumCodeEntriesToControllerButton) - 1;
	}
	else // Only 1
	{
		iCodeSubPos = 0;
	}

	CRY_ASSERT(iCodeSubPos >= 0 && iCodeSubPos < (int)m_activeCodeSubs.size());
	if (iCodeSubPos >= 0 && iCodeSubPos < (int)m_activeCodeSubs.size())
	{
		SCodeSub* pCodeSub = m_activeCodeSubs[iCodeSubPos];
		CRY_ASSERT(pCodeSub != NULL);
		pCodeSub->m_pCodeSubEnteredRoot->SetVisible(false);
		m_iCurCodeSubPos++;
	}
}

void CDecryptionMinigameInputArea::SetInputAreaAlpha(const float fAlpha)
{
	SFlashDisplayInfo info;
	info.SetAlpha(fAlpha);
	m_codeOnlyArea.m_pBackground_GFX->SetDisplayInfo(info);
	m_codeWithSubArea.m_pBackground_GFX->SetDisplayInfo(info);
	m_codeOnlyArea.m_pArrow_GFX->SetDisplayInfo(info);
	m_codeWithSubArea.m_pArrow_GFX->SetDisplayInfo(info);
}

//////////////////////////////////////////////////////////////////////////
