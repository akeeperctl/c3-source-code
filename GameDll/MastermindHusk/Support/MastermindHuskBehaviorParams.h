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


#ifndef __MASTERMIND_HUSK_BEHAVIOR_PARAMS__H__
#define __MASTERMIND_HUSK_BEHAVIOR_PARAMS__H__


namespace MastermindHuskBehaviorParams
{
	struct SFollowTargetParams
	{
		// How long to delay before considering a target that was hidden as 
		// 'lost' (>= 0.0f) (in seconds).
		float                           targetLostDelay;

		SFollowTargetParams();
		void Reset( SmartScriptTable pScriptTable );
	};


	struct SFollowTargetRuntime
	{
		SFollowTargetRuntime();
	};


	struct SChargeUpParams
	{
		// How long it takes to charge up (>= 0.0f) (in seconds).
		float                           chargeUpDuration;


		SChargeUpParams();

		void                            Reset( SmartScriptTable pScriptTable );
	};


	struct SChargeUpRuntime
	{
		// The time index at which the charge up has been completed (>= 0.0) (in seconds).
		CTimeValue                      stopChargeUpTime;

		SChargeUpRuntime();
	};



	struct SFlyTowardsTargetParams
	{
		// The velocity (>= 0.0f) (in meters / second).
		float                           velocity;

		// The maximum flight duration before self-destruct (>= 0.0f) (in seconds).
		float                           maxFlightDuration;

		// The randomization distance so that we don't fly straight at the
		// target (>= 0.0f) (in meters).
		float                           randomizationDistance;


		SFlyTowardsTargetParams();

		void                            Reset( SmartScriptTable pScriptTable );
	};


	struct SFlyTowardsTargetRuntime
	{
		// When to detonating automatically (>= 0.0f) (in seconds).
		CTimeValue                      detonationTime;

		SFlyTowardsTargetRuntime();
	};


	struct SBehavior
	{
		SFollowTargetParams             followTargetParams;
		SFollowTargetRuntime            followTargetRuntime;

		SChargeUpParams                 chargeUpParams;
		SChargeUpRuntime                chargeUpRuntime;

		SFlyTowardsTargetParams         flyTowardsTargetParams;
		SFlyTowardsTargetRuntime        flyTowardsTargetRuntime;

		CTimeValue                      timeNow;


		SBehavior();

		void                            UpdateTimeNow();
		void                            Reset( SmartScriptTable pScriptTable );
	};
}


#endif // __MASTERMIND_HUSK_BEHAVIOR_PARAMS__H__
