/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2012.
-------------------------------------------------------------------------

Description: Mannequin actions for C3 alien boss

-------------------------------------------------------------------------
History:
- 04:07:2012: Created by Benito G.R.

*************************************************************************/

#ifndef __ALIEN_BOSS_MANNEQUINACTIONS__
#define __ALIEN_BOSS_MANNEQUINACTIONS__

#include <ICryMannequin.h>
#include "AlienBoss_Defs.h"
#include "FragmentVariationHelper.h"
#include "PlayerControl/PlayerEnslavement.h"


enum EAlienBossActionPriority
{
	ABP_Movement,
	ABP_StandardAction,
	ABP_HitReaction,
	ABP_UrgentAction
};

struct AlienBossLookAtTargetHelper
{
	AlienBossLookAtTargetHelper( const QuatT& targetLocation )
		: m_targetLocation(targetLocation)
	{
		m_paramLookTargetCrc = gEnv->pSystem->GetCrc32Gen()->GetCRC32Lowercase( "LookTarget" );
	}

	void UpdateLookAtTargetParam( IAction& action, const Vec3 customOffset = ZERO )
	{
		action.SetParam( m_paramLookTargetCrc, GetLookAtTarget( customOffset ) );
	}

private:

	Vec3 GetLookAtTarget( const Vec3& customOffset )
	{
		return m_targetLocation.t + (m_targetLocation.q * customOffset) + Vec3Constants<float>::fVec3_OneZ;
	}

	const QuatT&  m_targetLocation;
	uint32	      m_paramLookTargetCrc;
};

//////////////////////////////////////////////////////////////////////////

class CAlienBossMovementAction : public TAction<SAnimationContext>
{
	friend bool mannequin::UpdateFragmentVariation<CAlienBossMovementAction>(class CAlienBossMovementAction* pAction, class CFragmentVariationHelper* pFragmentVariationHelper, const FragmentID fragmentID, const TagState& requestedFragTags, const bool forceUpdate, const bool trumpSelf);

	typedef TAction<SAnimationContext> TBase;

	enum EMoveState
	{
		Combat,
		Total
	};

public:

	struct SFollowTarget
	{
		SFollowTarget( const QuatT& targetLocation, const float& targetDeviation )
			: m_targetLocation( targetLocation )
			, m_targetDeviation( targetDeviation )
		{
		}
		
		const QuatT& m_targetLocation;
		const float&  m_targetDeviation;
	};

	DEFINE_ACTION("AlienBossMovement");

	CAlienBossMovementAction( const SAlienBossMovementConfig& configSettings, const CAlienBossMovementAction::SFollowTarget& targetInfo );

	// -- IAction  
	virtual void Enter();
	virtual void Exit();

	virtual void OnInitialise();
	virtual EStatus Update(float frameTime);

	virtual void OnSequenceFinished(int layer, uint32 scopeID);
	// -- ~IAction 

	void ResumeIdleBreaks() { m_idleBreaksEnabled = true; };
	void PauseIdleBreaks() { m_idleBreaksEnabled = false; };
private:
	
	void UpdateOrientation( const float frameTime );
	void UpdateFragmentVariation( const bool forceUpdate );

	EMoveState m_moveState;
	FragmentID m_movementFragmentIDs[Total];

	float						m_currentTurnSpeed;
	
	CTimeValue m_deviatedOrientationTime; // time at which the angle deviation was bigger than a certain threshold angle
	CTimeValue m_ringRepositionTime;			// time at which the current ring position (inner/outer) did not match anymore the current one

	const SAlienBossMovementConfig& m_configSettings;
	SFollowTarget		m_targetInfo;

	AlienBossLookAtTargetHelper m_lookAtHelper;

	CFragmentVariationHelper m_fragmentVariationHelper;

	const struct SMannequinAlienBossParams* m_pMannequinParams;

	float m_idleVariationTimeOut;

	uint32 m_cyclesToIdleBreak;

	uint32 m_paramTurnSpeedCrc;
	uint32 m_paramTiltFwdCrc;
	uint32 m_paramTiltBwdCrc;

	bool   m_idleBreaksEnabled;

#if ALIEN_BOSS_DEBUG_ENABLED
	void DebugDraw();
#endif
};

//////////////////////////////////////////////////////////////////////////

class CAlienBossDrillHeadAction : public TAction<SAnimationContext>
{
	typedef TAction<SAnimationContext> TBase;

public:

	DEFINE_ACTION("AlienBossDrillHeadAction");

	CAlienBossDrillHeadAction( const EAlienBossDrillHead headID, const EAlienBossDrillHeadMannequinState initialState );

	// IAction
	virtual void OnInitialise();
	virtual EStatus Update( float frameTime );
	virtual EStatus UpdatePending( float frameTime );

	virtual void Exit();
	// ~IAction

	void Goto( const EAlienBossDrillHeadMannequinState state, const bool refreshFragment );
	EAlienBossDrillHeadMannequinState GetState( ) const { return m_state; }

	void RequestCoolDownWeight( const float weight );

	void SetFiremode( const uint32 fireMode  );

private:

	void TryToSpin();
	void TopDrillHeadCoolingDown( const bool enable );
	void UpdateWeakSpotWeight( const float frameTime );

	EAlienBossDrillHead m_drillHeadID;
	TagID  m_drillHeadTagID;
	TagID  m_firemodeTagID;
	EAlienBossDrillHeadMannequinState m_state;

	float m_spinProbability;
	float m_spinTimeout;

	float m_weakSpotWeight;
	float m_weakSpotTargetWeight;

	uint32 m_currentFireMode;

	uint32 m_paramDrillHeadWeakspotWeight;

	const struct SMannequinAlienBossParams* m_pMannequinParams;
};

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

class CAlienBossDrillHeadDamaged : public TAction<SAnimationContext>
{
	typedef TAction<SAnimationContext> TBase;

public:

	DEFINE_ACTION("AlienBossDrillHeadDamaged");

	CAlienBossDrillHeadDamaged( const EAlienBossDrillHead headID );

	// IAction
	virtual void OnInitialise();

	// ~IAction

private:

	EAlienBossDrillHead m_drillHeadID;
};

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

class CAlienBossHitReaction : public TAction<SAnimationContext>
{
	typedef TAction<SAnimationContext> TBase;
	typedef Functor0 FinishCallback; 

public:

	DEFINE_ACTION("AlienBossHitReaction");

	CAlienBossHitReaction( const FinishCallback& finishCallback );

	// IAction
	virtual void OnInitialise();
	virtual void Exit();
	// ~IAction

private:

	FinishCallback m_finishCallback;
};

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

class CAlienBossPingAction : public TAction<SAnimationContext>
{
	typedef TAction<SAnimationContext> TBase;

public:

	typedef Functor1<const Vec3&>	PingCallback;

	DEFINE_ACTION("AlienBossPing");

	CAlienBossPingAction(const PingCallback& pingCallback);

	// IAction
	virtual void OnInitialise();
	virtual void Exit();

	virtual void OnAnimationEvent(ICharacterInstance *pCharacter, const AnimEventInstance &event);
	virtual void OnSequenceFinished( int layer, uint32 scopeID );
	// ~IAction

	const bool ActionDone() const { return m_actionDone; }
private:

	//Do not implement
	CAlienBossPingAction(); 
	CAlienBossPingAction( CAlienBossPingAction& );

	PingCallback m_pingCallback;

	bool m_actionDone;
};

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

class CAlienBossScriptedAction : public TAction<SAnimationContext>
{
	typedef TAction<SAnimationContext> TBase;

public:

	typedef Functor0	ActionEndCallback;

	enum EScriptedAction
	{
		eSA_WaitingForPlayer = 0,
		eSA_CombatStarts,
		eSA_ReturnToCombat,
		eSA_Taunt,
	};

	DEFINE_ACTION("AlienBossScripting");

	CAlienBossScriptedAction( const EScriptedAction scriptedAction, const QuatT& targetLocation )
		: TBase( (scriptedAction == eSA_WaitingForPlayer) ? ABP_Movement : ABP_UrgentAction, FRAGMENT_ID_INVALID, TAG_STATE_EMPTY)
		, m_scriptedAction(scriptedAction)
		, m_actionEndCallback(0)
		, m_lookAtHelper(targetLocation)
	{

	}

	CAlienBossScriptedAction( const EScriptedAction scriptedAction, const QuatT& targetLocation, const ActionEndCallback& actionEndCallback )
		: TBase( (scriptedAction == eSA_WaitingForPlayer) ? ABP_Movement : ABP_UrgentAction, FRAGMENT_ID_INVALID, TAG_STATE_EMPTY)
		, m_scriptedAction(scriptedAction)
		, m_actionEndCallback(actionEndCallback)
		, m_lookAtHelper(targetLocation)
	{

	}

	// IAction
	virtual void OnInitialise();
	virtual void Enter();
	virtual void Exit();

	virtual EStatus Update( float frameTime );
	
	virtual void OnSequenceFinished( int layer, uint32 scopeID );
	// ~IAction

private:
	
	bool NeedsLookAtTargetUpdate( ) const { return (m_scriptedAction == eSA_CombatStarts) || (m_scriptedAction == eSA_ReturnToCombat); }

	EScriptedAction   m_scriptedAction;
	ActionEndCallback m_actionEndCallback;

	AlienBossLookAtTargetHelper m_lookAtHelper;
};

//////////////////////////////////////////////////////////////////////////

class CAlienBossHeadDetailAction : public TAction<SAnimationContext>
{
	friend bool mannequin::UpdateFragmentVariation<CAlienBossHeadDetailAction>(class CAlienBossHeadDetailAction* pAction, class CFragmentVariationHelper* pFragmentVariationHelper, const FragmentID fragmentID, const TagState& requestedFragTags, const bool forceUpdate, const bool trumpSelf);


	typedef TAction<SAnimationContext> TBase;

public:

	enum EType
	{
		Breathing = 0,
		Mouth		
	};

	DEFINE_ACTION("AlienBossHeadDetail");

	CAlienBossHeadDetailAction( const EType detailType, const float minDelayBetweenAnims, const float maxDelayBetweenAnims )
		: TBase(ABP_StandardAction, FRAGMENT_ID_INVALID, TAG_STATE_EMPTY, IAction::NoAutoBlendOut|IAction::Interruptable)
		, m_type(detailType)
		, m_minDelay(minDelayBetweenAnims)
		, m_maxDelay(maxDelayBetweenAnims)
		, m_nextDetailTimeOut(minDelayBetweenAnims)
		, m_detailActive(true)
		, m_paused(false)
	{

	}

	// -- IAction  
	virtual void OnInitialise();
	virtual EStatus Update(float frameTime);

	virtual void OnSequenceFinished(int layer, uint32 scopeID);
	// -- ~IAction 

	void PauseHeadDetail() { m_paused = true; };
	void ResumeHeadDetail() { m_paused = false; };

private:

	void UpdateFragmentVariation();

	CFragmentVariationHelper m_fragmentVariationHelper;

	EType m_type;

	float m_minDelay;
	float m_maxDelay;
	
	float m_nextDetailTimeOut;
	bool  m_detailActive;
	bool  m_paused;
};

//////////////////////////////////////////////////////////////////////////

class CAlienBossPlayerFightAction : public TAction<SAnimationContext>
{
	typedef TAction<SAnimationContext> TBase;

public:

	typedef Functor0 PlayerSucceededCallback;

	DEFINE_ACTION("AlienBossPlayerFight");

	CAlienBossPlayerFightAction( const PlayerSucceededCallback& playerSucceededCallback, const QuatT& targetLocation )
		: TBase(ABP_UrgentAction, FRAGMENT_ID_INVALID, TAG_STATE_EMPTY, IAction::NoAutoBlendOut)
		, m_pMannequinParams(NULL)
		, m_playerSucceededCallback(playerSucceededCallback)
		, m_lookAtHelper(targetLocation)
		, m_fightProgression()
		, m_fragmentDurationTimeOut(0.0f)
		, m_slaveExitTimeOut(0.0f)
		, m_playerFailed(false)
		, m_playerSucceeded(false)		
		, m_waitingToReturn(false)
	{

	}

	// -- IAction  
	virtual void OnInitialise();

	virtual void Enter();
	virtual void Exit();
	virtual EStatus Update( float frameTime );

	virtual void OnFragmentStarted();
	// -- ~IAction 

	void OnFightStarted();
	void OnPlayerSucceeded();
	void OnPlayerFailed();

	void SetFightProgress( const float targetProgress ) { m_fightProgression.SetFightProgress(targetProgress); }

	bool PlayerFailed() const { return m_playerFailed; }
	bool WaitingToReturn() const { return m_waitingToReturn; }

	bool FreeEnslavedTarget() const { return (m_playerSucceeded && (m_slaveExitTimeOut <= 0.0f)); }

private:
	const SMannequinAlienBossParams* m_pMannequinParams;

	PlayerSucceededCallback m_playerSucceededCallback;

	AlienBossLookAtTargetHelper m_lookAtHelper;

	// Helper class for controlling the animation parameters on the 
	// slaved player character during the fight.
	CPlayerFightProgressionForButtonMashing m_fightProgression;

	float m_fragmentDurationTimeOut;
	float m_slaveExitTimeOut;

	bool m_playerFailed;
	bool m_playerSucceeded;
	
	bool m_waitingToReturn;
};

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

class CAlienBossStompAction : public TAction<SAnimationContext>
{
	typedef TAction<SAnimationContext> TBase;

public:

	typedef Functor1<const Vec3&>	StompCallback;

	DEFINE_ACTION("AlienBossStomp");

	CAlienBossStompAction( const QuatT& targetLocation, const StompCallback& stompCallback, const bool outerRing );

	// IAction
	virtual void OnInitialise();
	virtual void Enter();
	virtual void Exit();

	virtual EStatus Update(float frameTime);

	virtual void OnAnimationEvent(ICharacterInstance *pCharacter, const AnimEventInstance &event);
	virtual void OnSequenceFinished(int layer, uint32 scopeID);
	// ~IAction

	bool  ActionDone() const { return m_actionDone; }
	bool  FollowTarget() const { return m_followTarget; }
	float GetFollowTargetDeviation() const { return m_targetDeviationCompensation; }

private:

	//Do not implement
	CAlienBossStompAction(); 
	CAlienBossStompAction( CAlienBossPingAction& );

	StompCallback m_stompCallback;

	AlienBossLookAtTargetHelper m_lookAtHelper;

	float m_targetDeviationCompensation;

	bool m_outerRingStomp;
	bool m_followTarget;
	bool m_actionDone;
};

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

class CAlienBossSweepAction : public TAction<SAnimationContext>
{
	typedef TAction<SAnimationContext> TBase;

public:

	enum ESide
	{
		eSweep_Left = 0,
		eSweep_Right
	};

	DEFINE_ACTION("AlienBossSweep");

	typedef Functor0	SweepCallback;
	typedef Functor1<const Vec3&>  SweepTickCallback;

	CAlienBossSweepAction( const QuatT& targetLocation, const ESide& sweepSide, const SweepCallback& sweepCallback, const SweepTickCallback& sweepTickCallback );

	// IAction
	virtual void OnInitialise();
	virtual void Enter();
	virtual void Exit();

	virtual EStatus Update(float frameTime);
	virtual void OnAnimationEvent(ICharacterInstance *pCharacter, const AnimEventInstance &event);
	virtual void OnSequenceFinished(int layer, uint32 scopeID);
	// ~IAction

	const bool ActionDone() const { return m_actionDone; }
private:

	SweepCallback m_sweepCallback;
	SweepTickCallback m_sweepTickCallback;

	AlienBossLookAtTargetHelper m_lookAtHelper;

	ESide m_sweepSide;

	bool m_sweepDone;
	bool m_actionDone;
};

#endif // __ALIEN_BOSS_MANNEQUINACTIONS__