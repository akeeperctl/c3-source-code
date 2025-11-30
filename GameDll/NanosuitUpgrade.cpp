#include "StdAfx.h"
#include "NanosuitUpgrade.h"

#include "StatsStructures.h"
#include "PersistantStats.h"
#include "SPPerkDistribution.h"

#include "HUD/HUDEventWrapper.h"
#include "TacticalManager.h"

#define NANOSUIT_UPGRADE_MODEL_SLOT 0
#define NANOSUIT_UPGRADE_FX_SLOT 1

CNanosuitUpgrade::ScriptProperties::ScriptProperties( const IEntity &entity )
	: physicsMass(0.0f)
	, upgradePoints(1)
	, physicsRigidBody(true)
	, physicsPushable(true)
{
	IScriptTable* pScript = entity.GetScriptTable();
	if (pScript != NULL)
	{
		SmartScriptTable propertiesTable;
		if (pScript->GetValue("Properties", propertiesTable))
		{
			const char* szModel = NULL;
			const char* szOnUsedFX = NULL;
			propertiesTable->GetValue("object_Model", szModel);
			propertiesTable->GetValue("OnUsedParticleEffect", szOnUsedFX);

			propertiesTable->GetValue("nUpgradePoints", upgradePoints);

			model = (szModel != NULL) ? szModel : "";
			spawnFxOnUsed = (szOnUsedFX != NULL) ? szOnUsedFX : "";

			SmartScriptTable physicsTable;
			if (propertiesTable->GetValue("Physics", physicsTable))
			{
				physicsTable->GetValue("bRigidBody", physicsRigidBody);
				physicsTable->GetValue("bPushableByPlayers", physicsPushable);
				physicsTable->GetValue("fMass", physicsMass);
			}

			SmartScriptTable tutorialTable;
			if (propertiesTable->GetValue("Tutorial", tutorialTable))
			{
				tutorialTable->GetValue("bShowAlways", showAlways);
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////

namespace
{
	void RegisterEvents( IGameObjectExtension& goExt, IGameObject& gameObject )
	{
		const int eventID = eGFE_ScriptEvent;
		gameObject.UnRegisterExtForEvents( &goExt, NULL, 0 );
		gameObject.RegisterExtForEvents( &goExt, &eventID, 1 );
	}
}


CNanosuitUpgrade::CNanosuitUpgrade()
	: m_pOnUsedFx(NULL)
	, m_upgradePoints(1)
	, m_usedInPreviousPlaythrough(false)
	, m_showAlways(false)
{

}

CNanosuitUpgrade::~CNanosuitUpgrade()
{
	CNanoSuitUpgradesManager* pUpgradeManager = CNanoSuitUpgradesManager::GetInstance();
	if(pUpgradeManager != NULL)
	{
		pUpgradeManager->UnregisterUpgradeObject( this );
	}
}

bool CNanosuitUpgrade::Init( IGameObject * pGameObject )
{
	SetGameObject(pGameObject);

	CNanoSuitUpgradesManager* pUpgradeManager = CNanoSuitUpgradesManager::GetInstance();
	if(pUpgradeManager != NULL)
	{
		pUpgradeManager->RegisterUpgradeObject( this );
	}

	return true;
}

void CNanosuitUpgrade::PostInit( IGameObject * pGameObject )
{
	RegisterEvents( *this, *pGameObject );

	SetupObject( ScriptProperties(*GetEntity()) );

	AddToTacticalManager();
}

bool CNanosuitUpgrade::ReloadExtension( IGameObject * pGameObject, const SEntitySpawnParams &params )
{
	ResetGameObject();

	RegisterEvents( *this, *pGameObject );

	CRY_ASSERT_MESSAGE(false, "CNanoSuitUpgrade::ReloadExtension not implemented");

	return false;
}

bool CNanosuitUpgrade::GetEntityPoolSignature( TSerialize signature )
{
	CRY_ASSERT_MESSAGE(false, "CNanoSuitUpgrade::GetEntityPoolSignature not implemented");

	return true;
}

void CNanosuitUpgrade::Release()
{
	delete this;
}

void CNanosuitUpgrade::PostSerialize()
{
	const bool hideObject = Used();

	GetEntity()->Hide( hideObject );

	if ( hideObject )
	{
		RemoveFromTacticalManager();
	}
	else
	{
		AddToTacticalManager();
	}
}

void CNanosuitUpgrade::HandleEvent( const SGameObjectEvent& gameObjectEvent )
{
	if ((gameObjectEvent.event == eGFE_ScriptEvent) && (gameObjectEvent.param != NULL))
	{
		const char* szEventName = static_cast<const char*>(gameObjectEvent.param);

		if (strcmp(szEventName, "PropertyChange") == 0)
		{
			SetupObject( ScriptProperties(*GetEntity()) );
		}
		else if (strcmp(szEventName, "Used") == 0)
		{
			OnUsed();
		}
	}
}

void CNanosuitUpgrade::ProcessEvent( SEntityEvent& entityEvent )
{
	switch(entityEvent.event)
	{
	case ENTITY_EVENT_RESET:
		{
			const bool exitingGameMode = ( entityEvent.nParam[ 0 ] == 0 );
			if (exitingGameMode)
			{
				GetEntity()->Hide( false );
			}
			else
			{
				AddToTacticalManager();
			}
		}
		break;
	}
}

void CNanosuitUpgrade::GetMemoryUsage( ICrySizer *pSizer ) const
{

}

void CNanosuitUpgrade::MarkAsUsedInPreviousPlaythrough()
{
	m_usedInPreviousPlaythrough = true;

	if(m_showAlways == false)
	{
		IScriptTable* pScript = GetEntity()->GetScriptTable();
		if(pScript != NULL)
		{
			pScript->SetValue("used", 1);
		}

		GetEntity()->Hide( true );
		RemoveFromTacticalManager();
	}
}

bool CNanosuitUpgrade::Used() const
{
	int used = 0;

	IScriptTable* pScript = GetEntity()->GetScriptTable();
	if(pScript != NULL)
	{
		pScript->GetValue("used", used);
	}

	return (used != 0);
}

bool CNanosuitUpgrade::UsedAtLeastOnce() const
{
	return (Used() || m_usedInPreviousPlaythrough);
}

void CNanosuitUpgrade::SetupObject( const ScriptProperties& scriptProperties )
{
	// Geometry & physics
	GetEntity()->FreeSlot( NANOSUIT_UPGRADE_MODEL_SLOT );

	if (scriptProperties.model.empty() == false)
	{
		GetEntity()->LoadGeometry( NANOSUIT_UPGRADE_MODEL_SLOT, scriptProperties.model.c_str() );

		SEntityPhysicalizeParams physicalizeParams;
		physicalizeParams.type = scriptProperties.physicsRigidBody ? PE_RIGID : PE_STATIC;
		physicalizeParams.mass = scriptProperties.physicsMass;
		physicalizeParams.nSlot = NANOSUIT_UPGRADE_MODEL_SLOT;

		if (scriptProperties.physicsPushable == false)
		{
			physicalizeParams.nFlagsAND = ~pef_pushable_by_players;
		}

		GetEntity()->Physicalize( physicalizeParams );
	}

	// FX
	if(scriptProperties.spawnFxOnUsed.empty() == false)
	{
		m_pOnUsedFx = gEnv->pParticleManager->FindEffect( scriptProperties.spawnFxOnUsed.c_str() );
	}

	// Special flag for tutorial upgrade
	m_showAlways = scriptProperties.showAlways;
	m_upgradePoints = (uint16)scriptProperties.upgradePoints;
}

void CNanosuitUpgrade::AddToTacticalManager()
{
	CTacticalManager* pTacticalManager = g_pGame ? g_pGame->GetTacticalManager() : NULL;
	if ( pTacticalManager != NULL )
	{
		pTacticalManager->AddEntity( GetEntityId(), CTacticalManager::eTacticalEntity_Item );
	}
}


void CNanosuitUpgrade::RemoveFromTacticalManager()
{
	CTacticalManager* pTacticalManager = g_pGame ? g_pGame->GetTacticalManager() : NULL;
	if ( pTacticalManager != NULL )
	{
		pTacticalManager->RemoveEntity( GetEntityId(), CTacticalManager::eTacticalEntity_Item );
	}
}

void CNanosuitUpgrade::OnUsed()
{
	GetEntity()->Hide( true );

	if(m_pOnUsedFx != NULL)
	{
		m_pOnUsedFx->Spawn( GetEntity()->GetWorldTM() );
	}

	CAudioSignalPlayer::JustPlay( "Collected_NanosuitUpgrade", GetEntity()->GetWorldPos());

	// Special case for flagged entity in Fields.
	// The entity will be visible but when used doesn't give you any upgrade
	if (m_usedInPreviousPlaythrough == false)
	{
		CPersistantStats* pPersistantStats = CPersistantStats::GetInstance();
		if (pPersistantStats != NULL)
		{
			pPersistantStats->IncrementClientStats(EIPS_NanosuitUpgradePoints, (int)m_upgradePoints);
			pPersistantStats->IncrementClientStats(EIPS_NanosuitUpgradePointsAccumulated, (int)m_upgradePoints);
		}

		CSPPerkDistribution* pSPPerkDistribution = CSPPerkDistribution::GetInstance();
		if(pSPPerkDistribution != NULL)
		{
			pSPPerkDistribution->UpdateUnlocks();
		}
	
		CryFixedStringT<32> param;
		param.Format("%d", m_upgradePoints);
		SHUDEventWrapper::DisplayInfo( eInfo_Info, 1.5f, "@ui_visor_collectenergy", param.c_str() );
	}

	SHUDEventWrapper::InteractionRequest(true, "@ui_interaction_opensuitcustom", "menu_open_customizeperks", "menu", 3.0f);

	RemoveFromTacticalManager();
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

CNanoSuitUpgradesManager* CNanoSuitUpgradesManager::s_pThis = NULL;


CNanoSuitUpgradesManager::CNanoSuitUpgradesManager()
	: m_levelLoaded(false)
{
	assert(s_pThis == NULL);
	s_pThis = this;

	m_currentLevel = "NoLevel";

	IGameFramework* pGameFramework = g_pGame->GetIGameFramework();
	pGameFramework->GetILevelSystem()->AddListener(this);
	if(IPlayerProfileManager *pProfileMan = pGameFramework->GetIPlayerProfileManager())
	{
		pProfileMan->AddListener(this, true);
	}
}

CNanoSuitUpgradesManager::~CNanoSuitUpgradesManager()
{
	s_pThis = NULL;

	IGameFramework* pGameFramework = g_pGame->GetIGameFramework();

	pGameFramework->GetILevelSystem()->RemoveListener(this);
	if(IPlayerProfileManager *pProfileMan = pGameFramework->GetIPlayerProfileManager())
	{
		pProfileMan->RemoveListener(this);
	}
}

void CNanoSuitUpgradesManager::RegisterUpgradeObject( CNanosuitUpgrade* pUpgradeObject )
{
	assert( pUpgradeObject != NULL );

	if (m_upgradeObjects.size() < m_upgradeObjects.max_size())
	{
		stl::push_back_unique( m_upgradeObjects, pUpgradeObject );

#if NANOSUIT_UPGRADE_DO_UNIQUE_NAMES_CHECK
		DoUniqueNamesCheck( pUpgradeObject->GetEntity()->GetName() );
#endif

	}
	else
	{
		GameWarning("!CNanoSuitUpgradesManager: Attempting to register too many upgrade objects. Maximum allowed is %d", MaxUpgrades);
	}
}

void CNanoSuitUpgradesManager::UnregisterUpgradeObject( CNanosuitUpgrade* pUpgradeObjet )
{
	const uint32 objectCount = m_upgradeObjects.size();
	for(uint32 i = 0; i < objectCount; ++i)
	{
		if(m_upgradeObjects[i] == pUpgradeObjet)
		{
			m_upgradeObjects.removeAt(i);
			break;
		}
	}
}

void CNanoSuitUpgradesManager::SaveToProfile(IPlayerProfile* pProfile, bool online, unsigned int reason)
{
	if(m_levelLoaded && (reason & ePR_Game))
	{
		CryFixedStringT<256> name;
		const uint32 objectCount = m_upgradeObjects.size();
		for(uint32 i = 0; i < objectCount ; ++i)
		{
			CNanosuitUpgrade* pUpgrade = m_upgradeObjects[i];
			name.Format("NanosuitUpgrades/%s/%s", m_currentLevel.c_str(), pUpgrade->GetEntity()->GetName());
			pProfile->SetAttribute(name.c_str(), pUpgrade->UsedAtLeastOnce());
		}
	}
}

void CNanoSuitUpgradesManager::LoadFromProfile(IPlayerProfile* pProfile, bool online, unsigned int reason)
{
	if(m_levelLoaded && (reason & ePR_Game))
	{
		CryFixedStringT<256> name;
		const uint32 objectCount = m_upgradeObjects.size();
		for(uint32 i = 0; i < objectCount ; ++i)
		{
			CNanosuitUpgrade* pUpgrade = m_upgradeObjects[i];
			name.Format("NanosuitUpgrades/%s/%s", m_currentLevel.c_str(), pUpgrade->GetEntity()->GetName());
			
			bool upgradeUsed = false;
			pProfile->GetAttribute(name.c_str(), upgradeUsed);

			if(upgradeUsed)
			{
				pUpgrade->MarkAsUsedInPreviousPlaythrough();
			}
		}
	}
}

void CNanoSuitUpgradesManager::OnLoadingStart( ILevelInfo *pLevel )
{
	assert(pLevel != NULL);

	m_levelLoaded = false;
	m_currentLevel = pLevel->GetName();
}

void CNanoSuitUpgradesManager::OnLoadingComplete( ILevel* pLevel )
{
	m_levelLoaded = true;
}

void CNanoSuitUpgradesManager::OnUnloadComplete( ILevel* pLevel )
{
	m_upgradeObjects.clear();
	m_currentLevel = "NoLevel";
	m_levelLoaded = false;
}

#if NANOSUIT_UPGRADE_DO_UNIQUE_NAMES_CHECK

void CNanoSuitUpgradesManager::DoUniqueNamesCheck( const char* upgradeName ) const
{
	uint32 objectsWithNameCount = 0;
	for(uint32 i = 0; i < m_upgradeObjects.size(); ++i)
	{
		if(stricmp(upgradeName, m_upgradeObjects[i]->GetEntity()->GetName()) == 0)
		{
			objectsWithNameCount++;
		}
	}

	if(objectsWithNameCount > 1)
	{
		GameWarning("!CNanoSuitUpgradesManager: There are multiple nanosuit upgrade objects in this level with the same name. This will lead to bugs, notify the level owner about it");
	}
}

#endif