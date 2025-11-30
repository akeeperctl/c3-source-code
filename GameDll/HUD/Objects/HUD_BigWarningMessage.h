#ifndef ___HUD_BIGWARNINGMESSAGE___
#define ___HUD_BIGWARNINGMESSAGE___

#include "HUD/Objects/HUDObject.h"

class CHUD_BigWarningMessage : public CHUDObject
{
private:

public:

	CHUD_BigWarningMessage();
	virtual ~CHUD_BigWarningMessage();

	void Init(void);
	void Update(float frameTime);
	void Draw();
	void PreDelete(void);

	void SetVisible(const bool isVisible);

	void OnHUDEvent(const SHUDEvent& event);

private:
	CryFixedStringT <23> m_messageLine1;
	CryFixedStringT <23> m_messageLine2;
	IHUDAsset* m_pAsset;
	IFlashVariableObject* m_pFlashObjLine1;
	IFlashVariableObject* m_pFlashObjLine2;
	float m_timeLeft;
	bool m_visible;
	bool m_leavingBattleAreaVisible;

};


#endif // ___HUD_BIGWARNINGMESSAGE___
