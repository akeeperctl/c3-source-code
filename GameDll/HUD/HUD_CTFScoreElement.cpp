#include "StdAfx.h"

#include "HUD_CTFScoreElement.h"

#include "Game.h"
#include "GameRules.h"
#include "GameRulesModules/IGameRulesStateModule.h"
#include "GameRulesModules/IGameRulesRoundsModule.h"
#include "GameRulesModules/IGameRulesObjectivesModule.h"
#include "Utility/CryWatch.h"
#include "HUD/HUDUtils.h"
#include "HUD/IHUDAsset.h"

void CHUD_CtfScoreElement::UpdateDirtyData( const int newi, int& oldi, const int flag )
{
	if(newi != oldi)
	{
		oldi = newi;
		m_flags |= flag;
	}
}

void CHUD_CtfScoreElement::UpdateDirtyData( const ESpawnEntityState inNewState, ESpawnEntityState& ioOldState, const int flag )
{
	if(inNewState != ioOldState)
	{
		ioOldState = inNewState;
		m_flags |= flag;
	}
}

void CHUD_CtfScoreElement::UpdateDirtyData( const float newf, float& oldf, const int flag )
{
	if( (fabs(newf-oldf)> FLT_EPSILON ) )
	{
		oldf = newf;
		m_flags |= flag;
	}
}

void CHUD_CtfScoreElement::UpdateScoreFlash( const int ifdirty, const int newi, IFlashVariableObject* pFlashObjText, IFlashVariableObject* pFlashObjbar)
{
	if( m_flags&ifdirty)
	{
		string tmp;
		tmp.Format("%d", newi);
		pFlashObjText->SetText(tmp.c_str());
		//const int percentage = CLAMP(((m_scoreLimit > 0) ? ((100 * newi) / m_scoreLimit) : 1), 1, 100);
		//pFlashObjbar->GotoAndStop(percentage);
	}
}

CHUD_CtfScoreElement::CHUD_CtfScoreElement()
: m_ownFlag(NULL)
, m_enemyFlag(NULL)
, m_ownFlagStateText(NULL)
, m_enemyFlagStateText(NULL)
, m_ownScoreText(NULL)
, m_enemyScoreText(NULL)
, m_ownScoreProgbar(NULL)
, m_enemyScoreProgbar(NULL)
, m_time(NULL)
, m_gameState(NULL)
, m_flags((int8)eAll)
{
	m_pPlayer = NULL;

	m_ownTeamScore = 0;
	m_enemyTeamScore = 0;
	m_ownTeam = 0;
	m_roundTime = 0;
	m_scoreLimit = 0;
	m_carryingEnemyFlag = false;

	for (int i=0; i<3; i++)
	{
		m_flagEntityState[i]=eSES_Unknown;
		m_lastFlagEntityState[i]=eSES_Unknown;
		m_flagEntityId[i]=0;
	}
}

CHUD_CtfScoreElement::~CHUD_CtfScoreElement()
{

}

void CHUD_CtfScoreElement::Init( void )
{
	m_pPlayer = GetAsset("ctfScoreElement");

	HUD_FLASHVAROBJ_REG( m_pPlayer, "ScoreElement_CTF.EnemyFlag", m_enemyFlag );
	HUD_FLASHVAROBJ_REG( m_pPlayer, "ScoreElement_CTF.OwnFlag", m_ownFlag );
	HUD_FLASHVAROBJ_REG( m_pPlayer, "ScoreElement_CTF.EnemyFlag.FlagState", m_enemyFlagStateText );
	HUD_FLASHVAROBJ_REG( m_pPlayer, "ScoreElement_CTF.OwnFlag.FlagState", m_ownFlagStateText );
	HUD_FLASHVAROBJ_REG( m_pPlayer, "ScoreElement_CTF.PlayerScore", m_ownScoreText );
	HUD_FLASHVAROBJ_REG( m_pPlayer, "ScoreElement_CTF.EnemyScore", m_enemyScoreText );
	//HUD_FLASHVAROBJ_REG( m_pPlayer, "ScoreElement_CTF.PlayerBar", m_ownScoreProgbar );
	//HUD_FLASHVAROBJ_REG( m_pPlayer, "ScoreElement_CTF.EnemyBar", m_enemyScoreProgbar );
	HUD_FLASHVAROBJ_REG( m_pPlayer, "ScoreElement_CTF.Time", m_time);
	HUD_FLASHVAROBJ_REG( m_pPlayer, "ScoreElement_CTF.GameStateText", m_gameState);
}

void CHUD_CtfScoreElement::PreDelete( void )
{
	HUD_FLASHOBJ_SAFERELEASE( m_enemyFlag );
	HUD_FLASHOBJ_SAFERELEASE( m_ownFlag );
	HUD_FLASHOBJ_SAFERELEASE( m_enemyFlagStateText );
	HUD_FLASHOBJ_SAFERELEASE( m_ownFlagStateText );
	HUD_FLASHOBJ_SAFERELEASE( m_ownScoreText );
	HUD_FLASHOBJ_SAFERELEASE( m_enemyScoreText );
	HUD_FLASHOBJ_SAFERELEASE( m_ownScoreProgbar );
	HUD_FLASHOBJ_SAFERELEASE( m_enemyScoreProgbar );
	HUD_FLASHOBJ_SAFERELEASE( m_time );
	HUD_FLASHOBJ_SAFERELEASE( m_gameState );
}

// Ripped from PreCXP 'HUDTeamInstantAction.cpp'
void CHUD_CtfScoreElement::UpdateData( void )
{
	IActor *pClientActor=g_pGame->GetIGameFramework()->GetClientActor();
	if(!pClientActor)
		return;

	CGameRules *pGameRules=g_pGame->GetGameRules();
	if(!pGameRules)
		return;

	IGameRulesRoundsModule *pRoundsModule = pGameRules->GetRoundsModule();
	if (!pRoundsModule)
	{
		return;
	}

	int ownTeamScore = 0;
	int enemyTeamScore = 0;
	int ownScore = 0;
	int roundTime = 0;
	int scoreLimit = 100;
	int ownTeam = 0;

	ownTeam = pGameRules->GetTeam(pClientActor->GetEntityId());
	if( !ownTeam ) // team is sometime zero when [re-]joining game.
	{
		ownTeam = 1;// courtesy of colG.
	}

	CRY_ASSERT(ownTeam == 1 || ownTeam == 2);
	int enemyTeam=1 + 2 - ownTeam;

	// Get Scores
	ownTeamScore = pGameRules->GetTeamsScore(ownTeam);
	enemyTeamScore = pGameRules->GetTeamsScore(enemyTeam);

	if (pGameRules->HUDScoreElementTimerShouldCountDown())
	{
		roundTime = pGameRules->IsTimeLimited() ? (int)floor(pGameRules->GetRemainingGameTime()) : (int)floor(pGameRules->GetCurrentGameTime());
	}
	else
	{
		roundTime = CHUDUtils::GetBetweenRoundsTimer(m_roundTime);
	}
	scoreLimit = pGameRules->GetScoreLimit();

	if (!pRoundsModule->IsRestarting())
	{
		IGameRulesObjectivesModule *pObjectivesModule = pGameRules->GetObjectivesModule();
		CRY_ASSERT(pObjectivesModule);
		if (pObjectivesModule)
		{
			for(int i=1; i<3; i++)
			{
				m_flagEntityState[i] = pObjectivesModule->GetObjectiveEntityState(m_flagEntityId[i]);
			}
		}
	}

	UpdateDirtyData(ownTeamScore, m_ownTeamScore, eOwnScore);
	UpdateDirtyData(enemyTeamScore, m_enemyTeamScore, eEnemyScore);

	// What is this for!?? UPDATE_DIRTY(ownScore, ownScore, easdasdas);
	UpdateDirtyData(roundTime, m_roundTime, eTime);
	UpdateDirtyData(scoreLimit, m_scoreLimit, (eOwnScore|eEnemyScore) );
	UpdateDirtyData(ownTeam, m_ownTeam, eAll);


	UpdateDirtyData(m_flagEntityState[ownTeam], m_lastFlagEntityState[ownTeam], eOwnFlag);
	UpdateDirtyData(m_flagEntityState[enemyTeam], m_lastFlagEntityState[enemyTeam], eEnemyFlag);

	UpdateFlash(ownTeam, enemyTeam);
}

void CHUD_CtfScoreElement::UpdateGameStatePrompt(CGameRules* pGameRules, int iTeam, bool bFlagCarrier)
{
	const wchar_t* localizedText = L"";
	//ColorF col = Col_White;
	//EMessageStates state = ECTFHud_Neutral;

	int ownTeam = iTeam;
	if( !ownTeam ) // team is sometime zero when [re-]joining game.
	{
		ownTeam = 1;// courtesy of colG.
	}

	CRY_ASSERT(ownTeam == 1 || ownTeam == 2);
	if (ownTeam > 2)
	{
		ownTeam=2;	// shouldn't happen but dont want to go off the end of our array if it does
	}
	int enemyTeam=1 + 2 - ownTeam;
	if (enemyTeam > 2)
	{
		enemyTeam=2;
	}

	if (iTeam == 1 || iTeam == 2)
	{
		if (m_flagEntityState[enemyTeam] == ESES_Carried && m_carryingEnemyFlag)  // local player carrying Enemy Flag
		{
			localizedText = CHUDUtils::LocalizeStringW( "@ui_msg_ctf_status_2", NULL, NULL );
			//state = ECTFHud_Neutral;
		}
		else if (m_flagEntityState[enemyTeam] == ESES_Carried)	// friend carrying enemy flag
		{
			localizedText = CHUDUtils::LocalizeStringW("@ui_msg_ctf_status_1", NULL, NULL );
			//state = ECTFHud_Neutral;
		}
		else if (m_flagEntityState[ownTeam] == ESES_Carried) // enemy carrying Friendly Flag 
		{
			localizedText = CHUDUtils::LocalizeStringW("@ui_msg_ctf_status_3", NULL, NULL );
			//state = ECTFHud_Enemy;
		}
		else	// Their flag dropped or in base
		{
			localizedText = CHUDUtils::LocalizeStringW("@ui_msg_ctf_status_0", NULL, NULL );
			//state = ECTFHud_Friendly;
		}
	}
	/*
	else
	{
		state = ECTFHud_Off;
	}
	*/

	m_gameState->SetText(localizedText);

	//unsigned int packedColor = col.pack_rgb888();
	//SFlashVarValue args[3] = {localizedText, (int)state, packedColor};
	//m_pPlayer->Invoke("setGameStatePrompt", args, 3);
}

bool CHUD_CtfScoreElement::UpdateFlashForFlagState(const ESpawnEntityState inEntityState, IFlashVariableObject *inVoFlagClip, IFlashVariableObject *inVoFlagStateText)
{
	CRY_ASSERT(inVoFlagClip);
	CRY_ASSERT(inVoFlagStateText); 

	bool handled=true;
	int frameToGoTo;
	const char *stateString=NULL;

	switch(inEntityState)
	{
		case ESES_AtBase:
			frameToGoTo = eCTFFS_InBase;
			stateString="@ui_score_ctf_at_base";
			break;
		case ESES_Carried:
			frameToGoTo = eCTFFS_CarriedType2;
			stateString="@ui_score_ctf_taken";
			break;
		case ESES_Dropped:
			frameToGoTo = eCTFFS_Dropped;
			stateString="@ui_score_ctf_dropped";
			break;
		default:
			CryLog("CHUD_CtfScoreElement::UpdateFlashForFlagState() unhandled flag entity state of %d", inEntityState);
			handled=false;
			break;
	}

	if (handled)
	{
		CRY_ASSERT(stateString);
		if (stateString)
		{
			string localisedStateString;
			localisedStateString = CHUDUtils::LocalizeString(stateString);
			inVoFlagStateText->SetText(localisedStateString.c_str());
		}
		inVoFlagClip->GotoAndStop(frameToGoTo);
	}

	return handled;
}

void CHUD_CtfScoreElement::UpdateFlash( const int ownTeam, const int enemyTeam )
{
	// Scores
	UpdateScoreFlash(eOwnScore, m_ownTeamScore, m_ownScoreText, m_ownScoreProgbar);
	UpdateScoreFlash(eEnemyScore, m_enemyTeamScore, m_enemyScoreText, m_enemyScoreProgbar);

	// Update game state.
	CGameRules* pGameRules = g_pGame->GetGameRules();
	UpdateGameStatePrompt( pGameRules, m_ownTeam, m_carryingEnemyFlag );

	// Timers
	if(m_flags&eTime)
	{
		string tmpStr;
		CHUDUtils::ConvertSecondsToTimerString(m_roundTime, &tmpStr, CHUDUtils::eTSF_StripZeroElements|CHUDUtils::eTSF_KeepMinutes|CHUDUtils::eTSF_SingleDigitHours );
		m_time->SetText(tmpStr.c_str());
	}

	// own flag
	if (m_flags & eOwnFlag)
	{
		UpdateFlashForFlagState(m_flagEntityState[ownTeam], m_ownFlag, m_ownFlagStateText);
	}

	// enemy flag
	if (m_flags & eEnemyFlag)
	{
		UpdateFlashForFlagState(m_flagEntityState[enemyTeam], m_enemyFlag, m_enemyFlagStateText);
	}

	m_flags=eNone;
}

void CHUD_CtfScoreElement::Update( float frameTime )
{
	m_pPlayer = GetAsset("ctfScoreElement");
	CRY_ASSERT_MESSAGE( m_pPlayer, "ctf scoreelement not found but ticking!" );

	UpdateData();
	m_pPlayer->Update(frameTime);
}

void CHUD_CtfScoreElement::Draw( void )
{
	if( !m_pPlayer )
		return;

	m_pPlayer->Draw();
}

void CHUD_CtfScoreElement::OnHUDEvent( const SHUDEvent& event )
{
	switch(event.eventType)
	{
	case eHUDEvent_OnNewGameRulesObjective:
		{
			CGameRules *pGameRules=g_pGame->GetGameRules();
			if (pGameRules)
			{
				const EntityId objectiveEntityId = static_cast<EntityId>( event.GetData(0).GetInt() );
				int objectiveTeam = pGameRules->GetTeam(objectiveEntityId);
				CRY_ASSERT_MESSAGE(objectiveTeam>0, "we must have a valid team set when adding new gamerules objective");
				CRY_ASSERT_MESSAGE(objectiveTeam<3, "we must have a valid team set when adding new gamerules objective");

				CryLog("CHUD_CtfScoreElement::OnHUDEvent() eHUDEvent_OnNewGameRulesObjective - setting entityId=%d as the flag entityId for team %d", objectiveEntityId, objectiveTeam);
				if (objectiveTeam > 0 && objectiveTeam < 3)
				{
					m_flagEntityId[objectiveTeam] = objectiveEntityId;
				}
			}
		}
		break;

	case eHUDEvent_OnLocalClientStartCarryingFlag :
		{
			m_enemyFlag->GotoAndStop(eCTFFS_CarriedType1);
			m_carryingEnemyFlag = true;
			break;
		}

	case eHUDEvent_OnRoundAboutToStart:
		{
			m_carryingEnemyFlag = false;

			m_flagEntityState[1] = ESES_AtBase;
			m_flagEntityState[2] = ESES_AtBase;
			break;
		}
	}
}
