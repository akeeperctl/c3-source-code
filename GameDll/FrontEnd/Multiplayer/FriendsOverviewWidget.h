#ifndef __FRIENDSINFO__
#define __FRIENDSINFO__

//---------------------------------------------------------------------------

#include "Network/GameNetworkDefines.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/MenuData.h"
#include "Network/FriendManager/IGameFriendsEventListener.h"
#include "Network/Squad/ISquadEventListener.h"
#include "Network/Squad/SquadManager.h"
#include "HUD/ControllerButtons.h"


//---------------------------------------------------------------------------

struct IFlashPlayer;
struct IFlashVariableObject;

//---------------------------------------------------------------------------

class CFriendsOverviewWidget : public IGameFriendsEventListener, public ISquadEventListener
{
public:
	CFriendsOverviewWidget();
	~CFriendsOverviewWidget();

	void Init(IFlashPlayer* pFrontend, CFlashFrontEnd::EFlashMenus menu, const EControlScheme controlScheme);
	void PreDelete();
	void Update(const float frameTime);

	void EnterScreen(const CFlashFrontEnd::EFlashMenus menu, const EFlashFrontEndScreens screen);
	void LeaveScreen(const CFlashFrontEnd::EFlashMenus menu, const EFlashFrontEndScreens screen);

	const bool IsValidOnMenu(CFlashFrontEnd::EFlashMenus menu);
	const bool IsValidOnScreen(const CFlashFrontEnd::EFlashMenus menu, EFlashFrontEndScreens screen);

	void OnControlSchemeChanged(const EControlScheme controlScheme);

	void OnDisableMenuButtons (bool disabled);

	// IGameFriendsEventListener
	virtual void UpdatedFriendsList();
	virtual void UpdatedFriendsPlaygroupDetails() { }
	virtual void FriendEvent(EFriendListenerEvent frientEvent) { }
	virtual void StartSearching(const char *pSearchString) { }
	virtual void FinishedSearching() { }
	// ~IGameFriendsEventListener

	// ISquadEventListener
	virtual void AddedSquaddie(CryUserID userId);
	virtual void RemovedSquaddie(CryUserID userId);
	virtual void UpdatedSquaddie(CryUserID userId);
	virtual void SquadLeaderChanged(CryUserID oldLeaderId, CryUserID newLeaderId);
	virtual void SquadNameChanged(const char *pInNewName);
	virtual void SquadEvent(ISquadEventListener::ESquadEventType eventType);
	// ~ISquadEventListener

private :

	void UpdateData();
	void UpdateDisplay();

	IFlashVariableObject* m_pRootMC;
	IFlashVariableObject* m_pOnlineCountsRoot;
	IFlashVariableObject* m_pNumInvitesText;
	IFlashVariableObject* m_pNumSquaddiesText;
	IFlashVariableObject* m_pNumFriendsOnlineText;
	IFlashVariableObject* m_pPlayerSquadText;
	IFlashVariableObject* m_pOnlineText;
	IFlashVariableObject* m_pSquadText;
	IFlashVariableObject* m_pOpenText;
	IFlashVariableObject* m_pOfflineText;

	CControllerButtons m_controllerButtons;

	int32 m_numFriendsOnline;
	int32 m_numInvites;
	int32 m_numSquaddies;
	
	CSquadManager::ESquadStatus m_squadStatus;
	CryUserID m_squadLeaderUserId;
	CryFixedStringT<IC3_PLAYGROUP_MAX_ATTRIBUTE_LENGTH> m_squadName;

	bool m_initialised;
	bool m_shown;
	bool m_online;
	bool m_inSquad;
	bool m_updateDataNextFrame;
};


//---------------------------------------------------------------------------

#endif // __FRIENDSINFO__
