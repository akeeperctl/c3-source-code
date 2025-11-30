/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2012.
-------------------------------------------------------------------------

Description: Alien Boss Drill head, controls damage/destruction, weapon...

-------------------------------------------------------------------------
History:
- 05:07:2012: Created by Benito G.R.

*************************************************************************/

#ifndef _ALIEN_BOSS_DRILLHEAD_H_
#define _ALIEN_BOSS_DRILLHEAD_H_

#include "BodyDefinitions.h"
#include "AlienBoss_MannequinActions.h"
#include "Health.h"

#include <IWeapon.h>

#include "Audio/GameAudio.h"

struct IAttachment;
struct HitInfo;
class CAlienBoss;

struct SWeakspotAutoAimTarget
{
	SWeakspotAutoAimTarget();
	~SWeakspotAutoAimTarget();

	void Attach( IAttachment* pAttachment );
	
	void Enable( const float scale );
	void Disable();

	void FullSerialize( TSerialize ser );

private:

	void Init();
	IEntity* GetEntity();

	EntityId m_entityId;
	bool     m_registeredAsTarget;
};

//////////////////////////////////////////////////////////////////////////

class CAlienBossDrillHead : public IWeaponFiringLocator
{
	struct SFireStatus
	{
		SFireStatus()
		{
			Reset();
		}

		void Reset()
		{
			m_fireModeId = SAlienBossWeaponConfig::MaxFireModes;

			m_startFireDelayTimeOut = 0.0f;
			m_leftFireTime = 0.0f;

			m_totalShotTime = 0.0f;
			m_currentShotTime = 0.0f;
			m_leftShots = 0;
			
			m_accuracy = 1.0f;
			
			m_fireTarget = ZERO;
		}

		const bool IsFiring() const { return (m_fireModeId < SAlienBossWeaponConfig::MaxFireModes); }
		const bool CanFire () const { return !IsFiring(); }

		uint32 m_fireModeId;
		uint32 m_fireModeType;
		
		// Rapid shots
		float  m_startFireDelayTimeOut;
		float  m_leftFireTime;

		// Charged shots
		float  m_totalShotTime;
		float  m_currentShotTime;
		uint32 m_leftShots;

		float  m_accuracy;

		Vec3	 m_fireTarget;
	};

public:

	CAlienBossDrillHead( CAlienBoss& alienBoss, const EAlienBossDrillHead drillHeadID );
	virtual ~CAlienBossDrillHead();

	void	Init( ICharacterInstance* pAlienBossInstance, const char* configTable );
	void  Reset( );

	bool OnHit( const HitInfo& hitInfo );
	void OnNextStageStart();
	void OnCoolDownStart();
	void OnCoolDownEnd();

	void StartMannequinActions();
	void StopMannequinActions();

	void Update( const float frameTime );

	void Fire ( const SAlienBossFireCommand& fireCommand );
	void StopFire( );
	void ForceStop( );

	EAlienBossDrillHeadMannequinState GetMannequinState( ) const;

	void FullSerialize( TSerialize ser );
	void PostSerialize();

	// IWeaponFiringLocator
	virtual bool GetProbableHit(EntityId weaponId, const IFireMode* pFireMode, Vec3& hit);
	virtual bool GetFiringPos(EntityId weaponId, const IFireMode* pFireMode, Vec3& pos);
	virtual bool GetFiringDir(EntityId weaponId, const IFireMode* pFireMode, Vec3& dir, const Vec3& probableHit, const Vec3& firingPos);
	virtual bool GetActualWeaponDir(EntityId weaponId, const IFireMode* pFireMode, Vec3& dir, const Vec3& probableHit, const Vec3& firingPos);
	virtual bool GetFiringVelocity(EntityId weaponId, const IFireMode* pFireMode, Vec3& vel, const Vec3& firingDir);
	virtual void WeaponReleased();
	// ~IWeaponFiringLocator

	bool IsDamaged() const { return (m_health.GetHealthAsRoundedPercentage() == 0); };
	bool IsCoolingDown() const  { return (m_coolingDown && (m_coolingDownTime > 0.5f)); };
	bool IsFiring() const { return m_fireStatus.IsFiring(); } 

#if ALIEN_BOSS_DEBUG_ENABLED
	void DebugDraw( );
#endif

private:

	void UpdateRapidFire ( const float frameTime );
	void UpdateChargedShots ( const float frameTime );

	void RefreshWeaponTargetPosition();
	
	void OnDamaged( const HitInfo& lastHitInfo );

	void GotoState( const EAlienBossDrillHeadMannequinState state );
	IWeapon* GetIWeapon();
	
	bool AttachWeapon( ICharacterInstance* pCharacterInstance, const int32 attachmentId, const Vec3& weaponOffset );
	IAttachment* GetIAttachment( const int32 attachmentId ) const;
	Vec3 GetWeakSpotPosition( ) const;

	void AttachCoolDownFx();
	void DetachCoolDownFx();

	CAlienBoss& m_alienBoss;

	EAlienBossDrillHead m_drillHeadID;

	_smart_ptr<CAlienBossDrillHeadAction> m_pStateAction;
	_smart_ptr<IParticleEffect>	m_pWeakSpotEffect;

	CHealth			m_health;
	SFireStatus m_fireStatus;

	TBodyDamageProfileId        m_damageProfileId;

	enum EAudioSignalTypes
	{
		AST_WeakSpot_Open = 0,
		AST_WeakSpot_Close,
		AST_WeakSpot_2DHitFeedback,
		AST_Count
	};

	TAudioSignalID m_audioSignalIDs[AST_Count];

	EntityId	m_weaponId;
	int32			m_weakSpotAttachmentId;
	int32     m_weakSpotAutoAimAttachmentId;
	int32			m_weaponAttachmentId;

	SWeakspotAutoAimTarget m_autoAimTarget;

	Vec3			m_weaponOffset;

	float			m_coolingDownTime;
	bool			m_coolingDown;
};

#endif