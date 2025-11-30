// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance Support
// ====
// ==== Various support classes that are used by the Mastermind module instance.
// ====
//


#pragma once

#if !defined(MastermindInstanceSupport_h)
#define MastermindInstanceSupport_h

#include "../MastermindConfig.h"

#include "MastermindInstanceShared.h"

#include "../Module/MastermindModuleShared.h"


namespace Mastermind
{

bool IsLowerHandIndex(const MastermindHandIndex handIndex);


// Some information that is used to compute new formation poses for a Husk
// while it is in formation.
// Note: this was used for the hard-coded swarm positioning so it is basically
// deprecated now.
class ModuleInstanceFormationInfo
{
public:

	// The total amount of Husks in the formation (>= 0).
	size_t                              m_HusksAmount;

	// How much time has passed since the last update (>= 0.0f) (in seconds).
	float                               m_FrameTime;

	// The world-space pivot position of the formation.
	Vec3                                m_PivotPos;

	// The world-space formation orientation right normal vector.
	Vec3								m_OriRightNormal;

	// The world-space formation orientation forward normal vector.
	Vec3								m_OriForwardNormal;

	// The world-space formation orientation up normal vector.
	Vec3								m_OriUpwardNormal;


public:

	ModuleInstanceFormationInfo(const size_t husksAmount, const float frameTime, const Vec3& pivotPos, const Vec3& oriRightNormal, const Vec3& oriForwardNormal, const Vec3& oriUpwardNormal);
};


// Information on the positions of the Mastermind's hands.
class ModuleInstanceHandsInfo
{
public:

	ModuleInstanceHandsInfo();

	// Service functions:
	MastermindHandIndex                 FindClosesthand(const Vec3& worldPos) const;
	MastermindHandIndex                 FindClosestUpperHand(const Vec3& worldPos) const;


public:

	// The positions of the hands in world-space.
	Vec3                                m_HandPos[MastermindHandIndex_TotalAmount];
};


// A container of entity IDs (basically a fixed array of EntityIds that we can
// use on the stack).
class ModuleInstanceHuskEntityIDs
{
public:

	// All the entity IDs (only the first m_Size amount of entries are valid!)
	EntityId                            m_EntityIDs[g_MaxHusksAmount];


public:

	ModuleInstanceHuskEntityIDs();

	// Access:
	EntityId                            operator[] (int index) const;

	// Queries:
	int                                 GetSize() const { return m_Size; }

	// Manipulation:
	void                                Clear();
	void                                Add(const EntityId entityID);
	void                                AddUnique(const EntityId entityID);

	// Search:
	int                                 IndexOf(const EntityId entityID) const;


private:

	// The number of valid entries in the array.
	int                                 m_Size;
};


// A helper class in which we store which Husk will be assigned to which formation joint.
class ModuleInstanceHuskFormationJointAssignmentEntry
{
public:

	// The Husk entity ID (0 if none).
	EntityId                            m_EntityID;

	// The formation slot index to which the Husk will be assigned (-1 if none).
	FormationJointIndex                 m_FormationJointIndex;


public:

	ModuleInstanceHuskFormationJointAssignmentEntry();
};


// A helper class in which we store which Husk will be assigned to which formation joint.
class ModuleInstanceHuskFormationJointAssignments
{
public:

	ModuleInstanceHuskFormationJointAssignments();

	// Access:
	int                                 GetEntriesAmount() const { return m_Size; }
	ModuleInstanceHuskFormationJointAssignmentEntry& GetEntry(const int index);
	const ModuleInstanceHuskFormationJointAssignmentEntry& GetEntry(const int index) const;

	// Queries:
	EntityId                            GetHuskForFormationJointIndex(const FormationJointIndex formationJointIndex) const;
	FormationJointIndex                 GetFormationJointIndexForHusk(const EntityId entityID) const;

	// Assignments:
	void                                AssignHusk(const EntityId entityID, FormationJointIndex formationJointIndex);


private:

	// All the entries that describe the assignments of Husk.
	ModuleInstanceHuskFormationJointAssignmentEntry m_Entries[g_MaxHusksAmount];

	// The amount of entries that have been used (>= 0).
	int                                 m_Size;
};


// In this class we store various attributes that are used to 'guess' if a 
// player would see a corpse to husk conversion.
class ModuleInstanceCorpsePerceptionByPlayer
{
public:

	// The position of the player in world-space (XY plane).
	Vec2                                m_PlayerPosXY;

	// The position of the Mastermind in world-space (XY plane).
	Vec2                                m_MastermindPosXY;

	// The normal vector from the player to the Mastermind in 
	// world-space (XY plane).
	Vec2                                m_LookNormalXY;

	// The distance between the player and the Mastermind in world-space
	// (in XY plane).
	float                               m_DistanceToMastermind;

	// A normal vector that is perpendicular with the look normal
	// vector (in world-space) (XY plane). This vector is used to
	// determine if the corpse is in the view-cone half
	// that is traversed first due to the corpses spinning around the 
	// Mastermind.
	Vec2                                m_VisionConeHalfNormalXY;

	// The cosined half the 'view' angle of the player in the XY plane (>= 0.0f).
	float                               m_CosinedHalfViewAngle;

public:

	ModuleInstanceCorpsePerceptionByPlayer();
};


// This class is used as a 'container' to store formation joint indices
// that should be ignored during a Husk reassignment procedure.
class ModuleInstanceIgnoredFormationJointIndices
{
public:

	ModuleInstanceIgnoredFormationJointIndices();

	// Manipulation:
	void                                   SetFormationJointIndex(const FormationJointIndex formationJointIndex);
	void                                   LinkFormationJointIndices(const FormationJointIndex* formationJointIndices, const int formationJointIndicesAmount);

	// Queries:
	bool                                   ContainsFormationJointIndex(const FormationJointIndex formationJointIndex) const;


private:

	// A single formation joint index (< 0 if unused).
	FormationJointIndex                    m_FormationJointIndex;

	// A link to a table of formation joint indices (NULL if unused).
	const FormationJointIndex*             m_FormationJointIndices;

	// The amount of entries in the table (0 if none).
	int                                    m_FormationJointIndicesAmount;
};


}; // namespace Mastermind


#endif // !defined(MastermindInstanceSupport_h)