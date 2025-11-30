#include "StdAfx.h"

#include "NYFeedMgr.h"
#include "Network/Lobby/GameLobby.h"
#include "Network/FriendManager/GameFriendsMgr.h"
#include "Network/GameNetworkUtils.h"
#include "Utility/CryWatch.h"
#include "Utility/CryDebugLog.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/MenuDataMPNewYorkFeed.h"
#include "Game.h"
#include "FeedItemUserdata.h"
#include "TypeInfo_impl.h"
#include "Utility/DesignerWarning.h"
#include "HUD/HUDUtils.h"
#include "SkillAssessments.h"

#define DbgLog(...) CRY_DEBUG_LOG(NY_FEED_MANAGER, __VA_ARGS__)
#define DbgLogAlways(...) CRY_DEBUG_LOG_ALWAYS(NY_FEED_MANAGER, __VA_ARGS__)

#define STRINGIZE(x)		#x

#define k_defaultNYFeedEnabled		1
#define k_defaultNYFeedDebug			0

#define NYFEED_XML				"Scripts/NYFeed/NYFeed.xml"

#define LOGWATCH(log, watch, ...) \
{ \
	if (log) { CryLogAlways(__VA_ARGS__); } \
	if (watch) { CryWatch(__VA_ARGS__); } \
}

#define N_FRIENDS_FOR_FEED_AWARD 3

#ifndef _RELEASE
CNYFeedMgr* CNYFeedMgr::s_nyFeedMgr = NULL; 
#endif // #ifndef _RELEASE

bool CurrentlySignedIn()
{
	CGameLobbyManager *pLobbyManager = g_pGame->GetGameLobbyManager();
	if (pLobbyManager)
	{
		const int user = g_pGame->GetExclusiveControllerDeviceIndex();
		if (pLobbyManager->GetOnlineState(user) == eOS_SignedIn)
		{
			return true;
		}
	}
	return false; 
}

CNYFeedMgr::CNYFeedMgr() :
	m_currentTaskId(CryLobbyInvalidTaskID),
	m_bDesiredSubscriptionState(false) ,
	m_pListener(NULL),
	m_bSubscribeRequestDeferred(false),
	m_bProcessingComponentsReady(false)
{

	Init(); 

	// Ensure we aren't trying to write too much userdata to feed items
	COMPILE_TIME_ASSERT(eUDIndex_Promotion_Max <= IC3_MAX_USERDATAS); 
	COMPILE_TIME_ASSERT(eUDIndex_Accomplishment_Max <= IC3_MAX_USERDATAS); 

#ifndef _RELEASE
	if(!s_nyFeedMgr)
	{
		s_nyFeedMgr = this; 
	}
	m_debugFeedPushed = false;
#endif // #ifndef _RELEASE
}

void CNYFeedMgr::Init()
{
	m_feedEnabled=REGISTER_INT("g_nyfeed_enabled", k_defaultNYFeedEnabled, NULL, 
		"Usage: g_telemetry_enabled <1/0 - feed enabled>\n"
		"When set nyfeed will be managed via external server\n");

#ifndef _RELEASE
	m_feedDebugEnabled=REGISTER_INT("g_nyfeed_debug", k_defaultNYFeedDebug, NULL,
		"Usage: g_nyfeed_debug <1/0 - debugging enabled>\n"
		"When set nyfeed debugging via watched will be enabled\n");

		REGISTER_COMMAND("DumpFeedItems", (ConsoleCommandFunc)DumpFeedItemsCommand, VF_CHEAT, "Dump details of all current feed items");
		REGISTER_COMMAND("DumpFeedMapLocations", (ConsoleCommandFunc)DumpFeedMapLocationsCommand, VF_CHEAT, "Dump details of all current map locations + config data");
		REGISTER_COMMAND("g_reloadNYFeed", CmdReloadXml, 0, "Reload NYFeed xml files");

		REGISTER_COMMAND("g_nyfeed_create_promo_item", CmdCreatePromotionItem, 0, "Replace all feed items with debug promotion item, pass rank to use, or 0 to revert to default behaviour" );
#endif

	if( ICryLobby* pLobby = gEnv->pNetwork->GetLobby() )
	{
		pLobby->RegisterEventInterest(eCLSE_OnlineState, ListenerOnlineState, (void*)this);
	}

	XmlNodeRef xml = GetISystem()->LoadXmlFromFile( NYFEED_XML );
	if(xml)
	{
		InitXmlData(xml); 
	}

	// If already signed in (e.g. signed in + came via sp -> mp) time to request the feed. If not already signed in, 
	// this will be bypassed, and the 'on signed in' event will cause a similar trigger. 
	// NOTE: to prevent spamming if going sp->mp->sp etc we could cache the last feed received to file so we always have *something*
	// to show when coming back to mp, and then just wait for the subscribe push.
	if (gEnv->pLobby->GetLobbyServiceType() == eCLS_Online && CurrentlySignedIn())
	{
		RequestNYFeed();	
		RequestSubscribe(true); 
	}
}

#ifndef _RELEASE
//-------------------------------------------------------------------------
/*static*/ void CNYFeedMgr::CmdReloadXml( IConsoleCmdArgs *pArgs )
{
	if(!s_nyFeedMgr)
	{
		return;
	}

	ICryPak *pack = gEnv->pCryPak;  
	_finddata_t fd;
	int res;
	intptr_t handle;  

	const char* pXmlPath = "Scripts/NYFeed/";
	CryFixedStringT<64> mask;
	mask.Format("%s%s", pXmlPath, "*.xml");

	if ((handle = pack->FindFirst( mask.c_str(), &fd )) != -1)
	{ 
		CryFixedStringT<64> path;
		do
		{
			path.Format("%s%s", pXmlPath, fd.name);
			XmlNodeRef root = GetISystem()->LoadXmlFromFile( path.c_str());
			if (root)
			{
				s_nyFeedMgr->InitXmlData(root);
			}
			res = pack->FindNext( handle,&fd );
		}
		while (res >= 0);
		pack->FindClose(handle);
	}
}

/*static*/ void CNYFeedMgr::CmdCreatePromotionItem( IConsoleCmdArgs* pCmdArgs )
{
	if(pCmdArgs->GetArgCount() < 2)
	{
		CryLogAlways("Expected g_nyfeed_create_promo_item <rank>");
	}
	else
	{
		const char* rank = pCmdArgs->GetArg(1);
		const int rankInt = atoi( rank ); 

		if( rankInt > 0 )
		{
			s_nyFeedMgr->m_receivedFeedItems.clear();

			SReceivedFeedItem dummyFeedItem;

			time_t currentTime;
			time(&currentTime);
			dummyFeedItem.creationTime = (int)currentTime - cry_rand()%60000;

			unsigned int localPlayerControllerDeviceIndex = g_pGame->GetExclusiveControllerDeviceIndex();
			CryUserID localUserId = gEnv->pLobby->GetLobbyService()->GetUserID(localPlayerControllerDeviceIndex);

			dummyFeedItem.creatorId = localUserId; 

			dummyFeedItem.type = eItemType_Promotion;

			const int reincarnationsInt = 0; 
			const char* rankName = CPlayerProgression::GetInstance()->GetRankName(rankInt, false);

			string rankStrFull;
			rankStrFull = CHUDUtils::LocalizeString( "@ui_nyfeed_promotion_rank", rank, rankName );

			string rankMessage;
			rankMessage = CHUDUtils::LocalizeString( "@ui_nyfeed_promotion_msg", rankStrFull );

			strcpy_s(dummyFeedItem.pString, IC3_MAX_FEEDSTR_LENGTH, rankMessage.c_str());

			// Simulate expected User data
			dummyFeedItem.numUserData = eUDIndex_Promotion_Max;
			dummyFeedItem.mUserData[eUDIndex_Promotion_Rank] = rankInt; 
			dummyFeedItem.mUserData[eUDIndex_Promotion_Reincarnation] = reincarnationsInt; 

			s_nyFeedMgr->AddNewFeedItem( &dummyFeedItem );

			s_nyFeedMgr->m_debugFeedPushed = true;

			// Let's tell anyone who is interested
			if(s_nyFeedMgr->m_pListener)
			{
				s_nyFeedMgr->m_pListener->OnFeedPushed(); 
			}
		}
		else
		{
			s_nyFeedMgr->m_debugFeedPushed = false;
		}
	}
		

}
#endif //#ifndef _RELEASE

void CNYFeedMgr::ExtractLocationDetails( XmlNodeRef pMapLocation, SFeedMapLocation &newMapLocation ) const
{
	newMapLocation.m_mapNameStr = pMapLocation->getAttr("name");			
	pMapLocation->getAttr("camPos",newMapLocation.m_cameraPos);
	pMapLocation->getAttr("camRot",newMapLocation.m_cameraRot);
	pMapLocation->getAttr("scale", newMapLocation.m_scale);
	pMapLocation->getAttr("timeToLoc", newMapLocation.m_timeToLoc);
	pMapLocation->getAttr("timeFromLoc", newMapLocation.m_timeFromLoc);
	pMapLocation->getAttr("globalMap", newMapLocation.m_mapId);
	pMapLocation->getAttr("flashLocationIndex", newMapLocation.m_flashLocationIndex);
	pMapLocation->getAttr("flashMapImage", newMapLocation.m_flashMapImage);
}

void CNYFeedMgr::InitXmlData(XmlNodeRef node)
{
	// Parse Map locations + associated config data
	m_mapLocations.clear(); 
	m_broadcastLocations.clear(); 
	m_originLocations.clear();
	XmlNodeRef mapLocations = node->findChild("MapLocations");
	if(mapLocations)
	{
		const int mapLocationCount = mapLocations->getChildCount();
		m_mapLocations.reserve(mapLocationCount);
		for(int i = 0; i < mapLocationCount; ++i)
		{ 
			XmlNodeRef pMapLocation = mapLocations->getChild(i);
			if(pMapLocation)
			{
				// Add new + Configure
				m_mapLocations.push_back(SFeedMapLocation());
				SFeedMapLocation& newMapLocation = m_mapLocations.back(); 

#ifndef _RELEASE
				int warningIndex = i+1;
				DesignerWarning(pMapLocation->haveAttr("name"), "Map location[%d] Expected attribute *name*", warningIndex);
				DesignerWarning(pMapLocation->haveAttr("camPos"), "Map location[%d] Expected attribute *camPos*", warningIndex);
				DesignerWarning(pMapLocation->haveAttr("camRot"), "Map location[%d] Expected attribute *camRot*", warningIndex);
				DesignerWarning(pMapLocation->haveAttr("scale"), "Map location[%d] Expected attribute *scale*", warningIndex);
				DesignerWarning(pMapLocation->haveAttr("timeToLoc"), "Map location[%d] Expected attribute *timeToLoc*", warningIndex);
				DesignerWarning(pMapLocation->haveAttr("timeFromLoc"), "Map location[%d] Expected attribute *timeFromLoc*", warningIndex);
				DesignerWarning(pMapLocation->haveAttr("globalMap"), "Map location[%d] Expected attribute *globalMap*", warningIndex);
				DesignerWarning(pMapLocation->haveAttr("flashLocationIndex"), "Map location[%d] Expected attribute *flashLocationIndex*", warningIndex);
				DesignerWarning(pMapLocation->haveAttr("flashMapImage"), "Map location[%d] Expected attribute *flashMapImage*", warningIndex);
#endif //#ifndef _RELEASE

				// Store configuration data
				ExtractLocationDetails(pMapLocation, newMapLocation);

				// Store + work with CRC Hash
				newMapLocation.m_mapNameCRC = gEnv->pSystem->GetCrc32Gen()->GetCRC32Lowercase(newMapLocation.m_mapNameStr.c_str());
			}
		}
	}

	XmlNodeRef broadcastLocations = node->findChild("BroadcastLocations");
	if(broadcastLocations)
	{
		const int broadcastLocationCount = broadcastLocations->getChildCount();
		m_broadcastLocations.reserve(broadcastLocationCount);
		for(int i = 0; i < broadcastLocationCount; ++i)
		{ 
			XmlNodeRef pBroadcastLocation = broadcastLocations->getChild(i);
			if(pBroadcastLocation)
			{
				// Add new + Configure
				m_broadcastLocations.push_back(SFeedMapLocation());
				SFeedMapLocation& newBroadcastLocation = m_broadcastLocations.back(); 

#ifndef _RELEASE
				int warningIndex = i+1;
				DesignerWarning(pBroadcastLocation->haveAttr("name"), "Broadcast location[%d] Expected attribute *name*", warningIndex);
				DesignerWarning(pBroadcastLocation->haveAttr("camPos"), "Broadcast location[%d] Expected attribute *camPos*", warningIndex);
				DesignerWarning(pBroadcastLocation->haveAttr("camRot"), "Broadcast location[%d] Expected attribute *camRot*", warningIndex);
				DesignerWarning(pBroadcastLocation->haveAttr("scale"), "Broadcast location[%d] Expected attribute *scale*", warningIndex);
				DesignerWarning(pBroadcastLocation->haveAttr("timeToLoc"), "Broadcast location[%d] Expected attribute *timeToLoc*", warningIndex);
				DesignerWarning(pBroadcastLocation->haveAttr("timeFromLoc"), "Broadcast location[%d] Expected attribute *timeFromLoc*", warningIndex);
				DesignerWarning(pBroadcastLocation->haveAttr("globalMap"), "Broadcast location[%d] Expected attribute *globalMap*", warningIndex);
				DesignerWarning(pBroadcastLocation->haveAttr("flashLocationIndex"), "Broadcast location[%d] Expected attribute *flashLocationIndex*", warningIndex);
				DesignerWarning(pBroadcastLocation->haveAttr("flashMapImage"), "Broadcast location[%d] Expected attribute *flashMapImage*", warningIndex);
#endif //#ifndef _RELEASE

				ExtractLocationDetails(pBroadcastLocation,newBroadcastLocation); 

				// Unused
				newBroadcastLocation.m_mapNameCRC = 0; 
			}
		}
	}

	XmlNodeRef originLocations = node->findChild("originLocations");
	if(originLocations)
	{
		const int originLocationCount = originLocations->getChildCount();
		m_originLocations.reserve(originLocationCount);
		for(int i = 0; i < originLocationCount; ++i)
		{ 
			XmlNodeRef pOriginLocation = originLocations->getChild(i);
			if(pOriginLocation)
			{
				// Add new + Configure
				m_originLocations.push_back(SFeedMapLocation());
				SFeedMapLocation& neworiginLocation = m_originLocations.back(); 

#ifndef _RELEASE
				int warningIndex = i+1;
				DesignerWarning(pOriginLocation->haveAttr("camPos"), "origin location[%d] Expected attribute *camPos*", warningIndex);
				DesignerWarning(pOriginLocation->haveAttr("camRot"), "origin location[%d] Expected attribute *camRot*", warningIndex);
				DesignerWarning(pOriginLocation->haveAttr("scale"), "origin location[%d] Expected attribute *scale*", warningIndex);
				DesignerWarning(pOriginLocation->haveAttr("globalMap"), "origin location[%d] Expected attribute *globalMap*", warningIndex);
#endif // #ifndef RELEASE

				// Store configuration data
				pOriginLocation->getAttr("camPos",neworiginLocation.m_cameraPos);
				pOriginLocation->getAttr("camRot",neworiginLocation.m_cameraRot);
				pOriginLocation->getAttr("scale", neworiginLocation.m_scale); 
				pOriginLocation->getAttr("globalMap", neworiginLocation.m_mapId);
				neworiginLocation.m_mapNameStr = pOriginLocation->getAttr("name");		 

				// unused
				neworiginLocation.m_flashLocationIndex = 0; 
				neworiginLocation.m_timeToLoc  = -1.0f;
				neworiginLocation.m_timeFromLoc = -1.0f;
				neworiginLocation.m_mapNameCRC = 0;
			}
		}
	}

	XmlNodeRef configNode = node->findChild("Config");
	if(configNode)
	{
		// Parse memory limitations
		CRY_ASSERT_MESSAGE(configNode->haveAttr("FeedMemLimitBytes"),"CNYFeedMgr::InitXmlData(XmlNodeRef node) - ERROR - configNode - expected maxFeedMemBytes attr"); 
	
		// Tell blaze system of memory limitation
		uint32 memAllocLimitBytes = 0;
		configNode->getAttr("feedMemLimitBytes", memAllocLimitBytes);
		CryLog("[NYFEED] - FeedMemLimitBytes <%d>", memAllocLimitBytes);

		ICryLobbyService* pLobbyService = gEnv->pLobby->GetLobbyService(eCLS_Online); 
		ICrysis3Lobby *pCrysis3Lobby		= pLobbyService->GetCrysis3Lobby();
		if(pCrysis3Lobby)
		{
			ICrysis3FeedProvider* pFeedProvider = pCrysis3Lobby->GetFeedProvider();
			if(pFeedProvider)
			{
				pFeedProvider->SetMemLimit(memAllocLimitBytes);
			}
		}

		// parse DB write limits
		if(configNode->haveAttr("minDBWriteIntervalInSecs"))
		{
			uint32 minDBWriteIntervalInSecs = 270; // default ~ jsut over 4mins
			configNode->getAttr("minDBWriteIntervalInSecs", minDBWriteIntervalInSecs);
			CryLog("[NYFEED] - minDBWriteIntervalInSecs <%d>", minDBWriteIntervalInSecs);

			// Setup DB write limiter
			m_databaseWriteLimiter.Init(static_cast<float>(minDBWriteIntervalInSecs)); 
		}
	}
	
}


CNYFeedMgr::~CNYFeedMgr()
{
	IConsole		*ic=gEnv->pConsole;
	if (ic)
	{
#ifndef _RELEASE
		ic->UnregisterVariable(m_feedDebugEnabled->GetName());
		ic->RemoveCommand("DumpFeedItems");
		ic->RemoveCommand("DumpFeedMapLocations");
#endif

		if( ICryLobby* pLobby = gEnv->pNetwork->GetLobby() )
		{
			pLobby->UnregisterEventInterest(eCLSE_OnlineState, ListenerOnlineState, (void*)this);
		}
	}

	
	ICryLobbyService* pLobbyService = gEnv->pLobby->GetLobbyService(eCLS_Online); 
	ICrysis3Lobby *pCrysis3Lobby = pLobbyService->GetCrysis3Lobby();
	if(pCrysis3Lobby)
	{
		ICrysis3FeedProvider* pFeedProvider = pCrysis3Lobby->GetFeedProvider();
		if(pFeedProvider)
		{
			// Stop any push notifications coming through (we will no longer be here!)
			const int user				  = g_pGame->GetExclusiveControllerDeviceIndex();
			if(m_currentTaskId != CryLobbyInvalidTaskID)
			{
				pFeedProvider->CancelTask(m_currentTaskId);
			}
			// Make sure subscriptions are now cancelled
			ECryLobbyError result		= pFeedProvider->Subscribe(false,user,&m_currentTaskId,NULL, NULL, this);
		}
	}
	
}


void CNYFeedMgr::Clear()
{
	m_receivedFeedItems.clear(); 
}

void CNYFeedMgr::Update(float fDeltaTime)
{
	ProcessPendingFeedItemsToSend();

	if(m_bSubscribeRequestDeferred)
	{
		RequestSubscribe(m_bDesiredSubscriptionState); 
	}

	if( ! m_bProcessingComponentsReady )
	{
		//find out if skill assessments is ready
		CSkillAssessments* pSkillAssessments = g_pGame->GetSkillAssessments();

		if( pSkillAssessments && pSkillAssessments->Ready() )
		{
			DbgLog( "CNYFeed: process feed items from update" );
			m_bProcessingComponentsReady = true;
			
			//Process Feed Item updates the received feed items,
			//but because nothing is removed, new items are added to the end, and we get the end point before we start iterating,
			//it is OK to update the vector while iterating it
			int nItems = m_receivedFeedItems.size();
			for( int iItem = 0; iItem < nItems; iItem++ )
			{
				ProcessFeedItem( & m_receivedFeedItems[ iItem ] );
			}

			SpecialSortFeedItems();
		}
	}

	m_databaseWriteLimiter.Update(fDeltaTime); 
}


void CNYFeedMgr::ProcessPendingFeedItemsToSend()
{
	if(m_currentTaskId == CryLobbyInvalidTaskID)
	{
		const SRequestedFeedItem* pNext = m_pendingFeedItemsToSend.GetNext();
		if(pNext)
		{
			if (gEnv->pLobby->GetLobbyServiceType() == eCLS_Online && CurrentlySignedIn())
			{
				// If write allowed, send, else we have to wait
				if(m_databaseWriteLimiter.IsWritePermitted(eDBWC_NYFeed))
				{
					ICryLobbyService* pLobbyService = gEnv->pLobby->GetLobbyService(eCLS_Online); 
					ICrysis3Lobby *pCrysis3Lobby = pLobbyService->GetCrysis3Lobby();
					if(pCrysis3Lobby)
					{
						ICrysis3FeedProvider* pFeedProvider = pCrysis3Lobby->GetFeedProvider();
						if(pFeedProvider)
						{
							int user				 = g_pGame->GetExclusiveControllerDeviceIndex();
							ECryLobbyError result	 = pFeedProvider->AddFeedItem(*pNext,user,&m_currentTaskId,OnAddFeedItemComplete,this);	
							m_databaseWriteLimiter.OnWritePerformed(eDBWC_NYFeed); 

							m_pendingFeedItemsToSend.RemoveNext(); 
							if(m_pendingFeedItemsToSend.Size() == 0)
							{
								m_databaseWriteLimiter.RegisterWriteInterest(eDBWC_NYFeed, false);
							}
						}
					}
				}	
			}
		}
	}
}
CryUserID CNYFeedMgr::GetLocalUserId()
{
	unsigned int localPlayerControllerDeviceIndex = g_pGame->GetExclusiveControllerDeviceIndex();
	CryUserID localUserId = gEnv->pLobby->GetLobbyService()->GetUserID(localPlayerControllerDeviceIndex);
	CRY_ASSERT(localUserId.IsValid());
	return localUserId;
}

void CNYFeedMgr::RequestNYFeed()
{
	int	enabled=m_feedEnabled->GetIVal();

	if (enabled)
	{
		if(m_currentTaskId == CryLobbyInvalidTaskID)
		{
			
			if (gEnv->pLobby->GetLobbyServiceType() == eCLS_Online && CurrentlySignedIn())
			{
				ICryLobbyService* pLobbyService = gEnv->pLobby->GetLobbyService(eCLS_Online); 
				ICrysis3Lobby *pCrysis3Lobby = pLobbyService->GetCrysis3Lobby();
				if(pCrysis3Lobby)
				{
					ICrysis3FeedProvider* pFeedProvider = pCrysis3Lobby->GetFeedProvider();
					if(pFeedProvider)
					{
						int user				 = g_pGame->GetExclusiveControllerDeviceIndex();
						ECryLobbyError result	 = pFeedProvider->GetFeed(user,&m_currentTaskId,OnFeedObtained,this);
					}
				}
			}
		}
	}
}

void CNYFeedMgr::AddFeedItem( SRequestedFeedItem& request )
{
	if (gEnv->pLobby->GetLobbyServiceType() == eCLS_Online)
	{
		// ALL feed items have the common property of a map location - We therefore do it here to save burdening client code. 
		int mapLocation = CalculateCurrentMapLocation(); 
		if(mapLocation >= 0) // Don't write bad feed items
		{
			FeedUserData::WriteFeedItemMapLocation(request, mapLocation);
			const bool bSuccess = m_pendingFeedItemsToSend.AddNew(request);
	
			if(!bSuccess)
			{
				DbgLog("[NYFEED] - AddFeedItem( const SRequestedFeedItem& request ) - no more room for pending item - discarding - we want to increase pending buffer size");
			}
			else
			{
				// Make sure the limiter knows we want to write
				m_databaseWriteLimiter.RegisterWriteInterest(eDBWC_NYFeed, true);
			}
		}
	}
	
}

/*static*/ void CNYFeedMgr::ListenerOnlineState( UCryLobbyEventData eventData, void* pUserParam )
{
	if(eventData.pOnlineStateData)
	{
		if (eventData.pOnlineStateData->m_curState == eOS_SignedIn)
		{
			CNYFeedMgr*	pThis = static_cast< CNYFeedMgr* >(pUserParam);
			uint32 currentUserIndex = g_pGame->GetExclusiveControllerDeviceIndex();
			if (eventData.pOnlineStateData->m_user == currentUserIndex)
			{
				// When a player signs in (may have been disconnected for a while + reconnected)
				pThis->RequestNYFeed();	

				// LOGGING
#ifndef _RELEASE
				if(pThis->m_feedDebugEnabled->GetIVal())
				{
					CryLogAlways("[NYFEED] - ListenerOnlineState( ) - User signed in, so about to call RequestSubscribe() to ensure subscription state still in sync");
				}
#endif // #ifndef _RELEASE
				
				// Ensure still subscribed if expected to be, and unsubscribed if not!
				pThis->RequestSubscribe(pThis->m_bDesiredSubscriptionState);
			}
		}
	}
}

/*static*/ void CNYFeedMgr::OnFeedObtained( CryLobbyTaskID taskID, ECryLobbyError error, SReceivedFeedItem* pFeedItems, uint32 numFeedItems, void *arg )
{

	DbgLog( "CNYFeed: on feed obtained" );
	CNYFeedMgr *pThis = (CNYFeedMgr*) arg;
	CRY_ASSERT(pThis->m_currentTaskId == taskID);

	pThis->m_receivedFeedItems.clear(); 

	// Lets store payload!
	for(uint32 i = 0; i < numFeedItems; ++i)
	{
		pThis->AddNewFeedItem( &pFeedItems[i] );
	}

	if( numFeedItems > k_maxReceivedFeedItems )
	{
		DbgLog("[NYFEED] - OnFeedObtained( ) - no more room for incoming feed item - discarding - may want to increase size of received feed item buffer (received:%d / max:%d)", numFeedItems, k_maxReceivedFeedItems);
	}

	if( pThis->m_bProcessingComponentsReady )
	{
		pThis->SpecialSortFeedItems();
	}

	// Task done
	pThis->m_currentTaskId = CryLobbyInvalidTaskID; 
}

void CNYFeedMgr::AddNewFeedItem( SReceivedFeedItem* pFeedItem )
{
	if( m_receivedFeedItems.size() < k_maxReceivedFeedItems )
	{
		m_receivedFeedItems.push_back(*pFeedItem);

		if( m_bProcessingComponentsReady )
		{
			ProcessFeedItem( pFeedItem );
		}
	}
}

void CNYFeedMgr::ProcessFeedItem( SReceivedFeedItem* pFeedItem )
{	
	if( pFeedItem->type == eItemType_Promotion && pFeedItem->creatorId != CryUserInvalidID )
	{
		//promotion items can come with implicit unlock items 
		if (CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance())
		{
			//setup space for one vector of up to 5 unlocks
			TUnlockElementsVector unlocks;
			TUnlockElements unlocksForRank;
			unlocksForRank.reserve( MAX_EXPECTED_UNLOCKS_PER_RANK );
			unlocks.push_back( unlocksForRank );

			int rank = pFeedItem->mUserData[ eUDIndex_Promotion_Rank ];
			int reincarnations = pFeedItem->mUserData[ eUDIndex_Promotion_Reincarnation ];
			pPlayerProgression->GetRankUnlocks( rank, rank, reincarnations, unlocks );

			TUnlockElements& foundUnlocks = unlocks[ 0 ];

			TUnlockElements::iterator current = foundUnlocks.begin();
			TUnlockElements::iterator end = foundUnlocks.end();
			while( current != end && m_receivedFeedItems.size() < k_maxReceivedFeedItems )
			{
				if( strlen( current->m_name ) && ShouldShowUnlockInFeed(current->m_type) )
				{
					AddUnlockFeedItem( pFeedItem, &(*current) );
				}

				current++;
			}
		}
	}
	else if( pFeedItem->type == eItemType_Accomplishment && pFeedItem->creatorId != CryUserInvalidID )
	{
		//check for skill assessments, these also give unlocks
		if( pFeedItem->numUserData >= eUDIndex_Accomplishment_Max && pFeedItem->mUserData[ eUDIndex_Accomplishment_Subtype ] == eAS_SkillAssessment )
		{
			//get set and group of assessment
			uint32 uniqueId = pFeedItem->mUserData[ eUDIndex_SkillAssessment_ID ];
			int level = pFeedItem->mUserData[ eUDIndex_SkillAssessment_Level ];

			CSkillAssessments* pSkillAssessments = g_pGame->GetSkillAssessments();

			if( const CSkillAssessments::SGroup* pGroup = pSkillAssessments->GetGroupByUniqueID( uniqueId ) )
			{
				if( const CSkillAssessments::SAssessment* pAssessment = pGroup->GetAssessment( level ) )
				{
					//get any unlocks from this assessment level
					const CSkillAssessments::SRewards& rewards = pAssessment->m_reward;

					const int rewardsCount = rewards.m_rewards.size();
					for(int i = 0; i < rewardsCount; i++)
					{
						const CSkillAssessments::SReward& reward = rewards.m_rewards[ i ];
						if( reward.m_type == CSkillAssessments::eRT_Unlock )
						{
							const SUnlock* pUnlock = pSkillAssessments->GetRewardUnlock( reward.m_param );

							if( strlen( pUnlock->m_name ) && ShouldShowUnlockInFeed( pUnlock->m_type)  )
							{
								AddUnlockFeedItem( pFeedItem, pUnlock );
							}
						}
						else if( reward.m_type == CSkillAssessments::eRT_PerkUnlock )
						{
							EPerks perk = ePerk_Null;
							int tier = CBasePerk::eTierInvalid;
							reward.GetPerkAndTierReward(perk, tier);

							CPerkManager * pPerkManager = CPerkManager::GetInstance();
							const SPerkData* pPerkData = pPerkManager->GetPerkData(perk);

							SReceivedFeedItem unlockFeedItem;
							//most data is a copy straight from the promotion item
							unlockFeedItem = *pFeedItem;
							unlockFeedItem.type = eItemType_Unlock;
							unlockFeedItem.creationTime--;	//fudge - make unlock feed item slightly older than original, so when we display them sorted by most recent, they will be after the parent item.
							
							cry_strncpy( unlockFeedItem.pString,  pPerkData->GetIDName(), IC3_MAX_FEEDSTR_LENGTH );

							unlockFeedItem.mUserData[ eUDIndex_MapLocation ] = pFeedItem->mUserData[ eUDIndex_MapLocation ];
							unlockFeedItem.mUserData[ eUDIndex_Unlock_Type ] = eUT_Perk;
							unlockFeedItem.mUserData[ eUDIndex_Unlock_PerkTier ] = tier;
								
							unlockFeedItem.numUserData = eUDIndex_Unlock_Max;

							m_receivedFeedItems.push_back( unlockFeedItem );
						}
					}
				}
			}

		}
	}
	
}

/*static*/ void CNYFeedMgr::OnAddFeedItemComplete( CryLobbyTaskID taskID, ECryLobbyError error, void *arg )
{
	CNYFeedMgr *pThis = (CNYFeedMgr*) arg;
	CRY_ASSERT(pThis->m_currentTaskId == taskID);

	pThis->m_currentTaskId = CryLobbyInvalidTaskID; 
}

void CNYFeedMgr::Subscribe( const bool bSubscribe )
{
	m_bDesiredSubscriptionState	= bSubscribe; 

	// LOGGING
#ifndef _RELEASE
	if(m_feedDebugEnabled->GetIVal())
	{
		CryLogAlways("[NYFEED] - ListenerOnlineState( ) - User signed in, so about to RequestSubscribe() to ensure subscription state in sync - Listener set = [ %s ]", m_pListener ? "TRUE" : "FALSE");
	}
#endif // #ifndef _RELEASE

	RequestSubscribe(m_bDesiredSubscriptionState); 
}

void CNYFeedMgr::SetFeedPushedListener(INYFeedPushListener* pPushListener)
{
	// Only support single listener at present (should be enough for now)
	if(pPushListener)
	{
		m_pListener = pPushListener; 
	}
}


void CNYFeedMgr::RequestSubscribe( const bool bSubscribe ) 
{
	int	enabled=m_feedEnabled->GetIVal();
	if (enabled)
	{
		m_bDesiredSubscriptionState = bSubscribe; 
		if(m_currentTaskId == CryLobbyInvalidTaskID)
		{
			// If we are online and signed in.. we will subscribe now.. if not, as soon as we connect again we will enact the request
			if (gEnv->pLobby->GetLobbyServiceType() == eCLS_Online && CurrentlySignedIn())
			{
				// LOGGING
#ifndef _RELEASE
				if(m_feedDebugEnabled->GetIVal())
				{
					CryLogAlways("[NYFEED] - RequestSubscribe( ) - enacting subscription request ( DesiredSubscriptionState[ %s ], SubscribeRequestDeferred[ %s ])", m_bDesiredSubscriptionState ? "TRUE" : "FALSE",m_bSubscribeRequestDeferred  ? "TRUE" : "FALSE");
				}
#endif // #ifndef _RELEASE

				ICryLobbyService* pLobbyService = gEnv->pLobby->GetLobbyService(eCLS_Online); 
				ICrysis3Lobby *pCrysis3Lobby	  = pLobbyService->GetCrysis3Lobby();
				if(pCrysis3Lobby)
				{
					ICrysis3FeedProvider* pFeedProvider = pCrysis3Lobby->GetFeedProvider();
					if(pFeedProvider)
					{
						const int user = g_pGame->GetExclusiveControllerDeviceIndex();
						ECryLobbyError result		= pFeedProvider->Subscribe(m_bDesiredSubscriptionState,user,&m_currentTaskId,OnSubscribeRequestComplete, OnFeedPushed, this);
						m_bSubscribeRequestDeferred = false; 
						return;
					}
				}
			}
		}
		// LOGGING
#ifndef _RELEASE
		else if(m_feedDebugEnabled->GetIVal())
		{
			CryLogAlways("[NYFEED] - RequestSubscribe( ) - TASK IN PROGRESS - QUEUEING SUBSCRIPTION REQUEST - ( DesiredSubscriptionState[ %s ], SubscribeRequestDeferred[ %s ])", m_bDesiredSubscriptionState ? "TRUE" : "FALSE",m_bSubscribeRequestDeferred  ? "TRUE" : "FALSE");
		}
#endif // #ifndef _RELEASE

		// Try again later
		m_bSubscribeRequestDeferred = true; 
	}
}

/*static*/ void CNYFeedMgr::OnSubscribeRequestComplete( CryLobbyTaskID taskID, ECryLobbyError error, void *arg )
{
	CNYFeedMgr *pThis = (CNYFeedMgr*) arg;
	CRY_ASSERT(pThis->m_currentTaskId == taskID);

	pThis->m_currentTaskId = CryLobbyInvalidTaskID; 
}

/*static*/ void CNYFeedMgr::OnFeedPushed( SReceivedFeedItem* pFeedItems, uint32 numFeedItems, void *arg )
{
	DbgLog( "CNYFeed: on feed pushed" );
	CNYFeedMgr *pThis = (CNYFeedMgr*) arg;

#if ! defined(_RELEASE)
	if( pThis->m_debugFeedPushed )
	{
		//discard the real feed
		return;
	}
#endif

	
	// For now clear any existing feed items and store new. (An addition of delta items may be better in future)
	pThis->m_receivedFeedItems.clear(); 
	for(uint32 i = 0; i < numFeedItems; ++i)
	{
		pThis->AddNewFeedItem( &pFeedItems[i] );
	}

	if( numFeedItems > k_maxReceivedFeedItems )
	{
			DbgLog("[NYFEED] - OnFeedPushed( ) - no more room for incoming feed item - discarding - may want to increase size of received feed item buffer (received:%d / max:%d)", numFeedItems, k_maxReceivedFeedItems);
	}

	if( pThis->m_bProcessingComponentsReady )
	{
		pThis->SpecialSortFeedItems();
	}

	// Let's tell anyone who is interested
	if(pThis->m_pListener)
	{
		pThis->m_pListener->OnFeedPushed(); 
	}
}

int CNYFeedMgr::CalculateCurrentMapLocation() const
{
	int index = -1; 
	char* pMapName = "UNKNOWN";

	if (CGameLobby* pGameLobby = g_pGame->GetGameLobby())
	{
		ILevelSystem *pLevelSystem = gEnv->pGame->GetIGameFramework()->GetILevelSystem();
		if(pLevelSystem != NULL)
		{
			// Remove path
			const char *pStrippedMapName = strstr(pGameLobby->GetCurrentLevelName(), "/");
			if(pStrippedMapName)
			{
				++pStrippedMapName; 
			}

			uint32 crc = gEnv->pSystem->GetCrc32Gen()->GetCRC32Lowercase(pStrippedMapName ? pStrippedMapName : pMapName);

			// O(N) linear search since this function will be infrequently called + v.short list to run through. 
			TMapLocationContainer::const_iterator endIter  = m_mapLocations.end(); 
			for(TMapLocationContainer::const_iterator iter = m_mapLocations.begin(); iter != endIter; ++iter)
			{
				if(iter->m_mapNameCRC == crc)
				{
					index = static_cast<int>(iter - m_mapLocations.begin()); 
					break;
				}
			}

			DesignerWarning(index >= 0, "[NYFEED] - CNYFeedMgr::CalculateCurrentMapLocation()  - No NYFeed.xml data specified for map <%s>", pStrippedMapName); 
		}
	}

	// LOGGING
#ifndef _RELEASE
	if(m_feedDebugEnabled->GetIVal())
	{
		CryLogAlways("[NYFEED] - CalculateCurrentMapLocation( ) - calculated new feed item location (essentially xml data array index) as <%d> - map <%s>", index, pMapName);
	}

#endif // #ifndef _RELEASE

	

	return index; // default
}

//----------------------------------------------------------
const SFeedMapLocation* CNYFeedMgr::GetMapLocationData( const SReceivedFeedItem& queryItem ) const
{
	int mapLocationIndex = -1; 
	if(queryItem.type != eItemType_Broadcast)
	{
		if(FeedUserData::ReadFeedItemMapLocation(queryItem, mapLocationIndex) && mapLocationIndex != -1)
		{
			mapLocationIndex = CLAMP(mapLocationIndex, 0, (int)m_mapLocations.size() - 1);
			return &m_mapLocations[mapLocationIndex]; 
		}
	}
	else if(!m_broadcastLocations.empty())
	{
		const char* pHashTagMarker = "#DLC_";  // e.g. #DLC_1
		const char *pHashtag = strstr(queryItem.pString, pHashTagMarker);  /*strstr(queryItem.pString, pHashTagMarker); */
		if(pHashtag)
		{
			pHashtag += strlen(pHashTagMarker); 
			uint8 dlcIndex = atoi(pHashtag); 
			if(dlcIndex > 0 && dlcIndex < m_broadcastLocations.size())
			{
				return &m_broadcastLocations[dlcIndex]; 
			}
			else
			{
				// fall back
				return &m_broadcastLocations[0];
			}
		}
		else
		{
			// default
			return &m_broadcastLocations[0];
		}
	}

	return NULL; 
}

//----------------------------------------------------------
const SFeedMapLocation* CNYFeedMgr::GetMapLocationData( const uint8 index ) const
{
	if(!m_mapLocations.empty())
	{
		return &m_mapLocations[index < m_mapLocations.size() ? index : 0]; 
	}
	return NULL; 
}

//----------------------------------------------------------
const SFeedMapLocation* CNYFeedMgr::GetMapOriginData( const uint8 mapId ) const
{
	if(!m_originLocations.empty())
	{
		return &m_originLocations[mapId < m_originLocations.size() ? mapId : 0];
	}
	return NULL; 
}

//----------------------------------------------------------
/*static*/void CNYFeedMgr::GetTimeSinceItemCreatedString( const SReceivedFeedItem& inFeedItem, FeedItemTimeString& valueString )
{
	uint8 timeVal;
	uint8 timeScale;

	GetTimeSinceFeedItem( inFeedItem, timeVal, timeScale );
	GetTimeAgoString( timeVal, timeScale, valueString );
}


//----------------------------------------------------------
/*static*/ void CNYFeedMgr::GetTimeSinceFeedItem( const SReceivedFeedItem& inFeedItem, uint8& outTimeVal, uint8& outTimeScale )
{
	time_t currentTime;
	time( &currentTime);

	time_t timeDiff = currentTime - inFeedItem.creationTime;

	struct tm dateTime;

	// convert the seconds difference to structure
	gEnv->pTimer->SecondsToDateUTC(timeDiff, dateTime);

	//time_t is base 1970, but struct tm is base 1900.
	dateTime.tm_year -= 70;

	if( dateTime.tm_year > 0 || dateTime.tm_mon > 0 )
	{
		//more than 1 month, don't care how much
		outTimeVal = 99;
		outTimeScale = eTS_MonthPlus;
	}
	else if( dateTime.tm_yday > 6 ) //more than 6 days measure in weeks
	{
		outTimeVal = (dateTime.tm_yday+3) / 7;
		outTimeScale = eTS_Weeks;
	}
	else if( dateTime.tm_yday > 0 )
	{
		outTimeVal = dateTime.tm_yday;
		if( dateTime.tm_hour > 12 )
		{
			outTimeVal++;
		}
		outTimeScale = eTS_Days;
	}
	else if( dateTime.tm_hour > 0 )
	{
		outTimeVal = dateTime.tm_hour;
		if( dateTime.tm_min > 30 )
		{
			outTimeVal++;
		}
		outTimeScale = eTS_Hours;
	}
	else
	{
		outTimeVal = dateTime.tm_min;
		outTimeScale = eTS_Mins;
	}
}

//----------------------------------------------------------
/*static*/ void CNYFeedMgr::GetTimeAgoString( uint8 timeVal, uint8 timeScale, FeedItemTimeString& valueString )
{	
	if( timeVal == 0 )
	{
		valueString = CHUDUtils::LocalizeString( "@ui_nyfeed_now_ago" );
	}
	else
	{
		CryFixedStringT<8> tempString;
		tempString.Format( "%d", timeVal );

		switch( timeScale )
		{
		case eTS_Mins:
			if( timeVal == 1 )
			{
				valueString = CHUDUtils::LocalizeString( "@ui_nyfeed_minute_ago" );
			}
			else
			{
				valueString = CHUDUtils::LocalizeString( "@ui_nyfeed_minutes_ago", tempString.c_str() );
			}
			break;

		case eTS_Hours:
			if( timeVal == 1 )
			{
				valueString = CHUDUtils::LocalizeString( "@ui_nyfeed_hour_ago" );
			}
			else
			{
				valueString = CHUDUtils::LocalizeString( "@ui_nyfeed_hours_ago", tempString.c_str() );
			}
			break;

		case eTS_Days:
			if( timeVal == 1 )
			{
				valueString = CHUDUtils::LocalizeString( "@ui_nyfeed_day_ago" );
			}
			else
			{
				valueString = CHUDUtils::LocalizeString( "@ui_nyfeed_days_ago", tempString.c_str() );
			}
			break;

		case eTS_Weeks:
			if( timeVal == 1 )
			{
				valueString = CHUDUtils::LocalizeString( "@ui_nyfeed_week_ago" );
			}
			else
			{
				valueString = CHUDUtils::LocalizeString( "@ui_nyfeed_weeks_ago", tempString.c_str() );
			}
			break;

		case eTS_MonthPlus:
			valueString = CHUDUtils::LocalizeString( "@ui_nyfeed_month_plus_ago" );
			break;
		}
	}
}

//----------------------------------------------------------
bool CNYFeedMgr::ShouldShowUnlockInFeed( EUnlockType uType ) const
{
	return ( uType == eUT_Weapon || uType == eUT_Attachment || uType == eUT_Perk );
}

//----------------------------------------------------------
void CNYFeedMgr::AddUnlockFeedItem( SReceivedFeedItem* pParentFeedItem, const SUnlock* pUnlock )
{
	SReceivedFeedItem unlockFeedItem;
	//most data is a copy straight from the skill assessment item
	unlockFeedItem = *pParentFeedItem;
	unlockFeedItem.type = eItemType_Unlock;
	unlockFeedItem.creationTime--;	//fudge - make unlock feed item slightly older than original, so when we display them sorted by most recent, they will be after the parent item.

	const char* namePtr = pUnlock->m_name;
	if( pUnlock->m_type == eUT_Attachment )
	{
		//find the part of the string after "<Weapon_name>."
		if( namePtr = strstr( pUnlock->m_name, "." ) )
		{
			++namePtr;
		}
	}

	cry_strncpy( unlockFeedItem.pString, namePtr, IC3_MAX_FEEDSTR_LENGTH );

	unlockFeedItem.mUserData[ eUDIndex_MapLocation ] = pParentFeedItem->mUserData[ eUDIndex_MapLocation ];
	unlockFeedItem.mUserData[ eUDIndex_Unlock_Type ] = pUnlock->m_type;

	if( pUnlock->m_type == eUT_Perk )
	{
		unlockFeedItem.mUserData[ eUDIndex_Unlock_PerkTier ] = 1;
	}
	unlockFeedItem.numUserData = eUDIndex_Unlock_Max;

	m_receivedFeedItems.push_back( unlockFeedItem );
}

//----------------------------------------------------------
void CNYFeedMgr::CheckFriendCountAward()
{
	CryFixedArray< CryUserID, N_FRIENDS_FOR_FEED_AWARD > friendsFound;
	
	int nFriendsFound = 0;
	uint32 currentFeedSize = m_receivedFeedItems.size();

	for( uint32 iFeedItem = 0; iFeedItem < currentFeedSize; ++iFeedItem )
	{
		const SReceivedFeedItem& item = m_receivedFeedItems[ iFeedItem ];

		if( item.creatorId != CryUserInvalidID && item.type != eItemType_Broadcast )
		{
			//check if we have already found this friend
			bool alreadyFound = false;
			for( int iFriend = 0; iFriend < nFriendsFound; ++iFriend )
			{
				if( friendsFound[ iFriend ] == item.creatorId )
				{
					alreadyFound = true;
					break;
				}
			}

			if( !alreadyFound )
			{
				friendsFound.push_back( item.creatorId ); 
				nFriendsFound++;
				if( nFriendsFound >= N_FRIENDS_FOR_FEED_AWARD )
				{
					//give the dogtag award
					CDogTagProgression::GetInstance()->UnlockDogtag( CDogtag::SStyle::social2, 16, true, false );
					break;
				}
			}
		}
	}

}

//----------------------------------------------------------
//Feed item sorting section
typedef CryFixedArray<SReceivedFeedItem*, k_maxReceivedFeedItems> TFeedItemReferenceList;

bool CompareTimestamps( const SReceivedFeedItem* lhs, const SReceivedFeedItem* rhs )
{
	//Order from most recent to oldest
	return (lhs->creationTime > rhs->creationTime);
}

void SortAndTransfer( TFeedItemReferenceList& sourceList, TFeedItemList& destList )
{
	//sorts the contents of sourceList by time, copies them into destList, and clears source
	std::sort( sourceList.begin(), sourceList.end(), CompareTimestamps );
	
	TFeedItemReferenceList::iterator sourceIt = sourceList.begin();
	TFeedItemReferenceList::iterator sourceEnd = sourceList.end();

	for(; sourceIt < sourceEnd; sourceIt++ )
	{
		destList.push_back( **sourceIt );
	}

	sourceList.clear();
}

void CNYFeedMgr::SpecialSortFeedItems()
{
	//ideally:
	//Broadcast items are first
	//Most recent item is shown next
	//followed by other items from the same player and map as that item (in reverse chronological order)
	//followed by other items from that map, grouped by player, in reverse chronological order
	//followed by most recent item we haven't covered yet
	//etc.

	DbgLog( "CNYFeedMgr::SpecialSortFeedItems" );

	TFeedItemReferenceList copyList;	
	//a copy of all the items we have. We can remove items from here, 
	//after we've decided they will be placed in the sorted list, without effecting the original

	DbgLog( "%d items", m_receivedFeedItems.size() );
	int iItem;
	int limit = m_receivedFeedItems.size();
	for( iItem = 0; iItem < limit; ++iItem )
	{
		copyList.push_back( &m_receivedFeedItems[ iItem ] );

		DbgLog( "Item type %d location %d time %d", m_receivedFeedItems[ iItem ].type, m_receivedFeedItems[ iItem ].mUserData[ eUDIndex_MapLocation ], m_receivedFeedItems[ iItem ].creationTime );
	}

	TFeedItemList* pSortedList = new TFeedItemList();	//allocing on the heap - due to stack exceeding stack 16384
	TFeedItemList& sortedList(*pSortedList);	//our final result. Copies, not references, as we will empty the original when we're done filling this list

	TFeedItemReferenceList groupingList;	//staging area to store items we want to put in next

	//first get all the broadcast items
	//iterate backwards so swap to back and remove is safe
	for( iItem = copyList.size()-1; iItem >= 0; --iItem )
	{
		if( copyList[ iItem ]->type == eItemType_Broadcast )
		{
			groupingList.push_back( copyList[ iItem ] );
			copyList[ iItem ] = copyList[ copyList.size()-1 ];
			copyList.pop_back();
		}
	}

	SortAndTransfer( groupingList, sortedList );

	//start repeated method for grouping and sorting
	while( copyList.size() > 0 )
	{
		//get single most recent item
		int iMostRecent = 0;
		SReceivedFeedItem* mostRecentItem = copyList[ 0 ];

		limit = copyList.size();
		for( iItem = 1; iItem < limit; ++iItem )
		{
			if( copyList[ iItem ]->creationTime > mostRecentItem->creationTime )
			{
				iMostRecent = iItem;
				mostRecentItem = copyList[ iItem ];
			}
		}

		//move this into the grouping list
		groupingList.push_back( mostRecentItem );
		copyList[ iMostRecent ] = copyList[ copyList.size()-1 ];
		copyList.pop_back();

		//group everything with same map and user
		uint32 mapID = mostRecentItem->mUserData[ eUDIndex_MapLocation ];
		CryUserID userID = mostRecentItem->creatorId;
		TFeedItemReferenceList mapGroupingList;

		for( iItem = copyList.size()-1; iItem >= 0; --iItem )
		{
			if( copyList[ iItem ]->mUserData[ eUDIndex_MapLocation ] == mapID ) 
			{
				if( copyList[ iItem ]->creatorId == userID )
				{
					groupingList.push_back( copyList[ iItem ] );
				}
				else
				{
					//we'll want all the items that match map but not user soon, so may as well group them while we have the information
					mapGroupingList.push_back( copyList[ iItem ] );
				}
				copyList[ iItem ] = copyList[ copyList.size()-1 ];
				copyList.pop_back();
			}
		}

		//send this data to the sorted list
		SortAndTransfer( groupingList, sortedList );

		while( mapGroupingList.size() > 0 )
		{
			//find the next most recent user to post an item at this map location
			iMostRecent = 0;
			mostRecentItem = mapGroupingList[ 0 ];

			limit = mapGroupingList.size();
			for( iItem = 1; iItem < limit; ++iItem )
			{
				if( mapGroupingList[ iItem ]->creationTime > mostRecentItem->creationTime )
				{
					iMostRecent = iItem;
					mostRecentItem = mapGroupingList[ iItem ];
				}
			}

			//move this into the grouping list
			groupingList.push_back( mostRecentItem );
			mapGroupingList[ iMostRecent ] = mapGroupingList[ mapGroupingList.size()-1 ];
			mapGroupingList.pop_back();
			
			//group everything with same user
			userID = mostRecentItem->creatorId;

			for( iItem = mapGroupingList.size()-1; iItem >= 0; --iItem )
			{
				if( mapGroupingList[ iItem ]->creatorId == userID )
				{
					groupingList.push_back( mapGroupingList[ iItem ] );
			
					mapGroupingList[ iItem ] = mapGroupingList[ mapGroupingList.size()-1 ];
					mapGroupingList.pop_back();
				}
			}

			//send this data to the sorted list
			SortAndTransfer( groupingList, sortedList );
		}
	}

	//copy list is empty, sorted List must be the full list of sorted items
	//replace original list with sorted list

	m_receivedFeedItems.clear();
	limit = sortedList.size();
	DbgLog( "Sort done, %d items", limit );
	for( iItem = 0; iItem < limit; ++iItem )
	{
		DbgLog( "Item type %d location %d time %d", sortedList[ iItem ].type, sortedList[ iItem ].mUserData[ eUDIndex_MapLocation ], sortedList[ iItem ].creationTime );
		m_receivedFeedItems.push_back( sortedList[ iItem ] );
	}

	SAFE_DELETE(pSortedList);
}


#ifndef _RELEASE
/*static*/ void CNYFeedMgr::DumpFeedItemsCommand( IConsoleCmdArgs *inArgs )
{
	if(s_nyFeedMgr)
	{
		TFeedItemList::const_iterator endIter	 = s_nyFeedMgr->m_receivedFeedItems.end(); 
		TFeedItemList::const_iterator beginIter = s_nyFeedMgr->m_receivedFeedItems.begin(); 
		for(TFeedItemList::const_iterator iter = beginIter; iter != endIter; ++iter)
		{
			CryLogAlways(" ");
			CryLogAlways("---------------------------------------");
			CryLogAlways("------------[FeedItem %d]-------------", static_cast<int>(iter - beginIter));
			iter->DumpInfo(); 

			// Output extra info e.g. The Map this feed item originated from e.g. "c3mp_rooftops"

			const SFeedMapLocation* pMapLoc = s_nyFeedMgr->GetMapLocationData(*iter); 
			if(pMapLoc)
			{
				CryLogAlways("[Map]: %s", pMapLoc->m_mapNameStr.c_str());
			}
			else
			{
				if(iter->type != eItemType_Broadcast)
				{
					CryLogAlways("[Map]: UNKNOWN - FAILED TO GET MAP LOCATION DATA");
				}
				else
				{
					CryLogAlways("[Map]: NONE - BROADCASTS DO NOT HAVE A LOCATION");
				}
			}
			
		}
	}
}
#endif //#ifndef _RELEASE

#ifndef _RELEASE
/*static*/ void CNYFeedMgr::DumpFeedMapLocationsCommand( IConsoleCmdArgs *inArgs )
{
	if(s_nyFeedMgr)
	{
		TMapLocationContainer::const_iterator endIter = s_nyFeedMgr->m_mapLocations.end(); 
		TMapLocationContainer::const_iterator beginIter = s_nyFeedMgr->m_mapLocations.begin(); 
		for(TMapLocationContainer::const_iterator iter = beginIter; iter != endIter; ++iter)
		{
			CryLogAlways(" ");
			CryLogAlways("---------------------------------------");
			CryLogAlways("------------[MapLocation %d]-------------", static_cast<int>(iter - beginIter));
			iter->DumpInfo(); 
		}

		TMapLocationContainer::const_iterator bcEndIter = s_nyFeedMgr->m_broadcastLocations.end(); 
		TMapLocationContainer::const_iterator bcBeginIter = s_nyFeedMgr->m_broadcastLocations.begin(); 
		for(TMapLocationContainer::const_iterator iter = bcBeginIter; iter != bcEndIter; ++iter)
		{
			CryLogAlways(" ");
			CryLogAlways("---------------------------------------");
			CryLogAlways("------------[BroadcastLocation %d]-------------", static_cast<int>(iter - bcBeginIter));
			iter->DumpInfo(); 
		}

		TMapLocationContainer::const_iterator originEndIter = s_nyFeedMgr->m_originLocations.end(); 
		TMapLocationContainer::const_iterator originBeginIter = s_nyFeedMgr->m_originLocations.begin(); 
		for(TMapLocationContainer::const_iterator iter = bcBeginIter; iter != bcEndIter; ++iter)
		{
			CryLogAlways(" ");
			CryLogAlways("---------------------------------------");
			CryLogAlways("------------[OriginLocation %d]-------------", static_cast<int>(iter - bcBeginIter));
			iter->DumpInfo(); 
		}
	}
}
#endif // #ifndef _RELEASE

SFeedItemCircularBuffer::SFeedItemCircularBuffer()
{
	// Init iters
	m_end	= &m_pendingFeedItemBuffer[ARRAY_COUNT(m_pendingFeedItemBuffer)];
	m_first = m_last = &m_pendingFeedItemBuffer[0];
	m_size  = 0; 
}

SFeedItemCircularBuffer::~SFeedItemCircularBuffer()
{

}

const bool SFeedItemCircularBuffer::AddNew( const SRequestedFeedItem& item )
{
	// First of all, check if we can consolidate existing feed items. e.g. 2 promotions pending - only latest needs recording - blaze server will only keep latest anyway.
	if(!ConsolidateWithExisting(item))
	{
		if(m_size < k_maxPendingFeedItemsStruct) // Still have capacity
		{
			// Clear old and add new
			SRequestedFeedItem& old = (*m_last);
			old.Clear(); 
			old = item; 
			++m_size;

			++ m_last;
			if (m_last == m_end)
			{
				m_last = &m_pendingFeedItemBuffer[0];
			}

			return true; 
		}
		return false; 
	}
	return true; 
}

bool SFeedItemCircularBuffer::ConsolidateWithExisting( const SRequestedFeedItem& item )
{
	// Currently only munge promotions together
	if(item.type != eItemType_Promotion)
	{
		return false; 
	}

	if(m_size > 0) 
	{
		int count = 0; 
		SRequestedFeedItem* pNext = m_first;
		while(pNext && count < static_cast<int>(m_size))
		{
			// Overwrite if promotion
			if(pNext->type == eItemType_Promotion)
			{
				pNext->Clear();
				*pNext = item; 
				return true; 
			}

			// Iter
			++pNext; 
			++count; 
			if (pNext == m_end)
			{
				pNext = &m_pendingFeedItemBuffer[0];
			}
		}
	}

	return false; 
}

const SRequestedFeedItem* SFeedItemCircularBuffer::GetNext() const
{
	SRequestedFeedItem* pNext = NULL; 
	if(m_size > 0) 
	{
		pNext = &(*m_first); 
	}
	return pNext; 
}

void SFeedItemCircularBuffer::RemoveNext()
{
	// Not currently dealing with any dynamically allocated memory so don't have to worry about actually 'removing' for now
	// We can just overwrite. 

#ifndef _RELEASE
	// When debugging should make things a bit clearer if we do clear, although its not necessary
	m_first->Clear(); 
#endif // ifndef _RELEASE

	++ m_first;
	if (m_first == m_end)
	{
		m_first = &m_pendingFeedItemBuffer[0];
	}

	CRY_ASSERT(m_size > 0); 
	--m_size; 
}

uint SFeedItemCircularBuffer::Size() const
{
	return m_size; 
}

//---------------------------------------------------
CDatabaseWriteLimiter::CDatabaseWriteLimiter():
m_databaseWriteInterval(360.0f), 
m_timeTillNextAllowedWrite(0.0f),
m_lastClientToWrite(eDBWC_NYFeed)
#ifndef _RELEASE
,m_debugNumWrites(0)
,m_lifetime(0.0f)
#endif //#ifndef _RELEASE
{
	for(int i = 0; i < eDBWC_Max; ++i)
	{ 
		m_clientInterest[i] = false; 
	}

#ifndef _RELEASE
	m_pDebugEnabled=REGISTER_INT("g_DBWriteLimiter_debug", k_defaultNYFeedDebug, NULL, "Usage: g_DBWriteLimiter_debug <1 enabled, 0 disabled>");
#endif //#ifndef _RELEASE

}

void CDatabaseWriteLimiter::Init( const float minDBWriteIntervalInSecs )
{
	m_databaseWriteInterval = minDBWriteIntervalInSecs; 
	m_timeTillNextAllowedWrite = m_databaseWriteInterval; 
}

void CDatabaseWriteLimiter::Update( const float dt )
{
	if(m_timeTillNextAllowedWrite > 0.0f)
	{	
		m_timeTillNextAllowedWrite -= dt; 
		if(m_timeTillNextAllowedWrite < 0.0f)
		{	
			m_timeTillNextAllowedWrite = 0.0f; 
		}
	}

#ifndef _RELEASE
	m_lifetime += dt; 
	if(m_pDebugEnabled->GetIVal())
	{
		OutputStats(false,true); 
	}
#endif // ifndef _RELEASE
}

#ifndef _RELEASE
void CDatabaseWriteLimiter::OutputStats(const bool bLog, const bool bWatch) const
{
	LOGWATCH(bLog, bWatch,"--------- DATABASE WRITE LIMITER ---------");
	LOGWATCH(bLog, bWatch," ");
	LOGWATCH(bLog, bWatch,"[ TimeTillNextWriteAllowed ] : < %.3f / %.3f >",m_timeTillNextAllowedWrite, m_databaseWriteInterval); 
	LOGWATCH(bLog, bWatch,"[ Client Wants to Write? ] : [ NYFeed : %s ] : [ Chall ADD : %s ] [ Chall REMOVE : %s ]", m_clientInterest[eDBWC_NYFeed] ? "TRUE" : "FALSE", m_clientInterest[eDBWC_ChallengeManager_AddChallenge] ? "TRUE" : "FALSE", m_clientInterest[eDBWC_ChallengeManager_RemoveChallenge] ? "TRUE" : "FALSE"); 
	LOGWATCH(bLog, bWatch,"[ LastClientToWrite ] : < %s >",s_clientNames[m_lastClientToWrite]); 
	LOGWATCH(bLog, bWatch," ");
	LOGWATCH(bLog, bWatch,"[ Lifetime ] : < %.1f >", m_lifetime ); 
	LOGWATCH(bLog, bWatch,"[ Total Num writes this session ] : < %d >", m_debugNumWrites); 
	LOGWATCH(bLog, bWatch,"[ Avg num writes per min ] : < %.3f >", m_lifetime ? static_cast<float>(m_debugNumWrites/m_lifetime) * 60.0f : 0.0f); 
	LOGWATCH(bLog, bWatch,"[ Avg num mins per write ] : < %.3f >", m_debugNumWrites ? static_cast<float>(m_lifetime/m_debugNumWrites) / 60.0f : 0.0f); 
	LOGWATCH(bLog, bWatch," ");
	LOGWATCH(bLog, bWatch,"------------------------------------------"); 
}
#endif // #ifndef _RELEASE

bool CDatabaseWriteLimiter::IsWritePermitted(EDBWriteClient client) const
{
	if(m_timeTillNextAllowedWrite <= 0.0f)
	{
		if(m_lastClientToWrite == client)
		{
			// If another client is waiting. We cannot trigger a write till they have had a turn. 
			// If nobody *else* is waiting, go wild. 
			for(int i = 0; i < eDBWC_Max; ++i)
			{
				if(i != client && 
					 m_clientInterest[i] )
				{
					return false; 
				}
			}
		}
		
		// This client may trigger a write and use up the allowance
		return true;
	}

	return false; 
}

void CDatabaseWriteLimiter::OnWritePerformed(EDBWriteClient client)
{
	m_timeTillNextAllowedWrite = m_databaseWriteInterval; 
	m_lastClientToWrite = client; 

#ifndef _RELEASE
	if(m_pDebugEnabled->GetIVal())
	{
		CryLogAlways("[ CDatabaseWriteLimiter ] - Write performed by client < %s > ", s_clientNames[client]); 
		OutputStats(true,false); 
	}
	++m_debugNumWrites;
#endif 
}

void CDatabaseWriteLimiter::RegisterWriteInterest( EDBWriteClient client, const bool bHasDataToBeWritten )
{
	m_clientInterest[client] = bHasDataToBeWritten; 

#ifndef _RELEASE
	if(m_pDebugEnabled->GetIVal())
	{
		if(bHasDataToBeWritten)
		{
			CryLogAlways("[ CDatabaseWriteLimiter ] - Write Interest ADDED by client < %s > ", s_clientNames[client]); 
		}
		else
		{
			CryLogAlways("[ CDatabaseWriteLimiter ] - Write Interest REMOVED by client < %s > ", s_clientNames[client]); 
		}
	}
#endif 
}

//-------------------------------------------------

// play nice with selotaped compiling
#undef DbgLog
#undef DbgLogAlways 


