#include "StdAfx.h"

#include "HackingManager.h"

#include "HUD/HUDUtils.h"
#include "HUD/HUDEventDispatcher.h"
#include "HUD/HUDEventWrapper.h"
#include "HUD/HUDTypes.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUD.h"
#include "IVehicleSystem.h"
#include "ISerialize.h"
#include "PlayerVisTable.h"
#include "Weapon.h"
#include "Single.h"
#include "Player.h"
#include "PlayerInput.h"
#include "GameActions.h"
#include <ITargetTrackManager.h>

#include "PersistantStats.h"

#define MAXNUM_CONCURRENT_HACKS_TO_NOTIFY 10

//////////////////////////////////////////////////////////////////////////
CHackingManager::CHackingManager()
: m_listeners(1)
, m_fRecheckLineOfSightTimer(0.0f)
, m_fHackMsgRefreshTimer(0.0f)
, m_fHackFailNoHackTimer(0.0f)
, m_currentCenterEntity(0)
, m_currentUsableEntity(0)
, m_currentHackableEntity(0)
, m_currentUsableInteractionType(eInteraction_None)
, m_currentHackableVisualState(eHackableVisualState_None)
, m_baseSuitEncryptionLevel(eHackingEncryptionLevel_Ludicrous)
, m_fxIdHackingInProgress(InvalidForceFeedbackFxId)
, m_fxIdHackingFailure(InvalidForceFeedbackFxId)
, m_fxIdHackingSuccess(InvalidForceFeedbackFxId)
, m_bVisorEnabled(false)
, m_bShowingHackMsg(false)
, m_bCurrentlyHacking(false)
, m_bCloseVisorAfterHackingEnded(false)
, m_bCurrentHackingTypeAlien(false)
{
	m_listeners.Reserve(32);

#if !defined(_RELEASE)
	REGISTER_COMMAND("hacking_setsuitencryptionlevel",CmdSetSuitHackingEncryptionLevel,VF_CHEAT,"Sets suit hacking encryption level");
#endif //!defined(_RELEASE)
}

//------------------------------------------------------------------------------------------------------------------------
CHackingManager::~CHackingManager()
{
#if !defined(_RELEASE)
	IConsole* pConsole = gEnv->pConsole;
	pConsole->RemoveCommand("hacking_setsuitencryptionlevel");
#endif //!defined(_RELEASE)

	Deinit();
}

//------------------------------------------------------------------------------------------------------------------------
void CHackingManager::OnHUDEvent(const SHUDEvent& event)
{
	switch (event.eventType)
	{
		case eHUDEvent_OnCenterEntityChanged:
			{
				const EntityId newCenterEntity = static_cast<const EntityId>(event.GetData(0).GetInt());
				CenterEntityChanged(newCenterEntity);
			}
			break;
		case eHUDEvent_OnUsableChanged :
			{
				const SInteractionInfo* pInteractionInfo = (const SInteractionInfo*)event.GetData(0).GetPtr();
				CRY_ASSERT(pInteractionInfo != NULL);
				if (pInteractionInfo)
				{
					bool lookAt = event.GetData(1).GetBool();
					bool bShowHint = !pInteractionInfo->lookAtInfo.forceLookAt;
					bool activate = true;
					if (!lookAt)
					{
						const EntityId usableEntity = pInteractionInfo->interactiveEntityId;
						m_currentUsableEntity = usableEntity;
						m_currentUsableInteractionType = pInteractionInfo->interactionType;
						if (!m_bCurrentlyHacking)
						{
							UpdateHackableEntity();

							if (!m_bVisorEnabled)
							{
								if (m_currentHackableEntity == m_currentUsableEntity)
								{
									// When in visor, all hackables are updated from CHUD_InterestPoints, from UpdateGeneralVisualHackingState and UpdateLineOfSightVisualHackingState
									// need to manually update for usables outside of visor
									IEntity* pEntity = gEnv->pEntitySystem->GetEntity(usableEntity);
									if (pEntity)
									{
										UpdateGeneralVisualHackingState(usableEntity, pEntity);
									}
								}
							}
						}
					}
				}
			}
			break;
		case eHUDEvent_OnVisorChanged:
			{
				const bool bVisorEnabled = event.GetData(0).GetBool();
				SetVisorEnabled(bVisorEnabled);
			}
			break;
		case eHUDEvent_OnGameHacking: // If game terminates from failing the win game condition, abort custom action
			{
				const HackingGameEvent hackingGameEventType = (HackingGameEvent)event.GetData(0).GetInt();

				if (hackingGameEventType == eHGE_Lost && IsCurrentlyHacking()) // Might not be hacking anymore if termination started from here
				{
					const EntityId entityID = (EntityId)event.GetData(1).GetInt();
					CRY_ASSERT(m_currentHackableEntity == entityID);
					CheckAndAbortEntityHack(entityID);
				}
			}
			break;
		case eHUDEvent_OnHackingSucceedCompleteDelay:
			{
				const EHackingSucceedDelayType delayType = (EHackingSucceedDelayType)event.GetData(0).GetInt();
				const EntityId entityId = (EntityId)event.GetData(1).GetInt();
				const float fDelay = event.GetData(2).GetFloat();
				
				SHackingData* pHackingData = GetEntityHackingData(entityId);
				if (pHackingData)
				{
					SHackingCooldownData* pCooldownData = GetEntityHackingCooldownData(entityId);
					if (!pCooldownData)
					{
						SHackingCooldownData coolDownData;
						coolDownData.m_entityId = entityId;
						coolDownData.m_fSucceedCompleteDelay = GetEntityHackingCooldownTime(entityId, delayType, fDelay); // Could have a hacking perk which influences time
						coolDownData.m_succeedDelayType = delayType;
						m_hackingCooldownData.push_back(coolDownData);
					}
					else
					{
						GameWarning("CHackingManager::OnHUDEvent: Shouldn't be calling this when already started delay for entity: %u", entityId);
					}
				}
				else
				{
					GameWarning("CHackingManager::OnHUDEvent: Entity Id: %u not hackable", entityId);
				}
			}
			break;
		case eHUDEvent_ShowWeaponCustomization: // Hacking should fail if attempting these actions
		case eHUDEvent_ShowPerkCustomization:
			{
				if (IsCurrentlyHacking())
				{
					CheckAndAbortEntityHack(m_currentHackableEntity);
				}
			}
			break;
	}
}

//------------------------------------------------------------------------------------------------------------------------
void CHackingManager::OnCustomActionEvent( ECustomActionEvent event, ICustomAction& customAction )
{
	NotifyListeners(event, customAction); // Tell the hacking control flownodes as well

	IEntity* pEntity = customAction.GetObjectEntity();
	EntityId entityId = 0;
	if (pEntity)
	{
		entityId = pEntity->GetId();
	}

	if (event == CAE_Succeeded) // Hack succeeded, at this point hacks which are hack once will now have bHackable set to false
	{
		CRY_ASSERT(pEntity != NULL);
		UpdateHackedOnce(entityId);

		if (entityId == m_currentHackableEntity && m_currentHackableEntity != 0) // May have multiple hacks running at once if hacks were started externally in CFlowNode_ControlHacking::ProcessEvent
		{
			SetCurrentlyHacking(false);

			// Play force feedback success response (Constant response stopped in SetCurrentlyHacking
			if (m_fxIdHackingSuccess != InvalidForceFeedbackFxId)
			{
				IForceFeedbackSystem* pForceFeedback = g_pGame->GetIGameFramework()->GetIForceFeedbackSystem();
				CRY_ASSERT(pForceFeedback != NULL);
				pForceFeedback->PlayForceFeedbackEffect(m_fxIdHackingSuccess, SForceFeedbackRuntimeParams(1.0f, 0.0f));
			}

			CPersistantStats::GetInstance()->IncrementClientStats( EIPS_HackingChallengesCompleted );
		}
	}

	SHUDEvent hackingEvent(eHUDEvent_OnHacking);
	hackingEvent.AddData(SHUDEventData((int)entityId));
	hackingEvent.AddData(SHUDEventData((int)event));
	CHUDEventDispatcher::CallEvent(hackingEvent);
}

//------------------------------------------------------------------------------------------------------------------------
void CHackingManager::Init()
{
	CHUDEventDispatcher::AddHUDEventListener(this, "OnCenterEntityChanged");
	CHUDEventDispatcher::AddHUDEventListener(this, "OnVisorChanged");
	CHUDEventDispatcher::AddHUDEventListener(this, "OnGameHacking");
	CHUDEventDispatcher::AddHUDEventListener(this, "OnUsableChanged");
	CHUDEventDispatcher::AddHUDEventListener(this, "OnHackingSucceedCompleteDelay");
	CHUDEventDispatcher::AddHUDEventListener(this, "ShowPerkCustomization");
	CHUDEventDispatcher::AddHUDEventListener(this, "ShowWeaponCustomization");

	bool bResult = InitForceFeedbackFx();
	if (!bResult)
	{
		GameWarning("CHackingManager::Init: Failed to init force feedback fx");
	}
}

//------------------------------------------------------------------------------------------------------------------------
void CHackingManager::Deinit()
{
	CHUDEventDispatcher::RemoveHUDEventListener(this);
}

//------------------------------------------------------------------------------------------------------------------------
void CHackingManager::Reset()
{
	ClearCurrentHackingData();
	ResetHackingData();
	bool bResult = InitForceFeedbackFx();
	if (!bResult)
	{
		GameWarning("CHackingManager::Reset: Failed to init force feedback fx");
	}
}

//------------------------------------------------------------------------------------------------------------------------
void CHackingManager::ClearData()
{
	ClearCurrentHackingData();
	m_hackingData.clear();
	m_hackingCooldownData.clear();
}

//------------------------------------------------------------------------------------------------------------------------
bool CHackingManager::StartHack(const EntityId entityId, const char* szCustomActionGraphName)
{
	const THackingData::iterator iter = m_hackingData.find(entityId);
	if (iter == m_hackingData.end())
	{
		return false;
	}

	SHackingData& hackingData = iter->second;

	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(entityId);
	CRY_ASSERT(pEntity != NULL);
	if (!pEntity)
		return false;

	if (m_fHackFailNoHackTimer > 0.0f) // Dont want msg or allow hacking during this time
	{
		return false;
	}

	// Check again at the time of press if hacking conditions still valid (Since updated on timer)
	const EHackableVisualState visualState = UpdateGeneralVisualHackingState(entityId, pEntity);

	// All conditions already tested and set in visual state
	if (visualState == eHackableVisualState_CanHack)
	{
		TCustomHackGraphStr hackingGraphStr("");
		if (szCustomActionGraphName && szCustomActionGraphName[0] != '\0') // Had an string input passed into the flownode input
		{
			hackingGraphStr = szCustomActionGraphName;
		}
		else
		{
			hackingGraphStr = hackingData.m_customHackGraph;
		}
		
		// Possible custom actions can be unconnected or flowgraph logic made to never terminate
		// Should be very few concurrently at same time so output if suspicious and needs designers to analyze
		ICustomActionManager* pCustomActionManager = gEnv->pGame->GetIGameFramework()->GetICustomActionManager();
		CRY_ASSERT(pCustomActionManager != NULL);
		if (pCustomActionManager->GetNumberOfActiveCustomActions() > MAXNUM_CONCURRENT_HACKS_TO_NOTIFY)
		{
			GameWarning("CHackingManager::StartHack: Number of concurrent hacks exceeds: %d, probably exists incomplete hack flowgraphs", MAXNUM_CONCURRENT_HACKS_TO_NOTIFY);
		}

		bool bStarted = pCustomActionManager->StartAction(pEntity, hackingGraphStr, this);
		if (bStarted)
		{
			CPersistantStats::GetInstance()->IncrementClientStats( EIPS_HackingChallengesAttempted );

			// Now that hacking is started, visual state will need to be refreshed since is now in progress and can't be hacked at the moment, also, may not be hackable again (Or time delay) after hack success
			hackingData.m_visualState = eHackableVisualState_None;
			hackingData.m_prevVisualState = eHackableVisualState_None;
		}

		return bStarted;
	}

	return false;
}

//------------------------------------------------------------------------------------------------------------------------
bool CHackingManager::SucceedHack(const EntityId entityId, const char* szCustomActionGraphName)
{
	const THackingData::const_iterator iter = m_hackingData.find(entityId);
	if (iter == m_hackingData.end())
	{
		return false;
	}

	const SHackingData& hackingData = iter->second;

	if (!IsCurrentlyHackable(hackingData))
	{
		return false;
	}

	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(entityId);
	CRY_ASSERT(pEntity != NULL);
	if (!pEntity)
		return false;

	if (IsHackableBasicConditions(pEntity, hackingData)) // Don't need to check distance or line of sight for designed forced succeed
	{
		TCustomHackGraphStr hackingGraphStr("");
		if (szCustomActionGraphName && szCustomActionGraphName[0] != '\0') // Had an string input passed into the flownode input
		{
			hackingGraphStr = szCustomActionGraphName;
		}
		else
		{
			hackingGraphStr = hackingData.m_customHackGraph;
		}

		ICustomActionManager* pCustomActionManager = gEnv->pGame->GetIGameFramework()->GetICustomActionManager();
		CRY_ASSERT(pCustomActionManager != NULL);

		// Possible custom actions can be unconnected or flowgraph logic made to never terminate
		// Should be very few concurrently at same time so output if suspicious and needs designers to analyze
		if (pCustomActionManager->GetNumberOfActiveCustomActions() > MAXNUM_CONCURRENT_HACKS_TO_NOTIFY)
		{
			GameWarning("CHackingManager::StartHack: Number of concurrent hacks exceeds: %d, probably exists incomplete hack flowgraphs", MAXNUM_CONCURRENT_HACKS_TO_NOTIFY);
		}

		return pCustomActionManager->SucceedAction(pEntity, hackingGraphStr, this);
	}

	return false;
}

//------------------------------------------------------------------------------------------------------------------------
bool CHackingManager::AbortHack(const EntityId entityId)
{
	return CheckAndAbortEntityHack(entityId);
}

//------------------------------------------------------------------------------------------------------------------------
void CHackingManager::ShowHackingPrompt(const bool bShow, const EHackableVisualState hackableVisualState)
{
	if (bShow)
	{
		if (IsCurrentlyHacking())
		{
			SHUDEventWrapper::SetInteractionMsg(eHIMT_HACKMSG, "", -1.0f, false);
		}
		else if (hackableVisualState == eHackableVisualState_CanHack)
		{
			const char* szHackingMsg = "@ui_interaction_visor_hack";

			// Try to get hack specific prompt text, if fails, use default
			const SHackingData* pHackingData = GetEntityHackingData(m_currentHackableEntity);
			CRY_ASSERT(pHackingData != NULL);
			if (pHackingData)
			{
				CryFixedStringT<128> hackTextPrompt(pHackingData->m_hackInfoText.c_str());
				if(!hackTextPrompt.empty() && hackTextPrompt.at(0) == '@')
				{
					wstring localizedString;
					hackTextPrompt.append("_prompt");
					ILocalizationManager* pLocMgr = gEnv->pSystem->GetLocalizationManager();
					pLocMgr->LocalizeString(hackTextPrompt.c_str(), localizedString); // Currently no way to determine if localized string exists, expose this later in ILocalizationManager
					if (!localizedString.empty() && localizedString.at(0) != L'@')
					{
						szHackingMsg = hackTextPrompt.c_str();
					}
				}
			}

			m_lastHackMsg = szHackingMsg;
			const char* hackAction = "visor_hacking";
			const char* hackActionMap = "player_sp";
			SHUDEventWrapper::SetInteractionMsg(eHIMT_HACKMSG, szHackingMsg, -1.0f, false, hackAction, hackActionMap);
		}
		else if (hackableVisualState == eHackableVisualState_EncryptionLevelTooHigh)
		{
			const char* hackingMsg = "@ui_interaction_visor_hack_encryptiontoohigh";
			m_lastHackMsg = hackingMsg;
			SHUDEventWrapper::SetInteractionMsg(eHIMT_HACKMSG, hackingMsg, -1.0f, false, "", "");
		}
		else if (hackableVisualState == eHackableVisualState_VisibleIconButNoLineOfSight)
		{
			const char* hackingMsg = "@ui_interaction_visor_hack_nolineofsight";
			m_lastHackMsg = hackingMsg;
			SHUDEventWrapper::SetInteractionMsg(eHIMT_HACKMSG, hackingMsg, -1.0f, false, "", "");
		}
		else if (hackableVisualState == eHackableVisualState_VisibleIconButNotCloseEnough)
		{
			IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_currentHackableEntity);
			if (pEntity)
			{
				const Vec3& clientPos = CHUDUtils::GetClientPos();
				AABB box;
				pEntity->GetWorldBounds(box);
				const int iRemainingDist = (int)ceil_tpl(clientPos.GetDistance(box.GetCenter()) - g_pGame->GetHUD()->GetCVars()->hud_HackingHackRangeDistance); // Round up so always says 1 m even if very close
				CryFixedStringT<8> remainingDistStr;
				remainingDistStr.Format("%d", iRemainingDist);

				const char* hackingMsg = "@ui_interaction_visor_hack_notcloseenough";
				m_lastHackMsg = hackingMsg;
				SHUDEventWrapper::SetInteractionMsg(eHIMT_HACKMSG, hackingMsg, -1.0f, false, "", "", 0, 0, eInteraction_None, remainingDistStr);
			}
		}
	}
	else
	{
		SHUDEventWrapper::ClearInteractionMsg(eHIMT_HACKMSG, m_lastHackMsg);
		m_lastHackMsg = "";
	}
	m_bShowingHackMsg = bShow;
}

//------------------------------------------------------------------------------------------------------------------------
bool CHackingManager::SetHackable(const EntityId entityId, const bool bHackable)
{
	const THackingData::iterator iter = m_hackingData.find(entityId);
	if (iter == m_hackingData.end())
	{
		return false;
	}

	SHackingData& hackingData = iter->second;
	hackingData.m_bIsCurrentlyHackable = bHackable;

	return false;
}

//------------------------------------------------------------------------------------------------------------------------
bool CHackingManager::IsCurrentlyHackable(const EntityId entityId)
{
	const THackingData::const_iterator iter = m_hackingData.find(entityId);
	if (iter == m_hackingData.end())
	{
		return false;
	}

	const SHackingData& hackingData = iter->second;

	return IsCurrentlyHackable(hackingData);
}

//------------------------------------------------------------------------------------------------------------------------
EHackableVisualState CHackingManager::GetVisualHackingState(const EntityId entityId)
{
	const THackingData::const_iterator iter = m_hackingData.find(entityId);
	if (iter == m_hackingData.end())
	{
		return eHackableVisualState_None;
	}

	const SHackingData& hackingData = iter->second;

	return hackingData.m_visualState;
}

EHackableVisualState CHackingManager::UpdateGeneralVisualHackingState(const EntityId entityId, IEntity* pEntity)
{
	const Vec3& clientPos = CHUDUtils::GetClientPos();

	AABB box;
	pEntity->GetWorldBounds(box);

	const float fDistSqFromClientToObject = clientPos.GetSquaredDistance(box.GetCenter());

	CTacticalManager* pTacticalManager = g_pGame->GetTacticalManager();
	CRY_ASSERT(pTacticalManager != NULL);
	const CTacticalManager::TScanningCount scanningCount = pTacticalManager->GetEntityScanned(entityId);

	return UpdateGeneralVisualHackingState(entityId, pEntity, fDistSqFromClientToObject, scanningCount);
}

//------------------------------------------------------------------------------------------------------------------------
EHackableVisualState CHackingManager::UpdateGeneralVisualHackingState(const EntityId entityId, IEntity* pEntity, const float fDistSqFromClientToObject, const CTacticalManager::TScanningCount scanningCount)
{
	THackingData::iterator iter = m_hackingData.find(entityId);
	if (iter == m_hackingData.end())
	{
		return eHackableVisualState_None;
	}

	SHackingData& hackingData = iter->second;

	const EHackableVisualState prevVisualState = hackingData.m_visualState;
	hackingData.m_prevVisualState = prevVisualState;

	const EHackableVisualState visualState = GetGeneralVisualHackingState(hackingData, entityId, pEntity, fDistSqFromClientToObject, scanningCount);

	hackingData.m_visualState = visualState;
	if (visualState != eHackableVisualState_VisibleIconButNoLineOfSight && prevVisualState == eHackableVisualState_VisibleIconButNoLineOfSight) // If previously was testing line of sight but suddenly changed, need to make sure deferred raycasts are stopped
	{
		ClearDeferredRaycastsForEntity(hackingData.m_deferredRaycasts);
	}

	return visualState;
}

//------------------------------------------------------------------------------------------------------------------------
EHackableVisualState CHackingManager::UpdateLineOfSightVisualHackingState(const EntityId entityId, const Vec3&	worldPos, const Vec3& clientPos, const RayCastResult& result)
{
	EHackableVisualState visualState = eHackableVisualState_None;

	THackingData::iterator iter = m_hackingData.find(entityId);
	if (iter == m_hackingData.end())
	{
		return visualState;
	}

	SHackingData& hackingData = iter->second;

	//CRY_ASSERT(hackingData.m_visualState == eHackableVisualState_VisibleIconButNoLineOfSight || hackingData.m_visualState == eHackableVisualState_EncryptionLevelTooHigh || hackingData.m_visualState == eHackableVisualState_CanHack); // UpdateGeneralVisualHackingState must be called prior to this

	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(entityId);
	if (!pEntity)
		return visualState;

	// Clear previous ray casts (Will happen if deferred raycasts triggers eHUDEvent_OnHackingLineOfSightUpdate which updates the icons
	ClearDeferredRaycastsForEntity(hackingData.m_deferredRaycasts);

	if (IsHackableInLineOfSight(hackingData, entityId, pEntity, worldPos, clientPos, result))
	{
		visualState = NotifyLineOfSightUpdate(true, hackingData, entityId);
	}
	else
	{
		// Its possible waiting on delayed raycasts for complex hacking cases
		// If prev state was in line of sight, set as true until proved otherwise
		const bool bHasDeferredRayCasts = hackingData.m_deferredRaycasts.size() > 0;
		if (bHasDeferredRayCasts && hackingData.m_prevVisualState == eHackableVisualState_CanHack)
		{
			visualState = eHackableVisualState_CanHack;
		}
		else if (bHasDeferredRayCasts && hackingData.m_prevVisualState == eHackableVisualState_EncryptionLevelTooHigh)
		{
			visualState = eHackableVisualState_EncryptionLevelTooHigh;
		}
		else
		{
			visualState = eHackableVisualState_VisibleIconButNoLineOfSight;
		}
	}

	hackingData.m_visualState = visualState;
	return visualState;
}

//------------------------------------------------------------------------------------------------------------------------
void CHackingManager::OnRayCastResult(const QueuedRayID& rayID, const RayCastResult& result)
{
	if(!g_pGame || !g_pGame->GetHUD())
		return;

	TDeferredRaycastsMap::iterator deferredRayCastsIter = m_deferredRaycasts.find(rayID);
	if (deferredRayCastsIter == m_deferredRaycasts.end())
	{
		return;
	}

	const EntityId entityID = deferredRayCastsIter->second;
	THackingData::iterator hackingDataiter = m_hackingData.find(entityID);
	if (hackingDataiter == m_hackingData.end())
	{
		return;
	}

	SHackingData& hackingData = hackingDataiter->second;
	THackingDeferredRaycasts& remainingDeferredRayCasts = hackingData.m_deferredRaycasts;

	// Remove current ray cast data
	m_deferredRaycasts.erase(deferredRayCastsIter);
	THackingDeferredRaycasts::iterator remainingDeferredRayCastsIter = std::find(remainingDeferredRayCasts.begin(), remainingDeferredRayCasts.end(), rayID);
	const THackingDeferredRaycasts::const_iterator remainingDeferredRayCastsIterEnd = remainingDeferredRayCasts.end();
	CRY_ASSERT(remainingDeferredRayCastsIter != remainingDeferredRayCastsIterEnd);
	if (remainingDeferredRayCastsIter != remainingDeferredRayCastsIterEnd)
	{
		remainingDeferredRayCasts.erase(remainingDeferredRayCastsIter);
	}

	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(entityID);
	if (!pEntity)
	{
		ClearDeferredRaycastsForEntity(remainingDeferredRayCasts);
		return;
	}

	IPhysicalEntity* pTargetPhysEnt = pEntity->GetPhysics();
	if (result.hitCount > 0 && pTargetPhysEnt && pTargetPhysEnt == result.hits[0].pCollider) // One face was successful
	{
		// Stop remaining queued raycasts
		ClearDeferredRaycastsForEntity(remainingDeferredRayCasts);

		// Notify the change
		NotifyLineOfSightUpdate(true, hackingData, entityID);
	}
	else if (remainingDeferredRayCasts.size() == 0) // All faces failed, notify the change
	{
		NotifyLineOfSightUpdate(false, hackingData, entityID);
	}
}

//------------------------------------------------------------------------------------------------------------------------
EHackableVisualState CHackingManager::GetGeneralVisualHackingState(SHackingData& hackingData, const EntityId entityId, IEntity* pEntity, const float fDistSqFromClientToObject, const CTacticalManager::TScanningCount scanningCount)
{
	if (!IsCurrentlyHackable(hackingData))
	{
		return eHackableVisualState_None;
	}

	// Different cases need to distinguish for the hacking icons / used for msgs later on
	// 1. Hackable, in visible distance, line of sight, but not in hackable distance (Show visible hacking icon, msg will tell player to move closer)
	// 2. Hackable, in visible distance, no line of sight but scanned (Show visible hacking icon, msg will tell player need line of sight)
	// 3. Hackable, in visible distance, line of sight, and in hackable distance (Show can hack hacking icon, will tell player to press key to hack)
	// 4. Not hackable / not in visible distance / not in line of sight
	if (!IsHackableBasicConditions(pEntity, hackingData) || !IsHackableInVisibleDistance(pEntity, hackingData, fDistSqFromClientToObject))
	{
		return eHackableVisualState_None;
	}
	else // Hackable + in hackable distance
	{
		if (!IsHackableInHackableDistance(pEntity, hackingData, fDistSqFromClientToObject))
		{
			return eHackableVisualState_VisibleIconButNotCloseEnough;
		}
		else
		{
			// Need to wait till UpdateLineOfSightVisualHackingState / UpdateLineOfSightVisualHackingState + deferred ray casts to know for sure
			// So preserve previous state which passed line of sight
			if (hackingData.m_prevVisualState == eHackableVisualState_CanHack) // Prev state is cleared when there's a definitive no line of sight
			{
				return eHackableVisualState_CanHack;
			}
			else if (hackingData.m_prevVisualState == eHackableVisualState_EncryptionLevelTooHigh) // Prev state is cleared when there's a definitive no line of sight
			{
				return eHackableVisualState_EncryptionLevelTooHigh;
			}
			else
			{
				// Don't perform line of sight if not using the test
#if !defined(_RELEASE)
				if (g_pGame->GetHUD()->GetCVars()->hud_HackingLineOfSightEnabled != 1)
				{
					return GetPostLineOfSightVisualState(hackingData);
				}
#endif //!defined(_RELEASE)

				if (entityId == m_currentUsableEntity) // Usable hackables don't need line of sight test
				{
					return GetPostLineOfSightVisualState(hackingData);
				}

				return eHackableVisualState_VisibleIconButNoLineOfSight; // Can't determine further till test for line of sight
			}
		}
		// For now disable needing to scan to determine if know yet if its hackable (Probably don't need this realism)
		/*
		if (scanningCount != CTacticalManager::eScanned_None) // Case 2
		{
			return eHackableVisualState_VisibleIconButNoLineOfSight;
		}
		else // Case 4: Hackable + visible but not scanned and no line of sight, so its still not discovered from perspective of player so treat as not hackable
		{
			return eHackableVisualState_None;
		}
		*/
	}
}

//------------------------------------------------------------------------------------------------------------------------
EHackableVisualState CHackingManager::NotifyLineOfSightUpdate(const bool bLineOfSightSucceeded, SHackingData& hackingData, const EntityId entityId)
{
	const EHackableVisualState visualHackingState = bLineOfSightSucceeded ? GetPostLineOfSightVisualState(hackingData) : eHackableVisualState_VisibleIconButNoLineOfSight;
	if (hackingData.m_prevVisualState != visualHackingState)
	{
		hackingData.m_visualState = visualHackingState;
		hackingData.m_prevVisualState = visualHackingState; // Have definitive answer
	}

	return visualHackingState;
}

//------------------------------------------------------------------------------------------------------------------------
void CHackingManager::ClearDeferredRaycastsForEntity(THackingDeferredRaycasts& deferredRayCasts)
{
	THackingDeferredRaycasts::iterator deferredRayCastsIter = deferredRayCasts.begin();
	const THackingDeferredRaycasts::const_iterator deferredRayCastsIterEnd = deferredRayCasts.end();

	for (; deferredRayCastsIter != deferredRayCastsIterEnd; ++deferredRayCastsIter)
	{
		// Cancel the raycast
		const QueuedRayID& queuedRayID = *deferredRayCastsIter;
		g_pGame->GetRayCaster().Cancel(queuedRayID);

		// Remove from entity mapping
		TDeferredRaycastsMap::iterator deferredRayCastsIterator = m_deferredRaycasts.find(queuedRayID);
		if (deferredRayCastsIterator != m_deferredRaycasts.end())
		{
			m_deferredRaycasts.erase(deferredRayCastsIterator);
		}
	}
	deferredRayCasts.clear();
}

//------------------------------------------------------------------------------------------------------------------------
bool CHackingManager::UpdateHackedOnce(const EntityId entityId)
{
	THackingData::iterator iter = m_hackingData.find(entityId);
	if (iter == m_hackingData.end())
	{
		return false;
	}

	SHackingData& hackingData = iter->second;

	if (hackingData.m_bHackOnce)
	{
		hackingData.m_bIsCurrentlyHackable = false;
	}

	return true;
}

//------------------------------------------------------------------------------------------------------------------------
bool CHackingManager::OnActionHacking(EntityId entityId, const ActionId& actionId, int activationMode, float value)
{
	if (!m_currentHackableEntity)
		return false;

	if (!m_bCurrentlyHacking && (activationMode == eAAM_OnPress))
	{
		// StartHack can fail if entity isn't hackable, cheaper to check once inside
		bool bHackStarted = StartHack(m_currentHackableEntity, NULL); // NULL since want the custom graph to come from entity properties
		if (bHackStarted)
		{
			SetCurrentlyHacking(true);
			return true; // Blocks use action from firing if hacking a usable
		}
	}

	return false;
}

//------------------------------------------------------------------------------------------------------------------------
bool CHackingManager::AddEntityHackingData(const EntityId entityId, const IEntity* pEntity)
{
	THackingData::const_iterator iter = m_hackingData.find(entityId);
	if (iter != m_hackingData.end())
	{
		return false;
	}

	SHackingData hackingData;
	bool bResult = PopulateEntityHackingData(pEntity, hackingData);
	if (bResult)
	{
		m_hackingData.insert(THackingData::value_type(entityId, hackingData));
		return true;
	}

	return false;
}

//------------------------------------------------------------------------------------------------------------------------
bool CHackingManager::RemoveEntityHackingData(const EntityId entityId)
{
	THackingData::iterator iter = m_hackingData.find(entityId);
	if (iter == m_hackingData.end())
	{
		return false;
	}

	// This can happen while hacking if the object being hacked is destroyed
	// End hack without punishment
	if (IsCurrentlyHacking() && m_currentHackableEntity == entityId)
	{
		AbortInternal();
	}

	m_hackingData.erase(iter);

	return true;
}

//------------------------------------------------------------------------------------------------------------------------
const CHackingManager::SHackingData* CHackingManager::GetEntityHackingData(const EntityId entityId) const
{
	const THackingData::const_iterator iter = m_hackingData.find(entityId);
	if (iter == m_hackingData.end())
	{
		return NULL;
	}

	return &(iter->second);
}

//------------------------------------------------------------------------------------------------------------------------
CHackingManager::SHackingData* CHackingManager::GetEntityHackingData(const EntityId entityId)
{
	THackingData::iterator iter = m_hackingData.find(entityId);
	if (iter == m_hackingData.end())
	{
		return NULL;
	}

	return &(iter->second);
}

//------------------------------------------------------------------------------------------------------------------------
CHackingManager::SHackingCooldownData* CHackingManager::GetEntityHackingCooldownData(const EntityId entityId)
{
	SHackingCooldownData* pFoundCooldownData = NULL;
	THackingCooldownData::iterator iter = m_hackingCooldownData.begin();
	const THackingCooldownData::const_iterator iterEnd = m_hackingCooldownData.end();
	while (iter != iterEnd)
	{
		SHackingCooldownData& cooldownData = *iter;
		if (cooldownData.m_entityId == entityId)
		{
			pFoundCooldownData = &cooldownData;
			break;
		}

		++iter;
	}

	return pFoundCooldownData;
}

//------------------------------------------------------------------------------------------------------------------------
float CHackingManager::GetEntityHackingCooldownTime(const EntityId entityId, const EHackingSucceedDelayType delayType, const float fRequestedDelay)
{
	float fActualDelay = fRequestedDelay;

	CHUDCVars* pHUDCvars = g_pGame->GetHUD()->GetCVars();
	CPlayer* pPlayer = static_cast<CPlayer*>(gEnv->pGame->GetIGameFramework()->GetClientActor());
	if (pPlayer)
	{
		if (pPlayer->IsPerkActive(ePerk_SensorPackage))
		{
			float fTypeMultipler;
			if (delayType == eHackingSucceedDelayType_LongerDelayIsGoodForPlayer)
			{
				fTypeMultipler = 1.0f; // To add time
			}
			else
			{
				fTypeMultipler = -1.0f; // To subtract time
			}

			CBasePerk* pPerk = pPlayer->GetPerkInstance(ePerk_SensorPackage);
			if (pPerk)
			{
				if (!gEnv->bMultiplayer && pPerk->IsTier(CBasePerk::eTierSPMaximum)) // Tier lvl can only be checked in SP
				{
					fActualDelay += fTypeMultipler*(fActualDelay*pHUDCvars->hud_HackingPerkMaximumCooldownPercentageChange);
				}
				else
				{
					fActualDelay += fTypeMultipler*(fActualDelay*pHUDCvars->hud_HackingPerkCooldownPercentageChange);
				}
			}
		}
	}

	return fActualDelay;
}

//------------------------------------------------------------------------------------------------------------------------
void CHackingManager::Serialize(TSerialize ser)
{
	uint32 iNumHackingData = (uint32)m_hackingData.size();
	ser.Value("iNumHackingData", iNumHackingData);

	if (ser.IsReading())
	{
		ClearData();

		for (uint32 i = 0; i < iNumHackingData; i++)
		{
			ser.BeginGroup("HackingData");

			EntityId entityId;
			bool bCurrentlyHackable;
			ser.Value("entityId", entityId);
			ser.Value("m_bIsCurrentlyHackable", bCurrentlyHackable);

			IEntity* pEntity = gEnv->pEntitySystem->GetEntity(entityId);
			CRY_ASSERT(pEntity != NULL);
			if (pEntity)
			{
				SHackingData hackingData;
				bool bResult = PopulateEntityHackingData(pEntity, hackingData);
				if (bResult)
				{
					m_hackingData.insert(THackingData::value_type(entityId, hackingData));

					SetHackable(entityId, bCurrentlyHackable);

					// If had cooldown timers running, recreate data here and in custom actions
					float fSucceedCompleteDelay = -1.0f;
					ser.Value("SucceedCompleteDelay", fSucceedCompleteDelay);
					int iSucceedDelayType = (int)eHackingSucceedDelayType_LongerDelayIsGoodForPlayer;
					ser.Value("SucceedCompleteDelayType", iSucceedDelayType);
					if (fSucceedCompleteDelay > 0.0f) // <= 0.0f means was never written
					{
						SHackingCooldownData coolDownData;
						coolDownData.m_entityId = entityId;
						coolDownData.m_fSucceedCompleteDelay = fSucceedCompleteDelay;
						coolDownData.m_succeedDelayType = (EHackingSucceedDelayType)iSucceedDelayType;
						m_hackingCooldownData.push_back(coolDownData);

						// Active custom actions are serialized, it will already be created in correct state
					}
				}
			}

			ser.EndGroup();
		}
	}
	else
	{
		THackingData::iterator iter = m_hackingData.begin();
		const THackingData::const_iterator iterEnd = m_hackingData.end();
		while (iter != iterEnd)
		{
			ser.BeginGroup("HackingData");

			EntityId entityId = iter->first;
			ser.Value("entityId", entityId);
			ser.Value("m_bIsCurrentlyHackable", iter->second.m_bIsCurrentlyHackable);

			// Save currently running cooldown data if it exists
			SHackingCooldownData* pCooldownData = GetEntityHackingCooldownData(entityId);
			if (pCooldownData)
			{
				ser.Value("SucceedCompleteDelay", pCooldownData->m_fSucceedCompleteDelay);
				int iSucceedDelayType = (int)pCooldownData->m_succeedDelayType;
				ser.Value("SucceedCompleteDelayType", iSucceedDelayType);
			}

			ser.EndGroup();

			++iter;
		}
	}
}

//------------------------------------------------------------------------------------------------------------------------
void CHackingManager::Update(float frameTime)
{
	UpdateCooldownData(frameTime);

	if (m_currentHackableEntity == 0)
	{
		return;
	}

	if (m_fHackFailNoHackTimer > 0.0f) // Dont want msg or allow hacking during this time
	{
		m_fHackFailNoHackTimer -= frameTime;
		return;
	}

	if (!IsCurrentlyHacking()) // If actually started hacking, don't want the prompts
	{
		// For now retest line of sight only when hacking not in progress, but this may change depending on design
		const EHackableVisualState prevVisualState = m_currentHackableVisualState;
		EHackableVisualState curVisualState = prevVisualState;
		float fRecheckTimer = m_fRecheckLineOfSightTimer - frameTime;
		if (fRecheckTimer <= 0.0f)
		{
			curVisualState = GetVisualHackingState(m_currentHackableEntity);
			fRecheckTimer = g_pGame->GetHUD()->GetCVars()->hud_HackingRecheckLineOfSightTimer;
		}
		m_fRecheckLineOfSightTimer = fRecheckTimer;

		// Need to update msg for effect + update distance
		float fHackMsgRefreshTimer = m_fHackMsgRefreshTimer - frameTime;
		if (curVisualState != prevVisualState || fHackMsgRefreshTimer <= 0.0f)
		{
			ShowHackingPrompt(true, curVisualState);

			fHackMsgRefreshTimer = g_pGame->GetHUD()->GetCVars()->hud_HackingMsgRefreshTime;
		}
		m_fHackMsgRefreshTimer = fHackMsgRefreshTimer;
	}
}

//------------------------------------------------------------------------------------------------------------------------
bool CHackingManager::IsCurrentlyHackableByUsable(const EntityId entityId) const
{
	const THackingData::const_iterator iter = m_hackingData.find(entityId);
	if (iter == m_hackingData.end())
	{
		return false;
	}

	const SHackingData& hackingData = iter->second;
	if (!IsCurrentlyHackable(hackingData))
		return false;

	if (hackingData.m_bHackableFromUsable)
	{
		return true;
	}

	return false;
}

//------------------------------------------------------------------------------------------------------------------------
bool CHackingManager::IsHackableByUsable(const EntityId entityId) const
{
	const THackingData::const_iterator iter = m_hackingData.find(entityId);
	if (iter == m_hackingData.end())
	{
		return false;
	}

	const SHackingData& hackingData = iter->second;
	if (hackingData.m_bHackableFromUsable)
	{
		return true;
	}

	return false;
}

//------------------------------------------------------------------------------------------------------------------------
float CHackingManager::GetHackTimeFromEncryptionLevel(const EHackingEncryptionLevel encryptionLevel) const
{
	CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
	CRY_ASSERT(pCvars != NULL);

	float fTime;
	switch (encryptionLevel)
	{
	case eHackingEncryptionLevel_Light:
		{
			fTime = pCvars->hud_HackingEncryptionTimeLight;
		}
		break;
	case eHackingEncryptionLevel_Medium:
		{
			fTime = pCvars->hud_HackingEncryptionTimeMedium;
		}
		break;
	case eHackingEncryptionLevel_Strong:
		{
			fTime = pCvars->hud_HackingEncryptionTimeStrong;
		}
		break;
	case eHackingEncryptionLevel_Insane:
		{
			fTime = pCvars->hud_HackingEncryptionTimeInsane;
		}
		break;
	case eHackingEncryptionLevel_Ludicrous:
		{
			fTime = pCvars->hud_HackingEncryptionTimeLudicrous;
		}
		break;
	default:
		{
			fTime = pCvars->hud_HackingEncryptionTimeNone;
		}
	}

	return fTime;
}

//------------------------------------------------------------------------------------------------------------------------
string CHackingManager::GetEncryptionStringFromlevel(const EHackingEncryptionLevel encryptionLevel) const
{
	if (encryptionLevel == eHackingEncryptionLevel_Light)
	{
		return "@hud_hacking_encryptionlevel_light";
	}
	else if (encryptionLevel == eHackingEncryptionLevel_Medium)
	{
		return "@hud_hacking_encryptionlevel_medium";
	}
	else if (encryptionLevel == eHackingEncryptionLevel_Strong)
	{
		return "@hud_hacking_encryptionlevel_strong";
	}
	else if (encryptionLevel == eHackingEncryptionLevel_Insane)
	{
		return "@hud_hacking_encryptionlevel_insane";
	}
	else if (encryptionLevel == eHackingEncryptionLevel_Ludicrous)
	{
		return "@hud_hacking_encryptionlevel_ludicrous";
	}
	else
	{
		return "@hud_hacking_encryptionlevel_none";
	}
}

//------------------------------------------------------------------------------------------------------------------------
bool CHackingManager::IsHackHasFailurePunishment(const EntityId entityId) const
{
	return true;
}

//------------------------------------------------------------------------------------------------------------------------
void CHackingManager::ResetHackingData()
{
	// Need to clear and retest all entities if hackable since might have been updated in editor
	m_hackingData.clear();
	m_hackingCooldownData.clear();

	CTacticalManager* pTacticalManager = g_pGame->GetTacticalManager();
	if (!pTacticalManager)
		return;

	const CTacticalManager::TAllTacticalPoints& allTacPoints = pTacticalManager->GetAllTacticalPoints();

	CTacticalManager::TAllTacticalPoints::const_iterator iter = allTacPoints.begin();
	const CTacticalManager::TAllTacticalPoints::const_iterator iterEnd = allTacPoints.end();

	while (iter != iterEnd)
	{
		const CTacticalManager::TInterestPoints& interestPoints = *iter;

		const size_t numInterestPoints = interestPoints.size();
		for (size_t i = 0; i < numInterestPoints; i++)
		{
			const CTacticalManager::STacticalInterestPoint& interestPoint = interestPoints[i];

			const EntityId entityId = interestPoint.m_entityId;
			IEntity* pEntity = gEnv->pEntitySystem->GetEntity(entityId);
			if (pEntity)
			{
				AddEntityHackingData(entityId, pEntity); // This only succeeds if hacking property in entity properties bIsHackable is true
			}
		}

		++iter;
	}
}

//------------------------------------------------------------------------------------------------------------------------
bool CHackingManager::PopulateEntityHackingData(const IEntity* pEntity, SHackingData& hackingData)
{
	CRY_ASSERT(pEntity != NULL);
	if (!pEntity)
		return false;

	IScriptTable *pEntityScript = pEntity->GetScriptTable();
	if (pEntityScript)
	{
		SmartScriptTable propertiesTable;
		SmartScriptTable hackingTable;
		bool result = pEntityScript->GetValue("Properties", propertiesTable);
		if(result)
		{
			result = propertiesTable->GetValue("Hacking", hackingTable);
			if(result)
			{
				int hackingVal = 0;
				result = hackingTable->GetValue("bHackable", hackingVal);
				if (result)
				{
					if (hackingVal == 1)
					{
						// Not sure why getting the MinHackDistance and MaxHackDistance can't be retrieved as floats
						// so for now convert from string
						float fMinHackDistanceSq = 0.0f;
						float fMaxHackDistanceSq = 0.0f;

						ScriptAnyValue anyVal;
						//				if (hackingTable->GetValue("MinHackDistance", fMinHackDistanceSq))
						if ( (hackingTable->GetValueAny("MinHackDistance", anyVal)) &&
							(anyVal.GetVarType() == svtString) )
						{
							const char* szVal = anyVal.str;
							fMinHackDistanceSq = (float)atof(szVal);

							fMinHackDistanceSq -= FLT_EPSILON;
							fMinHackDistanceSq *= fMinHackDistanceSq;
						}
						else // Shouldn't happen
						{
							return false;
						}

						//				if (hackingTable->GetValue("MaxHackDistance", fMaxHackDistanceSq))
						if ( (hackingTable->GetValueAny("MaxHackDistance", anyVal)) &&
							(anyVal.GetVarType() == svtString) )
						{
							const char* szVal = anyVal.str;
							fMaxHackDistanceSq = (float)atof(szVal);

							fMaxHackDistanceSq += FLT_EPSILON;
							fMaxHackDistanceSq *= fMaxHackDistanceSq;
						}
						else // Shouldn't happen
						{
							return false;
						}

						char* szHackingGraph = NULL;
						hackingTable->GetValue("customaction_CustomAction", szHackingGraph);

						bool bHackOnce = false;
						int hackOnceVal = 0;
						result = hackingTable->GetValue("bHackOnce", hackOnceVal);
						if (result)
						{
							if (hackOnceVal == 1)
							{
								bHackOnce = true;
							}
						}
						else
						{
							GameWarning("CHackingManager::AddEntityHackingData: Missing attribute: bHackOnce");
							return false;
						}

						bool bIgnoreLineOfSight = false;
						int ignoreLineOfSightVal = 0;
						result = hackingTable->GetValue("bIgnoreLineOfSight", ignoreLineOfSightVal);
						if (result)
						{
							if (ignoreLineOfSightVal == 1)
							{
								bIgnoreLineOfSight = true;
							}
						}

						bool bHackableFromUsable = false;
						int hackableFromUsableVal = 0;
						result = hackingTable->GetValue("bHackableFromUsable", hackableFromUsableVal);
						if (result)
						{
							if (hackableFromUsableVal == 1)
							{
								bHackableFromUsable = true;
							}
						}

						char* szHackInfoText = NULL;
						hackingTable->GetValue("HackInfoText", szHackInfoText);

						int iEncryptionLevel = (int)eHackingEncryptionLevel_None;
						hackingTable->GetValue("eiHackEncryption", iEncryptionLevel);
						hackingData.m_encryptionLevel = (EHackingEncryptionLevel)iEncryptionLevel;

						hackingData.m_bIsCurrentlyHackable = true;
						hackingData.m_bHackableFromUsable = bHackableFromUsable;
						hackingData.m_bHackOnce = bHackOnce;
						hackingData.m_bIgnoreLineOfSight = bIgnoreLineOfSight;
						hackingData.m_customHackGraph = szHackingGraph;
						hackingData.m_hackInfoText = szHackInfoText;
						hackingData.m_fMaxHackDistanceSq = fMaxHackDistanceSq;
						hackingData.m_fMinHackDistanceSq = fMinHackDistanceSq;
						hackingData.m_visualState = eHackableVisualState_None;
						hackingData.m_prevVisualState = eHackableVisualState_None;

						return true;
					}
				}
			}
		}
	}

	return false;
}

//------------------------------------------------------------------------------------------------------------------------
void CHackingManager::ClearCurrentHackingData()
{
	SetCurrentlyHacking(false, true);
	ShowHackingPrompt(false);
	m_bVisorEnabled = false;
	m_currentCenterEntity = 0;
	m_currentUsableEntity = 0;
	m_currentHackableEntity = 0;
	m_currentUsableInteractionType = eInteraction_None;
	m_fHackFailNoHackTimer = 0.0f;
}

//------------------------------------------------------------------------------------------------------------------------
void CHackingManager::UpdateHackableEntity(const bool bForceUpdate)
{
	CRY_ASSERT(!m_bCurrentlyHacking); // Shouldn't be changing hackable target if hacking is in progress, hack needs to be stopped first
	if (!m_bCurrentlyHacking)
	{
		EntityId updatedHackableEntity = 0;

		if (m_bVisorEnabled) // Checking usable first, then center entity
		{
			// Usable entity has priority over center entity
			if (m_currentUsableEntity != 0)
			{
				if (m_currentUsableInteractionType != eInteraction_None && IsCurrentlyHackableByUsable(m_currentUsableEntity))
				{
					updatedHackableEntity = m_currentUsableEntity;
				}
			}

			if (updatedHackableEntity == 0 && m_currentCenterEntity != 0)
			{
				if (IsCurrentlyHackable(m_currentCenterEntity))
				{
					updatedHackableEntity = m_currentCenterEntity;
				}
			}
		}
		else // Only checking usable outside of visor
		{
			// Usable entity has priority over center entity
			if (m_currentUsableEntity != 0)
			{
				if (m_currentUsableInteractionType != eInteraction_None && IsCurrentlyHackableByUsable(m_currentUsableEntity))
				{
					updatedHackableEntity = m_currentUsableEntity;
				}
			}
		}

		if (bForceUpdate || updatedHackableEntity != m_currentHackableEntity)
		{
			ShowHackingPrompt(false);
			m_currentHackableVisualState = eHackableVisualState_None;
			m_currentHackableEntity = updatedHackableEntity;
			m_fRecheckLineOfSightTimer = 0.0f;
			m_fHackMsgRefreshTimer = 0.0f;
		}
	}
}

//------------------------------------------------------------------------------------------------------------------------
void CHackingManager::SetVisorEnabled(const bool bEnabled)
{
	if (m_bVisorEnabled == bEnabled)
		return;

	m_bVisorEnabled = bEnabled;

	if (bEnabled)
	{
		if (!m_bCurrentlyHacking) // Don't interrupt hacking since current hacking already means executed from usable
		{
			UpdateHackableEntity();
		}
	}
	else
	{
		if (m_bCurrentlyHacking) // Closing visor aborts for both usable and center entity
		{
			if (m_bCloseVisorAfterHackingEnded)
			{
				m_bCloseVisorAfterHackingEnded = false;
			}
			CheckAndAbortEntityHack(m_currentHackableEntity);
		}
		else
		{
			UpdateHackableEntity();
		}
	}
}

//------------------------------------------------------------------------------------------------------------------------
void CHackingManager::CenterEntityChanged(const EntityId newEntityId)
{
	m_currentCenterEntity = newEntityId;

	if (!m_bCurrentlyHacking)
	{
		UpdateHackableEntity();
	}
}

//------------------------------------------------------------------------------------------------------------------------
bool CHackingManager::CheckAndAbortEntityHack(const EntityId entityId)
{
	if (m_bCurrentlyHacking && m_currentHackableEntity == entityId) // Could have other hacks started from CFlowNode_ControlHacking, not concerned with them
	{
		const THackingData::const_iterator iter = m_hackingData.find(entityId);
		if (iter == m_hackingData.end())
		{
			return false;
		}

		const SHackingData& hackingData = iter->second;

		IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_currentHackableEntity);
		CRY_ASSERT(pEntity != NULL);
		if (!pEntity)
			return false;

		ICustomActionManager* pCustomActionManager = gEnv->pGame->GetIGameFramework()->GetICustomActionManager();
		CRY_ASSERT(pCustomActionManager != NULL);

		// Previous entity might be in start hacking / succeeded states, if so, need to abort
		ICustomAction* pCustomAction = pCustomActionManager->GetActiveCustomAction(pEntity);
		if (pCustomAction && pCustomAction->GetCurrentState() == CAS_Started) // Only aborting when its started, not succeeded
		{
			pCustomAction->AbortAction();

			AbortInternal();

			if (IsHackHasFailurePunishment(entityId))
			{
				CPlayer* pPlayer = static_cast<CPlayer*>(gEnv->pGame->GetIGameFramework()->GetClientActor());
				if (pPlayer)
				{
					// EMP player
					SNanoSuitEvent nanoEvent;
					nanoEvent.event = eNanoSuitEvent_EMP_DISCHARGE;
					pPlayer->SendActorSuitEvent(nanoEvent);

					// Alert enemy on player
					tAIObjectID hackedEntityAIObjectID = 0;
					const EntityId localPlayer = pPlayer->GetEntityId();
					IEntity* pLocalPlayerEntity = gEnv->pEntitySystem->GetEntity(localPlayer);
					IEntity* pHackedEntity = gEnv->pEntitySystem->GetEntity(entityId);
					if (pHackedEntity)
					{
						hackedEntityAIObjectID = pHackedEntity->GetAIObjectID();
					}

					if (pLocalPlayerEntity && hackedEntityAIObjectID != 0)
					{
						TargetTrackHelpers::SStimulusEvent eventInfo;
						eventInfo.vPos = pLocalPlayerEntity->GetWorldPos();
						eventInfo.eStimulusType = TargetTrackHelpers::eEST_Visual;
						eventInfo.eTargetThreat = AITHREAT_AGGRESSIVE;
						gEnv->pAISystem->GetTargetTrackManager()->HandleStimulusEventForAgent(pHackedEntity->GetAIObjectID(), pLocalPlayerEntity->GetAIObjectID(), "VisualPrimary", eventInfo);
					}
				}
			}

			return true;
		}
	}

	return false;
}

//------------------------------------------------------------------------------------------------------------------------
void CHackingManager::AbortInternal()
{
	SetCurrentlyHacking(false);

	// Flownodes and hud hacking objects need to cleaned up
	SHUDEvent timedHackingEvent(eHUDEvent_OnTimedHacking);
	timedHackingEvent.AddData(SHUDEventData((int)eETimedHackingEventType_Deactivate));
	CHUDEventDispatcher::CallEvent(timedHackingEvent);

	SHUDEvent gameHackingEvent(eHUDEvent_OnGameHacking);
	gameHackingEvent.AddData(SHUDEventData((int)eHGE_Stop));
	gameHackingEvent.AddData(SHUDEventData((int)m_currentCenterEntity));
	CHUDEventDispatcher::CallEvent(gameHackingEvent);

	// Play force feedback failure response (Constant response stopped in SetCurrentlyHacking
	if (m_fxIdHackingFailure != InvalidForceFeedbackFxId)
	{
		IForceFeedbackSystem* pForceFeedback = g_pGame->GetIGameFramework()->GetIForceFeedbackSystem();
		CRY_ASSERT(pForceFeedback != NULL);
		pForceFeedback->PlayForceFeedbackEffect(m_fxIdHackingFailure, SForceFeedbackRuntimeParams(1.0f, 0.0f));
	}

	m_fHackFailNoHackTimer = g_pGame->GetHUD()->GetCVars()->hud_HackingFailNoHackTime; // Set up the no hack timer since failed
}

//------------------------------------------------------------------------------------------------------------------------
void CHackingManager::SetCurrentlyHacking(const bool bHacking, bool bOnlySetValue)
{
	if (m_bCurrentlyHacking != bHacking)
	{
		m_bCurrentlyHacking = bHacking;

		// If starting hack from usable outside of visor, auto open visor and ensure auto close
		if (bHacking)
		{
			ShowHackingPrompt(true); // Want empty msg to block visor hint while hacking

			if (m_currentHackableEntity == m_currentUsableEntity && !m_bVisorEnabled)
			{
				m_bCloseVisorAfterHackingEnded = true;

				if (!bOnlySetValue)
				{
					ToggleVisor();
				}
			}

			// Start constant force feedback response
			if (m_fxIdHackingInProgress != InvalidForceFeedbackFxId)
			{
				IForceFeedbackSystem* pForceFeedback = g_pGame->GetIGameFramework()->GetIForceFeedbackSystem();
				CRY_ASSERT(pForceFeedback != NULL);
				pForceFeedback->PlayForceFeedbackEffect(m_fxIdHackingInProgress, SForceFeedbackRuntimeParams(1.0f, 0.0f));
			}

			/* Moved to CHUD_Hacking::StartHackingGame to avoid camera being locked forever if something unexpected happened and hacking started but graph was incomplete or minigame failed to start
			// Want to always focus on hackable object
			CActor* pLocalActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
			if (pLocalActor)
			{
				pLocalActor->SetForceLookAtTargetId(m_currentHackableEntity, g_pGame->GetHUD()->GetCVars()->hud_HackingLookatInterpolationTime);
			}
			*/
		}
		else
		{
			if (m_bCloseVisorAfterHackingEnded)
			{
				m_bCloseVisorAfterHackingEnded = false;

				if (!bOnlySetValue)
				{
					ToggleVisor();
				}
			}

			ShowHackingPrompt(false); // Removes empty msg covering other msgs

			if (!bOnlySetValue)
			{
				UpdateHackableEntity(true); // Could be new entity or refresh for hacking one that just got aborted
			}

			// Stop constant force feedback response (Failure / success fx get played after this function call)
			if (m_fxIdHackingInProgress != InvalidForceFeedbackFxId)
			{
				IForceFeedbackSystem* pForceFeedback = g_pGame->GetIGameFramework()->GetIForceFeedbackSystem();
				CRY_ASSERT(pForceFeedback != NULL);
				pForceFeedback->StopForceFeedbackEffect(m_fxIdHackingInProgress);
			}

			// Disable auto focus on hackable object
			CActor* pLocalActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
			if (pLocalActor)
			{
				pLocalActor->SetLookAtTargetId(0);
			}
		}
	}
}

//------------------------------------------------------------------------------------------------------------------------
bool CHackingManager::IsHackableInLineOfSight(SHackingData& hackingData, const EntityId entityId, IEntity* pEntity, const Vec3&	worldPos, const Vec3& clientPos, const RayCastResult& result)
{
	// Want to fake succeed line of sight if not using the test
#if !defined(_RELEASE)
	if (g_pGame->GetHUD()->GetCVars()->hud_HackingLineOfSightEnabled != 1)
	{
		return true;
	}
#endif //!defined(_RELEASE)

	if (hackingData.m_bIgnoreLineOfSight || entityId == m_currentUsableEntity) // Explicitly set + usable hackables don't need line of sight test
	{
		return true;
	}

	CRY_ASSERT(pEntity);
	IActor* pClientActor = g_pGame->GetIGameFramework()->GetClientActor();

	if (result.hitCount > 0 && pClientActor)
	{
		CTacticalManager* pTacticalManager = g_pGame->GetTacticalManager();
		CRY_ASSERT(pTacticalManager != NULL);
		
		if (pEntity == gEnv->pEntitySystem->GetEntityFromPhysics(result.hits[0].pCollider))			
		{
			return true;
		}
		else
		{
			const EntityId overEntityId = pTacticalManager->GetOverrideEntity(entityId);
			if (overEntityId != 0)
			{				
				return false; // Don't perform facing sides of bounding box test if has a tactical override entity
			}

			// Need to further test facing sides of the bounding box to support hacking complex entities

			PhysSkipList skipList;

			IItem* pItem = pClientActor->GetCurrentItem();
			if (pItem)
			{

				CWeapon* pWeapon = static_cast<CWeapon*>(pItem->GetIWeapon());
				if(pWeapon)
				{
					CSingle::GetSkipEntities(pWeapon, skipList);
				}
			}

			AABB box;
			pEntity->GetWorldBounds(box);
			const Vec3 centerPoint = box.GetCenter();
			const Vec3& minPoint = box.min;
			const Vec3& maxPoint = box.max;

			THackingComparePointsData points;
			SHackingComparePointData pointData;

			// Z axis faces
			pointData.m_point = centerPoint;
			pointData.m_point.z = minPoint.z;
			pointData.m_fDistSqFromClientToPoint = clientPos.GetSquaredDistance(pointData.m_point);
			points.push_back(pointData);
			pointData.m_point.z = maxPoint.z;
			pointData.m_fDistSqFromClientToPoint = clientPos.GetSquaredDistance(pointData.m_point);
			points.push_back(pointData);

			// Y axis faces
			pointData.m_point = centerPoint;
			pointData.m_point.y = minPoint.y;
			pointData.m_fDistSqFromClientToPoint = clientPos.GetSquaredDistance(pointData.m_point);
			points.push_back(pointData);
			pointData.m_point.y = maxPoint.y;
			pointData.m_fDistSqFromClientToPoint = clientPos.GetSquaredDistance(pointData.m_point);
			points.push_back(pointData);

			// X axis faces
			pointData.m_point = centerPoint;
			pointData.m_point.x = minPoint.x;
			pointData.m_fDistSqFromClientToPoint = clientPos.GetSquaredDistance(pointData.m_point);
			points.push_back(pointData);
			pointData.m_point.x = maxPoint.x;
			pointData.m_fDistSqFromClientToPoint = clientPos.GetSquaredDistance(pointData.m_point);
			points.push_back(pointData);
			
			std::sort(points.begin(), points.end(), compareHackingPoints());

		#if ENABLE_HUD_EXTRA_DEBUG
			if (g_pGame->GetHUD()->GetCVars()->hud_HackingDebugDraw != 0) // Show where raycasts are hitting
			{
				IRenderAuxGeom* pAuxGeom = gEnv->pRenderer->GetIRenderAuxGeom();
				const ColorF debugDrawColor(1.0f, 0.75f, 0.0f, 1.0f);

				// Now raycast 3 possible facing center points
				for (int i = 0; i < 3; i++)
				{
					const SHackingComparePointData& comparePointData = points[i];

					pAuxGeom->DrawSphere(comparePointData.m_point, 0.2f, debugDrawColor);
				}
			}
		#endif // ENABLE_HUD_EXTRA_DEBUG

			// Now raycast 3 possible facing center points
			for (int i = 0; i < 3; i++)
			{
				const SHackingComparePointData& comparePointData = points[i];

				const Vec3 dir = (comparePointData.m_point - clientPos).GetNormalizedSafe() * g_pGame->GetHUD()->GetCVars()->hud_HackingHackRangeDistance;
				const uint32 raycastID = g_pGame->GetRayCaster().Queue(
							RayCastRequest::MediumPriority,
							RayCastRequest(clientPos, dir,
							ent_all,
							((geom_colltype_ray << rwi_colltype_bit) | rwi_colltype_any | (10 & rwi_pierceability_mask)),
							!skipList.empty() ? &skipList[0] : NULL,
							skipList.size()),
							functor(*this, &CHackingManager::OnRayCastResult));

				hackingData.m_deferredRaycasts.push_back(raycastID);
				m_deferredRaycasts.insert(TDeferredRaycastsMap::value_type(raycastID, entityId));
			}
		}
	}

	return false;
}

//------------------------------------------------------------------------------------------------------------------------
bool CHackingManager::IsHackableInVisibleDistance(IEntity* pEntity, const SHackingData& hackingData, const float fDistSqFromClientToObject) const
{
	const float fRangeDistance = g_pGame->GetHUD()->GetCVars()->hud_HackingVisibleRangeDistance;

	if (fRangeDistance > -1.0f)
	{
		if (fDistSqFromClientToObject <= (fRangeDistance*fRangeDistance))
		{
			return true;
		}		
	}

	// Check override 
	const float fMaxHackDistanceSq = hackingData.m_fMaxHackDistanceSq;
	if ( (fMaxHackDistanceSq > FLT_EPSILON) &&
			 (fDistSqFromClientToObject >= hackingData.m_fMinHackDistanceSq) &&
			 (fDistSqFromClientToObject <= fMaxHackDistanceSq) )
	{
		return true;
	}

	return false;
}

//------------------------------------------------------------------------------------------------------------------------
bool CHackingManager::IsHackableInHackableDistance(IEntity* pEntity, const SHackingData& hackingData, const float fDistSqFromClientToObject) const
{
	// Must be greater than the min but less than the max distance
	const float fRangeDistance = g_pGame->GetHUD()->GetCVars()->hud_HackingHackRangeDistance;

	if (fRangeDistance > -1.0f)
	{
		if (fDistSqFromClientToObject <= (fRangeDistance*fRangeDistance))
		{
			return true;
		}		
	}

	// Check override 
	const float fMaxHackDistanceSq = hackingData.m_fMaxHackDistanceSq;
	if ( (fMaxHackDistanceSq > FLT_EPSILON) &&
		(fDistSqFromClientToObject >= hackingData.m_fMinHackDistanceSq) &&
		(fDistSqFromClientToObject <= fMaxHackDistanceSq) )
	{
		return true;
	}

	return false;
}

//------------------------------------------------------------------------------------------------------------------------
bool CHackingManager::IsHackableBasicConditions(IEntity* pEntity, const SHackingData& hackingData) const
{
	CRY_ASSERT(pEntity != NULL);
	if (!pEntity)
		return false;

	// Can only hack if entity has hackable property enabled, and entity doesn't have a hack in progress
	ICustomActionManager* pCustomActionManager = gEnv->pGame->GetIGameFramework()->GetICustomActionManager();
	CRY_ASSERT(pCustomActionManager != NULL);
	ICustomAction* pCustomAction = pCustomActionManager->GetActiveCustomAction(pEntity);
	if (pCustomAction) // Can't start hacking if a hack is currently in progress
		return false;

	if(pEntity->IsHidden())
		return false;

	bool bHasLinkedVehicle = false;
	IActor* pActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(pEntity->GetId());
	if (pActor != NULL && pActor->GetLinkedVehicle())
	{
		bHasLinkedVehicle = true;
	}
	if(pEntity->GetParent() && !bHasLinkedVehicle)
		return false;

	IEntityClass* pClass = pEntity->GetClass();
	if(!pClass)
		return false;

	// Don't allow hacking destroyed vehicles
	IVehicle* pVehicle;
	pVehicle = gEnv->pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(pEntity->GetId());
	if(pVehicle && pVehicle->IsDestroyed())
		return false;

	return true;
}

void CHackingManager::ToggleVisor()
{
	CPlayer* pPlayer = static_cast<CPlayer*>(gEnv->pGame->GetIGameFramework()->GetClientActor());
	if (pPlayer)
	{
		CPlayerInput* pPlayerInput = static_cast<CPlayerInput*>(pPlayer->GetPlayerInput());
		if (pPlayerInput)
		{
			pPlayerInput->OnAction(g_pGame->Actions().nanosuit_visor, eAAM_OnPress, 0.0f);
		}
	}
}

EHackableVisualState CHackingManager::GetPostLineOfSightVisualState(const SHackingData& hackingData) const
{
	// Test if suit can handle the encryption level of hackable
	if (CanSuitHandleHackEncryption(hackingData))
	{
		return eHackableVisualState_CanHack;
	}
	else
	{
		return eHackableVisualState_EncryptionLevelTooHigh;
	}
}

void CHackingManager::UpdateCooldownData(const float fFrameTime)
{
	// Update cooldown data
	if (m_hackingCooldownData.size() > 0)
	{
		THackingCooldownData::iterator iter = m_hackingCooldownData.begin();
		const THackingCooldownData::const_iterator iterEnd = m_hackingCooldownData.end();
		while (iter != iterEnd)
		{
			SHackingCooldownData& cooldownData = *iter;
			const float fUpdatedTime = cooldownData.m_fSucceedCompleteDelay - fFrameTime;
			if (fUpdatedTime <= 0.0f)
			{
				// Notify complete
				ICustomActionManager* pCustomActionManager = gEnv->pGame->GetIGameFramework()->GetICustomActionManager();
				CRY_ASSERT(pCustomActionManager != NULL);

				IEntity* pEntity = gEnv->pEntitySystem->GetEntity(cooldownData.m_entityId);
				CRY_ASSERT(pEntity != NULL);
				ICustomAction* pCustomAction = pCustomActionManager->GetActiveCustomAction(pEntity);
				CRY_ASSERT(pCustomAction != NULL); // If custom action somehow stopped, data should have been removed too
				if (pCustomAction)
				{
					ECustomActionState curState = pCustomAction->GetCurrentState();
					CRY_ASSERT(curState == CAS_SucceededWait); // Data should have been updating if somehow this state changed
					if (curState == CAS_SucceededWait)
					{
						pCustomAction->SucceedWaitCompleteAction();
					}
				}

				// Remove data
				THackingCooldownData::iterator iterToRemove = iter;
				++iter;
				m_hackingCooldownData.erase(iterToRemove);
			}
			else
			{
				cooldownData.m_fSucceedCompleteDelay = fUpdatedTime;
				++iter;
			}
		}
	}
}

bool CHackingManager::InitForceFeedbackFx()
{
	IForceFeedbackSystem* pForceFeedbackSystem = g_pGame->GetIGameFramework()->GetIForceFeedbackSystem();
	if (pForceFeedbackSystem)
	{
		m_fxIdHackingInProgress = pForceFeedbackSystem->GetEffectIdByName("hackingInprogress");
		m_fxIdHackingFailure = pForceFeedbackSystem->GetEffectIdByName("hackingFailure");
		m_fxIdHackingSuccess = pForceFeedbackSystem->GetEffectIdByName("hackingSuccess");
	}

	if ( (m_fxIdHackingInProgress != InvalidForceFeedbackFxId) &&
		   (m_fxIdHackingFailure != InvalidForceFeedbackFxId) &&
			 (m_fxIdHackingSuccess != InvalidForceFeedbackFxId) )
	{
		return true;
	}

	return false;
}

//////////////////////////////////////////////////////////////////////////

/*static*/ void CmdSetSuitHackingEncryptionLevel(IConsoleCmdArgs* pArgs)
{
	CHackingManager* pHackingManager = g_pGame->GetHackingManager();
	CRY_ASSERT(pHackingManager);
	if (pHackingManager)
	{
		if (pArgs->GetArgCount() < 2)
			return;

		const char* szEncryptionLevelName = pArgs->GetArg(1);
		CHackingManager::EHackingEncryptionLevel encryptionLevel = CHackingManager::eHackingEncryptionLevel_None;
		if (!stricmp(szEncryptionLevelName, "Ludicrous"))
		{
			encryptionLevel = CHackingManager::eHackingEncryptionLevel_Ludicrous;
		}
		else if (!stricmp(szEncryptionLevelName, "Insane"))
		{
			encryptionLevel = CHackingManager::eHackingEncryptionLevel_Insane;
		}
		else if (!stricmp(szEncryptionLevelName, "Strong"))
		{
			encryptionLevel = CHackingManager::eHackingEncryptionLevel_Strong;
		}
		else if (!stricmp(szEncryptionLevelName, "Medium"))
		{
			encryptionLevel = CHackingManager::eHackingEncryptionLevel_Medium;
		}
		else if (!stricmp(szEncryptionLevelName, "Light"))
		{
			encryptionLevel = CHackingManager::eHackingEncryptionLevel_Light;
		}

		pHackingManager->SetBaseSuitEncryptionLevel(encryptionLevel);
	}
}
