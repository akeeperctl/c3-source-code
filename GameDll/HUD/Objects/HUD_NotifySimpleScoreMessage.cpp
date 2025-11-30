#include "StdAfx.h"
#include "HUD_NotifySimpleScoreMessage.h"

#include "HUD/HUD.h"
#include "HUD/HUDDefines.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDUtils.h"

#include "IFlashPlayer.h"
#include "Utility/CryDebugLog.h"
#include "Utility/CryWatch.h"

///////////////////////////////////////////////////////////////////////////

#define SIMPLE_SCORE_START_FRAME 1
#define SIMPLE_SCORE_BRACKETS_START_OPENING_FRAME		1
#define SIMPLE_SCORE_BRACKETS_STOPPED_OPENING_FRAME	15
#define SIMPLE_SCORE_BRACKETS_START_CLOSING_FRAME		15
#define SIMPLE_SCORE_BRACKETS_STOPPED_CLOSING_FRAME	30
#define SIMPLE_SCORE_BRACKETS_OPEN_TO_CLOSE_PIVOT		32
//#define SIMPLE_SCORE_END_FRAME 50

///////////////////////////////////////////////////////////////////////////

CHUD_Notify_SimpleScoreMessage::CHUD_Notify_SimpleScoreMessage()
: m_curState(eMS_Inactive) 
, m_rootCurFrame(1)
, m_totalFrames(0)
, m_bracketsCurFrame(1)
, m_bracketsPlayedOpeningTillFrame(0)
, m_messageWidth(0.f)
, m_fullWidth(0.f)
, m_titlePos(0.f)
, m_voScoreNotify_Simple(NULL)
, m_voScoreNotify_Simple_Score_Text(NULL)
, m_voScoreNotify_Simple_Title_Anim(NULL)
, m_voScoreNotify_Simple_Title_Text(NULL)
, m_voScoreNotify_Simple_BracketL(NULL)
, m_voScoreNotify_Simple_BracketR(NULL)
, m_voScoreNotify_Simple_BracketLAnim(NULL)
, m_voScoreNotify_Simple_BracketRAnim(NULL)
, m_voScoreNotify_Simple_WidthClip(NULL)
{

}

void CHUD_Notify_SimpleScoreMessage::Init(IHUDAsset* pAsset, const char* root)
{
	m_pAsset = pAsset;

	// Non player scores
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_ScoreNotify", m_voScoreNotify_Simple );
	//HUD_FLASHVAROBJ_REG( pAsset, "HUD_ScoreNotify.Points.Text", m_voScoreNotify_Simple_Score_Text );
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_ScoreNotify.Title_anim", m_voScoreNotify_Simple_Title_Anim );
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_ScoreNotify.Title_anim.Title.Text", m_voScoreNotify_Simple_Title_Text );

	HUD_FLASHVAROBJ_REG( pAsset, "HUD_ScoreNotify.Bracket_L", m_voScoreNotify_Simple_BracketL);
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_ScoreNotify.Bracket_R", m_voScoreNotify_Simple_BracketR);
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_ScoreNotify.Bracket_L.braces", m_voScoreNotify_Simple_BracketLAnim);
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_ScoreNotify.Bracket_R.braces", m_voScoreNotify_Simple_BracketRAnim);
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_ScoreNotify.width", m_voScoreNotify_Simple_WidthClip);

	// hack for removing brackets to see if we prefer it
	m_voScoreNotify_Simple_BracketL->SetVisible(false);
	m_voScoreNotify_Simple_BracketR->SetVisible(false);

	m_fullWidth = CHUDUtils::GetMCWidth(m_voScoreNotify_Simple_WidthClip);

	//m_voScoreNotify_Simple_Title_Text->SetVisible(false);

	m_voScoreNotify_Simple->GotoAndStop(SIMPLE_SCORE_START_FRAME);

	SFlashVarValue flashVarValue = SFlashVarValue::CreateUndefined();
	if (m_voScoreNotify_Simple->GetMember("_totalframes", flashVarValue))
	{
		m_totalFrames = static_cast<int>(flashVarValue.GetDouble());
		CRY_DEBUG_LOG(jim, "CHUD_Notify_SimpleScoreMessage::Init() has found  totalFrames=%d", m_totalFrames);
	}
	else
	{
		HUDWarning( "CHUD_Notify_SimpleScoreMessage::Init() has failed to find totalFrames. This should not happen!");
		CRY_DEBUG_LOG(jim, "CHUD_Notify_SimpleScoreMessage::Init() has failed to find totalFrames. This should not happen!");
	}
}

void CHUD_Notify_SimpleScoreMessage::PreDelete()
{
	// Release flash
	HUD_FLASHOBJ_SAFERELEASE( m_voScoreNotify_Simple );
	HUD_FLASHOBJ_SAFERELEASE( m_voScoreNotify_Simple_Score_Text );
	HUD_FLASHOBJ_SAFERELEASE( m_voScoreNotify_Simple_Title_Anim );
	HUD_FLASHOBJ_SAFERELEASE( m_voScoreNotify_Simple_Title_Text );
	HUD_FLASHOBJ_SAFERELEASE( m_voScoreNotify_Simple_BracketL );
	HUD_FLASHOBJ_SAFERELEASE( m_voScoreNotify_Simple_BracketR );
	HUD_FLASHOBJ_SAFERELEASE( m_voScoreNotify_Simple_BracketLAnim );
	HUD_FLASHOBJ_SAFERELEASE( m_voScoreNotify_Simple_BracketRAnim );
	HUD_FLASHOBJ_SAFERELEASE( m_voScoreNotify_Simple_WidthClip );
}

void CHUD_Notify_SimpleScoreMessage::StartShow()
{
	SetState(eMS_SimpleScoreMessageScoreInit);
}

void CHUD_Notify_SimpleScoreMessage::SetState(EHUDSimpleMessageState newState)
{
	if (newState == m_curState)
	{
		return;
	}

	EHUDSimpleMessageState prevState = m_curState;

	m_curState = newState;

	CryLog("CHUD_Notify_SimpleScoreMessage::SetState :: Setting state from %d to %d", prevState, newState);

	switch( newState )
	{
	case eMS_SimpleScoreMessageScoreInit :
		// init anim
		m_rootCurFrame = SIMPLE_SCORE_START_FRAME;
		m_bracketsCurFrame = SIMPLE_SCORE_BRACKETS_START_OPENING_FRAME;
		SetVisible(true);
		SetState(eMS_SimpleScoreMessageScorePlayingBracketsOpening);
		break;
	case eMS_Done :
		SetVisible(false);
		break;
	}

}

bool CHUD_Notify_SimpleScoreMessage::UpdateFlash(const int numFrames, const float dt)
{
	assert(m_curState==eMS_SimpleScoreMessageScorePlayingBracketsOpening || m_curState==eMS_SimpleScoreMessageScorePlayingBracketsPaused || m_curState==eMS_SimpleScoreMessageScorePlayingBracketsClosing);

	if (numFrames == 0)
	{
		return true;
	}

	bool stillOnScreen=true;

	m_rootCurFrame += numFrames;
	if( m_rootCurFrame>=m_totalFrames )
	{
		m_rootCurFrame = m_totalFrames;
		SetState(eMS_Done);
		stillOnScreen=false; // no longer on screen
	}

	/*
	switch(m_curState)
	{
		case eMS_SimpleScoreMessageScorePlayingBracketsOpening:
			m_bracketsCurFrame += numFrames;
			if (m_bracketsCurFrame >= m_bracketsPlayedOpeningTillFrame)
			{
				m_bracketsCurFrame = m_bracketsPlayedOpeningTillFrame;
				SetState(eMS_SimpleScoreMessageScorePlayingBracketsPaused);
			}
			m_voScoreNotify_Simple_Brackets->GotoAndStop(m_bracketsCurFrame);
			break;
		case eMS_SimpleScoreMessageScorePlayingBracketsPaused:
		{
			int framesTillFinished = m_totalFrames - m_rootCurFrame;
			if (framesTillFinished <= m_bracketsPlayedOpeningTillFrame)
			{
				SetState(eMS_SimpleScoreMessageScorePlayingBracketsClosing);
				m_bracketsCurFrame = SIMPLE_SCORE_BRACKETS_OPEN_TO_CLOSE_PIVOT - m_bracketsPlayedOpeningTillFrame;
					
				m_voScoreNotify_Simple_Brackets->GotoAndStop(m_bracketsCurFrame);
			}
			break;
		}
		case eMS_SimpleScoreMessageScorePlayingBracketsClosing:
			m_bracketsCurFrame += numFrames;
			
			m_voScoreNotify_Simple_Brackets->GotoAndStop(m_bracketsCurFrame);
			break;
	}
	*/

	m_voScoreNotify_Simple->GotoAndStop(m_rootCurFrame);
	m_voScoreNotify_Simple_Title_Anim->GotoAndStop(m_rootCurFrame);
	m_voScoreNotify_Simple_BracketLAnim->GotoAndStop(m_rootCurFrame);
	m_voScoreNotify_Simple_BracketRAnim->GotoAndStop(m_rootCurFrame);
	
	return stillOnScreen; 
}

void CHUD_Notify_SimpleScoreMessage::Update()
{
	NOTIFYDEBUGWATCH("simple score: state=%d; m_rootCurFrame=%d; totalFrames=%d; asset->GetVisible=%d", m_curState, m_rootCurFrame, m_totalFrames, m_pAsset->GetVisible());
}

void CHUD_Notify_SimpleScoreMessage::SetDataScoreMessage( SScoreMessage* scoreMessageData )
{
	// Get the score as string
	char sz_score[8];
	const int score = scoreMessageData->score;
	sprintf( sz_score, "%s%d", ( score==0 ? "" : ( score>0 ? "+" : "" ) ), score );

	// Set Score (Shown first)
	//m_voScoreNotify_Simple_Score_Text->SetText(sz_score);
	m_voScoreNotify_Simple_Title_Text->SetText(scoreMessageData->message.c_str());	

	const float nameTextWidth = CHUDUtils::GetTextWidth(m_voScoreNotify_Simple_Title_Text);

	// message consists of
	// Icon + padding + message

	static const float paddingX = 25.0f;

	// will have to factor in any alignment shifts into the calculated width for the brackets
	m_messageWidth = nameTextWidth;
	CRY_DEBUG_LOG(jim, "CHUD_Notify_SimpleScoreMessage::SetData() nameTextWidth=%f; totalWidth=%f; message=%s", nameTextWidth, m_messageWidth, scoreMessageData->message.c_str());

	float widthForBrackets = m_messageWidth + 40.0f;	// shunt out slightly for some of the taller rank icons
	float halfWidthForBrackets = widthForBrackets * 0.5f;

	// disable before committing... get display info is slow
	SFlashDisplayInfo outDi;
	//m_voIcon1Anim->GetDisplayInfo(outDi);
	//float origIconX = outDi.GetX();
	m_voScoreNotify_Simple_Title_Anim->GetDisplayInfo(outDi);
	float origTitleX = outDi.GetX();

	CRY_DEBUG_LOG(jim, "CHUD_Notify_SimpleScoreMessage::SetData() original x from DI: titleX=%f", origTitleX);
	
	// alignment - rank and message are both centre aligned
	float centreX = m_fullWidth * 0.5f;
	float farLeft = centreX - (m_messageWidth * 0.5f);
	//float iconPos = farLeft + rankWidth * 0.5f;
	float messageLeft = farLeft; //+ rankWidth + paddingX;
	float messagePos = messageLeft + nameTextWidth * 0.5f;

	CRY_DEBUG_LOG(jim, "CHUD_Notify_SimpleScoreMessage::SetData() calculating alignment. centreX=%f; farLeft=%f; messageLeft=%f; messagePos=%f", 	centreX, farLeft, messageLeft, messagePos);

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
	m_voScoreNotify_Simple_Title_Anim->SetDisplayInfo(messageDi);



	float bracketLPos = centreX - halfWidthForBrackets;
	float bracketRPos = centreX + halfWidthForBrackets;

	SFlashDisplayInfo bracketDi;
	bracketDi.SetX(bracketLPos);
	m_voScoreNotify_Simple_BracketL->SetDisplayInfo(bracketDi);

	bracketDi.SetX(bracketRPos);
	m_voScoreNotify_Simple_BracketR->SetDisplayInfo(bracketDi);

}

