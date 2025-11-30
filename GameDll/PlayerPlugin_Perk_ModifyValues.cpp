#include "StdAfx.h"
#include "PlayerPlugin_Perk_ModifyValues.h"
#include "Player.h"

void CPlayerPlugin_Perk_WeaponPro::InformActiveHasChanged()
{
	CPlayerModifiableValues& pModifiableValues = m_ownerPlayer->GetModifiableValues();
	const CPerkManager::SPerkVars * perkVars = CPerkManager::GetInstance()->GetVars();
	
	if (gEnv->bMultiplayer || (IsTier(eTierSPMaximum) == false))
	{
		pModifiableValues.GetValue(kPMV_WeaponReloadSpeedScale).ChangeModifierStateIfRequired(& perkVars->perk_weaponProReloadSpeedScale, InRequiredSuitMode());
		pModifiableValues.GetValue(kPMV_WeaponZoomTimeScale).ChangeModifierStateIfRequired(& perkVars->perk_weaponProZoomTimeScale, InRequiredSuitMode() && IsTier(eTierTwo));
		pModifiableValues.GetValue(kPMV_WeaponSelectSpeedScale).ChangeModifierStateIfRequired(& perkVars->perk_weaponProSelectSpeedScale, InRequiredSuitMode() && IsTier(eTierThree));
	}
	else
	{
		pModifiableValues.GetValue(kPMV_WeaponReloadSpeedScale).ChangeModifierStateIfRequired(& perkVars->perk_weaponProReloadSpeedScale_Maximum, InRequiredSuitMode());
		pModifiableValues.GetValue(kPMV_WeaponZoomTimeScale).ChangeModifierStateIfRequired(& perkVars->perk_weaponProZoomTimeScale_Maximum, InRequiredSuitMode());
		pModifiableValues.GetValue(kPMV_WeaponSelectSpeedScale).ChangeModifierStateIfRequired(& perkVars->perk_weaponProSelectSpeedScale_Maximum, InRequiredSuitMode());
	}
}

void CPlayerPlugin_Perk_Mobility::InformActiveHasChanged()
{
	CPlayerModifiableValues& pModifiableValues = m_ownerPlayer->GetModifiableValues();
	const CPerkManager::SPerkVars * perkVars = CPerkManager::GetInstance()->GetVars();

	pModifiableValues.GetValue(kPMV_MovementSpeedMultiplier).ChangeModifierStateIfRequired(&perkVars->perk_Mobility_movementSpeedMultiplier, InRequiredSuitMode() );
	pModifiableValues.GetValue(kPMV_WeaponFireFromSprintTimeScale).ChangeModifierStateIfRequired(&perkVars->perk_Mobility_fireFromSprintTimeMultiplier, InRequiredSuitMode() && IsTier(eTierTwo));
}

void CPlayerPlugin_Perk_PointFireEnhance::InformActiveHasChanged()
{
	CPlayerModifiableValues& pModifiableValues = m_ownerPlayer->GetModifiableValues();
	const CPerkManager::SPerkVars * perkVars = CPerkManager::GetInstance()->GetVars();

	pModifiableValues.GetValue(kPMV_WeaponHipSpreadMultiplier).ChangeModifierStateIfRequired(&perkVars->perk_PointFireEnhance_hipSpreadMultiplier_tierOne, InRequiredSuitMode() && GetTier() == eTierOne);
	pModifiableValues.GetValue(kPMV_WeaponHipSpreadMultiplier).ChangeModifierStateIfRequired(&perkVars->perk_PointFireEnhance_hipSpreadMultiplier_tierTwo, InRequiredSuitMode() && GetTier() == eTierTwo);
	pModifiableValues.GetValue(kPMV_WeaponHipSpreadMultiplier).ChangeModifierStateIfRequired(&perkVars->perk_PointFireEnhance_hipSpreadMultiplier_tierThree, InRequiredSuitMode() && GetTier() == eTierThree);
}

void CPlayerPlugin_Perk_RapidFire::InformActiveHasChanged()
{
	CPlayerModifiableValues& pModifiableValues = m_ownerPlayer->GetModifiableValues();
	const CPerkManager::SPerkVars * perkVars = CPerkManager::GetInstance()->GetVars();

	if (gEnv->bMultiplayer || (IsTier(eTierSPMaximum) == false))
	{
		pModifiableValues.GetValue(kPMV_WeaponTimeBetweenShotsMultiplier).ChangeModifierStateIfRequired(&perkVars->perk_rapidFire_timeBetweenShotsMultiplier_tierOne, InRequiredSuitMode() && GetTier() == eTierOne);
		pModifiableValues.GetValue(kPMV_WeaponTimeBetweenShotsMultiplier).ChangeModifierStateIfRequired(&perkVars->perk_rapidFire_timeBetweenShotsMultiplier_tierTwo, InRequiredSuitMode() && GetTier() == eTierTwo);
		pModifiableValues.GetValue(kPMV_WeaponTimeBetweenShotsMultiplier).ChangeModifierStateIfRequired(&perkVars->perk_rapidFire_timeBetweenShotsMultiplier_tierThree, InRequiredSuitMode() && GetTier() == eTierThree);
	}
	else
	{
		pModifiableValues.GetValue(kPMV_WeaponTimeBetweenShotsMultiplier).ChangeModifierStateIfRequired(& perkVars->perk_rapidFire_timeBetweenShotsMultiplier_Maximum, InRequiredSuitMode());
	}
}

void CPlayerPlugin_Perk_AimEnhance::InformActiveHasChanged()
{
	CPlayerModifiableValues& pModifiableValues = m_ownerPlayer->GetModifiableValues();
	const CPerkManager::SPerkVars * perkVars = CPerkManager::GetInstance()->GetVars();

	pModifiableValues.GetValue(kPMV_WeaponSightRecoilMultiplier).ChangeModifierStateIfRequired(&perkVars->perk_aimEnhance_sightRecoilMultiplier_tierOne, InRequiredSuitMode() && GetTier() == eTierOne);
	pModifiableValues.GetValue(kPMV_WeaponSightRecoilMultiplier).ChangeModifierStateIfRequired(&perkVars->perk_aimEnhance_sightRecoilMultiplier_tierTwo, InRequiredSuitMode() && GetTier() == eTierTwo);
	pModifiableValues.GetValue(kPMV_WeaponSightRecoilMultiplier).ChangeModifierStateIfRequired(&perkVars->perk_aimEnhance_sightRecoilMultiplier_tierThree, InRequiredSuitMode() && GetTier() == eTierThree);
}

void CPlayerPlugin_Perk_HeavyWeaponPro::InformActiveHasChanged()
{
	CPlayerModifiableValues& pModifiableValues = m_ownerPlayer->GetModifiableValues();
	const CPerkManager::SPerkVars * perkVars = CPerkManager::GetInstance()->GetVars();

	pModifiableValues.GetValue(kPMV_HeavyWeaponMovementMultiplier).ChangeModifierStateIfRequired(&perkVars->perk_heavyWeaponPro_MovementSpeedMultiplier, InRequiredSuitMode() && IsTier(eTierOne));
	pModifiableValues.GetValue(kPMV_SandboxInteractionSpeedMultiplier).ChangeModifierStateIfRequired(&perkVars->perk_heavyWeaponPro_SandboxInteractionSpeedMultiplier, InRequiredSuitMode() && IsTier(eTierTwo));
	pModifiableValues.GetValue(kPMV_HeavyWeaponRipOffSpeedOverride).ChangeModifierStateIfRequired(&perkVars->perk_heavyWeaponPro_SandboxInteractionSpeedMultiplier, InRequiredSuitMode() && IsTier(eTierTwo));
}
