#include "StdAfx.h"
#include "HUD_NotifySimplePoints.h"

#include "HUD/HUD.h"
#include "HUD/HUDDefines.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDUtils.h"

#include "IFlashPlayer.h"
#include "Utility/CryDebugLog.h"
#include "Utility/CryWatch.h"

///////////////////////////////////////////////////////////////////////////

#define SIMPLE_POINTS_START_FRAME 1

///////////////////////////////////////////////////////////////////////////

CHUD_Notify_SimplePoints::CHUD_Notify_SimplePoints()
: m_curState(eState_inactive) 
, m_rootCurFrame(1)
, m_totalFrames(0)
, m_currentPoints(0)
, m_pAsset(NULL)
, m_voRoot(NULL)
, m_voScoreText(NULL)
, m_isVisible(false)
{

}

void CHUD_Notify_SimplePoints::Init(IHUDAsset* pAsset, const char* root)
{
	m_pAsset = pAsset;

	// Non player scores
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_PointsPopup", m_voRoot );

	HUD_FLASHVAROBJ_REG( pAsset, "HUD_PointsPopup.Points.Text", m_voScoreText );


	//m_voScoreNotify_Simple_Title_Text->SetVisible(false);

	m_voRoot->GotoAndStop(SIMPLE_POINTS_START_FRAME);

	SFlashVarValue flashVarValue = SFlashVarValue::CreateUndefined();
	if (m_voRoot->GetMember("_totalframes", flashVarValue))
	{
		m_totalFrames = static_cast<int>(flashVarValue.GetDouble());
		CRY_DEBUG_LOG(jim, "CHUD_Notify_SimplePoints::Init() has found  totalFrames=%d", m_totalFrames);
	}
	else
	{
		HUDWarning( "CHUD_Notify_SimplePoints::Init() has failed to find totalFrames. This should not happen!");
		CRY_DEBUG_LOG(jim, "CHUD_Notify_SimplePoints::Init() has failed to find totalFrames. This should not happen!");
	}
}

void CHUD_Notify_SimplePoints::PreDelete()
{
	// Release flash
	HUD_FLASHOBJ_SAFERELEASE( m_voRoot );
	HUD_FLASHOBJ_SAFERELEASE( m_voScoreText );
}

void CHUD_Notify_SimplePoints::SetState(EState newState)
{
	if (newState == m_curState)
	{
		return;
	}

	EState prevState = m_curState;

	m_curState = newState;

	CryLog("CHUD_Notify_SimplePoints::SetState :: Setting state from %d to %d", prevState, newState);

	switch( newState )
	{
		case eState_startShowingScore :
			// init anim
			m_rootCurFrame = SIMPLE_POINTS_START_FRAME;
			SetVisible(true);
			SetState(eState_showingScore);
			break;
		case eState_done :
			SetVisible(false);
			break;
	}

}

bool CHUD_Notify_SimplePoints::UpdateFlash(const int numFrames, const float dt)
{
	if (numFrames == 0)
	{
		return true;
	}

	if (m_curState != eState_showingScore)
	{
		return false;
	}

	bool stillOnScreen=true;

	int curFrame = m_rootCurFrame + numFrames;
	if( curFrame>=m_totalFrames )
	{
		curFrame = m_totalFrames;
		SetState(eState_done);
		stillOnScreen=false; // no longer on screen
		m_currentPoints=0;
	}

	m_voRoot->GotoAndStop(curFrame);

	m_rootCurFrame = curFrame;

	return stillOnScreen; 
}

void CHUD_Notify_SimplePoints::Update()
{
	NOTIFYDEBUGWATCH("simple points: state=%d; m_rootCurFrame=%d; totalFrames=%d; currentPoints=%d; asset->GetVisible=%d", m_curState, m_rootCurFrame, m_totalFrames, m_currentPoints, m_pAsset->GetVisible());
}

void CHUD_Notify_SimplePoints::AddNewScoreToPoints( const int newScore )
{
	if (newScore > 0)	 // only show the new score if its non-zero
	{
		const int score = m_currentPoints = m_currentPoints + newScore;

		SetState(eState_startShowingScore);

		// Get the score as string
		char sz_score[8];
		sprintf( sz_score, "%s%d", ( score==0 ? "" : ( score>0 ? "+" : "" ) ), score );

		// Set Score (Shown first)
		m_voScoreText->SetText(sz_score);
	}
}