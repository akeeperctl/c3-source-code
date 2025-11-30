#ifndef __SCRIPT_BIND__ALIENBOSS__H__
#define __SCRIPT_BIND__ALIENBOSS__H__

#include <IScriptSystem.h>
#include <ScriptHelpers.h>


class CAlienBoss;

class CScriptBind_AlienBoss
	: public CScriptableBase
{
public:
	CScriptBind_AlienBoss( ISystem* pSystem );
	virtual ~CScriptBind_AlienBoss();

	void AttachTo( CAlienBoss* pAlienBoss );
	void DettachFrom( CAlienBoss* pAlienBoss );

	int OnHit( IFunctionHandler* pH, SmartScriptTable scriptHitInfo );
};

#endif //__SCRIPT_BIND__ALIENBOSS__H__
