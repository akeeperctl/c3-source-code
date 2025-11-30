/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2012.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Container object for nanosuit upgrades

-------------------------------------------------------------------------
History:
- 27:09:2012: Created by Benito G.R.

*************************************************************************/

#pragma once

#ifndef _NANOSUIT_UPGRADE_H_
#define _NANOSUIT_UPGRADE_H_

#if !defined(_RELEASE)
#define NANOSUIT_UPGRADE_DO_UNIQUE_NAMES_CHECK 1
#else
#define NANOSUIT_UPGRADE_DO_UNIQUE_NAMES_CHECK 0
#endif

#include <IGameObject.h>
#include <IPlayerProfiles.h>
#include <ILevelSystem.h>

class CNanosuitUpgrade : public CGameObjectExtensionHelper<CNanosuitUpgrade, IGameObjectExtension>
{

	struct ScriptProperties
	{
		ScriptProperties( const IEntity &entity );

		string model;
		string spawnFxOnUsed;

		int    upgradePoints;

		float  physicsMass;
		bool   physicsRigidBody;
		bool   physicsPushable;

		bool   showAlways;
	};

public:
	CNanosuitUpgrade();
	virtual ~CNanosuitUpgrade();

	// IGameObjectExtension
	virtual bool Init( IGameObject * pGameObject );
	virtual void InitClient( int channelId ) {};
	virtual void PostInit( IGameObject * pGameObject );
	virtual void PostInitClient( int channelId ) {};
	virtual bool ReloadExtension( IGameObject * pGameObject, const SEntitySpawnParams &params );
	virtual void PostReloadExtension( IGameObject * pGameObject, const SEntitySpawnParams &params ) {}
	virtual bool GetEntityPoolSignature( TSerialize signature );
	virtual void Release();
	virtual void FullSerialize( TSerialize ser ) { };
	virtual bool NetSerialize( TSerialize ser, EEntityAspects aspect, uint8 profile, int flags ) { return false; };
	virtual void PostSerialize();
	virtual void SerializeSpawnInfo( TSerialize ser ) {}
	virtual ISerializableInfoPtr GetSpawnInfo() {return 0;}
	virtual void Update( SEntityUpdateContext& ctx, int slot ) {};
	virtual void HandleEvent( const SGameObjectEvent& gameObjectEvent );
	virtual void ProcessEvent( SEntityEvent& entityEvent );
	virtual void SetChannelId( uint16 id ) {};
	virtual void SetAuthority( bool auth ) {};
	virtual void PostUpdate( float frameTime ) { CRY_ASSERT(false); }
	virtual void PostRemoteSpawn() {};
	virtual void GetMemoryUsage( ICrySizer *pSizer ) const;
	// ~IGameObjectExtension

	void MarkAsUsedInPreviousPlaythrough();
	bool Used() const;
	bool UsedAtLeastOnce() const;

private:

	void SetupObject( const ScriptProperties& scriptProperties );
	void AddToTacticalManager();
	void RemoveFromTacticalManager();

	void OnUsed();

	_smart_ptr<IParticleEffect> m_pOnUsedFx;
	
	uint16 m_upgradePoints;
	bool m_usedInPreviousPlaythrough;
	bool m_showAlways;
};

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

class CNanoSuitUpgradesManager : 
	public IPlayerProfileListener,
	public ILevelSystemListener
{

private:
	virtual void OnLoadingLevelEntitiesStart(ILevelInfo* pLevel) {};
	enum
	{
		MaxUpgrades = 16
	};

	typedef CryFixedArray<CNanosuitUpgrade*, MaxUpgrades> TLevelUpgradeObjects;

public:

	CNanoSuitUpgradesManager();
	virtual ~CNanoSuitUpgradesManager();

	void RegisterUpgradeObject( CNanosuitUpgrade* pUpgradeObject );
	void UnregisterUpgradeObject( CNanosuitUpgrade* pUpgradeObjet );

	//IOnlinePlayerProfileListener
	virtual void		SaveToProfile(IPlayerProfile* pProfile, bool online, unsigned int reason);
	virtual void		LoadFromProfile(IPlayerProfile* pProfile, bool online, unsigned int reason);
	//~IOnlinePlayerProfileListener

	// ILevelSystemListener
	virtual void OnLevelNotFound(const char *levelName) {};
	virtual void OnLoadingStart(ILevelInfo *pLevel);
	virtual void OnLoadingComplete(ILevel *pLevel);
	virtual void OnLoadingError(ILevelInfo *pLevel, const char *error) {};
	virtual void OnLoadingProgress(ILevelInfo *pLevel, int progressAmount) {};
	virtual void OnUnloadComplete(ILevel* pLevel);
	//~ILevelSystemListener

	static CNanoSuitUpgradesManager* GetInstance() { return s_pThis; }

private:

#if NANOSUIT_UPGRADE_DO_UNIQUE_NAMES_CHECK
	void DoUniqueNamesCheck( const char* upgradeName ) const;
#endif

	CryFixedStringT<128> m_currentLevel;
	TLevelUpgradeObjects m_upgradeObjects;

	bool m_levelLoaded;

	static CNanoSuitUpgradesManager* s_pThis;
};

#endif //_NANOSUIT_UPGRADE_H_