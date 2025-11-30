/*************************************************************************
	Crytek Source File.
	Copyright (C), Crytek Studios, 2010.
	-------------------------------------------------------------------------
	$Id$
	$DateTime$
	Description: Allows game data to be patched via xml patch files downloaded
					over the internet

	-------------------------------------------------------------------------
	History:
	- 13:12:2010  : Created by Mark Tully

*************************************************************************/

#include "StdAfx.h"
#include "DataPatchDownloader.h"
#include <StringUtils.h>
#include "GameCVars.h"
#include "Network/Lobby/GameLobbyData.h"
#include "ICrysis3Lobby.h"
#include "RevertibleConfigLoader.h"

// SECRET
#if defined(XENON)
#define DECRYPTION_KEY														"\x07\xb4\xcb\x99\x13\x47\x0b\xf5\xd1\xcd\x6d\xbd\xa7\xc4\x98\xc5\x64\x9c\x60\x28\xff\x53\x2e\x05\xc8\xae\x7c\x64\x3a\x4d\x3b\x45\x2b\x59\xcb\xc5\xb8"
#define SIGNING_SALT															"\xaf\x28\x20\xff\x33\x60\xdd\xdf\x25\x5c\x7e\xbf\x9c\x3f\xd1\x82\xdb\xb2\xda\x8d\xfe\xa0\x9c\x5f\xfe\x6d\x5f\xfa\xc3\x87\xc9\x8f\xa0\xca\x1a\x18\xc0"
#elif defined(PS3)
#define DECRYPTION_KEY														"\x35\x95\x81\x25\x2c\x36\x5b\x9f\x47\xa9\x2e\x5a\x32\x7c\x68\xbd\x4d\xd3\x68\x5d\xe9\xb9\xd0\x84\x7d\x86\xf5\xfe\x67\x06\x22\x9f\x45\x73\x72\x1f\x63"
#define SIGNING_SALT															"\x57\x36\x58\x24\x12\x51\x3e\x28\x5e\x08\x31\x11\x0b\x05\x18\x5f\x23\x43\x24\x46\x18\x39\x14\x4a\x18\x35\x02\x0f\x2b\x29\x08\x62\x2e\x5f\x50\x58\x56"
#else
#define DECRYPTION_KEY														"\x23\x47\xfb\xdb\xc8\x54\xb8\x7b\x70\x8a\x6e\x35\x3c\x90\x17\x42\x1d\xf3\xac\x44\xac\xc1\x58\x95\x54\xe3\xb3\x3d\x79\x59\x9d\x1f\x7f\xfc\x54\x43\x3c"
#define SIGNING_SALT															"\xa9\x67\x9f\xb8\x23\x21\x2b\x78\x36\xd2\xb4\x34\xb4\x13\x50\x9f\x60\x45\xa7\xa2\xd9\xa7\x84\x2a\xdd\x89\x78\xb0\x1e\x86\xdf\xfd\xd9\x31\xdb\x51\x97"
#endif
// SECRET

CDataPatchDownloader::CDataPatchDownloader() :
	m_pListener(NULL),
	m_patchCRC(0),
	m_patchId(0),
	m_pFileBeingPatched(NULL),
	m_patchingEnabled(false),
	m_bNeedWeaponSystemReload(true)
{
	CDownloadableResourcePtr			res=GetDownloadableResource();

	if (res)
	{
		res->AddDataListener(this);
	}
}

CDataPatchDownloader::~CDataPatchDownloader()
{
	CDownloadableResourcePtr			res=GetDownloadableResource();

	if (res)
	{
		res->RemoveDataListener(this);
	}

	//Disable patching of the XMLs by XMLUtil
	SetPatchingEnabled(false);
}

void CDataPatchDownloader::AddListener(
	IDataPatcherListener				*pInListener)
{
	if (pInListener)
	{
		CRY_ASSERT_MESSAGE(m_pListener==NULL || (pInListener==m_pListener),"Adding multiple listeners to CDataPatcher is not currently implemented");		// not needed currently
		m_pListener=pInListener;
		CDownloadableResourcePtr	pRes=GetDownloadableResource();
		if (pRes)
		{
			if (pRes->HasBroadcastedResults())
			{
				if (pRes->GetState()==CDownloadableResource::k_dataAvailable)
				{
					pInListener->DataPatchAvailable();
				}
				else
				{
					pInListener->DataPatchNotAvailable();
				}
			}
		}
	}
}

void CDataPatchDownloader::RemoveListener(
	IDataPatcherListener				*pInListener)
{
	if (pInListener==m_pListener)
	{
		m_pListener=NULL;
	}
}

void CDataPatchDownloader::DataDownloaded(
	CDownloadableResourcePtr		inResource)
{
	Crc32Gen										*pCRC=GetISystem()->GetCrc32Gen();

	const int bufferSize = 1024*1024;
	char* pBuffer = new char[bufferSize];
	if (pBuffer)
	{
		int dataLength = bufferSize;

		inResource->GetDecryptedData(pBuffer,&dataLength,DECRYPTION_KEY,int(sizeof(DECRYPTION_KEY)-1),SIGNING_SALT,int(sizeof(SIGNING_SALT)-1));

		if (dataLength > 0)
		{
			IXmlParser		*pParser=GetISystem()->GetXmlUtils()->CreateXmlParser();

			m_patchCRC=pCRC->GetCRC32(pBuffer,dataLength,0);
			m_patchXML=pParser->ParseBuffer(pBuffer,dataLength,false);
			if (!m_patchXML)
			{
				m_patchCRC = 0;
				CryLog("Failed to parse game data patch xml");
			}
			else
			{
				m_patchXML->getAttr("patchid",m_patchId);
				int matchmakingVersion = 0;
				if (m_patchXML->getAttr("matchmakingversion",matchmakingVersion))
				{
					if (matchmakingVersion != g_pGameCVars->g_MatchmakingVersion)
					{
						// Unload the patch XML, because it doesn't match the matchmaking version
						CryLog("Game data patch matchmaking version (%d) does not match this build's matchmaking version (%d)", matchmakingVersion, g_pGameCVars->g_MatchmakingVersion);
						m_patchCRC = 0;
						m_patchId = 0;
						m_patchXML = NULL;
					}
				}
			}

			pParser->Release();
		}

		delete [] pBuffer;
	}

#if USE_BLAZE
	ICrysis3MatchMaking *pC3MatchMaking = gEnv->pLobby->GetLobbyService(eCLS_Online)->GetCrysis3Lobby()->GetCrysis3MatchMaking();
	pC3MatchMaking->SetGameProtocolVersion(GameLobbyData::GetVersion());
#endif

	// if it downloads the patch is marked as available, regardless of whether it parsed / passed checks
	// if it fails parsing or checks, it will end up with a CRC of 0 and so cause the game to follow paths
	// of not having a patch
	if (m_pListener)
	{
		m_pListener->DataPatchAvailable();
	}
}

void CDataPatchDownloader::DataFailedToDownload(
	CDownloadableResourcePtr		inResource)
{
	// nothing to do, leave CRC at default value
	CryLog("Failed to download data patch");
	if (m_pListener)
	{
		m_pListener->DataPatchNotAvailable();
	}
}

void CDataPatchDownloader::CancelDownload()
{
	CDownloadableResourcePtr pRes=GetDownloadableResource();
	if (pRes)
	{
		pRes->CancelDownload();
	}
}

CDownloadableResourcePtr CDataPatchDownloader::GetDownloadableResource()
{
	CDownloadableResourcePtr	pResult(NULL);
	CDownloadMgr							*pMgr=g_pGame->GetDownloadMgr();
	if (pMgr)
	{
		pResult=pMgr->FindResourceByName("datapatch");
	}
	return pResult;
}

void CDataPatchDownloader::SetPatchingEnabled(bool inEnable)
{
	m_patchingEnabled=(m_patchCRC!=0) && inEnable;

	if( m_patchingEnabled )
	{
		//Place a copy in CSystem to perform the XML patching. A copy is kept here for CVAR patching as that requires the Game pointer
		gEnv->pSystem->GetXmlUtils()->SetXMLPatcher(&m_patchXML);
	}
	else
	{
		//Clear the existing XML patcher
		gEnv->pSystem->GetXmlUtils()->SetXMLPatcher(NULL);
	}
}

void CDataPatchDownloader::AssertPatchDownloaded()
{
	CDownloadableResourcePtr	pRes=GetDownloadableResource();
	if (!pRes || (pRes->GetState()&(CDownloadableResource::k_dataAvailable|CDownloadableResource::k_dataPermanentFailMask))==0)
	{
		CRY_ASSERT_MESSAGE(0,"Attempted to access data patch before it has been downloaded - could lead to a race condition with some clients getting the data and others not");
	}
}

void CDataPatchDownloader::ApplyCVarPatch()
{
	// Open the file regardless of whether or not we're going to use it - makes sure the file is in the MP mode
	// switch pak
  FILE * f = gEnv->pCryPak->FOpen( "Scripts/DataPatcher/patchablecvars.txt", "rt" );
  if (!f)
	{
		// Failed to open whitelist - don't patch any cvars
    return;
	}

	if (m_patchingEnabled)
	{
		AssertPatchDownloaded();

		if (m_patchXML)
		{
			std::vector<string> cvarsWhiteList;
			cvarsWhiteList.reserve(64);

			// Parse the cvars white list - code taken from CVarListProcessor.cpp

		  const int BUFSZ = 4096;
		  char buf[BUFSZ];

		  size_t nRead;
		  string cvar;
		  bool comment = false;
		  do
		  {
				cvar.resize(0);
				buf[0]='\0';
		    nRead = gEnv->pCryPak->FRead( buf, BUFSZ, f );

		    for (size_t i=0; i<nRead; i++)
		    {
		      char c = buf[i];
		      if (comment)
		      {
		        if (c == '\r' || c == '\n')
		          comment = false;
		      }
		      else
		      {
		        if (c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || (c == '.'))
		        {
		          cvar += c;
		        }
		        else if (c == '\t' || c == '\r' || c == '\n' || c == ' ')
		        {
		          if (ICVar * pV = gEnv->pConsole->GetCVar(cvar.c_str()))
							{
								cvarsWhiteList.push_back(cvar);
							}
		          cvar.resize(0);
		        }
		        else if (c == '#')
		        {
		          comment = true;
		        }
		      }
		    }
		  }
		  while (nRead != 0);

			// Now apply the patch
			const int numAllowedCVars = cvarsWhiteList.size();

			const int numChildren = m_patchXML->getChildCount();
			for (int i = 0; i < numChildren; i ++)
			{
				XmlNodeRef xmlChild = m_patchXML->getChild(i);

				if (xmlChild->isTag("cvarpatch"))
				{
					const int numCVars = xmlChild->getChildCount();

					const char *pCVar = NULL;
					const char *pValue = NULL;

					for (int cvarIndex = 0; cvarIndex < numCVars; ++ cvarIndex)
					{
						XmlNodeRef xmlCVar = xmlChild->getChild(cvarIndex);
						
						if (xmlCVar->isTag("cvar"))
						{
							if (xmlCVar->getAttr("name", &pCVar) && xmlCVar->getAttr("value", &pValue))
							{
								bool bAllowed = false;

								for (int allowedIndex = 0; allowedIndex < numAllowedCVars; ++ allowedIndex)
								{
									string &allowedCVar = cvarsWhiteList[allowedIndex];
									if (!stricmp(allowedCVar.c_str(), pCVar))
									{
										bAllowed = true;
										break;
									}
								}

								if (bAllowed)
								{
									CryLog("ApplyCVarPatch() patching cvar '%s' to '%s'", pCVar, pValue);
									g_pGame->GetGameModeCVars().ApplyAndStoreCVar(pCVar, pValue);
								}
								else
								{
									CryLog("ApplyCVarPatch() cvar '%s' not allowed - ignoring", pCVar);
								}
							}
						}
					}

					break;
				}
			}
		}
	}

	gEnv->pCryPak->FClose( f );
}

#if DATA_PATCH_DEBUG
void CDataPatchDownloader::LoadPatchFromFile(const char *szFilename)
{
	const int bufferSize = 1024*1024;
	char* pBuffer = new char[bufferSize];
	if (pBuffer)
	{
		FILE *pFile = fopen(szFilename, "rb");
		if(pFile)
		{
			int bytesRead = fread(pBuffer, 1, bufferSize, pFile);

			Crc32Gen *pCRC=GetISystem()->GetCrc32Gen();
			IXmlParser *pParser=GetISystem()->GetXmlUtils()->CreateXmlParser();

			m_patchCRC=pCRC->GetCRC32(pBuffer,bytesRead,0);
			m_patchXML=pParser->ParseBuffer(pBuffer,bytesRead,false);

			gEnv->pSystem->GetXmlUtils()->SetXMLPatcher(&m_patchXML);

			fclose(pFile);
		}
	}
	delete [] pBuffer;
}

#undef DECRYPTION_KEY
#undef SIGNING_SALT
#endif //DATA_PATCH_DEBUG
