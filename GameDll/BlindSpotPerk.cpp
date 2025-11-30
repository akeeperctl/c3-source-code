#include "StdAfx.h"
#include "BlindSpotPerk.h"
#include "Player.h"
#include "PlayerPluginEventDistributor.h"

void CBlindSpotPerk::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	CBasePerk::Enter(pEventDist);

	pEventDist->RegisterEvents(this, EPE_ItemSelected, EPE_ItemDeselected);
}

void CBlindSpotPerk::Leave()
{
	UpdateActive(false);

	CBasePerk::Leave();
}

void CBlindSpotPerk::UpdateActive(bool perkActive)
{
	IEntityRenderProxy* pRenderProxy = static_cast<IEntityRenderProxy*>(m_ownerPlayer->GetEntity()->GetProxy(ENTITY_PROXY_RENDER));
	if(pRenderProxy)
	{
		pRenderProxy->SetIgnoreHeatAmount(perkActive);
	}

	//We want to hide the player's current item as well
	SetItemIgnoreHeat(m_ownerPlayer->GetCurrentItemId(), perkActive);
}

void CBlindSpotPerk::InformActiveHasChanged()
{
	UpdateActive(IsTier(CBasePerk::eTierTwo));
}

void CBlindSpotPerk::HandleEvent( EPlayerPlugInEvent perkEvent, void* data )
{
	if(IsTier(CBasePerk::eTierTwo))
	{
		switch(perkEvent)
		{
		case EPE_ItemSelected:
			{
				SetItemIgnoreHeat(*(EntityId*)data, true);
				break;
			}
		case EPE_ItemDeselected:
			{
				SetItemIgnoreHeat(*(EntityId*)data, false);
				break;
			}
		}
	}
}

void CBlindSpotPerk::SetItemIgnoreHeat( EntityId itemId, bool ignoreHeat )
{
	IItemSystem* pItemSystem = g_pGame->GetIGameFramework()->GetIItemSystem();
	if(CItem* pItem = static_cast<CItem*>(pItemSystem->GetItem(itemId)))
	{
		pItem->SetIgnoreHeat(ignoreHeat);
	}
}