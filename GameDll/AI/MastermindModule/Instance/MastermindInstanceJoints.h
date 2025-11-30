// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance - Joints.
// ====
// ==== This component handles all the joints of the Mastermind.
// ====
//


#pragma once

#if !defined(MastermindInstanceInstance_h)
#define MastermindInstanceInstance_h

#include "../MastermindConfig.h"

#include "ICryAnimation.h"

#include "MastermindInstanceShared.h"
#include "MastermindInstanceSupport.h"
#include "MastermindInstanceFormationJointInfo.h"
#include "../MastermindShared.h"

#include "../../../MastermindHusk/MastermindHuskShared.h"


namespace Mastermind
{

// Forward declarations:
class MastermindModuleInstance;
class ModuleInstanceFormationInfo;
class ModuleInstanceHuskInfo;


// The Mastermind joints controller.
class ModuleInstanceJoints
{
public:

	ModuleInstanceJoints();
	~ModuleInstanceJoints();

	// Life-time:
	void                                Setup(MastermindModuleInstance* ownerInstance);
	void                                Destroy();
	void                                Serialize(TSerialize ser);
	void                                Update(const float frameTime);

	// Formation management support:
	void                                PerformHuskReassignment(const float duration);
	bool                                AssignHuskToFormationJoint(const ModuleInstanceHuskFormationJointAssignmentEntry& assignment);

	// Joint management:	
	JointID                             GetJointIDByName(const char* jointName) const;
	int32                               GetAttachmentIndexByName(IAttachmentManager* attachmentManager, const char* attachmentName) const;
	bool                                RetrieveJointWorlPos(JointID jointID, Vec3* worldPos) const;
	FormationJointIndex                 GetFormationJointIndexByJointID(const JointID jointID) const;
	void                                RetrieveHuskEntitiesLinkedWithFormationJointIndex(const FormationJointIndex formationJointIndex, ModuleInstanceHuskEntityIDs* huskEntityIDs) const;
	const Vec3*                         GetFormationJointLocalPos(const FormationJointIndex formationJointIndex) const;
	bool                                RetrieveFormationJointWorldPos(const FormationJointIndex formationJointIndex, Vec3* resultWorldPos) const;	
	void                                SyncHuskJointTranslation(IEntity *newEntity);
	const Vec3&                         GetInverseHuskRootJointTranslation() const { return m_InverseHuskRootJointTranslation; }
	Vec3                                RetrieveEntityJointTranslation(IEntity* entity, const char* jointName, JointID* correspondingJointID = NULL) const;
	Vec3                                RetrieveEntityJointTranslation(IEntity* entity, const JointID jointID) const;

	// Formation joints:
	FormationJointIndex                 FindUnusedFormationJoint() const;
	FormationJointIndex                 FindLeastUsedFormationJoint() const;
	bool                                RetrieveHuskFormationPoseFromJoint(IEntity* entity,	ModuleInstanceHuskInfo& huskInfo, const ModuleInstanceFormationInfo& formationInfo,	const size_t formationIndex, Vec3* resultPos, Quat* resultOrientation) const;

	// Animation joints:
	const MasterminInstanceAnimationHuskJoints* GetAnimationJointsForFormationJoint(const FormationJointIndex formationJointIndex) const;

	// Mastermind hands:
	void                                RetrieveMastermindHandsInfo(ModuleInstanceHandsInfo* handInfo) const;


private:

	// Pointer to the module owner instance (or NULL if not initialized).
	MastermindModuleInstance*           m_OwnerInstance;

	// Information on all the joints used for the Husk formation.
	// We will link not link Husks directly with JoinIDs but use a
	// intermediary 'FormationJointIndex' for the following reasons:
	//	- It will be easier to introduce 'procedural' control points.
	//	- We can link multiple Husks onto a single joint in the skeleton.
	ModuleInstanceFormationJointInfos   m_FormationJoints;

	// The inverse Husk root joint translation vector.
	Vec3                                m_InverseHuskRootJointTranslation;

	// The joint IDs for all the hands of the Mastermind (-1 if undefined).
	JointID                             m_HandJointIDs[MastermindHandIndex_TotalAmount];
	
	// The attachment indices for all the attachments on the hands (-1 if undefined).
	int32                               m_HandAttachmentIndices[MastermindHandIndex_TotalAmount];

	// How long a joint transition should take (>= 0.0f) (if -1.0f then we
	// are not performing a transition).
	float                               m_JointTransitionDuration;

	// The time index at which a joint transition started.
	CTimeValue                          m_JointTransitionStartTime;	

	// All the additional Husk joints (these are used for animating them).
	MasterminInstanceAnimationHuskJoints m_HuskAnimationJoinsts[g_MastermindHuskJointAmount];


private:

	// Joint linking:
	void                                LinkWithJoints();
	void                                LinkWithAttachments();
	void                                LinkFormationJoint(const IDefaultSkeleton& skeletonPose, const char* jointName);	
	static void                         LinkAllHuskAnimationJoints(MasterminInstanceAnimationHuskJoints& huskAniJoints, const IDefaultSkeleton& skeletonPose, const char* pivotJointName, const int jointNameNumber);
	static void                         LinkHuskAnimationJoint(MasterminInstanceAnimationHuskJoints& huskAniJoints, const IDefaultSkeleton& skeletonPose, const char* jointName, const HuskAnimationJoint animationJointIndex);

	// Joint management:
	void                                UpdateAllFormationJoints();
	void                                UpdateAllHuskAnimationJoints();
	int                                 CountAmountOfHusksUsingFormationJoint(FormationJointIndex jointIndex) const;
	int                                 GetHuskUserIndexForFormationJoint(const EntityId entityID) const;
	int                                 FindHuskUsingFormationJoint(const FormationJointIndex jointIndex) const;
	bool                                InterpolateFormationJointPoseForHusk(ModuleInstanceHuskInfo& huskInfo, const ModuleInstanceFormationInfo& formationInfo, const float interpol, Vec3* resultWorldPos, Quat* resultWorldOrientation) const;
	bool                                RetrieveLocalFormationJointPose(const FormationJointIndex jointIndex, QuatT *resultLocalPose) const;	
	JointID                             GetJointIDByName(const IDefaultSkeleton& skeletonPose, const char* jointName) const;	
	inline void                         UpdateFormationJoint(ModuleInstanceFormationJointInfo* jointInfo, ISkeletonPose* skeletonPose);
	float                               GetJointTransitionInterpol() const;

	// Husk animation:
	void                                UpdateHuskAnimationJoints(MasterminInstanceAnimationHuskJoints& huskJoints, ISkeletonPose* skeletonPose);
	const MasterminInstanceAnimationHuskJoints* GetAnimationJointsForPivotJoint(const JointID pivotJointID) const;
};


}; // namespace Mastermind


#endif // !defined(MastermindInstanceInstance_h)