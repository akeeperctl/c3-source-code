#include "StdAfx.h"
#include "ScriptBind_AlienBoss.h"

#include "AlienBoss.h"

#include "GameRules.h"

namespace AlienBoss
{
	CAlienBoss* GetAlienBoss( IFunctionHandler* pH )
	{
		return static_cast< CAlienBoss* >( pH->GetThis() );
	}
}


CScriptBind_AlienBoss::CScriptBind_AlienBoss( ISystem* pSystem )
{

#undef SCRIPT_REG_CLASSNAME
#define SCRIPT_REG_CLASSNAME &CScriptBind_AlienBoss::

	assert( pSystem != NULL );

	IScriptSystem* pScriptSystem = pSystem->GetIScriptSystem();
	Init( pScriptSystem, pSystem, 1 );

	SCRIPT_REG_TEMPLFUNC( OnHit, "hitScriptTable" );

	SCRIPT_REG_GLOBAL(eDrillHead_Left);
	SCRIPT_REG_GLOBAL(eDrillHead_Right);
	SCRIPT_REG_GLOBAL(eDrillHead_Upper);
}


CScriptBind_AlienBoss::~CScriptBind_AlienBoss()
{

}


void CScriptBind_AlienBoss::AttachTo( CAlienBoss* pAlienBoss )
{
	IScriptTable* pScriptTable = pAlienBoss->GetEntity()->GetScriptTable();
	if ( pScriptTable != NULL )
	{
		SmartScriptTable thisTable( m_pSS );

		thisTable->SetValue( "__this", ScriptHandle( pAlienBoss ) );

		IScriptTable* pMethodsTable = GetMethodsTable();
		thisTable->Delegate( pMethodsTable );

		pScriptTable->SetValue( "alienBoss", thisTable );
	}
}


void CScriptBind_AlienBoss::DettachFrom( CAlienBoss* pAlienBoss )
{
	IScriptTable* pScriptTable = pAlienBoss->GetEntity()->GetScriptTable();
	if ( pScriptTable != NULL )
	{
		pScriptTable->SetToNull( "alienBoss" );
	}
}

int CScriptBind_AlienBoss::OnHit( IFunctionHandler* pH, SmartScriptTable scriptHitInfo )
{
	CAlienBoss* pAlienBoss = AlienBoss::GetAlienBoss( pH );
	if ( pAlienBoss != NULL )
	{
		HitInfo hitInfo;
		CGameRules::CreateHitInfoFromScript( scriptHitInfo, hitInfo );

		pAlienBoss->OnHit( hitInfo );
	}

	return pH->EndFunction();
}