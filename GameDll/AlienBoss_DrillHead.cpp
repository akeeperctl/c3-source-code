#include "StdAfx.h"
#include "AlienBoss_DrillHead.h"
#include "AlienBoss.h"

#include "BodyManager.h"
#include "EntityUtility/EntityScriptCalls.h"

#include "Audio/AudioSignalPlayer.h"

#include <IItemSystem.h>
#include <IItem.h>
#include <IGameRulesSystem.h>

#include "AutoAimManager.h"

SWeakspotAutoAimTarget::SWeakspotAutoAimTarget() 
	: m_entityId(0)
	, m_registeredAsTarget(false)
{
	Init();
}

SWeakspotAutoAimTarget::~SWeakspotAutoAimTarget()
{
	Disable();

	gEnv->pEntitySystem->RemoveEntity(m_entityId);
	m_entityId = 0;
}

void SWeakspotAutoAimTarget::Attach( IAttachment* pAttachment )
{
	IF_UNLIKELY(m_entityId == 0)
		return;

	IF_UNLIKELY(pAttachment == NULL)
		return;

	CEntityAttachment* pEntityAttachment = new CEntityAttachment();
	pEntityAttachment->SetEntityId(m_entityId);
	pAttachment->AddBinding(pEntityAttachment);
}

void SWeakspotAutoAimTarget::Enable( const float scale )
{
	IF_UNLIKELY(m_registeredAsTarget)
		return;

	if(m_entityId)
	{
		SAutoaimTargetRegisterParams registerParams;
		registerParams.fallbackOffset = 0.0f;
		registerParams.innerRadius = 2.25f * scale;
		registerParams.outerRadius = 3.75f * scale;
		registerParams.snapRadius = 5.5f * scale;
		registerParams.snapRadiusTagged = 5.5f * scale;
		registerParams.primaryBoneId = -1;
		registerParams.physicsBoneId = -1;
		registerParams.secondaryBoneId = -1;

		m_registeredAsTarget = g_pGame->GetAutoAimManager().RegisterAutoaimTargetObject(m_entityId, registerParams);
	}
}

void SWeakspotAutoAimTarget::Disable()
{
	IF_UNLIKELY(!m_registeredAsTarget)
		return;

	g_pGame->GetAutoAimManager().UnregisterAutoaimTarget(m_entityId);
	m_registeredAsTarget = false;
}

void SWeakspotAutoAimTarget::FullSerialize( TSerialize ser )
{
	ser.BeginGroup("WeakSpotAutoAimTarget");
	{
		ser.Value("targetId", m_entityId);
	}
	ser.EndGroup();
}

void SWeakspotAutoAimTarget::Init()
{
	//Spawn entity and attach it
	SEntitySpawnParams spawnParams;
	spawnParams.pClass = gEnv->pEntitySystem->GetClassRegistry()->GetDefaultClass();
	spawnParams.sName = "AlienBoss_WeakSpotAutoAimTarget";
	spawnParams.nFlags = ENTITY_FLAG_NO_PROXIMITY | ENTITY_FLAG_CLIENT_ONLY;

	if (IEntity *pEntity = gEnv->pEntitySystem->SpawnEntity(spawnParams))
	{
		m_entityId = pEntity->GetId();
	}
}

IEntity* SWeakspotAutoAimTarget::GetEntity()
{
	return gEnv->pEntitySystem->GetEntity(m_entityId);
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

CAlienBossDrillHead::CAlienBossDrillHead( CAlienBoss& alienBoss, const EAlienBossDrillHead drillHeadID )
	: m_alienBoss(alienBoss)
	, m_drillHeadID(drillHeadID)
	, m_damageProfileId(INVALID_BODYDAMAGEPROFILEID)
	, m_weaponId(0)
	, m_weakSpotAttachmentId(-1)
	, m_weakSpotAutoAimAttachmentId(-1)
	, m_weaponAttachmentId(-1)
	, m_weaponOffset(ZERO)
	, m_coolingDownTime(0.0f)
	, m_coolingDown(false)
{
	assert( drillHeadID != eDrillHead_Count );
}

CAlienBossDrillHead::~CAlienBossDrillHead()
{
	if (m_weaponId != 0)
	{
		IWeapon* pWeapon = GetIWeapon();
		if (pWeapon != NULL)
		{
			pWeapon->SetFiringLocator( NULL );
		}

		gEnv->pEntitySystem->RemoveEntity( m_weaponId );
		m_weaponId = 0;
	}
}

void CAlienBossDrillHead::Init( ICharacterInstance* pAlienBossInstance, const char* configTable )
{
	// Body damage & destruction setup
	CBodyDamageManager* pBodyDamageManager = g_pGame->GetBodyDamageManager();
	CRY_ASSERT( pBodyDamageManager );

	const TBodyDamageProfileId bodyDamageProfileId = pBodyDamageManager->GetBodyDamage( *m_alienBoss.GetEntity(), configTable );

	const bool hasValidDamageProfile = ( bodyDamageProfileId != INVALID_BODYDAMAGEPROFILEID );
	const bool hasValidCharacterForBodyDamage = ( pAlienBossInstance != NULL );
	if ( hasValidDamageProfile && hasValidCharacterForBodyDamage )
	{
		pBodyDamageManager->PhysicalizePlayer( bodyDamageProfileId, *m_alienBoss.GetEntity() );

		m_damageProfileId = bodyDamageProfileId;
	}

	// Health setup
	float health = 0.0f;
	EntityScripts::GetEntityProperty( m_alienBoss.GetEntity(), configTable, "health", health );
	m_health.SetHealthMax( health );
	m_health.SetHealth( health );

	// Weapon setup
	bool weaponCreated = false;
	bool weaponAttached = false;

	const SAlienBossWeaponConfig& weaponConfig = m_alienBoss.GetParams().m_weaponConfig;
	if (weaponConfig.m_pClass != NULL)
	{
		//Spawn entity and attach it
		SEntitySpawnParams spawnParams;
		spawnParams.pClass = weaponConfig.m_pClass;
		spawnParams.sName = weaponConfig.m_pClass->GetName();
		spawnParams.nFlags = ENTITY_FLAG_NO_PROXIMITY | ENTITY_FLAG_CLIENT_ONLY;

		if (IEntity *pEntity = gEnv->pEntitySystem->SpawnEntity(spawnParams))
		{
			m_weaponId = pEntity->GetId();
			weaponCreated = true;
		}

		if (weaponCreated)
		{
			// Set alien boss as host
			IWeapon* pWeapon = GetIWeapon();
			if (pWeapon != NULL)
			{
				pWeapon->SetHostId( m_alienBoss.GetEntityId() );
				pWeapon->SetFiringLocator( this );
			}

			// Attach to character instance
			const char* weaponAttachmentPoint = NULL;
			EntityScripts::GetEntityProperty( m_alienBoss.GetEntity(), configTable, "weaponAttachment", weaponAttachmentPoint );
			EntityScripts::GetEntityProperty( m_alienBoss.GetEntity(), configTable, "weaponOffset", m_weaponOffset );

			if ((weaponAttachmentPoint != NULL) && (weaponAttachmentPoint[0]))
			{
				m_weaponAttachmentId = pAlienBossInstance->GetIAttachmentManager()->GetIndexByName( weaponAttachmentPoint );

				weaponAttached = AttachWeapon( pAlienBossInstance, m_weaponAttachmentId, m_weaponOffset );
			}

		}
	}

	if (pAlienBossInstance != NULL)
	{
		const char* weakspotAttachment = NULL;
		EntityScripts::GetEntityProperty( m_alienBoss.GetEntity(), configTable, "weakspotAttachment", weakspotAttachment );

		if ((weakspotAttachment != NULL) && (weakspotAttachment[0]))
		{
			m_weakSpotAttachmentId = pAlienBossInstance->GetIAttachmentManager()->GetIndexByName( weakspotAttachment );

			stack_string weakspotAutoAimAttachment = weakspotAttachment;
			weakspotAutoAimAttachment.append("_autoaim");
			m_weakSpotAutoAimAttachmentId = pAlienBossInstance->GetIAttachmentManager()->GetIndexByName( weakspotAutoAimAttachment.c_str() );

			m_autoAimTarget.Attach( GetIAttachment(m_weakSpotAutoAimAttachmentId) );
		}

		m_pWeakSpotEffect = gEnv->pParticleManager->FindEffect( "Crysis3_weapon_systemx.weakspot.exhaust" );
	}

	// Audio signals
	m_audioSignalIDs[AST_WeakSpot_Open]  = g_pGame->GetGameAudio()->GetSignalID( "SystemX_Weakspot_Open" );
	m_audioSignalIDs[AST_WeakSpot_Close] = g_pGame->GetGameAudio()->GetSignalID( "SystemX_Weakspot_Close" );
	m_audioSignalIDs[AST_WeakSpot_2DHitFeedback] = g_pGame->GetGameAudio()->GetSignalID( "Alien_FeedbackHit2D_Electronics" );

	if (weaponCreated == false)
	{
		GameWarning("AlienBoss - Could not create weapon for drill head %s", configTable);
	}
	if (weaponAttached == false)
	{
		GameWarning("AlienBoss - Could not attach weapon %s for drill head %s", weaponConfig.m_pClass ? weaponConfig.m_pClass->GetName() : "Unknown", configTable);
	}
}

void CAlienBossDrillHead::Reset( )
{
	m_health.SetHealth( m_health.GetHealthMax() );
	
	m_fireStatus.Reset();

	DetachCoolDownFx();

	m_autoAimTarget.Disable();

	m_coolingDownTime = 0.0f;
	m_coolingDown = false;

	GotoState( eDrillHeadState_Idle );
}

bool CAlienBossDrillHead::OnHit( const HitInfo& hitInfo )
{
	bool headDamaged = false;
	
	if (!IsCoolingDown())
		return headDamaged;

	float damageMultiplier = 0.0f;
	if (m_damageProfileId != INVALID_BODYDAMAGEPROFILEID)
	{
		if (hitInfo.explosion == false)
		{
			damageMultiplier = g_pGame->GetBodyDamageManager()->GetDamageMultiplier( m_damageProfileId, *m_alienBoss.GetEntity(), hitInfo );
		}
		else
		{
			const float explosionRadius = hitInfo.radius * 1.35f; // Be a bit more forgiving with the radius, because the drillheads/arms are huge
			const bool inRange = (hitInfo.pos - GetWeakSpotPosition()).len2() < (explosionRadius * explosionRadius);
			if (inRange)
			{
				damageMultiplier = g_pGame->GetBodyDamageManager()->GetExplosionDamageMultiplier( m_damageProfileId, *m_alienBoss.GetEntity(), hitInfo );
			}
		}
		
		const float totalDamage = hitInfo.damage * damageMultiplier;
		if (totalDamage > FLT_EPSILON)
		{
			m_health.SetHealth( max(m_health.GetHealth() - totalDamage, 0.0f) );

			m_alienBoss.GetMaterialControl().OnHit();

			if(hitInfo.explosion == false)
			{
				CAudioSignalPlayer::JustPlay( m_audioSignalIDs[AST_WeakSpot_2DHitFeedback], hitInfo.pos );
			}
			
			if (m_health.GetHealthAsRoundedPercentage() == 0)
			{
				OnDamaged( hitInfo );
				headDamaged = true;
			}
		}
	}

	return headDamaged;
}

void CAlienBossDrillHead::OnNextStageStart()
{
	// Only restore health if the weakspot was not damaged in the previous stage
	if (IsDamaged())
	{
		GotoState( eDrillHeadState_IdleDamaged );
	}
	else
	{
		m_health.SetHealth( m_health.GetHealthMax() );
		GotoState( eDrillHeadState_Idle );
	}
	
	m_fireStatus.Reset();
}

void CAlienBossDrillHead::OnCoolDownStart()
{
	if (!IsDamaged())
	{
		if(m_pStateAction != NULL)
		{
			m_pStateAction->RequestCoolDownWeight( 1.0f );
		}

		AttachCoolDownFx();

		//Scale target on upper drill head (it is farther away than the other two)
		const float targetScale = (m_drillHeadID == eDrillHead_Upper) ? 1.25f : 1.0f;
		m_autoAimTarget.Enable( targetScale );

		CAudioSignalPlayer::JustPlay( m_audioSignalIDs[AST_WeakSpot_Open], GetWeakSpotPosition() );

		m_coolingDownTime = 0.0f;
		m_coolingDown = true;
	}
}

void CAlienBossDrillHead::OnCoolDownEnd()
{
	if(m_pStateAction != NULL)
	{
		m_pStateAction->RequestCoolDownWeight( 0.0f );
	}

	DetachCoolDownFx();

	m_autoAimTarget.Disable();

	CAudioSignalPlayer::JustPlay( m_audioSignalIDs[AST_WeakSpot_Close], GetWeakSpotPosition() );

	m_coolingDownTime = 0.0f;
	m_coolingDown = false;
}

void CAlienBossDrillHead::StartMannequinActions()
{
	if (m_pStateAction != NULL)
	{
		m_pStateAction->ForceFinish();
	}

	m_pStateAction.reset( new CAlienBossDrillHeadAction( m_drillHeadID, IsDamaged() ? eDrillHeadState_IdleDamaged : eDrillHeadState_Idle ) );

	if (m_alienBoss.GetActionController() != NULL)
	{
		m_alienBoss.GetActionController()->Queue( *m_pStateAction );	
	}
}

void CAlienBossDrillHead::StopMannequinActions()
{
	if (m_pStateAction != NULL)
	{
		m_pStateAction->ForceFinish();
		m_pStateAction.reset();
	}
}

void CAlienBossDrillHead::Update( const float frameTime )
{
	if (m_fireStatus.IsFiring())
	{
		if (m_fireStatus.m_fireModeType == SAlienBossWeaponConfig::eFireMode_Rapid)
		{
			UpdateRapidFire( frameTime );
		}
		else if (m_fireStatus.m_fireModeType == SAlienBossWeaponConfig::eFireMode_Charge)
		{
			UpdateChargedShots( frameTime );
		}

		RefreshWeaponTargetPosition();
	}

	m_coolingDownTime += m_coolingDown ? frameTime : 0.0f;
}

void CAlienBossDrillHead::Fire( const SAlienBossFireCommand& fireCommand )
{
	if (m_fireStatus.CanFire())
	{
		m_fireStatus.Reset();

		const SAlienBossWeaponConfig& weaponConfig = m_alienBoss.GetParams().m_weaponConfig;
		if (fireCommand.m_fireMode < weaponConfig.m_fireModes.size())
		{
			const SAlienBossWeaponConfig::SFireModeInfo& fireModeInfo = weaponConfig.m_fireModes[fireCommand.m_fireMode];

			m_fireStatus.m_fireModeId = fireCommand.m_fireMode;
			m_fireStatus.m_fireModeType = (uint32)fireModeInfo.m_type;

			m_fireStatus.m_startFireDelayTimeOut = max(fireModeInfo.m_startFireDelay, 0.0f);
			m_fireStatus.m_leftFireTime = fireCommand.m_fireTime;
			
			m_fireStatus.m_totalShotTime = max(fireModeInfo.m_shotTime, 0.0f);
			m_fireStatus.m_currentShotTime = 0.0f;
			m_fireStatus.m_leftShots = max(fireCommand.m_numberOfShots, (uint32)1);
			
			m_fireStatus.m_accuracy = clamp_tpl(fireCommand.m_accuracy, 0.0f, 1.0f);
		
			IWeapon* pWeapon = GetIWeapon();
			if (pWeapon != NULL)
			{
				pWeapon->SetCurrentFireMode( fireModeInfo.m_name.c_str() );
			
				if (m_pStateAction != NULL)
				{
					m_pStateAction->SetFiremode( (uint32)pWeapon->GetCurrentFireMode() );
				}
			}

			GotoState( eDrillHeadState_Fire );
		}
	}
}

void CAlienBossDrillHead::StopFire(  )
{
	if (m_fireStatus.IsFiring())
	{
		m_fireStatus.Reset();
		
		if (IWeapon* pWeapon = GetIWeapon())
		{
			pWeapon->StopFire();
		}
		m_alienBoss.GetMaterialControl().OnDrillHeadStopsFiring( m_drillHeadID );

		GotoState( IsDamaged() ? eDrillHeadState_IdleDamaged : eDrillHeadState_Idle );
	}
}

void CAlienBossDrillHead::ForceStop( )
{
	StopFire();

	if(m_pStateAction != NULL)
	{
		m_pStateAction->RequestCoolDownWeight( 0.0f );
	}

	DetachCoolDownFx();

	m_autoAimTarget.Disable();

	m_coolingDownTime = 0.0f;
	m_coolingDown = false;
}

EAlienBossDrillHeadMannequinState CAlienBossDrillHead::GetMannequinState() const
{
	// TEMP Workaround until we have all assets
	if (m_pStateAction != NULL)
	{
		return m_pStateAction->GetState();
	}

	return eDrillHeadState_Invalid;
}

void CAlienBossDrillHead::FullSerialize( TSerialize ser )
{
	m_autoAimTarget.FullSerialize(ser);

	ser.Value("weaponId", m_weaponId);
	ser.Value("weakSpotAttachmentId", m_weakSpotAttachmentId);
	ser.Value("weakSpotAutoAimAttachmentId", m_weakSpotAutoAimAttachmentId);
	ser.Value("weaponAttachmentId", m_weaponAttachmentId);
	ser.Value("weaponOffset", m_weaponOffset);

	float currentHealth = m_health.GetHealth();
	ser.Value("health", currentHealth );

	if(ser.IsReading())
	{
		m_health.SetHealth( currentHealth );
	}
}

void CAlienBossDrillHead::PostSerialize()
{
	m_fireStatus.Reset();

	DetachCoolDownFx();

	m_coolingDownTime = 0.0f;
	m_coolingDown = false;

	GotoState( eDrillHeadState_Idle );

	IWeapon* pWeapon = GetIWeapon();
	if (pWeapon != NULL)
	{
		pWeapon->SetHostId( m_alienBoss.GetEntityId() );
		pWeapon->SetFiringLocator( this );
	}

	AttachWeapon( m_alienBoss.GetCharacterInstance(), m_weaponAttachmentId, m_weaponOffset );

	m_autoAimTarget.Attach( GetIAttachment(m_weakSpotAutoAimAttachmentId) );
	m_autoAimTarget.Disable();
}

bool CAlienBossDrillHead::GetProbableHit( EntityId weaponId, const IFireMode* pFireMode, Vec3& hit )
{
	return false;
}

bool CAlienBossDrillHead::GetFiringPos( EntityId weaponId, const IFireMode* pFireMode, Vec3& pos )
{
	if (m_fireStatus.IsFiring())
	{
		IEntity* pWeaponEntity = gEnv->pEntitySystem->GetEntity( m_weaponId );
		if (pWeaponEntity != NULL)
		{
			pos = pWeaponEntity->GetWorldPos();

			return true;
		}
	}

	return false;
}

bool CAlienBossDrillHead::GetFiringDir( EntityId weaponId, const IFireMode* pFireMode, Vec3& dir, const Vec3& probableHit, const Vec3& firingPos )
{
	if (m_fireStatus.IsFiring())
	{
		dir = (m_fireStatus.m_fireTarget - firingPos).GetNormalized();

		return true;
	}

	return false;
}

bool CAlienBossDrillHead::GetActualWeaponDir( EntityId weaponId, const IFireMode* pFireMode, Vec3& dir, const Vec3& probableHit, const Vec3& firingPos )
{
	return false;
}

bool CAlienBossDrillHead::GetFiringVelocity( EntityId weaponId, const IFireMode* pFireMode, Vec3& vel, const Vec3& firingDir )
{
	return false;
}

void CAlienBossDrillHead::WeaponReleased()
{

}

void CAlienBossDrillHead::GotoState( const EAlienBossDrillHeadMannequinState state )
{
	if ((m_pStateAction != NULL) && (m_pStateAction->GetStatus() == IAction::Installed))
	{
		m_pStateAction->Goto( state, true );
	}
}

void CAlienBossDrillHead::UpdateRapidFire( const float frameTime )
{
	// Wait until we can start firing
	float newStartFireDelay = m_fireStatus.m_startFireDelayTimeOut;
	if (newStartFireDelay >= 0.0f)
	{
		newStartFireDelay -= frameTime;
		m_fireStatus.m_startFireDelayTimeOut = newStartFireDelay;

		if (newStartFireDelay < 0.0f)
		{
			IWeapon* pWeapon = GetIWeapon();
			if (pWeapon != NULL)
			{
				pWeapon->StartFire();
			}
			m_alienBoss.GetMaterialControl().OnDrillHeadStartsFiring( m_drillHeadID );
		}
	}
	else
	{
		float newLeftFireTime = m_fireStatus.m_leftFireTime - frameTime;
		if (newLeftFireTime > 0.0f)
		{
			m_fireStatus.m_leftFireTime = newLeftFireTime;
		}
		else
		{
			StopFire();
		}
	}
}

void CAlienBossDrillHead::UpdateChargedShots( const float frameTime )
{
	// Wait until we can start firing
	float newStartFireDelay = m_fireStatus.m_startFireDelayTimeOut;
	if (newStartFireDelay >= 0.0f)
	{
		newStartFireDelay -= frameTime;
		m_fireStatus.m_startFireDelayTimeOut = newStartFireDelay;

		if (newStartFireDelay < 0.0f)
		{
			IWeapon* pWeapon = GetIWeapon();
			if (pWeapon != NULL)
			{
				pWeapon->StartFire();
			}
			m_alienBoss.GetMaterialControl().OnDrillHeadStartsFiring( m_drillHeadID );
		}
	}
	else
	{
		float newShootingTime = m_fireStatus.m_currentShotTime + frameTime;
		if (newShootingTime < m_fireStatus.m_totalShotTime)
		{
			m_fireStatus.m_currentShotTime = newShootingTime;
		}
		else
		{
			m_fireStatus.m_leftShots--;
			if (m_fireStatus.m_leftShots == 0)
			{
				StopFire();
			}
			else
			{
				m_fireStatus.m_currentShotTime = 0.0f;
				m_fireStatus.m_startFireDelayTimeOut = 0.0f;

				IWeapon* pWeapon = GetIWeapon();
				if (pWeapon != NULL)
				{
					pWeapon->StopFire();
				}
				m_alienBoss.GetMaterialControl().OnDrillHeadStopsFiring( m_drillHeadID );

				GotoState( eDrillHeadState_Fire );
			}
		}
	}
}

void CAlienBossDrillHead::RefreshWeaponTargetPosition()
{
	Vec3 realTargetPos = m_alienBoss.GetTargetInfo().m_location.t + Vec3Constants<float>::fVec3_OneZ;
	
	m_fireStatus.m_fireTarget = realTargetPos;

	if (m_fireStatus.m_accuracy < 1.0f)
	{
		IEntity* pWeaponEntity = gEnv->pEntitySystem->GetEntity( m_weaponId );
		const bool itHits = cry_frand() < m_fireStatus.m_accuracy;
		if ((pWeaponEntity != NULL) && !itHits)
		{
			// Copy&PasteTM from FireWeapon flow node (this weapon is fired as well through FG, so the interface is known to designers)

			// what this code does is: 
			// - in the plane perpendicular to the shooting vector, and located at the target, it builds a vector, centered in the target, and rotates it to point in a random direction, but always in the plane
			// - then it moves along that vector, a random distance (error distance)
			// - and that is the final to-fire position

			const float MAX_ERROR_LENGTH = 6.f;  // meters
			const float MIN_ERROR_ANGLE = 2.f; // degrees
			const float MAX_ERROR_ANGLE = 5.f; // degrees

			// error angle from weapon to target				
			const float errorAngle = MIN_ERROR_ANGLE + (MAX_ERROR_ANGLE-MIN_ERROR_ANGLE) * cry_frand();

			// 2d angle, in the plane normal to the vector from weapon to target.
			const float dirErrorAngle = cry_frand() * 360;

			// could be done with just 1 sqrt instead 2, but is not really worth it here.
			const Vec3 vecToTarget = pWeaponEntity->GetWorldPos() - realTargetPos;
			const Vec3 vecToTargetNorm = vecToTarget.GetNormalizedSafe();
			Vec3 dirError2D = vecToTargetNorm.GetOrthogonal();
			dirError2D = dirError2D.GetRotated( vecToTargetNorm, DEG2RAD(dirErrorAngle) );

			const float dist = vecToTarget.len();
			const float errorLen = std::min( dist * tanf( DEG2RAD(errorAngle) ), MAX_ERROR_LENGTH );

			m_fireStatus.m_fireTarget = realTargetPos + ( dirError2D * errorLen );

		}
	}
}

void CAlienBossDrillHead::OnDamaged( const HitInfo& lastHitInfo )
{
	m_fireStatus.Reset();

	GotoState( eDrillHeadState_IdleDamaged );

	m_alienBoss.OnDrillHeadDamaged( m_drillHeadID, lastHitInfo );
	m_alienBoss.GetMaterialControl().OnCoolDownEnd();
}

IWeapon* CAlienBossDrillHead::GetIWeapon() 
{
	IItem* pItem = g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem( m_weaponId );
	return (pItem != NULL) ? pItem->GetIWeapon() : NULL;
}

bool CAlienBossDrillHead::AttachWeapon( ICharacterInstance* pCharacterInstance, const int32 attachmentId, const Vec3& weaponOffset )
{
	IAttachment* pCharacterAttachment = (pCharacterInstance != NULL) ? pCharacterInstance->GetIAttachmentManager()->GetInterfaceByIndex( m_weaponAttachmentId ) : NULL;
	if (pCharacterAttachment != NULL)
	{
		CEntityAttachment* pEntityAttachment = new CEntityAttachment();
		pEntityAttachment->SetEntityId( m_weaponId );

		pCharacterAttachment->SetAttRelativeDefault( QuatT(IDENTITY, weaponOffset) );
		pCharacterAttachment->AddBinding( pEntityAttachment );

		return true;
	}

	return false;
}

IAttachment* CAlienBossDrillHead::GetIAttachment( const int32 attachmentId ) const
{
	ICharacterInstance* pCharacter = m_alienBoss.GetEntity()->GetCharacter( m_alienBoss.GetParams().m_geometry.m_slot );
	if (pCharacter != NULL)
	{
		return (attachmentId >= 0) ? pCharacter->GetIAttachmentManager()->GetInterfaceByIndex( (uint32)attachmentId ) : NULL;
	}

	return NULL;
}

Vec3 CAlienBossDrillHead::GetWeakSpotPosition() const
{
	IAttachment* pAttachment = GetIAttachment( m_weakSpotAttachmentId );
	if (pAttachment != NULL)
	{
		return pAttachment->GetAttWorldAbsolute().t;
	}
	
	if (m_weaponId != 0)
	{
		IEntity* pWeaponEntity = gEnv->pEntitySystem->GetEntity( m_weaponId );
		if (pWeaponEntity != NULL)
		{
			pWeaponEntity->GetWorldPos();
		}
	}

#if ALIEN_BOSS_DEBUG_ENABLED
	GameWarning("AlienBossDrillHead - Weak spot position not found, defaulting to entity position");
#endif

	return m_alienBoss.GetEntity()->GetWorldPos();
}

void CAlienBossDrillHead::AttachCoolDownFx()
{
	IAttachment* pAttachment = GetIAttachment( m_weakSpotAttachmentId );
	if (pAttachment != NULL)
	{
		CEffectAttachment* pEffectAttachment = new CEffectAttachment( m_pWeakSpotEffect, ZERO, ZERO, 1.0f );
		pAttachment->AddBinding( pEffectAttachment );
	}
}

void CAlienBossDrillHead::DetachCoolDownFx()
{
	IAttachment* pAttachment = GetIAttachment( m_weakSpotAttachmentId );
	if (pAttachment != NULL)
	{
		pAttachment->ClearBinding();
	}
}

#if ALIEN_BOSS_DEBUG_ENABLED

#include "GameConstantCVars.h"

void CAlienBossDrillHead::DebugDraw()
{
	if (GetGameConstCVar(g_SystemXDebug_HealthStatus) == 0)
		return;

	IEntity* pWeaponEntity = gEnv->pEntitySystem->GetEntity( m_weaponId );
	if (pWeaponEntity != NULL)
	{
		const Matrix34 weaponTM = pWeaponEntity->GetWorldTM();

		IRenderAuxGeom* pRenderAux = gEnv->pRenderer->GetIRenderAuxGeom();
		gEnv->pRenderer->GetIRenderAuxGeom()->DrawLine( weaponTM.GetTranslation(), Col_Red, weaponTM.GetTranslation() + (5.0f * weaponTM.GetColumn0()), Col_Red, 5.0f );
		gEnv->pRenderer->GetIRenderAuxGeom()->DrawLine( weaponTM.GetTranslation(), Col_Blue, weaponTM.GetTranslation() + (5.0f * weaponTM.GetColumn1()), Col_Blue, 5.0f );
		gEnv->pRenderer->GetIRenderAuxGeom()->DrawLine( weaponTM.GetTranslation(), Col_Yellow, weaponTM.GetTranslation() + (5.0f * weaponTM.GetColumn2()), Col_Yellow, 5.0f );
		gEnv->pRenderer->GetIRenderAuxGeom()->DrawSphere( weaponTM.GetTranslation(), 1.0f, Col_Green );

		const char* drillHeadName[eDrillHead_Count] = { "Left", "Right", "Upper" };
		const char* stateNames[eDrillHeadState_Count] = { "Idle", "Fire", "Damaged" };

		const char* fireModeName = (m_fireStatus.IsFiring()) ? m_alienBoss.GetParams().m_weaponConfig.m_fireModes[m_fireStatus.m_fireModeId].m_name.c_str() : "";
		const float tipGlow = m_alienBoss.GetMaterialControl().GetDrillHeadGlowAmount( m_drillHeadID );
		const float weakSpotGlow = m_alienBoss.GetMaterialControl().GetWeakSpotGlowAmount();
		
		gEnv->pRenderer->DrawLabel( weaponTM.GetTranslation(), 1.5f, "%s\nHealth %.2f - Max(%.2f)\nState: %s - %s\nTip-Glow: %.2f - WeakSpot-Glow: %.2f", 
			drillHeadName[m_drillHeadID], m_health.GetHealth(), m_health.GetHealthMax(), stateNames[GetMannequinState()], fireModeName, tipGlow, weakSpotGlow );
	}
}

#endif

