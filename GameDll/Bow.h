#pragma once

#ifndef _BOW_H_
#define _BOW_H_

#include "Weapon.h"
#include "Utility/Wiggle.h"


class CBowCharge;



class CBow : public CWeapon
{
private:
	typedef CWeapon Parent;

public:
	CBow();
	virtual ~CBow();
	
	virtual void Update(SEntityUpdateContext& ctx, int slot);
	virtual void Select(bool select);
	virtual	uint32 StartDeselection(bool fastDeselect);
	virtual bool UpdateAimAnims(SParams_WeaponFPAiming &aimAnimParams);
	virtual void ChangeFireMode();
	virtual void SwitchAccessory(const ItemString& accessory);
	virtual void DoSwitchAccessory(const ItemString& accessory, bool initialLoadoutSetup = false);
	virtual const SAccessoryParams* GetSecondaryFiremodeAccessory() const;
	virtual const SAccessoryParams* GetDefaultOverrideAccessory() const;
	virtual IEntityClass* GetDefaultOverrideAmmo() const;
	virtual void AttachAccessory(const ItemString& name, bool attach, bool noanim, bool force, bool firstTimeAttached = false, bool initialLoadoutSetup = false);
	virtual void AttachAccessory(IEntityClass* pClass, bool attach, bool noanim, bool force, bool firstTimeAttached = false, bool initialLoadoutSetup = false);
	virtual bool OutOfAmmoTypes() const;
	virtual bool NetSerialize( TSerialize ser, EEntityAspects aspect, uint8 profile, int flags );
	virtual NetworkAspectType GetNetSerializeAspects();
	virtual void NetShoot(const Vec3 &hit, int predictionHandle, int fireModeId);
	virtual void RequestShoot(IEntityClass* pAmmoType, const Vec3 &pos, const Vec3 &dir, const Vec3 &vel, const Vec3 &hit, float extra, int predictionHandle, bool forceExtended);
	virtual bool IsCurrentFireModeFromAccessory() const;

	void SetGPMMSpecialSelect();
	void UnHideDogTags();
	virtual void FullSerialize( TSerialize ser );
	virtual void PostSerialize();

	virtual bool CancelCharge();

	virtual void PickUp(EntityId picker, bool sound, bool select, bool keepHistory, const char* setup);

	virtual void SetOwnerId(EntityId ownerId);

	static const EEntityAspects ASPECT_CHARGING	= eEA_GameServerStatic;

	struct SOverrideAccessoryParams
	{
		SOverrideAccessoryParams() : overrideAccessoryClassId(~uint16(0)) {}

		SOverrideAccessoryParams(uint16 itemOverrideAccessoryClassId) : overrideAccessoryClassId(itemOverrideAccessoryClassId) {}

		void SerializeWith(TSerialize ser)
		{
			ser.Value("overrideAccessoryClassId", overrideAccessoryClassId, 'ui16');
		}

		uint16 overrideAccessoryClassId;
	};

	DECLARE_SERVER_RMI_NOATTACH(SvRequestStartCharging, DefaultParams, eNRT_ReliableUnordered);
	DECLARE_SERVER_RMI_NOATTACH(SvRequestCancelCharging, DefaultParams, eNRT_ReliableUnordered);
	DECLARE_CLIENT_RMI_NOATTACH(ClSetDefaultOverrideAccessory, SOverrideAccessoryParams, eNRT_ReliableUnordered);

private:
	virtual bool OnActionSpecial(EntityId actorId, const ActionId& actionId, int activationMode, float value);
	bool ShouldSwitchToDefaultArrowType() const;
	void UpdateChargeForceFeedback();
	void HandleMPLocalBowSelection();
	void UnHideDogTagsOnSelect();
	IEntityClass* GetAmmoClassFromFiremodeClass(IEntityClass* pFireModeEntityClass) const;

	void DisplayChargedShotHint(const bool bShouldDisplay);

	const SAccessoryParams* FindAccessory(IEntityClass* pAccessorryClass) const;

	ItemString m_defaultAccessory;

	IEntityClass* m_chosenAccessory;
	IEntityClass* m_defaultOverrideAccessory;
	IEntityClass* m_defaultAccessoryClass;
	
	bool m_bDisplayChargeShotHintEnabled; 
	bool m_bUsingDefaultAccessory;
	bool m_switchAccessoryRequested;
	bool m_dogTagsHidden;
};


#endif
