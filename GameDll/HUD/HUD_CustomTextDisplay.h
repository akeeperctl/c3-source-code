#ifndef __HUDCUSTOMTEXTOBJECT_H__
#define __HUDCUSTOMTEXTOBJECT_H__

#include "HUD/Objects/HUDObject.h"

#define CUSTOMTEXTDISPLAY_TYPETIME 0.05f
#define CUSTOMTEXTDISPLAY_FADEOUTTIME 1.f
#define CUSTOMTEXTDISPLAY_FADEINTIME 0.075f

//////////////////////////////////////////////////////////////////////////


class CHUD_CustomTextDisplay : public CHUDObject
{
	typedef int	TCurrentState;

public:
	enum ECustomTextState
	{
		eCTS_None = 0,
		eCTS_InitialAnim = BIT(0),
		eCTS_TextFadeIn = BIT(1),
		eCTS_Typing = BIT(2),
		eCTS_Displaying = BIT(3),
		eCTS_TextFadeOut = BIT(4),
		eCTS_AfterTextFadeOutAnim = BIT(5),
	};


	CHUD_CustomTextDisplay();
	virtual ~CHUD_CustomTextDisplay();

	virtual void		Init();
	virtual void		PreDelete();
	virtual void		Update(float frameTime);
	virtual void		OnHUDEvent(const SHUDEvent& event);

private:
	void SetCustomText(const char* szMsg, 
										 const char* szSubstitutionMsg, 
										 const float fDisplayDuration, 
										 const float fFadeInTime, 
										 const float fFadeOutTime, 
										 const float fTypingTime);
	void ClearCustomText();
	void DrawCustomText();

	IFlashVariableObject*		m_pText;
	CryFixedWStringT<128>		m_origMessage;
	CryFixedWStringT<128>		m_displayingMessage;
	CryFixedWStringT<128>		m_substitutionMessage;
	float										m_fDisplayDuration;
	float										m_fElapsedFadeTime;
	float										m_fElapsedTypeTime;
	float										m_fElapsedDisplayTime;
	float										m_fAnimDisplayTime;
	float										m_fFadeInTime;
	float										m_fFadeOutTime;
	float										m_fTypingTime;
	size_t									m_prevRatio;
	TCurrentState						m_currentState;
};


//////////////////////////////////////////////////////////////////////////

#endif

