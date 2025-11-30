#include "StdAfx.h"
#include "HUD_TextChat.h"

#include "HUD/HUDUtils.h"
#include "HUD/IHUDAsset.h"

#include "GameActions.h"
#include "Network/Lobby/GameLobby.h"
#include "FrontEnd/WarningsManager.h"

//--------------------------------------------------------------------------------
CHUD_TextChat::CHUD_TextChat( )
: m_rootFlashObj(NULL)
, m_typeFlashObj(NULL)
, m_textInputFlashObj(NULL)
, m_pAsset(NULL)
, m_backgroundXPos(0.f)
, m_backgroundWidth(330.f)
, m_bTeamChat(false)
, m_bActive(false)
, m_bStateActive(false)
, m_bPendingClose(false)
{
}

CHUD_TextChat::~CHUD_TextChat()
{
	if (m_bActive)
	{
		CloseChat(false);
	}
}

void CHUD_TextChat::Init(void)
{
	m_pAsset = GetAsset("TextChat");

	HUD_FLASHVAROBJ_REG( m_pAsset, "_root", m_rootFlashObj );
	HUD_FLASHVAROBJ_REG( m_pAsset, "_root.ChatType", m_typeFlashObj );
	HUD_FLASHVAROBJ_REG( m_pAsset, "_root.InputTextfield", m_textInputFlashObj );

	// Get background params
	IFlashVariableObject *background = NULL;
	HUD_FLASHVAROBJ_REG( m_pAsset, "_root.Background", background );

	SFlashVarValue val = SFlashVarValue::CreateUndefined();
	if (background->GetMember("_width", val))
	{
		m_backgroundWidth = (float) val.GetDouble();
		CRY_ASSERT(m_backgroundWidth > 0.f);
	}

	if (background->GetMember("_x", val))
	{
		m_backgroundXPos = (float) val.GetDouble();
	}
	HUD_FLASHOBJ_SAFERELEASE(background);

	// Set max chars
	SFlashVarValue maxChars(MAX_CHATMESSAGE_LENGTH-1);
	m_textInputFlashObj->SetMember("maxChars", maxChars);

	CRY_TODO(26, 06, 2010, "Restrict text box to only valid characters. use restrict property of the TextField.");
}

void CHUD_TextChat::PreDelete(void)
{
	if (m_bActive)
	{
		CloseChat(false);
	}

	HUD_FLASHOBJ_SAFERELEASE(m_rootFlashObj);
	HUD_FLASHOBJ_SAFERELEASE(m_typeFlashObj);
	HUD_FLASHOBJ_SAFERELEASE(m_textInputFlashObj);
}

void CHUD_TextChat::Update(float frameTime)
{
	if (m_bActive)
	{
		m_pAsset->Update( frameTime );
	}
}

void CHUD_TextChat::Draw(void)
{
	if (m_bActive)
	{
		m_pAsset->Draw();
	}
}

void CHUD_TextChat::StateActivated(const bool active)
{
	inherited::StateActivated(active);

	m_bStateActive = active;

	if (active)
	{
		if (m_bPendingClose)
		{
			m_bPendingClose = false;
		}
	}
	else
	{
		if (m_bActive)
		{
			m_bPendingClose = true;
		}
	}
}

uint64 g_uFrameNum = 0;

void CHUD_TextChat::OpenChat(bool team)
{
	if (!m_bActive)
	{
		g_uFrameNum = gEnv->pRenderer->GetFrameID(false);
		m_bActive = true;
		m_bTeamChat = team;

		float textWidth = 0.f;
		float textXPos = 0.f;

		CryFixedStringT<16> chatType;
		chatType.Format("%s ", CHUDUtils::LocalizeString(team?"@ui_chattype_team":"@ui_chattype_all"));

		m_typeFlashObj->SetMember("textColor", (team?"0x00CBFF":"0xFFCC00"));	// Set chat type text color

		if (m_typeFlashObj->SetText(chatType.c_str()))
		{
			SFlashDisplayInfo chatTypeDI;
			if (m_typeFlashObj->GetDisplayInfo(chatTypeDI))
			{
				textXPos = chatTypeDI.GetX();

				SFlashVarValue val = SFlashVarValue::CreateUndefined();
				if (m_typeFlashObj->GetMember("textWidth", val))
				{
					textWidth = (float)val.GetDouble();
				}
			}
		}

		const float padding = 20.f;
		float newXPos = textXPos + textWidth;

		SFlashDisplayInfo info;
		info.SetX(newXPos);
		m_textInputFlashObj->SetDisplayInfo(info);

		SFlashVarValue newWidth(m_backgroundWidth - (newXPos - m_backgroundXPos) - padding);
		m_textInputFlashObj->SetMember("_width", newWidth);
		
		m_pAsset->Update(0.1f);

		if (g_pGameActions)
		{
			g_pGameActions->FilterMPChat()->Enable(true);
		}

		if(IActionMapManager *pActionMapManager = gEnv->pGame->GetIGameFramework()->GetIActionMapManager())
		{
			pActionMapManager->ReleaseFilteredActions();
		}
	
		g_pGame->SetInputEventListenerOverride(this);
	}
}

void CHUD_TextChat::CloseChat(bool clearText)
{
	if (m_bActive)
	{
		m_bActive = false;
		m_bPendingClose = false;
		g_uFrameNum = 0;

		if (clearText)
		{
			if (m_rootFlashObj)
			{
				m_rootFlashObj->SetMember("ChatMessage", "");

				if (m_pAsset)
				{
					m_pAsset->Update(0.1f);
				}
			}
		}

		if (g_pGameActions)
		{
			g_pGameActions->FilterMPChat()->Enable(false);
		}
		
		g_pGame->SetInputEventListenerOverride(NULL);
	}
}

void CHUD_TextChat::OnHUDEvent(const SHUDEvent& event)
{
#if ENABLE_CHAT_MESSAGES

	switch(event.eventType)
	{
		case eHUDEvent_OnStartActivateNewState:
			{
				CRY_ASSERT(m_bPendingClose==false);
				m_bPendingClose = false;
			}
			break;

		case eHUDEvent_OnEndActivateNewState:
			{
				if (m_bPendingClose)
				{
					CloseChat(false);
				}
			}
			break;

		case eHUDEvent_ToggleChatInput:
			{
				if (m_bStateActive)
				{
					const bool team = static_cast<bool>(event.GetData(0).GetBool());
					if (m_bActive)
					{
						CloseChat(true);
					}
					else
					{
						OpenChat(team);
					}
				}
			}
			break;
	};

#endif
}

bool CHUD_TextChat::OnInputEvent(const SInputEvent& inputEvent)
{
	if (ShouldOverrideInput(inputEvent) == false)
		return false;

	bool result = false;
	if (m_bActive)
	{
		if (inputEvent.state==eIS_Pressed)
		{
			if (inputEvent.keyId==eKI_Escape)
			{
				CloseChat(true);

				return true;
			}
			else if ((inputEvent.keyId==eKI_Enter) || (inputEvent.keyId==eKI_NP_Enter))
			{
#if ENABLE_CHAT_MESSAGES
				SFlashVarValue text("");
				if (m_rootFlashObj->GetMember("ChatMessage", text))
				{
					CGameLobby* pLobby = g_pGame->GetGameLobby();
					if(pLobby)
					{
						pLobby->SendChatMessage(m_bTeamChat, text.GetConstStrPtr());
					}
				}
#endif
				
				CloseChat(true);

				return true;
			}
		}

		IFlashPlayer *pFlashPlayer = m_pAsset->GetFlashPlayer();
		if (pFlashPlayer)
		{
			m_input.Input(pFlashPlayer, inputEvent);
		}

		result = true;
	}

	return result;
}


bool CHUD_TextChat::OnInputEventUI(const SInputEvent& inputEvent)
{
	if (ShouldOverrideInput(inputEvent) == false)
		return false;

	bool result = false;
	if (m_bActive)
	{
		IFlashPlayer *pFlashPlayer = m_pAsset->GetFlashPlayer();
		if (pFlashPlayer)
		{
			m_input.Input(pFlashPlayer, inputEvent);
		}

		result = true;
	}

	return result;
}

bool CHUD_TextChat::ShouldOverrideInput(const SInputEvent& inputEvent)
{
	if(gEnv->IsDedicated() || inputEvent.keyId == eKI_SYS_Commit || gEnv->pConsole->GetStatus() || inputEvent.deviceType!=eIDT_Keyboard)
		return false;

	CWarningsManager *pWarnings = g_pGame->GetWarnings();
	if(pWarnings != NULL && pWarnings->IsActive())
		return false;

	if (m_bStateActive==false)
		return false;

	return true;
}
