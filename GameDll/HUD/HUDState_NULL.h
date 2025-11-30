#ifndef __HUDSTATE_NULL_H__
#define __HUDSTATE_NULL_H__

//////////////////////////////////////////////////////////////////////////

#include "IHUDState.h"

#include "Utility/CryWatch.h"

//////////////////////////////////////////////////////////////////////////

class CHUDStateNull : public IHUDState
{

public:

	CHUDStateNull() {}
	virtual ~CHUDStateNull() {}

	virtual void			Initialize		(const XmlNodeRef object, CHUDObjectManager* pObjectManager, CUIElementManager* pElementManager, CHUDStateManager* pStateManager) {}
	virtual void			Update				(float frameTime, CHUDObjectManager* pObjectManager) {}
	virtual void			Advance       (float frameTime, CHUDObjectManager* pObjectManager) {}
	virtual void			Draw					() const {}

	void			SetActive( const bool active, const bool recursive ) {}
	bool			IsActive() const { return false; }

	const THUDObjects*     GetObjects() const {return NULL;};
	const TRequiredStates* GetDepStates() const { return NULL; }
	const TUIElements* GetElements() const { return NULL; };
	const TModeAddonsList* GetModeAddons() const { return NULL; };

#if ENABLE_HUD_EXTRA_DEBUG
	void DebugDraw()
	{
		CryWatch( "HUDStateNull for '%s'", g_pGame->GetHUD()->GetStateManager()->FindStateName(this) );
	}
#endif //ENABLE_HUD_EXTRA_DEBUG

#if ENABLE_HUD_TESTS
	TRequiredStates GetDepAncestralStates() const { TRequiredStates ret; return ret; }
	const THUDObjectsOkToOverlap* GetAllowedObjectObjectOverlaps( void ) const { return NULL; }
	bool IsObjectAnOverlay( const IHUDObject* pObject ) const { return false; };
	bool IsObjectObjectOverlapAllowed( const IHUDObject* pObject, const IHUDObject* pObject2 ) const { return false; };
#endif // ENABLE_HUD_TESTS

	virtual void GetMemoryUsage(ICrySizer *pSizer) const
	{
		pSizer->AddObject(this,sizeof(*this));
	}
};

//////////////////////////////////////////////////////////////////////////

#endif // __HUDSTATE_NULL_H__
