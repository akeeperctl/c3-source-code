#include "StdAfx.h"

#include "HUD_IAScoreElement.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDUtils.h"

#include "Game.h"
#include "GameRules.h"
#include "GameRulesModules/IGameRulesStateModule.h"
#include "GameRulesModules/IGameRulesPlayerStatsModule.h"
#include "GameRulesModules/IGameRulesSpawningModule.h"

#include "Utility/StringUtils.h"

////////////////////////////////////////////////////////////////////////

#define HUD_IASE_OWN_SCORE_STRINGS 1
#define HUD_IASE_OWN_RANK_STRINGS 1
#define HUD_IASE_OWN_RANKSUFFIX_STRINGS 1
#define HUD_IASE_TIMER_STRINGS 1


CHUD_IAScoreElement::CHUD_IAScoreElement()
:	m_pPlayer(NULL)
, m_ownScoreText(NULL)
, m_ownRankText(NULL)
, m_ownRankSuffixText(NULL)
, m_ownTimerText(NULL)
, m_scoreBar(NULL)
, m_gameStateText(NULL)
, m_roundTimeLimit(0)
, m_roundTime(0)
, m_ownScore(0)
, m_ownDeaths(0)
, m_ownRank(0)
, m_numberOfPlayers(0)
, m_firstUpdate(false)
{
	// ...
}

CHUD_IAScoreElement::~CHUD_IAScoreElement()
{
	//...
}

void CHUD_IAScoreElement::Init()
{
	CHUDObject::Init();
	m_pPlayer = GetAsset("iaScoreElement");

	HUD_FLASHVAROBJ_REG( m_pPlayer, "ScoreElement_IA.PlayerScore", m_ownScoreText );
	HUD_FLASHVAROBJ_REG( m_pPlayer, "ScoreElement_IA.Rank", m_ownRankText );
	HUD_FLASHVAROBJ_REG( m_pPlayer, "ScoreElement_IA.Suffix", m_ownRankSuffixText );
	HUD_FLASHVAROBJ_REG( m_pPlayer, "ScoreElement_IA.Time", m_ownTimerText );

	HUD_FLASHVAROBJ_REG( m_pPlayer, "ScoreElement_IA.PlayerBar", m_scoreBar );
	HUD_FLASHVAROBJ_REG( m_pPlayer, "ScoreElement_IA.GameStateText", m_gameStateText );
	m_firstUpdate = true;

	m_roundTime = -1;
	m_ownScore = -1;
	m_ownDeaths = -1;
	m_ownRank = -1;

	UpdateFlash(0, 0, 0);
}

void CHUD_IAScoreElement::PreDelete( void )
{
	HUD_FLASHOBJ_SAFERELEASE( m_ownScoreText );
	HUD_FLASHOBJ_SAFERELEASE( m_ownRankText );
	HUD_FLASHOBJ_SAFERELEASE( m_ownRankSuffixText );
	HUD_FLASHOBJ_SAFERELEASE( m_ownTimerText );
	HUD_FLASHOBJ_SAFERELEASE( m_scoreBar );
	HUD_FLASHOBJ_SAFERELEASE( m_gameStateText );
}

// Ripped from PreCXP 'HUDTeamInstantAction.cpp' (apparently)
void CHUD_IAScoreElement::UpdateData( void )
{
	IActor*  pClientActor=g_pGame->GetIGameFramework()->GetClientActor();
	if (!pClientActor)
		return;

	EntityId  clientId = g_pGame->GetIGameFramework()->GetClientActorId();
	assert(clientId);

	CGameRules *pGameRules=g_pGame->GetGameRules();
	if (!pGameRules)
		return;

	IGameRulesPlayerStatsModule*  pPlayStatsMo = pGameRules->GetPlayerStatsModule();
	IGameRulesSpawningModule*  pSpawnMo = pGameRules->GetSpawningModule();
	IGameRulesStateModule*  pStateMo = pGameRules->GetStateModule();

	int roundTime = m_roundTime;
	int ownScore = m_ownScore;
	int ownDeaths = m_ownDeaths;
	int ownRank = m_ownRank;
	m_numberOfPlayers = (pPlayStatsMo != NULL) ? pPlayStatsMo->GetNumPlayerStats() : 0;

	int timeLimit = int_round(pGameRules->GetTimeLimit()*60);
	int scoreLimit = pGameRules->GetScoreLimit();

	if (pGameRules->HUDScoreElementTimerShouldCountDown())
	{
		if (pGameRules->IsTimeLimited())
		{
			if (g_pGameCVars->g_timelimitextratime > 0.f)
			{
				float  rem = pGameRules->GetRemainingGameTimeNotZeroCapped();
				if (rem >= 0.f)
				{
					roundTime = (int)floor(rem);
				}
				else
				{
					roundTime = MAX(0, (int)floor((g_pGameCVars->g_timelimitextratime * 60.f) + rem));  // remember, rem will be negative here
				}
			}
			else
			{
				roundTime = (int)floor(pGameRules->GetRemainingGameTime());
			}
		}
		else
		{
			timeLimit = roundTime;
			roundTime = (int)floor(pGameRules->GetCurrentGameTime());
		}
	}
	else
	{
		roundTime = static_cast<int>(60.0f*pGameRules->GetTimeLimit());
	}
	
	if (pPlayStatsMo)
	{
		if (const SGameRulesPlayerStat* s=pPlayStatsMo->GetPlayerStats(clientId))
		{
			ownScore = s->kills;
			ownDeaths = s->deaths;
		}
	}

	if (pSpawnMo && pPlayStatsMo)
	{
		ownRank = 1;
		int  numStats = pPlayStatsMo->GetNumPlayerStats();
		for (int i=0; i<numStats; i++)
		{
			const SGameRulesPlayerStat*  s = pPlayStatsMo->GetNthPlayerStats(i);
			if (s->flags & SGameRulesPlayerStat::PLYSTATFL_HASSPAWNEDTHISROUND)
			{
				if (s->kills > ownScore)
				{
					ownRank++;
				}
				else if (s->kills == ownScore && s->deaths < ownDeaths)
				{
					ownRank++;
				}
			}
		}
	}

	if (roundTime!=m_roundTime ||
			timeLimit!=m_roundTimeLimit ||
			m_roundScoreLimit!=scoreLimit ||
			ownScore!=m_ownScore ||
			ownDeaths!=m_ownDeaths ||
			ownRank!=m_ownRank)
	{
		UpdateFlash(roundTime, ownScore, ownRank);

		m_roundTime = roundTime;
		m_ownScore = ownScore;
		m_ownDeaths = ownDeaths;
		m_ownRank = ownRank;
		m_roundTimeLimit = timeLimit;
		m_roundScoreLimit = scoreLimit;

		m_firstUpdate = false;
	}
}

void CHUD_IAScoreElement::UpdateFlash(int roundTime, int ownScore, int ownRank)
{
	EntityId  clientId = g_pGame->GetIGameFramework()->GetClientActorId();
	if (!clientId)
		return;

	string  stmp;

	// Score
	if (ownScore != m_ownScore)
	{
		stmp.Format("%d",ownScore);
		/*while( stmp.length() < 3 )
		{
			stmp = string().Format( "0%s", stmp.c_str() );
		}*/
		m_ownScoreText->SetText( stmp.c_str() );

		// 0 score is frame 0
		// max score is frame 100
		const float fractionScore = m_roundScoreLimit>0 ? (float)ownScore/(float)m_roundScoreLimit : 0.0f;
		const int percentFrameId = max(1,int_round(fractionScore*100.0f));
		m_scoreBar->GotoAndStop(percentFrameId);		
	}

	// Rank
	if (ownRank != m_ownRank)
	{
		stmp.Format("%d",ownRank);
		while( stmp.length() < 2 )
		{
			stmp = string().Format( " %s", stmp.c_str() );
		}
		m_ownRankText->SetText( stmp.c_str() );

		const int rankSuffixStrlen = 4;
		char rankSuffix[rankSuffixStrlen] = "\0";
		const char* toLocalize = "\0";

		if (ownRank == 1)
		{
			toLocalize = "@ui_msg_ia_rank_suffix_1";
		}
		else if (ownRank == 2)
		{
			toLocalize = "@ui_msg_ia_rank_suffix_2";
		}
		else if (ownRank == 3)
		{
			toLocalize = "@ui_msg_ia_rank_suffix_3";
		}
		else
		{
			toLocalize = "@ui_msg_ia_rank_suffix_4_and_above";
		}

		CHUDUtils::LocalizeStringn( rankSuffix, rankSuffixStrlen, toLocalize );
		m_ownRankSuffixText->SetText( rankSuffix );
	}

	// Timers
	if (roundTime != m_roundTime)
	{
		const float fractionTime = m_roundTimeLimit>0 ? ((float)roundTime/(float)m_roundTimeLimit) : 1.0f;
		// all game modes count down, so at roundTime==maxTime (fraction==1) bar should be full (which is frame 0) 
		const int percentageTime = int_round( 100.0f*(1.0f-fractionTime) );

		CHUDUtils::ConvertSecondsToTimerString(roundTime, &stmp, CHUDUtils::eTSF_StripZeroElements|CHUDUtils::eTSF_KeepMinutes|CHUDUtils::eTSF_SingleDigitHours );
		m_ownTimerText->SetText( stmp.c_str() );
	}
}

void CHUD_IAScoreElement::Update( float frameTime )
{
	CRY_ASSERT_MESSAGE(m_pPlayer, "ia scoreelement not found but ticking!");

	UpdateData();
	m_pPlayer->Update(frameTime);
}

void CHUD_IAScoreElement::Draw( void )
{
	if (!m_pPlayer)
		return;

	m_pPlayer->Draw();
}

void CHUD_IAScoreElement::OnHUDEvent( const SHUDEvent& event )
{
	switch (event.eventType)
	{	
		case eHUDEvent_OnSetGameStateMessage:
		{
			const char* message = static_cast<const char*>(event.GetData(1).GetPtr());
			m_gameStateText->SetText(message);
			break;
		}
		default:
			HUDWarning("Recieving event not subscribed to!");
			break;
	}
}
