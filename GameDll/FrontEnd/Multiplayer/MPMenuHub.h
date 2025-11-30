/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2010.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Multiplayer UI Handling

-------------------------------------------------------------------------
History:
- 02/2010: Created by Ben Johnson

*************************************************************************/
#ifndef __MP_MENU_HUB_H__
#define __MP_MENU_HUB_H__

#pragma once

#include "UIServerList.h"
#include "FrontEnd/WarningsManager.h"
#include "FrontEnd/MenuData.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/Multiplayer/MPLoadingHints.h"
#include "FrontEnd/Multiplayer/ServerImageCache.h"
#include "HUD/HUDEventDispatcher.h"
#include "HUD/Objects/DogTagFlashObject.h"
#include "ProgressionUnlocks.h"
#include "Audio/AudioSignalPlayer.h"
#include "Network/Lobby/GameLobbyManager.h"
#include "Network/Squad/ISquadEventListener.h"
#include "Network/NYFeed/NYFeedMgr.h" 
#include "Network/Lobby/IGameLobbyEventListener.h"

struct IFlashPlayer;

class CUILeaderboards;
class CUIScoreboard;
class CSquadManager;

class CMPMenuHub : IGameWarningsListener, IHUDEventListener, ISquadEventListener, IGameLobbyEventListener
{
public:

#define MPMenuCommandList(f)                \
	f(eMPFEC_none)                          \
	f(eMPFEC_mp_load)                       \
	f(eMPFEC_mp_load_default)               \
	f(eMPFEC_back_to_mainmenu)              \
	f(eMPFEC_set_lobby_type)                \
	f(eMPFEC_serverlist_updateScroll)       \
	f(eMPFEC_serverlist_refresh)            \
	f(eMPFEC_serverlist_cancel)             \
	f(eMPFEC_serverlist_join)               \
	f(eMPFEC_serverlist_spectate)						\
	f(eMPFEC_serverlist_sort)               \
	f(eMPFEC_serverlist_filter)             \
	f(eMPFEC_serverlist_filter_reset)       \
	f(eMPFEC_serverlist_set_display_type)   \
	f(eMPFEC_serverlist_select)             \
	f(eMPFEC_serverlist_add_favourite)      \
	f(eMPFEC_serverlist_info)               \
	f(eMPFEC_serverlist_info_close)         \
	f(eMPFEC_serverlist_remove_favourite)   \
	f(eMPFEC_leaderboard_move)              \
	f(eMPFEC_leaderboard_change)            \
	f(eMPFEC_leaderboard_set_size)          \
	f(eMPFEC_leaderboard_move_to_user)      \
	f(eMPFEC_leaderboard_move_to_top)       \
	f(eMPFEC_leaderboard_toggle_friends)    \
	f(eMPFEC_leaderboard_gamercard)         \
	f(eMPFEC_leaderboard_highlighted_row)   \
	f(eMPFEC_leaderboard_popup)										 \
	f(eMPFEC_scoreboard_pressed_player)     \
	f(eMPFEC_scoreboard_selected_player)    \
	f(eMPFEC_scoreboard_gamercard)          \
	f(eMPFEC_scoreboard_mute)               \
	f(eMPFEC_scoreboard_kick)               \
	f(eMPFEC_scoreboard_automute_toggle)    \
	f(eMPFEC_equipment_popup_opened)        \
	f(eMPFEC_equipment_popup_closed)        \
	f(eMPFEC_equipment_heavy_arms_select)   \
	f(eMPFEC_equipment_clear_category_new)  \
	f(eMPFEC_equipment_clear_item_new)      \
	f(eMPFEC_equipment_highlighted_pack)    \
	f(eMPFEC_equipment_unlock_pack)         \
	f(eMPFEC_equipment_highlighted_list_item)  \
	f(eMPFEC_equipment_highlighted_item)       \
	f(eMPFEC_equipment_unlock_item)            \
	f(eMPFEC_equipment_rename_pack)            \
	f(eMPFEC_equipment_set_pack_default)       \
	f(eMPFEC_equipment_set_pack)               \
	f(eMPFEC_equipment_set_customize_category) \
	f(eMPFEC_equipment_set_customize_Nth)          \
	f(eMPFEC_equipment_save_customize)             \
	f(eMPFEC_equipment_save_customize_attachments) \
	f(eMPFEC_equipment_customize_accept)           \
	f(eMPFEC_equipment_get_attachments)            \
	f(eMPFEC_equipment_customise)                  \
	f(eMPFEC_playlist_unlock)                      \
	f(eMPFEC_variant_unlock)                       \
	f(eMPFEC_unlock_sound)                         \
	f(eMPFEC_dogtag_menu_dogtag_loaded)            \
	f(eMPFEC_dogtag_highlighted)                   \
	f(eMPFEC_dogtag_selected)                      \
	f(eMPFEC_dogtag_special_toggle)								 \
	f(eMPFEC_lobby_vote)                           \
	f(eMPFEC_lobby_unselected_playerlist)          \
	f(eMPFEC_lobby_selected_player)                \
	f(eMPFEC_lobby_pressed_player)                 \
	f(eMPFEC_lobby_gamercard)                      \
	f(eMPFEC_lobby_mute)                           \
	f(eMPFEC_lobby_automute_toggle)                \
	f(eMPFEC_lobby_invite)                         \
	f(eMPFEC_lobby_private_game)                   \
	f(eMPFEC_lobby_changemap)                      \
	f(eMPFEC_lobby_changegamemode)                 \
	f(eMPFEC_lobby_changevariant)                  \
	f(eMPFEC_lobby_startgame)                      \
	f(eMPFEC_lobby_gamemode_option)                \
	f(eMPFEC_lobby_chat_message)                   \
	f(eMPFEC_lobby_cycle_map)                      \
	f(eMPFEC_lobby_kick)                           \
	f(eMPFEC_lobby_add_friend)                     \
	f(eMPFEC_lobby_toggle_spectators)              \
	f(eMPFEC_squadlist_invite)                     \
	f(eMPFEC_invite)                               \
	f(eMPFEC_online_show_party_games)              \
	f(eMPFEC_challenge_popup_open)                 \
	f(eMPFEC_mp_load_epd)                          \
	f(eMPFEC_find_game)                            \
	f(eMPFEC_mp_reincarnate)                       \
	f(eMPFEC_mp_highlight_map)                     \
	f(eMPFEC_mp_set_team)                          \
	f(eMPFEC_mp_switch_team)                       \
	f(eMPFEC_mp_download_dlc)                      \
	f(eMPFEC_mp_presale)                           \
	f(eMPFEC_mp_gotomycrysis)                      \
	f(eMPFEC_mp_switchuser)                        \
	f(eMPFEC_mp_mysignup)                          \
	f(eMPFEC_mp_enter_spectator)                   \
	f(eMPFEC_mp_leave_spectator)                   \
	f(eMPFEC_endgame_start)                        \
	f(eMPFEC_endgame_progress)                     \
	f(eMPFEC_endgame_stop)                         \
	f(eMPFEC_endgame_level)                        \
	f(eMPFEC_mp_gamelobby_open_buttons)            \
	f(eMPFEC_mp_gamelobby_close_buttons)           \
	f(eMPFEC_mp_level_list_open)                   \
	f(eMPFEC_mp_level_list_close)                  \
	f(eMPFEC_mp_gamemode_list_open)                \
	f(eMPFEC_mp_gamemode_list_close)               \
	f(eMPFEC_mp_variant_list_open)                 \
	f(eMPFEC_mp_variant_list_close)                \
	f(eMPFEC_continue_next_screen)                 \
	f(eMPFEC_goto_player_profile)									 \
	f(eMPFEC_goto_player_profile_local_player)		 \
	f(eMPFEC_goto_service_record_compare)					 \
	f(eMPFEC_mp_quickmatch_start)										\
	f(eMPFEC_pii_accept_tooltip)										\
	f(eMPFEC_pii_decline_tooltip)										\
	f(eMPFEC_pii_no_tooltip)										\

AUTOENUM_BUILDENUMWITHTYPE(EMPMenuCommand, MPMenuCommandList);

	enum EMPMenuOnLoadingComplete
	{
		eMPMOLC_uninitialised = 0,
		eMPMOLC_initial_team,
		eMPMOLC_initial_loadout,
		eMPMOLC_skip_loadout,
		eMPMOLC_delay_loadout,
		eMPMOLC_disconnected,
		eMPMOLC_cable_unplugged,
	};

	//We can experience lock contention during level loading, some information from the Lobby needs to be cached so we don't stall
	struct SCachedMultiplayerLoadingInfo
	{
		CryFixedStringT<DISPLAY_NAME_LENGTH> m_playerNameString;
		CryFixedStringT<CGameLobby::SESSION_NAME_LENGTH> m_currentSessionName;
		char m_motd[DETAILED_SESSION_INFO_MOTD_SIZE];	//Message of the day
		char m_url[DETAILED_SESSION_INFO_URL_SIZE];
	};

public:
	CMPMenuHub();
	~CMPMenuHub();

	// IHUDWarningsListener
	virtual bool OnWarningReturn(THUDWarningId id, const char* returnValue);
	virtual void OnWarningRemoved(THUDWarningId id);
	// ~IHUDWarningsListener

	// IHUDEventListener
	virtual void OnHUDEvent(const SHUDEvent& event);
	// ~IHUDEventListener

	// IGameLobbyEventListener
	virtual void InsertedUser(CryUserID userId, const char *userName) {} 
	virtual void SessionChanged(const CrySessionHandle inOldSession, const CrySessionHandle inNewSession);
	// ~IGameLobbyEventListener

	void InitFrontEndMenu();
	void DestroyFrontEndMenu();
	void InitIngameMenu();
	void DestroyIngameMenu();
	void InitMenuShared();

	bool HandleCommand(const char* pCommand, const char* pArgs, void* pUserData);
	bool HandleCommand(EMPMenuCommand command, const char* pArgs, void* pUserData);

	void AddServer(CUIServerList::EServerListDisplayType serverType, const CUIServerList::SServerInfo &serverInfo);
	void ServerRequiresPassword(CrySessionID sessionId);

	bool HandleScreenBack(const EFlashFrontEndScreens currentScreen);
	void EnterScreen(const CFlashFrontEnd::EFlashMenus menu, const EFlashFrontEndScreens screen, bool goingForward);
	void LeaveScreen(const CFlashFrontEnd::EFlashMenus menu, const EFlashFrontEndScreens screen, const EFlashFrontEndScreens nextScreen, bool goingBack, bool closing);

	void Update(float frameTime);

	void StartSearching(CUIServerList::EServerListDisplayType searchType);
	void SearchComplete(CUIServerList::EServerListDisplayType searchType);
  void StopServerListUpdate();

	void ShowLoadingDialog(const char *dialogName, const char *param = NULL);
	void HideLoadingDialog(const char *dialogName);
	bool IsLoadingDialogVisible() { return m_bLoadingDialog; }

	// connection
	void Disconnected(int value);
	void ConnectionFailed();

	void UpdateNatType(const char* natType);

	CUIServerList* GetServerListUI() const { return m_pServerList; }
	CUIScoreboard *GetScoreboardUI() const { return m_pScoreboard; }
	CUILeaderboards *GetLeaderboardUI() const { return m_pLeaderboards; }

#if USE_SERVER_IMAGE_CACHE
	CServerImageCache *GetServerImageCache() const { return m_pServerImageCache; }
#endif

	void SetFlashPlayer(IFlashPlayer *player);

	void OnLoadingStart();
	void OnLoadingFinished(const bool intoGame);
	void OnLoadingError(ILevelInfo *pLevel, const char *error);
	void ClearLoadingScreen();
	void ClearEquipmentScreen();

	void OnLocalPlayerChangedTeam(int newTeamId);

	void SetShowHostMigrationFailWarningWhenCan(bool show) { m_bShowHostMigrationFailWarningWhenCan = show; }

	bool ShouldShowBackOnEquipmentScreen() const;
	bool IsPreGameDone() const { return (m_preGameState == ePGS_Done); }
	void ForceCompletePreGame() { m_preGameState = ePGS_Done; }

	void EnterPreGameStateShowingEquipmentScreen(); 

	// ISquadEventListener
	virtual void AddedSquaddie(CryUserID userId);
	virtual void RemovedSquaddie(CryUserID userId);
	virtual void UpdatedSquaddie(CryUserID userId) { }
	virtual void SquadLeaderChanged(CryUserID oldLeaderId, CryUserID newLeaderId);
	virtual void SquadNameChanged(const char *pInNewName) { }
	virtual void SquadEvent(ISquadEventListener::ESquadEventType eventType);
	// ~ISquadEventListener

	void SetConnectionFailed(bool yesNo) { m_connectionFailed = yesNo; }
	bool HasConnectionFailed() { return m_connectionFailed; }

	void GoToCurrentLobbyServiceScreen();
	const char* GetCurrentLobbyServiceScreen() const;

	const char* GetBackgroundLoadingImage(CryFixedStringT<128> *outBgLoadImg);
	void SetupUnlockTokenDisplay(const char* displayPath, EUnlockType unlockType);

	void PartyUpdate(int members);

	static CMPMenuHub* GetMPMenuHub();
	CMPLoadingHints *GetLoadingHints() { return &m_loadingHints; }

	void RegisterForHUDEvents();
	void UnregisterForHUDEvents();

	const char* GetLoadingHintForGameMode();
	const char* GetBGImageForGameMode() const;
	void GetGeneralLoadingHint(CryFixedStringT<64> &hintStr);

#if !defined(_RELEASE)
	void DoMigration_Debug(bool init) { init ? InitHostMigration() : FinishHostMigration(); }
#endif

#if INCLUDE_DEDICATED_LEADERBOARDS
	void ClearDelaySessionLeave();
	bool IsDelayingSessionLeave();
	void DoDelayedSessionLeave();
#endif

	void GetGameModeRules(const char* currentGameModeName, CMPLoadingHints::TGameModeRules &gameModeRules);

	inline const SCachedMultiplayerLoadingInfo& GetCachedLoadingInfo() const {return m_cachedMPLoadingInfo;}
	void CacheLoadingInfo();

	void MutePlayer(int channelId);
	void SetupMuteButtons(CryUserID userId, bool bAddPopUpEntry=false, const char* szAction="", const char* szParam="");

	void OnGameSessionAction();

	void GoToPlayerProfileScreen(const CryUserID & userID, const CryFixedStringT<CRYLOBBY_USER_NAME_LENGTH> & name, const CDogtag::STagInfo &dogtagInfo);
	void GoToPlayerProfileScreenLocalPlayer(const CryFixedStringT<CRYLOBBY_USER_NAME_LENGTH> & name);
	void SetFriendsPopUpProfileTriggered(bool value) {m_bFriendsPopUpProfileTriggered = value;}
	ILINE bool IsLocalPlayerProfile() const {return m_localPlayerProfile;}
	ILINE bool GetServiceRecordStartComparing() const {return m_bServiceRecordStartComparing;}
	ILINE void SetServiceRecordStartComparing(bool value) {m_bServiceRecordStartComparing = value;}
	ILINE CryUserID GetPlayerProfileUserID() const {return m_playerProfileUserID;}
	ILINE const CDogtag::STagInfo & GetPlayerProfileDogtag() const {return m_playerProfileDogtagInfo;}
	ILINE const CryFixedStringT<CRYLOBBY_USER_NAME_LENGTH> & GetPlayerProfileDisplayName() const {return m_playerProfileName;}

	void SetMustRefreshChallenges (bool value) {m_bMustRefreshChallenges = value;}
	bool GetMustRefreshChallenges () const {return m_bMustRefreshChallenges;}

	void ClearLoadingDialogs();

private:
	enum ePreGameState
	{
		ePGS_Done,


		ePGS_PickingTeam,
		ePGS_ShowingEquipmentScreen,
		ePGS_SentLoadout,
	};

  void JoinServer(int serverIdx, bool joinAsSpectator);
	void SetupAutoMuteButton();
	void SetupJoinPartyGameButton();
	void SetupInviteButton();
	void SetupKickTooltip(CryUserID userId);
	void UpdateAutoMute();

	// Host Migration
	void UpdateHostMigrationState();
	void InitHostMigration();
	void FinishHostMigration();

	void UpdateOnlineScreen(const EFlashFrontEndScreens screen);
	const char* GetDefaultLevelName(const char *gamemode);

	void RegisterCommand(EMPMenuCommand command, const char *name);
	const EMPMenuCommand GetCommand(const char *name) const;

	void ShowLocalDogtag();
	bool ShowDogtagForScreen(const CFlashFrontEnd::EFlashMenus menu, const EFlashFrontEndScreens screen) const;
	void ShowDownloadDLCScreen();

	void CommonSelectItem(int itemId, CEquipmentLoadout *pEquipmentLoadout, CPadButtonsDisplay *pPadButtonDisplay);
	void ParseLobbyChannelAndId(const char* szParseString, int &outChannelId, ELobbyEntryType &outEntryType) const;
	void GameLobbySelectPlayer(const char* szArgs);
	void SkipToAvailableLevel( int direction, bool checkAllPlayers );

private:

	void RequestChangeSpectateMode(bool spectate);

	typedef std::map<uint32, EMPMenuCommand> TMPCommandMap;

	SCachedMultiplayerLoadingInfo m_cachedMPLoadingInfo;

	CryUserID m_playerProfileUserID;

	CDogtag::STagInfo m_localDogTagInfo;
	CDogTagFlashObject m_dogTagFlash;

	TMPCommandMap m_commands;
	EFlashFrontEndScreens m_currentScreen;

	CMPLoadingHints m_loadingHints;
	CryFixedStringT<32>	m_lobbyChangeMapName;
#if defined(XENON) || defined(PS3)
	wstring m_equipmentRenameTitle;
#endif

	// FrontEnd only classes
	CUIServerList*     m_pServerList;
	CUILeaderboards*   m_pLeaderboards;
	CUIScoreboard*     m_pScoreboard;

#if USE_SERVER_IMAGE_CACHE
	CServerImageCache* m_pServerImageCache;
#endif

	ePreGameState m_preGameState;

	EMPMenuOnLoadingComplete m_onLoadingComplete;

	CAudioSignalPlayer m_endgameLevelUpSignal;
	CAudioSignalPlayer m_endgameLoopSignal;

	CDogtag::STagInfo m_playerProfileDogtagInfo;

	CryFixedStringT<CRYLOBBY_USER_NAME_LENGTH> m_playerProfileName;

	int m_cachedCycleDir;

#if INCLUDE_DEDICATED_LEADERBOARDS
	float m_delaySessionLeaveTimer;
#endif
	bool m_bHostMigrating;
	bool m_bShowHostMigrationFailWarningWhenCan;
	bool m_doDefferedHostMigrationInit;
	bool m_doDefferedHostMigrationFinish;
	bool m_shouldShowDogtag;
	bool m_showingLocalDogtag;
	bool m_bLoadingDialog;
	bool m_showStrictNatWarning;
	bool m_hasSetBetweenRoundsEquipment;
	bool m_connectionFailed;
	bool m_bUnlockedLoadoutItem;
	bool m_bFriendsPopUpProfileTriggered;
	bool m_localPlayerProfile;
	bool m_bServiceRecordStartComparing;
	bool m_bMustRefreshChallenges;
	bool m_bShowingInviteFriendsButton;

	IFlashPlayer *m_pFlashUI;
};
#endif /*__MP_MENU_HUB_H__*/
