#include "StdAfx.h"

#include "HUD/Utility/TypeWriter.h"
#include "HUD/HUDUtils.h"

//////////////////////////////////////////////////////////////////////////

CTypeWriterUI::CTypeWriterUI()
	: m_state(eTWS_Hidden)
	, m_prevRatio(0)
	, m_flags(eTWF_None)
	, m_timer(0.0f)
	, m_typeTimeOrSpeed(0.0f)
	, m_displayTime(0.0f)
	, m_chunk(L"")
	, m_final(L"")
	, m_bFixedTime(true)
{
}



CTypeWriterUI::~CTypeWriterUI()
{
}



bool CTypeWriterUI::IsValid()
{
	return m_state != eTWS_Hidden;
}

void CTypeWriterUI::StartTimer(const char* text, const char* prefix, const float typeTime, const float displayTime)	// <0.f display time is show forever.
{
	m_bFixedTime = true;

	m_displayTime = displayTime;
	m_typeTimeOrSpeed = typeTime;

	StartInternal(text, prefix);
}


void CTypeWriterUI::StartSpeed(const char* text, const char* prefix, const float typeSpeed, const float displayTime)	// <0.f display time is show forever. typeSpeed is chars/sec
{
	m_bFixedTime = false;

	m_displayTime = displayTime;
	m_typeTimeOrSpeed = typeSpeed;

	StartInternal(text, prefix);
}

void CTypeWriterUI::StartInternal(const char* text, const char* prefix)
{
	if (text[0] == '@')
	{
		m_text = CHUDUtils::LocalizeStringW(text);
	}
	else
	{
		m_text = CryStringUtils::UTF8ToWStr(text).c_str();
	}
	
	m_text.replace(L"\n", L"");

	m_prefix = CHUDUtils::LocalizeStringW(prefix, "%1");

	m_final = m_prefix.c_str();
	m_final.replace(L"%1", m_text.c_str());
	m_final.replace(L"\n", L"");

	m_timer = 0.0f;
	m_state = eTWS_Typing;
	m_flags = eTWF_None;
}



void CTypeWriterUI::Update(const float frameTime)
{
	if(!IsValid())
		return;

	switch(m_state)
	{
	case eTWS_Typing:
		{
			float current = m_timer + frameTime;
			if (m_bFixedTime)
			{
				current = min(current, m_typeTimeOrSpeed);
			}

			const size_t length = m_text.size();

			size_t ratio = 0;
			if (m_bFixedTime)
			{
				ratio = int_round((current * __fres(m_typeTimeOrSpeed)) * (float)length);
			}
			else
			{
				ratio = int_round(m_timer * m_typeTimeOrSpeed);
			}
			ratio = MIN(ratio, length);

			if(m_prevRatio != ratio)
			{
				m_chunk = m_prefix.c_str();
				m_chunk.replace(L"%1", m_text.substr(0, ratio).c_str());
				m_prevRatio = ratio;
				m_flags |= eTWF_UpdatedText;
			}

			if (ratio >= length)
			{
				m_timer = 0.0f;
				m_state = eTWS_Displaying;
			}
			else
			{
				m_timer = current;
			}
		}
		break;
	case eTWS_Displaying:
		{
			if (m_displayTime>=0.f)
			{
				const float current = min(m_timer + frameTime, m_displayTime);
				if(current >= m_displayTime)
				{
					m_timer = 0.0f;
					m_state = eTWS_Hidden;
					m_text.clear();
					m_prefix.clear();
					m_chunk.clear();
					m_final.clear();
					m_flags |= eTWF_UpdatedText | eTWF_Done;
				}
				else
				{
					m_timer = current;
				}
			}
		}
		break;
	}
}