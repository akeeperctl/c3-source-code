#include "StdAfx.h"
#include "HUD/Objects/HUD_BigMessage.h"
#include "HUD/HUDUtils.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDCVars.h"

#include "GameRulesModules/IGameRulesRoundsModule.h"

//-------------------------------------------------------------------------
CHUD_BigMessage::CHUD_BigMessage() : m_pAsset(NULL), m_bActive(false), m_frameAdvanceRemainder(0.f), m_bVisible(false)
{
}

//-------------------------------------------------------------------------
CHUD_BigMessage::~CHUD_BigMessage()
{
}

//-------------------------------------------------------------------------
void CHUD_BigMessage::Init()
{
	m_pAsset = GetAsset("bigmessage");

	const char *teamRoot = "_root";
	m_hudNotifyBigMessage.Init(m_pAsset, teamRoot);
}

//-------------------------------------------------------------------------
void CHUD_BigMessage::PreDelete()
{
	m_hudNotifyBigMessage.PreDelete();
}

//-------------------------------------------------------------------------
void CHUD_BigMessage::Update(float frameTime)
{
	CRY_ASSERT(m_pAsset);

	if (m_bActive)
	{
		static const int kFlashFrameRate = 30;
		static const float kFlashFrameDuration = __fres((float) kFlashFrameRate);

		CHUDCVars* pVars = g_pGame->GetHUD()->GetCVars();
		float timeToIncrementAnim = m_frameAdvanceRemainder + (frameTime * pVars->hud_messages_speedScale);
		int framesToIncrementAnim = static_cast<int>(floor(timeToIncrementAnim * kFlashFrameRate)); // == timeToIncrementAnim / kFlashFrameDuration;
		float frameIncrementDuration = framesToIncrementAnim * kFlashFrameDuration;
		m_frameAdvanceRemainder = timeToIncrementAnim - frameIncrementDuration;

		const float scaledFrameTime = frameTime * pVars->hud_messages_speedScale;

		m_bActive = m_hudNotifyBigMessage.UpdateFlash( framesToIncrementAnim, scaledFrameTime );
		m_hudNotifyBigMessage.Update();

		if (!m_bVisible)
		{
			m_hudNotifyBigMessage.SetVisible(true);
			m_bVisible = true;
		}
	}
	else
	{
		if (m_bVisible)
		{
			m_hudNotifyBigMessage.SetVisible(false);
			m_bVisible = false;
		}
	}
}

//-------------------------------------------------------------------------
void CHUD_BigMessage::Draw()
{
	CRY_ASSERT(m_pAsset);

	if (m_bActive)
	{
		m_pAsset->Draw();
	}
}

//-------------------------------------------------------------------------
void CHUD_BigMessage::OnHUDEvent( const SHUDEvent& event )
{
	switch(event.eventType)
	{
	case eHUDEvent_OnBigMessage:
		{
			const char *subtitle = static_cast<const char *>(event.GetData(0).GetPtr());
			const char *title = static_cast<const char *>(event.GetData(1).GetPtr());
			OnNewMessage(subtitle, title);
			break;
		}
#if 0
	case eHUDEvent_GameEnded:
		{
			const int  winnerId = event.GetData(0).GetInt();  // nb. this can be either a team id or an entity id, depending on whether it's a team game or not
			const bool  clientScoreIsTop = event.GetData(1).GetBool();
			OnNewMessage(winnerId, clientScoreIsTop, true);
			break;
		}
	case eHUDEvent_OnRoundEnd:
		{
			const int  winnerId = event.GetData(0).GetInt();  // nb. this can be either a team id or an entity id, depending on whether it's a team game or not
			const bool  clientScoreIsTop = event.GetData(1).GetBool();
			OnNewMessage(winnerId, clientScoreIsTop, false);
			break;
		}
#endif
	default:
		{
			HUDWarning("CHUD_BigMessage::OnHUDEvent unrecognised event %d", event.eventType);
			break;
		}
	}
}

//-------------------------------------------------------------------------
void CHUD_BigMessage::OnNewMessage(const char *inSubTitle, const char *inTitle)
{
	// TODO - handling of already playing.. a queue?
	CRY_ASSERT_MESSAGE(!m_bActive, "trying to play a new message when we're already active with a current one");
	m_hudNotifyBigMessage.SetData(inSubTitle, inTitle);
	m_hudNotifyBigMessage.StartShow();
	m_bActive=true;

	// Audio signal playing
	//TAudioSignalID signalId = INVALID_AUDIOSIGNAL_ID;
	//CAudioSignalPlayer::JustPlay(signalId);
}
