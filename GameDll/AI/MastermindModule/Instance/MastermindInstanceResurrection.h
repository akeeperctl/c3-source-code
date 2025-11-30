// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance -- Resurrection
// ====
// ==== All the resurrection related functionality for the Mastermind module
// ==== instance.
// ====
//


#pragma once

#if !defined(MastermindInstanceResurrection_h)
#define MastermindInstanceResurrection_h

#include "primitives.h"

#include "MastermindInstanceSupport.h"
#include "MastermindInstanceHuskInfo.h"
#include "../MastermindConfig.h"
#include "../Module/MastermindModuleShared.h"
#include "Effects/MastermindInstanceSimpleEffect.h"
#include "Effects/MastermindInstanceHandToEntityLinkedEffect.h"
#include "MastermindInstanceResurrectionSupport.h"

// Forward declarations:
class Agent;
struct IEntity;
namespace MastermindHusk
{
	class CMastermindHuskEntity;
}


namespace Mastermind
{

using namespace primitives;


// Forward declarations:
class MastermindModuleInstance;
class MastermindModuleInstanceConfig;


// All the functionality for performing a resurrection by the Mastermind.
class ModuleInstanceResurrection
{
public:

	// How the resurrection module would like to control the formation poses of all the
	// Husk entities.
	enum FormationPoseControl
	{		
		FormationPoseControl_NoMovementAllowed = 0,         // Strictly no movement is allowed.
		FormationPoseControl_ResurrectionControlledStrict,  // The resurrection controller will provide a pose that should never be overridden.
		FormationPoseControl_ResurrectionControlledLoose,   // The resurrection controller will provide a pose that is allowed to be overridden
		                                                    // if needed.
		FormationPoseControl_NotInControl                   // The resurrection controller is currently idle.
	};


public:

	ModuleInstanceResurrection();
	~ModuleInstanceResurrection();

	// Life-cycle:	
	void                                Setup(MastermindModuleInstance* ownerInstance);
	void                                Update(float frameTime);
	void						        Destroy();
	void                                Serialize(TSerialize ser);

	// Resurrection:
	IEntity*                            GetPreferredResurrectTargetEntity(const ResurrectionFilter resurrectionFilter);
	void								StartResurrection(const ResurrectionMode resurrectionMode);
	void								FinalizeResurrection();
	void								AbortResurrection();	
	EntityId                            GetResurrectionTargetEntityID() const;
	void                                SetResurrectionTargetEntityID(const EntityId entityID);
	void                                ResetResurrectionTargetEntityID();
	bool                                IsEntityWithinResurrectSpellRange(const EntityId entityID) const;
	bool                                IsResurrecting() const;

	// Husk replenisher management:
	void                                NotifyHuskReplenisherUnregistered(const EntityId replenisherEntityID);

	// Husk formation:
	FormationPoseControl                RetrieveHuskFormationPose(IEntity* entity, MastermindHusk::CMastermindHuskEntity* huskExtension, Vec3* worldPos, Quat* worldOrientation);


private:

	// The various states in the resurrection sequence.
	enum ResurrectionState
	{
		rsIdle = 0,
		rsLeadInDelay,			// A delay before we actually start manipulating the corpses.
		rsCoverCorpsesWithParticles,	// We first cover the corpses with particles.
		rsReplaceCorpsesWithFakes,		// Then we replace corpses with fakes ones (we will
		                                // abuse the Husks for this).		
		rsAnimatedLifting,      // Lifting the dead bodies from the group through animation.
		rsLifting,				// Lifting the dead bodies from the ground (upwards).
		rcWaitForConversionVisible,     // Wait until we are fairly sure the player will see a corpse to husk conversion.
		rsExtractHuskFromFakeCorpses,   // Extract all husks from the fake corpses.
		rsWaitBeforePull,		// Wait a while before the Husk is actually pulled into the formation
								// (giving the player time to shoot it down already).
		rsPullIntoFormation,	// Pulling the new husks into the formation.
		rsSyncIntoFormation,	// Synchronizing the husks with their actual formation positions.
		rsInFormation,			// The new husks have joined the formation.

		rsSpawnInstantly,		// Spawn husks instantly (this is basically a cheat).

		rsLast					// Only used for serialization.
	};


private:

	// Pointer to the module owner instance (or NULL if not initialized).
	MastermindModuleInstance*           m_OwnerInstance;

	// Information on resurrectable candidates entities nearby (note: the 
	// entities that we will actually resurrect are stored in 
	// m_ResurrectTargetEntities). Note: this container is always sorted 
	// in ascending distance!
	ModuleInstanceEntityInfos           m_ResurrectCandidateEntities;

	// The amount of 'corpses' that are stored in m_ResurrectCandidateEntities (>= 0).
	int                                 m_CandidateCorpsesAmount;

	// The amount of 'refill stations' that are stored in m_ResurrectCandidateEntities (>= 0).
	int									m_CandidateRefillStationsAmount;

	// All the information on targets that we are currently actually
	// resurrecting (Note: all these entities will be marked as 'locked'
	// in the Mastermind module).
	ModuleInstanceEntityInfos           m_ResurrectTargetEntities;

	// The amount of corpses we should spawn manually. This 'cheat' is
	// only used if the Mastermind was not able to reach any of his resurrection
	// targets.
	int                                 m_CheatCorpsesRemaining;

	// The entities that are currently pretending to be corpses (these are
	// used during the resurrection sequence to visualize the conversion
	// from corpse into husk).
	// Note: we should not modify this container because it may be used to
	// determine where to spawn additional husk forcefully (in which case
	// we need to know where to spawn them).
	typedef std::vector<EntityId> FakeCorpseEntityIDs;
	FakeCorpseEntityIDs                 m_FakeCorpseEntityIDs;

	// True if we signaled the owner that ressurectable corpses are available;
	// otherwise false.
	bool								m_CorpsesAvailableSignaledFlag;

	// True if we signaled the owner that refill stations are available;
	// otherwise false.
	bool								m_RefillStationsAvailableSignaledFlag;

	// The current resurrection state (rsIdle if not resurrecting).
	ResurrectionState					m_ResurrectionState;

	// The time index at which we may perform the next resurrection tracking.
	float								m_NextResurrectTrackingTime;
	
	// A generic resurrection timer (>= 0.0f) (in seconds).
	float								m_ResurrectionTimer;

	// The ID of the entity that is currently selected for resurrection
	// (0 if none0). Note: the Mastermind might actually resurrect multiple
	// targets that are also in the neighborhood. But it is primarily this
	// target it is going for.
	EntityId                            m_ResurrectionTargetEntityID;
	
	// All the resurrection effects that will be rendered between the Mastermind
	// and its resurrection targets.
	MastermindInstanceHandToEntityLinkedEffect m_ResurrectionLinkEffects[g_MaxHusksAmount];

	// Resurrection effects on the Mastermind's hands.
	MastermindInstanceSimpleEffect      m_ResurrectionHandEffects[MastermindHandIndex_TotalAmount];

	// Resurrection effects that will be rendered while covering the corpses so that we can
	// hide the replacing of the real corpse with a fake corpse.
	MastermindInstanceSimpleEffect      m_ResurrectionCoverCorpseEffects[g_MaxHusksAmount];

	// Resurrection effects that will be rendered while the corpse is being
	// dismembered.
	MastermindInstanceSimpleEffect      m_ResurrectionDismemberCorpseEffects[g_MaxHusksAmount];

	// Resurrection effects that will be rendered when the corpses are gibbed and
	// the Husks extracted.
	MastermindInstanceSimpleEffect      m_ResurrectionGibCorpseEffects[g_MaxHusksAmount];

	// Resurrection effects that will be rendered while converting the 
	// corpses into husks.
	MastermindInstanceSimpleEffect      m_ResurrectionHuskBirthEffects[g_MaxHusksAmount];

	// Resurrection effects that will be rendered while lifting up the corpses.
	MastermindInstanceSimpleEffect      m_ResurrectionLiftingEffects[g_MaxHusksAmount];

	// The amount of Husks that are remaining to be spawned (>= 0).
	int                                 m_HuskSpawnRemaining;	

	// The ID of the corpse entity that should be selected first for conversion to
	// husk (0 if none).
	EntityId                            m_FirstConvertCorpseEntityID;

	// True if the Mastermind scripting has indicates that husks can be visually
	// spawned; false if we should wait.
	bool                                m_HuskSpawnMastermindAnimationsSynchedFlag;

	// The resurrection mode (ResurrectionMode_Invalid if unknown).
	ResurrectionMode                    m_ResurrectionMode;

	// The lifting base velocity (meters / seconds) (>= 0.0f).
	float                               m_LiftingBaseVelocity;


private:

	// Resurrectable entity management:
	void								TrackNearbyResurrectableCandidateEntities(const float now);
	bool								CanCandidateBeResurrectedNow(const ModuleResurrectableCandidateEntityInfo& entityInfo, IEntity* entity, const sphere& searchArea, const float searchAreaRadiusSq) const;
	bool								CanAgentBeResurrectedNow(const Agent& agent) const;	
	bool								CanHuskReplenisherBeUtilizedNow(const IEntity* entity) const;
	void								SignalOwnerAboutResurrectionOpportunities();
	void								RetrieveSearchArea(primitives::sphere *searchSphere) const;	
	void								RetrieveSpellArea(primitives::sphere *searchSphere) const;
	void								SortCandidateEntitiesByDistance();
	ModuleInstanceEntityInfos::iterator FindResurrectionCandidate(EntityId entityID);
	void								SelectResurrectionTargetsFromCandidates();
	int                                 GetHuskAfterResurrectionAmount() const;	
	void                                ResurrectNextTargetEntity();
	void								ResurrectEntity(IEntity* sourceEntity, const ModuleResurrectableCandidateTypeID typeID);
	EntityId                            SpawnAdditionalHuskFromCorpse(const EntityId preferredCorpseEntityID = (EntityId)0);
	EntityId                            PickFakeCorpseWithLeastAmountOfAdditionalHusks() const;
	void								FixateResurrectEntityPositions();
	void                                RemoveInvalidResurrectEntities();
	inline void                         RemoveInvalidResurrectEntitiesHelper();
	void                                UnregisterResurrectionCandidate(const EntityId entityID, const ModuleResurrectableCandidateTypeID typeID);
	bool                                IsResurrectionCandidateDepleted(const EntityId entityID, const ModuleResurrectableCandidateTypeID typeID) const;
	EntityId                            SpawnHusk(IEntity* sourceEntity, const Vec3& startPos, const Quat& startRotation, bool relinkFlag);
	int                                 IndexOfFakeCorpseEntity(const EntityId entityID) const;
	void                                TryVisuallySpawnHusksFromFakeCorpse(const EntityId huskEntityID, IEntity* corpseEntity);
	
	void                                ClearAllResurrectTargets();
	void                                AddResurrectTarget(const ModuleInstanceEntityInfo& entityInfo);
	void                                RemoveResurrectTarget(ModuleInstanceEntityInfos::iterator& iter);
	bool                                ShouldApplyResurrectionLockCandidateType(const ModuleResurrectableCandidateTypeID typeID) const;

	// Resurrection selection:
	IEntity*                            GetClosestRefillStationEntity() const;
	IEntity*                            GetClosestResurrectCandidateEntity() const;
	bool                                CanCandidateProvideFullRefill(const ModuleInstanceEntityInfo& entityInfo) const;
	static inline bool                  IsEntityAllowedAsPreferredTargetEntity(const ModuleInstanceEntityInfo& entityInfo, const ResurrectionFilter resurrectionFilter);

	// Resurrection sequence control:	
	void								SetResurrectionState(ResurrectionState newState);
	void								ProgressResurrection(const float frameTime);
	inline void							ProgressResurrectionHelper(const float frameTime);
	void                                ProgressResurrectionState(const float frameTime);
	void                                ProgressResurrectionLeadInDelay(const float frameTime);
	void                                ProgressCoverCorpsesWithParticles(const float frameTime);
	void                                ProgressReplaceCorpsesWithFakes(const float frameTime);
	void                                ProgressResurrectionAnimatedLifting(const float frameTime);
	void								ProgressResurrectionLifting(const float frameTime);	
	void                                ProgressResurrectionWaitForConversionVisible(const float frameTime);
	void                                ProgressResurrectionExtractHuskFromFakeCorpses(const float frameTime);
	void                                ProgressResurrectionWaitBeforePull(const float frameTime);
	void								ProgressResurrectionPullIntoFormation(const float frameTime);
	void                                ProgressResurrectionSyncIntoFormation(const float frameTime);
	void								ProgressResurrectionInFormation(const float frameTime);
	void                                ProgressSpawnInstantly(const float frameTime);

	// Resurrection effects:
	void                                StopAllEffects();
	void                                PurgeAllEffects();
	void                                PurgeAllResurrectionLinkEffects();	
	void                                StopAllResurrectionLinkEffects();
	void                                StartOrProgressAllResurrectionHandEffects(const ModuleInstanceHandsInfo& handsInfo);
	void                                PurgeAllResurrectionHandEffects();
	void                                StopAllResurrectionHandEffects();
	void                                AssignResurrectionLinkEffectsToFakeCorpses();
	int                                 FindResurrectionLinkEffectViaEntityID(const EntityId entityID) const;
	int                                 FindUnusedResurrectionLinkEffect() const;
	int                                 IndexOfHuskCombatLinkedEffectForHand(const MastermindHandIndex handIndex) const;
	EntityId                            GetFakeCorpseEntityClosestToPos(const Vec3& worldPos) const;
	void                                ProgressAllResurrectionLinkEffects(const ModuleInstanceHandsInfo& handInfo);
	inline void                         ProgressResurrectionLinkEffect(MastermindInstanceHandToEntityLinkedEffect& effect, const ModuleInstanceHandsInfo& handInfo);
	void                                PurgeAllResurrectionLiftingEffects();
	void                                StopAllResurrectionLiftingEffects();
	void                                ShowAllResurrrectionHuskLiftingEffects();
	void                                ShowAllCoverCorpseEffects();
	void                                PurgeAllCoverCorpseEffects();
	void                                StopAllCoverCorpseEffects();
	void                                ShowAllDismemberCorpseEffects();
	void                                PurgeAllGibCorpseEffects();
	void                                StopAllGibCorpseEffects();
	void                                ShowAllGibCorpseEffects();
	void                                PurgeAllDismemberCorpseEffects();
	void                                StopAllDismemberCorpseEffects();
	void                                ShowAllResurrrectionHuskBirthEffects();
	void                                PurgeAllResurrectionHuskBirthEffects();
	void                                StopAllResurrectionHuskBirthEffects();
	bool                                RetrieveResurrectionEffectPivotOnEntity(const EntityId entityID, Vec3* pivotWorldPos) const;

	// Formation lifting:
	void                                ProgressFormationLifting(const float frameTime);

	// Corpse to husk conversion:
	EntityId                            SelectCorpseEntityToConvertToHusks();

	// Player perception:
	EntityId                            GetCorpseEntityIDThatIsVisibleByPlayer() const;
	bool                                CanPlayerSeeCorpseConversion(const IEntity* corpseEntity, const ModuleInstanceCorpsePerceptionByPlayer& perceptionByPlayer) const;

	// Various:
	inline const MastermindModuleInstanceConfig& GetConfig() const;
	inline IEntity*                     GetEntity() const;
	inline EntityId                     GetEntityID() const;
	inline float                        GetAngleXY(const Vec2& vec) const;

#if defined(MASTERMIND_EDITOR_ONLY)

	// Debug:
	void                                DebugRenderAllResurrectTargets();

#endif // defined(MASTERMIND_EDITOR_ONLY)
};


}; // namespace Mastermind


#endif // !defined(MastermindInstanceResurrection_h)