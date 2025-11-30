#include "StdAfx.h"
#include "HUD_Stance.h"
#include "HUD/IHUDAsset.h"

//////////////////////////////////////////////////////////////////////////

#define HUD_STANDING_FRAME 1
#define HUD_CROUCH_FRAME 2
#define HUD_CROUCHING_SOLID_FRAME 1
#define HUD_NOT_TAGGED_FRAME 1
#define HUD_TAGGED_FRAME 2

#define HUD_STANCE_DISPLAY_TIME 2.0f
#define HUD_STANCE_FADE_TIME 1.0f

//////////////////////////////////////////////////////////////////////////


CHUD_Stance::CHUD_Stance()
: m_currentStance(STANCE_NULL)
, m_objectStance(NULL)
, m_objectTagged(NULL)
, m_timer(0.0f)
, m_taggedTimer(0.f)
, m_currentTagged(false)
, m_state(eStanceState_Hide)
{
}



CHUD_Stance::~CHUD_Stance()
{
}



void CHUD_Stance::Init()
{
	HUD_FLASHVAROBJ_REG( GetAsset("stance"), "Root_Radar.StanceIndicator.StanceIndicator", m_objectStance);
	if(gEnv->bMultiplayer)
	{
		HUD_FLASHVAROBJ_REG( GetAsset("stance"), "Root_Radar.StanceIndicator", m_objectTagged);
	}
	else
	{
		m_objectTagged = FlashUtils::GetNullFlashVariableObject();
	}
}



void CHUD_Stance::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE(m_objectStance);
	HUD_FLASHOBJ_SAFERELEASE(m_objectTagged);
}



void CHUD_Stance::Update(float frameTime)
{
	CActor* pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
	if(!pActor)
		return;

	if(m_timer > 0.0f)
	{
		switch (m_state)
		{
		case eStanceState_Hide:
			{
				m_timer = 0.0f;
			}
			break;
		case eStanceState_Display:
			{
				const bool startFadeOut = (m_currentStance!=STANCE_CROUCH);
				
				if(startFadeOut)
				{
					const float timer = m_timer - frameTime;
					if(timer <= 0.0f)
					{
						m_timer = HUD_STANCE_FADE_TIME;
						m_state = eStanceState_Fade;
					}
					else
					{
						m_timer = timer;
					}
				}
			}
			break;
		case eStanceState_Fade:
			{
				const float timer = m_timer - frameTime;
				if(timer <= 0.0f)
				{
					m_timer = 0.0f;
					m_state = eStanceState_Hide;
					SFlashDisplayInfo info;
					info.SetAlpha(100.0f);
					m_objectTagged->SetDisplayInfo(info);
					m_objectTagged->SetVisible(false);
				}
				else
				{
					m_timer = timer;
					SFlashDisplayInfo info;
					info.SetAlpha(100.0f * (timer * __fres(HUD_STANCE_FADE_TIME)));
					m_objectTagged->SetDisplayInfo(info);
				}
			}
			break;
		}
	}

	m_taggedTimer = max(m_taggedTimer-frameTime, 0.f);
	const bool bTagged = m_taggedTimer>0.f;
	bool bShow = bTagged;

	const EStance stance = pActor->GetStance();
	if(m_currentStance != stance)
	{
		m_currentStance = stance;
		m_objectStance->GotoAndStop( (stance==STANCE_CROUCH) ? HUD_CROUCH_FRAME : HUD_STANDING_FRAME );
		bShow = true;
	}

	if(m_currentTagged!=bTagged)
	{
		m_currentTagged = bTagged;
		m_objectTagged->GotoAndStop( bTagged ? HUD_TAGGED_FRAME : HUD_NOT_TAGGED_FRAME );
	}

	if(bShow)
	{
		m_objectTagged->SetVisible(true);
		m_timer = HUD_STANCE_DISPLAY_TIME;
		m_state = eStanceState_Display;
	}
}

void CHUD_Stance::OnHUDEvent( const SHUDEvent& event )
{
	switch (event.eventType)
	{
	case eHUDEvent_OnLocalActorTagged:
		m_taggedTimer = event.GetData(0).GetFloat();
		break;
	case eHUDEvent_OnLocalPlayerDeath:
		m_taggedTimer = 0.f;
		break;
	}
}


#undef HUD_STANDING_FRAME
#undef HUD_CROUCH_FRAME
#undef HUD_CROUCHING_SOLID_FRAME
#undef HUD_NOT_TAGGED_FRAME
#undef HUD_TAGGED_FRAME
#undef HUD_STANCE_DISPLAY_TIME
#undef HUD_STANCE_FADE_TIME


//////////////////////////////////////////////////////////////////////////

