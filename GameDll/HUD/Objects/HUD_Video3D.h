//////////////////////////////////  CRYTEK  ///////////////////////////////////
//
//  Crytek Engine Source File.
//  Copyright (C), Crytek Studios, 2001.
// -------------------------------------------------------------------------
//  File Name        : HUD_Video3D.h
//  Author           : Jan Neugebauer
//  Description      : Shows an video
//  Notice           : Currently placed on the top left of the screen
//
///////////////////////////////////////////////////////////////////////////////

#ifndef __HUDVIDEO3D_H__
#define __HUDVIDEO3D_H__

#include "HUD/Objects/HUDObject.h"

//////////////////////////////////////////////////////////////////////////


class CHUD_Video3D : public CHUDObject
{
	DECLARE_TYPE(CHUD_Video3D, CHUDObject);
	enum EDirtyFlags
	{
		eDF_None					= BIT(0),
		eDF_Start					= BIT(1),
		eDF_Stop					= BIT(2),
		eDF_All						= 0xFFFF
	};

public:

	CHUD_Video3D();
	virtual ~CHUD_Video3D();

	//CHUDObject
	virtual void		Init();
	virtual void		PreDelete();
	virtual void		Update(float frameTime);
	virtual void		OnHUDEvent(const SHUDEvent& event);
	virtual void		OnFSCommand(const char* command, const char* param);
	virtual void		StateActivated(const bool active);
	//~CHUDObject

private:

	void Clear();

	CryFixedStringT<256>		SOFT(m_videoPath);
	
	IFlashVariableObject*		SOFT(m_root);

	uint										SOFT(m_dirty);

};


//////////////////////////////////////////////////////////////////////////

#endif //__HUDVIDEO3D_H__

