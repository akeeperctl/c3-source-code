#ifndef __MENUS_QUICK_SQUAD_POPUP_H__
#define __MENUS_QUICK_SQUAD_POPUP_H__

#include "FrontEnd/WarningsManager.h"
#include "FrontEnd/FrontEndPopUpMenu.h"
#include "Network/FriendManager/GameFriendData.h"
#include "Network/FriendManager/GameFriendsMgr.h"
#include "Network/FriendManager/IGameFriendsEventListener.h"
#include "Network/RecentPlayers/IRecentPlayersMgrEventListener.h"
#include "Network/Squad/ISquadEventListener.h"
#include "Network/RecentPlayers/RecentPlayersMgr.h"
#include "HUD/ControllerButtons.h"
#include "StringUtils.h"

//--------------------------------------------------------------------------------------------------------------

struct IFlashVariableObject;


#define FM_QUICKSQUAD_POPUP_NUM_BUTTONS 6

//---------------------------------------------------------------------------

class CQuickSquadPopUp : public ICustomWarningPopUp
                       , public IGameWarningsListener
                       , public IGameFriendsEventListener
											 , public IRecentPlayersMgrEventListener
											 , public ISquadEventListener
{
private:

	enum EQSFriendGroup	// Matches flash
	{
		eQSFG_Unknown=-1,
		eQSFG_Squad = 0,
		eQSFG_Party,
		eQSFG_OnlineTitle,
		eQSFG_Online,
		eQSFG_FriendRequestsOld,
		eQSFG_Offline,
		eQSFG_SearchResults,
		eQSFG_SquadInvites,
		eQSFG_SquadRequests,
		eQSFG_FriendRequests,
		eQSFG_GameInvites,
		eQSFG_RecentPlayers,
		eQSFG_Num,	// Keep last
	};

	enum EQSFriendState	// Matches flash frame
	{
		eQSFS_Online = 1,
		eQSFS_Offline,
		eQSFS_InSquad,
		eQSFS_Self,
		eQSFS_Unknown,	// Used for search results & invites if state isn't known
	};

	enum EQSDisplayState
	{
		eQSDS_Friends = 0,
		eQSDS_Searching,
		eQSDS_SearchResults,
		eQSDS_Invites,
		eQSDS_RecentPlayers,
	};

public:
	CQuickSquadPopUp();
	~CQuickSquadPopUp();

	// ICustomWarningPopUp
	virtual void InitFromXml(const IItemParamsNode* pXMLParams);
	virtual const char* GetName() { return GetQuickSquadPopUpName(); } // Unique name used to identify it
	virtual const char* GetFlashPath() { return m_flashPath.c_str(); }
	virtual THUDWarningId GetID() { return m_id; }

	virtual bool AddWarningPopUp();
	virtual void RemoveWarningPopUp();
	virtual void InitWarningPopUp();
	virtual void Update(float frameTime);

	virtual void OnCommand(const char* pCommand, const char* pArgs);
	virtual bool OnInputEvent(const SInputEvent &rInputEvent);
	virtual bool OnInputEventUI(const SInputEvent &rInputEvent) { return false; }
	virtual bool OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent);
	virtual void OnControlSchemeChanged(const EControlScheme curControlScheme);
	
	virtual IFlashPlayer* GetFlashPlayer() { return m_pFlashPlayer; }
	// ~ICustomWarningPopUp

	// IHUDWarningsListener
	virtual bool OnWarningReturn(THUDWarningId id, const char* returnValue);
	virtual void OnWarningRemoved(THUDWarningId id){}
	// ~IHUDWarningsListener

	// IGameFriendsEventListener
	virtual void UpdatedFriendsList();
	virtual void UpdatedFriendsPlaygroupDetails();
	virtual void FriendEvent(EFriendListenerEvent frientEvent);
	virtual void StartSearching(const char *pSearchString);
	virtual void FinishedSearching();
	// ~IGameFriendsEventListener

	// IRecentPlayersMgrEventListener
	virtual void UpdatedRecentPlayers();
	// ~IRecentPlayersMgrEventListener


	// ISquadEventListener
	virtual void AddedSquaddie(CryUserID userId) { }
	virtual void RemovedSquaddie(CryUserID userId) { }
	virtual void UpdatedSquaddie(CryUserID userId)  { }
	virtual void SquadLeaderChanged(CryUserID oldLeaderId, CryUserID newLeaderId) { }
	virtual void SquadNameChanged(const char *pInNewName);
	virtual void SquadEvent(ISquadEventListener::ESquadEventType eventType);
	// ~ISquadEventListener

	static const char* GetQuickSquadPopUpName() { return "QuickSquadPopUp"; }

private :
	void Init(IFlashPlayer* pFlashPlayer);
	void PreDelete();

	void RequestUpdateNextFrame();

	void UpdatePadButtonsDisplay();

	void CreatePopUpEntry(const char* pCaption, const char* pAction, const char* pParam, bool bDisabled = false, bool bSpinner = false);
	void UpdatePopUpMenu();
	void OpenPopUpMenu();

	void CloseMe();

	void SetRichPresence(const SGameFriendData *pData, wstring& outDescription);
	void UpdateSquadNameInFlash(const char *inSquadName);
	void UpdateSquadOpenStateInFlash();
	void UpdateSquadName(const char *inSquadName);

	void UpdateDisplay();
	void UpdateSearching();
	void UpdateSearchResults();
	void UpdateInvites();
	void UpdateRecentPlayers();
	void UpdateFriendsDisplay();
	EQSFriendState GetFriendState(const SGameFriendData &pMate);
	void AddFriendObject(const SGameFriendData &pMate, CQuickSquadPopUp::EQSFriendGroup defaultGroup);
	void AddRecentPlayer(const CRecentPlayersMgr::SRecentPlayerData *pInRecentPlayerData);

	void RequestPlaygroupStatus();
	CryUserID GetCurrentlySelectedPlayerId();
	static void PlaygroupStatusCallback(CryLobbyTaskID taskID, ECryLobbyError error, SPlaygroupSearchDetails *pResults, int numResults, void *pArg);

private:

#if FE_POPUPMENU_ENABLED
	CFrontEndPopUpMenu		m_popUpMenu;
#endif

	CryFixedStringT<64>   m_flashPath;
	IFlashPlayer*         m_pFlashPlayer;

	THUDWarningId					m_id;
	uint8									m_lastNumInvites;

	float									m_timeTillNextRequestSquadDetails;

	EQSDisplayState       m_displayState;
	bool                  m_bCloseNextFrame;
	bool                  m_bUpdateNextFrame;
	bool                  m_bFriendMgrEnabled;
	bool									m_bButtonSelected;

	CControllerButtons      m_iconTabPrev;
	CControllerButtons      m_iconTabNext;

	CryFixedStringT<CRYLOBBY_USER_NAME_LENGTH> m_searchString;

	TGameFriendId              m_currentSelectedFriendId;
	EQSFriendGroup						 m_currentSelectedGroup;

	IFlashVariableObject*      m_pFriendsArrays[eQSFG_Num];
	IFlashVariableObject*      m_pSearchResultsArr;
	IFlashVariableObject*      m_pSpinner;
	IFlashVariableObject*      m_pRoot;

	CryUserID m_playgroupStatusRequestedId;
	CryLobbyTaskID m_playgroupStatusTaskId;
};

//--------------------------------------------------------------------------------------------------------------

#endif //__MENUS_QUICK_SQUAD_POPUP_H__
