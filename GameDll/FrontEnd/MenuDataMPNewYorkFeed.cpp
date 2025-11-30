#include "StdAfx.h"

#include "FrontEnd/MenuDataMPNewYorkFeed.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "IFlashPlayer.h"
#include "IItemSystem.h"
#include "ItemSharedParams.h"
#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDUtils.h"
#include "HUD/Objects/DogTagFlashObject.h"
#include "Network/FriendManager/GameFriendsMgr.h"
#include "Challenges/ChallengeManager.h"
#include "Network/Lobby/GameLobby.h"
#include "Network/NYFeed/FeedItemUserdata.h"
#include "Utility/CryWatch.h"
#include "PatchPakManager.h"
#include "EquipmentLoadout.h"
#include "SkillAssessments.h"

//////////////////////////////////////////////////////////////////////////

#define UI_NEWYORKFEED_TYPE_BROADCAST				"broadcast"
#define UI_NEWYORKFEED_TYPE_PROMOTION				"promotion"
#define UI_NEWYORKFEED_TYPE_ACCOMPLISHMENT	"accomplishment"
#define UI_NEWYORKFEED_TYPE_UNLOCK					"unlock"

// CVars
#ifndef _RELEASE
static int	g_NYFeedDebugCam;
static int	g_NYFeedDebugCamForceCycleLocations;
static int  g_NYFeedDebugCamForcedLocation; 
#endif // #ifndef _RELEASE

static float  g_NYFeedCamTimeToStayAtLocation;
static float  g_NYFeedCamTimeToStayAtOrigin;
static float  g_NYFeedBarShowTime;
static float  g_NYFeedBarShowTimePerBroadcastCharacter;
static float  g_NYFeedBarTypeSpeed;
static int		g_NYFeedCamIgnoreReturnToOriginForMatchingLocations; 

#ifndef _RELEASE
CMenuMPNewYorkFeed* CMenuMPNewYorkFeed::s_menuMPNewYorkFeed = NULL; 
#endif // #ifndef _RELEASE

//////////////////////////////////////////////////////////////////////////

// TEMP -Until blaze backend sorted (WIP), we may receive our own feed items, so the creator may be us!
void SetUserNameStringIfLocalUserIsCreator(TLobbyUserNameString &playerName, const SReceivedFeedItem& feedItem)
{
	ICryLobbyService* pLobbyService = gEnv->pLobby->GetLobbyService();
	if(pLobbyService)
	{
		unsigned int localPlayerControllerDeviceIndex = g_pGame->GetExclusiveControllerDeviceIndex();
		CryUserID localUserId = pLobbyService->GetUserID(localPlayerControllerDeviceIndex);
		if(feedItem.creatorId == localUserId)
		{
			CGameLobby* pGameLobby = g_pGame->GetGameLobby();
			if (pGameLobby)
			{
				CryFixedStringT<DISPLAY_NAME_LENGTH> displayName;
				pGameLobby->GetLocalUserDisplayName(displayName);
				if(!displayName.empty())
				{
					playerName = displayName.c_str(); 
				}
			}
		}
	}
}

bool GetFriendName(TLobbyUserNameString &playerName, const CryUserID& userId)
{
	if(userId != CryUserInvalidID)
	{
		if (CGameFriendsMgr *pGameFriendsMgr = g_pGame->GetGameFriendsMgr())
		{
			SGameFriendsList &friendsList   = pGameFriendsMgr->GetFriendsList();
			SGameFriendData* pFriendData    = friendsList.GetFriendDataByCryUser(userId);

			// Only create the feed entry if we've found the friend it's for
			if (pFriendData && pFriendData->m_havename)
			{
				playerName = pFriendData->m_name.c_str();
				return true;
			}
#if ENABLE_HUD_EXTRA_DEBUG
			else if (g_pGame->GetHUD()->GetCVars()->menu_useTestData)
			{
				playerName = "DummyName";
				return true;
			}
#endif
		}
	}
	return false; 
}


#if ENABLE_HUD_EXTRA_DEBUG
// Add random dummy feed items
void DebugProcessNewFeedItemsReceived(const int useTestData, TFeedItemList &feedItems)
{
	for (int i=0; i<useTestData; ++i)
	{
		SReceivedFeedItem dummyFeedItem; 
		if(CMenuMPNewYorkFeed::PopulateDummyFeedItem(dummyFeedItem, static_cast<EFeedItemType>((cry_rand()%eItemType_Max))))
		{
			feedItems.push_back(dummyFeedItem); 
		}
	}
}
#endif

#ifndef _RELEASE
void PushBackOverrideFeedItem(TFeedItemList& feedItemList)
{
	CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
	const char* szOverrideMsg = pCvars->hud_nyfeed_overridemsg->GetString();
	if (szOverrideMsg[0])
	{
		SReceivedFeedItem overrideFeedItem; 
		if(CMenuMPNewYorkFeed::PopulateDummyFeedItem(overrideFeedItem, static_cast<EFeedItemType>(CLAMP(pCvars->hud_nyfeed_overridemsg_type->GetIVal(),0,eItemType_Max-1))))
		{
			string overrideMessage;
			overrideMessage = CHUDUtils::LocalizeString(szOverrideMsg); // Localise if starts with '@' else leave unchanged if entered directly in desired language. 
			strcpy_s(overrideFeedItem.pString, IC3_MAX_FEEDSTR_LENGTH, overrideMessage.c_str());
			feedItemList.push_back(overrideFeedItem); 
		}
	}
}
#endif // #ifndef _RELEASE


//////////////////////////////////////////////////////////////////////////
// CMenuMPNewYorkFeed
//////////////////////////////////////////////////////////////////////////
CMenuMPNewYorkFeed::CMenuMPNewYorkFeed()
	: m_pFlashPlayer(NULL)
	, m_pFeedObjectRoot(NULL)
	, m_state(EState_AtOrigin)
	, m_currentFeedItemIndex(-1)
	, m_stateTimer(0.0f)
	, m_timeShouldTakeToReturnToOrigin(0.0f)
	, m_pLastMapLocation(NULL)
	, m_bNewFeedItemsReceived(false)
	, m_bForceFeedRefresh(false)
	, m_bAllCurrentFeedItemsShown(false)
	, m_weaponModelFeedA(CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
	, m_weaponModelFeedB(CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
{
#ifndef _RELEASE
	if(!s_menuMPNewYorkFeed)
	{
		s_menuMPNewYorkFeed = this; 
	}

	m_lastForcedCycleLocation = 0; 
#endif // #ifndef _RELEASE
}

CMenuMPNewYorkFeed::~CMenuMPNewYorkFeed()
{
	IConsole* pConsole = gEnv->pConsole;
	if (pConsole)
	{

#ifndef _RELEASE
		pConsole->UnregisterVariable("g_NYFeedDebugCam");
		pConsole->UnregisterVariable("g_NYFeedDebugCamForceCycleLocations");
		pConsole->UnregisterVariable("g_NYFeedDebugCamForcedLocation");
		pConsole->RemoveCommand("DumpFeedItems");
#endif 

		pConsole->UnregisterVariable("g_NYFeedCamIgnoreReturnToOriginForMatchingLocations");
		pConsole->UnregisterVariable("g_NYFeedCamTimeToStayAtLocation");
		pConsole->UnregisterVariable("g_NYFeedCamTimeToStayAtOrigin");
		pConsole->UnregisterVariable("g_NYFeedBarShowTime");
		pConsole->UnregisterVariable("g_NYFeedBarShowTimePerBroadcastCharacter");
		pConsole->UnregisterVariable("g_NYFeedBarTypeSpeed");
	}
}

void CMenuMPNewYorkFeed::Initialize(const XmlNodeRef paramNode)
{
	m_cachedFeedItems.clear(); 

	// Register cvars
#ifndef _RELEASE
	REGISTER_CVAR(g_NYFeedDebugCam, 0, 0, "Dumps debug info to CryWatch for cam");
	REGISTER_CVAR(g_NYFeedDebugCamForceCycleLocations, 0, 0, "Location overrides for feed items (forces locations to cycle 1-11)");
	REGISTER_CVAR(g_NYFeedDebugCamForcedLocation, -1, 0, "Absolute Location override for feed items (forces locations to fix at 1-11) value < 0 disables");
	REGISTER_COMMAND("ForceFeedRefresh", (ConsoleCommandFunc)ForceFeedRefreshCommand, 0, "Force feed to grab fresh list of feed items from NYFeed Mgr");
#endif // #ifndef _RELEASE

	REGISTER_CVAR(g_NYFeedCamTimeToStayAtLocation, 5.0f, 0, "Time to remain at location before zooming back out to origin");
	REGISTER_CVAR(g_NYFeedCamTimeToStayAtOrigin, 1.0f, 0, "Time to remain at origin before zooming in to next location");
	REGISTER_CVAR(g_NYFeedCamIgnoreReturnToOriginForMatchingLocations, 1, 0, "Whether to stay at location if the next feed is the same one");
	REGISTER_CVAR(g_NYFeedBarShowTime, 12.0f, 0, "Time to remain on feed items on the NYFeed Bar");
	REGISTER_CVAR(g_NYFeedBarShowTimePerBroadcastCharacter, 0.1f, 0, "Time to show broadcast messages for (per character)");
	REGISTER_CVAR(g_NYFeedBarTypeSpeed, 30.0f, 0, "Speed to type out feed items on the NYFeed Bar. In chars/sec");
}

void CMenuMPNewYorkFeed::Announce(IFlashPlayer* pPlayer)
{
	if (CNYFeedMgr *pNYFeed = g_pGame->GetNYFeedMgr())
	{
		pNYFeed->SetFeedPushedListener(this);
	}

	if (CPatchPakManager *pPatchPakManager = g_pGame->GetPatchPakManager())
	{
		pPatchPakManager->RegisterPatchPakManagerEventListener(this);
	}

	FE_FLASHVAROBJ_REG(pPlayer, "_root.NewYorkFeed", m_pFeedObjectRoot);

	m_pFlashPlayer = pPlayer;

	SFlashVarValue pArgs[2] = { true, true };
	m_pFeedObjectRoot->Invoke("ShowNewYorkFeed", pArgs, 2);

	// Get 3d model slots
	m_weaponModelFeedA = CMenuRender3DModelMgr::kAddedModelIndex_Invalid;
	m_weaponModelFeedB = CMenuRender3DModelMgr::kAddedModelIndex_Invalid;
	if (CMenuRender3DModelMgr *pModelMgr = CMenuRender3DModelMgr::GetInstance())
	{
		pModelMgr->GetModelIndexFromName("FeedA", m_weaponModelFeedA);
		pModelMgr->GetModelIndexFromName("FeedB", m_weaponModelFeedB);
	}

	m_stateTimer = 3.f;
	m_state = EState_AtOrigin;
	m_currentFeedItemIndex = -1; 
	m_pLastMapLocation = NULL;

	UpdateCachedFeedList();
}

void CMenuMPNewYorkFeed::Close()
{
	ZoomToOrigin();

	SFlashVarValue pArgs[2] = { false, false };
	m_pFeedObjectRoot->Invoke("ShowNewYorkFeed", pArgs, 2);

	FE_FLASHOBJ_SAFERELEASE(m_pFeedObjectRoot);

	if (CNYFeedMgr *pNYFeed = g_pGame->GetNYFeedMgr())
	{
		pNYFeed->SetFeedPushedListener(NULL);
	}	
	
	if (CPatchPakManager *pPatchPakManager = g_pGame->GetPatchPakManager())
	{
		pPatchPakManager->UnregisterPatchPakManagerEventListener(this);
	}

	m_pFlashPlayer = NULL;
}

void CMenuMPNewYorkFeed::UpdateCachedFeedList()
{
	m_cachedFeedItems.clear(); 
	m_pLastMapLocation = NULL;

	if (m_pFlashPlayer)
	{
#if ENABLE_HUD_EXTRA_DEBUG
		CHUD* pHUD = g_pGame->GetHUD();
		const int useTestData = pHUD ? pHUD->GetCVars()->menu_useTestData : 0;
		if (useTestData)
		{
			DebugProcessNewFeedItemsReceived(useTestData, m_cachedFeedItems);

			m_currentFeedItemIndex		  = -1; 
			m_bAllCurrentFeedItemsShown = false; 
		}
		else
#endif //~ENABLE_HUD_EXTRA_DEBUG
		{
			ProcessNewFeedItemsReceived(); 
		}
	}

	if( CNYFeedMgr* pFeed = g_pGame->GetNYFeedMgr() )
	{
		pFeed->CheckFriendCountAward();
	}
}



/*static*/ bool CMenuMPNewYorkFeed::CreateFeedFlashObjectFromFeedItem(const SReceivedFeedItem& feedItem, IFlashVariableObject *pNewObject)
{
	bool bSuccess = false;

	// Time
	FeedItemTimeString timeString;
	CNYFeedMgr::GetTimeSinceItemCreatedString( feedItem, timeString );
	pNewObject->SetMember("m_timeStr", timeString.c_str());

	// Subsequent logic can behave as it would with fully localized data
	if(feedItem.type == eItemType_Accomplishment)
	{
		bSuccess = CreateFeedFlashObjectFromAccomplishment(feedItem, pNewObject);
	}
	else if(feedItem.type == eItemType_Promotion)
	{
		bSuccess = CreateFeedFlashObjectFromPromotion(feedItem, pNewObject);
	}
	else if(feedItem.type == eItemType_Unlock )
	{
		bSuccess = CreateFeedFlashObjectFromUnlock(feedItem, pNewObject);
	}
	else
	{
		bSuccess = CreateFeedFlashObjectFromBroadcast(feedItem, pNewObject); 
	}

	return bSuccess;
}

//-------------------------------------------------------------------------
int SplitBroadcastString( const char* pSource, string* pTitle, string* pBody )
{
	int nElements = 0;
	if( pSource )
	{
		nElements++;
		char trimString[ IC3_MAX_FEEDSTR_LENGTH ];

		//copy string to trim string, look for pipe.
		cry_strncpy( trimString, pSource, IC3_MAX_FEEDSTR_LENGTH );
		if( char* splitpoint = strstr( trimString, "|" ) )
		{
			nElements++;

			if( pTitle )
			{
				*splitpoint = '\0';
				*pTitle = trimString;
			}

			if( pBody )
			{
				*pBody = (splitpoint+1);
			}
		}
		else
		{
			if( pBody )
			{
				*pBody = pSource;
			}
		}
	}

	return nElements;
}


/*static*/ bool CMenuMPNewYorkFeed::CreateFeedFlashObjectFromBroadcast(const SReceivedFeedItem &feedItem, IFlashVariableObject *pNewObject)
{
	pNewObject->SetMember("m_type", UI_NEWYORKFEED_TYPE_BROADCAST);

	uint32 iconId = feedItem.mUserData[ eUDIndex_Broadcast_Icon ]; // TODO: We need to support maybe icons on broadcasts

	pNewObject->SetMember("m_icon",iconId);

	string titleString;
	string bodyString;

	int nElements = SplitBroadcastString( feedItem.pString, &titleString, &bodyString );

	if( nElements > 1 )
	{
		pNewObject->SetMember("m_heading", titleString.c_str() ); 
		pNewObject->SetMember("m_description", bodyString.c_str() );
	}
	else
	{
		pNewObject->SetMember("m_heading", "@ui_nyfeed_type_broadcast");
		pNewObject->SetMember("m_description", bodyString.c_str() );
	}

	return true;
}


/*static*/ bool CMenuMPNewYorkFeed::CreateFeedFlashObjectFromPromotion(const SReceivedFeedItem& feedItem, IFlashVariableObject *pNewObject)
{
	TLobbyUserNameString playerName;

	GetFriendName(playerName, feedItem.creatorId);				  // we can eventually expect to always be given a valid CryUserId at this point 
	SetUserNameStringIfLocalUserIsCreator(playerName, feedItem);  // TEMP - Until blaze backend sorted (WIP)

	if (!playerName.empty())
	{
		const int   numExpectedUserDatas = eUDIndex_Promotion_Max; 
		if(feedItem.numUserData >= numExpectedUserDatas)
		{
			pNewObject->SetMember("m_type", UI_NEWYORKFEED_TYPE_PROMOTION);
			pNewObject->SetMember("m_heading", playerName.c_str());

			// Rank Info
			const int rankInt = feedItem.mUserData[eUDIndex_Promotion_Rank];
			const int reincarnationsInt = feedItem.mUserData[eUDIndex_Promotion_Reincarnation];
			pNewObject->SetMember("m_rank", rankInt);
			pNewObject->SetMember("m_reincationations", rankInt); 

			CryFixedStringT<4> rankStr;
			rankStr.Format("%02d", rankInt);
			pNewObject->SetMember("m_rankStr", rankStr.c_str());

			// Message
			pNewObject->SetMember("m_description", feedItem.pString); 
			pNewObject->SetMember("m_contextStr", "@ui_nyfeed_promotion_context");

			return true;
		}
		else
		{
			CryLog("NYFeed UI : Not showing feed entry for promotion feed item, as no rank userdata present");
		}
	}
	else
	{
		CryLog("NYFeed UI : Not showing feed entry for %s and name hasn't been found in the friends list.", feedItem.creatorId.get()->GetGUIDAsString().c_str());
	}

	return false;
}

/*static*/ bool CMenuMPNewYorkFeed::CreateFeedFlashObjectFromUnlock(const SReceivedFeedItem& feedItem, IFlashVariableObject *pNewObject)
{
	TLobbyUserNameString playerName;

	GetFriendName(playerName, feedItem.creatorId);				  // we can eventually expect to always be given a valid CryUserId at this point 
	SetUserNameStringIfLocalUserIsCreator(playerName, feedItem);  // TEMP - Until blaze backend sorted (WIP)

	if (!playerName.empty())
	{
		const int   numExpectedUserDatas = eUDIndex_Unlock_Max; 
		if(feedItem.numUserData >= numExpectedUserDatas)
		{
			pNewObject->SetMember("m_type", UI_NEWYORKFEED_TYPE_UNLOCK);
			pNewObject->SetMember("m_heading", playerName.c_str());

			CryFixedStringT<32> unlockName;
			int unlockType = feedItem.mUserData[ eUDIndex_Unlock_Type ];

			if( unlockType == eUT_Attachment )
			{
				if( CEquipmentLoadout* pEquipmentLoadout = g_pGame->GetEquipmentLoadout() )
				{
					if( const CEquipmentLoadout::SEquipmentItem* pUnlockItem = pEquipmentLoadout->GetItemByName( feedItem.pString ) )
					{
						unlockName.Format( pUnlockItem->m_displayName.c_str() );
					}
				}
			}
			else
			{
				SUnlock::GetUnlockDisplayString( (EUnlockType)unlockType, feedItem.pString, unlockName );	
			}

			const bool bIsPerk = (unlockType==eUT_Perk);
			pNewObject->SetMember("m_bIsPerk", bIsPerk);
			if (bIsPerk)
			{
				pNewObject->SetMember("m_perkName", feedItem.pString);
				pNewObject->SetMember("m_perkTier", feedItem.mUserData[ eUDIndex_Unlock_PerkTier ] );	// TODO: We need the perk tier
			}

			const bool bIsWeapon = (unlockType==eUT_Weapon ||unlockType==eUT_Attachment);
			pNewObject->SetMember("m_bIsWeapon", bIsWeapon); 

			// Message
			pNewObject->SetMember("m_description", unlockName.c_str() ); 
			pNewObject->SetMember("m_contextStr", "@ui_nyfeed_unlock_context");

			return true;
		}
		else
		{
			CryLog("NYFeed UI : Not showing feed entry for unlock feed item, as no unlock userdata present");
		}
	}
	else
	{
		CryLog("NYFeed UI : Not showing feed entry for %s and name hasn't been found in the friends list.", feedItem.creatorId.get()->GetGUIDAsString().c_str());
	}

	return false;
}

/*static*/ bool CMenuMPNewYorkFeed::CreateFeedFlashObjectFromAccomplishment(const SReceivedFeedItem &feedItem, IFlashVariableObject *pNewObject) 
{
	TLobbyUserNameString playerName;
	GetFriendName(playerName, feedItem.creatorId);				  
	SetUserNameStringIfLocalUserIsCreator(playerName, feedItem);  // TEMP - Until blaze backend sorted (WIP)

	if( !playerName.empty() )
	{

		int subtype = feedItem.mUserData[ eUDIndex_Accomplishment_Subtype ];

		if( subtype == eAS_Challenge || subtype == eAS_WorthyStat )
		{
			const int   numExpectedUserDatas = eUDIndex_Challenge_Max; 
			if( feedItem.numUserData >= numExpectedUserDatas )
			{
				pNewObject->SetMember("m_type", UI_NEWYORKFEED_TYPE_ACCOMPLISHMENT);
				pNewObject->SetMember("m_heading", playerName.c_str());

				// Message
				string titleStr;
				pNewObject->SetMember("m_title", titleStr.c_str());
				pNewObject->SetMember("m_description", feedItem.pString);
				pNewObject->SetMember("m_contextStr", "@ui_nyfeed_accomplishment_context");
				pNewObject->SetMember("m_icon", "@sa_fun_category"); // SA Icon used for challenges

				return true;
			}
			else
			{
				CryLog("NYFeed UI : Not showing feed entry for challenge feed item, as required userdata not present");
			}
		}
		else if( subtype == eAS_SkillAssessment )
		{
			const int   numExpectedUserDatas = eUDIndex_SkillAssessment_Max; 
			if( feedItem.numUserData >= numExpectedUserDatas )
			{
				pNewObject->SetMember("m_type", UI_NEWYORKFEED_TYPE_ACCOMPLISHMENT);
				pNewObject->SetMember("m_heading", playerName.c_str());

				// Message
				string titleStr;
				pNewObject->SetMember("m_title", titleStr.c_str());
				pNewObject->SetMember("m_description", feedItem.pString);
				pNewObject->SetMember("m_contextStr", "@ui_nyfeed_skill_assessment_context");

				uint32 uniqueId = feedItem.mUserData[ eUDIndex_SkillAssessment_ID ];

				if (CSkillAssessments* pSkillAssessments = g_pGame->GetSkillAssessments())
				{
					if( const CSkillAssessments::SGroup* pGroup = pSkillAssessments->GetGroupByUniqueID( uniqueId ) )
					{
						const uint32 numSets = pSkillAssessments->GetSetCount();
						if (pGroup->m_setIndex >= 0 && pGroup->m_setIndex < (int)numSets)
						{
							if( const CSkillAssessments::SSet* pSet = pSkillAssessments->GetSet( pGroup->m_setIndex ) )
							{
								if (pSet->m_uiGroupName.empty())
								{
									pNewObject->SetMember("m_icon", pSet->m_name.c_str());
								}
								else
								{
									pNewObject->SetMember("m_icon", pSet->m_uiGroupName.c_str());
								}
							}
						}
					}
				}

				return true;
			}
			else
			{
				CryLog("NYFeed UI : Not showing feed entry for skill assessment feed item, as required userdata not present");
			}
		}
	}
	return false;
}

bool CMenuMPNewYorkFeed::HandleCommand(const char* szCommand, const char* szArgs, void* pUserData)
{
	if (!strcmp(szCommand, "mp_nyfeed_update_dogtag"))
	{
			CDogTagFlashObject dogTagFlashVars;
		CryFixedStringT<128> path = szArgs;
		path.append(".");
		dogTagFlashVars.InitWithPath(m_pFlashPlayer, path.c_str());

		const int numFeedItems = m_cachedFeedItems.size();
		if (m_currentFeedItemIndex >= 0 && m_currentFeedItemIndex < numFeedItems)
		{
			SReceivedFeedItem& feedItem = m_cachedFeedItems[m_currentFeedItemIndex];
			if( feedItem.type != eItemType_Broadcast && feedItem.type != eItemType_Unknown )
			{
				CDogtag::STagInfo dogtag = CDogTagProgression::GetDogtagInfoFromUInt32( feedItem.mUserData[ eUDIndex_Dogtag ] );
				// Currently we don't show rank & name on the dogtag, so there's no point setting it here. That could change though..

				dogTagFlashVars.ShowDogtag(dogtag, false);
			}
			else
			{
				CryLog("NYFeed UI : trying to update a dogtag for a feed item which doesn't support it.");
				dogTagFlashVars.HideDogtag();
			}
		}
		else
		{
			CryLog("NYFeed UI : unable to find dogtag to show");
			dogTagFlashVars.HideDogtag();
		}

		dogTagFlashVars.Clear(false);
	}
	else if (!strcmp(szCommand, "mp_nyfeed_update_weapon"))
	{
		if (CMenuRender3DModelMgr *pModelMgr = CMenuRender3DModelMgr::GetInstance())
		{
			const int numFeedItems = m_cachedFeedItems.size();
			if (m_currentFeedItemIndex >= 0 && m_currentFeedItemIndex < numFeedItems)
			{
				SReceivedFeedItem& feedItem = m_cachedFeedItems[m_currentFeedItemIndex];
				if (feedItem.type == eItemType_Unlock)
				{
					const int unlockType = static_cast<int>( feedItem.mUserData[ eUDIndex_Unlock_Type ] );
					if (unlockType == eUT_Weapon || unlockType == eUT_Attachment)
					{
						if (CItemSharedParams * pItemSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(feedItem.pString, false))
						{
							if (const SGeometryDef* pGeomDef = pItemSharedParams->GetGeometryForSlot(eIGS_ThirdPerson))
							{
								const bool bFeedA = (atoi(szArgs)!=0);
								CMenuRender3DModelMgr::TAddedModelIndex modelIndex = bFeedA ? m_weaponModelFeedA : m_weaponModelFeedB;
								if (modelIndex != CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
								{
									pModelMgr->UpdateModel(modelIndex, pGeomDef->modelPath.c_str(), pGeomDef->material.c_str(), true);
								}
							}
						}
					}
				}
			}
		}
	}

	return false;
}


void CMenuMPNewYorkFeed::UpdateAtCurrentLocation( SReceivedFeedItem& feedItem )
{
	if(m_pFlashPlayer)
	{
		if (CNYFeedMgr *pNYFeed = g_pGame->GetNYFeedMgr())
		{
			// Record state
			m_state 					= EState_AtLocation; 
			m_stateTimer 			= 0.1f; 

			IFlashVariableObject *pNewObject = NULL;
			if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
			{
				const bool bSuccess = CreateFeedFlashObjectFromFeedItem(feedItem, pNewObject);  
				if (bSuccess)
				{
					m_pFeedObjectRoot->SetMember("m_invokeObject", (const IFlashVariableObject *)pNewObject);
					m_pFeedObjectRoot->Invoke0("UpdateAtCurrentLocation");

					m_stateTimer 			= g_NYFeedCamTimeToStayAtLocation; 

					// DEBUG 
#ifndef _RELEASE
					if(g_NYFeedDebugCam)
					{
						CryLog("[NYFEED - CAM] -------------------------------------");
						CryLog("[NYFEED - CAM] --------- UPDATING FEED AT CURRENT LOCATION ---------");
						CryLog("[NYFEED - CAM] - Dumping CORE data for next feed item!:");
						feedItem.DumpInfo(); 
						CryLog("[NYFEED - CAM] -------------------------------------");
					}
#endif // #ifndef _RELEASE
				}
				SAFE_RELEASE(pNewObject); // MUST release
			}
		}
	}
}

void CMenuMPNewYorkFeed::ZoomToLocation( SReceivedFeedItem& feedItem )
{
	if(m_pFlashPlayer)
	{
		if (CNYFeedMgr *pNYFeed = g_pGame->GetNYFeedMgr())
		{
			const SFeedMapLocation* pMapLocationData = pNYFeed->GetMapLocationData(feedItem); 

			// Allow CVar overrides to force a) Location cycle b) Fixed specific location
#ifndef _RELEASE
			if(g_NYFeedDebugCamForceCycleLocations || (g_NYFeedDebugCamForcedLocation >= 0))
			{
				++m_lastForcedCycleLocation;
				if(m_lastForcedCycleLocation > pNYFeed->GetNumMapLocationDatas())
				{
					m_lastForcedCycleLocation = 0; 
				}

				pMapLocationData = pNYFeed->GetMapLocationData(g_NYFeedDebugCamForcedLocation >= 0 ? static_cast<uint8>(g_NYFeedDebugCamForcedLocation) : m_lastForcedCycleLocation);
			}
#endif //#ifndef _RELEASE

			// Record state (if it fails)
			m_stateTimer 						= 0.1f;
			m_state 								= EState_AtOrigin; 
			m_pLastMapLocation 			= pMapLocationData;

			if(pMapLocationData)
			{
				IFlashVariableObject *pNewObject = NULL;
				if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
				{
					const bool bSuccess = CreateFeedFlashObjectFromFeedItem(feedItem, pNewObject);
					if (bSuccess)
					{
						// Grab localized map name + globalMap id (e.g. ny or island dlc) + map image name
						CryFixedWStringT<32> levelName; 
						CryFixedStringT<128> mapImagePath;
						CryFixedStringT<128> minimapImagePath;

						if(feedItem.type == eItemType_Broadcast)
						{
							levelName = L"Broadcast"; // hack - localise this once finalised what we actually want to show for broadcasts
						}
						else
						{
							levelName = CHUDUtils::LocalizeStringW(g_pGame->GetMappedLevelName(pMapLocationData->m_mapNameStr.c_str()));

							if(CFlashFrontEnd* pFlashMenu = g_pGame->GetFlashMenu())
							{
								pFlashMenu->GetImageName(pMapLocationData->m_mapNameStr.c_str(), &mapImagePath, CFlashFrontEnd::eLSI_Preview);
								pFlashMenu->GetImageName(pMapLocationData->m_mapNameStr.c_str(), &minimapImagePath, CFlashFrontEnd::eLSI_Minimap);
							}
						}

						// Todo - get from somewhere
						const uint8 globalMapId = 0; 

						// Set data  + invoke
						SFlashVarValue locationData[13] = {
							pMapLocationData->m_flashLocationIndex
							, pMapLocationData->m_cameraPos.x
							, pMapLocationData->m_cameraPos.y
							, pMapLocationData->m_cameraPos.z
							, pMapLocationData->m_cameraRot.x
							, pMapLocationData->m_cameraRot.y
							, pMapLocationData->m_scale.x
							, pMapLocationData->m_scale.y
							, pMapLocationData->m_timeToLoc
							, levelName.c_str()
							, globalMapId
							, mapImagePath.c_str()
							, minimapImagePath.c_str()
						};

						m_pFeedObjectRoot->SetMember("m_invokeObject", (const IFlashVariableObject *)pNewObject);
						m_pFeedObjectRoot->Invoke("ZoomToLocation", locationData, ARRAY_COUNT(locationData) );

						// Record state
						m_stateTimer 						= pMapLocationData->m_timeToLoc;
						m_state 							= EState_ZoomingToLocation; 
						m_timeShouldTakeToReturnToOrigin 	= pMapLocationData->m_timeFromLoc; 

						// DEBUG 
#ifndef _RELEASE
						if(g_NYFeedDebugCam)
						{
							CryLog("[NYFEED - CAM] -------------------------------------");
							CryLog("[NYFEED - CAM] --------- ZOOM TO LOCATION ---------");
							CryLog("[NYFEED - CAM] - Dumping CORE data for next feed item!:");
							feedItem.DumpInfo(); 
							CryLog("[NYFEED - CAM] - Dumping LOCATION data for next feed item!:"); 
							pMapLocationData->DumpInfo();
							CryLog("[NYFEED - CAM] -------------------------------------");
						}
#endif // #ifndef _RELEASE
					}

					SAFE_RELEASE(pNewObject); // MUST release
				}
			}
		}
	}
}


void CMenuMPNewYorkFeed::ZoomToOrigin()
{
	if(m_pFlashPlayer)
	{
		if (CNYFeedMgr *pNYFeed = g_pGame->GetNYFeedMgr())
		{
			// TODO - once we have DLC we need to know which map we are on and get the appropriate origin
			const uint8 mapIndex = 0; 

			const SFeedMapLocation* pMapLocationData = pNYFeed->GetMapOriginData(mapIndex); 
			if(pMapLocationData)
			{
				SFlashVarValue locationData[9] = {
					(m_pLastMapLocation ? m_pLastMapLocation->m_flashLocationIndex : 0) // The location we *were* just at (so flash can turn off anims etc as we zoom out and remove focus from it)
					, pMapLocationData->m_cameraPos.x
					, pMapLocationData->m_cameraPos.y
					, pMapLocationData->m_cameraPos.z
					, pMapLocationData->m_cameraRot.x
					, pMapLocationData->m_cameraRot.y
					, pMapLocationData->m_scale.x
					, pMapLocationData->m_scale.y
					, m_timeShouldTakeToReturnToOrigin
				};

				m_pFeedObjectRoot->Invoke("ZoomToOrigin", locationData, ARRAY_COUNT(locationData) );

				// Set state timer
				m_stateTimer = m_timeShouldTakeToReturnToOrigin;
				m_state = EState_ZoomingToOrigin; 
			}
		}
	}
}

void CMenuMPNewYorkFeed::Update( float frameTime )
{
	// timer logic - common to all states
	bool bStateTimerExpired = false; 
	if(m_stateTimer >= 0.0f)
	{
		m_stateTimer -= frameTime; 
		if(m_stateTimer < 0.0f)
		{
			bStateTimerExpired = true;
		}
	}

	switch(m_state)
	{
	case EState_AtOrigin:
		{
			UpdateState_AtOrigin(bStateTimerExpired);
			break;
		}
		
	case EState_ZoomingToLocation:
		{
			// Will reach here when 'timetoLoc' has expired
			UpdateState_ZoomingToLocation(bStateTimerExpired);
			break;
		}
		
	case EState_AtLocation:
		{
			UpdateState_AtLocation(bStateTimerExpired);
			break;
		}
		
	case EState_ZoomingToOrigin:
		{
			UpdateState_ZoomingToOrigin(bStateTimerExpired);
			break;
		}
	}

	// DEBUG OUTPUT
#ifndef _RELEASE
	DebugUpdate(); 
#endif // #ifndef _RELEASE
}

void CMenuMPNewYorkFeed::ProcessNewFeedItemsReceived()
{
	CNYFeedMgr *pNYFeed = g_pGame->GetNYFeedMgr();
	if(pNYFeed)
	{
		m_cachedFeedItems.clear(); 

		CPatchPakManager *pPatchPakManager = g_pGame->GetPatchPakManager();
		if (pPatchPakManager && pPatchPakManager->AreUpdatedPermissionsAvailable())
		{
			SReceivedFeedItem patchAvailableFeedItem;
	
			CryFixedStringT<IC3_MAX_FEEDSTR_LENGTH-1> patchString = CHUDUtils::LocalizeString("@ui_nyfeed_new_patch_available_broadcast"); 
			strncpy(patchAvailableFeedItem.pString, patchString, IC3_MAX_FEEDSTR_LENGTH); 
			patchAvailableFeedItem.pString[IC3_MAX_FEEDSTR_LENGTH-1]=0;

			patchAvailableFeedItem.numUserData=0;
			patchAvailableFeedItem.creationTime = pPatchPakManager->TimeThatUpdatedPermissionsBecameAvailable();
			patchAvailableFeedItem.type = eItemType_Broadcast; 
	
			CRY_ASSERT(pNYFeed->GetMapLocationData(patchAvailableFeedItem));
			if(pNYFeed->GetMapLocationData(patchAvailableFeedItem))
			{
				m_cachedFeedItems.push_back(patchAvailableFeedItem); 
			}
		}
		else
		{

			// Special case. If debug cvar set, we want to repeatedly refresh EVERY TIME
#ifndef _RELEASE
			CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
			const char* szOverrideMsg = pCvars->hud_nyfeed_overridemsg->GetString();
			if (szOverrideMsg[0])
			{
				PushBackOverrideFeedItem(m_cachedFeedItems); 
			}
			else
			{
#endif // #ifndef _RELEASE

				// Feed Items
				const TFeedItemList& feedItems = pNYFeed->GetFeedItems(); 
				TFeedItemList::const_iterator feedItemIter    = feedItems.begin();
				TFeedItemList::const_iterator feedItemIterEnd = feedItems.end();
				for (;feedItemIter!=feedItemIterEnd;++feedItemIter)
				{
					// Copy all VALID feed items (so when feed updated from blaze we can choose to finish showing old items first rather than switching mid flow).
					const SReceivedFeedItem& feedItem = (*feedItemIter);
					if(pNYFeed->GetMapLocationData(feedItem))
					{
						m_cachedFeedItems.push_back(feedItem); 
					}
				}

#ifndef _RELEASE
			} // if (szOverrideMsg[0])
#endif // #ifndef _RELEASE

		}

		m_currentFeedItemIndex		  = -1; 
		m_bAllCurrentFeedItemsShown = false; 

	}
}

#ifndef _RELEASE
/*static*/ bool CMenuMPNewYorkFeed::PopulateDummyFeedItem(SReceivedFeedItem& dummyFeedItem, const EFeedItemType messageType)
{
	unsigned int localPlayerControllerDeviceIndex = g_pGame->GetExclusiveControllerDeviceIndex();
	CryUserID localUserId = gEnv->pLobby->GetLobbyService()->GetUserID(localPlayerControllerDeviceIndex);

	dummyFeedItem.creatorId = localUserId; 

	time_t currentTime;
	time(&currentTime);
	dummyFeedItem.creationTime = (int)currentTime - cry_rand()%60000;

	const uint32 randomMapIndex = cry_rand()%5;
	dummyFeedItem.mUserData[ eUDIndex_MapLocation ] = randomMapIndex;

	uint32 dogTagInfo;
	CDogTagProgression::SetDogtagInfoToUInt32( dogTagInfo, 10, 0, 0, 3, 1 );
	dummyFeedItem.mUserData[ eUDIndex_Dogtag ] = dogTagInfo;

	switch (messageType)
	{
	case eItemType_Broadcast:
		{
			static uint32 count = 0; 
			++count; 
			dummyFeedItem.type = eItemType_Broadcast; 
			strcpy_s(dummyFeedItem.pString, IC3_MAX_FEEDSTR_LENGTH, string().Format("Broadcast message %d", count).c_str());
		}
		break;
	case eItemType_Promotion:
		{
			dummyFeedItem.type = eItemType_Promotion;

			// Simulate fully localised message
			const int rankInt = MAX(cry_rand()%50, 1); 
			const int reincarnationsInt = cry_rand()%10; 
			string rankStr    = CryStringUtils::toString(rankInt);
			const char* rankName = CPlayerProgression::GetInstance()->GetRankName(rankInt, false);

			string rankStrFull;
			rankStrFull = CHUDUtils::LocalizeString( "@ui_nyfeed_promotion_rank", rankStr.c_str(), rankName );

			string rankMessage;
			rankMessage = CHUDUtils::LocalizeString( "@ui_nyfeed_promotion_msg", rankStrFull );

			strcpy_s(dummyFeedItem.pString, IC3_MAX_FEEDSTR_LENGTH, rankMessage.c_str());

			// Simulate expected User data
			dummyFeedItem.numUserData = eUDIndex_Promotion_Max;
			dummyFeedItem.mUserData[eUDIndex_Promotion_Rank] = rankInt; 
			dummyFeedItem.mUserData[eUDIndex_Promotion_Reincarnation] = reincarnationsInt; 
		}
		break;
	case eItemType_Accomplishment:
		{
			dummyFeedItem.type = eItemType_Accomplishment; 
			dummyFeedItem.mUserData[ eUDIndex_Accomplishment_Subtype ] = cry_rand()%3;

			if( dummyFeedItem.mUserData[ eUDIndex_Accomplishment_Subtype ] == eAS_Challenge || dummyFeedItem.mUserData[ eUDIndex_Accomplishment_Subtype ] == eAS_WorthyStat )
			{
				CryFixedStringT<32> target;
				const char *pDescription	  = "@sa_hmg_kills_desc";
				const char *pDescriptionParam = target.Format("%d", 5);
				CryFixedStringT<IC3_MAX_FEEDSTR_LENGTH-1> descriptionString = CHUDUtils::LocalizeString(pDescription,pDescriptionParam); 

				strcpy_s(dummyFeedItem.pString, IC3_MAX_FEEDSTR_LENGTH, descriptionString.c_str());

				dummyFeedItem.mUserData[ eUDIndex_Challenge_ID ] = 10;
				dummyFeedItem.mUserData[ eUDIndex_Challenge_Val ] = 5;
				dummyFeedItem.mUserData[ eUDIndex_Challenge_XP ] = 1234;

				dummyFeedItem.numUserData = eUDIndex_Challenge_Max; 
			}
			else if( dummyFeedItem.mUserData[ eUDIndex_Accomplishment_Subtype ] == eAS_SkillAssessment )
			{
				CryFixedStringT<32> target;
				const char *pDescription	  = "@sa_hmg_kills_desc";
				const char *pDescriptionParam = target.Format("%d", 5 );

				CryFixedStringT<IC3_MAX_FEEDSTR_LENGTH-1> descriptionString = CHUDUtils::LocalizeString(pDescription,pDescriptionParam); 
				strcpy_s(dummyFeedItem.pString, IC3_MAX_FEEDSTR_LENGTH, descriptionString.c_str());

				// Setup feed item request (string Id @ params required to localize)
				dummyFeedItem.type = eItemType_Accomplishment; 

				dummyFeedItem.mUserData[ eUDIndex_Icon ] = FEED_ICONS_SKILL_ASSESSMENT_ID;

				dummyFeedItem.mUserData[ eUDIndex_Accomplishment_Subtype ] = eAS_SkillAssessment;
				dummyFeedItem.mUserData[ eUDIndex_SkillAssessment_ID ] = gEnv->pSystem->GetCrc32Gen()->GetCRC32Lowercase("@sa_dogtagcollect");
				dummyFeedItem.mUserData[ eUDIndex_SkillAssessment_Level ] = cry_rand()%3;

				dummyFeedItem.numUserData = eUDIndex_SkillAssessment_Max; 
			}
		}
		break;
	case eItemType_Unlock:
		{
			dummyFeedItem.type = eItemType_Unlock; 

			const int unlockType = ((cry_rand()%2) ? eUT_Weapon : eUT_Perk);
			const int randUnlock = cry_rand()%2;
			const int perkTier = cry_rand()%3;
			strcpy_s(dummyFeedItem.pString, IC3_MAX_FEEDSTR_LENGTH, (unlockType==eUT_Weapon)?(randUnlock?"SCAR":"Jackal"):(randUnlock?"ECM":"Stamp"));

			dummyFeedItem.mUserData[ eUDIndex_Unlock_Type ] =  unlockType;
			dummyFeedItem.mUserData[ eUDIndex_Unlock_PerkTier ] =  perkTier;
			dummyFeedItem.mUserData[ eUDIndex_MapLocation ] = randomMapIndex;
			dummyFeedItem.numUserData = eUDIndex_Unlock_Max; 
		}
		break;
	default:
		return false;
		break;
	};

	return true; 
}
#endif // #ifndef _RELEASE

#ifndef _RELEASE
void CMenuMPNewYorkFeed::DebugUpdate()
{
	if(g_NYFeedDebugCam>1)
	{
		CNYFeedMgr *pNYFeed = g_pGame->GetNYFeedMgr();
		if(pNYFeed)
		{
			CryWatch("[CachedFeedItems]:");
			TFeedItemList::const_iterator feedItemIter    = m_cachedFeedItems.begin();
			TFeedItemList::const_iterator feedItemIterEnd = m_cachedFeedItems.end();
			for (;feedItemIter!=feedItemIterEnd;++feedItemIter)
			{
				// Copy all VALID feed items (so when feed updated from blaze we can choose to finish showing old items first rather than switching mid flow).
				const SReceivedFeedItem& feedItem = (*feedItemIter);
				if(const SFeedMapLocation* pMapLocData = pNYFeed->GetMapLocationData(feedItem))
				{
					CryWatch("    Type:%d Map:%s - '%s'", feedItem.type, pMapLocData?pMapLocData->m_mapNameStr.c_str():"<unknown>", feedItem.pString );
				}
			}
		}
	}
	else if (g_NYFeedDebugCam>0)
	{
		CryWatch("[State]: %s", m_state == EState_AtLocation ? "EState_AtLocation" : m_state == EState_AtOrigin ? "EState_AtOrigin" : m_state == EState_ZoomingToLocation ? "EState_ZoomingToLocation" : "EState_ZoomingToOrigin");
		CryWatch("[StateTimer]: %.3f", m_stateTimer);
		CryWatch("[FeedItemIndex]: %d / %u", m_currentFeedItemIndex, m_cachedFeedItems.size());
		CryWatch("[m_timeShouldTakeToReturnToOrigin] : %.3f", m_timeShouldTakeToReturnToOrigin );
		CryWatch("[m_lastForcedLocationIndex]: %u", g_NYFeedDebugCamForcedLocation > 0 ? static_cast<uint8>(g_NYFeedDebugCamForcedLocation) :  m_lastForcedCycleLocation);

		if(m_pLastMapLocation)
		{
			CryWatch("[------]"); 
			CryWatch("[Location]: %s",m_pLastMapLocation->m_mapNameStr.c_str());
			CryWatch("[Pos]: %.3f, %.3f, %.3f",m_pLastMapLocation->m_cameraPos.x, m_pLastMapLocation->m_cameraPos.y, m_pLastMapLocation->m_cameraPos.z);
			CryWatch("[Rot]: %.3f, %.3f",m_pLastMapLocation->m_cameraRot.x, m_pLastMapLocation->m_cameraRot.y);
			CryWatch("[Scale]: %.3f, %.3f, %.3f",m_pLastMapLocation->m_scale.x, m_pLastMapLocation->m_scale.y);
			CryWatch("[Times]: <TO: %.3f>, <FROM: %.3f>",m_pLastMapLocation->m_timeToLoc, m_pLastMapLocation->m_timeFromLoc);
			CryWatch("[------]");
		}
	}
}
#endif // #ifndef _RELEASE

#ifndef _RELEASE
/*static*/ void CMenuMPNewYorkFeed::ForceFeedRefreshCommand( IConsoleCmdArgs *inArgs )
{
	if(s_menuMPNewYorkFeed)
	{
		s_menuMPNewYorkFeed->OnFeedPushed(); 
	}
}
#endif //#ifndef _RELEASE

// New feed items received!
void CMenuMPNewYorkFeed::OnFeedPushed()
{
	m_bNewFeedItemsReceived = true;

#if ! defined(_RELEASE)
	if( g_pGame->GetNYFeedMgr()->GetDebugFeedPushed() )
	{
		UpdateCachedFeedList();
	}
#endif
}

// IPatchPakManagerListener
void CMenuMPNewYorkFeed::UpdatedPermissionsNowAvailable()
{
	m_bNewFeedItemsReceived = true;
	m_bForceFeedRefresh=true;
}

void CMenuMPNewYorkFeed::UpdateState_AtOrigin( bool bStateTimerExpired )
{
	if(!m_cachedFeedItems.empty())
	{
		if(bStateTimerExpired)
		{
			// Move to next
			++m_currentFeedItemIndex;
			if(static_cast<uint8>(m_currentFeedItemIndex) >= m_cachedFeedItems.size())
			{

#ifndef _RELEASE
				CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
				const char* szOverrideMsg = pCvars->hud_nyfeed_overridemsg->GetString();
#endif // #ifndef _RELEASE

				// If already have new feed items pending, jump straight to showing the new list
				// Else give the all clear to switch as soon as any new feed items do come through
				if(m_bNewFeedItemsReceived
#ifndef _RELEASE
					|| szOverrideMsg[0]
#endif // #ifndef _RELEASE
					)
				{
					m_bNewFeedItemsReceived = false; 
					UpdateCachedFeedList(); 
				}
				else
				{
					m_bAllCurrentFeedItemsShown = true;
				}

				m_currentFeedItemIndex			= 0; 
			}

			SReceivedFeedItem& feedItem = m_cachedFeedItems[m_currentFeedItemIndex];
			ZoomToLocation(feedItem); // sets state and timer for us
		}
	}
}

void CMenuMPNewYorkFeed::UpdateState_AtLocation( bool bStateTimerExpired )
{
	CNYFeedMgr *pNYFeed = g_pGame->GetNYFeedMgr();
	if(bStateTimerExpired && pNYFeed)
	{
		// Calc next item index
		int nextItemIndex = m_currentFeedItemIndex + 1;
		if(static_cast<uint8>(nextItemIndex) >= m_cachedFeedItems.size())
		{
			nextItemIndex = 0; 
		}

#ifndef _RELEASE
		CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
		const char* szOverrideMsg = pCvars->hud_nyfeed_overridemsg->GetString();
#endif // #ifndef _RELEASE

		SReceivedFeedItem& feedItem = m_cachedFeedItems[nextItemIndex];
		const SFeedMapLocation* pNextMapLoc = pNYFeed->GetMapLocationData(feedItem);
		bool bNextFeedItemIsAtSameLocation = m_pLastMapLocation == pNextMapLoc; 

		bool forceToOrigin = m_bNewFeedItemsReceived && ( nextItemIndex == 0 );
		if(!bNextFeedItemIsAtSameLocation || !g_NYFeedCamIgnoreReturnToOriginForMatchingLocations || forceToOrigin

#ifndef _RELEASE
			|| szOverrideMsg[0]
#endif // #ifndef _RELEASE

			)
		{
			ZoomToOrigin();  // sets state and timer for us
		}
		else
		{
			// Skip returning to origin - Restart 'At Location' state immediately for next feed item
			m_currentFeedItemIndex  = nextItemIndex;

			UpdateAtCurrentLocation(feedItem);  // sets state and timer for us
		}
	}
}

void CMenuMPNewYorkFeed::UpdateState_ZoomingToOrigin( bool bStateTimerExpired )
{
	if(bStateTimerExpired)
	{
		m_state 		= EState_AtOrigin;
		m_stateTimer 	= g_NYFeedCamTimeToStayAtOrigin; 

		// Now would be a good time to grab any new feed items
		if(m_bNewFeedItemsReceived && (m_bAllCurrentFeedItemsShown||m_bForceFeedRefresh))
		{
			m_bNewFeedItemsReceived = false; 
			m_bForceFeedRefresh = false;
			UpdateCachedFeedList(); // Causes refresh of all flash objects + call to ProcessNewFeedItemsReceived()

			// Special case. If debug cvar set, we want to repeatedly refresh EVERY TIME
#ifndef _RELEASE
			CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
			const char* szOverrideMsg = pCvars->hud_nyfeed_overridemsg->GetString();
			if (szOverrideMsg[0])
			{
				m_bNewFeedItemsReceived = true; 
				m_bForceFeedRefresh = true; 
			}
#endif // #ifndef _RELEASE

		}
	}
}

void CMenuMPNewYorkFeed::UpdateState_ZoomingToLocation( bool bStateTimerExpired )
{
	if(bStateTimerExpired)
	{
		m_state 		= EState_AtLocation; 
		m_stateTimer	= g_NYFeedCamTimeToStayAtLocation; 
	}
}

//////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////
// CMenuMPNewYorkFeedBar
//////////////////////////////////////////////////////////////////////////
CMenuMPNewYorkFeedBar::CMenuMPNewYorkFeedBar()
	: m_pFlashPlayer(NULL)
	, m_pRoot(NULL)
	, m_pTypeWriterHeading(NULL)
	, m_pTypeWriterTime(NULL)
	, m_pTypeWriterText(NULL)
	, m_currentFeedItemIndex(-1)
	, m_nextItemTimer(0.0f)
	, m_bNewFeedItemsReceived(false)
	, m_weaponModelFeedA(CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
	, m_weaponModelFeedB(CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
{
}

CMenuMPNewYorkFeedBar::~CMenuMPNewYorkFeedBar()
{
}

void CMenuMPNewYorkFeedBar::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		m_pFeedFlashPath = paramNode->getAttr("flashPath");
		m_pLoaderPath = paramNode->getAttr("loaderPath");
	}
	m_cachedFeedItems.clear(); 
}

void CMenuMPNewYorkFeedBar::Announce(IFlashPlayer* pPlayer)
{
	if (CNYFeedMgr *pNYFeed = g_pGame->GetNYFeedMgr())
	{
		pNYFeed->SetFeedPushedListener(this);
	}

	if (CPatchPakManager *pPatchPakManager = g_pGame->GetPatchPakManager())
	{
		pPatchPakManager->RegisterPatchPakManagerEventListener(this);
	}

	string tempPath;
	tempPath.Format(FRONTEND_SUBSCREEN_PATH "%s", m_pLoaderPath.c_str());
	FE_FLASHVAROBJ_REG(pPlayer, tempPath.c_str(), m_pRoot);

	if (!m_pFeedFlashPath.empty())
	{
		m_pRoot->Invoke1("loadMovie", SFlashVarValue(m_pFeedFlashPath.c_str()));
		pPlayer->Advance(0.f); // Advance to make sure loader has loaded
	}

	m_pFlashPlayer = pPlayer;

	// Get 3d model slots
	m_weaponModelFeedA = CMenuRender3DModelMgr::kAddedModelIndex_Invalid;
	m_weaponModelFeedB = CMenuRender3DModelMgr::kAddedModelIndex_Invalid;
	if (CMenuRender3DModelMgr *pModelMgr = CMenuRender3DModelMgr::GetInstance())
	{
		pModelMgr->GetModelIndexFromName("FeedA", m_weaponModelFeedA);
		pModelMgr->GetModelIndexFromName("FeedB", m_weaponModelFeedB);
	}

	m_nextItemTimer = 0.01f;
	m_currentFeedItemIndex = -1;

	UpdateCachedFeedList();
}

void CMenuMPNewYorkFeedBar::Close()
{
	FE_FLASHOBJ_SAFERELEASE(m_pRoot);
	FE_FLASHOBJ_SAFERELEASE(m_pTypeWriterHeading);
	FE_FLASHOBJ_SAFERELEASE(m_pTypeWriterTime);
	FE_FLASHOBJ_SAFERELEASE(m_pTypeWriterText);

	if (CNYFeedMgr *pNYFeed = g_pGame->GetNYFeedMgr())
	{
		pNYFeed->SetFeedPushedListener(NULL);
	}

	if (CPatchPakManager *pPatchPakManager = g_pGame->GetPatchPakManager())
	{
		pPatchPakManager->UnregisterPatchPakManagerEventListener(this);
	}

	m_pFlashPlayer = NULL;
}

void CMenuMPNewYorkFeedBar::UpdateCachedFeedList()
{
	m_cachedFeedItems.clear();

	// Update m_cachedFeedItems
#if ENABLE_HUD_EXTRA_DEBUG
	CHUD* pHUD = g_pGame->GetHUD();
	const int useTestData = pHUD ? pHUD->GetCVars()->menu_useTestData : 0;
	if (useTestData)
	{
		DebugProcessNewFeedItemsReceived(useTestData, m_cachedFeedItems); 
	}
	else
#endif //~ENABLE_HUD_EXTRA_DEBUG
	{
		ProcessNewFeedItemsReceived(); 
	}

	if( CNYFeedMgr* pFeed = g_pGame->GetNYFeedMgr() )
	{
		pFeed->CheckFriendCountAward();
	}
}

bool CMenuMPNewYorkFeedBar::HandleCommand(const char* szCommand, const char* szArgs, void* pUserData)
{
	if (!strcmp(szCommand, "mp_nyfeedbar_update_dogtag"))
	{
		CDogTagFlashObject dogTagFlashVars;
		CryFixedStringT<128> path = szArgs;
		path.append(".");
		dogTagFlashVars.InitWithPath(m_pFlashPlayer, path.c_str());

		const int numFeedItems = m_cachedFeedItems.size();
		if (m_currentFeedItemIndex >= 0 && m_currentFeedItemIndex < numFeedItems)
		{
			SReceivedFeedItem& feedItem = m_cachedFeedItems[m_currentFeedItemIndex];
			CDogtag::STagInfo dogtag = CDogTagProgression::GetDogtagInfoFromUInt32( feedItem.mUserData[ eUDIndex_Dogtag ] );
		
			// Currently we don't show rank & name on the dogtag, so there's no point setting it here. That could change though..

			dogTagFlashVars.ShowDogtag(dogtag, false);
		}
		else
		{
			CryLog("NYFeed UI : unable to find dogtag to show");
			dogTagFlashVars.HideDogtag();
		}

		dogTagFlashVars.Clear(false);
	}
	else if (!strcmp(szCommand, "mp_nyfeed_update_weapon"))
	{
		if (CMenuRender3DModelMgr *pModelMgr = CMenuRender3DModelMgr::GetInstance())
		{
			const int numFeedItems = m_cachedFeedItems.size();
			if (m_currentFeedItemIndex >= 0 && m_currentFeedItemIndex < numFeedItems)
			{
				SReceivedFeedItem& feedItem = m_cachedFeedItems[m_currentFeedItemIndex];
				if (feedItem.type == eItemType_Unlock)
				{
					const int unlockType = static_cast<int>( feedItem.mUserData[ eUDIndex_Unlock_Type ] );
					if (unlockType == eUT_Weapon)
					{
						if (CItemSharedParams * pItemSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(feedItem.pString, false))
						{
							if (const SGeometryDef* pGeomDef = pItemSharedParams->GetGeometryForSlot(eIGS_ThirdPerson))
							{
								const bool bFeedA = (atoi(szArgs)!=0);
								CMenuRender3DModelMgr::TAddedModelIndex modelIndex = bFeedA ? m_weaponModelFeedA : m_weaponModelFeedB;
								if (modelIndex != CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
								{
									pModelMgr->UpdateModel(modelIndex, pGeomDef->modelPath.c_str(), pGeomDef->material.c_str(), true);
								}
							}
						}
					}
				}
			}
		}
	}

	return false;
}

void CMenuMPNewYorkFeedBar::SetFeedDescription(const SReceivedFeedItem& feedItem)
{
	string descriptionMessage;
	if(feedItem.type == eItemType_Accomplishment)
	{
		uint32 subtype = feedItem.mUserData[ eUDIndex_Accomplishment_Subtype];
		if( subtype == eAS_Challenge || subtype == eAS_WorthyStat )
		{
			const int feedXP = feedItem.mUserData[ eUDIndex_Challenge_XP ];
			CryFixedStringT<8> feedXPStr;
			feedXPStr.Format("%d", feedXP);
			descriptionMessage = CHUDUtils::LocalizeStringUTF8Params( "@ui_nyfeedbar_accomplishment_message", feedItem.pString, feedXPStr.c_str());
		}
		else if( subtype == eAS_SkillAssessment )
		{
			descriptionMessage = CHUDUtils::LocalizeStringUTF8Params( "@ui_nyfeedbar_skill_assessment_message", feedItem.pString );
		}
	}
	else if(feedItem.type == eItemType_Promotion)
	{
		descriptionMessage = CHUDUtils::LocalizeStringUTF8Params( "@ui_nyfeedbar_promotion_message", feedItem.pString);
	}
	else if(feedItem.type == eItemType_Unlock )
	{
		CryFixedStringT<32> unlockName;
		int unlockType = static_cast<int>( feedItem.mUserData[ eUDIndex_Unlock_Type ] );

		if( unlockType == eUT_Attachment )
		{
			if( CEquipmentLoadout* pEquipmentLoadout = g_pGame->GetEquipmentLoadout() )
			{
				if( const CEquipmentLoadout::SEquipmentItem* pUnlockItem = pEquipmentLoadout->GetItemByName( feedItem.pString ) )
				{
					unlockName.Format( pUnlockItem->m_displayName.c_str() );
				}
			}
		}
		else
		{
			SUnlock::GetUnlockDisplayString( (EUnlockType)unlockType, feedItem.pString, unlockName );	
		}

		const bool bIsPerk = (unlockType==eUT_Perk);
		if (bIsPerk)
		{
			descriptionMessage = CHUDUtils::LocalizeStringUTF8Params( "@ui_nyfeedbar_unlock_perk_message", unlockName.c_str());
		}
		else
		{
			descriptionMessage = CHUDUtils::LocalizeStringUTF8Params( "@ui_nyfeedbar_unlock_weapon_message", unlockName.c_str());
		}
	}
	else
	{
		string bodyString;
		SplitBroadcastString( feedItem.pString, NULL, &bodyString );

		descriptionMessage = CHUDUtils::LocalizeStringUTF8Params( "@ui_nyfeedbar_broadcast_message", bodyString.c_str() );

		m_nextItemTimer = descriptionMessage.length() * g_NYFeedBarShowTimePerBroadcastCharacter;
	}

	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("NewYorkFeedLoader.m_currentDescriptionText"), m_pTypeWriterText);
	m_typeWriter.StartSpeed(descriptionMessage.c_str(), "%1", g_NYFeedBarTypeSpeed, -1.f);
}


void CMenuMPNewYorkFeedBar::UpdateFeedItem( SReceivedFeedItem& feedItem )
{
	if(m_pFlashPlayer)
	{
		if (CNYFeedMgr *pNYFeed = g_pGame->GetNYFeedMgr())
		{
			IFlashVariableObject *pNewObject = NULL;
			if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
			{
				const bool bSuccess = CMenuMPNewYorkFeed::CreateFeedFlashObjectFromFeedItem(feedItem, pNewObject);  
				if (bSuccess)
				{
					m_pRoot->SetMember("m_invokeObject", (const IFlashVariableObject *)pNewObject);
					m_pRoot->Invoke0("UpdateFeedItem");

					string headingString;
					if(feedItem.type == eItemType_Broadcast)
					{
						headingString =  "@ui_nyfeed_type_broadcast";
					}
					else
					{
						// Show name & then description after typed
						TLobbyUserNameString playerName;
						GetFriendName(playerName, feedItem.creatorId);				  
						SetUserNameStringIfLocalUserIsCreator(playerName, feedItem);  // TEMP - Until blaze backend sorted (WIP)
						headingString = playerName.c_str();
					}
					m_typeWriter.StartSpeed(headingString.c_str(), "%1", g_NYFeedBarTypeSpeed, 0.f);

					FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("NewYorkFeedLoader.m_currentHeadingText"), m_pTypeWriterHeading);
				}
				SAFE_RELEASE(pNewObject); // MUST release
			}
		}
	}
}

void CMenuMPNewYorkFeedBar::Update( float frameTime )
{
	// Typewriter text
	if (m_pTypeWriterHeading || m_pTypeWriterTime || m_pTypeWriterText)
	{
 		m_typeWriter.Update(frameTime);
		if (m_typeWriter.GetFlags()&CTypeWriterUI::eTWF_Done)
		{
			m_typeWriter.RemoveFlags(CTypeWriterUI::eTWF_Done);

			if (m_pTypeWriterHeading)
			{
				// Finished Heading
				FE_FLASHOBJ_SAFERELEASE(m_pTypeWriterHeading);

				if (m_currentFeedItemIndex>=0 && m_currentFeedItemIndex<(int)m_cachedFeedItems.size())
				{
					SReceivedFeedItem& currenFeedItem = m_cachedFeedItems[m_currentFeedItemIndex];

					FeedItemTimeString timeString;
					CNYFeedMgr::GetTimeSinceItemCreatedString( currenFeedItem, timeString );

					FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("NewYorkFeedLoader.m_currentTimeText"), m_pTypeWriterTime);
					m_typeWriter.StartSpeed(timeString.c_str(), "%1", g_NYFeedBarTypeSpeed, 0.f);
				}
			}
			else if (m_pTypeWriterTime)
			{
				// Finished Time
				FE_FLASHOBJ_SAFERELEASE(m_pTypeWriterTime);

				if (m_currentFeedItemIndex>=0 && m_currentFeedItemIndex<(int)m_cachedFeedItems.size())
				{
					SReceivedFeedItem& currenFeedItem = m_cachedFeedItems[m_currentFeedItemIndex];
					SetFeedDescription(currenFeedItem);
				}
			}
			else if (m_pTypeWriterText)
			{
				// Finished Text
				FE_FLASHOBJ_SAFERELEASE(m_pTypeWriterText);
			}
		}
		else if (m_typeWriter.GetFlags()&CTypeWriterUI::eTWF_UpdatedText)
		{
			if(m_typeWriter.GetChunk())
			{
				if (m_pTypeWriterHeading)
				{
					m_pTypeWriterHeading->SetTextHTML(m_typeWriter.GetChunk());
				}
				else if (m_pTypeWriterTime)
				{
					m_pTypeWriterTime->SetTextHTML(m_typeWriter.GetChunk());
				}
				else if (m_pTypeWriterText)
				{
					m_pTypeWriterText->SetTextHTML(m_typeWriter.GetChunk());
				}
			}
			m_typeWriter.RemoveFlags(CTypeWriterUI::eTWF_UpdatedText);
		}
	}

	if(m_nextItemTimer >= 0.0f)
	{
		m_nextItemTimer -= frameTime; 
		if(m_nextItemTimer < 0.0f)
		{
			// Calc next item index
			int nextItemIndex = m_currentFeedItemIndex + 1;

			// Special case. If debug cvar set, we want to repeatedly refresh EVERY TIME
#ifndef _RELEASE
			CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
			const char* szOverrideMsg = pCvars->hud_nyfeed_overridemsg->GetString();
#endif // #ifndef _RELEASE

			if(m_bNewFeedItemsReceived && m_bForceFeedRefresh
#ifndef _RELEASE
				|| szOverrideMsg[0]
#endif // #ifndef _RELEASE
				)
			{
				m_bNewFeedItemsReceived = false; 
				m_bForceFeedRefresh = false;
				UpdateCachedFeedList(); // This updates m_cachedFeedItems
				nextItemIndex=0;
			}
			else if(static_cast<uint8>(nextItemIndex) >= m_cachedFeedItems.size())
			{
				// If already have new feed items pending, jump straight to showing the new list
				if(m_bNewFeedItemsReceived)
				{
					m_bNewFeedItemsReceived = false; 
					UpdateCachedFeedList(); // This updates m_cachedFeedItems
				}

				nextItemIndex = 0; 
			}

			if (m_cachedFeedItems.size())
			{
				m_currentFeedItemIndex  = nextItemIndex;

				SReceivedFeedItem& feedItem = m_cachedFeedItems[nextItemIndex];
				UpdateFeedItem(feedItem);  // sets state and timer for us
			}
			
			m_nextItemTimer = g_NYFeedBarShowTime;
		}
	}

	// DEBUG OUTPUT
#ifndef _RELEASE
	DebugUpdate(); 
#endif // #ifndef _RELEASE
}

void CMenuMPNewYorkFeedBar::ProcessNewFeedItemsReceived()
{
	CNYFeedMgr *pNYFeed = g_pGame->GetNYFeedMgr();
	if(pNYFeed)
	{
		m_cachedFeedItems.clear(); 

		CPatchPakManager *pPatchPakManager = g_pGame->GetPatchPakManager();
		if (pPatchPakManager && pPatchPakManager->AreUpdatedPermissionsAvailable())
		{
			SReceivedFeedItem patchAvailableFeedItem;
	
			CryFixedStringT<IC3_MAX_FEEDSTR_LENGTH-1> patchString = CHUDUtils::LocalizeString("@ui_nyfeed_new_patch_available_broadcast"); 
			strncpy(patchAvailableFeedItem.pString, patchString, IC3_MAX_FEEDSTR_LENGTH); 
			patchAvailableFeedItem.pString[IC3_MAX_FEEDSTR_LENGTH-1]=0;

			patchAvailableFeedItem.numUserData=0;
			patchAvailableFeedItem.creationTime = pPatchPakManager->TimeThatUpdatedPermissionsBecameAvailable();
			patchAvailableFeedItem.type = eItemType_Broadcast; 
	
			CRY_ASSERT(pNYFeed->GetMapLocationData(patchAvailableFeedItem));
			if(pNYFeed->GetMapLocationData(patchAvailableFeedItem))
			{
				m_cachedFeedItems.push_back(patchAvailableFeedItem); 
			}
		}
		else
		{
			// Special case. If debug cvar set, we want to repeatedly refresh EVERY TIME
#ifndef _RELEASE
			CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
			const char* szOverrideMsg = pCvars->hud_nyfeed_overridemsg->GetString();
			if (szOverrideMsg[0])
			{
				PushBackOverrideFeedItem(m_cachedFeedItems); 
			}
			else
			{
#endif // #ifndef _RELEASE
				// Feed Items
				const TFeedItemList& feedItems = pNYFeed->GetFeedItems(); 
				TFeedItemList::const_iterator feedItemIter    = feedItems.begin();
				TFeedItemList::const_iterator feedItemIterEnd = feedItems.end();
				for (;feedItemIter!=feedItemIterEnd;++feedItemIter)
				{
					// Copy all VALID feed items (so when feed updated from blaze we can choose to finish showing old items first rather than switching mid flow).
					const SReceivedFeedItem& feedItem = (*feedItemIter);
					if(pNYFeed->GetMapLocationData(feedItem))
					{
						m_cachedFeedItems.push_back(feedItem); 
					}
				}
#ifndef _RELEASE
			} // if (szOverrideMsg[0])
#endif // #ifndef _RELEASE
		}

		m_currentFeedItemIndex		  = -1; 
	}
}

#ifndef _RELEASE
void CMenuMPNewYorkFeedBar::DebugUpdate()
{
	if(g_NYFeedDebugCam>1)
	{
		CNYFeedMgr *pNYFeed = g_pGame->GetNYFeedMgr();
		if(pNYFeed)
		{
			CryWatch("NYFeedBar: nextItemTimer=%.2f; currentFeedItemIndex=%d", m_nextItemTimer, m_currentFeedItemIndex);
			CryWatch("[CachedFeedItems NYFeedBar]:");
			TFeedItemList::const_iterator feedItemIter    = m_cachedFeedItems.begin();
			TFeedItemList::const_iterator feedItemIterEnd = m_cachedFeedItems.end();
			for (;feedItemIter!=feedItemIterEnd;++feedItemIter)
			{
				// Copy all VALID feed items (so when feed updated from blaze we can choose to finish showing old items first rather than switching mid flow).
				const SReceivedFeedItem& feedItem = (*feedItemIter);
				if(const SFeedMapLocation* pMapLocData = pNYFeed->GetMapLocationData(feedItem))
				{
					CryWatch("    Type:%d Map:%s - '%s'", feedItem.type, pMapLocData?pMapLocData->m_mapNameStr.c_str():"<unknown>", feedItem.pString );
				}
			}
		}
	}
}
#endif // #ifndef _RELEASE


// New feed items received!
void CMenuMPNewYorkFeedBar::OnFeedPushed()
{
	m_bNewFeedItemsReceived = true;
}

// IPatchPakManagerListener
void CMenuMPNewYorkFeedBar::UpdatedPermissionsNowAvailable()
{
	m_bNewFeedItemsReceived = true;
	m_bForceFeedRefresh = true;
}

//////////////////////////////////////////////////////////////////////////
