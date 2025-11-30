#include "StdAfx.h"
#include "HUD_Notify_FanfarePerkMessage.h"

#include "HUD/HUD.h"
#include "HUD/HUDDefines.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDUtils.h"

#include "IFlashPlayer.h"
#include "Utility/CryDebugLog.h"
#include "Utility/CryWatch.h"

///////////////////////////////////////////////////////////////////////////

#define PERK_START_FRAME 1
#define PERK_BRACKETS_STOPPED_OPENING_FRAME	15
#define PERK_BRACKETS_START_CLOSING_FRAME		15
#define PERK_BRACKETS_STOPPED_CLOSING_FRAME	30
#define PERK_BRACKETS_OPEN_TO_CLOSE_PIVOT		32
//#define SIMPLE_SCORE_END_FRAME 50

///////////////////////////////////////////////////////////////////////////

CHUD_Notify_FanfarePerkMessage::CHUD_Notify_FanfarePerkMessage()
	: m_messageWidth(0.f)
	, m_fullWidth(0.f)
	, m_stageCentreX(0.f)
	, m_titlePos(0.f)
	, m_icon1Pos(0.f)
	, m_voRootClip(NULL)
	, m_voTitleAnim(NULL)
	, m_voTitleText(NULL)
	, m_voSubTitle(NULL)
	, m_voSubTitleText(NULL)
	, m_voIcon1Anim(NULL)
	, m_voIcon1(NULL)
	, m_voIcon2(NULL)
	, m_voWidthClip(NULL)
{

}

void CHUD_Notify_FanfarePerkMessage::Init(IHUDAsset* pAsset, const char* root)
{
	m_pAsset = pAsset;

	HUD_FLASHVAROBJ_REG( pAsset, "HUD_BonusPopup", m_voRootClip );
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_BonusPopup.Title_anim", m_voTitleAnim );
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_BonusPopup.Title_anim.Title.Text", m_voTitleText );
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_BonusPopup.SubTitle", m_voSubTitle );
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_BonusPopup.SubTitle.Text", m_voSubTitleText );
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_BonusPopup.Icon_anim", m_voIcon1Anim);
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_BonusPopup.Icon_anim.Icon1", m_voIcon1);
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_BonusPopup.Icon2", m_voIcon2);
	
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_BonusPopup.Bracket_L", m_voBracketL);
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_BonusPopup.Bracket_R", m_voBracketR);
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_BonusPopup.width", m_voWidthClip);

	m_voBracketL->SetVisible(false);
	m_voBracketR->SetVisible(false);

	m_fullWidth = CHUDUtils::GetMCWidth(m_voWidthClip);
	m_stageCentreX = m_fullWidth * 0.5f;

	InitBracketFrameTimings(m_voRootClip);

	const char* msg = CHUDUtils::LocalizeString("@ui_score_notify_support_bonus");
	m_voSubTitleText->SetText(msg);
}

void CHUD_Notify_FanfarePerkMessage::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE( m_voRootClip );
	HUD_FLASHOBJ_SAFERELEASE( m_voTitleAnim );
	HUD_FLASHOBJ_SAFERELEASE( m_voTitleText );
	HUD_FLASHOBJ_SAFERELEASE( m_voSubTitle );
	HUD_FLASHOBJ_SAFERELEASE( m_voSubTitleText );
	HUD_FLASHOBJ_SAFERELEASE( m_voIcon1Anim );
	HUD_FLASHOBJ_SAFERELEASE( m_voIcon1 );
	HUD_FLASHOBJ_SAFERELEASE( m_voIcon2 );
	HUD_FLASHOBJ_SAFERELEASE( m_voBracketL);
	HUD_FLASHOBJ_SAFERELEASE( m_voBracketR);
	HUD_FLASHOBJ_SAFERELEASE( m_voWidthClip);
}

void CHUD_Notify_FanfarePerkMessage::StartShow()
{
	SetState(eState_PlayingBracketsOpening1);
}

bool CHUD_Notify_FanfarePerkMessage::SetState(EState newState)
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
		m_rootCurFrame = PERK_START_FRAME ;

		m_voRootClip->GotoAndStop(m_rootCurFrame);
		m_voTitleAnim->GotoAndStop(m_rootCurFrame);
		m_voIcon1Anim->GotoAndStop(m_rootCurFrame);

		m_voBracketL->SetVisible(true);
		m_voBracketR->SetVisible(true);
		//SetMovieClipPosX(m_voBracketL, m_stageCentreX);
		//SetMovieClipPosX(m_voBracketR, m_stageCentreX);
		SetMovieClipPosX(m_voBracketL, m_bracketLOpened2PosX);
		SetMovieClipPosX(m_voBracketR, m_bracketROpened2PosX);

		m_bracketsAnimatingTime = 0.f;

		SetVisible(true);
		break;
	case eState_Done :
		SetVisible(false);
		break;
	}

	return haveSetState;
}

bool CHUD_Notify_FanfarePerkMessage::UpdateFlash(const int numFrames, const float dt)
{
	bool stillPlaying=true;

	if (numFrames > 0)
	{
		stillPlaying = UpdateRootFrame(numFrames, dt);

		m_voRootClip->GotoAndStop(m_rootCurFrame);
		m_voTitleAnim->GotoAndStop(m_rootCurFrame);
		m_voIcon1Anim->GotoAndStop(m_rootCurFrame);
	}

	//UpdateFlashBrackets(m_stageCentreX, dt);

	return stillPlaying; // still on screen
}

void CHUD_Notify_FanfarePerkMessage::Update()
{
	NOTIFYDEBUGWATCH("fanfare perk: state=%d; m_rootCurFrame=%d; totalFrames=%d; asset->GetVisible=%d", m_curState, m_rootCurFrame, m_totalFrames, m_pAsset->GetVisible());
}

void CHUD_Notify_FanfarePerkMessage::SetData( const EPerks inPerkId, const int tier )
{
	const SPerkData* pPerkData = CPerkManager::GetInstance()->GetPerkData(inPerkId);
	if( pPerkData != NULL && !pPerkData->IsDefault() )
	{
		CRY_ASSERT_MESSAGE(pPerkData->m_validity == ePerkValid_Rewards, "SetData() trying to setup a perk thats not a reward perk!");
		if ( pPerkData->m_validity == ePerkValid_Rewards )
		{
			const char* perkDisplayName = pPerkData->GetShowOnScreenName();
			const char* perkIDName = pPerkData->GetIDName();

			m_voRootClip->GotoAndStop(1);		// ensure the clips are the right size
			m_voTitleAnim->GotoAndStop(1);
			m_voIcon1Anim->GotoAndStop(1);

			m_voTitleText->SetText(perkDisplayName);

			m_voRootClip->SetMember( "PerkName", perkIDName );	// sets the icon to use via frame label
			m_voRootClip->SetMember( "PerkTier", tier );			// sets the layer to use
			m_voIcon1Anim->SetMember( "PerkName", perkIDName );	// sets the icon to use via frame label
			m_voIcon1Anim->SetMember( "PerkTier", tier );			// sets the layer to use
			m_voIcon1->Invoke0("Update");
			m_voIcon2->Invoke0("Update");

			const float nameTextWidth = CHUDUtils::GetTextWidth(m_voTitleText);
			const float perkWidth = CHUDUtils::GetMCWidth(m_voIcon1);

			// message consists of
			// Icon + padding + message

			static const float paddingX = 25.0f;


			// will have to factor in any alignment shifts into the calculated width for the brackets
			m_messageWidth = nameTextWidth + perkWidth + paddingX;
			CRY_DEBUG_LOG(jim, "CHUD_Notify_FanfarePerkMessage::SetData() nameTextWidth=%f; perkWidth=%f; totalWidth=%f; from perk=%d and perkName=%s", nameTextWidth, perkWidth, m_messageWidth, inPerkId, perkDisplayName);

			float widthForBrackets = m_messageWidth + 40.0f;	// shunt out slightly for some of the taller rank icons
			float halfWidth = widthForBrackets * 0.5f;

			m_bracketLOpened2PosX = m_stageCentreX - halfWidth;
			m_bracketROpened2PosX = m_stageCentreX + halfWidth;

			const float subTitleTextWidth = CHUDUtils::GetTextWidth(m_voSubTitleText) * k_subTitleStartingScale;	// fix up the parent scaling not being factored in by this textwidth call
			float subTitleTextWidthForBrackets = subTitleTextWidth + 40.f;
			float halfSubtitleWidth = subTitleTextWidthForBrackets * 0.5f;

			m_bracketLOpened1PosX = m_stageCentreX - halfSubtitleWidth;
			m_bracketROpened1PosX = m_stageCentreX + halfSubtitleWidth;

			if (halfSubtitleWidth > halfWidth)
			{
				m_bracketLOpened2PosX = m_bracketLOpened1PosX;
				m_bracketROpened2PosX = m_bracketROpened1PosX;
			}


			CRY_DEBUG_LOG(jim, "CHUD_Notify_FanfarePerkMessage::SetData() subTitleTextWidth=%f", subTitleTextWidth);

			// disable before committing... get display info is slow
			SFlashDisplayInfo outDi;
			m_voIcon1Anim->GetDisplayInfo(outDi);
			float origIconX = outDi.GetX();
			m_voTitleAnim->GetDisplayInfo(outDi);
			float origTitleX = outDi.GetX();

			CRY_DEBUG_LOG(jim, "CHUD_Notify_FanfarePerkMessage::SetData() original x from DI: iconX=%f; titleX=%f", origIconX, origTitleX);
			
			// alignment - rank and message are both centre aligned
			float centreX = m_stageCentreX;
			float farLeft = centreX - (m_messageWidth * 0.5f);
			float iconPos = farLeft + perkWidth * 0.5f;
			float messageLeft = farLeft + perkWidth + paddingX;
			float messagePos = messageLeft + nameTextWidth * 0.5f;

			CRY_DEBUG_LOG(jim, "CHUD_Notify_FanfarePerkMessage::SetData() calculating alignment. centreX=%f; farLeft=%f; iconPos=%f; messageLeft=%f; messagePos=%f", 	centreX, farLeft, iconPos, messageLeft, messagePos);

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
			
		}
	}
}


