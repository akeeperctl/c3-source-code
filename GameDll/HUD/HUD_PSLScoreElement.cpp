#include "StdAfx.h"
#include "HUD_PSLScoreElement.h"

#include "HUD/HUDUtils.h"
#include "HUD/IHUDAsset.h"

#include "Game.h"
#include "GameRules.h"
#include "GameRulesModules/IGameRulesStateModule.h"
#include "GameRulesModules/IGameRulesPlayerStatsModule.h"
#include "GameRulesModules/GameRulesObjective_PowerStruggle.h"
#include "Utility/CryDebugLog.h"

#define DbgLog(...) CRY_DEBUG_LOG(GAMEMODE_POWERSTRUGGLE, __VA_ARGS__)
#define DbgLogAlways(...) CRY_DEBUG_LOG_ALWAYS(GAMEMODE_POWERSTRUGGLE, __VA_ARGS__)

static const float k_maskYStart = 10.2f;
static const float k_maskEnd = -11.0f;

CHUD_PSLScoreElement::CHUD_PSLScoreElement()
: m_pPSLScoreElement(NULL),
	m_root(NULL),
	m_spear1(NULL),
	m_spear2(NULL),
	m_spear3(NULL),
	m_giantSpear(NULL),
	m_playerBar(NULL),
	m_enemyBar(NULL),
	m_gameStateText(NULL),
	m_gameTimer(NULL),
	m_gameTimerText(NULL),
	m_spear1State(CGameRulesObjective_PowerStruggle::eNHS_none),
	m_spear2State(CGameRulesObjective_PowerStruggle::eNHS_none),
	m_spear3State(CGameRulesObjective_PowerStruggle::eNHS_none),
	m_giantSpearState(CGameRulesObjective_PowerStruggle::eNHS_none),
  m_ownTeamScore(0),
  m_enemyTeamScore(0),
	m_ownTeamScoreForBar(0),
	m_enemyTeamScoreForBar(0),
  m_ownScore(0),
  m_ownTeam(0),
  m_roundTime(0),
  m_scoreLimit(0),
	m_staticTimeLimit(-1),
	m_giantSpearTeam1Charge(0.f),
	m_giantSpearTeam2Charge(0.f),
	m_firstPhaseEndScoreTeam1(-1),
	m_firstPhaseEndScoreTeam2(-1),
	m_giantSpearVisible(false),
	m_giantSpearVisibleBeingUsed(false),
	m_bForceUpdate(false)
{
	// ...
}


void CHUD_PSLScoreElement::Init( void )
{
	IHUDAsset* pAsset = GetAsset("psScoreElement");
	m_pPSLScoreElement = pAsset; 

	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_PSL", m_root );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_PSL.Spear01", m_spear1 );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_PSL.Spear02", m_spear2 );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_PSL.Spear03", m_spear3 );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_PSL.Spear04", m_giantSpear );

	// giant spear needs hiding initially
	m_giantSpearVisible=false;
	m_giantSpearVisibleBeingUsed=false;
	//m_giantSpear->SetVisible(false);

	m_root->GotoAndPlay("Phase1");

	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_PSL.PlayerBar", m_playerBar );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_PSL.EnemyBar", m_enemyBar );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_PSL.GameState.gamestatetext", m_gameStateText);
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_PSL.Timer", m_gameTimer );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_PSL.Timer.Timer.Time", m_gameTimerText );

	m_impl.Init(pAsset, "ScoreElement_PSL.CaptureBar");

	m_gameTimer->GotoAndStop("Idle");

#if 0
	m_pPSLScoreElement->Invoke( "ScoreElement_PSL.Base01.gotoAndStop", "GreyToRed" );
	m_pPSLScoreElement->Invoke( "ScoreElement_PSL.Base02.gotoAndStop", "GreyToRed" );
	m_pPSLScoreElement->Invoke( "ScoreElement_PSL.Base03.gotoAndStop", "GreyToRed" );
	m_pPSLScoreElement->SetVariable( "ScoreElement_PSL.Base01.GreyToRed.mask01._y", k_maskYStart);
	m_pPSLScoreElement->SetVariable( "ScoreElement_PSL.Base02.GreyToRed.mask01._y", k_maskYStart);
	m_pPSLScoreElement->SetVariable( "ScoreElement_PSL.Base03.GreyToRed.mask01._y", k_maskYStart);
#endif

	UpdateFlash();
}

void CHUD_PSLScoreElement::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_root);
	HUD_FLASHOBJ_SAFERELEASE(m_spear1);
	HUD_FLASHOBJ_SAFERELEASE(m_spear2);
	HUD_FLASHOBJ_SAFERELEASE(m_spear3);
	HUD_FLASHOBJ_SAFERELEASE(m_giantSpear);
	HUD_FLASHOBJ_SAFERELEASE(m_playerBar);
	HUD_FLASHOBJ_SAFERELEASE(m_enemyBar);
	HUD_FLASHOBJ_SAFERELEASE(m_gameStateText);
	HUD_FLASHOBJ_SAFERELEASE(m_gameTimer);
	HUD_FLASHOBJ_SAFERELEASE(m_gameTimerText);

	m_impl.PreDelete();
}

void CHUD_PSLScoreElement::Draw( void )
{
	m_pPSLScoreElement->Draw();
}

void CHUD_PSLScoreElement::Update( float frametime )
{
	IActor *pClientActor=g_pGame->GetIGameFramework()->GetClientActor();
	if(!pClientActor)
	{
		return;
	}

	CGameRules *pGameRules=g_pGame->GetGameRules();
	if(!pGameRules)
	{
		return;
	}

	IScriptTable *pGameRulesScript=pGameRules->GetEntity()->GetScriptTable();
	if(!pGameRulesScript)
	{
		return;
	}

	int ownTeamScore = 0;
	int enemyTeamScore = 0;
	int ownTeamScoreForBar = 0;
	int enemyTeamScoreForBar = 0;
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

	if (m_giantSpearVisible)
	{
		// giant spear charge controls teamscore
		if (ownTeam == 1)
		{
			ownTeamScoreForBar = static_cast<int>(m_giantSpearTeam1Charge * 100.f);
			enemyTeamScoreForBar = static_cast<int>(m_giantSpearTeam2Charge * 100.f);
			ownTeamScore = m_firstPhaseEndScoreTeam1;
			enemyTeamScore = m_firstPhaseEndScoreTeam2;
		}
		else
		{
			ownTeamScoreForBar = static_cast<int>(m_giantSpearTeam2Charge * 100.f);
			enemyTeamScoreForBar = static_cast<int>(m_giantSpearTeam1Charge * 100.0f);
			ownTeamScore = m_firstPhaseEndScoreTeam2;
			enemyTeamScore = m_firstPhaseEndScoreTeam1;
		}
	}
	else
	{
		// actual team score controls team score
		// Get Scores
		ownTeamScoreForBar = pGameRules->GetTeamsScore(ownTeam);
		enemyTeamScoreForBar = pGameRules->GetTeamsScore(1 + 2 - ownTeam);
		ownTeamScore = ownTeamScoreForBar;
		enemyTeamScore = enemyTeamScoreForBar;
	}

	if (pGameRules->HUDScoreElementTimerShouldCountDown())
	{
		if(m_staticTimeLimit < 0)
		{
			roundTime = pGameRules->IsTimeLimited() ? (int)floor(pGameRules->GetRemainingGameTime()) : (int)floor(pGameRules->GetCurrentGameTime());
		}
		else
		{
			roundTime = m_staticTimeLimit;
		}
	}
	scoreLimit = 100;

	IGameRulesPlayerStatsModule *pPlayerStats = pGameRules->GetPlayerStatsModule();
	const SGameRulesPlayerStat *playerStats = pPlayerStats ? pPlayerStats->GetPlayerStats(pClientActor->GetEntityId()) : NULL;
	if (playerStats)
	{
		ownScore = playerStats->kills;
	}

	if(	ownTeamScore!=m_ownTeamScore ||
		enemyTeamScore!=m_enemyTeamScore ||
		ownTeamScoreForBar != m_ownTeamScoreForBar ||
		enemyTeamScoreForBar != m_enemyTeamScoreForBar ||
		ownScore!=m_ownScore ||
		roundTime!=m_roundTime ||
		scoreLimit!=m_scoreLimit ||
		ownTeam!=m_ownTeam ||
		m_giantSpearVisible != m_giantSpearVisibleBeingUsed ||
		m_bForceUpdate )
	{
		m_ownTeamScore = ownTeamScore;
		m_enemyTeamScore = enemyTeamScore;
		m_ownTeamScoreForBar = ownTeamScoreForBar;
		m_enemyTeamScoreForBar = enemyTeamScoreForBar;
		m_ownScore = ownScore;
		m_roundTime = roundTime;
		m_scoreLimit = scoreLimit;
		m_ownTeam = ownTeam;
		UpdateFlash();
		m_bForceUpdate = false;
		m_giantSpearVisibleBeingUsed = m_giantSpearVisible; // after UpdateFlash() so we can look for this changing within UpdateFlash()
	}


	m_pPSLScoreElement->Update(frametime);
	m_impl.Update(frametime);
}

void CHUD_PSLScoreElement::UpdateFlash( void )
{
	string stmp("");
	CHUDUtils::ConvertSecondsToTimerString(m_roundTime,&stmp, CHUDUtils::eTSF_StripZeroElements|CHUDUtils::eTSF_SingleDigitHours);
	m_gameTimerText->SetText(stmp.c_str());

	if (m_giantSpearVisible)
	{
		m_pPSLScoreElement->SetVariable("ScoreElement_PSL.ScoreText1.PlayerScore.text", stmp.Format("%3d",m_ownTeamScore).c_str());
		m_pPSLScoreElement->SetVariable("ScoreElement_PSL.ScoreText1.EnemyScore.text", stmp.Format("%3d",m_enemyTeamScore).c_str());
		m_pPSLScoreElement->SetVariable("ScoreElement_PSL.ScoreText2.PlayerScore.text", stmp.Format("%3d",m_ownTeamScoreForBar).c_str());
		m_pPSLScoreElement->SetVariable("ScoreElement_PSL.ScoreText2.EnemyScore.text", stmp.Format("%3d",m_enemyTeamScoreForBar).c_str());
	}
	else
	{
		m_pPSLScoreElement->SetVariable("ScoreElement_PSL.ScoreText1.PlayerScore.text", stmp.Format("%3d",m_ownTeamScore).c_str());
		m_pPSLScoreElement->SetVariable("ScoreElement_PSL.ScoreText1.EnemyScore.text", stmp.Format("%3d",m_enemyTeamScore).c_str());
	}


	int percentOwn = 0;
	int percentEnemy = 0;
	if (m_scoreLimit != 0)
	{
		percentOwn = (int)(100.0f*(float)m_ownTeamScoreForBar/(float)m_scoreLimit);
		percentEnemy = (int)(100.0f*(float)m_enemyTeamScoreForBar/(float)m_scoreLimit);
	}
	m_playerBar->GotoAndStop(percentOwn);
	m_enemyBar->GotoAndStop(percentEnemy);

	if (m_giantSpearVisible && !m_giantSpearVisibleBeingUsed)
	{
		DbgLog("CHUD_PSLScoreElement::UpdateFlash() - goto and playing phase2");
		m_root->GotoAndPlay("Phase2");
	}
}

void CHUD_PSLScoreElement::OnHUDEvent( const SHUDEvent& event )
{
	switch( event.eventType )
	{
		case eHUDEvent_OnPowerStruggle_NodeStateChange:
		{
			const int activeNodeIdentityId = event.GetData(0).GetInt(); 
			const CGameRulesObjective_PowerStruggle::ENodeHUDState nodeHUDState = static_cast<CGameRulesObjective_PowerStruggle::ENodeHUDState>(event.GetData(1).GetInt());	// actually maps into frames in the flash

			DbgLog("CHUD_PSLScoreElement::OnHUDEvent() eHUDEvent_OnPowerStruggle_NodeStateChange - activeNodeIdentityId=%d; nodeHUDState=%d", activeNodeIdentityId, nodeHUDState);
			
			IFlashVariableObject *spearObject=NULL;
			switch (activeNodeIdentityId)
			{
				case CGameRulesObjective_PowerStruggle::eAII_spearA_id:
					spearObject=m_spear1;
					m_spear1State = nodeHUDState;
					break;
				case CGameRulesObjective_PowerStruggle::eAII_spearB_id:
					spearObject=m_spear2;
					m_spear2State = nodeHUDState;
					break;
				case CGameRulesObjective_PowerStruggle::eAII_spearC_id:
					spearObject=m_spear3;
					m_spear3State = nodeHUDState;
					break;
				default:
					CRY_ASSERT_MESSAGE(0, string().Format("error unhandled activeNodeIdentityId=%d", activeNodeIdentityId));
					break;
			}

			if (spearObject && nodeHUDState > CGameRulesObjective_PowerStruggle::eNHS_none)
			{
				spearObject->GotoAndStop(nodeHUDState);		// will this STOP still allow us to have an animating contention frame in a child on this frame?
			}
			break;
		}
		case eHUDEvent_OnPowerStruggle_GiantSpearCharge:
		{
			const float team1Charge = event.GetData(0).GetFloat();
			const float team2Charge = event.GetData(1).GetFloat();
			const int firstPhaseTeam1CaptureAmount = event.GetData(2).GetInt();
			const int firstPhaseTeam2CaptureAmount = event.GetData(3).GetInt();

			DbgLog("CHUD_PSLScoreElement::OnHUDEvent() eHUDEvent_OnPowerStruggle_GiantSpearCharge - team1Charge=%.2f; team2Charge=%.2f; firstPhaseTeam1Cap=%d; firstPhaseTeam2Cap=%d", team1Charge, team2Charge, firstPhaseTeam1CaptureAmount, firstPhaseTeam2CaptureAmount);

			if (!m_giantSpearVisible)
			{
				// This path is most likely the path that sets this to true
				m_giantSpearVisible=true;
				DisableSpearIconsForGiantSpearPhase();
			}

			m_giantSpearTeam1Charge = team1Charge;
			m_giantSpearTeam2Charge = team2Charge;
			m_firstPhaseEndScoreTeam1 = firstPhaseTeam1CaptureAmount;
			m_firstPhaseEndScoreTeam2 = firstPhaseTeam2CaptureAmount;

			break;
		}
		case eHUDEvent_OnPowerStruggle_ManageCaptureBar:
		{
			if (m_giantSpearVisible)
			{
				const EHUDPowerStruggleCaptureBarType requestedType = static_cast<EHUDPowerStruggleCaptureBarType>(event.GetData(0).GetInt());
				const float chargeAmount = event.GetData(1).GetFloat();
				const bool contention = event.GetData(2).GetBool();
				const char *str = static_cast<const char *>(event.GetData(3).GetPtr());
				
				const EHUDPowerStruggleCaptureBarType overrideType = eHPSCBT_FriendlyCaptureFromEnemy;
				m_impl.ManageCaptureBar(overrideType, chargeAmount, contention, str);
			}

			break;
		}
		case eHUDEvent_OnSetGameStateMessage:
		{
			const EGoodBadNeutralForLocalPlayer goodBad = static_cast<EGoodBadNeutralForLocalPlayer>(event.GetData(0).GetInt());         // for colours/anims
			const char* message =  static_cast<const char*>(event.GetData(1).GetPtr());

			//m_pPSLScoreElement->SetVariable("ScoreElement_PSL.GameState.gamestatetext.text", message);
			m_gameStateText->SetTextHTML(message);
			// TODO: Frame stuff for good bad or neutral.
			break;
		}
		case eHUDEvent_OnSetStaticTimeLimit:
		{
			bool success = false;
			m_staticTimeLimit = event.GetData(0).GetBool() ? event.GetData(1).GetInt() : -1;
			if(m_staticTimeLimit >= 0)
			{
				success = m_gameTimer->GotoAndPlay("Flashing");
			}
			else
			{
				success = m_gameTimer->GotoAndStop("Idle");
			}
			break;
		}
	}
}

void CHUD_PSLScoreElement::DisableSpearIconsForGiantSpearPhase()
{
	if (m_spear1State != CGameRulesObjective_PowerStruggle::eNHS_neutral)
	{
		m_spear1State =  CGameRulesObjective_PowerStruggle::eNHS_neutral;
		m_spear1->GotoAndStop(CGameRulesObjective_PowerStruggle::eNHS_neutral);
	}
	if (m_spear2State != CGameRulesObjective_PowerStruggle::eNHS_neutral)
	{
		m_spear2State =  CGameRulesObjective_PowerStruggle::eNHS_neutral;
		m_spear2->GotoAndStop(CGameRulesObjective_PowerStruggle::eNHS_neutral);
	}							
	if (m_spear3State != CGameRulesObjective_PowerStruggle::eNHS_neutral)
	{
		m_spear3State =  CGameRulesObjective_PowerStruggle::eNHS_neutral;
		m_spear3->GotoAndStop(CGameRulesObjective_PowerStruggle::eNHS_neutral);
	}							
}


#undef DbgLog
#undef DbgLogAlways