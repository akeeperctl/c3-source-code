#include "StdAfx.h"

#include "HUD_LeavingBattle.h"
#include "HUD/HUDEventWrapper.h"
#include "HUD/IHUDAsset.h"
#include "Effects/GameEffects/ParameterGameEffect.h"


CHUD_LeavingBattleNotification::CHUD_LeavingBattleNotification()
: m_visible(false),
m_deathTime(-1),
m_pAsset(NULL),
m_pFlashObjCountdown(NULL)
{
	//...
}

CHUD_LeavingBattleNotification::~CHUD_LeavingBattleNotification()
{
	//...
}

void CHUD_LeavingBattleNotification::Init(void)
{
	m_pAsset = GetAsset("leavingBattleArea");

	HUD_FLASHVAROBJ_REG( m_pAsset, "Text.CountDown", m_pFlashObjCountdown );
}

void CHUD_LeavingBattleNotification::Update(float frameTime)
{
	if( m_visible)
	{
		CParameterGameEffect * pParameterGameEffect = g_pGame->GetParameterGameEffect();
		if (pParameterGameEffect)
		{
			pParameterGameEffect->SetSaturationAmount(-1.f, CParameterGameEffect::eSEU_LeavingBattleArea);
		}

		const float currentTime = gEnv->pTimer->GetFrameStartTime().GetSeconds();
		const float timeLeft = max(m_deathTime - currentTime, 0.0f);
		CryFixedStringT<4> timeLeftString;
		timeLeftString.Format("%d", (int)ceil(timeLeft));
		m_pFlashObjCountdown->SetText(timeLeftString.c_str());
		
		m_pAsset->Update(frameTime);
	}
}

void CHUD_LeavingBattleNotification::Draw()
{
	if (m_visible)
	{
		m_pAsset->Draw();
	}
}

void CHUD_LeavingBattleNotification::OnHUDEvent(const SHUDEvent& hudEvent)
{
	CParameterGameEffect * pParameterGameEffect = g_pGame->GetParameterGameEffect();
	FX_ASSERT_MESSAGE (pParameterGameEffect, "Pointer to ParameterGameEffect is NULL");

	switch (hudEvent.eventType)
	{
	case eHUDEvent_LeavingBattleArea:
		{
			SetVisible(true);
			m_visible = true;
			if (hudEvent.GetDataSize()>0)
			{
				m_deathTime = (float)hudEvent.GetData(0).GetFloat();
			}

			if (pParameterGameEffect)
			{
				pParameterGameEffect->SetSaturationAmount(-1.f, CParameterGameEffect::eSEU_LeavingBattleArea);
			}
		}
		break;
	case eHUDEvent_ReturningToBattleArea:
	case eHUDEvent_OnLocalPlayerDeath:
	case eHUDEvent_OnRoundEnd:
	case eHUDEvent_GameEnded:
		{
			SetVisible(false);
			m_visible = false;
			if (pParameterGameEffect)
			{
				pParameterGameEffect->SetSaturationAmount(1.f, CParameterGameEffect::eSEU_LeavingBattleArea);
			}
		}
	}
}

void CHUD_LeavingBattleNotification::PreDelete(void)
{
	HUD_FLASHOBJ_SAFERELEASE(m_pFlashObjCountdown);
}