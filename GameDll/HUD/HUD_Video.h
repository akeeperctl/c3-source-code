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

#ifndef __HUDVIDEO_H__
#define __HUDVIDEO_H__

#include "HUD/Objects/HUDObject.h"
#include "HUD/HUDTypes.h"

//////////////////////////////////////////////////////////////////////////

struct ISoundMoodManager;
struct ICVar;


class CHUD_Video : public CHUDObject
{
#if ENABLE_HUD_EXTRA_DEBUG
	friend class CHUDSpammer;
#endif // ENABLE_HUD_EXTRA_DEBUG

	enum VideoDF
	{
		eDF_None					= BIT(0),
		eDF_Face					= BIT(1),
		eDF_AlienInfoAnim	= BIT(3),
		eDF_All						= 0xFFFF
	};

public:

	CHUD_Video();
	virtual ~CHUD_Video();

	//CHUDObject
	virtual void		Init();
	virtual void		PreDelete();
	virtual void		Update(float frameTime);
	virtual void		OnHUDEvent(const SHUDEvent& event);
	virtual void		StateActivated(const bool active);
	//~CHUDObject

private:

	void OnRadioReceived(const char* name, const float time, const bool isIntercept);

	void UpdateVUMeterValue();
	void UpdateVUMeterFlash();
	void SetVUMeterCategory(const bool add);
	void SetHUDStyle(const EHUDStyle hudStyle);
	void SetShowAlienInfo(const bool bShow);

	CryFixedWStringT<32>		m_faceName;
	
	ISoundMoodManager*			m_pMoodManager;

	IFlashVariableObject*		m_objectRoot;
	IFlashVariableObject*		m_objectIntercept;
	IFlashVariableObject*		m_objectBar;
	IFlashVariableObject*		m_pAlienPluginInfo;

	ICVar*									m_pSoundVolumeCVar;

	float										m_viewTimer;
	float										m_updateTimer;
	float										m_closeTimer;
	
	float										m_curValue;

	EHUDStyle								m_hudStyle;

	bool										m_categoryAdded;
	bool										m_isIntercept;
	bool										m_bAlienPluginShowing;

	uint										m_dirtyFlags;

};


//////////////////////////////////////////////////////////////////////////

#endif

