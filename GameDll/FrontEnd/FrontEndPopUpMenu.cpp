
#include "StdAfx.h"
#include "FrontEndPopUpMenu.h"

#if FE_POPUPMENU_ENABLED

#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "IFlashPlayer.h"

//////////////////////////////////////////////////////////////////////////

CFrontEndPopUpMenu::CFrontEndPopUpMenu()
	: m_pFlashEntriesArray(NULL)
	, m_pFlashPlayer(NULL)
	, m_userDefinedId(-1)
{
	m_cancelEntry.m_caption = "@menu_popm_cancel";
	m_cancelEntry.m_bDisabled = false;
	m_cancelEntry.m_bSpinner = false;
	//m_cancelEntry does no actions
}

CFrontEndPopUpMenu::~CFrontEndPopUpMenu()
{
}

void CFrontEndPopUpMenu::Init(IFlashPlayer *pFlashPlayer)
{
	FE_FLASHVAROBJ_REG(pFlashPlayer,	"m_PopUpMenuEntries", m_pFlashEntriesArray);
	m_pFlashPlayer = pFlashPlayer;
}


void CFrontEndPopUpMenu::Close()
{
	FE_FLASHOBJ_SAFERELEASE(m_pFlashEntriesArray);
	m_pFlashPlayer = NULL;
}

void CFrontEndPopUpMenu::AddEntry(const char* pCaption, const char* pAction, const char* pParam, bool bDisabled /*= false*/, bool bSpinner /*= false*/)
{
	if (m_pFlashPlayer && m_pFlashEntriesArray)
	{
		SPopUpMenuEntry entry;
		entry.m_caption = pCaption;
		entry.m_action = pAction;
		entry.m_param = pParam;
		entry.m_bDisabled = bDisabled;
		entry.m_bSpinner = bSpinner;

		m_entries.push_back(entry);
	}
}

void CFrontEndPopUpMenu::ClearEntries()
{
	m_entries.clear();
}

void CFrontEndPopUpMenu::ClosePopUpMenuIfId( int userDefinedId )
{
	if (userDefinedId == m_userDefinedId)
	{
		ClosePopUpMenu();
	}
}

void CFrontEndPopUpMenu::ClosePopUpMenu()
{
	if (m_pFlashPlayer && m_pFlashEntriesArray)
	{
		m_pFlashPlayer->Invoke0("ClosePopUpMenu");
	}
}

void CFrontEndPopUpMenu::OpenPopUpMenu(int userDefinedId /*= -1*/)
{
	if (m_pFlashPlayer && m_pFlashEntriesArray)
	{
		if (!m_entries.empty())
		{
			m_pFlashEntriesArray->ClearElements();

			TPopUpEntriesArray::iterator iter = m_entries.begin();
			TPopUpEntriesArray::const_iterator iterEnd = m_entries.end();

			while (iter!=iterEnd)
			{
				SPopUpMenuEntry &entry = *iter;
				AnnounceEntry(entry);
				++iter;
			}

			AnnounceEntry(m_cancelEntry);

			m_pFlashPlayer->Invoke0("OpenPopUpMenu");

			m_userDefinedId = userDefinedId;
		}
	}
}

void CFrontEndPopUpMenu::AnnounceEntry(const SPopUpMenuEntry &entry)
{
	if (m_pFlashPlayer && m_pFlashEntriesArray)
	{
		IFlashVariableObject *pNewObject = NULL;
		if (m_pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
		{
			pNewObject->SetMember("m_caption", entry.m_caption.c_str());
			pNewObject->SetMember("m_action", entry.m_action.c_str());
			pNewObject->SetMember("m_param", entry.m_param.c_str());
			pNewObject->SetMember("m_disabled", entry.m_bDisabled);
			pNewObject->SetMember("m_spinner", entry.m_bSpinner);

			m_pFlashEntriesArray->PushBack(pNewObject);

			SAFE_RELEASE(pNewObject);
		}
	}
}

void CFrontEndPopUpMenu::UpdateEntryByAction( const char *pAction, bool bDisabled, bool bSpinner )
{
	if (m_pFlashPlayer)
	{
		int numEntries = m_entries.size();
		for (int i = 0; i < numEntries; ++ i)
		{
			SPopUpMenuEntry *pEntry = &m_entries[i];
			if (!strcmp(pEntry->m_action.c_str(), pAction))
			{
				if ((pEntry->m_bDisabled != bDisabled) || (pEntry->m_bSpinner != bSpinner))
				{
					pEntry->m_bDisabled = bDisabled;
					pEntry->m_bSpinner = bSpinner;

					SFlashVarValue args[] = { i, bDisabled, bSpinner };

					m_pFlashPlayer->Invoke("PopUpMenuUpdateRow", args, 3);
				}
				break;
			}
		}
	}
}

#endif // ~FE_POPUPMENU_ENABLED

//////////////////////////////////////////////////////////////////////////
