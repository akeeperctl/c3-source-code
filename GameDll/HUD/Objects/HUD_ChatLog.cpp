/************************************************************************/
/* UI ChatLog (based /heavily/ on BattleLog) by Tom Houghton 2010   		*/
/************************************************************************/

#include "StdAfx.h"
#include "HUD_ChatLog.h"

#include "HUD/HUDCVars.h"
#include "HUD/HUDDefines.h"
#include "HUD/ScreenLayoutManager.h"
#include "HUD/HUDUtils.h"
#include "HUD/IHUDAsset.h"

#include "Graphics/2DRenderUtils.h"

#include "GameCVars.h"
#include "IViewSystem.h"
#include "Game.h"
#include "GameRules.h"
#include "GameRulesTypes.h"
#include "Utility/StringUtils.h"
#include "PerkDbgDisplay.h"
#include "PlayerProgression.h"
#include "Network/Lobby/GameLobby.h"
#include "GameRulesTypes.h"

//--------------------------------------------------------------------------------

#if ENABLE_HUD_EXTRA_DEBUG
#include "HUD/HUDCVars.h"
#include "HUD/HUDObjectManager.h"
#include "Utility/CryDebugLog.h"
#include "Utility/CryWatch.h"
#define HUDCHATLOGWATCH(...) { HUD_CRYDEBUGWATCH(hud_chatlog_debug, "CHATLOG", __VA_ARGS__ ); }
#else // ENABLE_HUD_EXTRA_DEBUG
#define HUDCHATLOGWATCH(...) {}
#endif // ENABLE_HUD_EXTRA_DEBUG

//--------------------------------------------------------------------------------

IEntityClass* CHUD_ChatLog::s_playerClass = NULL;
IEntityClass* CHUD_ChatLog::s_dummyPlayerClass = NULL;

//--------------------------------------------------------------------------------

#define CHAT_LOG_DEBUGGING  ENABLE_HUD_EXTRA_DEBUG

//--------------------------------------------------------------------------------
CHUD_ChatLog::CHUD_ChatLog( )
: m_pAsset(NULL)
, m_flashRoot(NULL)
, m_chatLogRoot(NULL)
, m_state(eCLS_Closed)
, m_nextMessageToDisplay(-1)
, m_queueFirstFreeIdx(0)
, m_mainAnimFrameIncrement(0.f)
, m_frameIncrement(0.0f)
, m_messagesInQueue(0)
, m_mainAnimCurFrame(HUD_CL_OPEN_START_FRAME)
, m_curFrame(HUD_CL_OPEN_START_FRAME)
, m_active(false)
{
#if CHAT_LOG_DEBUGGING
	CryLogAlways ("CHATLOG: Being created now!");
#endif

	for(int i=0; i< HUD_CL_MAX_QUEUE_SIZE; ++i )
	{
		m_chatLogQueue.push_back(new SChatLogInfo());
	}

	CHUD_ChatLog::s_playerClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass("Player");
	CHUD_ChatLog::s_dummyPlayerClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass("DummyPlayer");
}

CHUD_ChatLog::~CHUD_ChatLog()
{
#if CHAT_LOG_DEBUGGING
	CryLogAlways ("CHATLOG: Being destroyed now!");
#endif

	for(int i=0; i< HUD_CL_MAX_QUEUE_SIZE; ++i )
	{
		SAFE_DELETE( m_chatLogQueue[i] );
	}
}

void CHUD_ChatLog::Init(void)
{
	m_pAsset = GetAsset("ChatLog");
	HUD_FLASHVAROBJ_REG( m_pAsset, "Chatlog", m_flashRoot );
	HUD_FLASHVAROBJ_REG( m_pAsset, "Chatlog.ChatLog", m_chatLogRoot );

	for(int i=0; i< HUD_CL_NUMBER_OF_FLASH_ELEMENTS; ++i )
	{
		const string rootPath = string().Format( "Chatlog.ChatLog.Message%d", i+1 );
		m_flashElements[i].Init(m_pAsset, i+1, rootPath.c_str());
		m_flashElements[i].SetVisible(false);
	}
}

void CHUD_ChatLog::PreDelete(void)
{
	HUD_FLASHOBJ_SAFERELEASE(m_chatLogRoot);
	HUD_FLASHOBJ_SAFERELEASE(m_flashRoot);

	for(int i=0; i< HUD_CL_NUMBER_OF_FLASH_ELEMENTS; ++i )
	{
		m_flashElements[i].PreDelete();
	}
}

void CHUD_ChatLog::StateActivated(const bool active)
{
	THOChatLogParent::StateActivated(active);

	if (active)
	{
		if (m_state == eCLS_Closed)
		{
			SetVisible(false);
		}
	}

	m_active = active;
}

int CHUD_ChatLog::GetLocalPlayerTeam()
{
	return g_pGame->GetGameRules() ? g_pGame->GetGameRules()->GetTeam(g_pGame->GetIGameFramework()->GetClientActorId()) : 0;
}

char CHUD_ChatLog::GetInkColourForEntity(EntityId entityID, int localPlayerTeam)
{
	char colourCode = '1';

	if (localPlayerTeam != 0)
	{
		int entityTeam = g_pGame->GetGameRules()->GetTeam(entityID);
		if (entityTeam != 0)
		{
			colourCode = (entityTeam != localPlayerTeam) ? '4' : '2';
		}
	}

	return colourCode;
}

IEntity * CHUD_ChatLog::GetEntityForMessage(EntityId eid)
{
	IEntity * pWho = gEnv->pEntitySystem->GetEntity(eid);
	bool validClass = false;
	if( pWho )
	{
		const IEntityClass* clasType = pWho->GetClass();
		if( CHUD_ChatLog::s_playerClass == clasType )
		{
			validClass = true;
		}
		else if( CHUD_ChatLog::s_dummyPlayerClass == clasType )
		{
			validClass = true;
		}
	}

	return validClass ? pWho : NULL;
}

void CHUD_ChatLog::NewChatMessage(EntityId eid, int teamId, const char* message)
{
	if (eid != 0) 
	{
		if(IEntity * pWho = GetEntityForMessage(eid))
		{
			CryFixedStringT<DISPLAY_NAME_LENGTH> senderName("");
			g_pGame->GetGameLobby()->GetPlayerDisplayNameFromEntity( eid, senderName );

			CHUDUtils::EFriendState friendlyState = CHUDUtils::GetFriendlyState(eid);
			m_newSenderPrefixBuffer.Format("%s ", CHUDUtils::LocalizeString((teamId!=0)?"@ui_chattype_team":"@ui_chattype_all"));
			m_newSenderBuffer.Format("%s%s", senderName.c_str(), CHAT_MESSAGE_POSTFIX);
			NewFormattedChatMessage( m_newSenderPrefixBuffer.c_str(), m_newSenderBuffer.c_str(), eid, friendlyState, message );
		}		
	}
	else if(teamId == -1)
	{
		CHUDUtils::EFriendState friendlyState = CHUDUtils::eFS_Server;
		wstring nameW;
		string name;
		ILocalizationManager * pLocMgr = gEnv->pSystem->GetLocalizationManager();
		pLocMgr->LocalizeString(CHUDUtils::LocalizeString("@ui_setup_server"), nameW);
		CryStringUtils::WStrToUTF8(nameW, name);
		m_newSenderPrefixBuffer.Format("%s ", CHUDUtils::LocalizeString("@ui_chattype_all"));
		m_newSenderBuffer.Format("%s%s", name.c_str(), CHAT_MESSAGE_POSTFIX);
		NewFormattedChatMessage( m_newSenderPrefixBuffer.c_str(), m_newSenderBuffer.c_str(), eid, friendlyState, message );
	}
	else if(teamId == -2) // -2 is used for local warning message
	{
		CHUDUtils::EFriendState friendlyState = CHUDUtils::eFS_LocalPlayer;
		wstring nameW;
		string name;
		ILocalizationManager * pLocMgr = gEnv->pSystem->GetLocalizationManager();
		pLocMgr->LocalizeString(CHUDUtils::LocalizeString("@mp_vote_cannotvote_warning"), nameW);
		CryStringUtils::WStrToUTF8(nameW, name);
		m_newSenderPrefixBuffer = "";
		m_newSenderBuffer.Format("%s%s", name.c_str(), CHAT_MESSAGE_POSTFIX);
		NewFormattedChatMessage( m_newSenderPrefixBuffer.c_str(), m_newSenderBuffer.c_str(), eid, friendlyState, message );
	}
	else if (teamId == -3)	// -3 is used for the unbalanced teams message
	{
		CHUDUtils::EFriendState friendlyState = CHUDUtils::eFS_Server;
		m_newSenderPrefixBuffer.clear();
		m_newSenderBuffer.clear();
		NewFormattedChatMessage( m_newSenderPrefixBuffer.c_str(), m_newSenderBuffer.c_str(), eid, friendlyState, message );
	}
}

// All generic messages.
void CHUD_ChatLog::NewFormattedChatMessage(const char* pSenderPrefix, const char* pSenderName, const EntityId entityId, const CHUDUtils::EFriendState isFriendly, const char* pMsgText)
{
	if (g_pGame->GetHostMigrationState() == CGame::eHMS_NotMigrating)
	{
		CActor* pLocalActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
		if( !pLocalActor )
		{
			return;
		}
	}

	//is dedicated....
	if( gEnv->IsDedicated() )
	{
		return;
	}

	CRY_ASSERT(HUD_CL_MSG_FULL_LINE_MAX_LEN >= HUD_CL_MSG_1ST_LINE_MAX_LEN);
	int  maxLen;
	if (pSenderPrefix || pSenderName)
	{
		// if this is the first line of text (ie. a sender name was included) then we need to take into account the space required to display the sender name
		const unsigned int  senderNameLen = (pSenderName ? strlen(pSenderName) : 0) + (pSenderPrefix ? strlen(pSenderPrefix) : 0);
		CRY_ASSERT(senderNameLen <= (HUD_CL_MSG_FULL_LINE_MAX_LEN - 2));  // maxLen shouldn't end up any less than 2
		maxLen = (HUD_CL_MSG_FULL_LINE_MAX_LEN - MIN(senderNameLen, (HUD_CL_MSG_FULL_LINE_MAX_LEN - 2)));
	}
	else
	{
		CRY_ASSERT(HUD_CL_MSG_FULL_LINE_LEN_ADJUST >= 0);  // maxLen should not end up as bigger than HUD_CL_MSG_FULL_LINE_MAX_LEN, and...
		CRY_ASSERT(HUD_CL_MSG_FULL_LINE_LEN_ADJUST <= (HUD_CL_MSG_FULL_LINE_MAX_LEN - 2));  // ...maxLen shouldn't end up any less than 2
		maxLen = (HUD_CL_MSG_FULL_LINE_MAX_LEN - MAX(0, MIN(HUD_CL_MSG_FULL_LINE_LEN_ADJUST, (HUD_CL_MSG_FULL_LINE_MAX_LEN - 2))));
	}

	if ((int)CryStringUtils::UTF8strlen(pMsgText) >= maxLen)
	{
		////////////////////////////////////////////////////////////////////////////
		// TODO: The following 'while' loop is not UTF8 safe - it will break      //
		// lines mid character.  It needs changing  to do something like          //
		/// pos += getUTFCharBytes(pos) (function to be written at some point     //
		////////////////////////////////////////////////////////////////////////////

		// Split the message up into smaller parts
		const char* pos = pMsgText;
		const char* lastWhiteSpace = NULL;
		while ((*pos != '\0') && ((pos - pMsgText) < maxLen))
		{
			if (*pos == ' ')
			{
				lastWhiteSpace = pos;
			}
			++pos;
		}
		CRY_ASSERT(maxLen > 1);
		CRY_ASSERT(maxLen <= HUD_CL_MSG_FULL_LINE_MAX_LEN);
		CryFixedStringT<HUD_CL_MSG_FULL_LINE_MAX_LEN> firstPart;
		if (lastWhiteSpace)
		{
			// Display the first part, split at the last white space found in that part
			firstPart.assign(pMsgText, lastWhiteSpace - pMsgText);
			NewFormattedChatMessage(pSenderPrefix, pSenderName, entityId, isFriendly, firstPart.c_str());
			// Display the second part (which may get split again, recursively)
			NewFormattedChatMessage(NULL, NULL, entityId, isFriendly, (lastWhiteSpace + 1));  // NULL here for the sender name, because we only want the name to show on the first line of a message (otherwise people with really long names will get their message split up into way too many pieces)
		}
		else
		{
			// Display the first part, force split at max length of the part
			const int  firstPartCapacity = (maxLen - 1);
			firstPart.assign(pMsgText, firstPartCapacity);
			NewFormattedChatMessage(pSenderPrefix, pSenderName, entityId, isFriendly, firstPart.c_str());
			// Display the second part (which may get split again, recursively)
			NewFormattedChatMessage(NULL, NULL, entityId, isFriendly, &pMsgText[firstPartCapacity]);  // NULL here for the sender name, because we only want the name to show on the first line of a message (otherwise people with really long names will get their message split up into way too many pieces)
		}
		return;
	}

	int messagesInQueue = m_messagesInQueue;

	CRY_ASSERT_MESSAGE( (/*free*/messagesInQueue < HUD_CL_MAX_QUEUE_SIZE && m_queueFirstFreeIdx != -1) || (/*full*/messagesInQueue >= HUD_CL_MAX_QUEUE_SIZE && m_queueFirstFreeIdx == -1), "HUD: should never happen!" );
	if( messagesInQueue >= HUD_CL_MAX_QUEUE_SIZE || m_queueFirstFreeIdx == -1 )
	{
		HUDWarning( "HUD: ChatLog : message queue full!" );
		return;
	}

	SChatLogInfo* pNewQ = m_chatLogQueue[m_queueFirstFreeIdx];
	pNewQ->SetMsgInfo(entityId, pSenderPrefix, pSenderName, isFriendly, pMsgText);

	messagesInQueue += 1;
	m_messagesInQueue = messagesInQueue;
	if( messagesInQueue < HUD_CL_MAX_QUEUE_SIZE )
	{
		CRY_ASSERT_MESSAGE( m_queueFirstFreeIdx>=0, "Should not be -1 when we have messages in the queue! (i.e. there is always a free slot at this point)" );
		const unsigned int curIdx = m_queueFirstFreeIdx;
		unsigned int nextIdx = 0;
		if( curIdx+1 < HUD_CL_MAX_QUEUE_SIZE )
		{
			nextIdx = curIdx+1;
		}

		m_queueFirstFreeIdx = nextIdx; // nextIdx should always be free.

		// is valid, when enough messages to fill the buffer are sent the first entry will reset the 'next' to -1. CRY_ASSERT_MESSAGE( (messagesInQueue==1 && m_nextMessageToDisplay<0) || ( messagesInQueue>1 && m_nextMessageToDisplay>=0 ), "Queue is empty but we have a message to display!! or we have messages in queue but next message is invalid (-1)!" );
		if( messagesInQueue == 1 ) // 1st new one in queue
		{
			CRY_ASSERT( m_nextMessageToDisplay<0 );
			m_nextMessageToDisplay = curIdx;

			SetData( );

			SetState(eCLS_AnimIn);
		}
		else if ( m_nextMessageToDisplay<0 )
		{
			m_nextMessageToDisplay = curIdx;
		}
	}
	else // messagesInQueue > HUD_CL_MAX_QUEUE_SIZE
	{
		CRY_ASSERT( m_nextMessageToDisplay>=0 );
		m_queueFirstFreeIdx = -1;
	}
}

void CHUD_ChatLog::SetState(EChatLogState state)
{
	switch(state)
	{
	case eCLS_AnimIn:
		{
			if ((m_state == eCLS_AnimOut) || (m_state == eCLS_Closed))
			{
				m_state = eCLS_AnimIn;

				m_mainAnimCurFrame = HUD_CL_OPEN_START_FRAME;
				m_flashRoot->GotoAndStop(HUD_CL_OPEN_START_FRAME);
				
				if (m_active)
				{
					SetVisible(true);
				}
			}
			break;
		}
	case eCLS_AnimOut:
		{
			if ((m_state == eCLS_AnimIn) || (m_state == eCLS_Open))
			{
				m_state = eCLS_AnimOut;

				m_mainAnimCurFrame = HUD_CL_CLOSE_START_FRAME;
				m_flashRoot->GotoAndStop(HUD_CL_CLOSE_START_FRAME);
			}
		}
		break;
	case eCLS_Open:
		{
			if (m_state == eCLS_AnimIn)
			{
				m_state = eCLS_Open;
			}
		}
		break;
	case eCLS_Closed:
		{
			if (m_state == eCLS_AnimOut)
			{
				m_state = eCLS_Closed;
				SetVisible(false);
			}
		}
		break;
	default:
		{
			assert(0);
			break;
		}
	};
}

void CHUD_ChatLog::Update(float frameTime)
{
	if (m_state == eCLS_Closed) // Not Visible & No Messages
	{
		return;
	}

	if ((m_state == eCLS_AnimIn) || (m_state == eCLS_AnimOut))
	{
		const float mult = 20.0f;
		const float mainAnimTotalFrameAdvance = m_mainAnimFrameIncrement + frameTime*mult;
		const float mainAnimWholeFrames = floorf(mainAnimTotalFrameAdvance);
		int mainAnimCurFrame = m_mainAnimCurFrame + static_cast<int>(mainAnimWholeFrames);
		m_mainAnimFrameIncrement = mainAnimTotalFrameAdvance - mainAnimWholeFrames;
		if( mainAnimCurFrame != m_mainAnimCurFrame )
		{
			if (m_state == eCLS_AnimIn)
			{
				if (mainAnimCurFrame >= HUD_CL_OPEN_END_FRAME)
				{
					mainAnimCurFrame = HUD_CL_OPEN_END_FRAME;
					SetState(eCLS_Open);	
				}
			}
			else if (m_state == eCLS_AnimOut)
			{
				if (mainAnimCurFrame >= HUD_CL_CLOSE_END_FRAME)
				{
					mainAnimCurFrame = HUD_CL_CLOSE_END_FRAME;
					SetState(eCLS_Closed);	
				}
			}

			if (m_mainAnimCurFrame != mainAnimCurFrame)
			{
				m_mainAnimCurFrame = mainAnimCurFrame;
				m_flashRoot->GotoAndStop(mainAnimCurFrame);
			}
		}
	}

	// do animation stuff
	const int messagesInQueue = m_messagesInQueue;
	float animFrameIncrement = 0.0f;

	if( m_numberBeingDisplayed > 0 || m_messagesInQueue > 0 )
	{
		CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
		if( messagesInQueue < pCvars->hud_chatlog_queueSizeBeforeFast )
		{
			animFrameIncrement = (float)HUD_CL_NUMBER_OF_ANIM_FRAMES/pCvars->hud_chatlog_timeMuliplier_slow * frameTime;
		}
		else
		{
			animFrameIncrement = (float)HUD_CL_NUMBER_OF_ANIM_FRAMES/pCvars->hud_chatlog_timeMuliplier_fast * frameTime;
		}
	}

#if ENABLE_HUD_EXTRA_DEBUG
	CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
	if(	pCvars->hud_chatlog_pause==0 )
#endif
	{
		const float totalFrameAdvance = m_frameIncrement + animFrameIncrement;
		const float wholeFrames = floor(totalFrameAdvance);
		const int curFrame = m_curFrame + static_cast<int>(wholeFrames); // LHS, ho hum
		m_frameIncrement = totalFrameAdvance - wholeFrames;
	
		if( curFrame != m_curFrame )
		{
			m_curFrame = curFrame;
			m_chatLogRoot->GotoAndStop(curFrame);
			UpdateQueue( );
		}
	}

	m_pAsset->Update( frameTime );

	// [tlh] testing to make sure all the flash objects exist on all the frames they're meant to 
#if 0 && !defined(_RELEASE)
	{
		{
			int  cur=-1, tot=-1;
			SFlashVarValue  flashVarValue = SFlashVarValue::CreateUndefined();
			flashVarValue = SFlashVarValue::CreateUndefined();
			if (m_flashRoot->GetMember("_currentFrame", flashVarValue))
			{
				cur = static_cast<int>(flashVarValue.GetDouble());
			}
			flashVarValue = SFlashVarValue::CreateUndefined();
			if (m_flashRoot->GetMember("_totalframes", flashVarValue))
			{
				tot = static_cast<int>(flashVarValue.GetDouble());
			}
			CryLogAlways("m_flashRoot frame %d/%d", cur,tot);
		}

		{
			int  cur=-1, tot=-1;
			SFlashVarValue  flashVarValue = SFlashVarValue::CreateUndefined();
			flashVarValue = SFlashVarValue::CreateUndefined();
			if (m_chatLogRoot->GetMember("_currentFrame", flashVarValue))
			{
				cur = static_cast<int>(flashVarValue.GetDouble());
			}
			flashVarValue = SFlashVarValue::CreateUndefined();
			if (m_chatLogRoot->GetMember("_totalframes", flashVarValue))
			{
				tot = static_cast<int>(flashVarValue.GetDouble());
			}
			CryLogAlways("m_chatLogRoot frame %d/%d", cur,tot);
		}

		for(int i=0; i<HUD_CL_NUMBER_OF_FLASH_ELEMENTS; i++)
		{
			CHUD_ChatLogMessage& elem = m_flashElements[i];

			{
				const float  w = CHUDUtils::GetTextWidth(elem.m_voSenderText);
				CryLogAlways("w[%d] = %f", i, w);
			}
		}
	}
#endif
}

void CHUD_ChatLog::UpdateQueue( void )
{
	if( m_curFrame > HUD_CL_NUMBER_OF_ANIM_FRAMES )
	{
		SetData();
	}
}

// Set should only be called when the animation sequence has finished
// or when the first new queue message is added. (i.e. when the queue was previously empty).
void CHUD_ChatLog::SetData( void )
{
	m_curFrame = HUD_CL_OPEN_START_FRAME;
	m_chatLogRoot->GotoAndStop(HUD_CL_OPEN_START_FRAME);
	CRY_ASSERT( ((m_messagesInQueue==0) && (m_nextMessageToDisplay<0)) || (m_messagesInQueue>0) );

	{
		// shuffle data upwards
		// 4 will become active/new,
		// 3 will become 4's old data
		// 2 will become 3's old data
		// 1 will become 2'd old data.
		// 1's old data will be released
		// done automatically by the 'first free idx' and '#messages in queue' tracking -->> int8 dataIdToRelease = m_flashElements[0].m_queueIdx;

		int numberBeingDisplayed = 0;// m_numberBeingDisplayed
		const int idxBeingFreed = m_flashElements[0].GetQueueIdx();
		if( idxBeingFreed >= 0 )
		{
			const int messagesInQueue = m_messagesInQueue-1;
			m_messagesInQueue = messagesInQueue;
			CRY_ASSERT_MESSAGE( messagesInQueue>=0, "Should never be les than 0!" );
			
			if( messagesInQueue<=0 )
			{
				m_nextMessageToDisplay = -1;
			}

			if( m_queueFirstFreeIdx==-1 ) // Queue is full, this opens a space.
			{
				m_queueFirstFreeIdx = idxBeingFreed;
			}
		}
			
		for(int i=0; i<HUD_CL_NUMBER_OF_FLASH_ELEMENTS-1; i++)
		{
			// copying from 1 to 0 on first entry in loop

			CHUD_ChatLogMessage& elem = m_flashElements[i];

			const int8 prevIdx = m_flashElements[i+1].GetQueueIdx();
			if( prevIdx < 0 )
			{
				elem.SetVisible(false);
				elem.SetQueueIdx(prevIdx);
			}
			else
			{
				numberBeingDisplayed++;
				elem.SetVisible(true);

				const SChatLogInfo* pPrevQ = m_chatLogQueue[prevIdx];

				elem.SetChatMessage(prevIdx, pPrevQ->m_senderEid, static_cast<CHUDUtils::EFriendState>(pPrevQ->m_friendState), pPrevQ->m_senderPrefix, pPrevQ->m_senderName, pPrevQ->m_messageText); 
			}
		}

		CRY_ASSERT(numberBeingDisplayed<=m_messagesInQueue);
		CRY_ASSERT( (m_messagesInQueue>0) || (m_nextMessageToDisplay<0 &&  m_messagesInQueue==0) );
		const int8 numberWaitingInQueue = m_messagesInQueue-numberBeingDisplayed;

		int newMessageIdxToDisplay = -1;
		if( numberWaitingInQueue>0 )
		{// have something to show.
			CRY_ASSERT( m_nextMessageToDisplay>=0 );

			// Draw the queued one now.
			newMessageIdxToDisplay = m_nextMessageToDisplay;

			// Get the Idx anf queue for draw of the next one in the list.
			m_nextMessageToDisplay = (newMessageIdxToDisplay+1)<HUD_CL_MAX_QUEUE_SIZE ? newMessageIdxToDisplay+1 : 0;
			
			if( m_nextMessageToDisplay == m_queueFirstFreeIdx )
			{// we are about to draw the last queued, non-drawn log. There is no log after this one!
				m_nextMessageToDisplay = -1;
			}
		}
		else
		{// no messages left in queue to display
			m_nextMessageToDisplay = -1;
		}

		CHUD_ChatLogMessage& bottomElem = m_flashElements[HUD_CL_NUMBER_OF_FLASH_ELEMENTS-1];
		if( newMessageIdxToDisplay>=0 )
		{
			numberBeingDisplayed++;
			const SChatLogInfo* pDisplayQ = m_chatLogQueue[newMessageIdxToDisplay];

			bottomElem.SetVisible(true);
			bottomElem.SetChatMessage(newMessageIdxToDisplay, pDisplayQ->m_senderEid, static_cast<CHUDUtils::EFriendState>(pDisplayQ->m_friendState), pDisplayQ->m_senderPrefix, pDisplayQ->m_senderName, pDisplayQ->m_messageText);
		}
		else
		{
			bottomElem.SetVisible(false);
			bottomElem.SetQueueIdx(-1);
		}

		if (numberBeingDisplayed == 0)
		{
			SetState(eCLS_AnimOut);	
		}

		m_numberBeingDisplayed = numberBeingDisplayed;
		CRY_ASSERT(numberBeingDisplayed<=m_messagesInQueue);
	}
}

void CHUD_ChatLog::Draw(void)
{
	m_pAsset->Draw();
	HUDCHATLOGWATCH( "HUDCL: NextToDraw=%d, Queued=%d, BeingDraw=%d, Frame=%d", m_nextMessageToDisplay, m_messagesInQueue, m_numberBeingDisplayed, m_curFrame );
}

void CHUD_ChatLog::OnHUDEvent(const SHUDEvent& event)
{
	switch( event.eventType )
	{
	case eHUDEvent_OnChatMessage :
		{
			const EntityId playerId = static_cast<EntityId>(event.GetData(0).GetInt());
			int teamId = event.GetData(1).GetInt();
			const char *message = static_cast<const char*>(event.GetData(2).GetPtr());
			NewChatMessage( playerId, teamId, message );
		}
		break;
	default :
		{
			CRY_ASSERT(0);
		}
		break;
	}
}



#if ENABLE_HUD_EXTRA_DEBUG
/*static*/ void CHUD_ChatLog::CmdTestChatLog(IConsoleCmdArgs* pCmdArgs)
{
	CHUD_ChatLog* pInst = (CHUD_ChatLog*)g_pGame->GetHUD()->GetObjectManager()->FindObjectByName("ChatLog");
	assert(pInst);
	if(!pInst)
	{
		CryLog("CmdTestChatLog failed to find 'ChatLog' HUD Object");
		return;
	}

	const char* pArg1 = pCmdArgs->GetArg(1);
	const int arg1 = pArg1 ? atoi(pArg1) : 0;

	// The first arg decides what to show, [NULL] or 0 to show them all. If a specific num is passed then it will show that type, optional params can be used for a specific message.
	// 0 - Example chat messages
	// 1 - Max length chat message

	CryFixedStringT<MAX_CHATMESSAGE_LENGTH> message;
	TSenderPrefixString		newSenderPrefixBuffer;
	TSenderNameString	    newSenderBuffer;

	if (arg1 == 0)	// All messages
	{
		CryLog("hud_chatlog_test %d : Showing ALL ChatLog messages", arg1);

		message = "This is a test message";
		newSenderPrefixBuffer.Format("%s ", CHUDUtils::LocalizeString("@ui_chattype_all"));

		// Server message
		{
			wstring nameW;
			string name;
			ILocalizationManager * pLocMgr = gEnv->pSystem->GetLocalizationManager();
			pLocMgr->LocalizeString(CHUDUtils::LocalizeString("@ui_setup_server"), nameW);
			CryStringUtils::WStrToUTF8(nameW, name);
			newSenderBuffer.Format("%s%s", name.c_str(), CHAT_MESSAGE_POSTFIX);
			pInst->NewFormattedChatMessage( newSenderPrefixBuffer.c_str(), newSenderBuffer.c_str(), 0, CHUDUtils::eFS_Server, message.c_str() );
		}

		// Enemy Player
		newSenderBuffer.Format("%s%s", "EnemyPlayer", CHAT_MESSAGE_POSTFIX);
		pInst->NewFormattedChatMessage( newSenderPrefixBuffer.c_str(), newSenderBuffer.c_str(), 0, CHUDUtils::eFS_Enemy, message.c_str() );

		for (int i=0; i<2; ++i)
		{
			newSenderPrefixBuffer.Format("%s ", CHUDUtils::LocalizeString((i==0)?"@ui_chattype_all":"@ui_chattype_team"));

			// Local Player
			newSenderBuffer.Format("%s%s", "LocalPlayer", CHAT_MESSAGE_POSTFIX);
			pInst->NewFormattedChatMessage( newSenderPrefixBuffer.c_str(), newSenderBuffer.c_str(), 0, CHUDUtils::eFS_LocalPlayer, message.c_str() );

			// Team Player
			newSenderBuffer.Format("%s%s", "TeamPlayer", CHAT_MESSAGE_POSTFIX);
			pInst->NewFormattedChatMessage( newSenderPrefixBuffer.c_str(), newSenderBuffer.c_str(), 0, CHUDUtils::eFS_Friendly, message.c_str() );

			// Squaddie Player
			newSenderBuffer.Format("%s%s", "SquaddiePlayer", CHAT_MESSAGE_POSTFIX);
			pInst->NewFormattedChatMessage( newSenderPrefixBuffer.c_str(), newSenderBuffer.c_str(), 0, CHUDUtils::eFS_Squaddie, message.c_str() );
		}
	}
	else if (arg1 == 1)
	{
		CryLog("hud_chatlog_test %d : Showing MAX LENGTH ChatLog messages", arg1);

		newSenderPrefixBuffer.Format("%s ", CHUDUtils::LocalizeString("@ui_chattype_team"));

		string decDigits = "1234567890";
		CryFixedStringT<DISPLAY_NAME_LENGTH> playerName;
		while(playerName.length()<playerName.capacity())
		{
			int spaceleft = (playerName.capacity() - playerName.length());
			playerName.insert(playerName.length(), decDigits.c_str(), MIN(spaceleft, (int)decDigits.length()));
		}

		while(message.length()<message.capacity())
		{
			int spaceleft = (message.capacity() - message.length());
			message.insert(message.length(), decDigits.c_str(), MIN(spaceleft, (int)decDigits.length()));
		}

		// Max length message
		newSenderBuffer.Format("%s%s", playerName.c_str(), CHAT_MESSAGE_POSTFIX);
		pInst->NewFormattedChatMessage( newSenderPrefixBuffer.c_str(), newSenderBuffer.c_str(), 0, CHUDUtils::eFS_LocalPlayer, message.c_str() );
	}
}
#endif
