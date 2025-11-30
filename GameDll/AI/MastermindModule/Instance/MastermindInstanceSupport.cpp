// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance Support
// ====
// ==== Various support classes that are used by the Mastermind module instance.
// ====
//


#include "StdAfx.h"

#include "MastermindInstanceSupport.h"


namespace Mastermind
{	


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- Generic -- Generic -- Generic -- Generic -- Generic -- Generic --
//
// ============================================================================
// ============================================================================
// ============================================================================


// ============================================================================
//  Query if a hand index belongs to a lower hand.
//
//  In:   The hand index (MastermindHandIndex_Invalid will abort!)
//
//  Returns: True if a lower hand; otherwise false.
//
bool IsLowerHandIndex(const MastermindHandIndex handIndex)
{
	IF_UNLIKELY(handIndex == MastermindHandIndex_Invalid)
	{
		return false;
	}

	return ( (handIndex == MastermindHandIndex_LowerLeft) || (handIndex == MastermindHandIndex_LowerRight) );
}


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstanceFormationInfo -- ModuleInstanceFormationInfo --
//
// ============================================================================
// ============================================================================
// ============================================================================


ModuleInstanceFormationInfo::ModuleInstanceFormationInfo(
	const size_t husksAmount, const float frameTime, const Vec3& pivotPos,
	const Vec3& oriRightNormal, const Vec3& oriForwardNormal, const Vec3& oriUpwardNormal) :
	m_HusksAmount(husksAmount)
	, m_FrameTime(frameTime)
	, m_PivotPos(pivotPos)
	, m_OriRightNormal(oriRightNormal)
	, m_OriForwardNormal(oriForwardNormal)
	, m_OriUpwardNormal(oriUpwardNormal)
{
}


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstanceHandsInfo -- ModuleInstanceHandsInfo --
//
// ============================================================================
// ============================================================================
// ============================================================================


ModuleInstanceHandsInfo::ModuleInstanceHandsInfo()
{
	int index;

	for (index = 0 ; index < MastermindHandIndex_TotalAmount ; index++)
	{
		m_HandPos[index].zero();
	}
}


// ============================================================================
//	Find the closest hand to a world-space position.
//
//	In:		The world-space position.
//
//	Returns:	The closest hand index.
//
MastermindHandIndex ModuleInstanceHandsInfo::FindClosesthand(const Vec3& worldPos) const
{
	MastermindHandIndex closestHandIndex = (MastermindHandIndex)0;
	float closestDistanceSq = Distance::Point_PointSq(m_HandPos[0], worldPos);

	int handIndex;
	float distanceSq;
	for (handIndex = 1 ; handIndex < MastermindHandIndex_TotalAmount ; handIndex++)
	{
		distanceSq = Distance::Point_PointSq(m_HandPos[handIndex], worldPos);
		if (distanceSq < closestDistanceSq)
		{
			distanceSq = closestDistanceSq;
			closestHandIndex = (MastermindHandIndex)handIndex;
		}
	}

	return closestHandIndex;
}


// ============================================================================
//	Find the closest upper hand to a world-space position.
//
//	In:		The world-space position.
//
//	Returns:	The closest upper hand index.
//
MastermindHandIndex ModuleInstanceHandsInfo::FindClosestUpperHand(const Vec3& worldPos) const
{
	float closestDistanceSq = FLT_MAX;
	MastermindHandIndex closestHandIndex = (MastermindHandIndex)0;
	for (int handIndex = 0 ; handIndex <= MastermindHandIndex_UpperLeft ; handIndex++)
	{
		const float distanceSq = Distance::Point_PointSq(m_HandPos[handIndex], worldPos);
		if (distanceSq < closestDistanceSq)
		{
			closestDistanceSq = distanceSq;
			closestHandIndex = (MastermindHandIndex)handIndex;
		}
	}

	return closestHandIndex;
}


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstanceHuskEntityIDs -- ModuleInstanceHuskEntityIDs --
//
// ============================================================================
// ============================================================================
// ============================================================================


ModuleInstanceHuskEntityIDs::ModuleInstanceHuskEntityIDs() :	
	m_Size(0)
{
}


// ============================================================================
//	Fetch an element in the array.
//
//	In:		The index.
//
//	Returns:	The entity ID or 0 if an invalid index was specified.
//
EntityId ModuleInstanceHuskEntityIDs::operator[] (int index) const
{
	if ( (index < 0) || (index >= m_Size) )
	{
		assert(false);
		return (EntityId)0;
	}

	return m_EntityIDs[index];
}


// ============================================================================
//	Clear the array.
//
void ModuleInstanceHuskEntityIDs::Clear()
{
	m_Size = 0;
}


// ============================================================================
//	Add an entity ID if there is still room in the array.
//
//	In:		The entity ID (0 will abort!)
//
void ModuleInstanceHuskEntityIDs::Add(const EntityId entityID)
{
	if (m_Size >= g_MaxHusksAmount)
	{
		return;
	}

	if (entityID == (EntityId)0)
	{
		return;
	}

	m_EntityIDs[m_Size] = entityID;
	m_Size++;
}


// ============================================================================
//	Add an entity ID if there is still room in the array and if it is not
//	already present.
//
//	In:		The entity ID (0 will abort!)
//
void ModuleInstanceHuskEntityIDs::AddUnique(const EntityId entityID)
{
	if (m_Size >= g_MaxHusksAmount)
	{
		return;
	}

	if (entityID == (EntityId)0)
	{
		return;
	}

	if (IndexOf(entityID) >= 0)
	{
		return;
	}

	m_EntityIDs[m_Size] = entityID;
	m_Size++;
}


// ============================================================================
//	Get the index of an entity ID.
//
//	In:		The entity ID (0 will abort!)
//
//	Returns:	The index of the entity ID or -1 if it could not be found.
//
int ModuleInstanceHuskEntityIDs::IndexOf(const EntityId entityID) const
{
	if (entityID == (EntityId)0)
	{
		return -1;
	}

	int index;
	for (index = 0 ; index < m_Size ; index++)
	{
		if (m_EntityIDs[index] == entityID)
		{
			return index;
		}
	}

	return -1;
}


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstanceHuskFormationJointAssignmentEntry --
//
// ============================================================================
// ============================================================================
// ============================================================================


ModuleInstanceHuskFormationJointAssignmentEntry::ModuleInstanceHuskFormationJointAssignmentEntry() :
	m_EntityID((EntityId)0)
	, m_FormationJointIndex((FormationJointIndex)-1)
{
}


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstanceHuskFormationJointAssignments --
//
// ============================================================================
// ============================================================================
// ============================================================================


ModuleInstanceHuskFormationJointAssignments::ModuleInstanceHuskFormationJointAssignments() :
	m_Entries()
	, m_Size(0)
{
}


// ============================================================================
//	Get an entry.
//
//	In:		The entry index (must be valid!)
//
//	Returns:	The corresponding entry.
//
const ModuleInstanceHuskFormationJointAssignmentEntry& ModuleInstanceHuskFormationJointAssignments::GetEntry(const int index) const
{
	assert( (index >= 0) && (index < m_Size));
	return m_Entries[index];
}


// ============================================================================
//	Get the husk entity for a specific formation joint.
//
//	In:		The formation joint index (< 0 will abort!)
//
//	Returns:	The husk entity ID or 0 if none could be found.
//
EntityId ModuleInstanceHuskFormationJointAssignments::GetHuskForFormationJointIndex(
	const FormationJointIndex formationJointIndex) const
{
	if (formationJointIndex < 0)
	{
		return (EntityId)0;
	}

	int index;
	for (index = 0 ; index < m_Size ; index++)
	{
		if (m_Entries[index].m_FormationJointIndex == formationJointIndex)
		{
			return m_Entries[index].m_EntityID;
		}
	}
	
	return (EntityId)0;
}


// ============================================================================
//	Get the formation joint for a specific husk.
//
//	In:		The husk entity ID (0 will abort!)
//
//	Returns:	The formation joint index to which the husk was assigned or
//				-1 if it could not be found.
//
FormationJointIndex ModuleInstanceHuskFormationJointAssignments::GetFormationJointIndexForHusk(
	const EntityId entityID) const
{
	if (entityID == (EntityId)0)
	{
		return (FormationJointIndex)-1;
	}

	int index;
	for (index = 0 ; index < m_Size ; index++)
	{
		if (m_Entries[index].m_EntityID == entityID)
		{
			return m_Entries[index].m_FormationJointIndex;
		}
	}

	return (FormationJointIndex)-1;
}


// ============================================================================
//	Assign a husk to a formation joint.
//
//	In:		The Husk entity ID (0 will abort!)
//	In:		The formation joint index to assign the husk to (< 0 will abort!)
//
void ModuleInstanceHuskFormationJointAssignments::AssignHusk(
	const EntityId entityID, FormationJointIndex formationJointIndex)
{
	if (entityID == (EntityId)0)
	{
		return;
	}
	if (formationJointIndex < 0)
	{
		return;
	}

	assert(m_Size < g_MaxHusksAmount);

	m_Entries[m_Size].m_EntityID = entityID;
	m_Entries[m_Size].m_FormationJointIndex = formationJointIndex;
	m_Size++;
}


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstanceCorpsePerceptionByPlayer -- ModuleInstanceCorpsePerceptionByPlayer --
//
// ============================================================================
// ============================================================================
// ============================================================================


ModuleInstanceCorpsePerceptionByPlayer::ModuleInstanceCorpsePerceptionByPlayer() :
	m_PlayerPosXY(ZERO)
	, m_MastermindPosXY(ZERO)
	, m_LookNormalXY(ZERO)
	, m_DistanceToMastermind(0.0f)
	, m_VisionConeHalfNormalXY(ZERO)
	, m_CosinedHalfViewAngle(0.0f)
{
}


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstanceIgnoredFormationJointIndices -- 
//
// ============================================================================
// ============================================================================
// ============================================================================


ModuleInstanceIgnoredFormationJointIndices::ModuleInstanceIgnoredFormationJointIndices() :
	m_FormationJointIndex((FormationJointIndex)-1)
	, m_FormationJointIndices(NULL)
	, m_FormationJointIndicesAmount(0)
{
}


void ModuleInstanceIgnoredFormationJointIndices::SetFormationJointIndex(const FormationJointIndex formationJointIndex)
{
	m_FormationJointIndex = formationJointIndex;
}


void ModuleInstanceIgnoredFormationJointIndices::LinkFormationJointIndices(
	const FormationJointIndex* formationJointIndices, const int formationJointIndicesAmount)
{
	assert(formationJointIndices != NULL);
	assert(formationJointIndicesAmount >= 0);

	m_FormationJointIndices = formationJointIndices;
	m_FormationJointIndicesAmount = formationJointIndicesAmount;
}


bool ModuleInstanceIgnoredFormationJointIndices::ContainsFormationJointIndex(const FormationJointIndex formationJointIndex) const
{
	if (formationJointIndex < (const FormationJointIndex)0)
	{
		return false;
	}

	if (m_FormationJointIndex == formationJointIndex)
	{
		return true;
	}

	if ( (m_FormationJointIndices != NULL) && (m_FormationJointIndicesAmount > 0) )
	{
		int index;
		for (index = 0 ; index < m_FormationJointIndicesAmount ; index++)
		{
			if (m_FormationJointIndices[index] == formationJointIndex)
			{
				return true;
			}
		}
	}

	return false;
}

} // namespace Mastermind
