#include "StdAfx.h"

#include "HUD_BigWarningMessage.h"
#include "HUD/HUDEventWrapper.h"
#include "HUD/IHUDAsset.h"


CHUD_BigWarningMessage::CHUD_BigWarningMessage()
: m_visible(false),
m_leavingBattleAreaVisible(false),
m_pAsset(NULL),
m_messageLine1(),
m_messageLine2(),
m_pFlashObjLine1(NULL),
m_pFlashObjLine2(NULL),
m_timeLeft(-1.f)
{
	//...
}

CHUD_BigWarningMessage::~CHUD_BigWarningMessage()
{
	//...
}

void CHUD_BigWarningMessage::Init(void)
{
	m_pAsset = GetAsset("BigWarningMessage");

	HUD_FLASHVAROBJ_REG( m_pAsset, "Text.Line1", m_pFlashObjLine1 );
	HUD_FLASHVAROBJ_REG( m_pAsset, "Text.Line2", m_pFlashObjLine2 );
}

void CHUD_BigWarningMessage::Update(float frameTime)
{
	if( m_visible)
	{
		if (m_timeLeft>0.f) // if we have a permanent message we won't enter here because we will have set it to -1.f
		{
			m_timeLeft -= frameTime;
			if (m_timeLeft <= 0.f)
			{
				m_messageLine1.clear();
				m_messageLine2.clear();
			}
		}

		if ((!m_messageLine1.empty()) || (!m_messageLine2.empty()))
		{
			m_pFlashObjLine1->SetText(m_messageLine1.c_str());
			m_pFlashObjLine2->SetText(m_messageLine2.c_str());

			m_pAsset->Update(frameTime);
		}
		else
		{
			SetVisible(false);
		}
	}
}

void CHUD_BigWarningMessage::Draw()
{
	if (m_visible)
	{
		m_pAsset->Draw();
	}
}

void CHUD_BigWarningMessage::SetVisible(const bool isVisible)
{
	m_visible = isVisible && !m_leavingBattleAreaVisible;

	CHUDObject::SetVisible(isVisible && !m_leavingBattleAreaVisible);
}

void CHUD_BigWarningMessage::OnHUDEvent(const SHUDEvent& hudEvent)
{
	if( hudEvent.eventType == eHUDEvent_LeavingBattleArea )
	{
		m_leavingBattleAreaVisible = true;
		SetVisible(false); // The leavingBattle message takes priority
	}
	else if( hudEvent.eventType == eHUDEvent_ReturningToBattleArea )
	{
		m_leavingBattleAreaVisible = false;
		SetVisible((!m_messageLine1.empty()) || (!m_messageLine2.empty()));
	}
	else if (hudEvent.eventType == eHUDEvent_OnBigWarningMessage)
	{
		const unsigned int dataSize = hudEvent.GetDataSize();
		if (dataSize>0)
		{
			m_messageLine1.assign((char *)hudEvent.GetData(0).GetPtr());
			
			if (dataSize>1)
			{
				m_messageLine2.assign((char *)hudEvent.GetData(1).GetPtr());

				if (dataSize>2)
				{
					m_timeLeft =  hudEvent.GetData(2).GetFloat();
				}
				else
				{
					m_timeLeft = -1.f;
				}
			}
		}

		SetVisible((!m_messageLine1.empty()) || (!m_messageLine2.empty()));
	}
	else if (hudEvent.eventType == eHUDEvent_OnBigWarningMessageUnlocalized)
	{
		const unsigned int dataSize = hudEvent.GetDataSize();
		if (dataSize>0)
		{
			m_messageLine1 = CHUDUtils::LocalizeString((char *)hudEvent.GetData(0).GetPtr());

			if (dataSize>1)
			{
				m_messageLine2 = CHUDUtils::LocalizeString((char *)hudEvent.GetData(1).GetPtr());

				if (dataSize>2)
				{
					m_timeLeft =  hudEvent.GetData(2).GetFloat();
				}
				else
				{
					m_timeLeft = -1.f;
				}
			}
		}

		SetVisible((!m_messageLine1.empty()) || (!m_messageLine2.empty()));
	}
}

void CHUD_BigWarningMessage::PreDelete(void)
{
	HUD_FLASHOBJ_SAFERELEASE(m_pFlashObjLine1);
	HUD_FLASHOBJ_SAFERELEASE(m_pFlashObjLine2);
}