#ifndef __HUDHACKINGINFO_H__
#define __HUDHACKINGINFO_H__

#include "HUD/Objects/HUDObject.h"

//////////////////////////////////////////////////////////////////////////
// Forward declarations
//////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////

class CHUD_HackingInfo : public CHUDObject
{

public:
#if ENABLE_HUD_EXTRA_DEBUG
	friend class CHUDSpammer;
#endif // ENABLE_HUD_EXTRA_DEBUG

	CHUD_HackingInfo();
	virtual ~CHUD_HackingInfo();

	//CHUDObject
	virtual void		Init();
	virtual void		PreDelete();
	virtual void		Update(float frameTime);
	virtual void		OnHUDEvent(const SHUDEvent& event);
	virtual void		OnFSCommand(const char* command, const char* param);
	virtual void		StateActivated(const bool active);
	//~CHUDObject

private:
	void Show(const bool show);
	void Clear();
	void SetHackingInfo();

	CryFixedWStringT<128>		m_translatedStr;

	IFlashVariableObject*		m_pObjectRoot;

	float										m_fShowTimer;
	EntityId								m_entity;
	bool										m_bHasHackableEntity;
	bool										m_bShowing;
	bool										m_bVisorActive; // Remember so can show weapon info when using visor
};


//////////////////////////////////////////////////////////////////////////

#endif

