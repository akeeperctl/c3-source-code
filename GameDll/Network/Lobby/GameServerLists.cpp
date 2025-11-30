#include "StdAfx.h"

#include "GameServerLists.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"
#include "FrontEnd/Multiplayer/UIServerList.h"
#include "FrontEnd/ProfileOptions.h"
#include "Network/Lobby/GameBrowser.h"

#if IMPLEMENT_PC_BLADES
/////////////////////////////////////////
CGameServerLists::CGameServerLists()
{
	Reset();

	IPlayerProfileManager *pProfileMgr = gEnv->pGame->GetIGameFramework()->GetIPlayerProfileManager();
	if(pProfileMgr)
	{
		pProfileMgr->AddListener(this, true);
	}

	m_bHasChanges = false;

#if 0 && !defined(_RELEASE)
		REGISTER_COMMAND("gsl_addFavourite", CmdAddFavourite, 0, CVARHELP("Add a favourite server by name"));
		REGISTER_COMMAND("gsl_removeFavourite", CmdRemoveFavourite, 0, CVARHELP("Remove a favourite server by name"));
		REGISTER_COMMAND("gsl_listFavourite", CmdListFavourites, 0, CVARHELP("list favourite servers"));
		REGISTER_COMMAND("gsl_showFavourite", CmdShowFavourites, 0, CVARHELP("show favourite servers"));

		REGISTER_COMMAND("gsl_addRecent", CmdAddRecent, 0, CVARHELP("Add a recent server by name"));
		REGISTER_COMMAND("gsl_removeRecent", CmdRemoveRecent, 0, CVARHELP("Remove a recent server by name"));
		REGISTER_COMMAND("gsl_listRecent", CmdListRecent, 0, CVARHELP("list recent servers"));
		REGISTER_COMMAND("gsl_showRecent", CmdShowRecent, 0, CVARHELP("show recent servers"));
#endif
}

//---------------------------------------
CGameServerLists::~CGameServerLists()
{
#if !defined(_RELEASE)
	gEnv->pConsole->RemoveCommand("gsl_addFavourite");
	gEnv->pConsole->RemoveCommand("gsl_removeFavourite");
	gEnv->pConsole->RemoveCommand("gsl_listFavourite");
	gEnv->pConsole->RemoveCommand("gsl_showFavourite");

	gEnv->pConsole->RemoveCommand("gsl_addRecent");
	gEnv->pConsole->RemoveCommand("gsl_removeRecent");
	gEnv->pConsole->RemoveCommand("gsl_listRecent");
	gEnv->pConsole->RemoveCommand("gsl_showRecent");
#endif

	IPlayerProfileManager *pProfileMgr = gEnv->pGame->GetIGameFramework()->GetIPlayerProfileManager();
	if(pProfileMgr)
	{
		pProfileMgr->RemoveListener(this);
	}
}

//---------------------------------------
void CGameServerLists::Reset()
{
	for(int i = 0; i < eGSL_Size; i++)
	{
		m_list[i].clear();
		m_rule[i].Reset();
	}
}

//---------------------------------------
const bool CGameServerLists::Add(const EGameServerLists list, const char* name, const SPersistentGameId &favouriteId, bool bFromProfile)
{
	if(name && name[0])
	{
		//CryLog("[UI] CGameServerLists::Add %s %u", name, favouriteId);

		SServerInfo newServerInfo(name, favouriteId);
		m_rule[list].PreApply(&m_list[list], newServerInfo);
		m_list[list].push_front(newServerInfo);

		if (bFromProfile == false)
		{
			if (list == eGSL_Favourite)
			{
				m_bHasChanges = true;
			}
			else
			{
				CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
				if(pFlashFrontEnd)
				{
					if(!pFlashFrontEnd->IsGameActive())
					{
						CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions();
						if (pProfileOptions)
						{
							pProfileOptions->SaveProfile(ePR_All);
						}
					}
				}
			}
		}
		return true;
	}

	return false;
}

//---------------------------------------
const bool CGameServerLists::Remove(const EGameServerLists list, const SPersistentGameId &favouriteId)
{
	//CryLog("[UI] CGameServerLists::Remove %u", favouriteId);

	SServerInfo removeInfo(NULL, favouriteId);
	m_list[list].remove(removeInfo);

	m_bHasChanges = true;

	return true;
}

//---------------------------------------
const int CGameServerLists::GetTotal(const EGameServerLists list) const
{
	return m_list[list].size();
}

//---------------------------------------
const bool CGameServerLists::InList(const EGameServerLists list, const SPersistentGameId &favouriteId) const
{
	std::list<SServerInfo>::const_iterator it;
	std::list<SServerInfo>::const_iterator end = m_list[list].end();

	for (it = m_list[list].begin(); it != end; it++)
	{
		if (it->m_favouriteId == favouriteId)
		{
			return true;
		}
	}
	return false;	
}

//---------------------------------------
void CGameServerLists::PopulateMenu(const EGameServerLists list) const
{
	ICryLobbyService* pLobbyService = gEnv->pLobby->GetLobbyService(eCLS_Online);

	if (!pLobbyService)
		return;

	ICrysis3Lobby* pCrysis3Lobby = pLobbyService->GetCrysis3Lobby();

	if (!pCrysis3Lobby)
		return;

	ICrysis3MatchMaking *pC3MatchMaking = pCrysis3Lobby->GetCrysis3MatchMaking();

	SPersistentGameId ids[k_maxServersStoredInList];
	int index = 0;
	TServerInfoList::const_iterator it = m_list[list].begin();
	TServerInfoList::const_iterator end = m_list[list].end();
	for (; it != end; ++ it)
	{
		if (it->m_favouriteId.IsValid())
		{
			if (index < k_maxServersStoredInList)
			{
				ids[index ++] = it->m_favouriteId;
			}
		}
	}

	if (index > 0)
	{
		CGameBrowser *pGameBrowser = g_pGame->GetGameBrowser();
		pGameBrowser->StartFavouriteIdSearch(list, ids, index);
	}
}

//---------------------------------------
void CGameServerLists::SaveChanges()
{
	if (m_bHasChanges)
	{
		CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
		if(pFlashFrontEnd)
		{
			if(!pFlashFrontEnd->IsGameActive())
			{
				CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions();
				if (pProfileOptions)
				{
					pProfileOptions->SaveProfile();
				}
			}
		}

		m_bHasChanges = false;
	}
}

//---------------------------------------
void CGameServerLists::SaveToProfile(IPlayerProfile* pProfile, bool online, unsigned int reason)
{
	if(reason & ePR_Options)
	{
		for(int i = 0; i < eGSL_Size; i++)
		{
			//Save it out backwards so it adds them in the same order
			std::list<SServerInfo>::const_reverse_iterator it;
			std::list<SServerInfo>::const_reverse_iterator end = m_list[i].rend();
			int j = 0;
			int numServers = m_list[i].size();
			pProfile->SetAttribute(string().Format("MP/ServerLists/%d/Num", i).c_str(), numServers);
			for(it = m_list[i].rbegin(); it != end; it++)
			{
				pProfile->SetAttribute(string().Format("MP/ServerLists/%d/%d/Name", i, j).c_str(), (*it).m_name);
				pProfile->SetAttribute(string().Format("MP/ServerLists/%d/%d/Id", i, j).c_str(), (string)(*it).m_favouriteId.ToString());
				j++;
			}
		}
	}
}

//---------------------------------------
void CGameServerLists::LoadFromProfile(IPlayerProfile* pProfile, bool online, unsigned int reason)
{
	if(reason & ePR_Options)
	{
		Reset();

		for(int i = 0; i < eGSL_Size; i++)
		{
			int numServers = 0;
			if (pProfile->GetAttribute(string().Format("MP/ServerLists/%d/Num", i).c_str(), numServers))
			{
				for (int j = 0; j < numServers; ++ j)
				{
					string name("");
					if (pProfile->GetAttribute(string().Format("MP/ServerLists/%d/%d/Name", i, j).c_str(), name))
					{
						string favouriteId;
						if (pProfile->GetAttribute(string().Format("MP/ServerLists/%d/%d/Id", i, j).c_str(), favouriteId))
						{
							if ((!name.empty()) && !favouriteId.empty() && (strcmp(favouriteId.c_str(), "0") != 0))
							{
								SPersistentGameId gameId;
								gameId.FromString(favouriteId.c_str());
								Add((EGameServerLists) i, name.c_str(), gameId, true);
							}
						}
					}
				}
			}
		}
	}
}

//---------------------------------------
void CGameServerLists::ServerFound( const CUIServerList::SServerInfo &serverInfo, const EGameServerLists list, const SPersistentGameId &favouriteId )
{
	//CryLog("[UI] CGameServerLists::ServerFound %s %d", serverInfo.m_hostName.c_str(), serverInfo.m_sessionFavouriteKeyId);

	if (CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub())
	{
		std::list<SServerInfo>::iterator it;
		std::list<SServerInfo>::const_iterator end = m_list[list].end();
		for (it = m_list[list].begin(); it != end; ++ it)
		{
			if (it->m_favouriteId == favouriteId)
			{
				pMPMenu->AddServer(list == eGSL_Favourite ? CUIServerList::eSLDT_Favorites : CUIServerList::eSLDT_Recent, serverInfo);
				break;
			}
		}
	}
}

//---------------------------------------
void CGameServerLists::ServerNotFound( const EGameServerLists list, const SPersistentGameId &favouriteId )
{
	//CryLog("[UI] CGameServerLists::ServerNotFound %d", favouriteId);

	if (CMPMenuHub *pMPMenu = CMPMenuHub::GetMPMenuHub())
	{
		TServerInfoList::const_iterator it;
		TServerInfoList::const_iterator end = m_list[list].end();
		for (it = m_list[list].begin(); it != end; ++ it)
		{
			if (it->m_favouriteId == favouriteId)
			{
				CUIServerList::SServerInfo serverInfo;
				serverInfo.m_hostName = it->m_name.c_str();
				serverInfo.m_sessionFavouriteKeyId = it->m_favouriteId;
				serverInfo.m_ping = 999;

				pMPMenu->AddServer(list == eGSL_Favourite ? CUIServerList::eSLDT_Favorites : CUIServerList::eSLDT_Recent, serverInfo);
				break;
			}
		}
	}
}

#if 0 && !defined(_RELEASE)
/////////////////////////////////////////
//static---------------------------------
void CGameServerLists::CmdAddFavourite(IConsoleCmdArgs* pCmdArgs)
{
	if(pCmdArgs->GetArgCount() == 2)
	{
		g_pGame->GetGameServerLists()->Add(CGameServerLists::eGSL_Favourite, pCmdArgs->GetArg(1));
	}
	else
	{
		CryLogAlways("Expected: gsl_addFavourite <server name>");
	}
}

//static---------------------------------
void CGameServerLists::CmdRemoveFavourite(IConsoleCmdArgs* pCmdArgs)
{
	if(pCmdArgs->GetArgCount() == 2)
	{
		g_pGame->GetGameServerLists()->Remove(CGameServerLists::eGSL_Favourite, pCmdArgs->GetArg(1));
	}
	else
	{
		CryLogAlways("Expected: gsl_removeFavourite <server name>");
	}
}

//static---------------------------------
void CGameServerLists::CmdListFavourites(IConsoleCmdArgs* pCmdArgs)
{
	CGameServerLists* pServer = g_pGame->GetGameServerLists();

	std::list<SServerInfo>::const_iterator it;
	std::list<SServerInfo>::const_iterator end = pServer->m_list[CGameServerLists::eGSL_Favourite].end();
	for(it = pServer->m_list[CGameServerLists::eGSL_Favourite].begin(); it != end; it++)
	{
		CryLogAlways("%s", (*it).m_name.c_str());
	}
}

//static---------------------------------
void CGameServerLists::CmdAddRecent(IConsoleCmdArgs* pCmdArgs)
{
	if(pCmdArgs->GetArgCount() == 2)
	{
		g_pGame->GetGameServerLists()->Add(CGameServerLists::eGSL_Recent, pCmdArgs->GetArg(1));
	}
	else
	{
		CryLogAlways("Expected: gsl_addRecent <server name>");
	}
}

//static---------------------------------
void CGameServerLists::CmdRemoveRecent(IConsoleCmdArgs* pCmdArgs)
{
	if(pCmdArgs->GetArgCount() == 2)
	{
		g_pGame->GetGameServerLists()->Remove(CGameServerLists::eGSL_Recent, pCmdArgs->GetArg(1));
	}
	else
	{
		CryLogAlways("Expected: gsl_removeRecent <server name>");
	}
}

//static---------------------------------
void CGameServerLists::CmdListRecent(IConsoleCmdArgs* pCmdArgs)
{
	CGameServerLists* pServer = g_pGame->GetGameServerLists();

	std::list<SServerInfo>::const_iterator it;
	std::list<SServerInfo>::const_iterator end = pServer->m_list[CGameServerLists::eGSL_Recent].end();
	for(it = pServer->m_list[CGameServerLists::eGSL_Recent].begin(); it != end; it++)
	{
		CryLogAlways("%s", (*it).m_name.c_str());
	}
}

//static---------------------------------
void CGameServerLists::CmdShowFavourites(IConsoleCmdArgs* pCmdArgs)
{
	CUIServerList* pUIServerList = g_pGame->GetFlashMenu()->GetMPMenu()->GetServerListUI();
	IFlashPlayer* pFlashPlayer = g_pGame->GetFlashMenu()->GetFlash();

	pUIServerList->ClearServerList(pFlashPlayer);

	g_pGame->GetGameServerLists()->PopulateMenu(CGameServerLists::eGSL_Favourite);
}

//static---------------------------------
void CGameServerLists::CmdShowRecent(IConsoleCmdArgs* pCmdArgs)
{
	CUIServerList* pUIServerList = g_pGame->GetFlashMenu()->GetMPMenu()->GetServerListUI();
	IFlashPlayer* pFlashPlayer = g_pGame->GetFlashMenu()->GetFlash();

	pUIServerList->ClearServerList(pFlashPlayer);

	g_pGame->GetGameServerLists()->PopulateMenu(CGameServerLists::eGSL_Recent);	
}
#endif //!defined(_RELEASE)

/////////////////////////////////////////
CGameServerLists::SServerInfo::SServerInfo(const char* name, const SPersistentGameId &favouriteId)
{
	m_name = name;
	m_favouriteId = favouriteId;
}

//---------------------------------------
bool CGameServerLists::SServerInfo::operator == (const SServerInfo & other) const
{
	return (m_favouriteId == other.m_favouriteId);
}

/////////////////////////////////////////
CGameServerLists::SListRules::SListRules()
{
	Reset();
}

//---------------------------------------
void CGameServerLists::SListRules::Reset()
{
	m_limit = k_maxServersStoredInList;
	m_unique = true;
}

//---------------------------------------
void CGameServerLists::SListRules::PreApply(std::list<SServerInfo>* pList, const SServerInfo &pNewInfo)
{
	if(m_limit)
	{
		//Will hit limit so pop now
		if(pList->size() >= m_limit)
		{
			pList->pop_back();
		}
	}

	if(m_unique)
	{
		//if it already exists remove it
		pList->remove(pNewInfo);
	}
}

#endif //IMPLEMENT_PC_BLADES
