#ifndef __HUDSTATE_H__
#define __HUDSTATE_H__

#include "IHUDState.h"
#include <TypeLibrary.h>

//////////////////////////////////////////////////////////////////////////

struct IHUDObject;

//////////////////////////////////////////////////////////////////////////

#if ENABLE_HUD_TESTS
typedef std::map<const IHUDObject*,THUDObjects> THUDObjectsOkToOverlap;
#endif // ENABLE_HUD_TESTS

//////////////////////////////////////////////////////////////////////////

class CHUDState : public IHUDState, public ISoftCodeListener
{
public:

	CHUDState();
	virtual ~CHUDState();

	//ISoftCodeListener
	virtual void InstanceReplaced(void* pOldInstance, void* pNewInstance);
	//~ISoftCodeListener

	virtual void			Initialize		(const XmlNodeRef object, CHUDObjectManager* pObjectManager, CUIElementManager* pElementManager, CHUDStateManager* pStateManager);
	virtual void			Update				(float frameTime, CHUDObjectManager* pObjectManager);
	virtual void			Advance				(float frameTime, CHUDObjectManager* pObjectManager);
	virtual void			Draw					() const;

	virtual void			SetActive( const bool active, const bool recursive );
	virtual bool			IsActive() const { return m_active; }

	virtual const THUDObjects* GetObjects() const {return &m_objects;};
	virtual const TRequiredStates* GetDepStates() const { return &m_otherRequiredStates; }
	virtual const TUIElements* GetElements() const { return &m_uiElements; };
	virtual const TModeAddonsList* GetModeAddons() const { return &m_modeAddons; };

#if ENABLE_HUD_EXTRA_DEBUG
	virtual void DebugDraw();
	void InitializeWithSingleObject( IHUDObject* pObject );
#endif //ENABLE_HUD_EXTRA_DEBUG

#if ENABLE_HUD_TESTS
	virtual TRequiredStates GetDepAncestralStates() const;
	virtual const THUDObjectsOkToOverlap* GetAllowedObjectObjectOverlaps( void ) const { return &m_allowedOverlaps; }
	virtual bool IsObjectAnOverlay( const IHUDObject* pObject ) const;
	virtual bool IsObjectObjectOverlapAllowed( const IHUDObject* pObject, const IHUDObject* pObject2 ) const;
#endif // ENABLE_HUD_TESTS

	virtual void GetMemoryUsage(ICrySizer *pSizer) const
	{
		pSizer->AddObject(this,sizeof(*this));
		pSizer->AddContainer(m_objects);		
		pSizer->AddContainer(m_uiElements);		
	}
private:
	
	THUDObjects m_objects;
	TUIElements m_uiElements;
	TModeAddonsList m_modeAddons;

	bool		    m_active;

	TRequiredStates m_otherRequiredStates;

#if ENABLE_HUD_TESTS
	CHUDStateManager* m_stateManager;
	CHUDObjectManager* m_objectManager;
	THUDObjects m_overlayObjects;
	THUDObjectsOkToOverlap m_allowedOverlaps;
#endif // ENABLE_HUD_TESTS

};

//////////////////////////////////////////////////////////////////////////

#endif

