#ifndef __HUDOBJECT_H__
#define __HUDOBJECT_H__


//////////////////////////////////////////////////////////////////////////

#include "HUD/HUD.h"
#include "HUD/HUDEventDispatcher.h"
#include "HUD/HUDFSCommandHandler.h"
#include "HUD/HUDDefines.h"
#include "HUD/IHUDObject.h"

#include "IFlashPlayer.h"

//////////////////////////////////////////////////////////////////////////

struct IHUDAsset;
class ScreenLayoutManager;
class CHUDObjectFactory;
class CHUDState;


//////////////////////////////////////////////////////////////////////////


class CHUDObject : public IHUDObject, public IHUDEventListener, public IHUDFSCommandListener
{
	DECLARE_TYPE(CHUDObject, IHUDObject);
	friend class CHUDState;
	friend class CHUDObjectManager;
	friend class CHUDObjectFactory;
	friend struct SHUDModeAddonSet;

public :

	typedef std::map<uint32, IHUDAsset*> TAssets;

public:

	CHUDObject();
	virtual ~CHUDObject();

	virtual void 		Initialize(const XmlNodeRef object, const char* whichAssetType);
	virtual void		Init() {}
#ifdef SOFTCODE_ENABLED
	virtual void		SoftCodeInitOnRuntime() {}
#endif
	virtual void		PreDelete() {}
	virtual void		Update(float frameTime) {}
	virtual void		Draw() {}
	virtual void		OnHUDEvent(const SHUDEvent& event) {}
	virtual void		OnFSCommand(const char* command, const char* param) {}
	virtual void		StateActivated( const bool active );
	virtual void    SetVisible( const bool show );
	virtual void    ForceVisible( const bool show );
	virtual bool		NeedSerialize() {return false;}
	virtual void		Serialize(TSerialize ser) {}
	
#if ENABLE_HUD_TESTS
	const TAssets*	GetAssets( void ) const { return &m_assetSources; };
#endif //ENABLE_HUD_TESTS

#if ENABLE_HUD_EXTRA_DEBUG
	virtual void DebugDraw( void );
	virtual const char * DbgGetClassName(void) const { return m_className; }
#endif // ENABLE_HUD_EXTRA_DEBUG

	void GetMemoryUsage(ICrySizer *pSizer) const;

	virtual bool		HasClassName( const char* className );
	virtual void		SetClassName( const char* className );
	virtual void		ManagerPreDeleteAssets();
	virtual void		ManagerDeleteAssetRefs();
	virtual void		ManagerPostInitForceAdvance();
	virtual void		ManagerAdvanceAndRender(const float deltaFTime, CHUDObjectManager* pObjectManager);
	virtual uint32	GetClassHashID() { return m_classHashID; }

	virtual IHUDEventListener* GetHUDEventListener() { return this; }

	virtual IHUDAsset*	GetAsset(const char* asset);

	virtual void		UnloadOnDemandAsset(const char* szAssetName, IHUDAsset* pAsset, IFlashPlayer* pCurrentFlashPlayer, IFlashPlayer* pNewFlashPlayer, const bool bForceWithoutFlag = false);
	virtual void		UnloadOnDemandAssetData(const char* szAssetName, IHUDAsset* pAsset);
	virtual void		PostUnloadOnDemandAssetData(const char* szAssetName, IHUDAsset* pAsset);
	virtual void		LoadOnDemandAsset(const char* szAssetName, IHUDAsset* pAsset, IFlashPlayer* pCurrentFlashPlayer, IFlashPlayer* pNewFlashPlayer, const bool bForceWithoutFlag = false);
	virtual void		LoadOnDemandAssetData(const char* szAssetName, IHUDAsset* pAsset);

	virtual void		OnSubAssetLoaded() {}

protected:

	IHUDAsset*	GetFirstAsset();

private:
	typedef std::vector<IHUDAsset*> TOnDemandAssets;

	void				InitializeAssets(const XmlNodeRef assets, const char* whichAssetType );
	void				InitializeEvents(const XmlNodeRef events);

	IHUDAsset*	GetAssetClassInstance(const char* name, const char* classType, const char* objectRefName, const char* assetRefName, const char* path, const XmlNodeRef asset, ScreenLayoutManager* pScreenLayout );

	IHUDAsset*	GetGFxClassInstance(const char* name, const char* path, const XmlNodeRef asset, ScreenLayoutManager* pScreenLayout );
	IHUDAsset*	GetSubGfxClassInstance(const char* name, const char* objectRefName, const char* assetRefName, const char* path, const XmlNodeRef asset, ScreenLayoutManager* pScreenLayout );
	IHUDAsset*	GetCGFClassInstance(const char* cgfSpawnName, const char* cgfFilePath, const XmlNodeRef asset, ScreenLayoutManager* pScreenLayout );
	
	TAssets SOFT(m_assetSources);
	TAssets SOFT(m_assetReferences);

	uint32 SOFT(m_classHashID);

#if ENABLE_HUD_EXTRA_DEBUG
	char m_className[32];
	SOFT_ARRAY(m_className);
#endif

};


//////////////////////////////////////////////////////////////////////////


#endif

