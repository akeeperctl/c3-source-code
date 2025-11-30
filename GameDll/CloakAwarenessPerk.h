#ifndef __CLOAKAWARENESSPERK_H__
#define __CLOAKAWARENESSPERK_H__

#include "BasePerk.h"
#include "Audio/AudioSignalPlayer.h"

class CloakAwarenessPerk:
	public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(CloakAwarenessPerk);

	CloakAwarenessPerk(const float* range, const float* timeTillFlicker2, const float* timeTillFlicker3, const float* flickerTime, const float* timeFromUncloakToKill);
	virtual ~CloakAwarenessPerk() {}

	virtual void HandleEvent(EPlayerPlugInEvent perkEvent, void* data);

	virtual void Update(const float dt);
	virtual const void* GetData(EPlayerPlugInData dataType);

protected:
	virtual void Enter(CPlayerPluginEventDistributor* pEventDist);
	bool ShouldGenerateParticles(CPlayer* pPlayer);

	const float* m_timeTillFlickerTierTwo;
	const float* m_timeTillFlickerTierThree;
	const float* m_range;
	const float* m_suitFlickerTime;
	float m_flickerTimer;
	const float* m_timeFromUncloakToKill;
	CAudioSignalPlayer m_signal;
};

#endif
