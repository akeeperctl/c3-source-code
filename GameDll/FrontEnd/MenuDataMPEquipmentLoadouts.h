#ifndef __MENUDATA_MP_EQUIPMENT_LOADOUTS_H__
#define __MENUDATA_MP_EQUIPMENT_LOADOUTS_H__

#include "FrontEnd/MenuData.h"
#include "FrontEnd/Menu3dModels/MenuRender3DModelMgr.h"
#include "FrontEnd/WarningsManager.h"
#include "EquipmentLoadout.h"

//////////////////////////////////////////////////////////////////////////

#define EQUIPMENT_LOADOUT_NUM_ATTACHMENTS 3

//////////////////////////////////////////////////////////////////////////

// MP C3 Equipment Select screen setup
class CMenuMPEquipmentSelect: public CMenuObject
{
public:
	CMenuMPEquipmentSelect();
	virtual ~CMenuMPEquipmentSelect();

	// CMenuObject
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();
	virtual void Update(float frameTime);
	virtual bool HandleCommand(const char* szCommand, const char* szArgs, void* pUserData);
	// ~CMenuObject

	static void CorrectAttachmentName( CEquipmentLoadout::TFixedString &name );

private:

	enum EModelIndexType
	{
		eMID_Character,
		eMID_Character_PrimaryWeapon,
		eMID_Character_PrimaryWeapon_Attachment0,
		eMID_Character_PrimaryWeapon_Attachment1,
		eMID_Character_PrimaryWeapon_Attachment2,
		eMID_Character_SecondaryWeapon,
		eMID_Character_SecondaryWeapon_Attachment0,
		eMID_Character_SecondaryWeapon_Attachment1,
		eMID_Character_SecondaryWeapon_Attachment2,
		eMID_Character_ExplosiveWeapon,
		eMID_PrimaryWeapon,
		eMID_PrimaryWeapon_Attachment0,
		eMID_PrimaryWeapon_Attachment1,
		eMID_PrimaryWeapon_Attachment2,
		eMID_SecondaryWeapon,
		eMID_SecondaryWeapon_Attachment0,
		eMID_SecondaryWeapon_Attachment1,
		eMID_SecondaryWeapon_Attachment2,
		eMID_ExplosiveWeapon,
		eMID_HunterBow,
		eMID_Num,	// Keep Last
	};

	enum EAttachPos
	{
		eAP_Weapon,
		eAP_Holster1,
		eAP_Holster2,
	};

	struct SWeaponFlashDisplay
	{
		SWeaponFlashDisplay()
		{
			memset(this, 0, sizeof(*this));

			m_modelSlotCharacter = CMenuRender3DModelMgr::kAddedModelIndex_Invalid;
			m_modelSlotWeapon = CMenuRender3DModelMgr::kAddedModelIndex_Invalid;
			m_modelSlotCharacterWeapon = CMenuRender3DModelMgr::kAddedModelIndex_Invalid;
			
			for (int i=0; i<EQUIPMENT_LOADOUT_NUM_ATTACHMENTS; ++i)
			{
				m_modelSlotWeaponAttachments[i] = CMenuRender3DModelMgr::kAddedModelIndex_Invalid;
				m_modelSlotCharacterWeaponAttachments[i] = CMenuRender3DModelMgr::kAddedModelIndex_Invalid;
			}
		}

		void InitFlashObjects(IFlashPlayer *pFlashPlayer, const char* szPath, bool bHasAttachments, CEquipmentLoadout::EEquipmentLoadoutUICategories uiCategory);
		void ReleaseFlashObjects();
		void ClearDisplay();
		void SetWeaponDisplay(const CEquipmentLoadout::SEquipmentPackage *pPackage, CEquipmentLoadout::EEquipmentLoadoutCategory category, const uint8 NthIndex, const EAttachPos attachPosType);

		// Model Slots
		CMenuRender3DModelMgr::TAddedModelIndex m_modelSlotCharacter;
		CMenuRender3DModelMgr::TAddedModelIndex m_modelSlotWeapon;
		CMenuRender3DModelMgr::TAddedModelIndex m_modelSlotWeaponAttachments[EQUIPMENT_LOADOUT_NUM_ATTACHMENTS];
		CMenuRender3DModelMgr::TAddedModelIndex m_modelSlotCharacterWeapon;
		CMenuRender3DModelMgr::TAddedModelIndex m_modelSlotCharacterWeaponAttachments[EQUIPMENT_LOADOUT_NUM_ATTACHMENTS];

		IFlashVariableObject* m_pRoot;
		IFlashVariableObject* m_pCategory;
		IFlashVariableObject* m_pModel;
		IFlashVariableObject* m_pAttachmentNames[EQUIPMENT_LOADOUT_NUM_ATTACHMENTS];
		IFlashVariableObject* m_pAttachmentModels[EQUIPMENT_LOADOUT_NUM_ATTACHMENTS];
		IFlashVariableObject* m_pAttachmentIcons[EQUIPMENT_LOADOUT_NUM_ATTACHMENTS];
		bool m_bHasAttachments;
		bool m_bSupportsAttachments;
	};

	struct SPerkFlashDisplay
	{
		SPerkFlashDisplay()
		{
			memset(this, 0, sizeof(*this));
		}

		void InitFlashObjects(IFlashPlayer *pFlashPlayer, const char* szPath, CEquipmentLoadout::EEquipmentLoadoutUICategories uiCategory);
		void ReleaseFlashObjects();
		void ClearDisplay();
		void SetPerkDisplay(const CEquipmentLoadout::SEquipmentPackage *pPackage, const uint8 NthIndex);

		IFlashVariableObject* m_pRoot;
		IFlashVariableObject* m_pDescription;
		IFlashVariableObject* m_pPerkIcon;
		IFlashVariableObject* m_pPerkIconLoader;
	};

	struct SBowAccessoryDisplay
	{
		SBowAccessoryDisplay()
		{
			memset(this, 0, sizeof(*this));

			m_modelSlotBowAccessory = CMenuRender3DModelMgr::kAddedModelIndex_Invalid;
		}

		void InitFlashObjects(IFlashPlayer *pFlashPlayer, const char* szPath);
		void ReleaseFlashObjects();
		void ClearDisplay();
		void SetAccessoryDisplay(const CEquipmentLoadout::SEquipmentPackage *pPackage);

		// Model Slots
		CMenuRender3DModelMgr::TAddedModelIndex m_modelSlotBowAccessory;

		IFlashVariableObject* m_pRoot;
		IFlashVariableObject* m_pCategory;
		IFlashVariableObject* m_pModel;
	};

	void UpdateDisplay();
	void UpdatePackages();
	void UpdatePackageDisplay(const int index);
	void UpdateSpawnStatusMessage();
	void UpdatePadButtonsCommands(CEquipmentLoadout::EEquipmentLoadoutUICategories uiCategory);

	SWeaponFlashDisplay m_primaryWeaponFlash;
	SWeaponFlashDisplay m_secondaryWeaponFlash;
	SWeaponFlashDisplay m_explosiveWeaponFlash;
	SPerkFlashDisplay m_perk1Flash;
	SPerkFlashDisplay m_perk2Flash;
	SPerkFlashDisplay m_perk3Flash;
	SBowAccessoryDisplay m_bowAccessoryFlash;

	CMenuRender3DModelMgr::TAddedModelIndex m_3dModelIds[eMID_Num];

	IFlashPlayer*          m_pFlashPlayer;
	IFlashVariableObject*  m_pRoot;

	IFlashVariableObject*  m_pSpawnStatusMessage;
	IFlashVariableObject*  m_pContents;
	IFlashVariableObject*  m_pPackName;
	IFlashVariableObject*  m_pPackDescription;
	IFlashVariableObject*	 m_pSpinner;

	int										 m_delay;
	CEquipmentLoadout::EEquipmentLoadoutUICategories m_currentlyHighlightedCategory;

	bool                   m_bInitModelTextures;
	bool                   m_bCustomising;
	bool									 m_bShowingSpinner;

	static TKeyValuePair<EModelIndexType,const char*> s_modelSlotNames[];
};

#define MENU_EQUIPMENT_CUSTOMISE_NUM_ITEMS 7

// MP C3 Equipment customizing screen setup
class CMenuMPEquipmentCustomise : public CMenuObject, IGameWarningsListener
{
public:
	CMenuMPEquipmentCustomise();
	virtual ~CMenuMPEquipmentCustomise();

	// CMenuObject
	virtual void Announce(IFlashPlayer* pFlashPlayer);
	virtual void Close();
	virtual void Update(float frameTime);
	virtual bool HandleCommand(const char* szCommand, const char* szArgs, void* pUserData);
	// ~CMenuObject

	// IHUDWarningsListener
	virtual bool OnWarningReturn(THUDWarningId id, const char* returnValue);
	virtual void OnWarningRemoved(THUDWarningId id) {};
	// ~IHUDWarningsListener

private:
	enum EUIAttachmentCategories
	{
		eUIAC_Scope = 0,
		eUIAC_Barrel,
		eUIAC_UnderBarrel,
		eUIAC_Skins,
		eUIAC_Num,	// Keep Last
	};

private:
	// Screen Updaters
	void UpdateDisplay();
	void UpdateAttachmentsDisplay(const bool bIsRefresh);

	// Display Panel Updaters
	void UpdateItemDisplay(const int itemId);
	void UpdateWeaponItemDisplay(const CEquipmentLoadout::SEquipmentItem* pItem, const bool bUpdateAsASkin);

	void UpdateWeaponStats( bool bLocked, const CEquipmentLoadout::SEquipmentItem* pParentItem, int itemLevel );

	void UpdatePerkItemDisplay(const CEquipmentLoadout::SEquipmentItem* pItem);
	void UpdateAttachmentItemDisplay(const EUIAttachmentCategories attachmentCategory, const CEquipmentLoadout::SEquipmentItem* pItem);
	void UpdateItemDisplayCommon(const CEquipmentLoadout::SEquipmentItem* pItem);
	int UpdateItemDisplaySkillAssessmentInfo(const CEquipmentLoadout::SEquipmentItem* pItem, bool bLocked = false);

	void UpdateStatBars(const char* pStatName, const int baseValue, const int modifiedValue);
	void UpdateAllStatsBars(const CEquipmentLoadout::SEquipmentItem* pItem, const CEquipmentLoadout::SEquipmentItem* pModifierItem);

	void SetTitle();

	// Model Updaters
	void UpdateItemDisplayWeaponModel(const CEquipmentLoadout::SEquipmentItem* pWeaponItem);
	void UpdateItemDisplayAttachmentModel(const EUIAttachmentCategories attachmentCategory, const CEquipmentLoadout::SEquipmentItem* pAttachmentItem, const CEquipmentLoadout::SEquipmentItem* pWeaponItem, const bool bAttachmentLocked);

	void OpenPopUpMenu(const int itemId);
	void OpenAttachmentPopUpMenu(const EUIAttachmentCategories subcategory);
	void AddPopUpMenuOption(const char* pCaption, const char* pAction, const char* pParam, const bool bLocked, const bool bSelection, const char* pUseIcon="", const char* pHighlightAction="", const char* pHighlightParam="");

	bool IsLocked(const int itemId, SPPHaveUnlockedQuery *pResults=NULL) const;
	bool IsLocked(const CEquipmentLoadout::SEquipmentItem *pItem, SPPHaveUnlockedQuery *pResults=NULL) const;
	bool IsLocked(EUnlockType type, const char* name, SPPHaveUnlockedQuery &results) const;

	void UpdateItemListDisplay(const int slotId, const int itemId);
	void EquipItem(const int itemId, bool bModifyAttachments);
	bool CheckCanEquipItem(const int itemId, bool bWantsToModifyAttachments);
	bool HasPrimaryWeaponInSecondarySlot();

	void EquipCurrentAttachments();
	void UpdatePadButtonsCommands(const CEquipmentLoadout::SEquipmentItem *pSelectedItem, const bool bPopUp);

private:
	typedef CryFixedArray<int, 8> TUIAttachmentsArray;
	TUIAttachmentsArray m_attachmentArrays[eUIAC_Num];
	int m_currentAttachments[eUIAC_Num];

	CEquipmentLoadout *m_pEquipmentLoadouts;
	IFlashPlayer*          m_pFlashPlayer;
	IFlashVariableObject*  m_pRoot;
	IFlashVariableObject*  m_pItemListArray;
	IFlashVariableObject*  m_pItemDisplay;

	IFlashVariableObject*  m_pPopUpMenuArray;

	CMenuRender3DModelMgr::TAddedModelIndex m_weapon3DModelId;
	CMenuRender3DModelMgr::TAddedModelIndex m_weaponAttachment3DModelIds[eUIAC_Num];
	CMenuRender3DModelMgr::TAddedModelIndex m_weaponItem3DModelIds[MENU_EQUIPMENT_CUSTOMISE_NUM_ITEMS];

	CMenuRender3DModelMgr::TAddedModelIndex m_unlockWeaponItem3DModelId;

	CEquipmentLoadout::EEquipmentLoadoutUICategories m_curUICategory;
	CEquipmentLoadout::EEquipmentLoadoutCategory m_curCategory;
	int m_curSubCategory;
	int m_curNth;

	int m_curPackage;
	int m_curItemId;
	int m_curParentId;
	int m_equippingItemId;
	int m_perkLoadoutProId;		// Special case perk which gives you 2 primary weapons
	int m_perkAutoArmourId;		// This perk shows a warning when you unequip it
	int m_curDisplayItemId;
	int	 m_delay;

	EUIAttachmentCategories m_curAttachmentSubCategory;
	bool m_bChangingAttachments;
	bool m_bChangingAttachmentsOnly;
	bool m_bEquippingWantsToChangeAttachments;
	bool m_bUpdateNextFrame;
	bool m_bWeaponsProActive;
};

#endif // ~__MENUDATA_MP_EQUIPMENT_LOADOUTS_H__
