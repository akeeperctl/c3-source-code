#include "StdAfx.h"
#include "HUD_KillCam.h"

#include "RecordingSystem.h"
#include "Player.h"
#include "HUD/HUDObjectManager.h"
#include "HUD/HUDUtils.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDCVars.h"
#include "GameRules.h"
#include "GameRulesModules/IGameRulesStateModule.h"

#include "Network/Lobby/GameLobby.h"
#include "FrontEnd/MenuDataMPEquipmentLoadouts.h"
#include "PickAndThrowWeapon.h"

//////////////////////////////////////////////////////////////////////////

CHUD_KillCam::CHUD_KillCam()
: m_voModeTitle(NULL)
, m_voPlayerName(NULL)
, m_voWeaponName(NULL)
, m_voWeaponIcon(NULL)
, m_voWeaponUpdate(NULL)
, m_voSuitModeName(NULL)
, m_voSuitModeIcon(NULL)
, m_voSuitModeUpdate(NULL)
, m_voSuitModeTitle(NULL)
, m_voSuitModulesTitle(NULL)
, m_frameAdvanceRemainder(0.f)
, m_winningKillTeam(-1)
, m_startPlayEventIsAwaitingUpdate(false)
, m_advance(false)
, m_highlights(false)
{
	for (int i=0; i<MAX_WEAPON_ACCESSORIES; ++i)
	{
		m_voWeaponAttachmentName[i] = NULL;
		m_voWeaponAttachmentIcon[i] = NULL;
		m_voWeaponAttachmentUpdate[i] = NULL;
	}
	for (int i=0; i<MAX_KILLCAM_PERKS; ++i)
	{
		m_voPerkName[i] = NULL;
		m_voPerkIcon[i] = NULL;
		m_voPerkUpdate[i] = NULL;
	}
}

CHUD_KillCam::~CHUD_KillCam()
{
}

void CHUD_KillCam::OnHUDEvent(const SHUDEvent& event)
{
	switch(event.eventType)
	{
	case eHUDEvent_OnKillCamStartPlay:
		{
			UpdateKiller(event.GetData(1).GetInt(), (CDogtag::STagInfo*)event.GetData(2).GetPtr());
			Snap3dHud();
			m_startPlayEventIsAwaitingUpdate = true;
		}
		break;
	case eHUDEvent_OnKillCamStopPlay:
		m_winningKillTeam = -1;
		m_highlights = false;
		Snap3dHud();
		this->SetVisible(false);
		break;
	case eHUDEvent_OnKillCamWeaponSwitch:
		UpdateWeapon((EntityId)event.GetData(0).GetInt(), event.GetData(1).GetBool());
		break;
	case eHUDEvent_OnKillCamSuitMode:
		UpdateSuitMode(event);
		break;
	case eHUDEvent_OnKillCamApplyDogtagTexture:
		m_dogTagsFlashVars->ShowDogtag(*((CDogtag::STagInfo*)event.GetData(0).GetPtr()));
		break;
	case eHUDEvent_OnWinningKillCam:
		m_winningKillTeam = event.GetData(0).GetInt();
		break;
	case eHUDEvent_OnHighlightsReel:
		m_highlights = true;
		break;
	}
}

void CHUD_KillCam::Init()
{
	IHUDAsset* pKillCam = GetAsset("KillCam");
	m_dogTagsFlashVars.reset(new CDogTagFlashObject());
	m_dogTagsFlashVars->RegisterForHUDEvents();
	m_dogTagsFlashVars->InitWithPath(pKillCam->GetFlashPlayer(), "Item_DogTags.", true);
	
	pKillCam->SetVariable("Title.Title.text", CHUDUtils::LocalizeStringW("@ui_killcam_analysis"));
	pKillCam->SetVariable("Subtitle_Weapon.Title.text", CHUDUtils::LocalizeStringW("@ui_killcam_weapon"));
	pKillCam->SetVariable("Subtitle_SuitMode.Title.text", CHUDUtils::LocalizeStringW("@ui_killcam_suitmode"));
	pKillCam->SetVariable("Subtitle_Perks.Title.text", CHUDUtils::LocalizeStringW("@ui_killcam_perks"));
	pKillCam->SetVariable("Generic.text", CHUDUtils::LocalizeStringW("@ui_killcam_footer"));

	HUD_FLASHVAROBJ_REG(pKillCam, "CamType.Title", m_voModeTitle);
	HUD_FLASHVAROBJ_REG(pKillCam, "Name.Text", m_voPlayerName);

	HUD_FLASHVAROBJ_REG(pKillCam, "Weapon.Text.Weapon", m_voWeaponName);
	HUD_FLASHVAROBJ_REG(pKillCam, "Weapon.ItemWeapon", m_voWeaponIcon);
	HUD_FLASHVAROBJ_REG(pKillCam, "Weapon.ItemWeapon.IconLoader", m_voWeaponUpdate);
	
	CryFixedStringT<64> tempString;
	for (int i=0; i<MAX_WEAPON_ACCESSORIES; ++i)
	{
		HUD_FLASHVAROBJ_REG(pKillCam, tempString.Format("Weapon.Text.Attachment%d", i + 1).c_str(), m_voWeaponAttachmentName[i]);
		HUD_FLASHVAROBJ_REG(pKillCam, tempString.Format("Weapon.ItemAttach%d", i + 1).c_str(), m_voWeaponAttachmentIcon[i]);
		HUD_FLASHVAROBJ_REG(pKillCam, tempString.Format("Weapon.ItemAttach%d.IconLoader", i + 1).c_str(), m_voWeaponAttachmentUpdate[i]);
	}

	HUD_FLASHVAROBJ_REG(pKillCam, "SuitMode.Text", m_voSuitModeName);
	HUD_FLASHVAROBJ_REG(pKillCam, "SuitMode.Item_SuitMode", m_voSuitModeIcon);
	HUD_FLASHVAROBJ_REG(pKillCam, "SuitMode.Item_SuitMode.IconLoader", m_voSuitModeUpdate);

	HUD_FLASHVAROBJ_REG(pKillCam, "Subtitle_SuitMode.Title", m_voSuitModeTitle);
	HUD_FLASHVAROBJ_REG(pKillCam, "Subtitle_Perks.Title", m_voSuitModulesTitle);

	for (int i=0; i<MAX_KILLCAM_PERKS; ++i)
	{
		HUD_FLASHVAROBJ_REG(pKillCam, tempString.Format("Perks.Text.Perk%d", i + 1).c_str(), m_voPerkName[i]);
		HUD_FLASHVAROBJ_REG(pKillCam, tempString.Format("Perks.ItemPerk%d", i + 1).c_str(), m_voPerkIcon[i]);
		HUD_FLASHVAROBJ_REG(pKillCam, tempString.Format("Perks.ItemPerk%d.IconLoader", i + 1).c_str(), m_voPerkUpdate[i]);
	}

	m_startPlayEventIsAwaitingUpdate = false;
	m_winningKillTeam = -1;
}

void CHUD_KillCam::PreDelete()
{
	m_dogTagsFlashVars.reset();

	HUD_FLASHOBJ_SAFERELEASE(m_voPlayerName);
	HUD_FLASHOBJ_SAFERELEASE(m_voModeTitle);

	HUD_FLASHOBJ_SAFERELEASE(m_voWeaponName);
	HUD_FLASHOBJ_SAFERELEASE(m_voWeaponIcon);
	HUD_FLASHOBJ_SAFERELEASE(m_voWeaponUpdate);

	for (int i=0; i<MAX_WEAPON_ACCESSORIES; ++i)
	{
		HUD_FLASHOBJ_SAFERELEASE(m_voWeaponAttachmentName[i]);
		HUD_FLASHOBJ_SAFERELEASE(m_voWeaponAttachmentIcon[i]);
		HUD_FLASHOBJ_SAFERELEASE(m_voWeaponAttachmentUpdate[i]);
	}

	HUD_FLASHOBJ_SAFERELEASE(m_voSuitModeName);
	HUD_FLASHOBJ_SAFERELEASE(m_voSuitModeIcon);
	HUD_FLASHOBJ_SAFERELEASE(m_voSuitModeUpdate);

	HUD_FLASHOBJ_SAFERELEASE(m_voSuitModeTitle);
	HUD_FLASHOBJ_SAFERELEASE(m_voSuitModulesTitle);

	for (int i=0; i<MAX_KILLCAM_PERKS; ++i)
	{
		HUD_FLASHOBJ_SAFERELEASE(m_voPerkName[i]);
		HUD_FLASHOBJ_SAFERELEASE(m_voPerkIcon[i]);
		HUD_FLASHOBJ_SAFERELEASE(m_voPerkUpdate[i]);
	}
}

void CHUD_KillCam::Update(float frameTime)
{
	GetAsset("KillCam")->Update(frameTime);
}

void CHUD_KillCam::Draw()
{
	GetAsset("KillCam")->Draw();
}

void CHUD_KillCam::StateActivated( const bool active )
{
	inherited::StateActivated(active);
}

void CHUD_KillCam::UpdateWeapon(const EntityId weaponId, const bool bStealthKill)
{
	IItemSystem* pItemSystem = g_pGame->GetIGameFramework()->GetIItemSystem();
	CItem* pItem = static_cast<CItem*>(pItemSystem->GetItem(weaponId));

	if(!pItem && !bStealthKill)
		return;

	CryFixedStringT<32> sClassName = "";
	TDisplayWString sDisplayName;
	if(bStealthKill)
	{
		sClassName = "";
		sDisplayName = L"@mp_eStealthKill";
	}
	else
	{
		sClassName = pItem->GetEntity()->GetClass()->GetName();
		GetItemDisplayName(pItem, sDisplayName);
	}

	m_voWeaponName->SetMember("text", sDisplayName.c_str());
	m_voWeaponIcon->SetMember("WeaponIconClass", sClassName.c_str());
	m_voWeaponUpdate->Invoke0("Update");

	const CItem::TAccessoryArray* pAccessories = pItem ? &pItem->GetAccessories() : NULL;
	const int numAccessories = pAccessories ? pAccessories->size() : 0;
	for (int i=0; i<MAX_WEAPON_ACCESSORIES; ++i)
	{
		sClassName = "";
		sDisplayName.clear();
		if (i < numAccessories)
		{
			sClassName = (*pAccessories)[i].pClass->GetName();
			GetClassDisplayName((*pAccessories)[i].pClass, sDisplayName);
			CMenuMPEquipmentSelect::CorrectAttachmentName(sClassName);
		}
				
		m_voWeaponAttachmentName[i]->SetMember("text", sDisplayName.c_str());
		m_voWeaponAttachmentIcon[i]->SetMember("WeaponIconClass", sClassName.c_str());
		m_voWeaponAttachmentUpdate[i]->Invoke0("Update");
	}

	RequestAdvance();
}

bool CHUD_KillCam::GetItemDisplayName(const IItem* pItem, TDisplayWString &sDisplayName)
{
	static const IEntityClass* k_pickNThrowClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass("PickAndThrowWeapon");
	IEntityClass* pClass = pItem->GetEntity()->GetClass();
	if(pClass==k_pickNThrowClass)
	{
		sDisplayName = CHUDUtils::LocalizeStringW((static_cast<const CPickAndThrowWeapon*>(pItem))->GetGrabTypeParams().display_name.c_str());
		if(sDisplayName.length()>0)
			sDisplayName.insert(0, '+');
		return true;
	}
	return GetClassDisplayName(pClass, sDisplayName);
}

bool CHUD_KillCam::GetClassDisplayName( const IEntityClass* pClass, TDisplayWString &sDisplayName )
{
	CItemSharedParams* pItemShared = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(pClass->GetName(), false);
	if (pItemShared)
	{
		sDisplayName = CHUDUtils::LocalizeStringW(pItemShared->params.display_name.c_str());
		if(sDisplayName.length()>0)
			sDisplayName.insert(0, '+');
		return true;
	}
	sDisplayName.clear();
	return false;
}

void CHUD_KillCam::UpdateSuitMode(const SHUDEvent& event)
{
	ENanoSuitMode suitMode = (ENanoSuitMode)event.GetData(0).GetInt();
	const char* sSuitModeName = "";
	switch (suitMode)
	{
	case eNanoSuitMode_Armor:
		sSuitModeName = "Armour";
		break;
	case eNanoSuitMode_Stealth:
		sSuitModeName = "Stealth";
		break;
	case eNanoSuitMode_Default:
		sSuitModeName = "Tactical";
		break;
	}

	TDisplayWString sDisplayName;
	sDisplayName = CHUDUtils::LocalizeStringW(CNanoSuit::GetLocalizedNanoSuitModeName(suitMode));

	sDisplayName.insert(0, '+');
	m_voSuitModeName->SetMember("text", sDisplayName.c_str());
	m_voSuitModeIcon->SetMember("SuitModeName", sSuitModeName);
	m_voSuitModeUpdate->Invoke0("Update");

	RequestAdvance();
}

void CHUD_KillCam::UpdateKiller(EntityId killer, const CDogtag::STagInfo* pShowDogTag)
{
	IEntity* pKiller = gEnv->pEntitySystem->GetEntity(killer);
	if (pKiller)
	{
		CryFixedStringT<DISPLAY_NAME_LENGTH> displayName("");
		if (CGameLobby *pGameLobby = g_pGame->GetGameLobby())
		{
			pGameLobby->GetPlayerDisplayNameFromEntity(killer, displayName);
		}
		m_voPlayerName->SetText(displayName.c_str());

		bool killerHasNanoSuit = false;
		if(CActor* pKillerActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(killer)))
		{
			if(pKillerActor->IsPlayer())
			{
				if(CPlayer* pKillerPlayer = static_cast<CPlayer*>(pKillerActor))
				{
					killerHasNanoSuit = pKillerPlayer->GetNanoSuit()!=NULL;
				}
			}
		}

		CGameRules *pGameRules = g_pGame->GetGameRules();
		const int killerTeamId = pGameRules->GetTeam(killer);

		CryFixedStringT<64> customHeader;
		if (m_highlights)
		{
			customHeader = "@ui_killcam_match_highlights";
		}
		else if (m_winningKillTeam == -1)
		{
			customHeader = "@ui_killcam_kill_replay";
		}
		else
		{
			customHeader = "@ui_killcam_victory_kill";
		}
		m_voModeTitle->SetText(customHeader.c_str());

		if(pShowDogTag)
		{
			m_dogTagsFlashVars->ShowDogtag(*pShowDogTag);
		}
		else
		{
			m_dogTagsFlashVars->HideDogtag();
		}

		int slot = 0;
		CActor *pActor = (CActor*)g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(killer);
		if (pActor != NULL && pActor->IsPlayer())
		{
			CPlayer* pPlayer = (CPlayer*)pActor;
			for (int i = 0; i<ePerk_Last; ++i)
			{
				EPerks perk = (EPerks)i;
				if (pPlayer->IsPerkActive(perk))
				{
					const SPerkData* pPerkData = CPerkManager::GetInstance()->GetPerkData(perk);
					CBasePerk* pPerk = pPlayer->GetPerkInstance(perk);
					if (pPerk && pPerkData->m_slot == ePerkSlot_Any && !pPerkData->IsDefault() && slot < MAX_KILLCAM_PERKS)
					{
						UpdatePerk(slot, perk, pPerk->GetTier(), pPerkData);
						slot++;
					}
				}
			}
		}
		while (slot < MAX_KILLCAM_PERKS)
		{
			UpdatePerk(slot, ePerk_Null, CBasePerk::eTierInvalid, NULL);
			slot++;
		}

		m_voSuitModeName->SetVisible(killerHasNanoSuit);
		m_voSuitModeIcon->SetVisible(killerHasNanoSuit);
		m_voSuitModeUpdate->SetVisible(killerHasNanoSuit);

		m_voSuitModeTitle->SetVisible(killerHasNanoSuit);
		m_voSuitModulesTitle->SetVisible(killerHasNanoSuit);

		for(int i=0; i<MAX_KILLCAM_PERKS; i++)
		{
			m_voPerkName[i]->SetVisible(killerHasNanoSuit);
			m_voPerkIcon[i]->SetVisible(killerHasNanoSuit);
			m_voPerkUpdate[i]->SetVisible(killerHasNanoSuit);
		}

		RequestAdvance();
	}
}

void CHUD_KillCam::UpdatePerk(int slot, EPerks perk, CBasePerk::EPerkTier tier, const SPerkData* pPerkData)
{
	TDisplayWString sDisplayName;
	const char* sIDName = "";
	if (pPerkData)
	{
		wstring perkDisplayName = pPerkData->GetShowOnScreenNameW();
		sDisplayName = perkDisplayName.c_str();
		sDisplayName.insert(0, '+');
		sIDName = pPerkData->GetIDName();
	}
	m_voPerkName[slot]->SetMember("text", sDisplayName.c_str());
	m_voPerkIcon[slot]->SetMember("PerkName", sIDName);
	m_voPerkIcon[slot]->SetMember("PerkTier", (int)tier);
	m_voPerkUpdate[slot]->Invoke0("Update");
}

void CHUD_KillCam::Snap3dHud()
{
	SHUDEvent killCamStop(eHUDEvent_HUDSnapToCamera);
	CHUDEventDispatcher::CallEvent(killCamStop);
}

void CHUD_KillCam::RequestAdvance()
{
	IFlashPlayer *pFlashPlayer = GetAsset("KillCam")->GetFlashPlayer();
	g_pGame->GetHUD()->GetObjectManager()->RequestFlashPlayerAdvance(pFlashPlayer);
}

//////////////////////////////////////////////////////////////////////////
