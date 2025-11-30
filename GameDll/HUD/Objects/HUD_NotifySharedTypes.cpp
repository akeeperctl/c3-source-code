
//////////////////////////////////////////////////////////////////

#include "StdAfx.h"
#include "HUD/Objects/HUD_NotifySharedTypes.h"

#include "HUD/HUD.h"
#include "HUD/HUDDefines.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDCVars.h"
#include "IFlashPlayer.h"

#include "Utility/CryDebugLog.h"

//////////////////////////////////////////////////////////////////


void CHUDNotificationMessage::SetMovieClipPosX(IFlashVariableObject *inVo, float inX) const
{
	SFlashDisplayInfo posDi;
	posDi.SetX(inX);
	inVo->SetDisplayInfo(posDi);
}

float CHUDNotificationMessage::Lerp(const float inFrom, const float inTo, float inFrac) const
{
	return ((1.0f - inFrac) * inFrom) + (inFrac * inTo);
}

float CHUDNotificationMessage::Interpolate(const float inFrom, const float inTo, float inFrac) const
{
	const float PI_2 = gf_PI * 0.5f;

	CHUDCVars* pVars = g_pGame->GetHUD()->GetCVars();
	switch(pVars->hud_messages_bracketsInterpolateMethod)
	{
		case 1:	// std lerp
			return Lerp(inFrom, inTo, inFrac);
			break;
		case 2: // hermite - ease in and out
			return Lerp(inFrom, inTo, inFrac * inFrac * (3.0f - (2.0f * inFrac)));
			break;
		case 3: // Sinerp - easing out
			return Lerp(inFrom, inTo, sinf(inFrac * PI_2 ));
			break;
		case 4: // Coserp - easing in
			return Lerp(inFrom, inTo, cosf(inFrac * PI_2 ));
			break;
		case 5: // log to get closer to flash easing used by omer
		{
			// TODO - pass scalar in as param to allow different assets to tweak it independently
			float scalar = pVars->hud_messages_bracketsInterpolateScalar;
			const float invDenom = __fres(logf(scalar+1.0f));
			const float curFrac = logf(inFrac*scalar+1.0f) * invDenom;
			return Lerp(inFrom, inTo, curFrac);
			break;
		}
		default:
			CRY_ASSERT_MESSAGE(0, "invalid hud_messages_bracketsInterpolateMethod");
			return Lerp(inFrom, inTo, inFrac);
	}	
}

const float CHUDNotificationMessageWithBrackets::k_subTitleStartingScale = 2.f;

CHUDNotificationMessageWithBrackets::CHUDNotificationMessageWithBrackets()
{
	m_voBracketL=NULL;
	m_voBracketR=NULL;
	m_rootCurFrame=1;
	m_totalFrames=0;
	m_bracketsOpening1StartFrame=0;
	m_bracketsOpening1EndFrame=0;
	m_bracketsOpening1NumFrames=0;
	m_bracketsOpening2StartFrame=0;
	m_bracketsOpening2EndFrame=0;
	m_bracketsOpening2NumFrames=0;
	m_bracketsClosingStartFrame=0;
	m_bracketsClosingEndFrame=0;
	m_bracketsClosingNumFrames=0;
	m_bracketsAnimatingTime=0.f; 
	m_bracketLOpened1PosX=0.f;
	m_bracketROpened1PosX=0.f;
	m_bracketLOpened2PosX=0.f;
	m_bracketROpened2PosX=0.f;
	m_timeToHoldInPausedState=0.f;
	m_pauseTimer=0.f;

	m_curState=eState_Inactive;
}

void CHUDNotificationMessageWithBrackets::InitBracketFrameTimings(IFlashVariableObject *inVoRootClip)
{
	SFlashVarValue flashVarValue = SFlashVarValue::CreateUndefined();

	inVoRootClip->GotoAndStop("bracketsOpenStart1");
	if (inVoRootClip->GetMember("_currentFrame", flashVarValue))
	{
		m_bracketsOpening1StartFrame = static_cast<int>(flashVarValue.GetDouble());
		CRY_DEBUG_LOG(jim, "CHUDNotificationMessageWithBrackets::InitBracketFrameTimings() has found brackets opening1 start frame to be %d", m_bracketsOpening1StartFrame);
	}

	inVoRootClip->GotoAndStop("bracketsOpenEnd1");
	if (inVoRootClip->GetMember("_currentFrame", flashVarValue))
	{
		m_bracketsOpening1EndFrame = static_cast<int>(flashVarValue.GetDouble());
		CRY_DEBUG_LOG(jim, "CHUDNotificationMessageWithBrackets::InitBracketFrameTimings() has found brackets opening1 end frame to be %d", m_bracketsOpening1EndFrame);
	}

	m_bracketsOpening1NumFrames = m_bracketsOpening1EndFrame - m_bracketsOpening1StartFrame;
	CRY_DEBUG_LOG(jim, "CHUDNotificationMessageWithBrackets::InitBracketFrameTimings() has calculated brackets opening1 num frames = %d", m_bracketsOpening1NumFrames);

	inVoRootClip->GotoAndStop("bracketsOpenStart2");
	if (inVoRootClip->GetMember("_currentFrame", flashVarValue))
	{
		m_bracketsOpening2StartFrame = static_cast<int>(flashVarValue.GetDouble());
		CRY_DEBUG_LOG(jim, "CHUDNotificationMessageWithBrackets::InitBracketFrameTimings() has found brackets opening2 start frame to be %d", m_bracketsOpening2StartFrame);
	}

	inVoRootClip->GotoAndStop("bracketsOpenEnd2");
	if (inVoRootClip->GetMember("_currentFrame", flashVarValue))
	{
		m_bracketsOpening2EndFrame = static_cast<int>(flashVarValue.GetDouble());
		CRY_DEBUG_LOG(jim, "CHUDNotificationMessageWithBrackets::InitBracketFrameTimings() has found brackets opening end frame to be %d", m_bracketsOpening2EndFrame);
	}

	m_bracketsOpening2NumFrames = m_bracketsOpening2EndFrame - m_bracketsOpening2StartFrame;
	CRY_DEBUG_LOG(jim, "CHUDNotificationMessageWithBrackets::InitBracketFrameTimings() has calculated brackets opening num frames = %d", m_bracketsOpening2NumFrames);

	inVoRootClip->GotoAndStop("bracketsCloseStart");
	if (inVoRootClip->GetMember("_currentFrame", flashVarValue))
	{
		m_bracketsClosingStartFrame = static_cast<int>(flashVarValue.GetDouble());
		CRY_DEBUG_LOG(jim, "CHUDNotificationMessageWithBrackets::InitBracketFrameTimings() has found brackets closing start frame to be %d", m_bracketsClosingStartFrame);
	}

	inVoRootClip->GotoAndStop("bracketsCloseEnd");
	if (inVoRootClip->GetMember("_currentFrame", flashVarValue))
	{
		m_bracketsClosingEndFrame = static_cast<int>(flashVarValue.GetDouble());
		CRY_DEBUG_LOG(jim, "CHUDNotificationMessageWithBrackets::InitBracketFrameTimings() has found brackets closing end frame to be %d", m_bracketsClosingEndFrame);
	}
	
	inVoRootClip->GotoAndStop(1);

	m_bracketsClosingNumFrames = m_bracketsClosingEndFrame - m_bracketsClosingStartFrame;
	CRY_DEBUG_LOG(jim, "CHUDNotificationMessageWithBrackets::InitBracketFrameTimings() has calculated brackets closing num frames = %d", m_bracketsClosingNumFrames);

	if (inVoRootClip->GetMember("_totalframes", flashVarValue))
	{
		m_totalFrames = static_cast<int>(flashVarValue.GetDouble());
		CRY_DEBUG_LOG(jim, "CHUDNotificationMessageWithBrackets::InitBracketFrameTimings() has found  totalFrames=%d", m_totalFrames);
	}
	else
	{
		HUDWarning( "CHUDNotificationMessageWithBrackets::InitBracketFrameTimings() has failed to find totalFrames. This should not happen!");
		CRY_DEBUG_LOG(jim, "CHUD_Notify_FanfareTeamMessage::Init() has failed to find totalFrames. This should not happen!");
	}
};

bool CHUDNotificationMessageWithBrackets::UpdateRootFrame(const int inNumFrames, const float inDt)
{
	bool stillPlaying=true;

	if (inNumFrames > 0)
	{
		bool doUpdate=true;

		if (m_curState == eState_PlayingBracketsPaused)
		{
			m_pauseTimer -= inDt;
			if (m_pauseTimer > 0.f)
			{
				doUpdate=false;
			}
		}

		if (doUpdate)
		{
			m_rootCurFrame += inNumFrames;
			if( m_rootCurFrame>=m_totalFrames )
			{
				m_rootCurFrame = m_totalFrames;
				SetState(eState_Done);
				stillPlaying=false; // no longer on screen
			}
		}
	}

	return stillPlaying;
}

void CHUDNotificationMessageWithBrackets::UpdateFlashBrackets(
	const float inStageCentreX, 
	const float inDt)
{
	static const float k_flashFrameDt = 1/30.f;

	CHUDCVars* pVars = g_pGame->GetHUD()->GetCVars();

	switch(m_curState)
	{
		case eState_PlayingBracketsOpeningOnceOnly:
		{
			// tween to target
			const float bracketsOpeningTime = m_bracketsOpening2NumFrames * k_flashFrameDt; 
			const float bracketsAnimatingTime = m_bracketsAnimatingTime + inDt * pVars->hud_messages_bracketsOpeningSpeedScale;
			const float playbackFrac = bracketsOpeningTime ? (bracketsAnimatingTime / bracketsOpeningTime) : 0.f;

			const float lPosX = Interpolate(inStageCentreX, m_bracketLOpened2PosX, min(1.0f, playbackFrac));
			const float rPosX = Interpolate(inStageCentreX, m_bracketROpened2PosX, min(1.0f, playbackFrac));

			CRY_DEBUG_LOG(jim, "CHUDNotificationMessageWithBrackets::UpdateFlashBrackets() curFrame=%d; interpolated an lPosX=%f; rPosX=%f from playbackFrac=%f; targetL=%f; targetR=%f", m_rootCurFrame, lPosX, rPosX, playbackFrac, m_bracketLOpened2PosX, m_bracketROpened2PosX);

			SetMovieClipPosX(m_voBracketL, lPosX);
			SetMovieClipPosX(m_voBracketR, rPosX);

			if (playbackFrac >= 1.0f)
			{
				CRY_DEBUG_LOG(jim, "CHUDNotificationMessageWithBrackets::UpdateFlashBrackets() has finished playing opening bracket2 anim which should have took %d frames. Opening bracket end frame=%d. curframe=%d", m_bracketsOpening1NumFrames, m_bracketsOpening1EndFrame, m_rootCurFrame);
				SetState(eState_PlayingBracketsPaused);
			}

			m_bracketsAnimatingTime = bracketsAnimatingTime;
			break;
		}

		case eState_PlayingBracketsOpening1:
		{
			// tween to target
			const float bracketsOpeningTime = m_bracketsOpening1NumFrames * k_flashFrameDt; 
			const float bracketsAnimatingTime = m_bracketsAnimatingTime + inDt * pVars->hud_messages_bracketsOpeningSpeedScale;
			const float playbackFrac = bracketsOpeningTime ? (bracketsAnimatingTime / bracketsOpeningTime) : 0.f;

			const float lPosX = Interpolate(inStageCentreX, m_bracketLOpened1PosX, min(1.0f, playbackFrac));
			const float rPosX = Interpolate(inStageCentreX, m_bracketROpened1PosX, min(1.0f, playbackFrac));

			CRY_DEBUG_LOG(jim, "CHUDNotificationMessageWithBrackets::UpdateFlashBrackets() curFrame=%d; interpolated an lPosX=%f; rPosX=%f from playbackFrac=%f; targetL=%f; targetR=%f", m_rootCurFrame, lPosX, rPosX, playbackFrac, m_bracketLOpened1PosX, m_bracketROpened1PosX);

			SetMovieClipPosX(m_voBracketL, lPosX);
			SetMovieClipPosX(m_voBracketR, rPosX);

			if (playbackFrac >= 1.0f)
			{
				CRY_DEBUG_LOG(jim, "CHUDNotificationMessageWithBrackets::UpdateFlashBrackets() has finished playing opening bracket1 anim which should have took %d frames. Opening bracket end frame=%d. curframe=%d", m_bracketsOpening1NumFrames, m_bracketsOpening1EndFrame, m_rootCurFrame);
				SetState(eState_PlayingBracketsPausedBetweenOpenings);
			}

			m_bracketsAnimatingTime = bracketsAnimatingTime;

			break;
		}
		case eState_PlayingBracketsPausedBetweenOpenings:
			if (m_rootCurFrame >= (m_bracketsOpening2StartFrame-2))
			{
				SetState(eState_PlayingBracketsOpening2);
				m_bracketsAnimatingTime = 0.f;
			}
			break;
		case eState_PlayingBracketsOpening2:
		{
			// tween to target
			const float bracketsOpeningTime = m_bracketsOpening2NumFrames * k_flashFrameDt; 
			const float bracketsAnimatingTime = m_bracketsAnimatingTime + inDt * pVars->hud_messages_bracketsOpeningSpeedScale;
			const float playbackFrac = bracketsOpeningTime ? (bracketsAnimatingTime / bracketsOpeningTime) : 0.f;

			const float lPosX = Interpolate(m_bracketLOpened1PosX, m_bracketLOpened2PosX, min(1.0f, playbackFrac));
			const float rPosX = Interpolate(m_bracketROpened1PosX, m_bracketROpened2PosX, min(1.0f, playbackFrac));

			CRY_DEBUG_LOG(jim, "CHUDNotificationMessageWithBrackets::UpdateFlashBrackets() curFrame=%d; interpolated an lPosX=%f; rPosX=%f from playbackFrac=%f; targetL=%f; targetR=%f", m_rootCurFrame, lPosX, rPosX, playbackFrac, m_bracketLOpened2PosX, m_bracketROpened2PosX);

			SetMovieClipPosX(m_voBracketL, lPosX);
			SetMovieClipPosX(m_voBracketR, rPosX);

			if (playbackFrac >= 1.0f)
			{
				CRY_DEBUG_LOG(jim, "CHUDNotificationMessageWithBrackets::UpdateFlashBrackets() has finished playing opening bracket2 anim which should have took %d frames. Opening bracket end frame=%d. curframe=%d", m_bracketsOpening1NumFrames, m_bracketsOpening1EndFrame, m_rootCurFrame);
				SetState(eState_PlayingBracketsPaused);
			}

			m_bracketsAnimatingTime = bracketsAnimatingTime;
			break;
		}
		case eState_PlayingBracketsPaused:
		{
			if (m_rootCurFrame >= (m_bracketsClosingStartFrame-2))
			{
				SetState(eState_PlayingBracketsClosing);
				m_bracketsAnimatingTime = 0.f;
			}
			break;
		}
		case eState_PlayingBracketsClosing:
		{
			// tween to target
			const float bracketsClosingTime = m_bracketsClosingNumFrames * k_flashFrameDt; 
			const float bracketsAnimatingTime = m_bracketsAnimatingTime + inDt * pVars->hud_messages_bracketsClosingSpeedScale;
			const float playbackFrac = bracketsClosingTime ? (bracketsAnimatingTime / bracketsClosingTime) : 0.f;

			const float lPosX = Interpolate(m_bracketLOpened2PosX, inStageCentreX, min(1.0f, playbackFrac));
			const float rPosX = Interpolate(m_bracketROpened2PosX, inStageCentreX, min(1.0f, playbackFrac));

			CRY_DEBUG_LOG(jim, "CHUDNotificationMessageWithBrackets::UpdateFlashBrackets() curFrame=%d; interpolated an lPosX=%f; rPosX=%f from playbackFrac=%f", m_rootCurFrame, lPosX, rPosX, playbackFrac);

			SetMovieClipPosX(m_voBracketL, lPosX);
			SetMovieClipPosX(m_voBracketR, rPosX);

			if (playbackFrac >= 1.0f)
			{
				SetState(eState_PlayingBracketsFinished);
				m_voBracketL->SetVisible(false);
				m_voBracketR->SetVisible(false);
			}

			m_bracketsAnimatingTime = bracketsAnimatingTime;
			break;
		}
	}
}

bool CHUDNotificationMessageWithBrackets::SetState(EState newState)
{
	bool haveSetState=false;

	if (newState != m_curState)
	{
		CryLog("CHUDNotificationMessageWithBrackets::SetState :: Setting state from %d to %d", m_curState, newState);

		switch(newState)
		{
			case eState_PlayingBracketsPaused:
				m_pauseTimer=m_timeToHoldInPausedState;
				break;
		}

		m_curState = newState;
		haveSetState=true;
	}

	return haveSetState;
}
