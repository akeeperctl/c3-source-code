#include "StdAfx.h"
#include "FrontEnd/MenuDataPlayerProfile.h"

#include "RemoteStats.h"
#include "DogTagProgression.h"
#include "GameParameters.h"
#include "ItemSharedParams.h"
#include "PersistantStats.h"
#include "SkillAssessments.h"
#include "StatsEntityIdRegistry.h"
#include "EquipmentLoadout.h"

#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/FrontendUtils.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"

#include "HUD/HUD.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDUtils.h"

#include "Network/FriendManager/GameFriendsMgr.h"
#include "Network/Lobby/GameLobby.h"


CMenuPlayerProfile::CMenuPlayerProfile()
	: m_pFlashPlayer(NULL)
	, m_pRoot(NULL)
	, m_pCurrentFormXPArray(NULL)
	, m_pMPMenu(NULL)
	, m_pPersistantStats(NULL)
	, m_waitingRemoteStats(false)
	, m_weaponModelID(CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
{

}

CMenuPlayerProfile::~CMenuPlayerProfile()
{
}

void CMenuPlayerProfile::Announce(IFlashPlayer* pPlayer)
{
	pPlayer->Advance(0.f);

	FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, m_pRoot);
	FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("m_xpData"), m_pCurrentFormXPArray);

	m_pFlashPlayer = pPlayer;
	m_pPersistantStats = g_pGame->GetPersistantStats();

	if (CMenuRender3DModelMgr *pModelMgr = CMenuRender3DModelMgr::GetInstance())
	{
		// Only inits once the model mgr has been created
		pPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("Load3DModelTextures"), SFlashVarValue("img://$BackBuffer"));
		pPlayer->Advance(0.f); // Advance to load the textures
		pPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("SetTexturePositions"));

		// Get 3d Model indexes
		pModelMgr->GetModelIndexFromName("WeaponItem0", m_weaponModelID);
	}

	CFlashFrontEnd * pFFE = g_pGame->GetFlashMenu();
	if (pFFE)
	{
		m_pPadButtonsDisplay = pFFE->GetPadButtonDisplay();
		m_pMPMenu = pFFE->GetMPMenu();
		if (m_pMPMenu)
		{
			m_userName = m_pMPMenu->GetPlayerProfileDisplayName();
			if (m_pMPMenu->IsLocalPlayerProfile())
			{
				m_pPadButtonsDisplay->AddTemporaryButton("confirm", "@menu_nav_caption_select");
				SendStatsLocal();
			}
			else
			{
				m_userID = m_pMPMenu->GetPlayerProfileUserID();
				RequestStatsRemote();
			}
		}
	}
	 
	UpdateDisplay();
}

void CMenuPlayerProfile::RequestStatsRemote()
{
	m_pRoot->Invoke0("showSpinner");

	m_dogtagObject.InitWithPath(m_pFlashPlayer,  FRONTEND_SUBSCREEN_PATH_SET("Dogtag.DogtagLoader."), false);
	CDogtag::STagInfo tagInfo = m_pMPMenu->GetPlayerProfileDogtag();

	if (tagInfo.m_ownerName[0])
	{
		if( tagInfo.m_xp == 0 )
		{
			tagInfo.m_currentSkinStyle = CDogtag::SStyle::special;
			tagInfo.m_currentSkin = 0;
		}

		m_dogtagObject.ShowDogtag(tagInfo, true);
	}
	else
	{
		m_dogtagObject.HideDogtag();
	}
	

#if USE_BLAZE
	if (m_pPersistantStats)
	{
		CRemoteStats * pRemoteStats = m_pPersistantStats->GetRemoteStats();
		if (pRemoteStats)
		{
			if ((pRemoteStats->GetUserID() != m_userID) || (pRemoteStats->GetOnlineStatsState() != CRemoteStats::eSDS_Done))
			{
				if (m_waitingRemoteStats)
				{
					pRemoteStats->Cancel();
				}
				else
				{
					m_waitingRemoteStats = true;
				}

				pRemoteStats->LoadOnlineStats(m_userID, FinishedDownloadingStats, this, true);
			}
			else
			{
				StatsDataAvailable(pRemoteStats);
			}
		}
	}
#endif
}

#if USE_BLAZE
/*static*/ void CMenuPlayerProfile::FinishedDownloadingStats(bool success, CRemoteStats* pStats, void *arg)
{
	CMenuPlayerProfile * pThis = (CMenuPlayerProfile * )arg;
	if (pThis->m_waitingRemoteStats)
	{
		pThis->m_waitingRemoteStats = false;
		if (success)
		{
			pThis->StatsDataAvailable(pStats);
		}
		else
		{
			pThis->ErrorDownloadingStats();
		}
	}
}

void CMenuPlayerProfile::ErrorDownloadingStats()
{
	IFlashVariableObject * pSpinner = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Spinner.Searching"), pSpinner);
	pSpinner->SetVisible(false);
	FE_FLASHOBJ_SAFERELEASE(pSpinner);

	IFlashVariableObject * pErrorMsg = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Spinner.ErrorMsg"), pErrorMsg);
	pErrorMsg->SetVisible(true);
	FE_FLASHOBJ_SAFERELEASE(pErrorMsg);
}

void CMenuPlayerProfile::StatsDataAvailable(CRemoteStats* pStats)
{
	pStats->CopyStatsToSessionStats(&m_remoteSessionsStats);

	m_dogtagObject.Clear(false);
	m_dogtagObject.InitWithPath(m_pFlashPlayer,  FRONTEND_SUBSCREEN_PATH_SET("Dogtag.DogtagLoader."), false);
	CDogtag::STagInfo dogtagInfo = CDogTagProgression::GetDogtagInfoFromInt64(pStats->GetMiscStats()->m_dogtag);
	cry_strncpy(dogtagInfo.m_ownerName, m_userName, sizeof(dogtagInfo.m_ownerName));
	m_dogtagObject.ShowDogtag(dogtagInfo, true);

	CryFixedStringT<32> favGameMode = m_remoteSessionsStats.GetDerivedStat(EDSMPS_FavouriteGamemode);
	CryFixedStringT<32> favWeapon = m_remoteSessionsStats.GetDerivedStat(EDSMPS_FavouritePrimaryWeapon);
	SPersistantStatsStrings timeStatsStrings;
	timeStatsStrings.m_numericValue = m_remoteSessionsStats.GetStatStrings(EMPS_GamemodesTime, timeStatsStrings.m_value);
	SendGeneralStats(timeStatsStrings.m_numericValue, timeStatsStrings.m_value.c_str(), favWeapon.c_str(), favGameMode.c_str());

	//Perk Stats
	SetFavouritePerks( false );

	// Completion Stats
	uint32 perkUnlocks = 0, perksTotal = 0;
	uint32 weaponUnlocks = 0, weaponsTotal = 0;
	uint32 assessmentsComplete = 0, assessmentsTotal = 0;
	uint32 dogtagsUnlocked = 0, dogtagsTotal = 0;
	uint32 currentCompletion = 0, maxCompletion = 0;
	
	CPlayerProgression* pProgression = CPlayerProgression::GetInstance();
	CDogTagProgression* pDogtags = CDogTagProgression::GetInstance();
	CSkillAssessments* pAssessments = g_pGame->GetSkillAssessments();

	uint32 discard = 0;

	int skipFlags = BIT( CDogtag::SStyle::general ) | BIT( CDogtag::SStyle::special );

	pDogtags->GetTotalDogTagCounts( &discard , &dogtagsTotal, skipFlags );
	pProgression->GetUnlockedCount( eUT_Weapon, &discard , &weaponsTotal );
	pProgression->GetUnlockedCount( eUT_Perk, &discard , &perksTotal );
	pAssessments->GetAssessmentGroupCounts( &discard, &assessmentsTotal );

	int highestRankReached = 0;

	if( SCrysis3MiscPlayerStats* pMiscStats = pStats->GetMiscStats() )
	{
		perkUnlocks = pMiscStats->m_moduleUnlocks;
		weaponUnlocks = pMiscStats->m_weaponUnlocks;
		assessmentsComplete = pMiscStats->m_skillAssessmentsCompleted;
		dogtagsUnlocked = pMiscStats->m_dogtagUnlocks;

		CDogtag::STagInfo dogtag = pDogtags->GetDogtagInfoFromInt64( pMiscStats->m_dogtag );

		if( dogtag.m_reincarnations > 0 )
		{
			highestRankReached = pProgression->GetData( EPP_MaxRank );
		}
		else
		{
			highestRankReached = dogtag.m_rank;
		}
	}

	//we decided to track completion as number of dog tags unlocked and rank as these persist through reincarnation
	currentCompletion = dogtagsUnlocked + highestRankReached;
	maxCompletion = dogtagsTotal + pProgression->GetData( EPP_MaxRank );

	SetUnlocks("Modules", perkUnlocks, perksTotal);
	SetUnlocks("Weapons", weaponUnlocks, weaponsTotal);
	SetUnlocks("Assessments", assessmentsComplete, assessmentsTotal);
	SetUnlocks("Dogtags", dogtagsUnlocked, dogtagsTotal);
	SetCompletion(currentCompletion, maxCompletion);


	// Current XP Form (from remote stats)
	m_pCurrentFormXPArray->ClearElements();
	// NOTE currently within pStats 0 == MOST RECENT GAME , 5 == OLDEST GAME. So currently sorted in newest -> oldest order. Want to display oldest -> newest on graph so flip.
	for(int i = CRYSIS3_NUM_HISTORY_ENTRIES-1; i >= 0; --i)
	{
		if(pStats)
		{
			m_pCurrentFormXPArray->PushBack(pStats->GetXpHistoryDelta(i));
		}
	}

	m_pRoot->Invoke0("UpdateCurrentForm");


	m_pRoot->Invoke0("hideSpinner");

	FrontEndUtils::AddButton( m_pFlashPlayer, "@menu_btn_compare", "@menu_tooltip_reputation", "goto_service_record_compare",
															NULL, false, "mp_operative_status_highlight", "Reputation");

	TFlashFrontEndPtr pFrontEnd = g_pGame->GetFlashFrontEnd();
	if (pFrontEnd)
	{
		if(pFrontEnd->GetCurControlScheme() == eControlScheme_Keyboard || !pFrontEnd->IsMouseShowing())
		{
			pFrontEnd->RefreshHighlight();
		}
	}

	if (m_pPadButtonsDisplay)
	{
		m_pPadButtonsDisplay->AddTemporaryButton("confirm", "@menu_nav_caption_select");
	}
}
#endif

void CMenuPlayerProfile::SendStatsLocal()
{
	if (m_pPersistantStats)
	{
		CryFixedStringT<32> favGameMode = m_pPersistantStats->GetDerivedStat(EDSMPS_FavouriteGamemode);
		CryFixedStringT<32> favWeapon = m_pPersistantStats->GetDerivedStat(EDSMPS_FavouritePrimaryWeapon);
		SPersistantStatsStrings timeStatsStrings;
		m_pPersistantStats->GetStatStrings(EMPS_GamemodesTime, &timeStatsStrings);
		SendGeneralStats(timeStatsStrings.m_numericValue, timeStatsStrings.m_value.c_str(), favWeapon.c_str(), favGameMode.c_str());
	}

	//Perk Stats
	SetFavouritePerks( true );


	// Completion Stats
	uint32 perkUnlocks = 0, perksTotal = 0;
	uint32 weaponUnlocks = 0, weaponsTotal = 0;
	uint32 assessmentsComplete = 0, assessmentsTotal = 0;
	uint32 dogtagsUnlocked = 0, dogtagsTotal = 0;
	uint32 currentCompletion = 0, maxCompletion = 0;

	CPlayerProgression* pProgression = CPlayerProgression::GetInstance();

#if !defined(_RELEASE)
	if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_useTestData)
	{
		perksTotal = 50;
		perkUnlocks = cry_rand()%perksTotal;
		weaponsTotal = 35;
		weaponUnlocks = cry_rand()%weaponsTotal;
		assessmentsTotal = 60;
		assessmentsComplete = cry_rand()%assessmentsTotal;
		dogtagsTotal = 256;
		dogtagsUnlocked = cry_rand()%dogtagsTotal;

		//we decided to track completion as number of dog tags unlocked and rank as these persist through reincarnation
		currentCompletion = dogtagsUnlocked + ( cry_rand() % pProgression->GetData( EPP_MaxRank ) );
		maxCompletion = dogtagsTotal + pProgression->GetData( EPP_MaxRank );
	}
	else
#endif
	{
		CDogTagProgression* pDogtags = CDogTagProgression::GetInstance();
		CSkillAssessments* pAssessments = g_pGame->GetSkillAssessments();

		int skipFlags = BIT( CDogtag::SStyle::general ) | BIT( CDogtag::SStyle::special );

		pDogtags->GetTotalDogTagCounts( &dogtagsUnlocked, &dogtagsTotal, skipFlags );
		pProgression->GetUnlockedCount( eUT_Weapon, &weaponUnlocks, &weaponsTotal );
		pProgression->GetUnlockedCount( eUT_Perk, &perkUnlocks, &perksTotal );

		pAssessments->GetAssessmentGroupCounts( &assessmentsComplete, &assessmentsTotal );

		//we decided to track completion as number of dog tags unlocked and rank as these persist through reincarnation
		EPPData statForHighestRank = pProgression->GetData( EPP_Reincarnate ) > 0 ? EPP_MaxRank : EPP_Rank;
		currentCompletion = dogtagsUnlocked + pProgression->GetData( statForHighestRank );
		maxCompletion = dogtagsTotal + pProgression->GetData( EPP_MaxRank );

	}
	SetUnlocks("Modules", perkUnlocks, perksTotal);
	SetUnlocks("Weapons", weaponUnlocks, weaponsTotal);
	SetUnlocks("Assessments", assessmentsComplete, assessmentsTotal);
	SetUnlocks("Dogtags", dogtagsUnlocked, dogtagsTotal);
	SetCompletion(currentCompletion, maxCompletion);
	

	// Current XP Form
	m_pCurrentFormXPArray->ClearElements();
#if !defined(_RELEASE)
	if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_useTestData)
	{
		const int numElements = cry_rand()%5;
		for (int i=0; i<numElements; ++i)
		{
			m_pCurrentFormXPArray->PushBack(cry_rand()%10000);
		}
	}
	else
#endif
	{
		// NOTE currently pSession stats stores 0 == MOST RECENT GAME , 5 == OLDEST GAME. So currently sorted in newest -> oldest order. Want to display oldest -> newest on graph so Flip.
		for(int i = CRYSIS3_NUM_HISTORY_ENTRIES-1; i >= 0 ; --i)
		{
			const SSessionStats* pSessionStats = CPersistantStats::GetInstance()->GetPreviousGameSessionStatsForClient(i);
			if(pSessionStats)
			{
				m_pCurrentFormXPArray->PushBack(pSessionStats->m_xpHistoryDelta);
			}
		}
	}
	m_pRoot->Invoke0("UpdateCurrentForm");


	m_pRoot->Invoke0("hideSpinner");

	CDogtag::STagInfo tagInfo;
	CDogTagProgression::GetInstance()->GetClientDogtagInfo(tagInfo);
	m_dogtagObject.InitWithPath(m_pFlashPlayer,  FRONTEND_SUBSCREEN_PATH_SET("Dogtag.DogtagLoader."), false);
	m_dogtagObject.ShowDogtag(tagInfo, true);
}

const int k_nFavouritePerks = 3;

#define DEBUG_PERK_DISPLAY 0

void CMenuPlayerProfile::SetFavouritePerks( bool localStats )
{
	CStatsEntityIdRegistry* pIdRegistry = g_pGame->GetStatsEntityIdRegistry();

	CPerkManager* pPerks = CPerkManager::GetInstance();

	const char* pPerkNames[k_nFavouritePerks] = { NULL };
	int times[ k_nFavouritePerks ] = { 0 };
	int timeStat = 0;
	
	//find the perks used for the most time
	for( uint16 iPerk = 0; iPerk <= CRYSIS3_NUM_PERKS; ++ iPerk )
	{
		const char* pCurrentName = pIdRegistry->GetPerk( iPerk );
		if( pCurrentName )
		{
			if( localStats )
			{
				timeStat = m_pPersistantStats->GetStat( pCurrentName, EMPS_PerkTime );
			}
			else
			{
				timeStat = m_remoteSessionsStats.GetStat( pCurrentName, EMPS_PerkTime );
			}

			for( int iDest = 0; iDest < k_nFavouritePerks; ++iDest )
			{
				if( timeStat > times[ iDest ] )
				{
#if DEBUG_PERK_DISPLAY
					CryLog( "Perks: Time for perk %d (%s %d secs) higher than slot %d (%s %d secs)", iPerk, pCurrentName, timeStat, iDest, pPerkNames[iDest], times[ iDest ] );
#endif
					//pull all stats to this point down
					for( int iMove = k_nFavouritePerks-1; iMove > iDest; --iMove )
					{
						pPerkNames[ iMove ] = pPerkNames[ iMove-1 ];
						times[ iMove ] = times[ iMove-1 ];
					}

					pPerkNames[ iDest ] = pCurrentName;
					times[ iDest ] = timeStat;
					break;
				}
			}
		}
	}

	//find the tiers of the perks	
	int perkTiers[ k_nFavouritePerks ] = {1,1,1};

	if( localStats )
	{
		CPlayerProgression* pPlayerProgression = CPlayerProgression::GetInstance();
		if( pPerks && pPlayerProgression )
		{
			for( int iPerk = 0; iPerk < k_nFavouritePerks; ++iPerk )
			{
				if( pPerkNames[iPerk] )
				{
					EPerks perkId = pPerks->FindPerkNumberByName( pPerkNames[ iPerk ] );
					if( perkId > ePerk_Null && perkId < ePerk_Last )
					{
						perkTiers[ iPerk ] = pPlayerProgression->GetPerkTier( perkId );
					}
				}
			}
		}
	}
	else
	{
#if USE_BLAZE
		CSkillAssessments* pSkillAssessments = g_pGame->GetSkillAssessments();
		CEquipmentLoadout* pEquipmentLoadout = g_pGame->GetEquipmentLoadout();
		SCrysis3AssessmentStats* pAssessmentStats = NULL;

		CRemoteStats* pRemoteStats = m_pPersistantStats->GetRemoteStats();
		if( pRemoteStats )
		{
			if( pRemoteStats->GetUserID() == m_userID )
			{
				pAssessmentStats = pRemoteStats->GetAssessmentStats();
			}
		}
		
		if( pEquipmentLoadout && pSkillAssessments && pAssessmentStats )
		{
			for( int iPerk = 0; iPerk < k_nFavouritePerks; ++iPerk )
			{
				if( pPerkNames[iPerk] )
				{
					//from the perk name, get the equipment loadout item
					if( const CEquipmentLoadout::SEquipmentItem *pPerkItem = pEquipmentLoadout->GetItemByName( pPerkNames[ iPerk ] ) )
					{
						//from the item, get the skill assessment 
						if( pPerkItem->m_assessmentSetIdx >= 0 && pPerkItem->m_assessmentGroupIdx >= 0 )
						{
							if( const CSkillAssessments::SSet* pAssesmentCategory = pSkillAssessments->GetSet( pPerkItem->m_assessmentSetIdx ) )
							{
								if( const CSkillAssessments::SGroup* pAssesmentGroup = pAssesmentCategory->GetGroup( pPerkItem->m_assessmentGroupIdx ) )
								{
									//from the assessment, get the unique id
									uint32 assessId = pAssesmentGroup->GetSequentialId();

									//from the unique id, get the stat
									perkTiers[ iPerk ] = pAssessmentStats->GetStatsById( assessId ).m_level + 1;

									if( perkTiers[ iPerk ] > 3 )
									{
										perkTiers[ iPerk ] = 3;
									}
								}
							}
						}

					}
				}
			}
		}
#endif //USE_BLAZE
	}

	//display
	for( int iPerk = 0; iPerk < k_nFavouritePerks; ++iPerk )
	{
		SetPerkIcon( iPerk+1, pPerkNames[ iPerk ], perkTiers[ iPerk ] );
	}
}

void CMenuPlayerProfile::SendGeneralStats( float playedTimeNumeric, const char * playedTime, const char * favWeapon, const char * favGameMode )
{
	string tempString;

	IFlashVariableObject * pFavGameMode = NULL, *pFavGamemodeIcon = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("PlayerData.FavGameMode"), pFavGameMode);
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("PlayerData.GameMode_Icons"), pFavGamemodeIcon);
	if (playedTimeNumeric > 0.f)
	{
		if( favGameMode[0] )
		{
			tempString.Format("@ui_rules_%s", favGameMode);
			pFavGameMode->SetText(tempString.c_str());
		}
		else
		{
			pFavGameMode->SetText("");
		}
		pFavGamemodeIcon->GotoAndStop("Generic"); // Set a default for if it's not found below
		pFavGamemodeIcon->GotoAndStop(favGameMode);
		
	}
	else
	{
		pFavGameMode->SetVisible(false);
		pFavGamemodeIcon->SetVisible(false);
	}

	FE_FLASHOBJ_SAFERELEASE(pFavGameMode);
	FE_FLASHOBJ_SAFERELEASE(pFavGamemodeIcon);

	IFlashVariableObject * pFavWeapon = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("PlayerData.FavWeapon"), pFavWeapon);
	if( favWeapon[0] )
	{
		tempString.Format("@mp_e%s", favWeapon);
		pFavWeapon->SetText(tempString.c_str());
	}
	else
	{
		pFavWeapon->SetText("");
	}
	FE_FLASHOBJ_SAFERELEASE(pFavWeapon);

	IFlashVariableObject * pTimePlayed = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("PlayerData.TimePlayed"), pTimePlayed);
	pTimePlayed->SetText(playedTime);
	FE_FLASHOBJ_SAFERELEASE(pTimePlayed);

	UpdateItemList3DModel(favWeapon);
}

void CMenuPlayerProfile::SetPerkIcon(const int index, const char *pPerkName, int perkTier)
{
	IFlashVariableObject *pIcon = NULL, *pText = NULL;

	FE_FLASHVAROBJ_REG(m_pFlashPlayer, string().Format(FRONTEND_SUBSCREEN_PATH_SET("PlayerData.PerkIcon%d"), index).c_str(), pIcon);
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, string().Format(FRONTEND_SUBSCREEN_PATH_SET("PlayerData.Perk%d"), index).c_str(), pText);

	pIcon->SetVisible(false);
	pText->SetText("");

	if (CPerkManager *pPerkMgr = CPerkManager::GetInstance())
	{
		if( pPerkName )
		{
			EPerks perkId = pPerkMgr->FindPerkNumberByName(pPerkName);
			if (perkId!=ePerk_Null)
			{
				if (const SPerkData* pPerkData = pPerkMgr->GetPerkData(perkId))
				{
					pIcon->SetVisible(true);
					pText->SetText(pPerkData->GetShowOnScreenName());

					pIcon->SetMember("PerkName", pPerkName);
					pIcon->SetMember("PerkTier", perkTier);

					IFlashVariableObject *pIconLoader = NULL;
					if (pIcon->GetMember("IconLoader", pIconLoader))
					{
						pIconLoader->Invoke0("Update");
						SAFE_RELEASE(pIconLoader);
					}
				}
			}
		}
	}

	FE_FLASHOBJ_SAFERELEASE(pIcon);
	FE_FLASHOBJ_SAFERELEASE(pText);
}

void CMenuPlayerProfile::SetUnlocks(const char *pUnlockName, const int numUnlocked, const int numTotal)
{
	IFlashVariableObject *pText = NULL, *pBar = NULL;

	FE_FLASHVAROBJ_REG(m_pFlashPlayer, string().Format(FRONTEND_SUBSCREEN_PATH_SET("PlayerData.%s_unlocked_num"), pUnlockName).c_str(), pText);
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, string().Format(FRONTEND_SUBSCREEN_PATH_SET("PlayerData.%s_unlocked_bar"), pUnlockName).c_str(), pBar);

	CryFixedStringT<16> completionStr;
	char * numbersFormat;
	if (numTotal < 100)
	{
		numbersFormat = "%.2d/%.2d";
	}
	else
	{
		numbersFormat = "%.3d/%.3d";
	}
	completionStr.Format(numbersFormat, numUnlocked, numTotal);
	pText->SetText(completionStr.c_str());

	const int frameCompletion = (numTotal ? (int)(numUnlocked/numTotal) : 0) + 1; // Frames are between 1-101
	pBar->GotoAndStop(frameCompletion);

	FE_FLASHOBJ_SAFERELEASE(pText);
	FE_FLASHOBJ_SAFERELEASE(pBar);
}

void CMenuPlayerProfile::SetCompletion(const int numUnlocked, const int numTotal)
{
	IFlashVariableObject *pText = NULL, *pBar = NULL;

	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("PlayerData.Complete_num"), pText);
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("PlayerData.Progress_complete"), pBar);

	//TODO: Make this
	//always show at least 1% if completion > 0						pass
	//always show no more than 99% if completion < 100		fail
	//show 0 % if completion = 0													pass
	//show 100 % if completion = 100											pass
	const int completion = (numTotal ? (int)(numUnlocked*100/numTotal) : 0); // Round down to nearest int

	CryFixedStringT<16> completionStr;
	completionStr.Format("%.3d%%", completion);
	pText->SetText(completionStr.c_str());

	pBar->GotoAndStop(completion + 1);

	FE_FLASHOBJ_SAFERELEASE(pText);
	FE_FLASHOBJ_SAFERELEASE(pBar);
}

void CMenuPlayerProfile::UpdateItemList3DModel(const char* weaponName)
{
	if (strcmp(weaponName, "Nanobow")==0)
	{
		weaponName = "NanoBowMP";
	}

	if (m_weaponModelID != CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
	{
		if (CMenuRender3DModelMgr *pModelMgr = CMenuRender3DModelMgr::GetInstance())
		{
			const char* pModelPath = NULL;
			const char* pMaterialPath = NULL;

			CItemSharedParams * pItemSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(weaponName, false);
			if (pItemSharedParams)
			{
				if (const SGeometryDef* pGeomDef = pItemSharedParams->GetGeometryForSlot(eIGS_ThirdPerson))
				{
					pModelPath = pGeomDef->modelPath.c_str();
					pMaterialPath = pGeomDef->material.c_str();
				}
			}

			pModelMgr->UpdateModel(m_weaponModelID, pModelPath, pMaterialPath, true);
		}
	}
}

void CMenuPlayerProfile::UpdateDisplay()
{
#if (defined(XENON) || defined(PS3))
	if (m_pPadButtonsDisplay && !m_pMPMenu->IsLocalPlayerProfile())
	{
		m_pPadButtonsDisplay->AddTemporaryButton("x", GAMERCARD_STRING);
		m_pRoot->SetMember("NAVIGATION_X_ACTION", "show_gamer_card");
	}
#endif
}

void CMenuPlayerProfile::Close()
{
	m_dogtagObject.Clear(false);
	FE_FLASHOBJ_SAFERELEASE(m_pRoot);
	FE_FLASHOBJ_SAFERELEASE(m_pCurrentFormXPArray);
	m_pFlashPlayer = NULL;
	if (m_waitingRemoteStats)
	{
#if USE_BLAZE
		CRemoteStats * pRemoteStats = m_pPersistantStats->GetRemoteStats();
		pRemoteStats->Cancel();
#endif
		m_waitingRemoteStats = false;
	}
}

bool CMenuPlayerProfile::HandleCommand(const char* szCommand, const char* szArgs, void* pUserData)
{
#if (defined(XENON) || defined(PS3))
	if (stricmp(szCommand, "show_gamer_card")==0)
	{
		ICryLobbyUI *pLobbyUI = gEnv->pNetwork->GetLobby()->GetLobbyUI();
		uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
		if (pLobbyUI)
		{
			CMPMenuHub * pMPMenu = g_pGame->GetFlashMenu()->GetMPMenu();
			if (pMPMenu)
			{
				ECryLobbyError error = pLobbyUI->ShowGamerCard(userIndex, pMPMenu->GetPlayerProfileUserID(), NULL, NULL, NULL);
			}
		}
	}
#endif
	return false;
}
