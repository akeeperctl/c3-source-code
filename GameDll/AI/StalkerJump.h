#pragma once

#ifndef StalkerJump_h
#define StalkerJump_h

#include "GameAIHelpers.h"

struct StalkerJumpParams
{
	StalkerJumpParams()
		: anticipationTime(0.5f)
		, preLandTime(0.9f)
		, hitTime(0.7f)
		, tailTime(3.0f)
		, apexAdd(2.0f)
		, hitDamage(500.0f)
		, hitRadius(3.0f)
		, targetImpulse(5000.0f)
		, gravity(-13.0f)
		, predictionTime(0.0f)
		, targetOffset(0.0f)
	{
	}

	float anticipationTime;
	float preLandTime;
	float hitTime;
	float tailTime;
	float apexAdd;
	float hitDamage;
	float hitRadius;
	float targetImpulse;
	float gravity;
	float predictionTime;
	float targetOffset;
};

class Agent;
class CActor;

class StalkerJumpInstance : public CGameAIInstanceBase
{
public:
	friend class StalkerJumpModule;

	enum State
	{
		Idle,
		WaitForSweepTest,
		Anticipation,
		AirborneWaitForPreLand,
		AirborneWaitForHit,
		AirborneWaitForLand,
		Tail,
		Finished
	};

	StalkerJumpInstance();
	void Init(EntityId entityID);
	void Destroy();
	void ReadParams();
	void Update(float frameTime);
	const Vec3& GetJumpVel() const { return m_jumpVel; }
	State GetState() const { return m_state; }
	bool ShouldTriggerJumpImpulse() const { return m_triggerJumpImpulse; }
	void ResetTriggerJumpImpulse() { m_triggerJumpImpulse = false; }
	void OnAnimEventJump();
	const StalkerJumpParams& GetStalkerJumpParams() const { return m_params; }
	const Vec3& GetTargetPosition() const { return m_targetPos; }

private:
	void QueueSweepTest(Agent& stalker, const Vec3& apex);
	void Anticipate();
	void TakeOff();
	void PreLand();
	void TryHit();
	void Land();
	void Finish();
	void CalculateJumpVelocity(const Vec3& start, const Vec3& end, Vec3& jumpVel, float& airTime, Vec3& apex);
	void AlignBodyToJumpDir();
	void UpdateCurrentState();
	void DrawExpectedPos();
	void InflictDamageOnTarget(const Vec3& stalkerPos, CActor* targetPlayer);
	void KnockDownClient(CActor* targetPlayer);
	bool CalculateJumpParabola(Agent& stalker, Vec3& apex);
	void CancelPendingRays();
	Vec3 CalculateTargetPosition(const Vec3& start, IEntity* targetEntity);
	void SetCustomGravityDuringJump();
	void SetPlayerStateToStalkerAttack();
	void PrepareActorStateForJump( Agent &stalker );
	void ForceDisableGroundAlign( bool disable );

#ifndef _RELEASE
	void DebugDraw() const;
#endif

	StalkerJumpParams m_params;
	Vec3 m_startPos;
	Vec3 m_targetPos;
	Vec3 m_jumpVel;
	Vec3 m_bodyDir;
	float m_predictedAirTime;
	float m_timer;
	State m_state;
	QueuedRayID m_queuedRayIDs[2];
	bool m_triggerJumpImpulse;
	class CAnimActionStalkerJump* m_pAnimActionStalkerJump;
};

class StalkerJumpModule : public AIModuleWithInstanceUpdate<StalkerJumpModule, StalkerJumpInstance, 4>
{
public:
	void RayComplete(const QueuedRayID& rayID, const RayCastResult& result);
	virtual const char* GetName() const { return "StalkerJump"; }
};

#endif // StalkerJump_h
