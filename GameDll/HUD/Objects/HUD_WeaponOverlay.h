#ifndef __HUDWEAPONOVERLAY_H__
#define __HUDWEAPONOVERLAY_H__

#include "HUD/Objects/HUDObject.h"
#include "HUD/HUDTypes.h"

//////////////////////////////////////////////////////////////////////////
// Forward declarations
//////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////

class CHUD_WeaponOverlay : public CHUDObject
{

public:
#if ENABLE_HUD_EXTRA_DEBUG
	friend class CHUDSpammer;
#endif // ENABLE_HUD_EXTRA_DEBUG

	CHUD_WeaponOverlay();
	virtual ~CHUD_WeaponOverlay();

	//CHUDObject
	virtual void		Init();
	virtual void		PreDelete();
	virtual void		Update(float frameTime);
	virtual void		OnHUDEvent(const SHUDEvent& event);
	virtual void		StateActivated(const bool active);
	//~CHUDObject

private:
	enum EEffectState
	{
		eES_None = 0,
		eES_FadingIn	= BIT(1),
		eES_Showing		=	BIT(2),
		eES_FadingOut = BIT(3),
	};

	void Clear();
	void SetEffectState(const EEffectState effectState, const float fEffectTime);
	void UpdateEffect(const float fFrameTime);

	IFlashVariableObject*		m_pObjectRoot;
	float										m_fCurrentEffectTime;
	float										m_fEffectDuration;
	EEffectState						m_effectState;
};

//////////////////////////////////////////////////////////////////////////

#endif

