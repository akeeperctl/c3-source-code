#ifndef __MENUDATA_MP_NEWYORKFEED_H__
#define __MENUDATA_MP_NEWYORKFEED_H__

#include "FrontEnd/MenuData.h"
#include "FrontEnd/Menu3dModels/MenuRender3DModelMgr.h"
#include "Network/NYFeed/NYFeedMgr.h"
#include "Network/FriendManager/GameFriendData.h"
#include "HUD/HUDDefines.h"
#include "HUD/Utility/TypeWriter.h"
#include "IPatchPakManagerListener.h"

//////////////////////////////////////////////////////////////////////////

// MP NY Feed Background controller.
class CMenuMPNewYorkFeed: public CMenuObject, public INYFeedPushListener, public IPatchPakManagerListener
{
public:
	CMenuMPNewYorkFeed();
	virtual ~CMenuMPNewYorkFeed();

	// CMenuObject
	void Initialize(const XmlNodeRef pParamNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();
	virtual void Update(float frameTime);

	virtual bool HandleCommand(const char* szCommand, const char* szArgs, void* pUserData);
	// ~CMenuObject

	// INYFeedPushListener
	virtual void OnFeedPushed(); 
	// ~INYFeedPushListener

	// IPatchPakManagerListener
	virtual void UpdatedPermissionsNowAvailable();
	// ~IPatchPakManagerListener

	static bool CreateFeedFlashObjectFromFeedItem(const SReceivedFeedItem& feedItem, IFlashVariableObject *pNewObject);

#ifndef _RELEASE
	static bool PopulateDummyFeedItem(SReceivedFeedItem& dummyFeedItem, const EFeedItemType messageType);
#endif // #ifndef _RELEASE

private:
	void UpdateCachedFeedList();

	void UpdateState_AtOrigin(bool bStateTimerExpired);
	void UpdateState_ZoomingToLocation( bool bStateTimerExpired );
	void UpdateState_AtLocation(bool bStateTimerExpired);
	void UpdateState_ZoomingToOrigin(bool bStateTimerExpired);

	void UpdateAtCurrentLocation(SReceivedFeedItem& feedItem);
	void ZoomToLocation(SReceivedFeedItem& feedItem);
	void ZoomToOrigin(); 
	void ProcessNewFeedItemsReceived(); 

	static bool CreateFeedFlashObjectFromBroadcast(const SReceivedFeedItem& feedItem, IFlashVariableObject *pNewObject);
	static bool CreateFeedFlashObjectFromPromotion(const SReceivedFeedItem& feedItem, IFlashVariableObject *pNewObject);
	static bool CreateFeedFlashObjectFromUnlock(const SReceivedFeedItem& feedItem, IFlashVariableObject *pNewObject);
	static bool CreateFeedFlashObjectFromAccomplishment(const SReceivedFeedItem& feedItem, IFlashVariableObject *pNewObject);


#ifndef _RELEASE
	void DebugUpdate();
	static void	ForceFeedRefreshCommand(IConsoleCmdArgs *inArgs);
#endif // #ifndef _RELEASE

	IFlashPlayer*          m_pFlashPlayer;
	IFlashVariableObject*  m_pFeedObjectRoot;

	CMenuRender3DModelMgr::TAddedModelIndex m_weaponModelFeedA;
	CMenuRender3DModelMgr::TAddedModelIndex m_weaponModelFeedB;

	enum EState
	{
		EState_AtOrigin						= 0,
		EState_ZoomingToLocation,
		EState_AtLocation,
		EState_ZoomingToOrigin,
	};
	
	TFeedItemList	m_cachedFeedItems;
	EState 			m_state; 
	int 			m_currentFeedItemIndex;
	float 			m_stateTimer;

	// 'history' data about most recent zoomed location
	float 					m_timeShouldTakeToReturnToOrigin;
	const SFeedMapLocation* m_pLastMapLocation;
	
	bool					m_bNewFeedItemsReceived;
	bool					m_bForceFeedRefresh;
	bool					m_bAllCurrentFeedItemsShown;

#ifndef _RELEASE
	static CMenuMPNewYorkFeed* s_menuMPNewYorkFeed;
	uint8 					   m_lastForcedCycleLocation; 
#endif //#ifndef _RELEASE
};

//////////////////////////////////////////////////////////////////////////

// MP NY Feed Bar (use in the lobby.
class CMenuMPNewYorkFeedBar: public CMenuObject, public INYFeedPushListener, public IPatchPakManagerListener
{
public:
	CMenuMPNewYorkFeedBar();
	virtual ~CMenuMPNewYorkFeedBar();

	// CMenuObject
	void Initialize(const XmlNodeRef pParamNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();
	virtual void Update(float frameTime);

	virtual bool HandleCommand(const char* szCommand, const char* szArgs, void* pUserData);
	// ~CMenuObject

	// INYFeedPushListener
	virtual void OnFeedPushed(); 
	// ~INYFeedPushListener

	// IPatchPakManagerListener
	virtual void UpdatedPermissionsNowAvailable();
	// ~IPatchPakManagerListener

	static const char* const k_updateFeedCmd;

private:
	void UpdateCachedFeedList();
	void SetFeedDescription(const SReceivedFeedItem& feedItem);
	void UpdateFeedItem(SReceivedFeedItem& feedItem);
	void ProcessNewFeedItemsReceived(); 

#ifndef _RELEASE
	void DebugUpdate();
#endif // #ifndef _RELEASE

	CryFixedStringT<32>		m_pLoaderPath;
	CryFixedStringT<32>		m_pFeedFlashPath;

	CMenuRender3DModelMgr::TAddedModelIndex m_weaponModelFeedA;
	CMenuRender3DModelMgr::TAddedModelIndex m_weaponModelFeedB;

	CTypeWriterUI					m_typeWriter;

	TFeedItemList					m_cachedFeedItems;
	int 									m_currentFeedItemIndex;
	float 								m_nextItemTimer;

	IFlashPlayer*					m_pFlashPlayer;
	IFlashVariableObject*	m_pRoot;
	IFlashVariableObject* m_pTypeWriterHeading;
	IFlashVariableObject* m_pTypeWriterTime;
	IFlashVariableObject* m_pTypeWriterText;

	bool					m_bNewFeedItemsReceived;
	bool					m_bForceFeedRefresh;
};

#endif // ~__MENUDATA_MP_NEWYORKFEED_H__
