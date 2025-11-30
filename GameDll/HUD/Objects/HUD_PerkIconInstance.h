#ifndef ___HUD_PERKICONINSATNCE_H___
#define ___HUD_PERKICONINSATNCE_H___

#include "PerkManager.h"
#include <IFlashPlayer.h>
#include "HUD/ControllerButtons.h"

#include "FrontEnd/FlashFrontEndTypes.h"

///////////////////////////////////////////////////////////////////////////

#if ENABLE_HUD_EXTRA_DEBUG
#include "Utility/CryWatch.h"
#define HUDPERKSDEBUGWATCH(...) { HUD_CRYDEBUGWATCH(hud_perk_debug, "HUDPERKS", __VA_ARGS__ ); }
#else // ENABLE_HUD_EXTRA_DEBUG
#define HUDPERKSDEBUGWATCH(...) {}
#endif // ENABLE_HUD_EXTRA_DEBUG

///////////////////////////////////////////////////////////////////////////

struct IHUDAsset;

///////////////////////////////////////////////////////////////////////////

class CHUD_PerkIcon
{
private :
	enum EIconState{
		ePerkState_NotUsed=0,
		ePerkState_PlayingEverything,								// 
		ePerkState_PlayingIntroToOutroStart,
		ePerkState_StoppedAtOutroStart,
		ePerkState_PlayingOutro,
		ePerkState_FinishedPlaying,

		//ePIS_AnimatingIn = 0,
		//ePIS_AnimatingOut,
		//ePIS_Drained,
		//ePIS_NewlyReady,
		//ePIS_NotUsed,
	};

	typedef int8 TPerkState;
	typedef uint8 TPerkIconFlags;

public :
	CHUD_PerkIcon();

	enum EPerkIconFlags
	{
		ePerkIconFlag_none									=	0,
		ePerkIconFlag_hasPerkType						= (1<<0),
		ePerkIconFlag_playAndWaitOnRemove		= (1<<1),
		ePerkIconFlag_playOnGettingPerk			= (1<<2),
		ePerkIconFlag_stopAtOutroStart			= (1<<3),		// only needed for !HUD_PERKS_PLAY_IN_FLASH
		ePerkIconFlag_hasButton							= (1<<4),
		ePerkIconFlag_hasTimer							= (1<<5),
	};

	void Init( IHUDAsset* pAsset, const char *flashRoot, const char* perkTypePrefix, const int perkIdx, TPerkIconFlags inFlags );
	void PreDelete( void );
	void Update( const float dt, int framesToIncrease );
	void SetPerk( const EPerks perkId );
	void SetTimer(float timeRemaining);

	ILINE const EPerks GetAssociatedPerk( void ) const { return m_associatedPerk; }

	/*inline */void GotoAndStop( const int frameid );
	void GotoAndStop(const char *frameName);
	void GotoAndPlay( const int frameid );
	void GotoAndPlay( const char *frameName );
	bool GetVisible() { return m_visible; }
	void SetVisible(bool visible);

	void HandlePlayerSpawning();
	void Finished();

private :

	void OnUpdateDrainedState( const float fractionDrained );
	void OnSetPerkIcon( const char* perkDisplayName, const char *perkIDName, const int tier );
	void OnEnterState( const EIconState eState );

private :
	
	IFlashVariableObject* m_voRoot;
	IFlashVariableObject* m_voPerkTypeText;
	IFlashVariableObject* m_voButton;
	IFlashVariableObject* m_voPCButton;
	IFlashVariableObject* m_voPerkNameText;
	IFlashVariableObject* m_voEffectPerk;
	IFlashVariableObject* m_voPerkLoader;
	IFlashVariableObject* m_voPerkLoaderEffect;
	IFlashVariableObject* m_voTimer;


	CControllerButtons			m_controllerButtons;

	EPerks     m_associatedPerk;
	TPerkState m_state;
	TPerkIconFlags m_flags;
	IHUDAsset* m_pAsset;
	int        m_id;
	float			 m_currentAlpha;
	float			 m_animatingOutTimer;
	float			 m_timeRemainingTimer;

	int				m_currentFrame;

	int				m_totalFrames;

#if !HUD_PERKS_PLAY_IN_FLASH
	int				m_outroFrame;
#endif

	EControlScheme m_curControlScheme;
	bool			m_visible;
};	

#endif //___HUD_PERKICONINSATNCE_H___
