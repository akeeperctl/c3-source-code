//////////////////////////////////  CRYTEK  ///////////////////////////////////
//
//  Crytek Engine Source File.
//  Copyright (C), Crytek Studios, 2012.
// -------------------------------------------------------------------------
//  File Name        : HUD_Tutorial.h
//  Author           : Dean Claassen
//  Description      : Controls the tutorial specific hud elements
//
///////////////////////////////////////////////////////////////////////////////

#ifndef __HUDTUTORIAL_H__
#define __HUDTUTORIAL_H__

#include "HUD/Objects/HUDObject.h"
#include "HUD/HUDTypes.h"

//////////////////////////////////////////////////////////////////////////

#define NUM_TUTORIAL_HUDSECTIONS 5

class CHUD_Tutorial : public CHUDObject
{
public:

	CHUD_Tutorial();
	virtual ~CHUD_Tutorial();

	//CHUDObject
	virtual void		Init();
	virtual void		PreDelete();
	virtual void		Update(float frameTime);
	virtual void		OnHUDEvent(const SHUDEvent& event);
	//~CHUDObject

private:
	struct SSectionElement
	{
		SSectionElement()
		: m_pSectionObject(NULL)
		, m_pActiveObject(NULL)
		{
		}
		IFlashVariableObject* m_pSectionObject;
		IFlashVariableObject*	m_pActiveObject;
	};

	SSectionElement					m_sectionElements[NUM_TUTORIAL_HUDSECTIONS];
	IFlashVariableObject*		m_pOjectRoot;
};


//////////////////////////////////////////////////////////////////////////

#endif

