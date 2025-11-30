#ifndef ___HUD_TEXT_CHAT___
#define ___HUD_TEXT_CHAT___

#include "FrontEnd/FrontEndInput.h"
#include "HUD/Objects/HUDObject.h"

//------------------------------------------------------

class CHUD_TextChat : public CHUDObject, IInputEventListener
{
private:
	typedef CHUDObject inherited;

public:

	CHUD_TextChat();
	virtual ~CHUD_TextChat();

	// IHUDObject
	virtual void Draw(void);
	virtual void OnHUDEvent(const SHUDEvent& event);
	virtual void Init(void);
	virtual void PreDelete(void);
	virtual void Update(float frameTime);
	virtual void StateActivated(const bool active);
	// ~IHUDObject

	// IInputEventListener
	bool OnInputEvent(const SInputEvent& inputEvent);
	bool OnInputEventUI(const SInputEvent& inputEvent);
	// ~IInputEventListener

private:

	bool ShouldOverrideInput(const SInputEvent& inputEvent);

	void OpenChat(bool team);
	void CloseChat(bool clearText);
	
	CFrontEndInput	m_input;

	IFlashVariableObject* m_rootFlashObj;
	IFlashVariableObject* m_typeFlashObj;
	IFlashVariableObject* m_textInputFlashObj;
	
	IHUDAsset*            m_pAsset;

	float									m_backgroundXPos;
	float									m_backgroundWidth;

	bool									m_bTeamChat;
	bool									m_bActive;
	bool									m_bStateActive;
	bool									m_bPendingClose;
};

#endif // ___HUD_TEXT_CHAT___
