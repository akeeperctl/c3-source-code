#ifndef ___HUD_CHATLOG_FLASH___
#define ___HUD_CHATLOG_FLASH___

#include "HUD/HUDUtils.h"
#include "IFlashPlayer.h"
#include "Actor.h"

//-----------------------------------

struct IHUDAsset;

//-----------------------------------

class CHUD_ChatLogMessage
{
public :
	CHUD_ChatLogMessage();

	void									Init( IHUDAsset* pAsset, const int idx, const char* rootPath );
	void									PreDelete( void );

	void									SetChatMessage( const int8 queueIdx, const EntityId entityIdA, const CHUDUtils::EFriendState isAFriendly, const char* senderPrefix, const char* sender, const char* message );

	ILINE void						SetQueueIdx( const int8 idx ) { m_queueIdx = idx; }
	ILINE const int8			GetQueueIdx( void ) const { return m_queueIdx; }
	void									SetVisible( const bool show );

private:
	void									SetData( const EntityId entityIdA, const CHUDUtils::EFriendState isAFriendly, const char* senderPrefix, const char* sender, const char* message );

private:
	IFlashVariableObject* m_voSenderTextCont;
	IFlashVariableObject* m_voSenderText;
	IFlashVariableObject* m_voMessageTextCont;
	IFlashVariableObject* m_voMessageText;

	IFlashVariableObject* m_voRoot;

	bool m_beingUsed;
	int8 m_queueIdx;
};


#endif //___HUD_CHATLOG_FLASH___
