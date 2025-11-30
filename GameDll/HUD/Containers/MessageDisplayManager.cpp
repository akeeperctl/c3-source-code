#include "StdAfx.h"
#include "MessageDisplayManager.h"

#include "HUD/HUD.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDUtils.h"
#include "HUD/Containers/MessageData.h"
#include "HUD/MessageTypes/IMessageFlash.h"


#include <IFlashPlayer.h>

//----------------------------------------------------------------------------------------------

SMultiMessageDisplayManager::SMultiMessageDisplayManager()
: m_pCurMessage(NULL)
, m_pAsset(NULL)
, m_pData(NULL)
, m_pAnimation(NULL)
, m_voBackground(NULL)
, m_type(eHMPM_Empty)
, m_visible(false)
{
	//...
}

SMultiMessageDisplayManager::~SMultiMessageDisplayManager()
{
	const uint8 numDisplayItems = m_numberMessageTypes;
	for(uint8 i=0; i<numDisplayItems; i++)
	{
		IMessageFlash* pDisplayItem = m_messageDisplays[i];
		SAFE_DELETE(pDisplayItem);
	}
	SAFE_DELETE_ARRAY(m_messageDisplays);

	assert( !m_pAnimation && "Have you called PreDelete for me!" );
}

void SMultiMessageDisplayManager::Init( IHUDAsset*      pAsset, 
                                        const char*     root, 
                                        const uint8     numberDisplayItems, 
                                        IMessageFlash** arrayOfIMessageFlashPointers )
{
	assert(!m_messageDisplays);

	m_messageDisplays = arrayOfIMessageFlashPointers;

	assert( pAsset );
	m_pAsset = pAsset;

	m_numberMessageTypes = numberDisplayItems;

	for(uint8 i=0; i<numberDisplayItems; ++i)
	{
		IMessageFlash* pDisplayItem = arrayOfIMessageFlashPointers[i];
		pDisplayItem->SetVisible(false);
	}

	HUD_FLASHVAROBJ_REG( pAsset, root, m_pAnimation ); // Main animation time line. - actually now just parent clip for per slot visibility
	HUD_FLASHVAROBJ_REG( pAsset, string().Format("%s.backgrounds", root).c_str(), m_voBackground);
}

void SMultiMessageDisplayManager::PreDelete( void )
{
	HUD_FLASHOBJ_SAFERELEASE( m_pAnimation );
	HUD_FLASHOBJ_SAFERELEASE( m_voBackground );

	const uint8 size = m_numberMessageTypes;
	for(uint8 i=0; i<size; i++)
	{
		IMessageFlash* pDisplayItem = m_messageDisplays[i];
		pDisplayItem->SetVisible(false);
		pDisplayItem->PreDelete();
	}
}

// all SetData variants should call this
// deprecated
void SMultiMessageDisplayManager::InitAnims( void )
{
	//m_curFrame = m_inFrame;
	SetVisible(true);
}

bool SMultiMessageDisplayManager::Tick( const float dftime, const float timeMultiplier ) // returns true when done.
{
#if 0
	// do animation stuff

#if 0
	const float totalDuration = m_inDuration + m_loopDuration + m_outroDuration;
	const float animFrameIncrement = totalDuration * timeMultiplier * dftime;
	const float totalFrameAdvance = m_frameIncrement + animFrameIncrement;
	const float wholeFrames = floorf(totalFrameAdvance);
	float curFrame = m_curFrame + wholeFrames;
	m_frameIncrement = totalFrameAdvance - wholeFrames;
#endif
	static const int kFlashFrameRate = 30;
	static const float kFlashFrameDuration = 1.0f / kFlashFrameRate;
	
	float frameAdvanceRemainderWas=m_frameAdvanceRemainder;
	float timeToIncrementAnim = m_frameAdvanceRemainder + (dftime * timeMultiplier);
	int framesToIncrementAnim = static_cast<int>(floor(timeToIncrementAnim * kFlashFrameRate)); // == timeToIncrementAnim / kFlashFrameDuration;
	float frameIncrementDuration = framesToIncrementAnim * kFlashFrameDuration;
	m_frameAdvanceRemainder = timeToIncrementAnim - frameIncrementDuration;

	//CRY_DEBUG_LOG(jim, "SMessageType::Tick() dftime=%f; frameAdvanceRemainderWas=%f; timeToIncrementAnim=%f; framesToIncrementAnim=%d; frameIncrementDuration=%f; m_frameAdvanceRemainder=%f;", dftime, frameAdvanceRemainderWas, timeToIncrementAnim, framesToIncrementAnim, frameIncrementDuration, m_frameAdvanceRemainder);

	int curFrame = m_curFrame + framesToIncrementAnim;

	if( m_loop )
	{
		if( curFrame >= m_loopFrame+m_loopDuration )
		{
			curFrame = m_loopFrame;
		}
	}
	else
	{
		//const float lastFrame = m_outroFrame+m_outroDuration;
		if( curFrame >= m_totalFrames )
		{
			// done, anim out is complete.
			SetVisible(false);
			return true;
		}
		else if( curFrame>=m_dataReadyFrame )
		{
/*
			m_xpNotify.PreDelete();
			m_promoted.PreDelete();
			m_skillAssessment.PreDelete();
			m_dogTag.PreDelete();

			// This is a bit of a hak for the MP reveal video build 
			m_xpNotify.Init(m_Asset, m_root.c_str(), false);
			m_promoted.Init(m_Asset, m_root.c_str(), false);
			m_skillAssessment.Init(m_Asset, m_root.c_str(), false);
			m_dogTag.Init(m_Asset, m_root.c_str(), false);
*/

			// TODO - this only needs doing when things have been updated, not every tick
			m_xpNotify.UpdateFlash();
			m_promoted.UpdateFlash();
			m_skillAssessment.UpdateFlash();
			m_dogTag.UpdateFlash();

		}
	}

	// get update through to inner dogtag flash
	// others shouldn't need it at the moment
	// m_dogTag.Update(dftime); // this is updating too fast at the moment


	//const float delta = fabs(curFrame - m_curFrame);
	//if( delta>0.01f ) // allow 1% error on float ops
	if (framesToIncrementAnim > 0)
	{
		assert( curFrame>0 );
		m_curFrame = curFrame; // cur frame should only every be in increments of ~1.0f
		const int flashFrameId = curFrame;
		//CRY_DEBUG_LOG(jim , "SMessageType::Tick() updating to a new flash frame of flashFrameId=%d; type=%d; this=%p", flashFrameId, m_type, this);
		m_pAnimation->GotoAndStop( flashFrameId );
	}

#if IS_HUD_DEV 
	MPMESSAGESDEBUG("m_curFrame=%d", m_curFrame);
#endif

	// still displaying.
	SetVisible(true);
	return false;
#endif
	return true;
}

void SMultiMessageDisplayManager::SetVisible( const bool show )
{
	assert(m_pAsset);

	if(m_visible != show)
	{
		if(m_pCurMessage)
		{
			m_pCurMessage->SetVisible(show);
		}
		m_visible = show;
	}
}

void SMultiMessageDisplayManager::Draw( void )
{
	assert(m_pAsset);
	m_pAsset->Draw();
}

void SMultiMessageDisplayManager::Update( const float dftime )
{
	assert(m_pAsset);
	m_pAsset->Update(dftime);	 // is this needed now we're in a .cgf ?
}

void SMultiMessageDisplayManager::SetData(IMessageData* messageData)
{
	m_pData = messageData;

	EHUDMessageType newType = eHMPM_Empty;
	if(messageData)
	{
		newType = messageData->GetType();
	}
	SetType(newType);

	if(m_pCurMessage)
	{
		m_pCurMessage->SetData(messageData);
		m_pCurMessage->UpdateFlash();
	}

	assert(newType == m_type);
}

// used for shunting the data across
void SMultiMessageDisplayManager::CopyData(const SMultiMessageDisplayManager *inFrom)
{
	SetData(inFrom->m_pData);
}

void SMultiMessageDisplayManager::Clear()
{
	SetType(eHMPM_Empty);
}

void SMultiMessageDisplayManager::SetType(const EHUDMessageType inType)
{ 
	if( m_type != inType )
	{
		// Hide previous.
		if(m_pCurMessage)
		{
			m_pCurMessage->SetVisible(false);
			m_pCurMessage = NULL;
		}

		if(inType != eHMPM_Empty)
		{
			IMessageFlash* newMessage = NULL;

			// Get the instantiated type for this.
			const uint8 size = m_numberMessageTypes;
			for(uint8 i=0; i<size; i++)
			{
				IMessageFlash* pDisplayItem = m_messageDisplays[i];
				const EHUDMessageType msgType = pDisplayItem->GetType();
				if(msgType == inType)
				{
					newMessage = pDisplayItem;
				}
			}

			CRY_ASSERT_MESSAGE(newMessage, "Message type not found!");

			if(newMessage)
			{
				newMessage->SetVisible(true);
				m_pCurMessage = newMessage;
			}
		}
		else
		{
			m_pData->Clear();
		}

		m_type = inType;
	}
}
