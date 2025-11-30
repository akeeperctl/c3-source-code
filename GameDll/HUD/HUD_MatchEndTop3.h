#ifndef __HUD_MATCH_END_TOP3_H__
#define __HUD_MATCH_END_TOP3_H__

#include "HUD/Objects/HUDObject.h"
#include "Audio/AudioTypes.h"
//-----------------------------------------------------------------------------------------------------

class CHUD_MatchEndTop3 : public CHUDObject
{
public:

	CHUD_MatchEndTop3();
	virtual ~CHUD_MatchEndTop3();

	void Init();
	void Update(float frameTime);
	void Draw();
	void Reload();

	void OnHUDEvent(const SHUDEvent& event);

private:
	TAudioSignalID m_musicSignal;
	EAnnouncementID m_announcement;
	bool m_draw;
	bool m_endGame;
};


#endif // ~__HUD_MATCH_END_TOP3_H__

