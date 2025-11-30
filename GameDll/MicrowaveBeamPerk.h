#ifndef __MICROWAVEBEAMPERK_H__
#define __MICROWAVEBEAMPERK_H__

#include "BasePerk.h"
#include "GameRulesModules/IGameRulesKillListener.h"

#define MAX_NUM_BEAM_COMPLETED_ANNOUNCEMENTS 5

struct SMicrowaveBeamParams;

class CMicrowaveBeamPerk : public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(CMicrowaveBeamPerk);

	CMicrowaveBeamPerk() {}
	virtual ~CMicrowaveBeamPerk() {}

	virtual void Update(const float dt);

	virtual void HandleEvent(EPlayerPlugInEvent perkEvent, void* data = NULL);

	static const float kMicrowaveBeam_fireRate;
	static const float kMicrowaveBeam_stage0Time;
	static const float kMicrowaveBeam_stage1Time;
	static const float kMicrowaveBeam_stage2Time;
	static const float kMicrowaveBeam_maxRotationAngle;
	static const float kMicrowaveBeam_deploymentHeight;
	static const float kMicrowaveBeam_innerRadiusDamage;
	static const float kMicrowaveBeam_innerRadius;
	static const float kMicrowaveBeam_outerRadiusDamage;
	static const float kMicrowaveBeam_outerRadius;
	static const float kMicrowaveBeam_effectReleaseTime;
	static const float kMicrowaveBeam_warningAudioDistance;
	static const float kMicrowaveBeam_flashIconScale;
	static const float kMicrowaveBeam_explosionTimer;

protected:
	virtual void Enter(CPlayerPluginEventDistributor* pEventDist);
		CTimeValue m_timeLastRequested;
};

class CPlayerPlugin_MicrowaveBeamInstance : public CPlayerPlugin, public IGameRulesKillListener
{
public:
	SET_PLAYER_PLUGIN_NAME(CPlayerPlugin_MicrowaveBeamInstance)

	CPlayerPlugin_MicrowaveBeamInstance(CPlayer *inPlayer);
	virtual ~CPlayerPlugin_MicrowaveBeamInstance();

	virtual void HandleEvent(EPlayerPlugInEvent perkEvent, void* data = NULL);
	virtual void Update(const float dt);

	bool ActivateBeam(Vec3 pos, Vec3 direction,Vec2 mapDir);
	void ActivateBeam_Networked(const SMicrowaveBeamParams& params);
	void ReleaseBeamEmitter();
	const bool IsActive() const;

	// IGameRulesKillListener
	virtual void OnEntityKilledEarly(const HitInfo &hitInfo) {};
	virtual void OnEntityKilled(const HitInfo &hitInfo);
	// ~IGameRulesKillListener

protected:
	virtual void Enter(CPlayerPluginEventDistributor* pEventDist);

	void CreateBeamEmitter();
	void UpdateBeamEmitter(Vec3 direction, float angleScale);

	void UpdateHitPos(const float dt,const Vec3& direction);
	void CreateHitPos(const Vec3& direction);
	void NearbyWarning();
	void StartSound();
	void UpdateSound();
	void StopSound();
	const Vec3 GetSoundPos() const;

	enum EMBP_State
	{
		EMBP_inactive,
		EMBP_awaitingResponse,
		EMBP_deployingStage0, //wait before it's actually comes down and is active
		EMBP_deployingStage1,
		EMBP_deployingStage2,
		EMBP_releasing
	};

	static const char *s_completedAnnounceArray[MAX_NUM_BEAM_COMPLETED_ANNOUNCEMENTS];

	Vec3 m_beamOrigin;
	Vec3 m_finalDeploymentDirection;
	Vec3 m_currentHitPos;
	Vec2 m_mapDir;
	float m_deploymentTimer;
	float	m_nextShotTimer;
	float m_timeSinceLastHit;
	float m_explosionTimer;
	EMBP_State m_state;
	IParticleEffect*	m_pBeamEffectFriendly;
	IParticleEffect*	m_pBeamEffectEnemy;
	IParticleEmitter*	m_pBeamEmitter;
	//tSoundID m_soundId;
	uint16 m_projectileClassId_MicrowaveBeamPerk;
	uint8 m_numPlayersKilledThisTime;
};

#endif		// __MICROWAVEBEAMPERK_H__
