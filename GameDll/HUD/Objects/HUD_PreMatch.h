#ifndef ___HUD_PREMATCH_H___
#define ___HUD_PREMATCH_H___

//------------------------------------------------------------------------------------------------------

#include "HUD/Objects/HUDObject.h"

//------------------------------------------------------------------------------------------------------

#include "Audio/AudioSignalPlayer.h"

//------------------------------------------------------------------------------------------------------

class CGameRules;
class IGameRulesSpawningModule;

//------------------------------------------------------------------------------------------------------

class CHUD_PreMatch : public CHUDObject
{
	typedef CHUDObject inherited;

	typedef int8 TPreMatchState;
	enum ECountDownType
	{
		eCDTInvalid = 0,
		eCDTPreMatchWaitingForPlayers,
		eCDTPreMatchCountdown,
		eCDTNewRoundCountdown,
		eCDTGameResumeCountdown,
		eCDTRespawn,
		eCDTLateJoin,
		eCDTCantRespawnYet,
	};

	typedef int8 TDirtyFlags;
	enum ECountDownDirtyFlags
	{
		eCDDF_None     = 0,
		eCDDF_TopMessage  = BIT(0),
		eCDDF_TimeText     = BIT(1),
		eCDDF_TimeAnim = BIT(2),
		eCDDF_Visible  = BIT(3),
		eCDDF_ALL      = 0xFF
	};


	typedef CryFixedStringT<40> TTopMessage;
	typedef CryFixedStringT<16> TTimeText;   // 00:00:00
	typedef CryFixedStringT<4> TShortString;

public :

	CHUD_PreMatch();
	~CHUD_PreMatch();

	//IHUDObject
	virtual void Init( void );
	virtual void PreDelete( void );
	virtual void Update( float frameTime );
	virtual void Draw( void );
	virtual void OnHUDEvent(const SHUDEvent& hudEvent );
	virtual void StateActivated( const bool active );
	//~IHUDObject

	void Reinit( void );

private :
	void  DoGameAndRoundsStartTimer(const float ftime, CGameRules *pGameRules);
	float ShouldDoReviveTimer(CActor* pLocalActor, CGameRules *pGameRules, IGameRulesSpawningModule* pSpawningModule) const;
	float GetTimeUntilSpawn(CActor* pLocalActor, const IGameRulesSpawningModule* pSpawningModule) const;
	void  DoRespawnTimer(const IGameRulesSpawningModule* pSpawningModule, float fTimeUntilRespawn);
	void  DisplayCantSpawnMessage();

	void SetFlash(const char* const titleText, const float timeElapsedSinceStart, const float totalSeconds, const float invTotalSeconds);
	void SetTimerFlash(const float timeElapsedSinceStart, const float totalSeconds, const float invTotalSeconds);

	void SetTopText(const char* msg);
	void SetTimeText(const char* msg);
	void SetTimeAnimFrame(const int frameId );
	void SetState(const TPreMatchState newState);

	void InitialiseTimers(const char* const msg, const float timerDuration);

private :

	CAudioSignalPlayer m_countdownSignal;
	CAudioSignalPlayer m_countdownLoopSignal;

	TTopMessage        m_topMessage;
	TTimeText          m_timeText;

	TAudioSignalID     m_prematchCountdownStartAudio;
	TAudioSignalID     m_lateJoinAudio;

	IFlashVariableObject* m_voGameCountDownRoot;
	IFlashVariableObject* m_voTopText;
	IFlashVariableObject* m_voTimeText;

	float m_invCountdownTimerStart;  // the inverse countdown * 100.0f
	float m_countdownDuration;       // the number of seconds from init until the countdown reaches 0
	float m_timeLeftTilZero;          // the number of seconds from now until the countdown reaches 0
	float m_forceRespawnTimer;
	int   m_timeAnimFrame;
	int		m_countdownTimePlayed;
	bool  m_inActiveHudState;
	bool  m_prematchIsVisible;
	bool	m_bShowingSuicidePenalty;
	TPreMatchState m_state;
	TDirtyFlags    m_dirty;
};

//------------------------------------------------------------------------------------------------------

#endif //___HUD_PREMATCH_H___
