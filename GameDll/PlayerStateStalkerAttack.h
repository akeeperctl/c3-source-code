/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2010.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Implements the StalkerAttack state

This is largely empty but removes the test required for stalker attack
as it's driven by StalkerJumpInstance instead (event driven).

-------------------------------------------------------------------------
History:
- 27.10.10: Created by Stephen M. North

*************************************************************************/
#ifndef __PlayerStateStalkerAttack_h__
#define __PlayerStateStalkerAttack_h__

struct SActorFrameMovementParams;
class CPlayer;
class CPlayerStateStalkerAttack
{
public:

	CPlayerStateStalkerAttack();

	void OnEnter( CPlayer& player );
	void OnExit(  CPlayer& player );
	bool OnPrePhysicsUpdate( CPlayer& player, const SActorFrameMovementParams &movement, float frameTime );

private:

	// DO NOT IMPLEMENT
	CPlayerStateStalkerAttack( const CPlayerStateStalkerAttack& );
	CPlayerStateStalkerAttack& operator=( const CPlayerStateStalkerAttack& );

	bool m_canBeGrabbedByPlayer;
};

#endif // __PlayerStateStalkerAttack_h__
