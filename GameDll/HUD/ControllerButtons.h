#ifndef __CONTROLLERBUTTONS_H__
#define __CONTROLLERBUTTONS_H__

#include "FrontEnd/MenuData.h"

// Forward declares
enum EControlScheme;

//////////////////////////////////////////////////////////////////////////

enum EControllerButtonFrame
{
	eButton_A_Cross = 1,
	eButton_B_Circle,
	eButton_X_Square,
	eButton_Y_Triangle,
	eButton_Start,
	eButton_Back_Select,
	eButton_LAnalog,
	eButton_RAnalog,
	eButton_LShoulder_L1,
	eButton_RShoulder_R1,
	eButton_LTrigger_L2,
	eButton_RTrigger_R2,
	eButton_LAnalogBtn_L3,
	eButton_RAnalogBtn_R3,
	eButton_DPad_Horizontal,
	eButton_DPad_Vertical,
	eButton_DPad_4Ways,
	eButton_DPad_Up,
	eButton_DPad_Down,
	eButton_DPad_Left,
	eButton_DPad_Right,
	eButton_Key_1,
	eButton_Key_2,
	eButton_Key_3,
	eButton_Key_4,
	eButton_Clickable,
};

struct IHUDAsset;
struct IFlashVariableObject;

class CControllerButtons : public CMenuObject
{
public:
	enum ControlFlags
	{
		eCF_None															= 0<<0,
		eCF_ControlScheme_Keyboard_Hide				= BIT(0),
		eCF_ControlScheme_KeyboardMouse_Hide	= BIT(1),
		eCF_ControlScheme_XBoxController_Hide	= BIT(2),
		eCF_ControlScheme_PS3Controller_Hide	= BIT(3),
		eCF_All																= 0xFFFF
	};

	enum SetType
	{
		eUT_None															= 0,
		eUT_ActionButton											= 1,
		eUT_MenuButton												= 2
	};

	CControllerButtons();
	virtual ~CControllerButtons();

	// CMenuObject
	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();
	virtual void OnControlSchemeChanged(const EControlScheme controlScheme);
	//~CMenuObject

	void SetAsset(IHUDAsset* pAsset, const char* path);
	void SetAsset(IFlashPlayer* pPlayer, const char* path);
	void SetAsset(IFlashPlayer* pPlayer);
	void ClearAsset();
	void SetVisible(bool visible);

	void SetActionButton(const char* actionName, const char* actionMapName = "crysis2_common");
	void SetMenuButton(const char* actionName);

	void SetControlFlags(const int controlFlags) { m_controlFlags = controlFlags; }
	int GetControlFlags() const { return m_controlFlags; }
	void UpdateVisibility();
	void UpdateActionButton(const EControlScheme overrideControlScheme = eControlScheme_NotSpecified);

	void SetDisplayButtonHolds(const bool bDisplay);
	void HoldTriggered(const bool bSuccessful);
	void UpdateHoldProgress();

	int GetIcon() const { return (int)m_icon; }
	void SetIcon(const EControllerButtonFrame frame);

	static EControllerButtonFrame GetButtonFrame(const char* inputName, const bool confirmBackSwap);

private:
	void UpdateMenuButton();

	CryFixedStringT<32>			m_name;						// Identifier
	CryFixedStringT<128>		m_assetRootPath;	// Used to remember state (Needed for OnControlSchemeChanged)
	CryFixedStringT<32>			m_actionName;			// Used to remember state (Needed for OnControlSchemeChanged)
	CryFixedStringT<16>			m_actionMapName;	// Used to remember state (Needed for OnControlSchemeChanged)
	IFlashVariableObject*		m_pObject;
	IFlashVariableObject*		m_pHoldProgress;	// Icon hold clip, animate frames 2-102
	int											m_controlFlags;
	int											m_lastHoldFrame;
	EControllerButtonFrame	m_icon;
	bool										m_bDisplayButtonHolds; // Whether to show button hold animations
	bool										m_bHoldTriggered;
	SetType									m_setType;				// Used to remember state (Needed for OnControlSchemeChanged)
	bool										m_bVisible;
	bool										m_bClickable;
};


//////////////////////////////////////////////////////////////////////////

#endif //__CONTROLLERBUTTONS_H__
