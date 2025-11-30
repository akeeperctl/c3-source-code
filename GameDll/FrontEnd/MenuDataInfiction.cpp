#include "StdAfx.h"

#include "FrontEnd/MenuDataInfiction.h"
#include "IFlashPlayer.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDMissionObjectiveSystem.h"
#include "HUD/HUDObjectManager.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUD_Radar.h"
#include "HUD/HUDEventDispatcher.h"
#include "Player.h"
#include "TacticalManager.h"
#include "PerkManager.h"
#include "SPPerkDistribution.h"
#include "GameActions.h"
#include "GameRules.h"
#include "Weapon.h"
#include "HUD/HUDEventWrapper.h"
#include "FrontEnd/FrontEndAudio.h"
#include "HUD/HUDTacticalInformations.h"
#include "GameXmlParamReader.h"
#include "HUD/ScreenLayoutManager.h"
#include "FrontEnd/ProfileOptions.h"
#include "FireMode.h"
#include "FireModeParams.h"
#include "PersistantStats.h"

#include "MicrowaveBeamPerk.h"

#include "Utility/CryWatch.h"

static CMenuWeaponCustomization::TAttachmentArray s_helpers;
static CMenuWeaponCustomization::TAttachmentArray s_categories;

static CMenuWeaponCustomization::TAttachmentAmmoMap s_attachmentAmmo;

#define MENU_MINIMAP_SIZE 565.0f
#define PERKMENU_MOVEMENT_SCALE 1500.0f
#define PERKMENU_ROTATION_SCALE 100.0f
#define PERKMENU_LOADOUT_SAVE_DELAY 0.3f
#define PERKMENU_LOADOUT_SAVE_TIME 2.0f

#define PERKS_NUM_HIDEABLETEXTS 3

#define WEAPON_CUSTOMIZATION_ICONS_MINBORDER 80.0f

static TKeyValuePair<CMenuWeaponCustomization::EAttachmentSlots,const char*>
	s_slots[] = {
		{	CMenuWeaponCustomization::eSlot_Invalid		,"invalid"},
		{	CMenuWeaponCustomization::eSlot_Barrel		,"barrel"},
		{	CMenuWeaponCustomization::eSlot_Scope			,"scope"},
		{	CMenuWeaponCustomization::eSlot_Bottom		,"bottom"},
		{	CMenuWeaponCustomization::eSlot_Ammo			,"ammo"},
};

CMenuWeaponCustomization::CMenuWeaponCustomization()
: m_object(NULL)
, m_pPageRootObject(NULL)
, m_weaponDescription(NULL)
, m_frame(1)
, m_currentFiremode(0)
, m_dirtyFlags(eDF_None)
, m_fPushTime(0.f)
, m_bWeaponRaised(false)
, m_bMenuOpened(false)
, m_previousAttachmentSlot("none")
, m_pAmmo(0)
, m_pBarrel(0)
, m_pScope(0)
, m_pBottom(0)
, m_bPushingData(false)
, m_bInitialDataSet(false)
, m_bClosedByMelee(false)
, m_bClosedByFire(false)
{
	s_helpers.clear();
	s_categories.clear();
	s_attachmentAmmo.clear();
}



CMenuWeaponCustomization::~CMenuWeaponCustomization()
{
}



void CMenuWeaponCustomization::Initialize(const XmlNodeRef paramNode)
{
	CMenuObject::Initialize(paramNode);

	if(paramNode)
	{
		paramNode->getAttr("frame", m_frame);
		
		CGameXmlParamReader reader(paramNode);

		const XmlNodeRef offsetNode = reader.FindFilteredChild("CustomData");
		if(offsetNode)
		{

			CGameXmlParamReader offsetReader(offsetNode);

			TAttachmentOffsetMap offsetMap;

			const int offsetCount = offsetReader.GetUnfilteredChildCount();
			for (int i = 0; i < offsetCount; ++i)
			{
				const XmlNodeRef weaponNode = offsetReader.GetFilteredChildAt(i);
				if(weaponNode)
				{
					const char* className = weaponNode->getAttr("class");
					if(className && className[0])
					{
						IEntityClass* pClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(className);
						if(pClass)
						{
							CGameXmlParamReader weaponReader(weaponNode);

							offsetMap.clear();

							const int weaponCount = weaponReader.GetUnfilteredChildCount();
							for (int j = 0; j < weaponCount; ++j)
							{
								const XmlNodeRef attachmentNode = weaponReader.GetFilteredChildAt(j);
								if(attachmentNode)
								{
									CGameXmlParamReader attachmentReader(attachmentNode);
									const char* helper = attachmentReader.ReadParamValue("helper", "invalid");
									EAttachmentSlots slot = KEY_BY_VALUE(helper, s_slots);
									if(slot != eSlot_Invalid)
									{
										SAttachmentOffset offset;
										attachmentReader.ReadParamValue("x", offset.m_pos.x, 0.0f);
										attachmentReader.ReadParamValue("y", offset.m_pos.y, 0.0f);
										attachmentReader.ReadParamValue("rot", offset.m_rot, 0.0f);

										offsetMap.insert(std::make_pair(slot, offset));
									}
								}
							}

							m_offsets.insert(std::make_pair(pClass, offsetMap));
						}
					}
				}
			}
		}
	}
}



void CMenuWeaponCustomization::Announce(IFlashPlayer* pPlayer)
{
	IF_UNLIKELY(!pPlayer)
	{
		return;
	}

	float flashWidth = (float)pPlayer->GetWidth();
	float flashHeight = (float)pPlayer->GetHeight();
	m_safeAreaOffset = Vec2(0.0f, 0.0f);
	
	if(IRenderer* pRenderer = gEnv->pRenderer)
	{
		float renderWidth = (float)pRenderer->GetWidth();
		float renderHeight = (float)pRenderer->GetHeight();

		const float ratio = (renderHeight!=0.0f) ? flashHeight * __fres(renderHeight) : 1.0f;
		const float supposedFlashWidth = renderWidth * ratio;
		m_canvas.x = supposedFlashWidth;
		m_canvas.y = flashHeight;

		if(CHUD* pHUD = g_pGame->GetHUD())
		{
			if(ScreenLayoutManager* layoutMgr = pHUD->GetLayoutManager())
			{
				const Vec2 safeArea = layoutMgr->GetSafeAreaBorderScreenProportion(eHSAID_overscan);
				m_safeAreaOffset.x = safeArea.x * 2.0f * supposedFlashWidth;
				m_safeAreaOffset.y = safeArea.y * 2.0f * flashHeight;
			}
		}
	}
	else
	{
		m_canvas.x = flashWidth;
		m_canvas.y = flashHeight;
	}

	FE_FLASHVAROBJ_REG(pPlayer, "_root", m_object);
	FE_FLASHVAROBJ_REG(pPlayer, "Root", m_pPageRootObject);

	pPlayer->StereoEnforceFixedProjectionDepth(true);

	m_bMenuOpened = true;
	m_bInitialDataSet = false;

	FE_FLASHVAROBJ_REG(pPlayer, "Root.weaponDescription", m_weaponDescription);

	FE_FLASHVAROBJ_REG(pPlayer, "Root.scope", m_pScope);
	FE_FLASHVAROBJ_REG(pPlayer, "Root.bottom", m_pBottom);
	FE_FLASHVAROBJ_REG(pPlayer, "Root.barrel", m_pBarrel);
	FE_FLASHVAROBJ_REG(pPlayer, "Root.ammo", m_pAmmo);

	m_pScope->SetVisible(false);
	m_pBottom->SetVisible(false);
	m_pBarrel->SetVisible(false);
	m_pAmmo->SetVisible(false);

	SFlashDisplayInfo info;

#if defined(PS3) || defined(XENON)
	const float pixelAR = gEnv->pRenderer->GetPixelAspectRatio();
	if(pixelAR<1.0f) //widescreen on a non-wide screen
	{
		info.SetX(m_safeAreaOffset.x - m_canvas.x*0.5f);
	}
	else
	{
#endif //defined(PS3) || defined(XENON)

		info.SetX(m_safeAreaOffset.x - (m_canvas.x*0.5f));

#if defined(PS3) || defined(XENON)
	}
#endif //defined(PS3) || defined(XENON)

	m_weaponDescription->SetDisplayInfo(info);

	m_dirtyFlags |= eDF_PushData|eDF_FirstOpen;

	for(int i=0; i<eWeaponStat_NumStats; ++i)
	{
		m_weaponStats[i] = -1;
	}


	if(IActor* pActor = g_pGame->GetIGameFramework()->GetClientActor())
	{
		if(CItem* pItem = static_cast<CItem*>(pActor->GetCurrentItem()))
		{
			if(CWeapon* pWeapon = static_cast<CWeapon*>(pItem->GetIWeapon()))
			{

				const SParentFireModeParams* pParentParams = NULL;

				CFireMode* pFireMode = pWeapon->GetCFireMode(0);
				if(pFireMode)
				{
					pParentParams = pFireMode->GetParentShared();
				}

				const TAccessoryParamsVector& allAccessories = pItem->GetAccessoriesParamsVector();
				const int numAccessoryParams = allAccessories.size();

				s_attachmentAmmo.clear();

				for(int i = 0; i < numAccessoryParams; i++)
				{
					const SAccessoryParams* accessoryParams = &allAccessories[i];

					const ItemString& category = accessoryParams->category;
					const bool isAmmo = (!category.empty() && !stricmp("ammo", category.c_str()));
					if(pParentParams && isAmmo)
					{
						const SFireModeParams* pFireModeParams = pParentParams->FindAccessoryFireModeParams(accessoryParams->pAccessoryClass);
						if(pFireModeParams)
						{
							const char* att = accessoryParams->pAccessoryClass->GetName();
							const char* ammo = pFireModeParams->fireparams.ammo_type_class->GetName();
							const TAttachmentAmmoMap::const_iterator it = s_attachmentAmmo.find(accessoryParams->pAccessoryClass);
							if(it==s_attachmentAmmo.end())
							{
								s_attachmentAmmo.insert(std::make_pair(	accessoryParams->pAccessoryClass, pFireModeParams->fireparams.ammo_type_class));
							}
						}
						else if(pParentParams->pBaseFireMode)
						{
							const TAttachmentAmmoMap::const_iterator it = s_attachmentAmmo.find(accessoryParams->pAccessoryClass);
							if(it==s_attachmentAmmo.end())
							{
								s_attachmentAmmo.insert(std::make_pair(	accessoryParams->pAccessoryClass, pParentParams->pBaseFireMode->fireparams.ammo_type_class));
							}
						}
					}
				}
			}
		}
	}

	CAudioSignalPlayer::JustPlay("modification_open");

	CMenuObject::Announce(pPlayer); // Needs to be after setTabActive since children will be set
}



void CMenuWeaponCustomization::Close()
{
	CMenuObject::Close();

	FE_FLASHOBJ_SAFERELEASE(m_object);
	FE_FLASHOBJ_SAFERELEASE(m_pPageRootObject);
	FE_FLASHOBJ_SAFERELEASE(m_weaponDescription);

	FE_FLASHOBJ_SAFERELEASE(m_pScope);
	FE_FLASHOBJ_SAFERELEASE(m_pBottom);
	FE_FLASHOBJ_SAFERELEASE(m_pBarrel);
	FE_FLASHOBJ_SAFERELEASE(m_pAmmo);

	CActor* pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
	if(!pActor)
		return;

	CWeapon* pWeapon = pActor->GetWeapon(pActor->GetCurrentItemId());
	if(!pWeapon)
		return;

	if(m_bWeaponRaised)
	{
		pWeapon->OnAction(pActor->GetEntityId(), g_pGameActions->modify, 1, 1.0f);
		if(m_bClosedByMelee)
		{
			pWeapon->OnAction(pActor->GetEntityId(), g_pGameActions->special, 1, 1.0f);
			m_bClosedByMelee = false;
		}
		else if(m_bClosedByFire)
		{
			pWeapon->OnAction(pActor->GetEntityId(), g_pGameActions->attack1_xi, 1, 1.0f);
			m_bClosedByFire = false;
		}
		m_bWeaponRaised = false;
	}

	IFireMode* pFiremode = pWeapon->GetFireMode(m_currentFiremode);
	if (pFiremode != NULL && pFiremode->IsEnabled())
	{
		pWeapon->RequestFireMode(m_currentFiremode);	
	}
	else
	{
		pWeapon->RequestFireMode(pWeapon->GetNextFireMode(m_currentFiremode));
	}

	stl::free_container(s_attachmentAmmo);

	CAudioSignalPlayer::JustPlay("modification_close");

	CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_HideWeaponCustomization));
}

bool CMenuWeaponCustomization::OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent)
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (!pFlashMenu)
		return false;

	IFlashPlayer* pFlashPlayer = pFlashMenu->GetFlash();
	if (!pFlashPlayer)
		return false;

	const CGameActions& actions = g_pGame->Actions();

	bool bHandled = false;

	if (action == actions.menu_toggle_barrel) // Toggle barrel attachment
	{
		pFlashPlayer->Invoke1("toggleAttachment", "barrel");
		bHandled = true;
	}
	else if (action == actions.menu_toggle_bottom) // Toggle bottom attachment
	{
		pFlashPlayer->Invoke1("toggleAttachment", "bottom");
		bHandled = true;
	}
	else if (action == actions.menu_toggle_scope) // Toggle scope attachment
	{
		pFlashPlayer->Invoke1("toggleAttachment", "scope");
		bHandled = true;
	}
	else if (action == actions.menu_toggle_ammo) // Toggle scope attachment
	{
		pFlashPlayer->Invoke1("toggleAttachment", "ammo");
		bHandled = true;
	}
	else if (action == actions.mouse_wheel_infiction_close)
	{
		g_pGame->GetFlashFrontEnd()->Clear();
		bHandled = true;
	}
	else if (action == actions.special && inputEvent.keyId != eKI_XI_B)
	{
		m_bClosedByMelee = true;
		bHandled = true;
	}
	else if (action == actions.attack1_xi)
	{
		if(inputEvent.deviceType == eIDT_Gamepad)
		{
			m_bClosedByFire = true;
		}
		bHandled = true;
	}

	return bHandled;
}



void CMenuWeaponCustomization::Update(float frameTime)
{
	if (m_bMenuOpened)
	{
		CActor* pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
		if(!pActor)
			return;

		CWeapon* pWeapon = pActor->GetWeapon(pActor->GetCurrentItemId());
		if(!pWeapon)
			return;

		CPlayer* pPlayer = (CPlayer*)pActor;

		if (!pWeapon->IsBusy() && !pWeapon->IsSelecting() && !pWeapon->IsDeselecting())
		{
			if (pWeapon->CanModify() && !pWeapon->IsModifying())
			{
				pWeapon->CancelCharge();
				pWeapon->OnAction(pActor->GetEntityId(), g_pGameActions->modify, 1, 1.0f);
				m_bWeaponRaised = true;
			}
			if (m_bWeaponRaised)
			{
				m_bMenuOpened = false;
			}
		}
		else
		{
			return;
		}
	}

	if(m_bWeaponRaised)
	{
		if ((m_dirtyFlags&eDF_FirstOpen)!=0)
		{
			m_object->SetMember("m_previousAttachmentSlot", m_previousAttachmentSlot.c_str());
			m_dirtyFlags &= ~eDF_FirstOpen;
		}

		if ((m_dirtyFlags&eDF_PushData)!=0)
		{
			PushData();
			m_dirtyFlags &= ~eDF_PushData;
		}
	}

	if(IActor* pActor = g_pGame->GetIGameFramework()->GetClientActor())
	{
		if(CItem* pItem = static_cast<CItem*>(pActor->GetCurrentItem()))
		{
			if(CWeapon* pWeapon = static_cast<CWeapon*>(pItem->GetIWeapon()))
			{

				const CWeaponStats* pStats = pWeapon->GetWeaponStats();
				if(pStats)
				{
					for (int i = 0; i < eWeaponStat_NumStats; i++)
					{
						const EWeaponStat weaponStatEnumVal = (EWeaponStat)i;
						const int stat = pStats->GetStat(weaponStatEnumVal);
						if(m_weaponStats[i]<0 || m_weaponStats[i]!=stat)
						{
							SFlashVarValue statArgs[3] = {0, 0, 0};
							statArgs[0] = s_weaponStatNames[i];
							statArgs[1] = stat;
							statArgs[2] = stat;
							m_pPageRootObject->Invoke("setWeaponInfoStat", statArgs, 3);
							
							m_weaponStats[i] = stat;
						}
					}
				}


				const TAccessoryParamsVector& allAccessories = pItem->GetAccessoriesParamsVector();
				const int numAccessoryParams = allAccessories.size();

				for(int i = 0; i < numAccessoryParams; i++)
				{
					const SAccessoryParams* accessoryParams = &allAccessories[i];

					const ItemString& category = accessoryParams->category;
					const ItemString& helper = accessoryParams->attach_helper;
					if(!stl::find(s_categories, category))
					{
						s_categories.push_back(category);
						s_helpers.push_back(helper);
					}
				}

				SFlashVarValue args[3] = {0, 0, 0};
				float fStereoDepth = 1.0f;
				bool bRenderInCameraSpace = true;
				CHUD* pHud = g_pGame->GetHUD();
				if (pHud)
				{
					if (CHUDCVars* pHudCvars = pHud->GetCVars())
					{
						fStereoDepth = pHudCvars->hud_stereo_icon_depth_multiplier;
						bRenderInCameraSpace = pHudCvars->hud_renderInNearest?true:false;
					}
				}

				IEntityClass* pClass = pItem->GetEntity()->GetClass();
				TAttachmentOffsetWeaponMap::const_iterator found = m_offsets.find(pClass);

				bool useAttachmentOffset = found!=m_offsets.end();

				const CCamera& currentViewCamera =  gEnv->pSystem->GetViewCamera();
				const Vec3& camPos = currentViewCamera.GetPosition();

				// Setup cameras for camera space rendering
				CCamera prevCamera;
				IEntity* pActorEntity = pActor->GetEntity();
				Vec3 weaponRelativePos(ZERO);
				Quat actorAndWeaponRot;
				if(bRenderInCameraSpace)
				{
					// Set camera space camera for ProjectToScreen function
					prevCamera = gEnv->pRenderer->GetCamera();
					CCamera cameraSpaceCamera(prevCamera);

					Matrix34 cameraMatrix(cameraSpaceCamera.GetMatrix());
					cameraMatrix.SetTranslation(ZERO); // Rendering relative to camera
					cameraSpaceCamera.SetMatrix(cameraMatrix);

					gEnv->pRenderer->SetCamera(cameraSpaceCamera);

					// Calc weaponRelativePos - all helpers are relative to this
					const int slotIndex = 0; 
					Vec3 actorCameraPos;
					pActorEntity->GetSlotCameraSpacePos(slotIndex,actorCameraPos);

					QuatT weaponRelativeLocation;
					pWeapon->GetRelativeLocation(weaponRelativeLocation);

					const Matrix33 camRot = Matrix33(currentViewCamera.GetViewMatrix());

					const Quat actorRotInverted = pActorEntity->GetWorldRotation().GetInverted();
					const Vec3 actorRelativePos = actorCameraPos * camRot;
					weaponRelativePos = actorRelativePos + (weaponRelativeLocation.t * actorRotInverted);

					actorAndWeaponRot = weaponRelativeLocation.q.GetInverted() * actorRotInverted;
				}

				const int size = s_helpers.size();
				for(int i=0; i<size; ++i)
				{
					Vec3 helperWorldPos(ZERO);

					EAttachmentSlots slot = KEY_BY_VALUE(s_categories[i], s_slots);

					Vec3 newScreenPos;

					if(!bRenderInCameraSpace)
					{
						const bool bWorldSpace = true;
						helperWorldPos = pWeapon->GetSlotHelperPos(eIGS_FirstPerson, s_helpers[i].c_str(), bWorldSpace);
						gEnv->pRenderer->ProjectToScreen(helperWorldPos.x,helperWorldPos.y,helperWorldPos.z,&newScreenPos.x,&newScreenPos.y,&newScreenPos.z);
					}
					else
					{
						// Camera space
						const bool bWorldSpace = false;
						const Vec3 helperLocalPos = pWeapon->GetSlotHelperPos(eIGS_FirstPerson, s_helpers[i].c_str(), bWorldSpace);
						const Vec3 finalHelperLocalPos = weaponRelativePos + (helperLocalPos * actorAndWeaponRot);

						// Project to screen in camera space
						gEnv->pRenderer->ProjectToScreen(finalHelperLocalPos.x,finalHelperLocalPos.y,finalHelperLocalPos.z,&newScreenPos.x,&newScreenPos.y,&newScreenPos.z);

						// Convert helper pos to world space
						helperWorldPos = finalHelperLocalPos + camPos;
					}

					CHUDUtils::ClampToScreen(newScreenPos, CHUDUtils::IsInFront(helperWorldPos));

					float x = (newScreenPos.x - 50.0f) * 0.01f * m_canvas.x;
					float y = (newScreenPos.y - 50.0f) * 0.01f * m_canvas.y;

					if(useAttachmentOffset)
					{
						const TAttachmentOffsetMap& weaponOffsets = found->second;
						TAttachmentOffsetMap::const_iterator it = weaponOffsets.find(slot);
						if(it!=weaponOffsets.end())
						{
							const SAttachmentOffset& offset = it->second;
							x += offset.m_pos.x;
							y += offset.m_pos.y;
						}
					}

					const float borderX = m_canvas.x*0.5f - (WEAPON_CUSTOMIZATION_ICONS_MINBORDER + m_safeAreaOffset.x);
					const float borderY = m_canvas.y*0.5f - (WEAPON_CUSTOMIZATION_ICONS_MINBORDER + m_safeAreaOffset.y);
					
					if(abs(x) > (borderX))
					{
						x = (x>0) ? borderX : -borderX;
					}

					if(abs(y) > (borderY))
					{
						y = (y>0) ? borderY : -borderY;
					}

					SFlashDisplayInfo info;
					info.SetX(x);
					info.SetY(y);
					const float depth = camPos.GetDistance(helperWorldPos) * 0.8f;
					info.SetZ(depth * fStereoDepth);

					switch (slot)
					{
					case eSlot_Barrel:
						{
							m_pBarrel->SetDisplayInfo(info);
						}
						break;
					case eSlot_Scope:
						{
							m_pScope->SetDisplayInfo(info);
						}
						break;
					case eSlot_Bottom:
						{
							m_pBottom->SetDisplayInfo(info);
						}
						break;
					case eSlot_Ammo:
						{
							m_pAmmo->SetDisplayInfo(info);
						}
						break;
					}
				}

				if(bRenderInCameraSpace)
				{
					// Set back previous camera
					gEnv->pRenderer->SetCamera(prevCamera);
				}

				s_helpers.clear();
				s_categories.clear();
			}
		}
	}
}



void CMenuWeaponCustomization::PushData()
{
	m_bPushingData = true;
	m_pScope->SetVisible(true);
	m_pBottom->SetVisible(true);
	m_pBarrel->SetVisible(true);
	m_pAmmo->SetVisible(true);

	m_object->Invoke0("clearAttachments_new");

	IActor* pActor = g_pGame->GetIGameFramework()->GetClientActor();
	if(!pActor)
		return;

	IInventory* pInventory = pActor->GetInventory();
	if(!pInventory)
		return;

	CItem* pItem = static_cast<CItem*>(pActor->GetCurrentItem());
	if(!pItem)
		return;

	CWeapon* pWeapon = static_cast<CWeapon*>(pItem->GetIWeapon());
	if(!pWeapon)
		return;

	m_currentFiremode = pWeapon->GetCurrentFireMode();

	CryFixedStringT<16> weaponName = pWeapon->GetDisplayName();
	if (weaponName.empty())
	{
		weaponName =  pWeapon->GetName();
	}

	SFlashVarValue addArgs[7] = {0, 0, 0, 0, 0, 0,0};
	SFlashVarValue mountedArgs[2] = {0, 0};
	CryFixedStringT<32> tempItemNameStr;
	CryFixedStringT<32> tempFormat;

	const TAccessoryParamsVector& allAccessories = pItem->GetAccessoriesParamsVector();
	const int numAccessoryParams = allAccessories.size();

	for(int i = 0; i < numAccessoryParams; i++)
	{
		const SAccessoryParams* accessoryParams = &allAccessories[i];

		CRY_ASSERT(accessoryParams->pAccessoryClass);

		if(!accessoryParams->selectable && gEnv->bMultiplayer)
		{
			continue; //This attachment should not be visible/selectable by the user
		}

		const ItemString& item = accessoryParams->pAccessoryClass->GetName();

		addArgs[0] = accessoryParams->category.c_str();

		// Make naming match up with existing names
		if (item == "FelineIronsight")
		{
			tempItemNameStr = "Ironsight";
		}
		else if (item == "ScarabIronsight")
		{
			tempItemNameStr = "Ironsight";
		}
		else if (item == "MK60Ironsight")
		{
			tempItemNameStr = "Ironsight";
		}
		else if (item == "MK70Ironsight")
		{
			tempItemNameStr = "Ironsight";
		}
		else if (item == "GrendelIronsight")
		{
			tempItemNameStr = "Ironsight";
		}
		else if (item == "AY69Ironsight")
		{
			tempItemNameStr = "Ironsight";
		}
		else if (item == "KVoltIronsight")
		{
			tempItemNameStr = "Ironsight";
		}
		else if (item == "Single")
		{
			tempItemNameStr = "SemiAutomaticFire";
		}
		else
		{
			tempItemNameStr = item.c_str();
		}

		addArgs[1] = item.c_str();
		addArgs[2] = tempItemNameStr.c_str();

		if (const CItemSharedParams* pItemShared = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(item.c_str(), false))
		{
			tempFormat = pItemShared->params.display_name.c_str();
		}


		addArgs[3] = tempFormat.c_str();
		addArgs[4] = pInventory->HasAccessory(accessoryParams->pAccessoryClass);
		addArgs[5] = -1;

		CryFixedStringT<64> tempDetailDescriptionStr; 
		tempDetailDescriptionStr = "@attachment_";
		tempDetailDescriptionStr.append(tempItemNameStr.c_str());
		if(!gEnv->bMultiplayer)
		{
			tempDetailDescriptionStr.append("_namesp");
		}
		else
		{
				tempDetailDescriptionStr.append("_namemp");
				const char* pAttemptedMPSpecificLocalize = CHUDUtils::LocalizeString(tempDetailDescriptionStr.c_str()); 
				if(pAttemptedMPSpecificLocalize[0] == '@')
				{
					// no mpoverride found - revert to sp default
					tempDetailDescriptionStr = "@attachment_";
					tempDetailDescriptionStr.append(tempItemNameStr.c_str());
					tempDetailDescriptionStr.append("_namesp");
				}
		}
		addArgs[6] = tempDetailDescriptionStr.c_str();

		const TAttachmentAmmoMap::const_iterator it = s_attachmentAmmo.find(accessoryParams->pAccessoryClass);
		if(it!=s_attachmentAmmo.end())
		{
			addArgs[5] = pInventory->GetAmmoCount(it->second) + pWeapon->GetAmmoCount(it->second);
		}

		if (accessoryParams->defaultAccessory)
		{
			m_object->Invoke("addDefaultAttachment_new", addArgs, 7);
		}
		else
		{
			m_object->Invoke("addAttachment_new", addArgs, 7);
		}
	}

	const CItem::TAccessoryArray& accessories = pItem->GetAccessories();
	const int numAccessories = accessories.size();

	for(int i = 0; i < numAccessories; i++)
	{
		const SAccessoryParams* accessoryParams = pItem->GetAccessoryParams(accessories[i].pClass);
		if(accessoryParams != NULL && !accessoryParams->defaultAccessory)
		{
			mountedArgs[0] = accessoryParams->category.c_str();
			mountedArgs[1] = accessories[i].pClass->GetName();
			m_object->Invoke("mountedAttachment_new", mountedArgs, 2);
		}
	}

	const CWeaponStats* pStats = pWeapon->GetWeaponStats();
	if(pStats)
	{
		SFlashVarValue statArgs[3] = {0, 0, 0};
		for (int i = 0; i < eWeaponStat_NumStats; i++)
		{
			statArgs[0] = s_weaponStatNames[i];
			const EWeaponStat weaponStatEnumVal = (EWeaponStat)i;
			statArgs[1] = pStats->GetStat(weaponStatEnumVal);
			statArgs[2] = pStats->GetStat(weaponStatEnumVal);
			m_pPageRootObject->Invoke("setWeaponInfoStat", statArgs, 3);
		}
	}

	// Get tac info since shows the weapon name and tac info
	CryFixedStringT<64> tertiaryInfo("");
	CryFixedStringT<64> secondaryInfo("");
	CHUDTacticalInformations* pTacInformations = g_pGame->GetHUD()->GetTacticalInfo();
	if (pTacInformations)
	{
		const STacticalInformation* pTacInfo = pTacInformations->GetByEntityID(pWeapon->GetEntityId());
		if (pTacInfo)
		{
			tertiaryInfo = pTacInfo->m_tertiary;
			secondaryInfo = pTacInfo->m_secondary;
		}
		else
		{
			GameWarning("CMenuWeaponCustomization::PushData: Failed showing tertiary weapon info since cant find tac info for weapon: %s", weaponName.c_str());
		}
	}

	SFlashVarValue setWeaponArgs[3] = {0, 0, 0};
	setWeaponArgs[0] = weaponName.c_str();
	setWeaponArgs[1] = secondaryInfo.c_str();
	setWeaponArgs[2] = tertiaryInfo.c_str();
	m_pPageRootObject->Invoke("setWeapon", setWeaponArgs, 3);

	m_object->Invoke0("updateAttachments_new");

	m_object->Invoke1("setTabActive", m_frame);
	m_bPushingData = false;

	if (!m_bInitialDataSet)
	{
		m_bInitialDataSet = true;
	}
}



bool CMenuWeaponCustomization::HandleCommand(const char* szCommand, const char* szArgs, void* pUserData)
{
	if(!strcmp(szCommand, "play_sound")) // Block playing modification sound while initial data is being set up
	{
		if (!m_bInitialDataSet && !strcmp(szArgs, "modification_apply"))
		{
			return true;
		}
		return false;
	}
	if(!strcmp(szCommand, "attach_primary"))
	{
		CItem * pItem = GetPrimaryItem();
		AttachAccessory(pItem, szArgs);
		CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout();
		if (pEquipmentLoadout)
		{
			if (pItem)
			{
				if (IEntity * pItemEntity = pItem->GetEntity())
				{
					if (IEntityClass * pEntityClass = pItemEntity->GetClass())
					{
						int weaponInLoadout = pEquipmentLoadout->IsWeaponInCurrentLoadout(pEntityClass->GetName());
						pEquipmentLoadout->NewAttachmentInLoadout(szArgs, weaponInLoadout);
					}
				}
			}
		}
		CAudioSignalPlayer::JustPlay("modification_navigation");
		return true;
	}
	else if(!strcmp(szCommand, "detach_primary"))
	{
		CItem * pItem = GetPrimaryItem();
		DetachAccessory(pItem, szArgs);
		CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout();
		if (pEquipmentLoadout)
		{
			if (pItem)
			{
				if (IEntity * pItemEntity = pItem->GetEntity())
				{
					if (IEntityClass * pEntityClass = pItemEntity->GetClass())
					{
						int weaponInLoadout = pEquipmentLoadout->IsWeaponInCurrentLoadout(pEntityClass->GetName());
						pEquipmentLoadout->DetachInLoadout(szArgs, weaponInLoadout);
					}
				}
			}
		}
		CAudioSignalPlayer::JustPlay("modification_navigation");
		return true;
	}
	else if(!strcmp(szCommand, "attach_secondary"))
	{
		CItem * pItem = GetSecondaryItem();
		AttachAccessory(pItem, szArgs);
		CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout();
		if (pEquipmentLoadout)
		{
			if (pItem)
			{
				if (IEntity * pItemEntity = pItem->GetEntity())
				{
					if (IEntityClass * pEntityClass = pItemEntity->GetClass())
					{
						int weaponInLoadout = pEquipmentLoadout->IsWeaponInCurrentLoadout(pEntityClass->GetName());
						pEquipmentLoadout->NewAttachmentInLoadout(szArgs, weaponInLoadout);
					}
				}
			}
		}
		CAudioSignalPlayer::JustPlay("modification_navigation");
		return true;
	}
	else if(!strcmp(szCommand, "slot_switched"))
	{
		if(szArgs!=NULL && szArgs[0])
		{
			m_previousAttachmentSlot = szArgs;
		}
		return true;
	}
	else if(!strcmp(szCommand, "detach_secondary"))
	{
		CItem * pItem = GetSecondaryItem();
		DetachAccessory(pItem, szArgs);
		CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout();
		if (pEquipmentLoadout)
		{
			if (pItem)
			{
				if (IEntity * pItemEntity = pItem->GetEntity())
				{
					if (IEntityClass * pEntityClass = pItemEntity->GetClass())
					{
						int weaponInLoadout = pEquipmentLoadout->IsWeaponInCurrentLoadout(pEntityClass->GetName());
						pEquipmentLoadout->DetachInLoadout(szArgs, weaponInLoadout);
					}
				}
			}
		}
		CAudioSignalPlayer::JustPlay("modification_navigation");
		return true;
	}

	GameWarning("flag set from command");

	return false;
}



void CMenuWeaponCustomization::AttachAccessory(CItem* pWeapon, const ItemString& accessoryName)
{
	if(accessoryName.empty() || !pWeapon)
		return;

	CActor* pOwnerActor = pWeapon->GetOwnerActor();
	IInventory* pInventory = pOwnerActor ? pOwnerActor->GetInventory() : 0;
	IEntityClass* pAccessoryClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(accessoryName.c_str());
	if (!pInventory || !pAccessoryClass)
		return;
	if (!pInventory->HasAccessory(pAccessoryClass))
		return;

	const SAccessoryParams* pAccessoryParams = pWeapon->GetAccessoryParams(pAccessoryClass);
	if (!pAccessoryParams)
		return;

	pWeapon->SwitchAccessory(accessoryName); 

	CWeapon* pWeaponClass = static_cast<CWeapon*>(pWeapon);
	if (pWeaponClass != NULL && !m_bPushingData)
	{
		// If accessory contains a firemode, obtain the firemode index immediately (Allows stats to reflect correctly in customization menu) but do not change it yet.
		const std::vector<ItemString>& firemodes = pAccessoryParams->firemodes;
		if (!firemodes.empty())
		{
			// Activate first firemode
			const ItemString& fireModeActivate = firemodes[0];
			m_currentFiremode = pWeaponClass->GetFireModeIdx(fireModeActivate.c_str());
		}
	}
}



void CMenuWeaponCustomization::DetachAccessory(CItem* pWeapon, const ItemString& accessoryName)
{
	if(accessoryName.empty() || !pWeapon)
		return;

	IEntityClass* pAccessoryClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(accessoryName.c_str());

	if(!pAccessoryClass)
		return;
	
	const SAccessoryParams* pAccessoryParams = pWeapon->GetAccessoryParams(pAccessoryClass);
	if (!pAccessoryParams)
		return;

	// Always Detach.
	pWeapon->DetachAccessory(accessoryName);

	CWeapon* pWeaponImpl = static_cast<CWeapon*>(pWeapon);

	// Switch to default if available
	bool bHasDefault = false; 
	const TAccessoryParamsVector& allAccessories = pWeapon->GetAccessoriesParamsVector();
	const int numAccessoryParams = allAccessories.size();
	for(int i = 0; i < numAccessoryParams; i++)
	{
		const SAccessoryParams* pParams = &allAccessories[i];

		if (pParams->category != pAccessoryParams->category)
			continue;

		if (!pParams->defaultAccessory)
			continue;

		bHasDefault = true;
		pWeapon->SwitchAccessory(pParams->pAccessoryClass->GetName()); 
	}

	if (pWeaponImpl != NULL)
	{
		// If accessory contains a firemode, store it
		const std::vector<ItemString>& firemodes = pAccessoryParams->firemodes;
		if (!firemodes.empty())
		{
			if (!m_bPushingData)
			{
				m_currentFiremode = pWeaponImpl->GetCurrentFireMode();
			}
		}
	}
}



CItem* CMenuWeaponCustomization::GetPrimaryItem() const
{
	IActor* pActor = g_pGame->GetIGameFramework()->GetClientActor();
	if(!pActor)
		return 0;

	IInventory *pInventory = pActor->GetInventory();
	if (!pInventory)
		return 0;

	CItem* pCurrentItem = static_cast<CItem*>(pActor->GetCurrentItem());
	return pCurrentItem;
}



CItem* CMenuWeaponCustomization::GetSecondaryItem() const
{
	IActor* pActor = g_pGame->GetIGameFramework()->GetClientActor();
	if(!pActor)
		return 0;

	IInventory *pInventory = pActor->GetInventory();
	if (!pInventory)
		return 0;

	CItem* pCurrentItem = static_cast<CItem*>(pActor->GetCurrentItem());
	if(!pCurrentItem)
		return 0;

	EntityId currentSelected = pCurrentItem->GetEntityId();

	const int itemCount = pInventory->GetCount();
	for(int i = 0; i < itemCount; i++)
	{
		const EntityId itemId = pInventory->GetItem(i);

		if(currentSelected == itemId)
			continue;

		CItem * pItem = static_cast<CItem*>(g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(itemId));
		if(!pItem)
			continue;

		if(!pItem->CanSelect())
			continue;

		IWeapon *pWeapon = pItem->GetIWeapon();
		if(!pWeapon)
			continue;

		return pItem;
	}

	return 0;
}

void CMenuWeaponCustomization::AttachDefaultAccessory(CItem* pWeapon, const ItemString& category)
{
	const TAccessoryParamsVector& allAccessories = pWeapon->GetAccessoriesParamsVector();
	const int numAccessoryParams = allAccessories.size();

	for(int i = 0; i < numAccessoryParams; i++)
	{
		const SAccessoryParams* pAccessoryParams = &allAccessories[i];

		if (pAccessoryParams->category != category)
			continue;

		if (!pAccessoryParams->defaultAccessory)
			continue;

		pWeapon->SwitchAccessory(pAccessoryParams->pAccessoryClass->GetName()); 

		return;
	}
}


//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


CMenuPerkCustomization::CMenuPerkLoadout::CMenuPerkLoadout()
{
	for(size_t i=0; i<PERKMENU_MODULES_PER_LOADOUT; ++i)
	{
		m_modules.push_back(TPerkModuleName(""));
	}
}



CMenuPerkCustomization::CMenuPerkLoadout::~CMenuPerkLoadout()
{
	stl::free_container(m_modules);
}



void CMenuPerkCustomization::CMenuPerkLoadout::Clear()
{
	for(size_t i=0; i<PERKMENU_MODULES_PER_LOADOUT; ++i)
	{
		m_modules[i].clear();
	}
}


void CMenuPerkCustomization::CMenuPerkLoadout::SetLoadoutModule(const size_t index, const char* module)
{
	m_modules[index] = module;
}



const char* CMenuPerkCustomization::CMenuPerkLoadout::GetLoadoutModule(const size_t index)
{
	return m_modules[index].c_str();
}



void CMenuPerkCustomization::CMenuPerkLoadout::LoadLoadout(const char* loadoutString)
{
	CryFixedStringT<256> tmp = loadoutString;
	size_t separatorPos = 0;
	for(size_t i=0; i<PERKMENU_MODULES_PER_LOADOUT; ++i)
	{
		size_t start = separatorPos;
		separatorPos = tmp.find(",", separatorPos);
		if(separatorPos == CryFixedStringT<256>::npos)
		{
			separatorPos = tmp.length();
		}

		if(start<separatorPos)
		{
			m_modules[i] = tmp.substr(start, separatorPos - start).c_str();
		}
		else
		{
			break;
		}
		separatorPos++;
	}
}



void CMenuPerkCustomization::CMenuPerkLoadout::GetSaveString(CryFixedStringT<256>& outString)
{
	outString = "";
	for(size_t i=0; i<PERKMENU_MODULES_PER_LOADOUT; ++i)
	{
		outString.append(m_modules[i].c_str());
		outString.append(",");
	}
}


//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

CMenuPerkCustomization::CMenuPerkCustomization()
: m_object(NULL)
, m_frame(1)
, m_dirtyFlags(eDF_None)
, m_pRoot(NULL)
, m_pCurrentLoadoutArray(NULL)
, m_pMovable(NULL)
, m_desiredPadButtonState(ePBS_None)
, m_savingLoadout(-1)
, m_updatedLoadout(-1)
, m_savingDelay(0.0f)
, m_previousPerkSlot("none")
, m_perkOfTheJobAchievementTriggered(false)
, m_buyPopupVisible(false)
{
	for(size_t i=0; i<PERKMENU_NUM_LOADOUTS; ++i)
	{
		m_loadouts.push_back(CMenuPerkLoadout());
		m_loadoutButtons.push_back(CControllerButtons());
		m_savingDisplays[i] = NULL;
	}
	m_progressSound.SetSignal("perkmenu_saveprogress");
}



CMenuPerkCustomization::~CMenuPerkCustomization()
{
	stl::free_container(m_loadouts);
	stl::free_container(m_loadoutButtons);
}



void CMenuPerkCustomization::Initialize(const XmlNodeRef paramNode)
{
	CMenuObject::Initialize(paramNode);

	if(paramNode)
	{
		paramNode->getAttr("frame", m_frame);
	}
}



void CMenuPerkCustomization::Announce(IFlashPlayer* pPlayer)
{
	m_desiredPadButtonState = ePBS_None;

	float flashWidth = (float)pPlayer->GetWidth();
	float flashHeight = (float)pPlayer->GetHeight();

	m_canvas.set(flashWidth, flashHeight);

	Vec2 safeAreaOffset = Vec2(0.0f, 0.0f);

	if(CHUD* pHUD = g_pGame->GetHUD())
	{
		if(ScreenLayoutManager* layoutMgr = pHUD->GetLayoutManager())
		{
			const Vec2 safeArea = layoutMgr->GetSafeAreaBorderScreenProportion(eHSAID_overscan);
			safeAreaOffset.x = safeArea.x * 2.0f * flashWidth;
			safeAreaOffset.y = safeArea.y * 2.0f * flashHeight;
		}
	}

	if(!pPlayer->GetVariable("_root", m_object))
	{
		m_object = FlashUtils::GetNullFlashVariableObject();
	}

	CryFixedWStringT<512> localizedLoadoutDescription = CHUDUtils::LocalizeStringW("@hud_LoadoutDescription");
	pPlayer->SetVariable("m_LoadOutDescription", localizedLoadoutDescription.c_str());

	SFlashVarValue args[2] = {safeAreaOffset.x, safeAreaOffset.y};
	m_object->Invoke("setSafeAreaOffset", args, 2);

	pPlayer->StereoEnforceFixedProjectionDepth(false);

	FE_FLASHVAROBJ_REG(pPlayer, "Root", m_pRoot);
	FE_FLASHVAROBJ_REG(pPlayer, "m_currentLoadout", m_pCurrentLoadoutArray);
	FE_FLASHVAROBJ_REG(pPlayer, "Root.PerkMenu", m_pMovable);

	CMenuObject::Announce(pPlayer); // Needs to be after setTabActive since children will be set

	UpdateTextVisibility();

	TFlashFrontEndPtr pFrontEnd = g_pGame->GetFlashFrontEnd();
	if (pFrontEnd)
	{
		EControlScheme curControlScheme = pFrontEnd->GetCurControlScheme();
		if ((curControlScheme != eControlScheme_Keyboard) && (curControlScheme != eControlScheme_KeyboardMouse) )
		{
			m_pRoot->Invoke0("setConsoleBtns");
		}
		else
		{
			SFlashVarValue val[]={"", ""};	
			m_pRoot->Invoke("setPcBtns", val, 2);
		}
	}

	CProfileOptions* pOptions = g_pGame->GetProfileOptions();
	if(pOptions)
	{
		CryFixedStringT<512> optionString = pOptions->GetOptionValue("PerkLoadouts").c_str();
		size_t separatorPos = 0;

		for(size_t i=0; i<PERKMENU_NUM_LOADOUTS; ++i)
		{
			m_loadouts[i].Clear();

			size_t start = separatorPos;
			separatorPos = optionString.find(";", separatorPos);
			if(separatorPos == CryFixedStringT<512>::npos)
			{
				separatorPos = optionString.length();
			}

			if(start<separatorPos)
			{
				m_loadouts[i].LoadLoadout(optionString.substr(start, separatorPos - start).c_str());
			}
			else
			{
				break;
			}
			separatorPos++;
			
		}
	}

	CryFixedStringT<64> buttonPath("");
	for(size_t i=0; i<PERKMENU_NUM_LOADOUTS; ++i)
	{
		buttonPath.Format("Root.PerkDetails.DetailsRight.Loadout%d.Icon", i);
		m_loadoutButtons[i].SetAsset(pPlayer, buttonPath.c_str());
		int controlFlags = m_loadoutButtons[i].GetControlFlags();
		controlFlags &= ~CControllerButtons::eCF_ControlScheme_Keyboard_Hide;
		controlFlags &= ~CControllerButtons::eCF_ControlScheme_KeyboardMouse_Hide;
		m_loadoutButtons[i].SetControlFlags(controlFlags);

		buttonPath.Format("Root.PerkDetails.DetailsRight.Loadout%d.SavingText", i);
		FE_FLASHVAROBJ_REG(pPlayer, buttonPath.c_str(), m_savingDisplays[i]);
		m_savingDisplays[i]->SetVisible(false);
	}

	bool forwardBackSwapped = (gEnv->pInput->GetPlatformFlags() & eIPF_SwapFrontEndForwardAndBack);

	m_loadoutButtons[0].SetActionButton("menu_toggle_index_finger", "menu");
	m_loadoutButtons[1].SetActionButton("menu_toggle_middle_finger", "menu");
	m_loadoutButtons[2].SetActionButton(forwardBackSwapped ? "menu_toggle_ring_finger_switched" : "menu_toggle_ring_finger", "menu");

	CAudioSignalPlayer::JustPlay("perkmenu_open");

	m_dirtyFlags |= eDF_UpdateNanites|eDF_PushData;
}

void CMenuPerkCustomization::Close()
{

	CryFixedStringT<512> optionString("");
	CryFixedStringT<256> saveString;
	for(size_t i=0; i<PERKMENU_NUM_LOADOUTS; ++i)
	{
		m_loadouts[i].GetSaveString(saveString);
		optionString.append(saveString.c_str());
		optionString.append(";");
		m_loadoutButtons[i].ClearAsset();
	}

	if(CProfileOptions* pOptions = g_pGame->GetProfileOptions())
	{
		CryFixedStringT<512> controlString = pOptions->GetOptionValue("PerkLoadouts").c_str();
		if(controlString.compare(optionString))
		{
			g_pGame->GetProfileOptions()->SetOptionValue("PerkLoadouts", optionString.c_str(), true);
			g_pGame->GetFlashFrontEnd()->Execute(CFlashFrontEnd::eFECMD_apply_without_confirmation, "");
		}
	}

	CMenuObject::Close();
	FE_FLASHOBJ_SAFERELEASE(m_object);
	FE_FLASHOBJ_SAFERELEASE(m_pRoot);
	FE_FLASHOBJ_SAFERELEASE(m_pCurrentLoadoutArray);
	FE_FLASHOBJ_SAFERELEASE(m_pMovable);

	for(size_t i=0; i<PERKMENU_NUM_LOADOUTS; ++i)
	{
		FE_FLASHOBJ_SAFERELEASE(m_savingDisplays[i]);
	}

	m_dirtyFlags = eDF_None;

	CAudioSignalPlayer::JustPlay("perkmenu_close");

	CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_HidePerkCustomization));
}

bool CMenuPerkCustomization::OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent)
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (!pFlashMenu)
		return false;

	IFlashPlayer* pFlashPlayer = pFlashMenu->GetFlash();
	if (!pFlashPlayer)
		return false;

	bool bHandled = false;

	const CGameActions& actions = g_pGame->Actions();

	bool forwardBackSwapped = (gEnv->pInput->GetPlatformFlags() & eIPF_SwapFrontEndForwardAndBack);

	if (action == actions.perkmenu_up)
	{
		pFlashPlayer->Invoke1("navigate", "up");
		bHandled = true;
	}
	if (action == actions.perkmenu_down) 
	{
		pFlashPlayer->Invoke1("navigate", "down");
		bHandled = true;
	}
	else if (action == actions.perkmenu_left) 
	{
		pFlashPlayer->Invoke1("navigate", "left");
		bHandled = true;
	}
	else if (action == actions.perkmenu_right) 
	{
		pFlashPlayer->Invoke1("navigate", "right");
		bHandled = true;
	}
	else if ((!forwardBackSwapped && action==actions.menu_confirm) || (forwardBackSwapped && action==actions.menu_back))
	{
		//this also toggles the perk, not just unlocks them..
		pFlashPlayer->Invoke1("navigate", "confirm");
		bHandled = true;
	}
	else if ((forwardBackSwapped && action==actions.menu_confirm) || (!forwardBackSwapped && action==actions.menu_back))
	{
		pFlashPlayer->Invoke1("navigate", "back");
		bHandled = true;
	}
	else if (action == actions.mouse_wheel_infiction_close)
	{
		g_pGame->GetFlashFrontEnd()->Clear();
		bHandled = true;
	}
	else if (action == actions.menu_toggle_index_finger)
	{
		HandleControllerLoadoutRequest(0, activationMode);
		bHandled = !m_buyPopupVisible;
	}
	else if (action == actions.menu_toggle_middle_finger)
	{
		HandleControllerLoadoutRequest(1, activationMode);
		bHandled = !m_buyPopupVisible;
	}
	else if ((forwardBackSwapped && action==actions.menu_toggle_ring_finger_switched) || (!forwardBackSwapped && action==actions.menu_toggle_ring_finger))
	{
		HandleControllerLoadoutRequest(2, activationMode);
		bHandled = !m_buyPopupVisible;
	}
	return bHandled;
}

void CMenuPerkCustomization::HandleControllerLoadoutRequest(const int index, const int activationMode)
{
	if(m_buyPopupVisible==true)
	{
		//we don't want any changes in loadouts while we're trying to by a perk
		//also (B)-button would have two functions at the same time
		return;
	}

	if(activationMode==1) //press triggered
	{
		m_savingLoadout = index;
		m_savingDelay = PERKMENU_LOADOUT_SAVE_DELAY;
		CAudioSignalPlayer::JustPlay("perkmenu_navigate");
	}
	if(activationMode==4) //hold triggered
	{
		if(m_savingLoadout==index)
		{
			SaveLoadout(index);
			//m_progressSound.Stop();
			m_loadoutButtons[index].HoldTriggered(true);
			m_savingDisplays[index]->SetVisible(false);
			m_savingLoadout = -1;
		}
	}
	else if(activationMode==2) //release triggered
	{
		if(m_savingLoadout==index)
		{
			if(m_savingDelay>0.0f)
			{
				LoadLoadout(index);
			}
			//m_progressSound.Stop();
			m_savingDisplays[index]->SetVisible(false);
			m_savingLoadout = -1;
		}
	}
}

void CMenuPerkCustomization::OnControlSchemeChanged( const EControlScheme curControlScheme )
{
	CMenuObject::OnControlSchemeChanged(curControlScheme);

	UpdateTextVisibility();

	if ((curControlScheme != eControlScheme_Keyboard) && (curControlScheme != eControlScheme_KeyboardMouse) )
	{
		m_pRoot->Invoke0("setConsoleBtns");
	}
	else
	{
		SFlashVarValue val[]={"", ""};
		m_pRoot->Invoke("setPcBtns", val, 2);
	}

	for(size_t i=0; i<PERKMENU_NUM_LOADOUTS; ++i)
	{
		m_loadoutButtons[i].OnControlSchemeChanged(curControlScheme);
	}

}



void CMenuPerkCustomization::UpdateTextVisibility()
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (!pFlashMenu)
		return;

	IFlashPlayer* pFlashPlayer = pFlashMenu->GetFlash();
	if (!pFlashPlayer)
		return;

	// Handle hiding / showing depending on control scheme
	bool bVisible = true;
	const EControlScheme controlScheme = pFlashMenu->GetCurControlScheme();
	if (controlScheme == eControlScheme_Keyboard || controlScheme == eControlScheme_KeyboardMouse)
	switch(pFlashMenu->GetCurControlScheme())
	{
	case eControlScheme_Keyboard:
	case eControlScheme_KeyboardMouse:
		{
				bVisible = false;
		}
		break;
	}

	CryFixedStringT<128> textPaths[PERKS_NUM_HIDEABLETEXTS] = { "Root.NavigateText", "Root.SelectText", "Root.UnlockText" };
	for (int i = 0; i < PERKS_NUM_HIDEABLETEXTS; i++)
	{
		pFlashPlayer->Advance(0.0f);
		IFlashVariableObject* pObject = NULL;

		if (pObject != NULL)
		{
			pObject->SetVisible(bVisible);
			SAFE_RELEASE(pObject);
		}
	}
}



void CMenuPerkCustomization::PushData()
{
	CSPPerkDistribution* pPerkDistribution = CSPPerkDistribution::GetInstance();
	if(!pPerkDistribution)
		return;

	const float currentUpgradePoints = max((float)pPerkDistribution->GetCollectedNanosuitUpgradePoints(), 0.0f);

	m_object->SetMember("myNanites", currentUpgradePoints);
		
	m_object->Invoke0("clearPerks");

	SFlashVarValue args[10] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
	SFlashVarValue argsLoadout[4] = {0, 0, 0, 0};

	int statValues[CSPPerkDistribution::eMS_NumStats];
	for(size_t i=0; i<CSPPerkDistribution::eMS_NumStats; ++i)
	{
		statValues[i] = 0;
	}

	const size_t moduleCount = pPerkDistribution->GetNumModules();

	CryFixedStringT<64> description;
	CryFixedStringT<32> tmp;
	for(size_t moduleIdx = 0; moduleIdx < moduleCount; ++moduleIdx)
	{
		//TODO: Needs to hook up the option to buy the 'maximum mode' upgrade for the perk here
		const CSPPerkDistribution::SModuleDefinition* pModule = pPerkDistribution->GetModuleDefinition((uint32)moduleIdx);
		const CSPPerkDistribution::SModuleUsage* pModuleUsage = pPerkDistribution->GetModuleUsage((uint32)moduleIdx);

		CRY_ASSERT(pModule);

		args[0] = pModule->m_name.c_str();
		args[1] = pModule->m_category.c_str();
		description.Format("@ui_module_%s", pModule->m_name.c_str());
		args[2] = description.c_str();
		args[3] = (bool)pModule->m_purchased;
		args[4] = pModule->m_unlocked && pModule->m_cost<=currentUpgradePoints;
		
		CRY_ASSERT(pModule->m_perkIds.size() > 0);

		const bool isEnabled = pPerkDistribution->IsModuleEnabled((uint32)moduleIdx);

		args[5] = isEnabled;
		args[6] = pModule->m_class.c_str();
		args[7] = (bool)pModule->m_maximumTier;

		CryFixedStringT<64> detailTag("");
		detailTag.Format("@perk_%s_namesp", pModule->m_name.c_str());

		CryFixedWStringT<64> assembleValue(L"");
		CryFixedWStringT<64> assembleThreshold(L"");

		CryFixedWStringT<512> detailText(L"");
		wstring valueText(L"");
		wstring thresholdText(L"");

		CPersistantStats* pPersistantStats = g_pGame->GetPersistantStats();
		if(pPersistantStats)
		{
			CSPPerkDistribution::SModuleUsage::TStats stats = pModuleUsage->m_stats;

			const size_t numStats = stats.size();

			CryFixedWStringT<64> values[4];

			for (size_t statIdx = 0; statIdx < numStats; ++statIdx)
			{
				const CSPPerkDistribution::SModuleUsage::StatUsage& statUsage = stats[statIdx];

				uint32 statValue = 0;
				switch(statUsage.m_statType)
				{
				case CSPPerkDistribution::SModuleUsage::eStat_Int:
					{
						statValue = (uint32)pPersistantStats->GetStat((EIntPersistantStats)statUsage.m_stat);
					}
					break;

				case CSPPerkDistribution::SModuleUsage::eStat_DerivedInt:
					{
						statValue = (uint32)pPersistantStats->GetDerivedStat((EDerivedIntPersistantStats)statUsage.m_stat);
					}
					break;


				case CSPPerkDistribution::SModuleUsage::eStat_Map:
					{
						
						statValue = (uint32)pPersistantStats->GetStat(statUsage.m_mapStatName.c_str(), (EMapPersistantStats)statUsage.m_stat);
					}
					break;

				case CSPPerkDistribution::SModuleUsage::eStat_Float:
					{
						statValue = (uint32)pPersistantStats->GetStat((EFloatPersistantStats)statUsage.m_stat);
					}
					break;
				}

				const bool done = (statValue >= statUsage.m_statThreshold);

				CHUDUtils::LocalizeNumberW(valueText, done ? (int)statUsage.m_statThreshold : (int)statValue);
				CHUDUtils::LocalizeNumberW(thresholdText, (int)statUsage.m_statThreshold);

				assembleValue = done ? L"<font color=\"#FFDB0E\">" : L"<font color=\"#FFFFFF\">";
				assembleValue.append(valueText.c_str());

				assembleThreshold = thresholdText.c_str();
				assembleThreshold.append(L"</font>");

				values[statIdx*2] = assembleValue.c_str();
				values[statIdx*2+1] = assembleThreshold.c_str();
			}

			if(numStats==2)
			{
				detailText = CHUDUtils::LocalizeStringWWStr(detailTag.c_str(), values[0].c_str(), values[1].c_str(), values[2].c_str(), values[3].c_str());
			}
			else
			{
				detailText = CHUDUtils::LocalizeStringWWStr(detailTag.c_str(), values[0].c_str(), values[1].c_str());
			}
		}
		else
		{
			detailText = CHUDUtils::LocalizeStringW(detailTag.c_str());
		}

		args[8] = detailText.c_str();
		args[9] = pModule->m_cost;
		m_object->Invoke("addPerk", args, 10);

		if(isEnabled)
		{
			for(size_t i=0; i<CSPPerkDistribution::eMS_NumStats; ++i)
			{
				statValues[i] += pModule->m_uiStats[i];
			}
		}
		tmp = m_currentLoadout.GetLoadoutModule(pModule->m_categoryIndex);
		if(tmp.empty())
		{
			m_currentLoadout.SetLoadoutModule(pModule->m_categoryIndex, pModule->m_name.c_str());
		}
		else if(isEnabled)
		{
			m_currentLoadout.SetLoadoutModule(pModule->m_categoryIndex, pModule->m_name.c_str());
		}
	}

	for(size_t loadout=0; loadout<PERKMENU_NUM_LOADOUTS; ++loadout)
	{
		for(size_t module=0; module<PERKMENU_MODULES_PER_LOADOUT; ++module)
		{
			argsLoadout[module] = m_loadouts[loadout].GetLoadoutModule(module);
		}
		m_object->Invoke("addLoadout", argsLoadout, 4);
	}

	for(size_t i=0; i<CSPPerkDistribution::eMS_NumStats; ++i)
	{
		const int relativeStat = (statValues[i] * 8) / PERKMENU_MODULES_PER_LOADOUT;
		m_object->Invoke1("addPerkStat", relativeStat);
	}

	if(m_pCurrentLoadoutArray)
	{
		m_pCurrentLoadoutArray->ClearElements();
		for(size_t i=0; i<PERKMENU_MODULES_PER_LOADOUT; ++i)
		{
			m_pCurrentLoadoutArray->PushBack(m_currentLoadout.GetLoadoutModule(i));
		}
	}

	m_object->Invoke0("updatePerks");
	m_object->Invoke1("highlightSlot", SFlashVarValue(m_previousPerkSlot.c_str()));
}

void CMenuPerkCustomization::OnCommand(const char* command, const char* param)
{
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	CRY_ASSERT(pFlashFrontEnd != NULL);

	if (!stricmp(command, "suit_navigated"))
	{
		CFrontEndAudio* pAudio = pFlashFrontEnd->GetAudio();
		pAudio->PlaySound(CFrontEndAudio::eFES_Move, true);
	}
	else if (!stricmp(command, "perk_highlighted"))
	{
		if(param && param[0])
		{
			CSPPerkDistribution* pPerkDistribution = CSPPerkDistribution::GetInstance();
			if(pPerkDistribution)
			{
				uint8 desiredPadButtonState = m_desiredPadButtonState;
				uint32 moduleId = pPerkDistribution->GetModuleIdByName(param);
				const CSPPerkDistribution::SModuleDefinition* pModule = pPerkDistribution->GetModuleDefinition(moduleId);
				if(pModule)
				{

					m_previousPerkSlot = pModule->m_category.c_str();

					if(pModule->m_unlocked && !pModule->m_purchased && pPerkDistribution->GetCollectedNanosuitUpgradePoints()>=(int)pModule->m_cost)
					{
						desiredPadButtonState = ePBS_Buy;
					}
					else
					{
						desiredPadButtonState = ePBS_None;
					}
				}
				if(m_desiredPadButtonState != desiredPadButtonState)
				{
					m_desiredPadButtonState = desiredPadButtonState;
					m_dirtyFlags |= eDF_PadButtonState;
				}
			}
		}
	}
	else if(!stricmp(command, "toggle_perk"))
	{
		TogglePerk(param);
	}
	else if(!strcmp(command, "save_perkloadout"))
	{
		if(param && param[0])
		{
			const int index = atoi(param);
			SaveLoadout(index);
		}
	}
	else if(!strcmp(command, "load_perkloadout"))
	{
		if(param && param[0])
		{
			const int index = atoi(param);
			LoadLoadout(index);
		}
	}
	else if(!strcmp(command, "buy_popup"))
	{
		if(param && param[0])
		{
			m_buyPopupVisible = stricmp(param, "on")==0;
		}
	}
	else if(!strcmp(command, "buy_perk"))
	{
		if(param && param[0])
		{
			CSPPerkDistribution* pPerkDist = CSPPerkDistribution::GetInstance();
			if(pPerkDist)
			{
				if(pPerkDist->BuyModule(param))
				{
					pPerkDist->UpdateUnlocks();
					pPerkDist->ToggleModule(param);
					m_dirtyFlags |= eDF_PushData;
				}
			}
		}
	}
	else if(!strcmp(command, "update"))
	{
		m_dirtyFlags |= eDF_PushData;
	}
	else if(!strcmp(command, "close")) // Mouse clicked close
	{
		pFlashFrontEnd->Schedule(eSchedule_Clear);
	}
}

void CMenuPerkCustomization::LoadLoadout(const int index)
{
	assert(index>=0 && index<(int)m_loadouts.size());
	for(size_t i=0; i<PERKMENU_MODULES_PER_LOADOUT; ++i)
	{
		TogglePerk(m_loadouts[index].GetLoadoutModule(i));
	}
	m_updatedLoadout = index;
	m_dirtyFlags |= eDF_LoadoutLoaded;
}

void CMenuPerkCustomization::SaveLoadout(const int index)
{
	assert(index>=0 && index<(int)m_loadouts.size());
	m_loadouts[index].Clear();

	for(size_t i=0; i<PERKMENU_MODULES_PER_LOADOUT; ++i)
	{
		m_loadouts[index].SetLoadoutModule(i, m_currentLoadout.GetLoadoutModule(i));
	}

	if(m_perkOfTheJobAchievementTriggered == false)
	{
		CGameAchievements* pGameAchievements = g_pGame->GetGameAchievements();
		if(pGameAchievements != NULL)
		{
			pGameAchievements->GiveAchievement( eC3A_SPFeature_PerkOfTheJob );
			m_perkOfTheJobAchievementTriggered = true;
		}
	}
	
	m_dirtyFlags |= eDF_PushData|eDF_LoadoutSaved;
	m_updatedLoadout = index;
}

void CMenuPerkCustomization::TogglePerk(const char* perkName)
{
	CSPPerkDistribution* pPerkDistribution = CSPPerkDistribution::GetInstance();
	if(pPerkDistribution)
	{
		uint32 newModuleId = pPerkDistribution->GetModuleIdByName(perkName);
		const CSPPerkDistribution::SModuleDefinition* pNewModule = pPerkDistribution->GetModuleDefinition(newModuleId);

		uint32 oldModuleId = INVALID_PERKS_MODULE_ID;
		const CSPPerkDistribution::SModuleDefinition* pOldModule = NULL;

		if(pNewModule)
		{
			const char* oldName = m_currentLoadout.GetLoadoutModule(pNewModule->m_categoryIndex);
			if(oldName && oldName[0])
			{
				oldModuleId = pPerkDistribution->GetModuleIdByName(oldName);
				pOldModule = pPerkDistribution->GetModuleDefinition(oldModuleId);
			}

			if(newModuleId != oldModuleId)
			{
				if(pOldModule && pPerkDistribution->IsModuleEnabled(oldModuleId))
				{
					pPerkDistribution->ToggleModule(oldName);
				}

				if(pPerkDistribution->IsModuleAvailable(newModuleId) && !pPerkDistribution->IsModuleEnabled(newModuleId))
				{
					pPerkDistribution->ToggleModule(perkName);
				}

				m_currentLoadout.SetLoadoutModule(pNewModule->m_categoryIndex, perkName);
			}
		}

		m_dirtyFlags |= eDF_PushData;
	}
}

void CMenuPerkCustomization::Update(float frameTime)
{
	CActor* pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
	if(pActor)
	{
		const QuatT& cameraTran = pActor->GetCameraTran();
		const QuatT& hudTran = pActor->GetHUDTran();

		const Quat& cameraRotation = cameraTran.q;
		const Quat& hudRotation = hudTran.q;
		const Quat deltaHudRotation = cameraRotation.GetInverted() * hudRotation;

		float movementScale = 1.0f;

		if(g_pGameCVars->cl_bobHud > 0.0f && !pActor->IsDead())
		{
			movementScale *= g_pGameCVars->cl_bobHud;
		}
		else
		{
			movementScale = 0.0f;
		}

		SFlashDisplayInfo info;
		info.SetY(-deltaHudRotation.v.x * PERKMENU_MOVEMENT_SCALE * movementScale);
		info.SetYRotation(deltaHudRotation.v.y * PERKMENU_ROTATION_SCALE * movementScale);
		info.SetX(-deltaHudRotation.v.y * PERKMENU_MOVEMENT_SCALE * movementScale);
		info.SetXRotation(deltaHudRotation.v.x * PERKMENU_ROTATION_SCALE * movementScale);
		m_pMovable->SetDisplayInfo(info);
	}

	if (m_dirtyFlags & eDF_PushData)
	{
		PushData();
	}

	if (m_dirtyFlags & eDF_LoadoutSaved)
	{
		const bool isLoad = false;
		SFlashVarValue args[2] = {m_updatedLoadout, isLoad};

		m_object->Invoke("highlightLoadout", args, 2);
		//m_progressSound.Stop();
		CAudioSignalPlayer::JustPlay("perkmenu_saveloadout");
	}

	if (m_dirtyFlags & eDF_LoadoutLoaded)
	{
		const bool isLoad = true;
		SFlashVarValue args[2] = {m_updatedLoadout, isLoad};

		m_object->Invoke("highlightLoadout", args, 2);
		CAudioSignalPlayer::JustPlay("perkmenu_loadloadout");
	}

	if (m_dirtyFlags & eDF_UpdateNanites)
	{
		CSPPerkDistribution* pPerkSystem = CSPPerkDistribution::GetInstance();
		if(pPerkSystem)
		{
			int currentEnery = max(pPerkSystem->GetCollectedNanosuitUpgradePoints(), 0);
			m_object->SetMember("myNanites", currentEnery);
		}
	}

	if(m_dirtyFlags & eDF_PadButtonState)
	{
		CPadButtonsDisplay* pPadButtonDisp = g_pGame->GetFlashFrontEnd()->GetPadButtonDisplay();
		if (pPadButtonDisp != NULL)
		{
			pPadButtonDisp->RemoveTemporaryButton(ePBDPI_confirm, true);
			switch (m_desiredPadButtonState)
			{
			case ePBS_None:
				{

				}
				break;
			case ePBS_Activate:
				{
					pPadButtonDisp->AddTemporaryButton("confirm", "@menu_nav_caption_activate", true);
				}
				break;
			case ePBS_Buy:
				{
					pPadButtonDisp->AddTemporaryButton("confirm", "@menu_nav_caption_unlock", true);
				}
				break;
			}
		}
	}

	if(m_savingDelay>0.0f && m_savingLoadout>=0 && m_savingLoadout<PERKMENU_NUM_LOADOUTS)
	{
		const float savingDelay = m_savingDelay - frameTime;
		if(savingDelay<=0.0f)
		{
			m_savingDisplays[m_savingLoadout]->SetVisible(true);
			m_loadoutButtons[m_savingLoadout].SetDisplayButtonHolds(true);
			//m_progressSound.Play();
		}
		m_savingDelay = savingDelay;
	}
	else
	{
		for(size_t i=0; i<PERKMENU_NUM_LOADOUTS; ++i)
		{
			m_loadoutButtons[i].UpdateHoldProgress();
		}
	}

	m_dirtyFlags = eDF_None;
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


CMenuObjectivesMap::CMenuObjectivesMap()
: m_object(NULL)
, m_mapObject(NULL)
, m_playerPos(0.0f, 0.0f)
, m_isShowingMap(false)
, m_updatePadButtons(false)
, m_zoomedOut(false)
{
}



CMenuObjectivesMap::~CMenuObjectivesMap()
{
	// ...
}



void CMenuObjectivesMap::Initialize(const XmlNodeRef paramNode)
{
	CMenuObject::Initialize(paramNode);
	m_minimap.LoadMap(false);
}



void CMenuObjectivesMap::Announce(IFlashPlayer* pPlayer)
{
	FE_FLASHVAROBJ_REG( pPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, m_object );

	CMenuObject::Announce(pPlayer);

	pPlayer->Advance(0.0f);

	const char* path = FRONTEND_SUBSCREEN_PATH_NO_POSTFIX ".MapExternal.OuterMap.MapZoomObject";
	FE_FLASHVAROBJ_REG( pPlayer, path, m_mapObject );

	if(m_minimap.IsValid())
	{
		SFlashVarValue args[2] = {m_minimap.GetPath(), RAD2DEG(m_minimap.GetFakeRotation())};
		m_object->Invoke("setMapBackground", args, 2);
	}

	m_updatePadButtons = true;

	OnCommand("update", "");
}



void CMenuObjectivesMap::Close()
{
	FE_FLASHOBJ_SAFERELEASE(m_object);
	FE_FLASHOBJ_SAFERELEASE(m_mapObject);
	CMenuObject::Close();
}

void CMenuObjectivesMap::PushData()
{
	m_object->Invoke0("clearAll");

	if(m_minimap.IsValid())
	{
		//add player
		m_playerPos = AddIcon(m_object, CHUDUtils::GetClientPos(), CHUDUtils::GetClientDir(), "player", false);

		//add objectives
		CHUDMissionObjectiveSystem *pMOSystem = g_pGame->GetMOSystem();
		if(pMOSystem)
		{
			const std::vector<CHUDMissionObjective> &objectives = pMOSystem->GetObjectives();
			int numObjectives = objectives.size();
			for(int o = 0; o < numObjectives; ++o)
			{
				const CHUDMissionObjective &obj = objectives[o];

				if(obj.GetStatus() != CHUDMissionObjective::ACTIVATED && obj.GetStatus() != CHUDMissionObjective::COMPLETED && obj.GetStatus() != CHUDMissionObjective::FAILED)
					continue;

				Vec3 pos(0.0f, 0.0f, 0.0f);

				if(IEntity *pEntity = gEnv->pEntitySystem->GetEntity(obj.GetTrackedEntity()))
				{
					AABB box;
					pEntity->GetWorldBounds(box);
					pos = box.GetCenter();
				}

				int status = 0; //active
				if(obj.GetStatus() == CHUDMissionObjective::COMPLETED)
				{
					status = 1; //completed
				}
				else if(obj.GetStatus() == CHUDMissionObjective::FAILED)
				{
					status = 2; //failed
				}

				const bool shouldShowOnRadar = (obj.GetTrackedEntity()!=0);

				AddObjective(m_object, pos, obj.GetMessage(), obj.GetShortDescription(), obj.IsSecondary(), status, shouldShowOnRadar);
			}
		}

		CTacticalManager* pTacticalMgr = g_pGame->GetTacticalManager();
		if(pTacticalMgr)
		{
			const EntityId clientActorId = g_pGame->GetIGameFramework()->GetClientActorId();
			const IActor* pClientActor = g_pGame->GetIGameFramework()->GetClientActor();

			//add AI
			const CTacticalManager::TInterestPoints& units = pTacticalMgr->GetTacticalPoints(CTacticalManager::eTacticalEntity_Unit);
			const size_t numUnits = units.size();
			for(size_t i=0; i<numUnits; ++i)
			{
				const CTacticalManager::STacticalInterestPoint& point = units[i];
				const EntityId id = point.m_entityId;
				IF_UNLIKELY(!id)
					continue;

				IF_UNLIKELY(id == clientActorId)
					continue;

				IEntity* pEntity = gEnv->pEntitySystem->GetEntity(id);
				IF_UNLIKELY(!pEntity || pEntity->IsHidden())
					continue;

				IActor * pActor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(id);
				IF_UNLIKELY(!pActor)
					continue;

				const bool isFriendly = pClientActor->IsFriendlyEntity(id);
				if(point.m_scanned==CTacticalManager::eScanned_None && !isFriendly)
					continue;

				const char* icon = isFriendly ? "friend" : "enemy";

				AABB box;
				pEntity->GetWorldBounds(box);
				const Vec3 pos = box.GetCenter();

				Vec3 iconPos = AddIcon(m_object, pos, pActor->GetViewRotation().GetColumn1(), icon, false);
			}

			//add level design driven icons
			const CTacticalManager::TInterestPoints& mapicons = pTacticalMgr->GetTacticalPoints(CTacticalManager::eTacticalEntity_MapIcon);
			const size_t numIcons = mapicons.size();
			for(size_t i=0; i<numIcons; ++i)
			{
				const CTacticalManager::STacticalInterestPoint& point = mapicons[i];
				const EntityId id = point.m_entityId;
				IF_UNLIKELY(!id)
					continue;

				IEntity* pEntity = gEnv->pEntitySystem->GetEntity(id);
				IF_UNLIKELY(!pEntity)
					continue;

				IScriptTable* pScriptTable = pEntity->GetScriptTable();
				IF_UNLIKELY(!pScriptTable)
					continue;

				const char *icon = "elevator";
				SmartScriptTable props;
				if (pScriptTable->GetValue("Properties", props))
				{
					props->GetValue("sMapIcon", icon);

					bool enabled = false;
					props->GetValue("bEnabled", enabled);
					IF_UNLIKELY(!enabled)
						continue;
				}

				AABB box;
				pEntity->GetWorldBounds(box);
				const Vec3 pos = box.GetCenter();

				Vec3 iconPos = AddIcon(m_object, pos, Vec3(0.0f, 0.0f, 0.0f), icon, true);
			}
		}
	}

	m_object->Invoke0("updateObjectives");
}



Vec2 CMenuObjectivesMap::AddIcon(IFlashVariableObject* root, const Vec3& pos, const Vec3& dir, const char* icon, const bool ignoreRotation) const
{
	Vec2 relPos;
	m_minimap.ConvertToRelativePosition(pos, relPos);

	ApplyMapRotation(relPos, m_minimap.GetFakeRotation());
	Vec2 relPosMapSized = relPos * MENU_MINIMAP_SIZE;

	const float rotation = ignoreRotation ? 0.0f : (atan2f( -dir.x, dir.y ) - m_minimap.GetFakeRotation());

	SFlashVarValue args[5] = {relPosMapSized.x, relPosMapSized.y, RAD2DEG(-rotation), 100.0f / m_minimap.GetScale(), icon};
	root->Invoke("addIcon", args, 5);
	return relPos;
}



void CMenuObjectivesMap::AddObjective(IFlashVariableObject* root, const Vec3& pos, const char* message, const char* description, const bool secondary, const int status, const bool shouldShowOnRadar) const
{
	Vec2 relPos;
	m_minimap.ConvertToRelativePosition(pos, relPos);

	ApplyMapRotation(relPos, m_minimap.GetFakeRotation());
	relPos *= MENU_MINIMAP_SIZE;

	const float scale = (m_minimap.GetScale() + 1.0f) * 0.5f;

	CryFixedWStringT<128> messageW = CHUDUtils::LocalizeStringW(message);
	CryFixedWStringT<128> descriptionW = CHUDUtils::LocalizeStringW(description);

	SFlashVarValue args[8] = {relPos.x, relPos.y, 100.0f / scale, messageW.c_str(), descriptionW.c_str(), secondary, status, shouldShowOnRadar};
	root->Invoke("addObjective", args, 8);
}



void CMenuObjectivesMap::ApplyMapRotation(Vec2& relPos, const float fakeRotation) const
{
	const Vec2 shift(0.5f, 0.5f);

	relPos -= shift;

	float x = (relPos.x * cosf(fakeRotation)) - (relPos.y * sinf(fakeRotation));
	float y = (relPos.y * cosf(fakeRotation)) + (relPos.x * sinf(fakeRotation));

	relPos.x = x;
	relPos.y = y;

	relPos += shift;
}


void CMenuObjectivesMap::Update(float frameTime)
{
	m_minimap.SetPositionAndScale(m_mapObject, m_playerPos, MENU_MINIMAP_SIZE);

	if(m_updatePadButtons)
	{
		CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashMenu();
		if(pFrontEnd)
		{
			CPadButtonsDisplay* pPadButtonDisplay = pFrontEnd->GetPadButtonDisplay();
			if(pPadButtonDisplay)
			{
				if(m_isShowingMap)
				{
					pPadButtonDisplay->RemoveTemporaryButton("dpad_right");
					pPadButtonDisplay->AddTemporaryButton("dpad_left", "@menu_nav_caption_backtomenu");
					pPadButtonDisplay->AddTemporaryButton("trigger_left", "@menu_nav_caption_zoom");
				}
				else
				{
					pPadButtonDisplay->RemoveTemporaryButton("dpad_left");
					pPadButtonDisplay->RemoveTemporaryButton("trigger_left");
					pPadButtonDisplay->AddTemporaryButton("dpad_right", "@menu_nav_caption_accessmap");
				}
			}
		}
		m_updatePadButtons = false;
	}
}


void CMenuObjectivesMap::OnCommand(const char* command, const char* param)
{
	if(!stricmp("update", command))
	{
		PushData();
	}
	else if(!stricmp("objectivesmap_menu", command))
	{
		if(m_isShowingMap)
		{
			m_updatePadButtons = true;
			m_isShowingMap = false;
		}
	}
	else if(!stricmp("objectivesmap_map", command))
	{
		if(!m_isShowingMap)
		{
			m_updatePadButtons = true;
			m_isShowingMap = true;
		}
	}
}



bool CMenuObjectivesMap::OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent)
{
	const CGameActions& actions = g_pGame->Actions();

	bool bHandled = false;

	if ((action == actions.menu_map_zoomout) && !m_zoomedOut)
	{
		m_minimap.ZoomTo(1.0f);
		m_zoomedOut = true;
		bHandled = true;
	}
	else if ((action == actions.menu_map_zoomin) && m_zoomedOut)
	{
		m_minimap.ZoomTo();
		m_zoomedOut = false;
		bHandled = true;
	}
	return bHandled;
}


//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////


CMenuRadarMap::CMenuRadarMap()
: m_object(NULL)
, m_root(NULL)
, m_pointer(NULL)
, m_arrow(NULL)
, m_countdown(NULL)
, m_countdownTimer(0.0f)
, m_interactive(0)
, m_lastVisible(false)
, m_usingHudRadar(false)
, m_controlScheme(eControlScheme_NotSpecified)
, m_pointerMoveShouldPlay(0.0f)
, m_arrowMoveShouldPlay(0.0f)
{
	m_pointerMoveLoop.SetSignal("FrontEndMap_Move");
	m_arrowMoveLoop.SetSignal("FrontEndMap_Arrow");
}



CMenuRadarMap::~CMenuRadarMap()
{
}



void CMenuRadarMap::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		paramNode->getAttr("interactive", m_interactive);
	}
	m_minimap.LoadMap(false);
}



void CMenuRadarMap::Announce(IFlashPlayer* pPlayer)
{
	FE_FLASHVAROBJ_REG( pPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, m_object );

	if(m_interactive)
	{
		AnnounceText(pPlayer);

		SHUDEvent eventMapDeployment(eHUDEvent_OnMapDeploymentChanged);
		eventMapDeployment.AddData(SHUDEventData(true));
		CHUDEventDispatcher::CallEvent(eventMapDeployment);
	}

	bool visible = true;
	if (g_pGame->GetHUD()->GetCVars()->hud_radarTypeMP == (int) CHUD_Radar::eRT_Off)
	{
		visible = false;
	}
	m_object->SetVisible(visible);
	m_lastVisible = visible;

	pPlayer->Advance(0.0f);

	OnCommand("update", "");
}


void CMenuRadarMap::AnnounceText(IFlashPlayer* pPlayer)
{
	m_controlScheme = eControlScheme_NotSpecified; //Force it to update each time

	string tmp;
	for(int i = 0; i < k_hints; i++)
	{
		tmp.Format(FRONTEND_SUBSCREEN_PATH_NO_POSTFIX ".Hint%d", i + 1);
		m_hint[i].Announce( pPlayer, tmp.c_str());
	}

	//Advance needs to be done before finding this object (done in SControlHint.Announce)
	FE_FLASHVAROBJ_REG( pPlayer, "_root", m_root);

	FE_FLASHVAROBJ_REG( pPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX ".Pointer", m_pointer);
	FE_FLASHVAROBJ_REG( pPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX ".Arrow", m_arrow);
	FE_FLASHVAROBJ_REG( pPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX ".Countdown", m_countdown);

	const CPerkManager::SPerkVars* pPerkVars = CPerkManager::GetInstance()->GetVars();
	m_countdownTimer = pPerkVars->perk_MapDeployment_timer;

	UpdateControlScheme();
}

void CMenuRadarMap::UpdateControlScheme()
{
	CFlashFrontEnd* pFlashFrontEnd = g_pGame->GetFlashMenu();
	if (pFlashFrontEnd)
	{
		const EControlScheme curControlScheme = pFlashFrontEnd->GetCurControlScheme();
		if(curControlScheme != m_controlScheme)
		{
			SetControlScheme(pFlashFrontEnd, curControlScheme);
		}
	}
}


void CMenuRadarMap::SetControlScheme(CFlashFrontEnd* pFlashFrontEnd, const EControlScheme controlScheme)
{
	IFlashPlayer* pFlashPlayer = pFlashFrontEnd->GetFlash();
	const bool KeyboardAndMouse = controlScheme == eControlScheme_Keyboard || controlScheme == eControlScheme_KeyboardMouse;

	CPlayer* pClientPlayer = (CPlayer*) gEnv->pGame->GetIGameFramework()->GetClientActor();
	if(pClientPlayer)
	{
		if(pClientPlayer->IsPerkActive(ePerk_MicrowaveBeam))
		{
			EPerks activeTeamPerk = ePerk_MicrowaveBeam;

			if(KeyboardAndMouse)
			{
				m_hint[0].SetVisible(false);
				m_hint[1].SetVisible(false);
				m_hint[2].SetVisible(false);
			}
			else
			{
				m_hint[0].Setup("@ui_prompt_map_location", "xi_movex", "crysis2_common");
				m_hint[1].Setup("@ui_prompt_map_direction", "xi_rotateyaw", "crysis2_common");
				m_hint[2].Setup("@ui_prompt_map_deploy", "hud_mouseclick", "crysis2_common");
			}

			//Hide hints for suit dist
			m_hint[3].SetVisible(false);
			m_hint[4].SetVisible(false);

			pFlashPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("setArrowVisible"), true);

			const SPerkData * data = CPerkManager::GetInstance()->GetPerkData(activeTeamPerk);
			m_root->SetMember("Title", SFlashVarValue(data->GetShowOnScreenName().c_str()));

			const CPerkManager::SPerkVars* pPerkVars = CPerkManager::GetInstance()->GetVars();
			const float scale = CMicrowaveBeamPerk::kMicrowaveBeam_flashIconScale * GetIconScale();
			SFlashDisplayInfo info;
			info.SetScale(scale, scale);
			m_pointer->SetDisplayInfo(info);
			m_arrow->SetDisplayInfo(info);			
		}
	}

	int iControl = (int) controlScheme;
	pFlashPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("setControlScheme"), iControl);

	m_controlScheme = controlScheme;
}

const float CMenuRadarMap::GetIconScale() const
{
	float deltaX = m_minimap.GetEnd().x - m_minimap.GetStart().x;
	const float deploymentIconScale = g_pGame->GetHUD()->GetCVars()->hud_perk_deploymentIconScale;
	return deploymentIconScale/deltaX;
}

void CMenuRadarMap::Close()
{
	if(m_interactive)
	{
		SHUDEvent eventMapDeployment(eHUDEvent_OnMapDeploymentChanged);
		eventMapDeployment.AddData(SHUDEventData(false));
		CHUDEventDispatcher::CallEvent(eventMapDeployment);
	}

	for(int i = 0; i < k_hints; i++)
	{
		m_hint[i].Close();
	}
	CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_ClearRadarData));
	CMenuObject::Close();
	FE_FLASHOBJ_SAFERELEASE(m_object);
	FE_FLASHOBJ_SAFERELEASE(m_root);
	FE_FLASHOBJ_SAFERELEASE(m_pointer);
	FE_FLASHOBJ_SAFERELEASE(m_arrow);
	FE_FLASHOBJ_SAFERELEASE(m_countdown);

	if(m_usingHudRadar) // free allocated radar icons if using the hud code.
	{
		const char* pPath = FRONTEND_SUBSCREEN_PATH_NO_POSTFIX ".MapExternal";
		CFlashFrontEnd* pFrontend = g_pGame->GetFlashMenu();
		SHUDEvent toggleMap(eHUDEvent_ToggleMap);
		toggleMap.AddData(SHUDEventData(false));
		toggleMap.AddData(SHUDEventData((void*)pFrontend?pFrontend->GetFlash():NULL));
		toggleMap.AddData(SHUDEventData((void*)pPath));
		toggleMap.AddData(SHUDEventData((void*)NULL));
		CHUDEventDispatcher::CallEvent(toggleMap);

		m_usingHudRadar = false;
	}

	//m_pointerMoveLoop.Stop();
	//m_arrowMoveLoop.Stop();
}

void CMenuRadarMap::Update(float frameTime)
{
	if( CHUD* pHud = g_pGame->GetHUD() )
	{
		bool visible = true;
		CHUD_Radar::ERadarType radarType = (CHUD_Radar::ERadarType)pHud->GetCVars()->hud_radarTypeMP;
		if( radarType == (int) CHUD_Radar::eRT_Off && !m_interactive)
		{
			visible = false;
		}

		if( visible != m_lastVisible )
		{
			m_object->SetVisible(visible);
			m_lastVisible = visible;
		}


		if( CHUDObjectManager* pHudObjectMan = pHud->GetObjectManager() )
		{
			if( IHUDObject* pRadar = pHudObjectMan->FindObjectByName( "RadarMenu" ) )
			{
				pRadar->Update(frameTime);
			}
		}
	}

	if(m_interactive)
	{
		if(m_countdownTimer == CPerkManager::GetInstance()->GetVars()->perk_MapDeployment_timer)
		{
			g_pGame->GetFlashMenu()->GetControllerMouseInput()->SendMouseEvent(SFlashCursorEvent::eCursorMoved);
		}

		m_countdownTimer -= frameTime;

		CryFixedStringT<8> countdownTime;
		countdownTime.Format("%.0f", max(m_countdownTimer, 0.0f));
		m_countdown->SetText(CHUDUtils::LocalizeString("@ui_map_deployment_countdown", countdownTime.c_str()));

		IActor* pClientActor = gEnv->pGame->GetIGameFramework()->GetClientActor();
		if(m_countdownTimer < 0.0f || (pClientActor != NULL && pClientActor->IsDead()))
		{
			m_object->Invoke0("forceDeploy");
		}

		UpdateMoveSound(m_pointerMoveLoop, m_pointerMoveShouldPlay, frameTime);
		UpdateMoveSound(m_arrowMoveLoop, m_arrowMoveShouldPlay, frameTime);

		UpdateControlScheme();
	}
}


void CMenuRadarMap::UpdateMoveSound(CAudioSignalPlayer &moveLoop, float &playTimer, const float frameTime)
{
	if(playTimer > 0.0f)
	{
		playTimer -= frameTime;
		/*if(!moveLoop.IsPlaying())
		{
			moveLoop.Play();
		}*/
	}
	/*else if(moveLoop.IsPlaying())
	{
		moveLoop.Stop();
	}*/
}

void CMenuRadarMap::OnCommand(const char* command, const char* param)
{
	const float k_loopPlayTime = 0.1f;
	if(strcmpi(command, "mapPointerMove") == 0)
	{
		m_pointerMoveShouldPlay = k_loopPlayTime;
	}
	else if(strcmpi(command, "mapArrowMove") == 0)
	{
		m_arrowMoveShouldPlay = k_loopPlayTime;
	}
	else if(strcmpi(command, "locationMap") == 0)
	{
		if (m_interactive)
		{
			int curPos= 0;
			string strParam(param);
			string x = strParam.Tokenize(",",curPos);
			string y = strParam.Tokenize(",",curPos);
			string dir = strParam.Tokenize(",",curPos);

			Vec2 inPos;
			inPos.x = (float) atof(x);
			inPos.y = (float) atof(y);

			SDeploymentFromMap deployment;
			m_minimap.ConvertFromRelativePosition(inPos, deployment.m_pos);

			float rad = DEG2RAD((float) atof(dir) + 90.f);
			deployment.m_dir.x = sin_tpl(rad);
			deployment.m_dir.y = cos_tpl(rad);
			deployment.m_dir.Normalize();

			CPlayer* pClientPlayer = (CPlayer*) gEnv->pGame->GetIGameFramework()->GetClientActor();
			pClientPlayer->SendPerkEvent(EPE_DeploymentFromMap, &deployment);

			CAudioSignalPlayer::JustPlay("FrontEndMap_Confirm", ZERO);
		}
	}
	else if(strcmpi(command, "closeMap") == 0)
	{
		if (m_interactive)
		{
			CFlashFrontEnd* pFrontend = g_pGame->GetFlashMenu();
			pFrontend->Schedule(eSchedule_Clear);
		}
	}
	else if(strcmpi(command, "interactiveArea") == 0)
	{
		if (m_interactive)
		{
			int curPos= 0;
			string strParam(param);
			int x = atoi(strParam.Tokenize(",",curPos).c_str());
			int y = atoi(strParam.Tokenize(",",curPos).c_str());
			int w = atoi(strParam.Tokenize(",",curPos).c_str());
			int h = atoi(strParam.Tokenize(",",curPos).c_str());
			
			float ratio = (float) gEnv->pRenderer->GetWidth() / 1280.0f;

			x = (int) (x * ratio);
			w = (int) (w * ratio);

			y = (int) (y * ratio);
			h = (int) (h * ratio);

			CFlashFrontEnd* pFrontend = g_pGame->GetFlashMenu();
			pFrontend->GetControllerMouseInput()->Activate(x, y, w, h);

			CPlayer* pClientPlayer = (CPlayer*) gEnv->pGame->GetIGameFramework()->GetClientActor();
			if(pClientPlayer != NULL && pClientPlayer->IsPerkActive(ePerk_MicrowaveBeam))
			{
				m_object->Invoke1("setArrowRotation", -90);
			}
		}
	}
	else if(strcmpi(command, "update") == 0)
	{
		if(m_minimap.IsValid())
		{
			SFlashVarValue args[2] = {m_minimap.GetPath(), RAD2DEG(m_minimap.GetFakeRotation())};
			m_object->Invoke("setMapBackground", args, 2);
		}

		if(m_interactive && m_minimap.IsValid())
		{
			m_object->Invoke0("interactive");
		}

		const char* pPath = FRONTEND_SUBSCREEN_PATH_NO_POSTFIX ".MapExternal";
		CFlashFrontEnd* pFrontend = g_pGame->GetFlashMenu();

		if( !m_usingHudRadar )
		{
			SHUDEvent toggleMap(eHUDEvent_ToggleMap);
			toggleMap.AddData(SHUDEventData(true));
			toggleMap.AddData(SHUDEventData((void*)pFrontend->GetFlash()));
			toggleMap.AddData(SHUDEventData((void*)pPath));
			toggleMap.AddData(SHUDEventData((void*)&m_minimap));
			CHUDEventDispatcher::CallEvent(toggleMap);

			m_usingHudRadar = true;
		}

		CPlayer* pClientPlayer = (CPlayer*) gEnv->pGame->GetIGameFramework()->GetClientActor();
		if(pClientPlayer != NULL && !pClientPlayer->IsPerkActive(ePerk_MicrowaveBeam))
		{
			pFrontend->GetFlash()->SetVariable(FRONTEND_SUBSCREEN_PATH_NO_POSTFIX ".Arrow._visible", SFlashVarValue(false));
		}	
	}
}

//////////////////////////////////////////////////////////////////////////


void CMenuRadarMap::SControlHint::Announce(IFlashPlayer* pPlayer, const char* path)
{
	string tmp;
	tmp.Format("%s.Button", path);
	m_button.SetAsset(pPlayer, tmp.c_str());

	tmp.Format("%s.TextLeft", path);
	FE_FLASHVAROBJ_REG( pPlayer, tmp.c_str(), m_leftText);

	tmp.Format("%s.TextRight", path);
	FE_FLASHVAROBJ_REG( pPlayer, tmp.c_str(), m_rightText);
}

void CMenuRadarMap::SControlHint::Setup(const char* prompt, const char* action, const char* actionMap)
{
	CryFixedWStringT<64> localPrompt = CHUDUtils::LocalizeStringW(prompt);
	size_t pos = localPrompt.find('%');
	CRY_ASSERT(pos != -1);
	if(pos != -1)
	{
		m_leftText->SetText(localPrompt.substr(0, pos).c_str());
		m_rightText->SetText(localPrompt.substr(pos + 2, localPrompt.length() - (pos + 2)).c_str());
		m_button.SetActionButton(action, actionMap);
	}

	SetVisible(true);
}

void CMenuRadarMap::SControlHint::Close()
{
	FE_FLASHOBJ_SAFERELEASE(m_leftText);
	FE_FLASHOBJ_SAFERELEASE(m_rightText);
	m_button.ClearAsset();
}

void CMenuRadarMap::SControlHint::SetVisible(const bool visible)
{
	m_leftText->SetVisible(visible);
	m_rightText->SetVisible(visible);
	m_button.SetVisible(visible);
}
