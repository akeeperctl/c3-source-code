#include "StdAfx.h"
#include "HUD/HUD_BootSystem.h"

#include "HUD/HUDEventWrapper.h"
#include "HUD/HUDTypes.h" 
#include "HUD/IHUDAsset.h"
#include "HUD/HUDCVars.h"

#include "ScreenEffects.h"
#include "Effects/GameEffects/HudInterferenceGameEffect.h"
#include "HUD/HUDSubAssetManager.h"

#include <GameXmlParamReader.h>
//////////////////////////////////////////////////////////////////////////


CHUD_BootSystem::CHUD_BootSystem()
: m_animationTimer(-1.0f)
, m_fHitByEMPTimer(-1.0f)
, m_fScannedExternallyTimer(-1.0f)
, m_fCurrentRandomInterference(0.0f)
, m_fTargetRandomInterference(0.0f)
, m_hudStyle(eHUDStyle_Normal)
, m_bHitByEMP(false)
, m_bScannedExternally(false)
{
	m_scannedDistortion.SetSignal("HUD_Distortion");
}



CHUD_BootSystem::~CHUD_BootSystem()
{
}



void CHUD_BootSystem::Init()
{

	if(gEnv->bMultiplayer)
	{
		OnSubAssetLoaded();
	}
	else
	{
		IHUDAsset* pAsset = GetAsset("bootsystem");
		bool isMultiplayer = gEnv->bMultiplayer;
#if defined(PS3) || defined(XENON)
		HUDSubAssetManager::LoadSubAsset(this, "BootAnims", pAsset, "Root_Ammo.Boot_Loader", isMultiplayer ? "/libs/ui/allinone_hud_3d_ammo_mp_bootanims.gfx" : "/libs/ui/allinone_hud_3d_ammo_console_bootanims.gfx");
#else
		HUDSubAssetManager::LoadSubAsset(this, "BootAnims", pAsset, "Root_Ammo.Boot_Loader", isMultiplayer ? "/libs/ui/allinone_hud_3d_ammo_mp_bootanims.gfx" : "/libs/ui/allinone_hud_3d_ammo_pc_bootanims.gfx");
#endif
	}
}

void CHUD_BootSystem::OnSubAssetLoaded()
{
	IHUDAsset* pAsset = GetAsset("bootsystem");

	const char* filename = "Scripts/HUD/HUDBootDef.xml";
	XmlNodeRef bootDef = GetISystem()->LoadXmlFromFile( filename );
	if(bootDef)
	{
		CGameXmlParamReader bootDefReader(bootDef);

		const int finalNumSystems = bootDefReader.GetFilteredChildCount();
		const int numSystems = bootDefReader.GetUnfilteredChildCount();

		m_systems.reserve(finalNumSystems);

		for( int i = 0; i < numSystems; ++i )
		{
			const XmlNodeRef node = bootDefReader.GetFilteredChildAt(i);

			IF_UNLIKELY(node == NULL)
			{
				continue;
			}

			const char* name = NULL;
			const char* original = NULL;
			const char* destroy = NULL;
			const char* boot = NULL;
			const char* malfunction = NULL;
			float timeBoot = 2.0f;
			float timeDestroy = 2.0f;

			name = node->getAttr("name");

			CGameXmlParamReader nodeReader(node);

			const int numChildren = nodeReader.GetUnfilteredChildCount();
			for( int j = 0; j < numChildren; ++j )
			{
				const XmlNodeRef child = nodeReader.GetFilteredChildAt(j);

				IF_UNLIKELY(child == NULL)
				{
					continue;
				}

				if(!stricmp(child->getTag(), "Original"))
				{
					original = child->getAttr("name");
				}
				if(!stricmp(child->getTag(), "Boot"))
				{
					boot = child->getAttr("name");
					child->getAttr("time", timeBoot);
				}
				else if(!stricmp(child->getTag(), "Destroy"))
				{
					destroy = child->getAttr("name");
					child->getAttr("time", timeDestroy);
				}
				else if(!stricmp(child->getTag(), "Malfunction"))
				{
					malfunction = child->getAttr("name");
				}
			}

			AddBootableSystem(pAsset, name, original, boot, malfunction, timeBoot, destroy, timeDestroy);
		}
	}
}



void CHUD_BootSystem::PreDelete()
{
	while(m_systems.size())
	{
		SBootableSystem& system = m_systems.back();
		HUD_FLASHOBJ_SAFERELEASE(system.m_boot);
		HUD_FLASHOBJ_SAFERELEASE(system.m_original);
		HUD_FLASHOBJ_SAFERELEASE(system.m_destroy);
		HUD_FLASHOBJ_SAFERELEASE(system.m_malfunction)
		m_systems.pop_back();
	}
}



void CHUD_BootSystem::OnHUDEvent(const SHUDEvent& event)
{
	switch (event.eventType)
	{
	case eHUDEvent_HUDBoot:
		{
			const EBootableSystemAction action = static_cast<EBootableSystemAction>(event.GetData(0).GetInt());
			const char* specificName = NULL;
			if(event.GetDataSize() > 1)
			{
				specificName = (const char*)event.GetData(1).GetPtr();
			}
			BootAll(action, specificName);
		}
		break;
	case eHUDEvent_OnHUDReload:
		{
			TBootableSystems::iterator it = m_systems.begin();
			TBootableSystems::iterator end = m_systems.end();
			for(; it!=end; ++it)
			{
				SBootableSystem* pSystem = &(*it);
				if (pSystem->m_animating != eBootAction_NormalState && m_hudStyle == eHUDStyle_Alien && !gEnv->bMultiplayer)
				{
					SetAmmoArea(false); // Need to switch off alien hud area since don't have animations for that
				}
				Boot(pSystem, pSystem->m_animating);
			}
		}
		break;
	case eHUDEvent_OnInitLocalPlayer:
		{
			//additionally reset boot
			BootAll(eBootAction_NormalState);
		}
		break;
	case eHUDEvent_OnEndActivateNewState:
		{
			RefreshBootStates();

			// If was using alien hud, entered + exited menu, both ammo area types will be visible due to only having boot animations for normal style
			if (m_hudStyle == eHUDStyle_Alien)
			{
				bool bHidden = false;
				TBootableSystems::iterator it = m_systems.begin();
				TBootableSystems::iterator end = m_systems.end();
				for(; it!=end; ++it)
				{
					SBootableSystem* pSystem = &(*it);
					if(pSystem->m_animating == eBootAction_Hidden)
					{
						bHidden = true;
					}
				}

				SetAmmoArea(true, bHidden);
			}
		}
		break;
	case eHUDEvent_OnScannedExternally:
		{
			m_bScannedExternally = true;
			m_fScannedExternallyTimer = 0.0f;

			float cutoff = 0.1f;
			float randomIntensityMin = 0.4f;
			float randomIntensityMax = 1.0f;

			CHUD* pHUD = g_pGame->GetHUD();
			if(pHUD)
			{
				if(CHUDCVars* pCVars = pHUD->GetCVars())
				{
					cutoff = pCVars->hud_style_InterferenceCutOff;
					randomIntensityMin = pCVars->hud_style_InterferenceRandomIntensityMin;
					randomIntensityMax = pCVars->hud_style_InterferenceRandomIntensityMax;
				}
			}

			m_fCurrentRandomInterference = cutoff;
			m_fTargetRandomInterference = randomIntensityMin + (cry_frand() * (randomIntensityMax-randomIntensityMin));
			//m_scannedDistortion.Play();
		}
		break;
	case eHUDEvent_OnHitEMP:
		{
			BootAll(eBootAction_Malfunction, NULL);
			m_bHitByEMP = true;
			m_fHitByEMPTimer = 0.0f;
			g_pGame->GetScreenEffects()->ProcessSuitStressed(true);
		}
		break;
	case eHUDEvent_OnHUDStyleChangeWeaponArea:
		{
			EHUDStyle newStyle = (EHUDStyle)event.GetData(0).GetInt();
			m_hudStyle = newStyle;
		}
		break;
	}
}
 


void CHUD_BootSystem::BootAll(const EBootableSystemAction action, const char* szSpecificName)
{
	m_animationTimer = (action == eBootAction_NormalState) ? -1.0f : 0.0f;

	if(szSpecificName && szSpecificName[0] != '\0')
	{
		BootSpecific(szSpecificName, action);
		return;
	}
	BootAll(action);
}



void CHUD_BootSystem::Update(float frameTime)
{
	//animation timer
	float timer = m_animationTimer;
	if(timer>=0.0f)
	{
		timer += frameTime;

		bool isAnimating = false;
		bool isReturningNormalState = false;

		TBootableSystems::iterator it = m_systems.begin();
		TBootableSystems::iterator end = m_systems.end();
		for(; it!=end; ++it)
		{
			SBootableSystem* system = &(*it);
			if(system->m_animating == eBootAction_Boot)
			{
				if(timer > system->m_timeBoot)
				{
					Boot(system, eBootAction_NormalState);
					isReturningNormalState = true;
				}
				isAnimating = true;
			}
			else if(system->m_animating == eBootAction_Destroy)
			{
				if(timer > system->m_timeDestroy)
				{
					Boot(system, eBootAction_Hidden);
				}
				isAnimating = true;
			}
		}

		m_animationTimer = isAnimating ? timer : -1.0f;

		if (isReturningNormalState)
		{
			SetAmmoArea(m_hudStyle == eHUDStyle_Alien); // Now that boot anim finished, its safe to return ammo area back to alien style if using it
		}
	}

	if (m_bHitByEMP)
	{
		m_fHitByEMPTimer += frameTime;

		if (m_fHitByEMPTimer >= g_pGame->GetHUD()->GetCVars()->hud_hitEMPTime)
		{
			m_bHitByEMP = false;
			BootAll(eBootAction_NormalState, NULL);
			g_pGame->GetScreenEffects()->ProcessSuitStressed(false);
			SetAmmoArea(m_hudStyle == eHUDStyle_Alien); // Now that boot anim finished, its safe to return ammo area back to alien style if using it
		}
	}
	else if (m_bScannedExternally)
	{
		m_fScannedExternallyTimer += frameTime;

		if (m_fScannedExternallyTimer >= g_pGame->GetHUD()->GetCVars()->hud_scannedExternalTime)
		{
			m_bScannedExternally = false;
		}
		else
		{			
			float decay = 2.0f;

			CHUD* pHUD = g_pGame->GetHUD();
			if(pHUD)
			{
				if(CHUDCVars* pCVars = pHUD->GetCVars())
				{					
					decay = pCVars->hud_style_InterferenceDecay * frameTime;
				}
			}

			const float fRandomInterference = m_fCurrentRandomInterference * (1.0f + decay);

			CHudInterferenceGameEffect* pHudInterferenceGameEffect = g_pGame->GetHudInterferenceGameEffect();
			if(pHudInterferenceGameEffect)
			{
				pHudInterferenceGameEffect->SetInterference(fRandomInterference, false);
			}
			m_fCurrentRandomInterference = fRandomInterference;
		}
	}
}



void CHUD_BootSystem::AddBootableSystem(IHUDAsset* pAsset, const char* name, const char* original, const char* boot, const char* malfunction, const float timeBoot, const char* destroy, const float timeDestroy)
{
	SBootableSystem system;
	system.m_timeBoot = timeBoot;
	system.m_timeDestroy = timeDestroy;
	system.m_name = name;

	if(boot && boot[0])
	{
		HUD_FLASHVAROBJ_REG(pAsset, boot, system.m_boot);
	}

	if(destroy && destroy[0])
	{
		HUD_FLASHVAROBJ_REG(pAsset, destroy, system.m_destroy);
	}

	if(original && original[0])
	{
		HUD_FLASHVAROBJ_REG(pAsset, original, system.m_original);
	}

	if(malfunction && malfunction[0])
	{
		HUD_FLASHVAROBJ_REG(pAsset, malfunction, system.m_malfunction);
	}

	m_systems.push_back(system);
}



void CHUD_BootSystem::BootAll(const EBootableSystemAction action)
{
	if (action != eBootAction_NormalState && m_hudStyle == eHUDStyle_Alien && !gEnv->bMultiplayer)
	{
		SetAmmoArea(false); // Need to switch off alien hud area since don't have animations for that
	}

	TBootableSystems::iterator it = m_systems.begin();
	TBootableSystems::iterator end = m_systems.end();
	for(; it!=end; ++it)
	{
		SBootableSystem* system = &(*it);
		Boot(system, action);
	}

	if(action != eBootAction_NormalState && action != eBootAction_Malfunction)
	{
		const bool isWarning = (action==eBootAction_Destroy);

		const int system = (isWarning ? eInfo_Warning : eInfo_Info);
		const char* msg = isWarning ? "@hud_suit_failure" : "@hud_suitreboot";
		SHUDEventWrapper::DisplayInfo( system, 2.0f, msg );
	}
}

void CHUD_BootSystem::BootSpecific(const char* systemName, const EBootableSystemAction action)
{
	TBootableSystems::iterator it = m_systems.begin();
	TBootableSystems::iterator end = m_systems.end();
	for(; it!=end; ++it)
	{
		SBootableSystem* bootSystem = &(*it);
		if (!strcmp(bootSystem->m_name, systemName))
		{
			if (action != eBootAction_NormalState && m_hudStyle == eHUDStyle_Alien && !gEnv->bMultiplayer)
			{
				SetAmmoArea(false); // Need to switch off alien hud area since don't have animations for that
			}

			Boot(bootSystem, action);
			return;
		}
	}
}

void CHUD_BootSystem::Boot(SBootableSystem* system, const EBootableSystemAction action)
{
	switch(action)
	{
	case eBootAction_NormalState:
		{
			if(system->m_boot)
			{
				system->m_boot->SetVisible(false);
				system->m_boot->GotoAndStop(1);
			}
			if(system->m_destroy)
			{
				system->m_destroy->SetVisible(false);
				system->m_destroy->GotoAndStop(1);
			}
			if(system->m_malfunction)
			{
				system->m_malfunction->SetVisible(false);
				system->m_malfunction->GotoAndStop(1);
			}
			if(system->m_original)
			{
				system->m_original->SetVisible(true);
			}
			system->m_animating = eBootAction_NormalState;
		}
		break;
	case eBootAction_Boot:
		{
			if(system->m_boot)
			{
				system->m_boot->SetVisible(true);
				system->m_boot->GotoAndStop(2);
			}
			if(system->m_destroy)
			{
				system->m_destroy->SetVisible(false);
				system->m_destroy->GotoAndStop(1);
			}
			if(system->m_malfunction)
			{
				system->m_malfunction->SetVisible(false);
				system->m_malfunction->GotoAndStop(1);
			}
			if(system->m_original)
			{
				system->m_original->SetVisible(false);
			}
			if(system->m_original)
			{
				system->m_original->SetVisible(false);
			}
			system->m_animating = eBootAction_Boot;
		}
		break;
	case eBootAction_Destroy:
		{
			if(system->m_boot)
			{
				system->m_boot->SetVisible(false);
				system->m_boot->GotoAndStop(1);
			}
			if(system->m_destroy)
			{
				system->m_destroy->SetVisible(true);
				system->m_destroy->GotoAndStop(2);
			}
			if(system->m_malfunction)
			{
				system->m_malfunction->SetVisible(false);
				system->m_malfunction->GotoAndStop(1);
			}
			if(system->m_original)
			{
				system->m_original->SetVisible(false);
			}
			system->m_animating = eBootAction_Destroy;
		}
		break;
	case eBootAction_Malfunction:
		{
			if(system->m_boot)
			{
				system->m_boot->SetVisible(false);
				system->m_boot->GotoAndStop(1);
			}
			if(system->m_destroy)
			{
				system->m_destroy->SetVisible(false);
				system->m_destroy->GotoAndStop(1);
			}
			if(system->m_malfunction)
			{
				system->m_malfunction->SetVisible(true);
				system->m_malfunction->GotoAndStop(2);
			}
			if(system->m_original)
			{
				system->m_original->SetVisible(false);
			}
			system->m_animating = eBootAction_Malfunction;
		}
		break;
	case eBootAction_Hidden:
		{
			if(system->m_boot)
			{
				system->m_boot->SetVisible(false);
				system->m_boot->GotoAndStop(1);
			}
			if(system->m_destroy)
			{
				system->m_destroy->SetVisible(false);
				system->m_destroy->GotoAndStop(1);
			}
			if(system->m_original)
			{
				system->m_original->SetVisible(false);
			}
			system->m_animating = eBootAction_Hidden;
		}
		break;
	}
}

void CHUD_BootSystem::RefreshBootStates()
{
	TBootableSystems::iterator it = m_systems.begin();
	TBootableSystems::iterator end = m_systems.end();
	for(; it!=end; ++it)
	{
		SBootableSystem* system = &(*it);
		Boot(system, system->m_animating);
	}
}

void CHUD_BootSystem::SetAmmoArea(const bool bUseAlienHudVersion, const bool bHidden)
{
	IHUDAsset* pAsset = GetAsset("radar3d_style");
	IFlashVariableObject* pNormalAmmoArea = NULL;
	IFlashVariableObject* pAlienAmmoArea = NULL;

	HUD_FLASHVAROBJ_REG(pAsset, "Root_Ammo.HUD_Loader", pNormalAmmoArea);
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Ammo.AlienRoot_Ammo", pAlienAmmoArea);
	pNormalAmmoArea->SetVisible(!bUseAlienHudVersion && !bHidden);
	pAlienAmmoArea->SetVisible(bUseAlienHudVersion && !bHidden);
	HUD_FLASHOBJ_SAFERELEASE(pNormalAmmoArea);
	HUD_FLASHOBJ_SAFERELEASE(pAlienAmmoArea);
}

//////////////////////////////////////////////////////////////////////////
