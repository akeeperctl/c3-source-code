#ifndef ___HUD_LEAVINGBATTLENOTIFICATION___
#define ___HUD_LEAVINGBATTLENOTIFICATION___

#include "HUD/Objects/HUDObject.h"

class CHUD_LeavingBattleNotification : public CHUDObject
{
private:

public:

	CHUD_LeavingBattleNotification();
	virtual ~CHUD_LeavingBattleNotification();

	void Init(void);
	void Update(float frameTime);
	void Draw();
	void PreDelete(void);

	void OnHUDEvent(const SHUDEvent& event);

private:
	bool m_visible;
	float m_deathTime;
	IHUDAsset* m_pAsset;
	IFlashVariableObject* m_pFlashObjCountdown;
};


#endif // ___HUD_LEAVINGBATTLENOTIFICATION___
