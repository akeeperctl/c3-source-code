#ifndef ___HUD_MESSAGE_DATA___
#define ___HUD_MESSAGE_DATA___

#include "HUD/Containers/IMessageData.h"
#include "HUD/MessageTypes/IMessageFlash.h"
#include "PerkManager.h"
#include "Dogtag.h"
#include "Audio/GameAudio.h"

struct IFlashVariableObject;

// TODO - add some unions
struct SHUDMessageGenericData : public IMessageData {

	SHUDMessageGenericData()
		: m_dogTagInfo()
		, m_numDogTagsCollected(0)
		, m_perk(ePerk_Null)
		, signal(INVALID_AUDIOSIGNAL_ID)
		, type(eHMPM_Empty)
		, score(0)
	{
		// ...
	}

	virtual ~SHUDMessageGenericData()
	{
		Clear();
	}

	virtual void Clear()
	{
		m_dogTagInfo.Clear();
		m_numDogTagsCollected = 0;
		m_perk = ePerk_Null;
		signal = INVALID_AUDIOSIGNAL_ID;
		type = eHMPM_Empty;
		score = 0;
	}

	virtual void SetAudioSignal(const TAudioSignalID _signal) { signal = _signal; }
	virtual const TAudioSignalID GetAudioSignal() const { return signal; }
	virtual const EHUDMessageType GetType() const { return type; }

	IMessageFlash::TFixed32String    m_title;
	IMessageFlash::TFixed16String    m_subMsg;
	IMessageFlash::TFixed32String    m_description1;
	IMessageFlash::TFixed32String    m_description2;
	IMessageFlash::TFixed32String    m_description3;
	IMessageFlash::TFixed32String    m_description4;

	//EntityId                           m_dogtagEntity;
	CDogtag::STagInfo	m_dogTagInfo;
	int								m_numDogTagsCollected;
	EPerks						m_perk;
	TAudioSignalID    signal;
	EHUDMessageType   type;
	int               score;
};

#endif //___HUD_MESSAGE_DATA___
