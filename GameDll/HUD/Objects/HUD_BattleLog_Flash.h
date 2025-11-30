#ifndef ___HUD_BATTLELOG_FLASH___
#define ___HUD_BATTLELOG_FLASH___

#include "HUD/HUDUtils.h"
#include "IFlashPlayer.h"
#include "Actor.h"

//-----------------------------------

#define HUD_BL_NUMBER_NAME_STRINGS 1	// I think this used to be for shadow text, only 1 text field now..

//-----------------------------------

struct IHUDAsset;

// changing the flash frame causes bugs with the first subsequent battlelog item losing their icon
enum EBL_IconFrames{
	eBLIF_NoIcon = 0,
	eBLIF_Melee = 1,
	eBLIF_Suicide = 2,
	eBLIF_Weapon = 3,	// only frame used in pvp messages now
	eBLIF_Stamp,	// not a valid frame. Used as an ID instead
	eBLIF_FragGrenade,		// not a valid frame. Used as an ID instead
	eBLIF_FlashGrenade,		// not a valid frame. Used as an ID instead
	eBLIF_SmokeGrenade,		// not a valid frame. Used as an ID instead
	eBLIF_C4,							// not a valid frame. Used as an ID instead
	eBLIF_AlienGunship,		// not a valid frame. Used as an ID instead
	eBLIF_HeadShot,				// not a valid frame. Used as an ID instead
	eBLIF_CarDeath,				// not a valid frame. Used as an ID instead
	eBLIF_ExplodingBarrel, // not a valid frame. Used as an ID instead
	eBLIF_MicrowaveBeam,		// not a valid frame. Used as an ID instead
	eBLIF_SuitDisrupter,		// not a valid frame. Used as an ID instead
	eBLIF_CrashSiteLanding,	// not a valid frame. Used as an ID instead
	eBLIF_MeleeInWeaponsFlash, // not a valid frame. Used as an ID instead
	eBLIF_SlidingMelee,			// not a valid frame. Used as an ID instead
	eBLIF_FallDeath,				// not a valid frame. Used as an ID instead
	eBLIF_PhysicsImpact,		// not a valid frame. Used as an ID instead
	eBLIF_StealthKill,			// not a valid frame. Used as an ID instead
	eBLIF_AutoTurret,				// not a valid frame. Used as an ID instead
	eBLIF_FireDamage,				// not a valid frame. Used as an ID instead
	eBLIF_SuicideInWeaponsFlash, // not a valid frame. Used as an ID instead
	eBLIF_ShotgunAttachment,  // not a valid frame. Used as an ID instead
	eBLIF_GaussAttachment,		// not a valid frame. Used as an ID instead
	eBLIF_GrenadeAttachment,	// not a valid frame. Used as an ID instead
	eBLIF_Relay,							// not a valid frame. Used as an ID instead
	eBLIF_Tick,								// not a valid frame. Used as an ID instead
	eBLIF_PingerPing,					// not a valid frame. Used as an ID instead
	eBLIF_Swarmer,						// not a valid frame. Used as an ID instead
	eBLIF_JAW,								// not a valid frame. Used as an ID instead

	// TODO : Headshot, currently using melee
};

//-----------------------------------
class CFlash_TwoPlayerMessage
{
public:
	CFlash_TwoPlayerMessage();

	void Init( IHUDAsset* pAsset, const int idx, IFlashVariableObject* voParent ); // <<-- should be pointer to "BattleLog.MessageX.PlayerVsPlayer"
	void PreDelete( void );
	IFlashVariableObject** SetPlayer( IFlashVariableObject** text, const CHUDUtils::EFriendState isFriendly, const char* playerName );
	IFlashVariableObject** SetPlayerA( const CHUDUtils::EFriendState isFriendly, const char* playerName );
	IFlashVariableObject** SetPlayerB( const CHUDUtils::EFriendState isFriendly, const char* playerName );
	void SetIcon( const EBL_IconFrames iconToUse, const IEntityClass* pMurderWeapon );
	void SetData( const EntityId entityIdA, const CHUDUtils::EFriendState isAFriendly, const char* playerAName, const EntityId entityIdB, const CHUDUtils::EFriendState isBFriendly, const char* playerBName, const EBL_IconFrames iconToUse, const IEntityClass* pMurderWeapon );

	ILINE void SetVisible( const bool show )
	{
		m_voRoot->SetVisible( show );
	}

private :
	IHUDAsset *m_pAsset;
	IFlashVariableObject* m_voPlayerA_TextCont;
	IFlashVariableObject* m_voPlayerA_Text[HUD_BL_NUMBER_NAME_STRINGS];
	IFlashVariableObject* m_voPlayerB_TextCont;
	IFlashVariableObject* m_voPlayerB_Text[HUD_BL_NUMBER_NAME_STRINGS];
	IFlashVariableObject* m_voIcons;
	IFlashVariableObject* m_voWeapons;
	IFlashVariableObject* m_voRoot;

};

//-----------------------------------
class CFlash_OnePlayerMessage
{
public:
	CFlash_OnePlayerMessage();

	void Init( IHUDAsset* pAsset, const int idx, IFlashVariableObject* voParent ); // <<-- should be BattleLog.MessageX.PlayerOnly
	void PreDelete( void );
	IFlashVariableObject** SetPlayer( IFlashVariableObject** text, const CHUDUtils::EFriendState isFriendly, const char* playerName );
	IFlashVariableObject** SetPlayerA( const CHUDUtils::EFriendState isFriendly, const char* playerName, const char* message );
	void SetIcon( const EBL_IconFrames iconToUse, const IEntityClass* murderWeapon );
	void SetData( const EntityId entityIdA, const CHUDUtils::EFriendState isAFriendly, const char* playerAName, const char* message, const EBL_IconFrames iconToUse, const IEntityClass* pMurderWeapon );

	ILINE void SetVisible( const bool show )
	{
		m_voRoot->SetVisible(show);
	}

private :
	IHUDAsset *m_pAsset;
	IFlashVariableObject* m_voPlayerA_TextCont;
	IFlashVariableObject* m_voPlayerA_Text[HUD_BL_NUMBER_NAME_STRINGS];
	IFlashVariableObject* m_voEventTextCont;
	IFlashVariableObject* m_voEventText_Text[HUD_BL_NUMBER_NAME_STRINGS];
	IFlashVariableObject* m_voIcons;
	IFlashVariableObject* m_voWeapons;
	IFlashVariableObject* m_voRoot;
};

//-----------------------------------
class CHUD_BattleLogMessage
{
public :
	CHUD_BattleLogMessage();

	void Init( IHUDAsset* pAsset, const int idx, const char* rootPath ); // <<-- should be "BattleLog.MessageX"
	void PreDelete( void );
	void SetOnePlayerSuicide( const int8 queueIdx, const EntityId entityIdA, const CHUDUtils::EFriendState isAFriendly, const char* playerAName );
	void SetOnePlayerMessage( const int8 queueIdx, const EntityId entityIdA, const CHUDUtils::EFriendState isAFriendly, const char* playerAName, const char* message, const EBL_IconFrames iconToUse, const IEntityClass* pMurderWeapon );
	void SetTwoPlayerMessage( const int8 queueIdx, const EntityId entityIdA, const CHUDUtils::EFriendState isAFriendly, const char* playerAName, const EntityId entityIdB, const CHUDUtils::EFriendState isBFriendly, const char* playerBName, const EBL_IconFrames iconToUse, const IEntityClass* pMurderWeapon );

	ILINE void SetQueueIdx( const int8 idx ) { m_queueIdx = idx; }
	ILINE const int8 GetQueueIdx( void ) const { return m_queueIdx; }
	void SetVisible( const bool show );

private:
	CFlash_OnePlayerMessage m_onePlayerMsg;
	CFlash_TwoPlayerMessage m_twoPlayerMsg;
	//IFlashVariableObject* m_voGeneralMessageRoot; TODO 

	IFlashVariableObject* m_voRoot;
	IFlashVariableObject* m_voOnePlayer;
	IFlashVariableObject* m_voTwoPlayer;
	bool m_beingUsed;
	int8 m_queueIdx;
};


#endif //___HUD_BATTLELOG_FLASH___

