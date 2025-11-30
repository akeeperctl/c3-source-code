// ===========================================================================
// ===========================================================================
// ===========================================================================
// ====
// ==== Mastermind Husk Helpers.
// ====
// ==== Various helper functions for the Mastermind Husk entity.
// ====
//


#ifndef __MASTERMIND_HUSK_HELPERS__H__
#define __MASTERMIND_HUSK_HELPERS__H__

#include "Game.h"
#include "IGameRulesSystem.h"

class CTacticalManager;

class CScriptBind_MastermindHusk;

namespace MastermindHuskHelpers
{	
	ILINE IGameRules* GetCurrentGameRules()
	{
		assert( g_pGame != NULL );

		IGameFramework* pGameFramework = g_pGame->GetIGameFramework();
		if ( pGameFramework == NULL )
		{
			return NULL;
		}

		IGameRulesSystem* pGameRulesSystem = pGameFramework->GetIGameRulesSystem();
		if ( pGameRulesSystem == NULL )
		{
			return NULL;
		}

		IGameRules* pGameRules = pGameRulesSystem->GetCurrentGameRules();
		return pGameRules;
	}


	ILINE IMannequin* GetMannequinInterface()
	{
		assert( g_pGame != NULL );

		IGameFramework* pGameFramework = g_pGame->GetIGameFramework();
		if ( pGameFramework == NULL )
		{
			return NULL;
		}

		IMannequin& mannequinInterface = pGameFramework->GetMannequinInterface();
		return &mannequinInterface;
	}


	ILINE IItemSystem* GetItemSystem()
	{
		assert( g_pGame != NULL );

		IGameFramework* pGameFramework = g_pGame->GetIGameFramework();
		if ( pGameFramework == NULL )
		{
			return NULL;
		}

		IItemSystem* pItemSystem = pGameFramework->GetIItemSystem();
		return pItemSystem;
	}


	ILINE IEntitySystem* GetEntitySystem()
	{
#if !defined(SYS_ENV_AS_STRUCT)
        assert(gEnv != NULL);
#endif

		IEntitySystem* pEntitySystem = gEnv->pEntitySystem;
		return pEntitySystem;
	}


	ILINE float GetFrameTimeSeconds()
    {
#if !defined(SYS_ENV_AS_STRUCT)
    assert(gEnv != NULL);
#endif

		ITimer* pTimer = gEnv->pTimer;
		assert( pTimer != NULL );

		const float frameTimeSeconds = pTimer->GetFrameTime();
		return frameTimeSeconds;
	}



	template< typename T >
	ILINE T GetProperty( SmartScriptTable pPropertiesTable, const char* propertyName, const T& defaultValue )
	{
		if ( ! pPropertiesTable )
		{
			return defaultValue;
		}

		T propertyValue = defaultValue;
		const bool hasProperty = pPropertiesTable->GetValue( propertyName, propertyValue );
		if ( ! hasProperty )
		{
			return defaultValue;
		}

		return propertyValue;
	}


	template< typename T >
	ILINE T GetEntityProperty( const IEntity* pEntity, const char* propertyName, const T& defaultValue )
	{
		assert( pEntity != NULL );

		IScriptTable* pScriptTable = pEntity->GetScriptTable();
		if ( pScriptTable == NULL )
		{
			return defaultValue;
		}

		SmartScriptTable pPropertiesTable;
		const bool hasPropertiesTable = pScriptTable->GetValue( "Properties", pPropertiesTable );
		if ( ! hasPropertiesTable )
		{
			return defaultValue;
		}

		const T propertyValue = GetProperty( pPropertiesTable, propertyName, defaultValue );
		return propertyValue;
	}


	static ILINE SmartScriptTable GetSubPropertiesTable( const IEntity* pEntity, const char* subTableName )
	{
		assert( pEntity != NULL );
		assert( subTableName != NULL );
		assert( subTableName[ 0 ] != 0 );

		IScriptTable* pScriptTable = pEntity->GetScriptTable();
		if ( pScriptTable == NULL )
		{
			return SmartScriptTable();
		}

		SmartScriptTable pPropertiesTable;
		const bool hasPropertiesTable = pScriptTable->GetValue( "Properties", pPropertiesTable );
		if ( ! hasPropertiesTable )
		{
			return SmartScriptTable();
		}

		SmartScriptTable pSubPropertiesTable;
		pPropertiesTable->GetValue( subTableName, pSubPropertiesTable );

		return pSubPropertiesTable;
	}


	template< typename T >
	ILINE T GetEntitySubProperty( const IEntity* pEntity, const char* subTableName, const char* propertyName, const T& defaultValue )
	{
		assert( pEntity != NULL );

		IScriptTable* pScriptTable = pEntity->GetScriptTable();
		if ( pScriptTable == NULL )
		{
			return defaultValue;
		}

		SmartScriptTable pSubPropertiesTable = GetSubPropertiesTable(pEntity, subTableName);
		if (!pSubPropertiesTable)
		{
			return defaultValue;
		}

		const T propertyValue = GetProperty( pSubPropertiesTable, propertyName, defaultValue );
		return propertyValue;
	}


	ILINE SmartScriptTable GetSubScriptTable( SmartScriptTable pScriptTable, const char* name )
	{
		assert( name != NULL );
		assert( name[ 0 ] != 0 );

		if ( ! pScriptTable )
		{
			return SmartScriptTable();
		}

		SmartScriptTable pSubScriptTable;
		const bool hasSubScriptTable = pScriptTable->GetValue( name, pSubScriptTable );
		if ( ! hasSubScriptTable )
		{
			return SmartScriptTable();
		}

		return pSubScriptTable;
	}


	ILINE SmartScriptTable GetDamagePropertiesTable( const IEntity* pEntity )
	{
		SmartScriptTable pDamagePropertiesTable = GetSubPropertiesTable( pEntity, "Damage" );
		return pDamagePropertiesTable;
	}


	ILINE SmartScriptTable GetVisionPropertiesTable( const IEntity* pEntity )
	{
		SmartScriptTable pVisionPropertiesTable = GetSubPropertiesTable( pEntity, "Vision" );
		return pVisionPropertiesTable;
	}


	ILINE SmartScriptTable GetMannequinPropertiesTable( const IEntity* pEntity )
	{
		SmartScriptTable pVisionPropertiesTable = GetSubPropertiesTable( pEntity, "Mannequin" );
		return pVisionPropertiesTable;
	}


	ILINE SmartScriptTable GetBehaviorPropertiesTable( const IEntity* pEntity )
	{
		SmartScriptTable pBehaviorPropertiesTable = GetSubPropertiesTable( pEntity, "Behavior" );
		return pBehaviorPropertiesTable;
	}


	ILINE SmartScriptTable GetRateOfDeathPropertiesTable( const IEntity* pEntity )
	{
		SmartScriptTable pRateOfDeathPropertiesTable = GetSubPropertiesTable( pEntity, "RateOfDeath" );
		return pRateOfDeathPropertiesTable;
	}


	ILINE CScriptBind_MastermindHusk* GetScriptBind()
	{
		assert( g_pGame != NULL );

		CScriptBind_MastermindHusk* pScriptBind = g_pGame->GetMastermindHuskScriptBind();
		return pScriptBind;
	}

	
	ILINE CTacticalManager* GetTacticalManager()
	{
		assert( g_pGame != NULL );

		CTacticalManager* pTacticalManager = g_pGame->GetTacticalManager();
		return pTacticalManager;
	}


}	// namespace MastermindHuskHelpers


#endif // __MASTERMIND_HUSK_HELPERS__H__