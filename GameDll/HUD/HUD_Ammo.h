#ifndef __HUDAMMO_H__
#define __HUDAMMO_H__

#include "HUD/Objects/HUDObject.h"
#include "Weapon.h"


//////////////////////////////////////////////////////////////////////////


class CHUD_Ammo : public CHUDObject
{

public:

	enum DirtyFlags
	{
		eDF_None						= 0<<0,
		eDF_Ammo						= BIT(0),
		eDF_ClipSize				= BIT(1),
		eDF_InventoryAmmo		= BIT(2),
		eDF_WeaponName			= BIT(3),
		eDF_LowWarnings			= BIT(4),
		eDF_AdditionalAmmo	= BIT(5),
		eDF_Visibility			= BIT(6),
		eDF_FireMode				= BIT(7),
		eDF_All							= 0xFFFF
	};


	CHUD_Ammo();
	virtual ~CHUD_Ammo();

	virtual void		Init();
	virtual void		PreDelete();
	virtual void		Update	(float frameTime);
	virtual void		OnSubAssetLoaded();

	virtual void		OnHUDEvent(const SHUDEvent& event);

private:
	struct SHudStyleAmmoItems
	{
		SHudStyleAmmoItems()
			: m_objectAmmo(NULL)
			, m_objectFM(NULL)
			, m_objectDPad(NULL)
			, m_bgAmmoLeft(NULL)
			, m_bgAmmoRight(NULL)
			, m_infinityIconWeapon(NULL)
			, m_infinityIconInventory(NULL)
		{
		}

		IFlashVariableObject* m_objectAmmo;
		IFlashVariableObject*	m_objectFM;
		IFlashVariableObject*	m_objectDPad;
		IFlashVariableObject*	m_bgAmmoLeft;
		IFlashVariableObject*	m_bgAmmoRight;
		IFlashVariableObject*	m_infinityIconWeapon;
		IFlashVariableObject*	m_infinityIconInventory;
	};

	typedef std::vector<SHudStyleAmmoItems> THUDStyleAmmoItems;

	void								Reset();

	void								OnItemSelected(EntityId itemId);
	void								OnReloaded(IWeapon* pWeapon);
	void								OnSetAmmoCount(IWeapon* pWeapon);
	void								OnFireModeChanged(IWeapon * pWeapon, int currentFireMode, bool bForceFireModeUpdate = false);
	void								OnAmmoPickup(const IWeapon* pWeapon, const IEntityClass* pAmmoClass, const int difference);

	void								UpdateWeaponEnvironment(const IWeapon* pWeapon);
	void								UpdateWeaponStats(IWeapon* pWeapon);

	void								UpdateExplosivesAmmo(const IWeapon* pWeapon);

	void								UpdateLowAmmoWarning(const IWeapon* pWeapon);

	void								UpdateAmmo(IWeapon* pWeapon);

	void								UpdateWeaponName(const EntityId id, IWeapon* pWeapon);
	
	ILINE void					SetClipSize(int clipSize){ m_clipSize = clipSize;	}

	const CFireMode*		GetFireMode(const EntityId weaponId, const int iFireModeIndex) const;

	void								SetHUDStyle(const EHUDStyle hudStyle);

	CryFixedStringT<64>	m_fireModeIcon;
	CryFixedStringT<32>	m_ammoType;
	CryFixedStringT<32>	m_weaponClass;

	THUDStyleAmmoItems	m_hudStyleItems;
	SHudStyleAmmoItems* m_pCurrentHUDStyleItems;

	EntityId						m_weaponId;

	IFlashVariableObject*		m_objectRoot;

	int									m_iFireModeIndex;

	int16								m_clipSize;
	int16								m_weaponAmmo;
	int16								m_weaponAdditionalAmmo;

	int16								m_inventoryAmmo;
	int16               m_inventoryAmmoCapacity;

	uint16							m_dirty;

	EHUDStyle						m_hudStyle;

	bool								m_lowTotalAmmoWarning;
	bool								m_lowAmmoInClipWarning;
	bool								m_leavingBattleArea;
	bool								m_showingUse;
	bool								m_lastShowingUse;
	bool								m_shouldShowLowAmmoWarning;

	bool								m_forceInfiniteWeaponAmmo;
	bool								m_forceInfiniteInventoryAmmo;
	bool								m_fireModeIconHidden;

	bool								m_validAssets;
};


//////////////////////////////////////////////////////////////////////////

#endif

