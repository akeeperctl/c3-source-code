#ifndef __CNYFEEDMGR_H__
#define __CNYFEEDMGR_H__

#include "ICryTCPService.h"
#include "ICryLobby.h"
#include "DownloadMgr.h"
#include "DogTagProgression.h"
#include <CryFixedArray.h>
#include "ICrysis3Lobby.h"

// Defines
static const int		k_maxPendingFeedItemsStruct = 10;
static const int		k_maxReceivedFeedItems	    = 50;

// Defines
static const int		k_maxBroadcastMessageLength=100;

#ifndef _RELEASE
static const int		k_maxUserNameLength=64;
static const int		k_maxChallengeDescLength=100;
#endif //ifndef _RELEASE

struct SFeedItemCircularBuffer
{
public: 
	SFeedItemCircularBuffer(); 
	~SFeedItemCircularBuffer(); 

	const bool				  AddNew(const SRequestedFeedItem& item); 
	const SRequestedFeedItem* GetNext() const; 
	void					  RemoveNext(); 
	uint					  Size() const; 

private:

	// If candidate item is dupe of existing queued item, and can merge.. do so. 
	bool	ConsolidateWithExisting( const SRequestedFeedItem& item );

	SRequestedFeedItem m_pendingFeedItemBuffer[k_maxPendingFeedItemsStruct];

	SRequestedFeedItem *m_first; 
	SRequestedFeedItem *m_last; 
	SRequestedFeedItem *m_end; 
	uint m_size; 
};

typedef CryFixedArray<SReceivedFeedItem, k_maxReceivedFeedItems> TFeedItemList;

typedef CryFixedStringT<32> FeedItemTimeString;

// A System that wishes to be told when the feed has been updated should implement this
struct INYFeedPushListener
{
	virtual ~INYFeedPushListener(){}
	virtual void OnFeedPushed() = 0; 
};


// Struct(s) used by NYFEED front end - generated from NYFeed.xml. 
// Feed items are assigned a location, each location maps to one of these configs e.g. 
// a feed item created on "C3mp_rooftops" would have a config defined here to control 
// cam pos/orientation, position on map to look at etc. 
struct SFeedMapLocation
{
	SFeedMapLocation(): 
	m_cameraPos(ZERO),
	m_cameraRot(ZERO),
	m_scale(ZERO),
	m_mapNameCRC(0),
	m_timeToLoc(0.0f),
	m_timeFromLoc(0.0f),
	m_flashLocationIndex(0),
	m_mapId(0),
	m_flashMapImage(0)
	{
		m_mapNameStr = "UNKNOWN";
	}
	 
	Vec3 m_cameraPos; 
	Vec2 m_cameraRot; 
	Vec2 m_scale;
	CryFixedStringT<64> m_mapNameStr;
	float m_timeToLoc;
	float m_timeFromLoc;
	uint32 m_mapNameCRC;
	uint8 m_mapId;							  // 0 for NY, 1 for DLC1 etc etc
	uint8 m_flashLocationIndex;		// which location should be animated in flash
	uint8 m_flashMapImage;        // Index for which map texture to show on this feed item (e.g. skyline)

	void DumpInfo() const
	{
		CryLogAlways("[MapName Str]: %s", m_mapNameStr.c_str());
		CryLogAlways("[MapName CRC]: %u", m_mapNameCRC);
		CryLogAlways("[Camera  Pos]: <%.3f, %.3f, %.3f>", m_cameraPos.x, m_cameraPos.y, m_cameraPos.z);
		CryLogAlways("[Camera  Rot]: <%.3f, %.3f>", m_cameraPos.x, m_cameraRot.y);
		CryLogAlways("[Scale]: <%.3f, %.3f>", m_scale.x, m_scale.y);
		CryLogAlways("[TimeToLoc]: <%.3f>", m_timeToLoc);
		CryLogAlways("[TimeFromLoc]: <%.3f>", m_timeFromLoc);
		CryLogAlways("[MapId]: <%u>", m_mapId);
		CryLogAlways("[FlashLocIndex]: <%u>", m_flashLocationIndex);
	}
};

//------------------------------------------------------
// Manages client-side limitingof  requests to blaze to perform database writes 
// Enforces time limt + 'fair' sharing of write permissions for feed items and other systems e.g. challenges. 
enum EDBWriteClient
{
	eDBWC_NYFeed = 0,												// Lowest priority
	eDBWC_ChallengeManager_AddChallenge,
	eDBWC_ChallengeManager_RemoveChallenge, // Highest priority
	eDBWC_Max,
};

#ifndef _RELEASE
static const char* s_clientNames[] = 
{
	"NYFeed",
	"ChallengeManager_ADD",
	"ChallengeManager_REMOVE",
	"Max",
};
#endif // #ifndef _RELEASE

class CDatabaseWriteLimiter
{
public:
	CDatabaseWriteLimiter(); 
	virtual ~CDatabaseWriteLimiter(){};

	void Init(const float minDBWriteIntervalInSecs);

	void Update(const float dt); 

	// Informs the limiter whether or not the client specified is currently waiting to write
	void RegisterWriteInterest(EDBWriteClient client, const bool bHasDataToBeWritten);

	// Is the client specified permitted to write?
	bool IsWritePermitted(EDBWriteClient client) const; 

	// The client specified has triggered a write
	void OnWritePerformed(EDBWriteClient client); 

private:

	float					 m_databaseWriteInterval; 
	float					 m_timeTillNextAllowedWrite;

	bool					 m_clientInterest[eDBWC_Max];
	EDBWriteClient m_lastClientToWrite; 

#ifndef _RELEASE
	void					 OutputStats(const bool bLog, const bool bWatch) const;
	int						 m_debugNumWrites; 
	float					 m_lifetime; 
	ICVar*				 m_pDebugEnabled;
#endif // #ifndef _RELEASE
};

//------------------------------------------------------
class CNYFeedMgr
{
public:

	enum ETimeScale
	{
		eTS_Mins,
		eTS_Hours,
		eTS_Days,
		eTS_Weeks,
		eTS_MonthPlus,
	};

	typedef std::vector<SFeedMapLocation>  TMapLocationContainer;

	CNYFeedMgr();
	virtual ~CNYFeedMgr();

	void Update(float fDeltaTime);

	// Feed 
	void AddFeedItem(SRequestedFeedItem& request);
	const TFeedItemList& GetFeedItems() const {return m_receivedFeedItems;} 

	// Sets subscription state, and if true will inform the push listener when new feed items received 	// NOTE - currently support only a SINGLE listener. 
	void Subscribe(const bool bSubscribe); 
	void SetFeedPushedListener(INYFeedPushListener* pListener); 

	// Returns the Map location data for a given feed item, NULL if no location.
	// NOTE: BROADCAST type feed items WILL NOT RETURN A MAP LOCATION (can change e.g. Do we have a HQ location?)
	const SFeedMapLocation* GetMapLocationData(const SReceivedFeedItem& queryItem) const; 
	const SFeedMapLocation* GetMapLocationData(const uint8 index) const;
	const SFeedMapLocation* GetMapOriginData(const uint8 mapId) const; 
	const uint8 GetNumMapLocationDatas() {return m_mapLocations.size();} 


	// External access to the DB write limiter
	ILINE CDatabaseWriteLimiter& GetDatabaseWriteLimiter() {return m_databaseWriteLimiter;}

	static void GetTimeSinceItemCreatedString( const SReceivedFeedItem& inFeedItem, FeedItemTimeString& valueString );

	void CheckFriendCountAward();

#ifndef _RELEASE
	bool GetDebugFeedPushed() const { return m_debugFeedPushed; }
#endif

private:
	        
	// Helpers
	void		Init(); 
	void		InitXmlData(XmlNodeRef node); 
	void		ExtractLocationDetails( XmlNodeRef pMapLocation, SFeedMapLocation &newMapLocation ) const; 

	void		Clear();
	CryUserID	GetLocalUserId();
	
	void		ProcessPendingFeedItemsToSend(); 
	static void ListenerOnlineState(UCryLobbyEventData eventData, void *pUserParam);
	void		RequestNYFeed();
	void		RequestSubscribe(const bool bSubscribe);
	int			CalculateCurrentMapLocation() const; 

	static void	GetTimeSinceFeedItem( const SReceivedFeedItem& inFeedItem, uint8& outTimeVal, uint8& outTimeScale );
	static void GetTimeAgoString( uint8 timeVal, uint8 timeScale, FeedItemTimeString& valueString );

	// FeedProvider functionality

	static void OnFeedObtained(CryLobbyTaskID taskID, ECryLobbyError error, SReceivedFeedItem* pFeedItems, uint32 numFeedItems, void *arg);
	static void OnAddFeedItemComplete(CryLobbyTaskID taskID, ECryLobbyError error, void *arg);
	static void OnSubscribeRequestComplete(CryLobbyTaskID taskID, ECryLobbyError error, void *arg);
	static void OnFeedPushed(SReceivedFeedItem* pFeedItems, uint32 numFeedItems, void *arg);

	void AddNewFeedItem( SReceivedFeedItem* pFeedItem );
	void ProcessFeedItem( SReceivedFeedItem* pFeedItem );

	void AddUnlockFeedItem( SReceivedFeedItem* pParentFeedItem, const SUnlock* pUnlock ); 
	
	bool ShouldShowUnlockInFeed( EUnlockType uType ) const;

	void SpecialSortFeedItems();

	CryLobbyTaskID		    m_currentTaskId;
	SFeedItemCircularBuffer m_pendingFeedItemsToSend; // Items that need to be sent live here 
	TFeedItemList			m_receivedFeedItems;	  // Current 'live' feed lives here

	bool					m_bDesiredSubscriptionState;
	bool					m_bSubscribeRequestDeferred;
	bool					m_bProcessingComponentsReady;
	INYFeedPushListener*	m_pListener; 

	TMapLocationContainer m_mapLocations; 
	TMapLocationContainer m_broadcastLocations; 
	TMapLocationContainer m_originLocations; 

	CDatabaseWriteLimiter m_databaseWriteLimiter; 

	// Debug related
#ifndef _RELEASE
	static void	DumpFeedItemsCommand(IConsoleCmdArgs *inArgs);
	static void	DumpFeedMapLocationsCommand(IConsoleCmdArgs *inArgs);
	static void CmdReloadXml( IConsoleCmdArgs *pArgs );
	static void CmdCreatePromotionItem( IConsoleCmdArgs* pCmdArgs );
#endif

	ICVar	*m_feedEnabled;

#ifndef _RELEASE
	ICVar	*m_feedDebugEnabled;
	static CNYFeedMgr* s_nyFeedMgr;
	bool m_debugFeedPushed;
#endif

};



#endif //__CNYFEEDMGR_H__
