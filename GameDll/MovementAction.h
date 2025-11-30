#ifndef __MOVEMENT_ACTION_H__
#define __MOVEMENT_ACTION_H__

#include "PlayerAnimation.h"
#include "Utility/Splines.h"
#include "Effects/GameEffects/ZipLineEffects.h"

class CPlayer;
struct SActorFrameMovementParams;
struct SCharacterMoveRequest;

class CPlayerBackgroundAction : public TPlayerAction
{
public:

	DEFINE_ACTION("BackgroundAction");

	CPlayerBackgroundAction(int priority, FragmentID id);

	virtual EStatus Update(float timePassed);

};


class CPlayerJump : public TPlayerAction
{
public:

	DEFINE_ACTION("PlayerJump");

	CPlayerJump(FragmentID fragID, int priority)
		:
	TPlayerAction(priority, fragID)
	{
	}

	void TriggerExit()
	{
		m_eStatus = IAction::Finished;
	}


protected:
};

class CPlayerMovementAction : public TPlayerAction
{
public:

	DEFINE_ACTION("PlayerMovement");

	enum EMoveState
	{
		Stand,
		Turn,
		Move,
		InAir,
		Total
	};

	CPlayerMovementAction(int priority);

	void TriggerExit()
	{
		m_eStatus = IAction::Finished;
	}

	virtual void Enter();
	virtual void Exit();

	virtual void OnInitialise();
	virtual EStatus Update(float timePassed);
	virtual EStatus	UpdatePending(float timePassed);
	virtual void OnFragmentStarted();

protected:

	EMoveState CalculateState(float *pTurnAngle = NULL, float *pTravelAngle = NULL, float *pMoveSpeed = NULL);
	void SetState(EMoveState newMoveState);

	int		m_AAID[Total];
	Vec3  m_lastAimDir;

	EMoveState m_moveState;
	EMoveState m_installedMoveState;

	float m_lastTurnDirection;
	float m_lastTravelAngle;
	float m_lastMoveSpeed;

	float m_travelAngleSmoothRateQTX;
	float m_moveSpeedSmoothRateQTX;

	float m_FPTurnSpeed;
	float m_FPTurnSpeedSmoothRateQTX;

	bool m_spinning;
	bool m_smoothMovement;
};

class CPlayerZipLineAction : public TPlayerAction
{
	enum EZipLineSubState
	{
		eSubState_Enter = 0,
		eSubState_Loop,
		eSubState_AutoExit,
		eSubState_ManualExit,
		eSubState_Count,
		eSubState_Done = eSubState_Count,
	};

	enum EZipLineTags
	{
		eTag_Enter =  0,
		eTag_Loop,
		eTag_Exit,
		eTag_ExitEnd,
		eTag_Count
	};

public:

	DEFINE_ACTION("PlayerZipLine");

	struct SerializeData
	{
		EntityId zipLineId;
		Vec3     startPosition;
		Vec3     controlPosition;
		Vec3     endPosition;
		float    startOffset;
		float    endOffset;
		bool     manualExit;
		bool     stopAtEnd;
	};

	CPlayerZipLineAction(FragmentID fragID, CPlayer& player, const EntityId zipLineId, const CZipLineSpline& zipLineSpline, const bool manualExit, const bool stopAtEnd );

	// IAction
	virtual void OnInitialise();
	virtual void OnSequenceFinished(int layer, uint32 scopeID);
	virtual void Enter();
	virtual void Exit();
	virtual EStatus Update(	float timePassed );
	virtual void OnAnimationEvent(ICharacterInstance *pCharacter, const AnimEventInstance &event);
	// ~IAction

	bool UpdateMovementRequest(float frameTime, const SActorFrameMovementParams& frameMovementParams, SCharacterMoveRequest& movementRequest);
	void RequestManualLeave();
	bool OnZipLine( ) { return (m_subState != eSubState_Done); }

	SerializeData GetSerializationData() const
	{
		SerializeData data;
		data.zipLineId = m_zipLineId;
		data.startPosition = m_zipLineSpline.GetStartSamplePoint();
		data.controlPosition = m_zipLineSpline.GetControlSamplePoint();
		data.endPosition = m_zipLineSpline.GetEndSamplePoint();
		data.startOffset = m_zipLineSpline.GetStartOffset();
		data.endOffset = m_zipLineSpline.GetEndOffset();
		data.manualExit  = m_manualExitEnabled;
		data.stopAtEnd = m_stopAtEndEnabled;

		return data;
	}

private:

	bool UpdateMovementRequest_OnZipLine(float frameTime, const SActorFrameMovementParams& frameMovementParams, SCharacterMoveRequest& movementRequest);
	bool UpdateMovementRequest_FallingFromZipLine(float frameTime, const SActorFrameMovementParams& frameMovementParams, SCharacterMoveRequest& movementRequest);

	void SetAnimationControlled();
	void SetPhysicsControlled( bool enableCollider );

	void SetUpTargetEnterPosition();

	void LeaveZipLine( bool stopFirst );
	ILINE void RefreshFragmentWithTag( TagID newTag );
	void Abort( const char* abortMessage );

	CPlayer& m_player;

	CZipLineEffects m_screenEffects;

	CZipLineSpline m_zipLineSpline;
	EntityId       m_zipLineId;

	float          m_currentSpeed;
	float          m_distanceTravelled;
	float          m_maxDistanceToTravel;

	Vec3           m_zipLineDirection;
	Vec3           m_lastUpdatePosition;
	
	TagID			       m_subStateTags[eTag_Count];
	EZipLineSubState m_subState;

	float          m_failureTimeout;

	//////////////////////////////////////////////////////////////////////////
	// Usage options

	bool           m_manualExitEnabled;
	bool           m_stopAtEndEnabled;

	//////////////////////////////////////////////////////////////////////////
	bool					 m_autoDecelerate;
	bool					 m_colliderEnabled;
};

#endif //__MOVEMENT_ACTION_H__
