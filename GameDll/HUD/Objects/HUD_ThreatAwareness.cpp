#include "StdAfx.h"

#include "HUD_ThreatAwareness.h"
#include "HUD/IHUDAsset.h"

const static float k_maxTimeToShow = 2.f;

CHUD_ThreatAwareness::CHUD_ThreatAwareness()
: m_pAsset(NULL)
, m_pFlashObjRoot(NULL)
, m_pText(NULL)
, m_state(eTAS_off)
, m_mode(eTAM_threatDetected)
, m_enemiesTargeting(0)
, m_bTargetStuck(false)
{
	//...
}

CHUD_ThreatAwareness::~CHUD_ThreatAwareness()
{
	//...
}

void CHUD_ThreatAwareness::Init(void)
{
	m_pAsset = GetAsset("ThreatDetector");
	HUD_FLASHVAROBJ_REG( m_pAsset, "HUD_ThreatDetector", m_pFlashObjRoot );

	HUD_FLASHVAROBJ_REG( m_pAsset, "HUD_ThreatDetector.text.Text", m_pText );
}

void CHUD_ThreatAwareness::Update(float frameTime)
{
	if (m_bTargetStuck)
	{
		m_timeShown = 0.f;
		m_mode = eTAM_targetStuck;
		m_pText->SetText("@mp_target_stuck");
		m_bTargetStuck = false;
		m_state = eTAS_intro;
		m_pFlashObjRoot->GotoAndPlay("intro");
	}

	switch(m_state)
	{
	case eTAS_off:
		{
			if (m_enemiesTargeting > 0)
			{
				m_mode = eTAM_threatDetected;
				m_pText->SetText("@mp_threat_detected");
				m_state = eTAS_intro;
				m_pFlashObjRoot->GotoAndPlay("intro");
			}
		}
		break;
	case eTAS_idle:
		{
			if ((m_mode == eTAM_threatDetected)
				&& (m_enemiesTargeting == 0))
			{
				m_state = eTAS_outro;
				m_pFlashObjRoot->GotoAndPlay("outro");
			}
			else if (m_mode == eTAM_targetStuck)
			{
				m_timeShown += frameTime;
				if (m_timeShown >= k_maxTimeToShow)
				{
					m_state = eTAS_outro;
					m_pFlashObjRoot->GotoAndPlay("outro");
				}
			}
		}
		break;
	}
}

void CHUD_ThreatAwareness::Draw()
{
	if (m_state !=  eTAS_off)
	{
			m_pAsset->Draw();
	}
}

void CHUD_ThreatAwareness::OnHUDEvent(const SHUDEvent& hudEvent)
{
	switch(hudEvent.eventType)
	{
	case eHUDEvent_LocalPlayerTargeted:
		{
			bool value = hudEvent.GetData(0).GetBool();
			if (value)
			{
				++m_enemiesTargeting;
			}
			else
			{
				--m_enemiesTargeting;
			}
		}
		break;
	case eHUDEvent_OnTargetStuck:
		{
			m_bTargetStuck = true;
		}
		break;
	}
}

void CHUD_ThreatAwareness::PreDelete(void)
{
	HUD_FLASHOBJ_SAFERELEASE(m_pFlashObjRoot);
	HUD_FLASHOBJ_SAFERELEASE(m_pText);
}

void CHUD_ThreatAwareness::OnFSCommand( const char* command, const char* param )
{
	if (stricmp(command, "mp_threat_detector_idle")==0)
	{
		m_state = eTAS_idle;
	}
	else if (stricmp(command, "mp_threat_detector_off")==0)
	{
		m_state = eTAS_off;
	}
}
