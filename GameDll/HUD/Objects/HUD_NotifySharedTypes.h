#ifndef ___HUD_NOTIFY_SHARED_TYPES___
#define ___HUD_NOTIFY_SHARED_TYPES___

//////////////////////////////////////////////////////////////////

#include "HUD/IHUDAsset.h" // todo remove

//////////////////////////////////////////////////////////////////

enum EScorePopupMessageType{
	eSMT_Invalid = 0,
	eSMT_SimpleScore,
	eSMT_PlayerVsPlayerScore,
	eSMT_SimpleBanner,
	eSMT_FanfareBanner,
	eSMT_BonusPerk,
	eSMT_Rank,
	eSMT_SkillKill,
	eSMT_SkillAssessment,
	eSMT_Team,
};

typedef CryFixedStringT<64> TScoreStringType;

//////////////////////////////////////////////////////////////////

// Interface for individual messages in the message queue
class CHUDNotificationMessage
{
public:

	CHUDNotificationMessage():m_pAsset(NULL), m_isActive(false)	{}
	virtual ~CHUDNotificationMessage() {};

	// called when flash is ready - should set up variables.
	virtual void Init(IHUDAsset* pAsset, const char* root)
	{
		m_pAsset = pAsset;
	}
	// called before the flash player is deleted - should free/release all flash related memeory.
	virtual void PreDelete() = 0;
	// The message controller should start it playback at this point.
	virtual void StartShow() = 0;
	// Called when the controller should be ticked
	//     Should return 
	//          - `true` when still on screen
	//          - `false` when rendering complete.
	virtual bool UpdateFlash(const int numFrames, const float dt) = 0;

	virtual void Update() = 0;

	virtual void SetIsActive(const bool isActive)
	{
		m_isActive=isActive;
	}

	// Should be called to show the asset when going back into the active state.
	virtual void SetVisible(const bool show)
	{
		bool useShow = show && m_isActive;
		m_pAsset->SetVisible(useShow);
	}

	void SetMovieClipPosX(IFlashVariableObject *inVo, float inX) const;
	float Lerp(const float inFrom, const float inTo, float inFrac) const;
	float Interpolate(const float inFrom, const float inTo, float inFrac) const;

	IHUDAsset* m_pAsset;
	bool m_isActive;

};

//////////////////////////////////////////////////////////////////

class CHUDNotificationMessageWithBrackets : public CHUDNotificationMessage
{
public:

	enum EState
	{
		eState_Inactive = 0,
		eState_PlayingBracketsOpeningOnceOnly,
		eState_PlayingBracketsOpening1, 
		eState_PlayingBracketsPausedBetweenOpenings,
		eState_PlayingBracketsOpening2, 
		eState_PlayingBracketsPaused,
		eState_PlayingBracketsClosing,
		eState_PlayingBracketsFinished,
		eState_Done,
	};

	CHUDNotificationMessageWithBrackets();
	virtual ~CHUDNotificationMessageWithBrackets() {}; 


	void InitBracketFrameTimings(IFlashVariableObject *inVoRootClip);
	bool UpdateRootFrame(const int inNumFrames, const float inDt);
	void UpdateFlashBrackets(		const float inStageCentreX, 
															const float inDt );

	EState RetState() const {return m_curState;}

protected:
		virtual bool SetState(EState newState);

		IFlashVariableObject* m_voBracketL;
		IFlashVariableObject* m_voBracketR;

		int m_rootCurFrame;
		int	m_totalFrames;
		int	m_bracketsOpening1StartFrame;
		int	m_bracketsOpening1EndFrame;
		int m_bracketsOpening1NumFrames;
		int	m_bracketsOpening2StartFrame;
		int	m_bracketsOpening2EndFrame;
		int m_bracketsOpening2NumFrames;
		int m_bracketsClosingStartFrame;
		int	m_bracketsClosingEndFrame;
		int m_bracketsClosingNumFrames;
		float m_bracketsAnimatingTime; 
		float m_bracketLOpened1PosX;
		float m_bracketROpened1PosX;
		float m_bracketLOpened2PosX;
		float m_bracketROpened2PosX;
		float m_timeToHoldInPausedState;
		float m_pauseTimer;
		static const float k_subTitleStartingScale;		// to fix up textwidth not working when the parent clip is transformed

		EState m_curState;
};

struct SScoreMessage{
	SScoreMessage()
		: message("")
		, victimId(0)
		, score(0)
		, scoreType(-1)
	{
		// ...
	}

	void Clear( void )
	{
		//message = "";
		victimId = 0;
		score = 0;
		scoreType = -1;
	}

	TScoreStringType message;
	EntityId         victimId;
	int              score;
	int8             scoreType;
};


///////////////////////////////////////////////////////////////////////////

#if ENABLE_HUD_EXTRA_DEBUG
#include "HUD/HUDCVars.h"
#include "HUD/HUDDefines.h"
#include "Utility/CryDebugLog.h"
#include "Utility/CryWatch.h"
#define NOTIFYDEBUGWATCH(...) { HUD_CRYDEBUGWATCH(hud_scores_debug, "HUDNOTIFY", __VA_ARGS__ ); }
#else // ENABLE_HUD_EXTRA_DEBUG
#define NOTIFYDEBUGWATCH(...) {}
#endif // ENABLE_HUD_EXTRA_DEBUG

#endif //___HUD_NOTIFY_SHARED_TYPES___
