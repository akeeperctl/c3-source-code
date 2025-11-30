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

#include "StdAfx.h"

#include "ServerImageCache.h"
#include "Utility/CryWatch.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"
#include "FrontEnd/Multiplayer/UIServerList.h"
#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"

//------------------------------------------------------------------------

#if USE_SERVER_IMAGE_CACHE


//------------------------------------------------------------------------
#if !defined(_RELEASE) && !defined(ORBIS) 
#define ENABLE_SERVER_IMAGE_CACHE_DEBUG 1
#else
#define ENABLE_SERVER_IMAGE_CACHE_DEBUG 0
#endif

#if ENABLE_SERVER_IMAGE_CACHE_DEBUG
#define	SERVER_IMAGE_CACHE_LOG(...) CryLog("[ServerImageCache] " __VA_ARGS__);
#else
#define SERVER_IMAGE_CACHE_LOG(...) {}
#endif

#define SERVER_IMAGE_CACHE_LOCATION "%USER%/DownloadCache/" 
#define SERVER_IMAGE_CACHE_XML_PATH		SERVER_IMAGE_CACHE_LOCATION"cache.xml"

/////////////////////////////////////////
CServerImageCache::CServerImageCache()
{
	InitializeFromXML();
}

//---------------------------------------
CServerImageCache::~CServerImageCache()
{
	TDownloadedVec::iterator it = m_currentDownloads.begin();	
	TDownloadedVec::const_iterator itEnd = m_currentDownloads.end();	
	for (;it!=itEnd;++it)
	{
		CDownloadableResourcePtr pPtr = *it;

		pPtr->CancelDownload();
	}
	m_currentDownloads.clear();
}

//---------------------------------------
void CServerImageCache::InitializeFromXML()
{
	SERVER_IMAGE_CACHE_LOG("Loading server image definitions from \"%s\"", SERVER_IMAGE_CACHE_XML_PATH);
	INDENT_LOG_DURING_SCOPE();

	XmlNodeRef root = gEnv->pSystem->LoadXmlFromFile(SERVER_IMAGE_CACHE_XML_PATH);
	if (root && !stricmp(root->getTag(), "downloads"))
	{
		const int count = root->getChildCount();
		for (int i = 0; i < count; ++i)
		{
			XmlNodeRef imageXml = root->getChild(i);
			if (!stricmp(imageXml->getTag(), "image"))
			{
				uint32 id = 0;
				if (imageXml->getAttr("id", id))
				{
					CryHashStringId urlHash = id;
					const char* strValue;
					if (imageXml->getAttr("img", &strValue))
					{
						SERVER_IMAGE_CACHE_LOG("Loaded Server Image Cache for %d image:%s", urlHash.id, strValue);

						if (strValue && strValue[0]!=0)
						{
							string fileName = strValue;
							const char* extension = PathUtil::GetExt(fileName.c_str());
							if (extension && extension[0]!=0)
							{
								string actualFileOnDisk;
								actualFileOnDisk.Format("%s%u.%s", SERVER_IMAGE_CACHE_LOCATION, id, extension);

								bool bFileExists = gEnv->pCryPak->IsFileExist(actualFileOnDisk.c_str(), ICryPak::eFileLocation_OnDisk);
								if (bFileExists)
								{
									SServerImageStore imageStore(strValue);
									imageStore.m_state = eSISS_Downloaded;
									m_cachedServerImages[urlHash] = imageStore;
								}
							}
						}
					}
				}
			}
		}
	}
	else
	{
		SERVER_IMAGE_CACHE_LOG("Failed to get downloads node for xml %s", SERVER_IMAGE_CACHE_XML_PATH);
	}
}

//---------------------------------------
void CServerImageCache::SaveToXML()
{
	XmlNodeRef root = GetISystem()->CreateXmlNode("downloads", true);

	TServerImageStoreMap::iterator it = m_cachedServerImages.begin();
	TServerImageStoreMap::const_iterator itEnd = m_cachedServerImages.end();
	for (;it!=itEnd;++it)
	{
		XmlNodeRef imageNode = root->createNode("image");
		root->addChild(imageNode);

		SServerImageStore currImageStore = it->second;

		if (currImageStore.m_state == eSISS_Downloaded)
		{
			imageNode->setAttr("id", it->first.id);
			imageNode->setAttr("img", currImageStore.m_imageName.c_str());

			SERVER_IMAGE_CACHE_LOG("Saved Server Image Cache for %u image:%s", it->first.id, currImageStore.m_imageName.c_str());
		}
		else
		{
			SERVER_IMAGE_CACHE_LOG("NOT Saving Server Image Cache for %u image:%s. Not in a downloaded state", it->first.id, currImageStore.m_imageName.c_str());
		}
	}

	FILE *pFile = NULL;

	pFile = gEnv->pCryPak->FOpen(SERVER_IMAGE_CACHE_XML_PATH,"wb", ICryPak::FOPEN_HINT_QUIET | ICryPak::FOPEN_ONDISK);
	if (!pFile)
	{
		return;
	}

	static const int k_chunkSize=12*1024;//32767/2
	const bool bSavedToFile = root->saveToFile(SERVER_IMAGE_CACHE_XML_PATH, k_chunkSize, pFile);
	if (pFile)
	{
		gEnv->pCryPak->FClose(pFile);
	}
	return;
}


//---------------------------------------
bool CServerImageCache::IsSupportedImageFormat(const char* extension) const
{
	if (extension && extension[0]!=0 && (!strcmp(extension,"jpg") || !strcmp(extension, "jpeg") || !strcmp(extension, "png")))
	{
		return true;
	}
	return false;
}

//---------------------------------------
bool CServerImageCache::BreakApartURL(const char* imageURL, string* pOutServer, int* pOutPort, string* pOutPath, string* pOutFile, string* pOutExtension) const
{
	if (imageURL && imageURL[0]!=0)
	{
		const char* pFilePath = imageURL;

		// Remove any leading slashes if found
		while(pFilePath[0] == '/')
		{
			++pFilePath;

			if (pFilePath[0] == 0)
			{
				return false;
			}
		}

		// Remove http:// etc. if found
		const char* pHttpPath = strstr(imageURL, "://");
		if (pHttpPath)
		{
			pFilePath = pHttpPath + 3;
		}

		// Remove server (up to first slash)
		char stringBuff[256];
		size_t sizeRead = cry_copyStringUntilFindChar(stringBuff, pFilePath, sizeof(stringBuff), '/');
		if (sizeRead>0)
		{
			string server = stringBuff;
			const char *fullPath = (pFilePath + sizeRead);
			if (fullPath && fullPath[0]!=0)
			{
				// Get path, file & extention
				string file = PathUtil::GetFile(fullPath);
				string extension = PathUtil::GetExt(file.c_str());
				PathUtil::RemoveExtension(file);

				if (!file.empty() && !extension.empty())
				{
					string path = PathUtil::GetPath(fullPath);

					*pOutServer = server.c_str();
					*pOutPort = 80;	//possible TODO: Support parsing of port e.g. :8080
					*pOutPath = path.c_str();
					*pOutFile = file.c_str();
					*pOutExtension = extension.c_str();

					SERVER_IMAGE_CACHE_LOG("Split URL into server:%s port:%d path:%s file:%s extension:%s", pOutServer->c_str(), *pOutPort, pOutPath->c_str(), pOutFile->c_str(), pOutExtension->c_str());

					return true;
				}
			}
		}
	}
		
	SERVER_IMAGE_CACHE_LOG("Failed to Split URL %s", imageURL?imageURL:"<null>");

	return false;
}

//---------------------------------------
// passing NULL imageName will not check if the image stored is up to date. bDownload will start downloading it if it needs 
const char* CServerImageCache::GetServerImageFromCache(CryHashStringId urlHash, const char* imageURL, bool bDownload, CryFixedStringT<DETAILED_SESSION_INFO_URL_SIZE> *outURLString, IServerImageCacheListener *pImageListener/*=NULL*/)
{
	SERVER_IMAGE_CACHE_LOG("GetServerImageFromCache server:%u image:%s download:%d listener:%p", urlHash.id, imageURL?imageURL:"<null>", bDownload?1:0, pImageListener);
	
	if (gEnv->IsDedicated())
	{
		return NULL;
	}

	int port = 80;
	string server;
	string path;
	string file;
	string extension;
	bool bValidURL = imageURL ? BreakApartURL(imageURL, &server, &port, &path, &file, &extension) : false;
	
	string fileAndExtension;
	fileAndExtension.Format("%s.%s", file.c_str(), extension.c_str());

	SServerImageStore* pServerImageStore = FindServerImageStore(urlHash);

	if (pServerImageStore)
	{
		if (pServerImageStore->m_state==eSISS_Downloaded && (!imageURL || pServerImageStore->m_imageName.compare(fileAndExtension.c_str())==0))
		{
			// Image found in cache, return
			const char *currExtension = PathUtil::GetExt(pServerImageStore->m_imageName.c_str());
			string serverImagename;
			serverImagename.Format("%s%u.%s", SERVER_IMAGE_CACHE_LOCATION, urlHash.id, currExtension);

			bool bFileExists = gEnv->pCryPak->IsFileExist(serverImagename.c_str(), ICryPak::eFileLocation_OnDisk);
			if (bFileExists && outURLString)
			{
				*outURLString = serverImagename.c_str();
				return (*outURLString).c_str();
			}
		}
		else if (bValidURL && bDownload)
		{
			if (pServerImageStore->m_state==eSISS_Requested)
			{
				SERVER_IMAGE_CACHE_LOG("Server Image %u : %s download already requested.", urlHash.id, pServerImageStore->m_imageName.c_str());

				if (pImageListener)
				{
					stl::push_back_unique(pServerImageStore->m_listeners, pImageListener);
				}
			}
			else
			{
				if (IsSupportedImageFormat(extension))
				{
					// Image needs redownloading
					SERVER_IMAGE_CACHE_LOG("Server Image %u : %s needs downloading, image %s.", urlHash.id, pServerImageStore->m_imageName.c_str(), fileAndExtension.c_str());

					const char *currExtension = PathUtil::GetExt(pServerImageStore->m_imageName.c_str());
					string imagePath;
					imagePath.Format("%s%u.%s", SERVER_IMAGE_CACHE_LOCATION, urlHash.id, currExtension);
					gEnv->pCryPak->RemoveFile(imagePath.c_str());

					pServerImageStore->m_state = eSISS_Requested;
					pServerImageStore->m_imageName = "";

					string serverIdAsString;
					serverIdAsString.Format("%u", urlHash.id);

					if (pImageListener)
					{
						stl::push_back_unique(pServerImageStore->m_listeners, pImageListener);
					}

					StartDownload(serverIdAsString.c_str(), server.c_str(), port, path.c_str(), fileAndExtension.c_str());
				}
				else
				{
					SERVER_IMAGE_CACHE_LOG("File %s has unsupported extension.", fileAndExtension.c_str());
				}
			}
		}
	}
	else if (bValidURL && bDownload)
	{
		if (IsSupportedImageFormat(extension))
		{
			// Create an new image cache entry
			SERVER_IMAGE_CACHE_LOG("Server Image %u : %s added to the cached.", urlHash.id, file.c_str());

			SServerImageStore imageStore(fileAndExtension.c_str());
			imageStore.m_state = eSISS_Requested;

			string serverIdAsString;
			serverIdAsString.Format("%u", urlHash.id);

			if (pImageListener)
			{
				stl::push_back_unique(imageStore.m_listeners, pImageListener);
			}
			
			m_cachedServerImages[urlHash] = imageStore;

			StartDownload(serverIdAsString.c_str(), server.c_str(), port, path.c_str(), fileAndExtension.c_str());
		}
		else
		{
			SERVER_IMAGE_CACHE_LOG("File %s has unsupported extension.", fileAndExtension.c_str());
		}
	}

	return NULL;
}

//---------------------------------------
CServerImageCache::eServerImageStoreState CServerImageCache::GetServerImageStoreState(CryHashStringId urlHash)
{
	SServerImageStore* pServerImageStore = FindServerImageStore(urlHash);
	if (pServerImageStore)
	{
		return pServerImageStore->m_state;
	}

	return eSISS_Unknown;
}

//---------------------------------------
void CServerImageCache::StartDownload(const char* pDescription, const char* pServer, const int port, const char* pPath, const char* pFile)
{
	SERVER_IMAGE_CACHE_LOG("StartDownload %s server:%s port:%d path:%s file:%s", pDescription, pServer, port, pPath, pFile);

	CDownloadableResourcePtr res = new CDownloadableResource();
	res->SetDownloadInfo(pFile, pPath , pServer, port, 256000, pDescription);
	res->AddDataListener(this);
	m_currentDownloads.push_back(res);
}

//---------------------------------------
void CServerImageCache::CancelDownload(CryHashStringId urlHash)
{
	TDownloadedVec::iterator it = m_currentDownloads.begin();	
	TDownloadedVec::const_iterator itEnd = m_currentDownloads.end();	
	for (;it!=itEnd;++it)
	{
		CDownloadableResourcePtr pPtr = *it;

		CryHashStringId currentUrlHash = atoi(pPtr->GetDescription());
		if (currentUrlHash == urlHash)
		{
			SServerImageStore* pServerImageStore = FindServerImageStore(urlHash);
			if (pServerImageStore)
			{
				pServerImageStore->m_state = eSISS_DownloadCancelled;
				pServerImageStore->m_listeners.clear();
			}

			pPtr->CancelDownload();	// Cancel download will call broadcast fail & remove next update

			break;
		}
	}
}

//---------------------------------------
void CServerImageCache::CancelAllDownloads()
{
	TDownloadedVec::iterator it = m_currentDownloads.begin();	
	TDownloadedVec::const_iterator itEnd = m_currentDownloads.end();	
	for (;it!=itEnd;++it)
	{
		CDownloadableResourcePtr pPtr = *it;

		CryHashStringId urlHash = atoi(pPtr->GetDescription());
		SServerImageStore* pServerImageStore = FindServerImageStore(urlHash);
		if (pServerImageStore)
		{
			pServerImageStore->m_state = eSISS_DownloadCancelled;
			pServerImageStore->m_listeners.clear();
		}

		pPtr->CancelDownload();
	}
	
	SaveToXML();

	m_currentDownloads.clear();
}

//---------------------------------------
void CServerImageCache::Update(float frameTime)
{
#if ENABLE_SERVER_IMAGE_CACHE_DEBUG
	if(g_pGame->GetHUD()->GetCVars()->menu_debugWatches)
	{
		CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
		if (pFlashMenu && (pFlashMenu->GetCurrentMenuScreen()==eFFES_lobby_browser||pFlashMenu->GetCurrentMenuScreen()==eFFES_game_lobby))
		{
			TServerImageStoreMap::iterator itImages = m_cachedServerImages.begin();	
			TServerImageStoreMap::const_iterator itImagesEnd = m_cachedServerImages.end();	
			for (;itImages!=itImagesEnd;++itImages)
			{
				SServerImageStore& serverImageStore = itImages->second;
				CryWatch("%u - image:%s state:%d listeners:%u", itImages->first.id, serverImageStore.m_imageName.c_str(), serverImageStore.m_state, serverImageStore.m_listeners.size());
			}
		}
	}
#endif

	TDownloadedVec::iterator it = m_currentDownloads.begin();		
	while(it != m_currentDownloads.end())
	{
		CDownloadableResourcePtr pPtr = *it;
		pPtr->DispatchCallbacks();

#if (ENABLE_SERVER_IMAGE_CACHE_DEBUG && DOWNLOAD_MGR_DBG)
		if(g_pGame->GetHUD()->GetCVars()->menu_debugWatches)
		{
			pPtr->DebugWatchContents();
		}
#endif

		if (pPtr->HasBroadcastedResults())
		{
			it = m_currentDownloads.erase(it);
		}
		else
		{
			++it;
		}
	}
}

//---------------------------------------
CServerImageCache::SServerImageStore* CServerImageCache::FindServerImageStore(CryHashStringId urlHash)
{
	CServerImageCache::TServerImageStoreMap::iterator iter = m_cachedServerImages.begin();
	CServerImageCache::TServerImageStoreMap::const_iterator iterEnd = m_cachedServerImages.end();
	for (;iter!=iterEnd;++iter)
	{
		if (iter->first==urlHash)
		{
			return &(iter->second);
		}
	}

	return NULL;
}

//---------------------------------------
void CServerImageCache::RemoveServerImageCacheListener(IServerImageCacheListener *pImageListener)
{
	CServerImageCache::TServerImageStoreMap::iterator imageIter = m_cachedServerImages.begin();
	CServerImageCache::TServerImageStoreMap::const_iterator imageIterEnd = m_cachedServerImages.end();
	for (; imageIter!=imageIterEnd; ++imageIter)
	{
		TServerImageCacheListenerVec::iterator listenerIt = imageIter->second.m_listeners.begin();
		TServerImageCacheListenerVec::const_iterator listenerItEnd = imageIter->second.m_listeners.end();
		for (; listenerIt!=listenerItEnd; ++listenerIt)
		{
			IServerImageCacheListener *pCurrImageListener = (*listenerIt);
			if (pCurrImageListener == pImageListener)
			{
				imageIter->second.m_listeners.erase(listenerIt);
				break;
			}
		}
	}
}

//---------------------------------------
// IDataListener
void CServerImageCache::DataDownloaded(CDownloadableResourcePtr inResource)
{
	char*  raw;
	int  rawLen;
	CDownloadableResource::TState  dlState = inResource->GetRawData(&raw, &rawLen);

	// there's no atoui so get it as an unsigned long and cast it.
	unsigned long int urlHashULong = strtoul(inResource->GetDescription(), NULL, 10);
	uint32 hash = (uint32)urlHashULong;

	CryHashStringId urlHash = hash;
	SERVER_IMAGE_CACHE_LOG("DataDownloaded %s %u", inResource->GetDescription(), urlHash.id);

	SServerImageStore* pServerImageStore = FindServerImageStore(urlHash);
	if (pServerImageStore)
	{
		const char *extension = PathUtil::GetExt(inResource->GetURL());
		if ((dlState & CDownloadableResource::k_dataAvailable) && IsSupportedImageFormat(extension))
		{
			pServerImageStore->m_state = eSISS_Downloaded;
			pServerImageStore->m_imageName = inResource->GetURL();

			string imagePath;
			imagePath.Format("%s%u.%s", SERVER_IMAGE_CACHE_LOCATION, urlHash.id, extension);
			FILE * imageFile = gEnv->pCryPak->FOpen(imagePath.c_str(),"wb", ICryPak::FOPEN_HINT_QUIET | ICryPak::FOPEN_ONDISK);
			gEnv->pCryPak->FWrite(raw, rawLen, imageFile);
			gEnv->pCryPak->FClose(imageFile);

			SaveToXML();

			TServerImageCacheListenerVec::iterator listenerIt = pServerImageStore->m_listeners.begin();
			TServerImageCacheListenerVec::const_iterator listenerItEnd = pServerImageStore->m_listeners.end();
			for (; listenerIt!=listenerItEnd; ++listenerIt)
			{
				(*listenerIt)->ServerImageDownloaded(urlHash, imagePath.c_str());
			}
		}
		else
		{
			pServerImageStore->m_state = eSISS_DownloadFailed;

			TServerImageCacheListenerVec::iterator listenerIt = pServerImageStore->m_listeners.begin();
			TServerImageCacheListenerVec::const_iterator listenerItEnd = pServerImageStore->m_listeners.end();
			for (; listenerIt!=listenerItEnd; ++listenerIt)
			{
				(*listenerIt)->ServerImageFailedToDownload(urlHash);
			}
		}
		pServerImageStore->m_listeners.clear();
	}

	inResource->RemoveDataListener(this);
}

//---------------------------------------
// IDataListener
void CServerImageCache::DataFailedToDownload(CDownloadableResourcePtr inResource)
{
	unsigned long int urlHashULong = strtoul(inResource->GetDescription(), NULL, 10);
	uint32 hash = (uint32)urlHashULong;

	CryHashStringId urlHash = hash;
	SERVER_IMAGE_CACHE_LOG("DataFailedToDownload %s %u", inResource->GetDescription(), urlHash.id);

	SServerImageStore* pServerImageStore = FindServerImageStore(urlHash);
	if (pServerImageStore)
	{
		pServerImageStore->m_state = eSISS_DownloadFailed;

		SERVER_IMAGE_CACHE_LOG("    %s numListener:%d", pServerImageStore->m_imageName.c_str(), (int)pServerImageStore->m_listeners.size());

		TServerImageCacheListenerVec::iterator listenerIt = pServerImageStore->m_listeners.begin();
		TServerImageCacheListenerVec::const_iterator listenerItEnd = pServerImageStore->m_listeners.end();
		for (; listenerIt!=listenerItEnd; ++listenerIt)
		{
			(*listenerIt)->ServerImageFailedToDownload(urlHash);
		}
		pServerImageStore->m_listeners.clear();
	}

	inResource->RemoveDataListener(this);
}

#endif //~USE_CRYLOBBY_GAMESPY

