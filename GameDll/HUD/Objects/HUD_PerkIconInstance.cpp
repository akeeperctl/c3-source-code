#include "StdAfx.h"

#include "HUD_PerkIcons.h"
#include "HUD_PerkIconInstance.h"

#include "Player.h"
#include <IFlashPlayer.h>
#include "HUD/HUDDefines.h"
#include "HUD/HUD.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDCVars.h"
#include "Utility/CryDebugLog.h"
#include "FrontEnd/FlashFrontEnd.h"

////////////////////////////////////////////////////////////////////////////////////////////

#define HUD_PERK_FRAMES_TO_RECHARGE 100
#define HUD_PERK_FULLY_DRAINED_FRAME 15
#define HUD_PERK_TIME_TO_ANIMATE_OUT 1.5	

////////////////////////////////////////////////////////////////////////////////////////////

CHUD_PerkIcon::CHUD_PerkIcon( )
: m_voRoot(NULL)
, m_voPerkTypeText(NULL)
, m_voButton(NULL)
, m_voPCButton(NULL)
, m_voPerkNameText(NULL)
, m_voEffectPerk(NULL)
, m_voPerkLoader(NULL)
, m_voPerkLoaderEffect(NULL)
, m_voTimer(NULL)
, m_state(ePerkState_NotUsed)
, m_flags(ePerkIconFlag_none)
, m_associatedPerk(ePerk_Null)
, m_currentAlpha(100.f)
, m_timeRemainingTimer(0.f)
, m_currentFrame(0)
, m_totalFrames(0)
#if !HUD_PERKS_PLAY_IN_FLASH
,	m_outroFrame(0)
#endif
, m_curControlScheme(eControlScheme_NotSpecified)
, m_visible(false)
{
	// ...
}

void CHUD_PerkIcon::Init( IHUDAsset* pAsset, const char *flashRoot, const char* perkTypePrefix, const int perkIdx, TPerkIconFlags inFlags )
{
	m_pAsset = pAsset;
	m_id = perkIdx;
	m_flags = inFlags;

	CryFixedStringT<64> flashpath;
	flashpath.Format("%s.%s%d", flashRoot, perkTypePrefix, perkIdx);
	const char* path = flashpath.c_str();
	CryFixedStringT<64> fpath("");

	fpath.Format( "%s", path );
	HUD_FLASHVAROBJ_REG( pAsset, fpath.c_str(), m_voRoot );

	//if (m_flags & ePerkIconFlag_hasPerkType)
	//{
	//	fpath.Format( "%s.PerkType.Text", path);
	//	HUD_FLASHVAROBJ_REG( pAsset, fpath.c_str(), m_voPerkTypeText); 
	//	m_voPerkTypeText->SetText("Module");
		//m_voPerkTypeText->SetText("");	// disabled now that the text doesn't look nice
	//}

	if (m_flags & ePerkIconFlag_hasButton)
	{
		if (!m_voPerkTypeText)
		{
			fpath.Format( "%s.PerkType.Text", path);
			HUD_FLASHVAROBJ_REG( pAsset, fpath.c_str(), m_voPerkTypeText); 
		}


		CRY_TODO(12, 8, 2010, "MP-REVEAL hack - ControllerButtons and its flash doesn't support keyboard controls for PC at the moment");
		m_voPerkTypeText->SetText("Hold");	// hack for showing Hold Y to activate team perk
		fpath.Format("%s.launchperk", path);
		HUD_FLASHVAROBJ_REG(pAsset, fpath.c_str(), m_voButton);
		m_voButton->Invoke1("loadMovie", SFlashVarValue("Buttons.gfx"));
		m_controllerButtons.SetAsset(pAsset, fpath.c_str());	// will it be a problem that the movie is only loaded above. ie. may not have been loaded!!
		m_controllerButtons.SetActionButton("teamPerk", "player_mp");

		CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
		string inputName("");
		const SActionInput* pInputData = pFlashFrontEnd->GetInputDataFromAction("teamPerk", "player_mp", eControlScheme_KeyboardMouse);
		if (pInputData != NULL)
		{
			inputName = pInputData->input.c_str();
		}
		inputName.MakeUpper();
		fpath.Format("%s.pcinputholder.pcinput", path);
		HUD_FLASHVAROBJ_REG(pAsset, fpath.c_str(), m_voPCButton);
		m_voPCButton->SetText(inputName.c_str());
	}

	fpath.Format( "%s.Title.Text", path);
	HUD_FLASHVAROBJ_REG( pAsset, fpath.c_str(), m_voPerkNameText); 

	fpath.Format( "%s.Perk", path );
	HUD_FLASHVAROBJ_REG( pAsset, fpath.c_str(), m_voPerkLoader );

	if (m_flags & ePerkIconFlag_hasTimer)
	{
		fpath.Format( "%s.Title.TimerText", path);
		HUD_FLASHVAROBJ_REG( pAsset, fpath.c_str(), m_voTimer );
	}

	m_voPerkLoader->Invoke1( "loadMovie", SFlashVarValue("cw2_Perk_Icons.gfx") );
	//m_voPerkLoaderEffect->Invoke1( "loadMovie", SFlashVarValue("cw2_Perk_Icons.gfx") );

	OnSetPerkIcon( NULL, NULL, 0 );// hide the perk icon
	

	SFlashVarValue flashVarValue = SFlashVarValue::CreateUndefined();
	if (m_voRoot->GetMember("_totalframes", flashVarValue))
	{
		m_totalFrames = static_cast<int>(flashVarValue.GetDouble());
		CRY_DEBUG_LOG(jim, "CHUD_PerkIcon::Init() has found totalFrames=%d", m_totalFrames);
	}
	else
	{
		HUDWarning( "CHUD_PerkIcon::Init() has failed to find totalFrames. This should not happen!");
		CRY_DEBUG_LOG(jim, "CHUD_PerkIcon::Init() has failed to find totalFrames. This should not happen!");
	}

#if !HUD_PERKS_PLAY_IN_FLASH
	// Get outro frame
	GotoAndStop("outro");
	CRY_DEBUG_LOG(jim, "CHUD_PerkIcon::Init() has found outro frame to be %d", m_currentFrame);
	m_outroFrame = m_currentFrame;
	GotoAndStop(1);
#endif

}

void CHUD_PerkIcon::PreDelete( void )
{
	HUD_FLASHOBJ_SAFERELEASE( m_voRoot );
	HUD_FLASHOBJ_SAFERELEASE( m_voEffectPerk );
	HUD_FLASHOBJ_SAFERELEASE( m_voPerkTypeText );
	HUD_FLASHOBJ_SAFERELEASE( m_voButton );
	HUD_FLASHOBJ_SAFERELEASE( m_voPCButton );
	HUD_FLASHOBJ_SAFERELEASE( m_voPerkNameText );
	HUD_FLASHOBJ_SAFERELEASE( m_voPerkLoader );
	HUD_FLASHOBJ_SAFERELEASE( m_voPerkLoaderEffect );
	HUD_FLASHOBJ_SAFERELEASE( m_voTimer );
	m_controllerButtons.ClearAsset();
}

void CHUD_PerkIcon::Update(const float dt, int framesToIncrease)
{
	HUDPERKSDEBUGWATCH("PerkIcon: m_state=%d; m_currentFrame=%d; perk=%d", m_state, m_currentFrame, m_associatedPerk);

	switch (m_state)
	{
		case ePerkState_PlayingOutro:
			m_animatingOutTimer -= dt;
			if (m_animatingOutTimer <= 0.0f)
			{
				CRY_DEBUG_LOG(jim, "CHUD_PerkIcon::Update() in state ePerkState_PlayingOutro and animatingOut timer has expired. Now hiding completely");
				OnEnterState(ePerkState_NotUsed);
			}
			break;
	}

	if (framesToIncrease > 0 && m_state != ePerkState_NotUsed && m_state != ePerkState_StoppedAtOutroStart && m_state != ePerkState_FinishedPlaying)
	{
		m_currentFrame += framesToIncrease;

#if !HUD_PERKS_PLAY_IN_FLASH
		if (m_state == ePerkState_PlayingIntroToOutroStart)
		{
			if (m_currentFrame >= m_outroFrame)
			{
				m_currentFrame = m_outroFrame; // frame will be set entering state but just to be clear, clamping it here too
				OnEnterState(ePerkState_StoppedAtOutroStart);
			}
		}
#endif

		if (m_currentFrame >= m_totalFrames)
		{
			if (m_state == ePerkState_PlayingOutro)
			{
				OnEnterState(ePerkState_NotUsed);
			}
			else
			{
				OnEnterState(ePerkState_FinishedPlaying);
			}
		}

		GotoAndStop(m_currentFrame);
	}

		
	CRY_TODO(12, 8, 2010, "MP-REVEAL hack - ControllerButtons and its flash doesn't support keyboard controls for PC at the moment");
	if (m_flags & ePerkIconFlag_hasButton)
	{
		CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
		assert(pFlashFrontEnd);
		if (pFlashFrontEnd)
		{
			EControlScheme curControlScheme = pFlashFrontEnd->GetCurControlScheme();
			
			if (curControlScheme != m_curControlScheme)
			{
				// this flips all the time between keyboard and keyboardMouse. I have no idea why
				bool wasPC= (m_curControlScheme==eControlScheme_Keyboard || 
										 m_curControlScheme==eControlScheme_KeyboardMouse);
				bool isPC = (curControlScheme==eControlScheme_Keyboard || 
										 curControlScheme==eControlScheme_KeyboardMouse);
				bool doIt=false;

				if (wasPC != isPC || m_curControlScheme == eControlScheme_NotSpecified)
				{
					doIt=true;
				}

				m_curControlScheme = curControlScheme;

				if (doIt)
				{
					CRY_DEBUG_LOG(jim, "CHUD_PerkIcon::Update() has detected that we've changed control scheme. Need to patch up our button prompt");

					switch(m_curControlScheme)
					{
						case eControlScheme_PS3Controller:
						case eControlScheme_XBoxController:
							CRY_DEBUG_LOG(jim, "CHUD_PerkIcon::Update() we're using a controller. Add action button");
							//m_voPerkTypeText->SetText("Hold");	// hack for showing Hold Y to activate team perk
							assert(m_voButton);
							m_voButton->SetVisible(true);
							m_voPCButton->SetVisible(false);
							break;
						default:
							m_voButton->SetVisible(false);
							m_voPCButton->SetVisible(true);
							//m_voPerkTypeText->SetText("Hold 4");	// hack for showing Hold Y to activate team perk
							break;
					}
				}
			}
		}
	}

	if ((m_flags & ePerkIconFlag_hasTimer) && (m_timeRemainingTimer > 0.f))
	{
		m_timeRemainingTimer -= dt;
		CryFixedStringT<16> timerString;
		timerString.Format("%.0f", max(m_timeRemainingTimer, 0.f));
		m_voTimer->SetText(timerString.c_str());
	}
}


void CHUD_PerkIcon::Finished()
{
	if (m_flags & ePerkIconFlag_playAndWaitOnRemove)
	{
		if (m_state == ePerkState_PlayingIntroToOutroStart ||
	//		  m_state == ePerkState_PlayingEverything ||
				m_state == ePerkState_StoppedAtOutroStart)
		{
			CRY_DEBUG_LOG(jim, "CHUD_PerkIcon::Finished() has flag playAndWaitOnRemove - and we are displayed at the moment, going into animating out state");
			OnEnterState(ePerkState_PlayingOutro);
		}
		else
		{
			CRY_DEBUG_LOG(jim, "CHUD_PerkIcon::Finished() has flag playAndWaitOnRemove - but isn't displaying at the moment. so going straight to unused.");
			OnEnterState(ePerkState_NotUsed);	
		}
	}
	else
	{
		CRY_DEBUG_LOG(jim, "CHUD_PerkIcon::Finished() no special flag set - going into not used state");
		OnEnterState(ePerkState_NotUsed);	
	}
}

void CHUD_PerkIcon::OnSetPerkIcon( const char* perkDisplayName, const char *perkIDName, const int tier )
{
	
	CRY_DEBUG_LOG(jim, "CHUD_PerkIcon::OnSetPerkIcon() this=%p; perkDisplayName=%s; perkIDName=%s; tier=%d; associatedPerk=%d", this, perkDisplayName, perkIDName, tier, m_associatedPerk);
	
	if( perkDisplayName && perkIDName )
	{
		// is this localised?
		m_voPerkNameText->SetText(perkDisplayName);

		m_voRoot->SetMember( "PerkName", perkIDName );	// sets the icon to use via frame label
		m_voRoot->SetMember( "PerkTier", tier );			// sets the layer to use
		m_voPerkLoader->Invoke0("Update");
		//m_pAsset->Invoke( string().Format("PerkIcons.Perk%d.perkicons.perkLoader.Update", m_id ).c_str() );

		//m_voEffectPerk->SetMember( "PerkName", perkName );
		//m_voEffectPerk->SetMember( "PerkTier", tier );
		//m_voPerkLoaderEffect->Invoke0("Update");
		//m_pAsset->Invoke( string().Format("PerkIcons.Perk%d.perkiconsFilling.perkLoader.Update", m_id ).c_str() );

		if (m_flags & ePerkIconFlag_stopAtOutroStart)
		{
			OnEnterState( ePerkState_PlayingIntroToOutroStart );
		}
		else
		{
			OnEnterState( ePerkState_PlayingEverything );
		}

		//OnEnterState( ePIS_AnimatingIn );
	}
	else
	{
		Finished();
	}
}

void CHUD_PerkIcon::OnEnterState( const EIconState eState )
{
	CRY_DEBUG_LOG(jim, "CHUD_PerkIcon::OnEnterState() state=%d -> eState=%d; this=%p; associatedPerk=%d", m_state, eState, this, m_associatedPerk);

	switch( eState )
	{
		case ePerkState_PlayingIntroToOutroStart:
		case ePerkState_PlayingEverything:
			//OnNew();
			SetVisible(true);
			if (m_flags & ePerkIconFlag_playOnGettingPerk)
			{
				CRY_DEBUG_LOG(jim, "CHUD_PerkIcon::OnEnterState() AnimatingIn but we have playOnGettingPerk flag set so starting to play");
				// TODO - dont call gotoandplay if we're animating ourselves

#if HUD_PERKS_PLAY_IN_FLASH
				GotoAndPlay(1);
#else
				GotoAndStop(1);
#endif
				m_pAsset->Update(0.f);
			}
			break;
		case ePerkState_PlayingOutro:
#if HUD_PERKS_PLAY_IN_FLASH
			GotoAndPlay("outro");
#else
			GotoAndStop(m_outroFrame);
#endif
			m_pAsset->Update(0.f);
			m_animatingOutTimer = HUD_PERK_TIME_TO_ANIMATE_OUT;
			break;
		//case ePIS_Drained :
			//OnDrained();
			//break;
		//case ePIS_NewlyReady :
			//OnNewlyReady();
			//break;
		case ePerkState_NotUsed :
			SetVisible(false);
			break;
		default:
			break;
	}
	m_state = static_cast<TPerkState>( eState );
}

void CHUD_PerkIcon::SetPerk( const EPerks perkId )
{
	/*if( m_associatedPerk == perkId )
	{
		return;
	}*/

	m_associatedPerk = perkId;

	if( perkId == ePerk_Null )
	{
		Finished();
		return;
	}

	CActor* pLocalActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
	if( pLocalActor != NULL && pLocalActor->IsPlayer() )
	{
		CPlayer* pLocalPlayer = static_cast<CPlayer*>(pLocalActor);

		// sanity check
		assert( pLocalPlayer->IsPerkActive(perkId) );

		const SPerkData* pPerkData = CPerkManager::GetInstance()->GetPerkData(perkId);

		CBasePerk* pPerk = pLocalPlayer->GetPerkInstance(perkId);
		if( pPerk != NULL && pPerkData != NULL )
		{
			const string perkDisplayName = pPerkData->GetShowOnScreenName();
			const char* perkIDName = pPerkData->GetIDName();
			const int tier = pPerk->GetTier();
			OnSetPerkIcon( perkDisplayName.c_str(), perkIDName, tier );
		}
	}
}

void CHUD_PerkIcon::GotoAndStop( const int frameid )
{
	//CRY_DEBUG_LOG(jim, "CHUD_PerkIcon::GotoAndStop() frameid=%d; associatedPerk=%d", frameid, m_associatedPerk);
	m_currentFrame=frameid;
	m_voRoot->GotoAndStop( frameid );
}

void CHUD_PerkIcon::GotoAndStop(const char *frameName)
{
	CRY_DEBUG_LOG(jim, "CHUD_PerkIcon::GotoAndStop() frameName=%s; associatedPerk=%d", frameName, m_associatedPerk);
	m_voRoot->GotoAndStop( frameName );
	
	SFlashVarValue flashVarValue = SFlashVarValue::CreateUndefined();
	if (m_voRoot->GetMember("_currentFrame", flashVarValue))
	{
		m_currentFrame = static_cast<int>(flashVarValue.GetDouble());
		CRY_DEBUG_LOG(jim, "CHUD_PerkIcon::GotoAndStop() has gone to frameName=%s which the flash says is framenum=%d", frameName, m_currentFrame);
	}
	else
	{
		CRY_DEBUG_LOG(jim, "HUD_PerkIcon::GotoAndStop() has failed to find out the frame of our frameName=%s. This is fatal!", frameName);
		CRY_ASSERT_MESSAGE(0, string().Format("GotoAndStop() has failed to find out the frame of our frameName=%s; this is fatal!", frameName).c_str());
	}
}

void CHUD_PerkIcon::GotoAndPlay( const int frameid )
{
	CRY_DEBUG_LOG(jim, "CHUD_PerkIcon::GotoAndPlay() frameid=%d; associatedPerk=%d", frameid, m_associatedPerk);

#if !HUD_PERKS_PLAY_IN_FLASH
	CRY_ASSERT_MESSAGE(0, "HudPerkIcon::GotoAndPlay() is being called even though we are not playing animations in flash");
#endif

	m_voRoot->GotoAndPlay( frameid );
}

void CHUD_PerkIcon::GotoAndPlay( const char *frameName )
{
	CRY_DEBUG_LOG(jim, "CHUD_PerkIcon::GotoAndPlay() frameName=%s; associatedPerk=%d", frameName, m_associatedPerk);

#if !HUD_PERKS_PLAY_IN_FLASH
	CRY_DEBUG_LOG(jim, "HudPerkIcon::GotoAndPlay() is being called even though we are not playing animations in flash");
	CRY_ASSERT_MESSAGE(0, "HudPerkIcon::GotoAndPlay() is being called even though we are not playing animations in flash");
#endif

	m_voRoot->GotoAndPlay( frameName );
}

void CHUD_PerkIcon::SetVisible(bool visible)
{
	m_voRoot->SetVisible(visible);
	m_pAsset->SetVisible(visible);

	m_visible=visible;
}

void CHUD_PerkIcon::HandlePlayerSpawning()
{
	CRY_DEBUG_LOG(jim, "CHUD_PerkIcon::HandlePlayerSpawning() in state=%d", m_state);
	switch(m_state)
	{
		case ePerkState_PlayingOutro:
			CRY_DEBUG_LOG(jim, "CHUD_PerkIcon::HandlePlayerSpawning() has found ourselves in state animating out. On player spawning we just need to become unused as the transition from before death wont make sense");
			OnEnterState(ePerkState_NotUsed);
			break;
		case ePerkState_StoppedAtOutroStart:
			OnEnterState( ePerkState_PlayingIntroToOutroStart );
			break;
		case ePerkState_FinishedPlaying:
			if (m_flags & ePerkIconFlag_stopAtOutroStart)
			{
				OnEnterState( ePerkState_PlayingIntroToOutroStart );
			}
			else
			{
				OnEnterState( ePerkState_PlayingEverything );
			}
			break;
	}
}

void CHUD_PerkIcon::SetTimer( float timeRemaining )
{
	if (m_flags & ePerkIconFlag_hasTimer)
	{
		m_timeRemainingTimer = timeRemaining;
		if (timeRemaining > 0.f)
		{
			m_voTimer->SetVisible(true);
		}
		else
		{
			m_voTimer->SetVisible(false);
		}
	}
}
