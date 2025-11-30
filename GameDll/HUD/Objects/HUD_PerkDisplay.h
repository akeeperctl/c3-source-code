#ifndef __HUD_PERKDISPLAY_H__
#define __HUD_PERKDISPLAY_H__

#include "HUD/Objects/HUDObject.h"

#define HUD_PERKDISPLAY_MAXPERKICONS 4

//////////////////////////////////////////////////////////////////////////


class CHUD_PerkDisplay : public CHUDObject
{
	DECLARE_TYPE(CHUD_PerkDisplay, CHUDObject);
public:

	enum EDirtyFlags
	{
		eDF_None	= 0,
		eDF_Perks	= BIT(0),
		eDF_All		= 0xFFFF
	};

	struct SPerkIcon
	{
		SPerkIcon() : m_name(""), m_category(""), m_valueMemberName(""), m_alphaMemberName(""), m_maximumMemberName(""), m_icon(NULL), m_parent(NULL), m_object(NULL), m_maximum(false)
		{}

		void Init(IHUDAsset* pAsset, const char* category, const char* path);
		void UpdateFromName();
		void UpdateAlpha(const float alpha);
		void ClearAll();
		void ClearData();

		CryFixedStringT<32>		m_name;
		CryFixedStringT<16>		m_category;
		CryFixedStringT<16>		m_valueMemberName;
		CryFixedStringT<16>		m_alphaMemberName;
		CryFixedStringT<16>		m_maximumMemberName;
		IFlashVariableObject* m_icon;
		IFlashVariableObject* m_parent;
		IFlashVariableObject* m_object;
		bool									m_maximum;
	};

	CHUD_PerkDisplay();
	virtual ~CHUD_PerkDisplay();

	virtual void Update(float frameTime);
	virtual void Init();
	virtual void PreDelete();
	virtual void OnHUDEvent(const SHUDEvent& event);

private:

	void UpdatePerkIcons();

	CryFixedArray<SPerkIcon, HUD_PERKDISPLAY_MAXPERKICONS> SOFT(m_icons);

	float SOFT(m_timer);
	float SOFT(m_fadeTime);
	float SOFT(m_delayTime);

	uint SOFT(m_dirty);
};


//////////////////////////////////////////////////////////////////////////

#endif //__HUD_PERKDISPLAY_H__

