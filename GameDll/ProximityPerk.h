#ifndef __PROXIMITYPERK_H__
#define __PROXIMITYPERK_H__

#include "BasePerk.h"
#include "Audio/AudioSignalPlayer.h"

class ProximityPerk:
	public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(ProximityPerk);

	ProximityPerk();
	virtual ~ProximityPerk() {}

	virtual void HandleEvent(EPlayerPlugInEvent perkEvent, void* data);
	virtual void Update(const float dt);
	virtual void Enter(CPlayerPluginEventDistributor* pEventDist);
	virtual void Leave();
	virtual const void* GetData(EPlayerPlugInData dataType);
	virtual void InformActiveHasChanged();
	
protected:
	bool findClosestTarget(const CPerkManager::SPerkVars * perkVars, float* detectedDist, const float alarmHeight);
	void audioFeedback(float noramlizedRange, bool detected);
	void setDetected(const bool detected);

	const float *m_scanSpeed;
	float m_range;
	float m_lastDetectedRange;
	CAudioSignalPlayer m_beep;
	bool m_bSuppressBeep;
	bool m_detected;
	bool m_bCutoutBeepOnTargetLoss; 

};

#endif
