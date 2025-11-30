#include "StdAfx.h"
#include "HUD_ObjectiveDisplay.h"

#include "HUD/HUDEventWrapper.h"
#include "HUD/HUDMissionObjectiveSystem.h"
#include "HUD/HUDDefines.h"
#include "HUD/HUDTypes.h"
#include "HUD/HUDUtils.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDCVars.h"

#include "Audio/AudioSignalPlayer.h"

#include "StatsRecordingMgr.h"

static const float OBJECTIVE_DISPLAY_TIME = 10.f;
static const float FADE_OUT_TIME = 0.5f;

//////////////////////////////////////////////////////////////////////////


CHUD_ObjectiveDisplay::CTypeWriter::CTypeWriter()
: m_state(eTWS_Hidden)
, m_prevRatio(0)
, m_timer(0.0f)
, m_chunk(L"")
, m_final(L"")
, m_typingTime(3.0f)
, m_displayingTime(3.0f)
, m_objectiveStatus(CHUDMissionObjective::FIRST)
{
	m_typWriterSoundLoop.SetSignal("HUD_TypeWriterSound");
}



CHUD_ObjectiveDisplay::CTypeWriter::~CTypeWriter()
{
	//m_typWriterSoundLoop.Stop();
}



bool CHUD_ObjectiveDisplay::CTypeWriter::IsValid()
{
	return m_state != eTWS_Hidden;
}



void CHUD_ObjectiveDisplay::CTypeWriter::Start(const char* objective, const char* prefix, uint16* dirtyPtr, const float typingTime, const float displayingTime, const int objectiveStatus)
{
	m_objective = CHUDUtils::LocalizeStringW(objective);
	m_objective.replace(L"\n", L"");

	m_prefix = CHUDUtils::LocalizeStringW(prefix, "%1");
	
	m_final = CHUDUtils::LocalizeStringW(prefix, objective);
	m_final.replace(L"\n", L"");

	m_timer = 0.0f;
	m_state = eTWS_Typing;
	m_dirtyPtr = dirtyPtr;
	m_typingTime = typingTime;
	m_displayingTime = displayingTime;
	m_objectiveStatus = objectiveStatus;

	//m_typWriterSoundLoop.Play();
}



void CHUD_ObjectiveDisplay::CTypeWriter::Update(const float frameTime)
{
	if(!IsValid())
		return;

	switch(m_state)
	{
	case eTWS_Typing:
		{
			const float current = min(m_timer + frameTime, m_typingTime);

			const size_t length = m_objective.size();
			const size_t ratio = int_round((current * __fres(m_typingTime)) * (float)length);
			
			if(m_prevRatio != ratio)
			{
				m_chunk = m_prefix.c_str();
				m_chunk.replace(L"%1", m_objective.substr(0, ratio).c_str());
				m_prevRatio = ratio;
				(*m_dirtyPtr) |= eDF_CenterText;
			}

			if(current >= m_typingTime)
			{
				m_timer = 0.0f;
				m_state = eTWS_Displaying;
				//m_typWriterSoundLoop.Stop();
			}
			else
			{
				m_timer = current;
			}
		}
		break;
	case eTWS_Displaying:
		{
			const float current = min(m_timer + frameTime, m_displayingTime);
			if(current >= m_displayingTime)
			{
				m_timer = 0.0f;
				m_state = eTWS_Hidden;
				m_objective.clear();
				m_prefix.clear();
				m_chunk.clear();
				m_final.clear();
				(*m_dirtyPtr) |= eDF_CenterText | eDF_TypeWriterDone;
			}
			else
			{
				m_timer = current;
			}
		}
		break;
	}
}


//////////////////////////////////////////////////////////////////////////


CHUD_ObjectiveDisplay::CHUD_ObjectiveDisplay()
: m_dirty(CHUD_ObjectiveDisplay::eDF_None)
, m_show(false)
, m_rootObject(NULL)
, m_descriptionObject(NULL)
, m_fShowObjectiveTimeOut(0.0f)
, m_lastTimeTypeWriterUpdated(0.0f)
, m_bFromObjectiveChanged(false)
, m_bShowPermanent(false)
{
	for(int i=0; i<MAX_OBJECTIVE_ROWS; ++i)
	{
		m_objectiveTextFields[i] = NULL;
		m_objectiveIcons[i] = NULL;
	}
}



CHUD_ObjectiveDisplay::~CHUD_ObjectiveDisplay()
{
}

void CHUD_ObjectiveDisplay::OnHUDEvent(const SHUDEvent& event)
{
	switch(event.eventType)
	{
	case eHUDEvent_OnObjectiveChanged:
			ObjectiveChanged(static_cast<const CHUDMissionObjective*>(event.GetData(0).GetPtr()), event.GetData(1).GetBool());
		break;
	case eHUDEvent_OnHUDLoadDone:
			Show(false);
		break;
	case eHUDEvent_OnCenterEntityChanged:
		{
			OnCenterEntityChanged((EntityId)event.GetData(0).GetInt());
		}
		break;
	case eHUDEvent_OnVisorChanged:
		ShowObjectivePermanent(event.GetData(0).GetBool());
		break;
	}
}

void CHUD_ObjectiveDisplay::Init()
{
	IHUDAsset* pAsset = GetAsset("objectives");
	HUD_FLASHVAROBJ_REG(pAsset, "Root_Radar.Objectives.Objective0", m_rootObject);

	CryFixedStringT<64> textPath;
	CryFixedStringT<64> iconPath;
	for(int i=0; i<MAX_OBJECTIVE_ROWS; ++i)
	{
		textPath.Format("Root_Radar.Objectives.Objective%d", i);
		iconPath.Format("Root_Radar.Objectives.Objective%d.Icon", i);
		HUD_FLASHVAROBJ_REG(pAsset, textPath.c_str(), m_objectiveTextFields[i]);
		HUD_FLASHVAROBJ_REG(pAsset, iconPath.c_str(), m_objectiveIcons[i]);
	}

	pAsset = GetAsset("description");
	HUD_FLASHVAROBJ_REG(pAsset, "Incoming_Objective", m_descriptionObject);


}

void CHUD_ObjectiveDisplay::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_rootObject);
	for(int i=0; i<MAX_OBJECTIVE_ROWS; ++i)
	{
		HUD_FLASHOBJ_SAFERELEASE(m_objectiveTextFields[i]);
		HUD_FLASHOBJ_SAFERELEASE(m_objectiveIcons[i]);
	}
	HUD_FLASHOBJ_SAFERELEASE(m_descriptionObject);
}

void CHUD_ObjectiveDisplay::Update(float frameTime)
{
	CTypeWriter* pTypewriter = &m_typeWriters[0];
	for(int i=0; i<MAX_NUMBER_OF_QUEUED_OBJECTIVES; ++i)
	{
		pTypewriter = &m_typeWriters[i];
		if(pTypewriter->IsValid())
		{
			break;
		}
	}

	pTypewriter->Update(frameTime);

	if (m_dirty & CHUD_ObjectiveDisplay::eDF_Show)
	{
		DirtyShow();
		m_dirty &= ~CHUD_ObjectiveDisplay::eDF_Show;
	}

	if(m_dirty & CHUD_ObjectiveDisplay::eDF_StartTypeWriter)
	{
		if(m_objectives.size() > 0)
		{
			const size_t numObjectives = m_objectives.size();
			CHUDMissionObjective* pLatestObjective = NULL;

			const float typingTime = g_pGame->GetHUD()->GetCVars()->hud_ObjectiveTypeWriterTime;
			const float displayingTime = g_pGame->GetHUD()->GetCVars()->hud_ObjectiveDisplayTime;
			const float failedDisplayingTime = g_pGame->GetHUD()->GetCVars()->hud_ObjectiveFailedDisplayTime;

			for(size_t i=0; i<numObjectives; ++i)
			{
				if(CHUDMissionObjective* pObjective = g_pGame->GetMOSystem()->GetMissionObjective(m_objectives[i].c_str()))
				{
					const float timeChanged = pObjective->GetLastTimeChanged();
					if(timeChanged>m_lastTimeTypeWriterUpdated)
					{
						for(int j=0; j<MAX_NUMBER_OF_QUEUED_OBJECTIVES; ++j)
						{
							CTypeWriter* tw = &m_typeWriters[j];
							if(!tw->IsValid())
							{
								const bool activate = pObjective->GetStatus()==CHUDMissionObjective::ACTIVATED;
								tw->Start(pObjective->GetShortDescription(), pObjective->IsSecondary() ? "@hud_objective_prefix_secondary" : "@hud_objective_prefix_primary", &m_dirty, typingTime, activate ? displayingTime : failedDisplayingTime, (int)pObjective->GetStatus());
								break;
							}
						}
					}
				}
			}
			m_lastTimeTypeWriterUpdated = gEnv->pTimer->GetFrameStartTime().GetSeconds();
		}
		m_dirty &= ~CHUD_ObjectiveDisplay::eDF_StartTypeWriter;
	}

	if(m_dirty & CHUD_ObjectiveDisplay::eDF_CenterText)
	{
		if(pTypewriter->m_chunk.size())
		{
			m_descriptionObject->SetVisible(true);
			SFlashVarValue argsFinal[2] = {pTypewriter->m_final.c_str(), pTypewriter->m_objectiveStatus};
			m_descriptionObject->Invoke("setObjectiveBase", argsFinal, 2);
			SFlashVarValue argsChunk[2] = {pTypewriter->m_chunk.c_str(), pTypewriter->m_objectiveStatus};
			m_descriptionObject->Invoke("setObjectiveText", argsChunk, 2);
		}
		else if(m_centerEntityText.size())
		{
			m_descriptionObject->SetVisible(true);
			SFlashVarValue args[2] = {m_centerEntityText.c_str(), (int)CHUDMissionObjective::ACTIVATED};
			m_descriptionObject->Invoke("setObjectiveBase", args, 2);
			m_descriptionObject->Invoke("setObjectiveText", args, 2);
		}
		else
		{
			m_descriptionObject->SetVisible(false);
		}
		m_dirty &= ~CHUD_ObjectiveDisplay::eDF_CenterText;
	}

	if(m_dirty & CHUD_ObjectiveDisplay::eDF_TypeWriterDone)
	{
		CHUDEventDispatcher::CallEvent(SHUDEvent(eHUDEvent_HighlightPrimaryObjective));
		m_dirty &= ~eDF_TypeWriterDone;
	}

	if(m_dirty & CHUD_ObjectiveDisplay::eDF_Objective)
	{
		const int size = m_objectives.size();
		for(int i=0; i<MAX_OBJECTIVE_ROWS; ++i)
		{
			if(i<size)
			{
				CHUDMissionObjective* pObjective = g_pGame->GetMOSystem()->GetMissionObjective(m_objectives[i].c_str());
				m_objectiveIcons[i]->SetVisible(true);
				if(m_dirty & eDF_New)
				{
					m_objectiveIcons[i]->GotoAndPlay(1);
				}
				m_objectiveTextFields[i]->SetMember("Objective", CHUDUtils::LocalizeStringW(pObjective->GetShortDescription()));
			}
			else
			{
				m_objectiveIcons[i]->SetVisible(false);
				m_objectiveTextFields[i]->SetMember("Objective", "");
			}
		}
		Show(size>0);
		SetVisible(m_bShowPermanent);
		m_dirty &= ~eDF_Objective|eDF_New;
	}
	if (m_bShowPermanent)
	{
		return;
	}
	if (m_fShowObjectiveTimeOut >= 0.f && m_dirty & eDF_Visible)
	{
		m_fShowObjectiveTimeOut -= frameTime;
		if (m_fShowObjectiveTimeOut < 0.f)
		{
			m_fFadeTime = FADE_OUT_TIME;
			m_dirty &= ~eDF_Visible;
			m_dirty |= eDF_FadeOut;
		}
		return;
	}

	if (m_dirty & eDF_FadeOut)
	{
		SFlashDisplayInfo info;
		info.SetAlpha((m_fFadeTime / FADE_OUT_TIME) * 100.f);
		m_rootObject->SetDisplayInfo(info);

		m_fFadeTime -= frameTime;
		if (m_fFadeTime < 0.f)
		{
			m_dirty &= ~eDF_FadeOut;
			Show(false);
		}
		return;
	}

	if(!pTypewriter->IsValid() && m_objectives.size()>0)
	{
		size_t numObjectives = m_objectives.size();
		for(size_t i=0; i<numObjectives; ++i)
		{
			if(CHUDMissionObjective* pObjective = g_pGame->GetMOSystem()->GetMissionObjective(m_objectives[i].c_str()))
			{
				if(pObjective->GetStatus() != CHUDMissionObjective::ACTIVATED)
				{
					m_objectives.removeAt(i);
					--i; --numObjectives;
				}
			}			
		}
	}

	m_dirty = CHUD_ObjectiveDisplay::eDF_None;
}

void CHUD_ObjectiveDisplay::ObjectiveChanged(const CHUDMissionObjective* pObjective, const bool isSilent)
{
	if(!pObjective)
		return;

	CRY_TODO(30,5,2010, "Add unsigned int ids to Mission Objective System to avoid string compares.");
	ObjectiveID id = pObjective->GetID();

	int size = m_objectives.size();
	if(pObjective->GetStatus() == CHUDMissionObjective::ACTIVATED || pObjective->GetStatus() == CHUDMissionObjective::FAILED || pObjective->GetStatus() == CHUDMissionObjective::COMPLETED)
	{
		if(!isSilent)
		{
			bool found = false;
			for(int i=0; i<size; ++i)
			{
				if(m_objectives[i] == id)
				{
					m_objectives.removeAt(i);
					break;
				}
			}
			if(!found && size<k_maxActiveObjectivesSupported)
			{
				m_objectives.push_back(id);
				m_dirty |= eDF_Objective|eDF_New;
			}
		}

		// Record 'NewObjective' telemetry stats.

		CStatsRecordingMgr::TryTrackEvent(gEnv->pGame->GetIGameFramework()->GetClientActor(), eGSE_NewObjective, pObjective ? pObjective->GetMessage() : "unknown objective");
		if(!isSilent)
		{
	    CAudioSignalPlayer::JustPlay("HUD_ObjectiveUpdated");
			m_dirty |= eDF_StartTypeWriter;
		}
	}
	else
	{
		for(int i=0; i<size; ++i)
		{
			if(!m_objectives[i].compare(id))
			{
				m_objectives.removeAt(i);
				--i; --size;
				m_dirty |= CHUD_ObjectiveDisplay::eDF_Objective;
			}
		}
	}
	m_bFromObjectiveChanged = true;
}

void CHUD_ObjectiveDisplay::StateActivated(const bool active)
{
	if(!active)
	{
		SetVisible(false);
	}
	else if(m_show && m_bShowPermanent)
	{
		SetVisible(true);
	}
}



void CHUD_ObjectiveDisplay::SetVisible(const bool visible)
{
	GetAsset("objectives")->SetVisible(visible);
	GetAsset("description")->SetVisible(visible && !m_centerEntityText.empty());
}



void CHUD_ObjectiveDisplay::Show(const bool show)
{
	if(m_show != show)
	{
		m_dirty |= eDF_Show;
		m_show = show;
	}
}

void CHUD_ObjectiveDisplay::OnHoverObjective()
{
	m_dirty |= eDF_Objective;
	m_bFromObjectiveChanged = false;
}

void CHUD_ObjectiveDisplay::RequestFadeOut()
{
	if (!m_bFromObjectiveChanged)
	{
		if (m_show && !(m_dirty & eDF_FadeOut))
		{
			m_dirty |= eDF_FadeOut;
			m_fFadeTime = FADE_OUT_TIME;

			m_fShowObjectiveTimeOut = 0.f;
			m_dirty &= ~eDF_Visible;
		}
	}
}

void CHUD_ObjectiveDisplay::ShowObjectivePermanent(bool bShow)
{
	m_bShowPermanent = bShow;
	m_dirty |= eDF_Objective;
}

void CHUD_ObjectiveDisplay::DirtyShow()
{
	SetVisible(m_show);
	m_rootObject->SetVisible(m_show);

	if (m_show)
	{
		m_dirty |= eDF_Visible;
		SFlashDisplayInfo info;
		info.SetAlpha(100.f);
		m_rootObject->SetDisplayInfo(info);
	}
	m_fShowObjectiveTimeOut = m_show ? OBJECTIVE_DISPLAY_TIME : 0.0f;
}



void CHUD_ObjectiveDisplay::OnCenterEntityChanged(const EntityId entityId)
{
	if(m_centerEntityText.size())
	{
		m_centerEntityText.clear();
		m_dirty |= eDF_CenterText;
	}

	if(!entityId)
		return;

	CHUDMissionObjectiveSystem* pMOSystem = g_pGame->GetMOSystem();
	if(!pMOSystem)
		return;

	CHUDMissionObjective* pMO = pMOSystem->GetMissionObjectiveByEntityId(entityId);
	if(!pMO)
		return;

	if (pMO->IsActivated())
	{
		const char* prefix = pMO->IsSecondary() ? "@hud_objective_prefix_secondary" : "@hud_objective_prefix_primary";

		m_centerEntityText = CHUDUtils::LocalizeStringW(prefix, pMO->GetShortDescription());
		m_centerEntityText.replace(L"\n", L"");
		m_dirty |= eDF_CenterText;
	}
}


//////////////////////////////////////////////////////////////////////////