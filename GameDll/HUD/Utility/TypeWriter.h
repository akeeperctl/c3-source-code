#ifndef __TYPEWRITER_H__
#define __TYPEWRITER_H__

//////////////////////////////////////////////////////////////////////////

#include "FrontEnd/FlashFrontEndTypes.h"
#include "Audio/AudioSignalPlayer.h"

//////////////////////////////////////////////////////////////////////////

struct IFlashVariableObject;

class CTypeWriterUI
{
public:
	enum ETypeWriterState
	{
		eTWS_Typing,
		eTWS_Displaying,
		eTWS_Hidden,
	};

	enum ETypeWriterFlags
	{
		eTWF_None,
		eTWF_UpdatedText,
		eTWF_Done,
	};

	CTypeWriterUI();
	~CTypeWriterUI();

	void StartTimer(const char* text, const char* prefix, const float typeTime, const float displayTime);
	void StartSpeed(const char* text, const char* prefix, const float typeSpeed, const float displayTime);
	void Update(const float frameTime);
	bool IsValid();
	uint16 GetFlags() { return m_flags; };
	void RemoveFlags(uint16 flags) { m_flags &= ~flags; }
	const wchar_t* GetChunk() { return m_chunk.c_str(); }

public:
	CryFixedWStringT<256>	m_chunk;
	CryFixedWStringT<256>	m_final;

private:
	void StartInternal(const char* text, const char* prefix);

	CryFixedWStringT<256>	m_text;
	CryFixedWStringT<128>	m_prefix;

	float									m_typeTimeOrSpeed;	// Depending on how it was started, this is a fixed time, or a speed to type at.
	float									m_displayTime;

	size_t								m_prevRatio;
	float									m_timer;
	uint16								m_flags;

	uint8									m_state;
	bool									m_bFixedTime;	// Whether to use m_typeTimeOrSpeed is a fixed time, or a speed to type at.
};


//////////////////////////////////////////////////////////////////////////

#endif //__TYPEWRITER_H__
