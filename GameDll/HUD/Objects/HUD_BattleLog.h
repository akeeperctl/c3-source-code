#ifndef ___HUD_BATTLELOG___
#define ___HUD_BATTLELOG___

#include "HUD/Objects/HUDObject.h"

//------------------------------------------------------

#include "HUD/HUDDefines.h"
#include "HUD/Objects/HUD_BattleLog_Flash.h"
#include <CryFixedArray.h>

//------------------------------------------------------

typedef CHUDObject THOBattleLogParent;
struct SBattleLogMessageInfo;
struct IEntity;
class CActor;

//------------------------------------------------------

#define HUD_BL_MAX_QUEUE_SIZE 16
#define HUD_BL_NUMBER_OF_ANIM_FRAMES 100
#define HUD_BL_NUMBER_OF_FLASH_ELEMENTS 4

#define HUD_BL_OPEN_START_FRAME 1
#define HUD_BL_OPEN_END_FRAME 35

#define HUD_BL_CLOSE_START_FRAME 36
#define HUD_BL_CLOSE_END_FRAME 44

//------------------------------------------------------

class CHUD_BattleLog : public THOBattleLogParent
{

private :

	// functionality
	enum EBattlelogMessageTypes{
		eTwoPlayerMessage = 1,    // a message involving 2 player not a 2P game :)
		eSinglePlayerMessage = 2, // a message involving just one player's actions, like suicide.
		eMisc = 3,                // misc piece of text, flag messages etc. <- TODO: used??
	};

	enum EBattlelogState{
		eBLS_AnimIn = 0,
		eBLS_Open = 1,
		eBLS_AnimOut = 2,
		eBLS_Closed = 3
	};

	typedef CryFixedStringT<64> TPlayerNameString;
	typedef uint8 TMessageType;
	typedef uint8 TFriendly;
	struct SBattleLogInfo
	{
		/*union{
			struct TwoPMessage{
				TPlayerNameString p1Name;
				TPlayerNameString p2Name;
				IEntityClass*     murderWeapon;
			} m_2pMessage;
			struct OnePMessage{
				TPlayerNameString p1Name;
				IEntityClass*     murderWeapon; // may be NULL if no weapon
			} m_1pMessage;
			struct GeneralMessage{ // father of Corporal Message, what can I say it's a military family; no they're not too bright.
				TPlayerNameString p1Name;
				IEntityClass*     murderWeapon; // may be NULL if no weapon
			} m_generalMessage;
		};*/

		void SetSinglePlayerMsg( const EntityId entityIdA, const char* playerName, const CHUDUtils::EFriendState friendly, EBL_IconFrames icon, IEntityClass* murderWeapon )
		{
			m_type = eSinglePlayerMessage;
			
			m_p1Name = playerName;
			m_p1Friendly = friendly;
			m_murderWeapon = murderWeapon;
			m_iconToUse = icon;
			m_p1EntityId = entityIdA;
		}

		void SetTwoPlayerMsg( const EntityId entityIdA, const char* playerNameA, const CHUDUtils::EFriendState friendlyA, const EntityId entityIdB, const char* playerNameB, const CHUDUtils::EFriendState friendlyB, EBL_IconFrames icon, IEntityClass* murderWeapon )
		{
			m_type = eTwoPlayerMessage;

			m_p1Name = playerNameA;
			m_p1Friendly = friendlyA;
			m_p2Name = playerNameB;
			m_p2Friendly = friendlyB;
			m_murderWeapon = murderWeapon;
			m_iconToUse = icon;
			m_p1EntityId = entityIdA;
			m_p2EntityId = entityIdB;
		}

		TPlayerNameString m_p1Name;
		TPlayerNameString m_p2Name;
		IEntityClass*     m_murderWeapon;
		EntityId          m_p1EntityId;
		EntityId          m_p2EntityId;
		TFriendly         m_p1Friendly;
		TFriendly         m_p2Friendly;
		int8              m_iconToUse;

		TMessageType m_type;
	};

	struct SMessageDef
	{
		char msg[48];
		char type[16];
	};

	typedef CryFixedArray<SBattleLogInfo*, HUD_BL_MAX_QUEUE_SIZE> TBattleLogQueue;

public:

	CHUD_BattleLog();
	virtual ~CHUD_BattleLog();

	// IUIElement
	//void Initialize( const XmlNodeRef params, IUIElement* parent );
	// ~IUIElement

	// IHUDObject
	virtual void Draw(void);
	virtual void OnHUDEvent(const SHUDEvent& event);
	virtual void Init(void);
	virtual void PreDelete(void);
	virtual void Update(float frameTime){} // not used as we want the battle log to always update.
	virtual void StateActivated(const bool active);
	// ~IHUDObject

#if ENABLE_HUD_EXTRA_DEBUG
	static void CmdTestBattleLog(IConsoleCmdArgs* pCmdArgs);
#endif // ENABLE_HUD_EXTRA_DEBUG

private:

	void     InitProjectiles();
	bool     HandleAttachmentKill(const SBattleLogMessageInfo & info, IEntity *pShooter, IEntity *pTarget, CActor *pLocalActor, SBattleLogInfo* newMessage);
	bool     HandleTwoPlayerMessageProjectiles(const SBattleLogMessageInfo & info, IEntity *pShooter, IEntity *pTarget, CActor *pLocalActor, SBattleLogInfo* newMessage);
	bool     HandleTwoPlayerMessageHitTypes(const SBattleLogMessageInfo & info, IEntity *pShooter, IEntity *pTarget, CActor *pLocalActor, SBattleLogInfo* newMessage);
	void     HandleTwoPlayerMessage(const SBattleLogMessageInfo & info, IEntity *pShooter, IEntity *pTarget, CActor *pLocalActor, SBattleLogInfo* newMessage);
	bool     HandleSinglePlayerMessageHitTypes(const SBattleLogMessageInfo &info, IEntity *pTarget, CActor *pLocalActor, SBattleLogInfo* newMessage);
	void     HandleSinglePlayerMessage(const SBattleLogMessageInfo &info, IEntity *pTarget, CActor *pLocalActor, SBattleLogInfo* newMessage);

	void     NewGenericLogMessage(const char* msg, const EntityId entityId, const CHUDUtils::EFriendState isFriendly, EBL_IconFrames icon=eBLIF_NoIcon);
	void     NewJoinMessage(EntityId eid);
	void     NewLeaveMessage(EntityId eid);
	void     NewPromotedMessage(EntityId eid, uint8 rank, const char* name);
	void     NewGameStateMessage(const EntityId eid, const CHUDUtils::EFriendState isFriendly, const char *pMessage, EBL_IconFrames icon);

	void     NewBattleLogMessage(const SBattleLogMessageInfo & info, SBattleLogInfo *pDbgInfo=NULL);
	void     SetBattleLogInfo(const SBattleLogMessageInfo &info, CActor* pLocalActor, SBattleLogInfo *pOutNewMessage);

	IEntity* GetEntityForMessage(EntityId eid);

	void     UpdateQueue( void );
	void     SetData( void );
	
	void     SetState( EBattlelogState state );

	void     AlwaysUpdate(float frameTime);

	void GetMemoryUsage(ICrySizer *pSizer) const
	{		
		pSizer->AddObject(this, sizeof(*this));
	}

private :

	static IEntityClass* s_playerClass;
	static IEntityClass* s_dummyPlayerClass;

	TBattleLogQueue m_battleLogQueue;

	CHUD_BattleLogMessage m_flashElements[HUD_BL_NUMBER_OF_FLASH_ELEMENTS];

	string								m_newMsgBuffer;

	IHUDAsset*            m_pAsset;
	IFlashVariableObject* m_flashRoot;
	IFlashVariableObject* m_battleLogRoot;

	EBattlelogState m_state;

	float m_mainAnimFrameIncrement;
	float m_frameIncrement;
	int8  m_messagesInQueue;
	uint8 m_mainAnimCurFrame;
	uint8 m_curFrame;
	int8  m_queueFirstFreeIdx;
	int8  m_nextMessageToDisplay;
	int8  m_numberBeingDisplayed;

	uint16 m_projectileId_alienGunshipPulseCannon;
	uint16 m_projectileId_alienGunshipClusterMissiles;
	uint16 m_projectileId_FragGrenade;
	uint16 m_projectileId_SmokeGrenade;
	uint16 m_projectileId_FlashGrenade;
	uint16 m_projectileId_MicrowaveBeamPerk;
	uint16 m_projectileId_C4;
	uint16 m_projectileId_GaussBullet;		// has potential attachment and actual weapon use
	uint16 m_projectileId_ShotGunShell;		// has potential attachment and actual weapon use
	uint16 m_projectileId_GrenadeLauncherGrenade; // only has attachment use
	uint16 m_projectileId_swarmermissile;
	uint16 m_projectileId_JawMissile;

	uint16 m_weaponId_Jackal;						// for checking against attachments use
	uint16 m_weaponId_Marshall;					// for checking against attachments use
	uint16 m_weaponId_Gauss;						// for checking against attachments use

	IEntityClass* m_weaponAttachmentClass_LightShotGun;  
	IEntityClass* m_weaponAttachmentClass_Gauss;  


	bool m_active;
};

#endif // ___HUD_BATTLELOG___
