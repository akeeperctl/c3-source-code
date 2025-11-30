/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2012.
-------------------------------------------------------------------------

Description: Alien Battery & Pylon (recharges suit energy when nearby, etc)

-------------------------------------------------------------------------
History:
- 30:05:2012

*************************************************************************/

#pragma once

#ifndef _ALIEN_BATTERY_H_
#define _ALIEN_BATTERY_H_

#include <IGameObject.h>

#include "Audio/AudioSignalPlayer.h"

class CAlienBattery : public CGameObjectExtensionHelper<CAlienBattery, IGameObjectExtension>
{

	struct ScriptProperties
	{
		ScriptProperties( const IEntity &entity );

		string model;

		string nonChargedDestroyEffect;
		string explosiveClass;
		float  explosionDamage;

		string fxControlIdle;
		string fxControlActive;

		string subMaterial;
		float  glowInactive;
		float  glowActive;
		float  glowDisabled;
		bool   materialControlEnabled;
		
		float  suitEffectRegenRate;
		float  suitEffectRange;
		float  suitSuperchargeTime;
		bool   suitSuperchages;

		float  physicsMass;
		bool   physicsRigidBody;
		bool   physicsPusable;
	};

	struct MaterialControl
	{
		MaterialControl()
			: m_glowInactive(5.0f)
			, m_glowActive(10.0f)
			, m_glowDisabled(1.0f)
			, m_glowCurrent(5.0f)
			, m_glowTarget(5.0f)
			, m_needsUdpate(false)
		{

		}

		void SetUpFromScriptProperties( IMaterial* pBaseMaterial, const ScriptProperties& properties );
		void Reset();
		
		void Activate() { m_glowTarget = m_glowActive; m_needsUdpate = true; }
		void Deactive() { m_glowTarget = m_glowInactive; m_needsUdpate = true; }
		void Disable() { m_glowTarget = m_glowDisabled; m_needsUdpate = true; };

		bool Update( const float frameTime );

	private:
		float		m_glowInactive;
		float   m_glowActive;
		float   m_glowDisabled;
		
		float   m_glowCurrent;
		float   m_glowTarget;

		_smart_ptr<IMaterial>	m_pMaterial;

		bool		m_needsUdpate;
	};

	struct RunTimeData
	{
		enum Flags
		{
			eFlag_ModelLoaded						= BIT(0),
			eFlag_OnUsedSuitSupercharge = BIT(1),
			eFlag_Destroyed							= BIT(2),
			eFlag_Disabled							= BIT(3),
			eFlag_MaterialControlEnabled = BIT(4)
		};

		RunTimeData()
			: pExplosiveClass(NULL)
			, nanoSuitRegenRate(0.0f)
			, explosionDamage(100.0f)
			, suitSuperchargeTime(10.0f)
			, tickTimeOut(1.0f)
			, flags(0)
		{

		}

		ILINE bool IsFlagSet( const Flags flag ) const { return ((flags & flag) != 0); }

		IEntityClass* pExplosiveClass;
		float         explosionDamage;
		float         nanoSuitRegenRate;
		float					suitSuperchargeTime;
		float					tickTimeOut;
		uint32				flags;
	};

public:
	CAlienBattery();
	virtual ~CAlienBattery();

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

private:

	void SetupBattery( const ScriptProperties& scriptProperties );
	void OnDestroyed();
	void OnUsed();

	void EnableBattery();
	void DisableBattery( const bool playDeactivateSound );

	void EnableBatteryMaterialUpdate();
	void DisableBatteryMaterialUpdate( );

	void EnableInterference();
	void DisableInterference();

	RunTimeData m_runTimeData;
	MaterialControl m_materialControl;

	CAudioSignalPlayer m_activeLoopSound;

	_smart_ptr<IParticleEffect> m_pIdleEffect;
	_smart_ptr<IParticleEffect> m_pActiveEffect;
	_smart_ptr<IParticleEffect>	m_pNonChargedDestroyEffect;

	bool m_interferenceEnabled;
	
	bool m_postSerializeDisabled;
};

#endif //_ALIEN_BATTERY_H_