// ============================================================================
// ============================================================================
// ============================================================================
// ====
// ==== Mastermind Module Instance - Perception Predictor
// ====
// ==== This is a helper system that tries to predict if a target can be seen 
// ==== from other positions near the Mastermind. It is used for example to
// ==== determine if the Mastermind could raise the Husk formation upwards so
// ==== that they can fire at the attention targets over walls and such.
// ====
//


#pragma once

#ifndef MastermindModulePerceptionPredictor_h
#define MastermindModulePerceptionPredictor_h


#include <IAISystem.h>


namespace Mastermind
{

// Forward declarations:
class MastermindModuleInstance;

// THe maximum amount of 'halo' scan intervals.
#define MASTERMIND_PERCEPTION_PREDICTOR_MAX_HALO_INTERVALS (32)


// The mastermind module instance perception predictor config.
class ModuleInstancePerceptionPredictorConfig
{
public:

	// The radius of the scanning 'halo' (>= 0.0f) (in meters).
	float                               m_HaloRadius;

	// The amount of scan intervals on the 'halo' (must be in the
	// range of [1 .. MASTERMIND_PERCEPTION_PREDICTOR_MAX_HALO_INTERVALS].
	int                                 m_ScanIntervalsAmount;

	// The maximum ray-cast scanning distance (>= 0.0f) (in meters).
	float                               m_MaxRayCastDistance;

	// How long the attention target must be continuously visible to to accept it
	// as 'psidVisible' (>= 0.0f) (in seconds).
	float                               m_BecommingVisibleRampUpDelay;

	// To suppress oscillations we will allow the attention target to be shortly 
	// hidden from sight (psidBecomingHidden state). This defines how long
	// this delay is (>= 0.0f) (in seconds).
	float                               m_BecommingHiddenRampDownDelay;


public:

	ModuleInstancePerceptionPredictorConfig();
	ModuleInstancePerceptionPredictorConfig(const float haloRadius, const int scanIntervalsAmount, const float maxRayCastDistance, const float becommingVisibleRampUpDelay, const float becommingHiddenRampDownDelay);

	// Life-time:
	void                                Serialize(TSerialize ser);
};


// The mastermind modules provides various services for the Mastermind agents.
class ModuleInstancePerceptionPredictor
{
public:

	ModuleInstancePerceptionPredictor();
	~ModuleInstancePerceptionPredictor();

	// Configuration:
	void                                Setup(MastermindModuleInstance* owner);
	void                                SelectHaloScanMode(const ModuleInstancePerceptionPredictorConfig& config);
	void                                SetScanPivot(const Vec3 worldPos);

	// Life-time:
	void                                Serialize(TSerialize ser);

	// Control:
	void                                Activate();
	void                                Progress();
	void                                Deactivate();	
	
	// Queries:
	bool                                IsActivated() const { return m_ActivatedFlag; }
	bool                                HasAttentionTargetBeenVisibleLately() const;


private:

	// The various perception states related to the attention target.
	enum PerceptionStateID
	{
		psidUndefined = 0,				// Only used for error handling and debugging.
		psidHidden,						// We have not seen the target for a while.
		psidBecommingVisible,			// The target is becoming visible.
		psidVisible,					// The target is fully visible.
		psidBecomingHidden,				// The target is becoming hidden (we seem to not be able
		                                // to always cast rays onto it). 
		psidLast                        // Only used for serialization.
	};


private:

	// Pointer to the Mastermind module instance that owns this predictor (NULL
	// if not initialized).
	MastermindModuleInstance*           m_OwnerModuleInstance;

	// The perception configuration.
	ModuleInstancePerceptionPredictorConfig m_Config;	

	// True if the predictor active; otherwise false.
	bool                                m_ActivatedFlag;

	// The pivot position of the scan in world-space.
	Vec3                                m_ScanPivotPos;

	// The current scan cycle index (-1 if the cycle has been completed).
	int                                 m_ScanCycleIndex;

	// The ID of the queued ray we are using to determine if we can see the
	// attention target (0 if no request has been queued).
	QueuedRayID                         m_QueuedRayID;

	// During a scan cycle we keep track of which positions could see
	// the attention target.
	typedef StaticArray<bool, MASTERMIND_PERCEPTION_PREDICTOR_MAX_HALO_INTERVALS> ScanResultArray;
	ScanResultArray                     m_ScanResults;

	// The entity ID of the attention target (0 if none).
	EntityId                            m_AttentionTargetEntityID;
	
	// True if the attention target entity was seen during the current scan cycle;
	// otherwise false.
	bool                                m_AttentionTargetSeenFlag;

	// The time index at which the attention target was last seen (>= 0.0f) (in seconds).
	// If the attention target was never seen then -1.0f.
	float                               m_AttentionTargetLastSeenTime;

	// The current perception state (psidUndefined if undefined).
	PerceptionStateID                   m_PerceptionState;

	// A generic perception related time index (>= 0.0f) (in seconds).
	// -1.0f if not used.
	float                               m_PerceptionTimeIndex;	

	// True if the last scan cycle had a favourable distribution of positive 
	// sightings; otherwise false.	
	bool                                m_ScanCycleIsFavourable;


private:

	// Scan control:	
	Vec3                                GetScanCyclePos(const int scanCycleIndex) const;
	void                                StartScanCycle();	
	void                                ProgressScanCycle();
	void                                StopScanCycle();
	bool                                IsPredictionCycleFavourable() const;
	bool                                IsPredictionCycleDistributedOnBothSidesOfPlane(const Plane& plane) const;

	// Ray-cast control:
	bool                                RetrieveScanTargetPos(IAIObject* aiObject, Vec3* resultPos) const;
	void                                QueueRayCast(const Vec3& rayStartPos, const Vec3& rayEndPos);
	void                                CancelPendingRayCast();
	bool                                IsRayCastPending() const;
	void                                OnRayCastDataReceived(const QueuedRayID& rayID, const RayCastResult& result);
	void                                AppendRayCastSkipList(PhysSkipList* skipList);

	// Perception state:
	void                                SetPerceptionState(const PerceptionStateID newPerceptionState);
	void                                ProgressPerceptionState();

	// Owner interfacing:
	IAIObject*                          GetAttentionTarget() const;
	EntityId                            GetAttentionTargetAssociatedEntityID() const;
	IEntity*                            GetAttentionTargetAssociatedEntity() const;
};


}; // namespace Mastermind


#endif // MastermindModulePerceptionPredictor_h