/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2007.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: 

-------------------------------------------------------------------------
History:
- 16:04:2010  : Created by Ben Johnson

*************************************************************************/

#ifndef __PAD_BUTTONS_DISPLAY_H__
#define __PAD_BUTTONS_DISPLAY_H__

# pragma once

#define PAD_BUTTON_DISPLAY_DEBUG 0

#include <CryFixedArray.h>
#include "FrontEnd/FlashFrontEndTypes.h"

struct IFlashPlayer;
struct IFlashVariableObject;

enum EPadIcon
{
	ePBDPI_x = 0,
	ePBDPI_y,
	ePBDPI_confirm,
	ePBDPI_dpad,
	ePBDPI_dpad_left,
	ePBDPI_dpad_right,
	ePBDPI_back,
	ePBDPI_invalid, //KEEP LAST
};

enum EPadIconSetType
{
	ePIST_ActionButton											= 0,
	ePIST_MenuButton												= 1
};

class CPadButtonsDisplay
{
public:
	static const int kMaxDisplayButtons = 6;
	static const int kMaxDisplayButtonSets = 22;

	// SPadButton - A pad button definition - icon & caption
	struct SPadButton
	{
		CRY_TODO(2010, 10, 10, "CPadButtonsDisplay:SPadButton: This class should be redesigned with CControllerButtons since functionality overlaps");

		SPadButton()
		: m_action("")
		, m_actionMapName("")
		, m_caption("")
		, m_icon(ePBDPI_invalid)
		, m_setType(ePIST_MenuButton)
		{}

		void Initialize(const XmlNodeRef paramNode);
		void operator=(const SPadButton &fromHere);

		CryFixedStringT<32> m_action; // Depending on set type, this is either button association or from an action
		CryFixedStringT<16>	m_actionMapName;
		CryFixedStringT<64> m_caption;
		EPadIcon m_icon;
		EPadIconSetType	m_setType; // To remember if just showing hardcoded icon or lookup from action
	};
	
	typedef CryFixedArray<SPadButton, kMaxDisplayButtons> TFixedPadButtonArray;

	// SPadButtonSet - Set of pad buttons to display
	struct SPadButtonSet
	{
		SPadButtonSet() : m_nameHash(0) {}
		void operator=(const SPadButtonSet &fromHere);

		void AddOrInsert(SPadButton &button);
		void RemoveByIcon(EPadIcon icon);
		void Clear();

		TFixedPadButtonArray m_buttonSet;
		uint32 m_nameHash;
	};

	struct SPadButtonGroup
	{
		SPadButtonGroup();
		virtual ~SPadButtonGroup();

		void Update(float dt);

		void Init(IFlashPlayer *pFlashPlayer);
		void Release();

		void Clear();
		void SetCurrentButtonSet(const CPadButtonsDisplay::SPadButtonSet &buttonSet);

		void AddTemporaryButton(const char* icon, const char *caption, const bool immediateUpdate=false);
		void AddTemporaryButton(CPadButtonsDisplay::SPadButton &button, const bool immediateUpdate=false);
		void RemoveTemporaryButton(const char* iconName, const bool immediateUpdate=false);
		void RemoveTemporaryButton(EPadIcon icon, const bool immediateUpdate=false);

		void UpdateButtonsDisplay();

		void SetVisible( bool bVisible );
		void SetShouldShow( bool bShow ) { m_bShouldShow = bShow; }
		bool IsShouldShow() { return m_bShouldShow; }

		SPadButtonSet m_currentButtons; // Current button set
		SPadButtonSet m_tempButtons; // Temporary buttons other than current

		IFlashPlayer         *m_pFlashPlayer;
		IFlashVariableObject *m_pRootButtons;

		bool m_bShouldShow;
		bool m_bRequiresUpdate;
	};

	enum EPadButtonGroups
	{
		ePBG_Menu = 0,
		ePBG_PopUp,
		ePBG_Num		// Keep last
	};

	// CPadButtonsDisplay
	CPadButtonsDisplay();
	virtual ~CPadButtonsDisplay();

	void Initialize();

	// These modify to the default group - ePBG_Menu
	void AddTemporaryButton(const char* icon, const char *caption, const bool immediateUpdate=false);
	void AddTemporaryButton(CPadButtonsDisplay::SPadButton &button, const bool immediateUpdate=false);
	void RemoveTemporaryButton(const char* iconName, const bool immediateUpdate=false);
	void RemoveTemporaryButton(EPadIcon icon, const bool immediateUpdate=false);

	bool FindButtonSet(const char *name, CPadButtonsDisplay::SPadButtonSet &buttonSet);
	
	static EPadIcon GetPadIcon(const char* name);

	bool IsControlSchemeThatShouldBeVisible(const EControlScheme controlScheme);
	void OnControlSchemeChanged(const EControlScheme controlScheme);

	SPadButtonGroup& GetPadButtonGroup(EPadButtonGroups group) { return m_buttonGroups[group]; }

private:
	CryFixedArray<SPadButtonSet, kMaxDisplayButtonSets> m_buttonSets; // List of standard button sets

	SPadButtonGroup m_buttonGroups[ePBG_Num];

	static bool SortByIcon(const CPadButtonsDisplay::SPadButton &elem1, const CPadButtonsDisplay::SPadButton &elem2);
};

#endif

