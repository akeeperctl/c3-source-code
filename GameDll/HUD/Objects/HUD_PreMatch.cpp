#include "StdAfx.h"
#include "HUD_PreMatch.h"
#include "HUD/HUDUtils.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDTypes.h"

#include "GameRules.h"
#include "Utility/StringUtils.h"

#include "Player.h"
#include "GameRulesModules/IGameRulesSpectatorModule.h"
#include "GameRulesModules/IGameRulesSpawningModule.h"
#include "GameRulesModules/IGameRulesStateModule.h"
#include "GameRulesModules/IGameRulesRoundsModule.h"
#include "GameRulesModules/IGameRulesObjectivesModule.h"
#include "GameRulesModules/GameRulesObjective_Predator.h"

//--------------------------------------------------------------------

#define NUMBER_OF_COUNTDOWN_FRAMES 100

#undef DEBUG_TAGNAMES
#if ENABLE_HUD_EXTRA_DEBUG
#include "HUD/HUDCVars.h"
#include "Utility/CryWatch.h"
#define DEBUG_PREMATCH(...) { HUD_CRYDEBUGWATCH( hud_prematch_debug, "<PreMatch> ", __VA_ARGS__ ); }
#else
#define DEBUG_PREMATCH(...) {}
#endif

//--------------------------------------------------------------------

CHUD_PreMatch::CHUD_PreMatch()
: m_topMessage("")
, m_prematchCountdownStartAudio(INVALID_AUDIOSIGNAL_ID)
, m_lateJoinAudio(INVALID_AUDIOSIGNAL_ID)
, m_voGameCountDownRoot(NULL)
, m_voTopText(NULL)
, m_voTimeText(NULL)
, m_invCountdownTimerStart(-1.0f)
, m_countdownDuration(0.0f)
, m_timeLeftTilZero(0.0f)
, m_forceRespawnTimer(-1.f)
, m_timeAnimFrame(0)
, m_countdownTimePlayed(0)
, m_inActiveHudState(false)
, m_prematchIsVisible(false)
, m_state((TPreMatchState)eCDTInvalid)
, m_dirty((TDirtyFlags)(eCDDF_None))
, m_bShowingSuicidePenalty(false)
{
	//...
	m_countdownSignal.SetSignal("PrematchCountdown");
	m_countdownLoopSignal.SetSignal("PrematchLoopCountdown");
	CGameAudio* pGameAudio = g_pGame->GetGameAudio();
	assert(pGameAudio);
	if(pGameAudio)
	{
		m_prematchCountdownStartAudio = pGameAudio->GetSignalID("PrematchCountdownStart");
		m_lateJoinAudio = pGameAudio->GetSignalID("StartGameAssaultLateJoin_gui");
	}
}

CHUD_PreMatch::~CHUD_PreMatch()
{
	//...
}

void CHUD_PreMatch::Init( void )
{
	IHUDAsset* pAsset = GetFirstAsset();
	HUD_FLASHVAROBJ_REG( pAsset, "GameStartCountDown", m_voGameCountDownRoot );
	HUD_FLASHVAROBJ_REG( pAsset, "GameStartCountDown.Text", m_voTopText );
	HUD_FLASHVAROBJ_REG( pAsset, "GameStartCountDown.TextTimer", m_voTimeText );
}

void CHUD_PreMatch::PreDelete( void )
{
	HUD_FLASHOBJ_SAFERELEASE( m_voGameCountDownRoot );
	HUD_FLASHOBJ_SAFERELEASE( m_voTopText );
	HUD_FLASHOBJ_SAFERELEASE( m_voTimeText );
}


void CHUD_PreMatch::Update( float frameTime )
{
	assert(!gEnv->IsEditor());


	CGameRules *pGameRules = g_pGame->GetGameRules();
	assert(pGameRules);
	if( pGameRules )
	{
		switch(m_state)
		{
		case eCDTRespawn :
			{
				IGameRulesSpawningModule* pSpawningModule = pGameRules->GetSpawningModule();
				if(pSpawningModule)
				{
					CActor* pLocalActor = static_cast< CActor* >( g_pGame->GetIGameFramework()->GetClientActor() );
					if( pLocalActor && pLocalActor->IsPlayer() && pLocalActor->IsDead() )
					{
						assert(ShouldDoReviveTimer(pLocalActor, pGameRules, pSpawningModule) || (m_forceRespawnTimer >= 0.f));
						float timeUntilSpawn = 0.f;
						if (m_forceRespawnTimer >= 0.f)
						{
							timeUntilSpawn = m_forceRespawnTimer;
							m_forceRespawnTimer -= frameTime;
						}
						else
						{
							timeUntilSpawn = GetTimeUntilSpawn(pLocalActor, pSpawningModule);
						}
						DoRespawnTimer(pSpawningModule, timeUntilSpawn);
					}
				}
			}
			break;
		case eCDTPreMatchWaitingForPlayers:
			//-- Do nothing for now.
			break;
		case eCDTPreMatchCountdown:      // fall-through intentional
		case eCDTNewRoundCountdown:
			{
				DoGameAndRoundsStartTimer(frameTime, pGameRules);
			}
			break;
		case eCDTGameResumeCountdown: 
			{
				const float timeElapsedSinceStart = m_countdownDuration-m_timeLeftTilZero;
				assert(timeElapsedSinceStart>0.0f);
				SetTimerFlash(timeElapsedSinceStart, m_countdownDuration, m_invCountdownTimerStart);
			}
			break;
		case eCDTLateJoin:
			{
				CGameRules* pNewGameRules = g_pGame->GetGameRules();
				if(pNewGameRules != NULL)
				{
					CRY_ASSERT_MESSAGE( (pNewGameRules->GetGameMode() == eGM_Assault), "Wasn't expecting a DisplayLateJoinMessage HUD Event for this game-mode!");

					const float timeLeftInGame = (pNewGameRules->IsTimeLimited()) ? pNewGameRules->GetRemainingGameTime() : pNewGameRules->GetCurrentGameTime();
					m_timeLeftTilZero = timeLeftInGame;

					if(m_countdownDuration<timeLeftInGame)
					{
						InitialiseTimers(NULL, timeLeftInGame); // should update timers and percentages but _not_ the text.
					}

					const float timeElapsedSinceStart = m_countdownDuration-timeLeftInGame;
					assert(timeLeftInGame>0.0f);
					SetTimerFlash(timeElapsedSinceStart, m_countdownDuration, m_invCountdownTimerStart);
				}
				else
				{
					Reinit();
				}
			}
			break;

		case eCDTCantRespawnYet:
		case eCDTInvalid :
			// do nothing
			break;
		default:
			CRY_ASSERT_MESSAGE( 0, string().Format("invalid state '%d' requested", m_state ).c_str());
			Reinit();
			break;
		}
	}

	DEBUG_PREMATCH( "m_topMessage is %s", m_topMessage.c_str() );
	DEBUG_PREMATCH( "m_timeText is %s", m_timeText.c_str() );
	DEBUG_PREMATCH( "m_timeAnimFrame is %d", m_timeAnimFrame );
	DEBUG_PREMATCH( "m_prematchIsVisible is %d", m_prematchIsVisible );
	DEBUG_PREMATCH( "m_invCountdownTimerStart is %.2fs", m_invCountdownTimerStart );
	DEBUG_PREMATCH( "m_countdownDuration is %.2fs", m_countdownDuration );
	DEBUG_PREMATCH( "m_timeLeftTilZero is %.2fs", m_timeLeftTilZero );
	DEBUG_PREMATCH( "m_state is %d", m_state );

	if(m_dirty)
	{
		if(m_dirty&eCDDF_TopMessage)
		{
			m_voTopText->SetText(m_topMessage.c_str());
			DEBUG_PREMATCH( "Setting m_topMessage to %s", m_topMessage.c_str() );
		}

		if(m_dirty&eCDDF_TimeText)
		{
			m_voTimeText->SetText( m_timeText.c_str() );
			DEBUG_PREMATCH( "Setting m_timeText to %s", m_timeText.c_str() );
		}
		
		if(m_dirty&eCDDF_TimeAnim)
		{
			m_voGameCountDownRoot->GotoAndStop(m_timeAnimFrame);
			DEBUG_PREMATCH( "Setting m_timeAnimFrame to %d", m_timeAnimFrame );
		}

		if(m_dirty&eCDDF_Visible)
		{
			SetVisible(m_inActiveHudState&&m_prematchIsVisible);
			DEBUG_PREMATCH( "Setting m_prematchIsVisible to %d", m_prematchIsVisible );
		}
		
		m_dirty = eCDDF_None;
	}

	GetFirstAsset()->Update(frameTime);
}

void CHUD_PreMatch::DoGameAndRoundsStartTimer(const float ftime, CGameRules *pGameRules)
{
	DEBUG_PREMATCH( "DoGameAndRoundsStartTimer" );

	assert( (m_state==eCDTPreMatchCountdown) || (m_state==eCDTNewRoundCountdown) );

	const float timeLeftTilZero = m_timeLeftTilZero - ftime;
	m_timeLeftTilZero = timeLeftTilZero;

	const float timeElapsedSinceStart = m_countdownDuration - timeLeftTilZero;
	assert(m_countdownDuration > 0.0f); // should _never_ be 0 when in the correct state.
	const float timeLeftParam = clamp_tpl(timeElapsedSinceStart*__fres(m_countdownDuration), 0.0f, 1.0f);

	// Sounds
	{
		const EntityId gameRulesEntityId = g_pGame->GetGameRules() ? g_pGame->GetGameRules()->GetEntityId() : 0;
		
		const static float k_soundOffset = 0.0f;
		const int iTimeElapsed = (int) floorf(timeElapsedSinceStart - k_soundOffset);
		if(iTimeElapsed >= m_countdownTimePlayed)
		{
			CAudioSignalPlayer::SPlaybackParams playbackParams;
			playbackParams.AddRtpc("mp_timeleft", timeLeftParam);
			m_countdownSignal.Play(gameRulesEntityId, playbackParams);
			m_countdownTimePlayed = iTimeElapsed + 1;
		}

		m_countdownLoopSignal.SetRtpc(gameRulesEntityId, CAudioSignalPlayer::SRtpcParam::Create("mp_timeleft", timeLeftParam));
	}

	if(timeElapsedSinceStart>0.0f)
	{
		SetTimerFlash(timeElapsedSinceStart, m_countdownDuration, m_invCountdownTimerStart);
	}
	else
	{
		Reinit(); // done
	}
}

float CHUD_PreMatch::GetTimeUntilSpawn(CActor* pLocalActor, const IGameRulesSpawningModule* pSpawningModule) const
{
	const CPlayer* pPlyr = static_cast<CPlayer*>(pLocalActor);
	const float deathTime = pPlyr->GetDeathTime();
	if (deathTime > 0.f)
	{
		CGameRules *pGameRules = g_pGame->GetGameRules();
		const int  playerTeam = pPlyr->GetTeamWhenKilled();
		const float autoReviveTime = pSpawningModule->GetTimeFromDeathTillAutoReviveForTeam(playerTeam) + pSpawningModule->GetPlayerAutoReviveAdditionalTime(pLocalActor);
		assert(autoReviveTime > 0.f);

		const float curTime = gEnv->pTimer->GetFrameStartTime().GetSeconds();

		const float timeBeenDeadFor = (curTime - deathTime);
		//JAT - 0.001f to stop divide by zero errros
		const float timeUntilAutoRevive = MAX(0.001f, (autoReviveTime - timeBeenDeadFor));
		return timeUntilAutoRevive;
	}

	return 0.0f;
}

void CHUD_PreMatch::DoRespawnTimer(const IGameRulesSpawningModule* pSpawningModule, float fTimeUntilRespawn)
{
	DEBUG_PREMATCH( "DoRespawnTimer" );

	const float timeUntilSpawn = fTimeUntilRespawn;

	if(timeUntilSpawn>0.0f)
	{
		const float timeElapsedSinceStart = m_countdownDuration - timeUntilSpawn;
		m_timeLeftTilZero = timeElapsedSinceStart;
		SetTimerFlash(timeElapsedSinceStart, m_countdownDuration, m_invCountdownTimerStart);
	}
	else
	{
		// respawn should be done now, reset
		Reinit(); // done.
	}
}

void CHUD_PreMatch::SetFlash(const char* const titleText, const float timeElapsedSinceStart, const float totalSeconds, const float invTotalSeconds)
{
	// TEXT
	if(titleText)
	{
		SetTopText(titleText);
	}
	
	SetTimerFlash(timeElapsedSinceStart, totalSeconds, invTotalSeconds);
}

void CHUD_PreMatch::SetTimerFlash(const float timeElapsedSinceStart, const float totalSeconds, const float invTotalSeconds)
{
	// CLOCK TEXT
	const int timeLeftTillEnd = max( int_ceil(totalSeconds-timeElapsedSinceStart), 1 );
	string timeLeftString;

	if(timeLeftTillEnd>60.0f)
	{
		CHUDUtils::ConvertSecondsToTimerString(timeLeftTillEnd, &timeLeftString, CHUDUtils::eTSF_StripZeroElements|CHUDUtils::eTSF_SingleDigitHours );
	}
	else
	{
		timeLeftString.Format("%d",timeLeftTillEnd);
	}

	if(m_state!=eCDTGameResumeCountdown)
	{
		SetTimeText( timeLeftString.c_str());
	}
	else
	{
		SetTimeText( CHUDUtils::LocalizeString("@mp_GameResumingCountdown", timeLeftString.c_str(), NULL) );
	}

	// CLOCK :
	// frame 1 is full     -- start (timeElapsedSinceStart==0) (timeLeftTillEnd==totalSeconds)
	// frame n is partial      ---- % == (timeElapsedSinceStart/totalSeconds)*100
	// frame 100 is empty  -- end   (timeElapsedSinceStart==totalSeconds) (timeLeftTillEnd==0)
	const float percentageTimeElapsedSinceStart = timeElapsedSinceStart * invTotalSeconds;
	const int frameId = int_round( clamp_tpl<float>(percentageTimeElapsedSinceStart,1,NUMBER_OF_COUNTDOWN_FRAMES) );
	SetTimeAnimFrame(frameId);
}

float CHUD_PreMatch::ShouldDoReviveTimer(CActor* pLocalActor, CGameRules *pGameRules, IGameRulesSpawningModule* pSpawningModule) const 
{
	//CryLog("CHUD_PreMatch::ShouldDoReviveTimer()");

	const bool forceInstantRevive = (g_pGameCVars->g_spectate_DisableDead != 0);
	if( !forceInstantRevive )
	{
		IGameRulesStateModule*  stateModule = g_pGame->GetGameRules()->GetStateModule();
		const bool inValidGameState = stateModule ? ( stateModule->GetGameState() != IGameRulesStateModule::EGRS_PostGame) : true; /* if the state module is true then default to true, not sure why this would be the case, but I'm preserving previous behaviour */

		if( inValidGameState )
		{
			const IGameRulesSpectatorModule* specmod = pGameRules->GetSpectatorModule();
			const float timeUntilStartSpectating = (specmod ? specmod->GetTimeFromDeathTillAutoSpectate() : 0.f);

			if( (timeUntilStartSpectating > 0.f) )
			{
				//CActor::EActorSpectatorMode spectatorMode = (CActor::EActorSpectatorMode)pLocalActor->GetSpectatorMode();
				//const bool spectatorModeIsValid = (spectatorMode > CActor::eASM_None);
				CActor::EActorSpectatorState specatorState = (CActor::EActorSpectatorState)pLocalActor->GetSpectatorState();
				const bool spectatorStateIsValid = ( specatorState== CActor::eASS_Ingame) || ( specatorState== CActor::eASS_ForcedEquipmentChange);

				if( /*spectatorModeIsValid &&*/ spectatorStateIsValid )
				{
					const int numLives=pSpawningModule->GetNumLives();
					const int remainingLives=pSpawningModule->GetRemainingLives(pLocalActor->GetEntityId());

					bool isSuddenDeath=false;
					IGameRulesRoundsModule *pRoundsModule = pGameRules->GetRoundsModule();
					if (pRoundsModule)
					{
						isSuddenDeath = pRoundsModule->IsInSuddenDeath();
					}
					
					const bool hasLivesLeft = (numLives == 0 || remainingLives > 0);

					//CryLog("CHUD_PreMatch::ShouldDoReviveTimer() numLives=%d; remainingLives=%d; hasLivesLeft=%d", numLives, remainingLives, hasLivesLeft);

					if(hasLivesLeft && !isSuddenDeath)
					{
						// can spawn
						EntityId localPlayerEntityId = pLocalActor->GetEntityId();
						const IGameRulesObjectivesModule *pObjectives = pGameRules->GetObjectivesModule();
						const bool canLocalPlayerSpawn = pSpawningModule->CanPlayerSpawnThisRound(localPlayerEntityId) && (!pObjectives || pObjectives->CanPlayerRevive(localPlayerEntityId));
						if(canLocalPlayerSpawn)
						{
							const int  localPlayerTeam = pGameRules->GetTeam(localPlayerEntityId);
							const float autoReviveTime = pSpawningModule->GetTimeFromDeathTillAutoReviveForTeam(localPlayerTeam) + pSpawningModule->GetPlayerAutoReviveAdditionalTime(pLocalActor);
							return autoReviveTime;
						}
					}
				}
			}
		}
	}
	return 0.0f;
}

void CHUD_PreMatch::Draw( void )
{
	if (gEnv->IsEditor())
	{
		return;
	}

	GetFirstAsset()->Draw();
}

void CHUD_PreMatch::OnHUDEvent(const SHUDEvent& hudEvent )
{
	switch( hudEvent.eventType )
	{
	case eHUDEvent_OnUpdate: // keep first as most likely event to receive. 
		{
			const bool tickBecauseHidden = (!m_inActiveHudState);
			if(tickBecauseHidden)
			{
				const bool inValidStateToTick = (m_state!=eCDTInvalid);
				if(inValidStateToTick)
				{
					// Always update the count-down timer when the game is
					// in a prematch state other than mp_welcome_screen i.e. 
					// pre-game-menu with load-out selection - when NOT in 
					// an active state but the time HAS started/Not ended.
					const float frameTime = hudEvent.eventFloatData;
					Update(frameTime);
				}
			}
		}
		break;
	case eHUDEvent_SuicidePenalty:
		{
			CGameRules *pGameRules = g_pGame->GetGameRules();
			if( pGameRules )
			{
				IGameRulesSpawningModule* pSpawningModule = pGameRules->GetSpawningModule();
				if(pSpawningModule)
				{
					CActor* pLocalActor = static_cast< CActor* >( g_pGame->GetIGameFramework()->GetClientActor() );
					const float respawnTime = ShouldDoReviveTimer(pLocalActor, pGameRules, pSpawningModule);

					m_bShowingSuicidePenalty = true;
					if (respawnTime > 0.f)
					{
						const char * msg = "@mp_suicide_penalty";
						InitialiseTimers(msg, respawnTime);
						SetState(eCDTRespawn);
					}
					else
					{
						const char * msg = "@mp_suicide_penalty_no_respawn";
						SetTopText(msg);
						SetTimeText("");
						SetTimeAnimFrame(1);
						SetState(eCDTCantRespawnYet);
					}
				}
			}
		}
		break;
	case eHUDEvent_OnLocalPlayerDeath:
	case eHUDEvent_OnLocalPlayerCanNowRespawn:
		{
			if (!m_bShowingSuicidePenalty)
			{
				assert(m_state==eCDTInvalid);
				CGameRules *pGameRules = g_pGame->GetGameRules();
				if( pGameRules )
				{
					IGameRulesSpawningModule* pSpawningModule = pGameRules->GetSpawningModule();
					if(pSpawningModule)
					{
						CActor* pLocalActor = static_cast< CActor* >( g_pGame->GetIGameFramework()->GetClientActor() );
						const float respawnTime = ShouldDoReviveTimer(pLocalActor, pGameRules, pSpawningModule);

						CGameRulesObjective_Predator *pPredatorObjectives = NULL;
						bool bPredatorEndRoundNoRespawn = false;
						if (pGameRules->GetGameMode() == eGM_Gladiator)
						{
							pPredatorObjectives = static_cast<CGameRulesObjective_Predator * >(pGameRules->GetObjectivesModule());
							if (pPredatorObjectives)
							{
								bPredatorEndRoundNoRespawn = pGameRules->IsTimeLimited() && ((pGameRules->GetRemainingGameTime() - respawnTime) < (pPredatorObjectives->GetMinimalReviveTime()));
							}
						}
	
						CryLog("CHUD_PreMatch::OnHUDEvent() eHUDEvent_OnLocalPlayerDeath - respawnTime=%f", respawnTime);
						if(!bPredatorEndRoundNoRespawn && (respawnTime>0.0f))
						{
							const char* respawningText = CHUDUtils::LocalizeString( "@ui_msg_spawn_preparingtoauto" );
	
							CryLog("CHUD_PreMatch::OnHUDEvent() eHUDEvent_OnLocalPlayerDeath - going into respawn state");
	
							InitialiseTimers(respawningText, respawnTime);
	
							SetState(eCDTRespawn);
						}
						else
						{
							// can't spawn
							const bool midGameJoinsAllowed = pSpawningModule->CanPlayerSpawnThisRound(pLocalActor->GetEntityId());
							if(!midGameJoinsAllowed)
							{
								DisplayCantSpawnMessage();
							}
							else if (pGameRules->GetGameMode() == eGM_Gladiator)
							{
								if (bPredatorEndRoundNoRespawn)
								{
									IGameRulesRoundsModule *pRoundsModule = pGameRules->GetRoundsModule();
									if (pRoundsModule && (pRoundsModule->GetRoundsRemaining() == 0))
									{
										const char* msg = "@mp_predator_last_round";

										SetTopText(msg);
										SetTimeText("");
										SetTimeAnimFrame(1);

										SetState(eCDTCantRespawnYet);
									}
									else
									{
										DisplayCantSpawnMessage();
									}
								}
								else
								{
									const char* msg = "@ui_msg_pr_cant_spawn";

									SetTopText(msg);
									SetTimeText("");
									SetTimeAnimFrame(1);

									SetState(eCDTCantRespawnYet);
								}
							}
						}
					}
				}
			}
		}
		break;
	case eHUDEvent_OnSpawn:
		{
			m_bShowingSuicidePenalty = false;
			CGameRules *pGameRules = g_pGame->GetGameRules();
			if (!pGameRules ||  !pGameRules->IsPrematchCountDown())
			{
				Reinit();
			}
		}
		break;
	case eHUDEvent_OnUpdateGameStartMessage:
		{
			CGameRules *pGameRules = g_pGame->GetGameRules();
			if( pGameRules )
			{
				const float timeTillStartInSeconds = max(FLT_EPSILON, hudEvent.GetData(0).GetFloat());
				const EPreGameCountdownType countdownType = static_cast<EPreGameCountdownType>(hudEvent.GetData(1).GetInt());

				switch (countdownType)
				{
					case ePreGameCountdown_WaitingForPlayers:
					{
						if (m_state == eCDTInvalid)
						{
							IGameRulesStateModule *pStateModule = pGameRules->GetStateModule();
							const bool isPreMatch = pStateModule != NULL && (pStateModule->GetGameState() == IGameRulesStateModule::EGRS_PreGame);
							
							assert(isPreMatch);

							const char* msg = CHUDUtils::LocalizeString("@ui_menu_gamelobby_waiting_for_players");
							assert(msg);

							SetTopText(msg);
							SetTimeText("");
							SetTimeAnimFrame(1);
							SetState(eCDTPreMatchWaitingForPlayers);
						}
					}
					break;

					case ePreGameCountdown_MatchStarting:
					{
						if ((m_state == eCDTInvalid) || (m_state == eCDTPreMatchWaitingForPlayers))
						{
							const char* msg = CHUDUtils::LocalizeString("@mp_GameStartingCountdown");
							assert(msg);

							InitialiseTimers(msg, timeTillStartInSeconds);

							SetState(eCDTPreMatchCountdown);
						}
						else
						{
							if (fabs(timeTillStartInSeconds - m_timeLeftTilZero) > 2.f)
							{
								// If we get more than 2 seconds out of sync, jump to the correct value
								m_timeLeftTilZero = timeTillStartInSeconds;
							}
						}
					}
					break;

					case ePreGameCountdown_RoundStarting:
					{
						if ((m_state == eCDTInvalid) || (m_state == eCDTPreMatchWaitingForPlayers) || (m_state == eCDTLateJoin) || (m_state == eCDTRespawn) || (m_state == eCDTCantRespawnYet))
						{
							IGameRulesStateModule *pStateModule = pGameRules->GetStateModule();
							IGameRulesRoundsModule *pRoundsModule = pGameRules->GetRoundsModule();
							const bool isPreMatch = pStateModule && (pStateModule->GetGameState() == IGameRulesStateModule::EGRS_PreGame);
							const char* msg = NULL;

							if (pRoundsModule)
							{
								char round[4] = "1"; // Default is Round 1 starting
								if(!isPreMatch)
								{
									// Round x starting
									const int roundNumber = pRoundsModule->GetRoundNumber() + 2;		// +2 since round number hasn't increased yet and counts from 0
									CRY_ASSERT(roundNumber < 1000);
									sprintf_s(round, 4, "%d", roundNumber);
								}
						
								msg = CHUDUtils::LocalizeString("@mp_RoundStartingCountdown", round);
							}
							else
							{
								assert(isPreMatch);
								msg = CHUDUtils::LocalizeString("@mp_GameStartingCountdown");
							}

							assert(msg);
							InitialiseTimers(msg, timeTillStartInSeconds);

							SetState(eCDTNewRoundCountdown);
						}
						else
						{
							if (fabs(timeTillStartInSeconds - m_timeLeftTilZero) > 2.f)
							{
								// If we get more than 2 seconds out of sync, jump to the correct value
								m_timeLeftTilZero = timeTillStartInSeconds;
							}
						}
					}
					break;

					default:
					{
						CRY_ASSERT(!"eHUDEvent_OnUpdateGameStartMessage: Unknown countdownType!");
						SetState(eCDTInvalid);
					}
					break;
				}
			}
			else
			{
				SetState(eCDTInvalid);
			}

			break;
		}
	case eHUDEvent_OnGameStart :
	case eHUDEvent_OnPrematchFinished :
	case eHUDEvent_OnRoundStart :	//intentional fall through
		{
			// going from pre-match/between-round to in-game.
			//m_countdownLoopSignal.Stop();
			CAudioSignalPlayer::JustPlay(m_prematchCountdownStartAudio, ZERO);
			Reinit();
			break;
		}
	case eHUDEvent_OnUpdateGameResumeMessage :
		{
			const float countdownTimer = static_cast<float>(hudEvent.GetData(0).GetInt());

			if(m_state==eCDTInvalid)
			{
				InitialiseTimers( "", countdownTimer);
				SetState(eCDTGameResumeCountdown);
			}

			if ((countdownTimer - m_timeLeftTilZero) > 2.f)
			{
				// If we get more than 2 seconds out of sync, jump to the correct value
				m_timeLeftTilZero = countdownTimer;
			}
			break;
		}
	case eHUDEvent_DisplayLateJoinMessage:
		{
			assert( hudEvent.GetDataSize() == 0 );
			// may get sent several times : assert( m_state==eCDTInvalid );
			DisplayCantSpawnMessage();
		}
		break;
	case eHUDEvent_ForceRespawnTimer:
		{
			if (m_state == eCDTCantRespawnYet)
			{
				float timeUntilRespawn = hudEvent.GetData(0).GetFloat();
				m_forceRespawnTimer = timeUntilRespawn;

				const char* respawningText = CHUDUtils::LocalizeString( "@ui_msg_spawn_preparingtoauto" );
				InitialiseTimers(respawningText, timeUntilRespawn);

				SetState(eCDTRespawn);
			}
		}
		break;
	default:
		HUDWarning("Unhandled event '%d'", hudEvent.eventType);
		break;
	}
}

void CHUD_PreMatch::DisplayCantSpawnMessage()
{
	CGameRules* pGameRules = g_pGame->GetGameRules();
	if(pGameRules)
	{
		CRY_ASSERT_MESSAGE( (pGameRules->GetGameMode() == eGM_Assault), "Wasn't expecting a DisplayLateJoinMessage HUD Event for this game-mode!");

		const float timeLeftInGame = (pGameRules->IsTimeLimited()) ? pGameRules->GetRemainingGameTime() : pGameRules->GetCurrentGameTime();
		if(timeLeftInGame>FLT_EPSILON)
		{
			const char* msg = "@ui_msg_as_cant_spawn_until_next_round";

			InitialiseTimers(msg, timeLeftInGame);

			SetState(eCDTLateJoin);
		}
	}
};

void CHUD_PreMatch::StateActivated( const bool active )
{
	inherited::StateActivated(active&&m_prematchIsVisible);
	m_inActiveHudState = active;
}

void CHUD_PreMatch::Reinit( void )
{
	m_invCountdownTimerStart = -1.f;
	m_countdownDuration = 0.0f;
	m_countdownTimePlayed = 0;
	m_timeLeftTilZero = 0.0f;
	SetState(eCDTInvalid);
	SetVisible(false);
}

void CHUD_PreMatch::SetTopText(const char* msg)
{
	m_dirty |= eCDDF_TopMessage;
	m_topMessage = msg;
}

void CHUD_PreMatch::SetTimeText(const char* msg)
{
	m_dirty |= eCDDF_TimeText;
	m_timeText = msg;
}

void CHUD_PreMatch::SetTimeAnimFrame(const int frameId)
{
	assert(frameId>0 && frameId<=NUMBER_OF_COUNTDOWN_FRAMES);
	if(frameId!=m_timeAnimFrame)
	{
		m_dirty |= eCDDF_TimeAnim;
		m_timeAnimFrame = frameId;
	}
}

void CHUD_PreMatch::SetState(const TPreMatchState newState)
{
	if(newState!=m_state)
	{
		CryLog("CHUD_PreMatch::SetState() oldState=%d -> newState=%d", m_state, newState);

		m_state = newState;
		const bool shouldShow = (newState!=eCDTInvalid);
		if(m_prematchIsVisible != shouldShow)
		{
			m_prematchIsVisible = shouldShow;
			m_dirty |= eCDDF_Visible;
		}
	}
}

void CHUD_PreMatch::InitialiseTimers(const char* const msg, const float timerDuration)
{
	m_timeLeftTilZero = timerDuration;    // decrements over time
	m_countdownDuration = timerDuration; // fixed will stay at timerDuration
	m_countdownTimePlayed = 0;
	const float invTimeDuration = 100*__fres(timerDuration);
	m_invCountdownTimerStart = invTimeDuration; // fixed

	SetFlash(msg, 0.0f, timerDuration, invTimeDuration);
}
