#ifndef __HACKINGMANAGER_H__
#define __HACKINGMANAGER_H__

#include "HUD/HUDEventDispatcher.h"
#include <ICustomActions.h>
#include <CryListenerSet.h>
#include "HUD/HUDTypes.h"
#include "TacticalManager.h"
#include "IForceFeedbackSystem.h"

//////////////////////////////////////////////////////////////////////////

class CHackingManager : public IHUDEventListener, ICustomActionListener
{
public:
	typedef CryFixedStringT<64> TCustomHackGraphStr;
	typedef CryFixedStringT<64> THackInfoTextStr;
	typedef std::vector<QueuedRayID>	THackingDeferredRaycasts;

	enum EHackingEncryptionLevel // Careful changing these, must match HackEncryption inside Libs/UI/GlobalEnums.xml
	{
		eHackingEncryptionLevel_None			= 0,
		eHackingEncryptionLevel_Light			=	100,
		eHackingEncryptionLevel_Medium		= 200,
		eHackingEncryptionLevel_Strong		= 300,
		eHackingEncryptionLevel_Insane		= 400,
		eHackingEncryptionLevel_Ludicrous = 500,
	};

	enum ETimedHackingEventType
	{
		eETimedHackingEventType_Activate,
		eETimedHackingEventType_Deactivate,
		eETimedHackingEventType_OnHexagonMovieStart,
	};

	struct SHackingData // This data won't exist for entities which have IsHackable property false
	{
		SHackingData()
		: m_customHackGraph("")
		, m_hackInfoText("")
		, m_fMinHackDistanceSq(-1.0f)
		, m_fMaxHackDistanceSq(-1.0f)
		, m_visualState(eHackableVisualState_None)
		, m_prevVisualState(eHackableVisualState_None)
		, m_encryptionLevel(eHackingEncryptionLevel_None)

		, m_bIsCurrentlyHackable(false)
		, m_bHackableFromUsable(false)
		, m_bHackOnce(false)
		, m_bIgnoreLineOfSight(false)
		{
		}

		TCustomHackGraphStr				m_customHackGraph;
		THackInfoTextStr					m_hackInfoText;
		THackingDeferredRaycasts	m_deferredRaycasts;
		float											m_fMinHackDistanceSq;
		float											m_fMaxHackDistanceSq;
		EHackableVisualState			m_visualState;
		EHackableVisualState			m_prevVisualState; // Used for the deferred raycasts
		EHackingEncryptionLevel		m_encryptionLevel;

		bool											m_bIsCurrentlyHackable; // Different than IsHackable in entity properties
		bool											m_bHackableFromUsable;
		bool											m_bHackOnce;
		bool											m_bIgnoreLineOfSight;
	};

	CHackingManager();
	virtual ~CHackingManager();

	// IHUDEventListener
	virtual void OnHUDEvent(const SHUDEvent& event);
	// ~IHUDEventListener

	// ICustomActionListener
	virtual void OnCustomActionEvent( ECustomActionEvent event, ICustomAction& customAction );
	// ~ICustomActionListener

	void Init(); // Called on level loading due to hud listeners always being cleared
	void Deinit(); // Called on level unloading due to hud listeners needing to be cleared
	void Reset();
	void ClearData();

	void RegisterListener( ICustomActionListener* pEventListener, const char* name ) { m_listeners.Add( pEventListener, name ); }
	void UnregisterListener( ICustomActionListener* pEventListener ) { m_listeners.Remove( pEventListener ); }

	bool StartHack(const EntityId entityId, const char* szCustomActionGraphName);
	bool SucceedHack(const EntityId entityId, const char* szCustomActionGraphName);
	bool AbortHack(const EntityId entityId);
	void ShowHackingPrompt(const bool bShow, const EHackableVisualState hackableVisualState = eHackableVisualState_None);
	bool SetHackable(const EntityId entityId, const bool bHackable);
	bool IsCurrentlyHackable(const EntityId entityId); // Is cached property currently hackable true
	ILINE bool IsCurrentlyHacking() const { return m_bCurrentlyHacking; }
	EHackableVisualState GetVisualHackingState(const EntityId entityId);
	EHackableVisualState UpdateGeneralVisualHackingState(const EntityId entityId, IEntity* pEntity);
	EHackableVisualState UpdateGeneralVisualHackingState(const EntityId entityId, IEntity* pEntity, const float fDistSqFromClientToObject, const CTacticalManager::TScanningCount scanningCount);
	EHackableVisualState UpdateLineOfSightVisualHackingState(const EntityId entityId, const Vec3&	worldPos, const Vec3& clientPos, const RayCastResult& result);
	void OnRayCastResult(const QueuedRayID& rayID, const RayCastResult& result);

	bool UpdateHackedOnce(const EntityId entityId);

	bool OnActionHacking(const EntityId entityId, const ActionId& actionId, int activationMode, float value);

	bool AddEntityHackingData(const EntityId entityId, const IEntity* pEntity);
	bool RemoveEntityHackingData(const EntityId entityId);
	const SHackingData* GetEntityHackingData(const EntityId entityId) const;

	void Serialize(TSerialize ser);
	void Update(float frameTime);
	bool IsCurrentlyHackableByUsable(const EntityId entityId) const;
	bool IsHackableByUsable(const EntityId entityId) const;
	float GetHackTimeFromEncryptionLevel(const EHackingEncryptionLevel encryptionLevel) const;
	ILINE EHackingEncryptionLevel GetCurrentSuitEncryptionLevel() const { return GetBaseSuitEncryptionLevel(); } // Later will probably check perks as well
	void SetBaseSuitEncryptionLevel(const EHackingEncryptionLevel encryptionLevel) { m_baseSuitEncryptionLevel = encryptionLevel; }
	ILINE EHackingEncryptionLevel GetBaseSuitEncryptionLevel() const { return m_baseSuitEncryptionLevel; }
	string GetEncryptionStringFromlevel(const EHackingEncryptionLevel encryptionLevel) const;

	bool IsHackHasFailurePunishment(const EntityId entityId) const;
	void SetCurrentHackingType(const bool bAlien) { m_bCurrentHackingTypeAlien = bAlien; }
	ILINE bool IsCurrentHackingTypeAlien() const { return m_bCurrentHackingTypeAlien; }

	EntityId GetCurrentHackableEntity() const { return m_currentHackableEntity; }

private:
	struct SHackingCooldownData
	{
		SHackingCooldownData()
		: m_entityId(0)
		, m_fSucceedCompleteDelay(0.0f)
		, m_succeedDelayType(eHackingSucceedDelayType_LongerDelayIsGoodForPlayer)
		{
		}

		EntityId									m_entityId;
		float											m_fSucceedCompleteDelay; // -1.0f if not using delay
		EHackingSucceedDelayType	m_succeedDelayType;
	};

	typedef std::list<SHackingCooldownData>	THackingCooldownData;

	struct SHackingComparePointData
	{
		Vec3 m_point;
		float m_fDistSqFromClientToPoint;
	};

	// Order from smaller to greater
	struct compareHackingPoints
	{
		bool operator() (const SHackingComparePointData& lhs, const SHackingComparePointData& rhs) const
		{
			return (rhs.m_fDistSqFromClientToPoint > lhs.m_fDistSqFromClientToPoint);
		}
	};

	typedef std::vector<SHackingComparePointData>	THackingComparePointsData;

	void NotifyListeners( ECustomActionEvent event, ICustomAction& customAction )
	{
		for ( TCustomActionListeners::Notifier notifier(m_listeners); notifier.IsValid(); notifier.Next() )
			notifier->OnCustomActionEvent( event, customAction );
	}

	void ClearCurrentHackingData();
	void UpdateHackableEntity(const bool bForceUpdate = false);
	void SetVisorEnabled(const bool bEnabled);
	bool IsVisorEnabled() const { return m_bVisorEnabled; }
	void CenterEntityChanged(const EntityId newEntityId);
	bool CheckAndAbortEntityHack(const EntityId entityId);
	void AbortInternal();
	void SetCurrentlyHacking(const bool bHacking, bool bOnlySetValue = false);

	ILINE bool IsCurrentlyHackable(const SHackingData& hackingData) const { return hackingData.m_bIsCurrentlyHackable; }
	bool IsHackableInLineOfSight(SHackingData& hackingData, const EntityId entityId, IEntity* pEntity, const Vec3&	worldPos, const Vec3& clientPos, const RayCastResult& result);
	ILINE bool IsHackableInVisibleDistance(IEntity* pEntity, const SHackingData& hackingData, const float fDistSqFromClientToObject) const;
	ILINE bool IsHackableInHackableDistance(IEntity* pEntity, const SHackingData& hackingData, const float fDistSqFromClientToObject) const;
	bool IsHackableBasicConditions(IEntity* pEntity, const SHackingData& hackingData) const; // Checks for all conditions except distances, line of sight
	EHackableVisualState GetGeneralVisualHackingState(SHackingData& hackingData, const EntityId entityId, IEntity* pEntity, const float fDistSqFromClientToObject, const CTacticalManager::TScanningCount scanningCount);
	EHackableVisualState NotifyLineOfSightUpdate(const bool bLineOfSightSucceeded, SHackingData& hackingData, const EntityId entityId);
	void ClearDeferredRaycastsForEntity(THackingDeferredRaycasts& deferredRayCasts);

	SHackingData* GetEntityHackingData(const EntityId entityId);
	SHackingCooldownData* GetEntityHackingCooldownData(const EntityId entityId);
	float GetEntityHackingCooldownTime(const EntityId entityId, const EHackingSucceedDelayType delayType, const float fRequestedDelay);
	void ResetHackingData();
	bool PopulateEntityHackingData(const IEntity* pEntity, SHackingData& hackingData);
	void ToggleVisor();
	ILINE bool CanSuitHandleHackEncryption(const SHackingData& hackingData) const { bool bCanHandle = (hackingData.m_encryptionLevel <= GetCurrentSuitEncryptionLevel()) ? true : false; return bCanHandle; }
	EHackableVisualState GetPostLineOfSightVisualState(const SHackingData& hackingData) const;
	void UpdateCooldownData(const float fFrameTime);
	bool InitForceFeedbackFx();

	typedef CListenerSet<ICustomActionListener*> TCustomActionListeners;
	TCustomActionListeners m_listeners;

	typedef std::map<EntityId, SHackingData> THackingData;
	typedef std::map<QueuedRayID, EntityId> TDeferredRaycastsMap;
	THackingData						m_hackingData;
	THackingCooldownData		m_hackingCooldownData;
	TDeferredRaycastsMap		m_deferredRaycasts;

	CryFixedStringT<64>			m_lastHackMsg; // Keep track of to be safe when clearing hacking msg
	float										m_fRecheckLineOfSightTimer;
	float										m_fHackMsgRefreshTimer;
	float										m_fHackFailNoHackTimer;
	EntityId								m_currentCenterEntity;
	EntityId								m_currentUsableEntity;
	EntityId								m_currentHackableEntity;
	EInteractionType				m_currentUsableInteractionType;
	EHackableVisualState		m_currentHackableVisualState;
	EHackingEncryptionLevel m_baseSuitEncryptionLevel; // This stores the highest level of hacks possible at the moment
	ForceFeedbackFxId				m_fxIdHackingInProgress;
	ForceFeedbackFxId				m_fxIdHackingFailure;
	ForceFeedbackFxId				m_fxIdHackingSuccess;
	bool										m_bVisorEnabled;
	bool										m_bShowingHackMsg;
	bool										m_bCurrentlyHacking;
	bool										m_bCloseVisorAfterHackingEnded;
	bool										m_bCurrentHackingTypeAlien;
};

//////////////////////////////////////////////////////////////////////////

#if !defined(_RELEASE)
static void CmdSetSuitHackingEncryptionLevel(IConsoleCmdArgs* pArgs);
#endif //!defined(_RELEASE)

//////////////////////////////////////////////////////////////////////////

#endif

