#ifndef __MENUDATA_BLAZE_LOGIN_H__
#define __MENUDATA_BLAZE_LOGIN_H__

#include "FrontEnd/MenuData.h"
#include "ICryLobby.h"
#include "HUD/ControllerButtons.h"
#include "ICrysis3Lobby.h"

//////////////////////////////////////////////////////////////////////////

struct IFlashPlayer;
struct IFlashVariableObject;
class IMenuMultiplayerLoaderTask;

class CMenuBlazeLogin : public CMenuObject, public IGameWarningsListener
{
public:
	CMenuBlazeLogin();
	virtual ~CMenuBlazeLogin();

	// CMenuObject
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();
	virtual bool HandleCommand(const char* szCommand, const char* szArgs, void* pUserData);
	virtual void OnControlSchemeChanged(const EControlScheme controlScheme);
	// ~CMenuObject

	// IGameWarningsListener
	virtual bool OnWarningReturn( THUDWarningId id, const char* pReturnValue );
	virtual void OnWarningRemoved( THUDWarningId id ) { };
	// ~IGameWarningsListener

private:
	CControllerButtons      m_iconLoginLoginBtn;
	CControllerButtons      m_iconLoginBackBtn;
	CControllerButtons      m_iconLoginForgottenBtn;

	CryFixedStringT<IC3_MAX_EMAIL_LENGTH>			m_lastEmail;
	CryFixedStringT<IC3_MAX_PASSWORD_LENGTH>	m_lastPassword;
	bool										m_lastRememberCheck;
	bool										m_hasLastDetails;

	IFlashVariableObject *	m_pRoot;
	IFlashVariableObject *	m_pEMail;
	IFlashVariableObject *	m_pPassword;
	IFlashVariableObject *	m_pRememberCheck;

	IFlashVariableObject *	m_pLoginLoginBtn;
	IFlashVariableObject *	m_pLoginBackBtn;
	IFlashVariableObject *	m_pLoginForgottenBtn;
};


//////////////////////////////////////////////////////////////////////////

class CMenuBlazeToS : public CMenuObject, public IGameWarningsListener
{
public:
	CMenuBlazeToS();
	virtual ~CMenuBlazeToS();

	// CMenuObject
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();
	virtual bool HandleCommand(const char* szCommand, const char* szArgs, void* pUserData);
	// ~CMenuObject

	// IGameWarningsListener
	virtual bool OnWarningReturn( THUDWarningId id, const char* pReturnValue );
	virtual void OnWarningRemoved( THUDWarningId id ) { };
	// ~IGameWarningsListener

	static const char* s_pTermsOfServiceText;
	static const char* s_pPrivacyText;

private:
	enum ETermsType
	{
		eTT_TermsOfService = 0,
		eTT_PivacyPolicy,
	};

	void UpdateTerms();

	ETermsType m_termsType;
	IFlashVariableObject *m_pRoot;
	IFlashVariableObject *m_pTitle;
	IFlashVariableObject *m_pTextField;
};

//////////////////////////////////////////////////////////////////////////

class CMenuBlazePersona : public CMenuObject
{
public:
	CMenuBlazePersona();
	virtual ~CMenuBlazePersona() { };

	// CMenuObject
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();
	virtual bool HandleCommand(const char* szCommand, const char* szArgs, void* pUserData);
	virtual void OnControlSchemeChanged(const EControlScheme controlScheme);
	// ~CMenuObject

private:
	CControllerButtons    m_iconCreateSubmitBtn;
	CControllerButtons    m_iconCreateCancelBtn;

	IFlashVariableObject *m_pRoot;
	IFlashVariableObject *m_pPersona;

	IFlashVariableObject *m_pCreateSubmitBtn;
	IFlashVariableObject *m_pCreateCancelBtn;
};

//////////////////////////////////////////////////////////////////////////

#endif	// __MENUDATA_BLAZE_LOGIN_H__
