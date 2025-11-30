#include "StdAfx.h"

#include "HUD/Objects/HUD_HackingInfo.h"

#include "HUD/HUDDefines.h"
#include "HUD/IHUDAsset.h"
#include "HackingManager.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDCVars.h"

//////////////////////////////////////////////////////////////////////////

#define HACKINGINFO_FRAMENAME "open"

CHUD_HackingInfo::CHUD_HackingInfo()
: m_pObjectRoot(NULL)
, m_fShowTimer(0.0f)
, m_entity(0)
, m_bHasHackableEntity(false)
, m_bShowing(false)
, m_bVisorActive(false)
{
}

CHUD_HackingInfo::~CHUD_HackingInfo()
{
}

void CHUD_HackingInfo::Init()
{
	IHUDAsset* pAsset = GetAsset("hacking");
	if (pAsset)
	{
		HUD_FLASHVAROBJ_REG(pAsset, "Hacking_Info", m_pObjectRoot);
	}
}

void CHUD_HackingInfo::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_pObjectRoot);
}

void CHUD_HackingInfo::OnHUDEvent(const SHUDEvent& event)
{
	switch (event.eventType)
	{
	case eHUDEvent_OnVisorChanged:
		{
			const bool bVisorActive = event.GetData(0).GetBool();
			if (bVisorActive)
			{
				if (m_bHasHackableEntity) // Possible was hovering over hackable entity before opened visor
				{
					CHackingManager* pHackingManager = g_pGame->GetHackingManager();
					if (!pHackingManager->IsCurrentlyHacking()) // For hacks that use HackableByUsable, visor is opened automatically when start hacking, ignore this for showing info
					{
						CHUDCVars* pCVars = g_pGame->GetHUD()->GetCVars();
						m_fShowTimer = pCVars->hud_HackingInfoShowDelay;
					}
				}
			}
			else
			{
				Show(false);
			}

			m_bVisorActive = bVisorActive;
		}
		break;
	case eHUDEvent_OnCenterEntityChanged:
		{
			EntityId entity = (EntityId)event.GetData(0).GetInt();
			m_entity = entity;
			Clear();

			CHackingManager* pHackingManager = g_pGame->GetHackingManager();
			if (entity && pHackingManager->GetVisualHackingState(entity) != eHackableVisualState_None)
			{
				m_bHasHackableEntity = true;
				if (m_bVisorActive)
				{
					CHUDCVars* pCVars = g_pGame->GetHUD()->GetCVars();
					m_fShowTimer = pCVars->hud_HackingInfoShowDelay;
				}
			}
		}
		break;
	case eHUDEvent_OnHacking	:
		{
			EntityId entity = (EntityId)event.GetData(0).GetInt();
			if (m_entity == entity) // Only care about hacks involving the entity looking at
			{
				const ECustomActionEvent customActionEvent = (ECustomActionEvent)event.GetData(1).GetInt();
				if (customActionEvent == CAE_Started)
				{
					Show(false);
				}
			}
		}
		break;
	default:
		HUDWarning( "CHUD_HackingInfo::OnHUDEvent --> Unknown HUD event received");
		break;
	}
}

void CHUD_HackingInfo::OnFSCommand(const char* command, const char* param)
{
	if(!stricmp(command, "play_sound"))
	{
		if(param && param[0])
		{
			CAudioSignalPlayer::JustPlay(param);
		}
	}
}

void CHUD_HackingInfo::StateActivated(const bool active)
{
}

void CHUD_HackingInfo::Update(float frameTime)
{
	if (m_bHasHackableEntity)
	{
		if (m_fShowTimer > 0.0f)
		{
			const float fShowTimer = m_fShowTimer - frameTime;
			if(fShowTimer < 0.0f)
			{
				Show(true);
				m_fShowTimer = 0.0f;
			}
			else
			{
				m_fShowTimer = fShowTimer;
			}
		}
	}
}

void CHUD_HackingInfo::Show(const bool show)
{
	if (m_bShowing == show)
		return;

	m_bShowing = show;

	if (show)
	{
		if (m_pObjectRoot)
		{
			m_pObjectRoot->SetVisible(true);
			SetHackingInfo();
			m_pObjectRoot->GotoAndPlay(HACKINGINFO_FRAMENAME);
			CAudioSignalPlayer::JustPlay("HUD_Hacking_HexagonOpenLeft");
		}
	}
	else
	{
		m_pObjectRoot->GotoAndPlay(1);
		m_pObjectRoot->SetVisible(false);
		m_fShowTimer = 0.0f;
	}
}

void CHUD_HackingInfo::Clear()
{
	Show(false);
	m_bHasHackableEntity = false;
	m_translatedStr = L"";
}

void CHUD_HackingInfo::SetHackingInfo()
{
	if (m_bHasHackableEntity)
	{
		const CHackingManager* pHackingManager = g_pGame->GetHackingManager();
		CRY_ASSERT(pHackingManager != NULL);

		const CHackingManager::SHackingData* pHackingData = pHackingManager->GetEntityHackingData(m_entity);
		CRY_ASSERT(pHackingData);
		if (pHackingData)
		{
			m_translatedStr = CHUDUtils::LocalizeStringW(pHackingData->m_hackInfoText.c_str());
			m_translatedStr.replace(L"\\n", L"\n");
			m_pObjectRoot->SetMember("HackDescription", SFlashVarValue(m_translatedStr.c_str()));
			const CHackingManager::EHackingEncryptionLevel encryptionLevel = pHackingData->m_encryptionLevel;
			m_pObjectRoot->SetMember("HackEncryptionLevel", SFlashVarValue((int)encryptionLevel));
			
			bool bHackHasFailurePunishment = false;
			if (pHackingManager->IsHackHasFailurePunishment(m_entity))
			{
				bHackHasFailurePunishment = true;
			}
			m_pObjectRoot->SetMember("HackHasFailurePunishment", SFlashVarValue(bHackHasFailurePunishment));
		}
	}
}

//////////////////////////////////////////////////////////////////////////
