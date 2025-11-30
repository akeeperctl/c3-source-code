#include "StdAfx.h"
#include "AlienBattery.h"

#include "WeaponSystem.h"
#include "AmmoParams.h"
#include "SShootHelper.h"

#include "Actor.h"
#include "TacticalManager.h"

#include "Effects/GameEffects/HudInterferenceGameEffect.h"

#define ALIEN_BATTERY_MODEL_SLOT						0
#define ALIEN_BATTERY_FX_IDLE_SLOT					1
#define ALIEN_BATTERY_FX_ACTIVE_SLOT				2

#define ALIEN_BATTERY_UPDATE_LOGIC_SLOT	0
#define ALIEN_BATTERY_UPDATE_MATERIAL_SLOT 1
#define ALIEN_BATTERY_UPDATE_ENERGY_TICK		0.25f

#define ALIEN_BATTERY_INTERFERENCE					0.3f

CAlienBattery::ScriptProperties::ScriptProperties( const IEntity &entity )
	: suitEffectRegenRate(0.0f)
	, suitEffectRange(5.0f)
	, explosionDamage(100.0f)
	, physicsMass(0.0f)
	, physicsRigidBody(true)
	, physicsPusable(true)
	, suitSuperchages(false)
	, suitSuperchargeTime(10.0f)
	, glowInactive(5.0f)
	, glowActive(10.0f)
	, glowDisabled(1.0f)
	, materialControlEnabled(false)
{
	IScriptTable* pScript = entity.GetScriptTable();
	if (pScript != NULL)
	{
		SmartScriptTable propertiesTable;
		if (pScript->GetValue("Properties", propertiesTable))
		{
			const char* szModel = NULL;
			propertiesTable->GetValue("object_Model", szModel);
			
			model = (szModel != NULL) ? szModel : "";
		
			SmartScriptTable suitEffectsTable;
			if (propertiesTable->GetValue("SuitEffects", suitEffectsTable))
			{
				suitEffectsTable->GetValue("fEnergyRegenRate", suitEffectRegenRate);
				suitEffectsTable->GetValue("fRange", suitEffectRange);

				suitEffectsTable->GetValue("bSuitSupercharge", suitSuperchages);

				suitEffectsTable->GetValue("fSuitSuperchargeTime", suitSuperchargeTime);
			}
		
			SmartScriptTable vulnerabilityTable;
			if (propertiesTable->GetValue("Vulnerability", vulnerabilityTable))
			{
				const char* szExplosiveClass = NULL;
				vulnerabilityTable->GetValue("ExplosiveClass", szExplosiveClass);
				vulnerabilityTable->GetValue("ExplosiveDamage", explosionDamage);

				const char* szNonChargedDestroyEffect = NULL;
				vulnerabilityTable->GetValue("NonChargedDetroyEffect", szNonChargedDestroyEffect);

				explosiveClass = szExplosiveClass ? szExplosiveClass : "";
				nonChargedDestroyEffect = szNonChargedDestroyEffect ? szNonChargedDestroyEffect : "";
			}

			SmartScriptTable physicsTable;
			if (propertiesTable->GetValue("Physics", physicsTable))
			{
				physicsTable->GetValue("bRigidBody", physicsRigidBody);
				physicsTable->GetValue("bPushableByPlayers", physicsPusable);
				physicsTable->GetValue("fMass", physicsMass);
			}

			SmartScriptTable materialTable;
			if (propertiesTable->GetValue("MaterialControl", materialTable))
			{
				const char* szSubMaterial = NULL;
				materialTable->GetValue("SubMaterial", szSubMaterial);

				subMaterial = (szSubMaterial != NULL) ? szSubMaterial : "";

				materialTable->GetValue("fGlowInactive", glowInactive);
				materialTable->GetValue("fGlowActive", glowActive);
				materialTable->GetValue("fGlowDisabled", glowDisabled);
				materialTable->GetValue("bEnabled", materialControlEnabled);
			}

			SmartScriptTable fxControlTable;
			if (propertiesTable->GetValue("FXControl", fxControlTable))
			{
				const char* szIdle = NULL;
				fxControlTable->GetValue("Idle", szIdle);
				fxControlIdle = (szIdle != NULL) ? szIdle : "";

				const char* szActive = NULL;
				fxControlTable->GetValue("Active", szActive);
				fxControlActive = (szActive != NULL) ? szActive : "";
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////

void CAlienBattery::MaterialControl::SetUpFromScriptProperties( IMaterial* pBaseMaterial, const CAlienBattery::ScriptProperties& properties )
{
	m_pMaterial = pBaseMaterial;

	if (properties.subMaterial.empty() == false)
	{
		const int baseSubMaterialCount = pBaseMaterial->GetSubMtlCount();
		for (int i = 0; i < baseSubMaterialCount; ++i)
		{
			IMaterial* pSubMaterial = pBaseMaterial->GetSubMtl( i );
			if ((pSubMaterial != NULL) && (stricmp(pSubMaterial->GetName(), properties.subMaterial.c_str()) == 0))
			{
				m_pMaterial = pSubMaterial;
				break;
			}
		}
	}

	m_glowInactive = properties.glowInactive;
	m_glowActive   = properties.glowActive;
	m_glowDisabled = properties.glowDisabled;

	m_glowCurrent  = m_glowInactive;
	m_glowTarget   = m_glowInactive;

	if (m_pMaterial != NULL)
	{
		m_pMaterial->SetGetMaterialParamFloat( "glow", m_glowCurrent, false );
	}
}

void CAlienBattery::MaterialControl::Reset()
{
	m_glowCurrent  = m_glowInactive;
	m_glowTarget   = m_glowInactive;

	if (m_pMaterial != NULL)
	{
		m_pMaterial->SetGetMaterialParamFloat( "glow", m_glowCurrent, false );
	}
}

bool CAlienBattery::MaterialControl::Update( const float frameTime )
{
	if (m_needsUdpate)
	{
		float newGlow = (float)__fsel( (m_glowCurrent - m_glowTarget), 
			max(m_glowCurrent - (7.5f * frameTime), m_glowTarget), 
			min(m_glowCurrent + (7.5f * frameTime), m_glowTarget));

		m_needsUdpate = (newGlow != m_glowTarget);
		m_glowCurrent = newGlow;

		if (m_pMaterial != NULL)
		{
			m_pMaterial->SetGetMaterialParamFloat( "glow", newGlow, false );
		}
	}

	return m_needsUdpate;
}

//////////////////////////////////////////////////////////////////////////
namespace AB
{
	void RegisterEvents( IGameObjectExtension& goExt, IGameObject& gameObject )
	{
		const int eventID = eGFE_ScriptEvent;
		gameObject.UnRegisterExtForEvents( &goExt, NULL, 0 );
		gameObject.RegisterExtForEvents( &goExt, &eventID, 1 );
	}
}

//////////////////////////////////////////////////////////////////////////

CAlienBattery::CAlienBattery()
	: m_interferenceEnabled(false)
	, m_postSerializeDisabled(false)
{
}

CAlienBattery::~CAlienBattery()
{
	DisableInterference();
}

bool CAlienBattery::Init( IGameObject * pGameObject )
{
	SetGameObject(pGameObject);

	g_pGame->GetTacticalManager()->AddEntity(GetEntityId(), CTacticalManager::eTacticalEntity_AlienBattery);
	return true;
}

void CAlienBattery::PostInit( IGameObject * pGameObject )
{
	AB::RegisterEvents( *this, *pGameObject );

	SetupBattery( ScriptProperties(*GetEntity()) );
}

bool CAlienBattery::ReloadExtension( IGameObject * pGameObject, const SEntitySpawnParams &params )
{
	ResetGameObject();

	AB::RegisterEvents( *this, *pGameObject );

	g_pGame->GetTacticalManager()->RemoveEntity(params.prevId, CTacticalManager::eTacticalEntity_AlienBattery);
	g_pGame->GetTacticalManager()->AddEntity(GetEntityId(), CTacticalManager::eTacticalEntity_AlienBattery);

	CRY_ASSERT_MESSAGE(false, "CAlienBattery::ReloadExtension not implemented");

	return false;
}

bool CAlienBattery::GetEntityPoolSignature( TSerialize signature )
{
	CRY_ASSERT_MESSAGE(false, "CAlienBattery::GetEntityPoolSignature not implemented");

	return true;
}

void CAlienBattery::Release()
{
	delete this;
}

void CAlienBattery::FullSerialize( TSerialize serializer )
{
	m_postSerializeDisabled = m_runTimeData.IsFlagSet(RunTimeData::eFlag_Disabled);
	
	serializer.Value("stateFlags", m_runTimeData.flags);
}

void CAlienBattery::PostSerialize()
{
	const bool restoreEnabled = m_postSerializeDisabled && !m_runTimeData.IsFlagSet(RunTimeData::eFlag_Disabled);
	if(restoreEnabled)
	{
		GetEntity()->Hide( false );

		if(m_pIdleEffect != NULL)
		{
			GetEntity()->LoadParticleEmitter( ALIEN_BATTERY_FX_IDLE_SLOT, m_pIdleEffect );
		}
	
		if (m_runTimeData.IsFlagSet( RunTimeData::eFlag_MaterialControlEnabled ))
		{
			m_materialControl.Reset();
		}
	}
}

void CAlienBattery::Update( SEntityUpdateContext& ctx, int slot )
{
	if( slot == ALIEN_BATTERY_UPDATE_LOGIC_SLOT )
	{
		CHudInterferenceGameEffect* pHudInterference = g_pGame->GetHudInterferenceGameEffect();
		if(pHudInterference != NULL)
		{
			pHudInterference->SetInterference( ALIEN_BATTERY_INTERFERENCE + Random(-0.1f, 0.1f), false );
		}

		const float tickTimeOut = m_runTimeData.tickTimeOut - ctx.fFrameTime;
		if (tickTimeOut > 0.0f)
		{
			m_runTimeData.tickTimeOut = tickTimeOut;
			return;
		}

		const float frameCorrection = clamp_tpl( tickTimeOut, 0.0f, -0.5f * ALIEN_BATTERY_UPDATE_ENERGY_TICK );
		m_runTimeData.tickTimeOut = ALIEN_BATTERY_UPDATE_ENERGY_TICK + frameCorrection;

		CActor* pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());

		if (pActor != NULL)
		{
			SNanoSuitEvent event;
			event.event = eNanoSuitEvent_ADD_ENERGY;
			event.fParam = (m_runTimeData.nanoSuitRegenRate * ALIEN_BATTERY_UPDATE_ENERGY_TICK);
			pActor->SendActorSuitEvent(event);
		}
	}
	else if ( slot == ALIEN_BATTERY_UPDATE_MATERIAL_SLOT )
	{
		const bool needsUpdate = m_materialControl.Update( ctx.fFrameTime );
		if (needsUpdate == false)
		{
			DisableBatteryMaterialUpdate();
		}
	}
}

void CAlienBattery::HandleEvent( const SGameObjectEvent& gameObjectEvent )
{
	if ((gameObjectEvent.event == eGFE_ScriptEvent) && (gameObjectEvent.param != NULL))
	{
		const char* szEventName = static_cast<const char*>(gameObjectEvent.param);

		if (strcmp(szEventName, "PropertyChange") == 0)
		{
			SetupBattery( ScriptProperties(*GetEntity()) );
		}
		else if (strcmp(szEventName, "Destroyed") == 0)
		{
			OnDestroyed();
		}
		else if (strcmp(szEventName, "Used") == 0)
		{
			OnUsed();
		}
	}
}

void CAlienBattery::ProcessEvent( SEntityEvent& entityEvent )
{
	switch(entityEvent.event)
	{
	case ENTITY_EVENT_RESET:
		{
			const bool exitingGameMode = ( entityEvent.nParam[ 0 ] == 0 );
			if (exitingGameMode)
			{
				if (m_runTimeData.IsFlagSet(RunTimeData::eFlag_Disabled))
				{
					GetEntity()->Hide( false );
					m_runTimeData.flags &= ~RunTimeData::eFlag_Disabled;

					if(m_pIdleEffect != NULL)
					{
						GetEntity()->LoadParticleEmitter( ALIEN_BATTERY_FX_IDLE_SLOT, m_pIdleEffect );
					}
				}

				if (m_runTimeData.IsFlagSet(RunTimeData::eFlag_Destroyed))
				{
					SetupBattery( ScriptProperties(*GetEntity()) );
				}

				if (m_runTimeData.IsFlagSet( RunTimeData::eFlag_MaterialControlEnabled ))
				{
					m_materialControl.Reset();
				}
			}

			DisableBattery( false );
			DisableBatteryMaterialUpdate();
		}
		break;
	case ENTITY_EVENT_HIDE:
	case ENTITY_EVENT_INVISIBLE:
		{
			g_pGame->GetTacticalManager()->RemoveEntity(GetEntityId(), CTacticalManager::eTacticalEntity_AlienBattery);
		}	
		break;
	case ENTITY_EVENT_UNHIDE:
	case ENTITY_EVENT_VISIBLE:
		{
			g_pGame->GetTacticalManager()->AddEntity(GetEntityId(), CTacticalManager::eTacticalEntity_AlienBattery);
		}	
		break;
	case ENTITY_EVENT_ENTERAREA:
	case ENTITY_EVENT_LEAVEAREA:
		{
			if ((m_runTimeData.IsFlagSet(RunTimeData::eFlag_Disabled) == false) && (gEnv->IsEditing() == false))
			{
				const EntityId entityId = static_cast<EntityId>(entityEvent.nParam[0]);
				const bool isClient = (g_pGame->GetIGameFramework()->GetClientActorId() == entityId);
				if (isClient)
				{
					if (entityEvent.event == ENTITY_EVENT_ENTERAREA)
					{
						EnableBattery();

						if (m_runTimeData.IsFlagSet( RunTimeData::eFlag_MaterialControlEnabled ))
						{
							m_materialControl.Activate();
							EnableBatteryMaterialUpdate();
						}
					}
					else
					{
						DisableBattery( true );

						if (m_runTimeData.IsFlagSet( RunTimeData::eFlag_MaterialControlEnabled ))
						{
							m_materialControl.Deactive();
							EnableBatteryMaterialUpdate();
						}
					}
				}
			}
		}
		break;
	}
}

void CAlienBattery::GetMemoryUsage( ICrySizer *pSizer ) const
{

}

void CAlienBattery::SetupBattery( const ScriptProperties& scriptProperties )
{
	// Runtime info
	m_runTimeData.pExplosiveClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass( scriptProperties.explosiveClass.c_str() );
	m_runTimeData.nanoSuitRegenRate = scriptProperties.suitEffectRegenRate;
	m_runTimeData.explosionDamage = scriptProperties.explosionDamage;
	m_runTimeData.tickTimeOut = ALIEN_BATTERY_UPDATE_ENERGY_TICK;
	m_runTimeData.suitSuperchargeTime = max(scriptProperties.suitSuperchargeTime, 0.1f); //Clamp input, we don't want accidental infinite supercharge time coming from data
	
	m_runTimeData.flags = 0 ;
	m_runTimeData.flags |= scriptProperties.suitSuperchages ? RunTimeData::eFlag_OnUsedSuitSupercharge : 0;
	m_runTimeData.flags |= scriptProperties.materialControlEnabled ? RunTimeData::eFlag_MaterialControlEnabled : 0;

	if (m_runTimeData.pExplosiveClass)
	{
		const SAmmoParams* pAmmoClass = g_pGame->GetWeaponSystem()->GetAmmoParams( m_runTimeData.pExplosiveClass );
		if (pAmmoClass != NULL)
		{
			pAmmoClass->CacheResources();
		}
	}

	// Geometry & physics
	GetEntity()->FreeSlot( ALIEN_BATTERY_MODEL_SLOT );

	if (scriptProperties.model.empty() == false)
	{
		GetEntity()->LoadGeometry( ALIEN_BATTERY_MODEL_SLOT, scriptProperties.model.c_str() );

		SEntityPhysicalizeParams physicalizeParams;
		physicalizeParams.type = scriptProperties.physicsRigidBody ? PE_RIGID : PE_STATIC;
		physicalizeParams.mass = scriptProperties.physicsMass;
		physicalizeParams.nSlot = ALIEN_BATTERY_MODEL_SLOT;

		if (scriptProperties.physicsPusable == false)
		{
			physicalizeParams.nFlagsAND = ~pef_pushable_by_players;
		}

		GetEntity()->Physicalize( physicalizeParams );

		m_runTimeData.flags |= RunTimeData::eFlag_ModelLoaded;

		if (m_runTimeData.IsFlagSet( RunTimeData::eFlag_MaterialControlEnabled ) )
		{
			IEntityRenderProxy* pRenderProxy = static_cast<IEntityRenderProxy*>(GetEntity()->GetProxy(ENTITY_PROXY_RENDER));
			if (pRenderProxy != NULL)
			{
				IMaterial* pOriginalMaterial = pRenderProxy->GetRenderMaterial( ALIEN_BATTERY_MODEL_SLOT );
				if (pOriginalMaterial)
				{
					IMaterial* pClonedMaterial = gEnv->p3DEngine->GetMaterialManager()->CloneMaterial( pOriginalMaterial );
					if (pClonedMaterial != NULL)
					{
						GetEntity()->SetSlotMaterial( ALIEN_BATTERY_MODEL_SLOT, pClonedMaterial );
						m_materialControl.SetUpFromScriptProperties( pClonedMaterial, scriptProperties );
					}
				}
			}

		}
	}

	// Area trigger
	IEntityTriggerProxyPtr pTriggerProxy = crycomponent_cast<IEntityTriggerProxyPtr>(GetEntity()->CreateProxy(ENTITY_PROXY_TRIGGER));

	if (pTriggerProxy)
	{
		AABB localBox;
		localBox.max = Vec3(scriptProperties.suitEffectRange, scriptProperties.suitEffectRange, scriptProperties.suitEffectRange);
		localBox.min = -localBox.max;

		pTriggerProxy->SetTriggerBounds( localBox );
	}

	// Sound
	m_activeLoopSound.SetSignal( "AlienBattery_Active" );

	// Additional particle FX
	if (scriptProperties.nonChargedDestroyEffect.empty() == false)
	{
		m_pNonChargedDestroyEffect = gEnv->pParticleManager->FindEffect( scriptProperties.nonChargedDestroyEffect.c_str() );
	}

	if (scriptProperties.fxControlIdle.empty() == false)
	{
		m_pIdleEffect = gEnv->pParticleManager->FindEffect( scriptProperties.fxControlIdle.c_str() );

		if(m_pIdleEffect != NULL)
		{
			GetEntity()->LoadParticleEmitter( ALIEN_BATTERY_FX_IDLE_SLOT, m_pIdleEffect );
		}
	}

	if (scriptProperties.fxControlActive.empty() == false)
	{
		m_pActiveEffect = gEnv->pParticleManager->FindEffect( scriptProperties.fxControlActive.c_str() );
	}
}

void CAlienBattery::OnDestroyed()
{
	// Swap models
	GetEntity()->FreeSlot( ALIEN_BATTERY_FX_IDLE_SLOT );

	if(m_runTimeData.IsFlagSet( RunTimeData::eFlag_Disabled ))
	{
		if(m_pNonChargedDestroyEffect != NULL)
		{
			m_pNonChargedDestroyEffect->Spawn( GetEntity()->GetWorldTM() );
		}
	}
	else
	{
		// Explode
		if (m_runTimeData.pExplosiveClass)
		{
			const Matrix34& batteryWorldTM = GetEntity()->GetWorldTM();
			const Vec3 explosionPosition = batteryWorldTM.GetTranslation() + Vec3(0.0f, 0.0f, 0.25f);

			SShootHelper::Explode( GetEntityId(), 0, m_runTimeData.pExplosiveClass->GetName(), explosionPosition, Vec3Constants<float>::fVec3_OneZ, (int)m_runTimeData.explosionDamage );
		}
	}

	GetEntity()->Hide(true);

	DisableBattery( false );

	m_runTimeData.flags |= RunTimeData::eFlag_Destroyed;
	m_runTimeData.flags |= RunTimeData::eFlag_Disabled;
}

void CAlienBattery::OnUsed()
{
	GetEntity()->FreeSlot( ALIEN_BATTERY_FX_IDLE_SLOT );

	DisableBattery( true );
	
	if (m_runTimeData.IsFlagSet( RunTimeData::eFlag_MaterialControlEnabled ))
	{
		m_materialControl.Disable();
		EnableBatteryMaterialUpdate();
	}

	if (m_runTimeData.IsFlagSet(RunTimeData::eFlag_OnUsedSuitSupercharge))
	{
		CActor* pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());

		if (pActor != NULL)
		{
			SNanoSuitEvent event;
			event.event = eNanoSuitEvent_SUPERCHARGE;
			event.bParam = true;
			event.fParam = m_runTimeData.suitSuperchargeTime;
			pActor->SendActorSuitEvent(event);

			CAudioSignalPlayer::JustPlay( "AlienBattery_OverchargeSuit", GetEntityId() );
		}
	}

	m_runTimeData.flags |= RunTimeData::eFlag_Disabled;
}

void CAlienBattery::EnableBattery()
{
	if (GetGameObject()->GetUpdateSlotEnables( this, ALIEN_BATTERY_UPDATE_LOGIC_SLOT ) == 0)
	{
		GetGameObject()->EnableUpdateSlot( this, ALIEN_BATTERY_UPDATE_LOGIC_SLOT );
	}
	
	EnableInterference();

	m_runTimeData.tickTimeOut = ALIEN_BATTERY_UPDATE_ENERGY_TICK;
	
	CAudioSignalPlayer::JustPlay( "AlienBattery_Activate",  GetEntityId() );
	//m_activeLoopSound.Play( GetEntityId() );

	if (m_pActiveEffect != NULL)
	{
		GetEntity()->LoadParticleEmitter( ALIEN_BATTERY_FX_ACTIVE_SLOT, m_pActiveEffect );
	}
}

void CAlienBattery::DisableBattery( const bool playDeactivateSound )
{
	if (GetGameObject()->GetUpdateSlotEnables( this, ALIEN_BATTERY_UPDATE_LOGIC_SLOT ) > 0)
	{
		GetGameObject()->DisableUpdateSlot( this, ALIEN_BATTERY_UPDATE_LOGIC_SLOT );
	}

	DisableInterference();

	//m_activeLoopSound.Stop( GetEntityId() );

	GetEntity()->FreeSlot( ALIEN_BATTERY_FX_ACTIVE_SLOT );

	if (playDeactivateSound)
	{
		CAudioSignalPlayer::JustPlay( "AlienBattery_Deactivate", GetEntityId() );
	}
}

void CAlienBattery::EnableBatteryMaterialUpdate()
{
	if (GetGameObject()->GetUpdateSlotEnables( this, ALIEN_BATTERY_UPDATE_MATERIAL_SLOT ) == 0)
	{
		GetGameObject()->EnableUpdateSlot( this, ALIEN_BATTERY_UPDATE_MATERIAL_SLOT );
	}
}

void CAlienBattery::DisableBatteryMaterialUpdate( )
{
	if (GetGameObject()->GetUpdateSlotEnables( this, ALIEN_BATTERY_UPDATE_MATERIAL_SLOT ) > 0)
	{
		GetGameObject()->DisableUpdateSlot( this, ALIEN_BATTERY_UPDATE_MATERIAL_SLOT );
	}
}

void CAlienBattery::EnableInterference()
{
	if(!m_interferenceEnabled)
	{
		m_interferenceEnabled = true;

		CHudInterferenceGameEffect* pHudInterference = g_pGame->GetHudInterferenceGameEffect();
		if(pHudInterference != NULL)
		{
			pHudInterference->SetInterference( ALIEN_BATTERY_INTERFERENCE, false );
		}
	}
}

void CAlienBattery::DisableInterference()
{
	if(m_interferenceEnabled)
	{
		m_interferenceEnabled = false;

		CHudInterferenceGameEffect* pHudInterference = g_pGame ? g_pGame->GetHudInterferenceGameEffect() : NULL;
		if(pHudInterference != NULL)
		{
			pHudInterference->SetInterference( 0.0f, false );
		}
	}
}