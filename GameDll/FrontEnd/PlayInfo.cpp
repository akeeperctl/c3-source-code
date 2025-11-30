#include "StdAfx.h"

#include "FrontEnd/PlayInfo.h"
#include "FrontEnd/FrontEndDefines.h"
#include "FrontEnd/FlashFrontEnd.h"

#include <IFlashPlayer.h>

#define PLAYTIME_LENGTH_UPDATE_DELAY 0.5f

//////////////////////////////////////////////////////////////////////////


CPlayInfo::CPlayInfo()
	: m_id("")
	, m_position(0.0f)
	, m_length(0.0f)
	, m_pBtnPlay(NULL)
	, m_pBtnPause(NULL)
	, m_pTimeBar(NULL)
	, m_pRoot(NULL)
	, m_state(ePlayInfoState_Stopped)
	, m_updateTimer(0.0f)
{

}

CPlayInfo::~CPlayInfo()
{

}

void CPlayInfo::Update(const float frameTime)
{
	const float position = clamp_tpl(m_sound.GetCurrentSamplePos(0), 0.0f, 1.0f);

	bool updateUI = m_position!=position;

	float updateTimer = m_updateTimer -frameTime;
	if(updateTimer < 0.0f)
	{
		const float length = CAudioSignalPlayer::GetSignalLength(m_sound.GetSignalID());

		if(m_length<length) //streaming media increases in size over time :/
		{
			m_length = length;
			updateUI = true;
		}
		updateTimer = PLAYTIME_LENGTH_UPDATE_DELAY;
	}
	m_updateTimer = updateTimer;

	if(updateUI)
	{
		if(GetState()==ePlayInfoState_Playing)
		{
			if(!m_sound.IsPlaying())
			{
				Stop();
			}
		}
		SFlashDisplayInfo info;
		info.SetXScale(100.0f * position);
		m_pTimeBar->SetDisplayInfo(info);
		m_position = position;

		const float lengthMinutes = floor_tpl(m_length / 60.0f);
		const float lengthSeconds = floor_tpl(m_length - (lengthMinutes * 60.0f));

		const float currentTime = m_length*position;

		const float currentMinutes = floor_tpl(currentTime / 60.0f);
		const float currentSeconds = floor_tpl(currentTime - (currentMinutes * 60.0f));

		CryFixedStringT<32> temp;

		temp.Format("%02.0f:%02.0f/%02.0f:%02.0f", currentMinutes, currentSeconds, lengthMinutes, lengthSeconds);
		m_pRoot->SetMember("Time", temp.c_str());
	}
	m_pBtnPause->SetVisible(IsPlaying());
	m_pBtnPlay->SetVisible(!IsPlaying());
}

bool CPlayInfo::IsEqual(const char* id)
{
	return m_id.compareNoCase(id)==0;
};

bool CPlayInfo::IsPlaying()
{
	return (GetState()==ePlayInfoState_Playing);
};

CPlayInfo::EState CPlayInfo::GetState()
{
	return m_state;
};

void CPlayInfo::Start()
{
	//m_sound.Play();
	m_state = ePlayInfoState_Playing;
	gEnv->pMusicSystem->Pause(true);
	gEnv->pMusicSystem->OverrideNativeBackgroundMusicPlayer(true);
};

void CPlayInfo::Continue()
{
	if(GetState()==ePlayInfoState_Paused)
	{
		m_sound.SetPaused(0, false);
	}
	else
	{
		//m_sound.Play();
	}
	m_state = ePlayInfoState_Playing;
	gEnv->pMusicSystem->Pause(true);
	gEnv->pMusicSystem->OverrideNativeBackgroundMusicPlayer(true);
};

void CPlayInfo::Pause()
{
	m_sound.SetPaused(0, true);
	m_state = ePlayInfoState_Paused;
	gEnv->pMusicSystem->Pause(false);
	gEnv->pMusicSystem->OverrideNativeBackgroundMusicPlayer(false);
};

void CPlayInfo::Stop()
{
	//m_sound.Stop(0, ESoundStopMode_AtOnce);
	m_state = ePlayInfoState_Stopped;
	gEnv->pMusicSystem->Pause(false);
	gEnv->pMusicSystem->OverrideNativeBackgroundMusicPlayer(false);
};

void CPlayInfo::Scrap(const float newPosition)
{
	m_sound.SetCurrentSamplePos(0, newPosition);
}

void CPlayInfo::Init(const char* id, const char* signal, IFlashPlayer* pPlayer, const char* flashPath)
{
	m_id = id;
	m_sound.SetSignal(signal);
	CryFixedStringT<128> temp;

	FE_FLASHVAROBJ_REG(pPlayer, flashPath, m_pRoot);
	temp.Format("%s.musicPlay", flashPath);
	FE_FLASHVAROBJ_REG(pPlayer, temp.c_str(), m_pBtnPlay);
	temp.Format("%s.musicPause", flashPath);
	FE_FLASHVAROBJ_REG(pPlayer, temp.c_str(), m_pBtnPause);
	temp.Format("%s.TimeBarMC.TimeBar", flashPath);
	FE_FLASHVAROBJ_REG(pPlayer, temp.c_str(), m_pTimeBar);
};

void CPlayInfo::Clear()
{
	//m_sound.Stop();
	FE_FLASHOBJ_SAFERELEASE(m_pRoot);
	FE_FLASHOBJ_SAFERELEASE(m_pBtnPlay);
	FE_FLASHOBJ_SAFERELEASE(m_pBtnPause);
	FE_FLASHOBJ_SAFERELEASE(m_pTimeBar);
};


