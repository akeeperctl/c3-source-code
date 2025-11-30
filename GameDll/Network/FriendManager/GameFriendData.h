#ifndef __CGAMEFRIENDDATA_H__
#define __CGAMEFRIENDDATA_H__

//---------------------------------------------------------------------------

#include "Network/GameNetworkDefines.h"
#include "Network/FriendManager/GameFriendDefines.h"

//---------------------------------------------------------------------------

typedef CryFixedStringT<CRYLOBBY_USER_NAME_LENGTH>  TLobbyUserNameString;
typedef int32 TGameFriendId;

const TGameFriendId INVALID_FRIEND_ID = -1;

typedef CryFixedStringT<LOBBY_MESSAGE_SIZE> TGameFriendMessageString;
typedef CryFixedStringT<32> TSquadNameString;

typedef int32 TPotentialGameFriendId;

enum EGameFriendDataFlags
{
	eGFDF_none												= 0,

	eGFDF_isInLocalSquad												= BIT(0),		// is the friend currently in the local players squad
	eGFDF_localSquadLeader											= BIT(1),		// is the leader of the local player's squad
	eGFDF_isInSquad															= BIT(2),		// is the friend currently in a squad
	eGFDF_squadLeader														= BIT(3),		// is the friend currently the squad leader of a squad
	eGFDF_isFriend															= BIT(4),		// is actually a friend
	eGFDF_isPartyMember													= BIT(5),		// xbox party member
	eGFDF_isCachedFriend												= BIT(6),		// has received an update, but don't know whether they are your friend or not yet
	eGFDF_isLocal																= BIT(7),		// Is the local user
	eGFDF_isInvitingToMatch											= BIT(8),		// the remote player has sent the local player an invite to a game
	eGFDF_isInvitingToMatchConsumed							= BIT(9),		// the remote player has sent the local player an invite to a game and the local player has been informed about this new invite
	eGFDF_hasBeenInvitedToMatch									= BIT(10),	// the remote user has been sent an invite
	eGFDF_friendRequestPending									= BIT(11),	// you have sent them a friends request.
	eGFDF_wantsToBeYourFriend										= BIT(12),	// someone has sent you a friends request.
	eGFDF_wantsToBeYourFriendConsumed						= BIT(13),	// someone has sent you a friend request and you've had a popup to tell you about it
	eGFDF_friendDeletePending										= BIT(14),	// you are removing them from the friends list.
	eGFDF_isInPublicGameSession									= BIT(15),	// is in a game session, so is suitable to be join-gamed.
	eGFDF_isInPrivateGameSession								= BIT(16),	// is in a game session but can't be joined without an invite
	eGFDF_isInvitingToSquad											= BIT(17),	// the remote player has sent the local player an invite to join his squad
	eGFDF_isInvitingToSquadConsumed							= BIT(18),	// the remote player has sent the local player an invite to join his squad and the local player has been informed about this new invite
	eGFDF_hasBeenInvitedToSquad									= BIT(19),  // the remote player has been sent an invite to the local player's squad
	eGFDF_hasBeenInvitedToSquadConsumed					= BIT(20),	// the remote player has been sent an invite to the local player's squad and the local player has been informed about this new invite
	eGFDF_isInPublicSquad												= BIT(21),	// squad is set to public
	eGFDF_isInPrivateSquad											= BIT(22),	// squad is set to private (invite only)
	eGFDF_isInFriendsSquad											= BIT(23),	// squad is set to friends only
};

//---------------------------------------------------------------------------

// Data for friends in the GameFriendsMgr.
struct SGameFriendData
{
	SGameFriendData()
		: m_name("")
		, m_havename(false)
#		if GFM_ENABLE_EXTRA_DEBUG
		, m_isDebug(false)
#		endif //GFM_ENABLE_EXTRA_DEBUG
		, m_richPres()
		, m_squadName()
		, m_userId(0)
		, m_internalId(__s_friend_internal_ids++)
		, m_onlineState(eLFS_Offline)
		, m_dogtag(0)
		, m_xp(0)
		, m_rank(0)
		, m_reincarnations(0)
		, m_squadState(0)
		, m_numSquadMembers(0)
		, m_flags(eGFDF_none)
	{ /*-*/	}

private :

	static TGameFriendId __s_friend_internal_ids;

public :
	typedef uint32 EGameFriendDataFlags;

	bool IsOnlyFriend() const { return (AreAnyFlagsSet(eGFDF_isFriend) && !AreAnyFlagsSet(eGFDF_isInLocalSquad|eGFDF_isCachedFriend|eGFDF_isPartyMember|eGFDF_isLocal)); }
	bool IsOnlySquaddie() const { return (AreAnyFlagsSet(eGFDF_isInLocalSquad) && !AreAnyFlagsSet(eGFDF_isFriend|eGFDF_isCachedFriend|eGFDF_isPartyMember|eGFDF_isLocal)); }

	bool IsOnlyParty() const { return (AreAnyFlagsSet(eGFDF_isPartyMember) && !AreAnyFlagsSet(eGFDF_isInLocalSquad|eGFDF_isFriend|eGFDF_isCachedFriend|eGFDF_isLocal)); }
	bool IsOnlyCachedFriend() const { return (AreAnyFlagsSet(eGFDF_isCachedFriend) && !AreAnyFlagsSet(eGFDF_isInLocalSquad|eGFDF_isFriend|eGFDF_isPartyMember|eGFDF_isLocal)); }

	bool IsFriend() const { return AreAnyFlagsSet(eGFDF_isFriend); }
	bool IsSquaddie() const { return AreAnyFlagsSet(eGFDF_isInLocalSquad); }
	bool IsPartyMember() const { return AreAnyFlagsSet(eGFDF_isPartyMember); }
	bool IsCachedFriend() const { return AreAnyFlagsSet(eGFDF_isCachedFriend); }

	bool IsInvitingToMatch() const { return AreAnyFlagsSet(eGFDF_isInvitingToMatch) && !IsSquaddie(); }

	bool IsOnline() const { return (m_onlineState == eLFS_Online || m_onlineState == eLFS_OnlineSameTitle); }

	static bool CompareFriendsAlphaCaseInsensitive(const SGameFriendData &a, const SGameFriendData &b)
	{
		TLobbyUserNameString s1 = a.m_name;
		TLobbyUserNameString s2 = b.m_name;

		const int len = min(s1.length(), s2.length());

		s1.MakeLower();
		s2.MakeLower();

		const char* const ps1 = s1.c_str();
		const char* const ps2 = s2.c_str();

		for(int i=0; i<len; i++)
		{
			char chr1 = ps1[i];
			char chr2 = ps2[i];
			if(chr1!=chr2)
			{
				return (chr1<chr2);
			}				
		}
		return true;
	}

	ILINE void AddFlags( EGameFriendDataFlags inFlags )
	{
		m_flags |= inFlags;
	}

	ILINE void RemoveFlags( EGameFriendDataFlags inFlags )
	{
		m_flags &= ~inFlags;
	}

	ILINE bool AreFlagsSet( EGameFriendDataFlags checkFlags ) const
	{
		return ((m_flags & checkFlags) == checkFlags);
	}

	ILINE bool AreAnyFlagsSet( EGameFriendDataFlags checkFlags ) const
	{
		return ((m_flags & checkFlags) != 0);
	}

public :
	TLobbyUserNameString m_name;
	bool                 m_havename;
#if GFM_ENABLE_EXTRA_DEBUG
	bool                 m_isDebug;
#endif //GFM_ENABLE_EXTRA_DEBUG

	TGameFriendMessageString m_richPres;    
	TSquadNameString m_squadName;

	CryUserID      m_userId;
	TGameFriendId  m_internalId;
	ELobbyFriendStatus m_onlineState;           // online state.

	// Filled from friend leaderboard or squad
	uint64				 m_dogtag;
	uint32         m_xp;
	uint8          m_rank;
	uint8          m_reincarnations;
	uint8					 m_squadState;
	uint8					 m_numSquadMembers;

	EGameFriendDataFlags m_flags;
};


#if IMPLEMENT_PC_BLADES // -------- PC ONLY -----------------------------
struct SPotentialFriendData
{
	SPotentialFriendData()
		: m_name("")
		, m_cryUserId(CryUserInvalidID)
		, m_internalId(__s_internal_id_count++)
	{ /*-*/	}

	static TPotentialGameFriendId __s_internal_id_count;

	string     m_name;
	CryUserID  m_cryUserId;
	TPotentialGameFriendId     m_internalId;
};
#endif // ~IMPLEMENT_PC_BLADES ------------------------------------------


//---------------------------------------------------------------------------

#endif //__CGAMEFRIENDDATA_H__
