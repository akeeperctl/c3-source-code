#include "StdAfx.h"
#include "HUD/Objects/HUD_InterestVideo.h"

#include "HUD/HUDAsset.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDTacticalInformations.h"
#include "HUD/HUDTypes.h"
#include "GameCVars.h"
#include "PersistantStats.h"
#include "HUD/HUDEventWrapper.h"
#include "HackingManager.h"
//#include "Effects/GameEffects/SceneBlurGameEffect.h"

//////////////////////////////////////////////////////////////////////////


CHUD_InterestVideo::CHUD_InterestVideo()
: m_dirty(eDF_None)
, m_visible(false)
, m_bVisorActive(false)
, m_pRootObject(NULL)
, m_videoObject(NULL)
, m_progressObject(NULL)
, m_fScanningAnimationTime(0.0f)
, m_fScanningAnimationTimer(0.0f)
, m_fVideoTime(0.0f)
, m_fVideoTimer(0.0f)
, m_videoPath("")
, m_entityClassName("")
{
}



CHUD_InterestVideo::~CHUD_InterestVideo()
{
}



void CHUD_InterestVideo::Init()
{
	IHUDAsset* pAsset = GetAsset("interestvideo");
	HUD_FLASHVAROBJ_REG(pAsset, "_root", m_pRootObject);
	HUD_FLASHVAROBJ_REG(pAsset, "VideoplayerRoot.I0", m_videoObject);
	m_videoObject->GotoAndStop(1);
	HUD_FLASHVAROBJ_REG(pAsset, "VideoplayerRoot.I0.VideoProgress", m_progressObject);
	
}



void CHUD_InterestVideo::PreDelete()
{
	StopAll();

	HUD_FLASHOBJ_SAFERELEASE(m_pRootObject);
	HUD_FLASHOBJ_SAFERELEASE(m_videoObject);
	HUD_FLASHOBJ_SAFERELEASE(m_progressObject);
}



void CHUD_InterestVideo::OnHUDEvent(const SHUDEvent& event)
{
	switch (event.eventType)
	{
	case eHUDEvent_OnScanningStart:
		{
			const EntityId scanningEntity = (EntityId)event.GetData(0).GetInt();
			CRY_ASSERT(scanningEntity != 0);
			const float fScanningTime = event.GetData(1).GetFloat();
			PlayScanningAnim(fScanningTime);

			// Shouldn't happen since set with the oncenterentity changed but could be triggered from a flownode incorrectly
			// But just in case
			if (m_entity != scanningEntity) 
			{
				PlayVideo(scanningEntity, fScanningTime);
			}
		}
		break;
	case eHUDEvent_OnScanningStop:
		{
			StopAll();
		}
		break;
	case eHUDEvent_OnCenterEntityScannableChanged:
		{
			if (m_bVisorActive)
			{
				StopAll();
				const EntityId centerEntity = static_cast<const EntityId>(event.GetData(0).GetInt());
				if (centerEntity != 0)
				{
					const float fDelayTime = gEnv->bMultiplayer ? g_pGameCVars->pl_TacticalScanDurationMP : g_pGameCVars->pl_TacticalScanDuration;
					PlayVideo(centerEntity, fDelayTime);
				}		
			}
		}
		break;
	case eHUDEvent_OnVisorChanged:
		{
			m_bVisorActive = event.GetData(0).GetBool();

			if (!m_bVisorActive)
			{
				StopAll();
			}
		}
		break;
	case eHUDEvent_OnTimedHacking:
		{
			const CHackingManager::ETimedHackingEventType eventType = static_cast<CHackingManager::ETimedHackingEventType>(event.GetData(0).GetInt());
			if (eventType == CHackingManager::eETimedHackingEventType_Activate)
			{
				StopAll();
			}
		}
		break;
	case eHUDEvent_OnGameHacking:
		{
			const HackingGameEvent hackingGameEventType = (HackingGameEvent)event.GetData(0).GetInt();
			if (hackingGameEventType == eHGE_Start)
			{
				StopAll();
			}
		}
		break;
	}
}



void CHUD_InterestVideo::OnFSCommand(const char* command, const char* param)
{
	if(!stricmp(command, "interestVideoFinished"))
	{
		m_dirty |= eDF_StopAll;
		m_dirty &= ~eDF_Animation;
	}
}



void CHUD_InterestVideo::Update(float frameTime)
{
	if(m_visible)
	{
		if (m_fScanningAnimationTimer > 0.0f)
		{
			const float fScanningAnimationTimer = m_fScanningAnimationTimer - frameTime;
			if(fScanningAnimationTimer < 0.0f)
			{
				if (m_videoPath.empty())
				{
					StopAll();
				}
			}

			const float ratio = fScanningAnimationTimer / m_fScanningAnimationTime;
			m_progressObject->GotoAndStop(int_round((1.0f - ratio) * 100.0f));

			m_fScanningAnimationTimer = fScanningAnimationTimer;
		}

		if (m_fVideoTimer > 0.0f)
		{
			const float fVideoTimer = m_fVideoTimer - frameTime;
			if(fVideoTimer < 0.0f)
			{
				m_dirty |= eDF_Animation;
			}

			m_fVideoTimer = fVideoTimer;
		}
	}

	if(m_dirty & eDF_StopAll)
	{
		StopAll();
	}

	if(m_dirty & eDF_Animation)
	{
		if(m_visible)
		{
			m_videoObject->SetMember("MoviePath", m_videoPath.c_str());
			m_videoObject->GotoAndPlay("open");
			CAudioSignalPlayer::JustPlay("HUD_Hacking_HexagonOpenRight");

			CPersistantStats* pStats = g_pGame->GetPersistantStats();
			const char* collectibleId = m_entityClassName.c_str();
			if(!m_entityClassName.empty() && pStats && pStats->GetStat(collectibleId, EMPS_SPInterestVideoByName) == 0)
			{
				pStats->SetMapStat(EMPS_SPInterestVideoByName, collectibleId, eDatabaseStatValueFlag_Available);

				// Show hud unlock msg
				SHUDEventWrapper::DisplayInfo(eInfo_Info, 1.5f, "@hud_unlock_video");
				SHUDEventWrapper::PlayUnlockSound();
			}

// 			CSceneBlurGameEffect* pSceneBlurGameEffect = g_pGame->GetSceneBlurGameEffect();
// 			CRY_ASSERT(pSceneBlurGameEffect != NULL);
// 			pSceneBlurGameEffect->SetBlurAmountFromData(true, CSceneBlurGameEffect::eGameEffectUsage_InterestVideos);
		}
	}
	m_dirty = eDF_None;
}



void CHUD_InterestVideo::StopAll()
{
	StopVideo();
	m_fScanningAnimationTimer = 0.0f;
}



void CHUD_InterestVideo::StopVideo()
{
	if (m_pRootObject && m_videoObject)
	{
		m_videoObject->GotoAndStop(1);
		m_videoObject->Invoke0("vStop");
		m_fVideoTimer = 0.0f;
		m_entity = 0;
		m_videoObject->GotoAndStop(1);
		m_videoObject->SetVisible(false);
		m_visible = false;
		m_videoPath.clear();
		m_pRootObject->Invoke0("closeBrackets");
	}

// 	CSceneBlurGameEffect* pSceneBlurGameEffect = g_pGame->GetSceneBlurGameEffect();
// 	CRY_ASSERT(pSceneBlurGameEffect != NULL);
// 	pSceneBlurGameEffect->SetBlurAmountFromData(false, CSceneBlurGameEffect::eGameEffectUsage_InterestVideos);
}



void CHUD_InterestVideo::PlayVideo(const EntityId entity, const float fDelay)
{
	CRY_ASSERT(entity != 0);
	if (entity)
	{
		CHUDTacticalInformations* pTacInfo = g_pGame->GetHUD()->GetTacticalInfo();
		const STacticalInformation* pInfo = NULL;

		// First try to get from LookupName (i.e. from TacticalEntity)
		IEntity* pEntity = gEnv->pEntitySystem->GetEntity(entity);
		SmartScriptTable properties;
		if(pEntity && pEntity->GetScriptTable() && pEntity->GetScriptTable()->GetValue("Properties", properties))
		{
			ScriptAnyValue tacticalInfoAny;
			const char *description = NULL;
			bool bFound = properties->GetValueAny( "TacticalInfo", tacticalInfoAny );
			if (bFound && tacticalInfoAny.type==ANY_TTABLE)
			{
				bFound = tacticalInfoAny.table->GetValue( "LookupName", description );
				if (bFound)
				{
					pInfo = pTacInfo->GetByClass(description);
				}
			}
		}

		if (!pInfo) // Then try from entity
		{
			pInfo = pTacInfo->GetByEntityID(entity);
		}

		if(pInfo)
		{
			const CryFixedStringT<128>& videoPath = pInfo->m_videoPath;
			if (!videoPath.empty())
			{
				m_videoPath = videoPath.c_str();
				if(pEntity)
				{
					m_entityClassName = pInfo->m_database.c_str();
				}
				m_entity = entity;
				if (m_visible == false)
				{
					m_visible = true;
					m_videoObject->SetVisible(true);
					m_pRootObject->Invoke0("openBrackets");
				}

				m_fVideoTime = fDelay;
				m_fVideoTimer = fDelay;
			}
		}
	}
}



void CHUD_InterestVideo::PlayScanningAnim(const float fDelay)
{
	if (m_visible == false)
	{
		m_visible = true;
		m_videoObject->SetVisible(true);
	}

	m_fScanningAnimationTime = fDelay;
	m_fScanningAnimationTimer = fDelay;
}

//////////////////////////////////////////////////////////////////////////
