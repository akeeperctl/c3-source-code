#ifndef __MENUDATAPROFILE_H__
#define __MENUDATAPROFILE_H__

#include "FrontEnd/MenuData.h"
#include "WarningsManager.h"

//////////////////////////////////////////////////////////////////////////

struct IFlashPlayer;

//////////////////////////////////////////////////////////////////////////


class CMenuProfileDeleteButton: public CMenuObject
{
public:

	CMenuProfileDeleteButton();
	virtual ~CMenuProfileDeleteButton();

	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void OnControlSchemeChanged(const EControlScheme controlScheme);
};


//////////////////////////////////////////////////////////////////////////


class CMenuProfileSelection	: public CMenuScreen
														, public IGameWarningsListener
{
public:

	// IHUDWarningsListener
	virtual bool OnWarningReturn(THUDWarningId id, const char* returnValue);
	virtual void OnWarningRemoved(THUDWarningId id) {}
	// ~IHUDWarningsListener

	CMenuProfileSelection();
	virtual ~CMenuProfileSelection();

	virtual CMenuObject* InitializeChild(const XmlNodeRef paramNode);
	virtual void Close();
	virtual void OnCommand(const char* command, const char* param);
	virtual bool OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent);

private:

	void PushData();
	void SetProfile(const char* name);
	void CreateProfile(const char* name);
	void SelectDeleteCurrentProfile();
	void DeleteCurrentProfile();

	CMenuProfileDeleteButton* m_pDeleteProfileButton;
	CBackButton* m_pBackButton;
};


//////////////////////////////////////////////////////////////////////////

#endif //__MENUDATAPROFILE_H__
