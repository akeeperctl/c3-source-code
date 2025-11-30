#include "StdAfx.h"
#include "HUD_AllinOne2DController.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUD.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/FlashFrontEndTypes.h"
#include "SuitVisorLayer.h"
#include "Player.h"
#include "Weapon.h"
#include <IItemSystem.h>
#include "LTagSingle.h"
#include "HUD/HUDCVars.h"
#include "IStereoRenderer.h"

#define DPAD_FADE_TIME (0.2f)
#define INV_DPAD_FADE_TIME (1.0f/DPAD_FADE_TIME)

namespace 
{
	void AddFiremodeIconToFlash(IFlashVariableObject* pRoot, const CWeapon* pWeapon, const int firemode, const bool bCurrentDir, const int currentFireMode)
	{
		if (pRoot && pWeapon)
		{
			const IFireMode* pFireMode = pWeapon->GetFireMode(firemode);
			if (pFireMode)
			{
				const IEntityClass* pAmmoType = pFireMode->GetAmmoType();
				CryFixedStringT<64> firemodeIcon;
				if (pAmmoType)
				{
					const char* ammo = pAmmoType->GetName();
					const char* fm = pFireMode->GetName();
					if(stricmp(ammo,"GrendelBullet"))
					{
						assert( (strlen(pAmmoType->GetName())+strlen(pFireMode->GetName())) < 64);
						firemodeIcon.Format("%s_%s", pAmmoType->GetName(), pFireMode->GetName());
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
					SFlashVarValue itemFireMode[] = {"Left", firemodeIcon.c_str(), -1, (currentFireMode == firemode && bCurrentDir)};
					pRoot->Invoke("addItemToDpad", itemFireMode, 4);		
				}
			}
		}
	}
	void AddFiremodeIconsLTagToFlash(IFlashVariableObject* pRoot, CWeapon* pWeapon, const int firemode, const bool bCurrentDir)
	{
		if (pRoot && pWeapon)
		{
			const IFireMode* pFireMode = pWeapon->GetFireMode(firemode);
			if(pFireMode)
			{
				const IEntityClass* pAmmoType = pFireMode->GetAmmoType();
				CryFixedStringT<64> firemodeIcon;

				const CLTagSingle* pLTagFireMode = static_cast<const CLTagSingle*>(pFireMode);
				int fmType = static_cast<int>(pLTagFireMode->GetCurrentGrenadeType());

				if (pAmmoType)
				{
					if(gEnv->bMultiplayer)
					{
						firemodeIcon.Format("%s_%d", pAmmoType->GetName(), fmType);
						SFlashVarValue itemFireMode[] = {"Left", firemodeIcon.c_str(), -1, true };
						pRoot->Invoke("addItemToDpad", itemFireMode, 4);	
					}
					else
					{
						firemodeIcon.Format("%s_%d", pAmmoType->GetName(), 0);
						SFlashVarValue itemFireMode[] = {"Left", firemodeIcon.c_str(), -1, fmType == 0 };
						pRoot->Invoke("addItemToDpad", itemFireMode, 4);	

						firemodeIcon.Format("%s_%d", pAmmoType->GetName(), 1);
						itemFireMode[1] = firemodeIcon.c_str();
						itemFireMode[3] = (fmType == 1 && bCurrentDir);
						pRoot->Invoke("addItemToDpad", itemFireMode, 4);	
					}
				}
			}
		}
	}
}

CHUD_AllInOne2DController::CHUD_AllInOne2DController()
: m_p2DAllInOneAsset(NULL)
, m_p2DAllInOneAssetMP(NULL)
, m_pDPadRoot(0)
, m_pRoot(0)
, m_dirtyFlags(eDF_NONE)
, m_fElapsedDisplayTime(0.f)
, m_prevZeroParallaxPlaneDist(0.25f)
, m_nCurrentFireMode(0)
, m_bIsPCControls(false)
, m_bIsDoubleTapExplosiveSelect(false)
{
	// ...
}

CHUD_AllInOne2DController::~CHUD_AllInOne2DController()
{
	m_p2DAllInOneAsset = NULL;
	m_p2DAllInOneAssetMP = NULL;
}

void CHUD_AllInOne2DController::Init()
{
	m_p2DAllInOneAsset = GetAsset("unified2d");
	if(gEnv->bMultiplayer)
	{
		m_p2DAllInOneAssetMP = GetAsset("MPUnified2d");
	}

	HUD_FLASHVAROBJ_REG(m_p2DAllInOneAsset, "DPad_Root", m_pDPadRoot);
	HUD_FLASHVAROBJ_REG(m_p2DAllInOneAsset, "_root", m_pRoot);
	IEntityClassRegistry* pClassRegistry = gEnv->pEntitySystem->GetClassRegistry();
	if (pClassRegistry)
	{
		m_pJAWClass = pClassRegistry->FindClass("JAW");
	}
}

void CHUD_AllInOne2DController::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_pDPadRoot);
	HUD_FLASHOBJ_SAFERELEASE(m_pRoot);
}

void CHUD_AllInOne2DController::Update(float frameTime)
{
	assert(m_p2DAllInOneAsset); // this should NEVER be NULL.

	float fDpadVisualTime = 2.f;
	CHUD* pHud = g_pGame->GetHUD();
	if (pHud)
	{
		fDpadVisualTime = pHud->GetCVars()->hud_DPad_visual_time;
	}

	SFlashDisplayInfo rootDisplayInfo;

	if(m_dirtyFlags&eDF_PadData)
	{
		SetDPad();
		m_dirtyFlags &=  ~eDF_PadData;
	}

	float newElapsedTime = m_fElapsedDisplayTime + frameTime;
	if (m_dirtyFlags & eDF_Visible) 
	{
		// eDF_Visible is only set when we want to st
		m_fElapsedDisplayTime = newElapsedTime;
		if (newElapsedTime >= fDpadVisualTime)
		{
			m_dirtyFlags &= ~eDF_Visible;
			m_dirtyFlags |= eDF_FadeOut;
			rootDisplayInfo.SetVisible(true);
			newElapsedTime = 0.f;
		}
	}

	if (m_dirtyFlags & eDF_FadeOut)
	{
		m_fElapsedDisplayTime = newElapsedTime;
		if (newElapsedTime < DPAD_FADE_TIME)
		{
			const float oppacity = LERP(100.f, 0.f, newElapsedTime * INV_DPAD_FADE_TIME);
			rootDisplayInfo.SetAlpha(oppacity);
		}
		else
		{
			rootDisplayInfo.SetVisible(false);
			rootDisplayInfo.SetAlpha(100.f);
			m_dirtyFlags &=  ~eDF_FadeOut;
		}
	}

	if(rootDisplayInfo.IsAnyFlagSet())
	{
		m_pDPadRoot->SetDisplayInfo(rootDisplayInfo);
	}


	float zeroParallaxPlaneDist = gEnv->pRenderer->GetIStereoRenderer()->GetZeroParallaxPlaneDist();
	if(m_prevZeroParallaxPlaneDist != zeroParallaxPlaneDist)
	{
		m_p2DAllInOneAsset->Invoke("setScreenDistance", SFlashVarValue(zeroParallaxPlaneDist));
		m_prevZeroParallaxPlaneDist = zeroParallaxPlaneDist;
	}
	
	m_p2DAllInOneAsset->Update(frameTime);
	if(gEnv->bMultiplayer)
	{
		assert(m_p2DAllInOneAssetMP);
		m_p2DAllInOneAssetMP->Update(frameTime);
	}
}

void CHUD_AllInOne2DController::Draw()
{
	assert(m_p2DAllInOneAsset); // this should NEVER be NULL.
	m_p2DAllInOneAsset->Draw();
	if(gEnv->bMultiplayer)
	{
		assert(m_p2DAllInOneAssetMP);
		m_p2DAllInOneAssetMP->Draw();
	}
}
void CHUD_AllInOne2DController::OnHUDEvent(const SHUDEvent& event)
{
	switch(event.eventType)
	{
	// Most of these events should be kept in their own HUDObjects.
	case eHUDEvent_ShowDpadMenu:
		{
			if (m_bIsPCControls)
			{
				return;
			}

			const EDPadDirections direction = (EDPadDirections)event.GetData(0).GetInt();
			const EntityId zeroEntity = 0;

			DefferFillDPadButtons(direction, zeroEntity);
		}
		break;
	case eHUDEvent_OnItemSelected:
		{
			if (m_bIsPCControls)
			{
				return;
			}
			IEntity* pEnt = gEnv->pEntitySystem->GetEntity(event.eventIntData);
			if (pEnt != NULL && pEnt->GetClass() == CItem::sBinocularsClass)
			{
				const EDPadDirections direction = eTop;
				const EntityId zeroEntity = 0;

				DefferFillDPadButtons(direction, zeroEntity);
			}
		}
		break;
	case eHUDEvent_OnPrepareItemSelected:
		{
			if (m_bIsPCControls || gEnv->bMultiplayer)
			{
				return;
			}
			CPlayer *pLocalActor = (CPlayer*)(g_pGame->GetIGameFramework()->GetClientActor());
			if (pLocalActor)
			{
				IInventory* pInventory = pLocalActor->GetInventory();

				EntityId itemId = (EntityId)event.GetData(0).GetInt();
				IItemSystem* pItemSystem = g_pGame->GetIGameFramework()->GetIItemSystem();
				IItem* pItem = pItemSystem->GetItem(itemId);
				if (pItem)
				{
					const char* className = pItem->GetEntity()->GetClass()->GetName();
					const char* itemCat = pItemSystem->GetItemCategory(className);
					IInventory::EInventorySlots inventorySlot = pInventory->GetSlotForItemCategory(itemCat);

					if(inventorySlot == IInventory::eInventorySlot_Explosives)
					{
						const EDPadDirections direction = eRight;
						const EntityId currentItem = static_cast<EntityId>(event.GetData(0).GetInt());

						DefferFillDPadButtons(direction, currentItem);
					}
				}
			}
		}
		break;
	case eHUDEvent_OnWeaponFireModeChanged:
		{
			if (m_bIsPCControls)
			{
				return;
			}
			m_nCurrentFireMode = event.GetData(0).GetInt();

			const EDPadDirections direction = eLeft;
			const EntityId zeroEntity = 0;

			DefferFillDPadButtons(direction, zeroEntity);			
		}
		break;
	case eHUDEvent_OnControlSchemeSwitch:
		{
			int currentControlScheme = event.GetData(0).GetInt() ;
			m_bIsPCControls = (currentControlScheme == eControlScheme_KeyboardMouse || currentControlScheme == eControlScheme_Keyboard);
		}
		break;
	case eHUDEvent_IsDoubleTapExplosiveSelect:
		{
			m_bIsDoubleTapExplosiveSelect = event.GetData(0).GetBool();
		}
		break;
	case eHUDEvent_OnAssetOnDemandUnload:
		{
			const char* szAssetName = (const char*)event.GetData(0).GetPtr();
			CRY_ASSERT(szAssetName);
			IHUDAsset* pAsset = GetAsset(szAssetName);
			if (pAsset)
			{
				g_pGame->GetHUD()->UnloadOnDemandAsset(this, pAsset, szAssetName);
			}
		}
		break;
	case eHUDEvent_OnAssetOnDemandLoad:
		{
			const char* szAssetName = (const char*)event.GetData(0).GetPtr();
			CRY_ASSERT(szAssetName);
			IHUDAsset* pAsset = GetAsset(szAssetName);
			if (pAsset)
			{
				g_pGame->GetHUD()->LoadOnDemandAsset(this, pAsset, szAssetName);
			}
		}
		break;
	}
}

void CHUD_AllInOne2DController::DefferFillDPadButtons(const EDPadDirections direction, const EntityId currentItem)
{
	if(g_pGame->GetFlashFrontEnd()->IsCustomizing())
	{
		CHUDCVars* pCVars = g_pGame->GetHUD()->GetCVars();
		if (pCVars->hud_DPad_enable == 1)
		{
			m_defferedPadData.Set(direction, currentItem);
			m_dirtyFlags |= eDF_Visible|eDF_PadData;
			m_fElapsedDisplayTime = 0.f;
		}
	}
}

void CHUD_AllInOne2DController::SetDPad()
{
	assert(m_dirtyFlags&eDF_PadData);
	assert(m_defferedPadData.HaveData());

	m_p2DAllInOneAsset->GetFlashPlayer()->Invoke0("clearAllItems");
	FillDPadButtons(m_defferedPadData.direction, m_defferedPadData.currentItem);

	m_pDPadRoot->SetVisible(true);

	m_defferedPadData.Clear();
};

void CHUD_AllInOne2DController::FillDPadButtons(const EDPadDirections direction, const EntityId currentItem)
{
	CPlayer *pLocalActor = (CPlayer*)(g_pGame->GetIGameFramework()->GetClientActor());

	IInventory* pInventory = pLocalActor ? pLocalActor->GetInventory() : NULL;
	IItemSystem* pItemSystem = g_pGame->GetIGameFramework()->GetIItemSystem();
	if (!pItemSystem || !pInventory)
	{
		return;
	}

	CSuitVisorLayer::EVisionMode visorMode = CSuitVisorLayer::eVisionMode_None;
	if (pLocalActor)
	{
		CNanoSuit* pNanoSuit = pLocalActor->GetNanoSuit();
		if (pNanoSuit)
		{
			visorMode = pNanoSuit->GetCurrentVisionMode();
		}
	}

	//Visors
	SFlashVarValue variables[] = {"Bottom", "visor_night", -1, (visorMode == CSuitVisorLayer::eVisionMode_NanoVision  && direction == eBottom)};
	m_pRoot->Invoke("addItemToDpad", variables, 4);

	variables[1] = "visor_normal";
	variables[3] = (visorMode == CSuitVisorLayer::eVisionMode_None && direction == eBottom);
	m_pRoot->Invoke("addItemToDpad", variables, 4);

	//Tactical
	variables[0] = "Top";
	variables[3] = direction == eTop;
	m_pRoot->Invoke("addItemToDpad", variables, 4);

	if(!gEnv->bMultiplayer)
	{
		//Explosives
		unsigned int inventoryCount = pInventory->GetCount();
		bool bHandledJaw = false;
		for (unsigned int i = 0; i != inventoryCount; ++i)
		{
			EntityId itemId = pInventory->GetItem(i);
			IItem* pItem = pItemSystem->GetItem(itemId);
			if (pItem)
			{
				const char* className = pItem->GetEntity()->GetClass()->GetName();
				const char* itemCat = pItemSystem->GetItemCategory(className);
				IInventory::EInventorySlots inventorySlot = pInventory->GetSlotForItemCategory(itemCat);

				if (inventorySlot == IInventory::eInventorySlot_Explosives)
				{
					CWeapon* pWeapon = (CWeapon*)pItem;
					if (pWeapon)
					{
						if (m_pJAWClass == pItem->GetEntity()->GetClass() && !bHandledJaw)
						{
							unsigned int iCount = pInventory->GetCountOfClass("JAW");
							SFlashVarValue itemExplGrenade[] = {"Right", className, iCount, (itemId == currentItem && direction == eRight) };
							m_pRoot->Invoke("addItemToDpad", itemExplGrenade, 4);
							bHandledJaw = true;
						}
						else if (m_pJAWClass != pItem->GetEntity()->GetClass())
						{
							IFireMode* pCurrentFireMode = pWeapon->GetFireMode(pWeapon->GetCurrentFireMode());
							if (pCurrentFireMode)
							{
								unsigned int iInventoryAmmoCount = pInventory->GetAmmoCount(pCurrentFireMode->GetAmmoType());
								unsigned int iClipSize = min(pCurrentFireMode->GetAmmoCount(), pCurrentFireMode->GetClipSize());
								SFlashVarValue itemExplGrenade[] = {"Right", className, iClipSize + iInventoryAmmoCount, (itemId == currentItem && direction == eRight) };
								m_pRoot->Invoke("addItemToDpad", itemExplGrenade, 4);
							}
						}
					}
				}
			}
		}
	}

	//Fire modes
	CWeapon* pWeapon = pLocalActor->GetWeapon(pLocalActor->GetCurrentItemId());
	CFireMode* pFireMode = 0;
	bool bIsLTAG = false;

	if (pWeapon)
	{
		pFireMode = pWeapon->GetCFireMode(m_nCurrentFireMode);
		if (pFireMode)
		{
			bIsLTAG = crygti_isof<CLTagSingle>(pFireMode);
		}

		const int nNewFiremode = pWeapon->GetNextFireMode(m_nCurrentFireMode);
		if (!bIsLTAG)
		{
			if (nNewFiremode < m_nCurrentFireMode)
			{
				AddFiremodeIconToFlash(m_pRoot, pWeapon, m_nCurrentFireMode, direction == eLeft, m_nCurrentFireMode);
				AddFiremodeIconToFlash(m_pRoot, pWeapon, nNewFiremode, direction == eLeft, m_nCurrentFireMode);
			}
			else if (nNewFiremode > m_nCurrentFireMode)
			{
				AddFiremodeIconToFlash(m_pRoot, pWeapon, nNewFiremode, direction == eLeft, m_nCurrentFireMode);
				AddFiremodeIconToFlash(m_pRoot, pWeapon, m_nCurrentFireMode, direction == eLeft, m_nCurrentFireMode);
			}
			else
			{
				AddFiremodeIconToFlash(m_pRoot, pWeapon, m_nCurrentFireMode, direction == eLeft, m_nCurrentFireMode);
			}
		}
		else
		{
			AddFiremodeIconsLTagToFlash(m_pRoot, pWeapon, m_nCurrentFireMode, direction == eLeft);
		}
	}

	SFlashDisplayInfo info;
	info.SetAlpha(100);
	m_pDPadRoot->SetDisplayInfo(info);
	m_dirtyFlags &=  ~eDF_FadeOut;
}

void CHUD_AllInOne2DController::Navigate(const EDPadDirections direction)
{
	switch(direction)
	{
	case eLeft:
		m_pRoot->Invoke1("navigate", SFlashVarValue("left"));
		break;
	case eRight:
		m_pRoot->Invoke1("navigate", SFlashVarValue("right"));
		break;
	case eTop:
		m_pRoot->Invoke1("navigate", SFlashVarValue("top"));
		break;
	case eBottom:
		m_pRoot->Invoke1("navigate", SFlashVarValue("bottom"));
		break;
	}
}
