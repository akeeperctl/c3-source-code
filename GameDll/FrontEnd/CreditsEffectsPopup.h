#ifndef __MENUS_CREDITS_EFFECTS_POPUP_H__
#define __MENUS_CREDITS_EFFECTS_POPUP_H__

#include "Network/GameNetworkDefines.h"
#include "FrontEnd/WarningsManager.h"
#include "StringUtils.h"
#include "HUD/ControllerButtons.h"
#include "Audio/AudioSignalPlayer.h"

//////////////////////////////////////////////////////////////////////////

struct IFlashVariableObject;

//////////////////////////////////////////////////////////////////////////

class CCreditsEffectsPopup : public ICustomWarningPopUp
{
private:

	enum ELoopSounds
	{
		eShot1 = 0,
		eShot2,
		eEngine,
		eNumLoopSounds
	};

public:
	CCreditsEffectsPopup();
	~CCreditsEffectsPopup();

	// ICustomWarningPopUp
	virtual void InitFromXml(const IItemParamsNode* pXMLParams);
	virtual const char* GetName() { return GetCreditsEffectsPopupName(); } // Unique name used to identify it
	virtual const char* GetFlashPath() { return m_flashPath.c_str(); }
	virtual THUDWarningId GetID() { return m_id; }

	virtual bool AddWarningPopUp();
	virtual void RemoveWarningPopUp();
	virtual void InitWarningPopUp() {};
	virtual void Update(float frameTime);

	virtual void OnCommand(const char* pCommand, const char* pArgs);
	virtual bool OnInputEvent(const SInputEvent &rInputEvent);
	virtual bool OnInputEventUI(const SInputEvent &rInputEvent);
	virtual bool OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent) { return false; }
	virtual void OnControlSchemeChanged(const EControlScheme curControlScheme);

	virtual IFlashPlayer* GetFlashPlayer() { return m_pPlayer; }
	// ~ICustomWarningPopUp

	void Init(IFlashPlayer* pPlayer);
	void PreDelete();

	static const char* GetCreditsEffectsPopupName() { return "CreditsEffectsPopup"; }
	static void Show();

private :

	void Close();
	bool IsAnalogInput(const SInputEvent &rInputEvent);

	CryFixedStringT<128>					m_flashPath;
	CAudioSignalPlayer						m_signals[eNumLoopSounds];
	IFlashPlayer*									m_pPlayer;

	THUDWarningId									m_id;

	bool													m_bCloseOnNextUpdate;
};

//////////////////////////////////////////////////////////////////////////

#endif //__MENUS_CREDITS_EFFECTS_POPUP_H__
