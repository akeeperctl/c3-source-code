#include "StdAfx.h"
#include "HUD_WeaponSelect.h"

#include "HUD/HUDCVars.h"
#include "HUD/HUDUtils.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDSubAssetManager.h"

#include "Player.h"
#include "PlayerPlugin_Interaction.h"
#include "Utility/FlashUtils.h"
#include "FrontEnd/FlashFrontEnd.h"

#include "FireMode.h"
#include "Melee.h"
#include "IItemSystem.h"
#include "ItemSharedParams.h"
#include "HUDEventWrapper.h"

//////////////////////////////////////////////////////////////////////////

CryFixedStringT<64> CHUD_WeaponSelect::m_dummyCombinedStr = "";

CHUD_WeaponSelect::CHUD_WeaponSelect()
: m_pCurrentHUDStyleItems(NULL)
, m_dirty(CHUD_WeaponSelect::eDF_None)
, m_timerDisplay(0.0f)
, m_switchBackToWeapon(false)
, m_timerFade(0.0f)
, m_switchDirection("up")
, m_bAlwaysShowWeaponIcon(false)
, m_bGrenadeCountingEnabled(false)
, m_hudStyle(eHUDStyle_Normal)
, m_fRemainingGrenadeLifeTime(0.f)
, m_pWeaponInHand(NULL)
{
	CRY_ASSERT(eHUDStyle_NUMSTYLES > 0); // m_pCurrentHUDStyleItems should never be NULL
	m_hudStyleItems.resize(eHUDStyle_NUMSTYLES);
	m_pCurrentHUDStyleItems = &m_hudStyleItems[eHUDStyle_Normal];
	m_pBinocularClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass("Binoculars");
}



CHUD_WeaponSelect::~CHUD_WeaponSelect()
{
}



void CHUD_WeaponSelect::Init()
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



void CHUD_WeaponSelect::OnSubAssetLoaded()
{
	IHUDAsset* pAsset = GetAsset("weaponselect");

	SHudStyleWeaponSelectItems* pHUDStyleItems = &m_hudStyleItems[eHUDStyle_Normal];
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Ammo.HUD_Loader.Root_WeaponSelect", pHUDStyleItems->m_root);
	pHUDStyleItems->m_root->GotoAndStop(1);
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Ammo.HUD_Loader.Root_WeaponSelect.WeaponRoll", pHUDStyleItems->m_infoAssets[eWeapon_Primary].m_weaponObject);
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Ammo.HUD_Loader.Nanobow_Icon", pHUDStyleItems->m_infoAssets[eWeapon_Special].m_weaponObject);
	pHUDStyleItems->m_infoAssets[eWeapon_Special].m_weaponObject->SetVisible(!gEnv->bMultiplayer);
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Ammo.HUD_Loader.Grenade_Icon", pHUDStyleItems->m_infoAssets[eWeapon_Grenade].m_weaponObject);

#if defined(XENON) || defined(PS3)
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Ammo.HUD_Loader.Visor_Icon", pHUDStyleItems->m_infoAssets[eWeapon_Binocular].m_weaponObject);
#else
	pHUDStyleItems->m_infoAssets[eWeapon_Binocular].m_weaponObject = FlashUtils::GetNullFlashVariableObject();
#endif

	UpdateKeyBindingDisplay();

	pHUDStyleItems = &m_hudStyleItems[eHUDStyle_Alien];
	HUD_FLASHVAROBJ_REG(pAsset, "Root_WeaponSelect.AlienRoot_WeaponSelect", pHUDStyleItems->m_root);
	pHUDStyleItems->m_root->GotoAndStop(1);
	pHUDStyleItems->m_root->SetVisible(false); // Since nonalien by default
	HUD_FLASHVAROBJ_REG(pAsset, "Root_WeaponSelect.AlienRoot_WeaponSelect.WeaponRoll", pHUDStyleItems->m_infoAssets[eWeapon_Primary].m_weaponObject);
	pHUDStyleItems->m_infoAssets[eWeapon_Special].m_weaponObject = FlashUtils::GetNullFlashVariableObject();
	pHUDStyleItems->m_infoAssets[eWeapon_Grenade].m_weaponObject = FlashUtils::GetNullFlashVariableObject();
	pHUDStyleItems->m_infoAssets[eWeapon_Binocular].m_weaponObject = FlashUtils::GetNullFlashVariableObject();
}



void CHUD_WeaponSelect::UpdateKeyBindingDisplay()
{
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	if(pFlashFrontEnd)
	{
		IHUDAsset* pAsset = GetAsset("weaponselect");

		IFlashVariableObject* pKeyRoot = NULL;
		HUD_FLASHVAROBJ_REG(pAsset, "Root_Ammo.HUD_Loader", pKeyRoot);
		CryFixedStringT<32> keyName("");
		const SActionInput* pWeaponAction = pFlashFrontEnd->GetInputDataFromAction("toggle_weapon", gEnv->bMultiplayer ? "player_mp" : "player_sp", eControlScheme_KeyboardMouse);
		keyName.Format("@cc_%s", pWeaponAction->input.c_str());
		pKeyRoot->SetMember("Key1", keyName.c_str());

		const SActionInput* pFireModeAction = pFlashFrontEnd->GetInputDataFromAction("weapon_change_firemode", "player", eControlScheme_KeyboardMouse);
		keyName.Format("@cc_%s", pFireModeAction->input.c_str());
		pKeyRoot->SetMember("Key2", keyName.c_str());

		const SActionInput* pBowAction = pFlashFrontEnd->GetInputDataFromAction("toggle_special", "player_sp", eControlScheme_KeyboardMouse);
		keyName.Format("@cc_%s", pBowAction->input.c_str());
		pKeyRoot->SetMember("Key3", keyName.c_str());

		const SActionInput* pGrenadeAction = pFlashFrontEnd->GetInputDataFromAction("toggle_explosive", "player_sp", eControlScheme_KeyboardMouse);
		keyName.Format("@cc_%s", pGrenadeAction->input.c_str());
		pKeyRoot->SetMember("Key4", keyName.c_str());
		HUD_FLASHOBJ_SAFERELEASE(pKeyRoot);
	}
}


void CHUD_WeaponSelect::PreDelete()
{
	THUDStyleWeaponSelectItems::iterator iter = m_hudStyleItems.begin();
	THUDStyleWeaponSelectItems::const_iterator iterEnd = m_hudStyleItems.end();

	while (iter != iterEnd)
	{
		SHudStyleWeaponSelectItems& hudStyleItems = *iter;

		HUD_FLASHOBJ_SAFERELEASE(hudStyleItems.m_root);
		HUD_FLASHOBJ_SAFERELEASE(hudStyleItems.m_infoAssets[eWeapon_Primary].m_weaponObject);
		HUD_FLASHOBJ_SAFERELEASE(hudStyleItems.m_infoAssets[eWeapon_Special].m_weaponObject);
		HUD_FLASHOBJ_SAFERELEASE(hudStyleItems.m_infoAssets[eWeapon_Grenade].m_weaponObject);
		HUD_FLASHOBJ_SAFERELEASE(hudStyleItems.m_infoAssets[eWeapon_Binocular].m_weaponObject);

		++iter;
	}
}



void CHUD_WeaponSelect::OnHUDEvent(const SHUDEvent& event)
{
	switch (event.eventType)
	{
	case eHUDEvent_UpdateExplosivesAmmo:
		{
			UpdateExplosivesAmmo(event.GetData(0).GetBool());
		}
		break;
	case eHUDEvent_OnAmmoPickUp:
		{
			const IEntityClass* pAmmoType = static_cast<const IEntityClass*>(event.GetData(2).GetPtr());
			const int difference = event.GetData(1).GetInt();
			OnAmmoPickup(pAmmoType, difference);
		}
		break;
	case eHUDEvent_OnPrepareItemSelected:
		{
			int category = event.GetData(1).GetInt();
			EWeaponSwitchSpecialParam specialParam = (EWeaponSwitchSpecialParam)event.GetData(2).GetInt();
			OnPrepareSwitch(category, specialParam);
			OnItemSelected((EntityId)event.GetData(0).GetInt());
			m_bAlwaysShowWeaponIcon = false;
		}
		break;
	case eHUDEvent_OnItemSelected:
		{
			OnItemSelected((EntityId)event.eventIntData);
		}
		break;
	case eHUDEvent_OnFireModeChanged:
		{
			assert(!g_pGameCVars->g_modevarivar_proHud);
			IWeapon* pIWeapon = (IWeapon*)event.GetData(0).GetPtr();
			if (!pIWeapon)
				return;

			CWeapon* pWeapon = (CWeapon*)(pIWeapon);
			if (!pWeapon)
			{
				return;
			}

			OnPrepareSwitch(eICT_Primary, eWSSP_None);
			OnItemSelected(pWeapon->GetEntityId());
		}
		break;
	case eHUDEvent_OnUsableChanged:
		{
			const SInteractionInfo* pInteractionInfo = (const SInteractionInfo*)event.GetData(0).GetPtr();
			UpdateWeaponInfoDisplay(pInteractionInfo);
		}
		break;
	case eHUDEvent_OnGrenadeThrow:
		{
			if (!gEnv->bMultiplayer)
			{
				bool bThrowingEnabled = event.GetData(0).GetBool();
				if (bThrowingEnabled)
				{
					float fPrimeTime = event.GetData(1).GetFloat();
					StartGrenadeCountDown(fPrimeTime);

				}
				else
				{
					m_bGrenadeCountingEnabled = false;
					m_timerFade = 1.f;
					m_bAlwaysShowWeaponIcon = false;
				}
			}
		}
		break;
	case eHUDEvent_OnHUDStyleChangeWeaponArea:
		{
			EHUDStyle hudStyle = (EHUDStyle)event.GetData(0).GetInt();
			SetHUDStyle(hudStyle);
		}
		break;
	case eHUDEvent_ClosedIngameMenu:
		{
			UpdateKeyBindingDisplay();
		}
		break;
	case eHUDEvent_OnForceWeaponDisplay:
		{
			const char* szWeaponName = (char*)event.GetData(0).GetPtr();
			CRY_ASSERT(szWeaponName != NULL);
			const char* szFireModeName = (char*)event.GetData(1).GetPtr();
			CRY_ASSERT(szFireModeName != NULL);

			if (szFireModeName[0] != 0)
			{
				m_dummyCombinedStr.Format("%s_%s", szWeaponName, szFireModeName);
			}
			else
			{
				m_dummyCombinedStr = szWeaponName;
			}

			THUDStyleWeaponSelectItems::iterator iter = m_hudStyleItems.begin();
			const THUDStyleWeaponSelectItems::const_iterator iterEnd = m_hudStyleItems.end();
			for (; iter != iterEnd; ++iter)
			{
				SHudStyleWeaponSelectItems& data = *iter;
				IFlashVariableObject* pFlashObject = data.m_infoAssets->m_weaponObject;
				CRY_ASSERT(pFlashObject != NULL);
				if (pFlashObject)
				{
					pFlashObject->SetMember("m_newWeapon", m_dummyCombinedStr.c_str());
					pFlashObject->GotoAndPlay("up");
				}
			}

			m_timerDisplay = g_pGame->GetHUD()->GetCVars()->hud_WeaponSelectDisplayTime;
			m_timerFade = 1.0f;
			m_switchBackToWeapon = false;
		}
		break;
	}
}



void CHUD_WeaponSelect::Update(float frameTime)
{
	IF_UNLIKELY(!HUDSubAssetManager::IsSubAssetLoaded(this))
		return;

	IHUDAsset* pAsset = GetAsset("weaponselect");

	float timerFade = m_timerFade;
	float fRemainingGrenadeLifeTime = m_fRemainingGrenadeLifeTime;
	float timerDisplay = m_timerDisplay;

	if (m_bAlwaysShowWeaponIcon)
	{
		// Do nothing, dont want time to advance
	}
	else if(timerDisplay>0.0f)
	{
		timerDisplay -= frameTime;
		if(m_switchBackToWeapon && timerDisplay<0.0f)
		{
			m_switchDirection = "up";
			m_pCurrentHUDStyleItems->m_infoAssets[eWeapon_Primary].m_weaponObject->SetMember("m_oldWeapon", "StateMessage");
			m_pCurrentHUDStyleItems->m_infoAssets[eWeapon_Primary].m_weaponObject->SetMember("m_newWeapon", GetIconByClass(m_infos[eWeapon_Primary].m_pClass));
			m_pCurrentHUDStyleItems->m_infoAssets[eWeapon_Primary].m_weaponObject->GotoAndPlay(m_switchDirection);
		}
		m_timerDisplay = timerDisplay;
	}
	else if(m_hudStyle!=eHUDStyle_Alien)
	{
		if(timerFade>0.0f)
		{
			timerFade -= frameTime;
			m_timerFade = timerFade;
		}
	}

	if(m_dirty & CHUD_WeaponSelect::eDF_PrimaryWeapon)
	{
		UpdateWeaponDisplay(m_infos[eWeapon_Primary], m_pCurrentHUDStyleItems->m_infoAssets[eWeapon_Primary], m_pCurrentHUDStyleItems->m_root);
		m_pCurrentHUDStyleItems->m_root->SetMember("WeaponName", m_infos[eWeapon_Primary].m_pClass ? m_infos[eWeapon_Primary].m_displayName.c_str() : L"");
	}

	if(m_dirty & CHUD_WeaponSelect::eDF_UpdateSlots)
	{
		int frameSpecial = 1;
		int frameGrenade = 1;
		
		const int category = GetItemCategoryTypeByClass(m_pWeaponInHand);

		if((category&eICT_Special) != 0)
		{
			frameSpecial = 2;
		}

		if((category&eICT_Explosive) != 0)
		{
			frameGrenade = 2;
		}

		if (!gEnv->bMultiplayer || HasNanoSuit())
		{
			int frameBinocular = 1;
			if(category == eICT_None)
			{
				//check for binoculars
				if(m_pWeaponInHand == m_pBinocularClass)
				{
					frameBinocular = 2;
				}
			}
			m_pCurrentHUDStyleItems->m_infoAssets[eWeapon_Binocular].m_weaponObject->SetVisible(true);
			m_pCurrentHUDStyleItems->m_infoAssets[eWeapon_Binocular].m_weaponObject->GotoAndStop(frameBinocular);
		} 
		else
		{
			m_pCurrentHUDStyleItems->m_infoAssets[eWeapon_Binocular].m_weaponObject->SetVisible(false);
		}

		m_pCurrentHUDStyleItems->m_infoAssets[eWeapon_Special].m_weaponObject->GotoAndStop(frameSpecial);
		if (!gEnv->bMultiplayer)
		{
			m_pCurrentHUDStyleItems->m_infoAssets[eWeapon_Grenade].m_weaponObject->GotoAndStop(frameGrenade);
		}
		
	}

	if(m_dirty & CHUD_WeaponSelect::eDF_Attachment)
	{
		m_pCurrentHUDStyleItems->m_root->SetMember("Attachment", "");
	}

	if (m_dirty & CHUD_WeaponSelect::eDF_GrenadeTime)
	{
		UpdateGrenadeTimer(fRemainingGrenadeLifeTime);
	}

	m_dirty = CHUD_WeaponSelect::eDF_None;

	if (m_bGrenadeCountingEnabled)
	{
		float fFlooredRemainingLifetime = floor(fRemainingGrenadeLifeTime);
		fRemainingGrenadeLifeTime -= frameTime;
		float fDelta = fFlooredRemainingLifetime - floor(fRemainingGrenadeLifeTime);
		if (fDelta > FLT_EPSILON)
		{
			m_dirty |= eDF_GrenadeTime;
			UpdateGrenadeTimer(fRemainingGrenadeLifeTime);
		}
		m_fRemainingGrenadeLifeTime = fRemainingGrenadeLifeTime;
	}
}



void CHUD_WeaponSelect::OnAmmoPickup(const IEntityClass* pAmmoClass, const int difference)
{
	IF_UNLIKELY(!HUDSubAssetManager::IsSubAssetLoaded(this))
		return;

	if(difference > 0)
	{
		m_pCurrentHUDStyleItems->m_root->SetMember("AmmoMessage", "@ui_ammoPickedUp");

		m_timerDisplay = g_pGame->GetHUD()->GetCVars()->hud_WeaponSelectDisplayTime;
		m_timerFade = 1.0f;

		m_switchBackToWeapon = true;
		m_switchDirection = "up";
		
		m_pCurrentHUDStyleItems->m_infoAssets[eWeapon_Primary].m_weaponObject->SetMember("m_oldWeapon", GetIconByClass(m_infos[eWeapon_Primary].m_pClass));
		m_pCurrentHUDStyleItems->m_infoAssets[eWeapon_Primary].m_weaponObject->SetMember("m_newWeapon", "StateMessage");
		m_pCurrentHUDStyleItems->m_infoAssets[eWeapon_Primary].m_weaponObject->GotoAndPlay(m_switchDirection);
	}
	else if (!difference)
	{
		m_pCurrentHUDStyleItems->m_root->SetMember("AmmoMessage", "@ui_ammoFull");

		m_timerDisplay = g_pGame->GetHUD()->GetCVars()->hud_WeaponSelectDisplayTime;
		m_timerFade = 1.0f;

		m_switchBackToWeapon = true;
		m_switchDirection = "up";
		m_pCurrentHUDStyleItems->m_infoAssets[eWeapon_Primary].m_weaponObject->SetMember("m_oldWeapon", GetIconByClass(m_infos[eWeapon_Primary].m_pClass));
		m_pCurrentHUDStyleItems->m_infoAssets[eWeapon_Primary].m_weaponObject->SetMember("m_newWeapon", "StateMessage");
		m_pCurrentHUDStyleItems->m_infoAssets[eWeapon_Primary].m_weaponObject->GotoAndPlay(m_switchDirection);
	}
}



void CHUD_WeaponSelect::OnItemSelected(const EntityId weaponId)
{	
	EntityId showWeapon = 0;
	IEntity* pSelectedWeapon = weaponId ? gEnv->pEntitySystem->GetEntity(weaponId) : NULL;
	if(pSelectedWeapon)
	{
		IEntityClass* pSelectedClass = pSelectedWeapon->GetClass();
		if(m_pWeaponInHand != pSelectedClass)
		{
			m_pWeaponInHand = pSelectedClass;
			m_dirty |= CHUD_WeaponSelect::eDF_UpdateSlots;
		}
		showWeapon = GetOtherWeapon(pSelectedWeapon);
	}

	if(showWeapon)
	{
		if(IEntity* pEntity = gEnv->pEntitySystem->GetEntity(showWeapon))
		{
			if(IItem * pItem = g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(showWeapon))
			{
				if(IWeapon *pWeapon = pItem->GetIWeapon())
				{
					IEntityClass* pClass = pEntity->GetClass();

					if(UpdateWeaponData(showWeapon, pClass, pItem, m_infos[eWeapon_Primary]))
					{
						m_dirty |= CHUD_WeaponSelect::eDF_PrimaryWeapon;
						m_timerDisplay = g_pGame->GetHUD()->GetCVars()->hud_WeaponSelectDisplayTime;
						m_timerFade = 1.0f;
						m_switchBackToWeapon = false;
					}

					return;
				}
			}
		}
	}
	m_infos[eWeapon_Primary].Clear();
	m_dirty |= CHUD_WeaponSelect::eDF_PrimaryWeapon;
}



EntityId CHUD_WeaponSelect::GetOtherWeapon(IEntity* pEntity) const
{
	IActor* pClientActor = g_pGame->GetIGameFramework()->GetClientActor();
	IF_UNLIKELY(!pClientActor)
		return 0;

	IInventory* pInventory = pClientActor->GetInventory();
	IF_UNLIKELY(!pInventory)
		return 0;

	int category = GetItemCategoryTypeByClass(pEntity->GetClass());
	if((category&(eICT_Primary|eICT_Secondary))!=0)
	{
		const int numItems = pInventory->GetCount();
		for(int i=0; i<numItems; ++i)
		{
			EntityId other = pInventory->GetItem(i);
			IF_UNLIKELY(other==pEntity->GetId())
				continue;

			IEntity* pOtherEntity = gEnv->pEntitySystem->GetEntity(other);
			IF_UNLIKELY(!pOtherEntity)
				continue;

			int otherCategory = GetItemCategoryTypeByClass(pOtherEntity->GetClass());
			if((otherCategory&(eICT_Primary|eICT_Secondary))!=0)
			{
				return other;
			}
		}
	}
	return pInventory->GetLastSelectedInSlot(IInventory::eInventorySlot_Weapon);
}



void CHUD_WeaponSelect::OnPrepareSwitch(int category, EWeaponSwitchSpecialParam specialParam)
{
	if (specialParam == eWSSP_None)
	{
		if(category & eICT_Primary)
		{
			m_switchDirection = "up";
		}
		else if(category & eICT_Explosive)
		{
			m_switchDirection = "up";
		}
		else if(category & eICT_Grenade)
		{
			m_switchDirection = "up";
		}
	}
	else if(specialParam == eWSSP_Next)
	{
		m_switchDirection = "up";
	}
	else if(specialParam == eWSSP_Prev)
	{
		m_switchDirection = "up";
	}
}



bool CHUD_WeaponSelect::UpdateWeaponData(const EntityId id, IEntityClass* pClass, IItem* pItem, SWeaponInfo& outInfo) const
{
	IWeapon* pWeapon = pItem->GetIWeapon();

	CFireMode* pFM = static_cast<CFireMode*>(pWeapon->GetFireMode(pWeapon->GetCurrentFireMode()));
	if(pFM)
	{
		// For now, detect alien weapons by crosshairs used
		ECrosshairTypes crosshair = pFM->GetShared()->fireparams.crosshair;
		// If its alien hud style, only have 1 icon for weapon + FM
		const bool bWeaponAndFireModeShareIcon = (crosshair == eHCH_AlienPrecise || crosshair == eHCH_AlienSpread);
		if(!bWeaponAndFireModeShareIcon)
		{
			if (outInfo.m_pClass == pClass)
				return false;

			outInfo.m_oldFireModeNameForIcon = outInfo.m_fireModeNameForIcon;
			outInfo.m_fireModeNameForIcon = "";
		}
		else
		{
			const ItemString& fireModeName = pFM->GetName();
			if ( (outInfo.m_pClass == pClass) && (strcmp(outInfo.m_fireModeNameForIcon.c_str(), fireModeName.c_str()) == 0) ) // Want to always update if firemode changed
				return false;

			outInfo.m_oldFireModeNameForIcon = outInfo.m_fireModeNameForIcon;
			outInfo.m_fireModeNameForIcon = fireModeName;
		}

		outInfo.m_pAmmoClass = pFM->GetAmmoType();
	}

	const char* name = pItem->GetDisplayName();
	if (!name || name[0] == '\0')
	{
		name = pClass->GetName();
	}

	outInfo.m_entityId = id;
	outInfo.m_displayName = CHUDUtils::LocalizeStringW(name);
	outInfo.m_pOldClass = outInfo.m_pClass;
	outInfo.m_pClass = pClass;

	outInfo.m_pAmmoClass = NULL;

	return true;
}



void CHUD_WeaponSelect::UpdateWeaponDisplay(const SWeaponInfo& info, const SWeaponInfoAssets& infoAssets, IFlashVariableObject* root) const
{
	if(info.m_pOldClass)
	{
		if (info.m_oldFireModeNameForIcon.empty() || strcmp(info.m_oldFireModeNameForIcon.c_str(), "default") == 0) // Don't use default in name, just weapon name
		{
			infoAssets.m_weaponObject->SetMember("m_oldWeapon", GetIconByClass(info.m_pOldClass));
		}
		else
		{
			m_dummyCombinedStr.Format("%s_%s", info.m_pOldClass->GetName(), info.m_oldFireModeNameForIcon.c_str());
			infoAssets.m_weaponObject->SetMember("m_oldWeapon", m_dummyCombinedStr.c_str());
		}
	}
	else
	{
		infoAssets.m_weaponObject->SetMember("m_oldWeapon", "Empty");
	}

	if(info.m_pClass)
	{
		if (info.m_fireModeNameForIcon.empty() || strcmp(info.m_fireModeNameForIcon.c_str(), "default") == 0) // Don't use default in name, just weapon name
		{
			infoAssets.m_weaponObject->SetMember("m_newWeapon", GetIconByClass(info.m_pClass));
		}
		else
		{
			m_dummyCombinedStr.Format("%s_%s", info.m_pClass->GetName(), info.m_fireModeNameForIcon.c_str());
			infoAssets.m_weaponObject->SetMember("m_newWeapon", m_dummyCombinedStr.c_str());
		}
	}
	else
	{
		infoAssets.m_weaponObject->SetMember("m_newWeapon", "Empty");
	}

	infoAssets.m_weaponObject->GotoAndPlay(m_switchDirection.c_str());
}

bool CHUD_WeaponSelect::UpdateWeaponInfoDisplay(const SInteractionInfo* pInteractionInfo)
{
	IF_UNLIKELY(!HUDSubAssetManager::IsSubAssetLoaded(this))
		return false;

	IItem* pItem = g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(pInteractionInfo->interactiveEntityId);
	if (pItem != NULL && pItem->GetIWeapon())
	{
		CWeapon* pWeapon = (CWeapon*)pItem->GetIWeapon();

		IActor* pPlayer = g_pGame->GetIGameFramework()->GetClientActor();
		if (pPlayer)
		{
			IInventory* pInventory = pPlayer->GetInventory();
			if (pInventory)
			{
				if (!pWeapon->GetOwnerId() && !pWeapon->CanPickUpAmmo(pInventory) && pInventory->GetItemByClass(pItem->GetEntity()->GetClass()))
				{
					m_pCurrentHUDStyleItems->m_root->SetMember("AmmoMessage", "@ui_ammoFull");

					SHUDEventWrapper::DisplayInfo(eInfo_Warning, 0.5f, "@mp_CannotCarryMoreLAW");

					m_timerDisplay = g_pGame->GetHUD()->GetCVars()->hud_WeaponSelectDisplayTime;
					m_timerFade = 1.0f;

					const char* switchDir = "up";
					IFlashVariableObject* pWeaponObj = m_pCurrentHUDStyleItems->m_infoAssets[eWeapon_Primary].m_weaponObject;
					pWeaponObj->SetMember("m_newWeapon", "StateMessage");
					pWeaponObj->GotoAndPlay(switchDir); 
					m_switchDirection = switchDir;
					m_switchBackToWeapon = true;
					return true;
				}
			}
		}
	}
	return false;
}

void CHUD_WeaponSelect::StartGrenadeCountDown(float fGrenadeLifeTime)
{
	IF_UNLIKELY(!HUDSubAssetManager::IsSubAssetLoaded(this))
		return;

	if (fGrenadeLifeTime != -1.f)
	{
		m_pCurrentHUDStyleItems->m_infoAssets[eWeapon_Primary].m_weaponObject->SetMember("m_newWeapon", GetIconByClass(m_infos[eWeapon_Primary].m_pClass));
		m_pCurrentHUDStyleItems->m_infoAssets[eWeapon_Primary].m_weaponObject->GotoAndStop(29); //We want to jump straight to this frame, and not wait for an animation to finish

		m_bGrenadeCountingEnabled = true;
		m_fRemainingGrenadeLifeTime = fGrenadeLifeTime;

		SFlashDisplayInfo info;
		info.SetAlpha(100.f);
		m_pCurrentHUDStyleItems->m_root->SetDisplayInfo(info);
		m_pCurrentHUDStyleItems->m_root->SetVisible(true);

		m_timerDisplay = 1.f;
		m_dirty = eDF_None;
		m_bAlwaysShowWeaponIcon = true;
		m_switchBackToWeapon = false;
	}
}

void CHUD_WeaponSelect::UpdateGrenadeTimer(float fRemainingTime)
{
	IHUDAsset* pAsset = GetAsset("weaponselect");
	if (pAsset)
	{
		IFlashPlayer* pFlashPlayer = pAsset->GetFlashPlayer();
		if (pFlashPlayer)
		{
			FlashUtils::CScopedFlashVariableObjectRef updatedText(pFlashPlayer, "Root_WeaponSelect.Root_WeaponSelect.WeaponRoll.NewWeapon.Weapons.GrenadeCounter");
			CryFixedStringT<16> text;
			text.Format("%i", (int)fRemainingTime + 1);
			updatedText.Get()->SetText(text.c_str());
		}
	}
}

void CHUD_WeaponSelect::SetHUDStyle(const EHUDStyle hudStyle)
{
	IF_UNLIKELY(!HUDSubAssetManager::IsSubAssetLoaded(this))
		return;

	CRY_ASSERT(hudStyle < eHUDStyle_NUMSTYLES);
	CRY_ASSERT(m_pCurrentHUDStyleItems != NULL);

	if (m_hudStyle != hudStyle)
	{
		m_pCurrentHUDStyleItems->m_root->SetVisible(false);

		m_hudStyle = hudStyle;
		m_dirty = eDF_All&(~eDF_GrenadeTime);
		m_pCurrentHUDStyleItems = &m_hudStyleItems[hudStyle];

		if(m_pCurrentHUDStyleItems && m_pCurrentHUDStyleItems->m_root)
		{
			m_pCurrentHUDStyleItems->m_root->SetVisible(true);
		}

		CRY_ASSERT(m_pCurrentHUDStyleItems != NULL);
	}
}



const char* CHUD_WeaponSelect::GetIconByClass(IEntityClass* pClass) const
{
	IF_UNLIKELY(!pClass)
	{
		return "Empty";
	}

	int category = GetItemCategoryTypeByClass(pClass);

	if(gEnv->bMultiplayer || (category&(eICT_Primary|eICT_Secondary)) != 0)
	{
		return pClass->GetName();
	}

	return "NoIcon";
}

void CHUD_WeaponSelect::UpdateExplosivesAmmo( bool bHasAmmo )
{
	SHudStyleWeaponSelectItems* pHUDStyleItems = &m_hudStyleItems[eHUDStyle_Normal];
	pHUDStyleItems->m_infoAssets[eWeapon_Grenade].m_weaponObject->Invoke1("updateExpIcon", bHasAmmo);
}

bool CHUD_WeaponSelect::HasNanoSuit()
{
	CPlayer*  pClientActor = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
	if (pClientActor)
	{
		return pClientActor->HasNanoSuit();
	}
	return true;
}

//////////////////////////////////////////////////////////////////////////