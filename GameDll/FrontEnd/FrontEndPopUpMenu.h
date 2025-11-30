#ifndef __FRONTEND_POP_UP_MENU_H__
#define __FRONTEND_POP_UP_MENU_H__

//////////////////////////////////////////////////////////////////////////

#include "CryFixedArray.h"

//////////////////////////////////////////////////////////////////////////

#define FE_POPUPMENU_ENABLED 1


#if FE_POPUPMENU_ENABLED

#define FE_POPUPMENU_MAX_ROWS 8

//////////////////////////////////////////////////////////////////////////

struct IFlashPlayer;
struct IFlashVariableObject;

// Frontend PC style pop up menu 
class CFrontEndPopUpMenu
{
public:
	CFrontEndPopUpMenu();
	virtual ~CFrontEndPopUpMenu();

	void Init(IFlashPlayer *pFlashPlayer);
	void Close();

	void ClearEntries();
	void AddEntry(const char* pCaption, const char* pAction, const char* pParam, bool bDisabled = false, bool bSpinner = false);
	void UpdateEntryByAction(const char *pAction, bool bDisabled, bool bSpinner);
	void ClosePopUpMenu();
	void ClosePopUpMenuIfId(int userDefinedId);
	void OpenPopUpMenu( int userDefinedId = -1);

	ILINE bool HasEntries() const { return !m_entries.empty(); }

private:

	typedef CryFixedStringT<48> TEntryString;

	struct SPopUpMenuEntry
	{
		SPopUpMenuEntry() : m_bDisabled(false), m_bSpinner(false)	{ };

		TEntryString m_caption;
		TEntryString m_action;
		TEntryString m_param;
		bool m_bDisabled;
		bool m_bSpinner;
	};

	typedef CryFixedArray<SPopUpMenuEntry, FE_POPUPMENU_MAX_ROWS> TPopUpEntriesArray;

	void AnnounceEntry(const SPopUpMenuEntry &entry);

	TPopUpEntriesArray			m_entries;
	SPopUpMenuEntry					m_cancelEntry;

	IFlashVariableObject*		m_pFlashEntriesArray;
	IFlashPlayer*						m_pFlashPlayer;

	int											m_userDefinedId;
};

#endif // ~FE_POPUPMENU_ENABLED

//////////////////////////////////////////////////////////////////////////

#endif // ~__FRONTEND_POP_UP_MENU_H__
