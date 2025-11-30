#ifndef ___HUD_IMESSAGE_DATA___
#define ___HUD_IMESSAGE_DATA___

#include "HUD/MessageTypes/IMessageFlash.h"

typedef uint32 TAudioSignalID;

struct IMessageData{
	virtual ~IMessageData() {};
	virtual void Clear() = 0;
	virtual void SetAudioSignal(const TAudioSignalID) = 0;
	virtual const TAudioSignalID GetAudioSignal() const = 0;
	virtual const EHUDMessageType GetType() const = 0;
};

#endif // ___HUD_IMESSAGE_DATA___
