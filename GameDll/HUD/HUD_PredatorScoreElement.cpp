#include "StdAfx.h"
#include "HUD_PredatorScoreElement.h"

#include "HUD/HUDUtils.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDEventWrapper.h"

#include "Game.h"
#include "GameRules.h"
#include "GameRulesModules/IGameRulesRoundsModule.h"

#include "Network/Lobby/GameLobby.h"
#include "PlayerHologram.h"

//-------------------------------------------------------------------------
CHUD_PredatorScoreElement::CHUD_PredatorScoreElement()
 : m_pAsset(NULL)
 , m_pGameTime(NULL)
 , m_pGameTimeText(NULL)
 , m_pRoundsNumbers(NULL)
 , m_numRemainingSoldiers(0)
 , m_numPredators(0)
 , m_previousRemainingTime(0.f)
 , m_bForceAllMarinesDead(false)
 , m_bLocalPlayerIsSoldier(false)
 , m_bShowingLast3List(false)
 , m_bGracePeriod(true)
 , m_bBetweenRounds(false)
 , m_bRoundAboutToStart(false)
 , m_bMustUpdateRoundsNumber(true)
{
}

//-------------------------------------------------------------------------
void CHUD_PredatorScoreElement::Init( void )
{
	IHUDAsset* pAsset = GetAsset("predatorScoreElementCGF");
	m_pAsset = pAsset; 

	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_PTR.Timer", m_pGameTime );
	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_PTR.Timer.TimeText.Time", m_pGameTimeText );

	HUD_FLASHVAROBJ_REG( pAsset, "ScoreElement_PTR.RoundsNum", m_pRoundsNumbers);

	m_timeCountdown.SetSignal("predator_timelimit");
	m_pGameTime->GotoAndStop("On");

	for (int i=MAX_PLAYER_LIMIT+1; i <= ICONS_IN_ASSET; ++i)
	{
		IFlashVariableObject * pPlayerIcon = NULL;
		CryFixedStringT<32> path;
		path.Format("ScoreElement_PTR.Player%d", i);
		HUD_FLASHVAROBJ_REG(m_pAsset, path.c_str(), pPlayerIcon);
		pPlayerIcon->SetVisible(false);
		HUD_FLASHOBJ_SAFERELEASE(pPlayerIcon);
	}

	HideLast3Names();
}

//-------------------------------------------------------------------------
void CHUD_PredatorScoreElement::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_pGameTime);
	HUD_FLASHOBJ_SAFERELEASE(m_pGameTimeText);
	HUD_FLASHOBJ_SAFERELEASE(m_pRoundsNumbers);
}

//-------------------------------------------------------------------------
void CHUD_PredatorScoreElement::Draw( void )
{
	m_pAsset->Draw();
}

//-------------------------------------------------------------------------
void CHUD_PredatorScoreElement::Update( float frametime )
{
	if (m_bMustUpdateRoundsNumber)
	{
		CGameRules *pGameRules = g_pGame->GetGameRules();
		if (pGameRules)
		{
			IGameRulesRoundsModule * pRoundsModule = pGameRules->GetRoundsModule();
	
			if (pRoundsModule)
			{
				int currentRound = pRoundsModule->GetRoundNumber() + 1;
				int totalRounds = currentRound + pRoundsModule->GetRoundsRemaining();
	
				CryFixedStringT<2> currentRoundString;
				currentRoundString.Format("%d", currentRound);
				CryFixedStringT<2> totalRoundsString;
				totalRoundsString.Format("%d", totalRounds);
				CryFixedStringT<16> roundsString = CHUDUtils::LocalizeString("@hud_predator_round_number", currentRoundString.c_str(), totalRoundsString.c_str());
	
				m_pRoundsNumbers->SetText(roundsString.c_str());
			}
		}

		m_bMustUpdateRoundsNumber = false;
	}

	if (!m_bBetweenRounds)
	{
		if ((!m_bShowingLast3List) && (m_numRemainingSoldiers<=3) && (m_numRemainingSoldiers>0))
		{
			if (!m_bGracePeriod)
			{
				ShowLast3Names();
			}
		}
		else if (m_bShowingLast3List && (m_numRemainingSoldiers>3))
		{
			HideLast3Names();
		}
	}

	// Timer
	CGameRules *pGameRules = g_pGame->GetGameRules();
	if (pGameRules)
	{
		const float k_timeOffset = 0.5f;

		float fTime;
		if (pGameRules->IsTimeLimited())
		{
			if (!m_bBetweenRounds)
			{
				const float k_timeRemainingForAlert = g_pGameCVars->mp_predatorParams.hudTimerAlertWhenTimeRemaining;

				fTime = pGameRules->GetRemainingGameTime() + k_timeOffset;
				if ((fTime > k_timeRemainingForAlert) && (m_previousRemainingTime <= k_timeRemainingForAlert))
				{
					m_pGameTime->GotoAndStop("On");
				}
				else if ((fTime <= k_timeRemainingForAlert) && (m_previousRemainingTime > k_timeRemainingForAlert))
				{
					m_pGameTime->GotoAndPlay("Flashing");
				}

				/*if (fTime < k_timeRemainingForAlert)
				{
					if (floorf(m_previousRemainingTime) != floorf(fTime))
					{
						if (fTime > 0.f)
						{
							m_timeCountdown.Play(0, "timeleft", 1.f - clamp_tpl(fTime / k_timeRemainingForAlert, 0.0f, 1.0f));
						}
					}
				}*/

				m_previousRemainingTime = fTime;
			}
			else if (m_bRoundAboutToStart)
			{
				IGameRulesRoundsModule * pRoundsModule = pGameRules->GetRoundsModule();
				if (pRoundsModule)
				{
					fTime = ceil(pRoundsModule->GetTimeTillRoundStart());
				}
				else
				{
					fTime = 0.f;
				}
				m_pGameTime->GotoAndStop("On");
			}
			else
			{
				fTime = m_previousRemainingTime;
				m_pGameTime->GotoAndStop("On");
			}
		}
		else
		{
			fTime = pGameRules->GetCurrentGameTime() + k_timeOffset;
			m_pGameTime->GotoAndStop("On");
		}

		string tmpStr;
		int timeRemaining = (int)floorf(fTime);
		CHUDUtils::ConvertSecondsToTimerString(timeRemaining, &tmpStr, CHUDUtils::eTSF_StripZeroElements|CHUDUtils::eTSF_KeepMinutes|CHUDUtils::eTSF_SingleDigitHours );
		m_pGameTimeText->SetText(tmpStr.c_str());
	}
}

//-------------------------------------------------------------------------
void CHUD_PredatorScoreElement::OnHUDEvent( const SHUDEvent& eventData )
{
	switch( eventData.eventType )
	{
	case eHUDEvent_PlayerSwitchTeams:
		{
			EntityId playerId = eventData.GetData(0).GetInt();

			// [JB] - Don't perform this logic on holograms
			IActor *pActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(playerId);
			if(pActor && pActor->GetActorClass() == CPlayerHologram::GetActorClassType())
			{
				return; 
			}

			
			int team = g_pGame->GetGameRules()->GetTeam(playerId);
			if ((team==eHT_Marines) || (team==eHT_Hunters))
			{
				m_playerData[playerId].m_bIsHunter = (team==eHT_Hunters);
				if (team==eHT_Marines)
				{
					++m_numRemainingSoldiers;

					//This catches the scenario where we're in the pre game state or some such
					//		 and a marine drops from the game, then another one joins.
					m_bForceAllMarinesDead = false;
				}
				else
				{
					++m_numPredators;
				}

				int oldTeam = eventData.GetData(1).GetInt();
				if (oldTeam==eHT_Marines)
				{
					--m_numRemainingSoldiers;
					if (m_bShowingLast3List)
					{
						CrossOutName(playerId);
					}
				}
				else if (oldTeam==eHT_Hunters)
				{
					--m_numPredators;
				}

				const EntityId localActorId = g_pGame->GetIGameFramework()->GetClientActorId();
				if (localActorId == playerId)
				{
					m_bLocalPlayerIsSoldier = (team==eHT_Marines);
					UpdateBattleStatus();
				}

				if (m_playerData[playerId].m_name.empty())
				{
					g_pGame->GetGameLobby()->GetPlayerDisplayNameFromEntity(playerId, m_playerData[playerId].m_name);
				}
			}
		}
		break;
	case eHUDEvent_OnInitLocalPlayer:
		{
			if (EntityId localActorId = g_pGame->GetIGameFramework()->GetClientActorId())
			{
				m_bLocalPlayerIsSoldier = (g_pGame->GetGameRules()->GetTeam(localActorId) == 1);
				UpdateBattleStatus();
			}
			CryLog("[HunterHUD] Received an OnInitLocalPlayer. isHunter:%s", (!m_bLocalPlayerIsSoldier)?"true":"false");
		}
		break;
	case eHUDEvent_OnLeaveGame_RemotePlayer:
		{
			EntityId id = eventData.GetData(0).GetInt();
			TPlayerDataMap::iterator it =  m_playerData.find(id);
			if (it != m_playerData.end())
			{
				bool isHunter = it->second.m_bIsHunter;
				if (isHunter)
				{
					--m_numPredators;
				}
				else
				{
					--m_numRemainingSoldiers;
					if (m_bShowingLast3List)
					{
						CrossOutName(id);
					}
				}

				m_playerData.erase(it);
			}
		}
		break;
	case eHUDEvent_PredatorGracePeriodFinished:
		{
			m_bGracePeriod = false;
		}
		break;
	case eHUDEvent_PredatorAllMarinesDead:
		{
			m_bForceAllMarinesDead = true;
		}
		break;
	case eHUDEvent_OnRoundAboutToStart:
		{
			m_bRoundAboutToStart = true;
		}
		break;
	case eHUDEvent_OnRoundStart:
		{
			m_bMustUpdateRoundsNumber = true;
			m_bRoundAboutToStart = false;
			m_bBetweenRounds = false;
			m_bForceAllMarinesDead = false;
			m_bGracePeriod = true;
			UpdateBattleStatus();
		}
		break;
	case eHUDEvent_OnRoundEnd:
		{
			m_bBetweenRounds = true;
			HideLast3Names();
		}
		break;
	}

	UpdateIcons();
}

//-------------------------------------------------------------------------
void CHUD_PredatorScoreElement::UpdateIcons()
{
	const int unusedSlots = MAX_PLAYER_LIMIT - (m_numPredators + m_numRemainingSoldiers);
	int huntersFirstIndex = unusedSlots + m_numRemainingSoldiers;

	int i;
	for (i=0; i < unusedSlots; ++i)
	{
		UpdatePlayerIconColor(i, false, eIC_Grey);
	}

	EIconColor color = (m_bLocalPlayerIsSoldier)? eIC_Blue : eIC_Red;
	
	if(m_bForceAllMarinesDead)
		huntersFirstIndex = i;

	for (; i < huntersFirstIndex; ++i)
	{
		UpdatePlayerIconColor(i, false, color);
	}

	color = (m_bLocalPlayerIsSoldier)? eIC_Red : eIC_Blue;
	for (; i < MAX_PLAYER_LIMIT; ++i)
	{
		UpdatePlayerIconColor(i, true, color);
	}
	
}

//-------------------------------------------------------------------------
void CHUD_PredatorScoreElement::UpdatePlayerIconColor(int index, bool bIsHunter, EIconColor color)
{
	CryFixedStringT<32> path;
	path.Format("ScoreElement_PTR.Player%d",index + 1);

	CryFixedStringT<16> frameLabel;

	if (bIsHunter)
	{
		frameLabel = "hunter_";
	}
	else
	{
		frameLabel = "marine_";
	}

	switch (color)
	{
	case eIC_Red:
		{
			frameLabel.append("red");
		}
		break;
	case eIC_Blue:
		{
			frameLabel.append("blue");
		}
		break;
	case eIC_Grey:
		{
			frameLabel.append("fade");
		}
		break;
	}

	IFlashVariableObject * pPlayerIcon = NULL;
	HUD_FLASHVAROBJ_REG(m_pAsset, path.c_str(), pPlayerIcon);
	pPlayerIcon->GotoAndStop(frameLabel.c_str());
	HUD_FLASHOBJ_SAFERELEASE(pPlayerIcon);
}

//-------------------------------------------------------------------------
void CHUD_PredatorScoreElement::ShowLast3Names()
{
	int survivorsFound = 0;
	TPlayerDataMap::iterator it = m_playerData.begin();
	TPlayerDataMap::const_iterator endit = m_playerData.end();
	while ((it != endit) && (survivorsFound < 3))
	{
		if (!it->second.m_bIsHunter)
		{
			++survivorsFound;

			it->second.m_positionIn3Last = survivorsFound;

			CryFixedStringT<32> path;
			path.Format("ScoreElement_PTR.EnemyText%d", survivorsFound);
			IFlashVariableObject * pName = NULL;
			HUD_FLASHVAROBJ_REG(m_pAsset, path.c_str(), pName);
			pName->SetVisible(true);
			pName->GotoAndStop("NotCrossed");
			HUD_FLASHOBJ_SAFERELEASE(pName);

			CryFixedStringT<64> pathText;
			pathText.Format("ScoreElement_PTR.EnemyText%d.EnemyText", survivorsFound);
			IFlashVariableObject * pNameText = NULL;
			HUD_FLASHVAROBJ_REG(m_pAsset, pathText.c_str(), pNameText);
			pNameText->SetText(it->second.m_name.c_str());
			HUD_FLASHOBJ_SAFERELEASE(pNameText);
		}

		++it;
	}

	m_bShowingLast3List = true;

	SoldiersLeftBigMessage();

	UpdateBattleStatus();
}

//-------------------------------------------------------------------------
void CHUD_PredatorScoreElement::HideLast3Names()
{
	for (int i=1; i<=3; ++i)
	{
		CryFixedStringT<32> path;
		path.Format("ScoreElement_PTR.EnemyText%d", i);
		IFlashVariableObject * pName = NULL;
		HUD_FLASHVAROBJ_REG(m_pAsset, path.c_str(), pName);
		pName->SetVisible(false);
		HUD_FLASHOBJ_SAFERELEASE(pName);
	}

	m_bShowingLast3List = false;

	UpdateBattleStatus();
}

//-------------------------------------------------------------------------
void CHUD_PredatorScoreElement::CrossOutName(const EntityId &playerId)
{
	CryFixedStringT<32> path;
	path.Format("ScoreElement_PTR.EnemyText%d", m_playerData[playerId].m_positionIn3Last);
	IFlashVariableObject * pName = NULL;
	HUD_FLASHVAROBJ_REG(m_pAsset, path.c_str(), pName);
	pName->GotoAndStop("Crossed");
	HUD_FLASHOBJ_SAFERELEASE(pName);

	CryFixedStringT<64> pathText;
	pathText.Format("ScoreElement_PTR.EnemyText%d.EnemyText", m_playerData[playerId].m_positionIn3Last);
	IFlashVariableObject * pNameText = NULL;
	HUD_FLASHVAROBJ_REG(m_pAsset, pathText.c_str(), pNameText);
	pNameText->SetText(m_playerData[playerId].m_name.c_str());
	

	SFlashVarValue val = SFlashVarValue::CreateUndefined();
	float textWidth = 0.f;
	if (pNameText->GetMember("textWidth", val))
	{
		textWidth = (float)val.GetDouble();
	}
	HUD_FLASHOBJ_SAFERELEASE(pNameText);

	CryFixedStringT<64> strikeoutPath;
	strikeoutPath.Format("ScoreElement_PTR.EnemyText%d.strikeout", m_playerData[playerId].m_positionIn3Last);
	IFlashVariableObject * pStrikeout = NULL;
	HUD_FLASHVAROBJ_REG(m_pAsset, strikeoutPath.c_str(), pStrikeout);
	if (textWidth > 0.f)
	{
		pStrikeout->SetVisible(true);
		pStrikeout->SetMember("_width", textWidth);
	}
	else
	{
		pStrikeout->SetVisible(false);
	}
	HUD_FLASHOBJ_SAFERELEASE(pStrikeout);

	SoldiersLeftBigMessage();

	UpdateBattleStatus();
}

//-------------------------------------------------------------------------
void CHUD_PredatorScoreElement::UpdateBattleStatus()
{
	CryFixedStringT<64> text;

	if (!m_bBetweenRounds) // Between rounds, the text will be an empty string
	{
		if (!m_bShowingLast3List)
		{
			if (m_bLocalPlayerIsSoldier)
			{
				text = "@ui_objective_predator_survive";
			}
			else
			{
				text = "@ui_objective_predator_hunt";
			}
		}
		else
		{
			switch (m_numRemainingSoldiers)
			{
			case 3:
				{
					text = "@ui_objective_predator_three_remaining";
				}
				break;
			case 2:
				{
					text = "@ui_objective_predator_two_remaining";
				}
				break;
			case 1:
				{
					if (m_bLocalPlayerIsSoldier)
					{
						text = "@ui_objective_predator_last_stand";
					}
					else
					{
						text = "@ui_objective_predator_one_remaining";
					}
				}
				break;
			}
		}
	}

	IFlashVariableObject * pText = NULL;
	HUD_FLASHVAROBJ_REG(m_pAsset, "ScoreElement_PTR.GameStateText", pText);
	pText->SetText(text.c_str());
	HUD_FLASHOBJ_SAFERELEASE(pText);
}

void CHUD_PredatorScoreElement::SoldiersLeftBigMessage() const
{
	CryFixedStringT<32> message;

	switch (m_numRemainingSoldiers)
	{
	case 3:
		{
			message = "@ui_popup_predator_three_remaining";
		}
		break;
	case 2:
		{
			message = "@ui_popup_predator_two_remaining";
		}
		break;
	case 1:
		{
			if (m_bLocalPlayerIsSoldier)
			{
				message = "@ui_popup_predator_last_stand";
			}
			else
			{
				message = "@ui_popup_predator_one_remaining";
			}
		}
		break;
	}

	if (!message.empty())
	{
		SHUDEventWrapper::GameStateNotify(message.c_str());
	}
}