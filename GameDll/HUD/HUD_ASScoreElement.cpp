#include "StdAfx.h"

#include "HUD_ASScoreElement.h"

#include "Game.h"
#include "GameRules.h"
#include "Player.h"
#include "GameRulesModules/IGameRulesStateModule.h"
#include "GameRulesModules/IGameRulesRoundsModule.h"
#include "GameRulesModules/IGameRulesPlayerStatsModule.h"

#include "HUD/IHUDAsset.h"
#include "HUD/HUDUtils.h"

#include "Utility/CryWatch.h"
#include "TypeInfo_impl.h"

//////////////////////////////////////////////////////////////////////////////////////

static string  s_tmpGameStateWatch;  // temp! (see CRY_TODO in UpdateGameStatePrompt())

//////////////////////////////////////////////////////////////////////////////////////

#define HUD_ASSE_TEAM_OWNED_ICON_FRAME 1
#define HUD_ASSE_ENEMY_OWNED_ICON_FRAME 3

#define LOCAL_WARNING(cond, ...)  do { if (!(cond)) { GameWarning( __VA_ARGS__ ); } } while(0)
//#define LOCAL_WARNING(cond, ...)  CRY_ASSERT_TRACE(cond, ( __VA_ARGS__ ) )

//////////////////////////////////////////////////////////////////////////////////////


void CHUD_AsScoreElement::UpdateDirtyData( const int newi, int& oldi, const EDirtyFlags flag )
{
	if(newi != oldi)
	{
		oldi = newi;
		m_dirtyFlags |= flag;
	}
}

void CHUD_AsScoreElement::UpdateDirtyData( const float newf, float& oldf, const EDirtyFlags flag )
{
	if( (fabs(newf-oldf)> FLT_EPSILON ) )
	{
		oldf = newf;
		m_dirtyFlags |= flag;
	}
}

CHUD_AsScoreElement::SFlashTerminalInfo::SFlashTerminalInfo()
: m_pIcon( NULL )
, m_state(ETFIS_Invalid)
{
	// ...
}

void CHUD_AsScoreElement::SFlashTerminalInfo::Init( IHUDAsset* pAsset, const char* path )
{
	HUD_FLASHVAROBJ_REG( pAsset, path, m_pIcon );
	if(m_pIcon)
	{
		m_pIcon->SetVisible(false);
	}
}

void CHUD_AsScoreElement::SFlashTerminalInfo::PreDelete( void )
{
	HUD_FLASHOBJ_SAFERELEASE( m_pIcon );
}

void CHUD_AsScoreElement::SFlashTerminalInfo::UpdateState( const bool attacking, const bool showAttackedState)
{
	EState newState = ETFIS_Invalid;
	if( attacking )
	{
		if( showAttackedState )
		{
			newState = ETFIS_AttackingAndTeamOwned;
		}
		else
		{
			newState = ETFIS_AttackingAndEnemyOwned;
		}
	}
	else
	{
		if( showAttackedState )
		{
			newState = ETFIS_DefendingAndTeamOwned;
		}
		else
		{
			newState = ETFIS_DefendingAndEnemyOwned;
		}
	}

	if(newState!=m_state)
	{
		switch(newState)
		{
		case ETFIS_AttackingAndTeamOwned:
			m_pIcon->GotoAndStop(HUD_ASSE_TEAM_OWNED_ICON_FRAME);
			break;
		case ETFIS_AttackingAndEnemyOwned:
			m_pIcon->GotoAndStop(HUD_ASSE_ENEMY_OWNED_ICON_FRAME);
			break;
		case ETFIS_DefendingAndTeamOwned:
			m_pIcon->GotoAndStop(HUD_ASSE_ENEMY_OWNED_ICON_FRAME);
			break;
		case ETFIS_DefendingAndEnemyOwned:
			m_pIcon->GotoAndStop(HUD_ASSE_TEAM_OWNED_ICON_FRAME);
			break;

		}

		m_state = newState;
	}
}

//////////////////////////////////////////////////////////////////////////////////////

CHUD_AsScoreElement::CHUD_AsScoreElement()
: m_pDownloadProgress(NULL)
, m_pOwnScoreText(NULL)
, m_pEnemyScoreText(NULL)
, m_pTimeText(NULL)
, m_pGameStateText(NULL)
, m_pPercent(NULL)
, m_numTerminalIdxs(0)
, m_numFlashTerminals(0)
, m_alivePlayersTeam1(0)
, m_alivePlayersTeam2(0)
, m_deadPlayersTeam1(0)
, m_deadPlayersTeam2(0)
, m_attackerTeam(0)
, m_localTeam(0)
{
	Reset(true);
}

CHUD_AsScoreElement::~CHUD_AsScoreElement()
{
	assert(!m_pDownloadProgress);
	assert(!m_pOwnScoreText);
	assert(!m_pEnemyScoreText);
	assert(!m_pTimeText);
	assert(!m_pGameStateText);
	assert(!m_pPercent);
}

void CHUD_AsScoreElement::Init( void )
{
	IHUDAsset* pAsset = GetAsset("asScoreElement");
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_AS.PlayerBar", m_pDownloadProgress ); // anim
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_AS.PlayerScore", m_pOwnScoreText );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_AS.EnemyScore", m_pEnemyScoreText );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_AS.Timer.TimeText.Time", m_pTimeText );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_AS.GameStateText", m_pGameStateText );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_AS.Percent", m_pPercent);

	for( int i=0; i<HUD_ASSE_NUMBER_OF_TERMINALS; i++ )
	{
		m_flashTerminalInfos[i].Init( pAsset, string().Format( "ScoreElement_AS.hack%d", (i+1)).c_str() );
	}

	CryFixedStringT<64> path;

	for (int i=1; i <= UNUSED_ICONS; ++i)
	{
		IFlashVariableObject * pIcon = NULL;
		HUD_FLASHVAROBJ_REG( pAsset, path.Format("ScoreElement_AS.Player%d", i).c_str(), pIcon);
		pIcon->SetVisible(false);
		HUD_FLASHOBJ_SAFERELEASE(pIcon);
	}

	for (int i=0; i < MAX_PLAYERS_TEAM; ++i)
	{
		m_playerIconsTeam1Array[i] = NULL;
		m_playerIconsTeam2Array[i] = NULL;
		const int playerNumber1 = i + 1 + UNUSED_ICONS;
		const int playerNumber2 = playerNumber1 + MAX_PLAYERS_TEAM;
		HUD_FLASHVAROBJ_REG( pAsset, path.Format("ScoreElement_AS.Player%d", playerNumber1).c_str(), m_playerIconsTeam1Array[i]);
		HUD_FLASHVAROBJ_REG( pAsset, path.Format("ScoreElement_AS.Player%d", playerNumber2).c_str(), m_playerIconsTeam2Array[i]);
	}

	COMPILE_TIME_ASSERT((MAX_PLAYER_LIMIT == 12) || (MAX_PLAYER_LIMIT == 16));
#if (MAX_PLAYER_LIMIT == 16)
	path = "ScoreElement_AS.dividerNot16";
#else
	path = "ScoreElement_AS.divider16";
#endif

	IFlashVariableObject * pDivider = NULL;
	HUD_FLASHVAROBJ_REG( pAsset, path.c_str(), pDivider);
	pDivider->SetVisible(false);
	HUD_FLASHOBJ_SAFERELEASE(pDivider);

	UpdateFlash();
}

void CHUD_AsScoreElement::PreDelete( void )
{
	HUD_FLASHOBJ_SAFERELEASE( m_pDownloadProgress );
	HUD_FLASHOBJ_SAFERELEASE( m_pOwnScoreText );
	HUD_FLASHOBJ_SAFERELEASE( m_pEnemyScoreText );
	HUD_FLASHOBJ_SAFERELEASE( m_pTimeText );
	HUD_FLASHOBJ_SAFERELEASE( m_pGameStateText );
	HUD_FLASHOBJ_SAFERELEASE( m_pPercent );

	for( int i=0; i<HUD_ASSE_NUMBER_OF_TERMINALS; i++ )
	{
		m_flashTerminalInfos[i].PreDelete();
	}

	const int playerIconsInTeam =  MAX_PLAYERS_TEAM;
	for (int i=0; i < playerIconsInTeam; ++i)
	{
		HUD_FLASHOBJ_SAFERELEASE(m_playerIconsTeam1Array[i]);
		HUD_FLASHOBJ_SAFERELEASE(m_playerIconsTeam2Array[i]);
	}
}

void CHUD_AsScoreElement::Reset(const bool isInitialising)
{
	m_dirtyFlags |= ECTFDF_all;

	m_ownTeamScore = 0;
	m_enemyTeamScore = 0;
	m_ownScore = 0;
	m_ownTeam = 0;
	m_roundTime = 0;
	m_roundTimeLimit = 0;
	m_numRounds = 4;
	m_isAttacking = true;

	m_overallProgress = 0.f;

	m_overallProgressUpdated = true;
	m_localDownloading = false;
	if (isInitialising)	// allow the last set value logic to clear out the downloading icon if needed between rounds
	{
		m_localDownloadingLast = false;
		m_localDownloadedLastFrame = false;
		m_localDownloadedLastFrameLast = false;

		CGameRules *pGameRules=g_pGame->GetGameRules();
		if (pGameRules)
		{
			m_numRounds = pGameRules->GetRoundLimit();
		}
	}

	s_tmpGameStateWatch = "";

	for (int i=0; i<ARRAY_COUNT(m_flashTerminalOrderedStatusIdxs); i++)
	{
		m_flashTerminalOrderedStatusIdxs[i] = -1;
	}

	m_numFlashTerminals = 0;
}

void CHUD_AsScoreElement::UpdateData( void )
{
	IActor *pClientActor=g_pGame->GetIGameFramework()->GetClientActor();
	if(pClientActor)
	{
		CGameRules *pGameRules=g_pGame->GetGameRules();
		if(pGameRules)
		{
			IScriptTable *pGameRulesScript=pGameRules->GetEntity()->GetScriptTable();
			if(pGameRulesScript)
			{
				IGameRulesRoundsModule *pRoundsModule = pGameRules->GetRoundsModule();
				CRY_ASSERT(pRoundsModule);
				if (pRoundsModule)
				{
					int ownTeamScore = 0;
					int enemyTeamScore = 0;
					int ownScore = 0;
					int roundTime = 0;
					int ownTeam = 0;
					bool isAttacking = true;

					ownTeam = pGameRules->GetTeam(pClientActor->GetEntityId());
					if (!ownTeam)		// If we haven't got a team (just joined or in spectator mode), default to 1 (since it's only used to determine which way round to show the scores)
					{
						ownTeam = 1;
					}

					CRY_ASSERT(ownTeam == 1 || ownTeam == 2);

					int  attackingTeamId = pRoundsModule->GetPrimaryTeam();
					CRY_ASSERT(attackingTeamId > 0);

					isAttacking = (ownTeam == attackingTeamId);

					ownTeamScore = pGameRules->GetTeamsScore(ownTeam);
					enemyTeamScore = pGameRules->GetTeamsScore(1 + 2 - ownTeam);

					IGameRulesStateModule *stateModule = pGameRules->GetStateModule();
					if (!stateModule || stateModule->GetGameState() != IGameRulesStateModule::EGRS_PreGame)
					{
						roundTime = pGameRules->IsTimeLimited() ? (int)floor(pGameRules->GetRemainingGameTime()) : (int)floor(pGameRules->GetCurrentGameTime());
					}

					if (isAttacking != m_isAttacking)
					{
						m_isAttacking = isAttacking;
						m_dirtyFlags |= ECTFDF_gameState;
					}

					int timeLimit = int_round(pGameRules->GetTimeLimit()*60);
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
						roundTime = CHUDUtils::GetBetweenRoundsTimer(m_roundTime);
					}

					UpdateDirtyData(ownTeamScore, m_ownTeamScore, ECTFDF_ownTeamScore);
					UpdateDirtyData(enemyTeamScore,m_enemyTeamScore,ECTFDF_enemyTeamScore);
					//UpdateDirtyData(ownScore, m_ownScore, ECTFDF_ownScore);
					UpdateDirtyData(roundTime, m_roundTime, ECTFDF_roundTime);
					//UpdateDirtyData(timeLimit, m_roundTimeLimit, ECTFDF_roundTimeLimit);
					UpdateDirtyData(ownTeam, m_ownTeam, ECTFDF_all);

					UpdateFlash();

					BooleanFlashUpdates();
					
					m_dirtyFlags = ECTFDF_none;
				}
			}
		}
	}
}

void CHUD_AsScoreElement::UpdateFlash( void )
{
	CryFixedStringT<5> scoreStr("");

	// Scores
	if(m_dirtyFlags&ECTFDF_ownTeamScore)
	{
		CryFixedStringT<5> scoreStrCpy("");
		scoreStr.Format( "%d/%d", m_ownTeamScore, (int)m_numRounds);
		while(scoreStr.length()<=5)
		{
			scoreStrCpy = scoreStr;
			scoreStr.Format(" %s", scoreStrCpy.c_str() );
		}
		m_pOwnScoreText->SetText( scoreStr.c_str() );
	}

	if(m_dirtyFlags&ECTFDF_enemyTeamScore)
	{
		scoreStr.Format( "%d/%d", m_enemyTeamScore, (int)m_numRounds);
		m_pEnemyScoreText->SetText( scoreStr.c_str() );
	}

	// Timers
	if(m_dirtyFlags&ECTFDF_roundTime)
	{
		string stmp("");
		CHUDUtils::ConvertSecondsToTimerString(m_roundTime, &stmp, CHUDUtils::eTSF_StripZeroElements|CHUDUtils::eTSF_KeepMinutes|CHUDUtils::eTSF_SingleDigitHours );
		m_pTimeText->SetText( stmp.c_str() );
	}

	// Gamestate Prompt
	if(m_dirtyFlags&ECTFDF_gameState)
	{
		UpdateGameStatePrompt();
	}
}

void CHUD_AsScoreElement::BooleanFlashUpdates( void )
{
	// Progress
	if (m_overallProgressUpdated)
	{
		// 0 no downloading done (frame 1)
		// 1.0f completely downloaded all data (frame 100)
		const int framedId = int_round( CLAMP( (m_overallProgress*100.0f), 1.0f, 100.0f ) );
		m_pDownloadProgress->GotoAndStop(framedId);
		CryFixedStringT<5> percentText;
		percentText.Format("%.0f%%", m_overallProgress*100.f);
		m_pPercent->SetText(percentText.c_str());
	}

	// Terminal statuses
	{
		LOCAL_WARNING((m_numTerminalIdxs <= ARRAY_COUNT(m_flashTerminalInfos)), "Number of terminal indexes out of max range. Likely exceeded maximum number of Assault Intel terminals expected by Flash (%d)", (int)ARRAY_COUNT(m_flashTerminalInfos));
		LOCAL_WARNING((m_numTerminalIdxs <= ARRAY_COUNT(m_flashTerminalOrderedStatusIdxs)), "Number of terminal indexes out of max range. Likely exceeded maximum number of Assault Intel terminals expected by Flash (%d)", (int)ARRAY_COUNT(m_flashTerminalOrderedStatusIdxs));
		const int  iMax = MIN(m_numTerminalIdxs, MIN(ARRAY_COUNT(m_flashTerminalInfos), ARRAY_COUNT(m_flashTerminalOrderedStatusIdxs)));
		for (int i=0; i<iMax; i++)
		{
			bool  beingCaptured = false;

			const int  oidx = m_flashTerminalOrderedStatusIdxs[i];
			if (oidx >= 0)  // this will be -1 between rounds for a few frames whilst the capture entities are being recreated, so during that time just display the statuses as not being captured
			{
				CRY_ASSERT(oidx < ARRAY_COUNT(m_terminalInfos));
				if (oidx < ARRAY_COUNT(m_terminalInfos))
				{
					const STerminalInfo*  tinf = &m_terminalInfos[oidx];
					beingCaptured = tinf->beingCaptured;
				}
			}

			// turn on for this terminal idx
			m_flashTerminalInfos[i].UpdateState(m_isAttacking, beingCaptured);
		}
	}

	// Local downloading
	if (m_localDownloading!=m_localDownloadingLast || m_localDownloadedLastFrame != m_localDownloadedLastFrameLast)
	{
		if( m_localDownloading )
		{
			CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_OnClientInOwnedSite));
		}
		else if (m_localDownloadedLastFrame)
		{
			CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_OnClientLeftSite));
		}
		m_localDownloadingLast = m_localDownloading;
		m_localDownloadedLastFrameLast = m_localDownloadedLastFrame;
	}
}

void CHUD_AsScoreElement::UpdateGameStatePrompt()
{
	assert(m_dirtyFlags&ECTFDF_gameState);
	CGameRules *pGameRules = g_pGame->GetGameRules();
	if (pGameRules)
	{
		IGameRulesRoundsModule *pRoundsModule = pGameRules->GetRoundsModule();
		if (pRoundsModule)
		{
			if (pRoundsModule->IsRestarting() && (pRoundsModule->GetRoundEndHUDState() != IGameRulesRoundsModule::eREHS_HUDMessage))
			{
				// We're about to switch sides, flip the messages
				if (m_isAttacking)
				{
					SetGameStateMessage( CHUDUtils::LocalizeString( "@ui_msg_as_status_1", NULL, NULL ), ECTFHud_Friendly );
				}
				else
				{
					SetGameStateMessage( CHUDUtils::LocalizeString( "@ui_msg_as_status_0", NULL, NULL ), ECTFHud_Enemy );
				}
			}
			else
			{
				if (m_isAttacking)
				{
					SetGameStateMessage( CHUDUtils::LocalizeString( "@ui_msg_as_status_0", NULL, NULL ), ECTFHud_Enemy );
				}
				else
				{
					if (m_overallProgressUpdated && (m_overallProgress > 0.f))
					{
						SetGameStateMessage( CHUDUtils::LocalizeString( "@ui_msg_as_status_2", NULL, NULL ), ECTFHud_Friendly );
					}
					else
					{
						SetGameStateMessage( CHUDUtils::LocalizeString( "@ui_msg_as_status_1", NULL, NULL ), ECTFHud_Friendly );
					}
				}
			}
		}
	}
}

void CHUD_AsScoreElement::Update( float frameTime )
{
	UpdateData();

	// end of update...
	memcpy(m_terminalInfosLastFrame, m_terminalInfos, sizeof(m_terminalInfosLastFrame));
	memset(m_terminalInfos, 0, sizeof(m_terminalInfos));
	if(m_overallProgressUpdated)
	{// ie. the game state prompt also needs to be updated the frame after the overall progress has stopped updating
		m_dirtyFlags |= ECTFDF_gameState;
	}
	m_overallProgressUpdated = false;
	m_localDownloadedLastFrame = m_localDownloading;
	m_localDownloading = false;
}

void CHUD_AsScoreElement::OnHUDEvent(const SHUDEvent& event )
{
	switch (event.eventType)
	{
	case eHUDEvent_OnRoundStart:
		{
			Reset(false);
			// Deliberate fallback!
		}
	case eHUDEvent_OnRemotePlayerDeath: // Deliberate fallback
	case eHUDEvent_OnLocalPlayerDeath:
	case eHUDEvent_PlayerSwitchTeams:
	case eHUDEvent_OnGameStart:
	case eHUDEvent_OnPlayerRevive:
		{
			UpdateTeamsData();
			UpdatePlayerIcons();
		}
		break;
	case eHUDEvent_OnCaptureObjectiveNumChanged:
		{
			int  numActiveEntities = event.GetData(0).GetInt();
			int  lastActiveCount = event.GetData(1).GetInt();

			if (numActiveEntities > lastActiveCount)
			{
				int  newTerminalIdx = event.GetData(2).GetInt();
				int  newTerminalEid = event.GetData(3).GetInt();

				CRY_ASSERT(newTerminalIdx >= 0);
				LOCAL_WARNING((newTerminalIdx < ARRAY_COUNT(m_terminalEids)), "Index of new terminal out of max range. Likely exceeded maximum number of Assault Intel terminals in level (%d)", (int)ARRAY_COUNT(m_terminalEids));
				if ((newTerminalIdx >= 0) && (newTerminalIdx < ARRAY_COUNT(m_terminalEids)))
				{
					// remember: these idxs won't necessarily come in in order, so "m_numTerminalIdxs" could be "5" even though only 2 elements of m_terminalEids have been set so far
					if (newTerminalIdx >= m_numTerminalIdxs)
					{
						m_numTerminalIdxs = (newTerminalIdx + 1);
					}

					m_terminalEids[newTerminalIdx] = newTerminalEid;
					++ m_numFlashTerminals;
					InsertNewTerminalIntoOrderedStatusIdxs(newTerminalIdx);
				}
			}

			break;
		}
	case eHUDEvent_OnCaptureObjectiveRefreshEnabledState:
		{
			const int  terminalIdx = event.GetData(0).GetInt();
			const bool  enabled = event.GetData(1).GetBool();

			CRY_ASSERT(terminalIdx >= 0);
			CRY_ASSERT(terminalIdx < HUD_ASSE_NUMBER_OF_TERMINALS);
			if ((terminalIdx >= 0) && (terminalIdx < HUD_ASSE_NUMBER_OF_TERMINALS))
			{
				if (m_flashTerminalInfos[terminalIdx].m_pIcon)
				{
					m_flashTerminalInfos[terminalIdx].m_pIcon->SetVisible(enabled);
				}
			}

			break;
		}
	case eHUDEvent_OnSiteBeingCaptured:
		{
			int  terminalIdx = event.eventIntData;
			EntityId  terminalEntId = (EntityId) event.eventIntData2;
			bool  localDownloading = (event.eventIntData3 == 1);
			//float  terminalProgress = pCaptureEntity->m_captureProgress.m_progress = event.eventFloatData;
			float  overallProgress = event.eventFloat2Data;

			CRY_ASSERT(terminalIdx >= 0);
			CRY_ASSERT(terminalIdx < HUD_ASSE_NUMBER_OF_TERMINALS);

			CRY_ASSERT(terminalEntId == m_terminalEids[terminalIdx]);

			m_terminalInfos[terminalIdx].beingCaptured = 1;
			m_overallProgress = overallProgress;
			m_localDownloading = localDownloading;

			m_overallProgressUpdated = true;
			m_dirtyFlags |= ECTFDF_gameState;

			break;
		}
	case eHUDEvent_OnOverallCaptureProgressUpdate:
		{
			float  overallProgress = event.GetData(0).GetFloat();
			m_overallProgress = overallProgress;
			m_overallProgressUpdated = true;
			break;
		}
	case eHUDEvent_OnRoundAboutToStart:
		{
			m_dirtyFlags |= ECTFDF_gameState;
			break;
		}
	case eHUDEvent_SetAttackingTeam:
		{
			m_attackerTeam = (uint8)event.GetData(0).GetInt();
			UpdatePlayerIcons();
		}
		break;
	}
}

void CHUD_AsScoreElement::InsertNewTerminalIntoOrderedStatusIdxs(int newTerminalIdx)
{
	CRY_ASSERT(newTerminalIdx >= 0);
	LOCAL_WARNING((newTerminalIdx < ARRAY_COUNT(m_terminalEids)), "Index of new terminal out of max range. Likely exceeded maximum number of Assault Intel terminals in level (%d)", (int)ARRAY_COUNT(m_terminalEids));
	if ((newTerminalIdx >= 0) && (newTerminalIdx < ARRAY_COUNT(m_terminalEids)))
	{
		IEntity*  newEnt = gEnv->pEntitySystem->GetEntity(m_terminalEids[newTerminalIdx]);
		CRY_ASSERT(newEnt);
		if (newEnt)
		{
			const char*  newName = newEnt->GetName();

			if (m_numFlashTerminals > 1)
			{
				const int  numTermsExcNew = (m_numFlashTerminals - 1);  // number of active terminals, excluding this new one being inserted

				CRY_ASSERT(numTermsExcNew < ARRAY_COUNT(m_flashTerminalOrderedStatusIdxs));
				CRY_ASSERT(m_flashTerminalOrderedStatusIdxs[numTermsExcNew] == -1);
				if ((numTermsExcNew < ARRAY_COUNT(m_flashTerminalOrderedStatusIdxs)) && (m_flashTerminalOrderedStatusIdxs[numTermsExcNew] == -1))
				{
					bool  foundInsertPos = false;

					for (int i=0; i<numTermsExcNew; i++)
					{
						const int  iIdx = m_flashTerminalOrderedStatusIdxs[i];

						CRY_ASSERT(iIdx >= 0);
						CRY_ASSERT(iIdx < ARRAY_COUNT(m_terminalEids));
						if ((iIdx < 0) || (iIdx >= ARRAY_COUNT(m_terminalEids)))
						{
							continue;
						}

						const EntityId  iEid = m_terminalEids[iIdx];
						const IEntity*  iEnt = gEnv->pEntitySystem->GetEntity(iEid);

						CRY_ASSERT(iEnt);
						if (!iEnt)
						{
							continue;
						}

						const char*  iName = iEnt->GetName();

						const int  nameCmp = stricmp(newName, iName);
						if (nameCmp <= 0)
						{
							CRY_ASSERT_MESSAGE((m_flashTerminalOrderedStatusIdxs[i] != newTerminalIdx), string().Format("Trying to add terminal idx=%d name='%s' into ordered status idxs array multiple times", newTerminalIdx, newName));
							if (m_flashTerminalOrderedStatusIdxs[i] != newTerminalIdx)
							{
								for (int j=numTermsExcNew; j>i; j--)
								{
									CRY_ASSERT(m_flashTerminalOrderedStatusIdxs[j - 1] >= 0);
									m_flashTerminalOrderedStatusIdxs[j] = m_flashTerminalOrderedStatusIdxs[j - 1];
								}

								m_flashTerminalOrderedStatusIdxs[i] = newTerminalIdx;
							}

							foundInsertPos = true;  // it's important this is set to true even if the error checking in this block means the insert doesn't actually happen
							break;
						}
					}

					if (!foundInsertPos)
					{
						// didn't find a pos to insert into, so append to end instead
						m_flashTerminalOrderedStatusIdxs[numTermsExcNew] = newTerminalIdx;
					}
				}
			}
			else
			{
				CRY_ASSERT(m_numFlashTerminals == 1);  // this is the first objective being sent to the HUD
				m_flashTerminalOrderedStatusIdxs[0] = newTerminalIdx;
			}
		}
	}
}

void CHUD_AsScoreElement::SetGameStateMessage( const char* msg, const EMessageStates state )
{
	CRY_TODO( 24, 05, 2010, "Gamestate Message State update");
	m_pGameStateText->SetText( msg );
}

void CHUD_AsScoreElement::UpdatePlayerIcons()
{
	if (((int)m_localTeam) == 1)
	{
		UpdateIconsTeam(1, m_alivePlayersTeam1, m_alivePlayersTeam1 + m_deadPlayersTeam1, m_playerIconsTeam1Array);
		UpdateIconsTeam(2, m_alivePlayersTeam2, m_alivePlayersTeam2 + m_deadPlayersTeam2, m_playerIconsTeam2Array);
	}
	else
	{
		UpdateIconsTeam(2, m_alivePlayersTeam2, m_alivePlayersTeam2 + m_deadPlayersTeam2, m_playerIconsTeam1Array);
		UpdateIconsTeam(1, m_alivePlayersTeam1, m_alivePlayersTeam1 + m_deadPlayersTeam1, m_playerIconsTeam2Array);
	}
}

void CHUD_AsScoreElement::UpdateIconsTeam( int team, uint8 alivePlayersTeam, uint8 totalPlayersTeam, IFlashVariableObject ** pPlayerIconsArray )
{
	CryFixedStringT<16> teamName;
	CryFixedStringT<32> frameName;
	if (team == m_attackerTeam)
	{
		teamName = "hunter";
	}
	else
	{
		teamName = "marine";
	}
	
	for (int j=0; j < MAX_PLAYERS_TEAM; ++j)
	{
		if (j < alivePlayersTeam)
		{
			if (((int)m_localTeam) == team)
			{
				frameName.Format("%s_blue", teamName.c_str());
			}
			else
			{
				frameName.Format("%s_red", teamName.c_str());
			}
		}
		else if (j < (totalPlayersTeam))
		{
			frameName.Format("%s_dead", teamName.c_str());
		}
		else
		{
			frameName.Format("%s_fade", teamName.c_str());
		}
	
		pPlayerIconsArray[j]->GotoAndStop(frameName.c_str());
	}
}

void CHUD_AsScoreElement::UpdateTeamsData()
{
	m_deadPlayersTeam1 = m_deadPlayersTeam2 = m_alivePlayersTeam2 = m_alivePlayersTeam1 = 0;

	const EntityId localActorId = g_pGame->GetIGameFramework()->GetClientActorId();

	CGameRules * pGameRules = g_pGame->GetGameRules();
	if (pGameRules)
	{
		m_localTeam = pGameRules->GetTeam(localActorId);
		IGameRulesPlayerStatsModule*  pPlayStatsMo = pGameRules->GetPlayerStatsModule();
		if (pPlayStatsMo)
		{
			uint8 * pAlivePlayers = &m_alivePlayersTeam1;
			uint8 * pDeadPlayers  = &m_deadPlayersTeam1;
			for (int i=1; i<=2; ++i)
			{
				CGameRules::TPlayers players;
				pGameRules->GetTeamPlayers(i, players);
				CGameRules::TPlayers::const_iterator endit  = players.end();
				for (CGameRules::TPlayers::const_iterator it = players.begin();
							endit != it; ++it)
				{
					CPlayer *pPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(*it));
					if (pPlayer)
					{
						const SGameRulesPlayerStat *pStat = pPlayStatsMo->GetPlayerStats(*it);
						if (pStat)
						{
							if (pStat->flags & SGameRulesPlayerStat::PLYSTATFL_HASSPAWNEDTHISROUND)
							{
								if (pPlayer->IsDead())
								{
									++(*pDeadPlayers);
								}
								else
								{
									++(*pAlivePlayers);
								}
							}
						}
					}
				}
				pAlivePlayers = &m_alivePlayersTeam2;
				pDeadPlayers  = &m_deadPlayersTeam2;
			}
		}
	}
}


#undef LOCAL_WARNING
