//////////////////////////////////  CRYTEK  ///////////////////////////////////
//
//  Crytek Engine Source File.
//  Copyright (C), Crytek Studios, 2001.
// -------------------------------------------------------------------------
//  File Name        : HUD_Video.h
//  Author           : Jan Neugebauer
//  Description      : Shows an image + audio signal of the person talking to you
//  Notice           : Currently placed on the top left of the screen
//
///////////////////////////////////////////////////////////////////////////////

#ifndef __HUDSTYLE_H__
#define __HUDSTYLE_H__

#include "HUD/Objects/HUDObject.h"
#include "HUD/HUDTypes.h"
#include "Audio/AudioSignalPlayer.h"

//////////////////////////////////////////////////////////////////////////

class CHUD_Style : public CHUDObject
{

public:
	
private:

	enum DirtyFlags
	{
		eDF_None	= 0,
		eDF_Style = BIT(1),
		eDF_All		= 0xFF
	};

public:

	CHUD_Style();
	virtual ~CHUD_Style();

	//CHUDObject
	virtual void		Update(float frameTime);
	virtual void		OnHUDEvent(const SHUDEvent& event);

	virtual void		SetVisible(const bool show) {}
	//~CHUDObject

private:

	void OnPrepareItemSelected(const EntityId item);
	void OnItemSelected(const EntityId item);
	void SetOvercharge(const float fOvercharge);
	void SetAmmoArea(const bool bUseAlienHudVersion);

	CAudioSignalPlayer		m_switchOn;
	CAudioSignalPlayer		m_switchOff;
	CAudioSignalPlayer		m_distortion;

	EHUDStyle m_currentStyle;
	uint8			m_dirty;
	bool			m_bVisible;
	
	bool	m_bOvercharged;
	bool	m_bUsingAlienWeapon;
	bool	m_bShowEntryVideoNextStyleChange;
};


//////////////////////////////////////////////////////////////////////////

#endif

