#include "StdAfx.h"

#include "HUD/HUDSubAssetManager.h"
#include "HUD/IHUDObject.h"
#include "HUD/IHUDAsset.h"

#include "StringUtils.h"


//////////////////////////////////////////////////////////////////////////

namespace
{

	struct SParentObject
	{
		uint32	m_hash;
		bool		m_isLoaded;
	};

	typedef std::map<IHUDObject*, SParentObject> TParentObjects;

	static TParentObjects s_parents;

	class CFSCommandListener : public IHUDFSCommandListener
	{
	public:

		CFSCommandListener()
		{
		}
		virtual ~CFSCommandListener()
		{
			CHUDFSCommandHandler::RemoveFSCommandListener(this);
		}

		virtual void OnFSCommand(const char* command, const char* param)
		{
			if(s_parents.empty())
			{
				return;
			}

			if(stricmp(command, "subAssetLoaded"))
			{
				return;
			}

			uint32 hash = CryStringUtils::CalculateHash(param);

			TParentObjects::iterator it = s_parents.begin();
			TParentObjects::iterator end = s_parents.end();
			for(; it!=end; ++it)
			{
				SParentObject& obj = it->second;
				if(obj.m_hash == hash)
				{
					it->first->OnSubAssetLoaded();
					obj.m_isLoaded = true;
				}
			}
		}
	};

	static CFSCommandListener* s_listener = new CFSCommandListener();
}



void HUDSubAssetManager::LoadSubAsset(IHUDObject* pParent, const char* checkReturnName, IHUDAsset* pAsset, const char* flashPath, const char* filePath)
{
	IF_UNLIKELY(!pAsset)
	{
		return;
	}

	IFlashPlayer* pPlayer = pAsset->GetFlashPlayer();
	IF_UNLIKELY(!pPlayer)
	{
		return;
	}

	if(!ListenForSubAssetLoad(pParent, checkReturnName))
	{
		return;
	}

	IFlashVariableObject* pObject = NULL;

	if(flashPath && flashPath[0] && filePath && filePath[0])
	{
		if(pPlayer->GetVariable(flashPath, pObject) && pObject)
		{
			if(!s_listener)
			{
				s_listener = new CFSCommandListener();
			}
			CHUDFSCommandHandler::AddFSCommandListener(s_listener, pPlayer);

			pObject->Invoke1("loadMovie", filePath);
			SAFE_RELEASE(pObject);
		}
	}
}



bool HUDSubAssetManager::ListenForSubAssetLoad(IHUDObject* pParent, const char* checkReturnName)
{
	uint32 hash = CryStringUtils::CalculateHash(checkReturnName);

	TParentObjects::const_iterator it = s_parents.begin();
	TParentObjects::const_iterator end = s_parents.end();
	for(; it!=end; ++it)
	{
		const SParentObject& obj = it->second;
		if(obj.m_hash != hash)
		{
			continue;
		}

		if(obj.m_isLoaded)
		{
			pParent->OnSubAssetLoaded();
			return false;
		}
	}
	
	SParentObject newObj;
	newObj.m_hash = hash;
	newObj.m_isLoaded = false;


	s_parents[pParent] = newObj;
	return true;
}



bool HUDSubAssetManager::IsSubAssetLoaded(IHUDObject* pParent)
{
	if(s_parents.empty())
	{
		return true;
	}
	
	TParentObjects::iterator it = s_parents.find(pParent);
	if(it != s_parents.end())
	{
		return it->second.m_isLoaded;
	}
	return true;
}



void HUDSubAssetManager::Clear()
{
	CHUDFSCommandHandler::RemoveFSCommandListener(s_listener);
	SAFE_DELETE(s_listener);
	stl::free_container(s_parents);
}