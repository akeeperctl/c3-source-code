#ifndef __HUDWEAPONSELECT_H__
#define __HUDWEAPONSELECT_H__

#include "HUD/Objects/HUDObject.h"

#include "HUD/HUDTypes.h"
#include "Weapon.h"

struct SInteractionInfo;

//////////////////////////////////////////////////////////////////////////


class CHUD_WeaponSelect : public CHUDObject
{

public:

	enum DirtyFlags
	{
		eDF_None						= 0<<0,
		eDF_PrimaryWeapon		= BIT(0),
		eDF_SecondaryWeapon	= BIT(1),
		eDF_Attachment			= BIT(2),
		eDF_Fading					= BIT(3),
		eDF_Display					= BIT(4),
		eDF_GrenadeTime     = BIT(5),
		eDF_UpdateSlots     = BIT(6),
		eDF_All							= 0xFFFF
	};

	enum WeaponSpots
	{
		eWeapon_Primary		= 0,
		eWeapon_Special		= 1,
		eWeapon_Grenade		= 2,
		eWeapon_Binocular	= 3,
		eWeapon_Count			= 4
	};

private:

	typedef	CryFixedWStringT<64>	TWeaponName;

public:

	struct SWeaponInfoAssets
	{
		SWeaponInfoAssets()
			: m_weaponObject(NULL)
		{}

		IFlashVariableObject*		m_weaponObject;
	};

	struct SWeaponInfo
	{
		SWeaponInfo()
			: m_entityId(0)
			, m_pClass(NULL)
			, m_pOldClass(NULL)
			, m_pAmmoClass(NULL)
			, m_displayName(L"")
			, m_fireModeNameForIcon("")
			, m_oldFireModeNameForIcon("")
		{}

		void Clear()
		{
			m_entityId = 0;
			m_pClass = NULL;
			m_pAmmoClass = NULL;
			m_fireModeNameForIcon = "";
			m_oldFireModeNameForIcon = "";
		}

		TWeaponName							m_displayName;
		ItemString							m_fireModeNameForIcon; // It's an override only used for alien weapons where have 1 icon for weapon + fm
		ItemString							m_oldFireModeNameForIcon; // It's an override only used for alien weapons where have 1 icon for weapon + fm
		EntityId								m_entityId;
		IEntityClass*						m_pClass;
		IEntityClass*						m_pOldClass;
		IEntityClass*						m_pAmmoClass;
	};

	CHUD_WeaponSelect();
	virtual ~CHUD_WeaponSelect();

	virtual void		Update(float frameTime);
	virtual void		Init();
	virtual void		PreDelete();
	virtual void		OnSubAssetLoaded();

	virtual void		OnHUDEvent(const SHUDEvent& event);

private:
	struct SHudStyleWeaponSelectItems
	{
		SHudStyleWeaponSelectItems()
			: m_root(NULL)
		{
		}

		SWeaponInfoAssets m_infoAssets[eWeapon_Count];
		IFlashVariableObject* m_root;
	};

	typedef std::vector<SHudStyleWeaponSelectItems> THUDStyleWeaponSelectItems;

	void									OnAmmoPickup(const IEntityClass* pAmmoClass, const int difference);
	void									OnItemSelected(const EntityId itemId);
	void									OnPrepareSwitch(int category, EWeaponSwitchSpecialParam specialParam);

	bool									UpdateWeaponData(const EntityId id, IEntityClass* pClass, IItem* pItem, SWeaponInfo& outInfo) const;
	void									UpdateWeaponDisplay(const SWeaponInfo& info, const SWeaponInfoAssets& infoAssets, IFlashVariableObject* root) const;
	bool									UpdateWeaponInfoDisplay(const SInteractionInfo* pInteractionInfo);
	void									StartGrenadeCountDown(float fGrenadeLifeTime);
	void									UpdateGrenadeTimer(float fRemainingTime);
	void									SetHUDStyle(const EHUDStyle hudStyle);
	const char*						GetIconByClass(IEntityClass* pClass) const;
	EntityId							GetOtherWeapon(IEntity* pEntity) const;
	void									UpdateKeyBindingDisplay();
	void 									UpdateExplosivesAmmo(bool bHasAmmo);
	bool									HasNanoSuit();

	SWeaponInfo						m_infos[eWeapon_Count];

	static CryFixedStringT<64> m_dummyCombinedStr; // Used to combine weapon + fm name

	THUDStyleWeaponSelectItems m_hudStyleItems;
	SHudStyleWeaponSelectItems*	m_pCurrentHUDStyleItems;

	CryFixedStringT<8>		m_switchDirection;

	IEntityClass*					m_pBinocularClass;

	IEntityClass*					m_pWeaponInHand;

	float									m_timerDisplay;
	float									m_timerFade;
	float									m_fRemainingGrenadeLifeTime;

	uint16								m_dirty;

	EHUDStyle							m_hudStyle;

	bool									m_bAlwaysShowWeaponIcon;
	bool									m_bGrenadeCountingEnabled;
	bool									m_switchBackToWeapon;

};


//////////////////////////////////////////////////////////////////////////

#endif

