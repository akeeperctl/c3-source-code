#ifndef __MENUDATAMODSCREEN_H__
#define __MENUDATAMODSCREEN_H__

#include "FrontEnd/MenuData.h"
#include "FrontEnd/MenuDataCollectables.h"
#include "WarningsManager.h"
#include "ModInfoManager.h"
#include "ModInfo.h"

//////////////////////////////////////////////////////////////////////////

struct IFlashPlayer;


//////////////////////////////////////////////////////////////////////////

class CMenuModCampaignButton: public CMenuAssetButton
{
public:

	CMenuModCampaignButton()
	: CMenuAssetButton()
	{}
	virtual ~CMenuModCampaignButton() {};

	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
};

//////////////////////////////////////////////////////////////////////////

class CMenuModsScreenButton: public CMenuButton
{
public:

	CMenuModsScreenButton()
		: CMenuButton()
	{}
	virtual ~CMenuModsScreenButton() {};

	virtual void OnCommand(const char* command, const char* param);
};

//////////////////////////////////////////////////////////////////////////

class CMenuModCampaignScreen : public CMenuAssetScreen
{
public:

	CMenuModCampaignScreen() 
	: CMenuAssetScreen()
	, m_pModLevelButtonTemplate(NULL)
	{
		SetScreenClassType(eMSCT_ImageGallery);
		m_modLevelButtons.reserve(5);
	}
	virtual ~CMenuModCampaignScreen() { ClearModLevelButtons(); }

	// CMenuAssetButton
	virtual CMenuObject* InitializeChild(const XmlNodeRef pParamNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	// CMenuAssetButton

private:
	void ClearModLevelButtons();
	bool PopulateModLevelButtons();

private:
	typedef std::vector<CMenuAssetButton*> ModLevelButtons;

	ModLevelButtons m_modLevelButtons;
	CMenuAssetButton* m_pModLevelButtonTemplate;
};

//////////////////////////////////////////////////////////////////////////

class CMenuModScreen : public CMenuScreen, public IGameWarningsListener
{
public:
	enum EMainActionType
	{
		eMAT_LOADMOD,
		eMAT_UNLOADMOD,
		eMAT_PLAYSPLVL,
	};

public:
	CMenuModScreen()
		: CMenuScreen()
		, m_iSelectedModIndex(-1)
		, m_selectedActionType(eMAT_LOADMOD)
		, m_bReadmeModalOpen(false)
	{}
	virtual ~CMenuModScreen() {};

	// IGameWarningsListener
	virtual bool OnWarningReturn(THUDWarningId id, const char* returnValue);
	virtual void OnWarningRemoved(THUDWarningId id) {};
	// ~IGameWarningsListener

	virtual bool OnInputEvent(const SInputEvent &rInputEvent);
	virtual bool OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent);
	virtual void OnCommand(const char* command, const char* param);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void OnControlSchemeChanged(const EControlScheme controlScheme);

private:
	void UpdateData();
	void UpdateButtons();
	void UpdatePadButtonDisplay();

	void UpdatePopupStatus();
	void ResetToDefault();
	void PlayLevel();
	void LoadNonLevelMod();
	
private:
	int m_iSelectedModIndex;
	EMainActionType m_selectedActionType;
	bool m_bReadmeModalOpen;
};

//////////////////////////////////////////////////////////////////////////

#endif //__MENUDATAMODSCREEN_H__
