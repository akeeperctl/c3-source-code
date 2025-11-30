#ifndef __MENUDATA_SERVICE_RECORD_H__
#define __MENUDATA_SERVICE_RECORD_H__

#include "FrontEnd/MenuData.h"

#include "FrontEnd/Menu3dModels/MenuRender3DModelMgr.h"
#include "PersistantStats.h"

#define MENU_SERVICE_RECORD_NUM_ITEMS 7

//////////////////////////////////////////////////////////////////////////

class CMenuServiceRecord: public CMenuObject
{
private:
	typedef std::vector<string> TPerksVector;

public:
	CMenuServiceRecord();
	virtual ~CMenuServiceRecord();

	// CMenuObject
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();
	virtual bool HandleCommand(const char* szCommand, const char* szArgs, void* pUserData);
	// ~CMenuObject

private:
	enum EServiceRecordSceenState
	{
		eSRSS_minimumValue		= 1,
		eSRSS_alone					= eSRSS_minimumValue,
		eSRSS_friendsList		= 2,
		eSRSS_spinner				= 3,
		eSRSS_comparing			= 4,
		eSRSS_maximumValue	= eSRSS_comparing
	};

	const static int MAX_GROUP_STATS = 64;
	typedef CryFixedArray<SPersistantStatsStrings, MAX_GROUP_STATS> TPersistantStatsStringsArray;
	typedef std::vector<const char*> TStringsPushArray;

	void UpdateDisplay();
	void SendPersistantStats();
	void SetupSendStatsGroup(const char *name, EFlashStatsGroupType groupType);
	void SendStatsGroup(bool bLeftStats);
	void SendFriendsList();
	void FinishGroup();

	void SendGeneralTab();
	void SendWeaponsTab();
	void SendSkillKillsTab();
	void SendSupportBonusesTab();
	void SendNanosuitTab();
	void SendVehiclesTab();
	void SendGameModesTab();

	void UpdateGamemodeItems();
	void UpdateWeaponItems();

	void ChangeState(EServiceRecordSceenState newState);
	
#if USE_BLAZE
	void FriendDataAvailable(CRemoteStats* pStats);
	static void FinishedDownloadingStats(bool success, CRemoteStats* pStats, void *arg);
	void StartComparing(const CryUserID & userId, const CryFixedStringT<CRYLOBBY_USER_NAME_LENGTH> & name);
	void SelectFriend (int internalID);
	void ErrorDownloadingStats();
#endif

	void UpdateItemList3DModel(const int slotId, const char* weaponName);

	void AddHeadingString(const char * name);
	void SetRankAndIconHeader(int displayRank, int reincarnations, bool bLeftSide = true);

	template<typename T> void AddStatsStrings (T stat);
	template<typename T> void AddStatsStringsNonNumeric (T stat, const char* pTitle = NULL);
	template<typename T> void AddStatsStringsLowest (T stat);
	template<typename T> void AddStatsStringsUseString (T stat, const char * str);
	template<typename T> void AddMapStatsStrings(T stat, const char * name, const char * paramString);
	template<typename T> void AddMapStatsStringsUseString(T stat, const char * name, const char * str);
	template<typename T> void AddMapStatsStringsNoParam(T stat, const char * name);
	template<typename T> void AddMapStatsStringsNoParamLowest (T stat, const char * name);
	void SendModulesTab();
	void UpdateSuitModulesItems();
	TPersistantStatsStringsArray m_fixedArrayStatsLocal;	// Max num stats sent in 1 group set here
	TPersistantStatsStringsArray m_fixedArrayStatsRemote;
	SSessionStats m_remoteSessionsStats;

	CMenuRender3DModelMgr::TAddedModelIndex m_weaponItem3DModelIds[MENU_SERVICE_RECORD_NUM_ITEMS];

	TPerksVector					 m_perks;

	IFlashPlayer*          m_pFlashPlayer;
	IFlashVariableObject*  m_pRoot;
	IFlashVariableObject*  m_pItemList;
	IFlashVariableObject*  m_pItemListArray;

	CPersistantStats * m_pPersistantStats;
	CPadButtonsDisplay * m_pPadButtonsDisplay;

	EServiceRecordSceenState m_currentState;
	int m_currentWeaponIndex;
	int m_currentGameModeIndex;
	int m_currentPerkIndex;
	bool m_showComparisonData;
	bool m_waitingRemoteStats;
	bool m_hasFriends;
	bool m_onlyCompare;
};



#endif // ~__MENUDATA_SERVICE_RECORD_H__
