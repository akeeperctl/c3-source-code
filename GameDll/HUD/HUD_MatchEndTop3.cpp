#include "StdAfx.h"
#include "HUD_MatchEndTop3.h"

#include "HUD.h"
#include "HUD/HUDUtils.h"
#include "HUD/IHUDAsset.h"
#include "HUD/ScreenLayoutManager.h"

#include "Flash/Flash.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"
#include "FrontEnd/Multiplayer/UIScoreboard.h"

#include "GameRules.h"
#include "GameRulesModules/IGameRulesStateModule.h"
#include "Player.h"

#include "Effects/GameEffects/NanoGlassGameEffect.h"

#include "Audio/Announcer.h"

#define HUD_MATCHENDTOP3_FLASH_ASSET_NAME  "MatchEndTop3"

//------------------------------------------------------------------------
CHUD_MatchEndTop3::CHUD_MatchEndTop3()
{
	m_musicSignal = INVALID_AUDIOSIGNAL_ID;
	m_announcement = INVALID_ANNOUNCEMENT_ID;
	m_draw = false;
	m_endGame = true;
}

//------------------------------------------------------------------------
CHUD_MatchEndTop3::~CHUD_MatchEndTop3()
{
}

//------------------------------------------------------------------------
void CHUD_MatchEndTop3::Reload()
{
}

//------------------------------------------------------------------------
void CHUD_MatchEndTop3::OnHUDEvent(const SHUDEvent& hudEvent)
{
	switch(hudEvent.eventType)
	{
	case eHUDEvent_OnKillCamStartPlay:
		{
			m_draw = false;
		}
		break;
	case eHUDEvent_GameEnded:
	{
		m_endGame = true;
		CFlashFrontEnd *flashMenu = g_pGame->GetFlashMenu();
		CMPMenuHub *mpMenuHub = flashMenu ? flashMenu->GetMPMenu() : NULL;
		CUIScoreboard *scoreboard = mpMenuHub ? mpMenuHub->GetScoreboardUI() : NULL;
		if (scoreboard)
		{
			const int  winnerId = hudEvent.GetData(0).GetInt();  // nb. this can be either a team id or an entity id, depending on whether it's a team game or not
			const bool  clientScoreIsTop = hudEvent.GetData(1).GetBool();
			const EGameOverReason endReason = static_cast<EGameOverReason>(hudEvent.GetData(2).GetInt());

			CryFixedStringT<80>  message = 0;
			if (endReason == EGOR_OpponentsDisconnected)
			{
				if (g_pGame->GetGameRules())
				{
					if (g_pGame->GetGameRules()->GetTeamCount() > 0)
					{
						if ((winnerId == 1) || (winnerId == 2))
						{
							CryFixedStringT<16>  strWinTeamName;
							strWinTeamName.Format("@ui_hud_team_%d", winnerId);
							message = CHUDUtils::LocalizeString("@ui_mp_GameWinnerAllOpponentTeamLeft", strWinTeamName);
						}
						else
						{
							message = CHUDUtils::LocalizeString("@ui_mp_GameWinnerAllOpponentTeamLeftDraw");
						}
					}
					else if (IEntity *pWinnerEnt=gEnv->pEntitySystem->GetEntity(winnerId))
					{
						message = CHUDUtils::LocalizeString("@ui_mp_GameWinnerAllOpponentsLeft", pWinnerEnt->GetName());
					}
				}
			}
			else if (endReason == EGOR_DrawRoundsResolvedWithMessage)
			{
				message = static_cast<const char *>(hudEvent.GetData(3).GetPtr());
			}
			const int  winningResolution = hudEvent.GetData(4).GetInt();

			if (IFlashPlayer* pScoreboardFlashPlayer=GetAsset(HUD_MATCHENDTOP3_FLASH_ASSET_NAME)->GetFlashPlayer())
			{
				scoreboard->UpdateEndScoreboard(pScoreboardFlashPlayer, true, winnerId, endReason, clientScoreIsTop, message.c_str(), NULL, winningResolution);
				pScoreboardFlashPlayer->SetVisible(false);
			}
			scoreboard->StoreCurrentScoreboard(true);
		}
		m_draw = true;
		CPlayer *pClient = static_cast<CPlayer *>(gEnv->pGame->GetIGameFramework()->GetClientActor());
		if(pClient)
		{
			pClient->SetClientSoundmood(CPlayer::ESoundmood_PostGame);
		}
		m_musicSignal = static_cast<TAudioSignalID>(hudEvent.GetData(5).GetInt());
		m_announcement = static_cast<EAnnouncementID>(hudEvent.GetData(6).GetInt());
	}
	break;
	case eHUDEvent_OnRoundEnd:
		{
			m_endGame = false;
			CFlashFrontEnd *flashMenu = g_pGame->GetFlashMenu();
			CMPMenuHub *mpMenuHub = flashMenu ? flashMenu->GetMPMenu() : NULL;
			CUIScoreboard *pScoreboard = mpMenuHub ? mpMenuHub->GetScoreboardUI() : NULL;
			if (pScoreboard)
			{
				if (IFlashPlayer* pScoreboardFlashPlayer=GetAsset(HUD_MATCHENDTOP3_FLASH_ASSET_NAME)->GetFlashPlayer())
				{
					const int winner = hudEvent.GetData(0).GetInt();
					const bool clientScoreIsTop = hudEvent.GetData(1).GetBool();
					const char* messageVictoryDesc = static_cast<const char*>(hudEvent.GetData(2).GetPtr());
					const char* messageVictory = static_cast<const char*>(hudEvent.GetData(3).GetPtr());
					m_musicSignal = static_cast<TAudioSignalID>(hudEvent.GetData(4).GetInt());
					m_announcement = static_cast<EAnnouncementID>(hudEvent.GetData(5).GetInt());
					pScoreboard->UpdateEndScoreboard(pScoreboardFlashPlayer, false, winner, EGOR_Unknown, clientScoreIsTop, messageVictoryDesc, messageVictory);
					pScoreboardFlashPlayer->SetVisible(false);
				}
			}
			m_draw = true;
			CPlayer *pClient = static_cast<CPlayer *>(gEnv->pGame->GetIGameFramework()->GetClientActor());
			if(pClient)
			{
				pClient->SetClientSoundmood(CPlayer::ESoundmood_PostGame);
			}
		}
		break;
	case eHUDEvent_MakeMatchEndScoreboardVisible:
		{
			const bool bVisible = hudEvent.GetData(0).GetBool();
			if (bVisible)
			{
				if (IFlashPlayer* pScoreboardFlashPlayer=GetAsset(HUD_MATCHENDTOP3_FLASH_ASSET_NAME)->GetFlashPlayer())
				{
					pScoreboardFlashPlayer->Invoke0("SetTexturePositions");
				}

				if(m_musicSignal != INVALID_AUDIOSIGNAL_ID)
				{
					CAudioSignalPlayer::JustPlay(m_musicSignal);
				}

				if(m_announcement != INVALID_ANNOUNCEMENT_ID)
				{
					CAnnouncer::GetInstance()->ForceAnnounce(m_announcement, CAnnouncer::eAC_always);
				}

				if (CNanoGlassGameEffect* pNanoGlassGameEffect=g_pGame->GetNanoGlassGameEffect())
				{
					pNanoGlassGameEffect->SetMenu(true);
				}

				if (IFlashPlayer* pScoreboardFlashPlayer=GetAsset(HUD_MATCHENDTOP3_FLASH_ASSET_NAME)->GetFlashPlayer())
				{
					pScoreboardFlashPlayer->SetVisible(true);
					CFlashFrontEnd *flashMenu = g_pGame->GetFlashMenu();
					CMPMenuHub *mpMenuHub = flashMenu ? flashMenu->GetMPMenu() : NULL;
					CUIScoreboard *pScoreboard = mpMenuHub ? mpMenuHub->GetScoreboardUI() : NULL;
					if (pScoreboard)
					{
						pScoreboard->ScoreVisible(pScoreboardFlashPlayer, m_endGame);
					}
				}
				m_draw = true;
			}
			else
			{
				if (CNanoGlassGameEffect* pNanoGlassGameEffect=g_pGame->GetNanoGlassGameEffect())
				{
					pNanoGlassGameEffect->SetMenu(false);
				}

				m_draw = false;
			}
		}
		break;
	default:
		CRY_ASSERT_MESSAGE(0, "CHUD_MatchEndTop3 - Unhandled hud event");
		break;
	}
}

//------------------------------------------------------------------------
void CHUD_MatchEndTop3::Init()
{
}

//------------------------------------------------------------------------
void CHUD_MatchEndTop3::Update(float frameTime)
{
	if (m_draw)
	{
		IHUDAsset* pAsset = GetAsset(HUD_MATCHENDTOP3_FLASH_ASSET_NAME);
		pAsset->Update(frameTime);

		const float assetWidth = 1280;
		const float assetHeight = 720;
		const float assetAspect = assetHeight/assetWidth;
		
		const float renderWidth = (float)gEnv->pRenderer->GetWidth();
		const float renderHeight = (float)gEnv->pRenderer->GetHeight();
		const float renderAspect = renderHeight/renderWidth;

		float x = 0.0f;
		float y = 0.0f;
		float w = 1.0f;
		float h = 1.0f;

		if(assetAspect > renderAspect)
		{
			// 
			const float assetRenderHeight = renderHeight;
			// cppcheck-suppress zerodiv
			const float assetRenderWidth = assetRenderHeight/assetAspect;
			const float deltaWidth = renderWidth-assetRenderWidth;
			const float invRenderWidth = 1.0f/renderWidth;
			x = deltaWidth*0.5f*invRenderWidth;
			w = assetRenderWidth*invRenderWidth;
		}
		else
		{
			const float assetRenderWidth = renderWidth;
			const float assetRenderHeight = assetRenderWidth*assetAspect;
			const float deltaHeight = renderHeight-assetRenderHeight;
			const float invRenderHeight = 1.0f/renderHeight;
			y = deltaHeight*0.5f*invRenderHeight;
			h = assetRenderHeight*invRenderHeight;
		}
		//g_pGame->GetHUD()->GetLayoutManager()->SetSafeArea(eHSAID_fullscreen);
		pAsset->SetPositionAndSize(x,y, w, h);
	}
}

//------------------------------------------------------------------------
void CHUD_MatchEndTop3::Draw()
{
	if (m_draw)
	{
		GetAsset(HUD_MATCHENDTOP3_FLASH_ASSET_NAME)->Draw();
	}
}

