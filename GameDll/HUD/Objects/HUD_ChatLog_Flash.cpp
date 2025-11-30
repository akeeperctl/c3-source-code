/************************************************************************************/
/* HUD ChatLog Flash (based /heavily/ on BattleLog Flash) by Tom Houghton 2010   		*/
/************************************************************************************/

#include "StdAfx.h"

#include "HUD_ChatLog_Flash.h"

#include "HUD/HUD.h"
#include "HUD/HUDDefines.h"
#include "HUD/HUDUtils.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDCVars.h"
#include "Utility/CryDebugLog.h"

void CHUD_ChatLogMessage::SetData( const EntityId entityIdA, const CHUDUtils::EFriendState isAFriendly, const char* senderPrefix, const char* sender, const char* message )
{
	CRY_TODO(13,10,2010, "Might want to do specific handling for (isFriendly==eFS_Friendly)?");

	CHUDUtils::EFriendState friendlyState = isAFriendly;

	CryFixedStringT<128> formattedSender;
	CryFixedStringT<512> formattedMessage;

	//Use html text to allow different colours for the sender.
	if( isAFriendly == CHUDUtils::eFS_Server )
	{
		const char* pServerColour = CHUDUtils::GetFriendlyStateColour(isAFriendly);
		formattedSender.Format("<FONT color=\"#FFFFFF\">%s</FONT><FONT color=\"#%s\">%s</FONT>", senderPrefix, pServerColour, sender);
		formattedMessage.Format("<FONT color=\"#%s\">%s</FONT>", pServerColour, message );
	}
	else
	{
		formattedSender.Format("<FONT color=\"#FFFFFF\">%s</FONT><FONT color=\"#%s\">%s</FONT>", senderPrefix, CHUDUtils::GetFriendlyStateColour(isAFriendly), (sender ? sender : ""));
		formattedMessage.Format("%s", (message ? message : ""));
	}

	m_voSenderText->SetVisible( true );
	m_voSenderText->SetTextHTML( formattedSender.c_str() );

	m_voMessageText->SetVisible( true );
	m_voMessageText->SetTextHTML( formattedMessage.c_str());

#if ENABLE_HUD_EXTRA_DEBUG
	if( g_pGame->GetHUD()->GetCVars()->hud_chatlog_debug )
	{
		CryLog( "HUDBL : SetData : %d : %s : %s", entityIdA, sender, message );
	}
#endif

	CHUDUtils::SetLeftAligned( &m_voSenderText, m_voSenderTextCont, NULL, &m_voMessageText, m_voMessageTextCont );
}

CHUD_ChatLogMessage::CHUD_ChatLogMessage()
: m_voRoot(NULL)
, m_beingUsed(false)
, m_queueIdx(-1)
, m_voSenderTextCont(NULL)
, m_voSenderText(NULL)
, m_voMessageTextCont(NULL)
, m_voMessageText(NULL)
{
	// ...
}

void CHUD_ChatLogMessage::Init( IHUDAsset* pAsset, const int idx, const char* rootPath )
{
	HUD_FLASHVAROBJ_REG( pAsset, rootPath, m_voRoot );
	const string playerName = string().Format( "Chatlog.ChatLog.Message%d.Chat.PlayerName", idx );
	const string playerNameText = string().Format( "Chatlog.ChatLog.Message%d.Chat.PlayerName.Text", idx );
	const string chatEvent = string().Format( "Chatlog.ChatLog.Message%d.Chat.Event", idx );
	const string chatEventText = string().Format( "Chatlog.ChatLog.Message%d.Chat.Event", idx );
	HUD_FLASHVAROBJ_REG( pAsset, playerName.c_str(), m_voSenderTextCont );
	HUD_FLASHVAROBJ_REG( pAsset, playerNameText.c_str(), m_voSenderText );		
	HUD_FLASHVAROBJ_REG( pAsset, chatEvent.c_str(), m_voMessageTextCont );
	HUD_FLASHVAROBJ_REG( pAsset, chatEventText.c_str(), m_voMessageText );
}

void CHUD_ChatLogMessage::PreDelete( void )
{
	HUD_FLASHOBJ_SAFERELEASE( m_voSenderTextCont );
	HUD_FLASHOBJ_SAFERELEASE( m_voSenderText );

	HUD_FLASHOBJ_SAFERELEASE( m_voMessageTextCont );
	HUD_FLASHOBJ_SAFERELEASE( m_voMessageText );

	HUD_FLASHOBJ_SAFERELEASE( m_voRoot );
}

void CHUD_ChatLogMessage::SetChatMessage( const int8 queueIdx, const EntityId entityIdA, const CHUDUtils::EFriendState isAFriendly, const char* senderPrefix, const char* sender, const char* message )
{
	m_queueIdx = queueIdx;

	SetVisible(true);
	SetData( entityIdA, isAFriendly, senderPrefix, sender, message );
}

void CHUD_ChatLogMessage::SetVisible( const bool show )
{
	m_voRoot->SetVisible( show );
}
