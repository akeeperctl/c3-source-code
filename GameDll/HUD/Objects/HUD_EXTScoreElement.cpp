#include "StdAfx.h"

#include "HUD_EXTScoreElement.h"

#include "HUD/HUDUtils.h"
#include "HUD/IHUDAsset.h"

#include "Game.h"
#include "GameRules.h"
#include "GameRulesModules/IGameRulesStateModule.h"
#include "GameRulesModules/IGameRulesRoundsModule.h"
#include "GameRulesModules/IGameRulesPlayerStatsModule.h"

static int s_ScoreLimit = 2;

CHUD_ExtScoreElement::CHUD_ExtScoreElement()
: m_playerScoreAndProg(NULL)
, m_playerScoreText(NULL)
, m_playerTeamProgBar(NULL)
, m_enemyScoreAndProg(NULL)
, m_enemyScoreText(NULL)
, m_enemyTeamProgBar(NULL)
, m_timeText(NULL)
, m_gameStateText(NULL)
, m_extractionsLeft(0)
, m_roundTime(0)
, m_scoreLimit(s_ScoreLimit)
, m_roundsWonFriendly(0)
, m_roundsWonEnemy(0)
, m_isAttacking(false)
, m_suddenDeath(false)
, m_flags((int8)eTSEF_all)
{
	// ...
}

void CHUD_ExtScoreElement::Init( void )
{
	IHUDAsset* pAsset = GetAsset("extScoreElement");

	// Own team feed back
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_EXT.PlayerTickState", m_playerScoreAndProg );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_EXT.PlayerTickState", m_playerTeamProgBar );

	// Enemy team feed back
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_EXT.EnemyTickState", m_enemyScoreAndProg );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_EXT.EnemyTickState", m_enemyTeamProgBar );

	// Time feedback (no bar?)
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_EXT.Time", m_timeText );

	// TODO : Tie these in properly.
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_EXT.GameStateText", m_gameStateText ); // note this has 3 frame, friendly, enemy, netural.
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_EXT.PlayerScore", m_playerScoreText );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_EXT.EnemyScore", m_enemyScoreText );

	m_gameStateText->SetText("");
	m_playerScoreText->SetText("");
	m_enemyScoreText->SetText("");
}

void CHUD_ExtScoreElement::PreDelete( void )
{
	HUD_FLASHOBJ_SAFERELEASE(m_playerScoreAndProg);
	HUD_FLASHOBJ_SAFERELEASE(m_playerScoreText);
	HUD_FLASHOBJ_SAFERELEASE(m_playerTeamProgBar);

	HUD_FLASHOBJ_SAFERELEASE(m_enemyScoreAndProg);
	HUD_FLASHOBJ_SAFERELEASE(m_enemyScoreText);
	HUD_FLASHOBJ_SAFERELEASE(m_enemyTeamProgBar);

	HUD_FLASHOBJ_SAFERELEASE(m_timeText);
	HUD_FLASHOBJ_SAFERELEASE(m_gameStateText);
}

// Ripped from PreCXP 'HUDTeamInstantAction.cpp'
void CHUD_ExtScoreElement::UpdateData( void )
{
	UpdateFlash(); // do first to avoid LHS, means this will be a fram out.

	EntityId clientActorId=g_pGame->GetIGameFramework()->GetClientActorId();
	if(!clientActorId)
		return;

	CGameRules *pGameRules=g_pGame->GetGameRules();
	if(!pGameRules)
		return;

	int roundTime = 0;
	int scoreLimit = s_ScoreLimit;

	// Team ID
	// sanity checks
	int ownTeam = pGameRules->GetTeam(clientActorId);
	if( !ownTeam )
	{
		ownTeam = 1;// courtesy of colG.
	}
	assert(ownTeam == 1 || ownTeam == 2);
	int otherTeam = 3 - ownTeam;


	// Attacking?
	IGameRulesRoundsModule *pRoundsModule = pGameRules->GetRoundsModule();
	CRY_ASSERT(pRoundsModule);
	if (!pRoundsModule)
		return;
	int  attackingTeamId = pRoundsModule->GetPrimaryTeam();
	CRY_ASSERT(attackingTeamId > 0);
	const bool isAttacking = (ownTeam == attackingTeamId);

	if (isAttacking != m_isAttacking)
	{
		m_flags |= eTSEF_attacking;
		m_isAttacking = isAttacking;
	}

	// Round Time.
	if (pGameRules->HUDScoreElementTimerShouldCountDown())
	{
		roundTime = pGameRules->IsTimeLimited() ? (int)floor(pGameRules->GetRemainingGameTime()) : (int)floor(pGameRules->GetCurrentGameTime());
	}
	else
	{
		roundTime = CHUDUtils::GetBetweenRoundsTimer(m_roundTime);
	}

	const bool suddenDeath = pRoundsModule->IsInSuddenDeath();

	if( roundTime!=m_roundTime || m_suddenDeath!=suddenDeath)
	{
		m_flags |= eTSEF_roundTime;
		m_roundTime = roundTime;
		m_suddenDeath = suddenDeath;
	}

	// Rounds won 
	int roundsWonFriendly = pGameRules->GetTeamRoundScore(ownTeam);
	if( roundsWonFriendly != m_roundsWonFriendly )
	{ 
		m_flags |= eTSEF_roundsWonFriendly;
		m_roundsWonFriendly = roundsWonFriendly; 
	}

	int roundsWonEnemy = pGameRules->GetTeamRoundScore(otherTeam);
	if( roundsWonEnemy != m_roundsWonEnemy )
	{ 
		m_flags |= eTSEF_roundsWonEnemy;
		m_roundsWonEnemy = roundsWonEnemy; 
	}

	if( scoreLimit!=m_scoreLimit )
	{
		m_scoreLimit = scoreLimit;
		m_flags |= eTSEF_extractionsLeft;
	}
}

void CHUD_ExtScoreElement::UpdateFlash( void )
{
	// Attacking defending
	if( m_flags & (eTSEF_attacking|eTSEF_extractionsLeft) )
	{
		if( m_isAttacking )
		{
			// show green.
			m_enemyScoreAndProg->SetVisible(false);
			m_playerScoreAndProg->SetVisible(true);
			m_flags |= eTSEF_progressTeam;
		}
		else
		{
			//show red
			m_playerScoreAndProg->SetVisible(false);
			m_enemyScoreAndProg->SetVisible(true);
			m_flags |= eTSEF_progressEnemy;
		}
	}

	// Progress bars and ticks left data
	if( m_flags & eTSEF_progressEnemy )
	{
		const float fractionLeft = 1.0f - (float)m_extractionsLeft/(float)m_scoreLimit;
		const int frameId = int_round(CLAMP( (fractionLeft*100.0f), 1.0f, 100.0f ) );
		m_enemyTeamProgBar->GotoAndStop( frameId );
	}
	
	if( m_flags & eTSEF_progressTeam )
	{
		const float fractionLeft = 1.0f - (float)m_extractionsLeft/(float)m_scoreLimit;
		const int frameId = int_round(CLAMP( (fractionLeft*100.0f), 1.0f, 100.0f ) );
		m_playerTeamProgBar->GotoAndStop( frameId );
	}

	// Timers
	if( m_flags & eTSEF_roundTime )
	{
		string stmp("");
		static const char colour[8] = "#AC0000";
		CHUDUtils::ConvertSecondsToTimerString(m_roundTime, &stmp, CHUDUtils::eTSF_StripZeroElements|CHUDUtils::eTSF_KeepMinutes|CHUDUtils::eTSF_SingleDigitHours, m_suddenDeath ? colour : NULL);
		m_timeText->SetTextHTML( stmp.c_str() );
	}

	// Rounds
	if( m_flags & eTSEF_roundsWonFriendly )
	{
		m_playerScoreText->SetText( string().Format("%d", m_roundsWonFriendly).c_str() );
	}

	if ( m_flags & eTSEF_roundsWonEnemy )
	{
		m_enemyScoreText->SetText( string().Format("%d", m_roundsWonEnemy).c_str() );
	}

	m_flags = eTSEF_None;
}


void CHUD_ExtScoreElement::Update( float frameTime )
{
	UpdateData( );
	GetAsset("extScoreElement")->Update( frameTime );
}

void CHUD_ExtScoreElement::Draw( void )
{
	GetAsset("extScoreElement")->Draw();
}


void CHUD_ExtScoreElement::OnHUDEvent( const SHUDEvent& event )
{
	switch(event.eventType)
	{
		case eHUDEvent_OnSetGameStateMessage:
			{
				const EGoodBadNeutralForLocalPlayer goodBad = static_cast<EGoodBadNeutralForLocalPlayer>(event.GetData(0).GetInt());         // for colours/anims
				const char* message =  static_cast<const char*>(event.GetData(1).GetPtr());
				m_gameStateText->SetText( message );
				// TODO: Frame stuff for good bad or neutral.
			}
			break;
		default :
		{
			assert(event.eventType == eHUDEvent_OnUpdateObjectivesLeft);
			assert( event.GetDataSize()==1 );
			const int numberLeft = event.GetData(0).GetInt();
			m_extractionsLeft = numberLeft;
			m_flags |= eTSEF_extractionsLeft;
		}
		break;
	}
}

