/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2010.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Class to cache session images.

-------------------------------------------------------------------------
History:
- 11/2010: Created by Ben Johnson

*************************************************************************/

#ifndef ___SERVER_IMAGE_CACHE_H___
#define ___SERVER_IMAGE_CACHE_H___

#pragma once

#include "DownloadMgr.h"
#include "Network/Lobby/GameLobby.h"
#include "Utility/CryHash.h"

//------------------------------------------------------------------------

#if USE_SERVER_IMAGE_CACHE

//------------------------------------------------------------------------


struct IServerImageCacheListener
{
	virtual ~IServerImageCacheListener(){}
	virtual void ServerImageDownloaded(CryHashStringId urlHash, CryFixedStringT<DETAILED_SESSION_INFO_URL_SIZE> URLString) = 0;
	virtual void ServerImageFailedToDownload(CryHashStringId urlHash) = 0;
};

class CServerImageCache : public IDataListener
{
public:
	enum eServerImageStoreState
	{
		eSISS_Unknown = 0,
		eSISS_Downloaded,
		eSISS_Requested,
		eSISS_DownloadFailed,
		eSISS_DownloadCancelled,
	};

	CServerImageCache();
	virtual ~CServerImageCache();

	void Update(float frameTime);
	const char* GetServerImageFromCache(CryHashStringId urlHash, const char* imageURL, bool bDownload, CryFixedStringT<DETAILED_SESSION_INFO_URL_SIZE> *outURLString, IServerImageCacheListener *pImageListener=NULL);
	CServerImageCache::eServerImageStoreState GetServerImageStoreState(CryHashStringId urlHash);

	void CancelDownload(CryHashStringId urlHash);
	void CancelAllDownloads();

	void RemoveServerImageCacheListener(IServerImageCacheListener *pImageListener);

protected:
	typedef CryFixedStringT<64> TImageFileName;
	typedef std::vector<IServerImageCacheListener*> TServerImageCacheListenerVec;

	struct SServerImageStore
	{
		SServerImageStore()
		{
			m_state = eSISS_Unknown;
		}

		SServerImageStore(const char* imageName)
		{
			m_imageName = imageName;
			m_state = eSISS_Unknown;
		}

		TServerImageCacheListenerVec m_listeners;
		TImageFileName m_imageName;
		eServerImageStoreState m_state;
	};

	SServerImageStore* FindServerImageStore(CryHashStringId urlHash);

	bool IsSupportedImageFormat(const char* extension) const;
	bool BreakApartURL(const char* imageURL, string* pOutServer, int* pOutPort, string* pOutPath, string* pOutFile, string* pOutExtension) const;

	void StartDownload(const char* pDescription, const char* pServer, const int port, const char* pPath, const char* pFile);

	// IDataListener
	virtual void			DataDownloaded(CDownloadableResourcePtr inResource);
	virtual void			DataFailedToDownload(CDownloadableResourcePtr inResource);
	// ~IDataListener

	void InitializeFromXML();
	void SaveToXML();

	typedef std::vector< CDownloadableResourcePtr > TDownloadedVec;
	typedef std::vector< TImageFileName > TRemoveDownloadedVec;
	typedef std::map< CryHashStringId, SServerImageStore > TServerImageStoreMap;

	TServerImageStoreMap  m_cachedServerImages;		// Map of image caches to serverIds

	TDownloadedVec        m_currentDownloads;			// Current images downloading
	TDownloadedVec        m_removeDownloads;			// Downloads to be removed next update
};

#endif //~USE_CRYLOBBY_GAMESPY

#endif //~___SERVER_IMAGE_CACHE_H___