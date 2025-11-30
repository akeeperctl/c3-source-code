#ifndef ___HUD_SCORENOTIFY___
#define ___HUD_SCORENOTIFY___

//////////////////////////////////////////////////////////////////

#include "HUD/Objects/HUDObject.h"

#include "HUD/HUDDefines.h"
#include "HUD/HUDEventWrapper.h"
#include "HUD/Objects/HUD_NotifySharedTypes.h"

#include "HUD/Objects/HUD_NotifySimplePoints.h"

#include "HUD_Notify_FanfarePerkMessage.h"
#include "HUD_Notify_FanfareRankMessage.h"
#include "HUD_Notify_FanfareSkillKillMessage.h"
#include "HUD_Notify_FanfareSkillAssessmentMessage.h"
#include "HUD_Notify_FanfareBannerMessage.h"
#include "HUD_Notify_FanfareTeamMessage.h"

#include <CryFixedArray.h>

// Message types

////////////////////////////////////////////////////////////////////

//typedef uint32 TAudioSignalID;
#include "Audio/GameAudio.h"

////////////////////////////////////////////////////////////////////

#define HUD_MAX_SCORE_QUEUE_SIZE 16

#define HUD_SCORE_NUMBER_OF_ANIM_FRAMES 100

////////////////////////////////////////////////////////////////////

struct SGameRulesScoreInfo;
class CHUD_Notify_SimpleScoreMessage;
class CHUD_Notify_PvPScoreMessage;
class CHUD_Notify_SimpleBannerMessage;

////////////////////////////////////////////////////////////////////

class CHUD_ScoreNotify : public CHUDObject
{
private : // types

	typedef CHUDObject inherited;

	struct SSimpleBannerMessageData
	{

		SSimpleBannerMessageData()
			: line1("")
			, line2("")
			, timeToHoldPauseState(0.f)
			, multiline(false)
		{
			// ...
		}

		TScoreStringType line1;
		TScoreStringType line2;
		float timeToHoldPauseState;
		bool multiline;
	};

	struct SBonusPerkMessageData
	{
		SBonusPerkMessageData() 
		{
			Clear();
		}

		void Clear()
		{
			m_perkId=ePerk_Null;
			m_tier = 0;
		}

		EPerks m_perkId;
		int m_tier;
	};

	//CPlayerProgression::GetRankName()
	//SHUDEventWrapper::OnPromotionMessage()
	struct SRankMessageData
	{
		SRankMessageData()
		{
			Clear();
		}

		void Clear()
		{
			m_rankValue=0;
			m_points=0;
		}

		int m_rankValue;
		int m_points;
	};

	// SHUDEventWrapper::OnSkillKillMessage()
	struct SSkillKillMessageData
	{
		SSkillKillMessageData()
		{
			Clear();
		}
	
		void Clear()
		{
			m_type=EPP_Invalid;
			m_points=0;
			m_supportBonus=false;
		}

		EPPType m_type;
		int m_points;
		bool m_supportBonus;
	};

	struct SSkillAssessmentMessageData
	{
		SSkillAssessmentMessageData()
		{
			Clear();
		}
	
		void Clear()
		{
			m_points=0;
		}
	
		TScoreStringType m_assessmentName;
		TScoreStringType m_assessmentDescription;
		int m_points;
	};

	struct STeamMessageData
	{
		STeamMessageData()
		{
			Clear();
		}

		void Clear()
		{
			m_type=EPP_Invalid;
			m_team=0;
			m_bShowTeamName = false;
			m_bShowTeamIcon = false;
			m_pCustomHeader = NULL;
			m_timeToHoldInPausedState = 0.f;
		}

		const char * m_pCustomHeader;
		TScoreStringType m_message;
		EPPType m_type;
		int			m_team;
		bool		m_bShowTeamName;
		bool		m_bShowTeamIcon;
		float		m_timeToHoldInPausedState;
	};

	struct MessageData{

		MessageData()
		{
			Clear();
		}

		void Clear(void)
		{
			//memset(this,0,sizeof(MessageData));
			m_type = eSMT_Invalid;
			m_audio = SHUDEventWrapper::kMsgAudioNULL;
			m_permanentlyOn = false;

			m_perkData.Clear();
			m_rankData.Clear();
			m_skillKillData.Clear();
		}

		void SetType(EScorePopupMessageType type)
		{
			switch(type)
			{
			case eSMT_FanfareBanner:
				break;
			case eSMT_SimpleScore:
			case eSMT_PlayerVsPlayerScore:
				m_scoreData.scoreType = type;
				break;
			}
			m_type = type;
		}

		//union{
			SSimpleBannerMessageData m_bannerData;
			SScoreMessage m_scoreData;
			SBonusPerkMessageData m_perkData;
			SRankMessageData m_rankData;
			SSkillKillMessageData m_skillKillData;
			SSkillAssessmentMessageData m_skillAssessmentData;
			STeamMessageData m_teamMessageData;
		//};

		SHUDEventWrapper::SMsgAudio  m_audio;
		EScorePopupMessageType  m_type;
		bool          m_permanentlyOn;
		bool          m_playedScore;
	};
	typedef CryFixedArray<MessageData*, HUD_MAX_SCORE_QUEUE_SIZE> TScoreMessageBuffer;

	// maybe change to a queue based on a vector, though this could be expensive working with pushing/popping the front element
	typedef std::list<MessageData> TScoreMessageList;

public : // public interface

	CHUD_ScoreNotify();
	~CHUD_ScoreNotify();

	//CHUDObject
	virtual void Init( void );
	virtual void Update( float frameTime ) {};		// unused - now want this to AlwaysUpdate()
	virtual void OnHUDEvent(const SHUDEvent& event);
	virtual void PreDelete( void );
	virtual void SetVisible( const bool show );
	virtual void StateActivated( const bool active );
	//~CHUDObject


#if ENABLE_HUD_EXTRA_DEBUG
	// Console cmds
	static void CMDTriggerRankMessages( IConsoleCmdArgs *pArgs );
	static void CMDTriggerScore( IConsoleCmdArgs *pArgs );
	static void CMDShowSpecificPopup( IConsoleCmdArgs *pArgs );
#endif // ENABLE_HUD_EXTRA_DEBUG

protected : // private funcs

	void AlwaysUpdate(float frameTime);

	void SetMessagesVisible(const bool show);
	void SetFanfareVisible(const bool show);
	void NewScoreElement( const SGameRulesScoreInfo& scoreInfo );
	void NewSimpleBannerMessage(const TScoreStringType &msg, const SHUDEventWrapper::SMsgAudio* pAudio, const float timeToHoldPauseState);
	void NewFanfareBannerMessage(const TScoreStringType &msg, const SHUDEventWrapper::SMsgAudio* pAudio, const bool permanentlyOn);
	void NewTeamMessage(const TScoreStringType &inMessage, const int inTeam, const SHUDEventWrapper::SMsgAudio* pAudio, const bool bShowTeamName, const bool bShowTeamIcon, const char * pCustomHeader, const float timeToHoldPauseState);

	void NewBonusPerkMessage(const EPerks inPerkId, const TAudioSignalID inSignal);
	void NewRankMessage(const int inRankValue, const int inPoints, const TAudioSignalID inSignal);
	void NewSkillKillMessage(EPPType inType, const int inPoints, const bool inSupportBonus, const TAudioSignalID inSignal);
	void NewSkillAssessmentMessage(const char *inAssessmentName, const char *inDescription, const char* descriptionParam, const int inPoints, const TAudioSignalID inSignal);
	void NewChallengeCompleteMessage(const char *inGroupName, const char *inChallengeName, const int inPoints, const TAudioSignalID inSignal);

	void ShowNextMessage();
	void ShowNextFanfareMessage();
	void SetDataScoreMessage( EScorePopupMessageType type, SScoreMessage* scoreMessageData );
	void SetDataSimpleBannerMessage(const char *message, const float timeToHoldPauseState);
	void SetDataBannerMessage( const char* message );//SSimpleBannerMessageData* bannerMessageData );
	void SetDataTeamMessage( const char *inMessage, const int inTeam, const bool bShowTeamName, const bool bShowTeamIcon, const char * pCustomHeader, const float timeToHoldPauseState);
	void SetDataBonusPerkMessage(const EPerks inPerkId, const int tier);
	void SetDataRankMessage(const int inRankValue, const int inPoints);
	void SetDataSkillKillMessage(const EPPType inType, const int inPoints, const bool inSupportBonus);
	void SetDataSkillAssessmentMessage(const char *inAssessmentName, const char *inDescription, const int inPoints);

	//void SetState( EHUDNotifyMessageState newState );

	void GetMemoryUsage(ICrySizer *pSizer) const
	{		
		pSizer->AddObject(this, sizeof(*this));
	}

	void GetGameModeSpecificScoreMessage( const char *pGenericMessage, TScoreStringType &result ) const;

protected : // member vars

	TScoreMessageList					m_messageList;
	TScoreMessageList					m_fanfareMessageList;

	CHUD_Notify_SimpleScoreMessage*  m_pSimpleScoreDisplay;  // Just points, and message.
	CHUD_Notify_SimpleBannerMessage* m_pSimpleBannerMessage; // just a message

	CHUD_Notify_SimplePoints			m_simplePoints;

	//CHUD_Notify_PvPScoreMessage*     m_pPvPScoreDisplay;     // PVP
	
	CHUD_Notify_FanfarePerkMessage m_fanfarePerkMessage;
	CHUD_Notify_FanfareRankMessage m_fanfareRankMessage;
	CHUD_Notify_FanfareSkillKillMessage m_fanfareSkillKillMessage;
	CHUD_Notify_FanfareSkillAssessmentMessage m_fanfareSkillAssessmentMessage;
	CHUD_Notify_FanfareBannerMessage m_fanfareBannerMessage;
	CHUD_Notify_FanfareTeamMessage m_fanfareTeamMessage;

	CHUDNotificationMessage*         m_currentDisplay;
	CHUDNotificationMessage*         m_currentFanfareDisplay;
	
	//std::auto_ptr<CDogTagFlashObject> m_otherPlayer_Dogtag;   // for anims and textures

	// Non-player scores

	// Time line animations
	IFlashVariableObject* m_voMainScoreAnim;
	IFlashVariableObject* m_voScoreNumberAnim; 

	float                 m_frameIncrement;

	TAudioSignalID				m_signalNotifyKill;
	TAudioSignalID				m_signalNotifyAssist;
	TAudioSignalID				m_signalNotifySkillKill;
	TAudioSignalID				m_signalNotifySkillAssessment;
	TAudioSignalID				m_signalNotifyOnNewMedal;
	TAudioSignalID				m_signalNotifyPromotion;
	TAudioSignalID				m_signalNotifyScore;
	TAudioSignalID				m_signalNotifyPerk;
	TAudioSignalID				m_signalNotifyRoundMessage;
	TAudioSignalID				m_signalNotifyCombiCapObjCapturing;

	unsigned int          m_frameStepTracker;
	unsigned int          m_rootCurFrame;
	unsigned int          m_simpleCurFrame;
	unsigned int          m_pvpCurFrame;
	unsigned int          m_bannerCurFrame; //??? TODO

	float									m_frameAdvanceRemainder;
	bool                  m_isActive;
	bool									m_playSounds;
};

#endif // ___HUD_SCORENOTIFY___
