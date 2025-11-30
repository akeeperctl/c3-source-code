
/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2011.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Implements Pinger movement

-------------------------------------------------------------------------
History:
- 23:08:2011: Created by Richard Semmens

*************************************************************************/
#ifndef __VEHICLEMOVEMENT_WALKER_H__
#define __VEHICLEMOVEMENT_WALKER_H__

#include "VehicleMovementBase.h"
#include "IAnimationGraph.h"
#include "Network/NetActionSync.h"
#include "GameRulesModules/IGameRulesRevivedListener.h"
#include "RecordingSystemPackets.h"

#include "ProgressBar.h"
#include "ProgressBar3D.h"
#include "HUD/HUDTypes.h"

#include <IAnimationGraph.h>

struct IAnimatedCharacter;
class CVehicleMovementWalker;
class CNetworkMovementWalker
{
public:
  CNetworkMovementWalker() : m_power(0.0f), m_yaw(0.0f) { }
  CNetworkMovementWalker(CVehicleMovementWalker *pMovement);

  typedef CVehicleMovementWalker * UpdateObjectSink;

  bool operator == (const CNetworkMovementWalker &rhs)
  { 
    return false;
  };

  bool operator != (const CNetworkMovementWalker &rhs)
  {
    return !this->operator==(rhs);
  };

  void UpdateObject( CVehicleMovementWalker *pMovement );
  void Serialize(TSerialize ser, EEntityAspects aspects);

  static const NetworkAspectType CONTROLLED_ASPECT = eEA_GameClientDynamic;

private:
  float m_power;
	float m_yaw;
};

struct SWalkerActions
{
	SWalkerActions() { SetInputZones(); Clear(); }

	ILINE void SetInputZones ( float deadZone = 0.f, float fullZone = 1.f, float minValue = 0.f ) { m_inputDeadZone = deadZone; m_inputFullZone = fullZone; m_inputScalar = (1.f-minValue)*__fres(fullZone-deadZone); m_inputMinValue = minValue; }
	ILINE void Clear() { m_actionStrafeLeft = m_actionStrafeRight = m_actionForwardBack = m_outMovePower = m_outMoveYaw = 0.0f; }

	// Returns true if changed.
	bool UpdateFromActionInputs();

	float m_inputDeadZone;
	float m_inputScalar;
	float m_inputFullZone;
	float m_inputMinValue;

	float m_actionStrafeLeft;
	float m_actionStrafeRight;
	float m_actionForwardBack;

	float m_outMoveYaw;
	float m_outMovePower;
};

struct SAnimActionWalkerMovementParams
{
public:
	SAnimActionWalkerMovementParams()
		: m_startTime(0.f)
		, m_steppingSpeed(1.f)
		, m_minMoveSpeed(4.f)
		, m_resumeMovementTime(0.3f)
		, m_cancelStopTime(0.f)
		, m_maxStopTime(4.f)
		, m_angleTurnSpeed(gf_PI)
		, m_jukeAngleTurnSpeed(gf_PI)
		, m_velAccelSpeed(10.f)
		, m_finishTurnBeforeMoving(false)
	{}

	void Init( const CVehicleParams& table );

	float m_startTime;
	float m_steppingSpeed;
	float m_minMoveSpeed;
	float m_resumeMovementTime;
	float m_cancelStopTime;
	float m_maxStopTime;
	float m_angleTurnSpeed;
	float m_jukeAngleTurnSpeed;
	float m_velAccelSpeed;
	bool m_finishTurnBeforeMoving;
};

#define MAN_WALKER_STATE_FRAGMENTS( x ) \
	x(Activate)														\
	x(Death)															\
	x(Step)																\
	x(Motion_Move)												\
	x(Motion_Idle)												\
	x(Motion_IdleTurn)

#define MAN_WALKER_STATE_TAGS( x )	\
	x(deactivated)

#define MAN_WALKER_STATE_TAGGROUPS( x ) 

#define MAN_WALKER_STATE_SCOPES( x )

#define MAN_WALKER_STATE_CONTEXTS( x )

#define MAN_WALKER_STATE_FRAGMENT_TAGS( x )

MANNEQUIN_USER_PARAMS( SMannequinWalkerStateParams, MAN_WALKER_STATE_FRAGMENTS, MAN_WALKER_STATE_TAGS, MAN_WALKER_STATE_TAGGROUPS, MAN_WALKER_STATE_SCOPES, MAN_WALKER_STATE_CONTEXTS, MAN_WALKER_STATE_FRAGMENT_TAGS );

class CAnimActionWalkerMovement : public TAction<SAnimationContext>
{
	enum EFootStep
	{
		eFS_Down=0,
		eFS_Up,

		eFS_Count
	};
public:

	typedef TAction<SAnimationContext> TBase;

	CAnimActionWalkerMovement(const struct SMannequinWalkerStateParams& params, IAnimatedCharacter& animatedCharacter, const struct SAnimActionWalkerMovementParams &movementParams, bool allowAnimDrivenMovement );

	void Enter();

	void Exit();

	void OnAnimationEvent(ICharacterInstance *pCharacter, const AnimEventInstance &event);

	void OnTransitionStarted();

	void OnFragmentStarted();

	void OnSequenceFinished(int layer, uint32 scopeID);

	void UpdateRequest(SCharacterMoveRequest &request, const Vec3 &lookDirection, float frameTime);
	
	void OnFragmentEvent( const SMannHistoryItem & mannEvent, float animTime );

	void OnFootAnimEvent( ICharacterInstance& character, const char* boneName, const EFootStep step );
	void OnFootAnimEvent( ICharacterInstance& character, const int16 jointID, const EFootStep step );

private:
	enum ERotationMode
	{
		eRM_Normal=0,
		eRM_Juke,
	};

	enum EMovementState
	{
		eMS_Stopped=0,
		eMS_Starting,
		eMS_Moving,
		eMS_Stopping
	};

	Vec3 m_appliedVel;
	Vec3 m_cachedVel;

	const SMannequinWalkerStateParams& m_params;
	const SAnimActionWalkerMovementParams& m_movement;
	IAnimatedCharacter& m_animatedCharacter;
	EntityId m_entityId;

	Vec3 m_turnTargetDir;
	float m_lastTurnDirection;
	float m_appliedTravelAngle;
	float m_targetTravelAngle;
	float m_lastTravelAngleDelta;

	float m_stateTimer;
	float m_cachedAngle;

	float m_lastFootStepTime[eFS_Count];
	TMFXEffectId m_lastFootstepId;

	EMovementState m_lastMovementState;
	EMovementState m_movementState;
	ERotationMode m_rotMode;

	bool m_retriggerAnim;
	bool m_wasMoving;
	bool m_allowAnimationDrivenMovement;

};



class CVehicleMovementWalker  
	: public CVehicleMovementBase
	,	public IGameRulesRevivedListener
	, public IGameRulesTeamChangedListener
{
IMPLEMENT_VEHICLEOBJECT

typedef uint8 TVehicleMovementFlags;

static const NetworkAspectType ASPECT_PINGER_INPUT_CLIENT = eEA_GameClientA;
static const NetworkAspectType ASPECT_PINGER_WEAPON_CLIENT= eEA_GameClientB;
static const NetworkAspectType ASPECT_PINGER_STATE				= eEA_GameServerA;

public:
  CVehicleMovementWalker();
  virtual ~CVehicleMovementWalker();


  virtual bool Init(IVehicle* pVehicle, const CVehicleParams& table);
	virtual void PostInit();
  virtual void Release();
  virtual void Reset();
	virtual void Physicalize();
	virtual void PostPhysicalize();
	virtual	void ProcessEvent( SEntityEvent &event );
	virtual void ResetInput();

  virtual EVehicleMovementType GetMovementType() { return eVMT_Walker; }
  
	virtual bool SetParams(const CVehicleParams& table);
	virtual bool SetSounds(const CVehicleParams& table) { return true; }

	virtual bool IsPowered() { return m_isEnginePowered; }
	virtual void ProcessMovement(const float deltaTime);
  virtual bool RequestMovement(CMovementRequest& movementRequest);
  virtual void OnAction(const TVehicleActionId actionId, int activationMode, float value);

	virtual void Serialize(TSerialize ser, EEntityAspects aspects);
  virtual void SetAuthority( bool auth ) { m_netActionSync.CancelReceived(); }

  virtual bool UseDrivingProxy() const { return true; };

  virtual void Update(const float deltaTime);
  virtual void OnEvent(EVehicleMovementEvent event, const SVehicleMovementEventParams& params);

	virtual void GetMemoryUsage(ICrySizer * s) const;

	virtual pe_type GetPhysicalizationType() const { return PE_LIVING; };

	virtual void EnableMovementProcessing(bool enable);
	virtual void OnVehicleEvent(EVehicleEvent event, const SVehicleEventParams& params);

	//Players outside the vehicle interacting with it
	virtual EInteractionType GetInteractionType(EntityId interactorId);
	virtual void SvVehicleHijack(CPlayer& player) {}
	virtual void ClStartHijack(CPlayer& player, EntityId victimId) {}

	//IGameRulesRevivedListener Virtual
	virtual void EntityRevived(EntityId entityId);

	// IGameRulesTeamChangedListener
	virtual void OnChangedTeam(EntityId entityId, int oldTeamId, int newTeamId);
	// ~IGameRulesTeamChangedListener

	virtual Vec3 GetLookDirection() const
	{
		return m_pVehicle->GetEntity()->GetForwardDir();
	}

	void UpdatePhysicalStats();

  friend class CNetworkMovementWalker;

protected:
	
	//Activation state
	enum EActivationState
	{
		eAS_None,
		eAS_Activating,
		eAS_Activated,
		eAS_Deactivated,
	};

	virtual void PrePhysicsUpdate();
	void BindInputs( IAnimationGraphState * pAGState );

	void GenerateBodyRotation(float fFrameTime, Quat& rRotationOut, const Vec3& requestedVelocity, const Vec3& lookDirection);
	void GenerateMoveVelocity(float fFrameTime, Vec3& rVelocityOut);	

	static void Damp( const Vec3& baseDir, const Vec3& input, Vec3& output, float dampReverse, float dampLateral, float frameTime );

	void SetActivationState(EActivationState state) { EActivationState oldState=m_activationState; if(oldState!=state) { m_activationState=state; OnEnterState(); } }
	void OnEnterState();	// Applies necessary changes to local Pinger.

	SWalkerActions m_walkerActions;
	CNetActionSync<CNetworkMovementWalker> m_netActionSync;
	SAnimActionWalkerMovementParams m_mannActionMovementParams;
	SRecording_PingerMovement::Data m_recordedMovementData;
	SRecording_PingerMovement::Data m_recordedMovementDataPrev;

	Vec3 m_physicsVelocity;

	IAnimatedCharacter* m_pAnimatedCharacter;
	IActionController* m_pActionController;
	const struct SMannequinWalkerStateParams* m_pMannParams;
	class CAnimActionWalkerMovement* m_pWalkerMovement;
	IParticleEffect* m_pExplosionEffect;
	
	float	m_activationTime;
	float m_timeUntilActivated;

	float m_colliderHeight;
	float m_colliderGroundClearance;
	float m_colliderRadius;

	float m_explosionDelay;
	float m_timeUntilExplosion;

	float m_legRotationTime;
	float m_legRotationDelta;

	TAudioSignalID m_explosionSignal;
	TAudioSignalID m_activateSignal;
	EActivationState m_activationState;

	uint8 m_stopForCameraView:2;
	uint8 m_isHidden:1;

};
#endif
