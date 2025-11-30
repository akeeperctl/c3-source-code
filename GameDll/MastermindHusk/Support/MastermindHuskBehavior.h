// ===========================================================================
// ===========================================================================
// ===========================================================================
// ====
// ==== Mastermind Husk Behavior.
// ====
// ==== The state machine that controls the behavior of a Mastermind Husk.
// ====
//


#include "Utility/CryHash.h"

#include "../MastermindHuskEntity.h"

#include "MastermindHuskBehaviorEvents.h"
#include "MastermindHuskBehaviorParams.h"


namespace MastermindHusk
{


class CMastermindHuskBehavior
	: public CStateHierarchy< CMastermindHuskEntity >
{
	DECLARE_STATE_CLASS_BEGIN( CMastermindHuskEntity, CMastermindHuskBehavior )
	DECLARE_STATE_CLASS_ADD( CMastermindHuskEntity, Spawning )
	DECLARE_STATE_CLASS_ADD( CMastermindHuskEntity, Alive )	
	DECLARE_STATE_CLASS_ADD( CMastermindHuskEntity, Idle )	
	DECLARE_STATE_CLASS_ADD( CMastermindHuskEntity, FollowTarget )	
	DECLARE_STATE_CLASS_ADD( CMastermindHuskEntity, Kamikaze )
	DECLARE_STATE_CLASS_ADD( CMastermindHuskEntity, ChargeUp )
	DECLARE_STATE_CLASS_ADD( CMastermindHuskEntity, FlyTowardsTarget )	
	DECLARE_STATE_CLASS_ADD( CMastermindHuskEntity, Explode )
	DECLARE_STATE_CLASS_ADD( CMastermindHuskEntity, Dead )	
	DECLARE_STATE_CLASS_END( CMastermindHuskEntity )

public:
	MastermindHuskBehaviorParams::SBehavior* m_pParams;

	CTimeValue GetTimeNow() const
	{
		return m_pParams->timeNow;
	}
};

//////////////////////////////////////////////////////////////////////////
DEFINE_STATE_CLASS_BEGIN( CMastermindHuskEntity, CMastermindHuskBehavior, eMastermindHuskState_Behavior, Spawning )
	DEFINE_STATE_CLASS_ADD( CMastermindHuskEntity, CMastermindHuskBehavior, Spawning, Root )
	DEFINE_STATE_CLASS_ADD( CMastermindHuskEntity, CMastermindHuskBehavior, Alive, Root )
		DEFINE_STATE_CLASS_ADD( CMastermindHuskEntity, CMastermindHuskBehavior, Idle, Alive )
		DEFINE_STATE_CLASS_ADD( CMastermindHuskEntity, CMastermindHuskBehavior, FollowTarget, Alive )
		DEFINE_STATE_CLASS_ADD( CMastermindHuskEntity, CMastermindHuskBehavior, Kamikaze, Alive )
			DEFINE_STATE_CLASS_ADD( CMastermindHuskEntity, CMastermindHuskBehavior, ChargeUp, Kamikaze )
			DEFINE_STATE_CLASS_ADD( CMastermindHuskEntity, CMastermindHuskBehavior, FlyTowardsTarget, Kamikaze )
	DEFINE_STATE_CLASS_ADD( CMastermindHuskEntity, CMastermindHuskBehavior, Explode, Root )	
	DEFINE_STATE_CLASS_ADD( CMastermindHuskEntity, CMastermindHuskBehavior, Dead, Root )	
DEFINE_STATE_CLASS_END( CMastermindHuskEntity, CMastermindHuskBehavior )



} // namespace MastermindHusk