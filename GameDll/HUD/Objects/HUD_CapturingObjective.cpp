/****************************************************************************/
/* Capturing Objective Icon, for Crash-site Game mode, Frank Harrison, 2010	*/
/****************************************************************************/

#include "StdAfx.h"
#include "HUD_CapturingObjective.h"

#include "HUD/HUDCVars.h" 
#include "HUD/IHUDAsset.h"
#include "HUD/HUDUtils.h"

#include "GameRules.h"
#include "Utility/CryWatch.h"

#include "GameRulesModules/IGameRulesRoundsModule.h"

//////////////////////////////////////////////////////////////////////////

#if ENABLE_HUD_EXTRA_DEBUG
#include "Utility/CryWatch.h"
#define DEBUG_CAPTURING(...) { HUD_CRYDEBUGWATCH( hud_capturing_debug, "CAPTURING",  __VA_ARGS__); }
#else
#define DEBUG_CAPTURING(...) (0)
#endif

//////////////////////////////////////////////////////////////////////////

CHUD_CapturingObjective::CHUD_CapturingObjective()
: m_audioPlayerUnstable()
, m_pAsset(NULL)
, m_flashRoot(NULL)
, m_voNoContend(NULL)
, m_voContended(NULL)
, m_voUnstable(NULL)
, m_timeUntilExplodingEnds(0.0f)
, m_frameIncrement(0.0f)
, m_curFrame(0)
, m_audioContended(INVALID_AUDIOSIGNAL_ID)
, m_audioCaptured(INVALID_AUDIOSIGNAL_ID)
, m_owned(false)
, m_contention(false)
, m_exploding(false)
, m_animatingIn(false)
, m_animatingOut(false)
, m_animationInNeeded(false)
, m_animationOutNeeded(false)
{

}

CHUD_CapturingObjective::~CHUD_CapturingObjective()
{
	//m_audioPlayerUnstable.Stop();
}

void CHUD_CapturingObjective::Update(float frameTime)
{
	if( m_curFrame>0 )
	{
		if( m_animatingIn || m_animatingOut )
		{
			const float mult = 12.0f;
			const float totalFrameAdvance = m_frameIncrement + frameTime*mult;
			const float wholeFrames = floorf(totalFrameAdvance);
			const int curFrame = m_curFrame + static_cast<int>(wholeFrames); // LHS, ho hum
			m_frameIncrement = totalFrameAdvance - wholeFrames;
			if( curFrame != m_curFrame )
			{
				m_curFrame = curFrame;
			}

			CRY_ASSERT( !((m_animatingIn==true) && (m_animatingOut==true)) );
			if( m_animatingIn )
			{
				m_owned = true;
				if( m_curFrame>10 )
				{
					m_animatingIn = false;

					if( m_animationOutNeeded )
					{
						m_animatingIn = false;
						m_animatingOut = true;
						m_animationOutNeeded = false;
					}
					else
					{
						m_curFrame = 10;
					}
				}
			}else if( m_animatingOut )
			{
				if( m_curFrame>20 )
				{
					if( m_animationInNeeded )
					{
						m_animatingOut = false;
						m_animatingIn = true;
						m_curFrame = 1;
						m_animationInNeeded = false;
					}
					else
					{
						m_animatingOut = false;
						m_curFrame = 0;
						m_owned = false;
					}
				}
			}

			m_flashRoot->GotoAndStop(m_curFrame);
		}
	}

	if(m_exploding)
	{
		const float timeTilExplode = m_timeUntilExplodingEnds - frameTime;
		DEBUG_CAPTURING( "EXPLODING %.2fs", timeTilExplode );
		m_timeUntilExplodingEnds = timeTilExplode;
		if(timeTilExplode<0.0f)
		{
			SetVisibleState(false); // start outro
			m_exploding = false;
			//m_audioPlayerUnstable.Stop();
		}
	}

	DEBUG_CAPTURING( "Capture Objective : frame:%d, owned:%s, contented:%s, animatingIn:%s, animatingOut:%s, inRequest:%s, outRequest:%s", 
			m_curFrame, 
			(m_owned?"yes":"no"), 
			(m_contention?"yes":"no"), 
			(m_animatingIn?"yes":"no"), 
			(m_animatingOut?"yes":"no"), 
			(m_animationInNeeded?"yes":"no"), 
			(m_animationOutNeeded?"yes":"no") );

	GetFirstAsset()->Update(frameTime);
}

void CHUD_CapturingObjective::Draw(void)
{
	if( m_owned || m_contention )
	{
		GetFirstAsset()->Draw();
	}
}

void CHUD_CapturingObjective::OnHUDEvent(const SHUDEvent& event)
{
	switch( event.eventType )
	{
	case eHUDEvent_OnClientInOwnedSite :
		{
			bool isAttacking = true;

			CGameRules *pGameRules=g_pGame->GetGameRules();
			if( pGameRules != NULL && pGameRules->GetGameMode() == eGM_Assault )
			{
				EntityId clientId = g_pGame->GetIGameFramework()->GetClientActorId();
				int ownTeam = pGameRules->GetTeam( clientId );
				// If we haven't got a team (just joined or in spectator mode), default to 1 (since it's only used to determine which way round to show the scores)
				if (!ownTeam)		
				{
					ownTeam = 1;
				}

				CRY_ASSERT(ownTeam == 1 || ownTeam == 2);

				IGameRulesRoundsModule *pRoundsModule = pGameRules->GetRoundsModule();
				CRY_ASSERT(pRoundsModule);
				if (!pRoundsModule)
					return;

				int  attackingTeamId = pRoundsModule->GetPrimaryTeam();
				CRY_ASSERT(attackingTeamId > 0);

				isAttacking = (ownTeam == attackingTeamId);
			}

			SetWarning(false, false);

			if( isAttacking )
			{
				SetVisibleState(true);
				CAudioSignalPlayer::JustPlay(m_audioCaptured);
			}
		}
		break;

	case eHUDEvent_OnClientInContestedSite:
		SetWarning(true, false);
		SetVisibleState(true);
		CAudioSignalPlayer::JustPlay(m_audioContended);
		break;

	case eHUDEvent_OnClientLeftSite:
		SetWarning(false, false);
		SetVisibleState(false);
		break;

	case eHUDEvent_OnSiteAboutToExplode:
		SetWarning(false, true);
		SetVisibleState(true);
		m_exploding = true;
		m_timeUntilExplodingEnds = g_pGame->GetHUD()->GetCVars()->hud_capturing_timeToExplode;
		//m_audioPlayerUnstable.Play();
		break;

	default :
			CRY_ASSERT(0);
			break;
	}

}

void CHUD_CapturingObjective::SetVisibleState(const bool visible)
{
	if (visible)
	{
		m_animationOutNeeded = false;
		if( m_animatingOut )
		{
			m_animationInNeeded = true;
		}
		else
		{
			m_animatingIn = true;
			m_curFrame = 1;
		}
	}
	else
	{
		m_animationInNeeded = false;
		if( m_animatingIn )
		{
			m_animationOutNeeded = true;
		}
		else if( m_curFrame > 0 )  // only need to animate out if has previously animated in
		{
			m_animatingOut = true;
			m_curFrame = 10;
		}
	}
}

void CHUD_CapturingObjective::Init(void)
{
	const CGameRules* pGameRules = g_pGame->GetGameRules();

	if( !pGameRules )
	{
		// HUD tests or loading from menus
		return;
	}

	IHUDAsset* pAssetUnwanted = NULL;
	IHUDAsset* pAsset = NULL;

	if( pGameRules->GetGameMode() == eGM_Assault )
	{
		pAsset = GetAsset("ASDownloading");
		pAssetUnwanted = GetAsset("CSCapturingObjective");

		HUD_FLASHVAROBJ_REG( pAsset, "AssaultIcon", m_flashRoot );
		HUD_FLASHVAROBJ_REG( pAsset, "AssaultIcon.State.Friendly", m_voNoContend );
		HUD_FLASHVAROBJ_REG( pAsset, "AssaultIcon.State.Enemy", m_voContended );
	}
	else
	{
		//assert(!stricmp(sz_gameModeName, "crashsite"));

		m_audioPlayerUnstable.SetSignal("Crashsite_gui_unstable");
		m_audioContended = g_pGame->GetGameAudio()->GetSignalID("Crashsite_gui_contended");
		m_audioCaptured = g_pGame->GetGameAudio()->GetSignalID("Crashsite_gui_captured");

		pAsset = GetAsset("CSCapturingObjective");
		pAssetUnwanted = GetAsset("ASDownloading");

		HUD_FLASHVAROBJ_REG( pAsset, "CaptureIcon", m_flashRoot );
		HUD_FLASHVAROBJ_REG( pAsset, "CaptureIcon.State.Friendly", m_voNoContend );
		HUD_FLASHVAROBJ_REG( pAsset, "CaptureIcon.State.Enemy", m_voContended );
		HUD_FLASHVAROBJ_REG( pAsset, "CaptureIcon.State.Unstable", m_voUnstable );
		m_voUnstable->SetVisible(false);
	}

	pAssetUnwanted->SetVisible(false);

	m_flashRoot->GotoAndStop(1);

	m_pAsset = pAsset;
}

void CHUD_CapturingObjective::PreDelete(void)
{
	HUD_FLASHOBJ_SAFERELEASE(m_flashRoot);
	HUD_FLASHOBJ_SAFERELEASE(m_voNoContend);
	HUD_FLASHOBJ_SAFERELEASE(m_voContended);
	HUD_FLASHOBJ_SAFERELEASE(m_voUnstable);
}

void CHUD_CapturingObjective::SetWarning( const bool contended, const bool unstable )
{
	if( unstable )
	{
		if(m_voUnstable)
		{
			m_voUnstable->SetVisible(true);
		}

		m_voNoContend->SetVisible( false );
		m_voContended->SetVisible( false );
	}
	else
	{
		if(m_voUnstable)
		{
			m_voUnstable->SetVisible(false);
		}

		if( contended )
		{
			m_voNoContend->SetVisible( false );
			m_voContended->SetVisible( true );
		}
		else
		{
			m_voNoContend->SetVisible( true );
			m_voContended->SetVisible( false );
		}
	}

}

void CHUD_CapturingObjective::SetVisible( const bool show )
{
	// only show/hide the current asset
	if( m_pAsset )
	{
		m_pAsset->SetVisible( show );
	}
}

