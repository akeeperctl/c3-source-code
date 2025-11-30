#ifndef __IHUDOBJECT_H__
#define __IHUDOBJECT_H__


//////////////////////////////////////////////////////////////////////////

#include "HUD/HUD.h"
#include "HUD/HUDEventDispatcher.h"
#include "HUD/HUDFSCommandHandler.h"
#include "HUD/HUDDefines.h"

#include "IFlashPlayer.h"

//////////////////////////////////////////////////////////////////////////

struct IHUDAsset;
class ScreenLayoutManager;
class CHUDObjectFactory;
class CHUDState;


//////////////////////////////////////////////////////////////////////////


struct IHUDObject
{
	DECLARE_TYPELIB(IHUDObject);

	virtual					~IHUDObject() {}

	virtual void 		Initialize(const XmlNodeRef object, const char* whichAssetType) = 0;
	virtual void		Init() = 0;
#ifdef SOFTCODE_ENABLED
	virtual void		SoftCodeInitOnRuntime() = 0;
#endif
	virtual void		PreDelete() = 0;
	virtual void		Update(float frameTime) = 0;
	virtual void		Draw() = 0;
	virtual void		OnHUDEvent(const SHUDEvent& event) = 0;
	virtual void		OnFSCommand(const char* command, const char* param) = 0;
	virtual void		OnSubAssetLoaded() = 0;
	virtual void		StateActivated( const bool active ) = 0;
	virtual void    SetVisible( const bool show ) = 0;
	virtual void    ForceVisible( const bool show ) = 0;
	virtual bool		NeedSerialize() = 0;
	virtual void		Serialize(TSerialize ser) = 0;

	virtual bool		HasClassName( const char* className ) = 0;
	virtual void		SetClassName( const char* className ) = 0;
	virtual void		ManagerPreDeleteAssets() = 0;
	virtual void		ManagerDeleteAssetRefs() = 0;
	virtual void		ManagerPostInitForceAdvance() = 0;
	virtual void		ManagerAdvanceAndRender(const float deltaFTime, CHUDObjectManager* pObjectManager) = 0;
	virtual uint32	GetClassHashID() = 0;

	virtual IHUDEventListener* GetHUDEventListener() = 0;

	virtual IHUDAsset*	GetAsset(const char* asset) = 0;

	virtual void		UnloadOnDemandAsset(const char* szAssetName, IHUDAsset* pAsset, IFlashPlayer* pCurrentFlashPlayer, IFlashPlayer* pNewFlashPlayer, const bool bForceWithoutFlag = false) = 0;
	virtual void		UnloadOnDemandAssetData(const char* szAssetName, IHUDAsset* pAsset) = 0;
	virtual void		PostUnloadOnDemandAssetData(const char* szAssetName, IHUDAsset* pAsset) = 0;
	virtual void		LoadOnDemandAsset(const char* szAssetName, IHUDAsset* pAsset, IFlashPlayer* pCurrentFlashPlayer, IFlashPlayer* pNewFlashPlayer, const bool bForceWithoutFlag = false) = 0;
	virtual void		LoadOnDemandAssetData(const char* szAssetName, IHUDAsset* pAsset) = 0;
#if ENABLE_HUD_EXTRA_DEBUG
	virtual void DebugDraw( void ) = 0;
	virtual const char * DbgGetClassName(void) const = 0;
#endif // ENABLE_HUD_EXTRA_DEBUG

};

//////////////////////////////////////////////////////////////////////////

#endif

