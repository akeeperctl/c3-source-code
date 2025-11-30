#ifndef __MENUDATA_BLAZE_CREATE_H__
#define __MENUDATA_BLAZE_CREATE_H__

#include "FrontEnd/MenuData.h"
#include "ICryLobby.h"
#include "HUD/ControllerButtons.h"
#include "ICrysis3Lobby.h"
//////////////////////////////////////////////////////////////////////////

struct IFlashPlayer;
struct IFlashVariableObject;
class IMenuMultiplayerLoaderTask;

class CMenuBlazeCreate : public CMenuObject
{
public:
	CMenuBlazeCreate();
	virtual ~CMenuBlazeCreate() { };

	// CMenuObject
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();
	virtual bool HandleCommand(const char* szCommand, const char* szArgs, void* pUserData);
	virtual void OnControlSchemeChanged(const EControlScheme controlScheme);
	// ~CMenuObject

private:
	void UpdateValidators();

	static bool IsEmailAddressWellFormed( const char* const pEmail );

	CControllerButtons    m_iconCreateSubmitBtn;
	CControllerButtons    m_iconCreateCancelBtn;

	// Stored previous values
	CryFixedStringT<IC3_MAX_EMAIL_LENGTH>			m_lastEmail;
	CryFixedStringT<4>												m_lastCountryCode;
	bool																			m_lastEACheck;
	bool																			m_lastThirdPartyCheck;


	IFlashVariableObject *m_pCreateSubmitBtn;
	IFlashVariableObject *m_pCreateCancelBtn;

	IFlashVariableObject *m_pRoot;

	IFlashVariableObject *m_pPassword;
	IFlashVariableObject *m_pConfirmPassword;
	IFlashVariableObject *m_pEMail;
	IFlashVariableObject *m_pCountryDropDown;
	IFlashVariableObject *m_pEACheck;
	IFlashVariableObject *m_pThirdPartyCheck;

	IFlashVariableObject *m_pValidatorPassword;
	IFlashVariableObject *m_pValidatorConfirmPassword;
};


//////////////////////////////////////////////////////////////////////////

class CMenuBlazeSelectCountryDoB : public CMenuObject
{
public:
	CMenuBlazeSelectCountryDoB();
	virtual ~CMenuBlazeSelectCountryDoB() { };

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
	
	IFlashVariableObject *m_pCountryDropDown;
	IFlashVariableObject *m_pMonthDropDown;
	IFlashVariableObject *m_pDayDropDown;
	IFlashVariableObject *m_pYearDropDown;

	IFlashVariableObject *m_pCreateSubmitBtn;
	IFlashVariableObject *m_pCreateCancelBtn;
};

//////////////////////////////////////////////////////////////////////////

#endif	// __MENUDATA_BLAZE_CREATE_H__
