#ifndef __PlayerStateTrainRide_h__
#define __PlayerStateTrainRide_h__

struct SActorFrameMovementParams;
class CPlayer;

class CPlayerStateTrainRide
{
public:
	CPlayerStateTrainRide();

	void OnEnter( CPlayer& player );
	void OnExit( CPlayer& player );
	bool OnPrePhysicsUpdate( CPlayer& player, const SActorFrameMovementParams& movement, float frameTime );

private:

	void SetupPlayerPhysics( CPlayer& player, const bool disableCollisions );
	void RestorePlayerPhysics( CPlayer& player );
	void FollowGroundRotation( CPlayer& player );

	// DO NOT IMPLEMENT
	CPlayerStateTrainRide( const CPlayerStateTrainRide& );
	CPlayerStateTrainRide& operator=( const CPlayerStateTrainRide& );

private:

	EntityId m_groundId;
	Quat m_lastGroundOrientation;
	pe_player_dynamics m_savedPlayerDynamics;
	pe_player_dimensions m_savedPlayerDimensions;
};

#endif // __PlayerStateTrainRide_h__
