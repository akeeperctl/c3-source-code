#include "StdAfx.h"

#include "FrontEnd/MenuDataBlazeLogin.h"
#include "IFlashPlayer.h"
#include "FrontEndDefines.h"
#include "FlashFrontEnd.h"
#include <IPlayerProfiles.h>
#include "HUD/HUDUtils.h"

#include "TypeInfo_impl.h"
#include "Network/LoginManager/LoginManager.h"

//////////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------------
// CMenuBlazeLogin
//-------------------------------------------------------------------------
CMenuBlazeLogin::CMenuBlazeLogin()
 : m_pRoot(NULL)
 , m_pLoginLoginBtn(NULL)
 , m_pLoginBackBtn(NULL)
 , m_pLoginForgottenBtn(NULL)
 , m_pEMail(NULL)
 , m_pPassword(NULL)
 , m_pRememberCheck(NULL)
 , m_lastRememberCheck(false)
 , m_hasLastDetails(false)
{
}

//-------------------------------------------------------------------------
void CMenuBlazeLogin::Announce(IFlashPlayer* pFlashPlayer)
{
	pFlashPlayer->Advance(0.f); // Advance to make sure subscreen is loaded

	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, m_pRoot);

	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeLogin.Email"), m_pEMail);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeLogin.Password"), m_pPassword);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeLogin.RememberCheck"), m_pRememberCheck);

	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeLogin.LoginBtn"), m_pLoginLoginBtn);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeLogin.BackBtn"), m_pLoginBackBtn);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeLogin.ForgottenBtn"), m_pLoginForgottenBtn);

	m_pRoot->Invoke1("SetActiveScreen", "BlazeLogin");

	m_iconLoginLoginBtn.SetAsset(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeLogin.LoginBtn.controllerButton"));
	m_iconLoginBackBtn.SetAsset(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeLogin.BackBtn.controllerButton"));
	m_iconLoginForgottenBtn.SetAsset(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeLogin.ForgottenBtn.controllerButton"));

	m_iconLoginLoginBtn.SetActionButton("menu_confirm", "menu");
	m_iconLoginBackBtn.SetActionButton("menu_back", "menu");
	m_iconLoginForgottenBtn.SetActionButton("menu_input_2", "menu");

	m_pLoginLoginBtn->Invoke1("ShowControllerButton", false);
	m_pLoginBackBtn->Invoke1("ShowControllerButton", false);
	m_pLoginForgottenBtn->Invoke1("ShowControllerButton", false);

	m_pEMail->SetMember("m_caption", "@ui_blaze_login_email");
	m_pPassword->SetMember("m_caption", "@ui_blaze_login_password");
	m_pRememberCheck->SetMember("m_caption", "@ui_blaze_login_rememberdetails");

	// Passwords textfield
	IFlashVariableObject *pPasswordTextField = NULL;
	if (m_pPassword->GetMember("TextFieldEntry", pPasswordTextField))
	{
		pPasswordTextField->SetMember("password", true);
		//pPasswordTextField->SetMember("maxChars", 10); // TODO: Change to blaze max values
		SAFE_RELEASE(pPasswordTextField);
	}

	if (g_pGame->GetLoginManager()->IsSwitchingToMultiplayer())
	{
		m_pLoginBackBtn->Invoke1("SetDescription", "@menu_btn_back");
	}
	else
	{
		m_pLoginBackBtn->Invoke1("SetDescription", "@menu_btn_skip");
	}

	EControlScheme curControlScheme = g_pGame->GetFlashFrontEnd()->GetCurControlScheme();
	OnControlSchemeChanged(curControlScheme);

	string email = "";
	string password = "";
	bool rememberCheck = false;

	// If we have already entered something before, show it again
	if (m_hasLastDetails)
	{
		email = m_lastEmail.c_str();
		password = m_lastPassword.c_str();
		rememberCheck = m_lastRememberCheck;
	}
	else
	{
		// If we haven't entered anything show what we have saved
		if (IPlayerProfileManager *pPlayerProfileManager = gEnv->pGame->GetIGameFramework()->GetIPlayerProfileManager())
		{
			const char *user = pPlayerProfileManager->GetCurrentUser();
			if(IPlayerProfile *pProfile = pPlayerProfileManager->GetCurrentProfile(user))
			{
				bool remember = false;
				if (pProfile->GetAttribute("Blaze.LoginRememberDetails", remember))
				{
					rememberCheck = remember;
					if ( remember )
					{
						pProfile->GetAttribute("Blaze.LoginEmail", email);
						pProfile->GetAttribute("Blaze.LoginPass", password);
					}
				}
			}
		}

#ifndef _RELEASE
		// Override with config file
		const char *pDefaultEmail = g_pGame->GetLoginManager()->Debug_GetEmail();
		const char *pDefaultPassword = g_pGame->GetLoginManager()->Debug_GetPassword();
		if (pDefaultEmail[0])
		{
			email = pDefaultEmail;
		}
		if (pDefaultPassword[0])
		{
			password = pDefaultPassword;
		}
#endif
	}

	m_pEMail->SetMember("m_text", email.c_str());
	m_pPassword->SetMember("m_text", password.c_str());	
	m_pRememberCheck->Invoke1("SetValue", rememberCheck);
}

//-------------------------------------------------------------------------
void CMenuBlazeLogin::Close()
{
	FE_FLASHOBJ_SAFERELEASE(m_pRoot);

	FE_FLASHOBJ_SAFERELEASE(m_pEMail);
	FE_FLASHOBJ_SAFERELEASE(m_pPassword);
	FE_FLASHOBJ_SAFERELEASE(m_pRememberCheck);

	FE_FLASHOBJ_SAFERELEASE(m_pLoginLoginBtn);
	FE_FLASHOBJ_SAFERELEASE(m_pLoginBackBtn);
	FE_FLASHOBJ_SAFERELEASE(m_pLoginForgottenBtn);

	m_iconLoginLoginBtn.Close();
	m_iconLoginBackBtn.Close();
	m_iconLoginForgottenBtn.Close();
}

//-------------------------------------------------------------------------
bool CMenuBlazeLogin::HandleCommand(const char* szCommand, const char* szArgs, void* pUserData)
{
	bool bHandled = false;

#if USE_BLAZE
	if (stricmp(szCommand, "mp_loader_login")==0)
	{
		SFlashVarValue email(""), password(""), remember(false);

		m_pEMail->GetMember("m_text", email);
		m_pPassword->GetMember("m_text", password);
		m_pRememberCheck->GetMember("m_bChecked", remember);

		const char* pEmail = email.GetConstStrPtr(); 
		const char* pPassword = password.GetConstStrPtr(); 
		const bool bRememberCheck = remember.GetBool();

		// Store values so we can show them if we fail to login
		m_lastEmail = pEmail;
		m_lastPassword = pPassword;
		m_lastRememberCheck = bRememberCheck;
		m_hasLastDetails = true;
		
		if (pEmail[0] == '\0')
		{
			g_pGame->GetWarnings()->AddWarning( "EmailEmpty", NULL );
		}
		else if (pPassword[0] == '\0')
		{
			g_pGame->GetWarnings()->AddWarning( "PasswordEmpty", NULL );
		}
		else
		{
			SDisplayLoginResponse response;
			strcpy_s(response.pEmail, ARRAY_COUNT(response.pEmail), pEmail);
			strcpy_s(response.pPassword, ARRAY_COUNT(response.pPassword), pPassword);

			CLoginManager *pLoginMgr = g_pGame->GetLoginManager();
			pLoginMgr->StoreLoginDetails(pEmail, pPassword, bRememberCheck);
			pLoginMgr->OnDisplayLoginResponse(response);
		}
		bHandled = true;
	}
	else if(!strcmp(szCommand, "mp_loader_forgottenpassword"))
	{
		SFlashVarValue email("");
		m_pEMail->GetMember("m_text", email);
		const char* pEmail = email.GetConstStrPtr(); 

		g_pGame->GetWarnings()->AddInputFieldWarning("ForgottenPassword", this, IC3_MAX_EMAIL_LENGTH, pEmail, " -~");
		bHandled = true;
	}
	else if (stricmp(szCommand, "mp_loader_back") == 0)
	{
		g_pGame->GetLoginManager()->Logout();
		TFlashFrontEndPtr pFlashMenu = g_pGame->GetFlashFrontEnd();
		if (pFlashMenu)
		{
			if (gEnv->bMultiplayer)
			{
				pFlashMenu->Execute(CFlashFrontEnd::eFECMD_switch_game, "singleplayer");
			}
			else
			{
				pFlashMenu->Execute(CFlashFrontEnd::eFECMD_gotoPageClearStack, "main");
			}
		}
		bHandled = true;
	}
#endif

	return bHandled;
}

//-------------------------------------------------------------------------
void CMenuBlazeLogin::OnControlSchemeChanged(const EControlScheme controlScheme)
{
	const bool show = (controlScheme!=eControlScheme_Keyboard) && (controlScheme!=eControlScheme_KeyboardMouse);
	if(show)
	{
		m_iconLoginLoginBtn.OnControlSchemeChanged(controlScheme);
		m_iconLoginBackBtn.OnControlSchemeChanged(controlScheme);
		m_iconLoginForgottenBtn.OnControlSchemeChanged(controlScheme);
	}
	m_pLoginLoginBtn->Invoke1("ShowControllerButton", show);
	m_pLoginBackBtn->Invoke1("ShowControllerButton", show);
	m_pLoginForgottenBtn->Invoke1("ShowControllerButton", show);
}

//-------------------------------------------------------------------------
bool CMenuBlazeLogin::OnWarningReturn( THUDWarningId id, const char* pReturnValue )
{
	if (id == g_pGame->GetWarnings()->GetWarningId("ForgottenPassword"))
	{
		if (pReturnValue && strcmp(pReturnValue, "*cancel*"))
		{
			if (CLoginManager::ValidateEmail(pReturnValue))
			{
				g_pGame->GetLoginManager()->ForgotPassword(pReturnValue);
			}
			else
			{
				g_pGame->GetWarnings()->AddWarning( "BadEmailAddress", NULL );
			}
		}
	}
	return true;
}

//-------------------------------------------------------------------------
CMenuBlazeLogin::~CMenuBlazeLogin()
{
	if (CWarningsManager *pWarnings = g_pGame->GetWarnings())
	{
		pWarnings->CancelCallbacks(this);
	}
}

//////////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------------
// CMenuBlazeToS
//-------------------------------------------------------------------------
const char* CMenuBlazeToS::s_pTermsOfServiceText = "";
const char* CMenuBlazeToS::s_pPrivacyText = "";

//-------------------------------------------------------------------------
CMenuBlazeToS::CMenuBlazeToS()
	: m_termsType(eTT_TermsOfService)
	, m_pRoot(NULL)
	, m_pTitle(NULL)
	, m_pTextField(NULL)
{
}

//-------------------------------------------------------------------------
void CMenuBlazeToS::Announce(IFlashPlayer* pFlashPlayer)
{
	pFlashPlayer->Advance(0.f); // Advance to make sure subscreen is loaded

	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, m_pRoot);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("TOSTitle.TOSTitle"), m_pTitle);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("TOSTextfield"), m_pTextField);

	m_termsType = eTT_TermsOfService;

	UpdateTerms();
}

//-------------------------------------------------------------------------
void CMenuBlazeToS::Close()
{
	FE_FLASHOBJ_SAFERELEASE(m_pRoot);
	FE_FLASHOBJ_SAFERELEASE(m_pTitle);
	FE_FLASHOBJ_SAFERELEASE(m_pTextField);
}

//-------------------------------------------------------------------------
void CMenuBlazeToS::UpdateTerms()
{
	if (m_termsType == eTT_TermsOfService)
	{
		m_pTitle->SetText("@ui_blaze_tos_title_tos");
		m_pTextField->SetTextHTML(s_pTermsOfServiceText);
	}
	else // eTT_PivacyPolicy
	{
		m_pTitle->SetText("@ui_blaze_tos_title_pp");
		m_pTextField->SetTextHTML(s_pPrivacyText);
	}

	m_pRoot->Invoke0("UpdateScrollbar");
}

//-------------------------------------------------------------------------
bool CMenuBlazeToS::HandleCommand(const char* szCommand, const char* szArgs, void* pUserData)
{
	bool bHandled = false;

	if (!stricmp(szCommand, "blaze_accept_tos"))
	{
		if (m_termsType == eTT_TermsOfService)
		{
			m_termsType = eTT_PivacyPolicy;
			UpdateTerms();
		}
		else // eTT_PivacyPolicy
		{
			const bool bResponse = true; 
			g_pGame->GetLoginManager()->OnDisplayLegalDocsResponse(bResponse); 
		}

		bHandled = true;
	}
	else if(!stricmp(szCommand, "blaze_decline_tos"))
	{
		g_pGame->GetWarnings()->AddWarning( "BlazeDeclineToS", this );

		bHandled = true;
	}

	return bHandled;
}

//-------------------------------------------------------------------------
bool CMenuBlazeToS::OnWarningReturn( THUDWarningId id, const char* pReturnValue )
{
	if ( id == g_pGame->GetWarnings()->GetWarningId( "BlazeDeclineToS" ) )
	{
		if ( !stricmp( pReturnValue, "decline" ) )
		{
			const bool bResponse = false; 
			g_pGame->GetLoginManager()->OnDisplayLegalDocsResponse(bResponse); 
		}
	}

	return true;
}

//-------------------------------------------------------------------------
CMenuBlazeToS::~CMenuBlazeToS()
{
	if (CWarningsManager *pWarnings = g_pGame->GetWarnings())
	{
		pWarnings->CancelCallbacks(this);
	}
}


//////////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------------
// CMenuBlazePersona
//-------------------------------------------------------------------------
CMenuBlazePersona::CMenuBlazePersona()
	: m_pRoot(NULL)
	, m_pPersona(NULL)
	, m_pCreateSubmitBtn(NULL)
	, m_pCreateCancelBtn(NULL)
{
}

//-------------------------------------------------------------------------
void CMenuBlazePersona::Announce(IFlashPlayer* pFlashPlayer)
{
	pFlashPlayer->Advance(0.f); // Advance to make sure subscreen is loaded

	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, m_pRoot);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazePersona.Persona"), m_pPersona);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazePersona.SubmitBtn"), m_pCreateSubmitBtn);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazePersona.CancelBtn"), m_pCreateCancelBtn);

	m_pRoot->Invoke1("SetActiveScreen", "BlazePersona");

	// Buttons
	m_iconCreateSubmitBtn.SetAsset(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazePersona.SubmitBtn.controllerButton"));
	m_iconCreateCancelBtn.SetAsset(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazePersona.CancelBtn.controllerButton"));

	m_iconCreateSubmitBtn.SetActionButton("menu_confirm", "menu");
	m_iconCreateCancelBtn.SetActionButton("menu_back", "menu");

	m_pCreateSubmitBtn->Invoke1("ShowControllerButton", false);
	m_pCreateCancelBtn->Invoke1("ShowControllerButton", false);

	EControlScheme curControlScheme = g_pGame->GetFlashFrontEnd()->GetCurControlScheme();
	OnControlSchemeChanged(curControlScheme);

	// Persona textfield
	IFlashVariableObject *pPasswordTextField = NULL;
	if (m_pPersona->GetMember("TextFieldEntry", pPasswordTextField))
	{
		pPasswordTextField->SetMember("restrict", BLAZE_PERSONA_VALID_CHARACTERS);
		pPasswordTextField->SetMember("maxChars", BLAZE_PERSONA_MAX_LENGTH);
		SAFE_RELEASE(pPasswordTextField);
	}

	string personaTooltipString;
	CryFixedStringT<4> minLen, maxLen;
	minLen.Format("%d", BLAZE_PERSONA_MIN_LENGTH);
	maxLen.Format("%d", BLAZE_PERSONA_MAX_LENGTH);
	CHUDUtils::LocalizeString(personaTooltipString, "@ui_blaze_persona_persona_tooltip", minLen.c_str(), maxLen.c_str(), NULL, NULL);
	m_pPersona->SetMember("m_tooltip", personaTooltipString.c_str());
	m_pPersona->SetMember("m_caption", "@ui_blaze_persona_persona");
}

//-------------------------------------------------------------------------
void CMenuBlazePersona::Close()
{
	FE_FLASHOBJ_SAFERELEASE(m_pRoot);
	FE_FLASHOBJ_SAFERELEASE(m_pPersona);
	FE_FLASHOBJ_SAFERELEASE(m_pCreateSubmitBtn);
	FE_FLASHOBJ_SAFERELEASE(m_pCreateCancelBtn);

	m_iconCreateSubmitBtn.Close();
	m_iconCreateCancelBtn.Close();
}

//-------------------------------------------------------------------------
bool CMenuBlazePersona::HandleCommand(const char* szCommand, const char* szArgs, void* pUserData)
{
	bool bHandled = false;

	if (!stricmp(szCommand, "mp_loader_submit"))
	{
		CLoginManager* pLoginMgr = g_pGame->GetLoginManager();

		SFlashVarValue persona("");
		m_pPersona->GetMember("m_text", persona);
		const char *pPersona = persona.GetConstStrPtr();

		// Validate Persona
		bool bValidData = true;
		int requiredValue = 0;
		CLoginManager::ELocalFieldValidateResult personaResult = pLoginMgr->ValidatePersona(pPersona, &requiredValue);

		if (personaResult == CLoginManager::eLFVR_Empty)
		{
			g_pGame->GetWarnings()->AddWarning( "BlazePersonaError_Empty", NULL );
			bValidData = false;
		}
		else if (personaResult != CLoginManager::eLFVR_Valid)
		{
			const char* pValidationErrorMsg = pLoginMgr->GetValidationError(personaResult, "@ui_validation_onlineid", requiredValue);
			g_pGame->GetWarnings()->AddWarningUTF8( g_pGame->GetWarnings()->GetWarningId("ParamOkError"), NULL, pValidationErrorMsg );
			bValidData = false;
		}
	

		if (bValidData)
		{
			SDisplayPersonasResponse responce;
			strcpy_s(responce.pPersonaName, ARRAY_COUNT(responce.pPersonaName), pPersona);
			pLoginMgr->CreatePersona(responce);
		}
		bHandled = true;
	}
	else if(!stricmp(szCommand, "mp_loader_cancel_persona"))
	{
		g_pGame->GetLoginManager()->Logout(CLoginManager::eLA_restartLogin);
		bHandled = true;
	}

	return bHandled;
}

//-------------------------------------------------------------------------
void CMenuBlazePersona::OnControlSchemeChanged(const EControlScheme controlScheme)
{
	const bool show = (controlScheme!=eControlScheme_Keyboard) && (controlScheme!=eControlScheme_KeyboardMouse);
	if(show)
	{
		m_iconCreateSubmitBtn.OnControlSchemeChanged(controlScheme);
		m_iconCreateCancelBtn.OnControlSchemeChanged(controlScheme);
	}

	m_pCreateSubmitBtn->Invoke1("ShowControllerButton", show);
	m_pCreateCancelBtn->Invoke1("ShowControllerButton", show);
}

//////////////////////////////////////////////////////////////////////////
