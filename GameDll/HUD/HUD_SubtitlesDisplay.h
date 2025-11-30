#ifndef __HUDSUBTITLESOBJECT_H__
#define __HUDSUBTITLESOBJECT_H__

#include "HUD/Objects/HUDObject.h"
#include "HUD/ControllerButtons.h"
#include "FrontEnd/FlashFrontEndTypes.h"

//////////////////////////////////////////////////////////////////////////


class CHUD_SubtitlesDisplay : public CHUDObject
{

public:

	CHUD_SubtitlesDisplay();
	virtual ~CHUD_SubtitlesDisplay();

	virtual void		Init();
	virtual void		PreDelete();
	virtual void		OnHUDEvent(const SHUDEvent& event);
	virtual void		Serialize(TSerialize ser);

private:

	void AlwaysUpdate(float frameTime);
	void UpdateSubtitles();
	void DrawSubtitles();
	void ShowSkipPrompt();
	void HideSkipPrompt();
	void ChangeControlScheme(const EControlScheme controlScheme);
	bool IsActive() const;

	IFlashVariableObject*		m_root;
	IFlashVariableObject*		m_skipPrompt;

	float										m_skipWaitTimer;
	float										m_skipFadeTimer;

	EControlScheme					m_controlScheme;

	bool										m_drawSubtitles;
	bool										m_drawSkipPrompt;
	bool										m_bForceDrawSubtitles;
};


//////////////////////////////////////////////////////////////////////////

#endif

