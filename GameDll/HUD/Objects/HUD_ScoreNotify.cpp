#include "StdAfx.h"
#include "HUD_ScoreNotify.h"

#include "GameCVars.h"
#include "GameCodeCoverage/GameCodeCoverageTracker.h"
#include "GameRulesModules/GameRulesStandardScoring.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDEventWrapper.h"

//#include "HUD/Objects/HUD_NotifyPvPScoreMessage.h"
#include "HUD/Objects/HUD_NotifySimpleScoreMessage.h"
#include "HUD/Objects/HUD_NotifySimpleBannerMessage.h"
#include "Audio/AudioSignalPlayer.h"
#include "Actor.h"
#include "GameRules.h"
#include "Player.h"
#include "Audio/Announcer.h"
#include "Network/Lobby/GameLobby.h"

#if ENABLE_HUD_EXTRA_DEBUG
#include "Utility/CryWatch.h"
#include "HUD/HUDObjectManager.h"
#endif // ENABLE_HUD_EXTRA_DEBUG

#define SIMPLE_ROOT_INTRO_END_FRAME 19
#define SIMPLE_END_FRAME 100
#define SIMPLE_ROOT_OUTRO_START 55
#define SIMPLE_ROOT_END_FRAME 65

#define BAN_ROOT_INTRO_END_FRAME 40
#define BAN_SCORE_END_FRAME 100
#define BAN_ROOT_OUTRO_START 40
#define BAN_ROOT_OUTRO_END_FRAME 65

CHUD_ScoreNotify::CHUD_ScoreNotify() 
: m_pSimpleScoreDisplay(new CHUD_Notify_SimpleScoreMessage)
, m_pSimpleBannerMessage( new CHUD_Notify_SimpleBannerMessage)
//, m_pPvPScoreDisplay(new CHUD_Notify_PvPScoreMessage)
, m_currentDisplay(NULL)
, m_currentFanfareDisplay(NULL)
, m_voMainScoreAnim(NULL)
, m_voScoreNumberAnim(NULL)
, m_frameIncrement(0.0f)
, m_frameStepTracker(1)
, m_rootCurFrame(1)
, m_simpleCurFrame(1)
, m_pvpCurFrame(1)
, m_bannerCurFrame(1)
, m_frameAdvanceRemainder(0.f)
, m_isActive(false)
, m_playSounds(true)
, m_signalNotifyKill(INVALID_AUDIOSIGNAL_ID)
, m_signalNotifyAssist(INVALID_AUDIOSIGNAL_ID)
, m_signalNotifySkillKill(INVALID_AUDIOSIGNAL_ID)
, m_signalNotifySkillAssessment(INVALID_AUDIOSIGNAL_ID)
, m_signalNotifyOnNewMedal(INVALID_AUDIOSIGNAL_ID)
, m_signalNotifyPromotion(INVALID_AUDIOSIGNAL_ID)
, m_signalNotifyScore(INVALID_AUDIOSIGNAL_ID)
, m_signalNotifyPerk(INVALID_AUDIOSIGNAL_ID)
, m_signalNotifyRoundMessage(INVALID_AUDIOSIGNAL_ID)
, m_signalNotifyCombiCapObjCapturing(INVALID_AUDIOSIGNAL_ID)
{

	CGameAudio* pGameAudio = g_pGame->GetGameAudio();
	m_signalNotifyKill = pGameAudio->GetSignalID("Notify_kill");
	m_signalNotifyAssist = pGameAudio->GetSignalID("Notify_assist");
	m_signalNotifySkillKill = pGameAudio->GetSignalID("Notify_skillKill");
	m_signalNotifySkillAssessment = pGameAudio->GetSignalID("AssessmentComplete");		
	m_signalNotifyOnNewMedal = pGameAudio->GetSignalID("Notify_skillKill");					// TODO - change to On New Medal one when we have one
	m_signalNotifyPromotion = pGameAudio->GetSignalID("Notify_promotion");
	m_signalNotifyScore = pGameAudio->GetSignalID("Notify_score");
	m_signalNotifyPerk = pGameAudio->GetSignalID("Notify_perk");
	m_signalNotifyRoundMessage = pGameAudio->GetSignalID("Notify_roundMessage");
	m_signalNotifyCombiCapObjCapturing = pGameAudio->GetSignalID("Notify_CombiCapObjCapturing");
}

CHUD_ScoreNotify::~CHUD_ScoreNotify()
{
	delete m_pSimpleScoreDisplay;
	delete m_pSimpleBannerMessage;
	//delete m_pPvPScoreDisplay;
}

void CHUD_ScoreNotify::Init( void )
{
	/*
	// hide scores for pro mode
	if( g_pGameCVars->g_modevarivar_proHud )
	{
		// TODO
	}
	*/


	// Simple Scores
	{
		IHUDAsset* pSimpleScoreAsset = GetAsset("ScoreSimple");
		const char* simpleRoot = "ScorePlayer"; // This root is wrong.. fix later. Currently unused in subsequent init

		m_pSimpleScoreDisplay->Init( pSimpleScoreAsset, simpleRoot );
	}

	{
		IHUDAsset *pSimpleBannerAsset = GetAsset("SmallBanner");
		const char *simpleRoot = "HUD_SmallPopup";
		m_pSimpleBannerMessage->Init( pSimpleBannerAsset, simpleRoot);
	}

	/*
	// Other player scores
	{
		IHUDAsset* pPvPAsset = GetAsset("ScorePvP");
		const char* pvpRoot = "ScorePlayer";

		m_pPvPScoreDisplay->Init( pPvPAsset, pvpRoot );
	}
	*/

	{
		IHUDAsset *pSkillKillAsset = GetAsset("HUD_SkillKillPopup");
		const char *skillKillRoot = "HUD_SkillKillPopup";
		m_fanfareSkillKillMessage.Init(pSkillKillAsset, skillKillRoot);
	}

	{
		IHUDAsset *pSkillAssessmentAsset = GetAsset("HUD_SkillAssessmentPopup");
		const char *skillAssessmentRoot = "HUD_SkillAssesmentPopup";
		m_fanfareSkillAssessmentMessage.Init(pSkillAssessmentAsset, skillAssessmentRoot);
	}

	{
		IHUDAsset *pBonusAsset = GetAsset("HUD_BonusPopup");
		const char *bonusRoot = "HUD_BonusPopup";
		m_fanfarePerkMessage.Init(pBonusAsset, bonusRoot);
	}
	
	{
		IHUDAsset *pRankAsset = GetAsset("HUD_RankPopup");
		const char *rankRoot = "HUD_RankPopup";
		m_fanfareRankMessage.Init(pRankAsset, rankRoot);
	}

	{
		IHUDAsset *pBannerAsset = GetAsset("HUD_BannerPopup");
		const char *bannerRoot = "HUD_BannerPopup";
		m_fanfareBannerMessage.Init(pBannerAsset, bannerRoot);
	}

	{
		IHUDAsset *pTeamAsset = GetAsset("HUD_TeamPopup");
		const char *teamRoot = "HUD_TeamPopup";
		m_fanfareTeamMessage.Init(pTeamAsset, teamRoot);
	
	}

	{
		IHUDAsset *pPointsAsset = GetAsset("HUD_ScorePoints");
		const char *pointsRoot = "HUD_PointsPopup";
		m_simplePoints.Init(pPointsAsset, pointsRoot);
	}

	SetVisible(false);
}

void CHUD_ScoreNotify::PreDelete( void )
{
	// util references to other assets, i.e. one of the below - put here in case of ref-counting.
	m_voMainScoreAnim = NULL;
	m_voScoreNumberAnim = NULL;

	m_pSimpleScoreDisplay->PreDelete();
	m_pSimpleBannerMessage->PreDelete();
	//m_pPvPScoreDisplay->PreDelete();

	m_fanfarePerkMessage.PreDelete();
	m_fanfareRankMessage.PreDelete();
	m_fanfareSkillKillMessage.PreDelete();
	m_fanfareSkillAssessmentMessage.PreDelete();
	m_fanfareBannerMessage.PreDelete();
	m_fanfareTeamMessage.PreDelete();
	m_simplePoints.PreDelete();

	//HUD_FLASHOBJ_SAFERELEASE( m_voScoreNotify_PvP_Dogtag );
	//m_otherPlayer_Dogtag.reset();
}

void CHUD_ScoreNotify::AlwaysUpdate( float frameTime )
{
#if ENABLE_HUD_EXTRA_DEBUG 
	if( g_pGame->GetHUD()->GetCVars()->hud_scores_debug)
	{
		CryWatch( "m_frameIncrement %.2f, m_frameStepTracker %d, m_rootCurFrame %d, m_simpleCurFrame %d, m_pvpCurFrame %d, m_bannerCurFrame %d", m_frameIncrement, m_frameStepTracker, m_rootCurFrame, m_simpleCurFrame, m_pvpCurFrame, m_bannerCurFrame);
		CryWatch( "m_messageList.size() %d, m_fanfareMessageList.size() %d", m_messageList.size(), m_fanfareMessageList.size() );
	}
#endif // ENABLE_HUD_EXTRA_DEBUG

	static const int kFlashFrameRate = 30;
	static const float kFlashFrameDuration = 1.0f / kFlashFrameRate;

	CHUDCVars* pVars = g_pGame->GetHUD()->GetCVars();
	float frameAdvanceRemainderWas=m_frameAdvanceRemainder;
	float timeToIncrementAnim = m_frameAdvanceRemainder + (frameTime * pVars->hud_messages_speedScale);
	int framesToIncrementAnim = static_cast<int>(floor(timeToIncrementAnim * kFlashFrameRate)); // == timeToIncrementAnim / kFlashFrameDuration;
	float frameIncrementDuration = framesToIncrementAnim * kFlashFrameDuration;
	m_frameAdvanceRemainder = timeToIncrementAnim - frameIncrementDuration;

	//CryLog("CHUD_ScoreNotify::Update() frameTime=%f; framesToIncrementAnim=%d", frameTime, framesToIncrementAnim);

	// to get smoother updates need to let this through even if the frames haven't increased
	//if( framesToIncrementAnim > 0 )
	{
		if( m_currentDisplay )
		{
			const bool stillPlaying = m_currentDisplay->UpdateFlash( framesToIncrementAnim, frameTime * pVars->hud_messages_speedScale);
			if( !stillPlaying )
			{
				m_messageList.pop_front(); // remove the recently finished message from the list
				ShowNextMessage();
			}
		}
		else
		{
			ShowNextMessage();
		}

		// TODO - must fix this and move it out of the timing from the main queue
		// the fanfare queue is seperate!!
		if (m_currentFanfareDisplay)
		{
			const bool stillPlaying = m_currentFanfareDisplay->UpdateFlash( framesToIncrementAnim, frameTime * pVars->hud_messages_speedScale );
			if (!stillPlaying)
			{
				m_fanfareMessageList.pop_front();	// remove the recently finished message from the list
				ShowNextFanfareMessage();
			}
		}
		else
		{
			ShowNextFanfareMessage();
		}

		m_simplePoints.UpdateFlash(framesToIncrementAnim, frameTime * pVars->hud_messages_speedScale );
	}
	

	m_pSimpleScoreDisplay->Update();
	m_pSimpleBannerMessage->Update();
	m_fanfarePerkMessage.Update();
	m_fanfareRankMessage.Update();
	m_fanfareSkillKillMessage.Update();
	m_fanfareSkillAssessmentMessage.Update();
	m_fanfareBannerMessage.Update();
	m_fanfareTeamMessage.Update();
	m_simplePoints.Update();
}

void CHUD_ScoreNotify::OnHUDEvent(const SHUDEvent& event)
{
	switch( event.eventType )
	{
		case eHUDEvent_OnUpdate :
			{
				// Always update even when not the current hudstate
				const float frameTime = event.eventFloatData;
				AlwaysUpdate(frameTime);
			}
			break;

		case eHUDEvent_MakeMatchEndScoreboardVisible:
		{

			m_playSounds=false;
			CryLog("CHUD_ScoreNotify::OnHudEvent() eHUDEvent_MakeMatchEndScoreboardVisible - stopping playing any sounds whilst showing end of game/round screens");

			// clear out the queues of all elements but the first element which is currently being played
			const int listSize=m_messageList.size();
			if (listSize > 1)
			{
				TScoreMessageList::iterator start=m_messageList.begin();
				TScoreMessageList::iterator end=m_messageList.end();
				start++;										// first element past front
				m_messageList.erase(start, end);
			}
			CryLog("CHUD_ScoreNotify::OnHUDEvent() eHUDEvent_MakeMatchEndScoreboardVisible - clearing out m_messageList size from %d to %d", listSize, (int)m_messageList.size());

			const int fanfareListSize=m_fanfareMessageList.size();
			if (fanfareListSize > 1)
			{
				TScoreMessageList::iterator start=m_fanfareMessageList.begin();
				TScoreMessageList::iterator end=m_fanfareMessageList.end();
				start++;										// first element past front
				m_fanfareMessageList.erase(start, end);
			}
			CryLog("CHUD_ScoreNotify::OnHUDEvent() eHUDEvent_MakeMatchEndScoreboardVisible - clearing out m_fanfareMessageList size from %d to %d", fanfareListSize, (int)m_fanfareMessageList.size());
			break;
		}
		case eHUDEvent_OnGameStart:
			m_playSounds=true;
			CryLog("CHUD_ScoreNotify::OnHudEvent() eHUDEvent_OnGameStart - turning sounds back on");
			break;
		case eHUDEvent_OnRoundStart:
			m_playSounds=true;
			CryLog("CHUD_ScoreNotify::OnHudEvent() eHUDEvent_OnRoundStart - turning sounds back on");
			break;

		case eHUDEvent_OnNewScore : // may be one of SinglePLayer or TwoPlayer or Pro
			{
				const SGameRulesScoreInfo& scoreInfo = *(static_cast<const SGameRulesScoreInfo*>(event.GetData(0).GetPtr()));
				NewScoreElement( scoreInfo );
			}
			break;
		case eHUDEvent_OnGameStateNotifyMessage: // Banner - to remove!?
			{
				const char* msg = static_cast<const char*>(event.GetData(0).GetPtr());
				
				const SHUDEventWrapper::SMsgAudio*  pAudio = NULL;
				bool loop = false;

				//When called through SHUDEventWrapperUtils::InternalGenericMessageNotify we have 2 extra params to process
				if(event.GetDataSize() == 3)
				{
					loop = event.GetData(1).GetBool();
					pAudio = static_cast<const SHUDEventWrapper::SMsgAudio*>(event.GetData(2).GetPtr());
				}

				NewFanfareBannerMessage( msg, pAudio, loop );
			}
			break;
		case eHUDEvent_OnRoundMessage:     // Banner
			{
				assert( event.GetDataSize() == 3 );
				const char* msg = static_cast<const char*>(event.GetData(0).GetPtr());
				const bool loop = event.GetData(1).GetBool();

				SHUDEventWrapper::SMsgAudio  defaultAudio (m_signalNotifyRoundMessage);

				const SHUDEventWrapper::SMsgAudio*  pAudio = static_cast<const SHUDEventWrapper::SMsgAudio*>(event.GetData(2).GetPtr());
				if (!pAudio ||
						(pAudio->m_type == SHUDEventWrapper::SMsgAudio::eT_None) ||
						((pAudio->m_type == SHUDEventWrapper::SMsgAudio::eT_Signal) && (pAudio->m_datau.signal.id == INVALID_AUDIOSIGNAL_ID)))
				{
					pAudio = &defaultAudio;
				}

				NewFanfareBannerMessage( msg, pAudio, loop );
			}
			break;
		case eHUDEvent_OnTeamMessage:
			{
				assert( event.GetDataSize() == 7 );
				const char* msg = static_cast<const char*>(event.GetData(0).GetPtr());
				const int team = event.GetData(1).GetInt();

				const SHUDEventWrapper::SMsgAudio*  pAudio = static_cast<const SHUDEventWrapper::SMsgAudio*>(event.GetData(2).GetPtr());

				const bool bShowTeamName = event.GetData(3).GetBool();
				const bool bShowTeamIcon = event.GetData(4).GetBool();
				const char * pCustomHeader = (const char *)event.GetData(5).GetPtr();
				const float timeToHoldPauseState = event.GetData(6).GetFloat();

				NewTeamMessage(msg, team, pAudio, bShowTeamName, bShowTeamIcon, pCustomHeader, timeToHoldPauseState);
			}
			break;
		case eHUDEvent_OnSimpleBannerMessage:
			{
				assert(event.GetDataSize() == 3);
				const char* msg = static_cast<const char*>(event.GetData(0).GetPtr());
				const SHUDEventWrapper::SMsgAudio*  pAudio = static_cast<const SHUDEventWrapper::SMsgAudio*>(event.GetData(1).GetPtr());
				const float timeToHoldPauseState = event.GetData(2).GetFloat();

				NewSimpleBannerMessage(msg, pAudio, timeToHoldPauseState);
			}
			break;
		case eHUDEvent_FlushMpMessages :
			{
				//if (m_activeQueueMessageIdx >= 0)
				//{
				//	MessageData* pCurrentQueueItem = m_messageQueue[m_activeQueueMessageIdx];
				//	assert(!pCurrentQueueItem->m_permanentlyOn);
				//	pCurrentQueueItem->m_permanentlyOn = false;
				//	m_frameStepTracker = HUD_SCORE_NUMBER_OF_ANIM_FRAMES+1; // should force the next message to show next boot. HAX. priority queue needed!
				//}
			}
			break;
		case eHUDEvent_OnServerMessage:             // MOVE TO BANNER
			{
				assert( event.GetDataSize() == 1 );
				const char* msg = (const char*)( event.GetData(0).GetPtr() );
				CryLog ("[HUD] Told to display message from server %p '%s'", msg, msg);
				INDENT_LOG_DURING_SCOPE();
				NewFanfareBannerMessage( msg, NULL, false );
			}
			break;
		case eHUDEvent_OnLocalPlayerKilled:
			{
				const bool proMode = gEnv->bMultiplayer && g_pGameCVars->g_modevarivar_proHud;
				if(proMode)
				{
					CActor* pClientActor = static_cast<CActor*>(gEnv->pGame->GetIGameFramework()->GetClientActor());
					if(pClientActor)
					{
						assert( event.GetDataSize() == 1 );
						EntityId shooterId = static_cast<EntityId>( event.GetData(0).GetInt() );

						IActor* pActor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(shooterId);
						if(pActor)
						{
							const int friendly = pClientActor->IsFriendlyEntity(shooterId);

							CryFixedStringT<DISPLAY_NAME_LENGTH> shooterName("Unknown");
							if (shooterId)
							{
								if (CGameLobby *pGameLobby = g_pGame->GetGameLobby())
								{
									g_pGame->GetGameLobby()->GetPlayerDisplayNameFromEntity( shooterId, shooterName );
								}
							}

							const char* msg = CHUDUtils::LocalizeString(friendly ? "@ui_scorepopup_teamkillby" : "@ui_scorepopup_killedby", shooterName.c_str(), NULL);
							NewFanfareBannerMessage( msg, NULL, false );
						}
					}
				}
			}
			break;
		case eHUDEvent_OnNewSkillKill :
			{
				const EPPType type = static_cast<EPPType>(event.GetData(0).GetInt());
				const int xp = event.GetData(1).GetInt();
				const bool supportBonus = event.GetData(2).GetBool();

				NewSkillKillMessage(type, xp, supportBonus, m_signalNotifySkillKill);
			}
			break;
		case eHUDEvent_OnAssessmentComplete:
			{
				const char* groupName = (const char*) event.GetData(0).GetPtr();				// ie. ledge grab
				const char* assessmentName = (const char*) event.GetData(1).GetPtr();		// level 1
				const char* description = (const char*) event.GetData(2).GetPtr();			// get %d ledge grabs
				const char* descriptionParam = (const char*) event.GetData(3).GetPtr();			// get %d ledge grabs
				const int xp = event.GetData(4).GetInt();

				NewSkillAssessmentMessage(groupName, description, descriptionParam, xp, m_signalNotifySkillAssessment);
			}
			break;
		case eHUDEvent_OnChallengeComplete:
			{
				CryFixedStringT<32> groupName = (const char*) event.GetData(0).GetPtr();			// ie. chance/lobby/social
				const char* assessmentName = (const char*) event.GetData(1).GetPtr();		// e.g. Ultimate frisbee
				const char* description = (const char*) event.GetData(2).GetPtr();			// get %d thrown object kills
				const char* descriptionParam = (const char*) event.GetData(3).GetPtr();		
				const int xp = event.GetData(4).GetInt();

				NewChallengeCompleteMessage(groupName.c_str(), assessmentName, xp, m_signalNotifySkillAssessment);
			}
			break;
		case eHUDEvent_OnNewMedalAward:
			{
				const char* name = (const char*)event.GetData(0).GetPtr();
				const char* description = (const char*)event.GetData(1).GetPtr();
				const char* descriptionParam = (const char*)event.GetData(2).GetPtr();
				NewSkillAssessmentMessage(name, description, descriptionParam, 0, m_signalNotifyOnNewMedal);
			}
			break;
		case eHUDEvent_OnPromotionMessage:
			{
				const char* rankName = static_cast<const char*>( event.GetData(0).GetPtr() );
				const int   rank = event.GetData(1).GetInt();
				const int   xpRequired = event.GetData(2).GetInt();

				//const char* msg = CHUDUtils::LocalizeString("@pp_promoted", rankName);

				// TODO remove unused points param and storage
				// maybe save the name of the rank rather than recalculating it later?
				NewRankMessage(rank, xpRequired, m_signalNotifyPromotion);
			}
			break;
			case eHUDEvent_OnPerkIconChanged:
			{
				EPerks perkId = (EPerks) event.GetData(0).GetInt();
				bool active=event.GetData(1).GetBool();
				
				// only interested in perks being earned, not lost
				if (active)
				{
					NewBonusPerkMessage(perkId, m_signalNotifyPerk);
				}
			}
			break;
			case eHUDEvent_OnSuddenDeath:
				{
					const char* msg = CHUDUtils::LocalizeString("@ui_scorepopup_suddendeath");
					NewFanfareBannerMessage( msg, NULL, false );
				}
				break;
		default :
			CRY_ASSERT( !"Unhandled Event" );
			break;
	}
}

// Visibility is controlled internaly.
void CHUD_ScoreNotify::SetVisible( const bool show )
{
	const int messageListSize=m_messageList.size();
	const int fanfareMessageListSize=m_fanfareMessageList.size();
	const bool overallVisible = (show && m_isActive && (messageListSize > 0 || fanfareMessageListSize > 0)); // both queues
	const bool normalVisible = (show && m_isActive && messageListSize > 0);
	const bool fanfareVisible = (show && m_isActive && fanfareMessageListSize > 0);

	inherited::SetVisible(overallVisible);
	if(m_currentDisplay)
	{
		m_currentDisplay->SetVisible(normalVisible);
	}

	// handle m_currentFanfareDisplay
	if (m_currentFanfareDisplay)
	{
		m_currentFanfareDisplay->SetVisible(fanfareVisible);
	}

	if (overallVisible)
	{
		// turn off any of the not current displays
		// assuming the inherited setvisible will be showing all our shared assets
		if (m_pSimpleScoreDisplay != m_currentDisplay)
		{
			m_pSimpleScoreDisplay->SetVisible(false);
		}
		if (m_pSimpleBannerMessage != m_currentDisplay)
		{
			m_pSimpleBannerMessage->SetVisible(false);
		}

		if (!m_simplePoints.GetIsVisible())
		{
			m_simplePoints.SetVisible(false);
		}

		//if (m_pPvPScoreDisplay != m_currentDisplay)
		//{
		//		m_pPvPScoreDisplay->SetVisible(false);
		//}

		if (m_currentFanfareDisplay != &m_fanfarePerkMessage)
		{
			m_fanfarePerkMessage.SetVisible(false);
		}
		if (m_currentFanfareDisplay != &m_fanfareRankMessage)
		{
			m_fanfareRankMessage.SetVisible(false);
		}
		if (m_currentFanfareDisplay != &m_fanfareSkillKillMessage)
		{
			m_fanfareSkillKillMessage.SetVisible(false);
		}
		if (m_currentFanfareDisplay != &m_fanfareSkillAssessmentMessage)
		{
			m_fanfareSkillAssessmentMessage.SetVisible(false);
		}
		if (m_currentFanfareDisplay != &m_fanfareBannerMessage)
		{
			m_fanfareBannerMessage.SetVisible(false);
		}
		if (m_currentFanfareDisplay != &m_fanfareTeamMessage)
		{
			m_fanfareTeamMessage.SetVisible(false);
		}
	}
}

void CHUD_ScoreNotify::SetMessagesVisible(const bool show)
{
	if (m_isActive && m_currentDisplay)
	{
		m_currentDisplay->SetVisible(show);
	}
}

void CHUD_ScoreNotify::SetFanfareVisible(const bool show)
{
	// may not be needed if we can handle m_currentFanfareDisplay in SetVisible()
	if (m_isActive && m_currentFanfareDisplay)
	{
		m_currentFanfareDisplay->SetVisible(show);
	}
}

// If NOT visible in the active state then override visibility
// Show if returning to active state and we have messages to display.
void CHUD_ScoreNotify::StateActivated( const bool active )
{
	m_isActive = active;

	// update the active state in all notify classes
	m_pSimpleScoreDisplay->SetIsActive(active);  
	m_pSimpleBannerMessage->SetIsActive(active); 
	m_simplePoints.SetIsActive(active);
	m_fanfarePerkMessage.SetIsActive(active);
	m_fanfareRankMessage.SetIsActive(active);
	m_fanfareSkillKillMessage.SetIsActive(active);
	m_fanfareSkillAssessmentMessage.SetIsActive(active);
	m_fanfareBannerMessage.SetIsActive(active);
	m_fanfareTeamMessage.SetIsActive(active);

	if( !active )
	{
		SetVisible(false);
	}
	else if (m_messageList.size() > 0 || m_fanfareMessageList.size() > 0) // (m_messagesInQueue>0)
	{
		SetVisible(true);
	}
}

void CHUD_ScoreNotify::NewScoreElement( const SGameRulesScoreInfo& scoreInfo )
{
	// TODO - add old find matching !otherPlayerScore of same type and add score to it
	// whilst moving the score to be the next element to display

	if (!scoreInfo.score)
	{
		return;
	}

	int messageListSize=m_messageList.size();
	if (messageListSize < HUD_MAX_SCORE_QUEUE_SIZE)
	{
		MessageData newMessageData;
		SScoreMessage *newMessageScoreData = &newMessageData.m_scoreData;
		TScoreStringType& message = newMessageScoreData->message;


		newMessageScoreData->score = scoreInfo.score;
		newMessageScoreData->scoreType = scoreInfo.type;
		newMessageData.SetType(eSMT_SimpleScore);

		newMessageData.m_audio = SHUDEventWrapper::SMsgAudio(m_signalNotifyScore);

		CCCPOINT_IF(scoreInfo.score > 0, HUD_DisplayScoreIncrease);
		CCCPOINT_IF(scoreInfo.score < 0, HUD_DisplayScoreDecrease);

		CryFixedStringT<DISPLAY_NAME_LENGTH> victimName("Unknown");
		if (scoreInfo.data.PlayerKill.victim)
		{
			if (CGameLobby *pGameLobby = g_pGame->GetGameLobby())
			{
				g_pGame->GetGameLobby()->GetPlayerDisplayNameFromEntity( scoreInfo.data.PlayerKill.victim, victimName );
			}
		}


		switch( scoreInfo.type )
		{
		case EGRST_PlayerKill:                  // fall through intentional
		case EGRST_Extraction_AttackingKill:    // fall through intentional
		case EGRST_Extraction_DefendingKill:    // fall through intentional
		case EGRST_Gladiator_KillAsSoldier:		  // fall through intentional
		case EGRST_Gladiator_KillAsGladiator:
		case EGRST_Predator_KillAsSoldier:
		case EGRST_Predator_KillAsPredator:
			message = CHUDUtils::LocalizeString("@ui_scorepopup_killed", victimName.c_str(), NULL);
			newMessageData.SetType(eSMT_PlayerVsPlayerScore);
			newMessageData.m_audio = SHUDEventWrapper::SMsgAudio(m_signalNotifyKill);
			break;
		case EGRST_PlayerKillAssist:            
			message = CHUDUtils::LocalizeString("@ui_scorepopup_assist", victimName.c_str(), NULL);
			newMessageData.SetType(eSMT_PlayerVsPlayerScore);
			newMessageData.m_audio = SHUDEventWrapper::SMsgAudio(m_signalNotifyAssist);
			break;
		case EGRST_Tagged_PlayerKillAssist:            
			message = CHUDUtils::LocalizeString("@ui_scorepopup_tagassist", victimName.c_str(), NULL);
			newMessageData.SetType(eSMT_PlayerVsPlayerScore);
			newMessageData.m_audio = SHUDEventWrapper::SMsgAudio(m_signalNotifyAssist);
			break;
		case EGRST_PlayerTeamKill:              
			message = CHUDUtils::LocalizeString("@ui_scorepopup_teamkill", victimName.c_str(), NULL);
			newMessageData.SetType(eSMT_PlayerVsPlayerScore);
			break;
		case EGRST_Suicide:                     message = CHUDUtils::LocalizeString("@ui_scorepopup_suicide");			break;
		case EGRST_SingleHanded:                message = CHUDUtils::LocalizeString("@ui_scorepopup_singlehanded");			break;
		case EGRST_FlagAssist:                  message = CHUDUtils::LocalizeString("@ui_scorepopup_flagassist");			break;
		case EGRST_CaptureObjectiveHeld:        message = CHUDUtils::LocalizeString("@ui_scorepopup_objective_held");			break;
		case EGRST_CaptureObjectiveTaken:       message = CHUDUtils::LocalizeString("@ui_scorepopup_objective_taken");			break;
		case EGRST_CaptureObjectiveCompleted:   message = CHUDUtils::LocalizeString("@ui_scorepopup_objective_complete");			break;
		case EGRST_AON_Win:                     message = CHUDUtils::LocalizeString("@ui_scorepopup_aon_win");			break;
		case EGRST_AON_Draw:                    message = CHUDUtils::LocalizeString("@ui_scorepopup_aon_draw");			break;
		case EGRST_CarryObjectiveTaken:         GetGameModeSpecificScoreMessage("@ui_scorepopup_objective_taken", message);			break;
		case EGRST_CarryObjectiveRetrieved:     GetGameModeSpecificScoreMessage("@ui_scorepopup_objective_retrieved", message);			break;
		case EGRST_CarryObjectiveCarrierKilled: GetGameModeSpecificScoreMessage("@ui_scorepopup_carrier_killed", message);			break;
		case EGRST_CarryObjectiveDefended:      GetGameModeSpecificScoreMessage("@ui_scorepopup_objective_defended", message);			break;
		case EGRST_CarryObjectiveCompleted:     GetGameModeSpecificScoreMessage("@ui_scorepopup_objective_complete", message);			break;
		case EGRST_BombTheBaseCompleted:        message = CHUDUtils::LocalizeString("@ui_scorepopup_btb_complete");			break;
		case EGRST_KingOfTheHillObjectiveHeld:  message = CHUDUtils::LocalizeString("@ui_scorepopup_objective_held");			break;
		case EGRST_Predator_SurviveTimePeriod:	message = CHUDUtils::LocalizeString("@ui_scorepopup_predator_survive_time_period");		break;
		case EGRST_Predator_SurviveToEnd:				message = CHUDUtils::LocalizeString("@ui_scorepopup_predator_survive_to_end");		break;
		case EGRST_Predator_FinalKillAsPredator:
			message = CHUDUtils::LocalizeString("@ui_scorepopup_predator_final_kill", victimName.c_str(), NULL);
			newMessageData.SetType(eSMT_PlayerVsPlayerScore);
			newMessageData.m_audio = SHUDEventWrapper::SMsgAudio(m_signalNotifyKill);
			break;
		case EGRST_HoldObj_DefensiveKill:                  
			message = CHUDUtils::LocalizeString("@ui_scorepopup_holdobj_defensivekill", victimName.c_str(), NULL);
			newMessageData.SetType(eSMT_PlayerVsPlayerScore);
			break;
		case EGRST_HoldObj_OffensiveKill:                  
			message = CHUDUtils::LocalizeString("@ui_scorepopup_holdobj_offensivekill", victimName.c_str(), NULL);
			newMessageData.SetType(eSMT_PlayerVsPlayerScore);
			break;
		case EGRST_CombiCapObj_Att_PlayerKill:
			message = CHUDUtils::LocalizeString("@ui_scorepopup_combicapobj_att_playerkill", victimName.c_str(), NULL);
			newMessageData.SetType(eSMT_PlayerVsPlayerScore);
			break;
		case EGRST_CombiCapObj_Def_PlayerKill:
			message = CHUDUtils::LocalizeString("@ui_scorepopup_combicapobj_def_playerkill", victimName.c_str(), NULL);
			newMessageData.SetType(eSMT_PlayerVsPlayerScore);
			break;
		case EGRST_CombiCapObj_Win:
			message = CHUDUtils::LocalizeString("@ui_scorepopup_combicapobj_win");
			break;
		case EGRST_CombiCapObj_Def_Win_IntelRemainBonus_Max:
			message = CHUDUtils::LocalizeString("@ui_scorepopup_combicapobj_def_win_intelremainbonus_max");
			break;
		case EGRST_CombiCapObj_Att_Lost_IntelDownloadedBonus_Max:
			message = CHUDUtils::LocalizeString("@ui_scorepopup_combicapobj_att_lost_inteldownloadedbonus_max");
			break;
		case EGRST_CombiCapObj_Def_Lost_TimeRemainBonus_Max:
			message = CHUDUtils::LocalizeString("@ui_scorepopup_combicapobj_def_lost_timeremainbonus_max");
			break;
		case EGRST_CombiCapObj_Capturing_PerSec: 
			message = CHUDUtils::LocalizeString("@ui_scorepopup_combicapobj_capturing_persec");
			newMessageData.m_audio = SHUDEventWrapper::SMsgAudio(m_signalNotifyCombiCapObjCapturing);
			break;
		case EGRST_PowerStruggle_CaptureSpear:
			message = CHUDUtils::LocalizeString("@ui_msg_sp_spear_captured");
			break;
		case EGRST_Extraction_ObjectiveReturnDefend:
			message = CHUDUtils::LocalizeString("@ui_msg_ex_defended_a_returned_objective");
			break;
		default :
#ifndef _RELEASE
			if (scoreInfo.type >= 0 && scoreInfo.type < EGRST_Num)
			{
				CRY_ASSERT_TRACE( 0, ("HUD: ScoreNotify: Unhandled score type %d '%s'!", scoreInfo.type, CGameRulesStandardScoring::s_gamerulesScoreType[scoreInfo.type] ));
			}
			else
			{
				CRY_ASSERT_TRACE( 0, ("HUD: ScoreNotify: Invalid score type %d (valid range is 0 to %d)!", scoreInfo.type, EGRST_Num - 1 ));
			}
#endif
			break;
		}

		if( newMessageData.m_type == eSMT_PlayerVsPlayerScore )
		{
			CRY_ASSERT(scoreInfo.data.PlayerKill.victim);
			newMessageScoreData->victimId = scoreInfo.data.PlayerKill.victim;
		}
		else if( g_pGameCVars->g_modevarivar_proHud )
		{
			CryLogAlways("CHUD_ScoreNotify::NewScoreElement: NOT SHOWING AS IN PRO MODE! msg = '%s', victim = '%d'", message.c_str(), scoreInfo.data.PlayerKill.victim);
			return;
		}


		m_messageList.push_back(newMessageData);

		if (messageListSize == 0)	// 1st new one in queue
		{
			ShowNextMessage();
		}
	}
	else
	{
		HUDWarning("HUD: standard message list is full");
	}
}

void CHUD_ScoreNotify::NewSimpleBannerMessage(const TScoreStringType &msg, const SHUDEventWrapper::SMsgAudio* pAudio, const float timeToHoldPauseState)
{
	// TODO - add old find matching !otherPlayerScore of same type and add score to it
	// whilst moving the score to be the next element to display

	int messageListSize=m_messageList.size();
	if (messageListSize < HUD_MAX_SCORE_QUEUE_SIZE)
	{
		MessageData newMessageData;
		newMessageData.SetType(eSMT_SimpleBanner);
		SSimpleBannerMessageData* newMessageBannerData = &(newMessageData.m_bannerData);
		TScoreStringType& message = newMessageBannerData->line1;
		message = msg;

		newMessageBannerData->timeToHoldPauseState = timeToHoldPauseState;

		m_messageList.push_back(newMessageData);

		if (messageListSize == 0)	// 1st new one in queue
		{
			ShowNextMessage();
		}
	}
	else
	{
		HUDWarning("HUD: standard message list is full");
	}
}

void CHUD_ScoreNotify::NewFanfareBannerMessage(const TScoreStringType &msg, const SHUDEventWrapper::SMsgAudio* pAudio, const bool permanentlyOn )
{
	int messageListSize=m_fanfareMessageList.size();
	if (messageListSize < HUD_MAX_SCORE_QUEUE_SIZE)
	{
		MessageData newMessageData;
		newMessageData.SetType(eSMT_FanfareBanner);

		newMessageData.m_audio = (pAudio ? (*pAudio) : SHUDEventWrapper::kMsgAudioNULL);

		SSimpleBannerMessageData* newMessageBannerData = &(newMessageData.m_bannerData);
		TScoreStringType& message = newMessageBannerData->line1;

		CCCPOINT(HUD_DisplaySimpleBanner);

		// Set the data
		message = msg;

		m_fanfareMessageList.push_back(newMessageData);

		if (messageListSize == 0)	// 1st new one in queue
		{
			ShowNextFanfareMessage();
		}
	}
	else
	{
		HUDWarning("HUD: Fanfare message list is full");
	}
}

void CHUD_ScoreNotify::NewTeamMessage(const TScoreStringType &inMessage, const int inTeam, const SHUDEventWrapper::SMsgAudio* pAudio, const bool bShowTeamName, const bool bShowTeamIcon, const char * pCustomHeader, const float timeToHoldPauseState)
{
	int messageListSize=m_fanfareMessageList.size();
	if (messageListSize < HUD_MAX_SCORE_QUEUE_SIZE)
	{
		MessageData newMessageData;
		newMessageData.SetType(eSMT_Team);

		newMessageData.m_audio = (pAudio ? (*pAudio) : SHUDEventWrapper::kMsgAudioNULL);

		STeamMessageData* newMessageTeamData = &(newMessageData.m_teamMessageData);
		// Set the data
		newMessageTeamData->m_message = inMessage;
		newMessageTeamData->m_team = inTeam;
		newMessageTeamData->m_bShowTeamName = bShowTeamName;
		newMessageTeamData->m_bShowTeamIcon = bShowTeamIcon;
		newMessageTeamData->m_pCustomHeader = pCustomHeader;
		newMessageTeamData->m_timeToHoldInPausedState = timeToHoldPauseState;

		m_fanfareMessageList.push_back(newMessageData);

		if (messageListSize == 0)	// 1st new one in queue
		{
			ShowNextFanfareMessage();
		}
	}
	else
	{
		HUDWarning("HUD: Fanfare message list is full");
	}
}

void CHUD_ScoreNotify::NewBonusPerkMessage(const EPerks inPerkId, const TAudioSignalID inSignal)
{
	int tier=-1;
	bool isValidPerk=false;

	const SPerkData* pPerkData = CPerkManager::GetInstance()->GetPerkData(inPerkId);
	if( pPerkData != NULL && !pPerkData->IsDefault() )
	{
		if ( pPerkData->m_validity == ePerkValid_Rewards )
		{
			CActor* pLocalActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
			if( pLocalActor != NULL && pLocalActor->IsPlayer() )
			{
				CPlayer* pLocalPlayer = static_cast<CPlayer*>(pLocalActor);

				// sanity check
				assert( pLocalPlayer->IsPerkActive(inPerkId) );

				CBasePerk* pPerk = pLocalPlayer->GetPerkInstance(inPerkId);
				if ( pPerk )
				{
					//const char* perkDisplayName = pPerkData->GetShowOnScreenName();
					//const char* perkIDName = pPerkData->GetIDName();
					tier = pPerk->GetTier();
					isValidPerk=true;
				}
			}
		}
	}

	if (!isValidPerk)
	{
		return;
	}

	int messageListSize=m_fanfareMessageList.size();
	if (messageListSize < HUD_MAX_SCORE_QUEUE_SIZE)
	{
		MessageData newMessageData;
		newMessageData.SetType(eSMT_BonusPerk);
		newMessageData.m_audio = SHUDEventWrapper::SMsgAudio(inSignal);
		newMessageData.m_perkData.m_perkId = inPerkId;
		newMessageData.m_perkData.m_tier = tier;

		m_fanfareMessageList.push_back(newMessageData);

		if (messageListSize == 0)	// 1st new one in queue
		{
			ShowNextFanfareMessage();
		}
	}
	else
	{
		HUDWarning("HUD: Fanfare message list is full");
	}
}

void CHUD_ScoreNotify::NewRankMessage(const int inRankValue, const int inPoints, const TAudioSignalID inSignal)
{
	int messageListSize=m_fanfareMessageList.size();
	if (messageListSize < HUD_MAX_SCORE_QUEUE_SIZE)
	{
		MessageData newMessageData;
		newMessageData.SetType(eSMT_Rank);
		newMessageData.m_audio = SHUDEventWrapper::SMsgAudio(inSignal);
		newMessageData.m_rankData.m_rankValue = inRankValue;
		newMessageData.m_rankData.m_points = inPoints;

		m_fanfareMessageList.push_back(newMessageData);

		if (messageListSize == 0)	// 1st new one in queue
		{
			ShowNextFanfareMessage();
		}
	}
	else
	{
		HUDWarning("HUD: Fanfare message list is full");
	}
}

void CHUD_ScoreNotify::NewSkillKillMessage(EPPType inType, const int inPoints, const bool inSupportBonus, const TAudioSignalID inSignal)
{
	int messageListSize=m_fanfareMessageList.size();
	if (messageListSize < HUD_MAX_SCORE_QUEUE_SIZE)
	{
		MessageData newMessageData;
		newMessageData.SetType(eSMT_SkillKill);
		newMessageData.m_audio = SHUDEventWrapper::SMsgAudio(inSignal);
		newMessageData.m_skillKillData.m_type = inType;
		newMessageData.m_skillKillData.m_points = inPoints;
		newMessageData.m_skillKillData.m_supportBonus = inSupportBonus;


		m_fanfareMessageList.push_back(newMessageData);

		if (messageListSize == 0)	// 1st new one in queue
		{
			ShowNextFanfareMessage();
		}
	}
	else
	{
		HUDWarning("HUD: Fanfare message list is full");
	}
}

void CHUD_ScoreNotify::NewSkillAssessmentMessage(const char *inAssessmentName, const char *inDescription, const char* descriptionParam, const int inPoints, const TAudioSignalID inSignal)
{
	int messageListSize=m_fanfareMessageList.size();
	if (messageListSize < HUD_MAX_SCORE_QUEUE_SIZE)
	{
		MessageData newMessageData;
		newMessageData.SetType(eSMT_SkillAssessment);
		newMessageData.m_audio = SHUDEventWrapper::SMsgAudio(inSignal);
		newMessageData.m_skillAssessmentData.m_assessmentName = inAssessmentName;
		newMessageData.m_skillAssessmentData.m_assessmentDescription = CHUDUtils::LocalizeString( inDescription, descriptionParam );
		newMessageData.m_skillAssessmentData.m_points = inPoints;

		m_fanfareMessageList.push_back(newMessageData);

		if (messageListSize == 0)	// 1st new one in queue
		{
			ShowNextFanfareMessage();
		}
	}
	else
	{
		HUDWarning("HUD: Fanfare message list is full");
	}
}

void CHUD_ScoreNotify::NewChallengeCompleteMessage( const char *inGroupName, const char *inChallengeName, const int inPoints, const TAudioSignalID inSignal )
{
	int messageListSize=m_fanfareMessageList.size();
	if (messageListSize < HUD_MAX_SCORE_QUEUE_SIZE)
	{
		MessageData newMessageData;
		newMessageData.SetType(eSMT_SkillAssessment);
		newMessageData.m_audio = SHUDEventWrapper::SMsgAudio(inSignal);
		newMessageData.m_skillAssessmentData.m_assessmentName = "@mp_challenge_completed";
		newMessageData.m_skillAssessmentData.m_assessmentDescription = CHUDUtils::LocalizeStringUTF8Params("@mp_ca_group_name", inGroupName, inChallengeName); 
		newMessageData.m_skillAssessmentData.m_points = inPoints;

		m_fanfareMessageList.push_back(newMessageData);

		if (messageListSize == 0)	// 1st new one in queue
		{
			ShowNextFanfareMessage();
		}
	}
	else
	{
		HUDWarning("HUD: Fanfare message list is full");
	}
}


void CHUD_ScoreNotify::ShowNextMessage()
{
	int messageListSize=m_messageList.size();

	if (messageListSize == 0)
	{
		SetMessagesVisible(false);
		m_currentDisplay=NULL;
		return;
	}

	MessageData &front = m_messageList.front();
	switch(front.m_type)
	{
		case eSMT_SimpleScore:
		case eSMT_PlayerVsPlayerScore:
		{
			SScoreMessage* scoreMessageData = &(front.m_scoreData);
			SetDataScoreMessage(front.m_type, scoreMessageData);
			break;
		}
		case eSMT_SimpleBanner:
		{
			SetDataSimpleBannerMessage(front.m_bannerData.line1, front.m_bannerData.timeToHoldPauseState);
			break;
		}
	}

	if (m_currentDisplay)
	{
		m_currentDisplay->StartShow();
		SetMessagesVisible(true);
	}

	if (m_playSounds)
	{
		if (front.m_audio.m_type == SHUDEventWrapper::SMsgAudio::eT_Signal)
		{
			if (front.m_audio.m_datau.signal.id != INVALID_AUDIOSIGNAL_ID)
			{
				CAudioSignalPlayer::JustPlay(front.m_audio.m_datau.signal.id, ZERO);
			}
		}
		else if (front.m_audio.m_type == SHUDEventWrapper::SMsgAudio::eT_Announcement)
		{
			if (front.m_audio.m_datau.announcement.id)
			{
				CAnnouncer::GetInstance()->AnnounceFromTeamId(front.m_audio.m_datau.announcement.teamId, front.m_audio.m_datau.announcement.id, CAnnouncer::eAC_inGame);
			}
		}
		else
		{
			CRY_ASSERT_MESSAGE((front.m_audio.m_type == SHUDEventWrapper::SMsgAudio::eT_None), string().Format("Unhandled audio type '%d' bundled with this message", front.m_audio.m_type).c_str());
		}
	}
	else
	{
		CryLog("CHUD_ScoreNotify::ShowNextMessage() not playing sounds as m_playSounds=false");
	}
}

void CHUD_ScoreNotify::ShowNextFanfareMessage()
{
	int messageListSize=m_fanfareMessageList.size();

	if (messageListSize == 0)
	{
		SetFanfareVisible(false);
		m_currentFanfareDisplay=NULL;
		return;
	}

	MessageData &front = m_fanfareMessageList.front();
	switch(front.m_type)
	{
		case eSMT_BonusPerk:
		{
			SetDataBonusPerkMessage(front.m_perkData.m_perkId, front.m_perkData.m_tier);
			break;
		}
		case eSMT_Rank:
		{
			SetDataRankMessage(front.m_rankData.m_rankValue, front.m_rankData.m_points);
			break;
		}
		case eSMT_SkillKill:
		{
			SetDataSkillKillMessage(front.m_skillKillData.m_type, front.m_skillKillData.m_points, front.m_skillKillData.m_supportBonus);
			break;
		}
		case eSMT_SkillAssessment:
		{
			SetDataSkillAssessmentMessage(front.m_skillAssessmentData.m_assessmentName, front.m_skillAssessmentData.m_assessmentDescription, front.m_skillAssessmentData.m_points);
			break;
		}
		case eSMT_FanfareBanner:
		{
			SetDataBannerMessage(front.m_bannerData.line1);
			break;
		}
		case eSMT_Team:
		{
			SetDataTeamMessage(front.m_teamMessageData.m_message, front.m_teamMessageData.m_team, front.m_teamMessageData.m_bShowTeamName, front.m_teamMessageData.m_bShowTeamIcon, front.m_teamMessageData.m_pCustomHeader, front.m_teamMessageData.m_timeToHoldInPausedState);
			break;
		}
	}

	if (m_currentFanfareDisplay)
	{
		m_currentFanfareDisplay->StartShow();
		SetFanfareVisible(true);
	}

	if (m_playSounds)
	{
		if (front.m_audio.m_type == SHUDEventWrapper::SMsgAudio::eT_Signal)
		{
			if (front.m_audio.m_datau.signal.id != INVALID_AUDIOSIGNAL_ID)
			{
				CAudioSignalPlayer::JustPlay(front.m_audio.m_datau.signal.id);
			}
		}
		else if (front.m_audio.m_type == SHUDEventWrapper::SMsgAudio::eT_Announcement)
		{
			if (front.m_audio.m_datau.announcement.id)
			{
				CAnnouncer::GetInstance()->AnnounceFromTeamId(front.m_audio.m_datau.announcement.teamId, front.m_audio.m_datau.announcement.id, CAnnouncer::eAC_inGame);
			}
		}
		else
		{
			CRY_ASSERT_MESSAGE((front.m_audio.m_type == SHUDEventWrapper::SMsgAudio::eT_None), string().Format("Unhandled audio type '%d' bundled with this fanfare message", front.m_audio.m_type).c_str());
		}
	}
	else
	{
		CryLog("CHUD_ScoreNotify::ShowNextFanfareMessage() not playing sounds as m_playSounds=false");
	}
}

void CHUD_ScoreNotify::SetDataScoreMessage( EScorePopupMessageType type, SScoreMessage* scoreMessageData )
{
	// decide whether we're using the player related score or not.
	/*if( type == eSMT_PlayerVsPlayerScore )
	{
		m_pPvPScoreDisplay->SetDataScoreMessage(scoreMessageData);
		m_currentDisplay = m_pPvPScoreDisplay;
	}
	else*/
	{
		m_simplePoints.AddNewScoreToPoints(scoreMessageData->score);

		m_pSimpleScoreDisplay->SetDataScoreMessage(scoreMessageData);
		m_currentDisplay = m_pSimpleScoreDisplay;
	}
}

void CHUD_ScoreNotify::SetDataSimpleBannerMessage(const char *message, const float timeToHoldPauseState)
{
	m_pSimpleBannerMessage->SetData(message, timeToHoldPauseState);
	m_currentDisplay = m_pSimpleBannerMessage;
}

void CHUD_ScoreNotify::SetDataBannerMessage( const char* message )
{
	m_currentFanfareDisplay = &m_fanfareBannerMessage;
	m_fanfareBannerMessage.SetData(message);
}

void CHUD_ScoreNotify::SetDataTeamMessage( const char *inMessage, const int inTeam, const bool bShowTeamName, const bool bShowTeamIcon, const char * pCustomHeader, const float timeToHoldPauseState)
{
	m_currentFanfareDisplay = &m_fanfareTeamMessage;
	m_fanfareTeamMessage.SetData(inMessage, inTeam, bShowTeamName, bShowTeamIcon, pCustomHeader, timeToHoldPauseState);
}

void CHUD_ScoreNotify::SetDataBonusPerkMessage(const EPerks inPerkId, const int tier)
{
	m_currentFanfareDisplay = &m_fanfarePerkMessage;
	m_fanfarePerkMessage.SetData( inPerkId, tier );
}

void CHUD_ScoreNotify::SetDataRankMessage(const int inRankValue, const int inPoints)
{
	m_currentFanfareDisplay = &m_fanfareRankMessage;
	m_fanfareRankMessage.SetData( inRankValue, inPoints );
}

void CHUD_ScoreNotify::SetDataSkillKillMessage(const EPPType inType, const int inPoints, const bool inSupportBonus)
{
	m_simplePoints.AddNewScoreToPoints(inPoints);
	m_currentFanfareDisplay = &m_fanfareSkillKillMessage;
	m_fanfareSkillKillMessage.SetData( inType, inPoints, inSupportBonus );
}

void CHUD_ScoreNotify::SetDataSkillAssessmentMessage(const char *inAssessmentName, const char *inDescription, const int inPoints)
{
	m_simplePoints.AddNewScoreToPoints(inPoints);
	m_currentFanfareDisplay = &m_fanfareSkillAssessmentMessage;
	m_fanfareSkillAssessmentMessage.SetData(inAssessmentName, inDescription, inPoints);
}

void CHUD_ScoreNotify::GetGameModeSpecificScoreMessage( const char *pGenericMessage, TScoreStringType &result ) const
{
	const EGameMode currentMode = g_pGame->GetGameRules()->GetGameMode();
	switch (currentMode)
	{
		case eGM_CaptureTheFlag:
		{
			result.Format("%s_ctf", pGenericMessage);
			break;
		}
		case eGM_Extraction:
		{
			result.Format("%s_ext", pGenericMessage);
			break;
		}
	}
}


#if ENABLE_HUD_EXTRA_DEBUG
void CHUD_ScoreNotify::CMDTriggerRankMessages( IConsoleCmdArgs *pArgs )
{
	SHUDEventWrapper::OnPromotionMessage("unused", 1, 2000);
	SHUDEventWrapper::OnPromotionMessage("unused", 2, 4000);
	SHUDEventWrapper::OnPromotionMessage("unused", 3, 6000);
	SHUDEventWrapper::OnPromotionMessage("unused", 4, 8000);
	SHUDEventWrapper::OnPromotionMessage("unused", 5, 10000);
	SHUDEventWrapper::OnPromotionMessage("unused", 6, 12000);
	SHUDEventWrapper::OnPromotionMessage("unused", 7, 14000);
	SHUDEventWrapper::OnPromotionMessage("unused", 8, 16000);
	SHUDEventWrapper::OnPromotionMessage("unused", 9, 18000);
	SHUDEventWrapper::OnPromotionMessage("unused", 10, 20000);
	SHUDEventWrapper::OnPromotionMessage("unused", 11, 22000);
	SHUDEventWrapper::OnPromotionMessage("unused", 12, 24000);
	SHUDEventWrapper::OnPromotionMessage("unused", 13, 26000);
	SHUDEventWrapper::OnPromotionMessage("unused", 14, 28000);
	SHUDEventWrapper::OnPromotionMessage("unused", 15, 30000);
	SHUDEventWrapper::OnPromotionMessage("unused", 16, 32000);
	SHUDEventWrapper::OnPromotionMessage("unused", 17, 34000);
	SHUDEventWrapper::OnPromotionMessage("unused", 18, 36000);
	SHUDEventWrapper::OnPromotionMessage("unused", 19, 38000);
	SHUDEventWrapper::OnPromotionMessage("unused", 20, 40000);
	SHUDEventWrapper::OnPromotionMessage("unused", 21, 42000);
}

/*static*/ void CHUD_ScoreNotify::CMDTriggerScore( IConsoleCmdArgs *pArgs )
{
	assert(pArgs);
	if( pArgs->GetArgCount()>1 )
	{
		SGameRulesScoreInfo si( EGRST_PlayerKill, 10 );

		const bool playVsPlayer = (atoi(pArgs->GetArg(1))>0);
		if(!playVsPlayer)
		{
			si.type = eHUDEvent_OnNewScore;
		}

		const EntityId localPlayerId = g_pGame->GetIGameFramework()->GetClientActorId();
		si.AttachVictim(localPlayerId);

		SHUDEvent scoreHudEvent(eHUDEvent_OnNewScore);
		scoreHudEvent.AddData(&si);
		CHUDEventDispatcher::CallEvent(scoreHudEvent);

		return;
	}

	SGameRulesScoreInfo si( EGRST_PlayerKill, 10 );
	si.AttachVictim(0);

	const int scoreInc = 10;

	SHUDEvent scoreHudEvent(eHUDEvent_OnNewScore);
	scoreHudEvent.AddData(&si);
	CHUDEventDispatcher::CallEvent(scoreHudEvent);

	SHUDEventWrapper::TeamMessage("Attacking", 1, SHUDEventWrapper::kMsgAudioNULL, true, true);
	SHUDEventWrapper::RoundMessageNotify("test round message string", SHUDEventWrapper::kMsgAudioNULL);
	SHUDEventWrapper::OnSkillKillMessage( EPP_StealthKill, 250 );
	SHUDEventWrapper::OnAssessmentCompleteMessage("BEST SERVED COLD", "unused", "Get 10 Vengeance Skill Kills", NULL, 50);
	SHUDEventWrapper::OnPromotionMessage("unused", 1, 2000);
	SHUDEventWrapper::OnPerkIconChanged(ePerk_TeamSuperRadar, true);

	si.type = EGRST_PlayerKillAssist;
	si.score += scoreInc;
	CHUDEventDispatcher::CallEvent(scoreHudEvent);
	
	SHUDEventWrapper::RoundMessageNotify("test round message string 2", SHUDEventWrapper::kMsgAudioNULL);
	SHUDEventWrapper::OnSkillKillMessage( EPP_DoubleKill, 250 );
	SHUDEventWrapper::OnAssessmentCompleteMessage("BEST SERVED COLD", "unused", "Get 10 Vengeance Skill Kills", NULL, 50);
	SHUDEventWrapper::OnPromotionMessage("unused", 2, 3000);

	si.type = EGRST_PlayerTeamKill;
	si.score += scoreInc;
	CHUDEventDispatcher::CallEvent(scoreHudEvent);
	
	SHUDEventWrapper::RoundMessageNotify("test round message string 3", SHUDEventWrapper::kMsgAudioNULL);
	SHUDEventWrapper::OnSkillKillMessage( EPP_Headshot, 250 );
	SHUDEventWrapper::OnAssessmentCompleteMessage("BEST SERVED COLD", "unused", "Get 10 Vengeance Skill Kills", NULL, 50);
	SHUDEventWrapper::OnPromotionMessage("unused", 3, 4000);
	SHUDEventWrapper::OnPerkIconChanged(ePerk_AlienGunship, true);

	si.type = EGRST_Suicide;
	si.score += scoreInc;
	CHUDEventDispatcher::CallEvent(scoreHudEvent);

	SHUDEventWrapper::RoundMessageNotify("test round message string 4", SHUDEventWrapper::kMsgAudioNULL);
	SHUDEventWrapper::OnSkillKillMessage( EPP_Retaliation, 250 );
	SHUDEventWrapper::OnAssessmentCompleteMessage("BEST SERVED COLD", "unused", "Get 10 Vengeance Skill Kills", NULL, 50);
	SHUDEventWrapper::OnPromotionMessage("unused", 5, 5000);

	si.type = EGRST_SingleHanded;
	si.score += scoreInc;
	CHUDEventDispatcher::CallEvent(scoreHudEvent);

	si.type = EGRST_FlagAssist;
	si.score += scoreInc;
	CHUDEventDispatcher::CallEvent(scoreHudEvent);

	si.type = EGRST_CaptureObjectiveHeld;
	si.score += scoreInc;
	CHUDEventDispatcher::CallEvent(scoreHudEvent);

	si.type = EGRST_CaptureObjectiveTaken;
	si.score += scoreInc;
	CHUDEventDispatcher::CallEvent(scoreHudEvent);

	si.type = EGRST_CaptureObjectiveCompleted;
	si.score += scoreInc;
	CHUDEventDispatcher::CallEvent(scoreHudEvent);

	si.type = EGRST_CaptureObjectivesDefended;
	si.score += scoreInc;
	CHUDEventDispatcher::CallEvent(scoreHudEvent);

	si.type = EGRST_AON_Win;
	si.score += scoreInc;
	CHUDEventDispatcher::CallEvent(scoreHudEvent);

	si.type = EGRST_AON_Draw;
	si.score += scoreInc;
	CHUDEventDispatcher::CallEvent(scoreHudEvent);

	si.type = EGRST_CarryObjectiveTaken;
	si.score += scoreInc;
	CHUDEventDispatcher::CallEvent(scoreHudEvent);

	si.type = EGRST_CarryObjectiveRetrieved;
	si.score += scoreInc;
	CHUDEventDispatcher::CallEvent(scoreHudEvent);

	si.type = EGRST_CarryObjectiveCarrierKilled;
	si.score += scoreInc;
	CHUDEventDispatcher::CallEvent(scoreHudEvent);

	si.type = EGRST_CarryObjectiveDefended;
	si.score += scoreInc;
	CHUDEventDispatcher::CallEvent(scoreHudEvent);

	si.type = EGRST_CarryObjectiveCompleted;
	si.score += scoreInc;
	CHUDEventDispatcher::CallEvent(scoreHudEvent); 

	si.type = EGRST_BombTheBaseCompleted;
	si.score += scoreInc;
	CHUDEventDispatcher::CallEvent(scoreHudEvent);

	si.type = EGRST_KingOfTheHillObjectiveHeld;
	si.score += scoreInc;
	CHUDEventDispatcher::CallEvent(scoreHudEvent);
}

#define SN_DBGSTE_LOG( var )              \
{                                         \
	CryWatch( #var );                       \
	CryLog( "Showing '" #var "'" );         \
}

#define SN_DBGSTE( var )                  \
{                                         \
	SN_DBGSTE_LOG( var );                   \
	var.SetVisible(true);                   \
}

#define SN_DBGSTEP( var )           \
{                                   \
	if(var)                           \
	{                                 \
		SN_DBGSTE_LOG( var );           \
		var->SetVisible(true);          \
	}                                 \
	else                              \
	{                                 \
		CryLog( #var " - is NULL!");    \
	}                                 \
}

/*static*/ void CHUD_ScoreNotify::CMDShowSpecificPopup( IConsoleCmdArgs *pArgs )
{
	if(pArgs->GetArgCount()>1)
	{
		const int which = atoi(pArgs->GetArg(1));
		
		CHUD_ScoreNotify* pInst = (CHUD_ScoreNotify*)g_pGame->GetHUD()->GetObjectManager()->FindObjectByName("ScoreNotify");
		assert(pInst);
		if(pInst)
		{
			switch(which)		
			{
			case 1:
				SN_DBGSTEP( pInst->m_pSimpleScoreDisplay );
				break;
			case 2:
				SN_DBGSTEP( pInst->m_pSimpleBannerMessage );
				break;
			case 3:
				SN_DBGSTE( pInst->m_simplePoints );
				break;
			case 4:
				SN_DBGSTE( pInst->m_fanfarePerkMessage );
				break;
			case 5:
				SN_DBGSTE( pInst->m_fanfareRankMessage );
				break;
			case 6:
				SN_DBGSTE( pInst->m_fanfareSkillKillMessage );
				break;
			case 7:
				SN_DBGSTE( pInst->m_fanfareSkillAssessmentMessage );
				break;
			case 8:
				SN_DBGSTE( pInst->m_fanfareBannerMessage );
				break;
			case 9:
				SN_DBGSTE( pInst->m_fanfareTeamMessage );
				break;
			}
		}
	}
}
#endif // ENABLE_HUD_EXTRA_DEBUG
