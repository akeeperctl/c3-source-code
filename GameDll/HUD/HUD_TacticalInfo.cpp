#include "StdAfx.h"
#include "HUD_TacticalInfo.h"

#include "HUD/HUDDefines.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDUtils.h"

#include "PlayerPlugin_Interaction.h"
#include "HUDTacticalInformations.h"
#include "TacticalManager.h"
#include "Item.h"
#include "Weapon.h"

#define FADE_OUT_TIME 1.f
#define FADE_IN_TIME 0.075f
#define SHOW_DELAY 0.45f

#define FIREMODECHANGE_EMPTYDURATION 0.7f
#define WEAPONCHANGE_EMPTYDURATION 0.7f

//////////////////////////////////////////////////////////////////////////

void CHUD_TacticalInfo::CDisplayInfoData::SetTacticalInfo(const char* primary, 
																													const char* secondary, 
																													const char* tertiary, 
																													const float fDuration,
																													const float fShowDelay,
																													const float fFadeInTime,
																													const float fFadeOutTime,
																													const bool bForceHide)
{
	if (primary == NULL)
		return;

	Clear(true); // Incase effects were running

	m_primaryOrig = primary;
	m_secondaryOrig = secondary;
	m_tertiaryOrig = tertiary;

	m_primary = CHUDUtils::LocalizeStringW(primary);
	m_primary.replace(L"\\n", L"\n");
	m_secondary = CHUDUtils::LocalizeStringW(secondary);
	m_secondary.replace(L"\\n", L"\n");
	m_tertiary = CHUDUtils::LocalizeStringW(tertiary);
	m_tertiary.replace(L"\\n", L"\n");

	m_fTimer = fDuration;
	if (fabs(fDuration + 1) >= FLT_EPSILON) // Not -1.0f
	{
		m_bTimerRunning = true;
	}
	m_bInShowDelay = true;
	m_fElapsedShouldShowTime = 0.0f;

	m_fShowDelayTime = fShowDelay;
	m_fFadeOutTime = fFadeOutTime;
	m_fFadeInTime = fFadeInTime;
	m_bForceHide = bForceHide;
	m_bActive = true;
	// Visibility changed in update
}



void CHUD_TacticalInfo::CDisplayInfoData::Clear(bool bForceClear)
{
	if (bForceClear)
	{
		m_bTimerRunning = false;
		m_fTimer = 0.0f;
		m_dirty = CHUD_TacticalInfo::eDF_All;
		m_bActive = false;
		m_fAlpha = 100.0f;

		m_primaryOrig = "";
		m_secondaryOrig = "";
		m_tertiaryOrig = "";

		m_secondary = L"";
		m_primary = L"";
		m_tertiary = L"";
		m_health = -1;
		m_alertness = -1;

		m_bInShowDelay = false;
		m_bFadeingIn = false;
		m_bFadeingOut = false;
		m_fElapsedShouldShowTime = 0.0f;
		m_fElapsedFadeOutTime = 0.0f;
		m_fElapsedFadeInTime = 0.0f;
		m_bForceHide = false;
	}
	else
	{
		m_bFadeingIn = false;
		m_bInShowDelay = false;
		m_bFadeingOut = true;
	}
}



void CHUD_TacticalInfo::CDisplayInfoData::SetTacticalHealth(const int health)
{
	if(m_health != health)
	{
		m_health = health;
		m_dirty |= CHUD_TacticalInfo::eDF_Health;
	}
}



void CHUD_TacticalInfo::CDisplayInfoData::SetTacticalAlertness(const int alertness)
{
	if(m_alertness != alertness)
	{
		m_alertness = alertness;
		m_dirty |= CHUD_TacticalInfo::eDF_Alertness;
	}
}



//////////////////////////////////////////////////////////////////////////


CHUD_TacticalInfo::CHUD_TacticalInfo()
: m_pActiveData(NULL)
, m_suitMode(eNanoSuitMode_Default)
, m_object(NULL)
, m_objectPrimary(NULL)
, m_objectSecondary(NULL)
, m_objectTertiary(NULL)
, m_objectHealth(NULL)
, m_centerEntityScannable(0)
, m_bShowing(false)
, m_bWeaponSwitchInProgress(false)
, m_bVisorEnabled(false)
, m_Flags(eDF_Hide)
, m_hudStyle(eHUDStyle_Normal)
{
	for (int i = 0; i < eTacInfoDataShowType_NumTypes; i++)
	{
		m_showData.push_back(CDisplayInfoData());
	}

	CRY_ASSERT(eTacInfoDataShowType_NumTypes > 0);
	m_pActiveData = &m_showData[0];
}



CHUD_TacticalInfo::~CHUD_TacticalInfo()
{
}



void CHUD_TacticalInfo::Init()
{
	if(m_hudStyle!=eHUDStyle_Alien)
	{
		IHUDAsset* pAsset = GetAsset("tacticalInfo");

		HUD_FLASHVAROBJ_REG( pAsset, "TacticalInformations", m_object);
		HUD_FLASHVAROBJ_REG( pAsset, "TacticalInformations.Primary",m_objectPrimary);
		HUD_FLASHVAROBJ_REG( pAsset, "TacticalInformations.Secondary",m_objectSecondary);
		HUD_FLASHVAROBJ_REG( pAsset, "TacticalInformations.Tertiary",m_objectTertiary);
		HUD_FLASHVAROBJ_REG( pAsset, "TacticalInformations.Health",m_objectHealth);
	}
}



void CHUD_TacticalInfo::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_object);
	HUD_FLASHOBJ_SAFERELEASE(m_objectPrimary);
	HUD_FLASHOBJ_SAFERELEASE(m_objectSecondary);
	HUD_FLASHOBJ_SAFERELEASE(m_objectTertiary);
	HUD_FLASHOBJ_SAFERELEASE(m_objectHealth);
}



void CHUD_TacticalInfo::Update(float frameTime)
{
	UpdateActiveData();

	bool bNeedsUpdate = false; // If active data finishes, need to update again
	for (int i = 0; i < eTacInfoDataShowType_NumTypes; i++)
	{
		CDisplayInfoData& statData = m_showData[i];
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

		if(m_pActiveData->m_dirty & CHUD_TacticalInfo::eDF_Info)
		{
			if(m_objectPrimary && m_objectSecondary && m_objectTertiary && m_object)
			{
				m_objectPrimary->SetText(m_pActiveData->m_primary.c_str());
				m_objectSecondary->SetText(m_pActiveData->m_secondary.c_str());
				m_objectTertiary->SetText(m_pActiveData->m_tertiary.c_str());
				m_object->Invoke0("setPositions");
			}
		}

		if(m_pActiveData->m_dirty & CHUD_TacticalInfo::eDF_Health)
		{
			int health = m_pActiveData->m_health;
			bool shouldShow = (health > 0);
			if(m_objectHealth)
			{
				m_objectHealth->SetVisible(shouldShow);
			}
			if(shouldShow)
			{
				if(m_objectHealth)
				{
					m_objectHealth->GotoAndStop(health);
				}
			}
		}

		m_pActiveData->m_dirty = CHUD_TacticalInfo::eDF_None;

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

	if (m_pActiveData->m_bForceHide)
	{
		bShowData = false;
	}

	if (m_bShowing != bShowData)
	{
		Show(bShowData);
	}
}



void CHUD_TacticalInfo::OnHUDEvent(const SHUDEvent& event)
{
	switch(event.eventType)
	{
	case eHUDEvent_OnTacticalInfoChanged:
		{
			if(event.GetData(6).GetBool()) //ignore objectives
				return;

			const EntityId entity = static_cast<const EntityId>(event.GetData(0).GetInt());
			const char* primary = static_cast<const char*>(event.GetData(1).GetPtr());
			const char* secondary = static_cast<const char*>(event.GetData(2).GetPtr());
			const char* tertiary = static_cast<const char*>(event.GetData(3).GetPtr());
			const int health = event.GetData(4).GetInt();
			const int alertness = event.GetData(5).GetInt();
			float duration = -1.0f;
			CDisplayInfoData* pTacInfoShowData = NULL;

			pTacInfoShowData = &m_showData[eTacInfoDataShowType_NormalData];

			// Want center entity to take precedence over lookat
			// Only show from lookat if not showing info for the center entity
			const bool bIsActive = pTacInfoShowData->IsActive();
			const bool bFadingOut = pTacInfoShowData->m_bFadeingOut;
			if (entity == m_centerEntityScannable || bIsActive == false || bFadingOut)
			{
				CRY_TODO(4,11,2011, "CHUD_TacticalInfo::OnHUDEvent: Rewrite class and part of interest points to make this cleaner, then won't need this comparison")

				if (primary != NULL && !primary[0] && secondary != NULL && !secondary[0] && tertiary != NULL && !tertiary[0])
				{
					if (pTacInfoShowData->IsActive())
					{
						pTacInfoShowData->Clear(false);
					}
				}
				else
				{
					// Show the tactical info if its different or if currently fading out
					assert(primary);
					assert(secondary);
					if ( (!bIsActive) || (bFadingOut) || (strcmp(pTacInfoShowData->m_primaryOrig, primary) != 0) ||	(strcmp(pTacInfoShowData->m_secondaryOrig, secondary) != 0) || (strcmp(pTacInfoShowData->m_tertiaryOrig, tertiary) != 0) )
					{
						pTacInfoShowData->SetTacticalInfo(primary, secondary, tertiary, duration, SHOW_DELAY, FADE_IN_TIME, FADE_OUT_TIME);
						pTacInfoShowData->SetTacticalHealth( health );
						pTacInfoShowData->SetTacticalAlertness( alertness );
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
	case eHUDEvent_OnSuitModeChanged :
		{
			const ENanoSuitMode newNanoSuitMode = static_cast<ENanoSuitMode>(event.eventIntData);
			SetSuitMode(newNanoSuitMode);
		}
		break;
	case eHUDEvent_OnHUDLoadDone :
		Show(false);
		break;
	case eHUDEvent_OnUsableChanged : // Want to show tac infos when picking up or exchanging weapons
		{
			const SInteractionInfo* pInteractionInfo = (const SInteractionInfo*)event.GetData(0).GetPtr();
			CRY_ASSERT(pInteractionInfo != NULL);
			if (!pInteractionInfo)
				return;

			CDisplayInfoData* pTacInfoShowData = &m_showData[eTacInfoDataShowType_UsableData];

			EInteractionType interactionType = pInteractionInfo->interactionType;
			if (interactionType == eInteraction_PickupItem || interactionType == eInteraction_ExchangeItem)
			{
				EntityId entityID = pInteractionInfo->interactiveEntityId;
				IEntity* pEntity = gEnv->pEntitySystem->GetEntity(entityID);
				if (pEntity)
				{
					IEntityClass* pClass = pEntity->GetClass();
					if(pClass)
					{
						IItem* pItem = g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(entityID);
						if (pItem != NULL && pItem->GetIWeapon() != NULL)
						{
							CHUDTacticalInformations* pTacInfos = g_pGame->GetHUD()->GetTacticalInfo();
							if (pTacInfos != NULL)
							{
								const STacticalInformation* pTacInfo = pTacInfos->Get(pClass->GetName(), entityID, true);
								if (pTacInfo)
								{
									CTacticalManager::TScanningCount scanned = CTacticalManager::eScanned_None;
									scanned = g_pGame->GetTacticalManager()->GetClassScanned(pEntity->GetClass());

									const char* tertiary = NULL;
									if(scanned >= CTacticalManager::eScanned_Once)
									{
										tertiary = pTacInfo->m_tertiary.c_str();
									}

									pTacInfoShowData->SetTacticalInfo(pTacInfo->m_primary.c_str(), pTacInfo->m_secondary.c_str(), tertiary, -1.0f); // Want shown and hidden immediately
									pTacInfoShowData->SetTacticalHealth(-1);
									pTacInfoShowData->SetTacticalAlertness(-1);

									if (m_showData[eTacInfoDataShowType_NonPersistentData].IsActive())
									{
										m_showData[eTacInfoDataShowType_NonPersistentData].Clear(true);
									}

									return;
								}
							}
						}
					}
				}
			}

			// Reached here so showing failed
			if (pTacInfoShowData->IsActive())
			{
				pTacInfoShowData->Clear(false);
			}
		}
		break;
	case eHUDEvent_OnPrepareItemSelected: // On weapon switch, called before OnFireModeChange
		{
			EntityId itemID = (EntityId)event.GetData(0).GetInt();
			const CWeapon* pWeapon = GetWeapon(itemID);
			if (pWeapon)
			{
				m_bWeaponSwitchInProgress = true;
				m_showData[eTacInfoDataShowType_NonPersistentData].SetTacticalInfo("", "", "", WEAPONCHANGE_EMPTYDURATION, SHOW_DELAY, FADE_IN_TIME, FADE_OUT_TIME, true);
			}
		}
		break;
	case eHUDEvent_OnItemSelected: // On weapon switch, called after OnFireModeChange
		{
			m_bWeaponSwitchInProgress = false;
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

			CDisplayInfoData* pShowData = &m_showData[eTacInfoDataShowType_NonPersistentData];
			m_showData[eTacInfoDataShowType_NonPersistentData].SetTacticalInfo("", "", "", FIREMODECHANGE_EMPTYDURATION, SHOW_DELAY, FADE_IN_TIME, FADE_OUT_TIME, true);
		}
		break;
	case eHUDEvent_OnVisorChanged:
		{
			const bool visorEnabled = event.GetData(0).GetBool();
			m_bVisorEnabled = visorEnabled;
			if (visorEnabled)
			{
				m_Flags = eDF_None;
			}
			else
			{
				m_Flags |= eDF_Hide;
			}
		}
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
	case eHUDEvent_OnGameHacking:
		{
			const HackingGameEvent hackingGameEventType = (HackingGameEvent)event.GetData(0).GetInt();

			if (hackingGameEventType == eHGE_Start)
			{
				if (m_bShowing)
				{
					Show(false);
				}

				m_Flags |= eDF_Hide;
			}
			else if (hackingGameEventType == eHGE_Stop || hackingGameEventType == eHGE_Won || hackingGameEventType == eHGE_Lost)
			{
				if (m_bVisorEnabled)
				{
					m_Flags &= ~eDF_Hide;
				}
			}		
		}
		break;
	default:
		HUDWarning( "[HUD] Unknown HUD event received in CHUD_TacticalInfo.");
		break;
	}
}



void CHUD_TacticalInfo::SetSuitMode(const ENanoSuitMode mode)
{
	if(m_suitMode != mode)
	{
		m_suitMode = mode;

		for (int i = 0; i < eTacInfoDataShowType_NumTypes; i++)
		{
			m_showData[i].m_dirty |= (CHUD_TacticalInfo::eDF_Health | CHUD_TacticalInfo::eDF_Alertness);
		}
	}
}



void CHUD_TacticalInfo::StateActivated(const bool active)
{
	if(!active)
	{
		Show(false);
	}
	else if(m_pActiveData->IsActive())
	{
		Show(true);
	}
}



bool CHUD_TacticalInfo::UpdateFading(CDisplayInfoData& showData, const float fFrameTime)
{
	bool bNeedsUpdate = false;
	if (m_Flags & eDF_Hide)
	{
		showData.m_bForceHide = true;
	}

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
			Clear(&showData, true);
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



void CHUD_TacticalInfo::UpdateAlpha(CDisplayInfoData* pShowData)
{
	const bool bIsActiveData = (pShowData == m_pActiveData);

	if (bIsActiveData) // Since its active, can update flash
	{
		SFlashDisplayInfo info;
		info.SetAlpha(pShowData->m_fAlpha);
		if(m_object)
		{
			m_object->SetDisplayInfo(info);
		}
	}
}



void CHUD_TacticalInfo::UpdateActiveData()
{
	CDisplayInfoData* pActiveData;

	if (m_showData[eTacInfoDataShowType_OverrideData].IsActive())
	{
		pActiveData = &m_showData[eTacInfoDataShowType_OverrideData];
	}
	else if (m_showData[eTacInfoDataShowType_NonPersistentData].IsActive())
	{
		pActiveData = &m_showData[eTacInfoDataShowType_NonPersistentData];			
	}
	else if (m_showData[eTacInfoDataShowType_UsableData].IsActive())
	{
		pActiveData = &m_showData[eTacInfoDataShowType_UsableData];			
	}
	else
	{
		pActiveData = &m_showData[eTacInfoDataShowType_NormalData];			
	}

	if (m_pActiveData != pActiveData)
	{
		m_pActiveData = pActiveData;

		if (m_pActiveData->IsActive())
		{
			m_pActiveData->m_dirty = CHUD_TacticalInfo::eDF_All; // Force dirty since will need to reload data back to flash controls
		}
	}
}



void CHUD_TacticalInfo::Show(const bool show)
{
	if (m_bShowing == show)
		return;

	m_bShowing = show;
	SetVisible(show);

	// Need to reset dirty flag so when shown again, could be a change by then
	// (Fixes going to menu and coming back the text won't be shown)
	if (!show)
	{
		if (m_pActiveData->IsActive())
		{
			m_pActiveData->m_dirty = CHUD_TacticalInfo::eDF_All;
		}
	}
}



void CHUD_TacticalInfo::Clear(bool bForceClear)
{
	Clear(m_pActiveData, bForceClear);
}



void CHUD_TacticalInfo::Clear(CDisplayInfoData* pShowData, bool bForceClear)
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



const CWeapon* CHUD_TacticalInfo::GetWeapon( const EntityId entityID ) const
{
	if (entityID == 0)
		return NULL;

	CItem* pItem = static_cast<CItem*>(g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(entityID));
	if (!pItem)
		return NULL;

	CWeapon* pWeaponItem = static_cast<CWeapon*>(pItem->GetIWeapon());

	return pWeaponItem;
}
