#include "StdAfx.h"

#include "FriendsOverviewWidget.h"
#include "IFlashPlayer.h"
#include "FrontEnd/FrontEndDefines.h"
#include "Network/FriendManager/GameFriendsMgr.h"
#include "HUD/ControllerButtons.h"
#include "HUD/HUDUtils.h"

//---------------------------------------------------------------------------

CFriendsOverviewWidget::CFriendsOverviewWidget()
: m_pRootMC(NULL)
, m_pOnlineCountsRoot(NULL)
, m_pNumInvitesText(NULL)
, m_pNumSquaddiesText(NULL)
, m_pNumFriendsOnlineText(NULL)
, m_pPlayerSquadText(NULL)
, m_pOnlineText(NULL)
, m_pSquadText(NULL)
, m_pOpenText(NULL)
, m_pOfflineText(NULL)
, m_numFriendsOnline(-1)
, m_numInvites(-1)
, m_numSquaddies(-1)
, m_squadStatus(CSquadManager::eSS_Unknown)
, m_squadLeaderUserId(CryUserInvalidID)
, m_initialised(false)
, m_shown(false)
, m_online(false)
, m_inSquad(false)
, m_updateDataNextFrame(false)
{
	//...
}

CFriendsOverviewWidget::~CFriendsOverviewWidget()
{
	assert(!m_pRootMC);
}

void CFriendsOverviewWidget::Init(IFlashPlayer* pFrontend, CFlashFrontEnd::EFlashMenus menu, const EControlScheme controlScheme)
{
	if( IsValidOnMenu(menu) )
	{
		FE_FLASHVAROBJ_REG( pFrontend, "Root.PCInvite", m_pRootMC);
		
		FE_FLASHVAROBJ_REG( pFrontend, "_root.Root.PCInvite.OnlineCounts", m_pOnlineCountsRoot);

		// COMMON
		FE_FLASHVAROBJ_REG( pFrontend, "_root.Root.PCInvite.OnlineCounts.Invites.numInvites", m_pNumInvitesText);
		FE_FLASHVAROBJ_REG( pFrontend, "_root.Root.PCInvite.PlayerSquadText", m_pPlayerSquadText);
		FE_FLASHVAROBJ_REG( pFrontend, "_root.Root.PCInvite.OpenText", m_pOpenText);
		FE_FLASHVAROBJ_REG( pFrontend, "_root.Root.PCInvite.OfflineText", m_pOfflineText);

		// Need to change frames to get these vars

		// JUST ONLINE
		m_pOnlineCountsRoot->GotoAndStop("NoSquad");
		FE_FLASHVAROBJ_REG( pFrontend, "_root.Root.PCInvite.OnlineCounts.OnlineText", m_pOnlineText)
		FE_FLASHVAROBJ_REG( pFrontend, "_root.Root.PCInvite.OnlineCounts.Friends.numOnline", m_pNumFriendsOnlineText);
		
		// IN A SQUAD
		m_pOnlineCountsRoot->GotoAndStop("InSquad");
		FE_FLASHVAROBJ_REG( pFrontend, "_root.Root.PCInvite.OnlineCounts.SquadText", m_pSquadText);
		FE_FLASHVAROBJ_REG( pFrontend, "_root.Root.PCInvite.OnlineCounts.Squaddies.numSquaddies", m_pNumSquaddiesText);

		m_initialised = true;
		m_online = false;
		SFlashDisplayInfo di;
		di.SetAlpha(100);
		m_pRootMC->SetDisplayInfo(di);
		m_pRootMC->SetVisible(false);
		m_shown = false;

		m_pRootMC->SetVisible(false);

		m_controllerButtons.SetAsset(pFrontend, "_root.Root.PCInvite.Icon");
#if (defined(_XBOX) || defined(_PS3))
		m_controllerButtons.SetMenuButton("select");
#else
		if (controlScheme == eControlScheme_Keyboard || controlScheme == eControlScheme_KeyboardMouse)
		{
			m_controllerButtons.SetMenuButton("clickable");
		}
		else
		{
			m_controllerButtons.SetMenuButton("select");
		}
#endif
		
		m_controllerButtons.SetControlFlags(CControllerButtons::eCF_None);	// show icon for both platforms
	}

	CGameFriendsMgr *pGameFriendsMgr = g_pGame->GetGameFriendsMgr();
	if(pGameFriendsMgr)
	{
		pGameFriendsMgr->RegisterGameFriendsEventListener(this);
	}

	CSquadManager *pSquadMgr = g_pGame->GetSquadManager();
	if(pSquadMgr)
	{
		pSquadMgr->RegisterSquadEventListener(this);
	}
}

void CFriendsOverviewWidget::PreDelete()
{
	FE_FLASHOBJ_SAFERELEASE(m_pRootMC);
	FE_FLASHOBJ_SAFERELEASE(m_pOnlineCountsRoot);
	FE_FLASHOBJ_SAFERELEASE(m_pNumInvitesText);
	FE_FLASHOBJ_SAFERELEASE(m_pNumSquaddiesText);
	FE_FLASHOBJ_SAFERELEASE(m_pNumFriendsOnlineText);
	FE_FLASHOBJ_SAFERELEASE(m_pPlayerSquadText);
	FE_FLASHOBJ_SAFERELEASE(m_pOpenText);
	FE_FLASHOBJ_SAFERELEASE(m_pOnlineText);
	FE_FLASHOBJ_SAFERELEASE(m_pSquadText);
	FE_FLASHOBJ_SAFERELEASE(m_pOfflineText);

	m_controllerButtons.ClearAsset();

	m_numFriendsOnline = -1;
	m_numInvites = -1;
	m_numSquaddies = -1;
	m_initialised = false;

	CGameFriendsMgr *pGameFriendsMgr = g_pGame->GetGameFriendsMgr();
	if (pGameFriendsMgr)
	{
		pGameFriendsMgr->UnregisterFriendsEventListener(this);
	}

	CSquadManager *pSquadMgr = g_pGame->GetSquadManager();
	if (pSquadMgr)
	{
		pSquadMgr->UnregisterSquadEventListener(this);
	}
}

void CFriendsOverviewWidget::Update(const float frameTime)
{
	if (m_updateDataNextFrame)
	{
		UpdateData();
	}
}

void CFriendsOverviewWidget::UpdateDisplay()
{
	if(m_initialised)
	{
		if (m_online)
		{
			m_pRootMC->GotoAndStop("online");
			int clampedNum;

			if (m_inSquad)
			{
				m_pOnlineCountsRoot->GotoAndStop("InSquad");

				CSquadManager *pSquadMgr = g_pGame->GetSquadManager();
				CRY_ASSERT(pSquadMgr);
				const SSessionNames *pSessionNames = pSquadMgr->GetSessionNames();
				const SSessionNames::SSessionName *pSessionName = pSessionNames->GetSessionNameByUserId(m_squadLeaderUserId);
				CryFixedStringT<DISPLAY_NAME_LENGTH> displayName;

				if (pSessionName)
				{
					pSessionName->GetDisplayName(displayName);
				}

				string localizedString = CHUDUtils::LocalizeString("@menu_friendsbar_squad_details", "%1", displayName.c_str());
				localizedString.replace("%1", m_squadName.c_str());
				m_pPlayerSquadText->SetText(localizedString.c_str());
				m_pSquadText->SetText(CHUDUtils::LocalizeString("@menu_friendsbar_squad_heading"));

				clampedNum = CLAMP(m_numSquaddies, 0, 99);
				m_pNumSquaddiesText->SetText(string().Format("%d", clampedNum).c_str());

				const char *squadStatusStr = NULL;

				switch(m_squadStatus)
				{
					case CSquadManager::eSS_Unknown:
						squadStatusStr = CHUDUtils::LocalizeString("@menu_friendsbar_squad_status_unknown");
						break;
					case CSquadManager::eSS_Idle:
						squadStatusStr = CHUDUtils::LocalizeString("@menu_friendsbar_squad_status_idle"); 
						break;
					case CSquadManager::eSS_InLobby:
						squadStatusStr = CHUDUtils::LocalizeString("@menu_friendsbar_squad_status_in_lobby");
						break;
					case CSquadManager::eSS_InGame:
						squadStatusStr = CHUDUtils::LocalizeString("@menu_friendsbar_squad_status_in_game");
						break;
					case CSquadManager::eSS_MatchMaking:
						squadStatusStr = CHUDUtils::LocalizeString("@menu_friendsbar_squad_status_matchmaking");
						break;
				}

				m_pOfflineText->SetText(squadStatusStr);
			}
			else
			{
				m_pOnlineCountsRoot->GotoAndStop("NoSquad");

				m_pPlayerSquadText->SetText(CHUDUtils::LocalizeString("@menu_friendsbar_play_with_friends"));
				m_pOnlineText->SetText(CHUDUtils::LocalizeString("@menu_friendsbar_online_heading"));
				
				m_pNumFriendsOnlineText->SetText(string().Format("%d", m_numFriendsOnline).c_str()); // does this not need clamping?

				m_pOfflineText->SetText(" "); 
			}

			// Clamp numbers to 2 digits as that's all the UI can display
			clampedNum = CLAMP(m_numInvites, 0, 99);
			m_pNumInvitesText->SetText(string().Format("%d", clampedNum).c_str());

			m_pOpenText->SetText(CHUDUtils::LocalizeString("@menu_friendsbar_open_heading"));
		}
		else
		{
			m_pRootMC->GotoAndStop("offline");
		}
	}
}

void CFriendsOverviewWidget::EnterScreen(const CFlashFrontEnd::EFlashMenus menu, const EFlashFrontEndScreens screen)
{
	if(m_initialised)
	{
		const bool shouldBeOn = IsValidOnScreen(menu, screen) && !CErrorHandling::GetInstance()->HasFatalError();

		if(m_shown!=shouldBeOn)
		{
			m_shown = shouldBeOn;
			m_pRootMC->SetVisible(shouldBeOn && (g_pGameCVars->g_DisableMenuButtons == 0));

			UpdateData();
		}

		UpdateDisplay();
	}
}

void CFriendsOverviewWidget::LeaveScreen(const CFlashFrontEnd::EFlashMenus menu, const EFlashFrontEndScreens screen)
{
	if(m_initialised)
	{
		m_pRootMC->SetVisible(false);
		m_shown = false;
	}
}

void CFriendsOverviewWidget::UpdateData()
{
	bool bDataChanged = false;

	bool bOnline = false;
	int numFriendsOnline = 0, numInvites = 0, numSquaddies = 0;
	if (CGameFriendsMgr *pGameFriendMgr = g_pGame->GetGameFriendsMgr())
	{
		bOnline = pGameFriendMgr->IsEnabled();
		pGameFriendMgr->GetFriendsCounters(&numFriendsOnline, &numInvites, &numSquaddies);
	}

	bool bInSquad = false;
	CSquadManager::ESquadStatus squadStatus = CSquadManager::eSS_Unknown;
	CryUserID squadLeader = CryUserInvalidID;
	const char *squadName = NULL;

	if (CSquadManager *pSquadManager = g_pGame->GetSquadManager())
	{
		bInSquad = ((pSquadManager->InSquad()) && (numSquaddies > 1));
		squadStatus = pSquadManager->GetSquadStatus();
		squadLeader = pSquadManager->GetSquadLeader();
		squadName = pSquadManager->GetSquadName();
	}

	if( m_online != bOnline )
	{
		m_online = bOnline;
		bDataChanged = true;
	}

	if( m_numFriendsOnline != numFriendsOnline )
	{
		m_numFriendsOnline = numFriendsOnline;
		bDataChanged = true;
	}

	if( m_numInvites != numInvites )
	{
		m_numInvites = numInvites;
		bDataChanged = true;
	}

	if( m_numSquaddies != numSquaddies )
	{
		m_numSquaddies = numSquaddies;
		bDataChanged = true;
	}

	if (m_inSquad != bInSquad)
	{
		m_inSquad = bInSquad;
		bDataChanged = true;
	}

	if (squadStatus != m_squadStatus)
	{
		m_squadStatus = squadStatus;
		bDataChanged = true;
	}

	if (squadLeader != m_squadLeaderUserId)
	{
		m_squadLeaderUserId = squadLeader;
		bDataChanged = true;
	}

	if (m_squadName.compareNoCase(squadName))
	{
		m_squadName = squadName;
		bDataChanged = true;
	}


	if (bDataChanged)
	{
		UpdateDisplay();
	}
}

const bool CFriendsOverviewWidget::IsValidOnMenu(CFlashFrontEnd::EFlashMenus menu)
{
	switch( menu )
	{
	case CFlashFrontEnd::eFlM_Menu :
	case CFlashFrontEnd::eFlM_IngameMenu :
		return true;
	}

	return false;
}

const bool CFriendsOverviewWidget::IsValidOnScreen(const CFlashFrontEnd::EFlashMenus menu, EFlashFrontEndScreens screen)
{
	switch(screen)
	{
	case eFFES_play_online:
	case eFFES_play_lan:
	case eFFES_game_lobby:
	case eFFES_choose_playlist:
	case eFFES_choose_variant:
		return true;
	}

	bool bValidMainMenu = (screen == eFFES_main) && ((menu == CFlashFrontEnd::eFlM_IngameMenu) && gEnv->bMultiplayer/*|| (menu == CFlashFrontEnd::eFlM_Menu && !gEnv->bMultiplayer)*/ ); // SP support currently disabled
	if (bValidMainMenu)
	{
		return true;
	}

	return false;
}

void CFriendsOverviewWidget::OnControlSchemeChanged(const EControlScheme controlScheme)
{
	//CryLog("CFriendsOverviewWidget::OnControlSchemeChanged() controlScheme=%d", controlScheme);

#if !(defined(_XBOX) || defined(_PS3))
	if (controlScheme == eControlScheme_Keyboard || controlScheme == eControlScheme_KeyboardMouse)
	{
		m_controllerButtons.SetMenuButton("clickable");
	}
	else
	{
		m_controllerButtons.SetMenuButton("select");
	}
#endif
}

// IGameFriendsEventListener
void CFriendsOverviewWidget::UpdatedFriendsList()
{
	m_updateDataNextFrame = true;
}

// ISquadEventListener
void CFriendsOverviewWidget::AddedSquaddie(CryUserID userId)
{
	m_updateDataNextFrame = true;
}

// ISquadEventListener
void CFriendsOverviewWidget::RemovedSquaddie(CryUserID userId)
{
	m_updateDataNextFrame = true;
}

// ISquadEventListener
void CFriendsOverviewWidget::UpdatedSquaddie(CryUserID userId)
{
	m_updateDataNextFrame = true;
}

// ISquadEventListener
void CFriendsOverviewWidget::SquadLeaderChanged(CryUserID oldLeaderId, CryUserID newLeaderId)
{
	m_updateDataNextFrame = true;
}

// ISquadEventListener
void CFriendsOverviewWidget::SquadNameChanged(const char *pInNewName)
{
	m_updateDataNextFrame = true;
}

// ISquadEventListener
void CFriendsOverviewWidget::SquadEvent(ISquadEventListener::ESquadEventType eventType)
{
	m_updateDataNextFrame = true;
}

void CFriendsOverviewWidget::OnDisableMenuButtons( bool disabled )
{
	m_pRootMC->SetVisible(m_shown && !disabled);
}

//---------------------------------------------------------------------------
