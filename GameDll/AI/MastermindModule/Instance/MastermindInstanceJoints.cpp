// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance - Joints.
// ====
// ==== This component handles all the joints of the Mastermind.
// ====
//


#include "StdAfx.h"

#include "MastermindInstanceJoints.h"

#include <IAIObject.h>

#include "MastermindInstance.h"


namespace Mastermind
{


// ============================================================================
// ============================================================================
// ============================================================================
//
// -- ModuleInstanceJoints -- ModuleInstanceJoints --
//
// ============================================================================
// ============================================================================
// ============================================================================



ModuleInstanceJoints::ModuleInstanceJoints() :
	m_OwnerInstance(NULL)
	, m_FormationJoints()
	, m_InverseHuskRootJointTranslation(ZERO)		
	, m_JointTransitionDuration(0.0f)
	, m_JointTransitionStartTime(0.0f)
	, m_HuskAnimationJoinsts()
{
	int index;

	for (index = 0 ; index < MastermindHandIndex_TotalAmount ; index++)
	{
		m_HandJointIDs[index] = (JointID)(-1);
		m_HandAttachmentIndices[index] = -1;
	}	
}


ModuleInstanceJoints::~ModuleInstanceJoints()
{
}


// ============================================================================
//	Setup the husk formation controller.
//
//	In,out:		Pointer to the owner instance in which this object is stored
//				(NULL is invalid!)
//
void ModuleInstanceJoints::Setup(MastermindModuleInstance* ownerInstance)
{
	assert(ownerInstance != NULL);
	m_OwnerInstance = ownerInstance;

	LinkWithJoints();
	LinkWithAttachments();
}


// ============================================================================
//	The module instance in being destroyed.
//
void ModuleInstanceJoints::Destroy()
{
}


void ModuleInstanceJoints::Serialize(TSerialize ser)
{
	ser.BeginGroup("ModuleInstanceJoints");
	
	uint32 formationJointsAmount = (uint32)m_FormationJoints.size();
	ser.Value("FormationJointsAmount", formationJointsAmount);
	m_FormationJoints.resize(formationJointsAmount);
	ModuleInstanceFormationJointInfos::iterator formationJointIter;
	ModuleInstanceFormationJointInfos::iterator formationJointEndIter = m_FormationJoints.end();
	for (formationJointIter = m_FormationJoints.begin() ;
		formationJointIter != formationJointEndIter ; 
		++formationJointIter)
	{
		formationJointIter->Serialize(ser);
	}

	ser.Value("InverseHuskRootJointTranslation", m_InverseHuskRootJointTranslation);
		
	assert(false); // TODO!

	if (ser.IsReading())
	{
		LinkWithJoints();
	}

	ser.EndGroup();
}


// ============================================================================
//	Progress the husk formation controller.
//
//	In:		The amount of time that has passed since the last update (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceJoints::Update(const float frameTime)
{
	FUNCTION_PROFILER(GetISystem(), PROFILE_AI);

	UpdateAllFormationJoints();
	UpdateAllHuskAnimationJoints();
}


// ============================================================================
//	Start performing husk reassignments.
//
//	Also see: AssignHuskToFormationJoint()
//
//	In:		How long it should take to perform the reassignments (>= 0.0f)
//			(in seconds).
//
void ModuleInstanceJoints::PerformHuskReassignment(const float duration)
{
	assert(duration >= 0.0f);
	m_JointTransitionStartTime = gEnv->pTimer->GetCurrTime();
	m_JointTransitionDuration = duration;
}


// ============================================================================
//	Assign a Husk to a (possibly) new formation joint.
//
//	In:		The husk assignment.
//
//	Returns:	True if the husk was reassigned to a different formation joint;
//				otherwise false.
//
bool ModuleInstanceJoints::AssignHuskToFormationJoint(
	const ModuleInstanceHuskFormationJointAssignmentEntry& assignment)
{
	assert(m_OwnerInstance != NULL);

	ModuleInstanceHuskInfos::iterator huskInfoIter = m_OwnerInstance->FindHuskEntityIter(assignment.m_EntityID);
	if (huskInfoIter == m_OwnerInstance->GetHuskEntityEndIter())
	{
		return false;
	}

	if (huskInfoIter->m_FormationJointIndex == assignment.m_FormationJointIndex)
	{
		return false;
	}

	ModuleInstanceFormationJointTransitionInfo& transInfo = huskInfoIter->m_FormationTransitionInfo;		
	switch (transInfo.m_State)
	{
	case JointTransState_None:		
		transInfo.m_FromFormationJointIndex = huskInfoIter->m_FormationJointIndex;
		transInfo.m_State = JointTransState_FromJoint;
		break;

	case JointTransState_FromJoint:
		// Interpolating between 3 joints makes no sense, so just interpolate from 
		// the last known position.		
		transInfo.m_FromLocalPose = huskInfoIter->m_FormationLocalPose;
		assert(transInfo.m_FromLocalPose.IsValid());
		transInfo.m_FromLocalPosStartInterpol = GetJointTransitionInterpol();
		transInfo.m_State = JointTransState_FromLocalPos;
		break;

	case JointTransState_FromLocalPos:
		// Note: We just interpolate from the current position of the Husk.
		transInfo.m_FromLocalPose = huskInfoIter->m_FormationLocalPose;
		assert(transInfo.m_FromLocalPose.IsValid());
		transInfo.m_FromLocalPosStartInterpol = GetJointTransitionInterpol();
		transInfo.m_State = JointTransState_FromLocalPos;
		break;

	default:
		// We should never get here!
		assert(false);
		return false;
	}

	huskInfoIter->m_FormationJointIndex = assignment.m_FormationJointIndex;

	return true;
}


// ============================================================================
//	Get a joint from the Mastermind's skeleton.
//
//	In:		The joint name (case-sensitive!) (NULL is invalid!)
//
//	Returns:	The corresponding joint ID or -1 if it could not be found (a
//				warning will have been reported).
//
JointID ModuleInstanceJoints::GetJointIDByName(const char* jointName) const
{
	assert(m_OwnerInstance != NULL);
	IDefaultSkeleton* skeletonPose = m_OwnerInstance->GetCharacterModelSkeleton();
	if (skeletonPose == NULL) 
	{ 
		assert(false); 
		return (JointID)-1; 
	} 

	return GetJointIDByName(*skeletonPose, jointName);
}


// ============================================================================
//	Get an attachment index from the Mastermind's attachment manager.
//
//	In:		The attachment manager (NULL is invalid!)
//	In:		The name of the attachment.
//
//	Returns:	The index of the attachment or -1 if it could not be found.
//
int32 ModuleInstanceJoints::GetAttachmentIndexByName(IAttachmentManager* attachmentManager, const char* attachmentName) const
{
	assert(attachmentManager != NULL);

	const int32 attachmentIndex = attachmentManager->GetIndexByName(attachmentName);
	if (attachmentIndex == -1)
	{
		CryLog("ModuleInstanceJoints::GetAttachmentIndexByName(): Unable to find attachment '%s'.", attachmentName);
	}
	return attachmentIndex;
}



// ============================================================================
//	Retrieve a joint position in world-space.
//
//	In:		    The joint ID (-1 will abort!)
//	Out:	    The position of the joint in world-space (NULL is invalid!)
//
//	Returns:	True if a pose was returned; otherwise false.
//
bool ModuleInstanceJoints::RetrieveJointWorlPos(JointID jointID, Vec3* worldPos) const
{
	assert(worldPos != NULL);

	assert(m_OwnerInstance != NULL);
	ISkeletonPose* skeletonPose = m_OwnerInstance->GetSkeletonPose();
	if (skeletonPose == NULL)
	{
		CryLogAlways("Mastermind model missing?");
		assert(false);
		return false;
	}

	IEntity* entity = m_OwnerInstance->GetEntity();
	assert(entity != NULL);

	const Matrix34& worldMatrix = entity->GetWorldTM();

	const QuatT& bonePose = skeletonPose->GetAbsJointByID(jointID);
	if (!bonePose.IsValid())
	{
		assert(false);
		return false;
	}

	*worldPos = worldMatrix.TransformPoint(bonePose.t);			
	return true;
}	


// ============================================================================
//	Get the formation joint index that is linked with a skeleton joint.
//
//	In:		The joint ID (-1 will abort!)
//
//	Returns:	The formation joint index that is linked with the specified
//				joint ID or -1 if none.
//
FormationJointIndex ModuleInstanceJoints::GetFormationJointIndexByJointID(const JointID jointID) const
{
	if (jointID < 0)
	{
		return (FormationJointIndex)-1;
	}

	FormationJointIndex index;
	FormationJointIndex size = (FormationJointIndex)m_FormationJoints.size();
	for (index = 0 ; index < size ; index++)
	{
		if (m_FormationJoints[index].m_JointID == jointID)
		{
			return index;
		}		
	}

	return (FormationJointIndex)-1;
}


// ============================================================================
//	Retrieve all the Husk entity IDs that are linked with a certain formation 
//	joint index.
//
//	In:		The formation joint index (< 0 will abort!)
//	Out:	The container for all the entity IDs (NULL will abort!)
//
void ModuleInstanceJoints::RetrieveHuskEntitiesLinkedWithFormationJointIndex(
	const FormationJointIndex formationJointIndex,
	ModuleInstanceHuskEntityIDs* huskEntityIDs) const
{	
	if (huskEntityIDs == NULL)
	{
		assert(false);
		return;
	}

	huskEntityIDs->Clear();

	if (formationJointIndex < 0)
	{
		return;
	}

	assert(m_OwnerInstance != NULL);

	const ModuleInstanceHuskInfos& huskEntities = m_OwnerInstance->GetHuskInfos();

	ModuleInstanceHuskInfos::const_iterator iter;
	ModuleInstanceHuskInfos::const_iterator endIter = huskEntities.end();
	for (iter = huskEntities.begin() ; iter != endIter ; ++iter)
	{
		if (iter->m_FormationJointIndex == formationJointIndex)
		{
			huskEntityIDs->Add(iter->m_EntityID);
		}
	}
}


// ============================================================================
//	Get the position of a formation joint (in local-space).
//
//	In:		The formation joint index (< 0 will abort!)
//
//	Returns:	The formation joint position in the local-space of the entity
//				or NULL if it could not be obtained.
//
const Vec3* ModuleInstanceJoints::GetFormationJointLocalPos(
	const FormationJointIndex formationJointIndex) const
{
	if (formationJointIndex < 0)
	{
		return NULL;
	}

	return &(m_FormationJoints[formationJointIndex].m_LocalPose.t);
}


// ============================================================================
//	Retrieve the position of a formation joint (in world-space).
//
//	In:		The formation joint index (< 0 will abort!)
//	Out:	The position of the joint in world-space (NULL is invalid!)
//
//	Returns:	True if a world-space position was returned; otherwise false.
//
bool ModuleInstanceJoints::RetrieveFormationJointWorldPos(
	const FormationJointIndex formationJointIndex, Vec3* resultWorldPos) const
{
	assert(resultWorldPos != NULL);

	if (formationJointIndex < 0)
	{
		return false;
	}

	assert(m_OwnerInstance != NULL);

	*resultWorldPos = m_OwnerInstance->GetEntity()->GetWorldTM().TransformPoint(m_FormationJoints[formationJointIndex].m_LocalPose.t);
	return true;
}


// ============================================================================
//	Synchronize the husk joint translation.
//
//	This function should be called to place the Husk entities with their root
//	bones at their pivot.
//
void ModuleInstanceJoints::SyncHuskJointTranslation(IEntity* entity)
{
	assert(entity != NULL);

	if (m_InverseHuskRootJointTranslation.IsZero())
	{
		const Vec3 jointOffset = RetrieveEntityJointTranslation(entity, g_HuskPivotJointName);
		m_InverseHuskRootJointTranslation = -jointOffset;
	}
}


// ============================================================================
//	Retrieve the translation of a joint of an entity's model.
//
//	In:		The target entity (NULL is invalid!)
//	In:		The joint name (case-sensitive) (NULL is invalid!)
//	Out:	The joint ID that corresponds with the joint name (NULL will ignore).
//			If the joint could not be found then -1 will be returned.
//
//	Returns:	The translation vector (in local-space).
//
Vec3 ModuleInstanceJoints::RetrieveEntityJointTranslation(
	IEntity* entity, const char* jointName, JointID* correspondingJointID /* = NULL */) const
{
	assert(entity != NULL);
	assert(jointName != NULL);

	if (correspondingJointID != NULL)
	{
		*correspondingJointID = (JointID)-1;
	}

	assert(m_OwnerInstance != NULL);
	IDefaultSkeleton& rIDefaultSkeleton = *m_OwnerInstance->GetCharacterModelSkeleton(entity);
	ISkeletonPose* skeletonPose = m_OwnerInstance->GetSkeletonPose(entity);
	if (skeletonPose == NULL)
	{
		CRY_ASSERT_MESSAGE(false, "ModuleInstanceJoints::RetrieveEntityRootJointTranslation(): Entity has no model!?");
		assert(false);
		return Vec3(ZERO);
	}

	JointID jointID = rIDefaultSkeleton.GetJointIDByName(jointName);
	if (jointID < 0)
	{
		CryLog("ModuleInstanceJoints::RetrieveEntityRootJointTranslation(): Entity has no joint named '%s'!", jointName);
		assert(false);
		return Vec3(ZERO);
	}

	if (correspondingJointID != NULL)
	{
		*correspondingJointID = jointID;
	}
	return skeletonPose->GetAbsJointByID(jointID).t;
}


// ============================================================================
//	Retrieve the translation of a joint of an entity's model.
//
//	In:		The target entity (NULL is invalid!)
//	In:		The joint name (case-sensitive) (NULL is invalid!)
//
//	Returns:	The translation vector (in local-space).
//
Vec3 ModuleInstanceJoints::RetrieveEntityJointTranslation(
	IEntity* entity, const JointID jointID) const
{
	assert(entity != NULL);

	assert(m_OwnerInstance != NULL);
	ISkeletonPose* skeletonPose = m_OwnerInstance->GetSkeletonPose(entity);
	if (skeletonPose == NULL)
	{
		CRY_ASSERT_MESSAGE(false, "ModuleInstanceJoints::RetrieveEntityRootJointTranslation(): Entity has no model!?");
		assert(false);
		return Vec3(ZERO);
	}

	if (jointID < 0)
	{
		CryLog("ModuleInstanceJoints::RetrieveEntityRootJointTranslation(): Entity has no joint with ID %i!", jointID);
		assert(false);
		return Vec3(ZERO);
	}

	return skeletonPose->GetAbsJointByID(jointID).t;
}


// ============================================================================
//	Find an unused husk formation joint.
//
//	Returns:	The found formation joint index or -1 if none is available.
//
FormationJointIndex ModuleInstanceJoints::FindUnusedFormationJoint() const
{
	// Ugly implementation for now that does a brute force search.
	FormationJointIndex index;
	FormationJointIndex size = (FormationJointIndex)m_FormationJoints.size();
	for (index = 0 ; index < size ; index++)
	{
		if (FindHuskUsingFormationJoint(index) < 0)
		{
			return index;
		}
	}

	return (FormationJointIndex)-1;
}


// ============================================================================
//	Find a formation joint that has the least amount of Husks assigned to it.
//
//	Returns:	The found formation joint index or -1 if none is available.
//
FormationJointIndex ModuleInstanceJoints::FindLeastUsedFormationJoint() const
{
	int leastUsedAmount = CountAmountOfHusksUsingFormationJoint(0);
	FormationJointIndex leastUsedIndex = (FormationJointIndex)0;

	// Ugly implementation for now that does a brute force search.
	int usedAmount;
	FormationJointIndex index;
	FormationJointIndex size = (FormationJointIndex)m_FormationJoints.size();
	for (index = 1 ; index < size ; index++)
	{
		usedAmount = CountAmountOfHusksUsingFormationJoint(index);
		if (usedAmount < leastUsedAmount)
		{
			leastUsedAmount = usedAmount;
			leastUsedIndex = index;
		}
	}

	return leastUsedIndex;
}


// ============================================================================
//	Try to retrieve the formation pose for a Husk linked to a joint.
//
//	In:		The Husk entity (NULL is invalid!)
//	In:		The formation information.
//	In:		The index of the husk in the formation (>= 0).
//	Out:	The resulting position (in world-space) (NULL is invalid!)
//	Out:	The resulting orientation (in world-space) (NULL is invalid!)
//
//	Returns:	True if successful; otherwise false (the Husk may not be
//				attached to a joint!)
//	
bool ModuleInstanceJoints::RetrieveHuskFormationPoseFromJoint(
	IEntity* entity,
	ModuleInstanceHuskInfo& huskInfo,
	const ModuleInstanceFormationInfo& formationInfo,
	const size_t formationIndex,
	Vec3* resultPos, Quat* resultOrientation) const
{
#if !defined(MASTERMIND_ANIMATION_CONTROLLED_HUSK_FORMATION)
	return false;
#else
	if (huskInfo.m_FormationJointIndex < 0)
	{
		return false;
	}

	const float interpol = GetJointTransitionInterpol();

	Vec3 destPos;
	if (!InterpolateFormationJointPoseForHusk(huskInfo,
		formationInfo, interpol, &destPos, resultOrientation))
	{
		return false;
	}

	// This is just for testing with more Husks than we have bones.
	const int usedCount = CountAmountOfHusksUsingFormationJoint(huskInfo.m_FormationJointIndex);
	if (usedCount > 1)
	{
		const int userIndex = GetHuskUserIndexForFormationJoint(entity->GetId());
		const float angle = ((float)userIndex / (float)usedCount) * gf_PI2;

		Vec3 rightNormal;
		Vec3 upNormal;
		assert(m_OwnerInstance != NULL);
		IAIObject* attentionTarget = m_OwnerInstance->GetAttentionTarget();
		if (attentionTarget != NULL)
		{
			upNormal.Set(0.0f, 0.0f, 1.0f);
			Vec3 forwardNormal = attentionTarget->GetPos() - destPos;
			forwardNormal.z = 0.0f;
			forwardNormal.NormalizeSafe();
			rightNormal = forwardNormal.Cross(upNormal);
		}
		else
		{
			rightNormal = resultOrientation->GetColumn0();
			upNormal = resultOrientation->GetColumn2();
		}

		float sinAngle, cosAngle;
		sincos_tpl(angle, &sinAngle, &cosAngle);			

		const Vec3 offsetVector = 
			(rightNormal * sinAngle * g_HuskFormationSharingSpacingDistance) + 
			(upNormal * cosAngle * g_HuskFormationSharingSpacingDistance);

		destPos += offsetVector;
	}

	const Vec3 oldPos = entity->GetPos();
	const Vec3 towardsDestDir = destPos - oldPos;
	*resultPos = oldPos + (towardsDestDir * huskInfo.m_MovementSmoothingFactor);
	return true;
#endif
}


// ============================================================================
//	Get the animation joints for a specific formation joint.
//
//	In:		The formation joint index (an invalid index will abort!)
//
//	Returns:	The corresponding animation joints or NULL if none could be
//				obtained.
//
const MasterminInstanceAnimationHuskJoints* ModuleInstanceJoints::GetAnimationJointsForFormationJoint(
	const FormationJointIndex formationJointIndex) const
{
	if ((formationJointIndex < 0) || (formationJointIndex >= (FormationJointIndex)m_FormationJoints.size()))
	{
		return NULL;
	}

	const JointID jointID = m_FormationJoints[formationJointIndex].m_JointID;
	return GetAnimationJointsForPivotJoint(jointID);
}


// ============================================================================
//	Retrieve the current world-space positions of the Mastermind's hands.
//
//	Out:	Return-value: The Mastermind hand information (NULL is invalid!)
//
void ModuleInstanceJoints::RetrieveMastermindHandsInfo(
	ModuleInstanceHandsInfo* handInfo) const
{
	assert(handInfo != NULL);

	assert(m_OwnerInstance != NULL);
	ISkeletonPose* skeletonPose = m_OwnerInstance->GetSkeletonPose();
	if (skeletonPose == NULL)
	{
		CryLogAlways("Mastermind model missing?");
		assert(false);
		return;
	}

	IEntity* entity = m_OwnerInstance->GetEntity();
	assert(entity != NULL);
	ICharacterInstance* characterInstance = entity->GetCharacter(0);
	IF_UNLIKELY (characterInstance == NULL)
	{
		CRY_ASSERT_MESSAGE(false, "ModuleInstanceJoints::RetrieveMastermindHandsInfo(): Entity has no character instance!?");
		return;
	}
	IAttachmentManager* attachmentManager = characterInstance->GetIAttachmentManager();
	IF_UNLIKELY (attachmentManager == NULL)
	{
		CRY_ASSERT_MESSAGE(false, "ModuleInstanceJoints::RetrieveMastermindHandsInfo(): Entity has no attachment manager!?");
		return;
	}

	const Matrix34& worldMatrix = entity->GetWorldTM();

	int handIndex;
	for (handIndex = 0 ; handIndex < MastermindHandIndex_TotalAmount ; handIndex++)
	{
		IAttachment* attachment =  attachmentManager->GetInterfaceByIndex(m_HandAttachmentIndices[handIndex]);
		if (attachment != NULL)
		{
			const QuatTS& attachmentScaledPose = attachment->GetAttWorldAbsolute();
			handInfo->m_HandPos[handIndex] = attachmentScaledPose.t;
		}
		else
		{
			const QuatT& bonePose = skeletonPose->GetAbsJointByID(m_HandJointIDs[handIndex]);	
			if (bonePose.IsValid())
			{
				handInfo->m_HandPos[handIndex] = worldMatrix.TransformPoint(bonePose.t);			
			}
			else
			{
				assert(false);
				handInfo->m_HandPos[handIndex].zero();
			}
		}
	}	
}


// ============================================================================
//	Link with all the joints in the actor.
//
void ModuleInstanceJoints::LinkWithJoints()
{
	assert(m_OwnerInstance != NULL);

	m_FormationJoints.clear();
	m_FormationJoints.reserve(g_MaxHusksAmount);

	const IDefaultSkeleton* skeletonPose = m_OwnerInstance->GetCharacterModelSkeleton();
	if (skeletonPose == NULL) 
	{ 
		CRY_ASSERT_MESSAGE(false, "ModuleInstanceJoints::LinkWithJoints(): Entity has no joints!?"); 
		return;
	} 

	stack_string huskPivotJointName;
	int jointIndex;
	int jointNameNumber;
	for (jointIndex = 0 ; jointIndex < g_MastermindHuskJointAmount ; jointIndex++)
	{
		jointNameNumber = jointIndex + 1;

		huskPivotJointName.Format(g_MastermindHuskJointNameTemplatePivot, jointNameNumber);

		LinkFormationJoint(*skeletonPose, huskPivotJointName.c_str());
		LinkAllHuskAnimationJoints(m_HuskAnimationJoinsts[jointIndex], *skeletonPose, huskPivotJointName.c_str(), jointNameNumber);
	}

	// We need hand joints for specific effects.
	assert(MastermindHandIndex_TotalAmount == 4);
	m_HandJointIDs[0] = GetJointIDByName(*skeletonPose, g_MastermindHandJointName1);
	m_HandJointIDs[1] = GetJointIDByName(*skeletonPose, g_MastermindHandJointName2);
	m_HandJointIDs[2] = GetJointIDByName(*skeletonPose, g_MastermindHandJointName3);
	m_HandJointIDs[3] = GetJointIDByName(*skeletonPose, g_MastermindHandJointName4);
}


// ============================================================================
//	Link with all the attachments in the actor.
//
void ModuleInstanceJoints::LinkWithAttachments()
{
	assert(m_OwnerInstance != NULL);

	IEntity* entity = m_OwnerInstance->GetEntity();	
	IF_UNLIKELY (entity == NULL)
	{
		return;
	}
	ICharacterInstance* characterInstance = entity->GetCharacter(0);
	IF_UNLIKELY (characterInstance == NULL)
	{
		CRY_ASSERT_MESSAGE(false, "ModuleInstanceJoints::LinkWithAttachments(): Entity has no character instance!?");
		return;
	}
	IAttachmentManager* attachmentManager = characterInstance->GetIAttachmentManager();
	IF_UNLIKELY (attachmentManager == NULL)
	{
		CRY_ASSERT_MESSAGE(false, "ModuleInstanceJoints::LinkWithAttachments(): Entity no attachment manager!?");
		return;
	}

	m_HandAttachmentIndices[MastermindHandIndex_UpperRight] = GetAttachmentIndexByName(attachmentManager, g_MastermindAttachmentName_HandUpperRight);
	m_HandAttachmentIndices[MastermindHandIndex_UpperLeft]  = GetAttachmentIndexByName(attachmentManager, g_MastermindAttachmentName_HandUpperLeft);
	m_HandAttachmentIndices[MastermindHandIndex_LowerRight] = GetAttachmentIndexByName(attachmentManager, g_MastermindAttachmentName_HandLowerRight);
	m_HandAttachmentIndices[MastermindHandIndex_LowerLeft]  = GetAttachmentIndexByName(attachmentManager, g_MastermindAttachmentName_HandLowerLeft);
}


// ============================================================================
//	Link with a joint for a Husk formation.
//
//	In:		The skeleton pose of the entity (NULL is invalid!)
//	In:		The joint name (case-sensitive!) (NULL is invalid!)
//
void ModuleInstanceJoints::LinkFormationJoint(const IDefaultSkeleton& rIDefaultSkeleton, const char* jointName)
{
	assert(jointName != NULL);

	ModuleInstanceFormationJointInfo newJointInfo;
	newJointInfo.m_JointID = rIDefaultSkeleton.GetJointIDByName(jointName);
	if (newJointInfo.m_JointID < 0)
	{
		CryLog("ModuleInstanceJoints::LinkFormationJoint(): Mastermind is missing joint named '%s'!", jointName);
		assert(false);
		return;
	}

	m_FormationJoints.push_back(newJointInfo);
}


// ============================================================================
//	Link with the animation joints for a single husk slot in the formation.
//
//	In, out:	The husk joints container.
//	In:			The skeleton from which to extract the joints (NULL is invalid!)
//	In:			The name of the pivot joint (NULL is invalid!)
//	In:			The joint name number.
//
void ModuleInstanceJoints::LinkAllHuskAnimationJoints(
	MasterminInstanceAnimationHuskJoints& huskAniJoints,
	const IDefaultSkeleton& skeletonPose,
	const char* pivotJointName,
	const int jointNameNumber)
{
	assert(pivotJointName != NULL);

	const JointID jointID = skeletonPose.GetJointIDByName(pivotJointName);
	huskAniJoints.m_PivotJointID = jointID;
	if (jointID < 0)
	{
		CryLog("ModuleInstanceJoints::LinkAllHuskAnimationJoints(): Mastermind is missing joint named '%s'!", pivotJointName);
		assert(false);
		return;
	}

	stack_string jointName;

	jointName.Format(g_MastermindHuskJointNameTemplateUpper, jointNameNumber);
	LinkHuskAnimationJoint(huskAniJoints, skeletonPose, jointName, HuskAnimationJoint_Upper);
	jointName.Format(g_MastermindHuskJointNameTemplateLower, jointNameNumber);
	LinkHuskAnimationJoint(huskAniJoints, skeletonPose, jointName, HuskAnimationJoint_Lower);
	jointName.Format(g_MastermindHuskJointNameTemplateLeft, jointNameNumber);
	LinkHuskAnimationJoint(huskAniJoints, skeletonPose, jointName, HuskAnimationJoint_Left);
	jointName.Format(g_MastermindHuskJointNameTemplateRight, jointNameNumber);
	LinkHuskAnimationJoint(huskAniJoints, skeletonPose, jointName, HuskAnimationJoint_Right);		
}


// ============================================================================
//	Link with the animation joints for a single husk slot in the formation.
//
//	In, out:	The husk joints container.
//	In:			The skeleton from which to extract the joints (NULL is invalid!)
//	In:			The name of the pivot joint (NULL is invalid!)
//	In:			The animation joint index.
//
void ModuleInstanceJoints::LinkHuskAnimationJoint(
	MasterminInstanceAnimationHuskJoints& huskAniJoints,
	const IDefaultSkeleton& skeletonPose,
	const char* jointName,
	const HuskAnimationJoint animationJointIndex)
{
	assert(jointName != NULL);

	const JointID jointID = skeletonPose.GetJointIDByName(jointName);
	huskAniJoints.m_AniJointIDs[animationJointIndex] = jointID;
	if (jointID < 0)
	{
		CryLog("ModuleInstanceJoints::LinkHuskAnimationJoint(): Mastermind is missing joint named '%s'!", jointName);
		assert(false);
		return;
	}	
}


// ============================================================================
//	Update all formation joints and perform transitions when needed.
//
void ModuleInstanceJoints::UpdateAllFormationJoints()
{
	FUNCTION_PROFILER(GetISystem(), PROFILE_AI);

	const float interpol = GetJointTransitionInterpol();
	if (interpol >= 1.0f)
	{	// Interpolation has been completed.
		m_JointTransitionDuration = -1.0f;
	}

	assert(m_OwnerInstance != NULL);
	ISkeletonPose* skeletonPose = m_OwnerInstance->GetSkeletonPose();
	if (skeletonPose == NULL)
	{
		CryLogAlways("Mastermind model missing?");
		assert(false);
		return;
	}

	ModuleInstanceFormationJointInfos::iterator jointIter;
	ModuleInstanceFormationJointInfos::iterator jointEndIter = m_FormationJoints.end();
	for (jointIter = m_FormationJoints.begin() ; jointIter != jointEndIter ; ++jointIter)
	{
		UpdateFormationJoint(&(*jointIter), skeletonPose);
	}
}


// ============================================================================
//	Update all the joints where the Husk extract their animation from.
//
void ModuleInstanceJoints::UpdateAllHuskAnimationJoints()
{
	FUNCTION_PROFILER(GetISystem(), PROFILE_AI);

	assert(m_OwnerInstance != NULL);
	ISkeletonPose* skeletonPose = m_OwnerInstance->GetSkeletonPose();
	if (skeletonPose == NULL)
	{
		CryLogAlways("Mastermind model missing?");
		assert(false);
		return;
	}

	int huskJointsIndex;
	for (huskJointsIndex = 0 ; huskJointsIndex < g_MastermindHuskJointAmount ; huskJointsIndex++)
	{
		UpdateHuskAnimationJoints(m_HuskAnimationJoinsts[huskJointsIndex], skeletonPose);
	}
}


// ============================================================================
//	Count the amount of Husks that are using a specific formation joint.
//
//	In:		The formation joint index (an invalid index will abort!).
//
//	Returns:	The amount of Husks using this joint.
//
int ModuleInstanceJoints::CountAmountOfHusksUsingFormationJoint(FormationJointIndex jointIndex) const
{
	assert(m_OwnerInstance != NULL);

	const ModuleInstanceHuskInfos& huskEntities = m_OwnerInstance->GetHuskInfos();

	int count = 0;

	ModuleInstanceHuskInfos::const_iterator iter;
	ModuleInstanceHuskInfos::const_iterator endIter = huskEntities.end();
	for (iter = huskEntities.begin() ; iter != endIter ; ++iter)
	{
		if (iter->m_FormationJointIndex == jointIndex)
		{
			count++;
		}
	}

	return count;
}


// ============================================================================
//	Determine the n-th user index of a Husk and its joint.
//
//	In:		The entity ID of the Husk.
//
//	Returns:	The user index (>= 0) or -1 if an error occured.
//
int ModuleInstanceJoints::GetHuskUserIndexForFormationJoint(const EntityId entityID) const
{
	assert(m_OwnerInstance != NULL);	

	ModuleInstanceHuskInfos::const_iterator huskIter = m_OwnerInstance->FindHuskEntityIter(entityID);
	if (huskIter == m_OwnerInstance->GetHuskEntityEndIter())
	{
		return -1;
	}

	const ModuleInstanceHuskInfos& huskEntities = m_OwnerInstance->GetHuskInfos();

	const FormationJointIndex jointIndex = huskIter->m_FormationJointIndex;

	int userIndex = 0;

	ModuleInstanceHuskInfos::const_iterator iter;
	ModuleInstanceHuskInfos::const_iterator endIter = huskEntities.end();
	for (iter = huskEntities.begin() ; iter != endIter ; ++iter)
	{
		if (iter->m_FormationJointIndex == jointIndex)
		{
			if (iter->m_EntityID == entityID)
			{
				break;
			}

			userIndex++;
		}
	}

	return userIndex;
}


// ============================================================================
//	Find the Husk that is linked with a specific formation joint.
//
//	In:		The formation joint index (an invalid index will abort!)
//
//	Returns:	The index of the Husk in m_HuskEntities that is linked to the
//				specified formation joint, or -1 if none could be found.
//
int ModuleInstanceJoints::FindHuskUsingFormationJoint(const FormationJointIndex jointIndex) const
{
	assert(m_OwnerInstance != NULL);

	const ModuleInstanceHuskInfos& huskEntities = m_OwnerInstance->GetHuskInfos();

	size_t index, size = huskEntities.size();
	for (index = 0u ; index < size ; index++)
	{
		if (huskEntities[index].m_FormationJointIndex == jointIndex)
		{
			return (int)index;
		}
	}
	return -1;
}


// ============================================================================
//	Interpolate a formation joint pose for a Husk (if needed).
//
//	In:		The husk information.
//	In:		The formation information.
//	In:		The interpolator (in the range of [0.0f .. 1.0f], with 1.0f = no 
//			interpolation needed).
//	Out:	The resulting position (in world-space) (NULL is invalid!)
//	Out:	The resulting orientation (in world-space) (NULL is invalid!)
//
//	Returns:	True if successful; otherwise false (the Husk may not be
//				attached to a joint!)
//	
bool ModuleInstanceJoints::InterpolateFormationJointPoseForHusk(
	ModuleInstanceHuskInfo& huskInfo,
	const ModuleInstanceFormationInfo& formationInfo,
	const float interpol,
	Vec3* resultWorldPos, Quat* resultWorldOrientation) const
{
	assert(resultWorldPos != NULL);
	assert(resultWorldOrientation != NULL);

	QuatT toLocalPose;
	if (!RetrieveLocalFormationJointPose(huskInfo.m_FormationJointIndex,
		&toLocalPose))
	{
		return false;
	}

	QuatT resultLocalPose;

	ModuleInstanceFormationJointTransitionInfo& transitionInfo = huskInfo.m_FormationTransitionInfo;
	switch (transitionInfo.m_State)
	{
	case JointTransState_None:		
		resultLocalPose = toLocalPose;
		break;

	case JointTransState_FromJoint:
		{
			if (interpol >= 1.0f)
			{	// Interpolation completed.
				resultLocalPose = toLocalPose;
				transitionInfo.m_State = JointTransState_None;
				break;
			}

			QuatT fromLocalPose;
			if (!RetrieveLocalFormationJointPose(transitionInfo.m_FromFormationJointIndex, &fromLocalPose))
			{	// If we fail here then we transitioned from a formation joint that no longer exists?!
				assert(false);
				return false;
			}

			resultLocalPose.t.SetLerp(fromLocalPose.t, toLocalPose.t, interpol);
			resultLocalPose.q.SetSlerp(fromLocalPose.q, toLocalPose.q, interpol);
		}
		break;

	case JointTransState_FromLocalPos:
		{
			if (interpol >= 1.0f)
			{	// Interpolation completed.
				resultLocalPose = toLocalPose;
				transitionInfo.m_State = JointTransState_None;
				break;
			}

			resultLocalPose.t.SetLerp(transitionInfo.m_FromLocalPose.t, toLocalPose.t, interpol);
			resultLocalPose.q.SetSlerp(transitionInfo.m_FromLocalPose.q, toLocalPose.q, interpol);
		}
		break;

	default:
		// We should never get here!
		assert(false);
		return false;
	}

	if (!resultLocalPose.IsValid())
	{
		return false;
	}

	huskInfo.m_FormationLocalPose = resultLocalPose;

	assert(m_OwnerInstance != NULL);
	
	*resultWorldPos = m_OwnerInstance->GetFormationWorldTransform().TransformPoint(resultLocalPose.t) + m_InverseHuskRootJointTranslation;	
	*resultWorldOrientation = m_OwnerInstance->GetFormationWorldRotation() * resultLocalPose.q;

	// Debug code for when we don't want any manipulation of the formation rotation.
	// IEntity* entity = GetEntity();
	// assert(entity != NULL);
	// *resultWorldPos = entity->GetWorldTM().TransformPoint(resultLocalPose.t) + m_OwnerInstance->m_InverseHuskRootJointTranslation;
	// *resultWorldOrientation = entity->GetWorldRotation() * resultLocalPose.q;
	return true;	
}


// ============================================================================
//	Retrieve the local-space pose of a formation joint.
//
//	In:		The joint formation index (an invalid index will abort!)
//	Out:	The position in the local-space of the entity (NULL is invalid!)
//	Out:	The orientation in the local-space of the entity (NULL is invalid!)
//
//	Returns:	True if a pose was returned; otherwise false.
//
bool ModuleInstanceJoints::RetrieveLocalFormationJointPose(
	const FormationJointIndex jointIndex,
	QuatT *resultLocalPose) const
{
	assert(resultLocalPose != NULL);	

	JointID jointID = m_FormationJoints[jointIndex].m_JointID;
	if (jointID < 0)
	{
		return false;
	}

	assert(m_OwnerInstance != NULL);
	ISkeletonPose* skeletonPose = m_OwnerInstance->GetSkeletonPose();
	if (skeletonPose == NULL)
	{
		assert(false);
		return false;
	}	
	const QuatT& bonePose = skeletonPose->GetAbsJointByID(jointID);	
	if (!bonePose.IsValid())
	{
		return false;
	}

	*resultLocalPose = bonePose;
	return true;	
}


// ============================================================================
//	Get a joint from a skeleton.
//
//	In:		The skeleton pose of the entity (NULL is invalid!)
//	In:		The joint name (case-sensitive!) (NULL is invalid!)
//
//	Returns:	The corresponding joint ID or -1 if it could not be found (a
//				warning will have been reported).
//
JointID ModuleInstanceJoints::GetJointIDByName(
	const IDefaultSkeleton& skeletonPose, const char* jointName) const
{
	assert(jointName != NULL);

	const JointID jointID = skeletonPose.GetJointIDByName(jointName);
	if (jointID < 0)
	{
		CryLog("ModuleInstanceJoints::GetJointIDByName(): Mastermind is missing joint named '%s'!", jointName);
		assert(false);
		return (JointID)(-1);
	}

	return jointID;
}


// ============================================================================
//	Update a single formation joint.
//
//	In,out:		The formation joint (NULL is invalid!)
//	In:			The skeleton pose where to obtain the joint poses from (NULL
//				is invalid!)
//
void ModuleInstanceJoints::UpdateFormationJoint(
	ModuleInstanceFormationJointInfo* jointInfo,
	ISkeletonPose* skeletonPose)
{
	assert(skeletonPose != NULL);

	QuatT toPose;
	const JointID jointID = jointInfo->m_JointID;
	if (jointID >= 0)
	{
		jointInfo->m_LocalPose = skeletonPose->GetAbsJointByID(jointID);	
	}
	else
	{
		jointInfo->m_LocalPose.SetIdentity();		
	}	
}


// ============================================================================
//	Get the joint transition interpolator.
//
//	Returns:	The joint transition interpolator in the range of [0.0f .. 1.0f].
//
float ModuleInstanceJoints::GetJointTransitionInterpol() const
{
	if (m_JointTransitionDuration <= 0.0f)
	{	// No interpolation running.
		return 1.0f;
	}

	const float interpol = (gEnv->pTimer->GetCurrTime() - m_JointTransitionStartTime.GetSeconds()) / m_JointTransitionDuration;
	if (interpol >= 1.0f)
	{	// Interpolation has been completed.
		return 1.0f;
	}

	return interpol;
}


// ============================================================================
//	Update the animation joints for a single slot in the formation.
//
//	In,out:		The husk animation joints container.
//	In:			The skeleton pose from which to obtain the joint poses (NULL
//				is invalid!)
//
void ModuleInstanceJoints::UpdateHuskAnimationJoints(
	MasterminInstanceAnimationHuskJoints& huskJoints,
	ISkeletonPose* skeletonPose)
{
	assert(skeletonPose != NULL);

	int aniJointIndex;
	assert(HuskAnimationJoint_Upper == 0);
	for (aniJointIndex = HuskAnimationJoint_Upper ; aniJointIndex < HuskAnimationJoint_TotalAmount ; aniJointIndex++)
	{
		const JointID jointID = huskJoints.m_AniJointIDs[aniJointIndex];
		if (jointID >= 0)
		{
			huskJoints.m_AniJointPoses.m_AniJointRelPoses[aniJointIndex] = skeletonPose->GetRelJointByID(jointID);	
		}
		else
		{
			huskJoints.m_AniJointPoses.m_AniJointRelPoses[aniJointIndex].SetIdentity();
		}
	}
}


// ============================================================================
//	Get the animation joints that correspond to a pivot joint.
//
//	In:		The pivot joint ID (< 0 will abort!)
//
//	Returns:	The corresponding animation joints or NULL if none could be
//				obtained.
//
const MasterminInstanceAnimationHuskJoints* ModuleInstanceJoints::GetAnimationJointsForPivotJoint(
	const JointID pivotJointID) const
{
	if (pivotJointID < 0)
	{
		return NULL;
	}

	const MasterminInstanceAnimationHuskJoints* entry;
	int aniJointIndex;
	for (aniJointIndex = 0 ; aniJointIndex < g_MastermindHuskJointAmount ; aniJointIndex++)
	{
		entry = &(m_HuskAnimationJoinsts[aniJointIndex]);
		if (entry->m_PivotJointID == pivotJointID)
		{
			return entry;
		}
	}

	return NULL;
}


} // namespace Mastermind
