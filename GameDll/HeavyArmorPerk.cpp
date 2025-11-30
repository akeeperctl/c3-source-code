#include "StdAfx.h"
#include "HeavyArmorPerk.h"

#include "GameRules.h"
#include "PlayerPlugin.h"

#include "Player.h"

CHeavyArmorPerk::CHeavyArmorPerk(float burnArbsoption, float burnArbsoptionMaximum)
	: m_burnAbsorption(burnArbsoption)
	, m_burnAbsorptionMaximum(burnArbsoptionMaximum)
{

}

CHeavyArmorPerk::~CHeavyArmorPerk()
{

}

void CHeavyArmorPerk::HandleEvent(EPlayerPlugInEvent perkEvent, void* data)
{
	switch(perkEvent)
	{
	case EPE_DamageHandlingTarget:
		{
			PlayerPluginAssert(gEnv->bServer, "EPE_DamageHandling[target] should only be used on a server");

			SDamageHandling* pDamageInfo = static_cast<SDamageHandling*>(data);

			const int hitType  = pDamageInfo->pHitInfo->type;
			const bool isBurnHit = (hitType == CGameRules::EHitType::Fire) || (hitType == CGameRules::EHitType::Mike_Burn);
			if( isBurnHit && InRequiredSuitMode() && (pDamageInfo->pHitInfo->shooterId != m_ownerPlayer->GetEntityId()) )
			{
				const float scaleDamage = IsTier(eTierSPMaximum) ? clamp_tpl( 1.0f - m_burnAbsorptionMaximum, 0.0f, 1.0f) : clamp_tpl( 1.0f - m_burnAbsorption, 0.0f, 1.0f);

				pDamageInfo->damageMultiplier *= scaleDamage;

				PlayerPluginLog("Scaling %s damage by %.3f - multiplier is now %.3f", g_pGame->GetGameRules()->GetHitType(hitType), scaleDamage, pDamageInfo->damageMultiplier);
			}
			break;
		}

	default:
		{
			CBasePerk::HandleEvent (perkEvent, data);
			break;
		}
	}
}