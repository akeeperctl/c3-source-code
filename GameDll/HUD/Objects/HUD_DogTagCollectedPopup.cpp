#include "StdAfx.h"

#include "HUD_DogTagCollectedPopup.h"

#include "HUD/HUDCVars.h"
#include "Game.h"
#include "GameRules.h"
#include "GameRulesModules/IGameRulesStateModule.h"
#include "GameRulesModules/IGameRulesPlayerStatsModule.h"
#include "PlayerProgression.h"
#include "Utility/CryWatch.h"
#include "Utility/StringUtils.h"

#if 0

#define DBG_TOGGLE_VIS_CYCLE	0
#define DBG_TOGGLE_VIS_OWN		0
#define DBG_TOGGLE_VIS				(!defined(_RELEASE) && (DBG_TOGGLE_VIS_CYCLE || DBG_TOGGLE_VIS_OWN))
#if DBG_TOGGLE_VIS
static void S_Dbg_ToggleVisUpdate(const int state, float frameTime);
#endif

static const SFlashVarValue  s_undefFlashVarValDogTag = SFlashVarValue::CreateUndefined();

CHUD_DogTagCollectedPopup::CHUD_DogTagCollectedPopup()
{
	m_tagInfo.Clear();

	m_pAsset = NULL;
}

void CHUD_DogTagCollectedPopup::Init( void )
{
	m_pAsset = GetAsset("DogTagCollectedPopup");
	CRY_ASSERT_MESSAGE(m_pAsset!=CHUD::s_pHUDAssetNULL, "'Dog Tag Collected Popup' flash asset not loaded, but trying to init!");

	m_dogTagFlashObj.reset(new CDogTagFlashObject());
	m_dogTagFlashObj->InitWithPath(m_pAsset->GetFlashPlayer(), "");
	m_dogTagFlashObj->RegisterForHUDEvents();
}

void CHUD_DogTagCollectedPopup::PreDelete( void )
{
	m_dogTagFlashObj.reset();
}

void CHUD_DogTagCollectedPopup::Update( float frameTime )
{
#if DBG_TOGGLE_VIS
	S_Dbg_ToggleVisUpdate(m_state, frameTime);
#endif

	/*
	{
		SFlashVarValue  val = s_undefFlashVarValDogTag;
		m_vo_Front->GetMember("m_rank", val);
		CryWatch("m_rank ----> '%s'", val.GetConstStrPtr());
	}
	*/

	m_dogTagFlashObj->Update(frameTime);

	m_pAsset->Update( frameTime );
}

void CHUD_DogTagCollectedPopup::Draw( void )
{
	m_pAsset->Draw();
}

void CHUD_DogTagCollectedPopup::OnHUDEvent( const SHUDEvent& event )
{
	switch (event.eventType)
	{
	case eHUDEvent_OnInitLocalPlayer:
		{
			CryLog("[tlh] CHUD_DogTagCollectedPopup::OnHUDEvent: eHUDEvent_OnInitLocalPlayer: preloading textures");

			m_dogTagFlashObj->PreloadTextures();

			break;
		}
	case eHUDEvent_OnDogTagCollected:
		{
			if (!g_pGame->GetHUD()->GetCVars()->hud_dogtagsHUDPopupEnable)
			{
				CryLog("[tlh] CHUD_DogTagCollectedPopup::OnHUDEvent: eHUDEvent_OnDogTagCollected: ignoring event because hud_dogtagsHUDPopupEnable cvar is not set");
				break;
			}

			if (m_dogTagFlashObj->IsHidden())
			{
				const CDogtag::STagInfo*  eventTagInfo = (CDogtag::STagInfo*) event.GetData(0).GetPtr();
				CRY_ASSERT(eventTagInfo);
				memcpy(&m_tagInfo, eventTagInfo, sizeof(m_tagInfo));

				CryLog("CHUD_DogTagCollectedPopup::OnHUDEvent: eHUDEvent_OnDogTagCollected: collected tag, owner '%s'", m_tagInfo.m_ownerName);

				m_dogTagFlashObj->SetupTimings( g_pGame->GetHUD()->GetCVars()->hud_dogtagsHUDPopupDurationOn, g_pGame->GetHUD()->GetCVars()->hud_dogtagsHUDPopupDurationWait );
				m_dogTagFlashObj->ShowDogtag(m_tagInfo, true, false, true, false);
			}
			else
			{
				CRY_ASSERT_MESSAGE(0, "[tlh] TODO trying to display a dog tag when there's one already displaying, maybe queue additional tags if that's what design want?");
			}

			break;
		}
	case eHUDEvent_OnShowPlayerDogTag:
		{
			const EntityId entId = static_cast<const EntityId>( event.GetData(0).GetInt() ) ;

			CDogtag::STagInfo dogTagInfo;
			dogTagInfo.AssignFromEntity( entId );

			m_dogTagFlashObj->SetupTimings( g_pGame->GetHUD()->GetCVars()->hud_dogtagsHUDPopupDurationOn, g_pGame->GetHUD()->GetCVars()->hud_dogtagsHUDPopupDurationWait );
			m_dogTagFlashObj->ShowDogtag( dogTagInfo, true, true, false, false);			
			break;
		}
	case eHUDEvent_OnSpawn : // fall through intentional
	case eHUDEvent_OnHidePlayerDogTag:
		m_dogTagFlashObj->HideDogtag(false);
		break;
	}
}

#if DBG_TOGGLE_VIS
static void S_Dbg_ToggleVisUpdate(const int state, float frameTime)
{
	if (state == /*eState_Hidden*/0)
	{
		static float  dbgtimer = 0.f;
		dbgtimer += frameTime;
		if (dbgtimer > 3.f)
		{
			dbgtimer = 0.f;

#if DBG_TOGGLE_VIS_CYCLE
			static int  sstyle = CHUD_DogTagCollectedPopup::eDTSS_INVALID;
			sstyle++;
			if (sstyle >= CHUD_DogTagCollectedPopup::eDTSS_NUM)
				sstyle = 0;

			CDogtag::STagInfo  dbginfo;
			dbginfo.Clear();
			strcpy(dbginfo.m_clanName, "TLH");
			dbginfo.m_currentSkinStyle = sstyle;

			switch (dbginfo.m_currentSkinStyle)
			{
			case CHUD_DogTagCollectedPopup::general:
				strcpy(dbginfo.m_ownerName, "awkward_ghost");
				dbginfo.m_currentSkin = 10;
				break;
			case CHUD_DogTagCollectedPopup::mystery:
				strcpy(dbginfo.m_ownerName, "WWWWWWWWWWWWWWWW");
				dbginfo.m_currentSkin = 10;
				break;
			case CHUD_DogTagCollectedPopup::medals:
				strcpy(dbginfo.m_ownerName, "Bob");
				dbginfo.m_currentSkin = 10;
				break;
			case CHUD_DogTagCollectedPopup::awards:
				strcpy(dbginfo.m_ownerName, "I_Have_Long_Name");
				dbginfo.m_currentSkin = 10;
				break;
			default:
				CRY_ASSERT(0);
			}

			dbginfo.m_progressArmour = 1;
			dbginfo.m_progressStealth = 3;
			dbginfo.m_progressDefault = 4;
			dbginfo.m_rank = 6;
#elif DBG_TOGGLE_VIS_OWN
			CDogtag::STagInfo  dbginfo;
			dbginfo.AssignFromEntity(gEnv->pGame->GetIGameFramework()->GetClientActorId());
			dbginfo.m_localPlayer = true;
#endif
		}
	}
}
#endif
#endif