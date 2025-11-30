#include "StdAfx.h"
#include "HUD_CustomTextDisplay.h"

#include "HUD/HUD.h"
#include "HUD/HUDDefines.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDCVars.h"
#include "FrontEnd/FlashFrontEnd.h"

//////////////////////////////////////////////////////////////////////////


CHUD_CustomTextDisplay::CHUD_CustomTextDisplay()
: m_pText(NULL)
, m_origMessage(L"")
, m_displayingMessage(L"")
, m_substitutionMessage(L"")
, m_fDisplayDuration(0.0f)
, m_fElapsedFadeTime(0.0f)
, m_fElapsedTypeTime(0.0f)
, m_fElapsedDisplayTime(0.0f)
, m_fAnimDisplayTime(0.0f)
, m_fFadeInTime(0.0f)
, m_fFadeOutTime(0.0f)
, m_fTypingTime(0.0f)
, m_prevRatio(0)
, m_currentState(eCTS_None)
{
}



CHUD_CustomTextDisplay::~CHUD_CustomTextDisplay()
{
}



void CHUD_CustomTextDisplay::Init()
{
	IHUDAsset* pAsset = GetAsset("customtext");
	if (pAsset && pAsset->IsLoaded())
	{
		HUD_FLASHVAROBJ_REG(pAsset, "HTMLTextField", m_pText);
	}
	else
	{
		m_pText = FlashUtils::GetNullFlashVariableObject();
	}
}



void CHUD_CustomTextDisplay::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_pText);
}



void CHUD_CustomTextDisplay::Update(float frameTime)
{
	if (m_currentState == eCTS_None)
		return;
	
	IHUDAsset* pAsset = GetAsset("customtext");
	CRY_ASSERT(pAsset != NULL);

	TCurrentState currentState = m_currentState;

	CHUDCVars* pHUDCVars = g_pGame->GetHUD()->GetCVars();
	CRY_ASSERT(pHUDCVars != NULL);

	if (currentState & eCTS_InitialAnim)
	{
		const float fElapsedTime = m_fAnimDisplayTime += frameTime;
		m_fAnimDisplayTime = fElapsedTime;

		if (fElapsedTime >= pHUDCVars->hud_customtext_initialAnimDelay)
		{
			currentState &= ~eCTS_InitialAnim;
			currentState |= eCTS_TextFadeIn;
		}
	}
	else
	{
		if (currentState & eCTS_TextFadeIn)
		{
			const float fElapsedTime = m_fElapsedFadeTime += frameTime;
			m_fElapsedFadeTime = fElapsedTime;

			const float alpha = LERP(0.f, 100.f, fElapsedTime * __fres(m_fFadeInTime));
			SFlashDisplayInfo info;
			info.SetAlpha(alpha);
			m_pText->SetDisplayInfo(info);

			if (fElapsedTime >= m_fFadeInTime)
			{
				currentState &= ~eCTS_TextFadeIn;
			}

		}

		if (currentState & eCTS_Typing)
		{
			const float fElapsedTime = m_fElapsedTypeTime += frameTime;
			m_fElapsedTypeTime = fElapsedTime;

			const size_t length = m_origMessage.size();
			size_t ratio = int_round((fElapsedTime * __fres(m_fTypingTime)));
			if(m_prevRatio != ratio)
			{
				if (ratio >= length)
				{
					ratio = length;
					currentState &= ~eCTS_Typing;
					currentState |= eCTS_Displaying;
				}

				// Support subsitution msg to allow html text with the typing effect
				if (m_substitutionMessage.empty())
				{
					m_displayingMessage = m_origMessage.substr(0, ratio).c_str();
				}
				else
				{
					m_displayingMessage = m_substitutionMessage;
					m_displayingMessage.replace(L"%1", m_origMessage.substr(0, ratio).c_str());
				}
				m_prevRatio = ratio;

				m_pText->SetMember("htmlText", SFlashVarValue(m_displayingMessage.c_str()));
			}
		}
		else if (currentState & eCTS_Displaying)
		{
			const float fElapsedTime = m_fElapsedDisplayTime += frameTime;
			m_fElapsedDisplayTime = fElapsedTime;

			if (fElapsedTime >= m_fDisplayDuration)
			{
				currentState = eCTS_TextFadeOut;
				m_fElapsedFadeTime = 0.0f; // Reuse fade timer
			}
		}
		else if (currentState & eCTS_TextFadeOut)
		{
			float fElapsedTime = m_fElapsedFadeTime += frameTime;
			m_fElapsedFadeTime = fElapsedTime;

			const float alpha = LERP(100.f, 0.f, fElapsedTime * __fres(m_fFadeOutTime));
			SFlashDisplayInfo info;
			info.SetAlpha(alpha);
			m_pText->SetDisplayInfo(info);

			if (fElapsedTime >= m_fFadeOutTime)
			{
				currentState = eCTS_AfterTextFadeOutAnim;
				pAsset->Invoke("closeHexAnim");
				m_fAnimDisplayTime = 0.0f; // Reuse anim timer
			}
		}
		else if (currentState & eCTS_AfterTextFadeOutAnim)
		{
			float fElapsedTime = m_fAnimDisplayTime += frameTime;
			m_fAnimDisplayTime = fElapsedTime;

			if (fElapsedTime >= pHUDCVars->hud_customtext_afterTextFadeAnimDelay)
			{
				ClearCustomText();
			}
		}
	}
	
	pAsset->Update(frameTime);
	m_currentState = currentState;
}



void CHUD_CustomTextDisplay::OnHUDEvent(const SHUDEvent& event)
{
	switch(event.eventType)
	{
	case eHUDEvent_OnCustomTextSet:
		{
			const bool activate = event.GetData(0).GetBool();
			if (activate)
			{
				IHUDAsset* pAsset = GetAsset("customtext");
				if (pAsset && !pAsset->IsLoaded())
				{
					pAsset->LoadOnDemand();
					Init();
				}

				const char* msg = static_cast<const char*>(event.GetData(1).GetPtr());
				const char* substitutionMsg = static_cast<const char*>(event.GetData(2).GetPtr());
				const float displayDuration = event.GetData(3).GetFloat();
				const float fadeInTime = event.GetData(4).GetFloat();
				const float fadeOutTime = event.GetData(5).GetFloat();
				const float typingTime = event.GetData(6).GetFloat();
				SetCustomText(msg, substitutionMsg, displayDuration, fadeInTime, fadeOutTime, typingTime);
			}
			else
			{
				ClearCustomText();
			}
		}
		break;
	case eHUDEvent_OnCustomTextDraw:
		{
			DrawCustomText();
		}
		break;
	}
}



void CHUD_CustomTextDisplay::SetCustomText(const char* szMsg, 
																					 const char* szSubstitutionMsg, 
																					 const float fDisplayDuration, 
																					 const float fFadeInTime, 
																					 const float fFadeOutTime, 
																					 const float fTypingTime)
{
	CRY_ASSERT(szMsg);
	if (szMsg == NULL || strcmp(szMsg, "") == 0)
		return;

	m_origMessage = CHUDUtils::LocalizeStringW(szMsg);
	m_origMessage.replace(L"\\n", L"\n");
	if (szSubstitutionMsg != NULL && strcmp(szSubstitutionMsg, "") != 0)
	{
		m_substitutionMessage = CHUDUtils::LocalizeStringW(szSubstitutionMsg);
	}
	else
	{
		m_substitutionMessage = L"";
	}
	m_fDisplayDuration = fDisplayDuration;
	m_fAnimDisplayTime = 0.0f;
	m_fElapsedFadeTime = 0.0f;
	m_fElapsedTypeTime = 0.0f;
	m_fElapsedDisplayTime = 0.0f;
	m_prevRatio = -1;
	m_fFadeInTime = fFadeInTime;
	m_fFadeOutTime = fFadeOutTime;
	m_fTypingTime = fTypingTime;

	m_currentState = eCTS_InitialAnim; // Clears prev state
	if (fTypingTime <= 0.0f) // Also avoids divide by 0 in update
	{
		m_currentState |= eCTS_Displaying;
		if (m_substitutionMessage.empty())
		{
			m_displayingMessage = m_origMessage;
		}
		else
		{
			m_displayingMessage = m_substitutionMessage;
			m_displayingMessage.replace(L"%1", m_origMessage.c_str());
		}

		m_pText->SetMember("htmlText", SFlashVarValue(m_displayingMessage.c_str()));
	}
	else
	{
		m_currentState |= eCTS_Typing;
		m_displayingMessage = L"";
		m_pText->SetMember("htmlText", SFlashVarValue(L""));
	}

	SFlashDisplayInfo info;
	info.SetAlpha(0.0f);
	m_pText->SetDisplayInfo(info);

	IHUDAsset* pAsset = GetAsset("customtext");
	CRY_ASSERT(pAsset != NULL);
	pAsset->Invoke("openHexAnim");
}



void CHUD_CustomTextDisplay::ClearCustomText()
{
	m_currentState = eCTS_None;

	IHUDAsset* pAsset = GetAsset("customtext");
	if (pAsset && pAsset->IsLoaded() && pAsset->IsLoadableOnDemand())
	{
		PreDelete();
		pAsset->UnloadOnDemand();
	}
}



void CHUD_CustomTextDisplay::DrawCustomText()
{
	if(m_currentState == eCTS_None)
		return;

	// Don't show if menu is displaying
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	CRY_ASSERT(pFlashFrontEnd != NULL);
	if (pFlashFrontEnd->IsMenuLoaded())
		return;

	GetAsset("customtext")->Draw();
}

//////////////////////////////////////////////////////////////////////////