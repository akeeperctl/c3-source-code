#include "StdAfx.h"
#include "HUD_InfoSystems.h"
#include "HUD/IHUDAsset.h"

#include "HUD/HUDUtils.h"
#include "Player.h"
#include "HUD/HUDCVars.h"

//////////////////////////////////////////////////////////////////////////


CHUD_InfoSystems *CHUD_InfoSystems::s_singleton=NULL;

CHUD_InfoSystems::CHUD_InfoSystems()
: m_active(true)
{
	CRY_ASSERT_MESSAGE(s_singleton == NULL, "CHUD_InfoSystems() s_singleton isn't NULL!!!");
	s_singleton = this;

	for(int i=0; i<eInfo_NumSystems; ++i)
	{
		m_infos[i].m_object = NULL;
		m_infos[i].m_timer = 0.0f;
		m_infos[i].m_cgf = NULL;
		m_infos[i].m_visible = false;
		m_infos[i].m_dirtyFlags = CHUD_InfoSystems::eDF_None;
		m_infos[i].m_priority = eInfoPriority_Low;
	}
}



CHUD_InfoSystems::~CHUD_InfoSystems()
{
	CRY_ASSERT_MESSAGE(s_singleton == this, "~CHUD_InfoSystems() s_singleton isn't = this!!!");
	if (s_singleton == this)
	{
		s_singleton = NULL;
	}
}



void CHUD_InfoSystems::Init()
{
	IHUDAsset* pIncomingComsAsset = GetAsset("IncommingComs");
	HUD_FLASHVAROBJ_REG(pIncomingComsAsset, "Incoming_Comms", m_infos[eInfo_Info].m_object);
	m_infos[eInfo_Info].m_cgf = pIncomingComsAsset;
	m_infos[eInfo_Info].m_membername = "vIncoming_Comms";

	IHUDAsset* pWarningsAsset = GetAsset("Warnings");
	HUD_FLASHVAROBJ_REG(pWarningsAsset, "LowAmmunitionDisplay", m_infos[eInfo_Warning].m_object);
	m_infos[eInfo_Warning].m_cgf = pWarningsAsset;
	m_infos[eInfo_Warning].m_membername = "SuitWarning";
	
	ClearAllSystems();
}



void CHUD_InfoSystems::PreDelete()
{
	for(int i=0; i<eInfo_NumSystems; ++i)
	{
		HUD_FLASHOBJ_SAFERELEASE(m_infos[i].m_object);
	}
}



void CHUD_InfoSystems::Update(float frameTime)
{
	for(int i=0; i<eInfo_NumSystems; ++i)
	{
		const EInfoSystem curSystem = (EInfoSystem)i;

		CHUD_InfoSystems::SInfo& info = m_infos[i];
		float timer = info.m_timer;
		
		if(timer > 0.0f) /* if the timer is greater than 0 then this system is active. */
		{
			timer -= frameTime;

			eDirtyFlags dirtyflags = (eDirtyFlags)info.m_dirtyFlags;
			
			if( (timer <= 0.0f) && (dirtyflags!=eDF_Show) ) /* timer has ended but not explicitly marked for show */
			{
				// timer has counted down, hide that bad boy
				dirtyflags = eDF_Hide;
			}
			
			switch( dirtyflags )
			{
				case eDF_Hide :
				{
					SetSystemVisible(i, false);
					dirtyflags = eDF_None;
				}
				break;
				case eDF_Show :
				{
					SetSystemVisible(i, true);
					dirtyflags = eDF_None;
				}
				break;
			}

			info.m_dirtyFlags = (TDirtyFlags)dirtyflags;
			info.m_timer = timer;
		}
		else
		{
			SetSystemVisible(i, false);
		}
	}
}

void CHUD_InfoSystems::ClearAllSystems()
{
	//clear content
	for(int i=0; i<eInfo_NumSystems; ++i)
	{
		CHUD_InfoSystems::SInfo& info = m_infos[i];
		float timer = info.m_timer;
		if(timer > 0.0f)
		{
			SetSystemVisible(i, false);
			info.m_timer = 0.0f;
		}
	}
}



void CHUD_InfoSystems::OnHUDEvent(const SHUDEvent& event)
{
	switch(event.eventType)
	{
	case eHUDEvent_InfoSystemsEvent:
		{
			const int system = event.GetData(0).GetInt();
			const float time = event.GetData(1).GetFloat();
			const char* info = static_cast<const char*>(event.GetData(2).GetPtr());
			const char* param1 = NULL;
			const char* param2 = NULL;
			const char* param3 = NULL;
			const char* param4 = NULL;
			EInfoSystemPriority priority = eInfoPriority_Low;
			if(event.GetDataSize()>3)
			{
				param1 = static_cast<const char*>(event.GetData(3).GetPtr());
				if(event.GetDataSize()>4)
				{
					param2 = static_cast<const char*>(event.GetData(4).GetPtr());
					if(event.GetDataSize()>5)
					{
						param3 = static_cast<const char*>(event.GetData(5).GetPtr());
						if(event.GetDataSize()>6)
						{
							param4 = static_cast<const char*>(event.GetData(6).GetPtr());
						}
							if(event.GetDataSize()>7)
							{
								priority = (EInfoSystemPriority)event.GetData(7).GetInt();
							}
					}
				}
			}
			Add(system, time, info, param1, param2, param3, param4, priority);
		}
		break;
	case eHUDEvent_OnEndActivateNewState:
		// show systems still counting down, hide others.
		for(int i=0; i<eInfo_NumSystems; ++i)
		{
			CHUD_InfoSystems::SInfo& info = m_infos[i];
			const bool show = (info.m_timer>0.0f) ; // is still counting down
			SetSystemVisible(i, show&&m_active);
		}
		break;
	case eHUDEvent_OnInitLocalPlayer:
		{
			ClearAllSystems();
		}
		break;
	case eHUDEvent_ShowNoAmmoWarning:
		{
			CHUD* pHUD = g_pGame->GetHUD();
			if (pHUD)
			{
				const float displayTime = gEnv->bMultiplayer ? pHUD->GetCVars()->hud_warningDisplayTimeMP : pHUD->GetCVars()->hud_warningDisplayTimeSP;
				Add(eInfo_Warning, displayTime, "@hud_out_of_ammo", NULL, NULL, NULL, NULL, eInfoPriority_Low);
			}
		}
		break;
	case eHUDEvent_OnScannedExternally:
		{
			CHUD* pHUD = g_pGame->GetHUD();
			if (pHUD)
			{
				const float displayTime = pHUD->GetCVars()->hud_scannedExternalTime;
				Add(eInfo_Warning, displayTime, "@hud_scanned_external", NULL, NULL, NULL, NULL, eInfoPriority_Low);
			}
		}
		break;
	case eHUDEvent_OnHitEMP:
		{
			CHUD* pHUD = g_pGame->GetHUD();
			if (pHUD)
			{
				const float displayTime = pHUD->GetCVars()->hud_hitEMPTime;
				Add(eInfo_Warning, displayTime, "@hud_hit_emp", NULL, NULL, NULL, NULL, eInfoPriority_Low);
			}
		}
		break;
	default:
		{
			HUDWarning( "[HUD] Unknown HUD event received in CHUD_InfoSystems.");
		}
	}
}



void CHUD_InfoSystems::Add(const int system, const float time, const char* info, const char* param1, const char* param2, const char* param3, const char* param4, const EInfoSystemPriority priority)
{
	assert(system < eInfo_NumSystems);
	if (system == eInfo_Warning)
	{
		CPlayer *pLocalPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
		const bool inNetLimbo = pLocalPlayer && pLocalPlayer->InNetLimbo();
		if (inNetLimbo)
		{
			// Ignore all updates while we're in net limbo (to avoid multiple systems fighting over the hud)
			return;
		}
	}

	if(priority>m_infos[system].m_priority)
	{
		return;
	}

	if(!info || time<=0.0f)
	{
		m_infos[system].m_dirtyFlags = (TDirtyFlags)eDF_Hide;
		m_infos[system].m_timer = 0.f;
		return;
	}

	IFlashVariableObject* object = m_infos[system].m_object;
	if(object)
	{
		// Hack, when receiving story database items, some strings get cutoff due to text being too long
		// Can't change localization data at this time to fix this and can't use 2 lines display so manually get rid
		// of characters instead of localizing the parameter (i.e. DOWNLOADED INTEL: %1 becomes DOWNLOADED INTEL)
		if (strcmp(info, "@hud_unlock_email") == 0)
		{
			wstring localized = CHUDUtils::LocalizeStringW(info);

			// All languages only have 1 colon in it, so ignore everything after it
			string::size_type colonPos;
			colonPos = localized.find(L':');
			if (colonPos != string::npos)
			{
				localized = localized.substr(0, colonPos);
			}
			else // Failed on normal colon (Chinese and Japanese use a special colon, try it)
			{
				colonPos = localized.find(0xFF1A);
				if (colonPos != string::npos)
				{
					localized = localized.substr(0, colonPos);
				}
				else // Fallback to localizing parameter to avoid unlocalized characters
				{
					localized = CHUDUtils::LocalizeStringW(info, param1, param2, param3, param4);
				}
			}

			object->SetMember(m_infos[system].m_membername.c_str(), SFlashVarValue(localized.c_str()));
		}
		else
		{
			const wchar_t* localized = CHUDUtils::LocalizeStringW(info, param1, param2, param3, param4);
			object->SetMember(m_infos[system].m_membername.c_str(), SFlashVarValue(localized));
		}
	}

	if(m_infos[system].m_timer <= 0.0f)
	{
		m_infos[system].m_dirtyFlags = (TDirtyFlags)eDF_Show;
	}

	m_infos[system].m_timer = time;
	m_infos[system].m_priority = priority;
}



void CHUD_InfoSystems::SetSystemVisible(const int system, const bool visible)
{
	if( gEnv->bMultiplayer )
	{
		IActor* pActor = g_pGame->GetIGameFramework()->GetClientActor();
		if(visible && pActor != NULL && pActor->IsDead())
		{
			// don't need to show info systems when dead/dying.
			return;
		}
	}

	m_infos[system].m_visible = visible;

	IFlashVariableObject* object = m_infos[system].m_object;
	if(object)
	{
		object->SetVisible(visible);
	}

	IHUDAsset* pAsset = m_infos[system].m_cgf;
	if( pAsset )
	{
		pAsset->SetVisible(visible);
	}

	if(!visible)
	{
		m_infos[system].m_priority = eInfoPriority_Low;
	}
}



void CHUD_InfoSystems::StateActivated(const bool active)
{
	m_active = active;
}


//////////////////////////////////////////////////////////////////////////
