#ifndef __MENUS_MINIGAME_FRAMEWORK_POPUP_H__
#define __MENUS_MINIGAME_FRAMEWORK_POPUP_H__

#include "FrontEnd/WarningsManager.h"
#include "StringUtils.h"
#include "FrontEnd/MinigameFramework/MinigameFrameworkTypes.h"

//////////////////////////////////////////////////////////////////////////

struct IFlashVariableObject;
class CMinigame;

//////////////////////////////////////////////////////////////////////////

class CMinigameLoaderPopup : public ICustomWarningPopUp, public IMinigameEventListener
{
private:

public:
	CMinigameLoaderPopup();
	~CMinigameLoaderPopup();

	// ICustomWarningPopUp
	virtual void InitFromXml(const IItemParamsNode* pXMLParams);
	virtual const char* GetName() { return GetPopupName(); } // Unique name used to identify it
	virtual const char* GetFlashPath() { return m_flashPath.c_str(); }
	virtual THUDWarningId GetID() { return m_id; }

	virtual bool AddWarningPopUp();
	virtual void RemoveWarningPopUp();
	virtual void InitWarningPopUp() {};
	virtual void Update(float frameTime);
	virtual void Draw();

	virtual void OnCommand(const char* pCommand, const char* pArgs);
	virtual bool OnInputEvent(const SInputEvent &rInputEvent);
	virtual bool OnInputEventUI(const SInputEvent &rInputEvent);
	virtual bool OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent) { return false; }
	virtual void OnControlSchemeChanged(const EControlScheme curControlScheme) {}

	virtual bool IsUseGrabInputAndPause() const { return false; };
	virtual bool IsUseWarningScreenDarken() const { return false; };

	virtual IFlashPlayer* GetFlashPlayer() { return m_pPlayer; }
	// ~ICustomWarningPopUp

	// IMinigameEventListener
	virtual void OnMinigameEvent(const EMinigameEvent event);
	// ~IMinigameEventListener

	void Init(IFlashPlayer* pPlayer);
	void PreDelete();

	static const char* GetPopupName() { return "MinigameLoaderPopup"; }
	static CMinigame* LoadMinigame(const char* szMinigameName, const char* szMinigameDifficultyId);
private :

	void Close();
	
	CryFixedStringT<128>					m_flashPath;
	THUDWarningId									m_id;
	IFlashPlayer*									m_pPlayer;
	IFlashVariableObject*					m_pRoot;

	bool													m_bCloseOnNextUpdate;
};

//////////////////////////////////////////////////////////////////////////

#endif //__MENUS_MINIGAME_FRAMEWORK_POPUP_H__
