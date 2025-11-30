#ifndef ___HUD_CHATLOG___
#define ___HUD_CHATLOG___

#include "HUD/Objects/HUDObject.h"

//------------------------------------------------------

#include "HUD/HUDDefines.h"
#include "HUD/Objects/HUD_ChatLog_Flash.h"
#include "Network/Lobby/SessionNames.h"
#include <CryFixedArray.h>

//------------------------------------------------------

typedef CHUDObject  THOChatLogParent;

struct SChatLogMessageInfo;
struct IEntity;
class CActor;

//------------------------------------------------------

#define HUD_CL_MAX_QUEUE_SIZE						64
#define HUD_CL_NUMBER_OF_ANIM_FRAMES		100
#define HUD_CL_NUMBER_OF_FLASH_ELEMENTS 4

#define HUD_CL_OPEN_START_FRAME					1
#define HUD_CL_OPEN_END_FRAME						35

#define HUD_CL_CLOSE_START_FRAME				36
#define HUD_CL_CLOSE_END_FRAME					44

#define HUD_CL_PREFIX_MAX_LEN				(14)		// Max length of the prefix e.g. "(TEAM): "
#define HUD_CL_SENDER_MAX_LEN						(DISPLAY_NAME_LENGTH + 2)  // +2 for the "> "
#define HUD_CL_MSG_1ST_LINE_MAX_LEN			(5)  // this is the max len of msg allowed on first line of chat if a full length sender name is also displayed
#define HUD_CL_MSG_FULL_LINE_MAX_LEN		(HUD_CL_PREFIX_MAX_LEN + HUD_CL_SENDER_MAX_LEN + HUD_CL_MSG_1ST_LINE_MAX_LEN)
#define HUD_CL_MSG_FULL_LINE_LEN_ADJUST	(3)  // lines other than the first line of chat get reduced by this amount, to take into account the different font styles used for the sender name, in an attempt to line up with the first line more accurately


//------------------------------------------------------

class CHUD_ChatLog : public THOChatLogParent
{

private :

	enum EChatLogState{
		eCLS_AnimIn = 0,
		eCLS_Open = 1,
		eCLS_AnimOut = 2,
		eCLS_Closed = 3
	};

	typedef CryFixedStringT<HUD_CL_PREFIX_MAX_LEN>  TSenderPrefixString;
	typedef CryFixedStringT<HUD_CL_SENDER_MAX_LEN>  TSenderNameString;
	typedef CryFixedStringT<HUD_CL_MSG_FULL_LINE_MAX_LEN>  TMessageTextString;
	
	struct SChatLogInfo
	{
		void SetMsgInfo(const EntityId senderEid, const char* pSenderPrefix, const char* pSenderName, const CHUDUtils::EFriendState friendly, const char* pMessage)
		{
			m_senderEid = senderEid;
			m_senderPrefix = pSenderPrefix;
			m_senderName = pSenderName;
			m_friendState = friendly;
			m_messageText = pMessage;
		}

		TSenderPrefixString		m_senderPrefix;
		TSenderNameString		m_senderName;
		TMessageTextString	m_messageText;
		EntityId						m_senderEid;
		uint8								m_friendState;
	};

	typedef CryFixedArray<SChatLogInfo*, HUD_CL_MAX_QUEUE_SIZE> TChatLogQueue;

public:

	CHUD_ChatLog();
	virtual ~CHUD_ChatLog();

	// IHUDObject
	virtual void Draw(void);
	virtual void OnHUDEvent(const SHUDEvent& event);
	virtual void Init(void);
	virtual void PreDelete(void);
	virtual void Update(float frameTime);
	virtual void StateActivated(const bool active);
	// ~IHUDObject

#if ENABLE_HUD_EXTRA_DEBUG
	static void CmdTestChatLog(IConsoleCmdArgs* pCmdArgs);
#endif

private:

	void     NewFormattedChatMessage(const char* pSenderPrefix, const char* pSenderName, const EntityId entityId, const CHUDUtils::EFriendState isFriendly, const char* pMsgText);
	void     NewChatMessage(EntityId eid, int teamId, const char* message);

	int      GetLocalPlayerTeam();
	char     GetInkColourForEntity(EntityId entityID, int localPlayerTeam);
	IEntity* GetEntityForMessage(EntityId eid);

	void     UpdateQueue( void );
	void     SetData( void );
	
	void     SetState( EChatLogState state );

	void GetMemoryUsage(ICrySizer *pSizer) const
	{		
		pSizer->AddObject(this, sizeof(*this));
	}

private :

	static IEntityClass*	s_playerClass;
	static IEntityClass*	s_dummyPlayerClass;

	TChatLogQueue					m_chatLogQueue;

	CHUD_ChatLogMessage		m_flashElements[HUD_CL_NUMBER_OF_FLASH_ELEMENTS];

	TSenderPrefixString		m_newSenderPrefixBuffer;
	TSenderNameString	    m_newSenderBuffer;

	IHUDAsset*            m_pAsset;
	IFlashVariableObject* m_flashRoot;
	IFlashVariableObject* m_chatLogRoot;

	EChatLogState					m_state;

	float m_mainAnimFrameIncrement;
	float m_frameIncrement;
	int8  m_messagesInQueue;
	uint8 m_mainAnimCurFrame;
	uint8 m_curFrame;
	int8  m_queueFirstFreeIdx;
	int8  m_nextMessageToDisplay;
	int8  m_numberBeingDisplayed;

	bool	m_active;
};

#endif // ___HUD_CHATLOG___
