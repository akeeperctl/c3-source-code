/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2004.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description:

-------------------------------------------------------------------------
History:

*************************************************************************/
# pragma once

#ifndef _PLASMA_H_
#define _PLASMA_H_


#include "Projectile.h"


class CPlasma : public CProjectile
{
public:
	CPlasma();
	virtual ~CPlasma();

	virtual void HandleEvent(const SGameObjectEvent& event);
	virtual void Update(SEntityUpdateContext &ctx, int updateSlot);

private:
	void DisableTrail();
	void StartCharge();

	Vec3 m_normal;
	bool m_stuck;
	float m_chargeCountDown;
};


#endif
