#include "StdAfx.h"
#include "PhantomPerk.h"

#include "Item.h"
#include "Player.h"
#include "PerkManager.h"
#include "NanoSuitDefs.h"
#include "PlayerPluginEventDistributor.h"

#include "GameCodeCoverage/GameCodeCoverageTracker.h"

PhantomPerk::PhantomPerk() : m_bShotFromCloak(false)
{
}

void PhantomPerk::HandleEvent(EPlayerPlugInEvent perkEvent, void* data)
{
	switch(perkEvent)
	{
	case EPE_SetCloak:
		{
			bool *pEnable = static_cast<bool*>(data);
			bool enabled = (*pEnable);
			SetPhantomAudio(enabled);
			break;
		}
	case EPE_ShotFromCloak:
		{
			if(IsTier(eTierThree))
			{
				m_bShotFromCloak = true;
			}
			break;
		}
	case EPE_Die:
		{
			m_bShotFromCloak = false;
			break;
		}
	default:
		{
			CBasePerk::HandleEvent (perkEvent, data);
			break;
		}
	}
}

void PhantomPerk::SetPhantomAudio(bool enable)
{
	if (enable)
	{
		CCCPOINT(Perk_Phantom_Enter);
		CAudioSignalPlayer::JustPlay("Perk_Phantom_Enter", m_ownerPlayer->GetEntityId());
	}
	else
	{
		CCCPOINT(Perk_Phantom_Exit);
		CAudioSignalPlayer::JustPlay("Perk_Phantom_Exit", m_ownerPlayer->GetEntityId());
	}
}

void PhantomPerk::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	CBasePerk::Enter(pEventDist);
	
	UpdateCloakBlend(true);

	if(!gEnv->bMultiplayer)
	{
		pEventDist->RegisterEvent(this, EPE_SetCloak);
	}
	else
	{
		pEventDist->RegisterEvents(this, EPE_SetCloak, EPE_ShotFromCloak, EPE_Die);
	}
};

void PhantomPerk::Leave()
{

	CBasePerk::Leave();

	UpdateCloakBlend(false);	//Needs to be after IPerk::Leave
};

void PhantomPerk::UpdateCloakBlend(bool enable)
{
	IEntity *pEntity = gEnv->pEntitySystem->GetEntity(m_ownerPlayer->GetEntityId());
	if (pEntity)
	{
		IEntityRenderProxy *pRenderProxy = (IEntityRenderProxy*) pEntity->GetProxy(ENTITY_PROXY_RENDER);
		if (pRenderProxy)
		{
			float scale = m_ownerPlayer->GetCloakBlendSpeedScale();
			if(enable)
			{
				const float blendScale = (gEnv->bMultiplayer == false) && IsTier(eTierSPMaximum) ?
					                           CPerkManager::GetInstance()->GetVars()->perk_Phantom_cloakSpeedBlendScale_Maximum :
				                             CPerkManager::GetInstance()->GetVars()->perk_Phantom_cloakSpeedBlendScale;

				scale *= blendScale;
			}
			pRenderProxy->SetCloakBlendTimeScale(scale);
		}
	}
}

const void* PhantomPerk::GetData(EPlayerPlugInData dataType)
{
	switch(dataType)
	{
		case EPD_PhantomTimeToKill:
			return &CPerkManager::GetInstance()->GetVars()->perk_Phantom_timeFromCloakToKill;
		case EPD_GetCloakBlendSpeedScale:
			if(IsEntered())	//gets called post leave
			{
				const float *blendScale = (gEnv->bMultiplayer == false) && IsTier(eTierSPMaximum) ?
					                          &CPerkManager::GetInstance()->GetVars()->perk_Phantom_cloakSpeedBlendScale_Maximum :
				                            &CPerkManager::GetInstance()->GetVars()->perk_Phantom_cloakSpeedBlendScale;

				return blendScale;
			}
		case EPD_GetCloakTimeDelay:
			{
				const float *delay = (gEnv->bMultiplayer == false) && IsTier(eTierSPMaximum) ?
																&CPerkManager::GetInstance()->GetVars()->perk_Phantom_cloakDelay_Maximum :
																&CPerkManager::GetInstance()->GetVars()->perk_Phantom_cloakDelay;

				return delay;
			}
	}
	return NULL;
}

void PhantomPerk::Update( const float dt )
{
	if(m_bShotFromCloak)
	{
		CNanoSuit* pNanosuit = m_ownerPlayer->GetNanoSuit();
		if(pNanosuit && pNanosuit->GetActiveMode() == eNanoSuitMode_Default)
		{
			pNanosuit->ForceRechargeTime(eNEB_Stealth, CPerkManager::GetInstance()->GetVars()->perk_Phantom_shootFromStealthShutdownTime);
			m_bShotFromCloak = false;
		}
	}
}
