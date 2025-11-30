#include "StdAfx.h"
#include "HUD_NotifyBigMessage.h"

#include "HUD/HUD.h"
#include "HUD/HUDDefines.h"
#include "HUD/HUDUtils.h"
#include "HUD/IHUDAsset.h"
#include "Utility/CryDebugLog.h"

#include "IFlashPlayer.h"

///////////////////////////////////////////////////////////////////////////

#define BIG_MESSAGE_START_FRAME 1
#define BIG_MESSAGE_END_FRAME 100
#define BIG_MESSAGE_INV_MAX_WIDTH 1.0f/565.0f /*compiler _should_ optimise div out*/
#define BIG_MESSAGE_BRACKETS_STOPPED_OPENING_FRAME	15
#define BIG_MESSAGE_BRACKETS_START_CLOSING_FRAME		15
#define BIG_MESSAGE_BRACKETS_STOPPED_CLOSING_FRAME	30
#define BIG_MESSAGE_BRACKETS_OPEN_TO_CLOSE_PIVOT		32

///////////////////////////////////////////////////////////////////////////

CHUD_Notify_BigMessage::CHUD_Notify_BigMessage()
: m_messageWidth(0.f)
, m_fullWidth(0.f)
, m_stageCentreX(0.f)
, m_titlePos(0.f)
, m_voRootClip(NULL)
, m_voTitleAnim(NULL)
, m_voTitleText(NULL)
, m_voSubTitleText(NULL)
, m_voWidthClip(NULL)
{

}

void CHUD_Notify_BigMessage::Init(IHUDAsset* pAsset, const char* root)
{
	m_pAsset = pAsset;

	HUD_FLASHVAROBJ_REG( pAsset, "_root", m_voRootClip );
	HUD_FLASHVAROBJ_REG( pAsset, "_root.Title_anim", m_voTitleAnim );
	HUD_FLASHVAROBJ_REG( pAsset, "_root.Title_anim.Title.Text", m_voTitleText );
	HUD_FLASHVAROBJ_REG( pAsset, "_root.Title_anim.SubTitle.Text", m_voSubTitleText );

	HUD_FLASHVAROBJ_REG( pAsset, "_root.Bracket_L", m_voBracketL);
	HUD_FLASHVAROBJ_REG( pAsset, "_root.Bracket_R", m_voBracketR);
	HUD_FLASHVAROBJ_REG( pAsset, "_root.width", m_voWidthClip);
	
	m_voBracketL->SetVisible(false);
	m_voBracketR->SetVisible(false);

	m_fullWidth = CHUDUtils::GetMCWidth(m_voWidthClip);
	m_stageCentreX = m_fullWidth * 0.5f;

	InitBracketFrameTimings(m_voRootClip);
}

void CHUD_Notify_BigMessage::PreDelete()
{
	// Release flash
	HUD_FLASHOBJ_SAFERELEASE( m_voRootClip );
	HUD_FLASHOBJ_SAFERELEASE( m_voTitleAnim );
	HUD_FLASHOBJ_SAFERELEASE( m_voTitleText );
	HUD_FLASHOBJ_SAFERELEASE( m_voSubTitleText );
	HUD_FLASHOBJ_SAFERELEASE( m_voBracketL);
	HUD_FLASHOBJ_SAFERELEASE( m_voBracketR);
	HUD_FLASHOBJ_SAFERELEASE( m_voWidthClip);
}

void CHUD_Notify_BigMessage::StartShow()
{
	SetState(eState_PlayingBracketsOpening1);
}

bool CHUD_Notify_BigMessage::SetState(EState newState)
{
	bool haveSetState = inherited::SetState(newState);

	if (!haveSetState)
	{
		return haveSetState;
	}

	switch( newState )
	{
	case eState_PlayingBracketsOpening1 :
		// init anim
		m_rootCurFrame = BIG_MESSAGE_START_FRAME;

		m_voRootClip->GotoAndStop(m_rootCurFrame);
		m_voTitleAnim->GotoAndStop(m_rootCurFrame);

		m_voBracketL->SetVisible(true);
		m_voBracketR->SetVisible(true);
		SetMovieClipPosX(m_voBracketL, m_stageCentreX);
		SetMovieClipPosX(m_voBracketR, m_stageCentreX);
		m_bracketsAnimatingTime = 0.f;

		SetVisible(true);
		break;
	case eState_Done :
		SetVisible(false);
		break;
	}

	return haveSetState;
}

bool CHUD_Notify_BigMessage::UpdateFlash(const int numFrames, const float dt)
{
	bool stillPlaying=true;

	if (numFrames > 0)
	{
		stillPlaying = UpdateRootFrame(numFrames, dt);

		m_voRootClip->GotoAndStop(m_rootCurFrame);
		m_voTitleAnim->GotoAndStop(m_rootCurFrame);
	}

	UpdateFlashBrackets(m_stageCentreX, dt);

	return stillPlaying; // still on screen
}

void CHUD_Notify_BigMessage::Update()
{
	NOTIFYDEBUGWATCH("big message: state=%d; asset->GetVisible=%d", m_curState, m_pAsset->GetVisible());
}

void CHUD_Notify_BigMessage::SetData(const char* subTitle, const char *title)
{
	m_voRootClip->GotoAndStop(1);
	m_voTitleAnim->GotoAndStop(1);

	// subTitle is optional - may have to set something for empty string to ensure its hidden (set space)
	m_voTitleText->SetText(title);
	m_voSubTitleText->SetText(subTitle);

	const float nameTextWidth = CHUDUtils::GetTextWidth(m_voTitleText);
	m_messageWidth = nameTextWidth;

	
	float widthForBrackets = m_messageWidth + 20.0f;	// shunt out slightly for some of the taller rank icons
	float halfWidth = widthForBrackets * 0.5f;

	m_bracketLOpened1PosX = m_bracketLOpened2PosX = m_stageCentreX - halfWidth;
	m_bracketROpened1PosX = m_bracketROpened2PosX = m_stageCentreX + halfWidth;

	// disable before committing... get display info is slow
	SFlashDisplayInfo outDi;
	//m_voIcon1Anim->GetDisplayInfo(outDi);
	//float origIconX = outDi.GetX();
	m_voTitleAnim->GetDisplayInfo(outDi);
	float origTitleX = outDi.GetX();

	CRY_DEBUG_LOG(jim, "CHUD_Notify_BigMessage::SetData() original x from DI: titleX=%f", origTitleX);
	
	// alignment - rank and message are both centre aligned
	float centreX = m_stageCentreX;
	float farLeft = centreX - (m_messageWidth * 0.5f);
	//float iconPos = farLeft + rankWidth * 0.5f;
	float messageLeft = farLeft; //+ rankWidth + paddingX;
	float messagePos = messageLeft + nameTextWidth * 0.5f;

	CRY_DEBUG_LOG(jim, "CHUD_Notify_BigMessage::SetData() calculating alignment. centreX=%f; farLeft=%f; messageLeft=%f; messagePos=%f", 	centreX, farLeft, messageLeft, messagePos);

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
