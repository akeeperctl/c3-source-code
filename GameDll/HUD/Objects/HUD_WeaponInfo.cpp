#include "StdAfx.h"
#include "HUD/Objects/HUD_WeaponInfo.h"
#include "HUD/HUDDefines.h"
#include "HUD/IHUDAsset.h"

#include "PlayerPlugin_Interaction.h"
#include "Player.h"
#include "Weapon.h"
#include "WeaponStats.h"
#include "FireMode.h"
#include "FireModeParams.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUD_BootSystem.h"

#define FADE_OUT_TIME 1.f
#define FADE_IN_TIME 0.075f
#define SHOW_DELAY 0.45f

//////////////////////////////////////////////////////////////////////////
void CHUD_WeaponInfo::CWeaponStatsData::Clear(bool bForceClear)
{
	if (bForceClear)
	{
		m_bTimerRunning = false;
		m_fTimer = 0.0f;
		m_toShowWeapon = 0;
		m_toShowWeaponFiremode = -1;
		m_toCompareWithWeapon = 0;
		m_toCompareWithWeaponFiremode = -1;
		m_bDirty = false;
		m_bActive = false;
		m_fAlpha = 100.0f;

		m_bInShowDelay = false;
		m_bFadeingIn = false;
		m_bFadeingOut = false;
		m_fElapsedShouldShowTime = 0.0f;
		m_fElapsedFadeOutTime = 0.0f;
		m_fElapsedFadeInTime = 0.0f;
	}
	else
	{
		m_bFadeingIn = false;
		m_bInShowDelay = false;
		m_bFadeingOut = true;
	}
}


bool CHUD_WeaponInfo::CWeaponStatsData::ShowWeaponStats(const EntityId toShowWeapon, 
																												const EntityId toCompareWithWeapon, 
																												const float fDuration,
																												const float fShowDelay,
																												const float fFadeInTime,
																												const float fFadeOutTime)
{
	// Check to make sure item to show stats for is actually a weapon
	if (GetWeaponStats(toShowWeapon) == NULL)
	{
		return false;
	}

	Clear(true); // Incase effects were running

	if (toCompareWithWeapon != 0)
	{
		// Check to make sure item to show stats for is actually a weapon
		if (GetWeaponStats(toCompareWithWeapon) != NULL) // Valid case, could be comparing to visor
		{
			m_toCompareWithWeapon = toCompareWithWeapon;
		}
		else
		{
			m_toCompareWithWeapon = 0;
		}
	}
	else // Valid case if not comparing
	{
		m_toCompareWithWeapon = 0;
	}

	m_toShowWeapon = toShowWeapon;
	m_fTimer = fDuration;
	if (fabs(fDuration + 1) >= FLT_EPSILON) // Not -1.0f
	{
		m_bTimerRunning = true;
	}
	m_bInShowDelay = true;
	m_fElapsedShouldShowTime = 0.f;

	m_fShowDelayTime = fShowDelay;
	m_fFadeOutTime = fFadeOutTime;
	m_fFadeInTime = fFadeInTime;

	m_bDirty = true;
	m_bActive = true;
	// Visibility changed in update

	return true;
}



const CWeapon* CHUD_WeaponInfo::CWeaponStatsData::GetWeapon( const EntityId entityID ) const
{
	if (entityID == 0)
		return NULL;

	CItem* pItem = static_cast<CItem*>(g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(entityID));
	if (!pItem)
		return NULL;

	CWeapon* pWeaponItem = static_cast<CWeapon*>(pItem->GetIWeapon());

	return pWeaponItem;
}



const CWeaponStats* CHUD_WeaponInfo::CWeaponStatsData::GetWeaponStats( const EntityId entityID ) const
{
	const CWeapon* pWeapon = GetWeapon(entityID);
	if (!pWeapon)
		return NULL;

	return pWeapon->GetWeaponStats();
}



//////////////////////////////////////////////////////////////////////////


CHUD_WeaponInfo::CHUD_WeaponInfo()
: m_pActiveData(NULL) // Visor is off by default:
, m_pTempToShowStats(NULL)
, m_pTempToCompareStats(NULL)
, m_pObjectRoot(NULL)
, m_pWeaponName(NULL)
, m_bShowing(false)
, m_bVisorActive(false)
, m_bWeaponSwitchInProgress(false)
, m_stateActive(false)
, m_isBooting(false)
, m_currentEquippedWeapon(0)
, m_centerEntityScannable(0)
, m_hudStyle(eHUDStyle_Normal)
{
	m_pTempToShowStats = new CWeaponStats();
	m_pTempToCompareStats = new CWeaponStats();

	for (int i = 0; i < eWeaponDataShowType_NumTypes; i++)
	{
		m_showData.push_back(CWeaponStatsData());
	}

	CRY_ASSERT(eWeaponDataShowType_NumTypes > 0);
	m_pActiveData = &m_showData[0];
}



CHUD_WeaponInfo::~CHUD_WeaponInfo()
{
	SAFE_DELETE(m_pTempToShowStats);
	SAFE_DELETE(m_pTempToCompareStats);
}



void CHUD_WeaponInfo::Init()
{
	IHUDAsset* pWeaponInfo = GetAsset("weaponinfo");
	HUD_FLASHVAROBJ_REG( pWeaponInfo, "WeaponInformations", m_pObjectRoot );
	if(m_hudStyle!=eHUDStyle_Alien)
	{
		HUD_FLASHVAROBJ_REG( pWeaponInfo, "WeaponInformations.WeaponName", m_pWeaponName );
	}
}



void CHUD_WeaponInfo::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_pWeaponName);
	HUD_FLASHOBJ_SAFERELEASE(m_pObjectRoot);
}



void CHUD_WeaponInfo::OnHUDEvent(const SHUDEvent& event)
{
	switch (event.eventType)
	{
	case eHUDEvent_OnUsableChanged :
		{
			const SInteractionInfo* pInteractionInfo = (const SInteractionInfo*)event.GetData(0).GetPtr();
			CRY_ASSERT(pInteractionInfo != NULL);
			if (!pInteractionInfo)
				return;

			CWeaponStatsData* pShowData = &m_showData[eWeaponDataShowType_UsableData];

			bool bShowWeaponStats = false;
			EInteractionType interactionType = pInteractionInfo->interactionType;
			if (interactionType == eInteraction_PickupItem || interactionType == eInteraction_ExchangeItem)
			{
				CPlayer* pPlayer = static_cast<CPlayer*>(gEnv->pGame->GetIGameFramework()->GetClientActor());
				if(!pPlayer)
					return;

				bShowWeaponStats = pShowData->ShowWeaponStats(pPlayer->GetCurrentItemId(), pInteractionInfo->interactiveEntityId, -1.0f); // Want shown and hidden immediately

				// If not in visor, usable data should take presidence over non persistent data, so can clear it
				if (!m_bVisorActive)
				{
					if (m_showData[eWeaponDataShowType_NonPersistentData].IsActive())
					{
						m_showData[eWeaponDataShowType_NonPersistentData].Clear(true);
					}
				}
			}

			if (!bShowWeaponStats)
			{
				if (pShowData->IsActive())
				{
					pShowData->Clear(false);
				}
			}
		}
		break;
	case eHUDEvent_OnVisorChanged:
		{
			const bool bVisorActive = event.GetData(0).GetBool();
			if (bVisorActive != m_bVisorActive)
			{
				m_bVisorActive = bVisorActive;
				Show(m_bShowing);
			}
		}
		break;
	case eHUDEvent_OnTacticalInfoChanged:
		{
			EntityId entity = (EntityId)event.GetData(0).GetInt();

			// Only showing weapon info with lookat when using visor
			CWeaponStatsData* pShowData = &m_showData[eWeaponDataShowType_LookAtData];

			// Want center entity to take precedence over lookat
			// Only show from lookat if not showing info for the center entity
			CRY_TODO(4,11,2011, "CHUD_WeaponInfo::OnHUDEvent: Rewrite tactical info to make this cleaner");
			const bool bActive = pShowData->IsActive();
			const bool bFadingOut = pShowData->m_bFadeingOut;
			if(m_bVisorActive)
			{
				if (m_centerEntityScannable == entity || !bActive || bFadingOut)
				{
					if (entity)
					{
						if (!bActive || bFadingOut || !(pShowData->m_toShowWeapon == entity)) // Only set once
						{
							const bool bShowWeaponStats = pShowData->ShowWeaponStats(entity, (EntityId)0, -1.0f, SHOW_DELAY, FADE_IN_TIME, FADE_OUT_TIME);
							if (!bShowWeaponStats)
							{
								if (pShowData->IsActive())
								{
									pShowData->Clear(false);
								}
							}
						}
					}
					else
					{
						if (pShowData->IsActive())
						{
							pShowData->Clear(false);
						}
					}
				}
			}
		}
		break;
	case eHUDEvent_OnCenterEntityScannableChanged:
		{
			const EntityId centerEntity = static_cast<const EntityId>(event.GetData(0).GetInt());
			m_centerEntityScannable = centerEntity;
		}
		break;
	case eHUDEvent_OnPrepareItemSelected: // On weapon switch, called before OnFireModeChange
		{
			EntityId itemID = (EntityId)event.GetData(0).GetInt();
			const CWeapon* pWeapon = GetWeapon(itemID);
			if (pWeapon)
			{
				m_bWeaponSwitchInProgress = true;

				EntityId prevEquippedWeapon = m_currentEquippedWeapon;
				m_currentEquippedWeapon = itemID;

				if (prevEquippedWeapon == 0) // If previous item wasn't weapon, compare itself
				{
					prevEquippedWeapon = itemID;
				}

				const float displayTime = g_pGame->GetHUD()->GetCVars()->hud_WeaponInfo_changeWeaponDisplayTime;
				m_showData[eWeaponDataShowType_NonPersistentData].ShowWeaponStats(prevEquippedWeapon, itemID, displayTime, SHOW_DELAY, FADE_IN_TIME, FADE_OUT_TIME);
			}
			else
			{
				if (m_currentEquippedWeapon != -1)
				{
					m_currentEquippedWeapon = -1;
				}
			}
		}
		break;
	case eHUDEvent_OnItemSelected: // On weapon switch, called after OnFireModeChange
		{
			EntityId itemID = (EntityId)event.eventIntData;
			const CWeapon* pWeapon = GetWeapon(itemID);
			if (pWeapon)
			{
				m_bWeaponSwitchInProgress = false;
			}
		}
		break;
	case eHUDEvent_OnFireModeChanged :
		{
			if (m_bWeaponSwitchInProgress)
			{
				return;
			}

			IWeapon* pIWeapon = (IWeapon*)event.GetData(0).GetPtr();
			if (!pIWeapon)
				return;

			CWeapon* pWeapon = (CWeapon*)(pIWeapon);
			if (!pWeapon)
			{
				return;
			}

			IEntity* pEntity = pWeapon->GetEntity();
			if (!pEntity)
				return;

			IEntityClass* pClass = pEntity->GetClass();
			if (!pClass)
				return;

			// Binoculars is a weapon which needs to be ignored
			// eHUDEvent_OnPrepareItemSelected isn't called for switching to/from binoculars, so check is needed only here
			if (strcmp(pClass->GetName(), "Binoculars") == 0)
				return;

			int prevFireMode = pWeapon->GetPreviousFireMode();

			CWeaponStatsData* pShowData = &m_showData[eWeaponDataShowType_NonPersistentData];

			const float displayTime = g_pGame->GetHUD()->GetCVars()->hud_WeaponInfo_changeFiremodeDisplayTime;
			pShowData->ShowWeaponStats(pWeapon->GetEntityId(), pWeapon->GetEntityId(), displayTime, SHOW_DELAY, FADE_IN_TIME, FADE_OUT_TIME);

			CFireMode* pFireMode = static_cast<CFireMode*>(pWeapon->GetFireMode(prevFireMode));
			if (pFireMode) // This will happen
			{
				pShowData->SetToShowWeaponFiremode(prevFireMode);
			}
		}
		break;
	case eHUDEvent_OnEndActivateNewState	:
		Show(false); // Force hide, if 'interacting' the next update will show the interaction again.
		break;
	case eHUDEvent_OnPreHUDStyleChanged :
		{
			EHUDStyle newStyle = (EHUDStyle)event.GetData(0).GetInt();
			if(newStyle != m_hudStyle)
			{
				m_hudStyle = newStyle;
			}
		}
		break;
	case eHUDEvent_OnHUDReload :
		{
			m_isBooting = false;
			UpdateVisible();
		}
		break;
	case eHUDEvent_HUDBoot :
		{
			const EBootableSystemAction action = static_cast<EBootableSystemAction>(event.GetData(0).GetInt());
			const char* specificName = NULL;
			if(event.GetDataSize() > 1)
			{
				specificName = (const char*)event.GetData(1).GetPtr();
			}
			m_isBooting = action!=eBootAction_NormalState && (specificName==NULL || stricmp(specificName, "AmmoLog")==0);
			UpdateVisible();
		}
		break;
	default:
		HUDWarning( "CHUD_WeaponInfo::OnHUDEvent --> Unknown HUD event received");
		break;
	}
}



void CHUD_WeaponInfo::StateActivated(const bool active)
{
	m_stateActive = active;
	UpdateVisible();
}



void CHUD_WeaponInfo::UpdateVisible()
{
	SetVisible(m_bShowing && m_stateActive && m_bVisorActive && !m_isBooting && m_pActiveData->IsActive());
}


void CHUD_WeaponInfo::Update(float frameTime)
{
	UpdateActiveData();

	bool bNeedsUpdate = false; // If active data finishes, need to update again
	for (int i = 0; i < eWeaponDataShowType_NumTypes; i++)
	{
		CWeaponStatsData& statData = m_showData[i];
		if (statData.IsActive())
		{
			statData.Update(frameTime);
			bNeedsUpdate = UpdateFading(statData, frameTime);
		}
	}

	if (bNeedsUpdate)
	{
		UpdateActiveData();
	}

	bool bShowData = false;
	if (m_pActiveData->IsActive())
	{
		UpdateAlpha(m_pActiveData);

		if (m_pActiveData->m_bDirty)
		{
			UpdateWeaponStats();
			m_pActiveData->m_bDirty = false;
		}

		// If in show delay, dont show yet
		if (m_pActiveData->m_bInShowDelay)
		{
			if (m_pActiveData->m_fElapsedShouldShowTime >= m_pActiveData->m_fShowDelayTime)
			{
				bShowData = true;
				m_pActiveData->m_bInShowDelay = false;
				m_pActiveData->m_bFadeingIn = true;
			}
			else
			{
				m_pActiveData->m_fElapsedShouldShowTime += frameTime;
			}
		}
		else
		{
			bShowData = true;
		}
	}

	if (m_bShowing != bShowData)
	{
		Show(bShowData);
	}
}



void CHUD_WeaponInfo::Show(const bool show)
{
	if (m_bShowing == show)
		return;

	m_bShowing = show;
	UpdateVisible();

	SHUDEvent event(eHUDEvent_OnWeaponInfoChanged);
	event.AddData(SHUDEventData(show && m_bVisorActive));
	CHUDEventDispatcher::CallEvent(event);

	// Need to reset dirty flag so when shown again, could be a change by then
	// (Fixes going to menu and coming back the text won't be shown)
	if (!show)
	{
		if (m_pActiveData->IsActive())
		{
			m_pActiveData->m_bDirty = true;
		}
	}
}



bool CHUD_WeaponInfo::ShowWeaponStats(const EntityId toShowWeapon, 
																			const EntityId toCompareWithWeapon, 
																			const float fDuration,
																			const float fShowDelay,
																			const float fFadeInTime,
																			const float fFadeOutTime)
{
	return m_pActiveData->ShowWeaponStats(toShowWeapon, toCompareWithWeapon, fDuration, fShowDelay, fFadeInTime, fFadeOutTime);
}



void CHUD_WeaponInfo::ClearWeaponStats(bool bForceClear)
{
	ClearWeaponStats(m_pActiveData, bForceClear);
}



void CHUD_WeaponInfo::ClearWeaponStats(CWeaponStatsData* pShowData, bool bForceClear)
{
	if (bForceClear)
	{
		pShowData->Clear(true);
	}
	else
	{
		pShowData->Clear(false);
	}
}



const CWeaponStats* CHUD_WeaponInfo::GetWeaponStats(const EntityId entityID, const int fireMode) const
{
	const CWeapon* pWeapon = GetWeapon(entityID);
	if (!pWeapon)
	{
		return NULL;
	}

	const CWeaponStats* pWeaponStatsOnWeapon = pWeapon->GetWeaponStats();
	if (!pWeaponStatsOnWeapon)
	{
		return NULL;
	}

	if (fireMode == -1) // Not comparing specially with firemode, dont need to do anything else
	{
		return pWeaponStatsOnWeapon;
	}

	const CFireMode* pFireMode = static_cast<CFireMode*>(pWeapon->GetFireMode(fireMode));
	if (!pFireMode)
	{
		CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CHUD_WeaponInfo::GetWeaponStats --> Failed retrieve firemode data");
		return NULL;
	}

	const SFireModeParams* pFireModeParams = pFireMode->GetShared();
	if (pFireModeParams == NULL)
	{
		CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CHUD_WeaponInfo::GetWeaponStats --> Failed retrieve firemode data");
		return NULL;
	}

	const SWeaponStatsData& fireModeStats = pFireModeParams->weaponStatChangesParams;

	CWeaponStats* pTempStats;
	if (entityID == m_pActiveData->m_toShowWeapon)
	{
		pTempStats = m_pTempToShowStats;
	}
	else
	{
		pTempStats = m_pTempToCompareStats;
	}

	// Need to take the stats for the current weapon, ignore current firemode, and use firemode stats from comparing firemode
	for (int i = 0; i < eWeaponStat_NumStats; i++)
	{
		EWeaponStat currentStat = (EWeaponStat)i;
		const SWeaponStatStoredData& weaponStatData = pWeaponStatsOnWeapon->GetStatData(currentStat);

		SWeaponStatStoredData newStatData;
		newStatData.baseValue = weaponStatData.baseValue;
		newStatData.accessoryModifier = weaponStatData.accessoryModifier;
		newStatData.firemodeModifier = fireModeStats.stats[currentStat];
		newStatData.UpdateTotalValue();
		pTempStats->SetStat(currentStat, newStatData);
	}

	return pTempStats;
}



const CWeapon* CHUD_WeaponInfo::GetWeapon( const EntityId entityID ) const
{
	if (entityID == 0)
		return NULL;

	CItem* pItem = static_cast<CItem*>(g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(entityID));
	if (!pItem)
		return NULL;

	CWeapon* pWeaponItem = static_cast<CWeapon*>(pItem->GetIWeapon());

	return pWeaponItem;
}



const CWeaponStats* CHUD_WeaponInfo::GetWeaponStats( const EntityId entityID ) const
{
	const CWeapon* pWeapon = GetWeapon(entityID);
	if (!pWeapon)
		return NULL;

	return pWeapon->GetWeaponStats();
}



void CHUD_WeaponInfo::UpdateWeaponStats()
{
	CRY_ASSERT(m_pActiveData != NULL);
	EntityId weaponIDForName;

	const CWeaponStats* pToShowWeaponStats = GetWeaponStats(m_pActiveData->m_toShowWeapon, m_pActiveData->m_toShowWeaponFiremode);
	if (!pToShowWeaponStats)
	{
		CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CHUD_WeaponInfo::UpdateWeaponStats --> Couldn't retrieve weapon stats to show");
		ClearWeaponStats(true);
		return;
	}

	bool bToCompareWeaponStatsCreated = false;
	const CWeaponStats* pToCompareWeaponStats = NULL;

	if (m_pActiveData->m_toCompareWithWeapon != 0)	
	{
		pToCompareWeaponStats = GetWeaponStats(m_pActiveData->m_toCompareWithWeapon, m_pActiveData->m_toCompareWithWeaponFiremode);
		if (!pToCompareWeaponStats)
		{
			CryWarning( VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CHUD_WeaponInfo::UpdateWeaponStats --> Couldn't retrieve comparing weapon stats");
			ClearWeaponStats(true);
			return;
		}

		weaponIDForName = m_pActiveData->m_toCompareWithWeapon;
	}
	else
	{
		pToCompareWeaponStats = pToShowWeaponStats; // Actionscript needs comparing values
		weaponIDForName = m_pActiveData->m_toShowWeapon;
	}

	SFlashVarValue statArgs[3] = {0, 0, 0};
	for (int i = 0; i < eWeaponStat_NumStats; i++)
	{
		statArgs[0] = s_weaponStatNames[i];
		const EWeaponStat weaponStatEnumVal = (EWeaponStat)i;
		const int toShowTotalVal = pToShowWeaponStats->GetStat(weaponStatEnumVal);
		const int toCompareTotalVal = pToCompareWeaponStats->GetStat(weaponStatEnumVal);
		statArgs[1] = toShowTotalVal;
		statArgs[2] = toCompareTotalVal;
		m_pObjectRoot->Invoke("setWeaponInfoStat", statArgs, 3);
	}

	// Set weapon name
	const CWeapon* pWeapon = GetWeapon(weaponIDForName);
	if (!pWeapon)
		return;

	if(m_pWeaponName)
	{
		m_pWeaponName->SetText(pWeapon->GetDisplayName());
	}
}



bool CHUD_WeaponInfo::UpdateFading(CWeaponStatsData& showData, const float fFrameTime)
{
	bool bNeedsUpdate = false;

	if (showData.m_bFadeingIn)
	{
		showData.m_fElapsedFadeInTime += fFrameTime;

		if (showData.m_fElapsedFadeInTime >= showData.m_fFadeInTime)
		{
			showData.m_bFadeingIn = false;
			showData.m_fAlpha = 100.0f;
		}
		else
		{
			showData.m_fAlpha = LERP(0.f, 100.f, showData.m_fElapsedFadeInTime / showData.m_fFadeInTime);
		}
	}
	else if (showData.m_bFadeingOut)
	{
		showData.m_fElapsedFadeOutTime += fFrameTime;
		if (showData.m_fElapsedFadeOutTime >= showData.m_fFadeOutTime)
		{
			showData.m_bFadeingOut = false;
			ClearWeaponStats(&showData, true);
			bNeedsUpdate = true;
			showData.m_fAlpha = 0.0f;
		}
		else
		{
			showData.m_fAlpha = LERP(100.f, 0.f, showData.m_fElapsedFadeOutTime / showData.m_fFadeOutTime);
		}
	}

	return bNeedsUpdate;
}



void CHUD_WeaponInfo::UpdateAlpha(CWeaponStatsData* pShowData)
{
	const bool bIsActiveData = (pShowData == m_pActiveData);

	if (bIsActiveData) // Since its active, can update flash
	{
		SFlashDisplayInfo info;
		info.SetAlpha(pShowData->m_fAlpha);
		m_pObjectRoot->SetDisplayInfo(info);
	}
}



void CHUD_WeaponInfo::UpdateActiveData()
{
	CWeaponStatsData* pActiveData;

	if (m_bVisorActive)
	{
		// Ignore the usable data when in visor mode
		if (m_showData[eWeaponDataShowType_NonPersistentData].IsActive())
		{
			pActiveData = &m_showData[eWeaponDataShowType_NonPersistentData];
		}
		else
		{
			pActiveData = &m_showData[eWeaponDataShowType_LookAtData];			
		}
	}
	else
	{
		if (m_showData[eWeaponDataShowType_NonPersistentData].IsActive())
		{
			pActiveData = &m_showData[eWeaponDataShowType_NonPersistentData];
		}
		else if (m_showData[eWeaponDataShowType_UsableData].IsActive())
		{
			pActiveData = &m_showData[eWeaponDataShowType_UsableData];			
		}
		else
		{
			pActiveData = &m_showData[eWeaponDataShowType_LookAtData];			
		}
	}

	if (m_pActiveData != pActiveData)
	{
		m_pActiveData = pActiveData;

		if (m_pActiveData->IsActive())
		{
			m_pActiveData->m_bDirty = true; // Force dirty since will need to reload data back to flash controls
		}
	}
}



//////////////////////////////////////////////////////////////////////////
