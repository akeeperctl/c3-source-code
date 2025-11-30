#ifndef __PLAYINFO_H__
#define __PLAYINFO_H__

//////////////////////////////////////////////////////////////////////////

#include "FrontEnd/FlashFrontEndTypes.h"
#include "Audio/AudioSignalPlayer.h"

//////////////////////////////////////////////////////////////////////////

struct IFlashVariableObject;

class CPlayInfo
{

public:

	enum EState
	{
		ePlayInfoState_Stopped,
		ePlayInfoState_Playing,
		ePlayInfoState_Paused
	};

	CPlayInfo();
	virtual ~CPlayInfo();

	bool IsEqual(const char* id);

	bool IsPlaying();
	EState GetState();

	void Start();
	void Stop();
	void Pause();
	void Continue();
	void Scrap(const float newPosition);

	void Update(const float frameTime);

	void Init(const char* id, const char* signal, IFlashPlayer* pRoot, const char* flashPath);
	void Clear();

private:

	CryFixedStringT<64>		m_id;
	
	CAudioSignalPlayer		m_sound;
	
	float									m_position;
	float									m_length;
	float									m_updateTimer;

	IFlashVariableObject*	m_pBtnPlay;
	IFlashVariableObject*	m_pBtnPause;
	IFlashVariableObject*	m_pTimeBar;
	IFlashVariableObject*	m_pRoot;
	
	EState								m_state;
};


//////////////////////////////////////////////////////////////////////////

#endif
