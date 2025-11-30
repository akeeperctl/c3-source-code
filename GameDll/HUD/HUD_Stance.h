#ifndef __HUDSTANCE_H__
#define __HUDSTANCE_H__

#include "HUD/Objects/HUDObject.h"
#include "Actor.h"

//////////////////////////////////////////////////////////////////////////


class CHUD_Stance : public CHUDObject
{

public:

	enum EStanceState
	{
		eStanceState_Hide,
		eStanceState_Display,
		eStanceState_Fade
	};

	CHUD_Stance();
	virtual ~CHUD_Stance();

	virtual void Update(float frameTime);
	virtual void Init();
	virtual void PreDelete();
	
	// IHUDEventListener
	virtual void OnHUDEvent(const SHUDEvent& event);
	//~IHUDEventListener

private:

	IFlashVariableObject* m_objectStance;
	IFlashVariableObject* m_objectTagged;

	float									m_timer;
	float									m_taggedTimer;

	bool									m_currentTagged;
	EStance								m_currentStance;
	EStanceState					m_state;
};


//////////////////////////////////////////////////////////////////////////

#endif

