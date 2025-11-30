/*************************************************************************
  Crytek Source File.
  Copyright (C), Crytek Studios, 2011.
 -------------------------------------------------------------------------
  $Id$
  $DateTime$
  Description: Util function for suit disruptor
  
 -------------------------------------------------------------------------
  History:
  - 10:10:2011: Created by Colin Gulliver

*************************************************************************/

#ifndef __SUITDISRUPTORUTILS_H__
#define __SUITDISRUPTORUTILS_H__

class CPlayer;

namespace SuitDisruptorUtils
{
	struct SSuitDisruptorParams
	{
		SSuitDisruptorParams()
			: m_teamId(0)
			, m_pRadiusEffect(NULL)
			, m_fEffectTimer(0.f)
			, m_fEffectTimerLength(0.f)
			, m_fRangeSqr(1.f)
			, m_fMaxDrainAmount(0.f)
			, m_fMaxSpeedMultiplier(0.f)
			, m_fMaxInterferenceMultiplier(0.f)
		{
		}

		IParticleEffect *m_pRadiusEffect;
		int m_teamId;
		float m_fEffectTimer;
		float m_fEffectTimerLength;
		float m_fRangeSqr;
		float m_fMaxDrainAmount;
		float m_fMaxSpeedMultiplier;
		float m_fMaxInterferenceMultiplier;
	};

	bool UpdatePulse(SSuitDisruptorParams &params, const float fFrameTime, const Matrix34 &disruptorTM); //Returns true if a new pulse effect was spawned this update
	void UpdateSuitDisruptor(SSuitDisruptorParams &params, CPlayer *pPlayer, const float fFrameTime, const Vec3 &disruptorPos);
	void ResetSuitDisruptor(SSuitDisruptorParams &params, CPlayer *pPlayer);
};

#endif //__SUITDISRUPTORUTILS_H__
