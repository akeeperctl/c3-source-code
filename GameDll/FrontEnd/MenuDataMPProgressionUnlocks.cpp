#include "StdAfx.h"

#include "MenuDataMPProgressionUnlocks.h"

#include "PlayerProgression.h"
#include "DogTagProgression.h"
#include "ItemSharedParams.h"
#include "EquipmentLoadout.h"
#include "Network/FriendManager/GameFriendsMgr.h"

#include "HUD/HUD.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDCVars.h"
#include "HUD/Objects/DogTagFlashObject.h"

#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"

CMenuMPProgresionUnlocks::CMenuMPProgresionUnlocks()
	: m_pRoot(NULL)
	, m_pPlayerProgression(NULL)
	, m_pFlashPlayer(NULL)
	, m_pRankInfoArray(NULL)
	, m_currentRank(-1)
	, m_maxDisplayRank(-1)
	, m_totalRanks(-1)
	, m_reincarnations(0)
{	
	memset(m_weaponItem3DModelIds, CMenuRender3DModelMgr::kAddedModelIndex_Invalid, sizeof(m_weaponItem3DModelIds));
}

CMenuMPProgresionUnlocks::~CMenuMPProgresionUnlocks()
{
}

void CMenuMPProgresionUnlocks::Announce( IFlashPlayer* pPlayer )
{
	m_pFlashPlayer = pPlayer;
	m_pFlashPlayer->Advance(0.f);

	m_pPlayerProgression = CPlayerProgression::GetInstance();

	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, m_pRoot);
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("m_ranksInfo"), m_pRankInfoArray);
	
	SetHeaderData();

	Init3DModels();

	SendFriendsList();

	SendRanksXPInfo();

	const SFlashVarValue args [] = {m_currentRank, m_totalRanks, m_reincarnations};

	m_pRoot->Invoke("SetCurrentRank", args, 3);
}

void CMenuMPProgresionUnlocks::Close()
{
	FE_FLASHOBJ_SAFERELEASE(m_pRoot);
	FE_FLASHOBJ_SAFERELEASE(m_pRankInfoArray);
}

bool CMenuMPProgresionUnlocks::HandleCommand( const char* szCommand, const char* szArgs, void* pUserData )
{
	if (!strcmp(szCommand, "SendRewardInfo"))
	{
		const int firstRankToShow = atoi(szArgs);

		SendRewardInfo(firstRankToShow);

		CPadButtonsDisplay * pPadButtons = g_pGame->GetFlashMenu()->GetPadButtonDisplay();
		if (pPadButtons)
		{
			if ((firstRankToShow <= m_currentRank) && (firstRankToShow > (m_currentRank-4)))
			{
				pPadButtons->AddTemporaryButton("y", "", true);
			}
			else
			{
				pPadButtons->AddTemporaryButton("y", "@menu_nav_caption_show_me", true);
			}
		}
	}
	else if (stricmp(szCommand, "mp_update_weapon_item_model")==0)
	{
		// In the format "slotId|itemId"
		int slotId = 0;

		char parsedText[16];
		size_t sizeRead = cry_copyStringUntilFindChar(parsedText, szArgs, sizeof(parsedText), '|');
		if (sizeRead>0)
		{
			slotId = atoi(parsedText);
			const char *weaponName = szArgs+sizeRead;

			UpdateItemList3DModel(slotId, weaponName);
		}
		return true;
	}
	else if (stricmp(szCommand, "SetupDogtag")==0)
	{
		// Dogtag can only be setup from code, get current stored values and update the dogtag.
		CDogtag::STagInfo dogtag;

		SFlashVarValue flashValue(0.0);
		if (m_pRoot->GetMember("m_unlockDogtagSkin", flashValue))
		{
			dogtag.m_currentSkin = (int)flashValue.GetDouble(); // All numbers in flash are doubles
		}

		if (m_pRoot->GetMember("m_unlockDogtagStyle", flashValue))
		{
			dogtag.m_currentSkinStyle = (int)flashValue.GetDouble();
		}

		if (m_pRoot->GetMember("m_unlockDogtagSpecial", flashValue))
		{
			dogtag.m_special = (int)flashValue.GetDouble();
		}

		CDogTagFlashObject dogTagFlashVars;
		CryFixedStringT<128> pathStr = szArgs;
		pathStr.append(".");
		dogTagFlashVars.InitWithPath(m_pFlashPlayer, pathStr.c_str());

		dogTagFlashVars.ShowDogtag(dogtag, false);

		dogTagFlashVars.Clear(false);
	}

	return false;
}

void CMenuMPProgresionUnlocks::SendRewardInfo( const int firstRankToShow )
{
	if (!m_pPlayerProgression)
		return;

	const int lastRankToShow = firstRankToShow + NUM_RANK_ENTRIES;

	TUnlockElementsVector unlocks;
	unlocks.reserve(NUM_RANK_ENTRIES);
	for (int rank = firstRankToShow; rank<=lastRankToShow; ++rank)
	{
		TUnlockElements unlocksForRank;
		unlocksForRank.reserve( MAX_EXPECTED_UNLOCKS_PER_RANK );
		unlocks.push_back(unlocksForRank);
	}
	m_pPlayerProgression->GetRankUnlocks(firstRankToShow, lastRankToShow, 0, unlocks);

	m_pRankInfoArray->ClearElements();
	for (int rank = firstRankToShow; rank<=lastRankToShow; ++rank)
	{
		IFlashVariableObject * pRewardsInRank = CreateRewardsArrayRank(rank - firstRankToShow, unlocks, rank == m_totalRanks);

		if (pRewardsInRank)
		{
			m_pRankInfoArray->SetElement(rank - firstRankToShow + 1, pRewardsInRank);
			FE_FLASHOBJ_SAFERELEASE(pRewardsInRank);
		}
	}

	m_pRoot->Invoke0("UpdateRewardInfoIcons");
}

IFlashVariableObject * CMenuMPProgresionUnlocks::CreateRewardsArrayRank( int idx, TUnlockElementsVector &unlocks, bool bMaxRank )
{
	IFlashVariableObject *pNewArray = NULL;
	if (m_pFlashPlayer->CreateArray(pNewArray))
	{
		if (bMaxRank)
		{
			IFlashVariableObject *pNewUnlockObject = NULL;
			if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewUnlockObject))
			{
				SetSuitRebootReward(pNewUnlockObject);
				pNewArray->PushBack(pNewUnlockObject);
				FE_FLASHOBJ_SAFERELEASE(pNewUnlockObject);
			}
		}

		bool bCustomClassSent = false;

		TAsessmentsSetVector assessmentSetsSent;

		TUnlockElements::const_iterator it = unlocks[idx].begin();
		TUnlockElements::const_iterator endit = unlocks[idx].end();
		while (it != endit)
		{
			IFlashVariableObject *pNewUnlockObject = NULL;
			if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewUnlockObject))
			{
				bool bAddReward = true;
				switch(it->m_type)
				{
				case eUT_Dogtag:
					{
						bAddReward = SetDogTagReward(*it, pNewUnlockObject);
					}
					break;
				case eUT_DogtagFrame:
					{
						bAddReward = SetDogTagFrameReward(*it, pNewUnlockObject);
					}
					break;
				case eUT_Weapon:
					{
						bAddReward = SetWeaponReward(*it, pNewUnlockObject);
					}
					break;
				case eUT_Perk:
					{
						bAddReward = SetPerkReward(*it, pNewUnlockObject);
					}
					break;
				case eUT_Assessment:
					{
						const CSkillAssessments::SSet * pSetToSend = NULL;
						if (ShoudSendAssessmentSet(it->m_name, assessmentSetsSent, pSetToSend))
						{
							bAddReward = SetAssessmentReward(*it, pNewUnlockObject, pSetToSend);
						}
						else
						{
							bAddReward = false;
						}
					}
					break;
				case eUT_CreateCustomClass:
					{
						if (!bCustomClassSent)
						{
							bAddReward = SetClassCustiomizationReward(*it, pNewUnlockObject);
							bCustomClassSent = true;
						}
						else
						{
							bAddReward = false;
						}
					}
					break;
				default:
					{
						bAddReward = false;
					}
					break;
				}

				if (bAddReward)
				{
					pNewArray->PushBack(pNewUnlockObject);
				}
				FE_FLASHOBJ_SAFERELEASE(pNewUnlockObject);
			}

			++it;
		}
	}

	return pNewArray;
}

bool CMenuMPProgresionUnlocks::SetDogTagReward( const SUnlock &unlock, IFlashVariableObject * pNewUnlockObject )
{
	bool retval = false;
	SetRewardCommon(unlock, pNewUnlockObject);

	if( CDogTagProgression* pDogtags = CDogTagProgression::GetInstance() )
	{
		int style = 0;
		int dogtagId = 0;
		char name[256];
		
		if( pDogtags->GetStyleIdFromUnlockName( unlock.m_name, style, dogtagId, name, sizeof(name) ) )
		{
			pNewUnlockObject->SetMember("m_special", 0.0);
			pNewUnlockObject->SetMember("m_skin", dogtagId );
			pNewUnlockObject->SetMember("m_style", style );
			pNewUnlockObject->SetMember("m_type", eUT_Dogtag);

			if( *name != '\0' )
			{
				pNewUnlockObject->SetMember("m_displayName", name);
			}

			retval = true;
		}
	}
	return retval;
}

bool CMenuMPProgresionUnlocks::SetDogTagFrameReward( const SUnlock &unlock, IFlashVariableObject * pNewUnlockObject )
{
	SetRewardCommon(unlock, pNewUnlockObject);

	pNewUnlockObject->SetMember("m_special", 0.0);
	pNewUnlockObject->SetMember("m_skin", -1 );
	pNewUnlockObject->SetMember("m_style", atoi(unlock.m_name) );
	pNewUnlockObject->SetMember("m_special", atoi(unlock.m_name) );
	pNewUnlockObject->SetMember("m_type", eUT_Dogtag);
	pNewUnlockObject->SetMember("m_displayName", string().Format("@ui_dogtag_frame_%s", unlock.m_name).c_str());

	return true;
}

bool CMenuMPProgresionUnlocks::SetWeaponReward( const SUnlock & unlock, IFlashVariableObject * pNewUnlockObject )
{
	SetRewardCommon(unlock, pNewUnlockObject);

	const CItemSharedParams* pItemShared = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(unlock.m_name, false);
	if (pItemShared)
	{
		pNewUnlockObject->SetMember("m_displayName", pItemShared->params.display_name.c_str());
		return true;
	}
	return false;
}

bool CMenuMPProgresionUnlocks::SetPerkReward( const SUnlock & unlock, IFlashVariableObject * pNewUnlockObject )
{
	SetRewardCommon(unlock, pNewUnlockObject);

	CEquipmentLoadout * pEquipmentLoadout = g_pGame->GetEquipmentLoadout();
	if (pEquipmentLoadout)
	{
		const CEquipmentLoadout::SEquipmentItem * pEquipmentItem = pEquipmentLoadout->GetItemByName(unlock.m_name);
		if (pEquipmentItem)
		{
			pNewUnlockObject->SetMember("m_displayName", pEquipmentItem->m_displayName.c_str());
			return true;
		}
	}

	return false;
}

bool CMenuMPProgresionUnlocks::SetAssessmentReward( const SUnlock & unlock, IFlashVariableObject * pNewUnlockObject, const CSkillAssessments::SSet * pSetToSend )
{
	SetRewardCommon(unlock, pNewUnlockObject);
	pNewUnlockObject->SetMember("m_displayName", pSetToSend->m_title.c_str());

	if (pSetToSend->m_uiGroupName.empty())
	{
		pNewUnlockObject->SetMember("m_icon", pSetToSend->m_name.c_str());
	}
	else
	{
		pNewUnlockObject->SetMember("m_icon", pSetToSend->m_uiGroupName.c_str());
	}
	return true;
}

bool CMenuMPProgresionUnlocks::SetClassCustiomizationReward( const SUnlock &unlock, IFlashVariableObject * pNewUnlockObject )
{
	SetRewardCommon(unlock, pNewUnlockObject);
	pNewUnlockObject->SetMember("m_displayName", "@unlock_class_customization");
	return true;
}

bool CMenuMPProgresionUnlocks::SetSuitRebootReward( IFlashVariableObject * pNewUnlockObject )
{
	pNewUnlockObject->SetMember("m_name", "SuitReboot");
	pNewUnlockObject->SetMember("m_displayName", "@unlock_suit_reboot");
	pNewUnlockObject->SetMember("m_type", eUT_Max + 1);
	return true;
}

void CMenuMPProgresionUnlocks::SetRewardCommon( const SUnlock & unlock, IFlashVariableObject * pNewUnlockObject )
{
	pNewUnlockObject->SetMember("m_name", unlock.m_name);
	pNewUnlockObject->SetMember("m_type", unlock.m_type);
}

void CMenuMPProgresionUnlocks::UpdateItemList3DModel( int slotId, const char * weaponName )
{
	if (slotId >= 0 && slotId < TOTAL_REWARDS_SLOTS)
	{
		if (m_weaponItem3DModelIds[slotId] != CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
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

				pModelMgr->UpdateModel(m_weaponItem3DModelIds[slotId], pModelPath, pMaterialPath, true);
			}
		}
	}
}

bool CMenuMPProgresionUnlocks::ShoudSendAssessmentSet( const char * setToAddName, TAsessmentsSetVector & assessmentSetsSent, const CSkillAssessments::SSet * &pSetToSend )
{
	const CSkillAssessments * pAssessments = g_pGame->GetSkillAssessments();

	if (pAssessments)
	{
		pSetToSend = pAssessments->FindSet(setToAddName);

		if (pSetToSend)
		{
			TAsessmentsSetVector::const_iterator sets_it = assessmentSetsSent.begin();
			TAsessmentsSetVector::const_iterator sets_endit = assessmentSetsSent.end();
			while (sets_it != sets_endit)
			{
				const CSkillAssessments::SSet * pSentSet = *sets_it;
				if (pSetToSend->m_title.compare(pSentSet->m_title) == 0)
				{
					return false;
				}
		
				++sets_it;
			}

			assessmentSetsSent.push_back(pSetToSend);
			return true;
		}
	}

	return false;
}

void CMenuMPProgresionUnlocks::SetHeaderData()
{
	string rankString;
	string nextRankString;
	if (m_pPlayerProgression)
	{
		m_currentRank = m_pPlayerProgression->GetData(EPP_Rank);
		m_maxDisplayRank = m_pPlayerProgression->GetMaxDisplayableRank();
		m_totalRanks = m_pPlayerProgression->GetData(EPP_MaxRank);
		m_reincarnations = m_pPlayerProgression->GetData(EPP_Reincarnate);
		int xpToNext = m_pPlayerProgression->GetData(EPP_XPToNextRank);

		if (m_currentRank <= m_maxDisplayRank)
		{
			CryFixedStringT<4> currentRankString;
			CryFixedStringT<4> maxDisplayRankString;
			currentRankString.Format("%d", m_currentRank);
			maxDisplayRankString.Format("%d", m_maxDisplayRank);
			rankString = CHUDUtils::LocalizeString("@ui_unlocks_rank", currentRankString.c_str(), maxDisplayRankString.c_str());

			CryFixedStringT<4> xpToNextString;
			xpToNextString.Format("%d", xpToNext);
			nextRankString = CHUDUtils::LocalizeString("@ui_xp_next_rank", xpToNextString.c_str());
		} 
		else
		{
			rankString = "@ui_unlocks_rank_max";
		}
	}

	IFlashVariableObject * pAnimRoot = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.AnimRoot"), pAnimRoot);
	pAnimRoot->GotoAndPlay("intro");
	FE_FLASHOBJ_SAFERELEASE(pAnimRoot);

	IFlashVariableObject * pRankHeader = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.Rankbar.Rank_number"), pRankHeader);
	pRankHeader->SetText(rankString.c_str());
	FE_FLASHOBJ_SAFERELEASE(pRankHeader);

	IFlashVariableObject * pNextRankHeader = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.Rankbar.NextRank"), pNextRankHeader);
	pNextRankHeader->SetText(nextRankString.c_str());
	FE_FLASHOBJ_SAFERELEASE(pNextRankHeader);
}

void CMenuMPProgresionUnlocks::Init3DModels()
{
	if (CMenuRender3DModelMgr *pModelMgr = CMenuRender3DModelMgr::GetInstance())
	{
		// Only inits once the model mgr has been created
		m_pFlashPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("Load3DModelTextures"), SFlashVarValue("img://$BackBuffer"));
		m_pFlashPlayer->Advance(0.f); // Advance to load the textures
		m_pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("SetTexturePositions"));

		// Get 3d Model indexes
		CryFixedStringT<32> weaponItemSlotName;
		for (int entry=0; entry<NUM_RANK_ENTRIES; ++entry)
		{
			const int rowStart = entry*REWARDS_PER_RANK;
			for (int reward=0; reward<REWARDS_PER_RANK; ++reward)
			{
				weaponItemSlotName.Format("WeaponItem_%d_%d", entry+1, reward+1);
				pModelMgr->GetModelIndexFromName(weaponItemSlotName.c_str(), m_weaponItem3DModelIds[rowStart + reward]);
			}
		}
	}
}

void CMenuMPProgresionUnlocks::SendFriendsList()
{

	TFriendDataVector friends;


	if (m_pPlayerProgression)
	{
		const uint32 userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
		IPlatformOS::TUserName tUserName;
		IPlatformOS * pPlatformOS = gEnv->pSystem->GetPlatformOS();
		if (pPlatformOS->UserGetOnlineName(userIndex, tUserName) == false)
		{
			pPlatformOS->UserGetName(userIndex, tUserName);
		}

		friends.push_back( SFriendData ( 
			tUserName.c_str(),
			m_pPlayerProgression->GetData(EPP_XP),
			m_currentRank,
			m_reincarnations,
			true));
	}



	CGameFriendsMgr *pGameFriendsMgr    = g_pGame->GetGameFriendsMgr();
	if (pGameFriendsMgr)
	{
		ICryLobbyService *pOnlineService = gEnv->pLobby->GetLobbyService(eCLS_Online);
		ICrysis3Lobby *pC3Lobby = pOnlineService ? pOnlineService->GetCrysis3Lobby() : NULL;

		if (pC3Lobby)
		{
			const SGameFriendsList &friendsList = pGameFriendsMgr->GetFriendsList();
			const TFriendsList & friendsListVector = friendsList.m_friends;

			TFriendsList::const_iterator friends_it = friendsListVector.begin();
			TFriendsList::const_iterator friends_endit = friendsListVector.end();

			friends.reserve(friendsListVector.size());

			while (friends_it != friends_endit)
			{
				if (!friends_it->AreAnyFlagsSet(eGFDF_isLocal) && friends_it->IsFriend() && pC3Lobby->HasGameAccount(friends_it->m_userId))
				{
					friends.push_back( SFriendData ( 
																TLobbyUserNameString(friends_it->m_name),
																friends_it->m_xp,
																friends_it->m_rank,
																friends_it->m_reincarnations,
																false));
				}
				++friends_it;
			}
		}
	}

#ifndef _RELEASE
	if (g_pGame->GetHUD() && g_pGame->GetHUD()->GetCVars()->menu_useTestData)
	{
		if (m_pPlayerProgression)
		{
			for (int i=0; i < 45; ++i)
			{
				string name;
				name.Format("TestFriend %d", i);
				const int xp = i*i*100;
				const int rank = m_pPlayerProgression->GetRankForXP(xp);

				friends.push_back( SFriendData ( 
					name.c_str(),
					xp,
					rank,
					0,
					false));
			}

			for (int i=0; i < 3; ++i)
			{
				string name;
				name.Format("TestFriend %d", 45 + i);
				const int xp = 100 + i*25;
				const int rank = m_pPlayerProgression->GetRankForXP(xp);

				friends.push_back( SFriendData ( 
					name.c_str(),
					xp,
					rank,
					0,
					false));
			}
		}
	}
#endif

	std::sort(friends.begin(), friends.end(), SFriendData::CompareFunc);

	IFlashVariableObject * pFriendsArr = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("m_friendsList"), pFriendsArr);
	
	pFriendsArr->ClearElements();

	TFriendDataVector::const_iterator friends_it = friends.begin();
	TFriendDataVector::const_iterator friends_endit = friends.end();

	while (friends_it != friends_endit)
	{
		IFlashVariableObject *pNewObject = NULL;
		if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
		{
			CryFixedStringT<128> rankXPString;
			CryFixedStringT<4> rankString;
			CryFixedStringT<4> xpString;
			rankString.Format("%d", MIN(friends_it->m_rank, m_pPlayerProgression->GetMaxDisplayableRank()));
			xpString.Format("%d", friends_it->m_xp);
			rankXPString = CHUDUtils::LocalizeString("@ui_unlocks_rank_xp", rankString.c_str(), xpString.c_str());
			
			pNewObject->SetMember("m_name", friends_it->m_name.c_str());
			pNewObject->SetMember("m_xp", friends_it->m_xp);
			pNewObject->SetMember("m_rank", friends_it->m_rank);
			pNewObject->SetMember("m_reincarnations", friends_it->m_reincarnations);
			pNewObject->SetMember("m_local", friends_it->m_isLocal );
			pNewObject->SetMember("m_rankXPString", rankXPString.c_str());
			pNewObject->SetMember("m_shown", SFlashVarValue(false));
			pNewObject->SetMember("m_currentInGroup", SFlashVarValue(false));
			pNewObject->SetMember("m_fadeProgress", 0.25);

			pFriendsArr->PushBack(pNewObject);

			FE_FLASHOBJ_SAFERELEASE(pNewObject);
		}
		++friends_it;
	}

	FE_FLASHOBJ_SAFERELEASE(pFriendsArr);
}

void CMenuMPProgresionUnlocks::SendRanksXPInfo()
{
	IFlashVariableObject * pRanksXPInfoArray = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer,  FRONTEND_SUBSCREEN_PATH_SET("m_ranksXPInfo"), pRanksXPInfoArray);

	pRanksXPInfoArray->ClearElements();

	for (int rank=1; rank<=m_totalRanks; ++rank)
	{
		IFlashVariableObject *pNewObject = NULL;
		if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
		{
			const int requiredXP = m_pPlayerProgression->GetXPForRank(rank);
			pNewObject->SetMember("requiredXP", requiredXP);

			pRanksXPInfoArray->SetElement(rank, pNewObject);

			FE_FLASHOBJ_SAFERELEASE(pNewObject);
		}
	}

	FE_FLASHOBJ_SAFERELEASE(pRanksXPInfoArray);
}
