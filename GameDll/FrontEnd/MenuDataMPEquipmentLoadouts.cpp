#include "StdAfx.h"

#include "FrontEnd/MenuDataMPEquipmentLoadouts.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/Multiplayer/MPMenuHub.h"
#include "FrontEnd/Menu3dModels/MenuRender3DModelMgr.h"
#include "FrontEnd/ProfileOptions.h"
#include "HUD/HUDUtils.h"
#include "ItemSharedParams.h"
#include "WeaponSystem.h"
#include "GameParameters.h"
#include "IFlashPlayer.h"
#include "PersistantStats.h"
#include "SkillAssessments.h"
#include "GameRulesModules/IGameRulesSpawningModule.h"
#include "GameRulesModules/IGameRulesRoundsModule.h"
#include "GameRulesModules/IGameRulesStateModule.h"
#include "WeaponSharedParams.h"
#include "Player.h"

//////////////////////////////////////////////////////////////////////////

#define EQUIP_CUSTOMISE_PERK_LOADOUTPRO "HeavyArms"		// Name of the perk that allows 2 primary weapons
#define EQUIP_CUSTOMISE_PERK_AUTOARMOUR "AutoArmour"
#define EQUIP_CUSTOMISE_SUBCATEGORY_SECONDARY 0				// SubCategory for secondary weapons
#define EQUIP_CUSTOMISE_INVALID_SUBCATEGORY -1

#define IRONSIGHT_LOADOUT_MODEL "Objects/weapons/attachments/iron_sight_loadout/ironsight_generic_fp.cgf"
#define MATCHBARREL_LOADOUT_MODEL "Objects/multiplayer/weapons/attachments/match_barrel/match_barrel.cgf"
#define EXTENDEDCLIP_LOADOUT_MODEL "Objects/weapons/us/scar_v2/scar_v2_magazine_tp.cgf"

#define EQUIP_SELECT_TEXTURE_POSITIONS_MARINE 1
#define EQUIP_SELECT_TEXTURE_POSITIONS_HUNTER 10

#define	NUM_FRAMES_VISIBILITY_DELAY 2;

//////////////////////////////////////////////////////////////////////////

static
const SAmmoParams * GetArrowAmmoParams( const CWeaponSharedParams * pWeaponSharedParams, const CEquipmentLoadout::SEquipmentItem* pAttachment )
{
	const SAmmoParams * pAmmoParams = NULL;
	if (pWeaponSharedParams)
	{
		const int firemodeCount = pWeaponSharedParams->firemodeParams.size();
		for(int firemodeIdx = 0; firemodeIdx < firemodeCount; ++firemodeIdx)
		{
			const SParentFireModeParams& firemodeParams = pWeaponSharedParams->firemodeParams[firemodeIdx];
			const int accessoryParamsCount = firemodeParams.accessoryChangedParams.size();
			for(int accessoryParamsIdx = 0; accessoryParamsIdx < accessoryParamsCount; ++accessoryParamsIdx)
			{
				const SAccessoryFireModeParams& accessParams = firemodeParams.accessoryChangedParams[accessoryParamsIdx];
				if(strcmpi(accessParams.pAccessories[0]->GetName(), pAttachment->m_name.c_str()) == 0)
				{
					const IEntityClass* pClass = accessParams.pAlteredParams->fireparams.ammo_type_class;
					if(pClass)
					{
						if(pAmmoParams = g_pGame->GetWeaponSystem()->GetAmmoParams(pClass))
						{
							break;
						}
					}
				} 
			}
	
			if(pAmmoParams)
			{
				break;
			}
		}
	}
	
	return pAmmoParams;
}

//////////////////////////////////////////////////////////////////////////

/*static*/ TKeyValuePair<CMenuMPEquipmentSelect::EModelIndexType,const char*> CMenuMPEquipmentSelect::s_modelSlotNames[] = {
	{	CMenuMPEquipmentSelect::eMID_Character,																"character"	},
	{	CMenuMPEquipmentSelect::eMID_Character_PrimaryWeapon,									"character_primary"	},
	{	CMenuMPEquipmentSelect::eMID_Character_PrimaryWeapon_Attachment0,			"character_primary_attachment0"	},
	{	CMenuMPEquipmentSelect::eMID_Character_PrimaryWeapon_Attachment1,			"character_primary_attachment1"	},
	{	CMenuMPEquipmentSelect::eMID_Character_PrimaryWeapon_Attachment2,			"character_primary_attachment2"	},
	{	CMenuMPEquipmentSelect::eMID_Character_SecondaryWeapon,								"character_secondary"	},
	{	CMenuMPEquipmentSelect::eMID_Character_SecondaryWeapon_Attachment0,		"character_secondary_attachment0"	},
	{	CMenuMPEquipmentSelect::eMID_Character_SecondaryWeapon_Attachment1,		"character_secondary_attachment1"	},
	{	CMenuMPEquipmentSelect::eMID_Character_SecondaryWeapon_Attachment2,		"character_secondary_attachment2"	},
	{	CMenuMPEquipmentSelect::eMID_Character_ExplosiveWeapon,								"character_explosive"	},
	{	CMenuMPEquipmentSelect::eMID_PrimaryWeapon,														"primary"	},
	{	CMenuMPEquipmentSelect::eMID_PrimaryWeapon_Attachment0,								"primary_attachment0"	},
	{	CMenuMPEquipmentSelect::eMID_PrimaryWeapon_Attachment1,								"primary_attachment1"	},
	{	CMenuMPEquipmentSelect::eMID_PrimaryWeapon_Attachment2,								"primary_attachment2"	},
	{	CMenuMPEquipmentSelect::eMID_SecondaryWeapon,													"secondary"	},
	{	CMenuMPEquipmentSelect::eMID_SecondaryWeapon_Attachment0,							"secondary_attachment0"	},
	{	CMenuMPEquipmentSelect::eMID_SecondaryWeapon_Attachment1,							"secondary_attachment1"	},
	{	CMenuMPEquipmentSelect::eMID_SecondaryWeapon_Attachment2,							"secondary_attachment2"	},
	{	CMenuMPEquipmentSelect::eMID_ExplosiveWeapon,													"explosive"	},
	{	CMenuMPEquipmentSelect::eMID_HunterBow,																"hunter_bow"	}
};

CMenuMPEquipmentSelect::CMenuMPEquipmentSelect()
	: m_pFlashPlayer(NULL)
	, m_pRoot(NULL)
	, m_pSpawnStatusMessage(NULL)
	, m_pContents(NULL)
	,	m_pPackName(NULL)
	, m_pPackDescription(NULL)
	, m_pSpinner(NULL)
	, m_bInitModelTextures(false)
	, m_bCustomising(false)
	, m_delay(-1)
	, m_bShowingSpinner(false)
{
	memset(m_3dModelIds, CMenuRender3DModelMgr::kAddedModelIndex_Invalid, sizeof(m_3dModelIds));
}

CMenuMPEquipmentSelect::~CMenuMPEquipmentSelect()
{
}

void CMenuMPEquipmentSelect::Announce(IFlashPlayer* pPlayer)
{
	//pPlayer->Advance(0.f); // Advance to make sure subscreen has loaded

	FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, m_pRoot);
	FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("SpawnStatusMessage"), m_pSpawnStatusMessage);
	FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents"), m_pContents);
	FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("Spinner"), m_pSpinner);

	m_pRoot->SetVisible(false);
	m_delay = NUM_FRAMES_VISIBILITY_DELAY;

	bool isHunter = false;
	CryFixedStringT<32> modulesLabel = "@ui_loadouts_modules";
	if (CEquipmentLoadout *pEquipmentLoadouts = g_pGame->GetEquipmentLoadout())
	{
		pEquipmentLoadouts->RandomChoiceModel();

		const CEquipmentLoadout::EEquipmentPackageGroup packageGroup = pEquipmentLoadouts->GetPackageGroup();
		if(packageGroup == CEquipmentLoadout::Hunter)
		{
			m_pContents->GotoAndStop("Hunter");
			isHunter = true;
		}
		else
		{
			m_pContents->GotoAndStop("Nanosuit");

			if (packageGroup == CEquipmentLoadout::Soldier)
			{
				modulesLabel = "@ui_loadouts_equipment";
			}
		}
	}

	IFlashVariableObject * pModules = NULL;
	FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.Modules"), pModules);
	pModules->SetText(modulesLabel.c_str());
	FE_FLASHOBJ_SAFERELEASE(pModules);

	FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.PackName"), m_pPackName);
	FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.PackDescription"), m_pPackDescription);

	const bool bCanCustomise = (g_pGame->GetFlashMenu()->IsGameActive()==false);
	m_pRoot->SetMember("m_bCanCustomise", bCanCustomise);
	m_bCustomising = bCanCustomise;

	if (bCanCustomise)
	{
		IFlashVariableObject *pSelectBtn = NULL;
		FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("PCButtons.PCSelectBtn"), pSelectBtn);
		pSelectBtn->SetVisible(false);
		FE_FLASHOBJ_SAFERELEASE(pSelectBtn);

		IFlashVariableObject *pRenameBtn = NULL;
		FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("PCButtons.RenameBtn"), pRenameBtn);
		pRenameBtn->SetVisible(true);
		FE_FLASHOBJ_SAFERELEASE(pRenameBtn);


		CFlashFrontEnd * pFFE = g_pGame->GetFlashMenu();
		if (pFFE)
		{
			CPadButtonsDisplay * pPadButtonsDisplay = pFFE->GetPadButtonDisplay();
			if (pPadButtonsDisplay)
			{
				pPadButtonsDisplay->AddTemporaryButton("x", "@menu_nav_caption_rename_class", true);
			}
		}
	}

	m_pSpawnStatusMessage->SetText("");
	m_pPackName->SetText("");
	m_pPackDescription->SetText("");

	m_primaryWeaponFlash.InitFlashObjects(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.PrimaryWeapon.GroupContents"), true, CEquipmentLoadout::eELUIC_PrimaryWeapon);
	if(!isHunter)
	{
		m_explosiveWeaponFlash.InitFlashObjects(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ExplosiveWeapon.GroupContents"), false, CEquipmentLoadout::eELUIC_ExplosiveWeapon);
		m_secondaryWeaponFlash.InitFlashObjects(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.SecondaryWeapon.GroupContents"), true, CEquipmentLoadout::eELUIC_SecondaryWeapon);
	}
	else
	{
		m_bowAccessoryFlash.InitFlashObjects(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.AttachmentWeapon.GroupContents"));
	}

	m_perk1Flash.InitFlashObjects(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.Perk0.GroupContents"), CEquipmentLoadout::eELUIC_PerkArmor);
	m_perk2Flash.InitFlashObjects(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.Perk1.GroupContents"), CEquipmentLoadout::eELUIC_PerkStealth);
	m_perk3Flash.InitFlashObjects(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.Perk2.GroupContents"), CEquipmentLoadout::eELUIC_PerkPower);

	m_pFlashPlayer = pPlayer;

	m_bInitModelTextures = true;

	if (CMenuRender3DModelMgr *pModelMgr = CMenuRender3DModelMgr::GetInstance())
	{
		CMenuRender3DModelMgr::TAddedModelIndex modelIndex;
		for (int i=0; i<eMID_Num; ++i)
		{
			modelIndex = CMenuRender3DModelMgr::kAddedModelIndex_Invalid;

			const char* pSlotName = VALUE_BY_KEY(i, s_modelSlotNames);

			const bool bFound = pModelMgr->GetModelIndexFromName(pSlotName, modelIndex);
			if (bFound)
			{
				m_3dModelIds[i] = modelIndex;
			}
			else
			{
				GameWarning("Failed to find loadout 3d model slot '%s'", pSlotName);
			}
		}

		// Set primary weapon model slots
		m_primaryWeaponFlash.m_modelSlotCharacter = m_3dModelIds[eMID_Character];
		m_primaryWeaponFlash.m_modelSlotWeapon = m_3dModelIds[!isHunter ? eMID_PrimaryWeapon : eMID_HunterBow];
		m_primaryWeaponFlash.m_modelSlotCharacterWeapon = m_3dModelIds[eMID_Character_PrimaryWeapon];

#if (EQUIPMENT_LOADOUT_NUM_ATTACHMENTS>=3)
		m_primaryWeaponFlash.m_modelSlotWeaponAttachments[0] = m_3dModelIds[eMID_PrimaryWeapon_Attachment0];
		m_primaryWeaponFlash.m_modelSlotCharacterWeaponAttachments[0] = m_3dModelIds[eMID_Character_PrimaryWeapon_Attachment0];
		m_secondaryWeaponFlash.m_modelSlotWeaponAttachments[0] = m_3dModelIds[eMID_SecondaryWeapon_Attachment0];
		m_secondaryWeaponFlash.m_modelSlotCharacterWeaponAttachments[0] = m_3dModelIds[eMID_Character_SecondaryWeapon_Attachment0];
		m_primaryWeaponFlash.m_modelSlotWeaponAttachments[1] = m_3dModelIds[eMID_PrimaryWeapon_Attachment1];
		m_primaryWeaponFlash.m_modelSlotCharacterWeaponAttachments[1] = m_3dModelIds[eMID_Character_PrimaryWeapon_Attachment1];
		m_secondaryWeaponFlash.m_modelSlotWeaponAttachments[1] = m_3dModelIds[eMID_SecondaryWeapon_Attachment1];
		m_secondaryWeaponFlash.m_modelSlotCharacterWeaponAttachments[1] = m_3dModelIds[eMID_Character_SecondaryWeapon_Attachment1];
		m_primaryWeaponFlash.m_modelSlotWeaponAttachments[2] = m_3dModelIds[eMID_PrimaryWeapon_Attachment2];
		m_primaryWeaponFlash.m_modelSlotCharacterWeaponAttachments[2] = m_3dModelIds[eMID_Character_PrimaryWeapon_Attachment2];
		m_secondaryWeaponFlash.m_modelSlotWeaponAttachments[2] = m_3dModelIds[eMID_SecondaryWeapon_Attachment2];
		m_secondaryWeaponFlash.m_modelSlotCharacterWeaponAttachments[2] = m_3dModelIds[eMID_Character_SecondaryWeapon_Attachment2];
#endif

		m_secondaryWeaponFlash.m_modelSlotCharacter = m_3dModelIds[eMID_Character];
		m_secondaryWeaponFlash.m_modelSlotWeapon = m_3dModelIds[eMID_SecondaryWeapon];
		m_secondaryWeaponFlash.m_modelSlotCharacterWeapon = m_3dModelIds[eMID_Character_SecondaryWeapon];

		m_explosiveWeaponFlash.m_modelSlotCharacter = m_3dModelIds[eMID_Character];
		m_explosiveWeaponFlash.m_modelSlotWeapon = m_3dModelIds[eMID_ExplosiveWeapon];
		m_explosiveWeaponFlash.m_modelSlotCharacterWeapon = m_3dModelIds[eMID_Character_ExplosiveWeapon];

		m_bowAccessoryFlash.m_modelSlotBowAccessory = m_3dModelIds[eMID_ExplosiveWeapon];
	}
}

void CMenuMPEquipmentSelect::Close()
{
	m_pRoot->Invoke0("Close");

	FE_FLASHOBJ_SAFERELEASE(m_pRoot);
	
	FE_FLASHOBJ_SAFERELEASE(m_pSpawnStatusMessage);
	FE_FLASHOBJ_SAFERELEASE(m_pContents);
	FE_FLASHOBJ_SAFERELEASE(m_pPackName);
	FE_FLASHOBJ_SAFERELEASE(m_pPackDescription);
	FE_FLASHOBJ_SAFERELEASE(m_pSpinner);

	m_primaryWeaponFlash.ReleaseFlashObjects();
	m_secondaryWeaponFlash.ReleaseFlashObjects();
	m_explosiveWeaponFlash.ReleaseFlashObjects();
	m_perk1Flash.ReleaseFlashObjects();
	m_perk2Flash.ReleaseFlashObjects();
	m_perk3Flash.ReleaseFlashObjects();
	m_bowAccessoryFlash.ReleaseFlashObjects();
}

void CMenuMPEquipmentSelect::Update(float frameTime)
{
	if (m_delay == 0)
	{
		m_pRoot->SetVisible(true);
		m_delay = -1;
	}

	if (m_delay>0)
	{
		m_pFlashPlayer->Advance(0.f);
		--m_delay;
	}

	if (m_bInitModelTextures)
	{
		if (CMenuRender3DModelMgr *pModelMgr = CMenuRender3DModelMgr::GetInstance())
		{
			// Only inits once the model mgr has been created
			m_pFlashPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("Load3DModelTextures"), SFlashVarValue("img://$BackBuffer"));
			m_pFlashPlayer->Advance(0.f); // Advance to load the textures
			bool isHunter = m_bowAccessoryFlash.m_pRoot != NULL;
			m_pFlashPlayer->Invoke1(FRONTEND_SUBSCREEN_PATH_SET("SetTexturePositions"), !isHunter ? EQUIP_SELECT_TEXTURE_POSITIONS_MARINE : EQUIP_SELECT_TEXTURE_POSITIONS_HUNTER);
			
			UpdateDisplay();

			m_bInitModelTextures = false;
		}
	}

	if (CMenuRender3DModelMgr *pModelMgr = CMenuRender3DModelMgr::GetInstance())
	{
		bool bCharModelStreaming = !pModelMgr->IsModelStreamed(m_3dModelIds[eMID_Character]);
		if (m_bShowingSpinner != bCharModelStreaming)
		{
			m_bShowingSpinner = bCharModelStreaming;
			m_pSpinner->SetVisible(m_bShowingSpinner);
		}
	}

	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	const bool bIsGameActive = pFlashMenu->IsGameActive();
	if (bIsGameActive)
	{
		UpdateSpawnStatusMessage();
	}
}


void CMenuMPEquipmentSelect::UpdateDisplay()
{
	if (CEquipmentLoadout *pEquipmentLoadouts = g_pGame->GetEquipmentLoadout())
	{
		pEquipmentLoadouts->SelectProfileLoadout();

		const int currentIndex = m_bCustomising ? pEquipmentLoadouts->GetCurrentHighlightPackageIndex() : pEquipmentLoadouts->GetCurrentSelectedPackageIndex();
		m_pRoot->SetMember("m_currentPackage", currentIndex);

		UpdatePackages();
		UpdateSpawnStatusMessage();

		bool bShowBack = true;
		if (CMPMenuHub *pMPHub = CMPMenuHub::GetMPMenuHub())
		{
			bShowBack = pMPHub->ShouldShowBackOnEquipmentScreen();
		}

		CFlashFrontEnd* pFlashMenu = g_pGame->GetFlashMenu();
		if (bShowBack)
		{
			m_pFlashPlayer->Invoke0("addBackButton");
			if (pFlashMenu)
			{
				const EControlScheme controlScheme = pFlashMenu->GetCurControlScheme();
				m_pFlashPlayer->SetVariable("Root.PCButtonContainer.PCBackBtn._visible", (controlScheme==eControlScheme_KeyboardMouse || controlScheme==eControlScheme_Keyboard));
			}
		}
		else if(pFlashMenu)
		{
			pFlashMenu->SetBlockClose(true);
		}
	}
}

void CMenuMPEquipmentSelect::UpdatePackages()
{
	if (CEquipmentLoadout *pEquipmentLoadouts = g_pGame->GetEquipmentLoadout())
	{
		const CEquipmentLoadout::SPackageGroup& group = pEquipmentLoadouts->GetCurrentPackageGroup();

		IFlashVariableObject *pAllPackagesArray = NULL;
		FE_FLASHVAROBJ_REG( m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("m_allPackages"), pAllPackagesArray );
		pAllPackagesArray->ClearElements();

		const bool bGameActive = g_pGame->GetFlashMenu()->IsGameActive();
		const bool bAllowCustomLoadouts = ( (m_bCustomising || bGameActive) && (g_pGameCVars->g_allowCustomLoadouts != 0));

		const int numPacks = (int)group.m_packages.size();
		for(int j=0; j<numPacks; ++j)
		{
			const CEquipmentLoadout::SEquipmentPackage& pack = group.m_packages[j];

			const bool bCustomClass = ((pack.m_flags&CEquipmentLoadout::ELOF_CAN_BE_CUSTOMIZED)!=0);

			if (!bAllowCustomLoadouts && bCustomClass)
			{
				// Don't show custom classes if disabled
				continue;
			}
			else if (m_bCustomising && !bCustomClass)
			{
				// If customising and it's not a custom class, don't show
				continue;
			}

			const char* forcedLoadoutPackage = g_pGameCVars->g_forceLoadoutPackage->GetString();
			if(strlen(forcedLoadoutPackage) > 0 && strcmpi(forcedLoadoutPackage, pack.m_name) != 0)
			{
				continue;
			}

			bool bLocked = false;

			SPPHaveUnlockedQuery results;
			EUnlockType type = bCustomClass ? eUT_CreateCustomClass : eUT_Loadout;
			CryFixedStringT<128> unlockName;
			const char *pCurrentPackageName = pEquipmentLoadouts->GetCurrentPackageGroupName();
			unlockName.Format("%s_%s", pCurrentPackageName, pack.m_name.c_str());
			bLocked = pEquipmentLoadouts->IsLocked(type, unlockName.c_str(), results);

			if (bLocked)
			{
				// Don't show locked loadouts
				continue;
			}

			string displayNameSmall = pack.m_displayName.c_str();
			pack.GetDisplayString(displayNameSmall, "_small");

			IFlashVariableObject *pNewObject = NULL;
			if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
			{
				pNewObject->SetMember("m_id", j);
				pNewObject->SetMember("m_name", pack.m_displayName.c_str());
				pNewObject->SetMember("m_nameSmall", displayNameSmall.c_str());
				pNewObject->SetMember("m_icon", (pack.m_bUseIcon ? pack.m_name.c_str() : ""));

				pAllPackagesArray->PushBack(pNewObject);
				SAFE_RELEASE( pNewObject );
			}
		}
		m_pFlashPlayer->Invoke0(FRONTEND_SUBSCREEN_PATH_SET("UpdatePackages"));
		FE_FLASHOBJ_SAFERELEASE( pAllPackagesArray );
	}
}

void CMenuMPEquipmentSelect::UpdatePackageDisplay(const int index)
{
	if (CEquipmentLoadout *pEquipmentLoadouts = g_pGame->GetEquipmentLoadout())
	{
		const CEquipmentLoadout::SEquipmentPackage* pPackage = pEquipmentLoadouts->GetPackageFromId(index);
		if (pPackage)
		{
			const bool isHunter = pPackage->m_nanosuitType == eNanoSuitType_Hunter;
			// Name
			m_pPackName->SetText(pPackage->m_displayName.c_str());

			// Description
			m_pPackDescription->SetText(pPackage->m_displayDescription.c_str());

			// Character
			if (CMenuRender3DModelMgr *pModelMgr = CMenuRender3DModelMgr::GetInstance())
			{
				const char* usePlayerModelName = pEquipmentLoadouts->GetPlayerModel(index);
				if (m_3dModelIds[eMID_Character] != CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
				{
					pModelMgr->UpdateModel(m_3dModelIds[eMID_Character], usePlayerModelName, NULL);
				}
			}

			// Primary Weapon
			m_primaryWeaponFlash.SetWeaponDisplay(pPackage, CEquipmentLoadout::eELC_WEAPON, 0, eAP_Weapon);

			if(!isHunter)
			{
				// Secondary Weapon
				m_secondaryWeaponFlash.SetWeaponDisplay(pPackage, CEquipmentLoadout::eELC_WEAPON, 1, eAP_Holster1);

				// Explosive Weapon
				m_explosiveWeaponFlash.SetWeaponDisplay(pPackage, CEquipmentLoadout::eELC_EXPLOSIVE, 0, eAP_Holster2);
			}
			else
			{
				// Hunter Bow
				m_bowAccessoryFlash.SetAccessoryDisplay(pPackage);
			}

			// Perks
			m_perk1Flash.SetPerkDisplay(pPackage, 0);
			m_perk2Flash.SetPerkDisplay(pPackage, 1);
			m_perk3Flash.SetPerkDisplay(pPackage, 2);
		}
	}
}

void CMenuMPEquipmentSelect::UpdateSpawnStatusMessage()
{
	CGameRules *pGameRules = g_pGame->GetGameRules();
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	if (pFlashMenu != NULL && pFlashMenu->IsGameActive() && pGameRules != NULL)
	{
		IGameRulesStateModule *pStateModule = pGameRules->GetStateModule();
		if (pStateModule)
		{
			if (pStateModule->GetGameState() == IGameRulesStateModule::EGRS_PreGame)
			{
				float timeTillStart = pGameRules->GetRemainingStartTimer() + 0.5f;
				timeTillStart = CLAMP(timeTillStart, 0.f, 50.f);
				char arg[16] = {0};
				cry_sprintf(arg, 16, "%.0f", timeTillStart);

				if (pStateModule->IsInCountdown())
				{
					IGameRulesRoundsModule *pRoundsModule = pGameRules->GetRoundsModule();
					if (pRoundsModule)
					{
						// Show round 1 starting message
						const char *pMessage = CHUDUtils::LocalizeString("@ui_loadout_round_starting", "1", arg);
						m_pSpawnStatusMessage->SetText(pMessage);
						return;
					}
					else
					{
						// Show match starting message
						const char *pMessage = CHUDUtils::LocalizeString("@ui_loadout_match_starting", arg);
						m_pSpawnStatusMessage->SetText(pMessage);
						return;
					}
				}
				else
				{
					// Show waiting for players message
					const char *pMessage = CHUDUtils::LocalizeString("@ui_menu_gamelobby_waiting_for_players");
					m_pSpawnStatusMessage->SetText(pMessage);
					return;
				}
			}
			else if (pStateModule->GetGameState() == IGameRulesStateModule::EGRS_InGame)
			{
				IGameRulesRoundsModule *pRoundsModule = pGameRules->GetRoundsModule();
				if (pRoundsModule != NULL && pRoundsModule->IsRestarting())
				{
					// Show round x starting message
					const int roundNumber = pRoundsModule->GetRoundNumber() + 2;		// Add 2 since the round number won't have increased yet and starts from 0 not 1
					float timeTillRestart = pRoundsModule->GetTimeTillRoundStart() + 0.5f;
					timeTillRestart = CLAMP(timeTillRestart, 0.f, 50.f);
					char arg[16] = {0};
					cry_sprintf(arg, 16, "%d", roundNumber);
					char arg2[16] = {0};
					cry_sprintf(arg2, 16, "%.0f", timeTillRestart);
					const char *pMessage = CHUDUtils::LocalizeString("@ui_loadout_round_starting", arg, arg2);
					m_pSpawnStatusMessage->SetText(pMessage);
					return;
				}
				else
				{
					// Check if auto spawn timer is enabled
					IGameRulesSpawningModule *pSpawningModule = pGameRules->GetSpawningModule();
					if (pSpawningModule)
					{
						float autoSpawnTime = pSpawningModule->GetRemainingInitialAutoSpawnTimer();
						if (autoSpawnTime > 0.f)
						{
							// Show auto spawn message
							const float timeTillSpawn = autoSpawnTime + 0.5f;
							char arg[16] = {0};
							cry_sprintf(arg, 16, "%.0f", timeTillSpawn);
							const char *pMessage = CHUDUtils::LocalizeString("@ui_loadout_autospawn", arg);
							m_pSpawnStatusMessage->SetText(pMessage);
							return;
						}
					}
				}
			}
		}

		m_pSpawnStatusMessage->SetText("");
	}
}

bool CMenuMPEquipmentSelect::HandleCommand(const char* szCommand, const char* szArgs, void* pUserData)
{
	if (stricmp(szCommand, "mp_change_loadout")==0)
	{
		int index = atoi(szArgs);
		UpdatePackageDisplay(index);
		
		UpdatePadButtonsCommands(m_currentlyHighlightedCategory);

		if (CEquipmentLoadout *pEquipmentLoadout = g_pGame->GetEquipmentLoadout())
		{
			pEquipmentLoadout->SetHighlightedPackage(index);

			if(g_pGame->GetFlashMenu()->IsGameActive())
			{
				CPlayer* pPlayer=static_cast<CPlayer*>(gEnv->pGame->GetIGameFramework()->GetClientActor());
				if(!pPlayer || pPlayer->IsDead())
				{
					// Cache the highlighted load-out geometry models.
					pEquipmentLoadout->StreamFPGeometry(CEquipmentLoadout::ePGE_OnTabSwap, index);
				}
			}
		}
	}
	else if (stricmp(szCommand, "mp_customise_loadout_category")==0)
	{
		// Clicked a weapon group, go to customise
		if (CEquipmentLoadout *pEquipmentLoadut = g_pGame->GetEquipmentLoadout())
		{
			CEquipmentLoadout::EEquipmentLoadoutUICategories category = (CEquipmentLoadout::EEquipmentLoadoutUICategories)atoi(szArgs);
			pEquipmentLoadut->SetCurrentUICategory(category);
			pEquipmentLoadut->SetUICustomiseAttachments(false);

			if (m_bCustomising)
			{
				g_pGame->GetFlashMenu()->Execute(CFlashFrontEnd::eFECMD_goto, CMenuScreen::GetScreenNameByType(eFFES_equipment_customiseC3));
			}
		}
	}
	else if (stricmp(szCommand, "mp_customise_loadout_category_attachments")==0)
	{
		// Clicked a group attachments, go straight to customise attachments
		if (CEquipmentLoadout *pEquipmentLoadut = g_pGame->GetEquipmentLoadout())
		{
			CEquipmentLoadout::EEquipmentLoadoutUICategories category = (CEquipmentLoadout::EEquipmentLoadoutUICategories)atoi(szArgs);

			bool bSupportsAttachments = false;
			if (category==CEquipmentLoadout::eELUIC_PrimaryWeapon)
			{
				bSupportsAttachments = m_primaryWeaponFlash.m_bSupportsAttachments;
			}
			else if (category==CEquipmentLoadout::eELUIC_SecondaryWeapon)
			{
				bSupportsAttachments = m_secondaryWeaponFlash.m_bSupportsAttachments;
			}

			if (bSupportsAttachments)
			{
				pEquipmentLoadut->SetCurrentUICategory(category);
				pEquipmentLoadut->SetUICustomiseAttachments(true);

				if (m_bCustomising)
				{
					g_pGame->GetFlashMenu()->Execute(CFlashFrontEnd::eFECMD_goto, CMenuScreen::GetScreenNameByType(eFFES_equipment_customiseC3));
				}
			}
		}
	}
	else if (stricmp(szCommand, "mp_highlight_category")==0)
	{
		CEquipmentLoadout::EEquipmentLoadoutUICategories category = (CEquipmentLoadout::EEquipmentLoadoutUICategories)atoi(szArgs);
		m_currentlyHighlightedCategory = category;
		UpdatePadButtonsCommands(category);
	}
	else if (stricmp(szCommand, "mp_unhighlight_category")==0)
	{
		m_currentlyHighlightedCategory = CEquipmentLoadout::eELUIC_None;
		UpdatePadButtonsCommands(CEquipmentLoadout::eELUIC_None);		
	}
	else if (stricmp(szCommand, "back")==0)
	{
		m_currentlyHighlightedCategory = CEquipmentLoadout::eELUIC_None;
		if(g_pGame->GetFlashMenu()->IsGameActive())
		{
			if (CEquipmentLoadout *pEquipmentLoadouts = g_pGame->GetEquipmentLoadout())
			{
				pEquipmentLoadouts->GoingBack();
			}
		}		

		return false;
	}
	else
	{
		// Unhandled
		return false;
	}

	return true; // Returning true stops cmds reaching any other listeners
}

void CMenuMPEquipmentSelect::UpdatePadButtonsCommands(CEquipmentLoadout::EEquipmentLoadoutUICategories uiCategory)
{
	if (CPadButtonsDisplay *pPadButtons = g_pGame->GetFlashFrontEnd()->GetPadButtonDisplay())
	{
		if (m_bCustomising)
		{
			const char *pPadCaptionA = "";
			const char *pPadCaptionY = "";
			switch (uiCategory)
			{
			case CEquipmentLoadout::eELUIC_PrimaryWeapon:
				pPadCaptionA = "@menu_nav_caption_custom_weapon";
				if (m_primaryWeaponFlash.m_bSupportsAttachments)
				{
					pPadCaptionY = "@menu_nav_caption_custom_attachments";
				}
				break;
			case CEquipmentLoadout::eELUIC_SecondaryWeapon:
				pPadCaptionA = "@menu_nav_caption_custom_weapon";
				if (m_secondaryWeaponFlash.m_bSupportsAttachments)
				{
					pPadCaptionY = "@menu_nav_caption_custom_attachments";
				}
				break;
			case CEquipmentLoadout::eELUIC_ExplosiveWeapon:
				pPadCaptionA = "@menu_nav_caption_custom_attachments";
				break;
			case CEquipmentLoadout::eELUIC_PerkArmor:
			case CEquipmentLoadout::eELUIC_PerkStealth:
			case CEquipmentLoadout::eELUIC_PerkPower:
				pPadCaptionA = "@menu_nav_caption_custom_perk";
				break;
			};

			pPadButtons->AddTemporaryButton("confirm", pPadCaptionA);
			pPadButtons->AddTemporaryButton("y", pPadCaptionY);
		}
		else
		{
			pPadButtons->AddTemporaryButton("confirm", "@menu_nav_caption_loadout_select");
		}
	}
}

/*static*/ void CMenuMPEquipmentSelect::CorrectAttachmentName( CEquipmentLoadout::TFixedString &name )
{
	if (name.find("Ironsight") != name.npos)
	{
		name = "Ironsight";
	}
	else if (name.find("ExtendedClip") != name.npos)
	{
		name = "ExtendedClip";
	}
}

//////////////////////////////////////////////////////////////////////////

void CMenuMPEquipmentSelect::SWeaponFlashDisplay::InitFlashObjects(IFlashPlayer *pFlashPlayer, const char* szPath, bool bHasAttachments, CEquipmentLoadout::EEquipmentLoadoutUICategories uiCategory)
{
	CryFixedStringT<128> tempString;

	FE_FLASHVAROBJ_REG(pFlashPlayer, szPath, m_pRoot);
	m_pRoot->SetMember("m_uiCategory", CryStringUtils::toString((int)uiCategory).c_str());

	tempString.Format("%s.CategoryName", szPath);
	FE_FLASHVAROBJ_REG(pFlashPlayer, tempString.c_str(), m_pCategory);

	const char *pCategoryTitle = "";
	const char *pCategoryTooltip = "";
	const char *pCategoryAttachmentsTooltip = "";
	switch (uiCategory)
	{
		case CEquipmentLoadout::eELUIC_PrimaryWeapon:
			pCategoryTitle = "@ui_loadout_category_type_primary";
			pCategoryTooltip = "@menu_tooltip_loadout_custom_pri";
			pCategoryAttachmentsTooltip = "@menu_tooltip_loadout_custom_pri_att";
			break;
		case CEquipmentLoadout::eELUIC_SecondaryWeapon:
			pCategoryTitle = "@ui_loadout_category_type_secondary";
			pCategoryTooltip = "@menu_tooltip_loadout_custom_sec";
			pCategoryAttachmentsTooltip = "@menu_tooltip_loadout_custom_sec_att";
			break;
		case CEquipmentLoadout::eELUIC_ExplosiveWeapon:
			pCategoryTitle = "@ui_loadout_category_type_explosive";
			pCategoryTooltip = "@menu_tooltip_loadout_custom_exp";
			break;
	};
	m_pCategory->SetText(pCategoryTitle);
	m_pRoot->SetMember("m_tooltip", pCategoryTooltip);
	m_pRoot->SetMember("m_attachmentsTooltip", pCategoryAttachmentsTooltip);
	m_pRoot->SetMember("m_bSupportsAttachments", SFlashVarValue(false));

	tempString.Format("%s.Loader_Weapon.LoaderRoot", szPath);
	FE_FLASHVAROBJ_REG(pFlashPlayer, tempString.c_str(), m_pModel);

	m_bHasAttachments = bHasAttachments;
	if (bHasAttachments)
	{
		for (int i=0; i<EQUIPMENT_LOADOUT_NUM_ATTACHMENTS; ++i)
		{
			tempString.Format("%s.Attachment%d", szPath, i);
			FE_FLASHVAROBJ_REG(pFlashPlayer, tempString.c_str(), m_pAttachmentNames[i]);
			tempString.Format("%s.Loader_Att%d.LoaderRoot", szPath, i);
			FE_FLASHVAROBJ_REG(pFlashPlayer, tempString.c_str(), m_pAttachmentModels[i]);
			tempString.Format("%s.Loader_Att%d.ItemIcon", szPath, i);
			FE_FLASHVAROBJ_REG(pFlashPlayer, tempString.c_str(), m_pAttachmentIcons[i]);
		}
	}
}

void CMenuMPEquipmentSelect::SWeaponFlashDisplay::ReleaseFlashObjects()
{
	FE_FLASHOBJ_SAFERELEASE(m_pRoot);
	FE_FLASHOBJ_SAFERELEASE(m_pCategory);
	FE_FLASHOBJ_SAFERELEASE(m_pModel);

	if (m_bHasAttachments)
	{
		for (int i=0; i<EQUIPMENT_LOADOUT_NUM_ATTACHMENTS; ++i)
		{
			FE_FLASHOBJ_SAFERELEASE(m_pAttachmentNames[i]);
			FE_FLASHOBJ_SAFERELEASE(m_pAttachmentModels[i]);
			FE_FLASHOBJ_SAFERELEASE(m_pAttachmentIcons[i]);
		}
	}
}

void CMenuMPEquipmentSelect::SWeaponFlashDisplay::ClearDisplay()
{
	if(m_pRoot)
	{
		m_pRoot->SetMember("m_weaponName", "");
		m_pModel->SetVisible(false);

		CMenuRender3DModelMgr *pModelMgr = CMenuRender3DModelMgr::GetInstance();
		if (pModelMgr)
		{
			// Weapon
			if (m_modelSlotWeapon != CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
			{
				pModelMgr->UpdateModel(m_modelSlotWeapon, NULL, NULL);
			}

			// Weapon on character
			if (m_modelSlotCharacterWeapon != CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
			{
				pModelMgr->UpdateModel(m_modelSlotCharacterWeapon, NULL, NULL);
			}
		}


		if (m_bHasAttachments)
		{
			for (int i=0; i<EQUIPMENT_LOADOUT_NUM_ATTACHMENTS; ++i)
			{
				m_pAttachmentNames[i]->SetText("");
				m_pAttachmentModels[i]->SetVisible(false);
				m_pAttachmentIcons[i]->SetVisible(false);

				if (pModelMgr)
				{
					// Attachment on its own
					if (m_modelSlotWeaponAttachments[i] != CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
					{
						pModelMgr->UpdateModel(m_modelSlotWeaponAttachments[i], NULL, NULL);
					}

					// Attachment on character
					if (m_modelSlotCharacterWeaponAttachments[i] != CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
					{
						pModelMgr->UpdateModel(m_modelSlotCharacterWeaponAttachments[i], NULL, NULL);
					}
				}
			}
		}
	}	
}

void CMenuMPEquipmentSelect::SWeaponFlashDisplay::SetWeaponDisplay(const CEquipmentLoadout::SEquipmentPackage *pPackage, CEquipmentLoadout::EEquipmentLoadoutCategory category, const uint8 NthIndex, const EAttachPos attachPosType)
{
	if(m_pRoot)
	{
		ClearDisplay();

		CEquipmentLoadout *pEquipmentLoadouts = g_pGame->GetEquipmentLoadout();
		const int itemId = pPackage->GetSlotItem(category, NthIndex);
		const CEquipmentLoadout::SEquipmentItem* pItem = itemId ? pEquipmentLoadouts->GetItem(itemId) : NULL;
		const char* itemName = NULL;
		if (pItem)
		{
			itemName = pItem->m_name.c_str();
		}
		else if(category == CEquipmentLoadout::eELC_WEAPON && NthIndex == 0 && strlen(g_pGameCVars->g_forceHeavyWeapon->GetString()) > 0)
		{
			itemName = g_pGameCVars->g_forceHeavyWeapon->GetString();
		}

		if(itemName)
		{
			CMenuRender3DModelMgr *pModelMgr = CMenuRender3DModelMgr::GetInstance();

			CItemSharedParams * pItemSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(itemName, false);
			CRY_ASSERT_TRACE(pItemSharedParams, ("Failed to get item params for class called '%s'", itemName));
			if (pModelMgr && pItemSharedParams)
			{
				m_pRoot->SetMember("m_weaponName", pItemSharedParams->params.display_name.c_str());

				if (const SGeometryDef* pGeomDef = pItemSharedParams->GetGeometryForSlot(eIGS_ThirdPerson))
				{
					// Weapon
					if (m_modelSlotWeapon != CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
					{
						pModelMgr->UseSecondOffset(m_modelSlotWeapon, false);
						pModelMgr->UpdateModel(m_modelSlotWeapon, pGeomDef->modelPath.c_str(), pGeomDef->material.c_str(), true);
					}

					// Weapon on character
					if (m_modelSlotCharacterWeapon != CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
					{
						const char * attachPos = NULL;
						if (attachPosType == eAP_Holster1)
						{
							attachPos = pItemSharedParams->params.bone_attachment_01.c_str();
						}
						else if (attachPosType == eAP_Holster2)
						{
							attachPos = pItemSharedParams->params.bone_attachment_02.c_str();
						}
						else if (attachPosType == eAP_Weapon)
						{
							const float ANIM_SPEED_MULTIPLIER = 0.5f;
							attachPos = pItemSharedParams->params.attachment[IItem::eIH_Right].c_str();
							pModelMgr->UpdateAnim(m_modelSlotCharacter, "stand_tac_idle_rifle_3p_01", ANIM_SPEED_MULTIPLIER, 0);
							if (strstr(itemName, "NanoBow") || strstr(itemName, "HunterBow"))
							{
								pModelMgr->UpdateAnim(m_modelSlotCharacter, "stand_tac_idle_bow_3p_01", ANIM_SPEED_MULTIPLIER, 1);
							}
							else if(strstr(itemName, "Typhoon"))
							{
								pModelMgr->UpdateAnim(m_modelSlotCharacter, "stand_tac_idle_typhoon_3p_01", ANIM_SPEED_MULTIPLIER, 1);
							}
							else if (pItem->m_subcategory==EQUIP_CUSTOMISE_SUBCATEGORY_SECONDARY )
							{
								pModelMgr->UpdateAnim(m_modelSlotCharacter, "stand_tac_idle_pistol_3p_01", ANIM_SPEED_MULTIPLIER, 1);
							}
						}
						pModelMgr->UpdateModel(m_modelSlotCharacterWeapon, pGeomDef->modelPath.c_str(), pGeomDef->material.c_str());

						if (attachPos && attachPos[0])
						{
							pModelMgr->AttachChildToParent(m_modelSlotCharacterWeapon, m_modelSlotCharacter, attachPos);
						}
					}

					m_pModel->SetVisible(true);

					if (m_bHasAttachments)
					{
						// Check whether it supports any - so if you can click them
						CEquipmentLoadout::TDefaultAttachmentsArr checkAttachmentsDefaultArray;
						CEquipmentLoadout::TAttachmentsArr checkAttachmentsArray;
						CEquipmentLoadout::TAttachmentsArr skinAttachmentsArray;
						pEquipmentLoadouts->GetAvailableAttachmentsForWeapon(itemId, &checkAttachmentsArray, &checkAttachmentsDefaultArray);
						pEquipmentLoadouts->GetWeaponSkinsForWeapon(itemId, skinAttachmentsArray);

						const bool bSupportsAttachments = (checkAttachmentsArray.size()>0 || checkAttachmentsDefaultArray.size()>0 || skinAttachmentsArray.size()>0);
						m_pRoot->SetMember("m_bSupportsAttachments", bSupportsAttachments);
						m_bSupportsAttachments = bSupportsAttachments;

						// Current Attachments
						CEquipmentLoadout::TDefaultAttachmentsArr attachmentsArray;
						pPackage->GetAttachmentItems(NthIndex, attachmentsArray);
						int numAttachments = (int)attachmentsArray.size();

						for (int i=0; i<EQUIPMENT_LOADOUT_NUM_ATTACHMENTS && i<numAttachments; ++i)
						{
							if (const CEquipmentLoadout::SEquipmentItem* pAttachment = pEquipmentLoadouts->GetItem(attachmentsArray[i]))
							{
								const bool bEmptyItem = (attachmentsArray[i] == 0);
								if (bEmptyItem)
								{
									m_pAttachmentNames[i]->SetText("@ui_loadout_attachment_none");
								}
								else
								{
									m_pAttachmentNames[i]->SetText(pAttachment->m_displayName.c_str());
								}

								bool bAddedModel = false;
								if (!pAttachment->m_bUseIcon && !bEmptyItem)
								{
									CItemSharedParams * pAttachmentItemSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(pAttachment->m_name.c_str(), false);
									if (pModelMgr && pAttachmentItemSharedParams)
									{
										bool isMatchBarrel = pAttachment->m_name.find("MatchBarrel") != CEquipmentLoadout::TFixedString::npos;
										bool isExtendedClip = pAttachment->m_name.find("ExtendedClip") != CEquipmentLoadout::TFixedString::npos;
										const SGeometryDef* pAttachGeomDef = pAttachmentItemSharedParams->GetGeometryForSlot(eIGS_ThirdPerson);
										const SAmmoParams * pAmmoParams = NULL;
										if (!pAttachGeomDef && (pAttachment->m_name.find("ArrowMode") != pAttachment->m_name.npos))
										{
											const CWeaponSharedParams * pWeaponSharedParams = g_pGame->GetGameSharedParametersStorage()->GetWeaponSharedParameters(pItem->m_name.c_str(), false);
											pAmmoParams = GetArrowAmmoParams(pWeaponSharedParams, pAttachment);
										}

										if (pAttachGeomDef || isMatchBarrel || isExtendedClip || pAmmoParams)
										{
											// Attachment on its own
											if (m_modelSlotWeaponAttachments[i] != CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
											{
												ItemString material;
												if (pAttachGeomDef)
												{
													material = pAttachGeomDef->material.c_str();
												}

												pModelMgr->UseSecondOffset(m_modelSlotWeaponAttachments[i], false);
												if (pAttachment->m_name.find("Ironsight") != CEquipmentLoadout::TFixedString::npos)
												{
													pModelMgr->UpdateModel(m_modelSlotWeaponAttachments[i], IRONSIGHT_LOADOUT_MODEL, material.c_str(), true);
												}
												else if (isMatchBarrel)
												{
													pModelMgr->UpdateModel(m_modelSlotWeaponAttachments[i], MATCHBARREL_LOADOUT_MODEL, material.c_str(), true);
												}
												else if (isExtendedClip)
												{
													pModelMgr->UpdateModel(m_modelSlotWeaponAttachments[i], EXTENDEDCLIP_LOADOUT_MODEL, material.c_str(), true);
												}
												else if (pAmmoParams)
												{
													pModelMgr->UseSecondOffset(m_modelSlotWeaponAttachments[i], true);
													pModelMgr->UpdateModel(m_modelSlotWeaponAttachments[i], pAmmoParams->fpGeometryName.c_str(), material.c_str(), true);
												}
												else
												{
													pModelMgr->UpdateModel(m_modelSlotWeaponAttachments[i], pAttachGeomDef->modelPath.c_str(), material.c_str(), true);
												}
											}

											if (pAttachGeomDef)
											{
												// Attachment on character
												if (m_modelSlotCharacterWeaponAttachments[i] != CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
												{
													// Get attachment helper for this accessory
													const int numAccessoryParams = pItemSharedParams->accessoryparams.size();
													for(int a = 0; a < numAccessoryParams; a++)
													{
														SAccessoryParams& accessoryParams = pItemSharedParams->accessoryparams[a];
														const char* accessoryName = accessoryParams.pAccessoryClass->GetName();
														bool bThisAccessory = (0 == stricmp(accessoryName, pAttachment->m_name.c_str()));
														if (bThisAccessory)
														{
															const char * mountPointName = accessoryParams.attach_helper.c_str();
															pModelMgr->AttachChildToParent(m_modelSlotCharacterWeaponAttachments[i], m_modelSlotCharacterWeapon, mountPointName);
															pModelMgr->UpdateModel(m_modelSlotCharacterWeaponAttachments[i], pAttachGeomDef->modelPath.c_str(), pAttachGeomDef->material.c_str());
														}
													}
												}
											}

											m_pAttachmentModels[i]->SetVisible(true);
											bAddedModel = true;
										}
									}
								}

								if (!bAddedModel)
								{
									m_pAttachmentIcons[i]->SetVisible(true);

									CEquipmentLoadout::TFixedString name  = pAttachment->m_name.c_str();
									CMenuMPEquipmentSelect::CorrectAttachmentName(name);

									// Setup Icon
									m_pAttachmentIcons[i]->SetMember("WeaponIconClass", (pAttachment->m_bUseIcon ? name.c_str() : "Empty"));
									IFlashVariableObject *pIconLoader = NULL;
									if (m_pAttachmentIcons[i]->GetMember("IconLoader", pIconLoader))
									{
										pIconLoader->Invoke0("Update");
										SAFE_RELEASE(pIconLoader);
									}
								}
							}
						}
					}
				}
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////

void CMenuMPEquipmentSelect::SPerkFlashDisplay::InitFlashObjects(IFlashPlayer *pFlashPlayer, const char* szPath, CEquipmentLoadout::EEquipmentLoadoutUICategories uiCategory)
{
	CryFixedStringT<128> tempString;

	FE_FLASHVAROBJ_REG(pFlashPlayer, szPath, m_pRoot);
	m_pRoot->SetMember("m_uiCategory", CryStringUtils::toString((int)uiCategory).c_str());
	
	m_pRoot->SetMember("m_tooltip", "@menu_tooltip_loadout_custom_perk");

	tempString.Format("%s.Description", szPath);
	FE_FLASHVAROBJ_REG(pFlashPlayer, tempString.c_str(), m_pDescription);

	tempString.Format("%s.PerkIcon", szPath);
	FE_FLASHVAROBJ_REG(pFlashPlayer, tempString.c_str(), m_pPerkIcon);

	tempString.Format("%s.PerkIcon.IconLoader", szPath);
	FE_FLASHVAROBJ_REG(pFlashPlayer, tempString.c_str(), m_pPerkIconLoader);
}

void CMenuMPEquipmentSelect::SPerkFlashDisplay::ReleaseFlashObjects()
{
	FE_FLASHOBJ_SAFERELEASE(m_pRoot);
	FE_FLASHOBJ_SAFERELEASE(m_pDescription);
	FE_FLASHOBJ_SAFERELEASE(m_pPerkIcon);
	FE_FLASHOBJ_SAFERELEASE(m_pPerkIconLoader);
}

void CMenuMPEquipmentSelect::SPerkFlashDisplay::ClearDisplay()
{
	m_pRoot->SetMember("m_perkName", "");
	m_pDescription->SetText("");
	m_pPerkIconLoader->SetVisible(false);
}

void CMenuMPEquipmentSelect::SPerkFlashDisplay::SetPerkDisplay(const CEquipmentLoadout::SEquipmentPackage *pPackage, const uint8 NthIndex)
{
	ClearDisplay();

	CEquipmentLoadout *pEquipmentLoadouts = g_pGame->GetEquipmentLoadout();

	const int perkItemId = pPackage->GetSlotItem(CEquipmentLoadout::eELC_PERK, NthIndex);
	const CEquipmentLoadout::SEquipmentItem* pPerkItem = perkItemId ? pEquipmentLoadouts->GetItem(perkItemId) : NULL;
	if (pPerkItem)
	{
		CryFixedWStringT<32> displayName = CHUDUtils::LocalizeStringW(pPerkItem->m_displayName.c_str());

		int perkTier = 1;
		CPerkManager *pPerks = CPerkManager::GetInstance();
		CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance();
		if (pPerks && pPlayerProgression)
		{
			EPerks perkId = pPerks->FindPerkNumberByName(pPerkItem->m_name.c_str());
			if (perkId > ePerk_Null && perkId < ePerk_Last)
			{
				perkTier = pPlayerProgression->GetPerkTier(perkId);
			}
		}

		string perkDescriptionString;
		pEquipmentLoadouts->GetPerkTierStringForItem(*pPerkItem, perkTier, perkDescriptionString, true);

		m_pRoot->SetMember("m_perkName", pPerkItem->m_displayName.c_str());
		m_pDescription->SetText(perkDescriptionString.c_str());
		m_pPerkIcon->SetMember("PerkName", SFlashVarValue(pPerkItem->m_name.c_str()));
		m_pPerkIcon->SetMember("PerkTier", SFlashVarValue(perkTier));
		m_pPerkIconLoader->SetVisible(true);
		m_pPerkIconLoader->Invoke0("Update");
	}
}

//////////////////////////////////////////////////////////////////////////

void CMenuMPEquipmentSelect::SBowAccessoryDisplay::InitFlashObjects(IFlashPlayer *pFlashPlayer, const char* szPath)
{
	CryFixedStringT<128> tempString;

	FE_FLASHVAROBJ_REG(pFlashPlayer, szPath, m_pRoot);
	m_pRoot->SetMember("m_uiCategory", CryStringUtils::toString((int)CEquipmentLoadout::eELUIC_BowAccessory).c_str());

	tempString.Format("%s.CategoryName", szPath);
	FE_FLASHVAROBJ_REG(pFlashPlayer, tempString.c_str(), m_pCategory);

	m_pCategory->SetText("@ui_loadout_category_type_arrow");
	m_pRoot->SetMember("m_tooltip", "@menu_tooltip_loadout_custom_arrow");

	tempString.Format("%s.Loader_Weapon.LoaderRoot", szPath);
	FE_FLASHVAROBJ_REG(pFlashPlayer, tempString.c_str(), m_pModel);
}

void CMenuMPEquipmentSelect::SBowAccessoryDisplay::ReleaseFlashObjects()
{
	FE_FLASHOBJ_SAFERELEASE(m_pRoot);
	FE_FLASHOBJ_SAFERELEASE(m_pCategory);
	FE_FLASHOBJ_SAFERELEASE(m_pModel);
}

void CMenuMPEquipmentSelect::SBowAccessoryDisplay::ClearDisplay()
{
	if(m_pRoot)
	{
		m_pRoot->SetMember("m_weaponName", "");
		m_pModel->SetVisible(false);

		CMenuRender3DModelMgr *pModelMgr = CMenuRender3DModelMgr::GetInstance();
		if (pModelMgr)
		{
			// Weapon
			if (m_modelSlotBowAccessory != CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
			{
				pModelMgr->UpdateModel(m_modelSlotBowAccessory, NULL, NULL);
			}
		}
	}
}

void CMenuMPEquipmentSelect::SBowAccessoryDisplay::SetAccessoryDisplay( const CEquipmentLoadout::SEquipmentPackage *pPackage)
{
	if(m_pRoot)
	{
		ClearDisplay();

		CEquipmentLoadout *pEquipmentLoadouts = g_pGame->GetEquipmentLoadout();
		const int itemId = pPackage->GetSlotItem(CEquipmentLoadout::eELC_WEAPON, 0);
		const CEquipmentLoadout::SEquipmentItem* pItem = itemId ? pEquipmentLoadouts->GetItem(itemId) : NULL;
		if (pItem)
		{
			CEquipmentLoadout::TDefaultAttachmentsArr bowAttachments;
			pPackage->GetAttachmentItems(0, bowAttachments);
			const int numAttachments = bowAttachments.size();

			const CWeaponSharedParams * pWeaponSharedParams = g_pGame->GetGameSharedParametersStorage()->GetWeaponSharedParameters(pItem->m_name.c_str(), false);
			const int firemodeCount = pWeaponSharedParams->firemodeParams.size();

			//We need to traverse our bow attachments to find one that results in a change of ammo type when equipped
			for (int i = 0; i < numAttachments; ++i)
			{
				if (const CEquipmentLoadout::SEquipmentItem* pAttachment = pEquipmentLoadouts->GetItem(bowAttachments[i]))
				{
					const bool bEmptyItem = (bowAttachments[i] == 0);
					if (bEmptyItem)
					{
						m_pRoot->SetMember("m_weaponName", "@ui_loadout_attachment_none");
						continue;
					}
					else
					{
						string arrowDisplayNameType;
						arrowDisplayNameType.Format("%s_typeonly", pAttachment->m_displayName.c_str());
						arrowDisplayNameType = CHUDUtils::LocalizeString(arrowDisplayNameType.c_str());
						if (!arrowDisplayNameType.empty() && (arrowDisplayNameType.at(0) != '@'))
						{
							m_pRoot->SetMember("m_weaponName", arrowDisplayNameType.c_str());
						}
						else
						{
							m_pRoot->SetMember("m_weaponName", pAttachment->m_displayName.c_str());
						}
					}

					const SAmmoParams* pAmmoParams = NULL;
					bool bAddedModel = false;
					if (!pAttachment->m_bUseIcon)
					{
						for(int firemodeIdx = 0; firemodeIdx < firemodeCount; ++firemodeIdx)
						{
							const SParentFireModeParams& firemodeParams = pWeaponSharedParams->firemodeParams[firemodeIdx];
							const int accessoryParamsCount = firemodeParams.accessoryChangedParams.size();
							for(int accessoryParamsIdx = 0; accessoryParamsIdx < accessoryParamsCount; ++accessoryParamsIdx)
							{
								const SAccessoryFireModeParams& accessParams = firemodeParams.accessoryChangedParams[accessoryParamsIdx];
								if(strcmpi(accessParams.pAccessories[0]->GetName(), pAttachment->m_name.c_str()) == 0)
								{
									const IEntityClass* pClass = accessParams.pAlteredParams->fireparams.ammo_type_class;
									if(pClass)
									{
										if(pAmmoParams = g_pGame->GetWeaponSystem()->GetAmmoParams(pClass))
										{
											break;
										}
									}
								}
							}

							if(pAmmoParams)
							{
								break;
							}
						}

						CMenuRender3DModelMgr *pModelMgr = CMenuRender3DModelMgr::GetInstance();
						CItemSharedParams * pAttachmentItemSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(pAttachment->m_name.c_str(), false);
						if (pModelMgr && pAttachmentItemSharedParams)
						{
							// Bow accessory
							if (m_modelSlotBowAccessory != CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
							{
								pModelMgr->UseSecondOffset(m_modelSlotBowAccessory, true);
								pModelMgr->UpdateModel(m_modelSlotBowAccessory, pAmmoParams->fpGeometryName.c_str(), "", true);
							}
						}

						break;
					}
				}
			}

			m_pModel->SetVisible(true);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
// CMenuMPEquipmentCustomise
//////////////////////////////////////////////////////////////////////////

CMenuMPEquipmentCustomise::CMenuMPEquipmentCustomise()
	: m_pFlashPlayer(NULL)
	, m_pEquipmentLoadouts(NULL)
	, m_pRoot(NULL)
	, m_pItemListArray(NULL)
	, m_pItemDisplay(NULL)
	, m_pPopUpMenuArray(NULL)
	, m_unlockWeaponItem3DModelId(CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
	, m_curUICategory(CEquipmentLoadout::eELUIC_None)
	, m_curCategory(CEquipmentLoadout::eELC_NONE)
	, m_curSubCategory(EQUIP_CUSTOMISE_INVALID_SUBCATEGORY)
	, m_curNth(0)
	, m_curPackage(0)
	, m_curItemId(0)
	, m_curParentId(0)
	, m_equippingItemId(0)
	, m_perkLoadoutProId(-1)
	, m_perkAutoArmourId(-1)
	, m_curDisplayItemId(0)
	, m_curAttachmentSubCategory(eUIAC_Scope)
	, m_bChangingAttachments(false)
	, m_bChangingAttachmentsOnly(false)
	, m_bEquippingWantsToChangeAttachments(false)
	, m_bUpdateNextFrame(false)
	, m_bWeaponsProActive(false)
	, m_delay(-1)
{
	m_weapon3DModelId = CMenuRender3DModelMgr::kAddedModelIndex_Invalid;
	memset(m_weaponAttachment3DModelIds, CMenuRender3DModelMgr::kAddedModelIndex_Invalid, sizeof(m_weaponAttachment3DModelIds));
	memset(m_weaponItem3DModelIds, CMenuRender3DModelMgr::kAddedModelIndex_Invalid, sizeof(m_weaponItem3DModelIds));
}

CMenuMPEquipmentCustomise::~CMenuMPEquipmentCustomise()
{
}

void CMenuMPEquipmentCustomise::SetTitle()
{
	const char *pTitle = "";
	if (m_bChangingAttachments)
	{
		pTitle = "@ui_loadout_category_attachment";
	}
	else
	{
		switch(m_curUICategory)
		{
		case CEquipmentLoadout::eELUIC_PrimaryWeapon:
			pTitle = "@ui_loadout_category_weapon";
			break;
		case CEquipmentLoadout::eELUIC_SecondaryWeapon:
			pTitle = "@ui_loadout_category_secondary_weapon";
			break;
		case CEquipmentLoadout::eELUIC_ExplosiveWeapon:
			pTitle = "@ui_loadout_category_explosive";
			break;
		case CEquipmentLoadout::eELUIC_PerkArmor:
			pTitle = "@ui_loadout_category_perk";
			break;
		case CEquipmentLoadout::eELUIC_PerkStealth:
			pTitle = "@ui_loadout_category_perk";
			break;
		case CEquipmentLoadout::eELUIC_PerkPower:
			pTitle = "@ui_loadout_category_perk";
			break;
		};
	}

	// Title
	IFlashVariableObject* pRoot = NULL;
	FE_FLASHVAROBJ_REG( m_pFlashPlayer, "_root", pRoot );
	pRoot->SetMember("Title", pTitle);
	FE_FLASHOBJ_SAFERELEASE( pRoot );
}

void CMenuMPEquipmentCustomise::Announce(IFlashPlayer* pFlashPlayer)
{
	pFlashPlayer->Advance(0.f); // Make sure it's loaded

	m_pEquipmentLoadouts = g_pGame->GetEquipmentLoadout();
	CRY_ASSERT(m_pEquipmentLoadouts);

	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, m_pRoot);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("m_itemList"), m_pItemListArray);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("m_popUpOptions"), m_pPopUpMenuArray);
	FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay"), m_pItemDisplay);
	m_pFlashPlayer = pFlashPlayer;

	m_pRoot->SetVisible(false);
	m_delay = NUM_FRAMES_VISIBILITY_DELAY;

	// Set PC Button actions
	m_pRoot->SetMember("m_pcBackAction", "back");
	m_pRoot->SetMember("m_pcDoneAction", "mp_finish_customising");

	m_curPackage = m_pEquipmentLoadouts->GetCurrentHighlightPackageIndex();

	m_curUICategory = m_pEquipmentLoadouts->GetCurrentUICategory();
	m_bChangingAttachmentsOnly = m_bChangingAttachments = m_pEquipmentLoadouts->GetUICustomiseAttachments();

	m_curNth = 0;
	switch(m_curUICategory)
	{
	case CEquipmentLoadout::eELUIC_PrimaryWeapon:
		m_curCategory = CEquipmentLoadout::eELC_WEAPON;
		m_curSubCategory = EQUIP_CUSTOMISE_INVALID_SUBCATEGORY;
		break;
	case CEquipmentLoadout::eELUIC_SecondaryWeapon:
		m_curCategory = CEquipmentLoadout::eELC_WEAPON;
		m_curSubCategory = EQUIP_CUSTOMISE_SUBCATEGORY_SECONDARY;
		m_curNth = 1;
		break;
	case CEquipmentLoadout::eELUIC_ExplosiveWeapon:
		m_curCategory = CEquipmentLoadout::eELC_EXPLOSIVE;
		m_curSubCategory = 0;
		break;
	case CEquipmentLoadout::eELUIC_PerkArmor:
		m_curCategory = CEquipmentLoadout::eELC_PERK;
		m_curSubCategory = 0;
		m_curNth = 0;
		break;
	case CEquipmentLoadout::eELUIC_PerkStealth:
		m_curCategory = CEquipmentLoadout::eELC_PERK;
		m_curSubCategory = 1;
		m_curNth = 1;
		break;
	case CEquipmentLoadout::eELUIC_PerkPower:
		m_curCategory = CEquipmentLoadout::eELC_PERK;
		m_curSubCategory = 2;
		m_curNth = 2;
		break;
	};

	m_perkLoadoutProId = m_pEquipmentLoadouts->GetItemIndexFromName(EQUIP_CUSTOMISE_PERK_LOADOUTPRO);
	m_perkAutoArmourId = m_pEquipmentLoadouts->GetItemIndexFromName(EQUIP_CUSTOMISE_PERK_AUTOARMOUR);
	m_bWeaponsProActive = false;
	m_curDisplayItemId = 0;

	const CEquipmentLoadout::SEquipmentPackage* pPackage = m_pEquipmentLoadouts->GetPackageFromId(m_curPackage);
	if (pPackage)
	{
		m_curItemId = pPackage->GetSlotItem(m_curCategory, m_curNth);
		m_curParentId = m_curItemId;
		const CEquipmentLoadout::SEquipmentItem* pItem = m_pEquipmentLoadouts->GetItem(m_curItemId);
		if (pItem && pItem->m_parentItemId!=0)
		{
			// Skin items are actual items entries but are linked to their parent item using m_parentItemId.
			// m_curItemId - Current Item, it could be a skin item or regular item.
			// m_parentItemId - The current parent item. If the item doesn't have a parent, this will be the same as m_curItemId. So you know if there's a skin in use as it will be different to m_curItemId.
			m_curParentId = pItem->m_parentItemId;
		}

		for (int i=0; i<EQUIPMENT_LOADOUT_NUM_SLOTS; ++i)
		{
			const uint8 itemId = pPackage->m_contents[i];
			if (itemId && itemId == m_perkLoadoutProId)
			{
				m_bWeaponsProActive = true;

				if (m_curUICategory == CEquipmentLoadout::eELUIC_SecondaryWeapon)
				{
					m_curSubCategory = EQUIP_CUSTOMISE_INVALID_SUBCATEGORY;
				}

				break;
			}
		}
	}

	if (CMenuRender3DModelMgr *pModelMgr = CMenuRender3DModelMgr::GetInstance())
	{
		// Only inits once the model mgr has been created
		m_pRoot->Invoke1("Load3DModelTextures", SFlashVarValue("img://$BackBuffer"));
		m_pFlashPlayer->Advance(0.f); // Advance to load the textures
		m_pRoot->Invoke0("SetTexturePositions");

		// Get 3d Model indexes
		pModelMgr->GetModelIndexFromName("WeaponDisplay", m_weapon3DModelId);
		pModelMgr->GetModelIndexFromName("WeaponDisplayAttachment0", m_weaponAttachment3DModelIds[eUIAC_Scope]);
		pModelMgr->GetModelIndexFromName("WeaponDisplayAttachment1", m_weaponAttachment3DModelIds[eUIAC_Barrel]);
		pModelMgr->GetModelIndexFromName("WeaponDisplayAttachment2", m_weaponAttachment3DModelIds[eUIAC_UnderBarrel]);

		CryFixedStringT<32> weaponItemSlotName;
		for (int i=0; i<MENU_EQUIPMENT_CUSTOMISE_NUM_ITEMS; ++i)
		{
			weaponItemSlotName.Format("WeaponItem%d", i);
			pModelMgr->GetModelIndexFromName(weaponItemSlotName.c_str(), m_weaponItem3DModelIds[i]);
		}

		pModelMgr->GetModelIndexFromName("WeaponUnlockItem", m_unlockWeaponItem3DModelId);
	}

	if (m_bChangingAttachments)
	{
		UpdateAttachmentsDisplay(false);
	}
	else
	{
		UpdateDisplay();
	}
}

void CMenuMPEquipmentCustomise::Close()
{
	FE_FLASHOBJ_SAFERELEASE(m_pRoot);
	FE_FLASHOBJ_SAFERELEASE(m_pItemListArray);
	FE_FLASHOBJ_SAFERELEASE(m_pItemDisplay);
	FE_FLASHOBJ_SAFERELEASE(m_pPopUpMenuArray);
}

void CMenuMPEquipmentCustomise::Update(float frameTime)
{
	if (m_delay==0)
	{
		m_pRoot->SetVisible(true);

		m_delay = -1;
	}

	if (m_delay>0)
	{
		m_pFlashPlayer->Advance(0.f);
		--m_delay;
	}

	if (m_bUpdateNextFrame)
	{
		UpdateDisplay();
		m_bUpdateNextFrame = false;
	}
}

bool CMenuMPEquipmentCustomise::IsLocked( const int itemId, SPPHaveUnlockedQuery *pResults/*=NULL*/ ) const
{
	if(const CEquipmentLoadout::SEquipmentItem* pItem = m_pEquipmentLoadouts->GetItem(itemId))
	{
		return IsLocked(pItem, pResults);
	}
	return true;
}

bool CMenuMPEquipmentCustomise::IsLocked(const CEquipmentLoadout::SEquipmentItem *pItem, SPPHaveUnlockedQuery *pResults/*=NULL*/) const
{
	bool bLocked = false;
	if (pItem)
	{
		SPPHaveUnlockedQuery queryResults;

		if ((pItem->m_category == CEquipmentLoadout::eELC_WEAPON) || (pItem->m_category == CEquipmentLoadout::eELC_EXPLOSIVE))
		{
			bLocked = IsLocked(eUT_Weapon, pItem->m_name.c_str(), pResults?*pResults:queryResults);
		}
		else if ((pItem->m_category == CEquipmentLoadout::eELC_PERK))
		{
			bLocked = IsLocked(eUT_Perk, pItem->m_name.c_str(), pResults?*pResults:queryResults);
		}
		else if (pItem->m_category == CEquipmentLoadout::eELC_ATTACHMENT)
		{
			const CEquipmentLoadout::SEquipmentItem* pWeaponItem = m_pEquipmentLoadouts->GetItem(m_curParentId);
			if (pWeaponItem)
			{
				if (IEntityClass* pWeaponClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(pWeaponItem->m_name.c_str()))
				{
					g_pGame->GetWeaponSystem()->GetWeaponAlias().UpdateClass(&pWeaponClass);

					const char* weaponName = pWeaponClass->GetName();

					string itemLockName;
					itemLockName.Format("%s.%s", weaponName, pItem->m_name.c_str());

					bLocked = IsLocked(eUT_Attachment, itemLockName.c_str(), pResults?*pResults:queryResults);
				}
			}
		}
	}

	return bLocked;
}

bool CMenuMPEquipmentCustomise::IsLocked(EUnlockType type, const char* name, SPPHaveUnlockedQuery &results) const
{
	bool locked = false;
	if (CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance())
	{
		pPlayerProgression->HaveUnlocked(type, name, results);

		if (results.exists && results.unlocked == false)
		{
			locked = true;
		}
	}

	return locked;
}

void CMenuMPEquipmentCustomise::UpdateAttachmentsDisplay(const bool bIsRefresh)
{
	SetTitle();

	m_pItemListArray->ClearElements();

	for (int i=0; i<(int)eUIAC_Num; ++i)
	{
		m_attachmentArrays[i].clear();
	}

	CEquipmentLoadout::TDefaultAttachmentsArr currentAttachments;
	CEquipmentLoadout::TDefaultAttachmentsArr defaultAttachments;
	CEquipmentLoadout::TAttachmentsArr weaponAttachments;
	CEquipmentLoadout::TAttachmentsArr skinAttachments;

	const CEquipmentLoadout::SEquipmentPackage* pPackage = m_pEquipmentLoadouts->GetPackageFromId(m_curPackage);
	if (pPackage)
	{
		pPackage->GetAttachmentItems(m_curNth, currentAttachments);
	}

	m_pEquipmentLoadouts->GetAvailableAttachmentsForWeapon(m_curParentId, &weaponAttachments, &defaultAttachments);
	m_pEquipmentLoadouts->GetWeaponSkinsForWeapon(m_curParentId, skinAttachments);

	// Add default attachments
	const size_t numDefaultItems = defaultAttachments.size();
	for(size_t i=0; i<numDefaultItems; ++i)
	{
		const CEquipmentLoadout::SAttachmentInfo& item = defaultAttachments[i];
		const CEquipmentLoadout::SEquipmentItem* pItem = m_pEquipmentLoadouts->GetItem(item.m_itemId);
		if (pItem)
		{
			m_attachmentArrays[pItem->m_subcategory].push_back(item.m_itemId);
		}
	}

	// Add empty items
	for (size_t subCategory=0; subCategory<(size_t)eUIAC_Num; ++subCategory)
	{
		const size_t numAttachments = m_attachmentArrays[subCategory].size();
		if (numAttachments<=0)
		{
			m_attachmentArrays[subCategory].push_back(0);
		}
	}

	// Add attachments
	const size_t numAttachmentItems = weaponAttachments.size();
	for(size_t i=0; i<numAttachmentItems; ++i)
	{
		const CEquipmentLoadout::SAttachmentInfo& item = weaponAttachments[i];
		const CEquipmentLoadout::SEquipmentItem* pItem = m_pEquipmentLoadouts->GetItem(item.m_itemId);
		if (pItem)
		{
			CRY_ASSERT(pItem->m_category == CEquipmentLoadout::eELC_ATTACHMENT);

			m_attachmentArrays[pItem->m_subcategory].push_back(item.m_itemId);
		}
	}

	// Add skins
	const size_t numSkins = skinAttachments.size();
	for(size_t i=0; i<numSkins; ++i)
	{
		const CEquipmentLoadout::SAttachmentInfo& item = skinAttachments[i];
		m_attachmentArrays[eUIAC_Skins].push_back(item.m_itemId);
	}

	memset(&m_currentAttachments, 0, sizeof(m_currentAttachments));

	// Set current attachments
	const size_t numCurrentItems = currentAttachments.size();
	for(size_t i=0; i<numCurrentItems; ++i)
	{
		const CEquipmentLoadout::SAttachmentInfo& item = currentAttachments[i];
		if (item.m_itemId!=0)
		{
			const CEquipmentLoadout::SEquipmentItem* pItem = m_pEquipmentLoadouts->GetItem(item.m_itemId);
			if (pItem)
			{
				m_currentAttachments[pItem->m_subcategory] = item.m_itemId;
			}
		}
	}

	// Set skin to current weapon
	if (m_curItemId != m_curParentId)
	{
		m_currentAttachments[(int)eUIAC_Skins] = m_curItemId;
	}

	bool isBow = false;
	const CEquipmentLoadout::SEquipmentItem *pWeaponItem = m_pEquipmentLoadouts->GetItem(m_curItemId);
	if (pWeaponItem)
	{
		if (strstr(pWeaponItem->m_name.c_str(), "NanoBow") || strstr(pWeaponItem->m_name.c_str(), "HunterBow"))
		{
			isBow = true;
		}
	}

	const char* categoryNames[eUIAC_Num] = { (isBow)? "@ui_loadout_att_ammo" : "@ui_loadout_att_scopes", "@ui_loadout_att_barrel", "@ui_loadout_att_underbarrel", "@ui_loadout_att_skin" };

	for (size_t subCategory=0; subCategory<(size_t)eUIAC_Num; ++subCategory)
	{
		int itemId = m_currentAttachments[subCategory];
		const bool bNoItems = (m_attachmentArrays[subCategory].size() <= 1); // 1 includes the 0 or default item
		if (itemId!=0)
		{
			const CEquipmentLoadout::SEquipmentItem* pItem = m_pEquipmentLoadouts->GetItem(itemId);
			if (pItem)
			{

				CEquipmentLoadout::TFixedString name = pItem->m_name.c_str();
				CMenuMPEquipmentSelect::CorrectAttachmentName(name);

				// Add the item
				IFlashVariableObject *pNewObject = NULL;
				if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
				{
					pNewObject->SetMember("m_itemId", itemId);
					pNewObject->SetMember("m_name", name.c_str());
					pNewObject->SetMember("m_displayName", pItem->m_displayName.c_str());
					pNewObject->SetMember("m_subName", categoryNames[subCategory]);
					pNewObject->SetMember("m_action", "mp_pressed_attachment_item");
					pNewObject->SetMember("m_actionClicked", "mp_pressed_attachment_item");
					pNewObject->SetMember("m_param", (int)subCategory);
					pNewObject->SetMember("m_bLocked", SFlashVarValue(false)); // If it's selected it can't be locked
					pNewObject->SetMember("m_bSelection", SFlashVarValue(false));
					pNewObject->SetMember("m_icon", pItem->m_bUseIcon);
					pNewObject->SetMember("m_bNoneOption", SFlashVarValue(bNoItems));
					pNewObject->SetMember("m_highlightAction", "mp_highlight_attachment_item");
					pNewObject->SetMember("m_highlightParam", string().Format("%d|%d", itemId, subCategory).c_str());

					m_pItemListArray->PushBack(pNewObject);
					SAFE_RELEASE( pNewObject );
				}
			}
		}
		else
		{
			const bool bIsSkin = (subCategory==(size_t)eUIAC_Skins);
			CryFixedStringT<32> caption;
			if (bIsSkin)
			{
				itemId = m_curParentId;
				caption = "@ui_loadout_custom_standard";
			}
			else
			{
				caption = "@ui_loadout_custom_empty_item";
			}

			// Add empty item
			IFlashVariableObject *pNewObject = NULL;
			if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
			{
				pNewObject->SetMember("m_itemId", itemId);
				pNewObject->SetMember("m_name", (bNoItems?"NA":"Empty"));
				pNewObject->SetMember("m_displayName", (bNoItems?"@ui_loadout_custom_not_available_item":caption.c_str()));
				pNewObject->SetMember("m_subName", categoryNames[subCategory]);
				pNewObject->SetMember("m_action", "mp_pressed_attachment_item");
				pNewObject->SetMember("m_actionClicked", "mp_pressed_attachment_item");
				pNewObject->SetMember("m_param", (int)subCategory);
				pNewObject->SetMember("m_bLocked", SFlashVarValue(false));
				pNewObject->SetMember("m_bSelection", SFlashVarValue(false));
				pNewObject->SetMember("m_icon",  SFlashVarValue(!bIsSkin));
				pNewObject->SetMember("m_bNoneOption", SFlashVarValue(bNoItems));
				pNewObject->SetMember("m_highlightAction", "mp_highlight_attachment_item");
				pNewObject->SetMember("m_highlightParam", string().Format("%d|%d", itemId, subCategory).c_str());

				m_pItemListArray->PushBack(pNewObject);
				SAFE_RELEASE( pNewObject );
			}
		}
	}

	
	if (pWeaponItem)
	{
		UpdateItemDisplayWeaponModel(pWeaponItem);
	}

	const int itemId = m_currentAttachments[(int)m_curAttachmentSubCategory];
	const CEquipmentLoadout::SEquipmentItem* pItem = m_pEquipmentLoadouts->GetItem(itemId);
	if (pItem)
	{
		UpdateAttachmentItemDisplay(m_curAttachmentSubCategory, pItem);
	}

	SFlashVarValue pArgs[] = { (int)m_curAttachmentSubCategory, true, bIsRefresh }; // selected item, changing attachments, is a refresh
	m_pRoot->Invoke("UpdateItemList", pArgs, 3);

	UpdateItemListDisplay(6, m_curParentId); // Hard coded, use slot 6 which isn't in use on the attachments screen
}

void CMenuMPEquipmentCustomise::UpdateDisplay()
{
	SetTitle();

	m_pItemListArray->ClearElements();

	const CEquipmentLoadout::SEquipmentPackage* pPackage = m_pEquipmentLoadouts->GetPackageFromId(m_curPackage);
	CEquipmentLoadout::TEquipmentItems allItems = m_pEquipmentLoadouts->GetAllItems();

	const size_t numItems = allItems.size();
	for(size_t i=0; i<numItems; ++i)
	{
		const CEquipmentLoadout::SEquipmentItem& item = allItems[i];
		if (item.m_category == m_curCategory && (m_curSubCategory==EQUIP_CUSTOMISE_INVALID_SUBCATEGORY || item.m_subcategory==m_curSubCategory || (item.m_category == CEquipmentLoadout::eELC_PERK && !item.m_bLockedToLoadoutSlot)))
		{
			if (item.m_category == CEquipmentLoadout::eELC_WEAPON)
			{
				// No secondary weapon if primary
				if (m_curUICategory == CEquipmentLoadout::eELUIC_PrimaryWeapon && item.m_subcategory==EQUIP_CUSTOMISE_SUBCATEGORY_SECONDARY)
				{
					continue;
				}

				// Check if a skin
				if (item.m_parentItemId!=0)
				{
					continue;
				}

				// Not in other weapon slot 
				if (m_bWeaponsProActive && pPackage)
				{
					uint8 otherItemId = 0;
					if (m_curUICategory == CEquipmentLoadout::eELUIC_PrimaryWeapon)
					{
						otherItemId = pPackage->GetSlotItem(CEquipmentLoadout::eELC_WEAPON, 1);
					}
					else if (m_curUICategory == CEquipmentLoadout::eELUIC_SecondaryWeapon)
					{
						otherItemId = pPackage->GetSlotItem(CEquipmentLoadout::eELC_WEAPON, 0);
					}

					if (otherItemId)
					{
						const CEquipmentLoadout::SEquipmentItem* pOtherItem = m_pEquipmentLoadouts->GetItem(otherItemId);
						if (pOtherItem && pOtherItem->m_parentItemId!=0)
						{
							otherItemId = pOtherItem->m_parentItemId;
						}

						if (i==otherItemId)
						{
							continue;
						}
					}
				}
			}
			else if(item.m_category == CEquipmentLoadout::eELC_PERK)
			{
				//We want to show perks from all categories in all slots with the exception of perks already selected in a different slot (and those specifically bound to a given slot - handled above with m_bLockedToLoadoutSlot check)
				//However some perks are also allowed to be assigned multiple times
				IF_LIKELY(!item.m_bAllowedInMultipleSlots)
				{
					if(m_curNth != 0 && pPackage->GetSlotItem(CEquipmentLoadout::eELC_PERK, 0) == i)
					{
						continue;
					}
					if(m_curNth != 1 && pPackage->GetSlotItem(CEquipmentLoadout::eELC_PERK, 1) == i)
					{
						continue;
					}
					if(m_curNth != 2 && pPackage->GetSlotItem(CEquipmentLoadout::eELC_PERK, 2) == i)
					{
						continue;
					}
				}		
			}
			
			const bool bLocked = IsLocked(&item);
			// Dont add if it should be hidden
			if (bLocked && item.m_hideWhenLocked)
			{
				continue;
			}
			else
			{
				CEquipmentLoadout::EEquipmentPackageGroup currentPackageGroup = m_pEquipmentLoadouts->GetPackageGroup();
				uint8 currentGroupBit = BIT(currentPackageGroup); // Use current group, should be correct
				if ((item.m_allowedPackageGroups & currentGroupBit) == 0)
				{
					continue;
				}
			}

			// Add the item
			IFlashVariableObject *pNewObject = NULL;
			if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
			{
				bool bHasAttachments = false;
				int perkTier = 1;
				const bool bPerk = (item.m_category == CEquipmentLoadout::eELC_PERK);
				if (bPerk)
				{
					CPerkManager *pPerks = CPerkManager::GetInstance();
					CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance();
					if (pPerks && pPlayerProgression)
					{
						EPerks perkId = pPerks->FindPerkNumberByName(item.m_name.c_str());
						if (perkId > ePerk_Null && perkId < ePerk_Last)
						{
							perkTier = pPlayerProgression->GetPerkTier(perkId);
						}
					}
				}
				else if (item.m_category == CEquipmentLoadout::eELC_WEAPON)
				{
					CEquipmentLoadout::TAttachmentsArr arrayAttachments;
					CEquipmentLoadout::TAttachmentsArr skinAttachments;
					m_pEquipmentLoadouts->GetAvailableAttachmentsForWeapon(i, &arrayAttachments, NULL);

					bHasAttachments = (arrayAttachments.size()>0);
					if (!bHasAttachments)
					{
						m_pEquipmentLoadouts->GetWeaponSkinsForWeapon(i, skinAttachments);

						bHasAttachments = (skinAttachments.size()>0);
					}
				}

				int itemId = (int)i;
				if (i==m_curParentId && m_curItemId!=m_curParentId)
				{
					// If it's a skin, use the skin item
					itemId = m_curItemId;
				}

				const bool bCurrentSelection = (i==m_curParentId);
				pNewObject->SetMember("m_itemId", itemId);
				pNewObject->SetMember("m_name", item.m_name.c_str());
				pNewObject->SetMember("m_displayName", item.m_displayName.c_str());
				pNewObject->SetMember("m_subName", item.m_displayTypeName.c_str());
				pNewObject->SetMember("m_bLocked", bLocked);
				pNewObject->SetMember("m_bSelection", bCurrentSelection);
				pNewObject->SetMember("m_action", ((bPerk||!bHasAttachments) ? "mp_equip_item" : "mp_equip_item_goto_attachments"));
				pNewObject->SetMember("m_actionClicked", "mp_mouse_clicked_item");
				pNewObject->SetMember("m_param", itemId);
				pNewObject->SetMember("m_bIsPerk", bPerk);
				pNewObject->SetMember("m_perkTier", perkTier);
				pNewObject->SetMember("m_icon",  item.m_bUseIcon);
				pNewObject->SetMember("m_bNoneOption", SFlashVarValue(false));
				pNewObject->SetMember("m_highlightAction", "mp_highlight_item");
				pNewObject->SetMember("m_highlightParam", itemId);

				m_pItemListArray->PushBack(pNewObject);
				SAFE_RELEASE( pNewObject );
			}
		}
	}

	UpdateItemDisplay(m_curItemId);
	SFlashVarValue pArgs[] = { m_curItemId, false, false }; // selected item, changing attachments, is a refresh
	m_pRoot->Invoke("UpdateItemList", pArgs, 3);
}

void CMenuMPEquipmentCustomise::UpdateItemDisplay(const int itemId)
{
	m_curDisplayItemId = itemId;

	const CEquipmentLoadout::SEquipmentItem* pItem = m_pEquipmentLoadouts->GetItem(itemId);
	if (pItem)
	{
		if (pItem->m_category == CEquipmentLoadout::eELC_PERK)
		{
			UpdatePerkItemDisplay(pItem);
		}
		else
		{
			UpdateWeaponItemDisplay(pItem, false);
		}
	}
}

void CMenuMPEquipmentCustomise::UpdateAttachmentItemDisplay(const EUIAttachmentCategories attachmentCategory, const CEquipmentLoadout::SEquipmentItem* pAttachmentItem)
{
	m_pItemDisplay->GotoAndStop("Attachment");

	const bool bIsSkin = (pAttachmentItem->m_parentItemId!=0);
	const CEquipmentLoadout::SEquipmentItem *pWeaponItem = bIsSkin ? pAttachmentItem : m_pEquipmentLoadouts->GetItem(m_curItemId);

	// Weapon Name
	IFlashVariableObject *pWeaponItemName = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.AttachmentInfoAnim.AttachmentInfo.Name"), pWeaponItemName);
	pWeaponItemName->SetText(pWeaponItem->m_displayName.c_str());
	FE_FLASHOBJ_SAFERELEASE(pWeaponItemName);

	bool bLocked = false;
	SPPHaveUnlockedQuery results;
	const char *pLockedDesc = "";
	if (IsLocked(pAttachmentItem, &results))
	{
		bLocked = true;
		pLockedDesc = results.unlockString.c_str();
	}

	// Locked
	IFlashVariableObject *pRoot = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display"), pRoot);
	pRoot->GotoAndStop(bLocked ? "locked-attachment" : "unlocked");
	FE_FLASHOBJ_SAFERELEASE(pRoot);

	m_pFlashPlayer->Advance(0.f);

	UpdateItemDisplayCommon(pAttachmentItem);

	if (bLocked)
	{
		// Locked Reason
		IFlashVariableObject *pLockedReason = NULL;
		FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.LockedReason"), pLockedReason);
		pLockedReason->SetText(pLockedDesc);
		FE_FLASHOBJ_SAFERELEASE(pLockedReason);
	}

	int weaponLevel = UpdateItemDisplaySkillAssessmentInfo(pWeaponItem, bLocked);

	UpdateWeaponStats(bLocked, pWeaponItem, weaponLevel);

	UpdateAllStatsBars(pWeaponItem, pAttachmentItem);

	// Model
	UpdateItemDisplayAttachmentModel(attachmentCategory, pAttachmentItem, pWeaponItem, bLocked);

	if (pWeaponItem)
	{
		UpdateItemDisplayWeaponModel(pWeaponItem);
	}
}

void CMenuMPEquipmentCustomise::UpdateItemDisplayAttachmentModel(const EUIAttachmentCategories attachmentCategory, const CEquipmentLoadout::SEquipmentItem* pAttachmentItem, const CEquipmentLoadout::SEquipmentItem* pWeaponItem, const bool bAttachmentLocked)
{
	if (m_weaponAttachment3DModelIds[attachmentCategory] != CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
	{
		if (CMenuRender3DModelMgr *pModelMgr = CMenuRender3DModelMgr::GetInstance())
		{
			const char* pAttachmentModel =  NULL;
			const char* pAttachmentMaterial =  NULL;
			const char* pMountPointName = NULL;

			if (pAttachmentItem && pWeaponItem && pAttachmentItem->m_category == CEquipmentLoadout::eELC_ATTACHMENT)
			{
				CItemSharedParams * pAttachItemSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(pAttachmentItem->m_name.c_str(), false);
				if (pAttachItemSharedParams)
				{
					if (const SGeometryDef* pAttachGeomDef = pAttachItemSharedParams->GetGeometryForSlot(eIGS_ThirdPerson))
					{
						// Got Model & material
						pAttachmentModel = pAttachGeomDef->modelPath.c_str();
						pAttachmentMaterial = pAttachGeomDef->material.c_str();

						// Get mount point from the weapon
						CItemSharedParams * pWeaponItemSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(pWeaponItem->m_name.c_str(), false);
						if (pWeaponItemSharedParams)
						{
							const int numAccessoryParams = pWeaponItemSharedParams->accessoryparams.size();
							for(int a = 0; a < numAccessoryParams; a++)
							{
								SAccessoryParams& accessoryParams = pWeaponItemSharedParams->accessoryparams[a];
								const char* accessoryName = accessoryParams.pAccessoryClass->GetName();
								bool bThisAccessory = (0 == stricmp(accessoryName, pAttachmentItem->m_name.c_str()));
								if (bThisAccessory)
								{
									pMountPointName = accessoryParams.attach_helper.c_str();
								}
							}
						}
					}
				}
			}

			Vec3 silhouetteClear(0.f, 0.f, 0.f);
			for (int i=0; i<eUIAC_Num; ++i)
			{
				pModelMgr->SetSilhouette(m_weaponAttachment3DModelIds[i], silhouetteClear);
			}

			// Weapon Attachments
			if (pAttachmentModel && pAttachmentMaterial && pMountPointName)
			{
				pModelMgr->AttachChildToParent(m_weaponAttachment3DModelIds[attachmentCategory], m_weapon3DModelId, pMountPointName);
				pModelMgr->UpdateModel(m_weaponAttachment3DModelIds[attachmentCategory], pAttachmentModel, pAttachmentMaterial, true);
			}
			else
			{
				pModelMgr->UpdateModel(m_weaponAttachment3DModelIds[attachmentCategory], NULL, NULL, true);
			}

			if (m_bChangingAttachments && m_curAttachmentSubCategory==attachmentCategory)
			{
				Vec3 silhouetteHighlight(0.f,0.8f,1.f); // Highlight colour
				if (bAttachmentLocked)
				{
					silhouetteHighlight.Set(0.8f, 0.f, 0.f); // Locked colour
				}

				pModelMgr->SetSilhouette(m_weaponAttachment3DModelIds[attachmentCategory], silhouetteHighlight);
			}
		}
	}

	IFlashVariableObject * pManufacturer = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.Manufacturer"), pManufacturer);
	pManufacturer->GotoAndStop("None");
	pManufacturer->GotoAndStop(pAttachmentItem->m_name);
	FE_FLASHOBJ_SAFERELEASE(pManufacturer);
}

void CMenuMPEquipmentCustomise::UpdateItemDisplayCommon(const CEquipmentLoadout::SEquipmentItem* pItem)
{
	// Name
	IFlashVariableObject *pItemName = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.Name.Text"), pItemName);
	pItemName->SetText(pItem->m_displayName.c_str());
	FE_FLASHOBJ_SAFERELEASE(pItemName);
	 
	// Description
	IFlashVariableObject *pItemDescription = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.ItemDescription"), pItemDescription);
	pItemDescription->SetText(pItem->m_description.c_str());
	FE_FLASHOBJ_SAFERELEASE(pItemDescription);
}

void CMenuMPEquipmentCustomise::UpdateStatBars(const char* pStatName, const int baseValue, const int modifiedValue)
{
	CryFixedStringT<128> tempString;
	tempString.Format(FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.Stats.%sBar.Bar"), pStatName);

	IFlashVariableObject *pBar = NULL, *pAddBar = NULL, *pSubBar = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, tempString.Format(FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.Stats.%sBar.Bar"), pStatName).c_str(), pBar);
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, tempString.Format(FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.Stats.%sBar.AddBar"), pStatName).c_str(), pAddBar);
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, tempString.Format(FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.Stats.%sBar.SubBar"), pStatName).c_str(), pSubBar);
	if (modifiedValue<baseValue)
	{
		pBar->SetVisible(true);
		pAddBar->SetVisible(false);
		pSubBar->SetVisible(true);

		pBar->GotoAndStop(modifiedValue + 1);
		pSubBar->GotoAndStop(baseValue + 1);
	}
	else if (modifiedValue>baseValue)
	{
		pBar->SetVisible(true);
		pAddBar->SetVisible(true);
		pSubBar->SetVisible(false);

		pBar->GotoAndStop(baseValue + 1);
		pAddBar->GotoAndStop(modifiedValue + 1);
	}
	else
	{
		pBar->SetVisible(true);
		pAddBar->SetVisible(false);
		pSubBar->SetVisible(false);

		pBar->GotoAndStop(baseValue + 1);
	}
	FE_FLASHOBJ_SAFERELEASE(pBar);
	FE_FLASHOBJ_SAFERELEASE(pAddBar);
	FE_FLASHOBJ_SAFERELEASE(pSubBar);
}

void CMenuMPEquipmentCustomise::UpdateAllStatsBars(const CEquipmentLoadout::SEquipmentItem* pItem, const CEquipmentLoadout::SEquipmentItem* pModifierItem)
{
	// Stats
	IFlashVariableObject *pStats = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.Stats"), pStats);

	CItemSharedParams * pItemSharedParams = pItem ? g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(pItem->m_name.c_str(), false) : NULL;
	if (pItemSharedParams)
	{
		pStats->SetVisible(true);

		int accuracy = pItemSharedParams->params.weaponStats.stats[eWeaponStat_Accuracy] * 10;
		int rateOfFire = pItemSharedParams->params.weaponStats.stats[eWeaponStat_RateOfFire] * 10;
		int range = pItemSharedParams->params.weaponStats.stats[eWeaponStat_Range] * 10;
		int damage = pItemSharedParams->params.weaponStats.stats[eWeaponStat_Damage] * 10;
		int recoil = pItemSharedParams->params.weaponStats.stats[eWeaponStat_Recoil] * 10;

		bool bCheckAttachments = ((pItem->m_uniqueIndex == m_curItemId) || (pItem->m_uniqueIndex == m_curParentId));
		if (!bCheckAttachments)
		{
			// If we've currently got a non-standard weapon skin selected and we highlight another non-standard skin then we need
			// to check that the new parent is the same as the existing parent
			const IEntityClass *pWeaponParentClass = g_pGame->GetWeaponSystem()->GetWeaponAlias().GetParentClass(pItem->m_name.c_str());
			if (pWeaponParentClass)
			{
				const CEquipmentLoadout::SEquipmentItem *pParentItem = m_pEquipmentLoadouts->GetItemByName(pWeaponParentClass->GetName());
				if (pParentItem)
				{
					bCheckAttachments = ((pParentItem->m_uniqueIndex == m_curItemId) || (pParentItem->m_uniqueIndex == m_curParentId));
				}
			}
		}

		if (bCheckAttachments)
		{
			for (int i=0; i<eUIAC_Num; ++i)
			{
				if (!pModifierItem || (pModifierItem->m_category != CEquipmentLoadout::eELC_ATTACHMENT) || (pModifierItem->m_subcategory != i))
				{
					const CEquipmentLoadout::SEquipmentItem* pAttachedItem = m_pEquipmentLoadouts->GetItem(m_currentAttachments[i]);
					if (pAttachedItem)
					{
						const int numAccessoryParams = pItemSharedParams->accessoryparams.size();
						for(int a = 0; a < numAccessoryParams; a++)
						{
							SAccessoryParams& accessoryParams = pItemSharedParams->accessoryparams[a];
							const char* accessoryName = accessoryParams.pAccessoryClass->GetName();
							bool bThisAccessory = (0 == stricmp(accessoryName, pAttachedItem->m_name.c_str()));
							if (bThisAccessory)
							{
								accuracy = CLAMP(accuracy + (accessoryParams.weaponStats.stats[eWeaponStat_Accuracy] * 10), 0, 100);
								rateOfFire = CLAMP(rateOfFire + (accessoryParams.weaponStats.stats[eWeaponStat_RateOfFire] * 10), 0, 100);
								range = CLAMP(range + (accessoryParams.weaponStats.stats[eWeaponStat_Range] * 10), 0, 100);
								damage = CLAMP(damage + (accessoryParams.weaponStats.stats[eWeaponStat_Damage] * 10), 0, 100);
								recoil = CLAMP(recoil + (accessoryParams.weaponStats.stats[eWeaponStat_Recoil] * 10), 0, 100);
								break;
							}
						}
					}
				}
			}
		}

		int accuracy_modified = accuracy;
		int rateOfFire_modified = rateOfFire;
		int range_modified = range;
		int damage_modified = damage;
		int recoil_modified = recoil;

		if (pModifierItem)
		{
			const int numAccessoryParams = pItemSharedParams->accessoryparams.size();
			for(int a = 0; a < numAccessoryParams; a++)
			{
				SAccessoryParams& accessoryParams = pItemSharedParams->accessoryparams[a];
				const char* accessoryName = accessoryParams.pAccessoryClass->GetName();
				bool bThisAccessory = (0 == stricmp(accessoryName, pModifierItem->m_name.c_str()));
				if (bThisAccessory)
				{
					accuracy_modified = CLAMP(accuracy + (accessoryParams.weaponStats.stats[eWeaponStat_Accuracy] * 10), 0, 100);
					rateOfFire_modified = CLAMP(rateOfFire + (accessoryParams.weaponStats.stats[eWeaponStat_RateOfFire] * 10), 0, 100);
					range_modified = CLAMP(range + (accessoryParams.weaponStats.stats[eWeaponStat_Range] * 10), 0, 100);
					damage_modified = CLAMP(damage + (accessoryParams.weaponStats.stats[eWeaponStat_Damage] * 10), 0, 100);
					recoil_modified = CLAMP(recoil + (accessoryParams.weaponStats.stats[eWeaponStat_Recoil] * 10), 0, 100);
					break;
				}
			}
		}

		UpdateStatBars("Accuracy", accuracy, accuracy_modified);
		UpdateStatBars("FireRate", rateOfFire, rateOfFire_modified);
		UpdateStatBars("Range", range, range_modified);
		UpdateStatBars("Damage", damage, damage_modified);
		UpdateStatBars("Recoil", recoil, recoil_modified);
	}
	else
	{
		pStats->SetVisible(false);
	}
	FE_FLASHOBJ_SAFERELEASE(pStats);
}

void CMenuMPEquipmentCustomise::UpdateWeaponItemDisplay(const CEquipmentLoadout::SEquipmentItem* pItem, const bool bUpdateAsASkin)
{
	m_pItemDisplay->GotoAndStop("Weapon");

	const CEquipmentLoadout::SEquipmentItem* pParentItem = pItem;
	if (pItem->m_parentItemId!=0 && bUpdateAsASkin==false)
	{
		pParentItem = m_pEquipmentLoadouts->GetItem(pItem->m_parentItemId);
	}

	bool bLocked = false;
	SPPHaveUnlockedQuery results;
	results.unlockString = "@ui_loadout_unlock_generic"; // Generic default
	const char *pLockedDesc = "";
	if (IsLocked(pItem, &results))
	{
		bLocked = true;
		pLockedDesc = results.unlockString.c_str();
	}

	// Locked
	IFlashVariableObject *pRoot = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display"), pRoot);
	pRoot->GotoAndStop(bLocked ? "locked" : "unlocked");
	FE_FLASHOBJ_SAFERELEASE(pRoot);

	UpdateItemDisplayCommon(pParentItem);

	UpdateAllStatsBars(pParentItem, NULL);

	int itemLevel = -1;

	if (bLocked)
	{
		// Locked Reason
		IFlashVariableObject *pLockedReason = NULL;
		FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.LockedReason"), pLockedReason);
		pLockedReason->SetText(pLockedDesc);
		FE_FLASHOBJ_SAFERELEASE(pLockedReason);

		IFlashVariableObject *pAttachmentModel = NULL;
		FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.ImageRoot"), pAttachmentModel);
		pAttachmentModel->SetVisible(false);
		FE_FLASHOBJ_SAFERELEASE(pAttachmentModel);
	}
	else
	{
		// Update skill assessment progression bar
		itemLevel = UpdateItemDisplaySkillAssessmentInfo(pParentItem);
	}

	UpdateWeaponStats(bLocked, pParentItem, itemLevel);


	// Update 3D Model
	UpdateItemDisplayWeaponModel(pItem);

	CEquipmentLoadout::TDefaultAttachmentsArr showAttachments;
	if (bUpdateAsASkin || (pItem->m_uniqueIndex == m_curItemId))
	{
		const CEquipmentLoadout::SEquipmentPackage* pPackage = m_pEquipmentLoadouts->GetPackageFromId(m_curPackage);
		if (pPackage)
		{
			pPackage->GetAttachmentItems(m_curNth, showAttachments);
		}
	}
	else
	{
		m_pEquipmentLoadouts->GetAvailableAttachmentsForWeapon(pItem->m_uniqueIndex, NULL, &showAttachments);
	}

	int currentWeaponAttachments[eUIAC_Num];
	memset(&currentWeaponAttachments, 0, sizeof(currentWeaponAttachments));

	// Show current attachments
	const size_t numCurrentItems = showAttachments.size();
	for(size_t i=0; i<numCurrentItems; ++i)
	{
		const CEquipmentLoadout::SAttachmentInfo& item = showAttachments[i];
		if (item.m_itemId!=0)
		{
			const CEquipmentLoadout::SEquipmentItem* pAttachmentItem = m_pEquipmentLoadouts->GetItem(item.m_itemId);
			if (pAttachmentItem)
			{
				currentWeaponAttachments[pAttachmentItem->m_subcategory] = item.m_itemId;
			}
		}
	}

	// Update models for each sub category
	for (size_t subCategory=0; subCategory<(size_t)eUIAC_Num; ++subCategory)
	{
		const int itemId = currentWeaponAttachments[subCategory];
		const CEquipmentLoadout::SEquipmentItem* pAttachmentItem = m_pEquipmentLoadouts->GetItem(itemId);
		UpdateItemDisplayAttachmentModel((EUIAttachmentCategories)subCategory, pAttachmentItem, pItem, false);
	}

	IFlashVariableObject * pManufacturer = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.Manufacturer"), pManufacturer);
	pManufacturer->GotoAndStop("None");
	pManufacturer->GotoAndStop(pItem->m_name);
	FE_FLASHOBJ_SAFERELEASE(pManufacturer);
}

int CMenuMPEquipmentCustomise::UpdateItemDisplaySkillAssessmentInfo( const CEquipmentLoadout::SEquipmentItem* pItem, bool bLocked /*= false*/ )
{
	const bool bIsPerk = (pItem && pItem->m_category == CEquipmentLoadout::eELC_PERK);

	// LevelData
	CryFixedStringT<128> assessmentProgressString;
	CryFixedStringT<128> assessmentString;
	int assessmentLevel = 0;
	int assessmentNextLevel = 0;
	int assessmentProgress = 1;
	int assessmentTotalCount = 0;

	const SUnlock * pUnlock = NULL;

	CSkillAssessments* pSkillAssessments = g_pGame->GetSkillAssessments();
	const CSkillAssessments::SReward *pReward = NULL;
	const char *pCurrentLevelName = NULL;

	if (pItem && pItem->m_assessmentSetIdx >= 0 && pItem->m_assessmentGroupIdx >= 0)
	{
		if(pSkillAssessments)
		{
			if( const CSkillAssessments::SSet* pAssesmentCategory = pSkillAssessments->GetSet( pItem->m_assessmentSetIdx ) )
			{
				if( const CSkillAssessments::SGroup* pAssesmentGroup = pAssesmentCategory->GetGroup( pItem->m_assessmentGroupIdx ) )
				{
					assessmentTotalCount = pAssesmentGroup->GetAssessmentCount();
					if (assessmentTotalCount > 0)
					{
						int currentLevelIndex = pAssesmentGroup->GetLastCompletedAssessment() + 1; //The current level is the one after the last completed one
						assessmentLevel = currentLevelIndex + 1; // display level is current level + 1

						if (assessmentLevel < assessmentTotalCount+1) // Total count display level is +1
						{
							assessmentNextLevel = assessmentLevel+1;
						}
						else
						{
							assessmentNextLevel = assessmentLevel;
						}

						if (currentLevelIndex>=0 && currentLevelIndex<assessmentTotalCount)
						{
							const CSkillAssessments::SAssessment* pCurrentAssessment = pAssesmentGroup->GetAssessment(currentLevelIndex);

							pCurrentLevelName = pCurrentAssessment->m_name.c_str();

							const int target = pCurrentAssessment->m_target;
							const int current = pAssesmentGroup->GetProgress();

							float progressAmount = 0.f;
							if (pCurrentAssessment->m_target>0)
							{
								progressAmount = floor_tpl(100.f * (float)current / target);
							}

							assessmentProgress = (int)progressAmount + 1; // Bar is 1-101

							const int remaining = (target - current);
							if (bIsPerk)
							{
								assessmentString.Format( "%d", target );
								assessmentString = CHUDUtils::LocalizeString( pAssesmentGroup->m_toCompleteMsg.c_str(), assessmentString.c_str() );
								assessmentProgressString.Format("%d / %d", current, target);
							}
							else
							{
								// Assume all weapon assessments are 'kills'
								if (remaining == 1)
								{
									assessmentProgressString = "@ui_loadout_progression_level_param_kill";
								}
								else
								{
									assessmentProgressString.Format("%d", remaining);
									assessmentProgressString = CHUDUtils::LocalizeString("@ui_loadout_progression_level_param_kills", assessmentProgressString.c_str());
								}
							}

							// Look for the skill assessment next unlock item
							const CSkillAssessments::SRewards::TRewardsArray &rewardsArray = pCurrentAssessment->m_reward.m_rewards;
							CSkillAssessments::SRewards::TRewardsArray::const_iterator iter = rewardsArray.begin();
							CSkillAssessments::SRewards::TRewardsArray::const_iterator iterEnd = rewardsArray.end();
							for (;iter!=iterEnd;++iter)
							{
								const CSkillAssessments::SReward& reward = *iter;
								if ((reward.m_type == CSkillAssessments::eRT_Unlock) || (reward.m_type == CSkillAssessments::eRT_PerkUnlock)) // Only valid types to display
								{
									if (reward.m_type == CSkillAssessments::eRT_Unlock)
									{
										pUnlock = pSkillAssessments->GetRewardUnlock(reward.m_param);
										if (pUnlock && (pUnlock->m_type == eUT_Attachment))
										{
											pReward = &reward;
											break;
										}
									}
									else
									{
										pReward = &reward;
									}
								}
							}
						}
					}
				}
			}
		}
	}

	IFlashVariableObject *pAttachmentModel = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.ImageRoot"), pAttachmentModel);
	pAttachmentModel->SetVisible(false);
	

	IFlashVariableObject *pLevelData = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.LevelData"), pLevelData);

	if (assessmentNextLevel==0)
	{
		// No assessment or no max level, hide it
		pLevelData->SetVisible(false);
	}
	else
	{
		pLevelData->SetVisible(true);

		IFlashVariableObject *pLevel = NULL, *pNextLevel = NULL, *pNextLevelText = NULL, *pNextLevelParams = NULL, *pNextUnlockHeading = NULL, *pNextUnlockText = NULL, *pMaxLevelText = NULL, *pLevelBar = NULL;
		FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.LevelData.Level.Text"), pLevel);
		FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.LevelData.NextLevel.Text"), pNextLevel);
		FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.LevelData.LevelInfo.NextLevelText"), pNextLevelText);
		FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.LevelData.LevelInfo.NextLevelParams"), pNextLevelParams);
		FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.LevelData.LevelInfo.NextUnlockHeading"), pNextUnlockHeading);
		FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.LevelData.LevelInfo.NextUnlockText"), pNextUnlockText);
		FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.LevelData.LevelInfo.MaxLevelText"), pMaxLevelText);
		FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.LevelData.LevelInfo.Bar"), pLevelBar);

		IFlashVariableObject *pItemIcon = NULL, *pPerkIcon = NULL;
		FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.LevelData.LevelInfo.ItemIcon"), pItemIcon);
		FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.LevelData.LevelInfo.PerkIcon"), pPerkIcon);

		pItemIcon->SetVisible(false);
		pPerkIcon->SetVisible(false);

		const bool bAtMax = (assessmentLevel == assessmentNextLevel);
		if (bAtMax)
		{
			string levelText;
			if (bIsPerk)
			{
				levelText.Format("%.2d", assessmentLevel);
			}
			else
			{
				levelText = "";
			}

			pLevel->SetText(levelText.c_str());
			pNextLevel->SetText("");

			pMaxLevelText->SetText(bIsPerk ? "@ui_loadout_progression_max_tier" : "@ui_loadout_progression_max_level");
			pNextLevelText->SetText("");
			pNextLevelParams->SetText("");
			pNextUnlockHeading->SetText("");
			pNextUnlockText->SetText("");
			pLevelBar->GotoAndStop(101);
		}
		else
		{
			pLevel->SetText(string().Format("%.2d",assessmentLevel).c_str());

			if (!bIsPerk && ((assessmentTotalCount+1) == assessmentNextLevel))
			{
				pNextLevel->SetText("@mp_max");
			}
			else
			{
				pNextLevel->SetText(string().Format("%.2d",assessmentNextLevel).c_str());
			}

			pMaxLevelText->SetText("");
			pNextLevelText->SetText(bIsPerk ? "@ui_loadout_progression_next_tier" : "@ui_loadout_progression_next_level");
			pNextUnlockHeading->SetText("@ui_loadout_progression_next_unlock");

			// Move text to fit
			SFlashVarValue textWidth(0.0);
			if (pNextLevelText->GetMember("textWidth", textWidth))
			{
				SFlashVarValue xPos(0.0);
				if (pNextLevelText->GetMember("_x", xPos))
				{
					SFlashDisplayInfo displayInfo;
					displayInfo.SetX((float)(xPos.GetDouble() + textWidth.GetDouble()) + 3.f); // 3px slight spacing
					pNextLevelParams->SetDisplayInfo(displayInfo);
				}
			}
			pNextLevelParams->SetText(assessmentProgressString.c_str());
			pNextUnlockText->SetText("@ui_loadout_progression_no_unlock");
			pLevelBar->GotoAndStop(assessmentProgress);

			// Unlocks
			if (pReward && !bLocked)
			{
				if (pReward->m_type == CSkillAssessments::eRT_Unlock && pSkillAssessments)
				{
					if (pUnlock)
					{
						// Only show attachment unlocks
						if (pUnlock->m_type==eUT_Attachment)
						{
							const char* pAttachmentName = strstr(pUnlock->m_name, ".");
							if (pAttachmentName && pAttachmentName[0])
							{
								++pAttachmentName; // Skip the . at the beginning
								if (const CEquipmentLoadout::SEquipmentItem *pUnlockItem = m_pEquipmentLoadouts->GetItemByName(pAttachmentName))
								{
									pNextUnlockText->SetText(pUnlockItem->m_displayName.c_str());

									if (pUnlockItem->m_bUseIcon)
									{
										pItemIcon->SetVisible(true);

										// Setup Icon
										pItemIcon->SetMember("WeaponIconClass", pUnlockItem->m_name.c_str());
										IFlashVariableObject *pIconLoader = NULL;
										if (pItemIcon->GetMember("IconLoader", pIconLoader))
										{
											pIconLoader->Invoke0("Update");
											SAFE_RELEASE(pIconLoader);
										}
									}
									else
									{
										// Update 3d model
										if (m_unlockWeaponItem3DModelId != CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
										{
											if (CMenuRender3DModelMgr *pModelMgr = CMenuRender3DModelMgr::GetInstance())
											{
												CItemSharedParams * pItemSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(pUnlockItem->m_name.c_str(), false);
												if (pItemSharedParams)
												{
													if (const SGeometryDef* pGeomDef = pItemSharedParams->GetGeometryForSlot(eIGS_ThirdPerson))
													{
														pModelMgr->UpdateModel(m_unlockWeaponItem3DModelId, pGeomDef->modelPath.c_str(), pGeomDef->material.c_str(), true);
														
														pAttachmentModel->SetVisible(true);
													}
												}
											}
										}
									}
								}
							}
						}
					}
				}
				else if (pReward->m_type==CSkillAssessments::eRT_PerkUnlock)
				{
					EPerks perk = ePerk_Null;
					int tier = 0;
					pReward->GetPerkAndTierReward(perk, tier);

					if (perk!=ePerk_Null)
					{
						if (const SPerkData* pPerkData = CPerkManager::GetInstance()->GetPerkData(perk))
						{
							pNextUnlockText->SetText(pCurrentLevelName);
							pPerkIcon->SetVisible(true);

							// Setup Icon
							pPerkIcon->SetMember("PerkName", pPerkData->GetIDName());
							pPerkIcon->SetMember("PerkTier", tier);
							IFlashVariableObject *pIconLoader = NULL;
							if (pPerkIcon->GetMember("IconLoader", pIconLoader))
							{
								pIconLoader->Invoke0("Update");
								SAFE_RELEASE(pIconLoader);
							}
						}
					}
				}
			}

			// Assessment Description
			IFlashVariableObject *pAssessmentDescription = NULL;
			FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.AssessmentDescription"), pAssessmentDescription);
			pAssessmentDescription->SetText(assessmentString.c_str());
			FE_FLASHOBJ_SAFERELEASE(pAssessmentDescription);
		}
		FE_FLASHOBJ_SAFERELEASE(pLevel);
		FE_FLASHOBJ_SAFERELEASE(pNextLevel);
		FE_FLASHOBJ_SAFERELEASE(pNextLevelText);
		FE_FLASHOBJ_SAFERELEASE(pNextLevelParams);
		FE_FLASHOBJ_SAFERELEASE(pNextUnlockHeading);
		FE_FLASHOBJ_SAFERELEASE(pNextUnlockText);
		FE_FLASHOBJ_SAFERELEASE(pMaxLevelText);
		FE_FLASHOBJ_SAFERELEASE(pLevelBar);

		FE_FLASHOBJ_SAFERELEASE(pItemIcon);
		FE_FLASHOBJ_SAFERELEASE(pPerkIcon);
	}
	FE_FLASHOBJ_SAFERELEASE(pLevelData);
	FE_FLASHOBJ_SAFERELEASE(pAttachmentModel);

	return assessmentLevel;
}


void CMenuMPEquipmentCustomise::UpdateItemDisplayWeaponModel(const CEquipmentLoadout::SEquipmentItem* pWeaponItem)
{
	// 3D Model
	if (m_weapon3DModelId != CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
	{
		if (CMenuRender3DModelMgr *pModelMgr = CMenuRender3DModelMgr::GetInstance())
		{
			CItemSharedParams * pItemSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(pWeaponItem->m_name.c_str(), false);
			if (pItemSharedParams)
			{
				if (const SGeometryDef* pGeomDef = pItemSharedParams->GetGeometryForSlot(eIGS_ThirdPerson))
				{
					bool bIsSecondary = (pWeaponItem->m_subcategory == EQUIP_CUSTOMISE_SUBCATEGORY_SECONDARY) && (pWeaponItem->m_category!=CEquipmentLoadout::eELC_EXPLOSIVE);
					pModelMgr->UseSecondOffset(m_weapon3DModelId, bIsSecondary);
					pModelMgr->UpdateModel(m_weapon3DModelId, pGeomDef->modelPath.c_str(), pGeomDef->material.c_str(), true);
				}
			}
		}
	}
}

void CMenuMPEquipmentCustomise::UpdatePerkItemDisplay(const CEquipmentLoadout::SEquipmentItem* pItem)
{
	m_pItemDisplay->GotoAndStop("Perk");

	m_pFlashPlayer->Advance(0.f);

	bool bLocked = false;
	SPPHaveUnlockedQuery results;
	const char *pLockedDesc = "";
	if (IsLocked(pItem, &results))
	{
		bLocked = true;
		pLockedDesc = results.unlockString.c_str();
	}

	// Locked
	IFlashVariableObject *pRoot = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display"), pRoot);
	pRoot->GotoAndStop(bLocked ? "locked" : "unlocked");
	FE_FLASHOBJ_SAFERELEASE(pRoot);

	// Name
	IFlashVariableObject *pItemName = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.ItemName"), pItemName);
	pItemName->SetText(pItem->m_displayName.c_str());
	FE_FLASHOBJ_SAFERELEASE(pItemName);

	// Assessment Description
	IFlashVariableObject *pAssessmentDescription = NULL;
	FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.AssessmentDescription"), pAssessmentDescription);
	pAssessmentDescription->SetText("");
	FE_FLASHOBJ_SAFERELEASE(pAssessmentDescription);

	int perkTier = -1;
	if (bLocked)
	{
		// Locked Reason
		IFlashVariableObject *pLockedReason = NULL;
		FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.LockedReason"), pLockedReason);
		pLockedReason->SetText(pLockedDesc);
		FE_FLASHOBJ_SAFERELEASE(pLockedReason);
	}
	else
	{
		UpdateItemDisplaySkillAssessmentInfo(pItem);

		perkTier = 1;
		CPerkManager *pPerks = CPerkManager::GetInstance();
		CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance();
		if (pPerks && pPlayerProgression)
		{
			EPerks perkId = pPerks->FindPerkNumberByName(pItem->m_name.c_str());
			if (perkId > ePerk_Null && perkId < ePerk_Last)
			{
				perkTier = pPlayerProgression->GetPerkTier(perkId);
			}
		}
	}

	m_pFlashPlayer->Advance(0.f);

	// Set video
	CryFixedStringT<64> videoPath;
	videoPath.Format("/Videos/Perks/vid%smp.usm", pItem->m_name.c_str());
	m_pRoot->Invoke1("LoadVideo", videoPath.c_str());

	// Perk Tier panels
	CryFixedStringT<128> tempString;
	const int numTiers = 3;
	for (int i=1;i<=numTiers; ++i)
	{
		IFlashVariableObject *pTierPanel = NULL;
		FE_FLASHVAROBJ_REG(m_pFlashPlayer, tempString.Format(FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.Tier%d"), i).c_str(), pTierPanel);

		bool bComplete = false;
		if (pItem->m_assessmentGroupIdx==-1)
		{
			if (i > 1)
			{
				pTierPanel->GotoAndStop("empty");
			}
			else
			{
				if (m_curItemId == pItem->m_uniqueIndex)
				{
					pTierPanel->GotoAndStop("currentWithoutTiers");
				}
				else
				{
					pTierPanel->GotoAndStop("currentWithoutTiersNotEquiped");
				}
			}
		}
		else if (i<=perkTier)
		{
			if (m_curItemId == pItem->m_uniqueIndex)
			{
				pTierPanel->GotoAndStop("complete");
			}
			else
			{
				pTierPanel->GotoAndStop("current");
			}

			bComplete = true;
		}
		else
		{
			pTierPanel->GotoAndStop("incomplete");
		}

		IFlashVariableObject *pTicks = NULL;
		if (pTierPanel->GetMember("Tiers", pTicks))
		{
			pTicks->GotoAndStop(tempString.Format("tier%d%s", i, bComplete?"_complete":"").c_str());
			SAFE_RELEASE(pTicks);
		}

		string perkDescriptionString;
		m_pEquipmentLoadouts->GetPerkTierStringForItem(*pItem, i, perkDescriptionString, false);

		IFlashVariableObject *pTitle = NULL;
		if (pTierPanel->GetMember("Title", pTitle))
		{
			pTitle->SetText(tempString.Format("@ui_loadout_assessment_tier%d", i).c_str());
			SAFE_RELEASE(pTitle);
		}

		IFlashVariableObject *pDescription = NULL;
		if (pTierPanel->GetMember("Description", pDescription))
		{
			pDescription->SetText(perkDescriptionString.c_str());
			SAFE_RELEASE(pDescription);
		}

		IFlashVariableObject *pIcon = NULL;
		if (pTierPanel->GetMember("PerkIcon", pIcon))
		{
			pIcon->SetMember("PerkName", pItem->m_name.c_str());
			pIcon->SetMember("PerkTier", i);
			IFlashVariableObject *pIconLoader = NULL;
			if (pIcon->GetMember("IconLoader", pIconLoader))
			{
				pIconLoader->Invoke0("Update");
				SAFE_RELEASE(pIconLoader);
			}
			SAFE_RELEASE(pIcon);
		}

		FE_FLASHOBJ_SAFERELEASE(pTierPanel);
	}
}

void CMenuMPEquipmentCustomise::AddPopUpMenuOption(const char* pCaption, const char* pAction, const char* pParam, const bool bLocked, const bool bSelection, const char* pUseIcon/*=""*/, const char* pHighlightAction/*=""*/, const char* pHighlightParam/*=""*/)
{
	IFlashVariableObject *pNewObject = NULL;
	if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
	{
		const bool bUseIcon = (pUseIcon && pUseIcon[0]);

		CEquipmentLoadout::TFixedString name = pUseIcon;

		CMenuMPEquipmentSelect::CorrectAttachmentName(name);

		pNewObject->SetMember("m_caption", pCaption);
		pNewObject->SetMember("m_action", pAction);
		pNewObject->SetMember("m_param", pParam);
		pNewObject->SetMember("m_highlightAction", pHighlightAction);
		pNewObject->SetMember("m_highlightParam", pHighlightParam);
		pNewObject->SetMember("m_icon", bUseIcon);
		pNewObject->SetMember("m_iconName", name.c_str());
		pNewObject->SetMember("m_bLocked", bLocked);
		pNewObject->SetMember("m_bSelection", bSelection);

		m_pPopUpMenuArray->PushBack(pNewObject);
		SAFE_RELEASE( pNewObject );
	}
}

void CMenuMPEquipmentCustomise::OpenPopUpMenu(const int itemId)
{
	m_pPopUpMenuArray->ClearElements();

	UpdatePadButtonsCommands(NULL, true);

	if (const CEquipmentLoadout::SEquipmentItem* pItem = m_pEquipmentLoadouts->GetItem(itemId))
	{
		bool bJustEquip = true;
		if (pItem->m_category == CEquipmentLoadout::eELC_WEAPON)
		{
			CEquipmentLoadout::TAttachmentsArr arrayAttachments;
			CEquipmentLoadout::TAttachmentsArr skinAttachments;
			m_pEquipmentLoadouts->GetAvailableAttachmentsForWeapon(itemId, &arrayAttachments, NULL);

			const bool bHasAttachments = (arrayAttachments.size()>0);
			if (!bHasAttachments)
			{
				m_pEquipmentLoadouts->GetWeaponSkinsForWeapon(itemId, skinAttachments);
			}

			if (bHasAttachments || skinAttachments.size()>0)
			{
				CryFixedStringT<4> itemIdStr;
				itemIdStr.Format("%d", itemId);
				AddPopUpMenuOption("@ui_loadout_popm_equip", "mp_equip_item", itemIdStr.c_str(), false, false);
				AddPopUpMenuOption("@ui_loadout_popm_equip_and_attachments", "mp_equip_item_goto_attachments", itemIdStr.c_str(), false, false);

				m_pRoot->Invoke1("OpenPopUpMenu", 0);
				bJustEquip = false;
			}
		}

		if (bJustEquip)	
		{
			if (CheckCanEquipItem(itemId, false))
			{
				EquipItem(itemId, false);
			}
		}
	}
}


void CMenuMPEquipmentCustomise::OpenAttachmentPopUpMenu(const EUIAttachmentCategories subcategory)
{
	if (subcategory < eUIAC_Num)
	{
		m_curAttachmentSubCategory = subcategory; 
		m_pPopUpMenuArray->ClearElements();

		TUIAttachmentsArray& attachmentArray = m_attachmentArrays[(int)subcategory];

		const size_t numAttachments = attachmentArray.size();
		if (numAttachments>1)
		{
			UpdatePadButtonsCommands(NULL, true);

			int defaultSelection = 0;

			const bool bSkinsCategory = (subcategory == eUIAC_Skins);
			const int currentItemId = m_currentAttachments[(int)subcategory];

			for (size_t i=0; i<numAttachments; ++i)
			{
				int itemId = attachmentArray[i];
				const CEquipmentLoadout::SEquipmentItem* pItem = m_pEquipmentLoadouts->GetItem(itemId);
				if (pItem)
				{
					const bool bSelection = (itemId == currentItemId);
					const bool bLocked = IsLocked(pItem);

					CryFixedStringT<4> itemIdStr;
					if (itemId==0)
					{
						CryFixedStringT<8> icon;
						CryFixedStringT<32> caption;
						if (bSkinsCategory)
						{
							// Skins the item id for empty is the parent.
							icon = "WeaponSkin";
							itemId = m_curParentId;
							caption = "@ui_loadout_custom_standard";
						}
						else
						{
							icon = "Empty";
							caption = "@ui_loadout_custom_empty_item";
						}
						itemIdStr.Format("%d", itemId);
						AddPopUpMenuOption(caption.c_str(), "mp_equip_attachment_item", itemIdStr.c_str(), bLocked, bSelection, icon.c_str(), "mp_highlight_attachment_popup_item", itemIdStr.c_str());
					}
					else
					{
						itemIdStr.Format("%d", itemId);
						AddPopUpMenuOption(pItem->m_displayName.c_str(), "mp_equip_attachment_item", itemIdStr.c_str(), bLocked, bSelection, (bSkinsCategory?"WeaponSkin":pItem->m_name.c_str()), "mp_highlight_attachment_popup_item", itemIdStr.c_str());
					}

					if (bSelection)
					{
						defaultSelection = i;
					}
				}
			}
			m_pRoot->Invoke1("OpenPopUpMenu", defaultSelection);
		}
	}
}

void CMenuMPEquipmentCustomise::UpdateItemListDisplay(const int slotId, const int itemId)
{
	if (slotId >= 0 && slotId < MENU_EQUIPMENT_CUSTOMISE_NUM_ITEMS)
	{
		if (m_weaponItem3DModelIds[slotId] != CMenuRender3DModelMgr::kAddedModelIndex_Invalid)
		{
			if (CMenuRender3DModelMgr *pModelMgr = CMenuRender3DModelMgr::GetInstance())
			{
				const char* pModelPath = NULL;
				const char* pMaterialPath = NULL;

				if (const CEquipmentLoadout::SEquipmentItem* pItem = m_pEquipmentLoadouts->GetItem(itemId))
				{
					CItemSharedParams * pItemSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(pItem->m_name.c_str(), false);
					if (pItemSharedParams)
					{
						const SGeometryDef* pGeomDef = pItemSharedParams->GetGeometryForSlot(eIGS_ThirdPerson);
						bool isExtendedClip = pItem->m_name.find("ExtendedClip") != CEquipmentLoadout::TFixedString::npos;
						bool isMatchBarrel = pItem->m_name.find("MatchBarrel") != CEquipmentLoadout::TFixedString::npos;
						const SAmmoParams * pAmmoParams = NULL;
						if (!pGeomDef && (pItem->m_name.find("ArrowMode") != pItem->m_name.npos))
						{
							const CEquipmentLoadout::SEquipmentItem* pWeaponItem = m_pEquipmentLoadouts->GetItem(m_curDisplayItemId);
							CWeaponSharedParams * pWeaponSharedParams = g_pGame->GetGameSharedParametersStorage()->GetWeaponSharedParameters(pWeaponItem->m_name.c_str(), false);
							pAmmoParams = GetArrowAmmoParams(pWeaponSharedParams, pItem);
						}

						if ( pGeomDef || isExtendedClip || isMatchBarrel || pAmmoParams)
						{ 
							pModelMgr->UseSecondOffset(m_weaponItem3DModelIds[slotId], false);
							if (pItem->m_name.find("Ironsight") != CEquipmentLoadout::TFixedString::npos)
							{
								pModelPath = IRONSIGHT_LOADOUT_MODEL;
							}
							else if (isMatchBarrel)
							{
								pModelPath = MATCHBARREL_LOADOUT_MODEL;
							}
							else if (isExtendedClip)
							{
								pModelPath = EXTENDEDCLIP_LOADOUT_MODEL;
							}
							else if (pAmmoParams)
							{
								pModelMgr->UseSecondOffset(m_weaponItem3DModelIds[slotId], true);
								pModelPath = pAmmoParams->fpGeometryName.c_str();
							}
							else
							{
								pModelPath = pGeomDef->modelPath.c_str();
							}

							if (pGeomDef)
							{
								pMaterialPath = pGeomDef->material.c_str();
							}
							
						}
					}
				}

				pModelMgr->UpdateModel(m_weaponItem3DModelIds[slotId], pModelPath, pMaterialPath, true);
			}
		}
	}
}

bool CMenuMPEquipmentCustomise::CheckCanEquipItem(const int itemId, const bool bWantsToModifyAttachments)
{
	int currentItem = 0;
	const CEquipmentLoadout::SEquipmentPackage* pPackage = m_pEquipmentLoadouts->GetPackageFromId(m_curPackage);
	if (pPackage)
	{
		currentItem = pPackage->GetSlotItem(m_curCategory, m_curNth);
	}

	if (m_perkLoadoutProId && itemId!=m_perkLoadoutProId && currentItem==m_perkLoadoutProId)
	{
		// Check if secondary weapon is of a non secondary type
		if (HasPrimaryWeaponInSecondarySlot())
		{
			m_equippingItemId = itemId;
			m_bEquippingWantsToChangeAttachments = bWantsToModifyAttachments;

			g_pGame->GetWarnings()->AddWarning("EquipmentLoadoutRemoveLoadoutPro", this);
			return false;
		}
	}
	else if (m_perkAutoArmourId && itemId!=m_perkAutoArmourId && currentItem==m_perkAutoArmourId)
	{
		m_equippingItemId = itemId;
		m_bEquippingWantsToChangeAttachments = bWantsToModifyAttachments;

		g_pGame->GetWarnings()->AddWarning("EquipmentLoadoutRemoveAutoArmour", this);
		return false;
	}

	return true;
}

bool CMenuMPEquipmentCustomise::HasPrimaryWeaponInSecondarySlot()
{
	// Check if secondary weapon is of a non secondary type
	const CEquipmentLoadout::SEquipmentPackage* pPackage = m_pEquipmentLoadouts->GetPackageFromId(m_curPackage);
	if (pPackage)
	{
		const int itemId = pPackage->GetSlotItem(CEquipmentLoadout::eELC_WEAPON, 1);
		const CEquipmentLoadout::SEquipmentItem* pItem = itemId ? m_pEquipmentLoadouts->GetItem(itemId) : NULL;
		if (pItem && pItem->m_subcategory!=EQUIP_CUSTOMISE_SUBCATEGORY_SECONDARY)
		{
			return true;
		}
	}

	return false;
}

void CMenuMPEquipmentCustomise::EquipItem(const int itemId, bool bModifyAttachments)
{
	int previousItem = 0;
	const CEquipmentLoadout::SEquipmentPackage* pPackage = m_pEquipmentLoadouts->GetPackageFromId(m_curPackage);
	if (pPackage)
	{
		previousItem = pPackage->GetSlotItem(m_curCategory, m_curNth);
	}

	const bool bChanges = m_pEquipmentLoadouts->SetPackageCustomizeItem(m_curPackage, itemId, m_curCategory, m_curNth);
	if (bChanges)
	{
		if (const CEquipmentLoadout::SEquipmentItem* pItem = m_pEquipmentLoadouts->GetItem(itemId))
		{
			m_curItemId = itemId;
			if (pItem->m_parentItemId!=0)
			{
				m_curParentId = pItem->m_parentItemId;
			}
			else
			{
				m_curParentId = m_curItemId;
			}
		}

		// Check if using loadout pro & secondary weapon is of a non secondary type
		if (m_perkLoadoutProId && itemId!=m_perkLoadoutProId && previousItem==m_perkLoadoutProId && pPackage)
		{
			if (HasPrimaryWeaponInSecondarySlot())
			{
				// Reset secondary weapon item to default
				uint8 defaultItemId = pPackage->GetSlotItem(CEquipmentLoadout::eELC_WEAPON, 1, true);
				m_pEquipmentLoadouts->SetPackageCustomizeItem(m_curPackage, defaultItemId, CEquipmentLoadout::eELC_WEAPON, 1);
			}
		}

#if LOADOUT_USES_ONLINE_PROFILE
		m_pEquipmentLoadouts->SaveToOnlineProfile();
#else
		g_pGame->GetProfileOptions()->SaveProfile(ePR_All);
#endif
	}


	if (bModifyAttachments)
	{
		m_bChangingAttachments = true;
		m_curAttachmentSubCategory = eUIAC_Scope; // Reset
		UpdateAttachmentsDisplay(false);
	}
	else
	{
		g_pGame->GetFlashMenu()->Execute(CFlashFrontEnd::eFECMD_back, "");
	}
}



void CMenuMPEquipmentCustomise::EquipCurrentAttachments()
{
	CEquipmentLoadout::TDefaultAttachmentsArr attachmentsArray;
	for (int i=0; i<eUIAC_Num; ++i)
	{
		if (i!=(int)eUIAC_Skins)
		{
			attachmentsArray.push_back(m_currentAttachments[i]);
		}
	}

	bool bChanges = false;

	// Skin
	int skinItemId = m_currentAttachments[(int)eUIAC_Skins];
	if (skinItemId==0)
	{
		skinItemId = m_curParentId;
	}

	if (m_curItemId != skinItemId)
	{
		bChanges = m_pEquipmentLoadouts->SetPackageCustomizeItem(m_curPackage, skinItemId, m_curCategory, m_curNth);
		if (bChanges)
		{
			m_curItemId = skinItemId;
		}
	}

	// Attachments
	bChanges |= m_pEquipmentLoadouts->SetPackageNthWeaponAttachments(m_curPackage, m_curNth, attachmentsArray);
	if (bChanges)
	{
#if LOADOUT_USES_ONLINE_PROFILE
		m_pEquipmentLoadouts->SaveToOnlineProfile();
#else
		g_pGame->GetProfileOptions()->SaveProfile(ePR_All);
#endif
	}

	UpdateAttachmentsDisplay(true);
}

void CMenuMPEquipmentCustomise::UpdatePadButtonsCommands(const CEquipmentLoadout::SEquipmentItem *pSelectedItem, const bool bPopUp)
{
	if (CPadButtonsDisplay *pPadButtons = g_pGame->GetFlashFrontEnd()->GetPadButtonDisplay())
	{
		const char *pPadCaptionA = "";
		const char *pPadCaptionY = "";
		const char *pPadCaptionX = "";

		if (bPopUp)
		{
			const bool bLocked = pSelectedItem ? IsLocked(pSelectedItem) : true;
			if (!bLocked)
			{
				pPadCaptionA = "@menu_nav_caption_select";
			}
		}
		else if (m_bChangingAttachments)
		{
			if (pSelectedItem)
			{
				const bool bLocked = IsLocked(pSelectedItem);
				if (!bLocked)
				{
					const size_t numAttachments = m_attachmentArrays[(int)m_curAttachmentSubCategory].size();
					if (numAttachments>1)
					{
						if (m_curAttachmentSubCategory == eUIAC_Skins)
						{
							pPadCaptionA = "@menu_nav_caption_custom_change_skin";
						}
						else
						{
							pPadCaptionA = "@menu_nav_caption_custom_change_attachment";
						}
					}
				}
			}
			pPadCaptionX = "@menu_nav_caption_custom_finish";
			// pPadCaptionY = "@menu_nav_caption_custom_reset_defaults"; // TODO
		}
		else
		{
			if (pSelectedItem)
			{
				const bool bLocked = IsLocked(pSelectedItem);
				if (!bLocked)
				{
					pPadCaptionX = "@menu_nav_caption_custom_equip";

					if (pSelectedItem->m_category == CEquipmentLoadout::eELC_WEAPON)
					{
						CEquipmentLoadout::TAttachmentsArr arrayAttachments;
						CEquipmentLoadout::TAttachmentsArr skinAttachments;
						m_pEquipmentLoadouts->GetAvailableAttachmentsForWeapon(pSelectedItem->m_uniqueIndex, &arrayAttachments, NULL);

						const bool bHasAttachments = (arrayAttachments.size()>0);
						if (!bHasAttachments)
						{
							m_pEquipmentLoadouts->GetWeaponSkinsForWeapon(pSelectedItem->m_uniqueIndex, skinAttachments);
						}

						if (bHasAttachments || skinAttachments.size()>0)
						{
							pPadCaptionA = "@menu_nav_caption_custom_change_attachments";
						}
					}
				}
			}
		}

		pPadButtons->AddTemporaryButton("confirm", pPadCaptionA);
		pPadButtons->AddTemporaryButton("y", pPadCaptionY);
		pPadButtons->AddTemporaryButton("x", pPadCaptionX);
	}
}

bool CMenuMPEquipmentCustomise::HandleCommand(const char* szCommand, const char* szArgs, void* pUserData)
{
	if (stricmp(szCommand, "mp_highlight_item")==0)
	{
		const int itemId = atoi(szArgs);
		UpdateItemDisplay(itemId);

		const CEquipmentLoadout::SEquipmentItem *pItem = m_pEquipmentLoadouts->GetItem(itemId);
		UpdatePadButtonsCommands(pItem, false);

		return true;
	}
	else if (stricmp(szCommand, "mp_unhighlighed_item")==0)
	{
		UpdatePadButtonsCommands(NULL, false);
	}
	else if (stricmp(szCommand, "mp_highlight_attachment_item")==0)
	{
		const CEquipmentLoadout::SEquipmentItem* pItem = NULL;

		char item[16];
		size_t sizeRead = cry_copyStringUntilFindChar(item, szArgs, sizeof(item), '|');
		if (sizeRead>0)
		{
			const int itemId = atoi(item);
			EUIAttachmentCategories attachmentCategory = (EUIAttachmentCategories)atoi(szArgs+sizeRead);

			m_curAttachmentSubCategory = attachmentCategory;

			pItem = m_pEquipmentLoadouts->GetItem(itemId);
			if (pItem)
			{
				UpdateAttachmentItemDisplay((EUIAttachmentCategories)attachmentCategory, pItem);
			}
		}

		UpdatePadButtonsCommands(pItem, false);

		return true;
	}
	else if (stricmp(szCommand, "mp_mouse_clicked_item")==0)
	{
		// PC Only - pressed item
		const int itemId = atoi(szArgs);
		if(!IsLocked(itemId))
		{
			OpenPopUpMenu(itemId);
		}

		return true;
	}
	else if (stricmp(szCommand, "mp_pressed_attachment_item")==0)
	{
		const EUIAttachmentCategories subcategory = (EUIAttachmentCategories)atoi(szArgs);
		OpenAttachmentPopUpMenu(subcategory);

		return true;
	}
	if (stricmp(szCommand, "mp_highlight_attachment_popup_item")==0)
	{
		const int itemId = atoi(szArgs);
		const CEquipmentLoadout::SEquipmentItem* pItem = m_pEquipmentLoadouts->GetItem(itemId);
		if (pItem)
		{
			if (m_curAttachmentSubCategory==eUIAC_Skins)
			{
				UpdateWeaponItemDisplay(pItem, true);
			}
			else
			{
				UpdateAttachmentItemDisplay(m_curAttachmentSubCategory, pItem);
			}
		}

		UpdatePadButtonsCommands(pItem, true);

		return true;
	}
	else if (stricmp(szCommand, "mp_equip_item")==0)
	{
		const int itemId = atoi(szArgs);
		if(!IsLocked(itemId) && CheckCanEquipItem(itemId, false))
		{
			CAudioSignalPlayer::JustPlay("Menu_Weapon_Action", ZERO);
			EquipItem(itemId, false);
		}
		return true;
	}
	else if (stricmp(szCommand, "mp_equip_attachment_item")==0)
	{
		const int itemId = atoi(szArgs);
		m_currentAttachments[(int)m_curAttachmentSubCategory] = itemId;
		EquipCurrentAttachments();
		CAudioSignalPlayer::JustPlay("Menu_Weapon_Action", ZERO);

		return true;
	}
	else if (stricmp(szCommand, "mp_equip_item_goto_attachments")==0)
	{
		const int itemId = atoi(szArgs);
		if (!IsLocked(itemId) && CheckCanEquipItem(itemId, true))
		{
			CAudioSignalPlayer::JustPlay("Menu_Weapon_Action", ZERO);
			EquipItem(itemId, true);
		}
		return true;
	}
	else if (stricmp(szCommand, "mp_update_weapon_item_model")==0)
	{
		// In the format "slotId|itemId"
		int slotId = 0;
		int itemId = 0;

		char parsedText[16];
		size_t sizeRead = cry_copyStringUntilFindChar(parsedText, szArgs, sizeof(parsedText), '|');
		if (sizeRead>0)
		{
			slotId = atoi(parsedText);
			itemId = atoi(szArgs+sizeRead);

			UpdateItemListDisplay(slotId, itemId);
		}
		return true;
	}
	else if (stricmp(szCommand, "mp_reset_defaults")==0)
	{
		// TODO
	}
	else if (stricmp(szCommand, "mp_finish_customising")==0)
	{
		g_pGame->GetFlashMenu()->Execute(CFlashFrontEnd::eFECMD_back, "");

		return true;
	}
	else if (stricmp(szCommand, "back")==0)
	{
		if (m_bChangingAttachmentsOnly)
		{
			g_pGame->GetFlashMenu()->Execute(CFlashFrontEnd::eFECMD_back, "");
			return true;
		}
		else if (m_bChangingAttachments)
		{
			m_bChangingAttachments = false;

			m_bUpdateNextFrame = true;

			return true;
		}
	}

	return false;
}

//------------------------------------------------------------------------
bool CMenuMPEquipmentCustomise::OnWarningReturn(THUDWarningId id, const char* returnValue)
{
	if(id == g_pGame->GetWarnings()->GetWarningId("EquipmentLoadoutRemoveLoadoutPro")
		|| id == g_pGame->GetWarnings()->GetWarningId("EquipmentLoadoutRemoveAutoArmour"))
	{
		if(!stricmp(returnValue, "ok"))
		{
			EquipItem(m_equippingItemId, m_bEquippingWantsToChangeAttachments);
		}
	}

	return true;
}

void CMenuMPEquipmentCustomise::UpdateWeaponStats( bool bLocked, const CEquipmentLoadout::SEquipmentItem* pParentItem, int itemLevel )
{
	// Player Stats
	if (CPersistantStats *pPersistantStats = CPersistantStats::GetInstance())
	{
		IFlashVariableObject *pPlayerStats = NULL;
		FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.PlayerStats"), pPlayerStats);
		if (bLocked || pParentItem->m_category==CEquipmentLoadout::eELC_EXPLOSIVE)
		{
			pPlayerStats->SetVisible(false);
		}
		else 
		{
			pPlayerStats->SetVisible(true);

			IFlashVariableObject *pPlayerAccuracy = NULL, *pKDRatio = NULL, *pKills = NULL, *pTimeUsed = NULL, *pLevel = NULL;
			FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.PlayerStats.Accuracy"), pPlayerAccuracy);
			FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.PlayerStats.KDRatio"), pKDRatio);
			FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.PlayerStats.Kills"), pKills);
			FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.PlayerStats.Time"), pTimeUsed);
			FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.PlayerStats.Level"), pLevel);

			const char* pWeaponName = pParentItem->m_name.c_str();
			const IEntityClass *pWeaponParentClass = g_pGame->GetWeaponSystem()->GetWeaponAlias().GetParentClass(pWeaponName);
			if (pWeaponParentClass)
			{
				pWeaponName = pWeaponParentClass->GetName();
			}

			CryFixedStringT<32> tempString;

			// Accuracy
			tempString.Format("%.2f %%", pPersistantStats->GetDerivedStat(pWeaponName, EDFMPS_Accuracy));
			pPlayerAccuracy->SetText(tempString.c_str());

			// K/D Ratio
			tempString.Format("%.2f", pPersistantStats->GetDerivedStat(pWeaponName, EDFMPS_WeaponKDRatio));
			pKDRatio->SetText(tempString.c_str()); 

			// Kills
			tempString.Format("%d", pPersistantStats->GetStat(pWeaponName, EMPS_WeaponKills));
			pKills->SetText(tempString.c_str());

			// Time Used
			int weaponTime = pPersistantStats->GetStat(pWeaponName, EMPS_WeaponTime);
			tempString.Format("%s", (weaponTime>0 ? GetTimeString((float)weaponTime, true) : "-"));
			pTimeUsed->SetText(tempString.c_str());

			// Level
			IFlashVariableObject *pTiers = NULL;
			FE_FLASHVAROBJ_REG(m_pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("Contents.ItemDisplay.Display.Tiers"), pTiers);
			if (itemLevel >= 0)
			{
				pLevel->SetText(string().Format("%d", itemLevel).c_str());

				pTiers->SetVisible(true);
				
				pTiers->GotoAndStop(string().Format("Level%d_8", itemLevel).c_str());
			}
			else
			{
				pLevel->SetText("-");

				pTiers->SetVisible(false);

			}
			FE_FLASHOBJ_SAFERELEASE(pTiers);

			FE_FLASHOBJ_SAFERELEASE(pPlayerAccuracy);
			FE_FLASHOBJ_SAFERELEASE(pKDRatio);
			FE_FLASHOBJ_SAFERELEASE(pKills);
			FE_FLASHOBJ_SAFERELEASE(pTimeUsed);
			FE_FLASHOBJ_SAFERELEASE(pLevel);
		}
		FE_FLASHOBJ_SAFERELEASE(pPlayerStats);
	}
}

