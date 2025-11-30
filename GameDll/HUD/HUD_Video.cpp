#include "StdAfx.h"
#include "HUD_Video.h"
#include "HUD/HUDDefines.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDUtils.h"

//////////////////////////////////////////////////////////////////////////

#define VUMETER_UPDATE_RATE 0.1f
#define VUMETER_ADDITIONAL_UPDATE_TIME 1.1f

//////////////////////////////////////////////////////////////////////////


CHUD_Video::CHUD_Video()
: m_objectRoot(NULL)
, m_objectIntercept(NULL)
, m_objectBar(NULL)
, m_pAlienPluginInfo(NULL)
, m_pMoodManager(NULL)
, m_viewTimer(0.0f)
, m_closeTimer(0.0f)
, m_updateTimer(0.0f)
, m_categoryAdded(false)
, m_dirtyFlags(eDF_None)
, m_curValue(0.0f)
, m_faceName(L"")
, m_isIntercept(false)
, m_bAlienPluginShowing(false)
, m_hudStyle(eHUDStyle_Normal)
, m_pSoundVolumeCVar(NULL)
{
}



CHUD_Video::~CHUD_Video()
{
}



void CHUD_Video::Init()
{
	IHUDAsset* pAsset = GetAsset("transmissions");
	HUD_FLASHVAROBJ_REG( pAsset, "Root_Video", m_objectRoot);
	HUD_FLASHVAROBJ_REG( pAsset, "Root_Video.Intercept", m_objectIntercept);
	HUD_FLASHVAROBJ_REG( pAsset, "Root_Video.Bar", m_objectBar);

	HUD_FLASHVAROBJ_REG( pAsset, "Root_Plugin_Informations", m_pAlienPluginInfo);

	m_pSoundVolumeCVar = gEnv->pConsole->GetCVar("s_DialogVolume");
}



void CHUD_Video::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_objectRoot);
	HUD_FLASHOBJ_SAFERELEASE(m_objectIntercept);
	HUD_FLASHOBJ_SAFERELEASE(m_objectBar);

	HUD_FLASHOBJ_SAFERELEASE(m_pAlienPluginInfo);
	m_pSoundVolumeCVar = NULL;
}



void CHUD_Video::OnHUDEvent(const SHUDEvent& event)
{
	switch (event.eventType)
	{
	case eHUDEvent_OnRadioReceived:
		{
			const char* name = static_cast<const char*>(event.GetData(0).GetPtr());
			const float time = event.GetData(1).GetFloat();
			const bool isIntercept = event.GetData(2).GetBool();
			OnRadioReceived(name, time, isIntercept);
		}
		break;
	case eHUDEvent_OnPreHUDStyleChanged :
		{
			EHUDStyle newStyle = (EHUDStyle)event.GetData(0).GetInt();
			SetHUDStyle(newStyle);
		}
		break;
	default:
		HUDWarning( "[HUD] Unknown HUD event received in CHUD_Video.");
		break;
	}
}



void CHUD_Video::Update(float frameTime)
{
	float updateTimer = m_updateTimer;

	float viewTimer = m_viewTimer;
	if(viewTimer>0.0f)
	{
		viewTimer -= frameTime;
		updateTimer -= frameTime;

		UpdateVUMeterValue();

		if(updateTimer<=0.0f)
		{
			UpdateVUMeterFlash();
			updateTimer = VUMETER_UPDATE_RATE;
			m_curValue = 0.0f;
		}

		if(viewTimer<=0.0f)
		{
			m_closeTimer = 1.0f;
			SetVUMeterCategory(false);
		}
		m_viewTimer = viewTimer;
		m_updateTimer = updateTimer;
	}

	float closeTimer = m_closeTimer;
	if(closeTimer>0.0f)
	{
		closeTimer -= frameTime;
		if(closeTimer<=0.0f)
		{
			m_faceName.clear();
			m_dirtyFlags |= eDF_Face;
		}
		m_closeTimer = closeTimer;
	}

	if (m_dirtyFlags & eDF_Face)
	{
		const bool visible = m_faceName.size() > 0;
		if(visible)
		{
			m_objectRoot->SetMember("IncomingName", m_faceName.c_str());
			m_objectRoot->Invoke0("updateFace");
			if(m_objectIntercept)
			{
				m_objectIntercept->SetVisible(m_isIntercept);
			}
			
			SetVisible(true);
		}
		else
		{
			if (m_hudStyle != eHUDStyle_Alien)
			{
				SetVisible(false);
			}
			else // After video finished, ok to show alien info again
			{
				SetShowAlienInfo(true);
			}
		}
	}

	if (m_hudStyle == eHUDStyle_Alien)
	{
		if (m_viewTimer <= 0.0f && m_closeTimer <= 0.0f) // Safe to set
		{
			if (!m_bAlienPluginShowing)
			{
				SetVisible(true);
				SetShowAlienInfo(true);
			}

			if (m_dirtyFlags & eDF_AlienInfoAnim)
			{
				m_pAlienPluginInfo->GotoAndPlay(2);

				m_dirtyFlags &= ~eDF_AlienInfoAnim; // Only plays once, regardless of video
			}
		}
	}
}



void CHUD_Video::StateActivated(const bool active)
{
	if(!active)
	{
		SetShowAlienInfo(false);
		SetVisible(false);
	}
	else if(m_viewTimer>0.0f)
	{
		SetVisible(true);
	}
}

void CHUD_Video::OnRadioReceived(const char* name, const float time, const bool isIntercept)
{
	CryFixedStringT<32> tmp("");
	tmp.Format("@%s", name);
	m_faceName = CHUDUtils::LocalizeStringW(tmp.c_str());

	m_closeTimer = 0.0f;
	m_viewTimer = max(time, 1.0f) + VUMETER_ADDITIONAL_UPDATE_TIME;

	m_isIntercept = isIntercept;
	
	m_dirtyFlags |= eDF_Face;
	SetVUMeterCategory(true);
	SetShowAlienInfo(false);
}



void CHUD_Video::SetVUMeterCategory(const bool add)
{
	/*if(m_categoryAdded == add)
		return;

	m_categoryAdded = add;

	if(!gEnv->pAudioSystem)
		return;

	ISoundMoodManager* pMoodMgr = gEnv->pAudioSystem->GetIMoodManager();
	if(!pMoodMgr)
		return;

	IMood* pMood = pMoodMgr->GetMixMoodPtr();
	if(!pMood)
		return;

	ICategory* pCategory = pMood->GetCategory("dialog");
	if(!pCategory)
		return;

	if(add)
	{
		pMoodMgr->AddVUListenerCategory(pCategory);
		m_pMoodManager = pMoodMgr;
	}
	else
	{
		pMoodMgr->RemoveVUListenerCategory(pCategory);
		m_pMoodManager = NULL;
	}*/

}



void CHUD_Video::UpdateVUMeterFlash()
{
	const float volumeMultiplier = m_pSoundVolumeCVar->GetFVal();
	const int val = 1 + int_round(clamp_tpl(m_curValue*200.0f, 0.0f, 109.0f) * (volumeMultiplier!=0.0f ? __fres(volumeMultiplier) : 1.0f));
	m_objectBar->GotoAndStop(val);
}


void CHUD_Video::UpdateVUMeterValue()
{
	/*if(!m_pMoodManager || !m_categoryAdded)
		return;

	const float left = m_pMoodManager->GetWaveDataMaxAmplitude(0);
	const float right = m_pMoodManager->GetWaveDataMaxAmplitude(1);

	const float average = (left + right) * 0.5f;

	if(average > m_curValue)
	{
		m_curValue = average;
	}*/
}


void CHUD_Video::SetHUDStyle(const EHUDStyle hudStyle)
{
	CRY_ASSERT(hudStyle < eHUDStyle_NUMSTYLES);

	if (m_hudStyle != hudStyle)
	{
		m_hudStyle = hudStyle;

		if (hudStyle == eHUDStyle_Alien)
		{
			m_dirtyFlags |= eDF_AlienInfoAnim;
		}
		else
		{
			m_dirtyFlags &= ~eDF_AlienInfoAnim; // Just in case hasn't played yet
			SetShowAlienInfo(false);
			if (m_viewTimer <= 0.0f && m_closeTimer <= 0.0f) // Safe to set
			{
				SetVisible(false);
			}
		}
	}
}


void CHUD_Video::SetShowAlienInfo(const bool bShow)
{
	if (m_bAlienPluginShowing == bShow)
		return;

	m_bAlienPluginShowing = bShow;

	if (bShow)
	{
		m_objectRoot->SetVisible(false);
		m_pAlienPluginInfo->SetVisible(true);
	}
	else
	{
		m_objectRoot->SetVisible(true);
		m_pAlienPluginInfo->SetVisible(false);
	}
}

//////////////////////////////////////////////////////////////////////////