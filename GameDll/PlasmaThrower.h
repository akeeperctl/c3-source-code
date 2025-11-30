#pragma once

#ifndef PlasmaThrower_h
#define PlasmaThrower_h

#include "AlienHeavyWeapon.h"

class CPlasmaThrower : public CAlienHeavyWeapon
{
private:
	typedef CAlienHeavyWeapon BaseClass;

public:
	virtual void Drop(float impulseScale, bool selectNext = true, bool byDeath = false);
	virtual void Select(bool select);
};

#endif
