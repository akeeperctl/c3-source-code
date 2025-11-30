// ===========================================================================
// ===========================================================================
// ===========================================================================
// ====
// ==== Mastermind Husk Behavior Parameters.
// ====
// ==== Configuration and run-time variables for the Mastermind husk 
// ==== state-machine.
// ====
//


#include "StdAfx.h"

#include "MastermindHuskBehaviorParams.h"

#include "MastermindHuskHelpers.h"

using namespace MastermindHuskBehaviorParams;


namespace
{
	void ReadAbsRadiansValueFromDegrees( SmartScriptTable pTable, const char* name, float& absRadiansValueInOut )
	{
		assert( *pTable );
		assert( name != NULL );
		assert( name[ 0 ] != 0 );

		float valueDegrees = 0;
		const bool propertyRead = pTable->GetValue( name, valueDegrees );
		if ( propertyRead )
		{
			absRadiansValueInOut = abs( DEG2RAD( valueDegrees ) );
		}
	}


	void ReadAbsValue( SmartScriptTable pTable, const char* name, float& absValueInOut )
	{
		assert( *pTable );
		assert( name != NULL );
		assert( name[ 0 ] != 0 );

		float value = absValueInOut;
		pTable->GetValue( name, value );
		absValueInOut = abs( value );
	}


	template< typename T >
	void ReadValue( SmartScriptTable pTable, const char* name, T& valueInOut )
	{
		assert( *pTable );
		assert( name != NULL );
		assert( name[ 0 ] != 0 );
		
		pTable->GetValue( name, valueInOut );
	}
}


//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////
SFollowTargetParams::SFollowTargetParams() :
	targetLostDelay(0.0f)
{
}


void SFollowTargetParams::Reset( SmartScriptTable pScriptTable )
{
	SmartScriptTable pFollowTargetScriptTable = MastermindHuskHelpers::GetSubScriptTable( pScriptTable, "FollowTarget" );
	if ( ! pFollowTargetScriptTable )
	{
		return;
	}

	ReadAbsValue( pFollowTargetScriptTable, "fTargetLostDelay", targetLostDelay );	
}


//////////////////////////////////////////////////////////////////////////
SFollowTargetRuntime::SFollowTargetRuntime()
{
}


//////////////////////////////////////////////////////////////////////////
SChargeUpParams::SChargeUpParams() :
	chargeUpDuration(0.0f)
{
}


void SChargeUpParams::Reset( SmartScriptTable pScriptTable )
{
	SmartScriptTable pSubScriptTable = MastermindHuskHelpers::GetSubScriptTable( pScriptTable, "ChargeUp" );
	if ( ! pSubScriptTable )
	{
		return;
	}

	ReadAbsValue( pSubScriptTable, "fChargeUpDurations", chargeUpDuration );	
}


//////////////////////////////////////////////////////////////////////////
SChargeUpRuntime::SChargeUpRuntime() :
	stopChargeUpTime(0.0f)
{
}


//////////////////////////////////////////////////////////////////////////
SFlyTowardsTargetParams::SFlyTowardsTargetParams() :
	velocity(0.0f)
	, maxFlightDuration(0.0f)
	, randomizationDistance(0.0f)
{
}


void SFlyTowardsTargetParams::Reset( SmartScriptTable pScriptTable )
{
	SmartScriptTable pSubScriptTable = MastermindHuskHelpers::GetSubScriptTable( pScriptTable, "FlyAtTarget" );
	if ( ! pScriptTable )
	{
		return;
	}

	ReadAbsValue( pSubScriptTable, "fVelocity", velocity );
	ReadAbsValue( pSubScriptTable, "fMaxFlightDuration", maxFlightDuration );
	ReadAbsValue( pSubScriptTable, "fRandomizationDistance", randomizationDistance );
}


//////////////////////////////////////////////////////////////////////////
SFlyTowardsTargetRuntime::SFlyTowardsTargetRuntime() :
	detonationTime(0.0f)
{
}


//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////
SBehavior::SBehavior() :
	followTargetParams()
	, followTargetRuntime()
	, chargeUpParams()
	, chargeUpRuntime()
	, flyTowardsTargetParams()
	, flyTowardsTargetRuntime()
	, timeNow()
{
}


void SBehavior::Reset( SmartScriptTable pScriptTable )
{
	followTargetRuntime = SFollowTargetRuntime();

	followTargetParams.Reset( pScriptTable );
	chargeUpParams.Reset( pScriptTable );
	flyTowardsTargetParams.Reset( pScriptTable );
}

void SBehavior::UpdateTimeNow()
{
	timeNow = gEnv->pTimer->GetAsyncTime();
}