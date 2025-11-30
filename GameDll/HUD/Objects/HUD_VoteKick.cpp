#include "StdAfx.h"
#include "HUD_VoteKick.h"

#include "HUD/HUDUtils.h"
#include "HUD/IHUDAsset.h"

#include "Network/Lobby/GameLobby.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "Utility/StringUtils.h"
#include "IActionMapManager.h"

//--------------------------------------------------------------------------------
CHUD_VoteKick::CHUD_VoteKick( )
: m_pFlashObjRoot(NULL)
, m_pFlashObjPlayerName(NULL)
, m_pFlashObjVotePlayerKicked(NULL)
, m_pFlashObjTimeLeft(NULL)
, m_pFlashObjVotesFor(NULL)
, m_pFlashObjVotesAgainst(NULL)
, m_pFlashObjVoteForText(NULL)
, m_pFlashObjVoteAgainstText(NULL)
, m_pFlashObjSmallPlayerName(NULL)
, m_pFlashObjSmallTimeLeft(NULL)
, m_pFlashObjSmallVotesFor(NULL)
, m_pFlashObjSmallVotesAgainst(NULL)
, m_pAsset(NULL)
, m_curState(eVS_None)
, m_nextState(eVS_None)
, m_voteEntityId(0)
, m_lastVoterId(0)
, m_votesFor(0)
, m_votesAgainst(0)
, m_totalVotesRequired(0)
, m_voteTimeLeft(0)
, m_voteEndTime(0.f)
, m_bUpdateRequired(false)
{
#if ENABLE_HUD_EXTRA_DEBUG
	m_bHUDDebugVote = false;
#endif
}

CHUD_VoteKick::~CHUD_VoteKick()
{
}

void CHUD_VoteKick::Init(void)
{
	m_pAsset = GetAsset("VoteKick");

	HUD_FLASHVAROBJ_REG( m_pAsset, "_root.VoteKick", m_pFlashObjRoot );
	HUD_FLASHVAROBJ_REG( m_pAsset, "VoteKick.Text.PlayerName", m_pFlashObjPlayerName );
	HUD_FLASHVAROBJ_REG( m_pAsset, "VoteKick.Text.Time", m_pFlashObjTimeLeft );
	HUD_FLASHVAROBJ_REG( m_pAsset, "VoteKick.Text.YesCount", m_pFlashObjVotesFor );
	HUD_FLASHVAROBJ_REG( m_pAsset, "VoteKick.Text.IgnoreCount", m_pFlashObjVotesAgainst );
	HUD_FLASHVAROBJ_REG( m_pAsset, "VoteKick.Text.VoteForText", m_pFlashObjVoteForText );
	HUD_FLASHVAROBJ_REG( m_pAsset, "VoteKick.Text.VoteAgainstText", m_pFlashObjVoteAgainstText );
	HUD_FLASHVAROBJ_REG( m_pAsset, "VoteKick.PlayerKicked.Text", m_pFlashObjVotePlayerKicked );

	HUD_FLASHVAROBJ_REG( m_pAsset, "VoteKick.TextSmall.PlayerName", m_pFlashObjSmallPlayerName );
	HUD_FLASHVAROBJ_REG( m_pAsset, "VoteKick.TextSmall.Time", m_pFlashObjSmallTimeLeft );
	HUD_FLASHVAROBJ_REG( m_pAsset, "VoteKick.TextSmall.YesCount", m_pFlashObjSmallVotesFor );
	HUD_FLASHVAROBJ_REG( m_pAsset, "VoteKick.TextSmall.IgnoreCount", m_pFlashObjSmallVotesAgainst );

	SetVoteText();

}

void CHUD_VoteKick::PreDelete(void)
{
	HUD_FLASHOBJ_SAFERELEASE(m_pFlashObjRoot);
	HUD_FLASHOBJ_SAFERELEASE(m_pFlashObjPlayerName);
	HUD_FLASHOBJ_SAFERELEASE(m_pFlashObjTimeLeft);
	HUD_FLASHOBJ_SAFERELEASE(m_pFlashObjVotesFor);
	HUD_FLASHOBJ_SAFERELEASE(m_pFlashObjVotesAgainst);
	HUD_FLASHOBJ_SAFERELEASE(m_pFlashObjVoteForText);
	HUD_FLASHOBJ_SAFERELEASE(m_pFlashObjVoteAgainstText);
	HUD_FLASHOBJ_SAFERELEASE(m_pFlashObjVotePlayerKicked);

	HUD_FLASHOBJ_SAFERELEASE(m_pFlashObjSmallPlayerName);
	HUD_FLASHOBJ_SAFERELEASE(m_pFlashObjSmallTimeLeft);
	HUD_FLASHOBJ_SAFERELEASE(m_pFlashObjSmallVotesFor);
	HUD_FLASHOBJ_SAFERELEASE(m_pFlashObjSmallVotesAgainst);
}

void CHUD_VoteKick::StateActivated(const bool active)
{
	inherited::StateActivated(active);

	if (active)
	{
		if (m_curState == eVS_None)
		{
			SetVisible(false);
		}
	}
}

void CHUD_VoteKick::Update(float frameTime)
{
	if (m_curState!=m_nextState)
	{
		// SetState
		if (m_nextState==eVS_Voting)
		{
			SetVisible(true);
			m_pFlashObjRoot->GotoAndPlay("Vote");
			SetVoteText();
		}
		else if (m_nextState==eVS_Votee)
		{
			SetVisible(true);
			m_pFlashObjRoot->GotoAndPlay("VoteSmall");
		}
		else if (m_nextState==eVS_VotedFor)
		{
			m_pFlashObjRoot->GotoAndPlay("VotedFor");
		}
		else if (m_nextState==eVS_VotedAgainst)
		{
			m_pFlashObjRoot->GotoAndPlay("VotedAgainst");
		}
		else if (m_nextState==eVS_VotePassed)
		{
			m_pFlashObjRoot->GotoAndPlay("VotePassed");
		}
		else if (m_nextState==eVS_VoteFailed)
		{
			m_pFlashObjRoot->GotoAndPlay("VoteFailed");
		}
		else if (m_nextState==eVS_None)
		{
			SetVisible(false);
		}

		m_curState = m_nextState;
	}

	// These states wait for a bool in flash to mark themselves as complete
	if (m_curState==eVS_VotedAgainst || m_curState==eVS_VotePassed || m_curState==eVS_VoteFailed)
	{
		SFlashVarValue stateEnded(false);
		if (m_pFlashObjRoot->GetMember("m_stateEnded", stateEnded))
		{
			if (stateEnded.GetBool())
			{
				if (m_curState==eVS_VotedAgainst)
				{
					// Hiding until vote done
					m_nextState = eVS_WaitingForEnd;
				}
				else
				{
					// Finished vote kick
					m_nextState = eVS_None;
				}
			}
		}
	}

	if (m_curState!=eVS_None && m_curState!=eVS_WaitingForEnd)
	{
		if (m_curState == eVS_Voting || m_curState == eVS_Votee || m_nextState==eVS_VotedFor || m_nextState==eVS_VotedAgainst)
		{
			const float fGameTime = g_pGame->GetGameRules()->GetCurrentGameTime();
			const int timeLeft = int(ceilf(m_voteEndTime - fGameTime));

			if (timeLeft != m_voteTimeLeft)
			{
				m_voteTimeLeft = timeLeft;

				string voteTimeStr = GetTimeString( timeLeft, true );
				m_pFlashObjTimeLeft->SetText(voteTimeStr.c_str());
				m_pFlashObjSmallTimeLeft->SetText(voteTimeStr.c_str());
			}

			if (m_bUpdateRequired)
			{
				// Update flash
				string totalVotesRequiredStr = CryStringUtils::toString(m_totalVotesRequired);
				string votesForStr = CryStringUtils::toString(m_votesFor);
				string votesAgainstStr = CryStringUtils::toString(m_votesAgainst);

				CryFixedStringT<DISPLAY_NAME_LENGTH> displayName;
				if (CGameLobby *pGameLobby = g_pGame->GetGameLobby())
				{
					pGameLobby->GetPlayerDisplayNameFromEntity(m_voteEntityId, displayName);
				}

				CryFixedStringT<128> tempStr;
				tempStr = CHUDUtils::LocalizeString("@mp_vote_start_name", displayName.c_str());
				m_pFlashObjPlayerName->SetText(tempStr.c_str());

				m_pFlashObjVotesFor->SetText(votesForStr.c_str());
				m_pFlashObjVotesAgainst->SetText(votesAgainstStr.c_str());

				tempStr = CHUDUtils::LocalizeString("@mp_vote_small_name", displayName.c_str());
				m_pFlashObjSmallPlayerName->SetText(tempStr.c_str());

				tempStr = CHUDUtils::LocalizeString("@mp_vote_small_for", votesForStr.c_str());
				m_pFlashObjSmallVotesFor->SetText(tempStr.c_str());

				tempStr = CHUDUtils::LocalizeString("@mp_vote_small_against", votesAgainstStr.c_str());
				m_pFlashObjSmallVotesAgainst->SetText(tempStr.c_str());

				tempStr = CHUDUtils::LocalizeString("@mp_vote_player_kicked", displayName.c_str());
				m_pFlashObjVotePlayerKicked->SetText(tempStr.c_str());

				m_bUpdateRequired = false;
			}
		}

		m_pAsset->Update( frameTime );
	}
}

void CHUD_VoteKick::Draw(void)
{
	if (m_curState!=eVS_None && m_curState!=eVS_WaitingForEnd)
	{
		m_pAsset->Draw();
	}
}


void CHUD_VoteKick::OnFSCommand(const char* command, const char* param)
{
	if (stricmp(command, "vote_kick_close")==0)
	{
		m_nextState = eVS_None;
	}
	else if (stricmp(command, "vote_kick_voted")==0)
	{
		m_nextState = eVS_WaitingForEnd;
	}
}

void CHUD_VoteKick::OnHUDEvent(const SHUDEvent& event)
{
	switch(event.eventType)
	{
	case eHUDEvent_OnVotingStarted:
		{
			m_bUpdateRequired = true; // update next frame

			m_voteEntityId = event.GetData(0).GetInt();
			m_lastVoterId = event.GetData(1).GetInt();

			EntityId clientActorId = g_pGame->GetClientActorId();
			if (clientActorId==m_voteEntityId || clientActorId==m_lastVoterId)
			{
				// Is the player starting the vote, or being voted
				m_nextState = eVS_Votee;
			}
			else
			{
				m_nextState = eVS_Voting;
			}

			m_voteEndTime = event.GetData(2).GetFloat();
			m_totalVotesRequired = event.GetData(3).GetInt();
			m_votesFor = event.GetData(4).GetInt();
			m_votesAgainst = event.GetData(5).GetInt();

#if ENABLE_HUD_EXTRA_DEBUG
			m_bHUDDebugVote = event.GetData(6).GetBool();
			if (m_bHUDDebugVote)
			{
				m_nextState = eVS_Voting;
			}
#endif

			m_voteTimeLeft = 0; // clear so it updates next frame
		}
		break;
	case eHUDEvent_OnVotingProgressUpdate:
		{
			m_bUpdateRequired = true; // update next frame


#if ENABLE_HUD_EXTRA_DEBUG
			if (m_bHUDDebugVote)
			{
				if (event.GetData(2).GetInt() > m_votesFor)
					m_nextState = eVS_VotedFor;
				else 
					m_nextState = eVS_VotedAgainst;
			}
#endif

			m_lastVoterId = event.GetData(0).GetInt();
			m_totalVotesRequired = event.GetData(1).GetInt();
			m_votesFor = event.GetData(2).GetInt();
			m_votesAgainst = event.GetData(3).GetInt();

			if (m_lastVoterId==g_pGame->GetClientActorId())
			{
				if (g_pGame->GetGameRules()->ClientKickVotedFor())
				{
					m_nextState = eVS_VotedFor;
				}
				else
				{
					m_nextState = eVS_VotedAgainst;
				}
			}

		}
		break;
	case eHUDEvent_OnVotingEnded:
		{
			const bool succeeded = event.GetData(0).GetBool();
			if (succeeded)
			{
				m_nextState = eVS_VotePassed;
			}
			else
			{
				m_nextState = eVS_VoteFailed;
			}
		}
	break;
	};
}

void CHUD_VoteKick::SetVoteText()
{
	if (CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu())
	{
		const SActionInput* pInputData = pFlashFrontEnd->GetInputDataFromAction("hud_vote_for", "player_mp", eControlScheme_KeyboardMouse); // PC only so just get pc inputs
		if (pInputData)
		{
			CryFixedStringT<32> rawString;	
			rawString.Format("@cc_%s", pInputData->input.c_str());
			const char *localizedString = CHUDUtils::LocalizeString("@mp_vote_key_vote_for", rawString.c_str());		
			m_pFlashObjVoteForText->SetText(localizedString);
			m_pFlashObjRoot->SetMember("m_voteForTextVar", localizedString);
		}

		pInputData = pFlashFrontEnd->GetInputDataFromAction("hud_vote_against", "player_mp", eControlScheme_KeyboardMouse);
		if (pInputData)
		{
			CryFixedStringT<32> rawString;	
			rawString.Format("@cc_%s", pInputData->input.c_str());
			const char *localizedString = CHUDUtils::LocalizeString("@mp_vote_key_vote_against", rawString.c_str());		
			m_pFlashObjVoteAgainstText->SetText(localizedString);
			m_pFlashObjRoot->SetMember("m_voteAgainstTextVar", localizedString);
		}
	}
}

#if ENABLE_HUD_EXTRA_DEBUG
/*static*/ void CHUD_VoteKick::CmdVoteKickStart(IConsoleCmdArgs *pArgs)
{
		const float fEndTime = g_pGame->GetGameRules()->GetCurrentGameTime() + 15;

		SHUDEvent hudEvent(eHUDEvent_OnVotingStarted);
		hudEvent.AddData(SHUDEventData((int)g_pGame->GetClientActorId()));
		hudEvent.AddData(SHUDEventData(0));
		hudEvent.AddData(SHUDEventData(fEndTime));
		hudEvent.AddData(SHUDEventData(3));
		hudEvent.AddData(SHUDEventData(5));
		hudEvent.AddData(SHUDEventData(4));
		hudEvent.AddData(SHUDEventData(true));
		CHUDEventDispatcher::CallEvent(hudEvent);
}

/*static*/ void CHUD_VoteKick::CmdVoteKickVote(IConsoleCmdArgs *pArgs)
{
	const int numArgs = pArgs->GetArgCount();
	bool bVotedFor = true;
	if(numArgs >= 2)
	{
		bVotedFor = (0!=atoi(pArgs->GetArg(1)));
	}

	SHUDEvent hudEvent(eHUDEvent_OnVotingProgressUpdate);
	hudEvent.AddData(SHUDEventData(0));
	hudEvent.AddData(SHUDEventData(3));
	hudEvent.AddData(SHUDEventData(5 + (bVotedFor?1:0)));
	hudEvent.AddData(SHUDEventData(4 + (bVotedFor?0:1)));
	CHUDEventDispatcher::CallEvent(hudEvent);
}

/*static*/ void CHUD_VoteKick::CmdVoteKickEnd(IConsoleCmdArgs *pArgs)
{
	const int numArgs = pArgs->GetArgCount();
	bool bSuccessful = true;
	if(numArgs >= 2)
	{
		bSuccessful = (0!=atoi(pArgs->GetArg(1)));
	}

	SHUDEvent hudEvent(eHUDEvent_OnVotingEnded);
	hudEvent.AddData(SHUDEventData(bSuccessful));
	CHUDEventDispatcher::CallEvent(hudEvent);
}

#endif
