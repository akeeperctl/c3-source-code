#ifndef __MAXIMUM_SUIT_PERK_H__
#define __MAXIMUM_SUIT_PERK_H__

#include "BasePerk.h"
#include "Audio/AudioSignalPlayer.h"
#include <IGameRulesSystem.h>

class CMaximumSuitPerk : public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(CMaximumSuitPerk);

	CMaximumSuitPerk();

	virtual void NetSerialize(TSerialize ser, EEntityAspects aspect, uint8 profile, int flags);
	virtual void HandleEvent(EPlayerPlugInEvent perkEvent, void* data);
	virtual const void* GetData(EPlayerPlugInData dataType);
	virtual void Update(const float dt);
	virtual void Enter(CPlayerPluginEventDistributor* pEventDist);
	virtual void Leave();

protected:

	void Activate(const bool enable);
	ILINE bool IsActive() const { return m_active; }

	const float GetDuration() const;
	const char* GetHitEffect(const HitInfo* info);
	void SpawnEffect(const char* effectName, const HitInfo* info);

private:
	void InformActiveHasChanged();

	TAudioSignalID m_startSignalID;
	TAudioSignalID m_stopSignalID;
	CAudioSignalPlayer m_loopSignal;
	CAudioSignalPlayer m_HitFeedbackSignal;

	float m_timeAlive;
	float m_singlePlayerTimeOut;

	int  m_usageCounter;

	bool m_active;
	bool m_activatable;
	bool m_activateNextFrame;
};

#endif	// __MAXIMUM_SUIT_PERK_H__