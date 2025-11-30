
#ifndef __HUD_BIG_MESSAGE_H__
#define __HUD_BIG_MESSAGE_H__

#include "HUD/Objects/HUDObject.h"
#include "HUD_NotifyBigMessage.h"
#include "Audio/AudioTypes.h"

class CHUD_BigMessage : public CHUDObject
{
public:
	CHUD_BigMessage();
	virtual ~CHUD_BigMessage();

	// CHUDObject
	virtual void Update (float frameTime);
	virtual void Init();
	virtual void PreDelete();
	virtual void Draw();
	virtual void OnHUDEvent(const SHUDEvent& event);
	// ~CHUDObject

private:
	void OnNewMessage(const char *inSubTitle, const char *inTitle);

	CHUD_Notify_BigMessage m_hudNotifyBigMessage;
	IHUDAsset* m_pAsset;

	float	m_frameAdvanceRemainder;

	bool m_bActive;
	bool m_bVisible;
};

#endif	// __HUD_BIG_MESSAGE_H__
