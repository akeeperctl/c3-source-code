#include "StdAfx.h"

#include "FrontEnd/MenuDataBlazeCreate.h"
#include "IFlashPlayer.h"
#include "FrontEndDefines.h"
#include "FlashFrontEnd.h"
#include "FrontendUtils.h"
#include "IPlayerProfiles.h"
#include "HUD/HUDUtils.h"

#include "GameUtils.h"

#include "TypeInfo_impl.h"
#include "Network/LoginManager/LoginManager.h"

//////////////////////////////////////////////////////////////////////////

#define DEFAULT_LANGUAGE_CODE "EN"
#define DEFAULT_COUNTRY_CODE "US"

//-------------------------------------------------------------------------
// CMenuBlazeCreate
//-------------------------------------------------------------------------
CMenuBlazeCreate::CMenuBlazeCreate()
 : m_pRoot(NULL)
 , m_pCreateSubmitBtn(NULL)
 , m_pCreateCancelBtn(NULL)
 , m_pPassword(NULL)
 , m_pConfirmPassword(NULL)
 , m_pEMail(NULL)
 , m_pCountryDropDown(NULL)
 , m_pEACheck(NULL)
 , m_pThirdPartyCheck(NULL)
 , m_pValidatorPassword(NULL)
 , m_pValidatorConfirmPassword(NULL)
{
}

//-------------------------------------------------------------------------
void CMenuBlazeCreate::Announce(IFlashPlayer* pFlashPlayer)
{
	pFlashPlayer->Advance(0.f); // Advance to make sure subscreen is loaded

	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, m_pRoot);

	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeCreate.Password"), m_pPassword);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeCreate.Password2"), m_pConfirmPassword);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeCreate.Email"), m_pEMail);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeCreate.DropDown_Country"), m_pCountryDropDown);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeCreate.EACheck"), m_pEACheck);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeCreate.ThirdPartyCheck"), m_pThirdPartyCheck);

	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeCreate.ValidatorPassword"), m_pValidatorPassword);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeCreate.ValidatorPassword2"), m_pValidatorConfirmPassword);

	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeCreate.SubmitBtn"), m_pCreateSubmitBtn);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeCreate.CancelBtn"), m_pCreateCancelBtn);

	m_pRoot->Invoke1("SetActiveScreen", "BlazeCreate");

	SPasswordRules* pPasswordRules = g_pGame->GetLoginManager()->GetPasswordRules();

	// Captions
	m_pPassword->SetMember("m_caption", "@ui_blaze_create_password");
	m_pConfirmPassword->SetMember("m_caption", "@ui_blaze_create_confirm_password");
	m_pEMail->SetMember("m_caption", "@ui_blaze_create_email");
	m_pEACheck->SetMember("m_caption", "@ui_blaze_create_ea_opt");
	m_pThirdPartyCheck->SetMember("m_caption", "@ui_blaze_create_thirdparty_opt");
	
	// Tooltips
	if (pPasswordRules)
	{
		wstring passwordTooltipString;
		CryFixedStringT<4> minLen, maxLen;
		minLen.Format("%d", pPasswordRules->minLength);
		maxLen.Format("%d", pPasswordRules->maxLength);
		CHUDUtils::LocalizeStringW(passwordTooltipString, "@ui_blaze_create_password_tooltip", minLen.c_str(), maxLen.c_str(), NULL, NULL);
		m_pPassword->SetMember("m_tooltip", passwordTooltipString.c_str());
	}
	m_pEACheck->SetMember("m_tooltip", "@ui_blaze_create_ea_opt_tooltip");
	m_pThirdPartyCheck->SetMember("m_tooltip", "@ui_blaze_create_thirdparty_opt_tooltip");

	// FS commands
	m_pPassword->SetMember("m_changedFSCmd", "blaze_create_password_changed");
	m_pConfirmPassword->SetMember("m_changedFSCmd", "blaze_create_password_confirm_changed");

	// Defaults
	m_pEMail->SetMember("m_text", m_lastEmail.c_str());	
	m_pEACheck->Invoke1("SetValue", m_lastEACheck);
	m_pThirdPartyCheck->Invoke1("SetValue", m_lastThirdPartyCheck);


	// Passwords textfield
	IFlashVariableObject *pPasswordTextField = NULL;
	if (m_pPassword->GetMember("TextFieldEntry", pPasswordTextField))
	{
		pPasswordTextField->SetMember("password", true);
		if (pPasswordRules)
		{
			pPasswordTextField->SetMember("maxChars", pPasswordRules->maxLength);
		}
		SAFE_RELEASE(pPasswordTextField);
	}
	IFlashVariableObject *pConfirmPasswordTextField = NULL;
	if (m_pConfirmPassword->GetMember("TextFieldEntry", pConfirmPasswordTextField))
	{
		pConfirmPasswordTextField->SetMember("password", true);
		if (pPasswordRules)
		{
			pConfirmPasswordTextField->SetMember("maxChars", pPasswordRules->maxLength);
		}
		SAFE_RELEASE(pConfirmPasswordTextField);
	}
	UpdateValidators();

	// Country Drop down
	CryFixedStringT<32> tempStr;
	SFlashVarValue pArgs[] = { "", "" };
	const int numCountries = ARRAY_COUNT(FrontEndUtils::s_ISO639_1_LanguageCodes);
	for (int i=0; i<numCountries;++i)
	{
		tempStr.Format("@hud_language_%s", FrontEndUtils::s_ISO639_1_LanguageCodes[i]);
		pArgs[0] = tempStr.c_str();
		pArgs[1] = FrontEndUtils::s_ISO639_1_LanguageCodes[i];
		m_pCountryDropDown->Invoke("AddOption", pArgs, ARRAY_COUNT(pArgs));
	}
	m_pCountryDropDown->SetMember("m_caption", "@ui_blaze_create_local");
	m_pCountryDropDown->Invoke1("SelectOptionByValue", m_lastCountryCode.empty() ? DEFAULT_LANGUAGE_CODE : m_lastCountryCode.c_str());


	// Buttons
	m_iconCreateSubmitBtn.SetAsset(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeCreate.SubmitBtn.controllerButton"));
	m_iconCreateCancelBtn.SetAsset(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeCreate.CancelBtn.controllerButton"));

	m_iconCreateSubmitBtn.SetActionButton("menu_confirm", "menu");
	m_iconCreateCancelBtn.SetActionButton("menu_back", "menu");

	m_pCreateSubmitBtn->Invoke1("ShowControllerButton", false);
	m_pCreateCancelBtn->Invoke1("ShowControllerButton", false);

	EControlScheme curControlScheme = g_pGame->GetFlashFrontEnd()->GetCurControlScheme();
	OnControlSchemeChanged(curControlScheme);
}

//-------------------------------------------------------------------------
void CMenuBlazeCreate::Close()
{
	FE_FLASHOBJ_SAFERELEASE(m_pRoot);
	FE_FLASHOBJ_SAFERELEASE(m_pPassword);
	FE_FLASHOBJ_SAFERELEASE(m_pConfirmPassword);
	FE_FLASHOBJ_SAFERELEASE(m_pEMail);
	FE_FLASHOBJ_SAFERELEASE(m_pCountryDropDown);
	FE_FLASHOBJ_SAFERELEASE(m_pEACheck);
	FE_FLASHOBJ_SAFERELEASE(m_pThirdPartyCheck);
	FE_FLASHOBJ_SAFERELEASE(m_pValidatorPassword);
	FE_FLASHOBJ_SAFERELEASE(m_pValidatorConfirmPassword);
	FE_FLASHOBJ_SAFERELEASE(m_pCreateSubmitBtn);
	FE_FLASHOBJ_SAFERELEASE(m_pCreateCancelBtn);

	m_iconCreateSubmitBtn.Close();
	m_iconCreateCancelBtn.Close();
}

//-------------------------------------------------------------------------
bool CMenuBlazeCreate::HandleCommand(const char* szCommand, const char* szArgs, void* pUserData)
{
	bool bHandled = false;

	if (!stricmp(szCommand, "mp_loader_submit"))
	{
		CLoginManager* pLoginMgr = g_pGame->GetLoginManager();

		SFlashVarValue nick(""), password(""), confirmPassword(""), email(""), language(""), EACheck(false), ThirdPartyCheck(false);

		m_pPassword->GetMember("m_text", password);
		m_pConfirmPassword->GetMember("m_text", confirmPassword);
		m_pEMail->GetMember("m_text", email);
		m_pCountryDropDown->GetMember("m_currentOptionValue", language);
		m_pEACheck->GetMember("m_bChecked", EACheck);
		m_pThirdPartyCheck->GetMember("m_bChecked", ThirdPartyCheck);

		const char *pEmail = email.GetConstStrPtr();
		const char *pPassword = password.GetConstStrPtr();
		const char *pConfirmPassword = confirmPassword.GetConstStrPtr();
		const char *pLanguageCode = language.GetConstStrPtr();
		const bool bEACheck = EACheck.GetBool();
		const bool bThirdPartyCheck = ThirdPartyCheck.GetBool();

		// Validation
		bool bValidData = true;
		if (pEmail[0] == '\0')
		{
			bValidData = false;
			g_pGame->GetWarnings()->AddWarning( "EmailEmpty", NULL );
		}
		else if (!CLoginManager::ValidateEmail(pEmail))
		{
			bValidData = false;
			g_pGame->GetWarnings()->AddWarning( "BadEmailAddress", NULL );
		}
		else
		{
			int requiredValue = 0;
			CLoginManager::ELocalFieldValidateResult passwordResult = pLoginMgr->ValidatePassword(pPassword, &requiredValue);

			if (passwordResult == CLoginManager::eLFVR_Empty)
			{
				g_pGame->GetWarnings()->AddWarning( "PasswordEmpty", NULL );
				bValidData = false;
			}
			else if (passwordResult != CLoginManager::eLFVR_Valid && passwordResult != CLoginManager::eLFVR_Unavailable)
			{
				const char* pPasswordErrorMsg = pLoginMgr->GetValidationError(passwordResult, "@ui_validation_password", requiredValue);
				g_pGame->GetWarnings()->AddWarningUTF8( g_pGame->GetWarnings()->GetWarningId("ParamOkError"), NULL, pPasswordErrorMsg );
				bValidData = false;
			}
			else if ( !pConfirmPassword || stricmp( pPassword, pConfirmPassword ) )
			{
				g_pGame->GetWarnings()->AddWarning( "PasswordMismatch", NULL );
				bValidData = false;
			}
		}

		if (bValidData && pEmail && pPassword && pLanguageCode)
		{
			// Store incase we need to redraw the screen
			m_lastEmail = pEmail;
			m_lastEACheck = bEACheck;
			m_lastThirdPartyCheck = bThirdPartyCheck;
			m_lastCountryCode = pLanguageCode;

			SCreateAccountResponse response;
			strcpy_s(response.pEmail, ARRAY_COUNT(response.pEmail), pEmail);
			strcpy_s(response.pPassword, ARRAY_COUNT(response.pPassword), pPassword);
			strcpy_s(response.pPersonaName, ARRAY_COUNT(response.pPersonaName), ""); // Name entered as part of the login flow now
			strcpy_s(response.pLanguage, ARRAY_COUNT(response.pLanguage), pLanguageCode);
			response.mEaEmailAllowed = bEACheck;
			response.mThirdPartyEmailAllowed = bThirdPartyCheck;

			// Pass data back to the login manager
			pLoginMgr->OnDisplayCreateAccountResponse(response);
		}
		bHandled = true;
	}
	else if(!stricmp(szCommand, "mp_loader_cancelcreate"))
	{
		g_pGame->GetLoginManager()->Back();
		bHandled = true;
	}
	else if (!stricmp(szCommand, "blaze_create_password_changed"))
	{
		UpdateValidators();

		bHandled = true;
	}
	else if (!stricmp(szCommand, "blaze_create_password_confirm_changed"))
	{
		UpdateValidators();

		bHandled = true;
	}

	return bHandled;
}

//-------------------------------------------------------------------------
void CMenuBlazeCreate::UpdateValidators()
{
	SFlashVarValue password(""), confirmPassword("");
	m_pPassword->GetMember("m_text", password);
	m_pConfirmPassword->GetMember("m_text", confirmPassword);
	const char *pPassword = password.GetConstStrPtr();
	const char *pConfirmPassword = confirmPassword.GetConstStrPtr();

	bool bPasswordValid = false;

	// Password
	if (!pPassword || !pPassword[0])
	{
		m_pValidatorPassword->GotoAndStop("off");
	}
	else
	{
		CLoginManager::ELocalFieldValidateResult passwordResult = g_pGame->GetLoginManager()->ValidatePassword(pPassword);
		bPasswordValid = (passwordResult == CLoginManager::eLFVR_Valid || passwordResult == CLoginManager::eLFVR_Unavailable); // If unavailable let it through anyway - it should error on the server side
		m_pValidatorPassword->GotoAndStop(bPasswordValid ? "good" : "bad");
	}

	// Confirm password
	if (!pConfirmPassword || !pConfirmPassword[0])
	{
		m_pValidatorConfirmPassword->GotoAndStop("off");
	}
	else
	{
		const bool bShowPasswordsSame = (bPasswordValid && pPassword && pConfirmPassword && !strcmp(pPassword, pConfirmPassword));
		m_pValidatorConfirmPassword->GotoAndStop(bShowPasswordsSame ? "good" : "bad");
	}
}

//-------------------------------------------------------------------------
void CMenuBlazeCreate::OnControlSchemeChanged(const EControlScheme controlScheme)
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

//-------------------------------------------------------------------------
// CMenuBlazeSelectCountryDoB
//-------------------------------------------------------------------------
CMenuBlazeSelectCountryDoB::CMenuBlazeSelectCountryDoB()
	: m_pRoot(NULL)
	, m_pCountryDropDown(NULL)
	, m_pMonthDropDown(NULL)
	, m_pDayDropDown(NULL)
	, m_pYearDropDown(NULL)
	, m_pCreateSubmitBtn(NULL)
	, m_pCreateCancelBtn(NULL)
{
}

//-------------------------------------------------------------------------
void CMenuBlazeSelectCountryDoB::Announce(IFlashPlayer* pFlashPlayer)
{
	pFlashPlayer->Advance(0.f); // Advance to make sure subscreen is loaded

	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, m_pRoot);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeCountryDoB.SubmitBtn"), m_pCreateSubmitBtn);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeCountryDoB.CancelBtn"), m_pCreateCancelBtn);

	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeCountryDoB.DropDown_Country"), m_pCountryDropDown);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeCountryDoB.DropDown_Month"), m_pMonthDropDown);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeCountryDoB.DropDown_Day"), m_pDayDropDown);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeCountryDoB.DropDown_Year"), m_pYearDropDown);

	m_pRoot->Invoke1("SetActiveScreen", "BlazeCountryDoB");

	CryFixedStringT<32> tempStr;
	SFlashVarValue pArgs[] = { "", "" };

	// Country Drop down
	const int numCountries = ARRAY_COUNT(FrontEndUtils::s_ISO3166_CountryCodes);
	for (int i=0; i<numCountries;++i)
	{
		tempStr.Format("@hud_country_%s", FrontEndUtils::s_ISO3166_CountryCodes[i]);
		pArgs[0] = tempStr.c_str();
		pArgs[1] = FrontEndUtils::s_ISO3166_CountryCodes[i];
		m_pCountryDropDown->Invoke("AddOption", pArgs, ARRAY_COUNT(pArgs));
	}
	m_pCountryDropDown->Invoke1("SetCaptionVisibility", false); // Country caption is part of the screen instead of the object.
	m_pCountryDropDown->Invoke1("SelectOptionByValue", DEFAULT_COUNTRY_CODE);

	// Month dropdown
	pArgs[0] = "@ui_blaze_createdob_drop_down_empty";
	pArgs[1] = 0; // 0 - invalid
	m_pMonthDropDown->Invoke("AddOption", pArgs, ARRAY_COUNT(pArgs));
	for (int i=1; i<=12; ++i)
	{
		tempStr.Format("@ui_month_%.2d", i);
		pArgs[0] = tempStr.c_str();
		pArgs[1] = i;
		m_pMonthDropDown->Invoke("AddOption", pArgs, ARRAY_COUNT(pArgs));
	}
	m_pMonthDropDown->SetMember("m_caption", "@ui_blaze_createdob_month");

	// Day dropdown
	pArgs[0] = "@ui_blaze_createdob_drop_down_empty";
	pArgs[1] = 0;
	m_pDayDropDown->Invoke("AddOption", pArgs, ARRAY_COUNT(pArgs));
	for (int i=1; i<=31; ++i)
	{
		tempStr.Format("%d", i);
		pArgs[0] = tempStr.c_str();
		pArgs[1] = i;
		m_pDayDropDown->Invoke("AddOption", pArgs, ARRAY_COUNT(pArgs));
	}
	m_pDayDropDown->SetMember("m_caption", "@ui_blaze_createdob_day");


	// Year dropdown
	pArgs[0] = "@ui_blaze_createdob_drop_down_empty";
	pArgs[1] = 0;
	m_pYearDropDown->Invoke("AddOption", pArgs, ARRAY_COUNT(pArgs));
	for (int i=2012; i>=1900; --i)
	{
		tempStr.Format("%d", i);
		pArgs[0] = tempStr.c_str();
		pArgs[1] = i;
		m_pYearDropDown->Invoke("AddOption", pArgs, ARRAY_COUNT(pArgs));
	}
	m_pYearDropDown->SetMember("m_caption", "@ui_blaze_createdob_year");

	// Buttons
	m_iconCreateSubmitBtn.SetAsset(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeCountryDoB.SubmitBtn.controllerButton"));
	m_iconCreateCancelBtn.SetAsset(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("BlazeCountryDoB.CancelBtn.controllerButton"));

	m_iconCreateSubmitBtn.SetActionButton("menu_confirm", "menu");
	m_iconCreateCancelBtn.SetActionButton("menu_back", "menu");

	m_pCreateSubmitBtn->Invoke1("ShowControllerButton", false);
	m_pCreateCancelBtn->Invoke1("ShowControllerButton", false);

	EControlScheme curControlScheme = g_pGame->GetFlashFrontEnd()->GetCurControlScheme();
	OnControlSchemeChanged(curControlScheme);
}

//-------------------------------------------------------------------------
void CMenuBlazeSelectCountryDoB::Close()
{
	FE_FLASHOBJ_SAFERELEASE(m_pRoot);
	FE_FLASHOBJ_SAFERELEASE(m_pCountryDropDown);
	FE_FLASHOBJ_SAFERELEASE(m_pMonthDropDown);
	FE_FLASHOBJ_SAFERELEASE(m_pDayDropDown);
	FE_FLASHOBJ_SAFERELEASE(m_pYearDropDown);
	FE_FLASHOBJ_SAFERELEASE(m_pCreateSubmitBtn);
	FE_FLASHOBJ_SAFERELEASE(m_pCreateCancelBtn);

	m_iconCreateSubmitBtn.Close();
	m_iconCreateCancelBtn.Close();
}

//-------------------------------------------------------------------------
bool CMenuBlazeSelectCountryDoB::HandleCommand(const char* szCommand, const char* szArgs, void* pUserData)
{
	bool bHandled = false;

	if (!stricmp(szCommand, "mp_loader_submit"))
	{
		SDisplayCountrySelectResponse response;

		SFlashVarValue optionValue("");
		m_pCountryDropDown->GetMember("m_currentOptionValue", optionValue);
		strcpy_s(response.pCountry, IC3_MAX_COUNTRY_CODE_LENGTH, optionValue.IsConstStr()?optionValue.GetConstStrPtr():"");
		response.pCountry[ IC3_MAX_COUNTRY_CODE_LENGTH-1] = '\0';  // Just to be safe if we later get given large strings

		optionValue = 1;
		m_pDayDropDown->GetMember("m_currentOptionValue", optionValue);
		response.birthDay = (uint8)optionValue.GetDouble();

		optionValue = 1;
		m_pMonthDropDown->GetMember("m_currentOptionValue", optionValue);
		response.birthMonth = (uint8)optionValue.GetDouble();

		optionValue = 2012;
		m_pYearDropDown->GetMember("m_currentOptionValue", optionValue);
		response.birthYear = (uint16)optionValue.GetDouble();

		if (response.birthDay>0 && response.birthMonth>0 && response.birthYear>0)
		{
			g_pGame->GetLoginManager()->OnDisplayCountrySelectResponse(response); 
		}
		else
		{
			g_pGame->GetWarnings()->AddWarning( "BlazeCreate_EnterDoB", NULL );
		}
		bHandled = true;
	}
	else if(!stricmp(szCommand, "mp_loader_cancelcreate"))
	{
		g_pGame->GetLoginManager()->Back();
		bHandled = true;
	}

	return bHandled;
}

//-------------------------------------------------------------------------
void CMenuBlazeSelectCountryDoB::OnControlSchemeChanged(const EControlScheme controlScheme)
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

