/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2010.

-------------------------------------------------------------------------
History:
- 11:08:2010  Created by Jens Schöbel

*************************************************************************/

#ifndef HUD_CINEMATICMOMENT_H
#define HUD_CINEMATICMOMENT_H

#include "HUD/Objects/HUDObject.h"

//////////////////////////////////////////////////////////////////////////
class HUD_CinematicMoment : public CHUDObject
{

public:
  HUD_CinematicMoment();
  virtual ~HUD_CinematicMoment();

  virtual void Update	(float frameTime);
  virtual void OnHUDEvent(const SHUDEvent& evt);
  virtual void Init();
  virtual void PreDelete();

private:
  void EventPlayCinematic( int );
  void EventStopCinematic();
	void UpdateView(const CCamera *pCamera);
	void UpdateView(const SViewParams *pViewParams);
	void UpdateView(Vec3 viewPosition, const Quat& viewRotation, const float fov);

  void SafeReleaseCurrentEntity();

  IFlashVariableObject*		m_cinematicPlaneObject;
  IFlashPlayer* m_flashplayer;
  CryFixedStringT<64> m_hudStateAtPlayStart;
  EntityId m_entityId;

	float m_postReleaseUpdateTimer;

  bool m_startPlaying;
  bool m_isPlaying;
};

//////////////////////////////////////////////////////////////////////////

#endif

