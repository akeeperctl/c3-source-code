#include "StdAfx.h"
#include "HUD_Notify_FanfareBannerMessage.h"

#include "HUD/HUD.h"
#include "HUD/HUDDefines.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDUtils.h"

#include "IFlashPlayer.h"
#include "Utility/CryDebugLog.h"
#include "Utility/CryWatch.h"

///////////////////////////////////////////////////////////////////////////

#define BANNER_START_FRAME 1
#define BANNER_BRACKETS_STOPPED_OPENING_FRAME	15
#define BANNER_BRACKETS_START_CLOSING_FRAME		15
#define BANNER_BRACKETS_STOPPED_CLOSING_FRAME	30
#define BANNER_BRACKETS_OPEN_TO_CLOSE_PIVOT		32
//#define SIMPLE_SCORE_END_FRAME 50

///////////////////////////////////////////////////////////////////////////

CHUD_Notify_FanfareBannerMessage::CHUD_Notify_FanfareBannerMessage()
	: m_messageWidth(0.f)
	, m_fullWidth(0.f)
	, m_stageCentreX(0.f)
	, m_titlePos(0.f)
	, m_voRootClip(NULL)
	, m_voTitleAnim(NULL)
	, m_voTitleText(NULL)
	, m_voWidthClip(NULL)
{

}

void CHUD_Notify_FanfareBannerMessage::Init(IHUDAsset* pAsset, const char* root)
{
	m_pAsset = pAsset;
	
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_BannerPopup", m_voRootClip );
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_BannerPopup.Title_anim", m_voTitleAnim );
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_BannerPopup.Title_anim.Title.Text", m_voTitleText );

	HUD_FLASHVAROBJ_REG( pAsset, "HUD_BannerPopup.Bracket_L", m_voBracketL);
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_BannerPopup.Bracket_R", m_voBracketR);
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_BannerPopup.width", m_voWidthClip);
	
	m_voBracketL->SetVisible(false);
	m_voBracketR->SetVisible(false);

	m_fullWidth = CHUDUtils::GetMCWidth(m_voWidthClip);
	m_stageCentreX = m_fullWidth * 0.5f;

	InitBracketFrameTimings(m_voRootClip);
}

void CHUD_Notify_FanfareBannerMessage::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE( m_voRootClip );
	HUD_FLASHOBJ_SAFERELEASE( m_voTitleAnim );
	HUD_FLASHOBJ_SAFERELEASE( m_voTitleText );
	HUD_FLASHOBJ_SAFERELEASE( m_voBracketL);
	HUD_FLASHOBJ_SAFERELEASE( m_voBracketR);
	HUD_FLASHOBJ_SAFERELEASE( m_voWidthClip);
}

void CHUD_Notify_FanfareBannerMessage::StartShow()
{
	SetState(eState_PlayingBracketsOpening1);
}

bool CHUD_Notify_FanfareBannerMessage::SetState(EState newState)
{
	bool haveSetState = inherited::SetState(newState);

	if (!haveSetState)
	{
		return haveSetState;
	}

	switch( newState )
	{
	case eState_PlayingBracketsOpening1 :
	{
		// init anim
		int frame = m_rootCurFrame = BANNER_START_FRAME ;

		m_voRootClip->GotoAndStop(frame);
		m_voTitleAnim->GotoAndStop(frame);

		m_voBracketL->SetVisible(true);
		m_voBracketR->SetVisible(true);
		//SetMovieClipPosX(m_voBracketL, m_stageCentreX);
		//SetMovieClipPosX(m_voBracketR, m_stageCentreX);
		SetMovieClipPosX(m_voBracketL, m_bracketLOpened2PosX);
		SetMovieClipPosX(m_voBracketR, m_bracketROpened2PosX);
		m_bracketsAnimatingTime = 0.f;

		SetVisible(true);
		break;
	}
	case eState_Done :
		SetVisible(false);
		break;
	}

	return haveSetState;
}

bool CHUD_Notify_FanfareBannerMessage::UpdateFlash(const int numFrames, const float dt)
{
	bool stillPlaying=true;

	if (numFrames > 0)
	{
		stillPlaying = UpdateRootFrame(numFrames, dt);

		m_voRootClip->GotoAndStop(m_rootCurFrame);
		m_voTitleAnim->GotoAndStop(m_rootCurFrame);
	}

	//UpdateFlashBrackets(m_stageCentreX, dt);
	//UpdateFlashBrackets(tempState, frame, m_stageCentreX, dt);

	return stillPlaying; // still on screen
}

void CHUD_Notify_FanfareBannerMessage::Update()
{
	NOTIFYDEBUGWATCH("fanfare banner: state=%d; m_rootCurFrame=%d; totalFrames=%d; asset->GetVisible=%d", m_curState, m_rootCurFrame, m_totalFrames, m_pAsset->GetVisible());
}

void CHUD_Notify_FanfareBannerMessage::SetData( const char* message )
{
	m_voRootClip->GotoAndStop(1);
	m_voTitleAnim->GotoAndStop(1);

	m_voTitleText->SetText(message);

	const float nameTextWidth = CHUDUtils::GetTextWidth(m_voTitleText);
	m_messageWidth = nameTextWidth;

	float widthForBrackets = m_messageWidth + 40.0f;	// shunt out slightly for some of the taller rank icons
	float halfWidth = widthForBrackets * 0.5f;

	// no subtitle so for now just put opening 1 and 2 at the same correct position
	m_bracketLOpened1PosX = m_bracketLOpened2PosX = m_stageCentreX - halfWidth;
	m_bracketROpened1PosX = m_bracketROpened2PosX = m_stageCentreX + halfWidth;



	// disable before committing... get display info is slow
	SFlashDisplayInfo outDi;
	//m_voIcon1Anim->GetDisplayInfo(outDi);
	//float origIconX = outDi.GetX();
	m_voTitleAnim->GetDisplayInfo(outDi);
	float origTitleX = outDi.GetX();

	CRY_DEBUG_LOG(jim, "CHUD_Notify_FanfareBannerMessage::SetData() original x from DI: titleX=%f", origTitleX);
	
	// alignment - rank and message are both centre aligned
	float centreX = m_stageCentreX;
	float farLeft = centreX - (m_messageWidth * 0.5f);
	//float iconPos = farLeft + rankWidth * 0.5f;
	float messageLeft = farLeft; //+ rankWidth + paddingX;
	float messagePos = messageLeft + nameTextWidth * 0.5f;

	CRY_DEBUG_LOG(jim, "CHUD_Notify_FanfareBannerMessage::SetData() calculating alignment. centreX=%f; farLeft=%f; messageLeft=%f; messagePos=%f", 	centreX, farLeft, messageLeft, messagePos);

	//iconPos = 170.f;
	//messagePos = 305.f;

	//m_icon1Pos = iconPos;
	m_titlePos = messagePos;

	//SFlashDisplayInfo rankDi;
	//rankDi.SetX(iconPos);
	//m_voIcon1Anim->SetDisplayInfo(rankDi);

	SFlashDisplayInfo messageDi;
	messageDi.SetX(messagePos);
	//messageDi.SetAlpha(100.f);
	m_voTitleAnim->SetDisplayInfo(messageDi);

}
