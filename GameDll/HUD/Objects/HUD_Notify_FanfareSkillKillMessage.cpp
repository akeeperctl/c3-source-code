#include "StdAfx.h"
#include "HUD_Notify_FanfareSkillKillMessage.h"

#include "HUD/HUD.h"
#include "HUD/HUDDefines.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDCVars.h"

#include "IFlashPlayer.h"
#include "Utility/CryDebugLog.h"
#include "Utility/CryWatch.h"

///////////////////////////////////////////////////////////////////////////

#define SKILL_KILL_START_FRAME 1
#define SKILL_KILL_BRACKETS_STOPPED_OPENING_FRAME	15
#define SKILL_KILL_BRACKETS_START_CLOSING_FRAME		15
#define SKILL_KILL_BRACKETS_STOPPED_CLOSING_FRAME	30
#define SKILL_KILL_BRACKETS_OPEN_TO_CLOSE_PIVOT		32
//#define SIMPLE_SCORE_END_FRAME 50

///////////////////////////////////////////////////////////////////////////

CHUD_Notify_FanfareSkillKillMessage::CHUD_Notify_FanfareSkillKillMessage()
	: m_messageWidth(0.f)
	, m_fullWidth(0.f)
	, m_stageCentreX(0.f)
	, m_titlePos(0.f)
	, m_voRootClip(NULL)
	, m_voTitleAnim(NULL)
	, m_voTitleText(NULL)
	, m_voSubTitle(NULL)
	, m_voTitle2Text(NULL)
	, m_voWidthClip(NULL)
{

}

void CHUD_Notify_FanfareSkillKillMessage::Init(IHUDAsset* pAsset, const char* root)
{
	m_pAsset = pAsset;
	
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_SkillKillPopup", m_voRootClip );
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_SkillKillPopup.Title_anim", m_voTitleAnim );
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_SkillKillPopup.Title_anim.Title.Text", m_voTitleText );
	//HUD_FLASHVAROBJ_REG( pAsset, "HUD_SkillKillPopup.SubTitle.Text", m_voSubTitle );
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_SkillKillPopup.SubTitle2.Text", m_voTitle2Text);

	HUD_FLASHVAROBJ_REG( pAsset, "HUD_SkillKillPopup.Bracket_L", m_voBracketL);
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_SkillKillPopup.Bracket_R", m_voBracketR);
	HUD_FLASHVAROBJ_REG( pAsset, "HUD_SkillKillPopup.width", m_voWidthClip);

	m_voBracketL->SetVisible(false);
	m_voBracketR->SetVisible(false);

	float width = CHUDUtils::GetMCWidth(m_voWidthClip);
	m_fullWidth = width;
	m_stageCentreX = width * 0.5f;

	InitBracketFrameTimings(m_voRootClip);

	//const char* msg = CHUDUtils::LocalizeString("@ui_score_notify_skill_kill");
	//m_voSubTitle->SetText(msg);
}

void CHUD_Notify_FanfareSkillKillMessage::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE( m_voRootClip );
	HUD_FLASHOBJ_SAFERELEASE( m_voTitleAnim );
	HUD_FLASHOBJ_SAFERELEASE( m_voTitleText );
	HUD_FLASHOBJ_SAFERELEASE( m_voSubTitle );
	HUD_FLASHOBJ_SAFERELEASE( m_voTitle2Text );
	HUD_FLASHOBJ_SAFERELEASE( m_voBracketL );
	HUD_FLASHOBJ_SAFERELEASE( m_voBracketR );
	HUD_FLASHOBJ_SAFERELEASE( m_voWidthClip );
}

void CHUD_Notify_FanfareSkillKillMessage::StartShow()
{
	SetState(eState_PlayingBracketsOpening1);
}

bool CHUD_Notify_FanfareSkillKillMessage::SetState(EState newState)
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
		int frame = m_rootCurFrame = SKILL_KILL_START_FRAME ;
		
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

bool CHUD_Notify_FanfareSkillKillMessage::UpdateFlash(const int numFrames, const float dt)
{
	bool stillPlaying=true;
	
	if (numFrames > 0)
	{
		stillPlaying = UpdateRootFrame(numFrames, dt);

		m_voRootClip->GotoAndStop(m_rootCurFrame);
		m_voTitleAnim->GotoAndStop(m_rootCurFrame);
		//m_voIcon1Anim->GotoAndStop(m_rootCurFrame);
	}

	//UpdateFlashBrackets(m_stageCentreX, dt);

	return stillPlaying; // still on screen
}

void CHUD_Notify_FanfareSkillKillMessage::Update()
{
	NOTIFYDEBUGWATCH("fanfare skill kill: state=%d; m_rootCurFrame=%d; totalFrames=%d; asset->GetVisible=%d", m_curState, m_rootCurFrame, m_totalFrames, m_pAsset->GetVisible());
}

void CHUD_Notify_FanfareSkillKillMessage::SetData( EPPType inType, const int inPoints, const bool supportBonus )
{
	m_type = inType;
	m_points = inPoints;

	CryFixedStringT<32> message;
	CryFixedStringT<32> pointsStr;
	CryFixedStringT<128> finalStr;

	switch( inType )
	{
		case EPP_TeamRadar: message.Format("@ui_xppoints_teamradar");											break;
		case EPP_MicrowaveBeam: message.Format("@ui_xppoints_microwavebeam");							break;
		case EPP_SuitBoost: message.Format("@ui_xppoints_suitboost");											break;
		case EPP_Swarmer: message.Format("@ui_xppoints_swarmer");													break;
		case EPP_EMPBlast: message.Format("@ui_xppoints_empblast");												break;
		case EPP_DogtagCollection: message.Format("@ui_xppoints_dogtags");								break;
		case EPP_Headshot: message.Format("@ui_xppoints_headshot");												break;
		case EPP_AirDeath: message.Format("@ui_xppoints_airdeath");												break;
		case EPP_MeleeTakedown: message.Format("@ui_xppoints_meleetakedown");							break;
		case EPP_BlindKill: message.Format("@ui_xppoints_blindkill");											break;
		case EPP_FirstBlood: message.Format("@ui_xppoints_firstblood");										break;
		case EPP_Rumbled: message.Format("@ui_xppoints_rumbled");													break;
		case EPP_NearDeathExperience: message.Format("@ui_xppoints_neardeathexperience");	break;
		case EPP_KillJoy:	message.Format("@ui_xppoints_killjoy");													break;
		case EPP_StealthKill: message.Format("@ui_xppoints_stealthkill");									break;
		case EPP_AlienGunship: message.Format("@ui_xppoints_gunship");										break;
		case EPP_Recovery: message.Format("@ui_xppoints_recovery");												break;
		case EPP_Retaliation: message.Format("@ui_xppoints_retaliation");									break;
		case EPP_DoubleKill: message.Format("@ui_xppoints_doublekill");										break;
		case EPP_TripleKill: message.Format("@ui_xppoints_triplekill");										break;
		case EPP_QuadKill: message.Format("@ui_xppoints_quadkill");												break;
		case EPP_QuinKill: message.Format("@ui_xppoints_quinkill");												break;
		case EPP_GotYourBack: message.Format("@ui_xppoints_gotyourback");									break;
		case EPP_Piercing: message.Format("@ui_xppoints_piercing");												break;
		case EPP_Guardian: message.Format("@ui_xppoints_guardian");												break;
		case EPP_Blinding: message.Format("@ui_xppoints_blinding");												break;
		case EPP_Flushed: message.Format("@ui_xppoints_flushed");													break;
		case EPP_DualWeapon: message.Format("@ui_xppoints_dualweapon");										break;
		case EPP_Intervention: message.Format("@ui_xppoints_intervention");								break;
		case EPP_BlindAssist: message.Format("@ui_xppoints_blind_assist");								break;
		case EPP_FlushedAssist: message.Format("@ui_xppoints_flushed_assist");						break;
		case EPP_DestroyAlienGunship: message.Format("@ui_xppoints_destroy_gunship");     break;	 	 
		case EPP_DestroyEnemyPinger: message.Format("@ui_xppoints_destroy_pinger");				break;	 	 
		case EPP_KickedCar: message.Format("@ui_xppoints_kickedcar");											break;
		case EPP_Incoming: message.Format("@ui_xppoints_incoming");												break;
		case EPP_Pang: message.Format("@ui_xppoints_pang");																break;
		case EPP_AntiAirSupport: message.Format("@ui_xppoints_antiairsupport");						break;
	}
	

	m_voRootClip->GotoAndStop(1);		// ensure the clips are the right size
	m_voTitleAnim->GotoAndStop(1);

	m_voTitleText->SetText(message.c_str());

	//const char* msg = supportBonus ? CHUDUtils::LocalizeString("@ui_score_notify_support_bonus") : CHUDUtils::LocalizeString("@ui_score_notify_skill_kill");
	//m_voSubTitle->SetText(msg);

	// localise and otherwise sculpt depending on the value of inPoints
	if (inPoints > 0)
	{
		pointsStr.Format("+%d", inPoints);
	}

	if (!supportBonus)
	{
		CryFixedStringT<64> messageDesc;
		messageDesc.Format("%s_desc", message.c_str());
		const char* desc = CHUDUtils::LocalizeString(messageDesc);
		finalStr.Format("%s %s", desc, pointsStr.c_str());
	}


	m_voTitle2Text->SetText(finalStr.c_str());

	const float nameTextWidth = CHUDUtils::GetTextWidth(m_voTitleText);


	// message consists of
	// Icon + padding + message

	static const float paddingX = 25.0f;

	// will have to factor in any alignment shifts into the calculated width for the brackets
	m_messageWidth = nameTextWidth;
	CRY_DEBUG_LOG(jim, "CHUD_Notify_FanfareSkillKillMessage::SetData() nameTextWidth=%f; totalWidth=%f; message=%s", nameTextWidth, m_messageWidth, message.c_str());
	
	float widthForBrackets = m_messageWidth + 40.0f;	// shunt out slightly for some of the taller rank icons
	float halfWidth = widthForBrackets * 0.5f;

	m_bracketLOpened2PosX = m_stageCentreX - halfWidth;
	m_bracketROpened2PosX = m_stageCentreX + halfWidth;

#if 0
	const float subTitleTextWidth = CHUDUtils::GetTextWidth(m_voSubTitle) * k_subTitleStartingScale;	// fix up the parent scaling not being factored in by this textwidth call
	float subTitleTextWidthForBrackets = subTitleTextWidth + 40.f;
	float halfSubtitleWidth = subTitleTextWidthForBrackets * 0.5f;

	m_bracketLOpened1PosX = m_stageCentreX - halfSubtitleWidth;
	m_bracketROpened1PosX = m_stageCentreX + halfSubtitleWidth;
#endif

	const float title2TextWidth = CHUDUtils::GetTextWidth(m_voTitle2Text);
	float title2TextWidthForBrackets = title2TextWidth + 40.f;
	float halfTitle2TextWidth = title2TextWidthForBrackets * 0.5f;

	m_bracketLOpened1PosX = m_stageCentreX - halfTitle2TextWidth;
	m_bracketROpened1PosX = m_stageCentreX + halfTitle2TextWidth;

	// hack to snap to the width needed
	if (halfTitle2TextWidth > halfWidth)
	{
		m_bracketLOpened2PosX = m_bracketLOpened1PosX;
		m_bracketROpened2PosX = m_bracketROpened1PosX;
	}

	// disable before committing... get display info is slow
	SFlashDisplayInfo outDi;
	//m_voIcon1Anim->GetDisplayInfo(outDi);
	//float origIconX = outDi.GetX();
	m_voTitleAnim->GetDisplayInfo(outDi);
	float origTitleX = outDi.GetX();

	CRY_DEBUG_LOG(jim, "CHUD_Notify_FanfareSkillKillMessage::SetData() original x from DI: titleX=%f", origTitleX);
	
	// alignment - rank and message are both centre aligned
	float centreX = m_stageCentreX;
	float farLeft = centreX - (m_messageWidth * 0.5f);
	//float iconPos = farLeft + rankWidth * 0.5f;
	float messageLeft = farLeft; //+ rankWidth + paddingX;
	float messagePos = messageLeft + nameTextWidth * 0.5f;

	CRY_DEBUG_LOG(jim, "CHUD_Notify_FanfareSkillKillMessage::SetData() calculating alignment. centreX=%f; farLeft=%f; messageLeft=%f; messagePos=%f", 	centreX, farLeft, messageLeft, messagePos);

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
