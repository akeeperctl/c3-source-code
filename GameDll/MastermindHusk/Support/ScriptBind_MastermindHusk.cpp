// ===========================================================================
// ===========================================================================
// ===========================================================================
// ====
// ==== Script Bind: Mastermind Husk.
// ====
// ==== These are the script bindings to interface with the Mastermind Husk
// ==== entities in Lua.
// ====
//


#include "StdAfx.h"

#include "ScriptBind_MastermindHusk.h"

#include "GameRules.h"

#include "../MastermindHuskEntity.h"
#include "MastermindHuskBehaviorEvents.h"



#undef SCRIPT_REG_CLASSNAME
#define SCRIPT_REG_CLASSNAME &CScriptBind_MastermindHusk::


namespace
{
	MastermindHusk::CMastermindHuskEntity* GetMastermindHuskEntity( IFunctionHandler* pH )
	{
		return static_cast< MastermindHusk::CMastermindHuskEntity* >( pH->GetThis() );
	}
}


CScriptBind_MastermindHusk::CScriptBind_MastermindHusk( ISystem* pSystem )
{
	assert( pSystem != NULL );

	IScriptSystem* pScriptSystem = pSystem->GetIScriptSystem();
	Init( pScriptSystem, pSystem, 1 );

	SCRIPT_REG_TEMPLFUNC( OnPropertyChange, "" );	
	SCRIPT_REG_TEMPLFUNC( OnHit, "hitScriptTable" );
	SCRIPT_REG_TEMPLFUNC( ForceBehaviorState, "stateId" );
}


CScriptBind_MastermindHusk::~CScriptBind_MastermindHusk()
{

}


void CScriptBind_MastermindHusk::AttachTo(MastermindHusk::CMastermindHuskEntity* husk)
{	
	assert(husk != NULL);
	IEntity* entity = husk->GetEntity();
	assert(entity != NULL);
	IScriptTable* pScriptTable = entity->GetScriptTable();
	if ( pScriptTable == NULL )
	{
		return;
	}

	SmartScriptTable thisTable( m_pSS );

	thisTable->SetValue( "__this", ScriptHandle(husk) );
	
	IScriptTable* pMethodsTable = GetMethodsTable();
	thisTable->Delegate( pMethodsTable );

	pScriptTable->SetValue( "MastermindHuskInterface", thisTable );
}


void CScriptBind_MastermindHusk::DetachFrom(MastermindHusk::CMastermindHuskEntity* husk)
{
	assert(husk != NULL);
	IEntity* entity = husk->GetEntity();
	assert(entity != NULL);
	IScriptTable* pScriptTable = entity->GetScriptTable();
	if ( pScriptTable == NULL )
	{
		return;
	}
	
	pScriptTable->SetToNull( "MastermindHuskInterface" );
}


int CScriptBind_MastermindHusk::OnPropertyChange( IFunctionHandler* pH )
{
	MastermindHusk::CMastermindHuskEntity* pMastermindHuskEntity = GetMastermindHuskEntity(pH);
	if ( pMastermindHuskEntity == NULL )
	{
		return pH->EndFunction();
	}

	pMastermindHuskEntity->OnPropertyChange();
	return pH->EndFunction();
}


int CScriptBind_MastermindHusk::OnHit( IFunctionHandler* pH, SmartScriptTable scriptHitInfo )
{
	MastermindHusk::CMastermindHuskEntity* pMastermindHuskEntity = GetMastermindHuskEntity(pH);
	if ( pMastermindHuskEntity != NULL )
	{
		HitInfo hitInfo;
		CGameRules::CreateHitInfoFromScript( scriptHitInfo, hitInfo );

		pMastermindHuskEntity->OnHit( hitInfo );
	}

	return pH->EndFunction();
}


int CScriptBind_MastermindHusk::ForceBehaviorState( IFunctionHandler* pH, int stateId )
{
	MastermindHusk::CMastermindHuskEntity* pMastermindHuskEntity = GetMastermindHuskEntity(pH);
	if ( pMastermindHuskEntity == NULL )
	{
		return pH->EndFunction();
	}

	if ( stateId < 0 )
	{
		return pH->EndFunction();;
	}

	if ( MastermindHusk::ForcedBehaviorState_Count <= stateId )
	{
		return pH->EndFunction();;
	}

	pMastermindHuskEntity->ForcedBehaviorState( static_cast< MastermindHusk::ForcedBehaviorState >( stateId ) );
	return pH->EndFunction();
}
