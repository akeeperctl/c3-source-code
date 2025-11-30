#ifndef _MENUDATA_MP_PROGRESSION_UNLOCKS_H_
#define _MENUDATA_MP_PROGRESSION_UNLOCKS_H_

#include "FrontEnd/MenuData.h"
#include "PlayerProgressionTypes.h"
#include "FrontEnd/Menu3dModels/MenuRender3DModelMgr.h"
#include "SkillAssessments.h"
#include "Network/FriendManager/GameFriendData.h"


#define NUM_RANK_ENTRIES 4
#define REWARDS_PER_RANK 3
#define TOTAL_REWARDS_SLOTS (NUM_RANK_ENTRIES*REWARDS_PER_RANK)


//////////////////////////////////////////////////////////////////////////

// MP C3 Progression Unlocks element
class CMenuMPProgresionUnlocks: public CMenuObject
{
private:
	struct SFriendData
	{
		SFriendData(const TLobbyUserNameString & name, uint32 xp, uint8 rank, uint8 reincarnations, bool isLocal)
			: m_name(name)
			, m_xp(xp)
			, m_rank(rank)
			, m_reincarnations(reincarnations)
			, m_isLocal(isLocal)
		{}

		static bool CompareFunc(const SFriendData & rv, const SFriendData & lv)
		{
			return rv.m_xp < lv.m_xp;
		}

		TLobbyUserNameString	m_name;
		uint32								m_xp;
		uint8									m_rank;
		uint8									m_reincarnations;
		bool									m_isLocal;
	};

	typedef std::vector<SFriendData> TFriendDataVector;
	typedef std::vector<const CSkillAssessments::SSet *> TAsessmentsSetVector;

public:
	CMenuMPProgresionUnlocks();
	virtual ~CMenuMPProgresionUnlocks();

	// CMenuObject
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();
	virtual bool HandleCommand(const char* szCommand, const char* szArgs, void* pUserData);
	// ~CMenuObject

private:

	void SendRewardInfo( const int firstRankToShow );
	bool SetDogTagReward( const SUnlock &unlock, IFlashVariableObject * pNewUnlockObject );
	bool SetDogTagFrameReward( const SUnlock &unlock, IFlashVariableObject * pNewUnlockObject );
	bool SetWeaponReward( const SUnlock & unlock, IFlashVariableObject * pNewUnlockObject );
	void SetRewardCommon( const SUnlock & unlock, IFlashVariableObject * pNewUnlockObject );
	bool SetPerkReward( const SUnlock & unlock, IFlashVariableObject * pNewUnlockObject );
	bool SetAssessmentReward( const SUnlock & unlock, IFlashVariableObject * pNewUnlockObject, const CSkillAssessments::SSet * pSetToSend );
	bool SetClassCustiomizationReward( const SUnlock &unlock, IFlashVariableObject * pNewUnlockObject );
	bool SetSuitRebootReward(IFlashVariableObject * pNewUnlockObject );

	IFlashVariableObject * CreateRewardsArrayRank( int idx, TUnlockElementsVector &unlocks, bool bMaxRank );

	void UpdateItemList3DModel( int slotId, const char * weaponName );
	
	bool ShoudSendAssessmentSet(const char * setToAddName, TAsessmentsSetVector & assessmentSetsSent, const CSkillAssessments::SSet * &pSetToSend );
	void SendFriendsList();
	void SendRanksXPInfo();

	void Init3DModels();
	void SetHeaderData();

		

private:
	CPlayerProgression *		m_pPlayerProgression;
	IFlashPlayer *					m_pFlashPlayer;
	IFlashVariableObject *	m_pRoot;
	IFlashVariableObject *	m_pRankInfoArray;

	int											m_currentRank;
	int											m_maxDisplayRank;
	int											m_totalRanks;
	int											m_reincarnations;

	CMenuRender3DModelMgr::TAddedModelIndex m_weaponItem3DModelIds[TOTAL_REWARDS_SLOTS];
	
};

#endif