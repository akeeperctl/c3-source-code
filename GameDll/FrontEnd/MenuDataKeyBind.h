#ifndef __MENUDATAKEYBIND_H__
#define __MENUDATAKEYBIND_H__

#include "FrontEnd/MenuData.h"

#include "FrontEnd/FrontEndKeyBindings.h"

//////////////////////////////////////////////////////////////////////////

struct IFlashPlayer;

//////////////////////////////////////////////////////////////////////////

class CMenuOptionsKeybindings : public CMenuApplyScreen, public IFrontEndKeyBindingsListener
{
public:

	CMenuOptionsKeybindings()
		: CMenuApplyScreen()
		, m_pBackButton(NULL)
		, m_pApplyButton(NULL)
		, m_pDefaultButton(NULL)
	{}
	virtual ~CMenuOptionsKeybindings() {};

	// IFrontEndKeyBindingsListener
	virtual void OnKeyBindingsChanged();
	// ~IFrontEndKeyBindingsListener

	virtual CMenuObject* InitializeChild(const XmlNodeRef paramNode);
	virtual bool OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent);
	virtual void OnCommand(const char* command, const char* param);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();

private:
	void ResetToDefault();
	void PushData();
	void UpdateKeybindings();

	CBackButton* m_pBackButton;
	CApplyButton* m_pApplyButton;
	CDefaultButton* m_pDefaultButton;
};

//////////////////////////////////////////////////////////////////////////

#endif //__MENUDATAKEYBIND_H__
