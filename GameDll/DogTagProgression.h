/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios
-------------------------------------------------------------------------
History:
- 31/03/2010	Created by Tom Houghton
*************************************************************************/

#ifndef __DOGTAGPROGRESSION_H__
#define __DOGTAGPROGRESSION_H__

#include "GameRulesTypes.h"
#include "Dogtag.h"
#include "AutoEnum.h"
#include "PlayerProgression.h"
#include "ICrysis3Lobby.h"

#define DTP_MAX_DOGTAGS_PER_STYLE 64

#define DTP_MAX_TOTAL_DOGTAGS 350

#define DTP_DATA_INTS_COUNT (DTP_MAX_DOGTAGS_PER_STYLE/32)


enum EDTPData
{
	eDTPD_NumTimesCollected = 0,
	eDTPD_NumTimesAwarded,
	eDTPD_Valid,
	eDTPD_Unlocked,
	eDTPD_Visible,
	eDTPD_Unlocked_AfterMatch,
	eDTPD_Visible_AfterMatch,
};

enum EDTPEvent
{
	eDTPE_PickedUp = 0,
	eDTPE_NUM
};

#define NUM_DOGTAG_FRAMES 16

class CPlayer;
struct IFlashPlayer;
struct IFlashVariableObject;
struct SDogtagReport;

#define MAX_STYLENAME_LENGTH 16

#define EVENT_DOGTAG_ID 16

class CDogTagProgression : public SGameRulesListener
{
public:

	union UDTPEventData
	{
		struct SPickedUp
		{
			CDogtag::STagInfo *tagInfo;
		}
		pickedUp;
		struct SRankUp
		{
			int  newRank;
		}
		rankUp;
	};

private:
	struct SDogTagUnlock 
	{
		static const uint16  k_MAX_NUM_TIMES_COLLECTED = (0xFFFF);
		static const uint16  k_MAX_NUM_TIMES_AWARDED = (0xFFFF);

		uint64	m_dateUnlocked;
		uint32	m_timeEquipped;
		uint16  m_numTimesCollected;  // (max 65,535)
		uint16  m_numTimesAwarded;		// (max 65,535)

		uint8  m_isValid : 1 ;
		uint8  m_isUnlocked : 1 ;
		uint8  m_unlockAfterMatch : 1 ;
		uint8  m_uiUnlock : 1 ;
		uint8  m_uiStarItem : 1 ;

		uint8  m_updated : 1;

		void Collected()
		{
			m_numTimesCollected++;
			m_updated = true;
		}

		void Awarded()
		{
			m_numTimesAwarded++;
			m_updated = true;

			if( m_dateUnlocked == 0 )
			{
				time_t currentTime;
				time( &currentTime);
				m_dateUnlocked = currentTime;
			}
		}

		void Equipped( uint32 time )
		{
			m_timeEquipped += time;
			m_updated = true;
		}
	};

	struct SDogTagUnlockSet
	{
		void Init(SDogTagUnlock* pArr, const uint32 arrMax, const uint32 startIndex, const char* pName )
		{
			m_pUnlocksArray = pArr;
			m_maxUnlocks = arrMax;
			m_numUnlocks = 0;
			m_startIndex = startIndex;

			m_name = pName;
		}
		void AddCpy(const int id, const SDogTagUnlock* dtu)
		{
			CRY_ASSERT( (id >= 0) && ((uint32)id < m_maxUnlocks) );
			CRY_ASSERT(!m_pUnlocksArray[id].m_isValid);
			CRY_ASSERT(dtu);
			memcpy(&m_pUnlocksArray[id], dtu, sizeof(m_pUnlocksArray[id]));
			m_pUnlocksArray[id].m_isValid = 1;
			++m_numUnlocks;
		}
		SDogTagUnlock* Add(const int id)
		{
			CRY_ASSERT((id >= 0) && ((uint32)id < m_maxUnlocks));
			CRY_ASSERT(!m_pUnlocksArray[id].m_isValid);
			m_pUnlocksArray[id].m_isValid = 1;
			++m_numUnlocks;
			return &m_pUnlocksArray[id];
		}
		SDogTagUnlock* GetPtr(const uint id)
		{
			CRY_ASSERT((id >= 0) && (id < m_maxUnlocks));
			return ((((id >= 0) && (id < m_maxUnlocks)) && m_pUnlocksArray[id].m_isValid) ? &m_pUnlocksArray[id] : NULL);
		}
		int GetMax()
		{
			return m_maxUnlocks;
		}
		int GetNum()
		{
			return m_numUnlocks;
		}
		int GetStartIndex()
		{
			return m_startIndex;
		}
	private:
		SDogTagUnlock*  m_pUnlocksArray;
		uint32  m_maxUnlocks;
		uint32  m_numUnlocks;
		uint32  m_startIndex;

		CryFixedStringT<MAX_STYLENAME_LENGTH> m_name;
	};
	
public:

	CDogTagProgression();
	virtual ~CDogTagProgression();

	static CDogTagProgression* GetInstance();

	void Init();

	void Update(CPlayer* pPlayer, float deltaTime);

	const int GetCurrentDogTagSkinStyle() { return m_curDogTagSkinStyle; }
	const int GetCurrentDogTagSkinId() { return m_curDogTagSkinId; }
	const int GetCurrentDogTagSpecial() { return m_curDogTagSpecial; }

	void SetCurrentDogTag(int style, int id);
	const bool HasSpecialDogtags() const;
	void SetNextSpecialDogTag();
	void SetCurrentSpecialDogTag(int special);

	ILINE bool HasPendingChanges() { return m_hasPendingChanges; }
	ILINE void ClearPendingChanges() { m_hasPendingChanges = false; }

	// Dogtag Grid
	ILINE bool HasPendingUpdate() { return m_hasPendingUpdate; }
	ILINE void SetPendingUpdate(bool needsUpdate) { m_hasPendingUpdate = needsUpdate; }

	const int GetData(const CDogtag::SStyle::EEnum& styleSet, const int id, const EDTPData dataType);
	const char* GetName(const CDogtag::SStyle::EEnum& styleSet, const int id, char* outStr, const int strSz);

	bool GetStyleIdFromUnlockName( const char* unlockName, int& outStyle, int& outDogtagId, char* outTagName, int strSz );


	const int GetNDogtagsInSet( CDogtag::SStyle::EEnum styleSet );

	int64 GetClientDogtagInfoAsInt64();
	void SetDogtagIntoToInt64(int64 &info, const uint8 &rank, const uint8 &defaultMode, const uint8 &armour, const uint8 &stealth, const uint8 &style, const uint8 &id, const uint8 &special, const uint8 &reincarnations);
	static void GetDogtagInfoFromInt64(const int64 &info, uint8 &rank, uint8 &defaultMode, uint8 &armour, uint8 &stealth, uint8 &style, uint8 &id, uint8 &special, uint8 &reincarnations);
	static CDogtag::STagInfo GetDogtagInfoFromInt64(const int64 &info);

	//TODO: replace references to Int64 versions with uint32 versions, save memory and code
	uint32 GetClientDogtagInfoAsUInt32();
	static void SetDogtagInfoToUInt32( uint32 &info, const uint8 rank, const uint8 reincarnations, const uint8 id, const uint8 style, const uint8 special );
	static void GetDogtagInfoFromUInt32( const uint32 info, uint8 &rank, uint8 &reincarnations, uint8 &id, uint8 &style, uint8 &special );
	static CDogtag::STagInfo GetDogtagInfoFromUInt32 (const uint32 info );

	void UnlockDogtag(const CDogtag::SStyle::EEnum& styleSet, const int id, bool isNew, bool awardEvenIfUnlocked );
	bool HaveEarnedDogtag( CDogtag::SStyle::EEnum styleSet, const int id);
	void UnlockedDogtag(const CDogtag::SStyle::EEnum& styleSet, const int id);
	void Event(const EDTPEvent e, const UDTPEventData* data);

	void UnlockFrame( uint iFrame, bool isNew );

	void UpdateFlashDogtagGrid(CDogtag::SStyle::EEnum style, IFlashVariableObject *pFlashObj);

	void GetClientDogtagInfo(CDogtag::STagInfo &tagInfo);

	// SGameRulesListener
	virtual void EnteredGame();
	virtual void GameOver(EGameOverType localWinner, bool isClientSpectator);
	// ~SGameRulesListener

	void LoadFromStats( SCrysis3DogtagStats* pDogtagStats );

  // resets the dtu after on profile load
	void Reset();

	int GetNumUnlockedDogtags();

	void GetTotalDogTagCounts( uint32 *outUnlocked, uint32 *outTotal, int skipFlags );		// Counts dogtags unlocked and total dogtags
	float GetDogTagRowFracs(const CDogtag::SStyle::EEnum& style, const uint32 rowNum);		// Returns the faction a row is complete

	SDogtagReport* GetUpdateDogtagsReport();
	void UpdateLocalStats( SCrysis3DogtagStats* pStats );

	void UpdateCurrentDogtagEquippedTime( uint32 timeEquipped );

#ifndef _RELEASE
	static void CmdGiveDogtag( IConsoleCmdArgs* pCmdArgs );
	
	static void CmdFakePickupDogtag(IConsoleCmdArgs* pCmdArgs);
	static void CmdDogtagInfoInt64Test(IConsoleCmdArgs* pCmdArgs);
	static void CmdTestDogtagInfoUint32(IConsoleCmdArgs* pCmdArgs);
#endif

	bool HasUINewDisplay(CDogtag::SStyle::EEnum style) const { return m_unlockHasUINewDisplay[style]; }
	void RemoveViewedUINewDisplaysForStyle(CDogtag::SStyle::EEnum style);
	void RemoveViewedUINewDisplays();

	void CheckPresale();

	bool HasNewUnlocks (CDogtag::SStyle::EEnum style);

#ifndef _RELEASE
	void UnlockAll();
#endif //_RELEASE

private:

	static CDogTagProgression* s_instance;
	
	void InitConsoleCommands();

	void GetDogtagStatDiffInc( const SCrysis3DogtagStats::SStats& original, const CDogTagProgression::SDogTagUnlock& current, SDogtagReport* dest );
	void ClearDogtagReport();


	SDogTagUnlock			m_dogtagUnlocks[ DTP_MAX_TOTAL_DOGTAGS ];

	SDogTagUnlockSet  m_unlockSets[ CDogtag::SStyle::NUM ];

	//pointer to the report we use for updating dogtags in the online stats
	SDogtagReport* m_pDogtagReport;


	// UI
	bool m_unlockHasUINewDisplay[CDogtag::SStyle::NUM];
	bool m_framesUnlocked[NUM_DOGTAG_FRAMES];

	static const int MAX_COLLECTED_DOGTAGS = 32; /* Max times player can collect dogtags */
	CDogtag::STagInfo m_collectedDogtags[MAX_COLLECTED_DOGTAGS];
	int m_collectedDogtagsSize;

	int8  m_curDogTagSkinStyle;
	int8  m_curDogTagSkinId;
	int8	m_curDogTagSpecial;

	bool	m_hasPendingChanges;
	bool	m_hasPendingUpdate;
	bool	m_hasNewUnlocks;
};


#endif // __DOGTAGPROGRESSION_H__
