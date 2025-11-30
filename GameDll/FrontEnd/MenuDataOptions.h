#ifndef __MENUDATAOPTIONS_H__
#define __MENUDATAOPTIONS_H__

#include "FrontEnd/MenuData.h"

//////////////////////////////////////////////////////////////////////////

class CMenuPlayerControlsScreen : public CMenuApplyScreen
{
public:

	CMenuPlayerControlsScreen();
	virtual ~CMenuPlayerControlsScreen();

	// CMenuScreen
	virtual void Announce(IFlashPlayer* pPlayer);
	//~CMenuScreen
};

//////////////////////////////////////////////////////////////////////////

class CMenuVehicleControlsScreen : public CMenuApplyScreen
{
public:

	CMenuVehicleControlsScreen();
	virtual ~CMenuVehicleControlsScreen();

	// CMenuScreen
	virtual void Announce(IFlashPlayer* pPlayer);
	//~CMenuScreen
};

//////////////////////////////////////////////////////////////////////////

class CMenuOptionsScreen : public CMenuScreen
{
public:

	CMenuOptionsScreen()
	{}
	virtual ~CMenuOptionsScreen() {};

	// CMenuScreen
	virtual void Initialize(const XmlNodeRef paramNode); // TODO: Change return type to bool and refactor all classes
	//~CMenuScreen
};

class CMenuOptionsController : public CMenuApplyScreen
{
public:

	CMenuOptionsController()
	{}
	virtual ~CMenuOptionsController() {};

	// CMenuApplyScreen
	virtual void Initialize(const XmlNodeRef paramNode); // TODO: Change return type to bool and refactor all classes
	//~CMenuApplyScreen
};

//////////////////////////////////////////////////////////////////////////

class CMenuInitialGammaScreen : public CMenuInitialScreen
{
public:

	CMenuInitialGammaScreen() {}
	virtual ~CMenuInitialGammaScreen() {}

	static const char* AttributeName() { return "GammaSettingsViewed"; }
	static bool IsAlreadyShown() { return IsScreenAlreadyShown(AttributeName()); }
	static void ShowInitialGammaScreen(const char* szNextScreen);

protected:

	virtual const char* GetAttributeName() const { return AttributeName(); }
	virtual void ConfirmSettings();

};

//////////////////////////////////////////////////////////////////////////

class CMenuInitialOverscanBordersScreen : public CMenuInitialScreen
{
public:

	CMenuInitialOverscanBordersScreen() {}
	virtual ~CMenuInitialOverscanBordersScreen() {}

	static const char* AttributeName() { return "OverscanBordersSettingsViewed"; }
	static bool IsAlreadyShown() { return IsScreenAlreadyShown(AttributeName()); }
	static void ShowInitialOverscanBordersScreen(const char* pNextScreen);

protected:

	virtual const char* GetAttributeName() const { return AttributeName(); }
	virtual void ConfirmSettings();

};

//////////////////////////////////////////////////////////////////////////

class CMenuOverscanBordersSizer: public CMenuObject
{
public:

	CMenuOverscanBordersSizer();
	virtual ~CMenuOverscanBordersSizer();

	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();

private:

	float								m_min;
	float								m_max;
	float								m_step;
	IFlashVariableObject*				m_pSubScreen;
};


//////////////////////////////////////////////////////////////////////////


#endif /* ~__MENUDATAOPTIONS_H__*/

