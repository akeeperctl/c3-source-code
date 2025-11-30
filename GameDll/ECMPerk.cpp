#include "StdAfx.h"
#include "ECMPerk.h"

#include "Player.h"
//#include "Utility/CryWatch.h"

//---------------------------------------
CECMPerk::CECMPerk()
{
	m_ignoreRadarJammed = false;

	m_returnInterferenceAmount = 0.0f;
}

//---------------------------------------
CECMPerk::~CECMPerk()
{

}

//---------------------------------------
const void* CECMPerk::GetData(EPlayerPlugInData dataType)
{
	switch(dataType)
	{
	case EPD_ElectronicInterferenceAmount:
		{
			CRY_ASSERT(!m_ownerPlayer->IsClient());
			IActor* pClientActor = gEnv->pGame->GetIGameFramework()->GetClientActor();
			if(pClientActor)
			{
				IEntity* pOwnerEntity = m_ownerPlayer->GetEntity();
				IEntity * pEntity = pClientActor->GetEntity();
				if(pOwnerEntity != NULL && pEntity != NULL)
				{
					const CPerkManager::SPerkVars * perkVars = CPerkManager::GetInstance()->GetVars();

					const Vec3 ownerPos = pOwnerEntity->GetWorldPos();
					const Vec3 entityPos = pEntity->GetWorldPos();

					const float distance2 = ownerPos.GetSquaredDistance(entityPos);
					const float range2 = sqr(*m_interferenceRange);
					const float blend2 = sqr(perkVars->perk_ECM_blendDistance);
					if(distance2 < (range2 + blend2))
					{
						const float verticalDistance2 = sqr((ownerPos.z - entityPos.z));
						const float verticalRange2 = sqr(perkVars->perk_ECM_height);
						if(verticalDistance2 < (verticalRange2 + blend2))
						{
							float blend = (distance2 - range2);
							float vertBlend = (verticalDistance2 - verticalRange2);

							//CryWatch("blend %.2f, vertBlend %.2f", blend, vertBlend);
							blend = max(blend, vertBlend);
							if(blend > 0.0f)
							{
								m_returnInterferenceAmount =  1.0f - (blend / blend2);
							}
							else
							{
								m_returnInterferenceAmount = 1.0f;
							}
							//CryWatch( "m_returnInterferenceAmount:%.2f", m_returnInterferenceAmount);
						}
					}
					else
					{
						m_returnInterferenceAmount = 0.0f;
					}
				}
			}
			return (const void*) &m_returnInterferenceAmount;
		}
	case EPD_ECMRange:
		{
			return m_interferenceRange;
		}
	case EPD_IgnoreRadarJammed:
		{
			m_ignoreRadarJammed = IsTier(eTierTwo);
			return &m_ignoreRadarJammed;
		}
	}

	return NULL;
}


void CECMPerk::InformActiveHasChanged()
{
	const CPerkManager::SPerkVars * perkVars = CPerkManager::GetInstance()->GetVars();

	switch(GetTier())
	{
	case eTierOne:
		m_interferenceRange = &perkVars->perk_ECM_rangeTierOne;
		break;
	case eTierTwo:
		m_interferenceRange = &perkVars->perk_ECM_rangeTierTwo;
		break;
	case eTierThree:
		m_interferenceRange = &perkVars->perk_ECM_rangeTierThree;
		break;
	default:
		CRY_ASSERT(0);
	}
}