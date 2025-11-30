#ifndef __MENUDATA_MP_SERVERLIST_H__
#define __MENUDATA_MP_SERVERLIST_H__

#include "FrontEnd/MenuData.h"
#include "FrontEnd/Multiplayer/UIServerList.h"

//////////////////////////////////////////////////////////////////////////

struct IFlashPlayer;
struct IFlashVariableObject;

//////////////////////////////////////////////////////////////////////////
// ServerList drop down filter

class CMenuServerlistFilterDropDown: public CMenuDropDown
{
private:
	typedef CMenuDropDown inherited;

public:
	CMenuServerlistFilterDropDown();
	virtual ~CMenuServerlistFilterDropDown();

	// CMenuObject
	virtual void Announce(IFlashPlayer* pFlashPlayer);
	virtual void Update(float frameTime);
	virtual void OnCommand(const char* command, const char* param);
	// ~CMenuObject

protected:

	// CMenuDropDown
	virtual void AnnounceDropDownCurrentValue();
	virtual void SelectedOption(const char* option);
	// ~CMenuDropDown

	CUIServerList::EServerListFilterType m_filterType;

	bool m_doUpdate;
};


//////////////////////////////////////////////////////////////////////////
// ServerList drop down filter with current gamemode compatible variants.

class CMenuVariantServerlistFilterDropDown: public CMenuServerlistFilterDropDown
{
private:
	typedef CMenuServerlistFilterDropDown inherited;

public:
	CMenuVariantServerlistFilterDropDown() {}
	virtual ~CMenuVariantServerlistFilterDropDown() {}

protected:
	// CMenuDropDown
	virtual void AnnounceDropDownOptions();
	// ~CMenuDropDown
};


//////////////////////////////////////////////////////////////////////////
// ServerList drop down filter with current gamemode compatible maps.

class CMenuMapListServerlistFilterDropDown: public CMenuServerlistFilterDropDown
{
private:
	typedef CMenuServerlistFilterDropDown inherited;

public:
	CMenuMapListServerlistFilterDropDown() {}
	virtual ~CMenuMapListServerlistFilterDropDown() {}

protected:
	// CMenuDropDown
	virtual void AnnounceDropDownOptions();
	// ~CMenuDropDown
};


//////////////////////////////////////////////////////////////////////////
// ServerList check box filter option

class CMenuServerlistFilterCheckBox: public CMenuObject
{
private:
	typedef CMenuObject inherited;

public:
	CMenuServerlistFilterCheckBox();
	virtual ~CMenuServerlistFilterCheckBox();

	virtual void AnnounceCheckBox();

	// CMenuObject
	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pFlashPlayer);
	virtual void Close();
	virtual void OnCommand(const char* command, const char* param);
	// ~CMenuObject

protected:
	CryFixedStringT<64> m_path;
	CryFixedStringT<64> m_caption;
	CryFixedStringT<32> m_filterTypeString;

	CUIServerList::EServerListFilterType m_filterType;

	IFlashVariableObject* m_object;

	bool m_announced;
	bool m_doUpdate;
};


//////////////////////////////////////////////////////////////////////////
// ServerList textfield filter

class CMenuServerlistFilterTextField: public CMenuObject
{
private:
	typedef CMenuObject inherited;

public:
	CMenuServerlistFilterTextField();
	virtual ~CMenuServerlistFilterTextField();

	virtual void AnnounceTextField();

	// CMenuObject
	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pFlashPlayer);
	virtual void Close();
	virtual void Update(float frameTime);
	virtual void OnCommand(const char* command, const char* param);
	// ~CMenuObject

protected:
	CryFixedStringT<64> m_path;
	CryFixedStringT<64> m_caption;
	CryFixedStringT<32> m_filterTypeString;

	CUIServerList::EServerListFilterType m_filterType;
	int m_maxChars;

	IFlashVariableObject* m_object;

	bool m_doUpdate;
	bool m_announced;
};

//////////////////////////////////////////////////////////////////////////

#endif /* __MENUDATA_MP_SERVERLIST_H__ */
