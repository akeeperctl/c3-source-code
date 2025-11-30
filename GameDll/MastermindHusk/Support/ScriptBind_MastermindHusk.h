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


#ifndef __SCRIPT_BIND_MASTERMIND_HUSK__H__
#define __SCRIPT_BIND_MASTERMIND_HUSK__H__

#include <IScriptSystem.h>
#include <ScriptHelpers.h>


namespace MastermindHusk
{
	class CMastermindHuskEntity;
}


class CScriptBind_MastermindHusk
	: public CScriptableBase
{
public:
	CScriptBind_MastermindHusk( ISystem* pSystem );
	virtual ~CScriptBind_MastermindHusk();

	void                                   AttachTo(MastermindHusk::CMastermindHuskEntity* husk);
	void                                   DetachFrom(MastermindHusk::CMastermindHuskEntity* husk);

	int                                    OnPropertyChange( IFunctionHandler* pH );
	int                                    OnHit( IFunctionHandler* pH, SmartScriptTable scriptHitInfo );
	int                                    ForceBehaviorState( IFunctionHandler* pH, int stateId );
};


#endif // __SCRIPT_BIND_MASTERMIND_HUSK__H__
