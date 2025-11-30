#ifndef __MENUDATAMULTIPLAYER_H__
#define __MENUDATAMULTIPLAYER_H__

#include "FrontEnd/MenuData.h"
#include "GameRulesTypes.h"
#include "HUD/Objects/DogTagFlashObject.h"
#include "Dogtag.h"
#include "PlaylistManager.h"

//////////////////////////////////////////////////////////////////////////

struct IFlashPlayer;
struct IFlashVariableObject;

//////////////////////////////////////////////////////////////////////////
// Gamemode switch option, links action name to the current gamelobby rules or sv_gamerules

class CCustomVariantOption : public CMenuSwitch
{
private:
	typedef CMenuSwitch inherited;

public:
	typedef CryFixedArray<CCustomVariantOption*, NUM_GAMEMODE_OPTIONS> TSwitchGamemodeOptionArray;

	virtual ~CCustomVariantOption();
	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void CheckForValueChange(IFlashPlayer *pPlayer) {};

	static TSwitchGamemodeOptionArray s_gamemodeSwitchesArray;
};

class CMenuSwitchGamemodeOption: public CCustomVariantOption 
{
private:
	typedef CCustomVariantOption inherited;

public:
	CMenuSwitchGamemodeOption();

	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);

	virtual bool IsProfileOptionName(const char *pOptionName);
	virtual void CheckForValueChange(IFlashPlayer *pPlayer);

private:
	void GetProfileOptionName(CryFixedStringT<32> &result);

	bool m_gamemodeSpecific;
};

//////////////////////////////////////////////////////////////////////////
// Filters out buttons depending on current gamelobby rules or sv_gamerules set

class CMenuGamemodesFilter: public CMenuObject
{
public:
	typedef CryFixedArray<CMenuGamemodesFilter*, 15> TMenuGamemodeFiltersArray;

public:

	CMenuGamemodesFilter();
	virtual ~CMenuGamemodesFilter();

	// CMenuObject
	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void OnCommand(const char* command, const char* param) {}
	// ~CMenuObject

	bool HasObjectAndIsGamemode(CMenuObject *pObject, const char* pGamemode, bool& outFound);

private:

	CryFixedArray<EGameMode,eGM_NUM_GAMEMODES> m_gamemodes;

	typedef std::vector<CMenuObject*> TObjects;
	TObjects m_objects;


public:
	static TMenuGamemodeFiltersArray s_gamemodeFiltersArray;
};

//////////////////////////////////////////////////////////////////////////
// Updates the dogtag medal grid

class CMenuDogtagGrid: public CMenuObject
{
public:

	CMenuDogtagGrid();
	virtual ~CMenuDogtagGrid();

	// CMenuObject
	virtual void Initialize(const XmlNodeRef paramNode) {}
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void OnCommand(const char* command, const char* param);
	virtual void Close();
	// ~CMenuObject

	void PushData();

private:

	IFlashVariableObject* m_object;

	CDogtag::STagInfo m_localDogTagInfo;
	CDogTagFlashObject m_dogTagFlash;

	int	m_tabIndex;
};


//////////////////////////////////////////////////////////////////////////
// Weapon switch option

class CMenuSwitchWeaponOption: public CCustomVariantOption
{
private:
	typedef CCustomVariantOption inherited;

public:

	CMenuSwitchWeaponOption();

	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual bool IsProfileOptionName(const char *pOptionName);
	virtual const char* GetOptionString(int intValue, float floatValue, const char *pStringValue);

	virtual void CheckForValueChange(IFlashPlayer *pPlayer);

private:
	CryFixedStringT<32> m_defaultOption;
};


//////////////////////////////////////////////////////////////////////////
// Reincarnation object

class CMenuReincarnation: public CMenuObject
{
public:

	CMenuReincarnation();
	virtual ~CMenuReincarnation();

	// CMenuObject
	virtual void OnCommand(const char* command, const char* param);
	// ~CMenuObject

	void PushData();
};

//////////////////////////////////////////////////////////////////////////
// Button only visible when the user has not accepten information sharing opt in
class CMenuButtonPii : public CMenuButton
{
	virtual bool ShouldAnnounce();
};

//////////////////////////////////////////////////////////////////////////
//MenuButton for customizing equipment. Locked if not available yet, new flash if new display required.
class CMenuButtonCustomEquipment: public CMenuButtonNewDisplay
{
private:
	typedef CMenuButtonNewDisplay inherited;

public:

	CMenuButtonCustomEquipment();
	virtual ~CMenuButtonCustomEquipment();

	virtual void Announce(IFlashPlayer* pPlayer);
};
//////////////////////////////////////////////////////////////////////////

#endif /* ~__MENUDATAMULTIPLAYER_H__ */

