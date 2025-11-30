#ifndef __MENUDATAINFICTION_H__
#define __MENUDATAINFICTION_H__

#include "FrontEnd/MenuData.h"
#include "HUD/MinimapHandler.h"
#include "HUD/ControllerButtons.h"
#include "ItemString.h"
#include "Audio/AudioSignalPlayer.h"
#include "WeaponStats.h"

//////////////////////////////////////////////////////////////////////////

struct IFlashPlayer;
class CItem;

//////////////////////////////////////////////////////////////////////////


class CMenuWeaponCustomization: public CMenuObject
{
	enum eWeaponCustomizationDF
	{
		eDF_None,
		eDF_PushData,
		eDF_FirstOpen,
	};

public:

	enum EAttachmentSlots
	{
		eSlot_Invalid,
		eSlot_Barrel,
		eSlot_Scope,
		eSlot_Bottom,
		eSlot_Ammo
	};

	struct SAttachmentOffset
	{
		SAttachmentOffset& operator=( const SAttachmentOffset &other )
		{
			m_pos = other.m_pos;
			m_rot = other.m_rot;
			return *this;
		}
		Vec2		m_pos;
		float		m_rot;
	};

	CMenuWeaponCustomization();
	virtual ~CMenuWeaponCustomization();

	typedef CryFixedArray<ItemString,4> TAttachmentArray;
	typedef std::map<IEntityClass*, IEntityClass*> TAttachmentAmmoMap;

	typedef std::map<EAttachmentSlots, SAttachmentOffset> TAttachmentOffsetMap;
	typedef std::map<IEntityClass*, TAttachmentOffsetMap> TAttachmentOffsetWeaponMap;

	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual bool HandleCommand(const char* szCommand, const char* szArgs, void* pUserData);
	virtual void Update(float frameTime);
	virtual void Close();
	virtual bool OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent);

private:

	void AttachAccessory(CItem* pWeapon, const ItemString& accessoryName);
	void DetachAccessory(CItem* pWeapon, const ItemString& accessoryName);
	CItem* GetPrimaryItem() const;
	CItem* GetSecondaryItem() const;
	void AttachDefaultAccessory(CItem* pWeapon, const ItemString& category);
	void PushData();

	TAttachmentOffsetWeaponMap m_offsets;

	CryFixedStringT<32> m_previousAttachmentSlot;

	Vec2 m_canvas;
	Vec2 m_safeAreaOffset;

	int	m_weaponStats[eWeaponStat_NumStats];

	IFlashVariableObject* m_object;
	IFlashVariableObject* m_pPageRootObject;
	IFlashVariableObject* m_weaponDescription;
	IFlashVariableObject* m_pAmmo;
	IFlashVariableObject* m_pBarrel;
	IFlashVariableObject* m_pScope;
	IFlashVariableObject* m_pBottom;

	float m_hud_WEAPON_CUSTOMIZATION_WIDESCREEN_OFFSET;

	float m_fPushTime;
	int	m_frame;
	int m_currentFiremode;
	int m_weaponCustomizationBorder;
	bool m_bMenuOpened;
	bool m_bWeaponRaised;
	bool m_bPushingData;
	bool m_bInitialDataSet;
	bool m_bClosedByMelee;
	bool m_bClosedByFire;

	uint32 m_dirtyFlags;

};


//////////////////////////////////////////////////////////////////////////

class CPersistantStats;

#define PERKMENU_NUM_LOADOUTS 3
#define PERKMENU_MODULES_PER_LOADOUT 4


class CMenuPerkCustomization: public CMenuObject
{
public:

	class CMenuPerkLoadout
	{

	public:

		CMenuPerkLoadout();
		virtual ~CMenuPerkLoadout();

		void InitFromFlash(IFlashPlayer* pFlashPlayer);

		void Clear();
		void SetLoadoutModule(const size_t index, const char* module);
		const char* GetLoadoutModule(const size_t index);
		void LoadLoadout(const char* loadoutString);

		void GetSaveString(CryFixedStringT<256>& outString);

	private:

		typedef CryFixedStringT<32> TPerkModuleName;

		CryFixedArray<TPerkModuleName, PERKMENU_MODULES_PER_LOADOUT> m_modules;
	};

	enum ePerksDirtyFlags
	{
		eDF_None						= 0,
		eDF_PushData				= BIT(0),
		eDF_UpdateNanites		= BIT(1),
		eDF_PadButtonState	= BIT(2),
		eDF_LoadoutSaved		= BIT(3),
		eDF_LoadoutLoaded		= BIT(4),
		eDF_All							= 0xFFFF
	};

	enum EPerkPadButtonState
	{
		ePBS_None = 0,
		ePBS_Activate,
		ePBS_Buy
	};

	CMenuPerkCustomization();
	virtual ~CMenuPerkCustomization();

	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void OnCommand(const char* command, const char* param);
	virtual void Close();
	virtual void OnControlSchemeChanged(const EControlScheme controlScheme);
	virtual bool OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent);
	void Update(float frameTime);

private:
	void ToggleClientModule(const char* moduleName);
	void UpdateTextVisibility();
	void PushData();

	void HandleControllerLoadoutRequest(const int index, const int activationMode);
	void LoadLoadout(const int index);
	void SaveLoadout(const int index);
	void TogglePerk(const char* perkName);

	CryFixedArray<CMenuPerkLoadout, PERKMENU_NUM_LOADOUTS> m_loadouts;
	CryFixedArray<CControllerButtons, PERKMENU_NUM_LOADOUTS> m_loadoutButtons;

	CMenuPerkLoadout m_currentLoadout;

	CAudioSignalPlayer		m_progressSound;

	CryFixedStringT<32> m_previousPerkSlot;

	Vec2 m_canvas;
	Vec2i m_flashCanvas;

	int	m_frame;
	EntityId m_previousWeaponId;

	static const unsigned int MAX_NUM_ATTACHEMENTS = 5;
	Vec3 m_currentAttachementPositions[MAX_NUM_ATTACHEMENTS];

	IFlashVariableObject* m_object;
	IFlashVariableObject* m_pRoot;
	IFlashVariableObject* m_pCurrentLoadoutArray;
	IFlashVariableObject* m_pMovable;
	IFlashVariableObject* m_savingDisplays[PERKMENU_NUM_LOADOUTS];

	float m_savingDelay;
	int m_savingLoadout;
	int m_updatedLoadout;

	uint8 m_desiredPadButtonState;
	uint8 m_dirtyFlags;
	bool  m_perkOfTheJobAchievementTriggered;
	bool	m_buyPopupVisible;
};


//////////////////////////////////////////////////////////////////////////


class CMenuObjectivesMap: public CMenuObject
{
public:

	CMenuObjectivesMap();
	virtual ~CMenuObjectivesMap();

	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void OnCommand(const char* command, const char* param);
	virtual void Close();
	virtual void Update(float frameTime);
	virtual bool OnAction(const ActionId& action, int activationMode, float value, const SInputEvent &inputEvent);

private:

	Vec2 AddIcon(IFlashVariableObject* root, const Vec3& pos, const Vec3& dir, const char* icon, const bool ignoreRotation) const;
	void AddObjective(IFlashVariableObject* root, const Vec3& pos, const char* message, const char* description, const bool secondary, const int status, const bool shouldShowOnRadar) const;
	void ApplyMapRotation(Vec2& relPos, const float fakeRotation) const;
	void PushData();
	
	CMinimapHandler       m_minimap;
	IFlashVariableObject* m_object;
	IFlashVariableObject* m_mapObject;
	Vec2									m_playerPos;
	bool									m_isShowingMap;
	bool									m_updatePadButtons;
	bool									m_zoomedOut;
};


//////////////////////////////////////////////////////////////////////////


class CMenuRadarMap: public CMenuObject
{
public:

	CMenuRadarMap();
	virtual ~CMenuRadarMap();

	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void OnCommand(const char* command, const char* param);
	virtual void Update(float frameTime);
	virtual void Close();

private:

	void SetControlScheme(CFlashFrontEnd* pFlashFrontEnd, const EControlScheme controlScheme);
	void UpdateControlScheme();
	void AnnounceText(IFlashPlayer* pPlayer);
	void UpdateMoveSound(CAudioSignalPlayer &outMoveLoop, float &outPlayTimer, const float frameTime);

	const float GetIconScale() const;

	CMinimapHandler       m_minimap;

	struct SControlHint
	{
		SControlHint()
		: m_leftText(NULL)
		, m_rightText(NULL)
		{

		}
		void Announce(IFlashPlayer* pPlayer, const char* path);
		void Setup(const char* prompt, const char* action, const char* actionMap);
		void Close();
		void SetVisible(const bool visible);

		CControllerButtons		m_button;
		IFlashVariableObject*	m_leftText;
		IFlashVariableObject*	m_rightText;
	};

	const static int k_hints = 5;
	SControlHint m_hint[k_hints];

	CAudioSignalPlayer m_pointerMoveLoop;
	CAudioSignalPlayer m_arrowMoveLoop;
	float m_pointerMoveShouldPlay;
	float m_arrowMoveShouldPlay;

	EControlScheme m_controlScheme;

	IFlashVariableObject* m_object;
	IFlashVariableObject*	m_root;
	IFlashVariableObject*	m_pointer;
	IFlashVariableObject*	m_arrow;
	IFlashVariableObject*	m_countdown;

	float m_countdownTimer;
	int m_interactive;
	bool m_lastVisible;
	bool m_usingHudRadar;

};


//////////////////////////////////////////////////////////////////////////

#endif
