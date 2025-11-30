#include "StdAfx.h"
#include "HUDMessageQueue.h"

#include "HUD/HUD.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDDefines.h"
#include "HUD/Containers/MessageData.h"
#include "HUD/Containers/MessageDisplayManager.h"

#include "Audio/AudioSignalPlayer.h"

#include <IFlashPlayer.h>

CHUDMessagesQueue::CHUDMessagesQueue()
: m_multiMessageDisplays(NULL)
, m_messageDataItems(NULL)
, m_pAsset(NULL)
, m_pRoot(NULL)
, m_frameAdvanceRemainder(0.0f)
, m_curFrame(0)
, m_totalFrames(0)
, m_state(eStateInactive)
, m_maxNumberOfDisplayItems(0)
, m_maxNumberOfDataItems(0)
, m_activeQueueMessageIdx(-1)
, m_queueFirstFreeIdx(0)
, m_curIdx(m_queueFirstFreeIdx)
, m_messagesInQueue(0)
{
	//...
}

CHUDMessagesQueue::~CHUDMessagesQueue()
{
	SAFE_DELETE_ARRAY(m_multiMessageDisplays);

	const int numDataItems = m_maxNumberOfDataItems;
	for(int i=0; i<numDataItems; i++)
	{
		IMessageData* pDataItem = m_messageDataItems[i];
		SAFE_DELETE(pDataItem);
	}
	SAFE_DELETE_ARRAY(m_messageDataItems);
}

void CHUDMessagesQueue::Init( IHUDAsset* pAsset,
                              const char* rootPath, 
                              const int numberOfFrameInAnims, 
                              const int numberSMultiDisplayItems, 
                              SMultiMessageDisplayManager** arrayOfSMultiMessageDisplayPointers, 
                              const int numberDataItems, 
                              IMessageData** arrayOfIDataPointers )
{
	m_pAsset = pAsset;

	assert(!m_multiMessageDisplays);
	assert(!m_messageDataItems);

	m_totalFrames = numberOfFrameInAnims;

	m_maxNumberOfDisplayItems = numberSMultiDisplayItems;
	m_multiMessageDisplays = arrayOfSMultiMessageDisplayPointers;

	m_maxNumberOfDataItems = numberDataItems;
	m_messageDataItems = arrayOfIDataPointers;

	// MOVE TO CONTAINING CLASS
	/*
	const int numDisplayItems = m_numberOfDisplayItems;
	for(int i=0; i<numDisplayItems; i++)
	{
		SMultiMessageDisplayManager* pDisplayItemManager = m_multiMessageDisplays[i];
		pDisplayItemManager->Init();
	}
	*/

	const int numDataItems = m_maxNumberOfDataItems;
	for(int i=0; i<numDataItems; i++)
	{
		IMessageData* pDataItem = m_messageDataItems[i];
		pDataItem->Clear();
	}

	HUD_FLASHVAROBJ_REG( pAsset, rootPath, m_pRoot ); // Main animation time line.
}

void CHUDMessagesQueue::PreDelete( )
{
	const int size = m_maxNumberOfDisplayItems;
	for(int i=0; i<size; i++)
	{
		SMultiMessageDisplayManager* pDisplayItemManager = m_multiMessageDisplays[i];
		pDisplayItemManager->PreDelete();
	}
}

IMessageData* CHUDMessagesQueue::GetFirstFreeDataBlock()
{
	int messagesInQueue = m_messagesInQueue;

	CRY_ASSERT_MESSAGE( (/*free*/messagesInQueue < m_maxNumberOfDataItems && m_queueFirstFreeIdx != -1) || (/*full*/messagesInQueue >= m_maxNumberOfDataItems && m_queueFirstFreeIdx == -1), "HUD: should never happen!" );
	if( messagesInQueue >= m_maxNumberOfDataItems || m_queueFirstFreeIdx == -1 )
	{
		HUDWarning( "HUD: XP message queue full!" );
		return NULL;
	}

	IMessageData* firstFreeMessageData = m_messageDataItems[m_queueFirstFreeIdx];

	messagesInQueue += 1;
	m_messagesInQueue = messagesInQueue;
	if( messagesInQueue < m_maxNumberOfDataItems )
	{
		const int curIdx = m_queueFirstFreeIdx;
		int nextIdx = 0;
		if( curIdx+1 < m_maxNumberOfDataItems )
		{
			nextIdx = curIdx+1;
		}

		m_curIdx = curIdx;

		m_queueFirstFreeIdx = nextIdx; // nextIdx should always be free.

	}
	else // messagesInQueue > m_maxNumberOfDataItems
	{
		m_queueFirstFreeIdx = -1;
	}

	if( messagesInQueue == 1 ) // 1st new one in queue
	{
		m_activeQueueMessageIdx = m_curIdx;
	}

	return firstFreeMessageData;
}

void CHUDMessagesQueue::Update( const float dtFtime, 
                                const float standardTimeMuliplier, 
                                const float gofasterTimeMultiplier, 
                                const int goFasterWithThisManyInQueue )
{
	if(m_messagesInQueue>0)
	{
		float timeMult = 0.0f;
		if( m_messagesInQueue < goFasterWithThisManyInQueue )
		{
			timeMult = standardTimeMuliplier;
		}
		else
		{
			timeMult = gofasterTimeMultiplier;
		}

		static const int kFlashFrameRate = 30;
		static const float kFlashFrameDuration = 1.0f / kFlashFrameRate;

		const float frameAdvanceRemainderWas=m_frameAdvanceRemainder;
		const float timeToIncrementAnim = m_frameAdvanceRemainder + (dtFtime * timeMult);
		const int framesToIncrementAnim = static_cast<int>(floor(timeToIncrementAnim * kFlashFrameRate)); // == timeToIncrementAnim / kFlashFrameDuration;
		const float frameIncrementDuration = framesToIncrementAnim * kFlashFrameDuration;
		m_frameAdvanceRemainder = timeToIncrementAnim - frameIncrementDuration;

		if (framesToIncrementAnim > 0)
		{
			m_curFrame += framesToIncrementAnim;

			if (m_curFrame >= m_totalFrames)
			{
				// we've reached the end of the anim.. 
				// need to loop 
				m_curFrame=1;

				int numDisplaying=0;

				// and shunt up our messages
				for (int i=m_maxNumberOfDisplayItems-1; i>0; i--)
				{
					// copy data from m_displayedMessages[i-1] into m_displayedMessages[i];
					SMultiMessageDisplayManager* pPrevDisplayElement = m_multiMessageDisplays[i-1];
					SMultiMessageDisplayManager* pDisplayElement = m_multiMessageDisplays[i];
					pDisplayElement->CopyData(pPrevDisplayElement);
					if (pDisplayElement->GetType() != eHMPM_Empty)
					{
						numDisplaying++;
						assert(pDisplayElement->GetVisible());
					}
				}

				if (m_messagesInQueue > 0)
				{
					// we have more data to display.
					UpdateQueue();
					numDisplaying++;
				}
				else
				{
					SMultiMessageDisplayManager* pDisplayElementZero = m_multiMessageDisplays[0]; // the 'first' display element, all new messages go here first.
					// No more messages in the queue, hide and free any allocs for the 0th display container.
					pDisplayElementZero->Clear();
				}

				if (numDisplaying == 0)
				{
					// we've pushed out the last slot with any content - go inactive
					m_state = eStateInactive;
					SetVisible(false);
				}
			}

			m_pRoot->GotoAndStop(m_curFrame);

		}
	}
}

void CHUDMessagesQueue::SetVisible(const bool show)
{
	for(int i=0; i<m_maxNumberOfDisplayItems; ++i)
	{
		m_multiMessageDisplays[i]->SetVisible(show);
	}
	m_pAsset->SetVisible(show);
}

// Only called when the messages in the queue need to be shuffled.
// Called after the m_curFrame has been updated.
void CHUDMessagesQueue::UpdateQueue( )
{
	int messagesInQueue = m_messagesInQueue-1;

	if( m_queueFirstFreeIdx==-1 )
	{
		m_queueFirstFreeIdx = m_activeQueueMessageIdx;
	}

	// done before the activeQueueMessageIdx is trashed .. this holds the item we want to add
	SetData();

	if( messagesInQueue <= 0 )
	{ // no messages
		m_activeQueueMessageIdx = -1;
	}
	else
	{ // messages in queue to display
		// Get next idx
		const int curIdx = m_activeQueueMessageIdx;	
		int nextIdx = 0;
		if( curIdx+1 < m_maxNumberOfDataItems )
		{
			nextIdx = curIdx+1;
		}
		m_activeQueueMessageIdx = nextIdx;
	}

	m_messagesInQueue = messagesInQueue;
}

// push the m_activeQueueMessageIdx contents into the fresh new display slot
void CHUDMessagesQueue::SetData( void )
{
	CRY_ASSERT( ((m_messagesInQueue==0) && (m_activeQueueMessageIdx<0)) || ((m_messagesInQueue>0) && (m_activeQueueMessageIdx>=0)) );
	if( m_activeQueueMessageIdx >= 0  )
	{
		IMessageData* activeMessageData = m_messageDataItems[m_activeQueueMessageIdx];

		SMultiMessageDisplayManager* newMessageType = m_multiMessageDisplays[0]; // the 'first' display element, all new displays go here.
		newMessageType->SetData(activeMessageData);

		// no animations on children now
		//newMessageType->InitAnims();

		//if( newMessageType != m_pCurMessageType )
		//{
		//	m_pCurMessageType = newMessageType;
		//}

		const TAudioSignalID audioSignal = activeMessageData->GetAudioSignal();
		if(audioSignal != INVALID_AUDIOSIGNAL_ID)
		{

			CAudioSignalPlayer::JustPlay(audioSignal);
		}
	}
}