/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios
-------------------------------------------------------------------------
History:
- 09:12:2011		Created by Jonathan Bunner
*************************************************************************/

#ifndef __CHALLENGEMANAGER_H__
#define __CHALLENGEMANAGER_H__

//////////////////////
// CHALLENGEMANAGER // 
//////////////////////

#include "PersistantStats.h"
#include <CryFixedArray.h>
#include "GameMechanismManager/GameMechanismBase.h"
#include "Network/Lobby/GameLobbyManager.h"

#include "Challenges.h"
#include "ChallengeEnums.h"
#include "PlayerChallengeCard.h"
#include "RandomDeck.h"
#include "ChallengeHelpers.h"
#include "Network/NYFeed/NYFeedMgr.h" 
#include "ICrysis3Lobby.h"
#include "Network/Squad/ISquadEventListener.h"
#include "Network/FriendManager/IGameFriendsEventListener.h"
#include "Network/Lobby/GameUserPackets.h"

struct IChallengeConfigListener
{
	virtual void ObtainOnlineConfigCompleted() = 0;
	virtual ~IChallengeConfigListener() {}
};

struct IFlashVariableObject;
class CRequestChallengeManagerDownloadConfig; 
class CDatabaseWriteLimiter; 

class CChallengeManager : public IRankedGameListener, public SGameRulesListener, public ISquadEventListener, public IGameFriendsEventListener
{

public:

	CChallengeManager();
	virtual ~CChallengeManager();
	void Init();

	//IRankedGameListener
	virtual void SetRankedGame(const bool rankedGame);
	//~IRankedGameListener
	
	bool CanDoChallenges();
	bool CanProgressChallenges();
	virtual void Update(float dt);

	// Requests
	// Request a challenge of the given type, and optionally provide an array of challenges that cannot be returned as the result. 
	CChallenge* RequestChallenge( const Challenge::EType challengeType, const TChallengeArray* pForbiddenChallenges = NULL);
	void ResetChallengeProgress( CChallenge* pChallenge ); 

	// Notifications
	void NotifyChallengeCompleted( CChallenge* pChallenge );
	void NotifyChallengeFailed( CChallenge* pChallenge );

	// The following notifications would be MUCH nicer as internally handled events/messages to avoid cluttering the interface
	// Would avoid having random systems needing to include + grab + invoke functions on the ChallengeManager. Do not like
	// littering hooks for this class around other systems :( 
	void NotifyMatchActuallyStarted();																					// When the match really starts on PC.
	void NotifyNewMatchStarted(); 
	void NotifyGameSessionEnded();     																				  // When user quits / entire post match sequence finished
	void NotifyLobbySessionEnded();   																				  // When user is kicked/leaves/loses lobby session. 
	void NotifyLobbyChallengeChosen(uint8 lobbychallengeIdx, uint8 challengeTarget, const char* pIssuedByPlayerName); // When this system receives a lobby challenge chosen by somebody else
	void NotifyUserJoinSession(SCryMatchMakingConnectionUID userConnectionUID); 									  // when a user connects to the game lobby

	// Server-origin challenge notifications
	void NotifyNewChallengeReceived( const SChallengeInfo& pendingChallenge ); 

	// SGameRulesListener
	virtual void EnteredGame(){};
	virtual void GameOver(EGameOverType localWinner, bool isClientSpectator);
	// ~SGameRulesListener

	// IGameFriendsEventListener
	virtual void UpdatedFriendsList();
	virtual void UpdatedFriendsPlaygroupDetails() {};
	virtual void FriendEvent(EFriendListenerEvent frientEvent){};
	virtual void StartSearching(const char *pSearchString){};
	virtual void FinishedSearching(){};
	// ~IGameFriendsEventListener

	// Accessors
	void SetEnabled(const bool isEnabled);

	CPlayerChallengeCard& GetPlayerChallengeCard(); 
	const CChallenge* GetChallengeFromIndex(const Challenge::EType type, const int challengeIndex);

	// Networking
	void WriteLobbyChallengePacket(CCryLobbyPacket& packet) const;
	void ReadLobbyChallengePacket(CCryLobbyPacket& packet); 

	// Full challenge details (e.g on selected new)
	void WriteSquadChallengePacket(CCryLobbyPacket& packet, bool bBouncePacket, const SCryMatchMakingConnectionUID& bounceUID) const;
	void ReadSquadChallengePacket(CCryLobbyPacket& packet); 

	// Just challenge progress
	void WriteSquadChallengeProgressPacket(CCryLobbyPacket& packet, bool bBouncePacket, const SCryMatchMakingConnectionUID& bounceUID) const;
	void ReadSquadChallengeProgressPacket(CCryLobbyPacket& packet); 

	// UI
	bool UIShouldShowChallenges() const { return m_bUIShowChallenges; } 
	void UIClearShownChallenges() { m_bUIShowChallenges = false; }

	// MP LOADER
	void CommenceObtainOnlineConfig(IChallengeConfigListener* pObtainConfigListener);
	void RemoveObtainOnlineConfigListener();
	void MPLoaderComplete();
	// ISquadEventListener
	virtual void AddedSquaddie(CryUserID userId);
	virtual void RemovedSquaddie(CryUserID userId);
	virtual void UpdatedSquaddie(CryUserID userId){};
	virtual void SquadLeaderChanged(CryUserID oldLeaderId, CryUserID newLeaderId);
	virtual void SquadNameChanged(const char *pInNewName) {}
	virtual void SquadEvent(ISquadEventListener::ESquadEventType eventType);
	// ~ISquadEventListener

	void UpgradeSquadChallengeToNextProgressionTier(CChallenge& challenge);
	void RefreshSquadChallengeTargetAndXP(CChallenge& challenge);
	void NotifyClientMadeProgressInSquadChallenge(const CChallenge& challenge, uint8 progressMade); 
	void OnNewSquadChallengeChosen(); 

private:

	// Note - If end up with lots of helper funcs etc could always hide behind a pImpl to keep the header more readable.	typedef std::vector<CChallenge*> TChallengeArray; 
	typedef std::vector<CChallenge>  TChallengeContainer; 
	typedef CryFixedStringT<32> TFixedString32;
	typedef CryFixedStringT<16> TFixedString16;
	typedef std::vector<TFixedString32> TSubCategoryList;

	const static uint8 s_maxNumChallengeCompletions = 3; // e.g. 3 == friend challenges can be completed + bounced back and forth until they have been completed 3 times
	const static uint8 s_maxPendingChallenges		= 16; 
	const static uint8 s_maxQueuedRechallenges      = 3; 
	const static uint8 s_maxQueuedPromoteChallenges = 2;
	const static uint8 s_maxQueuedRemoveChallengeTasks = 6;
	const static uint8 s_wouldYouKindlyChallengesToComplete = 25;
	typedef CryFixedArray<SChallengeInfo,s_maxPendingChallenges>	 TPendingChallengeArray; 
	typedef CryFixedArray<const CChallenge*,s_maxQueuedRechallenges> TQueuedRechallengeArray; 
	typedef CryFixedArray<TServerChallengeUID,s_maxQueuedRemoveChallengeTasks> TQueuedRemoveChallengeTaskArray; 
	typedef std::vector<uint8>	 TDesiredSubcategoryLimitArray; // variable size since num sub categories unknown at compile time 

	typedef std::vector<SChallengeProgressionTier> TChallengeProgressionTierArray; 

	struct SChallengeInfoScorePair
	{
		SChallengeInfo challengedata; 
		int8					 achievedScore; 
	};
	typedef CryFixedArray<SChallengeInfoScorePair,s_maxPendingChallenges>	 TPendingCompletedChallengeArray; 

	//Loading
	void InitAssessment(CChallenge* pChallenge, XmlNodeRef node);
	void PerformChallengeCRCGen(); 
	void CRCGenForCategory( TChallengeContainer& challenges );

	// Challenge groups
	void InitChallengeData(XmlNodeRef node);
	void InitSubCategoryData(XmlNodeRef node, TSubCategoryList& subcategoryList);
	void InitChanceChallengeData(XmlNodeRef node, TSubCategoryList& subcategoryList);
	void InitSquadChallengeData(XmlNodeRef node, TSubCategoryList& subcategoryList);
	void InitSocialChallengeData(XmlNodeRef node, TSubCategoryList& subcategoryList);
	void InitLobbyChallengeData(XmlNodeRef node, TSubCategoryList& subcategoryList); 
	void InitUnlockRequirements(CChallenge& challenge, XmlNodeRef node) const;
	void InitChallengeSubCategory(CChallenge& challenge, XmlNodeRef node, const TSubCategoryList& subCategories) const;
	void InitSquadChallengeProgressionTiers(XmlNodeRef node);  

	//Loading stats
	void InitChallengeStat(CChallenge* pChallenge, XmlNodeRef node);
	void GetStatInfo(CChallenge* pSet, const char* stat);
	void GetStatFromType(CChallenge* pSet, const char* stat);

	//Rewards
	void InitRewards(SRewards* pReward, XmlNodeRef node, Challenge::EType challengeType);
	void InitReward(SReward* pReward, XmlNodeRef node, Challenge::EType challengeType);

	// TODO - these are duplicated from SkillAssessments (for now) - TODO refactor and share
	void Rewards(const uint8 xpMultiplier, SRewards* pReward, bool reward, const void* param = NULL, const void* param2 = NULL, const char* description=NULL, const char* descriptionParam=NULL);
	void Reward(const uint8 xpMultiplier, SReward* pReward, bool reward, const void* param = NULL, const void* param2 = NULL, const char* description=NULL, const char* descriptionParam=NULL);

#ifndef _RELEASE
	void DebugUpdate(const float dt); 
	void DumpAllChallengeData(const TChallengeContainer& challengeContainer) const;
#endif //#ifndef _RELEASE

	// CVar
	void RegisterCVars() const;
	void UnregisterCVars() const; 

	// Requests
	CChallenge* RequestChanceChallenge(const TChallengeArray* pForbiddenChallenges);
	CChallenge* RequestSocialChallenge(const TChallengeArray* pForbiddenChallenges);
	CChallenge* RequestSquadChallenge(const TChallengeArray* pForbiddenChallenges);

	void ResetSquadChallenge(CChallenge* pChallenge);

	CChallenge* RequestAppropriateFriendChallenge(const TChallengeArray* pForbiddenChallenges, TServerChallengeUID& outChosenUID); 

	CChallenge* RequestLobbyChallenge(const TChallengeArray* pForbiddenChallenges); 
	CChallenge* GenerateLobbyChallengeFromLocalPlayer(const TChallengeArray* pForbiddenChallenges); 
	void        ConfigureChallengeFromInfo(CChallenge& challenge, const SChallengeInfo& challengeInfo) const; 
	// ~Requests 

	void InitialiseDefaultXP(XmlNodeRef node); 
	void InitXPAwards(CChallenge* pChallenge) const; 

	// Helper functionality - Selection
	CChallenge*	 SelectChallengeFromWorthy(const TChallengeArray& worthyChallengeContainer) const;
	void				 DetermineWorthyChallenges(TChallengeContainer& sourceChallengeContainer, TChallengeArray& worthyChallengeContainer, const TChallengeArray* pForbiddenChallenges);
	int					 GetRecentPlayerStatValue(const CChallenge* pChallenge);
	const TChallengeContainer* SelectArrayByType(const Challenge::EType type) const;
	TChallengeContainer* SelectArrayByType(const Challenge::EType type);
	int					 CalculateChallengeIndex(const CChallenge* pChallenge, const TChallengeContainer& challengeContainer ) const;
	static bool	 IsServer();
	bool				 IsLocalClientWinner() const; 
	bool				 IsChallengeLocked(const CChallenge* pSelected) const;
	bool				 IsChallengeSubCategoryOversaturated(const CChallenge& selected) const;
	bool				 IsChallengeForbidden(const CChallenge* pChallenge, const TChallengeArray* pForbiddenChallenges , const Challenge::EType challengeType) const;
	CChallenge*	 SelectChallengeAtRandom(const TChallengeArray* pForbiddenChallenges, const Challenge::EType challengeType);
	bool				 LocalClientHasLowestConnectionUID() const;  
	bool				 HaveActiveChallengeFromSameSender(const Challenge::EType type, const SChallengeInfo& candidate) const;
	void				 ConfigureExternalChallengeInfoFromChallenge( SChallengeInfoScorePair& outInfo, const CChallenge& inChallenge, const bool bSetSenderIdToLocalUserId = false) const;
	int 				 CalculateChallengeIndexFromCRC(CChallenge::TChallengeCRC inCRC, TChallengeContainer& challengeContainer) const;
	bool				 CurrentlySignedIn() const; 
	bool				 CanAddAnotherOfSubCategory(const TChallengeArray& container, const uint8 subCategoryToAdd) const; 
	int					 GetCountOfSubCategoryInContainer(const uint8 querySubCategory, const TChallengeArray& container, const bool bIncludeCompletedAndFailedInCount) const;
	void				 ConfigureXPFromChildNode(const char* pChildName,uint16& outXp,const XmlNodeRef parentNode); 
	void				 ResetStartingStatValues(Challenge::EType challengeType); 
  bool				 HaveExceededLimitForAvailableFriendChallenges() const;
	int					 CalculateAverageStat( const CChallenge& challenge );
	void				 GetLocalUserDisplayNameNoClan(CryFixedStringT<DISPLAY_NAME_LENGTH>& nameOut) const;

	// Squad helpers
	int					 CalculateRankData(CChallenge& challenge) const; // returns local rank if not squad challenge, else avg rank of self + squaddies
	void				 CalculateLowestSquaddieRankData(int& rank, int& reincarnations) const; 
	void				 InitSquadChallenge(CChallenge& challenge); 
	void				 SetupSquadChallengeProgressionTier(CChallenge& challenge) const;
	void				 SetSquadChallengeForAllSquaddies();
	void				 SetSquadChallengeForSquaddie(CryUserID userId); 
	void				 SquadLeader_UpdateSquaddiesRemoteChallengeProgress(); 
	void				 Squaddie_NotifySquadLeaderToUpdateRemoteChallengeProgress(); 
	void				 UpdateRemoteSquadChallengeProgressForSquaddie(CryUserID userId); 
	bool				 IsUserIDASquaddie(const CryUserID userId) const;

	void PostGameStageEntered(); // When game actually *ends* e.g. 'you won/lost' message appears and stats have been updated

	// Network related
	void ClSendLobbyChallengeDataToServer(const CChallenge* pChallenge, uint8 challengeIdx); 

	// NYFeed / Server
	void NotifyNYFeedChallengeCompleted(const CChallenge* pChallenge, const TChallengeContainer& container) const; 

	// Tasks
	void ProcessFriendChallengeTasks(); 
	void ProcessRemoveChallengeTasks(); 
	void UpdatePollForNewFriendChallenges(const float dt);
	void UpdateGetChallengeXPConfig();

	static void OnRemoveChallengeTaskCompleted(CryLobbyTaskID taskID, ECryLobbyError error, void *arg); // callback from RemoveChallenge()
	static void OnChallengeCompletedTaskComplete(CryLobbyTaskID taskID, ECryLobbyError error, void *arg); // callback from ChallengeCompleted() - server may have decided to create a rechallenge based on this call
	static void OnAddChallengeTaskComplete(CryLobbyTaskID taskID, ECryLobbyError error, void *arg);			  // callback from AddChallenge() - server will have created a new friend challenge based on this call
	static void OnGetFriendChallengesComplete(CryLobbyTaskID taskID, ECryLobbyError error, SChallengeInfo* pChallenges, uint32 numChallenges, void *arg);		// callback from GetChallenges() - server will provide new friend challenges to us based on this callback
	static void OnGetChallengeXPConfig(CryLobbyTaskID taskID, ECryLobbyError error, SChallengeXPConfig* pConfig, void *arg); // Callback from GetChallengeXp() - server provides these for easy/medium/hard difficulties on a per type basis (social/challenge/lobby)

	// Friend challenges
	void RemoveFriendChallengeFromInbox(const CChallenge* pChallenge);
	void FlagPotentialRechallenge(const CChallenge* pChallenge); 
	void FlagSocialChallengeForPromotion(const CChallenge* pChallenge);
	void RemoveMyFriendChallengeFromServer(const TServerChallengeUID challengeUID); 
	void RemoveMyFriendChallengeFromInbox(const TServerChallengeUID challengeUID); 
	void BuildAnyPendingFriendRechallenges(); 
	void BuildAnyPendingChallengePromotions();
	void PromoteChallengeToFriendChallenge(const CChallenge* pChallenge);
	void RemoveObsoleteChallengesFromFriendInbox(); 
	
	// TODO [Really!!!] - Flags!!!!!! :(
	bool m_bEnabled; 
	bool m_bIsRankedGame;
	bool m_bInPostGame; 
	bool m_bHaveLocalPlayer; 
	bool m_bUIShowChallenges;
	bool m_bInitialised; 
	bool m_bNewSquaddiesToBrief; ;

	CPersistantStats* m_pPersistantStats; 

	// 4 types of challenge currently supported
	TChallengeContainer m_chanceChallenges; 
	TChallengeContainer m_lobbyChallenges; 
	TChallengeContainer m_socialChallenges; 
	TChallengeContainer m_squadChallenges;

	// Inbox for friend pending friend challenges 
	TPendingChallengeArray  m_pendingFriendChallengeInbox; 

	// outbox for desired rechallenges/promotions (prior to round end, before we know final 'achieved' stat)
	TQueuedRechallengeArray m_flaggedRechallenges;
	TQueuedRechallengeArray m_flaggedPromoteToFriendChallenges;;

	// PendingTasks
	TPendingCompletedChallengeArray m_pendingFriendChallengeTasks;
	TQueuedRemoveChallengeTaskArray m_pendingRemoveChallengeTasks;

	// Random deck used to deal out chance challenges
	CRandomNumberDeck m_randomChanceDeck; 
	CRandomNumberDeck m_randomSquadDeck; 

	TChallengeProgressionTierArray m_squadChallengeProgressionTiers; 

	// Player Challenge card (handles dealing with which challenges are selected/completed/failed etc)
	CPlayerChallengeCard m_playerChallengeCard; 

	// After each match, a lobby challenge is chosen based on a certain player's stat, and cached here until required by the CPlayerChallengeCard 
	CChallenge* m_pChosenLobbyChallenge;

	// Preloading any online config
	IChallengeConfigListener* m_pObtainConfigListener; 
	CDatabaseWriteLimiter*    m_pDatabaseWriteLimiter;
	
	// Useful state vars
	EGameOverType m_gameOverType; 
	CryLobbyTaskID m_currentTaskId;
	float					m_timeTillNextPollForFriendChallenges;

	// Xp
	SChallengeXPConfig m_xpConfig; 
	bool m_bReattemptAcquireXPConfig; 

	uint16	m_numGamesPlayedInThisLobby; 

	// Contains the *desired* limit for a particular subcategory in any one challenge card row
	TDesiredSubcategoryLimitArray m_desiredSubCategoryLimits; 

#ifndef _RELEASE
	TSubCategoryList m_subCategoryNameList; 
#endif // #ifndef _RELEASE

	ILINE bool IsDuplicateChallengeInfo(const SChallengeInfo& lhs, const SChallengeInfo& rhs) const
	{
		if( lhs.m_challenge_id	  == rhs.m_challenge_id &&
			lhs.m_senderUID		  == rhs.m_senderUID &&
			lhs.m_target		  == rhs.m_target &&
			lhs.m_numCompletions  == rhs.m_numCompletions)
		{
			return true; 
		}
		else
		{
			return false; 
		}
	}
};


#endif //#ifndef __CHALLENGEMANAGER_H__
