#ifndef ___GAME_SERVER_LISTS_H___
#define ___GAME_SERVER_LISTS_H___

#include "Network/GameNetworkDefines.h"

#include "FrontEnd/Multiplayer/UIServerList.h"

#if IMPLEMENT_PC_BLADES

#include <ICryLobby.h>
#include <IPlayerProfiles.h>

class CGameServerLists : public IPlayerProfileListener
{
public:
	CGameServerLists();
	virtual ~CGameServerLists();

	enum EGameServerLists
	{
		eGSL_Recent,
		eGSL_Favourite,
		eGSL_Size
	};

	const bool Add(const EGameServerLists list, const char* name, const SPersistentGameId &favouriteId, bool bFromProfile);
	const bool Remove(const EGameServerLists list, const SPersistentGameId &favouriteId);

	void ServerFound( const CUIServerList::SServerInfo &serverInfo, const EGameServerLists list, const SPersistentGameId &favouriteId );
	void ServerNotFound( const EGameServerLists list, const SPersistentGameId &favouriteId );

	const bool InList(const EGameServerLists list, const SPersistentGameId &favouriteId) const;
	const int GetTotal(const EGameServerLists list) const;

	void PopulateMenu(const EGameServerLists list) const;

	void SaveChanges();

	//IPlayerProfileListener
	void SaveToProfile(IPlayerProfile* pProfile, bool online, unsigned int reason);
	void LoadFromProfile(IPlayerProfile* pProfile, bool online, unsigned int reason);
	//~IPlayerProfileListener

#if 0 && !defined(_RELEASE)
	static void CmdAddFavourite(IConsoleCmdArgs* pCmdArgs);
	static void CmdRemoveFavourite(IConsoleCmdArgs* pCmdArgs);
	static void CmdListFavourites(IConsoleCmdArgs* pCmdArgs);
	static void CmdShowFavourites(IConsoleCmdArgs* pCmdArgs);

	static void CmdAddRecent(IConsoleCmdArgs* pCmdArgs);
	static void CmdRemoveRecent(IConsoleCmdArgs* pCmdArgs);
	static void CmdListRecent(IConsoleCmdArgs* pCmdArgs);
	static void CmdShowRecent(IConsoleCmdArgs* pCmdArgs);
#endif

	static const int k_maxServersStoredInList = 50;

protected:
	struct SServerInfo
	{
		SServerInfo(const char* name, const SPersistentGameId &favouriteId);
		bool operator == (const SServerInfo & other) const;

		string m_name;
		SPersistentGameId m_favouriteId;
	};

	struct SListRules
	{
		SListRules();

		void Reset();
		void PreApply(std::list<SServerInfo>* pList, const SServerInfo &pNewInfo);

		uint m_limit;
		bool m_unique;
	};

	void Reset();

	typedef std::list<SServerInfo> TServerInfoList;
	TServerInfoList m_list[eGSL_Size];
	SListRules m_rule[eGSL_Size];

	bool m_bHasChanges;
};

#endif //IMPLEMENT_PC_BLADES

#endif //___GAME_SERVER_LISTS_H___
