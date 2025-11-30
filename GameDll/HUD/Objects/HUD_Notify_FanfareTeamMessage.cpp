#include "StdAfx.h"
#include "HUD_Notify_FanfareTeamMessage.h"

#include "HUD/HUD.h"
#include "HUD/HUDDefines.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDUtils.h"

#include "IFlashPlayer.h"
#include "Utility/CryDebugLog.h"
#include "Utility/CryWatch.h"
#include "PlayerProgression.h"

///////////////////////////////////////////////////////////////////////////

#define RANK_MESSAGES_START_FRAME 1
#define RANK_MESSAGES_BRACKETS_STOPPED_OPENING_FRAME	15
#define RANK_MESSAGES_BRACKETS_START_CLOSING_FRAME		15
#define RANK_MESSAGES_BRACKETS_STOPPED_CLOSING_FRAME	30
#define RANK_MESSAGES_BRACKETS_OPEN_TO_CLOSE_PIVOT		32

//#define SIMPLE_SCORE_END_FRAME 50

///////////////////////////////////////////////////////////////////////////

CHUD_Notify_FanfareTeamMessage::CHUD_Notify_FanfareTeamMessage()
	: m_messageWidth(0.f)
	, m_fullWidth(0.f)
	, m_stageCentreX(0.f)
	, m_titlePos(0.f)
	, m_icon1Pos(0.f)
	, m_voRootClip(NULL)
	, m_voTitleAnim(NULL)
	, m_voTitleText(NULL)
	, m_voSubTitle(NULL)
	, m_voIcon1Anim(NULL)
	, m_voIcon1(NULL)
	, m_voIcon2(NULL)
	, m_voWidthClip(NULL)
	, m_showTeamName(false)
{

}

void CHUD_Notify_FanfareTeamMessage::Init(IHUDAsset* pAsset, const char* root)
{
	m_pAsset = pAsset;
	
	CryFixedStringT<64> pathString;


	HUD_FLASHVAROBJ_REG( pAsset, root, m_voRootClip );

	const char *pPath = pathString.Format("%s.Title_anim", root).c_str();
	HUD_FLASHVAROBJ_REG( pAsset, pPath, m_voTitleAnim );

	pPath = pathString.Format("%s.Title_anim.Title.Text", root).c_str();
	HUD_FLASHVAROBJ_REG( pAsset, pPath, m_voTitleText );

	pPath = pathString.Format("%s.SubTitle.Text", root).c_str();
	HUD_FLASHVAROBJ_REG( pAsset, pPath, m_voSubTitle );

	pPath = pathString.Format("%s.Icon_anim", root).c_str();
	HUD_FLASHVAROBJ_REG( pAsset, pPath, m_voIcon1Anim);

	pPath = pathString.Format("%s.Icon_anim.Icon1", root).c_str();
	HUD_FLASHVAROBJ_REG( pAsset, pPath, m_voIcon1);

	pPath = pathString.Format("%s.Icon2", root).c_str();
	HUD_FLASHVAROBJ_REG( pAsset, pPath, m_voIcon2);


	pPath = pathString.Format("%s.Bracket_L", root).c_str();
	HUD_FLASHVAROBJ_REG( pAsset, pPath, m_voBracketL);

	pPath = pathString.Format("%s.Bracket_R", root).c_str();
	HUD_FLASHVAROBJ_REG( pAsset, pPath, m_voBracketR);

	pPath = pathString.Format("%s.width", root).c_str();
	HUD_FLASHVAROBJ_REG( pAsset, pPath, m_voWidthClip);


	m_voBracketL->SetVisible(false);
	m_voBracketR->SetVisible(false);

	m_fullWidth = CHUDUtils::GetMCWidth(m_voWidthClip);
	m_stageCentreX = m_fullWidth * 0.5f;


	InitBracketFrameTimings(m_voRootClip);

}

void CHUD_Notify_FanfareTeamMessage::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE( m_voRootClip );
	HUD_FLASHOBJ_SAFERELEASE( m_voTitleAnim );
	HUD_FLASHOBJ_SAFERELEASE( m_voTitleText );
	HUD_FLASHOBJ_SAFERELEASE( m_voSubTitle );
	HUD_FLASHOBJ_SAFERELEASE( m_voIcon1Anim );
	HUD_FLASHOBJ_SAFERELEASE( m_voIcon1 );
	HUD_FLASHOBJ_SAFERELEASE( m_voIcon2 );
	HUD_FLASHOBJ_SAFERELEASE( m_voBracketL);
	HUD_FLASHOBJ_SAFERELEASE( m_voBracketR);
	HUD_FLASHOBJ_SAFERELEASE( m_voWidthClip);
}

void CHUD_Notify_FanfareTeamMessage::StartShow()
{
	if (m_showTeamName)
	{
		SetState(eState_PlayingBracketsOpening1);
	}
	else
	{
		SetState(eState_PlayingBracketsOpeningOnceOnly);
	}
}


bool CHUD_Notify_FanfareTeamMessage::SetState(EState newState)
{
	bool haveSetState = inherited::SetState(newState);

	if (!haveSetState)
	{
		return haveSetState;
	}

	switch( newState )
	{
	case eState_PlayingBracketsOpening1 :
	case eState_PlayingBracketsOpeningOnceOnly :
		// init anim
		if (m_showTeamName)
		{
			m_rootCurFrame = RANK_MESSAGES_START_FRAME ;
		}
		else
		{
			m_rootCurFrame = m_bracketsOpening2StartFrame;
		}


		m_voRootClip->GotoAndStop(m_rootCurFrame);
		m_voTitleAnim->GotoAndStop(m_rootCurFrame);
		m_voIcon1Anim->GotoAndStop(m_rootCurFrame);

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

bool CHUD_Notify_FanfareTeamMessage::UpdateFlash(const int numFrames, const float dt)
{
	bool stillPlaying=true;

	if (numFrames > 0)
	{
		stillPlaying = UpdateRootFrame(numFrames, dt);

		m_voRootClip->GotoAndStop(m_rootCurFrame);
		m_voTitleAnim->GotoAndStop(m_rootCurFrame);
		m_voIcon1Anim->GotoAndStop(m_rootCurFrame);
	}

	UpdateFlashBrackets(m_stageCentreX, dt);

	return stillPlaying; // still on screen
}

void CHUD_Notify_FanfareTeamMessage::ForceFlashToFrame(const int frameNum)
{
	m_voRootClip->GotoAndStop(frameNum);
	m_voTitleAnim->GotoAndStop(frameNum);
	m_voIcon1Anim->GotoAndStop(frameNum);
}

void CHUD_Notify_FanfareTeamMessage::Update()
{
	NOTIFYDEBUGWATCH("fanfare rank: state=%d; m_rootCurFrame=%d; totalFrames=%d; asset->GetVisible=%d; pauseTimer=%.2f", m_curState, m_rootCurFrame, m_totalFrames, m_pAsset->GetVisible(), m_pauseTimer);
}

void CHUD_Notify_FanfareTeamMessage::SetData( const char *inMessage, const int inTeam, const bool bShowTeamName, const bool bShowTeamIcon, const char* customHeader, float timeToHoldPause )
{
	m_showTeamName = bShowTeamName;
	m_timeToHoldInPausedState = timeToHoldPause;

	m_voRootClip->GotoAndStop(1);
	m_voTitleAnim->GotoAndStop(1);
	m_voIcon1Anim->GotoAndStop(1);
	
	m_voTitleText->SetTextHTML(inMessage);

	const char *teamName=NULL;
	int teamFrameNum=0;

	switch (inTeam)
	{
		case 1:			// marines
			if (bShowTeamName)
			{
				teamName = customHeader != NULL ? customHeader : "@ui_hud_team_1";
			}
			teamFrameNum = 2;
			break;
		case 2:			// cell
			if (bShowTeamName)
			{
				teamName = customHeader != NULL ? customHeader : "@ui_hud_team_2";
			}
			teamFrameNum = 1;
			break;
		case 0:			//free-for-all
			teamName = customHeader;
		break;
	}

	if (teamFrameNum != 0)
	{
		if (CGameRules * pGameRules = g_pGame->GetGameRules())
		{
			if (pGameRules->GetGameMode() == eGM_Gladiator)
			{
				teamFrameNum += 2;
			}
		}
	}

	m_voIcon1->GotoAndStop(teamFrameNum);
	m_voIcon2->GotoAndStop(teamFrameNum);

	const char* msg = teamName ? CHUDUtils::LocalizeString(teamName) : " ";
	m_voSubTitle->SetText(msg);

	const float nameTextWidth = CHUDUtils::GetTextWidth(m_voTitleText);
	const float teamIconWidth = bShowTeamIcon ? CHUDUtils::GetMCWidth(m_voIcon1) : 0.0f;

	// message consists of
	// Icon + padding + message

	const float paddingX = bShowTeamIcon ? 25.0f : 0.0f;


	// will have to factor in any alignment shifts into the calculated width for the brackets
	m_messageWidth = nameTextWidth + teamIconWidth + paddingX;
	CRY_DEBUG_LOG(jim, "CHUD_Notify_FanfareTeamMessage::SetData() nameTextWidth=%f; teamIconWidth=%f; totalWidth=%f; from inMessage=%s and inTeam=%d", nameTextWidth, teamIconWidth, m_messageWidth, inMessage, inTeam);

	static const float dXPerFrame=1.f/36.f;

	float widthForBrackets = m_messageWidth + 40.0f;	// shunt out slightly for some of the taller rank icons
	float halfWidth = widthForBrackets * 0.5f;

	m_bracketLOpened2PosX = m_stageCentreX - halfWidth;
	m_bracketROpened2PosX = m_stageCentreX + halfWidth;

	const float subTitleTextWidth = CHUDUtils::GetTextWidth(m_voSubTitle) * k_subTitleStartingScale;	// fix up the parent scaling not being factored in by this textwidth call
	float subTitleTextWidthForBrackets = subTitleTextWidth + 40.f;
	float halfSubtitleWidth = subTitleTextWidthForBrackets * 0.5f;

	m_bracketLOpened1PosX = m_stageCentreX - halfSubtitleWidth;
	m_bracketROpened1PosX = m_stageCentreX + halfSubtitleWidth;

	if (!bShowTeamName)
	{
		m_bracketLOpened1PosX = m_bracketLOpened2PosX;
		m_bracketROpened1PosX = m_bracketROpened2PosX;
	}

	if (CDLU(jim))
	{
		// disable before committing... get display info is slow
		SFlashDisplayInfo outDi;
		m_voIcon1Anim->GetDisplayInfo(outDi);
		float origIconX = outDi.GetX();
		m_voTitleAnim->GetDisplayInfo(outDi);
		float origTitleX = outDi.GetX();

		CRY_DEBUG_LOG(jim, "CHUD_Notify_FanfareTeamMessage::SetData() original x from DI: iconX=%f; titleX=%f", origIconX, origTitleX);
	}
	
	// alignment - rank and message are both centre aligned
	float centreX = m_stageCentreX; 
	float farLeft = centreX - (m_messageWidth * 0.5f);
	float iconPos = farLeft + teamIconWidth * 0.5f;
	float messageLeft = farLeft + teamIconWidth + paddingX;
	float messagePos = messageLeft + nameTextWidth * 0.5f;

	CRY_DEBUG_LOG(jim, "CHUD_Notify_FanfareTeamMessage::SetData() calculating alignment. centreX=%f; farLeft=%f; iconPos=%f; messageLeft=%f; messagePos=%f", 	centreX, farLeft, iconPos, messageLeft, messagePos);

	//iconPos = 170.f;
	//messagePos = 305.f;

	m_icon1Pos = iconPos;
	m_titlePos = messagePos;

	SFlashDisplayInfo rankDi;
	rankDi.SetX(iconPos);
	m_voIcon1Anim->SetDisplayInfo(rankDi);

	SFlashDisplayInfo messageDi;
	messageDi.SetX(messagePos);
	//messageDi.SetAlpha(100.f);
	m_voTitleAnim->SetDisplayInfo(messageDi);

	m_voIcon1->SetVisible(bShowTeamIcon);
	m_voIcon2->SetVisible(bShowTeamIcon);
	m_voIcon1Anim->SetVisible(bShowTeamIcon);
}

