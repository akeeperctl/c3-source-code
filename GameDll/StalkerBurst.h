#ifndef __STALKER_BURST_H__
#define __STALKER_BURST_H__

#if _MSC_VER > 1000
# pragma once
#endif


#include "Burst.h"



class CStalkerBurst : public CBurst
{
private:
	typedef CBurst Parent;

public:
	CRY_DECLARE_GTI(CStalkerBurst);

	CStalkerBurst();

private:
	virtual Vec3 GetProbableHit(float maxRayLength, bool *pbHit, ray_hit *pHit) const;
	virtual Vec3 GetFiringDir(const Vec3 &probableHit, const Vec3& firingPos) const;
	virtual void StartFire();
	void EndBurst();
	Vec3 TransformDirectionVector(const Vec3& firingDirection) const;

	Vec3 m_firePosition;
	Vec3 m_fireDirection;
	bool m_fireStarted;
};


#endif
