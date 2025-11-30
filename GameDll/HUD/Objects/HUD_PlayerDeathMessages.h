#ifndef __HUD_PLAYERDEATHMESSAGES_H__
#define __HUD_PLAYERDEATHMESSAGES_H__

#include "HUD/Objects/HUDObject.h"

struct IHUDAsset;

class CHUD_PlayerDeathMessages : public CHUDObject
{
public :
	CHUD_PlayerDeathMessages();
	~CHUD_PlayerDeathMessages();

private :
	// CHUDObject
	virtual void		Init();
	/*
	virtual void    PreDelete();
	virtual void		Update(float frameTime);
	virtual void		Draw();
	*/
	virtual void		OnHUDEvent(const SHUDEvent& event);
	//~CHUDObject

private :
	CryFixedStringT<64> m_hintStr;
	IHUDAsset* m_pAsset;

};

#endif // __HUD_PLAYERDEATHMESSAGES_H__