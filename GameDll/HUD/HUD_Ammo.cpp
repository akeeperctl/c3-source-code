#include "StdAfx.h"
#include "HUD_Ammo.h"

#include "IActorSystem.h"
#include "IItemSystem.h"

#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDDefines.h"
#include "HUD/IHUDState.h"
#include "HUD/HUDEventWrapper.h"
#include "HUD/HUDTypes.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDSubAssetManager.h"
#include "HUD/HUD_BootSystem.h"
#include "Flash/Flash.h"
#include "LTagSingle.h"
#include "Actor.h"
#include "Player.h"

#include "IVehicleSystem.h"
#include "Plant.h"

//////////////////////////////////////////////////////////////////////////

static const int NUM_CHAMBERS = 6;

#define HUD_FRAME_AMMO_OK 1
#define HUD_FRAME_AMMO_LOW_AMMO_IN_CLIP 2
#define HUD_FRAME_AMMO_LOW_AMMO_TOTAL 3

//////////////////////////////////////////////////////////////////////////

CHUD_Ammo::CHUD_Ammo()
: m_pCurrentHUDStyleItems(NULL)
, m_weaponId(0)
, m_objectRoot(NULL)
, m_iFireModeIndex(-1)
, m_clipSize(0)
, m_hudStyle(eHUDStyle_Normal)
, m_lowTotalAmmoWarning(false)
, m_lowAmmoInClipWarning(false)
, m_leavingBattleArea(false)
, m_showingUse(false)
, m_lastShowingUse(false)
, m_shouldShowLowAmmoWarning(false)
, m_forceInfiniteWeaponAmmo(false)
, m_forceInfiniteInventoryAmmo(false)
, m_fireModeIconHidden(false)
{
	CRY_ASSERT(eHUDStyle_NUMSTYLES > 0); // m_pCurrentHUDStyleItems should never be NULL
	m_hudStyleItems.resize(eHUDStyle_NUMSTYLES);
	m_pCurrentHUDStyleItems = &m_hudStyleItems[eHUDStyle_Normal];

	Reset();
}



CHUD_Ammo::~CHUD_Ammo()
{
	// ...
}



void CHUD_Ammo::Init()
{
	if(gEnv->bMultiplayer)
	{
		OnSubAssetLoaded();
	}
	else
	{
		HUDSubAssetManager::ListenForSubAssetLoad(this, "Ammo");
	}
}



void CHUD_Ammo::OnSubAssetLoaded()
{
	IHUDAsset* pAsset = GetAsset("revolver");
	HUD_FLASHVAROBJ_REG(pAsset, "_root", m_objectRoot);

	SHudStyleAmmoItems* pHUDStyleItems = &m_hudStyleItems[eHUDStyle_Normal];
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Ammo.HUD_Loader.AmmoDisplay", pHUDStyleItems->m_objectAmmo);
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Ammo.HUD_Loader.FireModeIcon", pHUDStyleItems->m_objectFM);
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Ammo.HUD_Loader.DPad_Icon", pHUDStyleItems->m_objectDPad);
#if defined(PS3)
	m_pCurrentHUDStyleItems->m_objectDPad->GotoAndStop(2);
#endif
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Ammo.HUD_Loader.AmmoLeftBG_red", pHUDStyleItems->m_bgAmmoLeft);
	pHUDStyleItems->m_bgAmmoLeft->SetVisible(false);
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Ammo.HUD_Loader.AmmoRightBG_red", pHUDStyleItems->m_bgAmmoRight);
	pHUDStyleItems->m_bgAmmoRight->SetVisible(false);
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Ammo.HUD_Loader.AmmoDisplay.InfinityIcon_Weapon", pHUDStyleItems->m_infinityIconWeapon);
	pHUDStyleItems->m_infinityIconWeapon->SetVisible(false);
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Ammo.HUD_Loader.AmmoDisplay.InfinityIcon_Inventory", pHUDStyleItems->m_infinityIconInventory);
	pHUDStyleItems->m_infinityIconInventory->SetVisible(false);

	pHUDStyleItems = &m_hudStyleItems[eHUDStyle_Alien];
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Ammo.AlienRoot_Ammo.AmmoDisplay", pHUDStyleItems->m_objectAmmo);
	pHUDStyleItems->m_objectFM = FlashUtils::GetNullFlashVariableObject();
	pHUDStyleItems->m_objectDPad = FlashUtils::GetNullFlashVariableObject();
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Ammo.AlienRoot_Ammo.AmmoLeftBG_red", pHUDStyleItems->m_bgAmmoLeft);
	pHUDStyleItems->m_bgAmmoLeft->SetVisible(false);
	pHUDStyleItems->m_bgAmmoRight = FlashUtils::GetNullFlashVariableObject();
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Ammo.AlienRoot_Ammo.AmmoDisplay.InfinityIcon", pHUDStyleItems->m_infinityIconWeapon);
	pHUDStyleItems->m_infinityIconWeapon->SetVisible(false);
	pHUDStyleItems->m_infinityIconInventory = FlashUtils::GetNullFlashVariableObject();

	// Since nonalien by default, hide
	IFlashVariableObject* pAlienAmmoArea = NULL;
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Ammo.AlienRoot_Ammo", pAlienAmmoArea);
	pAlienAmmoArea->SetVisible(false);
	HUD_FLASHOBJ_SAFERELEASE(pAlienAmmoArea);
}



void CHUD_Ammo::PreDelete()
{
	THUDStyleAmmoItems::iterator iter = m_hudStyleItems.begin();
	THUDStyleAmmoItems::const_iterator iterEnd = m_hudStyleItems.end();

	while (iter != iterEnd)
	{
		SHudStyleAmmoItems& hudStyleItems = *iter;

		HUD_FLASHOBJ_SAFERELEASE(hudStyleItems.m_objectAmmo);
		HUD_FLASHOBJ_SAFERELEASE(hudStyleItems.m_objectFM);
		HUD_FLASHOBJ_SAFERELEASE(hudStyleItems.m_objectDPad);
		HUD_FLASHOBJ_SAFERELEASE(hudStyleItems.m_bgAmmoLeft);
		HUD_FLASHOBJ_SAFERELEASE(hudStyleItems.m_bgAmmoRight);
		HUD_FLASHOBJ_SAFERELEASE(hudStyleItems.m_infinityIconWeapon);
		HUD_FLASHOBJ_SAFERELEASE(hudStyleItems.m_infinityIconInventory);
		++iter;
	}

	HUD_FLASHOBJ_SAFERELEASE(m_objectRoot);
}



void CHUD_Ammo::OnHUDEvent(const SHUDEvent& event)
{
	switch (event.eventType)
	{
	case eHUDEvent_OnPrepareItemSelected:
		{
			OnItemSelected((EntityId)event.GetData(0).GetInt());
		}
		break;
	case eHUDEvent_OnItemSelected:
		{
			OnItemSelected((EntityId)event.eventIntData);
		}
		break;
	case eHUDEvent_OnReloaded:
		{
			IWeapon* pData = (IWeapon*)(event.eventPtrData);
			if(pData)
				OnReloaded(pData);
		}
		break;
	case eHUDEvent_OnSetAmmoCount:
		{
			IWeapon* pData = (IWeapon*)(event.eventPtrData);
			if(pData)
			{
				OnSetAmmoCount(pData);
				UpdateExplosivesAmmo(pData);
			}
		}
		break;
	case eHUDEvent_OnSetInventoryAmmoCount:
		{
			IItem* pItem = gEnv->pGame->GetIGameFramework()->GetIItemSystem()->GetItem(m_weaponId);
			IWeapon* pWeapon = pItem ? pItem->GetIWeapon() : 0;
			if(pWeapon)
			{
				UpdateWeaponEnvironment(pWeapon);
				UpdateLowAmmoWarning(pWeapon);

				UpdateExplosivesAmmo(pWeapon);
			}
		}
		break;
	case eHUDEvent_OnFireModeChanged:
		{
			IWeapon* pData = (IWeapon*)(event.GetData(0).GetPtr());
			if(pData)
				OnFireModeChanged(pData, event.GetData(1).GetInt(), event.GetData(2).GetBool());
		}
		break;
	case eHUDEvent_OnAmmoPickUp:
		{
			const IWeapon* pWeapon = static_cast<const IWeapon*>(event.GetData(0).GetPtr());
			const int difference = event.GetData(1).GetInt();
			const IEntityClass* pAmmoType = static_cast<const IEntityClass*>(event.GetData(2).GetPtr());
			if(pWeapon != NULL && pAmmoType != NULL)
			{
				const CWeapon* pWeaponImp = static_cast<const CWeapon*>(pWeapon);
				SHUDEvent removeEvent(eHUDEvent_RemoveEntity);
				removeEvent.AddData(SHUDEventData((int)pWeaponImp->GetEntityId()));
				CHUDEventDispatcher::CallEvent(removeEvent);

				EntityId weaponId = pWeapon->GetHeldEntityId();
				if(weaponId == m_weaponId)
				{
					OnAmmoPickup(pWeapon, pAmmoType, difference);
				}
			}
		}
		break;
	case eHUDEvent_OnLocalPlayerDeath:
		{
			m_shouldShowLowAmmoWarning = false;
			SHUDEventWrapper::ClearDisplayInfo( eInfo_Warning );
		}
		break;
	case eHUDEvent_LeavingBattleArea :
		m_leavingBattleArea = true;
		break;
	case eHUDEvent_ReturningToBattleArea :
		m_leavingBattleArea = false;
		break;
	case eHUDEvent_ShowingUsablePrompt :
	{

		m_showingUse = true;

		CPlayer *pClientPlayer = static_cast<CPlayer *>(g_pGame->GetIGameFramework()->GetClientActor());
		if (pClientPlayer)
		{
			IItem *pCurrentItem = pClientPlayer->GetCurrentItem();
			if (pCurrentItem)
			{
				IWeapon *pCurrentWeapon = pCurrentItem->GetIWeapon();
				if (pCurrentWeapon)
				{
					UpdateAmmo(pCurrentWeapon);
				}
			}
		}
		break;
	}
	case eHUDEvent_OnNoPickableAmmoForItem:
		{
			EntityId itemId = event.GetData(0).GetInt();
			IItem* pItem = g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(itemId);
			CryFixedStringT<64> displayName;
			if (pItem)
			{
				displayName = pItem->GetDisplayName();
				if (displayName.length() == 0)
				{
					displayName = pItem->GetEntity()->GetClass()->GetName();
				}
			}
			displayName.MakeUpper();
			const float displayTime = gEnv->bMultiplayer ? g_pGame->GetHUD()->GetCVars()->hud_warningDisplayTimeMP : g_pGame->GetHUD()->GetCVars()->hud_warningDisplayTimeSP;
			SHUDEventWrapper::DisplayInfo( eInfo_Warning, displayTime, "@ui_can_not_pickup", displayName);
		}
		break;
	case eHUDEvent_OnHUDStyleChangeWeaponArea:
		{
			EHUDStyle newStyle = (EHUDStyle)event.GetData(0).GetInt();
			SetHUDStyle(newStyle);
		}
		break;
	case eHUDEvent_OnForceWeaponDisplay:
		{
			IF_UNLIKELY(!HUDSubAssetManager::IsSubAssetLoaded(this))
				return;

			THUDStyleAmmoItems::iterator iter = m_hudStyleItems.begin();
			const THUDStyleAmmoItems::const_iterator iterEnd = m_hudStyleItems.end();
			for (; iter != iterEnd; ++iter)
			{
				SHudStyleAmmoItems& data = *iter;

				data.m_infinityIconWeapon->SetVisible(true);
				m_objectRoot->SetMember("Ammo", SFlashVarValue(""));
			}
		}
		break;
	case eHUDEvent_HUDBoot:
		{
			IF_UNLIKELY(!HUDSubAssetManager::IsSubAssetLoaded(this))
				return;

			if(event.GetDataSize() > 1)
			{
				const EBootableSystemAction action = static_cast<EBootableSystemAction>(event.GetData(0).GetInt());
				const char* specificName = NULL;
				specificName = (const char*)event.GetData(1).GetPtr();
				if(specificName!=NULL && specificName[0])
				{
					if(stricmp(specificName, "FiremodeIcon")==0)
					{
						m_fireModeIconHidden = action==eBootAction_Hidden;
						m_dirty |= eDF_Visibility;
					}
				}
			}
		}
		break;
	case eHUDEvent_ForceInfiniteAmmoIcon:
		{
			IF_UNLIKELY(!HUDSubAssetManager::IsSubAssetLoaded(this))
				return;

			const bool force = event.GetData(0).GetBool();
			const bool weaponAmmo = event.GetData(1).GetBool();
			const bool inventoryAmmo = event.GetData(2).GetBool();

			m_forceInfiniteWeaponAmmo = force && weaponAmmo;
			m_forceInfiniteInventoryAmmo = force && inventoryAmmo;
			m_dirty |= (eDF_InventoryAmmo|eDF_Ammo);

			CPlayer *pClientPlayer = static_cast<CPlayer *>(g_pGame->GetIGameFramework()->GetClientActor());
			if (pClientPlayer)
			{
				IItem *pCurrentItem = pClientPlayer->GetCurrentItem();
				if (pCurrentItem)
				{
					IWeapon *pCurrentWeapon = pCurrentItem->GetIWeapon();
					if (pCurrentWeapon)
					{
						UpdateAmmo(pCurrentWeapon);
					}
				}
			}
		}
		break;
	case eHUDEvent_OnVehiclePlayerEnter:
		{
			IGameFramework* pGameFramework = g_pGame->GetIGameFramework();

			const EntityId vehicleId = (EntityId)event.GetData(0).GetInt();
			const EntityId playerId = pGameFramework->GetClientActorId();

			if(IVehicle* pVehicle = pGameFramework->GetIVehicleSystem()->GetVehicle(vehicleId))
			{
				const EntityId weaponId = pVehicle->GetWeaponId(0);
				if(IItem* pItem = pGameFramework->GetIItemSystem()->GetItem(weaponId))
				{
					IWeapon* pWeapon = pItem->GetIWeapon();
					UpdateWeaponName(weaponId, pWeapon);
					UpdateWeaponEnvironment(pWeapon);
				}
			}
		}
		break;

	default:
		{
			CRY_ASSERT(event.eventType==eHUDEvent_HidingUsablePrompt);
			m_showingUse = false;

			CPlayer *pClientPlayer = static_cast<CPlayer *>(g_pGame->GetIGameFramework()->GetClientActor());
			if (pClientPlayer)
			{
				IItem *pCurrentItem = pClientPlayer->GetCurrentItem();
				if (pCurrentItem)
				{
					IWeapon *pCurrentWeapon = pCurrentItem->GetIWeapon();
					if (pCurrentWeapon)
					{
						UpdateAmmo(pCurrentWeapon);
					}
				}
			}
		}
		break;
	}
}



void CHUD_Ammo::Update(float frameTime)
{
	IF_UNLIKELY(!HUDSubAssetManager::IsSubAssetLoaded(this))
		return;

	if(m_dirty & CHUD_Ammo::eDF_Ammo)
	{
		int minWeapClipAmmount = min(m_weaponAmmo, m_clipSize);
		if (minWeapClipAmmount >= 0 && !m_forceInfiniteWeaponAmmo)
		{
			m_pCurrentHUDStyleItems->m_infinityIconWeapon->SetVisible(false);
			m_objectRoot->SetMember((m_clipSize>0) ? "Ammo" : "Pool", SFlashVarValue(minWeapClipAmmount));
		}
		else
		{
			m_pCurrentHUDStyleItems->m_infinityIconWeapon->SetVisible(true);
			m_objectRoot->SetMember("Ammo", SFlashVarValue(""));
		}
	}

	if(m_dirty & CHUD_Ammo::eDF_AdditionalAmmo)
	{
		CryFixedStringT<8> ammoAdd("");
		if(m_weaponAdditionalAmmo > 0 && m_clipSize >= 0)
		{
			ammoAdd.Format("+%d", (m_weaponAmmo - m_clipSize));
		}
		m_objectRoot->SetMember("AmmoAdd", SFlashVarValue(ammoAdd.c_str()));
	}

	if(m_dirty & CHUD_Ammo::eDF_InventoryAmmo)
	{
		if (min(m_weaponAmmo, m_clipSize) >= 0 && !m_forceInfiniteInventoryAmmo)
		{
			m_pCurrentHUDStyleItems->m_infinityIconInventory->SetVisible(false);
			m_objectRoot->SetMember((m_clipSize>0) ? "Pool" : "Ammo", SFlashVarValue(m_inventoryAmmo));
		}
		else
		{
			m_pCurrentHUDStyleItems->m_infinityIconInventory->SetVisible(true);
			m_objectRoot->SetMember("Pool", SFlashVarValue(""));
		}
	}

	if(m_dirty & CHUD_Ammo::eDF_LowWarnings)
	{
		m_pCurrentHUDStyleItems->m_bgAmmoRight->SetVisible(m_lowTotalAmmoWarning);
		m_pCurrentHUDStyleItems->m_bgAmmoLeft->SetVisible(m_lowAmmoInClipWarning || m_lowTotalAmmoWarning);
		if(m_lowTotalAmmoWarning)
		{
			m_pCurrentHUDStyleItems->m_objectAmmo->GotoAndStop(HUD_FRAME_AMMO_LOW_AMMO_TOTAL);
		}
		else if(m_lowAmmoInClipWarning)
		{
			m_pCurrentHUDStyleItems->m_objectAmmo->GotoAndStop(HUD_FRAME_AMMO_LOW_AMMO_IN_CLIP);
		}
		else
		{
			m_pCurrentHUDStyleItems->m_objectAmmo->GotoAndStop(HUD_FRAME_AMMO_OK);
		}
	}

	if (m_dirty & CHUD_Ammo::eDF_Visibility)
	{
		const bool bShouldBeVisible = (m_weaponId != 0);
		m_pCurrentHUDStyleItems->m_objectAmmo->SetVisible(bShouldBeVisible);
		m_pCurrentHUDStyleItems->m_objectFM->SetVisible(bShouldBeVisible && !m_fireModeIconHidden);
#if defined(PS3)
		m_pCurrentHUDStyleItems->m_objectDPad->GotoAndStop(2);
#endif
	}

	const CFireMode* pFireMode = NULL; // Cache the firemode here

	if (m_dirty & CHUD_Ammo::eDF_FireMode)
	{
		pFireMode = GetFireMode(m_weaponId, m_iFireModeIndex);

		if(!m_ammoType.empty() && pFireMode)
		{
			const CLTagSingle* pLTagFireMode = crygti_cast<const CLTagSingle*>(pFireMode);

			CryFixedStringT<64> firemodeIcon;
			const char* ammoType = m_ammoType.c_str();

			if(pLTagFireMode)
			{
				int fmType = static_cast<int>(pLTagFireMode->GetCurrentGrenadeType());
				firemodeIcon.Format("%s_%d", m_ammoType.c_str(), fmType);
			}
			else
			{
				const char* fm = pFireMode->GetName();
				if(stricmp(ammoType,"GrendelBullet"))
				{
					CRY_ASSERT( (strlen(ammoType)+strlen(fm)) < 64);
					firemodeIcon.Format("%s_%s", ammoType, fm);
				}
				else
				{// ammo == GrendelBullet
					if(stricmp(fm,"Single"))
					{
						firemodeIcon.Format("ScarBullet_Rapid");
					}
					else
					{
						firemodeIcon.Format("ScarBullet_Single");
					}
				}
			}

			m_pCurrentHUDStyleItems->m_objectFM->SetMember("m_oldFireMode", m_fireModeIcon.c_str());
			m_pCurrentHUDStyleItems->m_objectFM->SetMember("m_newFireMode", firemodeIcon.c_str());
			m_pCurrentHUDStyleItems->m_objectFM->GotoAndPlay(2);

			m_fireModeIcon = firemodeIcon.c_str();
		}
	}

	float fMultiplayerLowAmmoTimeOverride = -1.0f;

	CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();	
	const bool updateAmmoMsg = (m_dirty & CHUD_Ammo::eDF_LowWarnings) || (gEnv->bMultiplayer ? (pCvars->hud_lowAmmoOn_timesOut==0) : false); 
	if( updateAmmoMsg && m_shouldShowLowAmmoWarning )
	{ // Update warnings
		bool showMessage = true;
		const int totalAmmoLeft = m_inventoryAmmo+m_weaponAmmo;

		CryFixedStringT<64> msg("");
		if( totalAmmoLeft <= 0 )
		{
			msg = "@hud_out_of_ammo";
			if(m_weaponId)
			{
				IItem* pItem = gEnv->pGame->GetIGameFramework()->GetIItemSystem()->GetItem(m_weaponId);
				IWeapon* pWeapon = pItem ? pItem->GetIWeapon() : 0;
				
				if( IEntityClass* pWeaponClass = pItem ? pItem->GetEntity()->GetClass() : 0 )
				{
					const char* pWeaponName = pWeaponClass->GetName();

					if(gEnv->bMultiplayer)
					{
						if (!pFireMode)
						{
							pFireMode = GetFireMode(m_weaponId, m_iFireModeIndex); // Not cached so try to get it
						}

						if(crygti_cast<const CThrow*>(pFireMode) || crygti_cast<const CPlant*>(pFireMode))
						{
							showMessage = false;
						}
						//check for NanoBow or NanoBowMP or NanoBowMPPred
						else if( strnicmp( pWeaponName, "NanoBow", strlen("NanoBow") ) == 0 || stricmp( pWeaponName, "HunterBow") == 0)
						{
							if(pWeapon && !pWeapon->OutOfAmmoTypes() )
							{
								if(pFireMode && pFireMode->GetAmmoType())
								{
									msg.Format("@hud_switch_arrow_%s", pFireMode->GetAmmoType()->GetName());
									fMultiplayerLowAmmoTimeOverride = 1.2f;
								}
							}
						}
					}
				}				
			}
		}
		else if(m_lowTotalAmmoWarning)
		{
			msg = "@hud_low_ammo";
		}
		else if(m_lowAmmoInClipWarning)
		{
			msg = "@hud_reload";
			fMultiplayerLowAmmoTimeOverride = 0.2f;
		}
		else
		{
			if (!pFireMode)
			{
				pFireMode = GetFireMode(m_weaponId, m_iFireModeIndex); // Not cached so try to get it
			}

			float lowAmmoWarningFraction = -1.0f;
			if (pFireMode)
			{
				const SFireModeParams* pSharedParams = pFireMode->GetShared();
				if (pSharedParams)
				{
					lowAmmoWarningFraction = pSharedParams->fireparams.lowAmmoWarningFraction;
				}
			}

			CRY_ASSERT_MESSAGE(0, string().Format("HUD: Low Ammo Warning is about to be requested when none of the logic cases apply. m_inventoryAmmo=%d m_weaponAmmo=%d m_clipSize=%d has ammo, lowAmmoWarningFraction=%f ", m_inventoryAmmo, m_weaponAmmo, m_clipSize, lowAmmoWarningFraction).c_str() );
		}

		if(showMessage)
		{
			const float displayTime = gEnv->bMultiplayer ? (float)__fsel(fMultiplayerLowAmmoTimeOverride, fMultiplayerLowAmmoTimeOverride, g_pGame->GetHUD()->GetCVars()->hud_warningDisplayTimeMP) : g_pGame->GetHUD()->GetCVars()->hud_warningDisplayTimeSP;
			SHUDEventWrapper::DisplayInfo( eInfo_Warning, displayTime, msg.c_str() );
		}
	}

	m_dirty = CHUD_Ammo::eDF_None;

}



void CHUD_Ammo::OnItemSelected(EntityId itemId)
{
	if ((m_weaponId && !itemId) || (!m_weaponId && itemId))
	{
		m_dirty |= CHUD_Ammo::eDF_Visibility;
	}

	IItem* pItem = gEnv->pGame->GetIGameFramework()->GetIItemSystem()->GetItem(itemId);
	if(!pItem)
	{
		if(CActor* pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor()))
		{
			pItem = pActor->GetHolsteredItem();
		}
		if(!pItem)
		{
			Reset();
			return;
		}
	}

	//this check might be also wanted for the above case when we don't have a valid item at all
	//but to reduce the impact of the fix we'll keep it separate
	else if(strcmp(pItem->GetEntity()->GetClass()->GetName(),"PickAndThrowWeapon")==0)
	{
		//we're doing pick and throw currently, so find the data for an acceptable weapon instead
		//first try holstered weapon again
		CActor* pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
		if(pActor)
		{
			pItem = pActor->GetHolsteredItem();

			//we don't have a holstered weapon, which means we came from a savegame probably,
			//so just get the weapon that would be equipped next
			if(!pItem)
			{
				bool keepHistory = true;
				EntityId nextItem = pActor->ComputeNextItem(0, eICT_Primary|eICT_Secondary, 1, keepHistory, pItem, false);
				if(nextItem)
				{
					pItem = gEnv->pGame->GetIGameFramework()->GetIItemSystem()->GetItem(nextItem);
				}
			}
		}

		if(!pItem)
		{
			Reset();
			return;
		}
	}

	IWeapon* pWeapon = pItem->GetIWeapon();
	if(!pWeapon || pWeapon->GetNumOfFireModes() == 0)
	{
		Reset();
		return;
	}

	UpdateWeaponName(itemId, pWeapon);
	UpdateAmmo( pWeapon );

	// Want the fire mode to change when the other items change, not on switch complete
	OnFireModeChanged(pWeapon, pWeapon->GetCurrentFireMode());
}



void CHUD_Ammo::OnReloaded(IWeapon* pWeapon)
{
	UpdateAmmo( pWeapon );
}



void CHUD_Ammo::OnSetAmmoCount(IWeapon* pWeapon)
{
	UpdateAmmo( pWeapon );
}



void CHUD_Ammo::OnFireModeChanged(IWeapon * pWeapon, int currentFireMode, bool bForceFireModeUpdate /* = false */)
{
	if (!pWeapon)
		return;

	CFireMode* pFireMode = static_cast<CWeapon*>(pWeapon)->GetCFireMode(currentFireMode);
	if(!pFireMode)
		return;

	IEntityClass* pAmmoType = pFireMode->GetAmmoType();
	if(!pAmmoType)
		return;

	UpdateAmmo(pWeapon);

	const bool isLTag = crygti_isof<CLTagSingle>(pFireMode);
	const char* szAmmoType = pAmmoType->GetName();

	if( (m_iFireModeIndex != currentFireMode) || 
		  (strcmp(m_ammoType, pAmmoType->GetName()) != 0) || 
			(isLTag) ||
			(bForceFireModeUpdate))
	{
		m_dirty |= CHUD_Ammo::eDF_FireMode;
		m_iFireModeIndex = currentFireMode;
		m_ammoType = szAmmoType;
	}
}



void CHUD_Ammo::OnAmmoPickup(const IWeapon* pWeapon, const IEntityClass* pAmmoClass, const int difference)
{
	if (!pWeapon)
		return;

	if (!pAmmoClass)
		return;

	const char* szAmmoType = pAmmoClass->GetName();

	IFireMode* pFM = pWeapon->GetFireMode(pWeapon->GetCurrentFireMode());
	if(pFM != NULL && pFM->GetAmmoType())
	{
		if(pAmmoClass == pFM->GetAmmoType())
		{
			UpdateWeaponEnvironment(pWeapon);
			UpdateLowAmmoWarning(pWeapon);
		}
	}
}



void CHUD_Ammo::UpdateWeaponEnvironment(const IWeapon* pWeapon)
{
	if (!pWeapon)
		return;

	const CWeapon *pWeaponImpl = static_cast<const CWeapon*>(pWeapon);
	IEntity* pWeaponEntity = pWeaponImpl->GetEntity();
	IEntityClass* pClass = (pWeaponEntity ? pWeaponEntity->GetClass() : NULL);
	CRY_ASSERT(pClass);
	if (!pClass)
		return;

	if (strcmp(m_weaponClass, pClass->GetName()) != 0)
	{
		return;
	}
		
	IFireMode* pFM = pWeapon->GetFireMode(pWeapon->GetCurrentFireMode());
	if(!pFM)
		return;

	int clipSize = pFM->GetClipSize();
	if(gEnv->bMultiplayer && strlen(g_pGameCVars->g_forceHeavyWeapon->GetString()) > 0)
	{
		clipSize = -1; //Heavy weapons don't have reload animations, but we don't want them to have an infinite clip size in the usual case
	}
	if(m_clipSize != clipSize)
	{
		if (m_clipSize < 0)
		{
			m_dirty |= CHUD_Ammo::eDF_InventoryAmmo;
		}
		SetClipSize(clipSize);
		m_dirty |= CHUD_Ammo::eDF_ClipSize;
		m_dirty |= CHUD_Ammo::eDF_Ammo;
	}

	IActor* pActor = gEnv->pGame->GetIGameFramework()->GetClientActor();
	if(!pActor)
		return;

	IEntityClass* pAmmoType = pFM->GetAmmoType();
	if(!pAmmoType)
		return;

	if(m_ammoType.compare(pAmmoType->GetName()))
	{
		m_ammoType = pAmmoType->GetName();
		m_dirty |= CHUD_Ammo::eDF_Ammo|CHUD_Ammo::eDF_FireMode;
	}

	int inventoryAmmo = 0;
	IItemSystem* pItemSystem = gEnv->pGame->GetIGameFramework()->GetIItemSystem();
	IInventory* pInventory = pActor->GetInventory();
	uint8 uniqueId = pItemSystem->GetItemUniqueId(pClass->GetName());
	if (uniqueId)
		inventoryAmmo = pInventory->GetCountOfUniqueId(uniqueId) - clipSize;
	else
		inventoryAmmo = pWeapon->GetInventoryAmmoCount(pAmmoType);
	if(m_inventoryAmmo != inventoryAmmo)
	{
		m_inventoryAmmo = inventoryAmmo;
		m_dirty |= CHUD_Ammo::eDF_InventoryAmmo;
	}

	int inventoryAmmoCapacity = pInventory->GetAmmoCapacity(pAmmoType);
	if(m_inventoryAmmoCapacity != inventoryAmmoCapacity)
	{
		m_inventoryAmmoCapacity = inventoryAmmoCapacity;
	}
}

void CHUD_Ammo::UpdateExplosivesAmmo( const IWeapon* pWeapon )
{
	CEquipmentLoadout * pLoadout = g_pGame->GetEquipmentLoadout();
	if (pLoadout)
	{
		const CWeapon *pWeaponImpl = static_cast<const CWeapon*>(pWeapon);
		IEntity* pWeaponEntity = pWeaponImpl->GetEntity();
		IEntityClass* pClass = (pWeaponEntity ? pWeaponEntity->GetClass() : NULL);

		if (pClass)
		{
			const CEquipmentLoadout::SEquipmentItem * pLoadoutItem = pLoadout->GetItemByName(pClass->GetName());
			if (pLoadoutItem)
			{
				if (pLoadoutItem->m_category == CEquipmentLoadout::eELC_EXPLOSIVE)
				{
					IFireMode* pFM = pWeapon->GetFireMode(pWeapon->GetCurrentFireMode());
					if(!pFM)
						return;

					IEntityClass* pAmmoType = pFM->GetAmmoType();
					if(!pAmmoType)
						return;

					int ammo = 0;
					IItemSystem* pItemSystem = gEnv->pGame->GetIGameFramework()->GetIItemSystem();
					uint8 uniqueId = pItemSystem->GetItemUniqueId(pClass->GetName());
					if (uniqueId)
					{
						IActor* pActor = gEnv->pGame->GetIGameFramework()->GetClientActor();
						if(!pActor)
							return;

						int clipSize = pFM->GetClipSize();

						IInventory* pInventory = pActor->GetInventory();
						ammo = pInventory->GetCountOfUniqueId(uniqueId) - clipSize;
					}
					else
					{
						ammo = pWeapon->GetAmmoCount(pAmmoType) + pWeapon->GetInventoryAmmoCount(pAmmoType);
					}

					SHUDEvent event(eHUDEvent_UpdateExplosivesAmmo);
					event.AddData(ammo > 0);
					CHUDEventDispatcher::CallEvent(event);
				}
			}
		}
	}
}


void CHUD_Ammo::UpdateWeaponStats(IWeapon* pWeapon)
{
	if (!pWeapon)
		return;

	CWeapon *pWeaponImpl = static_cast< CWeapon*>(pWeapon);
	IEntityClass* pClass = (pWeaponImpl ? pWeaponImpl->GetEntity()->GetClass() : NULL);
	CRY_ASSERT(pClass);
	if (!pClass)
		return;

	if (strcmp(m_weaponClass, pClass->GetName()) != 0)
	{
		return;
	}

	IFireMode* pFM = pWeapon->GetFireMode(pWeapon->GetCurrentFireMode());
	if(!pFM)
	{
		return;
	}

	const int weaponAmmo = pFM->GetAmmoCount();
	if(m_weaponAmmo != weaponAmmo)
	{
		m_weaponAmmo = weaponAmmo;
		m_dirty |= CHUD_Ammo::eDF_Ammo;
		const int addAmmo = max(m_weaponAmmo - m_clipSize, 0);
		if(m_weaponAdditionalAmmo != addAmmo)
		{
			m_weaponAdditionalAmmo = addAmmo;
			m_dirty |= CHUD_Ammo::eDF_AdditionalAmmo;
		}
	}
}



void CHUD_Ammo::UpdateLowAmmoWarning( const IWeapon* pWeapon )
{
	const int curFiremodeIdx = pWeapon ? pWeapon->GetCurrentFireMode() : 0;
	const CFireMode* pFM = pWeapon ? static_cast<CFireMode*>( pWeapon->GetFireMode(curFiremodeIdx) ) : NULL;

	bool shouldShowLowAmmoWarningElement = m_shouldShowLowAmmoWarning;

	bool showLowAmmoWarnings = true;
	if (gEnv->bMultiplayer)
	{
		if (IActor* pLocalActor = g_pGame->GetIGameFramework()->GetClientActor())
		{
			if (IItem *pItem = pLocalActor->GetCurrentItem())
			{
				showLowAmmoWarnings = (pWeapon == pItem->GetIWeapon());
			}
		}
	}

	// Should we be showing lowAmmo warnings?
	// a clip size of -1 is infinite.
	showLowAmmoWarnings &= (m_clipSize<0) ? false : pFM ? pFM->GetShared()->fireparams.useLowAmmoWarning : false;


	if( !showLowAmmoWarnings )
	{
		// Hide all warnings :
		shouldShowLowAmmoWarningElement = false;

		if(m_lowAmmoInClipWarning)
		{
			m_lowAmmoInClipWarning = false;
			m_dirty |= CHUD_Ammo::eDF_LowWarnings;
		}

		if(m_lowTotalAmmoWarning)
		{
			m_lowTotalAmmoWarning = false;
			m_dirty |= CHUD_Ammo::eDF_LowWarnings;
		}
	}
	else
	{
		// Should be showing low ammo warnings if we have them :

		// Get the total amount of ammo we have left.
		const int totalAmmoLeft = m_inventoryAmmo+m_weaponAmmo;
		const bool noAmmo = (totalAmmoLeft<=0);

		if( noAmmo )
		{
			if(!gEnv->bMultiplayer || strlen(g_pGameCVars->g_forceHeavyWeapon->GetString()) == 0)
			{
				// We have no ammo show all warnings.
				m_lowTotalAmmoWarning = true;
				m_lowAmmoInClipWarning = true;
				shouldShowLowAmmoWarningElement = true;
				m_dirty |= CHUD_Ammo::eDF_LowWarnings;
			}
		}
		else
		{
			assert(m_clipSize>=0);

			float clipSize = m_clipSize;

			// a clip size of 0 signifies that the inventory ammo is the 'clip'
			if(m_clipSize==0)
			{
				clipSize = m_inventoryAmmoCapacity;
			}

			// Get the clip fraction for which we want a low-ammo warning.
			const float lowAmmoWarningFraction = pFM->GetShared()->fireparams.lowAmmoWarningFraction;

			// Get the fraction of ammo in the clip.
			const float ammoInClipFraction = (clipSize>0.0f) ? (float)m_weaponAmmo*__fres(clipSize) : 1.0f;

			// Low in this clip
			const bool lowAmmoInClip = (ammoInClipFraction < lowAmmoWarningFraction);

			// Low ammo and can reload
			const bool reloadWarning = lowAmmoInClip && pFM->CanReload() && (!gEnv->bMultiplayer || strlen(g_pGameCVars->g_forceHeavyWeapon->GetString()) == 0);

			// Are we low overall.
			const bool lowAmmoTotal = (m_clipSize==0) ? false : lowAmmoInClip && (totalAmmoLeft <= clipSize);	

			if(reloadWarning != m_lowAmmoInClipWarning)
			{
				m_lowAmmoInClipWarning = reloadWarning;
				shouldShowLowAmmoWarningElement = reloadWarning;
				m_dirty |= CHUD_Ammo::eDF_LowWarnings;
			}
			else if (m_lastShowingUse != m_showingUse)
			{
				m_lowAmmoInClipWarning = reloadWarning;	// above if will ensure this is already the case
				shouldShowLowAmmoWarningElement = reloadWarning;
				m_dirty |= CHUD_Ammo::eDF_LowWarnings;
			}

			if(lowAmmoTotal != m_lowTotalAmmoWarning)
			{
				m_lowTotalAmmoWarning = lowAmmoTotal;
				shouldShowLowAmmoWarningElement = lowAmmoTotal; // true for both SP & MP when lowAmmoTotal is true;
				m_dirty |= CHUD_Ammo::eDF_LowWarnings;
			}
		}
	}

	if( shouldShowLowAmmoWarningElement )
	{
		const bool showWaringPriorityOverrides = m_leavingBattleArea || m_showingUse; // things that render in the same space but have a higher priority.
		bool shouldShowLowAmmoWarning = !showWaringPriorityOverrides;
#if ENABLE_HUD_EXTRA_DEBUG
		shouldShowLowAmmoWarning = (g_pGame->GetHUD()->GetCVars()->hud_forceLowAmmoOn) || shouldShowLowAmmoWarning;
#endif // ENABLE_HUD_EXTRA_DEBUG

		shouldShowLowAmmoWarningElement = shouldShowLowAmmoWarning;
	}

	if( m_shouldShowLowAmmoWarning != shouldShowLowAmmoWarningElement )
	{
		m_shouldShowLowAmmoWarning = shouldShowLowAmmoWarningElement;
		m_dirty |= CHUD_Ammo::eDF_LowWarnings;
	}
}



void CHUD_Ammo::UpdateAmmo( IWeapon* pWeapon )
{
	UpdateWeaponEnvironment(pWeapon);
	UpdateWeaponStats(pWeapon);
	UpdateLowAmmoWarning(pWeapon);

	m_lastShowingUse=m_showingUse;
}



void CHUD_Ammo::UpdateWeaponName(const EntityId id, IWeapon* pWeapon)
{
	if (!pWeapon)
		return;

	CWeapon* pWeaponImpl = static_cast<CWeapon*>(pWeapon);
	const IEntity* pWeaponEntity = pWeaponImpl->GetEntity();
	if(!pWeaponEntity)
		return;

	IEntityClass* pClass = pWeaponEntity->GetClass();
	if (!pClass)
		return;

	const char* szClassName = pClass->GetName();
	if (strcmp(m_weaponClass, szClassName) != 0)
	{
		m_weaponClass = szClassName;
		m_weaponId = id;
		m_dirty |= eDF_All;
	}
	if (!m_weaponId || gEnv->bMultiplayer) // Always force a refresh. Some items e.g. hunter mode bows, are not dropped on death. 
	{
		m_weaponId = pWeaponImpl->GetEntityId();
	}
}



const CFireMode* CHUD_Ammo::GetFireMode(const EntityId weaponId, const int iFireModeIndex) const
{
	if (weaponId != 0)
	{
		if (iFireModeIndex != -1)
		{
			CItem* pItem = static_cast<CItem*>(g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(weaponId));
			if (pItem)
			{
				const CWeapon* pWeapon = static_cast<CWeapon*>(pItem->GetIWeapon());

				const CFireMode* pFireMode = static_cast<CFireMode*>(pWeapon->GetFireMode(iFireModeIndex));
				if (!pFireMode)
				{
					GameWarning("CHUD_Ammo::GetFireMode --> Failed retrieve firemode");
					return NULL;
				}

				return pFireMode;
			}
		}
	}
		
	return NULL;
}



void CHUD_Ammo::SetHUDStyle(const EHUDStyle hudStyle)
{
	CRY_ASSERT(hudStyle < eHUDStyle_NUMSTYLES);
	CRY_ASSERT(m_pCurrentHUDStyleItems != NULL);

	if (m_hudStyle != hudStyle)
	{
		m_dirty = eDF_All;
		m_hudStyle = hudStyle;
		m_pCurrentHUDStyleItems = &m_hudStyleItems[hudStyle];
		CRY_ASSERT(m_pCurrentHUDStyleItems != NULL);
	}
}



void CHUD_Ammo::Reset()
{
	SetHUDStyle(eHUDStyle_Normal);
	SetClipSize(0);
	m_weaponAmmo = 0;
	m_inventoryAmmo = 0;
	m_inventoryAmmoCapacity = 0;
	m_weaponAdditionalAmmo = 0;
	m_fireModeIcon = "SMGBullet_Single";
	m_ammoType = "SMGBullet";
	m_weaponClass = "";
	m_weaponId = 0;
	m_dirty = eDF_All;
	m_iFireModeIndex = -1;
	UpdateLowAmmoWarning(NULL);
}


//////////////////////////////////////////////////////////////////////////
