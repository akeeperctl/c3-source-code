//////////////////////////////////  CRYTEK  ///////////////////////////////////
//
//  Crytek Engine Source File.
//  Copyright (C), Crytek Studios, 2011.
// -------------------------------------------------------------------------
//  File Name        : HUD_InterestVideo.h
//  Author           : Jan Neugebauer
//  Description      : Shows an video of the interest point you're focussing on
//  Notice           : N/A
//
///////////////////////////////////////////////////////////////////////////////

#ifndef __HUDINTERESTVIDEO_H__
#define __HUDINTERESTVIDEO_H__

#include "HUD/Objects/HUDObject.h"

//////////////////////////////////////////////////////////////////////////

class CHUD_InterestVideo : public CHUDObject
{

public:
	
private:

	enum DirtyFlags
	{
		eDF_None			= 0,
		eDF_Animation	= BIT(1),
		eDF_StopAll		= BIT(2),
		eDF_All				= 0xFF
	};

public:

	CHUD_InterestVideo();
	virtual ~CHUD_InterestVideo();

	//CHUDObject
	virtual void		Update(float frameTime);
	virtual void		OnHUDEvent(const SHUDEvent& event);
	virtual void		OnFSCommand(const char* command, const char* param);
	virtual void		Init();
	virtual void		PreDelete();
	//~CHUDObject

private:
	void StopAll();
	void StopVideo();
	void PlayVideo(const EntityId entity, const float fDelay);
	void PlayScanningAnim(const float fDelay);

	CryFixedStringT<128>	m_videoPath;
	CryFixedStringT<64>		m_entityClassName;

	IFlashVariableObject*	m_pRootObject;
	IFlashVariableObject* m_videoObject;
	IFlashVariableObject* m_progressObject;

	EntityId	m_entity;

	float			m_fScanningAnimationTime;
	float			m_fScanningAnimationTimer;
	float			m_fVideoTime;
	float			m_fVideoTimer;

	bool			m_visible;
	bool			m_bVisorActive;

	uint8			m_dirty;

};


//////////////////////////////////////////////////////////////////////////

#endif //__HUDINTERESTVIDEO_H__

