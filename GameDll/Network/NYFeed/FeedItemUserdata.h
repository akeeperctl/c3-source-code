#ifndef __FEED_ITEM_USER_DATA_H__
#define __FEED_ITEM_USER_DATA_H__

/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios
-------------------------------------------------------------------------
History:
- 09:12:2011		Created by Jonathan Bunner
Desc: 
  Allow creators / consumers of generic feed item user data to easily obey same indexing rules 
*************************************************************************/

#include "ICrysis3Lobby.h"

enum EUDIndices_Broadcast
{
	eUDIndex_Broadcast_Icon = 0,
};


enum EUDIndices_General
{
	eUDIndex_MapLocation = 0,
	eUDIndex_Dogtag,
	eUDIndex_Icon,
	eUDIndex_General_Max,
};


enum EUDIndices_Promotion
{
	eUDIndex_Promotion_Rank = eUDIndex_General_Max,
	eUDIndex_Promotion_Reincarnation,
	eUDIndex_Promotion_Max,
};

enum EUDIndices_Unlock
{
	eUDIndex_Unlock_Type = eUDIndex_General_Max,
	eUDIndex_Unlock_PerkTier,
	eUDIndex_Unlock_Max,
};

enum EUDIndices_Accomplishment //(e.g. challenge complete)
{
	eUDIndex_Accomplishment_Subtype = eUDIndex_General_Max,
	eUDIndex_Accomplishment_Max,
};

enum EUDIndicies_Accom_Challenge
{
	eUDIndex_Challenge_ID = eUDIndex_Accomplishment_Max,
	eUDIndex_Challenge_Val,
	eUDIndex_Challenge_XP,
	eUDIndex_Challenge_Max,
};

enum EUDIndicies_Accom_SkillAssessment
{
	eUDIndex_SkillAssessment_ID = eUDIndex_Accomplishment_Max,
	eUDIndex_SkillAssessment_Level,
	eUDIndex_SkillAssessment_Max,
};

enum EAccomplishmentSubtype
{
	eAS_Challenge,
	eAS_WorthyStat,
	eAS_SkillAssessment,
};


namespace FeedUserData
{
	static void WriteDogtagSkinToIndex(SRequestedFeedItem& feedItem, const int index)
	{
		CRY_ASSERT_MESSAGE(index < IC3_MAX_USERDATAS, "FeedHelper::WriteRankToSlot - error invalid index");
		if(CDogTagProgression* pDogTagProgression = CDogTagProgression::GetInstance())
		{
			const int dogTagSkinId = pDogTagProgression->GetCurrentDogTagSkinId();
			feedItem.pUserDatas[index] = dogTagSkinId;
		}	
	}

	static void WriteDogtagStyleToIndex(SRequestedFeedItem& feedItem, const int index)
	{
		CRY_ASSERT_MESSAGE(index < IC3_MAX_USERDATAS, "FeedHelper::WriteRankToSlot - error invalid index");
		if(CDogTagProgression* pDogTagProgression = CDogTagProgression::GetInstance())
		{
			const int dogTagStyle = pDogTagProgression->GetCurrentDogTagSkinStyle();
			feedItem.pUserDatas[index] = dogTagStyle;
		}	
	}

	static void WriteDogtagSpecialToIndex(SRequestedFeedItem& feedItem, const int index)
	{
		CRY_ASSERT_MESSAGE(index < IC3_MAX_USERDATAS, "FeedHelper::WriteRankToSlot - error invalid index");
		if(CDogTagProgression* pDogTagProgression = CDogTagProgression::GetInstance())
		{
			const int dogTagSpecial = pDogTagProgression->GetCurrentDogTagSpecial();
			feedItem.pUserDatas[index] = dogTagSpecial;
		}	
	}

	static void WriteReincarnationsToIndex(SRequestedFeedItem& feedItem, const int index)
	{
		CRY_ASSERT_MESSAGE(index < IC3_MAX_USERDATAS, "FeedHelper::WriteRankToSlot - error invalid index");
		if(CPlayerProgression* pProg = CPlayerProgression::GetInstance())
		{
			feedItem.pUserDatas[index] = pProg->GetData(EPP_Reincarnate);
		}	
	}

	static void WriteFeedItemDogtagData( SRequestedFeedItem& feedItem )
	{
		if( CDogTagProgression* pDogTagProgression = CDogTagProgression::GetInstance() )
		{
			feedItem.pUserDatas[ eUDIndex_Dogtag ] = pDogTagProgression->GetClientDogtagInfoAsUInt32();
		}
	}

	static bool ReadFeedItemDogtagData( const SReceivedFeedItem& feedItem, CDogtag::STagInfo& outInfo )
	{
		if( uint32 dogtag = feedItem.mUserData[ eUDIndex_Dogtag ] )
		{
			outInfo = CDogTagProgression::GetDogtagInfoFromUInt32( dogtag );
			return true;
		}
		return false;
	}

	static void WriteFeedItemMapLocation(SRequestedFeedItem& feedItem, int mapLocation)
	{
		feedItem.pUserDatas[eUDIndex_MapLocation] = mapLocation;
	}

	// returns true if extracted correctly (and sets outMapLocation). false if errors.
	static bool ReadFeedItemMapLocation(const SReceivedFeedItem& feedItem, int& outMapLocation)
	{
		outMapLocation = feedItem.mUserData[eUDIndex_MapLocation];
		return true;
	}
}

#define FEED_ICONS_CHALLENGE_ID 10
#define FEED_ICONS_SKILL_ASSESSMENT_ID 20
#define FEED_ICONS_PROGRESSION_ID 0x0F00

#endif // __FEED_ITEM_USER_DATA_H__