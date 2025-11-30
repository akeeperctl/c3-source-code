#ifndef __HUDAMMOLOG_H__
#define __HUDAMMOLOG_H__

#include "HUD/Objects/HUDObject.h"

#define NUM_AVAILABLE_AMMO_LINES 7

struct IFlashVariableObject;

//////////////////////////////////////////////////////////////////////////


class CHUD_AmmoLog : public CHUDObject
{

public:

	struct SLogEntry
	{
		SLogEntry() : m_timer(0.0f), m_text(L"") {}

		CryFixedWStringT<64>	m_text;
		float									m_timer;
	};

	enum DirtyFlags
	{
		eDF_None						= 0<<0,
		eDF_AmmoPickup			= BIT(0),
		eDF_ItemPickup			= BIT(1),
		eDF_All							= 0xFFFF
	};


	CHUD_AmmoLog();
	virtual ~CHUD_AmmoLog();

	virtual void						Init();
	virtual void						PreDelete();
	virtual void						Update	(float frameTime);

	virtual void						OnHUDEvent(const SHUDEvent& event);
	virtual void						StateActivated(const bool active);

private:

	void										UpdateVisible();
	void										UpdateLog();
	void										OnAmmoPickup(const int increase, const IEntityClass* pAmmoClass);
	void										SetFade(const float ratio);

	SLogEntry								m_entries[NUM_AVAILABLE_AMMO_LINES];

	IFlashVariableObject*		m_root;

	bool										m_hasActiveEntries;
	bool										m_weaponInfoVisible;
	bool										m_stateActive;
	bool										m_forceInfiniteInventoryAmmo;
	bool										m_isBooting;

	uint8										m_dirty;
};


//////////////////////////////////////////////////////////////////////////

#endif //__HUDAMMOLOG_H__

