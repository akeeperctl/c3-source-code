/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2010.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Responsible for loading downloadable content into the game
and informing the game of what content is loaded.

-------------------------------------------------------------------------
History:
- 18:05:2010  : Created by Martin Sherburn
- 21:08:2012  : Maintained by Andrew Blackwell

*************************************************************************/

#include "StdAfx.h"
#include "FrontEnd/MenuData.h"
#include "FrontEnd/WarningsManager.h"
#include "GameCVars.h"
#include "Network/Lobby/GameLobby.h"
#include "Network/Squad/SquadManager.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"

#include "PlayerProgression.h"

#include <ILevelSystem.h>
#include <TypeInfo_impl.h>
#include <GameXmlParamReader.h>

#include "FrontEnd/MenuDataMPLoaderTasks.h"
#include "DLCManager.h"

#include "Network/LoginManager/LoginManager.h"

static AUTOENUM_BUILDNAMEARRAY(s_standardLevelNames, NOTDLCLevelList);
static AUTOENUM_BUILDNAMEARRAY(s_standardGameModes, NOTDLCGameModeList);

#define MAX_VERSION_STRING 64

#define PRESALE_ID_OFFSET 8
#define CLIENT_SET_ENTITLEMENT_OFFSET 5

//Presale and digi pack flags (reference shipped xmls for contents)
#define PRESALE_DLC_FLAGS 0xFF00 // second 8 bits

//DLC 1 and 2 (and 3 and 4 for future). Not Presales/ Unlock keys
#define STANDARD_DLC_FLAGS 0xFF	// lowest 8 bits

#define DLC_WARN_LOWEST_PRIO 10


const int k_optin_ent_index = 5;
const int k_demo_ent_index = 6;
const int k_alpha_ent_index = 7;

int nInitedPresales = 8;
const char* k_entitlementTags[] =
{
	"C3:Preorder_Stalker",
	"C3:Preorder_Overkill",
	"C3:Preorder_Predator",
	"C3:Hunter",
	"C3_EGC_Unlocks",
	"C3:OPTIN:REWARD",
	"C3:DEMO:DOGTAG",
	"C3:ALPHA:DOGTAG",
};

//not sure whether our actual dlc will end up being id 0 or 1 yet
const char* k_dlcEntitlementTags[] =
{
	"C3:DLC1",
	"C3:DLC1"
};

CDLCManager::CDLCManager()
: m_dlcLoaded(false)
, m_loadedDLCs(0)
, m_requiredDLCs(0)
, m_allowedDLCs(0)
, m_allowedDLCUpToDate(false)
, m_allowedDLCCheckFailed(false)
, m_onlineAttributesRead(false)
, m_entitlementTask( CryLobbyInvalidTaskID )
#if USE_BLAZE_ENTITLEMENTS
, m_entitledDLCs(0)
, m_entitlementCheck( eECS_None )
, m_queueEventEntitlement( false )
#if ENTITLEMENTS_AUTHORATIVE
, m_pPurchaseHistoryLoadTask( NULL )
#endif
#endif
{
	gEnv->pSystem->GetPlatformOS()->AddListener(this, "CDLCManager");

	m_dlcWarning.clear();
	m_warningPriority = DLC_WARN_LOWEST_PRIO;

	m_bContentRemoved = false;
	m_bContentAvailable = true;

#if (defined(WIN32) || defined(WIN64)) && USE_BLAZE
	gEnv->pCryPak->SetAlias( "$DLC$", "dlc", true );
#endif

#if defined(DLC_LOAD_ON_CONSTRUCTION)
	//Need to request DLC load straight away on PS3
	LoadDownloadableContent( 0 );
#endif
}

CDLCManager::~CDLCManager()
{
	gEnv->pSystem->GetPlatformOS()->RemoveListener(this);
}

void CDLCManager::LoadDownloadableContent( uint32 userIdOveride /*= INVALID_CONTROLLER_INDEX*/ )
{
	if( m_dlcLoaded || !m_bContentAvailable )
	{
		return;
	}

	const ICmdLineArg *pNoDLCArg = gEnv->pSystem->GetICmdLine()->FindArg(eCLAT_Pre, "nodlc");
	if (pNoDLCArg != NULL)
	{
		return;
	}

// SECRET
#if defined(XENON)
	uint8 keyData[16] = {0};
#elif defined(PS3)
	// License Key = 0x51651854987984516746047406540409;
	uint8 keyData[16] = { 0x51, 0x65, 0x18, 0x54, 0x98, 0x79, 0x84, 0x51,
		0x67, 0x46, 0x04, 0x74, 0x06, 0x54, 0x04, 0x09 };
#else
	uint8 keyData[16] = { 0xd7, 0xe3, 0xa5, 0xfc, 0xdb, 0x33, 0xc8, 0xfa,
		0xe3, 0x6e, 0x63, 0x65, 0x86, 0x32, 0x8a, 0x2c };
#endif
// SECRET

	uint32 userIndex;
	
	if( userIdOveride != INVALID_CONTROLLER_INDEX )
	{
		userIndex = userIdOveride;
	}
	else
	{
		IPlayerProfileManager *pPlayerProfileManager = gEnv->pGame->GetIGameFramework()->GetIPlayerProfileManager();
		userIndex = pPlayerProfileManager ? pPlayerProfileManager->GetExclusiveControllerDeviceIndex() : INVALID_CONTROLLER_INDEX;
	}

	if( userIndex != INVALID_CONTROLLER_INDEX )
	{
		gEnv->pSystem->GetPlatformOS()->MountDLCContent(this, userIndex, keyData);
		m_dlcLoaded = true;
	}

#if USE_BLAZE_ENTITLEMENTS
	 m_entitlementCheck = eECS_Check1;
#endif
}

void CDLCManager::DisableDownloadableContent()
{
	m_dlcLoaded = false;
	m_allowedDLCs = 0;
	m_allowedDLCUpToDate = false;
	m_allowedDLCCheckFailed = false;
	m_onlineAttributesRead = false;

	m_dlcWarning.clear();
	m_warningPriority = DLC_WARN_LOWEST_PRIO;
}

void CDLCManager::OnPlatformEvent(const IPlatformOS::SPlatformEvent& event)
{
	switch(event.m_eEventType)
	{
		case IPlatformOS::SPlatformEvent::eET_ContentInstalled:
		{
#if defined(XENON)
			//NB: specifically allowing this warning to still appear in single player
			CRY_ASSERT(gEnv->pSystem->GetPlatformOS()->CanRestartTitle());
			g_pGame->GetWarnings()->AddWarning("DLCCrysisRestart", this);
#endif
			break;
		}

		case IPlatformOS::SPlatformEvent::eET_ContentRemoved:
		{
			OnDLCRemoved(event.m_uParams.m_contentRemoved.m_root);
			m_bContentAvailable = false;

			CErrorHandling *pErrorHandling = CErrorHandling::GetInstance();
			if (pErrorHandling)
			{
				pErrorHandling->OnFatalError(CErrorHandling::eFE_ContentRemoved);
			}

			break;
		}
	}
}

void CDLCManager::OnDLCMounted(const XmlNodeRef &rootNode, const char* sDLCRootFolder)
{
	CryLog( "OnDLCMounted: '%s'", sDLCRootFolder);
	XmlString minVersion;
	XmlString sName;
	int dlcId;
	if (rootNode->getAttr("minversion", minVersion) &&
			rootNode->getAttr("name", sName) &&
			rootNode->getAttr("id", dlcId))
	{
		CryLog( "DLC Name = %s, ID = %d", sName.c_str(), dlcId );

		if (dlcId	>= 0 && dlcId < MAX_DLC_COUNT)
		{
#if (! ENTITLEMENTS_AUTHORATIVE) || defined (DEDICATED_SERVER)
			//whenever we load a dlc, it is automatically allowed
			m_allowedDLCs |= BIT(dlcId);
#endif
			if (!IsDLCReallyLoaded(dlcId))
			{
				SFileVersion currentVersion = gEnv->pSystem->GetProductVersion();
				SFileVersion minimumVersion = SFileVersion(minVersion.c_str());
				if (currentVersion < minimumVersion)
				{
					char currentVersionString[MAX_VERSION_STRING];
					currentVersion.ToString(currentVersionString);
					CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "Unable to load DLC \"%s\" because it requires version %s and current version is %s", sName.c_str(), minVersion.c_str(), currentVersionString);
					RequestDLCWarning("DLCVersionMismatch",2, true);
				}
				else
				{
					XmlNodeRef crcNode = rootNode->findChild("crcs");

					PopulateDLCContents(rootNode, dlcId, sName.c_str() );

					//insist that CRCs are present and level folders match listed contents
					if ( !crcNode || !VerifyCRCs(crcNode, sDLCRootFolder) || !CheckLevels( dlcId, sDLCRootFolder ) )
					{
						ClearDLCContents( dlcId );
						RequestDLCWarning("DLCFileCorrupt",4, true);
						CryLog("DLC \"%s\" not loaded successfully", sName.c_str());
					}
					else
					{
						CryLog("DLC \"%s\" loaded successfully", sName.c_str());
						m_loadedDLCs |= BIT(dlcId);

						m_dlcContents[ dlcId ].root.Format( "%s", sDLCRootFolder );
				
						XmlNodeRef unlocksXml = rootNode->findChild("Unlocks");
						if(unlocksXml)
						{
							DoDLCUnlocks( unlocksXml, dlcId);
						}						

						CryFixedStringT<ICryPak::g_nMaxPath> path;

						//Level Extras pak contains things which need to be accessed relative to the Level Path
						//eg. Level meta data, icons and mini maps
						//also contains Level Names and Rich Presence mappings
						path.Format("%s/dlcLevelExtras.pak", sDLCRootFolder);
						CryLog( "DLC: Opening %s as %s", path.c_str(), sDLCRootFolder );
						bool success = gEnv->pCryPak->OpenPack( sDLCRootFolder, path );

						//Data pak contains things which need to be accessed relative to the Game Root
						//eg. Objects and Textures for new entities
						path.Format("%s/dlcData.pak", sDLCRootFolder);
						string gamePath = PathUtil::GetGameFolder();
						CryLog( "DLC: Opening %s as %s", path.c_str(), gamePath.c_str() );
						success &= gEnv->pCryPak->OpenPack( gamePath.c_str(), path );

						if (success == false)
						{
							CRY_ASSERT_MESSAGE(success, "Failed to open DLC packs");
							CryLog("Failed to open DLC packs '%s'",path.c_str());
						}
						else
						{
							//Only DLCs with data paks can have strings or levels

							path.Format("%s/", sDLCRootFolder);
							CryLog( "DLCManager: Adding %s to Mod paths", path.c_str() );
							gEnv->pCryPak->AddMod(path.c_str());

							//load string mappings for level names in this DLC
							path.Format( "%s/scripts/dlc%dnames.xml", sDLCRootFolder, dlcId );
							g_pGame->LoadMappedLevelNames( path.c_str() );

							//and load the actual localized strings
							ILocalizationManager *pLocMan = GetISystem()->GetLocalizationManager();
							path.Format( "%s/scripts/dlc%d%s.xml", sDLCRootFolder, dlcId, pLocMan->GetLanguage() );
							pLocMan->LoadExcelXmlSpreadsheet( path );

							//see if the pack has a description
							CryFixedStringT<32> descriptionKey;
							descriptionKey.Format( "dlc%d_pack_description", dlcId );
							SLocalizedInfoGame		tempInfo;
							if( pLocMan->GetLocalizedInfoByKey( descriptionKey.c_str(), tempInfo ) )
							{
								m_dlcContents[ dlcId ].descriptionStr.Format( "@%s", descriptionKey.c_str() );
							}

							//and load the Rich Presence mappings
							path.Format( "%s/scripts/dlc%dpresence.xml", sDLCRootFolder, dlcId );
							g_pGame->AddRichPresence( path.c_str() );

							//and get the Score Rewards Path
							m_dlcContents[ dlcId ].scoreRewardsPath.Format( "%s/scripts/dlc%drewards.xml", sDLCRootFolder, dlcId );

							//and the Playlists Path
							m_dlcContents[ dlcId ].playlistsPath.Format( "%s/scripts/dlc%dplaylists", sDLCRootFolder, dlcId );

							ILevelSystem *pLevelSystem = g_pGame->GetIGameFramework()->GetILevelSystem();
							path.Format("%s/levels", sDLCRootFolder);
							CryLog("DLC Levelsystem rescan '%s'", path.c_str());
							const uint32 dlcTag = 'DLC0';
							pLevelSystem->Rescan(path.c_str(), dlcTag);
						}
					}
				}
			}
			else
			{
				CryLog("DLC %d already loaded, OK if from re-sign in", dlcId );
			}
		}
		else
		{
			CRY_ASSERT_MESSAGE(false, "DLC id is not within range");
		}
	}
	else
	{
		RequestDLCWarning("DLCXmlError",4, true);
	}
}



void CDLCManager::OnDLCMountFailed(IPlatformOS::EDLCMountFail reason)
{
	CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "Unable to load DLC, error code: %d", reason);
	const char* sWarning = NULL;
	switch (reason)
	{
	case IPlatformOS::eDMF_FileCorrupt:
		sWarning = "DLCFileCorrupt";
		break;
	case IPlatformOS::eDMF_DiskCorrupt:
		sWarning = "DLCDiskCorrupt";
		break;
	case IPlatformOS::eDMF_XmlError:
		sWarning = "DLCXmlError";
		break;
	}
	if (sWarning)
	{
		RequestDLCWarning(sWarning, 4, true);
	}
	else
	{
		CRY_ASSERT_MESSAGE(false, "Unrecognised DLC error");
	}
}

void CDLCManager::OnDLCMountFinished(int nPacksFound)
{
	CryLog( "OnDLCMountFinished nPacksFound:%d", nPacksFound);

	CryLog( "DLC: Loaded DLCs flags are 0x%x", GetLoadedDLCs() );

	if( nPacksFound > 0 )
	{
		//we should rescan for any levels added by the DLCs
		ILevelSystem *pLevelSystem = g_pGame->GetIGameFramework()->GetILevelSystem();
		pLevelSystem->Rescan("levels", ILevelSystem::TAG_MAIN);
	}

#if USE_BLAZE_ENTITLEMENTS
	//all platforms need some DLC-like content without local unlock files Pre-sale keys,
	//so we just pretend they relevant files are loaded
	SetPresaleData();
#endif

#if ! ENTITLEMENTS_AUTHORATIVE
	//on consoles, after DLC is loaded, we know about what DLC is allowed
	m_allowedDLCUpToDate = true;
#endif

}

void CDLCManager::OnDLCRemoved(const char* sDLCRootFolder)
{
	//clear all the data
	for( int iDLC = 0; iDLC < MAX_DLC_COUNT; iDLC++ )
	{
		if( IsDLCLoaded( iDLC ) )
		{
			if( strcmpi( m_dlcContents[iDLC].root.c_str(), sDLCRootFolder ) == 0 )
			{
				m_loadedDLCs &= ~BIT(iDLC);
				m_allowedDLCs &= ~BIT(iDLC);

				//close the paks
				CryFixedStringT<ICryPak::g_nMaxPath> path;

				path.Format("%s/dlcLevelExtras.pak", sDLCRootFolder);
				CryLog( "DLC: Closing %s", path.c_str() );
				gEnv->pCryPak->ClosePack( path.c_str() );

				path.Format("%s/dlcData.pak", sDLCRootFolder);
				CryLog( "DLC: Closing %s", path.c_str() );
				gEnv->pCryPak->ClosePack( path.c_str() );
			}

		}
	}
}

bool CDLCManager::VerifyCRCs(const XmlNodeRef &crcNode, const char* sDLCRootFolder)
{
	bool success = true;
	CryFixedStringT<ICryPak::g_nMaxPath> path;
	int numFiles = crcNode->getChildCount();
	XmlString fileName;
	uint32 storedCrc;
	for (int i=0; i<numFiles; ++i)
	{
		XmlNodeRef fileNode = crcNode->getChild(i);
		if (fileNode->getAttr("name", fileName) &&
			fileNode->getAttr("crc", storedCrc))
		{
			bool useCryFile = false;
#if defined(XENON)
			path.Format("%s/%s", sDLCRootFolder, fileName.c_str());
	
			uint32 computedCrc = gEnv->pCryPak->ComputeCRC(path.c_str(), ICryPak::FOPEN_ONDISK);
			if (computedCrc != storedCrc)
			{
				CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CRC on file %s (%u) does not match stored value (%u)", path.c_str(), computedCrc, storedCrc);
				success = false;
			}
			useCryFile = true;
#else //defined(XENON)

#if defined(PS3) || defined(ORBIS)
			path.Format("%s", fileName.c_str());
			useCryFile = false;
#elif defined(WIN32) || defined(WIN64)
			path.Format("%s/%s", sDLCRootFolder, fileName.c_str());
			useCryFile = true;
#else
			CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "No Platform defined in DLCManager" );
#endif
			CryLog( "CRC: Checking CRC of %s", path.c_str() );

			success = gEnv->pCryPak->OpenPack( path.c_str() );

			if( !success )
			{
					CryLog( "CRC: Failed to open pack" );
			}

			uint32 computedCrc = gEnv->pCryPak->ComputeCachedPakCDR_CRC( path.c_str(), useCryFile );
			if (computedCrc != storedCrc)
			{
				CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CRC on file %s (%u) does not match stored value (%u)", path.c_str(), computedCrc, storedCrc);
				success = false;
			}
			gEnv->pCryPak->ClosePack( path.c_str() );

#endif //defined(XENON)
		}
	}
	return success;
}

void CDLCManager::PatchMenu(CMenuData& menu)
{
	// This function is used to add additional elements to the menus that should be only available in the DLC
	// e.g. used to add additional levels and game modes
	for (int i=0; i<MAX_DLC_COUNT; ++i)
	{
		if (IsDLCLoaded(i))
		{
			// e.g. Replace file.xml with file_dlc0.xml
			CryFixedStringT<32> newExtension;
			newExtension.Format("_dlc%d.xml", i);
			stack_string path = menu.GetPath();
			PathUtil::RemoveExtension(path);
			path.append(newExtension);
			XmlNodeRef xml = GetISystem()->LoadXmlFromFile(path);
			if(xml)
			{
				CGameXmlParamReader xmlReader(xml);

				const int childXmlNodeCount = xmlReader.GetUnfilteredChildCount();
				for(int childIndex = 0; childIndex < childXmlNodeCount; ++childIndex)
				{
					const XmlNodeRef childNode = xmlReader.GetFilteredChildAt(childIndex);
					if ((childNode != NULL) && !stricmp(childNode->getTag(), "Screen"))
					{
						const char* name = childNode->getAttr("name");
						int screenIndex = menu.GetScreen(name);
						if (screenIndex >= 0)
						{
							CMenuScreen *pScreen = menu.GetScreen(screenIndex);
							pScreen->Initialize(childNode);
						}
					}
				}
			}
		}
	}
}

void CDLCManager::PopulateDLCContents(const XmlNodeRef &rootNode, int dlcId, const char* name )
{
	mbstowcs( m_dlcContents[dlcId].name, name, MAX_DLC_NAME );

	XmlNodeRef levelsNode = rootNode->findChild("levels");
	if (levelsNode)
	{
		XmlString levelName;
		int numLevels = levelsNode->getChildCount();

		CryLog( "Found %d levels in the DLC", numLevels );
		
		m_dlcContents[dlcId].levels.reserve(numLevels);
		for (int i=0; i<numLevels; ++i)
		{
			XmlNodeRef levelNode = levelsNode->getChild(i);
			if (levelNode->getAttr("name", levelName))
			{
				CryLog( "Found level %s and added to the DLC manager", levelName.c_str() );
				m_dlcContents[dlcId].levels.push_back(levelName);
			}
		}
	}

	XmlNodeRef bonusNode = rootNode->findChild("bonus");
	if( bonusNode )
	{
		CryLog( "DLC pak includes a pre-sale bonus" );
		uint32 bonusID = 0;
		bonusNode->getAttr("id", bonusID );
		m_dlcContents[dlcId].bonusID = bonusID;
	}

	XmlNodeRef uniqueIdNode = rootNode->findChild("uniqueId");
	if( uniqueIdNode )
	{
		uint32 uniqueID = 0;
		uniqueIdNode->getAttr("id", uniqueID );
		m_dlcContents[dlcId].uniqueID = uniqueID;
	}

	XmlNodeRef uniqueTagNode = rootNode->findChild("uniqueTag");
	if( uniqueTagNode )
	{
		const char* str =	uniqueTagNode->getAttr( "tag" );
		m_dlcContents[dlcId].uniqueTag.Format( str );
	}
}

void CDLCManager::ClearDLCContents( int dlcId )
{
	wcscpy( m_dlcContents[dlcId].name, L"" );
	m_dlcContents[dlcId].levels.clear();
	m_dlcContents[dlcId].bonusID = 0;
}

uint32 CDLCManager::GetRequiredDLCs()
{
	stack_string sCurrentLevelName;
	CGameLobby* pGameLobby = g_pGame->GetGameLobby();
	if (pGameLobby)
	{
		// This is the map currently selected in the game lobby
		sCurrentLevelName = pGameLobby->GetCurrentLevelName();
	}
	else
	{
		// This is the fallback if the lobby can't be found
		sCurrentLevelName = gEnv->pConsole->GetCVar("sv_map")->GetString();
	}
	if (strcmp(sCurrentLevelName.c_str(), m_prevLevelName.c_str()) != 0)
	{
		m_prevLevelName = sCurrentLevelName.c_str();
		m_requiredDLCs = GetRequiredDLCsForLevel(sCurrentLevelName.c_str());
	}
	return m_requiredDLCs;
}

uint32 CDLCManager::GetRequiredDLCsForLevel(const char* pLevelName)
{
	if (pLevelName[0] == 0)
	{
		// Server hasn't set a level yet, no dlc required as yet
		return 0;
	}

	int req = 0;

	// Strip off the first part from the level name (e.g. "Wars/")
	const char* pTrimmedLevelName = strrchr(pLevelName, '/');
	if (pTrimmedLevelName)
	{
		pTrimmedLevelName++;
	}
	else
	{
		pTrimmedLevelName = pLevelName;
	}

	for (int i=0; i<MAX_DLC_COUNT; ++i)
	{
		for (size_t j=0; j<m_dlcContents[i].levels.size(); ++j)
		{
			if (stricmp(m_dlcContents[i].levels[j].c_str(), pTrimmedLevelName) == 0)
			{
				req |= BIT(i);
			}
		}
	}

	//TODO: Add explioit prevention DLC level list here if needed


	if (req == 0 && !LevelExists(pLevelName))
	{
		// this means we know the level's DLC but we can't work out *which* DLC it needs
		// (probably due to this being called on a client without the requisite DLC) - so for sanity lets say it needs all of them!
		req = 0xFFffFFff;
	}

	return req;
}

bool CDLCManager::LevelExists(const char* pLevelName)
{
	ILevelSystem *pLevelSystem = g_pGame->GetIGameFramework()->GetILevelSystem();
	return pLevelSystem && pLevelSystem->GetLevelInfo(pLevelName);
}

bool CDLCManager::IsLevelStandard(const char * levelname)
{
	// This function is currently only used for achievements and shouldn't be used as a robust way
	// to check if a level is DLC or not
	for ( int level = 0; level < eNOTDLC_NUM_LEVELS; level++ )
	{
		if ( stricmp(&s_standardLevelNames[level][8],levelname) == 0 )
		{
			return true;
		}
	}
	return false;
}

bool CDLCManager::IsGameModeStandard(const char * gamemode)
{
	// This function is currently only used for achievements and shouldn't be used as a robust way
	// to check if a game mode is DLC or not
	for ( int gmidx = 0; gmidx < eNOTDLC_NUM_GAMEMODES; gmidx++ )
	{
		if ( stricmp(&s_standardGameModes[gmidx][8],gamemode) == 0 )
		{
			return true;
		}
	}
	return false;
}

uint32 CDLCManager::GetSquadCommonDLCs()
{
	/* Squad User data is not yet functional on Blaze
	CSquadManager* pSquadManager = g_pGame->GetSquadManager();
	if (pSquadManager)
	{
		uint32 commonDLCs;		
		if (pSquadManager->GetSquadCommonDLCs(commonDLCs))
		{
			return commonDLCs;
		}
	}
	*/
	// Fall back to just the local loaded and allowed DLCs if it can't be obtained from the squad manager;
	return GetLoadedDLCs();
}

int CDLCManager::GetNamesStringOfPlayersMissingDLCsForLevel(const char* pLevelName, stack_string* pPlayersString)
{
	CGameLobby*  pGameLobby = g_pGame->GetGameLobby();
	CRY_ASSERT(pGameLobby);
	CRY_ASSERT(pGameLobby->IsServer());

	int  count = 0;

	uint32  requiredDLCs = GetRequiredDLCsForLevel(pLevelName);

	const SSessionNames&  lobbySessNames = pGameLobby->GetSessionNames();

	const int  nameSize = lobbySessNames.Size();
	for (int i=0; i<nameSize; ++i)
	{
		const SSessionNames::SSessionName&  player = lobbySessNames.m_sessionNames[i];
		const uint32  loadedDLC = (uint32) player.m_userData[eLUD_LoadedDLCs];
		if (!MeetsDLCRequirements(requiredDLCs, loadedDLC))
		{
			CryLog("CDLCManager::GetNamesStringOfPlayersMissingDLCsForLevel: '%s' does not meet DLC requirements for level '%s'", player.m_name, pLevelName);
			count++;
			if (!pPlayersString->empty())
			{
				pPlayersString->append(", ");
			}
			pPlayersString->append(player.m_name);
		}
	}

	return count;
}

bool CDLCManager::OnWarningReturn(THUDWarningId id, const char* returnValue)
{
#if defined(XENON)
	if(id == g_pGame->GetWarnings()->GetWarningId("DLCCrysisRestart"))
	{
		if(returnValue && returnValue[0] && strcmpi(returnValue, "yes") == 0)
		{
			gEnv->pSystem->GetPlatformOS()->RestartTitle("default.xex");	//this ~should~ be the title for release
		}
	}
#endif

	return true;
}

void CDLCManager::OnlineAttributesRead()
{
	m_onlineAttributesRead = true;
}

bool CDLCManager::IsNewDLC(const int index) const
{
	return ! (m_appliedDLCStat & ( BIT(index) ) );
}

void CDLCManager::AddNewDLCApplied(const int index)
{
	CRY_ASSERT(IsNewDLC(index));
	m_appliedDLCStat |= ( BIT(index) );
}

void CDLCManager::ActivatePreSaleBonuses( bool showPopup, bool fromSuitReboot /*= false*/ )
{
	m_DLCXPToAward = 0;

	bool anyNew = false;

	if( m_onlineAttributesRead && m_allowedDLCUpToDate )
	{
		if( CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance() )
		{
			for( int iDLC = 0; iDLC < MAX_DLC_COUNT; ++iDLC )
			{
				if( IsDLCLoaded( iDLC ) )
				{
					bool isNew = IsNewDLC( iDLC );

					anyNew |= isNew;
					
					if( m_dlcContents[ iDLC].bonusID != 0 )
					{
						int xpFromThis = pPlayerProgression->UnlockPresale( m_dlcContents[ iDLC ].bonusID, showPopup, isNew || fromSuitReboot );

						if( isNew || fromSuitReboot )
						{
							m_DLCXPToAward += xpFromThis;
						}
					}

					if( isNew )
					{
						AddNewDLCApplied( iDLC );

						if( ! m_dlcContents[ iDLC ].descriptionStr.empty()  )
						{
							//show new unlocked DLC description
							const char* pDescription = CHUDUtils::LocalizeString( m_dlcContents[ iDLC ].descriptionStr.c_str() );

							g_pGame->GetWarnings()->AddWarning( "RedeemNewDLC", pDescription, this );

						}
					}
				}
			}
		}

#if USE_BLAZE
		if( anyNew || (fromSuitReboot && m_DLCXPToAward > 0 ) )
		{
			CPersistantStats::GetInstance()->QueueEntitlementStatSave();
		}
#endif
	}
	else
	{
		CryLog( "DLCWarning: Calling activate presale bonuses too soon" );
	}

}

bool CDLCManager::CheckLevels( int dlcId, const char* sDLCRootFolder )
{
//TODO: Enable on all platforms
#if USE_CRYLOBBY_GAMESPY
	//check the levels that are meant to be in the pack are the only levels in the data

	int nLevelsFound = 0;
	bool error = false;

	CryFixedStringT<ICryPak::g_nMaxPath>	searchPath;

	searchPath.Format( "%s\\levels\\multiplayer\\*", sDLCRootFolder );

	_finddata_t fd;
	IPlatformOS* pOS = GetISystem()->GetPlatformOS();
	IPlatformOS::IFileFinderPtr fileFinder = pOS->GetFileFinder(IPlatformOS::Unknown_User);
	intptr_t handle = fileFinder->FindFirst(searchPath.c_str(), &fd);
	if (handle != -1)
	{
		do
		{
			// Skip this and up references
			if ( !strcmp(fd.name, ".") || !strcmp(fd.name, ".."))
			{
				continue;
			}

			if( !(fd.attrib & _A_SUBDIR) )
			{
				//should not be any files in this directory, 
				error = true;
				break;
			}

			//check against every level listed in the dlc config script
			bool found = false;
			for( int iLevel = 0; iLevel < m_dlcContents[ dlcId ].levels.size(); iLevel++ )
			{
				if( !strcmp( fd.name, m_dlcContents[ dlcId ].levels[ iLevel ] ) )
				{
					found = true;
					break;
				}
			}

			if( found )
			{
				nLevelsFound++;
			}
			else
			{
				//level should not be in this package
				error = true;
				break;
			}

		}
		while(0 == fileFinder->FindNext(handle, &fd));
		fileFinder->FindClose(handle);
	}

	//check number of levels found matches number in config
	if( !error && nLevelsFound == m_dlcContents[ dlcId ].levels.size() )
	{
		return true;
	}
	else
	{
		return false;
	}
#else //USE_CRYLOBBY_GAMESPY
	return true;
#endif //USE_CRYLOBBY_GAMESPY
}

void CDLCManager::RequestDLCWarning( const char* warningName, uint32 priority, bool alwaysDelay )
{
	if( gEnv->bMultiplayer && !alwaysDelay )
	{
		g_pGame->GetWarnings()->AddWarning( warningName, NULL );
	}
	else
	{
		//Check we don't already have a warning
		if( m_dlcWarning.empty() || priority < m_warningPriority )
		{
			m_dlcWarning.Format( warningName );
			m_warningPriority = priority;
		}
		else
		{
			CryLog( "DLC: reporting warning %s but already have warning %s waiting, ignoring", warningName, m_dlcWarning.c_str() );
		}

	}
}

void CDLCManager::ProcessDelayedWarnings()
{
	if( !m_dlcWarning.empty() )
	{
		g_pGame->GetWarnings()->AddWarning( m_dlcWarning.c_str(), NULL );

		m_dlcWarning.clear();
		m_warningPriority = DLC_WARN_LOWEST_PRIO;
	}
}

const char* CDLCManager::ScoreRewardsFilename( const char* pLevelName )
{
	int dlcID = DlcIdForLevel( pLevelName );

	if( dlcID != -1 )
	{
		return m_dlcContents[ dlcID ].scoreRewardsPath.c_str();
	}
	
	return NULL;
}

int CDLCManager::DlcIdForLevel( const char* pLevelName )
{
	int retVal = -1;
	// Strip off all directories from the level name (e.g. "Wars/")
	const char* pTrimmedLevelName = pLevelName;
	const char* pSlashPoint;
	while( (pSlashPoint = strrchr(pTrimmedLevelName, '/') ) != NULL )
	{
		pTrimmedLevelName = pSlashPoint+1;
	}

	for (int i=0; i<MAX_DLC_COUNT; ++i)
	{
		if (IsDLCReallyLoaded(i))	//probably ok to find out if a DLC we have installed is required, even if we don't own it
		{
			for (size_t j=0; j<m_dlcContents[i].levels.size(); ++j)
			{
				if (stricmp(m_dlcContents[i].levels[j].c_str(), pTrimmedLevelName) == 0)
				{
					CRY_ASSERT_MESSAGE( retVal == -1, "DLC level in multiple DLC packages" );
					retVal = i;
				}
			}
		}
	}

	return retVal;
}

void CDLCManager::DoDLCUnlocks( XmlNodeRef unlocksXml, int dlcId )
{
	//handle any direct unlocks
	const int unlockCount = unlocksXml->getChildCount();

	for (int iUnlock = 0; iUnlock < unlockCount; ++iUnlock)
	{
		XmlNodeRef unlockNode = unlocksXml->getChild(iUnlock);
		SUnlock unlock(unlockNode, 0);
		unlock.Unlocked(true);
		m_itemUnlocks.push_back( unlock );
		m_itemUnlockDLCids.push_back( dlcId );

		CryLog( "DLC: Found a dlc item unlock, %s", unlockNode->getAttr("name") );
	}
}

bool CDLCManager::HaveUnlocked( EUnlockType type, const char* name, SPPHaveUnlockedQuery & results )
{
	results.exists = false;
	results.unlocked = false;

	for(unsigned int i = 0; i < m_itemUnlocks.size(); i++)
	{
		if( IsDLCLoaded(m_itemUnlockDLCids[i]) )
		{
			const SUnlock& unlock = m_itemUnlocks[i];
			if(unlock.m_type == type )
			{
				if(strcmpi(name, unlock.m_name) == 0)
				{
					CryLog( "DLC: dlc has a node to unlock %s", name );
					results.available = true;
					results.exists = true;
					results.reason = eUR_None;
					if (unlock.m_unlocked)
					{
						results.unlocked = true;
						return true;
					}
				}
			}
		}
	}

	return false;
}

void CDLCManager::AddPlaylists()
{
	CPlaylistManager* pPlaylistManager = g_pGame->GetPlaylistManager();

	if( pPlaylistManager )
	{
		for( int dlcId = 0; dlcId < MAX_DLC_COUNT; dlcId++ )
		{
			if( IsDLCLoaded( dlcId) )
			{
				pPlaylistManager->AddPlaylistsFromPath( m_dlcContents[ dlcId ].playlistsPath );
			}
		}
	}
}

bool CDLCManager::IsEntitlementSet( int entitlementIndex, bool presale ) const
{
	const char* pTag = NULL;
	
	if( presale )
	{
		pTag = k_entitlementTags[ entitlementIndex ];
	}
	else
	{
		pTag = k_dlcEntitlementTags[ entitlementIndex ];
	}

	for( int dlcId = 0; dlcId < MAX_DLC_COUNT; dlcId++ )
	{
		if( ! m_dlcContents[ dlcId ].uniqueTag.empty() )
		{
			if( strcmp( m_dlcContents[ dlcId ].uniqueTag, pTag ) == 0 )
			{
				//this is the entitlement we are looking for
#if ENTITLEMENTS_AUTHORATIVE
				return IsDLCLoaded( dlcId );
#else
				return (m_entitledDLCs & BIT(dlcId)) != 0;
#endif
			}
		}
	}

	CryLog( "CDLCManager: No record of entitlement %d %s", entitlementIndex, pTag );
	return false;
}

//on console, we write to the main entitlement group, as entitlements are not authoritative on purchased content, low risk
//on PC, we have a separate group for writing, so hackers can't entitle themselves with purchaseable content.
//This is controlled with a whitelist on the blaze servers
//TODO: Check entitling works as expected once Crysis3PCGame group has been setup
#if defined( XENON )
#define BLAZE_PLATFORM_GROUP_NAME "Crysis3360"
#define BLAZE_PLATFORM_WRITING_GROUP_NAME "Crysis3360"
#elif defined( PS3 )
#define BLAZE_PLATFORM_GROUP_NAME "Crysis3PS3"
#define BLAZE_PLATFORM_WRITING_GROUP_NAME "Crysis3PS3"
#else //PC
#define BLAZE_PLATFORM_GROUP_NAME "Crysis3PC"
#define BLAZE_PLATFORM_WRITING_GROUP_NAME "Crysis3PCGame"
#endif

int CDLCManager::SetEntitlement( int entitlementIndex, bool presale )
{
	int dlcID = -1;

#if USE_BLAZE_ENTITLEMENTS
	CryLog( "CDLCManager::SetEntitlement( entitlementIndex = %d, presale = %d )", entitlementIndex, presale );

	if( ! IsEntitlementSet( entitlementIndex, presale ) )
	{	
		const char* pTag = NULL;
	
		if( presale )
		{
			pTag = k_entitlementTags[ entitlementIndex ];
		}
		else
		{
			pTag = k_dlcEntitlementTags[ entitlementIndex ];
		}

		CryLog( "Tag %s", pTag );

		//ask engine component to set tag to online profile
		if( ICryLobbyService* pLobbyService = gEnv->pLobby->GetLobbyService( eCLS_Online ) )
		{
			if( ICrysis3Lobby* pC3Lobby = pLobbyService->GetCrysis3Lobby() )
			{
				uint32 userId = g_pGame->GetExclusiveControllerDeviceIndex();

				pC3Lobby->SetEntitlement( userId, BLAZE_PLATFORM_WRITING_GROUP_NAME, pTag, &m_entitlementTask, CDLCManager::SetEntitlementCB, this );
			}
		}


		//set the flag locally as well
		for( int iDLC = 0; iDLC < MAX_DLC_COUNT; iDLC++ )
		{
			if( ! m_dlcContents[ iDLC ].uniqueTag.empty() )
			{
				if( strcmp( pTag, m_dlcContents[ iDLC ].uniqueTag.c_str() ) == 0 )
				{
					CryLog( "Found entry for tag %s, dlc %d", pTag, iDLC );
					dlcID = iDLC;

					m_allowedDLCs |= BIT( iDLC );
					m_entitledDLCs |= BIT( iDLC );

					break;
				}
			}
		}
	}
	else
	{
		CryLog( "DLCManager: Calling SetEntitlement and entitlement is already set" );
	}
#endif //USE_BLAZE_ENTITLEMENTS

	return dlcID;
}

void CDLCManager::Update()
{

#if USE_BLAZE_ENTITLEMENTS
	if( gEnv->bMultiplayer )
	{
		if( m_entitlementCheck != eECS_None && m_entitlementTask == CryLobbyInvalidTaskID )
		{
			if( CLoginManager* pLoginManager = g_pGame->GetLoginManager() )
			{
				if( m_entitlementCheck == eECS_SetEntitlements )
				{
					CryLog( "CDLCManager::Update() processing m_entitlementCheck is %d", m_entitlementCheck );

					bool complete = SetEntitlementsForAllowedDLCs();
					if( complete )
					{
						m_entitlementCheck = eECS_None;
					}
				}
				else
				{
					uint32 userId = g_pGame->GetExclusiveControllerDeviceIndex();
					if( pLoginManager->GetOnlineState( userId ) == eOS_SignedIn )
					{
						if( ICryLobbyService* pLobbyService = gEnv->pLobby->GetLobbyService( eCLS_Online ) )
						{
							if( ICrysis3Lobby* pC3Lobby = pLobbyService->GetCrysis3Lobby() )
							{
								CryLog( "CDLCManager::Update() processing m_entitlementCheck is %d", m_entitlementCheck );

								const char* groupName = NULL;

								if( m_entitlementCheck == eECS_Check1 )
								{
									groupName = BLAZE_PLATFORM_GROUP_NAME;
								}
								else if( m_entitlementCheck == eECS_Check2 )
								{
									groupName = BLAZE_PLATFORM_WRITING_GROUP_NAME;
								}

								pC3Lobby->ListEntitlements( userId, groupName, &m_entitlementTask, ListEntitlementCallback, this );
							}
						}
					}
				}
			}
		}
	}

#endif //USE_BLAZE_ENTITLEMENTS

}

#if ENTITLEMENTS_AUTHORATIVE
void CDLCManager::SetPurchaseHistoryLoadTask( CCheckPurchaseHistoryTask* pTask )
{
	m_pPurchaseHistoryLoadTask = pTask;
}
#endif

#if USE_BLAZE_ENTITLEMENTS
void CDLCManager::SetPresaleData()
{
	//For PC, pretend that all the presale items are installed, as they just use entitlement key to unlock
	//On consoles, do the same but only for the client init-ed items (dogtag entitlements)

	for( int iPreSale = 0; iPreSale < nInitedPresales; iPreSale++ )
	{
		int dlcID = iPreSale + PRESALE_ID_OFFSET;
		
		if( ENTITLEMENTS_AUTHORATIVE || iPreSale >= CLIENT_SET_ENTITLEMENT_OFFSET )
		{
			int bit = BIT( dlcID );
			m_loadedDLCs |= bit;
			m_dlcContents[ dlcID ].bonusID = iPreSale+1;
			wcsncpy( m_dlcContents[ dlcID ].name, L"Presale", MAX_DLC_NAME );
		}

		m_dlcContents[ dlcID ].uniqueTag.Format( k_entitlementTags[ iPreSale ] );
	}
}

void CDLCManager::ListEntitlementCallback( CryLobbyTaskID taskID, ECryLobbyError error, const char* pTag, void *pArg )
{
	CryLog( "DLCMan: EntitlementData tag %s, error %d", pTag, error );

	CDLCManager* pThis = (CDLCManager*)pArg;

	if( error != eCLE_Success && error != eCLE_SuccessContinue )
	{
		pThis->m_allowedDLCCheckFailed = true;
		pThis->m_entitlementCheck = eECS_None;
		pThis->m_entitlementTask = CryLobbyInvalidTaskID;
	}
	else
	{
		if( pTag )
		{
			int firstGameEntitledItem = PRESALE_ID_OFFSET + CLIENT_SET_ENTITLEMENT_OFFSET;

			for( int iDLC = 0; iDLC < MAX_DLC_COUNT; iDLC++ )
			{
				if( ! pThis->m_dlcContents[ iDLC ].uniqueTag.empty() )
				{
					if( strcmp( pTag, pThis->m_dlcContents[ iDLC ].uniqueTag.c_str() ) == 0 )
					{
						pThis->m_entitledDLCs |= BIT( iDLC );

						bool allowDLC = false;

#if ENTITLEMENTS_AUTHORATIVE
						//PC
						//Check the entitlement is from the non-white listed group, or is for a game entitled item
						if( pThis->m_entitlementCheck == eECS_Check1 || iDLC >= firstGameEntitledItem )
						{
							allowDLC = true;
						}
#else
						//console
						//check the entitlement is for a game entitled item
						if( iDLC >= firstGameEntitledItem )
						{
							allowDLC = true;
						}
#endif				
						if( allowDLC )
						{
							CryLog( "Match, DLC %d is allowed", iDLC );
							pThis->m_allowedDLCs |= BIT( iDLC );
						}
					}
				}
			}
		}

		if( error == eCLE_Success )	//done
		{
			pThis->m_allowedDLCUpToDate = true;

			if( pThis->m_pPurchaseHistoryLoadTask )
			{
				pThis->m_pPurchaseHistoryLoadTask->DLCPurchaseHistoryStatus( true );
			}

#if ENTITLEMENTS_AUTHORATIVE
			//PC, we could need a second check
			if( pThis->m_entitlementCheck == eECS_Check1 && ( strcmpi( BLAZE_PLATFORM_GROUP_NAME, BLAZE_PLATFORM_WRITING_GROUP_NAME ) != 0 ) )
			{
				pThis->m_entitlementCheck = eECS_Check2;
			}
			else
			{
				pThis->m_entitlementCheck = eECS_None;
			}
#else
			//Console, we should now make entitlements match allowed content
			pThis->m_entitlementCheck = eECS_SetEntitlements;
#endif	//ENTITLEMENTS_AUTHORATIVE
			
			
			pThis->m_entitlementTask = CryLobbyInvalidTaskID;
		}		
	}
	
}

//console only
bool CDLCManager::SetEntitlementsForAllowedDLCs()
{
	CryLog( "CDLCManager::SetEntitlementsForAllowedDLCs() current entitlements 0x%x, allowed 0x%x", m_entitledDLCs, m_allowedDLCs );
	bool complete = true;

	for( int iDLC = 0; iDLC < MAX_DLC_COUNT; iDLC++ )
	{
		//loaded and allowed but not in what we know the entilements are
		if( IsDLCLoaded( iDLC ) && ( m_entitledDLCs & BIT(iDLC) ) == 0 )
		{
			if( iDLC >= PRESALE_ID_OFFSET )
			{
				SetEntitlement( iDLC - PRESALE_ID_OFFSET, true );
			}
			else
			{
				SetEntitlement( iDLC, false );
			}

			//we've queued one task, don't want to do anymore
			complete = false;
			break;
		}
	}

	//bit bad that we have to do an entire pass with no changes to count as complete, but easier to implement like this
	return complete;		
}

void CDLCManager::SetEntitlementCB( CryLobbyTaskID taskID, ECryLobbyError error, void* pArg )
{
	CryLog( "CDLCManager::SetEntitlementCB return %d", error );

	//don't care if error or success, just that task is done
	CDLCManager* pThis = (CDLCManager*)pArg;
	if( taskID == pThis->m_entitlementTask )
	{
		pThis->m_entitlementTask = CryLobbyInvalidTaskID;
	}
}

void CDLCManager::SetPIIOptInEntitlement()
{
	if( ! IsEntitlementSet( k_optin_ent_index, true ) )
	{
		//we aren't entitled for pii optin reward

		//do this now
		int dlcID = SetEntitlement( k_optin_ent_index, true );

		if( dlcID >= 0 )
		{
			if( m_onlineAttributesRead && m_allowedDLCUpToDate )
			{
				if( CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance() )
				{
					//also unlock the presale
					pPlayerProgression->UnlockPresale( m_dlcContents[ dlcID ].bonusID, true, true );
				}
			}
		}

	}
}

#endif //USE_BLAZE_ENTITLEMENTS

bool CDLCManager::IsPIIEntitlementSet() const
{
	return IsEntitlementSet(k_optin_ent_index, true);
}

#if defined (EVENT_ENTITLE_DOGTAG)
void CDLCManager::QueueDemoEventEntitlement()
{
	if( ! IsEntitlementSet( k_demo_ent_index, true) )
	{
		m_queueEventEntitlement = true;
	}
}

void CDLCManager::EventDogtagAwardShown()
{
	m_queueEventEntitlement = false;
}

void CDLCManager::EventCompletedMatch()
{
	if( m_queueEventEntitlement )
	{
		if( ! IsEntitlementSet( k_demo_ent_index, true ) )
		{
			//we aren't entitled for demo dogtag, do this now
			SetEntitlement( k_demo_ent_index, true );
		}
	}
}
#endif //defined (XENON) || defined(PS3)
