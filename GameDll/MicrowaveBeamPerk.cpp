#include "StdAfx.h"
#include "MicrowaveBeamPerk.h"
#include "SShootHelper.h"
#include "Player.h"
#include "PlayerProgression.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "RecordingSystem.h"
#include "TeamPerks.h"
#include "GameRules.h"
#include "MikeBullet.h"
#include "HUD/HUDEventWrapper.h"
#include "Audio/Announcer.h"
#include "PlayerPluginEventDistributor.h"
#include "Battlechatter.h"
#include "Utility/CryWatch.h"

const float CMicrowaveBeamPerk::kMicrowaveBeam_fireRate							= 15.0f;	//Number of 'shots' fired per second
const float CMicrowaveBeamPerk::kMicrowaveBeam_stage0Time						= 2.0f;		//Time it takes for the microwave beam to deploy
const float CMicrowaveBeamPerk::kMicrowaveBeam_stage1Time						= 1.0f;		//Length of initial deployment stage (fire straight down)
const float CMicrowaveBeamPerk::kMicrowaveBeam_stage2Time						= 6.0f;		//Length of second deployment stage (fire angle rotates)
const float CMicrowaveBeamPerk::kMicrowaveBeam_maxRotationAngle			= 8.0f;		//Maximum angle of rotation in degrees during second stage 
const float CMicrowaveBeamPerk::kMicrowaveBeam_deploymentHeight			= 300.0f;	//Height of deployment
const float CMicrowaveBeamPerk::kMicrowaveBeam_innerRadiusDamage		= 200.0f;	//Damage of high damage zone
const float CMicrowaveBeamPerk::kMicrowaveBeam_innerRadius					= 2.0f;		//Radius of high damage zone
const float CMicrowaveBeamPerk::kMicrowaveBeam_outerRadiusDamage		= 15.0f;	//Damage of low damage zone
const float CMicrowaveBeamPerk::kMicrowaveBeam_outerRadius					= 6.0f;		//Radius of low damage zone
const float CMicrowaveBeamPerk::kMicrowaveBeam_effectReleaseTime		= 0.5f;   //Time the effect takes to release after beam has finished
const float CMicrowaveBeamPerk::kMicrowaveBeam_warningAudioDistance = 30.f;		//Distance from Microwave beam activation to trigger audio warning
const float CMicrowaveBeamPerk::kMicrowaveBeam_flashIconScale				= 100.f;	//Scale flash icon on deployment screen
const float CMicrowaveBeamPerk::kMicrowaveBeam_explosionTimer				= 0.5f;		//Time between explosions

const char *CPlayerPlugin_MicrowaveBeamInstance::s_completedAnnounceArray[] = 
{
	"GammaBurst_0kills",
	"GammaBurst_1kill",
	"GammaBurst_2kills",
	"GammaBurst_3kills",
	"GammaBurst_manykills"
};

#define DEBUG_MICROWAVE_BEAM_PERK	0

#define MICROWAVE_BEAM_SOUND_EVENT "Sounds/modules_gammaburst:team:microwave_beam"
#define MICROWAVE_BEAM_SOUND_ACTIVATED "MicrowaveBeamPre"
#define MICROWAVE_BEAM_SOUND_FINISHED "MicrowaveBeamPost"

#define MICROWAVE_BEAM_MIN_TIME_BETWEEN_HUD_MESSAGES 5.0f

//------------------------------------------------------------------------
void CMicrowaveBeamPerk::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	CBasePerk::Enter(pEventDist);

	QueueUpAvailableAnnouncement();

	pEventDist->RegisterEvents(this, EPE_DeploymentFromMap, EPE_ActivateTeamPerk, EPE_TeamPerkActivated);
}

//------------------------------------------------------------------------
void CMicrowaveBeamPerk::Update(const float dt)
{
	if (UpdateQueuedAvailableAnnouncement(dt))
	{
		CAnnouncer::GetInstance()->Announce("GammaBurstAvailable", CAnnouncer::eAC_inGame);
	}
}

//------------------------------------------------------------------------
void CMicrowaveBeamPerk::HandleEvent(EPlayerPlugInEvent perkEvent, void* data)
{
	if(perkEvent == EPE_DeploymentFromMap)
	{
		SDeploymentFromMap* mapData = static_cast<SDeploymentFromMap*>(data);

		Vec3 pos = mapData->m_pos;
		pos.z = m_ownerPlayer->GetEntity()->GetWorldPos().z + CMicrowaveBeamPerk::kMicrowaveBeam_deploymentHeight;
		
		Vec3 direction(mapData->m_dir.x, mapData->m_dir.y, 0.f);
		direction.Normalize();

		Vec2 mapDir(direction.x,direction.y);

#if DEBUG_MICROWAVE_BEAM_PERK
		g_pGame->GetIGameFramework()->GetIPersistantDebug()->Begin("MICROWAVEBEAM", false);

		g_pGame->GetIGameFramework()->GetIPersistantDebug()->AddSphere(pos, 0.3f, ColorF(1.f, 0.f, 0.f, 1.f), 60.f);
		g_pGame->GetIGameFramework()->GetIPersistantDebug()->AddLine(pos, pos + direction, ColorF(1.f, 0.f, 0.f, 1.f), 60.f);
#endif

		float radians = DEG2RAD(CMicrowaveBeamPerk::kMicrowaveBeam_maxRotationAngle - 90.f);

		direction *= cos_tpl(radians);
		direction.z = sin_tpl(radians);

#if DEBUG_MICROWAVE_BEAM_PERK
		g_pGame->GetIGameFramework()->GetIPersistantDebug()->AddLine(pos, pos + direction, ColorF(1.f, 0.f, 0.f, 1.f), 60.f);
#endif

		if(CPlayerPlugin_MicrowaveBeamInstance* pBeamInstance = m_ownerPlayer->GetMicrowaveBeamInstance())
			pBeamInstance->ActivateBeam(pos, direction, mapDir);
		
		// should inform the player if they failed to make a new beam
	}
	else if(perkEvent == EPE_ActivateTeamPerk)
	{
		CPlayerPlugin_MicrowaveBeamInstance* pBeamInstance = m_ownerPlayer->GetMicrowaveBeamInstance();
		if(pBeamInstance && pBeamInstance->IsActive())
		{
			const CTimeValue &currentTime = gEnv->pTimer->GetFrameStartTime();

			if ((currentTime - m_timeLastRequested).GetSeconds() > MICROWAVE_BEAM_MIN_TIME_BETWEEN_HUD_MESSAGES)
			{
				SHUDEventWrapper::GameStateNotify("@ui_msg_microwavebeam_failed");
				m_timeLastRequested = currentTime;
			}
		}
		else if(CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu())
		{
			pFlashMenu->ScheduleInitialize(CFlashFrontEnd::eFlM_IngameMenu, eFFES_map);
			CAnnouncer::GetInstance()->Announce("GammaBurstReady", CAnnouncer::eAC_inGame);
		}

		CancelQueuedAvailableAnnouncement(); // no need to announce this perk now we've just used it!
	}
	else if(perkEvent == EPE_TeamPerkActivated)
	{
		if(static_cast<STeamPerkActivated*>(data)->m_perkId == ePerk_MicrowaveBeam)
		{
			m_ownerPlayer->SetPerkActive(m_perkId, false);
		}
	}

	CBasePerk::HandleEvent (perkEvent, data);
}


//------------------------------------------------------------------------
CPlayerPlugin_MicrowaveBeamInstance::CPlayerPlugin_MicrowaveBeamInstance(CPlayer *inPlayer)
{
	m_beamOrigin.Set(0.f, 0.f, 0.f);
	m_finalDeploymentDirection.Set(0.f, 0.f, 0.f);
	m_currentHitPos.Set(0.0f,0.0f,0.0f);
	m_state = EMBP_inactive;
	m_deploymentTimer = 0.f;
	m_nextShotTimer = 0.f;
	m_timeSinceLastHit = 0.0f;
	m_explosionTimer = 0.f;
	m_mapDir.set(0.0f,0.0f);

	m_pBeamEffectFriendly = gEnv->pParticleManager->FindEffect("perk_fx.gamma_strike.gamme_strike_friendly");
	m_pBeamEffectEnemy = gEnv->pParticleManager->FindEffect("perk_fx.gamma_strike.gamma_strike_enemy");
	
	if(m_pBeamEffectFriendly)
	{
		m_pBeamEffectFriendly->AddRef();
	}

	if(m_pBeamEffectEnemy)
	{
		m_pBeamEffectEnemy->AddRef();
	}

	m_pBeamEmitter = NULL;
	//m_soundId = INVALID_SOUNDID;

	m_projectileClassId_MicrowaveBeamPerk=0;
	m_numPlayersKilledThisTime=0;

	SetOwnerPlayer(inPlayer);

	if (inPlayer->IsClient())
	{
		bool success = g_pGame->GetIGameFramework()->GetNetworkSafeClassId(m_projectileClassId_MicrowaveBeamPerk, "PerkMikeBullet");
		CRY_ASSERT(success);
	}
};

//------------------------------------------------------------------------
CPlayerPlugin_MicrowaveBeamInstance::~CPlayerPlugin_MicrowaveBeamInstance()
{
	ReleaseBeamEmitter();
	SAFE_RELEASE(m_pBeamEffectEnemy);
	SAFE_RELEASE(m_pBeamEffectFriendly)

	if (m_ownerPlayer->IsClient())
	{
		g_pGame->GetGameRules()->UnRegisterKillListener(this);	// in case we're quitting whilst our microwave beam is active
	}
};

//------------------------------------------------------------------------
const bool CPlayerPlugin_MicrowaveBeamInstance::IsActive() const
{
	return m_state != EMBP_inactive;
}

//------------------------------------------------------------------------
// only called on the local player's instance
void CPlayerPlugin_MicrowaveBeamInstance::OnEntityKilled(const HitInfo &hitInfo)
{
	CRY_ASSERT(m_ownerPlayer->IsClient());
	CRY_ASSERT(IsActive());
	
	if (hitInfo.projectileClassId == m_projectileClassId_MicrowaveBeamPerk && hitInfo.shooterId == m_ownerPlayer->GetEntityId())
	{
		// this kill was done by the local player's microwave beam projectile
		m_numPlayersKilledThisTime++;
	}
}

//------------------------------------------------------------------------
bool CPlayerPlugin_MicrowaveBeamInstance::ActivateBeam(Vec3 pos, Vec3 direction,Vec2 mapDir)
{
	bool success = false;
	if(m_state == EMBP_inactive)
	{
		success = true;

		m_mapDir = mapDir;

		m_state = EMBP_awaitingResponse;

		m_ownerPlayer->RequestMicrowaveBeam(SMicrowaveBeamParams(pos, direction));
	}

	return success;
}

//------------------------------------------------------------------------
void CPlayerPlugin_MicrowaveBeamInstance::ActivateBeam_Networked(const SMicrowaveBeamParams& params)
{
	m_state = EMBP_deployingStage0;
	m_deploymentTimer = CMicrowaveBeamPerk::kMicrowaveBeam_stage0Time;
	m_finalDeploymentDirection = params.direction;
	m_beamOrigin = params.position;
	m_timeSinceLastHit = 0.0f;

	SMicrowaveBeamPerkActivated perkdata(params.position, Vec2(params.direction));
	m_ownerPlayer->SendPerkEvent(EPE_TeamPerkActivated, &perkdata);

	const Vec3 soundPos(m_beamOrigin.x, m_beamOrigin.y, m_ownerPlayer->GetEntity()->GetWorldPos().z);
	CAudioSignalPlayer::JustPlay(MICROWAVE_BEAM_SOUND_ACTIVATED, soundPos);

	if(m_ownerPlayer->IsClient())
	{
		CPlayerProgression::GetInstance()->Event(EPP_MicrowaveBeam);
		CAnnouncer::GetInstance()->Announce("GammaBurstReceived", CAnnouncer::eAC_inGame);
		g_pGame->GetGameRules()->RegisterKillListener(this);
		m_numPlayersKilledThisTime=0;
	}
}

//------------------------------------------------------------------------
void CPlayerPlugin_MicrowaveBeamInstance::Update(const float dt)
{
#if DEBUG_MICROWAVE_BEAM_PERK
	CryWatch("microwave beam instance for player=%s; numPlayersKilledThisTime=%d", m_ownerPlayer->GetEntity()->GetName(), m_numPlayersKilledThisTime);
#endif

	if(m_deploymentTimer > 0.f)
	{
		m_nextShotTimer -= dt;
		m_deploymentTimer -= dt;
		m_explosionTimer += dt;

		Vec3 direction(0.f, 0.f, -1.f);
		
		if(m_state != EMBP_releasing && m_state != EMBP_deployingStage0)
		{
			m_timeSinceLastHit += dt;
			const float stage2Time = CTeamPerks::AdjustTime(m_ownerPlayer, CMicrowaveBeamPerk::kMicrowaveBeam_stage2Time);
			const float angleScale = ((stage2Time - m_deploymentTimer) / max(stage2Time, FLT_EPSILON));

			if(m_state == EMBP_deployingStage2)
			{
				direction.SetSlerp(Vec3(0.f, 0.f, -1.f), m_finalDeploymentDirection, angleScale);
			}

			UpdateHitPos(dt,direction);
			UpdateBeamEmitter(direction, angleScale);
			UpdateSound();
		}

		if(m_deploymentTimer <= 0.f)
		{
			switch(m_state)
			{
				case EMBP_deployingStage0:
				{
					m_timeSinceLastHit = 0.f;
					m_deploymentTimer = CTeamPerks::AdjustTime(m_ownerPlayer, CMicrowaveBeamPerk::kMicrowaveBeam_stage1Time);
					m_state = EMBP_deployingStage1;
					break;
				}
				case EMBP_deployingStage1:
				{
					m_deploymentTimer = CTeamPerks::AdjustTime(m_ownerPlayer, CMicrowaveBeamPerk::kMicrowaveBeam_stage2Time);
					m_state = EMBP_deployingStage2;
					break;
				}
				case EMBP_deployingStage2:
				{
					m_deploymentTimer = CMicrowaveBeamPerk::kMicrowaveBeam_effectReleaseTime; // Allow time for releasing of effect
					m_state = EMBP_releasing;
					break;
				}
				case EMBP_releasing:
				{
					ReleaseBeamEmitter();
					m_state = EMBP_inactive;

					CAudioSignalPlayer::JustPlay(MICROWAVE_BEAM_SOUND_FINISHED, m_currentHitPos);

					if (m_ownerPlayer->IsClient())
					{
						CryLog("CPlayerPlugin_MicrowaveBeamInstance::Update() finished firing beam, this is the local player's microwave beam, and it managed to kill %d players", m_numPlayersKilledThisTime);
						
						// this is our local players gunship. Report announcements based off of number of people killed
						int index = min((int)m_numPlayersKilledThisTime, (MAX_NUM_BEAM_COMPLETED_ANNOUNCEMENTS-1));
						const char *pAnnouncement = s_completedAnnounceArray[index];
						CAnnouncer::GetInstance()->Announce(pAnnouncement, CAnnouncer::eAC_inGame);

						g_pGame->GetGameRules()->UnRegisterKillListener(this);
					}
					break;
				}
			}
		}

		if((m_state!=EMBP_releasing && m_state != EMBP_deployingStage0) && (m_nextShotTimer <= 0.f))
		{
			CProjectile* pProjectile = SShootHelper::Shoot(m_ownerPlayer->GetEntityId(), 0, "PerkMikeBullet", CGameRules::EHitType::Mike_Burn, m_beamOrigin, direction, 0, true);
			if (m_explosionTimer >= CMicrowaveBeamPerk::kMicrowaveBeam_explosionTimer)
			{
				m_explosionTimer = 0.f;
				static_cast<CPerkMicrowaveBeamBullet*>(pProjectile)->m_doExplosionOnCollision = true;
			}
			m_nextShotTimer += __fres(CMicrowaveBeamPerk::kMicrowaveBeam_fireRate);
		}
#if DEBUG_MICROWAVE_BEAM_PERK
		g_pGame->GetIGameFramework()->GetIPersistantDebug()->Begin("MICROWAVEBEAM_UPDATE", false);
		g_pGame->GetIGameFramework()->GetIPersistantDebug()->AddLine(m_beamOrigin, m_beamOrigin + (direction * 1500.f), ColorF(0.f, 0.f, 1.f, 1.f), 60.f);
#endif
	}
}

//------------------------------------------------------------------------
void CPlayerPlugin_MicrowaveBeamInstance::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	CPlayerPlugin::Enter(pEventDist);

	pEventDist->RegisterEvent(this, EPE_MicrowaveBulletHit);
}

//------------------------------------------------------------------------
void CPlayerPlugin_MicrowaveBeamInstance::HandleEvent(EPlayerPlugInEvent perkEvent, void* data)
{
	if(perkEvent == EPE_MicrowaveBulletHit && data)
	{
		m_currentHitPos = *(Vec3*)data;
		m_timeSinceLastHit = 0.0f;

		if(!m_pBeamEmitter && (m_state != EMBP_inactive && m_state != EMBP_releasing))
		{
			CreateBeamEmitter();
		}
	}

	CPlayerPlugin::HandleEvent (perkEvent, data);
}

//------------------------------------------------------------------------
void CPlayerPlugin_MicrowaveBeamInstance::CreateBeamEmitter()
{
	ReleaseBeamEmitter();

	CActor* pClientActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());

	IParticleEffect* pParticleEffect = pClientActor != NULL && pClientActor->IsFriendlyEntity(m_ownerPlayer->GetEntityId()) ? m_pBeamEffectFriendly : m_pBeamEffectEnemy;

	if(pParticleEffect)
	{
		Matrix34 loc(IDENTITY);
		m_pBeamEmitter = pParticleEffect->Spawn(false,loc);
		if(m_pBeamEmitter)
		{
			m_pBeamEmitter->AddRef();
		}
	}

	Vec2 mapDir(m_finalDeploymentDirection.x, m_finalDeploymentDirection.y);
	mapDir.Normalize();
	m_ownerPlayer->GetTelemetry()->OnTeamPerkActivated(SMicrowaveBeamPerkActivated(m_beamOrigin, mapDir));

	StartSound();

	if (CGameRules* pGameRules = g_pGame->GetGameRules()) 
	{
		if (CBattlechatter* pBattlechatter = pGameRules->GetBattlechatter())
		{
			pBattlechatter->MicrowaveBeamActivated(m_ownerPlayer->GetEntityId(), &m_beamOrigin);
		}
	}
}

//------------------------------------------------------------------------
void CPlayerPlugin_MicrowaveBeamInstance::ReleaseBeamEmitter()
{
	if(m_pBeamEmitter)
	{
		m_pBeamEmitter->Activate(false);
		SAFE_RELEASE(m_pBeamEmitter);
	}

	StopSound();
}

//------------------------------------------------------------------------
void CPlayerPlugin_MicrowaveBeamInstance::UpdateBeamEmitter(Vec3 direction, float angleScale)
{
	if(m_pBeamEmitter)
	{
		float radians = DEG2RAD(CMicrowaveBeamPerk::kMicrowaveBeam_maxRotationAngle);

		Ang3_tpl<float> angle(gf_PI*0.5f,0.0f,0.0f);

		if((m_state == EMBP_deployingStage2) || (m_state == EMBP_releasing))
		{
			angle.x += m_mapDir.y * angleScale * radians;
			angle.y -= m_mapDir.x * angleScale * radians;
		}

		float beamLength = (m_beamOrigin.z - m_currentHitPos.z) / max(FLT_EPSILON, -direction.z);
		Vec3 endPos = m_beamOrigin + (beamLength * direction);

		Matrix34 loc;
		loc.SetIdentity();
		loc.SetRotationXYZ(angle, endPos);

		m_pBeamEmitter->SetMatrix(loc);

		if (CRecordingSystem * pRecordingSystem = g_pGame->GetRecordingSystem())
		{
			pRecordingSystem->OnParticleEmitterMoved(m_pBeamEmitter, loc);
		}
	}
}

//------------------------------------------------------------------------
void CPlayerPlugin_MicrowaveBeamInstance::CreateHitPos(const Vec3& direction)
{
	// Create a hit pos based on the deployment pos and deployment height
	const float NO_HIT_HEIGHT_OFFSET = 30.f;

	m_currentHitPos = m_beamOrigin + (direction * (CMicrowaveBeamPerk::kMicrowaveBeam_deploymentHeight + NO_HIT_HEIGHT_OFFSET));
	
	m_timeSinceLastHit = 0.0f;

	if(!m_pBeamEmitter)
	{
		CreateBeamEmitter();
	}
}

//------------------------------------------------------------------------
void CPlayerPlugin_MicrowaveBeamInstance::UpdateHitPos(const float dt,const Vec3& direction)
{
	const float BEAM_HIT_POS_FREQ = 0.2f;

	// If the bullet doesn't hit anything then the hit pos isn't set, so update it manually so beam still renders
	if(m_timeSinceLastHit > BEAM_HIT_POS_FREQ)
	{
		CreateHitPos(direction);
	}
}

//------------------------------------------------------------------------
void CPlayerPlugin_MicrowaveBeamInstance::NearbyWarning()
{
	CPlayer* pClientPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
	if(pClientPlayer != NULL && !pClientPlayer->IsDead())
	{
		CGameRules* pGameRules = g_pGame->GetGameRules();
		if(!pClientPlayer->IsFriendlyEntity(m_ownerPlayer->GetEntityId()) || (pGameRules != NULL && pGameRules->GetFriendlyFireRatio() != 0.0f))
		{
			const float targetDistSq = sqr(CMicrowaveBeamPerk::kMicrowaveBeam_warningAudioDistance);
			const float distSq = pClientPlayer->GetEntity()->GetPos().GetSquaredDistance2D(m_beamOrigin);
			if(distSq < targetDistSq)
			{
				CAnnouncer::GetInstance()->ForceAnnounce("GammaBurstIncoming", CAnnouncer::eAC_inGame);
			}
		}
	}
}

//------------------------------------------------------------------------
void CPlayerPlugin_MicrowaveBeamInstance::StartSound()
{
	/*StopSound();
	CRY_ASSERT(m_soundId == INVALID_SOUNDID);
	ISound* pSound = gEnv->pSoundSystem->CreateSound(MICROWAVE_BEAM_SOUND_EVENT, FLAG_SOUND_DEFAULT_3D);
	if(pSound)
	{
		pSound->SetSemantic(eSoundSemantic_Projectile);
		pSound->SetPosition(GetSoundPos());
		pSound->Play();
		m_soundId = pSound->GetId();
	}*/
}

//------------------------------------------------------------------------
void CPlayerPlugin_MicrowaveBeamInstance::UpdateSound()
{
	/*if(m_soundId != INVALID_SOUNDID)
	{
		ISound* pSound = gEnv->pSoundSystem->GetSound(m_soundId);
		if(pSound)
		{
			pSound->SetPosition(GetSoundPos());
		}
	}*/
}

//------------------------------------------------------------------------
void CPlayerPlugin_MicrowaveBeamInstance::StopSound()
{
	/*ISound* pSound = gEnv->pSoundSystem->GetSound(m_soundId);
	if(pSound)
	{
		pSound->Stop();
	}
	m_soundId = INVALID_SOUNDID;*/
}

//------------------------------------------------------------------------
const Vec3 CPlayerPlugin_MicrowaveBeamInstance::GetSoundPos() const
{
	Vec3 soundPos = m_currentHitPos;

	const IActor* pActor = g_pGame->GetIGameFramework()->GetClientActor();
	if(pActor)
	{
		soundPos.z = pActor->GetEntity()->GetWorldPos().z;
	}

	return soundPos;
}
