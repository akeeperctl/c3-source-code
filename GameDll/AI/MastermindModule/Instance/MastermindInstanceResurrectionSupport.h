// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance -- Resurrection Support.
// ====
// ==== Support classes for the resurrection component of the Mastermind 
// ==== module instance.
// ====
//


#pragma once

#if !defined(MastermindInstanceResurrectionSupport_h)
#define MastermindInstanceResurrectionSupport_h

#include "../MastermindConfig.h"


namespace Mastermind
{

// Generic information on an entity that is used in the various
// stages of the resurrection sequence.
class ModuleInstanceEntityInfo
{
public:

	// The entity ID (or 0 if undefined).
	EntityId							m_EntityID;

	// The candidate type (rctidUndefined if undefined).
	ModuleResurrectableCandidateTypeID m_TypeID;

	// The amount of Husks that can be retrieved from this entity (>= 0).
	int									m_HusksAmount;

	// The position of the entity in world-space.
	Vec3								m_WorldPos;


public:
	ModuleInstanceEntityInfo();
	ModuleInstanceEntityInfo(const EntityId entityID, ModuleResurrectableCandidateTypeID typeID, const int husksAmount, const Vec3& worldPos);

	// Life-time:
	void                                Serialize(TSerialize ser);
};

typedef std::vector<ModuleInstanceEntityInfo> ModuleInstanceEntityInfos;


// Information on how a position in the Husk formation is spinning around the 
// Mastermind during the resurrection sequence.
class ModuleInstanceResurrectionSpinFormationInfo
{
public:

	ModuleInstanceResurrectionSpinFormationInfo();


public:

	// The entity ID to which this entry is linked (or 0 if this entry is 
	// unused).
	EntityId							m_EntityID;

	// The time index at which the entry was defined (>= 0.0f) (in seconds).
	float                               m_StartTimeIndex;

	// The maximum hight offset relative to the Mastermind's pivot (>= 0.0f) 
	// (in meters).
	float                               m_MaxHeightOffset;

	// The initial height offset (relative to the Mastermind) (in meters).
	float                               m_InitialHeightOffset;

	// The current height offset relative to the Mastermind's pivot (>= 0.0f)
	// (in meters).
	float                               m_CurrentHeightOffset;

	// The current rotation angle in the XY plane, relative to the Mastermind's
	// pivot (in radians), in the range of [0 .. 2 * g_PI]).
	float                               m_RotationAngle;

	// The maximum angular velocity (>= 0.0) (in radians / second).
	float                               m_MaxAngularVelocity;

	// The time index at which the inwards movement was started (-1.0f if none).
	float                               m_RadiusChangeStartTimeIndex;

	// How long it should take to change the radius (>= 0.0f) (in seconds.
	float                               m_RadiusChangeDuration;

	// The initial radius distance to the Mastermind's pivot in the XY plane.
	float                               m_InitialRadiusXY;	

	// The current radius distance to the Mastermind's pivot in the XY plane.
	float                               m_CurrentRadiusXY;

	// The destination radius distance to the Mastermind's pivot in the XY plane.
	float                               m_DestinationRadiusXY;

};


}; // namespace Mastermind


#endif // !defined(MastermindInstanceResurrectionSupport_h)