#include "StdAfx.h"
#include "HUD/Objects/HUD_VictoryMessage.h"
#include "HUD/HUDUtils.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDCVars.h"

#include "GameRulesModules/IGameRulesRoundsModule.h"

//-------------------------------------------------------------------------
CHUD_VictoryMessage::CHUD_VictoryMessage() : m_pAsset(NULL), m_bActive(false), m_frameAdvanceRemainder(0.f), m_bVisible(false)
{
}

//-------------------------------------------------------------------------
CHUD_VictoryMessage::~CHUD_VictoryMessage()
{
}

//-------------------------------------------------------------------------
void CHUD_VictoryMessage::Init()
{
	m_pAsset = GetAsset("victorymessage");

	const char *teamRoot = "_root";
	m_fanfareEndGameMessage.Init(m_pAsset, teamRoot);
}

//-------------------------------------------------------------------------
void CHUD_VictoryMessage::PreDelete()
{
	m_fanfareEndGameMessage.PreDelete();
}

//-------------------------------------------------------------------------
void CHUD_VictoryMessage::Update(float frameTime)
{
	CRY_ASSERT(m_pAsset);

	if (m_bActive)
	{
		static const int kFlashFrameRate = 30;
		static const float kFlashFrameDuration = __fres((float) kFlashFrameRate);

		CHUDCVars* pVars = g_pGame->GetHUD()->GetCVars();
		float timeToIncrementAnim = m_frameAdvanceRemainder + (frameTime * pVars->hud_messages_speedScale);
		int framesToIncrementAnim = static_cast<int>(floor(timeToIncrementAnim * kFlashFrameRate)); // == timeToIncrementAnim / kFlashFrameDuration;
		float frameIncrementDuration = framesToIncrementAnim * kFlashFrameDuration;
		m_frameAdvanceRemainder = timeToIncrementAnim - frameIncrementDuration;

		const float scaledFrameTime = frameTime * pVars->hud_messages_speedScale;

		m_bActive = m_fanfareEndGameMessage.UpdateFlash( framesToIncrementAnim, scaledFrameTime );
		m_fanfareEndGameMessage.Update();

		if (!m_bVisible)
		{
			m_fanfareEndGameMessage.SetVisible(true);
			m_bVisible = true;
		}
	}
	else
	{
		if (m_bVisible)
		{
			m_fanfareEndGameMessage.SetVisible(false);
			m_bVisible = false;
		}
	}
}

//-------------------------------------------------------------------------
void CHUD_VictoryMessage::Draw()
{
	CRY_ASSERT(m_pAsset);

	if (m_bActive)
	{
		m_pAsset->Draw();
	}
}

//-------------------------------------------------------------------------
void CHUD_VictoryMessage::OnHUDEvent( const SHUDEvent& event )
{
	switch(event.eventType)
	{
	case eHUDEvent_GameEnded:
		{
			const int  winnerId = event.GetData(0).GetInt();  // nb. this can be either a team id or an entity id, depending on whether it's a team game or not
			const bool  clientScoreIsTop = event.GetData(1).GetBool();
			OnNewMessage(winnerId, clientScoreIsTop, true);
			break;
		}
	case eHUDEvent_OnRoundEnd:
		{
			const int  winnerId = event.GetData(0).GetInt();  // nb. this can be either a team id or an entity id, depending on whether it's a team game or not
			const bool  clientScoreIsTop = event.GetData(1).GetBool();
			OnNewMessage(winnerId, clientScoreIsTop, false);
			break;
		}
	default:
		{
			HUDWarning("CHUD_VictoryMessage::OnHUDEvent unrecognised event %d", event.eventType);
			break;
		}
	}
}

//-------------------------------------------------------------------------
void CHUD_VictoryMessage::OnNewMessage( const int winnerId, const bool clientScoreIsTop, const bool bIsEndGame )
{
	CGameRules *pGameRules = g_pGame->GetGameRules();
	if (pGameRules)
	{
		const EntityId clientActorId = gEnv->pGame->GetIGameFramework()->GetClientActorId();
		const bool bIsTeamGame = (pGameRules->GetTeamCount() > 1);
		const int localTeamId = pGameRules->GetTeam(clientActorId);

		TAudioSignalID signalId = INVALID_AUDIOSIGNAL_ID;
		const char* pVictoryMessage = GetVictoryMessage(winnerId, clientScoreIsTop, bIsTeamGame, bIsEndGame, clientActorId, localTeamId, signalId);
		CAudioSignalPlayer::JustPlay(signalId);

		m_fanfareEndGameMessage.SetData(pVictoryMessage, localTeamId, false, bIsTeamGame, NULL, 0.f);

		m_fanfareEndGameMessage.StartShow();

		m_bActive = true;
	}
}

//-------------------------------------------------------------------------
const char * CHUD_VictoryMessage::GetVictoryMessage( const int winnerId, const bool clientScoreIsTop, const bool bIsTeamGame, const bool bIsEndGame, const EntityId localActorId, const int localTeamId, TAudioSignalID &outSignalId) const
{
	const char *pVictoryMessage = NULL;
	CGameAudio* pGameAudio = g_pGame->GetGameAudio();
	if (bIsTeamGame)
	{
		if (winnerId == 0)
		{
			pVictoryMessage = (bIsEndGame ? "@mp_GameEndDraw" : "@mp_RoundDrawn");
			outSignalId = pGameAudio->GetSignalID(bIsEndGame ? "Notify_GameDrawn" : "Notify_RoundDrawn");
		}
		else
		{
			if (localTeamId == winnerId)
			{
				pVictoryMessage = (bIsEndGame ? "@mp_GameEndWin" : "@mp_RoundWon");
				outSignalId = pGameAudio->GetSignalID(bIsEndGame ? "Notify_GameWon" : "Notify_RoundWon");
			}
			else
			{
				pVictoryMessage = (bIsEndGame ? "@mp_GameEndLose" : "@mp_RoundLost");
				outSignalId = pGameAudio->GetSignalID(bIsEndGame ? "Notify_GameLost" : "Notify_RoundLost");
			}
		}
	}
	else
	{
		if (winnerId == 0)  // ie. the game is a draw
		{
			if (clientScoreIsTop)
			{
				// the local client is one of the players who have drawn at the top of the scoreboard, so show the "Drawn" message
				pVictoryMessage = (bIsEndGame ? "@mp_GameEndDraw" : "@mp_RoundDrawn");
				outSignalId = pGameAudio->GetSignalID(bIsEndGame ? "Notify_GameDrawn" : "Notify_RoundDrawn");
			}
			else
			{
				// the local client is NOT one of the players who've drawn for the top score, so show the "Lost" message
				pVictoryMessage = (bIsEndGame ? "@mp_GameEndLose" : "@mp_RoundLost");
				outSignalId = pGameAudio->GetSignalID(bIsEndGame ? "Notify_GameLost" : "Notify_RoundLost");
			}
		}
		else
		{
			if ((int)localActorId == winnerId)
			{
				pVictoryMessage = (bIsEndGame ? "@mp_GameEndWin" : "@mp_RoundWon");
				outSignalId = pGameAudio->GetSignalID(bIsEndGame ? "Notify_GameWon" : "Notify_RoundWon");
			}
			else
			{
				pVictoryMessage = (bIsEndGame ? "@mp_GameEndLose" : "@mp_RoundLost");
				outSignalId = pGameAudio->GetSignalID(bIsEndGame ? "Notify_GameLost" : "Notify_RoundLost");
			}
		}
	}
	
	CGameRules *pGameRules = g_pGame->GetGameRules();
	if (pGameRules)
	{
		if (pGameRules->GetGameMode() == eGM_CaptureTheFlag)
		{
			IGameRulesRoundsModule *pRoundsModule = pGameRules->GetRoundsModule();

			if (pRoundsModule->GetRoundNumber() == 0)
			{
				pVictoryMessage="@mp_CTF_EndofRound1";
				outSignalId = pGameAudio->GetSignalID("Notify_CTFEndRound");
			}
			else
			{
				pVictoryMessage="@mp_CTF_EndofRound2";
				outSignalId = pGameAudio->GetSignalID("Notify_CTFEndRound");
			}
		}
	}

	return pVictoryMessage;
}
