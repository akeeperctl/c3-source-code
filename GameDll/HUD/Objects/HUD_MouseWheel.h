#ifndef __HUD_MOUSE_WHEEL_H__
#define __HUD_MOUSE_WHEEL_H__
#pragma once

#include "HUD/Objects/HUDObject.h"
#include "IHardwareMouse.h"
#include "NanoSuitDefs.h"

struct IHUDAsset;

class CHUD_MouseWheel: public CHUDObject, public IHardwareMouseEventListener
{
public:
	enum E_MOUSEWHEELSTATE
	{
		eNone, //Start state
		eCORE,
		eSTEALTH,
		eARMOR,
		eVISOR,
		eWEAPONCUST,
		eSUITCUST,
	};

	CHUD_MouseWheel();
	~CHUD_MouseWheel();

	void Init();
	void PreDelete();

	void OnHUDEvent(const SHUDEvent& event);
	void SetVisible( const bool show ){}
	virtual void Update(float frameTime);

	//IHardwareMouse
	virtual void OnHardwareMouseEvent(int iX,int iY,EHARDWAREMOUSEEVENT eHardwareMouseEvent, int wheelDelta = 0);
	//~IHardwareMouse

private:
	void ApplyCurrentState(E_MOUSEWHEELSTATE state);
	void ActivateHoverState(E_MOUSEWHEELSTATE state);
	void ActivateSuitMode(ENanoSuitMode suitMode);
	void ActivateVisor();

	void OpenMouseWheel();
	void CloseMouseWheel();
	void ResetHoverState();

	void UpdateMouseWheel(int iX, int iY);
	void UpdateSuitStateButtons();

private:
	Vec2 m_vMouseStartPos;

	IHUDAsset* m_p2DAllInOneAsset;

	IFlashVariableObject* m_pMouseWheelRoot;
	IFlashVariableObject* m_pStealthRoot;
	IFlashVariableObject* m_pArmorRoot;
	IFlashVariableObject* m_pStealth;
	IFlashVariableObject* m_pArmor;
	IFlashVariableObject* m_pWeaponCust;
	IFlashVariableObject* m_pSuitCust;
	IFlashVariableObject* m_pVisor;
	IFlashVariableObject* m_pCore;
	IFlashVariableObject* m_pRoot;
	IFlashVariableObject* m_pArrow;

	E_MOUSEWHEELSTATE m_eCurrentState;

	bool m_active;
	bool m_suitStateButtonsEnabled;
	bool m_visorActive;
};

#endif