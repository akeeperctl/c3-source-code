#ifndef __XP_BONUS_PACKAGE_H__
#define __XP_BONUS_PACKAGE_H__

#include "BasePerk.h"

class CXpBonusPerk:
	public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(CXpBonusPerk);

	CXpBonusPerk(	);
	virtual ~CXpBonusPerk();

	int GetBonusMultiplier() const;

	void SetNumAdditionalTimesApplied(uint8 numAdditionalTimesApplied);

protected:
	virtual void Enter(CPlayerPluginEventDistributor* pEventDist);
	virtual void Leave();

	uint8 m_numTimesApplied;
};

#endif //__XP_BONUS_PACKAGE_H__