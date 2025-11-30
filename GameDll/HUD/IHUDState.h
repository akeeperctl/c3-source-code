#ifndef __IHUDSTATE_H__
#define __IHUDSTATE_H__

//////////////////////////////////////////////////////////////////////////

#include "HUDDefines.h"

//////////////////////////////////////////////////////////////////////////

struct IHUDState;
class CHUDStateManager;
class CHUDObjectManager;
class CUIElementManager;
struct IHUDObject;
struct IHUDUIElement;
struct SHUDStateGameModeAddon;

//////////////////////////////////////////////////////////////////////////

typedef std::vector<IHUDObject*> THUDObjects;
typedef std::vector<IHUDState*>  TRequiredStates;
typedef std::vector<IHUDUIElement*> TUIElements;
typedef std::vector<SHUDStateGameModeAddon*> TModeAddonsList;

#if ENABLE_HUD_TESTS
typedef std::map<const IHUDObject*,THUDObjects> THUDObjectsOkToOverlap;
#endif // ENABLE_HUD_TESTS

//////////////////////////////////////////////////////////////////////////

struct IHUDState
{

	virtual ~IHUDState() {}

	virtual void			Initialize		(const XmlNodeRef object, CHUDObjectManager* pObjectManager, CUIElementManager* pElementManager, CHUDStateManager* pStateManager) = 0;
	virtual void			Update				(float frameTime, CHUDObjectManager* pObjectManager) = 0;
	virtual void			Advance       (float frameTime, CHUDObjectManager* pObjectManager) = 0;
	virtual void			Draw					() const = 0;

	virtual void			SetActive( const bool active, const bool recursive ) = 0;
	virtual bool			IsActive() const = 0;

	virtual const THUDObjects* GetObjects() const = 0;
	virtual const TRequiredStates* GetDepStates() const = 0;
	virtual const TUIElements* GetElements() const = 0; // Gets the Non-Flash elements for this state.
	virtual const TModeAddonsList* GetModeAddons() const = 0;
	//virtual void      PrintObjectInfo(  CHUDObjectManager* pObjectManager ) const = 0;

#if ENABLE_HUD_EXTRA_DEBUG
	virtual void DebugDraw() = 0;
#endif //ENABLE_HUD_EXTRA_DEBUG

#if ENABLE_HUD_TESTS
	virtual TRequiredStates GetDepAncestralStates() const = 0;
	virtual const THUDObjectsOkToOverlap* GetAllowedObjectObjectOverlaps( void ) const = 0;
	virtual bool IsObjectAnOverlay( const IHUDObject* pObject ) const = 0;
	virtual bool IsObjectObjectOverlapAllowed( const IHUDObject* pObject, const IHUDObject* pObject2 ) const = 0;
#endif // ENABLE_HUD_TESTS

	virtual void GetMemoryUsage(ICrySizer *pSizer) const=0;
};


#endif //__HUDSTATE_H__
