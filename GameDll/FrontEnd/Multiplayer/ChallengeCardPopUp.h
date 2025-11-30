#ifndef __MENUS_CHALLENGE_CARD_POPUP_H__
#define __MENUS_CHALLENGE_CARD_POPUP_H__

//--------------------------------------------------------------------------------------------------------------

#include "FrontEnd/WarningsManager.h"
#include "Challenges/ChallengeEnums.h"
#include "FrontEnd/Multiplayer/UIChallengeCard.h"

//--------------------------------------------------------------------------------------------------------------

struct IFlashVariableObject;
struct SSelectableArray; 

//---------------------------------------------------------------------------

class CChallengeCardPopUp : public ICustomWarningPopUp
{
public:
	CChallengeCardPopUp();
	~CChallengeCardPopUp();

	// ICustomWarningPopUp
	virtual void InitFromXml(const IItemParamsNode* pXMLParams);
	virtual const char* GetName() { return GetChallengeCardPopUpName(); } // Unique name used to identify it
	virtual const char* GetFlashPath() { return m_flashPath.c_str(); }
	virtual THUDWarningId GetID() { return m_id; }

	virtual bool AddWarningPopUp();
	virtual void RemoveWarningPopUp();
	virtual void InitWarningPopUp();
	virtual void Update(float frameTime);

	virtual void OnCommand(const char* pCommand, const char* pArgs);
	virtual bool OnInputEvent(const SInputEvent &rInputEvent);
	virtual bool OnInputEventUI(const SInputEvent &rInputEvent) { return false; }
	virtual bool OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent);
	virtual void OnControlSchemeChanged(const EControlScheme curControlScheme);
	
	virtual IFlashPlayer* GetFlashPlayer() { return m_pFlashPlayer; }
	// ~ICustomWarningPopUp

	void Init(IFlashPlayer* pFlashPlayer);
	void PreDelete();

	static const char* GetChallengeCardPopUpName() { return "ChallengeCardPopUp"; }

private :
	void CloseMe();

private:
	CUIChallengeCard			m_uiChallengeCard;

	CryFixedStringT<64>   m_flashPath;
	IFlashPlayer*         m_pFlashPlayer;

	THUDWarningId					m_id;

	bool                  m_bCloseNextFrame;
	bool                  m_bUpdateNextFrame;

	IFlashVariableObject*	m_pRoot;
};

//--------------------------------------------------------------------------------------------------------------

#endif //__MENUS_CHALLENGE_CARD_POPUP_H__
