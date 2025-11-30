#ifndef ___HUDSUBASSETMANAGER_H___
#define ___HUDSUBASSETMANAGER_H___


#include "HUD/HUDFSCommandHandler.h"

struct IHUDObject;
struct IHUDAsset;


//////////////////////////////////////////////////////////////////////////


namespace HUDSubAssetManager
{
	void LoadSubAsset(IHUDObject* pParent, const char* checkReturnName, IHUDAsset* pAsset, const char* flashPath, const char* filePath);
	bool ListenForSubAssetLoad(IHUDObject* pParent, const char* checkReturnName);
	bool IsSubAssetLoaded(IHUDObject* pParent);
	void Clear();
};

#endif //___HUDSUBASSETMANAGER_H___
