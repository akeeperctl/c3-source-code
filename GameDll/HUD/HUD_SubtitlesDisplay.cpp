#include "StdAfx.h"
#include "HUD_SubtitlesDisplay.h"

#include "HUD/HUD.h"
#include "HUD/HUDSubtitles.h"
#include "HUD/HUDDefines.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDUtils.h"

#include "FrontEnd/FlashFrontEnd.h"

#include "GameCVars.h"

#define SKIP_DISPLAY_TIMER 1.0f
#define SKIP_FADE_TIMER 2.0f
#define INV_SKIP_FADE_TIMER 1.0f/2.0f

//////////////////////////////////////////////////////////////////////////


CHUD_SubtitlesDisplay::CHUD_SubtitlesDisplay()
: m_root(NULL)
, m_skipPrompt(NULL)
, m_drawSkipPrompt(false)
, m_drawSubtitles(false)
, m_bForceDrawSubtitles(false)
, m_skipWaitTimer(0.0f)
, m_skipFadeTimer(0.0f)
, m_controlScheme(eControlScheme_NotSpecified)
{
}



CHUD_SubtitlesDisplay::~CHUD_SubtitlesDisplay()
{
}



void CHUD_SubtitlesDisplay::Init()
{
	IHUDAsset* pAsset = GetAsset("subtitles");
	if (pAsset && pAsset->IsLoaded())
	{
		HUD_FLASHVAROBJ_REG(pAsset, "_root", m_root);
		HUD_FLASHVAROBJ_REG(pAsset, "SkipPrompt", m_skipPrompt);

		CryFixedStringT<16> inputString;
		CryFixedWStringT<128> translatedText;

		const SActionInput* pInputData = g_pGame->GetFlashFrontEnd()->GetInputDataFromAction("skip_cutscene", "default", eControlScheme_KeyboardMouse);
		if (pInputData != NULL)
		{
			inputString.Format("@cc_%s", pInputData->input.c_str());
			translatedText = CHUDUtils::LocalizeStringW("@menu_skipcutscene_pc", inputString.c_str());
		}

		//some magic so we get the correct action button
		CControllerButtons button;
		button.SetAsset(pAsset, "SkipPrompt.Console.Console.ButtonIcon");
		button.SetActionButton("skip_cutscene", "default");
		button.UpdateActionButton(eControlScheme_XBoxController);
		const int buttonNumber = button.GetIcon();
		button.ClearAsset();

		SFlashVarValue args[2] = {translatedText.c_str(), buttonNumber};
		m_skipPrompt->Invoke("setSkipData", args, 2);

		ChangeControlScheme(g_pGame->GetFlashFrontEnd()->GetCurControlScheme());

#if !defined(XENON) && !defined(PS3)
		const bool psycho = g_pGameCVars->hud_psychoPsycho!=0;
		pAsset->SetVariable("easterEgg", SFlashVarValue(psycho));
#endif

		SFlashVarValue subtitleArgs[2] = {0, 0};
		CryFixedStringT<32> tmp;

		const size_t numSubtitleCharacters = CHUDUtils::GetNumSubtitleCharacters();
		for(size_t i=0; i<numSubtitleCharacters; ++i)
		{
			tmp.Format("@%s", CHUDUtils::GetSubtitleCharacter(i));
			subtitleArgs[0] = CHUDUtils::LocalizeStringW(tmp.c_str());
			subtitleArgs[1] = CHUDUtils::GetSubtitleColor(i);
			pAsset->Invoke("addSubtitleCharacter", subtitleArgs, 2);
		}

		pAsset->Invoke("setSeparator", CHUDUtils::LocalizeStringW("@ui_subtitle_separator"));

		m_skipPrompt->SetVisible(true);
	}
	else
	{
		m_root = FlashUtils::GetNullFlashVariableObject();
		m_skipPrompt = FlashUtils::GetNullFlashVariableObject();
	}
}



void CHUD_SubtitlesDisplay::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_root);
	HUD_FLASHOBJ_SAFERELEASE(m_skipPrompt);
}



void CHUD_SubtitlesDisplay::AlwaysUpdate(float frameTime)
{
	if(IsActive())
	{
		GetAsset("subtitles")->Update(frameTime);
	}
}



void CHUD_SubtitlesDisplay::OnHUDEvent(const SHUDEvent& event)
{
	switch(event.eventType)
	{
	case eHUDEvent_OnUpdate:
		{
			const float frameTime = event.eventFloatData;
			AlwaysUpdate(frameTime);
		}
		break;
	case eHUDEvent_OnSubtitlesChanged:
		{
			UpdateSubtitles();
		}
		break;
	case eHUDEvent_OnSubtitlesDraw:
		{
			DrawSubtitles();
		}
		break;
	case eHUDEvent_ForceDrawSubtitles:
		{
			m_bForceDrawSubtitles = event.GetData(0).GetBool();

			UpdateSubtitles();
		}
	case eHUDEvent_OnShowSkippablePrompt:
		{
			const bool showPrompt = event.GetData(0).GetBool();
			showPrompt ? ShowSkipPrompt() : HideSkipPrompt();
		}
		break;
	case eHUDEvent_OnControlSchemeSwitch:
		{
			EControlScheme controlScheme = (EControlScheme)event.GetData(0).GetInt();
			if(controlScheme != m_controlScheme)
			{
				ChangeControlScheme(controlScheme);
			}
		}
		break;

	}
}



void CHUD_SubtitlesDisplay::UpdateSubtitles()
{
	const CHUDSubtitles::TSubtitles& subtitles = g_pGame->GetHUD()->GetSubtitles()->GetSubtitleList();
	CryFixedWStringT<1024> final(L"");
	
	CHUDSubtitles::TSubtitles::const_iterator begin = subtitles.begin();
	CHUDSubtitles::TSubtitles::const_iterator end = subtitles.end();
	CHUDSubtitles::TSubtitles::const_iterator iter = begin;

	for (; iter != end; ++iter)
	{
		if(iter != begin)
		{
			final.append(L"\n");
		}
		final.append(iter->m_chunks[iter->m_currentChunk].m_chunk);
	}

	const bool bDrawSubtitles = !final.empty();
	m_drawSubtitles = bDrawSubtitles;

	if (bDrawSubtitles && (g_pGame->GetCVars()->hud_subtitles != 0 || m_bForceDrawSubtitles))
	{
		IHUDAsset* pAsset = GetAsset("subtitles");
		if (pAsset && !pAsset->IsLoaded())
		{
			pAsset->LoadOnDemand();
			Init();
		}

		CRY_ASSERT(m_root != NULL);
		SFlashVarValue args[1] = { final.c_str() };
		m_root->Invoke("setSubtitle", args, 1);
	}
	else
	{
		if (!IsActive()) // Only unload if not being used for any other use as well
		{
			IHUDAsset* pAsset = GetAsset("subtitles");
			if (pAsset && pAsset->IsLoaded() && pAsset->IsLoadableOnDemand())
			{
				PreDelete();
				pAsset->UnloadOnDemand();
			}
		}
		else
		{
			if (m_root)
			{
				m_root->Invoke1("setSubtitle", "");
			}
		}
	}
}



void CHUD_SubtitlesDisplay::DrawSubtitles()
{
	// Don't show if menu is displaying
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	CRY_ASSERT(pFlashFrontEnd != NULL);

	if(IsActive() && !pFlashFrontEnd->IsMenuLoaded())
	{
		GetAsset("subtitles")->Draw();
	}
}
void	CHUD_SubtitlesDisplay::Serialize(TSerialize ser)
{
	ser.Value("m_bForceDrawSubtitles", m_bForceDrawSubtitles);
}



void CHUD_SubtitlesDisplay::ShowSkipPrompt()
{
	m_drawSkipPrompt = true;

	m_skipWaitTimer = SKIP_DISPLAY_TIMER;
	m_skipFadeTimer = SKIP_FADE_TIMER;

	IHUDAsset* pAsset = GetAsset("subtitles");
	if (pAsset && !pAsset->IsLoaded())
	{
		pAsset->LoadOnDemand();
		Init();
	}

	CRY_ASSERT(m_skipPrompt != NULL);
	m_skipPrompt->Invoke0("showSkipPrompt");
}



void CHUD_SubtitlesDisplay::HideSkipPrompt()
{
	if (m_skipPrompt)
	{
		m_skipPrompt->Invoke0("hideSkipPrompt");
	}

	m_drawSkipPrompt = false;

	if (!IsActive()) // Only unload if not being used for any other use as well
	{
		IHUDAsset* pAsset = GetAsset("subtitles");
		if (pAsset && pAsset->IsLoaded() && pAsset->IsLoadableOnDemand())
		{
			PreDelete();
			pAsset->UnloadOnDemand();
		}
	}
}



void CHUD_SubtitlesDisplay::ChangeControlScheme(const EControlScheme controlScheme)
{
	if(m_skipPrompt)
	{
		switch(controlScheme)
		{
		case eControlScheme_Keyboard:
		case eControlScheme_KeyboardMouse:
			{
				m_skipPrompt->Invoke1("switchControlScheme", "pc");
			}
			break;
		case eControlScheme_PS3Controller:
		case eControlScheme_XBoxController:
			{
				m_skipPrompt->Invoke1("switchControlScheme", "console");
			}
			break;
		}
	}
	m_controlScheme = controlScheme;
}



bool CHUD_SubtitlesDisplay::IsActive() const
{ 
	return (m_drawSkipPrompt || (m_drawSubtitles && (g_pGame->GetCVars()->hud_subtitles != 0 || m_bForceDrawSubtitles))); 
}
//////////////////////////////////////////////////////////////////////////
