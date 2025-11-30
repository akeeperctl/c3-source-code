/*
SaveLoad Icon/Text hud object, Jan Mueller, 2010
*/

#ifndef __HUD_SAVELOADDISPLAY_H__
#define __HUD_SAVELOADDISPLAY_H__

#include "HUD/Objects/HUDObject.h"
#include "HUD/HUD.h"

//////////////////////////////////////////////////////////////////////////

class CHUD_SaveLoadDisplay : public CHUDObject
{
	typedef CHUDObject inherited;

public :

	CHUD_SaveLoadDisplay();
	virtual ~CHUD_SaveLoadDisplay();

	//CHUDObject
	void Init           ( void );
	void PreDelete      ( void );
	void OnHUDEvent			( const SHUDEvent& event );
	virtual void StateActivated( const bool active );
	//~CHUDObject

private :

	void AlwaysUpdate(const float frameTime);
	void DrawSaveIcon();
	void SetIconVisible(const bool visible);

	IFlashVariableObject* m_saveLoadDisplay;
	bool m_visible;
	bool m_active;
};

#endif //__HUD_SAVELOADDISPLAY_H__

