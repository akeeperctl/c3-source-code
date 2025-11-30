#include "StdAfx.h"
#include "AlienHeavyWeapon.h"
#include "Actor.h"
#include "ItemSharedParams.h"
#include "FireMode.h"

#include "HUD/HUDEventDispatcher.h"

namespace
{



	bool ActorUsingSameAlienWeapon(const CActor* pActor, const CAlienHeavyWeapon* pAlienWeapon)
	{
		if (!pActor || !pActor->IsPlayer())
			return false;

		CItem* pCurrentItem = static_cast<CItem*>(pActor->GetCurrentItem());
		IEntityClass* pCurrentItemClass = pCurrentItem ? pCurrentItem->GetEntity()->GetClass() : 0;

		bool sameClass = (pCurrentItemClass == pAlienWeapon->GetEntity()->GetClass());

		return sameClass;
	}



	bool ActorCanHarvestAlienAmmo(const CActor* pActor)
	{
		if (!pActor || !pActor->IsPlayer())
			return false;

		CItem* pCurrentItem = static_cast<CItem*>(pActor->GetCurrentItem());
		CWeapon* pWeapon = pCurrentItem ? static_cast<CWeapon*>(pCurrentItem->GetIWeapon()) : 0;
		if (!pWeapon)
			return false;

		CFireMode* pFireMode = pWeapon->GetCFireMode(pWeapon->GetCurrentFireMode());
		if (!pFireMode)
			return false;

		int currentAmmo = pFireMode->GetAmmoCount();
		int maxAmmo = pFireMode->GetClipSize();
		bool canPickupAmmo = currentAmmo < maxAmmo;

		return canPickupAmmo;
	}



}



CAlienHeavyWeapon::CAlienHeavyWeapon()
	:	m_ownerWasDead(false)
{
}



void CAlienHeavyWeapon::Update(SEntityUpdateContext& ctx, int slot)
{
	BaseClass::Update(ctx, slot);

	CActor* pOwnerActor = GetOwnerActor();
	if (slot==eIUS_General && IsOwnerAlien(pOwnerActor))
	{
		if (ShouldDetatchFromHand(pOwnerActor, false))
		{
			gEnv->pEntitySystem->RemoveEntity( GetEntityId() );
		}
		else
			RequireUpdate(eIUS_General);
	}
}




void CAlienHeavyWeapon::Drop(float impulseScale, bool selectNext, bool byDeath)
{
	CActor* pOwner = GetOwnerActor();

	BaseClass::Drop(impulseScale, selectNext, byDeath);

	if (IsOwnerAlien(pOwner))
	{
		if (byDeath)
			m_ownerWasDead = true;
		bool shouldDetatch = ShouldDetatchFromHand(pOwner, byDeath);
		if (!shouldDetatch)
			ReAttachToHand(pOwner);
		Hide(shouldDetatch);
	}
	
	if (!gEnv->bMultiplayer && !gEnv->pSystem->IsSerializingFile())
	{
		IFireMode* pFireMode = GetFireMode(GetCurrentFireMode());
		IEntityClass* pCurrentAmmoType = pFireMode ? pFireMode->GetAmmoType() : NULL;
		
		if (IsOwnerPlayer(pOwner) && pFireMode)
		{
			int currentAmmoCount = GetAmmoCount(pCurrentAmmoType);
			SetAmmoCount(pCurrentAmmoType, 0);
			SetBonusAmmoCount(pCurrentAmmoType, currentAmmoCount);
		}
		else if(pFireMode)
		{
			const int maxAmmo = pFireMode->GetClipSize();
			SetBonusAmmoCount(pCurrentAmmoType, maxAmmo);
		}
	}
}



void CAlienHeavyWeapon::Use(EntityId userId)
{
	if (IsOwnerDeadBody())
		DetatchFromDeadHand();

	if (!gEnv->bMultiplayer && !gEnv->pSystem->IsSerializingFile())
	{
		bool playerStartUsing = (m_owner.GetId() != userId);
		IFireMode* pFireMode = GetFireMode(GetCurrentFireMode());
		if (playerStartUsing && pFireMode)
		{
			IEntityClass* pCurrentAmmoType = pFireMode->GetAmmoType();
			int currentAmmo = GetBonusAmmoCount(pCurrentAmmoType);
			SetBonusAmmoCount(pCurrentAmmoType, 0);
			SetAmmoCount(pCurrentAmmoType, currentAmmo);
		}
	}

	BaseClass::Use(userId);
}



void CAlienHeavyWeapon::Select(bool select)
{
	CActor* pCurrentActor = GetOwnerActor();

	BaseClass::Select(select);

	if (IsOwnerAlien(pCurrentActor) && !ShouldDetatchFromHand(pCurrentActor, false))
		ReAttachToHand(pCurrentActor);
}



bool CAlienHeavyWeapon::CanPickUp(EntityId playerId) const
{
	CActor* pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(playerId));
	if (!gEnv->bMultiplayer && ActorUsingSameAlienWeapon(pActor, this))
	{
		return true;
	}
	return BaseClass::CanPickUp(playerId);
}



bool CAlienHeavyWeapon::CheckAmmoRestrictions(IInventory * pInventory)
{
	CActor* pActor = static_cast<CActor*>(pInventory->GetActor());
	if (ActorUsingSameAlienWeapon(pActor, this) && ActorCanHarvestAlienAmmo(pActor))
	{
		bool isHidden = GetEntity()->IsHidden();
		bool canPickupAmmo = !isHidden;
		return canPickupAmmo;
	}

	return false;
}



void CAlienHeavyWeapon::PickUpAmmo(EntityId pickerId)
{
	CActor* pActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(pickerId));
	if (GetOwnerId() != pickerId && ActorUsingSameAlienWeapon(pActor, this))
	{
		IItem* pCurrentItem = pActor->GetCurrentItem();
		CWeapon* pCurrentWeapon = static_cast<CWeapon*>(pCurrentItem->GetIWeapon());
		IFireMode* pFireMore = pCurrentWeapon ? pCurrentWeapon->GetFireMode(GetCurrentFireMode()) : 0;
		if (pFireMore)
		{
			IEntityClass* pCurrentAmmoType = pFireMore->GetAmmoType();
			const int maxAmmo = pFireMore->GetClipSize();
			const int bonus = GetBonusAmmoCount(pCurrentAmmoType);
			Hide(true);
			int currentAmmo = pCurrentWeapon->GetAmmoCount(pCurrentAmmoType);

			int prevAmmo = currentAmmo;
			currentAmmo += GetBonusAmmoCount(pCurrentAmmoType);

			int newAmmo = min(maxAmmo, currentAmmo);

			SetBonusAmmoCount(pCurrentAmmoType, 0);
			pCurrentWeapon->SetAmmoCount(pCurrentAmmoType, newAmmo);

			pCurrentWeapon->PlayAction(pCurrentWeapon->GetFragmentIds().pickedup_ammo);

			if(pActor->IsClient())
			{
				SHUDEvent eventPickUp(eHUDEvent_OnAmmoPickUp);
				eventPickUp.AddData(SHUDEventData((void*)GetIWeapon()));
				eventPickUp.AddData(SHUDEventData(newAmmo - prevAmmo));
				eventPickUp.AddData(SHUDEventData((void*)pCurrentAmmoType));
				CHUDEventDispatcher::CallEvent(eventPickUp);
			}
		}
	}
}



void CAlienHeavyWeapon::Reset()
{
	BaseClass::Reset();

	IFireMode* pFireMore = GetFireMode(GetCurrentFireMode());
	if (!gEnv->bMultiplayer && pFireMore)
	{
		IEntityClass* pCurrentAmmoType = pFireMore->GetAmmoType();
		const int maxAmmo = pFireMore->GetClipSize();
		SetBonusAmmoCount(pCurrentAmmoType, maxAmmo);
	}
}



void CAlienHeavyWeapon::ReAttachToHand(CActor* pDeadActor)
{
	if (pDeadActor != 0)
		SetOwnerId(pDeadActor->GetEntity()->GetId());
	AttachToHand(true);
	Hide(false);
	Physicalize(false, false);
}



void CAlienHeavyWeapon::OnDropped(EntityId actorId, bool ownerWasAI)
{
	BaseClass::OnDropped(actorId, ownerWasAI);

	if (GetOwnerId() != 0)
	{
		m_pItemSystem->UnregisterForCollection(GetEntityId());
		RequireUpdate(eIUS_General);
	}
}



void CAlienHeavyWeapon::DetatchFromDeadHand()
{
	AttachToHand(false);

	IGameObject* pGameObject = g_pGame->GetIGameFramework()->GetGameObject( GetOwnerId() );
	if(pGameObject != NULL)
	{
		EntityId entityId = GetEntityId(); 
		SGameObjectEvent goEvent( (uint32)eCGE_ItemTakenFromCorpse, eGOEF_ToExtensions, IGameObjectSystem::InvalidExtensionID, &entityId );
		pGameObject->SendEvent( goEvent );
	}

	SetOwnerId(0);
}



bool CAlienHeavyWeapon::ShouldDetatchFromHand(CActor* pCurrentActor, bool byDeath) const
{
	if (!pCurrentActor)
		return true;
	bool isActorGibbed = pCurrentActor->IsDead() && pCurrentActor->GetEntity()->IsHidden();
	bool alienOwnerReused = !byDeath && m_ownerWasDead && !pCurrentActor->IsDead();
	return isActorGibbed || alienOwnerReused;
}



bool CAlienHeavyWeapon::IsOwnerAlien(CActor* pCurrentActor) const
{
	if (!pCurrentActor)
		return false;
	bool isActorAlien = !pCurrentActor->IsPlayer();
	return isActorAlien;
}



bool CAlienHeavyWeapon::IsOwnerPlayer(CActor* pCurrentActor) const
{
	if (!pCurrentActor)
		return false;
	bool isActorPlayer = pCurrentActor->IsPlayer();
	return isActorPlayer;
}



bool CAlienHeavyWeapon::IsOwnerDeadBody() const
{
	CActor* pOwner = GetOwnerActor();
	bool isOwnerPlayer = pOwner ? pOwner->IsPlayer() : false;
	return !isOwnerPlayer && GetStats().dropped;
}



void CAlienHeavyWeapon::OnFireModeChanged(int currentFireMode)
{
	BaseClass::OnFireModeChanged(currentFireMode);

	if (GetSharedItemParams()->GetGeometryForSlot(eIGS_ThirdPersonAux) && GetOwner() && !IsOwnerFP())
	{
		if (currentFireMode == 0)
		{
			DrawSlot(eIGS_ThirdPerson, true);
			DrawSlot(eIGS_ThirdPersonAux,false);
		}
		else
		{
			DrawSlot(eIGS_ThirdPerson, false);
			DrawSlot(eIGS_ThirdPersonAux,true);
		}
	}
}
