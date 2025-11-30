#include "StdAfx.h"

#include "PlayerStateTrainRide.h"

#include "Player.h"

#include "IAnimatedCharacter.h"
#include <ICryMannequin.h>
#include "PlayerAnimation.h"
#include "GameActions.h"
#include "GameCVars.h"
#include "PlayerStateUtil.h"
#include "PlayerStateEvents.h"
#include "GameRulesModules/IGameRulesDamageHandlingModule.h"


//////////////////////////////////////////////////////////////////////////
CPlayerStateTrainRide::CPlayerStateTrainRide()
: m_groundId( 0 )
, m_lastGroundOrientation( IDENTITY )
{
}


//////////////////////////////////////////////////////////////////////////
void CPlayerStateTrainRide::OnEnter( CPlayer& player )
{
	m_groundId = 0;
	m_lastGroundOrientation = Quat( IDENTITY );

	g_pGameActions->FilterCutsceneTrain()->Enable( true );

	const SStateEventStanceChanged stanceChangeEvent( STANCE_CROUCH );
	CPlayerStateUtil::ChangeStance( player, stanceChangeEvent );

	player.ForceRefreshStanceAndEyeOffsetNow();

	IAnimatedCharacter* pAnimatedCharacter = player.GetAnimatedCharacter();
	if ( pAnimatedCharacter )
	{
		SAnimatedCharacterParams params = pAnimatedCharacter->GetParams();
		params.inertia = 0.f;
		params.inertiaAccel = 0.f;
		params.timeImpulseRecover = 0.f;

		player.SetAnimatedCharacterParams( params );
	}

	SetupPlayerPhysics( player, true );

	CGameRules* pGameRules = g_pGame->GetGameRules();
	if(pGameRules != NULL)
	{
		IGameRulesDamageHandlingModule* pDamageHandling = pGameRules->GetDamageHandlingModule();
		if(pDamageHandling != NULL)
		{
			pDamageHandling->OnGameEvent(IGameRulesDamageHandlingModule::eGameEvent_TrainRideStarts);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
void CPlayerStateTrainRide::OnExit( CPlayer& player )
{
	RestorePlayerPhysics( player );
	g_pGameActions->FilterCutsceneTrain()->Enable( false );

	CGameRules* pGameRules = g_pGame->GetGameRules();
	if(pGameRules != NULL)
	{
		IGameRulesDamageHandlingModule* pDamageHandling = pGameRules->GetDamageHandlingModule();
		if(pDamageHandling != NULL)
		{
			pDamageHandling->OnGameEvent(IGameRulesDamageHandlingModule::eGameEvent_TrainRideEnds);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
bool CPlayerStateTrainRide::OnPrePhysicsUpdate( CPlayer& player, const SActorFrameMovementParams& movement, float frameTime )
{
	FollowGroundRotation( player );

	{
		IEntity* pEntity = player.GetEntity();
		CRY_ASSERT( pEntity );

		IPhysicalEntity* pPhysicalEntity = pEntity->GetPhysics();
		if ( pPhysicalEntity )
		{
			pe_player_dimensions ppd;
			ppd.groundContactEps = 100.f;
			pPhysicalEntity->SetParams( &ppd );
		}
	}

	CPlayerStateUtil::ProcessTurning( player, frameTime );
	CPlayerStateUtil::FinalizeMovementRequest( player, movement, player.GetMoveRequest() );

	return true;
}


//////////////////////////////////////////////////////////////////////////
void CPlayerStateTrainRide::SetupPlayerPhysics( CPlayer& player, const bool disablePlayerCollisions )
{
	IEntity* pEntity = player.GetEntity();
	CRY_ASSERT( pEntity );

	IPhysicalEntity* pPhysicalEntity = pEntity->GetPhysics();
	IF_UNLIKELY ( ! pPhysicalEntity )
	{
		return;
	}

	{
		pe_player_dynamics ppd;
		ppd.maxVelGround = 9999999.f;
		ppd.minSlideAngle = 180.f;
		ppd.minFallAngle = 180.f;
		if ( disablePlayerCollisions )
		{
			ppd.collTypes = ent_rigid; // | ent_terrain;
		}

		pPhysicalEntity->GetParams( &m_savedPlayerDynamics );
		pPhysicalEntity->SetParams( &ppd );
	}
	

	{
		pe_player_dimensions ppd;
		ppd.groundContactEps = 100.f;

		pPhysicalEntity->GetParams( &m_savedPlayerDimensions );
		pPhysicalEntity->SetParams( &ppd );
	}
}


//////////////////////////////////////////////////////////////////////////
void CPlayerStateTrainRide::RestorePlayerPhysics( CPlayer& player )
{
	IEntity* pEntity = player.GetEntity();
	CRY_ASSERT( pEntity );

	IPhysicalEntity* pPhysicalEntity = pEntity->GetPhysics();
	IF_UNLIKELY ( ! pPhysicalEntity )
	{
		return;
	}

	pPhysicalEntity->SetParams( &m_savedPlayerDynamics );
	pPhysicalEntity->SetParams( &m_savedPlayerDimensions );
}


//////////////////////////////////////////////////////////////////////////
void CPlayerStateTrainRide::FollowGroundRotation( CPlayer& player )
{
	IMovementController* pMovementController = player.GetMovementController();
	IF_UNLIKELY( ! pMovementController )
	{
		m_groundId = 0;
		m_lastGroundOrientation.SetIdentity();
		return;
	}

	IEntity* pPlayerEntity = player.GetEntity();
	CRY_ASSERT( pPlayerEntity );

	IPhysicalEntity* pPlayerPysics = pPlayerEntity->GetPhysics();
	IF_UNLIKELY ( ! pPlayerPysics )
	{
		m_groundId = 0;
		m_lastGroundOrientation.SetIdentity();
		return;
	}

	pe_status_living psl;
	IF_UNLIKELY ( ! pPlayerPysics->GetStatus( &psl ) )
	{
		m_groundId = 0;
		m_lastGroundOrientation.SetIdentity();
		return;
	}

	if ( ! psl.pGroundCollider )
	{
		m_groundId = 0;
		m_lastGroundOrientation.SetIdentity();
		return;
	}

	IEntity* pEntity = ( IEntity* )( psl.pGroundCollider->GetForeignData( PHYS_FOREIGN_ID_ENTITY ) );
	IF_UNLIKELY ( ! pEntity )
	{
		m_groundId = 0;
		m_lastGroundOrientation.SetIdentity();
		return;
	}

	const int groundColliderId = pEntity->GetId();
	if ( groundColliderId != m_groundId )
	{
		m_groundId = groundColliderId;
		m_lastGroundOrientation = pEntity->GetWorldRotation();
		return;
	}

	{
		// As soon as we detect we have a ground collider we do our best to not allow the living entity to change or release it until we go out of this player state.
		pe_player_dynamics ppd;
		ppd.bActive = 0;
		ppd.bReleaseGroundColliderWhenNotActive = 0;
		pPlayerPysics->SetParams( &ppd );
	}

	const Quat groundOrientation = pEntity->GetWorldRotation();
	const Quat groundRotation = m_lastGroundOrientation.GetInverted() * groundOrientation;
	const Ang3 groundRotationAngles( groundRotation );
	m_lastGroundOrientation = groundOrientation;

	// This is NOT correct.. but it will do...
	const Ang3 adjustedRotationAngles( 0, 0, groundRotationAngles.z );
	player.AddViewAngles( adjustedRotationAngles );
}
