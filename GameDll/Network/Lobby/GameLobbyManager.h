/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2009.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Controller to handle multiple game lobby sessions and 
interface with the UI. Need to handle multiple sessions for lobby merging 
so that you can be hosting a session, while joining another session to 
reserve enough space to merge you're currently hosted session.

-------------------------------------------------------------------------
History:
- 28:04:2010 : Created By Ben Parbury

*************************************************************************/

#ifndef ___GAMELOBBYMANAGER_H___
#define ___GAMELOBBYMANAGER_H___

#include <ICryLobby.h>
#include "GameMechanismManager/GameMechanismBase.h"

class CGameLobby;

struct IRankedGameListener
{
	virtual ~IRankedGameListener(){}
	virtual void SetRankedGame(const bool rankedGame) = 0;
};

class CGameLobbyManager : public CGameMechanismBase
{
public:
	enum ELeavingSessionReason
	{
		eLSR_Menu,																// User has backed out of the lobby using the menu
		eLSR_MenuLeaderTakeSquad,									// Squad leader user has backed out of the lobby using the menu and wants to take their squad with them
		eLSR_SquadNotInGame,											// Squad is not in a game - need to leave ours
		eLSR_AcceptingInvite,											// User has accepted an invite
		eLSR_SignedOut,														// User has signed out
		eLSR_StorageRemoved,											// User has removed their storage device. We cannot continue without it, due to patching requirements
		eLSR_SwitchGameType,											// Switching game type (MP->SP or SP->MP)
		eLSR_KickedFromSquad,											// User has been kicked by the squad leader
	};

	CGameLobbyManager();
	virtual ~CGameLobbyManager();

	CGameLobby* GetGameLobby() const;

	void DeletedSession(CGameLobby* pLobby);

	void SetMultiplayer(const bool multiplayer);
	bool IsMultiplayer() { return m_multiplayer; }

	bool IsChatRestricted() { return m_isChatRestricted; }

	bool HaveActiveLobby(bool includeLeaving=true) const;

	void LeaveGameSession(ELeavingSessionReason reason);

	void SetCableConnected(bool isConnected) { m_isCableConnected = isConnected; }
	bool IsCableConnected() { return m_isCableConnected; }
	EOnlineState GetOnlineState(uint32 userIndex) const { CRY_ASSERT(userIndex < MAX_LOCAL_USERS); return m_onlineState[userIndex]; }

	// CGameMechanismBase
	virtual void Update( float dt );
	// ~CGameMechanismBase
	
	void AddRankedGameListener(IRankedGameListener* pListener);
	void RemoveRankedGameListener(IRankedGameListener* pListener);

	void SetRankedGame(const bool rankedGame);

	ECryLobbyError DoUserSignOut();
	bool IsSigningOut() { return m_signOutTaskID != CryLobbyInvalidTaskID; }

protected:
	void DoPendingDeleteSession(CGameLobby *pLobby);

	typedef std::vector<IRankedGameListener*> TPrivateGameListenerVec;
	TPrivateGameListenerVec m_rankedGameListeners;

	CGameLobby *m_primaryLobby;

	EOnlineState m_onlineState[MAX_LOCAL_USERS];
	CryLobbyTaskID m_signOutTaskID;

	bool m_multiplayer;

	bool m_pendingPrimarySessionDelete;
	bool m_isCableConnected;
	bool m_isChatRestricted;

	// lobby callbacks
	static void OnlineCallback(UCryLobbyEventData eventData, void *arg);
	static void EthernetStateCallback(UCryLobbyEventData eventData, void *arg);
	static void ChatRestrictedCallback(UCryLobbyEventData eventData, void *arg);
#if USE_CRYLOBBY_GAMESPY
	static void UserSignoutCallback(CryLobbyTaskID taskID, ECryLobbyError error, uint32 user, void *pArg); 
#elif USE_BLAZE
	static void UserSignoutCallback(CryLobbyTaskID taskID, ECryLobbyError error, void *pArg);
#endif
	static void OnUserSignoutCallback(CryLobbyTaskID taskID, ECryLobbyError error, void *pArg);
};

#endif
