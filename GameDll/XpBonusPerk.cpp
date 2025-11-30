#include "StdAfx.h"
#include "XpBonusPerk.h"

#include "Player.h"

CXpBonusPerk::CXpBonusPerk() : m_numTimesApplied(0)
{
}

CXpBonusPerk::~CXpBonusPerk()
{
}

void CXpBonusPerk::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	CBasePerk::Enter(pEventDist);

	if(CPlayer* pOwner = GetOwnerPlayer())
	{
		m_numTimesApplied = 1;

		int multiplierChange = GetBonusMultiplier();
		pOwner->AddXPBonusMultiplier(multiplierChange);
	}
}

void CXpBonusPerk::Leave()
{

	if(CPlayer* pOwner = GetOwnerPlayer())
	{
		int multiplierChange = -GetBonusMultiplier();
		pOwner->AddXPBonusMultiplier(multiplierChange);
	}

	m_numTimesApplied = 0;

	CBasePerk::Leave();
}

int CXpBonusPerk::GetBonusMultiplier() const
{
	const CPerkManager::SPerkVars* pPerkVars = CPerkManager::GetInstance()->GetVars();

	EPerkTier tier = GetTier();
	switch(tier)
	{
	case eTierOne:
		{
			return pPerkVars->perk_xpBonus_percentageIncrease_tierOne * m_numTimesApplied;
		}
	case eTierTwo:
		{
			return pPerkVars->perk_xpBonus_percentageIncrease_tierTwo * m_numTimesApplied;
		}
	case eTierThree:
		{
			return pPerkVars->perk_xpBonus_percentageIncrease_tierThree * m_numTimesApplied;
		}
	}

	CRY_ASSERT_MESSAGE(false, "CXpBonusPerk::GetBonusMultiplier - Perk Tier not supported");
	return 0;
}

void CXpBonusPerk::SetNumAdditionalTimesApplied( uint8 numAdditionalTimesApplied )
{
	if(CPlayer* pOwner = GetOwnerPlayer())
	{
		int multiplierChange = -GetBonusMultiplier();
		pOwner->AddXPBonusMultiplier(multiplierChange);

		m_numTimesApplied = 1 + numAdditionalTimesApplied;

		multiplierChange = GetBonusMultiplier();
		pOwner->AddXPBonusMultiplier(multiplierChange);
	}
}
