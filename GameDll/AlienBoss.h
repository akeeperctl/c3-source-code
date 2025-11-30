/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2012.
-------------------------------------------------------------------------

Description: Crysis3 Alien final boss implementation

-------------------------------------------------------------------------
History:
- 29:06:2012: Created by Benito G.R.

*************************************************************************/

#pragma once

#ifndef _ALIEN_BOSS_H_
#define _ALIEN_BOSS_H_

#include <IGameObject.h>

#include "State.h"
#include "AlienBoss_Defs.h"
#include "BodyDefinitions.h"
#include "Health.h"
#include "PlayerControl/PlayerEnslavement.h"
#include "Effects/GameEffects/PlayerMindGameBeamEffect.h"

#include "EntityUtility/EntityEffects.h"

#include "Audio/GameAudio.h"

//////////////////////////////////////////////////////////////////////////
/// HFSM defines

struct HitInfo;
class CAlienBossDrillHead;

enum EAlienBossStates
{
	eAlienBossState_Behavior = STATE_FIRST,
};

enum EAlienBossBehaviorEvent
{
	STATE_EVENT_ALIENBOSS_HIT = STATE_EVENT_CUSTOM,
	STATE_EVENT_ALIENBOSS_ENABLE,
	STATE_EVENT_ALIENBOSS_DISABLE,
	STATE_EVENT_ALIENBOSS_SEQUENCE_TO_COMBAT,
	STATE_EVENT_ALIENBOSS_START_COMBAT,
	STATE_EVENT_ALIENBOSS_UPDATE,
	STATE_EVENT_ALIENBOSS_PING,
	STATE_EVENT_ALIENBOSS_STOMP,
	STATE_EVENT_ALIENBOSS_SWEEP,
	STATE_EVENT_ALIENBOSS_TAUNT,
	STATE_EVENT_ALIENBOSS_TAUNT_DONE,
	STATE_EVENT_ALIENBOSS_COOLDOWN,
	STATE_EVENT_ALIENBOSS_DRILLHEAD_FIRE,
	STATE_EVENT_ALIENBOSS_DRILLHEAD_DAMAGED,
	STATE_EVENT_ALIENBOSS_DAMAGE_REACTION,
	STATE_EVENT_ALIENBOSS_DAMAGE_REACTION_DONE,
	STATE_EVENT_ALIENBOSS_PLAYERFIGHT_PREPARE,
	STATE_EVENT_ALIENBOSS_PLAYERFIGHT_STARTS,
	STATE_EVENT_ALIENBOSS_PLAYERFIGHT_PROGRESS_UPDATE,
	STATE_EVENT_ALIENBOSS_PLAYERFIGHT_SUCCEEDED,
	STATE_EVENT_ALIENBOSS_PLAYERFIGHT_FAILED,
	STATE_EVENT_ALIENBOSS_RETURN_TO_COMBAT
};

struct SAlienBossStateEventHit
	: public SStateEvent
{
	SAlienBossStateEventHit( const HitInfo* pHit )
		: SStateEvent( STATE_EVENT_ALIENBOSS_HIT )
	{
		CRY_ASSERT( pHit );
		AddData( pHit );
	}

	const HitInfo* GetHit() const { return static_cast< const HitInfo* >( GetData( 0 ).GetPtr() ); }
};

struct SAlienBossStateEventUpdate
	: public SStateEvent
{
	SAlienBossStateEventUpdate( const float frameTime )
		: SStateEvent( STATE_EVENT_ALIENBOSS_UPDATE )
	{
		AddData( frameTime );
	}

	const float GetFrameTime() const { return GetData( 0 ).GetFloat(); }
};

struct SAlienBossStateEventDrillHeadFire
	: public SStateEvent
{
	SAlienBossStateEventDrillHeadFire( const EAlienBossDrillHead drillHead, const SAlienBossFireCommand* pFireCommand )
		: SStateEvent( STATE_EVENT_ALIENBOSS_DRILLHEAD_FIRE )
	{
		CRY_ASSERT( drillHead < eDrillHead_Count );
		AddData( (int)drillHead );

		CRY_ASSERT(pFireCommand);
		AddData( pFireCommand );
	}

	const EAlienBossDrillHead GetDrillHeadID( ) const { return static_cast<EAlienBossDrillHead>(GetData(0).GetInt()); }
	const SAlienBossFireCommand& GetFireCommand( ) const { return *static_cast<const SAlienBossFireCommand*>(GetData(1).GetPtr()); }
};

struct SAlienBossStateEventDrillHead
	: public SStateEvent
{
	SAlienBossStateEventDrillHead( const EAlienBossDrillHead drillHead, const EAlienBossBehaviorEvent type )
		: SStateEvent( type )
	{
		CRY_ASSERT( drillHead < eDrillHead_Count );
		AddData( (int)drillHead );
	}

	const EAlienBossDrillHead GetDrillHeadID( ) const { return static_cast<EAlienBossDrillHead>(GetData(0).GetInt()); }
};

struct SAlienBossStateEventPlayerFightUpdate
	: public SStateEvent
{
	SAlienBossStateEventPlayerFightUpdate( const float progress )
		: SStateEvent( STATE_EVENT_ALIENBOSS_PLAYERFIGHT_PROGRESS_UPDATE )
	{
		AddData( progress );
	}

	const float GetProgress() const { return GetData( 0 ).GetFloat(); }
};

struct SAlienBossStateEventIntroSequence
	: public SStateEvent
{
	SAlienBossStateEventIntroSequence( const bool quickStart )
		: SStateEvent( STATE_EVENT_ALIENBOSS_SEQUENCE_TO_COMBAT )
	{
		const bool doQuickStart = gEnv->IsEditor() ? quickStart : false;
		AddData( doQuickStart );
	}

	const bool SkipIntro() const { return GetData( 0 ).GetBool(); }
};

struct SAlienBossStateEventCoolDown
	: public SStateEvent
{
	SAlienBossStateEventCoolDown( const bool enable )
		: SStateEvent( STATE_EVENT_ALIENBOSS_COOLDOWN )
	{
		AddData( enable );
	}

	const bool Enable() const { return GetData( 0 ).GetBool(); }
};

struct SAlienBossStateEventStomp
	: public SStateEvent
{
	SAlienBossStateEventStomp( const bool outerRingStomp )
		: SStateEvent( STATE_EVENT_ALIENBOSS_STOMP )
	{
		AddData( outerRingStomp );
	}

	const bool OuterRing() const { return GetData( 0 ).GetBool(); }
};

//////////////////////////////////////////////////////////////////////////
/// Ping effect
class CAlienBossPingEffect
{
	struct SWaveParams
	{
		SWaveParams()
			: m_radius(15.0f)
			, m_pressure(2000.0f)
			, m_time(1.0f)
			, m_tick(0.25f)
			, m_speed(30.0f)
		{

		}

		float m_radius;
		float m_pressure;
		float m_time;
		float m_tick;
		float m_speed;
	};

	struct SWaveEffect
	{
		SWaveEffect()
			: m_effectScale(1.0f)
		{

		}

		_smart_ptr<IParticleEffect> m_pParticleEffect;
		string	m_effectAttachment;
		float		m_effectScale;
	};

public:
	CAlienBossPingEffect()
		: m_waveStartPosition(ZERO)
		, m_waveDirection(FORWARD_DIRECTION)
		, m_currentWaveTime(0.0f)
		, m_nextWaveTickTimeOut(0.0f)
		, m_active(false)
	{

	}

	void LoadFromXml( const XmlNodeRef rootNode );
	void Ping( const EntityId alienBossId, ICharacterInstance* pCharacter, const Vec3& position, const Vec3& focusDirection );
	void Update( const EntityId alienBossId, const float frameTime );

private:
	
	void GenerateExplosionWave( const EntityId alienBossId );

	SWaveParams m_waveParams;
	SWaveEffect m_waveEffect;

	Vec3  m_waveStartPosition;
	Vec3  m_waveDirection;
	float m_currentWaveTime;
	float m_nextWaveTickTimeOut;

	bool	m_active;
};

//////////////////////////////////////////////////////////////////////////
/// Material control

class CAlienBossMaterialAndLightControl
{
	struct LightInfo
	{
		string m_attachmentName;
		float  m_minRadius;
		float  m_maxRadius;
	};

	struct SWeakSpotParams
	{
		SWeakSpotParams()
			: m_baseGlow(0.0f)
			, m_minGlowExposed(1.5f)
			, m_maxGlowExposed(4.0f)
			, m_hitIncrease(0.2f)
			, m_decay(1.0f)
		{

		}

		float m_baseGlow;
		float m_minGlowExposed;
		float m_maxGlowExposed;
		float m_hitIncrease;
		float m_decay;
	};

	struct SDrillHeadParams
	{
		SDrillHeadParams()
			: m_baseGlow(0.0f)
			, m_maxGlow(4.0f)
			, m_increaseSpeed(2.0f)
			, m_decaySpeed(2.0f)
		{
			m_secondaryLights.reserve(4);
		}

		float m_baseGlow;
		float m_maxGlow;
		float m_increaseSpeed;
		float m_decaySpeed;

		LightInfo m_weaponLightInfo[eDrillHead_Count];
		
		std::vector<LightInfo> m_secondaryLights;
	};

	struct SElementStatus
	{
		SElementStatus()
			: m_active(false)
			, m_currentGlow(0.0f)
			, m_targetGlow(0.0f)
		{

		}

		float m_currentGlow;
		float m_targetGlow;

		bool  m_active;
	};

public:
	
	void LoadFromXml( const XmlNodeRef rootNode );
	
	void PrepareResources( ICharacterInstance* pCharacterInstance );
	void FlushResources( ICharacterInstance* pCharacterInstance );

	void OnDrillHeadStartsFiring( const EAlienBossDrillHead drillHeadID );
	void OnDrillHeadStopsFiring( const EAlienBossDrillHead drillHeadID );
	
	void OnCoolDownStart();
	void OnCoolDownEnd();
	void OnHit();

	void EnableSecondaryLights( ICharacterInstance* pCharacterInstance, const bool enable );

	void Update( ICharacterInstance* pCharacterInstance, const float frameTime );

#if ALIEN_BOSS_DEBUG_ENABLED
	float GetWeakSpotGlowAmount() const { return m_weakSpotStatus.m_currentGlow; };
	float GetDrillHeadGlowAmount( const EAlienBossDrillHead drillHeadID ) const { return m_drillHeadStatus[drillHeadID].m_currentGlow; };
#endif

private:

	void ResetLights( ICharacterInstance* pCharacterInstance );
	ILightSource* GetLightFromAttachment( IAttachmentManager *pAttachmentManager, const char* attachmentName ) const;

	SDrillHeadParams m_drillHeadParams;
	SWeakSpotParams  m_weakSpotParams;

	SElementStatus  m_drillHeadStatus[eDrillHead_Count];
	SElementStatus  m_weakSpotStatus;

	_smart_ptr<IMaterial>	m_pDrillHeadTips[eDrillHead_Count];
	_smart_ptr<IMaterial> m_pWeakSpot;
};

//////////////////////////////////////////////////////////////////////////
/// Light attachments

class CAlienBossLightParams
{
public:

	struct LightInfo
	{
		LightInfo()
			: m_diffuseColor(1.0f, 0.0f, 0.0f)
			, m_diffuseMultiplier(1.0f)
			, m_specularMultiplier(1.0f)
			, m_hdrDynamic(1.0f)
			, m_radius(1.0f)
		{

		}

		string m_attachment;
		Vec3   m_diffuseColor;
		float  m_diffuseMultiplier;
		float  m_specularMultiplier;
		float  m_hdrDynamic;
		float  m_radius;
	};


	void LoadFromXml( const XmlNodeRef rootNode );
	
	uint32  GetLightCount() const { return (uint32)m_lightAttachments.size(); }
	const LightInfo& GetLightInfo( const uint32 lightIdx ) const { CRY_ASSERT(lightIdx < GetLightCount()); return m_lightAttachments[lightIdx]; }

private:

	typedef std::vector<LightInfo> TLightAttachments;

	TLightAttachments m_lightAttachments;
};

struct SAlienBossPlayerLookAtReference
{
	SAlienBossPlayerLookAtReference()
		: m_entityId(0)
	{
		Init();
	}

	~SAlienBossPlayerLookAtReference()
	{
		Destroy();
	}

	EntityId GetLookAtId() const { return m_entityId; }

	void AttachToCharacter(ICharacterInstance* pCharacterInstance)
	{
		// Attach look at reference for player during button mashing sequence
		if(pCharacterInstance != NULL)
		{
			IAttachment* pAttachment = pCharacterInstance->GetIAttachmentManager()->GetInterfaceByName( "player_lookatreference" );
			if(pAttachment != NULL)
			{
				CEntityAttachment* pEntityAttachment = new CEntityAttachment();
				pEntityAttachment->SetEntityId( GetLookAtId() );

				pAttachment->AddBinding( pEntityAttachment );
			}
		}
	}

	void PreSerialize()
	{
		Destroy();
	}

	void PostSerialize()
	{
		Init();
	}

private:

	void Init()
	{
		CRY_ASSERT(m_entityId == 0);

		//Spawn entity and attach it
		SEntitySpawnParams spawnParams;
		spawnParams.pClass = gEnv->pEntitySystem->GetClassRegistry()->GetDefaultClass();
		spawnParams.sName = "AlienBoss_DummyLookAt";
		spawnParams.nFlags = ENTITY_FLAG_NO_PROXIMITY | ENTITY_FLAG_CLIENT_ONLY | ENTITY_FLAG_NO_SAVE;

		if (IEntity *pEntity = gEnv->pEntitySystem->SpawnEntity(spawnParams))
		{
			m_entityId = pEntity->GetId();
		}
	}

	void Destroy()
	{
		if(m_entityId)
		{
			gEnv->pEntitySystem->RemoveEntity(m_entityId);
			m_entityId = 0;
		}
	}

	EntityId m_entityId;
};

//////////////////////////////////////////////////////////////////////////
/// Alien Boss

class IActionController;
struct SAnimationContext;

class CAlienBossDrillHead;

class CAlienBoss : public CGameObjectExtensionHelper<CAlienBoss, IGameObjectExtension>
{

	struct SHitReactionGateTrigger
	{
	private:

		//Order from greater to smaller
		struct compareHealthGates
		{
			bool operator() (const int& lhs, const int& rhs) const
			{
				return (lhs > rhs);
			}

		};

	public:

		SHitReactionGateTrigger()
			: m_currentGate(0)
			, m_damageThreshold(1000)
		{

		}

		void Reset()
		{
			m_currentGate = 0;
		}

		void LoadFromXml( const XmlNodeRef& xmlNode );
		bool EvaluateHitReactionGate( const int previousHealthPercent, const int currentHealthPercent, const float totalDamage );

	private:

		std::vector<int> m_healthGates;
		uint32 m_currentGate;

		float    m_damageThreshold;
	};

public:
	
	enum EFlags
	{
		eFlag_InCombat = BIT(0),
		eFlag_CanBeDamaged = BIT(1),
		eFlag_CoolingDown = BIT(2),
		eFlag_WaitingForPlayerFight = BIT(3)
	};

	struct SLocalPlayerInfo
	{
		SLocalPlayerInfo()
			: m_location(IDENTITY, ZERO)
			, m_angleDeviation(0.0f)
			, m_entityId(0)
		{

		}

		void Update( const Matrix34& alienBossWorldTM );

		QuatT			m_location;
		float			m_angleDeviation;	// Radians (-/+PI range)

		EntityId	m_entityId;

	private:
		void Init();
	};

	struct SParams
	{
		struct SGeometry
		{
			SGeometry()
				: m_slot(0)
			{

			}

			string	m_modelPath;
			int			m_slot;
		};

		struct SMannequin
		{
			string m_adb;
			string m_controllerDef;
			string m_context;
		};

		void LoadFromFile( const XmlNodeRef rootNode );

		SGeometry	m_geometry;
		SMannequin m_mannequin;
		SAlienBossMovementConfig m_movement;
		SAlienBossWeaponConfig m_weaponConfig;
	};

	struct SCoolDownInfo
	{
		enum 
		{
			CoolDownMin = 0,
			CoolDownMax,
		};

		SCoolDownInfo()
		{
			m_coolDownRanges[0] = 5.0f;
			m_coolDownRanges[1] = 8.0f;
			m_pauseDuration = 10.0f;
		}
		float					m_coolDownRanges[2];
		float					m_pauseDuration;
	};

	CAlienBoss();
	virtual ~CAlienBoss();

	// IGameObjectExtension
	virtual bool Init( IGameObject * pGameObject );
	virtual void InitClient( int channelId ) {};
	virtual void PostInit( IGameObject * pGameObject );
	virtual void PostInitClient( int channelId ) {};
	virtual bool ReloadExtension( IGameObject * pGameObject, const SEntitySpawnParams &params );
	virtual void PostReloadExtension( IGameObject * pGameObject, const SEntitySpawnParams &params ) {}
	virtual bool GetEntityPoolSignature( TSerialize signature );
	virtual void Release();
	virtual void FullSerialize( TSerialize ser );
	virtual bool NetSerialize( TSerialize ser, EEntityAspects aspect, uint8 profile, int flags ) { return false; };
	virtual void PostSerialize();
	virtual void SerializeSpawnInfo( TSerialize ser ) {}
	virtual ISerializableInfoPtr GetSpawnInfo() {return 0;}
	virtual void Update( SEntityUpdateContext& ctx, int slot );
	virtual void HandleEvent( const SGameObjectEvent& gameObjectEvent );
	virtual void ProcessEvent( SEntityEvent& entityEvent );
	virtual void SetChannelId( uint16 id ) {};
	virtual void SetAuthority( bool auth ) {};
	virtual void PostUpdate( float frameTime ) { CRY_ASSERT(false); }
	virtual void PostRemoteSpawn() {};
	virtual void GetMemoryUsage( ICrySizer *pSizer ) const;
	// ~IGameObjectExtension

	// IEntityEvent
	virtual IComponent::ComponentEventPriority GetEventPriority(const int eventID) const;
	// ~IEntityEvent

	//////////////////////////////////////////////////////////////////////////
	// Scriptbind 
	void OnHit( const HitInfo& hitInfo );

#if defined(SONY_ANTI_TAMPER_ENABLED)
	unsigned int dwResult; 
	unsigned int dwFailedValue;
#endif

	//////////////////////////////////////////////////////////////////////////
	// Events
	void OnDrillHeadDamaged( const EAlienBossDrillHead drillHeadID, const HitInfo& lastHitInfo );
	void OnPing( const Vec3& position );
	void OnStomp( const Vec3& position );
	void OnSweep( );
	void OnSweepTick( const Vec3& position ); 
	void OnStartCombatSequenceDone( );
	void OnNextStageBegins();
	void OnTauntDone();
	void OnHitReactionDone();
	void OnPlayerWinsFight();
	
	//////////////////////////////////////////////////////////////////////////
	/// Misc
	void SetFlag( const EFlags flag ) { m_flags.AddFlags( flag ); }
	void ClearFlag( const EFlags flag ) { m_flags.ClearFlags( flag ); }
	bool IsFlagSet( const EFlags flag ) const { return m_flags.AreAllFlagsActive( flag ); }

	void UpdateFightStage( const EAlienBossStages newStage );

	void StateMachineHandleEventBehaviorSafe( const SStateEvent& event );

	void EnslavePlayer(const bool enslave);

	void EnablePlayerHandsSappingEnergyLinkEffect(const bool enableFlag);
	void EnablePlayerHandsDischargeEnergyLinkEffect(const bool enableFlag);
	void EnablePlayerTractorBeamLinkEffect(const bool enableFlag);

#if ALIEN_BOSS_DEBUG_ENABLED
	void DebugDraw();
#endif

	//////////////////////////////////////////////////////////////////////////
	// Accessors
	const SLocalPlayerInfo& GetTargetInfo() const { return m_localPlayerInfo; }
	const SParams& GetParams() const { return m_params; }

	IActionController* GetActionController() { return m_pActionController; };
	const IActionController* GetActionController() const { return m_pActionController; }

	CAlienBossMaterialAndLightControl& GetMaterialControl() { return m_materialControl; }

	CAlienBossDrillHead& GetDrillHead( const EAlienBossDrillHead drillHead ) 
	{
		assert(drillHead < eDrillHead_Count);

		return *m_pDrillHeads[drillHead];
	}
	const CAlienBossDrillHead& GetDrillHead( const EAlienBossDrillHead drillHead ) const 
	{
		assert(drillHead < eDrillHead_Count);

		return *m_pDrillHeads[drillHead];
	}

	EntityId GetPlayerReferenceLookAtId() const { return m_lookAtPlayerReference.GetLookAtId(); }

	float GetHealth() const { return m_health.GetHealth(); }	

	ICharacterInstance* GetCharacterInstance()
	{
		return GetEntity()->GetCharacter( m_params.m_geometry.m_slot );
	}

	const ICharacterInstance* GetCharacterInstance() const
	{
		return GetEntity()->GetCharacter( m_params.m_geometry.m_slot );
	}

private:

	void SetupAlienBoss();
	void InitEffects();
	void DoFeedbackHit2DSounds( const HitInfo& hitInfo );

	void TriggerDrillHeadDestructionEvent( const EAlienBossDrillHead drillHeadID, const HitInfo& lastHitInfo );
	void TriggerPlayerFightDestructionEvent( const uint32 stage );

	DECLARE_STATE_MACHINE( CAlienBoss, Behavior );

	SParams						m_params;
	SLocalPlayerInfo	m_localPlayerInfo;

	SAlienBossPlayerLookAtReference m_lookAtPlayerReference;

	CAlienBossPingEffect m_pingEffect;
	CAlienBossMaterialAndLightControl m_materialControl;

	CAlienBossLightParams m_lightParams;
	EntityEffects::CEffectsController m_effectsController;

	IActionController* m_pActionController;
	SAnimationContext* m_pAnimationContext;

	CAlienBossDrillHead* m_pDrillHeads[eDrillHead_Count]; 

	TBodyDamageProfileId        m_damageProfileId;
	CBodyDestrutibilityInstance m_destructibilityInstance;

	SHitReactionGateTrigger m_hitReactionGateTrigger;

	TAudioSignalID m_2dHitFeebackShell;
	TAudioSignalID m_2dHitFeedbackElectronics;
	TAudioSignalID m_2dHitFeedbackNoDamage;

	CHealth	m_health;

	EAlienBossStages						m_fightStage;
	CCryFlags<uint32> m_flags;

	bool	m_stateMachineReleased;

	// Helper class for handling the synchronization of animation and movement 
	// on the player during the button mashing sequence.
	CPlayerEnslavementForButtonMashing m_playerEnslavement;

	// A beaming effect that is rendered between the player's hands and the
	// System-X during the Mind-game (currently used to render the sapping of
	// energy by the player).
	CPlayerMindGameBeamEffect m_playerMindGameHandsSappingBeamEffect;

	// A beaming effect that is rendered between the player's hands and the
	// System-X during the Mind-game (currently used to render the energy discharge).
	CPlayerMindGameBeamEffect m_playerMindGameHandsDischargeBeamEffect;

	// A beaming effect that is rendered between the player's waist and the
	// System-X during the Mind-game (currently used to render the tractor beam).
	CPlayerMindGameBeamEffect m_playerMindGameTractorBeamEffect;
};

#endif //_ALIEN_BOSS_H_