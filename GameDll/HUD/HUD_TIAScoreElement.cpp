#include "StdAfx.h"

#include "HUD_TIAScoreElement.h"

#include "HUD/HUDUtils.h"
#include "HUD/IHUDAsset.h"

#include "Game.h"
#include "GameRules.h"
#include "GameRulesModules/IGameRulesStateModule.h"
#include "GameRulesModules/IGameRulesPlayerStatsModule.h"

CHUD_TiaScoreElement::CHUD_TiaScoreElement()
: m_flags(eTSEF_all)
, m_ownScoreText(NULL)
, m_enemyScoreText(NULL)
, m_timerText(NULL)
, m_voOwnTeamProgBar(NULL)
, m_voEnemyTeamProgBar(NULL)
, m_voGameStatusText(NULL)
, m_gamestatusVisible(false)
{
	m_ownTeamScore = 0;
	m_enemyTeamScore = 0;
	m_ownScore = 0;
	m_ownTeam = 0;
	m_roundTime = 0;
	m_scoreLimit = 0;
}

void CHUD_TiaScoreElement::Init( void )
{
	IHUDAsset* pAsset = GetAsset("tiaScoreElement");

	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_TIA.PlayerScore", m_ownScoreText );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_TIA.EnemyScore", m_enemyScoreText );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_TIA.Time", m_timerText );

	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_TIA.PlayerBar", m_voOwnTeamProgBar );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_TIA.EnemyBar", m_voEnemyTeamProgBar );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_TIA.gamestatetext", m_voGameStatusText );
	m_voGameStatusText->SetVisible(false);
}

void CHUD_TiaScoreElement::PreDelete( void )
{
	HUD_FLASHOBJ_SAFERELEASE(m_ownScoreText);
	HUD_FLASHOBJ_SAFERELEASE(m_enemyScoreText);
	HUD_FLASHOBJ_SAFERELEASE(m_timerText);
	HUD_FLASHOBJ_SAFERELEASE(m_voOwnTeamProgBar);
	HUD_FLASHOBJ_SAFERELEASE(m_voEnemyTeamProgBar);
	HUD_FLASHOBJ_SAFERELEASE(m_voGameStatusText);
}

void CHUD_TiaScoreElement::OnHUDEvent(const SHUDEvent& event)
{
	if (event.eventType==eHUDEvent_OnSetGameStateMessage)
	{
		const EGoodBadNeutralForLocalPlayer goodBad = static_cast<EGoodBadNeutralForLocalPlayer>(event.GetData(0).GetInt());         // for colours/anims
		const char* message = static_cast<const char*>(event.GetData(1).GetPtr());

		CRY_FIXME(26, 07, 2010, "GameState Message region is too small for the messages! Disabling for the MP Video build.");
		//message = NULL; // Remove this onces message region or long messages are fixed.

		if(message)
		{
			if(!m_gamestatusVisible)
			{
				m_gamestatusVisible=true;
				m_voGameStatusText->SetVisible(true);
			}
			m_voGameStatusText->SetText(message);
		}
		else
		{
			if(m_gamestatusVisible)
			{
				m_gamestatusVisible=false;
				m_voGameStatusText->SetVisible(false);
			}
		}
	}
	else
	{
		HUDWarning( "Recieving event not subscribed to!");
	}

}

// Ripped from PreCXP 'HUDTeamInstantAction.cpp'
void CHUD_TiaScoreElement::UpdateData( void )
{
	UpdateFlash(); // do first to avoid LHS, means this will be a fram out.

	IActor *pClientActor=g_pGame->GetIGameFramework()->GetClientActor();
	if(!pClientActor)
		return;

	CGameRules *pGameRules=g_pGame->GetGameRules();
	if(!pGameRules)
		return;

	IScriptTable *pGameRulesScript=pGameRules->GetEntity()->GetScriptTable();
	if(!pGameRulesScript)
		return;

	int ownTeamScore = 0;
	int enemyTeamScore = 0;
	int ownScore = 0;
	int roundTime = 0;
	int scoreLimit = 100;
	int ownTeam = 0;
	
	ownTeam = pGameRules->GetTeam(pClientActor->GetEntityId());
	if( !ownTeam )
	{
		ownTeam = 1;// courtesy of colG.
	}
	assert(ownTeam == 1 || ownTeam == 2);

	// Get Scores
	ownTeamScore = pGameRules->GetTeamsScore(ownTeam);
	enemyTeamScore = pGameRules->GetTeamsScore(1 + 2 - ownTeam);

	if (pGameRules->HUDScoreElementTimerShouldCountDown())
	{
		roundTime = pGameRules->IsTimeLimited() ? (int)floor(pGameRules->GetRemainingGameTime()) : (int)floor(pGameRules->GetCurrentGameTime());
	}
	else
	{
		roundTime = static_cast<int>(60.0f*pGameRules->GetTimeLimit());
	}

	scoreLimit = pGameRules->GetScoreLimit();

	/*
	// doesn't appear to be used!
	IGameRulesPlayerStatsModule *pPlayerStats = pGameRules->GetPlayerStatsModule();
	const SGameRulesPlayerStat *playerStats = pPlayerStats ? pPlayerStats->GetPlayerStats(pClientActor->GetEntityId()) : NULL;
	if (playerStats)
	{
		ownScore = playerStats->kills;

		
		if( ownScore!=m_ownScore )
		{
			m_flags |= eTSEF_progressTeam | eTSEF_teamScore;
			m_ownScore = ownScore;
		}
	}
	*/


	if(	ownTeamScore!=m_ownTeamScore )
	{
		m_flags |= eTSEF_progressTeam | eTSEF_teamScore;
		m_ownTeamScore = ownTeamScore;
	}

	if( enemyTeamScore!=m_enemyTeamScore )
	{
		m_flags |= eTSEF_progressEnemy | eTSEF_enemyScore;
		m_enemyTeamScore = enemyTeamScore;
	}

	if( roundTime!=m_roundTime )
	{
		m_flags |= eTSEF_roundTime;
		m_roundTime = roundTime;
	}
		
	if( scoreLimit!=m_scoreLimit )
	{
		// no flags to set.
		m_scoreLimit = scoreLimit;
		m_flags |= eTSEF_progressEnemy | eTSEF_progressTeam;
	}

	if(ownTeam!=m_ownTeam)
	{
		m_flags |= eTSEF_progressTeam | eTSEF_teamScore;
		m_flags |= eTSEF_progressEnemy | eTSEF_enemyScore;
		m_ownTeam = ownTeam;
	}
}

void CHUD_TiaScoreElement::UpdateFlash( void )
{
	string tmpStr("");

	// Scores && Score Progress
	if( m_flags & eTSEF_teamScore )
	{
		tmpStr.Format("%d", m_ownTeamScore );
		m_ownScoreText->SetText(tmpStr.c_str());


		if( m_scoreLimit>0)
		{
			const int ownProgFrameId = (100*m_ownTeamScore)/m_scoreLimit;
			m_voOwnTeamProgBar->GotoAndStop(ownProgFrameId);
		}
	}
	if( m_flags & eTSEF_enemyScore )
	{
		tmpStr.Format("%d", m_enemyTeamScore );
		m_enemyScoreText->SetText(tmpStr.c_str());

		if( m_scoreLimit>0)
		{
			const int enemyProgFrameId = (100*m_enemyTeamScore)/m_scoreLimit;
			m_voEnemyTeamProgBar->GotoAndStop(enemyProgFrameId);
		}
	}

	// Timers
	if( m_flags & eTSEF_roundTime )
	{
		CHUDUtils::ConvertSecondsToTimerString(m_roundTime, &tmpStr, CHUDUtils::eTSF_StripZeroElements|CHUDUtils::eTSF_KeepMinutes|CHUDUtils::eTSF_SingleDigitHours );
		m_timerText->SetText( tmpStr.c_str() );
	}

	m_flags=eTSEF_None;
}


void CHUD_TiaScoreElement::Update( float frameTime )
{
	UpdateData( );
	GetAsset("tiaScoreElement")->Update( frameTime );
}

void CHUD_TiaScoreElement::Draw( void )
{
	GetAsset("tiaScoreElement")->Draw();
}

