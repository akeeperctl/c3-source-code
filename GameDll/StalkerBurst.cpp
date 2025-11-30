#include "StdAfx.h"
#include "Actor.h"
#include "StalkerBurst.h"


CRY_IMPLEMENT_GTI(CStalkerBurst, CBurst);


CStalkerBurst::CStalkerBurst()
	:	m_fireStarted(false)
{
}


Vec3 CStalkerBurst::GetProbableHit(float maxRayLength, bool *pbHit, ray_hit *pHit) const
{
	if (pbHit)
		*pbHit = false;
	return m_firePosition + TransformDirectionVector(m_fireDirection)*maxRayLength;
}



Vec3 CStalkerBurst::GetFiringDir(const Vec3&, const Vec3&) const
{
	return TransformDirectionVector(m_fireDirection);
}



void CStalkerBurst::StartFire()
{
	if (!CanFire(false))
		return;

	if (!m_fireStarted)
	{
		CActor *pActor = m_pWeapon->GetOwnerActor();
		IMovementController * pMC = pActor ? pActor->GetMovementController() : 0;
		if (pMC)
		{ 
			SMovementState info;
			pMC->GetMovementState(info);
			m_firePosition = info.weaponPosition;
			m_fireDirection = (info.fireTarget-m_firePosition).normalized();
		}
		m_fireStarted = true;
	}

	Parent::StartFire();
	m_fireTriggerDown = false;
}



void CStalkerBurst::EndBurst()
{
	Parent::EndBurst();
	m_fireStarted = false;
}



Vec3 CStalkerBurst::TransformDirectionVector(const Vec3& firingDirection) const
{
	const Vec3 xAxis = firingDirection.cross(Vec3(0, 0, 1)).GetNormalized();
	const Vec3 yAxis = xAxis.cross(firingDirection);

	const float spread = 0.025f;
	const float initialAngle = 0.0f;
	const float totalAngle = 3.1415f * 2.0f;

	const int numBurstShots = GetShared()->burstparams.nshots;
	const float spreadTangent = tan_tpl(spread);
	const float currentAngle = initialAngle + (m_burst_shot / (float)numBurstShots)*totalAngle;
	const Vec3 finalDirection = firingDirection + xAxis*cos_tpl(currentAngle)*spreadTangent + yAxis*sin_tpl(currentAngle)*spreadTangent;

	return finalDirection;
}
