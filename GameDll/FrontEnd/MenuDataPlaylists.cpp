#include "StdAfx.h"

#include "FrontEnd/MenuDataPlaylists.h"
#include "IFlashPlayer.h"
#include "IGameRulesSystem.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/FrontendUtils.h"
#include "PlayerProgression.h"
#include "Network/Squad/SquadManager.h"
#include "Network/Lobby/GameLobby.h"
#include "Network/Lobby/PlaylistActivityTracker.h"
#include "HUD/HUD.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDDefines.h"
#include "DLCManager.h"


//////////////////////////////////////////////////////////////////////////
namespace
{
	bool GetVariantDetails(const SPlaylist *pPlaylist, int variantId, int rank, int reincarnations, bool bHaveSquadMates, const char **ppOutLocalName, const char **ppOutTooltip, CryFixedStringT<128> *pOutUnlockString, bool *pOutDisabled, bool *pOutLocked)
	{
		CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager();
		const SGameVariant *pVariant = pPlaylistManager->GetVariant(variantId);
		if (pVariant)
		{
			if (pVariant->m_restrictRank)
			{
				if ((rank > pVariant->m_restrictRank) || (reincarnations > 0))
				{
					*pOutDisabled = true;
					*ppOutTooltip = CHUDUtils::LocalizeString("@ui_variant_restrict_rank", CryStringUtils::toString(pVariant->m_restrictRank) );
				}
			}

			if (pVariant->m_requireRank)
			{
				if ((rank < pVariant->m_requireRank) && (reincarnations == 0))
				{
					*pOutDisabled = true;
					*ppOutTooltip = CHUDUtils::LocalizeString("@ui_variant_require_rank", CryStringUtils::toString(pVariant->m_requireRank) );
				}
			}

			if (!pVariant->m_allowSquads)
			{
				if (bHaveSquadMates)
				{
					*pOutDisabled = true;
					*ppOutTooltip = CHUDUtils::LocalizeString("@ui_variant_restrict_squad");
				}
			}

			*pOutLocked = pPlaylistManager->HaveUnlockedPlaylistVariant(pPlaylist, variantId, pOutUnlockString)==false;
			*ppOutLocalName = pVariant->m_localName.c_str();

			return true;
		}
		return false;
	}
}

//////////////////////////////////////////////////////////////////////////

#define MENUDATA_PLAYLIST_STATE_UNLOCKED 1
#define MENUDATA_PLAYLIST_STATE_LOCKED 2

CMenuMPPlaylists::CMenuMPPlaylists()
{
}

CMenuMPPlaylists::~CMenuMPPlaylists()
{
}

void CMenuMPPlaylists::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		m_nextScreen = paramNode->getAttr("nextScreen");
		m_nextScreenIfNoVariantChoices = paramNode->getAttr("nextScreenIfNoVariantChoices");
	}
}

void CMenuMPPlaylists::Announce(IFlashPlayer* pPlayer)
{
	if (CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager())
	{
		const int num = pPlaylistManager->GetNumPlaylists();
		if (num>0)
		{
			CPlaylistActivityTracker* pPlaylistActivity = g_pGame->GetPlaylistActivityTracker();
			for (int i=0; i<num; ++i)
			{
				const SPlaylist *pPlaylist = pPlaylistManager->GetPlaylist(i);
				if (pPlaylist != NULL && pPlaylist->IsEnabled() && pPlaylist->IsSelectable() && !pPlaylist->IsHidden())
				{
					CryFixedStringT<128> unlockString;
					bool locked = pPlaylistManager->HaveUnlockedPlaylist(pPlaylist, &unlockString)==false;
					if (locked)
					{
						FrontEndUtils::AddLockedButton( pPlayer, pPlaylist->GetName(), unlockString.c_str(), "", "", "", "", "mp_playlist_highlight", i );
					}
					else
					{
						CryFixedStringT<64> activityString;
						uint32 nPlayers = 0, nGames = 0;
						
						int numAvailableVariants;
						int availableVariantId;
						GetAvailableVariants(pPlaylist, numAvailableVariants, availableVariantId);

						if (numAvailableVariants > 1)
						{
							//will display default zero activity if none found
							pPlaylistActivity->GetCachedActivity( pPlaylist->id, nPlayers, nGames );
							
							char zPlayers[10];
							char zGames[10];
							cry_sprintf( zPlayers, sizeof( zPlayers), "%d", nPlayers );
							cry_sprintf( zGames, sizeof( zGames), "%d", nGames );

							CryLog( "PlaylistActivity: playlist %s has %s players %s games", pPlaylist->GetName(), zPlayers, zGames );

							activityString = CHUDUtils::LocalizeString( "@ui_playlist_activity", zPlayers, zGames );
						} 
						else if (numAvailableVariants == 1)
						{
							//will display default zero activity if none found
							pPlaylistActivity->GetCachedActivity( pPlaylist->id, availableVariantId, nPlayers, nGames );

							char zPlayers[10];
							char zGames[10];
							cry_sprintf( zPlayers, sizeof( zPlayers), "%d", nPlayers );
							cry_sprintf( zGames, sizeof( zGames), "%d", nGames );

							CryLog( "PlaylistActivity: playlist %s with variant %d has %s players %s games", pPlaylist->GetName(), availableVariantId, zPlayers, zGames );
							
							activityString = CHUDUtils::LocalizeString( "@ui_playlist_activity", zPlayers, zGames );
						}
						
						FrontEndUtils::AddButton( pPlayer, pPlaylist->GetName(), activityString.c_str(), "mp_playlist_choose", i, false, "mp_playlist_highlight", i );
					}
				}
			}
		}
		else
		{
			CRY_ASSERT_MESSAGE(0, "No playlists found to display");
		}
	}
}

void CMenuMPPlaylists::OnCommand(const char* command, const char* param)
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (!command || !pFlashMenu)
		return;

	if (stricmp(command, "mp_playlist_choose")==0)
	{
		if (CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager())
		{
			if (pPlaylistManager->ChoosePlaylist(atoi(param)))
			{
				int numAvailableVariants;
				int availableVariantId;

				GetAvailableVariants(pPlaylistManager->GetCurrentPlaylist(), numAvailableVariants, availableVariantId);


				if (!m_nextScreenIfNoVariantChoices.empty() && (numAvailableVariants == 1) && pPlaylistManager->ChooseVariant(availableVariantId))
				{
					pFlashMenu->HandleFSCommand("find_game", "");	
					pFlashMenu->Execute(CFlashFrontEnd::eFECMD_goto, m_nextScreenIfNoVariantChoices.c_str());	
				}
				else
				{
					pFlashMenu->Execute(CFlashFrontEnd::eFECMD_goto, m_nextScreen.c_str());	
				}
			}
		}
	}
	else if (stricmp(command, "mp_playlist_highlight")==0)
	{
		if (CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager())
		{
			int playlistIdx = atoi(param);
			const SPlaylist *pPlaylist = pPlaylistManager->GetPlaylist(playlistIdx);

			IFlashPlayer *pFlashPlayer = pFlashMenu->GetFlash();

			IFlashVariableObject *pInfoPane = NULL;
			if (pFlashPlayer)
			{
				IFlashVariableObject * pRoot = NULL;
				if (pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, pRoot))
				{
					pRoot->GotoAndStop("Image");
					pRoot->Release();
				}

				if (pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_SET("InfoPane"), pInfoPane))
				{
					if (pPlaylist && pPlaylist->IsEnabled() && pPlaylistManager->HaveUnlockedPlaylist(pPlaylist)==false)
					{
						pInfoPane->GotoAndStop(MENUDATA_PLAYLIST_STATE_LOCKED);
					}
					else
					{
						pInfoPane->GotoAndStop(MENUDATA_PLAYLIST_STATE_UNLOCKED);
					}
	
					IFlashVariableObject *pNameText = NULL;
					if (pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_SET("InfoPane.Name.Text"), pNameText))
					{
						pNameText->SetText(pPlaylist ? pPlaylist->GetName() : "");
						pNameText->Release();
					}
	
					IFlashVariableObject *pDescriptionText = NULL;
					if (pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_SET("InfoPane.Description.Text"), pDescriptionText))
					{
						pDescriptionText->SetText(pPlaylist ? pPlaylist->GetDescription() : "");
						pDescriptionText->Release();
					}

					IFlashVariableObject * pImageLoader = NULL;
					if (pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_SET("InfoPane.Image.ImageLoader"), pImageLoader))
					{
						CryFixedStringT<64> path;
						path.Format("img://%s", (pPlaylist)? pPlaylist->rotExtInfo.imagePath.c_str() : "");
						pImageLoader->Invoke1("loadMovie", path.c_str());
						pImageLoader->Release();
					}
	
					pInfoPane->Release();
				}
			}

			if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
			{
				if (pPlaylist && pPlaylist->IsEnabled() && pPlaylist->RequiresUnlocking() && (pPlaylistManager->HaveUnlockedPlaylist(pPlaylist)==false))
				{
					pPadButtonDisplay->AddTemporaryButton("confirm","");
				}
				else
				{
					pPadButtonDisplay->RemoveTemporaryButton("confirm");
				}
			}
		}
	}
}

void CMenuMPPlaylists::GetAvailableVariants( const SPlaylist* pList, int &numAvailableVariants, int &availableVariantId )
{
	numAvailableVariants = 0;
	availableVariantId = -1;

	if (pList)
	{
		CryFixedStringT<32> variantName;
		int variantId = -1;

		CPlayerProgression*  pPlayerProgression = CPlayerProgression::GetInstance();
		const int  rank = (pPlayerProgression ? pPlayerProgression->GetData(EPP_DisplayRank) : 1);
		const int  reincarnation = (pPlayerProgression ? pPlayerProgression->GetData(EPP_Reincarnate) : 0);
		const bool bHaveSquadMates = g_pGame->GetSquadManager()->HaveSquadMates();

		const SPlaylistRotationExtension::TVariantsVec &supportedVariants = pList->GetSupportedVariants();
		const int numSupportedVariants = supportedVariants.size();

		for (int i = 0; i < numSupportedVariants; i++)
		{
			variantId = supportedVariants[i].m_id;

			bool bDisabled = false;
			bool bLocked = false;
			const char *pLocalName = "";
			const char *pTooltip = "";
			CryFixedStringT<128> unlockString;

			if (GetVariantDetails(pList, variantId, rank, reincarnation, bHaveSquadMates, &pLocalName, &pTooltip, &unlockString, &bDisabled, &bLocked))
			{
				if (!bDisabled)
				{
					numAvailableVariants ++;
					availableVariantId = variantId;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////

CMenuMPVariantList::CMenuMPVariantList()
{
}

CMenuMPVariantList::~CMenuMPVariantList()
{
}

void CMenuMPVariantList::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		m_nextScreen = paramNode->getAttr("nextScreen");
	}
}

void CMenuMPVariantList::Announce(IFlashPlayer* pPlayer)
{
	if (CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager())
	{
		if (const SPlaylist* pList = pPlaylistManager->GetCurrentPlaylist())
		{
			CryFixedStringT<32> variantName;
			int variantId = -1;

			CPlayerProgression*  pPlayerProgression = CPlayerProgression::GetInstance();
			const int  rank = (pPlayerProgression ? pPlayerProgression->GetData(EPP_DisplayRank) : 1);
			const int  reincarnation = (pPlayerProgression ? pPlayerProgression->GetData(EPP_Reincarnate) : 0);
			const bool bHaveSquadMates = g_pGame->GetSquadManager()->HaveSquadMates();

			const SPlaylistRotationExtension::TVariantsVec &supportedVariants = pList->GetSupportedVariants();
			const int numSupportedVariants = supportedVariants.size();

			CPlaylistActivityTracker* pPlaylistActivity = g_pGame->GetPlaylistActivityTracker();

			for (int i = 0; i < numSupportedVariants; i++)
			{
				variantId = supportedVariants[i].m_id;

				bool bDisabled = false;
				bool bLocked = false;
				const char *pLocalName = "";
				const char *pTooltip = "";
				CryFixedStringT<128> unlockString;

				if (GetVariantDetails(pList, variantId, rank, reincarnation, bHaveSquadMates, &pLocalName, &pTooltip, &unlockString, &bDisabled, &bLocked))
				{
					if (bLocked)
					{
						FrontEndUtils::AddLockedButton( pPlayer, pLocalName, unlockString.c_str(), "", "", "", "", "mp_variant_highlight", variantId );
					}
					else
					{
						CryFixedStringT<64> activityString;
						uint32 nPlayers = 0 , nGames = 0;

						pPlaylistActivity->GetCachedActivity( pList->id, variantId, nPlayers, nGames );

						char zPlayers[10];
						char zGames[10];
						cry_sprintf( zPlayers, sizeof( zPlayers), "%d", nPlayers );
						cry_sprintf( zGames, sizeof( zGames), "%d", nGames );

						activityString = CHUDUtils::LocalizeString( "@ui_playlist_activity", zPlayers, zGames );

						FrontEndUtils::AddButton( pPlayer, pLocalName, activityString.c_str(), "mp_variantlist_choose", variantId, bDisabled, "mp_variant_highlight", variantId );
						
					}

				}
			}
		}
		else
		{
			CryLog("  Error: couldn't find current playlist set");
		}
	}
}

void CMenuMPVariantList::OnCommand(const char* command, const char* param)
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (!command || !pFlashMenu)
		return;

	if (stricmp(command, "mp_variantlist_choose")==0)
	{
		if (CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager())
		{
			if (pPlaylistManager->ChooseVariant(atoi(param)))
			{
				pFlashMenu->HandleFSCommand("find_game", "");	
				pFlashMenu->Execute(CFlashFrontEnd::eFECMD_goto, m_nextScreen.c_str());	
			}
		}
	}
	else if (stricmp(command, "mp_variant_highlight")==0)
	{
		if (CPlaylistManager *pPlaylistManager = g_pGame->GetPlaylistManager())
		{
			int variantId = atoi(param);

			const SPlaylist* pPlaylist = pPlaylistManager->GetCurrentPlaylist();
			const SGameVariant* pVariant = pPlaylistManager->GetVariant(variantId);
			bool variantLocked = pVariant && pVariant->m_requiresUnlock && pPlaylist && pPlaylist->IsEnabled() && (pPlaylistManager->HaveUnlockedPlaylistVariant(pPlaylist, variantId)==false);

			IFlashPlayer *pFlashPlayer = pFlashMenu->GetFlash();

			IFlashVariableObject *pInfoPane = NULL;
			if (pFlashPlayer && pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_SET("InfoPane"), pInfoPane))
			{
				IFlashVariableObject * pRoot = NULL;
				if (pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, pRoot))
				{
					pRoot->GotoAndStop("Image");
					pRoot->Release();
				}

				if (variantLocked)
				{
					pInfoPane->GotoAndStop(MENUDATA_PLAYLIST_STATE_LOCKED);
				}
				else
				{
					pInfoPane->GotoAndStop(MENUDATA_PLAYLIST_STATE_UNLOCKED);
				}

				IFlashVariableObject *pNameText = NULL;
				if (pFlashPlayer && pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_SET("InfoPane.Name.Text"), pNameText))
				{
					pNameText->SetText(pVariant ? pVariant->m_localName.c_str() : "");
					pNameText->Release();
				}

				IFlashVariableObject *pDescriptionText = NULL;
				if (pFlashPlayer && pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_SET("InfoPane.Description.Text"), pDescriptionText))
				{
					pDescriptionText->SetText(pVariant ? pVariant->m_localDescription.c_str() : "");
					pDescriptionText->Release();
				}

				IFlashVariableObject * pImageLoader = NULL;
				if (pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_SET("InfoPane.Image.ImageLoader"), pImageLoader))
				{
					CryFixedStringT<64> path;
					if (pPlaylist)
					{
						CryFixedStringT<64> originalPathWithoutExtension = pPlaylist->rotExtInfo.imagePath;
						originalPathWithoutExtension.replace(".dds", "");
						path.Format("%s%s.dds", originalPathWithoutExtension.c_str(), pVariant->m_suffix.c_str());
					}
					CryFixedStringT<64> fullPath;
					fullPath.Format("img://%s", path.c_str());
					pImageLoader->Invoke1("loadMovie", fullPath.c_str());
					pImageLoader->Release();
				}

				pInfoPane->Release();
			}

			if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
			{
				if (variantLocked)
				{
					pPadButtonDisplay->AddTemporaryButton("confirm","");
				}
				else
				{
					pPadButtonDisplay->RemoveTemporaryButton("confirm");
				}
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CMenuMPRankList::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		m_nextScreen = paramNode->getAttr("nextScreen");
		m_rankedImgPath = paramNode->getAttr("rankedImg");
		m_unrankedImgPath = paramNode->getAttr("unrankedImg");
	}
}

void CMenuMPRankList::Announce(IFlashPlayer* pPlayer)
{
	FrontEndUtils::AddButton( pPlayer, "@ui_serverlist_filter_ranked", "", "mp_rank_choose", 0, false, "mp_rank_highlight", 0 );
	FrontEndUtils::AddButton( pPlayer, "@ui_menu_btn_server_unranked", "", "mp_rank_choose", 1, false, "mp_rank_highlight", 1 );
}

void CMenuMPRankList::OnCommand(const char* command, const char* param)
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (!command || !pFlashMenu)
		return;

	if (stricmp(command, "mp_rank_choose") == 0)
	{
		int rankIdx = atoi(param);
		CGameLobby *pGameLobby = g_pGame->GetGameLobby();
		pGameLobby->SetQuickMatchRanked(rankIdx == 0);
		pFlashMenu->Execute(CFlashFrontEnd::eFECMD_goto, m_nextScreen.c_str());	
	}
	else if (stricmp(command, "mp_rank_highlight")==0)
	{
		int rankIdx = atoi(param);

		IFlashPlayer *pFlashPlayer = pFlashMenu->GetFlash();

		IFlashVariableObject * pRoot = NULL;
		if (pFlashPlayer && pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, pRoot))
		{
			pRoot->GotoAndStop("Image");
			pRoot->Release();
		}

		IFlashVariableObject *pInfoPane = NULL; 
		if (pFlashPlayer && pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_SET("InfoPane"), pInfoPane))
		{
			pInfoPane->GotoAndStop(MENUDATA_PLAYLIST_STATE_UNLOCKED);

			IFlashVariableObject *pNameText = NULL;
			if (pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_SET("InfoPane.Name.Text"), pNameText))
			{
				pNameText->SetText(rankIdx ? "@ui_menu_btn_server_unranked" : "@ui_serverlist_filter_ranked");
				pNameText->Release();
			}

			IFlashVariableObject *pDescriptionText = NULL;
			if (pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_SET("InfoPane.Description.Text"), pDescriptionText))
			{
				pDescriptionText->SetText(rankIdx ? "@ui_menu_tooltip_server_unranked" : "@ui_menu_tooltip_server_ranked");
				pDescriptionText->Release();
			}

			IFlashVariableObject * pImageLoader = NULL;
			if (pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_SET("InfoPane.Image.ImageLoader"), pImageLoader))
			{
				CryFixedStringT<64> path;
				path.Format("img://%s", (rankIdx ? m_unrankedImgPath.c_str() : m_rankedImgPath.c_str()));
				pImageLoader->Invoke1("loadMovie", path.c_str());
				pImageLoader->Release();
			}

			pInfoPane->Release();
		}
	}
}


void CMenuMPGameModeButton::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		m_nextScreen = paramNode->getAttr("nextScreen");
		m_rulesString = paramNode->getAttr("rules");
		m_descString = paramNode->getAttr("desc");
		m_imagePath = paramNode->getAttr("image");
	}
}

void CMenuMPGameModeButton::Announce(IFlashPlayer* pPlayer)
{
	CryFixedStringT<32> rulesString;

	rulesString.Format("@ui_rules_%s", m_rulesString.c_str());
	FrontEndUtils::AddButton( pPlayer, rulesString.c_str(), "", "mp_quickmatch_select_gamerules", m_rulesString.c_str(), false, "mp_quickmatch_highlight_gamerules", m_rulesString.c_str() );
}

void CMenuMPGameModeButton::OnCommand(const char* command, const char* param)
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (!command || !pFlashMenu)
		return;

	if (stricmp(param, m_rulesString.c_str()))
	{
		// Not for us, bail
		return;
	}

	if (stricmp(command, "mp_quickmatch_select_gamerules") == 0)
	{
		CGameLobby *pGameLobby = g_pGame->GetGameLobby();
		pGameLobby->SetQuickMatchGameRules(m_rulesString.c_str());
		pFlashMenu->HandleFSCommand("find_game", "");
		pFlashMenu->Execute(CFlashFrontEnd::eFECMD_goto, m_nextScreen.c_str());	
	}
	else if (stricmp(command, "mp_quickmatch_highlight_gamerules")==0)
	{
		IFlashPlayer *pFlashPlayer = pFlashMenu->GetFlash();
		
		if (pFlashPlayer)
		{
			IFlashVariableObject * pRoot = NULL;
			if (pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, pRoot))
			{
				pRoot->GotoAndStop("Image");
				pRoot->Release();
			}

			IFlashVariableObject *pInfoPane = NULL;
			if (pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_SET("InfoPane"), pInfoPane))
			{
				pInfoPane->GotoAndStop(MENUDATA_PLAYLIST_STATE_UNLOCKED);
	
				IFlashVariableObject *pNameText = NULL;
				if (pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_SET("InfoPane.Name.Text"), pNameText))
				{
					CryFixedStringT<32> rulesString;
					rulesString.Format("@ui_rules_%s", m_rulesString.c_str());
					pNameText->SetText(rulesString.c_str());
					pNameText->Release();
				}
	
				IFlashVariableObject *pDescriptionText = NULL;
				if (pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_SET("InfoPane.Description.Text"), pDescriptionText))
				{
					pDescriptionText->SetText(m_descString.c_str());
					pDescriptionText->Release();
				}

				IFlashVariableObject * pImageLoader = NULL;
				if (pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_SET("InfoPane.Image.ImageLoader"), pImageLoader))
				{
					CryFixedStringT<64> path;
					path.Format("img://%s", m_imagePath.c_str());
					pImageLoader->Invoke1("loadMovie", path.c_str());
					pImageLoader->Release();
				}
	
				pInfoPane->Release();
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
void CMenuMPPrivateMatchGamemodeList::Announce( IFlashPlayer* pPlayer )
{
	for (int i = 0; i < (int)CGameLobby::eMPGM_NUM_GAMEMODES; ++ i)
	{
		const char *pGameModeName = CGameLobby::GetMPGameModeName(i);

		CryFixedStringT<64> caption;
		CryFixedStringT<64> tooltip;
		
		caption.Format("@ui_%s", pGameModeName);
		tooltip.Format("@menu_tooltip_%s", pGameModeName);

		FrontEndUtils::AddButton( pPlayer, caption.c_str(), tooltip.c_str(), "mp_lobby_changegamemode", pGameModeName, false, "", "" );
	}
}

//////////////////////////////////////////////////////////////////////////
void CMenuMPPrivateMatchVariantList::Announce(IFlashPlayer* pPlayer)
{
	CGameLobby *pGameLobby = g_pGame->GetGameLobby();
	if (pGameLobby)
	{
		CRY_ASSERT(pGameLobby->IsCurrentlyInSession());

		const char* gameLobbyRules = pGameLobby->GetCurrentGameModeName();

		// Get sub buttons from playlist manager, can't do this in initialize because the playlist manager doesn't have them yet!
		CPlaylistManager::TVariantsPtrVec supportedVariants;
		g_pGame->GetPlaylistManager()->GetVariantsForGameMode(gameLobbyRules, supportedVariants);

		const int numVariants = supportedVariants.size();
		for (int i = 0; i < numVariants; ++i)
		{
			SGameVariant *pVariant = supportedVariants[i];

			CryFixedStringT<64> actionParam;
			actionParam.Format("%d", pVariant->m_id);

			CMenuButton::TActions actionsVec;
			actionsVec.resize(1);

			actionsVec[0].m_action = "mp_lobby_changevariant";
			actionsVec[0].m_param = actionParam.c_str();

			FrontEndUtils::AddButton( pPlayer, pVariant->m_localName.c_str(), pVariant->m_localDescriptionUpper.c_str(), "mp_lobby_changevariant", pVariant->m_id, false, "", "" );
		}
	}
}

//////////////////////////////////////////////////////////////////////////

CMenuMPLevelList::CMenuMPLevelList()
{
}

CMenuMPLevelList::~CMenuMPLevelList()
{
}

void CMenuMPLevelList::Announce(IFlashPlayer* pPlayer)
{
	TLevelButtonInfo levelButtonList;
	GetSortedLevelList(levelButtonList);

	const int levelButtonCount = levelButtonList.size();
	for(int i = 0; i < levelButtonCount; i++)
	{
		const SLevelButtonInfo& info = levelButtonList[i];
		FrontEndUtils::AddButton( pPlayer, info.m_displayName.c_str(), "", "mp_lobby_changemap", info.m_infoName, false, "mp_highlight_map", info.m_infoName );
	}
}

int CMenuMPLevelList::GetLevelIndex( const char *pLevelName )
{
	int result = 0;

	TLevelButtonInfo levelButtonList;
	GetSortedLevelList(levelButtonList);

	const int levelCount = levelButtonList.size();
	for (int i = 0; i < levelCount; ++ i)
	{
		if (!stricmp(levelButtonList[i].m_infoName, pLevelName))
		{
			result = i;
			break;
		}
	}

	return result;
}

void CMenuMPLevelList::GetSortedLevelList( TLevelButtonInfo &outLevels )
{
	CGameLobby *pGameLobby = g_pGame->GetGameLobby();
	IGameRulesSystem *pGameRulesSystem = gEnv->pGame->GetIGameFramework()->GetIGameRulesSystem();
	ILevelSystem *pLevelSystem = gEnv->pGame->GetIGameFramework()->GetILevelSystem();

	if (pGameLobby != NULL && pLevelSystem != NULL && pGameRulesSystem != NULL)
	{
		CRY_ASSERT(pGameLobby->IsCurrentlyInSession());

		const char* gameLobbyRules = pGameLobby->GetCurrentGameModeName();

		const int levelCount = pLevelSystem->GetLevelCount();
		for (int i=0; i<levelCount; ++i) 
		{
			ILevelInfo *pLevelInfo = pLevelSystem->GetLevelInfo(i);
			if (pLevelInfo != NULL && pLevelInfo->SupportsGameType(gameLobbyRules))
			{
				int j=0;
				const char *loc=0;
				while(loc=pGameRulesSystem->GetGameRulesLevelLocation(gameLobbyRules, j++))
				{
					// Check the level is in a valid gamemode directory
					if (strnicmp(loc, pLevelInfo->GetName(), strlen(loc))==0)
					{
						//also need to check we have DLC for level
						CDLCManager* pDLCManager = g_pGame->GetDLCManager();
						int requiredDlCs = pDLCManager->GetRequiredDLCsForLevel( pLevelInfo->GetName() );

						if( requiredDlCs == 0 || pDLCManager->MeetsDLCRequirements( requiredDlCs, pDLCManager->GetLoadedDLCs() ) )
						{
							CryFixedWStringT<32> displayNameWide = CHUDUtils::LocalizeStringW(pLevelInfo->GetDisplayName());

							string displayName;
							CryStringUtils::WStrToUTF8(displayNameWide.c_str(), displayName);

							outLevels.push_back(SLevelButtonInfo(displayName.c_str(), pLevelInfo->GetName(), requiredDlCs));
							break;
						}
					}
				} // ~while
			}
		} // ~for

		std::sort(outLevels.begin(), outLevels.end(), SLevelButtonInfo::Compare);
	}
}

//////////////////////////////////////////////////////////////////////////

CMenuMPLevelList::SLevelButtonInfo::SLevelButtonInfo(const char* displayName, const char* infoName, int dlc)
{
	m_displayName = displayName;
	m_infoName = infoName;
	m_dlc = dlc;
}

bool CMenuMPLevelList::SLevelButtonInfo::Compare ( SLevelButtonInfo elem1, SLevelButtonInfo elem2 )
{
	if(elem1.m_dlc != elem2.m_dlc)
	{
		return elem1.m_dlc < elem2.m_dlc;
	}
	else
	{
		return strcmpi(elem1.m_displayName.c_str(), elem2.m_displayName.c_str()) < 0;
	}
}
//////////////////////////////////////////////////////////////////////////

void CMenuSwitchGameMode::Initialize( const XmlNodeRef paramNode )
{
	m_censusGameMode = eGM_INVALID_GAMEMODE;

	if (paramNode)
	{
		m_descString = paramNode->getAttr("desc");
		m_imagePath = paramNode->getAttr("image");
		const char *pGameModeName = paramNode->getAttr("censusGameMode");
		if (pGameModeName[0] != '\0')
		{
			int gameModeInt = 0;
			const bool bFoundMode = AutoEnum_GetEnumValFromString(pGameModeName, CGameRules::S_GetGameModeNamesArray(), eGM_NUM_GAMEMODES, &gameModeInt);
			if (bFoundMode)
			{
				m_censusGameMode = (EGameMode) gameModeInt;
			}
		}
	}

	inherited::Initialize(paramNode);

	s_gamemodeSwitchesArray.push_back(this);
}

void CMenuSwitchGameMode::Announce( IFlashPlayer* pPlayer )
{
	// Update tooltip with current census data then announce
	CPlaylistActivityTracker* pPlaylistActivity = g_pGame->GetPlaylistActivityTracker();
	if (pPlaylistActivity && (m_censusGameMode != eGM_INVALID_GAMEMODE))
	{
		uint32 nPlayers = 0;
		uint32 nGames = 0;

		const bool bRanked = g_pGame->GetGameLobby()->IsQuickMatchRanked();
		pPlaylistActivity->GetCachedActivity(m_censusGameMode, bRanked, nPlayers, nGames);

		char zPlayers[10];
		char zGames[10];
		cry_sprintf( zPlayers, sizeof( zPlayers), "%u", nPlayers );
		cry_sprintf( zGames, sizeof( zGames), "%u", nGames );

		m_tooltip = CHUDUtils::LocalizeString( "@ui_playlist_activity", zPlayers, zGames );
	}

	inherited::Announce(pPlayer);
}

bool CMenuSwitchGameMode::HandleCommand( const char* szCommand, const char* szArgs, void* pUserData )
{
	if (!strcmp(szCommand, "menu_set_highlight") && szArgs)
	{
		int index = atoi(szArgs);
		if ((index >= 0) && (index < (int)s_gamemodeSwitchesArray.size()) && (s_gamemodeSwitchesArray[index] == this))
		{
			CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
			IFlashPlayer *pFlashPlayer = pFlashMenu ? pFlashMenu->GetFlash() : NULL;
			if (pFlashPlayer)
			{
				IFlashVariableObject * pRoot = NULL;
				if (pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, pRoot))
				{
					pRoot->GotoAndStop("Image");
					pRoot->Release();
				}

				IFlashVariableObject *pInfoPane = NULL;
				if (pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_SET("InfoPane"), pInfoPane))
				{
					pInfoPane->GotoAndStop(MENUDATA_PLAYLIST_STATE_UNLOCKED);

					IFlashVariableObject *pNameText = NULL;
					if (pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_SET("InfoPane.Name.Text"), pNameText))
					{
						pNameText->SetText(m_caption.c_str());
						pNameText->Release();
					}

					IFlashVariableObject *pDescriptionText = NULL;
					if (pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_SET("InfoPane.Description.Text"), pDescriptionText))
					{
						pDescriptionText->SetText(m_descString.c_str());
						pDescriptionText->Release();
					}

					IFlashVariableObject * pImageLoader = NULL;
					if (pFlashPlayer->GetVariable(FRONTEND_SUBSCREEN_PATH_SET("InfoPane.Image.ImageLoader"), pImageLoader))
					{
						CryFixedStringT<64> path;
						path.Format("img://%s", m_imagePath.c_str());
						pImageLoader->Invoke1("loadMovie", path.c_str());
						pImageLoader->Release();
					}

					pInfoPane->Release();

				}
			}
			return true;
		}
	}
	return inherited::HandleCommand(szCommand, szArgs, pUserData);
}

CMenuSwitchGameMode::~CMenuSwitchGameMode()
{
	s_gamemodeSwitchesArray.clear();
}

CMenuSwitchGameMode::TSwitchGamemodesArray CMenuSwitchGameMode::s_gamemodeSwitchesArray;

//////////////////////////////////////////////////////////////////////////
