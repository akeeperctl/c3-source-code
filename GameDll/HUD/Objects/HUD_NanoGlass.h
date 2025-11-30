#ifndef __HUD_NANO_GLASS_H__
#define __HUD_NANO_GLASS_H__

#include "HUD/Objects/HUDObject.h"

class CHUDAsset_CgfFlash;
struct IHUDAsset;

//-----------------------------------------------------------------------------------------------------
// Hud nano glass used for armour post effect and menu background

class CHUD_NanoGlass : public CHUDObject
{
private :
	typedef CHUDObject inherited;

public:
	CHUD_NanoGlass();
	virtual ~CHUD_NanoGlass();

	virtual void		Init();
	virtual void		Update(float frameTime);
	virtual void		OnHUDEvent(const SHUDEvent& event);
	virtual void    SetVisible( const bool show );

private:

	void						SetPostEffect(CHUDAsset_CgfFlash* pHudAsset);
	void						SetAlphaOverride(const float alphaOverride);
	void						UpdateAssetSelection(const bool forceUpdate = false);

	IHUDAsset*		m_pNanoGlassFullScreen;
	IHUDAsset*		m_pNanoGlassVignette;

	bool					m_bIsVisible;
	bool					m_bIsFullScreenAsset;
};

#endif // __HUD_NANO_GLASS_H__

