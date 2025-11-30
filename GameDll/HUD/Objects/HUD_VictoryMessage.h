
#ifndef __HUD_VICTORY_MESSAGE_H__
#define __HUD_VICTORY_MESSAGE_H__

#include "HUD/Objects/HUDObject.h"
#include "HUD_Notify_FanfareTeamMessage.h"
#include "Audio/AudioTypes.h"

class CHUD_VictoryMessage : public CHUDObject
{
public:
	CHUD_VictoryMessage();
	virtual ~CHUD_VictoryMessage();

	// CHUDObject
	virtual void Update (float frameTime);
	virtual void Init();
	virtual void PreDelete();
	virtual void Draw();
	virtual void OnHUDEvent(const SHUDEvent& event);
	// ~CHUDObject

private:
	void OnNewMessage(const int winnerId, const bool clientScoreIsTop, const bool bIsEndGame);
	const char* GetVictoryMessage(const int winnerId, const bool clientScoreIsTop, const bool bIsTeamGame, const bool bIsEndGame, const EntityId localActorId, const int localTeamId, TAudioSignalID& outSignalId) const;

	CHUD_Notify_FanfareTeamMessage m_fanfareEndGameMessage;

	IHUDAsset* m_pAsset;

	float	m_frameAdvanceRemainder;

	bool m_bActive;
	bool m_bVisible;
};

#endif	// __HUD_VICTORY_MESSAGE_H__
