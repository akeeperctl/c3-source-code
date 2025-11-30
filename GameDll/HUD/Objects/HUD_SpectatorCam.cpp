#include "StdAfx.h"

#include "HUD_SpectatorCam.h"

#include "HUD/HUDDefines.h"
#include "HUD/HUDCVars.h"
#include "HUD/IHUDAsset.h"

#include "Player.h"
#include "Dogtag.h"

#include "Network/Lobby/GameLobby.h"
#include "GameRulesModules/IGameRulesSpectatorModule.h"


const CHUD_SpectatorCamNavigation::SButtonInfo CHUD_SpectatorCamNavigation::s_kButtonInfos[CHUD_SpectatorCamNavigation::eB_NumControllerButtons] =
{
	{ "SpectatorCam.ButtonToggle3", "spectate_gen_nextmode", "default" },
	{ "SpectatorCam.ButtonToggle2", "spectate_gen_prevmode", "default" },
	{ "SpectatorCam.ButtonToggle5", "spectate_3rdperson_nextteammate", "default" },
	{ "SpectatorCam.ButtonToggle4", "spectate_3rdperson_prevteammate", "default" },
	{ "SpectatorCam.ButtonToggle", "spectate_gen_nextcamera", "default" }
};

///////////////////////////////////////////////////////////////////////////////

CHUD_SpectatorCamNavigation::CHUD_SpectatorCamNavigation()
	: m_buttonText_Mode(NULL)
	, m_buttonText_View(NULL)
	, m_buttonText_Camera(NULL)
	, m_followingId(0)
	, m_controlScheme(eControlScheme_NotSpecified)
	, m_specMode(0)
	, m_updateFlags(0)
{
	// ...
}

CHUD_SpectatorCamNavigation::~CHUD_SpectatorCamNavigation()
{
	// ...
}

void CHUD_SpectatorCamNavigation::Init( void )
{
	IHUDAsset* pMainInfo = GetAsset("SpectatorCam");

	//CHUDUtils::ListAllVariables(pMainInfo, "SpectatorCam");

	m_modeNameText.Init( pMainInfo, "SpectatorCam.Follow.Text", 5 );
	m_playerNameText.Init( pMainInfo, "SpectatorCam.PlayerName.Text", 5 );

	HUD_FLASHVAROBJ_REG( pMainInfo, "SpectatorCam.ButtonText", m_buttonText_Mode );
	HUD_FLASHVAROBJ_REG( pMainInfo, "SpectatorCam.ButtonText2", m_buttonText_View );
	HUD_FLASHVAROBJ_REG( pMainInfo, "SpectatorCam.ButtonText3", m_buttonText_Camera );
	
	for(int i=0; i<eB_NumControllerButtons; i++)
	{
		m_controllerIcon[i].SetAsset(pMainInfo, s_kButtonInfos[i].pFlashAsset);
		m_controllerIcon[i].SetActionButton(s_kButtonInfos[i].pAction, s_kButtonInfos[i].pActionMap);
	}

	m_updateFlags = eUF_All;
}

void CHUD_SpectatorCamNavigation::PreDelete( void )
{
	m_modeNameText.PreDelete();
	m_playerNameText.PreDelete();

	HUD_FLASHOBJ_SAFERELEASE(m_buttonText_Mode);
	HUD_FLASHOBJ_SAFERELEASE(m_buttonText_View);
	HUD_FLASHOBJ_SAFERELEASE(m_buttonText_Camera);
}

void CHUD_SpectatorCamNavigation::StateActivated( const bool active )
{
	CHUDObject::StateActivated(active);
	if(active)
	{
		m_updateFlags = eUF_All;
	}
}

void CHUD_SpectatorCamNavigation::Update( float fdeltatime )
{
	IActor* pActor = g_pGame->GetIGameFramework()->GetClientActor();
	if( !pActor )
	{
		// may not be valid during host migrations if PSN have deleted the actor.
		return;
	}

	CPlayer* pPlayer = static_cast<CPlayer*>( pActor );
	uint8 mode = pPlayer->GetSpectatorMode();
	if(mode!=m_specMode)
	{
		m_updateFlags |= eUF_All;
		m_specMode = mode;
	}

	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	if(pFlashFrontEnd)
	{
		EControlScheme curControlScheme = pFlashFrontEnd->GetCurControlScheme();
		if(curControlScheme != m_controlScheme)
		{
			m_updateFlags |= eUF_Controls;
			m_updateFlags |= eUF_SpecMode;
			m_controlScheme = curControlScheme;
		}
	}

	if(m_specMode==CActor::eASM_Follow)
	{
		EntityId  followingEnityId = pPlayer->GetSpectatorTarget();
		if( followingEnityId != m_followingId )
		{
			m_updateFlags |= eUF_Controls;
			m_updateFlags |= eUF_FollowEntity;
			m_followingId = followingEnityId;
		}
	}

	if(m_updateFlags&eUF_SpecMode)
	{
		const bool bConsole = (m_controlScheme!=eControlScheme_Keyboard && m_controlScheme!=eControlScheme_KeyboardMouse);
		string cameraKey = " ";
		if(!bConsole && pFlashFrontEnd)
		{
			const SActionInput* pCameraL = pFlashFrontEnd->GetInputDataFromAction("prev_spectator_target", "default", eControlScheme_KeyboardMouse);
			const SActionInput* pCameraR = pFlashFrontEnd->GetInputDataFromAction("next_spectator_target", "default", eControlScheme_KeyboardMouse);
			if(pCameraL && pCameraR)
			{
				string loca1="";
				loca1.Format("@cc_%s", pCameraL->input.c_str());
				loca1 = CHUDUtils::LocalizeString(loca1.c_str());
				string loca2="";
				loca2.Format("@cc_%s", pCameraR->input.c_str());
				loca2 = CHUDUtils::LocalizeString(loca2.c_str());
				cameraKey.Format("<FONT color=\"#FF9900\">%s/%s:</FONT> ", loca1.c_str(), loca2.c_str());
				cameraKey.MakeUpper();
			}
		}

		if(m_specMode==CActor::eASM_Follow)
		{
			m_buttonText_Camera->SetTextHTML(CHUDUtils::LocalizeStringW("@ui_hud_spec_follow_controls1", cameraKey.c_str()));
		}
		else
		{
			m_buttonText_Camera->SetTextHTML(CHUDUtils::LocalizeStringW("@ui_hud_spec_fixed_controls1", cameraKey.c_str()));
		}
	}

	if(m_updateFlags&eUF_Controls)
	{
		IGameRulesSpectatorModule* pSpectatorModule = g_pGame->GetGameRules()->GetSpectatorModule();
		EntityId uselessOutput;
		const bool bAllowModeSwap = pSpectatorModule && pSpectatorModule->ModeIsAvailable( g_pGame->GetClientActorId(), CActor::eASM_Follow, &uselessOutput );
		const bool bConsole = (m_controlScheme!=eControlScheme_Keyboard && m_controlScheme!=eControlScheme_KeyboardMouse);
		const bool bFollowMode = m_specMode==CActor::eASM_Follow;
		for(int i=0; i<eB_NumControllerButtons; i++)
		{
			m_controllerIcon[i].UpdateActionButton(m_controlScheme);
		}
		m_controllerIcon[eB_NextMode].SetVisible( bConsole && bAllowModeSwap );
		m_controllerIcon[eB_PrevMode].SetVisible( bConsole && bAllowModeSwap );
		m_controllerIcon[eB_NextCam].SetVisible( bConsole );
		m_controllerIcon[eB_PrevCam].SetVisible( bConsole );
		m_controllerIcon[eB_View].SetVisible( bFollowMode && bConsole );
	
		string modeKey = " ";
		string viewKey = " ";
		if(!bConsole && pFlashFrontEnd)
		{
			if(const SActionInput* pMode = pFlashFrontEnd->GetInputDataFromAction("cycle_spectator_mode", "default", eControlScheme_KeyboardMouse))
			{
				modeKey.Format("@cc_%s", pMode->input.c_str());
				modeKey.Format("<FONT color=\"#FF9900\">%s:</FONT> ", CHUDUtils::LocalizeString(modeKey.c_str()));
				modeKey.MakeUpper();
			}
			if(const SActionInput* pView = pFlashFrontEnd->GetInputDataFromAction("spectate_gen_nextcamera", "default", eControlScheme_KeyboardMouse))
			{
				viewKey.Format("@cc_%s", pView->input.c_str());
				viewKey.Format("<FONT color=\"#FF9900\">%s:</FONT> ", CHUDUtils::LocalizeString(viewKey.c_str()));
				viewKey.MakeUpper();
			}
		}

		if(bFollowMode)
		{
			m_buttonText_Mode->SetTextHTML(CHUDUtils::LocalizeStringW("@ui_hud_spec_follow_button_mode", modeKey.c_str()));
			m_buttonText_View->SetTextHTML(CHUDUtils::LocalizeStringW("@ui_hud_spec_follow_button_view", viewKey.c_str()));
		}
		else
		{
			if(bAllowModeSwap)
			{
				m_buttonText_Mode->SetTextHTML(CHUDUtils::LocalizeStringW("@ui_hud_spec_fixed_button_mode", modeKey.c_str()));
			}
			else
			{
				m_buttonText_Mode->SetText("");
			}
			m_buttonText_View->SetText("");
		}
	}

	if(m_updateFlags&eUF_FollowEntity)
	{
		if(mode==CActor::eASM_Follow)
		{
			// update the player name
			bool bShowTitle = true;
			CryFixedStringT<DISPLAY_NAME_LENGTH> displayName("");
			if (CGameLobby *pGameLobby = g_pGame->GetGameLobby())
			{
				if (!pGameLobby->GetPlayerDisplayNameFromEntity(m_followingId, displayName))
				{
	#ifndef _RELEASE
					// If we're tracking an actor then the name lookup should have succeeded - show error text
					if (!g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_followingId))
	#endif
					{
						displayName = "";
						bShowTitle = false;
					}
				}
			}
			m_playerNameText.SetText( displayName.c_str() );

			// update the follow text
			const char* title = bShowTitle ? CHUDUtils::LocalizeString("@ui_hud_spec_currentlywatching") : "";
			m_modeNameText.SetText(title);
		}
		else
		{
			m_followingId = 0;
			m_playerNameText.SetText("");
			m_modeNameText.SetText("");
		}
	}

	m_updateFlags = 0;

	IHUDAsset* pMainInfo = GetAsset("SpectatorCam");
	pMainInfo->Update(fdeltatime);
}

void CHUD_SpectatorCamNavigation::Draw( void )
{
	IHUDAsset* pMainInfo = GetAsset("SpectatorCam");
	pMainInfo->Draw();
}

