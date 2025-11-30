
#include "StdAfx.h"

#include "HUD_AONScoreElement.h"

#if SURVIVOR_ONE_ENABLED

#include "HUD/HUD.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDUtils.h"

#include "Game.h"
#include "GameRules.h"
#include "GameRulesModules/IGameRulesStateModule.h"
#include "GameRulesModules/IGameRulesPlayerStatsModule.h"
#include "GameRulesModules/IGameRulesSpawningModule.h"
#include "GameRulesModules/IGameRulesRoundsModule.h"
#include "Utility/CryDebugLog.h"

CHUD_AONScoreElement::CHUD_AONScoreElement()
: m_pPlayer(NULL)
, m_pPlayersLives(NULL)
, m_pPlayersLivesCount(NULL)
, m_playerLivesText(NULL)
, m_ownScoreText(NULL)
, m_rankText(NULL)
, m_rankSuffixText(NULL)
, m_timeText(NULL)
, m_remainingText(NULL)
, m_enemyList1(NULL)
, m_enemyList2(NULL)
, m_enemyList3(NULL)
, m_enemyList4(NULL)
, m_enemyList5(NULL)
, m_gameStateText(NULL)
{
	//...
}

CHUD_AONScoreElement::~CHUD_AONScoreElement()
{
	CGameRules  *pGameRules = g_pGame->GetGameRules();
	if (pGameRules)
	{
		pGameRules->UnRegisterKillListener(this);
	}
}

void CHUD_AONScoreElement::Init()
{
	CHUDObject::Init();
	IHUDAsset* pAsset = GetAsset("aonScoreElement");
	m_pPlayer = pAsset;

	m_firstUpdate = true;

	m_roundTime = -1;
	m_ownScore = -1;
	m_ownRank = -1;
	m_numStats = -1;
	m_numAlive = -1;
	m_numEliminated = -1;
	m_lives = -1;
	m_newEntityDeath=false;

	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_AON.PlayerLives", m_pPlayersLives );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_AON.PlayerLivesCount", m_pPlayersLivesCount );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_AON.LivesLeftText", m_playerLivesText );

	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_AON.PlayerScore", m_ownScoreText );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_AON.Rank", m_rankText );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_AON.Suffix", m_rankSuffixText );

	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_AON.Time", m_timeText );

	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_AON.RemainingText", m_remainingText );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_AON.EnemyText1", m_enemyList1 );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_AON.EnemyText2", m_enemyList2 );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_AON.EnemyText3", m_enemyList3 );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_AON.EnemyText4", m_enemyList4 );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_AON.EnemyText5", m_enemyList5 );

	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_AON.GameStateText", m_gameStateText );

	CGameRules  *pGameRules = g_pGame->GetGameRules();
	pGameRules->RegisterKillListener(this);
}

void CHUD_AONScoreElement::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE( m_pPlayersLives );
	HUD_FLASHOBJ_SAFERELEASE( m_pPlayersLivesCount );
	HUD_FLASHOBJ_SAFERELEASE( m_playerLivesText );

	HUD_FLASHOBJ_SAFERELEASE( m_ownScoreText );
	HUD_FLASHOBJ_SAFERELEASE( m_rankText );
	HUD_FLASHOBJ_SAFERELEASE( m_rankSuffixText );

	HUD_FLASHOBJ_SAFERELEASE( m_timeText );

	HUD_FLASHOBJ_SAFERELEASE( m_remainingText );
	HUD_FLASHOBJ_SAFERELEASE( m_enemyList1 );
	HUD_FLASHOBJ_SAFERELEASE( m_enemyList2 );
	HUD_FLASHOBJ_SAFERELEASE( m_enemyList3 );
	HUD_FLASHOBJ_SAFERELEASE( m_enemyList4 );
	HUD_FLASHOBJ_SAFERELEASE( m_enemyList5 );

	HUD_FLASHOBJ_SAFERELEASE( m_gameStateText );
}

// Ripped from PreCXP 'HUDTeamInstantAction.cpp' (apparently)
void CHUD_AONScoreElement::UpdateData( void )
{
	IActor*  pClientActor=g_pGame->GetIGameFramework()->GetClientActor();
	if (!pClientActor)
		return;

	EntityId  clientId = g_pGame->GetIGameFramework()->GetClientActorId();
	assert(clientId);

	CGameRules *pGameRules=g_pGame->GetGameRules();
	if(!pGameRules)
		return;

	IGameRulesPlayerStatsModule*  pPlayStatsMo = pGameRules->GetPlayerStatsModule();
	IGameRulesSpawningModule*  pSpawnMo = pGameRules->GetSpawningModule();
	IGameRulesStateModule*  pStateMo = pGameRules->GetStateModule();

	int roundTime = m_roundTime;
	int ownScore = m_ownScore;
	int ownRank = m_ownRank;
	bool suddenDeath = m_suddenDeath;
	int numStats = m_numStats;
	int numAlive = 0;
	int numEliminated = 0;
	int lives = m_lives;

	IGameRulesRoundsModule *roundsModule = pGameRules->GetRoundsModule();
	if (roundsModule)
	{
		suddenDeath=roundsModule->IsInSuddenDeath();
	}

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
			roundTime = (int)floor(pGameRules->GetCurrentGameTime());
		}
	}
	
	if (pPlayStatsMo)
	{
		numStats = pPlayStatsMo->GetNumPlayerStats();

		if (const SGameRulesPlayerStat* s=pPlayStatsMo->GetPlayerStats(clientId))
		{
			ownScore = s->points;
		}
	}

	if (pSpawnMo != NULL && pPlayStatsMo != NULL)
	{
		int  spawnNumLives = pSpawnMo->GetNumLives();
		ownRank = 1;
		for (int i=0; i<numStats; i++)
		{
			const SGameRulesPlayerStat*  s = pPlayStatsMo->GetNthPlayerStats(i);
			if (s->flags & SGameRulesPlayerStat::PLYSTATFL_HASSPAWNEDTHISROUND)
			{
				if (s->points > ownScore)
				{
					ownRank++;
				}

				if ((s->deathsThisRound < spawnNumLives))
				{
					if (!suddenDeath || !(s->flags & SGameRulesPlayerStat::PLYSTATFL_DIEDINEXTRATIMETHISROUND))
					{
						numAlive++;
					}
					else
					{
						numEliminated++;
					}
				}
			}
		}
	}

	if (pSpawnMo)
	{
		lives = pSpawnMo->GetRemainingLives(clientId);
	}

	if (m_firstUpdate)
	{
		m_suddenDeath = !suddenDeath;
	}

	if (roundTime!=m_roundTime ||
			ownScore!=m_ownScore ||
			ownRank!=m_ownRank ||
			suddenDeath!=m_suddenDeath ||
			numStats!=m_numStats ||
			numAlive!=m_numAlive ||
			numEliminated!=m_numEliminated ||
			lives!=m_lives)
	{
		UpdateFlash(roundTime, ownScore, ownRank, suddenDeath, numStats, numAlive, numEliminated, lives);

		m_roundTime = roundTime;
		m_ownScore = ownScore;
		m_ownRank = ownRank;
		m_suddenDeath = suddenDeath;
		m_numStats = numStats;
		m_numAlive = numAlive;
		m_numEliminated = numEliminated;
		m_lives = lives;
		
		m_newEntityDeath=false;
		m_firstUpdate = false;
	}
}

void CHUD_AONScoreElement::UpdateFlash(int roundTime, int ownScore, int ownRank, bool suddenDeath, int numStats, int numAlive, int numEliminated, int lives)
{
	EntityId  clientId = g_pGame->GetIGameFramework()->GetClientActorId();
	if (!clientId)
		return;

	string  stmp;

	// Score
	if (ownScore != m_ownScore)
	{
		stmp.Format("%d",ownScore);
		m_ownScoreText->SetText(stmp.c_str());
	}

	// Rank
	if (ownRank != m_ownRank)
	{
		const int rankSuffixStrlen = 4;
		char rankSuffix[rankSuffixStrlen] = "\0";
		const char* toLocalize = "\0";

		if (ownRank == 1)
		{
			toLocalize = "@ui_msg_aon_rank_suffix_1";
		}
		else if (ownRank == 2)
		{
			toLocalize = "@ui_msg_aon_rank_suffix_2";
		}
		else if (ownRank == 3)
		{
			toLocalize = "@ui_msg_aon_rank_suffix_3";
		}
		else
		{
			toLocalize = "@ui_msg_aon_rank_suffix_4_and_above";
		}

		CHUDUtils::LocalizeStringn( rankSuffix, rankSuffixStrlen, toLocalize );
		m_rankSuffixText->SetText( rankSuffix );

		stmp.Format("%d",ownRank);
		m_rankText->SetText( stmp.c_str() );
	}

	// Timers
	if (roundTime != m_roundTime)
	{
		CHUDUtils::ConvertSecondsToTimerString(roundTime, &stmp, CHUDUtils::eTSF_StripZeroElements|CHUDUtils::eTSF_SingleDigitHours );
		m_timeText->SetText( stmp.c_str() );
	}

	if (suddenDeath != m_suddenDeath)
	{
		CRY_TODO(20,11,09, "Messages need localising and adding to string tables.");
		if (!suddenDeath)
			stmp.Format("Eliminate All Enemies");
		else
			stmp.Format("Eliminate Remaining Enemies!");
		m_gameStateText->SetText( stmp.c_str() );
	}

	if (lives != m_lives)
	{
		{
			if (lives > 3)
			{
				m_pPlayersLives->SetVisible( false );
				m_pPlayersLivesCount->SetVisible(true);
				if (lives < m_lives)
				{
					m_pPlayersLivesCount->GotoAndPlay("LifeLost");
				}
				else
				{
					m_pPlayersLivesCount->GotoAndPlay("Life");
				}
				m_playerLivesText->SetVisible(true);
				m_playerLivesText->SetText( stmp.Format("%d X",lives).c_str() );
			}
			else
			{
				m_pPlayersLives->SetVisible( true );
				m_pPlayersLivesCount->SetVisible( false );
				m_playerLivesText->SetVisible(false);

				if (lives == 0)
				{
					m_pPlayersLives->GotoAndPlay( "Dead" );
				}
				else if (lives == 1)
				{
					m_pPlayersLives->GotoAndPlay("1Life");
				}
				else if (lives == 2)
				{
					m_pPlayersLives->GotoAndPlay("2Lives");
				}
				else
				{
					m_pPlayersLives->GotoAndPlay("3Lives");
				}
			}
		}
	}

	if ((numStats != m_numStats) || (numAlive != m_numAlive) || (numEliminated != m_numEliminated) || m_newEntityDeath || suddenDeath != m_suddenDeath)
	{
		if (CGameRules* pGameRules=g_pGame->GetGameRules())
		{
			IGameRulesSpawningModule*  pSpawnMo = pGameRules->GetSpawningModule();
			IGameRulesPlayerStatsModule*  pPlayStatsMo = pGameRules->GetPlayerStatsModule();
			if (pSpawnMo != NULL && pPlayStatsMo != NULL)
			{
				int  numLives = pSpawnMo->GetNumLives();
				const int  shortSz = 4;
				EntityId  shortlist[shortSz];
				int  count = 0;

				for (int i=0; i<numStats; i++)
				{
					const SGameRulesPlayerStat*  s = pPlayStatsMo->GetNthPlayerStats(i);
					if ((s->flags & SGameRulesPlayerStat::PLYSTATFL_HASSPAWNEDTHISROUND) && (s->deathsThisRound < numLives) && s->playerId != clientId)
					{
						CRY_DEBUG_LOG(jim, "CHUD_AONScoreElement::UpdateFlash() found a non-local player %s that's spawned this round and had %d deaths this round, which is lower than %d numLives", pGameRules->GetEntityName(s->playerId), s->deathsThisRound, numLives);
						if (!suddenDeath || !(s->flags & SGameRulesPlayerStat::PLYSTATFL_DIEDINEXTRATIMETHISROUND))
						{
							CRY_DEBUG_LOG(jim, "CHUD_AONScoreElement::UpdateFlash() we're not in sudden death (suddenDeath=%d) or this player has NOT died in extratime this round (diedInExtraTime=%d) adding to shortlist", suddenDeath, (s->flags & SGameRulesPlayerStat::PLYSTATFL_DIEDINEXTRATIMETHISROUND) ? 1 : 0);

							const int remlives = pSpawnMo->GetRemainingLives(s->playerId);

							if (remlives > 0)
							{
								if (count < shortSz)
									shortlist[count] = s->playerId;
								count++;
							}
							else
							{
								CRY_DEBUG_LOG(jim, "CHUD_AONScoreElement::UpdateFlash() ERROR - player %s have not died too many times, nor died in sudden death yet we have 0 lives. This should not happen!", pGameRules->GetEntityName(s->playerId));
								CRY_ASSERT_MESSAGE(0, string().Format("CHUD_AONScoreElement::UpdateFlash() mismatch in calculating number of lives for player %s", pGameRules->GetEntityName(s->playerId) ));
							}
						}
					}
				}

				const char* remainingPlayersText = NULL;
				if( count<=0 )
				{
					remainingPlayersText = CHUDUtils::LocalizeString( "@ui_msg_aon_no_remaining_players" );
				}
				else if( count <= 1 )
				{
					remainingPlayersText = CHUDUtils::LocalizeString( "@ui_msg_aon_one_remaining_player" );
				}
				else
				{
					remainingPlayersText = CHUDUtils::LocalizeString( "@ui_msg_aon_remaining_players", stmp.Format("%d",count).c_str() );
				}

				m_remainingText->SetText( remainingPlayersText );

				SetRemainingText(1, m_enemyList1, shortlist, count);
				SetRemainingText(2, m_enemyList2, shortlist, count);
				SetRemainingText(3, m_enemyList3, shortlist, count);
				SetRemainingText(4, m_enemyList4, shortlist, count);
				SetRemainingText(5, m_enemyList5, shortlist, count);
			}
		}
	}
}

void CHUD_AONScoreElement::SetRemainingText(const int slot, IFlashVariableObject* text, const EntityId list[], const int count)
{
	string  stmp;
	if (slot <= count)
	{
		EntityId entityId = list[slot-1];
		IEntity*  e = gEnv->pEntitySystem->GetEntity(entityId);
		char numLivesString[32] = "";
		CGameRules  *pGameRules = g_pGame->GetGameRules();
		IGameRulesSpawningModule*  pSpawnMo = pGameRules->GetSpawningModule();
		if (pSpawnMo)
		{
			int lives = pSpawnMo->GetRemainingLives(entityId);
			if (lives > 0)
			{
				_snprintf(numLivesString, 32, "%d x", lives);
			}
		}
		stmp.Format("%s %s",numLivesString, (e?e->GetName():"?") );
	}
	else
	{
		stmp.Format("");
	}
	text->SetText( stmp.c_str() );
}

void CHUD_AONScoreElement::Update( float frameTime )
{
	UpdateData();
	m_pPlayer->Update(frameTime);
}

void CHUD_AONScoreElement::Draw( void )
{
	if( !m_pPlayer )
		return;

	m_pPlayer->Draw();
}

void CHUD_AONScoreElement::OnHUDEvent( const SHUDEvent& event )
{
#if 0  // (example)
	if(event.eventType == eHUDEvent_OnStartCarryingFlag)
	{
		m_carryingEnemyFlag = (event.eventIntData == 1);
	}
#endif
}

// IGameRulesKillListener
void CHUD_AONScoreElement::OnEntityKilled(const HitInfo &hitInfo)
{
	m_newEntityDeath=true;
}

#endif // SURVIVOR_ONE_ENABLED